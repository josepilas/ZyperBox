/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef ZYPEROS_P281_POWER_H
#define ZYPEROS_P281_POWER_H

#include <errno.h>
#include <limits.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

/* Commit the launcher's restart flag only after its complete target was
 * written. A failed request must leave the running session intact. */
static inline bool p281_android_request(const char *flag)
{
	char temporary[PATH_MAX];
	int fd, error = 0;
	ssize_t n;
	if (snprintf(temporary, sizeof temporary, "%s.android.XXXXXX", flag) >= (int)sizeof temporary) {
		errno = ENAMETOOLONG;
		return false;
	}
	fd = mkstemp(temporary);
	if (fd < 0) return false;
	n = write(fd, "android\n", 8);
	if (n != 8) error = n < 0 ? errno : EIO;
	if (!error && fsync(fd) < 0) error = errno;
	if (close(fd) < 0 && !error) error = errno;
	if (!error && rename(temporary, flag) < 0) error = errno;
	if (error) {
		if (unlink(temporary) < 0) perror("power: remove incomplete Android restart request");
		errno = error;
		return false;
	}
	return true;
}
#endif
