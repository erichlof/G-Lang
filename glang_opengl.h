#ifndef GLANG_OPENGL_H
#define GLANG_OPENGL_H

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif

#include <windows.h>
#include <GL/gl.h>
#include <stdint.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include "glang_runtime.h"

#ifdef _MSC_VER
#pragma comment(lib, "opengl32.lib")
#pragma comment(lib, "gdi32.lib")
#pragma comment(lib, "user32.lib")
#endif

/* =========================================================================
 * 1. OPENGL 3.3 CONSTANTS & FUNCTION POINTER TYPEDEFS
 * ========================================================================= */

#define GL_ARRAY_BUFFER                   0x8892
#define GL_STATIC_DRAW                    0x88E4
#define GL_FRAGMENT_SHADER                0x8B30
#define GL_VERTEX_SHADER                  0x8B31
#define GL_COMPILE_STATUS                 0x8B81
#define GL_LINK_STATUS                    0x8B82
#define WGL_CONTEXT_MAJOR_VERSION_ARB     0x2091
#define WGL_CONTEXT_MINOR_VERSION_ARB     0x2092
#define WGL_CONTEXT_PROFILE_MASK_ARB      0x9126
#define WGL_CONTEXT_CORE_PROFILE_BIT_ARB  0x00000001

typedef char GLchar;
typedef ptrdiff_t GLsizeiptr;

typedef HGLRC (WINAPI *PFNWGLCREATECONTEXTATTRIBSARBPROC)(HDC, HGLRC, const int*);
typedef GLuint (APIENTRY *PFNGLCREATESHADERPROC)(GLenum);
typedef void   (APIENTRY *PFNGLSHADERSOURCEPROC)(GLuint, GLsizei, const GLchar* const*, const GLint*);
typedef void   (APIENTRY *PFNGLCOMPILESHADERPROC)(GLuint);
typedef void   (APIENTRY *PFNGLGETSHADERIVPROC)(GLuint, GLenum, GLint*);
typedef void   (APIENTRY *PFNGLGETSHADERINFOLOGPROC)(GLuint, GLsizei, GLsizei*, GLchar*);
typedef GLuint (APIENTRY *PFNGLCREATEPROGRAMPROC)(void);
typedef void   (APIENTRY *PFNGLATTACHSHADERPROC)(GLuint, GLuint);
typedef void   (APIENTRY *PFNGLLINKPROGRAMPROC)(GLuint);
typedef void   (APIENTRY *PFNGLGETPROGRAMIVPROC)(GLuint, GLenum, GLint*);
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
static PFNGLGETPROGRAMIVPROC            glGetProgramiv;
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

static inline void gl_load_extensions(void) {
    #define LOAD_GL(fn, type) fn = (type)wglGetProcAddress(#fn)
    LOAD_GL(glCreateShader,            PFNGLCREATESHADERPROC);
    LOAD_GL(glShaderSource,            PFNGLSHADERSOURCEPROC);
    LOAD_GL(glCompileShader,           PFNGLCOMPILESHADERPROC);
    LOAD_GL(glGetShaderiv,             PFNGLGETSHADERIVPROC);
    LOAD_GL(glGetShaderInfoLog,        PFNGLGETSHADERINFOLOGPROC);
    LOAD_GL(glCreateProgram,           PFNGLCREATEPROGRAMPROC);
    LOAD_GL(glAttachShader,            PFNGLATTACHSHADERPROC);
    LOAD_GL(glLinkProgram,             PFNGLLINKPROGRAMPROC);
    LOAD_GL(glGetProgramiv,            PFNGLGETPROGRAMIVPROC);
    LOAD_GL(glUseProgram,              PFNGLUSEPROGRAMPROC);
    LOAD_GL(glDeleteShader,            PFNGLDELETESHADERPROC);
    LOAD_GL(glGetUniformLocation,      PFNGLGETUNIFORMLOCATIONPROC);
    LOAD_GL(glUniform1f,               PFNGLUNIFORM1FPROC);
    LOAD_GL(glUniform3f,               PFNGLUNIFORM3FPROC);
    LOAD_GL(glGenVertexArrays,         PFNGLGENVERTEXARRAYSPROC);
    LOAD_GL(glBindVertexArray,         PFNGLBINDVERTEXARRAYPROC);
    LOAD_GL(glGenBuffers,              PFNGLGENBUFFERSPROC);
    LOAD_GL(glBindBuffer,              PFNGLBINDBUFFERPROC);
    LOAD_GL(glBufferData,              PFNGLBUFFERDATAPROC);
    LOAD_GL(glEnableVertexAttribArray, PFNGLENABLEVERTEXATTRIBARRAYPROC);
    LOAD_GL(glVertexAttribPointer,     PFNGLVERTEXATTRIBPOINTERPROC);
    #undef LOAD_GL
}

/* =========================================================================
 * 2. WINDOW & OPENGL 3.3 CONTEXT MANAGEMENT
 * ========================================================================= */

typedef struct {
    HWND     hwnd;
    HDC      hdc;
    HGLRC    hglrc;
    bool     should_close;
    uint64_t start_ticks;
    uint64_t freq;
} gl_gpu_window;

static LRESULT CALLBACK gl_gpu_proc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    gl_gpu_window* w = (gl_gpu_window*)GetWindowLongPtrA(hwnd, GWLP_USERDATA);
    if (msg == WM_CLOSE || msg == WM_DESTROY || (msg == WM_KEYDOWN && wParam == VK_ESCAPE)) {
        if (w) w->should_close = true;
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcA(hwnd, msg, wParam, lParam);
}

static inline uint64_t gl_win_open(const char* title, int32_t width, int32_t height) {
    HINSTANCE hInst = GetModuleHandleA(NULL);
    WNDCLASSA wc = {0};
    wc.style         = CS_OWNDC;
    wc.lpfnWndProc   = gl_gpu_proc;
    wc.hInstance     = hInst;
    wc.lpszClassName = "GLangOpenGLWindow";
    wc.hCursor       = LoadCursorA(NULL, IDC_ARROW);
    RegisterClassA(&wc);

    RECT r = {0, 0, width, height};
    DWORD style = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX;
    AdjustWindowRect(&r, style, FALSE);

    gl_gpu_window* w = (gl_gpu_window*)calloc(1, sizeof(gl_gpu_window));
    w->hwnd = CreateWindowExA(0, wc.lpszClassName, title, style,
                              CW_USEDEFAULT, CW_USEDEFAULT,
                              r.right - r.left, r.bottom - r.top,
                              NULL, NULL, hInst, NULL);
    SetWindowLongPtrA(w->hwnd, GWLP_USERDATA, (LONG_PTR)w);
    w->hdc = GetDC(w->hwnd);

    PIXELFORMATDESCRIPTOR pfd = { sizeof(pfd), 1 };
    pfd.dwFlags    = PFD_DRAW_TO_WINDOW | PFD_SUPPORT_OPENGL | PFD_DOUBLEBUFFER;
    pfd.iPixelType = PFD_TYPE_RGBA;
    pfd.cColorBits = 32;
    pfd.cDepthBits = 24;
    int pf = ChoosePixelFormat(w->hdc, &pfd);
    SetPixelFormat(w->hdc, pf, &pfd);

    // Bootstrap legacy context first, then upgrade to OpenGL 3.3 Core Profile
    HGLRC temp_rc = wglCreateContext(w->hdc);
    wglMakeCurrent(w->hdc, temp_rc);

    PFNWGLCREATECONTEXTATTRIBSARBPROC wglCreateContextAttribsARB =
        (PFNWGLCREATECONTEXTATTRIBSARBPROC)wglGetProcAddress("wglCreateContextAttribsARB");

    int attribs[] = {
        WGL_CONTEXT_MAJOR_VERSION_ARB, 3,
        WGL_CONTEXT_MINOR_VERSION_ARB, 3,
        WGL_CONTEXT_PROFILE_MASK_ARB,  WGL_CONTEXT_CORE_PROFILE_BIT_ARB,
        0
    };
    w->hglrc = wglCreateContextAttribsARB(w->hdc, 0, attribs);
    wglMakeCurrent(NULL, NULL);
    wglDeleteContext(temp_rc);
    wglMakeCurrent(w->hdc, w->hglrc);

    gl_load_extensions();
    glViewport(0, 0, width, height);

    LARGE_INTEGER f, t;
    QueryPerformanceFrequency(&f);
    QueryPerformanceCounter(&t);
    w->freq = (uint64_t)f.QuadPart;
    w->start_ticks = (uint64_t)t.QuadPart;

    ShowWindow(w->hwnd, SW_SHOW);
    return (uint64_t)(uintptr_t)w;
}

static inline bool gl_win_poll(uint64_t handle) {
    gl_gpu_window* w = (gl_gpu_window*)(uintptr_t)handle;
    if (!w || w->should_close) return false;
    MSG msg;
    while (PeekMessageA(&msg, NULL, 0, 0, PM_REMOVE)) {
        if (msg.message == WM_QUIT) { w->should_close = true; return false; }
        TranslateMessage(&msg);
        DispatchMessageA(&msg);
    }
    return !w->should_close;
}

static inline void gl_win_swap(uint64_t handle) {
    gl_gpu_window* w = (gl_gpu_window*)(uintptr_t)handle;
    if (w) SwapBuffers(w->hdc);
}

static inline float gl_get_time(uint64_t handle) {
    gl_gpu_window* w = (gl_gpu_window*)(uintptr_t)handle;
    LARGE_INTEGER now;
    QueryPerformanceCounter(&now);
    return (float)((double)((uint64_t)now.QuadPart - w->start_ticks) / (double)w->freq);
}

static inline void gl_clear(vec3 color) {
    glClearColor(color.x, color.y, color.z, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);
}

/* =========================================================================
 * 3. SHADER COMPILATION, UNIFORMS & TRIANGLE GEOMETRY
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

// Uploads a 3-vertex RGB triangle onto the GPU and draws it
static inline void gl_draw_demo_triangle(void) {
    static GLuint vao = 0;
    if (vao == 0) {
        float verts[] = {
            // Position (x, y, z)    Color (r, g, b)
            0.0f,  0.6f, 0.0f,      1.0f, 0.2f, 0.3f, // Top (Red-Pink)
            -0.6f, -0.5f, 0.0f,      0.2f, 1.0f, 0.4f, // Bottom-Left (Green)
            0.6f, -0.5f, 0.0f,      0.2f, 0.4f, 1.0f  // Bottom-Right (Blue)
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

#endif // GLANG_OPENGL_H