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
  printf(falhas ? "%d failure(s)\n" : "dts_grade: all passed\n", falhas);
  return falhas != 0;
}
