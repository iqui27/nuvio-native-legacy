// CAPTURA DA PAGINA DA COLECAO, sem rede: a tela de verdade, aberta por
// vertudo_colecao e movida por teclas. As artes vem da pasta passada.
//   pagina <artes> <saida> <cena>
// `cena-tira` guarda um quadro a cada quatro, para conferir o movimento.
#define desc_vertudo_n shot_vt_n
#define desc_vertudo_item shot_vt_item
#define desc_vertudo_n_bruto shot_vt_n
#define desc_vertudo_carregando shot_vt_carregando
#define desc_vertudo_erro shot_vt_erro
#define desc_vertudo_fim shot_vt_fim
#define desc_vertudo_revisao shot_vt_revisao
#define desc_vertudo_mais shot_vt_mais
#define desc_vertudo_filtro_desde shot_vt_filtro
#define desc_vertudo_fonte_desde shot_vt_fonte
#define desc_colecao_inicial shot_colecao_inicial
#define desc_chave_tmdb shot_chave_tmdb
#define diretor_foto shot_dir_foto
#define diretor_meta shot_dir_meta
#define diretor_pedir shot_dir_pedir
#define extras_hero_trailer_ficha shot_trailer
#define extras_hero_trailer_pedir shot_trailer_pedir
#define extras_resumo_pedir shot_resumo_pedir
#define ondever_pedir shot_onde_pedir
#define ondever_n shot_onde_n
#define ondever_item shot_onde_item
#define extras_resumo_obter shot_resumo_obter
#define ajustes_nota_titulo shot_nota_ligada
#include "../src/vertudo.c"
#undef desc_vertudo_n
#undef desc_vertudo_item
#undef ondever_pedir
#include <SDL2/SDL_image.h>
#include <assert.h>
#include "colecao_pagina_dados.h"

#define NF ((int)(sizeof FILMES / sizeof *FILMES))
#define NL ((int)(sizeof LISTAS / sizeof *LISTAS))
static const char *artes, *cena;
static int carregando, erro, semChave, dirN, reduzido, semTrailer;
static const char *dirNome;
static unsigned revisao = 1;
static ColFolder pasta;
static ColSource fontes[NL];

time_t __wrap_time(time_t *t) { if (t) *t = 1798158780; return 1798158780; }   // 24/12/2026 21:33 em Sao Paulo
int __wrap_ajustes_animacoes_reduzidas(void) { return reduzido; }

static int filmeDe(const char *slug, size_t n) {
  for (int i = 0; i < NF; i++) if (strlen(FILMES[i].slug) == n && !strncmp(FILMES[i].slug, slug, n)) return i;
  return -1;
}
// O titulo i da lista l: os da amostra e, depois deles, o resto do acervo.
static int filmeDaLista(int l, int i) {
  static int m[NL][64], feito[NL];
  if (!feito[l]) {
    int k = 0;
    const char *p = LISTAS[l].slugs;
    while (*p) { size_t c = strcspn(p, " "); int f = filmeDe(p, c); if (f >= 0) m[l][k++] = f; p += c; while (*p == ' ') p++; }
    for (int f = 0; f < NF && k < LISTAS[l].n; f++) {
      int tem = 0;
      for (int j = 0; j < k; j++) tem |= m[l][j] == f;
      if (!tem && strcmp(LISTAS[l].nome, "Séries")) m[l][k++] = f;
    }
    feito[l] = k ? k : 1;
  }
  return i < feito[l] ? m[l][i] : -1;
}
static void item(int f, CatItem *c) {
  static char ok[512][2];
  char p[600];
  const int serie = !strcmp(FILMES[f].slug, "andor") || !strcmp(FILMES[f].slug, "severance") || !strcmp(FILMES[f].slug, "the-bear");
  memset(c, 0, sizeof *c);
  snprintf(c->imdb, sizeof c->imdb, "tt90%05d", f);
  snprintf(c->tipo, sizeof c->tipo, serie ? "series" : "movie");
  snprintf(c->titulo, sizeof c->titulo, "%s", FILMES[f].nome);
  snprintf(c->genero, sizeof c->genero, "%s", FILMES[f].gen);
  snprintf(c->meta, sizeof c->meta, FILMES[f].dur[0] ? "%d · %s" : "%d", FILMES[f].ano, FILMES[f].dur);
  snprintf(c->sinopse, sizeof c->sinopse, "%s", FILMES[f].sin);
  snprintf(c->direcao, sizeof c->direcao, "%s", FILMES[f].dir);
  snprintf(c->classificacao, sizeof c->classificacao, "%s", FILMES[f].idade);
  c->nota = FILMES[f].nota[0];
  snprintf(c->poster, sizeof c->poster, "%s/%s.jpg", artes, FILMES[f].slug);
  for (int k = 0; k < 2; k++) {
    snprintf(p, sizeof p, k ? "%s/%s-logo.png" : "%s/%s-h.jpg", artes, FILMES[f].slug);
    if (!ok[f][k]) ok[f][k] = access(p, R_OK) ? 1 : 2;
    if (ok[f][k] == 2) snprintf(k ? c->logo : c->backdrop, k ? sizeof c->logo : sizeof c->backdrop, "%s", p);
  }
  if (!strcmp(FILMES[f].slug, "interstellar") || !strcmp(FILMES[f].slug, "arrival") || !strcmp(FILMES[f].slug, "reservoir-dogs") ||
      !strcmp(FILMES[f].slug, "pulp-fiction") || !strcmp(FILMES[f].slug, "inglourious-basterds")) c->progresso = 100;
  if (!strcmp(FILMES[f].slug, "blade-runner-2049")) c->progresso = 56, c->restanteMin = 72;
  if (strstr(cena, "card-dado") && f == 0) {   // titulo de que quase nada se sabe
    c->backdrop[0] = c->logo[0] = c->sinopse[0] = c->genero[0] = c->direcao[0] = c->classificacao[0] = 0; c->nota = 0;
    snprintf(c->meta, sizeof c->meta, "2024");
  }
  if (strstr(cena, "card-nada") && f == 0) c->poster[0] = c->backdrop[0] = c->logo[0] = c->sinopse[0] = c->genero[0] = c->direcao[0] = c->meta[0] = c->classificacao[0] = 0, c->nota = 0;
  if (strstr(cena, "card-andamento") && f == 0) c->progresso = 56, c->restanteMin = 72;
  if (strstr(cena, "card-visto") && f == 0) c->progresso = 100;
}
int shot_vt_n(void) {
  if (carregando || erro || semFonte || strstr(cena, "vazia")) return 0;
  if (dirN) return dirN;
  { int n = 0; while (n < LISTAS[source].n && filmeDaLista(source, n) >= 0) n++;
    const char *q = strstr(cena, "-n"); if (q && atoi(q + 2) > 0 && atoi(q + 2) < n) n = atoi(q + 2);
    return n; }
}
int shot_vt_item(int i, CatItem *dst) {
  if (i < 0 || i >= shot_vt_n()) return 0;
  if (!dst) return 1;
  if (dirN) { int k = 0; for (int f = 0; f < NF; f++) if (!strcmp(FILMES[f].dir, dirNome) && k++ == i) { item(f, dst); return 1; } return 0; }
  item(filmeDaLista(source, i), dst);
  return 1;
}
int shot_vt_carregando(void) { return carregando; }
int shot_vt_erro(void) { return erro; }
int shot_vt_fim(void) { return !carregando; }
unsigned shot_vt_revisao(void) { return revisao + (unsigned)source * 1000u; }
void shot_vt_mais(void) {}
void shot_vt_filtro(const char *b, const char *t, const char *c, const char *g, int p) { (void)b; (void)t; (void)c; (void)g; (void)p; revisao++; }
void shot_vt_fonte(const ColSource *s, int p) { (void)s; (void)p; revisao++; }
const char *shot_chave_tmdb(void) { return semChave ? "" : "x"; }
int shot_colecao_inicial(const ColSource *s, const char *base, NvPerfilSessao se, CatItem *it, int lim, DescColecaoResultado *r) {
  int l = 0;
  (void)base; (void)se;
  while (l < NL && strcmp(LISTAS[l].nome, s->title)) l++;
  memset(r, 0, sizeof *r);
  if (l == NL) { r->erro = 1; return 1; }
  static pthread_mutex_t tr = PTHREAD_MUTEX_INITIALIZER;
  pthread_mutex_lock(&tr);
  for (int k = 0; k < lim && filmeDaLista(l, k) >= 0; k++) { item(filmeDaLista(l, k), &it[k]); r->n = k + 1; }
  pthread_mutex_unlock(&tr);
  r->total = LISTAS[l].n;
  return 1;
}
const char *shot_dir_foto(const char *n) {
  static char p[4][700]; static int v;
  char s[128]; size_t k;
  snprintf(s, sizeof s, "%s", n ? n : "");
  for (k = 0; s[k]; k++) s[k] = s[k] == ' ' ? '-' : (char)tolower((unsigned char)s[k]);
  v = (v + 1) % 4;
  snprintf(p[v], sizeof p[v], "%s/person-%s.jpg", artes, s);
  return access(p[v], R_OK) ? "" : p[v];
}
const char *shot_dir_meta(const char *n) { (void)n; return "Diretor · Nasceu em 27 de março de 1963 · Knoxville, Estados Unidos"; }
void shot_dir_pedir(const char *n) { (void)n; }
int shot_trailer(const char *i, char *d, unsigned c) { (void)i; if (c) d[0] = 0; return semTrailer ? 0 : 1; }
void shot_trailer_pedir(const char *i, int s, long t) { (void)i; (void)s; (void)t; }
void shot_resumo_pedir(const char *i, int s, int q) { (void)i; (void)s; (void)q; }
void shot_onde_pedir(const char *i, int s, long t) { (void)i; (void)s; (void)t; }

int shot_nota_ligada(int f) { return f == EX_IMDB || f == EX_TOMATOES || f == EX_METACRITIC || f == EX_TMDB; }
int shot_resumo_obter(const char *id, ExResumo *r) {
  const int f = atoi(id + 4);
  if (!f && (strstr(cena, "card-dado") || strstr(cena, "card-nada"))) return 0;
  memset(r, 0, sizeof *r); r->pronto = 1;
  r->cru[EX_IMDB] = FILMES[f].nota[0]; r->cru[EX_TOMATOES] = FILMES[f].nota[1]; r->cru[EX_METACRITIC] = FILMES[f].nota[2]; r->cru[EX_TMDB] = FILMES[f].nota[3];
  return 1;
}
int shot_onde_n(const char *id) { return FILMES[atoi(id + 4)].max && !strstr(cena, "card-"); }
int shot_onde_item(const char *id, int i, OndeVer *o) { (void)id; (void)i; memset(o, 0, sizeof *o); snprintf(o->nome, sizeof o->nome, "HBO Max"); return 1; }

static SDL_Window *janela;
static char saida[600];
static int tiraEm, tiraN;
// Na tira o relogio anda 1/60 s por quadro: a carga da maquina nao entra no movimento.
Uint32 __real_SDL_GetTicks(void);
static Uint32 tiraBase;
static int tiraQ;
Uint32 __wrap_SDL_GetTicks(void) { return tiraBase ? tiraBase + (Uint32)(tiraQ * 1000 / 60) : __real_SDL_GetTicks(); }
static void foto(const char *nome) {
  unsigned char *pix = malloc(1920 * 1080 * 4);
  SDL_Surface *s = SDL_CreateRGBSurfaceWithFormat(0, 1920, 1080, 24, SDL_PIXELFORMAT_RGB24);
  char cam[800];
  assert(pix && s);
  glReadPixels(0, 0, 1920, 1080, GL_RGBA, GL_UNSIGNED_BYTE, pix);
  for (int y = 0; y < 1080; y++)
    for (int x = 0; x < 1920; x++) memcpy((char *)s->pixels + y * s->pitch + x * 3, pix + ((1079 - y) * 1920 + x) * 4, 3);
  snprintf(cam, sizeof cam, "%s/%s.jpg", saida, nome);
  assert(IMG_SaveJPG(s, cam, 92) == 0);
  SDL_FreeSurface(s); free(pix);
}
static void quadros(int n) {
  for (int i = 0; i < n; i++) {
    const Uint32 agora = SDL_GetTicks();
    SDL_PumpEvents();
    anim_dt_quadro = 1.0f / 60.0f; anim_quadro_id++;
    txt_novo_quadro(); tex_novo_quadro(); tex_bombear(8); gfx_novo_quadro();
    glClearColor(0.031f, 0.031f, 0.035f, 1.0f); glClear(GL_COLOR_BUFFER_BIT);
    vertudo_atualizar(1.0f / 60.0f, agora);
    vertudo_desenhar(agora);
    if (tiraEm && tiraN % tiraEm == 0) { char t[200]; snprintf(t, sizeof t, "%s-%03d", cena, tiraN); foto(t); }
    if (tiraEm) tiraN++;
    if (tiraBase) tiraQ++;
    if (i < n - 1 || tiraEm) SDL_GL_SwapWindow(janela);
    { const Uint32 g = SDL_GetTicks() - agora; if (g < 16) SDL_Delay(16 - g); }
  }
}
static void tecla(SDL_Keycode k) {
  SDL_Event e;
  memset(&e, 0, sizeof e);
  e.key.keysym.sym = k;
  e.type = SDL_KEYDOWN; vertudo_evento(&e);
  e.type = SDL_KEYUP; vertudo_evento(&e);
}
static void teclas(const char *s) {   // d r l u = setas, o = OK, b = Voltar, . = 12 quadros, espaco = 40
  for (; *s; s++) {
    switch (*s) {
      case 'd': tecla(SDLK_DOWN); break; case 'u': tecla(SDLK_UP); break;
      case 'l': tecla(SDLK_LEFT); break; case 'r': tecla(SDLK_RIGHT); break;
      case 'o': tecla(SDLK_RETURN); break; case 'b': tecla(SDLK_ESCAPE); break;
      case ' ': quadros(40); break; default: break;
    }
    quadros(12);
  }
}

int main(int argc, char **argv) {
  static const struct { const char *cena; int lay; const char *teclas; } C[] = {
    { "grade", VT_LAY_GRADE, "" }, { "fluxo", VT_LAY_FLUXO, "rrrrrrr" }, { "saga", VT_LAY_SAGA, "rrd" }, { "ranking", VT_LAY_RANKING, "" },
    { "linha", VT_LAY_LINHA, "" }, { "decadas", VT_LAY_DECADAS, "rr" }, { "mural", VT_LAY_MURAL, "" }, { "vitrine", VT_LAY_VITRINE, "" },
  };
  char cam[700];
  const char *t = "", *tira;
  SDL_GLContext gl;
  FILE *a;
  int l = VT_LAY_GRADE, n = NL;

  assert(argc > 3);
  artes = argv[1]; snprintf(saida, sizeof saida, "%s", argv[2]); cena = argv[3];
  reduzido = strstr(cena, "-red") != NULL;
  dados_iniciar("deploy/app/art");
  snprintf(cam, sizeof cam, "%s/ajustes.txt", dados_dir());
  a = fopen(cam, "w"); assert(a);
  fprintf(a, "idioma 0\nfonteInterface 0\n");
  fclose(a);
  ajustes_dir(dados_dir());
  ajustes_teste_vidro_env();
  extras_carregar("deploy/app/art");
  assert(SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER) == 0);
  IMG_Init(IMG_INIT_PNG | IMG_INIT_JPG);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_ES);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 0);
  janela = SDL_CreateWindow("colecao", 0, 0, 1920, 1080, SDL_WINDOW_OPENGL | SDL_WINDOW_SHOWN | SDL_WINDOW_BORDERLESS);
  assert(janela);
  gl = SDL_GL_CreateContext(janela); assert(gl);
  SDL_GL_SetSwapInterval(0);
  glViewport(0, 0, 1920, 1080);
  gfx_tamanho_alvo(1920, 1080);
  assert(gfx_iniciar());
  assert(txt_iniciar("deploy/app", 1));
  tex_iniciar(160);
  gfx_borrao_iniciar(480, 270);
  gfx_icones_dir("deploy/app/art");

  for (size_t i = 0; i < sizeof C / sizeof *C; i++)
    if (!strncmp(cena, C[i].cena, strlen(C[i].cena))) { l = C[i].lay; t = C[i].teclas; }
  if (strstr(cena, "poucas")) n = 4;
  if (strstr(cena, "uma")) n = 1;
  for (int i = 0; i < NL; i++) {
    snprintf(fontes[i].title, sizeof fontes[i].title, "%s", LISTAS[i].nome);
    snprintf(fontes[i].type, sizeof fontes[i].type, strcmp(LISTAS[i].nome, "Séries") ? "movie" : "series");
    snprintf(fontes[i].catId, sizeof fontes[i].catId, "lista%d", i);
    if (!strstr(cena, "addon") && !strstr(cena, "tmdb")) snprintf(fontes[i].base, sizeof fontes[i].base, "http://shot.local");
    if (strstr(cena, "tmdb")) { snprintf(fontes[i].prov, sizeof fontes[i].prov, "tmdb"); semChave = 1; }
  }
  snprintf(pasta.id, sizeof pasta.id, "tudo"); snprintf(pasta.title, sizeof pasta.title, "Tudo de uma vez");
  snprintf(pasta.group, sizeof pasta.group, "Film Collections");
  if (strstr(cena, "diretor")) {
    dirNome = "Quentin Tarantino"; n = 1;
    for (int f = 0; f < NF; f++) dirN += !strcmp(FILMES[f].dir, dirNome);
    snprintf(pasta.group, sizeof pasta.group, "Directors"); snprintf(pasta.title, sizeof pasta.title, "%s", dirNome);
  }
  pasta.sources = fontes; pasta.nSources = n;
  carregando = strstr(cena, "carregando") != NULL; erro = strstr(cena, "erro") != NULL;
  semTrailer = strstr(cena, "semtrailer") != NULL;
  gravarEscolha(&pasta, l);
  vertudo_colecao(&pasta);
  assert(lay == l && cpAtivo());
  tira = strstr(cena, "-tira");
  quadros(carregando ? 60 : 110);
  teclas(t);
  { const char *k = getenv("CP_TECLAS"), *q = strchr(cena, '='); if (q) k = q + 1;   // cena=teclas
    char lim[200] = "";
    if (k) { snprintf(lim, sizeof lim, "%s", k); if (tira) { tiraEm = 3; tiraBase = SDL_GetTicks(); } teclas(lim); } }
  quadros(tira ? 30 : 70);
  if (!tira) foto(cena);
  printf("vidro=%d fosco=%d qual=%d possivel=%d manter=%u\n", ajustes_vidro(), ajustes_vidro_fosco(), ajustes_vidro_qualidade(), gfx_modal_blur_possivel(), gfx_modal_blur_manter());
  printf("%s ok n=%d foco=%d tab=%d rects=%d fill=%.2f\n", cena, nItens(), foco, tabFocus, gfx_n_rect, gfx_fill);
  fflush(stdout);
  _exit(0);
}
