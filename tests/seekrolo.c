// tests/seekrolo.c: the scrub strip reel (src/seekrolo.h), every 10 s thumbnail.
#include <stdio.h>
#include <math.h>
#include "../src/seekrolo.h"

static int falhas;
#define CHECA(c, ...) do { if (!(c)) { falhas++; printf("FALHOU: "); printf(__VA_ARGS__); printf("\n"); } } while (0)

// Runs `ms` of 16 ms frames toward `alvo`; returns the top speed seen (cards/s)
// and counts distinct card times that crossed the centre.
static float correr(SeekRolo *r, float alvo, int ms, int *cruzou) {
  float top = 0.0f, ant = r->v;
  for (int t = 0; t < ms; t += 16) {
    seekrolo_passo(r, alvo, 0.016f, 0, 100000);
    float c = fabsf(r->v - ant) / 0.016f / SEEKROLO_GRADE_S;
    if (c > top) top = c;
    if (cruzou) *cruzou += (int)fabsf(floorf(r->v / 10.0f) - floorf(ant / 10.0f));
    ant = r->v;
  }
  return top;
}

int main(void) {
  SeekRolo r;
  // 1. Start: centre = the landing, cards every 10 s.
  seekrolo_zerar(&r); seekrolo_passo(&r, 500, 0.016f, 0, 1400);
  CHECA(seekrolo_tempo(&r, 0) == 500 && seekrolo_tempo(&r, 1) == 510 && seekrolo_tempo(&r, -1) == 490, "start cards");
  CHECA(seekrolo_e_alvo(&r, 0), "start: centre is the landing");
  // 2. A 30 s press: three cards pass, the reel settles on the landing.
  { int cruz = 0; float top = correr(&r, 530, 1500, &cruz);
    printf("30 s press: %d cards crossed, top %.1f cards/s\n", cruz, top);
    CHECA(cruz == 3, "30 s: %d crossed", cruz);
    CHECA(top <= SEEKROLO_MAX_CPS + 0.01f, "30 s: top speed %.1f", top);
    CHECA(r.v == 530 && seekrolo_e_alvo(&r, 0) && seekrolo_lugar(&r, 0) == 0.0f, "30 s: settled on the landing (v %.2f)", r.v); }
  // 3. While sliding, cards keep their times (no picture swapped in place).
  seekrolo_zerar(&r); seekrolo_passo(&r, 500, 0.016f, 0, 1400);
  seekrolo_passo(&r, 530, 0.016f, 0, 1400);
  { float t0 = seekrolo_tempo(&r, 0), l0 = seekrolo_lugar(&r, 0);
    seekrolo_passo(&r, 530, 0.016f, 0, 1400);
    int achou = 0;
    for (int i = -3; i <= 3; i++) if (seekrolo_tempo(&r, i) == t0 && seekrolo_lugar(&r, i) < l0) achou = 1;
    CHECA(achou, "slide: the card at %.0f moved on", t0); }
  // 4. A held key at 5 min per press, 9 presses/s: never faster than the cap, never over 3 cards behind.
  seekrolo_zerar(&r); { float alvo = 1000, top = 0, lagMax = 0; seekrolo_passo(&r, alvo, 0.016f, 0, 100000);
    for (int p = 0; p < 20; p++) { alvo += 300; float t = correr(&r, alvo, 112, NULL); if (t > top) top = t;
      float lag = fabsf(alvo - r.v) / 10.0f; if (lag > lagMax) lagMax = lag; }
    printf("held 5 min/press: top %.1f cards/s (jumps excluded), lag %.2f cards\n", top, lagMax);
    CHECA(lagMax <= SEEKROLO_LAG_MAX + 0.01f, "held: lag %.2f", lagMax); }
  // 5. Edges: at 0 the cards behind are hidden, the landing and ahead shown.
  seekrolo_zerar(&r); seekrolo_passo(&r, 0, 0.016f, 0, 1380);
  CHECA(seekrolo_visivel(&r, 0) && !seekrolo_visivel(&r, -1) && seekrolo_visivel(&r, 1), "start: nothing behind 0:00");
  seekrolo_zerar(&r); seekrolo_passo(&r, 1380, 0.016f, 0, 1380);
  CHECA(seekrolo_visivel(&r, 0) && !seekrolo_visivel(&r, 1), "end: nothing past the end");
  // 6. Landing off the grid (a keyframe at 1349.66): centre is exactly it.
  seekrolo_zerar(&r); seekrolo_passo(&r, 1349.66f, 0.016f, 0, 5000);
  CHECA(seekrolo_tempo(&r, 0) == 1349.66f && seekrolo_e_alvo(&r, 0), "keyframe landing in the centre");
  printf(falhas ? "%d failure(s)\n" : "seekrolo: all passed\n", falhas);
  return falhas != 0;
}
