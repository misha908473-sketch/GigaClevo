/* SPDX-License-Identifier: GPL-2.0-or-later */
#include <linux/dmi.h>

static inline bool gigaclevo_supported(void)
{
	return dmi_match(DMI_SYS_VENDOR, "GIGABYTE") &&
	       dmi_match(DMI_PRODUCT_NAME, "G6 KF");
}
