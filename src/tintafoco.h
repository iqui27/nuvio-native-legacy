// A TINTA SOBRE O ACENTO, uma regra so para toda peca preenchida com
// ajustes_acento(): a cor clara da prancha enquanto ela ler. O acento do titulo
// pode ser claro (arte sem cor da branco quente; um logo amarelo da amarelo) e
// ai o rotulo branco sumia na pilula. Texto pede 4,5:1: se a cor da prancha nao
// chega, vale $focus-row-ink e, se nem ela, a tinta de ajustes_tinta_sobre_acento
// (o branco puro nos temas profundos; o rosa do Pencil e a excecao que mora la). A
// troca de cor entre dois titulos passa pelo mesmo limite, entao o rotulo le no meio.
#ifndef TINTAFOCO_H
#define TINTAFOCO_H
#include "ajustes.h"
#include "gfx.h"
#include "layout.h"
#include "nv_tokens.h"
#include <math.h>
static inline float tintafoco_lin(float c) {
  return c <= 0.04045f ? c / 12.92f : powf((c + 0.055f) / 1.055f, 2.4f);
}
static inline float tintafoco_lum(float r, float g, float b) {
  return 0.2126f * tintafoco_lin(r) + 0.7152f * tintafoco_lin(g) + 0.0722f * tintafoco_lin(b);
}
// O contraste de `cor` sobre o acento de agora (1 a 21). A cor translucida conta
// ja misturada com ele: $glass-fg-88 le menos que a cheia.
static inline float tintafoco_contraste(unsigned cor) {
  float r, g, b, y, t, k = GFX_TOK_A(cor);
  ajustes_acento(&r, &g, &b);
  y = tintafoco_lum(r, g, b);
  t = tintafoco_lum(r + (GFX_TOK_R(cor) - r) * k, g + (GFX_TOK_G(cor) - g) * k, b + (GFX_TOK_B(cor) - b) * k);
  return (fmaxf(y, t) + 0.05f) / (fminf(y, t) + 0.05f);
}
static inline unsigned tintafoco(unsigned clara) {
  if (tintafoco_contraste(clara) >= 4.5f) return clara;
  if (tintafoco_contraste(NV_C_FOCUS_ROW_INK) >= 4.5f) return NV_C_FOCUS_ROW_INK;
  return (ajustes_tinta_sobre_acento() << 8) | 255u;
}
// A tinta de uma peca que acende no lugar: sai da de repouso e chega na do foco
// com o mesmo `f` da pilula. A virada cabe no meio dele, onde a pilula ja e dela ou
// ainda e do outro: mais larga, o rotulo passava quadros na cor do fundo.
static inline unsigned tintaviva(unsigned repouso, unsigned clara, float f) {
  unsigned alvo = tintafoco(clara), cor = 0;
  f = fminf(1.0f, fmaxf(0.0f, (f - 0.42f) / 0.16f));
  if (f <= 0.0f || alvo == repouso) return repouso;
  if (f >= 1.0f) return alvo;
  for (int b = 0; b < 32; b += 8) {
    float de = (float)((repouso >> b) & 255u), ate = (float)((alvo >> b) & 255u);
    cor |= (unsigned)(de + (ate - de) * f + 0.5f) << b;
  }
  return cor;
}
// O brilho atras da peca em foco pintada com o acento. Na TV ele so e colorido
// com "Foco na cor de destaque"; sem ele, a sombra neutra das pranchas
// ($shadow-cta-focus, 6 / 22), como no material do nucleo.
static inline void brilhofoco(GfxRect r, float raioPx, float dy, float blur, float a) {
  if (a <= 0.01f) return;
  if (layout_tv_ativo() && !ajustes_foco_acento()) {
    gfx_sombra_caixa(r, raioPx, 0.0f, 6.0f, 22.0f, (NV_C_FLOW00_SHADOW & ~255u) | (unsigned)((float)(NV_C_FLOW00_SHADOW & 255u) * a + 0.5f));
    return;
  }
  float c[3];
  ajustes_acento(&c[0], &c[1], &c[2]);
  gfx_sombra_caixa(r, raioPx, 0.0f, dy, blur, ((unsigned)(c[0] * 255.0f + 0.5f) << 24) | ((unsigned)(c[1] * 255.0f + 0.5f) << 16) |
                   ((unsigned)(c[2] * 255.0f + 0.5f) << 8) | (unsigned)((float)(NV_C_ACCENT_GLOW & 255u) * a + 0.5f));
}
#endif
