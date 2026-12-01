#include "perftv.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

int main(void) {
  PerfTv p = {0};
  char line[320], small[8], diag[1024];
  /* Changing aggregation, the strict >33 cutoff, or nearest-rank percentiles
     must break this real formatter/aggregator check. */
  assert(!perftv_frame(&p, "home", 10, 1, 2, 3, 4, line, sizeof line));
  assert(!perftv_frame(&p, "home", 33, 3, 4, 5, 6, line, sizeof line));
  assert(!perftv_frame(&p, "home", 40, 5, 6, 7, 8, line, sizeof line));
  assert(perftv_frame(&p, "detail", 20, 0, 0, 0, 0, line, sizeof line));
  assert(!strcmp(line, "[perf-tv] screen=home frames=3 p50_ms=33.00 p95_ms=40.00 max_ms=40.00 over33=1 uploads_pf=3.000 text_pf=4.000 blur_pf=5.000 glass_pf=6.000"));
  assert(p.frames.n == 1 && !strcmp(p.screen, "detail"));
  assert(perftv_flush(&p, line, sizeof line));
  assert(strstr(line, "screen=detail frames=1") && strstr(line, "p95_ms=20.00"));
  assert(!perftv_flush(&p, line, sizeof line));
  assert(!perftv_frame(&p, "settings", 2999, 0, 0, 0, 0, line, sizeof line));
  assert(perftv_frame(&p, "settings", 1, 0, 0, 0, 0, line, sizeof line));
  assert(strstr(line, "frames=2") && strstr(line, "max_ms=2999.00 over33=1"));
  for (int i = 0; i < FPS_MAX; i++) {
    int emitted = perftv_frame(&p, "home", 0.1, 1, 0, 0, 0, line, sizeof line);
    assert(emitted == (i == FPS_MAX - 1));
  }
  assert(strstr(line, "frames=1200") && strstr(line, "uploads_pf=1.000"));
  perftv_frame(&p, "home", 20, 0, 0, 0, 0, line, sizeof line);
  assert(perftv_flush(&p, small, sizeof small) && small[7] == '\0');
  {
    PerfTvDiag d = {0};
    PerfTvDiagSample s = {
      .frame_ms = 1000, .clr_ms = 8, .prep_ms = 2, .gl_ms = 3,
      .gl_uploads = 1, .tex_uploads = 2, .captures = 1, .blur = 3,
      .tex_bytes = 100, .copy_area = 0.5, .fill35 = 1, .fill44 = 1, .veil_fill = 0.25
    };
    assert(!perftv_diag_frame(&d, &s, "home", "layout=2,row=stage:15", diag, sizeof diag));
    s.frame_ms = 2000;
    assert(perftv_diag_frame(&d, &s, "home", "layout=2,row=stage:15", diag, sizeof diag));
    assert(strstr(diag, "[c9-diag] screen=home n=2 ms=3000"));
    assert(strstr(diag, "clr_avg=8.00") && strstr(diag, "prep_avg=2.00"));
    assert(strstr(diag, "gl_avg=3.00") && strstr(diag, "resto_avg=3.00"));
    assert(strstr(diag, "tex_uploads_pf=2.000 tex_bytes_pf=100"));
    assert(strstr(diag, "captures_pf=1.000 capture_frames=2"));
    assert(strstr(diag, "ctx_mixed=0 ctx=layout=2,row=stage:15"));
    s.frame_ms = 1000;
    assert(!perftv_diag_frame(&d, &s, "home", "layout=2,row=normal:1", diag, sizeof diag));
    s.frame_ms = 2000;
    assert(perftv_diag_frame(&d, &s, "home", "layout=1,row=normal:1", diag, sizeof diag));
    assert(strstr(diag, "ctx_mixed=1 ctx=layout=1,row=normal:1"));
    assert(!perftv_diag_flush(&d, diag, sizeof diag));
  }
  puts("perf-tv formatter/aggregator: PASS");
  return 0;
}
