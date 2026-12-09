#!/bin/sh
# Assemble out/p281-sdcard.img: the Pixel 2's way (board/px2/post-image.sh),
# with the P281's own bootloader, boot script, device trees and boot
# partition. The bootloader is mainline U-Boot in Amlogic's FIP form, made
# by make p281-bootloader (scripts/build-p281-bootloader.sh,
# scripts/pack-p281-bootloader.sh) and committed beside this script, as the
# Brick's and the Pixel 2's are. Whether it starts a box is the first thing
# a test card tells (docs/devices/p281.md, "The bootloader").
set -eu
BOARD_DIR=$(dirname "$0")

if [ ! -f "$BOARD_DIR/bootloader/u-boot-p281.bin" ]; then
	echo "post-image: no $BOARD_DIR/bootloader/u-boot-p281.bin: the P281's" \
		"bootloader is mainline U-Boot wrapped into Amlogic's FIP format," \
		"which plastron doesn't include (make p281-bootloader builds it from" \
		"source and puts it there)" >&2
	exit 1
fi
cp "$BOARD_DIR/bootloader/u-boot-p281.bin" "$BINARIES_DIR/"
cp "$BOARD_DIR/p281-boot.txt" "$BINARIES_DIR/"
# boot.scr (with the P281's own tail, board/p281/boot-slots.cmd),
# bootstate.txt, genimage, and root B as partition 4
sh "$BR2_EXTERNAL_PX2_PATH/board/zyperos/post-image-slots.sh" "$BOARD_DIR" "$BOARD_DIR/boot-slots.cmd"
