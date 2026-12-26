# SPDX-License-Identifier: GPL-3.0-or-later
# The factory AV-reset recovery path runs this script once. On the known
# GXL default bootcmd, install an SD-first cold-boot policy with Android
# fallback. Preserve any unrelated custom factory boot command.
# The ordinary s905_autoscript entry never saves the environment.
setenv zy_expected_bootcmd 'if test "${reboot_mode}" = "cold_boot"; then run zy_sd_bootcmd; fi; run zy_stock_bootcmd'
# Optional, one-boot diagnostics for vendor bootcmd variants. Fixed RAM
# 0x07000000..0x07002200 is below mainline's script/FDT/kernel buffers
# (0x08000000 and higher) and above both loaders at 0x01000000. Only the
# named boot-policy variables are exported; never the complete environment.
mw.l 0x07000000 0
if fatload mmc 0:1 0x07004000 zyfact.req 1; then
	mw.l 0x07000000 0 0x880
	mw.l 0x07000000 0x3146595a
	if env export -t -s 0x1000 0x07000100 bootcmd reboot_mode preboot switch_bootmode storeboot start_autoscript zy_stock_bootcmd zy_sd_bootcmd; then
		mw.l 0x07000008 1
	fi
	# Numeric fallback for factory builds without env export.
	if test "${bootcmd}" = "run storeboot"; then
		mw.l 0x07000010 1
	else
		if test "${bootcmd}" = "${zy_expected_bootcmd}"; then mw.l 0x07000010 2; else mw.l 0x07000010 3; fi
	fi
	if test "${reboot_mode}" = "cold_boot"; then mw.l 0x07000014 1;
	else
		if test "${reboot_mode}" = "normal"; then mw.l 0x07000014 2; else mw.l 0x07000014 3; fi
	fi
	printenv bootcmd reboot_mode preboot switch_bootmode storeboot start_autoscript zy_stock_bootcmd zy_sd_bootcmd
fi
if fatload mmc 0:1 ${loadaddr} zyperbox-autoboot.disable; then
	if test "${bootcmd}" = "${zy_expected_bootcmd}" && test "${zy_stock_bootcmd}" = "run storeboot"; then
		setenv bootcmd "${zy_stock_bootcmd}"
		setenv zy_stock_bootcmd
		setenv zy_sd_bootcmd
		setenv zy_expected_bootcmd
		if saveenv; then mw.l 0x07000004 4; echo "ZyperBox: restored factory boot preference"; else mw.l 0x07000004 5; echo "ZyperBox: environment save failed"; fi
	else
		mw.l 0x07000004 6
	fi
else
	if test "${bootcmd}" = "run storeboot"; then
		setenv zy_stock_bootcmd "${bootcmd}"
		setenv zy_sd_bootcmd 'if mmcinfo; then if fatload mmc 0:1 ${loadaddr} s905_autoscript; then autoscr ${loadaddr}; fi; fi'
		setenv bootcmd "${zy_expected_bootcmd}"
		setenv zy_expected_bootcmd
		if saveenv; then
			mw.l 0x07000004 1
			echo "ZyperBox: enabled cold SD boot with Android fallback"
		else
			mw.l 0x07000004 2
			setenv bootcmd "${zy_stock_bootcmd}"
			setenv zy_stock_bootcmd
			setenv zy_sd_bootcmd
			echo "ZyperBox: environment save failed; one-time SD boot"
		fi
	else
		mw.l 0x07000004 3
		echo "ZyperBox: existing boot preference retained"
	fi
fi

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
