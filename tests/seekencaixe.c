// tests/seekencaixe.c: seek landings on the 10 s grid (src/seekencaixe.h).
#include <stdio.h>
#include <math.h>
#include "../src/seekencaixe.h"

static int falhas;
#define CHECA(c, ...) do { if (!(c)) { falhas++; printf("FALHOU: "); printf(__VA_ARGS__); printf("\n"); } } while (0)
#define PERTO(a, b) (fabs((a) - (b)) < 1e-6)

int main(void) {
  // Tap from 123: raw 133 -> the 130 mark (no tile yet), or the tile's keyframe.
  CHECA(PERTO(seekencaixe_ponto(133, -1, 0, 3600), 130), "tap: mark %.1f", seekencaixe_ponto(133, -1, 0, 3600));
  CHECA(PERTO(seekencaixe_ponto(133, 128.4, 0, 3600), 128.42), "tap: keyframe %.1f", seekencaixe_ponto(133, 128.4, 0, 3600));
  CHECA(PERTO(seekencaixe_marca(135), 140) && PERTO(seekencaixe_marca(134.9), 130), "mark: halfway rounds up");
  CHECA(PERTO(seekencaixe_marca(3), 0), "mark: start");
  // Kept in the bar.
  CHECA(PERTO(seekencaixe_ponto(-4, -1, 0, 3600), 0), "low end");
  CHECA(PERTO(seekencaixe_ponto(3597, -1, 0, 3596.5), 3596.5), "high end %.1f", seekencaixe_ponto(3597, -1, 0, 3596.5));
  // Intro skip: 5 forward presses, +87.0 (the owner's log: 2194.1 -> 2281.1).
  CHECA(seekencaixe_abertura(1, 5, 0, 2194.1, 2281.1), "intro: kept exact");
  CHECA(!seekencaixe_abertura(1, 6, 0, 2194.1, 2281.1 + 34.4), "intro: 6th press snaps");
  CHECA(!seekencaixe_abertura(1, 4, 0, 2194.1, 2254.3), "intro: 4 presses snap");
  CHECA(!seekencaixe_abertura(0, 5, 0, 2194.1, 2281.1), "intro: a back press snaps");
  CHECA(!seekencaixe_abertura(1, 5, 1, 2194.1, 2281.1), "intro: a glide snaps");
  CHECA(!seekencaixe_abertura(1, 5, 0, 2194.1, 2194.1 + 50.0), "intro: 5 taps after pauses (+50) snap");
  printf(falhas ? "%d failure(s)\n" : "seekencaixe: all passed\n", falhas);
  return falhas != 0;
}
