// SEEK STRIP PREDICTION (owner 27/11/2026): which point the scrub strip shows.
// A held key on the .tpk jumps up to 330 s every ~110 ms (seekgesto.h), and
// the strip used to follow the bar's spring glide (posVis), which sweeps
// through every point between two presses: ~50 different pictures a second,
// and the tile maker sent to each of them. Now:
//  - Slow (taps, a slow glide): the strip shows the seek TARGET (posSeg), the
//    spot this press lands on, never the in-between glide.
//  - Fast (measured speed >= SEEKPREV_RAPIDO s/s): it shows the PREDICTED
//    landing, target + speed x SEEKPREV_LEAD_S, and keeps it for
//    SEEKPREV_TROCA_MS before predicting again: a few pictures a second, and
//    the tile maker gets a head start on the tile the knob is heading to.
//  - Stopped (no move for SEEKPREV_PARADO_MS) or a direction flip: back to the
//    target at once, so letting go shows where the seek really lands.
// The speed is measured from posSeg itself (jump / time since the previous
// move), so it works for the .tpk's jumps and LG/Android's glide alike.
// Pure: no SDL, no globals (tests/seekprev.c).
#ifndef NV_SEEKPREV_H
#define NV_SEEKPREV_H

#define SEEKPREV_RAPIDO   150.0f   // s/s: a held key past its first few presses
#define SEEKPREV_LEAD_S   0.4f     // look-ahead: about the time to make one tile
#define SEEKPREV_TROCA_MS 400u     // a predicted picture stays at least this long
#define SEEKPREV_PARADO_MS 300u    // no move this long: the key was let go

typedef struct {
  int iniciado, rapido;
  float ultPos, vel, mostrado;
  unsigned ultMexeu, escolheu;
} SeekPrev;

static inline void seekprev_zerar(SeekPrev *p) {
  p->iniciado = 0; p->rapido = 0; p->vel = 0.0f;
}

// One frame of a scrub: `pos` = the seek target now, `agora` in ms. Returns
// the point the strip shows, inside [lo, hi].
static inline float seekprev_passo(SeekPrev *p, float pos, unsigned agora, float lo, float hi) {
  if (!p->iniciado) {
    p->iniciado = 1; p->rapido = 0; p->vel = 0.0f;
    p->ultPos = p->mostrado = pos; p->ultMexeu = p->escolheu = agora;
    return pos;
  }
  float d = pos - p->ultPos;
  if (d != 0.0f) {
    unsigned dtMs = agora - p->ultMexeu;
    if (dtMs < 10u) dtMs = 10u;
    float vi = d * 1000.0f / (float)dtMs;
    // After a pause (a tap after the hold, 330 s remembered) one jump is not a
    // speed: only moves closer than SEEKPREV_PARADO_MS count.
    if (dtMs >= SEEKPREV_PARADO_MS) { p->vel = 0.0f; p->rapido = 0; }
    else if (vi * p->vel < 0.0f) { p->vel = 0.0f; p->rapido = 0; }   // flipped: homing in
    else p->vel += (vi - p->vel) * 0.5f;
    p->ultPos = pos; p->ultMexeu = agora;
  } else if (agora - p->ultMexeu >= SEEKPREV_PARADO_MS) {
    p->vel = 0.0f; p->rapido = 0;
  }
  if (p->vel < SEEKPREV_RAPIDO && p->vel > -SEEKPREV_RAPIDO) {
    p->rapido = 0;
    p->mostrado = pos;
    return pos;
  }
  // Fast. A new prediction on entering, every SEEKPREV_TROCA_MS, or once the
  // target has passed the shown point.
  int passou = p->vel > 0.0f ? pos > p->mostrado : pos < p->mostrado;
  if (!p->rapido || agora - p->escolheu >= SEEKPREV_TROCA_MS || passou) {
    float m = pos + p->vel * SEEKPREV_LEAD_S;
    p->mostrado = m < lo ? lo : m > hi ? hi : m;
    p->escolheu = agora; p->rapido = 1;
  }
  return p->mostrado;
}

#endif
