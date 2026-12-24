/* Fluxo 05 · Onda 1 · Trilha 1E (VOD Polish V-01..21 exc. V-05; VM1..15).
 * Suite deterministica (relogio controlado, sem X11/OpenGL, sem rede) cobrindo:
 *  - As 14 divergencias V-01..V-21 (exc. V-05) + V-13 pela prancha eVFHV
 *  - Decisoes A, B, C, D de ref/vod/README.md + ordem Suspense vs Continuar (V-10)
 *  - Movimentos VM1..VM11, VM13, VM15 (normal e reduzido 120 ms, 0 blur no Solido)
 *  - Casos 01..09 (incl. Caso 02 em 30/60/120 Hz e Caso 07 resposta tardia por geracao)
 *  - Restauracao por identidade estavel, categoria desaparecida e invalidacao assincrona
 *  - Preservacao das correcoes R3-R5 da PR #1101 (mesmo id, show=series, T0, V-16 R4, Kids) */

#include <SDL2/SDL.h>
#include <assert.h>
#include <math.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static Uint32 test_ticks_ms = 10000;
static Uint32 test_get_ticks(void) { return test_ticks_ms; }

static long long test_prog_clock_ms = 1700000000000LL;
static long long test_prog_clock(void) { return test_prog_clock_ms += 1000; }

/* --- Instrumentacao de desenho / ponteiro / blur / texto ------------------ */
#define MAX_REC_RECT 2048
#define MAX_REC_TXT  2048
#define MAX_REC_PTR  512
typedef struct { float x, y, w, h, raio; float r, g, b, a; } RecRect;
typedef struct { int id; float x, y, w, h; } RecPtr;

static RecRect rec_cor[MAX_REC_RECT];
static int rec_cor_n;
static RecRect rec_anel[MAX_REC_RECT];
static int rec_anel_n;
static char rec_txt[MAX_REC_TXT][160];
static int rec_txt_n;
static RecPtr rec_ptr[MAX_REC_PTR];
static int rec_ptr_n;
static int rec_blur_n;
static int test_borda_foco;

static void rec_reset(void) {
  rec_cor_n = 0; rec_anel_n = 0; rec_txt_n = 0; rec_ptr_n = 0; rec_blur_n = 0;
}
static int rec_has_txt(const char *needle) {
  for (int i = 0; i < rec_txt_n; i++)
    if (strstr(rec_txt[i], needle)) return 1;
  return 0;
}

static int wave_a_nomes_limpos_, wave_a_transparente_ = 1;
__attribute__((weak)) int ajustes_guia_nomes_limpos(void) { return wave_a_nomes_limpos_; }
__attribute__((weak)) void ajustes_definir_guia_nomes_limpos(int v) { wave_a_nomes_limpos_ = v ? 1 : 0; }
__attribute__((weak)) int ajustes_guia_transparente(void) { return wave_a_transparente_; }
__attribute__((weak)) void ajustes_definir_guia_transparente(int v) { wave_a_transparente_ = v ? 1 : 0; }

#include "../src/guia.c"
#include "tela21.h"
#include "badges.h"
#include "plrui.h"

static void mock_gfx_cor(GfxRect r, float raio, float cr, float cg, float cb, float ca) {
  if (rec_cor_n < MAX_REC_RECT)
    rec_cor[rec_cor_n++] = (RecRect){r.x, r.y, r.w, r.h, raio, cr, cg, cb, ca};
}
static void mock_gfx_anel(GfxRect r, float raio, float esp, float cr, float cg, float cb, float ca) {
  (void)esp;
  if (rec_anel_n < MAX_REC_RECT)
    rec_anel[rec_anel_n++] = (RecRect){r.x, r.y, r.w, r.h, raio, cr, cg, cb, ca};
}
static GLuint mock_gfx_desfocado(GLuint src, const char *chave) {
  (void)chave; rec_blur_n++; return src ? src : 77;
}
static GLuint mock_gfx_desfocado_tela(GLuint src, const char *chave, float raioPx) {
  (void)chave; (void)raioPx; rec_blur_n++; return src ? src : 78;
}
static GLuint mock_tex_obter_larg(const char *caminho, float largLayout) {
  (void)largLayout;
  return (caminho && caminho[0]) ? 42 : 0;
}
static float mock_tex_aspecto(const char *caminho) {
  return (caminho && strstr(caminho, "poster")) ? (2.0f / 3.0f) : (16.0f / 9.0f);
}
static void rec_add_txt(const char *s) {
  if (s && s[0] && rec_txt_n < MAX_REC_TXT)
    snprintf(rec_txt[rec_txt_n++], sizeof rec_txt[0], "%s", s);
}
static TxtLinha mock_txt_corta(TxtEstilo e, const char *s, int r, int g, int b, int a, float maxw) {
  (void)e; (void)r; (void)g; (void)b; (void)a;
  rec_add_txt(s);
  TxtLinha l = {0};
  int w = s ? (int)strlen(s) * 10 : 0;
  l.w = (float)w > maxw ? (int)maxw : w;
  l.h = 22;
  return l;
}
static float mock_txt_tracking(TxtEstilo e, const char *s, int r, int g, int b,
                               float x, float y, float alpha, float tracking) {
  (void)e; (void)r; (void)g; (void)b; (void)y; (void)alpha; (void)tracking;
  if (x >= 0) rec_add_txt(s);
  return s ? (float)strlen(s) * 10.0f : 0.0f;
}
static float mock_txt_bloco(TxtEstilo e, const char *s, int r, int g, int b,
                            float x, float y, float larg, float leading, float alpha, int maxLinhas) {
  (void)e; (void)r; (void)g; (void)b; (void)x; (void)y; (void)larg; (void)alpha; (void)maxLinhas;
  rec_add_txt(s);
  return leading > 0 ? leading : 24.0f;
}
static void mock_ponteiro_alvo(float x, float y, float w, float h,
                               PonteiroFn focar, PonteiroFn ativar, int a, int b) {
  (void)focar; (void)ativar; (void)b;
  if (rec_ptr_n < MAX_REC_PTR)
    rec_ptr[rec_ptr_n++] = (RecPtr){a, x, y, w, h};
}
static float mock_badge(float x, float y, const char *s, BadgeEstilo st, float a) {
  (void)x; (void)y; (void)st; (void)a; rec_add_txt(s); return 80.0f;
}
static int mock_borda_foco(void) { return test_borda_foco; }

/* Controle sincrono de worker Xtream para Caso 07 (resposta tardia). */
static pthread_mutex_t c7_mtx = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t c7_cv = PTHREAD_COND_INITIALIZER;
static int c7_hold_s2, c7_s2_in, c7_s2_release, c7_s1_calls, c7_s2_calls;

static char *mock_xtream(const char *server, const char *user, const char *password,
                         const char *req, int timeout, int *status) {
  (void)server; (void)user; (void)password; (void)timeout;
  *status = 200;
  if (req && strstr(req, "get_series_info")) {
    pthread_mutex_lock(&c7_mtx);
    int hold = c7_hold_s2;
    if (hold) {
      c7_hold_s2 = 0;
      c7_s2_in = 1;
      c7_s2_calls++;
      pthread_cond_broadcast(&c7_cv);
      while (!c7_s2_release) pthread_cond_wait(&c7_cv, &c7_mtx);
      pthread_mutex_unlock(&c7_mtx);
      return strdup(
        "{\"episodes\":{"
        "\"1\":[{\"id\":\"101\",\"episode_num\":\"1\",\"title\":\"S1 Ep1\",\"container_extension\":\"mkv\",\"info\":{\"duration_secs\":2400}}],"
        "\"2\":[{\"id\":\"201\",\"episode_num\":\"1\",\"title\":\"S2 Tardio\",\"container_extension\":\"mkv\",\"info\":{\"duration_secs\":2400}}]"
        "}}");
    }
    c7_s1_calls++;
    pthread_mutex_unlock(&c7_mtx);
    return strdup(
      "{\"episodes\":{"
      "\"1\":[{\"id\":\"101\",\"episode_num\":\"1\",\"title\":\"S1 Ep1\",\"container_extension\":\"mkv\",\"info\":{\"duration_secs\":2400}},"
      "{\"id\":\"102\",\"episode_num\":\"2\",\"title\":\"S1 Ep2\",\"container_extension\":\"mkv\",\"info\":{\"duration_secs\":2400}}],"
      "\"2\":[{\"id\":\"201\",\"episode_num\":\"1\",\"title\":\"S2 Ep1\",\"container_extension\":\"mkv\",\"info\":{\"duration_secs\":2400}}]"
      "}}");
  }
  return strdup("[]");
}

#define SDL_GetTicks test_get_ticks
#define badge_desenhar mock_badge
#define txt_linha_corta_bruta mock_txt_corta
#define txt_linha_bruta(e,s,r,g,b,a) mock_txt_corta(e,s,r,g,b,a,1920)
#define txt_tracking mock_txt_tracking
#define txt_bloco_bruto mock_txt_bloco
#define txt_desenhar(l,x,y) ((void)(l),(void)(x),(void)(y))
#define txt_desenhar_alpha(l,x,y,a) ((void)(l),(void)(x),(void)(y),(void)(a))
#define gfx_cor mock_gfx_cor
#define gfx_anel mock_gfx_anel
#define gfx_desfocado mock_gfx_desfocado
#define gfx_desfocado_tela mock_gfx_desfocado_tela
#define gfx_rect(...) ((void)0)
#define gfx_degrade(...) ((void)0)
#define gfx_sombra_caixa(...) ((void)0)
#define gfx_arte_cover(...) ((void)0)
#define gfx_furo_raio(...) ((void)0)
#define gfx_icone(...) ((void)0)
#define gfx_girar(...) ((void)0)
#define gfx_sem_girar() ((void)0)
#define gfx_transformar(...) ((void)0)
#define gfx_sem_transformar() ((void)0)
#define gfx_recorte_dentro(...) ((GfxRecorteAnt){0})
#define gfx_recorte_voltar(...) ((void)0)
#define gfx_vidro(...) ((void)0)
#define tex_obter_larg mock_tex_obter_larg
#define tex_aspecto mock_tex_aspecto
#define ponteiro_alvo mock_ponteiro_alvo
#define t21_ilha(...) ((void)0)
#define t21_ilha_folha(...) ((void)0)
#define plrui_botao_repouso(...) ((void)0)
#define plrui_pilula_foco(...) ((void)0)
#define plrui_linha_foco(...) ((void)0)
#define plrui_kicker(...) ((void)0)
#define ajustes_ui_interruptor(...) ((void)0)
#define ajustes_borda_foco mock_borda_foco
#define xtream_consultar mock_xtream
#include "../src/guiav5ui.c"
#undef SDL_GetTicks
#undef xtream_consultar
#undef ajustes_borda_foco

static int passed, failed;
#define CHECK(cond, msg) do { \
  if (cond) { passed++; } \
  else { failed++; fprintf(stderr, "FAIL [%s:%d]: %s\n", __FILE__, __LINE__, msg); } \
} while (0)

static int rec_has_ptr(int id) {
  for (int i = 0; i < num_focus; i++)
    if (next_focus[i] == id) return 1;
  return 0;
}
static int rec_ptr_rect(int id, RecPtr *out) {
  for (int i = 0; i < num_focus; i++)
    if (next_focus[i] == id) {
      if (out) *out = (RecPtr){id, focus_rect[i].x, focus_rect[i].y, focus_rect[i].w, focus_rect[i].h};
      return 1;
    }
  return 0;
}
static void send_key(SDL_Keycode k) {
  SDL_Event e = {0};
  e.type = SDL_KEYDOWN;
  e.key.keysym.sym = k;
  g5ui_event(&e);
  e.type = SDL_KEYUP;
  g5ui_event(&e);
}
static void draw_step(Uint32 dt_ms) {
  test_ticks_ms += dt_ms;
  rec_reset();
  g5ui_draw();
}
static void draw_advance(Uint32 total_ms, Uint32 chunk_ms) {
  while (total_ms > 0) {
    Uint32 s = total_ms > chunk_ms ? chunk_ms : total_ms;
    draw_step(s);
    total_ms -= s;
  }
}
static void reset_vod_fixture(void) {
  leave_episodes();
  episodes_mode = 0;
  free(series_catalog); series_catalog = NULL; series_count = 0;
  clear_catalog();
  prog_esquecer_tudo();
  prog_invalidar();
  rules.kids = 0; rules.hide_adult = 1; rules.hide_locked = 0; rules.ask_unrated = 0; rules.max_age = 18;
  ajustes_definir_vidro(1);
  anim_politica_reduzida = 0;
  test_borda_foco = 0;
  vod_failed = 0; vod_lazy = 0; source_loaded = 1;
  query[0] = 0; catalog_group[0] = 0; vod_sidebar = 0; gv_side = 0; gv_side_open = 0;
  v21_cw_menu.ativo = 0; v21_origem_guia = 0; v21_origem_set = 0;
  v21_recomecar_pendente = 0; v21_recomecar_agora = 0; v21_recomecar_chave[0] = 0;
  v21_vm5.ativo = 0; v21_vm5.baixo_pend = 0;
  v21_cena_reset(); v21_esq_zerar();
  pg_n = 0; gv_saida[0] = 0;

  inventory = calloc(18, sizeof *inventory);
  assert(inventory);
  count = 18; total = 18;
  draft.type = 0; draft.movies = 1; draft.series = 1; draft.live = 1;
  snprintf(draft.name, sizeof draft.name, "Minha IPTV Real");
  const char *cats[3] = {"FILMES: Suspense", "FILMES: Drama", "SERIES: Suspense"};
  const char *names[6] = {"O Poço", "Corredor 9", "Rua sem Saída", "Inverno Longo", "Porto Frio", "Órbita"};
  for (int i = 0; i < 18; i++) {
    G5Item *it = &inventory[i];
    it->kind = i < 12 ? G5_MOVIE : G5_SERIES;
    it->age = 10;
    it->duration = 108;
    snprintf(it->id, sizeof it->id, "%d", 100 + i);
    snprintf(it->source, sizeof it->source, "xtream");
    snprintf(it->group, sizeof it->group, "%s", cats[i / 6]);
    snprintf(it->name, sizeof it->name, "%s%s", names[i % 6], i >= 12 ? " S" : "");
    snprintf(it->poster, sizeof it->poster, "poster_%d.jpg", i);
    snprintf(it->backdrop, sizeof it->backdrop, "backdrop_%d.jpg", i);
    snprintf(it->year, sizeof it->year, "2024");
    snprintf(it->rating, sizeof it->rating, "8.4");
    snprintf(it->genre, sizeof it->genre, "Suspense");
    snprintf(it->plot, sizeof it->plot, "Sinopse de teste para o titulo %d.", i);
    snprintf(it->ext, sizeof it->ext, "mkv");
  }
  /* Adult category item + restricted item for V-03/V-11/V-05/V-10b tests */
  inventory[5].age = 18;
  inventory[5].adult = 1;
  build_groups();
  vod_rebuild();
  vod_filter();
}

static void setup_guide_channels(int n) {
  stagingZerar(); sTeto = 30000;
  int f = sFonte(LTV_M3U, "src1", "Fonte IPTV Real", "");
  for (int i = 0; i < n; i++) {
    GCru c = {0};
    char id[16], nm[32];
    snprintf(id, sizeof id, "ch-%d", i);
    snprintf(nm, sizeof nm, "Canal %d", i);
    c.id = id; c.nome = nm; c.grupo = "Noticias";
    c.logo = c.desc = c.epgId = c.tvgNome = c.url = c.ua = c.ref = "";
    sGrupoInfo(f, c.grupo, 1); sCanalAdd(f, &c); sLtvF[f].total++;
  }
  favLido = 1; adotarStaging(); estado = G_PRONTO; aberta = 1;
  gv_snap_force = 1; gv_snapshot();
}

/* 1. V-01 / V-01S + Decisao D + Acessibilidade + Hitbox com legenda */
static void test_v01_and_decision_d(void) {
  reset_vod_fixture();
  go("vod-filmes");
  focus = VOD_ITEM + 2;
  draw_step(16);
  for (int i = 0; i < 12; i++) draw_step(16);

  CHECK(V21_HEROI_Y == 138.0f && V21_HORIZ_Y == 461.0f && V21_HORIZ_H == 56.0f,
        "V-01 geometria heroi y138 e barra y461 h56");
  CHECK(V21_CARTAO_W == 214.0f && V21_CARTAO_H == 321.0f && V21_PASSO == 242.0f,
        "V-01 geometria cartao 214x321 -> 234x351 passo 242");

  /* Sem gfx_anel em poster por padrao (ajustes_borda_foco() == 0). */
  int poster_anel = 0;
  for (int i = 0; i < rec_anel_n; i++)
    if (rec_anel[i].y >= V21_FILA_Y - 5 && rec_anel[i].h >= 300.0f) poster_anel++;
  CHECK(poster_anel == 0, "V-01 zero gfx_anel em poster sem acessibilidade");

  /* Com acessibilidade ligada, anel aparece no poster focado. */
  test_borda_foco = 1;
  draw_step(16);
  poster_anel = 0;
  for (int i = 0; i < rec_anel_n; i++)
    if (rec_anel[i].y >= V21_FILA_Y - 5 && rec_anel[i].h >= 300.0f) poster_anel++;
  CHECK(poster_anel >= 1, "V-01 gfx_anel ativo somente quando ajustes_borda_foco()=1");
  test_borda_foco = 0;

  /* Pilula clara h40 r12 6px abaixo da arte (y = 534 + 351 + 6 = 891) + hitbox inclui legenda (+46). */
  draw_step(16);
  int saw_pill = 0;
  for (int i = 0; i < rec_cor_n; i++)
    if (fabsf(rec_cor[i].h - 40.0f) < 0.5f && fabsf(rec_cor[i].y - (V21_FILA_Y + V21_MOLDURA_H + 6.0f)) < 2.0f)
      saw_pill = 1;
  CHECK(saw_pill, "V-01 legenda focada em superficie clara h40 6px abaixo da arte");
  RecPtr pr = {0};
  CHECK(rec_ptr_rect(VOD_ITEM + 2, &pr) && pr.h >= V21_MOLDURA_H + 45.0f,
        "V-01 hitbox do cartao inclui legenda inteira");

  /* Decisao D: ← em 811 abre lateral; 811/812 desliza com k=25/s sem empilhar pg_pilha. */
  send_key(SDLK_UP); CHECK(focus == 811, "V-01 ↑ da 1a fileira vai a 811");
  send_key(SDLK_LEFT); CHECK(vod_sidebar && focus == 800, "Decisao D: ← em 811 abre lateral");
  send_key(SDLK_RIGHT); CHECK(!vod_sidebar && focus == VOD_ITEM + 2, "Lateral → restaura cartao original");
  float seg_x0 = v21_seg.x;
  int pg_before = pg_n;
  send_key(SDLK_UP); send_key(SDLK_RIGHT);
  CHECK(focus == 812 && !strcmp(screen, "vod-filmes"), "Decisao D: → em 811 move foco a 812 sem trocar tipo");
  draw_step(16);
  CHECK(fabsf(v21_seg.x - seg_x0) < 0.5f, "Decisao D: indicador permanece no tipo aplicado ate OK");
  send_key(SDLK_RETURN);
  CHECK(!strcmp(screen, "vod-series") && focus == 812 && pg_n == pg_before,
        "Decisao D: OK em 812 aplica Series, mantem foco e nao empilha pg_pilha");
  draw_step(40);
  CHECK(v21_seg.x > seg_x0 + 10.0f, "Decisao D: indicador desliza em direcao a Series com k=25/s");
  /* Reduzido: indicador vai direto ao destino no 1o quadro. */
  anim_politica_reduzida = 1;
  send_key(SDLK_LEFT); send_key(SDLK_RETURN);
  draw_step(16);
  CHECK(!strcmp(screen, "vod-filmes") && fabsf(v21_seg.x - seg_x0) < 1.0f,
        "Decisao D reduzido: indicador salta direto ao destino");
  anim_politica_reduzida = 0;
}

/* 2. Decisao A + Decisao C + VM5 (Caso 01 & Caso 02 em 30/60/120 Hz + reduzido) */
static void test_vm5_and_decision_a_c(void) {
  reset_vod_fixture();
  setup_guide_channels(4);

  /* Caso 01: Grade -> Cartoes -> Esportes -> Filmes e series sem OK. */
  g5ui_open("grade");
  draw_step(16);
  gv_zone = 5; focus = 1100;
  send_key(SDLK_RIGHT); CHECK(focus == 1101 && !strcmp(screen, "grade"), "Caso 01: candidato Cartoes sem confirmar");
  send_key(SDLK_RIGHT); CHECK(focus == 1102 && !strcmp(screen, "grade"), "Caso 01: candidato Esportes sem confirmar");
  send_key(SDLK_RIGHT); CHECK(focus == 1103 && !strcmp(screen, "grade"), "Caso 01: candidato Filmes e series sem confirmar");

  /* Caso 02 (30/60/120 Hz): OK no VOD, ↓ aos 60 ms, OK aos 100 ms -> 0 filmes abertos, 1 entrada apos alfa > 0.5. */
  const Uint32 steps[3] = {33, 17, 8}; /* ~30 Hz, ~60 Hz, ~120 Hz */
  for (int m = 0; m < 3; m++) {
    g5ui_open("grade"); draw_advance(320, 20); v21_vm5.ativo = 0;
    gv_zone = 5; focus = 1103;
    playing = 0;
    send_key(SDLK_RETURN);
    draw_step(0); /* t = 0 ms: inicia VM5 e garante foco no topo (nav=3) */
    CHECK(!strcmp(screen, "vod-filmes") && nav == 3, "VM5: entrar em VOD mantem foco no topo (nav=3)");
    Uint32 t_start = test_ticks_ms;
    draw_advance(60, 20); /* t = 60 ms: alfa = 0 */
    send_key(SDLK_DOWN);
    CHECK(nav == 3 && v21_vm5.baixo_pend == 1, "Caso 02: ↓ aos 60 ms fica pendente (nav=3)");
    draw_advance(40, 20); /* t = 100 ms */
    send_key(SDLK_RETURN);
    CHECK(!strcmp(screen, "vod-filmes") && !playing && nav == 3 && v21_vm5.baixo_pend == 1,
          "Caso 02: OK aos 100 ms no VOD nao abre filme nem perde ↓ pendente");
    /* Exact 200 ms: alfa == 0.5 -> ESTRITAMENTE > 0.5 ainda segura! */
    test_ticks_ms = t_start + 200;
    rec_reset(); g5ui_draw();
    CHECK(nav == 3 && v21_vm5.baixo_pend == 1, "Decisao C: em t=200 ms (alfa=0.5) ainda segura ↓");
    /* Primeiro quadro > 200 ms conforme taxa (30/60/120 Hz). */
    draw_step(steps[m]);
    CHECK(nav < 0 && focus == VOD_ITEM && !playing && !v21_vm5.baixo_pend,
          "Caso 02 (30/60/120 Hz): 1 entrada na 1a fileira no 1o quadro > 200 ms, 0 filmes abertos");
  }

  /* Cancelamento de ↓ pendente ao trocar candidato com ←/→. */
  g5ui_open("grade"); draw_advance(320, 20); v21_vm5.ativo = 0;
  gv_zone = 5; focus = 1103; send_key(SDLK_RETURN); draw_step(0);
  draw_advance(60, 20); send_key(SDLK_DOWN);
  CHECK(v21_vm5.baixo_pend == 1, "VM5: ↓ pendente armado");
  send_key(SDLK_LEFT);
  CHECK(nav == 2 && v21_vm5.baixo_pend == 0, "VM5: ← cancela ↓ pendente e destaca candidato Esportes");

  /* VM5 Reduzido: 60 ms == 0.5 ainda segura, 61 ms aceita; duracao total 120 ms. */
  anim_politica_reduzida = 1;
  g5ui_open("grade"); draw_advance(200, 20); v21_vm5.ativo = 0;
  gv_zone = 5; focus = 1103; send_key(SDLK_RETURN); draw_step(0);
  Uint32 tr = test_ticks_ms;
  draw_advance(60, 20); send_key(SDLK_DOWN);
  CHECK(nav == 3 && v21_vm5.baixo_pend == 1, "VM5 reduzido: 60 ms (alfa=0.5) ainda segura");
  test_ticks_ms = tr + 61; rec_reset(); g5ui_draw();
  CHECK(nav < 0 && focus == VOD_ITEM, "VM5 reduzido: 61 ms (alfa>0.5) entra no 1o cartao");
  anim_politica_reduzida = 0;

  /* Decisao A (origem Grade -> Back no topo volta a Grade via VM5). */
  g5ui_open("grade"); draw_advance(320, 20); v21_vm5.ativo = 0;
  gv_zone = 5; focus = 1103; send_key(SDLK_RETURN); draw_step(0);
  CHECK(v21_origem_set == 1 && v21_origem_guia == 1, "Decisao A: origem Grade registrada");
  /* Troca interna Filmes -> Series nao pode sobrescrever origem! */
  draw_advance(300, 25); send_key(SDLK_DOWN); send_key(SDLK_UP); send_key(SDLK_RIGHT); send_key(SDLK_RETURN);
  CHECK(!strcmp(screen, "vod-series") && v21_origem_guia == 1, "Decisao A: origem preservada em Filmes->Series");
  send_key(SDLK_ESCAPE); CHECK(nav == 3, "Back na capsula sobe ao topo (nav=3)");
  send_key(SDLK_ESCAPE);
  CHECK(!strcmp(screen, "grade"), "Decisao A: Back no topo vindo da Grade volta a Grade");

  /* Decisao A (entrada direta -> Back no topo fecha o Guia). */
  g5ui_close(); v21_origem_set = 0; v21_origem_guia = 0; gv_saida[0] = 0;
  g5ui_open("vod-filmes"); draw_step(16);
  CHECK(v21_origem_set == 1 && v21_origem_guia == 0, "Decisao A: entrada direta registrada");
  send_key(SDLK_ESCAPE); CHECK(nav == 3, "Entrada direta: 1o Back sobe ao topo");
  send_key(SDLK_ESCAPE); CHECK(screen[0] == 0, "Decisao A: Back no topo em entrada direta sai do Guia");
}

/* 3. V-03 / V-11 + VM4 (0 blur no Solido, 0 hitboxes na saida, Kids sem Fontes/adultos) */
static void test_v03_v11_vm4_and_solid(void) {
  reset_vod_fixture();
  go("vod-filmes"); focus = VOD_ITEM;
  draw_step(16);
  /* Abre lateral (← no 1o cartao) em modo Vidro -> blur > 0. */
  send_key(SDLK_LEFT);
  CHECK(vod_sidebar && focus == 800, "VM4: ← no 1o cartao abre lateral");
  draw_step(100);
  float s_100 = gv_side;
  CHECK(s_100 > 0.4f && s_100 < 0.99f, "VM4: progresso aos 100 ms coerente com expo 280 ms");
  CHECK(rec_blur_n > 0, "V-03 Vidro: cena desfoca com lateral aberta");
  CHECK(rec_has_ptr(800) && rec_has_ptr(806), "V-03 adulto: lateral registra alvos 800 e 806");

  /* Caso 05: Back aos 100 ms reverte sem salto, 0 hitboxes da lateral no 1o quadro da saida! */
  send_key(SDLK_ESCAPE);
  CHECK(!vod_sidebar && focus == VOD_ITEM, "Caso 05: Back fecha lateral e restaura cartao original");
  draw_step(16);
  CHECK(gv_side < s_100 && gv_side > 0.0f, "Caso 05: painel reverte da posicao atual sem salto");
  CHECK(!rec_has_ptr(800) && !rec_has_ptr(801) && !rec_has_ptr(805) && !rec_has_ptr(806),
        "V-03: 0 hitboxes da lateral ja no 1o quadro da saida");

  /* Modo Solido (transparencia reduzida): ZERO blur em catalogo, lateral, V-19 e V-21! */
  ajustes_definir_vidro(0);
  send_key(SDLK_LEFT); /* reabre lateral */
  for (int i = 0; i < 10; i++) draw_step(32);
  CHECK(rec_blur_n == 0, "V-03/V-11 Solido: 0 blur com lateral aberta");
  inventory[0].backdrop[0] = 0; /* forca fallback de poster */
  send_key(SDLK_RIGHT);
  for (int i = 0; i < 30; i++) draw_step(50);
  CHECK(rec_blur_n == 0, "V-01S Solido: 0 blur no fallback de poster");
  /* V-19 Solido */
  g5ui_fontes_vod(&inventory[0], NULL);
  rec_reset(); test_ticks_ms += 200; v21_fontes_fundo();
  CHECK(rec_blur_n == 0, "V-19S Solido: 0 blur na Folha Fontes");
  { SDL_Event esc = {0}; esc.type = SDL_KEYDOWN; esc.key.keysym.sym = SDLK_ESCAPE; stream_folha_evento(&esc); }
  stream_folha_vod(0, "");
  /* V-21 Solido */
  rules.kids = 1; go("vod-kids"); draw_step(16);
  CHECK(rec_blur_n == 0, "V-21S Solido: 0 blur na Biblioteca Kids");

  /* Caso 09 / V-11 Kids: sem Fontes (803), sem Adicionar fonte (806/816), bloqueado no ponteiro e teclado. */
  ajustes_definir_vidro(1);
  go("vod-filmes");
  vod_sidebar = 1; focus = 800; draw_step(16);
  CHECK(!rec_has_ptr(803) && !rec_has_ptr(806), "V-11 Kids: 803 e 806 ausentes do ponteiro");
  v21_activate(803); CHECK(!strcmp(screen, "vod-filmes"), "V-11 Kids: ativar 803 bloqueado");
  v21_activate(806); CHECK(!strcmp(screen, "vod-filmes"), "V-11 Kids: ativar 806 bloqueado");
  v21_activate(V21_ID_ADD_FONTE); CHECK(!strcmp(screen, "vod-filmes"), "V-11 Kids: ativar 816 bloqueado");

  /* VM4 Reduzido: geometria no quadro e fade em 120 ms. */
  rules.kids = 0; vod_sidebar = 0; gv_side = 0; v21_lado_a = 0;
  anim_politica_reduzida = 1;
  vod_sidebar = 1;
  v21_lado_passo(0.06f);
  CHECK(gv_side == 1.0f && fabsf(v21_lado_a - 0.5f) < 0.02f, "VM4 reduzido: geometria no quadro, fade 120 ms");
  v21_lado_passo(0.06f);
  CHECK(fabsf(v21_lado_a - 1.0f) < 0.02f, "VM4 reduzido: fade completo em 120 ms");
  anim_politica_reduzida = 0;
}

/* 4. VM1 (Caso 03), VM2 (scroll w=11.5), VM3 (Caso 04, max 1 crossfade, Back cancela) */
static void test_vm1_vm2_vm3(void) {
  reset_vod_fixture();
  go("vod-filmes"); focus = VOD_ITEM + 1;
  draw_step(16);
  /* Caso 03: Corredor 9 (idx 1) -> Rua sem Saida (idx 2), OK aos 40 ms abre foco logico. */
  send_key(SDLK_RIGHT);
  CHECK(focus == VOD_ITEM + 2, "Caso 03: foco logico imediato em Rua sem Saida");
  draw_step(40);
  float f40 = 0;
  for (int i = 0; i < 64; i++) if (vod_focus_ids[i] == VOD_ITEM + 2) f40 = vod_focus[i];
  CHECK(fabsf(f40 - (float)f05_vm1_foco(40.0)) < 0.03f, "VM1: mola foco aos 40 ms segue f05_vm1_foco (~0.632)");
  send_key(SDLK_RETURN);
  CHECK(!strcmp(screen, "vod-titulo") && !strcmp(inventory[selected].name, "Rua sem Saída"),
        "Caso 03: OK aos 40 ms abre Rua sem Saida (foco logico)");

  /* VM2: mola de rolagem w=11.5 rad/s bate f05_vm2_scroll e zera velocidade na inversao. */
  float v = 0, y = 0, alvo = 435.0f;
  for (int i = 0; i < 146; i++) y = anim_mola2(&v, y, alvo, 0.001f, (float)F05_W_SCROLL);
  CHECK(fabsf(y / alvo - (float)f05_vm2_scroll(146.0)) < 0.01f, "VM2: 146 ms bate f05_vm2_scroll (~50%)");
  float v_fwd = v; CHECK(v_fwd > 0.0f, "VM2: velocidade positiva em avanco");
  /* Inverte alvo para 0: velocidade deve zerar antes de recuar (sem overshoot). */
  float y_rev = anim_mola2(&v, y, 0.0f, 0.016f, (float)F05_W_SCROLL);
  CHECK(y_rev < y && v < 0.0f, "VM2: inversao zera velocidade anterior e recua suavemente");

  /* Caso 04 / VM3: 3 titulos em < 300 ms -> 0 trocas intermediarias; max 1 crossfade; Back cancela. */
  go("vod-filmes"); focus = VOD_ITEM + 0; draw_step(16);
  char initial_cam[480]; snprintf(initial_cam, sizeof initial_cam, "%s", v21_cam[v21_ncam - 1].path);
  send_key(SDLK_RIGHT); draw_step(80);
  send_key(SDLK_RIGHT); draw_step(80);
  send_key(SDLK_RIGHT); draw_step(80);
  CHECK(!strcmp(v21_cam[v21_ncam - 1].path, initial_cam),
        "Caso 04: 3 titulos em < 300 ms sem troca intermediaria de fundo");
  /* Back durante espera cancela troca pendente! */
  send_key(SDLK_ESCAPE);
  CHECK(v21_cena_espera_canc == 1, "VM3: Back durante espera marca cancelamento");
  draw_step(400);
  CHECK(!strcmp(v21_cam[v21_ncam - 1].path, initial_cam),
        "VM3: troca pendente cancelada apos Back");
  /* Novo foco parado >= 300 ms dispara exatamente 1 crossfade linear 200 ms. */
  send_key(SDLK_DOWN); send_key(SDLK_RIGHT);
  draw_step(16); draw_step(300);
  CHECK(v21_cena_fechou == 1 && v21_ncam == 2, "VM3: crossfade inicia aos 300 ms e fecha para max 1 por foco");
  draw_advance(100, 20);
  CHECK(fabsf(v21_cam[v21_ncam - 1].a - 0.5f) < 0.05f, "VM3: 50/50 aos 400 ms (100 ms de crossfade)");
  draw_advance(120, 20);
  CHECK(v21_ncam == 1 && v21_cam[0].a >= 0.99f, "VM3: assenta em 1 camada apos 200 ms");
}

/* 5. V-06..V-09 + VM7 (103 vs 104 ms) + Caso 07 (1 -> 2 -> 1 com resposta 2 tardia) */
static void test_series_v06_v09_vm7_and_case07(void) {
  reset_vod_fixture();
  /* Progresso em E3 da serie 12 para testar dica "Retomar episódio 3". */
  char cid[128];
  snprintf(cid, sizeof cid, "g5-%s:%s", inventory[12].source, inventory[12].id);
  CHECK(prog_gravar_local(cid, 1, 3, 900.0, 2400.0, 1), "grava progresso E3 na serie");

  go("vod-series"); vod_filter();
  /* Fileira 0 e Continuar assistindo; abre serie pela fileira 1 (Suspense) para entrar direto em V-06. */
  focus = VOD_ITEM + (vod_rows > 1 ? vod_layout[1].start : 0);
  draw_step(16);
  send_key(SDLK_RETURN);
  CHECK(!strcmp(screen, "vod-serie-temporadas"), "Abre pagina da serie");

  /* VM7: 103 ms segura input, 104 ms exatos aceita (>= 0.5). */
  v21_vm7_modo = 1; v21_vm7_dir = 1; v21_vm7_ms = 103.0f;
  CHECK(v21_vm7_segura_input() == 1, "VM7: 103 ms bloqueia input (alfa < 0.5)");
  v21_vm7_ms = 104.0f;
  CHECK(v21_vm7_segura_input() == 0, "VM7: 104 ms exatos libera input (alfa >= 0.5)");
  v21_vm7_ms = V21_VM7_MS;

  /* Simula chegada da Temporada 1 (2 temporadas disponiveis: 1 e 2) com E3 em progresso. */
  while (atomic_load(&busy)) { g5ui_update(); SDL_Delay(1); }
  v21_nseasons = 2; v21_seasons[0] = 1; v21_seasons[1] = 2;
  selected_season = 1; v21_serie_estado = 0; episodes_mode = 1;
  free(series_catalog); series_catalog = inventory; series_count = count; parent_series = 12;
  inventory = calloc(3, sizeof *inventory); count = 3;
  for (int i = 0; i < 3; i++) {
    inventory[i].kind = G5_EPISODE; inventory[i].season = 1; inventory[i].episode = i + 1;
    snprintf(inventory[i].id, sizeof inventory[i].id, "10%d", i + 1);
    snprintf(inventory[i].source, sizeof inventory[i].source, "xtream");
    snprintf(inventory[i].name, sizeof inventory[i].name, "Ep %d", i + 1);
    inventory[i].duration = 40;
  }
  focus = V21_ID_EP + 2; /* foco no E3 */
  draw_step(16);
  char exp_dica[64]; snprintf(exp_dica, sizeof exp_dica, i18n("Retomar episódio %d"), 3);
  CHECK(rec_has_txt(exp_dica), "V-06: E3 em progresso mostra dica «Retomar episódio 3»");

  /* Caso 07: Alternar temporadas 1 -> 2 -> 1 com resposta da temporada 2 tardia! */
  pthread_mutex_lock(&c7_mtx);
  c7_hold_s2 = 1; c7_s2_in = 0; c7_s2_release = 0; c7_s1_calls = 0; c7_s2_calls = 0;
  pthread_mutex_unlock(&c7_mtx);

  focus = V21_ID_TEMPORADA + 1; /* Pilula Temporada 2 */
  send_key(SDLK_RETURN);
  CHECK(selected_season == 2 && v21_serie_estado == 1, "Caso 07: OK em T2 inicia carga e muda selected_season=2");
  draw_step(16);
  CHECK(strstr(v21_vista.horiz, "2") != NULL, "V-07/VM8: cabecalho muda imediatamente para Temporada 2");
  CHECK(focus == V21_ID_TEMPORADA + 1, "V-07: foco permanece na pilula da temporada durante carga");

  /* Aguarda worker da T2 entrar no mock bloqueado. */
  pthread_mutex_lock(&c7_mtx);
  while (!c7_s2_in) pthread_cond_wait(&c7_cv, &c7_mtx);
  pthread_mutex_unlock(&c7_mtx);

  /* Enquanto T2 ainda esta em voo, usuario troca para T1! */
  send_key(SDLK_UP); CHECK(focus == V21_ID_TEMPORADA + 0, "Caso 07: ↑ volta a pilula Temporada 1");
  send_key(SDLK_RETURN);
  CHECK(selected_season == 1 && v21_serie_pend_ativo == 1 && v21_serie_pend_season == 1,
        "Caso 07: OK em T1 durante carga de T2 cancela T2 e enfileira T1");
  draw_step(16);
  CHECK(strstr(v21_vista.horiz, "1") != NULL, "Caso 07: cabecalho volta imediatamente a Temporada 1");

  /* Libera resposta tardia de T2 e roda ticks ate T1 concluir. */
  pthread_mutex_lock(&c7_mtx); c7_s2_release = 1; pthread_cond_broadcast(&c7_cv); pthread_mutex_unlock(&c7_mtx);
  for (int i = 0; i < 400; i++) {
    g5ui_update();
    if (!atomic_load(&busy) && !v21_serie_pend_ativo && v21_serie_estado == 0) break;
    SDL_Delay(2);
  }
  draw_step(16);
  CHECK(selected_season == 1 && episodes_mode && count >= 1 && !strcmp(inventory[0].name, "S1 Ep1"),
        "Caso 07: resposta tardia de T2 descartada; cabecalho, selecao e episodios sao da Temporada 1");
  CHECK(strstr(v21_vista.horiz, "1") != NULL, "Caso 07: horizonte final confirma Temporada 1");

  /* V-09: temporada vazia com 2 temporadas cita alternativa; com 1 temporada NAO cita alternativa. */
  count = 0; v21_serie_estado = 0; episodes_mode = 1;
  v21_nseasons = 2; v21_seasons[0] = 1; v21_seasons[1] = 2; selected_season = 2;
  draw_step(16);
  char alt_str[160]; snprintf(alt_str, sizeof alt_str, i18n("Escolha a temporada %d para ver os episódios disponíveis."), 1);
  CHECK(rec_has_txt(alt_str),
        "V-09: temporada vazia com v21_nseasons>1 mostra orientacao de temporada alternativa");
  v21_nseasons = 1; v21_seasons[0] = 1; selected_season = 1;
  draw_step(16);
  CHECK(!rec_has_txt(alt_str) &&
        rec_has_txt(i18n("Seu provedor define o conteúdo disponível.")),
        "V-09: temporada vazia com v21_nseasons==1 nao promete temporada alternativa inexistente");
}

/* 6. V-10 / V-10b (Retomar/Recomecar preservando T0 + barra inset 10, h7, r4, y301/330) */
static void test_v10_and_v10b(void) {
  reset_vod_fixture();
  /* Sem progresso -> Suspense primeiro (excecao V-13 vs V-10). */
  go("vod-filmes"); vod_filter();
  CHECK(vod_rows >= 2 && !v21_cw(&vod_layout[0]) && strstr(vod_layout[0].name, "Suspense"),
        "Ordem sem progresso: Suspense em 1o (sem Continuar assistindo)");

  /* Com progresso em filme (id 100) + serie T0:E2 (id 112) + duracao invalida (id 101) + restrito (id 105). */
  char cid0[128], cid1[128], cid5[128], cids[128];
  snprintf(cid0, sizeof cid0, "g5-%s:%s", inventory[0].source, inventory[0].id);
  snprintf(cid1, sizeof cid1, "g5-%s:%s", inventory[1].source, inventory[1].id);
  snprintf(cid5, sizeof cid5, "g5-%s:%s", inventory[5].source, inventory[5].id);
  snprintf(cids, sizeof cids, "g5-%s:%s", inventory[12].source, inventory[12].id);
  CHECK(prog_gravar_local(cid0, 0, 0, 1500.0, 3000.0, 1), "grava progresso filme 50%");
  CHECK(prog_gravar_local(cid1, 0, 0, 15.0, 30.0, 1), "grava progresso duracao < 60s (invalida p/ barra)");
  CHECK(prog_gravar_local(cid5, 0, 0, 1000.0, 2000.0, 1), "grava progresso item restrito");
  CHECK(prog_gravar_local(cids, 0, 2, 600.0, 3480.0, 1), "grava progresso serie especial T0:E2");
  rules.max_age = 14; /* torna inventory[5] (age 18) restrito */
  vod_filter();
  CHECK(vod_rows >= 2 && v21_cw(&vod_layout[0]), "V-10: com progresso, Continuar assistindo vira 1a fileira");

  /* V-10b: desce para fileira 1 (Suspense) e mede barra no poster do filme 0 (repouso y301 vs foco y330). */
  int p_susp = vod_layout[1].start;
  focus = VOD_ITEM + p_susp + 2; /* filme 0 em repouso */
  for (int i = 0; i < 60; i++) draw_step(16);
  int bar_rest = 0;
  for (int i = 0; i < rec_cor_n; i++) {
    if (fabsf(rec_cor[i].h - 7.0f) < 0.2f && fabsf(rec_cor[i].w - 194.0f) < 0.5f &&
        fabsf(rec_cor[i].y - (V21_FILA_Y + 301.0f)) < 2.0f)
      bar_rest = 1;
  }
  CHECK(bar_rest, "V-10b: barra em repouso inset 10 (w=194), h=7, y=topo+301");

  focus = VOD_ITEM + p_susp; /* foca filme 0 -> f -> 1 */
  for (int i = 0; i < 40; i++) draw_step(16);
  int bar_foc = 0;
  for (int i = 0; i < rec_cor_n; i++) {
    if (fabsf(rec_cor[i].h - 7.0f) < 0.2f && fabsf(rec_cor[i].w - 214.0f) < 0.5f &&
        fabsf(rec_cor[i].y - (V21_FILA_Y + 330.0f)) < 2.0f)
      bar_foc = 1;
  }
  CHECK(bar_foc, "V-10b: barra em foco inset 10 (w=214), h=7, y=topo+330");

  /* V-10: OK no cartao Continuar assistindo (serie T0:E2) abre escolha Retomar / Recomecar. */
  focus = VOD_ITEM + 0; /* mais recente e a serie T0:E2 */
  playing = 0;
  draw_step(16);
  send_key(SDLK_RETURN);
  CHECK(v21_cw_menu.ativo && focus == V21_ID_CW_RETOMAR && !playing,
        "V-10: OK em Continuar assistindo abre escolha Retomar/Recomecar sem tocar direto");
  draw_step(16);
  CHECK(rec_has_ptr(V21_ID_CW_RETOMAR) && rec_has_ptr(V21_ID_CW_RECOMECAR) && !rec_has_ptr(VOD_ITEM + 0),
        "V-10: modal registra apenas alvos 890/891 e isola catalogo atras");
  /* Back fecha modal e remove hitboxes no 1o quadro. */
  send_key(SDLK_ESCAPE);
  CHECK(!v21_cw_menu.ativo && focus == VOD_ITEM + 0, "V-10: Back fecha escolha e restaura cartao");
  draw_step(16);
  CHECK(!rec_has_ptr(V21_ID_CW_RETOMAR) && !rec_has_ptr(V21_ID_CW_RECOMECAR),
        "V-10: 0 hitboxes do modal no 1o quadro apos fechar");

  /* OK -> Retomar na serie T0:E2 preserva T0! */
  send_key(SDLK_RETURN);
  CHECK(v21_cw_menu.ativo && v21_cw_menu.t == 0 && v21_cw_menu.e == 2,
        "V-10 + R3: escolha preserva especial T0:E2");
  send_key(SDLK_RETURN);
  CHECK(!v21_cw_menu.ativo && !strcmp(screen, "vod-serie-temporadas") &&
        selected_season == 0 && v21_cw_t == 0 && v21_cw_e == 2,
        "V-10 + R3: Retomar abre serie exatamente em T0:E2 (nao T1)");

  /* Volta ao catalogo, abre escolha no filme e testa Recomecar (ponto preservado ate tocar). */
  go("vod-filmes"); vod_filter();
  int movie_pos = -1;
  for (int p = 0; p < vod_layout[0].count; p++) {
    G5Item *it = vod_item(vod_order[p]);
    if (it && it->kind == G5_MOVIE && !strcmp(it->id, "100")) { movie_pos = p; break; }
  }
  CHECK(movie_pos >= 0, "V-10: filme 100 presente em Continuar assistindo");
  focus = VOD_ITEM + movie_pos; playing = 0;
  send_key(SDLK_RETURN);
  CHECK(v21_cw_menu.ativo && focus == V21_ID_CW_RETOMAR, "V-10: escolha aberta para filme");
  send_key(SDLK_DOWN);
  CHECK(focus == V21_ID_CW_RECOMECAR && v21_cw_menu.foco == 1, "V-10: ↓ seleciona Recomecar");
  char saved_k[48]; snprintf(saved_k, sizeof saved_k, "%s", v21_cw_menu.chave);
  send_key(SDLK_RETURN);
  ProgRegistro chk;
  CHECK(playing == 1 && prog_por_chave(saved_k, &chk) && chk.posSeg == 1500.0,
        "V-10: Recomecar preserva o ponto local ao sair do menu");
  CHECK(v21_recomecar_pendente && !strcmp(v21_recomecar_chave, saved_k),
        "V-10: intencao de Recomecar acompanha o pedido ate a abertura do player");
  v21_recomecar_pendente = 0; v21_recomecar_chave[0] = 0;
  playing = 0;
}

/* 7. V-13 (eVFHV), V-14, V-15, V-16 (Caso 08 + R4), V-17, V-18 */
static void test_states_v13_to_v18(void) {
  reset_vod_fixture();
  go("vod-filmes"); focus = VOD_ITEM;
  draw_step(16); draw_step(400); /* assenta cena de um titulo real */
  CHECK(v21_ncam >= 1, "Setup: cena de titulo carregada antes dos estados vazios");

  /* V-14: categoria em voo com titulos na tela -> mantem catalogo e mostra «Atualizando…». */
  operation = 7; atomic_store(&busy, 1);
  snprintf(vod_request_id, sizeof vod_request_id, "%s", vod_layout[0].id);
  draw_step(16);
  CHECK(rec_has_txt(i18n("Atualizando…")) && focus == VOD_ITEM,
        "V-14: mantem catalogo, foco e mostra «Atualizando…» no escopo");
  atomic_store(&busy, 0);

  /* V-16 (Caso 08 + R4): falha com titulos -> ↑ 810, ↓ mesmo poster, ←/→ chega a Fontes 803. */
  vod_failed = 1; focus = VOD_ITEM + 2; vod_return_focus = focus;
  draw_step(16);
  CHECK(focus == VOD_ITEM + 2, "V-16: aviso de recarga nao rouba foco ao aparecer");
  send_key(SDLK_UP); CHECK(focus == 810, "Caso 08: ↑ vai a Tentar novamente (810)");
  send_key(SDLK_DOWN); CHECK(focus == VOD_ITEM + 2, "Caso 08: ↓ restaura o mesmo poster");
  send_key(SDLK_UP); send_key(SDLK_RIGHT); CHECK(focus == 811, "R4: → do aviso entra na capsula (811)");
  for (int i = 0; i < 4; i++) send_key(SDLK_RIGHT);
  CHECK(focus == 803, "R4: alcança Fontes (803) via D-pad com aviso ativo");
  send_key(SDLK_UP); CHECK(focus == 810, "R4: ↑ de 803 volta ao aviso 810");
  send_key(SDLK_ESCAPE); CHECK(focus == VOD_ITEM + 2, "V-16: Back no aviso restaura poster");
  vod_failed = 0;

  /* V-17: campo 804 (64,190,852,88), «Limpar busca», ↑->804, OK limpa sem OSK, Back volta ao catalogo. */
  v21_activate(813); edit = -1; /* fecha OSK simulado */
  snprintf(query, sizeof query, "termo-inexistente-999");
  draw_step(16);
  RecPtr f804 = {0};
  CHECK(v21_ncam == 0, "V-17: sem arte residual em busca vazia");
  CHECK(rec_ptr_rect(804, &f804) && fabsf(f804.x - 64.0f) < 1.0f && fabsf(f804.y - 190.0f) < 1.0f &&
        fabsf(f804.w - 852.0f) < 1.0f && fabsf(f804.h - 88.0f) < 1.0f,
        "V-17: campo 804 renderizado em (64, 190, 852, 88)");
  CHECK(focus == V21_ID_LIMPAR && rec_has_txt(i18n("Limpar busca")) && rec_has_txt("termo-inexistente-999"),
        "V-17: foco em 815 «Limpar busca» com consulta preservada no campo");
  send_key(SDLK_UP); CHECK(focus == 804, "V-17: ↑ de 815 vai ao campo 804");
  send_key(SDLK_DOWN); CHECK(focus == V21_ID_LIMPAR, "V-17: ↓ de 804 volta a 815");
  send_key(SDLK_ESCAPE); CHECK(focus == 804 && query[0] != 0, "V-17: Back em 815 volta a 804 preservando consulta");
  send_key(SDLK_DOWN);
  edit = -1;
  send_key(SDLK_RETURN);
  CHECK(!query[0] && focus == 804 && edit < 0,
        "V-17: OK em 815 limpa consulta e foca 804 SEM abrir teclado");
  send_key(SDLK_ESCAPE);
  CHECK(!strcmp(screen, "vod-filmes") && focus == VOD_ITEM + 2,
        "V-17: Back em 804 retorna ao catalogo e cartao anteriores");

  /* V-13 (eVFHV): catalogo carregando sem titulos -> esqueleto 186x270 passo 220 y554/962 + 0 arte residual. */
  clear_catalog(); vod_filter();
  go("vod-carregando");
  draw_step(16);
  CHECK(v21_ncam == 0 && focus == V21_ID_BUSCAR, "V-13: limpa arte residual e foca Buscar");
  /* Empate 200 ms ainda segura esqueleto; > 200 ms exibe. */
  draw_step(200); CHECK(v21_esq == 0.0f, "V-13/VM10: aos 200 ms exatos empate favorece conteudo");
  draw_step(1);   CHECK(v21_esq == 1.0f, "V-13/VM10: aos 201 ms exibe esqueleto");
  int esq_554 = 0, esq_962 = 0;
  for (int i = 0; i < rec_cor_n; i++) {
    if (fabsf(rec_cor[i].w - 186.0f) < 0.5f && fabsf(rec_cor[i].h - 270.0f) < 0.5f) {
      if (fabsf(rec_cor[i].y - 554.0f) < 1.0f) esq_554++;
      if (fabsf(rec_cor[i].y - 962.0f) < 1.0f) esq_962++;
    }
  }
  CHECK(esq_554 == 8 && esq_962 == 8, "V-13 (eVFHV): esqueleto usa 186x270 passo 220 nas fileiras y554 e y962");

  /* V-15: falha sem titulos -> sem arte residual, nome real da fonte, «Sem conexão», foco 810. */
  snprintf(draft.name, sizeof draft.name, "Minha IPTV Real");
  vod_failed = 1; go("vod-filmes");
  draw_step(16);
  CHECK(v21_ncam == 0 && focus == 810 && rec_has_txt("Minha IPTV Real") && rec_has_txt(i18n("Sem conexão")),
        "V-15: limpa arte residual, nome real da fonte, «Sem conexão» e foco 810");
  /* Guarda de catalogo vazio em vod_navigate (nao crasha com vod_rows==0). */
  send_key(SDLK_UP); CHECK(focus == 811, "V-15: ↑ de 810 vai a capsula com catalogo vazio");
  send_key(SDLK_DOWN); CHECK(focus == 810, "V-15: ↓ da capsula volta a 810");
  vod_failed = 0;

  /* V-18 sem canais ao vivo confirmados: NAO pode dizer «Só TV ao vivo». */
  stagingZerar(); adotarStaging(); gv_total_n = 0;
  go("vod-sem-catalogo");
  draw_step(16);
  CHECK(v21_ncam == 0 && focus == V21_ID_ADD_FONTE && rec_has_txt("Minha IPTV Real") &&
        !rec_has_txt(i18n("Só TV ao vivo")) && !rec_has_txt(i18n("Sem filmes ou séries")) && !rec_has_txt(i18n("Só TV ao vivo nesta fonte")) && rec_has_txt(i18n("Indisponível")),
        "V-18 sem canais ao vivo: nome real da fonte, «Indisponível» e NUNCA «Só TV ao vivo»");

  /* V-18 (CTm1e) com canais ao vivo confirmados: título «Só TV ao vivo nesta fonte»
   * e contagem «Sem filmes ou séries». */
  setup_guide_channels(3);
  draw_step(16);
  CHECK(rec_has_txt(i18n("Sem filmes ou séries")) && rec_has_txt(i18n("Só TV ao vivo nesta fonte")) &&
        !rec_has_txt(i18n("Indisponível")),
        "V-18 com canais ao vivo confirmados: exibe «Só TV ao vivo nesta fonte»");
}

/* 8. Caso 06 + Restauracao por identidade estavel + Categoria desaparecida + Invalidacao por perfil/geracao */
static void test_identity_restore_and_invalidation(void) {
  reset_vod_fixture();
  go("vod-filmes");
  /* Caso 06: abrir Categorias, escolher Drama, OK -> aplica Drama e foca 1o resultado. */
  send_key(SDLK_LEFT); CHECK(vod_sidebar && focus == 800, "Caso 06: abre lateral");
  int drama_g = -1;
  for (int g = 0; g < group_count; g++) if (strstr(groups[g], "Drama")) { drama_g = g; break; }
  CHECK(drama_g >= 0, "Caso 06: categoria Drama presente");
  v21_activate(820 + drama_g);
  draw_step(16);
  CHECK(!vod_sidebar && !strcmp(catalog_group, groups[drama_g]) && focus == VOD_ITEM,
        "Caso 06: aplica Drama, fecha lateral e foca 1o resultado");

  /* Categoria desaparece apos recarga -> limpa catalog_group e recupera sem tela presa. */
  snprintf(catalog_group, sizeof catalog_group, "FILMES: CategoriaRemovida");
  vod_filter();
  draw_step(16);
  CHECK(catalog_group[0] == 0 && vod_size > 0,
        "Categoria desaparecida: limpa filtro obsoleto e recupera catalogo");

  /* Reindexacao: foco no item id="102" (Rua sem Saida) continua nele apos reordenacao! */
  focus = VOD_ITEM + 2; draw_step(16);
  CHECK(v21_foco_id.ok && !strcmp(v21_foco_id.id, "102"), "Identidade estavel salva (id=102)");
  G5Item tmp = inventory[0]; inventory[0] = inventory[2]; inventory[2] = tmp;
  vod_rebuild(); vod_filter();
  draw_step(16);
  G5Item *cur = vod_item(vod_order[vod_position()]);
  CHECK(cur && !strcmp(cur->id, "102") && focus == VOD_ITEM + 0,
        "Reindexacao: restaura foco por identidade estavel (id=102 moveu para pos 0)");

  /* Invalidacao assincrona por mudanca de perfil/geracao: limpa baixo_pend, cw_menu, origem, cena. */
  v21_vm5.baixo_pend = 1; v21_cw_menu.ativo = 1; v21_origem_guia = 1; v21_origem_set = 1;
  v21_serie_pend_ativo = 1; unsigned ger0 = v21_serie_ger;
  catalog_generation++;
  v21_ctx_checar();
  CHECK(!v21_vm5.baixo_pend && !v21_cw_menu.ativo && !v21_origem_set &&
        !v21_serie_pend_ativo && v21_serie_ger > ger0 && v21_ncam == 0,
        "Invalidacao por geracao/perfil/fonte: limpa pendentes, modal, origem, serie e cena");

  /* R3-R5 preservadas: mesmo id Xtream filme+serie + show==series + Biblioteca Kids aba vazia. */
  reset_vod_fixture();
  snprintf(inventory[0].id, sizeof inventory[0].id, "77");
  snprintf(inventory[12].id, sizeof inventory[12].id, "77");
  vod_rebuild();
  char id77[128]; snprintf(id77, sizeof id77, "g5-%s:%s", inventory[12].source, inventory[12].id);
  ProgRegistro rem = {0};
  snprintf(rem.contentId, sizeof rem.contentId, "%s", id77);
  snprintf(rem.tipo, sizeof rem.tipo, "show");
  rem.temporada = 1; rem.episodio = 2; rem.posSeg = 400.0; rem.durSeg = 3000.0;
  rem.lastWatchedMs = test_prog_clock();
  CHECK(prog_aplicar_remoto(&rem), "R4: grava registro remoto tipo=show");
  CHECK(prog_gravar_local(id77, 0, 0, 1500.0, 3000.0, 1), "R4: grava filme de mesmo id 77");
  go("vod-filmes"); vod_filter();
  int cw_mov = 0, cw_ser = 0;
  for (int q = 0; q < vod_layout[0].count && v21_cw(&vod_layout[0]); q++) {
    G5Item *it = vod_item(vod_order[q]);
    if (it && it->kind == G5_MOVIE) cw_mov++;
    if (it && it->kind == G5_SERIES) cw_ser++;
  }
  CHECK(cw_mov == 1 && cw_ser == 1, "R3/R4: filme e serie (show==series) com mesmo id 77 ficam distintos no CW");

  /* R3 Biblioteca Kids: so filmes liberados -> aba Series vazia permanece em vod-kids. */
  rules.kids = 1; rules.max_age = 12;
  for (int i = 12; i < 18; i++) inventory[i].age = 18; /* bloqueia todas as series */
  vod_rebuild(); vod_filter();
  v21k_series = 0; g5ui_open("vod-filmes"); draw_step(16);
  CHECK(!strcmp(screen, "vod-kids") && v21k_n > 0, "R3 Kids: abre Biblioteca Kids em Filmes");
  v21k_ativar(V21K_SERIES); draw_step(16);
  CHECK(!strcmp(screen, "vod-kids") && v21k_series == 1 && v21k_n == 0,
        "R3 Kids: aba Series vazia fica na Biblioteca Kids enquanto Filmes tem liberados");
  v21k_ativar(V21K_FILMES); draw_step(16);
  CHECK(!strcmp(screen, "vod-kids") && v21k_series == 0 && v21k_n > 0,
        "R3 Kids: volta a aba Filmes com titulos");
}

/* 10. A ficha de um titulo novo nao herda nada da ficha anterior. */
static void test_ficha_nova(void) {
  reset_vod_fixture();
  go("vod-filmes"); focus = VOD_ITEM + 1; draw_step(16); draw_advance(700, 20);
  select_item(1); draw_step(16);
  CHECK(!strcmp(screen, "vod-titulo") && focus == 0, "Ficha: abre na acao principal");
  focus = 813; go("vod-busca");
  select_item(3);
  CHECK(!strcmp(screen, "vod-titulo") && focus == 0, "Ficha pela busca: foco na acao principal, nao em Buscar");
  focus = 813; go("vod-busca"); go("vod-titulo");
  CHECK(focus == 813, "Voltar a mesma ficha devolve o foco em Buscar");

  /* A cena assentada do catalogo e a do titulo em foco: a ficha dele nao a
   * troca, e a de outro titulo (toque, Kids) cruza para a arte dele. */
  reset_vod_fixture();
  go("vod-filmes"); focus = VOD_ITEM + vod_layout[1].start; draw_step(16); draw_advance(700, 20);
  int hero = vod_slot(vod_hero), outro = hero == 2 ? 3 : 2;
  select_item(hero); draw_step(16);
  CHECK(v21_ncam == 1 && !strcmp(v21_cam[0].path, inventory[hero].backdrop), "Ficha do titulo em foco: mesma cena");
  draw_advance(700, 20);
  CHECK(v21_ncam == 1 && !strcmp(v21_cam[0].path, inventory[hero].backdrop), "Ficha do titulo em foco: a cena nao troca");
  go("vod-filmes"); draw_step(16); draw_advance(700, 20);
  select_item(outro); draw_step(16); draw_advance(700, 20);
  CHECK(v21_ncam == 1 && !strcmp(v21_cam[0].path, inventory[outro].backdrop), "Ficha de outro titulo: a cena passa a ser a dele");
  go("vod-series"); draw_step(16); draw_advance(700, 20);
  select_item(17); draw_step(16); draw_advance(700, 20);
  CHECK(v21_ncam == 1 && !strcmp(v21_cam[0].path, "backdrop_17.jpg"), "Pagina de outra serie: a cena passa a ser a dela");
}

int main(void) {
  assert(SDL_Init(SDL_INIT_TIMER) == 0);
  const char *d = getenv("NUVIO_DADOS");
  assert(d && d[0]);
  dados_iniciar(d);
  ajustes_dir(d);
  prog_definir_relogio(test_prog_clock);
  context();

  test_v01_and_decision_d();
  test_vm5_and_decision_a_c();
  test_v03_v11_vm4_and_solid();
  test_vm1_vm2_vm3();
  test_series_v06_v09_vm7_and_case07();
  test_v10_and_v10b();
  test_states_v13_to_v18();
  test_identity_restore_and_invalidation();
  test_ficha_nova();

  /* Limpeza para ASan/LSan 0 vazamentos */
  clear_catalog();
  free(series_catalog); series_catalog = NULL;
  prog_esquecer_tudo();

  printf("f05_1e_vod: PASS=%d FAIL=%d\n", passed, failed);
  return failed ? 1 : 0;
}
