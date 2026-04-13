#ifndef SHIP_H
#define SHIP_H

#include "vec3.h"
#include "bvh.h"

/* ========================================================================= */
/*  Nave - Grupo 1: Nave + Controle + Fisica                                 */
/*  Modelagem hierarquica: corpo(1) + propulsores(2) + braco mecanico(3)     */
/* ========================================================================= */

#define MAX_PROJECTILES 50
#define PROJECTILE_SPEED 80.0f
#define PROJECTILE_LIFETIME 3.0f

typedef struct {
    Vec3 position;
    Vec3 velocity;
    float life;
    int active;
} Projectile;

typedef struct {
    /* Posicao e orientacao */
    Vec3 position;
    Vec3 velocity;
    Vec3 angularVelocity;

    /* Eixos locais da nave (forward = -Z, up = Y, right = X) */
    Vec3 forward;
    Vec3 up;
    Vec3 right;

    /* Angulos de rotacao (Euler) */
    float pitch, yaw, roll;

    /* Parametros de fisica */
    float thrustPower;
    float rotationSpeed;
    float dampingLinear;
    float dampingAngular;

    /* Braco mecanico */
    float armAngle;         /* angulo do braco */
    float clawAngle;        /* abertura da garra */
    int armExtended;

    /* Propulsores */
    float thrusterAngle[2]; /* angulos dos propulsores esq/dir */
    float thrusterGlow;     /* intensidade do brilho */

    /* Scanner frontal (cone de visao) */
    float scannerAngle;     /* meio-angulo do cone em radianos */
    float scannerRange;

    /* Camera */
    int cameraMode;         /* 0 = terceira pessoa, 1 = primeira pessoa */
    float cameraDistance;
    float cameraHeight;

    /* Projeteis */
    Projectile projectiles[MAX_PROJECTILES];

    /* BVH da nave */
    Triangle *meshTriangles;
    int meshTriangleCount;
    BVHNode *bvh;

    /* Estado */
    int thrusting;
} Ship;

/* Interface obrigatoria (conforme especificacao) */
Vec3 getShipPosition(void);
Vec3 getShipForward(void);
void updateShip(float deltaTime);

/* Funcoes adicionais */
void ship_init(Ship *ship);
void ship_update(Ship *ship, float dt);
void ship_render(Ship *ship);
void ship_apply_thrust(Ship *ship, Vec3 direction, float dt);
void ship_rotate(Ship *ship, float dPitch, float dYaw, float dRoll, float dt);
void ship_fire_projectile(Ship *ship);
void ship_toggle_arm(Ship *ship);
void ship_setup_camera(Ship *ship);
void ship_render_scanner(Ship *ship);
int ship_point_in_scanner(Ship *ship, Vec3 point);
void ship_build_bvh(Ship *ship);

/* Controles de teclado */
void ship_key_down(Ship *ship, unsigned char key);
void ship_key_up(Ship *ship, unsigned char key);
void ship_special_key_down(Ship *ship, int key);
void ship_special_key_up(Ship *ship, int key);

/* Estado global da nave (acesso pela interface obrigatoria) */
extern Ship g_ship;

#endif /* SHIP_H */
