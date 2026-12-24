#ifndef NV_FOCOLINHA_H
#define NV_FOCOLINHA_H
#include "gfx.h"
// A SUPERFICIE DE LINHA EM FOCO da Dock (vgCDw): #676D7D para #5D6271, igual no
// Vidro e no Solido, sem fio. Uma so para todas as abas; a sombra e o aro
// opcional ("Contorno do vidro") ficam com quem chama.
static inline void focolinha_pintar(GfxRect r, float raioPx, float alfa) {
  const float pos[2] = { 0.0f, 1.0f };
  float t = alfa < 0.0f ? 0.0f : alfa > 1.0f ? 1.0f : alfa;
  unsigned al = (unsigned)(255.0f * t + 0.5f);
  const unsigned cor[2] = { 0x67u << 24 | 0x6Du << 16 | 0x7Du << 8 | al, 0x5Du << 24 | 0x62u << 16 | 0x71u << 8 | al };
  gfx_degrade(r, raioPx, 0, 2, pos, cor);
}
#endif
