// Seek gesture of the .tpk (seekgesto.h): simulated Smart Remote key streams.
#include <stdio.h>
#include <math.h>
#include "../src/seekgesto.h"

static int falhas;
#define CHECK(c, ...) do { if (!(c)) { printf("FALHA: " __VA_ARGS__); printf("\n"); falhas++; } } while (0)
#define PERTO(a, b) (fabsf((a) - (b)) < 0.01f)

// Frames at 60 fps between t0 and t1 (glide), returns the distance.
static float deslizar(SeekGesto *g, const SeekParams *p, unsigned t0, unsigned t1) {
  float tot = 0;
  for (unsigned t = t0; t < t1; t += 16) tot += seekgesto_quadro(g, p, t, 0.016f);
  return tot;
}

// Hold from t0 for `ms`: first repeat after `atraso`, then every `rep` ms.
static float segurar(SeekGesto *g, const SeekParams *p, int dir, unsigned t0, unsigned ms,
                     unsigned atraso, unsigned rep, float dur) {
  float tot = seekgesto_tecla(g, p, dir, t0, dur, NULL);
  unsigned prox = t0 + atraso, t;
  for (t = t0; t <= t0 + ms; t += 16) {
    if (t >= prox) { tot += seekgesto_tecla(g, p, dir, t, dur, NULL); prox = t + rep; }
    tot += seekgesto_quadro(g, p, t, 0.016f);
  }
  return tot;
}

int main(void) {
  const float ep = 24 * 60.0f;
  SeekParams p = { 10, 5, 130, 200, 10, 50 };   // mechanism checks; the shipped values are below
  SeekGesto g;
  int m;

  // A single tap: exactly the tap step, at once.
  seekgesto_zerar(&g);
  CHECK(PERTO(seekgesto_tecla(&g, &p, 1, 1000, ep, &m), 10.0f) && m == SEEKG_TOQUE, "first tap = 10 s");
  CHECK(PERTO(deslizar(&g, &p, 1000, 2000), 0.0f), "a tap never glides");

  // Separate taps grow 5% each (stremio-like).
  CHECK(PERTO(seekgesto_tecla(&g, &p, 1, 1500, ep, &m), 10.5f) && m == SEEKG_TOQUE, "second tap = 10.5 s");
  CHECK(PERTO(seekgesto_tecla(&g, &p, 1, 2000, ep, &m), 11.025f), "third tap = 11.025 s");

  // Direction flip halves the remembered step, never under the tap step (owner 28/11: 10 s grid).
  { float s = seekgesto_tecla(&g, &p, -1, 2600, ep, &m);
    CHECK(m == SEEKG_VIRADA && PERTO(s, -10.0f), "flip = -half floored at the tap, got %.3f", s); }

  // Cap: never more than 10% of the duration per step.
  seekgesto_zerar(&g);
  for (int i = 0; i < 200; i++) seekgesto_tecla(&g, &p, 1, 1000 + i * 400, ep, NULL);
  CHECK(PERTO(g.passo, ep * 0.10f), "cap 10%% = 144 s, got %.2f", g.passo);

  // Hold detection: Smart Remote first repeat ~450 ms, then ~100 ms. With the
  // default 200 ms gap the 450 ms one is still a tap, the next ones are a hold.
  seekgesto_zerar(&g);
  seekgesto_tecla(&g, &p, 1, 1000, ep, NULL);
  seekgesto_tecla(&g, &p, 1, 1450, ep, &m); CHECK(m == SEEKG_TOQUE, "450 ms gap with 200 ms threshold = tap");
  seekgesto_tecla(&g, &p, 1, 1550, ep, &m); CHECK(m == SEEKG_SEGURA_INICIO && g.segurando, "100 ms gap = hold");
  seekgesto_tecla(&g, &p, 1, 1650, ep, &m); CHECK(m == SEEKG_REP_IGNORADA, "100 ms < 130 ms throttle: not counted");
  seekgesto_tecla(&g, &p, 1, 1750, ep, &m); CHECK(m == SEEKG_REPETICAO, "200 ms after last counted: counted");

  // With holdGap 500 the first repeat already starts the hold.
  { SeekParams q = p; q.holdGapMs = 500;
    seekgesto_zerar(&g);
    seekgesto_tecla(&g, &q, 1, 1000, ep, NULL);
    seekgesto_tecla(&g, &q, 1, 1450, ep, &m); CHECK(m == SEEKG_SEGURA_INICIO, "holdGap 500: first repeat = hold"); }

  // Throttle makes the remote's repeat rate irrelevant to the growth.
  { SeekGesto a, b; float da, db;
    seekgesto_zerar(&a); seekgesto_zerar(&b);
    da = segurar(&a, &p, 1, 1000, 3000, 450, 100, 7200.0f);
    db = segurar(&b, &p, 1, 1000, 3000, 450, 40, 7200.0f);
    CHECK(fabsf(da - db) / da < 0.08f, "100 ms vs 40 ms repeat: %.0f vs %.0f s", da, db);
    printf("hold 3 s (2 h movie): %.0f s, step now %.1f s, speed %.0f s/s\n", da, a.passo, seekgesto_vel(&a, &p)); }

  // Hold ends with no key for the vivo time; the step stays remembered.
  { float lembrado;
    seekgesto_zerar(&g);
    segurar(&g, &p, 1, 1000, 2000, 450, 100, ep);
    CHECK(g.segurando, "still holding at the end of the stream");
    deslizar(&g, &p, 3000, 3400);
    CHECK(!g.segurando, "hold over after the vivo time");
    lembrado = g.passo;
    // Tap after hold: same remembered step, then grows.
    CHECK(PERTO(seekgesto_tecla(&g, &p, 1, 3500, ep, &m), lembrado) && m == SEEKG_TOQUE,
          "tap after hold = remembered step %.1f", lembrado);
    CHECK(g.passo > lembrado, "and it keeps growing"); }

  // Glide speed = step / throttle.
  seekgesto_zerar(&g);
  seekgesto_tecla(&g, &p, -1, 1000, ep, NULL);
  seekgesto_tecla(&g, &p, -1, 1100, ep, NULL);
  { float v = seekgesto_vel(&g, &p);
    CHECK(PERTO(v, g.passo * 1000.0f / 130.0f), "speed = step/throttle");
    CHECK(seekgesto_quadro(&g, &p, 1110, 0.016f) < 0.0f, "glides backwards"); }

  // Commit forgets everything: next press is a fresh tap step.
  seekgesto_zerar(&g);
  CHECK(PERTO(seekgesto_tecla(&g, &p, 1, 9000, ep, NULL), 10.0f), "after commit: base step again");

  // Short file: cap below the tap step keeps the tap step.
  seekgesto_zerar(&g);
  CHECK(PERTO(seekgesto_tecla(&g, &p, 1, 1000, 60.0f, NULL), 10.0f), "60 s clip: tap 10 s");
  CHECK(PERTO(seekgesto_tecla(&g, &p, 1, 1600, 60.0f, NULL), 10.0f), "60 s clip: no growth past the tap step");

  // THE SHIPPED VALUES (owner, 20/10; 10 s / +28% since 25/11): replay of the
  // TV log. Smart Remote held (repeats ~100-117 ms) = a press each, never a glide.
  { SeekParams d = SEEKG_PADRAO; const float ep2 = 10215.6f;
    float esperado[] = { 10.0f, 12.8f, 16.384f, 20.97152f, 26.84355f };
    float soma = 0.0f;
    unsigned t = 1000;
    seekgesto_zerar(&g);
    for (int i = 0; i < 5; i++, t += (i == 1 ? 362 : 100)) {
      float s2 = seekgesto_tecla(&g, &d, 1, t, ep2, &m);
      CHECK(m == SEEKG_TOQUE && PERTO(s2, esperado[i]), "press %d = %.2f s (got %.2f, mode %d)", i, esperado[i], s2, m);
      CHECK(PERTO(deslizar(&g, &d, t, t + 100), 0.0f), "no glide with the owner's values");
      soma += s2;
    }
    CHECK(soma > 86.5f && soma < 88.0f, "5 presses = an anime opening, 1:27-1:28 (got %.2f s)", soma);
    for (int i = 0; i < 60; i++, t += 100) seekgesto_tecla(&g, &d, 1, t, ep2, NULL);
    CHECK(PERTO(g.passo, ep2 * 0.04f), "cap 4%% of the length = %.1f s, got %.1f", ep2 * 0.04f, g.passo);
    { float antes = g.passo, s3 = seekgesto_tecla(&g, &d, -1, t + 300, ep2, &m);
      CHECK(m == SEEKG_VIRADA && PERTO(s3, -antes * 0.65f), "flip x0.65"); }
    // A frame clock taken BEFORE the key stamp must not end anything.
    { SeekParams h = d; h.holdGapMs = 500;
      seekgesto_zerar(&g);
      seekgesto_tecla(&g, &h, 1, 5000, ep2, NULL); seekgesto_tecla(&g, &h, 1, 5100, ep2, NULL);
      CHECK(g.segurando && seekgesto_quadro(&g, &h, 5090, 0.016f) > 0.0f, "frame clock 10 ms behind the key: still gliding"); } }

  // NEVER FASTER THAN THE SMART REMOTE (owner 23/11/2026, log 11). Key stream
  // with key-press times `teclas` (ms); frames at 60 fps; returns the distance.
  { SeekParams d = SEEKG_PADRAO; const float ep3 = 1497.0f;
    unsigned normal[40], rajada[40]; int nN = 0, nR = 0, i;
    float dn = 0, dr = 0, vMax = 0;
    SeekGesto a, b;
    // A held Smart Remote: first repeat ~360 ms, then every 100 ms, 2 s.
    for (unsigned t = 1000; t <= 3000 && nN < 40; t = nN == 1 ? t + 360 : t + 100) normal[nN++] = t;
    // The same hold, but the main thread stalled 300 ms at 1.8 s: the five
    // repeats queued meanwhile are handled 2 ms apart (stamped when handled).
    for (i = 0; i < nN; i++) {
      unsigned t = normal[i];
      if (t >= 1800 && t < 2100) continue;
      if (t >= 2100 && nR && rajada[nR - 1] < 2100) { for (int k = 0; k < 5 && nR < 40; k++) rajada[nR++] = 2100 + 2u * k; }
      if (nR < 40) rajada[nR++] = t < 2110 ? 2110 : t;
    }
    seekgesto_zerar(&a); seekgesto_zerar(&b);
    { int ia = 0, ib = 0;
      for (unsigned t = 1000; t <= 3300; t += 16) {
        while (ia < nN && normal[ia] <= t) dn += seekgesto_tecla(&a, &d, 1, normal[ia++], ep3, NULL);
        while (ib < nR && rajada[ib] <= t) dr += seekgesto_tecla(&b, &d, 1, rajada[ib++], ep3, NULL);
        dn += seekgesto_quadro(&a, &d, t, 0.016f);
        dr += seekgesto_quadro(&b, &d, t, 0.016f);
        if (seekgesto_vel(&b, &d) > vMax) vMax = seekgesto_vel(&b, &d);
      } }
    printf("burst after a 300 ms stall: %.0f s vs the 100 ms stream %.0f s; glide peak %.0f s/s (step %.1f s)\n",
           dr, dn, vMax, b.passo);
    CHECK(dr <= dn * 1.05f, "a burst after a stall is not faster than holding: %.0f vs %.0f s", dr, dn);
    CHECK(vMax <= b.passo * 1000.0f / SEEKG_DESLIZE_MS + 0.01f, "glide at most one step per 100 ms (%.0f s/s)", vMax);
    // The plain 100 ms stream: every press a jump, never a glide (as before).
    { SeekGesto c; int modo; seekgesto_zerar(&c);
      for (i = 0; i < nN; i++) {
        seekgesto_tecla(&c, &d, 1, normal[i], ep3, &modo);
        CHECK(modo == SEEKG_TOQUE && !c.segurando, "100 ms stream press %d: a jump, no glide (mode %d)", i, modo);
      } }
    // A fast keyboard (40 ms repeats): glides, at the Smart Remote's pace.
    { SeekGesto c; float v; seekgesto_zerar(&c);
      seekgesto_tecla(&c, &d, 1, 1000, ep3, NULL); seekgesto_tecla(&c, &d, 1, 1040, ep3, NULL);
      v = seekgesto_vel(&c, &d);
      CHECK(c.segurando && PERTO(v, c.passo * 10.0f), "40 ms keyboard: glide = step per 100 ms (%.1f s/s)", v); } }

  // LG / Android (SEEKG_OUTROS, owner 28/11): paced like the Smart Remote.
  { SeekParams o = SEEKG_OUTROS; const float ep4 = 1497.0f; SeekGesto c; int modo, jumps = 0, t; float soma = 0;
    // 40 ms repeats for 1 s: one press per 100 ms, every one a jump (no glide).
    seekgesto_zerar(&c);
    for (t = 0; t < 1000; t += 40) { float s = seekgesto_tecla(&c, &o, 1, 1000 + t, ep4, &modo); if (s != 0.0f) jumps++; CHECK(!c.segurando, "outros: no glide at %d", t); }
    CHECK(jumps >= 9 && jumps <= 10, "outros 40 ms: %d jumps in 1 s", jumps);
    // 5 taps 400 ms apart = 1:27.
    seekgesto_zerar(&c);
    for (t = 0; t < 5; t++) soma += seekgesto_tecla(&c, &o, 1, 5000 + 400 * t, 100000.0f, NULL);
    CHECK(fabsf(soma - 87.0f) < 0.2f, "outros: 5 taps = %.1f s", soma);
    // A 100 ms remote: every repeat counts, same as the Smart Remote.
    seekgesto_zerar(&c); jumps = 0;
    for (t = 0; t < 1000; t += 110) if (seekgesto_tecla(&c, &o, 1, 9000 + t, ep4, NULL) != 0.0f) jumps++;
    CHECK(jumps == 10, "outros 110 ms: %d jumps", jumps); }

  if (falhas) { printf("seekgesto: %d falha(s)\n", falhas); return 1; }
  printf("seekgesto: ok\n");
  return 0;
}
