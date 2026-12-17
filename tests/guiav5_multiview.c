/* MULTIVIEW — headless flow over the real guide + v5 UI (g5ui_update ->
 * mv_tick -> picker/caps/URL resolution). Only the platform boundaries are
 * fakes: the extra decoders (video_mv_*) and the Xtream account snapshot
 * (max_connections per account). No URL, user or password is printed. */
#include <SDL2/SDL.h>
static unsigned now_ms = 1000;
static Uint32 test_ticks(void) { return now_ms; }
#define SDL_GetTicks test_ticks
static int wave_a_nomes_limpos_, wave_a_transparente_ = 1;
__attribute__((weak)) int ajustes_guia_nomes_limpos(void) { return wave_a_nomes_limpos_; }
__attribute__((weak)) void ajustes_definir_guia_nomes_limpos(int v) { wave_a_nomes_limpos_ = v ? 1 : 0; }
__attribute__((weak)) int ajustes_guia_transparente(void) { return wave_a_transparente_; }
__attribute__((weak)) void ajustes_definir_guia_transparente(int v) { wave_a_transparente_ = v ? 1 : 0; }
#include "../src/guia.c"
#include "xtream.h"
#include "video.h"
static int fake_mv_max(void);
static int fake_mv_abrir(int slot, const char *url, const char *cab, ...);
static int fake_mv_estado(int slot);
static void fake_mv_parar(int slot);
static void fake_mv_parar_todos(void);
static void fake_mv_janela(int slot, int x, int y, int w, int h);
static int fake_conta(unsigned id, XtreamConta *c);
#define video_mv_max fake_mv_max
#define video_mv_abrir(...) fake_mv_abrir(__VA_ARGS__, "", 0)
#define video_mv_estado fake_mv_estado
#define video_mv_parar fake_mv_parar
#define video_mv_parar_todos fake_mv_parar_todos
#define video_mv_janela fake_mv_janela
#define xtream_fonte_conta fake_conta
#define xtream_conta(c) fake_conta(0, c)
#ifndef GUIAV5_UNDER_TEST
#define GUIAV5_UNDER_TEST "../src/guiav5ui.c"
#endif
#include GUIAV5_UNDER_TEST
#undef SDL_GetTicks
#include <assert.h>

/* --- fakes ---------------------------------------------------------------- */
static int opened[4], opens[4];
static char last_url[4][2100], last_cab[4][600];
static GfxRect decoder_rect[3];
static int decoder_limit = 2;
static int fake_mv_max(void) { return decoder_limit; }
static int fake_mv_abrir(int slot, const char *url, const char *cab, ...) {
  assert(slot >= 0 && slot < 3 && url && url[0]);
  if (slot >= decoder_limit) return -1;
  opened[slot] = 1; opens[slot]++;
  snprintf(last_url[slot], sizeof last_url[slot], "%s", url);
  snprintf(last_cab[slot], sizeof last_cab[slot], "%s", cab ? cab : "");
  return 0;
}
static int fake_mv_estado(int slot) { return slot >= 0 && slot < 4 && opened[slot] ? 2 : 0; }
static void fake_mv_parar(int slot) { if (slot >= 0 && slot < 4) opened[slot] = 0; }
static void fake_mv_parar_todos(void) { memset(opened, 0, sizeof opened); }
static void fake_mv_janela(int slot, int x, int y, int w, int h) {
  assert(slot >= 0 && slot < 3);
  decoder_rect[slot] = (GfxRect){x, y, w, h};
}
/* Account 0 ("xt"): 1 of 1 connection in use. Account 3 ("xta00000003"):
 * max 1. Everything else: no snapshot. */
static int acc3_used;
static int fake_conta(unsigned id, XtreamConta *c) {
  memset(c, 0, sizeof *c);
  if (id == 0) { c->valido = c->auth = 1; c->maxConexoes = 1; c->conexoes = 1; return 1; }
  if (id == 3) { c->valido = c->auth = 1; c->maxConexoes = 1; c->conexoes = acc3_used; return 1; }
  return 0;
}

/* --- guide fixture --------------------------------------------------------- */
#define M1 "m3u:m12345678:1"
#define M2 "m3u:m12345678:2"
#define X1 "xtream:@00000003:501"
#define X2 "xtream:@00000003:502"
static void canal(int f, const char *id, const char *nome, const char *url, const char *ua, const char *ref) {
  GCru c = {0};
  c.id = id; c.nome = nome; c.grupo = "News";
  c.logo = c.desc = c.epgId = c.tvgNome = "";
  c.url = url; c.ua = ua; c.ref = ref;
  sGrupoInfo(f, c.grupo, 1); sCanalAdd(f, &c); sLtvF[f].total++;
}
/* Also the periodic data refresh: the guide republishes the same lists. */
static void seed(void) {
  stagingZerar(); sTeto = 30000;
  int m = sFonteChave("m12345678", LTV_M3U, "Lista", "");
  canal(m, M1, "Canal M1", "http://m3u.invalid/1.m3u8", "", "");
  canal(m, M2, "Canal M2", "http://m3u.invalid/2.m3u8", "FixtureUA/2", "http://ref.invalid/");
  int x = sFonteChave("xta00000003", LTV_XTREAM, "Conta B", "");
  canal(x, X1, "Canal X1", "", "", "");
  canal(x, X2, "Canal X2", "", "", "");
  favLido = 1; adotarStaging(); estado = G_PRONTO;
}
static void tick(int n) { for (int i = 0; i < n; i++) { now_ms += 50; g5ui_update(); } }
static int pick_row(const char *id) {
  for (int i = 0; i < npicks; i++) if (!picks[i].header && !strcmp(picks[i].it.id, id)) return i;
  return -1;
}
/* The user picks `id` for `slot` in the real picker sheet. */
static int pick(int slot, const char *id) {
  mv_target = slot; g5ui_open("multiview-escolher");
  int r = pick_row(id); assert(r >= 0);
  int disabled = picks[r].disabled;
  if (!disabled) activate(900 + r); else pg_tras();
  return disabled;
}
/* What the app does with a main-slot request (app.c: tocarCanal). */
static int main_requests;
static void app_frame(void) {
  CatItem it;
  if (g5ui_multiview_channel(&it)) { main_requests++; player_marcar_canal(&it); }
}

/* Promotion refused by the account cap: a ready frame of the OLD main channel
 * must not confirm the NEW one. The previous slot survives until the refusal. */
static void mv_test_promocao_recusada(void) {
  CatItem pc = {0};
  snprintf(pc.imdb, sizeof pc.imdb, "%s", M1);
  snprintf(pc.tipo, sizeof pc.tipo, "channel");
  cat_definir(&pc, 1);
  VideoSimulacao vs = {0};
  vs.aceita = 1; vs.pronto = 1; vs.tocando = 1; vs.ativaAoTocar = 1; vs.duracao = 600.0;
  video_simular(&vs);
  player_abrir(0, "http://m3u.invalid/1.m3u8");
  player_marcar_canal(&pc);
  player_minimizar_para_guia(48, 128, 900, 506);
  assert(player_mini_no_guia_ativo() && video_pronto() && !strcmp(player_id_canal(), M1));

  g5ui_close(); g5ui_open("multiview-2");
  assert(!pick(0, M1));
  tick(1); app_frame(); tick(1);
  assert(!pick(1, X2));
  tick(1);

  acc3_used = 1;
  assert(mv_quick_audio_slot(1) && mv_main == 1 && mv_main_prev == 0);
  tick(1);
  assert(mv_main_prev == 0);
  assert(mvctl.slot[1].estado == G5_MV_ABRINDO);
  int before = main_requests;
  app_frame();
  assert(main_requests == before && !strcmp(screen, "multiview-limite"));
  tick(1);
  assert(mv_main == 0 && mv_main_prev == -1);

  pg_tras();
  acc3_used = 0;
  player_encerrar();
  video_simular(NULL);
  g5ui_close();
}

static void mv_t1c_key(SDL_Keycode k, int repeat) {
  SDL_Event e;
  memset(&e, 0, sizeof e);
  e.type = SDL_KEYDOWN;
  e.key.keysym.sym = k;
  e.key.repeat = (Uint8)(repeat ? 1 : 0);
  g5ui_event(&e);
  if (!repeat) {
    e.type = SDL_KEYUP;
    g5ui_event(&e);
  }
}

static void mv_t1c_test_fluxo05(void) {
  /* M-01..M-03: exact TV canvas (48, 128, 1824, 904, gap 24) 16:9 coordinates. */
  G5MvRect rs[4];
  assert(g5_mv_layout(2, 48.0f, MV_AREA_Y, 1824.0f, MV_AREA_H, 24.0f, rs) == 2);
  assert(fabsf(rs[0].x - 48.0f) < 0.01f && fabsf(rs[0].y - 252.0f) < 0.01f &&
         fabsf(rs[0].w - 900.0f) < 0.01f && fabsf(rs[0].h - 506.25f) < 0.01f);
  assert(fabsf(rs[1].x - 972.0f) < 0.01f && fabsf(rs[1].y - 252.0f) < 0.01f &&
         fabsf(rs[1].w - 900.0f) < 0.01f && fabsf(rs[1].h - 506.25f) < 0.01f);

  assert(g5_mv_layout(3, 48.0f, MV_AREA_Y, 1824.0f, MV_AREA_H, 24.0f, rs) == 3);
  assert(fabsf(rs[0].x - 48.0f) < 0.01f && fabsf(rs[0].y - 200.0f) < 0.01f &&
         fabsf(rs[0].w - 1200.0f) < 0.01f && fabsf(rs[0].h - 675.0f) < 0.01f);
  assert(fabsf(rs[1].x - 1272.0f) < 0.01f && fabsf(rs[1].y - 200.0f) < 0.01f &&
         fabsf(rs[1].w - 600.0f) < 0.01f && fabsf(rs[1].h - 337.5f) < 0.01f);
  assert(fabsf(rs[2].x - 1272.0f) < 0.01f && fabsf(rs[2].y - 600.0f) < 0.01f &&
         fabsf(rs[2].w - 600.0f) < 0.01f && fabsf(rs[2].h - 337.5f) < 0.01f);

  assert(g5_mv_layout(4, 48.0f, MV_AREA_Y, 1824.0f, MV_AREA_H, 24.0f, rs) == 4);
  assert(fabsf(rs[0].x - 164.0f) < 0.01f && fabsf(rs[0].y - 128.0f) < 0.01f &&
         fabsf(rs[0].w - 784.0f) < 0.01f && fabsf(rs[0].h - 441.0f) < 0.01f);
  assert(fabsf(rs[1].x - 972.0f) < 0.01f && fabsf(rs[1].y - 128.0f) < 0.01f);
  assert(fabsf(rs[2].x - 164.0f) < 0.01f && fabsf(rs[2].y - 591.0f) < 0.01f);
  assert(fabsf(rs[3].x - 972.0f) < 0.01f && fabsf(rs[3].y - 591.0f) < 0.01f);

  /* M-04: singular/plural hardware & source limit i18n copy (1 vs N). */
  char buf[160];
  mv_txt_decoders(1, buf, sizeof buf);
  assert(!strcmp(buf, i18n("Esta TV decodifica 1 canal por vez")));
  mv_txt_decoders(3, buf, sizeof buf);
  assert(strstr(buf, "3") && !strstr(buf, "canal(is)"));
  mv_txt_fonte_cap(1, buf, sizeof buf);
  assert(!strcmp(buf, i18n("Esta fonte permite 1 tela")));
  mv_txt_fonte_cap(2, buf, sizeof buf);
  assert(strstr(buf, "2") && !strstr(buf, "tela(s)"));

  /* T8: normal 320 ms B(p), mid-flight retarget without jump, reduced motion snap + 120 ms fade. */
  int prev_red = anim_politica_reduzida;
  anim_politica_reduzida = 0;
  decoder_limit = 2;
  g5ui_close();
  g5ui_open("multiview-2");
  mv_main = 0;
  assert(!pick(0, M1));
  assert(!pick(1, M2));
  tick(2); app_frame();
  assert(fabsf(mv_frame_rect[0].w - 900.0f) < 0.05f);

  /* Switch 2 -> 3 (T8): at dt=0 still 900, at dt=60 ms matches B(60/320) -> 1096.5658. */
  activate(801);
  assert(mode == 3 && !strcmp(screen, "multiview-3") && focus == 801);
  assert(fabsf(mv_frame_rect[0].w - 900.0f) < 0.05f);
  assert(mv_born[2] == now_ms);
  now_ms += 60;
  g5ui_update();
  assert(fabsf(mv_frame_rect[0].w - 1096.5658f) < 0.1f);
  {
    float mx, my, mw, mh;
    g5ui_multiview_rect(&mx, &my, &mw, &mh);
    assert(fabsf(mx - mv_frame_rect[mv_main].x) < 0.01f &&
           fabsf(mw - mv_frame_rect[mv_main].w) < 0.01f);
    assert(decoder_rect[0].x == (int)mv_frame_rect[1].x &&
           decoder_rect[0].w == (int)mv_frame_rect[1].w);
  }
  /* Mid-flight retarget 3 -> 4 at 60 ms: zero jump at retarget instant, settles at 784x441. */
  float w_mid = mv_frame_rect[0].w;
  activate(802);
  assert(mode == 4 && !strcmp(screen, "multiview-4"));
  assert(fabsf(mv_frame_rect[0].w - w_mid) < 0.05f);
  now_ms += 320;
  g5ui_update();
  assert(fabsf(mv_frame_rect[0].x - 164.0f) < 0.05f &&
         fabsf(mv_frame_rect[0].w - 784.0f) < 0.05f &&
         fabsf(mv_frame_rect[0].h - 441.0f) < 0.05f);

  /* Reduced motion: boxes snap immediately; new slot fade runs for F05_DUR_REDUZIDO_MS (120 ms). */
  anim_politica_reduzida = 1;
  activate(800);
  assert(mode == 2 && fabsf(mv_frame_rect[0].w - 900.0f) < 0.05f);
  activate(801);
  assert(mode == 3 && fabsf(mv_frame_rect[0].w - 1200.0f) < 0.05f);
  assert(mv_born[2] == now_ms);
  anim_politica_reduzida = prev_red;

  /* M-02 navigation tie-breaker (A -> B -> C -> A -> C -> B -> A -> B) & top bar guard. */
  focus = 0; nav = -1;
  mv_t1c_key(SDLK_RIGHT, 0); assert(focus == 1);
  mv_t1c_key(SDLK_DOWN, 0);  assert(focus == 2);
  mv_t1c_key(SDLK_LEFT, 0);  assert(focus == 0);
  mv_t1c_key(SDLK_RIGHT, 0); assert(focus == 2); /* remembers C */
  mv_t1c_key(SDLK_UP, 0);    assert(focus == 1);
  mv_t1c_key(SDLK_LEFT, 0);  assert(focus == 0);
  mv_t1c_key(SDLK_RIGHT, 0); assert(focus == 1); /* remembers B */
  mv_t1c_key(SDLK_UP, 0);    assert(focus == 805 && nav == -1);
  mv_t1c_key(SDLK_RIGHT, 0); assert(focus == 806 && nav == -1);
  mv_t1c_key(SDLK_UP, 0);    assert(focus == 806 && nav == -1); /* never enters legacy nav */

  /* Single audio enforcement via hotkey + key repeat blocked. */
  mv_main = 0; focus = 1;
  mv_t1c_key(SDLK_a, 1); /* repeat ignored */
  assert(mv_main == 0);
  mv_t1c_key(SDLK_a, 0);
  assert(mv_main == 1 && mv_main_prev == 0);
  mv_main = 0; tick(2); app_frame();

  /* Single HW plane (video_mv_max()==0): never opens extra decoder on 2nd box. */
  decoder_limit = 0;
  tick(2);
  assert(!opened[0] && mv_disp[1] == G5_MV_SEM_DECODER);
  decoder_limit = 2;
  tick(2);
  assert(opened[0] && mv_disp[1] == G5_MV_TOCANDO);

  /* M-05: source-limit replacement on empty slot replaces non-main slot of that source. */
  assert(!pick(1, X1));
  memset(&mv_items[2], 0, sizeof mv_items[2]); mv_fonte[2][0] = 0;
  tick(2);
  mv_target = 2; g5ui_open("multiview-escolher");
  {
    int r = pick_row(X2);
    assert(r >= 0 && picks[r].disabled && picks[r].cap == 1);
    activate(900 + r);
  }
  assert(!strcmp(screen, "multiview-3") && focus == 1);
  assert(!strcmp(mv_items[1].id, X2) && mv_items[2].id[0] == 0);

  /* M-05: Back from picker restores empty slot focus without filling it. */
  focus = 2; activate(2);
  assert(!strcmp(screen, "multiview-escolher") && mv_target == 2);
  mv_t1c_key(SDLK_ESCAPE, 0);
  assert(!strcmp(screen, "multiview-3") && focus == 2 && mv_items[2].id[0] == 0);

  /* M-06: Island T5 slot actions — non-main opens on 852, main opens on 854 (no 852). */
  mv_main = 0; focus = 1; activate(1);
  assert(!strcmp(screen, "multiview-slot") && focus == 852);
  mv_t1c_key(SDLK_DOWN, 0); assert(focus == 854);
  mv_t1c_key(SDLK_DOWN, 0); assert(focus == 850);
  mv_t1c_key(SDLK_UP, 0);   assert(focus == 854);
  mv_t1c_key(SDLK_UP, 0);   assert(focus == 852);
  activate(852); /* Tornar principal -> audio moves to slot 1, returns to multiview-3 focused on 1 */
  assert(!strcmp(screen, "multiview-3") && mv_main == 1 && focus == 1);
  activate(1);   /* Now main slot -> opens on 854 (Tela cheia), 852 omitted */
  assert(!strcmp(screen, "multiview-slot") && focus == 854);
  mv_t1c_key(SDLK_UP, 0); assert(focus == 854); /* cannot focus 852 */
  mv_t1c_key(SDLK_ESCAPE, 0);
  assert(!strcmp(screen, "multiview-3") && focus == 1);

  /* Shrink 4 -> 2 with focus on 4th slot (3) and audio on 3: clamps safely. */
  activate(802); now_ms += 350; g5ui_update();
  assert(mode == 4);
  mv_main = 3; focus = 3;
  activate(800); now_ms += 350; g5ui_update();
  assert(mode == 2 && mv_main < 2 && (focus == 800 || (focus >= 0 && focus < 2)));
  /* Remove main slot via M-06 (853) promotes remaining filled slot cleanly. */
  mv_main = 0; focus = 0; activate(0);
  assert(!strcmp(screen, "multiview-slot") && focus == 854);
  activate(853);
  assert(!strcmp(screen, "multiview-2") && mv_items[0].id[0] == 0 && mv_main == 1);

  /* Exit Multiview via Back stops all extra decoders cleanly. */
  mv_t1c_key(SDLK_ESCAPE, 0);
  assert(!opened[0] && !opened[1]);
}

int main(void) {
  assert(SDL_Init(SDL_INIT_TIMER) == 0);
  dados_iniciar(getenv("NUVIO_DADOS"));
  /* Added Xtream account 3 (fixture credentials, never printed). */
  assert(dados_gravar("livetv-contas-p1.txt", "next\t4\nselected\t0\naccount\t3\t1\t1\tConta B\n"));
  assert(dados_gravar("xtream-p1-s3.txt", "servidor\thttp://xt.invalid\nusuario\tfixture\nsenha\tfixture\n"));
  context();
  seed();
  assert(guia_m3u_canal(M2, last_url[3], sizeof last_url[3], NULL, 0, NULL, 0));
  { char ch[LTV_CHAVE]; assert(guia_fonte_do_canal(X1, ch, sizeof ch) && !strcmp(ch, "xta00000003")); }

  g5ui_open("multiview-3"); tick(1);
  /* P1-2: an M3U main channel is not gated by the full main Xtream account. */
  assert(!pick(0, M1));
  tick(2); app_frame();
  assert(main_requests == 1 && strcmp(screen, "multiview-limite"));
  assert(!strcmp(player_id_canal(), M1));

  /* P1-3: a guide M3U channel plays in a secondary slot with its headers. */
  assert(!pick(1, M2));
  tick(2);
  assert(opens[0] == 1 && !strcmp(last_url[0], "http://m3u.invalid/2.m3u8"));
  assert(!strcmp(last_cab[0], "User-Agent: FixtureUA/2\nReferer: http://ref.invalid/\n"));
  assert(mv_disp[1] == G5_MV_TOCANDO);

  /* P1-1: added account with max_connections 1: one slot only. */
  assert(!pick(2, X1));
  tick(2);
  assert(opens[1] == 1 && opened[1]);
  mv_target = 1; g5ui_open("multiview-escolher");
  { int r = pick_row(X2); assert(r >= 0 && picks[r].disabled && picks[r].cap == 1); }
  pg_tras();
  /* Even when forced into a slot, the decoder never opens past the cap. */
  mv_items[1] = mv_items[2]; snprintf(mv_items[1].id, sizeof mv_items[1].id, "%s", X2);
  snprintf(mv_fonte[1], sizeof mv_fonte[1], "%s", "xta00000003");
  tick(2);
  assert(mv_disp[1] == G5_MV_SEM_FONTE && !opened[0] && opens[0] == 1);
  /* Both account-3 slots stopped at the cap; freeing it reopens slot 2. */
  assert(mv_disp[2] == G5_MV_SEM_FONTE && !opened[1]);
  assert(!pick(1, M2)); tick(2);
  assert(opens[0] == 2 && opened[0] && opens[1] == 2 && opened[1]);

  /* Main gate replaces its own connection: X1 on air, account 3 at 1/1,
   * X2 as main is allowed; from an M3U on air it is not. */
  { CatItem on = {0}; snprintf(on.imdb, sizeof on.imdb, "%s", X1); snprintf(on.tipo, sizeof on.tipo, "channel");
    player_marcar_canal(&on); acc3_used = 1;
    G5Item keep = mv_items[0]; char keepf[24]; snprintf(keepf, sizeof keepf, "%s", mv_fonte[0]);
    mv_items[0] = mv_items[2]; snprintf(mv_items[0].id, sizeof mv_items[0].id, "%s", X2);
    snprintf(mv_fonte[0], sizeof mv_fonte[0], "%s", "xta00000003");
    CatItem it; mv_main_req = 1; assert(g5ui_multiview_channel(&it) && !strcmp(it.imdb, X2));
    snprintf(on.imdb, sizeof on.imdb, "%s", M1); player_marcar_canal(&on);
    mv_main_req = 1; assert(!g5ui_multiview_channel(&it) && !strcmp(screen, "multiview-limite"));
    pg_tras(); acc3_used = 0;
    mv_items[0] = keep; snprintf(mv_fonte[0], sizeof mv_fonte[0], "%s", keepf);
    player_marcar_canal(&(CatItem){.imdb = M1, .tipo = "channel"});
    tick(2); app_frame(); }

  /* P2: 120 s of the real update loop with a guide republish and an account
   * refresh every 30 s: no slot reopens, no main request. */
  int base[4]; memcpy(base, opens, sizeof base); int base_main = main_requests;
  for (unsigned t = 0; t <= 120000; t += 50) {
    if (t % 30000 == 0) { seed(); dirty = 1; acc3_used = !acc3_used; g5ui_changed(); }
    tick(1); app_frame();
  }
  for (int i = 0; i < 4; i++) assert(opens[i] == base[i]);
  assert(main_requests == base_main && opened[0] && opened[1]);
  assert(mv_disp[1] == G5_MV_TOCANDO && mv_disp[2] == G5_MV_TOCANDO);

  /* Promocao recusada pela conta: a prontidao do canal antigo nao confirma o novo. */
  mv_test_promocao_recusada();

  /* Fluxo 05 Trilha 1C: M-01..M-06, T8 normal/reduced, limits 1 vs N, single audio. */
  mv_t1c_test_fluxo05();

  puts("PASS: multiview per-account caps, source-scoped main gate, M3U slots with headers, 120 s no reopen, Fluxo 05 M-01..M-06 + T8");
  SDL_Quit();
  return 0;
}
