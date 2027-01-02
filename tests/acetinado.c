// Toda cor de destaque possivel, e nao so as doze: a letra tem 4,5:1 em cima e
// embaixo do botao, e o degrade e pequeno.   cc tests/acetinado.c -Isrc -lm
#include <assert.h>
#include <stdio.h>
#include "acetinado.h"
static float Y(const float *c) { return 0.2126f * acet_lin(c[0]) + 0.7152f * acet_lin(c[1]) + 0.0722f * acet_lin(c[2]); }
static float razao(const float *a, const float *b) { float x = Y(a), y = Y(b), t; if (x < y) { t = x; x = y; y = t; } return (x + 0.05f) / (y + 0.05f); }
int main(void) {
  int r, g, b, clara, viva, n = 0; float pior = 99;
  for (viva = 0; viva < 2; viva++) for (clara = 0; clara < 2; clara++) for (r = 0; r < 256; r += 15) for (g = 0; g < 256; g += 15) for (b = 0; b < 256; b += 15) {
    Acetinado o = acetinado(r / 255.0f, g / 255.0f, b / 255.0f, clara, viva);
    float x = razao(o.cima, o.tinta), y = razao(o.baixo, o.tinta);
    if (x < pior) pior = x; if (y < pior) pior = y;
    assert(Y(o.cima) > Y(o.baixo)); n++;
  }
  printf("acetinado: %d cores, pior contraste %.2f\n", n, pior);
  assert(pior >= 4.5f);
  return 0;
}
