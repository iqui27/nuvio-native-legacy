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

static void send_key(SDL_Keycode key, SDL_EventType type) {
  SDL_Event e;
  memset(&e, 0, sizeof e);
  e.type = type;
  e.key.keysym.sym = key;
  g5ui_event(&e);
}

static void hold_enter(void) {
  gv_ok_desde = 0;
  gv_ok_longo = 0;
  send_key(SDLK_RETURN, SDL_KEYDOWN);
  test_now_ms += 1000;
  gv_tick();
  send_key(SDLK_RETURN, SDL_KEYUP);
}

static void press_enter(void) {
  gv_ok_desde = 0;
  gv_ok_longo = 0;
  send_key(SDLK_RETURN, SDL_KEYDOWN);
  send_key(SDLK_RETURN, SDL_KEYUP);
}

static void format_epg_time(time_t t, char *out, size_t cap) {
  struct tm tm;
  gmtime_r(&t, &tm);
  strftime(out, cap, "%Y%m%d%H%M%S +0000", &tm);
}

static void seed_fake_guide(void) {
  stagingZerar();
  sTeto = 30000;
  int source = sFonte(LTV_M3U, "dvr-fixture", "DVR fixture", "");
  GCru channel = {0};
  channel.id = "channel-dvr";
  channel.nome = "Fixture channel";
  channel.grupo = "Fixture";
  channel.epgId = "fixture.epg";
  channel.tvgNome = channel.nome;
  channel.logo = channel.desc = channel.url = channel.ua = channel.ref = "";
  sGrupoInfo(source, channel.grupo, 1);
  sCanalAdd(source, &channel);
  sLtvF[source].total++;
  favLido = 1;
  nFav = 0;
  adotarStaging();
  estado = G_PRONTO;
  aberta = 1;

  time_t now = time(NULL);
  char past_start[32], past_end[32], next_start[32], next_end[32], xml[2048];
  format_epg_time(now - 3 * 3600, past_start, sizeof past_start);
  format_epg_time(now - 2 * 3600, past_end, sizeof past_end);
  format_epg_time(now + 3600, next_start, sizeof next_start);
  format_epg_time(now + 7200, next_end, sizeof next_end);
  snprintf(xml, sizeof xml,
    "<tv><channel id=\"fixture.epg\"><display-name>Fixture channel</display-name></channel>"
    "<programme start=\"%s\" stop=\"%s\" channel=\"fixture.epg\"><title>Fixture Past Programme</title></programme>"
    "<programme start=\"%s\" stop=\"%s\" channel=\"fixture.epg\"><title>Fixture Next Programme</title></programme></tv>",
    past_start, past_end, next_start, next_end);
  assert(epg_xml_processar(xml) >= 2);
  for (int i = 0; i < nCanais; i++) canais[i].epg = -1;
}

int main(void) {
  setvbuf(stdout, NULL, _IONBF, 0);
  static char tmp_dir[] = "/tmp/nuvio-guide-dvr-scope-XXXXXX";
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
  seed_fake_guide();

  time_t now = time(NULL);
  EpgProg next = {0};
  CHECK(guia_programa_proximo("channel-dvr", now, 0, &next) && next.ini > now,
        "fake EPG exposes a future programme");
  if (!next.titulo || next.ini <= now) return 1;
  char next_title[128];
  snprintf(next_title, sizeof next_title, "%s", next.titulo);

  g5ui_open("grade");
  gv_zone = 0;
  gv_lin = gv_off = gv_top = 0;
  gv_snap_force = 1;
  gv_snapshot();
  GVCh *channel = &gv_ch[0];
  time_t past_start = now - 3 * 3600;
  snprintf(channel->titulo[0], sizeof channel->titulo[0], "%s", "Fixture Past Programme");
  channel->np = 1;
  channel->p[0] = (EpgProg){past_start, now - 2 * 3600, channel->titulo[0], "Private fixture only"};
  gv_go("catchup");
  gv_tfoc = past_start + 30 * 60;
  CHECK(gv_prog(channel) && gv_prog(channel)->ini == past_start,
        "Guide focus resolves to the past fixture programme");

  int scheduled = dvr_agendar(channel->id, channel->nome, next_title, next.ini, next.fim, 0);
  CHECK(scheduled && dvr_agendado(channel->id, next.ini),
        "only the fake next programme is scheduled for recording");
  if (!scheduled) return 1;

  hold_enter();
#if TEST_GUIDE_DOCK
  CHECK(!strcmp(screen, "canal-opcoes"), "holding Enter opens dock programme options");
#else
  CHECK(!strcmp(screen, "opcoes"), "holding Enter opens base programme options");
#endif

  focus = 1916;
  press_enter();
  int next_still_scheduled = dvr_agendado(channel->id, next.ini);
  printf("past-program DVR: selected=past; next_recording_after=%d\n", next_still_scheduled);
  CHECK(!dvr_agendado(channel->id, past_start),
        "confirmation does not schedule the past programme");
#if TEST_GUIDE_DOCK
  CHECK(next_still_scheduled, "past-program action leaves the next recording scheduled");
#else
  CHECK(!next_still_scheduled, "base options explicitly cancel the next programme recording");
#endif

  CHECK(!strcmp(screen, "catchup"), "past-program confirmation returns to the guide");
  if (!next_still_scheduled) {
    int restored = dvr_agendar(channel->id, channel->nome, next_title, next.ini, next.fim, 0);
    CHECK(restored && dvr_agendado(channel->id, next.ini),
          "future-program positive control starts with a recording");
  }
  snprintf(channel->titulo[0], sizeof channel->titulo[0], "%s", next_title);
  channel->np = 1;
  channel->p[0] = (EpgProg){next.ini, next.fim, channel->titulo[0], "Private fixture only"};
  gv_tfoc = next.ini + (next.fim - next.ini) / 2;
  CHECK(gv_prog(channel) && gv_prog(channel)->ini == next.ini,
        "Guide focus resolves to the future fixture programme");

  hold_enter();
#if TEST_GUIDE_DOCK
  CHECK(!strcmp(screen, "canal-opcoes"), "future programme opens dock options");
#else
  CHECK(!strcmp(screen, "opcoes"), "future programme opens base options");
#endif
  focus = 1916;
  press_enter();
  int future_cancelled = !dvr_agendado(channel->id, next.ini);
  CHECK(future_cancelled, "selected future programme can be cancelled");

  hold_enter();
  focus = 1916;
  press_enter();
  int future_scheduled = dvr_agendado(channel->id, next.ini);
  CHECK(future_scheduled, "selected future programme can be scheduled");
  printf("future-program DVR: cancelled=%d; scheduled_again=%d\n",
         future_cancelled, future_scheduled);

  SDL_Quit();
  return failures ? 1 : 0;
}
