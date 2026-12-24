// Pecas de movimento da pagina do titulo e das telas que saem dela (cinemab.inc,
// filmocb.inc, streams.c, pessoas.c, episodios.c): nada aqui e publico.
#ifndef NV_DETAIL_TROCA_INC
#define NV_DETAIL_TROCA_INC
#include "focovivo.h"
#include "movimento.h"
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
// SUPERFICIE QUE ABRE E FECHA (folha, painel, menu): cresce na mola da folha e sai
// duas vezes mais rapido, sem repique. Passa um pouco de 1 ao chegar: quem usa para
// opacidade corta com anim_clamp. Reduzido: a fusao de 120 ms.
static inline float cbFolha(float *v, float e, int aberta, float dt) {
  if (anim_politica_reduzida) { *v = 0.0f; return cbRampa(anim_clamp(e, 0.0f, 1.0f), aberta ? 1.0f : 0.0f, dt, 1.0f); }
  return aberta ? mov_mola_assenta(v, e, 1.0f, dt, MOV_FOLHA) : fmaxf(0.0f, mov_mola_assenta(v, e, 0.0f, dt, MOV_SAIR));
}
// O OK esta apertado EM CIMA deste item? O toque que abriu a tela nao afunda o item
// que ela ja mostra em foco (focovivo.h). E o `apertado` das linhas de movfoco.h.
static inline int focoApertado(const void *dono, int item) {
  int novo;
  return foco_toque_g.ap && foco_vivo_acha(dono, item, &novo)->toque == foco_toque_g.id;
}
// TROCA DE TEXTO NO MESMO LUGAR (MOVIMENTO.md, regra 5): o antigo sai em 80 ms e
// o novo chega na mola do texto, subindo NV_MOTION_TEXT_DY. Com a tecla presa o
// texto so troca, sem apagar: ele corre junto com o foco e nunca some nem pisca.
// A opacidade de quem sai e estado, e nao conta do relogio: inverter no meio parte
// de onde estava.
#define CB_TROCA_SAI_MS   80.0f
#define CB_TROCA_ENTRA_MS 160.0f
#define CB_TROCA_CORRE_S  0.12f   // repeticao da TV: 50 ms
typedef struct { float ent, sai, t, seg; } CbTroca;   // seg: desde que o novo comecou a chegar
#define CB_TROCA_PRONTA { 1.0f, 0.0f, 9.0f, 9.0f }
// Devolve 1 quando quem chamou deve guardar o item que sai.
static inline int cbTrocaVai(CbTroca *c) {
  int corre = c->t < CB_TROCA_CORRE_S;
  c->t = 0.0f;
  if (corre) return 0;
  c->sai = c->ent; c->ent = c->seg = 0.0f;
  return 1;
}
static inline void cbTrocaPasso(CbTroca *c, float dt) {
  int red = anim_politica_reduzida;
  float meio = (float)NV_MOTION_FADE_REDUCED_MS * 0.5f;   // reduzido: um sai, depois o outro entra
  c->t += dt;
  c->sai = fmaxf(0.0f, c->sai - dt * 1000.0f / (red ? meio : CB_TROCA_SAI_MS));
  if (red) { if (c->sai <= 0.0f && (c->ent = fminf(1.0f, c->ent + dt * 1000.0f / meio)) >= 1.0f) c->seg = 9.0f; }
  else if (c->seg > 0.0f || c->sai <= 0.25f) {
    if (c->seg < 9.0f) c->seg += dt;
    c->ent = anim_curva_mola(c->seg, (float)NV_MOTION_TEXT_W);
  }
}
// As linhas do bloco entram uma atras da outra, no passo da cascata do app.
static inline float cbTrocaLinha(const CbTroca *c, int i) {
  return anim_politica_reduzida ? c->ent : anim_curva_mola(c->seg - (float)i * NV_MOTION_STAGGER_MS / 1000.0f, (float)NV_MOTION_TEXT_W);
}
static inline float cbTrocaDy(float e) { return anim_politica_reduzida ? 0.0f : (1.0f - e) * (float)NV_MOTION_TEXT_DY; }
// Linha curta que muda de valor no mesmo lugar ("3 de 12", o nome da faixa):
// percebe a troca sozinha e cruza o valor antigo com o novo. `dir`: 1 = x e a
// borda direita, 2 = x e o centro. Devolve a largura do valor novo.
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
    if (ak > 0.002f) linhaPintar(l, cor, dir ? x - (float)l.w * (dir == 2 ? 0.5f : 1.0f) : x, k ? y : y + cbTrocaDy(v->c.ent), ak);
    if (!k) w = (float)l.w;
  }
  return w;
}
#endif
