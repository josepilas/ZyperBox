/* SPDX-License-Identifier: GPL-3.0-only */
/* GLES 2 presentation for Mali-450/Lima. The existing filter mathematics
 * stays in gles_shaders.h; this frontend emits GLSL ES 100. Pixel uploads
 * explicitly pack rows and convert BGRA, replacing ES3's row-length and
 * texture-swizzle state. These wrappers affect this port's presentation
 * calls only, never the GL entry points handed to a libretro core. */

static _Thread_local GLint p281_row_length;
static _Thread_local GLint p281_unpack_alignment = 4;
static _Thread_local GLuint p281_texture;
static _Thread_local bool p281_opaque;

static void p281_gl_fatal(const char *message)
{
	fprintf(stderr, "p281: GLES2 presentation: %s\n", message);
	exit(EXIT_FAILURE);
}

typedef struct { char *data; size_t size, capacity; } p281_shader_text;

static void p281_shader_append(p281_shader_text *out, const char *text, size_t n)
{
	if (n > SIZE_MAX - out->size - 1) p281_gl_fatal("shader size overflow");
	if (out->size + n + 1 > out->capacity) {
		size_t capacity = out->size + n + 1;
		char *next = realloc(out->data, capacity);
		if (!next) p281_gl_fatal("cannot allocate shader source");
		out->data = next;
		out->capacity = capacity;
	}
	memcpy(out->data + out->size, text, n);
	out->size += n;
	out->data[out->size] = 0;
}

/* All the shared shaders use floating-point ES2 operations. Translate the
 * interface syntax and sampling spelling, retaining every filter/strength.
 * Opacity replaces the frame texture's alpha swizzle in the final pass. */
static char *p281_shader_source(GLenum type, const char *source)
{
	p281_shader_text out = { 0 };
	const char *prefix = type == GL_VERTEX_SHADER ? "#version 100\n" :
		"#version 100\nprecision mediump float;\nuniform lowp float u_p281_opaque;\n";

	p281_shader_append(&out, prefix, strlen(prefix));
	while (*source) {
		const char *start = source, *replacement = NULL;
		size_t length;

		if (!strncmp(source, "#version ", 9)) {
			while (*source && *source != '\n') source++;
			continue;
		}
		if (type == GL_FRAGMENT_SHADER && !strncmp(source, "out vec4 o_color;", 17)) {
			source += 17;
			continue;
		}
		if ((*source >= 'a' && *source <= 'z') || (*source >= 'A' && *source <= 'Z') || *source == '_') {
			do { source++; } while ((*source >= 'a' && *source <= 'z') ||
				(*source >= 'A' && *source <= 'Z') || (*source >= '0' && *source <= '9') || *source == '_');
			length = (size_t)(source - start);
			if (length == 2 && !memcmp(start, "in", 2)) replacement = type == GL_VERTEX_SHADER ? "attribute" : "varying";
			else if (length == 3 && !memcmp(start, "out", 3) && type == GL_VERTEX_SHADER) replacement = "varying";
			else if (length == 7 && !memcmp(start, "texture", 7)) replacement = "texture2D";
			else if (length == 7 && !memcmp(start, "o_color", 7)) replacement = "gl_FragColor";
			else if (length == 4 && !memcmp(start, "main", 4) && type == GL_FRAGMENT_SHADER) replacement = "p281_main";
			p281_shader_append(&out, replacement ? replacement : start, replacement ? strlen(replacement) : length);
		} else {
			source++;
			p281_shader_append(&out, start, 1);
		}
	}
	if (type == GL_FRAGMENT_SHADER) {
		const char *end = "\nvoid main() { p281_main(); gl_FragColor.a = mix(gl_FragColor.a, 1.0, u_p281_opaque); }\n";
		p281_shader_append(&out, end, strlen(end));
	}
	return out.data;
}

static void p281_gl_shader_source(GLuint shader, GLsizei count, const GLchar *const *strings, const GLint *lengths)
{
	p281_shader_text joined = { 0 };
	GLint type;
	char *converted;

	for (GLsizei i = 0; i < count; i++)
		p281_shader_append(&joined, strings[i], lengths && lengths[i] >= 0 ? (size_t)lengths[i] : strlen(strings[i]));
	glGetShaderiv(shader, GL_SHADER_TYPE, &type);
	converted = p281_shader_source((GLenum)type, joined.data ? joined.data : "");
	{ const GLchar *text = converted; glShaderSource(shader, 1, &text, NULL); }
	free(converted);
	free(joined.data);
}

static bool p281_bgra_texture(void)
{
	return p281_texture && (p281_texture == g_frame_tex || p281_texture == g_border_tex ||
		p281_texture == g_overlay_tex || p281_texture == g_osdbar_tex || p281_texture == g_hud_tex);
}

static const void *p281_upload_pixels(GLsizei width, GLsizei height, GLenum format, GLenum type,
	const void *pixels, void **allocated)
{
	size_t bytes, stride, row;
	bool bgra = p281_bgra_texture() && format == GL_RGBA && type == GL_UNSIGNED_BYTE;
	uint8_t *packed;

	*allocated = NULL;
	if (!pixels || width <= 0 || height <= 0) return pixels;
	if (type == GL_UNSIGNED_BYTE && format == GL_RGBA) bytes = 4;
	else if (type == GL_UNSIGNED_SHORT_5_6_5 && format == GL_RGB) bytes = 2;
	else { if (p281_row_length) p281_gl_fatal("unsupported pitched texture format"); return pixels; }
	if (p281_row_length && p281_row_length < width) p281_gl_fatal("texture row is shorter than its width");
	if ((size_t)width > SIZE_MAX / bytes || (size_t)height > SIZE_MAX / ((size_t)width * bytes))
		p281_gl_fatal("texture size overflow");
	row = (size_t)width * bytes;
	stride = (size_t)(p281_row_length ? p281_row_length : width) * bytes;
	stride = (stride + (size_t)p281_unpack_alignment - 1) & ~((size_t)p281_unpack_alignment - 1);
	if (!bgra && row == stride) return pixels;
	packed = malloc(row * (size_t)height);
	if (!packed) p281_gl_fatal("cannot allocate packed texture");
	for (GLsizei y = 0; y < height; y++) {
		const uint8_t *src = (const uint8_t *)pixels + (size_t)y * stride;
		uint8_t *dst = packed + (size_t)y * row;
		if (!bgra) memcpy(dst, src, row);
		else for (GLsizei x = 0; x < width; x++, src += 4, dst += 4) {
			dst[0] = src[2]; dst[1] = src[1]; dst[2] = src[0];
			dst[3] = p281_texture == g_frame_tex || p281_texture == g_border_tex ? 255 : src[3];
		}
	}
	*allocated = packed;
	return packed;
}

static void p281_gl_tex_image(GLenum target, GLint level, GLint internal, GLsizei width, GLsizei height,
	GLint border, GLenum format, GLenum type, const void *pixels)
{
	void *allocated;
	const void *data = p281_upload_pixels(width, height, format, type, pixels, &allocated);
	if (internal == GL_RGBA8) internal = GL_RGBA;
	if (internal == GL_RGB565) internal = GL_RGB;
	/* ES2 permits non-power-of-two textures with clamp wrapping and no
	 * mipmaps. HUD and OSD sizes need not be powers of two. */
	if (p281_bgra_texture()) {
		glTexParameteri(target, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
		glTexParameteri(target, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
	}
	glPixelStorei(GL_UNPACK_ALIGNMENT, allocated ? 1 : p281_unpack_alignment);
	glTexImage2D(target, level, internal, width, height, border, format, type, data);
	glPixelStorei(GL_UNPACK_ALIGNMENT, p281_unpack_alignment);
	free(allocated);
}

static void p281_gl_tex_sub_image(GLenum target, GLint level, GLint x, GLint y,
	GLsizei width, GLsizei height, GLenum format, GLenum type, const void *pixels)
{
	void *allocated;
	const void *data = p281_upload_pixels(width, height, format, type, pixels, &allocated);
	glPixelStorei(GL_UNPACK_ALIGNMENT, allocated ? 1 : p281_unpack_alignment);
	glTexSubImage2D(target, level, x, y, width, height, format, type, data);
	glPixelStorei(GL_UNPACK_ALIGNMENT, p281_unpack_alignment);
	free(allocated);
}

static void p281_gl_pixel_store(GLenum name, GLint value)
{
	if (name == GL_UNPACK_ROW_LENGTH) {
		if (value < 0) p281_gl_fatal("negative texture row length");
		p281_row_length = value;
		return;
	}
	if (name == GL_UNPACK_ALIGNMENT && (value == 1 || value == 2 || value == 4 || value == 8))
		p281_unpack_alignment = value;
	glPixelStorei(name, value);
}

static void p281_gl_bind_texture(GLenum target, GLuint texture)
{
	glBindTexture(target, texture);
	p281_texture = texture;
	p281_opaque = texture && (texture == g_frame_tex || texture == g_border_tex);
}

static void p281_gl_tex_parameter(GLenum target, GLenum name, GLint value)
{
	/* The upload above already implements these exact channel mappings. */
	if (p281_bgra_texture() && ((name == GL_TEXTURE_SWIZZLE_R && (value == GL_RED || value == GL_BLUE)) ||
		(name == GL_TEXTURE_SWIZZLE_B && (value == GL_RED || value == GL_BLUE)))) return;
	if (name == GL_TEXTURE_SWIZZLE_A && value == GL_ONE) { p281_opaque = true; return; }
	glTexParameteri(target, name, value);
}

static void p281_gl_use_program(GLuint program)
{
	glUseProgram(program);
	if (program) glUniform1f(glGetUniformLocation(program, "u_p281_opaque"),
		program == g_prog_solid ? 0.0f : p281_opaque ? 1.0f : 0.0f);
}

static bool p281_gl_extension(const char *wanted)
{
	const char *extensions = (const char *)glGetString(GL_EXTENSIONS), *at;
	size_t n = strlen(wanted);
	if (!extensions) return false;
	for (at = extensions; (at = strstr(at, wanted)); at += n)
		if ((at == extensions || at[-1] == ' ') && (!at[n] || at[n] == ' ')) return true;
	return false;
}

static void p281_gl_renderbuffer_storage(GLenum target, GLenum format, GLsizei width, GLsizei height)
{
	/* These ES2 extensions retain the requested precision; never substitute
	 * a lower-precision screenshot or depth/stencil buffer. */
	if (format == GL_RGBA8 && !p281_gl_extension("GL_OES_rgb8_rgba8"))
		p281_gl_fatal("RGBA8 capture requires GL_OES_rgb8_rgba8");
	if (format == GL_DEPTH24_STENCIL8 && !p281_gl_extension("GL_OES_packed_depth_stencil"))
		p281_gl_fatal("packed depth/stencil is unavailable");
	glRenderbufferStorage(target, format, width, height);
}

#define glShaderSource p281_gl_shader_source
#define glTexImage2D p281_gl_tex_image
#define glTexSubImage2D p281_gl_tex_sub_image
#define glPixelStorei p281_gl_pixel_store
#define glBindTexture p281_gl_bind_texture
#define glTexParameteri p281_gl_tex_parameter
#define glUseProgram p281_gl_use_program
#define glRenderbufferStorage p281_gl_renderbuffer_storage
