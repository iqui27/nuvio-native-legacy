#include "../src/liveturbo.h"
#include <assert.h>
#include <stdio.h>
int main(void) {
  assert(liveturbo_paralelos_regra(3, 5, 90, 0) == 4);    // apertado: soma uma conexao
  assert(liveturbo_paralelos_regra(5, 5, 90, 0) == 5);    // nunca passa do teto
  assert(liveturbo_paralelos_regra(3, 5, 250, 0) == 3);   // com folga, nao pede mais
  assert(liveturbo_paralelos_regra(3, 5, 0, 3) == 2);     // tres recusas: menos uma
  assert(liveturbo_paralelos_regra(1, 5, 0, 9) == 1);     // nunca zero
  assert(liveturbo_esconder_regra(10, 2) == 2);
  assert(liveturbo_esconder_regra(4, 2) == 1);            // o player precisa de 3
  assert(liveturbo_esconder_regra(3, 2) == 0 && liveturbo_esconder_regra(1, 2) == 0);
  puts("liveturbo: ok");
  return 0;
}
