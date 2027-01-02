#include "perftv.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

int perftv_enabled;
int perftv_uploads, perftv_blur, perftv_glass;
int perftv_hz;

int perftv_flush(PerfTv *p, char *out, size_t cap) {
  int n = p->frames.n;
  if (!n) return 0;
  unsigned int win = p->win + 1;
  snprintf(out, cap, "[perf-tv] screen=%s frames=%d win=%u p50_ms=%.2f p95_ms=%.2f max_ms=%.2f over33=%d uploads_pf=%.3f text_pf=%.3f blur_pf=%.3f glass_pf=%.3f",
           p->screen, n, win, fps_percentil(&p->frames, 50), fps_percentil(&p->frames, 95),
           fps_pior(&p->frames), p->over33, (double)p->frames.upl / n,
           (double)p->text / n, (double)p->blur / n, (double)p->glass / n);
  // So com a taxa conhecida na janela inteira: sem ela o zero seria falso.
  size_t used = strlen(out);
  if (p->timed == n) snprintf(out + used, cap - used, " over1p5=%d", p->late);
  memset(p, 0, sizeof *p);
  p->win = win;
  return 1;
}

int perftv_flush_emit(PerfTv *p, PerfTvEmitFn emit, void *ctx) {
  char line[512];
  if (!p->frames.n) return 0;
  for (int first = 0; first < p->frames.n; ) {
    size_t used = snprintf(line, sizeof line, "[perf-tv-ms] screen=%s win=%u n=%d ms=",
                           p->screen, p->win + 1, p->frames.n);
    int next = first;
    while (next < p->frames.n && next - first < 32) {
      int written = snprintf(line + used, sizeof line - used, "%s%.3f",
                             next == first ? "" : ",", p->frames.ms[next]);
      if (written < 0 || (size_t)written >= sizeof line - used) {
        line[used] = '\0';
        break;
      }
      used += (size_t)written;
      next++;
    }
    if (next == first) break;
    emit(line, ctx);
    first = next;
  }
  perftv_flush(p, line, sizeof line);
  emit(line, ctx);
  return 1;
}

static int frame(PerfTv *p, const char *screen, double ms, int uploads,
                 int text, int blur, int glass, char *out, size_t cap,
                 PerfTvEmitFn emit, void *ctx) {
  int emitted = 0;
  if (!isfinite(ms) || ms < 0) return 0;
  if (p->frames.n && strcmp(p->screen, screen))
    emitted = emit ? perftv_flush_emit(p, emit, ctx) : perftv_flush(p, out, cap);
  if (!p->frames.n) snprintf(p->screen, sizeof p->screen, "%s", screen);
  fps_add(&p->frames, ms, uploads);
  p->elapsed += ms;
  p->over33 += ms > 33.0;
  // over33 acusa todo quadro normal de uma tela de 30 Hz; este segue o periodo.
  if (perftv_hz > 0) { p->timed++; p->late += ms * perftv_hz > 1500.0; }
  p->text += text; p->blur += blur; p->glass += glass;
  // A transition emits the previous window first; keep this new sample.
  if (!emitted && (p->elapsed >= 3000 || p->frames.n == FPS_MAX))
    emitted = emit ? perftv_flush_emit(p, emit, ctx) : perftv_flush(p, out, cap);
  return emitted;
}

int perftv_frame(PerfTv *p, const char *screen, double ms, int uploads,
                 int text, int blur, int glass, char *out, size_t cap) {
  return frame(p, screen, ms, uploads, text, blur, glass, out, cap, NULL, NULL);
}

int perftv_frame_emit(PerfTv *p, const char *screen, double ms, int uploads,
                      int text, int blur, int glass, PerfTvEmitFn emit, void *ctx) {
  return frame(p, screen, ms, uploads, text, blur, glass, NULL, 0, emit, ctx);
}
