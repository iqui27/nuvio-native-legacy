// Ver vinil.h.
#include "vinil.h"
#include <math.h>
#include <pthread.h>
#include <stdlib.h>
#include <string.h>
#define LADO 800
#define NMAX 64
static pthread_mutex_t trava = PTHREAD_MUTEX_INITIALIZER;
static struct { int n, dur[NMAX]; unsigned char *px; int estado; GLuint tex; unsigned ger; } d;   // 1 pintando, 2 pronto, 3 na placa
void vinil_sulco(const int *dur, int n, int i, float *fora, float *dentro) {
  float tot = 0, ate = 0, med = 0;
  int k, q = 0;
  for (k = 0; k < n; k++) if (dur[k] > 0) { med += (float)dur[k]; q++; }
  med = q ? med / (float)q : 1.0f;
  for (k = 0; k < n; k++) { float v = dur[k] > 0 ? (float)dur[k] : med; if (k < i) ate += v; tot += v; }
  if (tot <= 0) tot = 1;
  *fora = VINIL_FORA - (VINIL_FORA - VINIL_DENTRO) * ate / tot;
  *dentro = *fora - (VINIL_FORA - VINIL_DENTRO) * (i < n && dur[i] > 0 ? (float)dur[i] : med) / tot;
}
static float ss(float a, float b, float x) { x = (x - a) / (b - a); x = x < 0 ? 0 : x > 1 ? 1 : x; return x * x * (3 - 2 * x); }
static void *fio(void *arg) {
  int *q = arg, n = q[0], x, y, k;
  unsigned char *px = malloc((size_t)LADO * LADO * 4);
  float lim[NMAX + 1], px1 = 2.0f / LADO;
  for (k = 0; k < n; k++) { float f, g; vinil_sulco(q + 1, n, k, &f, &g); lim[k] = f; lim[k + 1] = g; }
  for (y = 0; px && y < LADO; y++) for (x = 0; x < LADO; x++) {
    float u = ((float)x + 0.5f) * px1 - 1, v = ((float)y + 0.5f) * px1 - 1, r = sqrtf(u * u + v * v), t = atan2f(v, u), c = 0.052f, sep = 0, br, fino;
    unsigned char *o = px + ((size_t)y * LADO + (size_t)x) * 4;
    for (k = 0; k <= n; k++) { float e = fabsf(r - lim[k]); if (e < 0.0055f) sep = fmaxf(sep, 1 - e / 0.0055f); }
    fino = sinf(r * 780.0f) * 0.5f + 0.5f;                               // os sulcos finos
    c += r < lim[0] && r > lim[n] ? 0.020f * fino * (1 - sep) : 0.010f;
    // O brilho do vinil e da luz da sala: dois leques parados, mais fortes onde ha sulco.
    br = powf(fabsf(cosf(t - 2.55f)), 34.0f) * 0.40f + powf(fabsf(cosf(t - 3.75f)), 60.0f) * 0.22f;
    c += br * (0.35f + 0.65f * fino) * ss(0.30f, 0.42f, r) * (1 - 0.8f * sep);
    c += 0.10f * ss(0.984f, 0.994f, r);                                   // a borda pega luz
    c = c > 1 ? 1 : c;
    o[0] = (unsigned char)(c * 250); o[1] = (unsigned char)(c * 252); o[2] = (unsigned char)(fminf(1, c * 1.06f) * 255);
    o[3] = (unsigned char)(255 * (1 - ss(1 - 1.6f * px1, 1, r)));
  }
  pthread_mutex_lock(&trava);
  if (d.n == n && !memcmp(d.dur, q + 1, sizeof *q * (size_t)n) && px) { d.px = px; d.estado = 2; } else { free(px); if (d.estado == 1) d.estado = 0; }
  pthread_mutex_unlock(&trava);
  free(q);
  return NULL;
}
GLuint vinil_tex(const int *dur, int n) {
  GLuint t = 0;
  if (n < 1) return 0;
  if (n > NMAX) n = NMAX;
  pthread_mutex_lock(&trava);
  if (d.estado != 1 && (d.n != n || memcmp(d.dur, dur, sizeof *dur * (size_t)n) || (d.estado == 3 && d.ger != gfx_ctx_geracao()))) {
    if (d.estado == 3 && d.ger == gfx_ctx_geracao()) gfx_tex_rgba_destruir(d.tex);
    free(d.px); d.px = NULL; d.tex = 0; d.n = n; memcpy(d.dur, dur, sizeof *dur * (size_t)n); d.estado = 0;
  }
  if (!d.estado) {
    int *q = malloc(sizeof *q * (size_t)(n + 1));
    pthread_t f;
    if (q) { q[0] = n; memcpy(q + 1, dur, sizeof *q * (size_t)n); d.estado = 1; if (pthread_create(&f, NULL, fio, q)) { free(q); d.estado = 0; } else pthread_detach(f); }
  }
  if (d.estado == 2) { d.tex = gfx_tex_rgba_criar(LADO, LADO, d.px); free(d.px); d.px = NULL; d.ger = gfx_ctx_geracao(); d.estado = d.tex ? 3 : 0; }
  if (d.estado == 3) t = d.tex;
  pthread_mutex_unlock(&trava);
  return t;
}
