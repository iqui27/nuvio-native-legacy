// A borda de uma peca parada no pixel do alvo (gfx.c, encaixarParado).
// Funcao pura: `e` = pixels do alvo por unidade de layout.
#ifndef NV_ENCAIXE_H
#define NV_ENCAIXE_H
#include <math.h>
static inline void gfx_encaixar_borda(float x, float w, float e, float *sx, float *sw) {
  float x0 = floorf(x * e + 0.5f), pw = w * e;
  if (pw < 8.0f) {
    // Linha fina: a espessura nao pode mudar com a posicao (2 px aqui, 3 ali).
    float n = floorf(pw + 0.5f);
    *sw = (n < 1.0f ? 1.0f : n) / e;
  } else
    // As duas bordas, e nao origem e largura: vizinhos encostados seguem encostados.
    *sw = (floorf((x + w) * e + 0.5f) - x0) / e;
  *sx = x0 / e;
}
#endif
