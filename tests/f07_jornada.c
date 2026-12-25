// A jornada aparece inteira de 1 a 260 filmes, com qualquer um em foco.
#include "f07_jornada.h"
#include "conquista.h"
#include <assert.h>
#include <stdio.h>

static int perto(float a, float b) { return fabsf(a - b) <= 1.5f; }
static void confere(int n, int i, int foco, float x, float y, float w, float h) {
  F07JorRect r = f07_jor_rect(n, i, foco);
  if (!perto(r.x, x) || !perto(r.y, y) || !perto(r.w, w) || !perto(r.h, h)) {
    printf("n=%d i=%d foco=%d: %.1f %.1f %.1f %.1f, esperado %.0f %.0f %.0f %.0f\n", n, i, foco, r.x, r.y, r.w, r.h, x, y, w, h);
    assert(0);
  }
}

int main(void) {
  // Medidas da prancha: 3 filmes (t51co), 11 (U1PNe) e 20 (VMoLz).
  confere(3, 0, 1, 106, 279, 260, 390);
  confere(3, 1, 1, 476, 264, 280, 420);
  confere(3, 2, 1, 866, 279, 260, 390);
  confere(11, 0, 3, 96, 533, 71, 107);
  confere(11, 3, 3, 373, 268, 248, 372);
  confere(11, 4, 3, 632, 495, 97, 145);
  assert(f07_jor_colunas(20) == 10 && f07_jor_colunas(98) == 20 && f07_jor_colunas(250) == 32);

  for (int n = 1; n <= 260; n++) {
    int passo = n > 60 ? 7 : 1;
    for (int foco = 0; foco < n; foco += passo) {
      float fim = -1;
      for (int i = 0; i < n; i++) {
        F07JorRect r = f07_jor_rect(n, i, foco);
        assert(r.w > 0 && r.x >= F07_JOR_X - 1.0f && r.x + r.w <= F07_JOR_X + F07_JOR_W + 1.0f);
        assert(r.y >= 190.0f && r.y + r.h <= 712.0f);                 // entre o nome e a legenda
        if (f07_jor_modo(n) == F07_JOR_FILEIRA) { assert(r.x > fim); fim = r.x + r.w; }
        if (i == foco) assert(r.w >= 150.0f || n <= 5);
      }
      // Ida e volta pelo D-pad nunca sai da lista nem fica presa.
      for (int d = 0; d < 4; d++) {
        int dx = d == 0 ? -1 : d == 1, dy = d == 2 ? -1 : d == 3, a = f07_jor_mover(n, foco, dx, dy);
        assert(a >= -1 && a < n && a != foco);
      }
    }
    // A linha incompleta do mural e alcancavel de qualquer coluna.
    if (f07_jor_modo(n) == F07_JOR_MURAL) {
      int c = f07_jor_colunas(n), ultima = (n - 1) / c;
      for (int k = 0; k < c && ultima; k++) assert(f07_jor_mover(n, (ultima - 1) * c + k, 0, 1) >= ultima * c);
    }
  }
  // A conta da tela e a do servico de conquistas nunca divergem.
  for (int total = 1; total <= 260; total++)
    for (int v = 0; v <= total; v++) {
      int p = 0, k = f07_jor_falta(v, total, &p);
      assert(f07_jor_nivel(v, total) == conq_indice(conq_maior(conq_degraus(v, total, 0))) + 1);
      assert(!k == (v == total));
      if (k) assert(f07_jor_nivel(v + k, total) == p && f07_jor_nivel(v + k - 1, total) < p);
    }
  printf("f07_jornada: ok\n");
  return 0;
}
