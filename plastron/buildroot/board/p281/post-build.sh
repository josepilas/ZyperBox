#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
# Keep the shared version, licenses and payload-index preparation, then
# remove the Pixel 2's gadget initializer inherited through its overlay.
# This box's USB ports host peripherals; S40usbgadget would switch the GXL
# controller toward device mode and can disconnect an attached receiver.
set -eu

sh "$BR2_EXTERNAL_PX2_PATH/board/px2/post-build.sh" "$@"
rm -f "$TARGET_DIR/etc/init.d/S40usbgadget"
