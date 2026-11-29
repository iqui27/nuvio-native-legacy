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
#define SEEKENCAIXE_FOLGA_S   0.005  // past the keyframe: its pts is in whole ms, and a target a hair
                                     // before it would send a keyframe seek to the one 10 s earlier.
                                     // 5 ms (was 20): the label rounds to the keyframe's own second
#define SEEKENCAIXE_MIN_S     9.0    // a remote press lands at least this far from the scrub's start
                                     // (owner 28/11: never under 10 s, 1 s of slack for the keyframe
                                     // nearest a 10 s mark sitting before it; was 9.5)
#define SEEKENCAIXE_PARADO_S  0.5    // a remote scrub ending this close to its start is no seek
#define SEEKENCAIXE_LEAD_S    0.5    // a grid landing is sought this far before its tile: the TV
                                     // starts ~0.45 s past the target, on the tile's keyframe
                                     // (owner 28/11, log 6; 0 started 0.9 s past it)
                                     // Samsung converter only; its own player and LG get 0
#define SEEKENCAIXE_LEAD_ANDROID_S 0.2  // Android (Media3 seeks exactly): just before the tile (owner 28/11)

// The 10 s mark nearest to t (the slot seekr_encaixe is asked for).
static inline double seekencaixe_marca(double t) {
  return floor(t / SEEKENCAIXE_GRADE_S + 0.5) * SEEKENCAIXE_GRADE_S;
}

// Where a scrub from `inicio` to raw point t may land: [*de, *ate] inside
// [lo, hi], at least `piso` s from the start on t's side (SEEKENCAIXE_MIN_S
// for remote presses, 0.5 for the pointer and touch). t within
// SEEKENCAIXE_PARADO_S of the start: the whole bar.
// `ref`: where the floor is measured from (the direction still comes from the
// start); seekencaixe_faixa measures it from the start itself.
static inline void seekencaixe_faixa_ref(double t, double inicio, double ref, double piso, double lo, double hi,
                                         double *de, double *ate) {
  *de = lo; *ate = hi;
  if (t > inicio + SEEKENCAIXE_PARADO_S) *de = ref + piso;
  else if (t < inicio - SEEKENCAIXE_PARADO_S) *ate = ref - piso;
  if (*de > hi) *de = hi;
  if (*ate < lo) *ate = lo;
}
static inline void seekencaixe_faixa(double t, double inicio, double piso, double lo, double hi,
                                     double *de, double *ate) {
  seekencaixe_faixa_ref(t, inicio, inicio, piso, lo, hi, de, ate);
}

// The floor's reference for remote presses (owner 28/11, log 5: 682.5 -> 700,
// a 17.5 s skip, because the 690.2 tile was only 7.7 s past the playhead after
// 2 s of playback): the card the scrub starts from, the made tile nearest the
// start within half a grid step (`tile`, -1 none), else the 10 s mark nearest
// the start. A press then always moves one card: 5 to 15 s, never two.
static inline double seekencaixe_base(double inicio, double tile) {
  if (tile >= 0.0 && fabs(tile - inicio) <= SEEKENCAIXE_GRADE_S * 0.5) return tile;
  return seekencaixe_marca(inicio);
}

// The landing for raw point t: the keyframe of the tile found in [de, ate]
// (`tile`, -1 none), else the 10 s mark nearest t moved inside [de, ate];
// kept inside [lo, hi].
static inline double seekencaixe_ponto_em(double t, double tile, double de, double ate, double lo, double hi) {
  double e;
  if (tile >= 0.0) e = tile + SEEKENCAIXE_FOLGA_S;
  else {
    e = seekencaixe_marca(t);
    // Past a range end set by the start: the next mark inside; past a bar end: that end.
    if (e < de) e = de <= lo ? lo : ceil(de / SEEKENCAIXE_GRADE_S - 1e-9) * SEEKENCAIXE_GRADE_S;
    if (e > ate) e = ate >= hi ? hi : floor(ate / SEEKENCAIXE_GRADE_S + 1e-9) * SEEKENCAIXE_GRADE_S;
  }
  if (e < lo) e = lo;
  if (e > hi) e = hi;
  return e;
}
static inline double seekencaixe_ponto(double t, double tile, double lo, double hi) {
  return seekencaixe_ponto_em(t, tile, lo, hi, lo, hi);
}

// 1 = a remote scrub from `inicio` ended at raw t back where it started: no seek.
static inline int seekencaixe_parado(double t, double inicio) {
  return fabs(t - inicio) <= SEEKENCAIXE_PARADO_S;
}
// The same with the start card `base` (seekencaixe_base): raw t within
// SEEKENCAIXE_CARTAO_S of the card the scrub started on is back there too
// (owner 28/11, log 6: start 630.55 on card 630.05, back then forward to raw
// 629.4 snapped to the 620.50 card a second time). A first press always ends
// at least 5 s from the start card, so it never reads as back.
#define SEEKENCAIXE_CARTAO_S 4.5
static inline int seekencaixe_parado_card(double t, double inicio, double base) {
  return seekencaixe_parado(t, inicio) || fabs(t - base) < SEEKENCAIXE_CARTAO_S;
}

// 1 = this scrub is the intro skip: keep the exact point. `soFrente` = every
// press was forward, `presses` = jumps made, `glide` = a held glide moved it,
// `de` / `ate` = the scrub's start and its raw point now.
static inline int seekencaixe_abertura(int soFrente, int presses, int glide, double de, double ate) {
  return soFrente && !glide && presses == SEEKENCAIXE_PRESSES &&
         fabs(ate - de - SEEKENCAIXE_ABERTURA_S) < 0.5;
}
#endif
