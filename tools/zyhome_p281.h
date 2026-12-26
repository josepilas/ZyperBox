/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef ZYPEROS_ZYHOME_P281_H
#define ZYPEROS_ZYHOME_P281_H

/* A mains-powered box has removable controllers. The emergency Home chord
 * must survive an empty USB port at startup, later pairing and replacement,
 * using the same capability-based discovery as its launcher. */
#include "../src/device/p281_evdev.h"
#include "zychord.h"
#include <poll.h>

typedef struct {
	p281_evdev pad;
	zychord chord;
	bool dropped;
} zyhome_p281;

#define ZYHOME_P281_INIT { .pad = P281_EVDEV_INIT }

static inline void zyhome_p281_forget(zyhome_p281 *home)
{
	zychord_init(&home->chord);
	home->dropped = false;
}

static inline int zyhome_p281_scan(zyhome_p281 *home)
{
	int found = p281_evdev_scan_input(&home->pad, true);
	if (found == 2) zyhome_p281_forget(home);

	if (found > 0) fprintf(stderr, "zyhome: %s on %s\n", home->pad.navigation ? "navigation keyboard/remote" : "gamepad", home->pad.node);
	return found;
}

static inline int zyhome_p281_start(zyhome_p281 *home, const char *dev)
{
	zyhome_p281_forget(home);
	if (p281_evdev_start(&home->pad, dev) < 0) return -1;
	if (zyhome_p281_scan(home) < 0) { p281_evdev_stop(&home->pad); return -1; }
	if (home->pad.fd < 0) fprintf(stderr, "zyhome: waiting for a gamepad or navigation keyboard/remote\n");
	return 0;
}

/* Read nonblocking descriptors after a poll wake. Return one when the chord
 * is due, zero otherwise, or -1 for a watch/read error. Losing a controller
 * or an evdev report invalidates its whole chord, including a pending hold. */
static inline int zyhome_p281_update(zyhome_p281 *home, const dev_input *input, long now)
{
	struct input_event event;
	ssize_t length;
	int changes = p281_evdev_changes(&home->pad);

	if (changes < 0) return -1;
	if (changes & P281_EVDEV_REMOVED) {
		p281_evdev_close_pad(&home->pad);
		zyhome_p281_forget(home);
	}
	if ((changes & P281_EVDEV_SCAN) && zyhome_p281_scan(home) < 0) return -1;
	if (home->pad.fd < 0) return 0;
	while ((length = read(home->pad.fd, &event, sizeof event)) == (ssize_t)sizeof event) {
		zychord_btn button;

		if (event.type == EV_SYN && event.code == SYN_DROPPED) {
			zyhome_p281_forget(home);
			home->dropped = true;
		} else if (home->dropped) {
			if (event.type == EV_SYN && event.code == SYN_REPORT) home->dropped = false;
		} else if (event.type == EV_KEY && event.value != 2 &&
		           (button = zychord_btn_of(input, p281_evdev_key_code(&home->pad, event.code))) != ZC_NONE) {
			zychord_key(&home->chord, button == ZC_MENU, event.value != 0, now);
		}
	}
	if (length == 0 || (length < 0 && (errno == ENODEV || errno == EBADF))) {
		p281_evdev_close_pad(&home->pad);
		zyhome_p281_forget(home);
		return 0; /* The directory watch announces the next usable node. */
	}
	if (length > 0) { errno = EIO; return -1; }
	if (errno != EAGAIN && errno != EINTR) return -1;
	return zychord_due(&home->chord, now);
}

static inline int zyhome_p281_wait(zyhome_p281 *home, long now)
{
	struct pollfd fds[2] = { { .fd = home->pad.notify, .events = POLLIN } };
	nfds_t count = 1;

	if (home->pad.fd >= 0) fds[count++] = (struct pollfd){ .fd = home->pad.fd, .events = POLLIN };
	return poll(fds, count, zychord_wait(&home->chord, now));
}

#endif
