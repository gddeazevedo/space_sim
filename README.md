# Sistema Integrado de Simulação Espacial

## Documento Técnico

Aplicação 3D interativa em C ANSI com OpenGL clássico que simula uma nave de resgate
operando em um campo de detritos espaciais e asteroides.

---

## Compilação e Execução

### Dependências
- GCC (compilador C)
- OpenGL + GLU
- FreeGLUT (Linux) ou GLUT (macOS)

### Instalação das dependências (Linux/Ubuntu)
```bash
sudo apt-get install build-essential freeglut3-dev
```

### Compilar e executar
```bash
make
./space_sim
```

### Limpar build
```bash
make clean
```

---

## Arquitetura do Sistema

O sistema é dividido em 3 subsistemas conforme a especificação:

### Grupo 1: Nave + Controle + Física (`ship.c`)
- **Modelagem hierárquica**: corpo(1) → propulsores articulados(2) → braço mecânico/garra(3)
- **Inércia espacial**: aceleração e rotação nos 3 eixos (x, y, z) com amortecimento mínimo
- **Câmeras**: 1ª pessoa (cockpit) e 3ª pessoa (traseira)
- **Scanner frontal**: cone de visão com teste por produto escalar
- **Controle por teclado**: WASD + setas + disparo
- **Interface**: `getShipPosition()`, `getShipForward()`, `updateShip(deltaTime)`

### Grupo 2: Ambiente + Asteroides (`asteroid.c`)
- **Geração procedural**: icosaedro subdividido com deformação irregular
- **3 tipos de complexidade**: pequeno (20 faces), médio (80 faces), grande (320 faces)
- **AABB local e global** para cada asteroide
- **BVH por asteroide** construída sobre os triângulos da malha
- **Módulos de resgate**: octaedros pulsantes espalhados pelo cenário
- **Skybox**: 800 estrelas de fundo
- **Interface**: `getAsteroids()`, `getAsteroidCount()`

### Grupo 3: Colisão + HUD + Gameplay (`collision.c`)
- **Detecção de colisão**: esfera vs AABB (fase ampla) → BVH vs BVH (fase estreita)
- **Colisão de projéteis**: raio vs AABB dos asteroides
- **Coleta de módulos**: proximidade + bônus por scanner
- **HUD**: pontuação, vidas, módulos, velocidade, mini-radar, mira central
- **Estados**: MENU, PLAYING, PAUSED, GAME_OVER, WIN
- **Interface**: `checkCollision(shipPos)`, `renderHUD(score, lives)`

### BVH (`bvh.c`)
- Construção recursiva com divisão por eixo mais longo (median split)
- Folhas com até 4 triângulos
- Travessia com poda espacial
- Testes: AABB vs BVH, ponto vs BVH, BVH vs BVH, raio vs BVH (Möller-Trumbore)
- Visualização debug dos nós AABB

---

## Controles

| Tecla | Ação |
|-------|------|
| W/S | Propulsão frente/trás |
| A/D | Strafe esquerda/direita |
| Q/E | Subir/descer |
| ↑/↓ | Pitch (inclinação) |
| ←/→ | Yaw (rotação horizontal) |
| J/L | Roll (rotação no eixo) |
| SPACE | Disparar projétil |
| C | Alternar câmera (1ª/3ª pessoa) |
| G | Ativar/recolher braço mecânico |
| B | Visualizar AABBs (debug) |
| N | Mostrar/ocultar scanner |
| P | Pausar |
| R | Reiniciar |
| ESC | Sair |

---

## Estruturas de Dados

```c
// Vetor 3D (interface obrigatória)
typedef struct { float x, y, z; } Vec3;

// AABB
typedef struct { Vec3 min, max; } AABB;

// Triângulo
typedef struct { Vec3 v0, v1, v2; } Triangle;

// Nó da BVH (Req. 4.1)
typedef struct BVHNode {
    AABB box;
    struct BVHNode *left, *right;
    Triangle *triangles;  // apenas em folhas
    int triangleCount;
} BVHNode;
```

---

## Fluxo de Execução (Req. 6)

```c
while (running) {
    updateShip(dt);                        // Grupo 1
    checkCollision(getShipPosition());     // Grupo 3
    renderScene();                         // Todos
    renderHUD(score, lives);               // Grupo 3
}
```

---

## Objetivo do Jogo

- Coletar todos os **módulos de resgate** (octaedros verdes pulsantes)
- Desviar de **asteroides** ou destruí-los com projéteis
- Usar o **scanner frontal** para identificar objetos à frente (bônus de pontuação)
- Sobreviver com 3 vidas

## Pontuação

- Módulo coletado no scanner: **+500 pts**
- Módulo coletado fora do scanner: **+200 pts**
- Asteroide destruído: **+100/200/300 pts** (baseado no tamanho)
- Colisão com asteroide: **-50 pts** e **-1 vida**
