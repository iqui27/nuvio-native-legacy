// Pecas de movimento da pagina do titulo e das telas que saem dela (cinemab.inc,
// filmocb.inc, streams.c, pessoas.c, episodios.c): nada aqui e publico.
#ifndef NV_DETAIL_TROCA_INC
#define NV_DETAIL_TROCA_INC
#include "focovivo.h"
#include "gfx.h"
#include "text.h"
#include "layout.h"
#include "tintafoco.h"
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
// Imagem que chega depois da placa acende sobre ela em vez de aparecer inteira
// num quadro. A chave e a propria imagem: a que ja estava pronta na primeira
// vez que e desenhada nasce acesa.
static inline float arteChega(const char *url, int pronta) {
  unsigned h = 2166136261u;
  for (; *url; url++) h = (h ^ (unsigned char)*url) * 16777619u;
  return foco_vivo_k((const void *)(uintptr_t)(h | 1u), 0, pronta, (float)NV_MOTION_VEIL_K);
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
  float fade = (float)NV_MOTION_FADE_REDUCED_MS;
  c->t += dt;
  c->sai = fmaxf(0.0f, c->sai - dt * 1000.0f / (red ? fade : CB_TROCA_SAI_MS));
  if (red || c->ent > 0.0f || c->t >= 0.03f) c->ent = fminf(1.0f, c->ent + dt * 1000.0f / (red ? fade : CB_TROCA_ENTRA_MS));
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
#endif
