#ifndef COLLISION_H
#define COLLISION_H

#include "vec3.h"
#include "bvh.h"

/* ========================================================================= */
/*  Colisao + HUD + Gameplay - Grupo 3                                       */
/* ========================================================================= */

/* Estados do jogo */
typedef enum {
    GAME_MENU,
    GAME_PLAYING,
    GAME_PAUSED,
    GAME_OVER,
    GAME_WIN
} GameState;

typedef struct {
    int score;
    int lives;
    int modulesCollected;
    int modulesTotal;
    int asteroidsDestroyed;
    float playTime;
    GameState state;
    int showDebugAABB;
    int showScanner;
} GameData;

/* Interface obrigatoria (conforme especificacao) */
int checkCollision(Vec3 shipPos);
void renderHUD(int score, int lives);

/* Funcoes do subsistema */
void game_init(void);
void game_update(float dt);
void game_render_hud(void);
void game_check_all_collisions(float dt);
void game_reset(void);

/* Deteccao de colisao especifica */
int collision_sphere_aabb(Vec3 center, float radius, AABB box);
int collision_ray_aabb(Vec3 origin, Vec3 dir, AABB box, float *tmin);
int collision_point_cone(Vec3 point, Vec3 coneOrigin, Vec3 coneDir,
                         float coneAngle, float coneRange);

/* Acesso global */
extern GameData g_game;

#endif /* COLLISION_H */
