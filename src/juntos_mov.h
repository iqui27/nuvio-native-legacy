/* Fluxo 10 (Assistir Juntos): oraculo de tempo/input e curvas M1-M15.
 * C99 puro, sem SDL e sem estado global: tempo monotonico em milissegundos.
 * Port 1:1 de motion_f10.h + contratos M1-M15 (motion-contratos-fluxo10.md).
 */
#ifndef NV_JUNTOS_MOV_H
#define NV_JUNTOS_MOV_H

#ifndef F10_MOTION_H
#define F10_MOTION_H
#endif

#include <math.h>
#include <stdint.h>

#define F10_PI 3.14159265358979323846

/* ---- Oraculo base (motion_f10.h, 1:1) ------------------------------------ */
enum { F10_OPEN = 320, F10_CLOSE = 180, F10_FADE = 120, F10_HOLD = 500 };

typedef struct {
  double g;
  double body;
  int focus;
  int input;
} F10Frame;

static inline double f10_unit(double x) {
  return fmax(0.0, fmin(x, 1.0));
}

static inline F10Frame f10_open(double ms, int reduced) {
  double t = f10_unit(ms / (reduced ? (double)F10_FADE : (double)F10_OPEN));
  /* Quartica: chega cedo sem o arranque da exponencial, que cobria a tela em
   * dois quadros. O corpo aceita tecla a partir da metade, no mesmo quadro 7. */
  double u = 1.0 - t;
  double g = (reduced || t >= 1.0) ? t : 1.0 - u * u * u * u;
  double a = reduced ? g : f10_unit((g - 0.6) / 0.4);
  int ready = a >= 0.5;
  return (F10Frame){ g, a, ready, ready };
}

/* focus na saida refere-se a origem. Em reduzido, g so controla o veu. */
static inline F10Frame f10_close(double ms, double start, int reduced) {
  start = f10_unit(start);
  double duration = (start == 0.0) ? 0.0 : (reduced ? (double)F10_FADE : (double)F10_CLOSE * start);
  double t = (duration > 0.0) ? f10_unit(ms / duration) : 1.0;
  /* Sai e chega macio: o cubo soltava um terco da caixa no ultimo quadro. */
  double g = start * (1.0 - (reduced ? t : t * t * (3.0 - 2.0 * t)));
  return (F10Frame){ g, reduced ? g : f10_unit((g - 0.6) / 0.4), g <= start * 0.5, t >= 1.0 };
}

static inline uint64_t f10_seconds(uint64_t deadline, uint64_t now) {
  return deadline > now ? 1u + (deadline - now - 1u) / 1000u : 0u;
}

typedef enum { F10_NONE = 0, F10_SHORT, F10_TRAY } F10Action;

typedef struct {
  uint64_t down;
  int active;
} F10Press;

static inline void f10_down(F10Press *p, uint64_t now, int repeat) {
  if (!repeat && !p->active) *p = (F10Press){ now, 1 };
}

/* Chamar em tick e key-up. Cancelar com active=0 (ou f10_press_cancel) ao perder foco. */
static inline F10Action f10_press(F10Press *p, uint64_t now, int up) {
  if (!p->active || now < p->down) return F10_NONE;
  int held = (now - p->down) >= (uint64_t)F10_HOLD;
  if (!held && !up) return F10_NONE;
  p->active = 0;
  return held ? F10_TRAY : F10_SHORT;
}

static inline void f10_press_cancel(F10Press *p) {
  if (p) p->active = 0;
}

/* ---- Constantes de geometria, veu e tempo M1-M15 (1920x1080) ------------- */
enum {
  F10_M3_TOTAL_MS        = 860,
  F10_M3_ARRIVE_MS       = 600,
  F10_M3_LIGHT_DELAY_MS  = 160,
  F10_M3_LIGHT_DUR_MS    = 700,
  F10_M4_HALF_MS         = 110,
  F10_M5_ENTER_MS        = 320,
  F10_M5_DIGIT_DELAY_MS  = 100,
  F10_M5_DIGIT_DUR_MS    = 220,
  F10_M5_SWAP_HALF_MS    = 110,
  F10_M5_EXIT_CONTENT_MS = 160,
  F10_M5_EXIT_VEIL_MS    = 320,
  F10_M7_FADE_MS         = 220,
  F10_M7_MAX_LINES       = 3,
  F10_M7_LIFE_REACT_MS   = 2500,
  F10_M7_LIFE_PHRASE_MS  = 3500,
  F10_M7_LIFE_CHAT_MS    = 4000,
  F10_M8_RECOIL_MS       = 120,
  F10_M10_PERIOD_MS      = 1100,
  F10_M10_RESOLVE_MS     = 220,
  F10_M10_ICON_START_MS  = 110,
  F10_M14_MS             = 320
};

#define F10_VEIL_GLASS_LOBBY     0.30
#define F10_VEIL_GLASS_COUNTDOWN 0.60
#define F10_VEIL_GLASS_PLAYER    0.45
#define F10_VEIL_SOLID           0.42
#define F10_M3_DROP_DY           20.0
#define F10_M4_SHIFT_DY          12.0
#define F10_M5_DROP_ALPHA        0.40
#define F10_M6_K                 4.5
#define F10_M6_SETTLE_EPS        0.01
#define F10_M7_ENTER_DX          24.0
#define F10_M7_STEP_Y            52.0
#define F10_M7_SPRING_K          25.0
#define F10_M7_Y_CLOSED          131.0
#define F10_M7_Y_TRAY            147.0
#define F10_M10_ARC_TURNS        0.25
#define F10_M12_SCALE            1.05
#define F10_M12_LIFT_PX          8.0
#define F10_M12_K                25.0
#define F10_M13_SCALE_MAX        1.04
#define F10_M13_TAU_S            9.0

typedef struct {
  double x;
  double y;
  double w;
  double h;
} F10Rect;

/* A capsula do relogio (relogiocap.h; juntosui_player.inc confere os numeros). O
 * aviso e a capsula alargada: mesmo topo, mesma altura. */
static inline F10Rect f10_rect_island_rest(void)    { return (F10Rect){ 1717.0,  35.0,  155.0,   56.0 }; }
static inline F10Rect f10_rect_lobby(void)          { return (F10Rect){ 1112.0,  31.0,  760.0,  497.0 }; }
static inline F10Rect f10_rect_ajustes(void)        { return (F10Rect){ 1232.0,  31.0,  640.0,  488.0 }; }
static inline F10Rect f10_rect_painel(void)         { return (F10Rect){ 1112.0,  31.0,  760.0,  842.0 }; }
static inline F10Rect f10_rect_painel_erro(void)    { return (F10Rect){ 1112.0,  31.0,  760.0,  879.0 }; }
static inline F10Rect f10_rect_aviso_erro(void)     { return (F10Rect){ 1367.0,  35.0,  505.0,   56.0 }; }
static inline F10Rect f10_rect_fontes(void)         { return (F10Rect){ 1112.0,  31.0,  760.0, 1001.0 }; }
static inline F10Rect f10_rect_pergunta(void)       { return (F10Rect){  540.0, 399.0,  840.0,  283.0 }; }
static inline F10Rect f10_rect_trava(void)          { return (F10Rect){  540.0, 276.0,  840.0,  529.0 }; }
static inline F10Rect f10_rect_n05(void)            { return (F10Rect){ 1419.0,  35.0,  453.0,   56.0 }; }
static inline F10Rect f10_rect_opcoes(void)         { return (F10Rect){ 1232.0,  31.0,  640.0,  998.0 }; }
static inline F10Rect f10_rect_regua(int infantil) {
  return infantil ? (F10Rect){ 1200.0, 31.0, 672.0, 80.0 }
                  : (F10Rect){  672.0, 31.0, 1200.0, 80.0 };
}
static inline F10Rect f10_rect_detalhe_capsula(void){ return (F10Rect){ 1717.0,  35.0,  155.0,   56.0 }; }
static inline F10Rect f10_rect_t39_aviso(void)      { return (F10Rect){ 1472.0,  35.0,  400.0,   56.0 }; }

/* ---- Curvas puras compartilhadas ----------------------------------------- */
static inline double f10_lerp(double a, double b, double t) {
  return a + (b - a) * t;
}

static inline double f10_smoothstep(double t) {
  t = f10_unit(t);
  return t * t * (3.0 - 2.0 * t);
}

static inline double f10_ease_out3(double t) {
  t = 1.0 - f10_unit(t);
  return 1.0 - t * t * t;
}

static inline double f10_spring(double cur, double target, double dt_s, double k, int reduced) {
  if (reduced) return target;
  if (dt_s <= 0.0 || k <= 0.0) return cur;
  return target + (cur - target) * exp(-k * dt_s);
}

static inline F10Rect f10_rect_lerp(F10Rect a, F10Rect b, double g) {
  g = f10_unit(g);
  return (F10Rect){
    f10_lerp(a.x, b.x, g),
    f10_lerp(a.y, b.y, g),
    f10_lerp(a.w, b.w, g),
    f10_lerp(a.h, b.h, g)
  };
}

/* ---- Controlador reversivel de superficie (M1a..d, M2, M8, M9, M15) ------ */
typedef struct {
  int active;
  int open;
  double start_g;
  uint64_t t0;
  F10Frame last;
  int reduced;   /* politica da ultima avaliacao, para reabrir do ponto certo */
} F10Surface;

static inline void f10_surf_reset(F10Surface *s) {
  if (!s) return;
  *s = (F10Surface){ 0, 0, 0.0, 0u, { 0.0, 0.0, 0, 1 }, 0 };
}

static inline F10Frame f10_surf_eval(F10Surface *s, uint64_t now, int reduced) {
  double ms;
  F10Frame fr;
  if (!s || !s->active) {
    return (F10Frame){ 0.0, 0.0, 1, 1 };
  }
  s->reduced = reduced;
  ms = (now >= s->t0) ? (double)(now - s->t0) : 0.0;
  if (s->open) {
    fr = f10_open(ms, reduced);
  } else {
    fr = f10_close(ms, s->start_g, reduced);
    if (fr.input && fr.g <= 0.0) {
      s->active = 0;
      s->start_g = 0.0;
    }
  }
  s->last = fr;
  return fr;
}

/* Reabrir no meio do fechamento continua do tamanho que esta na tela. */
static inline void f10_surf_open(F10Surface *s, uint64_t now) {
  double g, ms = 0.0;
  if (!s) return;
  if (s->active && !s->open) {
    g = f10_surf_eval(s, now, s->reduced).g;
    ms = s->reduced ? g * (double)F10_FADE : (1.0 - sqrt(sqrt(1.0 - f10_unit(g)))) * (double)F10_OPEN;
  }
  s->active = 1;
  s->open = 1;
  s->start_g = 1.0;
  s->t0 = now - (uint64_t)fmin(ms, (double)now);
  s->last = f10_open(ms, s->reduced);
}

/* Reversao continua (ex.: Back em q4): parte exatamente de g atual sem salto. */
static inline F10Frame f10_surf_close(F10Surface *s, uint64_t now, int reduced) {
  F10Frame cur;
  if (!s || !s->active) {
    return (F10Frame){ 0.0, 0.0, 1, 1 };
  }
  cur = f10_surf_eval(s, now, reduced);
  s->open = 0;
  s->start_g = cur.g;
  s->t0 = now;
  s->last = f10_close(0.0, s->start_g, reduced);
  if (s->start_g <= 0.0) s->active = 0;
  return s->last;
}

/* ---- M1a..d & M2: geometria e veu ---------------------------------------- */
static inline F10Rect f10_m1_rect(F10Rect origin, F10Rect dest, double g, int reduced) {
  return reduced ? dest : f10_rect_lerp(origin, dest, g);
}

static inline double f10_m1_veil(double g, int vidro, int over_player) {
  double v = vidro ? (over_player ? F10_VEIL_GLASS_PLAYER : F10_VEIL_SOLID) : F10_VEIL_SOLID;
  return f10_unit(g) * v;
}

typedef struct {
  F10Rect rect;
  double veil;
  double body;
  int focus;
  int input;
} F10M1dPose;

/* M1d: L-12 (760x497) -> L-13 Fontes (760x1001): h = 497 + 504 * g. */
static inline F10M1dPose f10_m1d_pose(F10Frame fr, int vidro, int reduced) {
  double g = f10_unit(fr.g);
  double h = reduced ? 1001.0 : (497.0 + 504.0 * g);
  double v = vidro ? F10_VEIL_GLASS_PLAYER : F10_VEIL_SOLID;
  return (F10M1dPose){
    { 1112.0, 31.0, 760.0, h },
    g * v,
    fr.body,
    fr.focus,
    fr.input
  };
}

typedef struct {
  F10Rect rect;
  double veil;
  double body;
  int focus;
  int input;
} F10M2Pose;

/* M2: Pergunta (L-04, P-05..P-07) nasce da caixa do relogio ate o centro. */
static inline F10M2Pose f10_m2_pose(F10Rect origin, F10Rect dest, F10Frame fr,
                                    int vidro, int over_player, int reduced) {
  return (F10M2Pose){
    f10_m1_rect(origin, dest, fr.g, reduced),
    f10_m1_veil(fr.g, vidro, over_player),
    fr.body,
    fr.focus,
    fr.input
  };
}

/* ---- M3: Chegada e saida de lugar (860 ms, reversivel) ------------------- */
typedef struct {
  double t_ms;
  int present;
} F10SeatAnim;

typedef struct {
  double dy;
  double alpha;
  double light;
  double avatar_scale;
} F10SeatPose;

static inline void f10_m3_step(F10SeatAnim *s, double dt_ms, int present, int reduced) {
  double lim = reduced ? (double)F10_FADE : (double)F10_M3_TOTAL_MS;
  if (!s) return;
  s->present = present ? 1 : 0;
  if (dt_ms < 0.0) dt_ms = 0.0;
  if (s->present) {
    s->t_ms += dt_ms;
    if (s->t_ms > lim) s->t_ms = lim;
  } else {
    s->t_ms -= dt_ms;
    if (s->t_ms < 0.0) s->t_ms = 0.0;
  }
}

static inline F10SeatPose f10_m3_eval(const F10SeatAnim *s, int reduced) {
  if (!s) return (F10SeatPose){ 0.0, 0.0, 0.0, 1.0 };
  if (reduced) {
    double a = f10_unit(s->t_ms / (double)F10_FADE);
    return (F10SeatPose){ 0.0, a, a, 1.0 };
  }
  double arrive = f10_ease_out3(s->t_ms / (double)F10_M3_ARRIVE_MS);
  double light = f10_smoothstep((s->t_ms - (double)F10_M3_LIGHT_DELAY_MS) / (double)F10_M3_LIGHT_DUR_MS);
  return (F10SeatPose){
    -F10_M3_DROP_DY * (1.0 - arrive),
    arrive,
    light,
    0.9 + 0.1 * light
  };
}

/* ---- M4: Troca de texto de prontidao (110 + 110 ms, sem sobreposicao) ---- */
typedef struct {
  int phase;       /* 0 = estavel, 1 = saindo, 2 = entrando */
  double elapsed;  /* ms na fase atual (0..110) */
  int cur_id;
  int next_id;
} F10SwapAnim;

typedef struct {
  int shown_id;
  double alpha;
  double dy;
  int swapping;
} F10SwapPose;

static inline void f10_m4_init(F10SwapAnim *s, int initial_id) {
  if (!s) return;
  *s = (F10SwapAnim){ 0, 0.0, initial_id, initial_id };
}

/* Movimento reduzido: a mesma troca em 60 + 60 ms, sem deslocar a linha. */
static inline double f10_m4_half(int reduced) {
  return reduced ? (double)F10_FADE * 0.5 : (double)F10_M4_HALF_MS;
}

static inline void f10_m4_trigger(F10SwapAnim *s, int new_id, int reduced) {
  const double half = f10_m4_half(reduced);
  if (!s) return;
  if (s->phase == 0) {
    if (new_id != s->cur_id) {
      s->phase = 1;
      s->elapsed = 0.0;
      s->next_id = new_id;
    }
  } else if (s->phase == 1) {
    /* Mantem a saida atual sem pular e substitui apenas o alvo final. */
    s->next_id = new_id;
  } else {
    if (new_id != s->cur_id) {
      double u = f10_unit(s->elapsed / half);
      s->phase = 1;
      s->elapsed = (1.0 - u) * half;
      s->next_id = new_id;
    }
  }
}

static inline F10SwapPose f10_m4_step(F10SwapAnim *s, double dt_ms, int reduced) {
  const double half = f10_m4_half(reduced), shift = reduced ? 0.0 : F10_M4_SHIFT_DY;
  if (!s) return (F10SwapPose){ 0, 1.0, 0.0, 0 };
  if (dt_ms < 0.0) dt_ms = 0.0;
  if (s->phase == 1) {
    s->elapsed += dt_ms;
    if (s->elapsed >= half) {
      s->elapsed -= half;
      s->cur_id = s->next_id;
      s->phase = 2;
      if (s->elapsed >= half) {
        s->elapsed = 0.0;
        s->phase = 0;
      }
    }
  } else if (s->phase == 2) {
    s->elapsed += dt_ms;
    if (s->elapsed >= half) {
      s->elapsed = 0.0;
      s->phase = 0;
    }
  }
  if (s->phase == 1) {
    double u = f10_smoothstep(s->elapsed / half);
    return (F10SwapPose){ s->cur_id, 1.0 - u, -shift * u, 1 };
  }
  if (s->phase == 2) {
    double u = f10_smoothstep(s->elapsed / half);
    return (F10SwapPose){ s->cur_id, u, shift * (1.0 - u), 1 };
  }
  return (F10SwapPose){ s->cur_id, 1.0, 0.0, 0 };
}

/* ---- M5: Contagem 3-2-1, troca de digito e saida para C-04 --------------- */
typedef struct {
  double g;
  double veil;
  double disc_t;
  double digit_alpha;
  double digit_scale;
} F10M5Enter;

static inline F10M5Enter f10_m5_enter(double ms, int vidro, int reduced) {
  F10Frame fr = f10_open(ms, reduced);
  double veil = vidro ? (F10_VEIL_GLASS_LOBBY + 0.30 * fr.g) : 0.0;
  double disc_t = reduced ? 1.0 : f10_ease_out3(ms / (double)F10_M5_ENTER_MS);
  double da = reduced
      ? f10_unit(ms / (double)F10_FADE)
      : f10_smoothstep((ms - (double)F10_M5_DIGIT_DELAY_MS) / (double)F10_M5_DIGIT_DUR_MS);
  double ds = reduced ? 1.0 : (1.08 - 0.08 * da);
  return (F10M5Enter){ fr.g, veil, disc_t, da, ds };
}

typedef struct {
  int digit;
  double alpha;
  double scale;
  int phase; /* 1 = antigo saindo, 2 = novo entrando, 0 = assentado */
} F10M5Digit;

static inline F10M5Digit f10_m5_digit_swap(double ms, int old_digit, int new_digit, int reduced) {
  if (reduced || ms >= (double)(2 * F10_M5_SWAP_HALF_MS)) {
    return (F10M5Digit){ new_digit, 1.0, 1.0, 0 };
  }
  if (ms < 0.0) ms = 0.0;
  if (ms < (double)F10_M5_SWAP_HALF_MS) {
    double u = f10_smoothstep(ms / (double)F10_M5_SWAP_HALF_MS);
    return (F10M5Digit){ old_digit, 1.0 - u, 1.0 - 0.08 * u, 1 };
  }
  {
    double u = f10_smoothstep((ms - (double)F10_M5_SWAP_HALF_MS) / (double)F10_M5_SWAP_HALF_MS);
    return (F10M5Digit){ new_digit, u, 1.08 - 0.08 * u, 2 };
  }
}

typedef struct {
  double content_alpha;
  double veil;
  double cinema_body;
  int cinema_ready;
} F10M5Exit;

static inline F10M5Exit f10_m5_exit_to_cinema(double ms, int vidro, int reduced) {
  F10Frame fr = f10_open(ms, reduced);
  double content_alpha = reduced
      ? (1.0 - f10_unit(ms / (double)F10_FADE))
      : (1.0 - f10_smoothstep(ms / (double)F10_M5_EXIT_CONTENT_MS));
  double veil = vidro ? (F10_VEIL_GLASS_COUNTDOWN - 0.30 * fr.g) : 0.0;
  return (F10M5Exit){ content_alpha, veil, fr.body, fr.input };
}

typedef struct {
  F10Frame close_frame;
  double offline_disc_alpha;
} F10M5Cancel;

static inline F10M5Cancel f10_m5_cancel(double ms, double start_g, int reduced) {
  F10Frame cl = f10_close(ms, start_g, reduced);
  return (F10M5Cancel){ cl, F10_M5_DROP_ALPHA * cl.body };
}

/* ---- M6: Inicio no cinema -> player (mola k=4.5, fila 1-cmd ate q34) ----- */
typedef struct {
  double c;
  double veil;
  double header_alpha;
  double island_body;
  int deliver_queued;
  int settled;
} F10M6Frame;

static inline F10M6Frame f10_m6_eval(double ms, int vidro, int reduced) {
  double t = fmax(0.0, ms);
  double c = reduced ? f10_unit(t / (double)F10_FADE) : (1.0 - exp(-F10_M6_K * (t / 1000.0)));
  double v = vidro ? F10_VEIL_GLASS_LOBBY : F10_VEIL_SOLID;
  double body = reduced ? c : f10_unit((c - 0.6) / 0.4);
  int deliver = body >= (reduced ? 0.5 : 0.8);
  int settled = reduced ? (t >= (double)F10_FADE) : ((1.0 - c) <= F10_M6_SETTLE_EPS);
  return (F10M6Frame){ c, v * (1.0 - c), 1.0 - c, body, deliver, settled };
}

typedef struct {
  int active;
  int has_cmd;
  int cmd_code;
} F10M6Queue;

static inline void f10_m6_queue_begin(F10M6Queue *q) {
  if (!q) return;
  *q = (F10M6Queue){ 1, 0, 0 };
}

/* Guarda no maximo 1 comando desde q0 (nao sobrescreve se ja ha 1 pendente). */
static inline int f10_m6_queue_push(F10M6Queue *q, int cmd_code) {
  if (!q || !q->active || q->has_cmd || !cmd_code) return 0;
  q->has_cmd = 1;
  q->cmd_code = cmd_code;
  return 1;
}

static inline int f10_m6_queue_deliver(F10M6Queue *q, const F10M6Frame *fr) {
  int cmd;
  if (!q || !q->active || !fr || !fr->deliver_queued) return 0;
  cmd = q->has_cmd ? q->cmd_code : 0;
  q->has_cmd = 0;
  q->cmd_code = 0;
  if (fr->settled) q->active = 0;
  return cmd;
}

/* ---- M7: Linhas de chat na direita (x+24, pilha 52 px, y131->y147) ------- */
typedef struct {
  double alpha;
  double dx;
} F10M7LinePose;

static inline double f10_m7_base_y(double tray_g, int reduced) {
  double g = f10_unit(tray_g);
  if (reduced) return g > 0.0 ? F10_M7_Y_TRAY : F10_M7_Y_CLOSED;
  return f10_lerp(F10_M7_Y_CLOSED, F10_M7_Y_TRAY, g);
}

static inline F10M7LinePose f10_m7_line_eval(double age_ms, double remain_ms, int reduced) {
  if (reduced) {
    double a_in = f10_unit(age_ms / (double)F10_FADE);
    double a_out = f10_unit(remain_ms / (double)F10_FADE);
    return (F10M7LinePose){ fmin(a_in, a_out), 0.0 };
  }
  {
    double u_in = f10_smoothstep(age_ms / (double)F10_M7_FADE_MS);
    double u_out = f10_smoothstep(remain_ms / (double)F10_M7_FADE_MS);
    return (F10M7LinePose){ fmin(u_in, u_out), F10_M7_ENTER_DX * (1.0 - u_in) };
  }
}

static inline double f10_m7_slot_y_step(double cur_y, int slot_idx, double base_y,
                                        double dt_s, int reduced) {
  double target = base_y + (double)slot_idx * F10_M7_STEP_Y;
  return f10_spring(cur_y, target, dt_s, F10_M7_SPRING_K, reduced);
}

/* ---- M8: Anel de pressao P-17 (500 ms linear, recuo 120 ms) e regua ------ */
static inline double f10_m8_ring_hold(const F10Press *p, uint64_t now) {
  if (!p || !p->active || now < p->down) return 0.0;
  /* Enche linearmente mesmo em movimento reduzido (e progresso, nao deslocamento). */
  return f10_unit((double)(now - p->down) / (double)F10_HOLD);
}

static inline double f10_m8_ring_recoil(double start_fill, double elapsed_ms, int reduced) {
  if (reduced) return 0.0;
  return f10_unit(start_fill) * (1.0 - f10_unit(elapsed_ms / (double)F10_M8_RECOIL_MS));
}

static inline double f10_m8_ring_tray_alpha(double tray_g) {
  return 1.0 - f10_unit(tray_g);
}

static inline F10Rect f10_m8_tray_rect(int infantil, double g, int reduced) {
  return f10_m1_rect(f10_rect_island_rest(), f10_rect_regua(infantil), g, reduced);
}

/* ---- M9 / M11: Aviso unificado da Ilha e crossfade sem perda de brilho --- */
static inline double f10_m9_width(double from_w, double to_w, double g, int reduced) {
  return reduced ? to_w : f10_lerp(from_w, to_w, f10_unit(g));
}

static inline void f10_m9_swap_alpha(double body, double *old_alpha, double *new_alpha) {
  double b = f10_unit(body);
  if (new_alpha) *new_alpha = b;
  if (old_alpha) *old_alpha = 1.0 - b;
}

/* ---- M10 / M10b: Anel girando, congelavel em T28b/P-11 e resolucao ------- */
typedef struct {
  double phase;               /* 0..1 voltas */
  int frozen;
  int resolving;
  double resolve_ms;
  double resolve_start_phase;
} F10Spinner;

typedef struct {
  double start_turns;
  double sweep_turns;
  double ring_alpha;
  double icon_alpha;
  int done;
} F10SpinnerPose;

static inline void f10_m10_reset(F10Spinner *sp) {
  if (!sp) return;
  *sp = (F10Spinner){ 0.0, 0, 0, 0.0, 0.0 };
}

/* Quem ja estava pronto quando a tela abriu nao anima a chegada do selo. */
static inline void f10_m10_assentar(F10Spinner *sp) {
  if (sp) *sp = (F10Spinner){ 0.0, 0, 1, (double)F10_M10_RESOLVE_MS, 0.0 };
}

static inline F10SpinnerPose f10_m10_step(F10Spinner *sp, double dt_ms,
                                          int frozen, int resolved, int reduced) {
  if (!sp) return (F10SpinnerPose){ 0.0, 0.0, 0.0, 0.0, 1 };
  if (dt_ms < 0.0) dt_ms = 0.0;
  sp->frozen = frozen ? 1 : 0;

  if (resolved && !sp->resolving) {
    sp->resolving = 1;
    sp->resolve_ms = 0.0;
    sp->resolve_start_phase = sp->phase;
  } else if (!resolved && sp->resolving) {
    sp->resolving = 0;
    sp->resolve_ms = 0.0;
  }

  if (sp->resolving) {
    if (!sp->frozen) sp->resolve_ms += dt_ms;
    if (reduced) {
      double u = f10_unit(sp->resolve_ms / (double)F10_FADE);
      return (F10SpinnerPose){
        0.0, F10_M10_ARC_TURNS, 1.0 - u, u,
        sp->resolve_ms >= (double)F10_FADE
      };
    }
    {
      double u_arc = f10_smoothstep(sp->resolve_ms / (double)F10_M10_RESOLVE_MS);
      double sweep = F10_M10_ARC_TURNS * (1.0 - u_arc);
      double u_ico = f10_smoothstep((sp->resolve_ms - (double)F10_M10_ICON_START_MS) /
                                    (double)(F10_M10_RESOLVE_MS - F10_M10_ICON_START_MS));
      return (F10SpinnerPose){
        sp->resolve_start_phase, sweep, sweep > 0.0 ? 1.0 : 0.0, u_ico,
        sp->resolve_ms >= (double)F10_M10_RESOLVE_MS
      };
    }
  }

  /* M10b: quando congelado, preserva a fase exata sem avancar. */
  if (!sp->frozen) {
    sp->phase = fmod(sp->phase + dt_ms / (double)F10_M10_PERIOD_MS, 1.0);
    if (sp->phase < 0.0) sp->phase += 1.0;
  }
  if (reduced) {
    double pulse = 0.8 + 0.2 * cos(2.0 * F10_PI * sp->phase);
    return (F10SpinnerPose){ 0.0, F10_M10_ARC_TURNS, pulse, 0.0, 0 };
  }
  return (F10SpinnerPose){ sp->phase, F10_M10_ARC_TURNS, 1.0, 0.0, 0 };
}

/* ---- M12: Foco nos lugares (1 -> 1.05 + lift 8 px, mola k=25) ------------ */
typedef struct {
  double scale;
  double lift_y;
  double color_t;
} F10M12Pose;

static inline double f10_m12_step(double cur, int focused, double dt_s, int reduced) {
  double target = focused ? 1.0 : 0.0;
  if (reduced) {
    double step = (dt_s > 0.0) ? (dt_s / ((double)F10_FADE / 1000.0)) : 0.0;
    if (focused) return fmin(1.0, cur + step);
    return fmax(0.0, cur - step);
  }
  return f10_spring(cur, target, dt_s, F10_M12_K, 0);
}

static inline F10M12Pose f10_m12_pose(double g, int reduced) {
  g = f10_unit(g);
  return (F10M12Pose){
    reduced ? 1.0 : (1.0 + (F10_M12_SCALE - 1.0) * g),
    reduced ? 0.0 : (-F10_M12_LIFT_PX * g),
    g
  };
}

/* ---- M13: Push-in do fundo com arte (1 -> 1.04, exp(-t/9)) --------------- */
static inline double f10_m13_scale(double elapsed_s, int reduced) {
  if (reduced || elapsed_s <= 0.0) return 1.0;
  return 1.0 + (F10_M13_SCALE_MAX - 1.0) * (1.0 - exp(-elapsed_s / F10_M13_TAU_S));
}

/* ---- M14: Interruptor Arte no Solido (320 ms anim_suave, red. 120 ms) ---- */
typedef struct {
  double alpha, from, elapsed_ms;
  int target_on, reduced;
} F10ArtFade;

static inline F10ArtFade f10_m14_at(int on) {
  double a = on ? 1.0 : 0.0;
  return (F10ArtFade){ a, a, 0.0, !!on, 0 };
}

static inline double f10_m14_step(F10ArtFade *fade, int target_on, double dt_ms, int reduced) {
  double target = target_on ? 1.0 : 0.0;
  double duration, t;
  if (!fade) return target;
  /* Um novo OK parte do alfa visível. Só percorre a fração que falta. */
  if (fade->target_on != !!target_on || fade->reduced != !!reduced) {
    fade->from = fade->alpha;
    fade->elapsed_ms = 0.0;
    fade->target_on = !!target_on;
    fade->reduced = !!reduced;
  }
  if (fade->alpha == target) return target;
  duration = fabs(target - fade->from) * (reduced ? F10_FADE : F10_M14_MS);
  if (dt_ms > 0.0) fade->elapsed_ms += dt_ms;
  if (fade->elapsed_ms >= duration) {
    fade->alpha = target;
  } else {
    t = fade->elapsed_ms / duration;
    fade->alpha = f10_lerp(fade->from, target, reduced ? t : f10_smoothstep(t));
  }
  return fade->alpha;
}

/* ---- M15: D-01 T39 capsula do Detalhe -> aviso Sala descartada ----------- */
typedef struct {
  F10Rect rect;
  double content_alpha;
  double avatar_alpha;
} F10M15Pose;

static inline F10M15Pose f10_m15_eval(F10Frame fr, int reduced) {
  return (F10M15Pose){
    f10_m1_rect(f10_rect_detalhe_capsula(), f10_rect_t39_aviso(), fr.g, reduced),
    fr.body,
    fr.body
  };
}

#endif /* NV_JUNTOS_MOV_H */
