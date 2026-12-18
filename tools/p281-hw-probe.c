/* SPDX-License-Identifier: GPL-3.0-only */
/* Optional bring-up logger: listen before loading the SDIO clock driver.
 * It never grabs input, writes a block device, or changes radio settings.
 * stdout belongs to the caller's diagnostic log. */
#include <errno.h>
#include <linux/netlink.h>
#include <poll.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/wait.h>
#include <unistd.h>
#include "../src/device/p281_evdev.h"

static void sdio_devices(void)
{
	DIR *d = opendir("/sys/bus/sdio/devices");
	struct dirent *e;
	if (!d) { perror("probe: open SDIO bus"); return; }
	while ((e = readdir(d))) {
		char path[PATH_MAX], line[128];
		FILE *f;
		if (e->d_name[0] == '.') continue;
		if (snprintf(path, sizeof path, "/sys/bus/sdio/devices/%s/uevent", e->d_name) >= (int)sizeof path) continue;
		f = fopen(path, "r");
		if (!f) { perror("probe: read SDIO identity"); continue; }
		while (fgets(line, sizeof line, f))
			printf("probe: sdio %s %s", e->d_name, line);
		fclose(f);
	}
	closedir(d);
}

static void pad_identity(p281_evdev *p)
{
	char name[128] = "";
	if (ioctl(p->fd, EVIOCGNAME(sizeof name), name) < 0) perror("probe: pad name");
	printf("probe: pad %s %s\nprobe: key capabilities", p->node, name);
	for (int code = 0; code <= KEY_MAX; code++)
		if (P281_EVDEV_BIT(p->keys, code)) printf(" %d", code);
	putchar('\n');
}

static int load_module(const char *name)
{
	int status;
	pid_t child = fork();
	if (child < 0) { perror("probe: fork modprobe"); return -1; }
	if (!child) {
		execl("/sbin/modprobe", "modprobe", name, (char *)NULL);
		perror("probe: exec modprobe"); _exit(127);
	}
	if (waitpid(child, &status, 0) < 0) { perror("probe: wait for modprobe"); return -1; }
	printf("probe: modprobe %s status %d\n", name, status);
	return WIFEXITED(status) && !WEXITSTATUS(status) ? 0 : -1;
}

int main(int argc, char **argv)
{
	p281_evdev pad = P281_EVDEV_INIT;
	struct sockaddr_nl address = { .nl_family = AF_NETLINK, .nl_groups = 1 };
	int net, kmsg, found;
	bool load_pwm = argc == 2 && !strcmp(argv[1], "--load-pwm");
	if (argc != 1 && !load_pwm) {
		fprintf(stderr, "usage: p281-hw-probe [--load-pwm]\n");
		return 2;
	}
	setvbuf(stdout, NULL, _IOLBF, 0);
	net = socket(AF_NETLINK, SOCK_DGRAM | SOCK_CLOEXEC, NETLINK_KOBJECT_UEVENT);
	if (net < 0 || bind(net, (struct sockaddr *)&address, sizeof address) < 0) {
		perror("probe: subscribe to kernel device events"); return 1;
	}
	if (p281_evdev_start(&pad, "/dev") < 0) { perror("probe: watch input"); return 1; }
	kmsg = open("/dev/kmsg", O_RDONLY | O_NONBLOCK | O_CLOEXEC);
	if (kmsg < 0) { perror("probe: open kernel log"); return 1; }
	puts("probe: listening for SDIO and gamepad events");
	if (load_pwm) {
		if (load_module("pwm_meson") < 0 || load_module("reset_gpio") < 0) return 1;
	}
	sdio_devices();
	found = p281_evdev_scan(&pad);
	if (found < 0) { perror("probe: scan pad"); return 1; }
	if (found) pad_identity(&pad);
	for (;;) {
		struct pollfd fds[] = {{ net, POLLIN, 0 }, { pad.notify, POLLIN, 0 }, { pad.fd, POLLIN, 0 }, { kmsg, POLLIN, 0 }};
		if (fsync(STDOUT_FILENO) < 0) { perror("probe: flush diagnostic log"); return 1; }
		if (poll(fds, 4, -1) < 0) { if (errno == EINTR) continue; perror("probe: poll"); return 1; }
		if (fds[3].revents & POLLIN) {
			char line[8192];
			ssize_t n;
			while ((n = read(kmsg, line, sizeof line - 1)) > 0) {
				line[n] = 0;
				if (strstr(line, "mmc") || strstr(line, "sdio") || strstr(line, "pwm") || strstr(line, "firmware"))
					printf("probe: kernel %s", line);
			}
			if (n < 0 && errno != EAGAIN && errno != EINTR) { perror("probe: kernel log read"); return 1; }
		}
		if (fds[0].revents & POLLIN) {
			char message[8192];
			ssize_t n = recv(net, message, sizeof message - 1, MSG_TRUNC);
			if (n < 0) { perror("probe: receive device event"); return 1; }
			if (n >= (ssize_t)sizeof message) { fputs("probe: truncated device event\n", stderr); return 1; }
			message[n] = 0;
			for (size_t at = 0; at < (size_t)n; at += strlen(message + at) + 1)
				if (!strcmp(message + at, "SUBSYSTEM=sdio")) { sdio_devices(); break; }
		}
		if (fds[1].revents & POLLIN) {
			int change = p281_evdev_changes(&pad);
			if (change < 0) { perror("probe: input changes"); return 1; }
			if (change & P281_EVDEV_REMOVED) { puts("probe: pad removed"); p281_evdev_close_pad(&pad); }
			found = p281_evdev_scan(&pad);
			if (found < 0) { perror("probe: rescan pad"); return 1; }
			if (found) pad_identity(&pad);
		}
		if (pad.fd >= 0 && (fds[2].revents & (POLLIN | POLLHUP | POLLERR))) {
			struct input_event e;
			ssize_t n;
			while ((n = read(pad.fd, &e, sizeof e)) == sizeof e)
				if (e.type == EV_KEY) printf("probe: key %u value %d\n", e.code, e.value);
			if (n < 0 && errno != EAGAIN && errno != ENODEV) { perror("probe: read pad"); return 1; }
			if (n > 0) { fputs("probe: short input event\n", stderr); return 1; }
			if (n == 0 || (n < 0 && errno == ENODEV)) p281_evdev_close_pad(&pad);
		}
	}
}
