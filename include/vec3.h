#ifndef VEC3_H
#define VEC3_H

#include <math.h>

/* ========================================================================= */
/*  Vec3 - Estrutura basica de vetor 3D (interface obrigatoria do projeto)    */
/* ========================================================================= */

typedef struct {
    float x, y, z;
} Vec3;

static inline Vec3 vec3_create(float x, float y, float z) {
    Vec3 v = {x, y, z};
    return v;
}

static inline Vec3 vec3_add(Vec3 a, Vec3 b) {
    return vec3_create(a.x + b.x, a.y + b.y, a.z + b.z);
}

static inline Vec3 vec3_sub(Vec3 a, Vec3 b) {
    return vec3_create(a.x - b.x, a.y - b.y, a.z - b.z);
}

static inline Vec3 vec3_scale(Vec3 v, float s) {
    return vec3_create(v.x * s, v.y * s, v.z * s);
}

static inline float vec3_dot(Vec3 a, Vec3 b) {
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

static inline Vec3 vec3_cross(Vec3 a, Vec3 b) {
    return vec3_create(
        a.y * b.z - a.z * b.y,
        a.z * b.x - a.x * b.z,
        a.x * b.y - a.y * b.x
    );
}

static inline float vec3_length(Vec3 v) {
    return sqrtf(v.x * v.x + v.y * v.y + v.z * v.z);
}

static inline float vec3_length_sq(Vec3 v) {
    return v.x * v.x + v.y * v.y + v.z * v.z;
}

static inline Vec3 vec3_normalize(Vec3 v) {
    float len = vec3_length(v);
    if (len < 1e-8f) return vec3_create(0, 0, 0);
    return vec3_scale(v, 1.0f / len);
}

static inline Vec3 vec3_lerp(Vec3 a, Vec3 b, float t) {
    return vec3_add(vec3_scale(a, 1.0f - t), vec3_scale(b, t));
}

static inline float vec3_distance(Vec3 a, Vec3 b) {
    return vec3_length(vec3_sub(a, b));
}

static inline Vec3 vec3_negate(Vec3 v) {
    return vec3_create(-v.x, -v.y, -v.z);
}

static inline Vec3 vec3_min(Vec3 a, Vec3 b) {
    return vec3_create(
        a.x < b.x ? a.x : b.x,
        a.y < b.y ? a.y : b.y,
        a.z < b.z ? a.z : b.z
    );
}

static inline Vec3 vec3_max(Vec3 a, Vec3 b) {
    return vec3_create(
        a.x > b.x ? a.x : b.x,
        a.y > b.y ? a.y : b.y,
        a.z > b.z ? a.z : b.z
    );
}

/* ========================================================================= */
/*  AABB - Axis-Aligned Bounding Box                                         */
/* ========================================================================= */

typedef struct {
    Vec3 min;
    Vec3 max;
} AABB;

static inline AABB aabb_create(Vec3 min, Vec3 max) {
    AABB box;
    box.min = min;
    box.max = max;
    return box;
}

static inline int aabb_intersects(AABB a, AABB b) {
    return (a.min.x <= b.max.x && a.max.x >= b.min.x) &&
           (a.min.y <= b.max.y && a.max.y >= b.min.y) &&
           (a.min.z <= b.max.z && a.max.z >= b.min.z);
}

static inline int aabb_contains_point(AABB box, Vec3 p) {
    return (p.x >= box.min.x && p.x <= box.max.x) &&
           (p.y >= box.min.y && p.y <= box.max.y) &&
           (p.z >= box.min.z && p.z <= box.max.z);
}

static inline Vec3 aabb_center(AABB box) {
    return vec3_scale(vec3_add(box.min, box.max), 0.5f);
}

static inline AABB aabb_expand(AABB box, Vec3 point) {
    box.min = vec3_min(box.min, point);
    box.max = vec3_max(box.max, point);
    return box;
}

static inline AABB aabb_merge(AABB a, AABB b) {
    AABB result;
    result.min = vec3_min(a.min, b.min);
    result.max = vec3_max(a.max, b.max);
    return result;
}

static inline AABB aabb_translate(AABB box, Vec3 offset) {
    box.min = vec3_add(box.min, offset);
    box.max = vec3_add(box.max, offset);
    return box;
}

/* ========================================================================= */
/*  Triangle                                                                  */
/* ========================================================================= */

typedef struct {
    Vec3 v0, v1, v2;
} Triangle;

static inline Vec3 triangle_normal(Triangle t) {
    Vec3 e1 = vec3_sub(t.v1, t.v0);
    Vec3 e2 = vec3_sub(t.v2, t.v0);
    return vec3_normalize(vec3_cross(e1, e2));
}

#endif /* VEC3_H */
