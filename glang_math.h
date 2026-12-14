#ifndef GLANG_MATH_H
#define GLANG_MATH_H

#include "glang_runtime.h"

#ifndef GL_PI
#define GL_PI 3.14159265358979323846f
#endif

/* ============================================================================
 * 1. SCALAR GLSL FUNCTIONS (FLOAT, INT, UINT)
 * ============================================================================ */

static inline float gl_radians(float deg) { return deg * (GL_PI / 180.0f); }
static inline float gl_degrees(float rad) { return rad * (180.0f / GL_PI); }
static inline float gl_fract_f(float x) { return x - floorf(x); }
static inline float gl_sign_f(float x) { return (x > 0.0f) ? 1.0f : ((x < 0.0f) ? -1.0f : 0.0f); }
static inline float gl_mod_f(float x, float y) { return x - y * floorf(x / y); }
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

/* Standard C math wrappers with GLSL naming */
static inline float gl_abs_f(float x) { return fabsf(x); }
static inline float gl_floor_f(float x) { return floorf(x); }
static inline float gl_ceil_f(float x) { return ceilf(x); }
static inline float gl_round_f(float x) { return roundf(x); }
static inline float gl_trunc_f(float x) { return truncf(x); }
static inline float gl_sqrt_f(float x) { return sqrtf(x); }
static inline float gl_inversesqrt_f(float x) { return 1.0f / sqrtf(x); }
static inline float gl_pow_f(float x, float y) { return powf(x, y); }
static inline float gl_exp_f(float x) { return expf(x); }
static inline float gl_exp2_f(float x) { return exp2f(x); }
static inline float gl_log_f(float x) { return logf(x); }
static inline float gl_log2_f(float x) { return log2f(x); }
static inline float gl_sin_f(float x) { return sinf(x); }
static inline float gl_cos_f(float x) { return cosf(x); }
static inline float gl_tan_f(float x) { return tanf(x); }
static inline float gl_asin_f(float x) { return asinf(x); }
static inline float gl_acos_f(float x) { return acosf(x); }
static inline float gl_atan_f(float y_over_x) { return atanf(y_over_x); }
static inline float gl_atan2_f(float y, float x) { return atan2f(y, x); }

/* Scalar Int & Uint Helpers */
static inline int32_t gl_abs_i(int32_t x) { return x < 0 ? -x : x; }
static inline int32_t gl_sign_i(int32_t x) { return (x > 0) ? 1 : ((x < 0) ? -1 : 0); }
static inline int32_t gl_min_i(int32_t a, int32_t b) { return a < b ? a : b; }
static inline int32_t gl_max_i(int32_t a, int32_t b) { return a > b ? a : b; }
static inline int32_t gl_clamp_i(int32_t x, int32_t minVal, int32_t maxVal) {
	return gl_min_i(gl_max_i(x, minVal), maxVal);
}

static inline uint32_t gl_min_u(uint32_t a, uint32_t b) { return a < b ? a : b; }
static inline uint32_t gl_max_u(uint32_t a, uint32_t b) { return a > b ? a : b; }
static inline uint32_t gl_clamp_u(uint32_t x, uint32_t minVal, uint32_t maxVal) {
	return gl_min_u(gl_max_u(x, minVal), maxVal);
}

/* ============================================================================
 * 2. VEC2 OVERLOADS & ARITHMETIC
 * ============================================================================ */

static inline vec2 vec2_splat(float s) { return vec2_new(s, s); }
static inline vec2 vec2_make(float x, float y) { return vec2_new(x, y); }
static inline vec2 vec2_neg(vec2 v) { return vec2_new(-v.x, -v.y); }

static inline vec2 vec2_add_f(vec2 a, float s) { return vec2_new(a.x + s, a.y + s); }
static inline vec2 f_add_vec2(float s, vec2 b) { return vec2_new(s + b.x, s + b.y); }
static inline vec2 vec2_sub_f(vec2 a, float s) { return vec2_new(a.x - s, a.y - s); }
static inline vec2 f_sub_vec2(float s, vec2 b) { return vec2_new(s - b.x, s - b.y); }
static inline vec2 vec2_mul_v(vec2 a, vec2 b) { return vec2_new(a.x * b.x, a.y * b.y); }
static inline vec2 vec2_mul_f(vec2 a, float s) { return vec2_new(a.x * s, a.y * s); }
static inline vec2 f_mul_vec2(float s, vec2 b) { return vec2_new(s * b.x, s * b.y); }
static inline vec2 vec2_div_v(vec2 a, vec2 b) { return vec2_new(a.x / b.x, a.y / b.y); }
static inline vec2 vec2_div_f(vec2 a, float s) { return vec2_new(a.x / s, a.y / s); }
static inline vec2 f_div_vec2(float s, vec2 b) { return vec2_new(s / b.x, s / b.y); }

static inline float gl_dot_v2(vec2 a, vec2 b) { return vec2_dot(a, b); }
static inline float gl_length_v2(vec2 v) { return vec2_length(v); }
static inline float gl_distance_v2(vec2 a, vec2 b) { return vec2_length(vec2_sub(a, b)); }
static inline vec2 gl_normalize_v2(vec2 v) { return vec2_normalize(v); }

static inline vec2 gl_faceforward_v2(vec2 N, vec2 I, vec2 Nref) {
	return vec2_dot(Nref, I) < 0.0f ? N : vec2_neg(N);
}
static inline vec2 gl_reflect_v2(vec2 I, vec2 N) {
	return vec2_sub(I, vec2_mul(N, 2.0f * vec2_dot(N, I)));
}
static inline vec2 gl_refract_v2(vec2 I, vec2 N, float eta) {
	float ndoti = vec2_dot(N, I);
	float k = 1.0f - eta * eta * (1.0f - ndoti * ndoti);
	if (k < 0.0f) return vec2_new(0.0f, 0.0f);
	return vec2_sub(vec2_mul(I, eta), vec2_mul(N, eta * ndoti + sqrtf(k)));
}

static inline vec2 gl_min_v2(vec2 a, vec2 b) { return vec2_new(gl_min_f(a.x, b.x), gl_min_f(a.y, b.y)); }
static inline vec2 gl_min_v2_f(vec2 a, float s) { return vec2_new(gl_min_f(a.x, s), gl_min_f(a.y, s)); }
static inline vec2 gl_max_v2(vec2 a, vec2 b) { return vec2_new(gl_max_f(a.x, b.x), gl_max_f(a.y, b.y)); }
static inline vec2 gl_max_v2_f(vec2 a, float s) { return vec2_new(gl_max_f(a.x, s), gl_max_f(a.y, s)); }
static inline vec2 gl_clamp_v2(vec2 v, float minVal, float maxVal) {
	return vec2_new(gl_clamp_f(v.x, minVal, maxVal), gl_clamp_f(v.y, minVal, maxVal));
}
static inline vec2 gl_clamp_v2_v(vec2 v, vec2 minVal, vec2 maxVal) {
	return vec2_new(gl_clamp_f(v.x, minVal.x, maxVal.x), gl_clamp_f(v.y, minVal.y, maxVal.y));
}
static inline vec2 gl_mix_v2(vec2 x, vec2 y, float a) {
	return vec2_new(gl_mix_f(x.x, y.x, a), gl_mix_f(x.y, y.y, a));
}
static inline vec2 gl_mix_v2_v(vec2 x, vec2 y, vec2 a) {
	return vec2_new(gl_mix_f(x.x, y.x, a.x), gl_mix_f(x.y, y.y, a.y));
}
static inline vec2 gl_step_v2(vec2 edge, vec2 x) {
	return vec2_new(gl_step_f(edge.x, x.x), gl_step_f(edge.y, x.y));
}
static inline vec2 gl_step_f_v2(float edge, vec2 x) {
	return vec2_new(gl_step_f(edge, x.x), gl_step_f(edge, x.y));
}
static inline vec2 gl_smoothstep_v2(vec2 e0, vec2 e1, vec2 x) {
	return vec2_new(gl_smoothstep_f(e0.x, e1.x, x.x), gl_smoothstep_f(e0.y, e1.y, x.y));
}
static inline vec2 gl_smoothstep_f_v2(float e0, float e1, vec2 x) {
	return vec2_new(gl_smoothstep_f(e0, e1, x.x), gl_smoothstep_f(e0, e1, x.y));
}

#define GL_DEFINE_VEC2_UNARY(NAME, FN) \
	static inline vec2 gl_##NAME##_v2(vec2 v) { return vec2_new(FN(v.x), FN(v.y)); }

GL_DEFINE_VEC2_UNARY(radians, gl_radians)
GL_DEFINE_VEC2_UNARY(degrees, gl_degrees)
GL_DEFINE_VEC2_UNARY(abs, fabsf)
GL_DEFINE_VEC2_UNARY(sign, gl_sign_f)
GL_DEFINE_VEC2_UNARY(floor, floorf)
GL_DEFINE_VEC2_UNARY(ceil, ceilf)
GL_DEFINE_VEC2_UNARY(round, roundf)
GL_DEFINE_VEC2_UNARY(trunc, truncf)
GL_DEFINE_VEC2_UNARY(fract, gl_fract_f)
GL_DEFINE_VEC2_UNARY(sqrt, sqrtf)
GL_DEFINE_VEC2_UNARY(inversesqrt, gl_inversesqrt_f)
GL_DEFINE_VEC2_UNARY(exp, expf)
GL_DEFINE_VEC2_UNARY(exp2, exp2f)
GL_DEFINE_VEC2_UNARY(log, logf)
GL_DEFINE_VEC2_UNARY(log2, log2f)
GL_DEFINE_VEC2_UNARY(sin, sinf)
GL_DEFINE_VEC2_UNARY(cos, cosf)
GL_DEFINE_VEC2_UNARY(tan, tanf)
GL_DEFINE_VEC2_UNARY(asin, asinf)
GL_DEFINE_VEC2_UNARY(acos, acosf)
GL_DEFINE_VEC2_UNARY(atan, atanf)

static inline vec2 gl_atan2_v2(vec2 y, vec2 x) { return vec2_new(atan2f(y.x, x.x), atan2f(y.y, x.y)); }
static inline vec2 gl_pow_v2(vec2 x, vec2 y) { return vec2_new(powf(x.x, y.x), powf(x.y, y.y)); }
static inline vec2 gl_mod_v2(vec2 x, vec2 y) { return vec2_new(gl_mod_f(x.x, y.x), gl_mod_f(x.y, y.y)); }
static inline vec2 gl_mod_v2_f(vec2 x, float y) { return vec2_new(gl_mod_f(x.x, y), gl_mod_f(x.y, y)); }

/* ============================================================================
 * 3. VEC3 OVERLOADS & ARITHMETIC
 * ============================================================================ */

static inline vec3 vec3_splat(float s) { return vec3_new(s, s, s); }
static inline vec3 vec3_make(float x, float y, float z) { return vec3_new(x, y, z); }
static inline vec3 vec3_from_v2(vec2 xy, float z) { return vec3_new(xy.x, xy.y, z); }
static inline vec3 vec3_from_f_v2(float x, vec2 yz) { return vec3_new(x, yz.x, yz.y); }
static inline vec3 vec3_neg(vec3 v) { return vec3_new(-v.x, -v.y, -v.z); }

static inline vec3 vec3_add_f(vec3 a, float s) { return vec3_new(a.x + s, a.y + s, a.z + s); }
static inline vec3 f_add_vec3(float s, vec3 b) { return vec3_new(s + b.x, s + b.y, s + b.z); }
static inline vec3 vec3_sub_f(vec3 a, float s) { return vec3_new(a.x - s, a.y - s, a.z - s); }
static inline vec3 f_sub_vec3(float s, vec3 b) { return vec3_new(s - b.x, s - b.y, s - b.z); }
static inline vec3 vec3_mul_v(vec3 a, vec3 b) { return vec3_new(a.x * b.x, a.y * b.y, a.z * b.z); }
static inline vec3 vec3_mul_f(vec3 a, float s) { return vec3_mul(a, s); }
static inline vec3 f_mul_vec3(float s, vec3 b) { return vec3_new(s * b.x, s * b.y, s * b.z); }
static inline vec3 vec3_div_v(vec3 a, vec3 b) { return vec3_new(a.x / b.x, a.y / b.y, a.z / b.z); }
static inline vec3 vec3_div_f(vec3 a, float s) { return vec3_new(a.x / s, a.y / s, a.z / s); }
static inline vec3 f_div_vec3(float s, vec3 b) { return vec3_new(s / b.x, s / b.y, s / b.z); }

static inline float gl_dot_v3(vec3 a, vec3 b) { return vec3_dot(a, b); }
static inline vec3 gl_cross_v3(vec3 a, vec3 b) { return vec3_cross(a, b); }
static inline float gl_length_v3(vec3 v) { return vec3_length(v); }
static inline float gl_distance_v3(vec3 a, vec3 b) { return vec3_length(vec3_sub(a, b)); }
static inline vec3 gl_normalize_v3(vec3 v) { return vec3_normalize(v); }

static inline vec3 gl_faceforward_v3(vec3 N, vec3 I, vec3 Nref) {
	return vec3_dot(Nref, I) < 0.0f ? N : vec3_neg(N);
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

static inline vec3 gl_min_v3(vec3 a, vec3 b) {
	return vec3_new(gl_min_f(a.x, b.x), gl_min_f(a.y, b.y), gl_min_f(a.z, b.z));
}
static inline vec3 gl_min_v3_f(vec3 a, float s) {
	return vec3_new(gl_min_f(a.x, s), gl_min_f(a.y, s), gl_min_f(a.z, s));
}
static inline vec3 gl_max_v3(vec3 a, vec3 b) {
	return vec3_new(gl_max_f(a.x, b.x), gl_max_f(a.y, b.y), gl_max_f(a.z, b.z));
}
static inline vec3 gl_max_v3_f(vec3 a, float s) {
	return vec3_new(gl_max_f(a.x, s), gl_max_f(a.y, s), gl_max_f(a.z, s));
}
static inline vec3 gl_clamp_v3(vec3 v, float minVal, float maxVal) {
	return vec3_new(gl_clamp_f(v.x, minVal, maxVal), gl_clamp_f(v.y, minVal, maxVal), gl_clamp_f(v.z, minVal, maxVal));
}
static inline vec3 gl_clamp_v3_v(vec3 v, vec3 minVal, vec3 maxVal) {
	return vec3_new(gl_clamp_f(v.x, minVal.x, maxVal.x), gl_clamp_f(v.y, minVal.y, maxVal.y), gl_clamp_f(v.z, minVal.z, maxVal.z));
}
static inline vec3 gl_mix_v3(vec3 x, vec3 y, float a) {
	return vec3_new(gl_mix_f(x.x, y.x, a), gl_mix_f(x.y, y.y, a), gl_mix_f(x.z, y.z, a));
}
static inline vec3 gl_mix_v3_v(vec3 x, vec3 y, vec3 a) {
	return vec3_new(gl_mix_f(x.x, y.x, a.x), gl_mix_f(x.y, y.y, a.y), gl_mix_f(x.z, y.z, a.z));
}
static inline vec3 gl_step_v3(vec3 edge, vec3 x) {
	return vec3_new(gl_step_f(edge.x, x.x), gl_step_f(edge.y, x.y), gl_step_f(edge.z, x.z));
}
static inline vec3 gl_step_f_v3(float edge, vec3 x) {
	return vec3_new(gl_step_f(edge, x.x), gl_step_f(edge, x.y), gl_step_f(edge, x.z));
}
static inline vec3 gl_smoothstep_v3(vec3 e0, vec3 e1, vec3 x) {
	return vec3_new(gl_smoothstep_f(e0.x, e1.x, x.x), gl_smoothstep_f(e0.y, e1.y, x.y), gl_smoothstep_f(e0.z, e1.z, x.z));
}
static inline vec3 gl_smoothstep_f_v3(float e0, float e1, vec3 x) {
	return vec3_new(gl_smoothstep_f(e0, e1, x.x), gl_smoothstep_f(e0, e1, x.y), gl_smoothstep_f(e0, e1, x.z));
}

#define GL_DEFINE_VEC3_UNARY(NAME, FN) \
	static inline vec3 gl_##NAME##_v3(vec3 v) { return vec3_new(FN(v.x), FN(v.y), FN(v.z)); }

GL_DEFINE_VEC3_UNARY(radians, gl_radians)
GL_DEFINE_VEC3_UNARY(degrees, gl_degrees)
GL_DEFINE_VEC3_UNARY(abs, fabsf)
GL_DEFINE_VEC3_UNARY(sign, gl_sign_f)
GL_DEFINE_VEC3_UNARY(floor, floorf)
GL_DEFINE_VEC3_UNARY(ceil, ceilf)
GL_DEFINE_VEC3_UNARY(round, roundf)
GL_DEFINE_VEC3_UNARY(trunc, truncf)
GL_DEFINE_VEC3_UNARY(fract, gl_fract_f)
GL_DEFINE_VEC3_UNARY(sqrt, sqrtf)
GL_DEFINE_VEC3_UNARY(inversesqrt, gl_inversesqrt_f)
GL_DEFINE_VEC3_UNARY(exp, expf)
GL_DEFINE_VEC3_UNARY(exp2, exp2f)
GL_DEFINE_VEC3_UNARY(log, logf)
GL_DEFINE_VEC3_UNARY(log2, log2f)
GL_DEFINE_VEC3_UNARY(sin, sinf)
GL_DEFINE_VEC3_UNARY(cos, cosf)
GL_DEFINE_VEC3_UNARY(tan, tanf)
GL_DEFINE_VEC3_UNARY(asin, asinf)
GL_DEFINE_VEC3_UNARY(acos, acosf)
GL_DEFINE_VEC3_UNARY(atan, atanf)

static inline vec3 gl_atan2_v3(vec3 y, vec3 x) { return vec3_new(atan2f(y.x, x.x), atan2f(y.y, x.y), atan2f(y.z, x.z)); }
static inline vec3 gl_pow_v3(vec3 x, vec3 y) { return vec3_new(powf(x.x, y.x), powf(x.y, y.y), powf(x.z, y.z)); }
static inline vec3 gl_mod_v3(vec3 x, vec3 y) { return vec3_new(gl_mod_f(x.x, y.x), gl_mod_f(x.y, y.y), gl_mod_f(x.z, y.z)); }
static inline vec3 gl_mod_v3_f(vec3 x, float y) { return vec3_new(gl_mod_f(x.x, y), gl_mod_f(x.y, y), gl_mod_f(x.z, y)); }

/* ============================================================================
 * 4. VEC4 OVERLOADS & ARITHMETIC
 * ============================================================================ */

static inline vec4 vec4_splat(float s) { return vec4_new(s, s, s, s); }
static inline vec4 vec4_make(float x, float y, float z, float w) { return vec4_new(x, y, z, w); }
static inline vec4 vec4_from_v3(vec3 xyz, float w) { return vec4_new(xyz.x, xyz.y, xyz.z, w); }
static inline vec4 vec4_from_f_v3(float x, vec3 yzw) { return vec4_new(x, yzw.x, yzw.y, yzw.z); }
static inline vec4 vec4_from_v2_v2(vec2 xy, vec2 zw) { return vec4_new(xy.x, xy.y, zw.x, zw.y); }
static inline vec4 vec4_from_v2_f_f(vec2 xy, float z, float w) { return vec4_new(xy.x, xy.y, z, w); }
static inline vec4 vec4_neg(vec4 v) { return vec4_new(-v.x, -v.y, -v.z, -v.w); }

static inline vec4 vec4_add(vec4 a, vec4 b) { return vec4_new(a.x + b.x, a.y + b.y, a.z + b.z, a.w + b.w); }
static inline vec4 vec4_add_f(vec4 a, float s) { return vec4_new(a.x + s, a.y + s, a.z + s, a.w + s); }
static inline vec4 f_add_vec4(float s, vec4 b) { return vec4_new(s + b.x, s + b.y, s + b.z, s + b.w); }
static inline vec4 vec4_sub(vec4 a, vec4 b) { return vec4_new(a.x - b.x, a.y - b.y, a.z - b.z, a.w - b.w); }
static inline vec4 vec4_sub_f(vec4 a, float s) { return vec4_new(a.x - s, a.y - s, a.z - s, a.w - s); }
static inline vec4 f_sub_vec4(float s, vec4 b) { return vec4_new(s - b.x, s - b.y, s - b.z, s - b.w); }
static inline vec4 vec4_mul_v(vec4 a, vec4 b) { return vec4_new(a.x * b.x, a.y * b.y, a.z * b.z, a.w * b.w); }
static inline vec4 vec4_mul_f(vec4 a, float s) { return vec4_new(a.x * s, a.y * s, a.z * s, a.w * s); }
static inline vec4 f_mul_vec4(float s, vec4 b) { return vec4_new(s * b.x, s * b.y, s * b.z, s * b.w); }
static inline vec4 vec4_div_v(vec4 a, vec4 b) { return vec4_new(a.x / b.x, a.y / b.y, a.z / b.z, a.w / b.w); }
static inline vec4 vec4_div_f(vec4 a, float s) { return vec4_new(a.x / s, a.y / s, a.z / s, a.w / s); }
static inline vec4 f_div_vec4(float s, vec4 b) { return vec4_new(s / b.x, s / b.y, s / b.z, s / b.w); }

static inline float gl_dot_v4(vec4 a, vec4 b) { return a.x * b.x + a.y * b.y + a.z * b.z + a.w * b.w; }
static inline float gl_length_v4(vec4 v) { return sqrtf(gl_dot_v4(v, v)); }
static inline float gl_distance_v4(vec4 a, vec4 b) { return gl_length_v4(vec4_sub(a, b)); }
static inline vec4 gl_normalize_v4(vec4 v) {
	float len = gl_length_v4(v);
	return len > 1e-6f ? vec4_mul_f(v, 1.0f / len) : vec4_new(0.0f, 0.0f, 0.0f, 0.0f);
}
static inline vec4 gl_faceforward_v4(vec4 N, vec4 I, vec4 Nref) {
	return gl_dot_v4(Nref, I) < 0.0f ? N : vec4_neg(N);
}
static inline vec4 gl_reflect_v4(vec4 I, vec4 N) {
	return vec4_sub(I, vec4_mul_f(N, 2.0f * gl_dot_v4(N, I)));
}
static inline vec4 gl_refract_v4(vec4 I, vec4 N, float eta) {
	float ndoti = gl_dot_v4(N, I);
	float k = 1.0f - eta * eta * (1.0f - ndoti * ndoti);
	if (k < 0.0f) return vec4_new(0.0f, 0.0f, 0.0f, 0.0f);
	return vec4_sub(vec4_mul_f(I, eta), vec4_mul_f(N, eta * ndoti + sqrtf(k)));
}

static inline vec4 gl_min_v4(vec4 a, vec4 b) {
	return vec4_new(gl_min_f(a.x, b.x), gl_min_f(a.y, b.y), gl_min_f(a.z, b.z), gl_min_f(a.w, b.w));
}
static inline vec4 gl_min_v4_f(vec4 a, float s) {
	return vec4_new(gl_min_f(a.x, s), gl_min_f(a.y, s), gl_min_f(a.z, s), gl_min_f(a.w, s));
}
static inline vec4 gl_max_v4(vec4 a, vec4 b) {
	return vec4_new(gl_max_f(a.x, b.x), gl_max_f(a.y, b.y), gl_max_f(a.z, b.z), gl_max_f(a.w, b.w));
}
static inline vec4 gl_max_v4_f(vec4 a, float s) {
	return vec4_new(gl_max_f(a.x, s), gl_max_f(a.y, s), gl_max_f(a.z, s), gl_max_f(a.w, s));
}
static inline vec4 gl_clamp_v4(vec4 v, float minVal, float maxVal) {
	return vec4_new(gl_clamp_f(v.x, minVal, maxVal), gl_clamp_f(v.y, minVal, maxVal), gl_clamp_f(v.z, minVal, maxVal), gl_clamp_f(v.w, minVal, maxVal));
}
static inline vec4 gl_clamp_v4_v(vec4 v, vec4 minVal, vec4 maxVal) {
	return vec4_new(gl_clamp_f(v.x, minVal.x, maxVal.x), gl_clamp_f(v.y, minVal.y, maxVal.y), gl_clamp_f(v.z, minVal.z, maxVal.z), gl_clamp_f(v.w, minVal.w, maxVal.w));
}
static inline vec4 gl_mix_v4(vec4 x, vec4 y, float a) {
	return vec4_new(gl_mix_f(x.x, y.x, a), gl_mix_f(x.y, y.y, a), gl_mix_f(x.z, y.z, a), gl_mix_f(x.w, y.w, a));
}
static inline vec4 gl_mix_v4_v(vec4 x, vec4 y, vec4 a) {
	return vec4_new(gl_mix_f(x.x, y.x, a.x), gl_mix_f(x.y, y.y, a.y), gl_mix_f(x.z, y.z, a.z), gl_mix_f(x.w, y.w, a.w));
}
static inline vec4 gl_step_v4(vec4 edge, vec4 x) {
	return vec4_new(gl_step_f(edge.x, x.x), gl_step_f(edge.y, x.y), gl_step_f(edge.z, x.z), gl_step_f(edge.w, x.w));
}
static inline vec4 gl_step_f_v4(float edge, vec4 x) {
	return vec4_new(gl_step_f(edge, x.x), gl_step_f(edge, x.y), gl_step_f(edge, x.z), gl_step_f(edge, x.w));
}
static inline vec4 gl_smoothstep_v4(vec4 e0, vec4 e1, vec4 x) {
	return vec4_new(gl_smoothstep_f(e0.x, e1.x, x.x), gl_smoothstep_f(e0.y, e1.y, x.y), gl_smoothstep_f(e0.z, e1.z, x.z), gl_smoothstep_f(e0.w, e1.w, x.w));
}
static inline vec4 gl_smoothstep_f_v4(float e0, float e1, vec4 x) {
	return vec4_new(gl_smoothstep_f(e0, e1, x.x), gl_smoothstep_f(e0, e1, x.y), gl_smoothstep_f(e0, e1, x.z), gl_smoothstep_f(e0, e1, x.w));
}

#define GL_DEFINE_VEC4_UNARY(NAME, FN) \
	static inline vec4 gl_##NAME##_v4(vec4 v) { return vec4_new(FN(v.x), FN(v.y), FN(v.z), FN(v.w)); }

GL_DEFINE_VEC4_UNARY(radians, gl_radians)
GL_DEFINE_VEC4_UNARY(degrees, gl_degrees)
GL_DEFINE_VEC4_UNARY(abs, fabsf)
GL_DEFINE_VEC4_UNARY(sign, gl_sign_f)
GL_DEFINE_VEC4_UNARY(floor, floorf)
GL_DEFINE_VEC4_UNARY(ceil, ceilf)
GL_DEFINE_VEC4_UNARY(round, roundf)
GL_DEFINE_VEC4_UNARY(trunc, truncf)
GL_DEFINE_VEC4_UNARY(fract, gl_fract_f)
GL_DEFINE_VEC4_UNARY(sqrt, sqrtf)
GL_DEFINE_VEC4_UNARY(inversesqrt, gl_inversesqrt_f)
GL_DEFINE_VEC4_UNARY(exp, expf)
GL_DEFINE_VEC4_UNARY(exp2, exp2f)
GL_DEFINE_VEC4_UNARY(log, logf)
GL_DEFINE_VEC4_UNARY(log2, log2f)
GL_DEFINE_VEC4_UNARY(sin, sinf)
GL_DEFINE_VEC4_UNARY(cos, cosf)
GL_DEFINE_VEC4_UNARY(tan, tanf)
GL_DEFINE_VEC4_UNARY(asin, asinf)
GL_DEFINE_VEC4_UNARY(acos, acosf)
GL_DEFINE_VEC4_UNARY(atan, atanf)

static inline vec4 gl_atan2_v4(vec4 y, vec4 x) { return vec4_new(atan2f(y.x, x.x), atan2f(y.y, x.y), atan2f(y.z, x.z), atan2f(y.w, x.w)); }
static inline vec4 gl_pow_v4(vec4 x, vec4 y) { return vec4_new(powf(x.x, y.x), powf(x.y, y.y), powf(x.z, y.z), powf(x.w, y.w)); }
static inline vec4 gl_mod_v4(vec4 x, vec4 y) { return vec4_new(gl_mod_f(x.x, y.x), gl_mod_f(x.y, y.y), gl_mod_f(x.z, y.z), gl_mod_f(x.w, y.w)); }
static inline vec4 gl_mod_v4_f(vec4 x, float y) { return vec4_new(gl_mod_f(x.x, y), gl_mod_f(x.y, y), gl_mod_f(x.z, y), gl_mod_f(x.w, y)); }

/* ============================================================================
 * 5. INTEGER & UNSIGNED INTEGER VECTOR OPS (IVEC2..4, UVEC2..4)
 * ============================================================================ */

/* ivec2 */
static inline ivec2 ivec2_neg(ivec2 v) { return ivec2_new(-v.x, -v.y); }
static inline ivec2 ivec2_add(ivec2 a, ivec2 b) { return ivec2_new(a.x + b.x, a.y + b.y); }
static inline ivec2 ivec2_add_i(ivec2 a, int32_t s) { return ivec2_new(a.x + s, a.y + s); }
static inline ivec2 i_add_ivec2(int32_t s, ivec2 b) { return ivec2_new(s + b.x, s + b.y); }
static inline ivec2 ivec2_sub(ivec2 a, ivec2 b) { return ivec2_new(a.x - b.x, a.y - b.y); }
static inline ivec2 ivec2_sub_i(ivec2 a, int32_t s) { return ivec2_new(a.x - s, a.y - s); }
static inline ivec2 i_sub_ivec2(int32_t s, ivec2 b) { return ivec2_new(s - b.x, s - b.y); }
static inline ivec2 ivec2_mul_v(ivec2 a, ivec2 b) { return ivec2_new(a.x * b.x, a.y * b.y); }
static inline ivec2 ivec2_mul_i(ivec2 a, int32_t s) { return ivec2_new(a.x * s, a.y * s); }
static inline ivec2 i_mul_ivec2(int32_t s, ivec2 b) { return ivec2_new(s * b.x, s * b.y); }
static inline ivec2 ivec2_div_v(ivec2 a, ivec2 b) { return ivec2_new(a.x / b.x, a.y / b.y); }
static inline ivec2 ivec2_div_i(ivec2 a, int32_t s) { return ivec2_new(a.x / s, a.y / s); }
static inline ivec2 i_div_ivec2(int32_t s, ivec2 b) { return ivec2_new(s / b.x, s / b.y); }
static inline ivec2 gl_abs_iv2(ivec2 v) { return ivec2_new(gl_abs_i(v.x), gl_abs_i(v.y)); }
static inline ivec2 gl_min_iv2(ivec2 a, ivec2 b) { return ivec2_new(gl_min_i(a.x, b.x), gl_min_i(a.y, b.y)); }
static inline ivec2 gl_max_iv2(ivec2 a, ivec2 b) { return ivec2_new(gl_max_i(a.x, b.x), gl_max_i(a.y, b.y)); }
static inline ivec2 gl_clamp_iv2(ivec2 v, int32_t lo, int32_t hi) { return ivec2_new(gl_clamp_i(v.x, lo, hi), gl_clamp_i(v.y, lo, hi)); }

/* ivec3 */
static inline ivec3 ivec3_from_iv2(ivec2 xy, int32_t z) { return ivec3_new(xy.x, xy.y, z); }
static inline ivec3 ivec3_neg(ivec3 v) { return ivec3_new(-v.x, -v.y, -v.z); }
static inline ivec3 ivec3_add(ivec3 a, ivec3 b) { return ivec3_new(a.x + b.x, a.y + b.y, a.z + b.z); }
static inline ivec3 ivec3_add_i(ivec3 a, int32_t s) { return ivec3_new(a.x + s, a.y + s, a.z + s); }
static inline ivec3 i_add_ivec3(int32_t s, ivec3 b) { return ivec3_new(s + b.x, s + b.y, s + b.z); }
static inline ivec3 ivec3_sub(ivec3 a, ivec3 b) { return ivec3_new(a.x - b.x, a.y - b.y, a.z - b.z); }
static inline ivec3 ivec3_sub_i(ivec3 a, int32_t s) { return ivec3_new(a.x - s, a.y - s, a.z - s); }
static inline ivec3 i_sub_ivec3(int32_t s, ivec3 b) { return ivec3_new(s - b.x, s - b.y, s - b.z); }
static inline ivec3 ivec3_mul_v(ivec3 a, ivec3 b) { return ivec3_new(a.x * b.x, a.y * b.y, a.z * b.z); }
static inline ivec3 ivec3_mul_i(ivec3 a, int32_t s) { return ivec3_new(a.x * s, a.y * s, a.z * s); }
static inline ivec3 i_mul_ivec3(int32_t s, ivec3 b) { return ivec3_new(s * b.x, s * b.y, s * b.z); }
static inline ivec3 ivec3_div_v(ivec3 a, ivec3 b) { return ivec3_new(a.x / b.x, a.y / b.y, a.z / b.z); }
static inline ivec3 ivec3_div_i(ivec3 a, int32_t s) { return ivec3_new(a.x / s, a.y / s, a.z / s); }
static inline ivec3 i_div_ivec3(int32_t s, ivec3 b) { return ivec3_new(s / b.x, s / b.y, s / b.z); }
static inline ivec3 gl_abs_iv3(ivec3 v) { return ivec3_new(gl_abs_i(v.x), gl_abs_i(v.y), gl_abs_i(v.z)); }
static inline ivec3 gl_min_iv3(ivec3 a, ivec3 b) { return ivec3_new(gl_min_i(a.x, b.x), gl_min_i(a.y, b.y), gl_min_i(a.z, b.z)); }
static inline ivec3 gl_max_iv3(ivec3 a, ivec3 b) { return ivec3_new(gl_max_i(a.x, b.x), gl_max_i(a.y, b.y), gl_max_i(a.z, b.z)); }
static inline ivec3 gl_clamp_iv3(ivec3 v, int32_t lo, int32_t hi) { return ivec3_new(gl_clamp_i(v.x, lo, hi), gl_clamp_i(v.y, lo, hi), gl_clamp_i(v.z, lo, hi)); }

/* ivec4 */
static inline ivec4 ivec4_from_iv3(ivec3 xyz, int32_t w) { return ivec4_new(xyz.x, xyz.y, xyz.z, w); }
static inline ivec4 ivec4_neg(ivec4 v) { return ivec4_new(-v.x, -v.y, -v.z, -v.w); }
static inline ivec4 ivec4_add(ivec4 a, ivec4 b) { return ivec4_new(a.x + b.x, a.y + b.y, a.z + b.z, a.w + b.w); }
static inline ivec4 ivec4_add_i(ivec4 a, int32_t s) { return ivec4_new(a.x + s, a.y + s, a.z + s, a.w + s); }
static inline ivec4 i_add_ivec4(int32_t s, ivec4 b) { return ivec4_new(s + b.x, s + b.y, s + b.z, s + b.w); }
static inline ivec4 ivec4_sub(ivec4 a, ivec4 b) { return ivec4_new(a.x - b.x, a.y - b.y, a.z - b.z, a.w - b.w); }
static inline ivec4 ivec4_sub_i(ivec4 a, int32_t s) { return ivec4_new(a.x - s, a.y - s, a.z - s, a.w - s); }
static inline ivec4 i_sub_ivec4(int32_t s, ivec4 b) { return ivec4_new(s - b.x, s - b.y, s - b.z, s - b.w); }
static inline ivec4 ivec4_mul_v(ivec4 a, ivec4 b) { return ivec4_new(a.x * b.x, a.y * b.y, a.z * b.z, a.w * b.w); }
static inline ivec4 ivec4_mul_i(ivec4 a, int32_t s) { return ivec4_new(a.x * s, a.y * s, a.z * s, a.w * s); }
static inline ivec4 i_mul_ivec4(int32_t s, ivec4 b) { return ivec4_new(s * b.x, s * b.y, s * b.z, s * b.w); }
static inline ivec4 ivec4_div_v(ivec4 a, ivec4 b) { return ivec4_new(a.x / b.x, a.y / b.y, a.z / b.z, a.w / b.w); }
static inline ivec4 ivec4_div_i(ivec4 a, int32_t s) { return ivec4_new(a.x / s, a.y / s, a.z / s, a.w / s); }
static inline ivec4 i_div_ivec4(int32_t s, ivec4 b) { return ivec4_new(s / b.x, s / b.y, s / b.z, s / b.w); }
static inline ivec4 gl_abs_iv4(ivec4 v) { return ivec4_new(gl_abs_i(v.x), gl_abs_i(v.y), gl_abs_i(v.z), gl_abs_i(v.w)); }
static inline ivec4 gl_min_iv4(ivec4 a, ivec4 b) { return ivec4_new(gl_min_i(a.x, b.x), gl_min_i(a.y, b.y), gl_min_i(a.z, b.z), gl_min_i(a.w, b.w)); }
static inline ivec4 gl_max_iv4(ivec4 a, ivec4 b) { return ivec4_new(gl_max_i(a.x, b.x), gl_max_i(a.y, b.y), gl_max_i(a.z, b.z), gl_max_i(a.w, b.w)); }
static inline ivec4 gl_clamp_iv4(ivec4 v, int32_t lo, int32_t hi) { return ivec4_new(gl_clamp_i(v.x, lo, hi), gl_clamp_i(v.y, lo, hi), gl_clamp_i(v.z, lo, hi), gl_clamp_i(v.w, lo, hi)); }

/* uvec2 */
static inline uvec2 uvec2_add(uvec2 a, uvec2 b) { return uvec2_new(a.x + b.x, a.y + b.y); }
static inline uvec2 uvec2_add_u(uvec2 a, uint32_t s) { return uvec2_new(a.x + s, a.y + s); }
static inline uvec2 u_add_uvec2(uint32_t s, uvec2 b) { return uvec2_new(s + b.x, s + b.y); }
static inline uvec2 uvec2_sub(uvec2 a, uvec2 b) { return uvec2_new(a.x - b.x, a.y - b.y); }
static inline uvec2 uvec2_sub_u(uvec2 a, uint32_t s) { return uvec2_new(a.x - s, a.y - s); }
static inline uvec2 u_sub_uvec2(uint32_t s, uvec2 b) { return uvec2_new(s - b.x, s - b.y); }
static inline uvec2 uvec2_mul_v(uvec2 a, uvec2 b) { return uvec2_new(a.x * b.x, a.y * b.y); }
static inline uvec2 uvec2_mul_u(uvec2 a, uint32_t s) { return uvec2_new(a.x * s, a.y * s); }
static inline uvec2 u_mul_uvec2(uint32_t s, uvec2 b) { return uvec2_new(s * b.x, s * b.y); }
static inline uvec2 uvec2_div_v(uvec2 a, uvec2 b) { return uvec2_new(a.x / b.x, a.y / b.y); }
static inline uvec2 uvec2_div_u(uvec2 a, uint32_t s) { return uvec2_new(a.x / s, a.y / s); }
static inline uvec2 u_div_uvec2(uint32_t s, uvec2 b) { return uvec2_new(s / b.x, s / b.y); }
static inline uvec2 gl_min_uv2(uvec2 a, uvec2 b) { return uvec2_new(gl_min_u(a.x, b.x), gl_min_u(a.y, b.y)); }
static inline uvec2 gl_max_uv2(uvec2 a, uvec2 b) { return uvec2_new(gl_max_u(a.x, b.x), gl_max_u(a.y, b.y)); }
static inline uvec2 gl_clamp_uv2(uvec2 v, uint32_t lo, uint32_t hi) { return uvec2_new(gl_clamp_u(v.x, lo, hi), gl_clamp_u(v.y, lo, hi)); }

/* uvec3 */
static inline uvec3 uvec3_from_v3(vec3 v) { return uvec3_new((uint32_t)v.x, (uint32_t)v.y, (uint32_t)v.z); }
static inline uvec3 uvec3_from_uv2(uvec2 xy, uint32_t z) { return uvec3_new(xy.x, xy.y, z); }
static inline uvec3 uvec3_add(uvec3 a, uvec3 b) { return uvec3_new(a.x + b.x, a.y + b.y, a.z + b.z); }
static inline uvec3 uvec3_add_u(uvec3 a, uint32_t s) { return uvec3_new(a.x + s, a.y + s, a.z + s); }
static inline uvec3 u_add_uvec3(uint32_t s, uvec3 b) { return uvec3_new(s + b.x, s + b.y, s + b.z); }
static inline uvec3 uvec3_sub(uvec3 a, uvec3 b) { return uvec3_new(a.x - b.x, a.y - b.y, a.z - b.z); }
static inline uvec3 uvec3_sub_u(uvec3 a, uint32_t s) { return uvec3_new(a.x - s, a.y - s, a.z - s); }
static inline uvec3 u_sub_uvec3(uint32_t s, uvec3 b) { return uvec3_new(s - b.x, s - b.y, s - b.z); }
static inline uvec3 uvec3_mul_v(uvec3 a, uvec3 b) { return uvec3_new(a.x * b.x, a.y * b.y, a.z * b.z); }
static inline uvec3 uvec3_mul_u(uvec3 a, uint32_t s) { return uvec3_new(a.x * s, a.y * s, a.z * s); }
static inline uvec3 u_mul_uvec3(uint32_t s, uvec3 b) { return uvec3_new(s * b.x, s * b.y, s * b.z); }
static inline uvec3 uvec3_div_v(uvec3 a, uvec3 b) { return uvec3_new(a.x / b.x, a.y / b.y, a.z / b.z); }
static inline uvec3 uvec3_div_u(uvec3 a, uint32_t s) { return uvec3_new(a.x / s, a.y / s, a.z / s); }
static inline uvec3 u_div_uvec3(uint32_t s, uvec3 b) { return uvec3_new(s / b.x, s / b.y, s / b.z); }
static inline uvec3 gl_min_uv3(uvec3 a, uvec3 b) { return uvec3_new(gl_min_u(a.x, b.x), gl_min_u(a.y, b.y), gl_min_u(a.z, b.z)); }
static inline uvec3 gl_max_uv3(uvec3 a, uvec3 b) { return uvec3_new(gl_max_u(a.x, b.x), gl_max_u(a.y, b.y), gl_max_u(a.z, b.z)); }
static inline uvec3 gl_clamp_uv3(uvec3 v, uint32_t lo, uint32_t hi) { return uvec3_new(gl_clamp_u(v.x, lo, hi), gl_clamp_u(v.y, lo, hi), gl_clamp_u(v.z, lo, hi)); }

/* uvec4 */
static inline uvec4 uvec4_from_uv3(uvec3 xyz, uint32_t w) { return uvec4_new(xyz.x, xyz.y, xyz.z, w); }
static inline uvec4 uvec4_add(uvec4 a, uvec4 b) { return uvec4_new(a.x + b.x, a.y + b.y, a.z + b.z, a.w + b.w); }
static inline uvec4 uvec4_add_u(uvec4 a, uint32_t s) { return uvec4_new(a.x + s, a.y + s, a.z + s, a.w + s); }
static inline uvec4 u_add_uvec4(uint32_t s, uvec4 b) { return uvec4_new(s + b.x, s + b.y, s + b.z, s + b.w); }
static inline uvec4 uvec4_sub(uvec4 a, uvec4 b) { return uvec4_new(a.x - b.x, a.y - b.y, a.z - b.z, a.w - b.w); }
static inline uvec4 uvec4_sub_u(uvec4 a, uint32_t s) { return uvec4_new(a.x - s, a.y - s, a.z - s, a.w - s); }
static inline uvec4 u_sub_uvec4(uint32_t s, uvec4 b) { return uvec4_new(s - b.x, s - b.y, s - b.z, s - b.w); }
static inline uvec4 uvec4_mul_v(uvec4 a, uvec4 b) { return uvec4_new(a.x * b.x, a.y * b.y, a.z * b.z, a.w * b.w); }
static inline uvec4 uvec4_mul_u(uvec4 a, uint32_t s) { return uvec4_new(a.x * s, a.y * s, a.z * s, a.w * s); }
static inline uvec4 u_mul_uvec4(uint32_t s, uvec4 b) { return uvec4_new(s * b.x, s * b.y, s * b.z, s * b.w); }
static inline uvec4 uvec4_div_v(uvec4 a, uvec4 b) { return uvec4_new(a.x / b.x, a.y / b.y, a.z / b.z, a.w / b.w); }
static inline uvec4 uvec4_div_u(uvec4 a, uint32_t s) { return uvec4_new(a.x / s, a.y / s, a.z / s, a.w / s); }
static inline uvec4 u_div_uvec4(uint32_t s, uvec4 b) { return uvec4_new(s / b.x, s / b.y, s / b.z, s / b.w); }
static inline uvec4 gl_min_uv4(uvec4 a, uvec4 b) { return uvec4_new(gl_min_u(a.x, b.x), gl_min_u(a.y, b.y), gl_min_u(a.z, b.z), gl_min_u(a.w, b.w)); }
static inline uvec4 gl_max_uv4(uvec4 a, uvec4 b) { return uvec4_new(gl_max_u(a.x, b.x), gl_max_u(a.y, b.y), gl_max_u(a.z, b.z), gl_max_u(a.w, b.w)); }
static inline uvec4 gl_clamp_uv4(uvec4 v, uint32_t lo, uint32_t hi) { return uvec4_new(gl_clamp_u(v.x, lo, hi), gl_clamp_u(v.y, lo, hi), gl_clamp_u(v.z, lo, hi), gl_clamp_u(v.w, lo, hi)); }

/* ============================================================================
 * 6. BOOLEAN VECTORS & RELATIONAL FUNCTIONS (BVEC2..4)
 * ============================================================================ */

static inline bool gl_all_bv2(bvec2 v) { return v.x && v.y; }
static inline bool gl_all_bv3(bvec3 v) { return v.x && v.y && v.z; }
static inline bool gl_all_bv4(bvec4 v) { return v.x && v.y && v.z && v.w; }

static inline bool gl_any_bv2(bvec2 v) { return v.x || v.y; }
static inline bool gl_any_bv3(bvec3 v) { return v.x || v.y || v.z; }
static inline bool gl_any_bv4(bvec4 v) { return v.x || v.y || v.z || v.w; }

static inline bvec2 gl_not_bv2(bvec2 v) { return bvec2_new(!v.x, !v.y); }
static inline bvec3 gl_not_bv3(bvec3 v) { return bvec3_new(!v.x, !v.y, !v.z); }
static inline bvec4 gl_not_bv4(bvec4 v) { return bvec4_new(!v.x, !v.y, !v.z, !v.w); }

/* Float vector relational ops */
static inline bvec2 gl_lessThan_v2(vec2 a, vec2 b) { return bvec2_new(a.x < b.x, a.y < b.y); }
static inline bvec3 gl_lessThan_v3(vec3 a, vec3 b) { return bvec3_new(a.x < b.x, a.y < b.y, a.z < b.z); }
static inline bvec4 gl_lessThan_v4(vec4 a, vec4 b) { return bvec4_new(a.x < b.x, a.y < b.y, a.z < b.z, a.w < b.w); }

static inline bvec2 gl_lessThanEqual_v2(vec2 a, vec2 b) { return bvec2_new(a.x <= b.x, a.y <= b.y); }
static inline bvec3 gl_lessThanEqual_v3(vec3 a, vec3 b) { return bvec3_new(a.x <= b.x, a.y <= b.y, a.z <= b.z); }
static inline bvec4 gl_lessThanEqual_v4(vec4 a, vec4 b) { return bvec4_new(a.x <= b.x, a.y <= b.y, a.z <= b.z, a.w <= b.w); }

static inline bvec2 gl_greaterThan_v2(vec2 a, vec2 b) { return bvec2_new(a.x > b.x, a.y > b.y); }
static inline bvec3 gl_greaterThan_v3(vec3 a, vec3 b) { return bvec3_new(a.x > b.x, a.y > b.y, a.z > b.z); }
static inline bvec4 gl_greaterThan_v4(vec4 a, vec4 b) { return bvec4_new(a.x > b.x, a.y > b.y, a.z > b.z, a.w > b.w); }

static inline bvec2 gl_greaterThanEqual_v2(vec2 a, vec2 b) { return bvec2_new(a.x >= b.x, a.y >= b.y); }
static inline bvec3 gl_greaterThanEqual_v3(vec3 a, vec3 b) { return bvec3_new(a.x >= b.x, a.y >= b.y, a.z >= b.z); }
static inline bvec4 gl_greaterThanEqual_v4(vec4 a, vec4 b) { return bvec4_new(a.x >= b.x, a.y >= b.y, a.z >= b.z, a.w >= b.w); }

static inline bvec2 gl_equal_v2(vec2 a, vec2 b) { return bvec2_new(a.x == b.x, a.y == b.y); }
static inline bvec3 gl_equal_v3(vec3 a, vec3 b) { return bvec3_new(a.x == b.x, a.y == b.y, a.z == b.z); }
static inline bvec4 gl_equal_v4(vec4 a, vec4 b) { return bvec4_new(a.x == b.x, a.y == b.y, a.z == b.z, a.w == b.w); }

static inline bvec2 gl_notEqual_v2(vec2 a, vec2 b) { return bvec2_new(a.x != b.x, a.y != b.y); }
static inline bvec3 gl_notEqual_v3(vec3 a, vec3 b) { return bvec3_new(a.x != b.x, a.y != b.y, a.z != b.z); }
static inline bvec4 gl_notEqual_v4(vec4 a, vec4 b) { return bvec4_new(a.x != b.x, a.y != b.y, a.z != b.z, a.w != b.w); }

/* Signed int vector relational ops */
static inline bvec2 gl_lessThan_iv2(ivec2 a, ivec2 b) { return bvec2_new(a.x < b.x, a.y < b.y); }
static inline bvec3 gl_lessThan_iv3(ivec3 a, ivec3 b) { return bvec3_new(a.x < b.x, a.y < b.y, a.z < b.z); }
static inline bvec4 gl_lessThan_iv4(ivec4 a, ivec4 b) { return bvec4_new(a.x < b.x, a.y < b.y, a.z < b.z, a.w < b.w); }

static inline bvec2 gl_lessThanEqual_iv2(ivec2 a, ivec2 b) { return bvec2_new(a.x <= b.x, a.y <= b.y); }
static inline bvec3 gl_lessThanEqual_iv3(ivec3 a, ivec3 b) { return bvec3_new(a.x <= b.x, a.y <= b.y, a.z <= b.z); }
static inline bvec4 gl_lessThanEqual_iv4(ivec4 a, ivec4 b) { return bvec4_new(a.x <= b.x, a.y <= b.y, a.z <= b.z, a.w <= b.w); }

static inline bvec2 gl_greaterThan_iv2(ivec2 a, ivec2 b) { return bvec2_new(a.x > b.x, a.y > b.y); }
static inline bvec3 gl_greaterThan_iv3(ivec3 a, ivec3 b) { return bvec3_new(a.x > b.x, a.y > b.y, a.z > b.z); }
static inline bvec4 gl_greaterThan_iv4(ivec4 a, ivec4 b) { return bvec4_new(a.x > b.x, a.y > b.y, a.z > b.z, a.w > b.w); }

static inline bvec2 gl_greaterThanEqual_iv2(ivec2 a, ivec2 b) { return bvec2_new(a.x >= b.x, a.y >= b.y); }
static inline bvec3 gl_greaterThanEqual_iv3(ivec3 a, ivec3 b) { return bvec3_new(a.x >= b.x, a.y >= b.y, a.z >= b.z); }
static inline bvec4 gl_greaterThanEqual_iv4(ivec4 a, ivec4 b) { return bvec4_new(a.x >= b.x, a.y >= b.y, a.z >= b.z, a.w >= b.w); }

static inline bvec2 gl_equal_iv2(ivec2 a, ivec2 b) { return bvec2_new(a.x == b.x, a.y == b.y); }
static inline bvec3 gl_equal_iv3(ivec3 a, ivec3 b) { return bvec3_new(a.x == b.x, a.y == b.y, a.z == b.z); }
static inline bvec4 gl_equal_iv4(ivec4 a, ivec4 b) { return bvec4_new(a.x == b.x, a.y == b.y, a.z == b.z, a.w == b.w); }
static inline bvec2 gl_notEqual_iv2(ivec2 a, ivec2 b) { return bvec2_new(a.x != b.x, a.y != b.y); }
static inline bvec3 gl_notEqual_iv3(ivec3 a, ivec3 b) { return bvec3_new(a.x != b.x, a.y != b.y, a.z != b.z); }
static inline bvec4 gl_notEqual_iv4(ivec4 a, ivec4 b) { return bvec4_new(a.x != b.x, a.y != b.y, a.z != b.z, a.w != b.w); }
/* Unsigned int vector relational ops */
static inline bvec2 gl_lessThan_uv2(uvec2 a, uvec2 b) { return bvec2_new(a.x < b.x, a.y < b.y); }
static inline bvec3 gl_lessThan_uv3(uvec3 a, uvec3 b) { return bvec3_new(a.x < b.x, a.y < b.y, a.z < b.z); }
static inline bvec4 gl_lessThan_uv4(uvec4 a, uvec4 b) { return bvec4_new(a.x < b.x, a.y < b.y, a.z < b.z, a.w < b.w); }
static inline bvec2 gl_lessThanEqual_uv2(uvec2 a, uvec2 b) { return bvec2_new(a.x <= b.x, a.y <= b.y); }
static inline bvec3 gl_lessThanEqual_uv3(uvec3 a, uvec3 b) { return bvec3_new(a.x <= b.x, a.y <= b.y, a.z <= b.z); }
static inline bvec4 gl_lessThanEqual_uv4(uvec4 a, uvec4 b) { return bvec4_new(a.x <= b.x, a.y <= b.y, a.z <= b.z, a.w <= b.w); }
static inline bvec2 gl_greaterThan_uv2(uvec2 a, uvec2 b) { return bvec2_new(a.x > b.x, a.y > b.y); }
static inline bvec3 gl_greaterThan_uv3(uvec3 a, uvec3 b) { return bvec3_new(a.x > b.x, a.y > b.y, a.z > b.z); }
static inline bvec4 gl_greaterThan_uv4(uvec4 a, uvec4 b) { return bvec4_new(a.x > b.x, a.y > b.y, a.z > b.z, a.w > b.w); }
static inline bvec2 gl_greaterThanEqual_uv2(uvec2 a, uvec2 b) { return bvec2_new(a.x >= b.x, a.y >= b.y); }
static inline bvec3 gl_greaterThanEqual_uv3(uvec3 a, uvec3 b) { return bvec3_new(a.x >= b.x, a.y >= b.y, a.z >= b.z); }
static inline bvec4 gl_greaterThanEqual_uv4(uvec4 a, uvec4 b) { return bvec4_new(a.x >= b.x, a.y >= b.y, a.z >= b.z, a.w >= b.w); }
static inline bvec2 gl_equal_uv2(uvec2 a, uvec2 b) { return bvec2_new(a.x == b.x, a.y == b.y); }
static inline bvec3 gl_equal_uv3(uvec3 a, uvec3 b) { return bvec3_new(a.x == b.x, a.y == b.y, a.z == b.z); }
static inline bvec4 gl_equal_uv4(uvec4 a, uvec4 b) { return bvec4_new(a.x == b.x, a.y == b.y, a.z == b.z, a.w == b.w); }
static inline bvec2 gl_notEqual_uv2(uvec2 a, uvec2 b) { return bvec2_new(a.x != b.x, a.y != b.y); }
static inline bvec3 gl_notEqual_uv3(uvec3 a, uvec3 b) { return bvec3_new(a.x != b.x, a.y != b.y, a.z != b.z); }
static inline bvec4 gl_notEqual_uv4(uvec4 a, uvec4 b) { return bvec4_new(a.x != b.x, a.y != b.y, a.z != b.z, a.w != b.w); }

/* ============================================================================
 * 7. MAT2, MAT3 & MAT4 LINEAR ALGEBRA (COLUMN-MAJOR)
 * ============================================================================ */

/* --- mat2 --- */
static inline mat2 mat2_add(mat2 a, mat2 b) {
	mat2 r;
	for (int i = 0; i < 4; ++i) r.m[i] = a.m[i] + b.m[i];
	return r;
}
static inline mat2 mat2_sub(mat2 a, mat2 b) {
	mat2 r;
	for (int i = 0; i < 4; ++i) r.m[i] = a.m[i] - b.m[i];
	return r;
}
static inline mat2 mat2_mul_f(mat2 a, float s) {
	mat2 r;
	for (int i = 0; i < 4; ++i) r.m[i] = a.m[i] * s;
	return r;
}
static inline mat2 f_mul_mat2(float s, mat2 a) { return mat2_mul_f(a, s); }
static inline mat2 mat2_div_f(mat2 a, float s) { return mat2_mul_f(a, 1.0f / s); }

static inline mat2 mat2_mul(mat2 a, mat2 b) {
	mat2 r;
	r.m[0] = a.m[0]*b.m[0] + a.m[2]*b.m[1];
	r.m[1] = a.m[1]*b.m[0] + a.m[3]*b.m[1];
	r.m[2] = a.m[0]*b.m[2] + a.m[2]*b.m[3];
	r.m[3] = a.m[1]*b.m[2] + a.m[3]*b.m[3];
	return r;
}

static inline vec2 mat2_mul_v2(mat2 m, vec2 v) {
	return vec2_new(
		m.m[0]*v.x + m.m[2]*v.y,
		m.m[1]*v.x + m.m[3]*v.y
	);
}

static inline vec2 v2_mul_mat2(vec2 v, mat2 m) {
	return vec2_new(
		v.x*m.m[0] + v.y*m.m[1],
		v.x*m.m[2] + v.y*m.m[3]
	);
}

static inline mat2 mat2_matrixCompMult(mat2 a, mat2 b) {
	mat2 r;
	for (int i = 0; i < 4; ++i) r.m[i] = a.m[i] * b.m[i];
	return r;
}

static inline mat2 mat2_outerProduct(vec2 c, vec2 r) {
	return mat2_cols(vec2_mul(c, r.x), vec2_mul(c, r.y));
}

static inline mat2 mat2_transpose(mat2 m) {
	mat2 r;
	r.m[0] = m.m[0]; r.m[2] = m.m[1];
	r.m[1] = m.m[2]; r.m[3] = m.m[3];
	return r;
}

static inline float mat2_determinant(mat2 m) {
	return m.m[0]*m.m[3] - m.m[2]*m.m[1];
}

static inline mat2 mat2_inverse(mat2 m) {
	float det = mat2_determinant(m);
	if (fabsf(det) < 1e-8f) return mat2_identity();
	float inv_det = 1.0f / det;
	mat2 r;
	r.m[0] =  m.m[3] * inv_det;
	r.m[1] = -m.m[1] * inv_det;
	r.m[2] = -m.m[2] * inv_det;
	r.m[3] =  m.m[0] * inv_det;
	return r;
}

/* --- mat3 --- */
static inline mat3 mat3_add(mat3 a, mat3 b) {
	mat3 r;
	for (int i = 0; i < 9; ++i) r.m[i] = a.m[i] + b.m[i];
	return r;
}
static inline mat3 mat3_sub(mat3 a, mat3 b) {
	mat3 r;
	for (int i = 0; i < 9; ++i) r.m[i] = a.m[i] - b.m[i];
	return r;
}
static inline mat3 mat3_mul_f(mat3 a, float s) {
	mat3 r;
	for (int i = 0; i < 9; ++i) r.m[i] = a.m[i] * s;
	return r;
}
static inline mat3 f_mul_mat3(float s, mat3 a) { return mat3_mul_f(a, s); }
static inline mat3 mat3_div_f(mat3 a, float s) { return mat3_mul_f(a, 1.0f / s); }

static inline mat3 mat3_mul(mat3 a, mat3 b) {
	mat3 r;
	for (int col = 0; col < 3; ++col) {
		for (int row = 0; row < 3; ++row) {
			r.m[col * 3 + row] =
				a.m[0 * 3 + row] * b.m[col * 3 + 0] +
				a.m[1 * 3 + row] * b.m[col * 3 + 1] +
				a.m[2 * 3 + row] * b.m[col * 3 + 2];
		}
	}
	return r;
}

static inline vec3 mat3_mul_v3(mat3 m, vec3 v) {
	return vec3_new(
		m.m[0]*v.x + m.m[3]*v.y + m.m[6]*v.z,
		m.m[1]*v.x + m.m[4]*v.y + m.m[7]*v.z,
		m.m[2]*v.x + m.m[5]*v.y + m.m[8]*v.z
	);
}

static inline vec3 v3_mul_mat3(vec3 v, mat3 m) {
	return vec3_new(
		v.x*m.m[0] + v.y*m.m[1] + v.z*m.m[2],
		v.x*m.m[3] + v.y*m.m[4] + v.z*m.m[5],
		v.x*m.m[6] + v.y*m.m[7] + v.z*m.m[8]
	);
}

static inline mat3 mat3_from_mat4(mat4 m) {
	mat3 r;
	r.m[0] = m.m[0]; r.m[1] = m.m[1]; r.m[2] = m.m[2];
	r.m[3] = m.m[4]; r.m[4] = m.m[5]; r.m[5] = m.m[6];
	r.m[6] = m.m[8]; r.m[7] = m.m[9]; r.m[8] = m.m[10];
	return r;
}

static inline mat3 mat3_matrixCompMult(mat3 a, mat3 b) {
	mat3 r;
	for (int i = 0; i < 9; ++i) r.m[i] = a.m[i] * b.m[i];
	return r;
}

static inline mat3 mat3_outerProduct(vec3 c, vec3 r) {
	return mat3_cols(vec3_mul(c, r.x), vec3_mul(c, r.y), vec3_mul(c, r.z));
}

static inline mat3 mat3_transpose(mat3 m) {
	mat3 r;
	for (int c = 0; c < 3; ++c)
		for (int row = 0; row < 3; ++row)
			r.m[c * 3 + row] = m.m[row * 3 + c];
	return r;
}

static inline float mat3_determinant(mat3 m) {
	return
		m.m[0] * (m.m[4]*m.m[8] - m.m[7]*m.m[5]) -
		m.m[3] * (m.m[1]*m.m[8] - m.m[7]*m.m[2]) +
		m.m[6] * (m.m[1]*m.m[5] - m.m[4]*m.m[2]);
}

static inline mat3 mat3_inverse(mat3 m) {
	float det = mat3_determinant(m);
	if (fabsf(det) < 1e-8f) return mat3_identity();
	float inv_det = 1.0f / det;
	mat3 r;
	r.m[0] =  (m.m[4]*m.m[8] - m.m[7]*m.m[5]) * inv_det;
	r.m[1] = -(m.m[1]*m.m[8] - m.m[7]*m.m[2]) * inv_det;
	r.m[2] =  (m.m[1]*m.m[5] - m.m[4]*m.m[2]) * inv_det;
	r.m[3] = -(m.m[3]*m.m[8] - m.m[6]*m.m[5]) * inv_det;
	r.m[4] =  (m.m[0]*m.m[8] - m.m[6]*m.m[2]) * inv_det;
	r.m[5] = -(m.m[0]*m.m[5] - m.m[3]*m.m[2]) * inv_det;
	r.m[6] =  (m.m[3]*m.m[7] - m.m[6]*m.m[4]) * inv_det;
	r.m[7] = -(m.m[0]*m.m[7] - m.m[6]*m.m[1]) * inv_det;
	r.m[8] =  (m.m[0]*m.m[4] - m.m[3]*m.m[1]) * inv_det;
	return r;
}
/* --- mat4 --- */
static inline mat4 mat4_add(mat4 a, mat4 b) {
	mat4 r;
	for (int i = 0; i < 16; ++i) r.m[i] = a.m[i] + b.m[i];
	return r;
}
static inline mat4 mat4_sub(mat4 a, mat4 b) {
	mat4 r;
	for (int i = 0; i < 16; ++i) r.m[i] = a.m[i] - b.m[i];
	return r;
}
static inline mat4 mat4_mul_f(mat4 a, float s) {
	mat4 r;
	for (int i = 0; i < 16; ++i) r.m[i] = a.m[i] * s;
	return r;
}
static inline mat4 f_mul_mat4(float s, mat4 a) { return mat4_mul_f(a, s); }
static inline mat4 mat4_div_f(mat4 a, float s) { return mat4_mul_f(a, 1.0f / s); }

static inline vec4 mat4_mul_v4(const mat4* m, vec4 v) {
	return vec4_new(
		m->m[0]*v.x + m->m[4]*v.y + m->m[8]*v.z  + m->m[12]*v.w,
		m->m[1]*v.x + m->m[5]*v.y + m->m[9]*v.z  + m->m[13]*v.w,
		m->m[2]*v.x + m->m[6]*v.y + m->m[10]*v.z + m->m[14]*v.w,
		m->m[3]*v.x + m->m[7]*v.y + m->m[11]*v.z + m->m[15]*v.w
	);
}

static inline vec4 v4_mul_mat4(vec4 v, const mat4* m) {
	return vec4_new(
		v.x*m->m[0]  + v.y*m->m[1]  + v.z*m->m[2]  + v.w*m->m[3],
		v.x*m->m[4]  + v.y*m->m[5]  + v.z*m->m[6]  + v.w*m->m[7],
		v.x*m->m[8]  + v.y*m->m[9]  + v.z*m->m[10] + v.w*m->m[11],
		v.x*m->m[12] + v.y*m->m[13] + v.z*m->m[14] + v.w*m->m[15]
	);
}

static inline mat4 mat4_from_mat3(mat3 m) {
	mat4 r = mat4_identity();
	r.m[0] = m.m[0]; r.m[1] = m.m[1]; r.m[2]  = m.m[2];
	r.m[4] = m.m[3]; r.m[5] = m.m[4]; r.m[6]  = m.m[5];
	r.m[8] = m.m[6]; r.m[9] = m.m[7]; r.m[10] = m.m[8];
	return r;
}

static inline mat4 mat4_matrixCompMult(mat4 a, mat4 b) {
	mat4 r;
	for (int i = 0; i < 16; ++i) r.m[i] = a.m[i] * b.m[i];
	return r;
}

static inline mat4 mat4_outerProduct(vec4 c, vec4 r) {
	return mat4_cols(vec4_mul_f(c, r.x), vec4_mul_f(c, r.y), vec4_mul_f(c, r.z), vec4_mul_f(c, r.w));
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
			r.m[c * 4 + row] = (*m).m[row * 4 + c];
	return r;
}

static inline float mat4_determinant(const mat4* src) {
	const float* m = src->m;
	float c0 = m[5]*m[10]*m[15] - m[5]*m[11]*m[14] - m[9]*m[6]*m[15] + m[9]*m[7]*m[14] + m[13]*m[6]*m[11] - m[13]*m[7]*m[10];
	float c1 = -m[4]*m[10]*m[15] + m[4]*m[11]*m[14] + m[8]*m[6]*m[15] - m[8]*m[7]*m[14] - m[12]*m[6]*m[11] + m[12]*m[7]*m[10];
	float c2 = m[4]*m[9]*m[15]  - m[4]*m[11]*m[13] - m[8]*m[5]*m[15] + m[8]*m[7]*m[13] + m[12]*m[5]*m[11] - m[12]*m[7]*m[9];
	float c3 = -m[4]*m[9]*m[14]  + m[4]*m[10]*m[13] + m[8]*m[5]*m[14] - m[8]*m[6]*m[13] - m[12]*m[5]*m[10] + m[12]*m[6]*m[9];
	return m[0]*c0 + m[1]*c1 + m[2]*c2 + m[3]*c3;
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
	
