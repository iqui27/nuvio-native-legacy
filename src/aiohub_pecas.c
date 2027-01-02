// Desenhos de aiohub_pecas.h, portados de docs/fluxos/hub-aiostreams (scripts/hub-peca.js e
// hub-assistente.js), nas mesmas posicoes. Cada um e pintado uma vez numa miniatura.
#include "aiohub_pecas.h"
#include "idioma.h"
#include "nv_tokens.h"
#include "tex_cache.h"
#include "text.h"
#include <SDL2/SDL.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define L  NV_C_TEXT_PRIMARY
#define K  NV_C_AJ_FOCO_TINTA
#define VE NV_C_PRESSURE_OK
#define AM NV_C_PRESSURE_WARN
#define VM NV_C_PRESSURE_CRIT
#define AZ NV_C_AJ_PECA_8FB8FF
#define LI NV_C_AJ_PECA_9B8CFF
#define MG NV_C_ACCENT
#define S1 NV_C_AJ_EMBLEMA_1
#define S2 NV_C_AJ_EMBLEMA_2
#define F2 NV_C_AJ_PECA_FUNDO_2

static float pxu = 1.0f;     // pixels do alvo por unidade do desenho
static int faltas;           // artes e linhas de texto que ainda nao chegaram

static unsigned al(unsigned c, float o) {
  float a = o < 0 ? 0 : o > 1 ? 1 : o;
  return (c & ~255u) | (unsigned)((float)(c & 255u) * a + 0.5f);
}
#define RGB4(c) GFX_TOK_RGB(c), (float)((c) & 255u) / 255.0f
static void ret(float x, float y, float w, float h, float r, unsigned c, float o) {
  c = al(c, o);
  if (w <= 0 || h <= 0 || !(c & 255u)) return;
  r = fminf(r, fminf(w, h) * 0.5f);
  gfx_cor((GfxRect){ x, y, w, h }, r / h, RGB4(c));
}
static void disco(float x, float y, float r, unsigned c, float o) { ret(x - r, y - r, 2 * r, 2 * r, r, c, o); }
static void grad(float x, float y, float w, float h, float r, int horiz, unsigned a, unsigned b, float p0, float p1) {
  if (w > 0 && h > 0) gfx_degrade((GfxRect){ x, y, w, h }, fminf(r, fminf(w, h) * 0.5f), horiz, 2, (const float[2]){ p0, p1 }, (const unsigned[2]){ a, b });
}
// Superficie opaca, com `alto` de branco por cima (0 = a chapa do fundo; 0,3 = a do foco).
static void chapa(float x, float y, float w, float h, float r, float alto) {
  grad(x, y, w, h, r, 0, S1, S2, 0, 1);
  if (alto > 0) grad(x, y, w, h, r, 0, al(L, alto), al(L, alto * 0.45f), 0, 1);
}
static void tingida(float x, float y, float w, float h, float r, unsigned c, float o) {
  grad(x, y, w, h, r, 0, S1, S2, 0, 1);
  grad(x, y, w, h, r, 0, al(c, 0.92f * o), al(c, 0.48f * o), 0, 1);
}
static void halo(float x, float y, float r, unsigned c, float o) {
  gfx_degrade_radial((GfxRect){ x - r, y - r, 2 * r, 2 * r }, .5f, .5f, .5f, .5f, 3,
                     (const float[3]){ 0, .45f, 1 }, (const unsigned[3]){ al(c, o), al(c, o * .35f), al(c, 0) });
}
static GLuint tex(const char *rel, float w, float *asp) {
  char p[1100];
  GLuint t;
  gfx_arte_caminho(rel, p, sizeof p);
  t = tex_obter_larg(p, w);
  if (!t && !tex_falhou(p)) faltas++;
  if (asp) *asp = tex_aspecto(p);
  return t;
}
static void icone(const char *n, float cx, float cy, float z, unsigned c, float o) {
  char rel[96];
  GLuint t;
  snprintf(rel, sizeof rel, "icones/aj_%s.png", n);
  if (!(t = tex(rel, z, NULL))) return;
  c = al(c, o);
  gfx_tex_aspect_atual = 0;
  gfx_rect((GfxRect){ cx - z * .5f, cy - z * .5f, z, z }, t, GFX_MARCA, 0, 0, 0, 0, RGB4(c));
}
static void arte(int n, float x, float y, float w, float h, float r, float o) {
  char rel[48];
  float asp;
  GLuint t;
  snprintf(rel, sizeof rel, "ajustes/%d.jpg", n);
  if ((t = tex(rel, w, &asp)) && asp > 0) gfx_arte_cover((GfxRect){ x, y, w, h }, t, asp, r, 0, o);
  else ret(x, y, w, h, r, L, .10f * o);
}
static void imagem(const char *rel, float x, float y, float w, float h, float o, int tingir) {   // inteira, centrada
  float asp;
  GLuint t = tex(rel, w, &asp);
  if (!t || asp <= 0) return;
  float lw = fminf(w, h * asp), lh = lw / asp;
  GfxRect r = { x + (w - lw) * .5f, y + (h - lh) * .5f, lw, lh };
  gfx_tex_aspect_atual = 0;
  if (tingir) gfx_rect(r, t, GFX_MARCA, 0, 0, 0, 0, GFX_TOK_RGB(L), o); else gfx_logo(r, t, o);
}
// A marca ocupa 0,376 do arquivo: `z` e o tamanho dela na tela, e a sobra transparente passa por fora.
static void logoAio(float cx, float cy, float z, float o) { z /= .376f; imagem("aiostreams/logo.png", cx - z * .5f, cy - z * .5f, z, z, o, 1); }

static TxtEstilo estilo(float px, int peso) {
  static const struct { short px, peso, e; } E[] = {
    { 16, 500, TXT_VOD_16M }, { 16, 700, TXT_VOD_16B }, { 18, 500, TXT_VOD_18M }, { 18, 600, TXT_VOD_18S }, { 18, 700, TXT_VOD_18B },
    { 20, 500, TXT_VOD_20M }, { 20, 600, TXT_VOD_20S }, { 21, 700, TXT_VOD_21B }, { 22, 500, TXT_VOD_22M }, { 22, 600, TXT_VOD_22S }, { 22, 700, TXT_VOD_22B },
    { 24, 700, TXT_VOD_24B }, { 26, 700, TXT_VOD_26B }, { 34, 700, TXT_VOD_34B }, { 38, 700, TXT_VOD_38B }, { 52, 700, TXT_VOD_52B }, { 68, 700, TXT_VOD_68B },
  };
  int m = 0;
  float melhor = 1e9f;
  for (int i = 0; i < (int)(sizeof E / sizeof *E); i++) {
    float d = fabsf(E[i].px - px) + fabsf((float)(E[i].peso - peso)) * .012f;
    if (d < melhor) { melhor = d; m = i; }
  }
  return (TxtEstilo)E[m].e;
}
// (x, y) = canto de cima da caixa de `w`; al 0 esquerda, 1 centro, 2 direita. Encolhe ate 3/4
// e so entao corta: a traducao passa do tamanho do portugues. Devolve a largura pintada.
static float texto(float x, float y, const char *s, float z, unsigned c, float o, int peso, float w, int ali) {
  if (!s || !s[0] || o <= 0) return 0;
  TxtEstilo e = estilo(z, peso);
  float lg = (float)txt_largura_familia(e, s, txt_fonte_interface());
  if (lg > w) e = estilo(z * fmaxf(.75f, w / lg), peso);
  TxtLinha l = txt_linha_corta_bruta(e, s, 255, 255, 255, 255, w);
  txt_desenhar_tom(l, ali == 0 ? x : ali == 1 ? x + (w - l.w) * .5f : x + w - l.w, y + z * .605f - l.h * .5f, GFX_TOK_RGB(c), o);
  return (float)l.w;
}
static void ligado(float x, float y, int on, float o) {   // interruptor pequeno
  ret(x, y, 36, 22, 11, on ? VE : L, on ? o : .2f * o);
  disco(on ? x + 25 : x + 11, y + 11, 8, on ? K : L, o);
}

// --- TRACOS: a cobertura sai da CPU, uma vez por pintura --------------------------------------
static float pts[2 * 220];
static int npts;
static void ponto(float x, float y) { if (npts < 220) { pts[npts * 2] = x; pts[npts++ * 2 + 1] = y; } }
static void bez(const float b[8], float t, float *x, float *y) {
  float u = 1 - t, a = u * u * u, c = 3 * u * u * t, d = 3 * u * t * t, e = t * t * t;
  *x = a * b[0] + c * b[2] + d * b[4] + e * b[6];
  *y = a * b[1] + c * b[3] + d * b[5] + e * b[7];
}
static GLuint rasteriza(unsigned c, float e, float o, GfxRect *r) {   // a textura e de quem chama
  float m = e * pxu * .5f, x0 = 1e9f, y0 = 1e9f, x1 = -1e9f, y1 = -1e9f;
  c = al(c, o);
  if (npts < 2 || !(c & 255u)) return 0;
  for (int i = 0; i < npts; i++) {
    x0 = fminf(x0, pts[i * 2]); x1 = fmaxf(x1, pts[i * 2]); y0 = fminf(y0, pts[i * 2 + 1]); y1 = fmaxf(y1, pts[i * 2 + 1]);
  }
  int ox = (int)floorf(x0 * pxu - m - 1), oy = (int)floorf(y0 * pxu - m - 1);
  int w = (int)ceilf(x1 * pxu + m + 1) - ox, h = (int)ceilf(y1 * pxu + m + 1) - oy;
  if (w <= 0 || h <= 0 || w > 2048 || h > 2048) return 0;
  unsigned char *px = calloc((size_t)w * (size_t)h, 4);
  if (!px) return 0;
  for (int i = 1; i < npts; i++) {
    float ax = pts[i * 2 - 2] * pxu - ox, ay = pts[i * 2 - 1] * pxu - oy, vx = pts[i * 2] * pxu - ox - ax, vy = pts[i * 2 + 1] * pxu - oy - ay, l2 = vx * vx + vy * vy;
    int xa = (int)fmaxf(0, fminf(ax, ax + vx) - m - 1), xb = (int)fminf((float)w - 1, fmaxf(ax, ax + vx) + m + 1);
    int ya = (int)fmaxf(0, fminf(ay, ay + vy) - m - 1), yb = (int)fminf((float)h - 1, fmaxf(ay, ay + vy) + m + 1);
    for (int y = ya; y <= yb; y++) for (int x = xa; x <= xb; x++) {
      float qx = (float)x + .5f - ax, qy = (float)y + .5f - ay, t = l2 > 0 ? (qx * vx + qy * vy) / l2 : 0;
      t = t < 0 ? 0 : t > 1 ? 1 : t;
      float dx = qx - vx * t, dy = qy - vy * t, k = m + .5f - sqrtf(dx * dx + dy * dy);
      unsigned char v = k >= 1 ? 255 : k <= 0 ? 0 : (unsigned char)(k * 255), *d = px + ((size_t)y * (size_t)w + (size_t)x) * 4 + 3;
      if (v > *d) *d = v;
    }
  }
  for (size_t i = 0; i < (size_t)w * (size_t)h; i++) {
    px[i * 4] = (unsigned char)(c >> 24); px[i * 4 + 1] = (unsigned char)(c >> 16); px[i * 4 + 2] = (unsigned char)(c >> 8);
    px[i * 4 + 3] = (unsigned char)((unsigned)px[i * 4 + 3] * (c & 255u) / 255u);
  }
  GLuint t = gfx_tex_rgba_criar(w, h, px);
  free(px);
  *r = (GfxRect){ ox / pxu, oy / pxu, w / pxu, h / pxu };
  return t;
}
static void estampa(GLuint t, GfxRect r, float o) {
  gfx_tex_aspect_atual = 0;
  gfx_rect(r, t, GFX_TEXTO, 0, 0, 0, 0, 1, 1, 1, o);
}
static void traco(unsigned c, float e, float o) {
  GfxRect r;
  GLuint t = rasteriza(c, e, o, &r);
  if (!t) return;
  estampa(t, r, 1);
  gfx_ambiente_descarregar();
  gfx_tex_rgba_destruir(t);
}
static void curva(const float b[8], unsigned c, float e, float o) {
  npts = 0;
  for (int i = 0; i <= 28; i++) { float x, y; bez(b, i / 28.0f, &x, &y); ponto(x, y); }
  traco(c, e, o);
}
static void reta(float x, float y, float X, float Y, unsigned c, float e, float o) { npts = 0; ponto(x, y); ponto(X, Y); traco(c, e, o); }
static void entre(float b[8], float x, float y, float X, float Y) {
  float m = (x + X) * .5f;
  memcpy(b, (const float[8]){ x, y, m, y, m, Y, X, Y }, 8 * sizeof *b);
}
static void gota(const float b[8], float t, unsigned c, float o) {
  for (int i = 0; i < 3; i++) {
    float x, y;
    bez(b, fmaxf(0, t - i * .05f), &x, &y);
    disco(x, y, 5 - i * 1.3f, i ? c : L, (i == 0 ? 1 : i == 1 ? .6f : .3f) * o);
  }
}
static void liga(float x, float y, float X, float Y, unsigned c, float e, float o, float g) {   // g > 0: com uma gota
  float b[8];
  entre(b, x, y, X, Y);
  curva(b, c, e, o);
  if (g > 0) gota(b, g, c, 1);
}

// --- OBJETOS ----------------------------------------------------------------------------------
static void tv(float x, float y, float w, float h, int a, float o) {
  ret(x - 7, y - 7, w + 14, h + 14, 17, S1, 1);
  ret(x, y, w, h, 11, F2, 1);
  if (a >= 0) arte(a, x, y, w, h, 11, o);
  ret(x + w * .36f, y + h + 17, w * .28f, 5, 2.5f, L, .22f);
}
static void fone(float x, float y, float w, float h, int a, float o) {
  ret(x, y, w, h, w * .2f, S1, 1);
  ret(x + 5, y + 5, w - 10, h - 10, w * .15f, F2, 1);
  if (a >= 0) arte(a, x + 5, y + 5, w - 10, h - 10, w * .15f, o);
}
static void selo(float x, float y, float r, const char *n, unsigned c) {
  disco(x, y, r + 5, F2, 1); disco(x, y, r, c, 1); icone(n, x, y, r * 1.15f, K, 1);
}
static void marca(const char *n, float cx, float cy, float z, float o) {
  static const struct { const char *n, *f; unsigned c; } M[] = {
    { "realdebrid", "realdebrid", 0 }, { "torbox", "torbox", 0 }, { "premiumize", "premiumize", 0 }, { "alldebrid", NULL, NV_C_AJ_MARCA_ALLDEBRID },
  };
  char chave[32] = "", s[3] = "", rel[64];
  unsigned c = 0;
  int k = 0, j = 0, novo = 1;
  for (const char *q = n; *q; q++) {
    int m = *q >= 'A' && *q <= 'Z', l = *q >= 'a' && *q <= 'z', d = *q >= '0' && *q <= '9';
    if (!m && !l && !d) { novo = 1; continue; }
    if (k < 31) chave[k++] = (char)(m ? *q + 32 : *q);
    if (j < 2 && (novo || m)) s[j++] = (char)(l ? *q - 32 : *q);
    novo = 0;
  }
  chave[k] = 0;
  for (int i = 0; i < (int)(sizeof M / sizeof *M); i++) if (!strcmp(chave, M[i].n)) {
    if (M[i].f) { snprintf(rel, sizeof rel, "ajustes/marcas/%s.png", M[i].f); imagem(rel, cx - z * .5f, cy - z * .5f, z, z, o, 0); return; }
    c = M[i].c;
  }
  if (c) ret(cx - z * .5f, cy - z * .5f, z, z, z * .24f, c, o); else ret(cx - z * .5f, cy - z * .5f, z, z, z * .24f, L, .14f * o);
  texto(cx - z * .5f, cy - z * .24f, s, z * .4f, c ? K : L, o, 700, z, 1);
}
// Uma fala por idioma: e a cena, escrita no idioma, e nao texto da interface. O AIOStreams
// grava o idioma pelo nome em ingles; as legendas, pelo codigo.
static const char *fala(const char *cod) {
  static const char *const F[][3] = {
    { "pt", "Precisamos voltar.", "Portuguese" }, { "en", "We have to go back.", "English" }, { "es", "Tenemos que volver.", "Spanish" }, { "fr", "Il faut y retourner.", "French" },
    { "it", "Dobbiamo tornare.", "Italian" }, { "de", "Wir müssen zurück.", "German" }, { "ja", "戻らないと。", "Japanese" }, { "ko", "돌아가야 해.", "Korean" }, { "zh", "我们得回去。", "Chinese" },
    { "ru", "Нам надо вернуться.", "Russian" }, { "ar", "يجب أن نعود.", "Arabic" }, { "nl", "We moeten terug.", "Dutch" }, { "pl", "Musimy wracać.", "Polish" }, { "hi", "हमें लौटना होगा।", "Hindi" },
    { "tr", "Geri dönmeliyiz.", "Turkish" }, { "sv", "Vi måste tillbaka.", "Swedish" }, { "ro", "Trebuie să ne întoarcem.", "Romanian" },
  };
  if (!cod) return NULL;
  for (int i = 0; i < (int)(sizeof F / sizeof *F); i++)
    if ((!SDL_strncasecmp(F[i][0], cod, 2) && (!cod[2] || cod[2] == '-' || cod[2] == '_')) || !SDL_strncasecmp(F[i][2], cod, strlen(F[i][2]))) return F[i][1];
  return NULL;
}
int hubpeca_fala(const char *cod) { return fala(cod) != NULL; }
static void dune(float x, float y, float w, float o) { imagem("ajustes/9.png", x, y, w, w * 74 / 480, o, 0); }

// --- AS CENAS ---------------------------------------------------------------------------------
static void pAddon(const HubPeca *p) {
  int off = p->est, n = p->n < 3 ? p->n : 3;
  float h = 84, g = 14, y0 = (HP_H - (float)n * h - (float)(n - 1) * g) * .5f;
  ret(0, 0, HP_W, HP_H, 0, F2, 1);   /* a arte se dissolve nesta cor: sem emenda na borda dela */
  arte(0, 0, 0, 470, HP_H, 0, off ? .16f : 1);
  gfx_degrade((GfxRect){ 0, 0, 472, HP_H }, 0, 1, 3, (const float[3]){ 0, .55f, .98f }, (const unsigned[3]){ al(F2, .1f), al(F2, .55f), F2 });
  grad(0, 0, HP_W, HP_H, 0, 0, al(F2, 0), al(F2, .85f), .5f, 1);
  if (!off) { dune(34, HP_H - 58, 164, 1); halo(326, 170, 150, p->cor, .34f); }
  for (int i = 0; i < n; i++) liga(388, 170, 452, y0 + (float)i * (h + g) + h * .5f, i || off ? L : p->cor, i ? 2.5f : 3, off ? .12f : i ? .28f : .95f, i || off ? 0 : .62f);
  tingida(266, 110, 120, 120, 32, p->cor, off ? .12f : 1);
  icone(p->icone, 326, 170, 62, L, off ? .38f : 1);
  for (int i = 0; i < n; i++) {
    float y = y0 + (float)i * (h + g);
    if (off || i) ret(452, y, 384, h, 20, L, off ? .04f : .055f); else chapa(452, y, 384, h, 20, .2f);
    marca(p->item[i].a, 496, y + h * .5f, 44, off ? .3f : i ? .8f : 1);
    texto(536, y + h * .5f - 13, p->item[i].a, 22, L, off ? .3f : i ? .82f : 1, 600, 230, 0);
    if (!off && !i) { disco(796, y + h * .5f, 20, L, 1); icone("play", 797, y + h * .5f, 18, K, 1); }
  }
}
static void pGrade(const HubPeca *p) {
  const unsigned PAL[6] = { NV_C_ADDON_TEAL, NV_C_ADDON_PURPLE, NV_C_ADDON_TERRACOTA, NV_C_ADDON_GREEN, NV_C_ADDON_INDIGO, NV_C_ADDON_SLATE };
  int total = (int)p->num, busca = p->t2[0] != 0, colunas = 16, aceso = 0;
  float pa = 48, z = 40, y0 = busca ? 42 : 34;
  if (total <= 16) { colunas = 8; pa = 96; z = 80; } else if (total <= 36) { colunas = 12; pa = 64; z = 53; }   // poucos: fichas maiores
  while (total > colunas * 4) { colunas += 4; pa = 768.0f / colunas; z = pa * .83f; }
  for (int i = 0; i < total && i < 256; i++) aceso += (p->mapa[i >> 3] >> (i & 7)) & 1;
  for (int i = 0; i < total && i < 256; i++) {
    int on = (p->mapa[i >> 3] >> (i & 7)) & 1;
    float x = 52 + (float)(i % colunas) * pa, y = y0 + (float)(i / colunas) * pa;
    unsigned c = PAL[(i * 7 + i / colunas * 3) % 6];
    if (on && !p->est && aceso < total) { halo(x + z * .5f, y + z * .5f, z * 1.1f, AZ, .3f); tingida(x, y, z, z, z * .27f, AZ, 1); if (p->icone[0]) icone(p->icone, x + z * .5f, y + z * .5f, z * .55f, K, 1); }
    else tingida(x, y, z, z, z * .27f, c, on ? .8f : .16f);
  }
  if (busca) {
    halo(436, 138, 250, K, .9f);
    chapa(236, 88, 400, 96, 48, .16f);
    icone("search", 290, 136, 34, L, 1);
    float w = texto(326, 114, p->t2, 34, L, 1, 600, 270, 0);
    ret(330 + w, 114, 3, 44, 1.5f, MG, 1);
    texto(136, 262, p->t1, 24, L, .86f, 600, 600, 1);
  } else if (p->est) { icone("loader-circle", 68, 274, 30, L, .9f); texto(98, 258, p->t1, 26, L, 1, 600, 600, 0); }
  else { char n[16]; snprintf(n, sizeof n, "%d", aceso); float w = texto(52, 236, n, 56, L, 1, 700, 160, 0); texto(68 + w, 262, p->t1, 24, L, .66f, 500, 600, 0); }
}
static void pRecursos(const HubPeca *p) {
  static const int ORD[5] = { 1, 0, 3, 2, 4 };                 // como aparecem na pagina do titulo
  static const float ALTO[5] = { 168, 92, 256, 196, 290 };     // onde cada recurso entra na TV
  int f = p->foco, n = f == 4 ? 5 : 4;
  float v[5], x = 40, y = 22, w = 500, h = 281, pa = n > 4 ? 60 : 70;
  for (int i = 0; i < 5; i++) v[i] = p->item[i].on ? 1 : f == i ? .42f : .1f;
  halo(290, 150, 330, f >= 0 && f < 4 ? MG : L, .1f);
  tv(x, y, w, h, 0, .95f);
  grad(x - 1, y - 1, w + 2, h + 2, 12, 1, al(F2, .85f), al(F2, 0), 0, .9f);
  grad(x - 1, y - 1, w + 2, h + 2, 12, 0, al(F2, 0), al(F2, .95f), .35f, 1);
  dune(62, 46, 190, v[1]);
  for (int i = 0; i < 3; i++) ret(62, 90 + (float)i * 16, i == 0 ? 210 : i == 1 ? 184 : 140, 7, 3.5f, L, v[1] * .72f);
  ret(62, 148, 128, 40, 20, L, v[0]);
  icone("play", 88, 168, 17, v[0] > .4f ? K : L, v[0] > .4f ? 1 : .2f);
  ret(104, 164, 60, 8, 4, K, p->item[0].on ? .75f : .3f);
  texto(262, 180, fala("pt"), 21, L, p->item[3].on ? 1 : f == 3 ? .5f : .14f, 600, 270, 1);
  for (int i = 0; i < 6; i++) {
    static const int A[6] = { 1, 2, 3, 4, 5, 8 };
    if (p->item[2].on || f == 2) arte(A[i], 62 + (float)i * 78, 218, 68, 76, 9, p->item[2].on ? 1 : .45f); else ret(62 + (float)i * 78, 218, 68, 76, 9, L, .07f);
  }
  for (int k = 0; k < n; k++) {
    int i = ORD[k], sel = f == i, on = p->item[i].on, tem = p->item[i].v > 0;
    float Y = 170 - (float)(n - 1) * pa * .5f + (float)k * pa;
    if (tem) { liga(552, ALTO[i], 586, Y, sel ? MG : L, sel ? 3 : 2, sel ? 1 : on ? .4f : .14f, 0); disco(590, Y, sel ? 7 : 5, sel ? MG : L, sel ? 1 : on ? .7f : .22f); }
    else icone("ban", 588, Y, 24, sel ? AM : L, sel ? 1 : .3f);
    texto(614, Y - 25, p->item[i].a, 22, L, sel ? 1 : on ? .82f : .42f, sel ? 700 : 600, 240, 0);
    texto(614, Y + 3, p->item[i].b, 18, tem || !sel ? L : AM, sel ? .85f : on ? .55f : .34f, 500, 240, 0);
  }
}
static void pIdiomas(const HubPeca *p) {
  if (p->est) {   // um idioma, e a reserva se faltar
    halo(150, 170, 260, NV_C_AJ_PECA_F0905A, .26f);
    arte(1, 56, 30, 186, 280, 16, 1);
    for (int i = 0; i < p->n && i < 2; i++) {
      float y = i ? 196 : 44, h = i ? 68 : 84;
      const char *s = fala(p->item[i].a);
      char o[8];
      snprintf(o, sizeof o, "%dº", i + 1);
      texto(290, y, o, 20, i ? L : MG, i ? .6f : 1, 700, 40, 0);
      texto(324, y, p->item[i].b, 20, L, i ? .6f : .85f, 600, 490, 0);
      if (i) ret(290, y + 34, 526, h, h * .5f, L, .055f); else chapa(290, y + 34, 526, h, h * .5f, .2f);
      icone("captions", i ? 338 : 338, y + 34 + h * .5f, i ? 26 : 30, L, i ? .5f : 1);
      texto(370, y + 34 + h * .5f - (i ? 15 : 21), s ? s : p->item[i].b, i ? 25 : 34, L, i ? .6f : 1, i ? 600 : 700, 420, 0);
    }
    return;
  }
  static const int AR[5] = { 0, 6, 8, 7, 12 };
  for (int i = 0; i < 5; i++) {
    float x = 38 + (float)i * 162, w = 148;
    if (i < p->n) {
      const char *s = fala(p->item[i].a);
      char o[8];
      snprintf(o, sizeof o, "%dº", i + 1);
      arte(AR[i], x, 28, w, 214, 18, 1);
      grad(x, 28, w, 214, 18, 0, al(F2, 0), al(F2, .94f), .3f, 1);
      if (s) txt_bloco_centro_bruto(estilo(18, 700), s, 255, 255, 255, x + 10, 180, w - 20, 25, 1, 2);
      texto(x, 256, p->item[i].b, 20, L, 1, 600, w, 1);
      texto(x, 284, o, 18, L, .55f, 500, w, 1);
    } else {
      chapa(x, 28, w, 214, 18, i == p->n ? .06f : 0);
      icone(i == p->n ? "plus" : "captions", x + w * .5f, 135, i == p->n ? 40 : 30, L, i == p->n ? .85f : .14f);
    }
  }
}
static void pNntp(const HubPeca *p) {
  int de = p->foco > 2 && p->foco < p->n ? p->foco - 2 : 0;
  halo(172, 150, 240, p->n ? AZ : L, .12f);
  tv(44, 80, 256, 144, 0, p->n ? 1 : .16f);
  if (p->n) grad(44, 80, 256, 144, 11, 0, al(F2, 0), al(F2, .8f), .4f, 1);
  texto(44, 264, i18n("Esta TV"), 20, L, p->n ? .86f : .5f, 600, 256, 1);
  for (int i = 0; i < 3; i++) {
    int k = de + i, tem = k < p->n, f = tem && p->foco == k, rem = f && p->est, pri = tem && !k;
    float y = 24 + (float)i * 100, x = rem ? 444 : 414;
    const HubPecaItem *a = &p->item[tem ? k : 0];
    liga(312, 152, x - 10, y + 46, pri ? AZ : L, pri ? 3 : 2.5f, rem ? .12f : pri ? 1 : tem ? .26f : .1f, pri ? .4f : 0);
    if (rem) tingida(x, y, 414, 92, 20, VM, .4f); else if (tem) chapa(x, y, 414, 92, 20, f ? .22f : 0); else ret(x, y, 414, 92, 20, L, i ? .035f : .07f);
    if (!tem) { icone(i ? "server" : "plus", x + 46, y + 46, i ? 28 : 32, L, i ? .16f : .9f); texto(x + 84, y + 34, i18n(i ? "Reserva" : "Principal"), 22, L, i ? .24f : .9f, 600, 250, 0); continue; }
    char o[8];
    snprintf(o, sizeof o, "%dº", k + 1);
    texto(x + 20, y + 35, o, 18, L, f ? .9f : .5f, 600, 40, 0);
    texto(x + 60, y + 20, a->a, 22, L, f ? 1 : .86f, 600, 208, 0);
    texto(x + 60, y + 50, a->b, 18, L, f ? .82f : .55f, 500, 200, 0);
    if (rem) { icone("trash-2", x + 372, y + 46, 28, VM, 1); continue; }
    texto(x + 262, y + 34, a->c, 20, L, f ? 1 : .72f, 600, 88, 2);
    disco(x + 372, y + 46, 13, a->cor, .18f); disco(x + 372, y + 46, 7, a->cor, 1);
  }
}
static void pFailover(const HubPeca *p) {
  float x0 = 100, w = 672;
  char s[24];
  halo(698, 110, 230, VE, .16f);
  tv(56, 28, 284, 160, 0, .3f); disco(198, 108, 34, K, .6f); icone("timer-off", 198, 108, 34, AM, 1);
  texto(56, 214, i18n("Fonte 1"), 20, L, .9f, 600, 120, 0); texto(156, 214, i18n("Sem resposta"), 20, AM, 1, 500, 184, 2);
  tv(532, 28, 284, 160, 0, 1); disco(674, 108, 30, L, 1); icone("play", 676, 108, 26, K, 1);
  texto(532, 214, i18n("Fonte 2"), 20, L, 1, 600, 120, 0); texto(632, 214, i18n("Tocando"), 20, VE, 1, 500, 184, 2);
  snprintf(s, sizeof s, p->num == floorf(p->num) ? "%.0f s" : "%.1f s", p->num);
  texto(350, 62, s, 46, L, 1, 700, 172, 1);
  texto(350, 156, i18n("de espera"), 18, L, .62f, 500, 172, 1);
  reta(376, 132, 496, 132, AM, 3, 1);
  npts = 0; ponto(484, 120); ponto(496, 132); ponto(484, 144); traco(AM, 3, 1);
  for (int i = 0; i < 13; i++) ret(x0 + w * i / 12 - 1, 298, 2, i % 3 ? 7 : 13, 1, L, i % 3 ? .18f : .4f);
  ret(x0, 274, w, 12, 6, L, .1f);
  grad(x0, 274, fmaxf(12, w * p->frac), 12, 6, 1, al(AM, .4f), AM, 0, 1);
  disco(x0 + w * p->frac, 280, 15, L, 1);
  texto(36, 267, "1 s", 20, L, .6f, 500, 50, 0); texto(786, 267, "60 s", 20, L, .6f, 500, 70, 0);
}
static void pProxy(const HubPeca *p) {
  int n = p->n < 3 ? p->n : 3;
  halo(440, 156, 250, LI, .2f);
  tv(48, 84, 232, 130, 0, 1);
  texto(48, 252, i18n("Esta TV"), 20, L, .86f, 600, 232, 1);
  liga(292, 150, 372, 150, LI, 3, .9f, .6f);
  for (int i = 0; i < n; i++) {
    float pa = n > 2 ? 100 : 132, y = 150 + ((float)i - (float)(n - 1) * .5f) * pa;
    liga(508, 150, 604, y, LI, 3, .75f, i ? .45f : .75f);
    chapa(616, y - 44, 216, 88, 22, .06f);
    marca(p->item[i].a, 660, y, 44, 1);
    texto(694, y - 13, p->item[i].a, 20, L, .95f, 600, 128, 0);
  }
  tingida(376, 86, 128, 128, 36, LI, .75f); icone("shield-check", 440, 150, 66, L, 1);
  texto(330, 238, p->t1, 24, L, 1, 700, 220, 1);
  if (p->est) { selo(500, 90, 20, "lock", AM); texto(310, 272, i18n("Obrigatório"), 18, AM, 1, 500, 260, 1); }
}
static void pSaude(const HubPeca *p) {
  int n = p->n, de = 0, vis = n < 8 ? n : 8;
  float mx = 1, b = 264, h0 = 196, pa = fminf(130, 784.0f / (float)(vis ? vis : 1));
  if (p->foco >= vis) de = p->foco - vis + 1;
  for (int i = 0; i < n; i++) mx = fmaxf(mx, p->item[i].v);
  float x0 = (HP_W - (float)vis * pa) * .5f + pa * .5f;
  texto(44, 22, p->t1, 20, L, .62f, 500, 500, 0);
  for (int k = 0; k < vis; k++) {
    const HubPecaItem *a = &p->item[de + k];
    float x = x0 + (float)k * pa, h = a->v > 0 ? fmaxf(26, a->v / mx * (h0 - 30)) : 0;
    int f = p->foco == de + k, ap = p->foco >= 0 && !f;
    unsigned c = a->on == 1 ? AM : a->on == 2 ? VM : VE;
    if (f) halo(x, 170, 120, c, .2f);
    if (a->on == 1 || a->on == 2) tingida(x - 24, b - h0, 48, h0, 16, c, .35f); else ret(x - 24, b - h0, 48, h0, 16, L, .055f);
    if (h > 0) grad(x - 24, b - h, 48, h, 16, 0, al(c, ap ? .65f : 1), al(c, ap ? .28f : .45f), 0, 1);
    float yi = h > 0 ? b - 22 : b - h0 * .5f;   // no pe da barra: no meio ele cobria o numero
    if (a->on == 2) icone("x", x, yi, 30, L, 1); else if (a->on == 1) icone("triangle-alert", x, yi, 26, L, 1);
    if (h > 0) { char s[16]; snprintf(s, sizeof s, "%.0f", a->v); texto(x - 48, b - h - 30, s, 20, L, ap ? .8f : 1, 600, 96, 1); }
    texto(x - pa * .5f + 3, b + 18, a->a, 18, L, f ? 1 : a->on == 3 ? .42f : ap ? .6f : .86f, f ? 700 : 500, pa - 6, 1);
  }
}
static void pEspera(const HubPeca *p) {
  float cx = 236, cy = 170;
  char s[16];
  int n = (int)p->num;
  halo(cx, cy, 230, AM, .16f);
  for (int i = 0; i < 60; i++) {
    float a = -1.5707963f + (float)i * .10471976f, r1 = i < n ? 104 : 110, c = cosf(a), z = sinf(a);
    reta(cx + r1 * c, cy + r1 * z, cx + 130 * c, cy + 130 * z, i < n ? AM : L, i < n ? 5 : 3.5f, i < n ? .45f + .55f * (float)i / (float)(n > 1 ? n : 1) : .16f);
  }
  snprintf(s, sizeof s, "%d s", n);
  texto(cx - 90, cy - 36, s, 62, L, 1, 700, 180, 1);
  texto(432, 104, p->t1, 22, L, .66f, 500, 400, 0);
  texto(432, 136, p->t2, 56, L, 1, 700, 400, 0);
}
static void pTemplate(const HubPeca *p) {
  int n = p->n < 4 ? p->n : 4;
  if (!p->est) halo(690, 170, 240, VE, .12f);
  texto(56, 30, p->t1, 22, L, .66f, 600, 300, 0);
  texto(536, 30, p->t2, 22, L, 1, 700, 300, 0);
  for (int i = 0; i < 4; i++) {
    float y = 108 + (float)i * 62;
    int tem = i < n;
    ret(28, y - 27, 308, 54, 16, L, tem ? .055f : .025f);
    if (tem) texto(56, y - 13, p->item[i].a, 21, L, .8f, 600, 252, 0);
    if (p->est) { ret(528, y - 27, 308, 54, 16, L, .03f); continue; }
    if (!tem) { ret(528, y - 27, 308, 54, 16, L, .025f); continue; }
    liga(344, y, 516, y, VE, 3.5f, .95f, .3f + (float)i * .18f);
    chapa(528, y - 27, 308, 54, 16, .14f);
    icone("check", 558, y, 22, VE, 1);
    texto(584, y - 13, p->item[i].a, 21, L, 1, 700, 236, 0);
  }
  if (p->est) { halo(682, 186, 190, K, .85f); tingida(644, 130, 76, 76, 38, AM, .3f); icone("lock", 682, 168, 34, AM, 1); }
}
static void pRascunho(const HubPeca *p) {
  int ok = p->est, n = ok ? 1 : p->num < 1 ? 1 : p->num > 4 ? 4 : (int)p->num;
  unsigned c = ok ? VE : LI;
  float o = ok ? 1 : .26f;
  char s[16];
  halo(424, 150, 230, c, .2f);
  for (int i = n - 1; i >= 0; i--) chapa(48 + (float)i * 13, 86 - (float)i * 13, 186 - (float)i * 26, 140, 24, ok ? .02f : .26f - (float)i * .06f);
  snprintf(s, sizeof s, "%.0f", p->num);
  texto(48, 102, s, 64, L, ok ? .5f : 1, 700, 186, 1);
  texto(56, 180, i18n("Rascunho"), 20, L, ok ? .5f : .84f, 500, 170, 1);
  liga(246, 150, 346, 150, ok ? VE : L, 3, ok ? 1 : .3f, ok ? .6f : 0);
  chapa(356, 82, 136, 136, 38, .06f);
  logoAio(424, 150, 62, 1);
  if (ok) selo(486, 88, 21, "check", VE);
  texto(324, 232, i18n("Instância"), 20, L, ok ? 1 : .84f, 600, 200, 1);
  liga(502, 150, 600, 86, ok ? VE : L, 3, ok ? .9f : .16f, ok ? .7f : 0);
  liga(502, 150, 614, 216, ok ? VE : L, 3, ok ? .9f : .16f, ok ? .4f : 0);
  tv(614, 30, 204, 115, 0, o); fone(628, 194, 64, 116, 1, o);
  ret(714, 206, 112, 84, 12, S1, 1); ret(719, 211, 102, 74, 8, F2, 1); arte(8, 719, 211, 102, 74, 8, o);
}
static void pFechado(const HubPeca *p) {
  static const struct { const char *ic, *n; unsigned c; } A[4] = {
    { "layers", "Torrentio", NV_C_ADDON_TEAL }, { "aperture", "Comet", NV_C_ADDON_PURPLE }, { "cloud", "Easynews++", NV_C_ADDON_INDIGO }, { "key", "Real-Debrid", NV_C_ADDON_GREEN },
  };
  float x = 470;
  if (p->est) {
    ret(x, 40, 402, 56, 28, L, .07f); icone("search", x + 32, 68, 22, L, .5f);
    for (int i = 0; i < 4; i++) arte(2 + i, x + (float)i * 120, 114, 108, 162, 12, .38f);
  } else for (int i = 0; i < 4; i++) {
    float y = 36 + (float)i * 64;
    tingida(x, y, 52, 52, 15, A[i].c, .5f); icone(A[i].ic, x + 26, y + 26, 26, L, .6f);
    texto(x + 70, y + 13, A[i].n, 21, L, .42f, 600, 200, 0); ret(x + 300, y + 18, 44, 18, 9, L, .09f);
  }
  gfx_degrade((GfxRect){ 0, 0, HP_W, HP_H }, 0, 1, 3, (const float[3]){ 0, .5f, 1 }, (const unsigned[3]){ al(F2, 0), al(F2, .75f), al(F2, .8f) });
  halo(236, 160, 280, AM, .14f);
  chapa(48, 40, 374, 232, 26, .16f);
  disco(94, 88, 24, AM, 1); icone("key", 94, 88, 24, K, 1);
  texto(132, 73, i18n("UUID e senha"), 25, L, 1, 700, 270, 0);
  for (int i = 0; i < 2; i++) {
    float y = 132 + (float)i * 62;
    ret(72, y, 326, 50, 14, K, .42f);
    texto(90, y + 14, i ? i18n("Senha") : "UUID", 18, L, .6f, 500, 92, 0);
    for (int j = 0; j < (i ? 8 : 12); j++) disco(188 + (float)j * 16, y + 25, 4, L, .72f);
  }
  selo(734, 156, 30, "lock", AM);
  texto(x, 290, p->t1, 20, L, .8f, 600, 364, 1); texto(48, 290, i18n("Pelo celular"), 20, L, .66f, 500, 374, 1);
}
static void pCache(const HubPeca *p) {
  int s = (int)p->num, n = (int)p->num2, t = s + n, r = 7;
  float k = t > 270 ? 270.0f / (float)t : 1, pa = 20, d = 7;
  int ps = s && k < 1 ? (int)fmaxf(1, (float)s * k) : s, pn = n && k < 1 ? (int)fmaxf(1, (float)n * k) : n;
  if (t < 60) { r = 4; pa = 34; d = 12; }                       // poucas fontes: pontos maiores
  float c2 = ceilf((float)pn / (float)r), x2 = fminf(HP_W - 52 - c2 * pa + pa * .5f, 640);
  halo(300, 110, 360, VE, .12f);
  for (int i = 0; i < ps; i++) { int c = i / r, l = i % r; disco(62 + (float)c * pa, 46 + (float)l * pa, d, VE, .62f + .38f * sinf((float)c * .42f + (float)l * .7f)); }
  for (int i = 0; i < pn; i++) disco(x2 + (float)(i / r) * pa, 46 + (float)(i % r) * pa, d, L, .17f);
  char b[16];
  icone("zap", 72, 240, 34, VE, 1);
  snprintf(b, sizeof b, "%d", s); texto(102, 208, b, 54, L, 1, 700, 200, 0); texto(54, 278, i18n("começam na hora"), 21, L, .8f, 500, 320, 0);
  x2 = 640;
  icone("cloud-off", x2 + 4, 240, 32, L, .5f);
  snprintf(b, sizeof b, "%d", n); texto(x2 + 34, 208, b, 54, L, .6f, 700, 150, 0); texto(x2 - 10, 278, i18n("precisam baixar"), 21, L, .6f, 500, 220, 0);
}
static void pFiltro(const HubPeca *p) {
  int n = p->n < 5 ? p->n : 5;
  float y0 = 170 - (float)(n - 1) * 32;
  for (int i = 0; i < n; i++) {
    float y = y0 + (float)i * 64;
    int c = p->item[i].on, fora = !c && p->est;
    if (i < n - 1) ret(44, y + 32, 492, 1.5f, .7f, L, .09f);
    icone(c ? "zap" : "cloud-off", 62, y, 24, c ? VE : L, c ? 1 : fora ? .3f : .6f);
    float w = texto(92, y - 14, p->item[i].a, 23, L, fora ? .34f : 1, fora ? 500 : 600, 380, 0);
    if (fora) { ret(92, y - 1, w, 2.5f, 1.2f, L, .4f); icone("eye-off", 514, y, 24, L, .5f); }
    else { disco(514, y, 14, VE, 1); icone("check", 514, y, 18, K, 1); }
  }
  halo(706, 150, 190, VE, .14f);
  tv(596, 82, 232, 130, 0, 1); disco(712, 147, 24, L, 1); icone("play", 714, 147, 21, K, 1);
  texto(596, 248, i18n("Esta TV"), 21, L, 1, 600, 232, 1);
  if (p->est) texto(580, 276, i18n("só o que está em cache"), 19, L, .62f, 500, 264, 1);
}
static void pCatalogos(const HubPeca *p) {
  static const int AR[4][5] = { { 0, 8, 12, 3, 2 }, { 6, 7, 4, 6, 7 }, { 5, 3, 1, 2, 4 }, { 12, 0, 5, 8, 3 } };
  int de = p->foco > 2 && p->n > 4 ? (p->foco - 2 < p->n - 4 ? p->foco - 2 : p->n - 4) : 0;
  for (int k = 0; k < 4 && de + k < p->n; k++) {
    int i = de + k, f = p->foco == i, on = p->item[i].on;
    float y = 16 + (float)k * 79;
    char o[16];
    snprintf(o, sizeof o, "%.0f", p->item[i].v);
    if (f) chapa(18, y - 5, 836, 81, 18, .14f);
    texto(40, y + 23, o, 20, L, f ? 1 : .45f, 600, 34, 0);
    texto(78, y + 22, p->item[i].a, 21, L, f ? 1 : on ? .86f : .4f, f ? 700 : 600, 214, 0);
    for (int j = 0; j < 5; j++) {
      float x = 304 + (float)j * 126, w = fminf(116, HP_W - x);
      if (on) arte(AR[i % 4][j], x, y, w, 70, 11, 1 - (float)j * .06f); else ret(x, y, w, 70, 11, L, .055f);
    }
    if (!on) { disco(577, y + 35, 24, K, .55f); icone("eye-off", 577, y + 35, 24, L, .95f); }
  }
  grad(700, 0, HP_W - 700, HP_H, 0, 1, al(F2, 0), al(F2, .9f), 0, 1);
}
static void pHistorico(const HubPeca *p) {
  int n = p->n;
  float pa = n > 1 ? fminf(80, 726.0f / (float)(n - 1)) : 0, x0 = (HP_W - (float)(n - 1) * pa) * .5f;
  texto(56, 34, i18n("Histórico"), 22, L, .7f, 500, 400, 0);
  ret(x0, 169, (float)(n - 1) * pa, 3, 1.5f, L, .12f);
  for (int i = 0; i < n; i++) {
    int cod = (int)p->item[i].v, bom = cod >= 200 && cod < 400, u = i == n - 1;
    float x = x0 + (float)i * pa;
    unsigned c = cod == 429 ? AM : VM;
    char s[16];
    snprintf(s, sizeof s, "%d", cod);
    if (bom) {
      if (u) halo(x, 170, 110, VE, .26f);
      disco(x, 170, u ? 27 : 20, F2, 1); disco(x, 170, u ? 25 : 17, VE, u ? 1 : .38f); icone("check", x, 170, u ? 28 : 20, u ? K : VE, 1);
    } else {
      halo(x, 170, 80, c, .26f); tingida(x - 25, 120, 50, 100, 25, c, .5f); icone(cod == 429 ? "pause" : "x", x, 170, 24, L, 1);
    }
    if (u || !bom) texto(x - 40, 232, s, 20, bom ? VE : c, 1, 700, 80, 1);
  }
  texto(416, 284, p->t1, 18, L, .8f, 600, 400, 2);
}
static void pLeitura(const HubPeca *p) {
  int n = p->n < 3 ? p->n : 3;
  halo(676, 170, 260, MG, .15f);
  tv(48, 48, 372, 210, 0, .35f);
  ret(72, 74, 324, 158, 16, S2, .95f);
  for (int i = 0; i < n; i++) {
    float y = 88 + (float)i * 52;
    if (i < n - 1) ret(90, y + 36, 288, 1.5f, .7f, L, .09f);
    texto(90, y, p->item[i].a, 19, L, .72f, 500, 176, 0); texto(270, y, p->item[i].b, 19, L, .5f, 500, 108, 2);
  }
  selo(414, 54, 22, "lock", AM);
  texto(48, 290, i18n("Somente leitura"), 20, L, .7f, 600, 372, 1);
  liga(438, 170, 562, 170, MG, 3, .9f, .7f);
  fone(580, 16, 192, 308, -1, 0);
  for (int i = 0; i < n; i++) {
    float y = 44 + (float)i * 62;
    ret(596, y, 160, 50, 13, L, .08f); texto(606, y + 14, p->item[i].a, 16, L, .95f, 600, 100, 0); ligado(713, y + 14, p->item[i].on, 1);
  }
  ret(596, 262, 160, 40, 20, L, 1); texto(604, 272, i18n("Aplicar"), 16, K, 1, 700, 144, 1);
}
static void pLegenda(const HubPeca *p) {
  arte(0, 0, 0, HP_W, HP_H, 0, 1);
  gfx_degrade((GfxRect){ 0, 0, HP_W, HP_H }, 0, 1, 4, (const float[4]){ 0, .45f, .72f, 1 }, (const unsigned[4]){ al(K, .05f), al(K, .3f), al(K, .88f), al(K, .94f) });
  grad(0, 0, HP_W, HP_H, 0, 0, al(K, 0), al(K, .72f), .5f, 1);
  if (p->n) { const char *s = fala(p->item[0].a); texto(24, 258, s ? s : p->item[0].b, 36, L, 1, 700, 500, 1); }
  for (int i = 0; i < p->n && i < 2; i++) {
    float y = 50 + (float)i * 126;
    char o[8];
    snprintf(o, sizeof o, "%dº", i + 1);
    if (i) ret(548, y, 296, 108, 22, L, .07f); else chapa(548, y, 296, 108, 22, .16f);
    texto(570, y + 20, o, 20, i ? L : MG, i ? .6f : 1, 700, 40, 0);
    texto(610, y + 18, p->item[i].b, 23, L, i ? .72f : 1, 700, 222, 0);
    texto(610, y + 54, i18n(i ? "Se a primeira faltar" : "Procurada antes"), 19, L, i ? .6f : .86f, 500, 222, 0);
  }
}
static void pTamanho(const HubPeca *p) {
  float x0 = 52, w = 768, m = p->frac * 1.6f;
  int n = p->n < 4 ? p->n : 4;
  for (int i = 0; i < n; i++) m = fmaxf(m, p->item[i].v * 1.08f);
  float xl = x0 + p->frac / m * w;
  grad(xl, 0, HP_W - xl, HP_H, 0, 1, al(AM, .13f), al(AM, .02f), 0, 1);
  for (int i = 0; i < n; i++) {
    float v = p->item[i].v, y = 74 + (float)i * 64;
    int f = v > p->frac;
    char s[24];
    snprintf(s, sizeof s, v < 10 && v != floorf(v) ? "%.1f GB" : "%.0f GB", v);
    texto(x0, y - 2, p->item[i].a, 20, L, f ? 1 : .72f, f ? 700 : 500, xl - x0 - 160, 0);
    ret(x0, y + 28, w, 16, 8, L, .05f);
    grad(x0, y + 28, fmaxf(16, w * fminf(v, p->frac) / m), 16, 8, 1, al(f ? AM : VE, .4f), f ? AM : VE, 0, 1);
    if (f) ret(xl, y + 28, (v - p->frac) / m * w, 16, 8, AM, .42f);
    texto(f ? x0 + v / m * w - 130 : xl - 150, y - 3, s, 21, f ? AM : L, f ? 1 : .9f, 700, 130, 2);
  }
  ret(xl - 1.5f, 58, 3, 262, 1.5f, MG, 1);
  float lw = 300, lx = fminf(fmaxf(xl - lw * .5f, 20), HP_W - lw - 20);
  ret(lx, 20, lw, 40, 20, MG, 1); texto(lx + 12, 28, p->t1, 18, L, 1, 700, lw - 24, 1);
}
static void pTitulo(const HubPeca *p) {
  static const struct { const char *ic, *n; unsigned c; } D[3] = { { "play", "Mostrada", VE }, { "eye-off", "Escondida", AM }, { "x", "Falhou", VM } };
  chapa(44, 30, 190, 280, 18, .06f);
  halo(139, 120, 120, AZ, .2f);
  icone("clapperboard", 139, 130, 54, L, .5f);
  texto(56, 226, p->t1, 22, L, 1, 700, 166, 1);
  int ep = (int)p->num;
  if (ep) for (int i = 0; i < 6; i++) {
    float x = 272 + (float)i * 100;
    char s[16];
    snprintf(s, sizeof s, "E%d", i + 1);
    if (i == 2) { ret(x, 62, 88, 70, 16, L, 1); texto(x, 83, s, 23, K, 1, 700, 88, 1); }
    else { ret(x, 66, 88, 62, 14, L, .11f - (float)i * .015f); texto(x, 84, s, 20, L, .72f - (float)i * .1f, 600, 88, 1); }
  } else { ret(416, 62, 200, 70, 16, L, 1); texto(426, 83, i18n("Filme"), 23, K, 1, 700, 180, 1); }
  for (int i = 0; i < 3; i++) {
    float x = 330 + (float)i * 186, b[8] = { 516, 142, 516, 186, x, 160, x, 210 };
    curva(b, D[i].c, 3, .75f);
    tingida(x - 27, 209, 54, 54, 27, D[i].c, .5f); icone(D[i].ic, x, 236, 26, L, 1);
    texto(x - 88, 276, i18n(D[i].n), 20, L, .92f, 600, 176, 1);
  }
}
static void pFalha(const HubPeca *p) {
  halo(650, 150, 240, VM, .14f);
  tv(56, 76, 264, 148, 0, .22f);
  texto(56, 262, i18n("Esta TV"), 21, L, .82f, 600, 264, 1);
  for (int i = 0; i < 3; i++) {
    float x = 388 + (float)i * 62;
    ret(i ? x - 42 : 338, 149, i ? 22 : 30, 3, 1.5f, L, .2f);
    disco(x, 150, 18, VM, .2f + .15f * (float)i); icone("x", x, 150, 20, VM, .5f + .25f * (float)i);
  }
  ret(540, 149, 34, 3, 1.5f, L, .1f);
  chapa(586, 82, 136, 136, 38, 0); logoAio(654, 150, 62, .36f);
  texto(544, 240, i18n("Instância"), 21, L, .6f, 600, 220, 1);
  if (p->t1[0]) { tingida(570, 272, 168, 40, 20, VM, .45f); texto(576, 281, p->t1, 20, L, 1, 700, 156, 1); }
}

// --- O ASSISTENTE -----------------------------------------------------------------------------
enum { AS_COMECAR, AS_INSTANCIA, AS_CELULAR, AS_LINK, AS_PRONTO };
static const struct { float x, y; const char *ic; unsigned c; } FT[6] = {
  { 84, 58, "layers", NV_C_ADDON_TEAL }, { 214, 112, "aperture", NV_C_ADDON_PURPLE }, { 56, 190, "layout-grid", NV_C_ADDON_TERRACOTA },
  { 186, 244, "=realdebrid", 0 }, { 84, 322, "cloud", NV_C_ADDON_INDIGO }, { 214, 376, "=torbox", 0 },
};
static void asFonte(int i, float b[8]) { entre(b, FT[i].x + 44, FT[i].y, 418, 216 + ((float)i - 2.5f) * 13); }
static const float AS_SAIDA[8] = { 582, 216, 612, 216, 652, 216, 682, 216 }, AS_FONE[8] = { 500, 384, 500, 350, 500, 330, 500, 298 };
static unsigned asCor(int i) { return FT[i].c ? FT[i].c : VE; }
// Partes que a textura deixa de fora enquanto se mexem (HubPeca.mapa[0]).
enum { SEM_FONTES = 1, SEM_CELULAR = 2, SEM_CORTE = 4 };
static const float AMX = 500, AMY = 216, ATV[4] = { 692, 132, 300, 169 };
static void asPlaca(int i, int acesa) {
  float x = FT[i].x, y = FT[i].y;
  if (acesa) halo(x, y, fminf(74, fminf(x, y + 16)), asCor(i), .22f);
  if (FT[i].c) tingida(x - 38, y - 38, 76, 76, 22, FT[i].c, acesa ? 1 : .5f); else chapa(x - 38, y - 38, 76, 76, 22, acesa ? .1f : 0);
  if (FT[i].ic[0] == '=') { char rel[64]; snprintf(rel, sizeof rel, "ajustes/marcas/%s.png", FT[i].ic + 1); imagem(rel, x - 21, y - 21, 42, 42, acesa ? 1 : .42f, 0); }
  else icone(FT[i].ic, x, y, 38, L, acesa ? 1 : .5f);
}
static void asCelular(void) {
  ret(AMX - 40, 390, 80, 128, 18, S1, 1); ret(AMX - 34, 396, 68, 116, 13, F2, 1);
  for (int i = 0; i < 4; i++) { ret(AMX - 24, 412 + (float)i * 22, 24, 6, 3, L, .55f); ret(AMX + 6, 409 + (float)i * 22, 20, 12, 6, L, .22f); }
  texto(AMX + 56, 440, i18n("Seu celular"), 20, L, 1, 600, 200, 0);
}
static void asCorte(float k) {   // o elo partido; k = tamanho
  disco(631, AMY, 23 * k, S1, 1); disco(631, AMY, 23 * k, AM, .3f); icone("unlink", 631, AMY, fmaxf(1, 23 * k), AM, 1);
}
static void asTela(float o) {
  float x = ATV[0], y = ATV[1], w = ATV[2], h = ATV[3];
  arte(0, x, y, w, h, 13, o);
  grad(x, y, w, h, 13, 0, al(F2, 0), al(F2, .9f * o), .35f, 1);
  ret(x + 18, y + 118, 104, 34, 17, L, o); icone("play", x + 42, y + 135, 15, K, o); ret(x + 58, y + 132, 44, 6, 3, K, .75f * o);
}
static void pAssistente(const HubPeca *p) {
  int s = p->foco, cheio = s == AS_PRONTO, erro = s == AS_LINK && p->est, sem = p->mapa[0];
  float mx = AMX, my = AMY, tx = ATV[0], ty = ATV[1], tw = ATV[2], th = ATV[3], b[8];
  // O alcance da luz cabe na caixa: a cena se dissolve no fundo sem degrau.
  halo(mx, my, 214, cheio ? VE : erro ? AM : LI, cheio ? .3f : .24f);
  if (!(sem & SEM_FONTES)) {
    for (int i = 0; i < 6; i++) { asFonte(i, b); curva(b, cheio ? asCor(i) : L, cheio ? 2.5f : 2, cheio ? .8f : .11f); }
    for (int i = 0; i < 6; i++) asPlaca(i, cheio);
  }
  if (erro) {
    reta(582, my, 604, my, L, 2.5f, .3f); reta(660, my, 682, my, L, 2.5f, .3f);
    if (!(sem & SEM_CORTE)) asCorte(1);
  } else curva(AS_SAIDA, L, cheio ? 3 : 2, cheio ? .8f : .13f);
  chapa(mx - 78, my - 78, 156, 156, 44, .08f);
  logoAio(mx, my, 74, 1);
  if (s == AS_INSTANCIA) { disco(mx + 62, my - 62, 15, F2, 1); disco(mx + 62, my - 62, 9, VE, 1); }
  if (cheio) selo(mx + 62, my - 62, 23, "check", VE);
  ret(tx - 8, ty - 8, tw + 16, th + 16, 20, S1, 1);
  ret(tx + tw * .5f - 46, ty + th + 20, 92, 5, 2.5f, L, .22f);
  grad(tx, ty, tw, th, 13, 0, S2, F2, 0, 1);
  if (cheio) asTela(1); else icone(erro ? "link-2-off" : "tv", tx + tw * .5f, ty + th * .5f, 44, L, .2f);
  texto(tx, ty + th + 42, i18n("Esta TV"), 20, L, cheio ? 1 : .6f, 600, tw, 1);
  if (s == AS_CELULAR && !(sem & SEM_CELULAR)) { curva(AS_FONE, MG, 2.5f, .7f); asCelular(); }
}

static void (*const CENA[])(const HubPeca *) = {
  NULL, pAddon, pGrade, pRecursos, pIdiomas, pNntp, pFailover, pProxy, pSaude, pEspera, pTemplate, pRascunho, pFechado, pCache,
  pFiltro, pCatalogos, pHistorico, pLeitura, pLegenda, pTamanho, pTitulo, pFalha, pAssistente,
};

// --- GUARDA -----------------------------------------------------------------------------------
// Quatro vagas: a peca do inspetor, a que sai, e os dois passos do assistente na troca.
typedef struct { GfxMini m; unsigned long long chave; unsigned ctx; int faltas, semTexto; Uint32 uso, pintou; } Vaga;
static Vaga vagas[4];
static unsigned long long chaveDe(const HubPeca *p) {
  unsigned long long h = 14695981039346656037ULL;
  const unsigned char *b = (const unsigned char *)p;
  const char *l = i18n("Esta TV");   // o idioma da interface muda o desenho
  for (size_t i = 0; i < sizeof *p; i++) h = (h ^ b[i]) * 1099511628211ULL;
  while (*l) h = (h ^ (unsigned char)*l++) * 1099511628211ULL;
  return h;
}
void hubpeca_desenhar(const HubPeca *p, GfxRect r, float a) {
  static Uint32 conta;
  if (!p || p->tipo <= HP_NADA || p->tipo > HP_ASSISTENTE || a <= .002f || gfx_mini_ativo()) return;
  int as = p->tipo == HP_ASSISTENTE;
  float w = as ? HP_AS_W : HP_W, h = as ? HP_AS_H : HP_H, esc = gfx_px_por_unidade() * r.w / w;
  if (esc <= 0) esc = 1;
  int pw = (int)ceilf(w * esc), ph = (int)ceilf(h * esc);
  unsigned long long k = chaveDe(p);
  Uint32 agora = SDL_GetTicks();
  Vaga *v = NULL;
  for (int i = 0; i < 4 && !v; i++) if (vagas[i].m.fbo && vagas[i].chave == k && vagas[i].m.w == pw && vagas[i].ctx == gfx_ctx_geracao()) v = &vagas[i];
  int novo = !v;
  if (novo) { v = &vagas[0]; for (int i = 1; i < 4; i++) if (vagas[i].uso < v->uso) v = &vagas[i]; }
  v->uso = ++conta;
  if (novo && v->ctx != gfx_ctx_geracao()) memset(&v->m, 0, sizeof v->m);   // o contexto morreu com as texturas dele
  // Texto novo entra poucas linhas por quadro (txt_pendentes): falta dele repinta no quadro
  // seguinte. Arte vem do disco: espera um pouco entre as tentativas.
  if (novo || v->semTexto || (v->faltas && agora - v->pintou > 120u)) {
    if (!gfx_mini_alvo(&v->m, pw, ph)) return;
    GLfloat limpa[4];
    float g = gfx_opacidade_grupo, asp = gfx_tex_aspect_atual;
    glGetFloatv(GL_COLOR_CLEAR_VALUE, limpa);
    int tp = txt_pendentes;
    gfx_opacidade_grupo = 1; pxu = esc; faltas = 0;
    gfx_foco_area_limpar();   // a area e da tela; aqui as coordenadas sao da cena, e ela tingiria o texto
    gfx_mini_comecar(&v->m, 0, 0, esc);
    if (!as) grad(0, 0, w, h, 0, 0, NV_C_AJ_PECA_FUNDO_1, F2, 0, 1);
    CENA[p->tipo](p);
    gfx_mini_terminar();
    glClearColor(limpa[0], limpa[1], limpa[2], limpa[3]);
    gfx_opacidade_grupo = g; gfx_tex_aspect_atual = asp;
    v->chave = k; v->ctx = gfx_ctx_geracao(); v->faltas = faltas; v->semTexto = txt_pendentes != tp; v->pintou = agora;
  }
  gfx_mini_desenhar(&v->m, r, as ? 0 : 22 * r.w / w, a);
}
// --- O ASSISTENTE VIVO (MV-11) ----------------------------------------------------------------
// Parado, a cena e uma textura e as gotas por cima. Na troca de passo so o que e dele se mexe;
// as linhas acesas sao texturas, abertas da fonte para a marca por recorte.
static struct { GLuint t; GfxRect r; } fio[7];
static unsigned fioCtx;
static float fioPx;
static void fiosLiberar(void) {
  for (int i = 0; i < 7; i++) if (fio[i].t && fioCtx == gfx_ctx_geracao()) gfx_tex_rgba_destruir(fio[i].t);
  memset(fio, 0, sizeof fio);
}
static void fiosAprontar(void) {
  if (fioCtx != gfx_ctx_geracao() || fioPx != pxu) { fiosLiberar(); fioCtx = gfx_ctx_geracao(); fioPx = pxu; }
  for (int i = 0; i < 7; i++) if (!fio[i].t) {   // uma por quadro: a troca nao engasga
    float b[8];
    if (i < 6) asFonte(i, b); else memcpy(b, AS_SAIDA, sizeof b);
    npts = 0;
    for (int k = 0; k <= 28; k++) { float x, y; bez(b, (float)k / 28, &x, &y); ponto(x, y); }
    fio[i].t = i < 6 ? rasteriza(asCor(i), 2.5f, .8f, &fio[i].r) : rasteriza(L, 3, .8f, &fio[i].r);
    return;
  }
}
static float mola(float t, float w, float z) {   // de 0 a 1, forma fechada das molas de motion_nuvio.h
  if (t <= 0) return 0;
  if (z >= .999f) return 1 - (1 + w * t) * expf(-w * t);
  float q = w * sqrtf(1 - z * z), a = z * w;
  return 1 - expf(-a * t) * (cosf(q * t) + a / q * sinf(q * t));
}
static float lim(float v) { return v < 0 ? 0 : v > 1 ? 1 : v; }
static void onda(float r, float e, float o) {
  if (o > .003f) gfx_anel((GfxRect){ AMX - r, AMY - r, 2 * r, 2 * r }, .5f, e, GFX_TOK_RGB(L), o);
}
void hubpeca_assistente(const HubPeca *antes, const HubPeca *p, GfxRect r, float t, float tl, float tp, int red, float a) {
  const float g = gfx_opacidade_grupo, kx = r.w / HP_AS_W, fim = 2.4f;
  int s = p->foco, abre = !antes->tipo, pronto = s == AS_PRONTO, erro = s == AS_LINK && p->est;
  HubPeca q = *p, v = *antes;
  q.t1[0] = v.t1[0] = 0;   // a legenda e viva: mover o foco nao repinta a cena
  if (a <= .002f) return;
  if (red) t = tl = 99;
  float mist = lim(t / .32f), idade = tp < 0 ? 0 : tp > 19 ? 19 : tp;   // 19 s sem tecla: congela
  mist = mist * mist * (3 - 2 * mist);
  if (t < fim) {
    if (abre) q.mapa[0] |= SEM_FONTES;
    else if (pronto) { q = v; q.foco = AS_COMECAR; q.est = 0; }
    else if (s == AS_CELULAR) q.mapa[0] |= SEM_CELULAR;
    else if (erro) q.mapa[0] |= SEM_CORTE;
  }
  if (!abre && mist < 1) hubpeca_desenhar(&v, r, a * (1 - mist));
  hubpeca_desenhar(&q, r, a * mist);
  // Coordenadas da cena daqui em diante.
  GfxTransforma tr = gfx_transforma_ler();
  gfx_transformar_sobre(0, 0, kx, r.x, r.y);
  pxu = gfx_px_por_unidade() * kx;
  gfx_opacidade_grupo = g * a;
  {
    GfxRecorteAnt c = gfx_recorte_dentro(0, -40, 682, HP_AS_H + 40);   // a onda para antes da TV (o recorte segue a transformacao)
    for (int i = 0; i < 3; i++) {
      float k = red ? (float)(i + 1) / 3 : fmodf(idade * .16f + (float)i / 3, 1);
      onda(96 + 150 * k, 1.5f, (erro ? .08f : .15f) * sinf(3.1416f * k) * mist);
    }
    if (!red && tl < .9f) { float k = tl / .9f, e = 1 - k; onda(84 + 190 * (1 - e * e * e), 2.5f * e + .5f, .5f * e * e); }
    gfx_recorte_voltar(c);
  }
  if (t < fim && abre) for (int i = 0; i < 6; i++) {
    float n = mola(t - .3f - (float)i * .07f, 22, .72f);
    if (n <= .01f) continue;
    GfxTransforma aqui = gfx_transforma_ler();
    gfx_transformar_sobre(FT[i].x, FT[i].y, n, 0, 0);
    gfx_opacidade_grupo = g * a * lim(n);
    asPlaca(i, 0);
    gfx_transforma_por(aqui);
  }
  gfx_opacidade_grupo = g * a;
  if (pronto || s == AS_LINK || s == AS_CELULAR) fiosAprontar();
  if (t < fim && pronto) {
    float fecha = lim((t - 2.0f) / .3f);   // a cena inteira, ja pintada, assume sem salto
    for (int i = 0; i < 6; i++) {
      float x = lim(mola(t - .25f - (float)i * .09f, 15, 1));
      if (x <= .01f || !fio[i].t) continue;
      GfxRect f = fio[i].r;
      GfxRecorteAnt c = gfx_recorte_dentro(f.x, f.y, f.w * x, f.h);
      estampa(fio[i].t, f, 1);
      gfx_recorte_voltar(c);
    }
    for (int i = 0; i < 6; i++) {   // por cima das linhas: a de uma passa atras da outra
      float x = lim(mola(t - .25f - (float)i * .09f, 15, 1));
      asPlaca(i, 0);
      gfx_opacidade_grupo = g * a * x; asPlaca(i, 1); gfx_opacidade_grupo = g * a;
    }
    float x = lim(mola(t - .85f, 15, 1)), k = mola(t - .85f, 18, .55f), tela = lim(mola(t - 1.1f, 6, 1) * 1.6f);
    if (x > .01f && fio[6].t) {
      GfxRect f = fio[6].r;
      GfxRecorteAnt c = gfx_recorte_dentro(f.x, f.y, f.w * x, f.h);
      estampa(fio[6].t, f, 1);
      gfx_recorte_voltar(c);
    }
    if (k > .02f) {
      GfxTransforma aqui = gfx_transforma_ler();
      gfx_transformar_sobre(AMX + 62, AMY - 62, k, 0, 0);
      selo(AMX + 62, AMY - 62, 23, "check", VE);
      gfx_transforma_por(aqui);
    }
    if (tela > .01f) asTela(tela);
    if (t > 1.7f) {   // pinta antes de aparecer
      gfx_transforma_por(tr); gfx_opacidade_grupo = g;
      q = *p; q.t1[0] = 0;
      hubpeca_desenhar(&q, r, a * fmaxf(.004f, fecha));
      gfx_transformar_sobre(0, 0, kx, r.x, r.y); gfx_opacidade_grupo = g * a;
    }
  }
  if (t < fim && !abre && s == AS_CELULAR) {
    float y = mola(t, 22, .72f);
    ret(AMX - 1.25f, 384 - 86 * lim(y), 2.5f, 86 * lim(y), 1.2f, MG, .7f);
    GfxTransforma aqui = gfx_transforma_ler();
    gfx_transformar_sobre(0, 0, 1, 0, 46 * (1 - y));
    gfx_opacidade_grupo = g * a * lim(y); asCelular(); gfx_opacidade_grupo = g * a;
    gfx_transforma_por(aqui);
  }
  if (t < fim && !abre && erro) asCorte(fmaxf(.02f, mola(t - .1f, 18, .55f)));
  // O fluxo corre so no que ja esta aceso.
  if (s == AS_CELULAR && t > .5f) gota(AS_FONE, red ? .7f : fmodf(idade * .55f, 1), MG, 1);
  if (pronto) {
    for (int i = 0; i < 6; i++) if (t > .7f + (float)i * .09f) { 
      float b[8], k = red ? .35f + (float)(i % 3) * .2f : fmodf(idade * .34f + (float)i * .29f, 1), x, y;
      int sob = 0;
      asFonte(i, b); bez(b, k, &x, &y);
      for (int j = 0; j < 6; j++) sob |= j != i && fabsf(x - FT[j].x) < 46 && fabsf(y - FT[j].y) < 46;   // a linha passa atras da placa
      if (!sob) gota(b, k, asCor(i), 1);
    }
    if (t > 1.2f) gota(AS_SAIDA, red ? .5f : fmodf(idade * .7f, 1), VE, 1);
  }
  if (p->t1[0] && s != AS_CELULAR) texto(AMX - 180, AMY + 106 + 12 * (1 - lim(mola(tl, 15, 1))), p->t1, 20, erro ? AM : L, (erro ? 1 : .86f) * lim(mola(tl - .04f, 15, 1)), 600, 360, 1);
  gfx_transforma_por(tr);
  gfx_opacidade_grupo = g;
}
// --- A BASE PARADA ------------------------------------------------------------------------------
static struct { GLuint t; int w, h, vistos; unsigned chave, ctx; } base;
static int baseServe(int vp[4]) {
  glGetIntegerv(GL_VIEWPORT, vp);
  if (base.ctx != gfx_ctx_geracao()) { memset(&base, 0, sizeof base); base.ctx = gfx_ctx_geracao(); }
  return gfx_opacidade_grupo >= .999f && !gfx_transformado() && !gfx_mini_ativo() && !gfx_snap_ativo() && vp[2] >= 16 && vp[2] <= 2560 && vp[3] <= 1440;
}
int hubpeca_base_usar(unsigned chave) {
  int vp[4];
  if (!baseServe(vp) || !base.t || base.chave != chave || base.w != vp[2] || base.h != vp[3]) return 0;
  if (++base.vistos == 90) return 0;   // uma vez mais, com a luz do fundo ja assentada
  glDisable(GL_BLEND);
  gfx_tex_aspect_atual = 0;
  gfx_rect((GfxRect){ 0, 0, 1920, 1080 }, base.t, GFX_COPIA, 0, 0, 1, 0, 1, 1, 1, 1);
  glEnable(GL_BLEND);
  return 1;
}
void hubpeca_base_guardar(unsigned chave) {
  int vp[4];
  if (!baseServe(vp)) return;
  if (chave != base.chave) { base.chave = chave; base.vistos = 0; base.w = 0; return; }   // so no segundo quadro igual
  gfx_ambiente_descarregar();
  if (!base.t) glGenTextures(1, &base.t);
  glBindTexture(GL_TEXTURE_2D, base.t);
  if (base.w != vp[2] || base.h != vp[3]) {
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, vp[2], vp[3], 0, GL_RGB, GL_UNSIGNED_BYTE, NULL);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    base.w = vp[2]; base.h = vp[3];
  }
  glCopyTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, vp[0], vp[1], vp[2], vp[3]);
  gfx_tex_esquecer(0);
}

void hubpeca_liberar(void) {
  if (base.t && base.ctx == gfx_ctx_geracao()) { gfx_tex_esquecer(base.t); glDeleteTextures(1, &base.t); }
  memset(&base, 0, sizeof base);
  fiosLiberar();
  for (int i = 0; i < 4; i++) { if (vagas[i].ctx == gfx_ctx_geracao()) gfx_mini_liberar(&vagas[i].m); memset(&vagas[i], 0, sizeof vagas[i]); }
}
