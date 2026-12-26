# SPDX-License-Identifier: GPL-3.0-or-later
# Shared prefix for both factory entry scripts.
setenv zy_expected_bootcmd 'if test "${reboot_mode}" = "cold_boot"; then run zy_sd_bootcmd; fi; run zy_stock_bootcmd'
# Optional boot diagnostics for vendor bootcmd variants. Fixed RAM
# 0x07000000..0x07002200 is below mainline's script/FDT/kernel buffers
# (0x08000000 and higher) and above both loaders at 0x01000000. Only the
# named boot-policy variables are exported; never the complete environment.
mw.l 0x07000000 0
mw.l 0x07004000 0
if fatload mmc 0:1 0x07004000 zyfact.req 0x200 && itest.b *0x07004000 == 0x31; then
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
