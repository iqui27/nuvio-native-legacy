// FLUXO 01 · LOTE 1 (foco unico + familia de cartoes): as 22 entradas do
// CAPTURE-MAP.lote-1-foco-familia.json, em 1920x1080, com as funcoes de desenho
// de PRODUCAO (home.c + homem6.c), sem rede.
//
// Fixture deterministica: as fileiras, os titulos e o foco de cada prancha
// [spec]. As artes vem de NV_F01_ARTE (a pasta componentes2.lib-assets-2 do
// pacote do lote: f01/<slug>-{hero,poster,logo}, cw/<slug>-hero), que NAO entra
// no repositorio; sem ela, as artes de deploy/app/art (mesma geometria, outras
// imagens). Idioma en, como o CAPTURE-MAP.
//
//   bash tests/fluxo01_lote1_shot.sh <saida> [specId ...]
//
// Cada captura sai com o nome `expectedAppFile` do CAPTURE-MAP e uma linha
// "[f01] <specId> <arquivo> foco=<fileira>/<coluna>" no stdout.
#include "addons.h"
#include "ajustes.h"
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
#include "ilha.h"
#include "layout.h"
#include "posterprov.h"
#include "tex_cache.h"
#include "text.h"
#include <SDL2/SDL.h>
#include <SDL2/SDL_image.h>
#include "gl_compat.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

// --- titulos de amostra (as pranchas usam estes; o revisor confere estilo,
// geometria, foco e hierarquia, nao o titulo exato) --------------------------
typedef struct { const char *slug, *titulo, *tipo, *genero, *meta, *sinopse; int nota; } Tit;
static const Tit TIT[] = {
  { "dune-part-two", "Dune: Part Two", "movie", "Movie · Sci-fi", "2024 · 2 h 46", "Paul joins the Fremen.", 85 },
  { "arrival", "Arrival", "movie", "Movie · Sci-fi", "2016 · 1 h 56", "Twelve ships land.", 79 },
  { "blade-runner-2049", "Blade Runner 2049", "movie", "Movie · Sci-fi", "2017 · 2 h 44", "A buried secret.", 80 },
  { "interstellar", "Interstellar", "movie", "Movie · Sci-fi", "2014 · 2 h 49", "Beyond our stars.", 87 },
  { "andor", "Andor", "series", "Series · Sci-fi", "2022 · 2 seasons", "A rebel is born.", 84 },
  { "the-bear", "The Bear", "series", "Series · Comedy", "2022 · 3 seasons", "Chaos in the kitchen.", 86 },
  { "nope", "Nope", "movie", "Movie · Horror", "2022 · 2 h 10", "Something in the sky.", 68 },
  { "past-lives", "Past Lives", "movie", "Movie · Drama · Romance", "2023 · 1 h 46",
    "Two deeply connected childhood friends are reunited for one fateful week in New York, decades after they were separated.", 78 },
  { "oppenheimer", "Oppenheimer", "movie", "Movie · Drama", "2023 · 3 h 00", "The bomb and its maker.", 83 },
  { "pulp-fiction", "Pulp Fiction", "movie", "Movie · Crime", "1994 · 2 h 34", "Stories collide in LA.", 89 },
  { "the-batman", "The Batman", "movie", "Movie · Action", "2022 · 2 h 56", "Vengeance in Gotham.", 78 },
  { "everything-everywhere-all-at-once", "Everything Everywhere All at Once", "movie", "Movie · Sci-fi",
    "2022 · 2 h 19", "Every universe at once.", 78 },
  { "severance", "Severance", "series", "Series · Drama", "2022 · 2 seasons", "Work and life, split.", 87 },
  { "barbarian", "Barbarian", "movie", "Movie · Horror", "2022 · 1 h 42", "A rental with a secret.", 70 },
  { "smile", "Smile", "movie", "Movie · Horror", "2022 · 1 h 55", "A grin you can't forget.", 65 },
  { "talk-to-me", "Talk to Me", "movie", "Movie · Horror", "2023 · 1 h 35", "Hold the hand.", 71 },
  { "django-unchained", "Django Unchained", "movie", "Movie · Western", "2012 · 2 h 45", "A bounty and a rescue.", 85 },
  { "kill-bill-vol-1", "Kill Bill: Vol. 1", "movie", "Movie · Action", "2003 · 1 h 51", "The Bride wakes up.", 82 },
  { "inglourious-basterds", "Inglourious Basterds", "movie", "Movie · War", "2009 · 2 h 33", "A plan in occupied France.", 84 },
  { "reservoir-dogs", "Reservoir Dogs", "movie", "Movie · Crime", "1992 · 1 h 39", "A heist gone wrong.", 83 },
  { "once-upon-a-time-in-hollywood", "Once Upon a Time in Hollywood", "movie", "Movie · Comedy",
    "2019 · 2 h 41", "A fading star in 1969.", 76 },
  { "spider-man-homecoming", "Spider-Man: Homecoming", "movie", "Movie · Action", "2017 · 2 h 13", "A hero at school.", 74 },
  { "spider-man-far-from-home", "Spider-Man: Far From Home", "movie", "Movie · Action", "2019 · 2 h 09", "A trip turns heroic.", 74 },
  { "spider-man-no-way-home", "Spider-Man: No Way Home", "movie", "Movie · Action", "2021 · 2 h 28", "Worlds collide.", 82 },
  // CW (cw/): a amostra da prancha B9tD42.
  { "martian", "The Martian", "movie", "Movie · Sci-fi", "2015 · 2 h 24", "Left behind on Mars.", 80 },
  { "fallout", "Fallout", "series", "Series · Sci-fi", "2024 · 1 season", "The wasteland awaits.", 83 },
  { "prestige", "The Prestige", "movie", "Movie · Drama", "2006 · 2 h 10", "Two magicians, one trick.", 85 },
};
#define NTIT (int)(sizeof TIT / sizeof *TIT)
static const Tit *tit(const char *slug) {
  for (int i = 0; i < NTIT; i++) if (!strcmp(TIT[i].slug, slug)) return &TIT[i];
  return &TIT[0];
}

// Pessoas (H2DHpT) e pastas (H2DHpT, m1XN3K).
static const char *DIRETORES[][2] = {
  { "Christopher Nolan", "christopher-nolan" }, { "Denis Villeneuve", "denis-villeneuve" },
  { "Greta Gerwig", "greta-gerwig" }, { "Jordan Peele", "jordan-peele" },
  { "Quentin Tarantino", "quentin-tarantino" }, { "Celine Song", "celine-song" },
};

// --- as cenas ----------------------------------------------------------------
enum { R_CAT, R_CW, R_PROX, R_PESSOAS };
typedef struct {
  const char *chave, *titulo;
  int filTipo, tipoLinha;
  const char *slugs;   // separados por espaco; repete para chegar a n
  int n;
} FxRow;
typedef struct {
  const char *spec, *arquivo;
  int layout;               // HOME_LAYOUT_MODERNA / _PADRAO
  FxRow rows[6];
  int colecoes;             // 0 nenhuma; 1 Studios; 2 Streaming + Studios
  const char *focoChave;    // chave da fileira em foco ("@streaming" = colecao)
  int focoCol;              // coluna em foco; -1 = o See all
  int limite;               // limite de fileiras (aviso de fim); 0 = sem
  int retomar;              // fileira "Retomar agora" (relogio desligado)
} Cena;

#define SCIFI "dune-part-two arrival blade-runner-2049 interstellar andor the-bear nope past-lives oppenheimer pulp-fiction the-batman severance barbarian smile"
#define TOPR  "oppenheimer pulp-fiction the-batman dune-part-two interstellar past-lives nope arrival blade-runner-2049 andor the-bear severance barbarian smile talk-to-me django-unchained kill-bill-vol-1 inglourious-basterds reservoir-dogs once-upon-a-time-in-hollywood"
#define TOP10 "oppenheimer pulp-fiction the-batman dune-part-two interstellar everything-everywhere-all-at-once nope arrival blade-runner-2049 past-lives"
#define CW5   "martian fallout prestige andor the-bear"
#define CANON "dune-part-two interstellar past-lives nope arrival barbarian smile talk-to-me"
#define PGP   "dune-part-two arrival interstellar blade-runner-2049 andor the-bear"
#define PILHA "oppenheimer pulp-fiction the-batman dune-part-two interstellar past-lives nope arrival barbarian smile"
#define PAIS  "dune-part-two arrival interstellar everything-everywhere-all-at-once andor the-bear the-batman nope"

static const Cena CENAS[] = {
  { "Tetvd", "after-moderna-rico-em-foco-m.png", HOME_LAYOUT_MODERNA,
    { { "scifi", "Sci-fi picks for you", FIL_TIPO_RICO, R_CAT, SCIFI, 14 },
      { "toprated", "Top Rated", FIL_TIPO_CARTAZ, R_CAT, TOPR, 20 } }, 0, "scifi", 1, 0, 0 },
  { "MM6l2", "after-moderna-poster-em-foco-m.png", HOME_LAYOUT_MODERNA,
    { { "toprated", "Top Rated", FIL_TIPO_CARTAZ, R_CAT, TOPR, 20 },
      { "continue_watching", "Continue Watching", 0, R_CW, CW5, 6 } }, 0, "toprated", 1, 0, 0 },
  { "B9tD42", "after-moderna-continue-watching-em-paisagem.png", HOME_LAYOUT_MODERNA,
    { { "continue_watching", "Continue Watching", 0, R_CW, CW5, 6 },
      { "toprated", "Top Rated", FIL_TIPO_CARTAZ, R_CAT, TOPR, 20 } }, 0, "continue_watching", 0, 0, 0 },
  { "oT09L", "after-moderna-top-10-em-foco.png", HOME_LAYOUT_MODERNA,
    { { "top10_movies", "Top 10 Movies today", FIL_TIPO_RANKING, R_CAT, TOP10, 10 } }, 0, "top10_movies", 0, 0, 0 },
  { "H2DHpT", "after-moderna-diretores-em-foco-studios.png", HOME_LAYOUT_MODERNA,
    { { "directors", "Directors", FIL_TIPO_REDONDA, R_PESSOAS, "", 6 } }, 1, "directors", 2, 0, 0 },
  { "A3hG4P", "after-moderna-see-all-no-fim-batida-de-borda.png", HOME_LAYOUT_MODERNA,
    { { "scifi", "Sci-fi picks for you", FIL_TIPO_RICO, R_CAT, SCIFI, 7 },
      { "toprated", "Top Rated", FIL_TIPO_CARTAZ, R_CAT, TOPR, 20 } }, 0, "scifi", -1, 0, 0 },
  { "p4v0gL", "after-moderna-ultima-fileira-aviso-de-fim.png", HOME_LAYOUT_MODERNA,
    { { "toprated", "Top Rated", FIL_TIPO_CARTAZ, R_CAT, TOPR, 20 },
      { "scifi", "Sci-fi picks for you", FIL_TIPO_CARTAZ, R_CAT, SCIFI, 14 },
      { "canon", "Canon & Best-Of", FIL_TIPO_CARTAZ, R_CAT, CANON, 12 },
      { "extra1", "Extra one", FIL_TIPO_CARTAZ, R_CAT, TOPR, 8 },
      { "extra2", "Extra two", FIL_TIPO_CARTAZ, R_CAT, TOPR, 8 } }, 0, "canon", 0, 3, 0 },
  { "wClgk", "after-padrao-poster-em-foco-m-piloto.png", HOME_LAYOUT_PADRAO,
    { { "toprated", "Top Rated", FIL_TIPO_CARTAZ, R_CAT, TOPR, 20 },
      { "friends", "Friends watching", FIL_TIPO_CARTAZ, R_CAT, TOPR, 5 } }, 0, "toprated", 1, 0, 0 },
  { "bjoPF", "after-padrao-rico-em-foco-m.png", HOME_LAYOUT_PADRAO,
    { { "scifi", "Sci-fi picks for you", FIL_TIPO_RICO, R_CAT, SCIFI, 14 },
      { "toprated", "Top Rated", FIL_TIPO_CARTAZ, R_CAT, TOPR, 20 } }, 0, "scifi", 1, 0, 0 },
  { "aBQAm", "after-padrao-continue-watching-em-paisagem.png", HOME_LAYOUT_PADRAO,
    { { "continue_watching", "Continue Watching", 0, R_CW, CW5, 6 },
      { "toprated", "Top Rated", FIL_TIPO_CARTAZ, R_CAT, TOPR, 20 } }, 0, "continue_watching", 0, 0, 0 },
  { "apncr", "after-padrao-top-10-em-foco.png", HOME_LAYOUT_PADRAO,
    { { "top10_movies", "Top 10 Movies today", FIL_TIPO_RANKING, R_CAT, TOP10, 10 } }, 0, "top10_movies", 2, 0, 0 },
  { "m1XN3K", "after-padrao-streaming-redondo-em-foco-studios.png", HOME_LAYOUT_PADRAO,
    // Uma fileira de titulos antes das colecoes: e dela que o hero tira o
    // titulo (com o foco numa pasta ele mantem o ultimo).
    { { "toprated", "Top Rated", FIL_TIPO_CARTAZ, R_CAT, "past-lives " TOPR, 20 } }, 2, "@streaming", 1, 0, 0 },
  { "J04Sv3", "after-padrao-see-all-no-fim-batida-de-borda.png", HOME_LAYOUT_PADRAO,
    { { "toprated", "Top Rated", FIL_TIPO_CARTAZ, R_CAT, TOPR, 8 },
      { "continue_watching", "Continue Watching", 0, R_CW, CW5, 6 } }, 0, "toprated", -1, 0, 0 },
  { "A5XOip", "after-padrao-ultima-fileira-aviso-de-fim.png", HOME_LAYOUT_PADRAO,
    { { "toprated", "Top Rated", FIL_TIPO_CARTAZ, R_CAT, TOPR, 20 },
      { "scifi", "Sci-fi picks for you", FIL_TIPO_CARTAZ, R_CAT, SCIFI, 14 },
      { "canon", "Canon & Best-Of", FIL_TIPO_CARTAZ, R_CAT, CANON, 12 },
      { "extra1", "Extra one", FIL_TIPO_CARTAZ, R_CAT, TOPR, 8 },
      { "extra2", "Extra two", FIL_TIPO_CARTAZ, R_CAT, TOPR, 8 } }, 0, "canon", 0, 3, 0 },
  { "wsNPX", "after-catalogo-proximos-episodios.png", HOME_LAYOUT_MODERNA,
    { { "upcoming_section", "Upcoming episodes", 0, R_PROX, "severance andor the-bear fallout", 4 } },
    0, "upcoming_section", 1, 0, 0 },
  { "GgRmS", "after-catalogo-retomar-agora.png", HOME_LAYOUT_MODERNA,
    { { "toprated", "Top Rated", FIL_TIPO_CARTAZ, R_CAT, "dune-part-two " TOPR, 20 } }, 0, "last_session", 0, 0, 1 },
  { "BdW3F", "after-catalogo-paisagem-m.png", HOME_LAYOUT_MODERNA,
    { { "awards", "Award winners", FIL_TIPO_COLECAO, R_CAT, PAIS, 14 } }, 0, "awards", 1, 0, 0 },
  { "S5TLuy", "after-catalogo-paisagem-p.png", HOME_LAYOUT_MODERNA,
    { { "netflix", "Netflix", FIL_TIPO_SERVICO, R_CAT, PAIS, 20 } }, 0, "netflix", 1, 0, 0 },
  { "hSVrI", "after-catalogo-ranking-empilhado.png", HOME_LAYOUT_MODERNA,
    { { "top10_stacked", "Top 10 · stacked", FIL_TIPO_TOP10, R_CAT, PILHA, 10 } }, 0, "top10_stacked", 1, 0, 0 },
  { "j5dc5", "after-catalogo-linha-do-tempo.png", HOME_LAYOUT_MODERNA,
    { { "saga", "Saga · in order", FIL_TIPO_LINHA_TEMPO, R_CAT,
        "interstellar arrival blade-runner-2049 the-batman nope smile oppenheimer dune-part-two", 8 } },
    0, "saga", 1, 0, 0 },
  { "gsxtH", "after-catalogo-destaque-43-p.png", HOME_LAYOUT_MODERNA,
    { { "featured43", "Featured 4:3", FIL_TIPO_DESTAQUE_QUADRADO, R_CAT, PAIS, 10 } }, 0, "featured43", 1, 0, 0 },
  { "saEGY", "after-catalogo-poster-grande-p.png", HOME_LAYOUT_MODERNA,
    { { "largeposters", "Large posters", FIL_TIPO_POSTER_GRANDE_P, R_CAT, PGP, 12 } }, 0, "largeposters", 1, 0, 0 },
};
#define NCENAS (int)(sizeof CENAS / sizeof *CENAS)

static SDL_Window *janela;
static const char *dirDados, *dirArte;
static int relogio = 1;

static void arte(char *dst, size_t n, const char *slug, const char *tipo) {
  // tipo: "hero" | "poster" | "logo"
  int cw = !strcmp(slug, "martian") || !strcmp(slug, "fallout") || !strcmp(slug, "prestige");
  if (dirArte) {
    if (cw && strcmp(tipo, "hero")) { dst[0] = 0; return; }
    snprintf(dst, n, "%s/%s/%s-%s.%s", dirArte, cw ? "cw" : "f01", slug, tipo,
             !strcmp(tipo, "logo") ? "png" : "jpg");
    return;
  }
  // Sem a pasta do pacote: as artes do app, numeradas pelo slug.
  unsigned h = 5381;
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

static void quadros(int n, const char *png) {
  for (int i = 0; i < n; i++) {
    Uint32 agora = SDL_GetTicks();
    SDL_PumpEvents();
    tex_bombear(8);
    home_atualizar(1.0f / 60.0f, agora);
    corviva_quadro(1.0f / 60.0f, ajustes_cor_viva(), ajustes_cor_logo(), ajustes_animacoes_reduzidas());
    txt_novo_quadro();
    tex_novo_quadro();
    gfx_novo_quadro();
    gfx_ambiente_preparar();
    glClearColor(NV_COR_FUNDO_R, NV_COR_FUNDO_G, NV_COR_FUNDO_B, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);
    gfx_ambiente(1.0f);
    home_desenhar(agora);
    ctx_atualizar(1.0f / 60.0f, agora);
    ctx_desenhar(agora);
    // A ilha do relogio, como app.c a poe sobre a Home (spec unica qMZDS).
    ilha_relogio_visivel(relogio && ajustes_relogio_ligado());
    ilha_posicionar(1);
    ilha_desenhar(agora);
    if (png && i == n - 1) gravar(png);
    SDL_GL_SwapWindow(janela);
    SDL_Delay(4);
  }
}

static void tecla(SDL_Keycode k) {
  SDL_Event e;
  memset(&e, 0, sizeof e);
  e.type = SDL_KEYDOWN; e.key.keysym.sym = k;
  home_evento(&e);
  e.type = SDL_KEYUP;
  home_evento(&e);
}

static void ajusta(int layout) {
  char cam[700];
  snprintf(cam, sizeof cam, "%s/ajustes.txt", dirDados);
  FILE *a = fopen(cam, "w");
  assert(a);
  // idioma 1 = en (idiomacod.h). Trailer desligado (sem rede), vidro desligado.
  // V_LIGA: 0 = ligado. Social desligado (a fileira de amigos e do Lote 4),
  // 24 itens por fileira (o "2 / 14" das pranchas), relogio da ilha ligado
  // salvo no Retomar agora (GgRmS: so com o relogio desligado).
  fprintf(a, "idioma %d\ntrailerHero 1\nhomeLayoutLocal %d\nvidroLocal 1\nsocialLocal 1\n"
             "itensFileiraLocal 2\nrelogioTelaLocal %d\nselected_theme 0\n", IDIOMA_EN, layout, relogio ? 0 : 1);
  if (getenv("NV_AJ")) fprintf(a, "%s\n", getenv("NV_AJ"));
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
  static const char *STN[] = { "Netflix", "Prime Video", "Disney+", "Max", "Apple TV" };
  static const char *SD[] = { "a24", "dc", "marvel-studios", "pixar", "lucasfilm-ltd" };
  static const char *SDN[] = { "A24", "DC", "Marvel Studios", "Pixar", "Lucasfilm" };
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
    snprintf(js, sizeof js, "{\"collections\":[{\"id\":\"cs\",\"title\":\"Streaming\",\"folders\":[%s]},"
                            "{\"id\":\"cd\",\"title\":\"Studios\",\"folders\":[%s]}]}", f1, f2);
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

static CatItem itens[400];
static CatFileira fils[8];

static int montar(const Cena *cn) {
  int total = 0, nf = 0;
  memset(itens, 0, sizeof itens);
  memset(fils, 0, sizeof fils);
  for (int k = 0; k < 6 && cn->rows[k].chave; k++) {
    const FxRow *rw = &cn->rows[k];
    CatFileira *f = &fils[nf++];
    char slugs[2000], *sv = NULL, *tok;
    const char *lista[64]; int nl = 0;
    snprintf(f->chave, sizeof f->chave, "%s", rw->chave);
    snprintf(f->titulo, sizeof f->titulo, "%s", rw->titulo);
    snprintf(f->tipo, sizeof f->tipo, "movie");
    if (rw->tipoLinha == R_CAT) {
      snprintf(f->base, sizeof f->base, "https://addon.invalid/x");
      snprintf(f->catId, sizeof f->catId, "%s", rw->chave);
    }
    snprintf(slugs, sizeof slugs, "%s", rw->slugs);
    for (tok = strtok_r(slugs, " ", &sv); tok && nl < 64; tok = strtok_r(NULL, " ", &sv)) lista[nl++] = tok;
    f->ini = total; f->n = rw->n;
    for (int i = 0; i < rw->n; i++) {
      CatItem *c = &itens[total + i];
      snprintf(c->imdb, sizeof c->imdb, "tt7%02d%04d", k, i);
      if (rw->tipoLinha == R_PESSOAS) {
        int d = i % 6;
        snprintf(c->titulo, sizeof c->titulo, "%s", DIRETORES[d][0]);
        snprintf(c->tipo, sizeof c->tipo, "movie");
        if (dirArte) snprintf(c->poster, sizeof c->poster, "%s/f01/person-%s.jpg", dirArte, DIRETORES[d][1]);
        else snprintf(c->poster, sizeof c->poster, "deploy/app/art/poster/%02d.jpg", 20 + d);
        snprintf(c->backdrop, sizeof c->backdrop, "%s", c->poster);
        continue;
      }
      const Tit *t = tit(nl ? lista[i % nl] : "dune-part-two");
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
      // Paisagem P/M: o terceiro cartao sem logo (fallback do titulo em texto).
      if (!(cn->rows[k].filTipo == FIL_TIPO_COLECAO || cn->rows[k].filTipo == FIL_TIPO_SERVICO) ||
          strcmp(t->slug, "everything-everywhere-all-at-once"))
        arte(c->logo, sizeof c->logo, t->slug, "logo");
      // Retomar agora (GgRmS): Dune: Part Two parado com 1 h 12 restante, 70% visto.
      if (cn->retomar && !strcmp(t->slug, "dune-part-two") && i == 0) { c->progresso = 70; c->restanteMin = 72; }
      if (rw->tipoLinha == R_CW) {
        // B9tD42/aBQAm: Martian 1h 26min (40%), Fallout S1E1 18min (65%),
        // Prestige 1h 50min (5%), Andor S2E3 38min (60%).
        static const struct { const char *slug; int prog, resta, temp, ep; } CW[] = {
          { "martian", 40, 86, 0, 0 }, { "fallout", 65, 18, 1, 1 }, { "prestige", 5, 110, 0, 0 },
          { "andor", 60, 38, 2, 3 }, { "the-bear", 30, 24, 3, 2 } };
        for (int q = 0; q < (int)(sizeof CW / sizeof *CW); q++)
          if (!strcmp(CW[q].slug, t->slug)) {
            c->progresso = CW[q].prog; c->restanteMin = CW[q].resta;
            c->temporada = CW[q].temp; c->episodio = CW[q].ep;
          }
      }
      if (rw->tipoLinha == R_PROX) {
        // wsNPX: S2E6 Attila, S2E4 Harvest, S4E2 Opening Night, S2E1 The Strip.
        static const struct { const char *nome; int temp, ep; } EP[] = {
          { "Attila", 2, 6 }, { "Harvest", 2, 4 }, { "Opening Night", 4, 2 }, { "The Strip", 2, 1 } };
        c->temporada = EP[i % 4].temp; c->episodio = EP[i % 4].ep;
        snprintf(c->nomeEpisodio, sizeof c->nomeEpisodio, "%s", EP[i % 4].nome);
      }
    }
    total += rw->n;
  }
  cat_definir_tudo(itens, total, fils, nf);
  // Proximos: datas de estreia futuras (o selo "quando").
  if (cn->rows[0].chave && cn->rows[0].tipoLinha == R_PROX) {
    const char *ids[8]; int n = 0;
    long long agora = (long long)time(NULL) * 1000LL;
    time_t ta = (time_t)(agora / 1000LL);
    struct tm hoje;
    gmtime_r(&ta, &hoje);
    // Severance na sexta, Andor na terca, The Bear na quarta (proximos 7 dias,
    // calendario UTC); Fallout a 18 dias (a data curta).
    static const int DIA[] = { 5, 2, 3, -1 };
    for (int i = 0; i < cn->rows[0].n && n < 8; i++) {
      int d = DIA[i % 4];
      long long dias = d < 0 ? 18 : (long long)((d - hoje.tm_wday + 7) % 7);
      ids[n++] = itens[i].imdb;
      cwo_marcar_estreia(itens[i].imdb, (agora / 86400000LL + dias) * 86400000LL + 23LL * 3600000LL);
    }
    cwo_publicar_futuros(ids, n);
  }
  return total;
}

static int focar(const Cena *cn) {
  const char *alvo = cn->focoChave;
  if (!strcmp(alvo, "@streaming")) alvo = colStreaming;
  for (int r = 0; r < 14; r++) tecla(SDLK_UP);
  quadros(30, NULL);
  // Do destaque para baixo ate a fileira; se passar (ou se o primeiro Baixo
  // ja cair abaixo dela), volta subindo.
  const char *f = NULL;
  for (int d = 0; d < 12; d++) {
    tecla(SDLK_DOWN);
    quadros(20, NULL);
    f = home_fileira_focada();
    if (f && !strcmp(f, alvo)) break;
  }
  for (int d = 0; d < 12 && (!f || strcmp(f, alvo)); d++) {
    tecla(SDLK_UP);
    quadros(20, NULL);
    f = home_fileira_focada();
  }
  f = home_fileira_focada();
  if (!f || strcmp(f, alvo)) { fprintf(stderr, "[f01] %s: fileira %s nao alcancada (foco=%s)\n",
                                       cn->spec, alvo, f ? f : "-"); return 0; }
  for (int c = 0; c < 24; c++) tecla(SDLK_LEFT);
  quadros(10, NULL);
  int col = cn->focoCol;
  if (col < 0) {   // o See all: o fim da fileira
    // O hero do See all e o do ultimo titulo em repouso (A3hG4P = Tetvd,
    // J04Sv3 = wClgk: a coluna 2). Repousa nela e varre ate o fim sem quadro
    // entre as teclas, senao o titulo que assenta no caminho depende do
    // tempo de cada quadro.
    tecla(SDLK_RIGHT); quadros(30, NULL);
    for (int c = 0; c < 30; c++) tecla(SDLK_RIGHT);
    quadros(10, NULL);
  } else for (int c = 0; c < col; c++) { tecla(SDLK_RIGHT); quadros(6, NULL); }
  // A coluna pedida (o See all e a coluna n): sem isto, uma fileira mais
  // curta que a cena deixaria o foco no ultimo cartao e a captura sairia de
  // outro estado sem acusar.
  int got = home_coluna_focada(), n = home_fileira_n(alvo), quer = col < 0 ? n : col;
  if (got != quer) {
    fprintf(stderr, "[f01] %s: coluna %d em vez de %d na fileira %s (n=%d)\n",
            cn->spec, got, quer, alvo, n);
    return 0;
  }
  return 1;
}

int main(int argc, char **argv) {
  const char *saida = argc > 1 ? argv[1] : "/tmp/nv-f01-lote1";
  char png[900], cache[700];
  SDL_GLContext gl;
  int falhas = 0, feitas = 0;
  dados_iniciar("deploy/app/art");
  dirDados = dados_dir();
  if (!dirDados || !strstr(dirDados, "nuvio-f01-shot")) {
    fprintf(stderr, "recuse: NUVIO_DADOS tem de ser a pasta temporaria do teste\n");
    return 1;
  }
  dirArte = getenv("NV_F01_ARTE");
  if (dirArte && access(dirArte, R_OK)) dirArte = NULL;
  assert(SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER) == 0);
  IMG_Init(IMG_INIT_PNG | IMG_INIT_JPG);
#ifdef NV_LINUX_DESKTOP
  // O contexto de main.c no Linux: GLES2, o dialeto da TV.
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_ES);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 0);
  SDL_GL_SetAttribute(SDL_GL_ALPHA_SIZE, 8);
#else
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 1);
#endif
  janela = SDL_CreateWindow("Nuvio: Fluxo 01 lote 1", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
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
  ajusta(HOME_LAYOUT_MODERNA);
  assert(home_iniciar("deploy/app/art"));
  AddonRemoto addon = { .nome = "Fixture", .url = "http://127.0.0.1:1/manifest.json", .ativo = 1 };
  assert(addons_definir_lista(&addon, 1));
  for (int i = 0; i < NCENAS; i++) {
    const Cena *cn = &CENAS[i];
    if (argc > 2) {
      int quer = 0;
      for (int a = 2; a < argc; a++) if (!strcmp(argv[a], cn->spec)) quer = 1;
      if (!quer) continue;
    }
    relogio = !cn->retomar;
    ajusta(cn->layout);
    if (cn->limite) fil_definir_limite(cn->limite);
    if (cn->colecoes) colecoes(cn->colecoes);
    else col_definir_json("{\"collections\":[]}");
    montar(cn);
    quadros(2, NULL);
    // A forma escolhida de cada fileira (o que o painel Row style grava).
    for (int k = 0; k < 6 && cn->rows[k].chave; k++)
      if (cn->rows[k].filTipo) fil_definir_tipo(cn->rows[k].chave, cn->rows[k].filTipo);
    if (cn->colecoes == 2) fil_definir_tipo(colStreaming, FIL_TIPO_REDONDA);
    if (cn->retomar) {
      // GgRmS so tem a faixa Retomar agora: a fileira fonte fica desligada,
      // como a tela de Ajustes faz (o titulo continua no catalogo).
      static char chaves[64][FIL_CHAVE];
      int nk = fil_copiar_chaves(chaves, 64);
      for (int q = 0; q < nk; q++)
        if (!strcmp(chaves[q], cn->rows[0].chave)) { fil_alternar(q); break; }
      // Dune: Part Two interrompido com 1 h 12 restante, 70% visto (GgRmS), relogio desligado.
      for (int c = 0; c < 400; c++)
        if (!strcmp(itens[c].titulo, "Dune: Part Two")) {
          home_registrar_retorno(c, 168.0 * 60.0, 240.0 * 60.0);
          break;
        }
    }
    quadros(40, NULL);
    if (!focar(cn)) { falhas++; continue; }
    // Molas e artes assentadas; a arte do brilho e do hero decodificada.
    quadros(150, NULL);
    snprintf(png, sizeof png, "%s/%s", saida, cn->arquivo);
    quadros(1, png);
    printf("[f01] %s %s foco=%s/%s\n", cn->spec, cn->arquivo, home_fileira_focada(), home_rastro_foco());
    feitas++;
  }
  tex_encerrar();
  txt_encerrar();
  SDL_GL_DeleteContext(gl);
  SDL_DestroyWindow(janela);
  SDL_Quit();
  printf("[f01] capturas=%d falhas=%d arte=%s\n", feitas, falhas, dirArte ? dirArte : "deploy/app/art");
  return falhas ? 1 : 0;
}
