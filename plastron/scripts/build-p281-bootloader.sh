#!/bin/sh
# Builds mainline U-Boot for the P281, the first half of make
# p281-bootloader (docs/devices/p281.md, "The bootloader"): the same
# kernel.org U-Boot the Pixel 2's bootloader builds (v2025.10, pinned,
# scripts/build-bootloader.sh) with the p212_defconfig - the S905X
# reference board's, whose SoC family (GXL) the S905W shares - and
# board/p281/u-boot/p281.config over it, which names the P281's own device
# tree (in U-Boot's tree since its sync with Linux 6.12). Runs in the build
# container, whose native gcc is aarch64, so no cross-compiler is needed.
# Output in /work/p281-bootloader: u-boot.bin, which
# scripts/pack-p281-bootloader.sh wraps into Amlogic's FIP format.
set -eu

UBOOT_VERSION=v2025.10
UBOOT_SHA256=5414ee86562abc5ed524c6dc5e092511ad281441020a88e7027de6e83fd16116

# What each says about itself, fixed, so the same sources always build the
# same bytes
UBOOT_EPOCH=1792107000
BOARD=/src/buildroot/board/p281/u-boot
WORK=/work/p281-bootloader
SRC=$WORK/u-boot-$UBOOT_VERSION

mkdir -p /work/dl
# One bootloader build at a time (scripts/lock.sh)
. /src/scripts/lock.sh
plastron_lock "$WORK"
mkdir -p "$WORK"
# The same tarball the Pixel 2's bootloader builds (scripts/
# build-bootloader.sh), so the download is shared
tarball=/work/dl/u-boot-$UBOOT_VERSION.tar.gz
[ -f "$tarball" ] || wget -q -O "$tarball" "https://github.com/u-boot/u-boot/archive/refs/tags/$UBOOT_VERSION.tar.gz"
echo "$UBOOT_SHA256  $tarball" | sha256sum -c -

rm -rf "$SRC"
mkdir -p "$SRC"
tar -C "$SRC" --strip-components=1 -xzf "$tarball"
cd "$SRC"

make p212_defconfig
scripts/kconfig/merge_config.sh -m .config "$BOARD/p281.config"
make olddefconfig
SOURCE_DATE_EPOCH=$UBOOT_EPOCH make -j"$(nproc)" u-boot.bin
cp u-boot.bin "$WORK/"
grep -E "^CONFIG_DEFAULT_DEVICE_TREE=|^CONFIG_BOOTDELAY=" .config
