#include "../problem/dsu.h"
#include <assert.h>
#include <stdio.h>

int main(void) {
  printf("[test_problem_dsu] Iniciando pruebas de problem/dsu...\n");

  /* 1. Condiciones limite de initDSU */
  DSU dsu;
  assert(initDSU(NULL, 10) == 0);
  assert(initDSU(&dsu, 0) == 0);
  assert(initDSU(&dsu, -5) == 0);

  /* 2. Limite de capacidad en makeSet */
  assert(initDSU(&dsu, 3) == 1);
  assert(dsu.size == 0 && dsu.capacity == 3);
  assert(makeSet(NULL, 1) == NULL);

  Node *n1 = makeSet(&dsu, 1);
  Node *n2 = makeSet(&dsu, 2);
  Node *n3 = makeSet(&dsu, 3);
  assert(n1 != NULL && n2 != NULL && n3 != NULL);
  assert(dsu.size == 3);

  /* Exceder capacidad debe devolver NULL sin desbordar */
  assert(makeSet(&dsu, 4) == NULL);
  assert(dsu.size == 3);

  /* 3. Limites NULL, auto-union y union efectiva */
  assert(findSet(NULL) == NULL);
  assert(unite(NULL, n1) == 0);
  assert(unite(n1, NULL) == 0);
  assert(unite(n1, n1) == 0);

  assert(unite(n1, n2) == 1);
  assert(unite(n1, n2) == 0); /* ya conectados */
  assert(findSet(n1) == findSet(n2));
  assert(findSet(n3) != findSet(n1));

  assert(unite(n2, n3) == 1);
  assert(findSet(n1) == findSet(n3));

  /* 4. Liberacion limpia y reseteo de estado */
  destroyDSU(&dsu);
  assert(dsu.nodes == NULL);
  assert(dsu.size == 0);
  assert(dsu.capacity == 0);
  destroyDSU(NULL); /* seguro con NULL */

  printf("[test_problem_dsu] OK (capacidad limite, NULL, auto-union y destroyDSU).\n");
  return 0;
}
