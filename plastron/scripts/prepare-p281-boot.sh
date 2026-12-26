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
# Both factory paths can be selected by vendor U-Boot variants. Capture
# the same bounded diagnostic from each, but only aml_autoscript installs
# the known cold-boot policy. Entry IDs distinguish the paths in zyfact.bin.
for script in aml_autoscript s905_autoscript; do
	case "$script" in
		aml_autoscript) entry=1; name="ZyperBox GXL SD entry" ;;
		s905_autoscript) entry=2; name="ZyperBox GXL SD boot" ;;
	esac
	source="$OUTPUT/$script.cmd"
	{
		cat "$BOARD/factory-diagnostic-start.cmd"
		printf 'mw.l 0x0700001c %s\n' "$entry"
		cat "$BOARD/$script.cmd" "$BOARD/factory-diagnostic-finish.cmd" "$BOARD/factory-chainload.cmd"
	} > "$source"
	"$MKIMAGE" -A arm -O linux -T script -C none -n "$name" -d "$source" "$OUTPUT/$script"
	rm "$source"
done
cp "$UBOOT" "$OUTPUT/u-boot.ext"
