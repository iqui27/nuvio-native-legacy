// Shared TV renderer, offline: actual stage, safe source line, honest buffer.
#include "abrecine.h"
#include "catalogo.h"
#include "streams.h"
#include "video.h"
#include "gfx.h"
#include "text.h"
#include "dvtela.h"
#include "layout.h"
#include "plracao.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>
static AbreCine cine = { .viva = 1, .veu = 1, .foco = 1, .desde = 1000 };
static int esperaInternet;
static int esperandoFonte, tentativaN, tentativaM, reduz, addonLigado;
static int fundoOp = 2;   // #508: 0 off, 1 sharp + veil (the default, A3), 2 blurred
static char linhaEp[192] = "S01E03 · The Head";
static Stream fonte;
static VideoStats stats;
static char linhas[16][300];
static int n, blur, logo, fills, arte, logoFills, veus, aneis, brancos;
static float fill, arcoInicio;
static int dolby, linhasDv, marcasDv;
static float marcaY, linhaY;
float plrui_apoio(float al) { return al; }
void plrui_sombra_texto(float x, float y, float w, float h, float a) { (void)x; (void)y; (void)w; (void)h; (void)a; }
int dvtela_visivel(void) { return dolby; }
int dvtela_variante(void) { return DVT_VAR_CINEMA; }
void dvtela_abertura_marca(int canto, float x, float topo, float a) {
  if (dolby && a > 0) { marcasDv++; marcaY = topo; }
}
float dvtela_abertura_linha(int canto, float x, float y, float a) {
  assert(dolby && a > 0);
  linhasDv++; linhaY = y;
  return 0;
}
static GfxModo arteModo;
static GfxRect rLogo, rVeu, rAnel, rArco, rBranco;
// A3: what the title page leaves for the morph (player.c, player_morph_de).
static GfxRect morphLogo, morphPlay, morphTrilho;
static float morphPct, morphCor[3];
static Uint32 morphEm;
float gfx_tex_aspect_atual;
int ajustes_animacoes_reduzidas(void) { return reduz; }
int player_carregando(void) { return 1; }
int ajustes_abertura_addon(void) { return addonLigado; }
int ajustes_abertura_fundo(void) { return fundoOp; }
static int estiloOp;   // 0 Centro (A3), 1 Canto (B3)
int ajustes_abertura_estilo(void) { return estiloOp; }
static int logoPronto;
static void corFocoPlayer(float *r, float *g, float *b) { *r = .8f; *g = .5f; *b = .2f; }
int corviva_logo_acento(float *r, float *g, float *b) {
  if (!logoPronto) return 0;
  *r = .1f; *g = .6f; *b = .9f; return 1;
}
const char *i18n(const char *s) { return s; }
const Stream *stream_item(int idx) { (void)idx; return &fonte; }
int stream_atual(void) { return 0; }
void video_estatisticas(VideoStats *s) { *s = stats; }
const char *artehero_url(const CatItem *c) { return c->backdrop; }
// This renderer fixture supplies local artwork; ownership/copying uses the
// real detail and player modules in player_loading_artwork.sh.
static int cinemaPoster;
static const char *cinemaArteObter(const CatItem *c) { return artehero_url(c); }
const char *artehero_logo_sessao(const CatItem *c) { return c->logo; }
GLuint tex_obter_hero(const char *s) { return *s ? 1 : 0; }
GLuint tex_obter_larg(const char *s, float w) { (void)w; return *s ? 1 : 0; }
GLuint tex_obter_larg_qualquer(const char *s, float w) { (void)w; return *s ? 2 : 0; }
float tex_aspecto(const char *s) { (void)s; return 2; }
int tex_marca_escura(const char *s) { (void)s; return 0; }
GLuint gfx_desfocado(GLuint t, const char *s) { (void)s; blur++; return t; }
void gfx_rect(GfxRect r, GLuint t, GfxModo m, float f, float px, float py, float rad,
              float cr, float cg, float cb, float ca) {
  if (t == 2) { logo++; rLogo = r; }
  if (t == 1 && r.w > 1900.0f) { arte++; arteModo = m; }
  if (!t && m == GFX_VEU_BAIXO) { veus++; rVeu = r; }
}
float gfx_escala_txt(void) { return 1.0f; }
float gfx_escala_txt_entrar(void) { return 1.0f; }
void gfx_escala_sair(float a) { (void)a; }
void gfx_cor(GfxRect r, float rad, float cr, float cg, float cb, float ca) {
  if (rad == .5f && cr == 1 && cg == 1 && cb == 1 && ca > 0) { brancos++; rBranco = r; }
}
void gfx_degrade(GfxRect r, float raio, int horizontal, int paradas, const float *pos, const unsigned *cor) {
  assert(!horizontal && paradas == 3 && pos[0] == 0 && pos[1] == .45f && pos[2] == 1);
  assert(!cor[0] && cor[1] <= cor[2] && cor[2] <= 217u);
  veus++; rVeu = r;
}
void gfx_anel(GfxRect r, float rad, float esp, float cr, float cg, float cb, float ca) { aneis++; rAnel = r; }
void gfx_arco(GfxRect r, float esp, float ini, float frac, float cr, float cg, float cb, float ca) {
  rArco = r;
  if (cr == GFX_TOK_R(NV_C_GLASS_FG) && cg == GFX_TOK_G(NV_C_GLASS_FG) && cb == GFX_TOK_B(NV_C_GLASS_FG))
    fills++;
  else if (cr == .1f && cg == .6f && cb == .9f) logoFills++;
  else assert(0 && "cor inesperada no anel de abertura");
  fill = frac; arcoInicio = ini;
}
TxtLinha txt_linha(TxtEstilo es, const char *s, int r, int g, int b, int a) {
  assert(n < 16); snprintf(linhas[n++], sizeof linhas[0], "%s", s);
  return (TxtLinha){ .w = (int)strlen(s) * 12, .h = 24 };
}
TxtLinha txt_linha_corta(TxtEstilo es, const char *s, int r, int g, int b, int a, float w) {
  return txt_linha(es, s, r, g, b, a);
}
void txt_desenhar_alpha(TxtLinha l, float x, float y, float a) {}
static int malhas;
int gfx_veu_pronto(void) { return 1; }
int gfx_veu_malha(GfxRect r, const GfxVeuVert *v, int qtd, int modo,
                  const float cor[3], float linha, float a) {
  assert(v && qtd > 0 && a > 0);
  malhas++;
  return 1;
}
#include "render.c"
static int tem(const char *s) {
  for (int i = 0; i < n; i++) if (strstr(linhas[i], s)) return 1;
  return 0;
}
static void quadro(CatItem *c) {
  n = blur = logo = fills = logoFills = arte = 0; fill = 0;
  desenharCinema(2600, c, 0);
  assert(blur == 1);
  assert(tem("S01E03"));
  // The bar says "loading": no stage text, no percent, with the toggle on or off.
  assert(!tem("Abrindo fonte") && !tem("Carregando") && !tem("%"));
  assert(addonLigado ? tem("AIOStreams") : !tem("AIOStreams"));
  assert(!tem("RAW") && !tem("secret") && !tem("http"));
}
int main(void) {
  CatItem c = {0};
  snprintf(c.backdrop, sizeof c.backdrop, "local-backdrop");
  snprintf(c.logo, sizeof c.logo, "local-logo");
  snprintf(c.titulo, sizeof c.titulo, "Fallout");
  snprintf(fonte.provedor, sizeof fonte.provedor, "AIOStreams");
  snprintf(fonte.rotulo, sizeof fonte.rotulo, "RAW.FILE\nhttps://example.invalid/?secret=1");
  snprintf(fonte.url, sizeof fonte.url, "https://example.invalid/?secret=2");
  video_stats_vazio(&stats);
  for (addonLigado = 0; addonLigado <= 1; addonLigado++) {
    reduz = 0; stats = (VideoStats){0}; video_stats_vazio(&stats);
    tentativaN = tentativaM = 0;
    esperandoFonte = 1;
    quadro(&c); assert(logo == 1 && fills == 1 && fabsf(fill - .25f) < .01f);
    esperandoFonte = 0;
    quadro(&c);
    stats.bufferPct = 0; reduz = 1;
    quadro(&c); assert(fills == 0);
    stats.bufferPct = 100;
    quadro(&c); assert(fills == 1 && fabsf(fill - 1) < .01f);
    stats.bufferPct = 37;
    quadro(&c); assert(fills == 1 && fabsf(fill - .37f) < .01f);
    esperandoFonte = 1; reduz = 1;
    quadro(&c);
    assert(fills == 1 && fill == .25f && arcoInicio == ABRECINE_ANEL_REDUZ_DEG / 360.0f);
    reduz = 0;
    esperandoFonte = 0; stats.bufferPct = -1;
    stats.bufferSeg = 5; stats.bufferAlvoSeg = 20;
    quadro(&c);
    stats.bufferPct = 101;
    quadro(&c);
    tentativaN = 2; tentativaM = 3;
    c.logo[0] = 0;
    n = logo = 0; desenharCinema(2600, &c, 0);
    assert(logo == 0 && tem("Fallout") && tem("Fonte 2 de 3") == addonLigado);
    snprintf(fonte.provedor, sizeof fonte.provedor, "AIOStreams\n4K\r\t");
    n = 0; desenharCinema(2600, &c, 0);
    assert(!tem("\n") && !tem("\r") && !tem("\t"));
    snprintf(fonte.provedor, sizeof fonte.provedor, "AIOStreams");
    snprintf(c.logo, sizeof c.logo, "local-logo");
  }
  // Demorou: a frase calma; com a internet fora, a causa.
  n = 0; desenharCinema(20000, &c, 0);
  assert(tem("Só mais um instante") && !tem("Conexão caiu"));
  esperaInternet = 1; n = 0; desenharCinema(20100, &c, 0); esperaInternet = 0;
  assert(tem("Conexão caiu, reconectando") && !tem("Só mais um instante"));
  // Original loading bar: The bar takes the logo colour (as the Immersive style), not the focus accent.
  // The Fluxo 11 ring instead uses the same ink with or without a logo palette.
  logoPronto = 1; esperandoFonte = 0; stats.bufferPct = 50; fills = logoFills = 0;
  desenharCinema(2600, &c, 0);
  assert(logoFills == 0 && fills == 1 && fabsf(fill - .5f) < .01f);
  stats.bufferPct = -1; reduz = 0; fills = logoFills = 0;
  desenharCinema(2000, &c, 0);   // the indeterminate sweep also keeps the foreground ink
  assert(logoFills == 0 && fills == 1 && fill == .25f && arcoInicio > 0);
  logoPronto = 0; stats.bufferPct = 50; fills = logoFills = 0;
  desenharCinema(2600, &c, 0);   // no palette yet, still the same foreground ink
  assert(fills == 1 && logoFills == 0);
  addonLigado = 1;
  fonte.provedor[0] = fonte.rotulo[0] = linhaEp[0] = 0;
  n = 0; desenharCinema(2600, &c, 0);
  assert(!tem("S01E03") && !tem("secret"));
  // #508: the backdrop on the opening screen is a choice — off, sharp, blurred.
  // Off draws no art at all; sharp draws the backdrop without the blur copy;
  // blurred (the original default) is the receded art of always, blur copy and all.
  fundoOp = 0; n = blur = arte = 0; desenharCinema(2600, &c, 0);
  assert(blur == 0 && arte == 0);
  fundoOp = 1; n = blur = arte = 0; desenharCinema(2600, &c, 0);
  assert(blur == 0 && arte == 1);
  fundoOp = 2; n = blur = arte = 0; desenharCinema(2600, &c, 0);
  assert(blur == 1 && arte == 1);
  // A3 CONTRACT (dono, 16/10): with Arte, the backdrop is SHARP (no blur copy,
  // GFX_ARTE at full brightness), a dark veil rises from the bottom to HALF the screen, and
  // the Play becomes a SMALL ring BELOW the logo, centred, not around it.
  fundoOp = 1; n = blur = arte = veus = aneis = logo = 0; desenharCinema(2600, &c, 0);
  // GFX_ARTE preserva o brilho. A rampa de três paradas cobre metade da tela.
  assert(blur == 0 && arte == 1 && arteModo == GFX_ARTE);
  assert(veus == 1 && rVeu.y == 540.0f && rVeu.h == 540.0f && rVeu.w == 1920.0f);
  assert(logo == 1 && aneis == 1 && rAnel.w == rAnel.h && rAnel.w <= 64.0f);
  assert(rLogo.y + rLogo.h == 513.0f && rAnel.y + rAnel.h * .5f == 756.0f);
  assert(rAnel.y >= rLogo.y + rLogo.h + 32.0f);
  assert(fabsf(rAnel.x + rAnel.w * .5f - 960.0f) < .5f && fabsf(rLogo.x + rLogo.w * .5f - 960.0f) < .5f);
  assert(rArco.x == rAnel.x && rArco.y == rAnel.y && rArco.w == rAnel.w);
  // Off: no art and no veil. Blurred: no veil (the blur copy is already dark).
  fundoOp = 0; veus = 0; desenharCinema(2600, &c, 0); assert(veus == 0);
  fundoOp = 2; veus = 0; desenharCinema(2600, &c, 0); assert(veus == 0);
  // MORPH from the title page: logo and Play pill seen just before the opening.
  fundoOp = 1; reduz = 0; stats.bufferPct = -1; esperandoFonte = 1;
  morphLogo = (GfxRect){ 96, 368, 500, 200 }; morphPlay = (GfxRect){ 96, 600, 321, 94 };
  cine.desde = 20000; morphEm = 19950;
  brancos = 0; desenharCinema(20000 + 150, &c, 0);
  assert(brancos == 1 && rBranco.x == rAnel.x && rBranco.w == rAnel.w);   // the white pill is still there
  assert(rAnel.w < 321.0f && rAnel.w > 56.0f && rAnel.x > 96.0f && rAnel.x < 932.0f);
  assert(rLogo.x > 96.0f && rLogo.x + rLogo.w * .5f < 960.0f);
  brancos = logoFills = fills = 0; desenharCinema(20000 + 1500, &c, 0);
  assert(brancos == 0 && rAnel.x == 932.0f && rAnel.y + rAnel.h * .5f == 756.0f && rAnel.w == 56.0f);
  assert(fabsf(rLogo.x + rLogo.w * .5f - 960.0f) < .5f && fills + logoFills == 1);
  // A retomada desenha o trilho e o progresso antes de fechar o anel.
  morphTrilho = (GfxRect){ 96, 700, 321, 4 };
  morphPct = 0.5f;
  morphCor[1] = 1.0f;
  cine.desde = 30000; morphEm = 29950;
  aneis = 0;
  desenharCinema(30000 + 150, &c, 0);
  assert(malhas == 2 && aneis == 0);
  morphTrilho.w = 0;
  // An opening with no title page on screen just before it fades in place.
  cine.desde = 40000; brancos = 0; desenharCinema(40000 + 150, &c, 0);
  assert(brancos == 0 && rAnel.x == 932.0f);
  // B3 CONTRACT (Canto): same sharp art + half veil, but the logo sits at the
  // BOTTOM LEFT and the small ring is directly BELOW it, left-aligned. No glass
  // island: the only extra draws are the ring parts and the logo. Same code path.
  estiloOp = 1; fundoOp = 1; reduz = 0; stats.bufferPct = -1; esperandoFonte = 1;
  cine.desde = 60000; morphEm = 0;
  n = blur = arte = veus = aneis = logo = 0; desenharCinema(60000 + 2000, &c, 0);
  assert(blur == 0 && arte == 1 && arteModo == GFX_ARTE && veus == 1 && rVeu.y == 540.0f && rVeu.h == 540.0f);
  assert(logo == 1 && aneis == 1 && rAnel.w == rAnel.h && rAnel.w == 44.0f && rAnel.x == 96.0f && rAnel.y == 940.0f);
  assert(rLogo.x == 96.0f && rLogo.x + rLogo.w * .5f < 480.0f && rLogo.y > 540.0f);   // bottom-left quadrant
  assert(rAnel.y >= rLogo.y + rLogo.h + 32.0f && rAnel.x == rLogo.x);                  // ring under the logo
  assert(rArco.x == rAnel.x && rArco.y == rAnel.y && rArco.w == rAnel.w);
  // MORPH lands on the corner targets, from the same title-page rects as A3.
  morphLogo = (GfxRect){ 96, 368, 500, 200 }; morphPlay = (GfxRect){ 96, 600, 321, 94 };
  cine.desde = 70000; morphEm = 69950;
  brancos = 0; desenharCinema(70000 + 150, &c, 0);
  assert(brancos == 1 && rAnel.w < 321.0f && rAnel.w > 44.0f);   // pill still shrinking
  brancos = 0; desenharCinema(70000 + 1500, &c, 0);
  assert(brancos == 0 && rAnel.x == 96.0f && rAnel.y == 940.0f && rAnel.w == 44.0f && rLogo.x == 96.0f);
  // Marca sobre o logo e informação de DV após o episódio nos dois alinhamentos.
  assert(!linhasDv && !marcasDv);
  dolby = 1;
  snprintf(linhaEp, sizeof linhaEp, "S01E03 · The Head");
  for (int lado = 0; lado < 2; lado++) {
    estiloOp = lado; n = marcasDv = linhasDv = 0;
    desenharCinema(72000, &c, 0);
    assert(marcasDv == 1 && linhasDv == 1 && marcaY == rLogo.y && tem("S01E03"));
    assert(linhaY == (lado ? 968.0f : 854.0f));
  }
  estiloOp = 0;
  fundoOp = 2;
  puts("PASS: S5 shared renderer: backdrop, logo/title, episode, no stage text, addon line only with toggle, real buffer only, backdrop option off/sharp/blurred, A3 ring below logo + B3 corner layout + sharp art + half veil + morph + reduced motion + Dolby Vision");
}
