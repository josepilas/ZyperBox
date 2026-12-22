# SPDX-License-Identifier: GPL-3.0-or-later
# Ordinary SD entry under the stock GXL bootloader. A returned or missing
# script lets the caller continue its saved Android boot command.
echo "ZyperBox: starting mainline U-Boot from the SD card"
if fatload mmc 0:1 0x01000000 u-boot.ext; then
	dcache off
	icache off
	go 0x01000000
else
	echo "ZyperBox: cannot load /u-boot.ext from SD partition 1"
fi
echo "ZyperBox: SD boot did not start"
