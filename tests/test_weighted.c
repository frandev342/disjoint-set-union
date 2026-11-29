#include "../dsu-weighted-union-heuristic/dsu-wuh.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>

static void free_weighted_nodes(Node **nodes, int n) {
  Set **seen = calloc((size_t)n, sizeof(*seen));
  int seen_count = 0;
  for (int i = 0; i < n; ++i) {
    Set *s = nodes[i]->set;
    int already = 0;
    for (int j = 0; j < seen_count; ++j) {
      if (seen[j] == s) {
        already = 1;
        break;
      }
    }
    if (!already)
      seen[seen_count++] = s;
  }
  for (int j = 0; j < seen_count; ++j)
    free(seen[j]);
  for (int i = 0; i < n; ++i)
    free(nodes[i]);
  free(seen);
}

int main(void) {
  printf("[test_weighted] Iniciando pruebas de lista con union ponderada...\n");

  /* 1. Condiciones limite con NULL y auto-union */
  assert(findSet(NULL) == NULL);
  unite(NULL, NULL);

  Node *x = makeSet(99);
  assert(x != NULL);
  assert(x->set->length == 1);
  unite(x, NULL);
  unite(NULL, x);
  unite(x, x);
  assert(findSet(x) == x);
  assert(x->set->length == 1);
  free(x->set);
  free(x);

  /* 2. Verificacion de heuristica ponderada (length) */
  const int n = 6;
  Node *nodes[6];
  for (int i = 0; i < n; ++i) {
    nodes[i] = makeSet(i);
    assert(nodes[i]->set->length == 1);
  }

  /* Empate de tamanos (1 == 1): B <= A, se anexa 1 a 0 */
  unite(nodes[0], nodes[1]);
  assert(nodes[0]->set->length == 2);
  assert(findSet(nodes[1]) == nodes[0]);

  /* Grupo {0,1} (len=2) vs {2} (len=1), llamando unite(2, 0):
     el menor {2} debe anexarse al mayor {0,1}, manteniendo head=0 */
  unite(nodes[2], nodes[0]);
  assert(nodes[0]->set->length == 3);
  assert(findSet(nodes[2]) == nodes[0]);
  assert(findSet(nodes[1]) == nodes[0]);

  /* Union redundante dentro del mismo conjunto no debe alterar length */
  unite(nodes[1], nodes[2]);
  assert(nodes[0]->set->length == 3);

  /* Nuevo conjunto {3,4} (len=2) vs {0,1,2} (len=3) */
  unite(nodes[3], nodes[4]);
  assert(nodes[3]->set->length == 2);
  unite(nodes[4], nodes[1]);
  assert(nodes[0]->set->length == 5);
  for (int i = 0; i <= 4; ++i)
    assert(findSet(nodes[i]) == nodes[0]);

  /* Nodo 5 permanece independiente */
  assert(nodes[5]->set->length == 1);
  assert(findSet(nodes[5]) == nodes[5]);

  free_weighted_nodes(nodes, n);
  printf("[test_weighted] OK (casos normales + invariante length + limites NULL).\n");
  return 0;
}
