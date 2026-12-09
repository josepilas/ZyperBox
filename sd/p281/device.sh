#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# The P281's part of ZyperOS's card script: sourced by launch.sh
# (sd/zyperos/launch.sh) before anything else, never run. mk/payload.sh puts
# it beside launch.sh as ZyperOS/device.sh.
#
# A box, not a handheld (docs/devices/p281.md): mains power (no battery, no
# charger), HDMI out (the TV's light and loudness are the TV's), no buttons
# of its own (a USB gamepad), and no radio of its own on most boards (the
# S905W boxes' SDIO Wi-Fi chips have no mainline driver; a USB adapter
# works, as the Pixel 2's does).
export USERDATA_PATH=$SDCARD/.userdata/p281

# What it has of launch.sh's features (launch.sh lists them all): the
# R36S's first card's own two, no more until a tester has tried each on a
# box (docs/porting.md step 1)
HAS_ZYHOME=1       # MENU+START held: zyhome reads its MENU from src/device/p281_input.h
# No ports, no PortMaster, no portkeys: none tried on a box yet
# No USB Drive (HAS_USBDRIVE): the box's USB ports are host ports, there is
# no gadget to become a drive
# No off-pending marker (HAS_OFF_PENDING): no charger that could come in
# while the box powers off - the wall is the wall

# The boot partition, read-only: the card's first partition. Which mmc
# device the card is is the first start's own question (boot-prelude.cmd
# guesses mmcblk1, the SD card behind the eMMC): this reads the partition
# the kernel named on its line, as the boot script's zy_root says it
# (board/p281/boot-prelude.cmd, p281-boot.txt overrides it)
device_boot_mount() {
	root=$(cat /proc/cmdline 2> /dev/null | tr ' ' '\n' | sed -n 's/^root=//p' | head -1)
	[ -n "$root" ] || root=/dev/mmcblk1p1
	part=$(echo "$root" | sed 's/[0-9]*$//')1
	mkdir -p /tmp/zyperos-boot &&
		mount -t vfat -o ro,noatime,nosuid,nodev "$part" /tmp/zyperos-boot 2> /dev/null &&
		BOOT_DIR=/tmp/zyperos-boot
}
device_boot_unmount() { umount /tmp/zyperos-boot 2> /dev/null; }

WIFI_DOWN="no adapter, or it did not come up"

# Wi-Fi follows a USB adapter as it comes and goes, as on the Pixel 2 (the
# box's own SDIO chips have no mainline driver; docs/devices/p281.md,
# "Wi-Fi")
wifi_follow() {
	i=0
	while [ $i -lt 200 ] && pidof splash > /dev/null; do
		sleep 0.1
		i=$((i + 1))
	done
	had=
	while : ; do
		if [ -d /sys/class/net/wlan0 ]; then
			if [ -z "$had" ]; then
				had=1
				boot_env
				[ "$WIFI" = 1 ] && wifi_on &
			fi
		elif [ -n "$had" ]; then
			had=
			/etc/init.d/wpa_supplicant stop > /dev/null 2>&1
		fi
		sleep 2
	done
}
device_radios() { wifi_follow; }

# What a test card's log needs to say about the box it runs on (the first
# card's questions, WORKLOG.md Phase 5): which tree booted, the kernel's
# lines about the display, the mmc devices (which one is the card, which the
# eMMC or the NAND), the input devices with their names and capability
# bitmaps (which gamepad answered, and which codes and axes it can send - a
# pad without the face keys the launcher maps shows at once), the Wi-Fi
# bus's devices, and the sound card. What the log cannot say - the order a
# pad sends A and B in, each axis's range and flat - evtest answers over
# the cable or the console, and the card carries it (p281_defconfig). In
# the background: nothing waits on it
device_log() {
	{
		echo "p281: model $(tr -d '\0' < /proc/device-tree/model 2> /dev/null)"
		echo "p281: cmdline $(cat /proc/cmdline 2> /dev/null)"
		ls /dev/mmcblk* 2> /dev/null | sed 's/^/p281: card /'
		dmesg 2> /dev/null | grep -iE 'meson|hdmi|lima|drm|mmc[0-9]|nand|aiu|snd|scpi|thermal' |
			sed 's/^/kernel: /'
		# N: the name; B: the kernel's capability bitmaps (EV, KEY,
		# ABS - which codes and axes the device can send); H: the
		# handlers. The bitmaps are read as hex, a bit a code: the
		# launcher's face keys are BTN_SOUTH/EAST/WEST/NORTH, bits
		# 304-307 of KEY
		grep -E '^(N|B|H):' /proc/bus/input/devices 2> /dev/null | sed 's/^/p281: input /'
		# The SDIO bus, where a board's own Wi-Fi module sits: which chip
		# answers there is the first card's question (an AP6330 would,
		# brcmfmac; the SSV and Realtek ones have no mainline driver)
		for d in /sys/bus/sdio/devices/*; do
			[ -f "$d/vendor" ] && echo "p281: sdio $(basename "$d") vendor $(cat "$d/vendor" 2> /dev/null) device $(cat "$d/device" 2> /dev/null)"
		done 2> /dev/null
		# The sound card, and its devices: whether the AIU came up, and
		# whether HDMI has any control at all (the pass-through the
		# launcher's levels expect, src/device/p281.c)
		cat /proc/asound/cards 2> /dev/null | sed 's/^/p281: sound /'
		ls /dev/snd 2> /dev/null | sed 's/^/p281: snd /'
	} >> "$LOG" 2>&1 &
}
