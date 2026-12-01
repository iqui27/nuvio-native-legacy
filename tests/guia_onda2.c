/* Wave A (Onda 2) Guide & Motion comprehensive regression suite:
 * 1. IdKLF / Shot-54 non-overlapping time ruler & "agora" pill
 * 2. Exact Pencil Motion (tdeep, muXrC, nDtHm + reduced motion)
 * 3. Clean IPTV display names (guia_nome_limpo / Nomes limpos)
 * 4. Progressive EPG loading + Transparent full-guide overlay mode
 * 5. Smart Pin suggestion (>=3x) & per-profile Recent Channels
 * 6. Hybrid 3-tier EPG + epg_sugerir() manual EPG override
 * 7. Multiview quick audio ('A') & anti-hold OK repeat guard */
#include <SDL2/SDL.h>
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

static Uint32 onda2_now_ms = 10000;
static Uint32 onda2_ticks(void) { return onda2_now_ms; }
#define SDL_GetTicks onda2_ticks

/* Weak Wave A stubs matching frozen ajustes-pro contracts. */
static int wave_a_nomes_limpos_, wave_a_transparente_ = 1;
__attribute__((weak)) int ajustes_guia_nomes_limpos(void) { return wave_a_nomes_limpos_; }
__attribute__((weak)) void ajustes_definir_guia_nomes_limpos(int v) { wave_a_nomes_limpos_ = v ? 1 : 0; }
__attribute__((weak)) int ajustes_guia_transparente(void) { return wave_a_transparente_; }
__attribute__((weak)) void ajustes_definir_guia_transparente(int v) { wave_a_transparente_ = v ? 1 : 0; }

#include "gfx.h"
#include "text.h"
#include "plrui.h"
#include "tela21.h"
#include "badges.h"

typedef struct { GfxRect r; float red, green, blue, alpha; } CapCor;
typedef struct { char text[256]; float x, y; int valid; } CapTxt;
#define MAX_CAP_COR 512
#define MAX_CAP_TXT 512
static CapCor cap_cors[MAX_CAP_COR];
static int n_cap_cor;
static CapTxt cap_txts[MAX_CAP_TXT];
static int n_cap_txt;
static GfxRect cap_focus_pills[64];
static int n_cap_pills;
static GfxRect cap_drawer_xform;
static int saw_drawer_xform;
static char last_draw_text[256];

static void cap_reset(void) {
  n_cap_cor = 0; n_cap_txt = 0; n_cap_pills = 0;
  saw_drawer_xform = 0;
  memset(&cap_drawer_xform, 0, sizeof cap_drawer_xform);
  last_draw_text[0] = 0;
}

static void cap_gfx_cor(GfxRect r, float rad, float cr, float cg, float cb, float ca) {
  (void)rad;
  if (n_cap_cor < MAX_CAP_COR) {
    cap_cors[n_cap_cor++] = (CapCor){ r, cr, cg, cb, ca };
  }
}
static void cap_gfx_transformar(float cx, float cy, float s, float dx, float dy) {
  (void)cx; (void)cy; (void)s;
  saw_drawer_xform = 1;
  cap_drawer_xform.x = dx;
  cap_drawer_xform.y = dy;
}
static TxtLinha cap_txt_linha_corta_bruta(TxtEstilo st, const char *s, int r, int g, int b, int a, float w) {
  (void)st; (void)r; (void)g; (void)b; (void)a;
  TxtLinha l = {0};
  int len = s ? (int)strlen(s) : 0;
  l.w = len * 10;
  if ((float)l.w > w && w > 0) l.w = (int)w;
  l.h = 20;
  if (s) snprintf(last_draw_text, sizeof last_draw_text, "%s", s);
  return l;
}
static TxtLinha cap_txt_linha_bruta(TxtEstilo st, const char *s, int r, int g, int b, int a) {
  return cap_txt_linha_corta_bruta(st, s, r, g, b, a, 1920.0f);
}
static void cap_txt_desenhar(TxtLinha l, float x, float y) {
  (void)l;
  if (n_cap_txt < MAX_CAP_TXT && last_draw_text[0]) {
    snprintf(cap_txts[n_cap_txt].text, sizeof cap_txts[n_cap_txt].text, "%s", last_draw_text);
    cap_txts[n_cap_txt].x = x;
    cap_txts[n_cap_txt].y = y;
    cap_txts[n_cap_txt].valid = 1;
    n_cap_txt++;
  }
}
static void cap_plrui_pilula_foco(GfxRect r, float a) {
  (void)a;
  if (n_cap_pills < 64) cap_focus_pills[n_cap_pills++] = r;
}
static void cap_plrui_linha_foco(GfxRect r, float rad, float a) {
  (void)rad; (void)a;
  if (n_cap_pills < 64) cap_focus_pills[n_cap_pills++] = r;
}
static float cap_badge_desenhar(float x, float y, const char *s, BadgeEstilo st, float a) {
  (void)st; (void)a;
  if (n_cap_txt < MAX_CAP_TXT && s && s[0]) {
    snprintf(cap_txts[n_cap_txt].text, sizeof cap_txts[n_cap_txt].text, "%s", s);
    cap_txts[n_cap_txt].x = x;
    cap_txts[n_cap_txt].y = y;
    cap_txts[n_cap_txt].valid = 1;
    n_cap_txt++;
  }
  return 80.0f;
}

#define gfx_cor cap_gfx_cor
#define gfx_rect(...) ((void)0)
#define gfx_furo_raio(...) ((void)0)
#define gfx_transformar cap_gfx_transformar
#define gfx_sem_transformar() ((void)0)
#define gfx_recorte_dentro(...) ((GfxRecorteAnt){0})
#define gfx_recorte_voltar(...) ((void)0)
#define gfx_icone(...) ((void)0)
#define gfx_veu_css(...) ((void)0)
#define gfx_luz_canto(...) ((void)0)
#define gfx_vidro_ou_solido(...) ((void)0)
#define gfx_vidro_folha(...) ((void)0)
#define gfx_vidro_chip(...) ((void)0)
#define txt_linha_corta_bruta cap_txt_linha_corta_bruta
#define txt_linha_bruta cap_txt_linha_bruta
#define txt_linha(e,s,r,g,b,a) cap_txt_linha_bruta(e,s,r,g,b,a)
#define txt_linha_corta(e,s,r,g,b,a,w) cap_txt_linha_corta_bruta(e,s,r,g,b,a,w)
#define txt_desenhar cap_txt_desenhar
#define txt_desenhar_alpha(l,x,y,a) ((void)(a), cap_txt_desenhar(l,x,y))
#define txt_bloco_bruto(...) (32.0f)
#define txt_bloco(...) (32.0f)
#define txt_largura_familia(e,s,f) ((int)(strlen(s)*9))
#define plrui_pilula_foco cap_plrui_pilula_foco
#define plrui_linha_foco cap_plrui_linha_foco
#define plrui_botao_repouso(...) ((void)0)
#define plrui_kicker(...) ((void)0)
#define plrui_material(...) ((void)0)
#define plrui_material_video(...) ((void)0)
#define t21_ilha(...) ((void)0)
#define t21_ilha_folha(...) ((void)0)
#define badge_desenhar cap_badge_desenhar
#define ajustes_ui_interruptor(...) ((void)0)

#include "../src/guia.c"
#include "../src/guiav5ui.c"

static int failures;
#define CHECK(ok, name) do { \
  if (!(ok)) { fprintf(stderr, "FAIL: %s (line %d)\n", name, __LINE__); failures++; } \
  else puts("PASS: " name); \
} while (0)

static void send_key(SDL_Keycode k, int repeat, SDL_EventType type) {
  SDL_Event e;
  memset(&e, 0, sizeof e);
  e.type = type;
  e.key.keysym.sym = k;
  e.key.repeat = (Uint8)repeat;
  g5ui_event(&e);
}

static void seed_channels(void) {
  stagingZerar();
  sTeto = 30000;
  int f = sFonte(LTV_M3U, "prov1", "Provedor Um", "");
  const char *names[] = {
    "BR | Globo News FHD H265",
    "UK: BBC One [4K]",
    "EN - Discovery Channel (HEVC)",
    "|PT| RTP 1 \xe1\xb4\xb4\xe1\xb4\xb0",
    "[BR] SporTV 2 \xe2\x81\xb4\xe1\xb4\xb7 \xe1\xb4\xbf\xe1\xb4\xac\xe1\xb5\x82",
    "TV Globo"
  };
  const char *ids[] = { "ch-globonews", "ch-bbc1", "ch-disc", "ch-rtp1", "ch-sportv2", "ch-tvglobo" };
  const char *epgs[] = { "globonews.br", "bbcone.uk", "discovery.en", "rtp1.pt", "sportv2.br", "tvglobo.br" };
  for (int i = 0; i < 6; i++) {
    GCru c = {0};
    c.id = ids[i];
    c.nome = names[i];
    c.grupo = i < 3 ? "Noticias" : "Esportes";
    c.epgId = epgs[i];
    c.tvgNome = names[i];
    c.logo = "";
    c.desc = "Programa descritivo completo";
    c.url = "http://stream.invalid/live.ts";
    c.ua = c.ref = "";
    c.numero = 10 + i;
    sGrupoInfo(f, c.grupo, 1);
    sCanalAdd(f, &c);
    sLtvF[f].total++;
  }
  favLido = 1; nFav = 0;
  adotarStaging();
  estado = G_PRONTO;
  aberta = 1;
}

static void seed_xmltv(void) {
  time_t now = time(NULL);
  time_t b0 = now - (now % 1800);
  struct tm tm0, tm1, tm2;
  char s0[32], s1[32], s2[32];
  gmtime_r(&b0, &tm0); strftime(s0, sizeof s0, "%Y%m%d%H%M%S +0000", &tm0);
  time_t b1 = b0 + 3600, b2 = b0 + 7200;
  gmtime_r(&b1, &tm1); strftime(s1, sizeof s1, "%Y%m%d%H%M%S +0000", &tm1);
  gmtime_r(&b2, &tm2); strftime(s2, sizeof s2, "%Y%m%d%H%M%S +0000", &tm2);

  char xml[8192];
  snprintf(xml, sizeof xml,
    "<tv>"
    "<channel id=\"globonews.br\"><display-name>Globo News</display-name></channel>"
    "<channel id=\"bbcone.uk\"><display-name>BBC One</display-name></channel>"
    "<channel id=\"sportv2.br\"><display-name>SporTV 2</display-name></channel>"
    "<channel id=\"altglobo.br\"><display-name>Globo Alternativa</display-name></channel>"
    "<programme start=\"%s\" stop=\"%s\" channel=\"globonews.br\">"
      "<title>Jornal das Dez</title><desc>Noticias ao vivo</desc></programme>"
    "<programme start=\"%s\" stop=\"%s\" channel=\"globonews.br\">"
      "<title>Em Pauta</title><desc>Analise diaria</desc></programme>"
    "<programme start=\"%s\" stop=\"%s\" channel=\"bbcone.uk\">"
      "<title>BBC News at Six</title><desc>UK bulletins</desc></programme>"
    "<programme start=\"%s\" stop=\"%s\" channel=\"sportv2.br\">"
      "<title>Arena SporTV</title><desc>Debate esportivo</desc></programme>"
    "<programme start=\"%s\" stop=\"%s\" channel=\"altglobo.br\">"
      "<title>Especial Alternativo</title><desc>Grade alternativa</desc></programme>"
    "</tv>",
    s0, s1, s1, s2, s0, s1, s0, s1, s0, s1);
  assert(epg_xml_processar(xml) >= 4);
  for (int i = 0; i < nCanais; i++) canais[i].epg = -1;
}

static int saw_text(const char *needle) {
  for (int i = 0; i < n_cap_txt; i++)
    if (strstr(cap_txts[i].text, needle)) return 1;
  return 0;
}

static void test_clean_names(void) {
  char buf[160];
  CHECK(!strcmp(guia_nome_limpo("BR | Globo News FHD H265", buf, sizeof buf), "Globo News"),
        "guia_nome_limpo strips BR | prefix and FHD H265 suffix");
  CHECK(!strcmp(guia_nome_limpo("UK: BBC One [4K]", buf, sizeof buf), "BBC One"),
        "guia_nome_limpo strips UK: prefix and [4K] tag");
  CHECK(!strcmp(guia_nome_limpo("EN - Discovery Channel (HEVC)", buf, sizeof buf), "Discovery Channel"),
        "guia_nome_limpo strips EN - prefix and (HEVC) tag");
  CHECK(!strcmp(guia_nome_limpo("|PT| RTP 1 \xe1\xb4\xb4\xe1\xb4\xb0", buf, sizeof buf), "RTP 1"),
        "guia_nome_limpo strips |PT| and Unicode superscript HD");
  CHECK(!strcmp(guia_nome_limpo("[BR] SporTV 2 \xe2\x81\xb4\xe1\xb4\xb7 \xe1\xb4\xbf\xe1\xb4\xac\xe1\xb5\x82", buf, sizeof buf), "SporTV 2"),
        "guia_nome_limpo strips [BR] and superscript 4K RAW");
  CHECK(!strcmp(guia_nome_limpo("TV Globo", buf, sizeof buf), "TV Globo"),
        "guia_nome_limpo preserves proper TV name");
  CHECK(!strcmp(guia_nome_limpo("TV - Record", buf, sizeof buf), "TV - Record"),
        "guia_nome_limpo preserves TV - Record");

  ajustes_definir_guia_nomes_limpos(0);
  CHECK(!strcmp(guia_nome_tela("BR | Globo News FHD H265", buf, sizeof buf), "BR | Globo News FHD H265"),
        "guia_nome_tela preserves raw display name when Nomes limpos OFF");
  ajustes_definir_guia_nomes_limpos(1);
  CHECK(!strcmp(guia_nome_tela("BR | Globo News FHD H265", buf, sizeof buf), "Globo News"),
        "guia_nome_tela returns cleaned display name when Nomes limpos ON");

  /* Raw EPG matching still succeeds regardless of clean-name toggle. */
  int met = 0;
  int epg = epg_casar("prov1", "globonews.br", "BR | Globo News FHD H265", "BR | Globo News FHD H265", &met);
  CHECK(epg >= 0 && met == EPG_M_ID, "EPG matching preserves raw ID/name match with Nomes limpos ON");
}

static void test_idklf_and_motion(void) {
  anim_politica_reduzida = 0;
  ajustes_definir_guia_nomes_limpos(1);
  ajustes_definir_guia_transparente(0);
  g5ui_open("grade");
  gv_zone = 0; gv_lin = 0; gv_top = 0; gv_side_open = 0; gv_side = 0;
  gv_snap_force = 1; gv_snapshot();

  /* Check IdKLF ruler & "agora" needle separation (with and without pins). */
  for (int with_pin = 0; with_pin < 2; with_pin++) {
    if (with_pin) guia_fixar_id("ch-rtp1", 1);
    else guia_fixar_id("ch-rtp1", 0);
    gv_snap_force = 1; gv_snapshot();
    cap_reset();
    g5ui_draw();
    GfxRect pv = gv_preview_rect();
    float y0 = gv_rows_y(GV_BASE);
    float ry_ruler = y0 - GV_RULER_H;
    CHECK(ry_ruler >= pv.y + pv.h, "IdKLF ruler sits cleanly below preview");

    int found_pill = 0, found_needle = 0;
    for (int i = 0; i < n_cap_cor; i++) {
      CapCor *cc = &cap_cors[i];
      if (cc->r.h == 32.0f && cc->red > 0.9f && cc->green > 0.9f && cc->blue > 0.9f && cc->r.x >= GV_GRID_X) {
        found_pill = 1;
        CHECK(cc->r.y >= pv.y + pv.h && cc->r.y + cc->r.h <= y0, "agora pill sits strictly inside time-ruler lane above EPG cells");
      }
      if (fabsf(cc->r.w - 3.0f) < 0.01f && cc->red > 0.9f && cc->r.h > 40.0f) {
        found_needle = 1;
        CHECK(cc->r.y >= y0, "agora vertical needle starts strictly at y0 below ruler");
      }
    }
    CHECK(found_pill && found_needle, "IdKLF time-ruler pill and needle rendered");
    for (int i = 0; i < n_cap_txt; i++) {
      if (cap_txts[i].x >= GV_GRID_X && (!strcmp(cap_txts[i].text, "Jornal das Dez") || !strcmp(cap_txts[i].text, "Em Pauta"))) {
        CHECK(cap_txts[i].y >= y0, "program cell titles render strictly at or below y0");
      }
    }
  }
  guia_fixar_id("ch-rtp1", 0); gv_snap_force = 1; gv_snapshot();

  /* Test tdeep + muXrC keyframes across 0, 70, 80, 120, 240 ms */
  memset(gv_tdeep, 0, sizeof gv_tdeep);
  memset(gv_mux, 0, sizeof gv_mux);
  onda2_now_ms = 20000;
  float name_a = -1, rad = 0, mh = 0, ma = -1;
  float w0 = gv_tdeep_state("ch-test", 1, 260.0f, &name_a);
  float h0 = gv_mux_state("ch-test", 1, &rad, &mh, &ma);
  CHECK(fabsf(w0 - 56.0f) < 0.5f && fabsf(name_a) < 0.01f, "tdeep opens from 56 px with hidden name at 0 ms");
  CHECK(fabsf(h0 - 68.0f) < 0.5f && fabsf(rad - 14.0f) < 0.05f && fabsf(mh) < 0.1f && fabsf(ma) < 0.01f,
        "muXrC starts at 68 px, radius 14 px, 0 px metadata at 0 ms");
  CHECK(fabsf(GV_GRID_X - (GV_MX + 340.0f + 8.0f)) < 0.01f, "tdeep EPG column locked at 340 px gutter");

  onda2_now_ms += 70; /* 70 ms */
  gv_tdeep_state("ch-test", 1, 260.0f, &name_a);
  gv_mux_state("ch-test", 1, &rad, &mh, &ma);
  CHECK(fabsf(name_a) < 0.01f, "tdeep name remains faded out through 80 ms delay");
  CHECK(fabsf(ma) < 0.01f, "muXrC metadata stays faded out until 70 ms delay");

  onda2_now_ms += 50; /* 120 ms */
  float w120 = gv_tdeep_state("ch-test", 1, 260.0f, &name_a);
  float h120 = gv_mux_state("ch-test", 1, &rad, &mh, &ma);
  CHECK(w120 > 56.0f && w120 < 260.0f && name_a > 0.0f && name_a < 1.0f, "tdeep easing out + name fading at 120 ms");
  CHECK(h120 > 68.0f && h120 < 106.0f && rad > 14.0f && rad < 16.0f && mh > 0.0f && mh < 24.0f && ma > 0.0f && ma < 1.0f,
        "muXrC expanding 68->106, radius 14->16, metadata 0->24 after 70 ms");

  onda2_now_ms += 120; /* 240 ms */
  float w240 = gv_tdeep_state("ch-test", 1, 260.0f, &name_a);
  float h240 = gv_mux_state("ch-test", 1, &rad, &mh, &ma);
  CHECK(fabsf(w240 - 260.0f) < 0.1f && fabsf(name_a - 1.0f) < 0.01f, "tdeep settles open target with full name alpha at 240 ms");
  CHECK(fabsf(h240 - 106.0f) < 0.1f && fabsf(rad - 16.0f) < 0.01f && fabsf(mh - 24.0f) < 0.1f && fabsf(ma - 1.0f) < 0.01f,
        "muXrC settles at 106 px, radius 16 px, 24 px metadata at 240 ms");

  /* Blur closes tdeep in 180 ms ease-in down to 48 px */
  gv_tdeep_state("ch-test", 0, 260.0f, &name_a);
  onda2_now_ms += 90;
  float wc90 = gv_tdeep_state("ch-test", 0, 260.0f, &name_a);
  CHECK(wc90 < 260.0f && wc90 > 48.0f && fabsf(name_a) < 0.01f, "tdeep closes via ease-in mid-transition");
  onda2_now_ms += 90;
  float wc180 = gv_tdeep_state("ch-test", 0, 260.0f, &name_a);
  CHECK(fabsf(wc180 - 48.0f) < 0.1f, "tdeep closes to 48 px at 180 ms");

  /* muXrC Favorites chip expansion: 35 -> open_w in 360 ms, text fade 140 ms after 70 ms */
  memset(gv_mux_fav, 0, sizeof gv_mux_fav);
  float ftxt_a = 0;
  float fw0 = gv_mux_fav_state("fav-1", 1, 180.0f, &ftxt_a);
  CHECK(fabsf(fw0 - 35.0f) < 0.1f && fabsf(ftxt_a) < 0.01f, "muXrC favorite chip starts at 35 px");
  onda2_now_ms += 70;
  gv_mux_fav_state("fav-1", 1, 180.0f, &ftxt_a);
  CHECK(fabsf(ftxt_a) < 0.01f, "muXrC favorite text waits 70 ms");
  onda2_now_ms += 140; /* 210 ms */
  float fw210 = gv_mux_fav_state("fav-1", 1, 180.0f, &ftxt_a);
  CHECK(fw210 > 35.0f && fw210 <= 180.0f && fabsf(ftxt_a - 1.0f) < 0.01f, "muXrC favorite text fades in over 140 ms");
  onda2_now_ms += 150; /* 360 ms */
  float fw360 = gv_mux_fav_state("fav-1", 1, 180.0f, &ftxt_a);
  CHECK(fabsf(fw360 - 180.0f) < 0.1f, "muXrC favorite chip completes expansion at 360 ms");

  /* nDtHm: Cards 70 -> 302 px in 280 ms + 43.2%/56.8% split + 28 px drawer slide + 160 ms scrim */
  memset(gv_nd_card, 0, sizeof gv_nd_card);
  float c0 = gv_nd_card_state("nd-1", 1);
  CHECK(fabsf(c0 - 70.0f) < 0.1f, "nDtHm card starts at 70 px");
  onda2_now_ms += 140;
  float c140 = gv_nd_card_state("nd-1", 1);
  CHECK(c140 > 70.0f && c140 < 302.0f, "nDtHm card eases mid-expansion at 140 ms");
  onda2_now_ms += 140;
  float c280 = gv_nd_card_state("nd-1", 1);
  CHECK(fabsf(c280 - 302.0f) < 0.1f, "nDtHm card expands to 302 px at 280 ms");

  g5ui_open("cartoes");
  gv_zone = 6; gv_card = 0; gv_lin = 0; gv_side_open = 0; gv_side = 0; gv_side_t = 0;
  for (int f = 0; f < 10; f++) { onda2_now_ms += 40; g5ui_draw(); }
  /* Check 43.2% / 56.8% preview rect inside expanded card */
  cap_reset();
  g5ui_draw();
  int found_prev_split = 0;
  float expect_pw = GV_MW * 0.568f - 24.0f;
  float expect_px = GV_MX + GV_MW * 0.432f + 12.0f;
  for (int i = 0; i < n_cap_cor; i++) {
    if (fabsf(cap_cors[i].r.w - expect_pw) < 1.5f && fabsf(cap_cors[i].r.x - expect_px) < 1.5f)
      found_prev_split = 1;
  }
  CHECK(found_prev_split, "nDtHm expanded card splits 43.2% info / 56.8% preview");

  /* Check 28 px drawer slide & 160 ms scrim */
  gv_side_enter();
  onda2_now_ms += 45;
  cap_reset();
  g5ui_draw();
  CHECK(saw_drawer_xform && cap_drawer_xform.x >= -28.0f && cap_drawer_xform.x < 0.0f,
        "nDtHm drawer slides within 28 px range");
  gv_side_leave();
  gv_go("opcoes");
  gv_veu_raw = 0.0f;
  for (int f = 0; f < 4; f++) { onda2_now_ms += 40; g5ui_draw(); }
  CHECK(fabsf(gv_veu_t - 1.0f) < 0.02f, "nDtHm scrim completes fade at 160 ms");
  gv_voltar();

  /* Reduced motion jumps immediately */
  anim_politica_reduzida = 1;
  float wr = gv_tdeep_state("ch-red", 1, 240.0f, &name_a);
  float hr = gv_mux_state("ch-red", 1, &rad, &mh, &ma);
  float cr = gv_nd_card_state("ch-red", 1);
  CHECK(fabsf(wr - 240.0f) < 0.1f && fabsf(hr - 106.0f) < 0.1f && fabsf(cr - 302.0f) < 0.1f,
        "Reduced motion completes tdeep, muXrC, nDtHm immediately");
  anim_politica_reduzida = 0;
}

static void test_progressive_and_transparent_overlay(void) {
  /* Progressive EPG: channels & hero draw while EPG loading, then update smoothly. */
  epg_teste_limpar();
  for (int i = 0; i < nCanais; i++) canais[i].epg = -1;
  g5ui_open("grade");
  gv_zone = 0; gv_lin = 0; gv_snap_force = 1; gv_snapshot();
  cap_reset();
  g5ui_draw();
  CHECK(gv_match == 6 && gv_n == 6 && saw_text("Globo News"),
        "Progressive guide renders channels immediately before EPG finishes");

  seed_xmltv();
  onda2_now_ms += 300;
  gv_snapshot();
  cap_reset();
  g5ui_draw();
  CHECK(saw_text("Jornal das Dez"), "Progressive guide populates EPG programmes smoothly once ready");

  /* Transparent overlay mode over live video */
  guia_overlay_completo_abrir(1);
  CHECK(guia_overlay_aberta() == 1 && guia_overlay_transparente() == 1,
        "guia_overlay_completo_abrir opens translucent full-guide overlay");
  cap_reset();
  g5ui_draw();
  CHECK(n_cap_cor > 0 && cap_cors[0].alpha < 0.8f && cap_cors[0].alpha > 0.4f,
        "Transparent guide overlay draws translucent backdrop over live video");
  CHECK(saw_text(i18n("Ao vivo atrás do guia")), "Transparent guide preview shows live-behind indicator");

  /* Toggle via 't' shortcut & Back closes overlay */
  ajustes_definir_guia_transparente(0);
  send_key(SDLK_t, 0, SDL_KEYDOWN);
  CHECK(ajustes_guia_transparente() == 1, "Shortcut 't' enables transparent guide mode");
  send_key(SDLK_ESCAPE, 0, SDL_KEYDOWN); /* opens sidebar */
  send_key(SDLK_ESCAPE, 0, SDL_KEYDOWN); /* closes sidebar */
  send_key(SDLK_ESCAPE, 0, SDL_KEYDOWN); /* exits overlay */
  CHECK(!guia_overlay_aberta(), "Back closes translucent full-guide overlay cleanly");
}

static void test_smart_pin_and_recents(void) {
  /* Clean slate for profile 1 & 2 */
  perfis_definir_ativo(1);
  guia_rec_sessao_zerar_interno_();
  guia_fixar_id("ch-disc", 0);
  CHECK(guia_canal_reproducoes("ch-disc") == 0, "Profile 1 starts with 0 play counts");

  guia_registrar_reproducao("ch-disc");
  guia_registrar_reproducao("ch-disc");
  CHECK(!guia_sugerir_fixar("ch-disc"), "Smart pin does not suggest below 3 plays");
  guia_registrar_reproducao("ch-disc");
  CHECK(guia_canal_reproducoes("ch-disc") == 3 && guia_sugerir_fixar("ch-disc") == 1,
        "Smart pin suggests unpinned channel after >= 3 plays");

  guia_registrar_reproducao("ch-bbc1");
  int rec[8], nr = guia_canais_recentes(rec, 8);
  CHECK(nr == 2 && !strcmp(canais[rec[0]].id, "ch-bbc1") && !strcmp(canais[rec[1]].id, "ch-disc"),
        "Recent channels list tracks MRU order");

  /* Render dock when focused on ch-disc -> see "Fixar canal recorrente?", activate 1410 */
  g5ui_open("grade");
  gv_filtrar("", "grade");
  for (int i = 0; i < gv_n; i++) if (!strcmp(gv_ch[i].id, "ch-disc")) { gv_lin = gv_off + i; break; }
  gv_zone = 0;
  cap_reset();
  g5ui_draw();
  CHECK(saw_text(i18n("Fixar canal recorrente?")), "Smart pin banner displays for focused >=3x unpinned channel");
  focus = 1410; gv_activate(); gv_snapshot();
  CHECK(guia_e_favorito("ch-disc") && !guia_sugerir_fixar("ch-disc") && gv_npins >= 1,
        "Activating smart pin fixes channel to top pins");

  /* Recent channels filter */
  gv_filtrar(GV_RECENT, "grade");
  CHECK(gv_match == 2 && !strcmp(gv_ch[0].id, "ch-bbc1"), "GV_RECENT filter shows recent channels in MRU order");
  gv_filtrar("", "grade");

  /* Profile isolation */
  perfis_definir_ativo(2);
  CHECK(guia_canal_reproducoes("ch-disc") == 0 && !guia_sugerir_fixar("ch-disc"),
        "Profile 2 play counts and smart pin suggestions remain isolated from profile 1");
  perfis_definir_ativo(1);
}

static void test_hybrid_epg_and_override(void) {
  /* Tier classification */
  CHECK(epg_canal_tier(0, EPG_M_ID) == EPG_TIER_PUBLICO, "epg_canal_tier reports EPG_TIER_PUBLICO for empty fonte");
  CHECK(epg_canal_tier(0, EPG_M_MANUAL) == EPG_TIER_MANUAL, "epg_canal_tier reports EPG_TIER_MANUAL for manual match");
  CHECK(epg_canal_tier(-1, EPG_M_NENHUM) == EPG_TIER_NENHUM, "epg_canal_tier reports EPG_TIER_NENHUM for -1");

  char fn[80];
  int t = guia_canal_epg_tier("ch-globonews", fn, sizeof fn);
  CHECK(t == EPG_TIER_PUBLICO, "guia_canal_epg_tier reports EPG_TIER_PUBLICO for matched public channel");

  /* Open canal-opcoes on ch-disc (unmatched initially) and override via epg_sugerir */
  g5ui_open("grade");
  for (int i = 0; i < gv_n; i++) if (!strcmp(gv_ch[i].id, "ch-disc")) { gv_lin = gv_off + i; break; }
  gv_zone = 0;
  gv_go("canal-opcoes");
  cap_reset();
  g5ui_draw();
  /* Bind ch-disc manually to "altglobo.br" */
  guia_epg_manual_definir("ch-disc", "", "altglobo.br");
  CHECK(guia_canal_epg_tier("ch-disc", fn, sizeof fn) == EPG_TIER_MANUAL,
        "Manual EPG override switches tier to EPG_TIER_MANUAL and persists per profile");

  /* Test UI candidate selection & auto restore */
  for (int i = 0; i < gv_n; i++) if (!strcmp(gv_ch[i].id, "ch-sportv2")) { gv_lin = gv_off + i; break; }
  gv_go("canal-opcoes");
  g5ui_draw();
  CHECK(gv_epg_nsug >= 1, "canal-opcoes populates real epg_sugerir() candidates");
  if (gv_epg_nsug >= 1) {
    focus = 1927; gv_activate();
    CHECK(guia_canal_epg_tier("ch-sportv2", fn, sizeof fn) == EPG_TIER_MANUAL,
          "Activating suggestion candidate 1927 binds manual EPG");
    gv_go("canal-opcoes"); focus = 1930; gv_activate();
    CHECK(guia_canal_epg_tier("ch-sportv2", fn, sizeof fn) == EPG_TIER_PUBLICO,
          "Activating 1930 restores automatic EPG tier");
  }
  gv_go("grade");
}

static void test_multiview_quick_audio_and_hold_guard(void) {
  g5ui_open("multiview-2");
  memset(mv_items, 0, sizeof mv_items);
  snprintf(mv_items[0].id, sizeof mv_items[0].id, "ch-globonews");
  snprintf(mv_items[0].name, sizeof mv_items[0].name, "BR | Globo News FHD");
  snprintf(mv_items[1].id, sizeof mv_items[1].id, "ch-sportv2");
  snprintf(mv_items[1].name, sizeof mv_items[1].name, "[BR] SporTV 2 4K");
  mv_main = 0; mv_count = 2; mv_ok_held = 0;
  focus = 1; nav = -1;

  /* Held OK key repeat MUST NOT switch main audio or accidentally activate 852 */
  send_key(SDLK_RETURN, 1, SDL_KEYDOWN);
  CHECK(mv_main == 0 && !strcmp(screen, "multiview-2"),
        "Held OK key repeat ignores tile activation and leaves audio untouched");
  focus = 852;
  go("multiview-slot"); mv_target = 1;
  send_key(SDLK_RETURN, 1, SDL_KEYDOWN);
  CHECK(mv_main == 0, "Held OK key repeat cannot accidentally activate Main Audio in modal");
  send_key(SDLK_RETURN, 0, SDL_KEYUP);
  send_key(SDLK_ESCAPE, 0, SDL_KEYDOWN);
  CHECK(!strcmp(screen, "multiview-2") && mv_main == 0, "Close slot modal after release");

  /* Fresh short OK opens modal */
  focus = 1;
  send_key(SDLK_RETURN, 0, SDL_KEYDOWN);
  send_key(SDLK_RETURN, 0, SDL_KEYUP);
  CHECK(!strcmp(screen, "multiview-slot") && mv_target == 1,
        "Fresh short OK opens multiview-slot modal (Fullscreen/Replace/Remove)");
  send_key(SDLK_ESCAPE, 0, SDL_KEYDOWN);

  /* Quick audio switch ('A') switches focused playing tile audio immediately */
  focus = 1;
  send_key(SDLK_a, 0, SDL_KEYDOWN);
  CHECK(!strcmp(screen, "multiview-2") && mv_main == 1,
        "Quick audio key 'a' switches main audio directly on focused playing tile");
}

static void fmt_utc(time_t t, char *out, size_t n) {
  struct tm tm_v;
  gmtime_r(&t, &tm_v);
  strftime(out, n, "%Y%m%d%H%M%S +0000", &tm_v);
}

static void test_overlapping_epg_dedup(void) {
  time_t now = time(NULL);
  time_t b0 = now - (now % 1800);
  char s1a[32], s1b[32], s2a[32], s2b[32], s3a[32], s3b[32];
  fmt_utc(b0 - 600, s1a, sizeof s1a);
  fmt_utc(b0 + 3000, s1b, sizeof s1b);
  fmt_utc(b0 + 60, s2a, sizeof s2a);
  fmt_utc(b0 + 3660, s2b, sizeof s2b);
  fmt_utc(b0 + 2400, s3a, sizeof s3a);
  fmt_utc(b0 + 6000, s3b, sizeof s3b);

  char xml[4096];
  snprintf(xml, sizeof xml,
    "<tv>"
    "<channel id=\"globonews.br\"><display-name>Globo News</display-name></channel>"
    "<programme start=\"%s\" stop=\"%s\" channel=\"globonews.br\">"
      "<title>Annabelle 2</title><desc>Horror movie</desc></programme>"
    "<programme start=\"%s\" stop=\"%s\" channel=\"globonews.br\">"
      "<title>Annabelle 2</title><desc></desc></programme>"
    "<programme start=\"%s\" stop=\"%s\" channel=\"globonews.br\">"
      "<title>Next Movie</title><desc>Action film</desc></programme>"
    "</tv>",
    s1a, s1b, s2a, s2b, s3a, s3b);
  assert(epg_xml_processar(xml) >= 1);
  for (int i = 0; i < nCanais; i++) canais[i].epg = -1;

  g5ui_open("grade");
  gv_filtrar("", "grade");
  gv_tdesl = 0;
  gv_snap_force = 1;
  gv_snapshot();

  GVCh *ch = NULL;
  for (int i = 0; i < gv_n; i++) {
    if (!strcmp(gv_ch[i].id, "ch-globonews")) { ch = &gv_ch[i]; break; }
  }
  CHECK(ch != NULL && ch->np == 2,
        "Overlapping same-title XMLTV programmes deduplicate to 2 clean cells");
  if (ch && ch->np == 2) {
    CHECK(!strcmp(ch->p[0].titulo, "Annabelle 2") &&
          !strcmp(ch->p[1].titulo, "Next Movie") &&
          ch->p[0].fim <= ch->p[1].ini,
          "Distinct overlapping programmes clamp cleanly with zero overlap");
  }

  EpgProg nx = {0};
  CHECK(guia_programa_proximo("ch-globonews", b0, 0, &nx) && !strcmp(nx.titulo, "Next Movie"),
        "Hero Next: guia_programa_proximo skips shifted overlapping duplicate");
  if (ch && ch->np == 2) {
    CHECK(gv_proximo_apos("ch-globonews", &ch->p[0], &nx) && !strcmp(nx.titulo, "Next Movie"),
          "Hero Next: gv_proximo_apos returns next distinct show after clamped programme");
  }
}

static void test_dvr_and_edremoto_ui(void) {
  dvr_reiniciar_estado();
  edremoto_reiniciar_estado();

  g5ui_open("grade");
  gv_filtrar("", "grade");
  gv_zone = 0;
  for (int i = 0; i < gv_n; i++) if (!strcmp(gv_ch[i].id, "ch-globonews")) { gv_lin = gv_off + i; break; }

  /* 1) Schedule and cancel programme from channel options sheet (1916) */
  GVCh *fc = gv_focus();
  EpgProg *fp = gv_prog(fc);
  assert(fc && fp);
  time_t pini = fp->ini;
  gv_go("opcoes");
  focus = 1916;
  gv_activate();
  CHECK(dvr_agendado("ch-globonews", pini) == 1, "Option 1916 schedules DVR recording");

  gv_go("opcoes");
  focus = 1916;
  gv_activate();
  CHECK(dvr_agendado("ch-globonews", pini) == 0, "Option 1916 cancels existing DVR recording");

  /* 2) DVR list sheet opens & draws cleanly */
  gv_go("dvr-lista");
  cap_reset();
  g5ui_draw();
  CHECK(saw_text(i18n("Gravações e DVR")), "DVR sheet renders scheduled/recorded header");
  gv_voltar();
  CHECK(!strcmp(screen, "grade"), "Back exits DVR sheet to grade");

  /* 3) Remote Phone Editor 48h apply -> guide rename, hide, reorder + UI sheet */
  char code[16] = "";
  time_t exp = 0;
  assert(edremoto_gerar_codigo(code, sizeof code, &exp));
  char batch[512];
  snprintf(batch, sizeof batch,
    "{\"code\":\"%s\",\"edits\":["
    "{\"id\":\"ch-sportv2\",\"ordem\":0},"
    "{\"id\":\"ch-bbc1\",\"nome\":\"BBC One Clean\",\"ordem\":1},"
    "{\"id\":\"ch-rtp1\",\"oculto\":true,\"ordem\":2},"
    "{\"id\":\"ch-globonews\",\"ordem\":3}"
    "]}", code);
  assert(edremoto_aplicar_lote(batch, 1));
  gv_snap_force = 1;
  gv_snapshot();

  int pos_sp = -1, pos_gn = -1, seen_rtp = 0;
  char disp_bbc[160] = "";
  for (int i = 0; i < gv_n; i++) {
    if (!strcmp(gv_ch[i].id, "ch-sportv2")) pos_sp = i;
    if (!strcmp(gv_ch[i].id, "ch-globonews")) pos_gn = i;
    if (!strcmp(gv_ch[i].id, "ch-rtp1")) seen_rtp = 1;
    if (!strcmp(gv_ch[i].id, "ch-bbc1")) gv_nome_disp(&gv_ch[i], disp_bbc, sizeof disp_bbc);
  }
  CHECK(pos_sp >= 0 && pos_gn >= 0 && pos_sp < pos_gn,
        "Remote editor reorder moves ch-sportv2 ahead of ch-globonews in guide");
  CHECK(!seen_rtp, "Remote editor hide excludes ch-rtp1 from guide");
  CHECK(!strcmp(disp_bbc, "BBC One Clean"), "Remote editor rename overrides guide display name");

  gv_edremoto_abrir();
  cap_reset();
  g5ui_draw();
  CHECK(!strcmp(screen, "edremoto-tv") && saw_text(i18n("Editor remoto pelo celular")) && saw_text(code),
        "Remote editor sheet displays 48h code cleanly");
  gv_voltar();
  CHECK(!strcmp(screen, "grade"), "Back exits Remote Editor sheet cleanly");
  CHECK(edremoto_ativo() == 0, "Back from Remote Editor expires its logical session");

  /* 4) Footer D-pad navigation reaches Phone editor (92) cleanly without wrapping past end */
  gv_zone = 4;
  gv_chipi = 0;
  for (int i = 0; i < 12; i++) send_key(SDLK_RIGHT, 0, SDL_KEYDOWN);
  CHECK(gv_chipi == 92, "Footer RIGHT clamps on Phone editor chip (92) instead of wrapping");
  send_key(SDLK_LEFT, 0, SDL_KEYDOWN);
  CHECK(gv_chipi == 91, "Footer LEFT moves from Phone editor (92) to Recordings (91)");
  gv_zone = 0;

  dvr_reiniciar_estado();
  edremoto_reiniciar_estado();
}

int main(void) {
  static char tmpDir[] = "/tmp/nuvio-guia-onda2-XXXXXX";
  const char *dir = getenv("NUVIO_DADOS");
  assert(SDL_Init(SDL_INIT_TIMER) == 0);
  if (!dir || !dir[0]) {
    assert(mkdtemp(tmpDir) != NULL);
    dir = tmpDir;
    setenv("NUVIO_DADOS", dir, 1);
  }
  dados_iniciar(dir);
  ajustes_dir(dir);
  context();
  seed_channels();
  seed_xmltv();

  test_clean_names();
  test_idklf_and_motion();
  test_progressive_and_transparent_overlay();
  test_smart_pin_and_recents();
  test_hybrid_epg_and_override();
  test_multiview_quick_audio_and_hold_guard();
  test_overlapping_epg_dedup();
  test_dvr_and_edremoto_ui();

  SDL_Quit();
  printf("guia_onda2: %d failures\n", failures);
  return failures ? 1 : 0;
}
