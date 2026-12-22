/* SPDX-License-Identifier: GPL-3.0-or-later */
#include <alsa/asoundlib.h>
#include <stdio.h>
#include <string.h>

/* The GX sound card exposes the HDMI route as an enum; its reset state is
 * DISABLED. Select the named I2S route before any PCM clients start. */
int main(void)
{
	snd_ctl_t *ctl = NULL;
	snd_ctl_elem_id_t *id;
	snd_ctl_elem_info_t *info;
	snd_ctl_elem_value_t *value;
	unsigned item, count, old;
	int rc;
	snd_ctl_elem_id_alloca(&id);
	snd_ctl_elem_info_alloca(&info);
	snd_ctl_elem_value_alloca(&value);
	snd_ctl_elem_id_set_interface(id, SND_CTL_ELEM_IFACE_MIXER);
	snd_ctl_elem_id_set_name(id, "AIU HDMI CTRL SRC");
	snd_ctl_elem_info_set_id(info, id);
	rc = snd_ctl_open(&ctl, "hw:P230Q200", 0);
	if (rc < 0) goto fail;
	rc = snd_ctl_elem_info(ctl, info);
	if (rc < 0) goto fail;
	if (snd_ctl_elem_info_get_type(info) != SND_CTL_ELEM_TYPE_ENUMERATED || snd_ctl_elem_info_get_count(info) != 1) {
		rc = -EINVAL;
		goto fail;
	}
	snd_ctl_elem_value_set_id(value, id);
	rc = snd_ctl_elem_read(ctl, value);
	if (rc < 0) goto fail;
	old = snd_ctl_elem_value_get_enumerated(value, 0);
	count = snd_ctl_elem_info_get_items(info);
	for (item = 0; item < count; ++item) {
		snd_ctl_elem_info_set_item(info, item);
		rc = snd_ctl_elem_info(ctl, info);
		if (rc < 0) goto fail;
		if (!strcmp(snd_ctl_elem_info_get_item_name(info), "I2S")) break;
	}
	if (item == count) { rc = -ENOENT; goto fail; }
	snd_ctl_elem_value_set_enumerated(value, 0, item);
	rc = snd_ctl_elem_write(ctl, value);
	if (rc < 0) goto fail;
	rc = snd_ctl_elem_read(ctl, value);
	if (rc < 0) goto fail;
	if (snd_ctl_elem_value_get_enumerated(value, 0) != item) { rc = -EIO; goto fail; }
	printf("p281-audio: HDMI source %u -> I2S (%u)\n", old, item);
	snd_ctl_close(ctl);
	return 0;
fail:
	fprintf(stderr, "p281-audio: cannot select HDMI I2S: %s\n", snd_strerror(rc));
	if (ctl) snd_ctl_close(ctl);
	return 1;
}
