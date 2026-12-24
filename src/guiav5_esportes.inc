/* Fluxo 05 · Trilha 1D: Esportes (E-01..03, E-05..07), Match Center (C-01..08)
 * e contratos de movimento T0/T0b/T0b-R/T1..T3/T5/T6/T7 via src/f05_mov.h. */
#define ESPOLIR_IMPLEMENTED 1
#include "esportes_casar.h"
/* Paginas de lista de Esportes (agenda, times, ligas, noticias, canais): duas
 * colunas da linha de agenda do Hub (E-01). gs_page e a primeira linha visivel
 * e o id do foco conta a partir dela. */
#define GS_LISTA_COLS 2
#define GS_LISTA_LIN 6
#define GS_LISTA_VIS (GS_LISTA_COLS*GS_LISTA_LIN)
#define GS_LISTA_Y 216.0f
#define GS_LISTA_H 128.0f
#define GS_LISTA_VAO 56.0f
#define GS_MOD_COLS 4
#define GS_MOD_LIN 3

/* --- Shared NV_* token & material helpers (0 hex literals, 0 blur in Solid) --- */
static void gs_cor(GfxRect r, float raioPx, unsigned tok, float a) {
  if (r.w <= 0.0f || r.h <= 0.0f || a <= 0.002f) return;
  gfx_cor(r, raioPx / r.h, GFX_TOK_RGB(tok), GFX_TOK_A(tok) * a);
}
static void gs_anel(GfxRect r, float raioPx, float esp, unsigned tok, float a) {
  if (r.w <= 0.0f || r.h <= 0.0f || a <= 0.002f) return;
  gfx_anel(r, raioPx / r.h, esp, GFX_TOK_RGB(tok), GFX_TOK_A(tok) * a);
}
/* Foco de cartao com foto. No Solido a placa de foco e opaca e tapava a foto: fica
 * so o veu de linha, e o anel com o contorno ligado. Quem diz o foco e o tamanho. */
static void gs_foco_foto(GfxRect r, float raioPx, float f) {
  if (ajustes_vidro()) { gv_linha_foco(r, raioPx, f); return; }
  gs_cor(r, raioPx, NV_C_GLASS_ROW_FOCUS, f);
  if (ajustes_vidro_contorno()) gs_anel(r, raioPx, 2.0f, NV_C_TEXT_PRIMARY, f);
}
/* O tamanho desse cartao: cresce no lugar como um botao, ate a folga do vizinho. */
static GfxTransforma gs_foto_ini(int id, int foc, GfxRect r, float folga) {
  return gv_ff_ini(gv_ff_dono(id), id, foc, r, fminf(MOVF_BOTAO, 1.0f + 2.0f * folga / fmaxf(r.w, 1.0f)));
}
/* Nas listas que rolam o id do foco e a posicao na tela; a chave e o item, para
 * o foco apagar na linha que saiu e nao na que tomou o lugar dela. */
static int gs_chave;
static float gs_ff(int id) { return gv_ff_de(gv_ff_dono(id), gs_chave ? gs_chave : id, gv_btn_foc(id)); }
/* A linha larga so afunda no OK, com a mesma chave da luz. */
static GfxTransforma gs_afunda(int id, GfxRect r) { return gv_ff_ini(gv_ff_dono(id), gs_chave ? gs_chave : id, gv_btn_foc(id), r, 1.0f); }
/* Placa de foco em papel claro ou no acento, conforme o ajuste, e a tinta dela. */
static unsigned gs_foco_tinta(float f, unsigned repouso) {
  return gd_mistura(repouso, ajustes_foco_acento() ? gd_tinta_foco() : GD_PAPEL_TINTA, gv_ff_tinta(f));
}
static unsigned gs_foco_placa(GfxRect r, float raio, float f, int pilula, unsigned repouso) {
  int acento = ajustes_foco_acento();
  if (!acento) gd_papel_foco(r, raio, f);
  else if (pilula) plrui_pilula_foco(r, f);
  else plrui_linha_foco(r, raio, f);
  return gs_foco_tinta(f, repouso);
}
static void gs_sombra(GfxRect r, float raioPx, float a) {
  if (r.w <= 0.0f || r.h <= 0.0f || a <= 0.002f) return;
  gfx_sombra_sob((GfxRect){r.x - 16.0f, r.y - 4.0f, r.w + 32.0f, r.h + 30.0f},
                 1.0f, 0.0f, 0.5f, GFX_TOK_RGB(NV_C_FLOW00_SHADOW),
                 GFX_TOK_A(NV_C_FLOW00_SHADOW) * a, r, raioPx, a);
}
/* Pilula das pranchas de Esportes: repouso neutro na superficie pedida (0 = sem
 * fundo), marcada em $glass-seg-on e foco unico no acento com texto 700. */
#define GS_PILULA_H 56.0f
static float gs_pilula_ico = 22.0f;
static float gs_pilula_w(const char *t, const char *icone, float pad, float gap, int forte) {
  return ceilf(gd_larg(forte ? GD_BODYL_SEL : GD_BODYL, t)) + pad * 2.0f + ((icone && *icone) ? gs_pilula_ico + gap : 0.0f);
}
static void gs_pilula_fx(int id, const char *t, const char *icone, int icone_fim, float x, float y, float w,
                         float pad, float gap, unsigned fundo, int marcada, int claro) {
  GfxRect r = {x, y, w, GS_PILULA_H};
  /* marcada 2: acao principal da pagina sob uma folha; o foco esta na folha e
   * ela segue no acento (E-03). */
  float f = gv_ff_de(gv_ff_dono(id), id, gv_btn_foc(id) || marcada == 2), ax = x, ay = y;
  r = gv_ff_ceder(r, f); x = r.x; y = r.y;
  GfxTransforma pose = gfx_transforma_ler();
  gv_chute = 0.0f;
  if (marcada == 2) gv_ff_ini(gv_ff_dono(id), id, 1, r, MOVF_BOTAO);
  else gv_solto_ini(gv_ff_dono(id), id, gv_btn_foc(id), r, MOVF_BOTAO);
  unsigned tinta = gd_mistura(NV_C_GLASS_FG, claro ? GD_PAPEL_TINTA : gd_tinta_foco(), gv_ff_tinta(f));
  if (f < 1.0f && (marcada || fundo)) gs_cor(r, r.h * 0.5f, marcada ? NV_C_GLASS_SEG_ON : fundo, 1.0f);
  if (claro) gd_papel_foco(r, r.h * 0.5f, f); else plrui_pilula_foco(r, f);
  TxtEstilo e = f > 0.5f && !claro ? GD_BODYL_SEL : GD_BODYL;
  float ico = (icone && *icone) ? gs_pilula_ico : 0.0f;
  float maxw = w - pad * 2.0f - (ico > 0.0f ? ico + gap : 0.0f) + 6.0f;
  float tw = fminf(claro ? gd_larg(e, t) : gd_larg_f(t, f), maxw);
  float ix = x + (w - (tw + (ico > 0.0f ? ico + gap : 0.0f))) * 0.5f;
  if (ico > 0.0f) {
    gv_solto_icone((GfxRect){icone_fim ? ix + tw + gap : ix, y + (GS_PILULA_H - ico) * 0.5f, ico, ico}, icone, GFX_TOK_RGB(tinta), GFX_TOK_A(tinta));
    if (!icone_fim) ix += ico + gap;
  }
  gd_tx(e, t, tinta, ix, y + 15.0f, maxw);
  gfx_transforma_por(pose);
  ponteiro_alvo(ax, ay, w, r.h, point_focus, point_activate, id, 0);
  gv_registra(id, ax, ay, w, r.h);
}
static void gs_pilula(int id, const char *t, const char *icone, float x, float y, float w, unsigned fundo, int marcada) {
  gs_pilula_fx(id, t, icone, 0, x, y, w, 20.0f, 10.0f, fundo, marcada, 0);
}
/* Marca (canal ou liga) no azulejo de papel, com as cores dela: esportesui_logo
 * tinge de branco a marca escura e a apagava sobre o papel. A marca clara de um
 * tom so recebe o azulejo de vidro. */
static void gs_marca_papel(const char *url, GfxRect az, float raio, float folga, unsigned papel) {
  int clara = tex_luminancia(url) > 215 && tex_logo_tom_unico(url) == 1;
  gs_cor(az, raio, clara ? NV_C_GLASS_SEG_ON : papel, 1.0f);
  GfxRect r = {az.x + folga, az.y + folga, az.w - folga * 2.0f, az.h - folga * 2.0f};
  GLuint t = tex_obter_larg(url, r.w);
  float ap = tex_aspecto(url);
  if (!t || ap <= 0.0f) return;
  float w = r.w, h = w / ap;
  if (h > r.h) { h = r.h; w = h * ap; }
  gfx_rect((GfxRect){r.x + (r.w - w) * 0.5f, r.y + (r.h - h) * 0.5f, w, h}, t, GFX_TEXTO, 0, 0, 0, 0, 1, 1, 1, 1);
}
/* Disco de audio da previa ($glass-island). */
static void gs_disco(GfxRect r, const char *icone, float lado) {
  gs_cor(r, r.h * 0.5f, ajustes_vidro() ? NV_C_GLASS_ISLAND : NV_C_GLASS_SOLID, 1.0f);
  gd_icone(icone, r.x + (r.w - lado) * 0.5f, r.y + (r.h - lado) * 0.5f, lado, NV_C_GLASS_FG);
}
/* Direita: encosta o texto na borda x. */
static float gs_tx_dir(TxtEstilo e, const char *s, unsigned cor, float x, float y, float maxw) {
  float w = fminf(gd_larg(e, s), maxw);
  gd_tx(e, s, cor, x - w, y, maxw + 1.0f);
  return w;
}
/* «Sex., 8 nov.» na ordem de cada idioma. */
static const char *gs_data(time_t t) {
  static const char *const DIAS[7] = {"Dom", "Seg", "Ter", "Qua", "Qui", "Sex", "Sáb"};
  static char b[4][64];
  static int bi;
  struct tm tm;
  bi = (bi + 1) & 3;
  b[bi][0] = 0;
  if (!localtime_r(&t, &tm)) return b[bi];
  int id = ajustes_idioma();
  const char *dia = i18n(DIAS[tm.tm_wday % 7]), *mes = idioma_mes_curto(id, tm.tm_mon);
  if (idioma_data_asiatica(id)) snprintf(b[bi], sizeof b[bi], "%s%d日 %s", mes, tm.tm_mday, dia);
  else if (id == IDIOMA_EN) snprintf(b[bi], sizeof b[bi], "%s, %s %d", dia, mes, tm.tm_mday);
  else if (id == IDIOMA_PT) snprintf(b[bi], sizeof b[bi], "%s., %d %s.", dia, tm.tm_mday, mes);
  else snprintf(b[bi], sizeof b[bi], "%s, %d %s", dia, tm.tm_mday, mes);
  return b[bi];
}
static int gs_dias_ate(time_t t) {
  struct tm a, b;
  time_t agora = time(NULL);
  if (!localtime_r(&t, &a) || !localtime_r(&agora, &b)) return 999;
  a.tm_hour = b.tm_hour = 12; a.tm_min = b.tm_min = a.tm_sec = b.tm_sec = 0; a.tm_isdst = b.tm_isdst = -1;
  return (int)lround(difftime(mktime(&a), mktime(&b)) / 86400.0);
}
/* «Hoje», «Amanhã», «Domingo» (na semana) ou a data curta. */
static const char *gs_dia(time_t t) {
  static const char *const DIAS[7] = {"Domingo", "Segunda", "Terça", "Quarta", "Quinta", "Sexta", "Sábado"};
  int d = gs_dias_ate(t);
  struct tm tm;
  if (d == 0) return i18n("Hoje");
  if (d == 1) return i18n("Amanhã");
  if (d > 1 && d < 7 && localtime_r(&t, &tm)) return i18n(DIAS[tm.tm_wday % 7]);
  return gs_data(t);
}
/* «1 jogo» / «3 jogos». */
static const char *gs_n_jogos(int n) {
  static char b[4][48];
  static int bi;
  bi = (bi + 1) & 3;
  if (n == 1) return i18n("1 jogo");
  snprintf(b[bi], sizeof b[bi], i18n("%d jogos"), n);
  return b[bi];
}
static const char *gs_hora(time_t t) {
  static char b[4][16];
  static int bi;
  struct tm tm;
  bi = (bi + 1) & 3;
  b[bi][0] = 0;
  if (localtime_r(&t, &tm)) hora_tela(b[bi], sizeof b[bi], &tm);
  return b[bi];
}
static void gd_linha(int id, const char *icone, const char *rot, const char *apoio, const char *estado, float x, float y, float w);
static void gd_grupo(const char *t, float x, float y);
static void gd_relogio_cresce(float dir, float k, int fio_depois);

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

static EspEvento gs_games[ESP_MAX_EVENTOS], gs_selected;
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
  return ((gs_picker_open || gs_picker_ilha.ativa) && gv_sports()) || !strcmp(screen, "esportes-ajustes");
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

static void gs_hub_draw_backdrop_only(void);
static void gs_hub_agenda_sync(void);
static int gs_hub_agenda_ini(void);
static void gs_hub_hero_select(int idx);
static void gs_hub_draw_hero_card(const EspEvento *e, GfxRect heroR, float alpha, int spoiler, int interactive);
static void gs_picker_abrir(int opener_focus, int sport, int start_col);
static void gs_picker_fechar(void);
static void gs_watch_abrir(const EspEvento *ev, GfxRect previewRect);
static int gs_watch_id_match(const char *a, const char *b);
static int gs_canal_info(const char *id, char *logo, size_t nl);
static const char *gs_canal_quali = "";   /* selo do canal lido por ultimo em gs_canal_info */
static const char *gs_evento_canal(const EspEvento *e, char *cid, size_t nc, char *nome, size_t nn);
static int gs_canal_pref(const EspEvento *e, char *cid, size_t nc, char *nome, size_t nn);
static int gs_watch_escolher(int idx, int fechar);
static void gs_watch_sync_active(void);
static int gs_live(int nth, const char **id, const char **name, const char **group);
static int gs_sport_id(const char *id);

/* Shared video/artwork preview renderer: reuses single live session by moving
 * only the rectangle when channel matches; otherwise draws venue art cleanly. */
static float gs_preview_c06; /* 1 = discos nas posicoes do C-06 */
static int gs_preview_veu;   /* veu de leitura dos controles (136 px) */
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
          (gs_canal_pref(e, cid, sizeof cid, NULL, 0) &&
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
    esportesui_fundo_limpo(film, sport >= 0 ? sport : 0, radPx);
    gfx_recorte_voltar(fa);
  }
  if (gs_preview_veu && film.h > 0.0f) {
    const float pos[3] = {0.0f, fmaxf(0.0f, 1.0f - 136.0f / film.h), 1.0f};
    const unsigned cor[3] = {GD_COM_ALFA(NV_C_HOME21_C_080B12, 0), GD_COM_ALFA(NV_C_HOME21_C_080B12, 0),
                             GD_COM_ALFA(NV_C_HOME21_C_080B12, 184)};
    gfx_degrade(film, radPx, 0, 3, pos, cor);
  }
  /* show_mute: 1 = disco de 48 a 24 px da borda (E-01, E-05), 2 = 44 com
   * respiro de 14 (Match Center). */
  if (show_mute == 1)
    gs_disco((GfxRect){film.x + film.w - 72.0f, film.y + 24.0f, 48.0f, 48.0f}, "aj_volume-x", 22.0f);
  else if (show_mute)
    gs_disco((GfxRect){film.x + film.w - 88.0f + 24.0f * gs_preview_c06, film.y + 14.0f + 6.0f * gs_preview_c06, 44.0f, 44.0f}, "aj_volume-x", 20.0f);
  if (show_expand)
    gs_disco((GfxRect){film.x + film.w - 91.0f - 145.0f * gs_preview_c06, film.y + film.h - 72.0f, 48.0f, 48.0f}, "aj_maximize-2", 22.0f);
  (void)show_channel_tag;
  gfx_opacidade_grupo = og;
}

static void gs_reset(void) {
  gs_choosing = 0;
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

static const char *gs_sections[] = {"Ao vivo / Jogos de hoje", "Meus times", "Próximos jogos", "Resultados", "Por modalidade", "Notícias"};
static const char *gs_icons[] = {"aj_activity", "aj_star", "aj_calendar", "aj_trophy", "aj_rows-3", "aj_scroll-text"};
static const char *gs_pages[] = {"esportes-hoje", "esportes-favoritos", "esportes-proximos", "esportes-resultados", "esportes-modalidades", "esportes-noticias"};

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
  gv_pag_copiar(page);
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
    gv_pag_copiar(s.page);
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
        if (found >= gs_hub_agenda_ini()) focus = 3000 + found;
        else if (found == 0) { focus = 2060; gs_hub_hero_select(0); } /* virou o destaque: o foco acompanha o evento */
        else if (gs_agenda_n > 0) {
          int idx = s.focus >= 3000 ? s.focus - 3000 : 0;
          if (idx >= gs_agenda_n) idx = gs_agenda_n - 1;
          if (idx < gs_hub_agenda_ini()) idx = gs_hub_agenda_ini();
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
    } else if (s.event_id[0] && s.focus >= 2200 && s.focus < 2200 + GS_LISTA_VIS) {
      int found = -1;
      for (int i = 0; i < gs_n; i++) {
        if (!strcmp(gs_games[i].id, s.event_id) && !strcmp(gs_games[i].modalidade, s.event_mod) &&
            !strcmp(gs_games[i].ligaId, s.event_liga)) {
          found = i;
          break;
        }
      }
      if (found >= 0) {
        gs_page = found / GS_LISTA_COLS;
        focus = 2200 + found - gs_page * GS_LISTA_COLS;
      } else if (gs_n > 0) {
        int clamped = s.offset * GS_LISTA_COLS + (s.focus - 2200);
        if (clamped >= gs_n) clamped = gs_n - 1;
        gs_page = clamped / GS_LISTA_COLS;
        focus = 2200 + clamped - gs_page * GS_LISTA_COLS;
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
  if (gs_n < ESP_MAX_EVENTOS) gs_games[gs_n++] = *e;
}
static void gs_collect(void) {
  char selected[100] = "", sport[32] = "", league[80] = "";
  if (strcmp(gs_collection_page, screen)) gs_n = 0;
  int old = focus >= 2200 && focus < 2200 + GS_LISTA_VIS ? gs_page * GS_LISTA_COLS + focus - 2200 : -1;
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
  qsort(gs_games, (size_t)gs_n, sizeof *gs_games, gs_order);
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
        if (i < gs_page * GS_LISTA_COLS || i >= gs_page * GS_LISTA_COLS + GS_LISTA_VIS) gs_page = i / GS_LISTA_COLS;
        focus = 2200 + i - gs_page * GS_LISTA_COLS;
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

static int gs_team_forma_calc(const char *teamNome, char out[5]) {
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

/* A forma varre e normaliza todos os jogos: guarda por time ate a lista mudar. */
static int gs_team_recent_form(const char *teamNome, char out[5]) {
  static struct { char nome[128], f[5]; int n, total; unsigned rev; } mem[8];
  static int prox;
  if (!teamNome || !teamNome[0]) return 0;
  unsigned rev = esportes_revisao();
  for (int i = 0; i < 8; i++)
    if (mem[i].nome[0] && mem[i].rev == rev && mem[i].total == gs_n && !strcmp(mem[i].nome, teamNome)) {
      memcpy(out, mem[i].f, sizeof mem[i].f);
      return mem[i].n;
    }
  int k = prox;
  prox = (prox + 1) % 8;
  snprintf(mem[k].nome, sizeof mem[k].nome, "%s", teamNome);
  mem[k].rev = rev;
  mem[k].total = gs_n;
  mem[k].n = gs_team_forma_calc(teamNome, mem[k].f);
  memcpy(out, mem[k].f, sizeof mem[k].f);
  return mem[k].n;
}

static void gs_draw_form_badges(const char *res, int n, float x, float y, float sz, float gap, float rad) {
  for (int i = 0; i < n; i++) {
    GfxRect br = {x + (float)i * (sz + gap), y, sz, sz};
    char ch[2] = {res[i], 0};
    unsigned cor = res[i] == 'V' ? NV_C_GREEN : res[i] == 'D' ? NV_C_STATUS_RED : NV_C_GLASS_ROW_FOCUS;
    gs_cor(br, rad, cor, res[i] == 'E' ? 1.0f : 0.2f);
    const char *t = i18n(ch);
    gd_tx(GD_MIN, t, res[i] == 'E' ? NV_C_TEXT_MUTED : cor, br.x + (br.w - gd_larg(GD_MIN, t)) * 0.5f, br.y + (br.h - 17.0f) * 0.5f, br.w);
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
  /* Mesma ordem do hub: Futebol, Basquete, Automobilismo, Tenis e as demais. */
  static const char *const ORDEM[] = {"soccer", "basketball", "racing", "tennis"};
  int n = 0;
  for (int i = 0; i < 4 + esportes_modalidades_n() && n < 16; i++) {
    int m = i < 4 ? gs_sport_id(ORDEM[i]) : i - 4, dup = 0;
    if (m < 0 || !esportes_habilitado(m)) continue;
    for (int j = 0; j < n; j++) if (out[j] == m) dup = 1;
    if (!dup) out[n++] = m;
  }
  return n;
}
/* Quatro modalidades e quatro competicoes por vez; a lista corre atras do foco. */
#define GS_PICKER_JANELA 4
static float gs_picker_sp_y, gs_picker_lg_y, gs_picker_sp_v, gs_picker_lg_v;
static unsigned gs_picker_gen_y;
static int gs_picker_sp_off(int nSp) {
  int at = focus >= 3200 && focus < 3216 ? focus - 3200 : -1;
  static int off;
  if (at < 0) {
    int ids[16], n = gs_picker_sports(ids);
    for (int i = 0; i < n; i++) if (ids[i] == gs_picker_sport) at = i;
  }
  if (at >= 0 && at < off) off = at;
  if (at >= off + GS_PICKER_JANELA) off = at - GS_PICKER_JANELA + 1;
  if (off > nSp - GS_PICKER_JANELA) off = nSp > GS_PICKER_JANELA ? nSp - GS_PICKER_JANELA : 0;
  return off < 0 ? 0 : off;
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
    if (bestLg >= GS_PICKER_JANELA) gs_picker_league = bestLg - GS_PICKER_JANELA + 1;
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

  /* Na pagina da liga o veu contorna a previa (1152,324,720,405), que segue
   * limpa; no hub cobre a tela inteira. */
  if (!strcmp(screen, "esportes-liga")) {
    GfxRect pv = {1152.0f, 324.0f, 720.0f, 405.0f};
    unsigned veu = NV_C_FLOW00_HERO_SCRIM_90;
    gs_cor((GfxRect){0.0f, 0.0f, NV_TELA_W, pv.y}, 0.0f, veu, veuA);
    gs_cor((GfxRect){0.0f, pv.y + pv.h, NV_TELA_W, NV_TELA_H - (pv.y + pv.h)}, 0.0f, veu, veuA);
    gs_cor((GfxRect){0.0f, pv.y, pv.x, pv.h}, 0.0f, veu, veuA);
    gs_cor((GfxRect){pv.x + pv.w, pv.y, NV_TELA_W - (pv.x + pv.w), pv.h}, 0.0f, veu, veuA);
  } else {
    gs_cor((GfxRect){0.0f, 0.0f, NV_TELA_W, NV_TELA_H}, 0.0f, NV_C_FLOW00_HERO_SCRIM_65, veuA);
  }

  GfxRect pr = gs_picker_rect_atual();
  float k = (float)f05_ilha_caixa_frac(&gs_picker_ilha);
  float radPx = (float)f05_mix(29.0, NV_R_ISLAND, k);
  gd_sombra(pr, radPx, formaA);
  gd_painel(pr, radPx, 1, formaA);

  /* A hora e o avatar viajam com a ilha, sem apagar nem duplicar. */
  gfx_transformar(0.0f, 0.0f, 1.0f, 0.0f, pr.y - 31.0f);
  gd_relogio_cresce(pr.x + pr.w, k, 2);
  gfx_sem_transformar();

  /* O titulo e da linha da hora: entra assim que a capsula tem largura para os
   * dois (T6, 44 ms); o conteudo segue a janela de 40 a 200 ms. */
  float titA = formaA * (float)f05_sat(((double)pr.w - 420.0) / 200.0);
  if (titA > 0.01f) {
    float og = gfx_opacidade_grupo;
    gfx_opacidade_grupo = og * titA;
    gd_tx(GD_TITLE, i18n("Esportes e ligas"), NV_C_TEXT_PRIMARY, pr.x + 32.0f, pr.y + 15.0f, fminf(520.0f, pr.w - 190.0f));
    gfx_opacidade_grupo = og;
  }
  if (contA > 0.01f && pr.w > 220.0f && pr.h > 140.0f) {
    float og = gfx_opacidade_grupo;
    gfx_opacidade_grupo = og * contA;
    GfxRecorteAnt clip = gfx_recorte_dentro(pr.x, pr.y, pr.w, pr.h);
    float ox = pr.x - 48.0f, oy = pr.y - 28.0f, px = ox + 80.0f;
    int red = gv_reduzir_movimento();

    int spIds[16], nSp = gs_picker_sports(spIds);
    int foundSp = 0;
    for (int i = 0; i < nSp; i++) if (spIds[i] == gs_picker_sport) { foundSp = 1; break; }
    if (!foundSp && nSp > 0) {
      gs_picker_sport = spIds[0];
      gs_picker_req_sport = gs_picker_sport;
    }
    int lgIdx[64], nLg = 0;
    /* Generation guard: only display leagues for the currently selected sport. */
    if (gs_picker_req_sport == gs_picker_sport) nLg = gs_picker_leagues(gs_picker_sport, lgIdx);
    int off = gs_picker_league;
    if (off < 0 || nLg <= GS_PICKER_JANELA) off = 0;
    if (off > 0 && off > nLg - GS_PICKER_JANELA) off = nLg - GS_PICKER_JANELA;
    gs_picker_league = off;
    int spOff = gs_picker_sp_off(nSp);
    if (gs_picker_gen_y != gs_picker_gen || red) { gs_picker_lg_y = (float)off * 118.0f; gs_picker_lg_v = 0.0f; }
    else gs_picker_lg_y = gd_rolar(&gs_picker_lg_v, gs_picker_lg_y / 118.0f, (float)off) * 118.0f;
    if (red || gs_picker_ilha.ativa) { gs_picker_sp_y = (float)spOff * 163.0f; gs_picker_sp_v = 0.0f; }
    else gs_picker_sp_y = gd_rolar(&gs_picker_sp_v, gs_picker_sp_y / 163.0f, (float)spOff) * 163.0f;
    gs_picker_gen_y = gs_picker_gen;

    /* Modalidades: cartoes 242x148 com a arte do estadio. */
    gd_tx(GD_PAPEL(22, 600), i18n("Esportes"), NV_C_TEXT_SECONDARY, px, oy + 120.0f, 240.0f);
    {
      GfxRecorteAnt cs = gfx_recorte_dentro(px - 6.0f, oy + 156.0f, 254.0f, 650.0f);
      for (int i = 0; i < nSp; i++) {
        GfxRect sr = {px, oy + 162.0f + (float)i * 163.0f - gs_picker_sp_y, 242.0f, 148.0f};
        if (sr.y + sr.h < oy + 156.0f || sr.y > oy + 846.0f) continue;
        int m = spIds[i], id = 3200 + i, sel = gs_picker_sport == m;
        const EspModalidade *mod = esportes_modalidade(m);
        GfxTransforma pose = gs_foto_ini(id, interactive && gv_btn_foc(id), sr, 5.0f);   /* o recorte da coluna deixa 6 */
        gs_cor(sr, 18.0f, NV_C_SOLID_INFO, 1.0f);
        esportesui_fundo_limpo(sr, m, 18.0f);
        {
          static const float pos[3] = {0.0f, 0.45f, 1.0f};
          const unsigned cor[3] = {GD_COM_ALFA(NV_C_EO_BG, 0), GD_COM_ALFA(NV_C_EO_BG, 26), GD_COM_ALFA(NV_C_EO_BG, 217)};
          gfx_degrade(sr, 18.0f, 0, 3, pos, cor);
        }
        gs_foco_foto(sr, 18.0f, gv_ff_de(gv_ff_dono(id), id, interactive && gv_btn_foc(id)));
        char icon[48];
        snprintf(icon, sizeof icon, "esp_%s", mod->id);
        gd_icone(icon, sr.x + 16.0f, sr.y + 107.0f, 24.0f, NV_C_TEXT_PRIMARY);
        gd_tx(GD_BODYL, i18n(mod->nome), NV_C_TEXT_PRIMARY, sr.x + 50.0f, sr.y + 105.0f, sel ? 146.0f : 180.0f);
        if (sel) {
          float ar, ag, ab;
          ajustes_acento(&ar, &ag, &ab);
          GfxRect ck = {sr.x + 200.0f, sr.y + 106.0f, 26.0f, 26.0f};
          gfx_cor(ck, 0.5f, ar, ag, ab, 1.0f);
          gd_icone("aj_check", ck.x + 4.5f, ck.y + 4.5f, 17.0f, gd_tinta_foco());
        }
        gfx_transforma_por(pose);
        if (interactive && i >= spOff && i < spOff + GS_PICKER_JANELA) {
          float vy = oy + 162.0f + (float)(i - spOff) * 163.0f;
          ponteiro_alvo(sr.x, vy, sr.w, sr.h, point_focus, point_activate, id, 0);
          gv_registra(id, sr.x, vy, sr.w, sr.h);
        }
      }
      gfx_recorte_voltar(cs);
    }

    /* Coluna da direita: faixa da modalidade, busca e competicoes. */
    float lx = ox + 354.0f, lw = 602.0f;
    const EspModalidade *selMod = esportes_modalidade(gs_picker_sport);
    GfxRect ban = {lx, oy + 120.0f, lw, 164.0f};
    gs_cor(ban, 18.0f, NV_C_SOLID_INFO, 1.0f);
    esportesui_fundo_limpo(ban, gs_picker_sport, 18.0f);
    {
      static const float pos[2] = {0.0f, 1.0f};
      const unsigned cor[2] = {GD_COM_ALFA(NV_C_HOME21_C_080B12, 178), GD_COM_ALFA(NV_C_HOME21_C_080B12, 51)};
      gfx_degrade(ban, 18.0f, 1, 2, pos, cor);
    }
    gd_tx(TXT_VOD_40B, selMod ? i18n(selMod->nome) : i18n("Ligas"), NV_C_TEXT_PRIMARY, lx + 28.0f, oy + 184.0f, lw - 56.0f);
    {
      int totEv = 0;
      for (int i = 0; i < nLg; i++) totEv += esportes_catalogo_eventos_n(lgIdx[i]);
      char cntLbl[96];
      snprintf(cntLbl, sizeof cntLbl, "%d %s  ·  %s", nLg, i18n(nLg == 1 ? "competição" : "competições"), gs_n_jogos(totEv));
      gd_tx(GD_PAPEL(20, 500), cntLbl, NV_C_TEXT_PRIMARY, lx + 28.0f, oy + 240.0f, lw - 56.0f);
    }

    {
      GfxRect br = {lx, oy + 300.0f, lw, 60.0f};
      float f = gv_ff_de(gv_ff_dono(3239), 3239, interactive && gv_btn_foc(3239));
      GfxTransforma pose = gv_ff_ini(gv_ff_dono(3239), 3239, interactive && gv_btn_foc(3239), br, 1.0f);
      if (f < 1.0f) gs_cor(br, 16.0f, NV_C_GLASS_INFO, 1.0f);
      gd_papel_foco(br, 16.0f, f);
      unsigned tinta = gd_mistura(gs_picker_query[0] ? NV_C_GLASS_FG : NV_C_TEXT_SECONDARY, GD_PAPEL_TINTA, gv_ff_tinta(f));
      gd_icone("aj_search", br.x + 20.0f, br.y + 17.0f, 26.0f, tinta);
      gd_tx(GD_BODY, gs_picker_query[0] ? gs_picker_query : i18n("Buscar competições"), tinta, br.x + 60.0f, br.y + 18.0f, lw - 90.0f);
      gfx_transforma_por(pose);
      if (interactive) {
        ponteiro_alvo(br.x, br.y, br.w, br.h, point_focus, point_activate, 3239, 0);
        gv_registra(3239, br.x, br.y, br.w, br.h);
      }
    }

    {
      GfxRecorteAnt cl = gfx_recorte_dentro(lx - 16.0f, oy + 366.0f, lw + 32.0f, 484.0f);
      for (int i = 0; i < nLg; i++) {
        GfxRect rr = {lx, oy + 376.0f + (float)i * 118.0f - gs_picker_lg_y, lw, 104.0f};
        if (rr.y + rr.h < oy + 366.0f || rr.y > oy + 850.0f) continue;
        int kc = lgIdx[i], vis = i >= off && i < off + GS_PICKER_JANELA, id = 3240 + i - off;
        const EspLiga *l = esportes_catalogo_liga(kc);
        if (!l) continue;
        float f = gv_ff_de(gv_ff_dono(id), (1 << 26) + i, vis && interactive && gv_btn_foc(id)), v = gv_ff_tinta(f);
        rr = gv_ff_ceder(rr, f);
        GfxTransforma pose = gv_ff_ini(gv_ff_dono(id), (1 << 26) + i, vis && interactive && gv_btn_foc(id), rr, 1.0f);
        gd_papel_foco(rr, (float)NV_R_TILE, f);
        unsigned forte = gd_mistura(NV_C_TEXT_PRIMARY, GD_PAPEL_TINTA, v);
        GfxRect lb = {rr.x + 16.0f, rr.y + 16.0f, 72.0f, 72.0f};
        if (l->logo[0]) {
          gs_marca_papel(l->logo, lb, 18.0f, 9.0f, NV_C_QR_PAPER);
        } else {
          char mg[8];
          gs_cor(lb, 18.0f, NV_C_SOLID_CHIP, 1.0f);
          gs_picker_monogram(l->nome, mg);
          gd_tx(GD_BODYL_SEL, mg, NV_C_TEXT_PRIMARY, lb.x + (72.0f - gd_larg(GD_BODYL_SEL, mg)) * 0.5f, lb.y + 22.0f, 72.0f);
        }
        int nEv = esportes_catalogo_eventos_n(kc), nLive = 0;
        for (int e = 0; e < nEv; e++) {
          const EspEvento *ev = esportes_catalogo_evento(kc, e);
          if (ev && ev->estado == 1) nLive++;
        }
        char evTxt[48];
        if (nLive > 0) snprintf(evTxt, sizeof evTxt, "%d %s", nLive, i18n("ao vivo"));
        else snprintf(evTxt, sizeof evTxt, "%s", gs_n_jogos(nEv));
        float cw = gs_tx_dir(GD_PAPEL(20, 500), evTxt,
                             gd_mistura(nLive > 0 ? NV_C_HOME21_C_F5A3A3 : NV_C_TEXT_SECONDARY, GD_PAPEL_TINTA, v),
                             rr.x + 530.0f, rr.y + 40.0f, 200.0f);
        if (nLive > 0) gs_cor((GfxRect){rr.x + 530.0f - cw - 16.0f, rr.y + 48.0f, 8.0f, 8.0f}, 4.0f, NV_C_STATUS_RED, 1.0f);
        gd_tx(GD_TITLE, l->nome, forte, rr.x + 112.0f, rr.y + 35.0f, 530.0f - 112.0f - cw - 40.0f);
        gd_icone("aj_chevron-right", rr.x + 554.0f, rr.y + 40.0f, 24.0f, gd_mistura(NV_C_GLASS_FG_66, GD_PAPEL_TINTA, v));
        gfx_transforma_por(pose);
        if (interactive && vis) {
          float vy = oy + 376.0f + (float)(i - off) * 118.0f;
          ponteiro_alvo(rr.x, vy, rr.w, rr.h, point_focus, point_activate, id, 0);
          gv_registra(id, rr.x, vy, rr.w, rr.h);
        }
      }
      gfx_recorte_voltar(cl);
    }
    if (!nLg) {
      gd_tx(GD_BODYL, i18n(esportes_catalogo_carregando() ? "Carregando…" : "Nenhuma competição encontrada."),
            NV_C_GLASS_FG_66, lx + 16.0f, oy + 400.0f, lw - 32.0f);
    }

    /* Rodape: atalhos do controle e «Todas as competicoes». */
    {
      const char *tec[2] = {i18n("OK"), i18n("Voltar")}, *rot[2] = {i18n("Selecionar"), i18n("Fechar")};
      TxtEstilo et = GD_PAPEL(18, NV_TXT_MIN_WEIGHT);
      float fx = px, fy = oy + 869.0f;
      for (int i = 0; i < 2; i++) {
        float tw = gd_larg(et, tec[i]), kw = fmaxf(52.0f, tw + 26.0f);
        gs_cor((GfxRect){fx, fy, kw, 36.0f}, 8.0f, NV_C_GLASS_KEY, 1.0f);
        gd_tx(et, tec[i], NV_C_GLASS_FG, fx + (kw - tw) * 0.5f, fy + 7.0f, tw + 4.0f);
        fx += kw + 10.0f;
        fx += gd_tx(GD_APOIO, rot[i], NV_C_TEXT_SECONDARY, fx, fy + 7.0f, 200.0f) + 22.0f;
      }
      const char *allTxt = i18n("Todas as competições");
      float bw = gs_pilula_w(allTxt, NULL, 22.0f, 0.0f, 0);
      gs_pilula_fx(3290, allTxt, NULL, 0, ox + 956.0f - bw, oy + 859.0f, bw, 22.0f, 0.0f, NV_C_GLASS_CHIP, 0, 0);
    }
    gs_cor((GfxRect){px, oy + 947.0f, 876.0f, 1.0f}, 0.0f, NV_C_GLASS_DIVIDER, 1.0f);

    gfx_recorte_voltar(clip);
    gfx_opacidade_grupo = og;
  }

  gv_reg = regSaved;
  gd_sem_ponteiro = ptrSaved;
}

static int gs_picker_arrow(SDL_Keycode k) {
  if (!gs_picker_open) return 0;
  int spIds[16], nSp = gs_picker_sports(spIds), spShow = nSp;
  int lgIdx[64], nLg = gs_picker_leagues(gs_picker_sport, lgIdx);
  if (focus == 3290) {
    if (k == SDLK_UP) focus = nLg > 0 ? 3240 + (nLg - gs_picker_league > GS_PICKER_JANELA ? GS_PICKER_JANELA - 1 : nLg - gs_picker_league - 1) : 3239;
    else if (k == SDLK_LEFT && spShow > 0) {
      focus = 3200;
      for (int i = 0; i < spShow; i++) if (spIds[i] == gs_picker_sport) focus = 3200 + i;
    }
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
        if (at >= gs_picker_league + GS_PICKER_JANELA) gs_picker_league = at - GS_PICKER_JANELA + 1;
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

/* O texto do campo "Buscar competições" filtra a coluna das ligas. */
static int gs_picker_busca(const char *texto) {
  if (!gs_picker_open || !gv_sports()) return 0;
  snprintf(gs_picker_query, sizeof gs_picker_query, "%s", texto);
  gs_picker_league = 0;
  focus = 3239;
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

/* Numero e logo de um canal do guia. A varredura so roda quando o id ou a
 * lista muda; o quadro le a memoria. */
static int gs_canal_info(const char *id, char *logo, size_t nl) {
  static struct { char id[128], logo[512]; int num; unsigned rev; const char *quali; } mem[6];
  static int prox;
  unsigned rev = guia_busca_revisao();
  if (logo && nl) logo[0] = 0;
  gs_canal_quali = "";
  if (!id || !id[0]) return 0;
  int k = -1;
  for (int i = 0; i < 6; i++) if (mem[i].rev == rev && !strcmp(mem[i].id, id)) { k = i; break; }
  if (k < 0) {
    const char *cid, *nm, *lg;
    k = prox;
    prox = (prox + 1) % 6;
    memset(&mem[k], 0, sizeof mem[k]);
    snprintf(mem[k].id, sizeof mem[k].id, "%s", id);
    mem[k].rev = rev;
    mem[k].quali = "";
    for (int i = 0; guia_canal_campos(i, &cid, &nm, &lg, NULL, NULL); i++)
      if (cid && gs_watch_id_match(cid, id)) {
        mem[k].num = guia_canal_numero(i);
        mem[k].quali = gv_quali(nm ? nm : "");
        if (lg) snprintf(mem[k].logo, sizeof mem[k].logo, "%s", lg);
        break;
      }
  }
  if (logo && nl) snprintf(logo, nl, "%s", mem[k].logo);
  gs_canal_quali = mem[k].quali;
  return mem[k].num;
}
/* Canal do guia com o mesmo nome da emissora; a busca corre uma vez por lista. */
static const char *gs_canal_por_nome(const char *nome) {
  static struct { char nome[80], id[128]; unsigned rev; } mem[6];
  static int prox;
  unsigned rev = guia_busca_revisao();
  if (!nome || !nome[0]) return "";
  for (int i = 0; i < 6; i++) if (mem[i].nome[0] && mem[i].rev == rev && !strcmp(mem[i].nome, nome)) return mem[i].id;
  int k = prox;
  prox = (prox + 1) % 6;
  snprintf(mem[k].nome, sizeof mem[k].nome, "%s", nome);
  mem[k].rev = rev;
  mem[k].id[0] = 0;
  const char *id, *n, *grupo, *base;
  for (int i = 0; guia_canal_campos(i, &id, &n, NULL, &grupo, &base); i++)
    if (id && n && !SDL_strcasecmp(n, nome) && guia_busca_elegivel(i) && g5ui_channel_allowed(id, n, grupo, base)) {
      snprintf(mem[k].id, sizeof mem[k].id, "%s", id);
      break;
    }
  return mem[k].id;
}
/* Canal preferido do evento para o desenho. A busca varre a lista inteira (dezenas
 * de milhares de nomes normalizados), entao a resposta vale 500 ms por jogo; as
 * acoes (Assistir, abrir canal) consultam direto. */
static int gs_canal_pref(const EspEvento *e, char *cid, size_t nc, char *nome, size_t nn) {
  static struct { char ch[200], id[128], nome[160]; unsigned rev; Uint32 ms; int ok; } mem[16];
  static int prox;
  char ch[200];
  if (cid && nc) cid[0] = 0;
  if (nome && nn) nome[0] = 0;
  if (!e || !espcasar_canal_preferido(e, NULL, 0, NULL, 0, NULL, 0)) return 0;
  unsigned rev = guia_busca_revisao();
  Uint32 agora = SDL_GetTicks();
  snprintf(ch, sizeof ch, "%.31s|%.79s|%.85s", e->modalidade, e->ligaId, e->id);
  int k = -1;
  for (int i = 0; i < 16; i++) if (mem[i].ch[0] && !strcmp(mem[i].ch, ch)) { k = i; break; }
  if (k < 0 || mem[k].rev != rev || agora - mem[k].ms >= 500) {
    if (k < 0) { k = prox; prox = (prox + 1) % 16; }
    snprintf(mem[k].ch, sizeof mem[k].ch, "%s", ch);
    mem[k].rev = rev;
    mem[k].ms = agora;
    mem[k].ok = espcasar_resolver_canal_preferido(e, mem[k].id, sizeof mem[k].id,
                                                  mem[k].nome, sizeof mem[k].nome, NULL, 0);
  }
  if (!mem[k].ok) return 0;
  if (cid && nc) snprintf(cid, nc, "%s", mem[k].id);
  if (nome && nn) snprintf(nome, nn, "%s", mem[k].nome);
  return 1;
}
/* Canal do evento: o da programacao, senao a emissora oficial. */
static const char *gs_evento_canal(const EspEvento *e, char *cid, size_t nc, char *nome, size_t nn) {
  cid[0] = nome[0] = 0;
  if (!e) return "";
  if (gs_canal_pref(e, cid, nc, nome, nn)) return nome;
  cid[0] = 0;
  if (!e->nEmissoras) return "";
  const char *id = gs_canal_por_nome(e->emissoras[0]);
  if (id[0]) snprintf(cid, nc, "%s", id);
  return e->emissoras[0];
}
/* «Hoje · 16:30 · BBC One HD», «Ao vivo · 67′ · Sky Sports», «Encerrado · 2–1». */
static void gs_evento_quando(const EspEvento *g, int spoiler, int com_canal, char *d, size_t n) {
  if (g->estado == 2) {
    if (!spoiler && g->nParticipantes == 2 && g->participantes[0].pontos[0])
      snprintf(d, n, "%s · %s–%s", i18n("Encerrado"), g->participantes[0].pontos, g->participantes[1].pontos);
    else snprintf(d, n, "%s", i18n("Encerrado"));
    return;
  }
  char cid[128], nome[160];
  const char *c = com_canal ? gs_evento_canal(g, cid, sizeof cid, nome, sizeof nome) : "";
  if (g->estado == 1) {
    int det = !spoiler && g->detalhe[0];
    snprintf(d, n, "%s%s%s%s%s", i18n("Ao vivo"), det ? " · " : "", det ? gs_detalhe(g) : "", c[0] ? " · " : "", c);
  } else if (g->estado == 3) snprintf(d, n, "%s", g->detalhe[0] ? gs_detalhe(g) : i18n("Encerrado"));
  else snprintf(d, n, "%s · %s%s%s", gs_dia(g->inicio), gs_hora(g->inicio), c[0] ? " · " : "", c);
}
/* «Temporada 2026/27 · 11ª rodada». A rodada so existe na liga com tabela: o
 * provedor nao informa a fase da copa. */
static void gs_comp_temporada(int sport, int copa, char *d, size_t n) {
  static const char *const ANO_CIVIL[] = {"bra.", "usa.", "arg.", "chi.", "col.", "uru.", "per.", "ecu.", "jpn.",
                                          "kor.", "chn.", "swe.", "nor.", "fin.", "irl.", "conmebol.", "fifa."};
  const EspModalidade *mod = esportes_modalidade(sport);
  time_t agora = time(NULL);
  struct tm t;
  if (!localtime_r(&agora, &t)) { d[0] = 0; return; }
  int ano = t.tm_year + 1900;
  int cruza = mod && (!strcmp(mod->id, "soccer") || !strcmp(mod->id, "basketball") || !strcmp(mod->id, "hockey") ||
                      !strcmp(mod->id, "football") || !strcmp(mod->id, "rugby") || !strcmp(mod->id, "volleyball"));
  if (mod && !strcmp(mod->id, "soccer"))
    for (size_t i = 0; i < sizeof ANO_CIVIL / sizeof *ANO_CIVIL; i++)
      if (!strncmp(gs_comp_league.id, ANO_CIVIL[i], strlen(ANO_CIVIL[i]))) cruza = 0;
  int u;
  if (cruza) {
    int ini = t.tm_mon >= 6 ? ano : ano - 1;
    u = snprintf(d, n, "%s %d/%02d", i18n("Temporada"), ini, (ini + 1) % 100);
  } else u = snprintf(d, n, "%s %d", i18n("Temporada"), ano);
  int nc = esportes_classificacao_n(), mj = 0;
  if (!copa) for (int i = 0; i < nc; i++) {
    const EspClassif *it = esportes_classificacao_item(i);
    if (it && it->jogos > mj) mj = it->jogos;
  }
  if (mj > 0 && u > 0 && (size_t)u < n) {
    char r[48];
    int fim = 2 * (nc - 1);
    snprintf(r, sizeof r, i18n("%dª rodada"), nc > 2 && mj >= fim ? mj : mj + 1);
    snprintf(d + u, n - (size_t)u, " · %s", r);
  }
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
    /* A cauda da mola de recolher nao segura a troca de liga. */
    if (!gs_picker_ilha.ativa || (!gs_picker_ilha.abrindo && gs_picker_ilha.t_ms >= F05_DUR_ILHA_FECHAR_MS))
      gs_t7.aguardando_t6 = 0;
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

/* Cinco discos de forma (V/E/D) de 48 a cada 56. */
static void gs_comp_forma(const char *res, int n, float x, float y) {
  for (int i = 0; i < n; i++) {
    char ch[2] = {res[i], 0};
    const char *t = i18n(ch);
    unsigned cor = res[i] == 'V' ? NV_C_PRESSURE_OK : res[i] == 'D' ? NV_C_PRESSURE_CRIT : NV_C_PRESSURE_WARN;
    GfxRect r = {x + (float)i * 56.0f, y, 48.0f, 48.0f};
    gs_cor(r, 24.0f, NV_C_GLASS_SEG_ON, 1.0f);
    gd_tx(GD_BODYL, t, cor, r.x + (48.0f - gd_larg(GD_BODYL, t)) * 0.5f, r.y + 11.0f, 44.0f);
  }
}

static void gs_comp_draw_stage_jogos(const int *tabIds, int nTab, int sport, int spoiler, GfxRect st) {
  if (nTab <= 0) {
    gd_tx(GD_BODYL, i18n(esportes_carregando() ? "Carregando…" : "Nenhum resultado"),
          NV_C_GLASS_FG_66, st.x, st.y, st.w);
    return;
  }
  /* Palco: em «Jogos» o proximo que interessa (ao vivo, depois agendado). */
  const EspEvento *feat = &gs_games[tabIds[0]];
  char cid[128], cnome[160], meta[260];
  const char *src = gs_evento_canal(feat, cid, sizeof cid, cnome, sizeof cnome);
  if (feat->estado == 0)
    snprintf(meta, sizeof meta, "%s · %s%s%s", i18n("Próximo jogo"),
             gs_dias_ate(feat->inicio) == 0 ? i18n("hoje") : gs_dia(feat->inicio), src[0] ? " · " : "", src);
  else snprintf(meta, sizeof meta, "%s%s%s", i18n(feat->estado == 1 ? "Ao vivo" : "Encerrado"), src[0] ? " · " : "", src);
  gd_tx(GD_BODYL, meta, NV_C_GLASS_FG_88, st.x, st.y, 540.0f);

  if (feat->nParticipantes == 2) {
    for (int p = 0; p < 2; p++) {
      float y = st.y + 47.0f + (float)p * 92.0f, dir = 0.0f;
      gs_team(&feat->participantes[p], sport, st.x, y, 72.0f);
      if (feat->estado == 1 || feat->estado == 2) {
        const char *pts = spoiler ? "–" : (feat->participantes[p].pontos[0] ? feat->participantes[p].pontos : "0");
        dir = gs_tx_dir(TXT_VOD_40B, pts, NV_C_GLASS_FG, st.x + 504.0f, y + 12.0f, 120.0f) + 20.0f;
      }
      gd_tx(GD_TITLE, feat->participantes[p].nome, NV_C_GLASS_FG, st.x + 92.0f, y + 19.0f, 412.0f - dir);
    }
  } else {
    txt_bloco(GD_TITLE, feat->nome, GFX_TOK_BYTES(NV_C_GLASS_FG), st.x, st.y + 66.0f, 504.0f, 36.0f, 1.0f, 3);
  }

  {
    const char *grande = feat->estado == 1 ? (!spoiler && feat->detalhe[0] ? gs_detalhe(feat) : i18n("Ao vivo"))
                       : feat->estado == 2 ? i18n("Encerrado") : gs_hora(feat->inicio);
    TxtEstilo e = feat->estado == 0 ? TXT_VOD_52B : TXT_VOD_40B;
    float hy = st.y + 231.0f + (63.0f - gd_caixa(e)) * 0.5f;
    float w = gd_tx(e, grande, NV_C_GLASS_FG, st.x, hy, 500.0f);
    if (feat->local[0]) {
      char loc[300];
      snprintf(loc, sizeof loc, "%s%s%s", feat->local, feat->cidade[0] ? ", " : "", feat->cidade);
      gd_tx(GD_BODY, loc, NV_C_GLASS_FG_88, st.x + w + 16.0f, st.y + 250.0f, 540.0f - w - 16.0f);
    }
  }

  float ay = st.y + 314.0f, bx = st.x;
  if (feat->estado == 0 && feat->inicio > time(NULL)) {
    const char *t = i18n("Lembrar");
    float w = gs_pilula_w(t, "aj_bell", 24.0f, 10.0f, 0);
    gs_pilula_fx(3120, t, "aj_bell", 0, bx, ay, w, 24.0f, 10.0f, NV_C_GLASS_KEY, 0, 0);
    bx += w + 12.0f;
  } else if (feat->estado == 1) {
    const char *t = i18n("Assistir");
    float w = gs_pilula_w(t, "aj_play", 24.0f, 10.0f, 1);
    gs_pilula_fx(3120, t, "aj_play", 0, bx, ay, w, 24.0f, 10.0f, NV_C_GLASS_KEY, 0, 0);
    bx += w + 12.0f;
  }
  {
    const char *t = i18n("Detalhes");
    gs_pilula_fx(3121, t, "aj_info", 0, bx, ay, gs_pilula_w(t, "aj_info", 24.0f, 10.0f, 0), 24.0f, 10.0f, NV_C_GLASS_KEY, 0, 0);
  }

  /* Direita: «Ultimos 5 jogos» dos dois times; sem historico (ou com placares
   * ocultos), os resultados da liga. */
  float rx = st.x + 560.0f, rw = st.w - 560.0f;
  if (gs_comp_tab != 3 && !spoiler && feat->nParticipantes == 2) {
    char f[2][5];
    int n[2] = {gs_team_recent_form(feat->participantes[0].nome, f[0]), gs_team_recent_form(feat->participantes[1].nome, f[1])};
    if (n[0] > 0 || n[1] > 0) {
      gd_tx(GD_BODYL, i18n("Últimos 5 jogos"), NV_C_GLASS_FG_88, rx, st.y, rw);
      for (int p = 0; p < 2; p++) {
        float y = st.y + 43.0f + (float)p * 131.0f;
        gs_team(&feat->participantes[p], sport, rx, y, 40.0f);
        gd_tx(GD_BODYL, feat->participantes[p].nome, NV_C_GLASS_FG, rx + 52.0f, y + 7.0f, rw - 52.0f);
        if (n[p] > 0) gs_comp_forma(f[p], n[p], rx, y + 50.0f);
        else gd_tx(GD_BODYL, "–", NV_C_GLASS_FG_66, rx, y + 61.0f, rw);
        gs_cor((GfxRect){rx, y + 114.0f, rw, 1.0f}, 0.0f, NV_C_GLASS_DIVIDER, 1.0f);
      }
      gd_tx(GD_CAP, i18n("V vitória · E empate · D derrota"), NV_C_GLASS_FG_66, rx, st.y + 305.0f, rw);
      return;
    }
  }
  gd_tx(GD_BODYL, i18n("Resultados"), NV_C_GLASS_FG_88, rx, st.y, rw);
  int shown = 0;
  for (int i = 0; i < nTab && shown < 4; i++) {
    const EspEvento *g = &gs_games[tabIds[i]];
    if (g->estado != 2) continue;
    float ry = st.y + 43.0f + (float)shown * 84.0f;
    char line[280], sub[160];
    if (g->nParticipantes == 2) snprintf(line, sizeof line, "%s × %s", g->participantes[0].nome, g->participantes[1].nome);
    else snprintf(line, sizeof line, "%s", g->nome);
    gs_evento_quando(g, spoiler, 0, sub, sizeof sub);
    gd_tx(GD_BODYL, line, NV_C_GLASS_FG, rx, ry, rw);
    gd_tx(GD_CAP, sub, NV_C_GLASS_FG_66, rx, ry + 33.0f, rw);
    gs_cor((GfxRect){rx, ry + 67.0f, rw, 1.0f}, 0.0f, NV_C_GLASS_DIVIDER, 1.0f);
    shown++;
  }
  if (!shown) gd_tx(GD_CAP, i18n("Nenhum resultado"), NV_C_GLASS_FG_66, rx, st.y + 43.0f, rw);
}

/* E-06 · Chave: confrontos sem placa, ligacoes em fio e vagas seguintes. */
static void gs_comp_chave_time(const EspParticipante *t, const char *sigla, const char *nome, int sport,
                               float x, float y, const char *dir, int dir_forte, int apagado) {
  unsigned cor = apagado ? NV_C_GLASS_FG_66 : NV_C_GLASS_FG;
  float dw = 0.0f;
  if (dir && dir[0]) dw = gs_tx_dir(dir_forte ? GD_BODYL : GD_CAP, dir, dir_forte ? cor : NV_C_GLASS_FG_66,
                                    x + 304.0f, y + (dir_forte ? 4.0f : 8.0f), 120.0f) + 12.0f;
  if (t) gs_team(t, sport, x, y + 3.0f, 28.0f);
  else {
    gs_cor((GfxRect){x, y + 3.0f, 28.0f, 28.0f}, 14.0f, NV_C_GLASS_SEG_ON, 1.0f);
    gd_tx(GD_CAP, sigla, NV_C_GLASS_FG, x + (28.0f - gd_larg(GD_CAP, sigla)) * 0.5f, y + 7.0f, 28.0f);
  }
  gd_tx(GD_BODYL, nome, cor, x + 40.0f, y + 4.0f, 264.0f - dw);
}
static int gs_chave_vencedor(const EspEvento *g) {
  if (g->estado != 2 || g->nParticipantes < 2 || !g->participantes[0].pontos[0]) return -1;
  int a = atoi(g->participantes[0].pontos), b = atoi(g->participantes[1].pontos);
  return a == b ? -1 : a > b ? 0 : 1;
}
static void gs_comp_draw_stage_chave(const int *allIds, int nAll, int sport, int spoiler, GfxRect st) {
  int slots = nAll > 4 ? 4 : nAll;
  if (!slots) {
    gd_tx(GD_BODYL, i18n(esportes_carregando() ? "Carregando…" : "Nenhum resultado"), NV_C_GLASS_FG_66, st.x, st.y, st.w);
    return;
  }
  for (int c = 0; c < 3; c++) {
    char h[48];
    snprintf(h, sizeof h, i18n("%dª rodada"), c + 1);
    gd_tx(GD_CAP, h, NV_C_GLASS_FG_66, st.x + (float)c * 364.0f, st.y, 300.0f);
  }
  unsigned fio = NV_C_GLASS_DIVIDER;
  for (int i = 0; i < slots; i++) {
    const EspEvento *g = &gs_games[allIds[i]];
    float y = st.y + 31.0f + (float)i * 93.0f;
    int v = spoiler ? -1 : gs_chave_vencedor(g);
    char q[96] = "";
    if (g->estado == 0) {
      static const char *const DIAS[7] = {"Dom", "Seg", "Ter", "Qua", "Qui", "Sex", "Sáb"};
      int d = gs_dias_ate(g->inicio);
      struct tm tm;
      if (d == 0) snprintf(q, sizeof q, "%s · %s", i18n("Hoje"), gs_hora(g->inicio));
      else if (d < 7 && localtime_r(&g->inicio, &tm))
        snprintf(q, sizeof q, "%s%s %s", i18n(DIAS[tm.tm_wday % 7]), ajustes_idioma() == IDIOMA_PT ? "." : "", gs_hora(g->inicio));
      else snprintf(q, sizeof q, "%s", gs_data(g->inicio));
    }
    if (g->nParticipantes == 2)
      for (int p = 0; p < 2; p++) {
        const char *d = g->estado == 0 ? (p ? "" : q) : spoiler ? "–" : g->participantes[p].pontos;
        gs_comp_chave_time(&g->participantes[p], "", g->participantes[p].nome, sport, st.x + 16.0f,
                           y + 8.0f + 34.0f * (float)p, d, g->estado != 0, v >= 0 && v != p);
      }
    else gd_tx(GD_BODYL, g->nome, NV_C_GLASS_FG, st.x + 16.0f, y + 12.0f, 304.0f);
    gs_cor((GfxRect){st.x + 336.0f, y + 44.0f, 14.0f, 1.0f}, 0.0f, fio, 1.0f);
  }
  int pares = (slots + 1) / 2;
  for (int r = 0; r < pares; r++) {
    float y0 = st.y + 31.0f + (float)r * 186.0f, y = y0 + 46.0f, x = st.x + 364.0f;
    if (r * 2 + 1 < slots) gs_cor((GfxRect){st.x + 350.0f, y0 + 44.0f, 1.0f, 93.0f}, 0.0f, fio, 1.0f);
    gs_cor((GfxRect){st.x + 350.0f, y0 + 91.0f, 14.0f, 1.0f}, 0.0f, fio, 1.0f);
    for (int p = 0; p < 2; p++) {
      int at = r * 2 + p;
      const EspEvento *g = at < slots ? &gs_games[allIds[at]] : NULL;
      int v = g && !spoiler ? gs_chave_vencedor(g) : -1;
      char nome[64];
      snprintf(nome, sizeof nome, i18n("Vencedor %d"), at + 1);
      gs_comp_chave_time(v >= 0 ? &g->participantes[v] : NULL, "V", v >= 0 ? g->participantes[v].nome : nome,
                         sport, x + 16.0f, y + 8.0f + 34.0f * (float)p, "", 0, 0);
    }
    gs_cor((GfxRect){x + 336.0f, y + 44.0f, 14.0f, 1.0f}, 0.0f, fio, 1.0f);
  }
  if (pares > 1) {
    float x = st.x + 728.0f, y = st.y + 170.0f;
    gs_cor((GfxRect){x - 14.0f, st.y + 121.0f, 1.0f, 186.0f}, 0.0f, fio, 1.0f);
    gs_cor((GfxRect){x - 14.0f, y + 44.0f, 14.0f, 1.0f}, 0.0f, fio, 1.0f);
    for (int p = 0; p < 2; p++)
      gs_comp_chave_time(NULL, "T", i18n("A definir"), sport, x + 16.0f, y + 8.0f + 34.0f * (float)p, "", 0, 0);
  }
}

/* E-07 · Tabela: seis linhas de 56 a cada 57, com a posicao do time seguido
 * preservada pela ordem do provedor. Com placares ocultos, so posicao e clube. */
static void gs_comp_draw_stage_tabela(int sport, int spoiler, GfxRect st) {
  static const float COL[6] = {532.0f, 616.0f, 700.0f, 784.0f, 876.0f, 976.0f};
  static const char *const CAB[6] = {"J", "V", "E", "D", "SG", "Pts"};
  int nc = esportes_classificacao_n();
  if (nc <= 0) {
    gd_tx(GD_BODYL, i18n(esportes_classificacao_carregando() ? "Carregando…" : "Nenhum resultado"), NV_C_GLASS_FG_66, st.x, st.y, st.w);
    return;
  }
  gd_tx(GD_CAP, i18n("Pos"), NV_C_GLASS_FG_66, st.x + 16.0f, st.y + 11.0f, 60.0f);
  gd_tx(GD_CAP, i18n("Clube"), NV_C_GLASS_FG_66, st.x + 84.0f, st.y + 11.0f, 400.0f);
  if (!spoiler) for (int c = 0; c < 6; c++) {
    const char *h = i18n(CAB[c]);
    gs_tx_dir(GD_CAP, h, NV_C_GLASS_FG_66, st.x + COL[c] + (c >= 4 ? 72.0f : 64.0f), st.y + 11.0f, 72.0f);
  }
  int rows = nc > 6 ? 6 : nc;
  for (int i = 0; i < rows; i++) {
    const EspClassif *it = esportes_classificacao_item(i);
    float ry = st.y + 40.0f + (float)i * 57.0f;
    char v[24];
    snprintf(v, sizeof v, "%d", it->pos > 0 ? it->pos : i + 1);
    gd_tx(GD_BODYL, v, NV_C_GLASS_FG, st.x + 16.0f, ry + 15.0f, 60.0f);
    if (it->logo[0]) esportesui_logo(it->logo, sport, (GfxRect){st.x + 84.0f, ry + 8.0f, 40.0f, 40.0f});
    gd_tx(GD_BODYL, it->nome, NV_C_GLASS_FG, st.x + 138.0f, ry + 15.0f, 400.0f);
    if (!spoiler) {
      const int val[6] = {it->jogos, it->vitorias, it->empates, it->derrotas, it->saldo, it->pontos};
      for (int c = 0; c < 6; c++) {
        if (c == 4 && val[c] < 0) snprintf(v, sizeof v, "−%d", -val[c]);
        else snprintf(v, sizeof v, c == 4 && val[c] > 0 ? "+%d" : "%d", val[c]);
        gs_tx_dir(c == 5 ? GD_TITLE : GD_BODYL, v, NV_C_GLASS_FG,
                  st.x + COL[c] + (c >= 4 ? 72.0f : 64.0f), ry + (c == 5 ? 11.0f : 15.0f), 100.0f);
      }
    }
    gs_cor((GfxRect){st.x, ry + 56.0f, st.w, 1.0f}, 0.0f, NV_C_GLASS_DIVIDER, 1.0f);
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

  /* 1. Cabecalho: logo 96 em papel, nome 40/700, temporada e o seletor (3100). */
  {
    GfxRect lb = {48.0f, 116.0f + shiftY, 96.0f, 96.0f};
    if (gs_comp_league.logo[0]) gs_marca_papel(gs_comp_league.logo, lb, 21.0f, 12.0f, NV_C_QR_PAPER);
    else {
      gs_cor(lb, 21.0f, NV_C_QR_PAPER, 1.0f);
      char mg[8];
      gs_picker_monogram(gs_comp_league.nome, mg);
      gd_tx(GD_TITLE, mg, GD_PAPEL_TINTA, lb.x + (96.0f - gd_larg(GD_TITLE, mg)) * 0.5f, lb.y + 31.0f, 96.0f);
    }
    gd_tx(TXT_VOD_40B, gs_comp_league.nome[0] ? gs_comp_league.nome : i18n("Ligas"),
          NV_C_GLASS_FG, 168.0f, 126.0f + shiftY, 1380.0f);
    char temp[120];
    gs_comp_temporada(sport, isCup, temp, sizeof temp);
    gd_tx(GD_BODY, temp, NV_C_GLASS_FG_88, 168.0f, 178.0f + shiftY, 1380.0f);
    const char *t = i18n("Esportes e ligas");
    float w = gs_pilula_w(t, "aj_trophy", 24.0f, 10.0f, 0);
    gs_pilula_fx(3100, t, "aj_trophy", 0, 1872.0f - w, 136.0f, w, 24.0f, 10.0f, NV_C_GLASS_KEY, 0, 0);
  }

  /* 2. Abas da competicao (3110..3114): foco no acento, a pagina ativa em
   * $glass-seg-on quando o foco esta noutro lugar, demais sem placa. */
  {
    char aoVivo[48];
    if (nLive > 0) snprintf(aoVivo, sizeof aoVivo, "%s · %d", i18n("Ao vivo"), nLive);
    else snprintf(aoVivo, sizeof aoVivo, "%s", i18n("Ao vivo"));
    const char *abas[5] = {i18n("Jogos"), aoVivo, i18n("Próximos"), i18n("Resultados"), i18n(isCup ? "Chave" : "Tabela")};
    float tx = 48.0f;
    for (int i = 0; i < 5; i++) {
      float w = gs_pilula_w(abas[i], NULL, 24.0f, 0.0f, gs_comp_tab == i);
      gs_pilula_fx(3110 + i, abas[i], NULL, 0, tx, 236.0f, w, 24.0f, 0.0f, 0, gs_comp_tab == i, 0);
      tx += w + 12.0f;
    }
  }

  /* 3. Palco (48, 324, 1064, 405): so ele troca entre as abas. */
  {
    GfxRect stage = {48.0f, 324.0f + shiftY, 1064.0f * sx, 405.0f};
    if (gs_comp_tab == 4) {
      if (isCup) gs_comp_draw_stage_chave(allIds, nAll, sport, spoiler, stage);
      else gs_comp_draw_stage_tabela(sport, spoiler, stage);
    } else {
      gs_comp_draw_stage_jogos(tabIds, nTab, sport, spoiler, stage);
    }
  }

  /* 4. Previa fixa (1152, 324, 720, 405) e «Onde assistir» (1152, 745, 720, 56). */
  {
    const EspEvento *pvEv = nAll > 0 ? &gs_games[allIds[gs_comp_sel_idx]] : NULL;
    GfxRect pv = {1152.0f, 324.0f, 720.0f, 405.0f};
    gs_preview_desenhar(pv, pvEv, sport, 1.0f, (float)NV_R_PANEL, 0, 0, 0);
    {
      static const float pos[3] = {0.0f, 0.62f, 1.0f};
      const unsigned cor[3] = {GD_COM_ALFA(NV_C_FLOW00_HERO_SCRIM_90, 0), GD_COM_ALFA(NV_C_FLOW00_HERO_SCRIM_90, 0),
                               GD_COM_ALFA(NV_C_FLOW00_HERO_SCRIM_90, 230)};
      gfx_degrade(pv, (float)NV_R_PANEL, 0, 3, pos, cor);
    }
    gs_disco((GfxRect){pv.x + pv.w - 72.0f, pv.y + 24.0f, 48.0f, 48.0f}, "aj_volume-x", 20.0f);
    if (pvEv) {
      char cap[280], q[160];
      gs_evento_quando(pvEv, spoiler, 0, q, sizeof q);
      gd_tx(GD_APOIO, q, NV_C_GLASS_FG_88, pv.x + 24.0f, pv.y + 325.0f, pv.w - 48.0f);
      if (pvEv->nParticipantes == 2 && pvEv->estado != 0 && !spoiler && pvEv->participantes[0].pontos[0])
        snprintf(cap, sizeof cap, "%s %s–%s %s", pvEv->participantes[0].nome, pvEv->participantes[0].pontos,
                 pvEv->participantes[1].pontos, pvEv->participantes[1].nome);
      else if (pvEv->nParticipantes == 2)
        snprintf(cap, sizeof cap, "%s × %s", pvEv->participantes[0].nome, pvEv->participantes[1].nome);
      else snprintf(cap, sizeof cap, "%s", pvEv->nome);
      gd_tx(GD_BODYL, cap, NV_C_GLASS_FG, pv.x + 24.0f, pv.y + 349.0f, pv.w - 48.0f);
    }

    GfxRect ow = {1152.0f, 745.0f, 720.0f, 56.0f};
    float f = gv_ff(3130), v = gv_ff_tinta(f);
    GfxTransforma pose = gv_ff_afunda(3130, ow);
    if (f < 1.0f) gs_cor(ow, 28.0f, ajustes_vidro() ? NV_C_GLASS_KEY : NV_C_SOLID_CHIP, 1.0f);
    plrui_pilula_foco(ow, f);
    unsigned tinta = gd_mistura(NV_C_GLASS_FG, gd_tinta_foco(), v);
    char cid[128], cnome[160], rot[260], logo[512];
    const char *ch = NULL;
    if (pvEv && gs_watch_active_id[0] && !strcmp(pvEv->id, gs_selected.id))
      for (int j = 0; j < gs_watch_n; j++)
        if (gs_watch_id_match(gs_watch[j].id, gs_watch_active_id)) {
          ch = gs_watch[j].name;
          snprintf(cid, sizeof cid, "%s", gs_watch[j].id);
          break;
        }
    if (!ch) ch = gs_evento_canal(pvEv, cid, sizeof cid, cnome, sizeof cnome);
    int num = gs_canal_info(cid, logo, sizeof logo);
    int u = snprintf(rot, sizeof rot, "%s%s%s", i18n("Onde assistir"), ch[0] ? " · " : "", ch);
    if (num > 0 && u > 0 && u < (int)sizeof rot) {
      snprintf(rot + u, sizeof rot - (size_t)u, " · ");
      size_t v = strlen(rot);
      snprintf(rot + v, sizeof rot - v, i18n("canal %d"), num);
    }
    GfxRect disco = {ow.x + 8.0f, ow.y + 8.0f, 40.0f, 40.0f};
    if (logo[0]) gs_marca_papel(logo, disco, 20.0f, 4.0f, NV_C_QR_PAPER);
    else gs_cor(disco, 20.0f, NV_C_GLASS_SEG_ON, 1.0f);
    if (!logo[0]) gd_icone("aj_tv", disco.x + 9.0f, disco.y + 9.0f, 22.0f, tinta);
    gd_tx(f > 0.5f ? GD_BODYL_SEL : GD_BODYL, rot, tinta, ow.x + 62.0f, ow.y + 15.0f, ow.w - 120.0f);
    gd_icone("aj_chevron-right", ow.x + ow.w - 42.0f, ow.y + 17.0f, 22.0f, gd_mistura(NV_C_GLASS_FG_66, gd_tinta_foco(), v));
    gfx_transforma_por(pose);
    ponteiro_alvo(ow.x, ow.y, ow.w, ow.h, point_focus, point_activate, 3130, 0);
    gv_registra(3130, ow.x, ow.y, ow.w, ow.h);
  }

  /* 5. «Hoje e a seguir»: quatro cartoes 444x156 a cada 460 (3140..3143). */
  {
    gd_tx(GD_TITLE, i18n("Hoje e a seguir"), NV_C_GLASS_FG, 48.0f, 817.0f, 900.0f);
    float cw = (GV_MW - 48.0f) / 4.0f, raio = (float)NV_R_TILE;
    int show = nAll > 4 ? 4 : nAll;
    for (int i = 0; i < show; i++) {
      const EspEvento *g = &gs_games[allIds[i]];
      int id = 3140 + i;
      GfxRect r = {48.0f + (float)i * (cw + 16.0f), 860.0f, cw, 156.0f};
      float luz = gv_ff(id);
      GfxTransforma pose = gs_foto_ini(id, gv_btn_foc(id), r, 8.0f);
      gs_cor(r, raio, NV_C_SOLID_INFO, 1.0f);
      esportesui_fundo_limpo(r, sport, raio);
      {
        /* Faixa do texto do meio para baixo e sombra da esquerda, uma so passada cada. */
        static const float ph[2] = {0.15f, 1.0f}, pv2[4] = {0.0f, 0.41f, 0.4101f, 1.0f};
        const unsigned ch[2] = {NV_C_FLOW00_HERO_SCRIM_95, NV_C_FLOW00_HERO_SCRIM_35};
        const unsigned cv[4] = {GD_COM_ALFA(NV_C_FLOW00_TITLE_SCRIM, 0), GD_COM_ALFA(NV_C_FLOW00_TITLE_SCRIM, 0),
                                NV_C_FLOW00_TITLE_SCRIM, NV_C_FLOW00_TITLE_SCRIM};
        gfx_degrade(r, raio, 1, 2, ph, ch);
        gfx_degrade(r, raio, 0, 4, pv2, cv);
      }
      gs_foco_foto(r, raio, luz);
      for (int p = 0; p < g->nParticipantes && p < 2; p++)
        gs_team(&g->participantes[p], sport, r.x + 20.0f + (float)p * 48.0f, r.y + 20.0f, 40.0f);
      char nome[260], q[260];
      if (g->nParticipantes == 2) snprintf(nome, sizeof nome, "%s × %s", g->participantes[0].nome, g->participantes[1].nome);
      else snprintf(nome, sizeof nome, "%s", g->nome);
      gd_tx(GD_BODYL, nome, NV_C_GLASS_FG, r.x + 20.0f, r.y + 66.0f, cw - 40.0f);
      gs_evento_quando(g, spoiler, 1, q, sizeof q);
      gd_tx(GD_CAP, q, NV_C_GLASS_FG_88, r.x + 20.0f, r.y + 99.0f, cw - 40.0f);
      gfx_transforma_por(pose);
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
  float targetH = 87.0f + (gs_ajustes_nligas > 0 ? 38.0f + (float)gs_ajustes_nligas * 83.0f : 0.0f) + 38.0f + 4.0f * 83.0f - 16.0f + 28.0f;
  if (targetH > 1018.0f) targetH = 1018.0f;

  GfxRect ir = gs_ajustes_rect_atual(targetH);
  float veuA = (float)f05_ilha_veu_alfa_atual(&gs_ajustes_ilha);
  float formaA = (float)f05_ilha_forma_alfa(&gs_ajustes_ilha);
  float contA = (float)f05_ilha_conteudo_alfa_atual(&gs_ajustes_ilha);
  float k = (float)f05_ilha_caixa_frac(&gs_ajustes_ilha);
  float raio = (float)f05_mix(29.0, NV_R_ISLAND, k);

  if (gv_reg) ponteiro_camada();
  gs_cor((GfxRect){0.0f, 0.0f, NV_TELA_W, NV_TELA_H}, 0.0f, NV_C_FLOW00_HERO_SCRIM_65, veuA);
  gd_sombra(ir, raio, formaA);
  gd_painel(ir, raio, 1, formaA);
  gd_relogio_cresce(ir.x + ir.w, k, 0);

  if (contA > 0.01f) {
    gfx_opacidade_grupo = contA;
    GfxRecorteAnt clip = gfx_recorte_dentro(ir.x, ir.y, ir.w, ir.h);
    float px = 1260.0f, rw = 584.0f, cy = 118.0f;
    gd_tx(GD_TITLE, i18n("Ajustes de esportes"), NV_C_GLASS_FG, px, 47.0f, 420.0f);
    gs_cor((GfxRect){1232.0f, 97.0f, 640.0f, 1.0f}, 0.0f, NV_C_GLASS_DIVIDER, 1.0f);
    if (gs_ajustes_nligas > 0) {
      gd_grupo(i18n("Ligas visíveis"), px, cy);
      cy += 38.0f;
      for (int i = 0; i < gs_ajustes_nligas; i++) {
        int kc = gs_ajustes_ligas[i], m = esportes_catalogo_modalidade(kc), nEv = 0;
        const EspLiga *l = esportes_catalogo_liga(kc);
        const EspModalidade *mod = esportes_modalidade(m);
        int vis = l && esportes_liga_habilitada(m, l->id);
        for (int e = 0; e < esportes_catalogo_eventos_n(kc); e++) {
          const EspEvento *ev = esportes_catalogo_evento(kc, e);
          if (ev && gs_today(ev->inicio)) nEv++;
        }
        char hoje[48], sub[128];
        if (nEv > 1) snprintf(hoje, sizeof hoje, i18n("%d jogos hoje"), nEv);
        else snprintf(hoje, sizeof hoje, "%s", i18n(nEv ? "1 jogo hoje" : mod && !strcmp(mod->id, "racing") ? "sem corrida hoje" : "sem jogos hoje"));
        snprintf(sub, sizeof sub, "%s · %s", mod ? i18n(mod->nome) : "", hoje);
        gd_linha(2050 + i, vis ? "aj_eye" : "aj_eye-off", l ? l->nome : "", sub, i18n(vis ? "Visível" : "Oculta"), px, cy, rw);
        cy += 83.0f;
      }
    }
    gd_grupo(i18n("Agenda"), px, cy);
    cy += 38.0f;
    gd_linha(2036, "aj_eye-off", i18n("Ocultar placares"), i18n("Esconde gols e resultados"),
             i18n(gs_sem_spoiler() ? "Sim" : "Não"), px, cy, rw);
    cy += 83.0f;
    {
      char seg[64];
      int n = esportes_favoritos_times();
      if (n == 1) snprintf(seg, sizeof seg, "%s", i18n("1 time seguido"));
      else snprintf(seg, sizeof seg, i18n("%d times seguidos"), n);
      gd_linha(2038, "aj_star", i18n("Só meus times"), seg, i18n(gs_so_meus_times ? "Sim" : "Não"), px, cy, rw);
    }
    cy += 83.0f;
    gd_linha(2037, "aj_radio", i18n("Troca automática"), i18n("Muda de canal no início do jogo"),
             i18n(glem_autosintonia_ativa() ? "Sim" : "Não"), px, cy, rw);
    cy += 83.0f;
    gd_linha(2035, "aj_check-check", i18n("Conferir canal"), i18n("Verifica a programação antes de abrir"),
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

  /* Veu 90% em volta da previa, que fica intacta. */
  {
    GfxRect pv = gs_watch_preview_rect;
    const float tw = 1920.0f, th = 1080.0f;
    const unsigned v = NV_C_FLOW00_HERO_SCRIM_90;
    if (pv.y > 0.0f) gs_cor((GfxRect){0.0f, 0.0f, tw, pv.y}, 0.0f, v, 1.0f);
    if (pv.y + pv.h < th) gs_cor((GfxRect){0.0f, pv.y + pv.h, tw, th - (pv.y + pv.h)}, 0.0f, v, 1.0f);
    if (pv.x > 0.0f) gs_cor((GfxRect){0.0f, pv.y, pv.x, pv.h}, 0.0f, v, 1.0f);
    if (pv.x + pv.w < tw) gs_cor((GfxRect){pv.x + pv.w, pv.y, tw - (pv.x + pv.w), pv.h}, 0.0f, v, 1.0f);
  }
  int sport = gs_sport_id(gs_selected.modalidade);
  if (sport < 0) sport = 0;
  gs_preview_veu = 1;
  gs_preview_c06 = gs_mc_ramo_futuro ? 1.0f : 0.0f;
  gs_preview_desenhar(gs_watch_preview_rect, &gs_selected, sport, 1.0f, (float)NV_R_CONTAINER, 2, 1, 0);
  gs_preview_veu = 0;
  gs_preview_c06 = 0.0f;

  /* Folha (68, 160, 760), sempre a esquerda da previa. */
  float prW = 760.0f;
  if (gs_watch_preview_rect.x > 400.0f && 68.0f + prW > gs_watch_preview_rect.x - 24.0f)
    prW = gs_watch_preview_rect.x - 68.0f - 24.0f;
  int show = gs_watch_n > 4 ? 4 : gs_watch_n;
  GfxRect pr = {68.0f, 160.0f, prW, gs_watch_sheet_mode && show > 3 ? 519.0f + 126.0f * (float)(show - 3) : 519.0f};
  gd_sombra(pr, (float)NV_R_ISLAND, 1.0f);
  gd_material(pr, (float)NV_R_ISLAND, GFX_VIDRO_DENS_MODAL, 1.0f);

  float px = pr.x + 28.0f, rw = pr.w - 56.0f;
  if (gs_watch_sheet_mode) {
    gd_tx(GD_TITLE, i18n("Onde assistir"), NV_C_GLASS_FG, px, pr.y + 28.0f, rw);
    if (show) gd_tx(GD_BODY, i18n("Escolha o canal sem perder a posição do vídeo."), NV_C_TEXT_SECONDARY, px, pr.y + 86.0f, rw);
    for (int j = 0; j < show; j++) {
      int id = 2040 + j;
      int isActive = gs_watch_active_id[0] ? gs_watch_id_match(gs_watch[j].id, gs_watch_active_id) : 0;
      int isPending = gs_watch_pending_id[0] ? gs_watch_id_match(gs_watch[j].id, gs_watch_pending_id) : 0;
      GfxRect rr = {px, pr.y + 135.0f + (float)j * 126.0f, rw, 104.0f};
      float f = gv_ff(id);
      rr = gv_ff_ceder(rr, f);
      GfxTransforma pose = gv_ff_afunda(id, rr);
      unsigned t1 = gs_foco_placa(rr, (float)NV_R_TILE, f, 0, NV_C_GLASS_FG);
      unsigned t2 = gs_foco_tinta(f, NV_C_TEXT_SECONDARY);
      GfxRect lb = {rr.x + 16.0f, rr.y + 16.0f, 72.0f, 72.0f};
      if (gs_watch[j].logo[0]) gs_marca_papel(gs_watch[j].logo, lb, (float)NV_R_CARD, 4.0f, NV_C_EO_TEXT);
      else gs_cor(lb, (float)NV_R_CARD, NV_C_EO_TEXT, 1.0f);
      if (!gs_watch[j].logo[0]) gd_icone("aj_tv", lb.x + 20.0f, lb.y + 20.0f, 32.0f, NV_C_GLASS_TINTA);
      gd_tx(GD_TITLE, gs_watch[j].name, t1, rr.x + 112.0f, rr.y + 23.0f, rw - 112.0f - 76.0f);
      char sub[180], num[48] = "";
      int canal = gs_canal_info(gs_watch[j].id, NULL, 0);
      /* C-08: o selo do canal; sem selo no nome do provedor, o numero. */
      if (gs_canal_quali[0]) snprintf(num, sizeof num, "%s", gs_canal_quali);
      else if (canal > 0) snprintf(num, sizeof num, i18n("canal %d"), canal);
      snprintf(sub, sizeof sub, "%s%s%s", i18n(j == 0 ? "Principal" : "Alternativa"), isPending || num[0] ? " · " : "",
               isPending ? i18n("Abrindo…") : num);
      gd_tx(GD_CAP, sub, t2, rr.x + 112.0f, rr.y + 63.0f, rw - 112.0f - 76.0f);
      gd_icone(isActive ? "aj_check" : "aj_chevron-right", rr.x + rw - 48.0f, rr.y + 40.0f, 24.0f, t1);
      gfx_transforma_por(pose);
      ponteiro_alvo(rr.x, rr.y, rr.w, rr.h, point_focus, point_activate, id, 0);
      gv_registra(id, rr.x, rr.y, rr.w, rr.h);
    }
    if (!show) {
      char broadcasters[300] = "";
      for (int j = 0; j < gs_selected.nEmissoras; j++) {
        size_t bn = strlen(broadcasters);
        snprintf(broadcasters + bn, sizeof broadcasters - bn, "%s%s", j ? " · " : "", gs_selected.emissoras[j]);
      }
      gd_tx(GD_BODYL, broadcasters[0] ? broadcasters : i18n("Nenhum canal encontrado para este evento"),
            NV_C_TEXT_SECONDARY, px, pr.y + 84.0f, rw);
      gv_button(2049, i18n("Voltar"), "pl_chevron-left", px, pr.y + 202.0f, 200.0f, 0, 1);
    }
  } else {
    gd_tx(GD_TITLE, i18n("Favoritos"), NV_C_GLASS_FG, px, pr.y + 28.0f, rw);
    gd_tx(GD_BODY, gs_selected.nome, NV_C_TEXT_SECONDARY, px, pr.y + 76.0f, rw);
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

static int gs_mc_foco_existe(int id) {
  for (int i = 0; i < num_focus; i++) if (next_focus[i] == id) return 1;
  return 0;
}
/* Primeira acao desenhada no pe da aba Transmissao, 0 se nenhuma. */
static int gs_mc_primeiro_pe(void) {
  if (gs_watch_n > 3 && gs_mc_foco_existe(2095)) return 2095;
  return gs_mc_foco_existe(2089) ? 2089 : gs_mc_foco_existe(2096) ? 2096 : 0;
}
/* Acao que recebe o foco ao descer do conteudo: a primeira da faixa. */
static int gs_mc_acao(void) { return gs_mc_foco_existe(2094) ? 2094 : 2020; }

static int gs_lista_arrow(SDL_Keycode k);
static int gs_arrow(SDL_Keycode k, int repeat) {
  Uint32 now = SDL_GetTicks();
  if (!repeat || k != gs_key) { gs_key = k; gs_repeat_at = now + (repeat ? 120 : 300); }
  else { if ((Sint32)(now - gs_repeat_at) < 0) return 1; gs_repeat_at = now + 120; }
  if (gs_picker_arrow(k)) return 1;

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
        focus = gs_tab == 3 && gs_mc_foco_existe(GS_MC_CANAL) ? GS_MC_CANAL
              : gs_tab == 3 && gs_mc_primeiro_pe() ? gs_mc_primeiro_pe() : gs_mc_acao();
        return 1;
      }
      return 1;
    }
    /* Aba Transmissao: canais em coluna e, embaixo, a faixa de acoes do jogo. */
    if (tabsOn && focus >= GS_MC_CANAL && focus < GS_MC_CANAL + 3) {
      if (k == SDLK_UP) focus = focus > GS_MC_CANAL ? focus - 1 : 2090 + gs_tab;
      else if (k == SDLK_DOWN) focus = gs_mc_foco_existe(focus + 1) && focus < GS_MC_CANAL + 2 ? focus + 1
                                     : gs_mc_primeiro_pe() ? gs_mc_primeiro_pe() : gs_mc_acao();
      return 1;
    }
    if (tabsOn && gs_tab == 3 && (focus == 2089 || focus == 2096 || (focus == 2095 && gs_watch_n > 3)) &&
        (k == SDLK_UP || k == SDLK_DOWN)) {
      if (k == SDLK_DOWN) { focus = gs_mc_acao(); return 1; }
      focus = 2090 + gs_tab;
      for (int j = 2; j >= 0; j--) if (gs_mc_foco_existe(GS_MC_CANAL + j)) { focus = GS_MC_CANAL + j; break; }
      return 1;
    }
    /* Faixa de acoes: Up entra nas abas so com B > 0.5; no C-06 Down leva ao
     * «Ver canais» do cartao. */
    if ((focus == 2094 || focus == 2080 || focus == 2095 || focus == 2088) && (k == SDLK_DOWN || k == SDLK_UP)) {
      if (k == SDLK_DOWN) {
        if (tabsOn) focus = 2090 + gs_tab;
        else if (gs_mc_ramo_futuro && focus != 2095 && gs_mc_foco_existe(2095)) focus = 2095;
        return 1;
      }
      if (tabsOn) focus = gs_tab == 3 && gs_mc_primeiro_pe() ? gs_mc_primeiro_pe() : 2090 + gs_tab;
      /* No «Ver canais» do cartao sobe para a acao do jogo: Lembrar antes da hora
       * marcada, Assistir depois dela enquanto o placar nao abre. */
      else focus = gs_mc_ramo_futuro && focus == 2095 && gs_mc_foco_existe(2088) ? 2088
                 : gs_mc_ramo_futuro && focus == 2095 && gs_mc_foco_existe(2080) ? 2080 : 2020;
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
    if (k == SDLK_LEFT && (focus == 2060 || focus == 2062 || focus == 2070)) return 1;
    if (focus == 2061 && k == SDLK_RIGHT && gs_agenda_n > 0) { focus = 3000 + gs_hub_agenda_ini(); return 1; }
    if (focus >= 3000 && focus < 3004) {
      if (k == SDLK_LEFT) { focus = 2060; return 1; }
      if (k == SDLK_UP && focus == 3000 + gs_hub_agenda_ini()) { focus = 2001; return 1; }
      if (k == SDLK_DOWN && focus == 3000 + gs_agenda_n - 1) { focus = 2072; return 1; }
    }
    /* Subir para as abas cai sempre na aba da pagina, nunca na mais proxima. */
    if ((!nav_spatial(k) || (focus >= 1100 && focus <= 1107)) && k == SDLK_UP) focus = 1102;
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

  if (gs_lista_arrow(k)) return 1;
  if (focus == 2076) { nav_spatial(k); return 1; }
  if (focus >= 2070 && focus < 2076) {
    int i = focus - 2070, j = i;
    if (k == SDLK_LEFT && i == 0) return 1;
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

/* Lista sem itens: o mesmo painel do destaque vazio do Hub, com a acao que
 * resta (Atualizar, quando a busca falhou). */
static void gs_empty_draw(float y, int state, const char *titulo, const char *corpo, int acao, const char *rotulo, const char *icone) {
  GfxRect r = {GV_MX, y, GV_MW, 296.0f};
  float cx = r.x + 32.0f, w = r.w - 124.0f;
  gs_cor(r, (float)NV_R_CONTAINER, NV_C_GLASS_INFO, 1.0f);
  if (state > 0) {
    plrui_anel_solto(cx + 22.0f, y + 72.0f, 22.0f, SDL_GetTicks(), 0.85f);
    gd_tx(TXT_VOD_40B, i18n("Carregando…"), NV_C_GLASS_FG, cx + 68.0f, y + 48.0f, w);
    return;
  }
  gd_icone(state < 0 ? "aj_wifi-off" : icone, cx, y + 50.0f, 44.0f, NV_C_GLASS_FG_66);
  gd_tx(TXT_VOD_40B, i18n(state < 0 ? "Não foi possível atualizar os eventos" : titulo), NV_C_GLASS_FG, cx + 60.0f, y + 48.0f, w);
  if (state < 0) { corpo = "Não foi possível carregar. Use Atualizar para tentar novamente."; acao = 2034; rotulo = "Atualizar"; icone = "aj_rotate-cw"; }
  if (corpo) gd_tx(GD_BODYL, i18n(corpo), NV_C_GLASS_FG_88, cx + 60.0f, y + 108.0f, w);
  if (acao) {
    const char *b = i18n(rotulo);
    gs_pilula(acao, b, icone, cx + 60.0f, y + 164.0f, gs_pilula_w(b, icone, 20.0f, 10.0f, 1), NV_C_GLASS_CHIP, 0);
  }
}
static void gs_empty(void) { gs_empty_draw(GS_LISTA_Y, gs_empty_state(screen), "Nenhum resultado", NULL, 0, NULL, "aj_calendar"); }

static void gs_pager(int linhas, int vis) {
  int max = linhas > vis ? linhas - vis : 0;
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
  int i = gs_page * GS_LISTA_COLS + id - 2200;
  if (i >= 0 && i < gs_n) {
    gs_watch_abrir(&gs_games[i], (GfxRect){1152.0f, 324.0f, 720.0f, 405.0f});
  }
}

/* Modalidades visiveis na pagina de escolha, na ordem do catalogo. */
static int gs_modalidades(int ids[16]) {
  int n = 0, config = !strcmp(screen, "esportes-modalidades-config");
  for (int m = 0; m < esportes_modalidades_n() && n < 16; m++)
    if ((config || esportes_habilitado(m)) && gs_contains(i18n(esportes_modalidade(m)->nome))) ids[n++] = m;
  return n;
}
/* Lista da pagina: primeiro id e total de itens. 0 fora de uma lista. */
static int gs_lista_base(int *total) {
  int base = 0, n = 0;
  if (!strcmp(screen, "esportes-canais")) { base = 2700; n = gs_live(-1, NULL, NULL, NULL); }
  else if (!strcmp(screen, "esportes-times")) { gs_team_collect(); base = 2800; n = gs_team_n; }
  else if (!strcmp(screen, "esportes-catalogo") || !strcmp(screen, "esportes-visibilidade")) { base = 2500; n = gs_count; }
  else if (!strcmp(screen, "esportes-noticias")) { base = 2600; n = esportes_noticias_n(); }
  else if (!strcmp(screen, "esportes-favoritos") || !strcmp(screen, "esportes-hoje") ||
           !strcmp(screen, "esportes-proximos") || !strcmp(screen, "esportes-resultados")) { base = 2200; n = gs_n; }
  *total = n;
  return base;
}
static int gs_lista_arrow(SDL_Keycode k) {
  int ids[16], n = 0, at = -1, cols = GS_LISTA_COLS, vis = GS_LISTA_LIN, base = 0;
  if (!strcmp(screen, "esportes-modalidades") || !strcmp(screen, "esportes-modalidades-config")) {
    if (focus < 2400 || focus >= 2416) return 0;
    cols = GS_MOD_COLS; vis = GS_MOD_LIN; n = gs_modalidades(ids);
    for (int i = 0; i < n; i++) if (ids[i] == focus - 2400) at = i;
    if (at < 0) return 0;
  } else {
    gs_prepare();
    base = gs_lista_base(&n);
    if (!base || focus < base || focus >= base + GS_LISTA_VIS) return 0;
    at = gs_page * cols + focus - base;
  }
  int prox = at;
  if (k == SDLK_LEFT) { if (at % cols == 0) return 1; prox--; }
  else if (k == SDLK_RIGHT) { if (at % cols == cols - 1) return 1; prox++; }
  else if (k == SDLK_UP) { if (at < cols) { nav_spatial(k); return 1; } prox -= cols; }
  else if (k == SDLK_DOWN) { prox += cols; if (prox >= n && at / cols < (n - 1) / cols) prox = n - 1; }
  else return 0;
  if (prox < 0 || prox >= n) return 1;
  int lin = prox / cols;
  gs_page = gd_topo(gs_page, lin, vis, (n + cols - 1) / cols, 1);
  focus = base ? base + prox - gs_page * cols : 2400 + ids[prox];
  return 1;
}
/* A linha que rola: mola da grade, um passo por quadro; troca de pagina assenta. */
static float gs_lista_rola(void) {
  if (strcmp(gs_grid_page, screen)) { snprintf(gs_grid_page, sizeof gs_grid_page, "%s", screen); gs_grid_row = (float)gs_page; gs_grid_v = 0; }
  if (gv_reduzir_movimento()) { gs_grid_row = (float)gs_page; gs_grid_v = 0; }
  else gs_grid_row = gd_rolar(&gs_grid_v, gs_grid_row, (float)gs_page);
  return gs_grid_row;
}
static GfxRect gs_lista_rect(int i, float rola) {
  float w = (GV_MW - GS_LISTA_VAO) * 0.5f;
  return (GfxRect){GV_MX + (float)(i % GS_LISTA_COLS) * (w + GS_LISTA_VAO), GS_LISTA_Y + ((float)(i / GS_LISTA_COLS) - rola) * GS_LISTA_H, w, GS_LISTA_H};
}
static void gs_lista_alvo(int id, GfxRect r, void (*segurar)(int, int)) {
  ponteiro_alvo(r.x, r.y, r.w, r.h, point_focus, point_activate, id, 0);
  if (segurar) ponteiro_alvo_segurar(segurar);
  gv_registra(id, r.x, r.y, r.w, r.h);
}
/* Linha de lista na gramatica da agenda do Hub: emblema de 48, nome, apoio e o
 * estado a direita; o foco e a folha clara. */
static void gs_lista_linha(int id, const char *logo, int m, const char *icone, const char *nome, const char *apoio, const char *estado, const char *marca, GfxRect c) {
  GfxRect rr = {c.x - 16.0f, c.y + 4.0f, c.w + 16.0f, 120.0f};
  float f = gs_ff(id), v = gv_ff_tinta(f);
  GfxTransforma pose = gs_afunda(id, rr);
  gd_papel_foco(gv_ff_ceder(rr, f), (float)NV_R_TILE, f);
  c = gv_ff_ceder(c, f);
  unsigned forte = gd_mistura(NV_C_GLASS_FG, GD_PAPEL_TINTA, v);
  unsigned fraco = gd_mistura(NV_C_GLASS_MUT, GD_COM_ALFA(GD_PAPEL_TINTA, 178), v);
  if (logo && logo[0]) esportesui_logo(logo, m, (GfxRect){c.x, c.y + 40.0f, 48.0f, 48.0f});
  else if (icone) gd_icone(icone, c.x + 10.0f, c.y + 50.0f, 28.0f, forte);
  float ew = estado && estado[0] ? gd_larg(GD_CAP, estado) + 24.0f : 0.0f, mw = marca ? 40.0f : 0.0f;
  float tx = c.x + 72.0f, tw = c.w - 72.0f - 20.0f - ew - mw;
  gd_tx(GD_BODYL, nome, forte, tx, c.y + (apoio && apoio[0] ? 35.0f : 50.0f), tw);
  if (apoio && apoio[0]) gd_tx(GD_CAP, apoio, fraco, tx, c.y + 69.0f, tw);
  if (ew > 0) gd_tx(GD_CAP, estado, fraco, c.x + c.w - 20.0f - (ew - 24.0f), c.y + (GS_LISTA_H - gd_caixa(GD_CAP)) * 0.5f, ew);
  if (marca) gd_icone(marca, c.x + c.w - 44.0f, c.y + 52.0f, 24.0f, forte);
  gfx_transforma_por(pose);
  gs_lista_alvo(id, rr, NULL);
}
/* Titulo e acoes na altura dos atalhos do Hub: a volta em pilula, como no Match
 * Center do futuro, e as acoes a direita. */
static void gs_lista_cabecalho(const char *titulo, const char *apoio, int times) {
  float tx = gs_trilha_pilula(titulo, 124.0f);
  if (apoio && apoio[0]) gd_tx(GD_BODYL, apoio, NV_C_GLASS_MUT, tx + 16.0f, 139.0f, 400.0f);
  struct { int id, lit; const char *t, *ico; } p[3] = {
    {2021, query[0] != 0, query[0] ? query : i18n("Buscar"), "aj_search"},
    {2022, 0, i18n("Escolher times"), "aj_plus"},
    {2002, gs_sem_spoiler() || gs_so_meus_times, i18n("Filtros"), "aj_sliders-horizontal"}};
  float x = GV_MX + GV_MW;
  for (int i = 2; i >= 0; i--) {
    if (i == 1 && !times) continue;
    float w = gs_pilula_w(p[i].t, p[i].ico, 20.0f, 10.0f, 0);
    if (!i) w = fminf(w, 260.0f);
    x -= w;
    gs_pilula(p[i].id, p[i].t, p[i].ico, x, 124.0f, w, NV_C_GLASS_CHIP, p[i].lit);
    x -= 24.0f;
  }
}
static void gs_lista_modalidades(void) {
  int config = !strcmp(screen, "esportes-modalidades-config"), ids[16], n = gs_modalidades(ids);
  gs_pager((n + GS_MOD_COLS - 1) / GS_MOD_COLS, GS_MOD_LIN);
  float rola = gs_lista_rola(), cw = (GV_MW - 72.0f) / (float)GS_MOD_COLS;
  if (!n) { gs_empty(); return; }
  GfxRecorteAnt clip = gfx_recorte_dentro(GV_MX - 24.0f, GS_LISTA_Y - 16.0f, GV_MW + 48.0f, NV_TELA_H - GS_LISTA_Y + 16.0f);
  for (int i = 0; i < n; i++) {
    float y = GS_LISTA_Y + 8.0f + ((float)(i / GS_MOD_COLS) - rola) * 242.0f;
    if (y < GS_LISTA_Y - 218.0f || y > NV_TELA_H) continue;
    gs_modalidade_cartao(2400 + ids[i], ids[i], (GfxRect){GV_MX + (float)(i % GS_MOD_COLS) * (cw + 24.0f), y, cw, 218.0f},
                         config ? i18n(esportes_habilitado(ids[i]) ? "Ligado" : "Desligado") : gs_hub_sport_ligas(ids[i]));
  }
  gfx_recorte_voltar(clip);
}

static void gv_sports_screen_base(void) {
  if (!strcmp(screen, "esportes-evento")) { gs_event_draw(); return; }
  if (!gv_overlay()) gs_prepare();
  if (!strcmp(screen, "esportes-ajustes")) { gs_ajustes_draw(); return; }
  if (!strcmp(screen, "esportes-onde-assistir")) { gs_watch_sheet_draw(); return; }
  if (!strcmp(screen, "esportes-ligas")) { gs_hub(); return; }
  if (!strcmp(screen, "esportes-liga")) { gs_comp_draw(); return; }

  const char *title = i18n("Esportes"), *sub = "";
  for (int i = 0; i < 6; i++) if (!strcmp(screen, gs_pages[i])) title = i18n(gs_sections[i]);
  if (!strcmp(screen, "esportes-catalogo")) { title = i18n("Ligas"); sub = gs_sport >= 0 ? i18n(esportes_modalidade(gs_sport)->nome) : i18n("Todos"); }
  if (!strcmp(screen, "esportes-visibilidade")) title = i18n("Ligas visíveis");
  if (!strcmp(screen, "esportes-modalidades-config")) title = i18n("Esportes neste perfil");
  if (!strcmp(screen, "esportes-canais")) title = i18n("Canais ao vivo");
  if (!strcmp(screen, "esportes-times")) { const EspLiga *l = esportes_catalogo_liga(gs_league); title = i18n("Escolher times"); sub = l ? l->nome : ""; }
  int favoritos = !strcmp(screen, "esportes-favoritos");
  gs_lista_cabecalho(title, sub, favoritos);

  if (!strcmp(screen, "esportes-artigo")) {
    const EspNoticia *a = esportes_noticia(gs_article);
    if (!a) return;
    gd_tx(GD_CAP, a->origem[0] ? a->origem : "ESPN", NV_C_GLASS_MUT, GV_MX, 232.0f, GV_MW);
    float h = txt_bloco_bruto(TXT_VOD_40B, a->titulo, GFX_TOK_BYTES(NV_C_GLASS_FG), GV_MX, 268.0f, 1200.0f, 48.0f, 1, 4);
    txt_bloco_bruto(GD_BODYL, a->resumo, GFX_TOK_BYTES(NV_C_GLASS_FG_88), GV_MX, 268.0f + h + 24.0f, 1200.0f, 34.0f, 1, 12);
    return;
  }
  if (!strcmp(screen, "esportes-modalidades") || !strcmp(screen, "esportes-modalidades-config")) { gs_lista_modalidades(); return; }

  int n = 0, base = gs_lista_base(&n), spoiler = gs_sem_spoiler();
  gs_pager((n + GS_LISTA_COLS - 1) / GS_LISTA_COLS, GS_LISTA_LIN);
  if (!n) {
    if (favoritos && !esportes_favoritos_carregando() && !esportes_favoritos_erro()) {
      int times = esportes_favoritos_times() > 0;
      gs_empty_draw(GS_LISTA_Y, 0, times ? "Nenhum jogo ao vivo ou próximo" : "Escolha seus times favoritos",
                    times ? "Escolha seus times favoritos" : NULL, 0, NULL, "aj_star");
    } else gs_empty();
    return;
  }
  float rola = gs_lista_rola();
  int first = (int)floorf(fmaxf(0, rola)) * GS_LISTA_COLS;
  GfxRecorteAnt clip = gfx_recorte_dentro(GV_MX - 24.0f, GS_LISTA_Y - 8.0f, GV_MW + 48.0f, GS_LISTA_H * GS_LISTA_LIN + 16.0f);
  for (int i = first; i < n && i < first + GS_LISTA_VIS + GS_LISTA_COLS; i++) {
    int j = i - gs_page * GS_LISTA_COLS, id = base + j, reg = gv_reg;
    GfxRect c = gs_lista_rect(i, rola);
    if (j < 0 || j >= GS_LISTA_VIS) { gv_reg = 0; id = -9; }   /* linha que so aparece na rolagem */
    gs_chave = 0x4000000 + base * 4096 + i;
    if (base == 2200) {
      const EspEvento *e = &gs_games[i];
      gs_agenda_linha(e, id, c.x, c.y, c.w, spoiler, gs_hold);
      if (esportes_segue_evento(e)) gd_icone(esportes_segue_jogo(e) ? "pl_bell" : "aj_star", c.x + c.w - 44.0f, c.y + 52.0f, 24.0f, gd_mistura(NV_C_GLASS_FG_88, GD_PAPEL_TINTA, gv_ff_tinta(gs_ff(id))));
    } else if (base == 2700) {
      const char *cid = NULL, *nome = NULL, *grupo = NULL;
      gs_live(i, &cid, &nome, &grupo);
      if (nome) { char b[160]; gs_lista_linha(id, NULL, 0, "aj_tv", guia_nome_tela(nome, b, sizeof b), grupo, NULL, NULL, c); }
    } else if (base == 2800) {
      const EspParticipante *t = esportes_time(gs_team_ids[i]);
      EspEvento e = gs_team_event(gs_team_ids[i]);
      gs_lista_linha(id, t->logo, gs_sport, "aj_star", t->nome, NULL, NULL, esportes_segue_time(&e, 0) ? "aj_check" : "aj_plus", c);
    } else if (base == 2500) {
      int k = gs_indices[i], m = esportes_catalogo_modalidade(k);
      const EspLiga *l = esportes_catalogo_liga(k);
      int config = !strcmp(screen, "esportes-visibilidade");
      /* Emblema sobre papel, como em E-02 e no topo da competicao: a marca escura da
       * Premier League sumia no fundo. */
      gs_lista_linha(id, NULL, 0, l->logo[0] ? NULL : "aj_trophy", l->nome, i18n(esportes_modalidade(m)->nome),
                     config ? i18n(esportes_liga_habilitada(m, l->id) ? "Ligado" : "Desligado") : NULL, config ? NULL : "aj_chevron-right", c);
      if (l->logo[0]) gs_marca_papel(l->logo, (GfxRect){c.x, c.y + 40.0f, 48.0f, 48.0f}, (float)NV_R_COMPACT, 6.0f, NV_C_QR_PAPER);
    } else {
      const EspNoticia *a = esportes_noticia(i);
      gs_lista_linha(id, NULL, 0, "aj_scroll-text", a->titulo, a->origem[0] ? a->origem : "ESPN", NULL, "aj_chevron-right", c);
    }
    gv_reg = reg;
  }
  gs_chave = 0;
  gfx_recorte_voltar(clip);
  if (base == 2200 && esportes_erro()) {
    gd_icone("aj_wifi-off", GV_MX, 1000.0f, 22.0f, NV_C_GLASS_FG_66);
    gd_tx(GD_CAP, i18n("Não foi possível atualizar os eventos"), NV_C_GLASS_FG_66, GV_MX + 34.0f, 1002.0f, GV_MW - 34.0f);
  }
}

static void gv_sports_screen(void) {
  int regSaved = gv_reg;
  int sf = sem_foco;
  if (gs_picker_open && !gv_overlay()) { gv_reg = 0; sem_foco = 1; }   /* focus aponta para dentro da folha */
  gv_sports_screen_base();
  gv_reg = regSaved; sem_foco = sf;
  if ((gs_picker_open || gs_picker_ilha.ativa) && !gv_overlay()) gs_picker_draw();
}

/* Troca o canal do jogo mantendo a previa: a preferencia so e gravada quando o
 * player confirma. `fechar` volta da folha C-08 ao confirmar. */
static int gs_watch_escolher(int idx, int fechar) {
  char playing[128] = "";
  if (idx < 0 || idx >= gs_watch_n) return 1;
  if (gs_watch_player_confirmed(playing, sizeof playing) && gs_watch_id_match(playing, gs_watch[idx].id)) {
    snprintf(gs_watch_active_id, sizeof gs_watch_active_id, "%s", gs_watch[idx].id);
    espcasar_preferir_canal(&gs_selected, -1, gs_watch[idx].id, gs_watch[idx].name);
    gs_watch_clear_pending();
    if (fechar) gs_back();
    return 1;
  }
  if (guia_pedir_canal_id(gs_watch[idx].id)) {
    snprintf(gs_watch_pending_id, sizeof gs_watch_pending_id, "%s", gs_watch[idx].id);
    snprintf(gs_watch_pending_name, sizeof gs_watch_pending_name, "%s", gs_watch[idx].name);
    gs_watch_pending_close = fechar;
    gs_watch_pending_stale_fail = video_falhou() ? 1 : 0;
    snprintf(gs_watch_pending_stale_id, sizeof gs_watch_pending_stale_id, "%s", player_id_canal() ? player_id_canal() : "");
    gs_watch_keep_after_fail = 0;
    gs_watch_sync_active();
  } else {
    gs_watch_clear_pending();
    glem_aviso_curto(i18n("Não foi possível salvar"));
    if (fechar) gs_watch_restore_focus_active();
  }
  return 1;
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
    else if (focus == 2080 && gs_watch_n > 0) guia_pedir_canal_id(gs_watch[0].id);
    else if (focus >= GS_MC_CANAL && focus < GS_MC_CANAL + 3 && focus - GS_MC_CANAL < gs_watch_n)
      gs_watch_escolher(focus - GS_MC_CANAL, 0);
    else if (focus == 2088) gs_remind();
    else if (focus == 2089 && gs_follow_action && gs_selected.estado <= 1) gs_follow_action(&gs_selected);
    return 1;
  }

  if (focus >= 2700 && focus < 2700 + GS_LISTA_VIS) {
    const char *id = NULL;
    gs_live(gs_page * GS_LISTA_COLS + focus - 2700, &id, NULL, NULL);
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
      return gs_watch_escolher(focus - 2040, 1);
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
  if (focus >= 2500 && focus < 2500 + GS_LISTA_VIS) {
    int pos = gs_page * GS_LISTA_COLS + focus - 2500;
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
  if (focus >= 2800 && focus < 2800 + GS_LISTA_VIS && !strcmp(screen, "esportes-times")) {
    gs_team_collect();
    int at = gs_page * GS_LISTA_COLS + focus - 2800;
    if (at < gs_team_n) {
      EspEvento e = gs_team_event(gs_team_ids[at]);
      if (!esportes_seguir_time(&e, 0, !esportes_segue_time(&e, 0))) glem_aviso_curto(i18n("Não foi possível salvar"));
    }
    return 1;
  }
  if (focus >= 2600 && focus < 2600 + GS_LISTA_VIS) { gs_article = gs_page * GS_LISTA_COLS + focus - 2600; gs_open("esportes-artigo"); return 1; }
  if (focus >= 2200 && focus < 2200 + GS_LISTA_VIS) {
    int i = gs_page * GS_LISTA_COLS + focus - 2200;
    if (i < gs_n) gs_event_open(&gs_games[i]);
    return 1;
  }
  return 1;
}
