/* Fluxo 10 (Onda 1 · Trilha A) — Contratos completos da Sala (L-01..L-13),
 * Contagem (C-01..C-04), Detalhe (D-01 / T39) e streams.c M1d.
 *
 * Compilado em dois modos por tests/f10_sala_contratos.sh (S0 e S1 ASan+UBSan):
 *   1. Padrao: testa src/juntosui_sala.inc com stubs instrumentados.
 *   2. -DF10_TEST_STREAMS_M1D: testa src/streams.c (modoSalaF10 / L-13 M1d + weak hooks).
 */
#define _GNU_SOURCE
#include <assert.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

#ifndef F10_TEST_STREAMS_M1D
/* ==========================================================================
 * MODO 1: Contratos completos de src/juntosui_sala.inc (L-01..L-12, C-01..C-04, D-01)
 * ========================================================================== */
#include "juntosui_priv.h"
#include "ajustes.h"
#include "catalogo.h"
#include "companion.h"
#include "gfx.h"
#include "idioma.h"
#include "juntos.h"
#include "logotitulo.h"
#include "nv_tokens.h"
#include "perfis.h"
#include "qr.h"
#include "recomenda.h"
#include "socialvis.h"
#include "streams.h"
#include "tex_cache.h"
#include "text.h"

/* ---- Estado mockado e gravadores de desenho ------------------------------ */
typedef struct {
  GfxRect r;
  float raio, cr, cg, cb, ca;
} DrawRect;

typedef struct {
  GfxRect r;
  float raio, esp, cr, cg, cb, ca;
} DrawRing;

typedef struct {
  char txt[220];
  int r, g, b, a;
  float x, y, alpha;
} DrawTxt;

typedef struct {
  float cx, cy, scale;
} DrawXform;

static DrawRect g_rects[2048];
static int g_nRects;
static GfxRect g_vidroRects[128];
static int g_nVidroRects;
static DrawRing g_rings[1024];
static int g_nRings;
static DrawTxt g_txts[1024];
static int g_nTxts;
static DrawXform g_xforms[256];
static int g_nXforms;
static int g_vidroFolhaCalls;
static int g_arcoCalls;
static int g_qrCardArcoCalls;
static float g_qrStart, g_qrAlpha;
static float g_lastArcoStart;
static int g_txtBadAlpha;
static int g_clockCalls;
static float g_lastClockAlpha;
static int g_hostAbrirFontesCalls;
static int g_hostOkCurtoCalls;
static SDL_Keycode g_hostLastOkKey;

static int g_vidro = 1;
static int g_reduzido = 0;
static int g_folhaAberta = 0;
static JsMotor g_motor;
static int g_souAnf = 1;
static int g_podeControlar = 1;
static int g_reconectando = 0;
static int g_conexaoCaiu = 0;
static int g_reconEmVoo = 0;
static char g_codigo[16] = "482917";
static char g_urlCel[256] = "";
static Uint32 g_urlCelEm = 0;
static unsigned g_qrGen = 1u;
static int g_compOnline = 0, g_compFalhou, g_compOutroPerfil;
static char g_compNome[64] = "Henrique";
static char g_compId[64] = "cel-1";
static int g_nSvAmigos = 0;
static SvAmigo g_svAmigos[8];

/* Contadores de acoes de servidor / motor */
static int g_sairCalls;
static int g_encerrarCalls;
static int g_comecarCalls;
static int g_convidarCalls;
static int g_pedirCelCalls;
static int g_pedirCelParaCalls;
static int g_invalidarQrCalls;
static int g_compChamarCalls;
static int g_tentarReconCalls;
static int g_esperaCalls;
static int g_controleCalls;
static int g_pedirPausaCalls;
static int g_alternarCalls;

static void reset_draws(void) {
  g_nRects = 0;
  g_nVidroRects = 0;
  g_nRings = 0;
  g_nTxts = 0;
  g_nXforms = 0;
  g_vidroFolhaCalls = 0;
  g_arcoCalls = 0;
  g_qrCardArcoCalls = 0;
  g_qrStart = g_qrAlpha = 0.0f;
  g_lastArcoStart = 0.0f;
  g_txtBadAlpha = 0;
  g_clockCalls = 0;
  g_lastClockAlpha = 0.0f;
}

static void reset_counters(void) {
  g_sairCalls = 0;
  g_encerrarCalls = 0;
  g_comecarCalls = 0;
  g_convidarCalls = 0;
  g_pedirCelCalls = 0;
  g_pedirCelParaCalls = 0;
  g_invalidarQrCalls = 0;
  g_compChamarCalls = 0;
  g_tentarReconCalls = 0;
  g_esperaCalls = 0;
  g_controleCalls = 0;
  g_pedirPausaCalls = 0;
  g_alternarCalls = 0;
  g_hostAbrirFontesCalls = 0;
  g_hostOkCurtoCalls = 0;
  g_hostLastOkKey = SDLK_UNKNOWN;
}

static int color_eq_tok(float r, float g, float b, uint32_t tok) {
  float tr = (float)((tok >> 24) & 255u) / 255.0f;
  float tg = (float)((tok >> 16) & 255u) / 255.0f;
  float tb = (float)((tok >> 8) & 255u) / 255.0f;
  return fabsf(r - tr) < 0.015f && fabsf(g - tg) < 0.015f && fabsf(b - tb) < 0.015f;
}

static int has_rect_near(float x, float y, float w, float h, uint32_t tok) {
  int i;
  for (i = 0; i < g_nRects; i++) {
    if (fabsf(g_rects[i].r.x - x) < 1.5f && fabsf(g_rects[i].r.y - y) < 1.5f &&
        fabsf(g_rects[i].r.w - w) < 1.5f && fabsf(g_rects[i].r.h - h) < 1.5f) {
      if (tok == 0u || color_eq_tok(g_rects[i].cr, g_rects[i].cg, g_rects[i].cb, tok)) {
        return 1;
      }
    }
  }
  return 0;
}

static int has_rect_tok_alpha(uint32_t tok, float minA, float maxA) {
  int i;
  for (i = 0; i < g_nRects; i++) {
    if (color_eq_tok(g_rects[i].cr, g_rects[i].cg, g_rects[i].cb, tok) &&
        g_rects[i].ca >= minA && g_rects[i].ca <= maxA) {
      return 1;
    }
  }
  return 0;
}

static int has_vidro_rect_near(float x, float y, float w, float h) {
  int i;
  for (i = 0; i < g_nVidroRects; i++) {
    if (fabsf(g_vidroRects[i].x - x) < 1.5f && fabsf(g_vidroRects[i].y - y) < 1.5f &&
        fabsf(g_vidroRects[i].w - w) < 1.5f && fabsf(g_vidroRects[i].h - h) < 1.5f) {
      return 1;
    }
  }
  return 0;
}

static int has_ring_near(float x, float y, float w, float h, float esp, uint32_t tok) {
  int i;
  for (i = 0; i < g_nRings; i++) {
    if (fabsf(g_rings[i].r.x - x) < 2.0f && fabsf(g_rings[i].r.y - y) < 2.0f &&
        fabsf(g_rings[i].r.w - w) < 2.0f && fabsf(g_rings[i].r.h - h) < 2.0f &&
        fabsf(g_rings[i].esp - esp) < 0.2f &&
        (tok == 0u || color_eq_tok(g_rings[i].cr, g_rings[i].cg, g_rings[i].cb, tok))) {
      return 1;
    }
  }
  return 0;
}

static int has_focus_ring_2px(void) {
  int i;
  for (i = 0; i < g_nRings; i++) {
    if (fabsf(g_rings[i].esp - 2.0f) < 0.1f &&
        color_eq_tok(g_rings[i].cr, g_rings[i].cg, g_rings[i].cb, NV_C_TEXT_PRIMARY)) {
      return 1;
    }
  }
  return 0;
}

static int has_text(const char *needle) {
  int i;
  for (i = 0; i < g_nTxts; i++) {
    if (strstr(g_txts[i].txt, needle) != NULL) return 1;
  }
  return 0;
}

static int has_text_tok(const char *needle, uint32_t tok) {
  int tr = (int)((tok >> 24) & 255u);
  int tg = (int)((tok >> 16) & 255u);
  int tb = (int)((tok >> 8) & 255u);
  int i;
  for (i = 0; i < g_nTxts; i++) {
    if (strstr(g_txts[i].txt, needle) != NULL &&
        abs(g_txts[i].r - tr) <= 2 && abs(g_txts[i].g - tg) <= 2 && abs(g_txts[i].b - tb) <= 2) {
      return 1;
    }
  }
  return 0;
}

static int has_scale_near(float sc) {
  int i;
  for (i = 0; i < g_nXforms; i++) {
    if (fabsf(g_xforms[i].scale - sc) < 0.01f) return 1;
  }
  return 0;
}

/* ---- Stubs de subsistemas para src/juntosui_sala.inc --------------------- */
int gfx_vidro_sem_aro = 0;
int gfx_vidro_camada;
void gfx_material_tv(GfxRect r, float raio, int papel, float a) { (void)r; (void)raio; (void)papel; (void)a; }
float gfx_escala_ui(void) { return 1.0f; }
float gfx_escala_txt(void) { return 1.0f; }
const char *i18n(const char *s) { return s ? s : ""; }
int ajustes_vidro(void) { return g_vidro; }
int ajustes_animacoes_reduzidas_usuario(void) { return g_reduzido; }
int ajustes_relogio_negrito(void) { return 0; }
int stream_folha_aberta(void) { return g_folhaAberta; }
float stream_folha_anim(void) { return g_folhaAberta ? 1.0f : 0.0f; }
int cat_n(void) { return 0; }
const CatItem *cat_item(int i) { (void)i; return NULL; }
const ContaPerfil *perfis_item_ativo(void) { return NULL; }
int socialvis_n_amigos(void) { return g_nSvAmigos; }
const SvAmigo *socialvis_amigo(int i) {
  return (i >= 0 && i < g_nSvAmigos) ? &g_svAmigos[i] : NULL;
}
int companion_conectado_n(void) { return g_compOnline ? 1 : 0; }
int companion_dispositivos(CompDispositivo *dst, int max) {
  if (!g_compOnline || !dst || max <= 0) return 0;
  memset(&dst[0], 0, sizeof dst[0]);
  snprintf(dst[0].celId, sizeof dst[0].celId, "%s", g_compId);
  snprintf(dst[0].nome, sizeof dst[0].nome, "%s", g_compNome);
  dst[0].online = 1;
  dst[0].escopoCasa = !g_compOutroPerfil;
  dst[0].perfilDono = 2;
  return 1;
}
int companion_chamar_celular(const char *celId, const char *alvo) {
  (void)celId; (void)alvo;
  assert(!strcmp(alvo, COMP_MOTIVO_SALA));
  g_compChamarCalls++;
  return !g_compFalhou;
}
const JsMotor *juntos_motor(void) { return &g_motor; }
int juntos_sou_anfitriao(void) { return g_souAnf; }
int juntos_pode_controlar(void) { return g_podeControlar; }
int juntos_reconectando(void) { return g_reconectando; }
int juntos_conexao_caiu(void) { return g_conexaoCaiu; }
int juntos_reconectar_em_voo(void) { return g_reconEmVoo; }
const char *juntos_codigo(void) { return g_codigo; }
const char *juntos_titulo(void) { return g_motor.sala.titulo; }
const char *juntos_url_celular(void) { return g_urlCel; }
Uint32 juntos_url_celular_em(void) { return g_urlCel[0] ? g_urlCelEm : 0u; }
unsigned juntos_qr_gen(void) { return g_qrGen; }
int juntos_sucessor_confirmado(char *dst, size_t n) {
  (void)dst; (void)n;
  return 0;
}
void juntos_sair(void) { g_sairCalls++; }
int juntos_encerrar(void) { g_encerrarCalls++; return 1; }
int juntos_comecar(void) { g_comecarCalls++; return 1; }
int juntos_convidar(const char *const *ids, int n) {
  (void)ids; (void)n;
  g_convidarCalls++;
  return 1;
}
void juntos_pedir_celular(void) {
  g_pedirCelCalls++;
  g_qrGen++;
  g_urlCel[0] = '\0';
  g_urlCelEm = 0;
}
static int g_alvoPendente;
const char *juntos_alvo_celular_nome(void) { return g_alvoPendente ? g_compNome : ""; }
int juntos_pedir_celular_para(const char *celId, const char *celNome) {
  (void)celId; (void)celNome;
  g_pedirCelParaCalls++;
  return 1;
}
void juntos_invalidar_qr(void) {
  g_invalidarQrCalls++;
  g_qrGen++;
  g_urlCel[0] = '\0';
  g_urlCelEm = 0;
}
void juntos_tentar_reconectar(void) {
  g_tentarReconCalls++;
  g_reconEmVoo = 1;
}
int juntos_definir_espera(int seg) {
  g_esperaCalls++;
  g_motor.sala.espera = seg;
  return 1;
}
int juntos_controle_anfitriao(int v) {
  g_controleCalls++;
  g_motor.sala.controleAnf = v;
  return 1;
}
int juntos_pedir_pausa(void) { g_pedirPausaCalls++; return 0; }
int juntos_ao_alternar(int pausando) { (void)pausando; g_alternarCalls++; return 1; }

const JsMembro *jsm_membro(const JsMotor *m, const char *id) {
  int i;
  if (!m || !id) return NULL;
  for (i = 0; i < m->sala.n; i++) {
    if (!strcmp(m->sala.m[i].id, id)) return &m->sala.m[i];
  }
  return NULL;
}
int jsm_sucessor_confirmado(const JsMotor *m, char *dst, size_t n) {
  int i;
  if (!m || !dst || n == 0u) return 0;
  for (i = 0; i < m->sala.n; i++) {
    if (strcmp(m->sala.m[i].id, m->eu) != 0 && m->sala.m[i].on && m->sala.m[i].nome[0]) {
      snprintf(dst, n, "%s", m->sala.m[i].nome);
      return 1;
    }
  }
  return 0;
}
double jsr_servidor(const JsRelogio *r, double localMs) {
  return localMs + (r ? r->offset : 0.0);
}
double jsr_local(const JsRelogio *r, double servMs) {
  return servMs - (r ? r->offset : 0.0);
}

void gfx_cor(GfxRect r, float raio, float cr, float cg, float cb, float ca) {
  if (g_nRects < 2048) {
    g_rects[g_nRects].r = r;
    g_rects[g_nRects].raio = raio;
    g_rects[g_nRects].cr = cr;
    g_rects[g_nRects].cg = cg;
    g_rects[g_nRects].cb = cb;
    g_rects[g_nRects].ca = ca;
    g_nRects++;
  }
}
void gfx_anel(GfxRect r, float raio, float esp, float cr, float cg, float cb, float ca) {
  if (g_nRings < 1024) {
    g_rings[g_nRings].r = r;
    g_rings[g_nRings].raio = raio;
    g_rings[g_nRings].esp = esp;
    g_rings[g_nRings].cr = cr;
    g_rings[g_nRings].cg = cg;
    g_rings[g_nRings].cb = cb;
    g_rings[g_nRings].ca = ca;
    g_nRings++;
  }
}
void gfx_arco(GfxRect r, float esp, float inicio, float fracao,
              float cr, float cg, float cb, float ca) {
  (void)esp; (void)fracao; (void)cr; (void)cg; (void)cb; (void)ca;
  g_arcoCalls++;
  if (r.x >= 1232.0f && r.x <= 1500.0f && r.w >= 60.0f && r.w <= 80.0f) {
    g_qrCardArcoCalls++;
    g_qrStart = inicio;
    g_qrAlpha = ca;
  }
  g_lastArcoStart = inicio;
}
int layout_modo_mobile(void) { return 0; }
void gfx_icone(GfxRect r, const char *n, float cr, float cg, float cb, float ca) {
  (void)r; (void)n; (void)cr; (void)cg; (void)cb; (void)ca;
}
void gfx_sombra_caixa(GfxRect r, float raioPx, float dx, float dy, float blur, unsigned cor) {
  (void)r; (void)raioPx; (void)dx; (void)dy; (void)blur; (void)cor;
}
void gfx_vidro_folha(GfxRect r, float raio, float a) {
  (void)raio; (void)a;
  if (g_nVidroRects < 128) g_vidroRects[g_nVidroRects++] = r;
  g_vidroFolhaCalls++;
}
void gfx_luz_canto(GfxRect r, float raio, float cx, float cy, float alc,
                   float cr, float cg, float cb, float ca) {
  (void)r; (void)raio; (void)cx; (void)cy; (void)alc; (void)cr; (void)cg; (void)cb; (void)ca;
}
void gfx_degrade(GfxRect r, float raio, int horiz, int n, const float *pos, const unsigned *cor) {
  (void)r; (void)raio; (void)horiz; (void)n; (void)pos; (void)cor;
}
void gfx_arte_cover(GfxRect r, GLuint t, float asp, float raio, int top, float a) {
  (void)r; (void)t; (void)asp; (void)raio; (void)top; (void)a;
}
void gfx_rect(GfxRect r, GLuint t, GfxModo m, float p0, float p1, float p2, float p3,
              float cr, float cg, float cb, float ca) {
  (void)r; (void)t; (void)m; (void)p0; (void)p1; (void)p2; (void)p3;
  (void)cr; (void)cg; (void)cb; (void)ca;
}
void gfx_transformar(float cx, float cy, float sc, float ox, float oy) {
  (void)ox; (void)oy;
  if (g_nXforms < 256) {
    g_xforms[g_nXforms].cx = cx;
    g_xforms[g_nXforms].cy = cy;
    g_xforms[g_nXforms].scale = sc;
    g_nXforms++;
  }
}
GfxRecorteAnt gfx_recorte_dentro(float x, float y, float w, float h) {
  (void)x; (void)y; (void)w; (void)h;
  return (GfxRecorteAnt){0};
}
void gfx_recorte_voltar(GfxRecorteAnt ant) { (void)ant; }
void gfx_tex_esquecer(GLuint tex) { (void)tex; }
#undef ponteiro_alvo
void ponteiro_alvo(float x, float y, float w, float h, PonteiroFn f, PonteiroFn a, int p0, int p1) {
  (void)x; (void)y; (void)w; (void)h; (void)f; (void)a; (void)p0; (void)p1;
}
GLuint tex_obter_hero(const char *c) { (void)c; return 0; }
GLuint tex_obter_larg(const char *c, float w) { (void)c; (void)w; return 0; }
float tex_aspecto(const char *c) { (void)c; return 16.0f / 9.0f; }
void rec_avatar(GfxRect r, const char *u, const char *n, const char *id, float a) {
  (void)r; (void)u; (void)n; (void)id; (void)a;
}
int logotitulo_desenhar(const CatItem *ci, const char *titulo, TxtEstilo es,
                        float x, float y, float maxW, float maxH, float maxTW, float a) {
  (void)ci; (void)es; (void)maxW; (void)maxH; (void)maxTW;
  if (titulo && titulo[0] && g_nTxts < 1024) {
    snprintf(g_txts[g_nTxts].txt, sizeof g_txts[0].txt, "%s", titulo);
    g_txts[g_nTxts].r = 255; g_txts[g_nTxts].g = 255; g_txts[g_nTxts].b = 255; g_txts[g_nTxts].a = 255;
    g_txts[g_nTxts].x = x; g_txts[g_nTxts].y = y; g_txts[g_nTxts].alpha = a;
    g_nTxts++;
  }
  return 1;
}

/* OpenGL stubs para textura de QR em modo headless */
static GLuint g_fakeGlTex = 100u;
void glGenTextures(GLsizei n, GLuint *t) { if (n > 0 && t) *t = ++g_fakeGlTex; }
void glBindTexture(GLenum tgt, GLuint t) { (void)tgt; (void)t; }
void glPixelStorei(GLenum p, GLint v) { (void)p; (void)v; }
#undef glTexImage2D
void glTexImage2D(GLenum tgt, GLint lvl, GLint ifmt, GLsizei w, GLsizei h,
                  GLint border, GLenum fmt, GLenum typ, const void *px) {
  (void)tgt; (void)lvl; (void)ifmt; (void)w; (void)h; (void)border; (void)fmt; (void)typ; (void)px;
}
void glTexParameteri(GLenum tgt, GLenum p, GLint v) { (void)tgt; (void)p; (void)v; }

/* Stubs de texto que gravam texto, cor RGB e validam alpha == 255 */
static TxtLinha g_lastMeasured;
static char g_lastMeasuredStr[220];
static int g_lastMeasuredRGB[3];

TxtLinha txt_linha(TxtEstilo es, const char *s, int r, int g, int b, int a) {
  TxtLinha l;
  (void)es;
  memset(&l, 0, sizeof l);
  if (a != 255) g_txtBadAlpha++;
  l.w = s ? (int)strlen(s) * 10 : 0;
  l.h = 28;
  g_lastMeasured = l;
  snprintf(g_lastMeasuredStr, sizeof g_lastMeasuredStr, "%s", s ? s : "");
  g_lastMeasuredRGB[0] = r; g_lastMeasuredRGB[1] = g; g_lastMeasuredRGB[2] = b;
  return l;
}
TxtLinha txt_linha_corta(TxtEstilo es, const char *s, int r, int g, int b, int a, float maxW) {
  TxtLinha l = txt_linha(es, s, r, g, b, a);
  if (maxW > 0.0f && (float)l.w > maxW) l.w = (int)maxW;
  g_lastMeasured = l;
  return l;
}
void txt_desenhar_alpha(TxtLinha l, float x, float y, float a) {
  (void)l;
  if (a <= 0.001f || !g_lastMeasuredStr[0]) return;
  if (g_nTxts < 1024) {
    snprintf(g_txts[g_nTxts].txt, sizeof g_txts[0].txt, "%s", g_lastMeasuredStr);
    g_txts[g_nTxts].r = g_lastMeasuredRGB[0];
    g_txts[g_nTxts].g = g_lastMeasuredRGB[1];
    g_txts[g_nTxts].b = g_lastMeasuredRGB[2];
    g_txts[g_nTxts].a = 255;
    g_txts[g_nTxts].x = x;
    g_txts[g_nTxts].y = y;
    g_txts[g_nTxts].alpha = a;
    g_nTxts++;
  }
}
/* A cor vem no desenho: anota a cor pedida, e nao o branco da linha. */
void txt_desenhar_tom(TxtLinha l, float x, float y, float r, float g, float b, float a) {
  g_lastMeasuredRGB[0] = (int)(r * 255.0f + 0.5f);
  g_lastMeasuredRGB[1] = (int)(g * 255.0f + 0.5f);
  g_lastMeasuredRGB[2] = (int)(b * 255.0f + 0.5f);
  txt_desenhar_alpha(l, x, y, a);
}
float txt_bloco_corta(TxtEstilo es, const char *s, int r, int g, int b,
                      float x, float y, float w, float lh, float a, int maxLinhas) {
  int lines = 1;
  (void)es;
  if (!s || !s[0]) return 0.0f;
  if (w > 0.0f) {
    int est = (int)strlen(s) * 10;
    lines = (est + (int)w - 1) / (int)w;
    if (lines < 1) lines = 1;
    if (maxLinhas > 0 && lines > maxLinhas) lines = maxLinhas;
  }
  if (a > 0.001f && g_nTxts < 1024) {
    snprintf(g_txts[g_nTxts].txt, sizeof g_txts[0].txt, "%s", s);
    g_txts[g_nTxts].r = r; g_txts[g_nTxts].g = g; g_txts[g_nTxts].b = b; g_txts[g_nTxts].a = 255;
    g_txts[g_nTxts].x = x; g_txts[g_nTxts].y = y; g_txts[g_nTxts].alpha = a;
    g_nTxts++;
  }
  return (float)lines * lh;
}

/* Inclui a unidade real sob teste! */
/* Este teste instancia a sala sem o compositor de TV. */
static void plDesenharSala(void) { assert(0); }
static void plDesenharContagem(int num) { (void)num; assert(0); }
int recomenda_contatos(RecContato *saida, int max) { (void)saida; (void)max; return 0; }
#include "../src/juntosui_sala.inc"

/* ---- Host hooks de instrumentacao ---------------------------------------- */
static void host_clock(void *u, float rightEdge, float y, float a) {
  (void)u; (void)rightEdge; (void)y;
  g_clockCalls++;
  g_lastClockAlpha = a;
}
static void host_abrir_fontes(void *u) { (void)u; g_hostAbrirFontesCalls++; }
static void host_ok_curto(void *u, const SDL_Event *e) {
  (void)u;
  g_hostOkCurtoCalls++;
  g_hostLastOkKey = e ? e->key.keysym.sym : SDLK_UNKNOWN;
}

static void seed_lobby_2m(F10UiCtx *ctx) {
  memset(&g_motor, 0, sizeof g_motor);
  g_motor.temSala = 1;
  g_motor.sala.trocaManual = 1;
  snprintf(g_motor.eu, sizeof g_motor.eu, "u-eu");
  snprintf(g_motor.sala.titulo, sizeof g_motor.sala.titulo, "Ruptura");
  snprintf(g_motor.sala.ep, sizeof g_motor.sala.ep, "tt11280740:2:4");
  g_motor.sala.espera = 20;
  g_motor.sala.controleAnf = 0;
  g_motor.sala.rel.estado = JSE_LOBBY;
  g_motor.sala.autoMs = 15000.0;
  g_motor.sala.n = 2;

  snprintf(g_motor.sala.m[0].id, sizeof g_motor.sala.m[0].id, "u-eu");
  snprintf(g_motor.sala.m[0].nome, sizeof g_motor.sala.m[0].nome, "Henrique");
  snprintf(g_motor.sala.m[0].st, sizeof g_motor.sala.m[0].st, "pronto");
  snprintf(g_motor.sala.m[0].fonte, sizeof g_motor.sala.m[0].fonte, "mesma");
  g_motor.sala.m[0].altura = 1080;
  g_motor.sala.m[0].anf = 1;
  g_motor.sala.m[0].on = 1;

  snprintf(g_motor.sala.m[1].id, sizeof g_motor.sala.m[1].id, "u-rafa");
  snprintf(g_motor.sala.m[1].nome, sizeof g_motor.sala.m[1].nome, "Rafa");
  snprintf(g_motor.sala.m[1].st, sizeof g_motor.sala.m[1].st, "preparando");
  g_motor.sala.m[1].pct = 40;
  g_motor.sala.m[1].on = 1;

  g_nSvAmigos = 2;
  memset(g_svAmigos, 0, sizeof g_svAmigos);
  snprintf(g_svAmigos[0].id, sizeof g_svAmigos[0].id, "u-bia");
  snprintf(g_svAmigos[0].nome, sizeof g_svAmigos[0].nome, "Bia");
  snprintf(g_svAmigos[1].id, sizeof g_svAmigos[1].id, "u-rafa");
  snprintf(g_svAmigos[1].nome, sizeof g_svAmigos[1].nome, "Rafa");

  g_vidro = 1;
  g_reduzido = 0;
  g_folhaAberta = 0;
  g_souAnf = 1;
  g_podeControlar = 1;
  g_reconectando = 0;
  g_conexaoCaiu = 0;
  g_reconEmVoo = 0;
  g_compOnline = g_compFalhou = g_compOutroPerfil = g_alvoPendente = 0;
  g_qrGen = 1u;
  snprintf(g_urlCel, sizeof g_urlCel, "https://nuvio.app/j/482917");
  g_urlCelEm = 1000u;

  memset(ctx, 0, sizeof *ctx);
  ctx->host.desenhar_relogio = host_clock;
  ctx->host.abrir_fontes = host_abrir_fontes;
  ctx->host.encaminhar_ok_curto = host_ok_curto;
  f10_sala_init(ctx);
  reset_counters();
  reset_draws();
}

static SDL_Event make_key(SDL_Keycode k) {
  SDL_Event e;
  memset(&e, 0, sizeof e);
  e.type = SDL_KEYDOWN;
  e.key.keysym.sym = k;
  return e;
}

static SDL_Event make_back_scancode(void) {
  SDL_Event e;
  memset(&e, 0, sizeof e);
  e.type = SDL_KEYDOWN;
  e.key.keysym.sym = SDLK_UNKNOWN;
  e.key.keysym.scancode = (SDL_Scancode)NV_SCANCODE_BACK;
  return e;
}

static void settle_sala(F10UiCtx *ctx, uint64_t tStart) {
  f10_sala_atualizar(ctx, &g_motor, tStart + 400u, 0.4f);
}

/* ---- Teste 1: Geometria L-01 / L-02 / L-04, Foco Canonico e Relogio ------ */
static void test_geometria_superficies_e_relogio(void) {
  F10UiCtx ctx;
  SDL_Event ev;
  seed_lobby_2m(&ctx);

  /* L-01 em Vidro */
  g_vidro = 1;
  f10_sala_abrir(&ctx, 1000u);
  settle_sala(&ctx, 1000u);
  reset_draws();
  f10_sala_desenhar(&ctx, &g_motor, 1400u);

  /* L-01 em Vidro: translucidez real via gfx_vidro_folha sem pintar placa opaca por cima (P2-05) */
  assert(has_vidro_rect_near(1112.0f, 31.0f, 760.0f, 497.0f));
  assert(!has_rect_near(1112.0f, 31.0f, 760.0f, 497.0f, NV_C_GLASS_ISLAND));
  assert(g_vidroFolhaCalls >= 1);
  assert(g_clockCalls == 1);
  assert(g_txtBadAlpha == 0);
  assert(has_text("Assistir Juntos"));
  assert(has_text("Ruptura"));
  assert(has_text("Temporada 2"));
  assert(has_text("Sala privada"));
  /* Foco canonico no disco circular Convidar (P2-01/P2-07: anel externo #F2F7FC sem caixa retangular) */
  assert(!has_rect_near(1614.0f, 111.0f, 220.0f, 214.0f, NV_C_FOCUS_ROW_BG));
  assert(has_ring_near(1662.0f, 118.0f, 124.0f, 124.0f, 4.0f, NV_C_GLASS_FG));
  assert(has_text_tok("Convidar", NV_C_GLASS_FG));
  assert(has_text_tok("Lugar livre", NV_C_GLASS_FG_88));

  /* L-01 em Solido: fundo chapado #181A1F, folha #121316, ZERO blur */
  g_vidro = 0;
  f10_sala_atualizar(&ctx, &g_motor, 1500u, 0.1f);
  reset_draws();
  f10_sala_desenhar(&ctx, &g_motor, 1500u);
  assert(g_vidroFolhaCalls == 0);
  assert(has_rect_near(0.0f, 0.0f, 1920.0f, 1080.0f, NV_C_SOLID_LOBBY_BG));
  assert(has_rect_near(1112.0f, 31.0f, 760.0f, 497.0f, NV_C_SOLID_SHEET_BG));
  assert(g_clockCalls == 1);

  /* L-02 Ajustes (1232,31 . 640x488) em Solido -> 0 blur, 1 relogio */
  f10s_abrir_ajustes(&ctx, 2000u);
  f10_sala_atualizar(&ctx, &g_motor, 2400u, 0.4f);
  reset_draws();
  f10_sala_desenhar(&ctx, &g_motor, 2400u);
  assert(g_vidroFolhaCalls == 0);
  assert(has_rect_near(1232.0f, 31.0f, 640.0f, 488.0f, NV_C_SOLID_SHEET_BG));
  assert(has_focus_ring_2px());
  /* P1-01: Ilha da Sala 760x497 oculta atras de Ajustes (zero faixa vazada em 1112..1231) */
  assert(!has_rect_near(1112.0f, 31.0f, 760.0f, 497.0f, 0u));
  assert(g_clockCalls == 1);
  assert(has_text("Ajustes da sala"));

  /* L-04 Trocar de sala (540,399 . 840x283) sobre Ajustes -> ainda 1 unico relogio e sem Ilha atras (P1-02)! */
  f10s_abrir_trocar_sala(&ctx, 3000u);
  f10_sala_atualizar(&ctx, &g_motor, 3400u, 0.4f);
  reset_draws();
  f10_sala_desenhar(&ctx, &g_motor, 3400u);
  assert(has_rect_near(540.0f, 399.0f, 840.0f, 283.0f, NV_C_SOLID_SHEET_BG));
  assert(!has_rect_near(1112.0f, 31.0f, 760.0f, 497.0f, 0u));
  assert(!has_rect_near(1232.0f, 31.0f, 640.0f, 488.0f, 0u));
  assert(has_rect_near(0.0f, 0.0f, 1920.0f, 1080.0f, NV_C_VEU_TELA_SOLIDO));
  assert(g_clockCalls == 1);
  assert(has_text("Trocar de sala?"));
  assert(has_text("Ficar nesta sala"));

  /* L-04 em Vidro -> veu 45% (NV_C_VEU_PERGUNTA_VIDRO) */
  g_vidro = 1;
  f10_sala_atualizar(&ctx, &g_motor, 3500u, 0.1f);
  reset_draws();
  f10_sala_desenhar(&ctx, &g_motor, 3500u);
  assert(has_rect_near(0.0f, 0.0f, 1920.0f, 1080.0f, NV_C_VEU_PERGUNTA_VIDRO));
  assert(g_clockCalls == 1);

  ev = make_key(SDLK_ESCAPE);
  assert(f10_sala_evento(&ctx, &g_motor, &ev, 3600u) == 1);
  puts("PASS: test_geometria_superficies_e_relogio");
}

/* ---- Teste 2: Navegacao 2D, foco por ID estavel e M12 (scale 1.05 / lift 8px) */
static void test_navegacao_2d_foco_id_e_m12(void) {
  F10UiCtx ctx;
  SDL_Event ev;
  seed_lobby_2m(&ctx);
  f10_sala_abrir(&ctx, 1000u);
  settle_sala(&ctx, 1000u);

  /* Foco inicial na Sala L-01 = Convidar (slot 2) */
  assert(ctx.focoSala.valid == 1 && ctx.focoSala.kind == F10_FK_ACTION &&
         ctx.focoSala.action_id == F10_ACT_CONVIDAR);

  /* M12: apos estabilizar, slot 2 tem scale 1.05 e lift -8 px no disco circular (y=111 -> anel y=123) */
  f10_sala_atualizar(&ctx, &g_motor, 1800u, 0.4f);
  reset_draws();
  f10_sala_desenhar(&ctx, &g_motor, 1800u);
  assert(has_scale_near(1.05f));
  assert(has_ring_near(1662.0f, 118.0f, 124.0f, 124.0f, 4.0f, NV_C_GLASS_FG));

  /* Esquerda percorre fileira de lugares: Convidar (2) -> Rafa (1) -> Voce (0) */
  ev = make_key(SDLK_LEFT);
  f10_sala_evento(&ctx, &g_motor, &ev, 1820u);
  assert(ctx.focoSala.kind == F10_FK_MEMBER && !strcmp(ctx.focoSala.member_id, "u-rafa"));
  f10_sala_evento(&ctx, &g_motor, &ev, 1840u);
  assert(ctx.focoSala.kind == F10_FK_MEMBER && !strcmp(ctx.focoSala.member_id, "u-eu"));

  /* Baixo mantem coluna mais proxima: col 0 (Voce) -> Comecar (acao 0) */
  ev = make_key(SDLK_DOWN);
  f10_sala_evento(&ctx, &g_motor, &ev, 1860u);
  assert(ctx.focoSala.kind == F10_FK_ACTION && ctx.focoSala.action_id == F10_ACT_COMECAR);

  /* Direita na base: Comecar -> Ajustes -> Encerrar sala */
  ev = make_key(SDLK_RIGHT);
  f10_sala_evento(&ctx, &g_motor, &ev, 1880u);
  assert(ctx.focoSala.action_id == F10_ACT_AJUSTES);
  f10_sala_evento(&ctx, &g_motor, &ev, 1900u);
  assert(ctx.focoSala.action_id == F10_ACT_ENCERRAR_SALA);

  /* Cima da coluna 2 (Encerrar) -> volta para coluna 2 (Convidar) */
  ev = make_key(SDLK_UP);
  f10_sala_evento(&ctx, &g_motor, &ev, 1920u);
  assert(ctx.focoSala.action_id == F10_ACT_CONVIDAR);

  /* Foca Rafa (u-rafa) e simula saida de Rafa da sala:
   * foco por ID NUNCA cai em acao destrutiva (Encerrar sala)! */
  ev = make_key(SDLK_LEFT);
  f10_sala_evento(&ctx, &g_motor, &ev, 1940u);
  assert(ctx.focoSala.kind == F10_FK_MEMBER && !strcmp(ctx.focoSala.member_id, "u-rafa"));

  g_motor.sala.n = 1;
  f10_sala_atualizar(&ctx, &g_motor, 2000u, 0.016f);
  assert(ctx.focoSala.action_id != F10_ACT_ENCERRAR_SALA);
  assert(ctx.focoSala.action_id != F10_ACT_SAIR_SALA);
  puts("PASS: test_navegacao_2d_foco_id_e_m12");
}

/* ---- Teste 3: L-02 / L-03 Arte so pode ser desligada em Solido ----------- */
static void test_l02_l03_arte_so_em_solido(void) {
  F10UiCtx ctx;
  SDL_Event ev;
  int i;
  seed_lobby_2m(&ctx);
  g_vidro = 1;
  f10_sala_abrir(&ctx, 1000u);
  f10s_abrir_ajustes(&ctx, 1100u);
  f10_sala_atualizar(&ctx, &g_motor, 1500u, 0.4f);

  /* Em Vidro: descer 10 vezes para na linha 4 (Entrar com codigo), nunca foca Arte (linha 5) */
  ev = make_key(SDLK_DOWN);
  for (i = 0; i < 10; i++) f10_sala_evento(&ctx, &g_motor, &ev, 1520u + (uint64_t)i * 10u);
  assert(ctx.focoAjustes.action_id == F10_ACT_ENTRAR_CODIGO);

  /* Mesmo tentando OK com foco forcado na linha Arte em Vidro, nao altera */
  ctx.focoAjustes.action_id = F10_ACT_ARTE_FUNDO;
  ev = make_key(SDLK_RETURN);
  f10_sala_evento(&ctx, &g_motor, &ev, 1700u);
  assert(ctx.arteFundoSolido == 0);

  /* Em Solido (L-03): linha Arte e focavel e alternavel, com M14 e reset de pushInSec */
  g_vidro = 0;
  f10_sala_atualizar(&ctx, &g_motor, 1900u, 0.4f);
  assert(ctx.artFade.alpha <= 0.01);
  ev = make_key(SDLK_DOWN);
  for (i = 0; i < 10; i++) f10_sala_evento(&ctx, &g_motor, &ev, 1920u + (uint64_t)i * 10u);
  assert(ctx.focoAjustes.action_id == F10_ACT_ARTE_FUNDO);

  ctx.pushInSec = 15.0;
  ev = make_key(SDLK_RETURN);
  f10_sala_evento(&ctx, &g_motor, &ev, 2000u);
  assert(ctx.arteFundoSolido == 1);
  assert(ctx.pushInSec == 0.0);

  /* M14 crossfade 320 ms */
  f10_sala_atualizar(&ctx, &g_motor, 2160u, 0.16f);
  assert(ctx.artFade.alpha > 0.45 && ctx.artFade.alpha < 0.55);
  f10_sala_atualizar(&ctx, &g_motor, 2400u, 0.24f);
  assert(ctx.artFade.alpha >= 0.99);

  /* Desliga novamente em Solido */
  ev = make_key(SDLK_LEFT);
  f10_sala_evento(&ctx, &g_motor, &ev, 2500u);
  assert(ctx.arteFundoSolido == 0);
  f10_sala_atualizar(&ctx, &g_motor, 2900u, 0.4f);
  assert(ctx.artFade.alpha <= 0.01);
  puts("PASS: test_l02_l03_arte_so_em_solido");
}

/* ---- Teste 4: L-04 Trocar de sala (Ficar default + Voltar == Ficar) ------ */
static void test_l04_trocar_sala_seguranca(void) {
  F10UiCtx ctx;
  SDL_Event ev;
  int i;
  seed_lobby_2m(&ctx);
  f10_sala_abrir(&ctx, 1000u);
  f10s_abrir_ajustes(&ctx, 1100u);
  f10_sala_atualizar(&ctx, &g_motor, 1500u, 0.4f);

  /* Navega ate "Entrar com codigo" e pressiona OK */
  ev = make_key(SDLK_DOWN);
  for (i = 0; i < 4; i++) f10_sala_evento(&ctx, &g_motor, &ev, 1520u + (uint64_t)i * 10u);
  assert(ctx.focoAjustes.action_id == F10_ACT_ENTRAR_CODIGO);
  ev = make_key(SDLK_RETURN);
  f10_sala_evento(&ctx, &g_motor, &ev, 1600u);

  assert(ctx.camada == F10_CAM_SAIR_ENTRAR);
  assert(ctx.focoPergunta == 0); /* SEMPRE "Ficar nesta sala" */
  assert(g_sairCalls == 0);

  /* Voltar equivale a Ficar nesta sala */
  f10_sala_atualizar(&ctx, &g_motor, 2000u, 0.4f);
  ev = make_back_scancode();
  f10_sala_evento(&ctx, &g_motor, &ev, 2020u);
  assert(ctx.camada == F10_CAM_AJUSTES);
  assert(g_sairCalls == 0);

  /* Abre de novo: OK imediato em "Ficar nesta sala" NAO sai */
  f10s_abrir_trocar_sala(&ctx, 2200u);
  f10_sala_atualizar(&ctx, &g_motor, 2600u, 0.4f);
  assert(ctx.focoPergunta == 0);
  ev = make_key(SDLK_RETURN);
  f10_sala_evento(&ctx, &g_motor, &ev, 2620u);
  assert(ctx.camada == F10_CAM_AJUSTES);
  assert(g_sairCalls == 0);

  /* Abre de novo: RIGHT -> "Sair e entrar" (1) + OK -> sai e abre codigo */
  f10s_abrir_trocar_sala(&ctx, 2800u);
  f10_sala_atualizar(&ctx, &g_motor, 3200u, 0.4f);
  ev = make_key(SDLK_RIGHT);
  f10_sala_evento(&ctx, &g_motor, &ev, 3220u);
  assert(ctx.focoPergunta == 1);
  ev = make_key(SDLK_RETURN);
  f10_sala_evento(&ctx, &g_motor, &ev, 3240u);
  assert(g_sairCalls == 1);
  assert(ctx.camada == F10_CAM_CODIGO);
  puts("PASS: test_l04_trocar_sala_seguranca");
}

/* ---- Teste 5: L-06 / L-07 / L-08 Convidar, Companion e expiracao qrGen --- */
static void test_l06_espera_qr(void) {
  for (int red = 0; red <= 1; ++red) {
    F10UiCtx ctx;
    seed_lobby_2m(&ctx);
    g_reduzido = red;
    g_urlCel[0] = 0;
    f10_sala_abrir(&ctx, 1000u);
    settle_sala(&ctx, 1000u);
    f10s_abrir_convite(&ctx, &g_motor, 1500u);
    assert(g_pedirCelCalls == 1);
    for (int i = 1; i <= 2; ++i) {
      uint64_t now = 1500u + 550u * (unsigned)i;
      f10_sala_atualizar(&ctx, &g_motor, now, 0.55f);
      reset_draws();
      f10_sala_desenhar(&ctx, &g_motor, now);
      assert(g_qrCardArcoCalls == 1);
      assert(fabs(g_qrStart - (!red && i == 1 ? 0.5f : 0.0f)) < 0.001);
      assert(fabs(g_qrAlpha - (red && i == 1 ? 0.6f : 1.0f)) < 0.001);
    }
    assert(g_pedirCelCalls == 1);
  }
  puts("PASS: test_l06_espera_qr");
}

static void test_l06_l07_l08_convidar_e_qr_gen(void) {
  F10UiCtx ctx;
  SDL_Event ev;
  uint32_t oldGen, expiredGen, newGen;
  seed_lobby_2m(&ctx);

  /* As capturas L-06 e L-08 não devem disparar pedidos ou apagar o QR. */
  snprintf(ctx.shotCelNome, sizeof ctx.shotCelNome, "Ana");
  ctx.forcarQr = 1;
  f10s_abrir_convite(&ctx, &g_motor, 1500u);
  assert(f10s_conv_modo(&ctx, 1500u) == 0 && g_urlCel[0]);
  ctx.forcarQr = 0;
  f10s_abrir_convite(&ctx, &g_motor, 1600u);
  assert(f10s_conv_modo(&ctx, 1600u) == 2 && !g_compChamarCalls && !g_pedirCelCalls);
  seed_lobby_2m(&ctx);

  /* L-08: Companion disponivel -> abre L-08 direto e chama celular */
  g_compOnline = 1;
  f10_sala_abrir(&ctx, 1000u);
  settle_sala(&ctx, 1000u);
  ev = make_key(SDLK_RETURN); /* Convidar */
  f10_sala_evento(&ctx, &g_motor, &ev, 1500u);
  assert(ctx.mostrarConvite == 1);
  assert(g_pedirCelParaCalls == 1);
  assert(g_compChamarCalls == 1);
  f10_sala_atualizar(&ctx, &g_motor, 1900u, 0.4f);
  reset_draws();
  f10_sala_desenhar(&ctx, &g_motor, 1900u);
  assert(has_text("Enviado para o celular de Henrique"));
  assert(has_text("Usar QR"));
  assert(g_clockCalls == 1);

  /* Um telefone já ativo na sala não exige outro QR nem recebe convite duplicado. */
  seed_lobby_2m(&ctx);
  g_compOnline = 1;
  g_motor.sala.m[0].cel = g_motor.sala.m[0].celOn = 1;
  f10_sala_abrir(&ctx, 1000u);
  settle_sala(&ctx, 1000u);
  f10s_abrir_convite(&ctx, &g_motor, 1500u);
  assert(g_compChamarCalls == 0 && g_pedirCelParaCalls == 0);
  f10_sala_atualizar(&ctx, &g_motor, 1900u, 0.4f);
  reset_draws();
  f10_sala_desenhar(&ctx, &g_motor, 1900u);
  assert(has_text("Celular conectado") && has_text("Usar QR"));
  g_motor.sala.m[0].celOn = 0;
  f10_sala_atualizar(&ctx, &g_motor, 2000u, 0.1f);
  assert(ctx.forcarQr == 1 && g_pedirCelCalls == 1);

  /* Falha de envio, perfil diferente e ausência de resposta mantêm a via manual. */
  seed_lobby_2m(&ctx);
  g_compOnline = g_compFalhou = 1;
  f10s_abrir_convite(&ctx, &g_motor, 1500u);
  assert(g_compChamarCalls == 1 && g_pedirCelParaCalls == 0);
  assert(ctx.forcarQr == 1 && g_pedirCelCalls == 1);
  seed_lobby_2m(&ctx);
  g_compOnline = g_compOutroPerfil = 1;
  f10s_abrir_convite(&ctx, &g_motor, 1500u);
  assert(g_compChamarCalls == 0 && f10s_conv_modo(&ctx, 1500u) == 0);
  seed_lobby_2m(&ctx);
  g_compOnline = g_alvoPendente = 1;
  f10_sala_abrir(&ctx, 1000u);
  settle_sala(&ctx, 1000u);
  f10s_abrir_convite(&ctx, &g_motor, 1500u);
  f10_sala_atualizar(&ctx, &g_motor, 1900u, 0.4f);
  reset_draws();
  f10_sala_desenhar(&ctx, &g_motor, 1900u);
  assert(has_text("Esperando o celular") && !has_text("Enviado para o celular de Henrique"));
  f10_sala_atualizar(&ctx, &g_motor, 11500u, 0.1f);
  assert(ctx.forcarQr == 1 && g_pedirCelCalls == 1);

  /* A confirmação deve acompanhar o ID do amigo mesmo se a lista mudar de ordem. */
  seed_lobby_2m(&ctx);
  f10s_carregar_amigos(&ctx);
  ctx.amigos[0].marcado = 1;
  SvAmigo primeiro = g_svAmigos[0];
  g_svAmigos[0] = g_svAmigos[1];
  g_svAmigos[1] = primeiro;
  f10s_carregar_amigos(&ctx);
  assert(!ctx.amigos[0].marcado && ctx.amigos[1].marcado);
  assert(!strcmp(ctx.amigos[1].id, primeiro.id));

  /* L-06: sem Companion -> abre QR diretamente */
  seed_lobby_2m(&ctx);
  g_compOnline = 0;
  f10_sala_abrir(&ctx, 1000u);
  settle_sala(&ctx, 1000u);
  ev = make_key(SDLK_RETURN);
  f10_sala_evento(&ctx, &g_motor, &ev, 1500u);
  f10_sala_atualizar(&ctx, &g_motor, 1900u, 0.4f);
  assert(ctx.genGuard.qr_valid == 1);
  oldGen = ctx.genGuard.qr_gen;
  reset_draws();
  f10_sala_desenhar(&ctx, &g_motor, 1900u);
  assert(has_text("O QR vale 10 minutos"));

  /* L-07 (N04): vencimento apos 10 min (600000 ms) invalida qrGen e foca "Gerar outro" */
  f10_sala_atualizar(&ctx, &g_motor, 1500u + F10_QR_TTL_MS, 0.016f);
  assert(ctx.forcarQr == 2);
  assert(g_invalidarQrCalls == 1);
  assert(ctx.genGuard.qr_valid == 0);
  assert(ctx.genGuard.qr_gen > oldGen);
  expiredGen = ctx.genGuard.qr_gen;
  assert(ctx.focoConvite.kind == F10_FK_ACTION &&
         ctx.focoConvite.action_id == F10_ACT_GERAR_OUTRO_QR);

  /* Resposta atrasada da geracao anterior (oldGen) e rejeitada! */
  assert(f10_qr_accept_response(&ctx.genGuard, oldGen, 1500u + F10_QR_TTL_MS + 50u) == 0);
  assert(ctx.genGuard.qr_valid == 0);

  reset_draws();
  f10_sala_desenhar(&ctx, &g_motor, 1500u + F10_QR_TTL_MS + 100u);
  assert(has_text("O QR venceu. O código continua valendo."));
  assert(has_text("Gerar outro"));
  assert(g_qrCardArcoCalls == 0); /* Nunca spinner vivo no QR vencido! */

  /* Pressionar OK em "Gerar outro" solicita novo QR com geracao mais nova */
  ev = make_key(SDLK_RETURN);
  f10_sala_evento(&ctx, &g_motor, &ev, 1500u + F10_QR_TTL_MS + 200u);
  assert(g_pedirCelCalls == 1);
  assert(ctx.forcarQr == 1);
  newGen = ctx.genGuard.qr_gen;
  assert(newGen > expiredGen);

  /* Simula resposta atrasada com srvGen velho (oldGen) -> rejeitada pelo atualizar! */
  snprintf(g_urlCel, sizeof g_urlCel, "https://nuvio.app/j/velho");
  g_qrGen = oldGen;
  f10_sala_atualizar(&ctx, &g_motor, 1500u + F10_QR_TTL_MS + 250u, 0.016f);
  assert(ctx.genGuard.qr_valid == 0);

  /* Resposta com a nova geracao (newGen) -> aceita! */
  snprintf(g_urlCel, sizeof g_urlCel, "https://nuvio.app/j/novo");
  g_urlCelEm = (Uint32)(1500u + F10_QR_TTL_MS + 300u);
  g_qrGen = newGen;
  f10_sala_atualizar(&ctx, &g_motor, 1500u + F10_QR_TTL_MS + 300u, 0.016f);
  assert(ctx.genGuard.qr_valid == 1);
  puts("PASS: test_l06_l07_l08_convidar_e_qr_gen");
}

/* ---- Teste 6: L-09..L-12 Reconexao, congelamento M10b e retorno L-13 ----- */
static void test_l09_l10_l11_l12_reconexao_e_fontes(void) {
  F10UiCtx ctx;
  SDL_Event ev;
  double frozenAngle;
  int frozenSec;
  seed_lobby_2m(&ctx);
  f10_sala_abrir(&ctx, 1000u);
  settle_sala(&ctx, 1000u);

  /* Move foco para Ajustes da sala (acao 1 na base) */
  ev = make_key(SDLK_DOWN);
  f10_sala_evento(&ctx, &g_motor, &ev, 1450u);
  ev = make_key(SDLK_LEFT);
  f10_sala_evento(&ctx, &g_motor, &ev, 1470u);
  assert(ctx.focoSala.action_id == F10_ACT_AJUSTES);

  /* L-09 Reconectando: mantem selecao e bloqueia acoes de servidor */
  g_reconectando = 1;
  f10_sala_atualizar(&ctx, &g_motor, 1600u, 0.1f);
  assert(ctx.focoSala.action_id == F10_ACT_AJUSTES);
  ev = make_key(SDLK_RETURN);
  f10_sala_evento(&ctx, &g_motor, &ev, 1620u);
  assert(ctx.camada == F10_CAM_SALA); /* Ajustes bloqueado durante L-09! */
  reset_draws();
  f10_sala_desenhar(&ctx, &g_motor, 1620u);
  assert(has_text("Reconectando"));

  /* L-10 Conexao perdida: congela spinners (M10b) e contador, foca "Tentar de novo" */
  g_reconectando = 0;
  g_conexaoCaiu = 1;
  f10_sala_atualizar(&ctx, &g_motor, 2000u, 0.1f);
  frozenAngle = ctx.seatSpin[1].phase;
  frozenSec = ctx.statusFrozenS;
  assert(frozenSec > 0);
  assert(ctx.focoSala.action_id == F10_ACT_TENTAR_NOVO);

  /* Avanca 5 segundos em L-10: fase do spinner e segundos permanecem congelados! */
  f10_sala_atualizar(&ctx, &g_motor, 7000u, 5.0f);
  assert(fabs(ctx.seatSpin[1].phase - frozenAngle) < 1e-9);
  assert(ctx.statusFrozenS == frozenSec);

  /* Anti-repeticao em "Tentar de novo" */
  ev = make_key(SDLK_RETURN);
  f10_sala_evento(&ctx, &g_motor, &ev, 7020u);
  assert(g_tentarReconCalls == 1);
  f10_sala_evento(&ctx, &g_motor, &ev, 7040u);
  assert(g_tentarReconCalls == 1); /* bloqueado enquanto reconEmVoo == 1 */

  /* Ao recuperar, spinner retoma da fase congelada (sem pular para 0) */
  g_conexaoCaiu = 0;
  g_reconEmVoo = 0;
  f10_sala_atualizar(&ctx, &g_motor, 7100u, 0.05f);
  assert(ctx.seatSpin[1].phase > frozenAngle);

  /* L-11: outro membro (Rafa) sem fonte -> identifica pelo nome */
  snprintf(g_motor.sala.m[1].st, sizeof g_motor.sala.m[1].st, "semfonte");
  f10_sala_atualizar(&ctx, &g_motor, 7200u, 0.05f);
  reset_draws();
  f10_sala_desenhar(&ctx, &g_motor, 7200u);
  assert(!has_text("Rafa está sem fonte."));   /* M4: a frase de antes ainda esta saindo */
  f10_sala_atualizar(&ctx, &g_motor, 7200u, 0.12f);
  f10_sala_atualizar(&ctx, &g_motor, 7200u, 0.12f);
  reset_draws();
  f10_sala_desenhar(&ctx, &g_motor, 7200u);
  assert(has_text("Rafa está sem fonte."));

  /* L-12: usuario local sem fonte -> oferece "Escolher fonte", abre L-13,
   * e f10_sala_retorno_fontes() devolve foco a "Escolher fonte"! */
  snprintf(g_motor.sala.m[0].st, sizeof g_motor.sala.m[0].st, "semfonte");
  f10_sala_atualizar(&ctx, &g_motor, 7300u, 0.05f);
  assert(ctx.focoSala.action_id == F10_ACT_ESCOLHER_FONTE);
  ev = make_key(SDLK_RETURN);
  f10_sala_evento(&ctx, &g_motor, &ev, 7320u);
  assert(ctx.pediuFontes == 1);
  assert(ctx.retornarFocoEscolherFonte == 1);
  assert(g_hostAbrirFontesCalls == 1);

  /* Testa bloco da sala em L-13 */
  assert(f10_sala_bloco_fontes_h(&ctx, &g_motor) > 100.0f);
  reset_draws();
  f10_sala_bloco_fontes_desenhar(&ctx, &g_motor, 1144.0f, 700.0f, 696.0f, 1.0f);
  assert(has_text("Escolha uma fonte para começar"));
  assert(has_text("Rafa"));

  /* Move foco artificialmente para outra acao antes de voltar -> retorno restaura "Escolher fonte"! */
  ctx.focoSala.action_id = F10_ACT_AJUSTES;
  f10_sala_retorno_fontes(&ctx, 7500u);
  assert(ctx.focoSala.kind == F10_FK_ACTION &&
         ctx.focoSala.action_id == F10_ACT_ESCOLHER_FONTE);

  /* Se a folha nasceu do player (sem superficie L-13), o retorno NAO reabre
   * uma camada de sala invisivel para capturar os controles do player. */
  f10_surf_reset(&ctx.surfFontes);
  ctx.camada = F10_CAM_NADA;
  ctx.camadaVisual = F10_CAM_NADA;
  f10_sala_retorno_fontes(&ctx, 7600u);
  assert(ctx.camada == F10_CAM_NADA);
  assert(ctx.camadaVisual == F10_CAM_NADA);
  puts("PASS: test_l09_l10_l11_l12_reconexao_e_fontes");
}

/* ---- Teste 7: Contagem C-01..C-04 (M5, frases, zero sob pergunta, M6) ---- */
static void test_c01_c04_contagem_m5_m6(void) {
  F10UiCtx ctx;
  SDL_Event ev;
  seed_lobby_2m(&ctx);
  f10_sala_abrir(&ctx, 1000u);
  settle_sala(&ctx, 1000u);

  /* Dispara contagem com prazo em 4000 ms (faltam 3000 ms -> digito 3) */
  g_motor.sala.rel.estado = JSE_TOCANDO;
  g_motor.sala.rel.t0 = 4000.0;
  f10_sala_atualizar(&ctx, &g_motor, 1000u, 0.016f);
  assert(ctx.camada == F10_CAM_CONTAGEM);
  assert(ctx.countdown.active == 1);
  assert(ctx.countdown.last_digit == 3);

  /* Frase 1 outro: "Voce e Rafa vao assistir juntos" + Vidro veu NV_C_VEU_MOMENTO_VIDRO */
  g_vidro = 1;
  reset_draws();
  f10_sala_desenhar(&ctx, &g_motor, 1320u);
  assert(has_text("Você e Rafa vão assistir juntos"));
  assert(has_text("3"));
  assert(has_rect_tok_alpha(NV_C_VEU_MOMENTO_VIDRO, 0.55f, 0.65f));
  assert(g_clockCalls == 1);

  /* Em Solido: fundo chapado #181A1F sem blur */
  g_vidro = 0;
  f10_sala_atualizar(&ctx, &g_motor, 1350u, 0.03f);
  reset_draws();
  f10_sala_desenhar(&ctx, &g_motor, 1350u);
  assert(g_vidroFolhaCalls == 0);
  assert(has_rect_near(0.0f, 0.0f, 1920.0f, 1080.0f, NV_C_SOLID_LOBBY_BG));

  /* Frase 2+ outros e frase solo */
  g_motor.sala.n = 3;
  snprintf(g_motor.sala.m[2].id, sizeof g_motor.sala.m[2].id, "u-bia");
  snprintf(g_motor.sala.m[2].nome, sizeof g_motor.sala.m[2].nome, "Bia");
  g_motor.sala.m[2].on = 1;
  reset_draws();
  f10_sala_desenhar(&ctx, &g_motor, 1400u);
  assert(has_text("Você, Rafa e mais 1 vão assistir juntos"));

  g_motor.sala.n = 1;
  reset_draws();
  f10_sala_desenhar(&ctx, &g_motor, 1450u);
  assert(has_text("Vocês vão assistir juntos"));
  g_motor.sala.n = 2;

  /* Pula digito perdido: de t=1450 (digito 3) salta direto para t=3100 (digito 1)! */
  f10_sala_atualizar(&ctx, &g_motor, 3100u, 1.65f);
  assert(ctx.countdown.last_digit == 1);
  assert(ctx.cdOldDigit == 3);
  /* Troca 110+110 ms sem sobreposicao: em +50 ms desenha so o 3; em +160 ms desenha so o 1 */
  reset_draws();
  f10_sala_desenhar(&ctx, &g_motor, 3150u);
  assert(has_text("3") && !has_text("1"));
  reset_draws();
  f10_sala_desenhar(&ctx, &g_motor, 3260u);
  assert(has_text("1") && !has_text("3"));

  /* Voltar durante contagem abre "Sair da sala?" SEM suspender prazo do servidor! */
  ev = make_key(SDLK_ESCAPE);
  f10_sala_evento(&ctx, &g_motor, &ev, 3400u);
  assert(ctx.camada == F10_CAM_SAIR);
  assert(ctx.focoPergunta == 0);
  assert(ctx.countdown.ask_exit_open == 1);

  /* Relogio unico mesmo com pergunta aberta sobre contagem */
  f10_sala_atualizar(&ctx, &g_motor, 3750u, 0.35f);
  reset_draws();
  f10_sala_desenhar(&ctx, &g_motor, 3750u);
  assert(g_clockCalls == 1);

  /* Chega a zero SOB a pergunta (t=4050 >= deadline 4000) -> mantem pergunta mas marca zero_under_dialog */
  f10_sala_atualizar(&ctx, &g_motor, 4050u, 0.30f);
  assert(ctx.camada == F10_CAM_SAIR);
  assert(ctx.countdown.zero_under_dialog == 1);
  assert(ctx.cinemaAtivo == 0);

  /* Fechar pergunta (Ficar / Voltar) revela C-04 imediatamente! */
  ev = make_key(SDLK_ESCAPE);
  f10_sala_evento(&ctx, &g_motor, &ev, 4100u);
  assert(ctx.cinemaAtivo == 1);
  assert(ctx.camada == F10_CAM_SALA);
  reset_draws();
  f10_sala_desenhar(&ctx, &g_motor, 4350u);
  assert(has_text("O título começou"));
  assert(has_text("Assistir"));
  assert(g_clockCalls == 1);

  /* M6: OK em "Assistir" inicia transicao para o player + fila de 1 comando entregue em q34 */
  ev = make_key(SDLK_RETURN);
  f10_sala_evento(&ctx, &g_motor, &ev, 4500u);
  assert(ctx.cinemaStartMs == 4500u);

  /* Enfileira 1o comando (SPACE = play/pause) em q2; 2o comando (LEFT) e descartado */
  ev = make_key(SDLK_SPACE);
  f10_sala_evento(&ctx, &g_motor, &ev, 4532u);
  ev = make_key(SDLK_LEFT);
  f10_sala_evento(&ctx, &g_motor, &ev, 4548u);
  assert(ctx.cinemaQueue.has_cmd == 1 && ctx.cinemaQueue.cmd_code == (int)SDLK_SPACE);

  /* Antes de q34 (t=4500+400ms): ainda nao entregou, relogio a 100% */
  f10_sala_atualizar(&ctx, &g_motor, 4900u, 0.4f);
  assert(g_hostOkCurtoCalls == 0);
  reset_draws();
  f10_sala_desenhar(&ctx, &g_motor, 4900u);
  assert(g_clockCalls == 1 && fabsf(g_lastClockAlpha - 1.0f) < 0.01f);

  /* Em q34 (34 * 16.67 ms ~= 567 ms): comando entregue, relogio a 100% */
  f10_sala_atualizar(&ctx, &g_motor, 5067u, 0.167f);
  assert(g_hostOkCurtoCalls == 1 && g_hostLastOkKey == SDLK_SPACE);
  assert(ctx.cinemaAtivo == 1);
  reset_draws();
  f10_sala_desenhar(&ctx, &g_motor, 5067u);
  assert(g_clockCalls == 1 && fabsf(g_lastClockAlpha - 1.0f) < 0.01f);

  /* Apos assentar (1200 ms): M6 conclui e fecha a camada do lobby */
  f10_sala_atualizar(&ctx, &g_motor, 5700u, 0.633f);
  assert(ctx.cinemaAtivo == 0 && ctx.camada == F10_CAM_NADA);
  puts("PASS: test_c01_c04_contagem_m5_m6");
}

/* ---- Teste 8: D-01 (T39 / M15) nao consome setas nem OK ------------------ */
static void test_d01_t39_passivo_e_m15(void) {
  F10UiCtx ctx;
  SDL_Event ev;
  static const SDL_Keycode KEYS[] = {
    SDLK_LEFT, SDLK_RIGHT, SDLK_UP, SDLK_DOWN, SDLK_RETURN, SDLK_SPACE, SDLK_ESCAPE
  };
  size_t i;
  seed_lobby_2m(&ctx);
  g_motor.sala.n = 1; /* sozinho no lobby -> Voltar descarta sala e ativa D-01 */
  f10_sala_abrir(&ctx, 1000u);
  settle_sala(&ctx, 1000u);

  ev = make_key(SDLK_ESCAPE);
  assert(f10_sala_evento(&ctx, &g_motor, &ev, 1500u) == 1);
  assert(ctx.camada == F10_CAM_NADA);
  assert(ctx.t39Ativo == 1);
  assert(ctx.surfT39.active == 1);

  /* D-01 NUNCA consome setas, OK nem Back — devolve 0 para o Detalhe manter o foco anterior! */
  for (i = 0; i < sizeof KEYS / sizeof KEYS[0]; i++) {
    ev = make_key(KEYS[i]);
    assert(f10_sala_evento(&ctx, &g_motor, &ev, 1600u + (uint64_t)i * 10u) == 0);
  }

  /* M15 expandido (320 ms): 1472, 35 . 400x56 + "Sala descartada" (Vidro via gfx_vidro_folha) */
  f10_sala_atualizar(&ctx, &g_motor, 1850u, 0.35f);
  reset_draws();
  f10_sala_desenhar_t39(&ctx, 1850u);
  assert(has_vidro_rect_near(1472.0f, 35.0f, 400.0f, 56.0f));
  assert(has_text("Sala descartada"));

  /* Apos 4000 ms fecha em 180 ms ate voltar a 1743,32 . 113x60 */
  f10_sala_atualizar(&ctx, &g_motor, 5500u, 3.65f);
  assert(ctx.t39Ativo == 0);
  assert(ctx.surfT39.open == 0);
  f10_sala_atualizar(&ctx, &g_motor, 5750u, 0.25f);
  assert(ctx.surfT39.active == 0);
  puts("PASS: test_d01_t39_passivo_e_m15");
}

/* ---- Teste 9: Guarda de abertura (q4) e movimento reduzido (120 ms) ------ */
static void test_guarda_abertura_e_movimento_reduzido(void) {
  F10UiCtx ctx;
  SDL_Event ev;
  F10Frame frA, frBack;
  seed_lobby_2m(&ctx);
  f10_sala_abrir(&ctx, 1000u);
  settle_sala(&ctx, 1000u);

  /* Abre Ajustes em t=2000: guarda de abertura ativa */
  f10s_abrir_ajustes(&ctx, 2000u);
  assert(ctx.focoAjustes.action_id == F10_ACT_ESCOLHER_TITULO);

  /* Em q2 (t=2032, antes de g>=0.6): 1a seta e enfileirada, 2a seta descartada, OK descartado! */
  ev = make_key(SDLK_DOWN);
  f10_sala_evento(&ctx, &g_motor, &ev, 2032u);
  f10_sala_evento(&ctx, &g_motor, &ev, 2040u);
  ev = make_key(SDLK_RETURN);
  f10_sala_evento(&ctx, &g_motor, &ev, 2048u);
  assert(ctx.focoAjustes.action_id == F10_ACT_ESCOLHER_TITULO); /* ainda nao moveu */
  assert(ctx.pediuEscolherFilme == 0); /* OK pendente descartado */

  /* Ao cruzar limiar (t=2240): flush aplica exatamente 1 direcao (Escolher titulo -> Fontes) */
  f10_sala_atualizar(&ctx, &g_motor, 2240u, 0.20f);
  assert(ctx.focoAjustes.action_id == F10_ACT_ESCOLHER_FONTE);
  assert(ctx.pediuEscolherFilme == 0);

  /* Reversao continua com Voltar em q4 (t=3064): back.g == a.g (zero salto!) */
  f10s_abrir_ajustes(&ctx, 3000u);
  frA = f10_surf_eval(&ctx.surfAjustes, 3064u, 0);
  assert(frA.g > 0.1 && frA.g < 0.9);
  ev = make_key(SDLK_ESCAPE);
  f10_sala_evento(&ctx, &g_motor, &ev, 3064u);
  assert(ctx.camada == F10_CAM_SALA);
  assert(ctx.surfAjustes.open == 0);
  frBack = f10_surf_eval(&ctx.surfAjustes, 3064u, 0);
  assert(fabs(frBack.g - frA.g) < 1e-6);

  /* Movimento reduzido (120 ms): alvo em q0, input em q4 (64 ms), fecha em q8 (128 ms), M12 sem scale/lift */
  g_reduzido = 1;
  f10_sala_abrir(&ctx, 4000u);
  {
    F10Frame frQ0 = f10_surf_eval(&ctx.surfSala, 4000u, 1);
    F10Rect rQ0 = f10_m1_rect(f10_rect_island_rest(), f10_rect_lobby(), frQ0.g, 1);
    F10Frame frQ4 = f10_surf_eval(&ctx.surfSala, 4064u, 1);
    F10M12Pose m12Red = f10_m12_pose(1.0, 1);
    assert(fabs(rQ0.x - 1112.0) < 0.1 && fabs(rQ0.w - 760.0) < 0.1 && fabs(rQ0.h - 497.0) < 0.1);
    assert(frQ4.input == 1);
    assert(fabs(m12Red.scale - 1.0) < 1e-6 && fabs(m12Red.lift_y) < 1e-6);
    /* P2-07: em movimento reduzido, foco assentado em 1.0 NAO oscila para 0.8667! */
    assert(fabs(f10_m12_step(1.0, 1, 0.016, 1) - 1.0) < 1e-9);
    assert(fabs(f10_m12_step(0.0, 0, 0.016, 1) - 0.0) < 1e-9);
  }
  f10s_abrir_ajustes(&ctx, 5000u);
  f10_surf_close(&ctx.surfAjustes, 5200u, 1);
  assert(f10_surf_eval(&ctx.surfAjustes, 5328u, 1).g <= 0.001);
  assert(ctx.surfAjustes.active == 0);
  puts("PASS: test_guarda_abertura_e_movimento_reduzido");
}

/* ---- Teste 10: Regressoes Codex R2 (P1-1 M6, P1-2 Escolher titulo, P2-1 QR wrap, P2-2 UTF-8) */
static void test_codex_r2_sala_regressoes(void) {
  F10UiCtx ctx;
  SDL_Event ev;
  char buf[16];
  char small3[3];
  char small4[4];

  /* [Codex P1-1] M6 (Cinema -> Player) encerra surfSala e impede desenho do lobby */
  seed_lobby_2m(&ctx);
  f10_sala_abrir(&ctx, 1000u);
  settle_sala(&ctx, 1000u);
  ctx.cinemaAtivo = 1;
  ctx.cinemaStartMs = 0u;
  f10s_iniciar_m6(&ctx, 2000u);
  f10_sala_atualizar(&ctx, &g_motor, 3600u, 1.6f);
  assert(ctx.lobbyAberto == 0);
  assert(ctx.cinemaAtivo == 0);
  assert(ctx.camada == F10_CAM_NADA);
  assert(ctx.surfSala.active == 0 && ctx.surfSala.open == 0);
  reset_draws();
  f10_sala_desenhar(&ctx, &g_motor, 3616u);
  assert(g_nRects == 0 && g_nTxts == 0 && g_vidroFolhaCalls == 0);

  /* [Codex P1-2] Escolher titulo suspende desenho e captura de eventos do lobby */
  seed_lobby_2m(&ctx);
  f10_sala_abrir(&ctx, 1000u);
  settle_sala(&ctx, 1000u);
  f10s_abrir_ajustes(&ctx, 1500u);
  f10_sala_atualizar(&ctx, &g_motor, 1900u, 0.4f);
  assert(ctx.focoAjustes.action_id == F10_ACT_ESCOLHER_TITULO);
  ev = make_key(SDLK_RETURN);
  assert(f10_sala_evento(&ctx, &g_motor, &ev, 1920u) == 1);
  assert(ctx.escolhendoFilme == 1);
  assert(ctx.surfSala.active == 0 && ctx.surfAjustes.active == 0);
  reset_draws();
  f10_sala_desenhar(&ctx, &g_motor, 1936u);
  assert(g_nRects == 0 && g_nTxts == 0 && g_vidroFolhaCalls == 0);
  ev = make_key(SDLK_RIGHT);
  assert(f10_sala_evento(&ctx, &g_motor, &ev, 1950u) == 0);
  /* Retorno limpo a sala */
  f10_sala_abrir(&ctx, 2000u);
  assert(ctx.escolhendoFilme == 0 && ctx.lobbyAberto == 1 && ctx.camada == F10_CAM_SALA);

  /* [Codex P2-1] TTL do QR usa diferenca modular 32-bit e preserva emissao ao reabrir */
  seed_lobby_2m(&ctx);
  snprintf(g_urlCel, sizeof g_urlCel, "https://nuvio.app/j/wrap");
  g_urlCelEm = 1000u;
  ctx.genGuard.qr_valid = 0;
  ctx.agoraTick32 = 500u; /* wraparound 32-bit: (uint32_t)(500 - 1000) >> 600000 */
  assert(f10s_qr_expirado(&ctx, 500u) == 1);
  g_urlCelEm = 0xFFFFFF00u;
  ctx.agoraTick32 = 0x00000100u; /* 512 ms apos wrap: ainda valido */
  assert(f10s_qr_expirado(&ctx, 0x00000100u) == 0);

  /* Reabrir convite nao reinicia TTL */
  seed_lobby_2m(&ctx);
  g_compOnline = 0;
  f10_sala_abrir(&ctx, 1000u);
  settle_sala(&ctx, 1000u);
  snprintf(g_urlCel, sizeof g_urlCel, "https://nuvio.app/j/persist");
  g_urlCelEm = 2000u;
  ctx.agoraTick32 = 2000u;
  f10s_abrir_convite(&ctx, &g_motor, 2000u);
  assert(ctx.genGuard.qr_valid == 1 && ctx.genGuard.qr_issued_ms == 2000u);
  /* Fecha e reabre 300 s depois -> emissao original preservada (2000 ms) */
  ctx.mostrarConvite = 0;
  ctx.genGuard.qr_valid = 0;
  ctx.agoraTick32 = 302000u;
  f10s_abrir_convite(&ctx, &g_motor, 302000u);
  assert(ctx.genGuard.qr_valid == 1 && ctx.genGuard.qr_issued_ms == 2000u);
  /* Ao completar 600 s desde 2000 (t=602000), vence! */
  ctx.agoraTick32 = 2000u + F10_QR_TTL_MS;
  assert(f10s_qr_expirado(&ctx, 2000u + F10_QR_TTL_MS) == 1);

  /* [Codex P2-2 + R3 P2-1] f10_utf8_inicial / f10s_inicial: RFC-3629 estrito (1..4 bytes) */
  f10s_inicial("\xe6\x9d\x8e", buf, sizeof buf); /* "李" */
  assert((unsigned char)buf[0] == 0xe6u && (unsigned char)buf[1] == 0x9du &&
         (unsigned char)buf[2] == 0x8eu && buf[3] == '\0');
  f10s_inicial("ana", buf, sizeof buf);
  assert(!strcmp(buf, "A"));
  f10s_inicial("\xc3\x89rica", buf, sizeof buf); /* "Érica" */
  assert((unsigned char)buf[0] == 0xc3u && (unsigned char)buf[1] == 0x89u && buf[2] == '\0');
  f10s_inicial("\xf0\x9f\x98\x80", buf, sizeof buf); /* "😀" */
  assert((unsigned char)buf[0] == 0xf0u && (unsigned char)buf[1] == 0x9fu &&
         (unsigned char)buf[2] == 0x98u && (unsigned char)buf[3] == 0x80u && buf[4] == '\0');
  /* Fronteiras validas RFC-3629 (U+0800, U+D7FF, U+E000, U+10000, U+10FFFF) */
  f10_utf8_inicial("\xe0\xa0\x80", buf, sizeof buf);
  assert((unsigned char)buf[0] == 0xe0u && (unsigned char)buf[1] == 0xa0u &&
         (unsigned char)buf[2] == 0x80u && buf[3] == '\0');
  f10_utf8_inicial("\xed\x9f\xbf", buf, sizeof buf);
  assert((unsigned char)buf[0] == 0xedu && (unsigned char)buf[1] == 0x9fu &&
         (unsigned char)buf[2] == 0xbfu && buf[3] == '\0');
  f10_utf8_inicial("\xee\x80\x80", buf, sizeof buf);
  assert((unsigned char)buf[0] == 0xeeu && (unsigned char)buf[1] == 0x80u &&
         (unsigned char)buf[2] == 0x80u && buf[3] == '\0');
  f10_utf8_inicial("\xf0\x90\x80\x80", buf, sizeof buf);
  assert((unsigned char)buf[0] == 0xf0u && (unsigned char)buf[1] == 0x90u &&
         (unsigned char)buf[2] == 0x80u && (unsigned char)buf[3] == 0x80u && buf[4] == '\0');
  f10_utf8_inicial("\xf4\x8f\xbf\xbf", buf, sizeof buf);
  assert((unsigned char)buf[0] == 0xf4u && (unsigned char)buf[1] == 0x8fu &&
         (unsigned char)buf[2] == 0xbfu && (unsigned char)buf[3] == 0xbfu && buf[4] == '\0');
  /* Buffer curto nao gera UTF-8 truncado */
  f10s_inicial("\xe6\x9d\x8e", small3, sizeof small3);
  assert(!strcmp(small3, "?"));
  f10s_inicial("\xf0\x9f\x98\x80", small4, sizeof small4);
  assert(!strcmp(small4, "?"));
  f10s_inicial("\xe6 ", buf, sizeof buf); /* sequencia invalida */
  assert(!strcmp(buf, "?"));
  /* [Codex R3 P2-1] Rejeita overlongs, surrogates UTF-16 e > U+10FFFF (RFC-3629) */
  {
    static const char *const invalidos[] = {
      "\xe0\x80\x80",       /* overlong 3-byte (NUL) */
      "\xe0\x9f\xbf",       /* overlong 3-byte (U+07FF) */
      "\xed\xa0\x80",       /* surrogate UTF-16 U+D800 */
      "\xed\xbf\xbf",       /* surrogate UTF-16 U+DFFF */
      "\xf0\x80\x80\x80",   /* overlong 4-byte (NUL) */
      "\xf0\x8f\xbf\xbf",   /* overlong 4-byte (U+FFFF) */
      "\xf4\x90\x80\x80",   /* > U+10FFFF (U+110000) */
      "\xc0\xaf",           /* overlong 2-byte */
      "\xc1\xbf",           /* overlong 2-byte */
      "\xf5\x80\x80\x80",   /* lead byte > 0xF4 */
      "\xe0\xa0",           /* 3-byte truncado */
      "\xf0\x9f\x98"        /* 4-byte truncado */
    };
    size_t idx;
    for (idx = 0u; idx < sizeof(invalidos) / sizeof(invalidos[0]); idx++) {
      memset(buf, 'X', sizeof buf);
      f10_utf8_inicial(invalidos[idx], buf, sizeof buf);
      assert(buf[0] == '?' && buf[1] == '\0');
      memset(buf, 'X', sizeof buf);
      f10s_inicial(invalidos[idx], buf, sizeof buf);
      assert(buf[0] == '?' && buf[1] == '\0');
    }
  }

  puts("PASS: test_codex_r2_sala_regressoes (P1-1, P1-2, P2-1, P2-2 + R3 UTF-8 RFC-3629)");
}

int main(void) {
  test_geometria_superficies_e_relogio();
  test_navegacao_2d_foco_id_e_m12();
  test_l02_l03_arte_so_em_solido();
  test_l04_trocar_sala_seguranca();
  test_l06_espera_qr();
  test_l06_l07_l08_convidar_e_qr_gen();
  test_l09_l10_l11_l12_reconexao_e_fontes();
  test_c01_c04_contagem_m5_m6();
  test_d01_t39_passivo_e_m15();
  test_guarda_abertura_e_movimento_reduzido();
  test_codex_r2_sala_regressoes();
  puts("ALL PASS: f10_sala_contratos (juntosui_sala.inc)");
  return 0;
}

#else
/* ==========================================================================
 * MODO 2 (-DF10_TEST_STREAMS_M1D): Contratos reais de src/streams.c (L-13 M1d)
 * ========================================================================== */
#include "streams.h"
#include "gfx.h"
#include "nv_tokens.h"

static uint64_t g_fakeNowMs = UINT64_C(1700000000000);
static uint64_t fixtureNow(void) { return g_fakeNowMs; }
#define streamfit_agora_ms fixtureNow
#define STREAMFIT_REDE_EXISTE 1
#include "stub_perfisessao.h"

static int g_vidro = 1;
static int g_reduzido = 0;
static int g_vidroFolhaCalls = 0;
static int g_weakBlocoCalls = 0;
static int g_weakRetornoFocoCalls = 0;
static int g_clockCalls = 0;
static int g_txtBadAlpha = 0;

typedef struct { GfxRect r; float cr, cg, cb, ca; } RectDraw;
static RectDraw g_rects[512];
static int g_nRects = 0;
static GfxRect g_vidroRects[64];
static int g_nVidroRects = 0;

static void reset_logs(void) {
  g_nRects = 0;
  g_nVidroRects = 0;
  g_vidroFolhaCalls = 0;
  g_weakBlocoCalls = 0;
  g_clockCalls = 0;
  g_txtBadAlpha = 0;
}

#include "../src/streams.c"
#include "f10_farol_stub.h"
#include "f10_streams_stub.h"
#undef streamfit_agora_ms

/* Implementa os weak hooks de src/streams.c para validar o caminho weak (sem stream_folha_sala_h)! */
float f10_streams_sala_bloco_h(void) { return 188.0f; }
void f10_streams_sala_bloco_desenhar(float x, float y, float w, float a) {
  (void)x; (void)y; (void)w; (void)a;
  g_weakBlocoCalls++;
}
void f10_streams_sala_retornar_foco(void) {
  g_weakRetornoFocoCalls++;
}
void juntosui_desenhar_relogio(float rightEdge, float y, float a) {
  (void)rightEdge; (void)y; (void)a;
  g_clockCalls++;
}

/* ---- Stubs minimos para streams.c headless ------------------------------- */
float gfx_tex_aspect_atual = 0.0f;
int gfx_vidro_sem_aro = 0;
int gfx_vidro_camada;
float (*stream_folha_sala_h)(void) = NULL;
void (*stream_folha_sala_desenhar)(float x, float y, float w, float a) = NULL;

Uint32 SDL_GetTicks(void) { return (Uint32)g_fakeNowMs; }
const char *i18n(const char *s) { return s; }

int ajustes_vidro(void) { return g_vidro; }
void ajustes_acento(float *r, float *g, float *b) { *r = 0.85f; *g = 0.25f; *b = 0.71f; }
int ajustes_animacoes_reduzidas(void) { return g_reduzido; }
int ajustes_audio_externo(void) { return 0; }
int ajustes_audio_externo_avisar_grande(void) { return 0; }
int ajustes_audio_externo_ocultar_fora_cache(void) { return 0; }
int ajustes_audio_externo_so_audio(void) { return 0; }
int ajustes_dolby_atmos(void) { return 0; }
int ajustes_dolby_vision(void) { return 0; }
int ajustes_dts_desligado(void) { return 0; }
int ajustes_dv_mkv(void) { return 0; }
int ajustes_folha_classica(void) { return 0; }
int ajustes_fonte_carga_brilho_alto(void) { return 0; }
int ajustes_fonte_escopo(void) { return 0; }
int ajustes_fonte_hdr(void) { return 0; }
int ajustes_fonte_idioma_audio(void) { return 0; }
int ajustes_fonte_manual(void) { return 0; }
int ajustes_fonte_ocultar(int regra) { (void)regra; return 0; }
int ajustes_fonte_ordem_addon(void) { return 0; }
int ajustes_fonte_ordem_uso(void) { return 0; }
int ajustes_fonte_primeira(void) { return 0; }
int ajustes_fonte_prioridade(void) { return 0; }
int ajustes_fonte_regex_modo(void) { return 0; }
int ajustes_fonte_texto_addon(void) { return 0; }
int ajustes_fonte_texto_logo(void) { return 0; }
int ajustes_fonte_usar_outros(void) { return 0; }
int ajustes_idioma(void) { return 0; }
const char *ajustes_p2p_url(void) { return ""; }
const char *ajustes_qualidade(void) { return "Automatica"; }
int ajustes_relogio_12h(void) { return 0; }
int ajustes_relogio_negrito(void) { return 0; }
int ajustes_selos_coloridos(void) { return 0; }
int ajustes_selos_embaixo(void) { return 0; }
int ajustes_tamanho_max_gb(void) { return 0; }
int ajustes_tamanho_min_gb(void) { return 0; }
int ajustes_tinta_foco(void) { return 0; }
void ajustes_ui_ilha_a(GfxRect r, float raioPx, int modal, float a) { (void)r; (void)raioPx; (void)modal; (void)a; }

int addons_ativo(int i) { (void)i; return 0; }
const char *addons_base(int i) { (void)i; return ""; }
int addons_chave_estatistica(int i, char chave[32]) { (void)i; chave[0] = 0; return 0; }
AddEstado addons_estado(void) { return ADD_PRONTO; }
int addons_fornece(int i, int oque) { (void)i; (void)oque; return 0; }
int addons_isolado_s(int i) { (void)i; return 0; }
int addons_motivo_vazio(char *dst, unsigned n) { if (n) dst[0] = 0; return 0; }
int addons_n(void) { return 0; }
const char *addons_nome(int i) { (void)i; return ""; }
int addons_ocupado(void) { return 0; }
int addons_parcial_abas(AddonAba *out, int max) { (void)out; (void)max; return 0; }
unsigned addons_parcial_rev(void) { return 0; }
void aioui_abrir(int addon) { (void)addon; }
int aioui_detectar(int addon) { (void)addon; return 0; }
void aioui_inspecionar(const char *id, const char *tipo) { (void)id; (void)tipo; }
AddonModo addonmodo_get(uint64_t id) { (void)id; return AM_AUTO; }
int addonmodo_permite(uint64_t id, int direto, int debrid, int p2p) { (void)id; (void)direto; (void)debrid; (void)p2p; return 1; }
int audioext_alternar(const char *u, const char *c, const char *n) { (void)u; (void)c; (void)n; return -1; }
void audioext_alvo(const char *alvo) { (void)alvo; }
void audioext_definir_faixa(int s) { (void)s; }
void audioext_dopasuj_pedir(void) {}
void audioext_escolher(const char *u, const char *c, const char *n, const char *i) { (void)u; (void)c; (void)n; (void)i; }
const char *audioext_idioma_principal(void) { return "pt"; }
void audioext_idioma_principal_definir(const char *i) { (void)i; }
void audioext_lembrar_faixa_serie(const AudioExtFaixa *f) { (void)f; }
void audioext_lembrar_serie(const AudioExtIdent *id) { (void)id; }
int audioext_marcada(const char *u) { (void)u; return 0; }
void audioext_original(void) {}
int audioext_pedido(const char *u) { (void)u; return 0; }
void audioext_serie_achou(const char *u, const char *c, const char *n) { (void)u; (void)c; (void)n; }
int audioext_serie_procura(const char *a, AudioExtIdent *id) { (void)a; (void)id; return 0; }
void audioext_sonda_cancelar(void) {}
int audioext_sonda_disponivel(void) { return 0; }
int audioext_sonda_resultado(unsigned g, AudioExtFaixa *o, int m) { (void)g; (void)o; (void)m; return -1; }
unsigned audioext_sondar(const char *u, const char *c) { (void)u; (void)c; return 0; }
int audioext_tocando(void) { return 0; }
const char *audioinfo_canais(int c) { (void)c; return ""; }
int audioinfo_texto(const char *c, int ch, int a, char *o, size_t n) { (void)c; (void)ch; (void)a; if (n) o[0] = 0; return 0; }
void botao_luz(GfxRect r, float f, float a) { (void)r; (void)f; (void)a; }
int cat_id_stream(int i, int t, int e, char *d, unsigned n) { (void)i; (void)t; (void)e; if (n) d[0] = 0; return 0; }
const CatItem *cat_item(int i) { (void)i; return NULL; }
const char *logotitulo_url(const CatItem *ci, float maxW) { (void)ci; (void)maxW; return NULL; }
float ctx_menu_altura(int n) { (void)n; return 40.0f; }
void ctx_menu_desenhar(GfxRect m, const char *nome, const char *meta, float metaA,
                       const CtxLinha *l, int n, const float *focoL, float linhasA,
                       float a, void (*focar)(int, int), void (*ativar)(int, int)) {
  (void)m; (void)nome; (void)meta; (void)metaA; (void)l; (void)n; (void)focoL; (void)linhasA; (void)a; (void)focar; (void)ativar;
}
float ctx_menu_largura(const CtxLinha *l, int n) { (void)l; (void)n; return 200.0f; }
void ctx_menu_veu(float a) { (void)a; }
void ctxhold_cancelar(CtxHold *h) { if (h) memset(h, 0, sizeof *h); }
int ctxhold_evento(CtxHold *h, const SDL_Event *e, int c) { (void)h; (void)e; (void)c; return CTXH_NADA; }
int ctxhold_passo(CtxHold *h, Uint32 t, int f) { (void)h; (void)t; (void)f; return 0; }
int debrid_ativo(void) { return 0; }
int debrid_cache_lote(int q, const char (*h)[48], int n, signed char *r, unsigned t) {
  (void)q; (void)h; (void)t; for (int i = 0; i < n; i++) r[i] = -1; return -1;
}
void debrid_contexto_capturar(DebridContexto *c) { (void)c; }
void debrid_contexto_entrar(const DebridContexto *c) { (void)c; }
void debrid_contexto_sair(void) {}
void debrid_dica_fonte(const char *infoHash, int fileIdx, const char *arquivo, const char *fontes) {
  (void)infoHash; (void)fileIdx; (void)arquivo; (void)fontes;
}
int debrid_servico_disponivel(int q) { (void)q; return 0; }
int debrid_tb_disponivel(void) { return 0; }
int fonteauto_tentativas(int m, int p) { (void)m; (void)p; return 0; }
int fonteauto_fila_o(int m, int t, int p, const long *pts, const unsigned char *ac,
                     const unsigned char *ex, const signed char *g, const int *rk, int ou, int mx, int *f) {
  (void)m; (void)t; (void)p; (void)pts; (void)ac; (void)ex; (void)g; (void)rk; (void)ou; (void)mx; (void)f;
  return 0;
}
void fontefalha_addon_chave(const char *b, char *d, unsigned n) { snprintf(d, n, "%s", b ? b : ""); }
int fontefalha_addon_ao_vivo(const char *k) { (void)k; return 0; }
void fontefalha_config(FonteFalhaConfig *s) { if (s) memset(s, 0, sizeof *s); }
void fontefalha_filtro(FonteFiltroConfig *out) { if (out) memset(out, 0, sizeof *out); }
int fontefalha_filtro_ativo(void) { return 0; }
int fontefalha_filtro_definir(const FonteFiltroConfig *f) { (void)f; return 0; }
int fontepref_escolher(const char *id) { (void)id; return -1; }
int fontepref_escolher_manual(const char *id) { (void)id; return -1; }
unsigned fontepref_revisao(void) { return 0; }
int fonteregra_grupo(const FonteRegraCfg *c, const char *n, int p, const char *t) { (void)c; (void)n; (void)p; (void)t; return 0; }
int fonteregra_no_escopo(const FonteRegraCfg *c, int p) { (void)c; (void)p; return 1; }
int fonteregra_ordem_rank(const char *n) { (void)n; return 0; }
unsigned fonteregra_versao(void) { return 0; }
void fontescanais_atualizar(void) {}
int fontescanais_escolher(int indice, time_t agora) { (void)indice; (void)agora; return -1; }
const FontesCanais *fontescanais_estado(void) { return NULL; }
void fontescanais_limpar(void) {}
long fontesmortas_idade(const Stream *s) { (void)s; return -1; }
unsigned fontesmortas_versao(void) { return 0; }
void gfx_anel(GfxRect r, float raio, float esp, float cr, float cg, float cb, float ca) {
  (void)r; (void)raio; (void)esp; (void)cr; (void)cg; (void)cb; (void)ca;
}
void gfx_cor(GfxRect r, float raio, float cr, float cg, float cb, float ca) {
  (void)raio;
  if (g_nRects < 512) {
    g_rects[g_nRects].r = r;
    g_rects[g_nRects].cr = cr; g_rects[g_nRects].cg = cg; g_rects[g_nRects].cb = cb; g_rects[g_nRects].ca = ca;
    g_nRects++;
  }
}
int gfx_efeitos_minimos(void) { return 1; }
float gfx_escala(void) { return 1.0f; }
float gfx_escala_entrar(void) { return 1.0f; }
void gfx_escala_sair(float a) { (void)a; }
float gfx_escala_ui(void) { return 1.0f; }
float gfx_escala_txt(void) { return 1.0f; }
int gfx_foco_placa(GfxRect r, float raio, float foco, float a) { (void)r; (void)raio; (void)foco; (void)a; return 0; }
void gfx_icone(GfxRect r, const char *n, float cr, float cg, float cb, float ca) { (void)r; (void)n; (void)cr; (void)cg; (void)cb; (void)ca; }
void gfx_luz_canto(GfxRect r, float raio, float cx, float cy, float alc, float cr, float cg, float cb, float ca) {
  (void)r; (void)raio; (void)cx; (void)cy; (void)alc; (void)cr; (void)cg; (void)cb; (void)ca;
}
void gfx_recorte(float x, float y, float w, float h) { (void)x; (void)y; (void)w; (void)h; }
GfxRecorteAnt gfx_recorte_dentro(float x, float y, float w, float h) { (void)x; (void)y; (void)w; (void)h; return (GfxRecorteAnt){0}; }
void gfx_recorte_voltar(GfxRecorteAnt ant) { (void)ant; }
void gfx_rect(GfxRect r, GLuint t, GfxModo m, float p0, float p1, float p2, float p3, float cr, float cg, float cb, float ca) {
  (void)r; (void)t; (void)m; (void)p0; (void)p1; (void)p2; (void)p3; (void)cr; (void)cg; (void)cb; (void)ca;
}
void gfx_sombra_caixa(GfxRect c, float r, float dx, float dy, float b, unsigned col) { (void)c; (void)r; (void)dx; (void)dy; (void)b; (void)col; }
void gfx_veu_css(GfxRect r, int b, float c, float f, float a) { (void)r; (void)b; (void)c; (void)f; (void)a; }
void gfx_vidro_chip(GfxRect r, float raio, float fundo, float a) { (void)r; (void)raio; (void)fundo; (void)a; }
void gfx_vidro_folha(GfxRect r, float raio, float a) {
  (void)raio; (void)a;
  if (g_nVidroRects < 64) g_vidroRects[g_nVidroRects++] = r;
  g_vidroFolhaCalls++;
}
void gfx_vidro_pilula_cheia(GfxRect r, float raio, float f, float a) { (void)r; (void)raio; (void)f; (void)a; }
int ondever_abrir(const char *n) { (void)n; return ONDE_INFO; }
void ondever_apps_atualizar(void) {}
int ondever_estado(const char *n) { (void)n; return 0; }
int ondever_item(const char *id, int ix, OndeVer *o) { (void)id; (void)ix; (void)o; return 0; }
int ondever_n(const char *id) { (void)id; return 0; }
int ondever_status(const char *id) { (void)id; return ONDE_FALHOU; }
int p2p_ativo(void) { return 0; }
int naovideo_nome(const char *r, const char *d, int a, long mb) {
  (void)r; (void)a; (void)mb;
  return (d && strstr(d, ".nfo") != NULL) ? 1 : 0;
}
char nv_dobra_estilizada(unsigned long cp) { (void)cp; return 0; }
void streamfit_foto(StreamfitFoto *s, uint64_t a) { (void)a; if (s) memset(s, 0, sizeof *s); }
StreamfitClasse streamfit_classificar(const StreamfitFoto *f, const char *u, uint64_t b, double d, StreamfitResultado *s) {
  (void)f; (void)u; (void)b; (void)d; if (s) memset(s, 0, sizeof *s); return SF_ADEQUADA;
}
void streamfit_particionar(int *o, int n, const unsigned char *c, int t, int *tmp) { (void)o; (void)n; (void)c; (void)t; (void)tmp; }
void vazao_fmt_mbps(char *dst, size_t n, int kbps, char sep) { (void)kbps; (void)sep; if (n) dst[0] = 0; }
int partes_airlock_estado(int *l, char *d, unsigned n) { (void)l; (void)d; (void)n; return -2; }
void partes_airlock_pedir(int u, int i, int l) { (void)u; (void)i; (void)l; }
void partes_aquecer(void) {}
int partes_arquivo_de(const char *alvo, PartesPonto *p) { (void)alvo; if (p) memset(p, 0, sizeof *p); return 0; }
void partes_cancelar(void) {}
int partes_disponivel(void) { return 0; }
int partes_hashes_texto(const char *s, char out[][41], int m) { (void)s; (void)out; (void)m; return 0; }
int partes_lista_copiar(PartesLista *d, const PartesLista *o) { (void)d; (void)o; return 0; }
void partes_lista_limpar(PartesLista *l) { if (l) memset(l, 0, sizeof *l); }
int partes_numero(const PartesLista *l, int k) { (void)l; (void)k; return -1; }
void partes_pedir(const Stream *s, const char *t) { (void)s; (void)t; }
void partes_pedir_cedo(const Stream *s, const char *t) { (void)s; (void)t; }
void partes_pedir_item(const Stream *s, int i) { (void)s; (void)i; }
int partes_resultado(PartesLista *l) { (void)l; return PARTES_VAZIO; }
int partes_sessao_indice(void) { return -1; }
const PartesLista *partes_sessao_lista(void) { return NULL; }
int player_aberto(void) { return 1; }
void player_episodio_atual(int *t, int *e) { if (t) *t = 2; if (e) *e = 4; }
const char *player_id_canal(void) { return ""; }
int player_indice(void) { return -1; }
unsigned player_recarregar_contexto(void) { return 0; }
int player_recarregar_fonte(unsigned c) { (void)c; return 0; }
void player_toast(const char *t, unsigned ms) { (void)t; (void)ms; }
void player_toast_ex(const char *t, unsigned ms, const char *ic, int tom) { (void)ic; (void)tom; player_toast(t, ms); }
int plrilha_direita(void) { return 1; }
void plrilha_pedir(const PlrIlhaPedido *p) { (void)p; }
int plrilha_rect(GfxRect *r) { (void)r; return 0; }
int plrilha_fim_atual(char *o, size_t n) { if (o && n) o[0] = 0; return 0; }
float gfx_opacidade_grupo = 1.0f;
float modal21_botao_largura(const char *s, const char *ic) { (void)ic; return s ? (float)strlen(s) * 8.0f + 48.0f : 56.0f; }
float modal21_botao(GfxRect r, const char *s, const char *ic, int f, int e, float a) {
  (void)s; (void)ic; (void)f; (void)e; (void)a; return r.w;
}
float txt_bloco_corta(TxtEstilo e, const char *s, int r, int g, int b, float x, float y, float w, float l, float a, int n) {
  (void)e; (void)s; (void)r; (void)g; (void)b; (void)x; (void)y; (void)w; (void)a; (void)n; return l;
}
float txt_bloco_centro_bruto(TxtEstilo e, const char *s, int r, int g, int b, float x, float y, float w, float l, float a, int n) {
  (void)e; (void)s; (void)r; (void)g; (void)b; (void)x; (void)y; (void)w; (void)a; (void)n; return l;
}
void plrui_anel(float cx, float cy, float d, int c, Uint32 ag, float a) { (void)cx; (void)cy; (void)d; (void)c; (void)ag; (void)a; }
void plrui_decimal(char *s) { (void)s; }
float plrui_kicker(const char *s, float x, float y, int r, int g, int b, float a) { (void)s; (void)x; (void)y; (void)r; (void)g; (void)b; (void)a; return 100.0f; }
void plrui_linha_foco(GfxRect r, float raioPx, float a) { (void)r; (void)raioPx; (void)a; }
void plrui_material_s(GfxRect r, float raioPx, int m, float a, int ss) { (void)r; (void)raioPx; (void)m; (void)a; (void)ss; }
float plrui_seg(const char *const *rotulos, const int *contagem, int n, float sel, float ed, float x, float y, float a) {
  (void)rotulos; (void)contagem; (void)n; (void)sel; (void)ed; (void)x; (void)y; (void)a; return 200.0f;
}
#undef ponteiro_alvo
void ponteiro_alvo(float x, float y, float w, float h, PonteiroFn f, PonteiroFn a, int p0, int p1) { (void)x; (void)y; (void)w; (void)h; (void)f; (void)a; (void)p0; (void)p1; }
int ponteiro_ativo(void) { return 0; }
void ponteiro_camada(void) {}
void ilha_corpo(float w, float h, IlhaCorpo corpo, void *u) { (void)w; (void)h; (void)corpo; (void)u; }
GfxRect ilha_corpo_rect(void) { return (GfxRect){0}; }
void ilha_corpo_sem_sombra(void) {}
void ponteiro_alvo_faixa(float x, float y, float w, float h, float y0, float y1, PonteiroFn f, PonteiroFn a, int p0, int p1) {
  (void)x; (void)y; (void)w; (void)h; (void)y0; (void)y1; (void)f; (void)a; (void)p0; (void)p1;
}
int selospacote_ativo(void) { return -1; }
int selospacote_casar(const char *const *p, int n, unsigned short *o, int m) { (void)p; (void)n; (void)o; (void)m; return 0; }
void selospacote_colorido(int c) { (void)c; }
int selospacote_embutidos_ok(void) { return 0; }
const SeloFiltro *selospacote_filtro(unsigned short id) { (void)id; return NULL; }
unsigned selospacote_versao(void) { return 1; }
float tex_aspecto(const char *c) { (void)c; return 16.0f / 9.0f; }
int tex_falhou(const char *c) { (void)c; return 0; }
int tex_marca_escura(const char *c) { (void)c; return 0; }
GLuint tex_obter_larg(const char *c, float w) { (void)c; (void)w; return 0; }
GLuint tex_obter_larg_qualquer(const char *c, float w) { (void)c; (void)w; return 0; }
float txt_addon_altura(TxtEstilo st, const char *s, float w, int ml) { (void)st; (void)s; (void)w; (void)ml; return 24.0f; }
float txt_addon_bloco(TxtEstilo st, const char *s, float x, float y, float w, int g, float a, int *l, float ct, float cb) {
  (void)st; (void)s; (void)x; (void)y; (void)w; (void)g; (void)a; (void)l; (void)ct; (void)cb; return 24.0f;
}
float txt_bloco(TxtEstilo e, const char *s, int r, int g, int b, float x, float y, float w, float l, float a, int n) {
  (void)e; (void)s; (void)r; (void)g; (void)b; (void)x; (void)y; (void)w; (void)a; (void)n; return l;
}
void txt_desenhar_alpha(TxtLinha l, float x, float y, float a) { (void)l; (void)x; (void)y; (void)a; }
void txt_desenhar_tom(TxtLinha l, float x, float y, float cr, float cg, float cb, float a) { (void)l; (void)x; (void)y; (void)cr; (void)cg; (void)cb; (void)a; }
void txt_estilo_medidas(TxtEstilo e, int *c, int *p) { (void)e; if (c) *c = 20; if (p) *p = 500; }
TxtFamilia txt_fonte_interface(void) { return TXT_FAMILIA_INTER; }
int txt_largura(TxtEstilo e, const char *s) { (void)e; return s ? (int)strlen(s) * 8 : 0; }
TxtLinha txt_linha(TxtEstilo e, const char *s, int r, int g, int b, int a) {
  (void)e; (void)r; (void)g; (void)b;
  if (a != 255) g_txtBadAlpha++;
  TxtLinha l = {0}; l.w = s ? (int)strlen(s) * 8 : 0; l.h = 24; return l;
}
TxtLinha txt_linha_corta(TxtEstilo e, const char *s, int r, int g, int b, int a, float maxW) {
  TxtLinha l = txt_linha(e, s, r, g, b, a);
  if ((float)l.w > maxW) l.w = (int)maxW;
  return l;
}
TxtLinha txt_linha_corta_bruta(TxtEstilo e, const char *s, int r, int g, int b, int a, float maxW) {
  return txt_linha_corta(e, s, r, g, b, a, maxW);
}
TxtLinha txt_linha_bruta(TxtEstilo e, const char *s, int r, int g, int b, int a) {
  return txt_linha_corta(e, s, r, g, b, a, 4096.0f);
}
TxtEstilo txt_papel_vod(int corpo, int peso) { (void)corpo; (void)peso; return TXT_BODY; }
float txt_tracking(TxtEstilo e, const char *s, int r, int g, int b, float x, float y, float a, float tr) {
  (void)e; (void)r; (void)g; (void)b; (void)x; (void)y; (void)a; (void)tr;
  return s ? (float)strlen(s) * 8.0f : 0.0f;
}
void video_forcar_sdr(void) {}
int video_pode_forcar_sdr(void) { return 0; }
const char *video_url_atual(void) { return ""; }
void vtregenvio_resultado(int r, int t) { (void)r; (void)t; }
void vtui_estado_ponto(int estado, float x, float y, float a) { (void)estado; (void)x; (void)y; (void)a; }

static int has_vidro_sheet_rect(float x, float y, float w, float h) {
  for (int i = 0; i < g_nVidroRects; i++) {
    if (fabsf(g_vidroRects[i].x - x) < 1.5f && fabsf(g_vidroRects[i].y - y) < 1.5f &&
        fabsf(g_vidroRects[i].w - w) < 1.5f && fabsf(g_vidroRects[i].h - h) < 2.5f) {
      return 1;
    }
  }
  return 0;
}

static int has_sheet_rect(float x, float y, float w, float h, uint32_t tok) {
  float tr = (float)((tok >> 24) & 255u) / 255.0f;
  float tg = (float)((tok >> 16) & 255u) / 255.0f;
  float tb = (float)((tok >> 8) & 255u) / 255.0f;
  for (int i = 0; i < g_nRects; i++) {
    if (fabsf(g_rects[i].r.x - x) < 1.5f && fabsf(g_rects[i].r.y - y) < 1.5f &&
        fabsf(g_rects[i].r.w - w) < 1.5f && fabsf(g_rects[i].r.h - h) < 2.5f) {
      if (tok == 0u || (fabsf(g_rects[i].cr - tr) < 0.015f &&
                        fabsf(g_rects[i].cg - tg) < 0.015f &&
                        fabsf(g_rects[i].cb - tb) < 0.015f)) {
        return 1;
      }
    }
  }
  return 0;
}

static void test_l13_streams_m1d_e_weak_hooks(void) {
  Stream s[2];
  memset(s, 0, sizeof s);
  /* Item 0: naoVideo (.nfo) deve ser pulado pelo foco inicial em L-13! */
  snprintf(s[0].rotulo, sizeof s[0].rotulo, "Info");
  snprintf(s[0].arquivo, sizeof s[0].arquivo, "release.nfo");
  snprintf(s[0].provedor, sizeof s[0].provedor, "AddonA");
  snprintf(s[0].url, sizeof s[0].url, "http://fixture.invalid/release.nfo");
  s[0].naoVideo = 1;
  s[0].conferencia = FA_OK;

  /* Item 1: 1a opcao reproduzivel */
  snprintf(s[1].rotulo, sizeof s[1].rotulo, "Ruptura · S2:E4");
  snprintf(s[1].arquivo, sizeof s[1].arquivo, "Severance.S02E04.1080p.WEB-DL.mkv");
  snprintf(s[1].provedor, sizeof s[1].provedor, "Torrentio");
  snprintf(s[1].url, sizeof s[1].url, "http://fixture.invalid/webdl.mkv");
  s[1].altura = 1080; s[1].tamanhoMB = 1400; s[1].conferencia = FA_OK;

  stream_definir_alvo("tt11280740:2:4");
  stream_definir_lista(s, 2);

  /* Usa weak hooks (stream_folha_sala_h == NULL) */
  stream_folha_sala_h = NULL;
  stream_folha_sala_desenhar = NULL;
  g_vidro = 1;
  g_reduzido = 0;
  g_weakRetornoFocoCalls = 0;

  stream_folha_abrir();
  assert(modoSalaF10() == 1);
  assert(ordem[foco] >= 0 && lista[ordem[foco]].naoVideo == 0);

  /* M1d t=0 -> altura inicial 497 px; t=96 ms -> intermediario h = 497 + 504 * g */
  stream_folha_atualizar(0.016f, 1000u);
  stream_folha_atualizar(0.096f, 1096u);
  {
    double gMid = f10SurfM1d.last.g;
    float expectedH = (float)(497.0 + 504.0 * gMid);
    assert(gMid > 0.15 && gMid < 0.90);
    reset_logs();
    stream_folha_desenhar(1096u);
    assert(has_vidro_sheet_rect(1112.0f, 31.0f, 760.0f, expectedH));
    assert(!has_sheet_rect(1112.0f, 31.0f, 760.0f, expectedH, NV_C_GLASS_ISLAND));
    assert(g_clockCalls == 1);
  }

  /* Assentada (t=1360 ms): 1112,31 . 760x1001, bloco da sala visivel via weak hook, veu 45% Vidro */
  stream_folha_atualizar(0.264f, 1360u);
  reset_logs();
  stream_folha_desenhar(1360u);
  assert(has_vidro_sheet_rect(1112.0f, 31.0f, 760.0f, 1001.0f));
  assert(!has_sheet_rect(1112.0f, 31.0f, 760.0f, 1001.0f, NV_C_GLASS_ISLAND));
  assert(has_sheet_rect(0.0f, 0.0f, 1920.0f, 1080.0f, NV_C_VEU_PERGUNTA_VIDRO));
  assert(g_vidroFolhaCalls >= 1);
  assert(g_weakBlocoCalls == 1);
  assert(g_clockCalls == 1);
  assert(g_txtBadAlpha == 0);

  /* Modo Solido: NV_C_SOLID_SHEET_BG e 0 blur (gfx_vidro_folha == 0) */
  g_vidro = 0;
  reset_logs();
  stream_folha_desenhar(1376u);
  assert(g_vidroFolhaCalls == 0);
  assert(has_sheet_rect(1112.0f, 31.0f, 760.0f, 1001.0f, NV_C_SOLID_SHEET_BG));
  assert(g_weakBlocoCalls == 1);

  /* Voltar (NV_SCANCODE_BACK) inicia fechamento M1d e sinaliza retorno de foco a "Escolher fonte" */
  {
    SDL_Event ev;
    memset(&ev, 0, sizeof ev);
    ev.type = SDL_KEYDOWN;
    ev.key.keysym.sym = SDLK_UNKNOWN;
    ev.key.keysym.scancode = (SDL_Scancode)NV_SCANCODE_BACK;
    stream_folha_evento(&ev);
  }
  assert(aberta == 0);
  assert(g_weakRetornoFocoCalls == 1);
  assert(f10SurfM1d.active == 1 && f10SurfM1d.open == 0);
  stream_folha_atualizar(0.250f, 1626u);
  assert(f10SurfM1d.active == 0);

  /* Movimento reduzido (120 ms): alvo 1001 px desde o primeiro quadro */
  g_reduzido = 1;
  stream_folha_abrir();
  stream_folha_atualizar(0.016f, 2000u);
  stream_folha_atualizar(0.032f, 2032u);
  reset_logs();
  stream_folha_desenhar(2032u);
  assert(has_sheet_rect(1112.0f, 31.0f, 760.0f, 1001.0f, NV_C_SOLID_SHEET_BG));
  puts("PASS: test_l13_streams_m1d_e_weak_hooks");
}

int main(void) {
  test_f10_orientacao_vazia();
  test_l13_streams_m1d_e_weak_hooks();
  puts("ALL PASS: f10_sala_contratos (streams.c L-13 M1d)");
  return 0;
}
#endif
