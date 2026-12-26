# SPDX-License-Identifier: GPL-3.0-or-later
# Chainload the raw BL33 at its linked address, as before.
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
