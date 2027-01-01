// SPDX-License-Identifier: GPL-2.0-or-later
#include <assert.h>
#include <errno.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdint.h>
#include <string.h>

typedef uint8_t u8;
static u8 registers[256];
static int failed_reg = -1;
static int ec_read(int reg, u8 *value)
{
	*value = registers[reg];
	return reg == failed_reg ? -EIO : 0;
}
#include "../driver/gigaclevo_core.h"
#include "../driver/gigaclevo_rgb.h"

struct pid { int refs; };
struct work_struct;
static struct pid tccd, other, *writer = &tccd;
static unsigned long jiffies;
static int last_cmd, last_arg, fail_cmd, calls;
#define CLEVO_CMD_SET_FANSPEED_VALUE 0x68
#define CLEVO_CMD_SET_FANSPEED_AUTO 0x69
#define BIT(i) (1U << (i))
#define HZ 100
#define time_after(a,b) ((long)((b)-(a)) < 0)
#define task_tgid(task) writer
#define get_pid(p) ((p)->refs++, (p))
#define put_pid(p) do { if (p) (p)->refs--; } while (0)
#define pr_err_ratelimited(...) ((void)0)
#define mutex_lock(p) ((void)0)
#define mutex_unlock(p) ((void)0)
#define DECLARE_DELAYED_WORK(name,fn) int name
#define schedule_delayed_work(p,t) ((void)(p))

static int gc_acpi_command(int cmd, int arg)
{
	calls++;
	last_cmd = cmd;
	last_arg = arg;
	return cmd == fail_cmd ? -EIO : 0;
}
static u8 commands[32][5];
static int sent, fail_write = -1;
static bool stuck;

static int ec_write(int reg, u8 value)
{
	assert(reg >= 0xf8 && reg <= 0xfc);
	if (reg == fail_write)
		return -EIO;
	registers[reg] = value;
	if (reg == 0xf8) {
		assert(sent < 32);
		memcpy(commands[sent++], registers + 0xf8, 5);
		if (!stuck)
			registers[reg] = 0;
	}
	return 0;
}
#define usleep_range(a,b) ((void)0)
#include "../driver/gigaclevo_ec.h"
#include "../driver/gigaclevo_control.h"

static void test_ec(void)
{
	gc_ec_rgb = true;
	assert(!gc_rgb_send(0x12, 0x34, 0x56, 240));
	assert(sent == 3 && !memcmp(commands[0], (u8[]){0xc4,12,63}, 3));
	assert(!memcmp(commands[1], (u8[]){0xca,3,0x56,0x12,0x34}, 5));
	assert(!memcmp(commands[2], (u8[]){0xca,6,240}, 3));
	fail_write = 0xfa;
	assert(gc_rgb_send(0,0,0,0) == -EIO && !gc_ec_rgb && sent == 3);
	fail_write = -1;
	stuck = true;
	gc_ec_rgb = true;
	assert(gc_rgb_send(0, 0, 0, 0) == -ETIMEDOUT && !gc_ec_rgb);
	assert(sent == 4 && commands[3][0] == 0xc4);
	stuck = false;
	registers[0xf8] = 0;
}

static void arm(void)
{
	int before = calls;
	assert(!gc_set(0, true, 1));
	assert(!gc_set(1, true, 1));
	assert(!gc_set(0, false, 0));
	assert(before == calls);
	assert(!gc_set(1, false, 150));
	assert(last_cmd == 0x68 && last_arg == 0x9640);
}

int main(void)
{
	u8 red = 255, blue = 255, specs[44] = {0};
	gc_rgb_scale(GC_RGB_CLEVO, &red, &blue);
	assert(red == 180 && blue == 200);
	red = blue = 255;
	gc_rgb_scale(GC_RGB_BALANCED, &red, &blue);
	assert(red == 218 && blue == 228);
	red = blue = 255;
	gc_rgb_scale(GC_RGB_NATIVE, &red, &blue);
	assert(red == 255 && blue == 255);
	assert(!gc_boot_supported(specs, sizeof(specs)));
	specs[15] = 6;
	specs[43] = 1;
	assert(!gc_boot_supported(specs, 43));
	assert(gc_boot_supported(specs, sizeof(specs)));
	assert(!gc_safe());
	registers[7] = 50;
	registers[10] = 46;
	assert(gc_safe());
	assert(gc_rpm(0) == 0);
	registers[0xd0] = 3;
	registers[0xd1] = 132;
	assert(gc_rpm(0) == 2395);
	registers[0xd2] = 255;
	assert(gc_rpm(1) == 0);
	failed_reg = 0xd1;
	assert(gc_rpm(0) == -EIO);
	failed_reg = -1;
	assert(gc_set(0, true, 3) == -EINVAL);
	assert(gc_set(0, false, 128) == -EACCES);
	arm();
	writer = &other;
	assert(gc_set(0, false, 70) == -EBUSY);
	writer = &tccd;
	assert(!gc_set(0, false, 255) && last_arg == 0x96ff);
	jiffies = 11 * HZ;
	gc_watch(NULL);
	assert(last_cmd == 0x69 && last_arg == 3 && !gc_manual);
	arm();
	registers[7] = 90;
	fail_cmd = 0x69;
	gc_watch(NULL);
	assert(gc_manual && !gc_owner);
	fail_cmd = 0;
	gc_watch(NULL);
	assert(!gc_manual && !tccd.refs);
	registers[7] = 60;
	arm();
	failed_reg = 10;
	assert(gc_set(1, false, 200) == -EAGAIN && !gc_manual);
	failed_reg = -1;
	arm();
	fail_cmd = 0x68;
	assert(gc_set(1, false, 180) == -EIO && last_cmd == 0x69);
	fail_cmd = 0;
	arm();
	assert(!gc_set(1, true, 2) && !gc_manual && !tccd.refs);
	arm();
	assert(!gc_sleep() && !gc_manual && last_cmd == 0x69);
	int before = calls;
	gc_sampled(0);
	writer = &other;
	gc_sampled(1);
	gc_watch(NULL);
	assert(!gc_manual && calls == before);
	writer = &tccd;
	gc_sampled(1);
	gc_watch(NULL);
	assert(gc_manual && last_cmd == 0x68);
	assert(!gc_set(0, true, 2));
	test_ec();
	registers[0xce] = 64;
	registers[0xcf] = 150;
	arm();
	for (int i = 0; i < 5; i++)
		gc_watch(NULL);
	assert(!gc_manual && !strcmp(gc_fault, "gpu-stalled"));
	registers[0xd2] = 3;
	arm();
	for (int i = 0; i < 8; i++)
		gc_watch(NULL);
	assert(gc_manual);
	registers[0xce] = 0;
	for (int i = 0; i < 5; i++)
		gc_watch(NULL);
	assert(!gc_manual && !strcmp(gc_fault, "cpu-duty"));
	gc_blocked = true;
	assert(gc_set(0, true, 1) == -EBUSY);
	puts("controller OK");
}
