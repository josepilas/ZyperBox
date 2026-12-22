# SPDX-License-Identifier: GPL-3.0-or-later
# The factory AV-reset recovery path runs this script once. On the known
# GXL default bootcmd, install an SD-first cold-boot policy with Android
# fallback. Preserve any unrelated custom factory boot command.
# The ordinary s905_autoscript entry never saves the environment.
setenv zy_expected_bootcmd 'if test "${reboot_mode}" = "cold_boot"; then run zy_sd_bootcmd; fi; run zy_stock_bootcmd'
if fatload mmc 0:1 ${loadaddr} zyperbox-autoboot.disable; then
	if test "${bootcmd}" = "${zy_expected_bootcmd}" && test "${zy_stock_bootcmd}" = "run storeboot"; then
		setenv bootcmd "${zy_stock_bootcmd}"
		setenv zy_stock_bootcmd
		setenv zy_sd_bootcmd
		setenv zy_expected_bootcmd
		if saveenv; then echo "ZyperBox: restored factory boot preference"; else echo "ZyperBox: environment save failed"; fi
	fi
else
	if test "${bootcmd}" = "run storeboot"; then
		setenv zy_stock_bootcmd "${bootcmd}"
		setenv zy_sd_bootcmd 'if mmcinfo; then if fatload mmc 0:1 ${loadaddr} s905_autoscript; then autoscr ${loadaddr}; fi; fi'
		setenv bootcmd "${zy_expected_bootcmd}"
		setenv zy_expected_bootcmd
		if saveenv; then
			echo "ZyperBox: enabled cold SD boot with Android fallback"
		else
			setenv bootcmd "${zy_stock_bootcmd}"
			setenv zy_stock_bootcmd
			setenv zy_sd_bootcmd
			echo "ZyperBox: environment save failed; one-time SD boot"
		fi
	else
		echo "ZyperBox: existing boot preference retained"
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
