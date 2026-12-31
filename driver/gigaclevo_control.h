/* SPDX-License-Identifier: GPL-2.0-or-later */
static struct pid *gc_owner;
static unsigned long gc_seen[2];
static unsigned int gc_enabled, gc_ready;
static u8 gc_target[2];
static bool gc_manual, gc_blocked;

/* Caller holds gc_lock. A failed handoff must keep the watchdog running. */
static int gc_auto(void)
{
	gc_enabled = gc_ready = 0;
	put_pid(gc_owner);
	gc_owner = NULL;
	if (gc_manual && gc_command(CLEVO_CMD_SET_FANSPEED_AUTO, 3)) {
		pr_err_ratelimited("GigaClevo: firmware fan handoff failed\n");
		return -EIO;
	}
	gc_manual = false;
	return 0;
}

static void gc_watch(struct work_struct *work);
static DECLARE_DELAYED_WORK(gc_guard, gc_watch);

static void gc_watch(struct work_struct *work)
{
	mutex_lock(&gc_lock);
	if ((gc_manual || gc_owner) && (!gc_owner || time_after(jiffies, gc_seen[0] + 10 * HZ) ||
			  time_after(jiffies, gc_seen[1] + 10 * HZ) || (gc_manual && !gc_safe())))
		gc_auto();
	if ((gc_manual || gc_owner) && !gc_blocked)
		schedule_delayed_work(&gc_guard, HZ);
	mutex_unlock(&gc_lock);
}

static int gc_set(int i, bool enable, u8 value)
{
	int err;

	if (gc_blocked)
		return -EBUSY;
	if (enable && value == 2)
		return gc_auto();
	if (gc_owner && gc_owner != task_tgid(current))
		return -EBUSY;
	if (enable) {
		if (value != 1)
			return -EINVAL;
		if (!gc_owner) {
			if (gc_manual)
				return -EBUSY;
			gc_owner = get_pid(task_tgid(current));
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
	if (gc_ready != 3)
		return 0;
	if (!gc_safe()) {
		gc_auto();
		return -EAGAIN;
	}
	gc_manual = true;
	err = gc_command(CLEVO_CMD_SET_FANSPEED_VALUE, gc_pair(gc_target[0], gc_target[1]));
	if (err)
		gc_auto();
	return err;
}
