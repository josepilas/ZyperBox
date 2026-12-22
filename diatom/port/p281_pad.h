/* SPDX-License-Identifier: GPL-3.0-only */
/* P281 has USB pads rather than a permanently attached joypad. Use the
 * launcher's discovery and hat/trigger decoder in the resident emulator too. */
#include "../../src/device/p281_evdev.h"

static p281_evdev g_p281_pad = P281_EVDEV_INIT;
static bool g_p281_dropped;

static void p281_pad_key(void *context, int code, int value)
{
	(void)context;
	keymap_ready();
	for (size_t i = 0; i < keymap_n; i++) {
		if (keymap[i].code != code) continue;
		if (value) {
			g_pressed |= DIATOM_BIT(keymap[i].btn) & ~g_buttons;
			g_buttons |= DIATOM_BIT(keymap[i].btn);
		} else g_buttons &= ~DIATOM_BIT(keymap[i].btn);
	}
}

static bool p281_no_axis(int code) { (void)code; return false; }

static void p281_ignore_axis(int code, int value, int min, int max, int flat)
{
	(void)code; (void)value; (void)min; (void)max; (void)flat;
}

static void p281_pad_resync(void)
{
	const int mapped[] = { ABS_HAT0X, ABS_HAT0Y, ABS_Z, ABS_RZ };
	struct input_absinfo ai;
	uint32_t before = g_buttons, pressed = g_pressed;

	/* The shared resync reads digital buttons and stick axes, but the hats
	 * are not EV_KEY bits on wired xpad. Reconstruct those from the kernel. */
	g_buttons = 0;
	pad_resync();
	p281_evdev_forget(&g_p281_pad);
	for (size_t i = 0; i < sizeof mapped / sizeof mapped[0]; i++) {
		if (ioctl(g_pad_fd, EVIOCGABS(mapped[i]), &ai) == 0)
			p281_evdev_absolute(&g_p281_pad, mapped[i], ai.value, NULL, p281_pad_key);
	}
	g_pressed = pressed | (g_buttons & ~before);
}

static void p281_pad_clear(void)
{
	p281_evdev_close_pad(&g_p281_pad);
	g_pad_fd = -1;
	g_pad_path[0] = '\0';
	g_buttons = g_pressed = 0;
	g_p281_dropped = false;
	g_sticks = 0;
	memset(g_stick, 0, sizeof g_stick);
	memset(g_stick_logged, 0, sizeof g_stick_logged);
}

static bool p281_pad_scan(void)
{
	int found = p281_evdev_scan(&g_p281_pad);
	if (found < 0) {
		port_logf(DIATOM_LOG_ERROR, RK_PORT ": scanning gamepads: %s", strerror(errno));
		return false;
	}
	if (!found) return false;
	g_pad_fd = g_p281_pad.fd;
	if (snprintf(g_pad_path, sizeof g_pad_path, "/dev/input/%s", g_p281_pad.node) >= (int)sizeof g_pad_path)
		g_pad_path[0] = '\0';
	sticks_read();
	p281_evdev_axes(&g_p281_pad, p281_no_axis, p281_ignore_axis);
	p281_pad_resync();
	port_logf(DIATOM_LOG_INFO, RK_PORT ": gamepad on %s", g_p281_pad.node);
	return true;
}

static void rk_input_close(void)
{
	p281_pad_clear();
	p281_evdev_stop(&g_p281_pad);
}

static void rk_input_open(void)
{
	if (p281_evdev_start(&g_p281_pad, "/dev") < 0) {
		port_logf(DIATOM_LOG_ERROR, RK_PORT ": watching gamepads: %s", strerror(errno));
		return;
	}
	if (!p281_pad_scan()) diatom_port_log(DIATOM_LOG_INFO, RK_PORT ": waiting for a gamepad");
	g_pressed = 0;
}

static void p281_input_changes(void)
{
	int changes;
	if (g_p281_pad.notify < 0) return;
	changes = p281_evdev_changes(&g_p281_pad);
	if (changes < 0) {
		port_logf(DIATOM_LOG_ERROR, RK_PORT ": gamepad watch: %s", strerror(errno));
		evdev_rumble_close();
		rk_input_close();
		return;
	}
	if (changes & P281_EVDEV_REMOVED) {
		evdev_rumble_close();
		p281_pad_clear();
	}
	if ((changes & P281_EVDEV_SCAN) && p281_pad_scan())
		evdev_rumble_open(g_pad_fd, g_pad_path);
}

static void p281_pad_event(const struct input_event *event)
{
	if (event->type == EV_SYN && event->code == SYN_DROPPED) {
		g_p281_dropped = true;
	} else if (g_p281_dropped) {
		if (event->type == EV_SYN && event->code == SYN_REPORT) {
			p281_pad_resync();
			g_p281_dropped = false;
		}
	} else if (event->type == EV_ABS) {
		if (p281_evdev_absolute(&g_p281_pad, event->code, event->value, NULL, p281_pad_key)) return;
		for (int i = 0; g_sticks > 0 && i < 4; i++)
			if (event->code == stick_codes[i]) stick_seen(i, event->value);
	} else if (event->type == EV_KEY && event->value != 2) {
		if (g_input_debug) port_logf(DIATOM_LOG_DEBUG, "key %d -> %d", event->code, event->value);
		p281_pad_key(NULL, event->code, event->value);
	}
}

static void rk_input_poll(void)
{
	struct input_event event;
	ssize_t length;
	p281_input_changes();
	if (g_pad_fd < 0) return;
	while ((length = read(g_pad_fd, &event, sizeof event)) == (ssize_t)sizeof event)
		p281_pad_event(&event);
	if (length < 0 && (errno == EAGAIN || errno == EINTR)) return;
	if (length < 0) port_logf(DIATOM_LOG_INFO, RK_PORT ": gamepad read: %s", strerror(errno));
	else if (length) diatom_port_log(DIATOM_LOG_ERROR, RK_PORT ": incomplete gamepad event");
	evdev_rumble_close();
	p281_pad_clear();
}

static void rk_input_reset(void)
{
	rk_input_poll();
	if (g_pad_fd >= 0) p281_pad_resync();
	g_pressed = 0;
}
