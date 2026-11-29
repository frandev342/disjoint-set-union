#define _POSIX_C_SOURCE 200809L
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

/*
 * Análisis experimental DSU: prueba de cadena (peor caso).
 *
 * Secuencia de m = 2n - 1 operaciones sobre n elementos:
 *   1. Crear n conjuntos unitarios {0}, {1}, ..., {n - 1}.
 *   2. Ejecutar n - 1 uniones en cadena: (0, 1), (1, 2), ..., (n - 2, n - 1).
 *   3. Consultar n veces findSet(0) sobre el extremo más alejado de la raíz.
 *
 * Variantes evaluadas:
 *   - Lista enlazada simple
 *   - Lista con unión ponderada (Weighted-Union)
 *   - Bosque naive (sin heurísticas)
 *   - Bosque solo unión por rango
 *   - Bosque solo compresión de caminos (iterativa en dos pasadas)
 *   - Bosque unión por rango + compresión de caminos
 */

static double now_ms(void) {
  struct timespec ts;
  clock_gettime(CLOCK_MONOTONIC, &ts);
  return (double)ts.tv_sec * 1000.0 + (double)ts.tv_nsec / 1e6;
}

/* ---------- 1. Variantes basadas en listas enlazadas ---------- */

typedef struct LSet {
  struct LNode *head;
  struct LNode *tail;
  int length;
} LSet;

typedef struct LNode {
  int value;
  struct LNode *next;
  LSet *set;
} LNode;

static LNode *list_makeSet(int value) {
  LSet *s = malloc(sizeof(*s));
  LNode *x = malloc(sizeof(*x));
  if (!s || !x) {
    free(s);
    free(x);
    return NULL;
  }
  x->value = value;
  x->next = NULL;
  x->set = s;
  s->head = x;
  s->tail = x;
  s->length = 1;
  return x;
}

static LNode *list_findSet(LNode *x) {
  return x->set->head;
}

static void list_unite_simple(LNode *x, LNode *y) {
  LSet *A = x->set;
  LSet *B = y->set;
  if (A == B)
    return;

  A->tail->next = B->head;
  A->tail = B->tail;

  LNode *cur = B->head;
  while (cur) {
    cur->set = A;
    cur = cur->next;
  }
  free(B);
}

static void list_unite_weighted(LNode *x, LNode *y) {
  LSet *A = x->set;
  LSet *B = y->set;
  if (A == B)
    return;

  LSet *big, *small;
  if (B->length <= A->length) {
    A->tail->next = B->head;
    A->tail = B->tail;
    big = A;
    small = B;
  } else {
    B->tail->next = A->head;
    B->tail = A->tail;
    big = B;
    small = A;
  }
  big->length += small->length;

  LNode *cur = small->head;
  while (cur) {
    cur->set = big;
    cur = cur->next;
  }
  free(small);
}

static void bench_chain_list(int n, int weighted, double *ms_out) {
  if (n <= 0) {
    *ms_out = 0.0;
    return;
  }
  LNode **nodes = calloc((size_t)n, sizeof(*nodes));
  if (!nodes) {
    fprintf(stderr, "Error reservando memoria para lista (n=%d)\n", n);
    exit(EXIT_FAILURE);
  }
  for (int i = 0; i < n; ++i) {
    nodes[i] = list_makeSet(i);
    if (!nodes[i]) {
      fprintf(stderr, "Error creando nodo de lista (i=%d)\n", i);
      exit(EXIT_FAILURE);
    }
  }

  volatile int sink = 0;
  double t0 = now_ms();

  for (int i = 1; i < n; ++i) {
    /* En lista simple, unir (i, i-1) obliga a recorrer la lista acumulada. */
    if (weighted)
      list_unite_weighted(nodes[i], nodes[i - 1]);
    else
      list_unite_simple(nodes[i], nodes[i - 1]);
  }
  for (int q = 0; q < n; ++q) {
    sink += list_findSet(nodes[0])->value;
  }

  double t1 = now_ms();
  (void)sink;
  *ms_out = t1 - t0;

  LSet *final_set = nodes[0]->set;
  for (int i = 0; i < n; ++i)
    free(nodes[i]);
  free(final_set);
  free(nodes);
}

/* ---------- 2. Variantes basadas en bosques de conjuntos disjuntos ---------- */

typedef struct {
  int *parent;
  int *rank;
  int n;
} Forest;

static void forest_init(Forest *f, int n) {
  f->n = n;
  f->parent = malloc((size_t)n * sizeof(int));
  f->rank = calloc((size_t)n, sizeof(int));
  if (!f->parent || !f->rank) {
    fprintf(stderr, "Error reservando memoria para bosque (n=%d)\n", n);
    exit(EXIT_FAILURE);
  }
  for (int i = 0; i < n; ++i)
    f->parent[i] = i;
}

static void forest_free(Forest *f) {
  free(f->parent);
  free(f->rank);
}

static inline int find_plain(const Forest *f, int x, uint64_t *steps) {
  (*steps)++;
  while (f->parent[x] != x) {
    x = f->parent[x];
    (*steps)++;
  }
  return x;
}

/* Compresión de caminos iterativa en dos pasadas (CLRS Ej. 19.3-2). */
static inline int find_compress(Forest *f, int x, uint64_t *steps) {
  int root = x;
  (*steps)++;
  while (f->parent[root] != root) {
    root = f->parent[root];
    (*steps)++;
  }
  while (f->parent[x] != root) {
    int nxt = f->parent[x];
    f->parent[x] = root;
    x = nxt;
  }
  return root;
}

static void unite_variant(Forest *f, int x, int y, int use_rank, int use_comp,
                          uint64_t *steps) {
  int rx = use_comp ? find_compress(f, x, steps) : find_plain(f, x, steps);
  int ry = use_comp ? find_compress(f, y, steps) : find_plain(f, y, steps);
  if (rx == ry)
    return;

  if (use_rank) {
    if (f->rank[rx] > f->rank[ry]) {
      f->parent[ry] = rx;
    } else {
      f->parent[rx] = ry;
      if (f->rank[rx] == f->rank[ry])
        f->rank[ry]++;
    }
  } else {
    /* Unión ingenua: rx siempre cuelga de ry, generando una cadena con (i-1, i). */
    f->parent[rx] = ry;
  }
}

static void bench_chain_forest(int n, int use_rank, int use_comp,
                               double *ms_out, double *steps_out) {
  Forest f;
  forest_init(&f, n);
  uint64_t steps = 0;
  volatile int sink = 0;

  double t0 = now_ms();
  for (int i = 1; i < n; ++i) {
    unite_variant(&f, i - 1, i, use_rank, use_comp, &steps);
  }
  for (int q = 0; q < n; ++q) {
    int r = use_comp ? find_compress(&f, 0, &steps) : find_plain(&f, 0, &steps);
    sink += r;
  }
  double t1 = now_ms();

  (void)sink;
  *ms_out = t1 - t0;
  *steps_out = (double)steps / (double)(2 * n - 1);
  forest_free(&f);
}

int main(void) {
  const int sizes[] = {1000, 5000, 10000, 20000, 40000};
  const int num_sizes = (int)(sizeof(sizes) / sizeof(sizes[0]));

  double last_ms_fn = 0.0, last_ms_fo = 0.0;
  double last_st_fn = 0.0, last_st_fr = 0.0, last_st_fc = 0.0, last_st_fo = 0.0;

  printf("====================================================================================================\n");
  printf(" ANALISIS EXPERIMENTAL DSU: PRUEBA DE CADENA (m = 2n - 1 operaciones, findSet iterativo 2 pasadas)\n");
  printf("====================================================================================================\n");
  printf("%8s | %12s | %12s | %12s | %12s | %12s | %12s\n",
         "n", "Lista simple", "Lista pond.", "Bosque naive",
         "Solo rango", "Solo comp.", "Rango+Comp.");
  printf("---------+--------------+--------------+--------------+--------------+--------------+--------------\n");

  for (int k = 0; k < num_sizes; ++k) {
    int n = sizes[k];
    double ms_ls = 0.0, ms_lw = 0.0;
    double ms_fn = 0.0, ms_fr = 0.0, ms_fc = 0.0, ms_fo = 0.0;
    double st_fn = 0.0, st_fr = 0.0, st_fc = 0.0, st_fo = 0.0;

    bench_chain_list(n, 0, &ms_ls);
    bench_chain_list(n, 1, &ms_lw);
    bench_chain_forest(n, 0, 0, &ms_fn, &st_fn);
    bench_chain_forest(n, 1, 0, &ms_fr, &st_fr);
    bench_chain_forest(n, 0, 1, &ms_fc, &st_fc);
    bench_chain_forest(n, 1, 1, &ms_fo, &st_fo);

    printf("%8d | %9.3f ms | %9.3f ms | %9.3f ms | %9.3f ms | %9.3f ms | %9.3f ms\n",
           n, ms_ls, ms_lw, ms_fn, ms_fr, ms_fc, ms_fo);

    if (k == num_sizes - 1) {
      last_ms_fn = ms_fn;
      last_ms_fo = ms_fo;
      last_st_fn = st_fn;
      last_st_fr = st_fr;
      last_st_fc = st_fc;
      last_st_fo = st_fo;
    }
  }

  printf("---------+--------------+--------------+--------------+--------------+--------------+--------------\n");
  printf("%8s | %12s | %12s | %12.2f | %12.2f | %12.2f | %12.2f\n",
         "Pasos/op", "---", "---", last_st_fn, last_st_fr, last_st_fc, last_st_fo);
  printf("====================================================================================================\n");
  if (last_ms_fo > 0.0) {
    printf("Aceleracion en n=%d (Bosque naive / Rango+Comp.): ~%.0fx\n",
           sizes[num_sizes - 1], last_ms_fn / last_ms_fo);
  }
  return 0;
}
