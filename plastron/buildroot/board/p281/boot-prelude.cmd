# The P281's part of boot.scr; board/zyperos/bootstate.cmd (which slot
# boots, the same on every board) and board/p281/boot-slots.cmd follow. The
# addresses are U-Boot's own for Amlogic (include/configs/meson64.h), not
# this board's guess; the R36S's prelude (board/r36s/boot-prelude.cmd) says
# why each line is what it is for its board.
#
# The boards: a card starts either the P281's tree (mainline's own,
# meson-gxl-s905w-p281.dtb) or the P282's (meson-gxl-s905w-p282-zyperos.dtb,
# board/p281/dts), by zy_board= in p281-boot.txt: the two differ in the
# Wi-Fi module and the storage, and which tree a box needs is the first
# test's question (docs/devices/p281.md, "The two boards"). A P281 tree
# boots a P282, so the P281 is the default.
setenv kernel_addr_r 0x08080000
setenv fdt_addr_r 0x08008000
# An explicitly requested factory diagnostic survives chainloading even
# when the vendor U-Boot lacks FAT write support. Write our own bounded
# report (zyline.bin), leaving the vendor's direct zyfact.bin intact.
# A missing handoff is recorded distinctly from a successful handoff.
mw.l 0x07004000 0
if load ${devtype} ${devnum}:${distro_bootpart} 0x07004000 /zyfact.req 0x200 && itest.b *0x07004000 == 0x31; then
	if itest.l *0x07000000 != 0x3146595a; then
		mw.l 0x07000000 0 0x880
		mw.l 0x07000000 0x3146595a
		mw.l 0x07000004 8
		mw.l 0x07000018 3
		mw.l 0x0700001c 3
		echo "ZyperBox: no factory diagnostic handoff"
	fi
	if fatwrite ${devtype} ${devnum}:${distro_bootpart} 0x07000000 /zyline.bin 0x2200; then
		echo "ZyperBox: wrote mainline boot diagnostic"
	else
		echo "ZyperBox: failed to write mainline boot diagnostic"
	fi
	mw.l 0x07000000 0
fi
# The kernel's P281/P282 tree aliases mmc0 to the SD controller at
# d0072000 and mmc1 to the internal eMMC controller at d0074000. These are
# Linux aliases, not the factory U-Boot's controller numbers. A NAND box
# may have no mmcblk1 at all. Keep the override for a tester's own tree.
setenv zy_root /dev/mmcblk0p
setenv zy_board p281
setenv zy_dtb
# The serial console (the AO UART, ttyAML0 at 115200) is the first cards'
# way in: docs/devices/p281.md, "The serial console". console=tty0 beside
# it, so the HDMI display shows the kernel's words too. panic=10, so a
# start that stops anywhere restarts the card. The display's mode is fixed
# to 1280x720@60 and forced on ('e', with no display plugged), so the
# launcher's canvas, the boot animation's frames and the Shader list's
# pictures are the same on every TV: the connector is the dw-hdmi bridge's
# HDMI-A-1 (drivers/gpu/drm/meson/meson_dw_hdmi.c), the driver runs 480i to
# 1080p60. A TV of another shape is told nothing: the launcher draws on as
# the mode it is given (src/device/p281.c says so in its log).
# The GXBB driver has no shutdown callback. The watchdog core's reboot
# notifier stops hardware watchdogs on an orderly halt/power-off.
setenv zy_args "rootfstype=squashfs ro rootwait console=ttyAML0,115200 console=tty0 video=HDMI-A-1:1280x720@60e panic=10 loglevel=7 watchdog.stop_on_reboot=1"
# The tester's own settings, KEY=VALUE lines (zy_board=, zy_dtb=, zy_root=,
# zy_args=), read over the ones above. Loaded where the kernel goes next,
# as nothing else is there yet, the R36S's way (board/r36s/boot-prelude.cmd).
if load ${devtype} ${devnum}:${distro_bootpart} ${kernel_addr_r} /p281-boot.txt; then
	env import -t ${kernel_addr_r} ${filesize}
fi
# zy_board=p282 picks the P282's tree, unless the tester named a tree of
# their own (zy_dtb), which wins either way
if test -z "${zy_dtb}"; then
	if test "${zy_board}" = "p282"; then
		setenv zy_dtb meson-gxl-s905w-p282-zyperos.dtb
	else
		setenv zy_dtb meson-gxl-s905w-p281.dtb
	fi
fi
