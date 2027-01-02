#ifndef NV_F07_SOCIAL_H
#define NV_F07_SOCIAL_H

#include "ajustes.h"
#include "gfx.h"
#include "layout.h"
#include "nv_tokens.h"

// Fluxo 07, S-01/S-06/S-15/S-24. O Pencil descreve os diâmetros
// da luz em frações da tela. O shader recebe os dois semieixos.
static inline void f07_fundo_radial(float alpha, unsigned tom, unsigned intensidade,
                                    float centroX, float centroY) {
  if (alpha <= 0.f) return;
  if (alpha > 1.f) alpha = 1.f;
  GfxRect tela = {0, 0, NV_TELA_W, NV_TELA_H};
  int vidro = ajustes_vidro();
  unsigned fundo = vidro ? NV_C_BG : NV_C_BG_NEUTRAL;
  gfx_cor(tela, 0.f, GFX_TOK_RGB(fundo), alpha);
  if (vidro && !gfx_efeitos_minimos()) {
    static const float pos[] = {0.f, 1.f};
    const unsigned rgb = tom & ~255u;
    const unsigned cor[] = {rgb | (unsigned)(alpha * GFX_TOK_A(tom) * intensidade + .5f), rgb};
    gfx_degrade_radial(tela, centroX, centroY, 1.30f / 2, 1.60f / 2, 2, pos, cor);
  }
}

static inline void f07_social_fundo_cor(float alpha, unsigned tom) {
  f07_fundo_radial(alpha, tom, 0x55u, .08f, .02f);
}

static inline void f07_social_fundo(float alpha) {
  f07_social_fundo_cor(alpha, NV_C_HERO_PURPLE);
}

// Em S-13 e S-14 a luz acompanha a cor do amigo e o eixo do avatar.
static inline void f07_social_fundo_amigo(float alpha, unsigned tom) {
  f07_fundo_radial(alpha, tom, 0x33u, .10f, .05f);
}

static inline void f07_social_fundo_hub(float alpha) {
  f07_fundo_radial(alpha, NV_C_HERO_PURPLE, 0x66u, .08f, .02f);
}

#endif
