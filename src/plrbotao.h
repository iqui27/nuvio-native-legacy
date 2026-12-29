#ifndef NV_PLRBOTAO_H
#define NV_PLRBOTAO_H

#include "ajustes.h"
#include "anim.h"
#include "gfx.h"
#include "nv_tokens.h"
#include "movfoco.h"

// Ações sobre o vídeo. A Lente usa a mesma base com o disco de foco menor.
static inline void plr_botao_repouso(GfxRect r, float a) {
  if (a <= 0.004f) return;
  if (ajustes_vidro()) gfx_cor(r, 0.5f, GFX_TOK_RGB(NV_C_GLASS_FG), 0.08f * a);
  else gfx_cor(r, 0.5f, GFX_TOK_RGB(NV_C_SOLID_SEG), a);
}

// A tinta mantém o alfa cheio. O chamador aplica a opacidade uma vez ao conteúdo.
static inline unsigned plr_botao_acetinado(GfxRect r, float foco, float a) {
  float f = anim_clamp(foco, 0, 1);
  plr_botao_repouso(r, (1 - f) * a);
  movfoco_acetinado(r, 0, f, a);
  return movfoco_tinta(f, 1);
}

#endif
