/* SPDX-License-Identifier: GPL-2.0-or-later */
/*
 * The TCC and systemd may restore brightness before they supply a color.
 * Cache brightness while the firmware owns the initial RGB state.
 */
static int gc_led_brightness(struct led_classdev *led, enum led_brightness brightness)
{
	int err = 0;

	mutex_lock(&gc_led_lock);
	if (gc_led_color_ready)
		err = clevo_leds_set_brightness_mc(led, brightness);
	else
		led->brightness = brightness;
	mutex_unlock(&gc_led_lock);
	return err;
}

static int gc_led_color(unsigned int red, unsigned int green, unsigned int blue)
{
	struct led_classdev_mc *mc = &clevo_mcled_cdevs[0];
	int err;

	mutex_lock(&gc_led_lock);
	if (!gc_led_color_ready) {
		err = clevo_evaluate_set_keyboard_status(1);
		if (err)
			goto out;
	}
	mc->subled_info[0].intensity = red;
	mc->subled_info[1].intensity = green;
	mc->subled_info[2].intensity = blue;
	err = clevo_leds_set_brightness_mc(&mc->led_cdev, mc->led_cdev.brightness);
	if (!err)
		gc_led_color_ready = true;
out:
	mutex_unlock(&gc_led_lock);
	return err;
}

