#ifndef GLANG_SDL_H
#define GLANG_SDL_H

#include <SDL3/SDL.h>
#include <SDL3/SDL_opengl.h>
#include <stdint.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#ifdef _WIN32
#  include <direct.h>
#  define gl_chdir _chdir
#else
#  include <unistd.h>
#  define gl_chdir chdir
#endif

#include "glang_runtime.h"

/* =========================================================================
 * 1. MODERN OPENGL 3.3 FUNCTION POINTERS (Loaded portably via SDL_GL_GetProcAddress)
 * ========================================================================= */

typedef GLuint (APIENTRY *PFNGLCREATESHADERPROC)(GLenum);
typedef void   (APIENTRY *PFNGLSHADERSOURCEPROC)(GLuint, GLsizei, const GLchar* const*, const GLint*);
typedef void   (APIENTRY *PFNGLCOMPILESHADERPROC)(GLuint);
typedef void   (APIENTRY *PFNGLGETSHADERIVPROC)(GLuint, GLenum, GLint*);
typedef void   (APIENTRY *PFNGLGETSHADERINFOLOGPROC)(GLuint, GLsizei, GLsizei*, GLchar*);
typedef GLuint (APIENTRY *PFNGLCREATEPROGRAMPROC)(void);
typedef void   (APIENTRY *PFNGLATTACHSHADERPROC)(GLuint, GLuint);
typedef void   (APIENTRY *PFNGLLINKPROGRAMPROC)(GLuint);
typedef void   (APIENTRY *PFNGLUSEPROGRAMPROC)(GLuint);
typedef void   (APIENTRY *PFNGLDELETESHADERPROC)(GLuint);
typedef GLint  (APIENTRY *PFNGLGETUNIFORMLOCATIONPROC)(GLuint, const GLchar*);
typedef void   (APIENTRY *PFNGLUNIFORM1FPROC)(GLint, GLfloat);
typedef void   (APIENTRY *PFNGLUNIFORM3FPROC)(GLint, GLfloat, GLfloat, GLfloat);
typedef void   (APIENTRY *PFNGLUNIFORM1IPROC)(GLint, GLint);
typedef void   (APIENTRY *PFNGLUNIFORM2FPROC)(GLint, GLfloat, GLfloat);
typedef void   (APIENTRY *PFNGLUNIFORM4FPROC)(GLint, GLfloat, GLfloat, GLfloat, GLfloat);
typedef void   (APIENTRY *PFNGLUNIFORMMATRIX4FVPROC)(GLint, GLsizei, GLboolean, const GLfloat*);
typedef void   (APIENTRY *PFNGLGENVERTEXARRAYSPROC)(GLsizei, GLuint*);
typedef void   (APIENTRY *PFNGLBINDVERTEXARRAYPROC)(GLuint);
typedef void   (APIENTRY *PFNGLGENBUFFERSPROC)(GLsizei, GLuint*);
typedef void   (APIENTRY *PFNGLBINDBUFFERPROC)(GLenum, GLuint);
typedef void   (APIENTRY *PFNGLBUFFERDATAPROC)(GLenum, GLsizeiptr, const void*, GLenum);
typedef void   (APIENTRY *PFNGLENABLEVERTEXATTRIBARRAYPROC)(GLuint);
typedef void   (APIENTRY *PFNGLVERTEXATTRIBPOINTERPROC)(GLuint, GLint, GLenum, GLboolean, GLsizei, const void*);
typedef void   (APIENTRY *PFNGLBUFFERSUBDATAPROC)(GLenum, GLintptr, GLsizeiptr, const void*);
typedef void   (APIENTRY *PFNGLDELETEVERTEXARRAYSPROC)(GLsizei, const GLuint*);
typedef void   (APIENTRY *PFNGLDELETEBUFFERSPROC)(GLsizei, const GLuint*);
typedef void   (APIENTRY *PFNGLGENERATEMIPMAPPROC)(GLenum);
typedef void (APIENTRY *PFNGLACTIVETEXTUREPROC)(GLenum);

static PFNGLACTIVETEXTUREPROC 			gl_active_texture_ptr;
static PFNGLCREATESHADERPROC            glCreateShader;
static PFNGLSHADERSOURCEPROC            glShaderSource;
static PFNGLCOMPILESHADERPROC           glCompileShader;
static PFNGLGETSHADERIVPROC             glGetShaderiv;
static PFNGLGETSHADERINFOLOGPROC        glGetShaderInfoLog;
static PFNGLCREATEPROGRAMPROC           glCreateProgram;
static PFNGLATTACHSHADERPROC            glAttachShader;
static PFNGLLINKPROGRAMPROC             glLinkProgram;
static PFNGLUSEPROGRAMPROC              glUseProgram;
static PFNGLDELETESHADERPROC            glDeleteShader;
static PFNGLGETUNIFORMLOCATIONPROC      glGetUniformLocation;
static PFNGLUNIFORM1FPROC               glUniform1f;
static PFNGLUNIFORM3FPROC               glUniform3f;
static PFNGLUNIFORM1IPROC               glUniform1i;
static PFNGLUNIFORM2FPROC               glUniform2f;
static PFNGLUNIFORM4FPROC               glUniform4f;
static PFNGLUNIFORMMATRIX4FVPROC        glUniformMatrix4fv;
static PFNGLGENVERTEXARRAYSPROC         glGenVertexArrays;
static PFNGLBINDVERTEXARRAYPROC         glBindVertexArray;
static PFNGLGENBUFFERSPROC              glGenBuffers;
static PFNGLBINDBUFFERPROC              glBindBuffer;
static PFNGLBUFFERDATAPROC              glBufferData;
static PFNGLENABLEVERTEXATTRIBARRAYPROC glEnableVertexAttribArray;
static PFNGLVERTEXATTRIBPOINTERPROC     glVertexAttribPointer;
static PFNGLBUFFERSUBDATAPROC           glBufferSubData;
static PFNGLDELETEVERTEXARRAYSPROC      glDeleteVertexArrays;
static PFNGLDELETEBUFFERSPROC           glDeleteBuffers;
static PFNGLGENERATEMIPMAPPROC          glGenerateMipmap;

static inline void gl_sdl_load_procs(void) {
    #define LOAD_SDL_GL(fn, type) fn = (type)SDL_GL_GetProcAddress(#fn)
    LOAD_SDL_GL(glCreateShader,            PFNGLCREATESHADERPROC);
    LOAD_SDL_GL(glShaderSource,            PFNGLSHADERSOURCEPROC);
    LOAD_SDL_GL(glCompileShader,           PFNGLCOMPILESHADERPROC);
    LOAD_SDL_GL(glGetShaderiv,             PFNGLGETSHADERIVPROC);
    LOAD_SDL_GL(glGetShaderInfoLog,        PFNGLGETSHADERINFOLOGPROC);
    LOAD_SDL_GL(glCreateProgram,           PFNGLCREATEPROGRAMPROC);
    LOAD_SDL_GL(glAttachShader,            PFNGLATTACHSHADERPROC);
    LOAD_SDL_GL(glLinkProgram,             PFNGLLINKPROGRAMPROC);
    LOAD_SDL_GL(glUseProgram,              PFNGLUSEPROGRAMPROC);
    LOAD_SDL_GL(glDeleteShader,            PFNGLDELETESHADERPROC);
    LOAD_SDL_GL(glGetUniformLocation,      PFNGLGETUNIFORMLOCATIONPROC);
    LOAD_SDL_GL(glUniform1f,               PFNGLUNIFORM1FPROC);
    LOAD_SDL_GL(glUniform3f,               PFNGLUNIFORM3FPROC);
	LOAD_SDL_GL(glUniform1i,               PFNGLUNIFORM1IPROC);
    LOAD_SDL_GL(glUniform2f,               PFNGLUNIFORM2FPROC);
    LOAD_SDL_GL(glUniform4f,               PFNGLUNIFORM4FPROC);
    LOAD_SDL_GL(glUniformMatrix4fv,        PFNGLUNIFORMMATRIX4FVPROC);
    LOAD_SDL_GL(glGenVertexArrays,         PFNGLGENVERTEXARRAYSPROC);
    LOAD_SDL_GL(glBindVertexArray,         PFNGLBINDVERTEXARRAYPROC);
    LOAD_SDL_GL(glGenBuffers,              PFNGLGENBUFFERSPROC);
    LOAD_SDL_GL(glBindBuffer,              PFNGLBINDBUFFERPROC);
    LOAD_SDL_GL(glBufferData,              PFNGLBUFFERDATAPROC);
    LOAD_SDL_GL(glEnableVertexAttribArray, PFNGLENABLEVERTEXATTRIBARRAYPROC);
    LOAD_SDL_GL(glVertexAttribPointer,     PFNGLVERTEXATTRIBPOINTERPROC);
	LOAD_SDL_GL(glBufferSubData,           PFNGLBUFFERSUBDATAPROC);
    LOAD_SDL_GL(glDeleteVertexArrays,      PFNGLDELETEVERTEXARRAYSPROC);
    LOAD_SDL_GL(glDeleteBuffers,           PFNGLDELETEBUFFERSPROC);
    LOAD_SDL_GL(glGenerateMipmap,          PFNGLGENERATEMIPMAPPROC);
    gl_active_texture_ptr = (PFNGLACTIVETEXTUREPROC)SDL_GL_GetProcAddress("glActiveTexture");

    #undef LOAD_SDL_GL
}

/* =========================================================================
 * 2. CROSS-PLATFORM SDL3 WINDOW, INPUT & OPENGL CONTEXT
 * ========================================================================= */

#define GL_MAX_KEYS 512
#define GL_MAX_MOUSE_BTNS 8

/* Common SDL3 Scancode & Button Aliases for G-Lang */
enum {
	GL_KEY_A = SDL_SCANCODE_A, GL_KEY_B = SDL_SCANCODE_B, GL_KEY_C = SDL_SCANCODE_C,
	GL_KEY_D = SDL_SCANCODE_D, GL_KEY_E = SDL_SCANCODE_E, GL_KEY_F = SDL_SCANCODE_F,
	GL_KEY_G = SDL_SCANCODE_G, GL_KEY_H = SDL_SCANCODE_H, GL_KEY_I = SDL_SCANCODE_I,
	GL_KEY_J = SDL_SCANCODE_J, GL_KEY_K = SDL_SCANCODE_K, GL_KEY_L = SDL_SCANCODE_L,
	GL_KEY_M = SDL_SCANCODE_M, GL_KEY_N = SDL_SCANCODE_N, GL_KEY_O = SDL_SCANCODE_O,
	GL_KEY_P = SDL_SCANCODE_P, GL_KEY_Q = SDL_SCANCODE_Q, GL_KEY_R = SDL_SCANCODE_R,
	GL_KEY_S = SDL_SCANCODE_S, GL_KEY_T = SDL_SCANCODE_T, GL_KEY_U = SDL_SCANCODE_U,
	GL_KEY_V = SDL_SCANCODE_V, GL_KEY_W = SDL_SCANCODE_W, GL_KEY_X = SDL_SCANCODE_X,
	GL_KEY_Y = SDL_SCANCODE_Y, GL_KEY_Z = SDL_SCANCODE_Z,
	GL_KEY_0 = SDL_SCANCODE_0, GL_KEY_1 = SDL_SCANCODE_1, GL_KEY_2 = SDL_SCANCODE_2,
	GL_KEY_3 = SDL_SCANCODE_3, GL_KEY_4 = SDL_SCANCODE_4, GL_KEY_5 = SDL_SCANCODE_5,
	GL_KEY_6 = SDL_SCANCODE_6, GL_KEY_7 = SDL_SCANCODE_7, GL_KEY_8 = SDL_SCANCODE_8,
	GL_KEY_9 = SDL_SCANCODE_9,
	GL_KEY_RETURN = SDL_SCANCODE_RETURN,
	GL_KEY_ESCAPE = SDL_SCANCODE_ESCAPE,
	GL_KEY_BACKSPACE = SDL_SCANCODE_BACKSPACE,
	GL_KEY_TAB = SDL_SCANCODE_TAB,
	GL_KEY_SPACE = SDL_SCANCODE_SPACE,
	GL_KEY_RIGHT = SDL_SCANCODE_RIGHT,
	GL_KEY_LEFT = SDL_SCANCODE_LEFT,
	GL_KEY_DOWN = SDL_SCANCODE_DOWN,
	GL_KEY_UP = SDL_SCANCODE_UP,
	GL_KEY_LCTRL = SDL_SCANCODE_LCTRL,
	GL_KEY_LSHIFT = SDL_SCANCODE_LSHIFT,
	GL_KEY_LALT = SDL_SCANCODE_LALT,
	GL_MOUSE_LEFT = SDL_BUTTON_LEFT,
	GL_MOUSE_MIDDLE = SDL_BUTTON_MIDDLE,
	GL_MOUSE_RIGHT = SDL_BUTTON_RIGHT
};

typedef struct {
	SDL_Window*   window;
	SDL_GLContext gl_ctx;
	SDL_Gamepad*  gamepad;
	bool          should_close;
	uint64_t      start_ns;
	uint64_t      last_frame_ns;
	float         dt;
	int32_t       width;
	int32_t       height;
	bool          keys_down[GL_MAX_KEYS];
	bool          keys_pressed[GL_MAX_KEYS];
	bool          keys_released[GL_MAX_KEYS];
	bool          mouse_down[GL_MAX_MOUSE_BTNS];
	bool          mouse_pressed[GL_MAX_MOUSE_BTNS];
	vec2          mouse_pos;
	vec2          mouse_delta;
	vec2          mouse_wheel;
} gl_sdl_app;


static inline void gl_ensure_asset_cwd(void) {
    /* Already launched from repo root (e.g., terminal) */
    if (SDL_GetPathInfo("examples/assets", NULL)) {
        return;
    }

    const char* base = SDL_GetBasePath();
    if (!base || base[0] == '\0') {
        return;
    }

    char probe[1024];
    snprintf(probe, sizeof(probe), "%sassets", base);
    if (SDL_GetPathInfo(probe, NULL)) {
        /* Executable sits inside examples/ — step up one folder to repo root */
        char parent[1024];
        snprintf(parent, sizeof(parent), "%s..", base);
        gl_chdir(parent);
    }
}


static inline uint64_t gl_win_open(const char* title, int32_t width, int32_t height) {

	gl_ensure_asset_cwd();
	
	if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_EVENTS | SDL_INIT_GAMEPAD | SDL_INIT_AUDIO)) {
		fprintf(stderr, "SDL3 Init Error: %s\n", SDL_GetError());
		return 0;
	}

	SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
	SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);
	SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
	SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);

	gl_sdl_app* app = (gl_sdl_app*)calloc(1, sizeof(gl_sdl_app));
	app->window = SDL_CreateWindow(title, width, height, SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE);
	if (!app->window) {
		fprintf(stderr, "SDL3 Window Error: %s\n", SDL_GetError());
		free(app);
		return 0;
	}

	app->width = width;
	app->height = height;
	app->gl_ctx = SDL_GL_CreateContext(app->window);
	SDL_GL_MakeCurrent(app->window, app->gl_ctx);
	SDL_GL_SetSwapInterval(1);

	gl_sdl_load_procs();
	glViewport(0, 0, width, height);
	app->start_ns = SDL_GetTicksNS();
	app->last_frame_ns = app->start_ns;

	int count = 0;
	SDL_JoystickID* pads = SDL_GetGamepads(&count);
	if (pads) {
		if (count > 0) app->gamepad = SDL_OpenGamepad(pads[0]);
		SDL_free(pads);
	}

	return (uint64_t)(uintptr_t)app;
}

static inline bool gl_win_poll(uint64_t handle) {
	gl_sdl_app* app = (gl_sdl_app*)(uintptr_t)handle;
	if (!app || app->should_close) return false;

	uint64_t now = SDL_GetTicksNS();
	app->dt = (float)((double)(now - app->last_frame_ns) / 1e9);
	app->last_frame_ns = now;

	memset(app->keys_pressed, 0, sizeof(app->keys_pressed));
	memset(app->keys_released, 0, sizeof(app->keys_released));
	memset(app->mouse_pressed, 0, sizeof(app->mouse_pressed));
	app->mouse_delta = vec2_new(0.0f, 0.0f);
	app->mouse_wheel = vec2_new(0.0f, 0.0f);

	SDL_Event ev;
	while (SDL_PollEvent(&ev)) {
		if (ev.type == SDL_EVENT_QUIT) {
			app->should_close = true;
			return false;
		}
		if (ev.type == SDL_EVENT_WINDOW_RESIZED) {
			app->width = ev.window.data1;
			app->height = ev.window.data2;
			glViewport(0, 0, app->width, app->height);
		} else if (ev.type == SDL_EVENT_KEY_DOWN) {
			if (ev.key.key == SDLK_ESCAPE) {
				app->should_close = true;
				return false;
			}
			int sc = (int)ev.key.scancode;
			if (sc >= 0 && sc < GL_MAX_KEYS) {
				if (!ev.key.repeat && !app->keys_down[sc]) app->keys_pressed[sc] = true;
				app->keys_down[sc] = true;
			}
		} else if (ev.type == SDL_EVENT_KEY_UP) {
			int sc = (int)ev.key.scancode;
			if (sc >= 0 && sc < GL_MAX_KEYS) {
				app->keys_down[sc] = false;
				app->keys_released[sc] = true;
			}
		} else if (ev.type == SDL_EVENT_MOUSE_MOTION) {
			app->mouse_pos = vec2_new(ev.motion.x, ev.motion.y);
			app->mouse_delta.x += ev.motion.xrel;
			app->mouse_delta.y += ev.motion.yrel;
		} else if (ev.type == SDL_EVENT_MOUSE_BUTTON_DOWN) {
			int b = (int)ev.button.button;
			if (b >= 0 && b < GL_MAX_MOUSE_BTNS) {
				if (!app->mouse_down[b]) app->mouse_pressed[b] = true;
				app->mouse_down[b] = true;
			}
		} else if (ev.type == SDL_EVENT_MOUSE_BUTTON_UP) {
			int b = (int)ev.button.button;
			if (b >= 0 && b < GL_MAX_MOUSE_BTNS) app->mouse_down[b] = false;
		} else if (ev.type == SDL_EVENT_MOUSE_WHEEL) {
			app->mouse_wheel.x += ev.wheel.x;
			app->mouse_wheel.y += ev.wheel.y;
		} else if (ev.type == SDL_EVENT_GAMEPAD_ADDED && !app->gamepad) {
			app->gamepad = SDL_OpenGamepad(ev.gdevice.which);
		} else if (ev.type == SDL_EVENT_GAMEPAD_REMOVED && app->gamepad) {
			if (SDL_GetGamepadID(app->gamepad) == ev.gdevice.which) {
				SDL_CloseGamepad(app->gamepad);
				app->gamepad = NULL;
			}
		}
	}
	return !app->should_close;
}

static inline void gl_win_swap(uint64_t handle) {
	gl_sdl_app* app = (gl_sdl_app*)(uintptr_t)handle;
	if (app) SDL_GL_SwapWindow(app->window);
}

static inline float gl_get_time(uint64_t handle) {
	gl_sdl_app* app = (gl_sdl_app*)(uintptr_t)handle;
	return app ? (float)((double)(SDL_GetTicksNS() - app->start_ns) / 1e9) : 0.0f;
}

static inline float gl_get_dt(uint64_t handle) {
	gl_sdl_app* app = (gl_sdl_app*)(uintptr_t)handle;
	return app ? app->dt : 0.0f;
}

static inline ivec2 gl_win_size(uint64_t handle) {
	gl_sdl_app* app = (gl_sdl_app*)(uintptr_t)handle;
	return app ? ivec2_new(app->width, app->height) : ivec2_new(0, 0);
}

static inline bool gl_key_down(uint64_t handle, int32_t scancode) {
	gl_sdl_app* app = (gl_sdl_app*)(uintptr_t)handle;
	return (app && scancode >= 0 && scancode < GL_MAX_KEYS) ? app->keys_down[scancode] : false;
}

static inline bool gl_key_pressed(uint64_t handle, int32_t scancode) {
	gl_sdl_app* app = (gl_sdl_app*)(uintptr_t)handle;
	return (app && scancode >= 0 && scancode < GL_MAX_KEYS) ? app->keys_pressed[scancode] : false;
}

static inline bool gl_key_released(uint64_t handle, int32_t scancode) {
	gl_sdl_app* app = (gl_sdl_app*)(uintptr_t)handle;
	return (app && scancode >= 0 && scancode < GL_MAX_KEYS) ? app->keys_released[scancode] : false;
}

static inline vec2 gl_mouse_pos(uint64_t handle) {
	gl_sdl_app* app = (gl_sdl_app*)(uintptr_t)handle;
	return app ? app->mouse_pos : vec2_new(0.0f, 0.0f);
}

static inline vec2 gl_mouse_delta(uint64_t handle) {
	gl_sdl_app* app = (gl_sdl_app*)(uintptr_t)handle;
	return app ? app->mouse_delta : vec2_new(0.0f, 0.0f);
}

static inline vec2 gl_mouse_wheel(uint64_t handle) {
	gl_sdl_app* app = (gl_sdl_app*)(uintptr_t)handle;
	return app ? app->mouse_wheel : vec2_new(0.0f, 0.0f);
}

static inline bool gl_mouse_down(uint64_t handle, int32_t button) {
	gl_sdl_app* app = (gl_sdl_app*)(uintptr_t)handle;
	return (app && button >= 0 && button < GL_MAX_MOUSE_BTNS) ? app->mouse_down[button] : false;
}

static inline bool gl_mouse_pressed(uint64_t handle, int32_t button) {
	gl_sdl_app* app = (gl_sdl_app*)(uintptr_t)handle;
	return (app && button >= 0 && button < GL_MAX_MOUSE_BTNS) ? app->mouse_pressed[button] : false;
}

static inline void gl_mouse_set_relative(uint64_t handle, bool enabled) {
	gl_sdl_app* app = (gl_sdl_app*)(uintptr_t)handle;
	if (app) SDL_SetWindowRelativeMouseMode(app->window, enabled);
}

static inline float gl_gamepad_axis(uint64_t handle, int32_t axis) {
	gl_sdl_app* app = (gl_sdl_app*)(uintptr_t)handle;
	if (!app || !app->gamepad) return 0.0f;
	int16_t raw = SDL_GetGamepadAxis(app->gamepad, (SDL_GamepadAxis)axis);
	return (float)raw / 32767.0f;
}

static inline bool gl_gamepad_down(uint64_t handle, int32_t button) {
	gl_sdl_app* app = (gl_sdl_app*)(uintptr_t)handle;
	if (!app || !app->gamepad) return false;
	return SDL_GetGamepadButton(app->gamepad, (SDL_GamepadButton)button);
}

static inline void gl_clear(vec3 color) {
	glClearColor(color.x, color.y, color.z, 1.0f);
	glClear(GL_COLOR_BUFFER_BIT);
}


/* =========================================================================
 * 3. SHADER COMPILATION & TRIANGLE DRAW HELPER
 * ========================================================================= */

typedef struct {
    const char* vert_src;
    const char* frag_src;
} gl_shader_source;

typedef struct {
    GLuint id;
} gl_shader;

static inline GLuint gl_compile_stage(GLenum type, const char* src) {
    GLuint s = glCreateShader(type);
    glShaderSource(s, 1, &src, NULL);
    glCompileShader(s);
    GLint ok = 0;
    glGetShaderiv(s, GL_COMPILE_STATUS, &ok);
    if (!ok) {
        char log[512];
        glGetShaderInfoLog(s, sizeof(log), NULL, log);
        fprintf(stderr, "GLSL Compile Error:\n%s\n", log);
        exit(1);
    }
    return s;
}

static inline gl_shader gl_shader_compile(gl_shader_source src) {
    GLuint vs = gl_compile_stage(GL_VERTEX_SHADER, src.vert_src);
    GLuint fs = gl_compile_stage(GL_FRAGMENT_SHADER, src.frag_src);
    GLuint prog = glCreateProgram();
    glAttachShader(prog, vs);
    glAttachShader(prog, fs);
    glLinkProgram(prog);
    glDeleteShader(vs);
    glDeleteShader(fs);
    return (gl_shader){ prog };
}

static inline void gl_shader_use(gl_shader s) {
    glUseProgram(s.id);
}

static inline void gl_shader_set_float(gl_shader s, const char* name, float v) {
    glUniform1f(glGetUniformLocation(s.id, name), v);
}

static inline void gl_shader_set_vec3(gl_shader s, const char* name, vec3 v) {
    glUniform3f(glGetUniformLocation(s.id, name), v.x, v.y, v.z);
}

static inline void gl_clear_depth(vec3 color) {
    glEnable(GL_DEPTH_TEST);
    glClearColor(color.x, color.y, color.z, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
}

static inline void gl_set_wireframe(bool enabled) {
    glPolygonMode(GL_FRONT_AND_BACK, enabled ? GL_LINE : GL_FILL);
}

static inline void gl_set_color_write(bool enabled) {
    GLboolean m = enabled ? GL_TRUE : GL_FALSE;
    glColorMask(m, m, m, m);
}

static inline void gl_set_poly_offset(bool enabled) {
    if (enabled) {
        glEnable(GL_POLYGON_OFFSET_FILL);
        glPolygonOffset(1.0f, 1.0f);
    } else {
        glDisable(GL_POLYGON_OFFSET_FILL);
    }
}

static inline void gl_set_alpha_blend(bool enabled) {
    if (enabled) {
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        glDepthMask(GL_FALSE);
    } else {
        glDepthMask(GL_TRUE);
        glDisable(GL_BLEND);
    }
}

static inline void gl_shader_set_int(gl_shader s, const char* name, int32_t v) {
    glUniform1i(glGetUniformLocation(s.id, name), v);
}

static inline void gl_shader_set_vec2(gl_shader s, const char* name, vec2 v) {
    glUniform2f(glGetUniformLocation(s.id, name), v.x, v.y);
}

static inline void gl_shader_set_vec4(gl_shader s, const char* name, vec4 v) {
    glUniform4f(glGetUniformLocation(s.id, name), v.x, v.y, v.z, v.w);
}

static inline void gl_shader_set_mat4(gl_shader s, const char* name, const mat4* m) {
    glUniformMatrix4fv(glGetUniformLocation(s.id, name), 1, GL_FALSE, (*m).m);
}

static inline void gl_draw_demo_triangle(void) {
    static GLuint vao = 0;
    if (vao == 0) {
        float verts[] = {
             0.0f,  0.6f, 0.0f,   1.0f, 0.2f, 0.3f,
            -0.6f, -0.5f, 0.0f,   0.2f, 1.0f, 0.4f,
             0.6f, -0.5f, 0.0f,   0.2f, 0.4f, 1.0f
        };
        GLuint vbo;
        glGenVertexArrays(1, &vao);
        glGenBuffers(1, &vbo);
        glBindVertexArray(vao);
        glBindBuffer(GL_ARRAY_BUFFER, vbo);
        glBufferData(GL_ARRAY_BUFFER, sizeof(verts), verts, GL_STATIC_DRAW);

        glEnableVertexAttribArray(0);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)0);
        glEnableVertexAttribArray(1);
        glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)(3 * sizeof(float)));
    }
    glBindVertexArray(vao);
    glDrawArrays(GL_TRIANGLES, 0, 3);
}

static inline void gl_draw_demo_cube(void) {
    static GLuint vao = 0;
    if (vao == 0) {
        float v[] = {
            /* Front (+Z, Red-Orange) */
            -0.5f,-0.5f, 0.5f, 1.0f,0.3f,0.2f,  0.5f,-0.5f, 0.5f, 1.0f,0.3f,0.2f,  0.5f, 0.5f, 0.5f, 1.0f,0.5f,0.2f,
             0.5f, 0.5f, 0.5f, 1.0f,0.5f,0.2f, -0.5f, 0.5f, 0.5f, 1.0f,0.5f,0.2f, -0.5f,-0.5f, 0.5f, 1.0f,0.3f,0.2f,
            /* Back (-Z, Cyan-Blue) */
            -0.5f,-0.5f,-0.5f, 0.2f,0.6f,1.0f, -0.5f, 0.5f,-0.5f, 0.2f,0.8f,1.0f,  0.5f, 0.5f,-0.5f, 0.2f,0.8f,1.0f,
             0.5f, 0.5f,-0.5f, 0.2f,0.8f,1.0f,  0.5f,-0.5f,-0.5f, 0.2f,0.6f,1.0f, -0.5f,-0.5f,-0.5f, 0.2f,0.6f,1.0f,
            /* Left (-X, Emerald) */
            -0.5f, 0.5f, 0.5f, 0.2f,0.9f,0.5f, -0.5f, 0.5f,-0.5f, 0.2f,0.9f,0.5f, -0.5f,-0.5f,-0.5f, 0.1f,0.6f,0.3f,
            -0.5f,-0.5f,-0.5f, 0.1f,0.6f,0.3f, -0.5f,-0.5f, 0.5f, 0.1f,0.6f,0.3f, -0.5f, 0.5f, 0.5f, 0.2f,0.9f,0.5f,
            /* Right (+X, Gold) */
             0.5f, 0.5f, 0.5f, 1.0f,0.85f,0.2f, 0.5f,-0.5f,-0.5f, 0.8f,0.6f,0.1f,  0.5f, 0.5f,-0.5f, 1.0f,0.85f,0.2f,
             0.5f,-0.5f,-0.5f, 0.8f,0.6f,0.1f, 0.5f, 0.5f, 0.5f, 1.0f,0.85f,0.2f,  0.5f,-0.5f, 0.5f, 0.8f,0.6f,0.1f,
            /* Top (+Y, Violet) */
            -0.5f, 0.5f,-0.5f, 0.8f,0.4f,1.0f, -0.5f, 0.5f, 0.5f, 0.8f,0.4f,1.0f,  0.5f, 0.5f, 0.5f, 0.8f,0.4f,1.0f,
             0.5f, 0.5f, 0.5f, 0.8f,0.4f,1.0f,  0.5f, 0.5f,-0.5f, 0.8f,0.4f,1.0f, -0.5f, 0.5f,-0.5f, 0.8f,0.4f,1.0f,
            /* Bottom (-Y, Slate) */
            -0.5f,-0.5f,-0.5f, 0.35f,0.35f,0.45f, 0.5f,-0.5f,-0.5f, 0.35f,0.35f,0.45f, 0.5f,-0.5f, 0.5f, 0.35f,0.35f,0.45f,
             0.5f,-0.5f, 0.5f, 0.35f,0.35f,0.45f,-0.5f,-0.5f, 0.5f, 0.35f,0.35f,0.45f,-0.5f,-0.5f,-0.5f, 0.35f,0.35f,0.45f
        };
        GLuint vbo;
        glGenVertexArrays(1, &vao);
        glGenBuffers(1, &vbo);
        glBindVertexArray(vao);
        glBindBuffer(GL_ARRAY_BUFFER, vbo);
        glBufferData(GL_ARRAY_BUFFER, sizeof(v), v, GL_STATIC_DRAW);
        glEnableVertexAttribArray(0);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)0);
        glEnableVertexAttribArray(1);
        glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)(3 * sizeof(float)));
    }
    glBindVertexArray(vao);
    glDrawArrays(GL_TRIANGLES, 0, 36);
}

/* =========================================================================
 * 4. CUSTOM STACK MESH & TEXTURE UPLOAD HELPERS
 * ========================================================================= */

typedef struct {
    GLuint  vao;
    GLuint  vbo;
    GLuint  ebo;
    GLsizei vertex_count;
    GLsizei index_count;
    int32_t stride_floats;
} gl_mesh;

typedef struct {
    GLuint  id;
    int32_t width;
    int32_t height;
} gl_texture;

static inline gl_mesh gl_mesh_create(gl_slice_float verts, int32_t stride_floats, gl_slice_uint indices) {
    gl_mesh m = {0};
    m.stride_floats = stride_floats > 0 ? stride_floats : 3;
    m.vertex_count = (GLsizei)(verts.len / (size_t)m.stride_floats);
    m.index_count = (GLsizei)indices.len;

    glGenVertexArrays(1, &m.vao);
    glGenBuffers(1, &m.vbo);
    glBindVertexArray(m.vao);

    glBindBuffer(GL_ARRAY_BUFFER, m.vbo);
    glBufferData(GL_ARRAY_BUFFER, (GLsizeiptr)(verts.len * sizeof(float)), verts.data, GL_DYNAMIC_DRAW);

    if (indices.data != NULL && indices.len > 0) {
        glGenBuffers(1, &m.ebo);
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, m.ebo);
        glBufferData(GL_ELEMENT_ARRAY_BUFFER, (GLsizeiptr)(indices.len * sizeof(uint32_t)), indices.data, GL_STATIC_DRAW);
    }

    glBindVertexArray(0);
    return m;
}

static inline void gl_mesh_layout(gl_mesh m, int32_t attrib_idx, int32_t count, int32_t offset_floats) {
    glBindVertexArray(m.vao);
    glBindBuffer(GL_ARRAY_BUFFER, m.vbo);
    glEnableVertexAttribArray((GLuint)attrib_idx);
    glVertexAttribPointer(
        (GLuint)attrib_idx,
        count,
        GL_FLOAT,
        GL_FALSE,
        (GLsizei)(m.stride_floats * (int32_t)sizeof(float)),
        (const void*)((uintptr_t)offset_floats * sizeof(float))
    );
    glBindVertexArray(0);
}

static inline void gl_mesh_update(gl_mesh* m, gl_slice_float verts) {
    if (!m || m->vbo == 0) return;
    m->vertex_count = (GLsizei)(verts.len / (size_t)m->stride_floats);
    glBindBuffer(GL_ARRAY_BUFFER, m->vbo);
    glBufferSubData(GL_ARRAY_BUFFER, 0, (GLsizeiptr)(verts.len * sizeof(float)), verts.data);
}

static inline void gl_mesh_draw(gl_mesh m) {
    if (m.vao == 0) return;
    glBindVertexArray(m.vao);
    if (m.ebo != 0 && m.index_count > 0) {
        glDrawElements(GL_TRIANGLES, m.index_count, GL_UNSIGNED_INT, (const void*)0);
    } else if (m.vertex_count > 0) {
        glDrawArrays(GL_TRIANGLES, 0, m.vertex_count);
    }
    glBindVertexArray(0);
}

static inline void gl_mesh_destroy(gl_mesh* m) {
    if (!m) return;
    if (m->ebo) glDeleteBuffers(1, &m->ebo);
    if (m->vbo) glDeleteBuffers(1, &m->vbo);
    if (m->vao) glDeleteVertexArrays(1, &m->vao);
    m->vao = m->vbo = m->ebo = 0;
    m->vertex_count = m->index_count = 0;
}

static inline gl_texture gl_tex_create_rgba(gl_slice_uint pixels, int32_t width, int32_t height, bool filter_linear) {
    gl_texture t = {0};
    if (!pixels.data || width <= 0 || height <= 0) return t;
    t.width = width;
    t.height = height;

    glGenTextures(1, &t.id);
    glBindTexture(GL_TEXTURE_2D, t.id);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, pixels.data);
    glGenerateMipmap(GL_TEXTURE_2D);

    GLint min_f = filter_linear ? GL_LINEAR_MIPMAP_LINEAR : GL_NEAREST_MIPMAP_NEAREST;
    GLint mag_f = filter_linear ? GL_LINEAR : GL_NEAREST;
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, min_f);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, mag_f);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glBindTexture(GL_TEXTURE_2D, 0);
    return t;
}

#if defined(__has_include)
#  if __has_include("third_party/stb_image.h")
#    define GLANG_HAS_STB_IMAGE 1
#    define STB_IMAGE_IMPLEMENTATION
#    include "third_party/stb_image.h"
#  elif __has_include("stb_image.h")
#    define GLANG_HAS_STB_IMAGE 1
#    define STB_IMAGE_IMPLEMENTATION
#    include "stb_image.h"
#  endif
#endif

static inline gl_texture gl_tex_load(const char* path, bool filter_linear) {
    gl_texture t = {0};
#ifdef GLANG_HAS_STB_IMAGE
    int w = 0, h = 0, channels = 0;
    unsigned char* data = stbi_load(path, &w, &h, &channels, 4);
    if (!data) {
        fprintf(stderr, "stbi_load Error (%s): %s\n", path, stbi_failure_reason());
        return t;
    }
    gl_slice_uint slice = { (uint32_t*)data, (size_t)(w * h) };
    t = gl_tex_create_rgba(slice, w, h, filter_linear);
    stbi_image_free(data);
    return t;
#else
    SDL_Surface* raw = SDL_LoadBMP(path);
    if (!raw) {
        fprintf(stderr, "gl_tex_load Error (%s): %s (drop stb_image.h into repo root for PNG/JPG support)\n", path, SDL_GetError());
        return t;
    }
    SDL_Surface* conv = SDL_ConvertSurface(raw, SDL_PIXELFORMAT_RGBA32);
    SDL_DestroySurface(raw);
    if (!conv) return t;

    gl_slice_uint slice = { (uint32_t*)conv->pixels, (size_t)(conv->w * conv->h) };
    t = gl_tex_create_rgba(slice, conv->w, conv->h, filter_linear);
    SDL_DestroySurface(conv);
    return t;
#endif
}

static inline gl_texture gl_tex_load_bmp(const char* path, bool filter_linear) {
    return gl_tex_load(path, filter_linear);
}

static inline void gl_tex_bind(gl_texture t, int32_t unit) {
    if (gl_active_texture_ptr) gl_active_texture_ptr((GLenum)(GL_TEXTURE0 + unit));
    glBindTexture(GL_TEXTURE_2D, t.id);
}

static inline void gl_tex_destroy(gl_texture* t) {
    if (!t || t->id == 0) return;
    glDeleteTextures(1, &t->id);
    t->id = 0;
    t->width = t->height = 0;
}

/* =========================================================================
 * 5. SDL3 AUDIO STREAM & SOUND EFFECT PLAYBACK HELPERS
 * ========================================================================= */

typedef struct {
    SDL_AudioStream* stream;
    uint8_t*         data;
    uint32_t         byte_len;
    bool             owns_sdl_buf;
    bool             looping;
} gl_sound;

static inline bool gl_audio_init(void) {
    if (SDL_WasInit(SDL_INIT_AUDIO)) return true;
    if (!SDL_InitSubSystem(SDL_INIT_AUDIO)) {
        fprintf(stderr, "SDL3 Audio Init Error: %s\n", SDL_GetError());
        return false;
    }
    return true;
}

#if defined(__has_include)
#  if __has_include("third_party/dr_mp3.h")
#    define GLANG_HAS_DR_MP3 1
#    define DR_MP3_IMPLEMENTATION
#    include "third_party/dr_mp3.h"
#  elif __has_include("dr_mp3.h")
#    define GLANG_HAS_DR_MP3 1
#    define DR_MP3_IMPLEMENTATION
#    include "dr_mp3.h"
#  endif
#  if __has_include("third_party/stb_vorbis.c")
#    define GLANG_HAS_STB_VORBIS 1
#    include "third_party/stb_vorbis.c"
#    undef L
#    undef C
#    undef R
#  elif __has_include("stb_vorbis.c")
#    define GLANG_HAS_STB_VORBIS 1
#    include "stb_vorbis.c"
#    undef L
#    undef C
#    undef R
#  endif
#endif

static inline bool gl_str_ends_with_ci(const char* str, const char* ext) {
    if (!str || !ext) return false;
    size_t slen = strlen(str);
    size_t elen = strlen(ext);
    if (slen < elen) return false;
    const char* tail = str + (slen - elen);
    for (size_t i = 0; i < elen; ++i) {
        char a = tail[i];
        char b = ext[i];
        if (a >= 'A' && a <= 'Z') a += ('a' - 'A');
        if (b >= 'A' && b <= 'Z') b += ('a' - 'A');
        if (a != b) return false;
    }
    return true;
}

static inline gl_sound gl_sound_create_pcm(gl_slice_float samples, int32_t sample_rate, int32_t channels) {
    gl_sound s = {0};
    if (!samples.data || samples.len == 0 || sample_rate <= 0 || channels <= 0) return s;
    gl_audio_init();

    SDL_AudioSpec spec;
    spec.format   = SDL_AUDIO_F32;
    spec.channels = channels;
    spec.freq     = sample_rate;

    s.byte_len = (uint32_t)(samples.len * sizeof(float));
    s.data = (uint8_t*)malloc(s.byte_len);
    if (!s.data) return s;
    memcpy(s.data, samples.data, s.byte_len);
    s.owns_sdl_buf = false;

    s.stream = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec, NULL, NULL);
    if (!s.stream) {
        fprintf(stderr, "SDL_OpenAudioDeviceStream Error: %s\n", SDL_GetError());
        free(s.data);
        s.data = NULL;
        s.byte_len = 0;
        return s;
    }
    return s;
}

static inline gl_sound gl_sound_load(const char* path) {
    gl_sound s = {0};
    gl_audio_init();

    if (gl_str_ends_with_ci(path, ".mp3")) {
#ifdef GLANG_HAS_DR_MP3
        drmp3_config cfg = {0};
        drmp3_uint64 frame_count = 0;
        float* pcm = drmp3_open_file_and_read_pcm_frames_f32(path, &cfg, &frame_count, NULL);
        if (!pcm || frame_count == 0) {
            fprintf(stderr, "dr_mp3 Error (%s): Failed to decode MP3\n", path);
            if (pcm) drmp3_free(pcm, NULL);
            return s;
        }
        gl_slice_float slice = { pcm, (size_t)(frame_count * cfg.channels) };
        s = gl_sound_create_pcm(slice, (int32_t)cfg.sampleRate, (int32_t)cfg.channels);
        drmp3_free(pcm, NULL);
        return s;
#else
        fprintf(stderr, "gl_sound_load Error (%s): Drop dr_mp3.h into repo root for .mp3 support\n", path);
        return s;
#endif
    }

    if (gl_str_ends_with_ci(path, ".ogg")) {
#ifdef GLANG_HAS_STB_VORBIS
        int channels = 0, sample_rate = 0;
        short* pcm16 = NULL;
        int samples = stb_vorbis_decode_filename(path, &channels, &sample_rate, &pcm16);
        if (samples <= 0 || !pcm16) {
            fprintf(stderr, "stb_vorbis Error (%s): Failed to decode OGG\n", path);
            if (pcm16) free(pcm16);
            return s;
        }
        SDL_AudioSpec spec;
        spec.format   = SDL_AUDIO_S16;
        spec.channels = channels;
        spec.freq     = sample_rate;
        s.byte_len    = (uint32_t)((size_t)samples * (size_t)channels * sizeof(short));
        s.data        = (uint8_t*)pcm16;
        s.owns_sdl_buf = false;
        s.stream      = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec, NULL, NULL);
        if (!s.stream) {
            fprintf(stderr, "SDL_OpenAudioDeviceStream Error: %s\n", SDL_GetError());
            free(s.data);
            s.data = NULL;
            s.byte_len = 0;
        }
        return s;
#else
        fprintf(stderr, "gl_sound_load Error (%s): Drop stb_vorbis.c into repo root for .ogg support\n", path);
        return s;
#endif
    }

    SDL_AudioSpec spec;
    if (!SDL_LoadWAV(path, &spec, &s.data, &s.byte_len)) {
        fprintf(stderr, "SDL_LoadWAV Error (%s): %s\n", path, SDL_GetError());
        return s;
    }
    s.owns_sdl_buf = true;

    s.stream = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec, NULL, NULL);
    if (!s.stream) {
        fprintf(stderr, "SDL_OpenAudioDeviceStream Error: %s\n", SDL_GetError());
        SDL_free(s.data);
        s.data = NULL;
        s.byte_len = 0;
        return s;
    }
    return s;
}

static inline void gl_sound_play(gl_sound* s) {
    if (!s || !s->stream || !s->data || s->byte_len == 0) return;
    s->looping = false;
    SDL_ClearAudioStream(s->stream);
    SDL_PutAudioStreamData(s->stream, s->data, (int)s->byte_len);
    SDL_FlushAudioStream(s->stream);
    SDL_ResumeAudioStreamDevice(s->stream);
}

static inline void gl_sound_loop(gl_sound* s) {
    if (!s || !s->stream || !s->data || s->byte_len == 0) return;
    s->looping = true;
    SDL_ClearAudioStream(s->stream);
    SDL_PutAudioStreamData(s->stream, s->data, (int)s->byte_len);
    SDL_PutAudioStreamData(s->stream, s->data, (int)s->byte_len);
    SDL_ResumeAudioStreamDevice(s->stream);
}

static inline void gl_sound_update(gl_sound* s) {
    if (!s || !s->stream || !s->looping || !s->data || s->byte_len == 0) return;
    int queued = SDL_GetAudioStreamQueued(s->stream);
    if (queued >= 0 && queued < (int)s->byte_len) {
        SDL_PutAudioStreamData(s->stream, s->data, (int)s->byte_len);
    }
}

static inline void gl_sound_stop(gl_sound* s) {
    if (!s || !s->stream) return;
    s->looping = false;
    SDL_PauseAudioStreamDevice(s->stream);
    SDL_ClearAudioStream(s->stream);
}

static inline void gl_sound_pause(gl_sound* s) {
    if (s && s->stream) SDL_PauseAudioStreamDevice(s->stream);
}

static inline void gl_sound_resume(gl_sound* s) {
    if (s && s->stream) SDL_ResumeAudioStreamDevice(s->stream);
}

static inline void gl_sound_set_volume(gl_sound s, float gain) {
    if (s.stream) SDL_SetAudioStreamGain(s.stream, gain);
}

static inline void gl_sound_set_pitch(gl_sound s, float ratio) {
    if (s.stream && ratio > 0.01f) SDL_SetAudioStreamFrequencyRatio(s.stream, ratio);
}

static inline void gl_sound_destroy(gl_sound* s) {
    if (!s) return;
    if (s->stream) {
        SDL_DestroyAudioStream(s->stream);
        s->stream = NULL;
    }
    if (s->data) {
        if (s->owns_sdl_buf) SDL_free(s->data);
        else free(s->data);
        s->data = NULL;
    }
    s->byte_len = 0;
    s->looping = false;
}

/* =========================================================================
 * 6. 3D MODEL LOADING (.OBJ via fast_obj.h & .GLB/.GLTF via cgltf.h)
 *    Standard interleaved layout (stride = 8 floats):
 *      layout(location = 0) vec3 aPos    (offset 0)
 *      layout(location = 1) vec3 aNormal (offset 3)
 *      layout(location = 2) vec2 aUV     (offset 6)
 * ========================================================================= */

#if defined(__has_include)
#  if __has_include("third_party/fast_obj.h")
#    define GLANG_HAS_FAST_OBJ 1
#    define FAST_OBJ_IMPLEMENTATION
#    include "third_party/fast_obj.h"
#  elif __has_include("fast_obj.h")
#    define GLANG_HAS_FAST_OBJ 1
#    define FAST_OBJ_IMPLEMENTATION
#    include "fast_obj.h"
#  endif
#  if __has_include("third_party/cgltf.h")
#    define GLANG_HAS_CGLTF 1
#    define CGLTF_IMPLEMENTATION
#    include "third_party/cgltf.h"
#  elif __has_include("cgltf.h")
#    define GLANG_HAS_CGLTF 1
#    define CGLTF_IMPLEMENTATION
#    include "cgltf.h"
#  endif
#endif

static inline gl_mesh gl_mesh_load_obj(const char* path) {
    gl_mesh out = {0};
#ifdef GLANG_HAS_FAST_OBJ
    fastObjMesh* obj = fast_obj_read(path);
    if (!obj) {
        fprintf(stderr, "fast_obj Error (%s): Failed to read OBJ file\n", path);
        return out;
    }

    size_t tri_verts = 0;
    for (unsigned int f = 0; f < obj->face_count; ++f) {
        unsigned int fv = obj->face_vertices[f];
        if (fv >= 3) tri_verts += (size_t)(fv - 2) * 3;
    }

    if (tri_verts == 0) {
        fast_obj_destroy(obj);
        return out;
    }

    float* buf = (float*)malloc(tri_verts * 11 * sizeof(float));
    if (!buf) {
        fast_obj_destroy(obj);
        return out;
    }

    size_t dst = 0;
    size_t idx_offset = 0;
    for (unsigned int f = 0; f < obj->face_count; ++f) {
        unsigned int fv = obj->face_vertices[f];
        float mr = 1.0f, mg = 1.0f, mb = 1.0f;
        if (obj->face_materials && obj->materials && obj->material_count > 0) {
            unsigned int mat_idx = obj->face_materials[f];
            if (mat_idx < obj->material_count) {
                mr = obj->materials[mat_idx].Kd[0];
                mg = obj->materials[mat_idx].Kd[1];
                mb = obj->materials[mat_idx].Kd[2];
            }
        }

        for (unsigned int k = 1; k + 1 < fv; ++k) {
            unsigned int corner[3] = { 0, k, k + 1 };
            for (int c = 0; c < 3; ++c) {
                fastObjIndex idx = obj->indices[idx_offset + corner[c]];
                float px = 0.0f, py = 0.0f, pz = 0.0f;
                float nx = 0.0f, ny = 1.0f, nz = 0.0f;
                float u  = 0.0f, v  = 0.0f;
                if (idx.p > 0) {
                    px = obj->positions[idx.p * 3 + 0];
                    py = obj->positions[idx.p * 3 + 1];
                    pz = obj->positions[idx.p * 3 + 2];
                }
                if (idx.n > 0) {
                    nx = obj->normals[idx.n * 3 + 0];
                    ny = obj->normals[idx.n * 3 + 1];
                    nz = obj->normals[idx.n * 3 + 2];
                }
                if (idx.t > 0) {
                    u = obj->texcoords[idx.t * 2 + 0];
                    v = obj->texcoords[idx.t * 2 + 1];
                }
                buf[dst++] = px; buf[dst++] = py; buf[dst++] = pz;
                buf[dst++] = nx; buf[dst++] = ny; buf[dst++] = nz;
                buf[dst++] = u;  buf[dst++] = v;
                buf[dst++] = mr; buf[dst++] = mg; buf[dst++] = mb;
            }
        }
        idx_offset += fv;
    }

    fast_obj_destroy(obj);

    gl_slice_float vslice = { buf, tri_verts * 11 };
    gl_slice_uint  islice = { NULL, 0 };
    out = gl_mesh_create(vslice, 11, islice);
    gl_mesh_layout(out, 0, 3, 0);
    gl_mesh_layout(out, 1, 3, 3);
    gl_mesh_layout(out, 2, 2, 6);
    gl_mesh_layout(out, 3, 3, 8);
    free(buf);
    return out;
#else
    fprintf(stderr, "gl_mesh_load Error (%s): Drop fast_obj.h into third_party/ for .obj support\n", path);
    return out;
#endif
}


static inline gl_mesh gl_mesh_load_gltf(const char* path) {
    gl_mesh out = {0};
#ifdef GLANG_HAS_CGLTF
    size_t file_size = 0;
    void* file_data = SDL_LoadFile(path, &file_size);
    if (!file_data || file_size == 0) {
        fprintf(stderr, "gl_mesh_load_gltf Error (%s): Could not open file (%s)\n", path, SDL_GetError());
        return out;
    }

    cgltf_options opts;
    memset(&opts, 0, sizeof(opts));
    cgltf_data* data = NULL;
    cgltf_result res = cgltf_parse(&opts, file_data, file_size, &data);
    if (res != cgltf_result_success) {
        fprintf(stderr, "cgltf Error (%s): Failed to parse glTF/GLB (code %d)\n", path, (int)res);
        SDL_free(file_data);
        return out;
    }
    res = cgltf_load_buffers(&opts, data, path);
    if (res != cgltf_result_success) {
        fprintf(stderr, "cgltf Error (%s): Failed to load buffers (code %d)\n", path, (int)res);
        cgltf_free(data);
        SDL_free(file_data);
        return out;
    }

    size_t total_verts = 0;
    for (size_t n = 0; n < data->nodes_count; ++n) {
        cgltf_mesh* mesh = data->nodes[n].mesh;
        if (!mesh) continue;
        for (size_t p = 0; p < mesh->primitives_count; ++p) {
            cgltf_primitive* prim = &mesh->primitives[p];
            if (prim->type != cgltf_primitive_type_triangles) continue;
            if (prim->indices) {
                total_verts += prim->indices->count;
            } else {
                const cgltf_accessor* pos_a = cgltf_find_accessor(prim, cgltf_attribute_type_position, 0);
                if (pos_a) total_verts += pos_a->count;
            }
        }
    }

    if (total_verts == 0) {
        cgltf_free(data);
        SDL_free(file_data);
        return out;
    }

    float* buf = (float*)malloc(total_verts * 11 * sizeof(float));
    if (!buf) {
        cgltf_free(data);
        SDL_free(file_data);
        return out;
    }

    size_t dst = 0;
    for (size_t n = 0; n < data->nodes_count; ++n) {
        cgltf_node* node = &data->nodes[n];
        if (!node->mesh) continue;

        float wm[16];
        cgltf_node_transform_world(node, wm);

        for (size_t p = 0; p < node->mesh->primitives_count; ++p) {
            cgltf_primitive* prim = &node->mesh->primitives[p];
            if (prim->type != cgltf_primitive_type_triangles) continue;

            float mr = 1.0f, mg = 1.0f, mb = 1.0f;
            if (prim->material && prim->material->has_pbr_metallic_roughness) {
                mr = prim->material->pbr_metallic_roughness.base_color_factor[0];
                mg = prim->material->pbr_metallic_roughness.base_color_factor[1];
                mb = prim->material->pbr_metallic_roughness.base_color_factor[2];
            }

            const cgltf_accessor* pos_acc = cgltf_find_accessor(prim, cgltf_attribute_type_position, 0);
            const cgltf_accessor* nrm_acc = cgltf_find_accessor(prim, cgltf_attribute_type_normal, 0);
            const cgltf_accessor* uv_acc  = cgltf_find_accessor(prim, cgltf_attribute_type_texcoord, 0);
            if (!pos_acc) continue;

            size_t count = prim->indices ? prim->indices->count : pos_acc->count;
            size_t prim_start = dst;
            for (size_t i = 0; i < count; ++i) {
                size_t vi = prim->indices ? cgltf_accessor_read_index(prim->indices, i) : i;
                float lp[3] = {0.0f, 0.0f, 0.0f};
                float ln[3] = {0.0f, 1.0f, 0.0f};
                float uv[2] = {0.0f, 0.0f};
                cgltf_accessor_read_float(pos_acc, vi, lp, 3);
                if (nrm_acc) cgltf_accessor_read_float(nrm_acc, vi, ln, 3);
                if (uv_acc)  cgltf_accessor_read_float(uv_acc,  vi, uv, 2);

                float wp[3] = {
                    wm[0]*lp[0] + wm[4]*lp[1] + wm[8]*lp[2]  + wm[12],
                    wm[1]*lp[0] + wm[5]*lp[1] + wm[9]*lp[2]  + wm[13],
                    wm[2]*lp[0] + wm[6]*lp[1] + wm[10]*lp[2] + wm[14]
                };
                float wn[3] = {
                    wm[0]*ln[0] + wm[4]*ln[1] + wm[8]*ln[2],
                    wm[1]*ln[0] + wm[5]*ln[1] + wm[9]*ln[2],
                    wm[2]*ln[0] + wm[6]*ln[1] + wm[10]*ln[2]
                };
                float nlen = sqrtf(wn[0]*wn[0] + wn[1]*wn[1] + wn[2]*wn[2]);
                if (nlen > 1e-6f) { wn[0] /= nlen; wn[1] /= nlen; wn[2] /= nlen; }

                buf[dst++] = wp[0]; buf[dst++] = wp[1]; buf[dst++] = wp[2];
                buf[dst++] = wn[0]; buf[dst++] = wn[1]; buf[dst++] = wn[2];
                buf[dst++] = uv[0]; buf[dst++] = uv[1];
                buf[dst++] = mr;    buf[dst++] = mg;    buf[dst++] = mb;
            }

            if (!nrm_acc) {
                for (size_t v = prim_start; v + 33 <= dst; v += 33) {
                    float e1[3] = { buf[v+11]-buf[v+0], buf[v+12]-buf[v+1], buf[v+13]-buf[v+2] };
                    float e2[3] = { buf[v+22]-buf[v+0], buf[v+23]-buf[v+1], buf[v+24]-buf[v+2] };
                    float fn[3] = {
                        e1[1]*e2[2] - e1[2]*e2[1],
                        e1[2]*e2[0] - e1[0]*e2[2],
                        e1[0]*e2[1] - e1[1]*e2[0]
                    };
                    float fl = sqrtf(fn[0]*fn[0] + fn[1]*fn[1] + fn[2]*fn[2]);
                    if (fl > 1e-6f) { fn[0] /= fl; fn[1] /= fl; fn[2] /= fl; }
                    for (int c = 0; c < 3; ++c) {
                        buf[v + c*11 + 3] = fn[0];
                        buf[v + c*11 + 4] = fn[1];
                        buf[v + c*11 + 5] = fn[2];
                    }
                }
            }
        }
    }

    cgltf_free(data);
    SDL_free(file_data);

    gl_slice_float vslice = { buf, dst };
    gl_slice_uint  islice = { NULL, 0 };
    out = gl_mesh_create(vslice, 11, islice);
    gl_mesh_layout(out, 0, 3, 0);
    gl_mesh_layout(out, 1, 3, 3);
    gl_mesh_layout(out, 2, 2, 6);
    gl_mesh_layout(out, 3, 3, 8);
    free(buf);
    return out;
#else
    fprintf(stderr, "gl_mesh_load Error (%s): Drop cgltf.h into third_party/ for .glb/.gltf support\n", path);
    return out;
#endif
}

static inline gl_texture gl_tex_create_white(void) {
    uint32_t white = 0xFFFFFFFFu;
    gl_slice_uint s = { &white, 1 };
    return gl_tex_create_rgba(s, 1, 1, false);
}

static inline gl_texture gl_tex_load_model(const char* path, bool filter_linear) {
    if (gl_str_ends_with_ci(path, ".glb") || gl_str_ends_with_ci(path, ".gltf")) {
#if defined(GLANG_HAS_CGLTF) && defined(GLANG_HAS_STB_IMAGE)
        size_t file_size = 0;
        void* file_data = SDL_LoadFile(path, &file_size);
        if (file_data && file_size > 0) {
            cgltf_options opts;
            memset(&opts, 0, sizeof(opts));
            cgltf_data* data = NULL;
            if (cgltf_parse(&opts, file_data, file_size, &data) == cgltf_result_success) {
                cgltf_load_buffers(&opts, data, path);
                for (size_t i = 0; i < data->materials_count; ++i) {
                    cgltf_material* mat = &data->materials[i];
                    cgltf_texture* tex = mat->has_pbr_metallic_roughness ? mat->pbr_metallic_roughness.base_color_texture.texture : NULL;
                    if (tex && tex->image) {
                        if (tex->image->buffer_view) {
                            const uint8_t* img_bytes = cgltf_buffer_view_data(tex->image->buffer_view);
                            int img_len = (int)tex->image->buffer_view->size;
                            int w = 0, h = 0, ch = 0;
                            unsigned char* rgba = stbi_load_from_memory(img_bytes, img_len, &w, &h, &ch, 4);
                            if (rgba) {
                                gl_slice_uint s = { (uint32_t*)rgba, (size_t)(w * h) };
                                gl_texture out = gl_tex_create_rgba(s, w, h, filter_linear);
                                stbi_image_free(rgba);
                                cgltf_free(data);
                                SDL_free(file_data);
                                return out;
                            }
                        } else if (tex->image->uri && strncmp(tex->image->uri, "data:", 5) != 0) {
                            char img_path[512];
                            const char* sl1 = strrchr(path, '/');
                            const char* sl2 = strrchr(path, '\\');
                            const char* sl = sl1 ? (sl2 && sl2 > sl1 ? sl2 : sl1) : sl2;
                            if (sl) {
                                size_t dir_len = (size_t)(sl - path + 1);
                                if (dir_len + strlen(tex->image->uri) < sizeof(img_path)) {
                                    memcpy(img_path, path, dir_len);
                                    strcpy(img_path + dir_len, tex->image->uri);
                                    cgltf_free(data);
                                    SDL_free(file_data);
                                    return gl_tex_load(img_path, filter_linear);
                                }
                            }
                        }
                    }
                }
                cgltf_free(data);
            }
            SDL_free(file_data);
        }
#endif
        return gl_tex_create_white();
    }

#ifdef GLANG_HAS_FAST_OBJ
    fastObjMesh* obj = fast_obj_read(path);
    if (obj) {
        char tex_path[512];
        tex_path[0] = '\0';
        for (unsigned int i = 0; i < obj->material_count; i++) {
            unsigned int tex_idx = obj->materials[i].map_Kd;
            if (tex_idx > 0 && tex_idx < obj->texture_count &&
                obj->textures[tex_idx].path && obj->textures[tex_idx].path[0] != '\0') {
                strncpy(tex_path, obj->textures[tex_idx].path, sizeof(tex_path) - 1);
                tex_path[sizeof(tex_path) - 1] = '\0';
                break;
            }
        }
        fast_obj_destroy(obj);
        if (tex_path[0] != '\0') {
            gl_texture loaded = gl_tex_load(tex_path, filter_linear);
            if (loaded.id != 0) {
                return loaded;
            }
        }
    }
#endif
    return gl_tex_create_white();
}

static inline gl_mesh gl_mesh_load(const char* path) {
    if (gl_str_ends_with_ci(path, ".glb") || gl_str_ends_with_ci(path, ".gltf")) {
		return gl_mesh_load_gltf(path);
	}
	return gl_mesh_load_obj(path);
}

#endif // GLANG_SDL_H
