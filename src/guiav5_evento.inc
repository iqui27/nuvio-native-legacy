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

/* O jogo ocupa a tela inteira nos dois estados (22/12); so a abertura e a saida
 * vao do cartao de origem ate ela. Espaco local do Match Center: origem em (48, 144). */
static GfxRect gs_match_video_rect_local(float t) { (void)t; return (GfxRect){-48.0f, -144.0f, NV_TELA_W, NV_TELA_H}; }
static GfxRect gs_match_video_rect_futuro_local(float t) { return gs_match_video_rect_local(t); }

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
      if (focus == 2094 && gs_morph_rampa.alvo) { focus = 2090 + gs_tab; }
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

static int aq_choque(const char *canal, const char *nome, const char *titulo, time_t ini, time_t fim);
static int aq_jogo(const EspEvento *e, const char *canal, const char *nome);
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
    if (aq_choque(cid, cnome, gs_selected.nome, gs_selected.inicio, fim)) return;
    int ok = dvr_agendar(cid, cnome, gs_selected.nome, gs_selected.inicio, fim, 0);
    glem_aviso_curto(i18n(ok ? "Gravação agendada" : "Não foi possível salvar"));
  }
}

/* D-16: o botao Gravar pergunta se e so o jogo, o time ou o campeonato. */
static void gr_abrir_jogo(const EspEvento *e);
static void gs_gravar(void) {
  char cid[128], cnome[160];
  int ja = gs_dvr_canal(cid, sizeof cid, cnome, sizeof cnome) && gs_dvr_esta_agendado(cid, gs_selected.inicio);
  if (!ja && dvr_suportado(NULL, 0) && layout_tv_ativo() && gs_selected.nParticipantes == 2) gr_abrir_jogo(&gs_selected);
  else gs_dvr_alternar();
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

static unsigned gs_mix_tok(unsigned a, unsigned b, float t, float alfa) {
  unsigned r = 0;
  for (int k = 24; k >= 8; k -= 8) {
    float v = (float)((a >> k) & 255u) * (1.0f - t) + (float)((b >> k) & 255u) * t;
    r |= ((unsigned)(v + 0.5f) & 255u) << k;
  }
  return r | ((unsigned)(alfa * 255.0f + 0.5f) & 255u);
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

/* «‹ Esportes» em pilula e o titulo da pagina ao lado; devolve o fim do titulo. */
static float gs_trilha_pilula(const char *t, float y) {
  const char *o = i18n("Esportes");
  float tw = gd_larg(GD_BODY, o), w = ceilf(tw) + 72.0f;
  GfxRect r = {GV_MX, y, w, GS_PILULA_H};
  float f = gv_ff(2020);
  if (f < 1.0f) gs_cor(r, 28.0f, ajustes_vidro() ? NV_C_GLASS_KEY : NV_C_SOLID_CHIP, 1.0f);
  unsigned tinta = gs_foco_placa(r, 28.0f, f, 1, NV_C_GLASS_FG);
  gd_icone("pl_chevron-left", r.x + 18.0f, r.y + 16.0f, 24.0f, tinta);
  gd_tx(GD_BODY, o, tinta, r.x + 52.0f, r.y + 16.0f, tw + 8.0f);
  float fim = r.x + w + 24.0f;
  fim += gd_tx(GD_TITLE, t, NV_C_GLASS_FG, fim, r.y + 11.0f, 700.0f);
  ponteiro_alvo(r.x, r.y, r.w, r.h, point_focus, point_activate, 2020, 0);
  gv_registra(2020, r.x, r.y, r.w, r.h);
  return fim;
}
#include "guiav5_jogo.inc"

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
