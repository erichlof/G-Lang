#ifndef GLANG_RUNTIME_H
#define GLANG_RUNTIME_H

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include <math.h>

/* ============================================================================
 * 1. CONFIGURATION & DATA STACK CONSTANTS
 * ============================================================================ */

#ifndef GLANG_DATA_STACK_SIZE
#define GLANG_DATA_STACK_SIZE (16 * 1024 * 1024) /* 16 MB Default Data Stack */
#endif

#ifndef GLANG_STACK_ALIGN
#define GLANG_STACK_ALIGN 16
#endif

/* ============================================================================
 * 2. GLSL-STYLE VECTOR & MATRIX TYPES
 * ============================================================================ */

typedef struct { float x, y; } vec2;
typedef struct { float x, y, z; } vec3;
typedef struct { float x, y, z, w; } vec4;

typedef struct { int32_t x, y; } ivec2;
typedef struct { int32_t x, y, z; } ivec3;
typedef struct { int32_t x, y, z, w; } ivec4;

typedef struct { uint32_t x, y; } uvec2;
typedef struct { uint32_t x, y, z; } uvec3;
typedef struct { uint32_t x, y, z, w; } uvec4;

typedef struct { bool x, y; } bvec2;
typedef struct { bool x, y, z; } bvec3;
typedef struct { bool x, y, z, w; } bvec4;

/* Column-major matrices matching OpenGL / GLSL memory layout */
typedef struct { float m[4]; } mat2;
typedef struct { float m[9]; } mat3;
typedef struct { float m[16]; } mat4;

/* Float Vector Constructors */
static inline vec2 vec2_new(float x, float y) { vec2 v = {x, y}; return v; }
static inline vec3 vec3_new(float x, float y, float z) { vec3 v = {x, y, z}; return v; }
static inline vec4 vec4_new(float x, float y, float z, float w) { vec4 v = {x, y, z, w}; return v; }

/* Signed Int Vector Constructors */
static inline ivec2 ivec2_new(int32_t x, int32_t y) { ivec2 v = {x, y}; return v; }
static inline ivec3 ivec3_new(int32_t x, int32_t y, int32_t z) { ivec3 v = {x, y, z}; return v; }
static inline ivec4 ivec4_new(int32_t x, int32_t y, int32_t z, int32_t w) { ivec4 v = {x, y, z, w}; return v; }
static inline ivec2 ivec2_splat(int32_t s) { return ivec2_new(s, s); }
static inline ivec3 ivec3_splat(int32_t s) { return ivec3_new(s, s, s); }
static inline ivec4 ivec4_splat(int32_t s) { return ivec4_new(s, s, s, s); }

/* Unsigned Int Vector Constructors */
static inline uvec2 uvec2_new(uint32_t x, uint32_t y) { uvec2 v = {x, y}; return v; }
static inline uvec3 uvec3_new(uint32_t x, uint32_t y, uint32_t z) { uvec3 v = {x, y, z}; return v; }
static inline uvec4 uvec4_new(uint32_t x, uint32_t y, uint32_t z, uint32_t w) { uvec4 v = {x, y, z, w}; return v; }
static inline uvec2 uvec2_splat(uint32_t s) { return uvec2_new(s, s); }
static inline uvec3 uvec3_splat(uint32_t s) { return uvec3_new(s, s, s); }
static inline uvec4 uvec4_splat(uint32_t s) { return uvec4_new(s, s, s, s); }

/* Boolean Vector Constructors */
static inline bvec2 bvec2_new(bool x, bool y) { bvec2 v = {x, y}; return v; }
static inline bvec3 bvec3_new(bool x, bool y, bool z) { bvec3 v = {x, y, z}; return v; }
static inline bvec4 bvec4_new(bool x, bool y, bool z, bool w) { bvec4 v = {x, y, z, w}; return v; }
static inline bvec2 bvec2_splat(bool s) { return bvec2_new(s, s); }
static inline bvec3 bvec3_splat(bool s) { return bvec3_new(s, s, s); }
static inline bvec4 bvec4_splat(bool s) { return bvec4_new(s, s, s, s); }

/* Vector Math Helpers */
static inline vec2 vec2_add(vec2 a, vec2 b) { return vec2_new(a.x + b.x, a.y + b.y); }
static inline vec2 vec2_sub(vec2 a, vec2 b) { return vec2_new(a.x - b.x, a.y - b.y); }
static inline vec2 vec2_mul(vec2 a, float s) { return vec2_new(a.x * s, a.y * s); }
static inline float vec2_dot(vec2 a, vec2 b) { return a.x * b.x + a.y * b.y; }
static inline float vec2_length(vec2 v) { return sqrtf(vec2_dot(v, v)); }
static inline vec2 vec2_normalize(vec2 v) {
	float len = vec2_length(v);
	return len > 1e-6f ? vec2_mul(v, 1.0f / len) : vec2_new(0.0f, 0.0f);
}

static inline vec3 vec3_add(vec3 a, vec3 b) { return vec3_new(a.x + b.x, a.y + b.y, a.z + b.z); }
static inline vec3 vec3_sub(vec3 a, vec3 b) { return vec3_new(a.x - b.x, a.y - b.y, a.z - b.z); }
static inline vec3 vec3_mul(vec3 a, float s) { return vec3_new(a.x * s, a.y * s, a.z * s); }
static inline float vec3_dot(vec3 a, vec3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
static inline vec3 vec3_cross(vec3 a, vec3 b) {
	return vec3_new(
		a.y * b.z - a.z * b.y,
		a.z * b.x - a.x * b.z,
		a.x * b.y - a.y * b.x
	);
}
static inline float vec3_length(vec3 v) { return sqrtf(vec3_dot(v, v)); }
static inline vec3 vec3_normalize(vec3 v) {
	float len = vec3_length(v);
	return len > 1e-6f ? vec3_mul(v, 1.0f / len) : vec3_new(0.0f, 0.0f, 0.0f);
}

/* Matrix Constructors & Column Helpers */
static inline mat2 mat2_identity(void) {
	mat2 res;
	memset(res.m, 0, sizeof(res.m));
	res.m[0] = 1.0f; res.m[3] = 1.0f;
	return res;
}

static inline mat2 mat2_diag(float d) {
	mat2 res;
	memset(res.m, 0, sizeof(res.m));
	res.m[0] = d; res.m[3] = d;
	return res;
}

static inline mat2 mat2_cols(vec2 c0, vec2 c1) {
	mat2 res;
	res.m[0] = c0.x; res.m[1] = c0.y;
	res.m[2] = c1.x; res.m[3] = c1.y;
	return res;
}

static inline vec2 mat2_get_col(mat2 m, int32_t col) {
	return vec2_new(m.m[col * 2 + 0], m.m[col * 2 + 1]);
}

static inline void mat2_set_col(mat2* m, int32_t col, vec2 v) {
	m->m[col * 2 + 0] = v.x;
	m->m[col * 2 + 1] = v.y;
}

static inline mat3 mat3_identity(void) {
	mat3 res;
	memset(res.m, 0, sizeof(res.m));
	res.m[0] = 1.0f; res.m[4] = 1.0f; res.m[8] = 1.0f;
	return res;
}

static inline mat3 mat3_diag(float d) {
	mat3 res;
	memset(res.m, 0, sizeof(res.m));
	res.m[0] = d; res.m[4] = d; res.m[8] = d;
	return res;
}

static inline mat3 mat3_cols(vec3 c0, vec3 c1, vec3 c2) {
	mat3 res;
	res.m[0] = c0.x; res.m[1] = c0.y; res.m[2] = c0.z;
	res.m[3] = c1.x; res.m[4] = c1.y; res.m[5] = c1.z;
	res.m[6] = c2.x; res.m[7] = c2.y; res.m[8] = c2.z;
	return res;
}

static inline vec3 mat3_get_col(mat3 m, int32_t col) {
	return vec3_new(m.m[col * 3 + 0], m.m[col * 3 + 1], m.m[col * 3 + 2]);
}

static inline void mat3_set_col(mat3* m, int32_t col, vec3 v) {
	m->m[col * 3 + 0] = v.x;
	m->m[col * 3 + 1] = v.y;
	m->m[col * 3 + 2] = v.z;
}

static inline mat4 mat4_identity(void) {
	mat4 res;
	memset(res.m, 0, sizeof(res.m));
	res.m[0] = 1.0f; res.m[5] = 1.0f; res.m[10] = 1.0f; res.m[15] = 1.0f;
	return res;
}

static inline mat4 mat4_diag(float d) {
	mat4 res;
	memset(res.m, 0, sizeof(res.m));
	res.m[0] = d; res.m[5] = d; res.m[10] = d; res.m[15] = d;
	return res;
}

static inline mat4 mat4_cols(vec4 c0, vec4 c1, vec4 c2, vec4 c3) {
	mat4 res;
	res.m[0]  = c0.x; res.m[1]  = c0.y; res.m[2]  = c0.z; res.m[3]  = c0.w;
	res.m[4]  = c1.x; res.m[5]  = c1.y; res.m[6]  = c1.z; res.m[7]  = c1.w;
	res.m[8]  = c2.x; res.m[9]  = c2.y; res.m[10] = c2.z; res.m[11] = c2.w;
	res.m[12] = c3.x; res.m[13] = c3.y; res.m[14] = c3.z; res.m[15] = c3.w;
	return res;
}

static inline vec4 mat4_get_col(mat4 m, int32_t col) {
	return vec4_new(m.m[col * 4 + 0], m.m[col * 4 + 1], m.m[col * 4 + 2], m.m[col * 4 + 3]);
}

static inline void mat4_set_col(mat4* m, int32_t col, vec4 v) {
	m->m[col * 4 + 0] = v.x;
	m->m[col * 4 + 1] = v.y;
	m->m[col * 4 + 2] = v.z;
	m->m[col * 4 + 3] = v.w;
}

static inline mat4 mat4_mul(mat4 a, mat4 b) {
	mat4 res;
	for (int col = 0; col < 4; ++col) {
		for (int row = 0; row < 4; ++row) {
			res.m[col * 4 + row] =
				a.m[0 * 4 + row] * b.m[col * 4 + 0] +
				a.m[1 * 4 + row] * b.m[col * 4 + 1] +
				a.m[2 * 4 + row] * b.m[col * 4 + 2] +
				a.m[3 * 4 + row] * b.m[col * 4 + 3];
		}
	}
	return res;
}

/* ============================================================================
 * 2B. BORROWED SLICE TYPES (link T[])
 * ============================================================================ */

#define GLANG_DEFINE_SLICE(T, NAME) \
    typedef struct {                \
        T*     data;                \
        size_t len;                 \
    } gl_slice_##NAME

GLANG_DEFINE_SLICE(bool,        bool);
GLANG_DEFINE_SLICE(int32_t,     int);
GLANG_DEFINE_SLICE(uint32_t,    uint);
GLANG_DEFINE_SLICE(uint64_t,    uint64);
GLANG_DEFINE_SLICE(float,       float);
GLANG_DEFINE_SLICE(const char*, string);
GLANG_DEFINE_SLICE(vec2,        vec2);
GLANG_DEFINE_SLICE(vec3,        vec3);
GLANG_DEFINE_SLICE(vec4,        vec4);
GLANG_DEFINE_SLICE(ivec2,       ivec2);
GLANG_DEFINE_SLICE(ivec3,       ivec3);
GLANG_DEFINE_SLICE(ivec4,       ivec4);
GLANG_DEFINE_SLICE(uvec2,       uvec2);
GLANG_DEFINE_SLICE(uvec3,       uvec3);
GLANG_DEFINE_SLICE(uvec4,       uvec4);
GLANG_DEFINE_SLICE(bvec2,       bvec2);
GLANG_DEFINE_SLICE(bvec3,       bvec3);
GLANG_DEFINE_SLICE(bvec4,       bvec4);
GLANG_DEFINE_SLICE(mat2,        mat2);
GLANG_DEFINE_SLICE(mat3,        mat3);
GLANG_DEFINE_SLICE(mat4,        mat4);

static inline void glang_check_slice_bounds(size_t start, size_t end, size_t len) {
    if (start > end || end > len) {
        fprintf(stderr, "[G-Lang Fatal] Invalid slice range [%zu..%zu] for length %zu.\n", start, end, len);
        exit(EXIT_FAILURE);
    }
}


/* ============================================================================
 * 3. VIRTUAL DATA STACK (GOOSE-INSPIRED LINEAR STACK MEMORY)
 * ============================================================================ */

typedef struct {
	uint8_t* base;
	size_t   capacity;
	size_t   top;
} GlangDataStack;

static GlangDataStack g_dstack = { NULL, 0, 0 };

static inline size_t glang_align_up(size_t val, size_t align) {
	return (val + (align - 1)) & ~(align - 1);
}

static inline void glang_stack_init(size_t capacity_bytes) {
	if (g_dstack.base != NULL) return;
	g_dstack.capacity = capacity_bytes > 0 ? capacity_bytes : GLANG_DATA_STACK_SIZE;
	g_dstack.base = (uint8_t*)malloc(g_dstack.capacity);
	if (!g_dstack.base) {
		fprintf(stderr, "[G-Lang Fatal] Failed to allocate %zu bytes for Data Stack.\n", g_dstack.capacity);
		exit(EXIT_FAILURE);
	}
	g_dstack.top = 0;
}

static inline void glang_stack_shutdown(void) {
	if (g_dstack.base) {
		free(g_dstack.base);
		g_dstack.base = NULL;
		g_dstack.capacity = 0;
		g_dstack.top = 0;
	}
}

/* Save & restore stack frame markers on scope entry/exit */
static inline size_t glang_stack_save(void) {
	return g_dstack.top;
}

static inline void glang_stack_restore(size_t saved_top) {
	if (saved_top > g_dstack.top) {
		fprintf(stderr, "[G-Lang Fatal] Invalid stack frame restore (%zu > %zu).\n", saved_top, g_dstack.top);
		exit(EXIT_FAILURE);
	}
	g_dstack.top = saved_top;
}

/* Raw aligned allocation at the top of the Data Stack */
static inline void* glang_stack_alloc(size_t bytes) {
	size_t aligned_top = glang_align_up(g_dstack.top, GLANG_STACK_ALIGN);
	if (aligned_top + bytes > g_dstack.capacity) {
		fprintf(stderr, "[G-Lang Fatal] Data Stack overflow! Requested %zu bytes (used %zu / %zu).\n",
				bytes, aligned_top, g_dstack.capacity);
		exit(EXIT_FAILURE);
	}
	void* ptr = g_dstack.base + aligned_top;
	g_dstack.top = aligned_top + bytes;
	return ptr;
}

/* ============================================================================
 * 4. DYNAMIC STACK ARRAYS (.push(), .pop(), .len)
 * ============================================================================
 * Dynamic stack arrays live on the Data Stack. Pushing grows the array at the
 * top of the Data Stack (or relocates it to the top if another allocation sits
 * above it). Because relocations can move the buffer, the transpiler enforces
 * at compile time that no active `link` points into an array during mutation.
 * ============================================================================ */

typedef struct {
	void*  data;
	size_t len;
	size_t cap;
	size_t elem_size;
} GlangStackArray;

static inline GlangStackArray glang_sarray_new(size_t elem_size, size_t initial_cap) {
	GlangStackArray arr;
	arr.elem_size = elem_size;
	arr.len = 0;
	arr.cap = initial_cap > 0 ? initial_cap : 8;
	arr.data = glang_stack_alloc(arr.cap * elem_size);
	return arr;
}

static inline void glang_sarray_ensure_cap(GlangStackArray* arr, size_t needed) {
	if (needed <= arr->cap) return;

	size_t new_cap = arr->cap > 0 ? arr->cap * 2 : 8;
	while (new_cap < needed) new_cap *= 2;

	size_t old_bytes = arr->cap * arr->elem_size;
	size_t new_bytes = new_cap * arr->elem_size;

	/* Check if this array is currently the topmost allocation on the Data Stack */
	uint8_t* arr_end = (uint8_t*)arr->data + old_bytes;
	uint8_t* stack_top_ptr = g_dstack.base + g_dstack.top;

	if (arr_end == stack_top_ptr) {
		/* Extend in-place at the top of the Data Stack */
		size_t extra_bytes = new_bytes - old_bytes;
		if (g_dstack.top + extra_bytes > g_dstack.capacity) {
			fprintf(stderr, "[G-Lang Fatal] Data Stack overflow during array push.\n");
			exit(EXIT_FAILURE);
		}
		g_dstack.top += extra_bytes;
		arr->cap = new_cap;
	} else {
		/* Allocate new buffer at top of Data Stack and copy existing elements */
		void* new_data = glang_stack_alloc(new_bytes);
		if (arr->len > 0 && arr->data != NULL) {
			memcpy(new_data, arr->data, arr->len * arr->elem_size);
		}
		arr->data = new_data;
		arr->cap = new_cap;
	}
}

static inline void glang_sarray_push_raw(GlangStackArray* arr, const void* elem_ptr) {
	glang_sarray_ensure_cap(arr, arr->len + 1);
	uint8_t* dst = (uint8_t*)arr->data + (arr->len * arr->elem_size);
	memcpy(dst, elem_ptr, arr->elem_size);
	arr->len++;
}

static inline void glang_sarray_pop_raw(GlangStackArray* arr, void* out_elem_ptr) {
	if (arr->len == 0) {
		fprintf(stderr, "[G-Lang Fatal] Attempted .pop() on an empty stack array!\n");
		exit(EXIT_FAILURE);
	}
	arr->len--;
	if (out_elem_ptr != NULL) {
		uint8_t* src = (uint8_t*)arr->data + (arr->len * arr->elem_size);
		memcpy(out_elem_ptr, src, arr->elem_size);
	}
	/* Reclaim stack bytes if this array sits at the very top of the Data Stack */
	size_t cap_bytes = arr->cap * arr->elem_size;
	if ((uint8_t*)arr->data + cap_bytes == g_dstack.base + g_dstack.top) {
		/* Keep capacity reserved or shrink only on scope exit for O(1) push/pop */
	}
}

static inline void* glang_sarray_at_raw(GlangStackArray* arr, size_t index) {
	if (index >= arr->len) {
		fprintf(stderr, "[G-Lang Fatal] Stack array index out of bounds (%zu >= %zu).\n", index, arr->len);
		exit(EXIT_FAILURE);
	}
	return (uint8_t*)arr->data + (index * arr->elem_size);
}

/* Type-safe macros emitted by glangc.py */
#define GLANG_SARRAY_NEW(T, cap)       glang_sarray_new(sizeof(T), (cap))
#define GLANG_SARRAY_PUSH(arr, T, val) do { T _tmp = (val); glang_sarray_push_raw(&(arr), &_tmp); } while (0)
#define GLANG_SARRAY_POP(arr, T)       ({ T _out; glang_sarray_pop_raw(&(arr), &_out); _out; })
#define GLANG_SARRAY_POP_VOID(arr)     glang_sarray_pop_raw(&(arr), NULL)
#define GLANG_SARRAY_GET(arr, T, idx)  (*(T*)glang_sarray_at_raw(&(arr), (idx)))
#define GLANG_SARRAY_PTR(arr, T, idx)  ((T*)glang_sarray_at_raw(&(arr), (idx)))
#define GLANG_SARRAY_LEN(arr)          ((arr).len)

#endif /* GLANG_RUNTIME_H */
