// As pecas da ilha de lista e do inspetor de "Gerenciar add-ons" e "Plugins"
// (TV deitada). Tudo e montado numa cena de folhatv.h e so redesenhado; medidas
// em px de 1080p a partir do canto da ilha.
#ifndef NV_AJUSTES_SUBPAG_H
#define NV_AJUSTES_SUBPAG_H
#include "folhatv.h"
#define SP_LIN_Y   93.6f    // a primeira linha
#define SP_LIN_P   86.0f    // passo
#define SP_LIN_H   84.0f
#define SP_X       36.0f    // recuo do inspetor e do titulo
#define SP_FATO_P  38.7f
#define SP_ACAO_P  80.0f

static inline void spTitulo(TfCena *c, const char *t) { tfTexto(c, TXT_VOD_40B, t, SP_X, 53, c->w - 72, NV_C_GLASS_FG, TF_ESQ); }
// O texto do inspetor: titulo 28 e a explicacao. Devolve o centro da ultima linha.
static inline float spCabeca(TfCena *c, const char *t, const char *desc) {
  int n;
  tfTexto(c, TXT_VOD_28B, t, SP_X, 45, c->w - 72, NV_C_GLASS_FG, TF_ESQ);
  if (!desc || !desc[0]) return 57;
  n = tfBloco(c, TXT_VOD_21R, desc, SP_X, 87, fminf(780, c->w - 72), 29.4f, NV_C_GLASS_FG_88, 4);
  return 87 + 29.4f * (float)(n - 1);
}
static inline float spFato(TfCena *c, float y, const char *rot, const char *val) {
  if (!val || !val[0]) return y;
  tfTexto(c, TXT_VOD_16M, rot, SP_X, y, 140, NV_C_GLASS_FG_66, TF_ESQ);
  tfTexto(c, TXT_VOD_22M, val, 184, y, c->w - 184 - SP_X, NV_C_GLASS_FG, TF_ESQ);
  return y + SP_FATO_P;
}
// A pilula das paginas: h 56, icone em x+20. So a do foco tem fundo.
static inline float spBotao(TfCena *c, float x, float y, const char *rot, const char *ic, int foco, int ativo, PonteiroFn focar, int a, int b) {
  float ini = ic ? 52 : 24, w = ini + tfLargura(TXT_VOD_22B, rot) + 24;
  unsigned cor = ativo ? NV_C_GLASS_FG : NV_C_GLASS_FG_38;
  if (foco) tfFoco(c, TFF_ACENTO, (GfxRect){ x, y, w, 56 }, 28);
  if (ic) tfIcone(c, ic, x + 31, y + 28, 22, cor);
  tfTexto(c, foco ? TXT_VOD_22B : TXT_VOD_22M, rot, x + ini, y + 28, 0, cor, TF_ESQ);
  if (ativo) tfAlvo(c, (GfxRect){ x, y, w, 56 }, focar, NULL, a, b);
  return w;
}
// Linha da lista. `foco` 1 = com a placa, 2 = o dono do inspetor (so o negrito).
// tom: 0 neutro, 1 ambar, 2 ponto vermelho e texto cheio.
static inline void spLinha(TfCena *c, float y, const char *rot, const char *sub, const char *val, const char *ic, TfDesenho marca,
                           int foco, int apagada, int tom, int chev, PonteiroFn focar, int a) {
  float x = marca ? 100 : 78, dir = c->w - 48, w;
  unsigned t = apagada && !foco ? NV_C_GLASS_FG_55 : NV_C_GLASS_FG, s = tom == 1 ? NV_C_PRESSURE_WARN : tom == 2 ? NV_C_GLASS_FG_88 : NV_C_GLASS_FG_66;
  GfxRect r = { 16, y, c->w - 32, SP_LIN_H };
  if (foco == 1) tfFoco(c, TFF_LINHA, r, TF_R_LINHA);
  if (marca) tfLivre(c, marca, (GfxRect){ 36, y + 18, 48, 48 }, 0);
  else tfIcone(c, ic, 49, y + 42, 26, t);
  if (chev) { tfIcone(c, "aj_chevron-right", dir, y + 42, 22, NV_C_GLASS_FG_66); dir -= 28; }
  if (val && val[0]) { tfTexto(c, TXT_VOD_22M, val, dir + 12, y + 42, 220, NV_C_GLASS_FG_66, TF_DIR); dir -= tfLargura(TXT_VOD_22M, val) + 12; }
  w = dir - 12 - x;
  if (!sub || !sub[0]) tfTexto(c, foco == 2 ? TXT_VOD_22B : TXT_VOD_22M, rot, x, y + 42, w, t, TF_ESQ);
  else {
    tfTexto(c, foco == 2 ? TXT_VOD_22B : TXT_VOD_22M, rot, x, y + 31, w, t, TF_ESQ);
    if (tom == 2) { tfPonto(c, x + 5, y + 56, NV_C_PRESSURE_CRIT); x += 17; w -= 17; }
    tfTexto(c, TXT_VOD_16M, sub, x, y + 56, w, s, TF_ESQ);
  }
  tfAlvo(c, r, focar, NULL, a, 0);
}
// Linha de acao no inspetor.
static inline void spAcao(TfCena *c, float y, const char *rot, const char *sub, const char *val, const char *ic, TfDesenho marca, int foco, int chev, PonteiroFn focar, int a, int b) {
  float x = marca ? 120 : 95.5f, w = c->w - 72, dir = SP_X + w - 32;
  GfxRect r = { SP_X, y, w, 76 };
  if (foco) tfFoco(c, TFF_LINHA, r, TF_R_LINHA);
  if (marca) tfLivre(c, marca, (GfxRect){ 56, y + 14, 48, 48 }, 0);
  else tfIcone(c, ic, 68, y + 38, 26, NV_C_GLASS_FG);
  if (chev && foco) tfIcone(c, "aj_chevron-right", dir, y + 38, 22, NV_C_GLASS_FG_66);
  if (val && val[0]) tfTexto(c, TXT_VOD_22M, val, dir + (chev ? -20 : 10), y + 38, 200, NV_C_GLASS_FG_66, TF_DIR);
  tfTexto(c, foco ? TXT_VOD_22B : TXT_VOD_22M, rot, x, y + 27, dir - 60 - x, NV_C_GLASS_FG, TF_ESQ);
  tfTexto(c, TXT_VOD_16M, sub, x, y + 52, dir - 60 - x, NV_C_GLASS_FG_66, TF_ESQ);
  tfAlvo(c, r, focar, NULL, a, b);
}
#endif
