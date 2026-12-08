#ifndef GLANG_SDL_H
#define GLANG_SDL_H

#include <SDL3/SDL.h>
#include <SDL3/SDL_opengl.h>
#include <stdint.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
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
typedef void   (APIENTRY *PFNGLGENVERTEXARRAYSPROC)(GLsizei, GLuint*);
typedef void   (APIENTRY *PFNGLBINDVERTEXARRAYPROC)(GLuint);
typedef void   (APIENTRY *PFNGLGENBUFFERSPROC)(GLsizei, GLuint*);
typedef void   (APIENTRY *PFNGLBINDBUFFERPROC)(GLenum, GLuint);
typedef void   (APIENTRY *PFNGLBUFFERDATAPROC)(GLenum, GLsizeiptr, const void*, GLenum);
typedef void   (APIENTRY *PFNGLENABLEVERTEXATTRIBARRAYPROC)(GLuint);
typedef void   (APIENTRY *PFNGLVERTEXATTRIBPOINTERPROC)(GLuint, GLint, GLenum, GLboolean, GLsizei, const void*);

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
static PFNGLGENVERTEXARRAYSPROC         glGenVertexArrays;
static PFNGLBINDVERTEXARRAYPROC         glBindVertexArray;
static PFNGLGENBUFFERSPROC              glGenBuffers;
static PFNGLBINDBUFFERPROC              glBindBuffer;
static PFNGLBUFFERDATAPROC              glBufferData;
static PFNGLENABLEVERTEXATTRIBARRAYPROC glEnableVertexAttribArray;
static PFNGLVERTEXATTRIBPOINTERPROC     glVertexAttribPointer;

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
    LOAD_SDL_GL(glGenVertexArrays,         PFNGLGENVERTEXARRAYSPROC);
    LOAD_SDL_GL(glBindVertexArray,         PFNGLBINDVERTEXARRAYPROC);
    LOAD_SDL_GL(glGenBuffers,              PFNGLGENBUFFERSPROC);
    LOAD_SDL_GL(glBindBuffer,              PFNGLBINDBUFFERPROC);
    LOAD_SDL_GL(glBufferData,              PFNGLBUFFERDATAPROC);
    LOAD_SDL_GL(glEnableVertexAttribArray, PFNGLENABLEVERTEXATTRIBARRAYPROC);
    LOAD_SDL_GL(glVertexAttribPointer,     PFNGLVERTEXATTRIBPOINTERPROC);
    #undef LOAD_SDL_GL
}

/* =========================================================================
 * 2. CROSS-PLATFORM SDL3 WINDOW, INPUT & OPENGL CONTEXT
 * ========================================================================= */

typedef struct {
    SDL_Window*   window;
    SDL_GLContext gl_ctx;
    bool          should_close;
    uint64_t      start_ns;
} gl_sdl_app;

static inline uint64_t gl_win_open(const char* title, int32_t width, int32_t height) {
    if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_EVENTS)) {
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

    app->gl_ctx = SDL_GL_CreateContext(app->window);
    SDL_GL_MakeCurrent(app->window, app->gl_ctx);
    SDL_GL_SetSwapInterval(1); // Enable VSync

    gl_sdl_load_procs();
    glViewport(0, 0, width, height);
    app->start_ns = SDL_GetTicksNS();

    return (uint64_t)(uintptr_t)app;
}

static inline bool gl_win_poll(uint64_t handle) {
    gl_sdl_app* app = (gl_sdl_app*)(uintptr_t)handle;
    if (!app || app->should_close) return false;

    SDL_Event ev;
    while (SDL_PollEvent(&ev)) {
        if (ev.type == SDL_EVENT_QUIT) {
            app->should_close = true;
            return false;
        }
        if (ev.type == SDL_EVENT_KEY_DOWN && ev.key.key == SDLK_ESCAPE) {
            app->should_close = true;
            return false;
        }
        if (ev.type == SDL_EVENT_WINDOW_RESIZED) {
            glViewport(0, 0, ev.window.data1, ev.window.data2);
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
    uint64_t now = SDL_GetTicksNS();
    return (float)((double)(now - app->start_ns) / 1e9);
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

#endif // GLANG_SDL_H
