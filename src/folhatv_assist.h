// OS ASSISTENTES NA FOLHA DA TV (pranchas I-46 a I-72): os passos, a linha com
// ladrilho, o campo com rotulo, o interruptor, o estado e os botoes de texto.
// Medidas em px de 1080p, do canto da folha de 760 (folhatv.h).
#ifndef NV_FOLHATV_ASSIST_H
#define NV_FOLHATV_ASSIST_H
#include "folhatv.h"

#define TFA_PASSOS_Y  99.0f    // centro da linha dos passos
#define TFA_Y        136.0f    // onde o corpo comeca depois deles
#define TFA_LINHA_H   88.0f
#define TFA_LINHA_P   92.0f
#define TFA_CAMPO_H   72.0f
#define TFA_CAMPO_P  131.0f

// --- o interruptor da folha: 52 x 30, neutro, com o botao que corre ----------------------
enum { TF_CHV = 64 };
static float tfChvA[TF_CHV];
static signed char tfChvAlvo[TF_CHV];
static int tfChvDe;
static void tfChaveDesenhar(GfxRect r, int i, float a) {
  float on = tfChvA[i & (TF_CHV - 1)];
  int v = ajustes_vidro();
  tfCorR(r, 15, v ? NV_C_GLASS_KEY : NV_C_SOLID_KEY, a * (1 - on));
  tfCorR(r, 15, v ? NV_C_GLASS_SEG_ON : NV_C_SOLID_SEG_ON, a * on);
  gfx_cor((GfxRect){ r.x + 4 + 22 * on, r.y + 4, 22, 22 }, 0.5f, GFX_TOK_RGB(NV_C_GLASS_FG), a * (0.38f + 0.62f * on));
}
// xd = a borda direita. Uma folha nova comeca com os botoes ja no lugar.
static inline void tfChave(const Folha *f, TfCena *c, float xd, float yc, int i, int on) {
  int de = f->id * 1024 + f->etapa, k = i & (TF_CHV - 1);
  if (de != tfChvDe) { tfChvDe = de; memset(tfChvAlvo, -1, sizeof tfChvAlvo); }
  if (tfChvAlvo[k] < 0) tfChvA[k] = on != 0;
  tfChvAlvo[k] = on != 0;
  tfLivre(c, tfChaveDesenhar, (GfxRect){ xd - 52, yc - 15, 52, 30 }, k);
}
static inline void tfChavesAtualizar(float dt) {
  int i;
  for (i = 0; i < TF_CHV; i++) if (tfChvAlvo[i] >= 0 && tfChvA[i] != tfChvAlvo[i]) {
    tfChvA[i] = tfReduz() ? tfChvAlvo[i] : anim_mola(tfChvA[i], tfChvAlvo[i], dt, NV_MOLA_FOCO);
    if (fabsf(tfChvA[i] - tfChvAlvo[i]) < 0.004f) tfChvA[i] = tfChvAlvo[i];
  }
}

// Os passos: feito com o visto, o atual em destaque, os que faltam apagados.
// `nome` ja no idioma. Aperta os vaos antes de cortar.
static inline void tfPassos(TfCena *c, const char *const *nome, int n, int at) {
  float larg = 0, vao, x = 46;
  int i;
  for (i = 0; i < n; i++) larg += 25 + tfLargura(TXT_VOD_16M, nome[i]);
  vao = n > 1 ? fminf(31, (c->w - 46 - 32 - larg) / (float)(n - 1)) : 0;
  if (vao < 8) vao = 8;
  for (i = 0; i < n; i++) {
    unsigned cor = i == at ? NV_C_GLASS_FG : NV_C_GLASS_FG_66;
    char num[8];
    snprintf(num, sizeof num, "%d", i + 1);
    if (i < at) tfIcone(c, "aj_check", x, TFA_PASSOS_Y, 18, cor);
    else tfTexto(c, TXT_VOD_16M, num, x, TFA_PASSOS_Y, 0, cor, TF_CEN);
    tfTexto(c, TXT_VOD_16M, nome[i], x + 21, TFA_PASSOS_Y, c->w - 16 - x - 21, cor, TF_ESQ);
    x += 25 + tfLargura(TXT_VOD_16M, nome[i]) + vao;
  }
}
// A linha de 88 com a marca (imagem) ou o icone num circulo; `val` a direita, seta se `chev`.
static inline void tfAssLinha(TfCena *c, float y, int foco, TfDesenho marca, int p, const char *icone, const char *tit,
                              const char *sub, const char *val, int chev, PonteiroFn focar, PonteiroFn agir, int i) {
  GfxRect r = { 32, y, c->w - 64, TFA_LINHA_H };
  float x = marca || icone ? 120 : 52, fim = c->w - (chev ? 91 : 53), yc = y + 44;
  if (foco) tfFoco(c, TFF_LINHA, r, TF_R_LINHA);
  tfAlvo(c, r, focar, agir, i, 0);
  if (marca) tfLivre(c, marca, (GfxRect){ 52, yc - 24, 48, 48 }, p);
  else if (icone) { tfRet(c, (GfxRect){ 52, yc - 24, 48, 48 }, 24, ajustes_vidro() ? NV_C_GLASS_CHIP : NV_C_SOLID_CHIP); tfIcone(c, icone, 76, yc, 22, NV_C_GLASS_FG); }
  if (chev) tfIcone(c, "aj_chevron-right", c->w - 63, yc, 20, NV_C_GLASS_FG_66);
  if (val && val[0]) { float lv = fminf(tfLargura(TXT_VOD_22M, val), 240); tfTexto(c, TXT_VOD_22M, val, fim, yc, lv + 1, NV_C_GLASS_FG_66, TF_DIR); fim -= lv + 20; }
  if (sub && sub[0]) {
    tfTexto(c, TXT_VOD_22M, tit, x, yc - 12, fim - x, NV_C_GLASS_FG, TF_ESQ);
    tfTexto(c, TXT_VOD_16M, sub, x, yc + 16, fim - x, NV_C_GLASS_FG_66, TF_ESQ);
  } else tfTexto(c, TXT_VOD_22M, tit, x, yc, fim - x, NV_C_GLASS_FG, TF_ESQ);
}
// O campo com o rotulo em cima; `pilula` (Mostrar/Ocultar) fica dentro, a direita,
// e fPilula diz que o foco esta nela. y = topo do rotulo; devolve o do proximo.
static inline float tfAssCampo(TfCena *c, float y, const char *rot, const char *valor, const char *dica, int foco,
                               const char *pilula, int fPilula, PonteiroFn focar, PonteiroFn agir, int i, int iPil) {
  GfxRect r = { 32, y + 35, c->w - 64, TFA_CAMPO_H };
  float lp = pilula ? tfLargura(TXT_VOD_18B, pilula) + 40 : 0, yc = r.y + 36;
  tfTexto(c, TXT_VOD_22M, rot, 32, y + 13, c->w - 64, foco || fPilula ? NV_C_GLASS_FG : NV_C_GLASS_FG_66, TF_ESQ);
  if (foco) tfFoco(c, TFF_CAMPO, r, 16);
  else tfRet(c, r, 16, ajustes_vidro() ? NV_C_GLASS_KEY : NV_C_SOLID_KEY);
  tfAlvo(c, r, focar, agir, i, 0);
  tfTexto(c, TXT_VOD_22M, valor && valor[0] ? valor : dica, 56, yc, r.w - 48 - (lp ? lp + 8 : 0), valor && valor[0] ? NV_C_GLASS_FG : NV_C_GLASS_FG_55, TF_ESQ);
  if (pilula) {
    GfxRect q = { r.x + r.w - 12 - lp, yc - 24, lp, 48 };
    if (fPilula) tfFoco(c, TFF_BRANCO, q, 24); else tfRet(c, q, 24, ajustes_vidro() ? NV_C_GLASS_SEG_ON : NV_C_SOLID_SEG_ON);
    tfTexto(c, TXT_VOD_18B, pilula, q.x + lp * 0.5f, yc, 0, fPilula ? NV_C_OSK_FOCUS_INK : NV_C_GLASS_FG_88, TF_CEN);
    tfAlvo(c, q, focar, agir, iPil, 0);
  }
  return y + TFA_CAMPO_P;
}
// Botao de texto da fila de um formulario: 24 de respiro, 20 de vao; o do foco vira a
// pilula branca. `forte` = a acao principal em negrito. Devolve o x do proximo.
static inline float tfAssBotaoIc(TfCena *c, float x, float y, const char *icone, const char *rot, int forte, int foco,
                                 int ativo, PonteiroFn focar, PonteiroFn agir, int i) {
  TxtEstilo e = forte || foco ? TXT_VOD_22B : TXT_VOD_22M;
  float ic = icone ? 32 : 0, w = tfLargura(e, rot) + 48 + ic;
  unsigned cor = !ativo ? NV_C_GLASS_FG_38 : foco ? NV_C_OSK_FOCUS_INK : NV_C_GLASS_FG;
  if (foco) tfFoco(c, TFF_BRANCO, (GfxRect){ x, y, w, TF_BOTAO_H }, TF_BOTAO_H * 0.5f);
  if (icone) tfIcone(c, icone, x + 34, y + TF_BOTAO_H * 0.5f, 22, cor);
  tfTexto(c, e, rot, x + (w + ic) * 0.5f, y + TF_BOTAO_H * 0.5f, 0, cor, TF_CEN);
  if (ativo) tfAlvo(c, (GfxRect){ x, y, w, TF_BOTAO_H }, focar, agir, i, 0);
  return x + w + 20;
}
static inline float tfAssBotao(TfCena *c, float x, float y, const char *rot, int forte, int foco, int ativo,
                               PonteiroFn focar, PonteiroFn agir, int i) {
  return tfAssBotaoIc(c, x, y, NULL, rot, forte, foco, ativo, focar, agir, i);
}
// O cabecalho de um erro: o ponto vermelho, a frase e o porque. Devolve o y dos botoes.
static inline float tfAssErro(TfCena *c, float y, const char *tit, const char *txt) {
  int n;
  tfPonto(c, 57, y + 21, NV_C_PRESSURE_CRIT);
  tfTexto(c, TXT_VOD_28B, tit, 76, y + 21, c->w - 108, NV_C_GLASS_FG, TF_ESQ);
  n = tfBloco(c, TXT_VOD_21R, txt, 52, y + 64, c->w - 104, 29, NV_C_GLASS_FG_88, 5);
  return y + 73 + 29.0f * (float)n;
}
// Estado ao vivo: o ponto e a frase de 16.
static inline void tfAssEstado(TfCena *c, float x, float yc, unsigned ponto, const char *txt) {
  tfPonto(c, x + 5, yc, ponto);
  tfTexto(c, TXT_VOD_16M, txt, x + 20, yc, c->w - 32 - x - 20, NV_C_GLASS_FG_88, TF_ESQ);
}
// O codigo com prazo: a barra de 2 px que esvazia (0..1).
static inline void tfAssPrazo(TfCena *c, float x, float y, float w, float resta) {
  tfRet(c, (GfxRect){ x, y, w, 2 }, 1, NV_C_GLASS_DIVIDER);
  if (resta > 0) tfRet(c, (GfxRect){ x, y, w * fminf(1, resta), 2 }, 1, NV_C_GLASS_FG_88);
}
static inline void tfAssPessoal(TfCena *c, float yc) {
  tfIcone(c, "aj_lock", 41, yc, 18, NV_C_GLASS_FG_66);
  tfTexto(c, TXT_VOD_16M, i18n("Código pessoal e temporário"), 60, yc, c->w - 92, NV_C_GLASS_FG_66, TF_ESQ);
}
#endif
