#include "horafmt.h"
#include "esportes_canal.h"
#include "esportes_casar.h"
#include "dvr.h"
#define ESPEVENTO_IMPLEMENTED 1

static int gs_sem_spoiler(void) {
  return ajustes_esportes_sem_spoiler();
}
static void gs_definir_sem_spoiler(int v) {
  ajustes_definir_esportes_sem_spoiler(v ? 1 : 0);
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

/* Match Center transitions (f05_mov.h):
 * - T0:       Hub Hero (48,208,1196,496) <-> Collapsed (720,168,1152,648) or Future (852,188,1020,416), 500ms B(p)
 * - T0b:      Origin (Hub Hero or Comp Preview) -> Saddle (912,222,960,540), 500ms B(p)
 * - T0b-R:    1st Back during T0b -> frozen F05Trecho -> Collapsed, 500ms B(q) (zero 134.4px jump)
 * - T0b-Exit: 2nd Back (agenda origin) -> frozen F05Trecho -> Origin, 500ms B(q')
 * - T1 / T2:  Collapsed <-> Saddle, 500ms B(p) preserving linear p on reversal
 * - T3:       Tab switch 0ms instant (same frame as arrow key, zero crossfade)
 * - Reduced:  Box snaps immediately; screen/details crossfade linearly in 120ms */
enum {
  GS_MC_T12 = 0,
  GS_MC_T0 = 1,
  GS_MC_T0B = 2,
  GS_MC_T0B_R = 3,
  GS_MC_T0B_EXIT = 4
};

static int gs_morph_target;
static float gs_morph_linear;
static int gs_contour_mode = 1; /* Saddle */
static float gs_wing_top = 0.0f, gs_wing_bot = 1.0f;
static int gs_tab, gs_tab_prev = -1;
static float gs_tab_t = 1.0f;
static float gs_film_drift;

static int gs_mc_fase = GS_MC_T12;
static int gs_mc_origin_kind = GS_ORIGEM_OUTRO;
static int gs_mc_ramo_futuro;
static int gs_mc_mesma_fonte;
static GfxRect gs_mc_origin_rect = {48.0f, 208.0f, 1196.0f, 496.0f};
static F05Rampa gs_t0_rampa = {1.0, F05_DUR_MORF_MS, 1};
static F05Rampa gs_t0b_rampa = {1.0, F05_DUR_MORF_MS, 1};
static F05Rampa gs_morph_rampa = {0.0, F05_DUR_MORF_MS, 0};

/* Frozen retarget segments (T0b-R, 2nd Back T0b-Exit, mid-transition status swap). */
static F05Trecho gs_tr_vx, gs_tr_vy, gs_tr_vw, gs_tr_vh;
static F05Trecho gs_tr_gtop, gs_tr_gbot, gs_tr_gbw, gs_tr_gwing;
static F05Trecho gs_tr_deth;
static double gs_tr_hub_i, gs_tr_vidro_i, gs_tr_det_i, gs_tr_art_i;

/* Reduced-motion 120 ms fade trackers (details and screen enter/exit). */
static double gs_mc_red_det_ms = F05_DUR_REDUZIDO_MS;
static double gs_mc_red_det_from = 0.0, gs_mc_red_det_to = 0.0;
static double gs_mc_red_tela_ms = F05_DUR_REDUZIDO_MS;
static double gs_mc_red_tela_from = 1.0, gs_mc_red_tela_to = 1.0;

static void gs_mc_sync_legacy(void) {
  gs_morph_target = gs_morph_rampa.alvo;
  gs_morph_linear = (float)gs_morph_rampa.p;
}

static void gs_mc_iniciar_red_det(double from, double to) {
  gs_mc_red_det_from = f05_sat(from);
  gs_mc_red_det_to = f05_sat(to);
  gs_mc_red_det_ms = 0.0;
}

static void gs_mc_iniciar_red_tela(double from, double to) {
  gs_mc_red_tela_from = f05_sat(from);
  gs_mc_red_tela_to = f05_sat(to);
  gs_mc_red_tela_ms = 0.0;
}

static double gs_mc_red_det_alfa(void) {
  return f05_mix(gs_mc_red_det_from, gs_mc_red_det_to, f05_reduzido_alfa(gs_mc_red_det_ms));
}

static double gs_mc_red_tela_alfa(void) {
  return f05_mix(gs_mc_red_tela_from, gs_mc_red_tela_to, f05_reduzido_alfa(gs_mc_red_tela_ms));
}

static float gs_morph_ease(float linear_t) {
  return (float)f05_B((double)linear_t);
}

static float gs_morph_val(void) {
  if (gv_reduzir_movimento()) return (float)gs_morph_rampa.alvo;
  return gs_morph_ease((float)gs_morph_rampa.p);
}

/* Video rect in #match-local space (relative to global origin (48, 144)):
 * Standard live/finished: (672,24,1152,648) -> (864,78,960,540)
 *   global: (720,168,1152,648) -> (912,222,960,540), right x=1872, cy=492.
 * Future (C-06): (804,44,1020,416) -> (864,78,960,540)
 *   global: (852,188,1020,416) -> (912,222,960,540), right x=1872, cy 396->492. */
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

static GfxRect gs_match_video_rect_futuro_local(float t) {
  if (t < 0.0f) t = 0.0f;
  if (t > 1.0f) t = 1.0f;
  return (GfxRect){
    804.0f + 60.0f * t,
    44.0f + 34.0f * t,
    1020.0f - 60.0f * t,
    416.0f + 124.0f * t
  };
}

static GfxRect gs_mc_rect_colapsado(int futuro) {
  GfxRect lv = futuro ? gs_match_video_rect_futuro_local(0.0f) : gs_match_video_rect_local(0.0f);
  return (GfxRect){48.0f + lv.x, 144.0f + lv.y, lv.w, lv.h};
}

static GfxRect gs_mc_rect_saddle(void) {
  GfxRect lv = gs_match_video_rect_local(1.0f);
  return (GfxRect){48.0f + lv.x, 144.0f + lv.y, lv.w, lv.h};
}

static GfxRect gs_mix_rect(GfxRect a, GfxRect b, double p) {
  return (GfxRect){
    (float)f05_mix(a.x, b.x, p),
    (float)f05_mix(a.y, b.y, p),
    (float)f05_mix(a.w, b.w, p),
    (float)f05_mix(a.h, b.h, p)
  };
}

/* A abertura, a reversão e a troca de partida usam o mesmo destino. */
static GfxRect gs_mc_painel_recolhido(int futuro){
  return futuro ? (GfxRect){0,44,848,416} : (GfxRect){0,120,792,480};
}
static void gs_mc_vidro_geo_atual(float *topY, float *botY, float *bodyW, float *wingBotW, float *detH) {
  if (gs_mc_fase == GS_MC_T0B_R || gs_mc_fase == GS_MC_T0B_EXIT) {
    *topY = (float)f05_trecho_valor_B(&gs_tr_gtop);
    *botY = (float)f05_trecho_valor_B(&gs_tr_gbot);
    *bodyW = (float)f05_trecho_valor_B(&gs_tr_gbw);
    *wingBotW = (float)f05_trecho_valor_B(&gs_tr_gwing);
    *detH = (float)f05_trecho_valor_B(&gs_tr_deth);
    return;
  }
  double b = 0.0;
  if (gs_mc_fase == GS_MC_T0B) b = gv_reduzir_movimento() ? 1.0 : f05_rampa_B(&gs_t0b_rampa);
  else if (gs_mc_fase == GS_MC_T12) b = (double)gs_morph_val();
  else b = 0.0;
  GfxRect base=gs_mc_painel_recolhido(gs_mc_ramo_futuro);
  *topY = (float)f05_mix(base.y, 12.0, b);
  *botY = (float)f05_mix(base.y+base.h, 708.0, b);
  *bodyW = (float)f05_mix(base.w, 1040.0, b);
  *wingBotW = (float)f05_mix(*bodyW, 1824.0, b);
  *detH = (float)f05_mix(0.0, 300.0, b);
}

static GfxRect gs_evento_video_rect_atual(void) {
  int red = gv_reduzir_movimento();
  if (gs_mc_fase == GS_MC_T0) {
    GfxRect dst = gs_mc_rect_colapsado(gs_mc_ramo_futuro);
    double b = red ? (double)gs_t0_rampa.alvo : f05_rampa_B(&gs_t0_rampa);
    return gs_mix_rect(gs_mc_origin_rect, dst, b);
  }
  if (gs_mc_fase == GS_MC_T0B) {
    GfxRect dst = gs_mc_rect_saddle();
    double b = red ? 1.0 : f05_rampa_B(&gs_t0b_rampa);
    return gs_mix_rect(gs_mc_origin_rect, dst, b);
  }
  if (gs_mc_fase == GS_MC_T0B_R || gs_mc_fase == GS_MC_T0B_EXIT) {
    if (red) {
      return (GfxRect){(float)gs_tr_vx.alvo, (float)gs_tr_vy.alvo, (float)gs_tr_vw.alvo, (float)gs_tr_vh.alvo};
    }
    return (GfxRect){
      (float)f05_trecho_valor_B(&gs_tr_vx),
      (float)f05_trecho_valor_B(&gs_tr_vy),
      (float)f05_trecho_valor_B(&gs_tr_vw),
      (float)f05_trecho_valor_B(&gs_tr_vh)
    };
  }
  double b = red ? (double)gs_morph_rampa.alvo : f05_rampa_B(&gs_morph_rampa);
  GfxRect lv = gs_mc_ramo_futuro ? gs_match_video_rect_futuro_local((float)b)
                                 : gs_match_video_rect_local((float)b);
  return (GfxRect){48.0f + lv.x, 144.0f + lv.y, lv.w, lv.h};
}

static float gs_evento_hub_alfa_atual(void) {
  int red = gv_reduzir_movimento();
  if (gs_mc_fase == GS_MC_T0) {
    if (red) return (float)(1.0 - gs_mc_red_tela_alfa());
    return (float)(1.0 - f05_t0_fade(gs_t0_rampa.p));
  }
  if (gs_mc_fase == GS_MC_T0B) {
    if (red) return (float)(1.0 - gs_mc_red_tela_alfa());
    return (float)(1.0 - f05_t0_fade(gs_t0b_rampa.p));
  }
  if (gs_mc_fase == GS_MC_T0B_R) {
    double f = red ? f05_reduzido_alfa(gs_mc_red_tela_ms) : f05_t0_fade(f05_trecho_progresso(&gs_tr_vx));
    return (float)(gs_tr_hub_i * (1.0 - f));
  }
  if (gs_mc_fase == GS_MC_T0B_EXIT) {
    double f = red ? f05_reduzido_alfa(gs_mc_red_tela_ms) : f05_t0_fade(f05_trecho_progresso(&gs_tr_vx));
    return (float)(gs_tr_hub_i + (1.0 - gs_tr_hub_i) * f);
  }
  return 0.0f;
}

static float gs_evento_vidro_alfa_atual(void) {
  int red = gv_reduzir_movimento();
  if (gs_mc_fase == GS_MC_T0) {
    if (red) return (float)gs_mc_red_tela_alfa();
    return (float)f05_t0_fade(gs_t0_rampa.p);
  }
  if (gs_mc_fase == GS_MC_T0B) {
    if (red) return (float)gs_mc_red_tela_alfa();
    return (float)f05_t0_fade(gs_t0b_rampa.p);
  }
  if (gs_mc_fase == GS_MC_T0B_R) {
    double f = red ? f05_reduzido_alfa(gs_mc_red_tela_ms) : f05_t0_fade(f05_trecho_progresso(&gs_tr_vx));
    return (float)(gs_tr_vidro_i + (1.0 - gs_tr_vidro_i) * f);
  }
  if (gs_mc_fase == GS_MC_T0B_EXIT) {
    double f = red ? f05_reduzido_alfa(gs_mc_red_tela_ms) : f05_t0_fade(f05_trecho_progresso(&gs_tr_vx));
    return (float)(gs_tr_vidro_i * (1.0 - f));
  }
  return 1.0f;
}

static float gs_evento_detalhe_alfa_atual(void) {
  int red = gv_reduzir_movimento();
  if (gs_mc_fase == GS_MC_T0) return 0.0f;
  if (gs_mc_fase == GS_MC_T0B) {
    if (red) return (float)gs_mc_red_det_alfa();
    return (float)f05_t1_detalhe_alfa(f05_rampa_B(&gs_t0b_rampa));
  }
  if (gs_mc_fase == GS_MC_T0B_R || gs_mc_fase == GS_MC_T0B_EXIT) {
    if (red) return (float)gs_mc_red_det_alfa();
    double f = f05_t0_fade(f05_trecho_progresso(&gs_tr_vx));
    return (float)(gs_tr_det_i * (1.0 - f));
  }
  if (red) return (float)gs_mc_red_det_alfa();
  return (float)f05_t1_detalhe_alfa(f05_rampa_B(&gs_morph_rampa));
}

static int gs_evento_abas_ativas(void) {
  int red = gv_reduzir_movimento();
  if (gs_mc_fase == GS_MC_T0 || gs_mc_fase == GS_MC_T0B_R || gs_mc_fase == GS_MC_T0B_EXIT) return 0;
  if (gs_mc_fase == GS_MC_T0B) {
    double b = red ? 1.0 : f05_rampa_B(&gs_t0b_rampa);
    return f05_t1_abas_ativas(gs_t0b_rampa.alvo, b);
  }
  double b = red ? (double)gs_morph_rampa.alvo : f05_rampa_B(&gs_morph_rampa);
  return f05_t1_abas_ativas(gs_morph_rampa.alvo, b);
}

static int gs_evento_em_saida(void) {
  if (gs_mc_fase == GS_MC_T0 && gs_t0_rampa.alvo == 0) return 1;
  if (gs_mc_fase == GS_MC_T0B_EXIT) return 1;
  return 0;
}

static void gs_mc_congelar_trecho(GfxRect dstV, float dstTop, float dstBot, float dstBW, float dstWing, float dstDetH, int novaFase) {
  GfxRect curV = gs_evento_video_rect_atual();
  float curTop, curBot, curBW, curWing, curDetH;
  gs_mc_vidro_geo_atual(&curTop, &curBot, &curBW, &curWing, &curDetH);
  double curHub = gs_evento_hub_alfa_atual();
  double curVid = gs_evento_vidro_alfa_atual();
  double curDet = gs_evento_detalhe_alfa_atual();
  double curArt = (gs_mc_fase == GS_MC_T0B) ? f05_t0_fade(gs_t0b_rampa.p)
                : (gs_mc_fase == GS_MC_T0) ? f05_t0_fade(gs_t0_rampa.p) : 1.0;

  gs_tr_hub_i = curHub;
  gs_tr_vidro_i = curVid;
  gs_tr_det_i = curDet;
  gs_tr_art_i = curArt;
  f05_trecho_iniciar(&gs_tr_vx, curV.x, dstV.x, F05_DUR_MORF_MS);
  f05_trecho_iniciar(&gs_tr_vy, curV.y, dstV.y, F05_DUR_MORF_MS);
  f05_trecho_iniciar(&gs_tr_vw, curV.w, dstV.w, F05_DUR_MORF_MS);
  f05_trecho_iniciar(&gs_tr_vh, curV.h, dstV.h, F05_DUR_MORF_MS);
  f05_trecho_iniciar(&gs_tr_gtop, curTop, dstTop, F05_DUR_MORF_MS);
  f05_trecho_iniciar(&gs_tr_gbot, curBot, dstBot, F05_DUR_MORF_MS);
  f05_trecho_iniciar(&gs_tr_gbw, curBW, dstBW, F05_DUR_MORF_MS);
  f05_trecho_iniciar(&gs_tr_gwing, curWing, dstWing, F05_DUR_MORF_MS);
  f05_trecho_iniciar(&gs_tr_deth, curDetH, dstDetH, F05_DUR_MORF_MS);
  gs_mc_fase = novaFase;
  if (gv_reduzir_movimento()) {
    gs_mc_iniciar_red_det(curDet, 0.0);
    gs_mc_iniciar_red_tela(curVid, novaFase == GS_MC_T0B_EXIT ? 0.0 : 1.0);
    gs_mc_red_tela_ms = 0.0;
  }
}

static void gs_mc_retarget_status(int novoFuturo) {
  if (gs_mc_ramo_futuro == novoFuturo) return;
  gs_mc_ramo_futuro = novoFuturo;
  if (gs_mc_fase == GS_MC_T12 && gs_morph_rampa.alvo == 0) {
    GfxRect dst = gs_mc_rect_colapsado(novoFuturo);
    GfxRect base=gs_mc_painel_recolhido(novoFuturo);
    gs_mc_congelar_trecho(dst, base.y, base.y+base.h, base.w, base.w, 0.0f, GS_MC_T0B_R);
  }
}

static void gs_mc_alternar_detalhes(void) {
  int red = gv_reduzir_movimento();
  if (gs_mc_fase == GS_MC_T0) {
    /* Expanding while T0 is opening transitions straight into Saddle morph. */
    gs_mc_fase = GS_MC_T12;
    f05_rampa_iniciar(&gs_morph_rampa, red ? 1.0 : 0.0, 1, F05_DUR_MORF_MS);
    if (red) gs_mc_iniciar_red_det(0.0, 1.0);
    gs_mc_sync_legacy();
    return;
  }
  if (gs_mc_fase == GS_MC_T0B) {
    GfxRect dst = gs_mc_rect_colapsado(gs_mc_ramo_futuro);
    GfxRect base=gs_mc_painel_recolhido(gs_mc_ramo_futuro);
    gs_mc_congelar_trecho(dst, base.y, base.y+base.h, base.w, base.w, 0.0f, GS_MC_T0B_R);
    f05_rampa_iniciar(&gs_morph_rampa, 0.0, 0, F05_DUR_MORF_MS);
    gs_mc_sync_legacy();
    focus = 2094;
    return;
  }
  if (gs_mc_fase == GS_MC_T0B_R) {
    gs_mc_fase = GS_MC_T12;
    f05_rampa_iniciar(&gs_morph_rampa, red ? 1.0 : 0.0, 1, F05_DUR_MORF_MS);
    if (red) gs_mc_iniciar_red_det(gs_mc_red_det_alfa(), 1.0);
    gs_mc_sync_legacy();
    return;
  }
  int novo = !gs_morph_rampa.alvo;
  double curDet = gs_evento_detalhe_alfa_atual();
  f05_rampa_alvo(&gs_morph_rampa, novo);
  if (red) {
    gs_morph_rampa.p = novo ? 1.0 : 0.0;
    gs_mc_iniciar_red_det(curDet, novo ? 1.0 : 0.0);
  }
  gs_mc_sync_legacy();
  if (!novo && focus >= 2090 && focus <= 2093) focus = 2094;
}

static void gs_back_pop(void);

static void gs_morph_avancar(float dt) {
  if (dt < 0.0f) dt = 0.0f;
  double dt_ms = (double)dt * 1000.0;
  int red = gv_reduzir_movimento();

  gs_wing_top = 0.0f;
  gs_wing_bot = 1.0f;
  gs_tab_t = 1.0f;
  gs_tab_prev = -1;

  if (red && dt_ms > 0.0) {
    if (gs_mc_red_det_ms < F05_DUR_REDUZIDO_MS) {
      gs_mc_red_det_ms += dt_ms;
      if (gs_mc_red_det_ms > F05_DUR_REDUZIDO_MS) gs_mc_red_det_ms = F05_DUR_REDUZIDO_MS;
    }
    if (gs_mc_red_tela_ms < F05_DUR_REDUZIDO_MS) {
      gs_mc_red_tela_ms += dt_ms;
      if (gs_mc_red_tela_ms > F05_DUR_REDUZIDO_MS) gs_mc_red_tela_ms = F05_DUR_REDUZIDO_MS;
    }
  }

  if (gs_mc_fase == GS_MC_T0) {
    f05_rampa_avancar(&gs_t0_rampa, dt_ms, red);
    if (gs_t0_rampa.alvo == 1) {
      int pronto = red ? (gs_mc_red_tela_ms >= F05_DUR_REDUZIDO_MS) : (gs_t0_rampa.p >= 1.0);
      if (pronto) gs_mc_fase = GS_MC_T12;
    } else {
      int pronto = red ? (gs_mc_red_tela_ms >= F05_DUR_REDUZIDO_MS) : (gs_t0_rampa.p <= 0.0);
      if (pronto) {
        gs_mc_fase = GS_MC_T12;
        gs_back_pop();
        return;
      }
    }
  } else if (gs_mc_fase == GS_MC_T0B) {
    f05_rampa_avancar(&gs_t0b_rampa, dt_ms, red);
    gs_morph_rampa.p = gs_t0b_rampa.p;
    gs_morph_rampa.alvo = 1;
    gs_mc_sync_legacy();
    int pronto = red ? (gs_mc_red_tela_ms >= F05_DUR_REDUZIDO_MS && gs_mc_red_det_ms >= F05_DUR_REDUZIDO_MS)
                     : (gs_t0b_rampa.p >= 1.0);
    if (pronto) {
      gs_mc_fase = GS_MC_T12;
      f05_rampa_iniciar(&gs_morph_rampa, 1.0, 1, F05_DUR_MORF_MS);
      gs_mc_sync_legacy();
    }
  } else if (gs_mc_fase == GS_MC_T0B_R) {
    f05_trecho_avancar(&gs_tr_vx, dt_ms, red);
    f05_trecho_avancar(&gs_tr_vy, dt_ms, red);
    f05_trecho_avancar(&gs_tr_vw, dt_ms, red);
    f05_trecho_avancar(&gs_tr_vh, dt_ms, red);
    f05_trecho_avancar(&gs_tr_gtop, dt_ms, red);
    f05_trecho_avancar(&gs_tr_gbot, dt_ms, red);
    f05_trecho_avancar(&gs_tr_gbw, dt_ms, red);
    f05_trecho_avancar(&gs_tr_gwing, dt_ms, red);
    f05_trecho_avancar(&gs_tr_deth, dt_ms, red);
    int pronto = red ? (gs_mc_red_det_ms >= F05_DUR_REDUZIDO_MS) : !f05_trecho_ativo(&gs_tr_vx);
    if (pronto) {
      gs_mc_fase = GS_MC_T12;
      f05_rampa_iniciar(&gs_morph_rampa, 0.0, 0, F05_DUR_MORF_MS);
      gs_mc_sync_legacy();
    }
  } else if (gs_mc_fase == GS_MC_T0B_EXIT) {
    f05_trecho_avancar(&gs_tr_vx, dt_ms, red);
    f05_trecho_avancar(&gs_tr_vy, dt_ms, red);
    f05_trecho_avancar(&gs_tr_vw, dt_ms, red);
    f05_trecho_avancar(&gs_tr_vh, dt_ms, red);
    f05_trecho_avancar(&gs_tr_gtop, dt_ms, red);
    f05_trecho_avancar(&gs_tr_gbot, dt_ms, red);
    f05_trecho_avancar(&gs_tr_gbw, dt_ms, red);
    f05_trecho_avancar(&gs_tr_gwing, dt_ms, red);
    f05_trecho_avancar(&gs_tr_deth, dt_ms, red);
    int pronto = red ? (gs_mc_red_tela_ms >= F05_DUR_REDUZIDO_MS) : !f05_trecho_ativo(&gs_tr_vx);
    if (pronto) {
      gs_mc_fase = GS_MC_T12;
      gs_back_pop();
      return;
    }
  } else {
    f05_rampa_avancar(&gs_morph_rampa, dt_ms, red);
    gs_mc_sync_legacy();
  }

  if (!red && dt > 0.0f) gs_film_drift += dt;
}

/* T3: instant 0 ms tab switch on the exact frame of input (normal & reduced). */
static void gs_tab_definir(int tab) {
  if (tab < 0 || tab > 3 || tab == gs_tab) return;
  gs_tab_prev = -1;
  gs_tab = tab;
  gs_tab_t = 1.0f;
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
    int oldEstado = gs_selected.estado;
    for (int i = 0; i < esportes_eventos_n(); i++) {
      const EspEvento *e = esportes_evento(i);
      if (!strcmp(e->id, gs_selected.id) && !strcmp(e->ligaId, gs_selected.ligaId) &&
          !strcmp(e->modalidade, gs_selected.modalidade)) {
        gs_selected = *e;
        break;
      }
    }
    if (gs_selected.estado != oldEstado) {
      int novoFut = (gs_selected.estado == 0 && gs_selected.inicio > time(NULL));
      gs_mc_retarget_status(novoFut);
      /* Revalidate focus if an action vanished (e.g. Remind/Follow on finish). */
      if (gs_selected.estado == 2 && (focus == 2088 || focus == 2089 || focus == 2080)) focus = 2094;
      else if (gs_selected.estado == 1 && focus == 2088) focus = gs_watch_n ? 2080 : 2094;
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
  gs_watch_sync_active();
}

static void gs_event_open_origem(const EspEvento *e, int open_details, int tab, int origin_kind, GfxRect origin_rect) {
  char prevCh[128] = "";
  if (guia_preview_no_ar() && player_id_canal() && player_id_canal()[0]) {
    snprintf(prevCh, sizeof prevCh, "%s", player_id_canal());
  }
  gs_selected = *e;
  gs_event_revision = esportes_revisao();
  gs_watch_n = gs_watch_cursor = 0;
  gs_watch_revision = guia_busca_revisao();
  gs_watch_epg = epg_revisao();
  gs_mc_origin_kind = origin_kind;
  gs_mc_origin_rect = origin_rect;
  gs_mc_ramo_futuro = (e->estado == 0 && e->inicio > time(NULL)) ? 1 : 0;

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

  gs_contour_mode = 1;
  gs_wing_top = 0.0f;
  gs_wing_bot = 1.0f;
  gs_tab = (tab >= 0 && tab <= 3) ? tab : 0;
  gs_tab_prev = -1;
  gs_tab_t = 1.0f;

  guia_carregar();
  epg_iniciar();
  gs_watch_clear_pending();
  gs_watch_step();

  /* gs_watch_active_id is synced strictly from real confirmed playback inside gs_watch_step(). */
  char targetCid[128] = "";
  if (gs_watch_active_id[0]) {
    snprintf(targetCid, sizeof targetCid, "%s", gs_watch_active_id);
  } else if (!espcasar_resolver_canal_preferido(e, targetCid, sizeof targetCid, NULL, 0, NULL, 0) &&
             gs_watch_n > 0) {
    snprintf(targetCid, sizeof targetCid, "%s", gs_watch[0].id);
  }
  gs_mc_mesma_fonte = (prevCh[0] && targetCid[0] && gs_watch_id_match(prevCh, targetCid)) ? 1 : 0;

  int sp = gs_sport_id(e->modalidade);
  if (sp >= 0 && e->ligaId[0]) {
    EspLiga tmp = {0};
    snprintf(tmp.id, sizeof tmp.id, "%s", e->ligaId);
    snprintf(tmp.nome, sizeof tmp.nome, "%s", e->liga);
    esportes_pedir_classificacao(sp, &tmp);
    esportes_pedir_estatisticas(sp, &tmp, e->id);
  }

  int red = gv_reduzir_movimento();
  if (open_details) {
    gs_mc_fase = GS_MC_T0B;
    f05_rampa_iniciar(&gs_t0b_rampa, red ? 1.0 : 0.0, 1, F05_DUR_MORF_MS);
    f05_rampa_iniciar(&gs_morph_rampa, red ? 1.0 : 0.0, 1, F05_DUR_MORF_MS);
    if (red) {
      gs_mc_iniciar_red_tela(0.0, 1.0);
      gs_mc_iniciar_red_det(0.0, 1.0);
    }
  } else if (origin_kind == GS_ORIGEM_HUB_HERO || origin_kind == GS_ORIGEM_COMP) {
    gs_mc_fase = GS_MC_T0;
    f05_rampa_iniciar(&gs_t0_rampa, red ? 1.0 : 0.0, 1, F05_DUR_MORF_MS);
    f05_rampa_iniciar(&gs_morph_rampa, 0.0, 0, F05_DUR_MORF_MS);
    if (red) {
      gs_mc_iniciar_red_tela(0.0, 1.0);
      gs_mc_iniciar_red_det(0.0, 0.0);
    }
  } else {
    gs_mc_fase = GS_MC_T12;
    f05_rampa_iniciar(&gs_t0_rampa, 1.0, 1, F05_DUR_MORF_MS);
    f05_rampa_iniciar(&gs_morph_rampa, 0.0, 0, F05_DUR_MORF_MS);
    gs_mc_red_det_ms = F05_DUR_REDUZIDO_MS;
    gs_mc_red_tela_ms = F05_DUR_REDUZIDO_MS;
  }
  gs_mc_sync_legacy();

  gs_open("esportes-evento");
  if (gs_depth > 0) {
    GSStep *st = &gs_history[gs_depth - 1];
    st->origin_kind = origin_kind;
    snprintf(st->event_id, sizeof st->event_id, "%s", e->id);
    snprintf(st->event_liga, sizeof st->event_liga, "%s", e->ligaId);
    snprintf(st->event_mod, sizeof st->event_mod, "%s", e->modalidade);
    snprintf(st->media_channel, sizeof st->media_channel, "%s", prevCh);
  }

  /* Focus priority:
   * - Direct expanded (C-02): Resumo tab (2090 + gs_tab)
   * - Future (C-06): Lembrar-me (2088) -> Assistir (2080) -> Seguir (2089) -> Detalhes (2094)
   * - Live (C-01):   Assistir (2080) -> Seguir (2089) -> Detalhes (2094)
   * - Finished (C-07): Detalhes (2094) only (no Seguir) */
  if (open_details) {
    focus = 2090 + gs_tab;
  } else if (e->estado == 2) {
    focus = 2094;
  } else if (e->estado == 0 && e->inicio > time(NULL)) {
    focus = 2088;
  } else if (gs_watch_n > 0) {
    focus = 2080;
  } else if (e->estado <= 1 && gs_follow_action) {
    focus = 2089;
  } else {
    focus = 2094;
  }
}

static void gs_event_open_mode(const EspEvento *e, int open_details, int tab) {
  int kind = GS_ORIGEM_OUTRO;
  GfxRect orig = {48.0f, 208.0f, 1196.0f, 496.0f};
  if (!strcmp(screen, "esportes-ligas")) {
    kind = open_details ? GS_ORIGEM_HUB_AGENDA : GS_ORIGEM_HUB_HERO;
    orig = (GfxRect){48.0f, 208.0f, 1196.0f, 496.0f};
  } else if (!strcmp(screen, "esportes-liga")) {
    kind = GS_ORIGEM_COMP;
    orig = (GfxRect){1152.0f, 324.0f, 720.0f, 405.0f};
  }
  gs_event_open_origem(e, open_details, tab, kind, orig);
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
  return dvr_suportado(NULL, 0);
#else
  return dvr_suportado != NULL && dvr_agendar != NULL && dvr_suportado(NULL, 0);
#endif
}

static int gs_dvr_esta_agendado(const char *cid, time_t ini) {
#if defined(NV_DVR_H) || (defined(__has_include) && __has_include("dvr.h"))
  return cid && cid[0] ? dvr_agendado(cid, ini) : 0;
#else
  return (dvr_agendado && cid && cid[0]) ? dvr_agendado(cid, ini) : 0;
#endif
}

static int gs_dvr_cancelar(const char *cid, time_t ini) {
#if defined(NV_DVR_H) || (defined(__has_include) && __has_include("dvr.h"))
  return dvr_cancelar(cid, ini);
#else
  return dvr_cancelar ? dvr_cancelar(cid, ini) : 0;
#endif
}

static void gs_dvr_alternar(void) {
  char cid[128], cnome[160], motivo[120] = "";
  if (!dvr_suportado(motivo, sizeof motivo)) {
    glem_aviso_curto(motivo[0] ? motivo : i18n("Gravação indisponível"));
    return;
  }
  if (!gs_dvr_canal(cid, sizeof cid, cnome, sizeof cnome)) {
    glem_aviso_curto(i18n("Escolha um canal em Onde assistir"));
    return;
  }
  if (gs_dvr_esta_agendado(cid, gs_selected.inicio)) {
    int ok = gs_dvr_cancelar(cid, gs_selected.inicio);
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
  gs_cor((GfxRect){x, y, size, size}, size * 0.5f, NV_C_SOLID_CHIP, 1.0f);
  TxtLinha l = txt_linha_bruta(TXT_ILHA_NOME, mark, GFX_TOK_BYTES(NV_C_GLASS_FG), 255);
  txt_desenhar(l, x + (size - l.w) * 0.5f, y + (size - l.h) * 0.5f);
}

static int gs_stat_parse_num(const char *s, double *out) {
  if (!s || !s[0]) return 0;
  char *end = NULL;
  double v = strtod(s, &end);
  if (end == s || !isfinite(v)) return 0;
  *out = v;
  return 1;
}

static void gs_mc_material(GfxRect card,float a,float abertura){
  plrui_cartao(card,(float)NV_R_ISLAND,a);
  /* A base do painel fica mais clara conforme a área de detalhes aparece. */
  const float pos[]={0,.52f,1};
  const unsigned cores[]={NV_C_HOME21_C_223545,NV_C_HOME21_C_202839FF,NV_C_HOME21_C_161C29};
  float anterior=gfx_opacidade_grupo;
  gfx_opacidade_grupo=anterior*(.35f+.55f*abertura);
  gfx_degrade(card,(float)NV_R_ISLAND,1,3,pos,cores);
  gfx_opacidade_grupo=anterior;
}
static void gs_glass_band(GfxRect clip, GfxRect card, float a,float abertura) {
  GfxRecorteAnt ant = gfx_recorte_dentro(clip.x, clip.y, clip.w, clip.h);
  if (ajustes_vidro()) {
    gs_mc_material(card,a,abertura);
  } else {
    gs_cor(card, (float)NV_R_ISLAND, NV_C_GLASS_SOLID, a);
    gs_anel(card, (float)NV_R_ISLAND, (float)NV_BORDER_FLOW00_HAIRLINE, NV_C_STROKE_SOFT, a);
  }
  gfx_recorte_voltar(ant);
}

/* Sheet button over frosted glass: uses translucent tint via gv_fundo_ctrl
 * instead of plrui_botao_repouso so inner buttons never trigger vidroCruza. */
static void gs_sheet_btn(int id, const char *text, const char *icon, float x, float y, float w, int lit) {
  float h = 50.0f, cr, cg, cb;
  GfxRect r = {x, y, w, h};
  int foc = gv_btn_foc(id);
  if(foc&&!ajustes_foco_acento()){
    gd_papel_foco(gv_foco_folha(r),h*.5f,1);
    cr=GFX_TOK_R(NV_C_FOCUS_ROW_INK);cg=GFX_TOK_G(NV_C_FOCUS_ROW_INK);cb=GFX_TOK_B(NV_C_FOCUS_ROW_INK);
  }else{
    gv_fundo_ctrl(r, foc, lit);
    gv_tinta(foc, lit, &cr, &cg, &cb);
  }
  if (icon && *icon) gfx_icone((GfxRect){x + 16.0f, y + (h - 22.0f) * 0.5f, 22.0f, 22.0f}, icon, cr, cg, cb, 1.0f);
  TxtLinha l = txt_linha_corta_bruta(TXT_ILHA_CORPO, text, (int)(cr * 255), (int)(cg * 255), (int)(cb * 255), 255, w - (icon ? 62.0f : 32.0f));
  txt_desenhar(l, icon ? x + 48.0f : x + (w - (float)l.w) * 0.5f, y + (h - (float)l.h) * 0.5f);
  ponteiro_alvo(x, y, w, h, point_focus, point_activate, id, 0);
  gv_registra(id, x, y, w, h);
}

/* Match Center tab pill: active unfocused keeps soft pill, focused gets accent/white pill. */
static void gs_mc_tab_pill(int id, const char *text, float x, float y, float w, int active, int interactive) {
  float h = 48.0f;
  GfxRect r = {x, y, w, h};
  int foc = interactive && gv_btn_foc(id);
  float cr, cg, cb;
  if(foc&&!ajustes_foco_acento()){
    gd_papel_foco(gv_foco_folha(r),(float)NV_R_COMPACT,1);
    cr=GFX_TOK_R(NV_C_FOCUS_ROW_INK);cg=GFX_TOK_G(NV_C_FOCUS_ROW_INK);cb=GFX_TOK_B(NV_C_FOCUS_ROW_INK);
  } else if (foc) {
    plrui_pilula_foco(gv_foco_folha(r), 1.0f);
    cr = cg = cb = (float)ajustes_tinta_foco() / 255.0f;
  } else if (active) {
    gs_cor(r, (float)NV_R_COMPACT, ajustes_vidro() ? NV_C_GLASS_SEG_ON : NV_C_SOLID_SEG_ON, 1.0f);
    cr = GFX_TOK_R(NV_C_GLASS_FG); cg = GFX_TOK_G(NV_C_GLASS_FG); cb = GFX_TOK_B(NV_C_GLASS_FG);
  } else {
    cr = GFX_TOK_R(NV_C_GLASS_FG_66); cg = GFX_TOK_G(NV_C_GLASS_FG_66); cb = GFX_TOK_B(NV_C_GLASS_FG_66);
  }
  TxtLinha l = txt_linha_corta_bruta(TXT_ILHA_CORPO, text, (int)(cr * 255), (int)(cg * 255), (int)(cb * 255), 255, w - 24.0f);
  txt_desenhar(l, x + (w - (float)l.w) * 0.5f, y + (h - (float)l.h) * 0.5f);
  if (interactive) {
    ponteiro_alvo(x, y, w, h, point_focus, point_activate, id, 0);
    gv_registra(id, x, y, w, h);
  }
}

static void gs_event_draw_contour(float mx, float my, float sx, float topY, float botY,
                                  float bodyW, float wingBotW, float alpha, float abertura) {
  if (alpha <= 0.005f) return;
  float splitBot = botY - 116.0f;
  int hasBot = wingBotW > bodyW + 4.0f;

  gfx_vidro_camada = 1;
  if (!hasBot) {
    GfxRect card = {mx, my + topY, bodyW * sx, botY - topY};
    if (ajustes_vidro()) gs_mc_material(card,alpha,abertura);
    else {
      gs_cor(card, (float)NV_R_ISLAND, NV_C_GLASS_SOLID, alpha);
      gs_anel(card, (float)NV_R_ISLAND, (float)NV_BORDER_FLOW00_HAIRLINE, NV_C_STROKE_SOFT, alpha);
    }
  } else {
    gs_glass_band((GfxRect){mx - 24.0f, my + topY - 24.0f, bodyW * sx + 48.0f, splitBot - topY + 24.0f},
                  (GfxRect){mx, my + topY, bodyW * sx, botY - topY}, alpha,abertura);
    gs_glass_band((GfxRect){mx - 24.0f, my + splitBot, wingBotW * sx + 48.0f, botY - splitBot + 40.0f},
                  (GfxRect){mx, my + botY - 232.0f, wingBotW * sx, 232.0f}, alpha,abertura);
  }
  gfx_vidro_camada = 0;
}

static void gs_event_draw_pane(int tab, const EspEvento *e, int sport, float x, float y,
                               float w, float h, float alpha, int spoiler, int interactive) {
  if (alpha <= 0.01f) return;
  float og = gfx_opacidade_grupo;
  gfx_opacidade_grupo = og * alpha;
  GfxRecorteAnt ant = gfx_recorte_dentro(x, y, w, h);

  if (tab == 0) {
    /* C-02 Resumo */
    const char *stFallback = e->estado == 1 ? i18n("Ao vivo")
                           : e->estado == 2 ? i18n("Encerrado")
                           : i18n("Em breve");
    char sub[320] = "";
    if (e->estado != 0 && spoiler) {
      snprintf(sub, sizeof sub, "%s%s%s", i18n("Placar oculto (Sem spoilers)"),
               gs_kickoff[0] ? " · " : "", gs_kickoff);
    } else {
      snprintf(sub, sizeof sub, "%s%s%s", gs_kickoff,
               gs_venue[0] && gs_kickoff[0] ? " · " : "", gs_venue);
    }
    gs_tx(TXT_ILHA_NOME, e->nome, NV_C_GLASS_FG, x, y + 6.0f, w);
    gs_tx(TXT_ILHA_SUB, sub, NV_C_GLASS_FG_66, x, y + 44.0f, w);
    gs_cor((GfxRect){x, y + 76.0f, w, 1.0f}, 0.0f, NV_C_GLASS_DIVIDER, 1.0f);

    const char *safeDetail = (spoiler && e->estado != 0) ? stFallback : (e->detalhe[0] ? e->detalhe : stFallback);
    gs_tx(TXT_ILHA_CORPO, safeDetail, NV_C_GLASS_FG_88, x, y + 88.0f, w);
    gs_cor((GfxRect){x, y + 122.0f, w, 1.0f}, 0.0f, NV_C_GLASS_DIVIDER, 1.0f);

    char em[260] = "";
    for (int i = 0; i < e->nEmissoras; i++) {
      size_t n = strlen(em);
      snprintf(em + n, sizeof em - n, "%s%s", i ? " · " : "", e->emissoras[i]);
    }
    if (em[0]) gs_tx(TXT_ILHA_SUB, em, NV_C_GLASS_FG_66, x, y + 136.0f, w);
    else if (gs_watch_n > 0) gs_tx(TXT_ILHA_SUB, gs_watch[0].name, NV_C_GLASS_FG_66, x, y + 136.0f, w);
  } else if (tab == 1) {
    /* C-03 Estatisticas with normalized paired bars (preserves raw numbers, distinguishes absent vs 0) */
    if (e->nParticipantes == 2) {
      gs_tx(TXT_ILHA_SUB, e->participantes[0].curto[0] ? e->participantes[0].curto : e->participantes[0].nome,
            NV_C_GLASS_FG_66, x, y, w * 0.35f);
      TxtLinha mid = txt_linha_corta_bruta(TXT_ILHA_SUB, i18n("Prévia"), GFX_TOK_BYTES(NV_C_GLASS_FG_66), 255, w * 0.30f);
      txt_desenhar(mid, x + (w - (float)mid.w) * 0.5f, y);
      const char *awayN = e->participantes[1].curto[0] ? e->participantes[1].curto : e->participantes[1].nome;
      TxtLinha aw = txt_linha_corta_bruta(TXT_ILHA_SUB, awayN, GFX_TOK_BYTES(NV_C_GLASS_FG_66), 255, w * 0.35f);
      txt_desenhar(aw, x + w - (float)aw.w, y);
    }
    int ns = esportes_estatisticas_n();
    if (ns > 0) {
      for (int i = 0; i < ns && i < 3; i++) {
        const EspEstatistica *st = esportes_estatistica_item(i);
        float ry = y + 48.0f + (float)i * 82.0f;
        int hide = spoiler && e->estado != 0;
        const char *va = hide ? "–" : (st->casa[0] ? st->casa : "–");
        const char *vb = hide ? "–" : (st->fora[0] ? st->fora : "–");
        gs_tx(TXT_ILHA_NOME, va, NV_C_GLASS_FG, x, ry, 120.0f);
        TxtLinha lb = txt_linha_corta_bruta(TXT_ILHA_SUB, st->rotulo, GFX_TOK_BYTES(NV_C_GLASS_FG_88), 255, w - 260.0f);
        txt_desenhar(lb, x + (w - (float)lb.w) * 0.5f, ry + 4.0f);
        TxtLinha rb = txt_linha_corta_bruta(TXT_ILHA_NOME, vb, GFX_TOK_BYTES(NV_C_GLASS_FG), 255, 120.0f);
        txt_desenhar(rb, x + w - (float)rb.w, ry);

        /* Paired normalized split bar: normalize by sum of pair, guard division by zero. */
        float barY = ry + 50.0f, barH = 7.0f, barGap = 6.0f;
        double numA = 0.0, numB = 0.0;
        int okA = !hide && gs_stat_parse_num(st->casa, &numA) && numA >= 0.0;
        int okB = !hide && gs_stat_parse_num(st->fora, &numB) && numB >= 0.0;
        if (okA && okB && (numA + numB) > 0.0) {
          double tot = numA + numB;
          float fracA = (float)(numA / tot);
          float avail = fmaxf(0.0f, w - barGap);
          float wA = avail * fracA;
          float wB = avail - wA;
          if (wA > 1.0f) gs_cor((GfxRect){x, barY, wA, barH}, barH * 0.5f, NV_C_SKY, 1.0f);
          if (wB > 1.0f) gs_cor((GfxRect){x + wA + barGap, barY, wB, barH}, barH * 0.5f, NV_C_CORAL, 0.85f);
        } else {
          gs_cor((GfxRect){x, barY, w, barH}, barH * 0.5f, NV_C_GLASS_DIVIDER, 1.0f);
        }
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
        (spoiler && e->estado != 0) ? "–" : (e->detalhe[0] ? e->detalhe : "–")
      };
      for (int i = 0; i < 3; i++) {
        float ry = y + 32.0f + (float)i * 54.0f;
        gs_cor((GfxRect){x, ry + 44.0f, w, 1.0f}, 0.0f, NV_C_GLASS_DIVIDER, 1.0f);
        gs_tx(TXT_ILHA_NOME, lval[i], NV_C_GLASS_FG, x, ry + 6.0f, 180.0f);
        TxtLinha lb = txt_linha_corta_bruta(TXT_ILHA_SUB, rot[i], GFX_TOK_BYTES(NV_C_GLASS_FG_66), 255, w - 340.0f);
        txt_desenhar(lb, x + (w - (float)lb.w) * 0.5f, ry + 8.0f);
        TxtLinha rb = txt_linha_corta_bruta(TXT_ILHA_NOME, rval[i], GFX_TOK_BYTES(NV_C_GLASS_FG), 255, 180.0f);
        txt_desenhar(rb, x + w - (float)rb.w, ry + 6.0f);
      }
    }
  } else if (tab == 2) {
    /* C-04 Tabela (with spoiler masking: hides J/SG/Pts when Ocultar placares is ON) */
    int nc = esportes_classificacao_n();
    const char *grp = (nc > 0 && esportes_classificacao_item(0)->grupo[0])
                        ? esportes_classificacao_item(0)->grupo : i18n("Tabela");
    gs_tx(TXT_ILHA_SUB, grp, NV_C_GLASS_FG_66, x, y, w - 180.0f);
    if (!spoiler) {
      gs_tx(TXT_ILHA_SUB, "J", NV_C_GLASS_FG_66, x + w - 168.0f, y, 44.0f);
      gs_tx(TXT_ILHA_SUB, "SG", NV_C_GLASS_FG_66, x + w - 114.0f, y, 52.0f);
      gs_tx(TXT_ILHA_SUB, "Pts", NV_C_GLASS_FG_66, x + w - 52.0f, y, 52.0f);
    }
    if (nc > 0) {
      int shown = 0, start = 0;
      for (int i = 0; i < nc && e->nParticipantes > 0; i++) {
        const EspClassif *it = esportes_classificacao_item(i);
        if ((e->participantes[0].id[0] && !strcmp(it->id, e->participantes[0].id)) ||
            !strcmp(it->nome, e->participantes[0].nome)) {
          start = i > 1 ? i - 1 : 0;
          break;
        }
      }
      if (start + 4 > nc) start = nc > 4 ? nc - 4 : 0;
      for (int i = start; i < nc && shown < 4; i++, shown++) {
        const EspClassif *it = esportes_classificacao_item(i);
        float ry = y + 30.0f + (float)shown * 44.0f;
        gs_cor((GfxRect){x, ry + 40.0f, w, 1.0f}, 0.0f, NV_C_GLASS_DIVIDER, 1.0f);
        char rk[16];
        snprintf(rk, sizeof rk, "%d", it->pos > 0 ? it->pos : i + 1);
        gs_tx(TXT_ILHA_CORPO, rk, NV_C_GLASS_FG_88, x, ry + 8.0f, 36.0f);
        gs_tx(TXT_ILHA_CORPO, it->nome, NV_C_GLASS_FG, x + 38.0f, ry + 8.0f, w - 220.0f);
        if (!spoiler) {
          char jg[16], sg[16], pts[24];
          snprintf(jg, sizeof jg, "%d", it->jogos);
          snprintf(sg, sizeof sg, "%+d", it->saldo);
          if (it->pontos > 0 || it->jogos > 0) snprintf(pts, sizeof pts, "%d", it->pontos);
          else snprintf(pts, sizeof pts, "–");
          gs_tx(TXT_ILHA_CORPO, jg, NV_C_GLASS_FG_88, x + w - 168.0f, ry + 8.0f, 44.0f);
          gs_tx(TXT_ILHA_CORPO, sg, NV_C_GLASS_FG_88, x + w - 114.0f, ry + 8.0f, 52.0f);
          gs_tx(TXT_ILHA_NOME, pts, NV_C_GLASS_FG, x + w - 52.0f, ry + 6.0f, 52.0f);
        }
      }
    } else if (esportes_classificacao_carregando()) {
      gs_tx(TXT_ILHA_SUB, i18n("Carregando…"), NV_C_GLASS_FG_66, x, y + 48.0f, w);
    } else {
      gs_tx(TXT_ILHA_SUB, i18n("Nenhum resultado"), NV_C_GLASS_FG_66, x, y + 48.0f, w);
    }
  } else {
    /* C-05 Transmissao */
    int show = gs_watch_n > 3 ? 3 : gs_watch_n;
    if (show > 0) {
      for (int j = 0; j < show; j++) {
        float ry = y + (float)j * 54.0f;
        gfx_icone((GfxRect){x, ry + 10.0f, 22.0f, 22.0f}, "aj_tv", GFX_TOK_RGBA(NV_C_GLASS_FG_88));
        gs_tx(TXT_ILHA_CORPO, gs_watch[j].name, NV_C_GLASS_FG, x + 34.0f, ry + 2.0f, w - 180.0f);
        char desc[160];
        snprintf(desc, sizeof desc, "%s · %s",
                 i18n(j == 0 ? "Principal" : "Alternativa"),
                 i18n(gs_watch[j].confirmed ? "Confirmado na grade" : "Emissora oficial"));
        gs_tx(TXT_ILHA_SUB, desc, NV_C_GLASS_FG_66, x + 34.0f, ry + 28.0f, w - 180.0f);
        int isAct = gs_watch_active_id[0] ? gs_watch_id_match(gs_watch[j].id, gs_watch_active_id) : 0;
        if (isAct) {
          TxtLinha al = txt_linha_bruta(TXT_ILHA_SUB, i18n("Em exibição"), GFX_TOK_BYTES(NV_C_GLASS_FG_88), 255);
          txt_desenhar(al, x + w - (float)al.w, ry + 14.0f);
        }
      }
    } else {
      const char *canalTitulo = e->nEmissoras ? e->emissoras[0] : i18n("Nenhum canal encontrado para este evento");
      gs_tx(TXT_ILHA_NOME, canalTitulo, NV_C_GLASS_FG, x, y + 8.0f, w);
      gs_tx(TXT_ILHA_SUB, i18n("Abra Onde assistir para escolher ou vincular um canal."), NV_C_GLASS_FG_66, x, y + 46.0f, w);
    }
    /* C-05 DVR button ONLY when dvr_suportado(NULL, 0) is true! */
    if (gs_dvr_tem_api() && e->estado <= 1) {
      char did[128], dnome[160];
      int hasCh = gs_dvr_canal(did, sizeof did, dnome, sizeof dnome);
      int scheduled = hasCh && gs_dvr_esta_agendado(did, e->inicio);
      if (interactive && alpha > 0.6f) {
        gs_sheet_btn(2096, i18n(scheduled ? "Gravação agendada" : "Gravar jogo"),
                     "aj_circle-dot", x, y + fminf(h - 54.0f, 162.0f), 270.0f, scheduled);
      }
    }
  }

  (void)sport;
  gfx_recorte_voltar(ant);
  gfx_opacidade_grupo = og;
}

static void gs_event_draw_pregame_cards(const EspEvento *e, int sport, float mx, float sx, float alpha, int spoiler, int interactive) {
  if (alpha <= 0.02f) return;
  float og = gfx_opacidade_grupo;
  gfx_opacidade_grupo = og * alpha;
  float cw = (1824.0f - 48.0f) / 3.0f * sx;
  float gap = 24.0f * sx;
  float cy = 626.0f, ch = 226.0f;

  /* Card 1: Kickoff & venue */
  GfxRect c1 = {mx, cy, cw, ch};
  gs_cor(c1, (float)NV_R_CONTAINER, NV_C_GLASS_SOLID, 0.92f);
  gs_anel(c1, (float)NV_R_CONTAINER, (float)NV_BORDER_FLOW00_HAIRLINE, NV_C_STROKE_SOFT, 0.8f);
  gs_tx(TXT_ILHA_NOME, i18n("Em breve"), NV_C_GLASS_FG, c1.x + 26.0f, c1.y + 24.0f, c1.w - 52.0f);
  gs_tx(TXT_ILHA_CORPO, gs_kickoff[0] ? gs_kickoff : "–", NV_C_GLASS_FG_88, c1.x + 26.0f, c1.y + 72.0f, c1.w - 52.0f);
  gs_tx(TXT_ILHA_SUB, gs_venue[0] ? gs_venue : i18n("Horário local"), NV_C_GLASS_FG_66, c1.x + 26.0f, c1.y + 114.0f, c1.w - 52.0f);

  /* Card 2: Teams / recent form chronological V/E/D badges (P2-09) */
  GfxRect c2 = {mx + cw + gap, cy, cw, ch};
  gs_cor(c2, (float)NV_R_CONTAINER, NV_C_GLASS_SOLID, 0.92f);
  gs_anel(c2, (float)NV_R_CONTAINER, (float)NV_BORDER_FLOW00_HAIRLINE, NV_C_STROKE_SOFT, 0.8f);
  gfx_icone((GfxRect){c2.x + 24.0f, c2.y + 26.0f, 20.0f, 20.0f}, "aj_activity", GFX_TOK_RGBA(NV_C_ACCENT));
  gs_tx(TXT_ILHA_CORPO, i18n("Resultados"), NV_C_GLASS_FG_88, c2.x + 54.0f, c2.y + 24.0f, c2.w - 78.0f);
  for (int p = 0; p < e->nParticipantes && p < 2; p++) {
    float ry = c2.y + 74.0f + (float)p * 64.0f;
    char form[5];
    int nf = spoiler ? 0 : gs_team_recent_form(e->participantes[p].nome, form);
    float badgesW = nf > 0 ? ((float)nf * 32.0f + (float)(nf - 1) * 8.0f + 16.0f)
                           : (!spoiler ? 36.0f : 0.0f);
    gs_team(&e->participantes[p], sport, c2.x + 26.0f, ry, 40.0f);
    gs_tx(TXT_ILHA_CORPO, e->participantes[p].nome, NV_C_GLASS_FG,
          c2.x + 78.0f, ry + 8.0f, c2.w - 104.0f - badgesW);
    if (nf > 0) {
      float bx = c2.x + c2.w - 24.0f - ((float)nf * 32.0f + (float)(nf - 1) * 8.0f);
      gs_draw_form_badges(form, nf, bx, ry + 4.0f, 32.0f, 8.0f, 8.0f);
    } else if (!spoiler) {
      TxtLinha dash = txt_linha_bruta(TXT_ILHA_CORPO, "\xe2\x80\x94", GFX_TOK_BYTES(NV_C_GLASS_FG_55), 255);
      txt_desenhar_alpha(dash, c2.x + c2.w - 24.0f - (float)dash.w, ry + 8.0f, GFX_TOK_A(NV_C_GLASS_FG_55));
    }
  }

  /* Card 3: Where to watch (non-duplicate action button label, P3-13) */
  GfxRect c3 = {mx + (cw + gap) * 2.0f, cy, cw, ch};
  gs_cor(c3, (float)NV_R_CONTAINER, NV_C_GLASS_SOLID, 0.92f);
  gs_anel(c3, (float)NV_R_CONTAINER, (float)NV_BORDER_FLOW00_HAIRLINE, NV_C_STROKE_SOFT, 0.8f);
  gfx_icone((GfxRect){c3.x + 24.0f, c3.y + 26.0f, 20.0f, 20.0f}, "aj_tv", GFX_TOK_RGBA(NV_C_ACCENT));
  gs_tx(TXT_ILHA_SUB, i18n("Onde assistir"), NV_C_GLASS_FG_66, c3.x + 54.0f, c3.y + 26.0f, c3.w - 78.0f);
  {
    char did[128], dnome[160];
    int hasC = gs_dvr_canal(did, sizeof did, dnome, sizeof dnome);
    const char *chTxt = hasC ? dnome : (e->nEmissoras ? e->emissoras[0] : i18n("Nenhum canal encontrado para este evento"));
    gs_tx(TXT_ILHA_NOME, chTxt, NV_C_GLASS_FG, c3.x + 26.0f, c3.y + 64.0f, c3.w - 52.0f);
    if (interactive && alpha > 0.7f) {
      const char *chBtn = i18n("Trocar canal");
      float bwCh = fmaxf(196.0f, gs_sheet_btn_w(chBtn, "aj_tv"));
      gs_sheet_btn(2095, chBtn, "aj_tv", c3.x + 26.0f, c3.y + 148.0f, bwCh, 0);
    }
  }
  gfx_opacidade_grupo = og;
}

static void gs_event_draw(void) {
  const EspEvento *e = &gs_selected;
  int sport = gs_sport_id(e->modalidade);
  if (sport < 0) sport = 0;
  int spoiler = gs_sem_spoiler();
  gs_morph_avancar(gv_dt);
  if (strcmp(screen, "esportes-evento")) return;

  int exiting = gs_evento_em_saida();
  int regSaved = gv_reg;
  int ptrSaved = gd_sem_ponteiro;
  if (exiting) {
    /* First frame of exit: strip all old hitboxes and focus targets immediately. */
    gv_reg = 0;
    gd_sem_ponteiro = 1;
    num_focus = 0;
  }

  float og = gfx_opacidade_grupo;
  float hubAlpha = gs_evento_hub_alfa_atual();
  float vidroAlpha = gs_evento_vidro_alfa_atual();
  float detailsAlpha = gs_evento_detalhe_alfa_atual();
  int tabsActive = !exiting && gs_evento_abas_ativas();

  /* During T0/T0b/T0b-Exit crossfade, draw underlying Hub with zero interaction. */
  if (hubAlpha > 0.01f && gs_mc_origin_kind != GS_ORIGEM_COMP && gs_mc_origin_kind != GS_ORIGEM_OUTRO) {
    int rPrev = gv_reg, pPrev = gd_sem_ponteiro;
    gv_reg = 0;
    gd_sem_ponteiro = 1;
    gfx_opacidade_grupo = og * hubAlpha;
    gs_hub_draw_backdrop_only();
    gfx_opacidade_grupo = og;
    gv_reg = rPrev;
    gd_sem_ponteiro = pPrev;
  }

  float mx = GV_MX, my = 144.0f;
  float sx = GV_MW / 1824.0f;
  float ar, ag, ab;
  ajustes_acento(&ar, &ag, &ab);

  float topY, botY, bodyW, wingBotW, detailsH;
  gs_mc_vidro_geo_atual(&topY, &botY, &bodyW, &wingBotW, &detailsH);
  float t = fmaxf(0.0f, fminf(1.0f, detailsH / 300.0f));

  /* Breadcrumb row above my=144 (y=98..138) */
  gfx_opacidade_grupo = og * vidroAlpha;
  gv_button(2020, i18n("Esportes"), "pl_chevron-left", GV_MX, 94.0f, 166.0f, 0, 1);
  gs_tx(TXT_ILHA_NOME, i18n("Match Center"), NV_C_GLASS_FG, GV_MX + 186.0f, 106.0f, 920.0f);

  /* 1. Glass morph contour underneath the persistent video layer */
  gs_event_draw_contour(mx, my, sx, topY, botY, bodyW, wingBotW, vidroAlpha, t);

  /* 2. Copy & morphing score/details inside left glass region */
  {
    float copyX = mx + 28.0f * sx;
    float copyY = my + topY + 36.0f;
    float copyW = (bodyW - 72.0f) * sx;
    if (copyW < 420.0f) copyW = 420.0f;
    copyW = fminf(copyW, 808.0f * sx);

    char boundId[128], boundNome[160];
    const char *actNome = NULL;
    if (gs_watch_active_id[0]) {
      for (int j = 0; j < gs_watch_n; j++) {
        if (gs_watch_id_match(gs_watch[j].id, gs_watch_active_id)) { actNome = gs_watch[j].name; break; }
      }
    }
    int hasBound = espcasar_resolver_canal_preferido(e, boundId, sizeof boundId,
                                                     boundNome, sizeof boundNome, NULL, 0);
    const char *srcLabel = actNome ? actNome
                          : hasBound ? boundNome
                          : gs_watch_n ? gs_watch[0].name
                          : e->nEmissoras ? e->emissoras[0] : "";
    const char *stFallback = e->estado == 1 ? i18n("Ao vivo")
                           : e->estado == 2 ? i18n("Encerrado")
                           : i18n("Em breve");
    char eyebrow[280];
    if (e->estado == 1) {
      const char *clk = (!spoiler && e->detalhe[0]) ? e->detalhe : stFallback;
      snprintf(eyebrow, sizeof eyebrow, "%s · %s%s%s", clk, e->liga,
               srcLabel[0] ? " · " : "", srcLabel);
      gs_cor((GfxRect){copyX, copyY + 7.0f, 8.0f, 8.0f}, 4.0f, NV_C_STATUS_RED,
             gv_reduzir_movimento() ? 1.0f : (0.65f + 0.25f * sinf(SDL_GetTicks() * 0.004f)));
      gs_tx(TXT_ILHA_SUB, eyebrow, NV_C_GLASS_FG_88, copyX + 18.0f, copyY, copyW - 18.0f);
    } else {
      snprintf(eyebrow, sizeof eyebrow, "%s · %s%s%s", stFallback, e->liga,
               srcLabel[0] ? " · " : "", srcLabel);
      gs_tx(TXT_ILHA_SUB, eyebrow, NV_C_GLASS_FG_88, copyX, copyY, copyW);
    }

    float scoreY = copyY + 38.0f;
    float scoreH = (float)f05_mix(162.0, 64.0, t);
    float rowH = (float)f05_mix(76.0, 64.0, t);
    if (e->nParticipantes == 2) {
      for (int p = 0; p < 2; p++) {
        float teamX = copyX + (p ? (float)f05_mix(0.0, 412.0 * sx, t) : 0.0f);
        float teamY = scoreY + (p ? (float)f05_mix(86.0, 0.0, t) : 0.0f);
        float teamW = (float)f05_mix(592.0, 392.0, t) * sx;
        float crestSz = (float)f05_mix(52.0, 42.0, t);
        gs_team(&e->participantes[p], sport, teamX, teamY + (rowH - crestSz) * 0.5f, crestSz);
        const char *tname = e->participantes[p].curto[0] && t > 0.5f
                              ? e->participantes[p].curto : e->participantes[p].nome;
        TxtLinha nl = txt_linha_corta_bruta(t > 0.5f ? TXT_ILHA_CORPO : TXT_ILHA_NOME,
                                            tname, GFX_TOK_BYTES(NV_C_GLASS_FG), 255, teamW - crestSz - 84.0f);
        txt_desenhar(nl, teamX + crestSz + 14.0f, teamY + (rowH - (float)nl.h) * 0.5f);
        const char *pt = (e->estado == 0) ? ""
                       : (spoiler ? "–"
                       : (e->participantes[p].pontos[0] ? e->participantes[p].pontos : "0"));
        if (pt[0]) {
          TxtLinha pl = txt_linha_bruta(t > 0.5f ? TXT_AJ_NUM58 : TXT_AJ_NUM64, pt, GFX_TOK_BYTES(NV_C_GLASS_FG), 255);
          txt_desenhar(pl, teamX + teamW - (float)pl.w, teamY + (rowH - (float)pl.h) * 0.5f);
        }
      }
    } else {
      gs_tx(TXT_ILHA_TITULO, e->nome, NV_C_GLASS_FG, copyX, scoreY + 24.0f, copyW);
    }

    float statusY = scoreY + scoreH + 8.0f;
    if (e->estado == 0 && t < 0.35f) {
      struct tm lt;
      char hh[24] = "";
      if (localtime_r(&e->inicio, &lt)) hora_tela(hh, sizeof hh, &lt);
      if (hh[0]) {
        TxtLinha hl = txt_linha_bruta(TXT_AJ_NUM58, hh, GFX_TOK_BYTES(NV_C_GLASS_FG), 255);
        txt_desenhar(hl, copyX, statusY - 12.0f);
      }
    } else {
      char stLine[320];
      const char *detSafe = (spoiler && e->estado != 0) ? i18n("Placar oculto (Sem spoilers)")
                                                        : (e->detalhe[0] ? e->detalhe : stFallback);
      snprintf(stLine, sizeof stLine, "%s%s%s", detSafe, gs_venue[0] ? " · " : "", gs_venue);
      gs_tx(TXT_ILHA_SUB, stLine, NV_C_GLASS_FG_66, copyX, statusY, copyW);
    }

    /* Expandable Details container: T1 alpha clamp((B-.25)/.55), T3 0ms instant tabs */
    float detailsY = statusY + 46.0f;
    if (detailsAlpha > 0.02f && detailsH > 40.0f) {
      float ogDet = gfx_opacidade_grupo;
      gfx_opacidade_grupo = og * vidroAlpha * detailsAlpha;
      const char *tabs[4] = {"Resumo", "Estatísticas", "Tabela", "Transmissão"};
      float tx = copyX;
      for (int i = 0; i < 4; i++) {
        float bw = (i == 1 || i == 3) ? 196.0f : 184.0f;
        bw *= sx;
        gs_mc_tab_pill(2090 + i, i18n(tabs[i]), tx, detailsY, bw, gs_tab == i, tabsActive);
        tx += bw + 10.0f * sx;
      }
      float paneY = detailsY + 68.0f;
      /* A área cresce até a faixa de ações, sem recortar a terceira barra. */
      float paneH = fmaxf(0.0f, fminf(348.0f*t, my+botY-94.0f-paneY));
      gs_event_draw_pane(gs_tab, e, sport, copyX, paneY, copyW, paneH, 1.0f, spoiler, !exiting);
      gfx_opacidade_grupo = ogDet;
    }

    /* Action buttons along bottom of glass card (C-01, C-02..05, C-06, C-07)
     * Dynamic text-measured widths prevent truncation (F05-P1-10) and collapsed live C-01
     * wraps secondary actions onto Row 2 so ZERO button collides with x=720 video (F05-P0-03)! */
    float actY = my + botY - 82.0f;
    float ax = copyX;
    float gap = 12.0f * sx;
    int isOpen = (gs_mc_fase == GS_MC_T0B) || (gs_mc_fase == GS_MC_T12 && gs_morph_rampa.alvo == 1);
    const char *detTxt = i18n(isOpen ? "Recolher" : "Detalhes");
    const char *detIc = isOpen ? "aj_chevron-up" : "aj_chevron-down";
    const char *folTxt = i18n(gs_follow_state && gs_follow_state(e) ? "Seguindo" : "Seguir");
    if (e->estado == 2) {
      /* C-07 Finished: NO Follow, NO Remind, NO Watch Live -> Details / Close only */
      float bwDet = fmaxf(164.0f, gs_sheet_btn_w(detTxt, detIc));
      gs_sheet_btn(2094, detTxt, detIc, ax, actY, bwDet, 0);
    } else if (e->estado == 0 && e->inicio > time(NULL)) {
      /* C-06 Future: Lembrar-me -> Assistir (when valid) -> Seguir -> Detalhes (fits cleanly left of x=852) */
      const char *remTxt = i18n(gs_event_reminder_idx(e) >= 0 ? "Lembrete ativo" : "Lembrar-me");
      float bwRem = fmaxf(184.0f, gs_sheet_btn_w(remTxt, "aj_bell"));
      float bwPlay = fmaxf(142.0f, gs_sheet_btn_w(i18n("Assistir"), "pl_play-f"));
      float bwFol = fmaxf(132.0f, gs_sheet_btn_w(folTxt, "aj_star"));
      float bwDet = fmaxf(152.0f, gs_sheet_btn_w(detTxt, detIc));
      gs_sheet_btn(2088, remTxt, "aj_bell", ax, actY, bwRem, 0);
      ax += bwRem + gap;
      if (gs_watch_n > 0) {
        gs_sheet_btn(2080, i18n("Assistir"), "pl_play-f", ax, actY, bwPlay, 0);
        ax += bwPlay + gap;
      }
      if (gs_follow_action) {
        gs_sheet_btn(2089, folTxt, "aj_star", ax, actY, bwFol, 0);
        ax += bwFol + gap;
      }
      gs_sheet_btn(2094, detTxt, detIc, ax, actY, bwDet, 0);
    } else {
      /* C-01 / C-02..05 Live: Assistir -> Recolher/Detalhes -> Onde assistir -> Seguir */
      float bwPlay = fmaxf(148.0f, gs_sheet_btn_w(i18n("Assistir"), "pl_play-f"));
      float bwDet = fmaxf(160.0f, gs_sheet_btn_w(detTxt, detIc));
      float bwWatch = fmaxf(198.0f, gs_sheet_btn_w(i18n("Onde assistir"), "aj_tv"));
      float bwFol = fmaxf(136.0f, gs_sheet_btn_w(folTxt, "aj_star"));
      int twoRows = (!isOpen && t < 0.25f);
      float row1Y = twoRows ? (actY - 62.0f) : actY;
      if (gs_watch_n > 0) {
        gs_sheet_btn(2080, i18n("Assistir"), "pl_play-f", ax, row1Y, bwPlay, 0);
        ax += bwPlay + gap;
      }
      gs_sheet_btn(2094, detTxt, detIc, ax, row1Y, bwDet, 0);
      if (twoRows) {
        ax = copyX;
      } else {
        ax += bwDet + gap;
      }
      gs_sheet_btn(2095, i18n("Onde assistir"), "aj_tv", ax, actY, bwWatch, 0);
      ax += bwWatch + gap;
      if (gs_follow_action && e->estado <= 1) {
        gs_sheet_btn(2089, folTxt, "aj_star", ax, actY, bwFol, 0);
      }
    }
  }

  /* Future C-06 bottom 3 pre-game cards (visible while collapsed) */
  if (gs_mc_ramo_futuro && t < 0.95f) {
    gs_event_draw_pregame_cards(e, sport, mx, sx, vidroAlpha * (1.0f - t), spoiler, !exiting && t < 0.25f);
  }

  /* 3. Persistent 16:9 / cover video layer drawn strictly ABOVE glass */
  gfx_opacidade_grupo = og;
  {
    GfxRect film = gs_evento_video_rect_atual();
    gs_preview_desenhar(film, e, sport, 1.0f, (float)NV_R_ISLAND_MODAL, 1, 1, 0);
  }

  gfx_opacidade_grupo = og;
  gv_reg = regSaved;
  gd_sem_ponteiro = ptrSaved;
}

static int gs_evento_voltar(void) {
  if (strcmp(screen, "esportes-evento")) return 0;
  int red = gv_reduzir_movimento();

  /* Already exiting: second Back completes exit immediately. */
  if (gs_evento_em_saida()) {
    gs_mc_fase = GS_MC_T12;
    return 0;
  }

  /* Back during T0 opening: reverse same endpoints preserving linear p. */
  if (gs_mc_fase == GS_MC_T0 && gs_t0_rampa.alvo == 1) {
    if (red || gs_t0_rampa.p <= 0.0) {
      gs_mc_fase = GS_MC_T12;
      return 0;
    }
    f05_rampa_alvo(&gs_t0_rampa, 0);
    return 1;
  }

  /* Voltar e Recolher congelam a mesma geometria em T0b. */
  if (gs_mc_fase == GS_MC_T0B) {
    gs_mc_alternar_detalhes();
    return 1;
  }

  /* 2nd Back during T0b-R: freeze into T0b-Exit -> Origin box. */
  if (gs_mc_fase == GS_MC_T0B_R) {
    if (red) {
      gs_mc_fase = GS_MC_T12;
      return 0;
    }
    gs_mc_congelar_trecho(gs_mc_origin_rect, 208.0f - 144.0f, 704.0f - 144.0f, 1196.0f, 1196.0f, 0.0f, GS_MC_T0B_EXIT);
    return 1;
  }

  /* Back while expanded (T1/Saddle): start T2 collapse preserving linear p. */
  if (gs_morph_rampa.alvo != 0) {
    double curDet = gs_evento_detalhe_alfa_atual();
    f05_rampa_alvo(&gs_morph_rampa, 0);
    if (red) {
      gs_morph_rampa.p = 0.0;
      gs_mc_iniciar_red_det(curDet, 0.0);
    }
    gs_mc_sync_legacy();
    gs_tab_prev = -1;
    gs_tab_t = 1.0f;
    focus = 2094;
    return 1;
  }

  /* 2nd Back from Agenda/Competition origin (settled collapsed OR during T2):
   * freeze current T2 frame and glide back to origin box via T0b-Exit. */
  if ((gs_mc_origin_kind == GS_ORIGEM_HUB_AGENDA || gs_mc_origin_kind == GS_ORIGEM_COMP) && !red) {
    gs_mc_congelar_trecho(gs_mc_origin_rect, 208.0f - 144.0f, 704.0f - 144.0f, 1196.0f, 1196.0f, 0.0f, GS_MC_T0B_EXIT);
    return 1;
  }

  /* Hero origin collapsed (or reduced): pop history immediately on Back frame. */
  return 0;
}
