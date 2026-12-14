#ifndef GLANG_MATH_H
#define GLANG_MATH_H

#include "glang_runtime.h"

#ifndef GL_PI
#define GL_PI 3.14159265358979323846f
#endif

/* ============================================================================
 * 1. SCALAR GLSL FUNCTIONS
 * ============================================================================ */

static inline float gl_radians(float deg) { return deg * (GL_PI / 180.0f); }
static inline float gl_degrees(float rad) { return rad * (180.0f / GL_PI); }
static inline float gl_fract_f(float x) { return x - floorf(x); }
static inline float gl_sign_f(float x) { return (x > 0.0f) ? 1.0f : ((x < 0.0f) ? -1.0f : 0.0f); }
static inline float gl_min_f(float a, float b) { return a < b ? a : b; }
static inline float gl_max_f(float a, float b) { return a > b ? a : b; }
static inline float gl_clamp_f(float x, float minVal, float maxVal) {
    return gl_min_f(gl_max_f(x, minVal), maxVal);
}
static inline float gl_mix_f(float x, float y, float a) {
    return x * (1.0f - a) + y * a;
}
static inline float gl_step_f(float edge, float x) {
    return x < edge ? 0.0f : 1.0f;
}
static inline float gl_smoothstep_f(float edge0, float edge1, float x) {
    float t = gl_clamp_f((x - edge0) / (edge1 - edge0), 0.0f, 1.0f);
    return t * t * (3.0f - 2.0f * t);
}

/* ============================================================================
 * 2. VEC2 OVERLOADS & HELPERS
 * ============================================================================ */

static inline vec2 vec2_splat(float s) { return vec2_new(s, s); }
static inline vec2 vec2_make(float x, float y) { return vec2_new(x, y); }
static inline vec2 vec2_mul_v(vec2 a, vec2 b) { return vec2_new(a.x * b.x, a.y * b.y); }
static inline vec2 vec2_div_f(vec2 a, float s) { return vec2_new(a.x / s, a.y / s); }
static inline vec2 vec2_sub_f(vec2 a, float s) { return vec2_new(a.x - s, a.y - s); }
static inline float gl_distance_v2(vec2 a, vec2 b) { return vec2_length(vec2_sub(a, b)); }

static inline vec2 gl_mix_v2(vec2 x, vec2 y, float a) {
    return vec2_new(gl_mix_f(x.x, y.x, a), gl_mix_f(x.y, y.y, a));
}
static inline vec2 gl_clamp_v2(vec2 v, float minVal, float maxVal) {
    return vec2_new(gl_clamp_f(v.x, minVal, maxVal), gl_clamp_f(v.y, minVal, maxVal));
}
static inline vec2 gl_reflect_v2(vec2 I, vec2 N) {
    return vec2_sub(I, vec2_mul(N, 2.0f * vec2_dot(N, I)));
}

/* ============================================================================
 * 3. VEC3 OVERLOADS & HELPERS
 * ============================================================================ */

static inline vec3 vec3_splat(float s) { return vec3_new(s, s, s); }
static inline vec3 vec3_make(float x, float y, float z) { return vec3_new(x, y, z); }
static inline vec3 vec3_from_v2(vec2 xy, float z) { return vec3_new(xy.x, xy.y, z); }
static inline vec3 vec3_mul_v(vec3 a, vec3 b) { return vec3_new(a.x * b.x, a.y * b.y, a.z * b.z); }
static inline vec3 vec3_mul_f(vec3 a, float s) { return vec3_mul(a, s); }
static inline vec3 vec3_div_f(vec3 a, float s) { return vec3_new(a.x / s, a.y / s, a.z / s); }

static inline float gl_dot_v3(vec3 a, vec3 b) { return vec3_dot(a, b); }
static inline vec3 gl_cross_v3(vec3 a, vec3 b) { return vec3_cross(a, b); }
static inline float gl_length_v3(vec3 v) { return vec3_length(v); }
static inline float gl_distance_v3(vec3 a, vec3 b) { return vec3_length(vec3_sub(a, b)); }
static inline vec3 gl_normalize_v3(vec3 v) { return vec3_normalize(v); }

static inline vec3 gl_min_v3(vec3 a, vec3 b) {
    return vec3_new(gl_min_f(a.x, b.x), gl_min_f(a.y, b.y), gl_min_f(a.z, b.z));
}
static inline vec3 gl_max_v3(vec3 a, vec3 b) {
    return vec3_new(gl_max_f(a.x, b.x), gl_max_f(a.y, b.y), gl_max_f(a.z, b.z));
}
static inline vec3 gl_clamp_v3(vec3 v, float minVal, float maxVal) {
    return vec3_new(gl_clamp_f(v.x, minVal, maxVal), gl_clamp_f(v.y, minVal, maxVal), gl_clamp_f(v.z, minVal, maxVal));
}
static inline vec3 gl_mix_v3(vec3 x, vec3 y, float a) {
    return vec3_new(gl_mix_f(x.x, y.x, a), gl_mix_f(x.y, y.y, a), gl_mix_f(x.z, y.z, a));
}
static inline vec3 gl_reflect_v3(vec3 I, vec3 N) {
    return vec3_sub(I, vec3_mul(N, 2.0f * vec3_dot(N, I)));
}
static inline vec3 gl_refract_v3(vec3 I, vec3 N, float eta) {
    float ndoti = vec3_dot(N, I);
    float k = 1.0f - eta * eta * (1.0f - ndoti * ndoti);
    if (k < 0.0f) return vec3_new(0.0f, 0.0f, 0.0f);
    return vec3_sub(vec3_mul(I, eta), vec3_mul(N, eta * ndoti + sqrtf(k)));
}

/* ============================================================================
 * 4. VEC4 OVERLOADS & HELPERS
 * ============================================================================ */

static inline vec4 vec4_splat(float s) { return vec4_new(s, s, s, s); }
static inline vec4 vec4_make(float x, float y, float z, float w) { return vec4_new(x, y, z, w); }
static inline vec4 vec4_from_v3(vec3 xyz, float w) { return vec4_new(xyz.x, xyz.y, xyz.z, w); }
static inline vec4 vec4_add(vec4 a, vec4 b) { return vec4_new(a.x + b.x, a.y + b.y, a.z + b.z, a.w + b.w); }
static inline vec4 vec4_sub(vec4 a, vec4 b) { return vec4_new(a.x - b.x, a.y - b.y, a.z - b.z, a.w - b.w); }
static inline vec4 vec4_mul_f(vec4 a, float s) { return vec4_new(a.x * s, a.y * s, a.z * s, a.w * s); }
static inline float gl_dot_v4(vec4 a, vec4 b) { return a.x * b.x + a.y * b.y + a.z * b.z + a.w * b.w; }
static inline vec4 gl_mix_v4(vec4 x, vec4 y, float a) {
    return vec4_new(gl_mix_f(x.x, y.x, a), gl_mix_f(x.y, y.y, a), gl_mix_f(x.z, y.z, a), gl_mix_f(x.w, y.w, a));
}

/* ============================================================================
 * 5. MAT4 TRANSFORMS & LINEAR ALGEBRA (COLUMN-MAJOR)
 * ============================================================================ */

static inline vec4 mat4_mul_v4(const mat4* m, vec4 v) {
    return vec4_new(
        m->m[0]*v.x + m->m[4]*v.y + m->m[8]*v.z  + m->m[12]*v.w,
        m->m[1]*v.x + m->m[5]*v.y + m->m[9]*v.z  + m->m[13]*v.w,
        m->m[2]*v.x + m->m[6]*v.y + m->m[10]*v.z + m->m[14]*v.w,
        m->m[3]*v.x + m->m[7]*v.y + m->m[11]*v.z + m->m[15]*v.w
    );
}

static inline mat4 mat4_translate(vec3 t) {
    mat4 r = mat4_identity();
    r.m[12] = t.x; r.m[13] = t.y; r.m[14] = t.z;
    return r;
}

static inline mat4 mat4_scale(vec3 s) {
    mat4 r = mat4_identity();
    r.m[0] = s.x; r.m[5] = s.y; r.m[10] = s.z;
    return r;
}

static inline mat4 mat4_rotate(float angle_rad, vec3 axis) {
    vec3 a = vec3_normalize(axis);
    float c = cosf(angle_rad), s = sinf(angle_rad), omc = 1.0f - c;
    mat4 r = mat4_identity();
    r.m[0] = a.x*a.x*omc + c;     r.m[4] = a.x*a.y*omc - a.z*s; r.m[8]  = a.x*a.z*omc + a.y*s;
    r.m[1] = a.y*a.x*omc + a.z*s; r.m[5] = a.y*a.y*omc + c;     r.m[9]  = a.y*a.z*omc - a.x*s;
    r.m[2] = a.z*a.x*omc - a.y*s; r.m[6] = a.z*a.y*omc + a.x*s; r.m[10] = a.z*a.z*omc + c;
    return r;
}

static inline mat4 mat4_perspective(float fov_rad, float aspect, float znear, float zfar) {
    mat4 r;
    memset(r.m, 0, sizeof(r.m));
    float f = 1.0f / tanf(fov_rad * 0.5f);
    r.m[0]  = f / aspect;
    r.m[5]  = f;
    r.m[10] = (zfar + znear) / (znear - zfar);
    r.m[11] = -1.0f;
    r.m[14] = (2.0f * zfar * znear) / (znear - zfar);
    return r;
}

static inline mat4 mat4_ortho(float left, float right, float bottom, float top, float znear, float zfar) {
    mat4 r = mat4_identity();
    r.m[0]  = 2.0f / (right - left);
    r.m[5]  = 2.0f / (top - bottom);
    r.m[10] = -2.0f / (zfar - znear);
    r.m[12] = -(right + left) / (right - left);
    r.m[13] = -(top + bottom) / (top - bottom);
    r.m[14] = -(zfar + znear) / (zfar - znear);
    return r;
}

static inline mat4 mat4_lookAt(vec3 eye, vec3 center, vec3 up) {
    vec3 f = vec3_normalize(vec3_sub(center, eye));
    vec3 s = vec3_normalize(vec3_cross(f, up));
    vec3 u = vec3_cross(s, f);
    mat4 r = mat4_identity();
    r.m[0] = s.x; r.m[4] = s.y; r.m[8]  = s.z;  r.m[12] = -vec3_dot(s, eye);
    r.m[1] = u.x; r.m[5] = u.y; r.m[9]  = u.z;  r.m[13] = -vec3_dot(u, eye);
    r.m[2] = -f.x; r.m[6] = -f.y; r.m[10] = -f.z; r.m[14] = vec3_dot(f, eye);
    return r;
}

static inline mat4 mat4_transpose(const mat4* m) {
    mat4 r;
    for (int c = 0; c < 4; ++c)
        for (int row = 0; row < 4; ++row)
            r.m[c * 4 + row] = m->m[row * 4 + c];
    return r;
}

static inline mat4 mat4_inverse(const mat4* src) {
    const float* m = src->m;
    float inv[16], det;
    inv[0]  =  m[5]*m[10]*m[15] - m[5]*m[11]*m[14] - m[9]*m[6]*m[15] + m[9]*m[7]*m[14] + m[13]*m[6]*m[11] - m[13]*m[7]*m[10];
    inv[4]  = -m[4]*m[10]*m[15] + m[4]*m[11]*m[14] + m[8]*m[6]*m[15] - m[8]*m[7]*m[14] - m[12]*m[6]*m[11] + m[12]*m[7]*m[10];
    inv[8]  =  m[4]*m[9]*m[15]  - m[4]*m[11]*m[13] - m[8]*m[5]*m[15] + m[8]*m[7]*m[13] + m[12]*m[5]*m[11] - m[12]*m[7]*m[9];
    inv[12] = -m[4]*m[9]*m[14]  + m[4]*m[10]*m[13] + m[8]*m[5]*m[14] - m[8]*m[6]*m[13] - m[12]*m[5]*m[10] + m[12]*m[6]*m[9];
    inv[1]  = -m[1]*m[10]*m[15] + m[1]*m[11]*m[14] + m[9]*m[2]*m[15] - m[9]*m[3]*m[14] - m[13]*m[2]*m[11] + m[13]*m[3]*m[10];
    inv[5]  =  m[0]*m[10]*m[15] - m[0]*m[11]*m[14] - m[8]*m[2]*m[15] + m[8]*m[3]*m[14] + m[12]*m[2]*m[11] - m[12]*m[3]*m[10];
    inv[9]  = -m[0]*m[9]*m[15]  + m[0]*m[11]*m[13] + m[8]*m[1]*m[15] - m[8]*m[3]*m[13] - m[12]*m[1]*m[11] + m[12]*m[3]*m[9];
    inv[13] =  m[0]*m[9]*m[14]  - m[0]*m[10]*m[13] - m[8]*m[1]*m[14] + m[8]*m[2]*m[13] + m[12]*m[1]*m[10] - m[12]*m[2]*m[9];
    inv[2]  =  m[1]*m[6]*m[15]  - m[1]*m[7]*m[14]  - m[5]*m[2]*m[15] + m[5]*m[3]*m[14] + m[13]*m[2]*m[7]  - m[13]*m[3]*m[6];
    inv[6]  = -m[0]*m[6]*m[15]  + m[0]*m[7]*m[14]  + m[4]*m[2]*m[15] - m[4]*m[3]*m[14] - m[12]*m[2]*m[7]  + m[12]*m[3]*m[6];
    inv[10] =  m[0]*m[5]*m[15]  - m[0]*m[7]*m[13]  - m[4]*m[1]*m[15] + m[4]*m[3]*m[13] + m[12]*m[1]*m[7]  - m[12]*m[3]*m[5];
    inv[14] = -m[0]*m[5]*m[14]  + m[0]*m[6]*m[13]  + m[4]*m[1]*m[14] - m[4]*m[2]*m[13] - m[12]*m[1]*m[6]  + m[12]*m[2]*m[5];
    inv[3]  = -m[1]*m[6]*m[11]  + m[1]*m[7]*m[10]  + m[5]*m[2]*m[11] - m[5]*m[3]*m[10] - m[9]*m[2]*m[7]   + m[9]*m[3]*m[6];
    inv[7]  =  m[0]*m[6]*m[11]  - m[0]*m[7]*m[10]  - m[4]*m[2]*m[11] + m[4]*m[3]*m[10] + m[8]*m[2]*m[7]   - m[8]*m[3]*m[6];
    inv[11] = -m[0]*m[5]*m[11]  + m[0]*m[7]*m[9]   + m[4]*m[1]*m[11] - m[4]*m[3]*m[9]  - m[8]*m[1]*m[7]   + m[8]*m[3]*m[5];
    inv[15] =  m[0]*m[5]*m[10]  - m[0]*m[6]*m[9]   - m[4]*m[1]*m[10] + m[4]*m[2]*m[9]  + m[8]*m[1]*m[6]   - m[8]*m[2]*m[5];

    det = m[0]*inv[0] + m[1]*inv[4] + m[2]*inv[8] + m[3]*inv[12];
    mat4 r;
    if (fabsf(det) < 1e-8f) return mat4_identity();
    float inv_det = 1.0f / det;
    for (int i = 0; i < 16; ++i) r.m[i] = inv[i] * inv_det;
    return r;
}

#endif /* GLANG_MATH_H */
