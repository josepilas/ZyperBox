/* SPDX-License-Identifier: GPL-3.0-only */
/* The P281's build and card (src/device/build.h): an Amlogic S905W TV box
 * (four Cortex-A53 on the aarch64 devices' A53 baseline), its own platform
 * layer (src/device/p281.c: the meson DRM display, USB gamepads, HDMI
 * sound) and its own Diatom port (diatom/port/p281.c), and the Pixel 2's
 * card shape: MBR, P281BOOT at 1, root A at 2, games at 3, root B at 4
 * (plastron's board/p281/genimage.cfg and board/zyperos/
 * post-image-slots.sh, the same numbers the Pixel 2's card has).
 *
 * Its helpers, the R36S's first card's (docs/porting.md step 1: "start with
 * DEV_HELPER_UPDATE and add the rest when each is tried on one"): Home
 * (MENU+START, tools/zyhome.c, its MENU from src/device/p281_input.h) and
 * System Update. No ports yet, no Player 2, no PICO-8: each comes when a
 * tester has tried what it needs on a box. */
#include "build.h"

#include <stddef.h>   /* NULL */

const dev_build device_build_p281 = {
	.id = "p281",
	.arch = "aarch64",
	.mcpu = "cortex-a53",
	.cpu = "cortex-a53",
	/* Its own platform layer: no other board shares the Amlogic GXL */
	.backend = "p281",
	.diatom_port = "p281",
	.table = "mbr",
	.part_boot = 1,
	.part_root_a = 2,
	.part_root_b = 4,
	.part_games = 3,
	.helpers = DEV_HELPER_ZYHOME | DEV_HELPER_UPDATE,
	/* The HDMI mode fixed at 1280x720 (board/p281/boot-prelude.cmd), the
	 * Smart Pro's panel size: its Shader list pictures, the set the tree
	 * already carries (res/shaderdemo/1280x720) */
	.shaderdemo = "1280x720",
	/* No stick calibration: a USB pad's axes are its own, read as they
	 * come (the dead middle past the axis's flat, src/device/
	 * p281_input.h), and no driver of ours takes gains */
	.sticks = NULL,
};
