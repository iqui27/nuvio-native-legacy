// PADRAO NUVIO (fluxo07.pen: l3WL1e e b3mnMU; docs/motion/README.md).
//
// Branco e onde voce esta. O certo mostra o que esta escolhido. A cor de
// destaque fica no icone. Quem ligou "foco com cor" em Ajustes ve a cor na
// placa inteira, no material acetinado (acetinado.h).
//
// Todo botao, cartao, linha e aba do Perfil pinta o foco por aqui: placa,
// sombra e tinta tem um dono so. O texto continua com cada tela.
#ifndef NV_PADRAO_NUVIO_H
#define NV_PADRAO_NUVIO_H
#include "acetinado.h"
#include "ajustes.h"
#include "fluxo00_ui.h"
#include "focovivo.h"
#include "gfx.h"
#include "motion_nuvio.h"
#include "movimento.h"
#include "nv_tokens.h"
#include "text.h"

// 1 com o foco fora da pagina (relogio da Ilha, Sense, Ajustes rapidos): a pagina
// larga o branco, para nunca haver dois itens acesos. Quem escreve e o app.c.
__attribute__((weak)) int pn_fora = 0;
// OK apertado: a placa em foco afunda e escurece, e volta com repique. A acao
// nao espera por isso. 0 solta, 1 no fundo; quem anda e pn_toque_passo (app.c).
__attribute__((weak)) float pn_toque = 0;
static inline void pn_toque_passo(int apertado, float dt, int reduzida) {
  static float v;
  if (reduzida) { pn_toque = v = 0; return; }
  if (!apertado && pn_toque == 0) return;
  pn_toque = mov_mola_assenta(&v, pn_toque, apertado ? 1.0f : 0.0f, dt, apertado ? 38.0f : 26.0f, apertado ? 1.0f : .5f);
}

#define PN_ACAO_H   56.0f      // botao da pagina, da folha e da pergunta
#define PN_FINO_H   44.0f      // aba e filtro
#define PN_CARTAO_R 24.0f      // cartao e linha
#define PN_CARTAZ_R 16.0f
#define PN_CARTAZ   1.10f      // o cartaz em foco; os vizinhos ficam em PN_VIZINHO
#define PN_VIZINHO  0.70f
#define PN_VAO      12.0f

// Quatro corpos ate 32, nada abaixo de 18. Titulos de pagina ficam como estao.
static inline int pn_corpo(int c) { return c <= 18 ? 18 : c <= 22 ? 22 : c <= 28 ? 26 : c; }
static inline TxtEstilo pn_estilo(int corpo, int peso) {
  int c = pn_corpo(corpo);
  return fluxo00_txt(c, c == 26 && peso < 500 ? 500 : peso);
}
#define PN_TXT(papel) pn_estilo(NV_TXT_##papel##_SIZE, NV_TXT_##papel##_WEIGHT)

static inline unsigned pn_mistura(unsigned de, unsigned ate, float k) {
  unsigned r = 0;
  k = k < 0 ? 0 : k > 1 ? 1 : k;
  for (int i = 0; i < 32; i += 8) {
    float x = (float)((de >> i) & 255u), y = (float)((ate >> i) & 255u);
    r |= (unsigned)(x + (y - x) * k + .5f) << i;
  }
  return r;
}
static inline unsigned pn_rgb(const float *c, unsigned alfa) {
  return (unsigned)(c[0] * 255 + .5f) << 24 | (unsigned)(c[1] * 255 + .5f) << 16 | (unsigned)(c[2] * 255 + .5f) << 8 | alfa;
}

// A conta do material so roda quando a cor muda. `forte`: a cor no degrau
// escuro, para o icone sobre o branco.
typedef struct { Acetinado placa, forte; int cor; } PnCor;
static inline const PnCor *pn_cor(void) {
  static PnCor o;
  static float de[3] = { -1, -1, -1 };
  static int fam = -1;
  float r, g, b;
  int clara = ajustes_acento_tinta(&r, &g, &b) < .5f;
  if (r != de[0] || g != de[1] || b != de[2] || clara != fam) {
    float mx = fmaxf(r, fmaxf(g, b)), mn = fminf(r, fminf(g, b));
    de[0] = r; de[1] = g; de[2] = b; fam = clara;
    o.placa = acetinado(r, g, b, clara);
    o.forte = acetinado(r, g, b, 0);
    o.cor = mx - mn > .08f;               // branco e grafite nao tem cor para assinar
  }
  return &o;
}

// Tinta do texto principal e do apoio, da placa em repouso (f 0) ao foco (f 1).
static inline unsigned pn_tinta_foco(void) { return ajustes_foco_acento() ? pn_rgb(pn_cor()->placa.tinta, 255) : NV_C_GLASS_BG; }
static inline unsigned pn_tinta2_foco(void) { return (pn_tinta_foco() & ~255u) | (NV_C_PN_TINTA_2 & 255u); }
static inline unsigned pn_tinta(unsigned repouso, float f) { return pn_mistura(repouso, pn_tinta_foco(), f); }
static inline unsigned pn_tinta2(unsigned repouso, float f) { return pn_mistura(repouso, pn_tinta2_foco(), f); }
// O icone da acao assina com a cor de destaque.
static inline unsigned pn_sinal(unsigned repouso, float f) {
  const PnCor *c = pn_cor();
  return pn_mistura(repouso, !ajustes_foco_acento() && c->cor ? pn_rgb(c->forte.baixo, 255) : pn_tinta_foco(), f);
}
// O mesmo tom em cinza 0..255, para quem ainda mistura por numero.
static inline int pn_tinta255(void) { return (int)(pn_tinta_foco() >> 24); }

// O item em foco abre no lugar: 4 px de cada lado no botao, 5 no cartao.
static inline GfxRect pn_maior(GfxRect r, float dx, float dy, float f) {
  return (GfxRect){ r.x - dx * f, r.y - dy * f, r.w + 2 * dx * f, r.h + 2 * dy * f };
}

// Os outros da linha abrem 5 px para quem tem o foco, e ele chega do lado de
// onde veio a seta. `x[]`: quanto cada um esta aceso agora; soma no x do item.
static inline float pn_vizinhos(const float *x, int n, int i, int foco) {
  float vem = 0, abre = 0;
  for (int j = 0; j < n; j++) {
    if (j == i) continue;
    vem += x[j] * (j < i ? -NV_MV_FOCO_VEM : NV_MV_FOCO_VEM);
    if (j == i - 1 || j == i + 1) abre += x[j] * (j < i ? NV_MV_VIZINHO_PX : -NV_MV_VIZINHO_PX);
  }
  return i == foco ? abre + (vem - abre) * x[i] : abre;
}
#define PN_LINHA_MAX 8
static inline float pn_lado(const void *dono, int base, int n, int i, int foco) {
  float x[PN_LINHA_MAX];
  if (n > PN_LINHA_MAX) n = PN_LINHA_MAX;
  for (int j = 0; j < n; j++) x[j] = foco_vivo(dono, base + j, j == foco);
  return pn_vizinhos(x, n, i, foco);
}

static inline void pn_foco(GfxRect r, float raio, float a) {
  static const float pos[2] = { 0, 1 };
  unsigned c[2] = { NV_C_QR_PAPER, NV_C_PN_FOCO_PE };
  if (a <= .004f) return;
  if (pn_toque != 0) r = pn_maior(r, -4, -4, pn_toque);
  if (raio > r.h * .5f) raio = r.h * .5f;
  if (ajustes_foco_acento()) { c[0] = pn_rgb(pn_cor()->placa.cima, 255); c[1] = pn_rgb(pn_cor()->placa.baixo, 255); }
  if (!gfx_efeitos_minimos()) {
    gfx_sombra_caixa_sob(r, raio, 0, 12, 30, NV_C_PN_SOMBRA_LARGA, a);
    gfx_sombra_caixa_sob(r, raio, 0, 2, 5, NV_C_PN_SOMBRA_JUSTA, a);
  }
  for (int i = 0; i < 2; i++) {
    if (pn_toque > 0) c[i] = pn_mistura(c[i], ajustes_foco_acento() ? pn_rgb(pn_cor()->placa.baixo, 255) : NV_C_PN_FOCO_APERTO, pn_toque);
    c[i] = fluxo00_alfa(c[i], a);
  }
  gfx_degrade(r, raio, 0, 2, pos, c);
}
// Repouso e foco da mesma placa. `ligado`: escolhida, ou o caminho.
static inline void pn_placa(GfxRect r, float raio, int ligado, float f, float a) {
  unsigned t = ajustes_vidro() ? ligado ? NV_C_GLASS_SEG_ON : NV_C_GLASS_CHIP : ligado ? NV_C_SOLID_SEG_ON : NV_C_SOLID_CHIP;
  float rr = raio / r.h;
  if (f < 1) gfx_cor(r, rr > .5f ? .5f : rr, GFX_TOK_RGB(t), GFX_TOK_A(t) * a * (1 - f));
  pn_foco(r, raio, a * f);
}
// Aba e filtro: sem fundo em repouso; a escolhida tem placa e o certo.
static inline void pn_aba(GfxRect r, int ligado, float f, float a) {
  if (ligado) pn_placa(r, r.h, 1, f, a); else pn_foco(r, r.h, a * f);
}

// O botao inteiro. O peso do rotulo nao muda no foco: a caixa fica parada.
static inline float pn_botao_w(const char *rotulo, const char *icone) {
  return 52 + (icone ? 32 : 0) + (float)txt_largura(PN_TXT(LABEL), rotulo);
}
static inline void pn_botao(GfxRect r, const char *rotulo, const char *icone, float f, float a) {
  float ic = icone ? 32 : 0;
  unsigned t = pn_tinta(NV_C_GLASS_FG, f), s = pn_sinal(NV_C_GLASS_FG, f);
  TxtLinha l = txt_linha_corta_bruta(PN_TXT(LABEL), rotulo, 255, 255, 255, 255, r.w - ic - 36);
  float x = r.x + (r.w - ic - (float)l.w) * .5f;
  pn_placa(pn_maior(r, 4, 2, f), r.h, 0, f, a);
  if (icone) gfx_icone((GfxRect){ x, r.y + (r.h - 22) * .5f, 22, 22 }, icone, GFX_TOK_RGB(s), a);
  txt_desenhar_tom(l, x + ic, r.y + (r.h - (float)l.h) * .5f, GFX_TOK_RGB(t), a);
}
#endif
