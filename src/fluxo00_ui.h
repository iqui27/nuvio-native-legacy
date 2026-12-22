#ifndef NV_FLUXO00_UI_H
#define NV_FLUXO00_UI_H

#include "gfx.h"
#include "layout.h"
#include "nv_tokens.h"

// O mesmo papel em todas as ações em foco, inclusive a tecla do PIN.
static inline unsigned fluxo00_alfa(unsigned cor, float a) {
  unsigned op = a >= 1 ? 255u : a > 0 ? (unsigned)(a * 255.0f + 0.5f) : 0u;
  return (cor & ~255u) | op;
}

static inline void fluxo00_papel(GfxRect r, float raio, float a) {
  const float pos[] = {0, 1};
  const unsigned cores[] = {fluxo00_alfa(NV_C_TEXT_PRIMARY, a), fluxo00_alfa(NV_C_P8_MANAGE_FOCUS_B, a)};
  gfx_degrade(r, raio, 0, 2, pos, cores);
}

// Preserva o acento escolhido no tema e o tratamento de outras plataformas.
static inline int fluxo00_padrao(float r, float g, float b) {
  return layout_tv_ativo() && r == GFX_TOK_R(NV_C_ACCENT) &&
         g == GFX_TOK_G(NV_C_ACCENT) && b == GFX_TOK_B(NV_C_ACCENT);
}

static inline void fluxo00_campo(GfxRect r, float raio, float a) {
  const float pos[] = {0, 1};
  const unsigned cores[] = {fluxo00_alfa(NV_C_FLOW00_FOCUS_A, a), fluxo00_alfa(NV_C_FLOW00_FOCUS_B, a)};
  gfx_degrade(r, raio, 0, 2, pos, cores);
}

static inline void fluxo00_luz(GfxRect r, float a) {
  GfxRect halo = {r.x - 18, r.y - 10, r.w + 36, r.h + 28};
  if (!gfx_efeitos_minimos())
    gfx_rect(halo, 0, GFX_SOMBRA, 1, 28, 0, 0.5f, GFX_TOK_RGB(NV_C_P8_MANAGE_GLOW),
             GFX_TOK_A(NV_C_P8_MANAGE_GLOW) * a);
}

#endif
