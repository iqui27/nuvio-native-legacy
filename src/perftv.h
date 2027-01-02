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
  int late, timed;   // atrasos e quadros com a taxa da tela conhecida
  unsigned int win;
} PerfTv;

extern int perftv_enabled;
extern int perftv_uploads, perftv_blur, perftv_glass;
extern int perftv_hz;   // taxa real da tela (sem teto de 60); 0 = desconhecida
// Flush on screen change, 3 seconds, or the bounded sample capacity.
int perftv_frame(PerfTv *p, const char *screen, double ms, int uploads,
                 int text, int blur, int glass, char *out, size_t cap);
int perftv_flush(PerfTv *p, char *out, size_t cap);
typedef void (*PerfTvEmitFn)(const char *line, void *ctx);
int perftv_frame_emit(PerfTv *p, const char *screen, double ms, int uploads,
                      int text, int blur, int glass, PerfTvEmitFn emit, void *ctx);
int perftv_flush_emit(PerfTv *p, PerfTvEmitFn emit, void *ctx);
#endif
