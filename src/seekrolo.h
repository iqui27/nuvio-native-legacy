// SEEK STRIP REEL (owner 27/11/2026, second TV test): the scrub strip is a
// reel of cards that slides, instead of three pictures swapped in place.
//  - The cards are LANDINGS, not neighbours on the 10 s grid: the centre is
//    where this press lands (posSeg), the card behind it where the last one
//    landed, the card ahead where the next press will land (posSeg + step:
//    the prediction, on screen before you get there).
//  - Each press shifts the reel one card: every card keeps its time (and so
//    its picture) and slides one place; one card leaves on one side and the
//    new prediction comes in on the other. `off` (in cards) springs back to 0,
//    so at ~9 presses a second the reel scrolls steadily.
//  - Taps: step 10 s, same as before. LG/Android glide (no presses): a "press"
//    every time the target has moved one step, the step from the glide speed.
//  - Cards keep their real time, even past the bar's ends; a card outside the
//    bar is simply not drawn (seekrolo_visivel). Clamping them made two or
//    three "00:00" cards at the start (owner 28/11).
// Pure: no SDL, no globals (tests/seekrolo.c).
#ifndef NV_SEEKROLO_H
#define NV_SEEKROLO_H
#include <math.h>

#define SEEKROLO_N      7         // cards -3..+3 (+-1 on screen at rest, the rest slide in/out)
#define SEEKROLO_TAP_S  10.0f     // spacing before the first press (the tap step)
#define SEEKROLO_MOLA   18.0f     // rad/s: as the bar's glide (PLR_BUSCA_MOLA)
#define SEEKROLO_OFF_MAX 2.5f     // cards of lag kept; beyond it the reel catches up at once
#define SEEKROLO_GLIDE_S 0.25f    // glide: one card per this much glide time

typedef struct {
  int on, dir;
  float t[SEEKROLO_N];            // card times, index 3 = centre
  float off, offV;                // slide offset (cards) and its speed
  float ultPos, vel;              // target speed (s/s), for the glide step
  float base;                     // the target at the last shift
  float lo, hi;                   // the bar's range (cards outside it are not drawn)
  unsigned ultMexeu;
} SeekRolo;

static inline void seekrolo_zerar(SeekRolo *r) { r->on = 0; r->off = r->offV = 0.0f; r->vel = 0.0f; r->dir = 1; }

static inline float seekrolo_lim(float v, float lo, float hi) { return v < lo ? lo : v > hi ? hi : v; }

// The step between cards: the .tpk's remembered seek step when known (>0),
// else from the measured speed (LG/Android glide), never under the tap step.
static inline float seekrolo_degrau(const SeekRolo *r, float passo) {
  float p = passo > 0.0f ? passo : fabsf(r->vel) * SEEKROLO_GLIDE_S;
  return p < SEEKROLO_TAP_S ? SEEKROLO_TAP_S : p;
}

// One frame. `pos` = the seek target now, `passo` = the known step (0 = from
// speed), `agora` in ms, `dt` in s, [lo, hi] the bar's range.
static inline void seekrolo_passo(SeekRolo *r, float pos, float passo, unsigned agora, float dt, float lo, float hi) {
  int i, k;
  r->lo = lo; r->hi = hi;
  if (!r->on) {
    r->on = 1; r->dir = 1; r->off = r->offV = 0.0f; r->vel = 0.0f;
    r->ultPos = r->base = pos; r->ultMexeu = agora;
    for (i = 0; i < SEEKROLO_N; i++) r->t[i] = pos + (float)(i - 3) * SEEKROLO_TAP_S;
    return;
  }
  // Speed (only the glide needs it): jump / time since the previous move.
  { float d = pos - r->ultPos;
    if (d != 0.0f) {
      unsigned ms = agora - r->ultMexeu;
      if (ms < 10u) ms = 10u;
      if (ms >= 300u || d * r->vel < 0.0f) r->vel = 0.0f;
      r->vel += (d * 1000.0f / (float)ms - r->vel) * 0.5f;
      r->ultPos = pos; r->ultMexeu = agora;
    } else if (agora - r->ultMexeu >= 300u) r->vel = 0.0f; }
  { float p = seekrolo_degrau(r, passo), d = pos - r->base;
    // A press (half the step before it grew: a .tpk press always counts) or a
    // glide of one whole step: shift one card. Less (the end of the bar, an
    // automatic step back) just moves the centre in place.
    if (fabsf(d) >= (passo > 0.0f ? 0.5f * passo / 1.28f : p) && fabsf(d) >= 1.0f) {
      int s = d > 0.0f ? 1 : -1;
      if (s > 0) for (i = 0; i < SEEKROLO_N - 1; i++) r->t[i] = r->t[i + 1];
      else for (i = SEEKROLO_N - 1; i > 0; i--) r->t[i] = r->t[i - 1];
      r->t[3] = r->base = pos;
      for (k = 1; k <= 3; k++) r->t[3 + s * k] = pos + (float)(s * k) * p;
      r->dir = s;
      r->off += (float)s;
      if (r->off > SEEKROLO_OFF_MAX) r->off = SEEKROLO_OFF_MAX;
      if (r->off < -SEEKROLO_OFF_MAX) r->off = -SEEKROLO_OFF_MAX;
    } else r->t[3] = pos;
  }
  // Critically damped spring to 0 (small steps: stable at any frame rate).
  { float rest = dt > 0.1f ? 0.1f : dt;
    while (rest > 0.0f) {
      float h = rest > 0.008f ? 0.008f : rest, w = SEEKROLO_MOLA;
      r->offV += (-w * w * r->off - 2.0f * w * r->offV) * h;
      r->off += r->offV * h;
      rest -= h;
    }
    if (fabsf(r->off) < 0.001f && fabsf(r->offV) < 0.01f) r->off = r->offV = 0.0f; }
}

// Card i (-3..3): its time, and where it is drawn (cards from the centre).
static inline float seekrolo_tempo(const SeekRolo *r, int i) { return r->t[3 + i]; }
static inline float seekrolo_lugar(const SeekRolo *r, int i) { return (float)i + r->off; }
// 1 when card i is drawn: inside the bar, and past its neighbour on the
// centre side (at the end the centre stops on the last second and the card
// ahead would repeat it). 0 = hidden.
static inline int seekrolo_visivel(const SeekRolo *r, int i) {
  float t = r->t[3 + i];
  if (t < r->lo - 0.05f || t > r->hi + 0.05f) return 0;
  if (i > 0 && t < r->t[3 + i - 1] + 0.5f) return 0;
  if (i < 0 && t > r->t[3 + i + 1] - 0.5f) return 0;
  return 1;
}

#endif
