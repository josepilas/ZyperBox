# SPDX-License-Identifier: GPL-3.0-or-later
# Amlogic's factory GXL recovery_from_sdcard loads /aml_autoscript from
# mmc 0 before looking for recovery.img. Its MMC numbering is independent
# of mainline Linux's aliases. An existing multiboot setup looks for the
# same entry as /s905_autoscript, so the build installs both names.
#
# Chainload the raw, source-built BL33 at its linked entry address. The
# FIP belongs at card offset 512; it is not executable code for "go".
# This changes no factory environment and writes nothing to internal flash.
echo "ZyperBox: starting mainline U-Boot from the SD card"
if fatload mmc 0:1 0x01000000 u-boot.ext; then
	# Factory "go" calls the address without Linux-style cleanup. Mainline
	# armv8/start.S requires the MMU and both caches disabled at entry.
	dcache off
	icache off
	go 0x01000000
else
	echo "ZyperBox: cannot load /u-boot.ext from SD partition 1"
fi
echo "ZyperBox: SD boot did not start; factory recovery may follow"
