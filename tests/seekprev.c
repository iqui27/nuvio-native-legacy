// tests/seekprev.c: the scrub strip's predicted landing (src/seekprev.h).
#include <stdio.h>
#include <math.h>
#include "../src/seekprev.h"

static int falhas;
#define CHECA(c, ...) do { if (!(c)) { falhas++; printf("FALHOU: "); printf(__VA_ARGS__); printf("\n"); } } while (0)

// Frames of 16 ms; presses every `intervalo` ms jumping `passo` (grown 28 %
// a press up to `teto`), like seekgesto on a held Smart Remote.
typedef struct { float pos, passo; unsigned t; int trocas; float ult; } Sim;
static void quadros(Sim *s, SeekPrev *p, unsigned ms, unsigned intervalo, int dir, float teto, float lo, float hi) {
  unsigned fim = s->t + ms, prox = s->t;
  while (s->t < fim) {
    if (intervalo && s->t >= prox) {
      s->pos += dir * s->passo; if (s->pos < lo) s->pos = lo; if (s->pos > hi) s->pos = hi;
      s->passo *= 1.28f; if (s->passo > teto) s->passo = teto;
      prox += intervalo;
    }
    float m = seekprev_passo(p, s->pos, s->t, lo, hi);
    if (m != s->ult) { s->trocas++; s->ult = m; }
    s->t += 16;
  }
}

int main(void) {
  SeekPrev p; Sim s;
  // 1. Taps every 600 ms: always the target.
  seekprev_zerar(&p); s = (Sim){ 1000, 10, 5000, 0, -1 };
  for (int i = 0; i < 6; i++) {
    quadros(&s, &p, 600, 600, 1, 10, 0, 8340);
    CHECA(seekprev_passo(&p, s.pos, s.t, 0, 8340) == s.pos, "tap %d shows %.1f, target %.1f", i, p.mostrado, s.pos);
  }
  // 2. Held right, 110 ms repeats, growing to the 330 s cap, 5 s.
  seekprev_zerar(&p); s = (Sim){ 100, 10, 5000, 0, -1 };
  int presses = 0, adiante = 1;
  { unsigned fim = s.t + 5000, prox = s.t;
    while (s.t < fim) {
      if (s.t >= prox) { s.pos += s.passo; s.passo *= 1.28f; if (s.passo > 330) s.passo = 330; prox += 110; presses++; }
      float m = seekprev_passo(&p, s.pos, s.t, 0, 20000);
      if (m != s.ult) { s.trocas++; s.ult = m; }
      if (p.rapido && m < s.pos) adiante = 0;
      s.t += 16;
    } }
  printf("held 5 s: %d presses, %d strip pictures\n", presses, s.trocas);
  CHECA(s.trocas <= 20 && s.trocas < presses / 2, "held: %d pictures for %d presses", s.trocas, presses);
  CHECA(adiante, "held: a predicted picture behind the target");
  CHECA(p.rapido && p.mostrado > s.pos, "held: no prediction ahead (shown %.0f, target %.0f)", p.mostrado, s.pos);
  // 3. Let go: within SEEKPREV_PARADO_MS + a frame, the real target.
  { float alvo = s.pos; unsigned t0 = s.t; float m = 0;
    while (s.t - t0 <= SEEKPREV_PARADO_MS + 16) { m = seekprev_passo(&p, alvo, s.t, 0, 20000); s.t += 16; }
    CHECA(m == alvo, "let go: shows %.1f, lands %.1f", m, alvo); }
  // 4. Flip while fast: the target at once.
  seekprev_zerar(&p); s = (Sim){ 4000, 330, 5000, 0, -1 };
  quadros(&s, &p, 1000, 110, 1, 330, 0, 20000);
  CHECA(p.rapido, "flip setup not fast");
  s.pos -= 214; s.t += 110;
  { float m = seekprev_passo(&p, s.pos, s.t, 0, 20000); CHECA(m == s.pos, "flip: shows %.1f, target %.1f", m, s.pos); }
  // 5. Near the end: never past it.
  seekprev_zerar(&p); s = (Sim){ 7000, 330, 5000, 0, -1 };
  quadros(&s, &p, 400, 110, 1, 330, 0, 8340);
  CHECA(p.mostrado <= 8340.0f, "end: shows %.1f past 8340", p.mostrado);
  // 6. LG/Android glide: 200 s/s moved every frame.
  seekprev_zerar(&p); s = (Sim){ 100, 0, 5000, 0, -1 };
  for (unsigned i = 0; i < 5000 / 16; i++) {
    s.pos += 200.0f * 0.016f;
    float m = seekprev_passo(&p, s.pos, s.t, 0, 20000);
    if (m != s.ult) { s.trocas++; s.ult = m; }
    s.t += 16;
  }
  printf("glide 5 s: %d strip pictures\n", s.trocas);
  CHECA(s.trocas <= 16, "glide: %d pictures", s.trocas);
  // 7. Slow glide (60 s/s): follows the target.
  seekprev_zerar(&p); s = (Sim){ 100, 0, 5000, 0, -1 };
  for (unsigned i = 0; i < 100; i++) { s.pos += 1.0f; float m = seekprev_passo(&p, s.pos, s.t, 0, 20000); if (i > 2) CHECA(m == s.pos, "slow glide frame %u", i); s.t += 16; }
  // 8. Taps after a hold (330 s remembered) every 400 ms: always the target.
  seekprev_zerar(&p); s = (Sim){ 1000, 330, 5000, 0, -1 };
  { int erros = 0; unsigned fim = s.t + 3000, prox = s.t;
    while (s.t < fim) {
      if (s.t >= prox) { s.pos += 330; prox += 400; }
      if (seekprev_passo(&p, s.pos, s.t, 0, 20000) != s.pos) erros++;
      s.t += 16;
    }
    CHECA(!erros, "slow taps at 330 s: %d frames off the target", erros); }
  printf(falhas ? "%d failure(s)\n" : "seekprev: all passed\n", falhas);
  return falhas != 0;
}
