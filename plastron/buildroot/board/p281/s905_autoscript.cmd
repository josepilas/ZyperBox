# SPDX-License-Identifier: GPL-3.0-or-later
# Ordinary SD entry under the stock GXL bootloader. A returned or missing
# script lets the caller continue its saved Android boot command.
# Record that the ordinary entry ran, without saving or changing bootcmd.
# Shared capture and chainload fragments are assembled by prepare-p281-boot.sh.
mw.l 0x07000004 7
setenv zy_expected_bootcmd
