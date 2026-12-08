#ifndef GLANG_RUNTIME_H
#define GLANG_RUNTIME_H

#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>
#include <math.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>

#ifdef _WIN32
    #define WIN32_LEAN_AND_MEAN
    #include <windows.h>
#else
    #include <sys/mman.h>
#endif

/* =========================================================================
 * 1. COMPILER-MANAGED DATA STACK (Goose-Style Virtual Arena)
 * ========================================================================= */

typedef struct {
    uint8_t* base;
    size_t   offset;
    size_t   reserved;
} gl_data_stack;

// Global thread-local or main Data Stack
static gl_data_stack gl_global_stack = {0};

static inline void gl_stack_init(size_t reserve_bytes) {
    if (gl_global_stack.base != NULL) return;
    gl_global_stack.reserved = reserve_bytes;
    gl_global_stack.offset   = 0;

#ifdef _WIN32
    // Reserve virtual address space and commit on demand (Windows 11)
    gl_global_stack.base = (uint8_t*)VirtualAlloc(
        NULL, reserve_bytes, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE
    );
#else
    // POSIX virtual memory (macOS / Linux)
    gl_global_stack.base = (uint8_t*)mmap(
        NULL, reserve_bytes, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0
    );
    if (gl_global_stack.base == MAP_FAILED) gl_global_stack.base = NULL;
#endif

    if (!gl_global_stack.base) {
        fprintf(stderr, "G-Lang Fatal: Failed to reserve Data Stack memory.\n");
        exit(1);
    }
}

static inline void gl_stack_shutdown(void) {
    if (!gl_global_stack.base) return;
#ifdef _WIN32
    VirtualFree(gl_global_stack.base, 0, MEM_RELEASE);
#else
    munmap(gl_global_stack.base, gl_global_stack.reserved);
#endif
    gl_global_stack.base = NULL;
}

// Save current stack offset when entering a lexical scope
static inline size_t gl_stack_save(void) {
    return gl_global_stack.offset;
}

// Reset stack pointer in 1 instruction when exiting a lexical scope
static inline void gl_stack_restore(size_t saved_offset) {
    gl_global_stack.offset = saved_offset;
}

// Allocate zero-initialized, 16-byte aligned memory on the Data Stack
static inline void* gl_stack_alloc(size_t bytes) {
    // Align to 16 bytes for SIMD safety
    size_t aligned_offset = (gl_global_stack.offset + 15) & ~(size_t)15;
    if (aligned_offset + bytes > gl_global_stack.reserved) {
        fprintf(stderr, "G-Lang Fatal: Data Stack overflow!\n");
        exit(1);
    }
    void* ptr = gl_global_stack.base + aligned_offset;
    memset(ptr, 0, bytes); // Rule 4: Zero-initialization by default
    gl_global_stack.offset = aligned_offset + bytes;
    return ptr;
}

// Generic Slice macro for 'link T[]' parameters
#define GL_SLICE_TYPE(T, Name) \
    typedef struct {           \
        T* restrict data;      \
        size_t len;            \
    } Name

GL_SLICE_TYPE(uint32_t, gl_slice_uint);
GL_SLICE_TYPE(int32_t,  gl_slice_int);
GL_SLICE_TYPE(float,    gl_slice_float);
GL_SLICE_TYPE(const char*, gl_slice_string);

/* =========================================================================
 * 2. GLSL VECTOR & MATRIX TYPES
 * ========================================================================= */

typedef struct { float x, y; }          vec2;
typedef struct { float x, y, z; }       vec3;
typedef struct { float x, y, z, w; }    vec4;

typedef struct { int32_t x, y; }        ivec2;
typedef struct { int32_t x, y, z; }     ivec3;
typedef struct { uint32_t x, y, z; }    uvec3;

// Column-major 4x4 matrix matching OpenGL / GLSL std140 layout
typedef struct { float m[16]; }         mat4;

/* =========================================================================
 * 3. GLSL CONSTRUCTORS & BASIC ARITHMETIC
 * ========================================================================= */

static inline vec2 vec2_make(float x, float y)                   { return (vec2){x, y}; }
static inline vec2 vec2_splat(float s)                           { return (vec2){s, s}; }
static inline vec3 vec3_make(float x, float y, float z)          { return (vec3){x, y, z}; }
static inline vec3 vec3_splat(float s)                           { return (vec3){s, s, s}; }
static inline vec3 vec3_from_v2(vec2 xy, float z)                { return (vec3){xy.x, xy.y, z}; }
static inline vec4 vec4_make(float x, float y, float z, float w) { return (vec4){x, y, z, w}; }
static inline vec4 vec4_from_v3(vec3 xyz, float w)               { return (vec4){xyz.x, xyz.y, xyz.z, w}; }

static inline uvec3 uvec3_from_v3(vec3 v) {
    return (uvec3){ (uint32_t)v.x, (uint32_t)v.y, (uint32_t)v.z };
}

// vec2 ops
static inline vec2 vec2_add(vec2 a, vec2 b)    { return (vec2){a.x + b.x, a.y + b.y}; }
static inline vec2 vec2_sub(vec2 a, vec2 b)    { return (vec2){a.x - b.x, a.y - b.y}; }
static inline vec2 vec2_sub_f(vec2 a, float s) { return (vec2){a.x - s, a.y - s}; }
static inline vec2 vec2_mul_f(vec2 a, float s) { return (vec2){a.x * s, a.y * s}; }

// vec3 ops
static inline vec3 vec3_add(vec3 a, vec3 b)    { return (vec3){a.x + b.x, a.y + b.y, a.z + b.z}; }
static inline vec3 vec3_sub(vec3 a, vec3 b)    { return (vec3){a.x - b.x, a.y - b.y, a.z - b.z}; }
static inline vec3 vec3_mul(vec3 a, vec3 b)    { return (vec3){a.x * b.x, a.y * b.y, a.z * b.z}; }
static inline vec3 vec3_mul_f(vec3 a, float s) { return (vec3){a.x * s, a.y * s, a.z * s}; }
static inline vec3 vec3_div_f(vec3 a, float s) { float inv = 1.0f / s; return (vec3){a.x * inv, a.y * inv, a.z * inv}; }

/* =========================================================================
 * 4. GLSL BUILT-IN FUNCTIONS
 * ========================================================================= */

static inline float gl_clamp_f(float x, float minVal, float maxVal) {
    return x < minVal ? minVal : (x > maxVal ? maxVal : x);
}

static inline vec3 gl_clamp_v3(vec3 v, float minVal, float maxVal) {
    return (vec3){
        gl_clamp_f(v.x, minVal, maxVal),
        gl_clamp_f(v.y, minVal, maxVal),
        gl_clamp_f(v.z, minVal, maxVal)
    };
}

static inline float gl_mix_f(float x, float y, float a) {
    return x * (1.0f - a) + y * a;
}

static inline vec3 gl_mix_v3(vec3 x, vec3 y, float a) {
    return vec3_add(vec3_mul_f(x, 1.0f - a), vec3_mul_f(y, a));
}

static inline float gl_dot_v3(vec3 a, vec3 b) {
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

static inline vec3 gl_cross(vec3 a, vec3 b) {
    return (vec3){
        a.y * b.z - a.z * b.y,
        a.z * b.x - a.x * b.z,
        a.x * b.y - a.y * b.x
    };
}

static inline float gl_length_v3(vec3 v) {
    return sqrtf(gl_dot_v3(v, v));
}

static inline vec3 gl_normalize_v3(vec3 v) {
    float len = gl_length_v3(v);
    return len > 0.0f ? vec3_div_f(v, len) : (vec3){0.0f, 0.0f, 0.0f};
}

/* =========================================================================
 * 5. MATRIX OPERATIONS (mat4)
 * ========================================================================= */

static inline mat4 mat4_identity(void) {
    mat4 res = {0};
    res.m[0] = 1.0f; res.m[5] = 1.0f; res.m[10] = 1.0f; res.m[15] = 1.0f;
    return res;
}

static inline vec4 mat4_mul_v4(const mat4* restrict mat, vec4 v) {
    return (vec4){
        mat->m[0]*v.x + mat->m[4]*v.y + mat->m[8]*v.z  + mat->m[12]*v.w,
        mat->m[1]*v.x + mat->m[5]*v.y + mat->m[9]*v.z  + mat->m[13]*v.w,
        mat->m[2]*v.x + mat->m[6]*v.y + mat->m[10]*v.z + mat->m[14]*v.w,
        mat->m[3]*v.x + mat->m[7]*v.y + mat->m[11]*v.z + mat->m[15]*v.w
    };
}

static inline mat4 mat4_mul(const mat4* restrict a, const mat4* restrict b) {
    mat4 res = {0};
    for (int col = 0; col < 4; col++) {
        for (int row = 0; row < 4; row++) {
            res.m[col * 4 + row] =
                a->m[0 * 4 + row] * b->m[col * 4 + 0] +
                a->m[1 * 4 + row] * b->m[col * 4 + 1] +
                a->m[2 * 4 + row] * b->m[col * 4 + 2] +
                a->m[3 * 4 + row] * b->m[col * 4 + 3];
        }
    }
    return res;
}

#endif // GLANG_RUNTIME_H
