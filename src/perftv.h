// Opt-in TV measurement. Called only on the render thread; no user data in logs.
#ifndef NV_PERFTV_H
#define NV_PERFTV_H
#include "fpscena.h"

typedef struct {
  FpsAmostra frames;
  char screen[64];
  double elapsed;
  long text, blur, glass;
  int over33;
} PerfTv;

#define PERF_TV_DIAG_CONTEXT_MAX 192
typedef struct {
  double frame_ms, clr_ms, prep_ms, gl_ms;
  int gl_uploads, tex_uploads, captures, blur;
  long tex_bytes;
  double copy_area, fill35, fill44, veil_fill;
} PerfTvDiagSample;

typedef struct {
  int frames, context_mixed;
  int gl_uploads, tex_uploads, captures, capture_frames, capture_max, blur;
  long tex_bytes, tex_bytes_max;
  double elapsed, clr, prep, gl, resto;
  double clr_max, prep_max, gl_max, resto_max;
  double copy_area, fill35, fill44, veil_fill;
  char screen[8], context[PERF_TV_DIAG_CONTEXT_MAX];
} PerfTvDiag;

extern int perftv_enabled;
extern int perftv_uploads, perftv_blur, perftv_glass;
// Flush on screen change, 3 seconds, or the bounded sample capacity.
int perftv_frame(PerfTv *p, const char *screen, double ms, int uploads,
                 int text, int blur, int glass, char *out, size_t cap);
int perftv_flush(PerfTv *p, char *out, size_t cap);
void perftv_diag_reset(PerfTvDiag *p);
int perftv_diag_frame(PerfTvDiag *p, const PerfTvDiagSample *sample,
                      const char *screen, const char *context, char *out, size_t cap);
int perftv_diag_flush(PerfTvDiag *p, char *out, size_t cap);
#endif
