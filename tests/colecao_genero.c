// GENERO MANUAL NA PAGINA DE COLECAO (issue #656): o chip troca o extra
// `genre` do pedido sem depender do filtro da conta.
#include "gfx.h"
#include "nvtmp.h"
#include "tex_cache.h"
#include "text.h"
TxtLinha shot_text(TxtEstilo style, const char *s, int r, int g, int b, int a, float width);
static GLuint fluxo_tex(const char *p, float w) { (void)p; (void)w; return 0; }
static void fluxo_cor(GfxRect r, float raio, float cr, float cg, float cb, float ca) {
  (void)r; (void)raio; (void)cr; (void)cg; (void)cb; (void)ca;
}
static void fluxo_rect(GfxRect r, GLuint t, GfxModo m, float f, float x, float y,
                       float raio, float cr, float cg, float cb, float ca) {
  (void)r; (void)t; (void)m; (void)f; (void)x; (void)y; (void)raio;
  (void)cr; (void)cg; (void)cb; (void)ca;
}
static void fluxo_recorte(float x, float y, float w, float h) { (void)x; (void)y; (void)w; (void)h; }
static void fluxo_sem_recorte(void) {}
static void fluxo_anel(GfxRect r, float raio, float esp, float cr, float cg, float cb, float ca) {
  (void)r; (void)raio; (void)esp; (void)cr; (void)cg; (void)cb; (void)ca;
}
#define tex_obter_larg fluxo_tex
#define gfx_cor fluxo_cor
#define gfx_rect fluxo_rect
#define gfx_recorte fluxo_recorte
#define gfx_sem_recorte fluxo_sem_recorte
#define gfx_anel fluxo_anel
#define desc_vertudo_carregando shot_loading
#define desc_vertudo_fim shot_end
#define desc_vertudo_erro shot_error
#define desc_vertudo_mais shot_more
#define desc_vertudo_filtro_desde shot_filter_from
#define desc_vertudo_fonte_desde shot_provider_from
#define desc_chave_tmdb shot_tmdb_key
#define nuvem_trakt_cliente shot_trakt_client
#define desc_vertudo_pagina shot_page
#define desc_colecao_inicial shot_collection
#define fundo_desenhar_modo shot_background
#define txt_linha_corta shot_text
#define desc_vertudo_n shot_vt_n
#define desc_vertudo_item shot_vt_item
#define desc_vertudo_n_bruto shot_vt_n
#define desc_vertudo_item_bruto shot_vt_item
#define desc_genero_opcoes test_genre_options
#define desc_genero_obrigatorio test_genre_required
#include "../src/vertudo.c"
#undef desc_colecao_inicial
#undef desc_vertudo_n
#undef desc_vertudo_item
#undef desc_vertudo_n_bruto
#undef desc_vertudo_item_bruto
#undef desc_genero_opcoes
#undef desc_genero_obrigatorio
// As declaracoes foram renomeadas pela inclusao do vertudo.c.
int desc_genero_obrigatorio(const char *base, const char *tipo, const char *id);
int desc_genero_opcoes(const char *base, const char *tipo, const char *id,
                       char (*out)[128], int max);
#include <assert.h>
#include <string.h>
#include "perfis.h"

void shot_background(int mode, GfxRect area, float radius, const char *url, float a) {
  (void)mode; (void)area; (void)radius; (void)url; (void)a;
}
int shot_loading(void) { return 0; }
int shot_end(void) { return 1; }
int shot_error(void) { return 0; }
void shot_more(void) {}
int shot_page(void) { return 0; }
int shot_collection(const ColSource *s, const char *base, NvPerfilSessao sessao,
                     CatItem *itens, int limite, DescColecaoResultado *r) {
  (void)s; (void)base; (void)sessao; (void)itens; (void)limite;
  if (r) memset(r, 0, sizeof *r);
  return 1;
}
const char *shot_tmdb_key(void) { return ""; }
const char *shot_trakt_client(void) { return ""; }
void registrarManifestoGenero(const char *base, const char *genero);
static int generoReal;
static char openedGenre[96], openedBase[NV_ADDON_URL_MAX];
static int openedPage, requiredGenre, optionsAvailable = 1, includeNone = 0, singleNone = 0, testItemCount = 2;
void shot_filter_from(const char *base, const char *type, const char *id,
                      const char *genre, int page) {
  (void)type; (void)id;
  snprintf(openedBase, sizeof openedBase, "%s", base);
  openedPage = page;
  snprintf(openedGenre, sizeof openedGenre, "%s", genre ? genre : "");
}
void shot_provider_from(const ColSource *s, int page) { (void)s; (void)page; }
int shot_vt_n(void) { return testItemCount; }
int shot_vt_item(int i, CatItem *dst) { (void)i; (void)dst; return 0; }
#undef txt_linha_corta
TxtLinha shot_text(TxtEstilo style, const char *s, int r, int g, int b, int a, float width) {
  return txt_linha_corta(style, s, r, g, b, a, width);
}

static ColFolder pasta;
static ColSource fontes[2];
int test_genre_required(const char *base, const char *tipo, const char *id) {
  if (generoReal) return desc_genero_obrigatorio(base, tipo, id);
  return requiredGenre;
}
int test_genre_options(const char *base, const char *tipo, const char *id,
                            char (*out)[128], int max) {
  if (generoReal) return desc_genero_opcoes(base, tipo, id, out, max);
  if (!optionsAvailable || !out || max < 1) return 0;
  if (singleNone) { snprintf(out[0], 128, "None"); return 1; }
  if (includeNone && max >= 4) {
    snprintf(out[0], 128, "None");
    snprintf(out[1], 128, "All");
    snprintf(out[2], 128, "Action");
    snprintf(out[3], 128, "Comedy");
    return 4;
  }
  if (max < 2) return 0;
  snprintf(out[0], 128, "Action");
  snprintf(out[1], 128, "Comedy");
  return 2;
}

int main(void) {
  memset(&pasta, 0, sizeof pasta);
  memset(fontes, 0, sizeof fontes);
  snprintf(pasta.title, sizeof pasta.title, "Generos");
  snprintf(pasta.group, sizeof pasta.group, "Genres");
  snprintf(fontes[0].base, sizeof fontes[0].base, "https://addon.example");
  snprintf(fontes[0].type, sizeof fontes[0].type, "movie");
  snprintf(fontes[0].catId, sizeof fontes[0].catId, "popular");
  snprintf(fontes[0].genre, sizeof fontes[0].genre, "Action");
  pasta.sources = fontes; pasta.nSources = 1;
  vertudo_colecao(&pasta);
  assert(genTem());
  assert(genSel == 0);
  assert(!strcmp(openedGenre, "Action"));
  genAplicar(-1);
  assert(genSel == -1);
  assert(openedGenre[0] == 0);
  genAplicar(1);
  assert(genSel == 1);
  assert(!strcmp(openedGenre, "Comedy"));
  assert(openedPage == 0);
  assert(!strcmp(fontes[0].genre, "Action"));
  SDL_Event e = {0}; e.type = SDL_KEYDOWN;
  tabFocus = 0; e.key.keysym.sym = SDLK_UP; vertudo_evento(&e);
  assert(tabFocus == 1 && cp.topo == CP_EXIB);
  e.key.keysym.sym = SDLK_LEFT; vertudo_evento(&e);
  assert(cp.topo == CP_GENERO);
  // OK abre a lateral com os generos, no atual; subir ate o topo e "Todos".
  e.key.keysym.sym = SDLK_RETURN; vertudo_evento(&e);
  assert(cp.lat == CP_LAT_GENEROS && tabFocus == 4 && cp.nGen == 3 && cp.gen[cp.latFoco] == 1);
  e.key.keysym.sym = SDLK_UP; vertudo_evento(&e); vertudo_evento(&e);
  assert(cp.latFoco == 0 && !strcmp(openedGenre, "Comedy"));
  cpLatFechar(1);
  assert(genSel == -1 && openedGenre[0] == 0);
  assert(tabFocus == 0 && cp.lat == CP_LAT_NAO);
  // Voltar desfaz a previa.
  cpLatAbrir(CP_LAT_GENEROS); cpLatMostrar(2); assert(!strcmp(openedGenre, "Comedy"));
  cpLatFechar(0); assert(genSel == -1 && openedGenre[0] == 0 && cp.topo == CP_GENERO);
  snprintf(fontes[0].genre, sizeof fontes[0].genre, "Custom genre");
  openSource(); assert(!strcmp(openedGenre, "Custom genre"));
  optionsAvailable = 0; openSource();
  assert(!genTem() && !strcmp(openedGenre, "Custom genre"));
  optionsAvailable = 1; requiredGenre = 1; fontes[0].genre[0] = 0;
  openSource(); assert(genSel == 0 && !strcmp(openedGenre, "Action"));
  genAplicar(-1); assert(genSel == 0);

  // Issue #700: "Ver tudo" de uma fileira ligada a uma fonte de colecao com
  // `genre` abria o catalogo SEM o filtro, e vtGenre="" reaproveitava a
  // lista para qualquer aba do mesmo catalogo.
  { const char *json =
      "[{\"title\":\"G\",\"id\":\"g1\",\"folders\":[{\"id\":\"f1\","
      "\"title\":\"Movies\",\"sources\":["
      "{\"addonBaseUrl\":\"https://addon.example\",\"type\":\"movie\","
      "\"catalogId\":\"popular\",\"title\":\"Action\",\"genre\":\"Action\"},"
      "{\"addonBaseUrl\":\"https://addon.example\",\"type\":\"movie\","
      "\"catalogId\":\"popular\",\"title\":\"Comedy\",\"genre\":\"Comedy\"}]}]}]";
    assert(col_definir_json(json) == 1);
    requiredGenre = 0; optionsAvailable = 0;
    openedGenre[0] = 'x'; openedGenre[1] = 0;
    vertudo_abrir("https://addon.example", "movie", "popular", "Movies");
    assert(!strcmp(openedGenre, "Action"));
    // And the in-page reader is marked for THIS source, so reopening another
    // genre of the same catalog does not reuse the first list.
    const ColFolder *f = col_por_catalogo("https://addon.example", "movie", "popular");
    assert(f && f->nSources == 2 && !strcmp(f->sources[1].genre, "Comedy"));
  }

  // #700 / Onda 3: None/All normalization & deduplication, empty-grid trap guard,
  // Left boundary -> sidebar, and catalog "Ver tudo" (collection == NULL) genre filter.
  {
    SDL_Event e = {0}; e.type = SDL_KEYDOWN;
    includeNone = 1; requiredGenre = 0; optionsAvailable = 1;
    vertudo_colecao(&pasta);
    assert(genTem() && genN == 2); // All/None stripped when optional
    assert(!strcmp(genOps[0], "Action") && !strcmp(genOps[1], "Comedy"));

    requiredGenre = 1; fontes[0].genre[0] = 0;
    vertudo_colecao(&pasta);
    assert(genTem() && genN == 4 && genSel == 0);
    assert(!strcmp(openedGenre, "None")); // raw "None" kept in URL
    assert(!strcmp(genRotulo(), i18n("Todos"))); // UI renders normalized "Todos"

    // Single required option hides chip while still passing required value
    singleNone = 1;
    vertudo_colecao(&pasta);
    assert(!genTem() && genAtivo && !strcmp(openedGenre, "None"));
    singleNone = 0; includeNone = 0;

    // Catalog "Ver tudo" (collection == NULL) enables genre chip & applies filter
    requiredGenre = 0; optionsAvailable = 1;
    vertudo_abrir("https://other.example", "movie", "trending", "Trending");
    assert(!collection && genTem() && genSel == -1);
    tabFocus = 3; e.key.keysym.sym = SDLK_RETURN; vertudo_evento(&e);
    assert(genSel == 0 && !strcmp(openedGenre, "Action"));

    // Empty grid must NOT trap focus on DOWN
    tabFocus = 3; testItemCount = 0;
    e.key.keysym.sym = SDLK_DOWN; vertudo_evento(&e);
    assert(tabFocus == 3);
    testItemCount = 2;
    vertudo_evento(&e);
    assert(tabFocus == 0);

    // LEFT at leftmost boundary opens sidebar
    tabFocus = 3; genSel = -1; (void)vertudo_pediu_menu();
    e.key.keysym.sym = SDLK_LEFT; vertudo_evento(&e);
    assert(vertudo_pediu_menu());
  }
  // URLs com o mesmo prefixo de 299 bytes identificam manifestos distintos.
  char baseLonga[368] = "https://long.example/", outraBase[368];
  size_t inicio = strlen(baseLonga);
  memset(baseLonga + inicio, 'x', sizeof baseLonga - inicio - 1);
  memcpy(outraBase, baseLonga, sizeof outraBase);
  outraBase[sizeof outraBase - 2] = 'y';
  registrarManifestoGenero(baseLonga, "Action");
  registrarManifestoGenero(outraBase, "Comedy");
  generoReal = 1;
  vertudo_abrir(baseLonga, "movie", "long-url", "Long URL");
  assert(!collection && genTem() && genN == 1 && genSel == -1);
  tabFocus = 3; e.key.keysym.sym = SDLK_RETURN; vertudo_evento(&e);
  assert(!strcmp(openedGenre, "Action") && !strcmp(openedBase, baseLonga) && openedPage == 0);
  vertudo_abrir(outraBase, "movie", "long-url", "Long URL");
  assert(genTem() && genN == 1 && genSel == -1);
  tabFocus = 3; e.key.keysym.sym = SDLK_RETURN; vertudo_evento(&e);
  assert(!strcmp(openedGenre, "Comedy") && !strcmp(openedBase, outraBase) && openedPage == 0);
  puts("colecao_genero: manifestos e recarga com URLs distintas de 367 bytes: PASS");
  puts("colecao_genero: PASS");
  return 0;
}
