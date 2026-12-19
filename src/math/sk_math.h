#ifndef SK_MATH_H
#define SK_MATH_H

/* ========================================================================== */
/* Constants                                                                  */
/* ========================================================================== */

#define SK_PI       3.14159265358979323846f
#define SK_TWO_PI   6.28318530717958647692f
#define SK_HALF_PI  1.57079632679489661923f
#define SK_EPSILON  1e-6f

/* ========================================================================== */
/* Types                                                                      */
/* ========================================================================== */

typedef struct sk_vec2 {
    float x, y;
} sk_vec2;

typedef struct sk_vec3 {
    float x, y, z;
} sk_vec3;

typedef struct sk_vec4 {
    float x, y, z, w;
} sk_vec4;

/* Column-major: element (row r, column c) is m[c * 4 + r]. */
typedef struct sk_mat4 {
    float m[16];
} sk_mat4;

/* ========================================================================== */
/* Constructors (backend independent, trivially inlined)                      */
/* ========================================================================== */

static inline sk_vec2 sk_vec2_make(float x, float y)
{
    sk_vec2 v = { x, y };
    return v;
}

static inline sk_vec3 sk_vec3_make(float x, float y, float z)
{
    sk_vec3 v = { x, y, z };
    return v;
}

static inline sk_vec4 sk_vec4_make(float x, float y, float z, float w)
{
    sk_vec4 v = { x, y, z, w };
    return v;
}

static inline sk_vec4 sk_vec4_from_vec3(sk_vec3 v, float w)
{
    sk_vec4 r = { v.x, v.y, v.z, w };
    return r;
}

static inline sk_vec3 sk_vec3_from_vec4(sk_vec4 v)
{
    sk_vec3 r = { v.x, v.y, v.z };
    return r;
}

/* ========================================================================== */
/* Scalar utilities                                                           */
/* ========================================================================== */

float sk_radians(float degrees);
float sk_degrees(float radians);
float sk_clamp(float v, float lo, float hi);
float sk_lerp(float a, float b, float t);
float sk_min(float a, float b);
float sk_max(float a, float b);

/* ========================================================================== */
/* vec2                                                                       */
/* ========================================================================== */

sk_vec2 sk_vec2_add(sk_vec2 a, sk_vec2 b);
sk_vec2 sk_vec2_sub(sk_vec2 a, sk_vec2 b);
sk_vec2 sk_vec2_mul(sk_vec2 a, sk_vec2 b);          /* component-wise */
sk_vec2 sk_vec2_scale(sk_vec2 v, float s);
sk_vec2 sk_vec2_negate(sk_vec2 v);
sk_vec2 sk_vec2_normalize(sk_vec2 v);
sk_vec2 sk_vec2_lerp(sk_vec2 a, sk_vec2 b, float t);

float   sk_vec2_dot(sk_vec2 a, sk_vec2 b);
float   sk_vec2_length(sk_vec2 v);
float   sk_vec2_length_sq(sk_vec2 v);
float   sk_vec2_distance(sk_vec2 a, sk_vec2 b);

/* ========================================================================== */
/* vec3                                                                       */
/* ========================================================================== */

sk_vec3 sk_vec3_add(sk_vec3 a, sk_vec3 b);
sk_vec3 sk_vec3_sub(sk_vec3 a, sk_vec3 b);
sk_vec3 sk_vec3_mul(sk_vec3 a, sk_vec3 b);          /* component-wise */
sk_vec3 sk_vec3_scale(sk_vec3 v, float s);
sk_vec3 sk_vec3_negate(sk_vec3 v);
sk_vec3 sk_vec3_cross(sk_vec3 a, sk_vec3 b);
sk_vec3 sk_vec3_normalize(sk_vec3 v);
sk_vec3 sk_vec3_lerp(sk_vec3 a, sk_vec3 b, float t);
sk_vec3 sk_vec3_reflect(sk_vec3 incident, sk_vec3 normal);

float   sk_vec3_dot(sk_vec3 a, sk_vec3 b);
float   sk_vec3_length(sk_vec3 v);
float   sk_vec3_length_sq(sk_vec3 v);
float   sk_vec3_distance(sk_vec3 a, sk_vec3 b);

/* ========================================================================== */
/* vec4                                                                       */
/* ========================================================================== */

sk_vec4 sk_vec4_add(sk_vec4 a, sk_vec4 b);
sk_vec4 sk_vec4_sub(sk_vec4 a, sk_vec4 b);
sk_vec4 sk_vec4_mul(sk_vec4 a, sk_vec4 b);          /* component-wise */
sk_vec4 sk_vec4_scale(sk_vec4 v, float s);
sk_vec4 sk_vec4_normalize(sk_vec4 v);
sk_vec4 sk_vec4_lerp(sk_vec4 a, sk_vec4 b, float t);

float   sk_vec4_dot(sk_vec4 a, sk_vec4 b);
float   sk_vec4_length(sk_vec4 v);

/* ========================================================================== */
/* mat4                                                                       */
/* ========================================================================== */

/* Basic operations */
sk_mat4 sk_mat4_identity(void);
sk_mat4 sk_mat4_mul(sk_mat4 a, sk_mat4 b);          /* a * b */
sk_mat4 sk_mat4_transpose(sk_mat4 m);
sk_mat4 sk_mat4_inverse(sk_mat4 m);
float   sk_mat4_determinant(sk_mat4 m);

/* Standalone transform matrices */
sk_mat4 sk_mat4_from_translation(sk_vec3 t);
sk_mat4 sk_mat4_from_rotation(float angle, sk_vec3 axis);
sk_mat4 sk_mat4_from_scale(sk_vec3 s);

/* Post-multiplying transforms: result = m * T */
sk_mat4 sk_mat4_translate(sk_mat4 m, sk_vec3 t);
sk_mat4 sk_mat4_rotate(sk_mat4 m, float angle, sk_vec3 axis);
sk_mat4 sk_mat4_scale(sk_mat4 m, sk_vec3 s);

/* Camera / projection */
sk_mat4 sk_mat4_perspective(float fovy, float aspect, float near_z, float far_z);
sk_mat4 sk_mat4_ortho(float left, float right, float bottom, float top,
                      float near_z, float far_z);
sk_mat4 sk_mat4_look_at(sk_vec3 eye, sk_vec3 center, sk_vec3 up);

/* Matrix-vector products */
sk_vec4 sk_mat4_mul_vec4(sk_mat4 m, sk_vec4 v);
sk_vec3 sk_mat4_transform_point(sk_mat4 m, sk_vec3 p);      /* w = 1 */
sk_vec3 sk_mat4_transform_direction(sk_mat4 m, sk_vec3 d);  /* w = 0 */

#endif /* SK_MATH_H */