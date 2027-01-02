#ifndef NV_FAROLVOZMOV_H
#define NV_FAROLVOZMOV_H
#include <math.h>
#define FV_ENTRADA_MS 160.0f
#define FV_PULSO_MS 2000.0f
static inline float fv_avancar(float ms, float dt, int reduzido) {
  return reduzido ? FV_ENTRADA_MS : fminf(FV_ENTRADA_MS, ms + fmaxf(dt, 0.0f) * 1000.0f);
}
static inline float fv_opacidade(float ms) { return 0.55f + 0.45f * ms / FV_ENTRADA_MS; }
static inline float fv_pulso(float ms, int reduzido) {
  return reduzido ? 0.66f : 0.725f + 0.275f * cosf(ms / FV_PULSO_MS * 6.2831853f);
}
#endif
