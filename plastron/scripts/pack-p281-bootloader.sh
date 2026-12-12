#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
# Wraps the P281's U-Boot into Amlogic's FIP format, the second half of
# make p281-bootloader: the second half because Amlogic's SoCs read their
# first stage as a firmware image package the BL1 in the boot ROM verifies,
# and the keys and tools that make it are Amlogic's own. LibreELEC's
# amlogic-boot-fip carries them for every board the community runs (pinned
# here, hash-checked), but its license is not an open-source one: it is
# Amlogic confidential under an SLA and forbids redistribution without
# written permission (plastron/THIRD-PARTY.md, LICENSING.md). It is what
# LibreELEC, Armbian and CoreELEC build with, and U-Boot's own documentation
# points at it (docs.u-boot.org, "Pre-Generated FIP File Repo"). This script
# uses it for a local build; the repository never carries the FIP. The
# v0.1.0-p281-preview card embeds it by the maintainer's decision
# (LICENSING.md), as an untested preview, not a supported release.
#
# The P212's fileset, not a P281's: there is no P281 fileset in the repo,
# and none is needed - on GXL the signing is the SoC's, and the one part
# that is a board's own is acs.bin, the DDR memory layout BL2 carries. The
# P212's acs.bin is what the community's P281-family boxes run on
# (LePotato's and Khadas VIM's filesets boot them too, chewitt's finding on
# the LibreELEC forum), and where a unit's own low-bin RAM refuses it, the
# unit's stock firmware's acs.bin can take its place (a p281 fileset with
# that acs.bin, the same forum's advice). Untried: whether the P212's
# starts every box is the first test card's first line
# (docs/devices/p281.md, "The bootloader").
#
# Runs on an x86-64 host (Amlogic's aml_encrypt_gxl is a prebuilt x86-64
# binary), in plastron's base Debian (scripts/pack-bootloader.sh's
# container): the tools it needs besides the shell are installed here.
# Output in /work/p281-bootloader: u-boot-p281.bin, the image the card
# carries (at the second sector, board/p281/genimage.cfg) and a box's
# eMMC takes the same way; and u-boot.bin.usb.bl2 and u-boot.bin.usb.tpl,
# the pair for Amlogic's USB burning tool, which a bricked box's recovery
# wants (docs/devices/p281.md, "The serial console").
set -eu

FIP_COMMIT=c592f26d9927719ec68096538dc19b1cf4d031c2
FIP_SHA256=9861d28d2420d86b463533c13e2a78cafdf5fda8d68bbe3cc71a87d9376431bd
WORK=/work/p281-bootloader
FIP=$WORK/amlogic-boot-fip

# The tools the base container this script runs in needs: python3 for
# acs_tool.py (which patches the DDR layout into BL2), make for build-fip.sh,
# and wget for the FIP tarball. The FIP's README lists the rest for GXL -
# sh, readlink, mktemp, cat, dd - and bare Debian has them. Install what is
# missing; openssl, stat and xxd are only for the S4, S7D and T7 boards.
if ! command -v make > /dev/null || ! command -v python3 > /dev/null || \
	! command -v wget > /dev/null; then
	apt-get update -qq
	apt-get install -y -qq --no-install-recommends make python3 wget ca-certificates
fi

mkdir -p "$WORK" /work/dl
tarball=/work/dl/amlogic-boot-fip-$FIP_COMMIT.tar.gz
[ -f "$tarball" ] || wget -q -O "$tarball" "https://github.com/LibreELEC/amlogic-boot-fip/archive/$FIP_COMMIT.tar.gz"
echo "$FIP_SHA256  $tarball" | sha256sum -c -

rm -rf "$FIP"
mkdir -p "$FIP"
tar -C "$FIP" --strip-components=1 -xzf "$tarball"
cd "$FIP"

# BL33: the U-Boot make p281-bootloader's first half built
mkdir -p "$WORK/fip"
./build-fip.sh p212 "$WORK/u-boot.bin" "$WORK/fip"

# On GXL the FIP image is the same for a card and a box's eMMC (unlike
# GXBB, whose gxbb.inc makes a u-boot.bin.sd.bin of its own): what changes
# is where it is written, the second sector of either
cp "$WORK/fip/u-boot.bin" "$WORK/u-boot-p281.bin"
# The USB burning pair, for Amlogic's tool over the OTG port
cp "$WORK/fip/u-boot.bin.usb.bl2" "$WORK/fip/u-boot.bin.usb.tpl" "$WORK/"
ls -l "$WORK/u-boot-p281.bin" "$WORK/u-boot.bin.usb.bl2" "$WORK/u-boot.bin.usb.tpl"
