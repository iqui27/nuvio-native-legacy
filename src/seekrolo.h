// SEEK STRIP REEL (owner 27-28/11/2026): the scrub strip is a reel of cards
// that slides, instead of three pictures swapped in place.
//  - Third version (owner 28/11, "I rly want all frames to show but not crazy
//    fast"): the cards are EVERY 10 s thumbnail, not only the landings. A
//    press of 30 s slides the reel three cards, each picture passing by.
//  - The view `v` follows the landing (`alvo`, already snapped to its
//    thumbnail) on a spring, never faster than SEEKROLO_MAX_CPS cards a
//    second, so it never blurs. When it falls more than SEEKROLO_LAG_MAX
//    cards behind (a held key at minutes per press) it jumps to that lag: the
//    cards then pass as an even sample, never far behind the seek.
//  - Card times are alvo + k * 10 s, so at rest the centre card IS the
//    landing. A card outside the bar is not drawn (seekrolo_visivel): no
//    duplicate "00:00" at the start (owner 28/11).
// Pure: no SDL, no globals (tests/seekrolo.c).
#ifndef NV_SEEKROLO_H
#define NV_SEEKROLO_H
#include <math.h>

#define SEEKROLO_N        7        // cards around the view, -3..+3
#define SEEKROLO_GRADE_S  10.0f    // the thumbnail grid
#define SEEKROLO_MOLA     18.0f    // rad/s: as the bar's glide (PLR_BUSCA_MOLA)
#define SEEKROLO_MAX_CPS  12.0f    // the reel's top speed, cards per second
#define SEEKROLO_LAG_MAX  3.0f     // cards the view may trail the landing

typedef struct {
  int on;
  float alvo;                     // the landing (s)
  float v, vV;                    // the view (s, the reel's centre) and its speed (s/s)
  float lo, hi;                   // the bar's range
} SeekRolo;

static inline void seekrolo_zerar(SeekRolo *r) { r->on = 0; r->vV = 0.0f; }

static inline float seekrolo_lim(float v, float lo, float hi) { return v < lo ? lo : v > hi ? hi : v; }

// One frame: `alvo` = where the seek lands now, `dt` in s, [lo, hi] the bar.
static inline void seekrolo_passo(SeekRolo *r, float alvo, float dt, float lo, float hi) {
  const float G = SEEKROLO_GRADE_S, lag = SEEKROLO_LAG_MAX * G, vmax = SEEKROLO_MAX_CPS * G;
  float rest = dt > 0.1f ? 0.1f : dt;
  r->lo = lo; r->hi = hi;
  if (!r->on) { r->on = 1; r->v = r->alvo = alvo; r->vV = 0.0f; return; }
  r->alvo = alvo;
  if (r->v < alvo - lag) r->v = alvo - lag;     // too far behind: catch up to the lag at once
  if (r->v > alvo + lag) r->v = alvo + lag;
  // Critically damped spring to the landing, speed capped (small steps: stable at any frame rate).
  while (rest > 0.0f) {
    float h = rest > 0.008f ? 0.008f : rest, w = SEEKROLO_MOLA;
    r->vV += (-w * w * (r->v - alvo) - 2.0f * w * r->vV) * h;
    if (r->vV > vmax) r->vV = vmax;
    if (r->vV < -vmax) r->vV = -vmax;
    r->v += r->vV * h;
    rest -= h;
  }
  if (fabsf(r->v - alvo) < 0.01f && fabsf(r->vV) < 0.1f) { r->v = alvo; r->vV = 0.0f; }
}

// The card index (from the landing) nearest the view.
static inline int seekrolo_meio(const SeekRolo *r) {
  return (int)floorf((r->v - r->alvo) / SEEKROLO_GRADE_S + 0.5f);
}
// Card i (-3..3 around the view): its time, and where it is drawn (cards from
// the centre). i == -seekrolo_meio(r) is the landing itself.
static inline float seekrolo_tempo(const SeekRolo *r, int i) {
  return r->alvo + SEEKROLO_GRADE_S * (float)(i + seekrolo_meio(r));
}
static inline float seekrolo_lugar(const SeekRolo *r, int i) {
  return (seekrolo_tempo(r, i) - r->v) / SEEKROLO_GRADE_S;
}
static inline int seekrolo_e_alvo(const SeekRolo *r, int i) { return i + seekrolo_meio(r) == 0; }
// 1 when card i is inside the bar (drawn), 0 past either end.
static inline int seekrolo_visivel(const SeekRolo *r, int i) {
  float t = seekrolo_tempo(r, i);
  return t >= r->lo - 0.05f && t <= r->hi + 0.05f;
}
// 1 while the reel slides (the tile maker is then asked for the landing ahead).
static inline int seekrolo_movendo(const SeekRolo *r) { return fabsf(r->v - r->alvo) > 0.5f; }
#endif
