/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef ZYPEROS_P281_EVDEV_H
#define ZYPEROS_P281_EVDEV_H

/* The box has removable pads rather than a built-in joypad. Watch before
 * scanning, including /dev itself: devtmpfs need not have an input directory
 * until the first controller or keyboard appears. No timed rescans. Kept
 * separate from SDL so the same discovery path can be checked with real
 * inotify events and fake evdev capabilities. */
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <linux/input.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <sys/inotify.h>
#include <sys/ioctl.h>
#include <unistd.h>

#define P281_EVDEV_LONGS(max) (((max) + 8 * sizeof(unsigned long)) / (8 * sizeof(unsigned long)))
#define P281_EVDEV_BIT(bits, code) (((bits)[(code) / (8 * sizeof(unsigned long))] >> ((code) % (8 * sizeof(unsigned long)))) & 1UL)

typedef struct {
	struct input_absinfo range;
	int negative, positive;
	bool negative_down, positive_down;
} p281_evdev_mapping;

typedef struct {
	int fd, notify, dev_watch, input_watch;
	char directory[PATH_MAX], node[NAME_MAX + 1];
	unsigned long keys[P281_EVDEV_LONGS(KEY_MAX)];
	p281_evdev_mapping mapping[4]; /* hat X/Y, left/right analog triggers */
} p281_evdev;

#define P281_EVDEV_INIT { .fd = -1, .notify = -1, .dev_watch = -1, .input_watch = -1 }
enum { P281_EVDEV_SCAN = 1, P281_EVDEV_REMOVED = 2 };

static inline bool p281_evdev_node(const char *name)
{
	return !strncmp(name, "event", 5) && name[5] &&
	       strspn(name + 5, "0123456789") == strlen(name + 5);
}

static inline void p281_evdev_close_pad(p281_evdev *p)
{
	if (p->fd >= 0) close(p->fd);
	p->fd = -1;
	p->node[0] = '\0';
	memset(p->keys, 0, sizeof p->keys);
	memset(p->mapping, 0, sizeof p->mapping);
}

static inline void p281_evdev_stop(p281_evdev *p)
{
	p281_evdev_close_pad(p);
	if (p->notify >= 0) close(p->notify);
	p->notify = p->dev_watch = p->input_watch = -1;
}

static inline int p281_evdev_watch_input(p281_evdev *p)
{
	if (p->input_watch >= 0) return 0;
	p->input_watch = inotify_add_watch(p->notify, p->directory,
		IN_CREATE | IN_DELETE | IN_MOVED_TO | IN_MOVED_FROM | IN_ATTRIB |
		IN_DELETE_SELF | IN_MOVE_SELF);
	/* No input device has created this devtmpfs directory yet. The /dev
	 * watch will announce it; permission and resource errors are failures. */
	return p->input_watch >= 0 || errno == ENOENT ? 0 : -1;
}

static inline int p281_evdev_start(p281_evdev *p, const char *dev)
{
	int saved;

	if (snprintf(p->directory, sizeof p->directory, "%s/input", dev) >= (int)sizeof p->directory) {
		errno = ENAMETOOLONG;
		return -1;
	}
	p->notify = inotify_init1(IN_NONBLOCK | IN_CLOEXEC);
	if (p->notify < 0) return -1;
	p->dev_watch = inotify_add_watch(p->notify, dev,
		IN_CREATE | IN_DELETE | IN_MOVED_TO | IN_MOVED_FROM | IN_DELETE_SELF | IN_MOVE_SELF);
	if (p->dev_watch >= 0 && p281_evdev_watch_input(p) == 0) return 0;
	saved = errno;
	p281_evdev_stop(p);
	errno = saved;
	return -1;
}

/* Keep the selected controller until it goes away. Every event node is
 * eligible, with no event-number limit and no name/USB-ID assumption. */
static inline int p281_evdev_scan(p281_evdev *p)
{
	DIR *directory;
	struct dirent *entry;
	int error = 0, found = 0;

	if (p->fd >= 0) return 0;
	directory = opendir(p->directory);
	if (!directory) return errno == ENOENT ? 0 : -1;
	for (;;) {
		unsigned long keys[P281_EVDEV_LONGS(KEY_MAX)] = { 0 };
		char path[PATH_MAX];
		int fd;

		errno = 0;
		entry = readdir(directory);
		if (!entry) { error = errno; break; }
		if (!p281_evdev_node(entry->d_name)) continue;
		if (snprintf(path, sizeof path, "%s/%s", p->directory, entry->d_name) >= (int)sizeof path) {
			error = ENAMETOOLONG;
			break;
		}
		fd = open(path, O_RDONLY | O_NONBLOCK | O_CLOEXEC);
		if (fd < 0) continue; /* IN_ATTRIB announces a later permission change. */
		if (ioctl(fd, EVIOCGBIT(EV_KEY, sizeof keys), keys) >= 0 && P281_EVDEV_BIT(keys, BTN_SOUTH)) {
			p->fd = fd;
			memcpy(p->keys, keys, sizeof keys);
			snprintf(p->node, sizeof p->node, "%s", entry->d_name);
			found = 1;
			break;
		}
		close(fd);
	}
	closedir(directory);
	if (error) { errno = error; return -1; }
	return found;
}

/* One batch may contain remove+add for a new controller with the same
 * event number. Drain it before reopening, so an old IN_IGNORED cannot be
 * confused with a newly installed directory watch. */
static inline int p281_evdev_changes(p281_evdev *p)
{
	union { struct inotify_event align; char bytes[4096]; } buffer;
	ssize_t length;
	int changes = 0;

	while ((length = read(p->notify, buffer.bytes, sizeof buffer.bytes)) > 0) {
		for (size_t offset = 0; offset < (size_t)length;) {
			const struct inotify_event *event = (const void *)(buffer.bytes + offset);

			offset += sizeof *event + event->len;
			if (event->mask & IN_Q_OVERFLOW) {
				changes |= P281_EVDEV_REMOVED | P281_EVDEV_SCAN;
			} else if (event->wd == p->dev_watch) {
				if (event->mask & (IN_DELETE_SELF | IN_MOVE_SELF | IN_IGNORED)) {
					errno = ENODEV;
					return -1;
				}
				if (event->len && !strcmp(event->name, "input")) {
					changes |= P281_EVDEV_SCAN;
					if (event->mask & (IN_DELETE | IN_MOVED_FROM)) {
						if (p->input_watch >= 0 && inotify_rm_watch(p->notify, p->input_watch) < 0 && errno != EINVAL)
							return -1;
						p->input_watch = -1;
						changes |= P281_EVDEV_REMOVED;
					}
				}
			} else if (event->wd == p->input_watch) {
				if (event->mask & (IN_DELETE_SELF | IN_MOVE_SELF | IN_IGNORED)) {
					if ((event->mask & IN_MOVE_SELF) && inotify_rm_watch(p->notify, p->input_watch) < 0 && errno != EINVAL)
						return -1;
					p->input_watch = -1;
					changes |= P281_EVDEV_REMOVED | P281_EVDEV_SCAN;
				} else if (event->len && p281_evdev_node(event->name)) {
					changes |= P281_EVDEV_SCAN;
					if (!strcmp(event->name, p->node) &&
					    (event->mask & (IN_DELETE | IN_MOVED_FROM | IN_MOVED_TO)))
						changes |= P281_EVDEV_REMOVED;
				}
			}
		}
	}
	if (length < 0 && errno != EAGAIN && errno != EINTR) return -1;
	if (p281_evdev_watch_input(p) < 0) return -1;
	return changes;
}

/* The shared engine intentionally ignores sticks until both ranges are
 * known. Clear the previous pad's ranges as well as probing the new pad. */
static inline int p281_evdev_mapping_index(int code)
{
	switch (code) {
	case ABS_HAT0X: return 0;
	case ABS_HAT0Y: return 1;
	case ABS_Z: return 2;
	case ABS_RZ: return 3;
	default: return -1;
	}
}

static inline void p281_evdev_axes(p281_evdev *p, bool (*wanted)(int),
	void (*axis)(int, int, int, int, int))
{
	static const int negative[] = { BTN_DPAD_LEFT, BTN_DPAD_UP, -1, -1 };
	static const int positive[] = { BTN_DPAD_RIGHT, BTN_DPAD_DOWN, BTN_TL2, BTN_TR2 };
	unsigned long bits[P281_EVDEV_LONGS(ABS_MAX)] = { 0 };
	int code;

	memset(p->mapping, 0, sizeof p->mapping);
	if (p->fd >= 0 && ioctl(p->fd, EVIOCGBIT(EV_ABS, sizeof bits), bits) < 0)
		fprintf(stderr, "input: cannot query axes on %s: %s\n", p->node, strerror(errno));
	for (code = 0; code <= ABS_MAX; code++) {
		struct input_absinfo value;
		int mapped = p281_evdev_mapping_index(code);

		if (!wanted(code) && mapped < 0) continue;
		if (wanted(code)) axis(code, 0, 0, 0, 0);
		if (p->fd < 0 || !P281_EVDEV_BIT(bits, code)) continue;
		if (ioctl(p->fd, EVIOCGABS(code), &value) < 0) {
			fprintf(stderr, "input: cannot query axis %d on %s: %s\n", code, p->node, strerror(errno));
			continue;
		}
		if (wanted(code)) axis(code, value.value, value.minimum, value.maximum, value.flat);
		if (mapped >= 0) {
			p281_evdev_mapping *map = &p->mapping[mapped];

			map->range = value;
			map->negative = negative[mapped];
			map->positive = positive[mapped];
			/* xpad wireless reports both hats and digital D-pad keys;
			 * wired xpad reports hats alone. Keep one source per key. */
			if (map->negative >= 0 && P281_EVDEV_BIT(p->keys, map->negative)) map->negative = -1;
			if (map->positive >= 0 && P281_EVDEV_BIT(p->keys, map->positive)) map->positive = -1;
		}
		fprintf(stderr, "input: axis %d %d..%d, flat %d\n", code, value.minimum, value.maximum, value.flat);
	}
}

/* Linux's gamepad convention permits hat axes and analog triggers instead
 * of EV_KEY directions/triggers. The launcher uses buttons: hats use their
 * reported centre, triggers the half-range threshold used by SDL's normal
 * controller-to-button conversion. No device-specific threshold or timer. */
static inline bool p281_evdev_absolute(p281_evdev *p, int code, int value,
	void *context, void (*key)(void *, int, int))
{
	int index = p281_evdev_mapping_index(code);
	p281_evdev_mapping *map;
	int64_t position, centre;
	bool negative, positive;

	if (index < 0) return false;
	map = &p->mapping[index];
	if (map->range.maximum <= map->range.minimum) return false;
	position = (int64_t)value * 2;
	centre = (int64_t)map->range.minimum + map->range.maximum;
	negative = position < centre;
	positive = position > centre;
	if (map->negative >= 0 && negative != map->negative_down) {
		map->negative_down = negative;
		key(context, map->negative, negative);
	}
	if (map->positive >= 0 && positive != map->positive_down) {
		map->positive_down = positive;
		key(context, map->positive, positive);
	}
	return true;
}

static inline void p281_evdev_forget(p281_evdev *p)
{
	for (size_t i = 0; i < sizeof p->mapping / sizeof p->mapping[0]; i++)
		p->mapping[i].negative_down = p->mapping[i].positive_down = false;
}

#endif
