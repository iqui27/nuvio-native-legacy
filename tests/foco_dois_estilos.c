// OS DOIS FOCOS (Claro e Discreto): a tinta que uma linha feita para fundo escuro ganha
// sobre a luz do foco (gfx_tinta_sobre_claro). Contraste WCAG no ponto pior do degrade.
#include "gfx.h"
#include <assert.h>
#include <stdio.h>
int gfx_sobre_claro, gfx_foco_sem_sombra;
static float lin(float v) { return v <= 0.04045f ? v / 12.92f : powf((v + 0.055f) / 1.055f, 2.4f); }
static float lum(const float *c) { return 0.2126f * lin(c[0]) + 0.7152f * lin(c[1]) + 0.0722f * lin(c[2]); }
static float contraste(float t, float g, float b, const float *fundo) {
  float r = t, a = 1.0f, c[3], x, y;
  gfx_tinta_sobre_claro(0, &r, &g, &b, &a);
  c[0] = r * a + fundo[0] * (1 - a); c[1] = g * a + fundo[1] * (1 - a); c[2] = b * a + fundo[2] * (1 - a);
  x = lum(c); y = lum(fundo);
  return x > y ? (x + .05f) / (y + .05f) : (y + .05f) / (x + .05f);
}
int main(void) {
  static const float FUNDO[3][3] = { { 0 }, { 236 / 255.f, 238 / 255.f, 242 / 255.f }, { 38 / 255.f, 42 / 255.f, 48 / 255.f } };   // Claro: fim do degrade; Discreto: a folha, porque o item nao pinta
  static const int CINZA[] = { 255, 243, 219, 190, 178, 150, 122 };   // as tintas que as listas usam
  for (gfx_sobre_claro = 1; gfx_sobre_claro <= 2; gfx_sobre_claro++)
    for (unsigned i = 0; i < sizeof CINZA / sizeof *CINZA; i++) {
      float t = CINZA[i] / 255.0f, k = contraste(t, t, t, FUNDO[gfx_sobre_claro]);
      printf("estilo %d, tinta %d: %.1f:1\n", gfx_sobre_claro, CINZA[i], k);
      assert(k >= 4.5f);
    }
  {   /* Hub: verde, vermelho e ambar de estado passam de 4,5:1 no papel claro */
    static const unsigned E[4] = { NV_C_STATUS_GREEN, NV_C_STATUS_RED, NV_C_STATUS_YELLOW, NV_C_AMBER };
    gfx_sobre_claro = 1; gfx_foco_sem_sombra = 1;
    for (int k = 0; k < 4; k++) {
      float r = GFX_TOK_R(E[k]), g = GFX_TOK_G(E[k]), b = GFX_TOK_B(E[k]), a = 1;
      gfx_tinta_sobre_claro(0, &r, &g, &b, &a);
      assert(contraste(r, g, b, FUNDO[1]) >= 4.5f);
    }
    gfx_foco_sem_sombra = 0;
  }
  { float r = .95f, g = .95f, b = .94f, a = .7f; gfx_sobre_claro = 1; gfx_tinta_sobre_claro(0, &r, &g, &b, &a);
    float r2 = r, g2 = g, b2 = b, a2 = a; gfx_tinta_sobre_claro(0, &r2, &g2, &b2, &a2);
    assert(r < .1f && r2 == r && g2 == g && b2 == b && a2 == a); }   // a segunda passada nao muda nada
  puts("foco_dois_estilos: ok");
  return 0;
}
