/* ========================================================================= */
/*  bvh.c - Implementacao da Bounding Volume Hierarchy com AABB              */
/*  Req. 4.1, 4.2, 4.3 do projeto                                           */
/* ========================================================================= */

#include "bvh.h"
#include <stdlib.h>
#include <string.h>
#include <float.h>

#ifdef __APPLE__
#include <GLUT/glut.h>
#else
#include <GL/glut.h>
#endif

/* ------- Funcoes auxiliares ------- */

static AABB compute_triangle_aabb(Triangle *tris, int count) {
    AABB box;
    box.min = vec3_create(FLT_MAX, FLT_MAX, FLT_MAX);
    box.max = vec3_create(-FLT_MAX, -FLT_MAX, -FLT_MAX);
    for (int i = 0; i < count; i++) {
        box = aabb_expand(box, tris[i].v0);
        box = aabb_expand(box, tris[i].v1);
        box = aabb_expand(box, tris[i].v2);
    }
    return box;
}

static Vec3 triangle_centroid(Triangle t) {
    return vec3_scale(vec3_add(vec3_add(t.v0, t.v1), t.v2), 1.0f / 3.0f);
}

/* Comparadores para qsort por eixo */
static int axis_for_sort = 0;

static int compare_triangles(const void *a, const void *b) {
    Triangle *ta = (Triangle *)a;
    Triangle *tb = (Triangle *)b;
    Vec3 ca = triangle_centroid(*ta);
    Vec3 cb = triangle_centroid(*tb);
    float va = (axis_for_sort == 0) ? ca.x : (axis_for_sort == 1) ? ca.y : ca.z;
    float vb = (axis_for_sort == 0) ? cb.x : (axis_for_sort == 1) ? cb.y : cb.z;
    return (va < vb) ? -1 : (va > vb) ? 1 : 0;
}

/* ------- Construcao da BVH ------- */

BVHNode *bvh_build(Triangle *triangles, int count) {
    if (count <= 0) return NULL;

    BVHNode *node = (BVHNode *)calloc(1, sizeof(BVHNode));
    node->box = compute_triangle_aabb(triangles, count);

    /* Folha */
    if (count <= BVH_MAX_LEAF_TRIANGLES) {
        node->triangles = (Triangle *)malloc(sizeof(Triangle) * count);
        memcpy(node->triangles, triangles, sizeof(Triangle) * count);
        node->triangleCount = count;
        node->left = NULL;
        node->right = NULL;
        return node;
    }

    /* Escolher eixo mais longo para dividir */
    Vec3 extent = vec3_sub(node->box.max, node->box.min);
    if (extent.x >= extent.y && extent.x >= extent.z)
        axis_for_sort = 0;
    else if (extent.y >= extent.z)
        axis_for_sort = 1;
    else
        axis_for_sort = 2;

    /* Ordenar e dividir ao meio */
    qsort(triangles, count, sizeof(Triangle), compare_triangles);

    int mid = count / 2;
    node->left  = bvh_build(triangles, mid);
    node->right = bvh_build(triangles + mid, count - mid);
    node->triangles = NULL;
    node->triangleCount = 0;

    return node;
}

void bvh_free(BVHNode *node) {
    if (!node) return;
    bvh_free(node->left);
    bvh_free(node->right);
    if (node->triangles) free(node->triangles);
    free(node);
}

/* ------- Testes de interseccao ------- */

int bvh_intersect_aabb(BVHNode *node, AABB query) {
    if (!node) return 0;

    /* Poda: se nao intersecta o AABB do no, descartar ramo */
    if (!aabb_intersects(node->box, query)) return 0;

    /* Folha: colisao confirmada ao nivel do AABB */
    if (node->triangleCount > 0) return 1;

    /* No interno: visitar filhos */
    return bvh_intersect_aabb(node->left, query) ||
           bvh_intersect_aabb(node->right, query);
}

int bvh_intersect_point(BVHNode *node, Vec3 point, float radius) {
    if (!node) return 0;

    /* Expandir AABB pelo raio */
    AABB expanded = node->box;
    expanded.min = vec3_sub(expanded.min, vec3_create(radius, radius, radius));
    expanded.max = vec3_add(expanded.max, vec3_create(radius, radius, radius));

    if (!aabb_contains_point(expanded, point)) return 0;

    if (node->triangleCount > 0) return 1;

    return bvh_intersect_point(node->left, point, radius) ||
           bvh_intersect_point(node->right, point, radius);
}

int bvh_intersect_bvh(BVHNode *a, BVHNode *b, Vec3 offsetB) {
    if (!a || !b) return 0;

    /* Transladar AABB de B */
    AABB bBox = aabb_translate(b->box, offsetB);

    if (!aabb_intersects(a->box, bBox)) return 0;

    /* Se ambos sao folhas */
    if (a->triangleCount > 0 && b->triangleCount > 0) return 1;

    /* Expandir o no maior */
    if (a->triangleCount > 0) {
        return bvh_intersect_bvh(a, b->left, offsetB) ||
               bvh_intersect_bvh(a, b->right, offsetB);
    }
    if (b->triangleCount > 0) {
        return bvh_intersect_bvh(a->left, b, offsetB) ||
               bvh_intersect_bvh(a->right, b, offsetB);
    }

    return bvh_intersect_bvh(a->left, b->left, offsetB) ||
           bvh_intersect_bvh(a->left, b->right, offsetB) ||
           bvh_intersect_bvh(a->right, b->left, offsetB) ||
           bvh_intersect_bvh(a->right, b->right, offsetB);
}

/* Interseccao raio vs AABB (slab method) */
static int ray_aabb(Vec3 origin, Vec3 invDir, AABB box, float maxDist) {
    float t1, t2, tmin, tmax;

    t1 = (box.min.x - origin.x) * invDir.x;
    t2 = (box.max.x - origin.x) * invDir.x;
    tmin = fminf(t1, t2);
    tmax = fmaxf(t1, t2);

    t1 = (box.min.y - origin.y) * invDir.y;
    t2 = (box.max.y - origin.y) * invDir.y;
    tmin = fmaxf(tmin, fminf(t1, t2));
    tmax = fminf(tmax, fmaxf(t1, t2));

    t1 = (box.min.z - origin.z) * invDir.z;
    t2 = (box.max.z - origin.z) * invDir.z;
    tmin = fmaxf(tmin, fminf(t1, t2));
    tmax = fminf(tmax, fmaxf(t1, t2));

    return tmax >= fmaxf(0.0f, tmin) && tmin < maxDist;
}

/* Interseccao raio vs triangulo (Moller-Trumbore) */
static int ray_triangle(Vec3 origin, Vec3 dir, Triangle tri, float *t) {
    Vec3 e1 = vec3_sub(tri.v1, tri.v0);
    Vec3 e2 = vec3_sub(tri.v2, tri.v0);
    Vec3 h = vec3_cross(dir, e2);
    float a = vec3_dot(e1, h);

    if (fabsf(a) < 1e-8f) return 0;

    float f = 1.0f / a;
    Vec3 s = vec3_sub(origin, tri.v0);
    float u = f * vec3_dot(s, h);
    if (u < 0.0f || u > 1.0f) return 0;

    Vec3 q = vec3_cross(s, e1);
    float v = f * vec3_dot(dir, q);
    if (v < 0.0f || u + v > 1.0f) return 0;

    *t = f * vec3_dot(e2, q);
    return (*t > 1e-6f);
}

int bvh_intersect_ray(BVHNode *node, Vec3 origin, Vec3 dir, float maxDist, float *hitDist) {
    if (!node) return 0;

    Vec3 invDir = vec3_create(
        fabsf(dir.x) > 1e-8f ? 1.0f / dir.x : 1e8f,
        fabsf(dir.y) > 1e-8f ? 1.0f / dir.y : 1e8f,
        fabsf(dir.z) > 1e-8f ? 1.0f / dir.z : 1e8f
    );

    if (!ray_aabb(origin, invDir, node->box, maxDist)) return 0;

    /* Folha: testar triangulos */
    if (node->triangleCount > 0) {
        int hit = 0;
        for (int i = 0; i < node->triangleCount; i++) {
            float t;
            if (ray_triangle(origin, dir, node->triangles[i], &t)) {
                if (t < *hitDist) {
                    *hitDist = t;
                    hit = 1;
                }
            }
        }
        return hit;
    }

    int hitL = bvh_intersect_ray(node->left, origin, dir, maxDist, hitDist);
    int hitR = bvh_intersect_ray(node->right, origin, dir, maxDist, hitDist);
    return hitL || hitR;
}

/* ------- Debug: renderizar AABBs ------- */

static void draw_aabb_wireframe(AABB box) {
    float x0 = box.min.x, y0 = box.min.y, z0 = box.min.z;
    float x1 = box.max.x, y1 = box.max.y, z1 = box.max.z;

    glBegin(GL_LINES);
    /* Bottom face */
    glVertex3f(x0, y0, z0); glVertex3f(x1, y0, z0);
    glVertex3f(x1, y0, z0); glVertex3f(x1, y0, z1);
    glVertex3f(x1, y0, z1); glVertex3f(x0, y0, z1);
    glVertex3f(x0, y0, z1); glVertex3f(x0, y0, z0);
    /* Top face */
    glVertex3f(x0, y1, z0); glVertex3f(x1, y1, z0);
    glVertex3f(x1, y1, z0); glVertex3f(x1, y1, z1);
    glVertex3f(x1, y1, z1); glVertex3f(x0, y1, z1);
    glVertex3f(x0, y1, z1); glVertex3f(x0, y1, z0);
    /* Vertical edges */
    glVertex3f(x0, y0, z0); glVertex3f(x0, y1, z0);
    glVertex3f(x1, y0, z0); glVertex3f(x1, y1, z0);
    glVertex3f(x1, y0, z1); glVertex3f(x1, y1, z1);
    glVertex3f(x0, y0, z1); glVertex3f(x0, y1, z1);
    glEnd();
}

static void bvh_debug_render_recursive(BVHNode *node, int depth, int maxDepth) {
    if (!node || depth > maxDepth) return;

    /* Cor baseada na profundidade */
    float r = (depth % 3 == 0) ? 1.0f : 0.3f;
    float g = (depth % 3 == 1) ? 1.0f : 0.3f;
    float b = (depth % 3 == 2) ? 1.0f : 0.3f;
    glColor4f(r, g, b, 0.4f);

    draw_aabb_wireframe(node->box);

    bvh_debug_render_recursive(node->left, depth + 1, maxDepth);
    bvh_debug_render_recursive(node->right, depth + 1, maxDepth);
}

void bvh_debug_render(BVHNode *node, int maxDepth) {
    glDisable(GL_LIGHTING);
    glLineWidth(1.0f);
    bvh_debug_render_recursive(node, 0, maxDepth);
    glEnable(GL_LIGHTING);
}
