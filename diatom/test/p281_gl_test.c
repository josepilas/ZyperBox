/* SPDX-License-Identifier: GPL-3.0-only */
/* Real GLES2 software test of the production port's shader frontend and
 * upload/draw code. KMS and input stay uncalled; --gc-sections drops them. */
#include <assert.h>
#include "../port/p281.c"

static void no_gl_error(void) { assert(glGetError() == GL_NO_ERROR); }

static void draw_test_texture(GLuint texture, GLuint program, int w, int h)
{
	glBindTexture(GL_TEXTURE_2D, texture);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
	glUseProgram(program);
	glUniform1i(uloc(program, "u_tex"), 0);
	glUniform2f(uloc(program, "u_size"), (float)w, (float)h);
	glClearColor(0, 0, 0, 0);
	glClear(GL_COLOR_BUFFER_BIT);
	draw_quad(0, 0, 16, 16, (float)w, (float)h, false);
	no_gl_error();
}

static void expect_pixel(int x, int y, int r, int g, int b, int a)
{
	uint8_t pixel[4];
	glReadPixels(x, y, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, pixel);
	assert(abs((int)pixel[0] - r) <= 1 && abs((int)pixel[1] - g) <= 1 &&
	       abs((int)pixel[2] - b) <= 1 && abs((int)pixel[3] - a) <= 1);
}

int main(void)
{
	PFNEGLGETPLATFORMDISPLAYEXTPROC platform = (PFNEGLGETPLATFORMDISPLAYEXTPROC)eglGetProcAddress("eglGetPlatformDisplayEXT");
	EGLDisplay display = platform(EGL_PLATFORM_SURFACELESS_MESA, EGL_DEFAULT_DISPLAY, NULL);
	EGLConfig config;
	EGLint count;
	const EGLint configs[] = { EGL_SURFACE_TYPE, EGL_PBUFFER_BIT, EGL_RENDERABLE_TYPE, EGL_OPENGL_ES2_BIT,
		EGL_RED_SIZE, 8, EGL_GREEN_SIZE, 8, EGL_BLUE_SIZE, 8, EGL_ALPHA_SIZE, 8, EGL_NONE };
	const EGLint contexts[] = { EGL_CONTEXT_CLIENT_VERSION, 2, EGL_NONE };
	const EGLint surfaces[] = { EGL_WIDTH, 16, EGL_HEIGHT, 16, EGL_NONE };
	EGLContext context;
	EGLSurface surface;
	int programs = 0;

	assert(display != EGL_NO_DISPLAY && eglInitialize(display, NULL, NULL));
	assert(eglBindAPI(EGL_OPENGL_ES_API));
	assert(eglChooseConfig(display, configs, &config, 1, &count) && count == 1);
	context = eglCreateContext(display, config, EGL_NO_CONTEXT, contexts);
	surface = eglCreatePbufferSurface(display, config, surfaces);
	assert(context != EGL_NO_CONTEXT && surface != EGL_NO_SURFACE);
	assert(eglMakeCurrent(display, surface, surface, context));
	assert(strstr((const char *)glGetString(GL_VERSION), "OpenGL ES 2.0"));
	printf("%s\n", glGetString(GL_VERSION));
	for (int i = 0; i < DIATOM_FILTER_COUNT; i++) {
		GLuint program = link_program(*FILTER_SHADER[i]);
		assert(program); glDeleteProgram(program); programs++;
		if (SOFT_SHADER[i]) { program = link_program(*SOFT_SHADER[i]); assert(program); glDeleteProgram(program); programs++; }
	}
	g_prog_plain = link_program(PLAIN_SHADER);
	g_prog_solid = link_program(SOLID_SHADER);
	assert(g_prog_plain && g_prog_solid);
	no_gl_error();
	g_surface_w = g_surface_h = g_panel_w = g_panel_h = 16;
	glViewport(0, 0, 16, 16);
	glGenTextures(1, &g_frame_tex);
	glGenTextures(1, &g_overlay_tex);
	glGenTextures(1, &g_border_tex);
	/* Two useful RGB565 pixels per row, then padding. Padding is blue;
	 * it must never be displayed as the second row. */
	{
		uint16_t pixels[] = { 0xf800, 0x07e0, 0x001f, 0x001f, 0xffff, 0x0000, 0x001f, 0x001f };
		mailbox_frame frame = { .w = 2, .h = 2, .pitch = 8, .fmt = DIATOM_PIX_RGB565, .pixels = (uint8_t *)pixels };
		upload_frame(&frame);
		draw_test_texture(g_frame_tex, g_prog_plain, 2, 2);
		expect_pixel(4, 12, 255, 0, 0, 255); expect_pixel(12, 12, 0, 255, 0, 255);
		expect_pixel(4, 4, 255, 255, 255, 255); expect_pixel(12, 4, 0, 0, 0, 255);
		/* Same dimensions takes the production TexSubImage path. */
		pixels[0] = 0x001f; upload_frame(&frame);
		draw_test_texture(g_frame_tex, g_prog_plain, 2, 2); expect_pixel(4, 12, 0, 0, 255, 255);
	}
	{
		uint32_t pixels[] = { 0x001122cc, 0x00abcdef, 0x00ff00ff, 0x00335577, 0x007799bb, 0x00ff00ff };
		mailbox_frame frame = { .w = 2, .h = 2, .pitch = 12, .fmt = DIATOM_PIX_XRGB8888, .pixels = (uint8_t *)pixels };
		upload_frame(&frame); draw_test_texture(g_frame_tex, g_prog_plain, 2, 2);
		expect_pixel(4, 12, 0x11, 0x22, 0xcc, 255); expect_pixel(4, 4, 0x33, 0x55, 0x77, 255);
		pixels[0] = 0x00992244; upload_frame(&frame);
		draw_test_texture(g_frame_tex, g_prog_plain, 2, 2); expect_pixel(4, 12, 0x99, 0x22, 0x44, 255);
	}
	{
		uint8_t bgra[] = { 0x33, 0x55, 0xaa, 0x80 };
		glBindTexture(GL_TEXTURE_2D, g_overlay_tex);
		glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, 1, 1, 0, GL_RGBA, GL_UNSIGNED_BYTE, bgra);
		draw_test_texture(g_overlay_tex, g_prog_plain, 1, 1);
		expect_pixel(8, 8, 0xaa, 0x55, 0x33, 0x80);
	}
	/* A GPU core's RGBA texture is not BGRA. Its alpha is forced opaque
	 * only when presented as a game, not for an overlay. */
	{
		GLuint texture; uint8_t rgba[] = { 0x12, 0x34, 0x56, 0 };
		glGenTextures(1, &texture); glBindTexture(GL_TEXTURE_2D, texture);
		glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, 1, 1, 0, GL_RGBA, GL_UNSIGNED_BYTE, rgba);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_SWIZZLE_A, GL_ONE);
		/* draw_test_texture rebinds, so the actual frame path is explicit. */
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
		glUseProgram(g_prog_plain); glUniform2f(uloc(g_prog_plain, "u_size"), 1, 1);
		draw_quad(0, 0, 16, 16, 1, 1, false); expect_pixel(8, 8, 0x12, 0x34, 0x56, 255);
		glDeleteTextures(1, &texture);
	}
	no_gl_error();
	printf("PASS %d filter/strength programs, pitched RGB565/XRGB uploads, subimages, BGRA overlay alpha and GPU RGBA opacity\n", programs);
	eglMakeCurrent(display, EGL_NO_SURFACE, EGL_NO_SURFACE, EGL_NO_CONTEXT);
	eglDestroySurface(display, surface); eglDestroyContext(display, context); eglTerminate(display);
	return 0;
}
