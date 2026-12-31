/* SPDX-License-Identifier: GPL-2.0-or-later */
/* Included by clevo_acpi.c. Only the CLV0001 binding owns the EC fan pair. */
#include <linux/hwmon.h>
#include <linux/hwmon-sysfs.h>
#include "gigaclevo_model.h"
#include "gigaclevo_core.h"

static unsigned int fan_max[2] = { 6000, 6000 };
module_param_array(fan_max, uint, NULL, 0444);
MODULE_PARM_DESC(fan_max, "CPU,GPU RPM scale for TCC (calibrate for installed fans)");

static struct platform_device *gc_platform;
static struct device *gc_hwmon;
static DEFINE_MUTEX(gc_lock);

static int gc_command(u8 cmd, u32 arg)
{
	union acpi_object *out = NULL;
	int err = clevo_acpi_evaluate(active_driver_data->adev, cmd, arg, &out);

	ACPI_FREE(out);
	return err ? -EIO : 0;
}

#include "gigaclevo_control.h"

enum gc_kind { GC_RPM, GC_MAX_RPM, GC_LABEL, GC_TEMPERATURE, GC_DUTY, GC_ENABLE };

static ssize_t gc_show(struct device *dev, struct device_attribute *attr, char *buf)
{
	struct sensor_device_attribute_2 *a = to_sensor_dev_attr_2(attr);
	int i = a->index, val;
	u8 duty;

	switch (a->nr) {
	case GC_RPM:
		val = gc_rpm(i);
		break;
	case GC_MAX_RPM:
		val = fan_max[i];
		break;
	case GC_LABEL:
		return sysfs_emit(buf, "%s\n", i ? "gpu" : "cpu");
	case GC_TEMPERATURE:
		val = gc_temp(i);
		if (val < 0)
			return val;
		mutex_lock(&gc_lock);
		/* TCC polls temperatures even when the curve hasn't changed. */
		if (gc_owner == task_tgid(current))
			gc_seen[i] = jiffies;
		mutex_unlock(&gc_lock);
		val *= 1000;
		break;
	case GC_DUTY:
		if (ec_read(0xce + i, &duty))
			return -EIO;
		val = duty;
		break;
	case GC_ENABLE:
		mutex_lock(&gc_lock);
		val = gc_enabled & BIT(i) ? 1 : 2;
		mutex_unlock(&gc_lock);
		break;
	default:
		return -EINVAL;
	}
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
	GC_ATTR(fan1_pwm_enable), GC_ATTR(fan2_pwm_enable), NULL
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

static int gc_pause(void)
{
	int err;

	if (!gc_platform)
		return 0;
	mutex_lock(&gc_lock);
	gc_blocked = true;
	err = gc_auto();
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
	if (gc_pause()) {
		cancel_delayed_work_sync(&gc_guard);
		gc_auto();
	}
	platform_device_unregister(gc_platform);
	gc_platform = NULL;
}
