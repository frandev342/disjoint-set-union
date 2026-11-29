CC      := gcc
CFLAGS  := -std=c11 -O2 -Wall -Wextra

BUILD_DIR := build
BIN_DIR   := bin

# Directorios del repositorio
SIMPLE_DIR   := dsu-simple-union
WEIGHTED_DIR := dsu-weighted-union-heuristic
FOREST_DIR   := dsu-disjoint-set-forests
PROBLEM_DIR  := problem
EXP_DIR      := experimental-analysis

# Objetos de librerias base
SIMPLE_OBJ   := $(BUILD_DIR)/dsu-simple-union.o
WEIGHTED_OBJ := $(BUILD_DIR)/dsu-wuh.o
FOREST_OBJ   := $(BUILD_DIR)/dsu-disjoint-set-forests.o
LIB_OBJS     := $(SIMPLE_OBJ) $(WEIGHTED_OBJ) $(FOREST_OBJ)

# Ejecutables
PROBLEM_BIN  := $(BIN_DIR)/sol_25d
EXP_BIN      := $(BIN_DIR)/benchmark

.PHONY: all libs simple weighted forest problem experiment \
        run-problem run-experiment bench test clean help

all: libs problem experiment

$(BUILD_DIR) $(BIN_DIR):
	@mkdir -p $@

# --- 1. Librerias de representaciones DSU ---
libs: $(LIB_OBJS)

simple: $(SIMPLE_OBJ)
weighted: $(WEIGHTED_OBJ)
forest: $(FOREST_OBJ)

$(SIMPLE_OBJ): $(SIMPLE_DIR)/dsu-simple-union.c $(SIMPLE_DIR)/dsu-simple-union.h | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@

$(WEIGHTED_OBJ): $(WEIGHTED_DIR)/dsu-wuh.c $(WEIGHTED_DIR)/dsu-wuh.h | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@

$(FOREST_OBJ): $(FOREST_DIR)/dsu-disjoint-set-forests.c $(FOREST_DIR)/dsu-disjoint-set-forests.h | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@

# --- 2. Problema competitivo: Codeforces 25D ---
problem: $(PROBLEM_BIN)

$(PROBLEM_BIN): $(PROBLEM_DIR)/dsu.c $(PROBLEM_DIR)/main.c $(PROBLEM_DIR)/dsu.h | $(BIN_DIR)
	$(CC) $(CFLAGS) $(PROBLEM_DIR)/dsu.c $(PROBLEM_DIR)/main.c -o $@

run-problem: $(PROBLEM_BIN)
	@echo "Ejecutando solucion CF 25D con ejemplo de la presentacion (n=7):"
	@printf "7\n1 2\n2 3\n3 1\n4 5\n5 6\n6 7\n" | ./$(PROBLEM_BIN)

# --- 3. Analisis experimental ---
experiment: $(EXP_BIN)

$(EXP_BIN): $(EXP_DIR)/benchmark.c | $(BIN_DIR)
	$(CC) $(CFLAGS) $< -o $@

run-experiment: $(EXP_BIN)
	./$(EXP_BIN)

bench: run-experiment

# --- 4. Verificacion y limpieza ---
test: all
	@echo "[TEST] Verificando compilacion de modulos y caso base de Codeforces 25D..."
	@out=$$(printf "7\n1 2\n2 3\n3 1\n4 5\n5 6\n6 7\n" | ./$(PROBLEM_BIN)); \
	echo "$$out"; \
	first_line=$$(printf "%s\n" "$$out" | head -n 1); \
	if [ "$$first_line" != "1" ]; then \
		echo "[FAIL] Se esperaba 1 dia en CF 25D, se obtuvo: $$first_line"; \
		exit 1; \
	fi
	@echo "[OK] Todas las verificaciones pasaron."

clean:
	rm -rf $(BUILD_DIR) $(BIN_DIR) *.o *.out

help:
	@echo "Uso: make [objetivo]"
	@echo ""
	@echo "Objetivos disponibles:"
	@echo "  all             Compila librerias DSU, problema 25D y benchmark experimental"
	@echo "  libs            Compila los 3 modulos (.o) en build/"
	@echo "  simple          Compila dsu-simple-union/"
	@echo "  weighted        Compila dsu-weighted-union-heuristic/"
	@echo "  forest          Compila dsu-disjoint-set-forests/"
	@echo "  problem         Compila problem/ -> $(PROBLEM_BIN)"
	@echo "  experiment      Compila experimental-analysis/ -> $(EXP_BIN)"
	@echo "  run-problem     Ejecuta $(PROBLEM_BIN) con el ejemplo n=7 de las diapositivas"
	@echo "  run-experiment  Ejecuta el benchmark del analisis experimental (alias: bench)"
	@echo "  test            Compila todo y valida el caso de prueba de Codeforces 25D"
	@echo "  clean           Elimina build/, bin/, *.o y *.out"
