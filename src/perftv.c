#include "perftv.h"
#include <stdio.h>
#include <string.h>

int perftv_enabled;
int perftv_uploads, perftv_blur, perftv_glass;

int perftv_flush(PerfTv *p, char *out, size_t cap) {
  int n = p->frames.n;
  if (!n) return 0;
  snprintf(out, cap, "[perf-tv] screen=%s frames=%d p50_ms=%.2f p95_ms=%.2f max_ms=%.2f over33=%d uploads_pf=%.3f text_pf=%.3f blur_pf=%.3f glass_pf=%.3f",
           p->screen, n, fps_percentil(&p->frames, 50), fps_percentil(&p->frames, 95),
           fps_pior(&p->frames), p->over33, (double)p->frames.upl / n,
           (double)p->text / n, (double)p->blur / n, (double)p->glass / n);
  memset(p, 0, sizeof *p);
  return 1;
}

int perftv_frame(PerfTv *p, const char *screen, double ms, int uploads,
                 int text, int blur, int glass, char *out, size_t cap) {
  int emitted = 0;
  if (p->frames.n && strcmp(p->screen, screen)) emitted = perftv_flush(p, out, cap);
  if (!p->frames.n) snprintf(p->screen, sizeof p->screen, "%s", screen);
  fps_add(&p->frames, ms, uploads);
  p->elapsed += ms;
  p->over33 += ms > 33.0;
  p->text += text; p->blur += blur; p->glass += glass;
  // A transition emits the previous window first; keep this new sample.
  if (!emitted && (p->elapsed >= 3000 || p->frames.n == FPS_MAX))
    emitted = perftv_flush(p, out, cap);
  return emitted;
}

void perftv_diag_reset(PerfTvDiag *p) {
  if (p) memset(p, 0, sizeof *p);
}

int perftv_diag_flush(PerfTvDiag *p, char *out, size_t cap) {
  int n;
  if (!p || !out || !cap || !(n = p->frames)) return 0;
  snprintf(out, cap,
           "[c9-diag] screen=%s n=%d ms=%.0f clr_avg=%.2f clr_max=%.2f prep_avg=%.2f prep_max=%.2f gl_avg=%.2f gl_max=%.2f resto_avg=%.2f resto_max=%.2f gl_uploads_pf=%.3f tex_uploads_pf=%.3f tex_bytes_pf=%.0f tex_bytes_max=%ld captures_pf=%.3f capture_frames=%d capture_max=%d blur_pf=%.3f copy_area_pf=%.3f fill35_pf=%.3f fill44_pf=%.3f veil_fill_pf=%.3f ctx_mixed=%d ctx=%s",
           p->screen, n, p->elapsed,
           p->clr / n, p->clr_max, p->prep / n, p->prep_max,
           p->gl / n, p->gl_max, p->resto / n, p->resto_max,
           (double)p->gl_uploads / n, (double)p->tex_uploads / n,
           (double)p->tex_bytes / n, p->tex_bytes_max,
           (double)p->captures / n, p->capture_frames, p->capture_max,
           (double)p->blur / n, p->copy_area / n,
           p->fill35 / n, p->fill44 / n, p->veil_fill / n,
           p->context_mixed, p->context);
  memset(p, 0, sizeof *p);
  return 1;
}

int perftv_diag_frame(PerfTvDiag *p, const PerfTvDiagSample *s,
                      const char *screen, const char *context, char *out, size_t cap) {
  int emitted = 0, first;
  double resto;
  if (!p || !s || !screen || !context || !out || !cap) return 0;
  if (p->frames && strcmp(p->screen, screen)) emitted = perftv_diag_flush(p, out, cap);
  first = !p->frames;
  if (first) {
    snprintf(p->screen, sizeof p->screen, "%s", screen);
    snprintf(p->context, sizeof p->context, "%s", context);
  } else {
    if (strcmp(p->context, context)) p->context_mixed = 1;
    snprintf(p->context, sizeof p->context, "%s", context);
  }
  resto = s->clr_ms - s->prep_ms - s->gl_ms;
  p->frames++;
  p->elapsed += s->frame_ms;
  p->clr += s->clr_ms; if (s->clr_ms > p->clr_max) p->clr_max = s->clr_ms;
  p->prep += s->prep_ms; if (s->prep_ms > p->prep_max) p->prep_max = s->prep_ms;
  p->gl += s->gl_ms; if (s->gl_ms > p->gl_max) p->gl_max = s->gl_ms;
  p->resto += resto;
  if (first || resto > p->resto_max) p->resto_max = resto;
  p->gl_uploads += s->gl_uploads;
  p->tex_uploads += s->tex_uploads;
  p->tex_bytes += s->tex_bytes;
  if (s->tex_bytes > p->tex_bytes_max) p->tex_bytes_max = s->tex_bytes;
  p->captures += s->captures;
  if (s->captures) p->capture_frames++;
  if (s->captures > p->capture_max) p->capture_max = s->captures;
  p->blur += s->blur;
  p->copy_area += s->copy_area;
  p->fill35 += s->fill35;
  p->fill44 += s->fill44;
  p->veil_fill += s->veil_fill;
  if (!emitted && (p->elapsed >= 3000.0 || p->frames == FPS_MAX))
    emitted = perftv_diag_flush(p, out, cap);
  return emitted;
}
