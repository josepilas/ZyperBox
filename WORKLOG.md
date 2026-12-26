# ZyperBox worklog

The one record of the ZyperBox project: what ZyperBox is, where it stands,
what comes next, and where every fact came from. Written because four
planning sessions passed with no commit: from here, a session that does
not know what came before reads this file and the phase map and continues
where the work is - it does not re-investigate. A session's rule: finish
the phase it is in, commit, update this file (the phase map's status and
the session log), push to `josepilas/ZyperBox`. Everything the project
makes lives in the fork ([APPLY.md](APPLY.md) says how the fork tracks
upstream).

## The project

Bring ZyperOS (this tree, a fork of
[tarikbc/ZyperOS](https://github.com/tarikbc/ZyperOS) at the commit
`main` froze, `3c5fa97d`, 2026-12-07) to the Amlogic S905W TV boxes on
the **P281** reference board and its **P282** revision. ZyperOS is a
handhelds' OS (the GKD Pixel 2, the TrimUI Brick and Smart Pro, the
R36S): a box is a new shape for it - no battery, no panel, no buttons
of its own, HDMI out, mains power - and the port follows
[docs/porting.md](docs/porting.md), whose rules bind: every hardware
fact says where it comes from, no guesses, no workarounds, a port
comes in parts that leave every handheld building.

Why a TV box: the boxes have no dedicated system of their own. EmuELEC
runs on them but is a sprawl, not a system shaped for one device (its
own issue #210 shows a P282 unit that did not start it), and NextOS,
the best of them, is closed source and no longer provided. ZyperOS is
the opposite shape - one launcher, plain modules, a design document
that says why - and a clean tree is what a new device needs. The
audience is the boxes themselves: the X96 Mini and its kin are cheap,
everywhere, and already used as retro consoles.

## The phase map

| Phase | What | Status | Where |
| --- | --- | --- | --- |
| 1 | Repository inspection: ZyperOS's structure, build (plastron, flavors, Buildroot), platform model (the `plat_*` hooks, the profile), the porting path | done | the summary below |
| 2 | The fork and the P281 board foundation: flavor, defconfig, kernel, device trees (P281 and P282), card layout, boot script | done | `plastron/buildroot/board/p281/`, `configs/p281_defconfig`, this branch |
| 3 | The bootloader recipe: mainline U-Boot in Amlogic's FIP form (`make p281-bootloader`) and the serial-console validation procedure | recipe done and proven: built clean end-to-end in session 6's second environment; validation on a unit waits (Phase 5) | `plastron/scripts/build-p281-bootloader.sh`, `pack-p281-bootloader.sh`, `docs/devices/p281.md` |
| 4 | The device: `config/handhelds` entry, profile, input, platform layer (`src/device/p281.c`), Lima in plastron's Mesa package, Diatom's port; `check-devicegen` and `check-platform-hooks` green with p281 listed | host checks green; launcher renders on MXQ/P282; controller corrections built and installed for retest | this branch, sessions 11-13 |
| 5 | The first test cards on real boxes (a P281 and a P282), logs back, the hardware tables in `docs/devices/p281.md` filled in | MXQ/P282 launcher and RK707 navigation confirmed; Home/menu and internal Wi-Fi bring-up continue; P281 unit untested | sessions 11-14; [full build/cache validation](https://github.com/josepilas/ZyperBox/actions/runs/49229891944) |
| 6 | The Wi-Fi and storage story: per-module driver decision (SSV/Realtek out-of-tree vs AP6330 mainline), the NAND node in the P282 tree from a unit's stock tree | groundwork done (session 7): every candidate driver surveyed, licensed and build-tested against the card's 7.1.2 - all three build clean; the decision waits on a unit's SDIO IDs | `docs/devices/p281.md`, "The driver options, as facts" |
| 7 | The P282 board pick automated: storage probed in U-Boot or on a first boot, not set by hand | not started | `boot-prelude.cmd`'s `zy_board` is the manual switch |
| 8 | The installer's row, the site, the supported release: `config/devices`, never before a tester passes a card | unstable `v0.1.0-p281-preview` published by maintainer authorization; supported release still waits | porting.md steps 8 to 10; LICENSING.md |

## Phase 1, in short (what the investigation found)

- The device model: one profile per handheld (`src/device/<id>_profile.c`,
  plain data), one platform layer (`src/device/<backend>.c`, the `plat_*`
  hooks of `src/platform.h` - about 27 required), one input table, one
  Diatom port. A device that shares another's board says so and runs that
  one's files. Shared code never asks which device it is
  (`make check-devices` enforces it).
- The build: plastron wraps Buildroot in Docker, one **flavor** a system
  (`board/<board>/<flavor>.flavor`, read by `scripts/flavor.sh`), a
  defconfig and fragments per board, `make -C plastron <flavor>`. The
  kernel is kernel.org 7.1.2 (the Brick's 4.9 aside). The card: MBR,
  A/B system slots (post-image-slots.sh), a FAT boot partition whose
  `boot.scr` is the board's `boot-prelude.cmd` + the shared
  `bootstate.cmd` + the board's `boot-slots.cmd`, and a tester's
  `<id>-boot.txt` of KEY=VALUE overrides on the boot partition.
- The handheld shape is assumed: battery, panel, buttons, backlight. A
  box has none of them - the profile had no field that said "mains
  power, no battery", and the required hooks had no absent-answer.
  Phase 4 had to add the field and the answers the porting.md way (add
  the field, give every existing profile its value, use it by what it
  is) - which is what parts 6-10 did; see below.
- The checks that gate a device: `make check-devicegen`
  (the lists agree), `check-platform-hooks` (the backend defines every
  required hook), `check-plastron-flavors`, `check-device-compile` on
  Linux. A handheld joins `config/handhelds` with its build *and* its
  profile *and* its backend's hooks - which is why Phase 4 is one move,
  not two.

## Phase 2 - the board foundation (done)

`plastron/buildroot/board/p281/`, `configs/p281_defconfig`, the card
and its boot script - the shape docs/porting.md gives a new board.
The kernel is mainline alone: kernel.org 7.1.2, the generic arm64
defconfig with `board/p281/linux-p281.fragment` (squashfs/LZ4 for the
root, the pads and drives on the USB host ports, the Wi-Fi mainline
drives, Amlogic's NFC driver for a P282's NAND, the AIU sound card),
and mainline's own P281 device tree beside the P282's own file, which
the patch adds (`board/p281/patches/linux/0001-amlogic-p282-dts.patch`,
proven to apply to the v7.1.2 Makefile it names, with the P282's line
in the kernel's `arch/arm64/boot/dts/amlogic/Makefile`).

The two boards differ in the small parts a vendor swaps between runs
- the Wi-Fi SDIO module (SSV6051P/SSV6501P or RTL8189E/FS, no mainline
driver) and the storage (NAND where the P281 has eMMC) - and the P282's
file is where the deltas land as a unit reports them, its NAND node to
be read out of the unit's own stock tree, CoreELEC's advice. A P281
tree boots a P282 meanwhile (the T95S1 finding: wired network, USB,
SSH up), and the boot script picks between them with `zy_board=p282`
in `p281-boot.txt` on the boot partition, the R36S's tester-file way.
The card layout is U-Boot at the second sector (offset 512, as an
eMMC takes it), MBR with A/B system slots, a FAT boot partition.

Proven at this phase's end: `check-plastron-flavors` (7 flavors now,
p281's own among them - session 5's "6" was the count before it) and
`check-devicegen` pass; the dts patch applies to the Makefile it
names. The flavor names its device (`DEVICE=p281`, `NAME=P281 TV
box`, `SOC=gxl`), held to the defconfig's `BR2_PLASTRON_DEVICE` by
`check-plastron-flavors`.

## Phase 3 - the bootloader recipe (recipe done, built clean)

Mainline U-Boot v2025.10 (pinned, the same tarball the Pixel 2's
bootloader builds) with `p212_defconfig` - the S905X reference
board's, the same GXL family - and `board/p281/u-boot/p281.config`
over it, which names the P281's own device tree (in U-Boot's tree
with no defconfig of its own) and keeps a one-second pause for the
serial console. Then LibreELEC's amlogic-boot-fip (pinned `c592f26d`,
hash-checked, its P212 fileset) wraps it into the FIP image the boot
ROM reads. On GXL the signing is the SoC's, and the one part that is
a board's own is `acs.bin`, the DDR layout BL2 carries. The P212's
is what the community's P281-family boxes run on (LePotato's and the
Khadas VIM's filesets boot them too, chewitt's finding); where a
unit's low-bin RAM refuses it, the unit's own `acs.bin`, read out of
its stock firmware, takes its place. That is the bootloader's one
board-specific bet, and the first test card is what settles it.

The build: `scripts/build-p281-bootloader.sh` builds U-Boot in the
build container into the volume's `p281-bootloader`;
`scripts/pack-p281-bootloader.sh` does the FIP wrap on the base
Debian, into `u-boot-p281.bin` and the USB burning pair
(`u-boot.bin.usb.bl2`/`.tpl`) for Amlogic's tool, which a bricked
box's recovery wants. `make p281` builds `FLAVOR=p281` into
`out/p281-sdcard.img` and refuses to start without a bootloader in
the build volume (the Brick's way); `post-image.sh` reads
`/work/p281-bootloader/u-boot-p281.bin`. The FIP, the USB pair and
the card go only to `out/` - never the tracked tree, because
amlogic-boot-fip is Amlogic confidential under an SLA and forbids
redistribution (LICENSING.md has the separated routes). The pack
script installs make, python3 and wget in the bare Debian pack
container when missing; GXL needs only those and the shell tools,
per the FIP's README. U-Boot cross-compiles with
`aarch64-linux-gnu-` on x86-64 hosts (`gcc-aarch64-linux-gnu` in
the Dockerfile). The new scripts carry GPL-3.0-or-later SPDX lines.

State at this writing: the recipe was written before there was a
Docker host to run it on, so the bootloader was *not* built then.
Docker went into the WSL and session 5 left a first build running;
session 6 then ran the recipe end-to-end in a second environment (a
Debian Linux sandbox carrying Debian's own gcc-14 aarch64 cross
toolchain), the two scripts unmodified with only their container
paths mapped: U-Boot v2025.10 built clean - the pinned tarball's
SHA256 verified, zero warnings - and the FIP pack wrapped it with the
pinned amlogic-boot-fip (SHA256 verified, P212 fileset) into
`u-boot-p281.bin` (983040 bytes, the signed BL2 with the @AML magic)
and the USB burning pair, nothing FIP-bearing touching the tree. The
recipe is proven; a box's serial log is what proves the bootloader
itself, and that is Phase 5.

## Phase 4 - the device (in the tree; every host check green)

The P281 is the fifth device in `config/handhelds` (pixel2, brick,
smartpro, r36s, **p281**), with its profile, platform layer, build,
input table and Diatom port. Nineteen parts, all 2026-12-09, each
leaving every handheld building, then the fixes and the gates that
followed. What follows is what each part did, in the order it landed.

**Part 1 - the device joins the list.** `p281` in `config/handhelds`
(the one list; `make device-files` writes `src/device/handhelds.h`
and `config/device/p281.*`), and the input table, the kernel's
gamepad convention (`Documentation/input/gamepad.rst`): the four
face keys BTN_SOUTH/EAST/WEST/NORTH, the d-pad, the shoulders and
triggers, SELECT, START and BTN_MODE as MENU, both sticks with their
clicks - whichever USB pad a tester brings.

**Part 2 - the profile, the platform layer, the build.** `src/device/
p281_profile.c`: a box, not a handheld - mains power and no battery
(the new `battery` field, false), HDMI at the fixed 1280x720 (a 16:9
canvas as the Smart Pro's), DEV_BRIGHT_NONE (no level keys at all),
the kernel-gamepad controls, the GXL's one thermal zone (mainline's
`meson-gx.dtsi`), adapter Wi-Fi as the R36S's. `src/device/p281.c`:
the platform layer, the Pixel 2's shape on the meson driver - SDL2 on
KMSDRM with the splash handover and the DRM-master give-and-take to
Diatom (`displayback`), the pad found by what it reports and looked
for again when it goes (ENODEV), no turn, no backlight (the TV's),
the levels stored and driving nothing (the AIU's HDMI codec has no
ALSA control, `sound/soc/codecs/hdmi-codec.c`), no battery to read,
the GXL's zone. `src/device/p281_build.c`: the Pixel 2's card
numbers, Home and System Update alone (the R36S's first card's own
two), the Smart Pro's 1280x720 Shader pictures, no stick
calibration. `diatom/port/p281.c`: the Pixel 2's port with the box's
switches.

**Part 3 - the platform layer whole, and the card script.**
`src/device/p281.c` in full (named in part 2's message but not in its
files). `sd/p281/device.sh`: the card script - the R36S's first
card's own two features (Home and System Update), the boot partition
read by the root the kernel named (the boot script's `zy_root`,
`p281-boot.txt` overriding it without a rebuild), Wi-Fi following a
USB adapter as it comes and goes, as on the Pixel 2 (the box's own
SDIO chips have no mainline driver), and `device_log`, the test
card's log that answers Phase 5's questions by what runs itself -
the model, the mmc devices, the input devices with their names
(which gamepad answered), the SDIO bus's vendor and device IDs
(which Wi-Fi module the board carries), and the sound card and its
controls.

**Part 4 - the flavor, the boot script, the splash, Mesa's Lima
option.** The p281 flavor names its device, so `check-plastron-
flavors` holds it to the defconfig's `BR2_PLASTRON_DEVICE`. The boot
script fixes the display's mode (`video=HDMI-A-1:1280x720@60e`,
forced on with no display plugged: the dw-hdmi bridge's connector,
the driver's own list 480i to 1080p60), so the launcher's canvas,
the boot animation's frames and the Shader list's pictures are the
same on every TV; `p281-boot.txt` tells a tester to keep a `video=`
line in any `zy_args` of their own. The splash takes the Smart Pro's
1280x720 set (the animation at the launcher's own scale, 960x720 in
the middle), the Smart Pro's slow lines, through DRM as the
`zyperos.config` builds it. Mesa gains the LIMA option (the Utgard
GPUs' driver, the S905W's Mali-450): OpenGL ES 2.0 beside Panfrost
or alone, and a Lima-only build takes none of the host compilers,
which are Panfrost's. PANFROST becomes a choice, default y, so every
other config is unchanged.

**Part 5 - the defconfig takes its device and Lima.**
`configs/p281_defconfig` names its ZyperOS device
(`BR2_PLASTRON_DEVICE="p281"`), so the image carries the P281's
launcher, Diatom port and payload (`config/device/p281.mk`: Home and
System Update, the R36S's first card's own two). Its graphics are
Mesa's Lima alone (no Panfrost - that is the RK3326 handhelds'
Mali-G31 - and no llvmpipe: the GPU is there), GBM and EGL onto the
meson DRM driver, SDL2 on KMSDRM. Untried on a box; the first test
card's log says the driver bound. `mesa3d-px2.mk`: the drivers from
the config's choices (the comma between Panfrost and Lima only where
both are on), and `host-mesa3d-px2` - Panfrost's build-time GPU
programs, which Lima has none of - taken only where Panfrost is
built, with mesa-clc and the precomp compiler disabled for a
Lima-only build.

**Parts 6-10 - the battery field, whole.** This is the open question
Phase 1 left - the no-battery/no-panel profile shape - answered in
the porting.md way, not as a special case. Part 6
(`src/device/profile.h`): a `bool battery` in `device_profile` (the
four handhelds' true, the host's stand-in true so its screens stay
as they are, the P281's false - mains power, the wall feeds it: no
battery in the corner, none to empty, none to charge), asked as
`plat_has_battery` beside `plat_has_bluetooth`; and DEV_BRIGHT_NONE
first in `dev_bright` (a zeroed chords struct then says "no level
keys"): a device with no volume keys and no brightness keys at all
has no bar, neither lesson in the tutorial and no row in the
Controls pages - no chord names what does not exist
(`dev_role_keys` answers NULL). Part 7 (`src/profile.c`):
`plat_has_battery` answered from the profile in force, and the four
handhelds' and the host's profiles take `.battery = true` beside
`dev_wifi`'s place (the host's stand-in keeps one - a test file's
level alone, `plat_battery`; 100% charging with no file - so the
host's screens stay as they always were). Part 8: the Pixel 2's,
the Brick's and the desktop's `.battery = true` lines, named in part
7 but not in its files. Part 9: the Smart Pro's and the R36S's, the
same line - every existing profile now states its battery, and the
P281's `false` is the only one that says mains power. Part 10
(`src/zyperdraw.c`, the one battery read every battery question goes
through): where the profile says no battery, `battery_now` reads
nothing - the platform is not asked twice a second for a reading it
cannot give, the estimate has nothing to learn, and every caller
takes the false as no battery to draw (the corner's icon, Diatom's
low-battery disc, the charging rules) - and `battery_empty` never
engages (Auto Off's low-power-off and the game's save-and-quit rule
answer "fine" without a read). The handhelds' path is as it was: one
reading shared by the corner, the warning and Auto Off, the estimate
learning from every fall.

**Part 11 - the Controls pages' level rows.** `src/controls.c`: the
volume and brightness rows come only where the device has the keys
(`levels_chord`, false on DEV_BRIGHT_NONE - the P281's pad has no
volume keys and no brightness keys, and no row may name a key the
device does not have). Every page that said them - Anywhere, a
game's In a game page, and the same over a port - now draws two
fewer rows on such a device, and every handheld's page is as it was.

**Part 12 - the card script, and check-devicegen whole.**
`sd/p281/device.sh`, named in part 3 but not in its files (see part
3 for what it does). With it `check-devicegen` is whole: every
handheld in `config/handhelds` has its profile, build, card folder
and `config/device` files.

**Part 13 - `handhelds.h` whole, as `make device-files` writes it.**
The version part 1 carried lost the header comment block (the API's
file write took the macro line alone), and `check-devicegen` holds
the file to what `tools/handhelds.py` writes from
`config/handhelds` - the comment included. This is the whole file:
the one X-macro list with p281 in `config/handhelds`' order.

**Part 14 - the tutorial skips the level keys' lessons.**
`src/tour.c` and `tour.h`: `next_step` leaves TOUR_VOL and
TOUR_BRIGHT out where `chords.bright` is DEV_BRIGHT_NONE, so the
P281's tutorial walks eleven lessons, SELECT to POWER;
`tour_segments` counts them. `tools/tour-check.c` walks the whole
tutorial with no level keys and `tools/inmodel-check.c` holds every
profile's codes and lessons to its chords: no volume or brightness
code, and SELECT to POWER with the matching segment count. `make
check-tour`, `check-inmodel` and `check-tour-chords` pass with every
handheld, p281 included.

**Part 15 - `check-bootslow` has the box's boot set.** The P281's
splash is the Smart Pro's 1280x720 animation, its HDMI mode's size,
with one theme only (`board/p281/p281.config` sets no light frames),
so bootslow-check's table gets its row and the checks read every
`config/handhelds` id. `make check-bootslow` passes.

**Part 16 - desk mode runs the box's 1280x720 screen.** `tools/desk`
knows p281's 1280x720 HDMI mode and draws no handheld face around it
(the box has no model to draw); `tools/desk-check.py` runs it with
the other devices and `mk/checks/check-desk.mk` says so. `make
check-desk` passes: p281's panel, press, tap, control socket, zoom,
unknown button and quit.

**Part 17 - `check-devices` holds the box's profile, build and
canvas.** `tools/devices-check.c` reads the P281's profile and build:
its id, 1280x720 16:9 HDMI screen with no still, no level keys
(DEV_BRIGHT_NONE), no battery, no model, no Bluetooth, its Mali-450
shaders and GPU frames, its Wi-Fi adapter, its MENU key, its one
cpu-thermal zone (58 C in the scratch sysfs - a stand-in reading,
not a measurement on a box), its card (the Pixel 2's MBR), Home and
System Update alone, no SDL pad, and `--device p281`;
`canvas_init` gives the 16:9 1368 canvas with the 4:3 column at 172.
`make check-devices` passes 1509 checks and devices-lint.

**Part 18 - `check-device-compile` syntax-checks the box's Diatom
port.** `diatom/port/p281.c` is `port/pixel2.c` with the box's keys
(`p281_input.h`), so `check-device-compile`'s Diatom part compiles
it beside `r36s.c` on Linux. Its own line, as docs/porting.md asks
for a port.

**Part 19 - the shot check follows the lesson block on a device with
no handheld.** Leave a Game's check band was moved by the canvas's
width alone (`width - 1024`), which is the Smart Pro's case, where a
model's column shifts the block by `2 * TOUR_MID`. The P281 is 1368
wide with no model, so its block stands at TOUR_MID (`src/tourdraw.c`'s
`lx`): the MENU and X checks were drawn at +68 but looked for at
+344, and the reward disc likewise. The test now reads `lx` from the
progress row, which `lesson()` draws at the block's own `g_ox`, and
moves QUIT_CHECKS and the reward band by `lx - 104` (the Pixel 2's).
`make check-tour-shots` passes every handheld in both themes.

**The HUD fix (after part 19).** The first `check-device-compile`
run passed but warned: `diatom/port/pixel2.c` redefined HUD_ZONE_A,
HUD_ZONE_B and HUD_BATTERY_FILE after `port/p281.c` had set the
box's values, so the Pixel 2's soc-thermal and gpu-thermal zones and
battery capacity file silently won on the P281. The three are
guarded by `#ifndef` now, as RK_PORT, RK_STICKS and the rest already
are: the P281's one cpu-thermal zone and empty battery file stand,
and the Pixel 2's and R36S's builds keep their own. The p281
compile line runs warning-free. This is the checks doing their job:
the bug was silent until a check named it.

**The rebrand and the licensing gate.** The README inherited from
ZyperOS described upstream, carried its lockup and Zyper art, and
pointed at upstream's releases - all of which the NOTICE's section
7(e) term keeps for upstream. The fork's README says what ZyperBox
is: the P281/P282 port; Phase 4 in the source tree with nothing run
on a box; the box's shape (HDMI 1280x720, a USB gamepad, mains
power, Lima, a USB Wi-Fi adapter); how to build a test card and
where the FIP license stops it; desk mode's p281 window; the P281
host checks; the docs; the licensing gate (no FIP-bearing binary, a
branding pass before any binary release); and the fork's links.
Plain text, no upstream lockup or Zyper art. `LICENSING.md` records
the project's policy (GPL-3.0-only inherited; MPL-2.0 preferred for
new independent components; no relicensing without permission), the
component table for the P281 card (ZyperOS; ZyperBox's P281 device
and board files; Diatom and its GPL-3.0-only port, which includes
the launcher's input table; plastron; the kernel, U-Boot and
Buildroot; Mesa; the packages; the two device trees), and why the
FIP cannot be redistributed: amlogic-boot-fip is Amlogic
confidential under an SLA and forbids redistribution without written
permission, so no FIP, USB-burning pair or card image that embeds
them may be published. It gives the three routes to a distributable
card (the stock loader's `boot.scr`, written permission, open
signing tools with the user's own blobs), the branding gate (NOTICE
7(e): boot animation, About, themes and site), and the release
checklist. The README links here.

**The four follow-ups (after the gate).** `make p281` and `make
p281-bootloader` were documented but did not exist; now they do
(see Phase 3). The new files state their license with SPDX
(`diatom/port/p281.c` GPL-3.0-only: it compiles in the Pixel 2's
port and includes the launcher's GPL-3.0-only input table;
`diatom/port/p281.mk` Diatom's own, MPL-2.0; `sd/p281/device.sh`
part of the GPL-3.0-only launcher's card script; LICENSING.md is
the inventory). `docs/devices/p281.md` is current again: the
bootloader stays in the build volume and `out/p281-bootloader`,
never committed; every host check that walks p281 is named
(check-tour-shots, check-platform-hooks, check-device-compile,
check-plastron-flavors); and a Licensing and release section holds
the license split, the FIP gate, the branding gate, and the order of
what is left. Plastron's notices carry the P281 section: mainline
Linux 7.1.2 unmodified, the mainline P281 device tree (GPL-2.0-or-
later or MIT, (c) Martin Blumenstingl), ZyperBox's P282 device tree
and its patch, U-Boot v2025.10, Mesa's Lima, and amlogic-boot-fip
(confidential, not redistributable, fetched at build time, never
carried in the repository or the tracked tree).

**What is still open in Phase 4.** Nothing on the host:
`check-platform-hooks`, the one box the phase map left unclaimed, ran
green in session 6 (a second environment had the SDL2 headers the
home machine lacked): 190 hooks marked, the four platform files -
p281's among them - defining every required one, the required stubs
and the defaults linking whole. Every check the phase map names is
green and the phase is closed on the host. What it never had is a
box: the first test card is what proves the device, which is Phase 5.

## Phase 5 - the first test cards (hardware testing next)

The first card is available as the unstable
[v0.1.0-p281-preview](https://github.com/josepilas/ZyperBox/releases/tag/v0.1.0-p281-preview).
Session 10 built it with `make -C plastron p281-bootloader` and
`make -C plastron p281`, verified the embedded FIP and card structure,
and published `p281-sdcard.img.xz`. The first MXQ Pro 4K 5G/P282
attempt reached Android recovery; session 11 corrects the missing
factory-loader entry and the SD root selection. The second attempt
booted Linux and init, as the card's setup log proves, but setup could
not mount exFAT and copy the launcher. HDMI/Lima were also left as
modules without an early loader. The corrected kernel has now been built,
verified and copied to the card. The third test booted the launcher UI;
sessions 12-13 address USB/controller discovery on that running system.
The controller candidate has been built, checked and installed on the same
card with its P282 selection and player data preserved; the RK707 retest
is pending.
The factory loader needs `aml_autoscript`
to start raw mainline U-Boot (`u-boot.ext`) before `boot.scr`; the FIP
at the card's second sector is intended for a box whose internal
loader was wiped. The stock-loader path has now reached Linux on the
reported MXQ; the direct card FIP path remains untested.
The serial console is the eye: the P281's four
pads, the P282's none (`docs/devices/p281.md` has the pins).

What the card must answer, in order:

1. Does the FIP start the box? The serial log's first lines say
   whether BL2 found the RAM (the P212 `acs.bin` bet) and whether
   U-Boot came up.
2. Does the kernel boot and the meson DRM driver light the
   connector? The log says whether HDMI-A-1 came up at 1280x720 and
   whether Lima bound to the Mali-450.
3. Does the launcher come up on the TV, and does a USB gamepad drive
   it? The first success is the launcher's Home screen, a pad's
   d-pad moving, MENU opening, Home and System Update working.
4. What does `device_log` report? The model and which device tree
   the kernel chose, which mmc device the card is (the boot script
   guesses `mmcblk1`), the input devices with their names and
   capability bitmaps (which gamepad answered, and which codes it can
   send), the SDIO bus's vendor and device IDs (which Wi-Fi module the
   board really carries - the device page's driver table reads them),
   the sound card and its controls, and whether the SCPI sensor
   answers the thermal zone. What the log cannot say - the order a pad
   sends A and B in, each axis's range and flat - `evtest` answers,
   and the card carries it now (session 7): run it over dropbear or
   the console, press the pad's buttons, read the codes.

Which boxes: a P281 and a P282, both X96 Mini or kin - the two
boards in the same boxes, the deltas being the Wi-Fi module and the
storage. A tester with either is enough for the first card; both is
what fills the tables. `docs/devices/p281.md`, "What to ask a
tester", has the questions to send with the card.

What happens with the answers: the hardware tables in
`docs/devices/p281.md` get filled in with what a unit said, the
P282's NAND node is read out of a unit's stock tree and lands in
the P282 file, the Wi-Fi decision (Phase 6) gets its facts, and the
open questions below lose their first three lines. If the card does
not boot, the serial log is the report - the phase does not advance
on a guess.

## Phase 6 - the Wi-Fi and storage story (after the first cards)

Per module, per board: the SSV6051P/SSV6501P and the RTL8189E/FS
have no mainline driver, so the choice is an out-of-tree driver
carried in the tree, or the USB adapter as the supported path (the
R36S's way, and what the card script already does - Wi-Fi follows
a USB adapter as it comes and goes). An AP6330 would work on the
mainline driver; none has been reported on these boards, so it is
not a plan, only a note. Storage: the NAND node in the P282 tree
from a unit's stock tree (CoreELEC's advice), with the P281's eMMC
as the known-good case. The decision is a design one, taken with
the Phase 5 facts in hand, and the docs say which route was chosen
and why - never a driver silently carried.

The groundwork is done (session 7): every candidate driver was found,
its license read, and - the part this project does not guess -
cross-compiled against the card's own kernel.org 7.1.2, arm64, in a
Debian sandbox (gcc 14.2 cross, a `modules_prepare`-prepared tree).
All three module lines build clean - the SSV6051 (Dual BSD/GPL,
iComm's code, the X96-Mini DKMS tree whose Makefile documents the
meson SDIO slow-clock fix, its firmware pair armbian/firmware's), the
RTL8189ES (GPL-2.0, jwrdegoede's maintained line, `KERNEL_VERSION`
guards through 7.3 in its source) and the RTL8189FS (GPL-2.0, the
DKMS 1.0.4 tree engineered for Amlogic GXL boxes; the 2015 v4.3.24
does not even find its own headers) - so the decision, when a unit's
SDIO IDs arrive, is whether the port carries a driver, not whether
one exists. The table with every fact and source is the device page's
"The driver options, as facts"; what remains of the phase is the
facts themselves - Phase 5's - and the NAND node, a unit's own.

## Phase 7 - the P282 board pick automated (after Phase 6)

Today the boot script picks the board by hand: `zy_board=p282`
in `p281-boot.txt` on the boot partition. The phase is to probe the
board instead - the storage probed in U-Boot or on a first boot, the
right tree chosen by what the hardware says - so a tester never has
to know which board their box is. What "probe" means is Phase 5's
answer: whether the storage type, the SDIO IDs or the DTB's
compatible string is the reliable signal.

## Phase 8 - the installer's row, the site, the release (far)

`config/devices` gains the P281, the installer knows the box, the
site says what it is - never before a tester passes a card. The
gates are already written in LICENSING.md and must be cleared in
order: a distributable card (one of the three FIP routes - the
stock loader's `boot.scr`, written permission from Amlogic, or open
signing tools with the user's own blobs), the branding pass (NOTICE
7(e): boot animation, About, themes and site carry ZyperBox's own
name and art, never upstream's), and the release checklist. The
maintainer separately authorized the unstable `v0.1.0-p281-preview`
card, including its FIP, for initial testing. That preview is now
published; the installer, site and supported-release gates remain open.

## The hardware, as known now

Full table with sources: `docs/devices/p281.md`, "The hardware" and
"The two boards". In short: S905W (GXL, four A53, Mali-450 = Mesa
Lima, OpenGL ES 2.0), P281 and P282 boards in the same boxes (X96
Mini, T95S1, TX3 Mini...), the deltas being the small parts a vendor
swaps between runs - the Wi-Fi SDIO module (SSV6051P/SSV6501P or
RTL8189E/FS, no mainline driver; an AP6330 would work, none
reported) and the storage (eMMC on P281, raw NAND on some units and
P282s, mainline `CONFIG_MTD_NAND_MESON` drives it once the tree
names it). A P281 tree boots a P282 (the T95S1 finding: net and USB
up, Wi-Fi unclaimed). The P212's DDR layout in the FIP is the
bootloader's one board-specific bet. The one cpu-thermal zone's 58 C
reading in `devices-check.c` is a stand-in from a scratch sysfs, not
a measurement on a box - the first card's log says what the sensor
really reads.

## Checks - the state of verification

What passes, what is still open, and where each is claimed. Nothing
here has run on a box; the host checks are the project's own gate,
and a check's green is only what the check can see. Session 6 re-ran
every check in this table green in a second environment (a Debian
sandbox with the dev headers the home machine lacked).

| Check | State | Claimed by |
| --- | --- | --- |
| `check-devicegen` | passes; whole with p281's card folder and config files | part 12 |
| `check-devices` | passes, 1509 checks, and devices-lint | part 17 |
| `check-device-compile` | passes; the Diatom port compiles beside r36s.c; the p281 line runs warning-free | part 18, the HUD fix |
| `check-plastron-flavors` | passes; 7 flavors (p281's own among them), the p281 flavor held to its defconfig | session 5, part 4; re-run session 6 |
| `check-bootslow` | passes | part 15 |
| `check-desk` | passes: p281's panel, press, tap, control socket, zoom, unknown button and quit | part 16 |
| `check-tour`, `check-inmodel`, `check-tour-chords` | pass with every handheld, p281 included | part 14 |
| `check-tour-shots` | passes every handheld in both themes | part 19 |
| `check-platform-hooks` | passes: 190 hooks marked (27 required, 55 optional with a default, 108 shared); the four platform files (brick, p281, pixel2, r36s) define every required one; the required stubs and the defaults link whole | session 6 |
| the bootloader build | recipe proven end-to-end (session 6, a second environment): U-Boot v2025.10 built clean, the pinned SHAs verified, the FIP pack wrapped it; the artifacts stay out of the tree (the FIP's license) | session 6 |
| the complete preview card | passes: both make targets, 374.08 MiB SquashFS within the 512 MiB slot, FAT boot files and slot layout, MBR signature, exact 983040-byte FIP at offset 512, no developer SSH authorized key, xz integrity and publication checksum | session 10; [run 49063778899](https://github.com/josepilas/ZyperBox/actions/runs/49063778899) |
| the Wi-Fi driver builds | all three candidate out-of-tree drivers (SSV6051, RTL8189ES, RTL8189FS 1.0.4) compile and link clean against kernel.org 7.1.2, arm64, in session 7's sandbox - a one-off measurement, not a check target, and no radio was in the room | session 7 |
| MXQ/P282 Linux, setup and launcher display | passes: SD root, payload copy, Meson HDMI/Lima and 1280x720 KMSDRM first-start screen; controller correction awaiting retest | sessions 11-12 |
| P281 unit, controller play and other hardware | **not run / not confirmed** | - |

## Session log

- **2026-12-26** (session 19, physical Wi-Fi follow-up and TV adaptation):
  the maintainer confirms Wi-Fi now appears in the menu but the enable
  operation times out and reports failure. Returned log shows the fixed
  SSV6051 driver registers wlan0 and creates the 18-byte MAC file. Chip
  register readback and RF calibration subsequently fail, before network
  association. Factory diagnostic request was still present but no output
  file was written. The user reports Power off again leads to Android
  and explicitly requires real shutdown. The card still contained the
  pre-shutdown-patch kernel. Installed the verified v0.1.1 root A with
  backup and full readback SHA256
  `7724ca481abd460111a3ec986a586aea0bc75428ed000c06f4230db67479c733`,
  then replaced the boot Image and checked its SHA256
  `c34118f2a72e7d895ee24c7d5388f0ca978833ce931df85b06ca7b7ea552501d`.
  Both DTBs already matched the new release and P282 selection and slot
  state were preserved. Full build 51946146812 finished successfully.
  This is the first physical test with the shutdown SMC and WFI patch.
  Requested direct Power off retest before further changes. The user also
  requests additional UI adaptations suited for a television.
  The retest with the integrated shutdown kernel again restarted Android.
  The returned boot log proves the P281 firmware shutdown handler
  registered, the watchdog stop option reached Linux, and the launcher
  requested the power-off command rather than its Android restart path.
  The user sees the Linux shutdown screen followed seconds later by
  Android. GXL vendor SCP code reads AO_DEBUG_REG2 (0xc81000a8) for its
  automatic wake interval. Linux's GXL device tree supplies no VRTC node,
  so the physical card now has a temporary board-guarded diagnostic that
  reads this register and, if a valid nonzero timer is present, clears and
  verifies it before the normal power-off. It also saves the request flags
  and watchdog state. This is a measured hypothesis; the timer value and
  actual standby behavior are still to be returned. The vendor source
  and upstream RTC shutdown discussion document this firmware interface.
  The new Wi-Fi log shows all-zero eFuse identification, scratch-register
  readback failure, and 100 failed RF calibration iterations. The driver's
  register write used a stack array as an SDIO CMD53 DMA buffer, which
  violates the DMA API and is especially broken with VMAP_STACK enabled.
  The package now allocates a device-managed DMA-aligned buffer, writes
  the little-endian address/value pair under the existing SDIO host claim,
  and preserves the eight-byte transport. The local module was compiled
  and all 148 imports were verified in the integrated kernel export table.
  Its stripped SHA256 is
  `4fb6543165a28c3ba28552ca76bd4b073f6bdb1751fb49845a966350330575df`.
  Repacked and checked the integrated root inventory: only that module
  changed, and all bytes outside root A remained identical. Installed
  after a verified backup, with full physical root A readback SHA256
  `ae88d11da47ef706b8685e0d362b1af1c4966339c358a758bd222eb08b4f9deb`.
  Factory diagnostics now share the capture on both vendor entry scripts.
  The independent mainline report records if no vendor handoff was seen;
  the previous card produced no report. Eleven diagnostic, six policy,
  and seven mainline FAT sandbox scenarios passed. Copied the three
  checked scripts on the physical card and preserved the diagnostic request.
  Implemented Display > TV menu fit, centered from 100 to 80 percent
  in five-percent steps, with the video underlay scaled with the canvas.
  Navigation keyboards/remotes with directional, confirm and cancel keys
  now work in the launcher when there is no gamepad; a gamepad takes
  precedence on attachment. The emergency Home chord supports F1+F2.
  The changes have device-specific hooks, native menu tests, ARM64
  syntax checks and a linked ARM64 zyhome helper. The developer device
  checks and scoped workflow compatibility guards pass. Physical TV
  fit/remote validation follows the official build.
  The maintainer was asked to test the new Wi-Fi module and shutdown
  diagnostic before the next image is finalized.
  Native menu and device checks pass, including the actual TV Display tab,
  overscan geometry, controller replacement and emergency navigation input.
  The ARM64 launcher sources passed syntax checking and zyhome linked.
  Dispatched
  [51985479658](https://github.com/josepilas/ZyperBox/actions/runs/51985479658)
  from `c551c21d2a23aa32107579a2f923082c874566d5` for
  `v0.1.2-p281-preview`, reusing the latest validated vendor payloads. The
  image will be verified before release publication; the power timer test
  may require a further kernel correction.
  Run 51985479658 successfully built its FIP and SD image and uploaded
  the checked artifact. Logs confirm the new SSV6051 patch was applied
  and the module and TV launcher rebuilt. Independent extraction confirms
  the compressed file checksum, layout/FIP, all 52 kernel fragment
  settings, updated boot diagnostics, patched module imports, and TV fit
  and navigation markers in the actual compiled seed programs. The xz
  is 345485508 bytes, SHA256
  `2287b41a0680b40db07027f1ba2a99ae29beceace44f318df0813111e54ff8a4`;
  raw image SHA256
  `03e00fe32210a986a809a9eb8e1efa280e7047713350c97bd7c2c1b59cabc97d`.
  The MXQ card already has the DMA-fixed module, matching shutdown kernel,
  and updated factory diagnostics. Installed the verified official
  `zyperos.elf`, `diatom` and `zyhome` binaries into its data payload with
  individual backups and hash readback; updated their manifest entries,
  SHA256 `d97cdc231700462dda105734cfc4c5ee09217670517ee9b924a084da06426211`.
  The temporary power probe remains installed for the next physical test.
  The resulting card is a test installation composed of the verified
  integrated kernel/root, the locally rebuilt DMA-corrected driver, and
  the new official user-facing programs. The freshly built full image
  contains all committed changes; the temporary card probe is separate.
  The checked TV/Wi-Fi image was staged as the v0.1.2 draft, but the
  user specifically requires a true Power off and the physical test
  with the earlier SMC/WFI patch still restarted Android. Added the
  documented GXL VRTC firmware timer to both board trees, built its
  driver into Linux, and implemented shutdown alarm programming with
  an explicit zero for a disabled or expired alarm. This follows the
  kernel RTC shutdown proposal by Jerome Brunet (2026-12-17) and the
  vendor P281 SCP's AO_DEBUG_REG2 contract. A queued future alarm can
  still wake the box; an unused alarm cannot retain a stale interval.
  This is a likely cause rather than a physically measured timer value.
  All three patch paths applied cleanly against the 7.1.2 inputs, the
  modified RTC object compiled ARM64 as a module and built-in, and both
  DTBs were compiled and checked for `amlogic,meson-vrtc` at register
  offset 0xa8. Workflow/cache guards and actionlint passed. The release
  job now retargets an existing draft to the exact source of the new
  checked build before updating the asset. The current draft remains
  unpublished until the image with this kernel correction is built.
  Dispatched the full final preview
  [51988382719](https://github.com/josepilas/ZyperBox/actions/runs/51988382719)
  from `01061de3744add87443e47b55eb3ed4c8479bf9d`, reusing the verified
  vendor artifacts from the two prior runs. The workflow will rebuild
  Linux and both external radio drivers, run both P281 make targets,
  check the resulting artifact, and publish the unstable v0.1.2 release
  automatically upon success. This also keeps the authorized release
  moving if the maintainer's computer loses power again.
  While the full kernel build runs, assembled a local hardware test of
  the same VRTC driver as an ARM64 module for the currently installed
  7.1.2 kernel (its existing VRTC option was modular). Module vermagic
  matches and all 14 imports are explicitly exported by the installed
  kernel. Module SHA256
  `f98502bfe126ac4ea9c1693444d02a20eaa40b997d8234fdaf08b19264440617`.
  Added the VRTC node to copies of the actual P281 and P282 card DTBs and
  compared the decompiled trees to verify no other property changes.
  Installed both DTBs with backups, added the temporary module to the
  user's card, and inserted a guarded diagnostic module loader with
  startup logging. The card has the new TV launcher, repaired Wi-Fi
  module, and both the kernel RTC driver and diagnostic timer-clear path.
  The official image builds VRTC in and does not require those local
  diagnostic files. Requested another combined Wi-Fi and real power-off
  test; physical results remain outstanding.
  The intermediate TV build had already uploaded its verified artifact,
  but its optional Buildroot cache archive held the final release run in
  the concurrency queue for approximately 20 minutes. Requested cancellation
  of run 51985479658 after product upload so run 51988382719 can proceed
  using the previous successful build cache and the verified vendor artifacts.
  The cancellation and force-cancellation requests still left the
  intermediate cache job running and the final build pending. Separated
  publishing builds from nonpublishing checkpoint jobs in workflow
  concurrency, keeping all release jobs serialized with each other.
  The pending final dispatch can now be superseded without waiting for
  the unrelated checkpoint archive.
  Canceled the pending run 51988382719 and dispatched independent
  [51990092957](https://github.com/josepilas/ZyperBox/actions/runs/51990092957)
  from `050934dc1d4bf16ff24f9d0b282fd94298339ea9`. This is the new
  v0.1.2 publishing run with the verified final VRTC kernel source.

- **2026-12-26** (session 18 continued after power interruption): the
  actual MXQ boot log confirms PSCI v0.2 and Meson secure monitor support.
  Vendor GXL Linux and U-Boot prepare shutdown with SMC `0x82000042(1)`
  before PSCI SYSTEM_OFF and place stopped secondary CPUs in WFI. Added a
  P281/P282-specific kernel patch implementing those steps and verified a
  clean application against Linux 7.1.2. Actual shutdown remains untested.
  The preview workflow now cleans patched Linux sources and rebuilds the
  external SSV6051 module when Linux or the module changes. The vendor and
  cache compatibility guard checks and actionlint passed.
  Factory U-Boot diagnostics are opt-in via `zyfact.req`; they capture the
  boot-policy variables and saveenv result, with a mainline FAT fallback
  for vendor builds without fatwrite. Six diagnostic cases, six existing
  factory policy cases and seven mainline boot cases passed in U-Boot
  sandbox. Backed up and updated the three boot scripts on the MXQ's
  P281BOOT partition, verified their hashes, preserved P282 selection and
  slot state, and placed the one-byte diagnostic request. The next AV boot
  will collect information to identify the remaining automatic boot failure.
  The two patched kernel objects also compiled with the ARM64 GCC 13
  toolchain. Disassembly verifies the shutdown SMC register arguments
  and the DSB/ISB/WFI branch; both delivered DTBs have the matching
  compatible. Dispatched full preview build
  [51946003089](https://github.com/josepilas/ZyperBox/actions/runs/51946003089)
  from `d5e6ed257d0a51a3ded233d687b2691532d8ce87`, reusing verified vendor
  payloads from runs 51197905346 and 51109687443. The workflow will run
  both P281 build targets before the corrected artifact can be published.
  The shared fragment also builds RTL8188EU for USB adapters. The cache
  guard was extended to clean that external module on Linux changes.
  Supersede the first dispatch before its image job starts so both
  external drivers are built against the new kernel.
  The replacement build is
  [51946146812](https://github.com/josepilas/ZyperBox/actions/runs/51946146812)
  from `4945904`; cancellation of run 51946003089 was requested before
  the image job began.
  The interrupted interim Wi-Fi image assembly was recovered and
  verified: its full SHA256 is
  `fd357011325907128a080696986706b2fa7daae7b82af6e8420ec5c578ed427e`.
  Filesystem inventory comparison proves that only `extra/ssv6051.ko`
  changed; depmod files and bytes outside root A are identical. The prior
  root A was backed up and its known SHA256 checked on the physical card.
  Installed the 512 MiB root A and verified its full readback SHA256
  `4b6e23e592be1147ca6fc77ec637a7dbe541705667262939f84c153a5a14ce53`.
  The P282 board selection, slot metadata, data partition and firmware
  pair are intact. Requested Wi-Fi association and factory-boot diagnostic
  retest; the integrated kernel from the official build is still pending.
  The replacement official build finished both make targets. Its log
  confirms a fresh Linux 7.1.2 patch application, RTL8188EU rebuild and
  installation, and SSV6051 MAC I/O patch application and module install.
  The checked image artifact was downloaded, its xz checksum and integrity
  verified, and the raw image's partition layout and FIP signature checked.
  All 52 kernel fragment settings match. The actual Image contains the
  new firmware shutdown handler and the boot scripts contain the opt-in
  factory diagnostics. The packaged SSV6051 module imports the new
  `kernel_read`, `kernel_write` and `mac_pton` functions. Verified exact
  startup scripts and extracted the seed binaries. The compressed image is
  345500476 bytes, SHA256
  `69636f83dac4ac70df19d10229e1add265b93797cb8cb8f08bbf8dc846f508f6`.
  Raw SHA256
  `958bed9f403d51c3a0e77c2d662a649c1ec78088cf6baccda2e3dad2297494b4`,
  root A SHA256
  `7724ca481abd460111a3ec986a586aea0bc75428ed000c06f4230db67479c733`.
  The SD card has been disconnected for the physical Wi-Fi test; the
  integrated shutdown kernel is ready to install once the card returns.
  Published the corrected unstable prerelease
  [v0.1.1-p281-preview](https://github.com/josepilas/ZyperBox/releases/tag/v0.1.1-p281-preview).
  Verified the GitHub asset is uploaded, its digest equals the checked
  local xz, the release is public and flagged prerelease, and its Git tag
  resolves to the exact build source
  `49459048763b768e0078377a3acd5c1c958e9292`. The image includes the FIP
  from the successful bootloader target. The notes identify the two test
  boards and the initial preview purpose. Physical Wi-Fi association,
  power-off and cold-boot behavior remain pending.

- **2026-12-25** (session 18, resumed after another power loss): physical
  retest confirms both launcher and game sound now work perfectly. The
  watchdog stop parameter prevents the unintended Android restart, but the
  box remains on its final Linux screen rather than powering down. Cold
  boot still requires the AV button. The factory environment needs to be
  measured before changing the boot policy further. SSV6051 binds to
  SDIO `3030:3030` at 3.79 seconds but the full returned kernel log proves
  a NULL function call in `write_mac_to_file` (PC 0x0, LR in ssv6051),
  leaving an empty MAC file on the exFAT data partition. Linux 7.1.2 exFAT
  exposes `read_iter`/`write_iter`, not the old direct read/write callbacks
  the driver used. The package patch uses `kernel_read` and `kernel_write`,
  the requested creation mode, canonical two-digit hexadecimal MACs and
  validates parsing. The rebuilt ARM64 module has SHA256
  `1d2a4f03e417d5023f46c363377750646e1a8b1f88a11569ee1afa132331ca44`
  and all 147 imports verified as actual kernel export-table entries in
  the installed Image. Physical retest pending.
  Official build [51197905346](https://github.com/josepilas/ZyperBox/actions/runs/51197905346)
  from `b228412` completed successfully, including FIP, kernel, image and
  cache. Its downloaded xz SHA256 is
  `5c1878237cf8ec21db4d020dab31c6e792c5e7dade5d3e9b1690652daa6b6d04`.
  This artifact predates the SSV6051 MAC fix, so the corrective release
  will target the subsequent patched build. The original published
  `v0.1.0` remains unchanged.

- **2026-12-22** (session 17, physical follow-up): the user confirms the
  new Game/Menu actions are reachable. Power off restarts Android rather
  than staying off. Super Mario World visibly runs and responds, but the
  entire system is silent. The returned log proves Diatom initialized
  Meson HDMI and loaded SNES9x 2010 (checksum OK); it ran 11081 frames at
  60.09 fps, 15001653 nonzero output samples, no dropped audio frames.
  The emulator's original display failure is resolved on this unit.
  The GX AIU HDMI I2S mux starts disabled on relevant mainline boards;
  added a P281-owned ALSA initializer selecting named `I2S` and checking
  the actual control readback before launcher startup. Upstream Linux
  7.1.2 `aiu-codec-ctrl.c` supplies that enum; the target helper was built
  against the delivered runtime and QEMU resolves its dependencies.
  The GXBB driver's watchdog has no shutdown callback. Add the upstream
  watchdog-core `watchdog.stop_on_reboot=1` parameter (stops hardware on
  orderly HALT/POWER_OFF independent of NOWAYOUT). The actual reboot
  source is not yet conclusively demonstrated, so retest shutdown.
  The user also requests no AV button after first boot. Split the factory
  entry scripts: on the known `run storeboot` factory command, recovery
  saves a cold-SD preference with the original Android fallback. Warm
  reboot still selects Android. The disable file restores the original
  preference, and unrelated custom boot commands are left intact. The
  U-Boot sandbox passed activation, cold SD, warm Android, failure to
  save, custom policy and restore cases. The hardware path is untested.
  A checked interim image was assembled from the already built controller
  image (retaining its actual kernel and FIP) for the present card. It
  installs SSV6051 rebuilt for its exact 7.1.2 config, with all 144 imports
  verified in the kernel export table, the two already-shipped providers,
  firmware links, verified local boot helper, and the four updated seed
  programs. `depmod` and all three module dry-run resolutions pass. The
  rebuilt SquashFS is 390320128 bytes, fits the 512 MiB slot; every
  unpacked file/mode/owner matches its intended inventory, and bytes
  outside root A are identical. Raw image SHA256
  `fedfb12dcd3e4b4e726cfe866a5f87c4071f269fd92dd3cf12d1139f96da517c`,
  root A `f92b97744ff1d6192f4e8588878deb231d8a04067f8f3fbeb648bc3af7901437`.
  The elevated writer backed up the old root A, installed the complete
  512 MiB slot and verified readback against the hash above. Three new
  FAT boot scripts were individually backed up, written and verified;
  P282 selection and slot state were preserved. Restored the original
  diagnostic device script, archived the temporary diagnostic markers
  and executable, and flushed both volumes. The card now awaits the
  one-time AV activation and sound/Wi-Fi/shutdown/cold-boot test.
  The previous official run `51109687443` rebuilt all fourteen vendor
  artifacts successfully and saved its cache; the image failed at GCC15
  compiling `sysmenu_screen.c` because `remember_place()` was missing its
  declaration. Included its existing `place.h` header. The next run can
  reuse those fresh vendor artifacts and the verified cache.
  The same run built and installed `ssv6051.ko` into `updates/` with the
  official Buildroot kernel and toolchain before the launcher failure.
  Refreshed build [51197905346](https://github.com/josepilas/ZyperBox/actions/runs/51197905346)
  uses `b228412a11daf3e011eddda91fa34decf0c20707`, reuses vendor run
  `51109687443`, and has automatic publication off.

- **2026-12-22** (session 16, power-loss recovery; resumes the December 18
  test): the maintainer confirmed
  Home now opens the menu and asked for software shutdown as the immediate
  priority. Power off and Restart to Android are implemented on the System
  tab; the latter commits an atomic restart flag for the normal factory
  boot path. All eight translations, menu/profile/platform tests and the
  native application build passed. The emergency MENU+START helper now
  watches for removable controllers and clears its chord on replacement;
  native and ARM64 tests also replay the real Home input and trigger noise.
  The returned SDIO probe after loading both existing modules reports
  `mmc2:0001:1`, SDIO ID `3030:3030` (SSV6051) at 3.86 seconds. This is
  the first verified internal radio identity. Buildroot driver/firmware
  integration is being prepared from the pinned surveyed source.
  The P281 Diatom port now discovers Meson's connected HDMI controller
  and uses GLES2-compatible shaders and uploads. Native P281, Pixel 2
  and R36S port compilation, Mesa software GLES2 framebuffer/filter
  tests, and DRM enumeration tests pass. The previously shipped SNES9x
  2010 core was exercised locally against the maintainer's Super Mario
  World ROM using Cortex-A53 QEMU and the delivered ARM64 runtime: 600
  frames, 261 distinct pictures, 434 multicolor pictures, 319796 audio
  frames and 600 input polls. That establishes core execution; HDMI
  presentation, game controls and audio on the actual MXQ still need a
  physical test. The corrective preview remains a draft while the
  integrated image and card installation are completed.
  The immediate power-menu update was built locally for Cortex-A53 from
  `bcc68b9` with all 1339 source inputs matched to the checkout and the
  verified image's runtime libraries used for linking. The complete
  launcher and emergency helper passed eager target-loader binding under
  QEMU; the launcher's ALSA null-device exercise passed. On December 22
  the card received `zyperos.elf` (SHA256
  `792ed65e2ffac5bb24972e9f00b14e8b1438bd91cddaba99604400f0afb760cf`),
  `zyhome` (`2b4b1fab9e6a5a644156af0651544f9dde9a16c9cbd21522aa670a5ce9ea5df0`)
  and the matching `launch.sh`. All three originals and `.files` were
  backed up locally before copying; the three new files and manifest were
  readback-verified and the data volume flushed. The user can now reach
  Power off and Restart to Android under Menu > System on the next boot.
  Physical confirmation still pending. The SSV6051 firmware pair has
  also been placed and hash-checked on the owner's card under
  `Firmware/ssv6051`; the matching driver must still be installed.
  The corrected Diatom program was then built locally for Cortex-A53
  against the delivered ARM64 libraries. Target-loader eager binding and
  its CLI start passed; native strict compilation and GLES2, DRM and
  in-game input tests passed. It shares the removable pad decoder for
  hats/triggers and clears/resynchronizes held input on loss. Its installed
  SHA256 is `d60abfdd80a315e5459cbe0cc01c9ff550fb3d05873aedd15fa5c3a2b55de1ab`.
  The original Diatom and manifest were backed up, the replacement and
  updated manifest verified by readback, and the data volume flushed.
  The maintainer is testing Super Mario World and the new Power off menu
  together. GLES3-only GPU cores remain outside Mali-450's capabilities.
  The SSV6051 Buildroot package now pins the surveyed X96 Mini driver,
  rebuilds its module against the image's kernel, and starts it after the
  data volume is mounted. It verifies and reads the owner's firmware from
  `Firmware/ssv6051`; the release image carries the module and links.
  Firmware redistribution permission was not located. The private card
  already contains the verified separate firmware pair. The module was
  also compiled against the existing card kernel's exact configuration
  for an interim root slot update. Its actual radio association remains
  untested. A full make-based preview build will follow through CI with
  the workflow's source compatibility and product verification gates.
  The full integrated build is running at
  [51109687443](https://github.com/josepilas/ZyperBox/actions/runs/51109687443),
  source `568c0327e4e2afacead067485e38d774acdca6dc`, automatic publication
  disabled. The older per-core vendor artifacts expired, so CI rebuilds
  them as needed. The exact cache/config/source guard checks pass; the
  image and SSV6051 rootfs validation gates are enabled.

- **2026-12-18** (session 15, resumed after power loss): the maintainer
  requests the card, repository and corrective release updated, adds a
  failed Super Mario World test, and asks for every reported issue to be
  resolved. The returned diagnostic log proves Home emits `BTN_MODE`
  (316) down/up, with A 304, Select 314 and Start 315. The launcher's raw
  log sees those same events; do not guess a new physical mapping. More
  precise UI behavior is being clarified. The SNES attempt selects
  `snes9x2010`, but Diatom exits with `no connected panel` before any core
  starts; the same display initialization defect blocks other emulators.
  P281-owned KMS selection and complete GLES2 presentation work are in
  progress, preserving handheld defaults.
  Loading `pwm_meson` succeeds, but exposes the next exact SDIO blocker:
  `pwrseq_simple: reset control not ready`. The shipped Image contains
  `CONFIG_RESET_GPIO=m`; Linux 7.1.2's simple MMC power sequence requests
  that GPIO reset controller. It is now required built in too. All other
  suppliers were audited from the actual P282 DTB and Image configuration;
  the fresh Kconfig merge verifies all **52** fragment settings. No radio
  ID has been observed, so no chip-specific driver is guessed. The updated
  static diagnostic subscribes before loading both shipped modules, was
  ARM64-compiled, copied/readback-verified on the card and flushed (SHA256
  `1d71efd1bacf16b09f19bb7534a3c568b5f60d5defc6a98f1383efb9fc85996f`).
  Its next physical test is pending. Power off and Restart to Android
  menu code is implemented locally with P281-only capability gates;
  menu tests, all eight languages, profile/platform checks and native plus
  ARM64 atomic restart-request tests pass. Full application compilation
  and the integrated image/card/hardware tests remain to be completed.

- **2026-12-14** (session 14, menu and Wi-Fi bring-up): the maintainer
  confirms that the RK707 is detected and most controls work. Its
  center/Home button does not open Config. The returned launcher log
  proves late keyboard-to-XInput discovery, reported stick/hat/trigger
  ranges and progress through the A/B/X/Y tutorial; it stops at MENU.
  Raw button events were not enabled, so the Home button's emitted code
  is not yet known. The independently started `zyhome` also exits before
  a pad appears; that is a separate hot-plug defect in its emergency chord.
  Wi-Fi never reaches SDIO enumeration: the setup log says
  `sdio-pwrseq` waits for `wifi32k`, and that clock remains deferred.
  The shipped Image's actual IKCONFIG has `CONFIG_PWM_MESON=m`, while
  the upstream shared tree feeds wifi32k from PWM_E. There is no automatic
  module loader. The P281 fragment now requires PWM, Meson PWM and the
  PWM clock provider built in; the image checker will enforce all three.
  The actual radio ID and its driver/firmware remain unproven until that
  bus can start. A static optional `tools/p281-hw-probe.c` diagnostic
  subscribes to kernel SDIO/input changes before loading the already
  shipped `pwm_meson` module and records pad capabilities/key events and
  relevant kernel messages without grabbing input. Native and ARM64
  compilation pass with warnings treated as errors. This permits a
  hardware identification test before the next full image build.
  Fresh Linux 7.1.2 Kconfig merge/olddefconfig verifies all **51** requested
  fragment settings; actionlint and diff checks pass. The updated kernel
  has not yet been built or installed. The diagnostic ARM64 executable,
  SHA256 `5fd077c63691179fa155ffc905a73571d8fdb748d7d52d4ecb1f4e154081aeee`,
  is copied and verified on the data partition. Its temporary `device.sh`
  launch hook and input-debug marker were installed after backing up the
  original script in local `work/mxq-before-home-wifi-probe`; no root/boot
  partition write was needed. The volume was flushed. The next test asks
  for A, Home, Select and Start separately, then the card/logs back. Restore
  that original script and remove the two diagnostic markers/executable
  after collecting this test; keep the diagnostic logs. The regular
  payload manifest was preserved.
  The maintainer additionally requests menu actions for **Power off** and
  **Restart to Android**. Both are in scope; implementation and tests are
  pending. Stock Android and internal storage must remain intact. The
  corrective preview remains a draft while these reported issues and
  requested actions are completed.

- **2026-12-14** (session 13, RK707 controller image): resumed the tested
  controller work. P281 now watches `/dev` and `/dev/input` with inotify,
  registering watches before its initial scan and reacting to node
  creation, removal and permission changes. It enumerates event nodes
  without a fixed event-number limit; there is no timer scan or retry
  loop. Disconnects clear held buttons, chords and old axis ranges.
  The selected pad's EVIOCGABS ranges/current values/flat now reach the
  shared input engine. Its reported flat replaces the unmeasured R36S
  deadzone floor. For the RK707's actual wired-Xbox `045e:028e` protocol,
  P281 converts hat axes and analog triggers into the profile's direction
  and trigger keys. Pads already advertising digital keys keep that path,
  avoiding duplicate presses/releases; trigger conversion uses the
  reported range's midpoint. No shared handheld input behavior changed.
  Focused discovery/decoder tests pass natively and as ARM64 under QEMU:
  keyboard-to-XInput replacement, late directory/node creation, nodes
  beyond event31, permission changes, removal/reconnection, axis metadata,
  hats, triggers and digital/analog deduplication. Full P281 platform
  native compilation and `check-inmodel` (13216 checks, six profiles)
  pass. The installed kernel already enables `CONFIG_INOTIFY_USER=y`.
  The preview workflow now runs the controller test and checks the final
  SquashFS has P281's own inittab and no `S40usbgadget`. Its source/cache
  guards cover the exact new inputs; successful build state is preserved
  after artifact upload as well as failed state, so subsequent controller
  work can reuse the corrected kernel. Cache failures remain visible.
  Windows permits normal boot/payload file updates, but denied raw access
  to the SD's Linux system partition without elevation. A local updater
  was file-tested to back up and replace only the existing 512 MiB root-A
  slot, validate image/card geometry and hashes, and verify readback.
  [Run 49210471776](https://github.com/josepilas/ZyperBox/actions/runs/49210471776)
  built the controller candidate from
  `081153bd35df3fac7c3a962e0cdf2792990dfce7`, reusing unchanged vendor
  payloads from run `49126250257`, with automatic publication off.
  The shared input header also invalidates Diatom's cached build because
  its P281 port includes that profile. Controller tests, both make targets,
  all 48 embedded-kernel settings, P281's inittab/no-gadget checks, the FIP,
  FAT contents and xz checks passed; image and logs uploaded successfully.
  The overall run then failed while exporting the build cache: the runner
  reported `System.IO.IOException: No space left on device`. This is not
  a fully green CI run; the cache export is being corrected separately.
  The downloaded image also passed local xz, layout, FIP, ARM64 payload,
  kernel-config and extracted-rootfs checks. Artifact sizes/checksums:

  | Candidate | Bytes | SHA256 |
  | --- | ---: | --- |
  | `p281-sdcard.img.xz` | 345409516 | `e12500dd91edcbbc0e942baba4ba59b2cf32dab1fe065d82febcfb7eb8eeec70` |
  | `p281-sdcard.img` | 1157627904 | `5ec3823ad1f36b3672ea3db2b0da45958fe24befd8fb5c0306b6626c78754e4d` |

  After the maintainer approved Windows elevation, the root updater
  backed up the original 512 MiB root-A slot and replaced only that slot
  (offset 83886080, length 536870912). Complete readback matches the
  candidate root region, SHA256
  `cc4ebc829ffba48df6125ef55d20717214e154be2f0b0265ba68b8b818d8a994`;
  the MBR was unchanged. A hash-checked plan backed up and replaced four
  payload files (`device.sh`, `diatom`, `zyperos.elf`, then `.files`),
  preserving player settings and other data. Seven boot files were
  compared with the candidate after copying; `zy_board=p282` and boot
  state were retained. Both Windows volumes were flushed. The launcher
  now installed has SHA256
  `806d660b600a3142c2348ea696e0fcec71ba4829394ba4473444f47112884382`.
  The card is ready for the maintainer's physical RK707 game/XInput-mode
  test; controller operation is not yet confirmed. Corrective release
  draft `480769270` now targets this source with asset `878235157`;
  GitHub reports the exact candidate size and SHA256 above. It remains a
  draft pre-release pending the retest; the published
  `v0.1.0-p281-preview` remains unchanged.
  The payload inventory also exposed an older shared index anomaly:
  `.files` lists an empty `.files.new` that is renamed away by post-build.
  The update plan verified actual seed files and recorded that exact
  absent temporary entry; no firmware index change is included here.
  Corrected the workflow's cache lifetime: discard the restored archive
  only after a successful extraction, reclaim Buildroot's regenerated
  rootfs/genimage staging and the independently rebuilt bootloader, and
  remove card/rootfs/FAT copies only after successful artifact upload.
  Keep installed Image/DTBs, target, compiler, kernel objects and every
  package stamp. Measure the compressed checkpoint before allocating it,
  enforce that reservation, validate it, then release the source volume
  before Actions creates its outer cache archive. Both archive stages
  check measured size against available space and fail explicitly if it
  cannot fit. No check is ignored. A real Docker fixture verifies retained
  build state, excluded scratch files, volume release and both archives;
  eleven transaction cases cover success, failed-build retention, absent
  volume and archive/space/growth/release failures. Actionlint, Bash syntax,
  diff checks and cache compatibility/negative guards pass; peer review
  found no blocker. Hosted-run disk usage still needs validation. The
  preflight compresses each archive an extra time to measure its size.
  [Run 49229891944](https://github.com/josepilas/ZyperBox/actions/runs/49229891944)
  completed successfully, validating the cache correction from
  `43101f433f4eb1572612f669a8595a6c4c42ddbc`, with publication disabled and
  unchanged vendor payloads reused from run `49210471776`. This run does
  not replace the verified image already installed on the MXQ card or
  change the corrective release draft's source.
  All fourteen vendor jobs, both make targets, product checks and the two
  cache stages passed. The inner archive measured 6444424872 bytes with
  90038026240 available; after source-volume release the outer archive
  measured 6380705781 with 107207122944 available. Actions saved the new
  `49229891944-1` checkpoint. Automatic publication was correctly skipped.
  A separate read-only diagnosis now proves Diatom's display selection
  defect: the returned log assigns Lima minor 0 and Meson HDMI minor 1,
  while P281 inherits Pixel 2's fixed `/dev/dri/card0` open. Lima is not
  a KMS display device, so resource discovery fails before EGL starts.
  A future P281-owned selection hook must enumerate and validate the
  Meson display instead of assuming card1's probe order. The inherited
  ES3 context and shaders also need a complete GLES2 path for Lima;
  no EGL failure has yet been observed because discovery exits first.
  Neither gameplay correction is included in the controller candidate.

- **2026-12-13** (session 12, first UI boot and controller): the maintainer
  confirms that the corrected card finally boots. Its returned games
  partition contains the installed payload and launcher log: copying
  completed at 76.71 seconds, Lima and Meson HDMI initialized, and SDL
  rendered through `opengles2`/`KMSDRM` at 1280x720. The first-start
  language screen appeared. Audio output and game execution are not yet
  tested; Diatom logged `no connected panel` and still needs investigation.
  The controller initially described as Xbox/XInput is a **Rii RK707**,
  with its 2.4 GHz USB receiver. Windows first identified its keyboard
  mode as `1997:2535` (`mini keyboard`); after switching modes it identified
  as Xbox 360 for Windows, `045e:028e`. That is wired-Xbox-360 protocol
  emulation over the RK707's wireless link, not Microsoft's 360 wireless
  receiver protocol. The kernel already has xpad built in.
  Two proven port defects explain why changing/connecting gamepad mode
  after startup fails. The inherited Pixel 2 `S40usbgadget` writes
  `device` to USB role switches; the MXQ log records `switching to Device
  Mode` at 77.07 seconds, immediately after the initial copy. P281's
  host-only ports must not run that gadget startup. Its own post-build
  hook and inittab now remove the inherited gadget and handheld-only
  role/gauge/jack services, retaining the shared boot/watchdog/shutdown
  order. Fresh/stale P281 staging tests and a Pixel 2 control pass.
  Separately, the P281 backend only scanned input at startup or loss of
  an already open pad. No pad at startup meant no later discovery, and
  the backend never supplied evdev axis ranges to the shared input
  engine. Event-driven device discovery and axis initialization are being
  implemented. The actual `045e:028e` protocol also uses hat axes and
  analog triggers, which need translation for this profile's key inputs.
  The already staged `v0.1.1-p281-preview` stays a draft while these
  corrections are completed and tested. The original published preview
  remains untouched.
  The P281-only host startup correction is committed separately from the
  input work. Its post-build wrapper is executable (`100755`) and removes
  the inherited gadget initializer after shared preparation. Source review
  confirms that GXL's manual-switch warning does not refuse the request:
  the device-mode log precedes regulator/PHY changes, so it proves entry
  into that path but not by itself a completed physical port transition.
  A Git mode audit caught Windows' path-only commit recording the new
  post-build hook as `100644` despite its staged executable bit. Corrected
  the committed mode to `100755` before starting the image build; Buildroot
  executes this hook directly.

- **2026-12-13** (session 11, MXQ/P282 boot repair): the maintainer's box
  is an MXQ Pro 4K 5G, reported as `gxl_p282_1g` and compatible with
  `gxl_p281_1g`. Holding its hidden AV reset button with the initial
  preview reached Android recovery. Inspected the written card at `D:`:
  `P281BOOT`, FAT, disk 1, offset 16 MiB, length 64 MiB; kernel and both
  mainline DTBs were present under `a/`, but no Amlogic entry autoscript
  existed. Backed up its boot files before changes. No Linux boot log or
  launcher success was reported.
  Proven protocol mismatch: the
  [factory P281 recovery source](https://android.googlesource.com/platform/external/u-boot/+/refs/heads/android-tv-9.0.0_r1/board/amlogic/configs/gxl_p281_v1.h)
  loads `aml_autoscript` from SD `mmc 0` before Android recovery; it does
  not discover a distro `boot.scr` by itself. The card now includes a
  source-built entry as `aml_autoscript` and `s905_autoscript`, and raw
  mainline BL33 as `u-boot.ext`. It loads at the ELF's linked entry
  `0x01000000`; this is not the FIP. Factory `go` directly calls the entry
  without cleanup, so the script disables data/MMU and instruction caches
  to meet mainline ARMv8 startup's contract. There is no `saveenv`, reset
  loop or internal-flash write.
  A second proven error was the SD root: both actual card DTBs alias
  `mmc0` to SD controller `mmc@72000` and `mmc1` to internal eMMC
  `mmc@74000`. Linux uses those aliases for `mmcblk` names; the old
  `/dev/mmcblk1p2` pointed away from the SD card. The default and device
  fallback now use `/dev/mmcblk0p`; slot A remains partition 2, B 4.
  The P212 U-Boot config also disabled `setexpr`, which the shared A/B
  script requires. Enabled it and rebuilt pinned U-Boot v2025.10; fresh
  Kconfig checks confirm all 12 required command/features. Explicit
  `zy_dtb` now wins over `zy_board`, as documented, and failed kernel/DTB
  loads no longer fall through to `booti` with stale memory.
  Prepared and copied five boot files to the existing card, selected
  `zy_board=p282`, verified every copied SHA256, and flushed the volume's
  write cache. The kernel, both DTBs and root filesystem were preserved.
  The raw `u-boot.ext` is 735888 bytes, SHA256
  `5ba67247b7018f50aebd5cff1cbf3c441d1e73995c66e7ded2cf5184c6f4fe99`.
  Both script containers pass `mkimage -l`. The mainline DTBs already
  supplied with the kernel are used directly; vendor `gxl_*.dtb` files
  and a cosmetic `dtb.img` rename do not implement the missing entry path.
  The second physical retry showed a frozen Android logo with visual
  artifacts. Reading the card afterward proves that the chainload worked:
  Linux 7.1.2 mounted `/dev/mmcblk0p2`, ran init on the P282 tree with all
  four CPUs and 911 MB reported RAM, detected the USB mini keyboard, and
  created the exFAT games partition 3. `zyperos-setup.txt` records setup
  failing at 4.23 seconds because the launcher could not be copied; the
  games partition remained empty.
  Extracted the actual kernel's embedded IKCONFIG from `D:/a/Image`.
  `CONFIG_EXFAT_FS` is disabled, so datapart can format the partition but
  cannot mount it; the next init action's `mkdir` then hits the read-only
  root. `CONFIG_DRM`, Meson HDMI and Lima are modules, as are several
  network/audio parent dependencies, despite the fragment's requested
  built-ins. There is no early module loader. This explains why the
  factory framebuffer remains and the launcher does not start; it is not
  evidence of a failed FIP or missing DTB. Repairing the built-in dependency
  chains and validating fresh Kconfig is the next action.
  Seven exact boot-script cases passed using U-Boot v2025.10's real old
  hush parser and FAT driver: default A, P282 A, explicit DTB override,
  slot B, third-failed-trial rollback with saved-state readback, and
  missing-kernel/missing-DTB stops. Shell syntax, `check-plastron-flavors`
  and `check-devicegen` also pass. A successful launcher/HDMI start remains
  unproven.
  The kernel fragment now includes exFAT and the built-in DRM/Lima,
  Ethernet, gamepad and audio dependency chains. Corrected the invalid
  `MTD_NAND_RAW` and `SND_SOC_MESON_AIU` names to `MTD_RAW_NAND` and
  `SND_MESON_AIU`. The DT's internal Ethernet PHY also needs the Meson GXL
  MDIO mux built in. A fresh arm64 defconfig/fragment/olddefconfig from
  kernel.org 7.1.2 (tarball SHA256
  `37198c93727be247c9fb5309bb86cd5e496c61e5322cd8c4eca9476bb0b5883f`)
  resolves all 48 fragment assignments exactly. exFAT's default UTF-8 path
  uses the built-in NLS helpers directly, so no guessed charset module
  setting was added.
  `check-p281-kernel.py` verifies every fragment assignment against the
  shipped Image's embedded IKCONFIG before card assembly. It rejects the
  old preview's missing/modular drivers and passes the fresh generated
  configuration. The workflow permits only the reviewed kernel selector
  changes when restoring compiled state, and uses Buildroot's
  `linux-reconfigure`: its Kconfig rule regenerates the kernel config and
  Kbuild rebuilds affected objects, then normal `make p281` regenerates the
  root filesystem and card. Unrelated architecture/system changes still
  reject reuse. The corrected image will be built without automatic
  publication while the physical UI test is pending; `v0.1.0-p281-preview`
  stays immutable and the corrective tag is `v0.1.1-p281-preview`.
  [Run 49126250257](https://github.com/josepilas/ZyperBox/actions/runs/49126250257)
  succeeded from source `35e72ca845980d6302c89e63403cb1c6649b8e67`, with
  vendor reuse from the initial run and `publish_preview=false`. Both make
  targets, all 48 compiled Image settings, the exact embedded FIP and the
  factory-entry files read back from the final FAT passed. The root
  SquashFS is 371.95 MiB in its 512 MiB slot. Downloaded artifact checksum:
  `101bdf2bcf332b9f2263b6f8613385d85bc4863307a9b46eaf12de42b9aef279`
  for `p281-sdcard.img.xz` (345409744 bytes); decompression also verified
  the xz stream. The replacement Image is 46524928 bytes, SHA256
  `8706b10f2d6a9e6b2c3c5709b5f4663198de6bd47108d0f0e58aa431d4847014`.
  Copied that kernel, both DTBs and four boot-entry files onto `D:`,
  verified every copied hash and flushed its write cache. Kept the existing
  P282 settings, boot state, partition table and games partition. This
  card still has the initial preview's root filesystem/payload; the new
  full image also carries the updated device-script fallback. The raw
  mainline U-Boot and DTB hashes match the first repair. The maintainer has
  been asked to try this kernel; setup and the Home screen are still pending.
  Staged `v0.1.1-p281-preview` as a draft pre-release (release ID
  `480769270`, target the exact `35e72ca` build). Its uploaded
  `p281-sdcard.img.xz` asset (`876220396`) is 345409744 bytes and GitHub's
  SHA256 matches `101bdf2b...9aef279` above. Notes are one sentence:
  "Initial preview for testing on the MXQ Pro 4K 5G / P282 and X96 Mini / P281."
  It remains unpublished while the third physical test result is pending;
  no published tag or asset was replaced.

- **2026-12-13** (session 10, preview assembly): resumed from `1327998`.
  Run `49048151503` compiled the complete launcher and generated a 374.08 MB
  LZ4 SquashFS, within the 512 MB system slot. Assembly then failed because
  Buildroot directly executes `BR2_ROOTFS_POST_IMAGE_SCRIPT`, but P281's
  `post-image.sh` was tracked as `100644`. It now has executable mode
  `100755`, like the other boards' post-image scripts; its contents are
  unchanged. The P281 invocation and overlay audit found no other missing
  executable mode: the bootloader scripts are called through `sh`, the
  device script is sourced, and payload assembly sets its launcher mode.
  Cache restore permits this mode-only repair after checking the script's
  blob hash; compiled packages and the root filesystem remain reusable.
  [Run 49063778899](https://github.com/josepilas/ZyperBox/actions/runs/49063778899)
  succeeded from source `99c24165562b7949870ba405655122e41b4d975d` on
  `zyperbox/p281-foundation`, using both requested make targets. The final
  card is 1157627904 bytes; its FAT contains this build's `boot.scr`,
  `a/Image`, both board DTBs, `bootstate.txt` and `p281-boot.txt`. Root B is
  partition 4, and the 374.08 MiB LZ4 root filesystem fits the 512 MiB slot.
  The workflow verified the MBR signature and exact 983040-byte FIP at
  offset 512, confirmed the developer SSH authorized key was absent, and passed xz and
  SHA256 checks before publication. The
  [release](https://github.com/josepilas/ZyperBox/releases/tag/v0.1.0-p281-preview)
  is published (`draft=false`, `prerelease=true`), titled
  "ZyperBox P281 preview (unstable)", with only the requested note:
  "Initial preview for testing on the X96 Mini / P281."
  Its sole uploaded asset,
  [p281-sdcard.img.xz](https://github.com/josepilas/ZyperBox/releases/download/v0.1.0-p281-preview/p281-sdcard.img.xz),
  is 345794052 bytes. GitHub reports its SHA256 as
  `7722a310de3aa2b98fc68fc6986ce1ac1509bef2c241b41680e21d66100310ae`.
  The tag points to the exact built source above; the subsequent worklog
  commit does not move it. No P281 or P282 hardware test has been performed.

- **2026-12-12** (session 9, preview build): resumed from
  `da8906f` and the AMTEST checkout. The host now has 34 GB free; WSL's
  Docker data and the previous bootloader survived. The core inventory is
  29 of 36: FreeJ2ME, both N64 cores, PPSSPP, ScummVM, TIC-80 and
  YabaSanshiro remain. Preserved the uncommitted build fixes: create and
  chown `/work` before Docker's volume copy-up, and expose the cross GCC
  LTO plugin to binutils for mGBA (the installed core and both previous
  independent builds match `27ab6bf8`). Preserved the maintainer's preview
  authorization and documentation changes. `make -C plastron
  p281-bootloader` completed again: the pinned inputs verified, U-Boot
  compiled, and the FIP is 983040 bytes (USB pair: 49152 and 933888).
  `check-devicegen`, `check-plastron-flavors` and shell syntax checks pass.
  A dedicated preview workflow will
  build cores on native ARM runners (the existing x86 cross recipes keep
  their own runners), assemble with both requested make targets, validate
  and xz-compress the card, and publish only the requested unstable tag.
  No box had been tested; completion and artifact checks are recorded in
  session 10 above.
  The first hosted run (`49006422424`, `b933936`) exposed two reproducibility
  faults: PCSX-ReARMed's pinned GCC 12.3 `.3` conflicted with `.4` support
  packages preferred by Jammy's live security repository, and DSperate's
  root container could not read Git metadata from runner-owned checkouts,
  producing an empty version string and a different binary. PCSX now uses
  Ubuntu's signed `20261211T000000Z` snapshot for the complete toolchain;
  only a CA certificate bundle comes from its separate bootstrap stage.
  DSperate trusts just `/w` and `/w/DSperate` inside the disposable build
  container. Both original binary SHA pins remain unchanged. The Git
  ownership failure and its corrected `v3.4.1` result were reproduced;
  hosted compilation will verify both final binaries.
  Run `49011360555` proves the PCSX snapshot fix against its unchanged
  binary pins. DSperate now reports `v3.4.1`, but another byte difference
  remains (`4f3ae012` versus `0361a61a`); all four runtime checks pass.
  Added a manual diagnostic mode that saves its binary, LTO build objects,
  generated version files and toolchain metadata for direct comparison.
  Normal preview builds retain the original hash gate and publication path.
  The diagnostic binary comparison proves the remaining DS difference:
  every executable/data ELF section is identical, while GCC's `.comment`
  changed from Ubuntu `13.3.0-6ubuntu2~24.04.1` to `.2`, changing the build
  ID as well. The DS recipe now owns a pinned Ubuntu image and signed
  `20261211T000000Z` compiler snapshot, retaining the original `0361a61a`
  hash. A relink with four LTO workers reproduced the original bytes, ruling
  out CPU count. Subsequent preview attempts may reuse successful non-DS
  payloads from runs `49011360555` and `49006422424` after comparing source
  trees and checking current patch stamps; unrelated source changes force
  a fresh build. This avoids repeating the already-proven large core builds.
  Run `49013121664` passed all 14 vendor jobs, including DSperate's original
  `0361a61a` hash and its four runtime checks. The hosted FIP build passed.
  The first full card build then stopped at Mesa configuration: Mesa 26.2.6
  accepts `enabled/system/auto` for `mesa-clc` and `precomp-compiler`, not
  `disabled`. Both Lima-only fallbacks now use `auto`; Mesa's driver list
  excludes Lima from OpenCL compiler users, so no host compiler is added.
  Panfrost retains `system`. All 31 target options were checked against the
  SHA-verified Mesa source, and Lima/Panfrost/combined Make expansions pass.
  Source: `meson.options` lines 831-865 and `meson.build` lines 950-974 in
  `mesa-26.2.6.tar.xz` (SHA256 `b9436b3e1a8be76fbd4823dc884f90596ab7c6ac5e1867a305e66ffccfb31a92`).
  Added preservation of a failed Buildroot volume in the Actions cache.
  Restore requires the same configuration and identical source, allowing
  only documentation/workflow or this Mesa recipe change; Mesa is cleaned
  with its Buildroot target after restore. Vendor reuse also verifies each
  component's own compiler recipe and permits independent image changes.
  Run `49034590127` passed Mesa and reached kernel configuration. Its named
  defconfig setting made Buildroot append `_defconfig` to `defconfig`,
  requesting nonexistent `defconfig_defconfig`. The P281 now selects
  `BR2_LINUX_KERNEL_USE_ARCH_DEFAULT_CONFIG=y`, Buildroot's documented
  ARM64 mechanism for plain `make ARCH=arm64 defconfig`; the P281 fragment
  is retained. Evaluation against Buildroot 2026.02.3's `linux.mk` reproduces
  the old target and confirms the corrected one. Cache restore now allows
  exactly this selector correction after comparing every other defconfig
  line, and cleans Linux before resuming. Changes to any other toolchain
  or system configuration still require a clean output.
  Run `49041269819` restored that cache and built Linux and the P281 Diatom.
  Splash installation exposed the next incomplete port: Smart Pro has no
  DRM first-start pictures, its animation is `TSPZ` while the DRM reader
  requires `TSPY`, and the DRM installer did not honor the documented empty
  light-animation setting. The P281 now has its own complete DRM asset pack:
  the Smart Pro's exact pixels in a looping `TSPY` container, the matching
  Pixel animation's loop cadence, and eight first-start language packs at
  1280x720. `make-splash-frames.py --p281` generates the pack with a source
  hash manifest; `--p281-check` verifies reproduction. Every one of the 180
  animation frames and the loop return match their source pixels; all picture
  rectangles and progress bars fit. The generic light-file install follows
  its configuration as the framebuffer installer already did. P281, Pixel 2,
  R36S and Smart Pro install branches pass, and `check-bootslow` passes all
  64 sets using the new P281 pack. Shared runtime C code is unchanged.
  Cache restore permits only these splash asset selections after comparing
  the remaining board configuration, and cleans splash before continuing.
  Run `49046933401` installed the complete splash pack, then reached the
  launcher's final link. The P281 backend lacked all seven `P_*` storage
  globals declared in `platform.h`. They now follow the actual common mount
  and launch scripts: card `/mnt/SDCARD`, payload `ZyperOS`, ROMs `Roms`,
  device settings `.userdata/p281`, shared settings `.userdata/shared`,
  web assets `ZyperOS/res/web` and font `ZyperOS/menu.ttf`. The actual backend
  object exports every path once, a linked C probe verifies the strings
  against the startup scripts, and `check-platform-hooks` passes all 190
  hooks across four backends. Cache restore cleans the launcher package
  whenever this backend changes; vendor core inputs remain unchanged.

- **2026-12-11** (session 8): the preview build, moved into the WSL, and
  a disk fault found on the way. The build host's C: had reached zero
  bytes free, and WSL's ext4 remounted itself read-only mid-build
  (`tar: Cannot mkdir: Read-only file system`, then
  `/var/lib/containerd/.../meta.db: read-only file system`): the
  virtual disk's `df` showed 952 GB free while the host had none, so
  ext4's writes failed at the VHDX. The disk is mostly
  `Ubuntu-24.04`'s image, 87 GB allocated but 33 GB used; WSL's sparse
  conversion refused (`--set-sparse` is disabled for possible data
  corruption), diskpart's compact recovered 1 GB, and `fstrim` cannot
  shrink a non-sparse VHDX. What did work was proved with a 1 GB test:
  writing into blocks an ext4 deletion had freed reused the VHDX's
  already-allocated blocks (host grew 3 MB). So the build moved into
  Ubuntu-24.04: with the maintainer's OK the PS3 and nat64 trees
  (`ps3dev`, `ps3dev-tmp`, `ps3toolchain`, `nat64-build`) and the
  `/var/tmp` omori builds went, 19 GB freed inside the image and every
  LilSmokeOS path kept (`lilsmoke-*`, `gta-vc`, `device-libs`,
  `.local/share/lilsmoke`); Docker 29.1.3 with its data-root at
  `/var/tmp/docker`, qemu-user-static for the ARM64 core containers,
  and the branch cloned there at `c1efd02`. A dArkOS clone image
  (11.56 GB, `Downloads/IO09`) went too, by permission, for host
  headroom. The 18 pinned cores `mk/fetch-vendor.sh` carries are in;
  the other 18 build now, and `make p281-bootloader` is running. No
  hardware test.

- **2026-12-10** (session 7): Phase 5's kit hardened and Phase 6's
  groundwork done - nothing on a box, still. The card gains evtest
  (`p281_defconfig`): the log reads what the input devices are, and
  evtest, over dropbear or the serial console, what they send - which
  code each button press lands (the Nintendo-order question) and each
  axis's range and flat; `device_log` (sd/p281/device.sh) takes the B:
  capability bitmaps now too, so a pad without the face keys the
  launcher maps shows at once. `sh -n` on the edited script, and
  `check-plastron-flavors` (7 flavors) and `check-devicegen` (5
  handhelds) re-ran green on the branch with the new defconfig line -
  the flavor check's invariant, the flavor against
  `BR2_PLASTRON_DEVICE`, untouched; no check walks device.sh, which
  runs on the box. The Wi-Fi driver survey, measured not asked: every
  candidate cross-compiled against kernel.org 7.1.2 arm64 in a Debian
  sandbox (gcc 14.2 cross, a `modules_prepare`-prepared tree - the
  toolchain the bootloader recipe is proven with): the SSV6051
  (rayhanorigin's X96-Mini DKMS tree, Dual BSD/GPL, iComm's code, the
  meson SDIO slow-clock fix its Makefile documents; 117 warnings, no
  errors, 1,110,648 bytes), the RTL8189ES (jwrdegoede's maintained
  line, GPL-2.0, `KERNEL_VERSION` guards through 7.3; 112 warnings, no
  errors, 3,175,664 bytes) and the RTL8189FS (elsangithub's DKMS 1.0.4
  tree for Amlogic GXL boxes, GPL-2.0; 59 warnings, no errors,
  1,477,896 bytes) all compile and link clean - the 2015 v4.3.24 FS
  tree (ap17's) does not even find its own headers, its Makefile
  predating today's Kbuild. The SSV6051's firmware pair
  (ssv6051-wifi.cfg, ssv6051-sw.bin) is armbian/firmware's; the
  SSV6501P is not in that driver's ID table (one entry, 3030:3030).
  Every fact and source is the device page's "The driver options, as
  facts", and the phase map, Phase 5's fourth question, the checks'
  table and the open questions now say so. What is next is unchanged:
  the Docker host's `make p281-bootloader` and `make p281`, and a box.

- **2026-12-10** (session 6): Phase 4's one unclaimed box claimed, and
  the bootloader recipe proven, both in a second environment (a Debian
  Linux sandbox with the SDL2/EGL/GLES/GBM/DRM/ALSA dev headers and
  Debian's gcc-14 aarch64 cross toolchain - none of it touching the
  tree). `check-platform-hooks` ran green, the run session 5 could not
  make: 190 hooks marked (27 required, 55 optional with a default, 108
  shared), the four platform files (brick, p281, pixel2, r36s) define
  every required one, and the required stubs with
  `platform_default.c` link whole. Every other p281 check re-ran green
  in the same place: `check-devicegen`, `check-devices` (1509),
  `check-device-compile` (the p281 line warning-free),
  `check-plastron-flavors` (7 flavors - session 5's "6" was the count
  before p281's own), `check-bootslow`, `check-desk`, `check-tour`,
  `check-inmodel` (13216 checks on 6 profiles), `check-tour-chords`,
  `check-tour-shots`; and the P282 dts patch re-proven against the
  v7.1.2 Makefile it names. The bootloader recipe ran end-to-end, the
  two scripts unmodified with only their container paths mapped:
  U-Boot v2025.10 (the pinned SHA256 verified) built clean, zero
  warnings, and the FIP pack wrapped it with the pinned
  amlogic-boot-fip c592f26d (SHA256 verified, P212 fileset) into
  `u-boot-p281.bin` (983040 bytes, the signed BL2, the @AML magic at
  offset 16) and the USB burning pair (49152 and 933888 bytes).
  Nothing FIP-bearing touched the tree (LICENSING.md). No code
  changed: the checks ran against the branch as it stands, and this
  file is the session's only commit. What remains is the box itself -
  Phase 5.

- **2026-12-09** (session 5): Phases 2 and 3 done as described above, on
  the branch `zyperbox/p281-foundation`: the board files, the two
  device trees (mainline's P281 unmodified; the P282's own file, its
  deltas to land as units report them), the kernel fragment, the flavor
  and defconfig (no DEVICE yet - p281 is not a handheld until Phase 4),
  the card layout with U-Boot at the second sector, `zy_board=p282` in
  the boot script, the bootloader recipe (pinned U-Boot v2025.10 and
  amlogic-boot-fip c592f26d, P212 fileset, the acs.bin fallback
  documented), the Makefile targets, THIRD-PARTY's notice, this worklog,
  APPLY.md, and `docs/devices/p281.md`. Checks: `check-plastron-flavors`
  (6 flavors now) and `check-devicegen` pass; `check-platform-hooks`
  could not run on this machine (no SDL2 headers to link it - CI's job on
  the pull request); the dts patch is proven to apply to the v7.1.2
  Makefile it names. The bootloader was *not* built (no Docker here):
  `make p281-bootloader` on a Docker host makes it.
- **2026-12-09** (Phase 4): parts 1-19 as described above, the HUD fix
  the checks caught, the README rebrand, LICENSING.md with the release
  gate, and the four follow-ups - the card and bootloader targets made
  real with the FIP out of the tree, the SPDX lines on the new files,
  `docs/devices/p281.md` brought current, plastron's notices carrying
  the P281 section. Docker installed in the WSL; the first bootloader
  build running. All on the branch `zyperbox/p281-foundation`, all by
  josepilas, all in one day.
- **2026-12-09** (this rewrite): this file rewritten to match the branch
  head. It had said Phase 4 was "not started" and ended its session log
  at session 5, while the branch held parts 1-19, the HUD fix, the
  rebrand, LICENSING.md and the follow-ups. The phase map, the Phase 4
  section, the checks' table, the session log, the open questions and
  the next steps are now what the branch holds.
- **Sessions 1-4** (before this file): repository inspection only, no
  commits - the failure this file exists to prevent.

## Open questions

- **Answered for the supplied trees:** the SD controller is explicitly
  aliased to `mmc0`, so Linux names the SD disk `mmcblk0`. Session 11
  corrected the old `mmcblk1` guess; the MXQ's logs confirm `mmcblk0p2`.
  A tester using a different tree can override `zy_root`.
- Which Wi-Fi module and storage each tester's board really carries
  (`docs/devices/p281.md`, "What to ask a tester").
- Whether the P212's `acs.bin` starts every RAM bin, or a unit's own is
  needed.
- Whether the SCPI sensor answers the thermal zone, and what the zone
  really reads (the 58 C in `devices-check.c` is a scratch-sysfs
  stand-in).
- **Answered on this MXQ:** Lima and Meson HDMI initialize and SDL
  renders the launcher at 1280x720. Diatom's `no connected panel` still
  needs investigation before gameplay can be claimed; a P281 unit is
  also untested.
- Whether a Nintendo-order pad sends A and B the other way round
  (`evtest`, on the card since session 7, says each pad's own order
  and each axis's range and flat; the log says the names and the
  capability bitmaps).
- The NAND node in the P282 tree, read out of a unit's own stock tree
  (Phase 6).
- Which of the three FIP routes makes a distributable card (the stock
  loader's `boot.scr`, written permission, open signing tools with the
  user's own blobs) - a decision for Phase 8, not a guess now.
- **Answered:** the no-battery/no-panel profile shape for Phase 4 - a
  `bool battery` field in `device_profile` beside `dev_wifi`'s place,
  asked as `plat_has_battery`, with DEV_BRIGHT_NONE first in
  `dev_bright` for the level keys' absent answer. Not a `mains_power`
  field, not a wider `power` struct: the field says what the launcher
  asks (does this device have a battery), and every profile states
  its value.

## What is next, in order

1. Collect session-14's Home-button/SDIO diagnostic test, finish the
   RK707 menu mapping and actual Wi-Fi driver/firmware, and implement the
   requested Power off and Restart to Android menu actions. Build and test
   the integrated update, then publish the corrected preview. Launcher
   display and most pad controls already pass; the cache correction also
   passes hosted CI. Resolve Diatom's display/GLES2 issues before claiming
   gameplay and audio.
2. Boot the card on a P281 box; bring the serial log and the
   `device_log` back; fill the hardware tables in
   `docs/devices/p281.md`; resolve the remaining hardware questions.
3. The same on a P282 box; land the NAND node and the Wi-Fi facts.
4. Phase 6's driver decision, Phase 7's board pick, and only then
   Phase 8's release gates.

## The commits

Every commit on the branch `zyperbox/p281-foundation`, 2026-12-09 and
2026-12-10, all by josepilas, in the order they landed. The table ends
at `34480d9`, the session-5 rewrite of this file; the commits that
followed are session 6's, worklog-only, then session 7's - the input
kit and the driver survey first, this file's update second - and a
commit cannot list its own SHA.

| Short | Title |
| --- | --- |
| `6b504366` | ZyperBox: the P281 board, the P282 variant, and the Amlogic bootloader recipe (Phases 2 and 3) |
| `f8b17190` | ZyperBox: the P282 dts patch, the bootloader scripts, and the p281 targets in plastron's Makefile |
| `3b286460` | ZyperBox: the worklog, the apply guide, and the P281 device page |
| `edfbc546` | ZyperBox: the P281 becomes a device (Phase 4), part 1 of 8: the device joins the list |
| `8f374145` | ZyperBox: the P281 becomes a device (Phase 4), part 2 of 8: the profile, the platform layer, the build |
| `5b1b0c36` | ZyperBox: the P281 becomes a device (Phase 4), part 3 of 8: the platform layer and the card script |
| `d3c52fc2` | ZyperBox: the P281 becomes a device (Phase 4), part 4 of 8: the flavor, the boot script, the splash, Mesa's Lima option |
| `c6e2bff9` | ZyperBox: the P281 becomes a device (Phase 4), part 5: the defconfig takes its device and Lima |
| `96e7a499` | ZyperBox: the P281 becomes a device (Phase 4), part 6: the battery field and the level keys' absent answer |
| `3bac11cf` | ZyperBox: the P281 becomes a device (Phase 4), part 7: the battery field answered, every existing profile's value |
| `b4a306dc` | ZyperBox: the P281 becomes a device (Phase 4), part 8: the profiles' battery values, named in part 7 but not in its file |
| `30824b71` | ZyperBox: the P281 becomes a device (Phase 4), part 9: the Smart Pro's and the R36S's battery values |
| `a9ea8540` | ZyperBox: the P281 becomes a device (Phase 4), part 10: the battery field's uses in the launcher |
| `8412337c` | ZyperBox: the P281 becomes a device (Phase 4), part 11: the Controls pages' level rows |
| `599768d3` | ZyperBox: the P281 becomes a device (Phase 4), part 12: the card script, named in part 3 but not in its files |
| `4bf9b455` | ZyperBox: the P281 becomes a device (Phase 4), part 13: handhelds.h whole, as make device-files writes it |
| `693b8179` | ZyperBox: the P281 becomes a device (Phase 4), part 14: the tutorial skips the level keys' lessons on a device with none |
| `c24eeb78` | ZyperBox: the P281 becomes a device (Phase 4), part 15: check-bootslow has the box's boot set |
| `61a651c7` | ZyperBox: the P281 becomes a device (Phase 4), part 16: desk mode runs the box's 1280x720 screen |
| `67a701d5` | ZyperBox: the P281 becomes a device (Phase 4), part 17: check-devices holds the box's profile, build and canvas |
| `e71d7d12` | ZyperBox: the P281 becomes a device (Phase 4), part 18: check-device-compile syntax-checks the box's Diatom port |
| `d0eca95f` | ZyperBox: the P281 (Phase 4), part 19: the shot check follows the lesson block on a device with no handheld |
| `020de730` | ZyperBox: a README for the fork, not ZyperOS's |
| `084f38ab` | ZyperBox: LICENSING.md, the inventory and the P281 release gate |
| `8a2a5fd7` | diatom: the HUD sensor paths are defaults a port can set |
| `f4306e19` | plastron: the P281's card and bootloader targets, with the FIP out of the tree |
| `c65ddb68` | P281: the new files state their license with SPDX |
| `50b61549` | p281.md: the build keeps the FIP, the checks and the release gates are current |
| `341ae6d0` | plastron's notices: the P281 and Amlogic's FIP |
| `34480d9` | ZyperBox: the worklog, rewritten to match the branch |
