// OPCOES DE VOTO NA TV: tres rotulos que nao cabem lado a lado passam para a linha
// de baixo em vez de sair do modal (src/modal21.h, usado por src/ilha.c).
//   bash tests/modal21_botoes_linhas.sh
#include "modal21.h"
#include <stdio.h>

static int falhas;
static void caso(const char *nome, float w, int n, const float *nat, int quer, const int *lq) {
  int l[4] = { -1, -1, -1, -1 }, nl = modal21_botoes_linhas(w, n, nat, l), i;
  float x = 0.0f;
  if (nl != quer) { falhas++; printf("FALHOU: %s: %d linhas, esperado %d\n", nome, nl, quer); }
  for (i = 0; i < n; i++) {
    if (l[i] != lq[i]) { falhas++; printf("FALHOU: %s: botao %d na linha %d, esperado %d\n", nome, i, l[i], lq[i]); }
    x = i && l[i] == l[i - 1] ? x + MODAL21_BOTAO_GAP : 0.0f;
    x += nat[i];
    if (nat[i] <= w && x > w) { falhas++; printf("FALHOU: %s: botao %d termina em %.0f de %.0f\n", nome, i, x, w); }
  }
}

int main(void) {
  // 1056 = 1120 da pilula menos os dois recuos de 32.
  caso("cabem", 1056.0f, 3, (float[]){ 200, 220, 180 }, 1, (int[]){ 0, 0, 0 });
  caso("no limite", 1056.0f, 3, (float[]){ 344, 344, 344 }, 1, (int[]){ 0, 0, 0 });
  caso("titulos comuns", 1056.0f, 3, (float[]){ 430, 380, 410 }, 2, (int[]){ 0, 0, 1 });
  caso("um por linha", 1056.0f, 3, (float[]){ 700, 640, 690 }, 3, (int[]){ 0, 1, 2 });
  caso("maior que a area", 744.0f, 2, (float[]){ 900, 200 }, 2, (int[]){ 0, 1 });
  caso("um so", 744.0f, 1, (float[]){ 100 }, 1, (int[]){ 0 });
  if (falhas) return 1;
  puts("modal21_botoes_linhas ok");
  return 0;
}
