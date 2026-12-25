// Pecas de movimento da pagina do titulo e das telas que saem dela (cinemab.inc,
// filmocb.inc, streams.c, pessoas.c, episodios.c): nada aqui e publico.
#ifndef NV_DETAIL_TROCA_INC
#define NV_DETAIL_TROCA_INC
#include "focovivo.h"
#include "gfx.h"
#include "text.h"
#include "layout.h"
#include "tintafoco.h"
#include "acetinado.h"
#include <stdio.h>
#include <string.h>
// Foco vivo de peca com dois desenhos prontos (repouso e foco): enquanto acende
// ou apaga, o de repouso fica embaixo e o de foco cruza por cima. As linhas de
// texto sao as duas que ja existiam; nada e rasterizado por quadro.
#define FOCO_PASSOS(passo, f) for (int passo = (f) >= 1.0f, passo##Fim = (f) > 0.0f; passo <= passo##Fim; passo++)
static inline float focoPassoA(int passo, float f) { return passo ? f : 1.0f - f * f; }
// Linha na tinta `cor`. As tintas do vidro ($glass-fg e as opacidades dela)
// dividem a mesma linha; qualquer outra tinge uma linha branca, para a cor poder
// andar com o foco sem rasterizar o texto a cada quadro.
static inline int linhaDoVidro(unsigned cor) { return !((cor ^ NV_C_GLASS_FG) >> 8); }
static inline TxtLinha linhaTinta(TxtEstilo est, const char *s, unsigned cor, float larg) {
  unsigned r = linhaDoVidro(cor) ? cor : 0xFFFFFFFFu;
  return larg > 0.0f ? txt_linha_corta_bruta(est, s, GFX_TOK_BYTES(r), 255, larg) : txt_linha_bruta(est, s, GFX_TOK_BYTES(r), 255);
}
static inline void linhaPintar(TxtLinha l, unsigned cor, float x, float y, float a) {
  if (linhaDoVidro(cor)) txt_desenhar_alpha(l, x, y, a * GFX_TOK_A(cor));
  else txt_desenhar_tom(l, x, y, GFX_TOK_RGB(cor), a * GFX_TOK_A(cor));
}
// Superficie e cena com relogio proprio. Em movimento reduzido anim_rampa e
// anim_mola vao direto ao alvo, e a troca viraria um corte: aqui ela segue como
// a fusao de $motion-fade-reduced-ms (MOVIMENTO.md, regra 8).
static inline float cbRampa(float p, float alvo, float dt, float ms) {
  float passo;
  if (dt <= 0.0f) return anim_politica_reduzida ? alvo : p;
  passo = dt * 1000.0f / (anim_politica_reduzida ? (float)NV_MOTION_FADE_REDUCED_MS : ms);
  return alvo > p ? fminf(alvo, p + passo) : fmaxf(alvo, p - passo);
}
static inline float cbFunde(float p, float alvo, float dt, float mola) {
  return anim_politica_reduzida ? cbRampa(p, alvo, dt, 1.0f) : anim_mola(p, alvo, dt, mola);
}
// Texto numa fusao reduzida: o que sai apaga na primeira metade e o que entra
// acende na segunda, para os dois nunca se lerem ao mesmo tempo.
static inline float cbMeia(float k) { return anim_politica_reduzida ? anim_clamp(2.0f * k - 1.0f, 0.0f, 1.0f) : k; }
// Imagem que chega depois da placa acende sobre ela em vez de aparecer inteira
// num quadro. A chave e a propria imagem: a que ja estava pronta na primeira
// vez que e desenhada nasce acesa.
static inline float arteChega(const char *url, int pronta) {
  unsigned h = 2166136261u;
  for (; *url; url++) h = (h ^ (unsigned char)*url) * 16777619u;
  int red = anim_politica_reduzida;
  float v;
  anim_politica_reduzida = 0;   // e fusao, nao foco: vale tambem em reduzido
  v = foco_vivo_k((const void *)(uintptr_t)(h | 1u), 0, pronta, (float)NV_MOTION_VEIL_K);
  anim_politica_reduzida = red;
  return v;
}
// TROCA DE TEXTO NO MESMO LUGAR (MOVIMENTO.md, regra 5): o antigo sai em 80 ms e
// o novo entra em 160. Com a tecla presa o texto so troca, sem apagar: ele
// corre junto com o foco e nunca some nem pisca. A opacidade e estado, e nao
// conta do relogio: inverter no meio parte de onde estava.
#define CB_TROCA_SAI_MS   80.0f
#define CB_TROCA_ENTRA_MS 160.0f
#define CB_TROCA_CORRE_S  0.12f   // repeticao da TV: 50 ms
typedef struct { float ent, sai, t; } CbTroca;
#define CB_TROCA_PRONTA { 1.0f, 0.0f, 9.0f }
// Devolve 1 quando quem chamou deve guardar o item que sai.
static inline int cbTrocaVai(CbTroca *c) {
  int corre = c->t < CB_TROCA_CORRE_S;
  c->t = 0.0f;
  if (corre) return 0;
  c->sai = c->ent; c->ent = 0.0f;
  return 1;
}
static inline void cbTrocaPasso(CbTroca *c, float dt) {
  int red = anim_politica_reduzida;
  float meio = (float)NV_MOTION_FADE_REDUCED_MS * 0.5f;   // reduzido: um sai, depois o outro entra
  c->t += dt;
  c->sai = fmaxf(0.0f, c->sai - dt * 1000.0f / (red ? meio : CB_TROCA_SAI_MS));
  if (red ? c->sai <= 0.0f : c->ent > 0.0f || c->sai <= 0.25f) c->ent = fminf(1.0f, c->ent + dt * 1000.0f / (red ? meio : CB_TROCA_ENTRA_MS));
}
// As linhas do bloco entram uma atras da outra dentro dos mesmos 160 ms.
static inline float cbTrocaLinha(const CbTroca *c, int i) {
  return anim_politica_reduzida ? c->ent : anim_suave(c->ent * 1.4f - 0.2f * (float)i);
}
static inline float cbTrocaDy(float e) { return anim_politica_reduzida ? 0.0f : (1.0f - e) * (float)NV_MOTION_ENTER_DY; }
// Linha curta que muda de valor no mesmo lugar ("3 de 12", o nome da faixa):
// percebe a troca sozinha e cruza o valor antigo com o novo. `dir`: x e a
// borda direita. Devolve a largura do valor novo.
typedef struct { char s[2][256]; CbTroca c; unsigned q; } CbTxt;
static inline float cbTextoVivo(CbTxt *v, TxtEstilo est, const char *s, unsigned cor, float x, float y, float larg, int dir, float a) {
  float w = 0.0f;
  int k;
  if (!s) s = "";
  if (anim_dt_quadro <= 0.0f || anim_quadro_id - v->q > FOCO_VIVO_VAO) {
    v->c = (CbTroca)CB_TROCA_PRONTA; v->s[1][0] = 0;
    snprintf(v->s[0], sizeof v->s[0], "%s", s);
  } else if (strncmp(s, v->s[0], sizeof v->s[0] - 1)) {
    if (cbTrocaVai(&v->c)) memcpy(v->s[1], v->s[0], sizeof v->s[1]);
    snprintf(v->s[0], sizeof v->s[0], "%s", s);
  }
  if (v->q != anim_quadro_id) cbTrocaPasso(&v->c, anim_dt_quadro);
  v->q = anim_quadro_id;
  for (k = 1; k >= 0; k--) {
    float ak = a * (k ? v->c.sai : v->c.ent);
    TxtLinha l;
    if (!v->s[k][0] || (k && ak <= 0.002f)) continue;
    l = linhaTinta(est, v->s[k], cor, larg);
    if (ak > 0.002f) linhaPintar(l, cor, dir ? x - (float)l.w : x, y, ak);
    if (!k) w = (float)l.w;
  }
  return w;
}
static inline unsigned cbAlfa(unsigned c, float a) {
  unsigned al = (unsigned)((float)(c & 255u) * anim_clamp(a, 0, 1) + 0.5f);
  return (c & 0xFFFFFF00u) | al;
}
static inline unsigned cbRgb(const float *c, float a) {
  return ((unsigned)(c[0] * 255.0f + 0.5f) << 24) | ((unsigned)(c[1] * 255.0f + 0.5f) << 16) |
         ((unsigned)(c[2] * 255.0f + 0.5f) << 8) | (unsigned)(anim_clamp(a, 0, 1) * 255.0f + 0.5f);
}
// O material da peca em foco (docs/motion/botoes.html, C Acetinado): o matiz do
// destaque com o brilho igualado e um degrade curto. A conta so roda quando a cor muda.
static inline const Acetinado *cbAcet(void) {
  static Acetinado m;
  static float de[3] = { -1, -1, -1 };
  float c[3];
  ajustes_acento(&c[0], &c[1], &c[2]);
  if (memcmp(c, de, sizeof c)) { m = acetinado(c[0], c[1], c[2], tintafoco_contraste(0xFFFFFFFFu) < 2.6f); memcpy(de, c, sizeof c); }
  return &m;
}
// A letra acompanha o material: branca no forte, escura no claro. Vira no meio.
static inline unsigned cbTinta(float f) {
  const Acetinado *m = cbAcet();
  float c[3], k = anim_clamp((f - 0.42f) / 0.16f, 0.0f, 1.0f);
  c[0] = anim_mistura(GFX_TOK_R(NV_C_GLASS_FG), m->tinta[0], k);
  c[1] = anim_mistura(GFX_TOK_G(NV_C_GLASS_FG), m->tinta[1], k);
  c[2] = anim_mistura(GFX_TOK_B(NV_C_GLASS_FG), m->tinta[2], k);
  return cbRgb(c, 1.0f);
}
static inline void cbAcetinado(GfxRect r, float raioPx, float a) {
  const Acetinado *m = cbAcet();
  float pos[2] = { 0.0f, 1.0f };
  unsigned cor[2] = { cbRgb(m->cima, a), cbRgb(m->baixo, a) };
  gfx_degrade(r, raioPx, 0, 2, pos, cor);
}
#endif
