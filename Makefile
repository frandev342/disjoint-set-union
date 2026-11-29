CC      := gcc
CFLAGS  := -std=c11 -O2 -Wall -Wextra

BUILD_DIR := build
BIN_DIR   := bin
TEST_BIN_DIR := $(BIN_DIR)/tests

# Directorios del repositorio
SIMPLE_DIR   := dsu-simple-union
WEIGHTED_DIR := dsu-weighted-union-heuristic
FOREST_DIR   := dsu-disjoint-set-forests
PROBLEM_DIR  := problem
EXP_DIR      := experimental-analysis
TESTS_DIR    := tests

# Objetos de librerias base
SIMPLE_OBJ   := $(BUILD_DIR)/dsu-simple-union.o
WEIGHTED_OBJ := $(BUILD_DIR)/dsu-wuh.o
FOREST_OBJ   := $(BUILD_DIR)/dsu-disjoint-set-forests.o
PROBLEM_OBJ  := $(BUILD_DIR)/problem-dsu.o
LIB_OBJS     := $(SIMPLE_OBJ) $(WEIGHTED_OBJ) $(FOREST_OBJ)

# Ejecutables principales y de pruebas
PROBLEM_BIN  := $(BIN_DIR)/sol_25d
EXP_BIN      := $(BIN_DIR)/benchmark

TEST_BINS := $(TEST_BIN_DIR)/test_simple \
             $(TEST_BIN_DIR)/test_weighted \
             $(TEST_BIN_DIR)/test_forest \
             $(TEST_BIN_DIR)/test_problem_dsu

.PHONY: all libs simple weighted forest problem experiment tests \
        run-problem run-experiment bench test clean help

all: libs problem experiment tests

$(BUILD_DIR) $(BIN_DIR) $(TEST_BIN_DIR):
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

$(PROBLEM_OBJ): $(PROBLEM_DIR)/dsu.c $(PROBLEM_DIR)/dsu.h | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@

$(PROBLEM_BIN): $(PROBLEM_OBJ) $(PROBLEM_DIR)/main.c $(PROBLEM_DIR)/dsu.h | $(BIN_DIR)
	$(CC) $(CFLAGS) $(PROBLEM_OBJ) $(PROBLEM_DIR)/main.c -o $@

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

# --- 4. Casos de prueba y condiciones limite ---
tests: $(TEST_BINS)

$(TEST_BIN_DIR)/test_simple: $(TESTS_DIR)/test_simple.c $(SIMPLE_OBJ) | $(TEST_BIN_DIR)
	$(CC) $(CFLAGS) $^ -o $@

$(TEST_BIN_DIR)/test_weighted: $(TESTS_DIR)/test_weighted.c $(WEIGHTED_OBJ) | $(TEST_BIN_DIR)
	$(CC) $(CFLAGS) $^ -o $@

$(TEST_BIN_DIR)/test_forest: $(TESTS_DIR)/test_forest.c $(FOREST_OBJ) | $(TEST_BIN_DIR)
	$(CC) $(CFLAGS) $^ -o $@

$(TEST_BIN_DIR)/test_problem_dsu: $(TESTS_DIR)/test_problem_dsu.c $(PROBLEM_OBJ) | $(TEST_BIN_DIR)
	$(CC) $(CFLAGS) $^ -o $@

test: all
	@echo "=== 1. Pruebas unitarias y condiciones limite ==="
	@./$(TEST_BIN_DIR)/test_simple
	@./$(TEST_BIN_DIR)/test_weighted
	@./$(TEST_BIN_DIR)/test_forest
	@./$(TEST_BIN_DIR)/test_problem_dsu
	@echo ""
	@echo "=== 2. Pruebas de integracion en Codeforces 25D ==="
	@set -e; \
	out1=$$(printf "1\n" | ./$(PROBLEM_BIN) | head -n 1); \
	[ "$$out1" = "0" ] || { echo "[FAIL] n=1 esperaba 0, obtuvo $$out1"; exit 1; }; \
	echo "[CF 25D n=1 sin aristas] OK (0 dias)"; \
	out2=$$(printf "2\n1 2\n" | ./$(PROBLEM_BIN) | head -n 1); \
	[ "$$out2" = "0" ] || { echo "[FAIL] n=2 esperaba 0, obtuvo $$out2"; exit 1; }; \
	echo "[CF 25D n=2 minimo del enunciado] OK (0 dias)"; \
	out3=$$(printf "5\n1 2\n1 3\n1 4\n1 5\n" | ./$(PROBLEM_BIN) | head -n 1); \
	[ "$$out3" = "0" ] || { echo "[FAIL] n=5 arbol esperaba 0, obtuvo $$out3"; exit 1; }; \
	echo "[CF 25D n=5 arbol sin ciclos] OK (0 dias)"; \
	out4=$$(printf "7\n1 2\n2 3\n3 1\n4 5\n5 6\n6 7\n" | ./$(PROBLEM_BIN)); \
	[ "$$(printf "%s\n" "$$out4" | head -n 1)" = "1" ] || { echo "[FAIL] n=7 esperaba 1"; exit 1; }; \
	echo "[CF 25D n=7 ejemplo diapositivas] OK (1 dia -> $$(printf "%s\n" "$$out4" | tail -n 1))"; \
	out5=$$(printf "6\n1 2\n2 3\n3 1\n4 5\n5 4\n" | ./$(PROBLEM_BIN) | head -n 1); \
	[ "$$out5" = "2" ] || { echo "[FAIL] n=6 dos ciclos esperaba 2, obtuvo $$out5"; exit 1; }; \
	echo "[CF 25D n=6 multiples ciclos y nodo aislado] OK (2 dias)"
	@echo "[OK] Todas las pruebas pasaron."

# --- 5. Limpieza y ayuda ---
clean:
	rm -rf $(BUILD_DIR) $(BIN_DIR) *.o *.out

help:
	@echo "Uso: make [objetivo]"
	@echo ""
	@echo "Objetivos disponibles:"
	@echo "  all             Compila librerias DSU, problema 25D, benchmark y pruebas"
	@echo "  libs            Compila los 3 modulos (.o) en build/"
	@echo "  simple          Compila dsu-simple-union/"
	@echo "  weighted        Compila dsu-weighted-union-heuristic/"
	@echo "  forest          Compila dsu-disjoint-set-forests/"
	@echo "  problem         Compila problem/ -> $(PROBLEM_BIN)"
	@echo "  experiment      Compila experimental-analysis/ -> $(EXP_BIN)"
	@echo "  tests           Compila las 4 suites de prueba en $(TEST_BIN_DIR)/"
	@echo "  run-problem     Ejecuta $(PROBLEM_BIN) con el ejemplo n=7 de las diapositivas"
	@echo "  run-experiment  Ejecuta el benchmark del analisis experimental (alias: bench)"
	@echo "  test            Ejecuta pruebas unitarias, condiciones limite e integracion CF 25D"
	@echo "  clean           Elimina build/, bin/, *.o y *.out"
