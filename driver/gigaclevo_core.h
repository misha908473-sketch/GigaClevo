/* SPDX-License-Identifier: GPL-2.0-or-later */
/* EC layout and tach conversion from gigactl docs/PROTOCOL.md and gfan. */
static int gc_rpm(int channel)
{
	unsigned char hi, lo, check;
	int reg = 0xd0 + 2 * channel;

	for (int i = 0; i < 3; i++) {
		if (ec_read(reg, &hi) || ec_read(reg + 1, &lo) ||
		    ec_read(reg, &check))
			return -EIO;
		if (hi == check) {
			int period = (hi << 8) | lo;

			return !period || hi == 0xff ? 0 : 2156220 / period;
		}
	}
	return -EAGAIN;
}

static int gc_temp(int channel)
{
	unsigned char t;

	if (ec_read(channel ? 0x0a : 0x07, &t))
		return -EIO;
	return t && t <= 125 ? t : -ENODATA;
}

static bool gc_safe(void)
{
	int cpu = gc_temp(0), gpu = gc_temp(1);

	return cpu > 0 && cpu < 90 && gpu > 0 && gpu < 85;
}

static int gc_pair(int cpu, int gpu)
{
	/* Round the Clevo 25% minimum up. Never request fan stop. */
	return (cpu < 64 ? 64 : cpu) | ((gpu < 64 ? 64 : gpu) << 8);
}
