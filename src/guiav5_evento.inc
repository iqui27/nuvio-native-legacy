#include "horafmt.h"
#include "esportes_canal.h"
#include "esportes_casar.h"
#if defined(__has_include) && __has_include("dvr.h")
#include "dvr.h"
#endif
#define ESPEVENTO_IMPLEMENTED 1

#ifdef __APPLE__
#define GS_OPCIONAL __attribute__((weak_import))
#else
#define GS_OPCIONAL __attribute__((weak))
#endif

extern int ajustes_esportes_sem_spoiler(void) GS_OPCIONAL;
extern void ajustes_definir_esportes_sem_spoiler(int v) GS_OPCIONAL;
extern int ajustes_esportes_autosintonia(void) GS_OPCIONAL;
extern void ajustes_definir_esportes_autosintonia(int v) GS_OPCIONAL;

#if !defined(NV_DVR_H) && (!defined(__has_include) || !__has_include("dvr.h"))
extern int dvr_suportado(char *motivo, size_t n) GS_OPCIONAL;
extern int dvr_agendar(const char *canalId, const char *canalNome, const char *titulo,
                       time_t ini, time_t fim, int manterN) GS_OPCIONAL;
extern int dvr_cancelar(const char *canalId, time_t ini) GS_OPCIONAL;
extern int dvr_agendado(const char *canalId, time_t ini) GS_OPCIONAL;
#endif

static int gs_spoiler_local;
static int gs_sem_spoiler(void) {
  return ajustes_esportes_sem_spoiler ? ajustes_esportes_sem_spoiler() : gs_spoiler_local;
}
static void gs_definir_sem_spoiler(int v) {
  int val = v ? 1 : 0;
  gs_spoiler_local = val;
  if (ajustes_definir_esportes_sem_spoiler) ajustes_definir_esportes_sem_spoiler(val);
}

/* Event details share guide navigation, playback and profile reminders.
 * espseguir owns following; it may register these two callbacks on startup. */
static void (*gs_follow_action)(const EspEvento *);
static int (*gs_follow_state)(const EspEvento *);
void g5ui_sports_follow(void (*action)(const EspEvento *), int (*state)(const EspEvento *)) {
  gs_follow_action = action;
  gs_follow_state = state;
}

typedef struct {
  char id[128], name[200], base[512], logo[512];
  int confirmed, score;
} GSWatch;
static GSWatch gs_watch[8];
static int gs_watch_n, gs_watch_cursor;
static unsigned gs_watch_revision, gs_watch_epg, gs_event_revision;
static char gs_kickoff[100], gs_venue[300], gs_reminder_id[128];

/* Match morph & tab state: 500 ms cubic-bezier(.2,.8,.2,1), 160 ms crossfade. */
static int gs_morph_target;
static float gs_morph_linear;
static int gs_contour_mode = 1; /* 0 = Lens, 1 = Saddle (default), 2 = Canopy */
static float gs_wing_top = 0.0f, gs_wing_bot = 1.0f;
static int gs_tab, gs_tab_prev = -1;
static float gs_tab_t = 1.0f;
static float gs_film_drift;

static float gs_cubic_bezier(float x, float x1, float y1, float x2, float y2) {
  if (x <= 0.0f) return 0.0f;
  if (x >= 1.0f) return 1.0f;
  float ax = 3.0f * x1 - 3.0f * x2 + 1.0f;
  float bx = 3.0f * x2 - 6.0f * x1;
  float cx = 3.0f * x1;
  float ay = 3.0f * y1 - 3.0f * y2 + 1.0f;
  float by = 3.0f * y2 - 6.0f * y1;
  float cy = 3.0f * y1;
  float t = x;
  for (int i = 0; i < 8; i++) {
    float cur = ((ax * t + bx) * t + cx) * t - x;
    float deriv = (3.0f * ax * t + 2.0f * bx) * t + cx;
    if (fabsf(cur) < 1e-5f || fabsf(deriv) < 1e-6f) break;
    t -= cur / deriv;
    if (t < 0.0f) t = 0.0f;
    if (t > 1.0f) t = 1.0f;
  }
  return ((ay * t + by) * t + cy) * t;
}

static float gs_morph_ease(float linear_t) {
  return gs_cubic_bezier(linear_t, 0.2f, 0.8f, 0.2f, 1.0f);
}

static float gs_morph_val(void) {
  if (ajustes_animacoes_reduzidas()) return (float)gs_morph_target;
  return gs_morph_ease(gs_morph_linear);
}

/* Video rect in #match-local space: (672,24,1152,648) -> (864,78,960,540).
 * Keeps right edge x=1824, vertical center y=348, and 16:9 ratio throughout. */
static GfxRect gs_match_video_rect_local(float t) {
  if (t < 0.0f) t = 0.0f;
  if (t > 1.0f) t = 1.0f;
  return (GfxRect){
    672.0f + 192.0f * t,
    24.0f + 54.0f * t,
    1152.0f - 192.0f * t,
    648.0f - 108.0f * t
  };
}

static void gs_morph_avancar(float dt) {
  if (dt < 0.0f) dt = 0.0f;
  float target = (float)gs_morph_target;
  float wantTop = (gs_contour_mode == 2) ? 1.0f : 0.0f;
  float wantBot = (gs_contour_mode == 1) ? 1.0f : 0.0f;
  if (ajustes_animacoes_reduzidas()) {
    gs_morph_linear = target;
    gs_wing_top = wantTop;
    gs_wing_bot = wantBot;
    gs_tab_t = 1.0f;
    gs_tab_prev = -1;
    return;
  }
  if (dt > 0.0f) {
    float step = dt / 0.500f;
    if (gs_morph_linear < target) {
      gs_morph_linear = fminf(target, gs_morph_linear + step);
    } else if (gs_morph_linear > target) {
      gs_morph_linear = fmaxf(target, gs_morph_linear - step);
    }
    gs_wing_top += (wantTop - gs_wing_top) * (1.0f - expf(-12.0f * dt));
    gs_wing_bot += (wantBot - gs_wing_bot) * (1.0f - expf(-12.0f * dt));
    if (gs_tab_t < 1.0f) {
      gs_tab_t = fminf(1.0f, gs_tab_t + dt / 0.160f);
      if (gs_tab_t >= 1.0f) gs_tab_prev = -1;
    }
    gs_film_drift += dt;
  }
}

static void gs_tab_definir(int tab) {
  if (tab < 0 || tab > 3 || tab == gs_tab) return;
  if (ajustes_animacoes_reduzidas()) {
    gs_tab_prev = -1;
    gs_tab = tab;
    gs_tab_t = 1.0f;
    return;
  }
  gs_tab_prev = gs_tab;
  gs_tab = tab;
  gs_tab_t = 0.0f;
}

static void gs_contour_definir(int mode) {
  if (mode < 0 || mode > 2) return;
  gs_contour_mode = mode;
  if (ajustes_animacoes_reduzidas()) {
    gs_wing_top = (mode == 2) ? 1.0f : 0.0f;
    gs_wing_bot = (mode == 1) ? 1.0f : 0.0f;
  }
}

static void gs_watch_add(const char *id, const char *name, const char *base, const char *logo, int confirmed) {
  for (int j = 0; j < gs_watch_n; j++) {
    if (!strcmp(gs_watch[j].id, id)) {
      gs_watch[j].confirmed |= confirmed;
      return;
    }
  }
  /* Matched order (esportes_canal.h): normalized channel preference boosts score. */
  char prefNorm[128] = "";
  espcasar_canal_preferido(&gs_selected, prefNorm, sizeof prefNorm, NULL, 0, NULL, 0);
  int score = espcasar_ligado()
    ? (prefNorm[0] ? esportes_canal_nota_pref(&gs_selected, name, confirmed, prefNorm)
                   : esportes_canal_nota(&gs_selected, name, confirmed))
    : 0;
  int at = gs_watch_n;
  if (score) {
    for (at = 0; at < gs_watch_n && gs_watch[at].score >= score; at++) {}
    if (at >= 8) return;
    if (gs_watch_n >= 8) gs_watch_n = 7;
    memmove(gs_watch + at + 1, gs_watch + at, (size_t)(gs_watch_n - at) * sizeof *gs_watch);
    if (focus >= 2080 + at && focus < 2080 + gs_watch_n) focus++;
  } else if (gs_watch_n >= 8) return;
  gs_watch_n++;
  GSWatch *c = &gs_watch[at];
  memset(c, 0, sizeof *c);
  c->score = score;
  snprintf(c->id, sizeof c->id, "%s", id);
  snprintf(c->name, sizeof c->name, "%s", name);
  snprintf(c->base, sizeof c->base, "%s", base);
  c->confirmed = confirmed;
  snprintf(c->logo, sizeof c->logo, "%s", logo ? logo : "");
}

static void gs_watch_step(void) {
  if (gs_event_revision != esportes_revisao()) {
    gs_event_revision = esportes_revisao();
    for (int i = 0; i < esportes_eventos_n(); i++) {
      const EspEvento *e = esportes_evento(i);
      if (!strcmp(e->id, gs_selected.id) && !strcmp(e->ligaId, gs_selected.ligaId) &&
          !strcmp(e->modalidade, gs_selected.modalidade)) {
        gs_selected = *e;
        break;
      }
    }
  }
  if (gs_watch_revision != guia_busca_revisao() || gs_watch_epg != epg_revisao()) {
    gs_watch_n = gs_watch_cursor = 0;
    gs_watch_revision = guia_busca_revisao();
    gs_watch_epg = epg_revisao();
  }
  char prefNorm[128] = "";
  espcasar_canal_preferido(&gs_selected, prefNorm, sizeof prefNorm, NULL, 0, NULL, 0);
  Uint32 start = SDL_GetTicks();
  for (int batch = 0; batch < 8 && SDL_GetTicks() - start < 2; batch++) {
    const char *id, *name, *group, *base, *logo;
    if (!guia_canal_regra_campos(gs_watch_cursor, NULL, NULL, NULL, NULL, NULL)) break;
    int i = gs_watch_cursor++;
    if (!guia_canal_campos(i, &id, &name, &logo, &group, &base) ||
        !guia_busca_elegivel(i) || !g5ui_channel_allowed(id, name, group, base)) continue;
    int confirmed = 0;
    EpgProg programs[16];
    time_t end = gs_selected.fim > gs_selected.inicio ? gs_selected.fim : gs_selected.inicio + 6 * 3600;
    int n = guia_busca_programas(i, gs_selected.inicio - 3 * 3600, end, 0, programs, 16);
    for (int p = 0; p < n; p++) {
      if (esportes_corresponde(&gs_selected, programs[p].titulo, programs[p].ini, programs[p].fim))
        confirmed = 1;
    }
    if (confirmed || esportes_emissora(&gs_selected, name) ||
        (prefNorm[0] && esportes_canal_mesmo(name, prefNorm))) {
      gs_watch_add(id, name, base, logo, confirmed);
    }
  }
}

static void gs_event_open_mode(const EspEvento *e, int open_details, int tab) {
  gs_selected = *e;
  gs_event_revision = esportes_revisao();
  gs_watch_n = gs_watch_cursor = 0;
  gs_watch_revision = guia_busca_revisao();
  gs_watch_epg = epg_revisao();
  struct tm tm;
  gs_kickoff[0] = 0;
  if (localtime_r(&e->inicio, &tm)) {
    char date[64], hour[24];
    strftime(date, sizeof date, ajustes_idioma() == IDIOMA_EN ? "%m/%d/%Y" : "%d/%m/%Y", &tm);
    hora_tela(hour, sizeof hour, &tm);
    snprintf(gs_kickoff, sizeof gs_kickoff, "%s · %s", date, hour);
  }
  snprintf(gs_venue, sizeof gs_venue, "%s%s%s", e->local,
           e->cidade[0] && e->local[0] ? " · " : "", e->cidade);
  snprintf(gs_reminder_id, sizeof gs_reminder_id, "sport:%.16s:%.24s:%.40s",
           e->modalidade, e->ligaId, e->id);
  gs_morph_target = open_details ? 1 : 0;
  gs_morph_linear = (open_details && ajustes_animacoes_reduzidas()) ? 1.0f : 0.0f;
  gs_wing_top = (gs_contour_mode == 2) ? 1.0f : 0.0f;
  gs_wing_bot = (gs_contour_mode == 1) ? 1.0f : 0.0f;
  gs_tab = (tab >= 0 && tab <= 3) ? tab : 0;
  gs_tab_prev = -1;
  gs_tab_t = 1.0f;
  guia_carregar();
  epg_iniciar();
  gs_watch_step();
  int sp = gs_sport_id(e->modalidade);
  if (sp >= 0 && e->ligaId[0]) {
    EspLiga tmp = {0};
    snprintf(tmp.id, sizeof tmp.id, "%s", e->ligaId);
    snprintf(tmp.nome, sizeof tmp.nome, "%s", e->liga);
    esportes_pedir_classificacao(sp, &tmp);
    esportes_pedir_estatisticas(sp, &tmp, e->id);
  }
  gs_open("esportes-evento");
  focus = open_details ? 2090 + gs_tab
        : (e->estado == 0 && e->inicio > time(NULL)) ? 2088
        : gs_watch_n ? 2080
        : (e->estado <= 1 && gs_follow_action) ? 2089
        : 2094;
}

static void gs_event_open(const EspEvento *e) {
  gs_event_open_mode(e, 0, 0);
}

static const char *gs_reminder_key(void) { return gs_reminder_id; }

static int gs_event_reminder_idx(const EspEvento *e) {
  int idx = lembrete_achar(gs_reminder_key(), e->inicio, e->nome);
  if (idx >= 0) return idx;
  char pref[220];
  snprintf(pref, sizeof pref, "sports|%s|%s|%s|", e->modalidade, e->ligaId, e->id);
  size_t np = strlen(pref);
  for (int i = 0; i < lembrete_n(); i++) {
    if (!strncmp(lembrete_item(i)->base, pref, np)) return i;
  }
  return -1;
}

static void gs_remind(void) {
  if (gs_selected.estado != 0 || gs_selected.inicio <= time(NULL)) return;
  if (lembrete_perfil() != perfis_ativo()) lembrete_carregar(perfis_ativo());
  int idx = gs_event_reminder_idx(&gs_selected), r;
  if (idx >= 0 && strcmp(lembrete_item(idx)->canal, gs_reminder_key())) {
    const Lembrete *l = lembrete_item(idx);
    char cid[80], tit[120];
    snprintf(cid, sizeof cid, "%s", l->canal);
    snprintf(tit, sizeof tit, "%s", l->titulo);
    r = lembrete_alternar(cid, "", tit, "", l->ini, l->fim);
  } else {
    r = lembrete_alternar(gs_reminder_key(), gs_selected.liga, gs_selected.nome, "",
                          gs_selected.inicio,
                          gs_selected.fim > gs_selected.inicio ? gs_selected.fim : gs_selected.inicio + 7200);
  }
  glem_aviso_curto(i18n(r < 0 ? "Não foi possível salvar"
                              : r ? "Lembrete marcado  ·  OK cancela" : "Lembrete cancelado"));
}

static int gs_dvr_canal(char *id, size_t nId, char *nome, size_t nNome) {
  if (espcasar_resolver_canal_preferido(&gs_selected, id, nId, nome, nNome, NULL, 0)) return 1;
  if (gs_watch_n > 0) {
    snprintf(id, nId, "%s", gs_watch[0].id);
    snprintf(nome, nNome, "%s", gs_watch[0].name);
    return 1;
  }
  if (id && nId) id[0] = 0;
  if (nome && nNome) nome[0] = 0;
  return 0;
}

static int gs_dvr_tem_api(void) {
#if defined(NV_DVR_H) || (defined(__has_include) && __has_include("dvr.h"))
  return 1;
#else
  return dvr_suportado != NULL && dvr_agendar != NULL;
#endif
}

static int gs_dvr_esta_agendado(const char *cid, time_t ini) {
#if defined(NV_DVR_H) || (defined(__has_include) && __has_include("dvr.h"))
  return cid && cid[0] ? dvr_agendado(cid, ini) : 0;
#else
  return (dvr_agendado && cid && cid[0]) ? dvr_agendado(cid, ini) : 0;
#endif
}

static void gs_dvr_alternar(void) {
  char cid[128], cnome[160], motivo[120] = "";
  if (!gs_dvr_tem_api()) {
    glem_aviso_curto(i18n("Gravação indisponível"));
    return;
  }
  if (!dvr_suportado(motivo, sizeof motivo)) {
    glem_aviso_curto(motivo[0] ? motivo : i18n("Gravação indisponível"));
    return;
  }
  if (!gs_dvr_canal(cid, sizeof cid, cnome, sizeof cnome)) {
    glem_aviso_curto(i18n("Escolha um canal em Onde assistir"));
    return;
  }
  if (gs_dvr_esta_agendado(cid, gs_selected.inicio)) {
    int ok = dvr_cancelar ? dvr_cancelar(cid, gs_selected.inicio) : 0;
    glem_aviso_curto(i18n(ok ? "Gravação cancelada" : "Não foi possível salvar"));
  } else {
    time_t fim = gs_selected.fim > gs_selected.inicio ? gs_selected.fim : gs_selected.inicio + 7200;
    int ok = dvr_agendar(cid, cnome, gs_selected.nome, gs_selected.inicio, fim, 0);
    glem_aviso_curto(i18n(ok ? "Gravação agendada" : "Não foi possível salvar"));
  }
}

static void gs_team(const EspParticipante *p, int sport, float x, float y, float size) {
  GLuint texture = p->logo[0] ? tex_obter_larg(p->logo, size) : 0;
  if (texture) {
    esportesui_logo(p->logo, sport, (GfxRect){x, y, size, size});
    return;
  }
  char mark[20] = "";
  if (p->sigla[0]) snprintf(mark, sizeof mark, "%.19s", p->sigla);
  else {
    const unsigned char *s = (const unsigned char *)p->nome;
    int n = 0, letters = 0;
    while (*s && letters++ < 3) {
      int len = (*s & 0xf8) == 0xf0 ? 4 : (*s & 0xf0) == 0xe0 ? 3 : (*s & 0xe0) == 0xc0 ? 2 : 1;
      for (int j = 0; j < len && *s; j++) mark[n++] = (char)*s++;
      while (*s && *s != ' ') s++;
      while (*s == ' ') s++;
    }
  }
  gfx_cor((GfxRect){x, y, size, size}, .5f, .16f, .17f, .20f, 1);
  TxtLinha l = txt_linha_bruta(TXT_ILHA_NOME, mark, 243, 242, 239, 255);
  txt_desenhar(l, x + (size - l.w) * .5f, y + (size - l.h) * .5f);
}

static void gs_parse_hex_rgb(const char *hex, float fr, float fg, float fb,
                             float *r, float *g, float *b) {
  if (hex && hex[0] == '#') hex++;
  if (hex && strlen(hex) >= 6) {
    unsigned rv = 0, gv = 0, bv = 0;
    if (sscanf(hex, "%2x%2x%2x", &rv, &gv, &bv) == 3) {
      *r = (float)rv / 255.0f;
      *g = (float)gv / 255.0f;
      *b = (float)bv / 255.0f;
      return;
    }
  }
  *r = fr; *g = fg; *b = fb;
}

static void gs_glass_band(GfxRect clip, GfxRect card, float a) {
  GfxRecorteAnt ant = gfx_recorte_dentro(clip.x, clip.y, clip.w, clip.h);
  plrui_cartao(card, 40.0f, a);
  gfx_recorte_voltar(ant);
}

/* Sheet button over frosted glass: uses translucent tint via gv_fundo_ctrl
 * instead of plrui_botao_repouso so inner buttons never trigger vidroCruza. */
static void gs_sheet_btn(int id, const char *text, const char *icon, float x, float y, float w, int lit) {
  float h = 50.0f, cr, cg, cb;
  GfxRect r = {x, y, w, h};
  int foc = gv_btn_foc(id);
  gv_fundo_ctrl(r, foc, lit);
  gv_tinta(foc, lit, &cr, &cg, &cb);
  if (icon && *icon) gfx_icone((GfxRect){x + 16.0f, y + (h - 24.0f) * 0.5f, 24.0f, 24.0f}, icon, cr, cg, cb, 1.0f);
  TxtLinha l = txt_linha_corta_bruta(TXT_ILHA_CORPO, text, (int)(cr * 255), (int)(cg * 255), (int)(cb * 255), 255, w - (icon ? 64.0f : 36.0f));
  txt_desenhar(l, icon ? x + 50.0f : x + (w - (float)l.w) * 0.5f, y + (h - (float)l.h) * 0.5f);
  ponteiro_alvo(x, y, w, h, point_focus, point_activate, id, 0);
  gv_registra(id, x, y, w, h);
}

static void gs_event_draw_contour(float mx, float my, float sx, float t) {
  float topY = anim_mistura(108.0f, 12.0f, t);
  float botY = anim_mistura(612.0f, 708.0f, t);
  float bodyW = anim_mistura(848.0f, 1064.0f, t);
  float wingTopW = anim_mistura(bodyW, 1824.0f, t * gs_wing_top);
  float wingBotW = anim_mistura(bodyW, 1824.0f, t * gs_wing_bot);
  float splitTop = topY + 136.0f;
  float splitBot = botY - 116.0f;
  int hasTop = wingTopW > bodyW + 4.0f;
  int hasBot = wingBotW > bodyW + 4.0f;

  gfx_vidro_camada = 1;
  if (!hasTop && !hasBot) {
    plrui_cartao((GfxRect){mx, my + topY, bodyW * sx, botY - topY}, 40.0f, 1.0f);
  } else if (hasTop && !hasBot) {
    gs_glass_band((GfxRect){mx - 24.0f, my + topY - 24.0f, wingTopW * sx + 48.0f, splitTop - topY + 24.0f},
                  (GfxRect){mx, my + topY, wingTopW * sx, fmaxf(272.0f, botY - topY)}, 1.0f);
    gs_glass_band((GfxRect){mx - 24.0f, my + splitTop, bodyW * sx + 48.0f, botY - splitTop + 40.0f},
                  (GfxRect){mx, my + topY, bodyW * sx, botY - topY}, 1.0f);
  } else if (hasBot && !hasTop) {
    gs_glass_band((GfxRect){mx - 24.0f, my + topY - 24.0f, bodyW * sx + 48.0f, splitBot - topY + 24.0f},
                  (GfxRect){mx, my + topY, bodyW * sx, botY - topY}, 1.0f);
    gs_glass_band((GfxRect){mx - 24.0f, my + splitBot, wingBotW * sx + 48.0f, botY - splitBot + 40.0f},
                  (GfxRect){mx, my + botY - 232.0f, wingBotW * sx, 232.0f}, 1.0f);
  } else {
    gs_glass_band((GfxRect){mx - 24.0f, my + topY - 24.0f, wingTopW * sx + 48.0f, splitTop - topY + 24.0f},
                  (GfxRect){mx, my + topY, wingTopW * sx, 272.0f}, 1.0f);
    gs_glass_band((GfxRect){mx - 24.0f, my + splitTop, bodyW * sx + 48.0f, splitBot - splitTop},
                  (GfxRect){mx, my + topY, bodyW * sx, botY - topY}, 1.0f);
    gs_glass_band((GfxRect){mx - 24.0f, my + splitBot, wingBotW * sx + 48.0f, botY - splitBot + 40.0f},
                  (GfxRect){mx, my + botY - 232.0f, wingBotW * sx, 232.0f}, 1.0f);
  }
  gfx_vidro_camada = 0;
}

static void gs_event_draw_pane(int tab, const EspEvento *e, int sport, float x, float y,
                               float w, float h, float alpha, int spoiler) {
  if (alpha <= 0.01f) return;
  float og = gfx_opacidade_grupo;
  gfx_opacidade_grupo = og * alpha;
  GfxRecorteAnt ant = gfx_recorte_dentro(x, y, w, h);

  if (tab == 0) {
    /* Resumo */
    char sub[320] = "";
    if (e->estado != 0 && spoiler) {
      snprintf(sub, sizeof sub, "%s · %s", i18n("Placar oculto (Sem spoilers)"),
               gs_kickoff[0] ? gs_kickoff : "");
    } else {
      snprintf(sub, sizeof sub, "%s%s%s", gs_kickoff,
               gs_venue[0] && gs_kickoff[0] ? " · " : "", gs_venue);
    }
    gv_label(TXT_ILHA_NOME, e->nome, x, y + 6.0f, w, 0);
    gv_label(TXT_ILHA_SUB, sub, x, y + 46.0f, w, 1);
    char em[260] = "";
    for (int i = 0; i < e->nEmissoras; i++) {
      size_t n = strlen(em);
      snprintf(em + n, sizeof em - n, "%s%s", i ? " · " : "", e->emissoras[i]);
    }
    if (em[0]) gv_label(TXT_ILHA_SUB, em, x, y + 86.0f, w, 1);
    if (e->detalhe[0]) gv_label(TXT_ILHA_SUB, e->detalhe, x, y + 124.0f, w, 1);
  } else if (tab == 1) {
    /* Estatisticas */
    int ns = esportes_estatisticas_n();
    if (ns > 0) {
      for (int i = 0; i < ns && i < 4; i++) {
        const EspEstatistica *st = esportes_estatistica_item(i);
        float ry = y + (float)i * 48.0f;
        const char *va = spoiler && e->estado != 0 ? "–" : st->casa;
        const char *vb = spoiler && e->estado != 0 ? "–" : st->fora;
        gfx_cor((GfxRect){x, ry + 42.0f, w, 1.0f}, 0.0f, 1, 1, 1, 0.12f);
        gv_label(TXT_ILHA_NOME, va, x + 8.0f, ry + 8.0f, 120.0f, 0);
        TxtLinha lb = txt_linha_corta_bruta(TXT_ILHA_SUB, st->rotulo, 187, 182, 196, 255, w - 260.0f);
        txt_desenhar(lb, x + (w - (float)lb.w) * 0.5f, ry + 11.0f);
        TxtLinha rb = txt_linha_corta_bruta(TXT_ILHA_NOME, vb, 245, 243, 246, 255, 120.0f);
        txt_desenhar(rb, x + w - 8.0f - (float)rb.w, ry + 8.0f);
      }
    } else {
      const char *rot[3] = {
        i18n(e->estado == 0 ? "Aguardando início" : "Placar"),
        i18n("Emissora"),
        i18n("Horário local")
      };
      const char *lval[3] = {
        (e->nParticipantes > 0 && e->participantes[0].pontos[0] && !(spoiler && e->estado != 0))
          ? e->participantes[0].pontos : "–",
        e->nEmissoras > 0 ? e->emissoras[0] : "–",
        gs_kickoff[0] ? gs_kickoff : "–"
      };
      const char *rval[3] = {
        (e->nParticipantes > 1 && e->participantes[1].pontos[0] && !(spoiler && e->estado != 0))
          ? e->participantes[1].pontos : "–",
        e->nParticipantes > 1 ? e->participantes[1].sigla : "–",
        e->detalhe[0] ? e->detalhe : "–"
      };
      for (int i = 0; i < 3; i++) {
        float ry = y + (float)i * 56.0f;
        gfx_cor((GfxRect){x, ry + 48.0f, w, 1.0f}, 0.0f, 1, 1, 1, 0.12f);
        gv_label(TXT_ILHA_NOME, lval[i], x + 8.0f, ry + 10.0f, 180.0f, 0);
        TxtLinha lb = txt_linha_corta_bruta(TXT_ILHA_SUB, rot[i], 187, 182, 196, 255, w - 340.0f);
        txt_desenhar(lb, x + (w - (float)lb.w) * 0.5f, ry + 12.0f);
        TxtLinha rb = txt_linha_corta_bruta(TXT_ILHA_NOME, rval[i], 245, 243, 246, 255, 180.0f);
        txt_desenhar(rb, x + w - 8.0f - (float)rb.w, ry + 10.0f);
      }
    }
  } else if (tab == 2) {
    /* Classificacao com chips de cor do time (border-left 7px) */
    int nc = esportes_classificacao_n();
    gv_label(TXT_ILHA_SUB, i18n("Classificação"), x, y, w - 120.0f, 1);
    TxtLinha ptsHdr = txt_linha_bruta(TXT_ILHA_SUB, "PTS", 187, 182, 196, 255);
    txt_desenhar(ptsHdr, x + w - 20.0f - (float)ptsHdr.w, y);
    if (nc > 0) {
      int shown = 0;
      int start = 0;
      for (int i = 0; i < nc && e->nParticipantes > 0; i++) {
        const EspClassif *it = esportes_classificacao_item(i);
        if ((e->participantes[0].id[0] && !strcmp(it->id, e->participantes[0].id)) ||
            !strcmp(it->nome, e->participantes[0].nome)) {
          start = i > 1 ? i - 1 : 0;
          break;
        }
      }
      if (start + 3 > nc) start = nc > 3 ? nc - 3 : 0;
      for (int i = start; i < nc && shown < 3; i++, shown++) {
        const EspClassif *it = esportes_classificacao_item(i);
        float ry = y + 32.0f + (float)shown * 56.0f;
        float r, g, b;
        gs_parse_hex_rgb(it->cor, 0.314f, 0.478f, 0.863f, &r, &g, &b);
        gfx_cor((GfxRect){x, ry, w, 46.0f}, 8.0f / 46.0f, 1, 1, 1, 0.06f);
        gfx_cor((GfxRect){x, ry, 7.0f, 46.0f}, 0.0f, r, g, b, 1.0f);
        char rk[16], pts[24];
        snprintf(rk, sizeof rk, "%d", it->pos > 0 ? it->pos : i + 1);
        if (it->pontos > 0) snprintf(pts, sizeof pts, "%d", it->pontos);
        else snprintf(pts, sizeof pts, "%d-%d", it->vitorias, it->derrotas);
        gv_label(TXT_ILHA_NOME, rk, x + 20.0f, ry + 11.0f, 44.0f, 0);
        gv_label(TXT_ILHA_CORPO, it->nome, x + 64.0f, ry + 11.0f, w - 190.0f, 0);
        TxtLinha pt = txt_linha_bruta(TXT_ILHA_NOME, pts, 245, 243, 246, 255);
        txt_desenhar(pt, x + w - 20.0f - (float)pt.w, ry + 11.0f);
      }
    } else if (esportes_classificacao_carregando()) {
      gv_label(TXT_ILHA_SUB, i18n("Carregando…"), x, y + 48.0f, w, 1);
    } else {
      for (int p = 0; p < e->nParticipantes && p < 2; p++) {
        float ry = y + 34.0f + (float)p * 58.0f;
        float r, g, b;
        gs_parse_hex_rgb(e->participantes[p].cor, p ? 0.894f : 0.314f, p ? 0.322f : 0.478f,
                         p ? 0.388f : 0.863f, &r, &g, &b);
        gfx_cor((GfxRect){x, ry, w, 48.0f}, 8.0f / 48.0f, 1, 1, 1, 0.06f);
        gfx_cor((GfxRect){x, ry, 7.0f, 48.0f}, 0.0f, r, g, b, 1.0f);
        char rk[8];
        snprintf(rk, sizeof rk, "%d", p + 1);
        gv_label(TXT_ILHA_NOME, rk, x + 20.0f, ry + 12.0f, 44.0f, 0);
        gv_label(TXT_ILHA_CORPO, e->participantes[p].nome, x + 64.0f, ry + 12.0f, w - 180.0f, 0);
        esportesui_logo(e->participantes[p].logo, sport, (GfxRect){x + w - 58.0f, ry + 6.0f, 36.0f, 36.0f});
      }
    }
  } else {
    /* Transmissao */
    char cid[128], cnome[160], cbase[600];
    int temPref = espcasar_resolver_canal_preferido(e, cid, sizeof cid, cnome, sizeof cnome, cbase, sizeof cbase);
    const char *canalTitulo = temPref ? cnome : gs_watch_n ? gs_watch[0].name
                                      : e->nEmissoras ? e->emissoras[0] : i18n("Nenhum canal encontrado para este evento");
    const char *subDesc = temPref ? i18n("Canal vinculado · HD · Prévia sem som")
                                  : gs_watch_n ? (gs_watch[0].confirmed ? i18n("Confirmado na grade · Prévia sem som")
                                                                       : i18n("Emissora oficial · Prévia sem som"))
                                               : i18n("Abra Onde assistir para escolher ou vincular um canal.");
    gv_label(TXT_ILHA_NOME, canalTitulo, x, y + 10.0f, w, 0);
    gv_label(TXT_ILHA_SUB, subDesc, x, y + 50.0f, w, 1);
    if (gs_dvr_tem_api()) {
      char did[128], dnome[160];
      int hasCh = gs_dvr_canal(did, sizeof did, dnome, sizeof dnome);
      int scheduled = hasCh && gs_dvr_esta_agendado(did, e->inicio);
      if (alpha > 0.6f) {
        gs_sheet_btn(2096, i18n(scheduled ? "Gravação agendada" : "Gravar jogo"),
                     "aj_circle-dot", x, y + 102.0f, 280.0f, scheduled);
      }
    }
  }

  gfx_recorte_voltar(ant);
  gfx_opacidade_grupo = og;
}

static void gs_event_draw(void) {
  const EspEvento *e = &gs_selected;
  int sport = gs_sport_id(e->modalidade);
  int spoiler = gs_sem_spoiler();
  gs_morph_avancar(gv_dt);
  float t = gs_morph_val();

  /* Top header row with Voltar (2020) and competition crest below gv_topbar */
  gv_button(2020, i18n("Voltar"), "pl_chevron-left", GV_MX, 162, 170, 0, 1);
  for (int k = 0; k < esportes_catalogo_n(); k++) {
    const EspLiga *l = esportes_catalogo_liga(k);
    if (l && !strcmp(l->id, e->ligaId)) {
      esportesui_logo(l->logo, sport, (GfxRect){GV_MX + 190, 164, 42, 42});
      break;
    }
  }
  gv_label(TXT_ILHA_NOME, e->liga, GV_MX + 246, 174, 1100, 0);

  float mx = GV_MX, my = 216.0f;
  float sx = GV_MW / 1824.0f;
  float ar, ag, ab;
  ajustes_acento(&ar, &ag, &ab);

  /* 1. Glass morph contour underneath the persistent 16:9 video layer */
  gs_event_draw_contour(mx, my, sx, t);

  /* 2. Copy & morphing score/details inside left glass region */
  {
    float copyX = mx + 36.0f * sx;
    float copyY = my + anim_mistura(126.0f, 24.0f, t);
    float copyW = anim_mistura(592.0f, 792.0f, t) * sx;
    char boundId[128], boundNome[160];
    int hasBound = espcasar_resolver_canal_preferido(e, boundId, sizeof boundId,
                                                     boundNome, sizeof boundNome, NULL, 0);
    const char *srcLabel = hasBound ? boundNome
                          : gs_watch_n ? gs_watch[0].name
                          : e->nEmissoras ? e->emissoras[0] : "";
    char eyebrow[280];
    snprintf(eyebrow, sizeof eyebrow, "%s%s%s", e->liga,
             srcLabel[0] ? " · " : "", srcLabel);
    gv_label(TXT_ILHA_SUB, eyebrow, copyX, copyY, copyW, 1);

    float scoreY = copyY + 34.0f;
    float scoreH = anim_mistura(162.0f, 64.0f, t);
    float rowH = anim_mistura(76.0f, 64.0f, t);
    if (e->nParticipantes == 2) {
      for (int p = 0; p < 2; p++) {
        float teamX = copyX + (p ? anim_mistura(0.0f, 404.0f * sx, t) : 0.0f);
        float teamY = scoreY + (p ? anim_mistura(86.0f, 0.0f, t) : 0.0f);
        float teamW = anim_mistura(592.0f, 380.0f, t) * sx;
        float crestSz = anim_mistura(56.0f, 44.0f, t);
        gs_team(&e->participantes[p], sport, teamX, teamY + (rowH - crestSz) * 0.5f, crestSz);
        const char *tname = e->participantes[p].curto[0] && t > 0.5f
                              ? e->participantes[p].curto : e->participantes[p].nome;
        TxtLinha nl = txt_linha_corta_bruta(t > 0.5f ? TXT_ILHA_CORPO : TXT_ILHA_NOME,
                                            tname, 245, 243, 246, 255, teamW - crestSz - 96.0f);
        txt_desenhar(nl, teamX + crestSz + 14.0f, teamY + (rowH - (float)nl.h) * 0.5f);
        const char *pt = (e->estado == 0) ? ""
                       : (spoiler ? "–"
                       : (e->participantes[p].pontos[0] ? e->participantes[p].pontos : "0"));
        if (pt[0]) {
          TxtLinha pl = txt_linha_bruta(t > 0.5f ? TXT_AJ_NUM58 : TXT_AJ_NUM64, pt, 245, 243, 246, 255);
          txt_desenhar(pl, teamX + teamW - (float)pl.w, teamY + (rowH - (float)pl.h) * 0.5f);
        }
      }
    } else {
      gv_label(TXT_ILHA_TITULO, e->nome, copyX, scoreY + 24.0f, copyW, 0);
    }

    float statusY = scoreY + scoreH + 12.0f;
    const char *stFallback = e->estado == 1 ? i18n("Ao vivo")
                           : e->estado == 2 ? i18n("Encerrado")
                           : i18n("Em breve");
    char stLine[320];
    snprintf(stLine, sizeof stLine, "%s%s%s",
             e->detalhe[0] ? e->detalhe : stFallback,
             gs_venue[0] ? " · " : "", gs_venue);
    if (e->estado == 1) {
      gfx_cor((GfxRect){copyX, statusY + 8.0f, 8.0f, 8.0f}, 0.5f, ar, ag, ab,
              0.65f + 0.25f * sinf(SDL_GetTicks() * 0.004f));
      gv_label(TXT_ILHA_SUB, stLine, copyX + 18.0f, statusY, copyW - 18.0f, 1);
    } else {
      gv_label(TXT_ILHA_SUB, stLine, copyX, statusY, copyW, 1);
    }

    /* Expandable Details container with 160 ms tab crossfade */
    float detailsH = anim_mistura(0.0f, 300.0f, t);
    float detailsAlpha = fmaxf(0.0f, fminf(1.0f, (t - 0.25f) / 0.55f));
    float detailsY = statusY + 34.0f;
    if (detailsAlpha > 0.02f && detailsH > 40.0f) {
      float og = gfx_opacidade_grupo;
      gfx_opacidade_grupo = og * detailsAlpha;
      const char *tabs[4] = {"Resumo", "Estatísticas", "Classificação", "Transmissão"};
      float tx = copyX;
      for (int i = 0; i < 4; i++) {
        float bw = (i == 1 || i == 2) ? 196.0f : 172.0f;
        bw *= sx;
        if (gs_morph_target == 1 && t > 0.5f) {
          gs_sheet_btn(2090 + i, i18n(tabs[i]), NULL, tx, detailsY, bw, gs_tab == i);
        } else {
          GfxRect br = {tx, detailsY, bw, 50.0f};
          gv_fundo_ctrl(br, 0, gs_tab == i);
          gv_label(TXT_ILHA_CORPO, i18n(tabs[i]), br.x + 18.0f, br.y + 12.0f, bw - 36.0f, gs_tab != i);
        }
        tx += bw + 10.0f * sx;
      }
      float paneY = detailsY + 66.0f;
      float paneH = fmaxf(0.0f, detailsH - 76.0f);
      if (gs_tab_prev >= 0 && gs_tab_t < 1.0f) {
        gs_event_draw_pane(gs_tab_prev, e, sport, copyX, paneY, copyW, paneH, 1.0f - gs_tab_t, spoiler);
        gs_event_draw_pane(gs_tab, e, sport, copyX, paneY, copyW, paneH, gs_tab_t, spoiler);
      } else {
        gs_event_draw_pane(gs_tab, e, sport, copyX, paneY, copyW, paneH, 1.0f, spoiler);
      }
      gfx_opacidade_grupo = og;
    }

    /* Action buttons anchored along bottom of copy block */
    float actY1 = my + anim_mistura(456.0f, 616.0f, t);
    float actY2 = my + anim_mistura(518.0f, 616.0f, t);
    float ax = copyX;
    float wInfo = 172.0f * sx;
    float wWatch = 212.0f * sx;
    float wPlay = 152.0f * sx;
    float wRem = 186.0f * sx;
    float wFol = 156.0f * sx;
    float gap = 8.0f * sx;
    gs_sheet_btn(2094, i18n(gs_morph_target ? "Recolher" : "Detalhes"),
                 gs_morph_target ? "aj_chevron-up" : "aj_chevron-down", ax, actY1, wInfo, 0);
    ax += wInfo + gap;
    gs_sheet_btn(2095, i18n("Onde assistir"), "aj_tv", ax, actY1, wWatch, 0);
    ax += wWatch + gap;
    if (gs_watch_n > 0) {
      gs_sheet_btn(2080, i18n("Assistir"), "pl_play-f", ax, actY1, wPlay, 0);
      ax += wPlay + gap;
    }
    float bx = t > 0.65f ? ax : copyX;
    float by = actY2;
    if (e->estado == 0 && e->inicio > time(NULL)) {
      if (bx + wRem > copyX + copyW) { bx = copyX; by = actY1 - 56.0f; }
      gs_sheet_btn(2088, i18n(gs_event_reminder_idx(e) >= 0 ? "Lembrete ativo" : "Lembrar-me"),
                   "aj_bell", bx, by, wRem, 0);
      bx += wRem + gap;
    }
    if (gs_follow_action && e->estado <= 1) {
      if (bx + wFol > copyX + copyW) { bx = copyX; by = actY1 - 56.0f; }
      gs_sheet_btn(2089, i18n(gs_follow_state && gs_follow_state(e) ? "Seguindo" : "Seguir"),
                   "aj_star", bx, by, wFol, 0);
    }
  }

  /* 3. Persistent 16:9 video layer drawn strictly ABOVE glass */
  {
    GfxRect lv = gs_match_video_rect_local(t);
    GfxRect film = {mx + lv.x * sx, my + lv.y, lv.w * sx, lv.h};
    float rad = 30.0f / fmaxf(1.0f, film.h);
    gfx_rect((GfxRect){film.x - 16.0f, film.y - 4.0f, film.w + 32.0f, film.h + 44.0f},
             0.0f, GFX_SOMBRA, 1.0f, 0, 0, 0.5f, 0, 0, 0, 0.44f);
    gfx_cor(film, rad, 0.078f, 0.157f, 0.227f, 1.0f);
    {
      GfxRecorteAnt fa = gfx_recorte_dentro(film.x, film.y, film.w, film.h);
      float drift = ajustes_animacoes_reduzidas() ? 0.0f : 8.0f * sinf(gs_film_drift * 0.45f);
      GfxRect artR = {film.x - 12.0f + drift, film.y - 6.0f, film.w + 24.0f, film.h + 12.0f};
      esportesui_fundo(artR, sport, 1);
      gfx_cor((GfxRect){film.x, film.y + film.h * 0.55f, film.w, film.h * 0.45f},
              0.0f, 0.04f, 0.05f, 0.07f, 0.55f);
      gfx_recorte_voltar(fa);
    }
    gfx_vidro_aro(film, rad, 1.2f, 1, 1, 1, 0.16f);

    /* Top-left channel badge on persistent preview */
    char cid[128], cnome[160];
    int hasC = gs_dvr_canal(cid, sizeof cid, cnome, sizeof cnome);
    const char *tagTxt = hasC ? cnome : e->nEmissoras ? e->emissoras[0] : e->liga;
    TxtLinha tl = txt_linha_corta_bruta(TXT_G16B, tagTxt, 245, 243, 246, 255, film.w * 0.55f);
    GfxRect tagR = {film.x + 22.0f, film.y + 22.0f, (float)tl.w + (e->estado == 1 ? 46.0f : 30.0f), 34.0f};
    gfx_cor(tagR, 7.0f / tagR.h, 0.098f, 0.075f, 0.118f, 0.86f);
    float tx = tagR.x + 14.0f;
    if (e->estado == 1) {
      gfx_cor((GfxRect){tx, tagR.y + 12.5f, 9.0f, 9.0f}, 0.5f, 1.0f, 0.39f, 0.77f, 1.0f);
      tx += 18.0f;
    }
    txt_desenhar(tl, tx, tagR.y + (tagR.h - (float)tl.h) * 0.5f);

    /* Bottom-right muted preview indicator */
    char footTxt[96];
    snprintf(footTxt, sizeof footTxt, "%s · 16:9", i18n("Prévia sem som"));
    TxtLinha fl = txt_linha_bruta(TXT_G18M, footTxt, 255, 255, 255, 255);
    GfxRect footR = {film.x + film.w - (float)fl.w - 50.0f, film.y + film.h - 56.0f, (float)fl.w + 30.0f, 36.0f};
    gfx_cor(footR, 12.0f / footR.h, 0.055f, 0.059f, 0.071f, 0.82f);
    txt_desenhar(fl, footR.x + 15.0f, footR.y + (footR.h - (float)fl.h) * 0.5f);
  }

  /* 4. Bottom contour selector bar (Lens / Saddle / Canopy) */
  {
    float cy = my + 736.0f;
    gv_label(TXT_ILHA_SUB, i18n("Contorno"), mx, cy + 12.0f, 140.0f, 1);
    const char *shapes[3] = {"Lens", "Saddle", "Canopy"};
    float bx = mx + 132.0f;
    for (int i = 0; i < 3; i++) {
      gv_button(2097 + i, i18n(shapes[i]), NULL, bx, cy, 134.0f, gs_contour_mode == i, 1);
      bx += 146.0f;
    }
  }
}

static int gs_evento_voltar(void) {
  if (!strcmp(screen, "esportes-evento") && gs_morph_target != 0) {
    gs_morph_target = 0;
    gs_tab_prev = -1;
    gs_tab_t = 1.0f;
    focus = 2094;
    return 1;
  }
  return 0;
}

