# ============================================================================
# Makefile - Sistema Integrado de Simulacao Espacial
# Computacao Grafica - C ANSI com OpenGL classico
# ============================================================================

CC = gcc
CFLAGS = -Wall -Wextra -std=c99 -O2 -Iinclude
TARGET = space_sim

# Deteccao de SO
UNAME := $(shell uname -s)

ifeq ($(UNAME), Darwin)
    # macOS
    LDFLAGS = -framework OpenGL -framework GLUT
else
    # Linux
    LDFLAGS = -lGL -lGLU -lglut -lm
endif

# Arquivos fonte
SRC_DIR = src
SOURCES = $(SRC_DIR)/main.c \
          $(SRC_DIR)/ship.c \
          $(SRC_DIR)/asteroid.c \
          $(SRC_DIR)/collision.c \
          $(SRC_DIR)/bvh.c

# Arquivos objeto
OBJ_DIR = obj
OBJECTS = $(patsubst $(SRC_DIR)/%.c, $(OBJ_DIR)/%.o, $(SOURCES))

# Regras
.PHONY: all clean run

all: $(TARGET)

$(TARGET): $(OBJECTS)
	$(CC) $(OBJECTS) -o $@ $(LDFLAGS)
	@echo ""
	@echo "Build completo! Execute com: ./$(TARGET)"

$(OBJ_DIR)/%.o: $(SRC_DIR)/%.c | $(OBJ_DIR)
	$(CC) $(CFLAGS) -c $< -o $@

$(OBJ_DIR):
	mkdir -p $(OBJ_DIR)

clean:
	rm -rf $(OBJ_DIR) $(TARGET)

run: $(TARGET)
	./$(TARGET)

# Dependencias
$(OBJ_DIR)/main.o: $(SRC_DIR)/main.c include/vec3.h include/bvh.h include/ship.h include/asteroid.h include/collision.h
$(OBJ_DIR)/ship.o: $(SRC_DIR)/ship.c include/ship.h include/vec3.h include/bvh.h
$(OBJ_DIR)/asteroid.o: $(SRC_DIR)/asteroid.c include/asteroid.h include/vec3.h include/bvh.h
$(OBJ_DIR)/collision.o: $(SRC_DIR)/collision.c include/collision.h include/ship.h include/asteroid.h include/vec3.h include/bvh.h
$(OBJ_DIR)/bvh.o: $(SRC_DIR)/bvh.c include/bvh.h include/vec3.h
