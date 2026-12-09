# APPLY: the fork and upstream

ZyperBox is [tarikbc/ZyperOS](https://github.com/tarikbc/ZyperOS) with the
P281 port on top. This file says what the fork adds, and how to bring a
newer upstream in without losing it - the fork's answer to "apply the
ZyperBox delta", which is why it is called APPLY.

## What the delta is

Everything ZyperBox adds names the P281 or ZyperBox in its path or its
first lines; nothing upstream is edited for the port (the one shared file
touched so far, `plastron/Makefile`, gains two targets at the end of the
R36S's block, and `plastron/THIRD-PARTY.md` a section after the R36S's):

    WORKLOG.md                        the project's one record and phase map
    APPLY.md                          this file
    docs/devices/p281.md              the device page, facts and sources
    plastron/buildroot/board/p281/    the board: flavor, config fragments,
                                      u-boot config, the P282 dts + patch,
                                      card layout, boot scripts, overlays
    plastron/buildroot/configs/p281_defconfig
    plastron/scripts/build-p281-bootloader.sh
    plastron/scripts/pack-p281-bootloader.sh
    plastron/Makefile                 make p281, make p281-bootloader
    plastron/THIRD-PARTY.md           the amlogic-boot-fip notice

A file leaves this list as the port moves into the shared tree the
porting.md way: when the P281 becomes a device (WORKLOG.md, Phase 4), its
`config/handhelds` line and `src/device/p281_*` files are ZyperOS's own
device files, listed here like the rest.

## Applying a newer upstream

The delta never edits upstream files in place, so the fork follows
upstream the plain git way - rebase, not patch:

    git remote add upstream https://github.com/tarikbc/ZyperOS.git
    git fetch upstream
    git checkout zyperbox/p281-foundation
    git rebase upstream/main          # or: git merge upstream/main

If a rebase stops on `plastron/Makefile` or `THIRD-PARTY.md` (the two
shared files), the fix is to take upstream's side and re-add the P281
block: it lives at the end of the R36S's block in the Makefile and after
the R36S's section in THIRD-PARTY.md, and conflicts only if upstream
moved the R36S's own block in the same breath.

Then prove nothing broke, before pushing:

    make check-devicegen check-platform-hooks check-plastron-flavors
    make check-devices check-inmodel

The first three are the checks that say the fork's files agree with the
lists; the rest are the handhelds' own, which the delta must never touch.
On a Linux host, `make check-device-compile` too (it needs the device
toolchain).

## What never gets applied from upstream

Nothing in the delta silences or skips an upstream check. If a newer
upstream check fails on the P281 files, the P281 files are wrong and get
fixed, not the check. If upstream changes a format the P281 files use
(the flavor keys, the card layout, the boot script's shape), the P281
files follow upstream's new way in the same rebase, and WORKLOG.md's
session log says so.
