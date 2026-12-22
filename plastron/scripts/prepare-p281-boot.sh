#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
# Prepare the factory-loader entry files, also usable for a preview card
# whose kernel/rootfs are already written. No image or flash writes here.
# Usage: prepare-p281-boot.sh MKIMAGE RAW_UBOOT OUTPUT_DIR
set -eu
MKIMAGE=$1
UBOOT=$2
OUTPUT=$3
BOARD=$(CDPATH= cd -- "$(dirname "$0")/../buildroot/board/p281" && pwd)

[ -s "$UBOOT" ] || { echo "No source-built raw U-Boot: $UBOOT" >&2; exit 1; }
mkdir -p "$OUTPUT"
"$MKIMAGE" -A arm -O linux -T script -C none -n "ZyperBox GXL SD entry" \
	-d "$BOARD/aml_autoscript.cmd" "$OUTPUT/aml_autoscript"
"$MKIMAGE" -A arm -O linux -T script -C none -n "ZyperBox GXL SD boot" \
	-d "$BOARD/s905_autoscript.cmd" "$OUTPUT/s905_autoscript"
cp "$UBOOT" "$OUTPUT/u-boot.ext"
