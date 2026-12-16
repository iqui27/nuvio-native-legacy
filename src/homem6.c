// FLUXO 01 · M6 — medidas e desenho das fileiras de hero fixo. Ver homem6.h.
//
// Cada medida cita a prancha de onde saiu (atlas v44Kg2). Repouso e foco sao
// DUAS geometrias da prancha (x4az4V e FQ7C7 nao sao a mesma arte escalada:
// a capa do Rico vai de 256 a 276, o logo nao cresce), entao o desenho
// interpola entre as duas pela mola do foco em vez de escalar o repouso.
#include "homem6.h"
#include "botoes.h"
#include "ajustes.h"
#include "idioma.h"
#include "detail.h"
#include "layout.h"
#include "nv_tokens.h"
#include "tex_cache.h"
#include "text.h"
#include "anos.h"
#include <math.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#ifdef NV_TOUCH_UI
#include "telefoneui.h"
#endif

// --- tokens -> GL ------------------------------------------------------------
static float canal(unsigned c, int s) { return (float)((c >> s) & 255u) / 255.0f; }
static int   canalI(unsigned c, int s) { return (int)((c >> s) & 255u); }
static void corTok(GfxRect r, float raioPx, unsigned c, float a) {
  if (r.w <= 0.0f || r.h <= 0.0f) return;
  float raio = raioPx > 0.0f ? raioPx / r.h : 0.0f;
  if (raio > 0.5f) raio = 0.5f;
  gfx_cor(r, raio, canal(c, 24), canal(c, 16), canal(c, 8), canal(c, 0) * a);
}
static void anelTok(GfxRect r, float raioPx, float esp, unsigned c, float a) {
  if (r.w <= 0.0f || r.h <= 0.0f) return;
  float raio = raioPx > 0.0f ? raioPx / r.h : 0.0f;
  if (raio > 0.5f) raio = 0.5f;
  gfx_anel(r, raio, esp, canal(c, 24), canal(c, 16), canal(c, 8), canal(c, 0) * a);
}
static TxtLinha txtTok(TxtEstilo e, const char *s, unsigned c) {
  return txt_linha(e, s ? s : "", canalI(c, 24), canalI(c, 16), canalI(c, 8), canalI(c, 0));
}
static TxtLinha txtTokCorta(TxtEstilo e, const char *s, unsigned c, float maxW) {
  return txt_linha_corta(e, s ? s : "", canalI(c, 24), canalI(c, 16), canalI(c, 8), canalI(c, 0), maxW);
}
static void txtEm(TxtLinha l, float x, float y, float a) { if (l.tex) txt_desenhar_alpha(l, x, y, a); }
// Onde a linha desenhada em `y` termina: a caixa de layout e o retangulo que
// o texto manda de fato ao GL (canto encaixado na grade do drawable, text.c),
// o que for mais baixo. Em 720p o encaixe desce o texto ate 0,75 unidade.
static float baseTxt(TxtLinha l, float y) { return fmaxf(y + (float)l.h, txt_base_desenhada(l, y)); }
// Sobe a linha (no maximo maxSobe) ate a base DESENHADA caber sob o teto. A
// linha que ja cabe fica onde estava, intacta; a que nao cabe nem subindo
// maxSobe tambem volta intacta, e a guarda dura de quem chamou a recusa.
static float caberEmBase(TxtLinha l, float y0, float teto, float maxSobe) {
  if (baseTxt(l, y0) <= teto + M6_MARGEM_EPS) return y0;
  float y = y0;
  for (int i = 0; i < 6; i++) {
    float b = baseTxt(l, y);
    if (b <= teto + M6_MARGEM_EPS) return y;
    float prox = y - fmaxf(b - teto, 0.25f);
    if (y0 - prox >= maxSobe) {
      prox = y0 - maxSobe;
      return baseTxt(l, prox) <= teto + M6_MARGEM_EPS ? prox : y0;
    }
    y = prox;
  }
  return baseTxt(l, y) <= teto + M6_MARGEM_EPS ? y : y0;
}
// Quanto uma linha do cabecalho pode subir para caber: o que ela passa da
// caixa de 34 mais 2, no maximo 8. Uma fonte de caixa alta (Atkinson 38 em
// 720p) sobe 1 ou 2 px; uma caixa absurda continua recusada.
static float cabSobe(TxtLinha l) { return fminf(fmaxf(0.0f, (float)l.h - M6_CAB_H) + 2.0f, 8.0f); }
static float lerp(float a, float b, float t) { return a + (b - a) * t; }
static float clamp01(float v) { return v < 0.0f ? 0.0f : v > 1.0f ? 1.0f : v; }

// Degrade vertical de duas paradas (rotation 180): o veu de quase todo cartao.
static void veu2(GfxRect r, float raioPx, float p0, unsigned c0, float p1, unsigned c1) {
  const float pos[2] = { p0, p1 };
  const unsigned cor[2] = { c0, c1 };
  gfx_degrade(r, raioPx, 0, 2, pos, cor);
}

// --- quando o M6 vale --------------------------------------------------------
int m6_ativo(void) {
  // EXPERIMENTO (dono, 14/12/2026): Home volta a abrir como na 2.0.8 (hero
  // grande, fileiras empurram a hero). A M6 fica desligada enquanto
  // comparamos ao vivo.
  if (getenv("NUVIO_M6") == NULL) return 0;
  // Desktop e telefone tem as proprias composicoes; o M6 e da TV (10 pes).
  if (layout_desktop_ativo()) return 0;
#ifdef NV_TOUCH_UI
  if (telefoneui_ativo()) return 0;
#endif
  int l = ajustes_home_layout();
  return l == HOME_LAYOUT_MODERNA || l == HOME_LAYOUT_PADRAO || l == HOME_LAYOUT_DINAMICA;
}
int m6_dinamica(void) { return m6_ativo() && ajustes_home_layout() == HOME_LAYOUT_DINAMICA; }
int m6_padrao(void) { return ajustes_home_layout() == HOME_LAYOUT_PADRAO; }

// --- medidas -----------------------------------------------------------------
// { w, h, fw, fh, artH, fArtH, passo, raio, vaoV }
static const M6Medida MED[M6_N] = {
  // Rico (Tetvd/bjoPF): 278x372 -> 296x394, slots 120, 432, 744 (+312).
  [M6_RICO]      = { 278, 372, 296, 394, 372, 394, 312, NV_R_CONTAINER, 44 },
  // Pôster M (MM6l2/wClgk): 212x322 -> 225x341, +244.
  [M6_POSTER]    = { 212, 322, 225, 341, 322, 341, 244, NV_R_CARD, 64 },
  // Paisagem/CW (B9tD42/aBQAm): 419x236 -> 444x250, +457.
  [M6_PAISAGEM]  = { 419, 236, 444, 250, 236, 250, 457, NV_R_CARD, 50 },
  [M6_PROXIMOS]  = { 419, 236, 444, 250, 236, 250, 457, NV_R_CARD, 50 },
  // Ranking numerado (oT09L/apncr): capa 212x322 + rotulo = 212x374 -> 225x393.
  [M6_TOP10]     = { 212, 374, 225, 393, 322, 341, 244, NV_R_CARD, 38 },
  // Ranking empilhado (hSVrI): 360x320 -> 382x339, +396.
  [M6_EMPILHADO] = { 360, 320, 382, 339, 320, 339, 396, NV_R_CONTAINER, 44 },
  // Diretores (H2DHpT): 200x260 -> 212x276, +230.
  [M6_DIRETOR]   = { 200, 260, 212, 276, 260, 276, 230, NV_R_CARD, 26 },
  // Pasta deitada (Studios em H2DHpT/m1XN3K): 360x203, +396.
  [M6_PASTA]     = { 360, 203, 382, 215, 203, 215, 396, NV_R_CARD, 44 },
  // Redondo (m1XN3K): disco 200 -> 212, +230.
  [M6_REDONDO]   = { 200, 200, 212, 212, 200, 212, 230, NV_R_PILL, 26 },
  // Paisagem M (BdW3F): 480x270 -> 509x286, +520.
  [M6_PAIS_M]    = { 480, 270, 509, 286, 270, 286, 520, NV_R_CARD, 44 },
  // Paisagem P (S5TLuy): 360x203 -> 382x215, +396.
  [M6_PAIS_P]    = { 360, 203, 382, 215, 203, 215, 396, NV_R_CARD, 44 },
  // Linha do tempo (j5dc5): capa 212x322 (+marco e ano) -> 225x342.
  [M6_LINHA]     = { 212, 370, 225, 402, 322, 342, 244, NV_R_CARD, 44 },
  // Destaque 4:3 P (gsxtH): 540x405 -> 572x429, +580.
  [M6_Q43_P]     = { 540, 405, 572, 429, 405, 429, 580, NV_R_CONTAINER, 44 },
  // Pôster grande P (saEGY): 276x368 -> 293x390, +310.
  [M6_PG_P]      = { 276, 368, 293, 390, 368, 390, 310, NV_R_CONTAINER, 44 },
  // Catálogo da Dinâmica. O passo reserva 24 px além do crescimento.
  [M6_PAIS_L]    = { 642, 361, 681, 383, 361, 383, 686, NV_R_CARD, 44 },
  [M6_Q43_M]    = { 658, 494, 697, 524, 494, 524, 702, NV_R_CONTAINER, 44 },
  [M6_Q43_G]    = { 750, 562, 795, 596, 562, 596, 798, NV_R_CONTAINER, 44 },
  [M6_PG_M]     = { 324, 432, 343, 458, 432, 458, 360, NV_R_CONTAINER, 44 },
  // G e M guardam a razao 1.25x da prancha (Jlrpo/H6mAd): 405x540 -> 429x572.
  [M6_PG_G]     = { 405, 540, 429, 572, 540, 572, 453, NV_R_CONTAINER, 44 },
  [M6_DESTAQUE] = { 662, 372, 702, 394, 372, 394, 707, NV_R_CONTAINER, 44 },
  // Retomar agora (GgRmS): 680x178 -> 721x189, cartao unico.
  [M6_RETOMAR]   = { 680, 178, 721, 189, 178, 189, 720, NV_R_CARD, 44 },
  // Herói (n3qP7Z/PCpa1): 1680x358 -> 1781x379; o passo largo deixa um
  // título por vez na tela (catálogo rSH1B).
  [M6_HEROI]     = { 1680, 358, 1781, 379, 358, 379, 1805, NV_R_CONTAINER, 44 },
  // Herói dividido: a fileira são pôsteres 2:3 (o painel mora fora deles).
  [M6_DIVIDIDO]  = { 212, 322, 225, 341, 322, 341, 244, NV_R_CARD, 64 },
};
const M6Medida *m6_medida(M6Estilo e) { return &MED[e >= 0 && e < M6_N ? e : M6_POSTER]; }

M6Medida m6_medida_escala(M6Estilo e, float escala) {
  M6Medida m = *m6_medida(e);
  if (escala <= 0.05f || fabsf(escala - 1.0f) < 0.001f) return m;
  const float maxH = M6_SEGURO_Y - (M6_CAB_Y + M6_CARTAO_DY);
  // No eixo dos anos, a capa e o centro do crescimento do cartao.
  const float baseFoco = e == M6_LINHA ? m.fh - 0.5f * (m.fArtH - m.artH)
                                      : 0.5f * (m.h + m.fh);
  float teto = baseFoco > 0.0f ? maxH / baseFoco : 1.0f;
  if (teto < 1.0f) teto = 1.0f;
  if (escala > teto) escala = teto;
  if (fabsf(escala - 1.0f) < 0.001f) return m;

  const float gap = (m.passo - m.w) * (escala > 1.0f ? escala : 1.0f);
  m.w *= escala;
  m.h *= escala;
  m.fw *= escala;
  m.fh *= escala;
  m.artH *= escala;
  m.fArtH *= escala;
  m.passo = m.w + gap;
  if (escala > 1.0f) m.vaoV *= escala;
  return m;
}

M6Estilo m6_estilo_de(TipoFileira t, int redonda, int pilha, int pessoas, int proximos) {
  switch (t) {
    case FILEIRA_CONTINUE: return proximos ? M6_PROXIMOS : M6_PAISAGEM;
    case FILEIRA_TOP10: return pilha ? M6_EMPILHADO : M6_TOP10;
    case FILEIRA_TOP10_NUM: return M6_TOP10;
    case FILEIRA_REDONDA: return pessoas ? M6_DIRETOR : M6_REDONDO;
    case FILEIRA_CATALOGOS: return redonda ? M6_REDONDO : M6_PASTA;
    case FILEIRA_COLECAO: case FILEIRA_DESTAQUE: case FILEIRA_LARGA: return M6_PAIS_M;
    case FILEIRA_SERVICO: return M6_PAIS_P;
    case FILEIRA_LINHA_TEMPO: return M6_LINHA;
    case FILEIRA_DESTAQUE_QUADRADO: return M6_Q43_P;
    case FILEIRA_POSTER_GRANDE: return M6_PG_P;
    case FILEIRA_RETORNO: return M6_RETOMAR;
    case FILEIRA_RICO: return M6_RICO;
    default: return M6_POSTER;
  }
}

int m6_colunas_antes_de_rolar_escala(M6Estilo e, float escala) {
  const M6Medida m = m6_medida_escala(e, escala);
  int n = (int)((M6_X_DIR - M6_X) / m.passo) - 2;
  if (n >= 1) return n;
  return M6_X + 2.0f * m.passo + m.w <= NV_TELA_W ? 1 : 0;
}
int m6_colunas_antes_de_rolar(M6Estilo e) {
  return m6_colunas_antes_de_rolar_escala(e, 1.0f);
}

// --- fundo -------------------------------------------------------------------
GfxRect m6_hero_rect(void) {
  GfxRect r = { 0, 0, NV_TELA_W, m6_padrao() ? 528.0f : NV_TELA_H };
  return r;
}

void m6_hero_veus(GfxRect hero) {
  // Veu lateral (repouso 2/6), rotation 270: 0 scrim-95, 0,38 scrim-65, 0,72 open.
  { const float pos[3] = { 0.0f, 0.38f, 0.72f };
    const unsigned cor[3] = { NV_C_FLOW00_HERO_SCRIM_95, NV_C_FLOW00_HERO_SCRIM_65,
                              NV_C_FLOW00_HERO_SCRIM_OPEN };
    gfx_degrade(hero, 0.0f, 1, 3, pos, cor); }
  // Veu base (repouso 3/7), rotation 180: 0,50 open, 0,86 scrim-90, 1 bg-neutral.
  { const float pos[3] = { 0.50f, 0.86f, 1.0f };
    const unsigned cor[3] = { NV_C_FLOW00_HERO_SCRIM_OPEN, NV_C_FLOW00_HERO_SCRIM_90,
                              NV_C_BG_NEUTRAL };
    gfx_degrade(hero, 0.0f, 0, 3, pos, cor); }
}

void m6_veu_dinamica(float y, float alfa) {
  const float pos[] = {0.0f, .30f, .62f, 1.0f};
  const unsigned cor[] = {NV_C_FLOW00_HERO_SCRIM_OPEN, NV_C_FLOW00_HERO_SCRIM_65,
                          NV_C_FLOW00_HERO_SCRIM_95, NV_C_FLOW00_HERO_SCRIM_95};
  const float grupo = gfx_opacidade_grupo;
  gfx_opacidade_grupo *= alfa;
  gfx_degrade((GfxRect){0, y + 360.0f, NV_TELA_W, 720.0f}, 0, 0, 4, pos, cor);
  gfx_opacidade_grupo = grupo;
}

void m6_veu_fileiras(void) {
  // Ri2qY: 0,420 1920x660 — 0 open, 0,25 scrim-65, 0,55 scrim-95, 1 scrim-95.
  const float pos[4] = { 0.0f, 0.25f, 0.55f, 1.0f };
  const unsigned cor[4] = { NV_C_FLOW00_HERO_SCRIM_OPEN, NV_C_FLOW00_HERO_SCRIM_65,
                            NV_C_FLOW00_HERO_SCRIM_95, NV_C_FLOW00_HERO_SCRIM_95 };
  gfx_degrade((GfxRect){ 0, 420, NV_TELA_W, 660 }, 0.0f, 0, 4, pos, cor);
}

// --- cabecalho ---------------------------------------------------------------
void m6_cabecalho(float y, const char *titulo, const char *contador, int focado,
                  const char *extra, float alfa) {
  if (alfa <= 0.003f) return;
  float xDir = M6_X_DIR, maxTit = 1100.0f;
  // Tudo o que o cabecalho desenha e medido ANTES de desenhar qualquer coisa.
  TxtLinha t = txtTokCorta(TXT_M6_TITULO, titulo, NV_C_GLASS_FG_88, maxTit), c = { 0 }, a = { 0 };
  const int temCont = contador && contador[0], temExtra = extra && extra[0];
  const int ehVerTudo = temCont && !strcmp(contador, i18n("Ver tudo"));
  const int comPilula = focado && !ehVerTudo;
  if (temCont) c = txtTok(TXT_M6_CAP_FORTE, contador, focado ? NV_C_GLASS_FG : NV_C_GLASS_FG_62);
  if (temExtra) a = txtTok(TXT_M6_TITULO, extra, NV_C_GLASS_FG);
  const float teto = NV_TELA_H - M6_CAB_BORDA;
  if (y + M6_CAB_H > teto + M6_MARGEM_EPS) return;
  float ty = caberEmBase(t, y + (M6_CAB_H - (float)t.h) * 0.5f - 1.0f, teto, cabSobe(t));
  float cy = 0.0f, ay = 0.0f;
  float base = fmaxf(y + M6_CAB_H, baseTxt(t, ty));
  if (temCont) {
    if (comPilula) {
      cy = y + 1.5f + (31.0f - (float)c.h) * 0.5f;
      base = fmaxf(base, fmaxf(y + 1.5f + 31.0f, baseTxt(c, cy)));
    } else {
      cy = caberEmBase(c, y + (M6_CAB_H - (float)c.h) * 0.5f, teto, cabSobe(c));
      base = fmaxf(base, baseTxt(c, cy));
    }
  }
  if (temExtra) {
    ay = caberEmBase(a, y - 2.0f, teto, cabSobe(a));
    base = fmaxf(base, baseTxt(a, ay));
  }
  if (base > teto + M6_MARGEM_EPS) return;
  if (temCont) {
    if (comPilula) {
      float pw = (float)c.w + 32.0f;
      GfxRect p = { xDir - pw, y + 1.5f, pw, 31.0f };
      corTok(p, NV_R_PILL, NV_C_FLOW00_MEDIA_LABEL_SCRIM, alfa);
      txtEm(c, p.x + 16.0f, cy, alfa);
      xDir = p.x;
    } else {
      txtEm(c, xDir - (float)c.w, cy, alfa);
      xDir -= (float)c.w;
    }
  }
  if (temExtra) {
    // Linha do tempo: o ano do foco no cabecalho (j5dc5: x 1520, 28/700).
    txtEm(a, xDir - 146.0f - (float)a.w, ay, alfa);
  }
  txtEm(t, M6_X, ty, alfa);
}

// --- foco ----------------------------------------------------------------------
GfxRect m6_caixa_brilho(GfxRect c) {
  float w = c.w * M6_BRILHO_LX, h = c.h * M6_BRILHO_LY;
  GfxRect b = { c.x + (c.w - w) * 0.5f, c.y + (c.h - h) * 0.5f, w, h };
  return b;
}

void m6_brilho_estavel(GfxRect capa, GfxRect capaFoco, GLuint tex, float texAsp, float alfa) {
  if (!tex || alfa <= 0.003f) return;
  GfxRect b = m6_caixa_brilho(capa);
  GfxRect bf = m6_caixa_brilho(capaFoco.w > 1.0f && capaFoco.h > 1.0f ? capaFoco : capa);
  float gw = floorf(bf.w + 0.5f), gh = floorf(bf.h + 0.5f);
  int vaga = gfx_brilho_gerar(tex, texAsp, gw, gh, M6_BRILHO_BLUR);
  if (vaga) gfx_brilho_desenhar(vaga, b, M6_BRILHO_BLUR, M6_BRILHO_ALFA * alfa);
}

void m6_brilho(GfxRect capa, GLuint tex, float texAsp, float alfa) {
  m6_brilho_estavel(capa, capa, tex, texAsp, alfa);
}

static void sombraFora(GfxRect capa, float raio, float f, float alfa) {
  // Cartao translúcido (See all / capsula de vidro): recorta o interior para
  // a sombra externa nao escurecer a superficie nem apagar o brilho sob ela.
  float x0 = floorf(capa.x), y0 = floorf(capa.y);
  float x1 = ceilf(capa.x + capa.w), y1 = ceilf(capa.y + capa.h);
  if (y0 > 0.0f) {
    GfxRecorteAnt ant = gfx_recorte_dentro(0.0f, 0.0f, NV_TELA_W, y0);
    m6_sombra(capa, raio, f, alfa);
    gfx_recorte_voltar(ant);
  }
  if (y1 < NV_TELA_H) {
    GfxRecorteAnt ant = gfx_recorte_dentro(0.0f, y1, NV_TELA_W, NV_TELA_H - y1);
    m6_sombra(capa, raio, f, alfa);
    gfx_recorte_voltar(ant);
  }
  if (x0 > 0.0f && y1 > y0) {
    GfxRecorteAnt ant = gfx_recorte_dentro(0.0f, y0, x0, y1 - y0);
    m6_sombra(capa, raio, f, alfa);
    gfx_recorte_voltar(ant);
  }
  if (x1 < NV_TELA_W && y1 > y0) {
    GfxRecorteAnt ant = gfx_recorte_dentro(x1, y0, NV_TELA_W - x1, y1 - y0);
    m6_sombra(capa, raio, f, alfa);
    gfx_recorte_voltar(ant);
  }
}

void m6_sombra(GfxRect capa, float raio, float f, float alfa) {
  // FQ7C7 / x4az4V: $flow00-shadow, offset 0,12 blur 28 em repouso e 0,18/40 no foco.
  float k = clamp01(f);
  unsigned c = NV_C_FLOW00_SHADOW;
  unsigned a = (unsigned)((float)(c & 255u) * alfa + 0.5f);
  gfx_sombra_caixa(capa, raio, 0.0f, lerp(12.0f, 18.0f, k), lerp(28.0f, 40.0f, k), c - (c & 255u) + a);
}

static void m6SombraSob(GfxRect capa, float raio, float f, float alfa, float alfaCartao) {
  float k = clamp01(f);
  unsigned c = NV_C_FLOW00_SHADOW;
  unsigned a = (unsigned)((float)(c & 255u) * alfa + 0.5f);
  gfx_sombra_caixa_sob(capa, raio, 0.0f, lerp(12.0f, 18.0f, k), lerp(28.0f, 40.0f, k),
                       c - (c & 255u) + a, alfaCartao);
}

GfxRect m6_capa(M6Estilo e, GfxRect r, float f) {
  const M6Medida *m = m6_medida(e);
  if (m->artH >= m->h - 0.5f) return r;
  float k = clamp01(f);
  float h = lerp(m->artH, m->fArtH, k) * (r.w / lerp(m->w, m->fw, k));
  GfxRect c = { r.x, r.y, r.w, h };
  return c;
}

// --- pecas comuns dos cartoes -------------------------------------------------
static float escalaDe(const M6Cartao *k) {
  const M6Medida *m = m6_medida(k->estilo);
  const float baseW = lerp(m->w, m->fw, clamp01(k->f));
  if (baseW <= 0.0f) return 1.0f;
  const float escala = k->r.w / baseW;
  return fabsf(escala - 1.0f) < 0.001f ? 1.0f : escala;
}

static void contorno(GfxRect r, float raio, float f, float a) {
  // Repouso: 1 px $glass-row-focus no Rico e $glass-divider nas capas; foco:
  // $glass-row-focus em todos (FQ7C7, sem aro $accent).
  anelTok(r, raio, NV_BORDER_FLOW00_HAIRLINE, f > 0.5f ? NV_C_GLASS_ROW_FOCUS : NV_C_GLASS_DIVIDER, a);
}

// O logo como o Pencil o mostra: a imagem com a cor dela. Marca ESCURA sobre
// arte escura (escuro = 1 e fundo escuro) vira a silhueta clara de sempre
// (tex_marca_escura), senao some; nas placas claras (pastas) e sempre a cor.
static void logoEm(GLuint tex, float asp, int escuro, GfxRect caixa, int esquerda, float a) {
  if (!tex || asp <= 0.0f || a <= 0.003f) return;
  float w = caixa.w, h = w / asp;
  if (h > caixa.h) { h = caixa.h; w = h * asp; }
  // Pencil "contain": centrado na caixa, inclusive no hero (y6BHN) e no Rico.
  (void)esquerda;
  float x = caixa.x + (caixa.w - w) * 0.5f;
  float y = caixa.y + (caixa.h - h) * 0.5f;
  if (escuro == 1) {
    gfx_tex_aspect_atual = 0.0f;
    gfx_rect((GfxRect){ x, y, w, h }, tex, GFX_MARCA, 0, 0, 0, 0.0f, 1, 1, 1, a);
  } else gfx_logo((GfxRect){ x, y, w, h }, tex, a);
}

static void tituloFallback(const char *titulo, float x, float y, float w, int linhas,
                           TxtEstilo e, float lead, float a) {
  if (!titulo || !titulo[0]) return;
  txt_bloco(e, titulo, canalI(NV_C_GLASS_FG, 24), canalI(NV_C_GLASS_FG, 16),
            canalI(NV_C_GLASS_FG, 8), x, y, w, lead, a, linhas);
}

static void kickerTop10(float x, float y, float a) {
  txt_tracking(TXT_M6_CAP_FORTE, i18n("TOP 10"), canalI(NV_C_GLASS_FG_88, 24),
               canalI(NV_C_GLASS_FG_88, 16), canalI(NV_C_GLASS_FG_88, 8), x, y, a,
               NV_TRACKING_FLOW00_KICKER);
}

static void barra(float x, float y, float w, float frac, int trilho, float a) {
  // CW: 4 px, trilho $glass-fg-32, preenchimento $glass-fg, $r-flow00-micro.
  if (trilho) corTok((GfxRect){ x, y, w, 4.0f }, NV_R_FLOW00_MICRO, NV_C_GLASS_FG_32, a);
  float p = clamp01(frac) * w;
  if (p < 4.0f) p = 4.0f;
  corTok((GfxRect){ x, y, p, 4.0f }, NV_R_FLOW00_MICRO, NV_C_GLASS_FG, a);
}

static void seloLargura(GfxRect cartao, float dir, float w, const char *txt, float a) {
  // Selo "restam" / "quando": 150x32 a 18 px do canto superior direito,
  // $flow00-media-label-scrim, $r-flow00-cw-badge; rotulo centrado.
  if (!txt || !txt[0]) return;
  GfxRect s = { cartao.x + cartao.w - dir - w, cartao.y + 18.0f, w, 32.0f };
  TxtLinha l = txtTokCorta(TXT_M6_CAP_FORTE, txt, NV_C_GLASS_FG, s.w - 16.0f);
  corTok(s, NV_R_FLOW00_CW_BADGE, NV_C_FLOW00_MEDIA_LABEL_SCRIM, a);
  txtEm(l, s.x + (s.w - (float)l.w) * 0.5f, s.y + (s.h - (float)l.h) * 0.5f, a);
}

static void selo(GfxRect cartao, float dir, const char *txt, float a) {
  seloLargura(cartao, dir, 150.0f, txt, a);
}
// Selo da ESTREIA do Continuar assistindo: o mesmo 150x32 quando o texto cabe
// ("Estreia 20 dez"). A data com ano ("Estreia 3 jan 2027") e as traducoes
// longas cresciam cortadas em reticencias; aqui o selo alarga para a esquerda
// pela medida real da fonte (a mesma que o corte usa), ate a margem `dir` do
// outro lado do cartao. So o que nem assim cabe e cortado.
static void seloEstreia(GfxRect cartao, float dir, const char *txt, float a) {
  if (!txt || !txt[0]) return;
  float w = (float)txt_largura(TXT_M6_CAP_FORTE, txt) + 16.0f;
  float teto = cartao.w - 2.0f * dir;
  if (w > teto) w = teto;
  if (w < 150.0f) w = 150.0f;
  seloLargura(cartao, dir, w, txt, a);
}

// "1h 26min left" / "18min left" (CvhTB: temporada/episodio desce para o subtitulo).
static void textoRestam(const CatItem *ci, char *out, size_t n) {
  int h = ci->restanteMin / 60, m = ci->restanteMin % 60;
  char resto[64];
  out[0] = 0;
  if (ci->restanteMin <= 0) return;
  resto[0] = 0;
  if (h && m) snprintf(resto, sizeof resto, i18n("%dh %dmin Restantes"), h, m);
  else if (h) snprintf(resto, sizeof resto, i18n("%dh Restantes"), h);
  else snprintf(resto, sizeof resto, i18n("%dmin Restantes"), m);
  // OcDC2/j1iCL: em serie o selo abre com "S1E1 ·" antes do tempo que falta.
  if (m6_dinamica() && !strcmp(ci->tipo, "series") && ci->temporada > 0 && ci->episodio > 0)
    snprintf(out, n, "S%dE%d \xc2\xb7 %s", ci->temporada, ci->episodio, resto);
  else snprintf(out, n, "%s", resto);
}

// --- os estilos ---------------------------------------------------------------
static void verTudo(const M6Cartao *k, float raio) {
  // seeall / seeall-rico: placa $glass-chip, seta 40, "See all" e a contagem.
  GfxRect r = k->r;
  float a = k->alfa;
  corTok(r, raio, NV_C_GLASS_CHIP, a);
  contorno(r, raio, k->f, a);
  TxtLinha l = txtTok(TXT_M6_LABEL, "Ver tudo", NV_C_GLASS_FG);
  char cont[64] = "";
  if (k->verTudoN > 0)
    snprintf(cont, sizeof cont, k->verTudoN == 1 ? i18n("%d título no catálogo")
                                                 : i18n("%d títulos no catálogo"), k->verTudoN);
  TxtLinha c = txtTok(TXT_M6_CAP, cont, NV_C_GLASS_FG_62);
  float bloco = 40.0f + 12.0f + (float)l.h + (cont[0] ? 12.0f + (float)c.h : 0.0f);
  float y = r.y + (r.h - bloco) * 0.5f;
  gfx_icone((GfxRect){ r.x + (r.w - 40.0f) * 0.5f, y, 40.0f, 40.0f }, "aj_arrow-right",
            canal(NV_C_GLASS_FG, 24), canal(NV_C_GLASS_FG, 16), canal(NV_C_GLASS_FG, 8), a);
  y += 52.0f;
  txtEm(l, r.x + (r.w - (float)l.w) * 0.5f, y, a);
  if (cont[0]) txtEm(c, r.x + (r.w - (float)c.w) * 0.5f, y + (float)l.h + 12.0f, a);
}

static void rico(const M6Cartao *k) {
  GfxRect r = k->r;
  float a = k->alfa, f = clamp01(k->f), s = escalaDe(k);
  float raio = NV_R_CONTAINER, x = r.x + 22.0f * s, tw = r.w - 44.0f * s;
  corTok(r, raio, NV_C_GLASS_TINTA, a);
  float artH = lerp(256.0f, 276.0f, f) * s;
  gfx_arte_cover((GfxRect){ r.x, r.y, r.w, artH }, k->arte, k->arteAsp, raio, 1, a);
  // Color Scrim: 0 vignette-open, 0,30 title-scrim, 0,42 glass-tinta, 1 glass-tinta.
  { float y0 = lerp(224.0f, 212.0f, f) * s, h = lerp(148.0f, 182.0f, f) * s;
    const float pos[4] = { 0.0f, 0.30f, 0.42f, 1.0f };
    const unsigned cor[4] = { NV_C_FLOW00_VIGNETTE_OPEN, NV_C_FLOW00_TITLE_SCRIM,
                              NV_C_GLASS_TINTA, NV_C_GLASS_TINTA };
    gfx_degrade((GfxRect){ r.x, r.y + y0, r.w, h }, raio, 0, 4, pos, cor); }
  const CatItem *ci = k->item;
  if (k->logo) {
    // Apoio do logo (marca fina ou clara): 0 vignette-open -> 1 scrim-65.
    float y0 = lerp(110.0f, 117.0f, f) * s, h = lerp(146.0f, 155.0f, f) * s;
    veu2((GfxRect){ r.x, r.y + y0, r.w, h }, 0.0f, 0.0f, NV_C_FLOW00_VIGNETTE_OPEN,
         1.0f, NV_C_FLOW00_HERO_SCRIM_65);
    logoEm(k->logo, k->logoAsp, k->logoEscuro,
           (GfxRect){ x, r.y + lerp(160.0f, 168.0f, f) * s, 148.0f * s, lerp(80.0f, 87.0f, f) * s }, 1, a);
  } else if (ci) {
    tituloFallback(ci->titulo, x, r.y + lerp(170.0f, 181.0f, f) * s, tw, 3, TXT_M6_TITULO, 34.0f * s, a);
  }
  if (ci) {
    TxtLinha meta = txtTokCorta(TXT_M6_META, ci->genero, NV_C_GLASS_FG, tw);
    txtEm(meta, x, r.y + lerp(274.0f, 288.0f, f) * s, a);
    TxtLinha sin = txtTokCorta(TXT_M6_CORPO, ci->sinopse, NV_C_GLASS_FG_66, tw);
    txtEm(sin, x, r.y + lerp(311.0f, 325.0f, f) * s, a);
  }
  contorno(r, raio, 1.0f, a);
}

static void poster(const M6Cartao *k, GfxRect capa) {
  float a = k->alfa;
  if (k->arte) gfx_arte_cover(capa, k->arte, k->arteAsp, NV_R_CARD, 0, a);
  else {
    corTok(capa, NV_R_CARD, NV_C_GLASS_TINTA, a);
    if (k->item && capa.h > 0.0f) {
      // Fallback de titulo em texto (veu do titulo do pôster).
      const float s = escalaDe(k);
      const float veuH = s == 1.0f ? 130.0f : fminf(130.0f * s, capa.h);
      const float tituloH = s == 1.0f ? 86.0f : fminf(86.0f * s, capa.h);
      veu2((GfxRect){ capa.x, capa.y + capa.h - veuH, capa.w, veuH }, NV_R_CARD,
           0.0f, NV_C_FLOW00_VIGNETTE_OPEN, 0.60f, NV_C_FLOW00_TITLE_SCRIM);
      GfxRecorteAnt ant;
      if (s != 1.0f) ant = gfx_recorte_dentro(capa.x, capa.y, capa.w, capa.h);
      tituloFallback(k->item->titulo, capa.x + 14.0f * s, capa.y + capa.h - tituloH,
                     capa.w - 28.0f * s, 3, TXT_M6_LABEL, 27.0f * s, a);
      if (s != 1.0f) gfx_recorte_voltar(ant);
    }
  }
  contorno(capa, NV_R_CARD, k->f, a);
}

static void iconePosterAusente(GfxRect box, float a) {
  gfx_icone(box, "aj_image",
            canal(NV_C_GLASS_FG_45, 24), canal(NV_C_GLASS_FG_45, 16), canal(NV_C_GLASS_FG_45, 8),
            canal(NV_C_GLASS_FG_45, 0) * a);
  for (int i = 0; i <= 14; i++) {
    float t = (float)i / 14.0f;
    float px = box.x + 3.0f + t * (box.w - 6.0f);
    float py = box.y + 3.0f + t * (box.h - 6.0f);
    corTok((GfxRect){ px - 2.4f, py - 2.4f, 4.8f, 4.8f }, NV_R_PILL, NV_C_GLASS_SOLID, a);
  }
  for (int i = 0; i <= 16; i++) {
    float t = (float)i / 16.0f;
    float px = box.x + 3.0f + t * (box.w - 6.0f);
    float py = box.y + 3.0f + t * (box.h - 6.0f);
    corTok((GfxRect){ px - 1.1f, py - 1.1f, 2.2f, 2.2f }, NV_R_PILL, NV_C_GLASS_FG_45, a);
  }
}

static void paisagem(const M6Cartao *k) {
  GfxRect r = k->r;
  float a = k->alfa, f = clamp01(k->f), raio = NV_R_CARD;
  float x = r.x + 18.0f, tw = r.w - 36.0f;
  if (k->arte) {
    gfx_arte_cover(r, k->arte, k->arteAsp, raio, 0, a);
  } else {
    corTok(r, raio, NV_C_GLASS_SOLID, a);
    if (k->estilo != M6_PROXIMOS) {
      float s = r.h / 236.0f;
      float iy = r.y + 53.5f * s;
      iconePosterAusente((GfxRect){ r.x + (r.w - 32.0f) * 0.5f, iy, 32.0f, 32.0f }, a);
      TxtLinha pu = txtTok(TXT_M6_CAP, i18n("Pôster desconhecido"), NV_C_GLASS_FG_62);
      txtEm(pu, r.x + (r.w - (float)pu.w) * 0.5f, iy + 32.0f + (float)NV_SP_IN_BADGE, a);
    }
  }
  veu2(r, raio, 0.34f, NV_C_FLOW00_VIGNETTE_OPEN, 1.0f, NV_C_FLOW00_TITLE_SCRIM);
  const CatItem *ci = k->item;
  if (ci) {
    if (k->estilo == M6_PROXIMOS) {
      selo(r, 18.0f, k->quando, a);
      TxtLinha t = txtTokCorta(TXT_M6_LABEL, ci->titulo, NV_C_GLASS_FG, tw);
      txtEm(t, x, r.y + r.h - lerp(82.0f, 82.0f, f), a);
      char ep[200] = "";
      if (ci->temporada > 0 && ci->episodio > 0) {
        char se[48];
        snprintf(se, sizeof se, i18n("%s T%dE%d"), "", ci->temporada, ci->episodio);
        snprintf(ep, sizeof ep, "%s%s%s", se + (se[0] == ' ' ? 1 : 0),
                 ci->nomeEpisodio[0] ? " \xc2\xb7 " : "", ci->nomeEpisodio);
      }
      TxtLinha e = txtTokCorta(TXT_M6_CAP, ep, NV_C_GLASS_FG_88, tw);
      txtEm(e, x, r.y + r.h - 46.0f, a);
    } else {
      if (k->quando && k->quando[0]) {
        seloEstreia(r, 18.0f, k->quando, a);   // CW: "Estreia 20 dez"
      } else {
        char rest[96];
        textoRestam(ci, rest, sizeof rest);
        selo(r, 18.0f, rest, a);
      }
      unsigned corTit = k->arte ? NV_C_GLASS_FG : NV_C_GLASS_FG_88;
      TxtLinha t = txtTokCorta(TXT_M6_LABEL, ci->titulo, corTit, tw);
      // Dinamica (OcDC2/j1iCL): o "S1E1 ·" ja mora no selo de tempo, entao a
      // linha "Season x · Episode y" embaixo do titulo nao se repete.
      if (ci->temporada > 0 && ci->episodio > 0 && !m6_dinamica()) {
        char tTemp[48], tEp[48], sub[112];
        snprintf(tTemp, sizeof tTemp, i18n("Temporada %d"), ci->temporada);
        snprintf(tEp, sizeof tEp, i18n("Episódio %d"), ci->episodio);
        snprintf(sub, sizeof sub, "%s \xc2\xb7 %s", tTemp, tEp);
        TxtLinha e = txtTokCorta(TXT_M6_CAP, sub, NV_C_GLASS_FG_88, tw);
        txtEm(t, x, r.y + r.h - 88.0f, a);
        txtEm(e, x, r.y + r.h - 57.0f, a);
      } else {
        txtEm(t, x, r.y + r.h - 60.0f, a);
      }
      if (ci->progresso > 0) barra(x, r.y + r.h - 14.0f, tw, ci->progresso / 100.0f, f > 0.5f, a);
    }
  }
  if (k->estilo == M6_PAISAGEM && !m6_dinamica() && f > 0.5f) {
    // Y84Hh/mEmTz: o aro do Continuar assistindo em foco e o $accent — na
    // Dinamica (OcDC2) o mesmo cartao fica com o filete $glass-row-focus.
    float ar, ag, ab;
    ajustes_acento(&ar, &ag, &ab);
    gfx_anel(r, raio / r.h, 2.0f, ar, ag, ab, a);
  } else contorno(r, raio, k->f, a);
}

static void top10(const M6Cartao *k) {
  GfxRect capa = m6_capa(M6_TOP10, k->r, k->f);
  poster(k, capa);
  // "N TOP 10" ABAIXO da capa (decisao do dono 29/11): 10 px abaixo, numero
  // $txt-title, kicker $txt-caption-strong com tracking.
  char n[16];
  snprintf(n, sizeof n, "%d", k->rank > 0 ? k->rank : 1);
  TxtLinha num = txtTok(TXT_M6_TITULO, n, NV_C_GLASS_FG);
  float y = capa.y + capa.h + 10.0f;
  txtEm(num, capa.x + 2.0f, y + 3.0f, k->alfa);
  kickerTop10(capa.x + 2.0f + (float)num.w + 10.0f, y + 10.5f, k->alfa);
}

static void empilhado(const M6Cartao *k) {
  GfxRect r = k->r;
  float a = k->alfa, f = clamp01(k->f), s = escalaDe(k);
  float raio = NV_R_CONTAINER;
  corTok(r, raio, NV_C_GLASS_TINTA, a);
  float pw = lerp(150.0f, 159.0f, f) * s, ph = lerp(225.0f, 239.0f, f) * s;
  float py = r.y + lerp(18.0f, 19.0f, f) * s;
  float px[3] = { lerp(18.0f, 19.0f, f) * s, lerp(102.0f, 108.0f, f) * s, lerp(186.0f, 197.0f, f) * s };
  int vagas = k->rankFim >= k->rank ? k->rankFim - k->rank + 1 : 1;
  if (vagas > 3) vagas = 3;
  for (int i = vagas - 1; i >= 0; i--) {
    GfxRect p = { r.x + px[i], py, pw, ph };
    gfx_sombra_caixa_sob(p, NV_R_CARD, -6.0f, 0.0f, 18.0f, NV_C_FLOW00_SHADOW, a);
    if (k->pilha[i]) gfx_arte_cover(p, k->pilha[i], k->pilhaAsp[i], NV_R_CARD, 0, a);
    else corTok(p, NV_R_CARD, NV_C_GLASS_SOLID, a);
    anelTok(p, NV_R_CARD, NV_BORDER_FLOW00_HAIRLINE, NV_C_GLASS_DIVIDER, a);
  }
  char faixa[24];
  if (k->rankFim > k->rank) snprintf(faixa, sizeof faixa, "%d\xe2\x80\x93%d", k->rank, k->rankFim);
  else snprintf(faixa, sizeof faixa, "%d", k->rank);
  TxtLinha num = txtTok(TXT_M6_TITULO, faixa, NV_C_GLASS_FG);
  float kw = (float)txt_largura(TXT_M6_CAP_FORTE, i18n("TOP 10")) + 5.0f * NV_TRACKING_FLOW00_KICKER;
  float pilH = lerp(40.0f, 42.0f, f) * s;
  if (s != 1.0f) pilH = fmaxf(pilH, (float)num.h + 8.0f);
  GfxRect pil = { r.x + px[0], r.y + lerp(258.0f, 273.0f, f) * s,
                  14.0f + (float)num.w + 10.0f + kw + 14.0f, pilH };
  corTok(pil, NV_R_PILL, NV_C_GLASS_SEG_ON, a);
  txtEm(num, pil.x + 14.0f, pil.y + (pil.h - (float)num.h) * 0.5f, a);
  kickerTop10(pil.x + 14.0f + (float)num.w + 10.0f, pil.y + (pil.h - 19.0f) * 0.5f, a);
  contorno(r, raio, k->f, a);
}

static void diretor(const M6Cartao *k) {
  GfxRect r = k->r;
  float a = k->alfa, raio = NV_R_CARD;
  if (k->arte) gfx_arte_cover(r, k->arte, k->arteAsp, raio, 0, a);
  else corTok(r, raio, NV_C_GLASS_SOLID, a);
  veu2(r, raio, 0.55f, NV_C_FLOW00_VIGNETTE_OPEN, 1.0f, NV_C_FLOW00_TITLE_SCRIM);
  const char *nome = k->nome ? k->nome : k->item ? k->item->titulo : NULL;
  TxtLinha n = txtTokCorta(TXT_M6_CAP_FORTE, nome, NV_C_GLASS_FG, r.w - 24.0f);
  txtEm(n, r.x + 12.0f, r.y + r.h - 40.0f, a);
  contorno(r, raio, k->f, a);
}

static void pasta(const M6Cartao *k, int redonda) {
  GfxRect r = k->r;
  float a = k->alfa, raio = redonda ? NV_R_PILL : NV_R_CARD;
  if (redonda && k->item) {
    if (k->arte) gfx_arte_cover(r, k->arte, k->arteAsp, raio, 0, a);
    else corTok(r, raio, NV_C_GLASS_TINTA, a);
    contorno(r, raio, k->f, a);
    return;
  }
  corTok(r, raio, NV_C_GLASS_FG_88, a);
  if (k->logo || k->arte) {
    GLuint t = k->logo ? k->logo : k->arte;
    float asp = k->logo ? k->logoAsp : k->arteAsp;
    // m1XN3K: logo em 20%,35% / 60%x30% no disco; Studios em 19%,27,5% / 62%x45%.
    GfxRect c = redonda ? (GfxRect){ r.x + r.w * 0.20f, r.y + r.h * 0.35f, r.w * 0.60f, r.h * 0.30f }
                        : (GfxRect){ r.x + r.w * 0.19f, r.y + r.h * 0.275f, r.w * 0.62f, r.h * 0.45f };
    if (k->logo) logoEm(t, asp, 2, c, 0, a);   // placa clara: a cor do logo
    else gfx_arte_cover(c, t, asp, 0.0f, 0, a);
  } else if (k->nome) {
    TxtLinha n = txtTokCorta(TXT_M6_LABEL, k->nome, NV_C_GLASS_BG, r.w - 32.0f);
    txtEm(n, r.x + (r.w - (float)n.w) * 0.5f, r.y + (r.h - (float)n.h) * 0.5f, a);
  }
  contorno(r, raio, k->f, a);
}

static void paisLogo(const M6Cartao *k, int medio) {
  GfxRect r = k->r;
  float a = k->alfa, f = clamp01(k->f), raio = NV_R_CARD, s = escalaDe(k);
  gfx_arte_cover(r, k->arte, k->arteAsp, raio, 0, a);
  if (!k->arte) corTok(r, raio, NV_C_GLASS_TINTA, a);
  veu2(r, raio, 0.35f, NV_C_FLOW00_VIGNETTE_OPEN, 1.0f, NV_C_FLOW00_TITLE_SCRIM);
  const CatItem *ci = k->item;
  float x = r.x + (medio ? lerp(24.0f, 25.0f, f) : lerp(18.0f, 19.0f, f)) * s;
  float tw = r.w - (x - r.x) * 2.0f;
  if (k->logo) {
    GfxRect c = medio ? (GfxRect){ x, r.y + lerp(162.0f, 172.0f, f) * s,
                                 lerp(202.0f, 214.0f, f) * s, lerp(54.0f, 57.0f, f) * s }
                      : (GfxRect){ x, r.y + lerp(121.0f, 129.0f, f) * s,
                                 lerp(151.0f, 160.0f, f) * s, lerp(41.0f, 43.0f, f) * s };
    logoEm(k->logo, k->logoAsp, k->logoEscuro, c, 1, a);
  } else if (ci) {
    if (medio) {
      TxtLinha t = txtTokCorta(TXT_M6_LABEL, ci->titulo, NV_C_GLASS_FG, tw - 24.0f * s);
      txtEm(t, x, r.y + lerp(173.0f, 183.0f, f) * s, a);
    } else tituloFallback(ci->titulo, x, r.y + lerp(129.0f, 138.0f, f) * s,
                          tw - 36.0f * s, 2, TXT_M6_LABEL, 27.0f * s, a);
  }
  if (medio && ci) {
    char meta[200];
    snprintf(meta, sizeof meta, "%s%s%s", ci->genero, ci->meta[0] ? " \xc2\xb7 " : "", ci->meta);
    TxtLinha m = txtTokCorta(TXT_M6_CAP, meta, NV_C_GLASS_FG_88, tw);
    txtEm(m, x, r.y + lerp(230.0f, 243.0f, f) * s, a);
  }
  contorno(r, raio, k->f, a);
}

static void linha(const M6Cartao *k) {
  GfxRect capa = m6_capa(M6_LINHA, k->r, k->f);
  float f = clamp01(k->f), a = k->alfa, s = escalaDe(k);
  poster(k, capa);
  // Marco no eixo (y 960 na tela): 12x12; $glass-fg-45 em repouso, $glass-fg no foco.
  float cx = k->r.x + k->r.w * 0.5f;
  float my = k->r.y + lerp(340.0f, 348.0f, f) * s;
  GfxRect marco = { cx - 6.0f * s, my, 12.0f * s, 12.0f * s };
  corTok(marco, NV_R_PILL, f > 0.5f ? NV_C_GLASS_FG : NV_C_GLASS_FG_45, a);
  if (k->ano <= 0) return;
  char ano[8];
  snprintf(ano, sizeof ano, "%d", k->ano);
  if (f > 0.5f) {
    // Ano em foco: pilula 72x32 $glass-seg-on.
    TxtLinha l = txtTok(TXT_M6_CAP_FORTE, ano, NV_C_GLASS_FG);
    float pw = s == 1.0f ? 72.0f : fmaxf(72.0f * s, (float)l.w);
    float ph = s == 1.0f ? 32.0f : fmaxf(32.0f * s, (float)l.h);
    GfxRect p = { cx - pw * 0.5f, s == 1.0f ? k->r.y + 368.0f : my + 20.0f, pw, ph };
    corTok(p, NV_R_PILL, NV_C_GLASS_SEG_ON, a);
    txtEm(l, cx - (float)l.w * 0.5f, p.y + (p.h - (float)l.h) * 0.5f, a);
  } else if (k->anoRotulo) {
    TxtLinha l = txtTok(TXT_M6_CAP_FORTE, ano, NV_C_GLASS_FG_62);
    txtEm(l, cx - (float)l.w * 0.5f, s == 1.0f ? k->r.y + 360.0f : my + 20.0f, a);
  }
}

void m6_linha_eixo(float yCartoes, float alfa) {
  m6_linha_eixo_escala(yCartoes, 1.0f, alfa);
}

void m6_linha_eixo_escala(float yCartoes, float escala, float alfa) {
  corTok((GfxRect){ 0, yCartoes + 345.0f * escala, NV_TELA_W, 2.0f }, 0.0f, NV_C_GLASS_FG_32, alfa);
}

static void q43(const M6Cartao *k) {
  GfxRect r = k->r;
  float a = k->alfa, f = clamp01(k->f), raio = NV_R_CONTAINER, s = escalaDe(k);
  float x = r.x + lerp(32.0f, 34.0f, f) * s, tw = r.w - (x - r.x) * 2.0f;
  gfx_arte_cover(r, k->arte, k->arteAsp, raio, 0, a);
  if (!k->arte) corTok(r, raio, NV_C_GLASS_TINTA, a);
  veu2(r, raio, 0.30f, NV_C_FLOW00_VIGNETTE_OPEN, 1.0f, NV_C_FLOW00_TITLE_SCRIM);
  const CatItem *ci = k->item;
  if (k->estilo == M6_PAIS_L) {
    if (k->logo)
      logoEm(k->logo, k->logoAsp, k->logoEscuro,
             (GfxRect){ x, r.y + r.h - 128.0f * s, 250.0f * s, 62.0f * s }, 1, a);
    else if (ci) {
      TxtLinha t = txtTokCorta(TXT_M6_TITULO, ci->titulo, NV_C_GLASS_FG, tw);
      txtEm(t, x, r.y + r.h - 94.0f * s, a);
    }
    if (ci) {
      char meta[200];
      snprintf(meta, sizeof meta, "%s%s%s", ci->genero, ci->meta[0] ? " \xc2\xb7 " : "", ci->meta);
      txtEm(txtTokCorta(TXT_M6_LABEL, meta, NV_C_GLASS_FG_88, tw), x, r.y + r.h - 50.0f * s, a);
    }
    contorno(r, raio, k->f, a);
    return;
  }
  if (k->logo)
    logoEm(k->logo, k->logoAsp, k->logoEscuro,
           (GfxRect){ x, r.y + lerp(243.0f, 257.0f, f) * s,
                      lerp(243.0f, 257.0f, f) * s, lerp(65.0f, 69.0f, f) * s }, 1, a);
  else if (ci) {
    TxtLinha t = txtTokCorta(TXT_M6_TITULO, ci->titulo, NV_C_GLASS_FG, tw);
    txtEm(t, x, r.y + lerp(274.0f, 292.0f, f) * s, a);
  }
  if (ci) {
    char meta[200];
    snprintf(meta, sizeof meta, "%s%s%s", ci->genero, ci->meta[0] ? " \xc2\xb7 " : "", ci->meta);
    txtEm(txtTokCorta(TXT_M6_LABEL, meta, NV_C_GLASS_FG, tw), x, r.y + lerp(324.0f, 343.0f, f) * s, a);
    txtEm(txtTokCorta(TXT_M6_CORPO, ci->sinopse, NV_C_GLASS_FG_66, tw), x, r.y + lerp(356.0f, 378.0f, f) * s, a);
  }
  contorno(r, raio, k->f, a);
}

static void pgp(const M6Cartao *k) {
  GfxRect r = k->r;
  float a = k->alfa, f = clamp01(k->f), raio = NV_R_CONTAINER, s = escalaDe(k);
  float x = r.x + lerp(19.0f, 21.0f, f) * s, tw = r.w - (x - r.x) * 2.0f;
  gfx_arte_cover(r, k->arte, k->arteAsp, raio, 0, a);
  if (!k->arte) corTok(r, raio, NV_C_GLASS_TINTA, a);
  // A ficha mora na BASE do cartao, proporcional a altura — medidas fixas em
  // px punham o texto por cima do logo da arte nos tamanhos M e G (Jlrpo/
  // H6mAd). Veu em tres paradas: abre cedo e chega a tinta quase solida onde
  // o texto fica, como na prancha do catalogo.
  { float y0 = r.h - 236.0f * s;
    const float pos[3] = { 0.0f, 0.45f, 1.0f };
    const unsigned cor[3] = { NV_C_FLOW00_VIGNETTE_OPEN, NV_C_GLASS_TINTA, NV_C_GLASS_TINTA };
    gfx_degrade((GfxRect){ r.x, r.y + y0, r.w, 236.0f * s }, raio, 0, 3, pos, cor); }
  const CatItem *ci = k->item;
  if (ci) {
    // saEGY: "Movie · Sci-fi · 2024" — genero e ano, a meta em uma linha; a
    // serie fica so com o genero ("Series · Sci-fi").
    char meta[200];
    int ano = strcmp(ci->tipo, "series") ? nv_ano_meta(ci->meta) : 0;
    if (ano > 0) snprintf(meta, sizeof meta, "%s \xc2\xb7 %d", ci->genero, ano);
    else snprintf(meta, sizeof meta, "%s", ci->genero);
    int linhas = (k->estilo == M6_PG_G) ? 3 : (k->estilo == M6_PG_P ? 1 : 2);
    float lead = NV_TXT_BODY_SIZE * NV_LEADING_FLOW00_COPY * s;
    float ySin = r.y + r.h - (34.0f + (float)linhas * 27.0f) * s;
    float yMeta = ySin - 32.0f * s;
    txtEm(txtTokCorta(TXT_M6_LABEL, meta, NV_C_GLASS_FG, tw), x, yMeta, a);
    GfxRecorteAnt ant;
    if (s != 1.0f) ant = gfx_recorte_dentro(r.x, r.y, r.w, r.h);
    txt_bloco(TXT_M6_CORPO, ci->sinopse, canalI(NV_C_GLASS_FG_66, 24), canalI(NV_C_GLASS_FG_66, 16),
              canalI(NV_C_GLASS_FG_66, 8), x, ySin, tw, lead, a, linhas);
    if (s != 1.0f) gfx_recorte_voltar(ant);
  }
  contorno(r, raio, k->f, a);
}

static void retomar(const M6Cartao *k) {
  GfxRect r = k->r;
  float a = k->alfa, f = clamp01(k->f), raio = NV_R_CARD, s = escalaDe(k);
  corTok(r, raio, NV_C_GLASS_TINTA, a);
  float aw = r.h * 16.0f / 9.0f;
  if (k->arte) {
    // A arte 16:9 a esquerda, com os cantos do cartao so desse lado: o resto
    // da faixa e a tinta. O recorte faz o papel do clip do frame.
    GfxRecorteAnt ant = gfx_recorte_dentro(r.x, r.y, aw, r.h);
    gfx_arte_cover((GfxRect){ r.x, r.y, aw + raio * 2.0f, r.h }, k->arte, k->arteAsp, raio, 0, a);
    gfx_recorte_voltar(ant);
  }
  const CatItem *ci = k->item;
  float x = r.x + aw + lerp(23.0f, 24.0f, f) * s, tw = r.x + r.w - 24.0f * s - x;
  txt_tracking(TXT_M6_CAP_FORTE, i18n("RETOMAR AGORA"), canalI(NV_C_GLASS_FG_66, 24),
               canalI(NV_C_GLASS_FG_66, 16), canalI(NV_C_GLASS_FG_66, 8), x, r.y + lerp(28.0f, 30.0f, f) * s, a,
               NV_TRACKING_FLOW00_KICKER);
  if (ci) {
    txtEm(txtTokCorta(TXT_M6_TITULO, ci->titulo, NV_C_GLASS_FG, tw), x, r.y + lerp(54.0f, 57.0f, f) * s, a);
    char rest[96];
    textoRestam(ci, rest, sizeof rest);
    txtEm(txtTokCorta(TXT_M6_CAP, rest, NV_C_GLASS_FG_88, tw), x, r.y + lerp(96.0f, 102.0f, f) * s, a);
    if (ci->progresso > 0) barra(x, r.y + lerp(139.0f, 147.0f, f) * s, tw, ci->progresso / 100.0f, 1, a);
  }
  contorno(r, raio, k->f, a);
}

// HERÓI (n3qP7Z/PCpa1, catálogo rSH1B): a faixa larga é o cartão inteiro —
// arte cover por trás e, no lado esquerdo, a ficha sobre o véu de leitura:
// o logo grande (ou o título espaçado), a meta em uma linha e a sinopse.
static void heroi(const M6Cartao *k) {
  GfxRect r = k->r;
  float a = k->alfa, f = clamp01(k->f), s = escalaDe(k);
  float raio = NV_R_CONTAINER;
  gfx_arte_cover(r, k->arte, k->arteAsp, raio, 0, a);
  if (!k->arte) corTok(r, raio, NV_C_GLASS_TINTA, a);
  // Véu lateral de leitura: 0 scrim-95 -> 0,45 scrim-65 -> 1 vignette-open.
  { const float pos[3] = { 0.0f, 0.45f, 1.0f };
    const unsigned cor[3] = { NV_C_FLOW00_HERO_SCRIM_95, NV_C_FLOW00_HERO_SCRIM_65,
                              NV_C_FLOW00_VIGNETTE_OPEN };
    gfx_degrade((GfxRect){ r.x, r.y, r.w * 0.62f, r.h }, raio, 1, 3, pos, cor); }
  // Véu base, como no hero fixo (a arte emenda com o fundo).
  veu2((GfxRect){ r.x, r.y + r.h * 0.5f, r.w, r.h * 0.5f }, raio, 0.0f,
       NV_C_FLOW00_VIGNETTE_OPEN, 1.0f, NV_C_FLOW00_TITLE_SCRIM);
  const CatItem *ci = k->item;
  float pad = lerp(48.0f, 52.0f, f) * s, x = r.x + pad;
  float tw = fminf(700.0f * s, r.w * 0.5f);
  if (!ci) { contorno(r, raio, k->f, a); return; }
  float yBase = r.y + r.h - lerp(40.0f, 42.0f, f) * s;
  TxtLinha sin = txtTokCorta(TXT_M6_CORPO, ci->sinopse, NV_C_GLASS_FG_88, tw);
  if (sin.tex) { yBase -= (float)sin.h; txtEm(sin, x, yBase, a); }
  yBase -= 14.0f * s;
  { char meta[200];
    snprintf(meta, sizeof meta, "%s%s%s", ci->genero, ci->meta[0] ? " \xc2\xb7 " : "", ci->meta);
    TxtLinha m = txtTokCorta(TXT_M6_META, meta, NV_C_GLASS_FG, tw);
    if (m.tex) { yBase -= (float)m.h; txtEm(m, x, yBase, a); } }
  yBase -= 22.0f * s;
  if (k->logo) {
    float lh = fminf(96.0f, r.h * 0.26f) * s, lw = lh * k->logoAsp;
    float maxW = fminf(620.0f * s, tw);
    if (lw > maxW) { lw = maxW; lh = lw / k->logoAsp; }
    logoEm(k->logo, k->logoAsp, k->logoEscuro,
           (GfxRect){ x, yBase - lh, lw, lh }, 1, a);
  } else {
    // N3qP7Z sem marca: o título em texto espaçado, como no painel da Palco.
    TxtLinha t = txt_linha_corta(TXT_M6_TITULO, ci->titulo,
                                 canalI(NV_C_GLASS_FG, 24), canalI(NV_C_GLASS_FG, 16),
                                 canalI(NV_C_GLASS_FG, 8), canalI(NV_C_GLASS_FG, 0), tw);
    if (t.tex) txt_desenhar_alpha(t, x, yBase - (float)t.h, a);
  }
  contorno(r, raio, k->f, a);
}

// HERÓI DIVIDIDO (RGHxg/YxjSt): o painel da ficha do título em foco, à
// esquerda da fila de pôsteres — a arte em cover, o logo, a meta e a sinopse,
// exatamente o miolo do Herói. `idx` é o item sob o foco da fileira.
void m6_dividido_painel(GfxRect p, const CatItem *ci, GLuint arte, float arteAsp,
                        GLuint logo, float logoAsp, int logoEscuro, float alfa) {
  if (alfa <= 0.003f || p.w <= 0.0f) return;
  float raio = NV_R_CONTAINER, a = alfa;
  gfx_arte_cover(p, arte, arteAsp, raio, 0, a);
  if (!arte) corTok(p, raio, NV_C_GLASS_TINTA, a);
  { const float pos[3] = { 0.0f, 0.45f, 1.0f };
    const unsigned cor[3] = { NV_C_FLOW00_HERO_SCRIM_95, NV_C_FLOW00_HERO_SCRIM_65,
                              NV_C_FLOW00_VIGNETTE_OPEN };
    gfx_degrade((GfxRect){ p.x, p.y, p.w * 0.80f, p.h }, raio, 1, 3, pos, cor); }
  veu2((GfxRect){ p.x, p.y + p.h * 0.5f, p.w, p.h * 0.5f }, raio, 0.0f,
       NV_C_FLOW00_VIGNETTE_OPEN, 1.0f, NV_C_FLOW00_TITLE_SCRIM);
  if (!ci) { contorno(p, raio, 1.0f, a); return; }
  float pad = 40.0f, x = p.x + pad;
  float tw = p.w - pad * 2.0f;
  float yBase = p.y + p.h - 30.0f;
  TxtLinha sin = txtTokCorta(TXT_M6_CORPO, ci->sinopse, NV_C_GLASS_FG_88, tw);
  if (sin.tex) { yBase -= (float)sin.h; txtEm(sin, x, yBase, a); }
  yBase -= 12.0f;
  { char meta[200];
    snprintf(meta, sizeof meta, "%s%s%s", ci->genero, ci->meta[0] ? " \xc2\xb7 " : "", ci->meta);
    TxtLinha m = txtTokCorta(TXT_M6_META, meta, NV_C_GLASS_FG, tw);
    if (m.tex) { yBase -= (float)m.h; txtEm(m, x, yBase, a); } }
  yBase -= 18.0f;
  if (logo) {
    float lh = fminf(84.0f, p.h * 0.24f), lw = lh * logoAsp;
    float maxW = fminf(560.0f, tw);
    if (lw > maxW) { lw = maxW; lh = lw / logoAsp; }
    logoEm(logo, logoAsp, logoEscuro, (GfxRect){ x, yBase - lh, lw, lh }, 1, a);
  } else {
    TxtLinha t = txt_linha_corta(TXT_M6_TITULO, ci->titulo,
                                 canalI(NV_C_GLASS_FG, 24), canalI(NV_C_GLASS_FG, 16),
                                 canalI(NV_C_GLASS_FG, 8), canalI(NV_C_GLASS_FG, 0), tw);
    if (t.tex) txt_desenhar_alpha(t, x, yBase - (float)t.h, a);
  }
  contorno(p, raio, 1.0f, a);
}

void m6_cartao(const M6Cartao *k) {
  if (!k || k->alfa <= 0.003f) return;
  const M6Medida *m = m6_medida(k->estilo);
  GfxRect capa = m6_capa(k->estilo, k->r, k->f);
  // Sombra antes do cartao, presa a capa (o rotulo de baixo nao tem sombra).
  const float raioCapa = m->raio >= NV_R_PILL ? capa.h * 0.5f : m->raio;
  if (k->verTudo) {
    float rv = m->raio >= NV_R_PILL ? NV_R_CARD : m->raio;
    sombraFora(k->r, rv, k->f, k->alfa);
    verTudo(k, rv);
    return;
  }
  if (k->trailer <= 0.004f && k->estilo != M6_PASTA && (k->estilo != M6_REDONDO || k->item != NULL))
    m6SombraSob(capa, raioCapa, k->f, k->alfa, k->alfa);
  else
    m6_sombra(capa, raioCapa, k->f, k->alfa);
  // TRAILER NO CARTAO: o furo na capa depois da sombra e antes da arte, que
  // sai com 1 - trailer por cima do video, como no cartao de sempre. Com o
  // quadro encaixado (.tpk), o resto da capa fica preto.
  const float og = gfx_opacidade_grupo;
  if (k->trailer > 0.004f && capa.h > 0.0f && k->video.w > 0.0f && k->video.h > 0.0f) {
    const float rn = fminf(raioCapa / capa.h, 0.5f);
    const GfxRect v = k->video;
    if (v.x != capa.x || v.y != capa.y || v.w != capa.w || v.h != capa.h) {
      gfx_cor(capa, rn, 0.0f, 0.0f, 0.0f, 1.0f);
      gfx_furo(v);
    } else gfx_furo_raio(capa, rn);
    gfx_opacidade_grupo = og * (1.0f - k->trailer);
  }
  switch (k->estilo) {
    case M6_RICO: rico(k); break;
    case M6_POSTER: poster(k, capa); break;
    case M6_PAISAGEM: case M6_PROXIMOS: paisagem(k); break;
    case M6_TOP10: top10(k); break;
    case M6_EMPILHADO: empilhado(k); break;
    case M6_DIRETOR: diretor(k); break;
    case M6_PASTA: pasta(k, 0); break;
    case M6_REDONDO: pasta(k, 1); break;
    case M6_PAIS_M: paisLogo(k, 1); break;
    case M6_PAIS_P: paisLogo(k, 0); break;
    case M6_LINHA: linha(k); break;
    case M6_Q43_P: case M6_Q43_M: case M6_Q43_G: q43(k); break;
    case M6_PG_P: case M6_PG_M: case M6_PG_G: pgp(k); break;
    case M6_PAIS_L: case M6_DESTAQUE: q43(k); break;
    case M6_RETOMAR: retomar(k); break;
    case M6_HEROI: heroi(k); break;
    case M6_DIVIDIDO: poster(k, capa); break;
    default: poster(k, capa); break;
  }
  gfx_opacidade_grupo = og;
}

// --- aviso de fim -------------------------------------------------------------
// A altura de layout: o icone (1,5 + 22) ou a linha 1 centrada nos 25 px dele,
// e o caminho 36 px abaixo com a caixa medida. O piso M6_AVISO_H e a medida
// nominal do Pencil (Lq3po), para quando nao ha o que medir.
static float avisoAltura(TxtLinha l, const TxtLinha *c) {
  float h = fmaxf(1.5f + 22.0f, (25.0f - (float)l.h) * 0.5f + (float)l.h);
  if (c) h = fmaxf(h, 36.0f + (float)c->h);
  return fmaxf(h, M6_AVISO_H);
}
// A base DESENHADA com o aviso em yTopo: a altura de layout e cada linha onde
// o texto de fato cai (baseTxt). Em 720p o caminho em yTopo + 36 encaixa ate
// 0,75 abaixo: com a base de layout em 1032, o texto ia a 1032,5.
static float avisoBase(float yTopo, TxtLinha l, const TxtLinha *c) {
  float b = fmaxf(yTopo + avisoAltura(l, c), baseTxt(l, yTopo + (25.0f - (float)l.h) * 0.5f));
  if (c) b = fmaxf(b, baseTxt(*c, yTopo + 36.0f));
  return b;
}

// O aviso se desenha com a escala ativa 1 (camada 1:1 do M6), mas quem pede a
// medida e o passo da rolagem (m6SobeFim), que roda com a escala da interface
// ativa. La a camada reduzida do texto arredonda a caixa de outro jeito (o
// caminho 16/500 media 26 em vez de 20) e a pilha subia 7 px em vez de 1.
// Mede (e encaixa) onde o aviso se desenha e devolve a escala de quem chamou.
static float avisoMedir(float yTopo, const char *linha1, const char *linha2, int base) {
  float esc = gfx_escala();
  gfx_escala_sair(1.0f);
  TxtLinha l = txtTok(TXT_M6_CORPO, linha1, NV_C_GLASS_FG_55), c = { 0 };
  if (linha2) c = txtTok(TXT_M6_CAP, linha2, NV_C_GLASS_FG_55);
  float v = base ? avisoBase(yTopo, l, linha2 ? &c : NULL) : avisoAltura(l, linha2 ? &c : NULL);
  gfx_escala_sair(esc);
  return v;
}

float m6_aviso_altura(const char *linha1, const char *linha2) {
  return linha1 ? avisoMedir(0.0f, linha1, linha2, 0) : M6_AVISO_H;
}

float m6_aviso_base(float yTopo, const char *linha1, const char *linha2) {
  return linha1 ? avisoMedir(yTopo, linha1, linha2, 1) : yTopo + M6_AVISO_H;
}

void m6_aviso_fim(float yTopo, const char *linha1, const char *linha2, float alfa) {
  // Lq3po/heO2O: icone 22 + 12 + texto 21/400 $glass-fg-55, centrados; o
  // caminho 16/500 $glass-fg-55 36 px abaixo, terminando em y 1032. As linhas
  // sao medidas antes de desenhar: num quadro em que a base desenhada passaria
  // da margem segura (sem folga), ele nao se desenha.
  if (!linha1 || alfa <= 0.003f) return;
  TxtLinha l = txtTok(TXT_M6_CORPO, linha1, NV_C_GLASS_FG_55);
  TxtLinha c = { 0 };
  if (linha2) c = txtTok(TXT_M6_CAP, linha2, NV_C_GLASS_FG_55);
  if (avisoBase(yTopo, l, linha2 ? &c : NULL) > M6_SEGURO_Y + M6_MARGEM_EPS) return;
  float w = 22.0f + 12.0f + (float)l.w, x = (NV_TELA_W - w) * 0.5f;
  gfx_icone((GfxRect){ x, yTopo + 1.5f, 22.0f, 22.0f }, "aj_layout-list",
            canal(NV_C_GLASS_FG_55, 24), canal(NV_C_GLASS_FG_55, 16), canal(NV_C_GLASS_FG_55, 8),
            canal(NV_C_GLASS_FG_55, 0) * alfa);
  txtEm(l, x + 34.0f, yTopo + (25.0f - (float)l.h) * 0.5f, alfa);
  if (linha2) txtEm(c, (NV_TELA_W - (float)c.w) * 0.5f, yTopo + 36.0f, alfa);
}

void m6_aviso_saida(const char *texto, float alfa) {
  if (!texto || !texto[0] || alfa <= 0.003f) return;
  float esc = gfx_escala();
  gfx_escala_sair(1.0f);
  TxtLinha t = txtTok(TXT_M6_CORPO, texto, NV_C_TEXT_PRIMARY);
  float w = (float)t.w + 56.0f, h = 56.0f;
  float y = M6_SEGURO_Y - h - 16.0f;
  GfxRect caixa = { (NV_TELA_W - w) * 0.5f, y, w, h };
  if (ajustes_vidro()) {
    sombraFora(caixa, h * 0.5f, 1.0f, alfa);
    gfx_vidro_folha(caixa, 0.5f, alfa);
    corTok(caixa, NV_R_PILL, NV_C_GLASS_ISLAND, alfa);
    anelTok(caixa, NV_R_PILL, NV_BORDER_FLOW00_HAIRLINE, NV_C_GLASS_ROW_FOCUS, alfa);
  } else {
    m6_sombra(caixa, h * 0.5f, 1.0f, alfa);
    corTok(caixa, NV_R_PILL, NV_C_ISLAND_SOLID_FILL_MODAL, alfa);
    anelTok(caixa, NV_R_PILL, NV_BORDER_FLOW00_HAIRLINE, NV_C_ISLAND_SOLID_STROKE, alfa);
  }
  float ty = caberEmBase(t, caixa.y + (caixa.h - (float)t.h) * 0.5f, M6_SEGURO_Y, 8.0f);
  txtEm(t, caixa.x + 28.0f, ty, alfa);
  gfx_escala_sair(esc);
}

static void seloImdbHero(float x, float y, int nota10, float a) {
  TxtLinha lb = txtTok(TXT_M6_CAP_FORTE, "IMDb", NV_C_GLASS_BG);
  GfxRect b = { x, y, (float)lb.w + 16.0f, 23.0f };
  corTok(b, NV_R_BADGE, NV_C_STATUS_YELLOW, a);
  txtEm(lb, b.x + 8.0f, b.y + (b.h - (float)lb.h) * 0.5f, a);
  char nota[16];
  snprintf(nota, sizeof nota, "%d.%d", nota10 / 10, nota10 % 10);
  TxtLinha ln = txtTok(TXT_M6_CAP_FORTE, nota, NV_C_GLASS_FG_88);
  txtEm(ln, b.x + b.w + 8.0f, b.y + (b.h - (float)ln.h) * 0.5f, a);
}

// --- hero fixo ----------------------------------------------------------------
static float m6HeroBotaoLargura(const char *rot, float h, int iconePlay) {
  float s = h / NV_DETW2_BTN_H;
  float iw = iconePlay ? NV_DETW2_BTN_ICONE_W * s : 0.0f;
  float gi = iconePlay ? NV_DETW2_BTN_GAPI * s : 0.0f;
  TxtLinha lb = txt_linha(TXT_DET_BOTAO, rot, 245, 245, 245, 255);
  return (float)lb.w + NV_DETW2_BTN_PADX * 2.0f + iw + gi;
}
static void m6HeroBotaoDesenhar(GfxRect bt, const char *rot, int foco, float a, int iconePlay) {
  unsigned tinta = GFX_CINZA_RGB(245);
  float s = bt.h / NV_DETW2_BTN_H;
  float iw = iconePlay ? NV_DETW2_BTN_ICONE_W * s : 0.0f;
  float ih = iconePlay ? NV_DETW2_BTN_ICONE_H * s : 0.0f;
  float gi = iconePlay ? NV_DETW2_BTN_GAPI * s : 0.0f;
  TxtLinha lb;
  float x;
  if (foco) tinta = botao_superficie_rgb(bt, 1.0f, a);
  else gfx_vidro_folha(bt, 0.5f, a);
  lb = txt_linha(TXT_DET_BOTAO, rot, GFX_RGB_BYTES(tinta), 255);
  x = bt.x + (bt.w - (iw + gi + (float)lb.w)) * 0.5f;
  if (iconePlay)
    gfx_rect((GfxRect){ x, bt.y + (bt.h - ih) * 0.5f, iw, ih }, 0, GFX_PLAY,
             0, 0, 0, 0.0f, GFX_RGB_NORMALIZADO(tinta), a);
  txt_desenhar_alpha(lb, x + iw + gi, bt.y + (bt.h - (float)lb.h) * 0.5f, a);
}
void m6_hero_coluna(const M6Hero *h) {
  if (!h || h->alfa <= 0.003f) return;
  float a = h->alfa, x = M6_X;
  // Reserva as duas linhas mesmo durante a chegada da sinopse. A troca
  // de item, logo ou foco nao desloca nenhuma das linhas da coluna.
  const float gap = 16.0f, logoH = 120.0f, metaH = 27.0f, notaH = 23.0f;
  const float botaoH = NV_HERO_BOTAO_COMPACTO_H, sinH = 56.0f;
  const float yBotao = h->base - botaoH;
  const float ySin = (h->semBotao ? h->base : yBotao - gap) - sinH;
  float y = ySin - notaH - metaH - logoH - 3.0f * gap;
  // Logo 380x120 (contain, a esquerda) ou o titulo em texto.
  if (h->logo) logoEm(h->logo, h->logoAsp, h->logoEscuro, (GfxRect){ x, y, 380.0f, logoH }, 1, a);
  else if (h->item) tituloFallback(h->item->titulo, x, y, 760.0f, 2, TXT_G52B, logoH * .5f, a);
  y += logoH + gap;
  if (h->meta && h->meta[0]) {
    TxtLinha m = txtTokCorta(TXT_M6_META, h->meta, NV_C_GLASS_FG_88, 760.0f);
    txtEm(m, x, y, a);
  }
  y += metaH + gap;
  if (h->linhaSocial && h->linhaSocial[0]) {
    float ar, ag, ab;
    ajustes_acento(&ar, &ag, &ab);
    TxtLinha ls = txtTokCorta(TXT_PAPEL_LABEL_S, h->linhaSocial, NV_C_GLASS_FG, 740.0f);
    gfx_cor((GfxRect){ x, y + ((float)ls.h - 8.0f) * 0.5f, 8.0f, 8.0f }, 0.5f, ar, ag, ab, a);
    txtEm(ls, x + 16.0f, y, a);
  } else if (h->linhaContinue && h->linhaContinue[0]) {
    float wCont = txt_tracking(TXT_PAPEL_LABEL_S, h->linhaContinue,
                               canalI(NV_C_GLASS_FG, 24), canalI(NV_C_GLASS_FG, 16), canalI(NV_C_GLASS_FG, 8),
                               x, y, a, NV_TRACKING_FLOW00_BADGE);
    if (h->item && h->item->nota > 0 && !h->semNota)
      seloImdbHero(x + wCont + (float)NV_SP_BUTTONS, y - 0.5f, h->item->nota, a);
  } else if (h->item && h->item->nota > 0 && !h->semNota) {
    seloImdbHero(x, y, h->item->nota, a);
  }
  if (h->sinopse && h->sinopse[0])
    txt_bloco(TXT_M6_CORPO, h->sinopse, canalI(NV_C_GLASS_FG_88, 24), canalI(NV_C_GLASS_FG_88, 16),
              canalI(NV_C_GLASS_FG_88, 8), x, ySin, 700.0f, NV_TXT_BODY_SIZE * NV_LEADING_FLOW00_NORMAL, a, 2);
  if (h->semBotao) return;
  // Mesma pilula primaria do resto do app (botao_superficie + TXT_DET_BOTAO),
  // largura pelo rotulo e altura NV_HERO_BOTAO_COMPACTO_H. Na TV o rotulo de
  // reproducao ganha o triangulo do Play e a acao da biblioteca fica ao lado,
  // com o foco restrito a uma das duas (#797); fora dela os campos NULL deixam
  // a pilula antiga de "Ver título" intacta.
  const char *rot = h->rotuloPlay ? h->rotuloPlay : i18n("Ver título");
  float bw = m6HeroBotaoLargura(rot, botaoH, h->rotuloPlay ? h->playIcone : 0);
  GfxRect bt = { x, yBotao, bw, botaoH };
  m6HeroBotaoDesenhar(bt, rot, h->focoBotao && h->acaoFoco == 0, a,
                      h->rotuloPlay ? h->playIcone : 0);
  if (h->rotuloLista && h->rotuloLista[0]) {
    float bwLista = m6HeroBotaoLargura(h->rotuloLista, botaoH, 0);
    GfxRect bl = { bt.x + bt.w + BOTAO_GAP, yBotao, bwLista, botaoH };
    m6HeroBotaoDesenhar(bl, h->rotuloLista, h->focoBotao && h->acaoFoco == 1, a, 0);
  }
}

static M6SocialPonte m6Social;
void m6_social_vincular(const M6SocialPonte *p) {
  if (p) m6Social = *p;
  else memset(&m6Social, 0, sizeof m6Social);
}
int m6_social_carregando(void) { return m6Social.carregando ? m6Social.carregando() : 0; }
int m6_social_sem_atividade(void) { return m6Social.sem_atividade ? m6Social.sem_atividade() : 0; }
const char *m6_social_titulo_fileira(void) {
  return m6Social.titulo_fileira ? m6Social.titulo_fileira() : NULL;
}
void m6_social_linha_hero(char *dst, size_t tam) {
  if (!dst || !tam) return;
  dst[0] = 0;
  if (m6Social.linha_hero) m6Social.linha_hero(dst, tam);
}
float m6_social_altura_total(int dinamica) {
  return m6Social.altura_total ? m6Social.altura_total(dinamica) : 386.0f;
}
int m6_social_ancora_foco(GfxRect *out) {
  return m6Social.ancora_foco ? m6Social.ancora_foco(out) : 0;
}
const char *m6_social_arte_foco(void) {
  return m6Social.arte_foco ? m6Social.arte_foco() : NULL;
}
int m6_social_cartao_foco_por_cima(void) {
  return m6Social.cartao_foco_por_cima ? m6Social.cartao_foco_por_cima() : 0;
}

void m6_pager(int n, int atual, float alfa, float y) {
  // z1MXH: 1596,488; setas 18 $glass-fg-66, pontos 6 $glass-fg-45 a cada 14,
  // o atual 22x6 $glass-fg, $r-flow00-dot.
  if (n < 2 || alfa <= 0.003f) return;
  if (n > 10) n = 10;
  float x = 1596.0f;
  gfx_icone((GfxRect){ x, y, 18.0f, 18.0f }, "pl_chevron-left",
            canal(NV_C_GLASS_FG_66, 24), canal(NV_C_GLASS_FG_66, 16), canal(NV_C_GLASS_FG_66, 8),
            canal(NV_C_GLASS_FG_66, 0) * alfa);
  x += 26.0f;
  for (int i = 0; i < n; i++) {
    if (i == atual) {
      corTok((GfxRect){ x, y + 6.0f, 22.0f, 6.0f }, NV_R_FLOW00_DOT, NV_C_GLASS_FG, alfa);
      x += 30.0f;
    } else {
      corTok((GfxRect){ x, y + 6.0f, 6.0f, 6.0f }, NV_R_PILL, NV_C_GLASS_FG_45, alfa);
      x += 14.0f;
    }
  }
  gfx_icone((GfxRect){ x - 2.0f, y, 18.0f, 18.0f }, "aj_chevron-right",
            canal(NV_C_GLASS_FG_66, 24), canal(NV_C_GLASS_FG_66, 16), canal(NV_C_GLASS_FG_66, 8),
            canal(NV_C_GLASS_FG_66, 0) * alfa);
}
