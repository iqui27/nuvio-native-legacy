// Pecas desenhadas do guia das novidades e das dicas do controle: ver guiapecas.h.
#include "guiapecas.h"
#include "ajustes.h"
#include "idioma.h"
#include "layout.h"
#include "logoapp.h"
#include "menu.h"
#include "nv_tokens.h"
#include "tex_cache.h"
#include "text.h"
#include "papel_texto.h"
#include <math.h>
#include <stdio.h>
#include <time.h>

int gpc_faltas;
int gpc_material = -1;
static char dirArte[512] = "deploy/app/art";

void gpc_dir(const char *d) { if (d && d[0]) snprintf(dirArte, sizeof dirArte, "%s", d); }
int  gpc_vidro(void) { return gpc_material < 0 ? ajustes_vidro() : gpc_material; }

const char *gpc_arte(const char *rel) {
  static char caminho[10][600];
  static int n;
  char *b = caminho[n++ % 10];
  snprintf(b, sizeof caminho[0], "%s/%s", dirArte, rel);
  return b;
}
void gpc_img(const char *rel, GfxRect r, float raioPx, float a) {
  const char *c = gpc_arte(rel);
  GLuint t = tex_obter_larg(c, r.w > r.h * 1.78f ? r.w : r.h * 1.78f);
  if (!t) {
    gfx_cor(r, raioPx / r.h, GFX_TOK_RGB(NV_C_GLASS_BG), a);
    if (!tex_falhou(c)) gpc_faltas++;
    return;
  }
  gfx_tex_aspect_atual = tex_aspecto(c);
  gfx_card_forcar_cover_atual = 1.0f;
  gfx_rect(r, t, GFX_CARD, 1.0f, 0, 0, raioPx / r.h, 0, 0, 0, a);
  gfx_card_forcar_cover_atual = 0.0f;
  gfx_tex_aspect_atual = 0.0f;
}
// Logo do titulo inteiro em maxW x maxH, alinhado a esquerda; devolve a largura.
static float marcaEm(const char *c, float x, float y, float maxW, float maxH, float a) {
  GLuint t = tex_obter_larg(c, maxW);
  float asp, w, h;
  if (!t) { if (!tex_falhou(c)) gpc_faltas++; return 0; }
  asp = tex_aspecto(c);
  if (asp <= 0.0f) asp = 1.0f;
  w = maxW; h = w / asp;
  if (h > maxH) { h = maxH; w = h * asp; }
  gfx_tex_aspect_atual = asp;
  gfx_rect((GfxRect){ x, y, w, h }, t, GFX_ARTE, 0, 0, 0, 0, 1, 1, 1, a);
  gfx_tex_aspect_atual = 0.0f;
  return w;
}

float gpc_marca(const char *rel, float x, float y, float maxW, float maxH, float a) {
  return marcaEm(gpc_arte(rel), x, y, maxW, maxH, a);
}
static float marcaDoApp(float x, float y, float maxW, float maxH, float a) {
  return marcaEm(logoapp_caminho(logoapp_atual(), LOGO_F_HORIZONTAL), x, y, maxW, maxH, a);
}

// ------------------------------------------------------------------ tinta
static unsigned comAlfa(unsigned cor, float k) {
  float v = (float)(cor & 255u) * fminf(1.0f, fmaxf(0.0f, k));
  return (cor & ~255u) | (unsigned)(v + 0.5f);
}
static void cor(GfxRect r, float raioPx, unsigned tok, float a) {
  gfx_cor(r, fminf(0.5f, raioPx / fmaxf(1.0f, r.h)), GFX_TOK_RGB(tok), GFX_TOK_A(tok) * a);
}
static void aro(GfxRect r, float raioPx, unsigned tok, float a) {
  gfx_anel(r, fminf(0.5f, raioPx / fmaxf(1.0f, r.h)), 1.0f, GFX_TOK_RGB(tok), GFX_TOK_A(tok) * a);
}
static void ico(const char *n, float cx, float cy, float d, unsigned tok, float a) {
  unsigned antes = tex_n_falta;
  gfx_icone((GfxRect){ cx - d * 0.5f, cy - d * 0.5f, d, d }, n, GFX_TOK_RGB(tok), GFX_TOK_A(tok) * a);
  if (tex_n_falta != antes) gpc_faltas++;   // a cena so congela com os icones prontos
}
// Texto centrado em cy. `al`: 0 a esquerda de x, 1 centrado, 2 a direita.
// Nomes proprios passam em `bruto`; frases do app passam pela traducao.
static float tx(TxtEstilo e, const char *s, int bruto, float x, float cy, int al,
                float maxW, unsigned tok, float a) {
  TxtLinha l = bruto ? txt_linha_corta_bruta(e, s, GFX_TOK_BYTES(tok), 255, maxW)
                     : txt_linha_corta(e, s, GFX_TOK_BYTES(tok), 255, maxW);
  if (al == 1) x -= (float)l.w * 0.5f;
  else if (al == 2) x -= (float)l.w;
  if (a > 0.0f) txt_desenhar_alpha(l, x, cy - (float)l.h * 0.5f, a * GFX_TOK_A(tok));
  return (float)l.w;
}
#define FG   NV_C_GLASS_FG
#define FG66 NV_C_GLASS_FG_66
#define FG88 NV_C_GLASS_FG_88

void gpc_fundo_tela(float a) {
  if (gpc_vidro() && a > 0.002f)
    gfx_cor((GfxRect){ 0, 0, NV_TELA_W, NV_TELA_H }, 0, GFX_TOK_RGB(NV_C_GLASS_BG), 0.72f * a);
}
void gpc_painel(GfxRect r, float raioPx, float a) {
  int v = gpc_vidro();
  gfx_sombra_caixa(r, raioPx, 0, 12, 32, comAlfa(NV_C_FLOW00_SHADOW, a));
  cor(r, raioPx, v ? NV_C_GLASS_MODAL : NV_C_ISLAND_SOLID_FILL_MODAL, a);
  aro(r, raioPx, v ? NV_C_STROKE_SOFT : NV_C_ISLAND_SOLID_STROKE, a);
}
void gpc_cartao(GfxRect r, float raioPx, float a) {
  int v = gpc_vidro();
  cor(r, raioPx, v ? NV_C_GLASS_CHIP : NV_C_SOLID_CHIP, a);
  aro(r, raioPx, v ? NV_C_GLASS_HIGHLIGHT : NV_C_ISLAND_SOLID_STROKE, a);
}
static float chip(const char *ic, const char *rot, float x, float y, float h, TxtEstilo e, int aceso, float a) {
  float pad = h * 0.42f, d = h * 0.44f, w = pad * 2.0f + (ic ? d + 6.0f : 0.0f);
  unsigned tinta = aceso ? NV_C_FOCUS_ROW_INK : FG;
  TxtLinha l = txt_linha_corta(e, rot, GFX_TOK_BYTES(tinta), 255, 320.0f);
  w += (float)l.w;
  if (aceso) cor((GfxRect){ x, y, w, h }, h * 0.5f, NV_C_FOCUS_ROW_BG, a);
  else gpc_cartao((GfxRect){ x, y, w, h }, h * 0.5f, a);
  if (ic) ico(ic, x + pad + d * 0.5f, y + h * 0.5f, d, tinta, a);
  txt_desenhar_alpha(l, x + pad + (ic ? d + 6.0f : 0.0f), y + (h - (float)l.h) * 0.5f, a);
  return w;
}
static void barra(float x, float y, float w, float h, float f, unsigned tok, float a) {
  cor((GfxRect){ x, y, w, h }, h * 0.5f, NV_C_GLASS_HIGHLIGHT, a);
  cor((GfxRect){ x, y, w * f, h }, h * 0.5f, tok, a);
}
static void avatar(const char *ini, unsigned tok, float cx, float cy, float d, float a) {
  cor((GfxRect){ cx - d * 0.5f, cy - d * 0.5f, d, d }, d * 0.5f, tok, a);
  tx(d > 60.0f ? TXT_VOD_40B : d > 36.0f ? TXT_VOD_18B : TXT_VOD_14B, ini, 1, cx, cy, 1, d, FG, a);
}
// Arte de tela cheia no palco, com a sombra da esquerda e a da base.
static void fundo(const char *rel, float esq, float base) {
  GfxRect r = { 0, 0, GPC_PALCO_W, GPC_PALCO_H };
  const float px[] = { 0, 0.42f, 0.9f }, py[] = { 0.34f, 1.0f };
  const unsigned cx[] = { comAlfa(NV_C_GLASS_BG, esq), comAlfa(NV_C_GLASS_BG, esq * 0.62f), comAlfa(NV_C_GLASS_BG, 0) };
  const unsigned cy[] = { comAlfa(NV_C_GLASS_BG, 0), comAlfa(NV_C_GLASS_BG, base) };
  gpc_img(rel, r, NV_R_PANEL, 1);
  gfx_degrade(r, NV_R_PANEL, 1, 3, px, cx);
  gfx_degrade(r, NV_R_PANEL, 0, 2, py, cy);
}
static void cartaz(const char *rel, const char *nome, float x, float y, float w, float h) {
  gpc_img(rel, (GfxRect){ x, y, w, h }, NV_R_COMPACT, 1);
  aro((GfxRect){ x, y, w, h }, NV_R_COMPACT, NV_C_GLASS_HIGHLIGHT, 1);
  if (nome) tx(TXT_VOD_14M, nome, 1, x, y + h + 18.0f, 0, w, FG88, 1);
}
static void linhaT(char *b, size_t n, int t, int e, const char *resto) {
  char ep[32];
  snprintf(ep, sizeof ep, i18n("T%d E%d"), t, e);
  snprintf(b, n, "%s · %s", ep, resto);
}

// ------------------------------------------------------------------ pecas
void gpc_ilha(float x, float y, float w, float a) {
  GfxRect r = { x, y, w, 48 };
  gpc_painel(r, 24, a);
  cor((GfxRect){ x + 16, y + 20, 8, 8 }, 4, NV_C_SKY, a);
  ico("aj_bell", x + 42, y + 24, 18, NV_C_SKY, a);
  tx(TXT_VOD_14S, "Novo episódio de Andor", 0, x + 60, y + 24, 0, w - 160, FG, a);
  gpc_cartao((GfxRect){ x + w - 89, y + 11, 39, 26 }, 8, a);
  tx(TXT_VOD_14B, "OK", 1, x + w - 69.5f, y + 24, 1, 39, FG, a);
  avatar("A", NV_C_PROFILE_1, x + w - 26, y + 24, 28, a);
}

static void aviso(float x, float y, float w, float h, const char *ic, unsigned tok,
                  const char *t, int tBruto, const char *s, float f, float a) {
  gpc_cartao((GfxRect){ x, y, w, h }, NV_R_CARD, a);
  cor((GfxRect){ x + 15, y + 14, 34, 34 }, 17, NV_C_GLASS_CHIP, a);
  ico(ic, x + 32, y + 31, 18, tok, a);
  tx(TXT_VOD_16S, t, tBruto, x + 61, y + 22, 0, w - 76, FG, a);
  tx(TXT_VOD_14M, s, 1, x + 61, y + 42, 0, w - 76, FG66, a);
  if (f >= 0.0f) barra(x + 15, y + 60, w - 30, 4, f, tok, a);
}
void gpc_alertas(float x, float y, float a) {
  char b[96];
  GfxRect r = { x, y, 379, 423 };
  float cx = x + 20, cw = 340;
  gpc_painel(r, NV_R_PANEL, a);
  tx(TXT_VOD_18B, "Alertas e ao vivo", 0, x + 22, y + 31, 0, 230, FG, a);
  snprintf(b, sizeof b, i18n("%d ativos"), 4);
  tx(TXT_VOD_14M, b, 1, x + 357, y + 31, 2, 110, FG66, a);
  snprintf(b, sizeof b, i18n("T%d E%d chegou hoje"), 2, 4);
  aviso(cx, y + 58, cw, 62, "aj_tv", NV_C_SKY, "Novo episódio de Andor", 0, b, -1, a);
  snprintf(b, sizeof b, i18n("Baixando · %d%%"), 64);
  {
    char t[64];
    snprintf(t, sizeof t, "Severance · ");
    snprintf(t + 13, sizeof t - 13, i18n("T%d E%d"), 2, 4);
    aviso(cx, y + 132, cw, 76, "aj_download", NV_C_PRESSURE_OK, t, 1, b, 0.64f, a);
  }
  snprintf(b, sizeof b, "Past Lives · %s", i18n("Noite de filme"));
  aviso(cx, y + 220, cw, 62, "aj_users", NV_C_PROFILE_1, "Ana quer assistir", 0, b, -1, a);
  aviso(cx, y + 294, cw, 62, "aj_sparkles", NV_C_AMBER, "Atualização 2.1 pronta", 0,
        i18n("Instala ao fechar o Nuvio"), -1, a);
  chip(NULL, "Dispensar tudo", x + 22, y + 372, 31, TXT_VOD_14S, 0, a);
  tx(TXT_VOD_14M, "Voltar recolhe", 0, x + 357, y + 388, 2, 170, FG66, a);
}

static void salvo(const char *rel, const char *nome, const char *meta, float f, float x, float y, float a) {
  gpc_img(rel, (GfxRect){ x + 30, y, 36, 54 }, 8, a);
  tx(TXT_VOD_14M, nome, 1, x + 76, y + 15, 0, 380, FG, a);
  tx(TXT_VOD_13M, meta, 1, x + 76, y + 33, 0, 380, FG66, a);
  if (f >= 0.0f) barra(x + 76, y + 43, 384, 4, f, FG, a);
}
void gpc_salvos(float x, float y, float a) {
  static const struct { const char *ic, *t; } C[4] = {
    { "aj_arrow-up-down", "Ordenar" }, { "aj_layers", "Agrupar" },
    { "aj_layout-grid", "Estilo" }, { "aj_folder", "Categorias" }
  };
  char b[96], m[64];
  float cx = x + 21;
  gpc_painel((GfxRect){ x, y, 488, 540 }, NV_R_PANEL, a);
  tx(TXT_VOD_26B, "Salvos", 0, x + 21, y + 39, 0, 300, FG, a);
  for (int i = 0; i < 4; i++) {
    float resto = x + 488 - 12 - cx;
    if (resto < 80.0f) break;
    cx += chip(C[i].ic, C[i].t, cx, y + 72, 36, TXT_VOD_14M, 0, a) + 8;
  }
  snprintf(b, sizeof b, i18n("Continuar · %d"), 2);
  tx(TXT_VOD_13M, b, 1, x + 21, y + 130, 0, 300, FG66, a);
  snprintf(m, sizeof m, i18n("%d min restantes"), 22);
  linhaT(b, sizeof b, 2, 4, m);
  salvo("guia20/severance-poster.jpg", "Severance", b, 0.705f, x, y + 147, a);
  snprintf(m, sizeof m, i18n("%d min restantes"), 31);
  linhaT(b, sizeof b, 2, 3, m);
  salvo("guia20/andor-poster.jpg", "Andor", b, 0.42f, x, y + 219, a);
  snprintf(b, sizeof b, i18n("Salvos · %d"), 18);
  tx(TXT_VOD_13M, b, 1, x + 21, y + 302, 0, 300, FG66, a);
  snprintf(b, sizeof b, "%s · 2016 · 116 min", i18n("Filme"));
  salvo("guia20/arrival-poster.jpg", "Arrival", b, -1, x, y + 319, a);
  {
    char ts[48];
    snprintf(ts, sizeof ts, i18n("%d temporadas"), 3);
    snprintf(b, sizeof b, "%s · %s", i18n("Série"), ts);
  }
  salvo("guia20/the-bear-poster.jpg", "The Bear", b, -1, x, y + 391, a);
  snprintf(b, sizeof b, "%s · 2024 · 166 min", i18n("Filme"));
  salvo("guia20/dune-part-two-poster.jpg", "Dune: Part Two", b, -1, x, y + 463, a);
}

void gpc_spotlight(float x, float y, float a) {
  char b[96];
  static const struct { const char *rel, *t; int serie; const char *r; } R[4] = {
    { "guia20/dune-part-two-poster.jpg", "Dune: Part Two", 0, "2024 · 166 min" },
    { "guia20/arrival-poster.jpg", "Arrival", 0, "2016 · 116 min" },
    { "guia20/blade-runner-2049-poster.jpg", "Blade Runner 2049", 0, "2017 · 164 min" },
    { "guia20/andor-poster.jpg", "Andor", 1, "2022" }
  };
  gpc_painel((GfxRect){ x, y, 488, 540 }, NV_R_PANEL, a);
  gpc_cartao((GfxRect){ x + 20, y + 20, 448, 58 }, 29, a);
  ico("aj_search", x + 50, y + 49, 22, FG88, a);
  {
    float w = tx(TXT_VOD_22M, "Denis Villeneuve", 1, x + 74, y + 49, 0, 330, FG, a);
    cor((GfxRect){ x + 78 + w, y + 37, 2, 24 }, 1, FG, a);
  }
  chip(NULL, "Tudo", x + 20, y + 94, 34, TXT_VOD_14S, 1, a);
  {
    float cx = x + 20 + chip(NULL, "Tudo", x + 20, -200, 34, TXT_VOD_14S, 0, 0) + 8;
    cx += chip(NULL, "Filmes", cx, y + 94, 34, TXT_VOD_14S, 0, a) + 8;
    cx += chip(NULL, "Séries", cx, y + 94, 34, TXT_VOD_14S, 0, a) + 8;
    chip(NULL, "Canais", cx, y + 94, 34, TXT_VOD_14S, 0, a);
  }
  for (int i = 0; i < 4; i++) {
    float ly = y + 144 + 94.0f * (float)i;
    if (i == 0) cor((GfxRect){ x + 12, ly, 464, 88 }, NV_R_CARD, NV_C_FOCUS_ROW_BG, a);
    gpc_img(R[i].rel, (GfxRect){ x + 26, ly + 8, 48, 72 }, 8, a);
    tx(i == 0 ? TXT_VOD_18B : TXT_VOD_18M, R[i].t, 1, x + 92, ly + 33, 0, 360, i == 0 ? NV_C_FOCUS_ROW_INK : FG, a);
    snprintf(b, sizeof b, "%s · %s", R[i].serie ? i18n("Série") : i18n("Filme"), R[i].r);
    tx(TXT_VOD_14M, b, 1, x + 92, ly + 57, 0, 360, i == 0 ? NV_C_FOCUS_ROW_DETAIL : FG66, a);
  }
}

void gpc_atalhos(float x, float y, float a) {
  static const struct { const char *ic, *t; } R[4] = {
    { "aj_palette", "Cor de destaque" }, { "aj_monitor", "Qualidade" },
    { "aj_play", "Trailer automático" }, { "aj_sliders-horizontal", "Editar atalhos" }
  };
  gpc_painel((GfxRect){ x, y, 488, 400 }, NV_R_PANEL, a);
  tx(TXT_VOD_26B, "Central de controle", 0, x + 24, y + 42, 0, 330, FG, a);
  avatar("A", NV_C_PROFILE_1, x + 446, y + 42, 36, a);
  for (int i = 0; i < 4; i++) {
    GfxRect r = { x + 24 + (float)(i % 2) * 226.0f, y + 84 + (float)(i / 2) * 146.0f, 214, 134 };
    int f = i == 0;
    if (f) cor(r, NV_R_TILE, NV_C_FOCUS_ROW_BG, a);
    else gpc_cartao(r, NV_R_TILE, a);
    ico(R[i].ic, r.x + 32, r.y + 34, 24, f ? NV_C_FOCUS_ROW_INK : FG, a);
    tx(f ? TXT_VOD_18B : TXT_VOD_18M, R[i].t, 0, r.x + 20, r.y + 104, 0, 178, f ? NV_C_FOCUS_ROW_INK : FG, a);
  }
}

void gpc_acoes(float x, float y, float a) {
  static const struct { const char *ic, *t; } R[5] = {
    { "aj_play", "Assistir" }, { "aj_bookmark", "Adicionar a uma lista" },
    { "aj_check", "Marcar como assistido" }, { "aj_layout-grid", "Mais assim" },
    { "aj_info", "Mais informações" }
  };
  char b[96];
  gpc_painel((GfxRect){ x, y, 488, 500 }, NV_R_PANEL, a);
  gpc_img("guia20/arrival-poster.jpg", (GfxRect){ x + 24, y + 24, 76, 114 }, NV_R_COMPACT, a);
  tx(TXT_VOD_26B, "Arrival", 1, x + 120, y + 62, 0, 340, FG, a);
  snprintf(b, sizeof b, "%s · 2016 · 116 min", i18n("Filme"));
  tx(TXT_VOD_16M, b, 1, x + 120, y + 96, 0, 340, FG66, a);
  for (int i = 0; i < 5; i++) {
    GfxRect r = { x + 16, y + 158 + 64.0f * (float)i, 456, 60 };
    int f = i == 0;
    if (f) cor(r, NV_R_CARD, NV_C_FOCUS_ROW_BG, a);
    ico(R[i].ic, r.x + 32, r.y + 30, 22, f ? NV_C_FOCUS_ROW_INK : FG88, a);
    tx(f ? TXT_VOD_22S : TXT_VOD_22M, R[i].t, 0, r.x + 60, r.y + 30, 0, 380, f ? NV_C_FOCUS_ROW_INK : FG, a);
  }
}

// ------------------------------------------------------------------ cenas
static void heroiDuna(void) {
  char m[128];
  fundo("guia20/dune-part-two-hero.jpg", 0.86f, 0.94f);
  gpc_marca("guia20/dune-part-two-logo.png", 40, 177, 245, 50, 1);
  snprintf(m, sizeof m, "%s · %s · 2024 · 2 h 46 min", i18n("Ficção"), i18n("Aventura"));
  tx(TXT_VOD_14M, m, 1, 40, 257, 0, 420, FG88, 1);
  chip(NULL, "Ver título", 40, 280, 36, TXT_VOD_14S, 0, 1);
}
static void cenaHome(void) {
  static const char *const C[6] = {
    "guia20/oppenheimer-poster.jpg", "guia20/arrival-poster.jpg", "guia20/the-batman-poster.jpg",
    "guia20/dune-part-two-poster.jpg", "guia20/interstellar-poster.jpg", "guia20/past-lives-poster.jpg"
  };
  char m[128], d[32];
  fundo("guia20/past-lives-hero.jpg", 0.9f, 0.92f);
  gpc_marca("guia20/past-lives-logo.png", 40, 120, 260, 86, 1);
  snprintf(d, sizeof d, i18n("%d h %02d"), 1, 46);
  snprintf(m, sizeof m, "%s · %s · 2023 · %s", i18n("Drama"), i18n("Romance"), d);
  tx(TXT_VOD_14M, m, 1, 40, 238, 0, 420, FG88, 1);
  chip(NULL, "Ver título", 40, 262, 36, TXT_VOD_14S, 0, 1);
  tx(TXT_VOD_16S, "Mais bem avaliados", 0, 40, 372, 0, 420, FG, 1);
  for (int i = 0; i < 6; i++) {
    float k = i == 1 ? 5.0f : 0.0f;
    cartaz(C[i], NULL, 40 + 170.0f * (float)i - k, 396 - k * 1.5f, 154 + 2 * k, 231 + 3 * k);
  }
}
static void cenaIlha(void) {
  static const struct { const char *r, *n; } C[4] = {
    { "guia20/andor-poster.jpg", "Andor" }, { "guia20/arrival-poster.jpg", "Arrival" },
    { "guia20/the-batman-poster.jpg", "The Batman" }, { "guia20/blade-runner-2049-poster.jpg", "Blade Runner" }
  };
  heroiDuna();
  tx(TXT_VOD_16S, "Em alta", 0, 40, 388, 0, 300, FG, 1);
  for (int i = 0; i < 4; i++) cartaz(C[i].r, C[i].n, 40 + 156.0f * (float)i, 410, 142, 206);
  gpc_ilha(686, 28, 379, 1);
  gpc_alertas(686, 88, 1);
}
static void cenaSense(void) {
  static const char *const C[5] = {
    "guia20/arrival-poster.jpg", "guia20/past-lives-poster.jpg", "guia20/reservoir-dogs-poster.jpg",
    "guia20/talk-to-me-poster.jpg", "guia20/smile-poster.jpg"
  };
  GfxRect r = { 0, 0, GPC_PALCO_W, GPC_PALCO_H };
  const float p[] = { 0, 0.62f };
  const unsigned c[] = { comAlfa(NV_C_PROFILE_1, 0.62f), NV_C_GLASS_BG };
  char m[96];
  float cx = 60;
  cor(r, NV_R_PANEL, NV_C_GLASS_BG, 1);
  gfx_degrade(r, NV_R_PANEL, 0, 2, p, c);
  gpc_painel((GfxRect){ 60, 60, 974, 84 }, 42, 1);
  ico("aj_wand-sparkles", 104, 102, 26, FG, 1);
  tx(TXT_VOD_26M, "Algo curto para hoje à noite", 0, 134, 102, 0, 700, FG, 1);
  ico("aj_mic", 992, 102, 24, FG88, 1);
  cx += chip("aj_sparkles", "Leve", cx, 168, 44, TXT_VOD_18M, 1, 1) + 10;
  cx += chip(NULL, "Suspense", cx, 168, 44, TXT_VOD_18M, 0, 1) + 10;
  cx += chip(NULL, "Romance", cx, 168, 44, TXT_VOD_18M, 0, 1) + 10;
  chip("aj_timer", "Até 2 h", cx, 168, 44, TXT_VOD_18M, 0, 1);
  snprintf(m, sizeof m, i18n("%d títulos curtos"), 5);
  tx(TXT_VOD_18B, m, 1, 60, 266, 0, 600, FG, 1);
  for (int i = 0; i < 5; i++) cartaz(C[i], NULL, 60 + 198.0f * (float)i, 296, 182, 273);
  chip("aj_refresh-cw", "Buscar de novo", 60, 600, 44, TXT_VOD_18M, 0, 1);
}
static void cenaSalvos(void) {
  char m[128];
  fundo("guia20/severance-hero.jpg", 0.9f, 0.92f);
  gpc_marca("guia20/severance-logo.png", 40, 250, 330, 70, 1);
  linhaT(m, sizeof m, 2, 4, "52 min");
  tx(TXT_VOD_16M, m, 1, 40, 352, 0, 420, FG88, 1);
  {
    float w = chip("aj_play", "Continuar", 40, 380, 44, TXT_VOD_16S, 1, 1);
    chip("aj_bookmark", "Salvo", 50 + w, 380, 44, TXT_VOD_16S, 0, 1);
  }
  gpc_salvos(606, 76, 1);
}
static void cenaBiblioteca(void) {
  static const struct { const char *r, *n; } C[10] = {
    { "guia20/andor-poster.jpg", "Andor" }, { "guia20/arrival-poster.jpg", "Arrival" },
    { "guia20/the-bear-poster.jpg", "The Bear" }, { "guia20/dune-part-two-poster.jpg", "Dune: Part Two" },
    { "guia20/interstellar-poster.jpg", "Interstellar" }, { "guia20/oppenheimer-poster.jpg", "Oppenheimer" },
    { "guia20/past-lives-poster.jpg", "Past Lives" }, { "guia20/pulp-fiction-poster.jpg", "Pulp Fiction" },
    { "guia20/severance-poster.jpg", "Severance" }, { "guia20/the-batman-poster.jpg", "The Batman" }
  };
  GfxRect r = { 0, 0, GPC_PALCO_W, GPC_PALCO_H };
  float cx = 48;
  cor(r, NV_R_PANEL, gpc_vidro() ? NV_C_GLASS_SOLID : NV_C_SOLID_SHEET_BG, 1);
  tx(TXT_VOD_32B, "Biblioteca", 0, 48, 56, 0, 500, FG, 1);
  cx += chip(NULL, "Tudo", cx, 92, 40, TXT_VOD_16S, 1, 1) + 8;
  cx += chip(NULL, "Filmes", cx, 92, 40, TXT_VOD_16S, 0, 1) + 8;
  cx += chip(NULL, "Séries", cx, 92, 40, TXT_VOD_16S, 0, 1) + 8;
  cx += chip(NULL, "Coleções", cx, 92, 40, TXT_VOD_16S, 0, 1) + 8;
  chip("aj_arrow-up-down", "Ordenar", cx + 16, 92, 40, TXT_VOD_16S, 0, 1);
  for (int i = 0; i < 10; i++)
    cartaz(C[i].r, C[i].n, 48 + 204.0f * (float)(i % 5), 156 + 262.0f * (float)(i / 5), 150, 222);
}
static void cenaGuia(void) {
  static const struct { const char *num, *nome; struct { const char *t; float w; } p[3]; } L[6] = {
    { "101", "Cinema 1", { { "Interstellar", 430 }, { "Arrival", 300 }, { "Past Lives", 200 } } },
    { "102", "Cinema 2", { { "The Batman", 250 }, { "Oppenheimer", 480 }, { "Pulp Fiction", 200 } } },
    { "201", "Séries", { { "Severance", 210 }, { "Andor", 210 }, { "The Bear", 200 } } },
    { "202", "Clássico", { { "Reservoir Dogs", 360 }, { "Pulp Fiction", 330 }, { "Arrival", 200 } } },
    { "301", "Noite", { { "Smile", 300 }, { "Talk to Me", 250 }, { "Blade Runner 2049", 330 } } },
    { "302", "Maratona", { { "Andor", 200 }, { "Andor", 200 }, { "Andor", 200 } } }
  };
  static const char *const H[4] = { "21:00", "21:30", "22:00", "22:30" };
  GfxRect r = { 0, 0, GPC_PALCO_W, GPC_PALCO_H };
  cor(r, NV_R_PANEL, gpc_vidro() ? NV_C_GLASS_SOLID : NV_C_SOLID_SHEET_BG, 1);
  gpc_img("guia20/interstellar-hero.jpg", (GfxRect){ 32, 32, 320, 180 }, NV_R_CARD, 1);
  chip(NULL, "Ao vivo", 384, 40, 30, TXT_VOD_14S, 0, 1);
  tx(TXT_VOD_32B, "Interstellar", 1, 384, 108, 0, 660, FG, 1);
  tx(TXT_VOD_16M, "Cinema 1 · 21:00 – 23:49", 1, 384, 146, 0, 660, FG66, 1);
  barra(384, 176, 380, 5, 0.22f, FG, 1);
  for (int i = 0; i < 4; i++) tx(TXT_VOD_14M, H[i], 1, 228 + 215.0f * (float)i, 246, 0, 90, FG66, 1);
  for (int i = 0; i < 6; i++) {
    float y = 266 + 66.0f * (float)i, x = 228;
    gpc_cartao((GfxRect){ 32, y, 184, 58 }, NV_R_COMPACT, 1);
    tx(TXT_VOD_14M, L[i].num, 1, 48, y + 29, 0, 40, FG66, 1);
    tx(TXT_VOD_16S, L[i].nome, 1, 86, y + 29, 0, 124, FG, 1);
    for (int k = 0; k < 3 || x < GPC_PALCO_W; k++) {
      int j = k % 3, f = i == 0 && k == 0;
      GfxRect c = { x, y, L[i].p[j].w - 8, 58 };
      if (f) cor(c, NV_R_COMPACT, NV_C_FOCUS_ROW_BG, 1);
      else gpc_cartao(c, NV_R_COMPACT, k == 0 ? 1.0f : 0.7f);
      tx(f ? TXT_VOD_16S : TXT_VOD_16M, L[i].p[j].t, 1, x + 16, y + 29, 0, c.w - 28,
         f ? NV_C_FOCUS_ROW_INK : FG, 1);
      x += L[i].p[j].w;
    }
  }
  cor((GfxRect){ 420, 262, 2, 404 }, 1, NV_C_PRESSURE_CRIT, 1);
}
static void cenaPerfil(void) {
  static const struct { const char *d, *r, *n; int est; } D[4] = {
    { "21", "guia20/past-lives-poster.jpg", "Past Lives", 5 }, { "19", "guia20/arrival-poster.jpg", "Arrival", 5 },
    { "17", "guia20/the-batman-poster.jpg", "The Batman", 4 }, { "14", "guia20/smile-poster.jpg", "Smile", 3 }
  };
  static const struct { const char *n, *r; } S[3] = { { "128", "Filmes" }, { "24", "Séries" }, { "312", "Episódios" } };
  GfxRect r = { 0, 0, GPC_PALCO_W, GPC_PALCO_H };
  const float p[] = { 0, 0.7f };
  const unsigned c[] = { comAlfa(NV_C_PROFILE_1, 0.5f), comAlfa(NV_C_GLASS_BG, 0) };
  cor(r, NV_R_PANEL, gpc_vidro() ? NV_C_GLASS_SOLID : NV_C_SOLID_SHEET_BG, 1);
  gfx_degrade(r, NV_R_PANEL, 0, 2, p, c);
  avatar("A", NV_C_PROFILE_1, 132, 136, 148, 1);
  tx(TXT_VOD_40B, "Ana", 1, 236, 112, 0, 500, FG, 1);
  tx(TXT_VOD_18M, "Perfil", 0, 236, 158, 0, 500, FG66, 1);
  for (int i = 0; i < 3; i++) {
    GfxRect k = { 586 + 160.0f * (float)i, 86, 148, 100 };
    gpc_cartao(k, NV_R_CARD, 1);
    tx(TXT_VOD_28B, S[i].n, 1, k.x + 74, k.y + 40, 1, 136, FG, 1);
    tx(TXT_VOD_14M, S[i].r, 0, k.x + 74, k.y + 74, 1, 136, FG66, 1);
  }
  tx(TXT_VOD_22B, "Diário", 0, 58, 262, 0, 400, FG, 1);
  for (int i = 0; i < 4; i++) {
    float y = 292 + 94.0f * (float)i;
    int f = i == 0;
    GfxRect l = { 46, y, 1002, 86 };
    if (f) cor(l, NV_R_CARD, NV_C_FOCUS_ROW_BG, 1);
    else gpc_cartao(l, NV_R_CARD, 1);
    tx(TXT_VOD_28B, D[i].d, 1, 90, y + 43, 1, 60, f ? NV_C_FOCUS_ROW_INK : FG, 1);
    gpc_img(D[i].r, (GfxRect){ 134, y + 9, 46, 68 }, 8, 1);
    tx(f ? TXT_VOD_22S : TXT_VOD_22M, D[i].n, 1, 202, y + 43, 0, 500, f ? NV_C_FOCUS_ROW_INK : FG, 1);
    for (int k = 0; k < 5; k++)
      ico("aj_star", 890 + 28.0f * (float)k, y + 43, 20,
          k < D[i].est ? (f ? NV_C_FOCUS_ROW_INK : NV_C_AMBER) : (f ? NV_C_FOCUS_ROW_DETAIL : NV_C_GLASS_FG_38), k < D[i].est ? 1.0f : 0.5f);
  }
}
static void cenaJuntos(void) {
  static const struct { const char *i, *n; unsigned c; } P[3] = {
    { "A", "Ana", NV_C_PROFILE_1 }, { "R", "Rafa", NV_C_PROFILE_3 }, { "B", "Bia", NV_C_PROFILE_2 }
  };
  char m[64];
  fundo("guia20/andor-hero.jpg", 0.8f, 0.92f);
  gpc_marca("guia20/andor-logo.png", 48, 470, 300, 92, 1);
  linhaT(m, sizeof m, 2, 4, "48 min");
  tx(TXT_VOD_16M, m, 1, 48, 592, 0, 420, FG88, 1);
  gpc_painel((GfxRect){ 562, 40, 492, 330 }, NV_R_ISLAND, 1);
  tx(TXT_VOD_26B, "Sala privada", 0, 594, 80, 0, 260, FG, 1);
  tx(TXT_VOD_18B, "K7M-2QX", 1, 1022, 80, 2, 180, FG66, 1);
  for (int i = 0; i < 3; i++) {
    float cx = 652 + 156.0f * (float)i;
    gfx_anel((GfxRect){ cx - 53, 122, 106, 106 }, 0.5f, 4, GFX_TOK_RGB(NV_C_PRESSURE_OK), 1);
    avatar(P[i].i, P[i].c, cx, 175, 90, 1);
    tx(TXT_VOD_18B, P[i].n, 1, cx, 252, 1, 150, FG, 1);
  }
  {
    float w = chip("aj_play", "Começar agora", 594, 296, 48, TXT_VOD_18M, 1, 1);
    chip("aj_user-plus", "Convidar", 604 + w, 296, 48, TXT_VOD_18M, 0, 1);
  }
  {
    /* Baloes da largura do que dizem, encostados na direita como na sala. */
    float w = 64 + (float)txt_linha_corta(TXT_VOD_18M, i18n("Que cena!"), GFX_TOK_BYTES(FG), 255, 240).w + 24;
    float x = 1054 - w;
    gpc_painel((GfxRect){ x, 430, w, 60 }, 30, 1);
    avatar("R", NV_C_PROFILE_3, x + 34, 460, 36, 1);
    tx(TXT_VOD_18M, "Que cena!", 0, x + 64, 460, 0, 240, FG, 1);
  }
  gpc_painel((GfxRect){ 934, 504, 120, 60 }, 30, 1);
  avatar("B", NV_C_PROFILE_2, 968, 534, 36, 1);
  ico("jt_coracao", 1018, 534, 26, NV_C_PRESSURE_CRIT, 1);
}
static void cenaAjustes(void) {
  static const struct { const char *ic, *t; } L[6] = {
    { "aj_palette", "Aparência" }, { "aj_house", "Home" }, { "aj_play", "Reprodução" },
    { "aj_captions", "Legendas" }, { "aj_tv", "TV ao vivo" }, { "aj_info", "Sobre e ajuda" }
  };
  static const unsigned C[6] = { NV_C_PROFILE_6, NV_C_PROFILE_1, NV_C_PROFILE_5, NV_C_PROFILE_3, NV_C_PROFILE_4, NV_C_PROFILE_2 };
  GfxRect r = { 0, 0, GPC_PALCO_W, GPC_PALCO_H }, pv = { 470, 40, 584, 612 };
  cor(r, NV_R_PANEL, gpc_vidro() ? NV_C_GLASS_SOLID : NV_C_SOLID_SHEET_BG, 1);
  tx(TXT_VOD_32B, "Ajustes", 0, 48, 72, 0, 380, FG, 1);
  gpc_cartao((GfxRect){ 40, 112, 390, 54 }, 27, 1);
  ico("aj_search", 70, 139, 20, FG66, 1);
  tx(TXT_VOD_18M, "Buscar nos ajustes", 0, 94, 139, 0, 320, FG66, 1);
  for (int i = 0; i < 6; i++) {
    float y = 190 + 76.0f * (float)i;
    int f = i == 0;
    if (f) cor((GfxRect){ 40, y, 390, 68 }, NV_R_CARD, NV_C_FOCUS_ROW_BG, 1);
    ico(L[i].ic, 74, y + 34, 24, f ? NV_C_FOCUS_ROW_INK : FG88, 1);
    tx(f ? TXT_VOD_22S : TXT_VOD_22M, L[i].t, 0, 104, y + 34, 0, 290, f ? NV_C_FOCUS_ROW_INK : FG, 1);
    ico("aj_chevron-right", 402, y + 34, 20, f ? NV_C_FOCUS_ROW_INK : FG66, 1);
  }
  gpc_cartao(pv, NV_R_PANEL, 1);
  gpc_img("guia20/past-lives-hero.jpg", (GfxRect){ pv.x + 24, pv.y + 24, pv.w - 48, 302 }, NV_R_TILE, 1);
  gpc_painel((GfxRect){ pv.x + pv.w - 196, pv.y + 46, 148, 44 }, 22, 1);
  tx(TXT_VOD_16S, "21:20", 1, pv.x + pv.w - 138, pv.y + 68, 1, 90, FG, 1);
  avatar("A", NV_C_PROFILE_6, pv.x + pv.w - 74, pv.y + 68, 28, 1);
  tx(TXT_VOD_22S, "Cor de destaque", 0, pv.x + 28, pv.y + 368, 0, 500, FG, 1);
  tx(TXT_VOD_16M, "A prévia não muda o valor salvo", 0, pv.x + 28, pv.y + 400, 0, 520, FG66, 1);
  for (int i = 0; i < 6; i++) {
    GfxRect d = { pv.x + 30 + 88.0f * (float)i, pv.y + 442, 60, 60 };
    cor(d, 30, C[i], 1);
    if (i == 0) gfx_anel((GfxRect){ d.x - 6, d.y - 6, 72, 72 }, 0.5f, 3, GFX_TOK_RGB(FG), 1);
  }
  chip("aj_check", "Aplicar", pv.x + 28, pv.y + 536, 48, TXT_VOD_18M, 0, 1);
}
static void cenaMaterial(void) {
  GfxRect r = { 0, 0, GPC_PALCO_W, GPC_PALCO_H };
  int ant = gpc_material;
  const float py[] = { 0.0f, 1.0f };
  const unsigned cy[] = { comAlfa(NV_C_GLASS_BG, 0.25f), comAlfa(NV_C_GLASS_BG, 0.8f) };
  gpc_img("guia20/interstellar-hero.jpg", r, NV_R_PANEL, 1);
  gfx_degrade(r, NV_R_PANEL, 0, 2, py, cy);
  for (int i = 0; i < 2; i++) {
    float x = 60 + 507.0f * (float)i;
    gpc_material = i == 0;
    tx(TXT_VOD_32B, i == 0 ? "Vidro" : "Sólido", 0, x + 8, 76, 0, 440, FG, 1);
    tx(TXT_VOD_18M, i == 0 ? "A arte aparece por trás dos painéis." : "Painéis fechados, sem transparência.",
       0, x + 8, 116, 0, 450, FG88, 1);
    gpc_ilha(x + 44, 160, 379, 1);
    gpc_alertas(x + 44, 220, 1);
  }
  gpc_material = ant;
}
static void cenaDepois(void) {
  static const struct { const char *ic, *t, *s; unsigned c; } L[3] = {
    { "aj_sparkles", "Atualização 2.1 pronta", "Instala ao fechar o Nuvio", NV_C_AMBER },
    { "aj_book-open", "Novidades da 2.0", "Ajustes › Sobre e ajuda", NV_C_SKY },
    { "aj_message-square", "Enviar registro", "Conte o que não funcionou nesta TV", NV_C_PRESSURE_OK }
  };
  fundo("guia20/blade-runner-2049-hero.jpg", 0.7f, 0.94f);
  marcaDoApp(60, 90, 300, 80, 1);
  for (int i = 0; i < 3; i++) {
    GfxRect c = { 60, 300 + 116.0f * (float)i, 640, 100 };
    gpc_painel(c, NV_R_TILE, 1);
    cor((GfxRect){ c.x + 24, c.y + 24, 52, 52 }, 26, NV_C_GLASS_CHIP, 1);
    ico(L[i].ic, c.x + 50, c.y + 50, 26, L[i].c, 1);
    tx(TXT_VOD_22S, L[i].t, 0, c.x + 98, c.y + 37, 0, 510, FG, 1);
    tx(TXT_VOD_16M, L[i].s, 0, c.x + 98, c.y + 66, 0, 510, FG66, 1);
  }
}

void gpc_cena(int c) {
  static void (*const CENA[GPC_NCENAS])(void) = {
    cenaHome, cenaIlha, cenaSense, cenaSalvos, cenaBiblioteca, cenaGuia,
    cenaPerfil, cenaJuntos, cenaAjustes, cenaMaterial, cenaDepois
  };
  if (c >= 0 && c < GPC_NCENAS) CENA[c]();
}

// Relogio e rosto no topo da tela opaca: a ilha fica por baixo dela.
void gpc_relogio(float xDir, float cy, float a) {
  char hora[16] = "";
  time_t ag = time(NULL);
  struct tm b, *t = localtime_r(&ag, &b);
  float ax = xDir - 36.0f;
  TxtLinha l;
  if (t) snprintf(hora, sizeof hora, "%02d:%02d", t->tm_hour, t->tm_min);
  menu_avatar(ax, cy - 18.0f, 36.0f, a);
  cor((GfxRect){ ax - 15.0f, cy - 10.0f, 1.0f, 20.0f }, 0, NV_C_GLASS_DIVIDER, a);
  l = txt_linha_bruta(TXT_PAPEL_BODY, hora, GFX_TOK_BYTES(NV_C_GLASS_FG), 255);
  txt_desenhar_alpha(l, ax - 29.0f - (float)l.w, cy - (float)l.h * 0.5f, a);
}
