// PADRAO NUVIO (fluxo07.pen: l3WL1e e b3mnMU; docs/motion/README.md).
//
// O BOTAO E A ABA SAO OS MESMOS DO CINEMA B (bt, detail_troca.inc; dono, 27/12: "temos
// que manter esse padrao"): na pagina, vidro escuro com o fio de luz em repouso e, em
// foco, a cor da arte no material acetinado. Dentro da Ilha e das folhas (pn_ilha), e na
// linha de lista, no cartao e na tecla, o foco e branco; ali vale o "Estilo do foco".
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
#include "movfoco.h"
#include "movimento.h"
#include "nv_tokens.h"
#include "text.h"
#include <string.h>

// 1 com o foco fora da pagina (relogio da Ilha, Sense, Ajustes rapidos): a pagina
// larga o branco, para nunca haver dois itens acesos. Quem escreve e o app.c.
__attribute__((weak)) int pn_fora = 0;
// ---- MOVIMENTO (fluxo07.pen: gQ5uO e b5O0Mg). Um foco so por vez, entao o toque,
// o brilho e o limite sao um estado so; quem anda e pn_passo (app.c), 1x por quadro.
//   pn_toque  OK apertado: 0 solta, 1 no fundo. A acao sai em NV_MV_TOQUE_MS.
//   pn_idade  segundos desde que o foco chegou: o brilho cruza o botao uma vez.
//   pn_lim*   a seta alem do ultimo item: a fileira cede e volta.
__attribute__((weak)) float pn_toque = 0, pn_idade = 9, pn_limX = 0, pn_limY = 0, pn_limXV = 0, pn_limYV = 0;
static inline void pn_passo(int apertado, float dt, int reduzida) {
  static float v;
  pn_idade += dt;
  if (reduzida) { pn_toque = v = pn_limX = pn_limY = pn_limXV = pn_limYV = 0; pn_idade = 9; return; }
  if (apertado || pn_toque != 0)
    pn_toque = mov_mola_assenta(&v, pn_toque, apertado ? 1.0f : 0.0f, dt, apertado ? 38.0f : NV_MV_TOQUE.w, apertado ? 1.0f : NV_MV_TOQUE.z);
  pn_limX = mov_mola_assenta(&pn_limXV, pn_limX, 0, dt, NV_MV_LIMITE.w, NV_MV_LIMITE.z);
  pn_limY = mov_mola_assenta(&pn_limYV, pn_limY, 0, dt, NV_MV_LIMITE.w, NV_MV_LIMITE.z);
}
static inline void pn_bater(int dx, int dy) {
  if (anim_politica_reduzida) return;
  pn_limXV = NV_MV_LIMITE_V * (float)dx;
  pn_limYV = NV_MV_LIMITE_V * (float)dy;
}
// O foco com a mola do estudo: sobe e passa um pouco do ponto (NV_MV_FOCO), desce
// sem repique (NV_MV_DESFOCO). O valor passa de 1 por instantes: serve para
// tamanho e lugar; cor e opacidade ja cortam em 1.
static inline float pn_anda(float *v, float x, float alvo, float dt) {
  NvCurva c = alvo > 0 ? NV_MV_FOCO : NV_MV_DESFOCO;
  if (anim_politica_reduzida) { *v = 0; return alvo; }
  if (alvo > 0 && x < .5f && *v <= 0) pn_idade = 0;
  return mov_mola_assenta(v, x, alvo, dt, c.w, c.z);
}
typedef struct { uint64_t k; float x, v; unsigned q; } PnMola;
__attribute__((weak)) PnMola pn_tab[FOCO_VIVO_N];
// foco_vivo (mesma identidade e mesmo nascimento), com a mola acima.
static inline float pn_vivo(const void *dono, int item, int focado) {
  float f = foco_vivo(dono, item, focado);
  int n = foco_vivo_ult;
  uint64_t k = foco_vivo_tab[n].k;
  PnMola *m = &pn_tab[n];
  if (anim_politica_reduzida || anim_dt_quadro <= 0) { *m = (PnMola){ k, f, 0, anim_quadro_id }; return f; }
  if (m->k != k || anim_quadro_id - m->q > FOCO_VIVO_VAO) *m = (PnMola){ k, f, 0, anim_quadro_id };
  if (m->q == anim_quadro_id) return m->x;
  m->q = anim_quadro_id;
  m->x = pn_anda(&m->v, m->x, focado ? 1.0f : 0.0f, anim_dt_quadro > .05f ? .05f : anim_dt_quadro);
  if (m->v != 0) foco_vivo_mexeu_q = anim_quadro_id;
  return m->x;
}

#define PN_ACAO_H   56.0f      // botao da pagina, da folha e da pergunta
#define PN_FINO_H   44.0f      // aba e filtro
#define PN_CARTAO_R 24.0f      // cartao e linha
#define PN_CARTAZ_R 16.0f
#define PN_CARTAZ   1.08f      // o cartaz em foco (1 + FOCO_ZOOM); os vizinhos ficam em PN_VIZINHO
#define PN_VIZINHO  0.70f
#define PN_VAO      12.0f
#define PN_LINHA1   64.0f      // linha de lista com uma linha de texto
#define PN_LINHA2   84.0f      // com nome e apoio
#define PN_CHAVE_W  64.0f
#define PN_CHAVE_H  36.0f

// Quatro corpos ate 32, nada abaixo de 18. Titulos de pagina ficam como estao.
static inline int pn_corpo(int c) { return c <= 18 ? 18 : c <= 22 ? 22 : c <= 28 ? 26 : c; }
static inline TxtEstilo pn_estilo(int corpo, int peso) {
  int c = pn_corpo(corpo);
  return fluxo00_txt(c, c == 26 && peso < 500 ? 500 : peso);
}
// Linha de lista: o nome em 26, o apoio em 18, o valor em 22.
#define PN_NOME  pn_estilo(26, 600)
#define PN_APOIO pn_estilo(18, 500)
#define PN_VALOR pn_estilo(22, 500)
// A arte tem raio 16; miniatura cede na proporcao.
static inline float pn_cartaz_raio(float w) { float r = w * .12f; return r < 6 ? 6 : r > PN_CARTAZ_R ? PN_CARTAZ_R : r; }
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
typedef struct { Acetinado forte; int cor; } PnCor;
static inline const PnCor *pn_cor(void) {
  static PnCor o;
  static float de[3] = { -1, -1, -1 };
  float r, g, b;
  ajustes_acento(&r, &g, &b);
  if (r != de[0] || g != de[1] || b != de[2]) {
    float mx = fmaxf(r, fmaxf(g, b)), mn = fminf(r, fminf(g, b));
    de[0] = r; de[1] = g; de[2] = b;
    o.forte = acetinado(r, g, b, 0, 0);       // icone sobre o branco: sempre o degrau escuro
    o.cor = mx - mn > .08f;               // branco e grafite nao tem cor para assinar
  }
  return &o;
}

// Tinta do texto principal e do apoio, da placa em repouso (f 0) ao foco (f 1).
static inline unsigned pn_tinta_foco(void) { return ajustes_foco_branco() ? NV_C_GLASS_BG : NV_C_GLASS_FG; }
static inline unsigned pn_tinta2_foco(void) { return ajustes_foco_branco() ? NV_C_PN_TINTA_2 : NV_C_GLASS_FG_88; }
// O tamanho anda na mola inteira; a luz e a letra cruzam so no meio dela, para nunca
// haver dois itens meio acesos com letra clara sobre cinza.
static inline float pn_luz(float f) { float u = anim_clamp((f - .30f) / .40f, 0, 1); return u * u * (3 - 2 * u); }
static inline unsigned pn_tinta(unsigned repouso, float f) { return pn_mistura(repouso, pn_tinta_foco(), pn_luz(f)); }
static inline unsigned pn_tinta2(unsigned repouso, float f) { return pn_mistura(repouso, pn_tinta2_foco(), pn_luz(f)); }
// O icone da acao assina com a cor de destaque.
static inline unsigned pn_sinal(unsigned repouso, float f) {
  const PnCor *c = pn_cor();
  return pn_mistura(repouso, ajustes_foco_branco() && c->cor ? pn_rgb(c->forte.baixo, 255) : pn_tinta_foco(), pn_luz(f));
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
  for (int j = 0; j < n; j++) x[j] = pn_vivo(dono, base + j, j == foco);
  return pn_vizinhos(x, n, i, foco) + (foco >= 0 ? pn_limX : 0);
}

// A pose do item em foco: sobe, anda `dx` e afunda inteiro no OK, com o conteudo
// junto. Feche com gfx_sem_transformar().
static inline void pn_pose(GfxRect r, float dx, float f) {
  float s = 1 - (1 - NV_MV_TOQUE_ESC) * pn_toque * (f > 1 ? 1 : f);
  gfx_transformar(r.x + r.w * .5f, r.y + r.h * .5f, s, dx, anim_politica_reduzida ? 0 : -NV_MV_FOCO_LIFT * f);
}
// O reflexo que cruza o botao uma vez, 90 ms depois de o foco chegar.
static inline void pn_brilho(GfxRect r, float a) {
  static const float p[3] = { 0, .5f, 1 };
  float t = (pn_idade - .09f) / (NV_MV_BRILHO_MS / 1000.0f), m = r.h * .22f, x, meio, q;
  if (t <= 0 || t >= 1 || a < .5f || r.w < r.h * 1.4f || r.h < 50 || anim_politica_reduzida || gfx_efeitos_minimos()) return;
  x = r.x - 140 + anim_suave(t) * (r.w + 260);
  meio = x + 55;                           // nas pontas a pilula e curva: some antes delas
  q = .85f * a * anim_clamp((meio - r.x - m) / (r.h * .9f), 0, 1) * anim_clamp((r.x + r.w - m - meio) / (r.h * .9f), 0, 1);
  unsigned b = NV_C_QR_PAPER & ~255u, c[3] = { b, fluxo00_alfa(b, q), b };
  GfxRecorteAnt g = gfx_recorte_dentro(r.x + m, r.y, r.w - 2 * m, r.h);
  gfx_degrade((GfxRect){ x, r.y, 110, r.h }, 0, 1, 3, p, c);
  gfx_recorte_voltar(g);
}

static inline void pn_foco(GfxRect r, float raio, float a) {
  static const float pos[2] = { 0, 1 };
  unsigned c[2] = { NV_C_QR_PAPER, NV_C_PN_FOCO_PE };
  if (a <= .004f) return;
  if (pn_toque != 0 && !gfx_transformado()) r = pn_maior(r, -4, -4, pn_toque);   // sem pn_pose: so a placa
  if (raio > r.h * .5f) raio = r.h * .5f;
  if (!ajustes_foco_branco()) {            // Discreto: vidro branco a 17% por cima do repouso, 4 px maior
    r = pn_maior(r, 4, 4, 1);
    gfx_cor(r, fminf((raio + 4) / r.h, .5f), 1, 1, 1, .17f * a);
    return;
  }
  if (!gfx_efeitos_minimos()) {
    gfx_sombra_caixa_sob(r, raio, 0, 12, 30, NV_C_PN_SOMBRA_LARGA, a);
    gfx_sombra_caixa_sob(r, raio, 0, 2, 6, NV_C_PN_SOMBRA_JUSTA, a);
  }
  for (int i = 0; i < 2; i++) {
    if (pn_toque > 0) c[i] = pn_mistura(c[i], NV_C_PN_FOCO_APERTO, pn_toque);
    c[i] = fluxo00_alfa(c[i], a);
  }
  gfx_degrade(r, raio, 0, 2, pos, c);
  if (raio >= r.h * .5f) pn_brilho(r, a);
}
// Repouso e foco da mesma placa. `ligado`: escolhida, ou o caminho.
static inline void pn_placa(GfxRect r, float raio, int ligado, float f, float a) {
  unsigned t = ajustes_vidro() ? ligado ? NV_C_GLASS_SEG_ON : NV_C_GLASS_CHIP : ligado ? NV_C_SOLID_SEG_ON : NV_C_SOLID_CHIP;
  float rr = raio / r.h;
  f = pn_luz(f);
  float some = ajustes_foco_branco() ? 1 - f : 1;
  if (some > 0) gfx_cor(r, rr > .5f ? .5f : rr, GFX_TOK_RGB(t), GFX_TOK_A(t) * a * some);
  pn_foco(r, raio, a * f);
}
// ---- BOTAO E ABA DA PAGINA. Medidas do bt(): 56 = 22 | icone 22 | 10 | 22/600 | 26;
// 44 = 16 | icone 19 | 8 | 20/600 | 18.
__attribute__((weak)) int pn_ilha = 0;     // 1 enquanto se desenha dentro da Ilha ou de uma folha
static inline unsigned pn_tinta_botao(unsigned repouso, float f) {
  if (pn_ilha) return pn_tinta(repouso, f);
  if (!ajustes_foco_branco()) return repouso;
  return pn_mistura(repouso, movfoco_tinta(1, 1), pn_luz(f));
}
static inline void pn_material(GfxRect r, int aba, float sel, float f, float a) {
  float k = pn_luz(f), q = ajustes_foco_branco() ? 1 - k : 1;
  if (a <= .002f) return;
  if (pn_ilha) {
    if (aba && sel < .004f) pn_foco(r, r.h, a * k); else pn_placa(r, r.h, sel > .5f, f, a);
    return;
  }
  if (aba) { if (sel > .004f) gfx_cor(r, .5f, 1, 1, 1, .15f * a * sel * q); }
  else {
    gfx_cor(r, .5f, GFX_TOK_RGB(NV_C_SENSE_VEU), .30f * a * q);      // escurece a arte sob o vidro
    gfx_cor(r, .5f, 1, 1, 1, (.10f + .10f * sel) * a * q);
  }
  if (!ajustes_foco_branco()) {
    if (k > .004f) gfx_cor(pn_maior(r, 4, 4, k), .5f, 1, 1, 1, .17f * a * k);
    return;
  }
  if (!aba || k > .004f) movfoco_acetinado(r, pn_idade, k, aba ? k * a : a);
}
// O icone da um impulso curto quando o foco chega.
static inline void pn_icone(GfxRect r, const char *nome, unsigned cor, float f, float a) {
  float t = pn_idade, k = f > .3f && t < .6f && !anim_politica_reduzida ? .5f * expf(-8.4f * t) * sinf(18.2f * t) : 0;
  if (f > .5f && !strcmp(nome, "aj_play")) nome = "pl_play-f";      // a acao acesa enche o triangulo
  movfoco_icone(r, nome, GFX_TOK_RGB(cor), GFX_TOK_A(cor) * a, k, movfoco_giro(nome));
}
static inline TxtEstilo pn_rotulo(int fino) { return fino ? TXT_CB_20B : TXT_CB_22B; }
static inline float pn_pilula_w(const char *rot, const char *ico, const char *num, int fino) {
  float w = (float)txt_largura(pn_rotulo(fino), rot) + (fino ? (ico ? 61 : 36) : ico ? 80 : 52);
  return w + (num && num[0] ? (fino ? 7 : 9) + (float)txt_largura(TXT_CB_19M, num) : 0);
}
static inline float pn_botao_w(const char *rotulo, const char *icone) { return pn_pilula_w(rotulo, icone, NULL, 0); }
static inline float pn_fino_w(const char *rotulo, const char *icone) { return pn_pilula_w(rotulo, icone, NULL, 1); }
// O botao (ou a aba) inteiro. A altura diz o tamanho; mais largo que o texto, centra.
static inline void pn_pilula(GfxRect r, const char *rot, const char *ico, const char *num, unsigned repouso, int aba, float sel, float f, float a) {
  int fino = r.h < 50, tem = num && num[0], pose = f > .002f && !gfx_transformado();
  float d = fino ? 19 : 22, ic = ico ? d + (fino ? 8 : 10) : 0, pe = ico ? (fino ? 16 : 22) : fino ? 18 : 26, pd = fino ? 18 : 26;
  float nw = tem ? (fino ? 7 : 9) + (float)txt_largura(TXT_CB_19M, num) : 0;
  unsigned t = pn_tinta_botao(repouso, f);
  if (aba) t = (t & ~255u) | (unsigned)(255 * (.70f + .30f * fmaxf(sel, pn_luz(f))) + .5f);
  if (a <= .002f) return;
  TxtLinha l = txt_linha_corta_bruta(pn_rotulo(fino), rot, 255, 255, 255, 255, r.w - pe - ic - pd - nw + 2);
  float x = r.x + pe + fmaxf(0, (r.w - pe - pd - ic - (float)l.w - nw) * .5f), op = GFX_TOK_A(t) * a;
  if (pose) pn_pose(r, 0, f);
  pn_material(pn_maior(r, fino ? 3 : 4, 2, f), aba, sel, f, a);
  if (ico) pn_icone((GfxRect){ x, r.y + (r.h - d) * .5f, d, d }, ico, t, f, a);
  txt_desenhar_tom(l, x + ic, r.y + (r.h - (float)l.h) * .5f, GFX_TOK_RGB(t), op);
  if (tem) {
    TxtLinha n = txt_linha_bruta(TXT_CB_19M, num, 255, 255, 255, 255);
    txt_desenhar_tom(n, x + ic + (float)l.w + (fino ? 7 : 9), r.y + (r.h - (float)n.h) * .5f + .5f, GFX_TOK_RGB(t), op * .62f);
  }
  if (pose) gfx_sem_transformar();
}
static inline void pn_botao(GfxRect r, const char *rotulo, const char *icone, float f, float a) { pn_pilula(r, rotulo, icone, NULL, NV_C_GLASS_FG, 0, 0, f, a); }
// A acao SECUNDARIA: um disco com o icone; o nome abre quando o foco chega. So a
// principal de cada grupo fica com o nome a vista. `h` 56 ou 44.
static inline float pn_abre_w(const char *rot, const char *ico, float h, float f) {
  f = f < 0 ? 0 : f > 1 ? 1 : f;
  return h + (pn_pilula_w(rot, ico, NULL, h < 50) - h) * f;
}
static inline void pn_abre(GfxRect r, const char *rot, const char *ico, float f, float a) {
  int fino = r.h < 50, pose = f > .002f && !gfx_transformado();
  float k = f < 0 ? 0 : f > 1 ? 1 : f, d = (fino ? 21 : 25) - 3 * k, pe = (r.h - d) * .5f * (1 - k) + (fino ? 16 : 22) * k;
  float l = anim_clamp((k - .45f) / .5f, 0, 1);
  unsigned t = pn_tinta_botao(NV_C_GLASS_FG, f);
  if (a <= .002f) return;
  if (pose) pn_pose(r, 0, f);
  pn_material(pn_maior(r, fino ? 3 : 4, 2, f), 0, 0, f, a);
  pn_icone((GfxRect){ r.x + pe, r.y + (r.h - d) * .5f, d, d }, ico, t, f, a);
  if (l > .004f) {
    TxtLinha n = txt_linha_bruta(pn_rotulo(fino), rot, 255, 255, 255, 255);
    GfxRecorteAnt g = gfx_recorte_dentro(r.x, r.y - 8, r.w - 6, r.h + 16);
    txt_desenhar_tom(n, r.x + pe + d + (fino ? 8 : 10), r.y + (r.h - (float)n.h) * .5f, GFX_TOK_RGB(t), GFX_TOK_A(t) * a * l);
    gfx_recorte_voltar(g);
  }
  if (pose) gfx_sem_transformar();
}
static inline float pn_aba_w(const char *rot, const char *num) { return pn_pilula_w(rot, NULL, num, 1); }
static inline void pn_aba(GfxRect r, const char *rot, const char *num, float sel, float f, float a) { pn_pilula(r, rot, NULL, num, NV_C_GLASS_FG, 1, sel, f, a); }

// A chave, 64 x 36. Ligada enche na tinta do texto e o botao inverte. `on` anda de 0 a 1.
static inline void pn_chave(float x, float y, float on, float f, float a) {
  GfxRect t = { x, y, PN_CHAVE_W, PN_CHAVE_H };
  unsigned tinta = pn_tinta(NV_C_GLASS_FG, f), dentro = pn_mistura(NV_C_GLASS_BG, ajustes_foco_branco() ? NV_C_QR_PAPER : NV_C_GLASS_BG, pn_luz(f));
  gfx_cor(t, .5f, GFX_TOK_RGB(tinta), a * (.18f + .82f * on));
  gfx_cor((GfxRect){ x + 4 + (PN_CHAVE_W - PN_CHAVE_H) * on, y + 4, 28, 28 }, .5f, GFX_TOK_RGB(pn_mistura(tinta, dentro, on)), a);
}
#endif
