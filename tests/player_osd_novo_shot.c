// OSD novo da TV (player_osd_novo.inc) desenhado pelo player de verdade.
//   bash tests/player_osd_novo_shot.sh <dir>
#include "../src/seekr.h"
#include <SDL2/SDL_image.h>
#ifndef GL_UNPACK_ROW_LENGTH
#define GL_UNPACK_ROW_LENGTH 0x0CF2   /* GLES2 headers (Linux): Mesa takes it */
#endif
static GLuint artes[12];
static int estadoFix(void) { return SEEKR_PRONTO; }
static int chaveFix(void) { return 1; }
static void pedirFix(const char *id, int t, int e, long d) { (void)id; (void)t; (void)e; (void)d; }
// The strip: the frame at the scrub point and one either side.
static int quadrosFix(double pos, int n, GLuint *t, double *cue) {
  int i;
  for (i = 0; i < n; i++) {
    double c = n == 1 ? pos : pos + (i - 1) * 10.0;
    t[i] = artes[(n == 1 ? 1 : i + 0) % 12 + 8 > 11 ? 11 : (n == 1 ? 9 : 8 + i)];
    if (cue) cue[i] = c;
  }
  return 1;
}
static int velhoFix(void) { return 0; }
// Chapter i shows art i; the last one is "not made yet" (a plain tile).
static int nCapFix = 0;
static int capQuadrosFix(const int *idx, int n, GLuint *t) {
  int i;
  for (i = 0; i < n; i++) t[i] = idx[i] == nCapFix - 1 ? 0 : artes[idx[i] % 8];
  return 1;
}
static int capitulosLig(void) { return 7; }
#define seekr_estado estadoFix
#define seekr_tem_chave chaveFix
#define seekr_pedir pedirFix
#define seekr_quadros quadrosFix
#define seekr_quadro_velho velhoFix
#define seekr_capitulo_quadros capQuadrosFix
#define ajustes_capitulos capitulosLig
#include "../src/player.c"
#undef seekr_estado
#undef seekr_tem_chave
#undef seekr_pedir
#undef seekr_quadros
#undef seekr_quadro_velho
#undef seekr_capitulo_quadros
#undef ajustes_capitulos
#ifndef __APPLE__
// Linux (Mesa): the app's own context, GLES 2.0, not the macOS 2.1 one the
// glass fixture asks for.
static int attrShot(SDL_GLattr a, int v) {
  if (a == SDL_GL_CONTEXT_MAJOR_VERSION) { SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_ES); v = 2; }
  if (a == SDL_GL_CONTEXT_MINOR_VERSION) v = 0;
  return SDL_GL_SetAttribute(a, v);
}
#define SDL_GL_SetAttribute attrShot
// GLES reads back RGBA only: read that and pack it to the RGB the fixture saves.
static void lerRGB(GLint x, GLint y, GLsizei w, GLsizei h, GLenum f, GLenum t, void *p) {
  unsigned char *q = malloc((size_t)w * h * 4), *o = p; size_t i;
  (void)f;
  glReadPixels(x, y, w, h, GL_RGBA, t, q);
  for (i = 0; i < (size_t)w * h; i++) { o[i * 3] = q[i * 4]; o[i * 3 + 1] = q[i * 4 + 1]; o[i * 3 + 2] = q[i * 4 + 2]; }
  free(q);
}
#define glReadPixels lerRGB
#endif
#define main iniciarFixtureGlass
#include "player_glass_shot.c"
#undef main
#undef SDL_GL_SetAttribute
#undef glReadPixels

static GLuint carregar(const char *p) {
  SDL_Surface *sf = IMG_Load(p), *t; GLuint tex = 0;
  if (!sf) return 0;
  t = SDL_ConvertSurfaceFormat(sf, SDL_PIXELFORMAT_ABGR8888, 0); SDL_FreeSurface(sf);
  glGenTextures(1, &tex); glBindTexture(GL_TEXTURE_2D, tex);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
  glPixelStorei(GL_UNPACK_ROW_LENGTH, t->pitch / 4);
  glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, t->w, t->h, 0, GL_RGBA, GL_UNSIGNED_BYTE, t->pixels);
  glPixelStorei(GL_UNPACK_ROW_LENGTH, 0);
  SDL_FreeSurface(t);
  return tex;
}
static void tecla(SDL_Keycode k) {
  SDL_Event e; memset(&e, 0, sizeof e);
  e.type = SDL_KEYDOWN; e.key.keysym.sym = k;
  player_evento(&e);
  ultimoInput = relogio;   // the fixture's clock, not SDL's: the OSD stays up
}

static GLuint cenaTex;
static void cenaFundo(void) {
  gfx_rect((GfxRect){ 0, 0, 1920, 1080 }, cenaTex, GFX_ARTE, 0, 0, 0, 0, 1, 1, 1, 1);
}
static void foto(const char *n) { int k; for (k = 0; k < 45; k++) { ultimoInput = relogio; quadros(1); } salvar(n); }
int main(int argc, char **argv) {
  static const MkvCap caps[] = {
    { 0, "Cold Open" }, { 191, "The Elevator" }, { 754, "Macrodata Refinement" }, { 1266, "Wellness" },
    { 2001, "The Break Room" }, { 2577, "Chapter 6" }, { 3271, "Credits" } };
  char *init[] = { argv[0], argv[1], "capitulos-init" };
  CatEp eps[6];
  int i;
  assert(argc == 2);
  assert(iniciarFixtureGlass(3, init) == 0);
  for (i = 0; i < 12; i++) { char p[64]; snprintf(p, sizeof p, "deploy/app/art/%02d.jpg", i + 2); artes[i] = carregar(p); }
  nCapFix = 7;
  ajustes_shot_valor("seekrLocal", 0);
  ajustes_shot_valor("seekrFitaLocal", 0);
  { const char *b = getenv("CENA"), *lg = getenv("LOGO");
    snprintf(serie.titulo, sizeof serie.titulo, "Severance");
    if (b) { cenaTex = carregar(b); snprintf(serie.backdrop, sizeof serie.backdrop, "%s", b); }
    if (lg) snprintf(serie.logo, sizeof serie.logo, "%s", lg); }
  snprintf(serie.meta, sizeof serie.meta, "2022 \xc2\xb7 57 min \xc2\xb7 Drama");
  snprintf(serie.nomeEpisodio, sizeof serie.nomeEpisodio, "The You You Are");
  snprintf(serie.sinopse, sizeof serie.sinopse, "Mark's outie learns more about Petey. Helly's rebellion gets louder, and a wellness session leaves Irving shaken.");
  { static const char *E[][3] = { { "Adam Scott", "Mark", "adam-scott" }, { "Britt Lower", "Helly", "britt-lower" }, { "John Turturro", "Irving", "john-turturro" }, { "Zach Cherry", "Dylan", "zach-cherry" }, { "Patricia Arquette", "Cobel", "patricia-arquette" } };
    for (i = 0; i < 5; i++) { snprintf(serie.elenco[i].nome, 64, "%s", E[i][0]); snprintf(serie.elenco[i].papel, 64, "%s", E[i][1]);
      if (getenv("ELENCO")) snprintf(serie.elenco[i].foto, 512, "%s/elenco-%s.jpg", getenv("ELENCO"), E[i][2]); }
    serie.nElenco = 5; }
  ajustes_shot_valor("pausaElencoLocal", 0); ajustes_shot_valor("pausaNotasLocal", 0); ajustes_shot_valor("pausaComentariosLocal", 0); ajustes_shot_valor("pausaAmbienteLocal", 0);
  ajustes_player_claro = 1;
  abrir(&serie);
  memset(eps, 0, sizeof eps);
  eps[3].notaImdb = 86; eps[3].nota = 84;
  { static const char *N[] = { "Good News About Hell", "Half Loop", "In Perpetuity", "The You You Are", "The Grim Barbarity of Optics and Design", "Hide and Seek" };
    for (i = 0; i < 6; i++) { eps[i].temporada = 1; eps[i].episodio = i + 1; snprintf(eps[i].nome, sizeof eps[i].nome, "%s", N[i]);
      if (getenv("THUMB")) snprintf(eps[i].thumb, sizeof eps[i].thumb, "%s", getenv("THUMB")); } }
  cat_definir_episodios(0, eps, 6);
  simular(3840, 2160, "", 1, 1);
  capmkv_aplicar(caps, 7);
  player_shot_estado(relogio, 1122.0f, 3430.0f, 1, PLR_PLAY, 0, 0);
  player_shot_ep(1, 4, "The You You Are", serie.meta);
  if (cenaTex) fundo = cenaFundo;
  foto("01-pausa");
  { static const struct { int b; const char *n; } B[] = { { PLR_PROXIMO, "02-proximo" }, { PLR_CC, "03-legendas" }, { PLR_FONTES, "04-fontes" }, { PLR_EPISODIOS, "05-episodios" }, { PLR_OPTIONS, "06-opcoes" } };
    for (i = 0; i < 5; i++) { player_shot_foco(B[i].b, 0); if (i == 0) { quadros(6); salvar("02-proximo-meio"); } foto(B[i].n); } }
  player_shot_foco(PLR_PROXIMO, 0);
  for (i = 1; i < 6; i++) { char n[32]; osdnTesteCiclar(0); snprintf(n, sizeof n, "1%d-botoes", i); foto(n); }
  osdnTesteCiclar(0);
  osdnTesteCiclar(1); foto("20-veu-forte"); osdnTesteCiclar(1); foto("21-veu-leve"); osdnTesteCiclar(1);
  fundo = fundoClaro; foto("22-cena-branca"); if (cenaTex) fundo = cenaFundo;
  player_shot_foco(PLR_PLAY, 1); foto("30-barra");
  player_shot_buscando(1); foto("31-busca"); player_shot_buscando(0);
  tecla(SDLK_UP); tecla(SDLK_UP); foto("32-capitulos");
  capFoco = 0; quadros(40);
  player_shot_foco(PLR_OPTIONS, 0); player_shot_opcoes(relogio, 1, 0, 0); foto("40-opcoes");
  { MarcaCena mc; int s0 = (int)posSeg; (void)mc; snprintf(itemFixo.imdb, sizeof itemFixo.imdb, "tt11280740"); (void)s0; }
  tecla(SDLK_RIGHT); quadros(4); salvar("41-opcoes-proporcao-meio"); foto("41-opcoes-proporcao");
  tecla(SDLK_DOWN); tecla(SDLK_RIGHT); foto("42-opcoes-perdi");
  tecla(SDLK_DOWN); foto("43-opcoes-neste"); tecla(SDLK_DOWN); foto("44-opcoes-cena"); tecla(SDLK_DOWN); foto("45-opcoes-linha");
  tecla(SDLK_DOWN); tecla(SDLK_DOWN); tecla(SDLK_DOWN); tecla(SDLK_RIGHT); foto("46-opcoes-teste");
  player_shot_opcoes(relogio, 0, 0, 0);
  // Pausa: 4 s parado sobe o painel; depois, um foco por vez.
  player_shot_foco(PLR_PLAY, 0); tocando = 0; pausaPessoa = 1; fundo = cenaTex ? cenaFundo : NULL;
  quadros(300); printf("pausa %d\n", pausao_visivel()); salvar("50-pausa");
  { static const struct { int k; const char *n; } P[] = { { SDLK_RIGHT, "51-pausa-perdi" }, { SDLK_UP, "52-pausa-sense" }, { SDLK_RIGHT, "53-pausa-elenco" }, { SDLK_UP, "54-pausa-comentario" } };
    for (i = 0; i < 4; i++) { SDL_Event e; memset(&e, 0, sizeof e); e.type = SDL_KEYDOWN; e.key.keysym.sym = P[i].k; player_evento(&e); quadros(45); salvar(P[i].n); } }
  printf("ok\n");
  return 0;
}
