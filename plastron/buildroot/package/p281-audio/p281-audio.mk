P281_AUDIO_VERSION = local
P281_AUDIO_SITE = $(BR2_EXTERNAL_PX2_PATH)/package/p281-audio
P281_AUDIO_SITE_METHOD = local
P281_AUDIO_LICENSE = GPL-3.0+
P281_AUDIO_DEPENDENCIES = alsa-lib

define P281_AUDIO_BUILD_CMDS
	$(TARGET_CC) $(TARGET_CFLAGS) $(TARGET_LDFLAGS) -o $(@D)/p281-audio $(@D)/p281-audio.c -lasound
endef

define P281_AUDIO_INSTALL_TARGET_CMDS
	$(INSTALL) -D -m 0755 $(@D)/p281-audio $(TARGET_DIR)/usr/sbin/p281-audio
endef

$(eval $(generic-package))
