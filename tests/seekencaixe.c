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
  CHECA(PERTO(seekencaixe_ponto(133, 128.4, 0, 3600), 128.405), "tap: keyframe %.1f", seekencaixe_ponto(133, 128.4, 0, 3600));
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
  // Never under 10 s from the start (owner 28/11, log 4): from 603.3 a forward
  // press (raw 613.3) may not land on 610 (6.7 s): the range starts at 612.3.
  { double de, ate;
    seekencaixe_faixa(613.3, 603.3, SEEKENCAIXE_MIN_S, 0, 1451.8, &de, &ate);
    CHECA(PERTO(de, 612.3) && PERTO(ate, 1451.8), "floor fwd: [%.2f, %.2f]", de, ate);
    CHECA(PERTO(seekencaixe_ponto_em(613.3, -1, de, ate, 0, 1451.8), 620), "floor fwd mark: %.2f",
          seekencaixe_ponto_em(613.3, -1, de, ate, 0, 1451.8));
    seekencaixe_faixa(593.3, 603.3, SEEKENCAIXE_MIN_S, 0, 1451.8, &de, &ate);
    CHECA(PERTO(de, 0) && PERTO(ate, 594.3), "floor back: [%.2f, %.2f]", de, ate);
    CHECA(PERTO(seekencaixe_ponto_em(593.3, -1, de, ate, 0, 1451.8), 590), "floor back mark");
    // A keyframe up to 1 s short of the mark still counts as the 10 s press.
    seekencaixe_faixa(610.0, 600.0, SEEKENCAIXE_MIN_S, 0, 1451.8, &de, &ate);
    CHECA(609.0 >= de && 608.9 < de, "keyframe 609.0 in range from 600.0, 608.9 not");
    // Pointer / touch keep the old 0.5 s side rule.
    seekencaixe_faixa(606.0, 603.3, 0.5, 0, 1451.8, &de, &ate);
    CHECA(PERTO(de, 603.8), "pointer: side rule %.2f", de);
    // Near the end a forward press lands at the end, never back.
    seekencaixe_faixa(1451.8, 1445.0, SEEKENCAIXE_MIN_S, 0, 1451.8, &de, &ate);
    CHECA(PERTO(seekencaixe_ponto_em(1451.8, -1, de, ate, 0, 1451.8), 1451.8), "end: %.2f",
          seekencaixe_ponto_em(1451.8, -1, de, ate, 0, 1451.8)); }
  // Back then forward to the start (log 4: 603.3 -> 603.3 landed 599.99): no seek.
  CHECA(seekencaixe_parado(603.3, 603.3) && !seekencaixe_parado(613.3, 603.3), "net-zero scrub");
  printf(falhas ? "%d failure(s)\n" : "seekencaixe: all passed\n", falhas);
  return falhas != 0;
}
