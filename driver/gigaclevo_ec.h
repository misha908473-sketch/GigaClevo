/* SPDX-License-Identifier: GPL-2.0-or-later */
/* G6 KF mailbox. All transactions, including ACPI fallback, hold gc_lock. */
static bool gc_ec_rgb;
static const char *gc_fault = "none";

static int gc_idle(void)
{
	u8 busy;

	for (int i = 0; i < 50; i++) {
		if (ec_read(0xf8, &busy))
			return -EIO;
		if (!busy)
			return 0;
		usleep_range(2000, 2500);
	}
	return -ETIMEDOUT;
}

static int gc_send(u8 cmd, u8 sub, u8 a, u8 b, u8 c)
{
	int err = gc_idle();

	if (err)
		return err;
	if (ec_write(0xf9, sub) || ec_write(0xfa, a))
		return -EIO;
	if (cmd == 0xca && sub == 3 && (ec_write(0xfb, b) || ec_write(0xfc, c)))
		return -EIO;
	/* FCMD must be last. Never clear a busy mailbox ourselves. */
	if (ec_write(0xf8, cmd))
		return -EIO;
	return gc_idle();
}

static int gc_rgb_send(u8 red, u8 green, u8 blue, u8 level)
{
	int err = gc_send(0xc4, 0x0c, 0x3f, 0, 0);

	if (!err)
		err = gc_send(0xca, 3, blue, red, green);
	if (!err)
		err = gc_send(0xca, 6, level, 0, 0);
	if (err) {
		gc_ec_rgb = false;
		gc_fault = "rgb-mailbox";
	}
	return err;
}
