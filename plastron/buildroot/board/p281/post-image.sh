#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
# Assemble out/p281-sdcard.img: the Pixel 2's way (board/px2/post-image.sh),
# with the P281's own bootloader, boot script, device trees and boot
# partition. The bootloader is mainline U-Boot in Amlogic's FIP form, made
# by make p281-bootloader (scripts/build-p281-bootloader.sh,
# scripts/pack-p281-bootloader.sh) into the build volume's p281-bootloader.
# It is not committed beside this script, as the Brick's and the Pixel 2's
# are: its FIP half is Amlogic confidential under an SLA and may not be
# redistributed (LICENSING.md). Whether it starts a box is the first thing
# a test card tells (docs/devices/p281.md, "The bootloader").
set -eu
BOARD_DIR=$(dirname "$0")
BOOTLOADER=${P281_BOOTLOADER:-/work/p281-bootloader/u-boot-p281.bin}
RAW_UBOOT=${P281_RAW_UBOOT:-/work/p281-bootloader/u-boot.bin}
python3 "$BR2_EXTERNAL_PX2_PATH/../scripts/check-p281-kernel.py" \
	"$BINARIES_DIR/Image" "$BOARD_DIR/linux-p281.fragment"

if [ ! -f "$BOOTLOADER" ]; then
	echo "post-image: no $BOOTLOADER: make p281-bootloader first. The" \
		"P281's first stage is mainline U-Boot wrapped into Amlogic's FIP" \
		"format, whose source is Amlogic confidential under an SLA and may" \
		"not be committed or redistributed (LICENSING.md)." >&2
	exit 1
fi
cp "$BOOTLOADER" "$BINARIES_DIR/"
cp "$BOARD_DIR/p281-boot.txt" "$BINARIES_DIR/"
# The factory loader on internal flash runs before the card's FIP. Its
# recovery entry must chainload raw mainline U-Boot before boot.scr works.
sh "$BR2_EXTERNAL_PX2_PATH/../scripts/prepare-p281-boot.sh" \
	"$HOST_DIR/bin/mkimage" "$RAW_UBOOT" "$BINARIES_DIR"
# boot.scr (with the P281's own tail, board/p281/boot-slots.cmd),
# bootstate.txt, genimage, and root B as partition 4
sh "$BR2_EXTERNAL_PX2_PATH/board/zyperos/post-image-slots.sh" "$BOARD_DIR" "$BOARD_DIR/boot-slots.cmd"
for file in aml_autoscript s905_autoscript u-boot.ext; do
	"$HOST_DIR/bin/mcopy" -n -o -i "$BINARIES_DIR/boot.vfat" "::$file" "$BINARIES_DIR/$file.check"
	cmp "$BINARIES_DIR/$file" "$BINARIES_DIR/$file.check"
	rm "$BINARIES_DIR/$file.check"
done
