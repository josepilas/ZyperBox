/* SPDX-License-Identifier: GPL-3.0-only */
/* The display engine is Meson; Lima is a separate rendering device and
 * cannot answer KMS ioctls. Discover by driver, never by registration order. */
static int p281_drm_open(void)
{
	drmDevicePtr *devices;
	int count = drmGetDevices2(0, NULL, 0), found = -1, capacity;

	if (count < 0) { errno = -count; return -1; }
	if (!count) { errno = ENODEV; return -1; }
	capacity = count;
	devices = calloc((size_t)capacity, sizeof *devices);
	if (!devices) return -1;
	count = drmGetDevices2(0, devices, capacity);
	if (count < 0) { free(devices); errno = -count; return -1; }
	if (count > capacity) count = capacity;
	for (int i = 0; i < count && found < 0; i++) {
		drmVersionPtr version;
		drmModeRes *resources;
		int fd;

		if (!(devices[i]->available_nodes & (1 << DRM_NODE_PRIMARY))) continue;
		fd = open(devices[i]->nodes[DRM_NODE_PRIMARY], O_RDWR | O_CLOEXEC);
		if (fd < 0) continue;
		version = drmGetVersion(fd);
		if (!version || version->name_len != 5 || memcmp(version->name, "meson", 5)) {
			if (version) drmFreeVersion(version);
			close(fd);
			continue;
		}
		drmFreeVersion(version);
		resources = drmModeGetResources(fd);
		if (resources && resources->count_connectors && resources->count_crtcs) {
			fprintf(stderr, "p281: KMS display %s (meson)\n", devices[i]->nodes[DRM_NODE_PRIMARY]);
			found = fd;
		} else close(fd);
		if (resources) drmModeFreeResources(resources);
	}
	drmFreeDevices(devices, count);
	free(devices);
	if (found < 0) errno = ENODEV;
	return found;
}
