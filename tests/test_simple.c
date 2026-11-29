#include "../dsu-simple-union/dsu-simple-union.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>

static void free_simple_nodes(Node **nodes, int n) {
  /* En lista simple, todos los nodos de un mismo conjunto comparten Set. */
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
  printf("[test_simple] Iniciando pruebas de lista enlazada simple...\n");

  /* 1. Condiciones limite con punteros NULL */
  assert(findSet(NULL) == NULL);
  unite(NULL, NULL);

  Node *solo = makeSet(42);
  assert(solo != NULL);
  assert(solo->value == 42);
  assert(findSet(solo) == solo);
  unite(solo, NULL);
  unite(NULL, solo);
  assert(findSet(solo) == solo);

  /* 2. Auto-union (unite(x, x)) no debe corromper la lista */
  unite(solo, solo);
  assert(findSet(solo) == solo);
  assert(solo->next == NULL);
  free(solo->set);
  free(solo);

  /* 3. Operaciones basicas y verificacion de representante en lista */
  const int n = 6;
  Node *nodes[6];
  for (int i = 0; i < n; ++i) {
    nodes[i] = makeSet(i);
    assert(nodes[i] != NULL);
    assert(findSet(nodes[i]) == nodes[i]);
  }

  /* Unir {0} y {1}: el representante debe seguir siendo el head de 0 */
  unite(nodes[0], nodes[1]);
  assert(findSet(nodes[0]) == nodes[0]);
  assert(findSet(nodes[1]) == nodes[0]);
  assert(nodes[0]->set == nodes[1]->set);

  /* Unir elementos ya conectados no debe alterar la lista ni el representante */
  unite(nodes[0], nodes[1]);
  unite(nodes[1], nodes[0]);
  assert(findSet(nodes[1]) == nodes[0]);

  /* Formar segundo conjunto {2, 3, 4} y unirlo bajo {0, 1} */
  unite(nodes[2], nodes[3]);
  unite(nodes[3], nodes[4]);
  assert(findSet(nodes[4]) == nodes[2]);

  unite(nodes[0], nodes[4]);
  for (int i = 0; i <= 4; ++i)
    assert(findSet(nodes[i]) == nodes[0]);

  /* El nodo 5 sigue aislado */
  assert(findSet(nodes[5]) == nodes[5]);
  assert(findSet(nodes[5]) != findSet(nodes[0]));

  free_simple_nodes(nodes, n);
  printf("[test_simple] OK (casos normales + limites NULL / auto-union / disjunción).\n");
  return 0;
}
