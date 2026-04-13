/* ========================================================================= */
/*  ship.c - Grupo 1: Nave + Controle + Fisica                               */
/*  Modelagem hierarquica, inercia, camera 1a/3a pessoa, scanner frontal     */
/* ========================================================================= */

#include "ship.h"
#include <stdlib.h>
#include <string.h>
#include <math.h>

#ifdef __APPLE__
#include <GLUT/glut.h>
#else
#include <GL/glut.h>
#endif

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

/* Nave global */
Ship g_ship;

/* Teclas pressionadas */
static int keys[256] = {0};
static int specialKeys[256] = {0};

/* ------- Interface obrigatoria ------- */

Vec3 getShipPosition(void) {
    return g_ship.position;
}

Vec3 getShipForward(void) {
    return g_ship.forward;
}

void updateShip(float deltaTime) {
    ship_update(&g_ship, deltaTime);
}

/* ------- Inicializacao ------- */

void ship_init(Ship *ship) {
    memset(ship, 0, sizeof(Ship));

    ship->position = vec3_create(0.0f, 0.0f, 0.0f);
    ship->velocity = vec3_create(0.0f, 0.0f, 0.0f);
    ship->angularVelocity = vec3_create(0.0f, 0.0f, 0.0f);

    ship->forward = vec3_create(0.0f, 0.0f, -1.0f);
    ship->up      = vec3_create(0.0f, 1.0f, 0.0f);
    ship->right   = vec3_create(1.0f, 0.0f, 0.0f);

    ship->pitch = 0.0f;
    ship->yaw = 0.0f;
    ship->roll = 0.0f;

    ship->thrustPower = 25.0f;
    ship->rotationSpeed = 2.0f;
    ship->dampingLinear = 0.02f;   /* inercia: baixo amortecimento */
    ship->dampingAngular = 0.03f;

    ship->armAngle = 0.0f;
    ship->clawAngle = 30.0f;
    ship->armExtended = 0;

    ship->thrusterAngle[0] = 0.0f;
    ship->thrusterAngle[1] = 0.0f;
    ship->thrusterGlow = 0.0f;

    ship->scannerAngle = 25.0f * (float)M_PI / 180.0f;
    ship->scannerRange = 50.0f;

    ship->cameraMode = 0;
    ship->cameraDistance = 12.0f;
    ship->cameraHeight = 5.0f;

    ship->thrusting = 0;

    for (int i = 0; i < MAX_PROJECTILES; i++)
        ship->projectiles[i].active = 0;

    ship_build_bvh(ship);
}

/* ------- Construir BVH da nave ------- */

void ship_build_bvh(Ship *ship) {
    /* Malha simplificada da nave para colisao (prisma) */
    /* Corpo: caixa de 2x1x4 unidades */
    float hx = 1.0f, hy = 0.5f, hz = 2.0f;

    ship->meshTriangleCount = 12; /* 6 faces x 2 triangulos */
    ship->meshTriangles = (Triangle *)malloc(sizeof(Triangle) * 12);

    Vec3 corners[8] = {
        vec3_create(-hx, -hy, -hz), vec3_create( hx, -hy, -hz),
        vec3_create( hx,  hy, -hz), vec3_create(-hx,  hy, -hz),
        vec3_create(-hx, -hy,  hz), vec3_create( hx, -hy,  hz),
        vec3_create( hx,  hy,  hz), vec3_create(-hx,  hy,  hz)
    };

    int faces[6][4] = {
        {0,1,2,3}, {5,4,7,6}, {4,0,3,7},
        {1,5,6,2}, {3,2,6,7}, {4,5,1,0}
    };

    for (int i = 0; i < 6; i++) {
        ship->meshTriangles[i*2].v0 = corners[faces[i][0]];
        ship->meshTriangles[i*2].v1 = corners[faces[i][1]];
        ship->meshTriangles[i*2].v2 = corners[faces[i][2]];
        ship->meshTriangles[i*2+1].v0 = corners[faces[i][0]];
        ship->meshTriangles[i*2+1].v1 = corners[faces[i][2]];
        ship->meshTriangles[i*2+1].v2 = corners[faces[i][3]];
    }

    if (ship->bvh) bvh_free(ship->bvh);
    ship->bvh = bvh_build(ship->meshTriangles, ship->meshTriangleCount);
}

/* ------- Atualizacao de orientacao ------- */

static void update_orientation(Ship *ship) {
    /* Recalcular eixos a partir dos angulos de Euler (YXZ) */
    float cp = cosf(ship->pitch), sp = sinf(ship->pitch);
    float cy = cosf(ship->yaw),   sy = sinf(ship->yaw);
    float cr = cosf(ship->roll),  sr = sinf(ship->roll);

    /* Forward = direcao em que a nave aponta (-Z local) */
    ship->forward.x = -sy * cp;
    ship->forward.y = sp;
    ship->forward.z = -cy * cp;
    ship->forward = vec3_normalize(ship->forward);

    /* Right */
    ship->right.x = cy * cr + sy * sp * sr;
    ship->right.y = cp * sr;
    ship->right.z = -sy * cr + cy * sp * sr;
    ship->right = vec3_normalize(ship->right);

    /* Up = cross(forward, right) -> invertido para mao direita */
    ship->up = vec3_normalize(vec3_cross(ship->right, ship->forward));
}

/* ------- Fisica com inercia ------- */

void ship_update(Ship *ship, float dt) {
    /* Processar teclas */
    float thrustInput = 0.0f;
    float strafeInput = 0.0f;
    float vertInput = 0.0f;
    float pitchInput = 0.0f;
    float yawInput = 0.0f;
    float rollInput = 0.0f;

    if (keys['w'] || keys['W']) thrustInput += 1.0f;
    if (keys['s'] || keys['S']) thrustInput -= 1.0f;
    if (keys['a'] || keys['A']) strafeInput -= 1.0f;
    if (keys['d'] || keys['D']) strafeInput += 1.0f;
    if (keys['q'] || keys['Q']) vertInput += 1.0f;
    if (keys['e'] || keys['E']) vertInput -= 1.0f;
    if (keys['j'] || keys['J']) rollInput -= 1.0f;
    if (keys['l'] || keys['L']) rollInput += 1.0f;

    if (specialKeys[GLUT_KEY_UP])    pitchInput -= 1.0f;
    if (specialKeys[GLUT_KEY_DOWN])  pitchInput += 1.0f;
    if (specialKeys[GLUT_KEY_LEFT])  yawInput += 1.0f;
    if (specialKeys[GLUT_KEY_RIGHT]) yawInput -= 1.0f;

    /* Rotacao com inercia angular */
    ship->angularVelocity.x += pitchInput * ship->rotationSpeed * dt;
    ship->angularVelocity.y += yawInput * ship->rotationSpeed * dt;
    ship->angularVelocity.z += rollInput * ship->rotationSpeed * dt;

    /* Amortecimento angular */
    ship->angularVelocity = vec3_scale(ship->angularVelocity,
                                       1.0f - ship->dampingAngular);

    /* Aplicar rotacao */
    ship->pitch += ship->angularVelocity.x * dt;
    ship->yaw   += ship->angularVelocity.y * dt;
    ship->roll  += ship->angularVelocity.z * dt;

    /* Limitar pitch */
    if (ship->pitch > (float)M_PI * 0.49f) ship->pitch = (float)M_PI * 0.49f;
    if (ship->pitch < -(float)M_PI * 0.49f) ship->pitch = -(float)M_PI * 0.49f;

    update_orientation(ship);

    /* Propulsao com inercia linear */
    ship->thrusting = (thrustInput != 0.0f || strafeInput != 0.0f || vertInput != 0.0f);

    Vec3 thrust = vec3_create(0, 0, 0);
    if (thrustInput != 0.0f)
        thrust = vec3_add(thrust, vec3_scale(ship->forward, thrustInput * ship->thrustPower));
    if (strafeInput != 0.0f)
        thrust = vec3_add(thrust, vec3_scale(ship->right, strafeInput * ship->thrustPower));
    if (vertInput != 0.0f)
        thrust = vec3_add(thrust, vec3_scale(ship->up, vertInput * ship->thrustPower));

    /* Aceleracao (F = ma, m = 1) */
    ship->velocity = vec3_add(ship->velocity, vec3_scale(thrust, dt));

    /* Amortecimento linear (simula arrasto espacial muito leve) */
    ship->velocity = vec3_scale(ship->velocity, 1.0f - ship->dampingLinear);

    /* Posicao */
    ship->position = vec3_add(ship->position, vec3_scale(ship->velocity, dt));

    /* Propulsores articulados - animacao */
    float targetAngle = thrustInput * 15.0f;
    ship->thrusterAngle[0] += (targetAngle - ship->thrusterAngle[0]) * 5.0f * dt;
    ship->thrusterAngle[1] += (targetAngle - ship->thrusterAngle[1]) * 5.0f * dt;

    /* Brilho do propulsor */
    float targetGlow = ship->thrusting ? 1.0f : 0.0f;
    ship->thrusterGlow += (targetGlow - ship->thrusterGlow) * 4.0f * dt;

    /* Braco mecanico */
    float armTarget = ship->armExtended ? 45.0f : 0.0f;
    ship->armAngle += (armTarget - ship->armAngle) * 3.0f * dt;

    float clawTarget = ship->armExtended ? 45.0f : 15.0f;
    ship->clawAngle += (clawTarget - ship->clawAngle) * 3.0f * dt;

    /* Projeteis */
    for (int i = 0; i < MAX_PROJECTILES; i++) {
        if (!ship->projectiles[i].active) continue;
        ship->projectiles[i].position = vec3_add(
            ship->projectiles[i].position,
            vec3_scale(ship->projectiles[i].velocity, dt)
        );
        ship->projectiles[i].life -= dt;
        if (ship->projectiles[i].life <= 0.0f)
            ship->projectiles[i].active = 0;
    }
}

/* ------- Controles ------- */

void ship_key_down(Ship *ship, unsigned char key) {
    keys[(unsigned int)key] = 1;
    (void)ship;
}

void ship_key_up(Ship *ship, unsigned char key) {
    keys[(unsigned int)key] = 0;
    (void)ship;
}

void ship_special_key_down(Ship *ship, int key) {
    if (key < 256) specialKeys[key] = 1;
    (void)ship;
}

void ship_special_key_up(Ship *ship, int key) {
    if (key < 256) specialKeys[key] = 0;
    (void)ship;
}

void ship_fire_projectile(Ship *ship) {
    for (int i = 0; i < MAX_PROJECTILES; i++) {
        if (!ship->projectiles[i].active) {
            ship->projectiles[i].active = 1;
            ship->projectiles[i].position = vec3_add(ship->position,
                vec3_scale(ship->forward, 3.0f));
            ship->projectiles[i].velocity = vec3_add(ship->velocity,
                vec3_scale(ship->forward, PROJECTILE_SPEED));
            ship->projectiles[i].life = PROJECTILE_LIFETIME;
            return;
        }
    }
}

void ship_toggle_arm(Ship *ship) {
    ship->armExtended = !ship->armExtended;
}

/* ------- Camera ------- */

void ship_setup_camera(Ship *ship) {
    if (ship->cameraMode == 0) {
        /* Terceira pessoa */
        Vec3 camPos = vec3_sub(ship->position,
            vec3_scale(ship->forward, ship->cameraDistance));
        camPos = vec3_add(camPos, vec3_scale(ship->up, ship->cameraHeight));

        Vec3 lookAt = vec3_add(ship->position, vec3_scale(ship->forward, 5.0f));

        gluLookAt(camPos.x, camPos.y, camPos.z,
                  lookAt.x, lookAt.y, lookAt.z,
                  ship->up.x, ship->up.y, ship->up.z);
    } else {
        /* Primeira pessoa (cockpit) */
        Vec3 camPos = vec3_add(ship->position, vec3_scale(ship->up, 0.8f));
        camPos = vec3_add(camPos, vec3_scale(ship->forward, 1.5f));
        Vec3 lookAt = vec3_add(camPos, vec3_scale(ship->forward, 10.0f));

        gluLookAt(camPos.x, camPos.y, camPos.z,
                  lookAt.x, lookAt.y, lookAt.z,
                  ship->up.x, ship->up.y, ship->up.z);
    }
}

/* ------- Renderizacao hierarquica da nave ------- */

static void draw_ship_body(void) {
    /* Corpo principal - fuselagem aerodinamica */
    glPushMatrix();

    GLfloat bodyColor[]   = {0.6f, 0.65f, 0.7f, 1.0f};
    GLfloat bodySpec[]    = {0.9f, 0.9f, 0.9f, 1.0f};
    glMaterialfv(GL_FRONT, GL_AMBIENT_AND_DIFFUSE, bodyColor);
    glMaterialfv(GL_FRONT, GL_SPECULAR, bodySpec);
    glMaterialf(GL_FRONT, GL_SHININESS, 60.0f);

    /* Corpo principal - prisma achatado */
    glScalef(1.0f, 0.5f, 2.0f);
    glutSolidCube(2.0f);
    glPopMatrix();

    /* Cabine (cockpit) */
    glPushMatrix();
    GLfloat cockpitColor[] = {0.2f, 0.5f, 0.8f, 0.8f};
    glMaterialfv(GL_FRONT, GL_AMBIENT_AND_DIFFUSE, cockpitColor);
    glTranslatef(0.0f, 0.5f, -0.8f);
    glScalef(0.6f, 0.4f, 0.6f);
    glutSolidSphere(1.0, 12, 8);
    glPopMatrix();

    /* Antena */
    glPushMatrix();
    GLfloat antennaColor[] = {0.9f, 0.2f, 0.2f, 1.0f};
    glMaterialfv(GL_FRONT, GL_AMBIENT_AND_DIFFUSE, antennaColor);
    glTranslatef(0.0f, 0.8f, 0.0f);
    glRotatef(-90.0f, 1, 0, 0);
    glutSolidCone(0.05, 0.6, 6, 2);
    glPopMatrix();
}

static void draw_thruster(float angle, float glow) {
    glPushMatrix();

    /* Articulacao do propulsor */
    glRotatef(angle, 1, 0, 0);

    /* Corpo do propulsor */
    GLfloat thrustColor[] = {0.4f, 0.4f, 0.5f, 1.0f};
    glMaterialfv(GL_FRONT, GL_AMBIENT_AND_DIFFUSE, thrustColor);
    glScalef(0.3f, 0.3f, 0.8f);
    glutSolidCube(1.5f);
    glScalef(1.0f/0.3f, 1.0f/0.3f, 1.0f/0.8f);

    /* Bocal do propulsor */
    glTranslatef(0.0f, 0.0f, 0.7f);
    glRotatef(180.0f, 0, 1, 0);
    glutSolidCone(0.2, 0.4, 8, 2);

    /* Chama (se propulsando) */
    if (glow > 0.01f) {
        glDisable(GL_LIGHTING);
        GLfloat flameColor[] = {1.0f, 0.5f + glow * 0.3f, 0.1f, glow};
        glMaterialfv(GL_FRONT, GL_EMISSION, flameColor);
        glColor4f(1.0f, 0.6f, 0.1f, glow);
        glutSolidCone(0.15, 0.3 + glow * 0.5, 8, 2);
        glEnable(GL_LIGHTING);
        GLfloat noEmission[] = {0.0f, 0.0f, 0.0f, 1.0f};
        glMaterialfv(GL_FRONT, GL_EMISSION, noEmission);
    }

    glPopMatrix();
}

static void draw_mechanical_arm(float armAngle, float clawAngle) {
    glPushMatrix();

    GLfloat armColor[] = {0.5f, 0.5f, 0.55f, 1.0f};
    glMaterialfv(GL_FRONT, GL_AMBIENT_AND_DIFFUSE, armColor);

    /* Ombro */
    glTranslatef(0.0f, -0.3f, -1.5f);
    glutSolidSphere(0.15, 8, 6);

    /* Braco superior - articula no ombro */
    glRotatef(armAngle, 1, 0, 0);
    glTranslatef(0.0f, -0.5f, 0.0f);
    glPushMatrix();
    glScalef(0.1f, 0.5f, 0.1f);
    glutSolidCube(1.0f);
    glPopMatrix();

    /* Cotovelo */
    glTranslatef(0.0f, -0.5f, 0.0f);
    glutSolidSphere(0.12, 8, 6);

    /* Antebraco */
    glRotatef(armAngle * 0.5f, 1, 0, 0);
    glTranslatef(0.0f, -0.4f, 0.0f);
    glPushMatrix();
    glScalef(0.08f, 0.4f, 0.08f);
    glutSolidCube(1.0f);
    glPopMatrix();

    /* Garra */
    glTranslatef(0.0f, -0.4f, 0.0f);

    GLfloat clawColor[] = {0.7f, 0.3f, 0.1f, 1.0f};
    glMaterialfv(GL_FRONT, GL_AMBIENT_AND_DIFFUSE, clawColor);

    /* Dedo esquerdo */
    glPushMatrix();
    glRotatef(-clawAngle, 0, 0, 1);
    glTranslatef(-0.1f, -0.2f, 0.0f);
    glScalef(0.05f, 0.2f, 0.05f);
    glutSolidCube(1.0f);
    glPopMatrix();

    /* Dedo direito */
    glPushMatrix();
    glRotatef(clawAngle, 0, 0, 1);
    glTranslatef(0.1f, -0.2f, 0.0f);
    glScalef(0.05f, 0.2f, 0.05f);
    glutSolidCube(1.0f);
    glPopMatrix();

    glPopMatrix();
}

void ship_render(Ship *ship) {
    glPushMatrix();

    /* Transladar para posicao da nave */
    glTranslatef(ship->position.x, ship->position.y, ship->position.z);

    /* Rotacao da nave */
    glRotatef(ship->yaw * 180.0f / (float)M_PI, 0, 1, 0);
    glRotatef(ship->pitch * 180.0f / (float)M_PI, 1, 0, 0);
    glRotatef(ship->roll * 180.0f / (float)M_PI, 0, 0, 1);

    /* Luz de sinalizacao da nave (iluminacao dinamica - Req. 2.4) */
    GLfloat lightPos[] = {0.0f, 1.0f, -2.0f, 1.0f};
    GLfloat lightDiffuse[] = {0.3f, 0.3f, 0.5f, 1.0f};
    GLfloat lightAmbient[] = {0.05f, 0.05f, 0.08f, 1.0f};
    glLightfv(GL_LIGHT1, GL_POSITION, lightPos);
    glLightfv(GL_LIGHT1, GL_DIFFUSE, lightDiffuse);
    glLightfv(GL_LIGHT1, GL_AMBIENT, lightAmbient);
    glLightf(GL_LIGHT1, GL_CONSTANT_ATTENUATION, 1.0f);
    glLightf(GL_LIGHT1, GL_LINEAR_ATTENUATION, 0.05f);
    glLightf(GL_LIGHT1, GL_QUADRATIC_ATTENUATION, 0.01f);
    glEnable(GL_LIGHT1);

    /* (1) Corpo principal */
    draw_ship_body();

    /* (2) Propulsores articulados - esquerdo */
    glPushMatrix();
    glTranslatef(-1.2f, 0.0f, 1.0f);
    draw_thruster(ship->thrusterAngle[0], ship->thrusterGlow);
    glPopMatrix();

    /* (2) Propulsores articulados - direito */
    glPushMatrix();
    glTranslatef(1.2f, 0.0f, 1.0f);
    draw_thruster(ship->thrusterAngle[1], ship->thrusterGlow);
    glPopMatrix();

    /* (3) Braco mecanico / garra funcional */
    draw_mechanical_arm(ship->armAngle, ship->clawAngle);

    glPopMatrix();

    /* Renderizar projeteis */
    glDisable(GL_LIGHTING);
    for (int i = 0; i < MAX_PROJECTILES; i++) {
        if (!ship->projectiles[i].active) continue;
        glPushMatrix();
        Vec3 p = ship->projectiles[i].position;
        glTranslatef(p.x, p.y, p.z);
        glColor3f(1.0f, 0.8f, 0.0f);
        glutSolidSphere(0.15, 6, 4);
        glPopMatrix();
    }
    glEnable(GL_LIGHTING);
}

/* ------- Scanner frontal (cone de visao - Req. 2.6) ------- */

int ship_point_in_scanner(Ship *ship, Vec3 point) {
    Vec3 toPoint = vec3_sub(point, ship->position);
    float dist = vec3_length(toPoint);

    if (dist > ship->scannerRange || dist < 0.001f) return 0;

    /* cos(theta) = d . v / |v|   (formula do projeto) */
    float cosAngle = vec3_dot(ship->forward, vec3_normalize(toPoint));

    return cosAngle >= cosf(ship->scannerAngle);
}

void ship_render_scanner(Ship *ship) {
    glDisable(GL_LIGHTING);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    /* Desenhar cone de visao semi-transparente */
    float range = ship->scannerRange;
    float halfAngle = ship->scannerAngle;
    float coneRadius = range * tanf(halfAngle);
    int segments = 24;

    glColor4f(0.0f, 1.0f, 0.5f, 0.08f);

    glPushMatrix();
    glTranslatef(ship->position.x, ship->position.y, ship->position.z);

    /* Alinhar cone com a direcao da nave */
    float ax = ship->forward.x, ay = ship->forward.y, az = ship->forward.z;
    float angle = acosf(-az) * 180.0f / (float)M_PI;
    if (fabsf(az + 1.0f) > 0.001f) {
        glRotatef(angle, ay, -ax, 0.0f);
    }
    if (az > 0.999f) {
        glRotatef(180.0f, 0, 1, 0);
    }

    glBegin(GL_TRIANGLE_FAN);
    glVertex3f(0, 0, 0);
    for (int i = 0; i <= segments; i++) {
        float theta = 2.0f * (float)M_PI * (float)i / segments;
        float x = coneRadius * cosf(theta);
        float y = coneRadius * sinf(theta);
        glVertex3f(x, y, -range);
    }
    glEnd();

    /* Linhas do contorno */
    glColor4f(0.0f, 1.0f, 0.5f, 0.3f);
    glBegin(GL_LINES);
    for (int i = 0; i < segments; i += segments/8) {
        float theta = 2.0f * (float)M_PI * (float)i / segments;
        float x = coneRadius * cosf(theta);
        float y = coneRadius * sinf(theta);
        glVertex3f(0, 0, 0);
        glVertex3f(x, y, -range);
    }
    glEnd();

    glPopMatrix();

    glDisable(GL_BLEND);
    glEnable(GL_LIGHTING);
}
