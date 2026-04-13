#ifndef BVH_H
#define BVH_H

#include "vec3.h"

/* ========================================================================= */
/*  BVH - Bounding Volume Hierarchy com AABB (Req. 4.1 do projeto)           */
/* ========================================================================= */

#define BVH_MAX_LEAF_TRIANGLES 4

typedef struct BVHNode {
    AABB box;
    struct BVHNode *left;
    struct BVHNode *right;
    Triangle *triangles;    /* apenas em folhas */
    int triangleCount;
} BVHNode;

/* Constroi a BVH a partir de um array de triangulos */
BVHNode *bvh_build(Triangle *triangles, int count);

/* Libera a arvore BVH */
void bvh_free(BVHNode *node);

/* Testa interseccao AABB vs BVH (retorna 1 se colide) */
int bvh_intersect_aabb(BVHNode *node, AABB query);

/* Testa interseccao ponto vs BVH */
int bvh_intersect_point(BVHNode *node, Vec3 point, float radius);

/* Testa interseccao BVH vs BVH */
int bvh_intersect_bvh(BVHNode *a, BVHNode *b, Vec3 offsetB);

/* Testa interseccao raio vs BVH (para projeteis) */
int bvh_intersect_ray(BVHNode *node, Vec3 origin, Vec3 dir, float maxDist, float *hitDist);

/* Debug: renderiza os AABBs da BVH */
void bvh_debug_render(BVHNode *node, int maxDepth);

#endif /* BVH_H */
