/* ========================================================================= */
/*  collision.c - Grupo 3: Colisao + HUD + Gameplay                          */
/*  Deteccao de colisao BVH, pontuacao, HUD, estados do jogo                 */
/* ========================================================================= */

#include "collision.h"
#include "ship.h"
#include "asteroid.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <math.h>

#ifdef __APPLE__
#include <GLUT/glut.h>
#else
#include <GL/glut.h>
#endif

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

/* Estado global do jogo */
GameData g_game;

/* ------- Interface obrigatoria ------- */

int checkCollision(Vec3 shipPos) {
    float shipRadius = 2.0f;

    for (int i = 0; i < g_asteroidCount; i++) {
        if (!g_asteroids[i].active) continue;

        /* Teste rapido: esfera vs AABB */
        if (collision_sphere_aabb(shipPos, shipRadius, g_asteroids[i].worldAABB)) {
            /* Teste detalhado: BVH da nave vs BVH do asteroide */
            if (g_ship.bvh && g_asteroids[i].bvh) {
                Vec3 offset = vec3_sub(g_asteroids[i].position, shipPos);
                if (bvh_intersect_bvh(g_ship.bvh, g_asteroids[i].bvh, offset)) {
                    return i + 1; /* retorna indice + 1 (0 = sem colisao) */
                }
            }
            /* Fallback: colisao por esfera */
            float dist = vec3_distance(shipPos, g_asteroids[i].position);
            if (dist < shipRadius + g_asteroids[i].radius * 0.7f) {
                return i + 1;
            }
        }
    }
    return 0;
}

void renderHUD(int score, int lives) {
    (void)score; (void)lives;
    game_render_hud();
}

/* ------- Colisao: funcoes auxiliares ------- */

int collision_sphere_aabb(Vec3 center, float radius, AABB box) {
    float dx = fmaxf(box.min.x - center.x, fmaxf(0.0f, center.x - box.max.x));
    float dy = fmaxf(box.min.y - center.y, fmaxf(0.0f, center.y - box.max.y));
    float dz = fmaxf(box.min.z - center.z, fmaxf(0.0f, center.z - box.max.z));
    return (dx * dx + dy * dy + dz * dz) <= (radius * radius);
}

int collision_ray_aabb(Vec3 origin, Vec3 dir, AABB box, float *tmin) {
    float t1, t2, tn, tf;

    float invX = fabsf(dir.x) > 1e-8f ? 1.0f / dir.x : 1e8f;
    float invY = fabsf(dir.y) > 1e-8f ? 1.0f / dir.y : 1e8f;
    float invZ = fabsf(dir.z) > 1e-8f ? 1.0f / dir.z : 1e8f;

    t1 = (box.min.x - origin.x) * invX;
    t2 = (box.max.x - origin.x) * invX;
    tn = fminf(t1, t2); tf = fmaxf(t1, t2);

    t1 = (box.min.y - origin.y) * invY;
    t2 = (box.max.y - origin.y) * invY;
    tn = fmaxf(tn, fminf(t1, t2));
    tf = fminf(tf, fmaxf(t1, t2));

    t1 = (box.min.z - origin.z) * invZ;
    t2 = (box.max.z - origin.z) * invZ;
    tn = fmaxf(tn, fminf(t1, t2));
    tf = fminf(tf, fmaxf(t1, t2));

    if (tf >= fmaxf(0.0f, tn)) {
        *tmin = tn;
        return 1;
    }
    return 0;
}

int collision_point_cone(Vec3 point, Vec3 coneOrigin, Vec3 coneDir,
                         float coneAngle, float coneRange) {
    Vec3 toPoint = vec3_sub(point, coneOrigin);
    float dist = vec3_length(toPoint);
    if (dist > coneRange || dist < 0.001f) return 0;

    float cosAngle = vec3_dot(coneDir, vec3_normalize(toPoint));
    return cosAngle >= cosf(coneAngle);
}

/* ------- Inicializacao do jogo ------- */

void game_init(void) {
    memset(&g_game, 0, sizeof(GameData));
    g_game.score = 0;
    g_game.lives = 3;
    g_game.modulesCollected = 0;
    g_game.modulesTotal = MAX_MODULES;
    g_game.asteroidsDestroyed = 0;
    g_game.playTime = 0.0f;
    g_game.state = GAME_PLAYING;
    g_game.showDebugAABB = 0;
    g_game.showScanner = 1;
}

void game_reset(void) {
    game_init();
    ship_init(&g_ship);
    asteroids_cleanup();
    asteroids_init();
    modules_init();
}

/* ------- Verificacao de todas as colisoes ------- */

void game_check_all_collisions(float dt) {
    if (g_game.state != GAME_PLAYING) return;

    (void)dt;
    Vec3 shipPos = getShipPosition();
    float shipRadius = 2.0f;

    /* 1) Nave vs Asteroides */
    int hit = checkCollision(shipPos);
    if (hit > 0) {
        g_game.lives--;
        g_game.score -= 50;
        if (g_game.score < 0) g_game.score = 0;

        /* Empurrar nave para tras */
        g_ship.velocity = vec3_scale(g_ship.velocity, -0.5f);
        Vec3 pushDir = vec3_normalize(vec3_sub(shipPos, g_asteroids[hit-1].position));
        g_ship.velocity = vec3_add(g_ship.velocity, vec3_scale(pushDir, 10.0f));

        if (g_game.lives <= 0) {
            g_game.state = GAME_OVER;
        }
    }

    /* 2) Projeteis vs Asteroides */
    for (int p = 0; p < MAX_PROJECTILES; p++) {
        if (!g_ship.projectiles[p].active) continue;

        Vec3 projPos = g_ship.projectiles[p].position;

        for (int a = 0; a < g_asteroidCount; a++) {
            if (!g_asteroids[a].active) continue;

            /* Teste rapido: esfera do projetil vs AABB do asteroide */
            if (collision_sphere_aabb(projPos, 0.3f, g_asteroids[a].worldAABB)) {
                float dist = vec3_distance(projPos, g_asteroids[a].position);
                if (dist < g_asteroids[a].radius * 1.1f) {
                    /* Hit! */
                    g_asteroids[a].health -= 1.0f;
                    g_ship.projectiles[p].active = 0;

                    if (g_asteroids[a].health <= 0.0f) {
                        g_asteroids[a].active = 0;
                        g_game.asteroidsDestroyed++;
                        g_game.score += (g_asteroids[a].type + 1) * 100;
                    }
                    break;
                }
            }
        }
    }

    /* 3) Nave vs Modulos de resgate (coleta) */
    for (int m = 0; m < g_moduleCount; m++) {
        if (!g_modules[m].active) continue;

        float dist = vec3_distance(shipPos, g_modules[m].position);
        if (dist < shipRadius + 1.5f) {
            /* Scanner ativo? Bonus se o modulo esta no cone */
            int inScanner = ship_point_in_scanner(&g_ship, g_modules[m].position);

            g_modules[m].active = 0;
            g_modules[m].collected = 1;
            g_game.modulesCollected++;
            g_game.score += inScanner ? 500 : 200;

            /* Condicao de vitoria */
            if (g_game.modulesCollected >= g_game.modulesTotal) {
                g_game.state = GAME_WIN;
            }
        }
    }
}

/* ------- Atualizacao do jogo ------- */

void game_update(float dt) {
    if (g_game.state == GAME_PLAYING) {
        g_game.playTime += dt;
    }
}

/* ------- HUD ------- */

static void draw_text_2d(float x, float y, const char *text) {
    glRasterPos2f(x, y);
    for (const char *c = text; *c; c++) {
        glutBitmapCharacter(GLUT_BITMAP_HELVETICA_18, *c);
    }
}

static void draw_text_small(float x, float y, const char *text) {
    glRasterPos2f(x, y);
    for (const char *c = text; *c; c++) {
        glutBitmapCharacter(GLUT_BITMAP_HELVETICA_12, *c);
    }
}

void game_render_hud(void) {
    /* Configurar projecao ortografica para HUD */
    glMatrixMode(GL_PROJECTION);
    glPushMatrix();
    glLoadIdentity();

    int viewport[4];
    glGetIntegerv(GL_VIEWPORT, viewport);
    int w = viewport[2], h = viewport[3];
    gluOrtho2D(0, w, 0, h);

    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();

    glDisable(GL_LIGHTING);
    glDisable(GL_DEPTH_TEST);

    char buf[128];

    if (g_game.state == GAME_PLAYING || g_game.state == GAME_PAUSED) {
        /* Pontuacao */
        glColor3f(0.0f, 1.0f, 0.5f);
        sprintf(buf, "SCORE: %d", g_game.score);
        draw_text_2d(20, h - 30, buf);

        /* Vidas */
        glColor3f(1.0f, 0.3f, 0.3f);
        sprintf(buf, "LIVES: %d", g_game.lives);
        draw_text_2d(20, h - 55, buf);

        /* Modulos coletados */
        glColor3f(0.3f, 0.8f, 1.0f);
        sprintf(buf, "MODULES: %d / %d", g_game.modulesCollected, g_game.modulesTotal);
        draw_text_2d(20, h - 80, buf);

        /* Asteroides destruidos */
        glColor3f(1.0f, 0.8f, 0.2f);
        sprintf(buf, "DESTROYED: %d", g_game.asteroidsDestroyed);
        draw_text_2d(20, h - 105, buf);

        /* Tempo */
        glColor3f(0.7f, 0.7f, 0.7f);
        int mins = (int)(g_game.playTime / 60.0f);
        int secs = (int)g_game.playTime % 60;
        sprintf(buf, "TIME: %02d:%02d", mins, secs);
        draw_text_2d(w - 150, h - 30, buf);

        /* Velocidade */
        float speed = vec3_length(g_ship.velocity);
        sprintf(buf, "SPEED: %.1f", speed);
        draw_text_2d(w - 150, h - 55, buf);

        /* Camera */
        glColor3f(0.6f, 0.6f, 0.6f);
        sprintf(buf, "CAM: %s", g_ship.cameraMode ? "1ST PERSON" : "3RD PERSON");
        draw_text_2d(w - 180, h - 80, buf);

        /* Mira central */
        glColor4f(0.0f, 1.0f, 0.0f, 0.7f);
        float cx = w / 2.0f, cy = h / 2.0f;
        glBegin(GL_LINES);
        glVertex2f(cx - 15, cy); glVertex2f(cx - 5, cy);
        glVertex2f(cx + 5, cy);  glVertex2f(cx + 15, cy);
        glVertex2f(cx, cy - 15); glVertex2f(cx, cy - 5);
        glVertex2f(cx, cy + 5);  glVertex2f(cx, cy + 15);
        glEnd();

        /* Barra de velocidade */
        float maxSpeed = 50.0f;
        float speedRatio = fminf(speed / maxSpeed, 1.0f);
        float barX = 20, barY = 30, barW = 150, barH = 12;
        glColor3f(0.2f, 0.2f, 0.2f);
        glBegin(GL_QUADS);
        glVertex2f(barX, barY); glVertex2f(barX+barW, barY);
        glVertex2f(barX+barW, barY+barH); glVertex2f(barX, barY+barH);
        glEnd();
        glColor3f(0.0f, 1.0f - speedRatio, speedRatio);
        glBegin(GL_QUADS);
        glVertex2f(barX, barY); glVertex2f(barX+barW*speedRatio, barY);
        glVertex2f(barX+barW*speedRatio, barY+barH); glVertex2f(barX, barY+barH);
        glEnd();

        /* Controles */
        glColor3f(0.4f, 0.4f, 0.4f);
        draw_text_small(20, 70, "WASD:Move  Arrows:Rotate  J/L:Roll");
        draw_text_small(20, 55, "SPACE:Fire  G:Arm  C:Camera  B:AABB  N:Scanner  P:Pause  R:Reset");

        /* Pause overlay */
        if (g_game.state == GAME_PAUSED) {
            glColor4f(0.0f, 0.0f, 0.0f, 0.5f);
            glEnable(GL_BLEND);
            glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
            glBegin(GL_QUADS);
            glVertex2f(0, 0); glVertex2f(w, 0);
            glVertex2f(w, h); glVertex2f(0, h);
            glEnd();
            glDisable(GL_BLEND);

            glColor3f(1.0f, 1.0f, 1.0f);
            draw_text_2d(w/2 - 40, h/2, "PAUSED");
            draw_text_small(w/2 - 60, h/2 - 25, "Press P to resume");
        }

    } else if (g_game.state == GAME_OVER) {
        glColor3f(1.0f, 0.2f, 0.2f);
        draw_text_2d(w/2 - 60, h/2 + 20, "GAME OVER");
        glColor3f(0.8f, 0.8f, 0.8f);
        sprintf(buf, "Final Score: %d", g_game.score);
        draw_text_2d(w/2 - 60, h/2 - 10, buf);
        draw_text_small(w/2 - 50, h/2 - 40, "Press R to restart");

    } else if (g_game.state == GAME_WIN) {
        glColor3f(0.2f, 1.0f, 0.4f);
        draw_text_2d(w/2 - 80, h/2 + 20, "MISSION COMPLETE!");
        glColor3f(0.8f, 0.8f, 0.8f);
        sprintf(buf, "Score: %d  |  Time: %.0fs", g_game.score, g_game.playTime);
        draw_text_2d(w/2 - 100, h/2 - 10, buf);
        draw_text_small(w/2 - 50, h/2 - 40, "Press R to restart");
    }

    /* Indicadores de asteroides no scanner */
    if (g_game.state == GAME_PLAYING && g_game.showScanner) {
        /* Mini-radar no canto inferior direito */
        float radarX = w - 100.0f, radarY = 100.0f, radarR = 70.0f;

        /* Fundo do radar */
        glColor4f(0.0f, 0.1f, 0.0f, 0.5f);
        glEnable(GL_BLEND);
        glBegin(GL_TRIANGLE_FAN);
        glVertex2f(radarX, radarY);
        for (int i = 0; i <= 32; i++) {
            float a = 2.0f * (float)M_PI * i / 32.0f;
            glVertex2f(radarX + radarR * cosf(a), radarY + radarR * sinf(a));
        }
        glEnd();
        glDisable(GL_BLEND);

        /* Circulos do radar */
        glColor3f(0.0f, 0.3f, 0.0f);
        for (int r = 1; r <= 2; r++) {
            glBegin(GL_LINE_LOOP);
            for (int i = 0; i < 32; i++) {
                float a = 2.0f * (float)M_PI * i / 32.0f;
                float rr = radarR * r / 2.0f;
                glVertex2f(radarX + rr * cosf(a), radarY + rr * sinf(a));
            }
            glEnd();
        }

        /* Asteroides no radar */
        float radarScale = radarR / 80.0f;
        Vec3 shipPos = g_ship.position;
        for (int i = 0; i < g_asteroidCount; i++) {
            if (!g_asteroids[i].active) continue;
            Vec3 rel = vec3_sub(g_asteroids[i].position, shipPos);
            /* Projetar no plano XZ */
            float rx = rel.x * radarScale;
            float rz = -rel.z * radarScale;

            if (rx*rx + rz*rz > radarR*radarR) continue;

            /* Cor baseada no scanner */
            if (ship_point_in_scanner(&g_ship, g_asteroids[i].position))
                glColor3f(1.0f, 0.3f, 0.3f);
            else
                glColor3f(0.5f, 0.5f, 0.0f);

            glPointSize(3.0f);
            glBegin(GL_POINTS);
            glVertex2f(radarX + rx, radarY + rz);
            glEnd();
        }

        /* Modulos no radar */
        for (int i = 0; i < g_moduleCount; i++) {
            if (!g_modules[i].active) continue;
            Vec3 rel = vec3_sub(g_modules[i].position, shipPos);
            float rx = rel.x * radarScale;
            float rz = -rel.z * radarScale;
            if (rx*rx + rz*rz > radarR*radarR) continue;

            glColor3f(0.0f, 1.0f, 0.5f);
            glPointSize(5.0f);
            glBegin(GL_POINTS);
            glVertex2f(radarX + rx, radarY + rz);
            glEnd();
        }

        /* Nave no centro */
        glColor3f(0.0f, 1.0f, 0.0f);
        glPointSize(5.0f);
        glBegin(GL_POINTS);
        glVertex2f(radarX, radarY);
        glEnd();

        /* Direcao da nave */
        glBegin(GL_LINES);
        glVertex2f(radarX, radarY);
        glVertex2f(radarX + g_ship.forward.x * 15.0f, radarY - g_ship.forward.z * 15.0f);
        glEnd();
    }

    glEnable(GL_DEPTH_TEST);
    glEnable(GL_LIGHTING);

    glMatrixMode(GL_PROJECTION);
    glPopMatrix();
    glMatrixMode(GL_MODELVIEW);
    glPopMatrix();
}
