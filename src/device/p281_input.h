/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef ZYPEROS_P281_INPUT_H
#define ZYPEROS_P281_INPUT_H

/* The P281's controls: a USB gamepad on one of the box's host ports, read
 * through the kernel's own gamepad codes (Documentation/input/gamepad.rst,
 * the kernel's gamepad API, since 3.17; the fragment builds USB HID, evdev
 * and the Xbox pad's driver, board/p281/linux-p281.fragment). The box has no
 * buttons of its own (docs/devices/p281.md, "The hardware"), so what a pad
 * sends is all the launcher ever reads.
 *
 * This is the kernel's convention, not one pad's: the four face keys are
 * BTN_SOUTH (A, accept), BTN_EAST (B, back), BTN_WEST (X) and BTN_NORTH (Y)
 * - the PlayStation and Xbox order, which hid-generic, hid-sony and xpad
 * all report (xpad maps the Xbox's A to BTN_SOUTH and its B to BTN_EAST,
 * drivers/input/joystick/xpad.c; a Nintendo-order pad sends A and B the
 * other way round, and is the first test card's question for a tester
 * (docs/devices/p281.md, "What to ask a tester")). BTN_DPAD_* the four
 * directions, BTN_TL and BTN_TR the shoulders, BTN_TL2 and BTN_TR2 the
 * triggers, BTN_SELECT and BTN_START the middle keys, BTN_MODE the pad's
 * own middle key (Xbox's guide, PlayStation's home) - MENU to the launcher,
 * as the R36S's FN is. No volume keys and no brightness keys: a pad has
 * none (the kernel's gamepad API names no such codes), so no level bar
 * ever shows, and the loudness is the TV's (src/device/p281.c, "levels").
 *
 * The two sticks as the kernel reports them (ABS_X, ABS_Y, ABS_RX, ABS_RY,
 * and their clicks BTN_THUMBL and BTN_THUMBLR): the left one moves the
 * launcher as the d-pad does (stick_dpad, the R36S's way), the right one is
 * its own four (IN_RS_*), which the tutorial answers and no screen moves
 * with. Their dead middle is the axis's own flat value, told to the engine
 * as each pad reports it (src/inengine.h); 512 past it, the R36S's stand-in
 * until a pad's own is seen (the first test card's log says each axis's
 * range and flat, and p281-boot.txt overrides nothing here). */
#include "devinput.h"
#include "evcode.h"

static const dev_code P281_KEYS[] = {
	{ EVC_BTN_DPAD_UP,    IN_UP },     { EVC_BTN_DPAD_DOWN,  IN_DOWN },
	{ EVC_BTN_DPAD_LEFT,  IN_LEFT },   { EVC_BTN_DPAD_RIGHT, IN_RIGHT },
	{ EVC_BTN_SOUTH,      IN_ACCEPT }, { EVC_BTN_EAST,       IN_BACK },
	{ EVC_BTN_WEST,       IN_X },      { EVC_BTN_NORTH,      IN_Y },
	{ EVC_BTN_TL,         IN_L1 },     { EVC_BTN_TR,         IN_R1 },
	{ EVC_BTN_TL2,        IN_L2 },     { EVC_BTN_TR2,        IN_R2 },
	{ EVC_BTN_THUMBL,     IN_L3 },     { EVC_BTN_THUMBR,     IN_R3 },
	{ EVC_BTN_SELECT,     IN_SELECT }, { EVC_BTN_START,      IN_START },
	{ EVC_BTN_MODE,       IN_MENU },
};

/* 512 evdev units past the axis's flat, the R36S's dead middle (its tree's
 * ADC deadzone, src/device/r36s_input.h) as the stand-in for a USB pad's;
 * a pad's own resting reading is the first test card's to say */
#define P281_STICK_DEAD 512
#define P281_INPUT { DEV_KEYS(P281_KEYS), { \
	{ true, EVC_ABS_X,  EVC_ABS_Y,  IN_LEFT,    P281_STICK_DEAD }, \
	{ true, EVC_ABS_RX, EVC_ABS_RY, IN_RS_LEFT, P281_STICK_DEAD } } }

/* No pad of its own: a USB pad is the player's own, whose SDL GUID and
 * button numbers are its maker's, not this device's to state. Your PICO-8's
 * mapping line (src/p8pad.h) is written from the pad SDL names, and the
 * p281's payload carries no PICO-8 helper (src/device/p281_build.c) */
#define P281_SDL_PAD { NULL }

#endif
