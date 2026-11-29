#include "../dsu-disjoint-set-forests/dsu-disjoint-set-forests.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>

int main(void) {
  printf("[test_forest] Iniciando pruebas de bosque (rango + compresion)...\n");

  /* 1. Condiciones limite NULL y auto-union */
  assert(findSet(NULL) == NULL);
  assert(unite(NULL, NULL) == 0);
  link(NULL, NULL);

  Node *s = makeSet(7);
  assert(s != NULL && s->parent == s && s->rank == 0);
  assert(unite(s, NULL) == 0);
  assert(unite(NULL, s) == 0);
  assert(unite(s, s) == 0);
  link(s, s);
  assert(findSet(s) == s && s->rank == 0);
  free(s);

  /* 2. Invariantes de rank y compresion de caminos */
  Node *nodes[8];
  for (int i = 0; i < 8; ++i) {
    nodes[i] = makeSet(i);
    assert(nodes[i]->rank == 0);
    assert(nodes[i]->parent == nodes[i]);
  }

  /* Empate rank 0 + rank 0 -> raiz gana +1 */
  assert(unite(nodes[0], nodes[1]) == 1);
  assert(nodes[0]->parent == nodes[1]);
  assert(nodes[1]->rank == 1);
  assert(nodes[0]->rank == 0);

  /* Re-unir mismo conjunto devuelve 0 y no sube rank */
  assert(unite(nodes[0], nodes[1]) == 0);
  assert(nodes[1]->rank == 1);

  /* Desigualdad de rangos (0 < 1): rank mayor absorbe sin crecer */
  assert(unite(nodes[2], nodes[1]) == 1);
  assert(findSet(nodes[2]) == nodes[1]);
  assert(nodes[1]->rank == 1);

  /* Construir segundo arbol de rank 1 y unir para llegar a rank 2 (altura 2) */
  assert(unite(nodes[3], nodes[4]) == 1); /* 3->4, rank[4]=1 */
  assert(unite(nodes[5], nodes[6]) == 1); /* 5->6, rank[6]=1 */
  assert(unite(nodes[4], nodes[6]) == 1); /* 4->6, rank[6]=2, camino 3->4->6 */

  /* Verificar camino de profundidad 2 antes de comprimir */
  assert(nodes[3]->parent == nodes[4]);
  assert(nodes[4]->parent == nodes[6]);

  /* Ejecutar findSet(3): debe comprimir 3->parent directo a la raiz 6
     SIN modificar los valores de rank (CLRS §19.3-19.4) */
  Node *root = findSet(nodes[3]);
  assert(root == nodes[6]);
  assert(nodes[3]->parent == nodes[6]);
  assert(nodes[3]->rank == 0);
  assert(nodes[4]->rank == 1);
  assert(nodes[6]->rank == 2);

  /* Verificar monotonia estricta: x->rank < x->parent->rank para no raices */
  for (int i = 0; i < 8; ++i) {
    if (nodes[i]->parent != nodes[i])
      assert(nodes[i]->rank < nodes[i]->parent->rank);
  }

  /* Nodo 7 sigue disjunto */
  assert(findSet(nodes[7]) == nodes[7]);
  assert(findSet(nodes[7]) != root);

  for (int i = 0; i < 8; ++i)
    free(nodes[i]);

  printf("[test_forest] OK (rango, compresion real de caminos, invariantes y limites).\n");
  return 0;
}
