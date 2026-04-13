/* ========================================================================= */
/*  main.c - Sistema Integrado de Simulacao Espacial                         */
/*  Computacao Grafica - OpenGL classico + GLUT                              */
/*                                                                           */
/*  Integracao dos 3 subsistemas:                                            */
/*    Grupo 1: Nave + Controle + Fisica   (ship.c)                           */
/*    Grupo 2: Ambiente + Asteroides      (asteroid.c)                       */
/*    Grupo 3: Colisao + HUD + Gameplay   (collision.c)                      */
/*                                                                           */
/*  Compilar: make                                                           */
/*  Executar: ./space_sim                                                    */
/* ========================================================================= */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <time.h>

#ifdef __APPLE__
#include <GLUT/glut.h>
#else
#include <GL/glut.h>
#endif

#include "vec3.h"
#include "bvh.h"
#include "ship.h"
#include "asteroid.h"
#include "collision.h"

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

/* ---- Constantes ---- */
#define WINDOW_W 1280
#define WINDOW_H 720
#define WINDOW_TITLE "Simulador Espacial - Computacao Grafica"

/* ---- Variaveis globais ---- */
static int windowW = WINDOW_W;
static int windowH = WINDOW_H;
static int lastTime = 0;
/* static int running = 1; -> controle feito via glutMainLoop */

/* ========================================================================= */
/*  Iluminacao Dinamica (Req. 2.4)                                           */
/* ========================================================================= */

static void setup_lighting(void) {
    glEnable(GL_LIGHTING);
    glEnable(GL_NORMALIZE);
    glShadeModel(GL_SMOOTH);

    /* Luz 0: Estrela distante (luz direcional principal) */
    GLfloat starPos[]     = {100.0f, 80.0f, 50.0f, 0.0f};  /* w=0 -> direcional */
    GLfloat starAmbient[] = {0.08f, 0.08f, 0.1f, 1.0f};
    GLfloat starDiffuse[] = {0.9f, 0.85f, 0.7f, 1.0f};
    GLfloat starSpecular[]= {1.0f, 0.95f, 0.8f, 1.0f};

    glLightfv(GL_LIGHT0, GL_POSITION, starPos);
    glLightfv(GL_LIGHT0, GL_AMBIENT, starAmbient);
    glLightfv(GL_LIGHT0, GL_DIFFUSE, starDiffuse);
    glLightfv(GL_LIGHT0, GL_SPECULAR, starSpecular);
    glEnable(GL_LIGHT0);

    /* Luz 1: Luzes de sinalizacao da nave (configurada em ship_render) */
    glEnable(GL_LIGHT1);

    /* Ambient global */
    GLfloat globalAmbient[] = {0.05f, 0.05f, 0.08f, 1.0f};
    glLightModelfv(GL_LIGHT_MODEL_AMBIENT, globalAmbient);
    glLightModeli(GL_LIGHT_MODEL_LOCAL_VIEWER, GL_TRUE);
}

/* ========================================================================= */
/*  Renderizacao da cena                                                     */
/* ========================================================================= */

static void renderScene(void) {
    /* Estrelas de fundo (posicao relativa a camera) */
    glPushMatrix();
    glTranslatef(g_ship.position.x, g_ship.position.y, g_ship.position.z);
    environment_render_stars();
    glPopMatrix();

    /* Asteroides */
    asteroids_render();

    /* Modulos de resgate */
    modules_render();

    /* Nave (nao renderizar em primeira pessoa, ou renderizar parcial) */
    if (g_ship.cameraMode == 0) {
        ship_render(&g_ship);
    }

    /* Scanner frontal */
    if (g_game.showScanner) {
        ship_render_scanner(&g_ship);
    }

    /* Debug: visualizar AABBs */
    if (g_game.showDebugAABB) {
        glDisable(GL_LIGHTING);
        for (int i = 0; i < g_asteroidCount; i++) {
            if (!g_asteroids[i].active) continue;

            /* AABB do asteroide no mundo */
            glColor3f(1.0f, 1.0f, 0.0f);
            glPushMatrix();
            /* O BVH local precisa ser transladado */
            glTranslatef(g_asteroids[i].position.x,
                        g_asteroids[i].position.y,
                        g_asteroids[i].position.z);
            bvh_debug_render(g_asteroids[i].bvh, 3);
            glPopMatrix();
        }

        /* AABB da nave */
        glColor3f(0.0f, 1.0f, 1.0f);
        glPushMatrix();
        glTranslatef(g_ship.position.x, g_ship.position.y, g_ship.position.z);
        bvh_debug_render(g_ship.bvh, 2);
        glPopMatrix();

        glEnable(GL_LIGHTING);
    }
}

/* ========================================================================= */
/*  Callbacks GLUT                                                           */
/* ========================================================================= */

static void display(void) {
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    /* Perspectiva */
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluPerspective(60.0, (double)windowW / (double)windowH, 0.5, 600.0);

    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();

    /* Camera (Req. 2.2) */
    ship_setup_camera(&g_ship);

    /* Iluminacao */
    setup_lighting();

    /* Cena */
    renderScene();

    /* HUD (Req. 3.3) */
    renderHUD(g_game.score, g_game.lives);

    glutSwapBuffers();
}

static void reshape(int w, int h) {
    if (h == 0) h = 1;
    windowW = w;
    windowH = h;
    glViewport(0, 0, w, h);
}

/* Fluxo de execucao principal (Req. 6) */
static void update(int value) {
    (void)value;

    int currentTime = glutGet(GLUT_ELAPSED_TIME);
    float dt = (currentTime - lastTime) / 1000.0f;
    lastTime = currentTime;

    /* Limitar deltaTime */
    if (dt > 0.05f) dt = 0.05f;
    if (dt < 0.001f) dt = 0.001f;

    if (g_game.state == GAME_PLAYING) {
        /* while(running) { */
        /*   updateShip(dt); */
        updateShip(dt);

        /*   checkCollision(getShipPosition()); */
        game_check_all_collisions(dt);

        /*   (atualizar ambiente) */
        asteroids_update(dt);
        modules_update(dt);

        /*   game_update(dt); */
        game_update(dt);
        /* } */
    }

    /*   renderScene(); renderHUD(); -> no display() */
    glutPostRedisplay();
    glutTimerFunc(16, update, 0); /* ~60 FPS */
}

/* ------- Teclado ------- */

static void keyboard_down(unsigned char key, int x, int y) {
    (void)x; (void)y;

    ship_key_down(&g_ship, key);

    switch (key) {
        case 27: /* ESC */
            asteroids_cleanup();
            exit(0);
            break;

        case ' ': /* Disparo */
            if (g_game.state == GAME_PLAYING)
                ship_fire_projectile(&g_ship);
            break;

        case 'c': case 'C': /* Alternar camera */
            g_ship.cameraMode = !g_ship.cameraMode;
            break;

        case 'g': case 'G': /* Braco mecanico */
            ship_toggle_arm(&g_ship);
            break;

        case 'b': case 'B': /* Debug AABB */
            g_game.showDebugAABB = !g_game.showDebugAABB;
            break;

        case 'n': case 'N': /* Scanner */
            g_game.showScanner = !g_game.showScanner;
            break;

        case 'p': case 'P': /* Pause */
            if (g_game.state == GAME_PLAYING)
                g_game.state = GAME_PAUSED;
            else if (g_game.state == GAME_PAUSED)
                g_game.state = GAME_PLAYING;
            break;

        case 'r': case 'R': /* Reset */
            game_reset();
            break;
    }
}

static void keyboard_up(unsigned char key, int x, int y) {
    (void)x; (void)y;
    ship_key_up(&g_ship, key);
}

static void special_down(int key, int x, int y) {
    (void)x; (void)y;
    ship_special_key_down(&g_ship, key);
}

static void special_up(int key, int x, int y) {
    (void)x; (void)y;
    ship_special_key_up(&g_ship, key);
}

/* ========================================================================= */
/*  Inicializacao OpenGL                                                     */
/* ========================================================================= */

static void init_opengl(void) {
    glClearColor(0.01f, 0.01f, 0.03f, 1.0f);
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LEQUAL);
    glEnable(GL_COLOR_MATERIAL);
    glColorMaterial(GL_FRONT, GL_AMBIENT_AND_DIFFUSE);

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    glHint(GL_PERSPECTIVE_CORRECTION_HINT, GL_NICEST);

    /* Anti-aliasing de linhas */
    glEnable(GL_LINE_SMOOTH);
    glHint(GL_LINE_SMOOTH_HINT, GL_NICEST);

    glEnable(GL_POINT_SMOOTH);
}

/* ========================================================================= */
/*  Main                                                                     */
/* ========================================================================= */

int main(int argc, char **argv) {
    printf("============================================\n");
    printf("  Sistema Integrado de Simulacao Espacial\n");
    printf("  Computacao Grafica - OpenGL\n");
    printf("============================================\n\n");
    printf("Controles:\n");
    printf("  W/S      - Propulsao frente/tras\n");
    printf("  A/D      - Strafe esq/dir\n");
    printf("  Q/E      - Subir/descer\n");
    printf("  Setas    - Rotacao (pitch/yaw)\n");
    printf("  J/L      - Roll\n");
    printf("  SPACE    - Disparar projetil\n");
    printf("  C        - Alternar camera (1a/3a pessoa)\n");
    printf("  G        - Ativar braco mecanico\n");
    printf("  B        - Visualizar AABBs (debug)\n");
    printf("  N        - Mostrar/ocultar scanner\n");
    printf("  P        - Pausar\n");
    printf("  R        - Reiniciar\n");
    printf("  ESC      - Sair\n\n");
    printf("Objetivo: Colete todos os modulos verdes!\n");
    printf("          Desvie ou destrua asteroides!\n\n");

    /* GLUT init */
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB | GLUT_DEPTH);
    glutInitWindowSize(WINDOW_W, WINDOW_H);
    glutInitWindowPosition(100, 50);
    glutCreateWindow(WINDOW_TITLE);

    /* OpenGL init */
    init_opengl();

    /* Inicializar subsistemas */
    ship_init(&g_ship);       /* Grupo 1 */
    asteroids_init();         /* Grupo 2 */
    modules_init();           /* Grupo 2 */
    game_init();              /* Grupo 3 */

    printf("Inicializacao completa!\n");
    printf("  Asteroides: %d\n", g_asteroidCount);
    printf("  Modulos de resgate: %d\n", g_moduleCount);

    /* Callbacks */
    glutDisplayFunc(display);
    glutReshapeFunc(reshape);
    glutKeyboardFunc(keyboard_down);
    glutKeyboardUpFunc(keyboard_up);
    glutSpecialFunc(special_down);
    glutSpecialUpFunc(special_up);

    glutIgnoreKeyRepeat(1);

    /* Timer */
    lastTime = glutGet(GLUT_ELAPSED_TIME);
    glutTimerFunc(16, update, 0);

    /* Loop principal */
    glutMainLoop();

    /* Cleanup */
    asteroids_cleanup();

    return 0;
}
