// AS PAGINAS DOS AJUSTES EM CENA (Fluxo 08, rodada 2): conectar, conta conectada,
// servidores e assistentes. A cena e a de folhatv.h (montada so quando algo muda), aqui
// deitada na pagina de 1316 x 880 no lugar da folha: cabecalho com a marca, cartoes,
// linhas de 80, botoes de 56 e as etapas na coluna ao lado.
#ifndef NV_AJUSTES_CENA_H
#define NV_AJUSTES_CENA_H
#include "folhatv.h"
#include "tex_cache.h"

#define AC_PAD   40.0f
#define AC_Y    151.0f    // onde o corpo comeca
#define AC_R     26.0f
#define AC_LN    80.0f
#define AC_LP    92.0f
#define AC_BT    56.0f
#define AC_FG    NV_C_GLASS_FG
#define AC_88    NV_C_GLASS_FG_88
#define AC_66    NV_C_GLASS_FG_66
#define AC_38    NV_C_GLASS_FG_38
enum { AC_PLEX = 0, AC_JELLYFIN, AC_EMBY, AC_RD, AC_TB, AC_PM, AC_AD, AC_TRAKT, AC_SIMKL, AC_DISCORD, AC_XTREAM, AC_STALKER, AC_M3U, AC_NEUTRO, AC_ERRO };
typedef struct { const char *arq, *ic; unsigned cor; } AcMarca;
static const AcMarca AC_MARCAS[] = {
  { "plex", NULL, NV_C_AJ_MARCA_PLEX }, { "jellyfin", NULL, NV_C_AJ_MARCA_JELLYFIN }, { "emby", NULL, NV_C_AJ_MARCA_EMBY },
  { "realdebrid", NULL, NV_C_AJ_MARCA_REALDEBRID }, { "torbox", NULL, NV_C_AJ_MARCA_TORBOX }, { "premiumize", NULL, NV_C_AJ_MARCA_PREMIUMIZE },
  { NULL, "AD", NV_C_AJ_MARCA_ALLDEBRID }, { "trakt", NULL, NV_C_AJ_MARCA_TRAKT }, { "simkl", NULL, NV_C_AJ_MARCA_SIMKL },
  { NULL, "aj_message-circle", NV_C_AJ_MARCA_DISCORD }, { NULL, "aj_radio-tower", NV_C_AJ_MARCA_XTREAM }, { NULL, "aj_satellite-dish", NV_C_AJ_MARCA_STALKER },
  { NULL, "aj_list-music", NV_C_AJ_MARCA_M3U }, { NULL, "aj_settings", NV_C_GLASS_FG }, { NULL, "aj_wifi-off", NV_C_PRESSURE_CRIT },
};
static inline void acMarcaDes(GfxRect r, int p, float a) {
  const AcMarca *m = &AC_MARCAS[p & 63];
  float g = gfx_opacidade_grupo;
  if (m->arq) {
    char rel[64], c[1100];
    GLuint t;
    float asp, w = r.w, h = r.h;
    snprintf(rel, sizeof rel, "ajustes/marcas/%s.png", m->arq);
    gfx_arte_caminho(rel, c, sizeof c);
    if ((p & 63) == AC_SIMKL) gfx_cor(r, 0.16f, GFX_TOK_RGB(NV_C_GLASS_FG), a);
    if (!(t = tex_obter_larg(c, r.w))) return;
    asp = tex_aspecto(c); if (asp <= 0) asp = 1;
    if (asp > 1) h = w / asp; else w = h * asp;
    gfx_opacidade_grupo = g * a;
    gfx_rect((GfxRect){ r.x + (r.w - w) * 0.5f, r.y + (r.h - h) * 0.5f, w, h }, t, GFX_TEXTO, 0, 0, 0, 0, 1, 1, 1, 1);
    gfx_opacidade_grupo = g;
  } else if (strncmp(m->ic, "aj_", 3)) {
    TxtLinha l = txt_linha_bruta(TXT_G26B, m->ic, GFX_TOK_BYTES(NV_C_AJ_FOCO_TINTA), 255);
    gfx_cor(r, 0.3f, GFX_TOK_RGB(m->cor), a);
    txt_desenhar_alpha(l, r.x + (r.w - l.w) * 0.5f, r.y + (r.h - l.h) * 0.5f, a);
  } else {
    gfx_cor(r, 0.28f, GFX_TOK_RGB(m->cor), 0.26f * a);
    gfx_icone((GfxRect){ r.x + r.w * 0.24f, r.y + r.h * 0.24f, r.w * 0.52f, r.h * 0.52f }, m->ic, GFX_TOK_RGB((p & 63) == AC_ERRO ? NV_C_PRESSURE_CRIT : NV_C_GLASS_FG), a);
  }
}
// A cor funda de um cartao: a propria marca, escura e saturada, sem veu branco por cima.
// A luz fica no alto a direita, longe do logo, que precisa do fundo escuro.
static inline void acCorFunda(GfxRect r, float raio, unsigned cor, float forte, float a) {
  float cr = GFX_TOK_R(cor), cg = GFX_TOK_G(cor), cb = GFX_TOK_B(cor), m = (cr + cg + cb) / 3.0f, k = 0.15f + 0.07f * forte, l = 0.50f + 0.14f * forte;
  cr = fmaxf(0, m + (cr - m) * 1.25f); cg = fmaxf(0, m + (cg - m) * 1.25f); cb = fmaxf(0, m + (cb - m) * 1.25f);   // o escuro come saturacao
  gfx_cor(r, raio, fminf(1, cr * k), fminf(1, cg * k), fminf(1, cb * k), 0.96f * a);
  gfx_luz_canto(r, raio, r.w * 0.96f, -r.h * 0.06f, fmaxf(r.w, r.h) * 1.35f, fminf(1, cr * l), fminf(1, cg * l), fminf(1, cb * l), 0.95f * a);
}
// Superficie sem marca: mais funda que a pagina. Nada aqui tem contorno.
static inline void acNeutraFunda(GfxRect r, float raio, float a) {
  gfx_cor(r, raio, 0, 0, 0, 0.30f * a);
}
// O cartao: p = marca | 64 forte (em foco, ou o principal da pagina).
static inline void acCartaoDes(GfxRect r, int p, float a) {
  float raio = AC_R / r.h;
  int forte = p & 64;
  if ((p & 63) == AC_NEUTRO) { acNeutraFunda(r, raio, a); if (forte) gfx_cor(r, raio, 1, 1, 1, 0.17f * a); return; }
  acCorFunda(r, raio, AC_MARCAS[p & 63].cor, forte ? 1.0f : 0.0f, a);
}
static inline void acCartao(TfCena *c, GfxRect r, int marca, int forte) { tfLivre(c, acCartaoDes, r, marca | (forte ? 64 : 0)); }
static inline void acLinhaDes(GfxRect r, int p, float a) { (void)p; acNeutraFunda(r, 20.0f / r.h, a); }
static inline void acFundoDes(GfxRect r, int p, float a) { gfx_cor(r, 20.0f / r.h, 1, 1, 1, (float)p * 0.001f * a); }
static inline void acFimFundo(TfCena *c) { c->base = c->n; }   // o que veio ate aqui fica atras do foco

static inline void acCabeca(TfCena *c, int marca, const char *tit, const char *res) {
  float x = AC_PAD;
  if (marca >= 0) { tfLivre(c, acMarcaDes, (GfxRect){ x, 50, 64, 64 }, marca); x += 84; }
  tfTexto(c, TXT_VOD_38B, tit, x, 63, c->w - AC_PAD - x, AC_FG, TF_ESQ);
  tfTexto(c, TXT_AJ_TEXTO, res, x, 107, c->w - AC_PAD - x, AC_88, TF_ESQ);
}
// A linha de acao: icone, nome, detalhe e a seta.
static inline void acLinha(TfCena *c, GfxRect r, const char *ic, const char *rot, const char *det, int foco, PonteiroFn focar, PonteiroFn agir, int i) {
  float yc = r.y + r.h * 0.5f;
  if (!foco) tfLivre(c, acLinhaDes, r, 0);
  if (foco) tfFoco(c, TFF_PLACA, r, 20);
  tfIcone(c, ic, r.x + 38, yc, 28, AC_FG);
  if (det && det[0]) {
    tfTexto(c, TXT_G23B, rot, r.x + 70, yc - 14, r.w - 130, AC_FG, TF_ESQ);
    tfTexto(c, TXT_AJ_18, det, r.x + 70, yc + 16, r.w - 130, foco ? AC_88 : AC_66, TF_ESQ);
  } else tfTexto(c, TXT_G23B, rot, r.x + 70, yc, r.w - 130, AC_FG, TF_ESQ);
  tfIcone(c, "aj_chevron-right", r.x + r.w - 35, yc, 22, foco ? AC_FG : AC_66);
  tfAlvo(c, r, focar, agir, i, 0);
}
static inline void acPapelDes(GfxRect r, int p, float a) { (void)p; foco_papel(r, 14, a); }
// O botao de 56: cinza parado, branco com volume no foco. w 0 = o do texto.
static inline float acBotaoLarg(const char *ic, const char *rot) { return 48.0f + (ic ? 34.0f : 0) + tfLargura(TXT_G21B, rot); }
static inline float acBotao(TfCena *c, float x, float y, float w, const char *ic, const char *rot, int foco, int ativo, PonteiroFn focar, PonteiroFn agir, int i) {
  float tw = tfLargura(TXT_G21B, rot), larg = w > 0 ? w : acBotaoLarg(ic, rot), cx, max = larg - 32 - (ic ? 34 : 0);
  GfxRect r = { x, y, larg, AC_BT };
  if (tw > max) tw = max;
  cx = x + (larg - tw - (ic ? 34 : 0)) * 0.5f;
  tfLivre(c, acFundoDes, r, foco ? 0 : 80);
  if (foco) tfFoco(c, TFF_BRANCO, r, 18);
  if (ic) { tfIcone(c, ic, cx + 11, y + 28, 22, ativo ? AC_FG : AC_38); cx += 34; }
  tfTexto(c, TXT_G21B, rot, cx, y + 28, max + 1, ativo ? AC_FG : AC_38, TF_ESQ);
  if (ativo) tfAlvo(c, r, focar, agir, i, 0);
  return larg;
}
static inline void acEstado(TfCena *c, float x, float yc, unsigned cor, const char *s, float w) {
  tfPonto(c, x + 5, yc, cor);
  tfTexto(c, TXT_AJ_18, s, x + 20, yc, w - 20, AC_FG, TF_ESQ);
}
static inline float acDado(TfCena *c, float x, float y, float w, const char *n, const char *v) {
  if (!v || !v[0]) return y;
  tfTexto(c, TXT_AJ_18, n, x, y + 14, 156, AC_66, TF_ESQ);
  tfTexto(c, TXT_G21B, v, x + 166, y + 14, w - 166, AC_FG, TF_ESQ);
  return y + 38;
}
static inline void acNota(TfCena *c, float x, float yBase, float w, const char *ic, const char *s) {   // yBase = o pe
  int n0 = c->n, n = tfBloco(c, TXT_AJ_18, s, x + 34, 0, w - 34, 25, AC_66, 3), i;
  float y = yBase - 25.0f * (float)n + 12.5f;
  for (i = n0; i < c->n; i++) c->c[i].r.y += y;
  tfIcone(c, ic, x + 11, y, 22, AC_66);
}
// Uma dica: icone e ate tres linhas. Devolve o y da proxima.
static inline float acDica(TfCena *c, float x, float y, float w, const char *ic, unsigned cor, const char *s) {
  int n = tfBloco(c, TXT_AJ_SUB, s, x + 38, y + 14, w - 38, 28, AC_88, 3);
  tfIcone(c, ic, x + 12, y + 14, 24, cor);
  return y + 28.0f * (float)n + 18;
}
static inline void acNumeroDes(GfxRect r, int p, float a) { (void)p; gfx_cor(r, 0.5f, 1, 1, 1, 0.11f * a); }
static inline float acPasso(TfCena *c, float x, float y, float w, int num, const char *t, const char *d) {
  char s[8];
  int n;
  snprintf(s, sizeof s, "%d", num);
  tfLivre(c, acNumeroDes, (GfxRect){ x, y, 40, 40 }, 0);
  tfTexto(c, TXT_G21B, s, x + 20, y + 20, 0, AC_FG, TF_CEN);
  tfTexto(c, TXT_G23B, t, x + 58, y + 14, w - 58, AC_FG, TF_ESQ);
  n = tfBloco(c, TXT_AJ_18, d, x + 58, y + 44, w - 58, 25, AC_66, 2);
  return y + 56 + 25.0f * (float)n;
}
// O interruptor: a mesma forma da linha dos Ajustes.
static inline void acChaveDes(GfxRect r, int p, float a) {
  int on = p & 1, claro = p & 2 && ajustes_foco_branco();   // 2 = sobre a placa branca do foco
  if (claro) gfx_cor(r, 0.5f, GFX_TOK_RGB(foco_tinta()), (on ? 0.88f : 0.30f) * a);
  else gfx_cor(r, 0.5f, 1, 1, 1, (on ? 0.38f : 0.16f) * a);
  gfx_cor((GfxRect){ r.x + (on ? 26.0f : 4.0f), r.y + 4, 22, 22 }, 0.5f, GFX_TOK_RGB(NV_C_GLASS_FG), (on || claro ? 1.0f : 0.45f) * a);
}
// O codigo em caixas (svODf). `venc` = nao vale mais.
static inline void acCaixaDes(GfxRect r, int p, float a) {
  int venc = p & 64;
  gfx_cor(r, 18.0f / r.h, 0, 0, 0, (venc ? 0.22f : 0.42f) * a);
}
static inline void acCodigo(TfCena *c, float x, float y, float w, const char *cod, int casas, int marca, int venc) {
  int n = (int)strlen(cod), i;
  float vao, lw;
  if (n > 0) casas = n;
  if (casas < 1) casas = 4;
  vao = casas > 6 ? 8 : 14;
  lw = fminf(126, (w - vao * (float)(casas - 1)) / (float)casas);
  for (i = 0; i < casas; i++) {
    GfxRect r = { x + (lw + vao) * (float)i, y, lw, 148 };
    char l[2] = { i < n ? cod[i] : 0, 0 };
    tfLivre(c, acCaixaDes, r, marca | (venc ? 64 : 0));
    if (l[0]) tfTexto(c, lw < 74 ? TXT_VOD_52B : TXT_AJ_NUM64, l, r.x + lw * 0.5f, y + 74, 0, venc ? AC_38 : AC_FG, TF_CEN);
  }
}
// As etapas na coluna de 372, no lugar da lista de menus.
static inline void acEtapas(TfCena *c, const char *tit, const char *const *nome, int n, int at) {
  float y = 92;
  int i;
  tfTexto(c, tfLargura(TXT_AJ_INSP, tit) > c->w - 64 ? TXT_ILHA_NOME_L : TXT_AJ_INSP, tit, 32, 48, c->w - 64, AC_FG, TF_ESQ);
  for (i = 0; i < n; i++, y += 70) {
    unsigned cor = i == at ? AC_FG : AC_66;
    char s[8];
    if (i == at) tfLivre(c, acFundoDes, (GfxRect){ 12, y, c->w - 24, 60 }, 130);
    snprintf(s, sizeof s, "%d", i + 1);
    if (i < at) tfIcone(c, "aj_check", 45, y + 30, 26, NV_C_PRESSURE_OK);
    else { tfLivre(c, acNumeroDes, (GfxRect){ 30, y + 15, 30, 30 }, 0); tfTexto(c, TXT_AJ_16B, s, 45, y + 30, 0, cor, TF_CEN); }
    tfTexto(c, i == at ? TXT_G23B : TXT_AJ_ITEM, nome[i], 76, y + 30, c->w - 92, cor, TF_ESQ);
  }
}
// Uma cena de folha (84 de topo, recuo 32) assentada na pagina: o titulo vira o cabecalho.
static inline void acAssentar(TfCena *c, float topo, int marca, const char *res) {
  float dy = AC_Y - topo;
  char t[200];
  int i;
  for (i = 0; i < c->n; i++) if (c->c[i].t != TFC_ROLA_FIM) { c->c[i].r.x += 8; c->c[i].r.y += dy; }
  c->f.x += 8; c->f.y += dy;
  snprintf(t, sizeof t, "%s", c->s + c->tit);
  acCabeca(c, marca, t, res);
}
// Uma pagina nova; o tamanho e o da coluna que a hospeda.
static inline TfCena *acMontar(Folha *f, int id, int etapa, GfxRect pag) {
  f->desliza = 1;
  return tfMontar(f, id, etapa, pag.w, "", 0);
}
#endif
