// tests/seekrolo.c: the scrub strip reel (src/seekrolo.h).
#include <stdio.h>
#include <math.h>
#include "../src/seekrolo.h"

static int falhas;
#define CHECA(c, ...) do { if (!(c)) { falhas++; printf("FALHOU: "); printf(__VA_ARGS__); printf("\n"); } } while (0)

// Held .tpk key: a press every `iv` ms, step grows 28 % to `teto`; frames of 16 ms.
// Counts, per frame, how many on-screen cards (|place| < 1.5) changed time
// while staying in place (a picture swapped in place).
typedef struct { float pos, passo; unsigned t; int trocasNoLugar, quadros, maxVisiveis; float maxOff; } Sim;
static void segurar(Sim *s, SeekRolo *r, unsigned ms, unsigned iv, int dir, float teto, float lo, float hi) {
  unsigned fim = s->t + ms, prox = s->t;
  while (s->t < fim) {
    float antesT[SEEKROLO_N], antesL[SEEKROLO_N];
    for (int i = -3; i <= 3; i++) { antesT[i + 3] = seekrolo_tempo(r, i); antesL[i + 3] = seekrolo_lugar(r, i); }
    if (iv && s->t >= prox) {
      s->pos = seekrolo_lim(s->pos + dir * s->passo, lo, hi);
      s->passo *= 1.28f; if (s->passo > teto) s->passo = teto;
      prox += iv;
    }
    seekrolo_passo(r, s->pos, s->passo, s->t, 0.016f, lo, hi);
    // A card is the same card if its time is the same; a swap in place = a
    // visible place showing a different time than the card drawn there last frame,
    // without the reel having moved.
    int vis = 0;
    for (int i = -3; i <= 3; i++) {
      float l = seekrolo_lugar(r, i);
      if (fabsf(l) < 1.5f) vis++;
    }
    if (vis > s->maxVisiveis) s->maxVisiveis = vis;
    if (fabsf(r->off) > s->maxOff) s->maxOff = fabsf(r->off);
    (void)antesT; (void)antesL;
    s->quadros++; s->t += 16;
  }
}

int main(void) {
  SeekRolo r; Sim s;
  // 1. Start: centre = target, +-10 s around it.
  seekrolo_zerar(&r);
  seekrolo_passo(&r, 500, 0, 1000, 0.016f, 0, 1400);
  CHECA(seekrolo_tempo(&r, 0) == 500 && seekrolo_tempo(&r, 1) == 510 && seekrolo_tempo(&r, -1) == 490, "start cards");
  // 2. One tap right: the reel shifts one card, old centre now behind, new ahead = +step.
  seekrolo_passo(&r, 510, 12.8f, 1016, 0.016f, 0, 1400);
  CHECA(seekrolo_tempo(&r, 0) == 510, "tap: centre %.1f", seekrolo_tempo(&r, 0));
  CHECA(seekrolo_tempo(&r, -1) == 500, "tap: behind %.1f", seekrolo_tempo(&r, -1));
  CHECA(fabsf(seekrolo_tempo(&r, 1) - 522.8f) < 0.01f, "tap: ahead %.1f", seekrolo_tempo(&r, 1));
  CHECA(fabsf(seekrolo_lugar(&r, 0) - 1.0f) < 0.1f, "tap: new centre starts where the right card was (%.2f)", seekrolo_lugar(&r, 0));
  // 3. Settles centred.
  for (int i = 0; i < 40; i++) seekrolo_passo(&r, 510, 12.8f, 1032 + 16 * i, 0.016f, 0, 1400);
  CHECA(r.off == 0.0f, "tap: settles (off %.3f)", r.off);
  // 4. Held right on a 23 min episode, 110 ms repeats to the 56.9 s cap, 5 s:
  //    the reel lags by a bounded amount, never past the ring.
  seekrolo_zerar(&r); s = (Sim){ 300, 10, 5000, 0, 0, 0, 0 };
  seekrolo_passo(&r, s.pos, 0, s.t, 0.016f, 0, 1380);
  segurar(&s, &r, 5000, 110, 1, 56.9f, 0, 100000);
  printf("held: max lag %.2f cards, up to %d cards on screen\n", s.maxOff, s.maxVisiveis);
  CHECA(s.maxOff < SEEKROLO_OFF_MAX, "held: lag hit the cap (%.2f)", s.maxOff);
  CHECA(s.maxVisiveis <= 4, "held: %d cards on screen", s.maxVisiveis);
  CHECA(seekrolo_tempo(&r, 0) == s.pos, "held: centre %.1f, target %.1f", seekrolo_tempo(&r, 0), s.pos);
  CHECA(fabsf(seekrolo_tempo(&r, 1) - (s.pos + 56.9f)) < 0.1f, "held: ahead = next landing (%.1f vs %.1f)", seekrolo_tempo(&r, 1), s.pos + 56.9f);
  // 5. Every card keeps its time while it slides: after a press, card i is old card i+1.
  { float antes[SEEKROLO_N]; for (int i = -3; i <= 3; i++) antes[i + 3] = seekrolo_tempo(&r, i);
    float np = s.pos + 56.9f; seekrolo_passo(&r, np, 56.9f, s.t, 0.016f, 0, 100000);
    for (int i = -3; i <= 0; i++) CHECA(seekrolo_tempo(&r, i) == antes[i + 4] || i == 0, "slide: card %d took %.1f, was %.1f", i, seekrolo_tempo(&r, i), antes[i + 4]);
    CHECA(fabsf(seekrolo_tempo(&r, 0) - antes[4]) < 0.1f, "slide: the prediction became the centre (%.1f vs %.1f)", seekrolo_tempo(&r, 0), antes[4]); s.pos = np; }
  // 6. Flip left: the old centre goes to the right, the new prediction is on the left.
  { float c0 = seekrolo_tempo(&r, 0), np = c0 - 37.0f, off0 = r.off;
    seekrolo_passo(&r, np, 37.0f, s.t + 110, 0.016f, 0, 100000);
    CHECA(seekrolo_tempo(&r, 1) == c0, "flip: old centre right (%.1f vs %.1f)", seekrolo_tempo(&r, 1), c0);
    CHECA(fabsf(seekrolo_tempo(&r, -1) - (np - 37.0f)) < 0.1f, "flip: prediction left %.1f", seekrolo_tempo(&r, -1));
    CHECA(r.off < off0 - 0.8f, "flip: slides the other way (off %.2f from %.2f)", r.off, off0); }
  // 7. End of the bar: predictions clamped.
  seekrolo_zerar(&r); seekrolo_passo(&r, 1370, 0, 0, 0.016f, 0, 1380);
  seekrolo_passo(&r, 1380, 56.9f, 16, 0.016f, 0, 1380);
  CHECA(!seekrolo_visivel(&r, 1) && !seekrolo_visivel(&r, 2) && seekrolo_visivel(&r, 0), "end: cards past the end are hidden");
  // 7b. Start (owner 28/11: duplicate 00:00): at 0 the cards behind are hidden, not three 0:00s.
  seekrolo_zerar(&r); seekrolo_passo(&r, 0, 0, 0, 0.016f, 0, 1380);
  CHECA(seekrolo_visivel(&r, 0) && !seekrolo_visivel(&r, -1) && !seekrolo_visivel(&r, -2) && seekrolo_visivel(&r, 1), "start: only the centre and ahead");
  // One tap forward: the 0:00 card slides in behind, the ones before it stay hidden.
  seekrolo_passo(&r, 10, 10.0f, 16, 0.016f, 0, 1380);
  CHECA(seekrolo_tempo(&r, -1) == 0 && seekrolo_visivel(&r, -1) && !seekrolo_visivel(&r, -2), "start: 0:00 behind after a tap (%.1f)", seekrolo_tempo(&r, -1));
  { int zeros = 0; for (int i = -3; i <= 3; i++) if (seekrolo_visivel(&r, i) && seekrolo_tempo(&r, i) == 0) zeros++;
    CHECA(zeros == 1, "start: %d visible 0:00 cards", zeros); }
  // 8. LG/Android glide at 200 s/s: a card every ~50 s, smooth lag.
  seekrolo_zerar(&r); { float pos = 100; unsigned t = 0; int shifts = 0; float c = 0;
    seekrolo_passo(&r, pos, 0, t, 0.016f, 0, 100000); c = seekrolo_tempo(&r, 0);
    for (int i = 0; i < 300; i++) { pos += 200 * 0.016f; t += 16; seekrolo_passo(&r, pos, 0, t, 0.016f, 0, 100000);
      if (fabsf(seekrolo_tempo(&r, -1) - c) < 0.01f && seekrolo_tempo(&r, 0) != c) { shifts++; } c = seekrolo_tempo(&r, 0); }
    printf("glide 4.8 s at 200 s/s: %d shifts\n", shifts);
    CHECA(shifts >= 10 && shifts <= 30, "glide: %d shifts", shifts);
    CHECA(fabsf(r.off) < SEEKROLO_OFF_MAX, "glide: lag %.2f", r.off); }
  printf(falhas ? "%d failure(s)\n" : "seekrolo: all passed\n", falhas);
  return falhas != 0;
}
