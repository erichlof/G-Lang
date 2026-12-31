#ifndef GLANG_GUI_H
#define GLANG_GUI_H

#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include <stdio.h>

#include "glang_runtime.h"
#include "glang_sdl.h"
#include "third_party/microui.h"
#ifdef RELATIVE
#  undef RELATIVE
#endif
#ifdef ABSOLUTE
#  undef ABSOLUTE
#endif
#include "third_party/microui.c"
#undef RELATIVE
#undef ABSOLUTE
#include "third_party/gui_font_atlas.h"

/* =========================================================================
 * G-Lang microui + baked 32 px 512x512 padded ProggyForever-Regular.ttf atlas Backend (Zero Heap, Single Draw Batch)
 * ========================================================================= */


#define GLANG_GUI_MAX_VERTS 16384

typedef struct {
	float x, y;
	float u, v;
	float r, g, b, a;
} gl_gui_vert;

typedef struct {
	bool        initialized;
	mu_Context  ctx;
	GLuint      shader_prog;
	GLint       u_proj_loc;
	GLint       u_atlas_loc;
	GLuint      vao;
	GLuint      vbo;
	GLuint      atlas_tex;
	int32_t     win_w;
	int32_t     win_h;
	float 		font_scale;
	bool        prev_mouse_down[3];
	bool        prev_keys[GL_MAX_KEYS];
	int         vert_count;
	gl_gui_vert verts[GLANG_GUI_MAX_VERTS];
} gl_gui_state;

static gl_gui_state g_gui = {0};

static int gl_gui_text_width(mu_Font font, const char* text, int len) {
	(void)font;
	if (!text) return 0;
	if (len < 0) len = (int)strlen(text);
	float w = 0.0f;
	for (int i = 0; i < len; i++) {
		unsigned char c = (unsigned char)text[i];
		if (c >= 32 && c <= 126) {
			w += GUI_GLYPHS[c - 32].adv * g_gui.font_scale;
		}
	}
	return (int)(w + 0.5f);
}

static int gl_gui_text_height(mu_Font font) {
	(void)font;
	return (int)((float)GUI_FONT_H * g_gui.font_scale + 0.5f);
}

static inline void gl_gui_init(void);

static inline int32_t gl_gui_scaled_height(int32_t height) {
	if (height <= 0) {
		return height;
	}
	int32_t scaled = (int32_t)((float)height * (g_gui.font_scale / 0.5625f) + 0.5f);
	int32_t min_h = gl_gui_text_height(NULL) + g_gui.ctx.style->padding * 2;
	return scaled > min_h ? scaled : min_h;
}

static inline void gui_set_font_scale(float scale) {
	gl_gui_init();
	if (scale < 0.25f) scale = 0.25f;
	if (scale > 2.5f) scale = 2.5f;
	g_gui.font_scale = scale;

	float ratio = scale / 0.5625f;
	int line_h = gl_gui_text_height(NULL);
	int pad = (int)(5.0f * ratio + 0.5f);
	int spc = (int)(4.0f * ratio + 0.5f);
	if (pad < 2) pad = 2;
	if (spc < 2) spc = 2;

	g_gui.ctx.style->padding = pad;
	g_gui.ctx.style->spacing = spc;
	g_gui.ctx.style->size.y = line_h + pad * 2;
	g_gui.ctx.style->title_height = line_h + pad * 2 + 2;
}

static inline void gl_gui_init(void) {
	if (g_gui.initialized) return;
	g_gui.initialized = true;

	g_gui.font_scale = 0.5625f;

	mu_init(&g_gui.ctx);
	g_gui.ctx.text_width = gl_gui_text_width;
	g_gui.ctx.text_height = gl_gui_text_height;

	/* Build RGBA texture from baked 512x512 padded ProggyForever-Regular.ttf alpha atlas */
	static uint32_t rgba[GUI_ATLAS_W * GUI_ATLAS_H];
	for (int i = 0; i < GUI_ATLAS_W * GUI_ATLAS_H; i++) {
		uint32_t a = (uint32_t)GUI_ATLAS_ALPHA[i];
		rgba[i] = 0x00FFFFFFu | (a << 24);
	}

	glGenTextures(1, &g_gui.atlas_tex);
	glBindTexture(GL_TEXTURE_2D, g_gui.atlas_tex);
	glTexImage2D(
		GL_TEXTURE_2D, 0, GL_RGBA8,
		GUI_ATLAS_W, GUI_ATLAS_H, 0,
		GL_RGBA, GL_UNSIGNED_BYTE, rgba
	);
	/* Linear filtering keeps scaled 32 px ProggyForever-Regular glyphs smooth */
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
	glBindTexture(GL_TEXTURE_2D, 0);

	static const char* vs_src =
		"#version 330 core\n"
		"layout(location = 0) in vec2 aPos;\n"
		"layout(location = 1) in vec2 aUV;\n"
		"layout(location = 2) in vec4 aCol;\n"
		"uniform vec2 uScreen;\n"
		"out vec2 vUV;\n"
		"out vec4 vCol;\n"
		"void main() {\n"
		"    vec2 ndc = (aPos / uScreen) * 2.0 - 1.0;\n"
		"    gl_Position = vec4(ndc.x, -ndc.y, 0.0, 1.0);\n"
		"    vUV = aUV;\n"
		"    vCol = aCol;\n"
		"}\n";

	static const char* fs_src =
		"#version 330 core\n"
		"in vec2 vUV;\n"
		"in vec4 vCol;\n"
		"uniform sampler2D uAtlas;\n"
		"out vec4 FragColor;\n"
		"void main() {\n"
		"    float mask = texture(uAtlas, vUV).a;\n"
		"    FragColor = vec4(vCol.rgb, vCol.a * mask);\n"
		"}\n";

	GLuint vs = gl_compile_stage(GL_VERTEX_SHADER, vs_src);
	GLuint fs = gl_compile_stage(GL_FRAGMENT_SHADER, fs_src);
	g_gui.shader_prog = glCreateProgram();
	glAttachShader(g_gui.shader_prog, vs);
	glAttachShader(g_gui.shader_prog, fs);
	glLinkProgram(g_gui.shader_prog);
	glDeleteShader(vs);
	glDeleteShader(fs);

	g_gui.u_proj_loc = glGetUniformLocation(g_gui.shader_prog, "uScreen");
	g_gui.u_atlas_loc = glGetUniformLocation(g_gui.shader_prog, "uAtlas");

	glGenVertexArrays(1, &g_gui.vao);
	glGenBuffers(1, &g_gui.vbo);
	glBindVertexArray(g_gui.vao);
	glBindBuffer(GL_ARRAY_BUFFER, g_gui.vbo);
	glBufferData(GL_ARRAY_BUFFER, sizeof(g_gui.verts), NULL, GL_DYNAMIC_DRAW);

	GLsizei stride = (GLsizei)sizeof(gl_gui_vert);
	glEnableVertexAttribArray(0);
	glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, stride, (const void*)0);
	glEnableVertexAttribArray(1);
	glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, stride, (const void*)(2 * sizeof(float)));
	glEnableVertexAttribArray(2);
	glVertexAttribPointer(2, 4, GL_FLOAT, GL_FALSE, stride, (const void*)(4 * sizeof(float)));
	glBindVertexArray(0);

	gui_set_font_scale(0.5625f);
}

static inline void gl_gui_flush(void) {
	if (g_gui.vert_count <= 0) return;
	glBindBuffer(GL_ARRAY_BUFFER, g_gui.vbo);
	glBufferSubData(
		GL_ARRAY_BUFFER, 0,
		(GLsizeiptr)((size_t)g_gui.vert_count * sizeof(gl_gui_vert)),
		g_gui.verts
	);
	glDrawArrays(GL_TRIANGLES, 0, g_gui.vert_count);
	g_gui.vert_count = 0;
}

static inline void gl_gui_push_quad(
	float x, float y, float w, float h,
	float u0, float v0, float u1, float v1,
	mu_Color col
) {
	if (g_gui.vert_count + 6 > GLANG_GUI_MAX_VERTS) {
		gl_gui_flush();
	}
	float r = (float)col.r / 255.0f;
	float g = (float)col.g / 255.0f;
	float b = (float)col.b / 255.0f;
	float a = (float)col.a / 255.0f;

	gl_gui_vert v00 = { x,     y,     u0, v0, r, g, b, a };
	gl_gui_vert v10 = { x + w, y,     u1, v0, r, g, b, a };
	gl_gui_vert v11 = { x + w, y + h, u1, v1, r, g, b, a };
	gl_gui_vert v01 = { x,     y + h, u0, v1, r, g, b, a };

	g_gui.verts[g_gui.vert_count++] = v00;
	g_gui.verts[g_gui.vert_count++] = v10;
	g_gui.verts[g_gui.vert_count++] = v11;
	g_gui.verts[g_gui.vert_count++] = v00;
	g_gui.verts[g_gui.vert_count++] = v11;
	g_gui.verts[g_gui.vert_count++] = v01;
}

static inline void gl_gui_sync_key(gl_sdl_app* app, int scancode, int mu_key) {
	bool down = (scancode >= 0 && scancode < GL_MAX_KEYS) ? app->keys_down[scancode] : false;
	if (down && !g_gui.prev_keys[scancode]) {
		mu_input_keydown(&g_gui.ctx, mu_key);
	} else if (!down && g_gui.prev_keys[scancode]) {
		mu_input_keyup(&g_gui.ctx, mu_key);
	}
	g_gui.prev_keys[scancode] = down;
}
/* =========================================================================
 * Public Pointer-Free G-Lang GUI API
 * ========================================================================= */

static inline void gui_begin(uint64_t win_handle) {
	gl_gui_init();
	gl_sdl_app* app = (gl_sdl_app*)(uintptr_t)win_handle;
	if (app) {
		g_gui.win_w = app->width > 0 ? app->width : 1;
		g_gui.win_h = app->height > 0 ? app->height : 1;

		int mx = (int)app->mouse_pos.x;
		int my = (int)app->mouse_pos.y;
		mu_input_mousemove(&g_gui.ctx, mx, my);

		const int sdl_btns[3] = { SDL_BUTTON_LEFT, SDL_BUTTON_RIGHT, SDL_BUTTON_MIDDLE };
		const int mu_btns[3]  = { MU_MOUSE_LEFT,   MU_MOUSE_RIGHT,   MU_MOUSE_MIDDLE };
		for (int i = 0; i < 3; i++) {
			bool down = app->mouse_down[sdl_btns[i]];
			if (down && !g_gui.prev_mouse_down[i]) {
				mu_input_mousedown(&g_gui.ctx, mx, my, mu_btns[i]);
			} else if (!down && g_gui.prev_mouse_down[i]) {
				mu_input_mouseup(&g_gui.ctx, mx, my, mu_btns[i]);
			}
			g_gui.prev_mouse_down[i] = down;
		}

		if (app->mouse_wheel.x != 0.0f || app->mouse_wheel.y != 0.0f) {
			mu_input_scroll(
				&g_gui.ctx,
				(int)(app->mouse_wheel.x * -30.0f),
				(int)(app->mouse_wheel.y * -30.0f)
			);
		}

		gl_gui_sync_key(app, SDL_SCANCODE_LSHIFT, MU_KEY_SHIFT);
		gl_gui_sync_key(app, SDL_SCANCODE_RSHIFT, MU_KEY_SHIFT);
		gl_gui_sync_key(app, SDL_SCANCODE_LCTRL,  MU_KEY_CTRL);
		gl_gui_sync_key(app, SDL_SCANCODE_RCTRL,  MU_KEY_CTRL);
		gl_gui_sync_key(app, SDL_SCANCODE_LALT,   MU_KEY_ALT);
		gl_gui_sync_key(app, SDL_SCANCODE_BACKSPACE, MU_KEY_BACKSPACE);
		gl_gui_sync_key(app, SDL_SCANCODE_RETURN, MU_KEY_RETURN);
	}
	mu_begin(&g_gui.ctx);
}

static inline void gui_end(void) {
	mu_end(&g_gui.ctx);

	glDisable(GL_DEPTH_TEST);
	glDisable(GL_CULL_FACE);
	glEnable(GL_BLEND);
	glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
	glEnable(GL_SCISSOR_TEST);
	glScissor(0, 0, g_gui.win_w, g_gui.win_h);
	glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);

	glUseProgram(g_gui.shader_prog);
	glUniform2f(g_gui.u_proj_loc, (float)g_gui.win_w, (float)g_gui.win_h);
	glUniform1i(g_gui.u_atlas_loc, 0);
	if (gl_active_texture_ptr) gl_active_texture_ptr(GL_TEXTURE0);
	glBindTexture(GL_TEXTURE_2D, g_gui.atlas_tex);
	glBindVertexArray(g_gui.vao);

	const float inv_w = 1.0f / (float)GUI_ATLAS_W;
	const float inv_h = 1.0f / (float)GUI_ATLAS_H;
	const float wu = ((float)GUI_WHITE_X + 0.5f) * inv_w;
	const float wv = ((float)GUI_WHITE_Y + 0.5f) * inv_h;

	mu_Command* cmd = NULL;
	while (mu_next_command(&g_gui.ctx, &cmd)) {
		if (cmd->type == MU_COMMAND_RECT) {
			mu_Rect r = cmd->rect.rect;
			gl_gui_push_quad(
				(float)r.x, (float)r.y, (float)r.w, (float)r.h,
				wu, wv, wu, wv, cmd->rect.color
			);
		} else if (cmd->type == MU_COMMAND_TEXT) {
			float pen_x = (float)cmd->text.pos.x;
			float pen_y = (float)cmd->text.pos.y;
			float s = g_gui.font_scale;
			for (const char* p = cmd->text.str; *p; p++) {
				unsigned char c = (unsigned char)*p;
				if (c >= 32 && c <= 126) {
					gui_glyph_rect g = GUI_GLYPHS[c - 32];
					gl_gui_push_quad(
						pen_x, pen_y,
						(float)g.w * s, (float)g.h * s,
						(float)g.x * inv_w, (float)g.y * inv_h,
						(float)(g.x + g.w) * inv_w, (float)(g.y + g.h) * inv_h,
						cmd->text.color
					);
					pen_x += g.adv * s;
				}
			}
		} else if (cmd->type == MU_COMMAND_ICON) {
			int idx = cmd->icon.id - 1;
			if (idx >= 0 && idx < 4) {
				gui_glyph_rect ic = GUI_ICONS[idx];
				mu_Rect r = cmd->icon.rect;
				int ix = r.x + (r.w - ic.w) / 2;
				int iy = r.y + (r.h - ic.h) / 2;
				gl_gui_push_quad(
					(float)ix, (float)iy, (float)ic.w, (float)ic.h,
					(float)ic.x * inv_w, (float)ic.y * inv_h,
					(float)(ic.x + ic.w) * inv_w, (float)(ic.y + ic.h) * inv_h,
					cmd->icon.color
				);
			}
		} else if (cmd->type == MU_COMMAND_CLIP) {
			gl_gui_flush();
			mu_Rect r = cmd->clip.rect;
			int sy = g_gui.win_h - (r.y + r.h);
			glScissor(r.x, sy, r.w > 0 ? r.w : 0, r.h > 0 ? r.h : 0);
		}
	}

	gl_gui_flush();
	glBindVertexArray(0);
	glDisable(GL_SCISSOR_TEST);
	glDisable(GL_BLEND);
	glEnable(GL_DEPTH_TEST);
}

static inline bool gui_window_begin(const char* title, int32_t x, int32_t y, int32_t w, int32_t h) {
	return mu_begin_window(&g_gui.ctx, title, mu_rect(x, y, w, h)) != 0;
}

static inline void gui_window_end(void) {
	mu_end_window(&g_gui.ctx);
}

static inline void gui_row_single(int32_t width, int32_t height) {
	int w[1] = { width > 0 ? (int)((float)width * (g_gui.font_scale / 0.5625f) + 0.5f) : width };
	mu_layout_row(&g_gui.ctx, 1, w, gl_gui_scaled_height(height));
}

static inline void gui_row_pair(int32_t w0, int32_t w1, int32_t height) {
	float ratio = g_gui.font_scale / 0.5625f;
	int w[2] = {
		w0 > 0 ? (int)((float)w0 * ratio + 0.5f) : w0,
		w1 > 0 ? (int)((float)w1 * ratio + 0.5f) : w1
	};
	mu_layout_row(&g_gui.ctx, 2, w, gl_gui_scaled_height(height));
}

static inline void gui_label(const char* text) {
	mu_label(&g_gui.ctx, text);
}

static inline void gui_label_int(const char* prefix, int32_t value) {
	char buf[256];
	snprintf(buf, sizeof(buf), "%s%d", prefix ? prefix : "", (int)value);
	mu_label(&g_gui.ctx, buf);
}

static inline void gui_label_float(const char* prefix, float value, int32_t decimals) {
	if (decimals < 0) decimals = 0;
	if (decimals > 6) decimals = 6;
	char buf[256];
	snprintf(buf, sizeof(buf), "%s%.*f", prefix ? prefix : "", (int)decimals, (double)value);
	mu_label(&g_gui.ctx, buf);
}

static inline void gui_label_vec3(const char* prefix, vec3 v, int32_t decimals) {
	if (decimals < 0) decimals = 0;
	if (decimals > 6) decimals = 6;
	char buf[256];
	snprintf(
		buf, sizeof(buf), "%s(%.*f, %.*f, %.*f)",
		prefix ? prefix : "",
		(int)decimals, (double)v.x,
		(int)decimals, (double)v.y,
		(int)decimals, (double)v.z
	);
	mu_label(&g_gui.ctx, buf);
}

static inline void gui_text(const char* text) {
	mu_text(&g_gui.ctx, text);
}

static inline bool gui_header(const char* title) {
	return mu_header(&g_gui.ctx, title) != 0;
}

static inline bool gui_button(const char* label) {
	return mu_button(&g_gui.ctx, label) != 0;
}

static inline bool gui_checkbox(const char* label, bool value) {
	int state = value ? 1 : 0;
	mu_checkbox(&g_gui.ctx, label, &state);
	return state != 0;
}

static inline float gui_slider(const char* label, float value, float lo, float hi) {
	mu_Real v = (mu_Real)value;
	mu_push_id(&g_gui.ctx, &label, (int)sizeof(label));

	int text_w = gl_gui_text_width(NULL, label, -1);
	int label_w = text_w + g_gui.ctx.style->padding * 2 + g_gui.ctx.style->spacing;
	int cols[2] = { label_w, -1 };
	mu_layout_row(&g_gui.ctx, 2, cols, 0);

	mu_label(&g_gui.ctx, label);
	mu_slider(&g_gui.ctx, &v, (mu_Real)lo, (mu_Real)hi);
	mu_pop_id(&g_gui.ctx);
	return (float)v;
}

/* Composite RGB color picker: 3 sliders + live filled color swatch */
static inline vec3 gui_color_rgb(const char* label, vec3 col) {
	mu_Real r = (mu_Real)col.x;
	mu_Real g = (mu_Real)col.y;
	mu_Real b = (mu_Real)col.z;

	mu_push_id(&g_gui.ctx, &label, (int)sizeof(label));
	int pad = g_gui.ctx.style->padding;
	int spc = g_gui.ctx.style->spacing;
	int swatch_w = (int)(42.0f * (g_gui.font_scale / 0.5625f) + 0.5f);
	if (swatch_w < 24) swatch_w = 24;

	int top_cols[2] = { -swatch_w, -1 };
	mu_layout_row(&g_gui.ctx, 2, top_cols, gl_gui_scaled_height(18));
	mu_label(&g_gui.ctx, label);
	mu_Rect swatch = mu_layout_next(&g_gui.ctx);
	mu_Color mc = mu_color(
		(int)(r * 255.0f),
		(int)(g * 255.0f),
		(int)(b * 255.0f),
		255
	);
	mu_draw_rect(&g_gui.ctx, swatch, mc);
	mu_draw_box(&g_gui.ctx, swatch, mu_color(200, 200, 200, 255));

	int ch_text_w = gl_gui_text_width(NULL, "R", -1);
	int g_w = gl_gui_text_width(NULL, "G", -1);
	int b_w = gl_gui_text_width(NULL, "B", -1);
	if (g_w > ch_text_w) ch_text_w = g_w;
	if (b_w > ch_text_w) ch_text_w = b_w;

	int ch_cols[2] = { ch_text_w + pad * 2 + spc, -1 };
	mu_layout_row(&g_gui.ctx, 2, ch_cols, 0);
	mu_label(&g_gui.ctx, "R");
	mu_slider_ex(&g_gui.ctx, &r, 0.0f, 1.0f, 0.01f, "%.2f", MU_OPT_ALIGNCENTER);
	mu_label(&g_gui.ctx, "G");
	mu_slider_ex(&g_gui.ctx, &g, 0.0f, 1.0f, 0.01f, "%.2f", MU_OPT_ALIGNCENTER);
	mu_label(&g_gui.ctx, "B");
	mu_slider_ex(&g_gui.ctx, &b, 0.0f, 1.0f, 0.01f, "%.2f", MU_OPT_ALIGNCENTER);
	mu_pop_id(&g_gui.ctx);

	return vec3_new((float)r, (float)g, (float)b);
}

static inline bool gui_wants_mouse(void) {
	return g_gui.initialized && (g_gui.ctx.hover_root != NULL || g_gui.ctx.focus != 0);
}

static inline void gui_window_set_open(const char* title, bool open) {
	gl_gui_init();
	int saved_idx = g_gui.ctx.id_stack.idx;
	g_gui.ctx.id_stack.idx = 0;
	mu_Container* cnt = mu_get_container(&g_gui.ctx, title);
	g_gui.ctx.id_stack.idx = saved_idx;
	if (cnt) {
		cnt->open = open ? 1 : 0;
	}
}

static inline bool gui_overlay_begin(const char* id, int32_t x, int32_t y, int32_t w, int32_t h) {
	float ratio = g_gui.font_scale / 0.5625f;
	int32_t sw = (int32_t)((float)w * ratio + 0.5f);
	int32_t sh = (int32_t)((float)h * ratio + 0.5f);
	int32_t min_h = g_gui.ctx.style->size.y + g_gui.ctx.style->padding * 2;
	if (sh < min_h) sh = min_h;

	mu_Container* cnt = mu_get_container(&g_gui.ctx, id);
	if (cnt) {
		cnt->rect.w = sw;
		cnt->rect.h = sh;
	}
	int opt = MU_OPT_NOTITLE | MU_OPT_NORESIZE | MU_OPT_NOSCROLL;
	return mu_begin_window_ex(&g_gui.ctx, id, mu_rect(x, y, sw, sh), opt) != 0;
}

#endif /* GLANG_GUI_H */
