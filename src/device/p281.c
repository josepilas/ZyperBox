/* SPDX-License-Identifier: GPL-3.0-only */
/* The P281's platform layer (src/platform.h, docs/porting.md): an Amlogic
 * S905W TV box on the P281 reference board and its P282 revision
 * (docs/devices/p281.md, "The two boards"). Mainline Linux 7.1.2 alone
 * (board/p281/linux-p281.fragment): the meson DRM driver with its DW-HDMI
 * output, Mesa's Lima for the Mali-450, SDL2 on KMSDRM, evdev for the pads,
 * the AIU sound card for HDMI sound. No vendor tree, no PMIC (the S905W
 * reference design has none: mains power, no battery, no charger to read),
 * no panel of its own (HDMI: the TV's light and loudness are the TV's) and
 * no buttons (a USB gamepad on one of the host ports, the kernel's gamepad
 * codes, src/device/p281_input.h).
 *
 * The display path is the Pixel 2's shape (src/device/pixel2.c): SDL builds
 * without the display and the first present takes it from plastron's splash
 * (displayback); a game takes DRM master and gives it back (device_display_
 * release and take). What it lacks of the Pixel 2's is the panel itself: no
 * turn (HDMI scans landscape as it is seen), no backlight and no gamma table
 * (the TV's are the TV's), and the screen is the launcher's 16:9 canvas,
 * 1368x768, scaled onto the whole 1280x720 mode - the mode fixed on the
 * kernel's line (board/p281/boot-prelude.cmd, video=HDMI-A-1:1280x720@60e:
 * the dw-hdmi bridge names its connector HDMI-A-1), so the canvas and the
 * boot animation's frames (the Smart Pro's 1280x720 set) are the same on
 * every TV.
 *
 * The MXQ/P282 test boots the launcher through Meson HDMI and Lima; its
 * logs confirm the SD root and USB input enumeration (docs/devices/p281.md).
 * Removable controller operation and the remaining hardware features are
 * recorded separately there as each is tested on the box.
 */
#include "device.h"
#include "db.h"
#include "displayback.h"
#include "fileio.h"
#include "levels.h"
#include "platform.h"
#include "screenfx_draw.h"
#include "thermal.h"
#include "wdog.h"
#include <SDL_syswm.h>
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <poll.h>
#include <linux/input.h>
#include "evcode_linux.h"   /* the profile's codes, held to Linux's */
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <unistd.h>
#include "p281_evdev.h"
#include "p281_power.h"
#include "p281_tv_fit.h"

/* The card mount and payload layout are plastron's datapart and launch.sh
 * contract; device.sh keeps this box's settings in .userdata/p281. */
const char *P_ROOT = "/mnt/SDCARD/ZyperOS";
const char *P_CARD = "/mnt/SDCARD";
const char *P_ROMS = "/mnt/SDCARD/Roms";
const char *P_USERDATA = "/mnt/SDCARD/.userdata/p281";
const char *P_SHARED = "/mnt/SDCARD/.userdata/shared";
const char *P_WEB = "/mnt/SDCARD/ZyperOS/res/web";
const char *P_FONT = "/mnt/SDCARD/ZyperOS/menu.ttf";

/* ---- the display ------------------------------------------------------------ */

static SDL_Window   *win;
static SDL_Renderer *ren;
static SDL_Texture  *screen_tex;   /* ZyperOS's canvas, 1368x768 */
static int           drm_fd = -1;  /* SDL's DRM file, for the master handover */
static int           panel_w, panel_h;
static int           tv_menu_fit = P281_TV_FIT_MAX;
static bool          video_shown;  /* the first present took the display */
static bool          display_lost; /* a game gave it back late */
static Uint32        display_lost_at;

/* DRM master, by its ioctl from the kernel's drm.h rather than libdrm, the
 * Pixel 2's way (its file says why): a number does not need a library.
 * Dropped through src/displayback.c (displayback_give). */
#define P281_DRM_IOCTL_SET_MASTER  _IO('d', 0x1e)

/* The boot animation is plastron's splash, which holds the display while it
 * plays; ZyperOS starts alongside it and never waits (the Pixel 2's way,
 * its file says the whole of it) */
static void signal_splash(int sig)
{
	DIR *proc = opendir("/proc");
	struct dirent *e;

	while (proc && (e = readdir(proc))) {
		char path[64], comm[32] = { 0 };
		int fd;

		if (e->d_name[0] < '1' || e->d_name[0] > '9') continue;
		snprintf(path, sizeof path, "/proc/%s/comm", e->d_name);
		if ((fd = open(path, O_RDONLY | O_CLOEXEC)) < 0) continue;
		if (read(fd, comm, sizeof comm - 1) > 0 && !strcmp(comm, "splash\n"))
			kill(atoi(e->d_name), sig);
		close(fd);
	}
	if (proc) closedir(proc);
}

#define SPLASH_TAKE_MS 300
static displayback_splash p281_splash;
static void tell_splash(void) { signal_splash(SIGUSR1); }

/* The port menu (src/main.c, port_menu_main): over a port still starting,
 * the loading screen splash --still holds must outlive the menu. Only the
 * boot animation is a splash to stop and end. */
extern bool g_port_menu;


static void take_from_splash(void)
{
	int told = p281_splash.told, err = 0;
	int took = displayback_splash_take(&p281_splash, drm_fd, g_port_menu ? NULL : tell_splash,
	                                   SPLASH_TAKE_MS, &err);

	if (took < 0)
		fprintf(stderr, "video: the display still not ours after %d ms (%s)\n",
		        SPLASH_TAKE_MS, strerror(err));
	else if (told)
		fprintf(stderr, "video: the display ours for the first frame in %d ms (the splash "
		        "let go for a game before it)\n", took);
	else
		fprintf(stderr, "video: took the display from the splash in %d ms\n", took);
}

/* A game gave the display back, or died holding it: master asked for, and
 * whether it came (src/displayback.h). The panel needs no relight here -
 * the TV keeps its own light - and no gamma table (the Pixel 2's two steps
 * after this one are the panel's, which this display has not). */
static bool take_back(int wait_ms, int *err)
{
	int waited = displayback_master(drm_fd, wait_ms, err);

	if (waited < 0) return false;
	if (waited > 0)
		fprintf(stderr, "video: the display was free %d ms after the game; took it back\n",
		        waited);
	return true;
}

bool plat_video_init(void)
{
	SDL_DisplayMode mode;
	SDL_SysWMinfo info;
	SDL_RendererInfo ri;

	SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "1");
	SDL_SetHint(SDL_HINT_RENDER_DRIVER, "opengles2");
	SDL_SetHint(SDL_HINT_RENDER_BATCHING, "1");
	/* The boot animation holds the display until the first present; see
	 * take_from_splash (the Pixel 2's way) */
	SDL_SetHint(SDL_HINT_KMSDRM_REQUIRE_DRM_MASTER, "0");
	if (SDL_InitSubSystem(SDL_INIT_VIDEO) != 0) {
		fprintf(stderr, "video init: %s\n", SDL_GetError());
		return false;
	}
	if (SDL_GetDesktopDisplayMode(0, &mode) != 0) {
		fprintf(stderr, "display mode: %s\n", SDL_GetError());
		return false;
	}
	panel_w = mode.w;
	panel_h = mode.h;
	tv_menu_fit = p281_tv_fit_valid(db_get_int(db_dev(), "tv.menu_fit", P281_TV_FIT_MAX));
	win = SDL_CreateWindow("ZyperOS", 0, 0, panel_w, panel_h,
	                       SDL_WINDOW_OPENGL | SDL_WINDOW_FULLSCREEN | SDL_WINDOW_SHOWN);
	if (!win) {
		fprintf(stderr, "window: %s\n", SDL_GetError());
		return false;
	}
	SDL_ShowCursor(SDL_DISABLE);
	ren = SDL_CreateRenderer(win, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
	if (!ren) {
		fprintf(stderr, "renderer: %s\n", SDL_GetError());
		return false;
	}
	screen_tex = SDL_CreateTexture(ren, PLAT_TARGET_FORMAT, SDL_TEXTUREACCESS_TARGET,
	                               ZYPEROS_SCREEN_W, ZYPEROS_SCREEN_H);
	if (!screen_tex) {
		fprintf(stderr, "screen texture: %s\n", SDL_GetError());
		return false;
	}
	SDL_SetTextureBlendMode(screen_tex, SDL_BLENDMODE_NONE);
	SDL_SetRenderTarget(ren, screen_tex);
	SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_BLEND);

	SDL_VERSION(&info.version);
	if (SDL_GetWindowWMInfo(win, &info) && info.subsystem == SDL_SYSWM_KMSDRM)
		drm_fd = info.info.kmsdrm.drm_fd;
	else
		fprintf(stderr, "video: no DRM handle; games cannot take the display\n");
	/* Again after a game in its own process (the Pixel 2's file): no
	 * splash holds the display now, so it is this process's at once */
	if (video_shown && drm_fd >= 0 && ioctl(drm_fd, P281_DRM_IOCTL_SET_MASTER, 0) == 0)
		fprintf(stderr, "video: the display ours again after a game in its own process\n");

	if (SDL_GetRendererInfo(ren, &ri) == 0)
		fprintf(stderr, "renderer: %s, driver: %s, vsync %s, panel %dx%d\n",
		        ri.name, SDL_GetCurrentVideoDriver(),
		        (ri.flags & SDL_RENDERER_PRESENTVSYNC) ? "granted" : "DECLINED (requested)",
		        panel_w, panel_h);
	if (panel_w != 1280 || panel_h != 720)
		fprintf(stderr, "video: the display is %dx%d, not the fixed 1280x720 "
		        "(video=HDMI-A-1:1280x720@60e); the launcher draws on as it is\n",
		        panel_w, panel_h);
	return true;
}

void plat_video_quit(void)
{
	if (screen_tex) { SDL_DestroyTexture(screen_tex); screen_tex = NULL; }
	plat_osd_forget();
	sfx_forget();
	if (ren) { SDL_DestroyRenderer(ren); ren = NULL; }
	if (win) { SDL_DestroyWindow(win); win = NULL; }
	drm_fd = -1;
	display_lost = false;
	SDL_QuitSubSystem(SDL_INIT_VIDEO);
}

SDL_Renderer *plat_renderer(void) { return ren; }

int plat_tv_menu_fit(void) { return tv_menu_fit; }

bool plat_tv_menu_fit_step(int direction, bool cycle)
{
	int percent = p281_tv_fit_step(tv_menu_fit, direction, cycle);

	if (percent == tv_menu_fit) return false;
	if (!db_set_int(db_dev(), "tv.menu_fit", percent)) return false;
	tv_menu_fit = percent;
	return true;
}

/* The same centered destination for every part of a composed menu frame.
 * Black around it gives a TV with overscan room to crop without losing
 * controls, text or the video layered behind the menu. */
static SDL_Rect tv_menu_rect(void)
{
	p281_tv_rect r = p281_tv_fit_rect(panel_w, panel_h, tv_menu_fit);
	return (SDL_Rect){ r.x, r.y, r.w, r.h };
}

/* A video under this frame: plat_video_under. One frame's worth, cleared by
 * the present that shows it. */
static struct {
	bool         on;
	SDL_Texture *tex;
	SDL_Rect     src;
	SDL_Rect     dst;
	SDL_Color    bg;
} under;

void plat_video_under(SDL_Texture *tex, const SDL_Rect *src, const SDL_Rect *dst, SDL_Color bg)
{
	SDL_BlendMode mode;

	under.on = true;
	under.tex = tex;
	under.src = src ? *src : (SDL_Rect){ 0, 0, 0, 0 };
	under.dst = dst ? *dst : (SDL_Rect){ 0, 0, 0, 0 };
	under.bg = bg;
	SDL_SetRenderTarget(ren, screen_tex);
	SDL_GetRenderDrawBlendMode(ren, &mode);
	SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_NONE);
	SDL_SetRenderDrawColor(ren, 0, 0, 0, 0);
	SDL_RenderClear(ren);
	SDL_SetRenderDrawBlendMode(ren, mode);
}

/* The underlay follows the very same stretch and offset as the canvas. */
static void show_under(void)
{
	SDL_Rect dest = tv_menu_rect();
	float sx = (float)dest.w / ZYPEROS_SCREEN_W;
	float sy = (float)dest.h / ZYPEROS_SCREEN_H;
	SDL_FRect r = { dest.x + under.dst.x * sx, dest.y + under.dst.y * sy,
	                under.dst.w * sx, under.dst.h * sy };

	SDL_SetRenderDrawColor(ren, 0, 0, 0, 255);
	SDL_RenderClear(ren);
	SDL_SetRenderDrawColor(ren, under.bg.r, under.bg.g, under.bg.b, 255);
	SDL_RenderFillRect(ren, &dest);
	if (under.tex)
		SDL_RenderCopyExF(ren, under.tex, under.src.w > 0 ? &under.src : NULL, &r, 0.0,
		                  NULL, SDL_FLIP_NONE);
}

/* The canvas onto the whole mode, through the screens' shader when one is on
 * (src/screenfx.h): the Pixel 2's draw_picture with no turn */
static void draw_picture(bool fx)
{
	SDL_Rect dest = tv_menu_rect();

	fx = fx && sfx_on();
	if (fx && sfx_curved()) sfx_draw_curved(ren, screen_tex, &dest, 0);
	else SDL_RenderCopyEx(ren, screen_tex, NULL, &dest, 0.0, NULL, SDL_FLIP_NONE);
	if (fx) sfx_draw_mask(ren, dest.w, dest.h, &dest, 0);
}

/* The shader goes on at the panel, in show_screen: a frame read back before
 * it (a shot) is read from screen_tex, which has none */
void plat_screen_finish(void) { }
bool plat_screen_shader_in_frame(void) { return false; }
/* ZyperOS draws on screen_tex, which show_screen copies to the panel */
bool plat_screen_kept(void) { return true; }

static void show_screen(void)
{
	SDL_SetRenderTarget(ren, NULL);
	if (under.on) {
		static SDL_BlendMode premul;

		if (!premul)
			premul = SDL_ComposeCustomBlendMode(
				SDL_BLENDFACTOR_ONE, SDL_BLENDFACTOR_ONE_MINUS_SRC_ALPHA, SDL_BLENDOPERATION_ADD,
				SDL_BLENDFACTOR_ONE, SDL_BLENDFACTOR_ONE_MINUS_SRC_ALPHA, SDL_BLENDOPERATION_ADD);
		show_under();
		SDL_SetTextureBlendMode(screen_tex, premul);
		/* A video plays as it is, at the panel's pixels: no shader */
		draw_picture(false);
		/* ...and back to opaque, as it was made (below), for every frame
		 * without a video. It was left blending: after the first MP4 video
		 * every frame went over the black with its alpha, and whatever the
		 * screen held at alpha 0 - an RGB texture's pixels, which this SDL
		 * writes so, the Shader list's picture and the paused game's - came
		 * out black until the launcher started again (2026-11-19, on the
		 * 1.1.0 test build: the Shader preview box drew black after MP4's
		 * videos) */
		SDL_SetTextureBlendMode(screen_tex, SDL_BLENDMODE_NONE);
		under.on = false;
	} else {
		SDL_SetRenderDrawColor(ren, 0, 0, 0, 255);
		SDL_RenderClear(ren);
		draw_picture(true);
	}
	SDL_RenderPresent(ren);
	SDL_SetRenderTarget(ren, screen_tex);
}

/* The first present after taking the display from the splash shows TWICE
 * (the Pixel 2's file says why: a lost first frame stays lost until the
 * next redraw). Then the splash is ended. With the display not ours after a
 * game, master is asked for once a frame and the frame held back. */
void plat_present(void)
{
	Uint8 r, g, b, a;

	wdog_feed();
	SDL_GetRenderDrawColor(ren, &r, &g, &b, &a);
	plat_grab_frame(ren, under.on ? &(plat_under){ under.tex, under.src, under.dst, under.bg } : NULL);
	plat_overlay_present(ren);
	if (!video_shown) {
		take_from_splash();
		show_screen();
		show_screen();
		if (!g_port_menu) signal_splash(SIGTERM);
		video_shown = true;
	} else if (display_lost) {
		int err = 0;

		if (take_back(0, &err)) {
			display_lost = false;
			fprintf(stderr, "video: took the display back at a frame, %u ms after the game\n",
			        (unsigned)(SDL_GetTicks() - display_lost_at));
			show_screen();
		}
	} else {
		show_screen();
	}
	SDL_SetRenderDrawColor(ren, r, g, b, a);
}

void plat_draw_to_screen(void) { SDL_SetRenderTarget(ren, screen_tex); }

/* Every frame is drawn in screen_tex and then shown from it */
SDL_Texture *plat_shown(void) { return screen_tex; }

/* Diatom draws on the panel itself: the launcher waits as long as it likes */
unsigned device_game_wait(unsigned ms) { return ms; }

/* Diatom is about to present: it cannot while this process holds master,
 * nor while the boot splash does (the Pixel 2's file says the whole of it) */
void device_display_release(void)
{
	int err = 0;
	int took = displayback_give(&p281_splash, drm_fd, g_port_menu ? NULL : tell_splash,
	                            SPLASH_TAKE_MS, &err);

	if (took >= 0)
		fprintf(stderr, "video: took the display from the splash in %d ms, for a game "
		        "before the first frame\n", took);
	else if (took == -1)
		fprintf(stderr, "video: the splash kept the display past %d ms (%s); the game "
		        "shows once it lets go\n", SPLASH_TAKE_MS, strerror(err));
}

/* Diatom has given the display back, or died holding it (the Pixel 2's file
 * says why this is asked for at each frame too) */
#define TAKE_BACK_MS 1000

void device_display_take(void)
{
	Uint32 t0 = SDL_GetTicks();
	int err = 0;

	if (drm_fd < 0) return;
	display_lost = !take_back(TAKE_BACK_MS, &err);
	if (display_lost) {
		display_lost_at = t0;
		fprintf(stderr, "video: could not take the display back in %d ms (%s); "
		        "trying again at each frame\n", TAKE_BACK_MS, strerror(err));
	}
}

/* ---- input ----------------------------------------------------------------- */

/* Every gamepad on the USB host ports, found by what it reports - the
 * kernel's gamepad convention (src/device/p281_input.h), any count of them:
 * the first is the launcher's, as the Pixel 2's one joypad is. There is no
 * power key to look for (the box has none of its own: the wall switch is
 * the player's), and no volume keys (a pad has none). */
static p281_evdev pad = P281_EVDEV_INIT;
static int dbg_input;

static void input_forget(in_state *st)
{
	plat_menu_forget();
	if (st) {
		bool quit = st->quit_requested;
		memset(st, 0, sizeof *st);
		st->quit_requested = quit;
	}
}

static int input_scan(in_state *st)
{
	int found = p281_evdev_scan_input(&pad, true);
	char name[64] = "";

	if (found < 0) { fprintf(stderr, "input: cannot scan %s: %s\n", pad.directory, strerror(errno)); return -1; }
	if (!found) return 0;
	if (found == 2) input_forget(st);
	ioctl(pad.fd, EVIOCGNAME(sizeof name), name);
	fprintf(stderr, "input: %s on %s: %s\n", pad.navigation ? "a navigation keyboard/remote" : "a gamepad",
	        pad.node, name[0] ? name : "(unnamed)");
	p281_evdev_axes(&pad, plat_in_wants_axis, plat_in_axis);
	return 1;
}

bool plat_input_init(void)
{
	char marker[512];

	snprintf(marker, sizeof marker, "%s/.input_debug", P_ROOT);
	dbg_input = getenv("ZYPEROS_INPUT_DEBUG") != NULL || access(marker, F_OK) == 0;
	if (pad.notify < 0 && p281_evdev_start(&pad, "/dev") < 0) {
		fprintf(stderr, "input: cannot watch /dev/input: %s\n", strerror(errno));
		return false;
	}
	if (input_scan(NULL) < 0) return false;
	if (pad.fd < 0) fprintf(stderr, "input: watching for a gamepad or navigation keyboard/remote\n");
	return true;
}

static void drain(int fd)
{
	struct input_event ev;

	while (fd >= 0 && read(fd, &ev, sizeof ev) == (ssize_t)sizeof ev) { }
}

void plat_input_flush(void)
{
	SDL_Event e;

	SDL_PumpEvents();
	while (SDL_PollEvent(&e)) { }
	drain(pad.fd);
	p281_evdev_forget(&pad);
	plat_menu_forget();
}

/* The box's boot makes no input of its own (no keys to bounce, no daemon
 * coming up in bursts): emptying the queues is enough, the Pixel 2's way */
void plat_input_settle(in_state *st)
{
	plat_input_flush();
	memset(st, 0, sizeof *st);
}

/* The descriptors stay open: they are display-independent */
void plat_input_quit(void) { }

/* No hold: portkeys empties a stopped port's queues after the menu over it,
 * this kernel (7.1.2) having pidfds (tools/portkeys.c, port_input_flush) */
void plat_input_alone(void) { }

/* Wireless xpad creates an event node only once its controller is present.
 * Directory events discover a later pairing without polling for devices;
 * evdev ENODEV also catches removal while a descriptor is being drained. */
static void pad_gone(in_state *st);

static void pad_key(void *context, int code, int value)
{
	plat_in_key(context, code, value);
}

static void poll_fd(int fd, in_state *st)
{
	struct input_event ev;
	ssize_t length = 0;
	int error;

	while (fd >= 0 && (length = read(fd, &ev, sizeof ev)) == (ssize_t)sizeof ev) {
		if (ev.type == EV_ABS && !pad.navigation) {
			if (dbg_input) fprintf(stderr, "[in] abs=%d val=%d\n", ev.code, ev.value);
			if (!p281_evdev_absolute(&pad, ev.code, ev.value, st, pad_key))
				plat_in_abs(ev.code, ev.value);
		} else if (ev.type == EV_SYN && ev.code == SYN_REPORT) {
			plat_in_sync(st);
		} else if (ev.type == EV_KEY) {
			if (dbg_input) fprintf(stderr, "[in] code=%d val=%d\n", ev.code, ev.value);
			int code = p281_evdev_key_code(&pad, ev.code);
			if (code < 0) continue;
			plat_in_key(st, code, ev.value);
			if (dbg_input && dev_button_of_code(&plat_profile()->input, code) == IN_MENU)
				fprintf(stderr, "[in] MENU raw=%d down=%d pressed=%d\n", ev.value,
				        st->down[IN_MENU], st->pressed[IN_MENU]);
		}
	}
	error = length < 0 ? errno : 0;
	/* The sticks taken as a whole at each read, a report cut short too */
	plat_in_sync(st);
	if (fd >= 0 && (error == ENODEV || error == EBADF)) {
		pad_gone(st);
		if (input_scan(st) < 0) st->quit_requested = true;
	} else if (fd >= 0 && error != EAGAIN && error != EINTR) {
		if (error) fprintf(stderr, "input: read from %s failed: %s; closing the controller\n", pad.node, strerror(error));
		else fprintf(stderr, "input: short read from %s (%zd bytes); closing the controller\n", pad.node, length);
		/* Await a device change rather than repeatedly reading a broken fd. */
		pad_gone(st);
	}
}

void plat_input_poll(in_state *st)
{
	SDL_Event e;
	int changes;

	wdog_feed();
	memset(st->pressed, 0, sizeof st->pressed);
	st->presses = 0;
	st->power_tap = false;
	if (plat_terminating()) st->quit_requested = true;
	plat_in_begin(st);
	while (SDL_PollEvent(&e))
		if (e.type == SDL_QUIT) st->quit_requested = true;
	changes = p281_evdev_changes(&pad);
	if (changes < 0) {
		fprintf(stderr, "input: directory watch failed: %s\n", strerror(errno));
		st->quit_requested = true;
	} else {
		if (changes & P281_EVDEV_REMOVED) pad_gone(st);
		if ((changes & P281_EVDEV_SCAN) && input_scan(st) < 0) st->quit_requested = true;
	}
	poll_fd(pad.fd, st);
	plat_power_poll(st);
	plat_menu_after(st);
}

void plat_input_wait(unsigned ms)
{
	struct pollfd p[2];
	nfds_t n = 0;

	if (pad.fd >= 0) p[n++] = (struct pollfd){ .fd = pad.fd, .events = POLLIN };
	if (pad.notify >= 0) p[n++] = (struct pollfd){ .fd = pad.notify, .events = POLLIN };
	/* The work behind every screen (the downloads' lanes,
	 * plat_on_input_wait) has its step */
	wdog_feed();
	ms = plat_input_wait_hook(plat_power_wait(ms));
	if (!n) { SDL_Delay(ms); return; }
	/* A signal ends it early too, which is what a stop should do */
	poll(p, n, (int)ms);
}

/* A removed pad must not leave a held button, stick range or MENU chord
 * behind for its replacement. Preserve the application's quit request. */
static void pad_gone(in_state *st)
{
	if (pad.fd >= 0) fprintf(stderr, "input: the selected controller went away; looking for another\n");
	p281_evdev_close_pad(&pad);
	input_forget(st);
	p281_evdev_axes(&pad, plat_in_wants_axis, plat_in_axis);
}

/* No power key on the box (the wall switch is the player's): nothing to
 * drain, no press to answer */
bool device_power_pressed(void)
{
	return false;
}

/* ---- levels ----------------------------------------------------------------- */

/* HDMI's audio is a pass-through: the AIU card's HDMI codec has no ALSA
 * volume control (sound/soc/codecs/hdmi-codec.c registers IEC958 and ELD
 * alone), so the loudness is the TV's, at its own remote. The launcher's
 * level is kept as the player's own for the day a control is there (a USB
 * DAC with one, USB audio not built into this card yet), and told to
 * whatever asks; nothing is written. */
static int cur_vol = -1, cur_bright = -1;

/* The player's levels in the settings database, as the handhelds' files
 * keep theirs (levels.h's KEEP keys, read by the same names everywhere) */
static void levels_save(void)
{
	db_set_int(db_dev(), "volume", cur_vol);
	db_set_int(db_dev(), "brightness", cur_bright);
}

static int read_int(const char *path)
{
	char buf[16];

	return file_head(path, buf, sizeof buf) > 0 ? atoi(buf) : -1;
}

void plat_settings_init(void)
{
	/* The player's levels, kept as they are: the volume for the day a
	 * control is there, the brightness for nothing (no backlight on
	 * HDMI; the rungs stay because every level hook must answer) */
	cur_vol    = db_get_int(db_dev(), "volume", PLAT_VOL_MAX / 2);
	cur_bright = db_get_int(db_dev(), "brightness", PLAT_BRIGHT_MAX / 2);
	levels_save();
}

int  plat_volume_get(void)         { return cur_vol; }
int  plat_brightness_get(void)     { return cur_bright; }
void plat_volume_set_pct(int pct)  { cur_vol = (pct * PLAT_VOL_MAX + 50) / 100; levels_save(); }
void plat_brightness_set(int l)    { cur_bright = l; levels_save(); }

/* No keys to nudge with (the profile's DEV_BRIGHT_NONE) and no bar to show:
 * kept whole because the hooks are required, and a USB DAC's mixer is a
 * later part (docs/devices/p281.md, "What is left") */
void plat_volume_nudge(int delta)    { (void)delta; }
void plat_brightness_nudge(int delta) { (void)delta; }

/* The TV's light is the TV's: nothing behind the connector to switch, and
 * MP4's pocket lock and the shelf's dark screen want a black frame instead.
 * `why` is logged, as the handhelds' files log their backlight's writes, so
 * a first card's serial log says who asked */
void plat_backlight(bool on, const char *why)
{
	fprintf(stderr, "backlight: %s (%s): the display's light is the TV's\n",
	        on ? "on" : "off", why ? why : "?");
}

void plat_backlight_dim(bool dim)
{
	(void)dim;
}

/* ---- power, temperature, the network ---------------------------------------- */

bool plat_request_android(void)
{
	/* Stock GXL's ordinary boot command is storeboot (Android). The AV
	 * recovery path alone enters our SD chain; request a normal reboot,
	 * with no bootloader environment or internal storage modifications. */
	if (!p281_android_request(plat_flag(ZYPEROS_REBOOT_FLAG))) {
		perror("power: Android restart request");
		return false;
	}
	fprintf(stderr, "power: restart to the factory Android boot path requested\n");
	return true;
}

/* Mains power (the profile's `battery`): no gauge to read, ever. The
 * launcher asks nothing (battery_now), and this answers false for whatever
 * does */
bool plat_battery(int *pct, bool *charging)
{
	if (pct) *pct = -1;
	if (charging) *charging = false;
	return false;
}

/* The GXL's zone, as the profile names it (mainline's meson-gx.dtsi):
 * whether the P281's SCPI firmware answers it is the first card's to say.
 * A number in /tmp/zyperos_fake_temp stands in for the sensor, for testing
 * the warning from the serial console */
bool plat_chip_temp(int *mc)
{
	int v;

	if ((v = read_int("/tmp/zyperos_fake_temp")) >= 0) {
		*mc = v < 1000 ? v * 1000 : v;
		return true;
	}
	if ((v = thermal_max_c(plat_profile()->thermal_zones, NULL)) < 0) return false;
	*mc = v * 1000;
	return true;
}

/* A USB Wi-Fi adapter, as the Pixel 2's (its file): the box's own SDIO
 * chips have no mainline driver (docs/devices/p281.md, "Wi-Fi"), and a
 * board with an AP6330 is a first-card question */
bool plat_has_wifi(void) { return access("/sys/class/net/wlan0", F_OK) == 0; }

/* The box's USB ports are host ports (the DWC2 in host mode, the fragment):
 * no cable link to a computer, so no address of its own to give. The
 * required hook answers the id every ZyperOS device has (cableid.h), which
 * is the box's name on a network it joins */
const char *plat_cable_addr(void) { return plat_cable_id()->addr; }
