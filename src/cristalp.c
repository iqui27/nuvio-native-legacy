// Ver cristalp.h. Os nomes seguem o .glsl para a comparacao ser linha a linha.
#include "cristalp.h"
#include <math.h>
#include <pthread.h>
#include <stdlib.h>
#include <string.h>
#define CRP_MAX 14
typedef struct { int nivel, lado; GLuint tex; unsigned char *px; int estado; unsigned ger; } CrpVaga;   // estado: 1 calculando, 2 pronto, 3 na placa
static CrpVaga vaga[CRP_MAX];
static pthread_mutex_t trava = PTHREAD_MUTEX_INITIALIZER;
static float mixf(float a, float b, float k) { return a + (b - a) * k; }
static float sat(float v) { return v < 0 ? 0 : v > 1 ? 1 : v; }
static float ss(float a, float b, float x) { x = sat((x - a) / (b - a)); return x * x * (3 - 2 * x); }
static float fr(float v) { return v - floorf(v); }
static float hash(float n) { return fr(sinf(n * 91.7f) * 4375.5f); }
static float smax(float a, float b, float k) { float h = fmaxf(k - fabsf(a - b), 0) / k; return fmaxf(a, b) + h * h * k * 0.25f; }
static float core(float x, float y, float lv, float nivel) {
  float cy = y + 0.26f, g = expf(-(x * x + cy * cy * 1.21f) * mixf(11, 4.2f, lv));
  float n = nivel < 1.5f ? 8 : nivel < 2.5f ? 10 : nivel < 3.5f ? 12 : 14, a = atan2f(x, cy) / 6.2831853f * n, id = floorf(a);
  float tw = 0.62f + 0.55f * hash(id + n) + 0.16f * sinf(id * 2.4f), perto = ss(0.02f, 0.30f, sqrtf(x * x + cy * cy));
  float split = fr(a) >= 0.5f ? 0.08f : -0.08f;
  return g * mixf(1.05f, tw + split, perto);
}
static void ponto(float x, float y, float px, float nivel, float out[4]) {
  static const float NX[4] = { 1, 0, -1, 0 }, NY[4] = { 0, 1, 0, -1 };
  static const float IR[3] = { 0, 0.33f, 0.67f };
  float d = -9, best = -9, sec = -9, nx = 0, ny = 1, lv = nivel / 5, c[3] = { 240 / 255.f, 160 / 255.f, 90 / 255.f };
  for (int i = 0; i < 4; i++) {
    float v = x * NX[i] + y * NY[i] - 0.57f;
    if (v > best) { sec = best; best = v; nx = NX[i]; ny = NY[i]; } else if (v > sec) sec = v;
    d = smax(d, v, 0.62f);
  }
  float ins = -d, seam = best - sec, a = ss(-px, px, ins);
  float gold = ss(3, 4, nivel) * (1 - ss(4, 5, nivel)), plat = ss(4, 5, nivel);
  static const float OU[3] = { 1, 0.70f, 0.20f }, PL[3] = { 0.90f, 0.95f, 1 };
  for (int i = 0; i < 3; i++) c[i] = mixf(mixf(c[i], OU[i], gold * 0.94f), PL[i], plat * 0.62f);
  float s1 = 1 - ss(0.075f - px, 0.075f + px, ins), s2 = (1 - ss(0.185f - px, 0.185f + px, ins)) * (1 - s1), cut = ss(1.5f, 2, nivel);
  float s3 = (1 - ss(0.30f - px, 0.30f + px, ins)) * (1 - s1) * (1 - s2) * cut, sl = s1 * 1.35f + s2 * 0.62f + s3 * 0.20f;
  float Nx = nx * sl, Ny = ny * sl, l = 1 / sqrtf(Nx * Nx + Ny * Ny + 1), Nz = l; Nx *= l; Ny *= l;
  float Rx = 2 * Nz * Nx, Ry = 2 * Nz * Ny, fres = 0.05f + 0.95f * powf(1 - Nz, 1.6f), rx = Nx * 0.4f, ry = Ny * 0.4f, lum = 0.10f + lv * 1.75f;
  float in[3] = { core(x - rx * 0.95f, y - ry * 0.95f, lv, nivel), core(x - rx, y - ry, lv, nivel), core(x - rx * 1.05f, y - ry * 1.05f, lv, nivel) };
  float soft = ss(0.12f, 0.45f, Ry) * (1 - ss(0.72f, 1.02f, Ry)), q = (Rx * 0.82f + Ry * 0.57f - 0.62f) * 7, strip = expf(-q * q);
  q = (Rx + 0.72f) * 6; float left = expf(-q * q) * 0.55f, under = 1 - ss(-0.85f, -0.25f, Ry), luz = soft * 0.75f + strip * 1.1f + left;
  static const float BR[3] = { 1, 0.99f, 0.97f }, BASE[3] = { 0.020f, 0.022f, 0.030f };
  float table = (1 - s1) * (1 - s2) * (1 - s3), sheen = (1 - ss(0, 0.42f, fabsf(x * 0.55f + y * 0.84f - 0.40f))) * table;
  float up = 0.30f + 0.70f * ss(-0.4f, 1, ny), m = ss(0.25f, 1, in[1]), pw = powf(fminf(fmaxf(in[1], 0), 1.2f), 4) * lv * 0.55f;
  float raio = sqrtf(x * x + y * y), glow = expf(-fmaxf(d, 0) * 5.2f) * lv * 0.22f * (1 - ss(0.66f, 1, raio)), col[3], L, med = 0;
  for (int i = 0; i < 3; i++) {
    float v = BASE[i] + c[i] * 0.018f;
    v += mixf(c[i] * c[i] * 1.25f, c[i], m) * in[i] * lum + mixf(c[i], 1, 0.55f) * pw;
    v += (BR[i] * luz + c[i] * (0.25f + lv) * under * 1.1f) * fres * (0.38f + 0.62f * ss(-0.5f, 0.5f, nivel));
    v += sheen * 0.055f + expf(-fabsf(ins - 0.006f) * 150) * 0.62f * up;
    v += mixf(1, c[i], 0.35f) * expf(-fabsf(ins - 0.075f) * 210) * 0.34f * up + mixf(1, c[i], 0.45f) * expf(-fabsf(ins - 0.185f) * 230) * 0.26f * up;
    v += c[i] * expf(-fabsf(ins - 0.30f) * 240) * 0.22f * cut + expf(-seam * 95) * (s1 + s2 * 0.7f) * 0.16f;
    v += (0.5f + 0.5f * cosf(6.2831853f * (IR[i] + Rx * 0.9f + Ry * 0.7f))) * (s1 + s2 * 0.6f) * plat * 0.26f;
    col[i] = v * mixf(0.55f, 1, ss(0, 1, nivel));
  }
  L = 1 / (1 + (col[0] * 0.299f + col[1] * 0.587f + col[2] * 0.114f) * 0.42f);
  for (int i = 0; i < 3; i++) { col[i] *= L; med += col[i] * 0.333f; }
  // O shader soma o halo a cena; aqui ele vira alfa reto, com o mesmo resultado no escuro.
  out[3] = a * 0.94f;
  for (int i = 0; i < 3; i++) { out[i] = sat(mixf(med, col[i], 1.22f)) * a + c[i] * glow * (1 - a); if (out[i] > out[3]) out[3] = out[i]; }
}
static void calcular(unsigned char *dst, int w, int nivel) {
  int n = w <= 128 ? 3 : 1;   // miniatura: mais amostras, para a borda nao serrilhar
  for (int j = 0; j < w; j++) for (int i = 0; i < w; i++) {
    float s[4] = { 0 }, o[4];
    for (int k = 0; k < n * n; k++) {
      ponto(((float)i + ((float)(k % n) + 0.5f) / (float)n) * 2 / (float)w - 1, 1 - ((float)j + ((float)(k / n) + 0.5f) / (float)n) * 2 / (float)w, 2.5f / (float)w, (float)nivel, o);
      for (int c = 0; c < 4; c++) s[c] += o[c];
    }
    for (int c = 0; c < 3; c++) dst[c] = (unsigned char)(sat(s[3] > 0.0001f ? s[c] / s[3] : 0) * 255 + 0.5f);
    dst[3] = (unsigned char)(sat(s[3] / (float)(n * n)) * 255 + 0.5f); dst += 4;
  }
}
static void *fio(void *arg) {
  CrpVaga *v = arg;
  unsigned char *px = malloc((size_t)v->lado * (size_t)v->lado * 4);
  if (px) calcular(px, v->lado, v->nivel);
  pthread_mutex_lock(&trava); v->px = px; v->estado = px ? 2 : 0; pthread_mutex_unlock(&trava);
  return NULL;
}
GLuint cristalp_tex(int nivel, int lado) {
  CrpVaga *v = NULL, *livre = NULL;
  GLuint t = 0;
  pthread_mutex_lock(&trava);
  for (int i = 0; i < CRP_MAX; i++) {
    if (vaga[i].estado && vaga[i].nivel == nivel && vaga[i].lado == lado) v = &vaga[i];
    else if (!vaga[i].estado && !livre) livre = &vaga[i];
  }
  if (v && v->estado == 3 && v->ger != gfx_ctx_geracao()) { v->estado = 0; livre = v; v = NULL; }   // o contexto GL morreu com a textura
  if (!v && livre) {
    pthread_t f;
    livre->nivel = nivel; livre->lado = lado; livre->estado = 1; livre->px = NULL;
    if (pthread_create(&f, NULL, fio, livre)) livre->estado = 0; else pthread_detach(f);
  }
  if (v && v->estado == 2) { v->tex = gfx_tex_rgba_criar(lado, lado, v->px); free(v->px); v->px = NULL; v->ger = gfx_ctx_geracao(); v->estado = v->tex ? 3 : 0; }
  if (v && v->estado == 3) t = v->tex;
  pthread_mutex_unlock(&trava);
  return t;
}
