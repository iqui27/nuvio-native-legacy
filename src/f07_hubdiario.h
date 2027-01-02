#ifndef NV_F07_HUBDIARIO_H
#define NV_F07_HUBDIARIO_H

#include <math.h>
#include "f07_motion.h"
#include "f07_social.h"

// A primeira coluna do mural também ancora a legenda que sai em T-01.
#define F07_HD_MURAL_X 686.f

// T-01, T9 e T10 compartilham a placa de foco e o material final da página.
// A sombra cresce de 0/18/44 para 0/24/64. Só o brilho interno de 1 px
// acompanha a borda. O aro de linha ativa pertence às folhas do player.
static inline void f07_hd_painel(GfxRect r, float raioPx, float p, float a) {
  if (a <= .001f) return;
  F07Morph fase = { .p = p };
  int vidro = ajustes_vidro() && !gfx_efeitos_minimos();
  float raio = raioPx / fminf(r.w, r.h);
  F07Cor cor = f07_morph_material(&fase, vidro, NV_C_GLASS_ROW_FOCUS, NV_C_GLASS_MODAL,
                                  NV_C_SOLID_ROW_FOCUS, NV_C_GLASS_SOLID);
  if (vidro) {
    float margem = (44.f + 20.f * p) * .5f, dy = 18.f + 6.f * p;
    GfxRect sombra = { r.x - margem, r.y + dy - margem, r.w + 2.f * margem, r.h + 2.f * margem };
    gfx_rect(sombra, 0, GFX_SOMBRA, 1.f, 0, 0, .5f, 0, 0, 0, (.5f + .1f * p) * a);
  }
  gfx_cor(r, raio, cor.r, cor.g, cor.b, cor.a * a);
  if (vidro) {
    F07Cor luz = f07_cor_tok(NV_C_GLASS_HIGHLIGHT);
    gfx_anel(r, raio, 1.f, luz.r, luz.g, luz.b, luz.a * a);
  }
}

static inline void f07_hd_foco(GfxRect r, float raioPx, float a) {
  if (a <= .001f) return;
  // Mantém o tratamento próprio do desktop e do realce configurável.
  if (!gfx_foco_placa(r, raioPx / fminf(r.w, r.h), 1.f, a))
    f07_hd_painel(r, raioPx, 0.f, a);
}

#endif
