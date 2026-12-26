# SPDX-License-Identifier: GPL-3.0-or-later
# The factory AV-reset recovery path runs this script once. On the known
# GXL default bootcmd, install an SD-first cold-boot policy with Android
# fallback. Preserve any unrelated custom factory boot command.
# Shared capture and chainload fragments are assembled by prepare-p281-boot.sh.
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
