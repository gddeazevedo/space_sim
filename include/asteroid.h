#ifndef ASTEROID_H
#define ASTEROID_H

#include "vec3.h"
#include "bvh.h"

/* ========================================================================= */
/*  Asteroides - Grupo 2: Ambiente + Asteroides                              */
/*  Geracao procedural com diferentes densidades e complexidades              */
/* ========================================================================= */

#define MAX_ASTEROIDS 60
#define MAX_ASTEROID_POINTS 128
#define MAX_ASTEROID_TRIS 256

/* Tipos de asteroide com diferentes complexidades */
typedef enum {
    ASTEROID_SMALL  = 0,    /* baixa complexidade */
    ASTEROID_MEDIUM = 1,    /* media complexidade */
    ASTEROID_LARGE  = 2     /* alta complexidade */
} AsteroidType;

/* Interface obrigatoria (conforme especificacao) */
typedef struct {
    Vec3 *points;
    int pointCount;
} AsteroidData;

typedef struct {
    /* Geometria */
    Vec3 *points;
    int pointCount;
    Triangle *triangles;
    int triangleCount;
    Vec3 *normals;          /* normais por face */

    /* Transformacao */
    Vec3 position;
    Vec3 velocity;
    Vec3 rotation;          /* velocidade angular */
    float angle;            /* angulo atual de rotacao */
    Vec3 rotAxis;           /* eixo de rotacao */

    /* Propriedades */
    float radius;           /* raio medio */
    AsteroidType type;
    int active;
    int destroyed;
    float health;

    /* Colisao */
    AABB localAABB;
    AABB worldAABB;
    BVHNode *bvh;
} Asteroid;

/* Modulos de resgate */
typedef struct {
    Vec3 position;
    float rotationAngle;
    int active;
    int collected;
    float pulsePhase;
} RescueModule;

#define MAX_MODULES 8

/* Interface obrigatoria (conforme especificacao) */
AsteroidData *getAsteroids(void);
int getAsteroidCount(void);

/* Funcoes do subsistema */
void asteroids_init(void);
void asteroids_update(float dt);
void asteroids_render(void);
void asteroids_cleanup(void);

/* Geracao procedural */
void asteroid_generate(Asteroid *ast, AsteroidType type, Vec3 position);
void asteroid_build_bvh(Asteroid *ast);
void asteroid_update_world_aabb(Asteroid *ast);

/* Modulos de resgate */
void modules_init(void);
void modules_update(float dt);
void modules_render(void);

/* Acesso global */
extern Asteroid g_asteroids[MAX_ASTEROIDS];
extern int g_asteroidCount;
extern RescueModule g_modules[MAX_MODULES];
extern int g_moduleCount;

/* Skybox / ambiente */
void environment_render_stars(void);

#endif /* ASTEROID_H */
