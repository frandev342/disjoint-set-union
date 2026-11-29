# Conjuntos Disjuntos (Disjoint Set Union, DSU)

Implementación en lenguaje **C (C11)** de la estructura de datos de **Conjuntos Disjuntos (DSU)**, su análisis teórico y experimental comparando variantes con y sin optimizaciones, y su aplicación al problema competitivo **Codeforces 25D (*Roads not only in Berland*)**.

**Equipo 2 — Estructuras de Datos (Investigación Formativa)**  
- Quico Huamani Frank Salvador  
- Soto Medina Leonard Giuliano  
Escuela Profesional de Ciencia de la Computación — Universidad Nacional de San Agustín de Arequipa (UNSA)

---

## Estructura del repositorio

```text
disjoint-set-union/
├── dsu-simple-union/               # Lista enlazada simple (UNION en Θ(n), FIND-SET en O(1))
│   ├── dsu-simple-union.h
│   └── dsu-simple-union.c
├── dsu-weighted-union-heuristic/   # Lista enlazada con unión ponderada (O(m + n lg n))
│   ├── dsu-wuh.h
│   └── dsu-wuh.c
├── dsu-disjoint-set-forests/       # Bosque con unión por rango + compresión de caminos (O(m α(n)))
│   ├── dsu-disjoint-set-forests.h
│   └── dsu-disjoint-set-forests.c
├── problem/                        # Solución modular en C de Codeforces 25D
│   ├── dsu.h
│   ├── dsu.c
│   └── main.c
├── experimental-analysis/          # Benchmark reproducible (prueba de cadena / peor caso)
│   └── benchmark.c
├── tests/                          # Pruebas unitarias y condiciones límite por variante
│   ├── test_simple.c
│   ├── test_weighted.c
│   ├── test_forest.c
│   └── test_problem_dsu.c
├── Makefile                        # Control centralizado de compilación, pruebas y benchmark
├── LICENSE
└── README.md
```

---

## Variantes implementadas y complejidad

Sea $n$ el número de `makeSet` y $m \ge n$ el total de operaciones (`makeSet`, `findSet`, `unite`):

| Variante / Directorio | Representación | Peor caso individual | Secuencia de $m$ operaciones |
| :--- | :--- | :--- | :--- |
| **Lista enlazada simple** (`dsu-simple-union/`) | Lista con `head`, `tail` y puntero `set` | `unite`: $\Theta(n)$ | $\Theta(n^2)$ |
| **Lista con unión ponderada** (`dsu-weighted-union-heuristic/`) | Lista + atributo `length` (anexa la menor a la mayor) | `unite`: $\Omega(n)$ | $O(m + n \lg n)$ |
| **Bosque optimizado** (`dsu-disjoint-set-forests/`, `problem/`) | Árboles enraizados + unión por `rank` + compresión de caminos | `findSet`: $O(\lg n)$ | $O(m\,\alpha(n))$ amortizado |

---

## Requisitos

- Compilador compatible con **C11** (`gcc` o `clang`).
- `make` (GNU Make).
- Sistema POSIX/Linux para `clock_gettime(CLOCK_MONOTONIC, ...)` en el benchmark (`experimental-analysis/benchmark.c`).

---

## Compilación y ejecución

El `Makefile` en la raíz controla todos los directorios y deja los objetos intermedios en `build/` y los ejecutables en `bin/`.

### Comandos principales

```bash
# Compilar las 3 librerías base (.o), la solución CF 25D y el benchmark experimental
make all

# Compilar módulos individuales
make libs          # Compila las 3 variantes en build/
make simple        # Compila dsu-simple-union/
make weighted      # Compila dsu-weighted-union-heuristic/
make forest        # Compila dsu-disjoint-set-forests/
make problem       # Compila problem/ -> bin/sol_25d
make experiment    # Compila experimental-analysis/ -> bin/benchmark
make tests         # Compila las 4 suites de prueba en bin/tests/

# Ejecutar pruebas y programas
make test            # Ejecuta pruebas unitarias, condiciones límite e integración CF 25D
make run-problem     # Ejecuta bin/sol_25d con el ejemplo de las diapositivas (n=7)
make run-experiment  # Ejecuta el análisis experimental completo (alias: make bench)

# Limpiar archivos generados (build/, bin/, *.o, *.out)
make clean

# Ver ayuda rápida de objetivos
make help
```

### Compilación manual de Codeforces 25D (alternativa sin `make`)

```bash
gcc -std=c11 -O2 -Wall -Wextra problem/dsu.c problem/main.c -o sol_25d
./sol_25d
```

---

## Aplicación: Codeforces 25D (*Roads not only in Berland*)

- **Ubicación:** `problem/` (`dsu.h`, `dsu.c`, `main.c`).
- **Idea de la solución:**
  1. **Fase 1 (detección de ciclos):** se recorren las $n - 1$ aristas iniciales. Si `findSet(n1) == findSet(n2)`, la arista forma ciclo (es redundante) y se almacena para cerrarla; en caso contrario, se unen ambos conjuntos con `unite`.
  2. **Fase 2 (reconexión):** por cada una de las `dia` aristas redundantes (que dejan `dia + 1` componentes conexas), se busca la siguiente ciudad fuera de la componente de la ciudad `1` (`base`), se registra la nueva carretera y se unen ambas componentes actualizando `base = findSet(dsu.nodes[0])`.
- **Complejidad:** $O(n\,\alpha(n))$ en tiempo y $O(n)$ en espacio.

### Ejemplo de entrada y salida (`make run-problem`)

Entrada ($n = 7$):
```text
7
1 2
2 3
3 1
4 5
5 6
6 7
```

Salida esperada:
```text
1
3 1 2 4
```

*(Nota: en `problem/main.c`, `base` representa el valor de la raíz actual de la componente del nodo `1`, que tras la primera unión por rango es `2`.)*

---

## Casos de prueba y condiciones límite

- **Ubicación:** `tests/` (`test_simple.c`, `test_weighted.c`, `test_forest.c`, `test_problem_dsu.c`).
- **Cobertura:**
  - Punteros `NULL` (`findSet(NULL)`, `unite(NULL, x)`, `initDSU(NULL, ...)`).
  - Auto-uniones (`unite(x, x)`) y uniones redundantes sobre elementos ya conectados.
  - Preservación de invariantes: tamaño `length` en unión ponderada; `rank` sin cambios tras compresión de caminos, acortamiento real de `parent` a la raíz y monotonía estricta `x->rank < x->parent->rank`.
  - Límites de capacidad en `problem/dsu`: `initDSU` con capacidad `<= 0`, desbordamiento controlado en `makeSet` devolviendo `NULL` y reseteo en `destroyDSU`.
  - Integración en `bin/sol_25d` con $n = 1$, $n = 2$, árbol sin ciclos ($n = 5$), ejemplo $n = 7$ y grafo con múltiples ciclos y nodo aislado ($n = 6$).

Para ejecutar todas las pruebas:

```bash
make test
```

---

## Reproducción del análisis experimental

- **Ubicación:** `experimental-analysis/benchmark.c`.
- **Diseño del experimento (prueba de cadena / peor caso):**
  1. Se crean $n$ conjuntos unitarios $\{0\}, \{1\}, \dots, \{n-1\}$.
  2. Se ejecutan $n - 1$ uniones secuenciales en cadena: `(0,1)`, `(1,2)`, ..., `(n-2,n-1)`.
  3. Se realizan $n$ consultas `findSet(0)` sobre el elemento más alejado de la raíz ($m = 2n - 1$ operaciones totales).
  4. Se mide el tiempo total en milisegundos (`CLOCK_MONOTONIC`) y el promedio de saltos de puntero por operación (usando `findSet` iterativo en dos pasadas) para $n \in \{1\,000,\ 5\,000,\ 10\,000,\ 20\,000,\ 40\,000\}$.
- **Variantes comparadas:** Lista simple, Lista ponderada, Bosque *naive*, Bosque solo rango, Bosque solo compresión y Bosque rango + compresión.

Para reproducir los resultados:

```bash
make run-experiment
```

---

## Referencias bibliográficas

- **Cormen, T. H., Leiserson, C. E., Rivest, R. L. y Stein, C. (2022).** *Introduction to Algorithms* (4.ª ed.). MIT Press. Capítulo 19 (*Data Structures for Disjoint Sets*, §§19.1–19.4).
- **Tarjan, R. E. (1975).** *Efficiency of a Good But Not Linear Set Union Algorithm*. Journal of the ACM, 22(2), 215–225. https://doi.org/10.1145/321879.321884

---

## Licencia

Este proyecto se distribuye bajo la licencia MIT. Consulta el archivo [LICENSE](LICENSE) para más detalles.
