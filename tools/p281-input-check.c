/* SPDX-License-Identifier: GPL-3.0-only */
/* P281's actual evdev discovery and axis decoder, using real inotify on a
 * temporary /dev tree and fake ioctl capabilities/ranges (no uinput/root).
 * Linux: cc -std=c11 -D_GNU_SOURCE -Wall -Wextra -Werror \
 *   tools/p281-input-check.c -o /tmp/p281-input-check && /tmp/p281-input-check
 */
#include <assert.h>
#include <fcntl.h>
#include <linux/input.h>
#include <poll.h>
#include <stdarg.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/stat.h>
#include <unistd.h>

static int fake_open(const char *, int, ...);
static int fake_ioctl(int, unsigned long, ...);
#define open fake_open
#define ioctl fake_ioctl
#include "../src/device/p281_evdev.h"
#undef open
#undef ioctl

enum { KEYBOARD, WIRED, WIRELESS, BUTTONS_ONLY, OFFSET_TRIGGERS };
typedef struct { dev_t dev; ino_t ino; int kind; bool available; } fake_device;
static fake_device devices[16];
static int device_count;
static char input_directory[PATH_MAX];
static struct input_absinfo axes[ABS_CNT];
static bool axis_known[ABS_CNT];

static fake_device *device_of(int fd)
{
	struct stat info;

	assert(fstat(fd, &info) == 0);
	for (int i = device_count - 1; i >= 0; i--)
		if (devices[i].dev == info.st_dev && devices[i].ino == info.st_ino) return &devices[i];
	assert(!"unregistered fake evdev node");
	return NULL;
}

static int fake_open(const char *path, int flags, ...)
{
	int fd = open(path, flags);

	if (fd >= 0 && !device_of(fd)->available) { close(fd); errno = EACCES; return -1; }
	return fd;
}

static void bit(void *bits, int code)
{
	((unsigned long *)bits)[code / (8 * sizeof(unsigned long))] |= 1UL << (code % (8 * sizeof(unsigned long)));
}

static int fake_ioctl(int fd, unsigned long request, ...)
{
	fake_device *device = device_of(fd);
	va_list args;
	void *out;
	unsigned long number = _IOC_NR(request);

	va_start(args, request);
	out = va_arg(args, void *);
	va_end(args);
	memset(out, 0, _IOC_SIZE(request));
	if (number == _IOC_NR(EVIOCGBIT(EV_KEY, 0))) {
		bit(out, device->kind == KEYBOARD ? KEY_A : BTN_SOUTH);
		if (device->kind == WIRELESS) {
			bit(out, BTN_DPAD_LEFT); bit(out, BTN_DPAD_RIGHT);
			bit(out, BTN_DPAD_UP); bit(out, BTN_DPAD_DOWN);
		}
		return 0;
	}
	if (number == _IOC_NR(EVIOCGBIT(EV_ABS, 0))) {
		if (device->kind != KEYBOARD && device->kind != BUTTONS_ONLY) {
			const int codes[] = { ABS_X, ABS_Y, ABS_RX, ABS_RY, ABS_HAT0X, ABS_HAT0Y, ABS_Z, ABS_RZ };
			for (size_t i = 0; i < sizeof codes / sizeof codes[0]; i++) bit(out, codes[i]);
		}
		return 0;
	}
	if (number >= _IOC_NR(EVIOCGABS(0)) && number <= _IOC_NR(EVIOCGABS(ABS_MAX))) {
		int code = number - _IOC_NR(EVIOCGABS(0));
		struct input_absinfo value = { .minimum = -32768, .maximum = 32767, .flat = 128 };

		if (code == ABS_X) value.value = 8192;
		if (code == ABS_HAT0X || code == ABS_HAT0Y)
			value = (struct input_absinfo){ .minimum = -1, .maximum = 1 };
		if (code == ABS_Z || code == ABS_RZ)
			value = (struct input_absinfo){ .minimum = 0, .maximum = 255 };
		if (device->kind == OFFSET_TRIGGERS && (code == ABS_Z || code == ABS_RZ))
			value = (struct input_absinfo){ .value = 100, .minimum = 100, .maximum = 1100 };
		memcpy(out, &value, sizeof value);
		return 0;
	}
	errno = EINVAL;
	return -1;
}

static fake_device *node(const char *name, int kind, bool available)
{
	char path[PATH_MAX];
	struct stat info;
	int fd;

	assert(snprintf(path, sizeof path, "%s/%s", input_directory, name) < (int)sizeof path);
	fd = open(path, O_CREAT | O_EXCL | O_WRONLY, 0600);
	assert(fd >= 0);
	assert(fstat(fd, &info) == 0);
	close(fd);
	assert(device_count < (int)(sizeof devices / sizeof devices[0]));
	devices[device_count] = (fake_device){ info.st_dev, info.st_ino, kind, available };
	return &devices[device_count++];
}

static void remove_node(const char *name)
{
	char path[PATH_MAX];

	assert(snprintf(path, sizeof path, "%s/%s", input_directory, name) < (int)sizeof path);
	assert(unlink(path) == 0);
}

static int changes(p281_evdev *pad)
{
	struct pollfd event = { .fd = pad->notify, .events = POLLIN };
	int result;

	/* The filesystem operation has completed: readiness comes from its
	 * queued notification, with no sleep or periodic device search. */
	assert(poll(&event, 1, 0) == 1 && (event.revents & POLLIN));
	result = p281_evdev_changes(pad);
	assert(result >= 0 && (result & P281_EVDEV_SCAN));
	return result;
}

static bool wanted(int code) { return code == ABS_X || code == ABS_Y || code == ABS_RX || code == ABS_RY; }
static void axis(int code, int value, int min, int max, int flat)
{
	axis_known[code] = max > min;
	axes[code] = (struct input_absinfo){ .value = value, .minimum = min, .maximum = max, .flat = flat };
}

typedef struct { bool down[KEY_CNT]; int edges; } mapped_keys;
static void key(void *context, int code, int value)
{
	mapped_keys *keys = context;

	assert(code >= 0 && code < KEY_CNT);
	assert(keys->down[code] != (bool)value);
	keys->down[code] = value;
	keys->edges++;
}

static void mapping_checks(p281_evdev *pad)
{
	mapped_keys keys = { 0 };

	assert(!p281_evdev_absolute(pad, ABS_X, 100, &keys, key));
	assert(p281_evdev_absolute(pad, ABS_HAT0X, -1, &keys, key));
	assert(keys.down[BTN_DPAD_LEFT] && !keys.down[BTN_DPAD_RIGHT]);
	p281_evdev_absolute(pad, ABS_HAT0X, 1, &keys, key);
	assert(!keys.down[BTN_DPAD_LEFT] && keys.down[BTN_DPAD_RIGHT]);
	p281_evdev_absolute(pad, ABS_HAT0X, 0, &keys, key);
	assert(!keys.down[BTN_DPAD_LEFT] && !keys.down[BTN_DPAD_RIGHT]);
	p281_evdev_absolute(pad, ABS_HAT0Y, -1, &keys, key);
	assert(keys.down[BTN_DPAD_UP]);
	p281_evdev_absolute(pad, ABS_HAT0Y, 1, &keys, key);
	assert(!keys.down[BTN_DPAD_UP] && keys.down[BTN_DPAD_DOWN]);
	p281_evdev_absolute(pad, ABS_HAT0Y, 0, &keys, key);
	assert(!keys.down[BTN_DPAD_DOWN]);
	for (int trigger = 0; trigger < 2; trigger++) {
		int code = trigger ? ABS_RZ : ABS_Z, button = trigger ? BTN_TR2 : BTN_TL2;

		p281_evdev_absolute(pad, code, 127, &keys, key);
		assert(!keys.down[button]);
		p281_evdev_absolute(pad, code, 128, &keys, key);
		assert(keys.down[button]);
		p281_evdev_absolute(pad, code, 255, &keys, key);
		p281_evdev_absolute(pad, code, 0, &keys, key);
		assert(!keys.down[button]);
	}
	p281_evdev_absolute(pad, ABS_HAT0X, -1, &keys, key);
	memset(&keys, 0, sizeof keys); /* the launcher's queue/engine flush */
	p281_evdev_forget(pad);
	p281_evdev_absolute(pad, ABS_HAT0X, -1, &keys, key);
	assert(keys.down[BTN_DPAD_LEFT] && keys.edges == 1);
	p281_evdev_absolute(pad, ABS_HAT0X, 0, &keys, key);
}

int main(void)
{
	char dev[] = "/tmp/zyperbox-input-XXXXXX", old[PATH_MAX], renamed[PATH_MAX];
	p281_evdev pad = P281_EVDEV_INIT;
	fake_device *waiting;
	mapped_keys keys = { 0 };
	int selected;

	assert(mkdtemp(dev));
	assert(snprintf(input_directory, sizeof input_directory, "%s/input", dev) < (int)sizeof input_directory);
	assert(p281_evdev_start(&pad, dev) == 0);
	assert(pad.notify >= 0 && pad.input_watch < 0 && p281_evdev_scan(&pad) == 0);
	assert(mkdir(input_directory, 0700) == 0);
	node("event64", KEYBOARD, true);
	changes(&pad);
	assert(pad.input_watch >= 0 && p281_evdev_scan(&pad) == 0);
	/* Rii receiver mode change: the keyboard disappears and a newly
	 * enumerated xpad arrives after the launcher's initial scan. */
	remove_node("event64");
	node("event64", WIRED, true);
	changes(&pad);
	assert(p281_evdev_scan(&pad) == 1 && !strcmp(pad.node, "event64"));
	p281_evdev_axes(&pad, wanted, axis);
	assert(axis_known[ABS_X] && axis_known[ABS_Y] && axis_known[ABS_RX] && axis_known[ABS_RY]);
	assert(axes[ABS_X].value == 8192 && axes[ABS_X].minimum == -32768 && axes[ABS_X].maximum == 32767 && axes[ABS_X].flat == 128);
	mapping_checks(&pad);
	selected = pad.fd;
	node("event0", BUTTONS_ONLY, true);
	changes(&pad);
	assert(p281_evdev_scan(&pad) == 0 && pad.fd == selected && !strcmp(pad.node, "event64"));
	remove_node("event64");
	assert(changes(&pad) & P281_EVDEV_REMOVED);
	p281_evdev_close_pad(&pad);
	assert(p281_evdev_scan(&pad) == 1 && !strcmp(pad.node, "event0"));
	p281_evdev_axes(&pad, wanted, axis);
	assert(!axis_known[ABS_X] && !axis_known[ABS_Y] && !axis_known[ABS_RX] && !axis_known[ABS_RY]);
	assert(!p281_evdev_absolute(&pad, ABS_Z, 255, &keys, key));
	remove_node("event0");
	assert(changes(&pad) & P281_EVDEV_REMOVED);
	p281_evdev_close_pad(&pad);
	assert(p281_evdev_scan(&pad) == 0);
	waiting = node("event5", WIRELESS, false);
	changes(&pad);
	assert(p281_evdev_scan(&pad) == 0);
	waiting->available = true;
	assert(snprintf(old, sizeof old, "%s/event5", input_directory) < (int)sizeof old);
	assert(chmod(old, 0640) == 0);
	changes(&pad); /* IN_ATTRIB, without a new create event. */
	assert(p281_evdev_scan(&pad) == 1);
	p281_evdev_axes(&pad, wanted, axis);
	p281_evdev_absolute(&pad, ABS_HAT0X, -1, &keys, key);
	p281_evdev_absolute(&pad, ABS_HAT0Y, 1, &keys, key);
	assert(keys.edges == 0); /* wireless digital D-pad is not duplicated */
	assert(snprintf(renamed, sizeof renamed, "%s/event130", input_directory) < (int)sizeof renamed);
	assert(rename(old, renamed) == 0);
	assert(changes(&pad) & P281_EVDEV_REMOVED);
	p281_evdev_close_pad(&pad);
	assert(p281_evdev_scan(&pad) == 1 && !strcmp(pad.node, "event130"));
	remove_node("event130");
	assert(rmdir(input_directory) == 0);
	assert(changes(&pad) & P281_EVDEV_REMOVED);
	p281_evdev_close_pad(&pad);
	assert(pad.input_watch < 0 && p281_evdev_scan(&pad) == 0);
	assert(mkdir(input_directory, 0700) == 0);
	node("event777", OFFSET_TRIGGERS, true);
	changes(&pad);
	assert(p281_evdev_scan(&pad) == 1 && !strcmp(pad.node, "event777"));
	p281_evdev_axes(&pad, wanted, axis);
	p281_evdev_absolute(&pad, ABS_Z, 600, &keys, key);
	assert(!keys.down[BTN_TL2]);
	p281_evdev_absolute(&pad, ABS_Z, 601, &keys, key);
	assert(keys.down[BTN_TL2]);
	p281_evdev_absolute(&pad, ABS_Z, 100, &keys, key);
	assert(!keys.down[BTN_TL2]);
	p281_evdev_stop(&pad);
	remove_node("event777");
	assert(rmdir(input_directory) == 0 && rmdir(dev) == 0);
	puts("P281 input: late discovery, receiver mode changes, attrib, removal, replacement, ranges, hats and triggers passed");
	return 0;
}
