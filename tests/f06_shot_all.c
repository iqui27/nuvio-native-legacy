/* Fluxo 06 (Biblioteca, Listas, Teclado, Menus, Salvos Dock D1, Ver Tudo):
 * Harness deterministico headless 1920x1080 (Xvfb + Mesa GLES2), sem conta/rede
 * real, renderizando o codigo real de producao (biblioteca.c, salvospainel.c,
 * vertudo.c, teclado.c, ctxmenu.c, modal06.c).
 *
 * Uso: bash tests/f06_shot_all.sh [dir-saida]
 */
#include "agenda.h"
#include "ajustes.h"
#include "avisos.h"
#include "biblioteca.h"
#include "catalogo.h"
#include "colecoes.h"
#include "ctxmenu.h"
#include "dados.h"
#include "descoberta.h"
#include "extras.h"
#include "gfx.h"
#include "gl_compat.h"
#include "home.h"
#include "layout.h"
#include "listas.h"
#include "listasescrita.h"
#include "menu.h"
#include "recomenda.h"
#include "salvos.h"
#include "salvospainel.h"
#include "socialvis.h"
#include "teclado.h"
#include "tex_cache.h"
#include "text.h"
#include "trakt.h"
#include "vertudo.h"

#include <SDL2/SDL.h>
#include <SDL2/SDL_image.h>
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>

/* --------------------------------------------------------------------------
 * Wrappers de linker (--wrap=...) para determinismo total 100% offline.
 * -------------------------------------------------------------------------- */
static int g_trakt_ativo = 1;
static int g_trakt_recusada = 0;
static int g_mdb_chave = 0;
static int g_reduzido = 0;
static DescWatchlistEstado g_wl_estado = DESC_WATCHLIST_OK;
static unsigned g_wl_ok_ms = 60000u;
static int g_wl_http = 0;

static int g_vt_ativo = 0;
static CatItem g_vt_itens[24];
static int g_vt_n = 0;
static unsigned g_vt_rev = 1u;

static int g_rec_ativo = 1;
static RecContato g_rec_contatos[4];
static int g_rec_n_contatos = 0;
static RecItem g_rec_itens[3];
static int g_rec_n_itens = 0;
static RecPessoa g_rec_pedidos[2];
static int g_rec_n_pedidos = 0;
static RecSugestao g_rec_sugs[2];
static int g_rec_n_sugs = 0;

static AgItem g_ag_itens[6];
static int g_ag_n = 0;
static int g_ag_ver = 1;

static int g_lst_intercept = 0;
static int g_lst_itens_carregando = 0;
static int g_avisos_congelar = 0;

int __real_trakt_ativo(void);
int __wrap_trakt_ativo(void) { return g_trakt_ativo; }
int __real_trakt_recusada(void);
int __wrap_trakt_recusada(void) { return g_trakt_recusada; }
int __real_extras_mdblist_tem_chave(void);
int __wrap_extras_mdblist_tem_chave(void) { return g_mdb_chave; }
int __real_ajustes_animacoes_reduzidas(void);
int __wrap_ajustes_animacoes_reduzidas(void) { return g_reduzido; }

DescWatchlistEstado __real_desc_watchlist_estado(unsigned *ultimoOk,
                                                 unsigned long long *pedido,
                                                 int *falhaHttp);
DescWatchlistEstado __wrap_desc_watchlist_estado(unsigned *ultimoOk,
                                                 unsigned long long *pedido,
                                                 int *falhaHttp) {
  if (ultimoOk) *ultimoOk = g_wl_ok_ms;
  if (pedido) *pedido = 1ull;
  if (falhaHttp) *falhaHttp = g_wl_http;
  return g_wl_estado;
}
void __real_desc_repetir_silencioso(void);
void __wrap_desc_repetir_silencioso(void) {}

int __real_desc_vertudo_n(void);
int __wrap_desc_vertudo_n(void) { return g_vt_ativo ? g_vt_n : __real_desc_vertudo_n(); }
int __real_desc_vertudo_n_bruto(void);
int __wrap_desc_vertudo_n_bruto(void) { return g_vt_ativo ? g_vt_n : __real_desc_vertudo_n_bruto(); }
int __real_desc_vertudo_item(int i, CatItem *dst);
int __wrap_desc_vertudo_item(int i, CatItem *dst) {
  if (!g_vt_ativo) return __real_desc_vertudo_item(i, dst);
  if (i < 0 || i >= g_vt_n || !dst) return 0;
  *dst = g_vt_itens[i];
  return 1;
}
int __real_desc_vertudo_carregando(void);
int __wrap_desc_vertudo_carregando(void) { return g_vt_ativo ? 0 : __real_desc_vertudo_carregando(); }
int __real_desc_vertudo_fim(void);
int __wrap_desc_vertudo_fim(void) { return g_vt_ativo ? 1 : __real_desc_vertudo_fim(); }
int __real_desc_vertudo_erro(void);
int __wrap_desc_vertudo_erro(void) { return g_vt_ativo ? 0 : __real_desc_vertudo_erro(); }
unsigned __real_desc_vertudo_revisao(void);
unsigned __wrap_desc_vertudo_revisao(void) { return g_vt_ativo ? g_vt_rev : __real_desc_vertudo_revisao(); }
void __real_desc_vertudo_filtro_desde(const char *base, const char *tipo,
                                      const char *catId, const char *genre, int pagina);
void __wrap_desc_vertudo_filtro_desde(const char *base, const char *tipo,
                                      const char *catId, const char *genre, int pagina) {
  if (g_vt_ativo) { g_vt_rev++; return; }
  __real_desc_vertudo_filtro_desde(base, tipo, catId, genre, pagina);
}
void __real_desc_vertudo_fonte_desde(const ColSource *s, int pagina);
void __wrap_desc_vertudo_fonte_desde(const ColSource *s, int pagina) {
  if (g_vt_ativo) { g_vt_rev++; return; }
  __real_desc_vertudo_fonte_desde(s, pagina);
}
void __real_desc_vertudo_mais(void);
void __wrap_desc_vertudo_mais(void) {
  if (!g_vt_ativo) __real_desc_vertudo_mais();
}
int __real_desc_genero_opcoes(const char *base, const char *tipo, const char *id,
                              char (*out)[128], int max);
int __wrap_desc_genero_opcoes(const char *base, const char *tipo, const char *id,
                              char (*out)[128], int max) {
  if (!g_vt_ativo) return __real_desc_genero_opcoes(base, tipo, id, out, max);
  static const char *const GEN_FX[] = {
    "Ficção Científica", "Drama", "Ação", "Suspense", "Aventura", "Crime"
  };
  int n = (int)(sizeof GEN_FX / sizeof GEN_FX[0]);
  if (n > max) n = max;
  for (int i = 0; i < n; i++) snprintf(out[i], 128, "%s", GEN_FX[i]);
  return n;
}

int __real_recomenda_ativo(void);
int __wrap_recomenda_ativo(void) { return g_rec_ativo; }
int __real_recomenda_aparecer(void);
int __wrap_recomenda_aparecer(void) { return 1; }
int __real_recomenda_alcance(void);
int __wrap_recomenda_alcance(void) { return 2; }
void __real_recomenda_pedir_agora(void);
void __wrap_recomenda_pedir_agora(void) {}
void __real_recomenda_feed_pedir(void);
void __wrap_recomenda_feed_pedir(void) {}
int __real_recomenda_contatos(RecContato *saida, int max);
int __wrap_recomenda_contatos(RecContato *saida, int max) {
  int n = g_rec_n_contatos < max ? g_rec_n_contatos : max;
  if (saida && n > 0) memcpy(saida, g_rec_contatos, (size_t)n * sizeof *saida);
  return n;
}
int __real_recomenda_n_itens(void);
int __wrap_recomenda_n_itens(void) { return g_rec_n_itens; }
int __real_recomenda_item(int i, RecItem *saida);
int __wrap_recomenda_item(int i, RecItem *saida) {
  if (i < 0 || i >= g_rec_n_itens || !saida) return 0;
  *saida = g_rec_itens[i];
  return 1;
}
int __real_recomenda_n_pedidos(void);
int __wrap_recomenda_n_pedidos(void) { return g_rec_n_pedidos; }
int __real_recomenda_pedido(int i, RecPessoa *saida);
int __wrap_recomenda_pedido(int i, RecPessoa *saida) {
  if (i < 0 || i >= g_rec_n_pedidos || !saida) return 0;
  *saida = g_rec_pedidos[i];
  return 1;
}
int __real_recomenda_n_sugestoes(void);
int __wrap_recomenda_n_sugestoes(void) { return g_rec_n_sugs; }
int __real_recomenda_sugestao(int i, RecSugestao *saida);
int __wrap_recomenda_sugestao(int i, RecSugestao *saida) {
  if (i < 0 || i >= g_rec_n_sugs || !saida) return 0;
  *saida = g_rec_sugs[i];
  return 1;
}

int __real_agenda_montar(void);
int __wrap_agenda_montar(void) { return g_ag_n; }
void __real_agenda_atualizar_seguidas(void);
void __wrap_agenda_atualizar_seguidas(void) {}
int __real_agenda_n(void);
int __wrap_agenda_n(void) { return g_ag_n; }
const AgItem *__real_agenda_lista(int i);
const AgItem *__wrap_agenda_lista(int i) {
  if (i < 0 || i >= g_ag_n) return NULL;
  return &g_ag_itens[i];
}
int __real_agenda_versao(void);
int __wrap_agenda_versao(void) { return g_ag_ver; }

void __real_lst_pedir(int fonte);
void __wrap_lst_pedir(int fonte) {
  if (g_lst_intercept) {
    if (fonte == LST_MDB) __real_lst_pedir(LST_MDB);
    return;
  }
  __real_lst_pedir(fonte);
}
void __real_lst_abrir(const LstLista *l, const char *midia);
void __wrap_lst_abrir(const LstLista *l, const char *midia) {
  if (g_lst_intercept) return;
  __real_lst_abrir(l, midia);
}
void __real_lst_buscar(const char *termo);
void __wrap_lst_buscar(const char *termo) {
  if (g_lst_intercept) return;
  __real_lst_buscar(termo);
}
int __real_lst_itens_carregando(void);
int __wrap_lst_itens_carregando(void) {
  if (g_lst_itens_carregando) return 1;
  return __real_lst_itens_carregando();
}
void __real_avisos_marcar_lidos(void);
void __wrap_avisos_marcar_lidos(void) {
  if (g_avisos_congelar) return;
  __real_avisos_marcar_lidos();
}

/* --------------------------------------------------------------------------
 * Dados sinteticos deterministicos (100% locais com arte deploy/app/art).
 * -------------------------------------------------------------------------- */
typedef struct {
  const char *imdb;
  const char *tipo;
  const char *titulo;
  const char *genero;
  const char *meta;
  const char *sinopse;
  int posterIdx;
  int nota;
  int progresso;
  int restanteMin;
  int visto;
  int naLista;
  int epT, epE;
  const char *epNome;
} FxTitulo;

static const FxTitulo FX_TITULOS[] = {
  { "tt0816692", "movie",  "Interestelar",            "Ficção Científica · Drama", "2014 · 2h 49m",
    "Uma equipe de exploradores viaja através de um buraco de minhoca no espaço em busca de um novo lar para a humanidade.",
    0, 87, 0,  0,  0, 1, 0, 0, "" },
  { "tt1160419", "movie",  "Duna",                    "Ficção Científica · Aventura", "2021 · 2h 35m",
    "Paul Atreides viaja para o planeta mais perigoso do universo para proteger o futuro de sua família e de seu povo.",
    1, 80, 62, 58, 0, 1, 0, 0, "" },
  { "tt1856101", "movie",  "Blade Runner 2049",       "Ficção Científica · Mistério", "2017 · 2h 44m",
    "Um novo caçador de androides desenterra um segredo capaz de mergulhar o que resta da sociedade no caos.",
    2, 80, 0,  0,  1, 1, 0, 0, "" },
  { "tt2543164", "movie",  "A Chegada",               "Ficção Científica · Drama", "2016 · 1h 56m",
    "Uma linguista é recrutada para se comunicar com visitantes extraterrestres antes que uma guerra global comece.",
    3, 79, 44, 65, 0, 1, 0, 0, "" },
  { "tt0903747", "series", "Breaking Bad",            "Crime · Drama", "2008 · 5 temporadas",
    "Um professor de química diagnosticado com câncer se junta a um ex-aluno para garantir o futuro da família.",
    4, 95, 74, 14, 0, 1, 3, 7, "Um Minuto" },
  { "tt11280740", "series", "Ruptura",                "Suspense · Ficção Científica", "2022 · 2 temporadas",
    "Funcionários de uma corporação passam por um procedimento que separa cirurgicamente memórias de trabalho e vida pessoal.",
    5, 87, 38, 31, 0, 1, 2, 4, "Vale do Vazio" },
  { "tt1375666", "movie",  "A Origem",                "Ação · Ficção Científica", "2010 · 2h 28m",
    "Um ladrão especializado em extrair segredos do subconsciente recebe a missão inversa de plantar uma ideia.",
    6, 88, 0,  0,  1, 1, 0, 0, "" },
  { "tt0133093", "movie",  "Matrix",                  "Ação · Ficção Científica", "1999 · 2h 16m",
    "Um programador descobre que a realidade é uma simulação construída por máquinas e se une à resistência.",
    7, 87, 0,  0,  1, 1, 0, 0, "" },
  { "tt15398776", "movie", "Oppenheimer",             "Biografia · Drama", "2023 · 3h 00m",
    "A história do físico teórico que liderou o Projeto Manhattan durante a Segunda Guerra Mundial.",
    8, 83, 28, 129, 0, 1, 0, 0, "" },
  { "tt6751668", "movie",  "Parasita",                "Suspense · Drama", "2019 · 2h 12m",
    "Uma família sem emprego se infiltra pouco a pouco na rotina de uma residência milionária em Seul.",
    9, 85, 0,  0,  1, 1, 0, 0, "" },
  { "tt0468569", "movie",  "Batman: O Cavaleiro das Trevas", "Ação · Crime", "2008 · 2h 32m",
    "Quando uma nova ameaça conhecida como Coringa espalha caos em Gotham, Batman enfrenta seu maior dilema.",
    10, 90, 0, 0,  1, 1, 0, 0, "" },
  { "tt0111161", "movie",  "Um Sonho de Liberdade",   "Drama", "1994 · 2h 22m",
    "Condenado injustamente, um banqueiro constrói uma amizade duradoura e encontra esperança dentro da prisão.",
    11, 93, 0, 0,  1, 1, 0, 0, "" },
  { "tt3581920", "series", "The Last of Us",          "Drama · Aventura", "2023 · 2 temporadas",
    "Vinte anos após o colapso da civilização, um sobrevivente escolta uma jovem por um país devastado.",
    12, 87, 55, 24, 0, 1, 1, 5, "Resistir e Sobreviver" },
  { "tt0470752", "movie",  "Ex Machina",              "Ficção Científica · Suspense", "2014 · 1h 48m",
    "Um jovem programador é convidado para avaliar as qualidades humanas de uma inteligência artificial avançada.",
    13, 77, 0, 0,  0, 1, 0, 0, "" },
  { "tt2582802", "movie",  "Whiplash",                "Drama · Música", "2014 · 1h 46m",
    "Um baterista determinado enfrenta os métodos implacáveis de um maestro exigente em busca da perfeição.",
    14, 85, 0, 0,  1, 1, 0, 0, "" },
  { "tt0120737", "movie",  "O Senhor dos Anéis: A Sociedade do Anel", "Fantasia · Aventura", "2001 · 2h 58m",
    "Um jovem hobbit e oito companheiros partem em uma jornada para destruir o Um Anel em Mordor.",
    15, 89, 19, 144, 0, 1, 0, 0, "" },
};
#define N_FX_TITULOS ((int)(sizeof FX_TITULOS / sizeof FX_TITULOS[0]))

static SDL_Window *g_win;
static Uint32 g_clock = 10000u;
static const char *g_dir_dados;
static const char *g_dir_out;
static int g_shots_saved;

static void preencherCatItem(CatItem *ci, const FxTitulo *fx) {
  memset(ci, 0, sizeof *ci);
  snprintf(ci->imdb, sizeof ci->imdb, "%s", fx->imdb);
  snprintf(ci->tipo, sizeof ci->tipo, "%s", fx->tipo);
  snprintf(ci->titulo, sizeof ci->titulo, "%s", fx->titulo);
  snprintf(ci->genero, sizeof ci->genero, "%s", fx->genero);
  snprintf(ci->meta, sizeof ci->meta, "%s", fx->meta);
  snprintf(ci->sinopse, sizeof ci->sinopse, "%s", fx->sinopse);
  snprintf(ci->poster, sizeof ci->poster, "deploy/app/art/poster/%02d.jpg", fx->posterIdx % 30);
  snprintf(ci->backdrop, sizeof ci->backdrop, "deploy/app/art/%02d.jpg", fx->posterIdx % 30);
  ci->nota = fx->nota;
  ci->progresso = fx->progresso;
  ci->restanteMin = fx->restanteMin;
  ci->naLista = fx->naLista;
  ci->listaFontes = fx->naLista ? (1u | 2u) : 0u; /* Nuvio + Trakt */
  ci->fontes = fx->naLista ? (CAT_FONTE_NUVIO | CAT_FONTE_TRAKT) : 0;
  ci->temporada = fx->epT;
  ci->episodio = fx->epE;
  snprintf(ci->nomeEpisodio, sizeof ci->nomeEpisodio, "%s", fx->epNome);
}

static void salvarPng(const char *nome) {
  char path[1024];
  unsigned char *pix = malloc(1920 * 1080 * 4);
  SDL_Surface *s = SDL_CreateRGBSurfaceWithFormat(0, 1920, 1080, 32, SDL_PIXELFORMAT_RGBA32);
  assert(pix && s);
  glFinish();
  glReadPixels(0, 0, 1920, 1080, GL_RGBA, GL_UNSIGNED_BYTE, pix);
  for (int y = 0; y < 1080; y++)
    memcpy((char *)s->pixels + y * s->pitch, pix + (1079 - y) * 1920 * 4, 1920 * 4);
  snprintf(path, sizeof path, "%s/%s.png", g_dir_out, nome);
  assert(IMG_SavePNG(s, path) == 0);
  SDL_FreeSurface(s);
  free(pix);
  g_shots_saved++;
  printf("[f06-shot] %s\n", path);
  fflush(stdout);
}

static void quadroInicio(void) {
  SDL_PumpEvents();
  tex_bombear(16);
  txt_novo_quadro();
  tex_novo_quadro();
  gfx_novo_quadro();
  gfx_sem_recorte();
  glClearColor(NV_COR_FUNDO_R, NV_COR_FUNDO_G, NV_COR_FUNDO_B, 1.0f);
  glClear(GL_COLOR_BUFFER_BIT);
}

static void quadroFim(void) {
  SDL_GL_SwapWindow(g_win);
}

static void teclaBib(SDL_Keycode sym) {
  SDL_Event e = {0};
  e.type = SDL_KEYDOWN; e.key.keysym.sym = sym;
  biblioteca_evento(&e);
  e.type = SDL_KEYUP;
  biblioteca_evento(&e);
}

static void teclaVt(SDL_Keycode sym) {
  SDL_Event e = {0};
  e.type = SDL_KEYDOWN; e.key.keysym.sym = sym;
  vertudo_evento(&e);
  e.type = SDL_KEYUP;
  vertudo_evento(&e);
}

static void teclaSp(SDL_Keycode sym) {
  SDL_Event e = {0};
  e.type = SDL_KEYDOWN; e.key.keysym.sym = sym;
  spainel_evento(&e);
  e.type = SDL_KEYUP;
  spainel_evento(&e);
}

static void rodarBib(int quadros, int comCtx, int comTec) {
  for (int i = 0; i < quadros; i++) {
    g_clock += 16u;
    biblioteca_atualizar(1.0f / 60.0f, g_clock);
    if (comCtx) ctx_atualizar(1.0f / 60.0f, g_clock);
    if (comTec) teclado_atualizar(1.0f / 60.0f, g_clock);
    quadroInicio();
    biblioteca_desenhar(g_clock);
    if (comCtx && ctx_aberto()) ctx_desenhar(g_clock);
    if (comTec && teclado_aberto()) teclado_desenhar(g_clock);
    quadroFim();
  }
}

static void capturarBib(const char *nome, int quadros, int comCtx, int comTec) {
  for (int i = 0; i < quadros; i++) {
    g_clock += 16u;
    biblioteca_atualizar(1.0f / 60.0f, g_clock);
    if (comCtx) ctx_atualizar(1.0f / 60.0f, g_clock);
    if (comTec) teclado_atualizar(1.0f / 60.0f, g_clock);
    quadroInicio();
    biblioteca_desenhar(g_clock);
    if (comCtx && ctx_aberto()) ctx_desenhar(g_clock);
    if (comTec && teclado_aberto()) teclado_desenhar(g_clock);
    if (i == quadros - 1) salvarPng(nome);
    quadroFim();
  }
}

static void desenharBibFundo(void *ctx) {
  Uint32 agora = *(const Uint32 *)ctx;
  biblioteca_desenhar(agora);
}

static void capturarSalvos(const char *nome, int quadros) {
  for (int i = 0; i < quadros; i++) {
    g_clock += 16u;
    ctx_atualizar(1.0f / 60.0f, g_clock);
    biblioteca_atualizar(1.0f / 60.0f, g_clock);
    spainel_atualizar(1.0f / 60.0f, g_clock);
    quadroInicio();
    spainel_fundo(1, cat_revisao(), desenharBibFundo, &g_clock);
    spainel_desenhar(g_clock);
    if (i == quadros - 1) salvarPng(nome);
    quadroFim();
  }
}

static void capturarVertudo(const char *nome, int quadros) {
  for (int i = 0; i < quadros; i++) {
    g_clock += 16u;
    vertudo_atualizar(1.0f / 60.0f, g_clock);
    quadroInicio();
    vertudo_desenhar(g_clock);
    if (i == quadros - 1) salvarPng(nome);
    quadroFim();
  }
}

static void semearCatalogoCompleto(void) {
  static CatItem itens[N_FX_TITULOS];
  static CatFileira fils[2];
  salvos_esquecer();
  for (int i = 0; i < N_FX_TITULOS; i++) preencherCatItem(&itens[i], &FX_TITULOS[i]);
  memset(fils, 0, sizeof fils);
  snprintf(fils[0].chave, sizeof fils[0].chave, "continue_watching");
  snprintf(fils[0].titulo, sizeof fils[0].titulo, "Continuar assistindo");
  snprintf(fils[0].tipo, sizeof fils[0].tipo, "movie");
  snprintf(fils[0].catId, sizeof fils[0].catId, "cw");
  fils[0].ini = 0; fils[0].n = 8;
  snprintf(fils[1].chave, sizeof fils[1].chave, "cinemeta_movie_popular");
  snprintf(fils[1].titulo, sizeof fils[1].titulo, "Em alta na semana");
  snprintf(fils[1].tipo, sizeof fils[1].tipo, "movie");
  snprintf(fils[1].catId, sizeof fils[1].catId, "popular");
  fils[1].ini = 8; fils[1].n = N_FX_TITULOS - 8;
  cat_definir_tudo(itens, N_FX_TITULOS, fils, 2);

  /* Salvos locais + marcas no catalogo. */
  for (int i = 0; i < N_FX_TITULOS; i++) {
    if (FX_TITULOS[i].naLista) {
      salvos_definir(&itens[i], 1);
      cat_definir_na_lista_na_fonte_imdb(itens[i].imdb, 1, 0);
      cat_definir_na_lista_na_fonte_imdb(itens[i].imdb, 1, 1);
    }
  }

  /* Historico de assistidos (B1-04): filmes marcados como vistos no Trakt. */
  const char *watchedJson =
      "["
      "{\"plays\":1,\"last_watched_at\":\"2026-12-10T21:00:00.000Z\",\"movie\":{\"title\":\"Blade Runner 2049\",\"year\":2017,\"ids\":{\"imdb\":\"tt1856101\"}}},"
      "{\"plays\":1,\"last_watched_at\":\"2026-12-09T20:00:00.000Z\",\"movie\":{\"title\":\"A Origem\",\"year\":2010,\"ids\":{\"imdb\":\"tt1375666\"}}},"
      "{\"plays\":2,\"last_watched_at\":\"2026-12-08T19:00:00.000Z\",\"movie\":{\"title\":\"Matrix\",\"year\":1999,\"ids\":{\"imdb\":\"tt0133093\"}}},"
      "{\"plays\":1,\"last_watched_at\":\"2026-12-07T22:00:00.000Z\",\"movie\":{\"title\":\"Parasita\",\"year\":2019,\"ids\":{\"imdb\":\"tt6751668\"}}},"
      "{\"plays\":1,\"last_watched_at\":\"2026-12-06T21:30:00.000Z\",\"movie\":{\"title\":\"Batman: O Cavaleiro das Trevas\",\"year\":2008,\"ids\":{\"imdb\":\"tt0468569\"}}},"
      "{\"plays\":1,\"last_watched_at\":\"2026-12-05T20:15:00.000Z\",\"movie\":{\"title\":\"Um Sonho de Liberdade\",\"year\":1994,\"ids\":{\"imdb\":\"tt0111161\"}}},"
      "{\"plays\":1,\"last_watched_at\":\"2026-12-04T19:45:00.000Z\",\"movie\":{\"title\":\"Whiplash\",\"year\":2014,\"ids\":{\"imdb\":\"tt2582802\"}}}"
      "]";
  trakt_ler_filmes_vistos(watchedJson);
}

static void semearListasTrakt(void) {
  const char *json =
      "["
      "  {\"name\":\"Fim de semana\",\"description\":\"Ficção científica e suspense para ver sem pressa.\",\"privacy\":\"private\","
      "   \"item_count\":12,\"likes\":18,\"user\":{\"username\":\"curador\",\"ids\":{\"slug\":\"curador\"}},"
      "   \"ids\":{\"trakt\":101,\"slug\":\"fim-de-semana\"}},"
      "  {\"name\":\"Clássicos Sci-Fi\",\"description\":\"Obras marcantes do gênero para revisitar sempre.\",\"privacy\":\"public\","
      "   \"item_count\":12,\"likes\":92,\"user\":{\"username\":\"curador\",\"ids\":{\"slug\":\"curador\"}},"
      "   \"ids\":{\"trakt\":202,\"slug\":\"classicos-scifi\"}},"
      "  {\"name\":\"Noite de Suspense\",\"description\":\"Thrillers intensos com fotografia sombria.\",\"privacy\":\"private\","
      "   \"item_count\":9,\"likes\":7,\"user\":{\"username\":\"curador\",\"ids\":{\"slug\":\"curador\"}},"
      "   \"ids\":{\"trakt\":303,\"slug\":\"noite-de-suspense\"}},"
      "  {\"name\":\"Maratona de Séries\",\"description\":\"Temporadas curtas para devorar no feriado.\",\"privacy\":\"public\","
      "   \"item_count\":16,\"likes\":41,\"user\":{\"username\":\"curador\",\"ids\":{\"slug\":\"curador\"}},"
      "   \"ids\":{\"trakt\":404,\"slug\":\"maratona-series\"}},"
      "  {\"name\":\"Lista Nova\",\"description\":\"Ainda sem títulos adicionados.\",\"privacy\":\"private\","
      "   \"item_count\":0,\"likes\":0,\"user\":{\"username\":\"curador\",\"ids\":{\"slug\":\"curador\"}},"
      "   \"ids\":{\"trakt\":505,\"slug\":\"lista-nova\"}}"
      "]";
  assert(lst_ler_trakt(json, LST_JS_MINHAS) == 5);
}

static void semearItensListaAberta(int n) {
  static CatItem items[12];
  static DescItemLista extras[12];
  if (n <= 0) {
    lst_teste_itens(NULL, 0);
    lst_teste_extras(NULL, 0);
    return;
  }
  if (n > 12) n = 12;
  for (int i = 0; i < n; i++) {
    preencherCatItem(&items[i], &FX_TITULOS[i % N_FX_TITULOS]);
    memset(&extras[i], 0, sizeof extras[i]);
    extras[i].itemId = 1001 + i;
    extras[i].rank = i + 1;
    extras[i].entrouMs = 1765000000000LL + (long long)i * 86400000LL;
  }
  lst_teste_itens(items, n);
  lst_teste_extras(extras, n);
}

static void semearSocialEAgenda(void) {
  long long agora = (long long)time(NULL);
  /* Contatos (Amigos B7-03). */
  g_rec_n_contatos = 3;
  memset(g_rec_contatos, 0, sizeof g_rec_contatos);
  snprintf(g_rec_contatos[0].id, sizeof g_rec_contatos[0].id, "nuvio:marina");
  snprintf(g_rec_contatos[0].nome, sizeof g_rec_contatos[0].nome, "Marina Costa");
  snprintf(g_rec_contatos[0].apelido, sizeof g_rec_contatos[0].apelido, "marina");
  snprintf(g_rec_contatos[0].avatar, sizeof g_rec_contatos[0].avatar, "deploy/app/art/elenco/00_0.jpg");
  snprintf(g_rec_contatos[0].origem, sizeof g_rec_contatos[0].origem, "trakt");

  snprintf(g_rec_contatos[1].id, sizeof g_rec_contatos[1].id, "nuvio:rafael");
  snprintf(g_rec_contatos[1].nome, sizeof g_rec_contatos[1].nome, "Rafael Lima");
  snprintf(g_rec_contatos[1].apelido, sizeof g_rec_contatos[1].apelido, "rafa");
  snprintf(g_rec_contatos[1].avatar, sizeof g_rec_contatos[1].avatar, "deploy/app/art/elenco/00_1.jpg");
  snprintf(g_rec_contatos[1].origem, sizeof g_rec_contatos[1].origem, "nuvio");

  snprintf(g_rec_contatos[2].id, sizeof g_rec_contatos[2].id, "nuvio:clara");
  snprintf(g_rec_contatos[2].nome, sizeof g_rec_contatos[2].nome, "Clara Mendes");
  snprintf(g_rec_contatos[2].apelido, sizeof g_rec_contatos[2].apelido, "claram");
  snprintf(g_rec_contatos[2].avatar, sizeof g_rec_contatos[2].avatar, "deploy/app/art/elenco/00_2.jpg");
  snprintf(g_rec_contatos[2].origem, sizeof g_rec_contatos[2].origem, "trakt");

  /* Recomendacoes recebidas (Amigos B7-03). */
  g_rec_n_itens = 2;
  memset(g_rec_itens, 0, sizeof g_rec_itens);
  g_rec_itens[0].id = 101; g_rec_itens[0].criado = agora - 3600;
  snprintf(g_rec_itens[0].de, sizeof g_rec_itens[0].de, "nuvio:marina");
  snprintf(g_rec_itens[0].deNome, sizeof g_rec_itens[0].deNome, "Marina Costa");
  snprintf(g_rec_itens[0].deAvatar, sizeof g_rec_itens[0].deAvatar, "deploy/app/art/elenco/00_0.jpg");
  snprintf(g_rec_itens[0].imdb, sizeof g_rec_itens[0].imdb, "tt1160419");
  snprintf(g_rec_itens[0].tipo, sizeof g_rec_itens[0].tipo, "movie");
  snprintf(g_rec_itens[0].titulo, sizeof g_rec_itens[0].titulo, "Duna");
  snprintf(g_rec_itens[0].poster, sizeof g_rec_itens[0].poster, "deploy/app/art/poster/01.jpg");
  snprintf(g_rec_itens[0].ano, sizeof g_rec_itens[0].ano, "2021");
  g_rec_itens[0].modelo = -1;
  snprintf(g_rec_itens[0].texto, sizeof g_rec_itens[0].texto, "Trilha sonora incrível na TV");
  g_rec_itens[0].nota = 80;

  g_rec_itens[1].id = 102; g_rec_itens[1].criado = agora - 86400;
  snprintf(g_rec_itens[1].de, sizeof g_rec_itens[1].de, "nuvio:rafael");
  snprintf(g_rec_itens[1].deNome, sizeof g_rec_itens[1].deNome, "Rafael Lima");
  snprintf(g_rec_itens[1].deAvatar, sizeof g_rec_itens[1].deAvatar, "deploy/app/art/elenco/00_1.jpg");
  snprintf(g_rec_itens[1].imdb, sizeof g_rec_itens[1].imdb, "tt11280740");
  snprintf(g_rec_itens[1].tipo, sizeof g_rec_itens[1].tipo, "series");
  snprintf(g_rec_itens[1].titulo, sizeof g_rec_itens[1].titulo, "Ruptura");
  snprintf(g_rec_itens[1].poster, sizeof g_rec_itens[1].poster, "deploy/app/art/poster/05.jpg");
  snprintf(g_rec_itens[1].ano, sizeof g_rec_itens[1].ano, "2022");
  g_rec_itens[1].modelo = -1;
  snprintf(g_rec_itens[1].texto, sizeof g_rec_itens[1].texto, "Episódio 4 vai te prender");
  g_rec_itens[1].nota = 87;

  /* Pedido de amizade pendente. */
  g_rec_n_pedidos = 1;
  memset(g_rec_pedidos, 0, sizeof g_rec_pedidos);
  snprintf(g_rec_pedidos[0].pub, sizeof g_rec_pedidos[0].pub, "pub_lucas");
  snprintf(g_rec_pedidos[0].apelido, sizeof g_rec_pedidos[0].apelido, "Lucas Dias");
  snprintf(g_rec_pedidos[0].avatar, sizeof g_rec_pedidos[0].avatar, "deploy/app/art/elenco/00_3.jpg");
  snprintf(g_rec_pedidos[0].relacao, sizeof g_rec_pedidos[0].relacao, "recebido");
  g_rec_pedidos[0].emComum = 14;

  /* Feed de Atividade (B7-02). */
  SvEvento ev[4];
  memset(ev, 0, sizeof ev);
  snprintf(ev[0].pessoaId, sizeof ev[0].pessoaId, "nuvio:marina");
  snprintf(ev[0].pessoaNome, sizeof ev[0].pessoaNome, "Marina Costa");
  snprintf(ev[0].pessoaAvatar, sizeof ev[0].pessoaAvatar, "deploy/app/art/elenco/00_0.jpg");
  ev[0].fonte = SV_FONTE_NUVIO; ev[0].acao = SV_AGORA; ev[0].reacao = SV_REAC_NADA;
  snprintf(ev[0].imdb, sizeof ev[0].imdb, "tt11280740");
  snprintf(ev[0].tipo, sizeof ev[0].tipo, "series");
  snprintf(ev[0].titulo, sizeof ev[0].titulo, "Ruptura");
  snprintf(ev[0].poster, sizeof ev[0].poster, "deploy/app/art/poster/05.jpg");
  ev[0].temporada = 2; ev[0].episodio = 4; ev[0].pct = 62; ev[0].restanteMin = 19;
  ev[0].quando = agora - 120;

  snprintf(ev[1].pessoaId, sizeof ev[1].pessoaId, "nuvio:rafael");
  snprintf(ev[1].pessoaNome, sizeof ev[1].pessoaNome, "Rafael Lima");
  snprintf(ev[1].pessoaAvatar, sizeof ev[1].pessoaAvatar, "deploy/app/art/elenco/00_1.jpg");
  ev[1].fonte = SV_FONTE_TRAKT; ev[1].acao = SV_FIM; ev[1].reacao = SV_REAC_GOSTOU;
  snprintf(ev[1].imdb, sizeof ev[1].imdb, "tt0816692");
  snprintf(ev[1].tipo, sizeof ev[1].tipo, "movie");
  snprintf(ev[1].titulo, sizeof ev[1].titulo, "Interestelar");
  snprintf(ev[1].poster, sizeof ev[1].poster, "deploy/app/art/poster/00.jpg");
  ev[1].pct = 100; ev[1].restanteMin = -1; ev[1].quando = agora - 3400;

  snprintf(ev[2].pessoaId, sizeof ev[2].pessoaId, "nuvio:clara");
  snprintf(ev[2].pessoaNome, sizeof ev[2].pessoaNome, "Clara Mendes");
  snprintf(ev[2].pessoaAvatar, sizeof ev[2].pessoaAvatar, "deploy/app/art/elenco/00_2.jpg");
  ev[2].fonte = SV_FONTE_TRAKT; ev[2].acao = SV_AVALIOU; ev[2].reacao = SV_REAC_GOSTOU;
  snprintf(ev[2].imdb, sizeof ev[2].imdb, "tt2543164");
  snprintf(ev[2].tipo, sizeof ev[2].tipo, "movie");
  snprintf(ev[2].titulo, sizeof ev[2].titulo, "A Chegada");
  snprintf(ev[2].poster, sizeof ev[2].poster, "deploy/app/art/poster/03.jpg");
  ev[2].nota = 90; ev[2].pct = -1; ev[2].restanteMin = -1; ev[2].quando = agora - 90000;

  snprintf(ev[3].pessoaId, sizeof ev[3].pessoaId, "nuvio:marina");
  snprintf(ev[3].pessoaNome, sizeof ev[3].pessoaNome, "Marina Costa");
  snprintf(ev[3].pessoaAvatar, sizeof ev[3].pessoaAvatar, "deploy/app/art/elenco/00_0.jpg");
  ev[3].fonte = SV_FONTE_NUVIO; ev[3].acao = SV_SALVO; ev[3].reacao = SV_REAC_NADA;
  snprintf(ev[3].imdb, sizeof ev[3].imdb, "tt0470752");
  snprintf(ev[3].tipo, sizeof ev[3].tipo, "movie");
  snprintf(ev[3].titulo, sizeof ev[3].titulo, "Ex Machina");
  snprintf(ev[3].poster, sizeof ev[3].poster, "deploy/app/art/poster/13.jpg");
  ev[3].pct = -1; ev[3].restanteMin = -1; ev[3].quando = agora - 170000;
  socialvis_definir_feed(ev, 4);

  /* Avisos (B7-04): 1 aviso nao-lido para altura compacta (~378 px, ref MhNS2)
     congelado para paridade identica entre B7-04-vidro e B7-04-solido. */
  avisos_modo_seguro("f06-aviso-1", "Sincronização concluída",
                     "Sua biblioteca e suas listas do Trakt foram atualizadas com sucesso.");

  /* Agenda (B7-05): proximos episodios a partir de hoje. */
  time_t hoje = time(NULL);
  struct tm t0, t1, t2;
  time_t d0 = hoje, d1 = hoje + 2 * 86400, d2 = hoje + 6 * 86400;
  gmtime_r(&d0, &t0); gmtime_r(&d1, &t1); gmtime_r(&d2, &t2);
  g_ag_n = 3;
  memset(g_ag_itens, 0, sizeof g_ag_itens);
  snprintf(g_ag_itens[0].imdb, sizeof g_ag_itens[0].imdb, "tt11280740");
  snprintf(g_ag_itens[0].titulo, sizeof g_ag_itens[0].titulo, "Ruptura");
  snprintf(g_ag_itens[0].poster, sizeof g_ag_itens[0].poster, "deploy/app/art/poster/05.jpg");
  g_ag_itens[0].situacao = AG_VOLTANDO; g_ag_itens[0].temporada = 2; g_ag_itens[0].episodio = 5;
  snprintf(g_ag_itens[0].nomeEp, sizeof g_ag_itens[0].nomeEp, "Cavalo de Troia");
  strftime(g_ag_itens[0].dataProx, sizeof g_ag_itens[0].dataProx, "%Y-%m-%d", &t0);
  g_ag_itens[0].lembrete = 1;
  snprintf(g_ag_itens[0].rede, sizeof g_ag_itens[0].rede, "Apple TV+");

  snprintf(g_ag_itens[1].imdb, sizeof g_ag_itens[1].imdb, "tt3581920");
  snprintf(g_ag_itens[1].titulo, sizeof g_ag_itens[1].titulo, "The Last of Us");
  snprintf(g_ag_itens[1].poster, sizeof g_ag_itens[1].poster, "deploy/app/art/poster/12.jpg");
  g_ag_itens[1].situacao = AG_VOLTANDO; g_ag_itens[1].temporada = 2; g_ag_itens[1].episodio = 2;
  snprintf(g_ag_itens[1].nomeEp, sizeof g_ag_itens[1].nomeEp, "Através do Vale");
  strftime(g_ag_itens[1].dataProx, sizeof g_ag_itens[1].dataProx, "%Y-%m-%d", &t1);
  g_ag_itens[1].lembrete = 1;
  snprintf(g_ag_itens[1].rede, sizeof g_ag_itens[1].rede, "HBO");

  snprintf(g_ag_itens[2].imdb, sizeof g_ag_itens[2].imdb, "tt0903747");
  snprintf(g_ag_itens[2].titulo, sizeof g_ag_itens[2].titulo, "Breaking Bad");
  snprintf(g_ag_itens[2].poster, sizeof g_ag_itens[2].poster, "deploy/app/art/poster/04.jpg");
  g_ag_itens[2].situacao = AG_VOLTANDO; g_ag_itens[2].temporada = 5; g_ag_itens[2].episodio = 14;
  snprintf(g_ag_itens[2].nomeEp, sizeof g_ag_itens[2].nomeEp, "Ozymandias");
  strftime(g_ag_itens[2].dataProx, sizeof g_ag_itens[2].dataProx, "%Y-%m-%d", &t2);
  g_ag_itens[2].lembrete = 0;
  snprintf(g_ag_itens[2].rede, sizeof g_ag_itens[2].rede, "AMC");
  g_ag_ver++;
}

static void semearVertudo(void) {
  g_vt_n = 14;
  for (int i = 0; i < g_vt_n; i++) preencherCatItem(&g_vt_itens[i], &FX_TITULOS[i % N_FX_TITULOS]);
  g_vt_rev++;
}

static void aplicarAjustes(int vidro) {
  char buf[512];
  snprintf(buf, sizeof buf,
           "idioma 0\nidiomaAutoLocal 0\nselected_theme 2\n"
           "escalaTextoLocal 2\nescalaTextoVersaoLocal 1\n"
           "homeLayoutLocal 1\nvidroLocal %d\nvidroFoscoLocal 1\n"
           "vidroQualidadeLocal 2\nvidroContornoLocal 1\n",
           vidro ? 1 : 0);
  assert(dados_gravar("ajustes.txt", buf));
  ajustes_dir(g_dir_dados);
  ajustes_definir_vidro(vidro ? 1 : 0);
  gfx_escala_txt_definir(ajustes_escala_texto());
  gfx_modal_blur_invalidar();
}

static void abrirBibLimpa(void) {
  biblioteca_abrir_sessao();
  assert(biblioteca_iniciar());
  rodarBib(20, 0, 0);
}

int main(int argc, char **argv) {
  g_dir_out = argc > 1 ? argv[1] : "/tmp/f06-onda2-shots";
  g_dir_dados = getenv("NUVIO_DADOS");
  assert(g_dir_dados && g_dir_dados[0]);
  mkdir(g_dir_out, 0755);

  assert(SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER) == 0);
  IMG_Init(IMG_INIT_PNG | IMG_INIT_JPG);
#ifdef __linux__
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_ES);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 0);
#else
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 1);
#endif
  g_win = SDL_CreateWindow("Fluxo 06 Onda 2 Capturas", SDL_WINDOWPOS_CENTERED,
                           SDL_WINDOWPOS_CENTERED, 1920, 1080,
                           SDL_WINDOW_OPENGL | SDL_WINDOW_SHOWN);
  assert(g_win);
  assert(SDL_GL_CreateContext(g_win));
  SDL_GL_SetSwapInterval(0);
  glViewport(0, 0, 1920, 1080);
  layout_modo_definir(0);
  layout_tela_definir(1920, 1080);
  gfx_tamanho_alvo(1920, 1080);
  assert(gfx_iniciar());
  assert(gfx_snap_iniciar(1920, 1080));
  assert(txt_iniciar("deploy/app", 1));
  tex_iniciar(96);
  gfx_icones_dir("deploy/app/art");

  dados_iniciar(g_dir_dados);
  aplicarAjustes(1);
  salvos_iniciar();
  semearCatalogoCompleto();
  semearListasTrakt();
  semearSocialEAgenda();
  semearVertudo();

  /* =========================================================================
   * LOTE 1: B1/B2 (Biblioteca: grade 7-col, linhas, progresso 6px, assistidos,
   *                vazio, seletor de origem/filtros)
   * ========================================================================= */
  g_trakt_ativo = 1;
  g_trakt_recusada = 0;
  g_wl_estado = DESC_WATCHLIST_OK;
  g_lst_intercept = 1;
  g_reduzido = 0;

  /* B1-01: Grade 7-colunas com foco no cartaz 1. */
  abrirBibLimpa();
  teclaBib(SDLK_DOWN); /* Modos -> Filtros */
  teclaBib(SDLK_DOWN); /* Filtros -> Grade col 0 */
  teclaBib(SDLK_RIGHT); /* col 1 em foco */
  capturarBib("B1-01", 32, 0, 0);

  /* F06-REDUZIDO: Movimento reduzido (cartaz escala 1.0 + foco limpo). */
  g_reduzido = 1;
  capturarBib("F06-REDUZIDO", 20, 0, 0);
  g_reduzido = 0;

  /* B6-01: Menu de contexto do cartaz na Biblioteca (sempre solido, veu 42%, "Mais assim" focado).
     Abre via tecla Menu real sobre o cartaz focado em col 0 (P1-06: arte, retangulo e titulo 1:1). */
  teclaBib(SDLK_LEFT); /* volta para col 0 = Interestelar */
  rodarBib(16, 0, 0);
  teclaBib(SDLK_MENU);
  capturarBib("B6-01", 30, 1, 0);
  ctx_abrir_sessao();
  rodarBib(4, 0, 0);

  /* B2-01: Chip "Ordem" focado em $accent com ciclo de valores (ref wzcEb, CAPTURE-MAP B2-01). */
  abrirBibLimpa();
  teclaBib(SDLK_DOWN);  /* Modos -> Filtros (Tipo) */
  teclaBib(SDLK_RIGHT); /* Tipo -> Genero */
  teclaBib(SDLK_RIGHT); /* Genero -> Ordem */
  teclaBib(SDLK_RETURN); /* cicla "Adicionados por ultimo" -> "Titulo: A a Z" */
  capturarBib("B2-01", 30, 0, 0);

  /* B1-03: Em andamento em grade 7-colunas (barra de progresso 6 px). */
  abrirBibLimpa();
  teclaBib(SDLK_RIGHT);  /* Para ver -> Em andamento */
  teclaBib(SDLK_RETURN);
  rodarBib(24, 0, 0);
  teclaBib(SDLK_DOWN);   /* Modos -> Filtros */
  teclaBib(SDLK_DOWN);   /* Filtros -> Grade col 0 */
  capturarBib("B1-03", 32, 0, 0);

  /* B1-04: Assistidos em grade 7-colunas (sem etiqueta de tempo restante). */
  abrirBibLimpa();
  teclaBib(SDLK_RIGHT);
  teclaBib(SDLK_RIGHT);  /* Assistidos */
  teclaBib(SDLK_RETURN);
  rodarBib(24, 0, 0);
  teclaBib(SDLK_DOWN);
  teclaBib(SDLK_DOWN);
  capturarBib("B1-04", 32, 0, 0);

  /* B1-05 (vazio), B9-01 (carregando sem 0, grade 7-col), B9-02 (erro Try again). */
  {
    CatItem vazioTmp = {0};
    CatFileira filVazia = {0};
    salvos_esquecer();
    cat_definir_tudo(&vazioTmp, 0, &filVazia, 0);

    /* B1-05: Colecoes vazia sem Trakt (ref BLanG: 0 chips + botao "Conectar Trakt"). */
    g_trakt_ativo = 0;
    g_wl_estado = DESC_WATCHLIST_INATIVA;
    abrirBibLimpa();
    teclaBib(SDLK_RIGHT); /* Em andamento */
    teclaBib(SDLK_RIGHT); /* Assistidos */
    teclaBib(SDLK_RIGHT); /* Colecoes */
    teclaBib(SDLK_RETURN);
    rodarBib(24, 0, 0);
    teclaBib(SDLK_DOWN); /* foca botao Conectar Trakt (0 chips) */
    capturarBib("B1-05", 28, 0, 0);

    /* B9-01: Carregando watchlist Trakt (skeleton 7-col, sem "0" cru). */
    g_trakt_ativo = 1;
    g_wl_estado = DESC_WATCHLIST_CARREGANDO;
    abrirBibLimpa();
    capturarBib("B9-01", 28, 0, 0);

    /* B9-02: Erro watchlist Trakt com botao "Tentar novamente". */
    g_wl_estado = DESC_WATCHLIST_FALHOU;
    g_wl_http = 503;
    abrirBibLimpa();
    capturarBib("B9-02", 28, 0, 0);

    /* Restaura catalogo completo e estado OK. */
    g_wl_estado = DESC_WATCHLIST_OK;
    g_wl_http = 0;
    semearCatalogoCompleto();
  }

  /* B1-02: Modo Linhas (VIS_LISTA) — capturado por ultimo do Lote 1 e revertido logo em seguida. */
  abrirBibLimpa();
  teclaBib(SDLK_DOWN); /* Modos -> Filtros */
  for (int i = 0; i < 6; i++) teclaBib(SDLK_RIGHT); /* ultimo picker = Lista (col 5) */
  teclaBib(SDLK_RETURN); /* alterna para Linhas */
  rodarBib(24, 0, 0);    /* conclui morph 260 ms B0-M1 T2 */
  teclaBib(SDLK_DOWN);   /* foca linha 0 */
  capturarBib("B1-02", 32, 0, 0);
  teclaBib(SDLK_UP);     /* volta para Filtros (pickSel = 5) */
  teclaBib(SDLK_LEFT);   /* Cartazes (pickSel = 4) */
  teclaBib(SDLK_RETURN); /* volta para Cartazes e grava pref */
  rodarBib(24, 0, 0);

  /* =========================================================================
   * LOTE 2 & 3: B3 (Listas), B4 (Lista aberta, menus, reordenacao, modais),
   *             B5 (Teclados opacos largos)
   * ========================================================================= */
  g_trakt_ativo = 1;
  g_mdb_chave = 0;
  semearListasTrakt();

  /* B3-01: Mosaico 4-colunas de listas com foco no cartao 0 ("Fim de semana"). */
  abrirBibLimpa();
  biblioteca_abrir_listas();
  rodarBib(24, 0, 0);
  {
    int fil = -1, col = -1, ac = -1;
    biblioteca_teste_foco(&fil, &col, &ac);
    while (fil < 2) { teclaBib(SDLK_DOWN); biblioteca_teste_foco(&fil, &col, &ac); }
    while (fil > 2) { teclaBib(SDLK_UP); biblioteca_teste_foco(&fil, &col, &ac); }
    while (col > 0) { teclaBib(SDLK_LEFT); biblioteca_teste_foco(&fil, &col, &ac); }
    assert(fil == 2 && col == 0);
  }
  capturarBib("B3-01", 32, 0, 0);

  /* B4-03: Menu de contexto do cartao de lista carregando (sMz9n: barra de meta + 6 esqueletos 70x105). */
  {
    semearItensListaAberta(0);
    g_lst_itens_carregando = 1;
    teclaBib(SDLK_MENU);
    capturarBib("B4-03", 30, 1, 0);
    g_lst_itens_carregando = 0;
    ctx_abrir_sessao();
    rodarBib(4, 0, 0);
  }

  /* B5-01: Teclado opaco largo de busca (1200x605, foco na tecla 'd'). */
  teclado_abrir_f06("Buscar listas", "Nome ou tema da lista", TECLADO_MAX, NULL, "ficção científica");
  capturarBib("B5-01", 28, 0, 1);
  teclado_fechar_imediato();
  rodarBib(4, 0, 0);

  /* B3-03: Listas vazia / MDBList desconectado (0 chips + Conectar MDBList). */
  g_mdb_chave = 0;
  abrirBibLimpa();
  biblioteca_abrir_listas();
  rodarBib(16, 0, 0);
  {
    int fil = -1, col = -1, ac = -1;
    biblioteca_teste_foco(&fil, &col, &ac);
    while (fil > 0) { teclaBib(SDLK_UP); biblioteca_teste_foco(&fil, &col, &ac); }
    /* Em fileira 0 (Modos), vai ate a pilula "Trakt" a direita e abre Origens. */
    for (int i = 0; i < 6; i++) teclaBib(SDLK_RIGHT);
    teclaBib(SDLK_RETURN);
    rodarBib(16, 0, 0);
    /* origVis em MODO_LISTAS: 0=Trakt, 1=Simkl, 2=MDBList */
    teclaBib(SDLK_DOWN);
    teclaBib(SDLK_DOWN);
    teclaBib(SDLK_RETURN);
    rodarBib(20, 0, 0);
    teclaBib(SDLK_DOWN); /* foca botao "Conectar MDBList" */
  }
  capturarBib("B3-03", 28, 0, 0);

  /* Volta origem de Listas para Trakt (index 0) antes de abrir B4-01..B4-10. */
  {
    int fil = -1, col = -1, ac = -1;
    biblioteca_teste_foco(&fil, &col, &ac);
    while (fil > 0) { teclaBib(SDLK_UP); biblioteca_teste_foco(&fil, &col, &ac); }
    for (int i = 0; i < 6; i++) teclaBib(SDLK_RIGHT);
    teclaBib(SDLK_RETURN);
    rodarBib(16, 0, 0);
    teclaBib(SDLK_UP);
    teclaBib(SDLK_UP); /* index 0 = Trakt */
    teclaBib(SDLK_RETURN);
    rodarBib(16, 0, 0);
  }

  /* B4-01: Lista aberta #0 ("Fim de semana", propria e privada, 12 titulos) com foco no item 0. */
  semearListasTrakt();
  semearItensListaAberta(12);
  abrirBibLimpa();
  biblioteca_abrir_listas();
  rodarBib(20, 0, 0);
  {
    int fil = -1, col = -1, ac = -1;
    biblioteca_teste_foco(&fil, &col, &ac);
    while (fil < 2) { teclaBib(SDLK_DOWN); biblioteca_teste_foco(&fil, &col, &ac); }
    while (fil > 2) { teclaBib(SDLK_UP); biblioteca_teste_foco(&fil, &col, &ac); }
    while (col > 0) { teclaBib(SDLK_LEFT); biblioteca_teste_foco(&fil, &col, &ac); }
    assert(fil == 2 && col == 0);
    teclaBib(SDLK_RETURN); /* abre "Fim de semana" */
    rodarBib(40, 0, 0);    /* conclui morph 500 ms */
    biblioteca_teste_foco(&fil, &col, &ac);
    while (fil < 1) { teclaBib(SDLK_DOWN); biblioteca_teste_foco(&fil, &col, &ac); }
    while (fil > 1) { teclaBib(SDLK_UP); biblioteca_teste_foco(&fil, &col, &ac); }
    while (col > 0) { teclaBib(SDLK_LEFT); biblioteca_teste_foco(&fil, &col, &ac); }
    assert(fil == 1 && col == 0);
  }
  capturarBib("B4-01", 28, 0, 0);

  /* B4-07: Menu do item dentro da lista (kicker "Na lista · Fim de semana", foco em "Abrir", sem escala 1.08x). */
  teclaBib(SDLK_MENU);
  capturarBib("B4-07", 30, 1, 0);
  ctx_abrir_sessao();
  rodarBib(4, 0, 0);

  /* B5-03: Teclado opaco largo de descricao (500 codepoints UTF-8, contador N / 500). */
  teclado_abrir_f06("Descrição da lista", "Conte sobre esta lista", TECLADO_F06_CHARS_MAX, NULL,
                    "Seleção curada de ficção científica clássica e moderna com fotografia marcante, trilhas memoráveis e finais que rendem conversa.");
  capturarBib("B5-03", 28, 0, 1);
  teclado_fechar_imediato();
  rodarBib(4, 0, 0);

  /* Sobe para a fileira de acoes (fil == 0): [0]=Fixar, [1]=Home, [2]=Compartilhar, [3]=Opcoes. */
  {
    int fil = -1, col = -1, ac = -1;
    biblioteca_teste_foco(&fil, &col, &ac);
    while (fil > 0) { teclaBib(SDLK_UP); biblioteca_teste_foco(&fil, &col, &ac); }
    while (col > 0) { teclaBib(SDLK_LEFT); biblioteca_teste_foco(&fil, &col, &ac); }
    assert(fil == 0 && col == 0);
  }

  /* B4-09: Compartilhar lista PRIVADA (Modal06 PRIVADA06: QR borrado + cadeado, ZERO URL real). */
  teclaBib(SDLK_RIGHT); /* col 1 = Home */
  teclaBib(SDLK_RIGHT); /* col 2 = Compartilhar */
  teclaBib(SDLK_RETURN);
  capturarBib("B4-09", 30, 0, 0);
  teclaBib(SDLK_ESCAPE);
  rodarBib(20, 0, 0);

  /* B4-10: Modal Excluir lista (Modal06 EXCLUIR06: foco seguro em Cancelar, botao destrutivo Excluir). */
  teclaBib(SDLK_RIGHT); /* col 3 = Opcoes */
  teclaBib(SDLK_RETURN); /* abre Opcoes da lista */
  rodarBib(20, 0, 0);
  for (int i = 0; i < 4; i++) teclaBib(SDLK_DOWN); /* Excluir lista */
  teclaBib(SDLK_RETURN); /* abre Modal06 EXCLUIR06 */
  capturarBib("B4-10", 30, 0, 0);
  teclaBib(SDLK_ESCAPE);
  rodarBib(20, 0, 0);

  /* B4-06: Reordenacao transacional com item levantado 240x360 + setas direcionais. */
  {
    int fil = -1, col = -1, ac = -1;
    int ed = 0, acao = 0, pega = -1, compart = 0, filEst = -1;
    biblioteca_teste_foco(&fil, &col, &ac);
    while (fil > 0) { teclaBib(SDLK_UP); biblioteca_teste_foco(&fil, &col, &ac); }
    while (col < 3) { teclaBib(SDLK_RIGHT); biblioteca_teste_foco(&fil, &col, &ac); }
    while (col > 3) { teclaBib(SDLK_LEFT); biblioteca_teste_foco(&fil, &col, &ac); }
    assert(fil == 0 && col == 3);
    teclaBib(SDLK_RETURN); /* abre Opcoes da lista */
    rodarBib(20, 0, 0);
    for (int i = 0; i < 3; i++) teclaBib(SDLK_DOWN); /* Editar ordem */
    teclaBib(SDLK_RETURN); /* entra em ED_ORDEM */
    rodarBib(20, 0, 0);
    biblioteca_teste_foco(&fil, &col, &ac);
    while (fil < 1) { teclaBib(SDLK_DOWN); biblioteca_teste_foco(&fil, &col, &ac); }
    while (col > 0) { teclaBib(SDLK_LEFT); biblioteca_teste_foco(&fil, &col, &ac); }
    teclaBib(SDLK_RIGHT); /* col 1 = Duna */
    teclaBib(SDLK_RETURN); /* levanta item 1 em 240x360! */
    rodarBib(10, 0, 0);
    (void)biblioteca_teste_estado(&ed, &acao, &pega, &compart, &filEst);
    assert(ed != 0 && pega >= 0);
  }
  capturarBib("B4-06", 24, 0, 0);
  teclaBib(SDLK_ESCAPE); /* solta */
  teclaBib(SDLK_ESCAPE); /* sai do modo ordem */
  rodarBib(12, 0, 0);

  /* B4-09-publica: Lista PUBLICA #1 ("Clássicos Sci-Fi") -> Compartilhar (Modal06 PUBLICA06 com QR real). */
  semearListasTrakt();
  semearItensListaAberta(12);
  abrirBibLimpa();
  biblioteca_abrir_listas();
  rodarBib(20, 0, 0);
  {
    int fil = -1, col = -1, ac = -1;
    biblioteca_teste_foco(&fil, &col, &ac);
    while (fil < 2) { teclaBib(SDLK_DOWN); biblioteca_teste_foco(&fil, &col, &ac); }
    while (fil > 2) { teclaBib(SDLK_UP); biblioteca_teste_foco(&fil, &col, &ac); }
    while (col > 0) { teclaBib(SDLK_LEFT); biblioteca_teste_foco(&fil, &col, &ac); }
    teclaBib(SDLK_RIGHT); /* col 1 = Clássicos Sci-Fi (publica!) */
    biblioteca_teste_foco(&fil, &col, &ac);
    assert(fil == 2 && col == 1);
    teclaBib(SDLK_RETURN);
    rodarBib(40, 0, 0);   /* conclui morph */
    biblioteca_teste_foco(&fil, &col, &ac);
    while (fil > 0) { teclaBib(SDLK_UP); biblioteca_teste_foco(&fil, &col, &ac); }
    while (col > 0) { teclaBib(SDLK_LEFT); biblioteca_teste_foco(&fil, &col, &ac); }
    teclaBib(SDLK_RIGHT); /* col 1 = Home */
    teclaBib(SDLK_RIGHT); /* col 2 = Compartilhar */
    teclaBib(SDLK_RETURN);
  }
  capturarBib("B4-09-publica", 30, 0, 0);
  teclaBib(SDLK_ESCAPE);
  rodarBib(20, 0, 0);

  /* B4-02: Lista aberta VAZIA ("Lista Nova" com 0 titulos + subtitulo 2 linhas + "Explorar titulos"). */
  semearListasTrakt();
  semearItensListaAberta(0);
  abrirBibLimpa();
  biblioteca_abrir_listas();
  rodarBib(20, 0, 0);
  {
    int fil = -1, col = -1, ac = -1;
    biblioteca_teste_foco(&fil, &col, &ac);
    while (fil < 2) { teclaBib(SDLK_DOWN); biblioteca_teste_foco(&fil, &col, &ac); }
    while (fil > 2) { teclaBib(SDLK_UP); biblioteca_teste_foco(&fil, &col, &ac); }
    while (col > 0) { teclaBib(SDLK_LEFT); biblioteca_teste_foco(&fil, &col, &ac); }
    teclaBib(SDLK_DOWN); /* fileira 3, col 0 = card 4 ("Lista Nova", item_count: 0) */
    teclaBib(SDLK_RETURN);
    rodarBib(40, 0, 0);
    teclaBib(SDLK_DOWN); /* foca botao Explorar titulos */
  }
  capturarBib("B4-02", 28, 0, 0);

  /* =========================================================================
   * LOTE 4A: B7 Salvos Dock D1 — 6 pares Vidro / Solido sobre fundo Biblioteca
   *          (B7-01 Salvos, B7-02 Atividade, B7-03 Amigos, B7-04 Avisos,
   *           B7-05 Agenda, B7-07 menu do OK longo, D2-05 do Fluxo 04)
   * ========================================================================= */
  semearCatalogoCompleto();
  semearSocialEAgenda();
  g_avisos_congelar = 1;
  g_trakt_ativo = 1;
  g_wl_estado = DESC_WATCHLIST_OK;
  /* Aquece a Biblioteca em Linhas (ref sySwz..v7Tbk) para o fundo do Dock D1. */
  abrirBibLimpa();
  teclaBib(SDLK_DOWN);
  for (int i = 0; i < 6; i++) teclaBib(SDLK_RIGHT);
  teclaBib(SDLK_RETURN);
  rodarBib(24, 0, 0);
  teclaBib(SDLK_DOWN);
  rodarBib(12, 0, 0);

  static const struct { int aba; const char *cod; } B7_ABAS[] = {
    { 0, "B7-01" }, /* Salvos */
    { 1, "B7-02" }, /* Atividade */
    { 2, "B7-03" }, /* Amigos */
    { 3, "B7-04" }, /* Avisos */
    { 4, "B7-05" }, /* Agenda */
  };
  for (int m = 0; m < 2; m++) {
    int vidro = (m == 0) ? 1 : 0;
    const char *suf = vidro ? "vidro" : "solido";
    aplicarAjustes(vidro);
    spainel_abrir();
    for (int a = 0; a < 5; a++) {
      char nome[64];
      spainel_ir_aba(B7_ABAS[a].aba);
      snprintf(nome, sizeof nome, "%s-%s", B7_ABAS[a].cod, suf);
      capturarSalvos(nome, 36);
    }
    /* B7-07: o menu do OK longo dentro do cartao (Fluxo 04 D2-05). */
    {
      char nome[64];
      spainel_ir_aba(0); /* Salvos, foco na linha 0 */
      for (int k = 0; k < 24; k++) {
        g_clock += 16u;
        biblioteca_atualizar(1.0f / 60.0f, g_clock);
        spainel_atualizar(1.0f / 60.0f, g_clock);
        quadroInicio();
        spainel_fundo(1, cat_revisao(), desenharBibFundo, &g_clock);
        spainel_desenhar(g_clock);
        quadroFim();
      }
      teclaSp(SDLK_MENU); /* abre o menu dentro do cartao */
      snprintf(nome, sizeof nome, "B7-07-%s", suf);
      capturarSalvos(nome, 28);
      { SDL_Event ev; memset(&ev, 0, sizeof ev); ev.type = SDL_KEYDOWN; ev.key.keysym.sym = SDLK_ESCAPE;
        if (ctx_aberto()) ctx_evento(&ev); }   /* fecha o menu */
    }
    spainel_fechar();
    for (int k = 0; k < 20; k++) {
      g_clock += 16u;
      spainel_atualizar(1.0f / 60.0f, g_clock);
    }
  }
  g_avisos_congelar = 0;
  /* Restaura vista Cartazes na preferencia gravada. */
  abrirBibLimpa();
  teclaBib(SDLK_DOWN);
  for (int i = 0; i < 6; i++) teclaBib(SDLK_RIGHT);
  teclaBib(SDLK_LEFT);
  teclaBib(SDLK_RETURN);
  rodarBib(12, 0, 0);

  /* =========================================================================
   * LOTE 4B: B8 Ver Tudo (B8-01 fileira sem "COLECAO" + B8-02 colecao + painel Play/Details/+)
   * ========================================================================= */
  aplicarAjustes(1);
  g_vt_ativo = 1;
  semearVertudo();

  /* B8-01: Ver Tudo fileira (sem "COLEÇÃO"). */
  vertudo_abrir("https://cinemeta.example", "movie", "popular", "Em alta na semana");
  for (int i = 0; i < 16; i++) {
    g_clock += 16u;
    vertudo_atualizar(1.0f / 60.0f, g_clock);
  }
  teclaVt(SDLK_RIGHT); /* foca cartaz 1 na grade 5-colunas */
  capturarVertudo("B8-01", 30);
  vertudo_fechar_seco();

  /* B8-02: Ver Tudo colecao/lista com painel lateral Play / Details / + focado em Play. */
  {
    static ColFolder col;
    static ColSource srcs[2];
    memset(&col, 0, sizeof col);
    memset(srcs, 0, sizeof srcs);
    col.sources = srcs;
    col.nSources = 2;
    snprintf(col.title, sizeof col.title, "Ficção Científica Essencial");
    snprintf(col.group, sizeof col.group, "Film Collections");
    snprintf(srcs[0].title, sizeof srcs[0].title, "Filmes");
    snprintf(srcs[0].type, sizeof srcs[0].type, "movie");
    snprintf(srcs[0].base, sizeof srcs[0].base, "https://cinemeta.example");
    snprintf(srcs[0].catId, sizeof srcs[0].catId, "scifi");
    snprintf(srcs[1].title, sizeof srcs[1].title, "Séries");
    snprintf(srcs[1].type, sizeof srcs[1].type, "series");
    snprintf(srcs[1].base, sizeof srcs[1].base, "https://cinemeta.example");
    snprintf(srcs[1].catId, sizeof srcs[1].catId, "scifi-tv");

    vertudo_colecao(&col);
    for (int i = 0; i < 16; i++) {
      g_clock += 16u;
      vertudo_atualizar(1.0f / 60.0f, g_clock);
    }
    /* Grade 5-colunas: 4 passos a direita chegam na col 4; +1 passo entra em Play no painel! */
    for (int k = 0; k < 5; k++) teclaVt(SDLK_RIGHT);
    capturarVertudo("B8-02", 30);
    vertudo_fechar_seco();
  }

  printf("f06_shot_all: OK (%d PNGs 1920x1080 em %s)\n", g_shots_saved, g_dir_out);
  tex_encerrar();
  txt_encerrar();
  gfx_snap_encerrar();
  gfx_encerrar();
  SDL_DestroyWindow(g_win);
  SDL_Quit();
  return 0;
}
