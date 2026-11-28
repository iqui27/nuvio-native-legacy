/* THUMBNAIL KEYFRAMES START A SEGMENT (owner 28/11/2026, log 4). A seek lands
 * on the keyframe its seek thumbnail shows: the one nearest each 10 s mark,
 * the earlier on a tie, the later only within 5 s (miniatura_motor.c
 * entradaChave with the 10 s grid's tolerance). The TV's HLS player starts a
 * seek at a segment start, and with only ">= 2 s" segments about half the
 * landings played from a keyframe 1-2 s away from the picture shown.
 * dts_grade_cortes sets c[i] = 1 for every keyframe that must start a segment.
 * Pure: no FFmpeg, no globals (tests/dts_grade.c). */
#ifndef NV_DTS_GRADE_H
#define NV_DTS_GRADE_H
#include <math.h>
#include <stdint.h>

#define DTS_GRADE_S 10.0   /* the thumbnail grid (miniatura.c, 10 s slots) */

/* Largest k with kf[k] <= v (kf sorted), -1 when v < kf[0]. */
static inline int dts_grade_piso(const int64_t *kf, int n, int64_t v) {
  int lo = 0, hi = n - 1, r = -1;
  while (lo <= hi) {
    int m = lo + (hi - lo) / 2;
    if (kf[m] <= v) { r = m; lo = m + 1; } else hi = m - 1;
  }
  return r;
}

/* kf: sorted keyframe timestamps in time base tb (s per tick). Returns how many were marked. */
static inline int dts_grade_cortes(const int64_t *kf, int n, double tb, unsigned char *c) {
  int marcados = 0;
  if (!kf || n < 1 || !c || tb <= 0.0) return 0;
  double fim = kf[n - 1] * tb;
  for (double m = DTS_GRADE_S; m <= fim + DTS_GRADE_S * 0.5; m += DTS_GRADE_S) {
    /* In whole ticks, as entradaChave compares (a float tie must stay a tie). */
    int64_t mt = (int64_t)llround(m / tb), tol = (int64_t)llround(DTS_GRADE_S * 0.5 / tb);
    int i = dts_grade_piso(kf, n, mt), j = i + 1, e = i;
    if (i < 0) e = j < n ? j : -1;
    else if (j < n) {
      int64_t antes = mt - kf[i], depois = kf[j] - mt;
      if (depois < antes && depois <= tol) e = j;
    }
    if (e > 0 && !c[e]) { c[e] = 1; marcados++; }
  }
  return marcados;
}
#endif
