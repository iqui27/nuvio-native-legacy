// The first-frame gate: does a decoded frame exist yet?
//
// The defect this drives: an absolute position test (pos >= 0.25 s) opens the gate
// on a RESUMED episode before any frame is decoded, because the player reports the
// resume target immediately. Advancement cannot be faked by a static number.
#include "firstframe.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>

static void ok(int cond, const char *what) {
  printf("  %-64s %s\n", what, cond ? "ok" : "FALSE");
  assert(cond);
}

int main(void) {
  NvFirstFrame f;

  // FRESH OPEN AT 0 s: the honest case the old test handled.
  nv_firstframe_reset(&f);
  ok(nv_firstframe_step(&f, 0, 0.0) == 0, "not ready yet -> gate closed");
  ok(nv_firstframe_step(&f, 1, 0.00) == 0, "ready at 0.00 s -> sampled, closed");
  ok(nv_firstframe_step(&f, 1, 0.04) == 0, "advanced 0.04 s -> closed");
  ok(nv_firstframe_step(&f, 1, 0.11) == 1, "advanced 0.11 s -> gate opens");
  ok(nv_firstframe_step(&f, 1, 0.20) == 1, "stays open");

  // RESUMED EPISODE AT 2730 s: the case the old absolute test got WRONG.
  nv_firstframe_reset(&f);
  ok(nv_firstframe_step(&f, 1, 2730.00) == 0, "ready at 2730.00 s -> closed (old test opened here)");
  ok(nv_firstframe_step(&f, 1, 2730.00) == 0, "same sample again -> closed");
  ok(nv_firstframe_step(&f, 1, 2730.05) == 0, "advanced 0.05 s -> still closed");
  ok(nv_firstframe_step(&f, 1, 2730.25) == 1, "advanced 0.25 s -> gate opens");

  // FORWARD JUMP (resume seek landing after pronto): re-bases instead of opening.
  nv_firstframe_reset(&f);
  ok(nv_firstframe_step(&f, 1, 0.0) == 0, "ready at 0.0 s -> sampled, closed");
  ok(nv_firstframe_step(&f, 1, 2730.0) == 0, "forward jump to 2730.0 s -> re-based, closed");
  ok(nv_firstframe_step(&f, 1, 2730.0) == 0, "still at 2730.0 s -> closed");
  ok(nv_firstframe_step(&f, 1, 2730.15) == 1, "advanced 0.15 s from new base -> gate opens");

  // A big static jump is not a frame: the number must MOVE, not merely be large.
  nv_firstframe_reset(&f);
  ok(nv_firstframe_step(&f, 1, 900.0) == 0, "ready at 900 s -> closed");
  ok(nv_firstframe_step(&f, 1, 900.0) == 0, "still 900 s -> closed");
  ok(nv_firstframe_step(&f, 1, 900.09) == 0, "0.09 s short -> closed");
  ok(nv_firstframe_step(&f, 1, 900.10) == 1, "0.10 s -> opens");

  // A BACKWARD SEEK re-bases instead of opening the gate on the old base.
  nv_firstframe_reset(&f);
  ok(nv_firstframe_step(&f, 1, 500.0) == 0, "sampled at 500 s");
  ok(nv_firstframe_step(&f, 1, 120.0) == 0, "seeked back to 120 s -> re-based, closed");
  ok(nv_firstframe_step(&f, 1, 120.2) == 1, "advanced from the new base -> opens");

  // RESET ACROSS SESSIONS: `arrived` must not survive, or the next file fires early.
  nv_firstframe_reset(&f);
  ok(nv_firstframe_step(&f, 1, 10.0) == 0, "new session, 10 s -> closed");
  ok(nv_firstframe_step(&f, 1, 10.5) == 1, "opens once");
  nv_firstframe_reset(&f);
  ok(nv_firstframe_step(&f, 1, 2000.0) == 0, "reopen at 2000 s -> closed again");
  ok(nv_firstframe_step(&f, 1, 2000.5) == 1, "and opens on its own advancement");

  // NOT READY is never a frame, however far the clock runs.
  nv_firstframe_reset(&f);
  ok(nv_firstframe_step(&f, 0, 50.0) == 0, "not ready at 50 s -> closed");
  ok(nv_firstframe_step(&f, 0, 99.0) == 0, "not ready at 99 s -> closed");

  // Negative sentinels and NaN are ignored, not sampled as a base.
  nv_firstframe_reset(&f);
  ok(nv_firstframe_step(&f, 1, -1.0e12) == 0, "huge negative -> ignored");
  ok(nv_firstframe_step(&f, 1, -1.0) == 0, "negative sentinel (-1.0) -> ignored");
  ok(nv_firstframe_step(&f, 1, NAN) == 0, "NaN sample -> ignored");
  ok(nv_firstframe_step(&f, 1, 0.0) == 0, "first real sample (0.0) -> sampled, closed");
  ok(nv_firstframe_step(&f, 1, 0.2) == 1, "advances -> opens");

  // Runtime Tizen version gate for shared libnuvio.so: strictly 6.0 and 6.5.
  ok(nv_firstframe_tizen_ativo(6, 0) == 1, "tizen 6.0 -> active");
  ok(nv_firstframe_tizen_ativo(6, 5) == 1, "tizen 6.5 -> active");
  ok(nv_firstframe_tizen_ativo(7, 0) == 0, "tizen 7.0 (shared NuvioTpk65) -> inactive");
  ok(nv_firstframe_tizen_ativo(7, 5) == 0, "tizen 7.5 -> inactive");
  ok(nv_firstframe_tizen_ativo(8, 0) == 0, "tizen 8.0 -> inactive");
  ok(nv_firstframe_tizen_ativo(9, 0) == 0, "tizen 9.0 -> inactive");
  ok(nv_firstframe_tizen_ativo(10, 0) == 0, "tizen 10.0 -> inactive");
  ok(nv_firstframe_tizen_ativo(0, 0) == 0, "tizen unknown (0.0) -> inactive");
  ok(nv_firstframe_tizen_ativo(-1, 0) == 0, "tizen negative (-1.0) -> inactive");
  ok(nv_firstframe_tizen_ativo(4, 0) == 0, "tizen 4.0 non-TPK40 runtime -> inactive");
  ok(nv_firstframe_tizen_ativo(5, 0) == 0, "tizen 5.0 non-TPK40 runtime -> inactive");
  ok(nv_firstframe_tizen_ativo(5, 5) == 0, "tizen 5.5 non-TPK40 runtime -> inactive");
  ok(nv_firstframe_tizen_ativo(6, 1) == 0, "tizen 6.1 -> inactive");
  ok(nv_firstframe_tizen_ativo(6, 6) == 0, "tizen 6.6 -> inactive");

  printf("firstframe: ok\n");
  return 0;
}
