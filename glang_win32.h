#ifndef GLANG_WIN32_H
#define GLANG_WIN32_H

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif

#include <windows.h>
#include <stdint.h>
#include <stdbool.h>
#include <stdlib.h>
#include "glang_runtime.h"

// Automatically link required Windows system libraries on MSVC / Clang-CL
#ifdef _MSC_VER
#pragma comment(lib, "user32.lib")
#pragma comment(lib, "gdi32.lib")
#endif

typedef struct {
    HWND       hwnd;
    HDC        hdc;
    int32_t    width;
    int32_t    height;
    bool       should_close;
    BITMAPINFO bmi;
} gl_win32_context;

// Window event callback: handles close button and Escape key
static LRESULT CALLBACK gl_win32_proc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    gl_win32_context* ctx = (gl_win32_context*)GetWindowLongPtrA(hwnd, GWLP_USERDATA);

    switch (msg) {
        case WM_CLOSE:
        case WM_DESTROY:
            if (ctx) ctx->should_close = true;
            PostQuitMessage(0);
            return 0;

        case WM_KEYDOWN:
            if (wParam == VK_ESCAPE && ctx) {
                ctx->should_close = true;
                PostQuitMessage(0);
                return 0;
            }
            break;
    }
    return DefWindowProcA(hwnd, msg, wParam, lParam);
}

// Maps to G-Lang: extern uint64 win_open(string title, int width, int height);
static inline uint64_t win_open(const char* title, int32_t width, int32_t height) {
    HINSTANCE hInstance = GetModuleHandleA(NULL);
    const char* class_name = "GLangWindowClass";

    WNDCLASSA wc = {0};
    wc.lpfnWndProc   = gl_win32_proc;
    wc.hInstance     = hInstance;
    wc.lpszClassName = class_name;
    wc.hCursor       = LoadCursorA(NULL, IDC_ARROW);
    RegisterClassA(&wc);

    // Adjust window size so the inner client area matches exact width x height
    RECT rect = {0, 0, width, height};
    DWORD style = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX;
    AdjustWindowRect(&rect, style, FALSE);

    gl_win32_context* ctx = (gl_win32_context*)calloc(1, sizeof(gl_win32_context));
    if (!ctx) return 0;

    ctx->width  = width;
    ctx->height = height;

    // Configure 32-bit top-down BGRA bitmap header (matches 0x00RRGGBB on little-endian)
    ctx->bmi.bmiHeader.biSize        = sizeof(BITMAPINFOHEADER);
    ctx->bmi.bmiHeader.biWidth       = width;
    ctx->bmi.bmiHeader.biHeight      = -height; // Negative height = top-down pixel order
    ctx->bmi.bmiHeader.biPlanes      = 1;
    ctx->bmi.bmiHeader.biBitCount    = 32;
    ctx->bmi.bmiHeader.biCompression = BI_RGB;

    ctx->hwnd = CreateWindowExA(
        0, class_name, title, style,
        CW_USEDEFAULT, CW_USEDEFAULT,
        rect.right - rect.left, rect.bottom - rect.top,
        NULL, NULL, hInstance, NULL
    );

    if (!ctx->hwnd) {
        free(ctx);
        return 0;
    }

    SetWindowLongPtrA(ctx->hwnd, GWLP_USERDATA, (LONG_PTR)ctx);
    ctx->hdc = GetDC(ctx->hwnd);
    ShowWindow(ctx->hwnd, SW_SHOW);

    return (uint64_t)(uintptr_t)ctx;
}

// Maps to G-Lang: extern bool win_wait_sync(uint64 window);
static inline bool win_wait_sync(uint64_t window_handle) {
    gl_win32_context* ctx = (gl_win32_context*)(uintptr_t)window_handle;
    if (!ctx || ctx->should_close) return false;

    // Pump Windows OS events so the window stays responsive
    MSG msg;
    while (PeekMessageA(&msg, NULL, 0, 0, PM_REMOVE)) {
        if (msg.message == WM_QUIT) {
            ctx->should_close = true;
            return false;
        }
        TranslateMessage(&msg);
        DispatchMessageA(&msg);
    }

    return !ctx->should_close;
}

// Maps to G-Lang: extern int win_update(uint64 window, link uint[] buffer);
static inline int32_t win_update(uint64_t window_handle, gl_slice_uint buffer) {
    gl_win32_context* ctx = (gl_win32_context*)(uintptr_t)window_handle;
    if (!ctx || ctx->should_close) return -1;

    // Safety check: ensure slice has enough pixels for the window
    size_t expected_pixels = (size_t)ctx->width * (size_t)ctx->height;
    if (buffer.len < expected_pixels || !buffer.data) return -1;

    // Blit the G-Lang Data Stack buffer straight to the Windows 11 window
    StretchDIBits(
        ctx->hdc,
        0, 0, ctx->width, ctx->height,
        0, 0, ctx->width, ctx->height,
        buffer.data,
        &ctx->bmi,
        DIB_RGB_COLORS,
        SRCCOPY
    );

    // Yield briefly (~60 FPS cap) so a software loop doesn't peg 100% CPU
    Sleep(16);
    return 0;
}

#endif // GLANG_WIN32_H
