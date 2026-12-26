# SPDX-License-Identifier: GPL-3.0-or-later
# Shared suffix records the result before chainloading raw U-Boot.
if itest.l *0x07000000 == 0x3146595a; then
	if env export -t -s 0x1000 0x07001100 bootcmd reboot_mode preboot switch_bootmode storeboot start_autoscript zy_stock_bootcmd zy_sd_bootcmd; then
		mw.l 0x0700000c 1
	fi
	# Some factory builds omit fatwrite. The mainline boot script also
	# reads the bounded handoff and writes it to the same SD file.
	mw.l 0x07000018 1
	if fatwrite mmc 0:1 0x07000000 zyfact.bin 0x2200; then
		echo "ZyperBox: wrote factory boot diagnostic"
	else
		mw.l 0x07000018 2
		echo "ZyperBox: factory diagnostic deferred to mainline"
	fi
fi
