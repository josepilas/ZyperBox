# ZyperBox worklog

The one record of the ZyperBox project: what ZyperBox is, where it stands,
what comes next, and where every fact came from. Written because four
planning sessions passed with no commit: from here, a session that does
not know what came before reads this file and the phase map and continues
where the work is - it does not re-investigate.

The project: bring ZyperOS (this tree, a fork of
[tarikbc/ZyperOS](https://github.com/tarikbc/ZyperOS) at the commit
`main` froze) to the Amlogic S905W TV boxes on the **P281** reference
board and its **P282** revision. ZyperOS is a handhelds' OS (the GKD Pixel
2, the TrimUI Brick and Smart Pro, the R36S): a box is a new shape for it
- no battery, no panel, no buttons of its own, HDMI out, mains power - and
the port follows [docs/porting.md](docs/porting.md), whose rules bind:
every hardware fact says where it comes from, no guesses, no workarounds,
a port comes in parts that leave every handheld building.

## The phase map

| Phase | What | Status | Where |
| --- | --- | --- | --- |
| 1 | Repository inspection: ZyperOS's structure, build (plastron, flavors, Buildroot), platform model (the `plat_*` hooks, the profile), the porting path | done | the summary below |
| 2 | The fork and the P281 board foundation: flavor, defconfig, kernel, device trees (P281 and P282), card layout, boot script | done | `plastron/buildroot/board/p281/`, `configs/p281_defconfig`, this branch |
| 3 | The bootloader recipe: mainline U-Boot in Amlogic's FIP form (`make p281-bootloader`) and the serial-console validation procedure | recipe done, validation waits on a unit | `plastron/scripts/build-p281-bootloader.sh`, `pack-p281-bootloader.sh`, `docs/devices/p281.md` |
| 4 | The device: `config/handhelds` entry, profile, input, platform layer (`src/device/p281.c`), Lima in plastron's Mesa package, Diatom's port; `check-devicegen` and `check-platform-hooks` green with p281 listed | not started | the port's first PR after a test card |
| 5 | The first test cards on real boxes (a P281 and a P282), logs back, the hardware tables in `docs/devices/p281.md` filled in | waiting on the cards | `make -C plastron p281` |
| 6 | The Wi-Fi and storage story: per-module driver decision (SSV/Realtek out-of-tree vs AP6330 mainline), the NAND node in the P282 tree from a unit's stock tree | not started | `docs/devices/p281.md`, "What is left" |
| 7 | The P282 board pick automated: storage probed in U-Boot or on a first boot, not set by hand | not started | `boot-prelude.cmd`'s `zy_board` is the manual switch |
| 8 | The installer's row, the site, the release: `config/devices`, never before a tester passes a card | far | porting.md steps 8 to 10 |

A session's rule: finish the phase it is in, commit, update this file
(the phase map's status and the session log), push to
`josepilas/ZyperBox`. Everything the project makes lives in the fork
([APPLY.md](APPLY.md) says how the fork tracks upstream).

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
  box has none of them - the profile has no field that says "mains
  power, no battery", and the required hooks have no absent-answer.
  Phase 4 must add the field and the answers the porting.md way (add the
  field, give every existing profile its value, use it by what it is).
- The checks that gate a device: `make check-devicegen`
  (the lists agree), `check-platform-hooks` (the backend defines every
  required hook), `check-plastron-flavors`, `check-device-compile` on
  Linux. A handheld joins `config/handhelds` with its build *and* its
  profile *and* its backend's hooks - which is why Phase 4 is one move,
  not two.

## The hardware, as known at Phase 2's end

Full table with sources: `docs/devices/p281.md`, "The hardware" and
"The two boards". In short: S905W (GXL, four A53, Mali-450 = Mesa Lima,
OpenGL ES 2.0), P281 and P282 boards in the same boxes (X96 Mini, T95S1,
TX3 Mini...), the deltas being the small parts a vendor swaps between
runs - the Wi-Fi SDIO module (SSV6051P/SSV6501P or RTL8189E/FS, no
mainline driver; an AP6330 would work, none reported) and the storage
(eMMC on P281, raw NAND on some units and P282s, mainline
`CONFIG_MTD_NAND_MESON` drives it once the tree names it). A P281 tree
boots a P282 (the T95S1 finding: net and USB up, Wi-Fi unclaimed). The
P212's DDR layout in the FIP is the bootloader's one board-specific bet.

## Session log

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
- **Sessions 1-4** (before this file): repository inspection only, no
  commits - the failure this file exists to prevent.

## Open questions

- Which mmc device the card is on a box (the boot script guesses
  `mmcblk1`, overridable; the first log answers).
- Which Wi-Fi module and storage each tester's board really carries
  (`docs/devices/p281.md`, "What to ask a tester").
- Whether the P212's `acs.bin` starts every RAM bin, or a unit's own is
  needed.
- The no-battery/no-panel profile shape for Phase 4: a `mains_power`
  field beside `dev_wifi`'s, or a wider `power` struct - a design
  decision to take with the porting.md rules in hand, said in the Phase 4
  pull request.
