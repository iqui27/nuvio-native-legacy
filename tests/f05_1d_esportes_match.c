/* Fluxo 05 · Trilha 1D headless integration & contract test suite:
 * Covers E-01..03, E-05..07, C-01..08, T0/T0b/T0b-R/T0b-Exit/T1/T2/T3/T5/T6/T7,
 * normal + reversal + reduced motion + solid transparency + identity restoration. */
#include <SDL2/SDL.h>
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "gfx.h"

static Uint32 test_now_ms = 10000;
static Uint32 test_ticks(void) { return test_now_ms; }
#define SDL_GetTicks test_ticks

static int test_dvr_ok = 1;
static int test_tune_ok = 1;
static int test_tune_calls = 0;
static char test_last_tuned[128];
static int test_player_open = 0;
static int test_player_mini = 0;
static int test_player_loading = 0;
static int test_video_ready = 0;
static int test_video_failed = 0;
static char test_player_channel[128];
static int test_vidro_calls = 0;
static int test_scrim_hits_preview = 0;
static GfxRect test_watch_preview_guard = {0};
static int test_watch_preview_guard_on = 0;
static GfxRect test_last_comp_preview = {0};
static int test_last_comp_preview_seen = 0;

static int test_player_aberto_fn(void) { return test_player_open; }
static int test_player_mini_fn(void) { return test_player_mini; }
static int test_player_carregando_fn(void) { return test_player_loading; }
static int test_video_pronto_fn(void) { return test_video_ready; }
static int test_video_falhou_fn(void) { return test_video_failed; }
static const char *test_player_id_canal_fn(void) { return test_player_channel; }

static int test_dvr_suportado(char *motivo, size_t cap) {
  if (!test_dvr_ok && motivo && cap) snprintf(motivo, cap, "Indisponível nesta TV");
  return test_dvr_ok;
}

static int test_guia_pedir_canal_id(const char *id) {
  test_tune_calls++;
  if (id) snprintf(test_last_tuned, sizeof test_last_tuned, "%s", id);
  return test_tune_ok;
}

#define dvr_suportado test_dvr_suportado

#ifndef GUIA_UNDER_TEST
#define GUIA_UNDER_TEST "../src/guia.c"
#endif
#include GUIA_UNDER_TEST
#include "tela21.h"
#include "badges.h"
#include "plrui.h"
#include "ajustes.h"
#include "menu.h"
#include "dvr.h"

#undef dvr_suportado

static int test_rect_overlaps(GfxRect a, GfxRect b) {
  return a.x < b.x + b.w - 0.5f && a.x + a.w > b.x + 0.5f &&
         a.y < b.y + b.h - 0.5f && a.y + a.h > b.y + 0.5f;
}

static void test_gfx_cor(GfxRect r, float raio, float cr, float cg, float cb, float ca) {
  (void)cr; (void)cg; (void)cb;
  if (fabsf(r.x - 1152.0f) < 1.0f && fabsf(r.y - 324.0f) < 1.0f &&
      fabsf(r.w - 720.0f) < 1.0f && fabsf(r.h - 405.0f) < 1.0f) {
    test_last_comp_preview = r;
    test_last_comp_preview_seen++;
    return;
  }
  if (test_watch_preview_guard_on && test_last_comp_preview_seen > 0 && ca > 0.05f &&
      test_rect_overlaps(r, test_watch_preview_guard)) {
    /* Any external rect not strictly inside the preview card itself:
     * - mode 1 (in-flight T6): scrim fills (raio == 0) must NEVER touch the preview.
     * - mode 2 (settled E-02): NO external rect (scrim or settled island) may touch preview. */
    int insidePreview = r.x >= test_watch_preview_guard.x - 0.5f &&
                        r.x + r.w <= test_watch_preview_guard.x + test_watch_preview_guard.w + 0.5f &&
                        r.y >= test_watch_preview_guard.y - 0.5f &&
                        r.y + r.h <= test_watch_preview_guard.y + test_watch_preview_guard.h + 0.5f;
    if (!insidePreview && (test_watch_preview_guard_on == 2 || raio <= 0.001f)) {
      test_scrim_hits_preview++;
    }
  }
}

static void test_gfx_vidro_material(GfxRect r, float raio, float dens, float a) {
  (void)r; (void)raio; (void)dens; (void)a;
  test_vidro_calls++;
}

static float test_badge(float x, float y, const char *s, BadgeEstilo style, float a) {
  (void)x; (void)y; (void)s; (void)style; (void)a;
  return 80.0f;
}

#define badge_desenhar test_badge
#define gfx_cor test_gfx_cor
#define gfx_vidro_material test_gfx_vidro_material
#define gfx_rect(...) ((void)0)
#define gfx_anel(...) ((void)0)
#define gfx_anel_fora(...) ((void)0)
#define gfx_furo_raio(...) ((void)0)
#define gfx_sombra_sob(...) ((void)0)
#define gfx_luz_canto(...) ((void)0)
#define gfx_veu_css(...) ((void)0)
#define gfx_arte_cover(...) ((void)0)
#define gfx_material_tv(...) ((void)0)
#define gfx_material_tv_regional(...) ((void)0)
#define gfx_transformar(...) ((void)0)
#define gfx_sem_transformar() ((void)0)
#define t21_ilha(...) ((void)0)
#define t21_ilha_folha(...) ((void)0)
#define gfx_icone(...) ((void)0)
#define plrui_cartao(...) ((void)0)
#define plrui_botao_repouso(...) ((void)0)
#define plrui_pilula_foco(...) ((void)0)
#define plrui_linha_foco(...) ((void)0)
#define plrui_kicker(...) ((void)0)
#define plrui_anel_solto(...) ((void)0)
#define plrui_material_s(...) ((void)0)
#define ajustes_ui_interruptor(...) ((void)0)
#define menu_avatar_d21(...) ((void)0)
#define guia_pedir_canal_id test_guia_pedir_canal_id
#define dvr_suportado test_dvr_suportado

static char *category_fixture(const char *, const char *, const char *, const char *, int, int *);
#define xtream_consultar category_fixture

#define hash esp_fixture_hash
#define perfil esp_fixture_profile
#define arquivo esp_fixture_file
#define erro esp_fixture_error
#define revisao esp_fixture_revision
#define ocupado esp_fixture_busy
#define pronto esp_fixture_ready
#define fila esp_fixture_queue
#define resultado esp_fixture_result
#define buscar esp_fixture_worker
#define ordem esp_fixture_order
#include "../src/esportes.c"
#undef hash
#undef perfil
#undef arquivo
#undef erro
#undef revisao
#undef ocupado
#undef pronto
#undef fila
#undef resultado
#undef buscar
#undef ordem

#ifndef GUIAV5_UNDER_TEST
#define GUIAV5_UNDER_TEST "../src/guiav5ui.c"
#endif
#define player_aberto test_player_aberto_fn
#define player_mini_no_guia_ativo test_player_mini_fn
#define player_carregando test_player_carregando_fn
#define player_id_canal test_player_id_canal_fn
#define video_pronto test_video_pronto_fn
#define video_falhou test_video_falhou_fn
#include GUIAV5_UNDER_TEST
#undef player_aberto
#undef player_mini_no_guia_ativo
#undef player_carregando
#undef player_id_canal
#undef video_pronto
#undef video_falhou
#undef xtream_consultar
#undef dvr_suportado
#undef guia_pedir_canal_id
#undef gfx_cor
#undef gfx_vidro_material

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

static void frame_dt(Uint32 dt_ms) {
  test_now_ms += dt_ms;
  gv_dt = (float)dt_ms / 1000.0f;
  num_focus = 0;
  gv_reg = 1;
  gv_sports_screen();
  gv_reg = 0;
}

static void send_key(SDL_Keycode key) {
  gv_event(key, 0);
}

static int has_focus_id(int id) {
  for (int i = 0; i < num_focus; i++) if (next_focus[i] == id) return 1;
  return 0;
}

static int find_focus_rect(int id, GfxRect *out) {
  for (int i = 0; i < num_focus; i++) {
    if (next_focus[i] == id) {
      if (out) *out = focus_rect[i];
      return 1;
    }
  }
  return 0;
}

static void seed_guide_channels(void) {
  free(canais);
  nCanais = 3;
  canais = calloc((size_t)nCanais, sizeof *canais);
  canais[0] = (GCanal){ .id = "ch-bbc", .nome = "BBC One HD", .cat = 0, .base = "", .tipo = "channel", .epg = -1 };
  canais[1] = (GCanal){ .id = "ch-sky", .nome = "Sky Sports", .cat = 0, .base = "", .tipo = "channel", .epg = -1 };
  canais[2] = (GCanal){ .id = "ch-tnt", .nome = "TNT Sports", .cat = 0, .base = "", .tipo = "channel", .epg = -1 };
  if (nCats < 1) { nCats = 1; cats = calloc(1, sizeof *cats); cats[0].nome = "Esportes"; }
  nLtvF = 1;
  snprintf(ltvF[0].nome, sizeof ltvF[0].nome, "Fixture IPTV");
  snprintf(ltvF[0].chave, sizeof ltvF[0].chave, "fixture");
  ltvF[0].tipo = LTV_M3U;
  fontesOk = cacheLido = 1;
  perfilPrefs = perfis_ativo();
  estado = G_PRONTO;
  gv_snap_force = 1;
  gv_snapshot();
}

static EspEvento make_match(const char *id, const char *mod, const char *ligaId, const char *liga,
                            const char *t0, const char *t1, const char *p0, const char *p1,
                            int st, time_t ini, const char *ch) {
  EspEvento e = {0};
  snprintf(e.id, sizeof e.id, "%s", id);
  snprintf(e.modalidade, sizeof e.modalidade, "%s", mod);
  snprintf(e.ligaId, sizeof e.ligaId, "%s", ligaId);
  snprintf(e.liga, sizeof e.liga, "%s", liga);
  snprintf(e.nome, sizeof e.nome, "%s × %s", t0, t1);
  snprintf(e.local, sizeof e.local, "Stadium");
  snprintf(e.detalhe, sizeof e.detalhe, "%s", st == 1 ? "67' · 2º tempo" : st == 2 ? "90+4'" : "");
  e.estado = st;
  e.inicio = ini;
  e.fim = ini + 7200;
  e.nParticipantes = 2;
  snprintf(e.participantes[0].id, sizeof e.participantes[0].id, "%s-id", t0);
  snprintf(e.participantes[0].nome, sizeof e.participantes[0].nome, "%s", t0);
  snprintf(e.participantes[0].curto, sizeof e.participantes[0].curto, "%s", t0);
  snprintf(e.participantes[0].pontos, sizeof e.participantes[0].pontos, "%s", p0);
  snprintf(e.participantes[1].id, sizeof e.participantes[1].id, "%s-id", t1);
  snprintf(e.participantes[1].nome, sizeof e.participantes[1].nome, "%s", t1);
  snprintf(e.participantes[1].curto, sizeof e.participantes[1].curto, "%s", t1);
  snprintf(e.participantes[1].pontos, sizeof e.participantes[1].pontos, "%s", p1);
  e.nEmissoras = 2;
  snprintf(e.emissoras[0], sizeof e.emissoras[0], "%s", ch);
  snprintf(e.emissoras[1], sizeof e.emissoras[1], "Sky Sports");
  return e;
}

static void seed_sports_fixture(void) {
  esportes_abrir_sessao();
  gs_started = 1;
  gs_start();

  free(catalogo);
  catalogo = calloc(4, sizeof *catalogo);
  nCatalogo = 4;
  catalogoIdioma = ajustes_idioma();
  catalogoFeitos = 0xffff;

  /* 0: FA Cup (cup -> Chave), 1: Premier League (league -> Tabela), 2: NBA (basketball), 3: Formula 1 */
  catalogo[0].modalidade = 0;
  snprintf(catalogo[0].liga.id, sizeof catalogo[0].liga.id, "eng.fa");
  snprintf(catalogo[0].liga.nome, sizeof catalogo[0].liga.nome, "FA Cup");

  catalogo[1].modalidade = 0;
  snprintf(catalogo[1].liga.id, sizeof catalogo[1].liga.id, "eng.1");
  snprintf(catalogo[1].liga.nome, sizeof catalogo[1].liga.nome, "Premier League");

  catalogo[2].modalidade = 2;
  snprintf(catalogo[2].liga.id, sizeof catalogo[2].liga.id, "nba");
  snprintf(catalogo[2].liga.nome, sizeof catalogo[2].liga.nome, "NBA");

  catalogo[3].modalidade = 7;
  snprintf(catalogo[3].liga.id, sizeof catalogo[3].liga.id, "f1");
  snprintf(catalogo[3].liga.nome, sizeof catalogo[3].liga.nome, "Formula 1");

  time_t now = time(NULL);
  free(eventos);
  eventos = calloc(6, sizeof *eventos);
  nEventos = 6;
  eventosModalidade = 0;
  eventosIdioma = ajustes_idioma();
  snprintf(eventosLiga, sizeof eventosLiga, "eng.fa");

  eventos[0] = make_match("ev-live", "soccer", "eng.fa", "FA Cup", "Everton", "Sevilla FC", "1", "0", 1, now - 2400, "TNT Sports");
  eventos[1] = make_match("ev-next", "soccer", "eng.fa", "FA Cup", "Bristol Rovers", "Cambridge United", "", "", 0, now + 3600, "BBC One HD");
  eventos[2] = make_match("ev-done", "soccer", "eng.fa", "FA Cup", "Coventry City", "Everton", "2", "1", 2, now - 9000, "BBC One HD");
  eventos[3] = make_match("ev-pl1", "soccer", "eng.1", "Premier League", "Liverpool", "Chelsea", "1", "0", 1, now - 1800, "Sky Sports");
  eventos[4] = make_match("ev-pl2", "soccer", "eng.1", "Premier League", "Arsenal", "Tottenham", "", "", 0, now + 7200, "Sky Sports");
  eventos[5] = make_match("ev-nba", "basketball", "nba", "NBA", "Lakers", "Warriors", "", "", 0, now + 5400, "TNT Sports");

  for (int i = 0; i < 8; i++) { free(rowCache[i].eventos); rowCache[i] = (EspRowCache){.linha = -1}; }
  rowCache[0] = (EspRowCache){.linha = 0, .n = 3, .estado = 1, .dia = 8, .uso = 1, .desde = now, .eventos = calloc(3, sizeof *eventos)};
  memcpy(rowCache[0].eventos, &eventos[0], 3 * sizeof *eventos);
  rowCache[1] = (EspRowCache){.linha = 1, .n = 2, .estado = 1, .dia = 8, .uso = 1, .desde = now, .eventos = calloc(2, sizeof *eventos)};
  memcpy(rowCache[1].eventos, &eventos[3], 2 * sizeof *eventos);
  rowCache[2] = (EspRowCache){.linha = 2, .n = 1, .estado = 1, .dia = 8, .uso = 1, .desde = now, .eventos = calloc(1, sizeof *eventos)};
  memcpy(rowCache[2].eventos, &eventos[5], 1 * sizeof *eventos);

  /* Seed standings & stats for E-07 and C-03/C-04 */
  nClassif = 3;
  classifEstado = 1;
  classifModalidade = 0;
  snprintf(classifLiga, sizeof classifLiga, "eng.1");
  classifIdioma = ajustes_idioma();
  classifDesde = now;
  memset(classif, 0, sizeof classif);
  classif[0] = (EspClassif){ .id = "liv", .nome = "Liverpool", .pos = 1, .jogos = 10, .vitorias = 8, .empates = 1, .derrotas = 1, .saldo = 13, .pontos = 25 };
  classif[1] = (EspClassif){ .id = "mci", .nome = "Manchester City", .pos = 2, .jogos = 10, .vitorias = 7, .empates = 2, .derrotas = 1, .saldo = 10, .pontos = 23 };
  classif[2] = (EspClassif){ .id = "che", .nome = "Chelsea", .pos = 3, .jogos = 10, .vitorias = 5, .empates = 3, .derrotas = 2, .saldo = 8, .pontos = 18 };

  nStats = 3;
  statsModalidade = 0;
  snprintf(statsLiga, sizeof statsLiga, "eng.fa");
  snprintf(statsEventoId, sizeof statsEventoId, "ev-live");
  statsIdioma = ajustes_idioma();
  statsDesde = now;
  memset(stats, 0, sizeof stats);
  snprintf(stats[0].rotulo, sizeof stats[0].rotulo, "Posse");
  snprintf(stats[0].casa, sizeof stats[0].casa, "58%%");
  snprintf(stats[0].fora, sizeof stats[0].fora, "42%%");
  snprintf(stats[1].rotulo, sizeof stats[1].rotulo, "Finalizações");
  snprintf(stats[1].casa, sizeof stats[1].casa, "9");
  snprintf(stats[1].fora, sizeof stats[1].fora, "6");
  snprintf(stats[2].rotulo, sizeof stats[2].rotulo, "Zero");
  snprintf(stats[2].casa, sizeof stats[2].casa, "0");
  snprintf(stats[2].fora, sizeof stats[2].fora, "0");

  gs_sport = -1;
  gs_league = -1;
  gs_page = 0;
  gs_depth = 0;
  gs_revision = ~0u;
  esp_fixture_revision++;
}

int main(void) {
  const char *dir = getenv("NUVIO_DADOS");
  assert(dir && dir[0]);
  dados_iniciar(dir);
  dados_gravar("ajustes.txt", "idioma 0\nidiomaAutoLocal 0\nanimacoes 0\nselected_theme 2\nescalaTextoLocal 2\nescalaTextoVersaoLocal 1\n");
  ajustes_dir(dir);
  ajustes_definir_vidro(1);
  seed_guide_channels();
  seed_sports_fixture();

  /* 1. E-01 Hub: geometry, default focus 2060, subheader 2021..2003, Agenda completa, hold C-08 */
  g5ui_open("esportes-ligas");
  focus = -1;
  frame_dt(16);
  CHECK(!strcmp(screen, "esportes-ligas"), "E-01 opens Hub");
  CHECK(focus == 2060, "E-01 default focus is 2060 (Assistir ao vivo)");
  CHECK(has_focus_id(2021) && has_focus_id(2010) && has_focus_id(2001) && has_focus_id(2002) && has_focus_id(2003),
        "E-01 subheader has Buscar, Ligas e esportes, Meus times, Filtros, Agenda completa");
  {
    GfxRect rHeroBtn = {0}, rMod = {0};
    CHECK(find_focus_rect(2060, &rHeroBtn) && rHeroBtn.x >= 48.0f && rHeroBtn.y + rHeroBtn.h <= 208.0f + 496.0f,
          "E-01 Hero CTA sits inside (48,208,1196,496)");
    CHECK(find_focus_rect(2070, &rMod) && rMod.y >= 728.0f && fabsf(rMod.h - 218.0f) < 1.5f,
          "E-01 Modalities shelf starts at y>=728 with height 218");
  }
  send_key(SDLK_UP);
  CHECK(focus == 2021, "E-01 Up from Hero reaches Buscar (2021)");
  send_key(SDLK_RIGHT); CHECK(focus == 2010, "E-01 Right reaches Ligas e esportes (2010)");
  send_key(SDLK_RIGHT); CHECK(focus == 2001, "E-01 Right reaches Meus times (2001)");
  send_key(SDLK_RIGHT); CHECK(focus == 2002, "E-01 Right reaches Filtros (2002)");
  send_key(SDLK_RIGHT); CHECK(focus == 2003, "E-01 Right reaches Agenda completa (2003)");
  send_key(SDLK_RETURN);
  CHECK(!strcmp(screen, "esportes-hoje"), "E-01 Agenda completa opens esportes-hoje");
  send_key(SDLK_ESCAPE);
  CHECK(!strcmp(screen, "esportes-ligas") && focus == 2003, "E-01 Back from Agenda completa restores 2003");

  /* Long-OK hold on Hub agenda card opens C-08 Where to Watch */
  gs_hub_hold(3001, 0);
  CHECK(!strcmp(screen, "esportes-onde-assistir") && gs_watch_sheet_mode == 1, "E-01 long-OK opens C-08");
  send_key(SDLK_ESCAPE);
  CHECK(!strcmp(screen, "esportes-ligas") && focus == 3001, "C-08 Back restores Hub agenda card 3001");

  /* 2. E-01 Modality card -> E-02 Picker -> E-05 Competition (FA Cup) + E-06 Chave */
  focus = 2070;
  send_key(SDLK_RETURN);
  CHECK(gs_picker_open == 1 && gs_picker_sport == 0, "E-01 Modality 2070 opens E-02 on Futebol without skipping league picker");
  /* Activate FA Cup (league 0) */
  focus = 3240;
  send_key(SDLK_RETURN);
  CHECK(!strcmp(screen, "esportes-liga") && !strcmp(gs_comp_league.id, "eng.fa") && focus == 3110 && gs_comp_tab == 0,
        "E-02 activating FA Cup opens E-05 Competition page on Jogos (3110)");
  CHECK(gs_t7.ativo && gs_t7.desde_hub, "T7 Hub->Competition crossfade starts");
  frame_dt(80);
  CHECK(gs_t7.ativo, "T7 still active at 80 ms (160 ms total)");
  /* Mid-T7 Back reverses smoothly */
  send_key(SDLK_ESCAPE);
  CHECK(gs_t7.reverso == 1, "T7 Back mid-crossfade reverses alphas smoothly");
  frame_dt(170);
  CHECK(!strcmp(screen, "esportes-ligas") && focus == 2070, "T7 reversal settles back on Hub restoring opener 2070");

  /* Re-enter FA Cup cleanly and settle T7 + T6 close */
  send_key(SDLK_RETURN);
  focus = 3240;
  send_key(SDLK_RETURN);
  frame_dt(200);
  frame_dt(200);
  CHECK(!strcmp(screen, "esportes-liga") && !gs_t7.ativo && !gs_picker_ilha.ativa, "E-05 settled cleanly");

  /* 3. E-05 / E-06 Instant 0ms tab switching with arrows (NO OK needed!) */
  CHECK(gs_comp_is_cup(&gs_comp_league) == 1, "FA Cup detected as cup (Chave variant E-06)");
  focus = 3110;
  send_key(SDLK_RIGHT);
  CHECK(focus == 3111 && gs_comp_tab == 1, "E-05 arrow Right instantly switches tab to Ao vivo (0 ms)");
  send_key(SDLK_RIGHT);
  CHECK(focus == 3112 && gs_comp_tab == 2, "E-05 arrow Right instantly switches tab to Proximos (0 ms)");
  send_key(SDLK_RIGHT);
  CHECK(focus == 3113 && gs_comp_tab == 3, "E-05 arrow Right instantly switches tab to Resultados (0 ms)");
  send_key(SDLK_RIGHT);
  CHECK(focus == 3114 && gs_comp_tab == 4, "E-06 arrow Right instantly switches tab to Chave (0 ms)");
  /* On Chave (informational stage), Down goes straight to bottom shelf 3140 */
  send_key(SDLK_DOWN);
  CHECK(focus == 3140, "E-06 Down from Chave skips informational stage straight to Hoje e proximos (3140)");
  focus = 3114;
  send_key(SDLK_RIGHT);
  CHECK(focus == 3130, "E-06 Right at end of tabs enters Onde assistir (3130)");

  /* 4. E-02 T6 from E-05: 44ms na mola das folhas, preview FIXED at (1152,324,720,405), NO scrim on preview! */
  focus = 3100;
  send_key(SDLK_RETURN);
  CHECK(gs_picker_open == 1 && fabsf(gs_picker_origem.x - 1515.0f) < 0.1f,
        "T6 from E-05 originates from clock capsule (1515,31,334,58)");
  test_watch_preview_guard = (GfxRect){1152.0f, 324.0f, 720.0f, 405.0f};
  test_watch_preview_guard_on = 1;
  test_scrim_hits_preview = 0;
  test_last_comp_preview_seen = 0;
  frame_dt(44);
  {
    GfxRect pr44 = gs_picker_rect_atual();
    CHECK(fabsf(pr44.x - (float)f05_mix(1515.0, 48.0, f05_ilha_abrir(44.0))) < 0.05f, "T6 at 44 ms follows the sheet spring");
    CHECK(test_last_comp_preview_seen > 0 && fabsf(test_last_comp_preview.x - 1152.0f) < 0.01f &&
          fabsf(test_last_comp_preview.y - 324.0f) < 0.01f,
          "E-02 MUST NOT move E-05 preview (1152,324,720,405)");
    CHECK(test_scrim_hits_preview == 0, "E-02 scrim MUST NOT darken E-05 preview");
    CHECK(f05_ilha_conteudo_alfa(40.0) == 0.0 && f05_ilha_conteudo_alfa(44.0) > 0.0, "T6 content starts with the box still moving");
  }
  test_watch_preview_guard_on = 0;

  /* Rapid sport switch in E-02 advances generation guard */
  {
    unsigned g0 = gs_picker_gen;
    focus = 3200;
    send_key(SDLK_DOWN);
    CHECK(gs_picker_gen == g0 + 1 && gs_picker_req_sport == gs_picker_sport,
          "E-02 rapid sport switch increments generation guard");
    send_key(SDLK_UP);
    CHECK(gs_picker_sport == 0, "E-02 returns to Futebol");
  }

  /* Interrupt T6 mid-open (160 ms total, closes from the current size, 0 hitboxes on exit frame 1!) */
  frame_dt(116); /* now at 160 ms */
  CHECK(fabs(f05_ilha_conteudo_alfa(120.0) - 0.5) < 1e-6 && f05_ilha_conteudo_alfa(200.0) == 1.0,
        "T6 content fade matches 40..200 ms window");
  send_key(SDLK_ESCAPE);
  CHECK(!gs_picker_open && gs_picker_ilha.ativa && fabs(gs_picker_ilha.origem_frac - f05_ilha_abrir(160.0)) < 0.02,
        "T6 Back mid-open closes from the current size");
  CHECK(focus == 3100, "T6 Back restores opener focus (3100) on input frame");
  frame_dt(16);
  CHECK(!has_focus_id(3200) && !has_focus_id(3240), "T6 removes picker hitboxes on 1st frame of exit");
  frame_dt(300);
  CHECK(!gs_picker_ilha.ativa, "T6 close finishes cleanly");

  /* Reopening same competition (FA Cup) resets to Jogos without pushing duplicate history */
  {
    int d0 = gs_depth;
    gs_comp_tab = 4;
    focus = 3100;
    send_key(SDLK_RETURN);
    /* Let E-02 fully settle (340 ms) and prove neither island nor scrim overlaps preview! */
    test_watch_preview_guard_on = 2;
    test_scrim_hits_preview = 0;
    test_last_comp_preview_seen = 0;
    frame_dt(340);
    test_watch_preview_guard_on = 0;
    CHECK(test_last_comp_preview_seen > 0 && test_scrim_hits_preview == 0,
          "Settled E-02 island (48,28,940,920) + scrim keep E-05 preview 100% unveiled");
    focus = 3240; /* FA Cup */
    send_key(SDLK_RETURN);
    CHECK(gs_depth == d0 && gs_comp_tab == 0 && focus == 3110,
          "T7 reopening same competition resets Jogos without stacking history");
    frame_dt(200);
  }

  /* Switching to Premier League opens E-07 (Tabela) + T7 */
  focus = 3100;
  send_key(SDLK_RETURN);
  focus = 3241; /* Premier League */
  send_key(SDLK_RETURN);
  CHECK(!strcmp(gs_comp_league.id, "eng.1") && gs_comp_is_cup(&gs_comp_league) == 0,
        "E-07 Premier League detected as league (Tabela variant)");
  frame_dt(200);
  frame_dt(200);
  focus = 3110;
  for (int i = 0; i < 4; i++) send_key(SDLK_RIGHT);
  CHECK(focus == 3114 && gs_comp_tab == 4, "E-07 arrow Right reaches Tabela immediately");
  frame_dt(16);

  /* 5. E-03 Adjustments Island T5 (1232,31,640,H) + inline toggles */
  send_key(SDLK_ESCAPE); /* back to Hub */
  CHECK(!strcmp(screen, "esportes-ligas"), "Back from Competition returns to Hub");
  focus = 2002;
  send_key(SDLK_RETURN);
  CHECK(!strcmp(screen, "esportes-ajustes") && focus == 2050,
        "E-03 opens on 1st league toggle (2050)");
  frame_dt(320);
  {
    GfxRect ar = gs_ajustes_rect_atual(680.0f);
    CHECK(fabsf(ar.x - 1232.0f) < 0.5f && fabsf(ar.y - 31.0f) < 0.5f && fabsf(ar.w - 640.0f) < 0.5f,
          "E-03 settles as right Clock Island T5 at (1232,31,640,H)");
  }
  focus = 2036; send_key(SDLK_RETURN);
  CHECK(gs_sem_spoiler() == 1, "E-03 inline toggle Ocultar placares works");
  focus = 2038; send_key(SDLK_RETURN);
  CHECK(gs_so_meus_times == 1, "E-03 inline toggle So meus times works");
  send_key(SDLK_RETURN); CHECK(gs_so_meus_times == 0, "E-03 So meus times toggles back off");
  focus = 2036; send_key(SDLK_RETURN); CHECK(gs_sem_spoiler() == 0, "E-03 Ocultar placares toggles back off");
  send_key(SDLK_ESCAPE);
  CHECK(!strcmp(screen, "esportes-ligas") && focus == 2002, "E-03 Back restores Filtros (2002)");

  /* 6. Match Center C-01..C-05 + T0 + T1 + T2 + T3 */
  /* T0 entry from Hero Detalhes (2061) -> mid-flight Back preserves linear p (0 jump) */
  focus = 2061;
  send_key(SDLK_RETURN);
  CHECK(!strcmp(screen, "esportes-evento") && gs_mc_fase == GS_MC_T0, "T0 opens Match Center from Hub Hero Detalhes");
  CHECK(!has_focus_id(2097) && !has_focus_id(2098) && !has_focus_id(2099), "Debug Contorno bar removed");
  frame_dt(250); /* p = 0.5 */
  {
    GfxRect beforeBack = gs_evento_video_rect_atual();
    double pBefore = gs_t0_rampa.p;
    send_key(SDLK_ESCAPE); /* reverse T0 */
    GfxRect afterBack = gs_evento_video_rect_atual();
    CHECK(gs_mc_fase == GS_MC_T0 && gs_t0_rampa.alvo == 0 && fabs(gs_t0_rampa.p - pBefore) < 1e-6,
          "T0 mid-flight Back reverses preserving linear p");
    CHECK(fabsf(beforeBack.x - afterBack.x) < 0.01f && fabsf(beforeBack.w - afterBack.w) < 0.01f,
          "T0 reversal has 0 px jump");
    frame_dt(16);
    CHECK(num_focus == 0, "T0 exit removes all hitboxes on 1st frame of exit");
    frame_dt(250);
    CHECK(!strcmp(screen, "esportes-ligas") && focus == 2061, "T0 reversal returns to Hub restoring 2061");
  }

  /* Full T0 settle -> C-01 exact rect (720,168,1152,648) -> T1 exact 65ms/66ms/100ms/137.5ms */
  focus = 2061;
  send_key(SDLK_RETURN);
  frame_dt(500);
  {
    float top,bot,body,wing,det;
    gs_mc_vidro_geo_atual(&top,&bot,&body,&wing,&det);
    CHECK(top==120 && bot==600 && body==792 && wing==792 && det==0,
          "C-01: painel recolhido 792 x 480 em y local 120");
    GfxRect c01 = gs_evento_video_rect_atual();
    CHECK(fabsf(c01.x - 720.0f) < 0.5f && fabsf(c01.y - 168.0f) < 0.5f &&
          fabsf(c01.w - 1152.0f) < 0.5f && fabsf(c01.h - 648.0f) < 0.5f,
          "C-01 settled video rect is exact (720,168,1152,648) with my=144");
  }
  focus = 2094;
  send_key(SDLK_RETURN); /* Start T1 */
  frame_dt(65);
  CHECK(gs_evento_abas_ativas() == 0, "T1 at 65 ms: B <= 0.5 -> tabs INACTIVE");
  send_key(SDLK_DOWN);
  CHECK(focus == 2094, "T1 at 65 ms: Down does NOT enter tabs before B > 0.5");
  frame_dt(1); /* 66 ms */
  CHECK(gs_evento_abas_ativas() == 1, "T1 at 66 ms: B > 0.5 -> tabs ACTIVE");
  frame_dt(34); /* 100 ms */
  {
    GfxRect r100 = gs_evento_video_rect_atual();
    CHECK(fabsf(r100.x - 850.9041f) < 0.05f && fabsf(r100.w - 1021.0959f) < 0.05f &&
          fabsf((r100.x + r100.w) - 1872.0f) < 0.05f,
          "T1 at 100 ms matches exact contract x=850.9041 w=1021.0959 right=1872");
  }
  frame_dt(38); /* 138 ms (> 137.5 ms) */
  CHECK(gs_evento_detalhe_alfa_atual() > 0.999f, "T1 details alpha saturates by 137.5 ms");
  frame_dt(362); /* 500 ms settled Saddle */
  {
    float top,bot,body,wing,det;
    gs_mc_vidro_geo_atual(&top,&bot,&body,&wing,&det);
    CHECK(top==12 && bot==708 && body==1064 && wing==1824 && det==300,
          "C-02: painel de detalhes 1064 x 696 e base 1824");
    GfxRect r500 = gs_evento_video_rect_atual();
    CHECK(fabsf(r500.x - 912.0f) < 0.5f && fabsf(r500.y - 222.0f) < 0.5f &&
          fabsf(r500.w - 960.0f) < 0.5f && fabsf(r500.h - 540.0f) < 0.5f,
          "T1 settled Saddle video rect is exact (912,222,960,540)");
  }

  /* T3 instant 0 ms tab switches C-02 -> C-03 -> C-04 -> C-05 */
  CHECK(focus == 2090 && gs_tab == 0, "T1 moves focus to the Resumo tab once tabs accept input (2090)");
  send_key(SDLK_RIGHT);
  CHECK(focus == 2091 && gs_tab == 1 && gs_tab_t == 1.0f && gs_tab_prev == -1,
        "T3 arrow Right switches instantaneously (0 ms) to Estatisticas (C-03)");
  send_key(SDLK_RIGHT);
  CHECK(focus == 2092 && gs_tab == 2 && gs_tab_t == 1.0f && gs_tab_prev == -1,
        "T3 arrow Right switches instantaneously (0 ms) to Tabela (C-04)");
  send_key(SDLK_RIGHT);
  CHECK(focus == 2093 && gs_tab == 3 && gs_tab_t == 1.0f && gs_tab_prev == -1,
        "T3 arrow Right switches instantaneously (0 ms) to Transmissao (C-05)");

  /* C-05 DVR button obeys dvr_suportado(NULL,0) */
  test_dvr_ok = 0;
  frame_dt(16);
  CHECK(!has_focus_id(2096), "C-05 hides DVR button when dvr_suportado()==0");
  test_dvr_ok = 1;
  frame_dt(16);
  CHECK(has_focus_id(2096), "C-05 shows DVR button when dvr_suportado()==1");

  /* T2 collapse removes tabs immediately and preserves linear p on reversal */
  send_key(SDLK_ESCAPE);
  CHECK(gs_morph_rampa.alvo == 0 && focus == 2094 && !gs_evento_abas_ativas(),
        "T2 Back immediately sets focus=2094 and deactivates tabs");
  frame_dt(250);
  {
    double pMid = gs_morph_rampa.p;
    send_key(SDLK_RETURN); /* re-expand mid-T2 */
    CHECK(gs_morph_rampa.alvo == 1 && fabs(gs_morph_rampa.p - pMid) < 1e-6,
          "T2->T1 mid-flight reversal preserves linear p continuously");
    send_key(SDLK_ESCAPE);
    frame_dt(300);
  }
  send_key(SDLK_ESCAPE); /* exit back to Hub */
  CHECK(!strcmp(screen, "esportes-ligas") && focus == 2061, "Hero Match Center exit restores 2061");

  /* 7. T0b -> T0b-R (137.5 ms ZERO jump!) -> T0b-Exit + identity focus restoration after reorder */
  char openedAgendaId[100] = "";
  snprintf(openedAgendaId, sizeof openedAgendaId, "%s", gs_games[gs_agenda_ids[1]].id);
  focus = 3001; /* Agenda item 1 (ev-pl1) */
  send_key(SDLK_RETURN);
  CHECK(!strcmp(screen, "esportes-evento") && gs_mc_fase == GS_MC_T0B && focus == 2090,
        "T0b from Agenda enters directly in Saddle with focus=2090");
  frame_dt(16);
  CHECK(focus == 2090, "T0b keeps Resumo focused while the tabs fade in");
  frame_dt(122); /* ~137.5 ms: p = 0.276 */
  {
    GfxRect preR = gs_evento_video_rect_atual();
    send_key(SDLK_ESCAPE); /* 1st Back -> T0b-R frozen retarget! */
    GfxRect postR = gs_evento_video_rect_atual();
    CHECK(gs_mc_fase == GS_MC_T0B_R && focus == 2094 && !gs_evento_abas_ativas(),
          "1st Back during T0b starts T0b-R with focus=2094");
    CHECK(fabsf(preR.x - postR.x) < 0.01f && fabsf(preR.y - postR.y) < 0.01f &&
          fabsf(preR.w - postR.w) < 0.01f && fabsf(preR.h - postR.h) < 0.01f,
          "T0b-R frozen retarget has 0.0 px jump (eliminates 134.4 px jump)");
    /* 2nd Back mid-T0b-R -> T0b-Exit frozen to Hub Hero (48,208,1196,496) */
    frame_dt(100);
    GfxRect preEx = gs_evento_video_rect_atual();
    send_key(SDLK_ESCAPE);
    GfxRect postEx = gs_evento_video_rect_atual();
    CHECK(gs_mc_fase == GS_MC_T0B_EXIT && fabsf(preEx.x - postEx.x) < 0.01f,
          "2nd Back starts T0b-Exit with 0.0 px jump");
    frame_dt(16);
    CHECK(num_focus == 0, "T0b-Exit strips hitboxes on 1st frame of exit");
    /* Finish ev-live so openedAgendaId (ev-pl1) shifts from slot 1 -> slot 0! */
    rowCache[0].eventos[0].estado = 2;
    esp_fixture_revision++;
    frame_dt(500);
    /* E-01: o destaque nao se repete na agenda; o jogo que subiu a destaque
     * recebe o foco no «Assistir» dele. */
    CHECK(!strcmp(screen, "esportes-ligas") && focus == 2060 &&
          !strcmp(gs_games[gs_agenda_ids[0]].id, openedAgendaId),
          "T0b-Exit restores focus by exact event identity (3001->2060) even after reorder");
  }

  /* 8. C-06 Future geometry (852,188,1020,416 -> 912,222,960,540) + C-07 Finished (no Seguir) */
  {
    EspEvento fut = make_match("ev-fut", "soccer", "eng.fa", "FA Cup", "Bristol", "Cambridge", "", "", 0, time(NULL) + 7200, "BBC One HD");
    gs_event_open_origem(&fut, 0, 0, GS_ORIGEM_OUTRO, (GfxRect){48, 208, 1196, 496});
    frame_dt(16);
    GfxRect f0 = gs_evento_video_rect_atual();
    CHECK(focus == 2088 && fabsf(f0.x - 852.0f) < 0.5f && fabsf(f0.y - 188.0f) < 0.5f &&
          fabsf(f0.w - 1020.0f) < 0.5f && fabsf(f0.h - 416.0f) < 0.5f,
          "C-06 future collapsed rect is (852,188,1020,416) with focus=2088 (Lembrar-me)");
    focus = 2094; send_key(SDLK_RETURN);
    frame_dt(250);
    GfxRect fm = gs_evento_video_rect_atual();
    CHECK(fabsf((fm.x + fm.w) - 1872.0f) < 0.5f, "C-06 morph preserves fixed right edge x=1872");
    frame_dt(250);
    GfxRect f1 = gs_evento_video_rect_atual();
    CHECK(fabsf(f1.x - 912.0f) < 0.5f && fabsf(f1.y - 222.0f) < 0.5f &&
          fabsf(f1.w - 960.0f) < 0.5f && fabsf(f1.h - 540.0f) < 0.5f,
          "C-06 morph lands on Saddle (912,222,960,540)");
    send_key(SDLK_ESCAPE); frame_dt(500); send_key(SDLK_ESCAPE);
  }
  {
    EspEvento fin = make_match("ev-fin", "soccer", "eng.fa", "FA Cup", "Everton", "Sevilla", "2", "1", 2, time(NULL) - 7200, "TNT Sports");
    gs_event_open_origem(&fin, 0, 0, GS_ORIGEM_OUTRO, (GfxRect){48, 208, 1196, 496});
    frame_dt(16);
    CHECK(focus == 2094 && !has_focus_id(2089) && !has_focus_id(2088),
          "C-07 finished match focuses Detalhes (2094) and omits Seguir/Lembrar-me");
    send_key(SDLK_ESCAPE);
  }

  /* 9. C-08 Where to Watch (Codex P2): active check strictly decoupled from focus & pending!
   *    - player_open == 0 -> gs_watch_active_id == "" (no check mark)
   *    - enqueued tune -> pending only (NOT active, pref NOT saved yet)
   *    - enqueue fail or async video_falhou -> preserves prior active & focus, no pref change
   *    - real player confirmation -> marks check on confirmed channel, saves pref, closes C-08 */
  {
    EspEvento lv = make_match("ev-c08", "soccer", "eng.fa", "FA Cup", "Everton", "Sevilla", "1", "0", 1, time(NULL) - 1200, "BBC One HD");
    char prefCid[128] = "";
    test_player_open = 0; test_player_mini = 0; test_player_loading = 0;
    test_video_ready = 0; test_video_failed = 0; test_player_channel[0] = 0;
    gs_watch_abrir(&lv, (GfxRect){852.0f, 188.0f, 1020.0f, 416.0f});
    CHECK(!strcmp(screen, "esportes-onde-assistir") && gs_watch_n >= 2, "C-08 lists multiple channels");
    CHECK(gs_watch_active_id[0] == 0 && gs_watch_pending_id[0] == 0,
          "C-08 with player_open==0 paints NO active checkmark (active_id empty)");
    frame_dt(16);
    {
      GfxRect r0 = {0};
      CHECK(find_focus_rect(2040, &r0) && r0.x >= 68.0f && r0.x + r0.w <= 68.0f + 760.0f &&
            r0.y >= 160.0f && r0.y + r0.h <= 160.0f + 519.0f,
            "C-08 rows fit inside solid panel (68,160,760,519) left of preview");
    }

    /* Enqueue tune while player still loading: pending only, NOT active, pref NOT saved yet */
    test_tune_ok = 1;
    test_player_open = 1; test_player_loading = 1; test_video_ready = 0; test_video_failed = 0;
    focus = 2041;
    send_key(SDLK_RETURN);
    CHECK(!strcmp(screen, "esportes-onde-assistir") &&
          !strcmp(gs_watch_pending_id, gs_watch[1].id) &&
          gs_watch_active_id[0] == 0,
          "C-08 enqueued tune stays pending (NOT confirmed active before player confirms)");
    CHECK(!espcasar_resolver_canal_preferido(&lv, prefCid, sizeof prefCid, NULL, 0, NULL, 0) ||
          strcmp(prefCid, gs_watch[1].id) != 0,
          "C-08 pending tune does NOT prematurely persist preferred channel");

    /* Async failure while tuning from no active channel: clears pending, stays open, active still empty */
    test_player_loading = 0; test_video_failed = 1;
    frame_dt(16);
    CHECK(!strcmp(screen, "esportes-onde-assistir") &&
          gs_watch_pending_id[0] == 0 && gs_watch_active_id[0] == 0,
          "C-08 async tune failure clears pending and leaves active empty");

    /* Now confirm channel 0 is actively playing in player */
    test_video_failed = 0; test_video_ready = 1; test_player_open = 1; test_player_loading = 0;
    snprintf(test_player_channel, sizeof test_player_channel, "%s", gs_watch[0].id);
    frame_dt(16);
    CHECK(!strcmp(gs_watch_active_id, gs_watch[0].id),
          "C-08 reflects confirmed active channel from real playback");

    /* Failed enqueue on row 1 preserves prior active channel (row 0) & restores focus to 2040 */
    test_tune_ok = 0;
    focus = 2041;
    send_key(SDLK_RETURN);
    CHECK(!strcmp(screen, "esportes-onde-assistir") &&
          !strcmp(gs_watch_active_id, gs_watch[0].id) &&
          gs_watch_pending_id[0] == 0 && focus == 2040,
          "C-08 failed enqueue preserves active check and restores focus to previous channel");

    /* Async failure while switching from row 0 -> row 1 preserves prior active (row 0) & focus */
    test_tune_ok = 1;
    focus = 2041;
    send_key(SDLK_RETURN);
    CHECK(!strcmp(gs_watch_pending_id, gs_watch[1].id) && !strcmp(gs_watch_active_id, gs_watch[0].id),
          "C-08 switch request keeps previous active check until new channel confirms");
    test_video_failed = 1; test_video_ready = 0;
    frame_dt(16);
    CHECK(!strcmp(screen, "esportes-onde-assistir") &&
          gs_watch_pending_id[0] == 0 &&
          !strcmp(gs_watch_active_id, gs_watch[0].id) &&
          focus == 2040,
          "C-08 async switch failure preserves prior active channel and restores focus");

    /* Real player confirmation on row 1 marks check, persists preference, and closes C-08 */
    test_video_failed = 0; test_player_loading = 1; test_video_ready = 0;
    focus = 2041;
    send_key(SDLK_RETURN);
    CHECK(!strcmp(gs_watch_pending_id, gs_watch[1].id) && strcmp(gs_watch_active_id, gs_watch[1].id) != 0,
          "C-08 second tune request waits for real player confirmation");
    test_player_loading = 0; test_video_ready = 1;
    snprintf(test_player_channel, sizeof test_player_channel, "%s", gs_watch[1].id);
    frame_dt(16);
    CHECK(!strcmp(gs_watch_active_id, gs_watch[1].id) &&
          gs_watch_pending_id[0] == 0 &&
          strcmp(screen, "esportes-onde-assistir") != 0,
          "C-08 real player confirmation updates check mark and closes cleanly");
    CHECK(espcasar_resolver_canal_preferido(&lv, prefCid, sizeof prefCid, NULL, 0, NULL, 0) &&
          !strcmp(prefCid, gs_watch[1].id),
          "C-08 real player confirmation persists preferred channel");

    /* 9b. Codex R2 P2-2: retry after prior failure MUST NOT be discarded by stale video_falhou() */
    {
      EspEvento lv2 = make_match("ev-c08-retry", "soccer", "eng.fa", "FA Cup", "Aston Villa", "Newcastle", "2", "1", 1, time(NULL) - 600, "BBC One HD");
      char pref2[128] = "";
      test_tune_ok = 1;
      test_player_open = 1; test_player_mini = 0; test_player_loading = 0;
      test_video_ready = 0; test_video_failed = 0; test_player_channel[0] = 0;
      gs_watch_abrir(&lv2, (GfxRect){852.0f, 188.0f, 1020.0f, 416.0f});
      CHECK(gs_watch_n >= 2, "P2-2 setup: C-08 lists >= 2 channels");
      /* Confirm row 0 actively playing */
      test_video_ready = 1; test_video_failed = 0;
      snprintf(test_player_channel, sizeof test_player_channel, "%s", gs_watch[0].id);
      frame_dt(16);
      CHECK(!strcmp(gs_watch_active_id, gs_watch[0].id), "P2-2 setup: row 0 active");

      /* Case 1: Attempt 1 on row 1 fails -> with video_falhou()==1 STILL active, select row 1 (retry) and press OK */
      focus = 2041;
      send_key(SDLK_RETURN);
      test_video_ready = 0; test_video_failed = 1;
      frame_dt(16);
      CHECK(gs_watch_pending_id[0] == 0 && !strcmp(gs_watch_active_id, gs_watch[0].id),
            "P2-2 setup: attempt 1 failed with video_falhou()==1 still active");

      /* Select another channel (row 1) while video_falhou()==1 is STILL set from attempt 1 */
      focus = 2041;
      send_key(SDLK_RETURN);
      CHECK(!strcmp(screen, "esportes-onde-assistir") &&
            !strcmp(gs_watch_pending_id, gs_watch[1].id) &&
            gs_watch_pending_stale_fail == 1 &&
            !strcmp(gs_watch_active_id, gs_watch[0].id),
            "P2-2 case 1: retry with stale video_falhou()==1 preserves pending_id immediately after OK");
      CHECK(!espcasar_resolver_canal_preferido(&lv2, pref2, sizeof pref2, NULL, 0, NULL, 0) ||
            strcmp(pref2, gs_watch[1].id) != 0,
            "P2-2 case 1: preference NOT persisted before player confirms retry");

      /* Case 2: Player then confirms row 1 -> active updates, preference saved, C-08 closes */
      test_video_failed = 0; test_video_ready = 1; test_player_loading = 0;
      snprintf(test_player_channel, sizeof test_player_channel, "%s", gs_watch[1].id);
      frame_dt(16);
      CHECK(!strcmp(gs_watch_active_id, gs_watch[1].id) &&
            gs_watch_pending_id[0] == 0 &&
            gs_watch_pending_stale_fail == 0 &&
            strcmp(screen, "esportes-onde-assistir") != 0,
            "P2-2 case 2: player confirmation on retry activates channel and closes C-08");
      CHECK(espcasar_resolver_canal_preferido(&lv2, pref2, sizeof pref2, NULL, 0, NULL, 0) &&
            !strcmp(pref2, gs_watch[1].id),
            "P2-2 case 2: player confirmation on retry persists preference");

      /* Case 3: Retry after stale failure where player starts loading (falhou=0) then fails (falhou=1) */
      EspEvento lv3 = make_match("ev-c08-retry3", "soccer", "eng.fa", "FA Cup", "Fulham", "Brighton", "2", "2", 1, time(NULL) - 500, "BBC One HD");
      test_video_failed = 0; test_video_ready = 0; test_player_loading = 0; test_player_channel[0] = 0;
      gs_watch_abrir(&lv3, (GfxRect){852.0f, 188.0f, 1020.0f, 416.0f});
      test_video_ready = 1;
      snprintf(test_player_channel, sizeof test_player_channel, "%s", gs_watch[0].id);
      frame_dt(16);
      CHECK(!strcmp(gs_watch_active_id, gs_watch[0].id), "P2-2 case 3 setup: row 0 active");

      test_video_ready = 0; test_video_failed = 1; /* stale failure from prior attempt */
      focus = 2041;
      send_key(SDLK_RETURN);
      CHECK(!strcmp(gs_watch_pending_id, gs_watch[1].id) && gs_watch_pending_stale_fail == 1,
            "P2-2 case 3: retry starts with stale failure armed");
      test_video_failed = 0; test_player_loading = 1;
      frame_dt(16);
      CHECK(!strcmp(gs_watch_pending_id, gs_watch[1].id) && gs_watch_pending_stale_fail == 0,
            "P2-2 case 3: video_falhou()==0 clears stale_fail while keeping pending");
      test_player_loading = 0; test_video_failed = 1;
      frame_dt(16);
      CHECK(!strcmp(screen, "esportes-onde-assistir") &&
            gs_watch_pending_id[0] == 0 &&
            !strcmp(gs_watch_active_id, gs_watch[0].id) &&
            focus == 2040,
            "P2-2 case 3: subsequent real failure clears pending, preserves active & focus");
      CHECK(!espcasar_resolver_canal_preferido(&lv3, pref2, sizeof pref2, NULL, 0, NULL, 0) ||
            strcmp(pref2, gs_watch[1].id) != 0,
            "P2-2 case 3: failed retry does NOT persist preference");

      /* Case 4: Retry after failure on ch-a where stub immediately reports failure on ch-b */
      test_video_failed = 1; test_video_ready = 0; test_player_loading = 0;
      snprintf(test_player_channel, sizeof test_player_channel, "%s", gs_watch[0].id);
      focus = 2041;
      send_key(SDLK_RETURN);
      CHECK(!strcmp(gs_watch_pending_id, gs_watch[1].id) && gs_watch_pending_stale_fail == 1,
            "P2-2 case 4: retry from failed ch-a keeps pending ch-b while player still on ch-a");
      snprintf(test_player_channel, sizeof test_player_channel, "%s", gs_watch[1].id);
      frame_dt(16);
      CHECK(!strcmp(screen, "esportes-onde-assistir") &&
            gs_watch_pending_id[0] == 0 &&
            !strcmp(gs_watch_active_id, gs_watch[0].id) &&
            focus == 2040,
            "P2-2 case 4: immediate failure reported on new channel ch-b is detected");
      CHECK(!espcasar_resolver_canal_preferido(&lv3, pref2, sizeof pref2, NULL, 0, NULL, 0) ||
            strcmp(pref2, gs_watch[1].id) != 0,
            "P2-2 case 4: immediate failure on ch-b does NOT persist preference");
      send_key(SDLK_ESCAPE);
    }

    /* 9c. Codex R2 P2-3: gs_team_recent_form() NEVER fabricates V/E/D from standings */
    {
      char form[5];
      int savedGsN = gs_n;
      EspEvento savedGs[16];
      int savedCopy = savedGsN < 16 ? savedGsN : 16;
      memcpy(savedGs, gs_games, (size_t)savedCopy * sizeof(EspEvento));
      int savedNEv = nEventos;
      EspEvento *savedEv = eventos;

      /* Re-seed standings explicitly (10G / 8V / 1E / 1D) with ZERO finished events */
      nClassif = 1;
      classifEstado = 1;
      memset(classif, 0, sizeof classif);
      classif[0] = (EspClassif){ .id = "liv", .nome = "Liverpool", .pos = 1, .jogos = 10, .vitorias = 8, .empates = 1, .derrotas = 1, .saldo = 13, .pontos = 25 };

      /* Case 1: Standings has Liverpool 10G/8V/1E/1D, ZERO finished events -> must return 0 */
      gs_n = 0;
      eventos = NULL;
      nEventos = 0;
      CHECK(esportes_classificacao_n() == 1 && !strcmp(esportes_classificacao_item(0)->nome, "Liverpool") &&
            esportes_classificacao_item(0)->jogos == 10 && esportes_classificacao_item(0)->vitorias == 8,
            "P2-3 setup: standings fixture has Liverpool 10G/8V/1E/1D");
      memset(form, 0, sizeof form);
      int n0 = gs_team_recent_form("Liverpool", form);
      CHECK(n0 == 0, "P2-3 case 1: standings-only (0 finished events) returns 0 (no fabricated badges)");

      /* Case 2: 2 real finished events (added out of chronological order) + standings 10G -> exact 2 */
      time_t baseT = 1700000000;
      gs_games[0] = make_match("fin-2", "soccer", "eng.1", "Premier League", "Chelsea", "Liverpool", "2", "1", 2, baseT + 20000, "Sky Sports"); /* D */
      gs_games[1] = make_match("fin-1", "soccer", "eng.1", "Premier League", "Liverpool", "Arsenal", "3", "0", 2, baseT + 10000, "Sky Sports"); /* V */
      gs_games[2] = make_match("live-x", "soccer", "eng.1", "Premier League", "Liverpool", "Everton", "1", "0", 1, baseT + 30000, "Sky Sports"); /* live: ignored */
      gs_games[3] = make_match("fin-bad", "soccer", "eng.1", "Premier League", "Liverpool", "Leeds", "", "0", 2, baseT + 40000, "Sky Sports"); /* missing score: ignored */
      gs_n = 4;
      memset(form, 0, sizeof form);
      int n2 = gs_team_recent_form("Liverpool", form);
      CHECK(n2 == 2 && form[0] == 'V' && form[1] == 'D',
            "P2-3 case 2: 2 finished events + standings returns exact 2 chronological badges (VD)");

      /* Case 3: 7 real finished events (plus duplicate ID) -> exact 5 most recent chronologically */
      gs_games[0] = make_match("f1", "soccer", "eng.1", "Premier League", "Liverpool", "T1", "1", "0", 2, baseT + 1000, "Sky"); /* V (dropped) */
      gs_games[1] = make_match("f2", "soccer", "eng.1", "Premier League", "Liverpool", "T2", "0", "2", 2, baseT + 2000, "Sky"); /* D (dropped) */
      gs_games[2] = make_match("f5", "soccer", "eng.1", "Premier League", "T5", "Liverpool", "2", "2", 2, baseT + 5000, "Sky"); /* E (#3) */
      gs_games[3] = make_match("f3", "soccer", "eng.1", "Premier League", "Liverpool", "T3", "2", "1", 2, baseT + 3000, "Sky"); /* V (#1) */
      gs_games[4] = make_match("f7", "soccer", "eng.1", "Premier League", "T7", "Liverpool", "3", "1", 2, baseT + 7000, "Sky"); /* D (#5) */
      gs_games[5] = make_match("f4", "soccer", "eng.1", "Premier League", "T4", "Liverpool", "1", "0", 2, baseT + 4000, "Sky"); /* D (#2) */
      gs_games[6] = make_match("f6", "soccer", "eng.1", "Premier League", "Liverpool", "T6", "4", "0", 2, baseT + 6000, "Sky"); /* V (#4) */
      gs_games[7] = make_match("f6", "soccer", "eng.1", "Premier League", "Liverpool", "T6", "0", "4", 2, baseT + 9000, "Sky"); /* dup id: ignored */
      gs_n = 8;
      memset(form, 0, sizeof form);
      int n7 = gs_team_recent_form("Liverpool", form);
      CHECK(n7 == 5 && form[0] == 'V' && form[1] == 'D' && form[2] == 'E' && form[3] == 'V' && form[4] == 'D',
            "P2-3 case 3: 7 finished events returns exact 5 most recent chronologically (VDEVD)");

      /* Restore fixture state */
      memcpy(gs_games, savedGs, (size_t)savedCopy * sizeof(EspEvento));
      gs_n = savedGsN;
      eventos = savedEv;
      nEventos = savedNEv;
    }

    /* Reset player stubs for remaining tests */
    test_player_open = 0; test_player_mini = 0; test_player_loading = 0;
    test_video_ready = 0; test_video_failed = 0; test_player_channel[0] = 0;
  }

  /* 10. Reduced motion (immediate box snap + 120ms fade) & Solid mode (0 blur calls) */
  dados_gravar("ajustes.txt", "idioma 0\nidiomaAutoLocal 0\nperformanceAutoVersaoLocal 1\nanimacoes 1\nselected_theme 2\nescalaTextoLocal 2\nescalaTextoVersaoLocal 1\n");
  ajustes_dir(dir);
  ajustes_definir_vidro(0);
  CHECK(ajustes_animacoes_reduzidas() == 1 && ajustes_vidro() == 0, "Reduced motion + Solid mode enabled");

  test_vidro_calls = 0;
  gs_picker_abrir(2010, 0, 0);
  frame_dt(60); /* half of 120 ms */
  {
    GfxRect prRed = gs_picker_rect_atual();
    CHECK(fabsf(prRed.x - 48.0f) < 0.01f && fabsf(prRed.w - 940.0f) < 0.01f,
          "Reduced motion T6 snaps box immediately to (48,28,940,920)");
    CHECK(fabs(f05_ilha_forma_alfa(&gs_picker_ilha) - 0.5) < 0.05,
          "Reduced motion T6 fades shape/content linearly in 120 ms");
    CHECK(test_vidro_calls == 0, "Solid transparency uses 0 blur/vidro calls");
  }
  gs_picker_fechar();
  frame_dt(130);

  {
    EspEvento lv = make_match("ev-red", "soccer", "eng.fa", "FA Cup", "Everton", "Sevilla", "1", "0", 1, time(NULL) - 1200, "TNT Sports");
    gs_event_open_origem(&lv, 0, 0, GS_ORIGEM_OUTRO, (GfxRect){48, 208, 1196, 496});
    focus = 2094;
    send_key(SDLK_RETURN);
    GfxRect rRed = gs_evento_video_rect_atual();
    CHECK(fabsf(rRed.x - 912.0f) < 0.5f && fabsf(rRed.w - 960.0f) < 0.5f,
          "Reduced motion T1 snaps video rect immediately to Saddle (912,222,960,540)");
    frame_dt(60);
    CHECK(fabsf(gs_evento_detalhe_alfa_atual() - 0.5f) < 0.05f,
          "Reduced motion T1 fades details linearly over 120 ms");
    frame_dt(60);
    CHECK(gs_evento_detalhe_alfa_atual() > 0.99f, "Reduced motion T1 completes fade at 120 ms");
  }

  /* Cleanup allocations for leak-free ASan exit */
  gs_reset();
  free(catalogo); catalogo = NULL; nCatalogo = 0;
  free(eventos); eventos = NULL; nEventos = 0;
  for (int i = 0; i < 8; i++) { free(rowCache[i].eventos); rowCache[i].eventos = NULL; }
  free(canais); canais = NULL; nCanais = 0;
  free(cats); cats = NULL; nCats = 0;

  if (failures) {
    fprintf(stderr, "TOTAL FAILURES: %d\n", failures);
    return 1;
  }
  puts("ALL F05 1D ESPORTES & MATCH CENTER TESTS PASSED");
  return 0;
}
