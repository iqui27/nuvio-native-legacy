/* Fluxo 05 · Trilha 1D: Esportes (E-01..03, E-05..07), Match Center (C-01..08)
 * e contratos de movimento T0/T0b/T0b-R/T1..T3/T5/T6/T7 via src/f05_mov.h. */
#define ESPOLIR_IMPLEMENTED 1
#include "esportes_casar.h"
#define GS_CARD_W ((GV_MW-48)/3)
#define GS_CARD_STEP (GS_CARD_W+24)

/* --- Shared NV_* token & material helpers (0 hex literals, 0 blur in Solid) --- */
static void gs_cor(GfxRect r, float raioPx, unsigned tok, float a) {
  if (r.w <= 0.0f || r.h <= 0.0f || a <= 0.002f) return;
  gfx_cor(r, raioPx / r.h, GFX_TOK_RGB(tok), GFX_TOK_A(tok) * a);
}
static void gs_anel(GfxRect r, float raioPx, float esp, unsigned tok, float a) {
  if (r.w <= 0.0f || r.h <= 0.0f || a <= 0.002f) return;
  gfx_anel(r, raioPx / r.h, esp, GFX_TOK_RGB(tok), GFX_TOK_A(tok) * a);
}
static void gs_sombra(GfxRect r, float raioPx, float a) {
  if (r.w <= 0.0f || r.h <= 0.0f || a <= 0.002f) return;
  gfx_sombra_sob((GfxRect){r.x - 16.0f, r.y - 4.0f, r.w + 32.0f, r.h + 30.0f},
                 1.0f, 0.0f, 0.5f, GFX_TOK_RGB(NV_C_FLOW00_SHADOW),
                 GFX_TOK_A(NV_C_FLOW00_SHADOW) * a, r, raioPx, a);
}
static void gs_material_modal(GfxRect r, float raioPx, float a) {
  if (r.w <= 0.0f || r.h <= 0.0f || a <= 0.002f) return;
  if (ajustes_vidro()) {
    if (!gfx_vidro_fosco_efetivo()) gs_cor(r, raioPx, NV_C_FLOW00_HERO_SCRIM_90, a);
    gfx_vidro_material(r, raioPx / r.h, GFX_VIDRO_DENS_MODAL, a);
    gs_cor(r, raioPx, NV_C_GLASS_MODAL, a);
  } else {
    gs_cor(r, raioPx, NV_C_GLASS_SOLID, a);
  }
  gs_anel(r, raioPx, (float)NV_BORDER_FLOW00_HAIRLINE, NV_C_STROKE_SOFT, a);
}
static void gs_material_solido(GfxRect r, float raioPx, float a) {
  if (r.w <= 0.0f || r.h <= 0.0f || a <= 0.002f) return;
  gs_sombra(r, raioPx, a);
  gs_cor(r, raioPx, NV_C_PANEL, a);
  gs_anel(r, raioPx, (float)NV_BORDER_FLOW00_HAIRLINE, NV_C_STROKE_SOFT, a);
}
static void gs_tx(TxtEstilo st, const char *s, unsigned tok, float x, float y, float maxw) {
  if (!s || !*s || maxw < 8.0f) return;
  TxtLinha l = txt_linha_corta_bruta(st, s, GFX_TOK_BYTES(tok), 255, maxw);
  txt_desenhar_alpha(l, x, y, GFX_TOK_A(tok));
}
static float gs_pill_btn_w(const char *txt, const char *icon) {
  TxtLinha l = txt_linha_bruta(TXT_ILHA_CORPO, txt ? txt : "", 255, 255, 255, 255);
  return ceilf((float)l.w) + ((icon && *icon) ? 74.0f : 48.0f);
}
static float gs_sheet_btn_w(const char *txt, const char *icon) {
  TxtLinha l = txt_linha_bruta(TXT_ILHA_CORPO, txt ? txt : "", 255, 255, 255, 255);
  return ceilf((float)l.w) + ((icon && *icon) ? 66.0f : 36.0f);
}
/* Clock + divider + avatar pair pinned inside T5/T6 islands (always alpha 1). */
static void gs_relogio_ilha(float dir, float yc, float a) {
  char hh[16];
  hora_tela_t(hh, sizeof hh, time(NULL));
  float og = gfx_opacidade_grupo;
  gfx_opacidade_grupo = a;
  float av = 36.0f, pad = 22.0f, gap = 14.0f, hw = 64.0f;
  float ax = dir - pad - av;
  float fx = ax - gap - 1.0f;
  float hx = fx - gap - hw;
  TxtLinha hl = txt_linha_bruta(TXT_ILHA_NOME, hh, GFX_TOK_BYTES(NV_C_GLASS_FG), 255);
  txt_desenhar(hl, hx + fmaxf(0.0f, hw - (float)hl.w) * 0.5f, yc - (float)hl.h * 0.5f);
  gs_cor((GfxRect){fx, yc - 10.0f, 1.0f, 20.0f}, 0.0f, NV_C_GLASS_DIVIDER, 1.0f);
  menu_avatar_d21(ax, yc - av * 0.5f, av, a);
  gfx_opacidade_grupo = og;
}

static int gs_choosing;
static float gs_scroll, gs_scroll_v, gs_grid_row, gs_grid_v;
static char gs_grid_page[48];
static int gs_shelf_offset[6];
static float gs_shelf_scroll[6], gs_shelf_velocity[6];
static int gs_shelf_ids[6][ESP_MAX_EVENTOS], gs_shelf_n[6];
static int gs_agenda_ids[4], gs_agenda_n, gs_hero_idx, gs_hero_prev = -1;
static int gs_sport = -1, gs_league = -1, gs_page;

enum {
  GS_ORIGEM_OUTRO = 0,
  GS_ORIGEM_HUB_HERO = 1,
  GS_ORIGEM_HUB_AGENDA = 2,
  GS_ORIGEM_COMP = 3
};

typedef struct {
  char page[48], query[140];
  int focus, offset, sport, league, comp_tab, origin_kind;
  char event_id[100], event_liga[80], event_mod[32];
  char league_id[80], league_name[160];
  char media_channel[128];
} GSStep;
static GSStep gs_history[12];
static int gs_depth;

/* 1,3 MiB: alocado na primeira coleta de Esportes (gs_collect), antes de gs_n
 * deixar de ser 0. Toda leitura e guardada por gs_n ou por ids tirados dele. */
static EspEvento *gs_games, gs_selected;
static int gs_n, gs_indices[ESP_MAX_FILEIRAS], gs_count, gs_article;
static Uint32 gs_refresh;
static int gs_started;
static unsigned gs_revision = ~0u;
static char gs_collection_page[48], gs_collection_query[140], gs_collection_league[80];
static int gs_collection_sport = -2, gs_collection_myteams = -1;
static time_t gs_collection_minute;
static SDL_Keycode gs_key;
static Uint32 gs_repeat_at;

static char gs_hub_league[80], gs_hub_league_name[160], gs_picker_query[140];
static int gs_picker_open, gs_picker_col, gs_picker_sport, gs_picker_league, gs_picker_opener_focus;
static unsigned gs_picker_gen;
static int gs_picker_req_sport;
static F05Ilha gs_picker_ilha;
static GfxRect gs_picker_origem = {1690.0f, 31.0f, 182.0f, 58.0f};

static F05Ilha gs_ajustes_ilha;
static GfxRect gs_ajustes_origem = {1690.0f, 31.0f, 182.0f, 58.0f};
static int gs_ajustes_ligas[4], gs_ajustes_nligas;
static int gs_so_meus_times;

/* Suppress background header clock/avatar while E-02 or E-03 island is open (F05-P0-02). */
static int gs_ilha_aberta(void) {
  return gs_picker_open || gs_picker_ilha.ativa || !strcmp(screen, "esportes-ajustes");
}

static int gs_watch_sheet_mode;
static char gs_watch_active_id[128];
static char gs_watch_pending_id[128];
static char gs_watch_pending_name[200];
static int gs_watch_pending_close;
static int gs_watch_pending_stale_fail;
static char gs_watch_pending_stale_id[128];
static int gs_watch_keep_after_fail;
static GfxRect gs_watch_preview_rect = {1152.0f, 324.0f, 720.0f, 405.0f};

static void gs_watch_clear_pending(void) {
  gs_watch_pending_id[0] = 0;
  gs_watch_pending_name[0] = 0;
  gs_watch_pending_close = 0;
  gs_watch_pending_stale_fail = 0;
  gs_watch_pending_stale_id[0] = 0;
}

/* E-05..E-07 Competition page + T7 transition state */
static EspLiga gs_comp_league;
static int gs_comp_tab; /* 0 Jogos, 1 Ao vivo, 2 Proximos, 3 Resultados, 4 Chave/Tabela */
static int gs_comp_sel_idx;
static char gs_comp_loaded_id[80];
static int gs_comp_loaded_sport = -1;
typedef struct {
  int ativo, desde_hub, reverso, mesma_fonte, aguardando_t6;
  double t_ms, dur_ms;
  double origem_a_hub, origem_a_comp;
  EspEvento hero_prev;
  int tem_hero_prev;
  char prev_liga_nome[160];
} GST7;
static GST7 gs_t7;

static void gs_cards_clear(void);
static void gs_hub_draw_backdrop_only(void);
static void gs_hub_agenda_sync(void);
static void gs_hub_draw_hero_card(const EspEvento *e, GfxRect heroR, float alpha, int spoiler, int interactive);
static void gs_picker_abrir(int opener_focus, int sport, int start_col);
static void gs_picker_fechar(void);
static void gs_watch_abrir(const EspEvento *ev, GfxRect previewRect);
static int gs_watch_id_match(const char *a, const char *b);
static void gs_watch_sync_active(void);
static int gs_live(int nth, const char **id, const char **name, const char **group);
static int gs_sport_id(const char *id);

/* Shared video/artwork preview renderer: reuses single live session by moving
 * only the rectangle when channel matches; otherwise draws venue art cleanly. */
static void gs_preview_desenhar(GfxRect film, const EspEvento *e, int sport, float alpha,
                                float radPx, int show_mute, int show_expand, int show_channel_tag) {
  if (film.w <= 0.0f || film.h <= 0.0f || alpha <= 0.005f) return;
  float og = gfx_opacidade_grupo;
  gfx_opacidade_grupo = og * alpha;
  float rad = radPx / fmaxf(1.0f, film.h);
  gs_sombra(film, radPx, 0.9f);
  gs_cor(film, radPx, NV_C_SOLID_INFO, 1.0f);

  int vivo = 0;
  if (player_mini_no_guia_ativo() && guia_preview_no_ar()) {
    char cid[128] = "";
    const char *playingId = player_id_canal();
    if (playingId && playingId[0] && e) {
      if ((gs_watch_active_id[0] && gs_watch_id_match(gs_watch_active_id, playingId)) ||
          (espcasar_resolver_canal_preferido(e, cid, sizeof cid, NULL, 0, NULL, 0) &&
           gs_watch_id_match(cid, playingId))) {
        vivo = 1;
      }
    }
  }

  if (vivo) {
    player_mini_guia_preencher(1);
    player_mini_no_guia(film.x, film.y, film.w, film.h);
    gfx_furo_raio(film, rad);
  } else {
    GfxRecorteAnt fa = gfx_recorte_dentro(film.x, film.y, film.w, film.h);
#ifdef F05_SHOT_PREVIEW
    /* SDL headless não tem plano de vídeo. A moldura e os controles são os reais. */
    if(gs_preview_fixture)gfx_arte_cover(film,gs_preview_fixture,gs_preview_fixture_asp,radPx,0,1);
    else
#endif
    esportesui_fundo(film, sport >= 0 ? sport : 0, 1);
    gs_cor((GfxRect){film.x, film.y + film.h * 0.55f, film.w, film.h * 0.45f},
           0.0f, NV_C_FLOW00_TITLE_SCRIM, 0.72f);
    gfx_recorte_voltar(fa);
  }
  gs_anel(film, radPx, (float)NV_BORDER_FLOW00_HAIRLINE, NV_C_STROKE_SOFT, 0.85f);

  if (show_mute) {
    GfxRect mr = {film.x + film.w - 52.0f, film.y + 18.0f, 34.0f, 34.0f};
    gs_cor(mr, 17.0f, NV_C_FLOW00_MEDIA_LABEL_SCRIM, 1.0f);
    gfx_icone((GfxRect){mr.x + 8.0f, mr.y + 8.0f, 18.0f, 18.0f}, "aj_volume-x", GFX_TOK_RGBA(NV_C_GLASS_FG));
  }
  if (show_expand) {
    GfxRect er = {film.x + film.w - 52.0f, film.y + film.h - 52.0f, 34.0f, 34.0f};
    gs_cor(er, 17.0f, NV_C_FLOW00_MEDIA_LABEL_SCRIM, 1.0f);
    gfx_icone((GfxRect){er.x + 8.0f, er.y + 8.0f, 18.0f, 18.0f}, "aj_maximize-2", GFX_TOK_RGBA(NV_C_GLASS_FG));
  }
  (void)show_channel_tag;
  gfx_opacidade_grupo = og;
}

static void gs_reset(void) {
  gs_choosing = 0;
  gs_cards_clear();
  if (gs_started) esportesui_fechar();
  gs_started = gs_depth = gs_page = gs_n = gs_count = 0;
  gs_sport = gs_league = -1;
  gs_scroll = gs_scroll_v = gs_grid_row = gs_grid_v = 0;
  gs_grid_page[0] = 0;
  memset(gs_shelf_offset, 0, sizeof gs_shelf_offset);
  memset(gs_shelf_scroll, 0, sizeof gs_shelf_scroll);
  memset(gs_shelf_velocity, 0, sizeof gs_shelf_velocity);
  gs_revision = ~0u;
  gs_collection_page[0] = 0;
  gs_collection_league[0] = 0;
  gs_collection_sport = -2;
  gs_collection_myteams = -1;
  gs_key = 0;
  gs_hub_league[0] = 0;
  gs_hub_league_name[0] = 0;
  gs_picker_query[0] = 0;
  gs_picker_open = gs_picker_col = gs_picker_sport = gs_picker_league = gs_picker_opener_focus = 0;
  gs_picker_gen = 0;
  gs_picker_req_sport = -1;
  memset(&gs_picker_ilha, 0, sizeof gs_picker_ilha);
  memset(&gs_ajustes_ilha, 0, sizeof gs_ajustes_ilha);
  gs_ajustes_nligas = 0;
  gs_so_meus_times = 0;
  gs_watch_sheet_mode = 0;
  gs_watch_active_id[0] = 0;
  gs_watch_clear_pending();
  gs_watch_keep_after_fail = 0;
  memset(&gs_comp_league, 0, sizeof gs_comp_league);
  gs_comp_tab = 0;
  gs_comp_sel_idx = 0;
  gs_comp_loaded_id[0] = 0;
  gs_comp_loaded_sport = -1;
  memset(&gs_t7, 0, sizeof gs_t7);
}

static const char *gs_sections[] = {"Ao vivo / Jogos de hoje", "Meus times", "Próximos jogos", "Resultados", "Por liga", "Notícias"};
static const char *gs_icons[] = {"aj_activity", "aj_star", "aj_calendar", "aj_trophy", "aj_rows-3", "aj_scroll-text"};
static const char *gs_pages[] = {"esportes-hoje", "esportes-favoritos", "esportes-proximos", "esportes-resultados", "esportes-modalidades", "esportes-noticias"};
static int gs_team_arrow(SDL_Keycode k);

static void gs_follow_toggle(const EspEvento *e) {
  if (!esportes_seguir_jogo(e, !esportes_segue_jogo(e))) glem_aviso_curto(i18n("Não foi possível salvar"));
  esportes_seguir_lembretes();
  gs_revision = ~0u;
}

static void gs_start(void) {
  g5ui_sports_follow(gs_follow_toggle, esportes_segue_jogo);
  if (gs_started) return;
  esportesui_iniciar();
  gs_started = 1;
  esportes_noticias_pedir(0);
}

static void gs_ajustes_montar_ligas(void) {
  gs_ajustes_nligas = 0;
  for (int k = 0; k < esportes_catalogo_n() && gs_ajustes_nligas < 4; k++) {
    const EspLiga *l = esportes_catalogo_liga(k);
    int m = esportes_catalogo_modalidade(k);
    if (!l || !esportes_habilitado(m)) continue;
    gs_ajustes_ligas[gs_ajustes_nligas++] = k;
  }
}

static void gs_open(const char *page) {
  if (gs_depth < 12) {
    GSStep *s = &gs_history[gs_depth++];
    memset(s, 0, sizeof *s);
    snprintf(s->page, sizeof s->page, "%s", screen);
    snprintf(s->query, sizeof s->query, "%s", query);
    s->focus = focus;
    s->offset = gs_page;
    s->sport = gs_sport;
    s->league = gs_league;
    s->comp_tab = gs_comp_tab;
    snprintf(s->league_id, sizeof s->league_id, "%s", gs_comp_league.id);
    snprintf(s->league_name, sizeof s->league_name, "%s", gs_comp_league.nome);
  }
  gs_page = 0;
  query[0] = 0;
  gs_watch_sheet_mode = 0;
  gv_go(page);
  gv_zone = 0;
  if (!strcmp(page, "esportes-ajustes")) {
    gs_ajustes_origem = (GfxRect){1690.0f, 31.0f, 182.0f, 58.0f};
    f05_ilha_iniciar_abrir(&gs_ajustes_ilha, gv_reduzir_movimento());
    gs_ajustes_montar_ligas();
    focus = gs_ajustes_nligas > 0 ? 2050 : 2036;
  } else if (!strcmp(page, "esportes-onde-assistir")) {
    focus = 2040;
  } else if (!strcmp(page, "esportes-liga")) {
    focus = 3110;
  } else {
    focus = 2020;
  }
}

static int gs_evento_voltar(void);
static void gs_collect(void);
static void gs_comp_collect_eventos(int out[ESP_MAX_EVENTOS], int *nOut, int tab);

static void gs_t7_reverter(void) {
  if (!gs_t7.ativo || gs_t7.reverso) return;
  double p = gs_t7.dur_ms > 0.0 ? f05_sat(gs_t7.t_ms / gs_t7.dur_ms) : 1.0;
  gs_t7.origem_a_hub = 1.0 - p;
  gs_t7.origem_a_comp = p;
  gs_t7.reverso = 1;
  gs_t7.t_ms = 0.0;
  gs_t7.dur_ms = gv_reduzir_movimento() ? F05_DUR_REDUZIDO_MS : 160.0;
}

static void gs_back_pop(void) {
  if (gs_depth) {
    GSStep s = gs_history[--gs_depth];
    if (gv_overlay()) gv_voltar();
    if (!strcmp(screen, "esportes-ajustes")) gs_ajustes_ilha.ativa = 0;
    if (!strcmp(screen, "esportes-onde-assistir")) {
      gs_watch_clear_pending();
      gs_watch_keep_after_fail = 0;
    }
    gs_watch_sheet_mode = 0;
    if (strcmp(screen, s.page)) {
      if (gv_overlay_nome(s.page) && gs_depth) {
        snprintf(gv_pagina, sizeof gv_pagina, "%s", gs_history[gs_depth - 1].page);
      }
      gv_go(s.page);
    }
    focus = s.focus;
    gs_page = s.offset;
    gs_sport = s.sport;
    gs_league = s.league;
    gs_comp_tab = s.comp_tab;
    snprintf(query, sizeof query, "%s", s.query);
    if (!strcmp(screen, "esportes-liga") && s.league_id[0]) {
      snprintf(gs_comp_league.id, sizeof gs_comp_league.id, "%s", s.league_id);
      snprintf(gs_comp_league.nome, sizeof gs_comp_league.nome, "%s", s.league_name);
    }
    if (!strcmp(screen, "esportes-ligas")) gs_choosing = 0;
    if (strcmp(screen, "esportes-ligas") || !gs_hub_league[0]) {
      if (strcmp(screen, "esportes-liga")) esportes_catalogo_iniciar(gs_sport, 0);
    }

    /* Resolve focus back by stable identity (event ID / league visibility). */
    gs_revision = ~0u;
    gs_collect();
    if (!strcmp(screen, "esportes-ligas")) {
      gs_hub_agenda_sync();
      if (s.event_id[0] && (s.origin_kind == GS_ORIGEM_HUB_AGENDA || (s.focus >= 3000 && s.focus < 3004))) {
        int found = -1;
        for (int i = 0; i < gs_agenda_n; i++) {
          const EspEvento *g = &gs_games[gs_agenda_ids[i]];
          if (!strcmp(g->id, s.event_id) && !strcmp(g->modalidade, s.event_mod) && !strcmp(g->ligaId, s.event_liga)) {
            found = i;
            break;
          }
        }
        if (found >= 0) focus = 3000 + found;
        else if (gs_agenda_n > 0) {
          int idx = s.focus >= 3000 ? s.focus - 3000 : 0;
          if (idx >= gs_agenda_n) idx = gs_agenda_n - 1;
          focus = 3000 + idx;
        } else focus = 2010;
      } else if (gs_agenda_n == 0 && (focus == 2060 || focus == 2061 || (focus >= 3000 && focus < 3004))) {
        focus = 2002; /* Keep clear path to Filters when active filter empties list */
      }
    } else if (!strcmp(screen, "esportes-liga")) {
      int evIds[ESP_MAX_EVENTOS], nEv = 0;
      gs_comp_collect_eventos(evIds, &nEv, 0);
      if (s.event_id[0] && s.focus >= 3140 && s.focus < 3144) {
        int found = -1;
        for (int i = 0; i < nEv && i < 4; i++) {
          const EspEvento *g = &gs_games[evIds[i]];
          if (!strcmp(g->id, s.event_id) && !strcmp(g->modalidade, s.event_mod) && !strcmp(g->ligaId, s.event_liga)) {
            found = i;
            break;
          }
        }
        if (found >= 0) focus = 3140 + found;
        else if (nEv > 0) focus = 3140 + (s.focus - 3140 < nEv ? s.focus - 3140 : (nEv > 4 ? 3 : nEv - 1));
        else focus = 3110 + gs_comp_tab;
      }
      /* If user hid current competition in E-03, keep focus valid on picker/tabs. */
      if (gs_sport >= 0 && gs_comp_league.id[0] && !esportes_liga_habilitada(gs_sport, gs_comp_league.id)) {
        focus = 3100;
      }
    } else if (s.event_id[0] && s.focus >= 2200 && s.focus < 2206) {
      int found = -1;
      for (int i = 0; i < gs_n; i++) {
        if (!strcmp(gs_games[i].id, s.event_id) && !strcmp(gs_games[i].modalidade, s.event_mod) &&
            !strcmp(gs_games[i].ligaId, s.event_liga)) {
          found = i;
          break;
        }
      }
      if (found >= 0) {
        gs_page = found / 3;
        focus = 2200 + found - gs_page * 3;
      } else if (gs_n > 0) {
        int clamped = s.offset * 3 + (s.focus - 2200);
        if (clamped >= gs_n) clamped = gs_n - 1;
        gs_page = clamped / 3;
        focus = 2200 + clamped - gs_page * 3;
      } else {
        focus = 2020;
      }
    }
  } else {
    gs_page = 0;
    gs_sport = -1;
    gs_hub_league[0] = 0;
    gs_hub_league_name[0] = 0;
    query[0] = 0;
    gv_go(!strcmp(screen, "esportes-ligas") ? "grade" : "esportes-ligas");
  }
}

static void gs_back(void) {
  if (gs_picker_open) {
    gs_picker_fechar();
    return;
  }
  if (gs_evento_voltar()) return;
  if (!strcmp(screen, "esportes-liga") && gs_t7.ativo && gs_t7.desde_hub && !gs_t7.reverso) {
    gs_t7_reverter();
    return;
  }
  if (!strcmp(screen, "esportes-ajustes")) {
    f05_ilha_iniciar_fechar(&gs_ajustes_ilha, gv_reduzir_movimento());
  }
  gs_back_pop();
}

static int gs_contains_str(const char *s, const char *q) {
  char a[1800], b[140];
  if (!q || !q[0]) return 1;
  busca_normalizar(s, a, sizeof a);
  busca_normalizar(q, b, sizeof b);
  return strstr(a, b) != NULL;
}
static int gs_contains(const char *s) { return gs_contains_str(s, query); }
static int gs_visible(int m, const char *id) { return esportes_habilitado(m) && esportes_liga_habilitada(m, id); }
static int gs_sport_id(const char *id) {
  for (int i = 0; i < esportes_modalidades_n(); i++)
    if (!strcmp(esportes_modalidade(i)->id, id)) return i;
  return -1;
}
static int gs_today(time_t t) {
  struct tm a, b;
  time_t now = time(NULL);
  return localtime_r(&t, &a) && localtime_r(&now, &b) && a.tm_year == b.tm_year && a.tm_yday == b.tm_yday;
}
static int gs_accept(const EspEvento *e) {
  if (!e) return 0;
  int m = gs_sport_id(e->modalidade);
  if (!esportes_habilitado(m) ||
      (strcmp(screen, "esportes-favoritos") && !esportes_liga_habilitada(m, e->ligaId)) ||
      (!gs_contains(e->nome) && !gs_contains(e->liga))) return 0;
  if (gs_so_meus_times && strcmp(screen, "esportes-favoritos") && !esportes_segue_evento(e)) return 0;
  if (!strcmp(screen, "esportes-ligas") && gs_hub_league[0] && strcmp(e->ligaId, gs_hub_league)) return 0;
  if (!strcmp(screen, "esportes-ligas") && gs_sport >= 0 && m != gs_sport) return 0;
  if (!strcmp(screen, "esportes-liga") && gs_comp_league.id[0] && strcmp(e->ligaId, gs_comp_league.id)) return 0;
  if (!strcmp(screen, "esportes-hoje")) return e->estado == 1 || gs_today(e->inicio);
  if (!strcmp(screen, "esportes-proximos")) return e->estado == 0 && e->inicio > time(NULL);
  if (!strcmp(screen, "esportes-resultados")) return e->estado == 2;
  if (!strcmp(screen, "esportes-favoritos")) return esportes_segue_evento(e) &&
    (e->estado == 1 || (e->estado == 0 && e->inicio >= time(NULL) - 6 * 3600));
  return 1;
}
static int gs_order(const void *a, const void *b) {
  const EspEvento *x = a, *y = b;
  int xs = x->estado == 1 ? 0 : x->estado == 0 ? 1 : x->estado == 2 ? 2 : 3;
  int ys = y->estado == 1 ? 0 : y->estado == 0 ? 1 : y->estado == 2 ? 2 : 3;
  if (xs != ys) return xs < ys ? -1 : 1;
  int xf = esportes_segue_evento(x), yf = esportes_segue_evento(y);
  if (xf != yf) return xf ? -1 : 1;
  if (x->inicio != y->inicio) return x->estado == 2 && y->estado == 2 ? (x->inicio > y->inicio ? -1 : 1) : (x->inicio < y->inicio ? -1 : 1);
  int k = strcmp(x->modalidade, y->modalidade);
  if (k) return k;
  k = strcmp(x->ligaId, y->ligaId);
  return k ? k : strcmp(x->id, y->id);
}
static void gs_add(const EspEvento *e) {
  if (!gs_accept(e)) return;
  for (int i = 0; i < gs_n; i++)
    if (!strcmp(gs_games[i].id, e->id) && !strcmp(gs_games[i].ligaId, e->ligaId) && !strcmp(gs_games[i].modalidade, e->modalidade)) return;
  if (gs_games && gs_n < ESP_MAX_EVENTOS) gs_games[gs_n++] = *e;
}
static void gs_collect(void) {
  char selected[100] = "", sport[32] = "", league[80] = "";
  if (!gs_games) gs_games = calloc(ESP_MAX_EVENTOS, sizeof *gs_games);
  if (strcmp(gs_collection_page, screen)) gs_n = 0;
  int old = focus >= 2200 && focus < 2206 ? gs_page * 3 + focus - 2200 : -1;
  if (old >= 0 && old < gs_n) {
    snprintf(selected, sizeof selected, "%s", gs_games[old].id);
    snprintf(sport, sizeof sport, "%s", gs_games[old].modalidade);
    snprintf(league, sizeof league, "%s", gs_games[old].ligaId);
  }
  gs_n = gs_count = 0;
  if (!strcmp(screen, "esportes-favoritos")) {
    for (int i = 0; i < esportes_favoritos_n(); i++) gs_add(esportes_favoritos_evento(i));
    for (int i = 0; i < esportes_eventos_n(); i++) gs_add(esportes_evento(i));
    for (int i = 0; i < esportes_catalogo_n(); i++)
      for (int j = 0; j < esportes_catalogo_eventos_n(i); j++) gs_add(esportes_catalogo_evento(i, j));
    for (int i = 0; i < esportes_jogos_seguidos_n(); i++) gs_add(esportes_jogo_seguido(i));
  } else if (!strcmp(screen, "esportes-liga")) {
    for (int i = 0; i < esportes_eventos_n(); i++) gs_add(esportes_evento(i));
    for (int i = 0; i < esportes_catalogo_n(); i++) {
      const EspLiga *l = esportes_catalogo_liga(i);
      if (l && gs_comp_league.id[0] && !strcmp(l->id, gs_comp_league.id)) {
        for (int j = 0; j < esportes_catalogo_eventos_n(i); j++) gs_add(esportes_catalogo_evento(i, j));
      }
    }
  } else {
    for (int i = 0; i < esportes_catalogo_n(); i++) {
      const EspLiga *l = esportes_catalogo_liga(i);
      int m = esportes_catalogo_modalidade(i);
      int config = !strcmp(screen, "esportes-visibilidade");
      if (!l || (!config && !esportes_habilitado(m)) || (!config && gs_sport >= 0 && gs_sport != m)) continue;
      if ((esportes_liga_habilitada(m, l->id) || config) &&
          (gs_contains(l->nome) || gs_contains(esportes_modalidade(m)->nome))) gs_indices[gs_count++] = i;
      for (int e = 0; e < esportes_catalogo_eventos_n(i); e++) gs_add(esportes_catalogo_evento(i, e));
    }
    for (int i = 0; i < esportes_favoritos_n(); i++) gs_add(esportes_favoritos_evento(i));
    if (!strcmp(screen, "esportes-ligas")) {
      if (gs_hub_league[0]) for (int i = 0; i < esportes_eventos_n(); i++) gs_add(esportes_evento(i));
      for (int i = 0; i < esportes_jogos_seguidos_n(); i++) gs_add(esportes_jogo_seguido(i));
    }
  }
  if (gs_n > 1) qsort(gs_games, (size_t)gs_n, sizeof *gs_games, gs_order);
  memset(gs_shelf_n, 0, sizeof gs_shelf_n);
  for (int i = 0; i < gs_n; i++) {
    const EspEvento *e = &gs_games[i];
    if (e->estado == 1) gs_shelf_ids[0][gs_shelf_n[0]++] = i;
    if (esportes_segue_evento(e)) gs_shelf_ids[1][gs_shelf_n[1]++] = i;
    if (e->estado == 0 && e->inicio > time(NULL)) gs_shelf_ids[2][gs_shelf_n[2]++] = i;
    if (e->estado == 2) gs_shelf_ids[3][gs_shelf_n[3]++] = i;
  }
  gs_shelf_n[4] = gs_count;
  gs_shelf_n[5] = esportes_noticias_n();
  if (selected[0]) {
    for (int i = 0; i < gs_n; i++) {
      if (!strcmp(selected, gs_games[i].id) && !strcmp(sport, gs_games[i].modalidade) && !strcmp(league, gs_games[i].ligaId)) {
        if (i < gs_page * 3 || i >= gs_page * 3 + 6) gs_page = i / 3;
        focus = 2200 + i - gs_page * 3;
        break;
      }
    }
  }
  gs_revision = esportes_revisao();
  gs_collection_sport = gs_sport;
  gs_collection_myteams = gs_so_meus_times;
  gs_collection_minute = time(NULL) / 60;
  snprintf(gs_collection_page, sizeof gs_collection_page, "%s", screen);
  snprintf(gs_collection_query, sizeof gs_collection_query, "%s", query);
  snprintf(gs_collection_league, sizeof gs_collection_league, "%s",
           !strcmp(screen, "esportes-liga") ? gs_comp_league.id : gs_hub_league);
}
static void gs_prepare(void) {
  const char *curLig = !strcmp(screen, "esportes-liga") ? gs_comp_league.id : gs_hub_league;
  if (gs_revision != esportes_revisao() || strcmp(gs_collection_page, screen) ||
      strcmp(gs_collection_query, query) || gs_collection_sport != gs_sport ||
      gs_collection_myteams != gs_so_meus_times ||
      strcmp(gs_collection_league, curLig) || gs_collection_minute != time(NULL) / 60) gs_collect();
}

static int gs_team_recent_form(const char *teamNome, char out[5]) {
  if (!teamNome || !teamNome[0]) return 0;
  char norm[128] = "";
  busca_normalizar(teamNome, norm, sizeof norm);
  if (!norm[0]) return 0;

  typedef struct { time_t ini; char res; } FormRec;
  FormRec recs[64];
  char seenIds[64][80];
  int nr = 0, nSeen = 0;

  for (int pass = 0; pass < 2; pass++) {
    int total = pass == 0 ? gs_n : esportes_eventos_n();
    for (int i = 0; i < total && nr < 64; i++) {
      const EspEvento *g = pass == 0 ? &gs_games[i] : esportes_evento(i);
      if (!g || g->estado != 2 || g->nParticipantes < 2) continue;
      if (!g->participantes[0].pontos[0] || !g->participantes[1].pontos[0]) continue;
      char *e0 = NULL, *e1 = NULL;
      long p0 = strtol(g->participantes[0].pontos, &e0, 10);
      long p1 = strtol(g->participantes[1].pontos, &e1, 10);
      if (e0 == g->participantes[0].pontos || e1 == g->participantes[1].pontos) continue;
      if (p0 < 0 || p1 < 0) continue;
      if (g->id[0]) {
        int dup = 0;
        for (int s = 0; s < nSeen; s++) if (!strcmp(seenIds[s], g->id)) { dup = 1; break; }
        if (dup) continue;
      }
      int side = -1;
      for (int p = 0; p < 2; p++) {
        char pn[128] = "";
        busca_normalizar(g->participantes[p].nome, pn, sizeof pn);
        if (pn[0] && !strcmp(pn, norm)) { side = p; break; }
      }
      if (side < 0) continue;
      long myPts = side == 0 ? p0 : p1;
      long opPts = side == 0 ? p1 : p0;
      recs[nr].ini = g->inicio;
      recs[nr].res = myPts > opPts ? 'V' : (myPts < opPts ? 'D' : 'E');
      nr++;
      if (g->id[0] && nSeen < 64) snprintf(seenIds[nSeen++], sizeof seenIds[0], "%s", g->id);
    }
  }

  for (int i = 1; i < nr; i++) {
    FormRec key = recs[i];
    int j = i - 1;
    while (j >= 0 && recs[j].ini > key.ini) {
      recs[j + 1] = recs[j];
      j--;
    }
    recs[j + 1] = key;
  }
  int start = nr > 5 ? nr - 5 : 0;
  int n = 0;
  for (int i = start; i < nr && n < 5; i++) out[n++] = recs[i].res;
  return n;
}

static void gs_draw_form_badges(const char *res, int n, float x, float y, float sz, float gap, float rad) {
  for (int i = 0; i < n; i++) {
    GfxRect br = {x + (float)i * (sz + gap), y, sz, sz};
    char ch[2] = {res[i], 0};
    unsigned fillTok = res[i] == 'V' ? NV_C_STATUS_GREEN
                     : res[i] == 'D' ? NV_C_STATUS_RED : NV_C_GLASS_SEG_ON;
    unsigned txtTok = res[i] == 'V' ? NV_C_STATUS_GREEN
                    : res[i] == 'D' ? NV_C_STATUS_RED : NV_C_GLASS_FG_88;
    float fillA = (res[i] == 'E') ? 0.85f : 0.22f;
    float brdA = (res[i] == 'E') ? 0.75f : 0.55f;
    gs_cor(br, rad, fillTok, fillA);
    gs_anel(br, rad, 1.0f, res[i] == 'E' ? NV_C_STROKE_SOFT : fillTok, brdA);
    TxtLinha l = txt_linha_bruta(TXT_G16B, ch, GFX_TOK_BYTES(txtTok), 255);
    txt_desenhar(l, br.x + (br.w - (float)l.w) * 0.5f, br.y + (br.h - (float)l.h) * 0.5f);
  }
}

#include "guiav5_evento.inc"

static int gs_watch_id_match(const char *a, const char *b) {
  if (!a || !a[0] || !b || !b[0]) return 0;
  if (!strcmp(a, b)) return 1;
  const char *ga = guia_canal_grupo_id(a);
  const char *gb = guia_canal_grupo_id(b);
  return ga && gb && ga[0] && !strcmp(ga, gb);
}

static int gs_watch_player_confirmed(char *outId, size_t cap) {
  if (outId && cap) outId[0] = 0;
  if (!(player_aberto() || player_mini_no_guia_ativo())) return 0;
  if (video_falhou() || player_carregando() || !video_pronto()) return 0;
  const char *pid = player_id_canal();
  if (!pid || !pid[0]) return 0;
  if (outId && cap) snprintf(outId, cap, "%s", pid);
  return 1;
}

static void gs_watch_restore_focus_active(void) {
  if (!gs_watch_active_id[0]) return;
  for (int j = 0; j < gs_watch_n && j < 4; j++) {
    if (gs_watch_id_match(gs_watch[j].id, gs_watch_active_id)) {
      focus = 2040 + j;
      return;
    }
  }
}

/* Strictly decouples confirmed active playback (gs_watch_active_id) from
 * focused menu selection and enqueued pending requests (gs_watch_pending_id). */
static void gs_watch_sync_active(void) {
  char playing[128] = "";
  int confirmed = gs_watch_player_confirmed(playing, sizeof playing);

  if (gs_watch_pending_id[0]) {
    if (confirmed && gs_watch_id_match(playing, gs_watch_pending_id)) {
      snprintf(gs_watch_active_id, sizeof gs_watch_active_id, "%s", gs_watch_pending_id);
      espcasar_preferir_canal(&gs_selected, -1, gs_watch_pending_id, gs_watch_pending_name);
      gs_watch_revision = 0;
      int doClose = gs_watch_pending_close;
      gs_watch_clear_pending();
      gs_watch_keep_after_fail = 0;
      glem_aviso_curto(i18n("Canal vinculado"));
      if (doClose && !strcmp(screen, "esportes-onde-assistir")) gs_back();
      return;
    }
    if (!video_falhou()) {
      gs_watch_pending_stale_fail = 0;
      gs_watch_pending_stale_id[0] = 0;
      /* Enqueued / loading: preserve prior active channel until player confirms. */
      return;
    }
    if (gs_watch_pending_stale_fail) {
      const char *cur = player_id_canal();
      if (!(cur && cur[0] &&
            gs_watch_id_match(cur, gs_watch_pending_id) &&
            !gs_watch_id_match(cur, gs_watch_pending_stale_id))) {
        /* Residual failure from previous attempt: keep new pending request alive. */
        return;
      }
    }
    gs_watch_clear_pending();
    gs_watch_keep_after_fail = 1;
    glem_aviso_curto(i18n("Não foi possível salvar"));
    if (!strcmp(screen, "esportes-onde-assistir") && gs_watch_sheet_mode) {
      gs_watch_restore_focus_active();
    }
    return;
  }

  if (gs_watch_keep_after_fail) {
    if (video_falhou()) return;
    gs_watch_keep_after_fail = 0;
  }

  if (!confirmed) {
    gs_watch_active_id[0] = 0;
    return;
  }
  for (int j = 0; j < gs_watch_n; j++) {
    if (gs_watch_id_match(gs_watch[j].id, playing)) {
      snprintf(gs_watch_active_id, sizeof gs_watch_active_id, "%s", gs_watch[j].id);
      return;
    }
  }
  gs_watch_active_id[0] = 0;
}

static void gs_watch_abrir(const EspEvento *ev, GfxRect previewRect) {
  if (!ev) return;
  gs_selected = *ev;
  gs_watch_preview_rect = previewRect;
  gs_watch_n = gs_watch_cursor = 0;
  gs_watch_revision = guia_busca_revisao();
  gs_watch_epg = epg_revisao();
  gs_watch_clear_pending();
  gs_watch_keep_after_fail = 0;
  gs_watch_step();

  /* Initial focus prefers confirmed active channel, else preferred channel, else row 0.
   * gs_watch_active_id is ONLY populated by gs_watch_sync_active() from real playback. */
  gs_open("esportes-onde-assistir");
  gs_watch_sheet_mode = 1;
  int focusIdx = 0;
  char prefId[128] = "";
  const char *targetFocusId = gs_watch_active_id[0] ? gs_watch_active_id
    : (espcasar_resolver_canal_preferido(ev, prefId, sizeof prefId, NULL, 0, NULL, 0) ? prefId : "");
  for (int j = 0; j < gs_watch_n && j < 4; j++) {
    if (targetFocusId[0] && gs_watch_id_match(gs_watch[j].id, targetFocusId)) {
      focusIdx = j;
      break;
    }
  }
  focus = 2040 + focusIdx;
}

/* --- E-02 Sport & League Picker in Clock Island (T6: (48,28,940,920)) ---
 * Product decision: NEVER moves the E-05 preview (1152,324,720,405) and never
 * dims the preview. Clock & avatar travel inside the Island at alpha 1. */
static int gs_picker_sports(int out[16]) {
  int n = 0;
  for (int m = 0; m < esportes_modalidades_n() && n < 16; m++)
    if (esportes_habilitado(m)) out[n++] = m;
  return n;
}
static int gs_picker_leagues(int sport, int out[64]) {
  int n = 0;
  for (int k = 0; k < esportes_catalogo_n() && n < 64; k++) {
    const EspLiga *l = esportes_catalogo_liga(k);
    int m = esportes_catalogo_modalidade(k);
    if (!l || m != sport || !esportes_liga_habilitada(m, l->id)) continue;
    if (gs_contains_str(l->nome, gs_picker_query)) out[n++] = k;
  }
  return n;
}
static void gs_picker_monogram(const char *nome, char out[8]) {
  int n = 0;
  const unsigned char *s = (const unsigned char *)(nome ? nome : "");
  while (*s && n < 3) {
    while (*s && *s == ' ') s++;
    if (!*s) break;
    out[n++] = (char)toupper(*s);
    while (*s && *s != ' ') s++;
  }
  out[n] = 0;
}

static GfxRect gs_picker_rect_atual(void) {
  GfxRect dest = {48.0f, 28.0f, 940.0f, 920.0f};
  double k = f05_ilha_caixa_frac(&gs_picker_ilha);
  return gs_mix_rect(gs_picker_origem, dest, k);
}

static void gs_picker_abrir(int opener_focus, int sport, int start_col) {
  gs_picker_open = 1;
  gs_picker_opener_focus = opener_focus;
  gs_picker_col = start_col ? 1 : 0;
  gs_picker_sport = sport >= 0 ? sport : 0;
  gs_picker_league = 0;
  gs_picker_gen++;
  gs_picker_req_sport = gs_picker_sport;
  gs_picker_origem = (!strcmp(screen, "esportes-liga"))
                       ? (GfxRect){1515.0f, 31.0f, 334.0f, 58.0f}
                       : (GfxRect){1690.0f, 31.0f, 182.0f, 58.0f};
  f05_ilha_iniciar_abrir(&gs_picker_ilha, gv_reduzir_movimento());
  esportes_catalogo_iniciar(gs_picker_sport, 0);

  int spIds[16], nSp = gs_picker_sports(spIds);
  int lgIdx[64], nLg = gs_picker_leagues(gs_picker_sport, lgIdx);
  if (nLg > 0) {
    int bestLg = 0;
    for (int i = 0; i < nLg; i++) {
      if (esportes_catalogo_eventos_n(lgIdx[i]) > 0) { bestLg = i; break; }
    }
    if (bestLg >= 6) gs_picker_league = bestLg - 5;
    focus = start_col ? (3240 + (bestLg - gs_picker_league)) : 3200;
    if (!start_col) {
      for (int i = 0; i < nSp; i++) if (spIds[i] == gs_picker_sport) { focus = 3200 + i; break; }
    }
  } else {
    focus = 3200;
    for (int i = 0; i < nSp; i++) if (spIds[i] == gs_picker_sport) { focus = 3200 + i; break; }
  }
}

static void gs_picker_fechar(void) {
  if (!gs_picker_open) return;
  gs_picker_open = 0;
  f05_ilha_iniciar_fechar(&gs_picker_ilha, gv_reduzir_movimento());
  focus = gs_picker_opener_focus ? gs_picker_opener_focus : 2010;
}

static void gs_picker_draw(void) {
  if (!gs_picker_open && !gs_picker_ilha.ativa) return;
  f05_ilha_avancar(&gs_picker_ilha, (double)gv_dt * 1000.0);
  if (!gs_picker_open && !gs_picker_ilha.ativa) return;

  int regSaved = gv_reg;
  int ptrSaved = gd_sem_ponteiro;
  int interactive = gs_picker_open;
  if (!interactive) {
    /* First frame of exit: zero hitboxes on closing picker! */
    gv_reg = 0;
    gd_sem_ponteiro = 1;
  } else if (gv_reg) {
    num_focus = 0;
    ponteiro_camada();
  }

  float veuA = (float)f05_ilha_veu_alfa_atual(&gs_picker_ilha);
  float formaA = (float)f05_ilha_forma_alfa(&gs_picker_ilha);
  float contA = gs_picker_ilha.abrindo
                  ? (float)f05_ilha_conteudo_alfa_atual(&gs_picker_ilha)
                  : (gs_picker_ilha.reduzido
                       ? (float)f05_ilha_conteudo_alfa_atual(&gs_picker_ilha)
                       : (float)f05_ilha_t6_fechar_conteudo_alfa(gs_picker_ilha.origem_conteudo, gs_picker_ilha.t_ms));

  /* Scrim: on Competition page, NEVER cover or darken the fixed preview (1152,324,720,405)! */
  if (!strcmp(screen, "esportes-liga")) {
    GfxRect pv = {1152.0f, 324.0f, 720.0f, 405.0f};
    gs_cor((GfxRect){0.0f, 0.0f, NV_TELA_W, pv.y}, 0.0f, NV_C_FLOW00_HERO_SCRIM_65, veuA);
    gs_cor((GfxRect){0.0f, pv.y + pv.h, NV_TELA_W, NV_TELA_H - (pv.y + pv.h)}, 0.0f, NV_C_FLOW00_HERO_SCRIM_65, veuA);
    gs_cor((GfxRect){0.0f, pv.y, pv.x, pv.h}, 0.0f, NV_C_FLOW00_HERO_SCRIM_65, veuA);
    gs_cor((GfxRect){pv.x + pv.w, pv.y, NV_TELA_W - (pv.x + pv.w), pv.h}, 0.0f, NV_C_FLOW00_HERO_SCRIM_65, veuA);
  } else {
    gs_cor((GfxRect){0.0f, 0.0f, NV_TELA_W, NV_TELA_H}, 0.0f, NV_C_FLOW00_HERO_SCRIM_65, veuA);
  }

  GfxRect pr = gs_picker_rect_atual();
  float radPx = (float)NV_R_ISLAND;
  gs_sombra(pr, radPx, formaA);
  gs_material_modal(pr, radPx, formaA);

  /* Single clock + avatar pair travels inside Island at alpha 1 (never fades or duplicates). */
  gs_relogio_ilha(pr.x + pr.w, pr.y + 32.0f, 1.0f);

  if (contA > 0.01f && pr.w > 220.0f && pr.h > 140.0f) {
    float og = gfx_opacidade_grupo;
    gfx_opacidade_grupo = og * contA;
    GfxRecorteAnt clip = gfx_recorte_dentro(pr.x, pr.y, pr.w, pr.h);

    float px = pr.x + 28.0f;
    gs_tx(TXT_G28B, i18n("Esportes e ligas"), NV_C_GLASS_FG, px, pr.y + 18.0f, 520.0f);
    gs_cor((GfxRect){pr.x, pr.y + 66.0f, pr.w, 1.0f}, 0.0f, NV_C_GLASS_DIVIDER, 1.0f);

    int spIds[16], nSp = gs_picker_sports(spIds);
    int spShow = nSp > 6 ? 6 : nSp;
    int foundSp = 0;
    for (int i = 0; i < nSp; i++) if (spIds[i] == gs_picker_sport) { foundSp = 1; break; }
    if (!foundSp && nSp > 0) {
      gs_picker_sport = spIds[0];
      gs_picker_req_sport = gs_picker_sport;
    }

    /* Left column: Esportes cards (244 px wide, clean 19 px label with zero truncation) */
    gs_tx(TXT_ILHA_SUB, i18n("Esportes"), NV_C_GLASS_FG_66, px, pr.y + 84.0f, 240.0f);
    for (int i = 0; i < spShow; i++) {
      int m = spIds[i];
      const EspModalidade *mod = esportes_modalidade(m);
      int id = 3200 + i;
      int foc = interactive && gv_btn_foc(id);
      int sel = (gs_picker_sport == m);
      GfxRect sr = {px, pr.y + 118.0f + (float)i * 116.0f, 244.0f, 104.0f};
      gs_cor(sr, (float)NV_R_CARD, NV_C_SOLID_INFO, 1.0f);
      {
        GfxRecorteAnt ca = gfx_recorte_dentro(sr.x, sr.y, sr.w, sr.h);
        esportesui_fundo(sr, m, foc || sel);
        gs_cor((GfxRect){sr.x, sr.y + 42.0f, sr.w, sr.h - 42.0f}, 0.0f, NV_C_FLOW00_TITLE_SCRIM, 0.9f);
        gfx_recorte_voltar(ca);
      }
      if (foc) gv_linha_foco(sr, (float)NV_R_CARD, 1.0f);
      else gs_anel(sr, (float)NV_R_CARD, (float)NV_BORDER_FLOW00_HAIRLINE, NV_C_STROKE_SOFT, 0.8f);
      char icon[48];
      snprintf(icon, sizeof icon, "esp_%s", mod->id);
      gfx_icone((GfxRect){sr.x + 14.0f, sr.y + sr.h - 32.0f, 20.0f, 20.0f}, icon, GFX_TOK_RGBA(NV_C_GLASS_FG));
      gs_tx(TXT_ILHA_SEG, i18n(mod->nome), NV_C_GLASS_FG, sr.x + 40.0f, sr.y + sr.h - 34.0f,
            sr.w - (sel ? 78.0f : 50.0f));
      if (sel) {
        float ar, ag, ab;
        ajustes_acento(&ar, &ag, &ab);
        GfxRect ck = {sr.x + sr.w - 32.0f, sr.y + sr.h - 32.0f, 22.0f, 22.0f};
        gfx_cor(ck, 0.5f, ar, ag, ab, 1.0f);
        gfx_icone((GfxRect){ck.x + 4.0f, ck.y + 4.0f, 14.0f, 14.0f}, "aj_check", GFX_TOK_RGBA(NV_C_ACCENT_INK));
      }
      if (interactive) {
        ponteiro_alvo(sr.x, sr.y, sr.w, sr.h, point_focus, point_activate, id, 0);
        gv_registra(id, sr.x, sr.y, sr.w, sr.h);
      }
    }

    /* Right column: Sport banner + search + competition list */
    float lx = px + 266.0f;
    float lw = pr.w - (lx - pr.x) - 28.0f;
    int lgIdx[64], nLg = 0;
    /* Generation guard: only display leagues for the currently selected sport. */
    if (gs_picker_req_sport == gs_picker_sport) {
      nLg = gs_picker_leagues(gs_picker_sport, lgIdx);
    }

    const EspModalidade *selMod = esportes_modalidade(gs_picker_sport);
    GfxRect ban = {lx, pr.y + 84.0f, lw, 134.0f};
    gs_cor(ban, (float)NV_R_CARD, NV_C_SOLID_INFO, 1.0f);
    {
      GfxRecorteAnt ba = gfx_recorte_dentro(ban.x, ban.y, ban.w, ban.h);
      esportesui_fundo(ban, gs_picker_sport, 1);
      gs_cor((GfxRect){ban.x, ban.y, ban.w, ban.h}, 0.0f, NV_C_FLOW00_HERO_SCRIM_65, 0.78f);
      gfx_recorte_voltar(ba);
    }
    gs_tx(TXT_ILHA_TITULO, selMod ? i18n(selMod->nome) : i18n("Ligas"), NV_C_GLASS_FG, ban.x + 22.0f, ban.y + 28.0f, lw - 44.0f);
    {
      int totEv = 0;
      for (int i = 0; i < nLg; i++) totEv += esportes_catalogo_eventos_n(lgIdx[i]);
      char cntLbl[96];
      snprintf(cntLbl, sizeof cntLbl, "%d %s · %d %s",
               nLg, i18n(nLg == 1 ? "competição" : "competições"),
               totEv, i18n(totEv == 1 ? "partida" : "partidas"));
      gs_tx(TXT_ILHA_SUB, cntLbl, NV_C_GLASS_FG_88, ban.x + 22.0f, ban.y + 84.0f, lw - 44.0f);
    }

    gv_button(3239, gs_picker_query[0] ? gs_picker_query : i18n("Buscar competições"), "aj_search",
              lx, pr.y + 232.0f, lw, gs_picker_query[0] != 0, 1);

    int off = gs_picker_league;
    if (off < 0) off = 0;
    if (off > 0 && off >= nLg) off = nLg > 5 ? nLg - 5 : 0;
    gs_picker_league = off;
    for (int j = 0; j < 5 && off + j < nLg; j++) {
      int k = lgIdx[off + j];
      const EspLiga *l = esportes_catalogo_liga(k);
      if (!l) continue;
      int id = 3240 + j;
      int foc = interactive && gv_btn_foc(id);
      int sel = (!strcmp(screen, "esportes-liga") && !strcmp(gs_comp_league.id, l->id)) ||
                (!strcmp(screen, "esportes-ligas") && !strcmp(gs_hub_league, l->id));
      GfxRect rr = {lx, pr.y + 298.0f + (float)j * 98.0f, lw, 86.0f};
      if (foc) plrui_pilula_foco(gv_foco_folha(rr), 1.0f);
      else if (sel) gs_cor(rr, (float)NV_R_CARD, NV_C_GLASS_SEG_ON, 1.0f);
      else gs_cor(rr, (float)NV_R_CARD, NV_C_CARD_SOFT, 1.0f);

      gs_cor((GfxRect){rr.x + 14.0f, rr.y + 12.0f, 62.0f, 62.0f}, (float)NV_R_COMPACT, NV_C_SOLID_CHIP, 1.0f);
      if (l->logo[0]) {
        esportesui_logo(l->logo, gs_picker_sport, (GfxRect){rr.x + 20.0f, rr.y + 18.0f, 50.0f, 50.0f});
      } else {
        char mg[8];
        gs_picker_monogram(l->nome, mg);
        TxtLinha mgl = txt_linha_bruta(TXT_ILHA_NOME, mg, GFX_TOK_BYTES(NV_C_GLASS_FG), 255);
        txt_desenhar(mgl, rr.x + 14.0f + (62.0f - (float)mgl.w) * 0.5f, rr.y + 12.0f + (62.0f - (float)mgl.h) * 0.5f);
      }
      float cr, cg, cb;
      gv_tinta(foc, 0, &cr, &cg, &cb);
      TxtLinha nl = txt_linha_corta_bruta(TXT_ILHA_NOME, l->nome, (int)(cr * 255), (int)(cg * 255), (int)(cb * 255), 255, lw - 240.0f);
      txt_desenhar(nl, rr.x + 92.0f, rr.y + (rr.h - (float)nl.h) * 0.5f);

      int nEv = esportes_catalogo_eventos_n(k), nLive = 0;
      for (int e = 0; e < nEv; e++) {
        const EspEvento *ev = esportes_catalogo_evento(k, e);
        if (ev && ev->estado == 1) nLive++;
      }
      char evTxt[48];
      if (nLive > 0) snprintf(evTxt, sizeof evTxt, "%d %s", nLive, i18n("ao vivo"));
      else snprintf(evTxt, sizeof evTxt, "%d %s", nEv, i18n(nEv == 1 ? "partida" : "partidas"));
      TxtLinha el = txt_linha_bruta(TXT_ILHA_SUB, evTxt,
                                    nLive > 0 && !foc ? GFX_TOK_R(NV_C_STATUS_RED) * 255 : (int)(cr * 200),
                                    nLive > 0 && !foc ? GFX_TOK_G(NV_C_STATUS_RED) * 255 : (int)(cg * 200),
                                    nLive > 0 && !foc ? GFX_TOK_B(NV_C_STATUS_RED) * 255 : (int)(cb * 200), 255);
      txt_desenhar(el, rr.x + lw - 42.0f - (float)el.w, rr.y + (rr.h - (float)el.h) * 0.5f);
      gfx_icone((GfxRect){rr.x + lw - 32.0f, rr.y + (rr.h - 18.0f) * 0.5f, 18.0f, 18.0f},
                "aj_chevron-right", cr, cg, cb, 0.8f);
      if (interactive) {
        ponteiro_alvo(rr.x, rr.y, rr.w, rr.h, point_focus, point_activate, id, 0);
        gv_registra(id, rr.x, rr.y, rr.w, rr.h);
      }
    }
    if (!nLg) {
      gs_tx(TXT_ILHA_CORPO,
            i18n(esportes_catalogo_carregando() ? "Carregando…" : "Nenhuma competição encontrada."),
            NV_C_GLASS_FG_66, lx, pr.y + 314.0f, lw);
    }

    /* Footer hints (subtle keycaps) + Todas as competicoes (3290, dynamic width) */
    gs_cor((GfxRect){px, pr.y + pr.h - 82.0f, pr.w - 56.0f, 1.0f}, 0.0f, NV_C_GLASS_DIVIDER, 1.0f);
    {
      float fx = px, fy = pr.y + pr.h - 56.0f;
      const char *k1 = i18n("OK"), *l1 = i18n("Selecionar");
      const char *k2 = i18n("Voltar"), *l2 = i18n("Fechar");
      TxtLinha tk1 = txt_linha_bruta(TXT_G16B, k1, GFX_TOK_BYTES(NV_C_GLASS_FG), 255);
      GfxRect kc1 = {fx, fy, (float)tk1.w + 20.0f, 28.0f};
      gs_cor(kc1, 7.0f, NV_C_GLASS_KEY, 1.0f);
      gs_anel(kc1, 7.0f, 1.0f, NV_C_STROKE_SOFT, 0.8f);
      txt_desenhar(tk1, kc1.x + 10.0f, kc1.y + (kc1.h - (float)tk1.h) * 0.5f);
      fx += kc1.w + 10.0f;
      TxtLinha tl1 = txt_linha_bruta(TXT_ILHA_SUB, l1, GFX_TOK_BYTES(NV_C_GLASS_FG_66), 255);
      txt_desenhar(tl1, fx, fy + (28.0f - (float)tl1.h) * 0.5f);
      fx += (float)tl1.w + 20.0f;
      TxtLinha tk2 = txt_linha_bruta(TXT_G16B, k2, GFX_TOK_BYTES(NV_C_GLASS_FG), 255);
      GfxRect kc2 = {fx, fy, (float)tk2.w + 20.0f, 28.0f};
      gs_cor(kc2, 7.0f, NV_C_GLASS_KEY, 1.0f);
      gs_anel(kc2, 7.0f, 1.0f, NV_C_STROKE_SOFT, 0.8f);
      txt_desenhar(tk2, kc2.x + 10.0f, kc2.y + (kc2.h - (float)tk2.h) * 0.5f);
      fx += kc2.w + 10.0f;
      TxtLinha tl2 = txt_linha_bruta(TXT_ILHA_SUB, l2, GFX_TOK_BYTES(NV_C_GLASS_FG_66), 255);
      txt_desenhar(tl2, fx, fy + (28.0f - (float)tl2.h) * 0.5f);
    }
    {
      const char *allTxt = i18n("Todas as competições");
      float bwAll = fmaxf(266.0f, gs_pill_btn_w(allTxt, NULL));
      gv_button(3290, allTxt, NULL, pr.x + pr.w - 28.0f - bwAll, pr.y + pr.h - 68.0f, bwAll,
                !gs_hub_league[0] && gs_sport < 0 && strcmp(screen, "esportes-liga") != 0, 1);
    }

    gfx_recorte_voltar(clip);
    gfx_opacidade_grupo = og;
  }

  gv_reg = regSaved;
  gd_sem_ponteiro = ptrSaved;
}

static int gs_picker_arrow(SDL_Keycode k) {
  if (!gs_picker_open) return 0;
  int spIds[16], nSp = gs_picker_sports(spIds), spShow = nSp > 6 ? 6 : nSp;
  int lgIdx[64], nLg = gs_picker_leagues(gs_picker_sport, lgIdx);
  if (focus == 3290) {
    if (k == SDLK_UP) focus = nLg > 0 ? 3240 + (nLg - gs_picker_league > 5 ? 4 : nLg - gs_picker_league - 1) : 3239;
    else if (k == SDLK_LEFT && spShow > 0) focus = 3200;
    return 1;
  }
  if (focus == 3239) {
    if (k == SDLK_LEFT) {
      int si = 0;
      for (int i = 0; i < spShow; i++) if (spIds[i] == gs_picker_sport) { si = i; break; }
      focus = spShow > 0 ? 3200 + si : 3239;
    } else if (k == SDLK_DOWN) {
      focus = nLg > 0 ? 3240 : 3290;
    }
    return 1;
  }
  if (focus >= 3200 && focus < 3216) {
    int at = focus - 3200;
    if (k == SDLK_UP && at > 0) at--;
    else if (k == SDLK_DOWN && at + 1 < spShow) at++;
    else if (k == SDLK_RIGHT) {
      focus = nLg > 0 ? 3240 : 3239;
      return 1;
    }
    if (at < spShow && spIds[at] != gs_picker_sport) {
      gs_picker_sport = spIds[at];
      gs_picker_league = 0;
      gs_picker_gen++;
      gs_picker_req_sport = gs_picker_sport;
      esportes_catalogo_iniciar(gs_picker_sport, 0);
    }
    if (at < spShow) focus = 3200 + at;
    return 1;
  }
  if (focus >= 3240 && focus < 3246) {
    int at = gs_picker_league + (focus - 3240);
    if (k == SDLK_LEFT) {
      int si = 0;
      for (int i = 0; i < spShow; i++) if (spIds[i] == gs_picker_sport) { si = i; break; }
      focus = spShow > 0 ? 3200 + si : 3239;
      return 1;
    }
    if (k == SDLK_UP) {
      if (at == 0) { focus = 3239; return 1; }
      at--;
      if (at < gs_picker_league) gs_picker_league = at;
      focus = 3240 + (at - gs_picker_league);
      return 1;
    }
    if (k == SDLK_DOWN) {
      if (at + 1 < nLg) {
        at++;
        if (at >= gs_picker_league + 5) gs_picker_league = at - 4;
        focus = 3240 + (at - gs_picker_league);
      } else {
        focus = 3290;
      }
      return 1;
    }
    return 1;
  }
  focus = spShow > 0 ? 3200 : 3290;
  return 1;
}

static int gs_picker_activate(void) {
  if (!gs_picker_open) return 0;
  int spIds[16], nSp = gs_picker_sports(spIds);
  int lgIdx[64], nLg = gs_picker_leagues(gs_picker_sport, lgIdx);
  if (focus == 3290) {
    gs_sport = -1;
    gs_hub_league[0] = 0;
    gs_hub_league_name[0] = 0;
    gs_picker_query[0] = 0;
    gs_picker_fechar();
    if (!strcmp(screen, "esportes-liga")) {
      gs_back_pop();
    }
    esportes_catalogo_iniciar(-1, 0);
    gs_revision = ~0u;
    return 1;
  }
  if (focus == 3239) {
    input(5, "Buscar competições", gs_picker_query, 0);
    return 1;
  }
  if (focus >= 3200 && focus < 3216) {
    int at = focus - 3200;
    if (at < nSp) {
      gs_picker_sport = spIds[at];
      gs_picker_league = 0;
      gs_picker_gen++;
      gs_picker_req_sport = gs_picker_sport;
      esportes_catalogo_iniciar(gs_picker_sport, 0);
      nLg = gs_picker_leagues(gs_picker_sport, lgIdx);
      focus = nLg > 0 ? 3240 : 3239;
    }
    return 1;
  }
  if (focus >= 3240 && focus < 3246) {
    int at = gs_picker_league + (focus - 3240);
    if (at >= 0 && at < nLg) {
      int k = lgIdx[at];
      int m = esportes_catalogo_modalidade(k);
      const EspLiga *lp = esportes_catalogo_liga(k);
      if (lp) {
        EspLiga chosen = *lp; /* Deep copy before mutating indices or requesting. */
        int mesmaComp = (!strcmp(screen, "esportes-liga") && gs_sport == m && !strcmp(gs_comp_league.id, chosen.id));
        if (mesmaComp) {
          /* Reopening the same competition does NOT stack history; resets to Jogos. */
          gs_picker_open = 0;
          f05_ilha_iniciar_fechar(&gs_picker_ilha, gv_reduzir_movimento());
          gs_comp_tab = 0;
          focus = 3110;
          return 1;
        }
        int vindoHub = !strcmp(screen, "esportes-ligas");
        int red = gv_reduzir_movimento();

        /* Preserve history BEFORE changing sport/league indices! */
        if (vindoHub) {
          if (gs_depth < 12) {
            GSStep *st = &gs_history[gs_depth++];
            memset(st, 0, sizeof *st);
            snprintf(st->page, sizeof st->page, "%s", screen);
            snprintf(st->query, sizeof st->query, "%s", query);
            st->focus = gs_picker_opener_focus ? gs_picker_opener_focus : 2010;
            st->offset = gs_page;
            st->sport = gs_sport;
            st->league = gs_league;
          }
          memset(&gs_t7, 0, sizeof gs_t7);
          gs_t7.ativo = 1;
          gs_t7.desde_hub = 1;
          gs_t7.dur_ms = red ? F05_DUR_REDUZIDO_MS : 160.0;
          gs_hub_agenda_sync();
          if (gs_agenda_n > 0) {
            gs_t7.hero_prev = gs_games[gs_agenda_ids[gs_hero_idx]];
            gs_t7.tem_hero_prev = 1;
          }
        } else {
          memset(&gs_t7, 0, sizeof gs_t7);
          gs_t7.ativo = 1;
          gs_t7.desde_hub = 0;
          gs_t7.aguardando_t6 = !red;
          gs_t7.dur_ms = red ? F05_DUR_REDUZIDO_MS : 160.0;
          snprintf(gs_t7.prev_liga_nome, sizeof gs_t7.prev_liga_nome, "%s", gs_comp_league.nome);
        }

        gs_picker_open = 0;
        f05_ilha_iniciar_fechar(&gs_picker_ilha, red);

        gs_sport = m;
        gs_league = k;
        gs_comp_league = chosen;
        gs_comp_tab = 0;
        gs_comp_sel_idx = 0;
        if (strcmp(screen, "esportes-liga")) {
          gv_go("esportes-liga");
          gv_zone = 0;
        }
        focus = 3110; /* Jogos tab */

        /* Reuse loaded events without double-requesting when already loaded for this league. */
        if (gs_comp_loaded_sport != m || strcmp(gs_comp_loaded_id, chosen.id) != 0) {
          esportes_pedir_eventos(m, &gs_comp_league, 0);
          esportes_pedir_classificacao(m, &gs_comp_league);
          gs_comp_loaded_sport = m;
          snprintf(gs_comp_loaded_id, sizeof gs_comp_loaded_id, "%s", chosen.id);
        }
        gs_refresh = SDL_GetTicks();
        gs_revision = ~0u;
      }
    }
    return 1;
  }
  return 1;
}

/* --- E-05 / E-06 / E-07 Competition Page + T7 --- */
static int gs_comp_is_cup(const EspLiga *l) {
  if (!l) return 0;
  char lo[260];
  busca_normalizar(l->nome, lo, sizeof lo);
  if (strstr(lo, "cup") || strstr(lo, "copa") || strstr(lo, "taca") ||
      strstr(lo, "playoff") || strstr(lo, "knockout") || strstr(lo, "champions") ||
      strstr(lo, "libertadores") || strstr(lo, "europa")) return 1;
  busca_normalizar(l->id, lo, sizeof lo);
  if (strstr(lo, "cup") || strstr(lo, "copa") || strstr(lo, ".fa") || strstr(lo, "uefa")) return 1;
  return 0;
}

static void gs_comp_collect_eventos(int out[ESP_MAX_EVENTOS], int *nOut, int tab) {
  int n = 0;
  for (int i = 0; i < gs_n && n < ESP_MAX_EVENTOS; i++) {
    const EspEvento *e = &gs_games[i];
    if (tab == 1 && e->estado != 1) continue;
    if (tab == 2 && e->estado != 0) continue;
    if (tab == 3 && e->estado != 2) continue;
    out[n++] = i;
  }
  *nOut = n;
}

static void gs_comp_hold(int id, int unused) {
  (void)unused;
  int evIds[ESP_MAX_EVENTOS], nEv = 0;
  gs_comp_collect_eventos(evIds, &nEv, 0);
  int at = (id >= 3140 && id < 3144) ? (id - 3140) : gs_comp_sel_idx;
  if (at >= 0 && at < nEv) {
    focus = id;
    gs_watch_abrir(&gs_games[evIds[at]], (GfxRect){1152.0f, 324.0f, 720.0f, 405.0f});
  }
}

static void gs_comp_t7_avancar(void) {
  if (!gs_t7.ativo) return;
  if (gs_t7.aguardando_t6) {
    if (!gs_picker_ilha.ativa) gs_t7.aguardando_t6 = 0;
    else return;
  }
  if (gv_dt > 0.0f) {
    gs_t7.t_ms += (double)gv_dt * 1000.0;
    if (gs_t7.t_ms >= gs_t7.dur_ms) {
      gs_t7.t_ms = gs_t7.dur_ms;
      int eraRev = gs_t7.reverso;
      gs_t7.ativo = 0;
      gs_t7.reverso = 0;
      if (eraRev) gs_back_pop();
    }
  }
}

static void gs_comp_draw_stage_jogos(const int *tabIds, int nTab, int sport, int spoiler, GfxRect stage) {
  if (nTab <= 0) {
    gs_tx(TXT_ILHA_CORPO, i18n(esportes_carregando() ? "Carregando…" : "Nenhum resultado"),
          NV_C_GLASS_FG_66, stage.x, stage.y + 40.0f, stage.w);
    return;
  }
  const EspEvento *feat = &gs_games[tabIds[0]];
  char cid[128], cnome[160];
  const char *src = espcasar_resolver_canal_preferido(feat, cid, sizeof cid, cnome, sizeof cnome, NULL, 0)
                      ? cnome : (feat->nEmissoras ? feat->emissoras[0] : "");
  char meta[220];
  snprintf(meta, sizeof meta, "%s%s%s",
           i18n(feat->estado == 1 ? "Ao vivo" : feat->estado == 2 ? "Encerrado" : "Próximos"),
           src[0] ? " · " : "", src);
  gs_tx(TXT_ILHA_SUB, meta, NV_C_GLASS_FG_66, stage.x, stage.y, 460.0f);

  float ty = stage.y + 42.0f;
  if (feat->nParticipantes == 2) {
    for (int p = 0; p < 2; p++) {
      gs_team(&feat->participantes[p], sport, stage.x, ty + (float)p * 74.0f, 52.0f);
      gs_tx(TXT_ILHA_NOME, feat->participantes[p].nome, NV_C_GLASS_FG,
            stage.x + 68.0f, ty + (float)p * 74.0f + 10.0f, 340.0f);
      if (feat->estado != 0) {
        const char *pts = spoiler ? "–" : (feat->participantes[p].pontos[0] ? feat->participantes[p].pontos : "0");
        TxtLinha pl = txt_linha_bruta(TXT_TITULO2, pts, GFX_TOK_BYTES(NV_C_GLASS_FG), 255);
        txt_desenhar(pl, stage.x + 454.0f - (float)pl.w, ty + (float)p * 74.0f + 4.0f);
      }
    }
  } else {
    gs_tx(TXT_ILHA_NOME, feat->nome, NV_C_GLASS_FG, stage.x, ty + 16.0f, 450.0f);
  }

  char kick[24] = "";
  struct tm lt;
  if (localtime_r(&feat->inicio, &lt)) hora_tela(kick, sizeof kick, &lt);
  if (feat->estado == 1) {
    /* Live match: show live minute / period rather than a misleading start time (P2-07). */
    const char *liveClk = (!spoiler && feat->detalhe[0]) ? feat->detalhe : i18n("Ao vivo");
    gs_tx(TXT_ILHA_NOME, liveClk, NV_C_GLASS_FG, stage.x, stage.y + 210.0f, 460.0f);
    if (feat->local[0]) gs_tx(TXT_ILHA_SUB, feat->local, NV_C_GLASS_FG_66, stage.x, stage.y + 244.0f, 460.0f);
  } else if (kick[0]) {
    TxtLinha kl = txt_linha_bruta(TXT_AJ_NUM58, kick, GFX_TOK_BYTES(NV_C_GLASS_FG), 255);
    txt_desenhar(kl, stage.x, stage.y + 206.0f);
    if (feat->local[0]) gs_tx(TXT_ILHA_SUB, feat->local, NV_C_GLASS_FG_66, stage.x + (float)kl.w + 20.0f, stage.y + 228.0f, 280.0f);
  }

  /* Stage actions: 3120 Lembrar-me / Assistir ao vivo, 3121 Detalhes (dynamic widths, zero truncation) */
  float ay = stage.y + 296.0f;
  float bx = stage.x;
  if (feat->estado == 0 && feat->inicio > time(NULL)) {
    const char *tBtn = i18n("Lembrar-me");
    float bw0 = fmaxf(194.0f, gs_pill_btn_w(tBtn, "aj_bell"));
    gv_button(3120, tBtn, "aj_bell", bx, ay, bw0, 0, 1);
    bx += bw0 + 14.0f;
  } else if (feat->estado == 1) {
    const char *tBtn = i18n("Assistir ao vivo");
    float bw0 = fmaxf(218.0f, gs_pill_btn_w(tBtn, "pl_play-f"));
    gv_button(3120, tBtn, "pl_play-f", bx, ay, bw0, 0, 1);
    bx += bw0 + 14.0f;
  }
  {
    const char *tDet = i18n("Detalhes");
    float bw1 = fmaxf(176.0f, gs_pill_btn_w(tDet, "aj_info"));
    gv_button(3121, tDet, "aj_info", bx, ay, bw1, 0, 1);
  }

  /* Right half of left stage: recent form V/E/D badges + finished results ONLY (P2-07) */
  float rx = stage.x + 516.0f, rw = stage.w - 516.0f;
  float curY = stage.y;
  int drewForm = 0;
  if (gs_comp_tab != 3 && !spoiler && feat->nParticipantes == 2) {
    char f0[5], f1[5];
    int n0 = gs_team_recent_form(feat->participantes[0].nome, f0);
    int n1 = gs_team_recent_form(feat->participantes[1].nome, f1);
    if (n0 > 0 || n1 > 0) {
      drewForm = 1;
      gs_tx(TXT_ILHA_SUB, i18n("Resultados"), NV_C_GLASS_FG_66, rx, curY, rw);
      curY += 34.0f;
      for (int p = 0; p < 2; p++) {
        const char *fArr = p == 0 ? f0 : f1;
        int fCnt = p == 0 ? n0 : n1;
        gs_team(&feat->participantes[p], sport, rx, curY, 32.0f);
        gs_tx(TXT_ILHA_CORPO, feat->participantes[p].nome, NV_C_GLASS_FG, rx + 42.0f, curY + 2.0f, rw - 42.0f);
        if (fCnt > 0) gs_draw_form_badges(fArr, fCnt, rx, curY + 40.0f, 34.0f, 10.0f, 17.0f);
        else gs_tx(TXT_ILHA_SUB, "\xe2\x80\x94", NV_C_GLASS_FG_55, rx, curY + 44.0f, rw);
        curY += 92.0f;
      }
      gs_cor((GfxRect){rx, curY - 8.0f, rw, 1.0f}, 0.0f, NV_C_GLASS_DIVIDER, 1.0f);
      curY += 8.0f;
    }
  }
  if (!drewForm) {
    gs_tx(TXT_ILHA_SUB, i18n("Resultados"), NV_C_GLASS_FG_66, rx, curY, rw);
    curY += 40.0f;
  }
  int shown = 0, maxFin = drewForm ? 2 : 4;
  for (int i = 0; i < nTab && shown < maxFin; i++) {
    const EspEvento *g = &gs_games[tabIds[i]];
    if (g->estado != 2) continue; /* NEVER list upcoming/live games under Resultados! */
    float ry = curY + (float)shown * 78.0f;
    if (ry + 68.0f > stage.y + stage.h) break;
    gs_cor((GfxRect){rx, ry + 68.0f, rw, 1.0f}, 0.0f, NV_C_GLASS_DIVIDER, 1.0f);
    char line[240];
    if (g->nParticipantes == 2) {
      const char *s0 = spoiler ? "–" : g->participantes[0].pontos;
      const char *s1 = spoiler ? "–" : g->participantes[1].pontos;
      if (s0[0] && s1[0]) snprintf(line, sizeof line, "%s %s × %s %s", g->participantes[0].nome, s0, s1, g->participantes[1].nome);
      else snprintf(line, sizeof line, "%s × %s", g->participantes[0].nome, g->participantes[1].nome);
    } else snprintf(line, sizeof line, "%s", g->nome);
    gs_tx(TXT_ILHA_CORPO, line, NV_C_GLASS_FG, rx, ry + 6.0f, rw);
    gs_tx(TXT_ILHA_SUB, i18n("Encerrado"), NV_C_GLASS_FG_66, rx, ry + 36.0f, rw);
    shown++;
  }
  if (!drewForm && !shown) {
    gs_tx(TXT_ILHA_SUB, i18n("Nenhum resultado"), NV_C_GLASS_FG_66, rx, curY + 8.0f, rw);
  }
}

/* E-06 Cup Bracket stage (informational, no focusable items inside) */
static void gs_comp_draw_stage_chave(const int *allIds, int nAll, int sport, int spoiler, GfxRect stage) {
  float colW = 324.0f, colGap = 42.0f;
  for (int c = 0; c < 3; c++) {
    char colHdr[16];
    snprintf(colHdr, sizeof colHdr, "%d", c + 1);
    gs_tx(TXT_ILHA_SUB, colHdr, NV_C_GLASS_FG_66, stage.x + (float)c * (colW + colGap), stage.y, colW);
  }
  int slots = nAll > 4 ? 4 : nAll;
  for (int i = 0; i < slots; i++) {
    const EspEvento *g = &gs_games[allIds[i]];
    float ry = stage.y + 34.0f + (float)i * 92.0f;
    for (int p = 0; p < g->nParticipantes && p < 2; p++) {
      float py = ry + (float)p * 36.0f;
      gs_team(&g->participantes[p], sport, stage.x, py + 2.0f, 26.0f);
      gs_tx(TXT_ILHA_CORPO, g->participantes[p].nome, NV_C_GLASS_FG, stage.x + 36.0f, py + 4.0f, colW - 108.0f);
      if (g->estado != 0) {
        const char *pts = spoiler ? "–" : g->participantes[p].pontos;
        TxtLinha pl = txt_linha_bruta(TXT_ILHA_CORPO, pts, GFX_TOK_BYTES(NV_C_GLASS_FG), 255);
        txt_desenhar(pl, stage.x + colW - 12.0f - (float)pl.w, py + 4.0f);
      }
    }
    /* Bracket connector lines to column 2 */
    float midY = ry + 32.0f;
    gs_cor((GfxRect){stage.x + colW + 4.0f, midY, 18.0f, 1.0f}, 0.0f, NV_C_GLASS_DIVIDER, 1.0f);
    if (i % 2 == 0 && i + 1 < slots) {
      gs_cor((GfxRect){stage.x + colW + 22.0f, midY, 1.0f, 92.0f}, 0.0f, NV_C_GLASS_DIVIDER, 1.0f);
      gs_cor((GfxRect){stage.x + colW + 22.0f, midY + 46.0f, 18.0f, 1.0f}, 0.0f, NV_C_GLASS_DIVIDER, 1.0f);
    }
  }
  /* Column 2 & 3 structural slots (no fabricated scores) */
  for (int r = 0; r < 2 && slots > r * 2; r++) {
    float cx2 = stage.x + colW + colGap;
    float cy2 = stage.y + 80.0f + (float)r * 184.0f;
    gs_tx(TXT_ILHA_SUB, i18n("Em breve"), NV_C_GLASS_FG_66, cx2, cy2, colW);
    gs_cor((GfxRect){cx2 + colW + 4.0f, cy2 + 12.0f, 18.0f, 1.0f}, 0.0f, NV_C_GLASS_DIVIDER, 1.0f);
  }
  if (slots >= 2) {
    float cx3 = stage.x + 2.0f * (colW + colGap);
    gs_tx(TXT_ILHA_SUB, i18n("Em breve"), NV_C_GLASS_FG_66, cx3, stage.y + 172.0f, colW);
  }
  if (!slots) {
    gs_tx(TXT_ILHA_CORPO, i18n("Nenhum resultado"), NV_C_GLASS_FG_66, stage.x, stage.y + 44.0f, stage.w);
  }
}

/* E-07 League Standings stage (reuses esportes_classificacao_*, spoiler-masked, informational) */
static void gs_comp_draw_stage_tabela(int sport, int spoiler, GfxRect stage) {
  int nc = esportes_classificacao_n();
  gs_tx(TXT_ILHA_SUB, "#", NV_C_GLASS_FG_66, stage.x, stage.y, 44.0f);
  gs_tx(TXT_ILHA_SUB, i18n("Times"), NV_C_GLASS_FG_66, stage.x + 56.0f, stage.y, 420.0f);
  if (!spoiler) {
    const float colX[6] = {540.0f, 624.0f, 708.0f, 792.0f, 882.0f, 976.0f};
    const char *hdr[6] = {"J", "V", "E", "D", "SG", "Pts"};
    for (int c = 0; c < 6; c++) gs_tx(TXT_ILHA_SUB, hdr[c], NV_C_GLASS_FG_66, stage.x + colX[c], stage.y, 76.0f);
  }
  if (nc > 0) {
    int rows = nc > 6 ? 6 : nc;
    for (int i = 0; i < rows; i++) {
      const EspClassif *it = esportes_classificacao_item(i);
      float ry = stage.y + 34.0f + (float)i * 58.0f;
      gs_cor((GfxRect){stage.x, ry + 54.0f, stage.w, 1.0f}, 0.0f, NV_C_GLASS_DIVIDER, 1.0f);
      char rk[16];
      snprintf(rk, sizeof rk, "%d", it->pos > 0 ? it->pos : i + 1);
      gs_tx(TXT_ILHA_CORPO, rk, NV_C_GLASS_FG_88, stage.x, ry + 14.0f, 44.0f);
      if (it->logo[0]) esportesui_logo(it->logo, sport, (GfxRect){stage.x + 54.0f, ry + 10.0f, 34.0f, 34.0f});
      gs_tx(TXT_ILHA_CORPO, it->nome, NV_C_GLASS_FG, stage.x + 102.0f, ry + 14.0f, 410.0f);
      if (!spoiler) {
        char vals[6][24];
        snprintf(vals[0], sizeof vals[0], "%d", it->jogos);
        snprintf(vals[1], sizeof vals[1], "%d", it->vitorias);
        snprintf(vals[2], sizeof vals[2], "%d", it->empates);
        snprintf(vals[3], sizeof vals[3], "%d", it->derrotas);
        snprintf(vals[4], sizeof vals[4], "%+d", it->saldo);
        snprintf(vals[5], sizeof vals[5], "%d", it->pontos);
        const float colX[6] = {540.0f, 624.0f, 708.0f, 792.0f, 882.0f, 976.0f};
        for (int c = 0; c < 6; c++) {
          gs_tx(c == 5 ? TXT_ILHA_NOME : TXT_ILHA_CORPO, vals[c],
                c == 5 ? NV_C_GLASS_FG : NV_C_GLASS_FG_88, stage.x + colX[c], ry + (c == 5 ? 12.0f : 14.0f), 76.0f);
        }
      }
    }
  } else if (esportes_classificacao_carregando()) {
    gs_tx(TXT_ILHA_CORPO, i18n("Carregando…"), NV_C_GLASS_FG_66, stage.x, stage.y + 48.0f, stage.w);
  } else {
    gs_tx(TXT_ILHA_CORPO, i18n("Nenhum resultado"), NV_C_GLASS_FG_66, stage.x, stage.y + 48.0f, stage.w);
  }
}

static void gs_comp_draw(void) {
  gs_comp_t7_avancar();
  if (strcmp(screen, "esportes-liga")) return;

  float sx = GV_MW / 1824.0f;
  int spoiler = gs_sem_spoiler();
  int sport = gs_sport >= 0 ? gs_sport : 0;
  int isCup = gs_comp_is_cup(&gs_comp_league);

  /* T7 crossfade / 18 px shift calculations */
  float compAlpha = 1.0f, hubAlpha = 0.0f, shiftY = 0.0f;
  if (gs_t7.ativo) {
    double p = gs_t7.dur_ms > 0.0 ? f05_sat(gs_t7.t_ms / gs_t7.dur_ms) : 1.0;
    if (gs_t7.reverso) {
      hubAlpha = (float)f05_mix(gs_t7.origem_a_hub, 1.0, p);
      compAlpha = (float)f05_mix(gs_t7.origem_a_comp, 0.0, p);
    } else if (gs_t7.desde_hub) {
      hubAlpha = (float)(1.0 - p);
      compAlpha = (float)p;
    } else if (!gs_t7.aguardando_t6) {
      float sp = gv_reduzir_movimento() ? (float)p : anim_suave((float)p);
      compAlpha = sp;
      shiftY = gv_reduzir_movimento() ? 0.0f : 18.0f * (1.0f - sp);
    }
  }

  float og = gfx_opacidade_grupo;

  /* T7 from Hub: Hero box stays FIXED at (48,208,1196,496) fading out while
   * Competition preview fades in FIXED at (1152,324,720,405). Zero box motion! */
  if (hubAlpha > 0.01f && gs_t7.tem_hero_prev) {
    int rPrev = gv_reg, pPrev = gd_sem_ponteiro;
    gv_reg = 0;
    gd_sem_ponteiro = 1;
    gs_hub_draw_hero_card(&gs_t7.hero_prev, (GfxRect){48.0f, 208.0f, 1196.0f * sx, 496.0f}, hubAlpha, spoiler, 0);
    gv_reg = rPrev;
    gd_sem_ponteiro = pPrev;
  }

  int allIds[ESP_MAX_EVENTOS], tabIds[ESP_MAX_EVENTOS], nAll = 0, nTab = 0;
  gs_comp_collect_eventos(allIds, &nAll, 0);
  gs_comp_collect_eventos(tabIds, &nTab, gs_comp_tab <= 3 ? gs_comp_tab : 0);
  if (gv_reg && focus < 0) focus = 3110 + gs_comp_tab;

  if (focus >= 3140 && focus < 3140 + (nAll > 4 ? 4 : nAll)) {
    gs_comp_sel_idx = focus - 3140;
  }
  if (gs_comp_sel_idx >= nAll) gs_comp_sel_idx = 0;

  int nLive = 0;
  for (int i = 0; i < nAll; i++) if (gs_games[allIds[i]].estado == 1) nLive++;

  gfx_opacidade_grupo = og * compAlpha;

  /* 1. Competition header (96x96 logo + Display name + Esportes e ligas 3100) */
  {
    GfxRect logoBox = {48.0f, 112.0f + shiftY, 96.0f, 96.0f};
    gs_cor(logoBox, (float)NV_R_CARD, NV_C_EO_TEXT, 1.0f);
    esportesui_logo(gs_comp_league.logo, sport, (GfxRect){logoBox.x + 10.0f, logoBox.y + 10.0f, 76.0f, 76.0f});
    gs_tx(TXT_ILHA_TITULO, gs_comp_league.nome[0] ? gs_comp_league.nome : i18n("Ligas"),
          NV_C_GLASS_FG, 166.0f, 114.0f + shiftY, 1100.0f);
    const EspModalidade *mod = esportes_modalidade(sport);
    gs_tx(TXT_ILHA_SUB, mod ? i18n(mod->nome) : i18n("Temporada"),
          NV_C_GLASS_FG_66, 166.0f, 168.0f + shiftY, 800.0f);
    const char *pickerTxt = i18n("Esportes e ligas");
    float bwPicker = fmaxf(244.0f, gs_pill_btn_w(pickerTxt, "aj_trophy"));
    gv_button(3100, pickerTxt, "aj_trophy", 1872.0f - bwPicker, 128.0f, bwPicker, 0, 1);
  }

  /* 2. Internal Competition Tabs (3110..3114, h=56, INSTANT 0ms switch on <-/->!) */
  {
    char liveLbl[48];
    if (nLive > 0) snprintf(liveLbl, sizeof liveLbl, "%s · %d", i18n("Ao vivo"), nLive);
    else snprintf(liveLbl, sizeof liveLbl, "%s", i18n("Ao vivo"));
    const char *tabNames[5] = {
      i18n("Jogos"), liveLbl, i18n("Próximos"), i18n("Resultados"),
      i18n(isCup ? "Chave" : "Tabela")
    };
    float tx = 48.0f;
    for (int i = 0; i < 5; i++) {
      TxtLinha ml = txt_linha_bruta(TXT_ILHA_CORPO, tabNames[i], GFX_TOK_BYTES(NV_C_GLASS_FG), 255);
      float tw = fmaxf(114.0f, (float)ml.w + 48.0f);
      GfxRect tr = {tx, 232.0f, tw, 56.0f};
      int id = 3110 + i;
      int foc = gv_btn_foc(id);
      int act = (gs_comp_tab == i);
      float cr, cg, cb;
      if (foc) {
        plrui_pilula_foco(gv_foco_folha(tr), 1.0f);
        cr = cg = cb = (float)ajustes_tinta_foco() / 255.0f;
      } else if (act) {
        gs_cor(tr, 28.0f, ajustes_vidro() ? NV_C_GLASS_SEG_ON : NV_C_SOLID_SEG_ON, 1.0f);
        cr = GFX_TOK_R(NV_C_GLASS_FG); cg = GFX_TOK_G(NV_C_GLASS_FG); cb = GFX_TOK_B(NV_C_GLASS_FG);
      } else {
        cr = GFX_TOK_R(NV_C_GLASS_FG_88); cg = GFX_TOK_G(NV_C_GLASS_FG_88); cb = GFX_TOK_B(NV_C_GLASS_FG_88);
      }
      TxtLinha tl = txt_linha_corta_bruta(TXT_ILHA_CORPO, tabNames[i],
                                          (int)(cr * 255), (int)(cg * 255), (int)(cb * 255), 255, tw - 24.0f);
      txt_desenhar(tl, tr.x + (tw - (float)tl.w) * 0.5f, tr.y + (tr.h - (float)tl.h) * 0.5f);
      ponteiro_alvo(tr.x, tr.y, tr.w, tr.h, point_focus, point_activate, id, 0);
      gv_registra(id, tr.x, tr.y, tr.w, tr.h);
      tx += tw + 12.0f;
    }
  }

  /* 3. Left Stage (48, 324, 1064, 405) — ONLY this stage swaps between tabs! */
  {
    GfxRect stage = {48.0f, 324.0f + shiftY, 1064.0f * sx, 405.0f};
    if (gs_comp_tab == 4) {
      if (isCup) gs_comp_draw_stage_chave(allIds, nAll, sport, spoiler, stage);
      else gs_comp_draw_stage_tabela(sport, spoiler, stage);
    } else {
      gs_comp_draw_stage_jogos(tabIds, nTab, sport, spoiler, stage);
    }
  }

  /* 4. Fixed Right Preview (1152, 324, 720, 405) & Onde assistir (1152, 745, 720, 56) */
  {
    const EspEvento *pvEv = nAll > 0 ? &gs_games[allIds[gs_comp_sel_idx]] : NULL;
    GfxRect pv = {1152.0f, 324.0f, 720.0f, 405.0f};
    gs_preview_desenhar(pv, pvEv, sport, 1.0f, (float)NV_R_CONTAINER, 1, 0, 0);
    if (pvEv) {
      char cap[260], kick[24] = "";
      struct tm lt;
      if (localtime_r(&pvEv->inicio, &lt)) hora_tela(kick, sizeof kick, &lt);
      const char *sub = (pvEv->estado == 1) ? i18n("Ao vivo")
                      : (pvEv->estado == 2) ? i18n("Encerrado") : kick;
      gs_tx(TXT_ILHA_SUB, sub, NV_C_GLASS_FG_88, pv.x + 22.0f, pv.y + pv.h - 72.0f, pv.w - 44.0f);
      if (pvEv->nParticipantes == 2 && pvEv->estado != 0 && !spoiler && pvEv->participantes[0].pontos[0]) {
        snprintf(cap, sizeof cap, "%s %s–%s %s", pvEv->participantes[0].nome, pvEv->participantes[0].pontos,
                 pvEv->participantes[1].pontos, pvEv->participantes[1].nome);
      } else {
        snprintf(cap, sizeof cap, "%s", pvEv->nome);
      }
      gs_tx(TXT_ILHA_NOME, cap, NV_C_GLASS_FG, pv.x + 22.0f, pv.y + pv.h - 44.0f, pv.w - 44.0f);
    }

    /* Onde assistir integrated bar (1152, 745, 720, 56) */
    GfxRect ow = {1152.0f, 745.0f, 720.0f, 56.0f};
    int foc = gv_btn_foc(3130);
    if (foc) plrui_pilula_foco(gv_foco_folha(ow), 1.0f);
    else gs_cor(ow, (float)NV_R_CARD, ajustes_vidro() ? NV_C_GLASS_CHIP : NV_C_SOLID_CHIP, 1.0f);
    float cr, cg, cb;
    gv_tinta(foc, 0, &cr, &cg, &cb);
    gfx_icone((GfxRect){ow.x + 18.0f, ow.y + 16.0f, 24.0f, 24.0f}, "aj_tv", cr, cg, cb, 1.0f);
    char owLbl[200], cid[128], cnome[160];
    const char *actCh = NULL;
    if (pvEv && gs_watch_active_id[0] && !strcmp(pvEv->id, gs_selected.id)) {
      for (int j = 0; j < gs_watch_n; j++) {
        if (gs_watch_id_match(gs_watch[j].id, gs_watch_active_id)) { actCh = gs_watch[j].name; break; }
      }
    }
    const char *ch = actCh ? actCh
                   : (pvEv && espcasar_resolver_canal_preferido(pvEv, cid, sizeof cid, cnome, sizeof cnome, NULL, 0))
                     ? cnome : (pvEv && pvEv->nEmissoras ? pvEv->emissoras[0] : "");
    snprintf(owLbl, sizeof owLbl, "%s%s%s", i18n("Onde assistir"), ch[0] ? " · " : "", ch);
    TxtLinha ol = txt_linha_corta_bruta(TXT_ILHA_CORPO, owLbl, (int)(cr * 255), (int)(cg * 255), (int)(cb * 255), 255, ow.w - 92.0f);
    txt_desenhar(ol, ow.x + 54.0f, ow.y + (ow.h - (float)ol.h) * 0.5f);
    gfx_icone((GfxRect){ow.x + ow.w - 34.0f, ow.y + 19.0f, 18.0f, 18.0f}, "aj_chevron-right", cr, cg, cb, 0.85f);
    ponteiro_alvo(ow.x, ow.y, ow.w, ow.h, point_focus, point_activate, 3130, 0);
    gv_registra(3130, ow.x, ow.y, ow.w, ow.h);
  }

  /* 5. Bottom shelf "Hoje e próximos" (4 cards y=860..1016, IDs 3140..3143) */
  {
    gs_tx(TXT_ILHA_NOME, i18n("Hoje e próximos"), NV_C_GLASS_FG, 48.0f, 822.0f, 600.0f);
    float cw = (1824.0f - 60.0f) / 4.0f * sx;
    float gap = 20.0f * sx;
    int show = nAll > 4 ? 4 : nAll;
    for (int i = 0; i < show; i++) {
      const EspEvento *g = &gs_games[allIds[i]];
      int id = 3140 + i;
      int foc = gv_btn_foc(id);
      GfxRect r = {48.0f + (float)i * (cw + gap), 860.0f, cw, 156.0f};
      gs_cor(r, (float)NV_R_CARD, NV_C_SOLID_INFO, 1.0f);
      {
        GfxRecorteAnt ca = gfx_recorte_dentro(r.x, r.y, r.w, r.h);
        esportesui_fundo(r, sport, foc);
        gs_cor((GfxRect){r.x, r.y + 42.0f, r.w, r.h - 42.0f}, 0.0f, NV_C_FLOW00_TITLE_SCRIM, 0.94f);
        gfx_recorte_voltar(ca);
      }
      if (foc) gv_linha_foco(r, (float)NV_R_CARD, 1.0f);
      else gs_anel(r, (float)NV_R_CARD, (float)NV_BORDER_FLOW00_HAIRLINE, NV_C_STROKE_SOFT, 0.85f);

      for (int p = 0; p < g->nParticipantes && p < 2; p++) {
        gs_team(&g->participantes[p], sport, r.x + 18.0f + (float)p * 42.0f, r.y + 18.0f, 36.0f);
      }
      gs_tx(TXT_ILHA_CORPO, g->nome, NV_C_GLASS_FG, r.x + 18.0f, r.y + 72.0f, cw - 36.0f);

      char sub[160], kick[24] = "";
      struct tm lt;
      if (localtime_r(&g->inicio, &lt)) hora_tela(kick, sizeof kick, &lt);
      if (g->estado == 2) {
        if (!spoiler && g->nParticipantes == 2 && g->participantes[0].pontos[0]) {
          snprintf(sub, sizeof sub, "%s · %s–%s", i18n("Encerrado"), g->participantes[0].pontos, g->participantes[1].pontos);
        } else {
          snprintf(sub, sizeof sub, "%s", i18n("Encerrado"));
        }
      } else if (g->estado == 1) {
        snprintf(sub, sizeof sub, "%s%s%s", i18n("Ao vivo"),
                 g->nEmissoras ? " · " : "", g->nEmissoras ? g->emissoras[0] : "");
      } else {
        snprintf(sub, sizeof sub, "%s%s%s", kick[0] ? kick : i18n("Em breve"),
                 g->nEmissoras ? " · " : "", g->nEmissoras ? g->emissoras[0] : "");
      }
      gs_tx(TXT_ILHA_SUB, sub, NV_C_GLASS_FG_88, r.x + 18.0f, r.y + 108.0f, cw - 36.0f);
      ponteiro_alvo(r.x, r.y, r.w, r.h, point_focus, point_activate, id, 0);
      ponteiro_alvo_segurar(gs_comp_hold);
      gv_registra(id, r.x, r.y, r.w, r.h);
    }
  }
  gfx_opacidade_grupo = og;
}

/* --- E-03 Sports Adjustments Island (T5: (1232, 31, 640, H)) --- */
static GfxRect gs_ajustes_rect_atual(float targetH) {
  GfxRect dest = {1232.0f, 31.0f, 640.0f, targetH};
  double k = f05_ilha_caixa_frac(&gs_ajustes_ilha);
  return gs_mix_rect(gs_ajustes_origem, dest, k);
}

static void gs_ajustes_draw_row(int id, const char *icon, const char *title, const char *sub,
                                const char *val, float x, float y, float w) {
  float h = sub && sub[0] ? 64.0f : 52.0f;
  GfxRect r = {x, y, w, h};
  int foc = gv_btn_foc(id);
  float cr, cg, cb;
  if (foc) {
    plrui_pilula_foco(gv_foco_folha(r), 1.0f);
    cr = cg = cb = (float)ajustes_tinta_foco() / 255.0f;
  } else {
    cr = GFX_TOK_R(NV_C_GLASS_FG); cg = GFX_TOK_G(NV_C_GLASS_FG); cb = GFX_TOK_B(NV_C_GLASS_FG);
  }
  if (icon && icon[0]) gfx_icone((GfxRect){x + 18.0f, y + (h - 22.0f) * 0.5f, 22.0f, 22.0f}, icon, cr, cg, cb, 1.0f);
  float vw = val && val[0] ? (float)txt_linha_bruta(TXT_ILHA_SUB, val, 255, 255, 255, 255).w + 24.0f : 0.0f;
  float tw = w - 56.0f - vw - 16.0f;
  if (sub && sub[0]) {
    TxtLinha l1 = txt_linha_corta_bruta(TXT_ILHA_CORPO, title, (int)(cr * 255), (int)(cg * 255), (int)(cb * 255), 255, tw);
    txt_desenhar(l1, x + 54.0f, y + 8.0f);
    TxtLinha l2 = txt_linha_corta_bruta(TXT_ILHA_SUB, sub, (int)(cr * 195), (int)(cg * 195), (int)(cb * 195), 255, tw);
    txt_desenhar(l2, x + 54.0f, y + 36.0f);
  } else {
    TxtLinha l1 = txt_linha_corta_bruta(TXT_ILHA_CORPO, title, (int)(cr * 255), (int)(cg * 255), (int)(cb * 255), 255, tw);
    txt_desenhar(l1, x + 54.0f, y + (h - (float)l1.h) * 0.5f);
  }
  if (val && val[0]) {
    TxtLinha vl = txt_linha_bruta(TXT_ILHA_SUB, val, (int)(cr * 220), (int)(cg * 220), (int)(cb * 220), 255);
    txt_desenhar(vl, x + w - 18.0f - (float)vl.w, y + (h - (float)vl.h) * 0.5f);
  }
  ponteiro_alvo(x, y, w, h, point_focus, point_activate, id, 0);
  gv_registra(id, x, y, w, h);
}

static void gs_ajustes_draw(void) {
  /* Override guiav5ui.c legacy .96->1 transform so E-03 runs authentic T5 Clock Island. */
  gfx_sem_transformar();
  float ogIn = gfx_opacidade_grupo;
  gfx_opacidade_grupo = 1.0f;

  f05_ilha_avancar(&gs_ajustes_ilha, (double)gv_dt * 1000.0);
  if (!gv_reg && !gs_ajustes_ilha.ativa) {
    gfx_opacidade_grupo = ogIn;
    return;
  }
  gs_ajustes_montar_ligas();
  if (gv_reg && focus < 0) focus = gs_ajustes_nligas > 0 ? 2050 : 2036;
  float targetH = 108.0f + (gs_ajustes_nligas > 0 ? 32.0f + (float)gs_ajustes_nligas * 68.0f : 0.0f) + 32.0f + 4.0f * 68.0f + 24.0f;
  if (targetH > 960.0f) targetH = 960.0f;

  GfxRect ir = gs_ajustes_rect_atual(targetH);
  float veuA = (float)f05_ilha_veu_alfa_atual(&gs_ajustes_ilha);
  float formaA = (float)f05_ilha_forma_alfa(&gs_ajustes_ilha);
  float contA = (float)f05_ilha_conteudo_alfa_atual(&gs_ajustes_ilha);

  if (gv_reg) ponteiro_camada();
  /* Dark scrim over background + dense backing under T5 island so agenda does not bleed through (P2-06). */
  gs_cor((GfxRect){0.0f, 0.0f, NV_TELA_W, NV_TELA_H}, 0.0f, NV_C_FLOW00_HERO_SCRIM_65, veuA);
  gs_sombra(ir, (float)NV_R_ISLAND, formaA);
  gs_cor(ir, (float)NV_R_ISLAND, NV_C_FLOW00_HERO_SCRIM_90, formaA * 0.84f);
  gs_material_modal(ir, (float)NV_R_ISLAND, formaA);
  gs_relogio_ilha(ir.x + ir.w, 63.0f, 1.0f);

  if (contA > 0.01f) {
    gfx_opacidade_grupo = contA;
    GfxRecorteAnt clip = gfx_recorte_dentro(ir.x, ir.y, ir.w, ir.h);
    float px = ir.x + 28.0f, rw = ir.w - 56.0f;
    gs_tx(TXT_G28B, i18n("Ajustes de esportes"), NV_C_GLASS_FG, px, ir.y + 18.0f, 410.0f);
    gs_cor((GfxRect){ir.x, ir.y + 66.0f, ir.w, 1.0f}, 0.0f, NV_C_GLASS_DIVIDER, 1.0f);

    float cy = ir.y + 84.0f;
    if (gs_ajustes_nligas > 0) {
      gs_tx(TXT_ILHA_SUB, i18n("Ligas visíveis"), NV_C_GLASS_FG_66, px, cy, rw);
      cy += 30.0f;
      for (int i = 0; i < gs_ajustes_nligas; i++) {
        int k = gs_ajustes_ligas[i];
        int m = esportes_catalogo_modalidade(k);
        const EspLiga *l = esportes_catalogo_liga(k);
        int vis = l && esportes_liga_habilitada(m, l->id);
        int nEv = esportes_catalogo_eventos_n(k);
        char sub[128];
        snprintf(sub, sizeof sub, "%s · %d %s",
                 i18n(esportes_modalidade(m)->nome), nEv, i18n(nEv == 1 ? "partida" : "partidas"));
        gs_ajustes_draw_row(2050 + i, vis ? "aj_eye" : "aj_eye-off", l ? l->nome : "",
                            sub, i18n(vis ? "Visível" : "Oculto"), px, cy, rw);
        cy += 68.0f;
      }
      cy += 8.0f;
    }

    gs_tx(TXT_ILHA_SUB, i18n("Agenda"), NV_C_GLASS_FG_66, px, cy, rw);
    cy += 30.0f;
    gs_ajustes_draw_row(2036, "aj_eye-off", i18n("Ocultar placares"), i18n("Sem spoilers"),
                        i18n(gs_sem_spoiler() ? "Sim" : "Não"), px, cy, rw);
    cy += 68.0f;
    gs_ajustes_draw_row(2038, "aj_star", i18n("Só meus times"), i18n("Meus times"),
                        i18n(gs_so_meus_times ? "Sim" : "Não"), px, cy, rw);
    cy += 68.0f;
    gs_ajustes_draw_row(2037, "aj_radio", i18n("Troca automática"), i18n("Agenda"),
                        i18n(glem_autosintonia_ativa() ? "Sim" : "Não"), px, cy, rw);
    cy += 68.0f;
    gs_ajustes_draw_row(2035, "aj_check", i18n("Conferir canal"), i18n("Jogo no canal certo"),
                        i18n(espcasar_ligado() ? "Sim" : "Não"), px, cy, rw);
    gfx_recorte_voltar(clip);
  }
  gfx_opacidade_grupo = ogIn;
}

/* --- C-08 Where to Watch solid panel (68, 160, 760, 519), NO veil over preview --- */
static void gs_watch_sheet_draw(void) {
  gs_watch_sync_active();
  if (strcmp(screen, "esportes-onde-assistir")) return;
  gfx_sem_transformar();
  float ogIn = gfx_opacidade_grupo;
  gfx_opacidade_grupo = 1.0f;
  if (gv_reg) ponteiro_camada();

  /* Dim background around the preview without touching a single pixel of the preview! */
  {
    GfxRect pv = gs_watch_preview_rect;
    float tw = 1920.0f, th = 1080.0f;
    if (pv.y > 0.0f) gs_cor((GfxRect){0.0f, 0.0f, tw, pv.y}, 0.0f, NV_C_FLOW00_HERO_SCRIM_90, 0.86f);
    if (pv.y + pv.h < th) gs_cor((GfxRect){0.0f, pv.y + pv.h, tw, th - (pv.y + pv.h)}, 0.0f, NV_C_FLOW00_HERO_SCRIM_90, 0.86f);
    if (pv.x > 0.0f) gs_cor((GfxRect){0.0f, pv.y, pv.x, pv.h}, 0.0f, NV_C_FLOW00_HERO_SCRIM_90, 0.86f);
    if (pv.x + pv.w < tw) gs_cor((GfxRect){pv.x + pv.w, pv.y, tw - (pv.x + pv.w), pv.h}, 0.0f, NV_C_FLOW00_HERO_SCRIM_90, 0.86f);
  }

  /* Re-draw crisp preview above the dim layer so ZERO scrim darkens the preview! */
  int sport = gs_sport_id(gs_selected.modalidade);
  if (sport < 0) sport = 0;
  gs_preview_desenhar(gs_watch_preview_rect, &gs_selected, sport, 1.0f, (float)NV_R_CONTAINER, 1, 1, 0);

  /* Solid dark panel (68, 160, <=760, 519) strictly to the left of the preview (0 blur). */
  float prW = 760.0f;
  if (gs_watch_preview_rect.x > 400.0f && 68.0f + prW > gs_watch_preview_rect.x - 24.0f) {
    prW = gs_watch_preview_rect.x - 68.0f - 24.0f;
  }
  GfxRect pr = {68.0f, 160.0f, prW, 519.0f};
  gs_material_solido(pr, (float)NV_R_PANEL, 1.0f);

  float px = pr.x + 32.0f, rw = pr.w - 64.0f;
  if (gs_watch_sheet_mode) {
    gs_tx(TXT_G28B, i18n("Onde assistir"), NV_C_GLASS_FG, px, pr.y + 28.0f, rw);
    gs_tx(TXT_ILHA_SUB, gs_selected.nome, NV_C_GLASS_FG_66, px, pr.y + 72.0f, rw);

    int show = gs_watch_n > 4 ? 4 : gs_watch_n;
    for (int j = 0; j < show; j++) {
      int id = 2040 + j;
      int foc = gv_btn_foc(id);
      int isActive = gs_watch_active_id[0] ? gs_watch_id_match(gs_watch[j].id, gs_watch_active_id) : 0;
      int isPending = gs_watch_pending_id[0] ? gs_watch_id_match(gs_watch[j].id, gs_watch_pending_id) : 0;
      GfxRect rr = {px, pr.y + 114.0f + (float)j * 92.0f, rw, 80.0f};
      float cr, cg, cb;
      if (foc) {
        plrui_pilula_foco(gv_foco_folha(rr), 1.0f);
        cr = cg = cb = (float)ajustes_tinta_foco() / 255.0f;
      } else {
        gs_cor(rr, (float)NV_R_CARD, NV_C_SOLID_INFO, 1.0f);
        cr = GFX_TOK_R(NV_C_GLASS_FG); cg = GFX_TOK_G(NV_C_GLASS_FG); cb = GFX_TOK_B(NV_C_GLASS_FG);
      }
      GfxRect lb = {rr.x + 14.0f, rr.y + 14.0f, 52.0f, 52.0f};
      gs_cor(lb, (float)NV_R_COMPACT, NV_C_EO_TEXT, 1.0f);
      if (gs_watch[j].logo[0]) {
        esportesui_logo(gs_watch[j].logo, sport, (GfxRect){lb.x + 6.0f, lb.y + 6.0f, 40.0f, 40.0f});
      } else {
        gfx_icone((GfxRect){lb.x + 14.0f, lb.y + 14.0f, 24.0f, 24.0f}, "aj_tv", GFX_TOK_RGBA(NV_C_GLASS_TINTA));
      }
      TxtLinha nl = txt_linha_corta_bruta(TXT_ILHA_NOME, gs_watch[j].name, (int)(cr * 255), (int)(cg * 255), (int)(cb * 255), 255, rw - 140.0f);
      txt_desenhar(nl, rr.x + 82.0f, rr.y + 14.0f);
      char sub[180];
      if (isPending) {
        snprintf(sub, sizeof sub, "%s · %s",
                 i18n(j == 0 ? "Principal" : "Alternativa"),
                 i18n("Abrindo…"));
      } else {
        snprintf(sub, sizeof sub, "%s · %s",
                 i18n(j == 0 ? "Principal" : "Alternativa"),
                 i18n(gs_watch[j].confirmed ? "Confirmado na grade" : "Emissora oficial"));
      }
      TxtLinha sl = txt_linha_corta_bruta(TXT_ILHA_SUB, sub, (int)(cr * 195), (int)(cg * 195), (int)(cb * 195), 255, rw - 140.0f);
      txt_desenhar(sl, rr.x + 82.0f, rr.y + 46.0f);
      gfx_icone((GfxRect){rr.x + rw - 38.0f, rr.y + 29.0f, 22.0f, 22.0f},
                isActive ? "aj_check" : "aj_chevron-right", cr, cg, cb, 1.0f);
      ponteiro_alvo(rr.x, rr.y, rr.w, rr.h, point_focus, point_activate, id, 0);
      gv_registra(id, rr.x, rr.y, rr.w, rr.h);
    }
    if (!show) {
      char broadcasters[300] = "";
      for (int j = 0; j < gs_selected.nEmissoras; j++) {
        size_t bn = strlen(broadcasters);
        snprintf(broadcasters + bn, sizeof broadcasters - bn, "%s%s", j ? " · " : "", gs_selected.emissoras[j]);
      }
      gs_tx(TXT_ILHA_CORPO, broadcasters[0] ? broadcasters : i18n("Nenhum canal encontrado para este evento"),
            NV_C_GLASS_FG_66, px, pr.y + 124.0f, rw);
      gv_button(2049, i18n("Voltar"), "pl_chevron-left", px, pr.y + 202.0f, 200.0f, 0, 1);
    }
  } else {
    gs_tx(TXT_G28B, i18n("Favoritos"), NV_C_GLASS_FG, px, pr.y + 28.0f, rw);
    gs_tx(TXT_ILHA_SUB, gs_selected.nome, NV_C_GLASS_FG_66, px, pr.y + 72.0f, rw);
    for (int p = 0; p < gs_selected.nParticipantes; p++) {
      gv_opt(2040 + p, "aj_star", gs_selected.participantes[p].nome,
             i18n(esportes_favorito(&gs_selected, p) ? "Remover dos favoritos" : "Adicionar aos favoritos"),
             px, pr.y + 126.0f + (float)p * 92.0f, rw, 80);
    }
    gv_opt(2040 + gs_selected.nParticipantes, "pl_bell", gs_selected.nome,
           i18n(esportes_segue_jogo(&gs_selected) ? "Seguindo" : "Seguir"),
           px, pr.y + 126.0f + (float)gs_selected.nParticipantes * 92.0f, rw, 80);
  }
  gfx_opacidade_grupo = ogIn;
}

static int gs_arrow(SDL_Keycode k, int repeat) {
  Uint32 now = SDL_GetTicks();
  if (!repeat || k != gs_key) { gs_key = k; gs_repeat_at = now + (repeat ? 120 : 300); }
  else { if ((Sint32)(now - gs_repeat_at) < 0) return 1; gs_repeat_at = now + 120; }
  if (gs_picker_arrow(k)) return 1;
  if (gs_team_arrow(k)) return 1;

  /* Match Center (C-01..C-07): strict T1 B>0.5 threshold & T3 0ms instant tabs */
  if (!strcmp(screen, "esportes-evento")) {
    if (gs_evento_em_saida()) return 1;
    int tabsOn = gs_evento_abas_ativas();
    if (focus >= 2090 && focus <= 2093) {
      if (!tabsOn) return 1; /* Ignore arrows before B > 0.5, never queue */
      if (k == SDLK_LEFT) {
        if (focus > 2090) { focus--; gs_tab_definir(focus - 2090); }
        return 1;
      }
      if (k == SDLK_RIGHT) {
        if (focus < 2093) { focus++; gs_tab_definir(focus - 2090); }
        return 1;
      }
      if (k == SDLK_UP) { focus = 2020; return 1; }
      if (k == SDLK_DOWN) {
        for (int i = 0; i < num_focus; i++) if (next_focus[i] == 2096) { focus = 2096; return 1; }
        focus = 2094;
        return 1;
      }
      return 1;
    }
    /* Action row -> Down / Up enters tabs ONLY when tabsOn (B > 0.5 && opening).
     * In collapsed live C-01 (!isOpen && !futuro), Row 1 (2080/2094) <-> Row 2 (2095/2089) stay inside x < 720. */
    int liveCollapsed2Rows = (!tabsOn && !gs_mc_ramo_futuro && gs_selected.estado != 2 &&
                              gs_mc_fase != GS_MC_T0B && gs_morph_rampa.alvo == 0);
    if ((focus == 2094 || focus == 2080 || focus == 2095 || focus == 2088 || focus == 2089) &&
        (k == SDLK_DOWN || k == SDLK_UP)) {
      if (k == SDLK_DOWN) {
        if (tabsOn) { focus = 2090 + gs_tab; return 1; }
        if (liveCollapsed2Rows && (focus == 2080 || focus == 2094)) {
          int want = (focus == 2094 && gs_follow_action) ? 2089 : 2095;
          for (int i = 0; i < num_focus; i++) if (next_focus[i] == want) { focus = want; return 1; }
          for (int i = 0; i < num_focus; i++) if (next_focus[i] == 2095) { focus = 2095; return 1; }
        }
        /* Future C-06 collapsed pre-game card button 2095 reachable below */
        if (gs_mc_ramo_futuro && gs_morph_rampa.alvo == 0) {
          for (int i = 0; i < num_focus; i++) if (next_focus[i] == 2095) { focus = 2095; return 1; }
        }
        return 1;
      }
      if (k == SDLK_UP) {
        if (tabsOn) {
          for (int i = 0; i < num_focus; i++) if (next_focus[i] == 2096) { focus = 2096; return 1; }
          focus = 2090 + gs_tab;
          return 1;
        }
        if (liveCollapsed2Rows && (focus == 2095 || focus == 2089)) {
          int want = (focus == 2089) ? 2094 : (gs_watch_n > 0 ? 2080 : 2094);
          for (int i = 0; i < num_focus; i++) if (next_focus[i] == want) { focus = want; return 1; }
        }
        focus = 2020;
        return 1;
      }
    }
    if (focus == 2096) {
      if (k == SDLK_UP && tabsOn) { focus = 2090 + gs_tab; return 1; }
      if (k == SDLK_DOWN) { focus = 2094; return 1; }
      return 1;
    }
    int at = -1, pick = -1;
    float best = 1e9f;
    for (int i = 0; i < num_focus; i++) if (next_focus[i] == focus) { at = i; break; }
    if (at >= 0) {
      GfxRect a = focus_rect[at];
      float ax = a.x + a.w * 0.5f, ay = a.y + a.h * 0.5f;
      for (int i = 0; i < num_focus; i++) {
        if (!tabsOn && next_focus[i] >= 2090 && next_focus[i] <= 2093) continue;
        GfxRect b = focus_rect[i];
        float dx = b.x + b.w * 0.5f - ax, dy = b.y + b.h * 0.5f - ay;
        float main = k == SDLK_RIGHT ? dx : k == SDLK_LEFT ? -dx : k == SDLK_DOWN ? dy : -dy;
        float side = k == SDLK_LEFT || k == SDLK_RIGHT ? fabsf(dy) : fabsf(dx);
        if (main > 1.0f && main + 3.0f * side < best) { best = main + 3.0f * side; pick = i; }
      }
      if (pick >= 0) {
        focus = next_focus[pick];
        if (focus >= 2090 && focus <= 2093) gs_tab_definir(focus - 2090);
      }
    }
    return 1;
  }

  /* Competition page (E-05 / E-06 / E-07): INSTANT 0ms tab switching with <-/->! */
  if (!strcmp(screen, "esportes-liga")) {
    int allIds[ESP_MAX_EVENTOS], nAll = 0;
    gs_comp_collect_eventos(allIds, &nAll, 0);
    int showCards = nAll > 4 ? 4 : nAll;
    if (focus >= 1100 && focus <= 1107 && k == SDLK_DOWN) {
      gv_zone = 0;
      focus = 3110 + gs_comp_tab;
      return 1;
    }
    if (focus == 3100) {
      if (k == SDLK_UP) { focus = 1102; return 1; }
      if (k == SDLK_DOWN || k == SDLK_LEFT) { focus = 3110 + gs_comp_tab; return 1; }
      return 1;
    }
    if (focus >= 3110 && focus <= 3114) {
      if (k == SDLK_LEFT) {
        if (focus > 3110) {
          focus--;
          gs_comp_tab = focus - 3110;
        }
        return 1;
      }
      if (k == SDLK_RIGHT) {
        if (focus < 3114) {
          focus++;
          gs_comp_tab = focus - 3110;
        } else {
          focus = 3130; /* End of tabs row goes to Onde assistir */
        }
        return 1;
      }
      if (k == SDLK_UP) { focus = 3100; return 1; }
      if (k == SDLK_DOWN) {
        if (gs_comp_tab == 4) {
          /* Chave & Tabela stage is informational: Down goes directly to bottom shelf! */
          if (showCards > 0) focus = 3140;
          else focus = 3130;
        } else {
          int has3120 = 0, has3121 = 0;
          for (int i = 0; i < num_focus; i++) {
            if (next_focus[i] == 3120) has3120 = 1;
            if (next_focus[i] == 3121) has3121 = 1;
          }
          if (has3120) focus = 3120;
          else if (has3121) focus = 3121;
          else if (showCards > 0) focus = 3140;
        }
        return 1;
      }
      return 1;
    }
    if (focus == 3120 || focus == 3121) {
      if (k == SDLK_UP) { focus = 3110 + gs_comp_tab; return 1; }
      if (k == SDLK_DOWN) { if (showCards > 0) focus = 3140; return 1; }
      if (k == SDLK_RIGHT) {
        if (focus == 3120) {
          for (int i = 0; i < num_focus; i++) if (next_focus[i] == 3121) { focus = 3121; return 1; }
        }
        focus = 3130;
        return 1;
      }
      if (k == SDLK_LEFT && focus == 3121) {
        for (int i = 0; i < num_focus; i++) if (next_focus[i] == 3120) { focus = 3120; return 1; }
      }
      return 1;
    }
    if (focus == 3130) {
      if (k == SDLK_UP) { focus = 3100; return 1; }
      if (k == SDLK_LEFT) { focus = 3110 + gs_comp_tab; return 1; }
      if (k == SDLK_DOWN && showCards > 0) { focus = 3140 + (showCards > 2 ? 2 : showCards - 1); return 1; }
      return 1;
    }
    if (focus >= 3140 && focus < 3144) {
      int at = focus - 3140;
      if (k == SDLK_LEFT && at > 0) { focus--; return 1; }
      if (k == SDLK_RIGHT && at + 1 < showCards) { focus++; return 1; }
      if (k == SDLK_UP) {
        if (at >= 2) focus = 3130;
        else if (gs_comp_tab < 4) {
          int has3120 = 0;
          for (int i = 0; i < num_focus; i++) if (next_focus[i] == 3120) has3120 = 1;
          focus = has3120 ? 3120 : 3110 + gs_comp_tab;
        } else {
          focus = 3110 + gs_comp_tab;
        }
        return 1;
      }
      return 1;
    }
    focus = 3110 + gs_comp_tab;
    return 1;
  }

  /* Hub (E-01) */
  if (!strcmp(screen, "esportes-ligas")) {
    if (focus >= 1100 && focus <= 1107 && k == SDLK_DOWN) {
      gv_zone = 0;
      focus = gs_agenda_n > 0 ? 2060 : 2021;
      return 1;
    }
    if ((focus == 2021 || focus == 2010 || focus == 2001 || focus == 2002 || focus == 2003) && k == SDLK_UP) {
      focus = 1102;
      return 1;
    }
    if (focus == 2021 && k == SDLK_RIGHT) { focus = 2010; return 1; }
    if (focus == 2010 && k == SDLK_LEFT) { focus = 2021; return 1; }
    if (focus == 2010 && k == SDLK_RIGHT) { focus = 2001; return 1; }
    if (focus == 2001 && k == SDLK_LEFT) { focus = 2010; return 1; }
    if (focus == 2001 && k == SDLK_RIGHT) { focus = 2002; return 1; }
    if (focus == 2002 && k == SDLK_LEFT) { focus = 2001; return 1; }
    if (focus == 2002 && k == SDLK_RIGHT) { focus = 2003; return 1; }
    if (focus == 2003 && k == SDLK_LEFT) { focus = 2002; return 1; }
    if ((focus == 2060 || focus == 2061) && k == SDLK_UP) { focus = 2021; return 1; }
    if (k == SDLK_LEFT && (focus == 2060 || focus == 2062 || focus == 2070)) {
      gv_side_enter();
      return 1;
    }
    if (focus == 2061 && k == SDLK_RIGHT && gs_agenda_n > 0) { focus = 3000; return 1; }
    if (focus >= 3000 && focus < 3004) {
      if (k == SDLK_LEFT) { focus = 2060; return 1; }
      if (k == SDLK_UP && focus == 3000) { focus = 2001; return 1; }
      if (k == SDLK_DOWN && focus == 3000 + gs_agenda_n - 1) { focus = 2072; return 1; }
    }
    if (!nav_spatial(k)) {
      if (k == SDLK_LEFT) gv_side_enter();
      else if (k == SDLK_UP) focus = 1102;
    }
    return 1;
  }

  if (focus >= 1100 && focus <= 1105 && k == SDLK_DOWN) { gv_zone = 0; nav_spatial(k); return 1; }

  /* Overlays (E-03 esportes-ajustes & C-08 esportes-onde-assistir) */
  if (gv_overlay()) {
    if (num_focus) {
      int cur = -1;
      for (int i = 0; i < num_focus; i++) if (next_focus[i] == focus) { cur = i; break; }
      if (cur >= 0) {
        if (k == SDLK_UP && cur > 0) { focus = next_focus[cur - 1]; return 1; }
        if (k == SDLK_DOWN && cur + 1 < num_focus) { focus = next_focus[cur + 1]; return 1; }
        return 1;
      }
      focus = next_focus[0];
    }
    return 1;
  }

  if (focus >= 2200 && focus < 2206) {
    gs_prepare();
    int at = focus - 2200, i = gs_page * 3 + at, next = i;
    if (k == SDLK_LEFT) { if (at % 3 == 0) { gv_side_enter(); return 1; } next--; }
    else if (k == SDLK_RIGHT) { if (at % 3 == 2) return 1; next++; }
    else if (k == SDLK_UP) { if (i < 3) { nav_spatial(k); return 1; } next -= 3; }
    else if (k == SDLK_DOWN) next += 3;
    if (next >= 0 && next < gs_n) {
      if (next < gs_page * 3) gs_page--;
      if (next >= gs_page * 3 + 6) gs_page++;
      focus = 2200 + next - gs_page * 3;
    }
    return 1;
  }
  int catalog = focus >= 2500 && focus < 2506, news = focus >= 2600 && focus < 2606;
  int live = focus >= 2700 && focus < 2706;
  int sports = focus >= 2400 && focus < 2416;
  if (catalog || news || sports || live) {
    int ids[16], n = 0;
    if (sports) {
      for (int i = 0; i < esportes_modalidades_n(); i++)
        if ((!strcmp(screen, "esportes-modalidades-config") || esportes_habilitado(i)) &&
            gs_contains(i18n(esportes_modalidade(i)->nome))) ids[n++] = i;
    } else n = catalog ? gs_count : live ? gs_live(-1, NULL, NULL, NULL) : esportes_noticias_n();
    int base = catalog ? 2500 : news ? 2600 : live ? 2700 : 2400;
    int at = gs_page * 6 + focus - base;
    if (sports) { at = -1; for (int i = 0; i < n; i++) if (ids[i] == focus - base) at = i; }
    if (k == SDLK_LEFT && at % 3 == 0) { gv_side_enter(); return 1; }
    if (k == SDLK_RIGHT && at % 3 == 2) return 1;
    int next = at + (k == SDLK_LEFT ? -1 : k == SDLK_RIGHT ? 1 : k == SDLK_UP ? -3 : 3);
    if (k == SDLK_UP && at < 3) { nav_spatial(k); return 1; }
    if (next >= 0 && next < n) { gs_page = next / 6; focus = base + (sports ? ids[next] : next % 6); }
    return 1;
  }
  if (focus == 2076) { nav_spatial(k); return 1; }
  if (focus >= 2070 && focus < 2076) {
    int i = focus - 2070, j = i;
    if (k == SDLK_LEFT && i == 0) { gv_side_enter(); return 1; }
    if (k == SDLK_LEFT && i > 0) j--;
    else if (k == SDLK_RIGHT && i < 5) j++;
    else if (k == SDLK_DOWN) { int at = i / 2; if (at >= gs_shelf_n[0]) at = gs_shelf_n[0] ? gs_shelf_n[0] - 1 : 0; focus = 3000 + at; return 1; }
    else if (k == SDLK_UP) { nav_spatial(k); return 1; }
    focus = 2070 + j;
    return 1;
  }
  if (focus >= 2000 && k == SDLK_UP) { if (nav_spatial(k)) return 1; focus = 1102; return 1; }
  if (focus >= 2000 && (k == SDLK_LEFT || k == SDLK_RIGHT || k == SDLK_DOWN)) { nav_spatial(k); return 1; }
  return 0;
}

static void gs_tick(void) {
  if (!gv_sports()) {
    if (gs_started) gs_reset();
    return;
  }
  gs_start();
  if (!strcmp(screen, "esportes-evento") || !strcmp(screen, "esportes-onde-assistir")) gs_watch_step();
  if (player_aberto() && !player_mini_no_guia_ativo()) return;
  esportes_pedir_favoritos(0);
  esportes_passo();
  esportesui_fontes_passo();
  if (!strcmp(screen, "esportes-liga") && gs_comp_league.id[0]) {
    if (SDL_GetTicks() - gs_refresh >= 60000 && !esportes_carregando()) {
      esportes_pedir_eventos(gs_sport, &gs_comp_league, 1);
      gs_refresh = SDL_GetTicks();
    }
  } else if (gs_picker_open || !strcmp(screen, "esportes-ligas") || !strcmp(screen, "esportes-hoje") ||
             !strcmp(screen, "esportes-proximos") || !strcmp(screen, "esportes-resultados")) {
    int spFilter = gs_picker_open ? gs_picker_sport : gs_sport;
    esportes_catalogo_visiveis();
    int n = 0;
    for (int i = 0; i < esportes_catalogo_n() && n < 8; i++) {
      const EspLiga *l = esportes_catalogo_liga(i);
      int m = esportes_catalogo_modalidade(i);
      if (l && gs_visible(m, l->id) && (spFilter < 0 || spFilter == m)) { esportes_catalogo_pedir(i); n++; }
    }
  }
}

static void gv_sports_header(const char *title, const char *sub, const char *unused) {
  (void)unused;
  if (!strcmp(screen, "esportes-ligas") || !strcmp(screen, "esportes-liga")) return;
  gv_label(TXT_ILHA_TITULO, title, GV_MX, 214, 920, 0);
  if (sub && *sub) gv_label(TXT_ILHA_CORPO, sub, GV_MX, 272, 920, 1);
  gv_button(2001, i18n("Meus times"), "aj_star", GV_MX + GV_MW - 410, 190, 210, 0, 1);
  gv_button(2002, i18n("Ajustes"), "aj_sliders-horizontal", GV_MX + GV_MW - 188, 190, 188, 0, 1);
}

static int gs_empty_state(const char *page) {
  if (!strcmp(page, "esportes-canais")) return 0;
  if (!strcmp(page, "esportes-noticias")) return esportes_noticias_estado() == 0 ? 1 : esportes_noticias_estado() < 0 ? -1 : 0;
  if (!strcmp(page, "esportes-favoritos")) return esportes_favoritos_carregando() ? 1 : esportes_favoritos_erro() ? -1 : 0;
  if (!strcmp(page, "esportes-liga")) return esportes_carregando() ? 1 : esportes_erro() ? -1 : 0;
  if (esportes_catalogo_carregando() || esportes_carregando()) return 1;
  if (esportes_erro()) return -1;
  for (int i = 0; i < gs_count; i++) if (esportes_catalogo_estado(gs_indices[i]) < 0) return -1;
  return 0;
}

static void gs_retry(void) {
  if (!strcmp(screen, "esportes-liga") && gs_comp_league.id[0]) {
    esportes_pedir_eventos(gs_sport, &gs_comp_league, 1);
    esportes_pedir_classificacao(gs_sport, &gs_comp_league);
  } else {
    esportes_catalogo_iniciar(gs_sport, 1);
    esportes_pedir_favoritos(1);
    esportes_noticias_pedir(1);
  }
}

static void gs_empty_draw(float y, int state, int action) {
  if (state > 0) {
    float alpha = 0.06f + 0.025f * sinf(SDL_GetTicks() * 0.003f);
    for (int j = 0; j < 3; j++) {
      float x = GV_MX + j * GS_CARD_STEP;
      plrui_cartao((GfxRect){x, y, GS_CARD_W, 290}, 22, 1);
      if (!j) {
        plrui_anel_solto(x + 36, y + 33, 22, SDL_GetTicks(), 0.8f);
        gv_label(TXT_ILHA_SUB, i18n("Carregando…"), x + 58, y + 22, GS_CARD_W - 82, 1);
      } else gs_cor((GfxRect){x + 24, y + 24, 210, 14}, 7.0f, NV_C_TEXT_PRIMARY, alpha);
      for (int p = 0; p < 2; p++) {
        gs_cor((GfxRect){x + 24, y + 64 + p * 76, 60, 60}, 30.0f, NV_C_TEXT_PRIMARY, alpha);
        gs_cor((GfxRect){x + 104, y + 86 + p * 76, 240, 18}, 9.0f, NV_C_TEXT_PRIMARY, alpha);
      }
      gs_cor((GfxRect){x + 24, y + 244, 170, 14}, 7.0f, NV_C_TEXT_PRIMARY, alpha);
    }
    return;
  }
  int failed = state < 0;
  GfxRect r = {GV_MX, y, GV_MW, 230};
  plrui_cartao(r, (float)NV_R_PANEL, 1);
  gfx_icone((GfxRect){r.x + 32, y + 40, 48, 48}, failed ? "aj_wifi-off" : "aj_calendar", GFX_TOK_RGBA(NV_C_GLASS_FG_66));
  gv_label(TXT_ILHA_NOME, i18n(failed ? "Não foi possível atualizar os eventos" : "Nenhum resultado"), r.x + 108, y + 42, r.w - 150, 0);
  if (failed) {
    gv_label(TXT_ILHA_SUB, i18n("Não foi possível carregar. Use Atualizar para tentar novamente."), r.x + 108, y + 90, r.w - 150, 1);
    gv_button(action, i18n("Atualizar"), "aj_rotate-cw", r.x + 108, y + 144, 210, 0, 0);
  }
}
static void gs_empty(float y) { gs_empty_draw(y, gs_empty_state(screen), 2034); }

typedef struct {
  GfxMini image;
  char title[300], sub[200], icon[80];
  float scale, textScale, focus;
  int glass, focused;
  unsigned missing;
  Uint32 retry;
} GSCard;
static GSCard gs_cards[6];
static unsigned gs_card_next;
static void gs_cards_clear(void) {
  for (int i = 0; i < 6; i++) { gfx_mini_liberar(&gs_cards[i].image); gs_cards[i].title[0] = 0; }
}
static void gs_card_content(const char *title, const char *sub, const char *icon, float x, float y) {
  if (icon && *icon) gfx_icone((GfxRect){x + 24, y + 24, 48, 48}, icon, GFX_TOK_RGBA(NV_C_GLASS_FG_88));
  txt_bloco_bruto(TXT_ILHA_NOME, title, GFX_TOK_BYTES(NV_C_GLASS_FG), x + 24, y + 100, GS_CARD_W - 48, 32.0f, 1, 2);
  gv_label(TXT_ILHA_SUB, sub, x + 24, y + 186, GS_CARD_W - 48, 1);
}
static void gs_card(int id, const char *title, const char *sub, const char *icon, float x, float y) {
  GfxRect r = {x, y, GS_CARD_W, 232};
  GSCard *c = NULL;
  int focused = gv_btn_foc(id);
  for (int i = 0; i < 6; i++)
    if (!strcmp(gs_cards[i].title, title) && !strcmp(gs_cards[i].sub, sub) && !strcmp(gs_cards[i].icon, icon)) { c = &gs_cards[i]; break; }
  if (!c) { c = &gs_cards[gs_card_next++ % 6]; c->focus = 0; }
  c->focus = gv_reduzir_movimento() ? (float)focused : (float)f05_mola1_passo(c->focus, focused ? 1.0 : 0.0, gv_dt, F05_K_FOCO);
  float k = 1.0f + 0.08f * c->focus;
  GfxRect raised = {r.x - (k - 1) * r.w * 0.5f, r.y - (k - 1) * r.h * 0.5f, r.w * k, r.h * k};
  plrui_cartao(raised, (float)NV_R_CONTAINER, 1);
  if (c->focus > 0.002f) gv_linha_foco(raised, (float)NV_R_CONTAINER, c->focus);
  float scale = gfx_escala();
  int dirty = !c->image.tex || strcmp(c->title, title) || strcmp(c->sub, sub) || strcmp(c->icon, icon) ||
    c->image.w != (int)ceilf(r.w * scale) || c->scale != scale || c->textScale != gfx_escala_txt() ||
    c->glass != ajustes_vidro() || c->focused != focused || (c->missing && SDL_GetTicks() - c->retry >= 250);
  if (!gfx_mini_ativo() && gfx_mini_alvo(&c->image, (int)ceilf(r.w * scale), (int)ceilf(r.h * scale))) {
    if (dirty) {
      unsigned missing = tex_n_falta;
      int pending = txt_pendentes;
      float opacity = gfx_opacidade_grupo;
      gfx_opacidade_grupo = 1;
      gfx_mini_comecar(&c->image, 0, 0, scale);
      gs_card_content(title, sub, icon, 0, 0);
      gfx_mini_terminar();
      gfx_opacidade_grupo = opacity;
      snprintf(c->title, sizeof c->title, "%s", title);
      snprintf(c->sub, sizeof c->sub, "%s", sub);
      snprintf(c->icon, sizeof c->icon, "%s", icon);
      c->scale = scale; c->textScale = gfx_escala_txt(); c->glass = ajustes_vidro();
      c->focused = focused; c->missing = tex_n_falta != missing || txt_pendentes != pending;
      c->retry = SDL_GetTicks();
    }
    gfx_mini_desenhar(&c->image, raised, (float)NV_R_CONTAINER, 1);
  } else gs_card_content(title, sub, icon, x, y);
  ponteiro_alvo(r.x, r.y, r.w, r.h, point_focus, point_activate, id, 0);
  gv_registra(id, r.x, r.y, r.w, r.h);
}
static void gs_pager(int n, int per) {
  int max = n ? (n - 1) / per : 0;
  if (gs_page > max) gs_page = max;
}
static int gs_live(int nth, const char **id, const char **name, const char **group) {
  static int indices[G5_CAP], n;
  static unsigned revision;
  static Uint32 checked;
  static uint64_t session;
  static char filter[140];
  Uint32 now = SDL_GetTicks();
  unsigned current = guia_busca_revisao();
  if (!checked || revision != current || now - checked >= 2000 || session != perfis_sessao_geracao() || strcmp(filter, query)) {
    n = 0;
    const char *cid, *title, *cat, *base;
    for (int i = 0; guia_canal_regra_campos(i, NULL, NULL, NULL, NULL, NULL) && n < G5_CAP; i++) {
      if (!guia_canal_campos(i, &cid, &title, NULL, &cat, &base) ||
          !guia_canal_esporte(title, cat) || !g5ui_channel_allowed(cid, title, cat, base) ||
          (!gs_contains(title) && !gs_contains(cat))) continue;
      indices[n++] = i;
    }
    revision = current;
    checked = now ? now : 1;
    session = perfis_sessao_geracao();
    snprintf(filter, sizeof filter, "%s", query);
  }
  if (nth >= 0 && nth < n) guia_canal_campos(indices[nth], id, name, NULL, group, NULL);
  return n;
}

#include "guiav5_esportes_seguir.inc"
#include "guiav5_esportes_hub.inc"

static void gs_hold(int id, int unused) {
  (void)unused;
  focus = id;
  int i = gs_page * 3 + id - 2200;
  if (i >= 0 && i < gs_n) {
    gs_watch_abrir(&gs_games[i], (GfxRect){1152.0f, 324.0f, 720.0f, 405.0f});
  }
}

static void gv_sports_screen_base(void) {
  if (!strcmp(screen, "esportes-evento")) { gs_event_draw(); return; }
  if (!gv_overlay()) gs_prepare();
  if (!strcmp(screen, "esportes-ajustes")) { gs_ajustes_draw(); return; }
  if (!strcmp(screen, "esportes-onde-assistir")) { gs_watch_sheet_draw(); return; }
  if (!strcmp(screen, "esportes-ligas")) { gs_hub(); return; }
  if (!strcmp(screen, "esportes-liga")) { gs_comp_draw(); return; }

  int per = (!strcmp(screen, "esportes-favoritos") || !strcmp(screen, "esportes-hoje") ||
             !strcmp(screen, "esportes-proximos") || !strcmp(screen, "esportes-resultados")) ? 3 : 6;
  int n = per == 3 ? gs_n : !strcmp(screen, "esportes-noticias") ? esportes_noticias_n() : gs_count;
  if (per == 3 && gs_page * per >= n) gs_page = n ? (n - 1) / per : 0;

  const char *title = i18n("Esportes"), *sub = "";
  for (int i = 0; i < 6; i++) if (!strcmp(screen, gs_pages[i])) title = i18n(gs_sections[i]);
  if (!strcmp(screen, "esportes-catalogo")) { title = i18n("Ligas"); sub = gs_sport >= 0 ? i18n(esportes_modalidade(gs_sport)->nome) : i18n("Todos"); }
  if (!strcmp(screen, "esportes-visibilidade")) title = i18n("Ligas visíveis");
  if (!strcmp(screen, "esportes-modalidades-config")) title = i18n("Esportes neste perfil");
  if (!strcmp(screen, "esportes-canais")) title = i18n("Canais ao vivo");
  if (!strcmp(screen, "esportes-times")) title = i18n("Escolher times");
  gv_sports_header(title, sub, NULL);

  int live = !strcmp(screen, "esportes-canais") ? gs_live(-1, NULL, NULL, NULL) : 0;
  gv_button(2020, i18n("Voltar"), "pl_chevron-left", GV_MX, 314, 180, 0, 1);
  gv_button(2021, i18n("Buscar esportes"), "aj_search", GV_MX + 196, 314, 260, 0, 1);
  if (!strcmp(screen, "esportes-canais")) {
    if (gs_page * 6 >= live) gs_page = 0;
    for (int j = 0; j < 6 && gs_page * 6 + j < live; j++) {
      const char *id = NULL, *name = NULL, *group = NULL;
      gs_live(gs_page * 6 + j, &id, &name, &group);
      gs_card(2700 + j, name, group, "aj_activity", GV_MX + (j % 3) * GS_CARD_STEP, 392 + (j / 3) * 264);
    }
    if (!live) gs_empty(410);
    gs_pager(live, 6);
    return;
  }
  if (!strcmp(screen, "esportes-favoritos")) gv_button(2022, i18n("Escolher times"), "aj_plus", GV_MX + 472, 314, 300, 0, 1);
  if (!strcmp(screen, "esportes-times")) { gs_team_draw(); return; }
  if (!strcmp(screen, "esportes-favoritos") && !gs_n) {
    if (esportes_favoritos_carregando() || esportes_favoritos_erro()) { gs_empty(412); return; }
    float x = gv_sheet_base(GV_MX, 412, GV_MW, 300);
    gfx_icone((GfxRect){x, 450, 48, 48}, "aj_star", GFX_TOK_RGBA(NV_C_GLASS_FG_88));
    int has_teams = esportes_favoritos_times() > 0;
    gv_label(TXT_ILHA_NOME, i18n(has_teams ? "Nenhum jogo ao vivo ou próximo" : "Escolha seus times favoritos"), x + 76, 448, 1100, 0);
    if (has_teams) gv_label(TXT_ILHA_SUB, i18n("Escolha seus times favoritos"), x + 76, 500, 1200, 1);
    return;
  }
  if (!strcmp(screen, "esportes-artigo")) {
    const EspNoticia *a = esportes_noticia(gs_article);
    if (!a) return;
    gv_label(TXT_ILHA_SUB, a->origem[0] ? a->origem : "ESPN", GV_MX, 400, GV_MW, 1);
    txt_bloco_bruto(TXT_ILHA_NOME, a->titulo, GFX_TOK_BYTES(NV_C_GLASS_FG), GV_MX, 448, GV_MW, 38.0f, 1, 4);
    txt_bloco_bruto(TXT_ILHA_CORPO, a->resumo, GFX_TOK_BYTES(NV_C_GLASS_FG_88), GV_MX, 610, GV_MW, 34.0f, 1, 8);
    return;
  }
  if (!strcmp(screen, "esportes-modalidades") || !strcmp(screen, "esportes-modalidades-config")) {
    int config = !strcmp(screen, "esportes-modalidades-config"), ids[16], nMod = 0;
    for (int m = 0; m < esportes_modalidades_n(); m++)
      if ((config || esportes_habilitado(m)) && gs_contains(i18n(esportes_modalidade(m)->nome))) ids[nMod++] = m;
    for (int j = 0; j < 6 && gs_page * 6 + j < nMod; j++) {
      int m = ids[gs_page * 6 + j];
      const EspModalidade *s = esportes_modalidade(m);
      char icon[80];
      snprintf(icon, sizeof icon, "esp_%s", s->id);
      gs_card(2400 + m, i18n(s->nome), i18n(config ? (esportes_habilitado(m) ? "Ligado" : "Desligado") : "Ligas"),
              icon, GV_MX + (j % 3) * GS_CARD_STEP, 392 + (j / 3) * 264);
    }
    gs_pager(nMod, 6);
    return;
  }
  if (!strcmp(screen, "esportes-catalogo") || !strcmp(screen, "esportes-visibilidade")) {
    int config = !strcmp(screen, "esportes-visibilidade");
    for (int j = 0; j < 6 && gs_page * 6 + j < gs_count; j++) {
      int k = gs_indices[gs_page * 6 + j], m = esportes_catalogo_modalidade(k);
      const EspLiga *l = esportes_catalogo_liga(k);
      float x = GV_MX + (j % 3) * GS_CARD_STEP, y = 392 + (j / 3) * 264;
      gs_card(2500 + j, l->nome, i18n(config ? (esportes_liga_habilitada(m, l->id) ? "Ligado" : "Desligado") : esportes_modalidade(m)->nome), "", x, y);
      esportesui_fundo((GfxRect){x + 300, y + 16, 140, 76}, m, 0);
      esportesui_logo(l->logo, m, (GfxRect){x + 24, y + 18, 68, 68});
    }
    if (!gs_count) gs_empty(410);
    gs_pager(gs_count, 6);
    return;
  }
  if (!strcmp(screen, "esportes-noticias")) {
    int nNews = esportes_noticias_n();
    for (int j = 0; j < 6 && gs_page * 6 + j < nNews; j++) {
      const EspNoticia *a = esportes_noticia(gs_page * 6 + j);
      gs_card(2600 + j, a->titulo, a->origem[0] ? a->origem : "ESPN", "aj_scroll-text",
              GV_MX + (j % 3) * GS_CARD_STEP, 392 + (j / 3) * 264);
    }
    if (!nNews) gs_empty(410);
    gs_pager(nNews, 6);
    return;
  }

  if (strcmp(gs_grid_page, screen)) { snprintf(gs_grid_page, sizeof gs_grid_page, "%s", screen); gs_grid_row = (float)gs_page; gs_grid_v = 0; }
  gs_grid_row = anim_mola2(&gs_grid_v, gs_grid_row, (float)gs_page, gv_dt, T21_SCROLL);
  int first = (int)floorf(fmaxf(0, gs_grid_row)) * 3;
  gfx_recorte(GV_MX - 24, 388, GV_MW + 48, 636);
  for (int i = first; i < gs_n && i < first + 9; i++) {
    int j = i - gs_page * 3, id = 2200 + j;
    GfxRect r = {GV_MX + (i % 3) * GS_CARD_STEP, 410 + (i / 3 - gs_grid_row) * 312, GS_CARD_W, 282};
    esportesui_cartao(&gs_games[i], r, j >= 0 && j < 6 && gv_btn_foc(id), 24 + i % 8);
    gs_follow_badge(&gs_games[i], r);
    if (j >= 0 && j < 6) {
      ponteiro_alvo(r.x, r.y, r.w, r.h, point_focus, point_activate, id, 0);
      ponteiro_alvo_segurar(gs_hold);
      gv_registra(id, GV_MX + (i % 3) * GS_CARD_STEP, 410 + (j / 3) * 312, GS_CARD_W, 282);
    }
  }
  gfx_sem_recorte();
  if (!gs_n) gs_empty(420);
  if (esportes_erro() && gs_n) {
    gfx_icone((GfxRect){GV_MX, 372, 22, 22}, "aj_wifi-off", GFX_TOK_RGBA(NV_C_GLASS_FG_66));
    gv_label(TXT_ILHA_SUB, i18n("Não foi possível atualizar os eventos"), GV_MX + 34, 372, GV_MW - 34, 1);
  }
  gs_pager(gs_n, 3);
}

static void gv_sports_screen(void) {
  int regSaved = gv_reg;
  if (gs_picker_open && !gv_overlay()) gv_reg = 0;
  gv_sports_screen_base();
  gv_reg = regSaved;
  if ((gs_picker_open || gs_picker_ilha.ativa) && !gv_overlay()) gs_picker_draw();
}

static int gs_activate(void) {
  if (gs_picker_activate()) return 1;
  if (gs_hub_activate()) return 1;
  if (focus == 2034 && strcmp(screen, "esportes-ajustes")) { gs_retry(); return 1; }

  /* Competition page (E-05 / E-06 / E-07) actions */
  if (!strcmp(screen, "esportes-liga")) {
    int allIds[ESP_MAX_EVENTOS], tabIds[ESP_MAX_EVENTOS], nAll = 0, nTab = 0;
    gs_comp_collect_eventos(allIds, &nAll, 0);
    gs_comp_collect_eventos(tabIds, &nTab, gs_comp_tab <= 3 ? gs_comp_tab : 0);
    if (focus == 3100) {
      gs_picker_abrir(3100, gs_sport >= 0 ? gs_sport : 0, 1);
      return 1;
    }
    if (focus >= 3110 && focus <= 3114) {
      gs_comp_tab = focus - 3110;
      return 1;
    }
    if (focus == 3120 && nTab > 0) {
      const EspEvento *ev = &gs_games[tabIds[0]];
      if (ev->estado == 0 && ev->inicio > time(NULL)) {
        gs_selected = *ev;
        snprintf(gs_reminder_id, sizeof gs_reminder_id, "sport:%.16s:%.24s:%.40s", ev->modalidade, ev->ligaId, ev->id);
        gs_remind();
      } else {
        char cid[128] = "";
        if (espcasar_resolver_canal_preferido(ev, cid, sizeof cid, NULL, 0, NULL, 0) && cid[0]) {
          guia_pedir_canal_id(cid);
        } else {
          gs_event_open_origem(ev, 0, 0, GS_ORIGEM_COMP, (GfxRect){1152.0f, 324.0f, 720.0f, 405.0f});
        }
      }
      return 1;
    }
    if (focus == 3121 && nTab > 0) {
      gs_event_open_origem(&gs_games[tabIds[0]], 0, 0, GS_ORIGEM_COMP, (GfxRect){1152.0f, 324.0f, 720.0f, 405.0f});
      return 1;
    }
    if (focus == 3130 && nAll > 0) {
      int at = gs_comp_sel_idx < nAll ? gs_comp_sel_idx : 0;
      gs_watch_abrir(&gs_games[allIds[at]], (GfxRect){1152.0f, 324.0f, 720.0f, 405.0f});
      return 1;
    }
    if (focus >= 3140 && focus < 3144) {
      int at = focus - 3140;
      if (at < nAll) {
        gs_event_open_origem(&gs_games[allIds[at]], 1, 0, GS_ORIGEM_COMP, (GfxRect){1152.0f, 324.0f, 720.0f, 405.0f});
      }
      return 1;
    }
    return 1;
  }

  /* Match Center (C-01..C-07) actions */
  if (!strcmp(screen, "esportes-evento")) {
    if (gs_evento_em_saida()) return 1;
    if (focus == 2020) gs_back();
    else if (focus == 2094) gs_mc_alternar_detalhes();
    else if (focus == 2095) gs_watch_abrir(&gs_selected, gs_evento_video_rect_atual());
    else if (focus == 2096) gs_dvr_alternar();
    else if (focus >= 2090 && focus <= 2093) gs_tab_definir(focus - 2090);
    else if (focus >= 2080 && focus < 2080 + gs_watch_n) guia_pedir_canal_id(gs_watch[focus - 2080].id);
    else if (focus == 2088) gs_remind();
    else if (focus == 2089 && gs_follow_action && gs_selected.estado <= 1) gs_follow_action(&gs_selected);
    return 1;
  }

  if (focus >= 2700 && focus < 2706) {
    const char *id = NULL;
    gs_live(gs_page * 6 + focus - 2700, &id, NULL, NULL);
    if (id) guia_pedir_canal_id(id);
    return 1;
  }
  if (focus == 2076) { gs_open("esportes-canais"); return 1; }
  if (focus == 2000) {
    gs_depth = gs_page = 0; gs_sport = -1;
    gs_hub_league[0] = 0; gs_hub_league_name[0] = 0; query[0] = 0;
    esportes_catalogo_iniciar(-1, 0);
    gv_go("esportes-ligas");
    return 1;
  }
  if (focus == 2001) { gs_open("esportes-favoritos"); esportes_pedir_favoritos(0); return 1; }
  if (focus == 2002) { gs_open("esportes-ajustes"); return 1; }
  if (focus == 2020) { gs_back(); return 1; }
  if (focus == 2021) { input(5, "Buscar esportes", query, 0); return 1; }
  if (focus == 2022) {
    gs_choosing = 1;
    gs_sport = -1;
    gs_open("esportes-modalidades");
    return 1;
  }
  if (focus >= 2070 && focus < 2076) {
    gs_choosing = 0;
    int k = focus - 2070;
    gs_open(gs_pages[k]);
    if (k == 5) esportes_noticias_pedir(0);
    return 1;
  }

  /* E-03 Sports Adjustments inline toggles */
  if (!strcmp(screen, "esportes-ajustes")) {
    if (focus >= 2050 && focus < 2050 + gs_ajustes_nligas) {
      int k = gs_ajustes_ligas[focus - 2050];
      int m = esportes_catalogo_modalidade(k);
      const EspLiga *l = esportes_catalogo_liga(k);
      if (l) {
        if (!esportes_liga_habilitar(m, l->id, !esportes_liga_habilitada(m, l->id))) {
          glem_aviso_curto(i18n("Não foi possível salvar"));
        }
        gs_revision = ~0u;
      }
      return 1;
    }
    if (focus == 2030) gs_open("esportes-modalidades-config");
    else if (focus == 2031) gs_open("esportes-visibilidade");
    else if (focus == 2032 && !esportes_fundo_definir_qualidade((esportes_fundo_qualidade() + 1) % 3)) glem_aviso_curto(i18n("Não foi possível salvar"));
    else if (focus == 2033) { gs_choosing = 1; gs_sport = -1; gs_open("esportes-modalidades"); }
    else if (focus == 2035 && !espcasar_definir(!espcasar_ligado())) glem_aviso_curto(i18n("Não foi possível salvar"));
    else if (focus == 2036) { gs_definir_sem_spoiler(!gs_sem_spoiler()); gs_revision = ~0u; }
    else if (focus == 2037) { glem_definir_autosintonia(!glem_autosintonia_ativa()); }
    else if (focus == 2038) { gs_so_meus_times = !gs_so_meus_times; gs_revision = ~0u; }
    else if (focus == 2034) { esportes_catalogo_iniciar(gs_sport, 1); esportes_pedir_favoritos(1); esportes_noticias_pedir(1); gs_back(); }
    return 1;
  }

  /* C-08 Where to Watch: check mark ONLY after confirmed playback! */
  if (!strcmp(screen, "esportes-onde-assistir")) {
    if (focus == 2049) { gs_back(); return 1; }
    if (gs_watch_sheet_mode && gs_watch_n > 0 && focus >= 2040 && focus < 2040 + (gs_watch_n > 4 ? 4 : gs_watch_n)) {
      int idx = focus - 2040;
      char playing[128] = "";
      if (gs_watch_player_confirmed(playing, sizeof playing) &&
          gs_watch_id_match(playing, gs_watch[idx].id)) {
        snprintf(gs_watch_active_id, sizeof gs_watch_active_id, "%s", gs_watch[idx].id);
        espcasar_preferir_canal(&gs_selected, -1, gs_watch[idx].id, gs_watch[idx].name);
        gs_watch_clear_pending();
        gs_back();
        return 1;
      }
      int enqueued = guia_pedir_canal_id(gs_watch[idx].id);
      if (enqueued) {
        /* Request enqueued: mark pending, do NOT set gs_watch_active_id or save pref yet! */
        snprintf(gs_watch_pending_id, sizeof gs_watch_pending_id, "%s", gs_watch[idx].id);
        snprintf(gs_watch_pending_name, sizeof gs_watch_pending_name, "%s", gs_watch[idx].name);
        gs_watch_pending_close = 1;
        gs_watch_pending_stale_fail = video_falhou() ? 1 : 0;
        snprintf(gs_watch_pending_stale_id, sizeof gs_watch_pending_stale_id, "%s",
                 player_id_canal() ? player_id_canal() : "");
        gs_watch_keep_after_fail = 0;
        gs_watch_sync_active();
      } else {
        /* Enqueue failed: preserve previous active channel & restore focus to it. */
        gs_watch_clear_pending();
        glem_aviso_curto(i18n("Não foi possível salvar"));
        gs_watch_restore_focus_active();
      }
      return 1;
    }
    if (focus >= 2040 && focus < 2040 + gs_selected.nParticipantes) {
      if (!esportes_alternar_favorito(&gs_selected, focus - 2040)) glem_aviso_curto(i18n("Não foi possível salvar"));
      gs_revision = ~0u;
    } else if (focus == 2040 + gs_selected.nParticipantes) {
      gs_follow_toggle(&gs_selected);
    }
    esportes_seguir_lembretes();
    return 1;
  }

  if (focus >= 2400 && focus < 2416) {
    int m = focus - 2400;
    if (!strcmp(screen, "esportes-modalidades-config")) {
      if (!esportes_habilitar(m, !esportes_habilitado(m))) glem_aviso_curto(i18n("Não foi possível salvar"));
      gs_revision = ~0u;
    } else {
      gs_open("esportes-catalogo");
      gs_sport = m;
      esportes_catalogo_iniciar(m, 0);
    }
    return 1;
  }
  if (focus >= 2500 && focus < 2506) {
    int pos = gs_page * 6 + focus - 2500;
    if (pos >= gs_count) return 1;
    int k = gs_indices[pos], m = esportes_catalogo_modalidade(k);
    const EspLiga *l = esportes_catalogo_liga(k);
    if (!l) return 1;
    if (!strcmp(screen, "esportes-visibilidade")) {
      if (!esportes_liga_habilitar(m, l->id, !esportes_liga_habilitada(m, l->id))) glem_aviso_curto(i18n("Não foi possível salvar"));
    } else {
      EspLiga chosen = *l;
      gs_open(gs_choosing ? "esportes-times" : "esportes-liga");
      gs_league = k;
      gs_sport = m;
      gs_comp_league = chosen;
      gs_comp_tab = 0;
      esportes_catalogo_suspender();
      if (gs_choosing) esportes_pedir_times(m, &gs_comp_league);
      else {
        esportes_pedir_eventos(m, &gs_comp_league, 0);
        esportes_pedir_classificacao(m, &gs_comp_league);
        gs_comp_loaded_sport = m;
        snprintf(gs_comp_loaded_id, sizeof gs_comp_loaded_id, "%s", chosen.id);
      }
      gs_refresh = SDL_GetTicks();
    }
    return 1;
  }
  if (focus >= 2800 && focus < 2806 && !strcmp(screen, "esportes-times")) {
    gs_team_collect();
    int at = gs_page * 6 + focus - 2800;
    if (at < gs_team_n) {
      EspEvento e = gs_team_event(gs_team_ids[at]);
      if (!esportes_seguir_time(&e, 0, !esportes_segue_time(&e, 0))) glem_aviso_curto(i18n("Não foi possível salvar"));
    }
    return 1;
  }
  if (focus >= 2600 && focus < 2606) { gs_article = gs_page * 6 + focus - 2600; gs_open("esportes-artigo"); return 1; }
  if (focus >= 2200 && focus < 2206) {
    int i = gs_page * 3 + focus - 2200;
    if (i < gs_n) gs_event_open(&gs_games[i]);
    return 1;
  }
  return 1;
}
