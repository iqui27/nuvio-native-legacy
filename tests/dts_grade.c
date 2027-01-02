// tests/dts_grade.c: HLS segments start on the thumbnail keyframes (src/dts/dts_grade.h).
#include <stdio.h>
#include <string.h>
#include "../src/dts/dts_grade.h"

static int falhas;
#define CHECA(c, ...) do { if (!(c)) { falhas++; printf("FALHOU: "); printf(__VA_ARGS__); printf("\n"); } } while (0)

int main(void) {
  // Log 4 keyframes around 600 s (ms time base): 598.014, 599.970, 600.892.
  { int64_t kf[] = { 0, 9480, 10520, 598014, 599970, 600892, 609600, 610900, 620520 };
    int n = (int)(sizeof kf / sizeof kf[0]);
    unsigned char c[16]; memset(c, 0, sizeof c);
    dts_grade_cortes(kf, n, 0.001, c);
    CHECA(c[4], "599.970 (nearest 600) starts a segment");
    CHECA(!c[3] && !c[5], "598.014 / 600.892 are not the 600 mark's");
    CHECA(c[6] && !c[7], "610 mark: 609.600 (0.4 before) beats 610.900");
    CHECA(c[8], "620 mark: 620.520");
    CHECA(c[1], "10 mark: 9.480 vs 10.520, both 0.52 away: the earlier"); }
  // Tie: the earlier.
  { int64_t kf[] = { 0, 9500, 10500 }; unsigned char c[3] = {0};
    dts_grade_cortes(kf, 3, 0.001, c);
    CHECA(c[1] && !c[2], "exact tie -> earlier"); }
  // The later one only within 5 s; the earlier at any distance.
  { int64_t kf[] = { 0, 3000, 16000 }; unsigned char c[3] = {0};
    dts_grade_cortes(kf, 3, 0.001, c);
    CHECA(c[1], "10 mark: 3.0 (7 s before) over 16.0 (6 s after, past 5 s)"); }
  // Keyframe 0 is never marked (it already starts segment 0).
  { int64_t kf[] = { 0, 20000 }; unsigned char c[2] = {0};
    dts_grade_cortes(kf, 2, 0.001, c);
    CHECA(!c[0] && c[1], "first keyframe untouched"); }
  // Short piece before each thumbnail (log 8): keyframes every 0.92 s, tile
  // at 480.021; the cut before it is the last keyframe <= 480.021 - 0.6.
  { int64_t kf[] = { 0, 478019, 478940, 479100, 480021, 480941, 482300 }; unsigned char c[7] = {0};
    dts_grade_cortes(kf, 7, 0.001, c);
    int k = dts_grade_antes(kf, 7, 0.001, 0.5, c);
    CHECA(c[4] == 1 && c[3] == 2 && k >= 1 && !c[2], "short piece: 479.100 (0.92 s before, holds the 479.521 target), not 478.940"); }
  { int64_t kf[] = { 0, 9800, 10000 }; unsigned char c[3] = {0};
    dts_grade_cortes(kf, 3, 0.001, c);
    dts_grade_antes(kf, 3, 0.001, 0.5, c);
    CHECA(c[2] == 1 && !c[1] && !c[0], "no keyframe 0.6 s before but 0: nothing added"); }
  printf(falhas ? "%d failure(s)\n" : "dts_grade: all passed\n", falhas);
  return falhas != 0;
}
