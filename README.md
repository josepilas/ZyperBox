# ZyperBox

ZyperBox is an independent fork of [ZyperOS](https://github.com/tarikbc/ZyperOS)
that brings ZyperOS to **Amlogic S905W TV boxes** on the **P281** reference
board and its **P282** revision - the boxes sold as X96 Mini, T95S1, TX3 Mini
and their kin.

It is not the upstream project, and it is not a finished port.

## Status

**Phase 4: the device is in the tree. Nothing has run on a real box yet.**

The source builds a complete P281 device - profile, platform layer, input,
Diatom port, board files, kernel and bootloader recipes - and the host checks
hold it together. A first **preview card image** is published for testing:
[`v0.1.0-p281-preview`](https://github.com/josepilas/ZyperBox/releases/tag/v0.1.0-p281-preview)
carries `p281-sdcard.img.xz`, written to a card at sector 0. It is a preview,
not a supported release; there is **no installer row**, and no hardware test has
been possible. The first test card on a P281 and a P282 is Phase 5;
[`WORKLOG.md`](WORKLOG.md) is the phase map and the record.

What that means in practice:

- Every hardware fact in the port comes from a named source (the stock
  firmware, mainline Linux, another firmware, or a community finding), and
  every fact not yet seen on a unit is marked untried.
- The launcher's P281 behaviour is checked on a computer, not on a TV.
- A green check means the code and its tests agree; it does not mean the box
  has been tried.

## The box as a device

A TV box is a new shape for ZyperOS - no battery, no panel, no buttons of its
own - so the port describes it in the device profile, not in shared code that
asks which device it is:

- **Screen:** HDMI, fixed at 1280x720@60. The launcher uses the Smart Pro's
  16:9 canvas (1368x768) and its 1280x720 boot frames. The lit area in
  millimetres is a stand-in until a TV is measured; no panel still is saved.
- **Controls:** a USB gamepad, the kernel's gamepad convention. MENU is
  BTN_MODE. The box has no volume or brightness keys, so the tutorial skips
  both lessons and the Controls tab has no level row.
- **Power:** mains only. No battery in the top bar, no charging screen and no
  low-battery rules.
- **Graphics:** the Mali-450 through Mesa's Lima, OpenGL ES 2.0. Untried.
- **Network:** the internal Ethernet PHY through mainline Linux. The boxes'
  own SDIO Wi-Fi modules (SSV6051P/SSV6501P, RTL8189E/FS) have no mainline
  driver, so Wi-Fi means a USB adapter; an AP6330 module would work if a board
  has one. Untried on a box.
- **Storage:** the SD card is the system; the card uses the Pixel 2's MBR
  layout. The box's own eMMC or NAND is not written by a test card.
- **Helpers:** Home and System Update only. No ports, Player 2, Link Cable or
  PICO-8 until a box has tried what they need.

[`docs/devices/p281.md`](docs/devices/p281.md) has the facts, their sources,
the two boards, the bootloader and the questions a tester answers.

## Build a test card

Docker is required: plastron builds in a container.

The [P281 preview workflow](https://github.com/josepilas/ZyperBox/actions/workflows/p281-preview.yml)
builds the pinned emulator cores and their data, runs the two targets below,
and checks the assembled card before publishing the unstable preview.

```sh
make -C plastron p281-bootloader   # once: U-Boot and Amlogic's FIP
make -C plastron p281              # the card: plastron/out/p281-sdcard.img
```

The first command builds mainline U-Boot v2025.10 and wraps it in Amlogic's
FIP format with LibreELEC's `amlogic-boot-fip` (pinned and hash-checked). **The
FIP repo is Amlogic confidential under an SLA and forbids redistribution
without written permission.** Build it for your own testing if Amlogic's terms
allow you to; do not publish the FIP, the bootloader or a card image that
contains it without authorization. The maintainer explicitly authorized
`v0.1.0-p281-preview` with the FIP embedded for initial testing;
[`LICENSING.md`](LICENSING.md) records that decision and the component notices.

Write `plastron/out/p281-sdcard.img` to a card at sector 0, then start the box
from it. With its stock eMMC loader in place, the box looks for another system
before the card; a box that boots its eMMC first needs the usual Amlogic
recovery procedure to force the card. The serial console is at 115200 8N1 on
the AO UART pads (P281 boards; the P282 boards seen carry none).

`p281-boot.txt` on the boot partition takes tester overrides, including
`zy_board=p282` to boot the P282 device tree.

## Run the launcher on a computer

The P281's 1280x720 screen runs in desk mode, with no handheld drawn around
it:

```sh
tools/desk run --device p281
```

The first run takes a few minutes: it builds the host launcher, Diatom and a
sample card. The window is the launcher; the GPU, the HDMI output and the
box's own timing still need a box. `tools/desk --help` lists the controls,
`--zoom`, `--lang` and `--roms`.

## Checks

The P281 is part of these host checks, run from the repository root on Linux
with SDL2's headers:

| Check | What it holds for the P281 |
| --- | --- |
| `make check-devicegen` | `config/handhelds`, the build and the device files agree |
| `make check-devices` | the profile, the build, the canvas and the card's shape |
| `make check-inmodel` | every input code and the tutorial's lessons |
| `make check-tour`, `check-tour-chords` | the tutorial with no level keys, eleven lessons |
| `make check-tour-shots` | the tutorial as drawn, p281 included |
| `make check-bootslow` | the 1280x720 one-theme boot set |
| `make check-desk` | the 1280x720 desk window and its control socket |
| `make check-platform-hooks` | every required platform hook defined |
| `make check-device-compile` | the Diatom port compiles on Linux |
| `make check-plastron-flavors` | the p281 flavor is registered |

[`docs/building.md`](docs/building.md) lists every check and says what each
needs. [`WORKLOG.md`](WORKLOG.md) records the results of the last session on
this branch.

## Documentation

- [`docs/devices/p281.md`](docs/devices/p281.md): the device, the boards, the
  bootloader, the test card, what is done and what is left.
- [`WORKLOG.md`](WORKLOG.md): the project record, the phase map and the
  session log.
- [`APPLY.md`](APPLY.md): what the fork adds, and how to merge upstream.
- [`docs/building.md`](docs/building.md): building, desk mode, the checks,
  releasing.
- [`docs/porting.md`](docs/porting.md): the rules a port follows.
- [`docs/guide.md`](docs/guide.md): upstream's player guide for the handhelds;
  it does not describe the box yet.

## Licensing

ZyperOS is free software under the **GNU General Public License, version 3**
(GPL-3.0-only), with the additional terms in [`NOTICE`](NOTICE). ZyperBox keeps
that license and those terms: the fork's changes are under the same
GPL-3.0-only, the original copyright notice and NOTICE stay, and the About
screen's attribution stays.

Diatom is under the **Mozilla Public License 2.0**; plastron is under the
**GPL, version 3 or later**; the kernel, U-Boot, Buildroot and the card's
packages keep their own licenses. New independent components prefer MPL-2.0
where that is legally possible; the P281 code is part of the GPL work and
stays GPL-3.0-only.

**The preview image carries the FIP.** `amlogic-boot-fip` is Amlogic
confidential under an SLA; the repository does not carry it, and `make
p281-bootloader` downloads it at build time. The `v0.1.0-p281-preview` card
embeds the FIP that build produces, by the maintainer's decision recorded in
[`LICENSING.md`](LICENSING.md). The fork also still carries ZyperOS's name,
lockup and Zyper art in the boot animation and About screen; the branding pass
and the complete corresponding source archive are the remaining gates before a
non-preview release. [`LICENSING.md`](LICENSING.md) is the inventory and the
release gate.

## Credits

ZyperBox stands on ZyperOS by **Tarik Caramanico** and everyone credited in
[`THIRD-PARTY-LICENSES.md`](THIRD-PARTY-LICENSES.md), on mainline Linux,
U-Boot, Buildroot and Mesa, and on the community work that made the S905W
boxes legible: LibreELEC's `amlogic-boot-fip`, chewitt's P281-family findings
and the stock firmware's own files. The P281 port was added by the ZyperBox
contributors.

## Links

- Upstream: <https://github.com/tarikbc/ZyperOS>
- This fork: <https://github.com/josepilas/ZyperBox>
- Branch: `zyperbox/p281-foundation`
