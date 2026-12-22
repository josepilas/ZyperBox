/* SPDX-License-Identifier: GPL-3.0-only */
/* P281 port: the GKD Pixel 2's (port/pixel2.c), whose KMS/GBM/EGL
 * presentation, evdev gamepad reading, SDL audio and OSD bar it shares,
 * with the box's own facts (docs/devices/p281.md):
 *
 * - its keys, the kernel's gamepad convention over USB (ZyperOS's
 *   src/device/p281_input.h), MENU the pad's own middle key (BTN_MODE);
 * - its two sticks (RK_STICKS), read as the RetroPad's analog sticks with
 *   their clicks as L3 and R3, the left one as the d-pad with the
 *   launcher's dead middle (RK_STICK_DEAD, its table's);
 * - no headphone jack read (RK_JACK 0): there is no jack - HDMI carries
 *   the sound - so no window to switch, as the R36S's keeps one;
 * - no hardware volume (RK_MIXER 0): the AIU's HDMI codec is a
 *   pass-through with no ALSA control (sound/soc/codecs/hdmi-codec.c
 *   registers IEC958 and ELD alone), so no level to read or write and no
 *   bar in a game; the loudness is the TV's, at its own remote. The
 *   launcher's volume (its src/device/p281.c) is the same answer;
 * - no headroom trim (RK_HEADROOM 1.0): the 2 dB down is the RK817's
 *   analog stage's, which this sound path has not - the samples go out as
 *   they are, and the TV's DAC is the TV's;
 * - no clock holds (RK_POWER 0): mainline gives the GXL no cpu OPP table
 *   and its Mali-450 no devfreq (arch/arm64/boot/dts/amlogic/
 *   meson-gxl.dtsi and its includes), so a mains device runs at its
 *   clocks;
 * - no DDR ceiling (RK_DMC 0): no DMC driver to write;
 * - the GXL's one thermal zone and no battery for On-Screen Stats
 *   (HUD_ZONE_A cpu-thermal, HUD_ZONE_B and HUD_BATTERY_FILE the empty
 *   string, hud_host.h's "none"; mainline's meson-gx.dtsi
 *   names the zone, the box has no gauge).
 *
 * Its panel is the HDMI mode the kernel's line fixes at 1280x720
 * (board/p281/boot-prelude.cmd), landscape as it is seen, so pixel2.c's
 * turn, which follows the panel's mode, is none here. Physical boot logs
 * prove Lima is render-only card0 and Meson owns the HDMI display; the
 * presenter discovers that driver independently of registration order. */
#define RK_PORT          "p281"
#include "../../src/device/p281_input.h"
#define RK_KEYS          P281_KEYS
#define RK_STICKS        1
#define RK_STICK_DEAD    P281_STICK_DEAD
#define RK_JACK          0
#define RK_DMC           0
#define RK_MIXER         0
#define RK_POWER         0
#define RK_HEADROOM      1.0f
#define HUD_ZONE_A       "cpu-thermal"
#define HUD_ZONE_B       ""
#define HUD_BATTERY_FILE ""

/* Lima renders, while Meson owns HDMI. The presenter uses the Mali-450's
 * actual GLES2 API, with its own shader/upload frontend. */
#define RK_DRM_HEADER "p281_drm.h"
#define RK_DRM_OPEN() p281_drm_open()
#define RK_KMS_CONNECTOR(c) ((c)->connector_type == DRM_MODE_CONNECTOR_HDMIA)
#define RK_GLES_MAJOR 2
#define RK_GLES_HEADER "p281_gles2.h"
#define RK_INPUT_HEADER "p281_pad.h"

#include "pixel2.c"
