#ifndef NV_FAROLCOLECAO_H
#define NV_FAROLCOLECAO_H

#include "ajustes.h"
#include "gfx.h"
#include "farolficha.h"
#include "farolfoco.h"
#include "textopeso.h"
#include "artechega.h"
#include "farolgosto.h"
#include "layout.h"
#include "escala.h"
#include "modal21.h"
#include "sensepalco.h"
#include "tex_cache.h"
#include "text.h"
#include <math.h>

// Palco de 1480 px, com a área de conteúdo de 1392 px do mestre Tk0rR.
#define NV_COLECAO_PALCO_W 1480.0f
#define NV_COLECAO_PAD ((float)NV_SP_FLOW00_PANEL)
#define NV_COLECAO_CORPO_W (NV_COLECAO_PALCO_W - 2.0f * NV_COLECAO_PAD)
#define NV_COLECAO_CORPO_Y 112.0f
#define NV_COLECAO_PAPEL NV_C_OSK_FOCUS_PAPER
#define NV_COLECAO_TINTA NV_C_OSK_FOCUS_INK

#ifdef RESOLVER_TESTE
#pragma weak tex_cores
#pragma weak gfx_recorte_dentro
#pragma weak gfx_recorte_voltar
#pragma weak gfx_arte_cover
#pragma weak txt_linha_corta_bruta
#pragma weak ajustes_acento
#pragma weak ajustes_tinta_sobre_acento
#pragma weak modal21_botao_largura
#endif

static inline void colecao_cor(GfxRect r, float raio, unsigned cor, float a) {
  gfx_cor(r, raio, GFX_TOK_RGB(cor), GFX_TOK_A(cor) * a);
}

static inline TxtLinha colecao_linha(TxtEstilo est, const char *s, float w, unsigned cor) {
  if (!s || !s[0] || w <= 0) return (TxtLinha){0};
#ifdef RESOLVER_TESTE
  if (!txt_linha_corta_bruta)
    return txt_linha_corta(est, s, GFX_TOK_BYTES(cor), 255, w);
#endif
  return txt_linha_corta_bruta(est, s, GFX_TOK_BYTES(cor), 255, w);
}

static inline void colecao_texto(TxtEstilo est, const char *s, float x, float y,
                                 float w, unsigned cor, float a) {
  txt_desenhar_alpha(colecao_linha(est, s, w, cor), x, y, GFX_TOK_A(cor) * a);
}

static inline void colecao_direita(TxtEstilo est, const char *s, float dx, float y,
                                   float w, unsigned cor, float a) {
  TxtLinha l = colecao_linha(est, s, w, cor);
  txt_desenhar_alpha(l, dx - l.w, y, GFX_TOK_A(cor) * a);
}

static inline void colecao_fio(float x, float y, float w, float h, float a) {
  colecao_cor((GfxRect){x, y, w, h}, 0, NV_C_GLASS_DIVIDER, a);
}

static inline void colecao_icone(GfxRect r, const char *icone, unsigned cor, float a) {
  gfx_icone(r, icone, GFX_TOK_RGB(cor), GFX_TOK_A(cor) * a);
}

static inline void colecao_veu(float a) {
  gfx_cor((GfxRect){0, 0, NV_LAYOUT_REAL_W / gfx_escala(), NV_LAYOUT_REAL_H / gfx_escala()}, 0, 0, 0, 0,
          (ajustes_vidro() ? 0.45f : 0.60f) * a);
}

static inline float colecao_botao_largura(const char *rot, const char *icone) {
#ifdef RESOLVER_TESTE
  if (!modal21_botao_largura) return 2 * MODAL21_BOTAO_PAD_X;
#endif
  return modal21_botao_largura(rot, icone);
}

static inline void colecao_botao_pintar(GfxRect r, const char *rot, const char *icone,
                                        int foco, unsigned repouso, int halo, float a) {
  if (!foco && repouso) colecao_cor(r, 0.5f, repouso, a);
  unsigned cor = NV_C_GLASS_FG;
  if (foco) {
    if (halo) {
      if (SENSE_TEM(gfx_material_tv)) gfx_material_tv(r, 0.5f, GFX_MAT_FOCO_ACENTO, a);
    } else if (SENSE_TEM(ajustes_acento)) {
      float fr, fg, fb;
      ajustes_acento(&fr, &fg, &fb);
      gfx_cor(r, 0.5f, fr, fg, fb, a);
    }
    if (SENSE_TEM(ajustes_tinta_sobre_acento)) cor = (ajustes_tinta_sobre_acento() << 8) | 255u;
  }
  TxtLinha l = colecao_linha(foco ? TXT_PAPEL_T22B : TXT_PAPEL_BODY_L,
                              rot, r.w - (icone ? 54 : 24), cor);
  float x = r.x + (r.w - l.w - (icone ? 30 : 0)) / 2;
  if (icone) {
    colecao_icone((GfxRect){x, r.y + (r.h - 20) / 2, 20, 20}, icone, cor, a);
    x += 30;
  }
  txt_desenhar_alpha(l, x, r.y + (r.h - l.h) / 2, a);
}

static inline void colecao_botao_material(GfxRect r, const char *rot, const char *icone,
                                          int foco, unsigned repouso, int halo, float a) {
  float f = farol_foco(rot, foco);
  if (f <= 0.0f || f >= 1.0f) { colecao_botao_pintar(r, rot, icone, f > 0.0f, repouso, halo, a); return; }
  colecao_botao_pintar(r, NULL, NULL, 0, repouso, halo, a * farol_repouso(f));
  colecao_botao_pintar(r, NULL, NULL, 1, repouso, halo, a * f);
  unsigned tinta = SENSE_TEM(ajustes_tinta_sobre_acento) ? (ajustes_tinta_sobre_acento() << 8) | 255u : NV_C_GLASS_FG;
  float w = r.w - (icone ? 54 : 24), recuo = icone ? 30 : 0, cy = r.y + r.h / 2;
  TxtLinha l0 = colecao_linha(TXT_PAPEL_BODY_L, rot, w, NV_C_GLASS_FG);
  TxtLinha l1 = colecao_linha(TXT_PAPEL_T22B, rot, w, tinta);
  float x = r.x + (r.w - texto_peso_larg(l0, l1, f) - recuo) / 2;
  if (icone) {
    colecao_icone((GfxRect){x, cy - 10, 20, 20}, icone, NV_C_GLASS_FG, a * farol_repouso(f));
    colecao_icone((GfxRect){x, cy - 10, 20, 20}, icone, tinta, a * f);
  }
  texto_peso(l0, l1, x + recuo, cy, f, 1, 1, 1, a);
}

static inline void colecao_botao(GfxRect r, const char *rot, const char *icone,
                                 int foco, int superficie, float a) {
  unsigned repouso = superficie ? (ajustes_vidro() ? NV_C_GLASS_CHIP : NV_C_SOLID_CHIP) : 0;
  colecao_botao_material(r, rot, icone, foco, repouso, 1, a);
}

static inline void colecao_titulos(float x, float y, float w, const char *titulo,
                                   const char *subtitulo, float a) {
  colecao_texto(TXT_LOG_N44, titulo, x, y, w, NV_C_GLASS_FG, a);
  if (subtitulo && subtitulo[0])
    colecao_texto(TXT_PAPEL_BODY, subtitulo, x, y + 58, w, NV_C_GLASS_FG_66, a);
}

// Linha de escolha com superfície de papel (o botão-pílula usa acento/D25).
static inline void colecao_linha_pintar(GfxRect r, int foco, const char *icone,
                                        const char *titulo, const char *meta,
                                        float reservaDireita, int seta, float a) {
  unsigned fg = foco ? NV_COLECAO_TINTA : NV_C_GLASS_FG;
  unsigned fg2 = foco ? NV_COLECAO_TINTA : NV_C_GLASS_FG_66;
  float x = r.x + NV_SP_BLOCKS;
  if (foco) colecao_cor(r, (float)NV_R_CARD / r.h, NV_COLECAO_PAPEL, a);
  if (icone) {
    colecao_icone((GfxRect){x, r.y + (r.h - 26) / 2, 26, 26}, icone, fg2, a);
    x += 46;
  }
  float w = r.x + r.w - x - NV_SP_BLOCKS - reservaDireita - (seta ? 42 : 0);
  colecao_texto(foco ? TXT_AJ_NOME : TXT_PAPEL_ROW,
                titulo, x, r.y + (r.h - 54) / 2, w, fg, a);
  if (meta && meta[0])
    colecao_texto(TXT_PAPEL_CAPTION, meta, x, r.y + (r.h - 54) / 2 + 34, w, fg2,
                  foco ? 0.72f * a : a);
  if (seta)
    colecao_icone((GfxRect){r.x + r.w - NV_SP_BLOCKS - 22, r.y + (r.h - 22) / 2, 22, 22},
                   "aj_chevron-right", foco ? fg : NV_C_GLASS_FG_32, a);
}

static inline void colecao_linha_opcao(GfxRect r, int foco, const char *icone,
                                       const char *titulo, const char *meta,
                                       float reservaDireita, int seta, float a) {
  float f = farol_foco(titulo, foco);
  if (f <= 0.0f || f >= 1.0f) {
    colecao_linha_pintar(r, f > 0.0f, icone, titulo, meta, reservaDireita, seta, a);
    return;
  }
  colecao_linha_pintar(r, 0, icone, NULL, meta, reservaDireita, seta, a * farol_repouso(f));
  colecao_linha_pintar(r, 1, icone, NULL, meta, reservaDireita, seta, a * f);
  float x = r.x + NV_SP_BLOCKS + (icone ? 46 : 0);
  float w = r.x + r.w - x - NV_SP_BLOCKS - reservaDireita - (seta ? 42 : 0);
  TxtLinha l0 = colecao_linha(TXT_PAPEL_ROW, titulo, w, NV_C_GLASS_FG);
  TxtLinha l1 = colecao_linha(TXT_AJ_NOME, titulo, w, NV_COLECAO_TINTA);
  float y = r.y + (r.h - 54) / 2;
  texto_peso(l0, l1, x, y + anim_mistura(l0.h, l1.h, f) / 2, f, 1, 1, 1, a);
}

// Os pesos do modelo são centrados em zero. Só publica um percentual
// quando ao menos uma dimensão da ficha tem evidência neste perfil.
static inline int colecao_afinidade(const FarolGosto *g, const FarolFicha *f, uint16_t dia) {
  const int dims[] = {FG_DIM_GENERO, FG_DIM_PESSOA, FG_DIM_TEMA};
  const int32_t *ids[] = {f->genero, f->pessoa, f->tema};
  const int ns[] = {f->nGenero, f->nPessoa, f->nTema};
  int soma = 0, n = 0;
  for (int d = 0; d < 3; d++) for (int i = 0; i < ns[d]; i++) {
    int peso = farolgosto_peso(g, dims[d], ids[d][i], dia);
    if (peso) { soma += peso; n++; }
  }
  if (!n) return 0;
  int pct = 50 + (50 * soma) / (n * FAROL_GOSTO_PESOMAX);
  return pct > 0 ? pct : 1;
}

// A atmosfera usa amostras espaciais já calculadas no decode da arte. O
// Sólido mantém a base opaca, com luzes suaves e sem uma passada de blur.
static inline void colecao_atmosfera(GfxRect palco, const char *url, float a) {
#ifdef RESOLVER_TESTE
  if (!tex_cores || !gfx_recorte_dentro || !gfx_recorte_voltar) return;
#endif
  unsigned char cores[16 * 16 * 4];
  if (!url || !url[0] || !tex_cores(url, cores)) return;
  float asp = tex_aspecto(url);
  if (asp <= 0) return;
  const float arteW = palco.w + 160, arteH = palco.h + 160;
  float coverW = fmaxf(arteW, arteH * asp), coverH = coverW / asp;
  float intensidade = (ajustes_vidro() ? 0.27f : 0.12f) * a;
  float raio = (float)NV_R_ISLAND / palco.h;
  GfxRecorteAnt recorte = gfx_recorte_dentro(palco.x, palco.y + 92, palco.w, palco.h - 92);
  for (int y = 0; y < 2; y++) for (int x = 0; x < 4; x++) {
    float px = (x + 0.5f) * palco.w / 4, py = (y ? 0.95f : 0.47f) * palco.h;
    int u = (int)(8 + 16 * (px - palco.w / 2) / coverW);
    int v = (int)(8 + 16 * (py - palco.h / 2) / coverH);
    const unsigned char *rgb = &cores[(v * 16 + u) * 4];
    gfx_luz_canto(palco, raio, px, py, 530,
                   rgb[0] / 255.0f, rgb[1] / 255.0f, rgb[2] / 255.0f, intensidade);
  }
  gfx_recorte_voltar(recorte);
}

static inline void colecao_arte(GfxRect r, const char *url, float foco, float a) {
  float raio = (float)NV_R_CARD / (r.w < r.h ? r.w : r.h);
  GLuint tex = url && url[0] ? tex_obter_larg(url, r.w) : 0;
  float chega = arte_chega(url, tex != 0, SDL_GetTicks());
  if (chega < 1.0f) {
    colecao_cor(r, raio, ajustes_vidro() ? NV_C_CARD_SOFT : NV_C_SOLID_INFO, a);
    colecao_icone((GfxRect){r.x + (r.w - 32) / 2, r.y + (r.h - 32) / 2, 32, 32},
                   "aj_film", NV_C_GLASS_FG_45, a);
  }
  if (tex && SENSE_TEM(gfx_arte_cover))
    gfx_arte_cover(r, tex, tex_aspecto(url), NV_R_CARD, 0, a * chega);
  if (foco > 0.0f) {
    const float esp = NV_FOCUS_RING_W;
    GfxRect externo = {r.x - esp, r.y - esp, r.w + 2 * esp, r.h + 2 * esp};
    gfx_anel(externo, (NV_R_CARD + esp) / externo.h, esp, GFX_TOK_RGB(NV_COLECAO_PAPEL), a * foco);
  }
  if (foco < 1.0f)
    gfx_anel(r, raio, NV_BORDER_FLOW00_HAIRLINE, GFX_TOK_RGB(NV_C_GLASS_DIVIDER),
             GFX_TOK_A(NV_C_GLASS_DIVIDER) * a * (1.0f - foco));
}
#endif
