#include "perftv.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
  double samples[FPS_MAX];
  int count, chunks, summaries;
  int win, frames;
  char summary[512];
} Capture;

static void collect(const char *line, void *ctx) {
  Capture *capture = ctx;
  char prefix[128];
  snprintf(prefix, sizeof prefix, "[perf-tv-ms] screen=home2 win=%d n=%d ms=",
           capture->win, capture->frames);
  assert(strlen(line) < 512 && !capture->summaries);
  if (!strncmp(line, "[perf-tv] ", 10)) {
    snprintf(prefix, sizeof prefix, "[perf-tv] screen=home2 frames=%d win=%d ",
             capture->frames, capture->win);
    assert(!strncmp(line, prefix, strlen(prefix)));
    strcpy(capture->summary, line);
    capture->summaries++;
    return;
  }
  assert(!strncmp(line, prefix, strlen(prefix)));
  const char *cursor = line + strlen(prefix);
  int start = capture->count;
  for (;;) {
    char *end;
    assert(capture->count < FPS_MAX);
    capture->samples[capture->count++] = strtod(cursor, &end);
    assert(end > cursor && (*end == ',' || !*end));
    assert(end - cursor >= 5 && end[-4] == '.');
    if (!*end) break;
    cursor = end + 1;
  }
  assert(capture->count - start <= 32);
  capture->chunks++;
}

static void check_emit(void) {
  PerfTv perf = {0};
  Capture capture = {0};
  for (int window = 0; window < 2; window++) {
    capture = (Capture){.win = window + 1, .frames = 100};
    for (int frame = 0; frame < 100; frame++)
      perftv_frame_emit(&perf, "home2", window && frame >= 80 ? 20 : 13,
                        1, 2, 3, 4, collect, &capture);
    assert(!capture.chunks && !capture.summaries);
    perftv_flush_emit(&perf, collect, &capture);
    perftv_flush_emit(&perf, collect, &capture);
    assert(capture.count == 100 && capture.chunks == 4 && capture.summaries == 1);
    for (int frame = 0; frame < 100; frame++)
      assert(capture.samples[frame] == (window && frame >= 80 ? 20 : 13));
    assert(strstr(capture.summary, window ? "p95_ms=20.00" : "p95_ms=13.00"));
    assert(strstr(capture.summary, "uploads_pf=1.000 text_pf=2.000 blur_pf=3.000 glass_pf=4.000"));
  }
  capture = (Capture){.win = 3, .frames = FPS_MAX};
  for (int frame = 0; frame < FPS_MAX; frame++)
    perftv_frame_emit(&perf, "home2", 0.1, 0, 0, 0, 0, collect, &capture);
  assert(capture.count == FPS_MAX && capture.chunks == (FPS_MAX + 31) / 32);
  assert(capture.summaries == 1 && !perf.frames.n);
  for (int frame = 0; frame < FPS_MAX; frame++) assert(capture.samples[frame] == 0.1);
  capture = (Capture){.win = 4, .frames = 2};
  perftv_frame_emit(&perf, "home2", 2999, 0, 0, 0, 0, collect, &capture);
  perftv_frame_emit(&perf, "home2", 1, 0, 0, 0, 0, collect, &capture);
  assert(capture.summaries == 1 && capture.count == 2 && capture.samples[0] == 2999);
  capture = (Capture){.win = 5, .frames = 1};
  double invalid[] = {NAN, INFINITY, -INFINITY, -1};
  for (size_t index = 0; index < sizeof invalid / sizeof invalid[0]; index++)
    assert(!perftv_frame_emit(&perf, "home2", invalid[index], 0, 0, 0, 0, collect, &capture));
  assert(!perf.frames.n && !capture.chunks);
  perftv_frame_emit(&perf, "home2", 33.34, 0, 0, 0, 0, collect, &capture);
  perftv_frame_emit(&perf, "detail", 20, 0, 0, 0, 0, collect, &capture);
  assert(capture.summaries == 1 && capture.count == 1 && capture.samples[0] == 33.34);
  assert(perf.frames.n == 1 && perf.frames.ms[0] == 20 && !strcmp(perf.screen, "detail"));
}

static void check_late(void) {
  PerfTv p = {0};
  char line[320];
  static const struct { int hz; double normal, late; int over33; } panel[] = {
    {24, 41.7, 62.6, 3}, {30, 33.4, 50.1, 3}, {50, 20, 30.1, 0}, {60, 16.7, 25.1, 0}, {120, 8.4, 12.6, 0},
  };
  for (size_t i = 0; i < sizeof panel / sizeof panel[0]; i++) {
    char want[64];
    perftv_hz = panel[i].hz;
    perftv_frame(&p, "home", panel[i].normal, 0, 0, 0, 0, line, sizeof line);
    perftv_frame(&p, "home", 1499.0 / panel[i].hz, 0, 0, 0, 0, line, sizeof line);
    perftv_frame(&p, "home", panel[i].late, 0, 0, 0, 0, line, sizeof line);
    assert(perftv_flush(&p, line, sizeof line));
    snprintf(want, sizeof want, "over33=%d ", panel[i].over33);
    assert(strstr(line, want));
    assert(!strcmp(strstr(line, "glass_pf="), "glass_pf=0.000 over1p5=1"));
  }
  // A window that began before the rate was known reports no count.
  perftv_hz = 0;
  perftv_frame(&p, "home", 40, 0, 0, 0, 0, line, sizeof line);
  perftv_hz = 60;
  perftv_frame(&p, "home", 40, 0, 0, 0, 0, line, sizeof line);
  assert(perftv_flush(&p, line, sizeof line) && !strstr(line, "over1p5"));
  perftv_hz = 0;
}

int main(void) {
  PerfTv p = {0};
  char line[320], small[8];
  /* Changing aggregation, the strict >33 cutoff, or nearest-rank percentiles
     must break this real formatter/aggregator check. */
  assert(!perftv_frame(&p, "home", 10, 1, 2, 3, 4, line, sizeof line));
  assert(!perftv_frame(&p, "home", 33, 3, 4, 5, 6, line, sizeof line));
  assert(!perftv_frame(&p, "home", 40, 5, 6, 7, 8, line, sizeof line));
  assert(perftv_frame(&p, "detail", 20, 0, 0, 0, 0, line, sizeof line));
  assert(!strcmp(line, "[perf-tv] screen=home frames=3 win=1 p50_ms=33.00 p95_ms=40.00 max_ms=40.00 over33=1 uploads_pf=3.000 text_pf=4.000 blur_pf=5.000 glass_pf=6.000"));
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
  check_emit();
  check_late();
  puts("perf-tv formatter/aggregator: PASS");
  return 0;
}
