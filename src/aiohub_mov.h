/* Pure C11 motion primitives and MV-01..MV-10 state machines for the TV Hub.
 * No SDL dependency; uses uint32_t millisecond ticks (type-identical to SDL Uint32)
 * with wraparound-safe modular arithmetic and FPS-invariant clamped dt. */
#ifndef NV_AIOHUB_MOV_H
#define NV_AIOHUB_MOV_H

#include <math.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "anim.h"   /* as molas do app (docs/ui-direto/MOVIMENTO.md); so math.h e nv_tokens.h */

#define HUB_MOV_PI                3.14159265358979323846f
#define HUB_MOV_TWO_PI            6.28318530717958647692f
#define HUB_DT_MAX_S              0.05f
#define HUB_REDUZIDO_MS           120.0f

#define HUB_REPEAT_MS             125u
#define HUB_MOV_FOCUS_MS          160.0f
#define HUB_MOV_SEC_OUT_MS        80.0f
#define HUB_MOV_TOGGLE_MS         180.0f
#define HUB_MOV_TOGGLE_TRAVEL_PX  26.0f
#define HUB_MOV_SHAKE_MS          240.0f
#define HUB_MOV_SHAKE_AMP_PX      4.0f
#define HUB_MOV_SHAKE_CYCLES      3.0f
#define HUB_MOV_KICKER_FADE_MS    120.0f
#define HUB_MOV_DEBOUNCE_MS       150u
#define HUB_MOV_PERGUNTA_DY_PX    24.0f
#define HUB_MOV_VEIL_GLASS        0.45f
#define HUB_MOV_VEIL_SOLID        0.42f
#define HUB_MOV_HEALTH_SPIN_MS    900.0f
#define HUB_MOV_HEALTH_DOT_MS     460.0f   /* a mola do selo assenta aqui */
#define HUB_MOV_HEALTH_BAR_MS     240.0f
#define HUB_MOV_HEALTH_COUNT_MS   120.0f
#define HUB_MOV_PAIR_PULSE_MS     1200.0f
#define HUB_MOV_PAIR_QR_OUT_MS    140.0f
#define HUB_MOV_PAIR_CHECK_IN_MS  460.0f   /* idem */
#define HUB_MOV_PAIR_STEP_MS      80.0f
#define HUB_MOV_PAIR_EXP_MS       200.0f
#define HUB_MOV_PAIR_EXP_CONTRAST 0.24f
#define HUB_MOV_TOAST_ENTER_MS    440u     /* a mola de chegada assenta aqui */
#define HUB_MOV_TOAST_EXIT_MS     180u
#define HUB_MOV_TOAST_TTL_MS      4000u
#define HUB_MOV_TOAST_TTL_ACT_MS  8000u
#define HUB_MOV_TOAST_DY_PX       ((float)NV_MOTION_ENTER_DY)
#define HUB_MOV_TOAST_BASE_Y      1032.0f
#define HUB_MOV_SKELETON_MIN_MS   300u
#define HUB_MOV_SKEL_FADE_MS      200.0f
#define HUB_MOV_WIZARD_MS         220.0f
#define HUB_MOV_WIZARD_DX_PX      24.0f

#define HUB_TOGGLE_SLOTS          16

/* --- Wraparound-safe 32-bit tick arithmetic --- */

static inline uint32_t hubTickElapsed(uint32_t agora, uint32_t inicio) {
  return (uint32_t)(agora - inicio);
}

static inline int hubTickPassed(uint32_t agora, uint32_t inicio, uint32_t duracaoMs) {
  return hubTickElapsed(agora, inicio) >= duracaoMs;
}

/* --- Scalar helpers, dt sanitization & reduced-motion-faithful linear ramp --- */

static inline float hubMovClamp(float v, float lo, float hi) {
  return v < lo ? lo : (v > hi ? hi : v);
}

static inline float hubMovLerp(float a, float b, float t) {
  return a + (b - a) * t;
}

static inline float hubDtSanitizar(float dt) {
  if (!isfinite(dt)) return 0.0f;
  return hubMovClamp(dt, 0.0f, HUB_DT_MAX_S);
}

/* Advances atual linearly toward alvo at rate dt / (ms * 0.001f).
 * In reduced motion, uses HUB_REDUZIDO_MS (120 ms) instead of snapping. */
static inline float hubRampa(float atual, float alvo, float dt, float durMs, int reduzido) {
  if (!isfinite(alvo)) return 0.0f;
  if (!isfinite(atual)) atual = 0.0f;
  dt = hubDtSanitizar(dt);
  if (dt <= 0.0f) return atual;
  float ms = reduzido ? HUB_REDUZIDO_MS : durMs;
  if (!isfinite(ms) || ms <= 0.0f) return alvo;
  float passo = (dt * 1000.0f) / ms;
  if (alvo > atual) {
    atual += passo;
    if (atual > alvo) atual = alvo;
  } else if (alvo < atual) {
    atual -= passo;
    if (atual < alvo) atual = alvo;
  }
  return atual;
}

/* --- Pure easing curves --- */

static inline float hubMovExpoOut(float t) {
  if (!isfinite(t) || t <= 0.0f) return 0.0f;
  if (t >= 1.0f) return 1.0f;
  return 1.0f - powf(2.0f, -10.0f * t);
}

/* Exact CSS cubic-bezier(x1, y1, x2, y2) via 20-step bisection on Bx(u) = t. */
static inline float hubMovCubic(float t, float x1, float y1, float x2, float y2) {
  if (!isfinite(t) || t <= 0.0f) return 0.0f;
  if (t >= 1.0f) return 1.0f;
  float lo = 0.0f;
  float hi = 1.0f;
  float u = t;
  for (int i = 0; i < 20; i++) {
    u = 0.5f * (lo + hi);
    float iu = 1.0f - u;
    float x = 3.0f * iu * iu * u * x1 + 3.0f * iu * u * u * x2 + u * u * u;
    if (x < t) lo = u;
    else hi = u;
  }
  u = 0.5f * (lo + hi);
  float iu = 1.0f - u;
  return 3.0f * iu * iu * u * y1 + 3.0f * iu * u * u * y2 + u * u * u;
}

static inline float hubMovCubicFocus(float t) {
  return hubMovCubic(t, 0.2f, 0.0f, 0.0f, 1.0f);
}

static inline float hubMovCubicExit(float t) {
  return hubMovCubic(t, 0.4f, 0.0f, 1.0f, 1.0f);
}

static inline float hubMovBackOut(float t) {
  return hubMovCubic(t, 0.34f, 1.56f, 0.64f, 1.0f);
}

/* CONFIRMAR (MOV_SELO de movimento.h) em forma fechada: a mola parada, `s` desde o inicio. */
static inline float hubMovSelo(float s) {
  const float w = (float)NV_MOTION_SEAL_W, z = NV_MOTION_SEAL_Z, r = sqrtf(1.0f - z * z);
  if (!isfinite(s) || s <= 0.0f) return 0.0f;
  return 1.0f - expf(-z * w * s) * (cosf(w * r * s) + z / r * sinf(w * r * s));
}

/* --- MV-02 helper: row stagger (anim_chegar_item: 34 ms, capped at 8 items / 120 ms reduced) --- */

static inline float hubMovCascataAlfa(float elapsedS, int idx, int reduzido) {
  if (!isfinite(elapsedS) || elapsedS <= 0.0f) return 0.0f;
  if (reduzido) return hubMovClamp(elapsedS / (HUB_REDUZIDO_MS / 1000.0f), 0.0f, 1.0f);
  return anim_chegar_item(elapsedS, idx);
}

/* --- MV-01: 4-direction D-pad repeat throttle (125 ms, 8 lines/s, wraparound-safe) --- */

typedef enum {
  HUB_DIR_NONE = 0,
  HUB_DIR_UP = 1,
  HUB_DIR_DOWN = 2,
  HUB_DIR_LEFT = 3,
  HUB_DIR_RIGHT = 4
} HubDir;

typedef struct {
  uint32_t ultimoMs;
  HubDir ultimaDir;
  int ativo;
} HubRepeatThrottle;

static inline void hubRepeatReset(HubRepeatThrottle *t) {
  if (!t) return;
  memset(t, 0, sizeof *t);
}

static inline int hubRepeatPermitir(HubRepeatThrottle *t, HubDir dir,
                                    uint32_t agora, int repeat) {
  if (!t || dir == HUB_DIR_NONE) return 0;
  if (repeat && t->ativo && t->ultimaDir == dir &&
      !hubTickPassed(agora, t->ultimoMs, HUB_REPEAT_MS)) {
    return 0;
  }
  t->ultimoMs = agora;
  t->ultimaDir = dir;
  t->ativo = 1;
  return 1;
}

/* --- MV-03: Resource/setting toggle (180 ms cubic / 120 ms red) + HR-02 shake --- */

static inline float hubShakeOffset(float elapsedS, int reduzido) {
  if (reduzido || !isfinite(elapsedS) || elapsedS <= 0.0f) return 0.0f;
  float durS = HUB_MOV_SHAKE_MS / 1000.0f;
  if (elapsedS >= durS) return 0.0f;
  float t = elapsedS / durS;
  return HUB_MOV_SHAKE_AMP_PX * sinf(HUB_MOV_TWO_PI * HUB_MOV_SHAKE_CYCLES * t);
}

typedef struct {
  uint32_t id;
  int ocupado;
  int alvo;
  float prog;
  int shakeAtivo;
  float shakeElapsedS;
} HubToggleSlot;

typedef struct {
  HubToggleSlot slots[HUB_TOGGLE_SLOTS];
  float kickerAlfa;
  int ultimoContador;
} HubToggleAnim;

static inline void hubToggleAnimReset(HubToggleAnim *a) {
  if (!a) return;
  memset(a, 0, sizeof *a);
  a->kickerAlfa = 1.0f;
  a->ultimoContador = -1;
}

static inline int hubToggleSlotFind(const HubToggleAnim *a, uint32_t id) {
  if (!a) return -1;
  for (int i = 0; i < HUB_TOGGLE_SLOTS; i++) {
    if (a->slots[i].ocupado && a->slots[i].id == id) return i;
  }
  return -1;
}

static inline int hubToggleSlotEnsure(HubToggleAnim *a, uint32_t id, int inicialLigado) {
  if (!a) return -1;
  int idx = hubToggleSlotFind(a, id);
  if (idx >= 0) return idx;
  int livre = -1;
  for (int i = 0; i < HUB_TOGGLE_SLOTS; i++) {
    if (!a->slots[i].ocupado) { livre = i; break; }
  }
  if (livre < 0) livre = HUB_TOGGLE_SLOTS - 1;
  HubToggleSlot *s = &a->slots[livre];
  memset(s, 0, sizeof *s);
  s->id = id;
  s->ocupado = 1;
  s->alvo = inicialLigado ? 1 : 0;
  s->prog = inicialLigado ? 1.0f : 0.0f;
  return livre;
}

/* Syncs target state by ID: first observation settles without animating;
 * subsequent target changes animate smoothly from the visible progress. */
static inline void hubToggleSync(HubToggleAnim *a, uint32_t id, int ligado) {
  if (!a) return;
  int idx = hubToggleSlotFind(a, id);
  if (idx < 0) {
    (void)hubToggleSlotEnsure(a, id, ligado);
    return;
  }
  a->slots[idx].alvo = ligado ? 1 : 0;
}

static inline void hubToggleDefinir(HubToggleAnim *a, uint32_t id, int ligado) {
  if (!a) return;
  int idx = hubToggleSlotFind(a, id);
  if (idx < 0) {
    idx = hubToggleSlotEnsure(a, id, !ligado);
  }
  if (idx >= 0) a->slots[idx].alvo = ligado ? 1 : 0;
}

static inline void hubToggleTremer(HubToggleAnim *a, uint32_t id, int reduzido) {
  if (!a || reduzido) return;
  int idx = hubToggleSlotEnsure(a, id, 1);
  if (idx < 0) return;
  a->slots[idx].shakeAtivo = 1;
  a->slots[idx].shakeElapsedS = 0.0f;
}

static inline void hubToggleNotificarContagem(HubToggleAnim *a, int contagem) {
  if (!a) return;
  if (a->ultimoContador >= 0 && a->ultimoContador != contagem) {
    a->kickerAlfa = 0.0f;
  }
  a->ultimoContador = contagem;
}

static inline void hubToggleAtualizar(HubToggleAnim *a, float dt, int reduzido) {
  if (!a) return;
  dt = hubDtSanitizar(dt);
  float shakeDurS = HUB_MOV_SHAKE_MS / 1000.0f;
  for (int i = 0; i < HUB_TOGGLE_SLOTS; i++) {
    HubToggleSlot *s = &a->slots[i];
    if (!s->ocupado) continue;
    s->prog = hubRampa(s->prog, s->alvo ? 1.0f : 0.0f, dt, HUB_MOV_TOGGLE_MS, reduzido);
    if (s->shakeAtivo) {
      if (reduzido) {
        s->shakeAtivo = 0;
        s->shakeElapsedS = 0.0f;
      } else {
        s->shakeElapsedS += dt;
        if (s->shakeElapsedS >= shakeDurS) {
          s->shakeAtivo = 0;
          s->shakeElapsedS = 0.0f;
        }
      }
    }
  }
  if (a->kickerAlfa < 1.0f) {
    a->kickerAlfa = hubRampa(a->kickerAlfa, 1.0f, dt, HUB_MOV_KICKER_FADE_MS, reduzido);
  }
}

static inline float hubToggleValor(const HubToggleAnim *a, uint32_t id,
                                   int fallbackLigado, int reduzido) {
  int idx = hubToggleSlotFind(a, id);
  if (idx < 0) return fallbackLigado ? 1.0f : 0.0f;
  const HubToggleSlot *s = &a->slots[idx];
  if (reduzido) return hubMovClamp(s->prog, 0.0f, 1.0f);
  return s->alvo ? hubMovCubicFocus(s->prog) : (1.0f - hubMovCubicFocus(1.0f - s->prog));
}

static inline float hubToggleKnobDx(const HubToggleAnim *a, uint32_t id,
                                    int fallbackLigado, int reduzido) {
  int idx = hubToggleSlotFind(a, id);
  if (idx < 0) return fallbackLigado ? HUB_MOV_TOGGLE_TRAVEL_PX : 0.0f;
  const HubToggleSlot *s = &a->slots[idx];
  if (reduzido) return s->alvo ? HUB_MOV_TOGGLE_TRAVEL_PX : 0.0f;
  return HUB_MOV_TOGGLE_TRAVEL_PX * hubToggleValor(a, id, fallbackLigado, 0);
}

static inline float hubToggleShakePx(const HubToggleAnim *a, uint32_t id, int reduzido) {
  int idx = hubToggleSlotFind(a, id);
  if (idx < 0 || !a->slots[idx].shakeAtivo) return 0.0f;
  return hubShakeOffset(a->slots[idx].shakeElapsedS, reduzido);
}

static inline int hubToggleEmCurso(const HubToggleAnim *a) {
  if (!a) return 0;
  if (a->kickerAlfa < 1.0f) return 1;
  for (int i = 0; i < HUB_TOGGLE_SLOTS; i++) {
    const HubToggleSlot *s = &a->slots[i];
    if (!s->ocupado) continue;
    float alvo = s->alvo ? 1.0f : 0.0f;
    if (s->shakeAtivo || fabsf(s->prog - alvo) > 0.0005f) return 1;
  }
  return 0;
}

/* --- MV-04: Category chip strip (mola de rolagem do app; jumps in reduced) + 150 ms debounce --- */

typedef struct {
  uint32_t digitouMs;
  uint32_t atrasoMs;
  int pendente;
} HubDebounce;

static inline void hubDebounceReset(HubDebounce *d, uint32_t atrasoMs) {
  if (!d) return;
  d->digitouMs = 0u;
  d->atrasoMs = atrasoMs ? atrasoMs : HUB_MOV_DEBOUNCE_MS;
  d->pendente = 0;
}

static inline void hubDebounceDigitar(HubDebounce *d, uint32_t agora) {
  if (!d) return;
  if (d->atrasoMs == 0u) d->atrasoMs = HUB_MOV_DEBOUNCE_MS;
  d->digitouMs = agora;
  d->pendente = 1;
}

static inline int hubDebounceFiltrar(HubDebounce *d, uint32_t agora) {
  if (!d || !d->pendente) return 0;
  uint32_t espera = d->atrasoMs ? d->atrasoMs : HUB_MOV_DEBOUNCE_MS;
  if (!hubTickPassed(agora, d->digitouMs, espera)) return 0;
  d->pendente = 0;
  return 1;
}

static inline void hubDebounceCancelar(HubDebounce *d) {
  if (!d) return;
  d->pendente = 0;
}

typedef struct {
  float origemX;
  float atualX;
  float alvoX;
  float prog;
  float listaAlfa;          /* o alfa que se ve, nao um relogio */
  int listaSaindo;
  int inicializado;
  float velX, listaV;
} HubChipStripAnim;

static inline void hubChipStripReset(HubChipStripAnim *s) {
  if (!s) return;
  memset(s, 0, sizeof *s);
  s->prog = 1.0f;
  s->listaAlfa = 1.0f;
}

static inline void hubChipStripIrPara(HubChipStripAnim *s, float alvoX, int reduzido) {
  if (!s || !isfinite(alvoX)) return;
  if (!s->inicializado) {
    s->origemX = s->atualX = s->alvoX = alvoX;
    s->prog = 1.0f;
    s->velX = 0.0f;
    s->inicializado = 1;
    return;
  }
  if (fabsf(alvoX - s->alvoX) < 0.01f && (!reduzido || fabsf(s->atualX - alvoX) < 0.01f)) {
    return;
  }
  if (reduzido) {
    s->origemX = s->atualX = s->alvoX = alvoX;
    s->velX = 0.0f;
    s->prog = 1.0f;
  } else {
    s->origemX = s->atualX;
    s->alvoX = alvoX;
    s->prog = 0.0f;
  }
}

static inline void hubChipStripTrocarLista(HubChipStripAnim *s) {
  if (!s) return;
  s->listaSaindo = 1;      /* sai do alfa em que esta: apagada, nao pisca de volta */
}

static inline void hubChipStripAtualizar(HubChipStripAnim *s, float dt, int reduzido) {
  if (!s) return;
  dt = hubDtSanitizar(dt);
  if (reduzido) {
    s->origemX = s->atualX = s->alvoX;
    s->velX = 0.0f;
    s->prog = 1.0f;
  } else if (s->prog < 1.0f) {
    /* Seta presa: a faixa segue da velocidade em que vem, sem recomecar a cada chip. */
    s->atualX = anim_mola2(&s->velX, s->atualX, s->alvoX, dt, NV_MOTION_GLIDE_W);
    if (fabsf(s->alvoX - s->atualX) < 0.1f && fabsf(s->velX) < 4.0f) {
      s->origemX = s->atualX = s->alvoX;
      s->velX = 0.0f;
      s->prog = 1.0f;
    }
  }
  if (s->listaSaindo) {
    float outMs = reduzido ? (HUB_REDUZIDO_MS * 0.5f) : HUB_MOV_SEC_OUT_MS;
    s->listaV = 0.0f;
    s->listaAlfa = hubRampa(s->listaAlfa, 0.0f, dt, outMs, 0);
    if (s->listaAlfa <= 0.0f) {
      s->listaAlfa = 0.0f;
      s->listaSaindo = 0;
    }
  } else if (s->listaAlfa < 1.0f) {
    if (reduzido) s->listaAlfa = hubRampa(s->listaAlfa, 1.0f, dt, HUB_REDUZIDO_MS * 0.5f, 0);
    else s->listaAlfa = anim_mola_z_assenta(&s->listaV, s->listaAlfa, 1.0f, dt, (float)NV_MOTION_IN_W, 1.0f);
  }
}

static inline float hubChipStripListaAlfa(const HubChipStripAnim *s, int reduzido) {
  if (!s) return 1.0f;
  (void)reduzido;
  return hubMovClamp(s->listaAlfa, 0.0f, 1.0f);
}

/* --- MV-05: Pergunta F09 (W1WJJ): mola das folhas para abrir, o dobro para sair / 120 ms red.
 * `prog` e a posicao da mola: Voltar no meio da abertura devolve a folha de onde ela esta. --- */

typedef struct {
  int aberta;
  float prog;
  float alfa;
  float dy;
  float vel;
} HubPerguntaAnim;

static inline void hubPerguntaAnimReset(HubPerguntaAnim *a) {
  if (!a) return;
  memset(a, 0, sizeof *a);
}

static inline void hubPerguntaAnimAbrir(HubPerguntaAnim *a) {
  if (!a) return;
  a->aberta = 1;
}

static inline void hubPerguntaAnimFechar(HubPerguntaAnim *a) {
  if (!a) return;
  a->aberta = 0;
}

static inline void hubPerguntaAnimAtualizar(HubPerguntaAnim *a, float dt, int reduzido) {
  if (!a) return;
  float alvo = a->aberta ? 1.0f : 0.0f;
  if (reduzido) {
    a->vel = 0.0f;
    a->prog = hubRampa(a->prog, alvo, dt, HUB_REDUZIDO_MS, 1);
  } else {
    a->prog = anim_mola_z_assenta(&a->vel, a->prog, alvo, hubDtSanitizar(dt),
                                  a->aberta ? (float)NV_MOTION_SHEET_W : (float)NV_MOTION_OUT_W,
                                  a->aberta ? NV_MOTION_SHEET_Z : 1.0f);
  }
  /* A forma pode passar de 1; o alfa do veu e do texto nunca. */
  a->alfa = hubMovClamp(a->prog, 0.0f, 1.0f);
  a->dy = reduzido || (!a->aberta && a->prog <= 0.0f) ? 0.0f : HUB_MOV_PERGUNTA_DY_PX * (1.0f - a->prog);
}

static inline float hubPerguntaVeuAlfa(const HubPerguntaAnim *a, int vidro) {
  if (!a) return 0.0f;
  return a->alfa * (vidro ? HUB_MOV_VEIL_GLASS : HUB_MOV_VEIL_SOLID);
}

static inline int hubPerguntaFocoAtivo(const HubPerguntaAnim *a) {
  return a && a->aberta && a->alfa > 0.5f;
}

static inline int hubPerguntaVisivel(const HubPerguntaAnim *a) {
  return a && (a->aberta || a->alfa > 0.001f);
}

/* --- MV-06: Health test spinner 900 ms/rev, result dot com a mola do selo, bar 240 ms expo --- */

typedef struct {
  int testando;
  int temResultado;
  float spinDeg;
  float dotProg;
  float countProg;
  float barOrigem;
  float barAtual;
  float barAlvo;
  float barProg;
  int reduzido;
} HubHealthAnim;

static inline void hubHealthAnimReset(HubHealthAnim *a) {
  if (!a) return;
  memset(a, 0, sizeof *a);
  a->countProg = 1.0f;
  a->barProg = 1.0f;
}

static inline void hubHealthAnimIniciar(HubHealthAnim *a) {
  if (!a) return;
  a->testando = 1;
  a->temResultado = 0;
  a->spinDeg = 0.0f;
  a->dotProg = 0.0f;
  a->countProg = 0.0f;
}

static inline void hubHealthAnimConcluir(HubHealthAnim *a, float barraAlvo, int reduzido) {
  if (!a) return;
  a->testando = 0;
  a->temResultado = 1;
  a->spinDeg = 0.0f;
  a->dotProg = 0.0f;
  a->countProg = 0.0f;
  a->barOrigem = a->barAtual;
  a->barAlvo = hubMovClamp(isfinite(barraAlvo) ? barraAlvo : 0.0f, 0.0f, 1.0f);
  if (reduzido) {
    a->barAtual = a->barAlvo;
    a->barProg = 1.0f;
  } else {
    a->barProg = 0.0f;
  }
}

static inline void hubHealthAnimCancelar(HubHealthAnim *a) {
  if (!a) return;
  a->testando = 0;
  a->spinDeg = 0.0f;
}

static inline void hubHealthAnimAtualizar(HubHealthAnim *a, float dt, int reduzido) {
  if (!a) return;
  a->reduzido = reduzido;
  dt = hubDtSanitizar(dt);
  if (a->testando) {
    if (reduzido) {
      a->spinDeg = 0.0f;
    } else {
      a->spinDeg = fmodf(a->spinDeg + dt * (360.0f / (HUB_MOV_HEALTH_SPIN_MS / 1000.0f)), 360.0f);
    }
  }
  if (a->temResultado) {
    a->dotProg = hubRampa(a->dotProg, 1.0f, dt, HUB_MOV_HEALTH_DOT_MS, reduzido);
    if (a->barProg < 1.0f) {
      if (reduzido) {
        a->barProg = hubRampa(a->barProg, 1.0f, dt, HUB_REDUZIDO_MS, 1);
        a->barAtual = hubMovLerp(a->barOrigem, a->barAlvo, a->barProg);
      } else {
        a->barProg = hubRampa(a->barProg, 1.0f, dt, HUB_MOV_HEALTH_BAR_MS, 0);
        a->barAtual = hubMovLerp(a->barOrigem, a->barAlvo, hubMovExpoOut(a->barProg));
      }
    }
  }
  if (a->countProg < 1.0f) {
    a->countProg = hubRampa(a->countProg, 1.0f, dt, HUB_MOV_HEALTH_COUNT_MS, reduzido);
  }
}

static inline float hubHealthDotEscala(const HubHealthAnim *a, int reduzido) {
  if (!a || !a->temResultado) return 0.0f;
  if (reduzido) return 1.0f;
  if (a->dotProg >= 1.0f) return 1.0f;
  return hubMovLerp(0.5f, 1.0f, hubMovSelo(a->dotProg * HUB_MOV_HEALTH_DOT_MS / 1000.0f));
}

static inline float hubHealthDotAlfa(const HubHealthAnim *a) {
  if (!a || !a->temResultado) return 0.0f;
  /* A cor chega em 120 ms; so o tamanho repica. */
  return hubMovClamp(a->reduzido ? a->dotProg : a->dotProg * HUB_MOV_HEALTH_DOT_MS / HUB_REDUZIDO_MS, 0.0f, 1.0f);
}

static inline float hubHealthSpinRad(const HubHealthAnim *a, int reduzido) {
  if (reduzido || !a || !a->testando) return 0.0f;
  return a->spinDeg * (HUB_MOV_PI / 180.0f);
}

static inline float hubHealthCountAlfa(const HubHealthAnim *a) {
  return a ? hubMovClamp(a->countProg, 0.0f, 1.0f) : 1.0f;
}

static inline float hubHealthBarraValor(const HubHealthAnim *a) {
  return a ? hubMovClamp(a->barAtual, 0.0f, 1.0f) : 0.0f;
}

/* --- MV-07: Pairing pulse 1.2s, QR out 140 ms, check com a mola do selo, steps 80 ms, exp 200 ms --- */

typedef enum {
  HUB_PAIR_ANIM_IDLE = 0,
  HUB_PAIR_ANIM_WAITING,
  HUB_PAIR_ANIM_CHECKING,
  HUB_PAIR_ANIM_SYNCED,
  HUB_PAIR_ANIM_EXPIRED
} HubPairAnimFase;

typedef struct {
  HubPairAnimFase fase;
  float pulsoS;
  float syncTempoS;
  float qrAlfa;
  float checkProg;
  float expProg;
} HubPairAnim;

static inline void hubPairAnimReset(HubPairAnim *a) {
  if (!a) return;
  memset(a, 0, sizeof *a);
  a->fase = HUB_PAIR_ANIM_IDLE;
  a->qrAlfa = 1.0f;
}

static inline void hubPairAnimDefinirFase(HubPairAnim *a, HubPairAnimFase fase) {
  if (!a || a->fase == fase) return;
  a->fase = fase;
  if (fase == HUB_PAIR_ANIM_IDLE) {
    hubPairAnimReset(a);
  } else if (fase == HUB_PAIR_ANIM_WAITING) {
    a->pulsoS = 0.0f;
    a->syncTempoS = 0.0f;
    a->qrAlfa = 1.0f;
    a->checkProg = 0.0f;
    a->expProg = 0.0f;
  } else if (fase == HUB_PAIR_ANIM_SYNCED) {
    a->syncTempoS = 0.0f;
    a->checkProg = 0.0f;
  } else if (fase == HUB_PAIR_ANIM_EXPIRED) {
    a->expProg = 0.0f;
  }
}

static inline void hubPairAnimAtualizar(HubPairAnim *a, float dt, int reduzido) {
  if (!a) return;
  dt = hubDtSanitizar(dt);
  if (a->fase == HUB_PAIR_ANIM_WAITING || a->fase == HUB_PAIR_ANIM_CHECKING) {
    if (reduzido) {
      a->pulsoS = 0.0f;
    } else {
      a->pulsoS = fmodf(a->pulsoS + dt, HUB_MOV_PAIR_PULSE_MS / 1000.0f);
    }
  } else if (a->fase == HUB_PAIR_ANIM_SYNCED) {
    a->syncTempoS += dt;
    a->qrAlfa = hubRampa(a->qrAlfa, 0.0f, dt, HUB_MOV_PAIR_QR_OUT_MS, reduzido);
    a->checkProg = hubRampa(a->checkProg, 1.0f, dt, HUB_MOV_PAIR_CHECK_IN_MS, reduzido);
  } else if (a->fase == HUB_PAIR_ANIM_EXPIRED) {
    a->expProg = hubRampa(a->expProg, 1.0f, dt, HUB_MOV_PAIR_EXP_MS, reduzido);
  }
}

static inline float hubPairPulsoAlfa(const HubPairAnim *a, int reduzido) {
  if (!a || reduzido) return 1.0f;
  if (a->fase != HUB_PAIR_ANIM_WAITING && a->fase != HUB_PAIR_ANIM_CHECKING) return 1.0f;
  float periodoS = HUB_MOV_PAIR_PULSE_MS / 1000.0f;
  float c = 0.5f + 0.5f * cosf(HUB_MOV_TWO_PI * (a->pulsoS / periodoS));
  return hubMovLerp(0.4f, 1.0f, c);
}

static inline float hubPairQrContraste(const HubPairAnim *a) {
  if (!a) return 1.0f;
  if (a->fase == HUB_PAIR_ANIM_SYNCED) return hubMovClamp(a->qrAlfa, 0.0f, 1.0f);
  if (a->fase == HUB_PAIR_ANIM_EXPIRED) {
    return hubMovLerp(1.0f, HUB_MOV_PAIR_EXP_CONTRAST, hubMovClamp(a->expProg, 0.0f, 1.0f));
  }
  return 1.0f;
}

static inline float hubPairCheckAlfa(const HubPairAnim *a, int reduzido) {
  if (!a || a->fase != HUB_PAIR_ANIM_SYNCED) return 0.0f;
  return reduzido ? hubMovClamp(a->checkProg, 0.0f, 1.0f)
                  : anim_chegar(a->checkProg * HUB_MOV_PAIR_CHECK_IN_MS / 1000.0f);
}

static inline float hubPairCheckEscala(const HubPairAnim *a, int reduzido) {
  if (!a || a->fase != HUB_PAIR_ANIM_SYNCED) return 0.0f;
  if (reduzido) return 1.0f;
  if (a->checkProg >= 1.0f) return 1.0f;
  return hubMovLerp(0.6f, 1.0f, hubMovSelo(a->checkProg * HUB_MOV_PAIR_CHECK_IN_MS / 1000.0f));
}

static inline float hubPairPassoAlfa(const HubPairAnim *a, int passoIdx, int reduzido) {
  if (!a || a->fase != HUB_PAIR_ANIM_SYNCED) return 0.0f;
  if (reduzido) return hubMovClamp(a->checkProg, 0.0f, 1.0f);
  int idx = passoIdx < 0 ? 0 : passoIdx;
  float atrasoS = (float)idx * (HUB_MOV_PAIR_STEP_MS / 1000.0f);
  float localS = a->syncTempoS - atrasoS;
  return anim_chegar(localS);
}

/* --- MV-08: Toast (anim_chegar, sobe 16 px ate y=1032, 4s/8s, 180 ms linear exit, 120 ms red) --- */

typedef struct {
  int ativo;
  int comAcao;
  int substituindo;
  uint32_t inicioMs;
  uint32_t ttlMs;
  char texto[256];
  char anteriorTexto[256];
} HubToastAnim;

typedef struct {
  int visivel;
  int substituindo;
  float alfa;
  float anteriorAlfa;
  float dy;
  float baseY;
} HubToastVisual;

static inline void hubToastAnimReset(HubToastAnim *t) {
  if (!t) return;
  memset(t, 0, sizeof *t);
}

static inline void hubToastAnimMostrar(HubToastAnim *t, const char *msg,
                                       int comAcao, uint32_t agora, int reduzido) {
  if (!t || !msg || !msg[0]) return;
  uint32_t outMs = reduzido ? (uint32_t)HUB_REDUZIDO_MS : HUB_MOV_TOAST_EXIT_MS;
  int jaVisivel = t->ativo && !hubTickPassed(agora, t->inicioMs, t->ttlMs + outMs);
  if (jaVisivel && t->texto[0]) {
    snprintf(t->anteriorTexto, sizeof t->anteriorTexto, "%s", t->texto);
    t->substituindo = 1;
  } else {
    t->anteriorTexto[0] = '\0';
    t->substituindo = 0;
  }
  snprintf(t->texto, sizeof t->texto, "%s", msg);
  t->ativo = 1;
  t->comAcao = comAcao ? 1 : 0;
  t->inicioMs = agora;
  t->ttlMs = comAcao ? HUB_MOV_TOAST_TTL_ACT_MS : HUB_MOV_TOAST_TTL_MS;
}

static inline HubToastVisual hubToastAnimAvaliar(HubToastAnim *t, uint32_t agora, int reduzido) {
  HubToastVisual v = {0};
  if (!t || !t->ativo) return v;
  uint32_t outMs = reduzido ? (uint32_t)HUB_REDUZIDO_MS : HUB_MOV_TOAST_EXIT_MS;
  uint32_t elapsed = hubTickElapsed(agora, t->inicioMs);
  if (elapsed >= t->ttlMs + outMs) {
    t->ativo = 0;
    t->substituindo = 0;
    t->texto[0] = '\0';
    t->anteriorTexto[0] = '\0';
    return v;
  }
  v.visivel = 1;
  v.baseY = HUB_MOV_TOAST_BASE_Y;
  if (elapsed >= t->ttlMs) {
    t->substituindo = 0;
    t->anteriorTexto[0] = '\0';
    float p = hubMovClamp((float)(elapsed - t->ttlMs) / (float)outMs, 0.0f, 1.0f);
    v.alfa = 1.0f - p;
    v.dy = 0.0f;
    return v;
  }
  if (t->substituindo) {
    uint32_t cfMs = (uint32_t)HUB_REDUZIDO_MS;
    if (elapsed < cfMs) {
      float p = hubMovClamp((float)elapsed / (float)cfMs, 0.0f, 1.0f);
      v.substituindo = 1;
      v.alfa = p;
      v.anteriorAlfa = 1.0f - p;
      v.dy = 0.0f;
      return v;
    }
    t->substituindo = 0;
    t->anteriorTexto[0] = '\0';
    v.alfa = 1.0f;
    v.dy = 0.0f;
    return v;
  }
  uint32_t inMs = reduzido ? (uint32_t)HUB_REDUZIDO_MS : HUB_MOV_TOAST_ENTER_MS;
  if (elapsed < inMs) {
    float p = hubMovClamp((float)elapsed / (float)inMs, 0.0f, 1.0f);
    float e = reduzido ? p : anim_chegar((float)elapsed / 1000.0f);
    v.alfa = e;
    v.dy = reduzido ? 0.0f : HUB_MOV_TOAST_DY_PX * (1.0f - e);
    v.baseY = HUB_MOV_TOAST_BASE_Y + v.dy;
    return v;
  }
  v.alfa = 1.0f;
  v.dy = 0.0f;
  return v;
}

/* --- MV-09: Skeleton -> content (300 ms min stay, generation correlation, 200/120 ms crossfade) --- */

typedef struct {
  uint32_t geracao;
  uint32_t iniciouMs;
  int carregando;
  int respondeu;
  int revelando;
  float conteudoAlfa;
} HubSkeletonAnim;

static inline void hubSkeletonReset(HubSkeletonAnim *s) {
  if (!s) return;
  memset(s, 0, sizeof *s);
  s->conteudoAlfa = 1.0f;
}

static inline uint32_t hubSkeletonAbrir(HubSkeletonAnim *s, uint32_t agora) {
  if (!s) return 0u;
  s->iniciouMs = agora;
  s->carregando = 1;
  s->respondeu = 0;
  s->revelando = 0;
  s->conteudoAlfa = 0.0f;
  return ++s->geracao;
}

static inline void hubSkeletonFechar(HubSkeletonAnim *s) {
  if (!s) return;
  ++s->geracao;
  s->carregando = 0;
  s->respondeu = 0;
  s->revelando = 0;
  s->conteudoAlfa = 1.0f;
}

static inline int hubSkeletonAceitar(HubSkeletonAnim *s, uint32_t pedido) {
  if (!s || pedido != s->geracao || !s->carregando || s->respondeu) return 0;
  s->respondeu = 1;
  return 1;
}

static inline int hubSkeletonRevelar(HubSkeletonAnim *s, uint32_t agora) {
  if (!s || !s->respondeu || !s->carregando ||
      !hubTickPassed(agora, s->iniciouMs, HUB_MOV_SKELETON_MIN_MS)) {
    return 0;
  }
  s->carregando = 0;
  s->revelando = 1;
  s->conteudoAlfa = 0.0f;
  return 1;
}

static inline void hubSkeletonAtualizar(HubSkeletonAnim *s, float dt,
                                        uint32_t agora, int reduzido) {
  if (!s) return;
  if (s->carregando && s->respondeu) {
    (void)hubSkeletonRevelar(s, agora);
  }
  if (s->revelando) {
    s->conteudoAlfa = hubRampa(s->conteudoAlfa, 1.0f, dt, HUB_MOV_SKEL_FADE_MS, reduzido);
    if (s->conteudoAlfa >= 1.0f) {
      s->conteudoAlfa = 1.0f;
      s->revelando = 0;
    }
  }
}

static inline int hubSkeletonFocoBloqueado(const HubSkeletonAnim *s) {
  return s ? s->carregando : 0;
}

static inline float hubSkeletonAlfaEsqueleto(const HubSkeletonAnim *s) {
  if (!s) return 0.0f;
  if (s->carregando) return 1.0f;
  if (s->revelando) return hubMovClamp(1.0f - s->conteudoAlfa, 0.0f, 1.0f);
  return 0.0f;
}

static inline float hubSkeletonAlfaConteudo(const HubSkeletonAnim *s) {
  if (!s) return 1.0f;
  if (s->carregando) return 0.0f;
  return hubMovClamp(s->conteudoAlfa, 0.0f, 1.0f);
}

/* --- MV-10: Wizard step transition (+/-24 px in 220 ms expo; 120 ms alpha-only reduced) --- */

typedef struct {
  int passoAnterior;
  int passoAtual;
  int direcao; /* +1 forward, -1 backward */
  int ativo;
  float prog;
  float alfa0[2], dx0[2];   /* pose de quem sai [0] e de quem entra [1] quando a troca comecou */
  int reduzido;
} HubWizardAnim;

static inline void hubWizardAnimReset(HubWizardAnim *w, int passoInicial) {
  if (!w) return;
  memset(w, 0, sizeof *w);
  w->passoAnterior = passoInicial;
  w->passoAtual = passoInicial;
  w->direcao = 1;
  w->prog = 1.0f;
}

/* Quem sai some antes de quem entra acender: os dois textos nunca ficam juntos a meio tom. */
static inline float hubWizardEntraAlfa(const HubWizardAnim *w, int reduzido) {
  if (!w || !w->ativo) return 1.0f;
  float ini = w->alfa0[1] > 0.0f ? 0.0f : 0.28f;
  float t = hubMovClamp((w->prog - ini) / (1.0f - ini), 0.0f, 1.0f);
  if (!reduzido) t = 1.0f - (1.0f - t) * (1.0f - t);
  return w->alfa0[1] + (1.0f - w->alfa0[1]) * t;
}

static inline float hubWizardSaiAlfa(const HubWizardAnim *w, int reduzido) {
  if (!w || !w->ativo) return 0.0f;
  float t = hubMovClamp(w->prog / 0.50f, 0.0f, 1.0f);
  if (!reduzido) t = t * t * (3.0f - 2.0f * t);
  return w->alfa0[0] * (1.0f - t);
}

static inline float hubWizardEntraDx(const HubWizardAnim *w, int reduzido) {
  if (!w || !w->ativo || reduzido) return 0.0f;
  return w->dx0[1] * (1.0f - hubMovExpoOut(w->prog));
}

static inline float hubWizardSaiDx(const HubWizardAnim *w, int reduzido) {
  if (!w || !w->ativo || reduzido) return 0.0f;
  float fim = -(float)w->direcao * HUB_MOV_WIZARD_DX_PX;
  return w->dx0[0] + (fim - w->dx0[0]) * hubMovExpoOut(w->prog);
}

static inline void hubWizardAnimTrocar(HubWizardAnim *w, int novoPasso, int direcao) {
  if (!w) return;
  int dir = direcao < 0 ? -1 : (direcao > 0 ? 1 : (novoPasso >= w->passoAtual ? 1 : -1));
  /* No meio de outra troca cada passo parte da pose em que esta: voltar devolve o que
     saia; um terceiro passo despede quem estava mais visivel. */
  float sai = hubWizardSaiAlfa(w, w->reduzido), entra = hubWizardEntraAlfa(w, w->reduzido);
  float saiDx = hubWizardSaiDx(w, w->reduzido), entraDx = hubWizardEntraDx(w, w->reduzido);
  int volta = w->ativo && novoPasso == w->passoAnterior && sai > 0.0f;
  if (w->ativo && !volta && sai > entra) {
    w->alfa0[0] = sai;
    w->dx0[0] = saiDx;
  } else {
    w->passoAnterior = w->passoAtual;
    w->alfa0[0] = entra;
    w->dx0[0] = entraDx;
  }
  w->alfa0[1] = volta ? sai : 0.0f;
  w->dx0[1] = volta ? saiDx : (float)dir * HUB_MOV_WIZARD_DX_PX;
  w->passoAtual = novoPasso;
  w->direcao = dir;
  w->prog = 0.0f;
  w->ativo = 1;
}

static inline void hubWizardAnimAtualizar(HubWizardAnim *w, float dt, int reduzido) {
  if (!w || !w->ativo) return;
  w->reduzido = reduzido;
  w->prog = hubRampa(w->prog, 1.0f, dt, HUB_MOV_WIZARD_MS, reduzido);
  if (w->prog >= 1.0f) {
    w->prog = 1.0f;
    w->ativo = 0;
  }
}

#endif
