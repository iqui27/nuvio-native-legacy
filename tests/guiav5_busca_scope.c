#include <SDL2/SDL.h>
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#ifndef TEST_GUIDE_DOCK
#define TEST_GUIDE_DOCK 1
#endif

static Uint32 test_now_ms = 10000;
static Uint32 test_ticks(void) { return test_now_ms; }
#define SDL_GetTicks test_ticks

static int test_clean_names, test_transparent = 1;
__attribute__((weak)) int ajustes_guia_nomes_limpos(void) { return test_clean_names; }
__attribute__((weak)) void ajustes_definir_guia_nomes_limpos(int v) { test_clean_names = v != 0; }
__attribute__((weak)) int ajustes_guia_transparente(void) { return test_transparent; }
__attribute__((weak)) void ajustes_definir_guia_transparente(int v) { test_transparent = v != 0; }

#ifndef GUIA_UNDER_TEST
#define GUIA_UNDER_TEST "../src/guia.c"
#endif
#include GUIA_UNDER_TEST
#include "tela21.h"
#include "badges.h"

static float test_badge(float x, float y, const char *s, BadgeEstilo style, float a) {
  (void)x; (void)y; (void)s; (void)style; (void)a;
  return 80;
}
#define badge_desenhar test_badge
#define gfx_cor(...) ((void)0)
#define gfx_rect(...) ((void)0)
#define gfx_furo_raio(...) ((void)0)
#define t21_ilha(...) ((void)0)
#define t21_ilha_folha(...) ((void)0)
#define gfx_icone(...) ((void)0)
#define plrui_botao_repouso(...) ((void)0)
#define plrui_pilula_foco(...) ((void)0)
#define plrui_linha_foco(...) ((void)0)
#define plrui_kicker(...) ((void)0)
#define ajustes_ui_interruptor(...) ((void)0)

static char *category_fixture(const char *, const char *, const char *, const char *, int, int *);
#define xtream_consultar category_fixture
#ifndef GUIAV5_UNDER_TEST
#define GUIAV5_UNDER_TEST "../src/guiav5ui.c"
#endif
#include GUIAV5_UNDER_TEST
#undef xtream_consultar

static int failures;
#define CHECK(ok, name) do { \
  if (!(ok)) { fprintf(stderr, "FAIL: %s (line %d)\n", name, __LINE__); failures++; } \
  else puts("PASS: " name); \
} while (0)

static char *category_fixture(const char *server, const char *user, const char *password,
                              const char *request, int timeout, int *status) {
  (void)server; (void)user; (void)password; (void)request; (void)timeout;
  *status = 503;
  return NULL;
}

static void format_epg_time(time_t t, char *out, size_t cap) {
  struct tm tm;
  gmtime_r(&t, &tm);
  strftime(out, cap, "%Y%m%d%H%M%S +0000", &tm);
}

static void seed_mass_guide(void) {
  stagingZerar();
  sTeto = 30000;
  int source = sFonte(LTV_M3U, "mass-search", "Mass search", "");
  static char ids[4100][24], nomes[4100][24];
  sGrupoInfo(source, "News", 1);
  for (int i = 0; i < 4100; i++) {
    snprintf(ids[i], sizeof ids[i], "mass-%d", i);
    snprintf(nomes[i], sizeof nomes[i], "Mass %d", i);
    GCru channel = {0};
    channel.id = ids[i];
    channel.nome = nomes[i];
    channel.grupo = "News";
    channel.epgId = i == 4050 ? "mass-4050" : "";
    channel.tvgNome = channel.nome;
    channel.logo = channel.desc = channel.url = channel.ua = channel.ref = "";
    sCanalAdd(source, &channel);
    sLtvF[source].total++;
  }
  favLido = 1;
  nFav = 0;
  adotarStaging();
  estado = G_PRONTO;
  aberta = 1;

  time_t now = time(NULL);
  char start[32], end[32], xml[1024];
  format_epg_time(now - 600, start, sizeof start);
  format_epg_time(now + 1800, end, sizeof end);
  snprintf(xml, sizeof xml,
    "<tv><channel id=\"mass-4050\"><display-name>Mass 4050</display-name></channel>"
    "<channel id=\"alpha-low\"><display-name>Alpha Low</display-name></channel>"
    "<channel id=\"alpha-high\"><display-name>Alpha High</display-name></channel>"
    "<programme start=\"%s\" stop=\"%s\" channel=\"mass-4050\"><title>Far Beyond Programme</title></programme>"
    "<programme start=\"%s\" stop=\"%s\" channel=\"alpha-low\"><title>Alpha filler</title></programme>"
    "<programme start=\"%s\" stop=\"%s\" channel=\"alpha-high\"><title>Alpha filler</title></programme></tv>",
    start, end, start, end, start, end);
  assert(epg_xml_processar(xml) >= 1);
}

int main(void) {
  setvbuf(stdout, NULL, _IONBF, 0);
  static char tmp_dir[] = "/tmp/nuvio-guide-busca-scope-XXXXXX";
  const char *dir = getenv("NUVIO_DADOS");
  assert(SDL_Init(SDL_INIT_TIMER) == 0);
  if (!dir || !dir[0]) {
    assert(mkdtemp(tmp_dir));
    dir = tmp_dir;
    setenv("NUVIO_DADOS", dir, 1);
  }
  dados_iniciar(dir);
  ajustes_dir(dir);
  context();
  seed_mass_guide();

  snprintf(query, sizeof query, "far beyond");
  gd_buscar();
  CHECK(!gd_busca_completa, "large search stays incremental instead of one blocking scan");
  for (int passo = 0; passo < 100 && !gd_busca_completa; passo++) gd_buscar();
  CHECK(gd_busca_completa, "incremental large search finishes");
  int found = 0;
  for (int i = 0; i < gd_nachados; i++) if (!strcmp(gd_achados[i].nome, "Far Beyond Programme")) found = 1;
  CHECK(found, "search finds a programme after channel 4000");

  snprintf(query, sizeof query, "4051");
  gd_buscar();
  for (int passo = 0; passo < 100 && !gd_busca_completa; passo++) gd_buscar();
  found = 0;
  for (int i = 0; i < gd_nachados; i++)
    if (gd_achados[i].tipo == SPOT_TV_CANAL && gd_achados[i].num == 4051 && !strcmp(gd_achados[i].nome, "Mass 4050")) found = 1;
  CHECK(found, "numeric search matches the provider channel number");

  { int sug[1] = {-1}, pct[1] = {-1};
    int *seed = malloc(sizeof *seed); assert(seed); *seed = 1000; free(seed);
    int ns = epg_sugerir_pct("Alpha High", sug, pct, 1);
    CHECK(ns == 1 && sug[0] >= 0 && !strcmp(epg_canal_id(sug[0]), "alpha-high") && pct[0] >= 0,
          "full manual suggestion list replaces the lowest score deterministically"); }

  snprintf(screen, sizeof screen, "cartoes");
  snprintf(gv_pagina, sizeof gv_pagina, "cartoes");
  gv_zone = 6; gd_cart_lado = 0; gv_card = 0; gv_lin = gd_cart_lin = gv_off = 0;
  gv_snap_force = 1; gv_snapshot(); guia_definir_preview(1); ajustes_definir_guia_previa_destacar(1);
  { CatItem it; while (guia_pediu_preview(&it)) {} }
  gv_tick(); test_now_ms += 700; gv_tick();
  { CatItem it; CHECK(!guia_pediu_preview(&it), "category tile focus does not retune the live preview"); }
  gd_cart_lado = 1; gd_cart_lin = gv_lin = 0;
  gv_tick(); test_now_ms += 700; gv_tick();
  { CatItem it; CHECK(guia_pediu_preview(&it) && !strcmp(it.imdb, "mass-0"), "channel row focus still starts the live preview"); }
  SDL_Quit();
  return failures ? 1 : 0;
}
