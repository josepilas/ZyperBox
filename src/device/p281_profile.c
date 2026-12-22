/* SPDX-License-Identifier: GPL-3.0-only */
/* The P281 as a profile (src/device/profile.h): the Amlogic S905W TV boxes
 * (the X96 Mini and its kin) on the P281 reference board and its P282
 * revision, ZyperBox's device (WORKLOG.md; docs/devices/p281.md, "The two
 * boards"). A box, not a handheld: mains power and no battery, HDMI out and
 * no panel of its own, no buttons - a USB gamepad - and no radio of its own
 * on most boards (the S905W boxes' SDIO Wi-Fi chips have no mainline driver;
 * a USB adapter works, as the R36S's does).
 *
 * Every fact below is untried on a box (docs/devices/p281.md says what only
 * a real unit can answer); each says where it comes from.
 *
 * The screen: HDMI, and the mode fixed to 1280x720@60 on the kernel's line
 * (board/p281/boot-prelude.cmd, video=HDMI-A-1:1280x720@60e - the dw-hdmi
 * bridge names its connector HDMI-A-1, and the driver's own list runs 480i
 * to 1080p60, drivers/gpu/drm/meson/meson_dw_hdmi.c), so the launcher's
 * canvas is 16:9, 1368x768 (src/canvas.h), as the Smart Pro's is on its
 * 1280x720 panel. The boot animation and the Shader list's pictures are the
 * Smart Pro's 1280x720 set for the same reason (src/device/p281_build.c).
 * The lit area in millimetres is the TV's, not a fact this device can state:
 * the Smart Pro's 4.96-inch panel's (109.8 x 61.8 mm, its profile), the
 * stand-in the layout takes, and the first test card says whether the type
 * reads right on a living room's TV. No still of the panel can be saved for
 * a boot theme (still: false): what the TV shows is the TV's.
 *
 * Its controls are a USB gamepad's, the kernel's convention (src/device/
 * p281_input.h): MENU is BTN_MODE, the pad's own middle key, and L2 and R2
 * are plain keys, as the R36S's are. Its drawing (the tutorial beside its
 * lessons, the Controls tab) is none: a model wants calipers on a thing this
 * device is not (src/device/td_model.h, docs/porting.md step 5), and no
 * handheld's is borrowed - the tutorial then teaches the chords alone. */
#include "profile.h"
#include "p281_input.h"
#include "../sidelights.h"   /* LP_*: none */

static const dev_button p281_buttons[] = {
	{ IN_UP,     "UP",     DEV_CAP_DPAD,     DEV_ICON_NONE, 0 },
	{ IN_DOWN,   "DOWN",   DEV_CAP_DPAD,     DEV_ICON_NONE, 0 },
	{ IN_LEFT,   "LEFT",   DEV_CAP_DPAD,     DEV_ICON_NONE, 0 },
	{ IN_RIGHT,  "RIGHT",  DEV_CAP_DPAD,     DEV_ICON_NONE, 0 },
	{ IN_ACCEPT, "A",      DEV_CAP_ROUND,    DEV_ICON_NONE, 0 },
	{ IN_BACK,   "B",      DEV_CAP_ROUND,    DEV_ICON_NONE, 0 },
	{ IN_X,      "X",      DEV_CAP_ROUND,    DEV_ICON_NONE, 0 },
	{ IN_Y,      "Y",      DEV_CAP_ROUND,    DEV_ICON_NONE, 0 },
	{ IN_L1,     "L1",     DEV_CAP_SHOULDER, DEV_ICON_NONE, 0 },
	{ IN_R1,     "R1",     DEV_CAP_SHOULDER, DEV_ICON_NONE, 0 },
	{ IN_L2,     "L2",     DEV_CAP_SHOULDER, DEV_ICON_NONE, 0 },
	{ IN_R2,     "R2",     DEV_CAP_SHOULDER, DEV_ICON_NONE, 0 },
	/* The sticks, pressed: drawn as the stick, its name on it */
	{ IN_L3,     "L3",     DEV_CAP_STICK,    DEV_ICON_NONE, 0 },
	{ IN_R3,     "R3",     DEV_CAP_STICK,    DEV_ICON_NONE, 0 },
	/* The middle keys, as a gamepad prints them: SELECT two dashes, START
	 * a play triangle, MENU the pad's own middle key, which no one prints
	 * one way - its word, as the Brick's MENU is (no vendor's logo is a
	 * glyph) */
	{ IN_SELECT, "SELECT", DEV_CAP_ROUND,    DEV_ICON_DOTS, 0 },
	{ IN_START,  "START",  DEV_CAP_ROUND,    DEV_ICON_PLAY, 0 },
	{ IN_MENU,   "MENU",   DEV_CAP_ROUND,    DEV_ICON_DOTS, 0 },
};

/* The GXL's own zone, as mainline's meson-gx.dtsi names it (cpu-thermal,
 * over the SCPI sensors), which every Amlogic GX board inherits; the P281's
 * own tree adds none. Whether the P281's firmware answers the SCPI sensor
 * is the first test card's to say */
static const char *const p281_zones[] = { "cpu-thermal", NULL };

const device_profile device_profile_p281 = {
	.id = "p281",
	.power_menu = true,
	.android_boot = true,
	.name = "P281 TV box",
	/* As one device names another: the board, as the boxes' own firmware
	 * names it (P281, P282) */
	.short_name = "P281",
	/* Mainline Linux, no vendor tree: About's thanks names kernel.org */
	.kernel = { "kernel.org", "P281" },
	.userdata = "p281",
	.boot_label = "P281BOOT",
	.screen = {
		.panel_w = 1280, .panel_h = 720, .turn = 0,
		.active_w_mm = 109.8f, .active_h_mm = 61.8f,
		.aspect_w = 16, .aspect_h = 9,
		.still = false,
	},
	.chords = {
		/* No level keys at all (DEV_BRIGHT_NONE): a pad has no volume
		 * keys and no brightness keys, HDMI out has no backlight to
		 * step and the TV's loudness is the TV's, so no bar, neither
		 * lesson in the tutorial and no row in Controls */
		.bright = DEV_BRIGHT_NONE,
		.menu_on_release = false,
		.lr2_taps = false,
		.home_chord = true,
		.battery_chord = false,
		.stick_dpad = true,
	},
	.input = P281_INPUT,
	.sdl_pad = P281_SDL_PAD,
	.buttons = p281_buttons,
	.n_buttons = (int)(sizeof p281_buttons / sizeof p281_buttons[0]),
	/* None: a model is a handheld's shape, and this is a box */
	.model = NULL,
	.bluetooth = false,
	/* The Mali-450 with Mesa's Lima (plastron's mesa3d-px2, LIMA=y):
	 * OpenGL ES 2.0, which draws the old screens' pass and the GPU's
	 * consoles as the Pixel 2's Panfrost does. Untried on a box */
	.gpu_shaders = true,
	.gpu_frames = true,
	.coreopts = NULL,
	/* The AIU's HDMI output is one stream, stereo out of the box: no
	 * speaker of its own to be mono */
	.speaker_mono = false,
	.boost_vol_cells = 0,
	.mute_switch = false,
	.rumble = false,
	.stick_gains = false,
	/* NES Player 2 on a phone over the box's own hotspot: not yet - the
	 * hotspot wants a USB Wi-Fi adapter that can make one, untried */
	.player2 = false,
	.link_wifi = false,
	.link_cable = false,
	/* Every USB port is a host port for pads and drives; no gadget */
	.usb_shared_port = false,
	.no_charge_limit = true,
	.screen_colors = false,
	.side_lights = 0,
	/* A USB Wi-Fi adapter, as the R36S takes one (the S905W boards' own
	 * SDIO chips have no mainline driver; docs/devices/p281.md,
	 * "Wi-Fi"); an AP6330 module, which mainline does drive, would be a
	 * board's own - the first test card's question */
	.wifi = DEV_WIFI_ADAPTER,
	.thermal_zones = p281_zones,
	/* Mains power: no battery to empty */
	.batt_empty_mv = 0,
	/* The device's shape, said once (src/device/profile.h): no battery,
	 * the wall feeds it - no battery in the corner, no charging screen,
	 * no low-battery rules. Auto Off's default is the field's one use in
	 * src/main.c, and it waits (WORKLOG.md, "Phase 4's design decision") */
	.battery = false,
};
