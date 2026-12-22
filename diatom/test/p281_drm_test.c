/* SPDX-License-Identifier: GPL-3.0-only */
/* Enumerating a render-only primary before the display must not select it.
 * The kernel registration order is deliberately reversed in the next case. */
#include <assert.h>
#include <errno.h>
#include <fcntl.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <xf86drm.h>
#include <xf86drmMode.h>

static drmDevice devices[2];
static char *nodes[2][DRM_NODE_MAX];
static drmVersion versions[2];
static drmModeRes resources;
static int closed[2], released, resource_frees, enumeration_error;
static bool modeset;

static int fake_devices(uint32_t flags, drmDevicePtr out[], int capacity)
{
	(void)flags;
	if (enumeration_error) return -enumeration_error;
	if (out) { assert(capacity == 2); out[0] = &devices[0]; out[1] = &devices[1]; }
	return 2;
}
static void fake_free_devices(drmDevicePtr out[], int count) { (void)out; assert(count == 2); released++; }
static int fake_open(const char *path, int flags, ...)
{
	assert(flags == (O_RDWR | O_CLOEXEC));
	return !strcmp(path, "/dev/dri/card0") ? 100 : 101;
}
static int fake_close(int fd) { assert(fd == 100 || fd == 101); closed[fd - 100]++; return 0; }
static drmVersionPtr fake_version(int fd) { return &versions[fd - 100]; }
static void fake_free_version(drmVersionPtr version) { (void)version; }
static drmModeRes *fake_resources(int fd)
{
	assert(!strcmp(versions[fd - 100].name, "meson"));
	return modeset ? &resources : NULL;
}
static void fake_free_resources(drmModeRes *res) { assert(res == &resources); resource_frees++; }

#define drmGetDevices2 fake_devices
#define drmFreeDevices fake_free_devices
#define drmGetVersion fake_version
#define drmFreeVersion fake_free_version
#define drmModeGetResources fake_resources
#define drmModeFreeResources fake_free_resources
#define open fake_open
#define close fake_close
#include "../port/p281_drm.h"

static void setup(bool reverse)
{
	memset(closed, 0, sizeof closed); released = resource_frees = enumeration_error = 0;
	nodes[0][DRM_NODE_PRIMARY] = "/dev/dri/card0";
	nodes[1][DRM_NODE_PRIMARY] = "/dev/dri/card1";
	for (int i = 0; i < 2; i++) {
		devices[i].nodes = nodes[i]; devices[i].available_nodes = 1 << DRM_NODE_PRIMARY;
		versions[i].name = (i == (reverse ? 0 : 1)) ? "meson" : "lima";
		versions[i].name_len = strlen(versions[i].name);
	}
	resources.count_connectors = resources.count_crtcs = 1;
	modeset = true;
}

int main(void)
{
	setup(false); assert(p281_drm_open() == 101);
	assert(closed[0] == 1 && closed[1] == 0 && released == 1 && resource_frees == 1);
	setup(true); assert(p281_drm_open() == 100);
	assert(closed[0] == 0 && closed[1] == 0 && released == 1 && resource_frees == 1);
	setup(false); modeset = false; assert(p281_drm_open() == -1 && errno == ENODEV);
	assert(closed[0] == 1 && closed[1] == 1 && released == 1);
	setup(false); versions[1].name = "lima"; versions[1].name_len = 4;
	assert(p281_drm_open() == -1 && errno == ENODEV && closed[0] == 1 && closed[1] == 1);
	setup(false); enumeration_error = EACCES;
	assert(p281_drm_open() == -1 && errno == EACCES && released == 0);
	puts("PASS Meson discovery in both node orders, missing KMS/driver, enumeration error and rejected descriptor cleanup");
	return 0;
}
