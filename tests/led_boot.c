// SPDX-License-Identifier: GPL-2.0-or-later
#include <assert.h>
#include <stdbool.h>
#include <stdio.h>
#include <errno.h>

enum led_brightness { LED_OFF, LED_FULL = 255 };
struct led_classdev { enum led_brightness brightness; };
struct subled { unsigned int intensity; };
struct led_classdev_mc {
	struct led_classdev led_cdev;
	struct subled subled_info[3];
};
static struct led_classdev_mc clevo_mcled_cdevs[1] = {
	{ .subled_info = {{255}, {255}, {255}} }
};
static bool gc_led_color_ready;
static int enable_calls, rgb_calls, fail;
static unsigned int last_red, last_green, last_blue, last_brightness;
#define mutex_lock(p) ((void)0)
#define mutex_unlock(p) ((void)0)

static int clevo_evaluate_set_keyboard_status(int enabled)
{
	assert(enabled == 1);
	enable_calls++;
	return 0;
}

static int clevo_leds_set_brightness_mc(struct led_classdev *led,
				       enum led_brightness level)
{
	rgb_calls++;
	if (fail)
		return -EIO;
	last_red = clevo_mcled_cdevs[0].subled_info[0].intensity;
	last_green = clevo_mcled_cdevs[0].subled_info[1].intensity;
	last_blue = clevo_mcled_cdevs[0].subled_info[2].intensity;
	last_brightness = level;
	led->brightness = level;
	return 0;
}
#include "../driver/gigaclevo_led_boot.h"

int main(void)
{
	struct led_classdev *led = &clevo_mcled_cdevs[0].led_cdev;
	assert(!gc_led_brightness(led, 200));
	assert(!gc_led_brightness(led, 100));
	assert(!rgb_calls && !enable_calls && !gc_led_color_ready);
	assert(!gc_led_color(163, 95, 17));
	assert(gc_led_color_ready && rgb_calls == 1 && enable_calls == 1);
	assert(last_red == 163 && last_green == 95 && last_blue == 17);
	assert(last_brightness == 100);
	assert(!gc_led_brightness(led, 220));
	assert(rgb_calls == 2 && last_brightness == 220 && last_red == 163);
	assert(!gc_led_color(255, 255, 255)); /* Explicit selection of white still works. */
	assert(last_red == 255 && last_green == 255 && last_blue == 255);
	assert(enable_calls == 1);
	gc_led_color_ready = false;
	fail = 1;
	assert(gc_led_color(1, 2, 3) == -EIO);
	assert(!gc_led_color_ready);
	int before = rgb_calls;
	assert(!gc_led_brightness(led, 150) && rgb_calls == before);
	puts("RGB boot handoff OK");
}
