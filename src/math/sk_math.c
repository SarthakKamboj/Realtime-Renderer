/*
 * gfx_math.c - cglm-backed implementation of gfx_math.h
 *
 * This is the ONLY file that knows about cglm. To use a different math
 * backend, write another implementation of the functions declared in
 * gfx_math.h and swap this file out in your build.
 *
 * Build example:
 *   cc -c gfx_math.c -I/path/to/cglm/include
 *   (or link against an installed cglm: -lcglm)
 *
 * Optional compile-time switches (define before including cglm):
 *   CGLM_FORCE_LEFT_HANDED
 *   CGLM_FORCE_DEPTH_ZERO_TO_ONE   (Vulkan / D3D style clip space)
 */

#include "sk_math.h"

#include <string.h>
#include <cglm/cglm.h>

/* ========================================================================== */
/* Conversion helpers: sk_* <-> cglm                                          */
/*                                                                            */
/* cglm's mat4/vec4 types may carry SIMD alignment requirements, so we copy   */
/* into local cglm variables rather than casting pointers. Compilers reduce   */
/* these to a few register moves.                                             */
/* ========================================================================== */

static inline void load_v2(vec2 d, sk_vec2 s)
{
    d[0] = s.x;
    d[1] = s.y;
}

static inline void load_v3(vec3 d, sk_vec3 s)
{
    d[0] = s.x;
    d[1] = s.y;
    d[2] = s.z;
}

static inline void load_v4(vec4 d, sk_vec4 s)
{
    d[0] = s.x;
    d[1] = s.y;
    d[2] = s.z;
    d[3] = s.w;
}

static inline void load_m4(mat4 d, sk_mat4 s)
{
    memcpy(d, s.m, sizeof(s.m));
}

static inline sk_vec2 store_v2(const float *s)
{
    sk_vec2 r = { s[0], s[1] };
    return r;
}

static inline sk_vec3 store_v3(const float *s)
{
    sk_vec3 r = { s[0], s[1], s[2] };
    return r;
}

static inline sk_vec4 store_v4(const float *s)
{
    sk_vec4 r = { s[0], s[1], s[2], s[3] };
    return r;
}

static inline sk_mat4 store_m4(mat4 s)
{
    sk_mat4 r;
    memcpy(r.m, s, sizeof(r.m));
    return r;
}

/* ========================================================================== */
/* Scalar utilities                                                           */
/* ========================================================================== */

float sk_radians(float degrees)
{
    return glm_rad(degrees);
}

float sk_degrees(float radians)
{
    return glm_deg(radians);
}

float sk_clamp(float v, float lo, float hi)
{
    return glm_clamp(v, lo, hi);
}

float sk_lerp(float a, float b, float t)
{
    return glm_lerp(a, b, t);
}

float sk_min(float a, float b)
{
    return glm_min(a, b);
}

float sk_max(float a, float b)
{
    return glm_max(a, b);
}

/* ========================================================================== */
/* vec2                                                                       */
/* ========================================================================== */

sk_vec2 sk_vec2_add(sk_vec2 a, sk_vec2 b)
{
    vec2 A, B, D;

    load_v2(A, a);
    load_v2(B, b);
    glm_vec2_add(A, B, D);

    return store_v2(D);
}

sk_vec2 sk_vec2_sub(sk_vec2 a, sk_vec2 b)
{
    vec2 A, B, D;

    load_v2(A, a);
    load_v2(B, b);
    glm_vec2_sub(A, B, D);

    return store_v2(D);
}

sk_vec2 sk_vec2_mul(sk_vec2 a, sk_vec2 b)
{
    vec2 A, B, D;

    load_v2(A, a);
    load_v2(B, b);
    glm_vec2_mul(A, B, D);

    return store_v2(D);
}

sk_vec2 sk_vec2_scale(sk_vec2 v, float s)
{
    vec2 V, D;

    load_v2(V, v);
    glm_vec2_scale(V, s, D);

    return store_v2(D);
}

sk_vec2 sk_vec2_negate(sk_vec2 v)
{
    vec2 V, D;

    load_v2(V, v);
    glm_vec2_negate_to(V, D);

    return store_v2(D);
}

sk_vec2 sk_vec2_normalize(sk_vec2 v)
{
    vec2 V, D;

    load_v2(V, v);
    glm_vec2_normalize_to(V, D);

    return store_v2(D);
}

sk_vec2 sk_vec2_lerp(sk_vec2 a, sk_vec2 b, float t)
{
    /* Written by hand: glm_vec2_lerp is missing in some older cglm versions. */
    sk_vec2 r = {
        glm_lerp(a.x, b.x, t),
        glm_lerp(a.y, b.y, t)
    };

    return r;
}

float sk_vec2_dot(sk_vec2 a, sk_vec2 b)
{
    vec2 A, B;

    load_v2(A, a);
    load_v2(B, b);

    return glm_vec2_dot(A, B);
}

float sk_vec2_length(sk_vec2 v)
{
    vec2 V;

    load_v2(V, v);

    return glm_vec2_norm(V);
}

float sk_vec2_length_sq(sk_vec2 v)
{
    vec2 V;

    load_v2(V, v);

    return glm_vec2_norm2(V);
}

float sk_vec2_distance(sk_vec2 a, sk_vec2 b)
{
    vec2 A, B;

    load_v2(A, a);
    load_v2(B, b);

    return glm_vec2_distance(A, B);
}

/* ========================================================================== */
/* vec3                                                                       */
/* ========================================================================== */

sk_vec3 sk_vec3_add(sk_vec3 a, sk_vec3 b)
{
    vec3 A, B, D;

    load_v3(A, a);
    load_v3(B, b);
    glm_vec3_add(A, B, D);

    return store_v3(D);
}

sk_vec3 sk_vec3_sub(sk_vec3 a, sk_vec3 b)
{
    vec3 A, B, D;

    load_v3(A, a);
    load_v3(B, b);
    glm_vec3_sub(A, B, D);

    return store_v3(D);
}

sk_vec3 sk_vec3_mul(sk_vec3 a, sk_vec3 b)
{
    vec3 A, B, D;

    load_v3(A, a);
    load_v3(B, b);
    glm_vec3_mul(A, B, D);

    return store_v3(D);
}

sk_vec3 sk_vec3_scale(sk_vec3 v, float s)
{
    vec3 V, D;

    load_v3(V, v);
    glm_vec3_scale(V, s, D);

    return store_v3(D);
}

sk_vec3 sk_vec3_negate(sk_vec3 v)
{
    vec3 V, D;

    load_v3(V, v);
    glm_vec3_negate_to(V, D);

    return store_v3(D);
}

sk_vec3 sk_vec3_cross(sk_vec3 a, sk_vec3 b)
{
    vec3 A, B, D;

    load_v3(A, a);
    load_v3(B, b);
    glm_vec3_cross(A, B, D);

    return store_v3(D);
}

sk_vec3 sk_vec3_normalize(sk_vec3 v)
{
    vec3 V, D;

    load_v3(V, v);
    glm_vec3_normalize_to(V, D);

    return store_v3(D);
}

sk_vec3 sk_vec3_lerp(sk_vec3 a, sk_vec3 b, float t)
{
    vec3 A, B, D;

    load_v3(A, a);
    load_v3(B, b);
    glm_vec3_lerp(A, B, t, D);

    return store_v3(D);
}

sk_vec3 sk_vec3_reflect(sk_vec3 incident, sk_vec3 normal)
{
    /* r = i - 2 * dot(n, i) * n   (n is expected to be normalized) */
    float d = sk_vec3_dot(normal, incident);

    return sk_vec3_sub(incident, sk_vec3_scale(normal, 2.0f * d));
}

float sk_vec3_dot(sk_vec3 a, sk_vec3 b)
{
    vec3 A, B;

    load_v3(A, a);
    load_v3(B, b);

    return glm_vec3_dot(A, B);
}

float sk_vec3_length(sk_vec3 v)
{
    vec3 V;

    load_v3(V, v);

    return glm_vec3_norm(V);
}

float sk_vec3_length_sq(sk_vec3 v)
{
    vec3 V;

    load_v3(V, v);

    return glm_vec3_norm2(V);
}

float sk_vec3_distance(sk_vec3 a, sk_vec3 b)
{
    vec3 A, B;

    load_v3(A, a);
    load_v3(B, b);

    return glm_vec3_distance(A, B);
}

/* ========================================================================== */
/* vec4                                                                       */
/* ========================================================================== */

sk_vec4 sk_vec4_add(sk_vec4 a, sk_vec4 b)
{
    vec4 A, B, D;

    load_v4(A, a);
    load_v4(B, b);
    glm_vec4_add(A, B, D);

    return store_v4(D);
}

sk_vec4 sk_vec4_sub(sk_vec4 a, sk_vec4 b)
{
    vec4 A, B, D;

    load_v4(A, a);
    load_v4(B, b);
    glm_vec4_sub(A, B, D);

    return store_v4(D);
}

sk_vec4 sk_vec4_mul(sk_vec4 a, sk_vec4 b)
{
    vec4 A, B, D;

    load_v4(A, a);
    load_v4(B, b);
    glm_vec4_mul(A, B, D);

    return store_v4(D);
}

sk_vec4 sk_vec4_scale(sk_vec4 v, float s)
{
    vec4 V, D;

    load_v4(V, v);
    glm_vec4_scale(V, s, D);

    return store_v4(D);
}

sk_vec4 sk_vec4_normalize(sk_vec4 v)
{
    vec4 V, D;

    load_v4(V, v);
    glm_vec4_normalize_to(V, D);

    return store_v4(D);
}

sk_vec4 sk_vec4_lerp(sk_vec4 a, sk_vec4 b, float t)
{
    vec4 A, B, D;

    load_v4(A, a);
    load_v4(B, b);
    glm_vec4_lerp(A, B, t, D);

    return store_v4(D);
}

float sk_vec4_dot(sk_vec4 a, sk_vec4 b)
{
    vec4 A, B;

    load_v4(A, a);
    load_v4(B, b);

    return glm_vec4_dot(A, B);
}

float sk_vec4_length(sk_vec4 v)
{
    vec4 V;

    load_v4(V, v);

    return glm_vec4_norm(V);
}

/* ========================================================================== */
/* mat4 - basic operations                                                    */
/* ========================================================================== */

sk_mat4 sk_mat4_identity(void)
{
    mat4 D;

    glm_mat4_identity(D);

    return store_m4(D);
}

sk_mat4 sk_mat4_mul(sk_mat4 a, sk_mat4 b)
{
    mat4 A, B, D;

    load_m4(A, a);
    load_m4(B, b);
    glm_mat4_mul(A, B, D);

    return store_m4(D);
}

sk_mat4 sk_mat4_transpose(sk_mat4 m)
{
    mat4 M, D;

    load_m4(M, m);
    glm_mat4_transpose_to(M, D);

    return store_m4(D);
}

sk_mat4 sk_mat4_inverse(sk_mat4 m)
{
    mat4 M, D;

    load_m4(M, m);
    glm_mat4_inv(M, D);

    return store_m4(D);
}

float sk_mat4_determinant(sk_mat4 m)
{
    mat4 M;

    load_m4(M, m);

    return glm_mat4_det(M);
}

/* ========================================================================== */
/* mat4 - standalone transforms                                               */
/* ========================================================================== */

sk_mat4 sk_mat4_from_translation(sk_vec3 t)
{
    mat4 D;
    vec3 T;

    load_v3(T, t);
    glm_translate_make(D, T);

    return store_m4(D);
}

sk_mat4 sk_mat4_from_rotation(float angle, sk_vec3 axis)
{
    mat4 D;
    vec3 A;

    load_v3(A, axis);
    glm_rotate_make(D, angle, A);

    return store_m4(D);
}

sk_mat4 sk_mat4_from_scale(sk_vec3 s)
{
    mat4 D;
    vec3 S;

    load_v3(S, s);
    glm_scale_make(D, S);

    return store_m4(D);
}

/* ========================================================================== */
/* mat4 - post-multiplying transforms                                         */
/*                                                                            */
/* cglm applies these in place; we copy first to keep value semantics.        */
/* ========================================================================== */

sk_mat4 sk_mat4_translate(sk_mat4 m, sk_vec3 t)
{
    mat4 M;
    vec3 T;

    load_m4(M, m);
    load_v3(T, t);
    glm_translate(M, T);

    return store_m4(M);
}

sk_mat4 sk_mat4_rotate(sk_mat4 m, float angle, sk_vec3 axis)
{
    mat4 M;
    vec3 A;

    load_m4(M, m);
    load_v3(A, axis);
    glm_rotate(M, angle, A);

    return store_m4(M);
}

sk_mat4 sk_mat4_scale(sk_mat4 m, sk_vec3 s)
{
    mat4 M;
    vec3 S;

    load_m4(M, m);
    load_v3(S, s);
    glm_scale(M, S);

    return store_m4(M);
}

/* ========================================================================== */
/* mat4 - camera / projection                                                 */
/* ========================================================================== */

sk_mat4 sk_mat4_perspective(float fovy, float aspect, float near_z, float far_z)
{
    mat4 D;

    glm_perspective(fovy, aspect, near_z, far_z, D);

    return store_m4(D);
}

sk_mat4 sk_mat4_ortho(float left, float right, float bottom, float top,
                      float near_z, float far_z)
{
    mat4 D;

    glm_ortho(left, right, bottom, top, near_z, far_z, D);

    return store_m4(D);
}

sk_mat4 sk_mat4_look_at(sk_vec3 eye, sk_vec3 center, sk_vec3 up)
{
    mat4 D;
    vec3 E, C, U;

    load_v3(E, eye);
    load_v3(C, center);
    load_v3(U, up);
    glm_lookat(E, C, U, D);

    return store_m4(D);
}

/* ========================================================================== */
/* mat4 - matrix * vector                                                     */
/* ========================================================================== */

sk_vec4 sk_mat4_mul_vec4(sk_mat4 m, sk_vec4 v)
{
    mat4 M;
    vec4 V, D;

    load_m4(M, m);
    load_v4(V, v);
    glm_mat4_mulv(M, V, D);

    return store_v4(D);
}

sk_vec3 sk_mat4_transform_point(sk_mat4 m, sk_vec3 p)
{
    mat4 M;
    vec3 P, D;

    load_m4(M, m);
    load_v3(P, p);
    glm_mat4_mulv3(M, P, 1.0f, D);

    return store_v3(D);
}

sk_vec3 sk_mat4_transform_direction(sk_mat4 m, sk_vec3 d)
{
    mat4 M;
    vec3 P, D;

    load_m4(M, m);
    load_v3(P, d);
    glm_mat4_mulv3(M, P, 0.0f, D);

    return store_v3(D);
}