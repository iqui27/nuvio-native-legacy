// A distribuicao dos passos da primeira Home (src/espalha.h).
#include "../src/espalha.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

#define MAXG 12
static int rodou[MAXG];
static int quadro(const Espalha *e, int grupos) {
  int g, n = 0;
  for (g = 0; g < grupos; g++) if (espalha_vez(e, g)) { rodou[g]++; n++; }
  return n;
}

int main(void) {
  int grupos, volta, q, g;
  for (grupos = 1; grupos <= MAXG; grupos++) {
    Espalha e = {0};
    // Fechada: todos, em todo quadro.
    for (q = 0; q < 5; q++) { espalha_quadro(&e); assert(quadro(&e, grupos) == grupos); }
    for (volta = 0; volta < 3; volta++) {
      memset(rodou, 0, sizeof rodou);
      espalha_abrir(&e, grupos);
      for (q = 0; q < grupos; q++) {
        if (q) espalha_quadro(&e);
        assert(espalha_aberta(&e));
        assert(quadro(&e, grupos) == 1);
      }
      for (g = 0; g < grupos; g++) assert(rodou[g] == 1);
      // O quadro seguinte ja e o de sempre.
      for (q = 0; q < 5; q++) {
        espalha_quadro(&e);
        assert(!espalha_aberta(&e) && quadro(&e, grupos) == grupos);
      }
    }
    // Um pedido no meio fecha a volta: quem faltava roda no mesmo quadro.
    memset(rodou, 0, sizeof rodou);
    espalha_abrir(&e, grupos);
    quadro(&e, grupos);
    espalha_fechar(&e);
    assert(quadro(&e, grupos) == grupos);
    for (g = 0; g < grupos; g++) assert(rodou[g] >= 1);
    // Outro perfil no meio da volta: ela recomeca inteira.
    if (grupos > 2) {
      espalha_abrir(&e, grupos); espalha_quadro(&e);
      memset(rodou, 0, sizeof rodou);
      espalha_abrir(&e, grupos);
      for (q = 0; q < grupos; q++) { if (q) espalha_quadro(&e); quadro(&e, grupos); }
      for (g = 0; g < grupos; g++) assert(rodou[g] == 1);
    }
  }
  puts("espalha: ok");
  return 0;
}
