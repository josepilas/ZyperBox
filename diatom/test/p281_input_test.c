/* SPDX-License-Identifier: GPL-3.0-only */
/* Exercise the production Diatom button adapter independently of DRM and
 * input hardware. Discovery, probing and actual inotify are checked by the
 * launcher's p281-input-check, which uses the same evdev implementation. */
#include <assert.h>
#include "../port/p281.c"

static void event(unsigned type, unsigned code, int value)
{
	struct input_event ev = { .type = type, .code = code, .value = value };
	p281_pad_event(&ev);
}

int main(void)
{
	/* Real xpad ranges observed on the RK707. */
	g_p281_pad.mapping[0] = (p281_evdev_mapping){
		.range = { .minimum = -1, .maximum = 1 },
		.negative = BTN_DPAD_LEFT, .positive = BTN_DPAD_RIGHT
	};
	g_p281_pad.mapping[1] = (p281_evdev_mapping){
		.range = { .minimum = -1, .maximum = 1 },
		.negative = BTN_DPAD_UP, .positive = BTN_DPAD_DOWN
	};
	g_p281_pad.mapping[2] = (p281_evdev_mapping){
		.range = { .minimum = 0, .maximum = 255 },
		.negative = -1, .positive = BTN_TL2
	};
	g_p281_pad.mapping[3] = (p281_evdev_mapping){
		.range = { .minimum = 0, .maximum = 255 },
		.negative = -1, .positive = BTN_TR2
	};
	event(EV_ABS, ABS_HAT0X, -1);
	event(EV_ABS, ABS_HAT0Y, 1);
	event(EV_ABS, ABS_Z, 10);
	assert(g_buttons == (DIATOM_BIT(DIATOM_BTN_LEFT) | DIATOM_BIT(DIATOM_BTN_DOWN)));
	assert(g_pressed == g_buttons);
	g_pressed = 0;
	event(EV_ABS, ABS_HAT0X, 1);
	event(EV_ABS, ABS_HAT0Y, 0);
	event(EV_ABS, ABS_Z, 255);
	event(EV_ABS, ABS_RZ, 255);
	assert(g_buttons == (DIATOM_BIT(DIATOM_BTN_RIGHT) | DIATOM_BIT(DIATOM_BTN_L2) | DIATOM_BIT(DIATOM_BTN_R2)));
	assert(g_pressed == g_buttons);
	g_pressed = 0;
	event(EV_ABS, ABS_HAT0X, 0);
	event(EV_ABS, ABS_Z, 0);
	event(EV_ABS, ABS_RZ, 0);
	event(EV_KEY, BTN_SOUTH, 1);
	event(EV_KEY, BTN_SOUTH, 0);
	event(EV_KEY, BTN_MODE, 1);
	assert(g_buttons == DIATOM_BIT(DIATOM_BTN_MENU));
	assert(g_pressed == (DIATOM_BIT(DIATOM_BTN_A) | DIATOM_BIT(DIATOM_BTN_MENU)));
	event(EV_SYN, SYN_DROPPED, 0);
	event(EV_KEY, BTN_NORTH, 1);
	assert(g_buttons == DIATOM_BIT(DIATOM_BTN_MENU));
	p281_pad_clear();
	assert(!g_buttons && !g_pressed && !g_p281_dropped && !g_sticks);
	puts("PASS wired xpad hats, trigger noise/releases, queued taps, Home, dropped events and removal");
	return 0;
}
