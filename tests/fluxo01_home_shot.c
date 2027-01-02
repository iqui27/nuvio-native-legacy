// FLUXO 01 (Lotes 2, 3, 4, 7 + Auditoria 11-14) e FLUXO 00 (Lote 8 Home CW):
// suite deterministica em 1920x1080 com o pipeline GLES2 de producao
// (home.c + homem6.c + ctxmenu.c + amigosfil.c + menu.c + ilha.c), sem rede.
//
// Uso interno (invocado por tests/fluxo01_home_shot.sh):
//   NUVIO_DADOS=<tmpdir> ./shot <saida_dir> <modo> [specId ...]
// Modos:
//   lote2 | akq49 | lote3 | lote4 | f00l8 | back | motion
#include <stdint.h>
#include "addons.h"
#include "ajustes.h"
#include "amigosfil.h"
#include "artehero.h"
#include "catalogo.h"
#include "colecoes.h"
#include "corviva.h"
#include "ctxmenu.h"
#include "cwordem.h"
#include "dados.h"
#include "fileiras.h"
#include "gfx.h"
#include "home.h"
#include "homem6.h"
#include "homefil.h"
#include "ilha.h"
#include "layout.h"
#include "menu.h"
#include "nv_tokens.h"
#include "okgesto.h"
#include "posterprov.h"
#include "salvos.h"
#include "progresso.h"
#include "socialvis.h"
#include "tex_cache.h"
#include "text.h"
#include <SDL2/SDL.h>
#include <SDL2/SDL_image.h>
#include "gl_compat.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

// Wrappers de link (-Wl,--wrap=...) para provar Menu do cartao ("Add to a list"
// e o contrato local-first do R61Ml: o salvo entra de imediato na lista local
// enquanto a escrita do Trakt ficticio continua pendente.
static int mockTraktAtivo = 0;
static int mockTraktEstado = 0;
static int mockDiscoverAtivo = 0;
int __real_trakt_ativo(void);
int __real_trakt_watchlist_tipo(const char *imdb, const char *tipo, int adicionar);
int __real_trakt_watchlist_tipo_autoria(const char *imdb, const char *tipo, int adicionar,
                                         uint64_t autoria);
int __real_trakt_operacao_estado(int tipo);
int __real_trakt_conta_assinatura(char out[65]);
#ifndef __APPLE__
int __real_farolsinal_recomendar(void);
int __real_recomenda_ativo(void);
int __wrap_farolsinal_recomendar(void) {
  return mockDiscoverAtivo ? 1 : __real_farolsinal_recomendar();
}
int __wrap_recomenda_ativo(void) {
  return mockDiscoverAtivo ? 1 : __real_recomenda_ativo();
}
#endif

int __wrap_trakt_ativo(void) {
  return mockTraktAtivo ? 1 : __real_trakt_ativo();
}
int __wrap_trakt_watchlist_tipo(const char *imdb, const char *tipo, int adicionar) {
  if (mockTraktAtivo) {
    (void)imdb; (void)tipo; (void)adicionar;
    mockTraktEstado = 1; // CTX_PENDENTE
    return 1;
  }
  return __real_trakt_watchlist_tipo(imdb, tipo, adicionar);
}
int __wrap_trakt_watchlist_tipo_autoria(const char *imdb, const char *tipo, int adicionar,
                                         uint64_t autoria) {
  if (mockTraktAtivo) {
    (void)imdb; (void)tipo; (void)adicionar; (void)autoria;
    mockTraktEstado = 1; // CTX_PENDENTE
    return 1;
  }
  return __real_trakt_watchlist_tipo_autoria(imdb, tipo, adicionar, autoria);
}
int __wrap_trakt_operacao_estado(int tipo) {
  if (mockTraktAtivo) return mockTraktEstado;
  return __real_trakt_operacao_estado(tipo);
}
int __wrap_trakt_conta_assinatura(char out[65]) {
  if (!mockTraktAtivo) return __real_trakt_conta_assinatura(out);
  if (!out) return 0;
  snprintf(out, 65, "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa");
  return 1;
}

typedef struct {
  const char *slug, *titulo, *tipo, *genero, *meta, *sinopse;
  int nota;
} Tit;

static const Tit TIT[] = {
  { "dune-part-two", "Dune: Part Two", "movie", "Movie · Sci-fi", "2024 · 2 h 46",
    "Paul Atreides unites with Chani and the Fremen while seeking revenge against the conspirators.", 85 },
  { "arrival", "Arrival", "movie", "Movie · Sci-fi", "2016 · 1 h 56", "Twelve ships land.", 79 },
  { "blade-runner-2049", "Blade Runner 2049", "movie", "Movie · Sci-fi", "2017 · 2 h 44", "A buried secret.", 80 },
  { "interstellar", "Interstellar", "movie", "Movie · Sci-fi", "2014 · 2 h 49", "Beyond our stars.", 87 },
  { "andor", "Andor", "series", "Series · Sci-fi", "2022 · 2 seasons", "A rebel is born.", 84 },
  { "the-bear", "The Bear", "series", "Series · Comedy", "2022 · 3 seasons", "Chaos in the kitchen.", 86 },
  { "nope", "Nope", "movie", "Movie · Horror", "2022 · 2 h 10", "Something in the sky.", 68 },
  { "past-lives", "Past Lives", "movie", "Movie · Drama · Romance", "2023 · 1 h 46",
    "Two deeply connected childhood friends are reunited for one fateful week in New York.", 78 },
  { "oppenheimer", "Oppenheimer", "movie", "Movie · Drama · History", "2023 · 3 h 01",
    "The story of J. Robert Oppenheimer and his role in the development of the atomic bomb.", 83 },
  { "pulp-fiction", "Pulp Fiction", "movie", "Movie · Crime", "1994 · 2 h 34", "Stories collide in LA.", 89 },
  { "the-batman", "The Batman", "movie", "Movie · Action", "2022 · 2 h 56", "Vengeance in Gotham.", 78 },
  { "everything-everywhere-all-at-once", "Everything Everywhere All at Once", "movie", "Movie · Sci-fi · Comedy",
    "2022 · 2 h 19", "Every universe at once.", 78 },
  { "severance", "Severance", "series", "Series · Thriller · Drama", "2022 · 2 seasons",
    "Office workers whose memories have been surgically divided between their work and personal lives.", 87 },
  { "barbarian", "Barbarian", "movie", "Movie · Horror", "2022 · 1 h 42", "A rental with a secret.", 70 },
  { "smile", "Smile", "movie", "Movie · Horror", "2022 · 1 h 55", "A grin you can't forget.", 65 },
  { "talk-to-me", "Talk to Me", "movie", "Movie · Horror", "2023 · 1 h 35", "Hold the hand.", 71 },
  { "django-unchained", "Django Unchained", "movie", "Movie · Western", "2012 · 2 h 45", "A bounty and a rescue.", 85 },
  { "kill-bill-vol-1", "Kill Bill: Vol. 1", "movie", "Movie · Action", "2003 · 1 h 51", "The Bride wakes up.", 82 },
  { "inglourious-basterds", "Inglourious Basterds", "movie", "Movie · War", "2009 · 2 h 33", "A plan in occupied France.", 84 },
  { "reservoir-dogs", "Reservoir Dogs", "movie", "Movie · Crime", "1992 · 1 h 39", "A heist gone wrong.", 83 },
  { "once-upon-a-time-in-hollywood", "Once Upon a Time in Hollywood", "movie", "Movie · Comedy",
    "2019 · 2 h 41", "A fading star in 1969.", 76 },
  { "martian", "The Martian", "movie", "Movie · Sci-fi", "2015 · 2 h 24 min",
    "An astronaut becomes stranded on Mars and must rely on his ingenuity to survive.", 80 },
  { "fallout", "Fallout", "series", "TV Show · Action · Adventure", "2024 · 56 min",
    "In a future, post-apocalyptic Los Angeles brought about by nuclear decimation, citizens must live in underground bunkers to protect themselves from radiation, mutants and bandits.", 83 },
  { "prestige", "The Prestige", "movie", "Movie · Drama", "2006 · 2 h 10 min", "Two magicians, one trick.", 85 },
};
#define NTIT (int)(sizeof TIT / sizeof *TIT)

static const Tit *tit(const char *slug) {
  for (int i = 0; i < NTIT; i++)
    if (!strcmp(TIT[i].slug, slug)) return &TIT[i];
  return &TIT[0];
}

static const char *DIRETORES[][2] = {
  { "Christopher Nolan", "christopher-nolan" },
  { "Denis Villeneuve", "denis-villeneuve" },
  { "Greta Gerwig", "greta-gerwig" },
  { "Jordan Peele", "jordan-peele" },
  { "Quentin Tarantino", "quentin-tarantino" },
  { "Celine Song", "celine-song" },
};

static SDL_Window *janela;
static const char *dirDados, *dirArte;
static int relogio = 1;

static void arte(char *dst, size_t n, const char *slug, const char *tipo) {
  int cw = !strcmp(slug, "martian") || !strcmp(slug, "fallout") || !strcmp(slug, "prestige");
  if (!strncmp(slug, "unknown-", 8)) { dst[0] = 0; return; }
  if (dirArte) {
    if (cw && !strcmp(tipo, "poster")) { dst[0] = 0; return; }
    if (cw && !strcmp(tipo, "logo") && !strcmp(slug, "prestige")) { dst[0] = 0; return; }
    snprintf(dst, n, "%s/%s/%s-%s.%s", dirArte, cw ? "cw" : "f01", slug, tipo,
             !strcmp(tipo, "logo") ? "png" : "jpg");
    if (access(dst, R_OK) == 0) return;
  }
  unsigned h = 5381u;
  for (const char *p = slug; *p; p++) h = h * 33u + (unsigned char)*p;
  int a = (int)(h % 40u);
  if (!strcmp(tipo, "hero")) snprintf(dst, n, "deploy/app/art/%02d.jpg", a);
  else if (!strcmp(tipo, "poster")) snprintf(dst, n, "deploy/app/art/poster/%02d.jpg", a);
  else if (a < 10) snprintf(dst, n, "deploy/app/art/logo/%02d.png", a);
  else dst[0] = 0;
}

static void gravar(const char *png) {
  unsigned char *pix = malloc(1920 * 1080 * 4);
  SDL_Surface *s = SDL_CreateRGBSurfaceWithFormat(0, 1920, 1080, 32, SDL_PIXELFORMAT_RGBA32);
  assert(pix && s);
  glReadPixels(0, 0, 1920, 1080, GL_RGBA, GL_UNSIGNED_BYTE, pix);
  for (int y = 0; y < 1080; y++) {
    unsigned char *lin = (unsigned char *)s->pixels + y * s->pitch;
    memcpy(lin, pix + (1079 - y) * 1920 * 4, 1920 * 4);
    for (int x = 0; x < 1920; x++) lin[x * 4 + 3] = 255;
  }
  assert(IMG_SavePNG(s, png) == 0);
  SDL_FreeSurface(s);
  free(pix);
}

static void quadroUnico(float dt, const char *png) {
  Uint32 agora = SDL_GetTicks();
  SDL_PumpEvents();
  tex_bombear(12);
  home_atualizar(dt, agora);
  corviva_quadro(dt, ajustes_cor_viva(), ajustes_cor_logo(), ajustes_animacoes_reduzidas());
  menu_pilula_mostrar(ajustes_home_layout() == HOME_LAYOUT_DINAMICA ? 1.0f : 0.0f);
  menu_atualizar(dt, agora);
  txt_novo_quadro();
  tex_novo_quadro();
  gfx_novo_quadro();
  gfx_ambiente_preparar();
  glClearColor(NV_COR_FUNDO_R, NV_COR_FUNDO_G, NV_COR_FUNDO_B, 1.0f);
  glClear(GL_COLOR_BUFFER_BIT);
  gfx_ambiente(1.0f);
  home_desenhar(agora);
  home_holofote_desenhar(agora);
  if (ajustes_home_layout() == HOME_LAYOUT_DINAMICA) menu_desenhar(agora);
  ctx_atualizar(dt, agora);
  ctx_desenhar(agora);
  ilha_relogio_visivel(relogio && ajustes_relogio_ligado());
  ilha_posicionar(1);
  ilha_desenhar(agora);
  if (png) gravar(png);
  SDL_GL_SwapWindow(janela);
}

static void quadros(int n, const char *png) {
  for (int i = 0; i < n; i++) {
    quadroUnico(1.0f / 60.0f, (png && i == n - 1) ? png : NULL);
    SDL_Delay(2);
  }
}

static void teclaHome(SDL_Keycode k) {
  SDL_Event e;
  memset(&e, 0, sizeof e);
  e.type = SDL_KEYDOWN; e.key.keysym.sym = k;
  home_evento(&e);
  e.type = SDL_KEYUP;
  home_evento(&e);
}

static void teclaCtx(SDL_Keycode k) {
  SDL_Event e;
  memset(&e, 0, sizeof e);
  e.type = SDL_KEYDOWN; e.key.keysym.sym = k;
  ctx_evento(&e);
  e.type = SDL_KEYUP;
  ctx_evento(&e);
}

static void okLongoHome(void) {
  SDL_Event e;
  memset(&e, 0, sizeof e);
  e.type = SDL_KEYDOWN; e.key.keysym.sym = SDLK_RETURN;
  home_evento(&e);
  int passos = (NV_HOLD_MS / 16) + 10;
  for (int i = 0; i < passos; i++) {
    SDL_Delay(16);
    quadroUnico(1.0f / 60.0f, NULL);
  }
  e.type = SDL_KEYUP; e.key.keysym.sym = SDLK_RETURN;
  if (ctx_aberto()) ctx_evento(&e);
  home_evento(&e);
  quadros(30, NULL);
}

static int heroLigado = 1;
static int provaFluxo00;
static void ajusta(int layout, int socialOn, int amigosEstilo, int reduzido, int traktFonte) {
  char cam[700];
  snprintf(cam, sizeof cam, "%s/salvar-perguntado.txt", dirDados);
  FILE *fp = fopen(cam, "w");
  if (fp) { fprintf(fp, "1\n"); fclose(fp); }

  snprintf(cam, sizeof cam, "%s/ajustes.txt", dirDados);
  FILE *a = fopen(cam, "w");
  assert(a);
  fprintf(a,
          "idioma %d\ntrailerHero 1\nhomeLayoutLocal %d\nvidroLocal 1\n"
          "socialLocal %d\nfriendsRowStyleLocal %d\nfriendsRowStyleVersaoLocal 2\n"
          "heroSectionEnabled %d\n"
          "animacoes %d\nfonteBibliotecaLocal %d\n"
          "itensFileiraLocal 2\nrelogioTelaLocal %d\nselected_theme 6\n"
          "escalaTextoLocal 2\nescalaTextoVersaoLocal 1\n"
          "performanceAutoVersaoLocal 1\nvidroOpacVersaoLocal 1\n",
          IDIOMA_EN, layout, socialOn ? 0 : 1, amigosEstilo, heroLigado ? 0 : 1,
          reduzido ? 1 : 0, traktFonte ? 0 : 2, relogio ? 0 : 1);
  // As três pranchas usam a arte do catálogo em tela cheia. No Automático,
  // o still do episódio vem da rede e pode substituir o fundo durante o teste.
  if (provaFluxo00)
    fprintf(a, "heroFundoLocal %d\nheroDifferentFromCard 1\nmodernHeroFullScreenBackdropEnabled 0\n", ARTEHERO_CATALOGO);
  fclose(a);
  ajustes_dir(dirDados);
  ajustes_definir_vidro(0);
  gfx_escala_txt_definir(ajustes_escala_texto());
  artehero_fundo_addon(ajustes_fundo_addon());
  posterprov_preferir_addon(ajustes_poster_addon());
}

static char colStreaming[192], colStudios[192];
static void colecoes(int qual) {
  char js[9000], f1[2600], f2[2600];
  static const char *ST[] = { "netflix", "prime-video", "disney", "max", "apple-tv" };
  static const char *STN[] = { "Netflix", "Prime Video", "Disney+", "Max", "Apple TV+" };
  static const char *SD[] = { "dc", "marvel-studios", "pixar", "lucasfilm-ltd", "a24" };
  static const char *SDN[] = { "DC", "Marvel Studios", "Pixar", "Lucasfilm", "A24" };
  const char *src = "\"sources\":[{\"addonBaseUrl\":\"https://addon.invalid/x\",\"type\":\"movie\",\"catalogId\":\"k\"}]";
  f1[0] = f2[0] = 0;
  for (int i = 0; i < 5; i++) {
    char lg[700], lg2[700], um[1200];
    if (dirArte) {
      snprintf(lg, sizeof lg, "%s/f01/stream-%s.png", dirArte, ST[i]);
      snprintf(lg2, sizeof lg2, "%s/f01/studio-%s.png", dirArte, SD[i]);
    } else {
      snprintf(lg, sizeof lg, "deploy/app/art/logo/%02d.png", i);
      snprintf(lg2, sizeof lg2, "deploy/app/art/logo/%02d.png", i + 5);
    }
    snprintf(um, sizeof um, "%s{\"id\":\"s%d\",\"title\":\"%s\",\"titleLogoUrl\":\"%s\",%s}",
             i ? "," : "", i, STN[i], lg, src);
    strncat(f1, um, sizeof f1 - strlen(f1) - 1);
    snprintf(um, sizeof um, "%s{\"id\":\"d%d\",\"title\":\"%s\",\"titleLogoUrl\":\"%s\",%s}",
             i ? "," : "", i, SDN[i], lg2, src);
    strncat(f2, um, sizeof f2 - strlen(f2) - 1);
  }
  if (qual == 2)
    snprintf(js, sizeof js, "{\"collections\":[{\"id\":\"cd\",\"title\":\"Studios\",\"folders\":[%s]},"
                            "{\"id\":\"cs\",\"title\":\"Streaming\",\"folders\":[%s]}]}", f2, f1);
  else
    snprintf(js, sizeof js, "{\"collections\":[{\"id\":\"cd\",\"title\":\"Studios\",\"folders\":[%s]}]}", f2);
  assert(col_definir_json(js) == (qual == 2 ? 10 : 5));
  colStreaming[0] = colStudios[0] = 0;
  for (int i = 0; i < col_n(); i++) {
    const ColFolder *f = col_folder(i);
    if (!f) continue;
    if (!strcmp(f->group, "Streaming") && !colStreaming[0]) col_chave_pasta(f, colStreaming, sizeof colStreaming);
    if (!strcmp(f->group, "Studios") && !colStudios[0]) col_chave_pasta(f, colStudios, sizeof colStudios);
  }
}

enum { R_CAT, R_CW, R_CW_F00, R_PESSOAS };
typedef struct {
  const char *chave, *titulo;
  int filTipo, filTam, tipoLinha;
  const char *slugs;
  int n;
  int semLogo;
} FxRow;

typedef struct {
  const char *spec, *arquivo;
  int layout;
  FxRow rows[6];
  int colecoes;
  const char *focoChave;
  int focoCol;
  int limite;
  int transicao65;
} Cena;

#define SCIFI     "dune-part-two arrival blade-runner-2049 interstellar andor the-bear nope past-lives oppenheimer pulp-fiction the-batman severance barbarian smile"
#define SCIFI_DEST "severance dune-part-two arrival blade-runner-2049 interstellar andor the-bear nope past-lives oppenheimer pulp-fiction the-batman barbarian smile"
#define HORROR    "barbarian smile talk-to-me nope the-batman severance dune-part-two arrival blade-runner-2049 interstellar andor the-bear oppenheimer pulp-fiction past-lives django-unchained kill-bill-vol-1 reservoir-dogs"
#define TOPR      "oppenheimer pulp-fiction the-batman dune-part-two interstellar past-lives nope arrival blade-runner-2049 andor the-bear severance barbarian smile talk-to-me django-unchained kill-bill-vol-1 inglourious-basterds reservoir-dogs once-upon-a-time-in-hollywood"
#define TOP10     "oppenheimer pulp-fiction the-batman dune-part-two interstellar everything-everywhere-all-at-once nope arrival blade-runner-2049 past-lives"
#define CW5       "martian fallout prestige andor the-bear severance"
#define CW_F00    "martian fallout prestige unknown-1 unknown-2 unknown-3"
#define CANON     "dune-part-two interstellar past-lives nope arrival barbarian smile talk-to-me"
#define SAGA      "interstellar arrival blade-runner-2049 the-batman nope smile oppenheimer dune-part-two"
#define LONGTXT   "past-lives everything-everywhere-all-at-once interstellar andor the-bear nope dune-part-two arrival blade-runner-2049 oppenheimer pulp-fiction the-batman"

static CatItem itens[400];
static CatFileira fils[8];

static int montarCena(const Cena *cn) {
  int total = 0, nf = 0;
  memset(itens, 0, sizeof itens);
  memset(fils, 0, sizeof fils);
  for (int k = 0; k < 6 && cn->rows[k].chave; k++) {
    const FxRow *rw = &cn->rows[k];
    CatFileira *f = &fils[nf++];
    char slugs[2048], *sv = NULL, *tok;
    const char *lista[64];
    int nl = 0;
    snprintf(f->chave, sizeof f->chave, "%s", rw->chave);
    snprintf(f->titulo, sizeof f->titulo, "%s", rw->titulo);
    snprintf(f->tipo, sizeof f->tipo, "movie");
    if (rw->tipoLinha == R_CAT) {
      snprintf(f->base, sizeof f->base, "https://addon.invalid/x");
      snprintf(f->catId, sizeof f->catId, "%s", rw->chave);
    }
    snprintf(slugs, sizeof slugs, "%s", rw->slugs);
    for (tok = strtok_r(slugs, " ", &sv); tok && nl < 64; tok = strtok_r(NULL, " ", &sv))
      lista[nl++] = tok;
    f->ini = total;
    f->n = rw->n;
    for (int i = 0; i < rw->n; i++) {
      CatItem *c = &itens[total + i];
      snprintf(c->imdb, sizeof c->imdb, "tt8%02d%04d", k, i);
      if (rw->tipoLinha == R_PESSOAS) {
        int d = i % 6;
        snprintf(c->titulo, sizeof c->titulo, "%s", DIRETORES[d][0]);
        snprintf(c->tipo, sizeof c->tipo, "person");
        if (dirArte) snprintf(c->poster, sizeof c->poster, "%s/f01/person-%s.jpg", dirArte, DIRETORES[d][1]);
        else snprintf(c->poster, sizeof c->poster, "deploy/app/art/poster/%02d.jpg", 20 + d);
        snprintf(c->backdrop, sizeof c->backdrop, "%s", c->poster);
        continue;
      }
      const char *sg = nl ? lista[i % nl] : "dune-part-two";
      if (rw->tipoLinha == R_CW_F00 && !strncmp(sg, "unknown-", 8)) {
        static const struct { const char *id; int prog, temp, ep; } UNK[3] = {
          { "tt9813792", 85, 4, 9 },
          { "tt30144839", 55, 0, 0 },
          { "tt33332385", 25, 1, 1 },
        };
        int ui = sg[8] >= '1' && sg[8] <= '3' ? sg[8] - '1' : 0;
        snprintf(c->imdb, sizeof c->imdb, "%s", UNK[ui].id);
        snprintf(c->titulo, sizeof c->titulo, "%s", UNK[ui].id);
        snprintf(c->tipo, sizeof c->tipo, UNK[ui].temp > 0 ? "series" : "movie");
        c->progresso = UNK[ui].prog;
        c->temporada = UNK[ui].temp;
        c->episodio = UNK[ui].ep;
        continue;
      }
      const Tit *t = tit(sg);
      if (!strcmp(sg, "martian")) snprintf(c->imdb, sizeof c->imdb, "tt3659388");
      else if (!strcmp(sg, "fallout")) snprintf(c->imdb, sizeof c->imdb, "tt12637874");
      else if (!strcmp(sg, "prestige")) snprintf(c->imdb, sizeof c->imdb, "tt0482571");
      else if (!strcmp(sg, "severance")) snprintf(c->imdb, sizeof c->imdb, "tt11280740");
      else if (!strcmp(sg, "past-lives")) snprintf(c->imdb, sizeof c->imdb, "tt13238346");
      else if (!strcmp(sg, "the-bear")) snprintf(c->imdb, sizeof c->imdb, "tt14452776");
      else if (!strcmp(sg, "oppenheimer")) snprintf(c->imdb, sizeof c->imdb, "tt15398776");
      else if (!strcmp(sg, "dune-part-two")) snprintf(c->imdb, sizeof c->imdb, "tt15239678");
      else if (!strcmp(sg, "arrival")) snprintf(c->imdb, sizeof c->imdb, "tt2543164");
      else if (!strcmp(sg, "andor")) snprintf(c->imdb, sizeof c->imdb, "tt9253284");
      else if (!strcmp(sg, "nope")) snprintf(c->imdb, sizeof c->imdb, "tt10954984");
      else if (!strcmp(sg, "talk-to-me")) snprintf(c->imdb, sizeof c->imdb, "tt10638522");
      else if (!strcmp(sg, "smile")) snprintf(c->imdb, sizeof c->imdb, "tt15474916");

      snprintf(c->titulo, sizeof c->titulo, "%s", t->titulo);
      snprintf(c->tipo, sizeof c->tipo, "%s", t->tipo);
      snprintf(c->genero, sizeof c->genero, "%s", t->genero);
      snprintf(c->meta, sizeof c->meta, "%s", t->meta);
      snprintf(c->sinopse, sizeof c->sinopse, "%s", t->sinopse);
      c->nota = t->nota;
      c->ranking = i + 1;
      arte(c->backdrop, sizeof c->backdrop, t->slug, "hero");
      snprintf(c->backdropCatalogo, sizeof c->backdropCatalogo, "%s", c->backdrop);
      arte(c->poster, sizeof c->poster, t->slug, "poster");
      if (!c->poster[0]) snprintf(c->poster, sizeof c->poster, "%s", c->backdrop);
      if (!(rw->semLogo && i < 2))
        arte(c->logo, sizeof c->logo, t->slug, "logo");
      if (rw->tipoLinha == R_CW || rw->tipoLinha == R_CW_F00) {
        static const struct { const char *slug; int prog, resta, temp, ep; } CW[] = {
          { "martian", 40, 86, 0, 0 },
          { "fallout", 70, 18, 1, 1 },
          { "prestige", 15, 110, 0, 0 },
          { "andor", 60, 38, 2, 3 },
          { "the-bear", 30, 24, 3, 2 },
          { "severance", 50, 22, 2, 4 },
        };
        for (int q = 0; q < (int)(sizeof CW / sizeof *CW); q++) {
          if (!strcmp(CW[q].slug, t->slug)) {
            c->progresso = CW[q].prog;
            c->restanteMin = CW[q].resta;
            c->temporada = CW[q].temp;
            c->episodio = CW[q].ep;
          }
        }
      }
    }
    total += rw->n;
  }
  cat_definir_tudo(itens, total, fils, nf);
  return total;
}

static void defTipo(const char *chave, int tipo) {
  // O registro da fileira so existe depois da primeira sincronizacao da home;
  // fil_definir_tipo numa chave ainda nao registrada falha em silencio. Bombeia
  // quadros ate valer (idem ao que acontece no caminho do menu da pessoa).
  for (int t = 0; t < 40 && fil_tipo(chave) != tipo; t++) {
    fil_previa_estilo(chave, tipo, FIL_TAM_PADRAO, 0);
    fil_definir_tipo(chave, tipo);
    fil_previa_estilo(chave, tipo, FIL_TAM_PADRAO, 1);
    if (fil_tipo(chave) == tipo) break;
    quadros(6, NULL);
  }
}

static int focarCena(const Cena *cn) {
  const char *alvo = cn->focoChave;
  if (!strcmp(alvo, "@hero")) {
    home_ir_topo();
    quadros(20, NULL);
    for (int c = 0; c < cn->focoCol; c++) { teclaHome(SDLK_RIGHT); quadros(15, NULL); }
    return home_hero_focado();
  }
  if (!strcmp(alvo, "@studios")) alvo = colStudios;
  if (!strcmp(alvo, "@streaming")) alvo = colStreaming;
  home_ir_topo();
  quadros(25, NULL);
  const char *f = NULL;
  for (int d = 0; d < 12; d++) {
    teclaHome(SDLK_DOWN);
    quadros(22, NULL);
    f = home_fileira_focada();
    if (f && !strcmp(f, alvo)) break;
  }
  for (int d = 0; d < 12 && (!f || strcmp(f, alvo)); d++) {
    teclaHome(SDLK_UP);
    quadros(22, NULL);
    f = home_fileira_focada();
  }
  if (!f || strcmp(f, alvo)) {
    fprintf(stderr, "[f01] %s: fileira %s nao alcancada (foco=%s)\n",
            cn->spec, alvo, f ? f : "-");
    return 0;
  }
  int col = cn->focoCol;
  if (col < 0) {
    teclaHome(SDLK_RIGHT);
    quadros(25, NULL);
    for (int c = 0; c < 30; c++) teclaHome(SDLK_RIGHT);
    quadros(12, NULL);
  } else {
    for (int c = 0; c < col; c++) {
      teclaHome(SDLK_RIGHT);
      quadros(8, NULL);
    }
  }
  int got = home_coluna_focada(), n = home_fileira_n(alvo), quer = col < 0 ? n : col;
  if (got != quer) {
    fprintf(stderr, "[f01] %s: coluna %d != %d em %s (n=%d)\n", cn->spec, got, quer, alvo, n);
    return 0;
  }
  return 1;
}

// --- LOTE 2: 22 specs da Dinamica --------------------------------------------
static const Cena CENAS_LOTE2[] = {
  { "OcDC2", "after-dinamica-topo-cw-em-foco-origem-da-transicao.png", HOME_LAYOUT_DINAMICA,
    { { "continue_watching", "Continue Watching", 0, 0, R_CW, CW5, 6, 0 },
      { "horror", "Latest Horror", FIL_TIPO_RICO, 1, R_CAT, HORROR, 18, 0 },
      { "toprated", "Top Rated", FIL_TIPO_CARTAZ, 1, R_CAT, "oppenheimer " TOPR, 20, 0 } },
    0, "continue_watching", 0, 0, 0 },
  { "j1iCL", "after-dinamica-topo-transicao-65-hero-sobe-com-as-fileiras.png", HOME_LAYOUT_DINAMICA,
    { { "continue_watching", "Continue Watching", 0, 0, R_CW, CW5, 6, 0 },
      { "horror", "Latest Horror", FIL_TIPO_RICO, 1, R_CAT, HORROR, 18, 0 },
      { "toprated", "Top Rated", FIL_TIPO_CARTAZ, 1, R_CAT, "oppenheimer " TOPR, 20, 0 } },
    0, "continue_watching", 0, 0, 1 },
  { "FnOT8", "after-dinamica-topo-assentado-hero-fora-luz-de-fundo.png", HOME_LAYOUT_DINAMICA,
    { { "continue_watching", "Continue Watching", 0, 0, R_CW, CW5, 6, 0 },
      { "horror", "Latest Horror", FIL_TIPO_RICO, 1, R_CAT, HORROR, 18, 0 },
      { "toprated", "Top Rated", FIL_TIPO_CARTAZ, 1, R_CAT, "oppenheimer " TOPR, 20, 0 } },
    0, "horror", 0, 0, 0 },
  { "bo8Ag", "after-dinamica-topo-assentado-dir-mesma-fileira.png", HOME_LAYOUT_DINAMICA,
    { { "continue_watching", "Continue Watching", 0, 0, R_CW, CW5, 6, 0 },
      { "horror", "Latest Horror", FIL_TIPO_RICO, 1, R_CAT, HORROR, 18, 0 },
      { "toprated", "Top Rated", FIL_TIPO_CARTAZ, 1, R_CAT, "oppenheimer " TOPR, 20, 0 } },
    0, "horror", 1, 0, 0 },
  { "snCCw", "after-dinamica-topo-piloto-hero-visivel-latest-horror.png", HOME_LAYOUT_DINAMICA,
    { { "horror", "Latest Horror", FIL_TIPO_RICO, 1, R_CAT, HORROR, 18, 0 },
      { "toprated", "Top Rated", FIL_TIPO_CARTAZ, 1, R_CAT, "oppenheimer " TOPR, 20, 0 } },
    0, "horror", 1, 0, 0 },
  { "LBPZk", "after-dinamica-sem-hero-destaque-grande-em-foco.png", HOME_LAYOUT_DINAMICA,
    { { "continue_watching", "Continue Watching", 0, 0, R_CW, CW5, 6, 0 },
      { "scifi", "Sci-fi picks for you", FIL_TIPO_DESTAQUE, 1, R_CAT, SCIFI_DEST, 14, 0 },
      { "horror", "Latest Horror", FIL_TIPO_RICO, 1, R_CAT, HORROR, 18, 0 } },
    0, "scifi", 0, 0, 0 },
  { "xM67d", "after-dinamica-sem-hero-dir-no-destaque-1o-rico.png", HOME_LAYOUT_DINAMICA,
    { { "continue_watching", "Continue Watching", 0, 0, R_CW, CW5, 6, 0 },
      { "scifi", "Sci-fi picks for you", FIL_TIPO_DESTAQUE, 1, R_CAT, SCIFI_DEST, 14, 0 },
      { "horror", "Latest Horror", FIL_TIPO_RICO, 1, R_CAT, HORROR, 18, 0 } },
    0, "scifi", 1, 0, 0 },
  { "lpX5t", "after-dinamica-sem-hero-rico-em-foco-top-10-abaixo.png", HOME_LAYOUT_DINAMICA,
    { { "continue_watching", "Continue Watching", 0, 0, R_CW, CW5, 6, 0 },
      { "scifi", "Sci-fi picks for you", FIL_TIPO_RICO, 1, R_CAT, SCIFI, 14, 0 },
      { "top10_movies", "Top 10 Movies today", FIL_TIPO_RANKING, 1, R_CAT, TOP10, 10, 0 } },
    0, "scifi", 2, 0, 0 },
  { "hodR6", "after-dinamica-sem-hero-top-10-em-foco.png", HOME_LAYOUT_DINAMICA,
    { { "continue_watching", "Continue Watching", 0, 0, R_CW, CW5, 6, 0 },
      { "scifi", "Sci-fi picks for you", FIL_TIPO_RICO, 1, R_CAT, SCIFI, 14, 0 },
      { "top10_movies", "Top 10 Movies today", FIL_TIPO_RANKING, 1, R_CAT, TOP10, 10, 0 },
      { "directors", "Directors", FIL_TIPO_REDONDA, 1, R_PESSOAS, "", 6, 0 } },
    0, "top10_movies", 0, 0, 0 },
  { "NBVEE", "after-dinamica-sem-hero-pastas-diretores-e-redondo.png", HOME_LAYOUT_DINAMICA,
    // NBVEE: so colecoes — Studios (foco no DC) -> Directors -> Streaming.
    { { "directors", "Directors", FIL_TIPO_REDONDA, 1, R_PESSOAS, "", 6, 0 } },
    2, "@studios", 0, 0, 0 },
  { "xJ7IO", "after-dinamica-sem-hero-see-all-no-fim-batida-de-borda.png", HOME_LAYOUT_DINAMICA,
    { { "continue_watching", "Continue Watching", 0, 0, R_CW, CW5, 6, 0 },
      { "scifi", "Sci-fi picks for you", FIL_TIPO_RICO, 1, R_CAT, SCIFI, 7, 0 },
      { "top10_movies", "Top 10 Movies today", FIL_TIPO_RANKING, 1, R_CAT, TOP10, 10, 0 } },
    0, "scifi", -1, 0, 0 },
  { "JwtyQ", "after-dinamica-sem-hero-titulo-em-texto-sem-marca-titulo-longo.png", HOME_LAYOUT_DINAMICA,
    { { "continue_watching", "Continue Watching", 0, 0, R_CW, CW5, 6, 0 },
      { "because_watched", "Because you watched Past Lives", FIL_TIPO_RICO, 1, R_CAT, LONGTXT, 12, 1 },
      { "toprated", "Top Rated", FIL_TIPO_CARTAZ, 1, R_CAT, "the-bear " TOPR, 20, 0 } },
    0, "because_watched", 1, 0, 0 },
  { "XbYhu", "after-catalogo-paisagem-l.png", HOME_LAYOUT_DINAMICA,
    { { "continue_watching", "Continue Watching", 0, 0, R_CW, CW5, 6, 0 },
      { "featured", "Featured this week", FIL_TIPO_LARGA, 2, R_CAT, SCIFI, 12, 0 },
      { "toprated", "Top Rated", FIL_TIPO_CARTAZ, 1, R_CAT, TOPR, 20, 0 } },
    0, "featured", 1, 0, 0 },
  { "bTp3F", "after-catalogo-destaque-43-g.png", HOME_LAYOUT_DINAMICA,
    { { "continue_watching", "Continue Watching", 0, 0, R_CW, CW5, 6, 0 },
      { "featured", "Featured 4:3", FIL_TIPO_DESTAQUE_QUADRADO_G, 2, R_CAT, SCIFI, 10, 0 },
      { "toprated", "Top Rated", FIL_TIPO_CARTAZ, 1, R_CAT, TOPR, 20, 0 } },
    0, "featured", 1, 0, 0 },
  { "rR4M1", "after-catalogo-destaque-43-m.png", HOME_LAYOUT_DINAMICA,
    { { "continue_watching", "Continue Watching", 0, 0, R_CW, CW5, 6, 0 },
      { "featured", "Featured 4:3", FIL_TIPO_DESTAQUE_QUADRADO_M, 1, R_CAT, SCIFI, 10, 0 },
      { "toprated", "Top Rated", FIL_TIPO_CARTAZ, 1, R_CAT, TOPR, 20, 0 } },
    0, "featured", 1, 0, 0 },
  { "d5PjkV", "after-catalogo-palco.png", HOME_LAYOUT_DINAMICA,
    { { "continue_watching", "Continue Watching", 0, 0, R_CW, CW5, 6, 0 },
      { "featured", "On stage", FIL_TIPO_PALCO, 1, R_CAT, SCIFI, 12, 0 },
      { "toprated", "Top Rated", FIL_TIPO_COLECAO, 1, R_CAT, "blade-runner-2049 andor the-bear the-batman nope", 20, 0 } },
    0, "featured", 1, 0, 0 },
  { "Yba4H", "after-catalogo-heroi.png", HOME_LAYOUT_DINAMICA,
    { { "continue_watching", "Continue Watching", 0, 0, R_CW, CW5, 6, 0 },
      { "featured", "Nuvio picks", FIL_TIPO_HEROI, 1, R_CAT, SCIFI, 10, 0 },
      { "toprated", "Top Rated", FIL_TIPO_CARTAZ, 1, R_CAT, TOPR, 20, 0 } },
    0, "featured", 1, 0, 0 },
  { "Jlrpo", "after-catalogo-poster-grande-g.png", HOME_LAYOUT_DINAMICA,
    { { "continue_watching", "Continue Watching", 0, 0, R_CW, CW5, 6, 0 },
      { "featured", "Large posters", FIL_TIPO_POSTER_GRANDE_G, 2, R_CAT, SCIFI, 12, 0 },
      { "toprated", "Top Rated", FIL_TIPO_CARTAZ, 1, R_CAT, TOPR, 20, 0 } },
    0, "featured", 1, 0, 0 },
  { "H6mAd", "after-catalogo-poster-grande-m.png", HOME_LAYOUT_DINAMICA,
    { { "continue_watching", "Continue Watching", 0, 0, R_CW, CW5, 6, 0 },
      { "featured", "Large posters", FIL_TIPO_POSTER_GRANDE, 1, R_CAT, SCIFI, 12, 0 },
      { "toprated", "Top Rated", FIL_TIPO_CARTAZ, 1, R_CAT, TOPR, 20, 0 } },
    0, "featured", 1, 0, 0 },
  { "sa7Fh", "after-catalogo-heroi-dividido.png", HOME_LAYOUT_DINAMICA,
    { { "continue_watching", "Continue Watching", 0, 0, R_CW, CW5, 6, 0 },
      { "featured", "Split hero", FIL_TIPO_HEROI_DIVIDIDO, 1, R_CAT, SCIFI, 12, 0 },
      { "toprated", "Top Rated", FIL_TIPO_CARTAZ, 1, R_CAT, TOPR, 20, 0 } },
    0, "featured", 1, 0, 0 },
  { "N7ACm", "after-catalogo-top10-fim-da-fileira.png", HOME_LAYOUT_DINAMICA,
    { { "top10_movies", "Top 10 Movies today", FIL_TIPO_RANKING, 1, R_CAT, TOP10, 10, 0 } },
    0, "top10_movies", 9, 0, 0 },
};

static const Cena CENA_AKQ49 = {
  "akq49", "after-dinamica-sem-hero-ultima-fileira-aviso-de-fim.png", HOME_LAYOUT_DINAMICA,
  { { "toprated", "Top Rated", FIL_TIPO_CARTAZ, 1, R_CAT, TOPR, 20, 0 },
    { "scifi", "Sci-fi picks for you", FIL_TIPO_CARTAZ, 1, R_CAT, SCIFI, 14, 0 },
    { "canon", "Canon & Best-Of", FIL_TIPO_CARTAZ, 1, R_CAT, CANON, 12, 0 },
    { "extra1", "Extra one", FIL_TIPO_CARTAZ, 1, R_CAT, TOPR, 8, 0 },
    { "extra2", "Extra two", FIL_TIPO_CARTAZ, 1, R_CAT, TOPR, 8, 0 } },
  0, "canon", 0, 3, 0
};

static int rodarCena(const char *saidaApp, const Cena *cn) {
  char png[900];
  heroLigado = strstr(cn->arquivo, "sem-hero") ? 0 : 1;
  ajusta(cn->layout, 0, 0, 0, 0);
  if (provaFluxo00)
    assert(ajustes_hero_cheio() && ajustes_hero_fonte() == ARTEHERO_CATALOGO && !ajustes_hero_arte_diferente());
  if (cn->limite) fil_definir_limite(cn->limite);
  if (cn->colecoes) colecoes(cn->colecoes);
  else col_definir_json("{\"collections\":[]}");
  montarCena(cn);
  home_abrir_sessao();
  home_teste_carrossel_parado(1);
  quadros(4, NULL);
  for (int k = 0; k < 6 && cn->rows[k].chave; k++) {
    if (cn->rows[k].filTipo) {
      fil_previa_estilo(cn->rows[k].chave, cn->rows[k].filTipo, cn->rows[k].filTam, 0);
      fil_previa_estilo(cn->rows[k].chave, cn->rows[k].filTipo, cn->rows[k].filTam, 1);
      fil_definir_tipo(cn->rows[k].chave, cn->rows[k].filTipo);
    }
  }
  if (cn->colecoes == 2) {
    fil_definir_tipo(colStreaming, FIL_TIPO_REDONDA);
    // NBVEE: Studios -> Directors -> Streaming.
    for (int m = 0; m < 4; m++) homefil_mover(colStudios, -1);
    for (int m = 0; m < 4; m++) homefil_mover(colStreaming, 1);
  }
  quadros(40, NULL);
  if (!focarCena(cn)) return 0;

  if (cn->transicao65) {
    // j1iCL: desce de CW para Latest Horror e captura no quadro ~65% (hero a ~0,35).
    quadros(80, NULL);
    teclaHome(SDLK_DOWN);
    int capturou = 0;
    for (int q = 0; q < 60; q++) {
      quadroUnico(1.0f / 60.0f, NULL);
      float ha = home_din_hero_alfa();
      if (!capturou && ha <= 0.36f) {
        snprintf(png, sizeof png, "%s/%s", saidaApp, cn->arquivo);
        gravar(png);
        capturou = 1;
        break;
      }
    }
    if (!capturou) {
      snprintf(png, sizeof png, "%s/%s", saidaApp, cn->arquivo);
      quadroUnico(1.0f / 60.0f, png);
    }
  } else {
    quadros(120, NULL);
    if (cn->focoCol < 0) {
      teclaHome(SDLK_RIGHT);
      quadros(3, NULL);
    }
    snprintf(png, sizeof png, "%s/%s", saidaApp, cn->arquivo);
    quadros(1, png);
  }
  if (provaFluxo00) {
    float alvo = !strcmp(cn->focoChave, "@hero") ? -NV_HOME_HERO_EMPURRA : NV_SHELF_TOP - 712.0f;
    assert(fabsf(home_scroll_y_dbg() - alvo) < 1.0f);
  }
  printf("[f01] %s %s foco=%s/%s scrollY=%.0f\n", cn->spec, cn->arquivo,
         home_fileira_focada(), home_rastro_foco(), home_scroll_y_dbg());
  return 1;
}

// --- LOTE 3: 11 specs de Menu do cartao + Row style --------------------------
static void fecharCtxSeAberto(void) {
  mockTraktEstado = 0;
  for (int i = 0; i < 6 && ctx_aberto(); i++) {
    teclaCtx(SDLK_ESCAPE);
    quadros(15, NULL);
  }
}

static void abrirRowStyleDoMenu(void) {
  okLongoHome();
  assert(ctx_aberto());
  // Ultima/penultima entrada do menu na Home e "Estilo da fileira" antes de "Opcoes da fileira".
  for (int i = 0; i < 12; i++) teclaCtx(SDLK_DOWN);
  teclaCtx(SDLK_UP);
  quadros(4, NULL);
  teclaCtx(SDLK_RETURN);
  quadros(35, NULL);
  if (ctx_estilo_t() < 0.5f) {
    // Caso nao haja "Opcoes da fileira", a ultima entrada ja era "Estilo da fileira".
    fecharCtxSeAberto();
    okLongoHome();
    for (int i = 0; i < 12; i++) teclaCtx(SDLK_DOWN);
    quadros(4, NULL);
    teclaCtx(SDLK_RETURN);
    quadros(35, NULL);
  }
  assert(ctx_aberto() && ctx_estilo_t() > 0.8f);
}

static int rodarLote3(const char *saidaApp) {
  char png[900];
  int ok = 1;
  Cena baseDin = {
    "iinSL", "", HOME_LAYOUT_DINAMICA,
    { { "continue_watching", "Continue Watching", 0, 0, R_CW, CW5, 6, 0 },
      { "scifi", "Sci-fi picks for you", FIL_TIPO_RICO, 1, R_CAT, SCIFI, 14, 0 },
      { "toprated", "Top Rated", FIL_TIPO_CARTAZ, 1, R_CAT, TOPR, 20, 0 } },
    0, "scifi", 1, 0, 0
  };

  // 1. iinSL, Tj2mp, R61Ml (Menu do cartao)
  mockTraktAtivo = 1;
  mockTraktEstado = 0;
  mockDiscoverAtivo = 1;
  ajusta(HOME_LAYOUT_DINAMICA, 0, 0, 0, 1);
  col_definir_json("{\"collections\":[]}");
  montarCena(&baseDin);
  home_abrir_sessao();
  home_teste_carrossel_parado(1);
  quadros(4, NULL);
  defTipo("scifi", FIL_TIPO_RICO);
  quadros(30, NULL);
  assert(focarCena(&baseDin));
  quadros(90, NULL);

  HomeItem focoAntes;
  char imdbFoco[64] = "";
  assert(home_item_focado(&focoAntes));
  if (focoAntes.indice >= 0 && cat_item(focoAntes.indice))
    snprintf(imdbFoco, sizeof imdbFoco, "%s", cat_item(focoAntes.indice)->imdb);
  assert(imdbFoco[0] && !salvos_tem(imdbFoco));
  okLongoHome();
  assert(ctx_aberto());
  quadros(35, NULL);
  snprintf(png, sizeof png, "%s/after-menu-cartao-passo-1-ok-longo-abre.png", saidaApp);
  quadros(1, png);
  printf("[f01] iinSL after-menu-cartao-passo-1-ok-longo-abre.png foco=menu/view-details\n");

  // Tj2mp: desce ate Row style
  for (int i = 0; i < 16; i++) teclaCtx(SDLK_DOWN);
  teclaCtx(SDLK_UP);
  quadros(25, NULL);
  snprintf(png, sizeof png, "%s/after-menu-cartao-passo-2-baixo-ate-row-style.png", saidaApp);
  quadros(1, png);
  printf("[f01] Tj2mp after-menu-cartao-passo-2-baixo-ate-row-style.png foco=menu/row-style\n");

  // R61Ml: sobe ate Save (indice 1). O contrato vigente nao e mais um estado
  // visual "Saving": a confirmacao local e imediata e o POST remoto segue na
  // fila duravel. Prova funcional: com o Trakt ficticio ainda PENDENTE, o
  // titulo ja entrou nos Salvos locais e Back continua ativo no menu.
  for (int i = 0; i < 16; i++) teclaCtx(SDLK_UP);
  teclaCtx(SDLK_DOWN);
  quadros(10, NULL);
  teclaCtx(SDLK_RETURN);
  quadros(25, NULL);
  assert(salvos_tem(imdbFoco));
  assert(mockTraktEstado == 1);
  snprintf(png, sizeof png, "%s/after-menu-cartao-confirmacao-local-back-ativo.png", saidaApp);
  quadros(1, png);
  teclaCtx(SDLK_ESCAPE);
  quadros(25, NULL);
  assert(!ctx_aberto());
  mockTraktEstado = 0;
  mockDiscoverAtivo = 0;
  printf("[f01] R61Ml after-menu-cartao-confirmacao-local-back-ativo.png foco=menu/confirmacao-local\n");

  // 2. Yahxt: Row style Dinamica, Rich em foco
  abrirRowStyleDoMenu();
  quadros(25, NULL);
  snprintf(png, sizeof png, "%s/after-row-style-dinamica-estilo-atual-rich-em-foco.png", saidaApp);
  quadros(1, png);
  printf("[f01] Yahxt after-row-style-dinamica-estilo-atual-rich-em-foco.png foco=rowstyle/rich\n");

  // TXZTE: prévia em Poster + foco no tamanho L
  teclaCtx(SDLK_RIGHT); // Poster
  quadros(10, NULL);
  teclaCtx(SDLK_DOWN);  // linha 2 da grade
  teclaCtx(SDLK_DOWN);  // barra de tamanho
  teclaCtx(SDLK_RIGHT); // tamanho L (se estava em M)
  quadros(30, NULL);
  snprintf(png, sizeof png, "%s/after-row-style-foco-no-tamanho-previa-em-poster.png", saidaApp);
  quadros(1, png);
  printf("[f01] TXZTE after-row-style-foco-no-tamanho-previa-em-poster.png foco=rowstyle/size-L\n");

  // Mo9Ef: foco em More styles com prévia mantida
  teclaCtx(SDLK_RIGHT);
  teclaCtx(SDLK_RIGHT);
  quadros(25, NULL);
  snprintf(png, sizeof png, "%s/after-row-style-foco-em-more-styles-previa-mantida.png", saidaApp);
  quadros(1, png);
  printf("[f01] Mo9Ef after-row-style-foco-em-more-styles-previa-mantida.png foco=rowstyle/more-styles\n");

  // ufo31: lista de More styles aberta com Timeline em prévia
  teclaCtx(SDLK_RETURN);
  quadros(12, NULL);
  for (int i = 0; i < 6; i++) {
    if (fil_tipo("scifi") == FIL_TIPO_LINHA_TEMPO) break;
    teclaCtx(SDLK_DOWN);
    quadros(8, NULL);
  }
  quadros(30, NULL);
  snprintf(png, sizeof png, "%s/after-row-style-lista-de-more-styles-aberta.png", saidaApp);
  quadros(1, png);
  printf("[f01] ufo31 after-row-style-lista-de-more-styles-aberta.png foco=rowstyle/more-list-timeline\n");
  fecharCtxSeAberto();

  // aaxdQ: estilo salvo na lista (Timeline) -> abrir Row style foca More styles
  defTipo("scifi", FIL_TIPO_LINHA_TEMPO);
  quadros(35, NULL);
  abrirRowStyleDoMenu();
  quadros(25, NULL);
  snprintf(png, sizeof png, "%s/after-row-style-estilo-atual-so-na-lista.png", saidaApp);
  quadros(1, png);
  printf("[f01] aaxdQ after-row-style-estilo-atual-so-na-lista.png foco=rowstyle/more-styles-checked\n");
  fecharCtxSeAberto();

  // 3. hIac1 & Q1iDCA (Moderna: Large featured travado + pulo sobre celula travada)
  Cena baseMod = {
    "hIac1", "", HOME_LAYOUT_MODERNA,
    { { "toprated", "Top Rated", FIL_TIPO_CARTAZ, 1, R_CAT, TOPR, 20, 0 },
      { "scifi", "Sci-fi picks for you", FIL_TIPO_RICO, 1, R_CAT, SCIFI, 14, 0 } },
    0, "toprated", 1, 0, 0
  };
  ajusta(HOME_LAYOUT_MODERNA, 0, 0, 0, 1);
  montarCena(&baseMod);
  home_abrir_sessao();
  home_teste_carrossel_parado(1);
  quadros(4, NULL);
  defTipo("toprated", FIL_TIPO_CARTAZ);
  quadros(30, NULL);
  assert(focarCena(&baseMod));
  quadros(80, NULL);
  abrirRowStyleDoMenu();
  quadros(25, NULL);
  snprintf(png, sizeof png, "%s/after-row-style-moderna-top-rated-em-poster-large-featured-travado.png", saidaApp);
  quadros(1, png);
  printf("[f01] hIac1 after-row-style-moderna-top-rated-em-poster-large-featured-travado.png foco=rowstyle/poster\n");

  // Q1iDCA: Top 10 -> Direita pula Large featured travado -> Folders · round
  teclaCtx(SDLK_LEFT);  // Rich (0)
  teclaCtx(SDLK_DOWN);  // Top 10 (3)
  teclaCtx(SDLK_RIGHT); // pula (4) -> Folders · round (5)
  quadros(30, NULL);
  snprintf(png, sizeof png, "%s/after-row-style-dir-em-top-10-pula-a-celula-travada.png", saidaApp);
  quadros(1, png);
  printf("[f01] Q1iDCA after-row-style-dir-em-top-10-pula-a-celula-travada.png foco=rowstyle/folders-round\n");
  fecharCtxSeAberto();

  // 4. UiOgU: Padrao, original Rich, prévia em Poster, Back restaura Rich
  Cena basePad = {
    "UiOgU", "", HOME_LAYOUT_PADRAO,
    { { "scifi", "Sci-fi picks for you", FIL_TIPO_RICO, 1, R_CAT, SCIFI, 14, 0 },
      { "toprated", "Top Rated", FIL_TIPO_CARTAZ, 1, R_CAT, TOPR, 20, 0 } },
    0, "scifi", 1, 0, 0
  };
  ajusta(HOME_LAYOUT_PADRAO, 0, 0, 0, 1);
  montarCena(&basePad);
  home_abrir_sessao();
  home_teste_carrossel_parado(1);
  quadros(4, NULL);
  defTipo("scifi", FIL_TIPO_RICO);
  quadros(30, NULL);
  assert(focarCena(&basePad));
  quadros(80, NULL);
  abrirRowStyleDoMenu();
  teclaCtx(SDLK_RIGHT); // Poster (prévia)
  quadros(30, NULL);
  assert(fil_tipo("scifi") == FIL_TIPO_CARTAZ);
  snprintf(png, sizeof png, "%s/after-row-style-padrao-previa-em-poster-original-rich.png", saidaApp);
  quadros(1, png);
  // Prova funcional: Back restaura o estilo original Rich!
  fecharCtxSeAberto();
  assert(fil_tipo("scifi") == FIL_TIPO_RICO);
  printf("[f01] UiOgU after-row-style-padrao-previa-em-poster-original-rich.png foco=rowstyle/poster-preview\n");

  mockTraktAtivo = 0;
  return ok;
}

// --- LOTE 4: 23 specs da Fileira Social M5 (+ vazio secundario + Row style) --
static void popularFeedSintetico(int semLogoPastLives) {
  long long agora = (long long)time(NULL);
  struct tm tmAgora;
  time_t agoraT = (time_t)agora;
  localtime_r(&agoraT, &tmAgora);
  int daysBack = (tmAgora.tm_wday - 4 + 7) % 7;
  if (daysBack < 2 || daysBack > 6) daysBack = 3;
  struct tm tmThu = tmAgora;
  tmThu.tm_hour = (daysBack == 2) ? 2 : 12;
  tmThu.tm_min = 0; tmThu.tm_sec = 0;
  tmThu.tm_mday -= daysBack;
  time_t thuNoon = mktime(&tmThu);
  long long dtThu = agora - (long long)thuNoon;
  if (dtThu < 46LL * 3600LL || dtThu >= 6LL * 86400LL + 14400LL) dtThu = 3LL * 86400LL;
  SvEvento ev[18];
  memset(ev, 0, sizeof ev);
  int n = 0;
  struct {
    const char *pid, *pnome, *slug, *imdb, *tipo;
    int acao, reacao, temp, ep, resta;
    long long dtSeg;
  } dados[] = {
    // Severance: 5 amigos (Maya recente S2E4 2h, Leo, Iris, Theo, Nina; 2 gostaram)
    { "nuvio:maya", "Maya", "severance", "tt11280740", "series", SV_FIM, SV_REAC_GOSTOU, 2, 4, -1, 7200 },
    { "nuvio:leo",  "Leo",  "severance", "tt11280740", "series", SV_FIM, SV_REAC_GOSTOU, 2, 3, -1, 18000 },
    { "nuvio:iris", "Iris", "severance", "tt11280740", "series", SV_FIM, SV_REAC_NADA,   2, 2, -1, 90000 },
    { "nuvio:theo", "Theo", "severance", "tt11280740", "series", SV_FIM, SV_REAC_NADA,   2, 1, -1, 180000 },
    { "nuvio:nina", "Nina", "severance", "tt11280740", "series", SV_FIM, SV_REAC_NADA,   1, 9, -1, 250000 },
    // Past Lives: 4 amigos (Leo 2h gostou, Iris, Theo, Nina gostou)
    { "nuvio:leo",  "Leo",  "past-lives", "tt13238346", "movie", SV_FIM, SV_REAC_GOSTOU, 0, 0, -1, 7500 },
    { "nuvio:iris", "Iris", "past-lives", "tt13238346", "movie", SV_FIM, SV_REAC_GOSTOU, 0, 0, -1, 95000 },
    { "nuvio:theo", "Theo", "past-lives", "tt13238346", "movie", SV_FIM, SV_REAC_NADA,   0, 0, -1, 300000 },
    { "nuvio:nina", "Nina", "past-lives", "tt13238346", "movie", SV_FIM, SV_REAC_NADA,   0, 0, -1, 400000 },
    // The Bear: 3 amigos
    { "nuvio:nina", "Nina", "the-bear", "tt14452776", "series", SV_FIM, SV_REAC_NADA, 3, 2, -1, 88000 },
    { "nuvio:iris", "Iris", "the-bear", "tt14452776", "series", SV_FIM, SV_REAC_NADA, 3, 1, -1, 175000 },
    { "nuvio:leo",  "Leo",  "the-bear", "tt14452776", "series", SV_FIM, SV_REAC_NADA, 2, 10, -1, 260000 },
    // Oppenheimer: 3 amigos
    { "nuvio:leo",  "Leo",  "oppenheimer", "tt15398776", "movie", SV_FIM, SV_REAC_GOSTOU, 0, 0, -1, 210000 },
    { "nuvio:maya", "Maya", "oppenheimer", "tt15398776", "movie", SV_FIM, SV_REAC_NADA,   0, 0, -1, 220000 },
    { "nuvio:theo", "Theo", "oppenheimer", "tt15398776", "movie", SV_FIM, SV_REAC_NADA,   0, 0, -1, 230000 },
    // Dune: Part Two & Arrival & Andor (para preencher C1 / C2)
    { "nuvio:iris", "Iris", "dune-part-two", "tt15239678", "movie", SV_FIM, SV_REAC_GOSTOU, 0, 0, -1, 92000 },
    { "nuvio:nina", "Nina", "arrival",       "tt2543164",  "movie", SV_FIM, SV_REAC_GOSTOU, 0, 0, -1, 270000 },
    { "nuvio:leo",  "Leo",  "andor",         "tt9253284",  "series", SV_FIM, SV_REAC_NADA,  2, 1, -1, 98000 },
  };
  (void)semLogoPastLives;
  for (int i = 0; i < (int)(sizeof dados / sizeof *dados); i++) {
    const Tit *t = tit(dados[i].slug);
    SvEvento *e = &ev[n++];
    snprintf(e->pessoaId, sizeof e->pessoaId, "%s", dados[i].pid);
    snprintf(e->pessoaNome, sizeof e->pessoaNome, "%s", dados[i].pnome);
    e->fonte = SV_FONTE_NUVIO;
    e->acao = dados[i].acao;
    e->reacao = dados[i].reacao;
    snprintf(e->imdb, sizeof e->imdb, "%s", dados[i].imdb);
    snprintf(e->tipo, sizeof e->tipo, "%s", dados[i].tipo);
    snprintf(e->titulo, sizeof e->titulo, "%s", t->titulo);
    arte(e->poster, sizeof e->poster, dados[i].slug, "poster");
    arte(e->arte, sizeof e->arte, dados[i].slug, "hero");
    e->temporada = dados[i].temp;
    e->episodio = dados[i].ep;
    e->pct = -1;
    e->restanteMin = dados[i].resta;
    if (dados[i].dtSeg >= 90000)
      e->quando = agora - (dtThu + (dados[i].dtSeg - 90000) / 100);
    else
      e->quando = agora - dados[i].dtSeg;
  }
  socialvis_definir_feed(ev, n);
}

static void prepararCatalogoSocial(int semLogoPastLives) {
  Cena cn = {
    "soc", "", HOME_LAYOUT_MODERNA,
    { { "movies", "Movies", FIL_TIPO_CARTAZ, 1, R_CAT,
        "dune-part-two oppenheimer nope interstellar arrival blade-runner-2049 the-batman smile severance past-lives the-bear andor", 12, 0 },
      { "toprated", "Top Rated", FIL_TIPO_CARTAZ, 1, R_CAT, TOPR, 20, 0 } },
    0, "movies", 0, 0, 0
  };
  montarCena(&cn);
  if (semLogoPastLives) {
    for (int i = 0; i < 400; i++)
      if (!strcmp(itens[i].imdb, "tt13238346")) itens[i].logo[0] = 0;
    cat_definir_tudo(itens, 32, fils, 2);
  }
}

static void focarSocial(int focarFileiraSocial, int col) {
  home_ir_topo();
  quadros(15, NULL);
  for (int m = 0; m < 5; m++) homefil_mover("social_activity", -1);
  quadros(25, NULL);
  const char *alvo = focarFileiraSocial ? "social_activity" : "movies";
  for (int d = 0; d < 8; d++) {
    teclaHome(SDLK_DOWN);
    quadros(18, NULL);
    const char *f = home_fileira_focada();
    if (f && !strcmp(f, alvo)) break;
  }
  for (int c = 0; c < col; c++) {
    teclaHome(SDLK_RIGHT);
    quadros(10, NULL);
  }
}

static int rodarLote4(const char *saidaApp) {
  char png[900];
  amigosfil_definir_codigo_proprio("MAYA-4821");

  // --- 9 specs de slot `teste` (vazio + carregando) ---
  const struct {
    const char *spec, *arq;
    int layout, carregando, estilo, focarSoc;
  } TESTES[] = {
    { "xUBMP",  "after-social-vazio-moderna.png",        HOME_LAYOUT_MODERNA,  0, 0, 1 },
    { "t4l1FJ", "after-social-vazio-padrao.png",         HOME_LAYOUT_PADRAO,   0, 0, 1 },
    { "F5cWJ",  "after-social-vazio-dinamica.png",       HOME_LAYOUT_DINAMICA, 0, 0, 1 },
    { "OS04Y",  "after-social-vazio-em-repouso.png",     HOME_LAYOUT_MODERNA,  0, 0, 0 },
    { "a5kkw",  "after-social-carregando-b-moderna.png", HOME_LAYOUT_MODERNA,  1, 0, 0 },
    { "k21gYi", "after-social-carregando-b-padrao.png",  HOME_LAYOUT_PADRAO,   1, 0, 0 },
    { "P93kf",  "after-social-carregando-b-dinamica.png",HOME_LAYOUT_DINAMICA, 1, 0, 0 },
    { "i2MsKU", "after-social-carregando-c1.png",        HOME_LAYOUT_MODERNA,  1, 1, 0 },
    { "k84ul",  "after-social-carregando-c2.png",        HOME_LAYOUT_MODERNA,  1, 2, 0 },
  };
  for (int i = 0; i < (int)(sizeof TESTES / sizeof *TESTES); i++) {
    socialvis_definir_feed(NULL, 0);
    amigosfil_definir_carregando(TESTES[i].carregando);
    // Dinamica do Lote 4 e sempre sem-hero (F5cWJ, P93kf): o destaque some e
    // a fileira esqueleto/convite ancora no topo livre.
    heroLigado = TESTES[i].layout == HOME_LAYOUT_DINAMICA ? 0 : 1;
    ajusta(TESTES[i].layout, 1, TESTES[i].estilo, 0, 0);
    col_definir_json("{\"collections\":[]}");
    prepararCatalogoSocial(0);
    home_abrir_sessao();
    home_teste_carrossel_parado(1);
    quadros(15, NULL);
    for (int m = 0; m < 5; m++) homefil_mover("social_activity", -1);
    quadros(25, NULL);
    if (TESTES[i].carregando) {
      if (TESTES[i].layout == HOME_LAYOUT_DINAMICA) {
        // P93kf: "sem foco na fileira" — o esqueleto de Friends watching fica
        // montado como primeira fileira, sem navegacao.
        home_ir_topo();
        quadros(15, NULL);
      } else {
        home_ir_topo();
      }
    } else if (!strcmp(TESTES[i].spec, "OS04Y")) {
      focarSocial(0, 0);
    } else {
      focarSocial(1, 0);
    }
    quadros(80, NULL);
    snprintf(png, sizeof png, "%s/%s", saidaApp, TESTES[i].arq);
    quadros(1, png);
    printf("[f01] %s %s foco=%s/%s scrollY=%.0f\n", TESTES[i].spec, TESTES[i].arq,
           home_fileira_focada(), home_rastro_foco(), home_scroll_y_dbg());
  }
  heroLigado = 1;

  // Prova extra: vazio secundario ("No recent activity" — amigos sem eventos no feed)
  amigosfil_definir_carregando(0);
  {
    SvEvento salvo = { 0 };
    snprintf(salvo.pessoaId, sizeof salvo.pessoaId, "nuvio:maya");
    snprintf(salvo.pessoaNome, sizeof salvo.pessoaNome, "Maya");
    salvo.fonte = SV_FONTE_NUVIO;
    // SV_ATIVIDADE cria a pessoa na lista de amigos mas nao entra no feed
    // (ver socialvis_feed_limpar): amigos EXISTEM e nao ha atividade recente,
    // que e o estado "No recent activity". SV_SALVO nem cria o amigo.
    salvo.acao = SV_ATIVIDADE;
    snprintf(salvo.imdb, sizeof salvo.imdb, "tt15239678");
    snprintf(salvo.tipo, sizeof salvo.tipo, "movie");
    snprintf(salvo.titulo, sizeof salvo.titulo, "Dune: Part Two");
    socialvis_definir_feed(&salvo, 1);
    ajusta(HOME_LAYOUT_MODERNA, 1, 0, 0, 0);
    prepararCatalogoSocial(0);
    home_abrir_sessao();
    home_teste_carrossel_parado(1);
    focarSocial(1, 0);
    quadros(60, NULL);
    assert(m6_social_sem_atividade());
    snprintf(png, sizeof png, "%s/after-social-vazio-sem-atividade-recente.png", saidaApp);
    quadros(1, png);
    printf("[f01] EXTRA_SOC_SEM_ATIV after-social-vazio-sem-atividade-recente.png ok\n");
  }

  // --- 14 specs de slot `conta` (feed sintetico deterministico B / C1 / C2) ---
  const struct {
    const char *spec, *arq;
    int layout, estilo, col, vistoSemLogo;
  } CONTAS[] = {
    { "wIp9S",  "after-social-b-moderna-foco-no-1o.png",      HOME_LAYOUT_MODERNA,  0, 0, 0 },
    { "RWOZi",  "after-social-b-padrao-foco-no-1o.png",       HOME_LAYOUT_PADRAO,   0, 0, 0 },
    { "JTtzL",  "after-social-b-dinamica-foco-no-1o.png",     HOME_LAYOUT_DINAMICA, 0, 0, 0 },
    { "NnFRZ",  "after-social-b-moderna-foco-no-2o.png",      HOME_LAYOUT_MODERNA,  0, 1, 0 },
    { "yrci9",  "after-social-b-titulo-visto-sem-logo.png",   HOME_LAYOUT_MODERNA,  0, 1, 1 },
    { "G10mM",  "after-social-c1-moderna.png",                HOME_LAYOUT_MODERNA,  1, 0, 0 },
    { "t3GNC7", "after-social-c1-padrao.png",                 HOME_LAYOUT_PADRAO,   1, 0, 0 },
    { "X6CLWX", "after-social-c1-dinamica.png",               HOME_LAYOUT_DINAMICA, 1, 0, 0 },
    { "f0SPst", "after-social-c1-moderna-foco-no-2o.png",     HOME_LAYOUT_MODERNA,  1, 1, 0 },
    { "Ag2Rh",  "after-social-c1-5o-item-marcador-de-dia.png",HOME_LAYOUT_MODERNA,  1, 4, 0 },
    { "idOp8",  "after-social-c2-moderna.png",                HOME_LAYOUT_MODERNA,  2, 0, 0 },
    { "sZv7u",  "after-social-c2-padrao.png",                 HOME_LAYOUT_PADRAO,   2, 0, 0 },
    { "zITbY",  "after-social-c2-dinamica.png",               HOME_LAYOUT_DINAMICA, 2, 0, 0 },
    { "EIrQH",  "after-social-c2-moderna-foco-no-2o.png",     HOME_LAYOUT_MODERNA,  2, 1, 0 },
  };
  for (int i = 0; i < (int)(sizeof CONTAS / sizeof *CONTAS); i++) {
    amigosfil_definir_carregando(0);
    // JTtzL / X6CLWX / zITbY: a Dinamica social do Pencil abre sem destaque —
    // a arte fica so no fundo, sem cartao de hero sobre as fileiras.
    heroLigado = CONTAS[i].layout == HOME_LAYOUT_DINAMICA ? 0 : 1;
    ajusta(CONTAS[i].layout, 1, CONTAS[i].estilo, 0, 0);
    prepararCatalogoSocial(CONTAS[i].vistoSemLogo);
    cat_historico_definir_id("tt13238346", "movie", CONTAS[i].vistoSemLogo ? 1 : 0);
    popularFeedSintetico(CONTAS[i].vistoSemLogo);
    home_abrir_sessao();
    home_teste_carrossel_parado(1);
    focarSocial(1, CONTAS[i].col);
    quadros(95, NULL);
    snprintf(png, sizeof png, "%s/%s", saidaApp, CONTAS[i].arq);
    quadros(1, png);
    printf("[f01] %s %s foco=%s/%d\n", CONTAS[i].spec, CONTAS[i].arq,
           home_fileira_focada(), home_coluna_focada());

    // Na primeira cena B Moderna, prova tambem OK longo -> Row style social M5 (3 opcoes + previa + Back restaura)
    if (!strcmp(CONTAS[i].spec, "wIp9S")) {
      abrirRowStyleDoMenu();
      teclaCtx(SDLK_DOWN); // prévia C1
      quadros(25, NULL);
      assert(ajustes_amigos_estilo() == 1);
      snprintf(png, sizeof png, "%s/after-social-row-style-ok-longo.png", saidaApp);
      quadros(1, png);
      fecharCtxSeAberto();
      assert(ajustes_amigos_estilo() == 0);
      printf("[f01] EXTRA_SOC_ROWSTYLE after-social-row-style-ok-longo.png ok\n");
    }
  }
  socialvis_definir_feed(NULL, 0);
  heroLigado = 1;
  return 1;
}

// --- FLUXO 00 LOTE 8: Home CW CvhTB (ORRNq, Y84Hh, mEmTz) + preview guard ----
static int rodarF00L8(const char *saidaApp) {
  Cena cenas[3] = {
    { "ORRNq", "after-home-cw-foco-hero.png", HOME_LAYOUT_MODERNA,
      { { "continue_watching", "Continue Watching", 0, 0, R_CW_F00, CW_F00, 6, 0 },
        { "toprated", "Top Rated", FIL_TIPO_CARTAZ, 1, R_CAT, TOPR, 20, 0 } },
      0, "@hero", 1, 0, 0 },
    { "Y84Hh", "after-home-cw-foco-cartao-1.png", HOME_LAYOUT_MODERNA,
      { { "continue_watching", "Continue Watching", 0, 0, R_CW_F00, CW_F00, 6, 0 },
        { "toprated", "Top Rated", FIL_TIPO_CARTAZ, 1, R_CAT, TOPR, 20, 0 } },
      0, "continue_watching", 0, 0, 0 },
    { "mEmTz", "after-home-cw-foco-cartao-2.png", HOME_LAYOUT_MODERNA,
      { { "continue_watching", "Continue Watching", 0, 0, R_CW_F00, CW_F00, 6, 0 },
        { "toprated", "Top Rated", FIL_TIPO_CARTAZ, 1, R_CAT, TOPR, 20, 0 } },
      0, "continue_watching", 1, 0, 0 },
  };
  provaFluxo00 = 1;
  for (int i = 0; i < 3; i++) {
    if (!rodarCena(saidaApp, &cenas[i])) return 0;
  }
  provaFluxo00 = 0;

  // Prova funcional: NUVIO_UI_PREVIEW=1 preserva/projeta CW local em home_abrir_sessao()
  setenv("NUVIO_UI_PREVIEW", "1", 1);
  prog_gravar_local("tt15239678", 0, 0, 2400.0, 6000.0, 1);
  cat_definir_tudo(NULL, 0, NULL, 0);
  home_abrir_sessao();
  home_teste_carrossel_parado(1);
  quadros(15, NULL);
  assert(home_fileira_n("continue_watching") >= 1);
  unsetenv("NUVIO_UI_PREVIEW");
  printf("[f01] EXTRA_F00L8_PREVIEW continue_watching preservado no preview n=%d\n",
         home_fileira_n("continue_watching"));
  return 1;
}

// --- AUDITORIA ITEM 14: Aviso de Back na raiz --------------------------------
static int rodarBackRaiz(const char *saidaApp) {
  char png[900];
  Cena cn = {
    "BACK14", "after-home-back-raiz-aviso-saida.png", HOME_LAYOUT_MODERNA,
    { { "scifi", "Sci-fi picks for you", FIL_TIPO_RICO, 1, R_CAT, SCIFI, 14, 0 },
      { "toprated", "Top Rated", FIL_TIPO_CARTAZ, 1, R_CAT, TOPR, 20, 0 } },
    0, "scifi", 1, 0, 0
  };
  ajusta(HOME_LAYOUT_MODERNA, 0, 0, 0, 0);
  col_definir_json("{\"collections\":[]}");
  montarCena(&cn);
  home_abrir_sessao();
  home_teste_carrossel_parado(1);
  quadros(4, NULL);
  defTipo("scifi", FIL_TIPO_RICO);
  quadros(30, NULL);
  assert(focarCena(&cn));
  quadros(40, NULL);
  assert(!home_hero_focado() && !home_aviso_saida_ativo());

  // 1o Back fora do hero: sobe ao hero sem armar aviso
  teclaHome(SDLK_AC_BACK);
  quadros(25, NULL);
  assert(home_hero_focado());
  assert(!home_aviso_saida_ativo());
  assert(!home_quer_sair());

  // 1o Back ja no hero: arma o aviso de saida acima de y=1032.
  // A janela e de 3 s REAIS: em software rendering cada quadro custa
  // centenas de ms, entao o aviso some entre quadros demais. Bastam 3
  // para o texto entrar (ele aparece no primeiro).
  teclaHome(SDLK_AC_BACK);
  quadros(3, NULL);
  assert(home_aviso_saida_ativo());
  assert(!home_quer_sair());
  snprintf(png, sizeof png, "%s/after-home-back-raiz-aviso-saida.png", saidaApp);
  quadros(1, png);

  // 2o Back dentro da janela HOME_SAIR_MS: confirma saida. Em software
  // rendering ha ate ~300 ms por quadro: re-pressiona ate sair, dentro da
  // janela real de 3 s medida do arming mais recente.
  teclaHome(SDLK_AC_BACK);
  if (!home_quer_sair()) teclaHome(SDLK_AC_BACK);
  assert(home_quer_sair());
  home_abrir_sessao();
  home_teste_carrossel_parado(1);
  printf("[f01] BACK14 after-home-back-raiz-aviso-saida.png foco=hero aviso=1 sair=1\n");
  return 1;
}

// --- LOTE 7 + AUDITORIA 11 & 12: Movimento (normal vs reduzido 120 ms) -------
static int rodarMotion(const char *saidaApp, const char *caminhoLog) {
  FILE *log = fopen(caminhoLog, "w");
  assert(log);
  setvbuf(log, NULL, _IOLBF, 0);
  char png[900];
  const float dt = 1.0f / 60.0f;

  fprintf(log, "# Fluxo 01 Lote 7 — Prova Quantitativa de Movimento (1920x1080 @ 60 Hz)\n");
  fprintf(log, "tokens: NV_MOTION_FOCUS_K=%d NV_MOTION_EXIT_MS=%d NV_MOTION_FADE_REDUCED_MS=%d NV_FOCUS_SCALE=%.2f\n\n",
          NV_MOTION_FOCUS_K, NV_MOTION_EXIT_MS, NV_MOTION_FADE_REDUCED_MS, (double)NV_FOCUS_SCALE);

  Cena cnMod = {
    "MOT_MOD", "", HOME_LAYOUT_MODERNA,
    { { "scifi", "Sci-fi picks for you", FIL_TIPO_RICO, 1, R_CAT, SCIFI, 14, 0 },
      { "toprated", "Top Rated", FIL_TIPO_CARTAZ, 1, R_CAT, TOPR, 20, 0 } },
    0, "scifi", 0, 0, 0
  };

  // 1. Mola de foco normal ($motion-focus-k) vs reduzido (snap + fade 120 ms)
  ajusta(HOME_LAYOUT_MODERNA, 0, 0, 0, 0);
  col_definir_json("{\"collections\":[]}");
  montarCena(&cnMod);
  home_abrir_sessao();
  home_teste_carrossel_parado(1);
  defTipo("scifi", FIL_TIPO_RICO);
  quadros(30, NULL);
  assert(focarCena(&cnMod));
  quadros(90, NULL);

  fprintf(log, "## 1. Mola de foco normal ($motion-focus-k) — Direita col 0 -> col 1\n");
  teclaHome(SDLK_RIGHT);
  float wFrame1Normal = 0.0f, wFinalNormal = 0.0f;
  for (int f = 1; f <= 18; f++) {
    snprintf(png, sizeof png, "%s/after-motion-normal-foco-60ms.png", saidaApp);
    quadroUnico(dt, f == 4 ? png : NULL);
    GfxRect r = { 0 };
    home_ancora_foco(&r);
    float b[4] = { 0 };
    int nb = home_brilhos_ativos(0, b);
    if (f == 1) wFrame1Normal = r.w;
    wFinalNormal = r.w;
    fprintf(log, "normal_foco frame=%02d t_ms=%.1f card_w=%.2f card_h=%.2f brilhos=%d b0=%.3f b1=%.3f\n",
            f, f * 1000.0f * dt, r.w, r.h, nb, b[0], b[1]);
  }
  assert(wFrame1Normal > 278.5f && wFrame1Normal < 294.5f && wFinalNormal > 295.0f);

  // 2. Troca rapida A -> B -> C: 3o brilho residual decai suavemente sem corte seco (Auditoria item 11)
  fprintf(log, "\n## 2. Brilho residual A -> B -> C (Auditoria item 11)\n");
  quadros(60, NULL);
  teclaHome(SDLK_RIGHT); // B -> C (ou col 1 -> col 2)
  quadroUnico(dt, NULL);
  quadroUnico(dt, NULL);
  teclaHome(SDLK_RIGHT); // -> col 3 antes do brilho anterior zerar
  int viu3Brilhos = 0;
  float b2Ant = 2.0f;
  for (int f = 1; f <= 18; f++) {
    snprintf(png, sizeof png, "%s/after-motion-abc-3-brilhos.png", saidaApp);
    quadroUnico(dt, f == 2 ? png : NULL);
    float b[4] = { 0 };
    int nb = home_brilhos_ativos(0, b);
    if (nb >= 3 && b[2] > 0.05f) viu3Brilhos = 1;
    if (f > 2 && b[2] > 0.0f) assert(b[2] <= b2Ant + 0.02f);
    b2Ant = b[2];
    fprintf(log, "abc_brilho frame=%02d t_ms=%.1f ativos=%d b0=%.3f b1=%.3f b2_residual=%.3f\n",
            f, f * 1000.0f * dt, nb, b[0], b[1], b[2]);
  }
  assert(viu3Brilhos);

  // 3. Primeira descida entre fileiras (Auditoria item 12: referencia visual + arte pronta no quadro 1)
  fprintf(log, "\n## 3. Primeira descida vertical Row 0 -> Row 1 (Auditoria item 12)\n");
  home_abrir_sessao();
  home_teste_carrossel_parado(1);
  quadros(30, NULL);
  assert(focarCena(&cnMod));
  quadros(60, NULL);
  teclaHome(SDLK_DOWN);
  float yFrame1 = 0.0f, yFinal = 0.0f;
  for (int f = 1; f <= 20; f++) {
    snprintf(png, sizeof png, "%s/after-motion-descida-fileiras-meio.png", saidaApp);
    quadroUnico(dt, f == 5 ? png : NULL);
    GfxRect r = { 0 };
    home_ancora_foco(&r);
    if (f == 1) yFrame1 = r.y;
    yFinal = r.y;
    fprintf(log, "descida_vertical frame=%02d t_ms=%.1f foco_row=%s card_y=%.2f card_base=%.2f\n",
            f, f * 1000.0f * dt, home_fileira_focada(), r.y, r.y + r.h);
  }
  assert(yFrame1 > yFinal + 100.0f && yFinal <= M6_SEGURO_Y);

  // 4. Modo reduzido: snap geometrico + fade linear de 120 ms no brilho
  fprintf(log, "\n## 4. Movimento reduzido (snap geometrico + fade 120 ms no brilho)\n");
  ajusta(HOME_LAYOUT_MODERNA, 0, 0, 1, 0);
  home_abrir_sessao();
  home_teste_carrossel_parado(1);
  quadros(20, NULL);
  assert(focarCena(&cnMod));
  quadros(30, NULL);
  teclaHome(SDLK_RIGHT);
  float wRed1 = 0.0f, bRedMid = 0.0f, bRedFim = 0.0f;
  for (int f = 1; f <= 10; f++) {
    snprintf(png, sizeof png, "%s/after-motion-reduzido-foco-60ms.png", saidaApp);
    quadroUnico(dt, f == 4 ? png : NULL);
    GfxRect r = { 0 };
    home_ancora_foco(&r);
    float b[4] = { 0 };
    int nb = home_brilhos_ativos(0, b);
    if (f == 1) wRed1 = r.w;
    if (f == 4) bRedMid = b[0];
    if (f == 9) bRedFim = b[0];
    fprintf(log, "reduzido_foco frame=%02d t_ms=%.1f card_w=%.2f (snap=296) brilhos=%d b0=%.3f b1=%.3f\n",
            f, f * 1000.0f * dt, r.w, nb, b[0], b[1]);
  }
  assert(fabsf(wRed1 - 296.0f) < 1.0f);
  assert(bRedMid > 0.35f && bRedMid < 0.78f && bRedFim > 0.98f);

  // 5. Crossfade Hero <-> Luz da Dinamica (normal vs reduzido 120 ms sem deslocamento)
  Cena cnDin = {
    "MOT_DIN", "", HOME_LAYOUT_DINAMICA,
    { { "continue_watching", "Continue Watching", 0, 0, R_CW, CW5, 6, 0 },
      { "horror", "Latest Horror", FIL_TIPO_RICO, 1, R_CAT, HORROR, 18, 0 } },
    0, "continue_watching", 0, 0, 0
  };
  fprintf(log, "\n## 5. Crossfade Hero <-> Luz da Dinamica (Normal + Retorno Back + Reduzido 120 ms)\n");
  ajusta(HOME_LAYOUT_DINAMICA, 0, 0, 0, 0);
  montarCena(&cnDin);
  home_abrir_sessao();
  home_teste_carrossel_parado(1);
  defTipo("horror", FIL_TIPO_RICO);
  quadros(30, NULL);
  assert(focarCena(&cnDin));
  quadros(60, NULL);
  teclaHome(SDLK_DOWN);
  for (int f = 1; f <= 16; f++) {
    quadroUnico(dt, NULL);
    fprintf(log, "dinamica_normal_ida frame=%02d t_ms=%.1f hero_alfa=%.3f luz_alfa=%.3f\n",
            f, f * 1000.0f * dt, home_din_hero_alfa(), 1.0f - home_din_hero_alfa());
  }
  quadros(40, NULL);
  teclaHome(SDLK_AC_BACK);
  float heroRetornoMid = 0.0f;
  for (int f = 1; f <= 14; f++) {
    quadroUnico(dt, NULL);
    if (f == 4) heroRetornoMid = home_din_hero_alfa();
    fprintf(log, "dinamica_normal_volta_back frame=%02d t_ms=%.1f hero_alfa=%.3f luz_alfa=%.3f\n",
            f, f * 1000.0f * dt, home_din_hero_alfa(), 1.0f - home_din_hero_alfa());
  }
  assert(heroRetornoMid > 0.05f && heroRetornoMid < 0.95f);

  ajusta(HOME_LAYOUT_DINAMICA, 0, 0, 1, 0);
  home_abrir_sessao();
  home_teste_carrossel_parado(1);
  quadros(20, NULL);
  assert(focarCena(&cnDin));
  quadros(20, NULL);
  teclaHome(SDLK_DOWN);
  float dinRedMid = 0.0f, dinRedFim = 1.0f;
  for (int f = 1; f <= 10; f++) {
    snprintf(png, sizeof png, "%s/after-motion-dinamica-reduzido-60ms.png", saidaApp);
    quadroUnico(dt, f == 4 ? png : NULL);
    float ha = home_din_hero_alfa();
    if (f == 4) dinRedMid = ha;
    if (f == 9) dinRedFim = ha;
    fprintf(log, "dinamica_reduzido_120ms frame=%02d t_ms=%.1f hero_alfa=%.3f luz_alfa=%.3f\n",
            f, f * 1000.0f * dt, ha, 1.0f - ha);
  }
  assert(dinRedMid > 0.20f && dinRedMid < 0.70f && dinRedFim < 0.02f);

  // 6. Abertura Menu do cartao & Row style em modo reduzido (fade 120 ms, sem slide)
  fprintf(log, "\n## 6. Menu do cartao & Row style em movimento reduzido (fade 120 ms)\n");
  mockTraktAtivo = 1;
  ajusta(HOME_LAYOUT_DINAMICA, 0, 0, 1, 1);
  montarCena(&cnMod);
  home_abrir_sessao();
  home_teste_carrossel_parado(1);
  quadros(20, NULL);
  assert(focarCena(&cnMod));
  quadros(20, NULL);
  okLongoHome();
  quadros(15, NULL);
  fecharCtxSeAberto();
  quadros(10, NULL);
  {
    SDL_Event e;
    memset(&e, 0, sizeof e);
    e.type = SDL_KEYDOWN; e.key.keysym.sym = SDLK_RETURN;
    home_evento(&e);
    SDL_Delay(NV_HOLD_MS + 40);
    // 1 quadro dispara abrirMenuCartaz() com anim em 0 -> rampa de 120 ms:
    for (int f = 1; f <= 10; f++) {
      snprintf(png, sizeof png, "%s/after-motion-menu-reduzido-60ms.png", saidaApp);
      quadroUnico(dt, f == 4 ? png : NULL);
      fprintf(log, "menu_reduzido_abre frame=%02d t_ms=%.1f ctx_aberto=%d\n",
              f, f * 1000.0f * dt, ctx_aberto());
    }
    e.type = SDL_KEYUP; e.key.keysym.sym = SDLK_RETURN;
    ctx_evento(&e);
    home_evento(&e);
    for (int i = 0; i < 12; i++) teclaCtx(SDLK_DOWN);
    teclaCtx(SDLK_UP);
    teclaCtx(SDLK_RETURN);
    float estMid = 0.0f, estFim = 0.0f;
    for (int f = 1; f <= 10; f++) {
      quadroUnico(dt, NULL);
      if (f == 4) estMid = ctx_estilo_t();
      if (f == 9) estFim = ctx_estilo_t();
      fprintf(log, "rowstyle_reduzido_120ms frame=%02d t_ms=%.1f est_t=%.3f\n",
              f, f * 1000.0f * dt, ctx_estilo_t());
    }
    assert(estMid > 0.25f && estMid < 0.85f && estFim > 0.98f);
    fecharCtxSeAberto();
  }
  mockTraktAtivo = 0;

  fprintf(log, "\nRESULTADO_MOTION: PASS — FAIL=0 (todos os invariantes verificados; qualquer falha aborta antes)\n");
  fclose(log);
  printf("[f01] MOTION %s PASS\n", caminhoLog);
  return 1;
}

int main(int argc, char **argv) {
  const char *saidaApp = argc > 1 ? argv[1] : "/tmp/nv-f01-home/app";
  const char *modo = argc > 2 ? argv[2] : "lote2";
  char cache[700];
  SDL_GLContext gl;

  dados_iniciar("deploy/app/art");
  dirDados = dados_dir();
  if (!dirDados || !strstr(dirDados, "nuvio-f01-shot")) {
    fprintf(stderr, "recuse: NUVIO_DADOS tem de conter nuvio-f01-shot\n");
    return 1;
  }
  dirArte = getenv("NV_F01_ARTE");
  if (dirArte && access(dirArte, R_OK)) dirArte = NULL;

  assert(SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER) == 0);
  IMG_Init(IMG_INIT_PNG | IMG_INIT_JPG);
#ifdef NV_LINUX_DESKTOP
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_ES);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 0);
  SDL_GL_SetAttribute(SDL_GL_ALPHA_SIZE, 8);
#else
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 1);
#endif
  janela = SDL_CreateWindow("Nuvio: Fluxo 01 Home Proofs",
                            SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
                            1920, 1080, SDL_WINDOW_OPENGL | SDL_WINDOW_SHOWN);
  assert(janela);
  gl = SDL_GL_CreateContext(janela);
  assert(gl);
  SDL_GL_SetSwapInterval(0);
  glViewport(0, 0, 1920, 1080);
  gfx_tamanho_alvo(1920, 1080);
  assert(gfx_iniciar());
  assert(txt_iniciar("deploy/app", 1));
  tex_iniciar(256);
  gfx_borrao_iniciar(480, 270);
  artehero_definir_falhou(tex_falhou);
  snprintf(cache, sizeof cache, "%s/cache", dirDados);
  tex_cache_dir(cache);
  gfx_icones_dir("deploy/app/art");
  ajusta(HOME_LAYOUT_MODERNA, 0, 0, 0, 0);
  menu_iniciar();
  assert(home_iniciar("deploy/app/art"));
  AddonRemoto addon = { .nome = "Fixture", .url = "http://127.0.0.1:1/manifest.json", .ativo = 1 };
  assert(addons_definir_lista(&addon, 1));

  int ok = 1;
  if (!strcmp(modo, "lote2")) {
    int n = (int)(sizeof CENAS_LOTE2 / sizeof *CENAS_LOTE2);
    for (int i = 0; i < n; i++) {
      if (argc > 3) {
        int quer = 0;
        for (int a = 3; a < argc; a++) if (!strcmp(argv[a], CENAS_LOTE2[i].spec)) quer = 1;
        if (!quer) continue;
      }
      if (!rodarCena(saidaApp, &CENAS_LOTE2[i])) ok = 0;
    }
  } else if (!strcmp(modo, "akq49")) {
    ok = rodarCena(saidaApp, &CENA_AKQ49);
  } else if (!strcmp(modo, "lote3")) {
    ok = rodarLote3(saidaApp);
  } else if (!strcmp(modo, "lote4")) {
    ok = rodarLote4(saidaApp);
  } else if (!strcmp(modo, "f00l8")) {
    ok = rodarF00L8(saidaApp);
  } else if (!strcmp(modo, "back")) {
    ok = rodarBackRaiz(saidaApp);
  } else if (!strcmp(modo, "motion")) {
    const char *mlog = argc > 3 ? argv[3] : "/tmp/motion.log";
    ok = rodarMotion(saidaApp, mlog);
  } else {
    fprintf(stderr, "modo desconhecido: %s\n", modo);
    ok = 0;
  }

  tex_encerrar();
  txt_encerrar();
  SDL_GL_DeleteContext(gl);
  SDL_DestroyWindow(janela);
  SDL_Quit();
  return ok ? 0 : 1;
}
