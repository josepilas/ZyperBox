# ZyperBox licensing

This file is ZyperBox's licensing inventory and release plan. It is not legal
advice; it records what the repository's files say, what the project has
decided, and what must be true before a binary is published.

ZyperBox is a fork of [ZyperOS](https://github.com/tarikbc/ZyperOS). The
upstream copyright notice, [LICENSE](LICENSE) and [NOTICE](NOTICE) stay in
force. The fork's modification statement is at the end of [NOTICE](NOTICE).

## The policy

- **Inherited code keeps its license.** ZyperOS's launcher, tools, scripts,
  configuration and art stay under GPL-3.0-only with the additional terms in
  [NOTICE](NOTICE). No file is relicensed without its copyright holder's
  permission.
- **New independent components prefer MPL-2.0.** A component that can stand
  alone, with no GPL code in it, may be published under the Mozilla Public
  License 2.0. MPL-2.0 is the project's preferred license for such a
  component because it keeps the component's own files open while letting it
  be combined with code under other licenses.
- **New code that is part of ZyperOS or plastron stays under that program's
  license.** The P281 device files are compiled into the GPL-3.0-only
  launcher; the P281 board files are plastron's, under GPL-3.0-or-later. They
  cannot be MPL-2.0 without the copyright holders' permission.
- **Every source file says its license.** New source files carry an SPDX
  identifier. Files inherited without one keep their program's license as
  stated in that program's LICENSE and notices.
- **Third-party notices and copyrights are preserved.** No third-party file is
  relicensed, and no notice is removed.
- **Nothing is published that its license forbids.** The Amlogic FIP is the
  first case (below). A build that needs a proprietary file does not make
  that file redistributable.

## The components

The card is an aggregate of separate programs, not one work under one
license. Each keeps its own.

| Component | Where | License |
| --- | --- | --- |
| ZyperOS launcher, tools, card scripts and shared code | `src/`, `tools/`, `mk/`, `sd/`, `config/`, and ZyperOS's own art in `res/` | GPL-3.0-only, with [NOTICE](NOTICE)'s section 7 terms; third-party art and data in `res/` keep their own licenses |
| ZyperBox's P281 device files | `src/device/p281.c`, `p281_profile.c`, `p281_build.c`, `p281_input.h`; `config/device/p281.*`; `sd/p281/device.sh` | GPL-3.0-only |
| ZyperBox's P281 board files and bootloader scripts | `plastron/buildroot/board/p281/`, `plastron/buildroot/configs/p281_defconfig`, `plastron/scripts/build-p281-bootloader.sh`, `plastron/scripts/pack-p281-bootloader.sh` | GPL-3.0-or-later, as plastron |
| ZyperBox's P281 Diatom port | `diatom/port/p281.c` | GPL-3.0-only: it includes the launcher's GPL-3.0-only `p281_input.h` and the Pixel 2's port |
| Diatom's build fragment for the port | `diatom/port/p281.mk` | MPL-2.0, as Diatom |
| Diatom | `diatom/` | MPL-2.0 ([diatom/LICENSE](diatom/LICENSE)) |
| plastron | `plastron/` | GPL-3.0-or-later ([plastron/LICENSE](plastron/LICENSE)) |
| ZyperBox documentation | `README.md`, `LICENSING.md`, `WORKLOG.md`, `APPLY.md`, `docs/devices/p281.md` | GPL-3.0-only, as part of the ZyperOS work |
| Linux kernel 7.1.2 | fetched by Buildroot | GPL-2.0-only, with per-file exceptions |
| U-Boot v2025.10 | fetched by the bootloader script | GPL-2.0-or-later, with per-file exceptions |
| Buildroot 2026.02.3 | the build system | GPL-2.0-or-later |
| glibc | Buildroot's toolchain | LGPL-2.1-or-later |
| GCC runtime | Buildroot's toolchain | GPL-3.0-or-later with the GCC Runtime Library Exception |
| Mesa, with Lima enabled | Buildroot package `mesa3d-px2` | MIT |
| SDL2, SDL2_image, SDL2_ttf | Buildroot packages | zlib |
| ALSA library | Buildroot package | LGPL-2.1-or-later |
| BusyBox | Buildroot package | GPL-2.0-only |
| wpa_supplicant | Buildroot package | BSD-3-Clause |
| Dropbear | Buildroot package | MIT |
| libcurl | Buildroot package | curl |
| OpenSSL | Buildroot package | Apache-2.0 |
| exfatprogs | Buildroot package | GPL-2.0-or-later |
| wireless-regdb | Buildroot package | ISC |
| Python 3 | Buildroot package, for the ports' runtime | PSF-2.0 |
| linux-firmware | Buildroot package, the RTL and Broadcom subsets the defconfig names | per file, as its `WHENCE` says |
| The P281 mainline device tree | Linux 7.1.2's `meson-gxl-s905w-p281.dts`, used unmodified | GPL-2.0-or-later or MIT, as the file says; (c) Martin Blumenstingl |
| The P282 device tree | `plastron/buildroot/board/p281/dts/meson-gxl-s905w-p282-zyperos.dts` | GPL-2.0-or-later or MIT, as its SPDX line says |
| The P282 device-tree patch | `plastron/buildroot/board/p281/patches/linux/0001-amlogic-p282-dts.patch` | GPL-2.0, as the kernel is |
| The card's other programs and data | the launcher's payload, the cores, fonts, music and art | per file; [THIRD-PARTY-LICENSES.md](THIRD-PARTY-LICENSES.md) and [plastron/THIRD-PARTY.md](plastron/THIRD-PARTY.md) list them |

The exact package list and versions of a built card are Buildroot's
`legal-info` output for `plastron/buildroot/configs/p281_defconfig`; that
output, not this table, is authoritative for a release.

### Why the P281 Diatom port is not MPL-2.0

Diatom's own files are MPL-2.0, and a port that used only Diatom's files could
be too. `diatom/port/p281.c` is built on `diatom/port/pixel2.c` and includes
`src/device/p281_input.h`, both of which carry GPL-3.0-only code from the
launcher. The combined file is therefore GPL-3.0-only. Its SPDX line says so.
The make fragment that includes the Pixel 2's build rules is Diatom's own and
stays MPL-2.0.

## The Amlogic FIP: do not redistribute

`plastron/scripts/build-p281-bootloader.sh` builds mainline U-Boot, and
`plastron/scripts/pack-p281-bootloader.sh` wraps it with LibreELEC's
[amlogic-boot-fip](https://github.com/LibreELEC/amlogic-boot-fip), pinned at
commit `c592f26d9927719ec68096538dc19b1cf4d031c2` (sha256
`9861d28d2420d86b463533c13e2a78cafdf5fda8d68bbe3cc71a87d9376431bd`), using
the P212 fileset.

That repository's LICENSE is not an open-source license. It says:

> Copyright (C) 2018 Amlogic, Inc. All rights reserved.
>
> All information contained herein is Amlogic confidential.
>
> This software is provided to you pursuant to Software License Agreement
> (SLA) with Amlogic Inc. ...
>
> Redistribution and use in source and binary forms, with or without
> modification is strictly prohibited without prior written permission from
> Amlogic.

The `acs.bin` that carries the DDR layout is part of that package and under
the same terms. The repository does not contain the FIP, but the pack script
downloads it at build time, and the build produces:

- `u-boot-p281.bin`, the FIP written to the card's second sector or a box's
  eMMC;
- `u-boot.bin.usb.bl2` and `u-boot.bin.usb.tpl`, Amlogic's USB-burning pair;
- `plastron/out/p281-sdcard.img`, which embeds `u-boot-p281.bin` at offset
  512.

**None of these may be committed, attached to an issue or release, put in a
CI artifact, or otherwise published without Amlogic's prior written
permission.** A local build for your own testing is between you and Amlogic's
terms; ZyperBox makes no claim that downloading the repository gives you an
SLA or any right to use or pass on its contents.

### Routes to a distributable card

1. **The stock loader route.** A box whose eMMC still has its stock loader
   reads the card's `boot.scr` when it finds no other system (the route
   `docs/devices/p281.md` records for community SD images). A card built
   without the FIP would carry no Amlogic proprietary code and could be
   published once the branding gate below is clear. This route is documented but **not yet
   tried with this card**, and a box whose eMMC was wiped cannot use it.
2. **Written permission from Amlogic.** If Amlogic grants permission to
   redistribute the FIP files, keep their notice and comply with the terms of
   that permission.
3. **Open signing tools and the user's own blobs.** If open tools can sign a
   FIP and the user supplies the Amlogic blobs from their own device, no
   Amlogic file is redistributed. No such toolchain is part of ZyperBox
   today.

Until one of these is true, the project publishes source and instructions,
not bootable binaries.

## The branding gate

[NOTICE](NOTICE)'s section 7(e) grants no permission to use the ZyperOS name,
the ZyperOS Installer name, Zyper, his art, the logo, the wordmark or the
lockup as the identity of a firmware. [TRADEMARK.md](TRADEMARK.md) explains
the line. Naming ZyperOS to say where the work came from is expressly
allowed; presenting a fork as ZyperOS is not.

The source tree is a fork and keeps upstream's art for provenance and
attribution. A **binary** release must not present that art or those names as
the product's identity. Before any binary release:

- The boot animation must stop showing Zyper. The P281 uses the Smart Pro's
  1280x720 frames, which are ZyperOS's boot animation.
- The About screen's product name, lockup and mascot art must become
  ZyperBox's, while the copyright notice, the NOTICE and the attribution to
  ZyperOS stay, as section 7(b) requires.
- Any theme, installer, site or release page shipped with the fork must use
  ZyperBox's own name and art, and must not imply that upstream endorses the
  fork.
- The release notes must say the work is based on ZyperOS, with a link to the
  upstream project.

The README is already plain text with no upstream lockup or Zyper art. The
rest of the branding pass is not done.

## What a release must carry

For any binary that is published once the two gates above are clear:

- The complete corresponding source for every GPL program in the image,
  including the exact build scripts, kernel configuration, U-Boot
  configuration and the source of every package Buildroot built. Buildroot's
  `legal-info` collects the package licenses and sources; a release's source
  archive carries them.
- Diatom's source, under MPL-2.0, and the source of every MPL file in the
  image.
- [LICENSE](LICENSE), [NOTICE](NOTICE), [TRADEMARK.md](TRADEMARK.md),
  [THIRD-PARTY-LICENSES.md](THIRD-PARTY-LICENSES.md),
  [plastron/THIRD-PARTY.md](plastron/THIRD-PARTY.md), [diatom/LICENSE](diatom/LICENSE),
  [plastron/LICENSE](plastron/LICENSE) and the [LICENSES/](LICENSES/) folder.
- The About screen and its `Licenses` folder, with the attribution section
  7(b) requires.
- No Amlogic FIP file, no USB-burning pair and no image that embeds them,
  unless route 2 above applies.
- No `amlogic-boot-fip` tarball in the source archive; the build script names
  its source and hash, and the user obtains it.

A source-only release of the fork is not blocked by the FIP, because the FIP
is not in the repository. It is still subject to the notices and to the
trademark terms for any art it carries.

## The P281 release checklist

- [ ] A P281 and a P282 card have been tried on real boxes (the project's
      Phase 5).
- [ ] The card's boot path is either FIP-free (the stock loader route) or
      Amlogic has given written permission.
- [ ] The branding pass is complete: boot animation, About screen, themes and
      any shipped site or installer.
- [ ] The complete source and Buildroot's `legal-info` output are ready.
- [ ] The notices above are in the image and the source archive.
- [ ] Every new source file has its SPDX line.
- [ ] The release says "based on ZyperOS", not "ZyperOS".
- [ ] The tester's card and its log are recorded in
      `docs/devices/p281.md`.

## Where the notices are

- [LICENSE](LICENSE): the GNU GPL version 3 text.
- [NOTICE](NOTICE): the copyright notice, the section 7 terms and the fork's
  modification statement.
- [TRADEMARK.md](TRADEMARK.md): the marks and the nominative-use line.
- [THIRD-PARTY-LICENSES.md](THIRD-PARTY-LICENSES.md): the launcher's
  third-party code, art, music, fonts and cores.
- [plastron/THIRD-PARTY.md](plastron/THIRD-PARTY.md): the Linux system's
  components, now including the P281 and the Amlogic FIP.
- [diatom/LICENSE](diatom/LICENSE): MPL-2.0.
- [plastron/LICENSE](plastron/LICENSE): GPL-3.0.
- [LICENSES/](LICENSES/): the MIT notices for TortOS and TortOS Installer,
  and the OFL notice for Caveat.

If a notice is missing or wrong, open an issue at
<https://github.com/josepilas/ZyperBox/issues>. Do not attach a proprietary
FIP file or a card image to it.
