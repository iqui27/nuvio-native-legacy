// Regras puras da lista de canais sobre o video (canallista.h).
#include <assert.h>
#include <stdio.h>
#include "canallista.h"
int main(void) {
  assert(canallista_espera(1, 0) == 0 && canallista_espera(0, 2) == 600 && canallista_espera(0, 3) == 1500);
  assert(canallista_andar(10, 9, 1, 0) == 0 && canallista_andar(10, 0, -1, 0) == 9);   // toque da a volta
  assert(canallista_andar(10, 9, 1, 3) == 9 && canallista_andar(10, 0, -1, 3) == 0);   // segurar para na ponta
  assert(canallista_andar(100, 10, 1, 14) == 11 && canallista_andar(100, 10, 1, 15) == 15);
  assert(canallista_andar(100, 98, 1, 20) == 99 && canallista_andar(3, 1, -1, 20) == 0);
  assert(canallista_salto(60, 1419) == 5 && canallista_salto(60, 30000) == 25);
  assert(canallista_andar(0, 0, 1, 0) == 0);
  puts("canallista: ok");
  return 0;
}
