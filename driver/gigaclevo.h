/* SPDX-License-Identifier: GPL-2.0-or-later */
/* Included by clevo_acpi.c. Only the CLV0001 binding owns the EC fan pair. */
#include <linux/delay.h>
#include <linux/hwmon.h>
#include <linux/hwmon-sysfs.h>
#include "gigaclevo_model.h"
#include "gigaclevo_core.h"
#include "gigaclevo_rgb.h"

static unsigned int fan_max[2] = { 6000, 6000 };
module_param_array(fan_max, uint, NULL, 0444);
MODULE_PARM_DESC(fan_max, "CPU,GPU RPM scale for TCC (calibrate for installed fans)");

static struct platform_device *gc_platform;
static struct device *gc_hwmon;
static DEFINE_MUTEX(gc_lock);

static int gc_acpi_command(u8 cmd, u32 arg)
{
	union acpi_object *out = NULL;
	int err = clevo_acpi_evaluate(active_driver_data->adev, cmd, arg, &out);

	ACPI_FREE(out);
	return err ? -EIO : 0;
}

#include "gigaclevo_ec.h"
#include "gigaclevo_control.h"

static bool direct_rgb;
module_param(direct_rgb, bool, 0444);
MODULE_PARM_DESC(direct_rgb, "Opt in to G6 KF single-zone EC RGB writes");

static enum gc_rgb_profile gc_rgb_profile = GC_RGB_CLEVO;
static const char * const gc_rgb_profiles[] = { "clevo", "balanced", "native" };

static int gc_rgb(u8 red, u8 green, u8 blue, u8 level)
{
	int err = -EOPNOTSUPP;

	if (!gigaclevo_supported())
		return err;
	mutex_lock(&gc_lock);
	if (!active_driver_data) {
		err = -ENODEV;
		goto out;
	}
	gc_rgb_scale(gc_rgb_profile, &red, &blue);
	if (gc_ec_rgb && !gc_blocked) {
		err = gc_rgb_send(red, green, blue, level);
		if (!err)
			goto out;
	}
	err = gc_acpi_command(CLEVO_CMD_SET_KB_RGB_LEDS,
			      CLEVO_CMD_SET_KB_LEDS_SUB_RGB_ZONE_0 |
			      (blue << 16) | (red << 8) | green);
	if (!err)
		err = gc_acpi_command(CLEVO_CMD_SET_KB_RGB_LEDS,
				      CLEVO_CMD_SET_KB_LEDS_SUB_RGB_BRIGHTNESS | level);
out:
	mutex_unlock(&gc_lock);
	return err;
}

static ssize_t rgb_profile_show(struct device *dev, struct device_attribute *attr, char *buf)
{
	return sysfs_emit(buf, "%s\n", gc_rgb_profiles[READ_ONCE(gc_rgb_profile)]);
}

static ssize_t rgb_profile_store(struct device *dev, struct device_attribute *attr,
				 const char *buf, size_t count)
{
	int profile = sysfs_match_string(gc_rgb_profiles, buf);

	if (profile < 0)
		return profile;
	mutex_lock(&gc_lock);
	gc_rgb_profile = profile;
	mutex_unlock(&gc_lock);
	return count;
}
static DEVICE_ATTR_RW(rgb_profile);

static int gc_boot_check(void)
{
	union acpi_object *out = NULL;
	int err;

	err = clevo_acpi_evaluate(active_driver_data->adev, CLEVO_CMD_GET_SPECS, 0, &out);
	if (!err && out && out->type == ACPI_TYPE_BUFFER)
		err = gc_boot_supported(out->buffer.pointer, out->buffer.length) ? 0 : -EOPNOTSUPP;
	else
		err = -EIO;
	ACPI_FREE(out);
	return err;
}

static ssize_t boot_effect_supported_show(struct device *dev, struct device_attribute *attr, char *buf)
{
	int err;

	mutex_lock(&gc_lock);
	err = gc_blocked || !active_driver_data ? -EBUSY : gc_boot_check();
	mutex_unlock(&gc_lock);
	if (err && err != -EOPNOTSUPP)
		return err;
	return sysfs_emit(buf, "%d\n", !err);
}
static DEVICE_ATTR_RO(boot_effect_supported);

static ssize_t boot_effect_store(struct device *dev, struct device_attribute *attr,
				 const char *buf, size_t count)
{
	u8 enabled;
	int err = kstrtou8(buf, 10, &enabled);

	if (err || enabled > 1)
		return -EINVAL;
	mutex_lock(&gc_lock);
	err = gc_blocked || !active_driver_data ? -EBUSY : gc_boot_check();
	if (!err)
		err = gc_acpi_command(CLEVO_CMD_OPT, 0x1e000000 | enabled);
	mutex_unlock(&gc_lock);
	return err ? err : count;
}
static DEVICE_ATTR_WO(boot_effect);

static ssize_t status_show(struct device *dev, struct device_attribute *attr, char *buf)
{
	int n;

	mutex_lock(&gc_lock);
	n = sysfs_emit(buf, "fans=ACPI rgb=%s mode=%s owner=%d watchdog=%s fault=%s\n",
		       gc_ec_rgb ? "EC" : "ACPI",
		       gc_manual ? (gc_owner ? "manual" : "handoff-pending") :
		       (gc_owner ? "armed" : "auto"), pid_nr(gc_owner),
		       gc_manual || gc_owner ? "active" : "idle", gc_fault);
	mutex_unlock(&gc_lock);
	return n;
}
static DEVICE_ATTR_RO(status);

enum gc_kind { GC_RPM, GC_MAX_RPM, GC_LABEL, GC_TEMPERATURE, GC_DUTY, GC_ENABLE };

static ssize_t gc_show(struct device *dev, struct device_attribute *attr, char *buf)
{
	struct sensor_device_attribute_2 *a = to_sensor_dev_attr_2(attr);
	int i = a->index, val;
	u8 duty;

	if (a->nr == GC_LABEL)
		return sysfs_emit(buf, "%s\n", i ? "gpu" : "cpu");

	mutex_lock(&gc_lock);
	switch (a->nr) {
	case GC_RPM:
		val = gc_rpm(i);
		break;
	case GC_MAX_RPM:
		val = fan_max[i];
		break;
	case GC_TEMPERATURE:
		val = gc_temp(i);
		if (val > 0) {
			gc_sampled(i);
			val *= 1000;
		}
		break;
	case GC_DUTY:
		val = ec_read(0xce + i, &duty) ? -EIO : duty;
		break;
	case GC_ENABLE:
		val = gc_enabled & BIT(i) ? 1 : 2;
		break;
	default:
		val = -EINVAL;
	}
	mutex_unlock(&gc_lock);
	return val < 0 ? val : sysfs_emit(buf, "%d\n", val);
}

static ssize_t gc_store(struct device *dev, struct device_attribute *attr,
			const char *buf, size_t count)
{
	struct sensor_device_attribute_2 *a = to_sensor_dev_attr_2(attr);
	u8 value;
	int err = kstrtou8(buf, 10, &value);

	if (err)
		return err;
	mutex_lock(&gc_lock);
	err = gc_set(a->index, a->nr == GC_ENABLE, value);
	mutex_unlock(&gc_lock);
	if (err)
		return err;
	return count;
}

#define GC_SENSOR(name, kind, i) static SENSOR_DEVICE_ATTR_2(name, 0444, gc_show, NULL, kind, i)
#define GC_CONTROL(name, kind, i) static SENSOR_DEVICE_ATTR_2(name, 0644, gc_show, gc_store, kind, i)
#define GC_ATTR(name) (&sensor_dev_attr_##name.dev_attr.attr)
GC_SENSOR(fan1_input, GC_RPM, 0);
GC_SENSOR(fan2_input, GC_RPM, 1);
GC_SENSOR(fan1_max, GC_MAX_RPM, 0);
GC_SENSOR(fan2_max, GC_MAX_RPM, 1);
GC_SENSOR(fan1_label, GC_LABEL, 0);
GC_SENSOR(fan2_label, GC_LABEL, 1);
GC_SENSOR(temp1_label, GC_LABEL, 0);
GC_SENSOR(temp2_label, GC_LABEL, 1);
GC_SENSOR(temp1_input, GC_TEMPERATURE, 0);
GC_SENSOR(temp2_input, GC_TEMPERATURE, 1);
GC_CONTROL(fan1_pwm, GC_DUTY, 0);
GC_CONTROL(fan2_pwm, GC_DUTY, 1);
GC_CONTROL(fan1_pwm_enable, GC_ENABLE, 0);
GC_CONTROL(fan2_pwm_enable, GC_ENABLE, 1);

static struct attribute *gc_sensor_attrs[] = {
	GC_ATTR(fan1_input), GC_ATTR(fan2_input), GC_ATTR(fan1_max), GC_ATTR(fan2_max),
	GC_ATTR(fan1_label), GC_ATTR(fan2_label), GC_ATTR(temp1_label), GC_ATTR(temp2_label),
	GC_ATTR(temp1_input), GC_ATTR(temp2_input), NULL
};
ATTRIBUTE_GROUPS(gc_sensor);
static struct attribute *gc_pwm_attrs[] = {
	GC_ATTR(fan1_pwm), GC_ATTR(fan2_pwm),
	GC_ATTR(fan1_pwm_enable), GC_ATTR(fan2_pwm_enable), &dev_attr_status.attr, &dev_attr_rgb_profile.attr,
	&dev_attr_boot_effect_supported.attr, &dev_attr_boot_effect.attr, NULL
};
ATTRIBUTE_GROUPS(gc_pwm);

static int gc_start(struct device *parent)
{
	struct platform_device_info info = {
		.parent = parent, .name = "tuxedo_fan_control", .id = PLATFORM_DEVID_NONE,
	};
	int err;

	if (!gigaclevo_supported())
		return 0;
	if (!fan_max[0] || !fan_max[1] || fan_max[0] > 65535 || fan_max[1] > 65535)
		return -EINVAL;
	gc_platform = platform_device_register_full(&info);
	if (IS_ERR(gc_platform)) {
		err = PTR_ERR(gc_platform);
		gc_platform = NULL;
		return err;
	}
	gc_blocked = true;
	err = device_add_groups(&gc_platform->dev, gc_pwm_groups);
	if (err)
		goto unregister;
	gc_hwmon = hwmon_device_register_with_groups(&gc_platform->dev, "tuxedo",
						    NULL, gc_sensor_groups);
	if (!IS_ERR(gc_hwmon)) {
		mutex_lock(&gc_lock);
		gc_ec_rgb = direct_rgb;
		gc_blocked = false;
		mutex_unlock(&gc_lock);
		return 0;
	}
	err = PTR_ERR(gc_hwmon);
	device_remove_groups(&gc_platform->dev, gc_pwm_groups);
unregister:
	platform_device_unregister(gc_platform);
	gc_platform = NULL;
	return err;
}

static int gc_pause(bool sleep)
{
	int err;

	if (!gc_platform)
		return 0;
	mutex_lock(&gc_lock);
	gc_blocked = true;
	err = sleep ? gc_sleep() : gc_auto();
	if (err)
		gc_blocked = false;
	mutex_unlock(&gc_lock);
	if (!err)
		cancel_delayed_work_sync(&gc_guard);
	return err;
}

static void gc_stop(void)
{
	if (!gc_platform)
		return;
	device_remove_groups(&gc_platform->dev, gc_pwm_groups);
	hwmon_device_unregister(gc_hwmon);
	if (gc_pause(false)) {
		cancel_delayed_work_sync(&gc_guard);
		mutex_lock(&gc_lock);
		gc_blocked = true;
		gc_auto();
		mutex_unlock(&gc_lock);
	}
	platform_device_unregister(gc_platform);
	gc_platform = NULL;
}
