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
/* Linhas da aba Transmissao (C-05): 2085..2087. */
#define GS_MC_CANAL 2085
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
static int gs_mc_foco_aba; /* T1 em curso: o foco vai para a aba quando ela aceitar input */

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
  return futuro ? (GfxRect){0,92,1160,368} : (GfxRect){0,120,792,480};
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
  *bodyW = (float)f05_mix(base.w, 1064.0, b);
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
  gs_mc_foco_aba = novo && focus == 2094;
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
    /* T1: ao abrir os detalhes o foco passa para a aba assim que ela aceita
     * input, sem atravessar a tela. */
    if (gs_mc_foco_aba && gs_evento_abas_ativas()) {
      gs_mc_foco_aba = 0;
      if (focus == 2094 && gs_morph_rampa.alvo) { focus = 2090 + gs_tab; gv_gfolha.ok = 0; }
    }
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
    if (focus >= GS_MC_CANAL + at && focus < GS_MC_CANAL + 2) focus++;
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
      if (gs_selected.estado == 2 && (focus == 2088 || focus == 2089 || focus == 2080 || focus == 2095)) focus = 2094;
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
   * - Future (C-06): Lembrar (2088) -> Detalhes (2094)
   * - Live (C-01):   Assistir (2080) -> Detalhes (2094)
   * - Finished (C-07): Detalhes (2094) only (no Seguir) */
  if (open_details) {
    focus = 2090 + gs_tab;
  } else if (e->estado == 2) {
    focus = 2094;
  } else if (e->estado == 0 && e->inicio > time(NULL)) {
    focus = 2088;
  } else if (gs_watch_n > 0) {
    focus = 2080;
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
  /* Sem escudo: disco neutro com a sigla no corpo que cabe nele. */
  if (size < 36.0f) {
    int len = ((unsigned char)mark[0] & 0xf8) == 0xf0 ? 4 : ((unsigned char)mark[0] & 0xf0) == 0xe0 ? 3 : ((unsigned char)mark[0] & 0xe0) == 0xc0 ? 2 : 1;
    if ((int)strlen(mark) > len) mark[len] = 0;
  }
  TxtEstilo e = size < 36.0f ? GD_MIN : size < 56.0f ? GD_CAP : GD_BODYL_SEL;
  gs_cor((GfxRect){x, y, size, size}, size * 0.5f, ajustes_vidro() ? NV_C_GLASS_SEG_ON : NV_C_SOLID_CHIP, 1.0f);
  gd_tx(e, mark, NV_C_GLASS_FG, x + (size - gd_larg(e, mark)) * 0.5f, y + (size - gd_caixa(e)) * 0.5f, size + 8.0f);
}

static int gs_stat_parse_num(const char *s, double *out) {
  if (!s || !s[0]) return 0;
  char *end = NULL;
  double v = strtod(s, &end);
  if (end == s || !isfinite(v)) return 0;
  *out = v;
  return 1;
}

/* Superficies do Match Center (C-01..C-07). Recolhido: cartao opaco com o
 * degrade horizontal azul-noite. Aberto: a sela de vidro, com o mesmo degrade
 * medido nos 1824 px da peca inteira para o corpo e a aba nao terem emenda. */
static unsigned gs_mix_tok(unsigned a, unsigned b, float t, float alfa) {
  unsigned r = 0;
  for (int k = 24; k >= 8; k -= 8) {
    float v = (float)((a >> k) & 255u) * (1.0f - t) + (float)((b >> k) & 255u) * t;
    r |= ((unsigned)(v + 0.5f) & 255u) << k;
  }
  return r | ((unsigned)(alfa * 255.0f + 0.5f) & 255u);
}
static void gs_mc_material(GfxRect card, float raio, float a, float abertura) {
  if (!ajustes_vidro()) {
    gs_cor(card, raio, NV_C_GLASS_SOLID, a);
    if (abertura > 0.01f) gs_anel(card, raio, (float)NV_BORDER_FLOW00_HAIRLINE, NV_C_STROKE_SOFT, a * abertura);
    return;
  }
  if (abertura > 0.01f) {
    static const float P[3] = {0.0f, 0.52f, 1.0f};
    /* #20334B, #192436 e #11141D da prancha, pelos tokens mais proximos. */
    const unsigned C[3] = {gs_mix_tok(NV_C_HOME21_C_223545, NV_C_HOME21_C_1A2647, 0.2f, 1.0f), NV_C_HOME21_C_1A2338, gs_mix_tok(NV_C_HOME21_C_0E1320, NV_C_HOME21_C_131519, 0.5f, 1.0f)};
    const float A[3] = {0.93f, 0.91f, 0.96f};
    float fim = fminf(1.0f, card.w / (1824.0f * GV_MW / 1824.0f)), al = a * abertura, pos[3];
    unsigned cor[3];
    int n = 0;
    plrui_cartao(card, raio, al);
    for (int i = 0; i < 3; i++) {
      if (P[i] < fim - 0.001f) { pos[n] = P[i] / fim; cor[n++] = gs_mix_tok(C[i], C[i], 0.0f, A[i] * al); continue; }
      float q = i ? (fim - P[i - 1]) / (P[i] - P[i - 1]) : 0.0f;
      pos[n] = 1.0f;
      cor[n++] = i ? gs_mix_tok(C[i - 1], C[i], q, (A[i - 1] + (A[i] - A[i - 1]) * q) * al) : gs_mix_tok(C[0], C[0], 0, A[0] * al);
      break;
    }
    gfx_degrade(card, raio, 1, n, pos, cor);
    gs_anel(card, raio, (float)NV_BORDER_FLOW00_HAIRLINE, NV_C_STROKE_SOFT, al);
  }
  if (abertura < 0.99f) {
    static const float pos[3] = {0.0f, 0.55f, 1.0f};
    float al = a * (1.0f - abertura * abertura);
    const unsigned cor[3] = {gs_mix_tok(NV_C_HOME21_C_111D32, 0, 0.0f, al), gs_mix_tok(NV_C_HOME21_C_0E1320, 0, 0.0f, al),
                             gs_mix_tok(NV_C_HOME21_C_171A1F, 0, 0.0f, al)};
    gfx_degrade(card, raio, 1, 3, pos, cor);
  }
}
static void gs_glass_band(GfxRect clip, GfxRect card, float raio, float a, float abertura) {
  GfxRecorteAnt ant = gfx_recorte_dentro(clip.x, clip.y, clip.w, clip.h);
  gs_mc_material(card, raio, a, abertura);
  gfx_recorte_voltar(ant);
}

/* Pilula do Match Center: icone de 24, foco no papel claro (ou no acento, que e
 * o do «Assistir» e o da preferencia «Cor de destaque no foco»). */
static float gs_mc_btn_w(const char *t, const char *icone, float pad, int forte) {
  return ceilf(gd_larg(forte ? GD_BODYL_SEL : GD_BODYL, t)) + pad * 2.0f + ((icone && *icone) ? 34.0f : 0.0f);
}
static void gs_mc_btn(int id, const char *t, const char *icone, float x, float y, float w, unsigned fundo, int acento) {
  float ant = gs_pilula_ico;
  gs_pilula_ico = 24.0f;
  gs_pilula_fx(id, t, icone, 0, x, y, w, 12.0f, 10.0f, fundo, 0, !(acento || ajustes_foco_acento()));
  gs_pilula_ico = ant;
}

static void gs_mc_tab_pill(int id, const char *text, float x, float y, float w, int active, int interactive) {
  const float h = 48.0f, raio = 14.0f;
  GfxRect r = {x, y, w, h};
  int foc = interactive && gv_btn_foc(id);
  unsigned tinta = active ? NV_C_GLASS_FG : NV_C_TEXT_SECONDARY;
  TxtEstilo e = GD_BODYL;
  if (foc && !ajustes_foco_acento()) {
    gd_papel_foco(gv_foco_folha(r), raio, 1.0f);
    tinta = GD_PAPEL_TINTA;
  } else if (foc) {
    plrui_pilula_foco(gv_foco_folha(r), 1.0f);
    tinta = gd_tinta_foco();
    e = GD_BODYL_SEL;
  } else if (active) {
    gs_cor(r, raio, ajustes_vidro() ? NV_C_GLASS_SEG_ON : NV_C_SOLID_SEG_ON, 1.0f);
  }
  float tw = fminf(gd_larg(e, text), w - 16.0f);
  gd_tx(e, text, tinta, x + (w - tw) * 0.5f, y + 11.0f, w - 15.0f);
  if (interactive) {
    ponteiro_alvo(x, y, w, h, point_focus, point_activate, id, 0);
    gv_registra(id, x, y, w, h);
  }
}

static void gs_event_draw_contour(float mx, float my, float sx, float topY, float botY,
                                  float bodyW, float wingBotW, float alpha, float abertura) {
  if (alpha <= 0.005f) return;
  float splitBot = botY - 116.0f;
  float raio = (float)f05_mix(NV_R_CONTAINER, NV_R_ISLAND, abertura);
  int hasBot = wingBotW > bodyW + 4.0f;

  gfx_vidro_camada = 1;
  if (!hasBot) {
    gs_mc_material((GfxRect){mx, my + topY, bodyW * sx, botY - topY}, raio, alpha, abertura);
  } else {
    gs_glass_band((GfxRect){mx - 24.0f, my + topY - 24.0f, bodyW * sx + 48.0f, splitBot - topY + 24.0f},
                  (GfxRect){mx, my + topY, bodyW * sx, botY - topY}, raio, alpha, abertura);
    gs_glass_band((GfxRect){mx - 24.0f, my + splitBot, wingBotW * sx + 48.0f, botY - splitBot + 40.0f},
                  (GfxRect){mx, my + botY - 232.0f, wingBotW * sx, 232.0f}, raio, alpha, abertura);
  }
  gfx_vidro_camada = 0;
}

/* Minuto do jogo («67'», «90'+4'») com o sinal da prancha; devolve o resto do
 * detalhe do provedor («2o tempo») ou NULL se o detalhe nao abre com minuto. */
static const char *gs_mc_minuto(const char *d, char *o, size_t n) {
  size_t k = 0;
  int visto = 0;
  o[0] = 0;
  if (!d || *d < '0' || *d > '9') return NULL;
  while (*d) {
    int q = *d == '\'' ? 1 : (!strncmp(d, "\xe2\x80\xb2", 3) || !strncmp(d, "\xe2\x80\x99", 3)) ? 3 : 0;
    if (q) { visto = 1; d += q; continue; }
    if ((*d >= '0' && *d <= '9') || *d == '+') { if (k + 1 < n) o[k++] = *d; d++; continue; }
    break;
  }
  o[k] = 0;
  if (!visto) { o[0] = 0; return NULL; }
  snprintf(o + k, n - k, "\xe2\x80\xb2");
  while (*d == ' ' || *d == '-' || !strncmp(d, "\xc2\xb7", 2)) d += (unsigned char)*d == 0xc2 ? 2 : 1;
  return d;
}
/* Detalhe do provedor com o sinal de minuto da prancha: «67′ · 2º tempo». */
static const char *gs_detalhe(const EspEvento *e) {
  static char b[4][140];
  static int bi;
  char min[16];
  const char *resto = gs_mc_minuto(e->detalhe, min, sizeof min);
  if (!resto) return e->detalhe;
  bi = (bi + 1) & 3;
  snprintf(b[bi], sizeof b[bi], "%s%s%s", min, resto[0] ? " · " : "", resto);
  return b[bi];
}
static int gs_mc_placar(const EspEvento *e, int *a, int *b) {
  if (e->nParticipantes != 2) return 0;
  char *fa = NULL, *fb = NULL;
  *a = (int)strtol(e->participantes[0].pontos, &fa, 10);
  *b = (int)strtol(e->participantes[1].pontos, &fb, 10);
  return fa != e->participantes[0].pontos && fb != e->participantes[1].pontos;
}
/* Linha de apoio sob o placar: resultado do jogo encerrado, periodo e local. */
static void gs_mc_nota(const EspEvento *e, int spoiler, char *o, size_t n) {
  char min[16];
  const char *resto = gs_mc_minuto(e->detalhe, min, sizeof min);
  o[0] = 0;
  if (e->estado != 0 && spoiler) { snprintf(o, n, "%s", i18n("Placar oculto (Sem spoilers)")); return; }
  if (e->estado == 2) {
    int a, b;
    if (gs_mc_placar(e, &a, &b)) {
      if (a == b) snprintf(o, n, i18n("Fim de jogo · empate em %d a %d"), a, b);
      else snprintf(o, n, i18n("Fim de jogo · %s venceu por %d a %d"),
                    e->participantes[a > b ? 0 : 1].curto[0] ? e->participantes[a > b ? 0 : 1].curto : e->participantes[a > b ? 0 : 1].nome,
                    a > b ? a : b, a > b ? b : a);
    } else snprintf(o, n, "%s", gs_venue[0] ? gs_venue : gs_kickoff);
    return;
  }
  if (e->estado == 1 && resto && resto[0]) snprintf(o, n, "%s%s%s", resto, gs_venue[0] ? " · " : "", gs_venue);
  else if (gs_venue[0]) snprintf(o, n, "%s", gs_venue);
  else snprintf(o, n, "%s", gs_kickoff);
}

static void gs_mc_divisor(float x, float y, float w) {
  gs_cor((GfxRect){x, y, w, 1.0f}, 0.0f, NV_C_GLASS_DIVIDER, 1.0f);
}
/* Linha do Resumo (52 px): hora ou icone, fato e apoio a direita. */
static float gs_mc_resumo_linha(const char *tempo, const char *icone, const char *fato, const char *apoio,
                                float x, float y, float w) {
  float aw = 0.0f;
  if (apoio && *apoio) aw = gs_tx_dir(GD_APOIO, apoio, NV_C_TEXT_SECONDARY, x + w, y + 11.0f, w * 0.46f);
  if (icone) gd_icone(icone, x, y + 11.0f, 22.0f, NV_C_GLASS_FG_88);
  else gd_tx(GD_BODYL, tempo, NV_C_GLASS_FG_88, x, y + 8.0f, 88.0f);
  gd_tx(GD_BODYL, fato, NV_C_GLASS_FG, x + 96.0f, y + 8.0f, w - 96.0f - (aw > 0.0f ? aw + 16.0f : 0.0f));
  gs_mc_divisor(x, y + 47.0f, w);
  return y + 52.0f;
}

static void gs_event_draw_pane(int tab, const EspEvento *e, float x, float y,
                               float w, float h, float alpha, int spoiler, int interactive) {
  if (alpha <= 0.01f || h < 2.0f) return;
  float og = gfx_opacidade_grupo;
  gfx_opacidade_grupo = og * alpha;
  GfxRecorteAnt ant = gfx_recorte_dentro(x - 12.0f, y - 6.0f, w + 24.0f, h + 6.0f);
  int nota = 0;

  if (tab == 0) {
    /* C-02 Resumo: os fatos que o provedor informa, na linha de 52 da prancha. */
    float ry = y;
    char min[16], fato[200], ap[320] = "";
    const char *resto = gs_mc_minuto(e->detalhe, min, sizeof min);
    if (e->estado != 0 && spoiler) {
      ry = gs_mc_resumo_linha("–", NULL, i18n("Placar oculto (Sem spoilers)"), "", x, ry, w);
    } else if (e->estado != 0) {
      const char *st = e->estado == 1 ? i18n("Ao vivo") : i18n("Encerrado");
      const char *per = resto ? resto : (e->estado == 1 ? e->detalhe : "");
      int a, b;
      snprintf(fato, sizeof fato, "%s%s%s", st, per[0] && strcmp(per, st) ? " · " : "", strcmp(per, st) ? per : "");
      if (gs_mc_placar(e, &a, &b)) snprintf(ap, sizeof ap, "%d–%d", a, b);
      ry = gs_mc_resumo_linha(min[0] ? min : "–", NULL, fato, ap, x, ry, w);
    }
    ry = gs_mc_resumo_linha(gs_hora(e->inicio), NULL, i18n("Início"), gs_data(e->inicio), x, ry, w);
    if (e->local[0] || e->cidade[0])
      ry = gs_mc_resumo_linha("", "aj_map-pin", e->local[0] ? e->local : e->cidade, e->local[0] ? e->cidade : "", x, ry, w);
    ap[0] = 0;
    for (int i = 1; i < e->nEmissoras; i++) {
      size_t n = strlen(ap);
      snprintf(ap + n, sizeof ap - n, "%s%s", i > 1 ? " · " : "", e->emissoras[i]);
    }
    const char *em = e->nEmissoras ? e->emissoras[0] : gs_watch_n ? gs_watch[0].name : "";
    if (em[0]) ry = gs_mc_resumo_linha("", "aj_tv", em, ap, x, ry, w);
    (void)ry;
  } else if (tab == 1) {
    /* C-03 Estatisticas: barras pareadas pela soma; ausente nao vira zero. */
    if (e->nParticipantes == 2) {
      const char *n0 = e->participantes[0].curto[0] ? e->participantes[0].curto : e->participantes[0].nome;
      const char *n1 = e->participantes[1].curto[0] ? e->participantes[1].curto : e->participantes[1].nome;
      const char *mid = i18n("Prévia");
      gd_tx(GD_CAP, n0, NV_C_TEXT_SECONDARY, x, y + 6.0f, w * 0.38f);
      gd_tx(GD_CAP, mid, NV_C_TEXT_SECONDARY, x + (w - gd_larg(GD_CAP, mid)) * 0.5f, y + 6.0f, w * 0.24f);
      gs_tx_dir(GD_CAP, n1, NV_C_TEXT_SECONDARY, x + w, y + 6.0f, w * 0.38f);
    }
    int ns = esportes_estatisticas_n(), hide = spoiler && e->estado != 0;
    for (int i = 0; i < ns && i < 3; i++) {
      const EspEstatistica *st = esportes_estatistica_item(i);
      float ry = y + 40.0f + (float)i * 81.0f, barY = ry + 64.0f;
      const char *va = hide ? "–" : (st->casa[0] ? st->casa : "–");
      const char *vb = hide ? "–" : (st->fora[0] ? st->fora : "–");
      float lw = fminf(gd_larg(GD_BODY, st->rotulo), w - 280.0f);
      gd_tx(GD_TITLE, va, NV_C_GLASS_FG, x, ry + 10.0f, 132.0f);
      gd_tx(GD_BODY, st->rotulo, NV_C_TEXT_SECONDARY, x + (w - lw) * 0.5f, ry + 15.0f, w - 278.0f);
      gs_tx_dir(GD_TITLE, vb, NV_C_GLASS_FG, x + w, ry + 10.0f, 132.0f);
      double numA = 0.0, numB = 0.0;
      int okA = !hide && gs_stat_parse_num(st->casa, &numA) && numA >= 0.0;
      int okB = !hide && gs_stat_parse_num(st->fora, &numB) && numB >= 0.0;
      if (okA && okB && numA + numB > 0.0) {
        float wA = (w - 4.0f) * (float)(numA / (numA + numB)), wB = w - 4.0f - wA;
        if (wA > 1.0f) gs_cor((GfxRect){x, barY, wA, 7.0f}, 3.5f, NV_C_HOME21_C_8FB0F0, 1.0f);
        if (wB > 1.0f) {
          GfxRect rb = {x + wA + 4.0f, barY, wB, 7.0f};
          gs_cor(rb, 3.5f, NV_C_GLASS_FG, 1.0f);
          gs_cor(rb, 3.5f, NV_C_CORAL, 0.18f);
        }
      } else gs_cor((GfxRect){x, barY, w, 7.0f}, 3.5f, NV_C_GLASS_DIVIDER, 1.0f);
    }
    if (!ns) {
      gd_tx(GD_BODYL, i18n(e->estado == 0 ? "Aguardando início" : "Nenhum resultado"), NV_C_GLASS_FG_88, x, y + 50.0f, w);
      gd_tx(GD_CAP, gs_kickoff, NV_C_GLASS_FG_66, x, y + 84.0f, w);
    }
  } else if (tab == 2) {
    /* C-04 Tabela: J, SG e Pts somem com «Ocultar placares». */
    int nc = esportes_classificacao_n(), start = 0, fim, linhas = 0;
    const char *grp = "";
    for (int i = 0; i < nc && e->nParticipantes > 0; i++) {
      const EspClassif *it = esportes_classificacao_item(i);
      if ((e->participantes[0].id[0] && !strcmp(it->id, e->participantes[0].id)) ||
          !strcmp(it->nome, e->participantes[0].nome)) { start = i; break; }
    }
    if (nc > 0) grp = esportes_classificacao_item(start)->grupo;
    fim = nc;
    if (grp[0]) {
      int i0 = start;
      while (i0 > 0 && !strcmp(esportes_classificacao_item(i0 - 1)->grupo, grp)) i0--;
      for (fim = i0; fim < nc && !strcmp(esportes_classificacao_item(fim)->grupo, grp); ) fim++;
      if (fim - i0 <= 5) start = i0;
      else { start = start > i0 + 1 ? start - 1 : i0; if (start + 5 > fim) start = fim - 5; }
    } else {
      start = start > 1 ? start - 1 : 0;
      if (start + 5 > nc) start = nc > 5 ? nc - 5 : 0;
    }
    gd_tx(GD_CAP, grp[0] ? grp : i18n("Tabela"), NV_C_GLASS_FG_66, x, y + 4.0f, w - 220.0f);
    if (!spoiler && nc > 0) {
      gd_tx(GD_CAP, i18n("J"), NV_C_GLASS_FG_66, x + w - 212.0f, y + 4.0f, 60.0f);
      gd_tx(GD_CAP, i18n("SG"), NV_C_GLASS_FG_66, x + w - 136.0f, y + 4.0f, 60.0f);
      gd_tx(GD_CAP, i18n("Pts"), NV_C_GLASS_FG_66, x + w - 60.0f, y + 4.0f, 60.0f);
    }
    for (int i = start; i < fim && linhas < 5; i++, linhas++) {
      const EspClassif *it = esportes_classificacao_item(i);
      float ry = y + 31.0f + (float)linhas * 56.0f;
      char d[200];
      snprintf(d, sizeof d, "%d  %s", it->pos > 0 ? it->pos : i + 1, it->nome);
      int joga = 0;
      for (int p = 0; p < e->nParticipantes && p < 2; p++)
        joga |= (e->participantes[p].id[0] && !strcmp(it->id, e->participantes[p].id)) || !strcmp(it->nome, e->participantes[p].nome);
      gd_tx(GD_BODYL, d, joga ? NV_C_GLASS_FG : NV_C_GLASS_FG_88, x, ry + 10.0f, w - 228.0f);
      if (!spoiler) {
        snprintf(d, sizeof d, "%d", it->jogos);
        gd_tx(GD_BODYL, d, NV_C_GLASS_FG, x + w - 212.0f, ry + 10.0f, 64.0f);
        if (it->saldo < 0) snprintf(d, sizeof d, "−%d", -it->saldo);
        else snprintf(d, sizeof d, "%s%d", it->saldo ? "+" : "", it->saldo);
        gd_tx(GD_BODYL, d, NV_C_GLASS_FG, x + w - 136.0f, ry + 10.0f, 70.0f);
        if (it->pontos > 0 || it->jogos > 0) snprintf(d, sizeof d, "%d", it->pontos); else snprintf(d, sizeof d, "–");
        gd_tx(GD_BODYL, d, NV_C_GLASS_FG, x + w - 60.0f, ry + 10.0f, 64.0f);
      }
      gs_mc_divisor(x, ry + 51.0f, w);
    }
    if (nc <= 0)
      gd_tx(GD_BODYL, i18n(esportes_classificacao_carregando() ? "Carregando…" : "Nenhum resultado"), NV_C_GLASS_FG_66, x, y + 41.0f, w);
  } else {
    /* C-05 Transmissao: OK numa linha troca o canal da previa. */
    int show = gs_watch_n > 3 ? 3 : gs_watch_n;
    for (int j = 0; j < show; j++) {
      float ry = y + (float)j * 71.0f;
      int id = GS_MC_CANAL + j, foc = interactive && gv_btn_foc(id);
      GfxRect rr = {x, ry, w, 67.0f};
      unsigned t1 = NV_C_GLASS_FG, t2 = NV_C_TEXT_SECONDARY;
      if (foc) {
        if (ajustes_foco_acento()) { plrui_linha_foco(gv_foco_folha(rr), (float)NV_R_COMPACT, 1.0f); t1 = t2 = gd_tinta_foco(); }
        else { gd_papel_foco(gv_foco_folha(rr), (float)NV_R_COMPACT, 1.0f); t1 = t2 = GD_PAPEL_TINTA; }
      }
      char d[200], num[48] = "";
      int canal = gs_canal_info(gs_watch[j].id, NULL, 0);
      int ativo = gs_watch_active_id[0] && gs_watch_id_match(gs_watch[j].id, gs_watch_active_id);
      int pend = gs_watch_pending_id[0] && gs_watch_id_match(gs_watch[j].id, gs_watch_pending_id);
      if (canal > 0) snprintf(num, sizeof num, i18n("canal %d"), canal);
      snprintf(d, sizeof d, "%s%s%s%s%s", i18n(j == 0 ? "Principal" : "Alternativa"), num[0] ? " · " : "", num,
               gs_canal_quali[0] ? " · " : "", gs_canal_quali);
      gd_icone("aj_tv", x + 20.0f, ry + 22.0f, 24.0f, t1);
      gd_tx(GD_BODYL, gs_watch[j].name, t1, x + 60.0f, ry + 8.0f, w - 260.0f);
      gd_tx(GD_APOIO, d, t2, x + 60.0f, ry + 37.0f, w - 260.0f);
      if (ativo || pend)
        gs_tx_dir(GD_APOIO, i18n(pend ? "Abrindo…" : "Em exibição"), t2, x + w - 20.0f, ry + 23.0f, 180.0f);
      if (interactive) {
        ponteiro_alvo(rr.x, rr.y, rr.w, rr.h, point_focus, point_activate, id, 0);
        gv_registra(id, rr.x, rr.y, rr.w, rr.h);
      }
    }
    if (show) {
      gd_tx(GD_APOIO, i18n("A troca de canal mantém o tempo do jogo"), NV_C_GLASS_FG_66, x, y + (float)show * 71.0f, w);
      nota = show * 71 + 34;
    } else {
      gd_tx(GD_BODYL, e->nEmissoras ? e->emissoras[0] : i18n("Nenhum canal encontrado para este evento"), NV_C_GLASS_FG, x, y + 8.0f, w);
      gd_tx(GD_APOIO, i18n("Abra Onde assistir para escolher ou vincular um canal."), NV_C_GLASS_FG_66, x, y + 40.0f, w);
      nota = 84;
    }
    /* Acoes do jogo sem lugar na faixa da prancha: lista completa de canais,
     * seguir e gravar (so com DVR). */
    if (interactive && alpha > 0.6f) {
      float bx = x, by = y + (float)nota;
      unsigned fundo = ajustes_vidro() ? NV_C_GLASS_CHIP : NV_C_SOLID_CHIP;
      if (gs_watch_n > 3) {
        float bw = gs_mc_btn_w(i18n("Ver canais"), "aj_tv", 20.0f, 0);
        gs_mc_btn(2095, i18n("Ver canais"), "aj_tv", bx, by, bw, fundo, 0);
        bx += bw + 8.0f;
      }
      if (gs_follow_action && e->estado <= 1) {
        const char *ft = i18n(gs_follow_state && gs_follow_state(e) ? "Seguindo" : "Seguir");
        float bw = gs_mc_btn_w(ft, "aj_star", 20.0f, 0);
        gs_mc_btn(2089, ft, "aj_star", bx, by, bw, fundo, 0);
        bx += bw + 8.0f;
      }
      if (gs_dvr_tem_api() && e->estado <= 1) {
        char did[128], dnome[160];
        int sched = gs_dvr_canal(did, sizeof did, dnome, sizeof dnome) && gs_dvr_esta_agendado(did, e->inicio);
        const char *gt = i18n(sched ? "Gravação agendada" : "Gravar jogo");
        gs_mc_btn(2096, gt, "aj_circle-dot", bx, by, gs_mc_btn_w(gt, "aj_circle-dot", 20.0f, 0),
                  sched ? NV_C_GLASS_SEG_ON : fundo, 0);
      }
    }
  }

  gfx_recorte_voltar(ant);
  gfx_opacidade_grupo = og;
}

/* C-06: tres cartoes do pre-jogo (595 x 240, vao de 20). */
static void gs_event_draw_pregame_cards(const EspEvento *e, int sport, float mx, float sx, float alpha, int spoiler, int interactive) {
  if (alpha <= 0.02f) return;
  float og = gfx_opacidade_grupo;
  gfx_opacidade_grupo = og * alpha;
  int vidro = ajustes_vidro();
  float cw = floorf((1824.0f * sx - 40.0f) / 3.0f), passo = (1824.0f * sx - cw) * 0.5f;
  const float cy = 620.0f, ch = 240.0f, raio = (float)NV_R_TILE;
  GfxRect c[3];
  for (int i = 0; i < 3; i++) c[i] = (GfxRect){roundf(mx + passo * (float)i), cy, cw, ch};
  gs_cor(c[0], raio, vidro ? NV_C_HOME21_C_171B23 : NV_C_GLASS_SOLID, 1.0f);
  gs_cor(c[1], raio, vidro ? NV_C_GLASS_ISLAND : NV_C_GLASS_SOLID, 1.0f);
  gs_cor(c[2], raio, vidro ? NV_C_HOME21_C_171A1F : NV_C_GLASS_SOLID, 1.0f);

  char did[128], dnome[160];
  const char *canal = gs_evento_canal(e, did, sizeof did, dnome, sizeof dnome);
  if (!did[0] && gs_watch_n > 0) { snprintf(did, sizeof did, "%s", gs_watch[0].id); canal = gs_watch[0].name; }

  /* 1. Pre-jogo: o que se sabe da hora do jogo e do local. */
  {
    float x = c[0].x + 24.0f, w = c[0].w - 48.0f, y = cy + 76.0f;
    const char *hh = gs_hora(e->inicio);
    float tw = gd_larg(GD_BODYL, hh) + 18.0f;
    unsigned ac = NV_C_ACCENT;
    float ar, ag, ab;
    ajustes_acento(&ar, &ag, &ab);
    ac = ((unsigned)(ar * 255.0f) << 24) | ((unsigned)(ag * 255.0f) << 16) | ((unsigned)(ab * 255.0f) << 8) | 255u;
    gd_tx(GD_TITLE, i18n("Pré-jogo"), NV_C_GLASS_FG, x, cy + 24.0f, w);
    gd_tx(GD_BODYL, hh, ac, x, y, 130.0f);
    gd_tx(GD_BODY, i18n("Início · hora local"), NV_C_TEXT_SECONDARY, x + tw, y + 1.0f, w - tw);
    if (gs_venue[0]) {
      gd_icone("aj_map-pin", x, y + 47.0f, 22.0f, ac);
      gd_tx(GD_BODY, gs_venue, NV_C_TEXT_SECONDARY, x + 40.0f, y + 46.0f, w - 40.0f);
    }

    /* 2. Forma recente, do mais antigo ao mais novo. */
    x = c[1].x + 24.0f; w = c[1].w - 48.0f;
    gd_icone("aj_activity", x, cy + 24.0f, 20.0f, ac);
    gd_tx(GD_BODYL, i18n("Últimos jogos · em ordem cronológica"), NV_C_TEXT_SECONDARY, x + 30.0f, cy + 20.0f, w - 30.0f);
    for (int p = 0; p < e->nParticipantes && p < 2; p++) {
      float ry = cy + 90.0f + (float)p * 86.0f;
      char form[5];
      int nf = spoiler ? 0 : gs_team_recent_form(e->participantes[p].nome, form);
      float bw = nf > 0 ? (float)nf * 48.0f - 10.0f : 24.0f;
      gs_team(&e->participantes[p], sport, x, ry, 44.0f);
      gd_tx(GD_BODYL, e->participantes[p].nome, NV_C_GLASS_FG, x + 54.0f, ry + 9.0f, w - 54.0f - bw - 10.0f);
      if (nf > 0) gs_draw_form_badges(form, nf, x + w - bw, ry + 3.0f, 38.0f, 10.0f, (float)NV_R_COMPACT);
      else if (!spoiler) gs_tx_dir(GD_BODYL, "—", NV_C_GLASS_FG_66, x + w, ry + 9.0f, 40.0f);
    }

    /* 3. Onde assistir. */
    x = c[2].x + 24.0f; w = c[2].w - 48.0f;
    gd_icone("aj_tv", x, cy + 24.0f, 20.0f, ac);
    gd_tx(GD_BODYL, i18n("Onde assistir"), NV_C_TEXT_SECONDARY, x + 30.0f, cy + 20.0f, w - 30.0f);
    if (canal[0]) {
      char t[240], num[48] = "";
      int nc = did[0] ? gs_canal_info(did, NULL, 0) : 0;
      if (nc > 0) snprintf(num, sizeof num, i18n("canal %d"), nc);
      snprintf(t, sizeof t, "%s%s%s", canal, num[0] ? " · " : "", num);
      gd_tx(GD_TITLE, t, NV_C_GLASS_FG, x, cy + 55.0f, w);
      snprintf(t, sizeof t, "%s · %s%s%s", gs_dia(e->inicio), hh, nc > 0 && gs_canal_quali[0] ? " · " : "", nc > 0 ? gs_canal_quali : "");
      gd_tx(GD_CAP, t, NV_C_TEXT_SECONDARY, x, cy + 99.0f, w);
    } else {
      gd_tx(GD_BODYL, i18n("Nenhum canal encontrado para este evento"), NV_C_GLASS_FG, x, cy + 58.0f, w);
    }
    if (interactive && alpha > 0.7f) {
      const char *t = i18n("Ver canais");
      float tw2 = gd_larg(GD_CAP, t), bw = ceilf(tw2) + 36.0f;
      GfxRect b = {x, cy + 127.0f, bw, GS_PILULA_H};
      int foc = gv_btn_foc(2095);
      unsigned tinta = NV_C_GLASS_FG;
      if (foc && ajustes_foco_acento()) { plrui_pilula_foco(gv_foco_folha(b), 1.0f); tinta = gd_tinta_foco(); }
      else if (foc) { gd_papel_foco(gv_foco_folha(b), b.h * 0.5f, 1.0f); tinta = GD_PAPEL_TINTA; }
      else gs_cor(b, b.h * 0.5f, vidro ? NV_C_SURFACE : NV_C_SOLID_CHIP, 1.0f);
      gd_tx(GD_CAP, t, tinta, b.x + 18.0f, b.y + 19.0f, bw);
      ponteiro_alvo(b.x, b.y, b.w, b.h, point_focus, point_activate, 2095, 0);
      gv_registra(2095, b.x, b.y, b.w, b.h);
    }
  }
  gfx_opacidade_grupo = og;
}

/* «‹ Esportes» em pilula e o titulo da pagina ao lado; devolve o fim do titulo. */
static float gs_trilha_pilula(const char *t, float y) {
  const char *o = i18n("Esportes");
  float tw = gd_larg(GD_BODY, o), w = ceilf(tw) + 72.0f;
  GfxRect r = {GV_MX, y, w, GS_PILULA_H};
  int foc = gv_btn_foc(2020);
  unsigned tinta = NV_C_GLASS_FG;
  if (foc && ajustes_foco_acento()) { plrui_pilula_foco(gv_foco_folha(r), 1.0f); tinta = gd_tinta_foco(); }
  else if (foc) { gd_papel_foco(gv_foco_folha(r), 28.0f, 1.0f); tinta = GD_PAPEL_TINTA; }
  else gs_cor(r, 28.0f, ajustes_vidro() ? NV_C_GLASS_KEY : NV_C_SOLID_CHIP, 1.0f);
  gd_icone("pl_chevron-left", r.x + 18.0f, r.y + 16.0f, 24.0f, tinta);
  gd_tx(GD_BODY, o, tinta, r.x + 52.0f, r.y + 16.0f, tw + 8.0f);
  float fim = r.x + w + 24.0f;
  fim += gd_tx(GD_TITLE, t, NV_C_GLASS_FG, fim, r.y + 11.0f, 700.0f);
  ponteiro_alvo(r.x, r.y, r.w, r.h, point_focus, point_activate, 2020, 0);
  gv_registra(2020, r.x, r.y, r.w, r.h);
  return fim;
}
/* Trilha de volta: discreta no jogo ao vivo e encerrado, em pilula no futuro. */
static void gs_mc_trilha(int fut) {
  const char *o = i18n("Esportes"), *t = i18n("Match Center");
  if (fut) { gs_trilha_pilula(t, 115.0f); return; }
  float tw = gd_larg(GD_BODYL, o);
  GfxRect r = {GV_MX - 14.0f, 96.0f, tw + 62.0f, 42.0f};
  int foc = gv_btn_foc(2020);
  unsigned tinta = NV_C_GLASS_FG_66;
  if (foc && ajustes_foco_acento()) { plrui_pilula_foco(gv_foco_folha(r), 1.0f); tinta = gd_tinta_foco(); }
  else if (foc) { gd_papel_foco(gv_foco_folha(r), 21.0f, 1.0f); tinta = GD_PAPEL_TINTA; }
  gd_icone("pl_chevron-left", GV_MX, 107.0f, 20.0f, tinta);
  gd_tx(GD_BODYL, o, tinta, GV_MX + 32.0f, 104.0f, tw + 8.0f);
  gd_tx(GD_TITLE, t, NV_C_GLASS_FG, GV_MX + 32.0f + ceilf(tw) + 12.0f, 100.0f, 700.0f);
  ponteiro_alvo(r.x, r.y, r.w, r.h, point_focus, point_activate, 2020, 0);
  gv_registra(2020, r.x, r.y, r.w, r.h);
}

/* Placar, relogio e acoes sobre a superficie, do recolhido (t=0) ao aberto. */
static void gs_mc_copia(const EspEvento *e, int sport, int spoiler, float mx, float topo, float base,
                        float t, float alfaVidro, float alfaDet, int tabsActive, int exiting) {
  int fut = gs_mc_ramo_futuro;
  /* O arranjo do placar assenta antes da caixa (T1, 100 ms): ja esta em uma
   * linha quando o painel chega a 60% do curso. */
  float k = f05_sat((double)t / 0.6);
  k = k * k * (3.0f - 2.0f * k);
  float x = mx + 28.0f, larg = (float)f05_mix(612.0, 808.0, t);
  /* A coluna acompanha a borda do video e as linhas ficam mais juntas enquanto
   * a caixa ainda cresce (T1, 100 ms). */
  float aperto = k * (1.0f - t);
  float f = fut ? 1.0f : 0.0f;
#define GS_M(vivo, futuro, sela) ((float)f05_mix((double)((vivo) * (1.0f - f) + (futuro) * f), (sela), k))
  char buf[320], min[16], did[128], dnome[160];
  const char *canal = NULL;
  if (gs_watch_active_id[0])
    for (int j = 0; j < gs_watch_n; j++)
      if (gs_watch_id_match(gs_watch[j].id, gs_watch_active_id)) { canal = gs_watch[j].name; break; }
  if (!canal) canal = gs_evento_canal(e, did, sizeof did, dnome, sizeof dnome);
  if (!canal[0] && gs_watch_n) canal = gs_watch[0].name;

  /* Estado e relogio. */
  float ey = topo + GS_M(63.0f, 25.0f, 28.0);
  unsigned corEst = NV_C_GLASS_FG_88;
  gs_mc_minuto(e->detalhe, min, sizeof min);
  if (e->estado == 1) {
    const char *rel = spoiler ? "" : min[0] ? min : e->detalhe;
    snprintf(buf, sizeof buf, "%s%s%s", i18n("Ao vivo"), rel[0] ? " · " : "", rel);
    gfx_icone((GfxRect){x, ey + 4.0f, 20.0f, 20.0f}, "aj_radio", GFX_TOK_RGB(NV_C_STATUS_RED),
              gv_reduzir_movimento() ? 1.0f : (0.75f + 0.25f * sinf(SDL_GetTicks() * 0.004f)));
    corEst = NV_C_GLASS_FG;
  } else if (e->estado == 0) {
    char dt[64];
    snprintf(dt, sizeof dt, "%s", gs_data(e->inicio));
    if (ajustes_idioma() == IDIOMA_PT && dt[0] >= 'A' && dt[0] <= 'Z') dt[0] = (char)(dt[0] + 32);
    snprintf(buf, sizeof buf, "%s · %s", i18n("Em breve"), dt);
    gd_icone("aj_calendar", x, ey + 4.0f, 20.0f, NV_C_TEXT_SECONDARY);
    corEst = NV_C_TEXT_SECONDARY;
  } else {
    snprintf(buf, sizeof buf, "%s%s%s", i18n("Encerrado"), min[0] && !spoiler ? " · " : "", spoiler ? "" : min);
    gd_icone("aj_radio", x, ey + 4.0f, 20.0f, NV_C_GLASS_FG_66);
  }
  float ew = gd_tx(GD_BODYL, buf, corEst, x + 28.0f, ey, larg - 28.0f);
  snprintf(buf, sizeof buf, "%s%s%s", e->liga, canal[0] ? " · " : "", canal);
  float lx = (float)f05_mix(x, x + 28.0f + ew + 17.0f, k);
  gd_tx(GD_CAP, buf, NV_C_TEXT_SECONDARY, lx, topo + GS_M(98.0f, 60.0f, 32.0), x + larg - lx);

  /* Placar: duas linhas no cartao, uma so na sela. */
  float lado = GS_M(56.0f, 48.0f, 44.0);
  if (e->nParticipantes == 2) {
    for (int p = 0; p < 2; p++) {
      float col = (larg - 24.0f) * 0.5f, tx = x + (p ? (col + 24.0f) * k : 0.0f);
      float ty = topo + (p ? GS_M(243.0f, 161.0f, 83.0) : GS_M(149.0f, 95.0f, 83.0)) - aperto * 22.0f;
      float tw = (float)f05_mix(larg, col, k);
      TxtEstilo ne = k > 0.5f ? GD_BODYL : GD_TITLE;
      const EspParticipante *q = &e->participantes[p];
      const char *pt = e->estado == 0 ? "" : spoiler ? "–" : q->pontos[0] ? q->pontos : "0";
      float pw = 0.0f;
      gs_team(q, sport, tx, ty, lado);
      if (pt[0]) pw = gs_tx_dir(TXT_VOD_52B, pt, NV_C_GLASS_FG, tx + tw, ty + (lado - 63.0f) * 0.5f, 160.0f) + 12.0f;
      float nx = tx + lado + (float)f05_mix(14.0, 12.0, k);
      const char *nome = k > 0.5f && q->curto[0] && gd_larg(ne, q->nome) > tx + tw - pw - nx ? q->curto : q->nome;
      gd_tx(ne, nome, NV_C_GLASS_FG, nx, ty + (lado - gd_caixa(ne)) * 0.5f, tx + tw - pw - nx);
    }
  } else gd_tx(k > 0.5f ? GD_BODYL : GD_TITLE, e->nome, NV_C_GLASS_FG, x, topo + GS_M(172.0f, 114.0f, 91.0), larg);

  /* Hora do jogo (futuro recolhido) ou a nota do placar. */
  float og = gfx_opacidade_grupo, na = fut ? fmaxf(0.0f, t * 2.0f - 1.0f) : 1.0f;
  if (fut && t < 0.5f) {
    gfx_opacidade_grupo = og * (1.0f - t * 2.0f);
    gd_tx(TXT_VOD_52B, gs_hora(e->inicio), NV_C_GLASS_FG, x, topo + 222.0f, 400.0f);
  }
  if (na > 0.01f) {
    gfx_opacidade_grupo = og * na;
    if (e->estado == 0) snprintf(buf, sizeof buf, "%s%s%s", gs_hora(e->inicio), gs_venue[0] ? " · " : "", gs_venue);
    else gs_mc_nota(e, spoiler, buf, sizeof buf);
    gd_tx(GD_CAP, buf, NV_C_TEXT_SECONDARY, x, topo + GS_M(331.0f, 240.0f, 155.0) - aperto * 31.0f, larg);
  }
  gfx_opacidade_grupo = og;

  /* Abas e conteudo: alfa do T1 e troca instantanea (T3). */
  float acoes = base - (float)f05_mix(fut ? 76.0 : 114.0, 82.0, k);
  if (alfaDet > 0.02f && t > 0.13f) {
    static const char *const tabs[4] = {"Resumo", "Estatísticas", "Tabela", "Transmissão"};
    float dy = topo + 190.0f - aperto * 47.0f, tab = (larg - 24.0f) * 0.25f;
    gfx_opacidade_grupo = og * alfaDet;
    for (int i = 0; i < 4; i++)
      gs_mc_tab_pill(2090 + i, i18n(tabs[i]), x + (float)i * (tab + 8.0f), dy, tab, gs_tab == i, tabsActive);
    gs_event_draw_pane(gs_tab, e, x, dy + 64.0f, larg, acoes - 4.0f - (dy + 64.0f), 1.0f, spoiler, !exiting && tabsActive);
    gfx_opacidade_grupo = og;
  }
  (void)alfaVidro;

  int aberto = gs_mc_fase == GS_MC_T0B || (gs_mc_fase == GS_MC_T12 && gs_morph_rampa.alvo == 1);
  const char *det = i18n(aberto ? "Recolher" : "Detalhes"), *ic = aberto ? "aj_chevron-up" : NULL;
  unsigned chip = ajustes_vidro() ? NV_C_GLASS_CHIP : NV_C_SOLID_CHIP;
  float ax = x, bw;
  /* As acoes trocam de rotulo no meio do caminho: baixam e voltam com as abas. */
  gfx_opacidade_grupo = og * fmaxf(alfaDet, 1.0f - fminf(1.0f, t * 2.0f));
  if (e->estado == 0 && e->inicio > time(NULL)) {
    const char *rt = i18n(gs_event_reminder_idx(e) >= 0 ? "Lembrete ativo" : "Lembrar");
    bw = gs_mc_btn_w(rt, "aj_bell", 20.0f, 0);
    gs_mc_btn(2088, rt, "aj_bell", ax, acoes, bw, chip, 0);
    ax += bw + 4.0f;
  } else if (e->estado != 2) {
    int tem = gs_watch_n > 0;
    const char *wt = i18n(tem ? "Assistir" : "Onde assistir"), *wi = tem ? "aj_play" : "aj_tv";
    bw = gs_mc_btn_w(wt, wi, 20.0f, !aberto);
    gs_mc_btn(tem ? 2080 : 2095, wt, wi, ax, acoes, bw, chip, 1);
    ax += bw + 4.0f;
  }
  bw = gs_mc_btn_w(det, ic, e->estado == 2 && !aberto ? 24.0f : 12.0f, 0);
  gs_mc_btn(2094, det, ic, ax, acoes, bw, 0, 0);
  gfx_opacidade_grupo = og;
#undef GS_M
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
  float topY, botY, bodyW, wingBotW, detailsH;
  gs_mc_vidro_geo_atual(&topY, &botY, &bodyW, &wingBotW, &detailsH);
  float t = fmaxf(0.0f, fminf(1.0f, detailsH / 300.0f));

  gfx_opacidade_grupo = og * vidroAlpha;
  gs_mc_trilha(gs_mc_ramo_futuro);

  /* 1. Superficie sob a camada persistente do video. */
  gs_event_draw_contour(mx, my, sx, topY, botY, bodyW, wingBotW, vidroAlpha, t);

  /* 2. Placar, abas e acoes na regiao esquerda. */
  gs_mc_copia(e, sport, spoiler, mx, my + topY, my + botY, t, vidroAlpha, detailsAlpha, tabsActive, exiting);

  /* Future C-06 bottom 3 pre-game cards (visible while collapsed) */
  if (gs_mc_ramo_futuro && t < 0.95f) {
    gs_event_draw_pregame_cards(e, sport, mx, sx, vidroAlpha * (1.0f - t), spoiler, !exiting && t < 0.25f);
  }

  /* 3. Persistent 16:9 / cover video layer drawn strictly ABOVE glass */
  gfx_opacidade_grupo = og;
  {
    GfxRect film = gs_evento_video_rect_atual();
    float raio = (float)f05_mix(NV_R_CONTAINER, NV_R_ISLAND_MODAL, t);
    /* Sombra do video sobre a superficie (0 16 40, preto 40%). */
    if (!gs_mc_ramo_futuro || t > 0.01f)
      gfx_sombra_caixa_sob(film, raio, 0.0f, 16.0f, 40.0f, gs_mc_ramo_futuro ? (unsigned)(102.0f * t) : 102u, 1.0f);
    gs_preview_c06 = gs_mc_ramo_futuro ? 1.0f - t : 0.0f;
    gs_preview_veu = 1;
    gs_preview_desenhar(film, e, sport, 1.0f, raio, 2, 1, 0);
    gs_preview_veu = 0;
    gs_preview_c06 = 0.0f;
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
