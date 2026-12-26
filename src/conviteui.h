#ifndef NV_CONVITEUI_H
#define NV_CONVITEUI_H
#include "ajustes.h"
#include "modal21.h"
#include "text.h"

// COMP-1 / D25. A mesma caixa nos dois pesos evita deslocar o foco.
static inline void convite_botao(GfxRect r, const char *rotulo, const char *icone, int foco, float a) {
  unsigned cor = NV_C_GLASS_FG;
  if (foco) {
    float red, green, blue;
    ajustes_acento(&red, &green, &blue);
    gfx_cor(r, 0.5f, red, green, blue, a);
    cor = (ajustes_tinta_sobre_acento() << 8) | 255u;
  }
  float offset = icone ? MODAL21_BOTAO_ICONE + MODAL21_BOTAO_ICONE_GAP : 0;
  TxtLinha linha = txt_linha_corta_bruta(foco ? TXT_PAPEL_T22B : TXT_PAPEL_BODY_L, rotulo,
                                         GFX_TOK_BYTES(cor), 255, r.w - offset - 24);
  float inicio = r.x + (r.w - linha.w - offset) / 2;
  if (icone) gfx_icone((GfxRect){inicio, r.y + 17, 22, 22}, icone, GFX_TOK_RGB(cor), a);
  txt_desenhar_alpha(linha, inicio + offset, r.y + (r.h - linha.h) / 2, a);
}
#endif
