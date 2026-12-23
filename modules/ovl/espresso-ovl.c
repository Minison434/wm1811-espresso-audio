// SPDX-License-Identifier: GPL-2.0
/*
 * Applies the built-in espresso-audio.dtbo audio overlay (WM1811 + McBSP3) to the live tree.
 * The overlay is never removed: the module has no module_exit. dt/gen-dtso.sh generates the blob.
 */
#include <linux/errno.h>
#include <linux/init.h>
#include <linux/module.h>
#include <linux/of.h>
#include <linux/types.h>

static const u8 espresso_audio_dtbo[] __aligned(8) = {
#include "espresso-audio.dtbo.h"
};

static int __init espresso_ovl_init(void)
{
	int ovcs_id = 0;
	int ret;

	if (!of_machine_is_compatible("samsung,espresso10"))
		return -ENODEV;

	ret = of_overlay_fdt_apply(espresso_audio_dtbo, sizeof(espresso_audio_dtbo),
				   &ovcs_id, NULL);
	if (ret) {
		pr_err("espresso-ovl: of_overlay_fdt_apply: %d\n", ret);
		return ret;
	}

	pr_info("espresso-ovl: audio overlay applied, ovcs_id=%d\n", ovcs_id);
	return 0;
}
module_init(espresso_ovl_init);

MODULE_DESCRIPTION("Samsung Galaxy Tab 2 10.1: WM1811/McBSP3 audio overlay");
MODULE_LICENSE("GPL");
