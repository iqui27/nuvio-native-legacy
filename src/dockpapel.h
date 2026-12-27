// O PAPEL DO FOCO DA DOCK (Movimento Nuvio, 26/12): a linha em foco e branca e a tinta
// de cima dela vira escura NO MESMO VALOR em que o papel acende. Quem desenha continua
// pedindo $glass-fg e as fracoes dela; a troca mora aqui, uma vez so, em vez de um
// "se estou em foco" em cada texto. No estilo Discreto (ajustes_foco_estilo) o papel e um
// vidro claro e a tinta fica como esta.
#ifndef NV_DOCKPAPEL_H
#define NV_DOCKPAPEL_H
#include "gfx.h"
#include "ajustes.h"
#include "fluxo00_ui.h"
#include "motion_nuvio.h"
#include "text.h"
#include <math.h>

// 0..1: quanto do que se desenha agora esta sobre o papel branco. Zerar ao fim da linha.
static float dkPapel;

#define DP_ALFA(tok, al) (((tok) & ~255u) | (unsigned)(al))
#define DP_TINTA(al) DP_ALFA(NV_C_DOCK_TINTA, al)
// A tinta escura de um neutro claro; cor que informa (verde, ambar, azul) nao muda.
static inline unsigned dp_tinta(unsigned cor) {
  unsigned r = cor >> 24, g = (cor >> 16) & 255u, b = (cor >> 8) & 255u, a = cor & 255u;
  if (r < 0xC8u || g < 0xC8u || b < 0xC8u) return cor;
  return DP_TINTA(a >= 0xE8u ? 0xFFu : a >= 0x90u ? 0xB8u : a);
}
// Superficie translucida clara (chip, trilho) sobre o papel: o mesmo peso, em escuro.
static inline unsigned dp_fundo(unsigned cor) {
  unsigned a = cor & 255u;
  return a >= 0xF0u || (cor >> 24) < 0xC8u ? cor : DP_TINTA(a > 0x30u ? 0x30u : a < 0x14u ? 0x14u : a);
}
// Quanto o papel esta aceso para o valor `x` da mola: acende em ~40 ms e quem perde o
// foco apaga antes de o novo acender (docs/fluxo08/DECISOES-AJUSTES.md, M3).
static inline float dp_acende(float x, int ganha) {
  float t = ganha ? (x - 0.12f) / 0.38f : (x - 0.62f) / 0.30f;
  t = t < 0.0f ? 0.0f : t > 1.0f ? 1.0f : t;
  return t * t * (3.0f - 2.0f * t);
}
// A ACAO DA LINHA: disco de vidro de 48 em repouso; com o foco nela (`c` de 0 a 1) abre o
// nome e fica branca. `dir` e a borda direita, `cy` o meio. `resta` > 0 poe o relogio de
// desfazer no lugar do icone; `giro` balanca o icone (rad). Devolve a largura.
static inline float dp_acao(float dir, float cy, const char *ic, const char *rot, float c, float resta, float giro, float a) {
  TxtEstilo e = txt_papel_vod(21, 600);
  float cheia = 48.0f + 12.0f + (float)txt_largura(e, rot) + 6.0f, w = 48.0f + (cheia - 48.0f) * (c > 0.0f ? c : 0.0f);
  float q = c < 0.0f ? 0.0f : c > 1.0f ? 1.0f : c, let = (q - 0.45f) / 0.55f, claro;
  GfxRect r = { dir - w, cy - 24.0f, w, 48.0f }, i = { r.x + 14.0f, cy - 10.0f, 20.0f, 20.0f };
  if (dkPapel > 0.5f) gfx_cor(r, 0.5f, GFX_TOK_RGB(DP_TINTA(255)), 0.08f * (1.0f - q) * a);
  else gfx_cor(r, 0.5f, 1, 1, 1, 0.11f * (1.0f - q) * a);
  if (q > 0.001f) {
    const float pos[2] = { 0.0f, 1.0f };
    unsigned al = (unsigned)(255.0f * q * a + 0.5f);
    const unsigned cor[2] = { DP_ALFA(NV_C_DOCK_FOLHA_1, al), DP_ALFA(NV_C_DOCK_FOLHA_2, al) };
    unsigned som = (unsigned)(56.0f * q * a + 0.5f);
    if (som) gfx_sombra_caixa(r, 24.0f, 0.0f, 6.0f, 18.0f, som);
    gfx_degrade(r, 24.0f, 0, 2, pos, cor);
  }
  claro = dkPapel > 0.5f ? 0.0f : 1.0f - q;
  if (giro != 0.0f) gfx_girar(giro, i.x + 10.0f, i.y + 2.0f);
  if (resta > 0.0f) {
    gfx_anel(i, 0.5f, 3.0f, GFX_TOK_RGB(DP_TINTA(255)), 0.16f * a * (1.0f - claro) + 0.0f);
    gfx_arco(i, 3.0f, 0.0f, resta, claro + (1.0f - claro) * 0.063f, claro + (1.0f - claro) * 0.094f, claro + (1.0f - claro) * 0.157f, a);
  } else {
    if (claro > 0.001f) gfx_icone(i, ic, GFX_TOK_RGB(NV_C_GLASS_FG), a * claro);
    if (claro < 0.999f) gfx_icone(i, ic, GFX_TOK_RGB(DP_TINTA(255)), a * (1.0f - claro));
  }
  if (giro != 0.0f) gfx_sem_girar();
  if (let > 0.0f) {
    TxtLinha t = txt_linha_bruta(e, rot, GFX_TOK_BYTES(DP_TINTA(255)), 255);
    txt_desenhar_alpha(t, r.x + 44.0f, cy - (float)t.h * 0.5f - 1.0f, let * a);
  }
  return w;
}
#endif
