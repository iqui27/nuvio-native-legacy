// SEEK LANDINGS ON THE THUMBNAIL GRID (owner 28/11/2026): every seek lands on
// the 10 s slot nearest to the scrub point, on the keyframe its thumbnail
// shows (`tile`, its pts in s, -1 = that slot is not made yet: the 10 s mark
// itself). The picture you saw is the frame you land on, and a keyframe
// seeks fast. Taps snap too (123 -> tap -> 130).
// The one exception, the anime intro skip: a scrub of exactly 5 forward
// presses from a fresh start (.tpk: 10 + 12.8 + 16.4 + 21 + 26.8 = 1:27) lands
// on the exact +1:27, unsnapped. A 6th press, a back press or a glide snaps.
// Pure: no SDL, no globals (tests/seekencaixe.c).
#ifndef NV_SEEKENCAIXE_H
#define NV_SEEKENCAIXE_H
#include <math.h>

#define SEEKENCAIXE_GRADE_S   10.0   // the thumbnail grid
#define SEEKENCAIXE_ABERTURA_S 87.0  // 1:27, the intro skip of 5 presses
#define SEEKENCAIXE_PRESSES   5
#define SEEKENCAIXE_FOLGA_S   0.02   // past the keyframe: its pts is in whole ms, and a target a hair
                                     // before it would send a keyframe seek to the one 10 s earlier

// The 10 s mark nearest to t (the slot seekr_encaixe is asked for).
static inline double seekencaixe_marca(double t) {
  return floor(t / SEEKENCAIXE_GRADE_S + 0.5) * SEEKENCAIXE_GRADE_S;
}

// The landing for raw point t: the slot's keyframe when made, else the mark;
// kept inside [lo, hi].
static inline double seekencaixe_ponto(double t, double tile, double lo, double hi) {
  double e = tile >= 0.0 ? tile + SEEKENCAIXE_FOLGA_S : seekencaixe_marca(t);
  if (e < lo) e = lo;
  if (e > hi) e = hi;
  return e;
}

// 1 = this scrub is the intro skip: keep the exact point. `soFrente` = every
// press was forward, `presses` = jumps made, `glide` = a held glide moved it,
// `de` / `ate` = the scrub's start and its raw point now.
static inline int seekencaixe_abertura(int soFrente, int presses, int glide, double de, double ate) {
  return soFrente && !glide && presses == SEEKENCAIXE_PRESSES &&
         fabs(ate - de - SEEKENCAIXE_ABERTURA_S) < 0.5;
}
#endif
