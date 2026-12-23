// A TINTA SOBRE O ACENTO, uma regra so para toda peca preenchida com
// ajustes_acento(): a cor clara da prancha enquanto ela ler. O acento do titulo
// pode ser claro (arte sem cor da branco quente; um logo amarelo da amarelo) e
// ai o rotulo branco sumia na pilula: abaixo de 3:1 vale $focus-row-ink. A troca
// de cor entre dois titulos passa pelo mesmo limite, entao o rotulo le no meio.
#ifndef TINTAFOCO_H
#define TINTAFOCO_H
#include "ajustes.h"
#include "nv_tokens.h"
#include <math.h>
static inline float tintafoco_lin(float c) {
  return c <= 0.04045f ? c / 12.92f : powf((c + 0.055f) / 1.055f, 2.4f);
}
static inline unsigned tintafoco(unsigned clara) {
  float r, g, b, y;
  ajustes_acento(&r, &g, &b);
  y = 0.2126f * tintafoco_lin(r) + 0.7152f * tintafoco_lin(g) + 0.0722f * tintafoco_lin(b);
  return 1.05f / (y + 0.05f) >= 3.0f ? clara : NV_C_FOCUS_ROW_INK;
}
#endif
