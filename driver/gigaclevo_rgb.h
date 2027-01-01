/* SPDX-License-Identifier: GPL-2.0-or-later */
enum gc_rgb_profile { GC_RGB_CLEVO, GC_RGB_BALANCED, GC_RGB_NATIVE };

static void gc_rgb_scale(enum gc_rgb_profile profile, u8 *red, u8 *blue)
{
	if (profile == GC_RGB_CLEVO) {
		*red = *red * 180 / 255;
		*blue = *blue * 200 / 255;
	} else if (profile == GC_RGB_BALANCED) {
		*red = *red * 218 / 255;
		*blue = *blue * 228 / 255;
	}
}

static bool gc_boot_supported(const u8 *specs, unsigned int length)
{
	return length > 43 && specs[15] == 6 && (specs[43] & 1);
}
