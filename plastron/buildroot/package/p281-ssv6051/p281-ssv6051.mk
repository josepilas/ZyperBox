################################################################################
#
# p281-ssv6051: SDIO Wi-Fi on P281/P282 (3030:3030)
#
################################################################################

P281_SSV6051_VERSION = e3469b9f8f876ec0c14cb08819f4220a45969d62
P281_SSV6051_SITE = $(call github,rayhanorigin,SV6051-SV6051P-WiFi-driver-for-Amlogic-S905W-X96-Mini-with-DKMS-support,$(P281_SSV6051_VERSION))
# The compiled source headers give GPL-3.0-or-later; the module also
# declares Dual BSD/GPL. The wrapper repository's README says MIT.
P281_SSV6051_LICENSE = GPL-3.0+
P281_SSV6051_LICENSE_FILES = ssv6051-1.0/ssv6051-generic-wlan.c
P281_SSV6051_MODULE_SUBDIRS = ssv6051-1.0
P281_SSV6051_MODULE_MAKE_OPTS = KBUILD_TOP=$(@D)/ssv6051-1.0

# The upstream GitHub archive contains a DKMS backup. Discard the shipped
# build products so the module always comes from this image's kernel/toolchain.
define P281_SSV6051_UNPACK_DRIVER
	$(TAR) -xf $(@D)/ssv6051-dkms-master-backup.tar.gz -C $(@D)
	find $(@D)/ssv6051-1.0 -type f \( -name '*.o' -o -name '*.ko' \
		-o -name '*.cmd' -o -name '*.mod' -o -name '*.mod.c' \
		-o -name Module.symvers -o -name modules.order \) -delete
endef
P281_SSV6051_POST_EXTRACT_HOOKS += P281_SSV6051_UNPACK_DRIVER

# Firmware redistribution permission was not located. The firmware loader
# follows the link to the card owner's own blob; the driver's configuration
# is generated in RAM from the owner's cfg by the startup script.
define P281_SSV6051_INSTALL_TARGET_CMDS
	mkdir -p $(TARGET_DIR)/lib/firmware
	ln -sfn /mnt/SDCARD/Firmware/ssv6051/ssv6051-sw.bin $(TARGET_DIR)/lib/firmware/ssv6051-sw.bin
	ln -sfn /run/p281-ssv6051-wifi.cfg $(TARGET_DIR)/lib/firmware/ssv6051-wifi.cfg
endef

$(eval $(kernel-module))
$(eval $(generic-package))
