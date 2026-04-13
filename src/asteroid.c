/* ========================================================================= */
/*  asteroid.c - Grupo 2: Ambiente + Asteroides                              */
/*  Geracao procedural, AABB, BVH, variacao de complexidade                  */
/* ========================================================================= */

#include "asteroid.h"
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <time.h>

#ifdef __APPLE__
#include <GLUT/glut.h>
#else
#include <GL/glut.h>
#endif

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

/* Dados globais */
Asteroid g_asteroids[MAX_ASTEROIDS];
int g_asteroidCount = 0;
RescueModule g_modules[MAX_MODULES];
int g_moduleCount = 0;

/* Estrelas de fundo */
#define NUM_STARS 800
static Vec3 starPositions[NUM_STARS];
static float starBrightness[NUM_STARS];

/* ------- Utilidades ------- */

static float randf(void) {
    return (float)rand() / (float)RAND_MAX;
}

static float randf_range(float min, float max) {
    return min + randf() * (max - min);
}

/* ------- Geracao procedural de asteroides ------- */

/* Gera uma esfera deformada (poliedro irregular) por subdivisao de icosaedro */
static void generate_icosphere(Vec3 **outPoints, int *outCount,
                               Triangle **outTris, int *outTriCount,
                               float radius, int subdivisions, float irregularity) {
    /* Icosaedro base */
    float t = (1.0f + sqrtf(5.0f)) / 2.0f;

    Vec3 icoVerts[12] = {
        vec3_normalize(vec3_create(-1,  t,  0)),
        vec3_normalize(vec3_create( 1,  t,  0)),
        vec3_normalize(vec3_create(-1, -t,  0)),
        vec3_normalize(vec3_create( 1, -t,  0)),
        vec3_normalize(vec3_create( 0, -1,  t)),
        vec3_normalize(vec3_create( 0,  1,  t)),
        vec3_normalize(vec3_create( 0, -1, -t)),
        vec3_normalize(vec3_create( 0,  1, -t)),
        vec3_normalize(vec3_create( t,  0, -1)),
        vec3_normalize(vec3_create( t,  0,  1)),
        vec3_normalize(vec3_create(-t,  0, -1)),
        vec3_normalize(vec3_create(-t,  0,  1))
    };

    int icoFaces[20][3] = {
        {0,11,5},{0,5,1},{0,1,7},{0,7,10},{0,10,11},
        {1,5,9},{5,11,4},{11,10,2},{10,7,6},{7,1,8},
        {3,9,4},{3,4,2},{3,2,6},{3,6,8},{3,8,9},
        {4,9,5},{2,4,11},{6,2,10},{8,6,7},{9,8,1}
    };

    /* Alocar com folga para subdivisoes */
    int maxVerts = 12 + 20 * 3 * (1 << (2 * subdivisions));
    int maxTris  = 20 * (1 << (2 * subdivisions));

    Vec3 *verts = (Vec3 *)malloc(sizeof(Vec3) * maxVerts);
    int vertCount = 12;
    for (int i = 0; i < 12; i++) verts[i] = icoVerts[i];

    int (*faces)[3] = (int (*)[3])malloc(sizeof(int[3]) * maxTris);
    int faceCount = 20;
    for (int i = 0; i < 20; i++) {
        faces[i][0] = icoFaces[i][0];
        faces[i][1] = icoFaces[i][1];
        faces[i][2] = icoFaces[i][2];
    }

    /* Subdivisao */
    for (int s = 0; s < subdivisions; s++) {
        int newFaceCount = 0;
        int (*newFaces)[3] = (int (*)[3])malloc(sizeof(int[3]) * faceCount * 4);

        for (int f = 0; f < faceCount; f++) {
            int i0 = faces[f][0], i1 = faces[f][1], i2 = faces[f][2];

            /* Midpoints */
            Vec3 m01 = vec3_normalize(vec3_scale(vec3_add(verts[i0], verts[i1]), 0.5f));
            Vec3 m12 = vec3_normalize(vec3_scale(vec3_add(verts[i1], verts[i2]), 0.5f));
            Vec3 m20 = vec3_normalize(vec3_scale(vec3_add(verts[i2], verts[i0]), 0.5f));

            int im01 = vertCount++;
            int im12 = vertCount++;
            int im20 = vertCount++;
            verts[im01] = m01;
            verts[im12] = m12;
            verts[im20] = m20;

            newFaces[newFaceCount][0] = i0;   newFaces[newFaceCount][1] = im01; newFaces[newFaceCount][2] = im20; newFaceCount++;
            newFaces[newFaceCount][0] = im01; newFaces[newFaceCount][1] = i1;   newFaces[newFaceCount][2] = im12; newFaceCount++;
            newFaces[newFaceCount][0] = im20; newFaces[newFaceCount][1] = im12; newFaces[newFaceCount][2] = i2;   newFaceCount++;
            newFaces[newFaceCount][0] = im01; newFaces[newFaceCount][1] = im12; newFaces[newFaceCount][2] = im20; newFaceCount++;
        }

        free(faces);
        faces = newFaces;
        faceCount = newFaceCount;
    }

    /* Aplicar irregularidade e escala */
    for (int i = 0; i < vertCount; i++) {
        float deform = 1.0f + randf_range(-irregularity, irregularity);
        verts[i] = vec3_scale(verts[i], radius * deform);
    }

    /* Copiar resultado */
    *outPoints = verts;
    *outCount = vertCount;

    *outTriCount = faceCount;
    *outTris = (Triangle *)malloc(sizeof(Triangle) * faceCount);
    for (int i = 0; i < faceCount; i++) {
        (*outTris)[i].v0 = verts[faces[i][0]];
        (*outTris)[i].v1 = verts[faces[i][1]];
        (*outTris)[i].v2 = verts[faces[i][2]];
    }

    free(faces);
}

void asteroid_generate(Asteroid *ast, AsteroidType type, Vec3 position) {
    memset(ast, 0, sizeof(Asteroid));

    int subdivisions;
    float radius, irregularity;

    switch (type) {
        case ASTEROID_SMALL:
            subdivisions = 0;       /* 20 faces */
            radius = randf_range(0.5f, 1.5f);
            irregularity = 0.3f;
            ast->health = 1.0f;
            break;
        case ASTEROID_MEDIUM:
            subdivisions = 1;       /* 80 faces */
            radius = randf_range(2.0f, 4.0f);
            irregularity = 0.25f;
            ast->health = 3.0f;
            break;
        case ASTEROID_LARGE:
            subdivisions = 2;       /* 320 faces */
            radius = randf_range(4.0f, 8.0f);
            irregularity = 0.2f;
            ast->health = 5.0f;
            break;
        default:
            subdivisions = 0;
            radius = 1.0f;
            irregularity = 0.3f;
            ast->health = 1.0f;
    }

    generate_icosphere(&ast->points, &ast->pointCount,
                       &ast->triangles, &ast->triangleCount,
                       radius, subdivisions, irregularity);

    /* Normais por face */
    ast->normals = (Vec3 *)malloc(sizeof(Vec3) * ast->triangleCount);
    for (int i = 0; i < ast->triangleCount; i++) {
        ast->normals[i] = triangle_normal(ast->triangles[i]);
    }

    ast->position = position;
    ast->velocity = vec3_create(
        randf_range(-2.0f, 2.0f),
        randf_range(-1.0f, 1.0f),
        randf_range(-2.0f, 2.0f)
    );
    ast->rotation = vec3_create(
        randf_range(-0.5f, 0.5f),
        randf_range(-0.5f, 0.5f),
        randf_range(-0.5f, 0.5f)
    );
    ast->angle = randf() * 360.0f;
    ast->rotAxis = vec3_normalize(vec3_create(randf()-0.5f, randf()-0.5f, randf()-0.5f));
    ast->radius = radius;
    ast->type = type;
    ast->active = 1;
    ast->destroyed = 0;

    /* Construir AABB local */
    ast->localAABB.min = vec3_create(1e8f, 1e8f, 1e8f);
    ast->localAABB.max = vec3_create(-1e8f, -1e8f, -1e8f);
    for (int i = 0; i < ast->pointCount; i++) {
        ast->localAABB = aabb_expand(ast->localAABB, ast->points[i]);
    }

    asteroid_update_world_aabb(ast);
    asteroid_build_bvh(ast);
}

void asteroid_build_bvh(Asteroid *ast) {
    if (ast->bvh) bvh_free(ast->bvh);
    ast->bvh = bvh_build(ast->triangles, ast->triangleCount);
}

void asteroid_update_world_aabb(Asteroid *ast) {
    ast->worldAABB = aabb_translate(ast->localAABB, ast->position);
}

/* ------- Interface obrigatoria ------- */

static AsteroidData g_asteroidDataCache[MAX_ASTEROIDS];

AsteroidData *getAsteroids(void) {
    for (int i = 0; i < g_asteroidCount; i++) {
        g_asteroidDataCache[i].points = g_asteroids[i].points;
        g_asteroidDataCache[i].pointCount = g_asteroids[i].pointCount;
    }
    return g_asteroidDataCache;
}

int getAsteroidCount(void) {
    return g_asteroidCount;
}

/* ------- Inicializacao ------- */

void asteroids_init(void) {
    srand((unsigned int)time(NULL));
    g_asteroidCount = 0;

    /* Gerar asteroides em uma regiao ao redor da origem */
    float spawnRange = 100.0f;

    for (int i = 0; i < MAX_ASTEROIDS; i++) {
        Vec3 pos = vec3_create(
            randf_range(-spawnRange, spawnRange),
            randf_range(-spawnRange * 0.3f, spawnRange * 0.3f),
            randf_range(-spawnRange, spawnRange)
        );

        /* Evitar spawn muito perto da nave */
        if (vec3_length(pos) < 15.0f) {
            pos = vec3_scale(vec3_normalize(pos), 15.0f + randf() * 10.0f);
        }

        /* Variacao de tipo */
        AsteroidType type;
        float r = randf();
        if (r < 0.5f) type = ASTEROID_SMALL;
        else if (r < 0.85f) type = ASTEROID_MEDIUM;
        else type = ASTEROID_LARGE;

        asteroid_generate(&g_asteroids[i], type, pos);
        g_asteroidCount++;
    }

    /* Estrelas de fundo */
    for (int i = 0; i < NUM_STARS; i++) {
        starPositions[i] = vec3_scale(
            vec3_normalize(vec3_create(randf()-0.5f, randf()-0.5f, randf()-0.5f)),
            500.0f
        );
        starBrightness[i] = randf_range(0.3f, 1.0f);
    }
}

/* ------- Atualizacao ------- */

void asteroids_update(float dt) {
    for (int i = 0; i < g_asteroidCount; i++) {
        Asteroid *ast = &g_asteroids[i];
        if (!ast->active) continue;

        /* Mover asteroide */
        ast->position = vec3_add(ast->position, vec3_scale(ast->velocity, dt));

        /* Rotacao */
        ast->angle += vec3_length(ast->rotation) * dt * 60.0f;

        /* Wrap-around */
        float boundary = 120.0f;
        if (ast->position.x >  boundary) ast->position.x = -boundary;
        if (ast->position.x < -boundary) ast->position.x =  boundary;
        if (ast->position.y >  boundary * 0.4f) ast->position.y = -boundary * 0.4f;
        if (ast->position.y < -boundary * 0.4f) ast->position.y =  boundary * 0.4f;
        if (ast->position.z >  boundary) ast->position.z = -boundary;
        if (ast->position.z < -boundary) ast->position.z =  boundary;

        /* Atualizar AABB no mundo */
        asteroid_update_world_aabb(ast);
    }
}

/* ------- Renderizacao ------- */

void asteroids_render(void) {
    for (int i = 0; i < g_asteroidCount; i++) {
        Asteroid *ast = &g_asteroids[i];
        if (!ast->active) continue;

        glPushMatrix();
        glTranslatef(ast->position.x, ast->position.y, ast->position.z);
        glRotatef(ast->angle, ast->rotAxis.x, ast->rotAxis.y, ast->rotAxis.z);

        /* Cor baseada no tipo */
        GLfloat color[4];
        switch (ast->type) {
            case ASTEROID_SMALL:
                color[0] = 0.55f; color[1] = 0.45f; color[2] = 0.35f; color[3] = 1.0f;
                break;
            case ASTEROID_MEDIUM:
                color[0] = 0.5f; color[1] = 0.4f; color[2] = 0.35f; color[3] = 1.0f;
                break;
            case ASTEROID_LARGE:
                color[0] = 0.45f; color[1] = 0.4f; color[2] = 0.38f; color[3] = 1.0f;
                break;
        }
        GLfloat specular[] = {0.1f, 0.1f, 0.1f, 1.0f};
        glMaterialfv(GL_FRONT, GL_AMBIENT_AND_DIFFUSE, color);
        glMaterialfv(GL_FRONT, GL_SPECULAR, specular);
        glMaterialf(GL_FRONT, GL_SHININESS, 10.0f);

        /* Renderizar malha de triangulos */
        glBegin(GL_TRIANGLES);
        for (int j = 0; j < ast->triangleCount; j++) {
            Vec3 n = ast->normals[j];
            glNormal3f(n.x, n.y, n.z);
            glVertex3f(ast->triangles[j].v0.x, ast->triangles[j].v0.y, ast->triangles[j].v0.z);
            glVertex3f(ast->triangles[j].v1.x, ast->triangles[j].v1.y, ast->triangles[j].v1.z);
            glVertex3f(ast->triangles[j].v2.x, ast->triangles[j].v2.y, ast->triangles[j].v2.z);
        }
        glEnd();

        glPopMatrix();
    }
}

/* ------- Modulos de resgate ------- */

void modules_init(void) {
    g_moduleCount = MAX_MODULES;

    for (int i = 0; i < g_moduleCount; i++) {
        g_modules[i].position = vec3_create(
            randf_range(-80.0f, 80.0f),
            randf_range(-20.0f, 20.0f),
            randf_range(-80.0f, 80.0f)
        );
        /* Evitar overlap com asteroides */
        if (vec3_length(g_modules[i].position) < 10.0f) {
            g_modules[i].position = vec3_scale(
                vec3_normalize(g_modules[i].position), 15.0f);
        }
        g_modules[i].rotationAngle = randf() * 360.0f;
        g_modules[i].active = 1;
        g_modules[i].collected = 0;
        g_modules[i].pulsePhase = randf() * (float)M_PI * 2.0f;
    }
}

void modules_update(float dt) {
    for (int i = 0; i < g_moduleCount; i++) {
        if (!g_modules[i].active) continue;
        g_modules[i].rotationAngle += 60.0f * dt;
        g_modules[i].pulsePhase += 3.0f * dt;
    }
}

void modules_render(void) {
    for (int i = 0; i < g_moduleCount; i++) {
        if (!g_modules[i].active) continue;

        glPushMatrix();
        Vec3 p = g_modules[i].position;
        glTranslatef(p.x, p.y, p.z);
        glRotatef(g_modules[i].rotationAngle, 0, 1, 0);

        /* Brilho pulsante */
        float pulse = 0.5f + 0.5f * sinf(g_modules[i].pulsePhase);

        GLfloat modColor[] = {0.1f + 0.3f * pulse, 0.8f, 0.2f + 0.5f * pulse, 1.0f};
        GLfloat modEmit[]  = {0.0f, 0.2f * pulse, 0.0f, 1.0f};
        glMaterialfv(GL_FRONT, GL_AMBIENT_AND_DIFFUSE, modColor);
        glMaterialfv(GL_FRONT, GL_EMISSION, modEmit);

        /* Forma: octaedro */
        glutSolidOctahedron();

        /* Anel ao redor */
        glRotatef(90.0f, 1, 0, 0);
        glutSolidTorus(0.05, 1.2, 8, 16);

        GLfloat noEmit[] = {0.0f, 0.0f, 0.0f, 1.0f};
        glMaterialfv(GL_FRONT, GL_EMISSION, noEmit);

        glPopMatrix();
    }
}

/* ------- Ambiente: estrelas ------- */

void environment_render_stars(void) {
    glDisable(GL_LIGHTING);
    glPointSize(2.0f);
    glBegin(GL_POINTS);
    for (int i = 0; i < NUM_STARS; i++) {
        float b = starBrightness[i];
        glColor3f(b, b, b * 0.95f);
        glVertex3f(starPositions[i].x, starPositions[i].y, starPositions[i].z);
    }
    glEnd();
    glEnable(GL_LIGHTING);
}

/* ------- Limpeza ------- */

void asteroids_cleanup(void) {
    for (int i = 0; i < g_asteroidCount; i++) {
        if (g_asteroids[i].points) free(g_asteroids[i].points);
        if (g_asteroids[i].triangles) free(g_asteroids[i].triangles);
        if (g_asteroids[i].normals) free(g_asteroids[i].normals);
        if (g_asteroids[i].bvh) bvh_free(g_asteroids[i].bvh);
    }
}
