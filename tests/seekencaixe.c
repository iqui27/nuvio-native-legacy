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
  // Floor from the card, not the playhead (log 5): landed 680.14, played to
  // 682.52, one forward press (raw 692.52) lands on 690.24, not 700.
  { double de, ate, b;
    b = seekencaixe_base(682.52, 680.14);
    CHECA(PERTO(b, 680.14), "base: nearest tile %.2f", b);
    seekencaixe_faixa_ref(692.52, 682.52, b, SEEKENCAIXE_MIN_S, 0, 1451.8, &de, &ate);
    CHECA(690.24 >= de && PERTO(seekencaixe_ponto_em(692.52, 690.24, de, ate, 0, 1451.8), 690.245),
          "log 5 fwd: de %.2f", de);
    // 623.91 (from 620.50), 27 presses netting +9.5: the ~630.05 tile, not 639.98.
    b = seekencaixe_base(623.91, 620.50);
    seekencaixe_faixa_ref(633.4, 623.91, b, SEEKENCAIXE_MIN_S, 0, 1451.8, &de, &ate);
    CHECA(630.05 >= de, "log 5 fwd 2: de %.2f", de);
    // Back from 692.35 (card 690.24): 680.14, never the card itself.
    b = seekencaixe_base(692.35, 690.24);
    seekencaixe_faixa_ref(682.35, 692.35, b, SEEKENCAIXE_MIN_S, 0, 1451.8, &de, &ate);
    CHECA(680.14 <= ate && 690.24 > ate, "log 5 back: ate %.2f", ate);
    // Back from 699 (nearest card 700.00): 690.24 (-8.8 s), not 680 (-19 s).
    b = seekencaixe_base(699.0, 700.0);
    seekencaixe_faixa_ref(689.0, 699.0, b, SEEKENCAIXE_MIN_S, 0, 1451.8, &de, &ate);
    CHECA(690.24 <= ate, "back near the next card: ate %.2f", ate);
    // No made tile within 5 s: the nearest 10 s mark is the card.
    CHECA(PERTO(seekencaixe_base(685.2, 690.24), 690.0) && PERTO(seekencaixe_base(683.0, -1), 680.0), "base: mark"); }
  // Back near the start card (log 6): start 630.55 on card 630.05, raw 629.4
  // is back at the start, not the 620.50 card again; 619.4 is one card back.
  CHECA(seekencaixe_parado_card(629.4, 630.55, 630.05) && !seekencaixe_parado_card(619.4, 630.55, 630.05),
        "back near the start card");
  // Start 686.82 on card 690.23: raw 690.1 is back; the first press (696.8) is not.
  CHECA(seekencaixe_parado_card(690.1, 686.82, 690.23) && !seekencaixe_parado_card(696.8, 686.82, 690.23),
        "start card ahead of the playhead");
  // A first press from 5 s before or after the start card is never back.
  CHECA(!seekencaixe_parado_card(625.05 + 10.0, 625.05, 630.05) && !seekencaixe_parado_card(634.9 - 10.0, 634.9, 630.05),
        "first press always moves");
  // Back then forward to the start (log 4: 603.3 -> 603.3 landed 599.99): no seek.
  CHECA(seekencaixe_parado(603.3, 603.3) && !seekencaixe_parado(613.3, 603.3), "net-zero scrub");
  printf(falhas ? "%d failure(s)\n" : "seekencaixe: all passed\n", falhas);
  return falhas != 0;
}
