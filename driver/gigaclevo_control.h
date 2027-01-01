/* SPDX-License-Identifier: GPL-2.0-or-later */
static struct pid *gc_owner;
static unsigned long gc_seen[2];
static unsigned int gc_enabled, gc_ready, gc_fresh_needed;
static u8 gc_target[2];
static bool gc_manual, gc_blocked;
static u8 gc_stopped[2], gc_lag[2], gc_previous[2];

static bool gc_feedback(void)
{
	for (int i = 0; i < 2; i++) {
		u8 duty;
		int target = gc_target[i] < 64 ? 64 : gc_target[i];
		int rpm = gc_rpm(i);

		if (rpm < 0 || ec_read(0xce + i, &duty)) {
			gc_fault = "fan-sensor";
			return false;
		}
		gc_stopped[i] = rpm ? 0 : gc_stopped[i] + 1;
		if (gc_stopped[i] >= 5) {
			gc_fault = i ? "gpu-stalled" : "cpu-stalled";
			return false;
		}
		/* The EC ramps slowly. Allow progress toward the requested duty. */
		if ((duty + 12 < target && duty <= gc_previous[i]) ||
		    (duty > target + 12 && duty >= gc_previous[i]))
			gc_lag[i]++;
		else
			gc_lag[i] = 0;
		gc_previous[i] = duty;
		if (gc_lag[i] >= 5) {
			gc_fault = i ? "gpu-duty" : "cpu-duty";
			return false;
		}
	}
	return true;
}

/* Caller holds gc_lock. A failed handoff must keep the watchdog running. */
static int gc_auto(void)
{
	gc_enabled = gc_ready = gc_fresh_needed = 0;
	put_pid(gc_owner);
	gc_owner = NULL;
	if (gc_manual && gc_acpi_command(CLEVO_CMD_SET_FANSPEED_AUTO, 3)) {
		pr_err_ratelimited("GigaClevo: firmware fan handoff failed\n");
		return -EIO;
	}
	gc_manual = false;
	return 0;
}

/* Keep firmware in charge until the same owner polls BOTH sensors again. */
static int gc_sleep(void)
{
	struct pid *owner = gc_manual && gc_owner ? get_pid(gc_owner) : NULL;
	int err = gc_auto();

	if (!err && owner) {
		gc_owner = owner;
		for (int i = 0; i < 2; i++)
			gc_stopped[i] = gc_lag[i] = gc_previous[i] = 0;
		gc_enabled = gc_ready = gc_fresh_needed = 3;
	} else {
		put_pid(owner);
	}
	return err;
}

static void gc_sampled(int i)
{
	if (!gc_blocked && gc_owner == task_tgid(current)) {
		gc_seen[i] = jiffies;
		gc_fresh_needed &= ~BIT(i);
	}
}

static int gc_apply(void)
{
	int err;

	if (!gc_safe()) {
		gc_fault = "temperature";
		gc_auto();
		return -EAGAIN;
	}
	gc_manual = true;
	err = gc_acpi_command(CLEVO_CMD_SET_FANSPEED_VALUE, gc_pair(gc_target[0], gc_target[1]));
	if (err) {
		gc_fault = "fan-acpi";
		gc_auto();
	}
	return err;
}

static void gc_watch(struct work_struct *work);
static DECLARE_DELAYED_WORK(gc_guard, gc_watch);

static void gc_watch(struct work_struct *work)
{
	mutex_lock(&gc_lock);
	if (gc_manual && !gc_owner) {
		gc_auto();
	} else if (gc_owner && (time_after(jiffies, gc_seen[0] + 10 * HZ) ||
			       time_after(jiffies, gc_seen[1] + 10 * HZ))) {
		gc_fault = "poll-timeout";
		gc_auto();
	} else if (gc_owner && !gc_manual && gc_ready == 3 && !gc_fresh_needed) {
		gc_apply();
	} else if (gc_manual && !gc_safe()) {
		gc_fault = "temperature";
		gc_auto();
	} else if (gc_manual && !gc_feedback()) {
		gc_auto();
	}
	if ((gc_manual || gc_owner) && !gc_blocked)
		schedule_delayed_work(&gc_guard, HZ);
	mutex_unlock(&gc_lock);
}

static int gc_set(int i, bool enable, u8 value)
{
	if (gc_blocked)
		return -EBUSY;
	if (enable && value == 2)
		return gc_auto();
	if (enable && value == 1 && !gc_manual && gc_fresh_needed)
		gc_auto();
	if (gc_owner && gc_owner != task_tgid(current))
		return -EBUSY;
	if (enable) {
		if (value != 1)
			return -EINVAL;
		if (!gc_owner) {
			if (gc_manual)
				return -EBUSY;
			gc_owner = get_pid(task_tgid(current));
			for (int j = 0; j < 2; j++)
				gc_stopped[j] = gc_lag[j] = gc_previous[j] = 0;
			gc_seen[0] = gc_seen[1] = jiffies;
			schedule_delayed_work(&gc_guard, HZ);
		}
		gc_enabled |= BIT(i);
		return 0;
	}
	if (!(gc_enabled & BIT(i)))
		return -EACCES;
	gc_target[i] = value;
	gc_ready |= BIT(i);
	/* Clevo 0x68 always writes both channels in one transaction. */
	if (gc_ready != 3 || gc_fresh_needed)
		return 0;
	return gc_apply();
}
