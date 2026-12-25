// Ver avrecorte.h.
#include "avrecorte.h"
#include "tex_cache.h"
#include <SDL2/SDL.h>
#include <SDL2/SDL_image.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define AVREC_N    24
#define AVREC_LADO 256      // basta para 96 px de layout em 4K

static float dist(const unsigned char *p, const float *c) {
  float r = p[0] - c[0], g = p[1] - c[1], b = p[2] - c[2];
  return sqrtf(r * r + g * g + b * b);
}

int avrec_recortar(unsigned char *px, int w, int h) {
  float m[3] = { 0, 0, 0 }, dp = 0;
  int n = 0, x, y, k, topo, *fila, ini = 0, fim = 0, tem = 0;
  unsigned char *fora;
  if (w < 8 || h < 8) return 0;
  for (k = 0; k < w * h; k++) if (px[k * 4 + 3] < 250) tem++;
  if (tem > w * h / 50) return 2;                 // ja veio recortado
  // A borda: a linha de cima e os lados ate 60% (o busto encosta embaixo).
  topo = h * 6 / 10;
  for (k = 0; k < 2; k++) {
    for (x = 0; x < w + 2 * topo; x++) {
      int px_ = x < w ? x : x < w + topo ? 0 : w - 1, py = x < w ? 0 : x < w + topo ? x - w : x - w - topo;
      const unsigned char *p = px + ((size_t)py * w + px_) * 4;
      if (!k) { m[0] += p[0]; m[1] += p[1]; m[2] += p[2]; n++; }
      else dp += dist(p, m);
    }
    if (!k) { m[0] /= n; m[1] /= n; m[2] /= n; }
  }
  if (dp / n > 16.0f) return 0;                   // foto: nao ha fundo liso
  fora = calloc((size_t)w * h, 1);
  fila = malloc(sizeof(int) * (size_t)w * h);
  if (!fora || !fila) { free(fora); free(fila); return 0; }
  #define POE(i) do { if (!fora[i]) { fora[i] = 1; fila[fim++] = (i); } } while (0)
  for (x = 0; x < w; x++) if (dist(px + (size_t)x * 4, m) < 40) POE(x);
  for (y = 0; y < h; y++) {
    if (dist(px + (size_t)y * w * 4, m) < 40) POE(y * w);
    if (dist(px + ((size_t)y * w + w - 1) * 4, m) < 40) POE(y * w + w - 1);
  }
  while (ini < fim) {
    int i = fila[ini++], cx = i % w, cy = i / w;
    static const int DX[4] = { 1, -1, 0, 0 }, DY[4] = { 0, 0, 1, -1 };
    for (k = 0; k < 4; k++) {
      int nx = cx + DX[k], ny = cy + DY[k], j;
      if (nx < 0 || ny < 0 || nx >= w || ny >= h) continue;
      j = ny * w + nx;
      if (!fora[j] && dist(px + (size_t)j * 4, m) < 34) POE(j);
    }
  }
  // UM CIRCULO DE COR DENTRO DO FUNDO (os bichos do Nuvio): o contorno do que
  // sobrou e um circulo e tem uma cor so. Sai o circulo tambem, crescendo da
  // metade de cima; o que vazou para dentro dele (camisa branca) volta.
  { int x0 = w, x1 = 0, y0 = h, y1 = 0, b = 0, c = 0;
    float r, cx, cy, m2[3] = { 0, 0, 0 }, d2 = 0;
    for (y = 0; y < h; y++) for (x = 0; x < w; x++) if (!fora[y * w + x]) {
      if (x < x0) x0 = x; if (x > x1) x1 = x; if (y < y0) y0 = y; if (y > y1) y1 = y; }
    r = (x1 - x0 + 1) * 0.5f; cx = (x0 + x1) * 0.5f; cy = y0 + r;
    if (r > w * 0.25f && y1 > cy) {
      for (k = 0; k < 360; k++) {
        float an = k * 0.0174533f, sx = cosf(an), sy = -fabsf(sinf(an));   // so em cima
        int ix = (int)(cx + sx * r * 0.95f), iy = (int)(cy + sy * r * 0.95f), ox = (int)(cx + sx * r * 1.05f), oy = (int)(cy + sy * r * 1.05f);
        int dentro = ix >= 0 && iy >= 0 && ix < w && iy < h && !fora[iy * w + ix];
        int livre = ox < 0 || oy < 0 || ox >= w || oy >= h || fora[oy * w + ox];
        b++; if (dentro && livre) { const unsigned char *p = px + ((size_t)iy * w + ix) * 4; c++; m2[0] += p[0]; m2[1] += p[1]; m2[2] += p[2]; }
      }
      if (c > b * 92 / 100) {
        m2[0] /= c; m2[1] /= c; m2[2] /= c;
        for (k = 0; k < 360; k++) { float an = k * 0.0174533f; int ix = (int)(cx + cosf(an) * r * 0.95f), iy = (int)(cy - fabsf(sinf(an)) * r * 0.95f);
          if (ix >= 0 && iy >= 0 && ix < w && iy < h) d2 += dist(px + ((size_t)iy * w + ix) * 4, m2); }
        if (d2 / 360 < 14) {
          ini = fim = 0;
          for (y = 0; y < h; y++) for (x = 0; x < w; x++) { float ex = x - cx, ey = y - cy; fora[y * w + x] = ex * ex + ey * ey > (r - 1.5f) * (r - 1.5f); }
          for (k = 0; k < 1440; k++) { float an = k * 0.0043633f; int q;
            for (q = 2; q < 6; q++) { int ix = (int)(cx + cosf(an) * (r - q)), iy = (int)(cy - sinf(an) * (r - q));
              if (ix >= 0 && iy >= 0 && ix < w && iy < h && iy < cy + r * 0.55f && dist(px + ((size_t)iy * w + ix) * 4, m2) < 44) POE(iy * w + ix); } }
          while (ini < fim) { int i = fila[ini++], qx = i % w, qy = i / w; static const int DX[4] = { 1, -1, 0, 0 }, DY[4] = { 0, 0, 1, -1 };
            for (k = 0; k < 4; k++) { int nx = qx + DX[k], ny = qy + DY[k], j; if (nx < 0 || ny < 0 || nx >= w || ny >= h) continue; j = ny * w + nx;
              if (!fora[j] && dist(px + (size_t)j * 4, m2) < 40) POE(j); } }
          m[0] = m2[0]; m[1] = m2[1]; m[2] = m2[2];
        }
      }
    } }
  #undef POE
  fim = 0; for (k = 0; k < w * h; k++) fim += fora[k] != 0;
  if (fim < w * h / 12 || fim > w * h * 97 / 100) { free(fora); free(fila); return 0; }
  // Beirada: quem encosta no fundo mistura as duas cores. O alfa sai da
  // distancia ate o fundo, e a cor do fundo sai da mistura.
  for (y = 0; y < h; y++) for (x = 0; x < w; x++) {
    int i = y * w + x, viz = 0, dx, dy;
    unsigned char *p = px + (size_t)i * 4;
    if (fora[i]) { p[3] = 0; continue; }
    for (dy = -2; dy <= 2; dy++) for (dx = -2; dx <= 2; dx++) {
      int nx = x + dx, ny = y + dy;
      if (nx >= 0 && ny >= 0 && nx < w && ny < h && fora[ny * w + nx]) viz++;
    }
    if (viz) {
      float a = (dist(p, m) - 22.0f) / 84.0f;
      if (a < 0) a = 0;
      if (a > 1) a = 1;
      if (a < 1 && a > 0.02f)
        for (k = 0; k < 3; k++) { float v = (p[k] - (1 - a) * m[k]) / a; p[k] = (unsigned char)(v < 0 ? 0 : v > 255 ? 255 : v); }
      p[3] = (unsigned char)(a * 255.0f + 0.5f);
    }
  }
  // O fundo transparente guarda a cor do desenho ao lado, para o filtro da GPU
  // nao puxar a cor antiga para a beirada.
  for (k = 0; k < 3; k++)
    for (y = 0; y < h; y++) for (x = 0; x < w; x++) {
      unsigned char *p = px + ((size_t)y * w + x) * 4;
      int dx, dy, q = 0, s[3] = { 0, 0, 0 };
      if (p[3] || fora[y * w + x] == 2) continue;
      for (dy = -1; dy <= 1; dy++) for (dx = -1; dx <= 1; dx++) {
        int nx = x + dx, ny = y + dy; const unsigned char *o;
        if (nx < 0 || ny < 0 || nx >= w || ny >= h) continue;
        o = px + ((size_t)ny * w + nx) * 4;
        if (o[3] > 40 || fora[ny * w + nx] == 2) { s[0] += o[0]; s[1] += o[1]; s[2] += o[2]; q++; }
      }
      if (q) { p[0] = s[0] / q; p[1] = s[1] / q; p[2] = s[2] / q; fora[y * w + x] = 2; }
    }
  free(fora); free(fila);
  return 1;
}

enum { VAZIO = 0, ESPERA, FAZENDO, PRONTO, SUBIU, NEGADO };
typedef struct { char url[320], arq[700]; SDL_atomic_t st; unsigned char *px; int w, h; GLuint tex; Uint32 uso; } Item;
static Item itens[AVREC_N];

static int fio(void *u) {
  Item *it = u;
  SDL_Surface *s = IMG_Load(it->arq), *c = s ? SDL_ConvertSurfaceFormat(s, SDL_PIXELFORMAT_RGBA32, 0) : NULL;
  int ok = 0;
  if (s) SDL_FreeSurface(s);
  if (c && c->w > 0 && c->h > 0) {
    // Media por area ate AVREC_LADO: a conta e a textura ficam pequenas.
    int f = (c->w > c->h ? c->w : c->h) / AVREC_LADO, w, h, x, y, k, i, j;
    if (f < 1) f = 1;
    w = c->w / f; h = c->h / f;
    it->px = malloc((size_t)w * h * 4);
    if (it->px) {
      for (y = 0; y < h; y++) for (x = 0; x < w; x++) {
        unsigned t[4] = { 0, 0, 0, 0 };
        for (j = 0; j < f; j++) for (i = 0; i < f; i++) {
          const unsigned char *p = (unsigned char *)c->pixels + (y * f + j) * c->pitch + (x * f + i) * 4;
          for (k = 0; k < 4; k++) t[k] += p[k];
        }
        for (k = 0; k < 4; k++) it->px[((size_t)y * w + x) * 4 + k] = (unsigned char)(t[k] / (unsigned)(f * f));
      }
      it->w = w; it->h = h;
      ok = avrec_recortar(it->px, w, h);
      if (!ok) { free(it->px); it->px = NULL; }
      else {      // apara as margens: quadrado, centrado e encostado embaixo
        int x0 = w, x1 = -1, y0 = h, y1 = -1, lado;
        unsigned char *q;
        for (y = 0; y < h; y++) for (x = 0; x < w; x++) if (it->px[((size_t)y * w + x) * 4 + 3] > 24) {
          if (x < x0) x0 = x;
          if (x > x1) x1 = x;
          if (y < y0) y0 = y;
          if (y > y1) y1 = y; }
        // Busto que encosta embaixo e e mais alto que largo: fica o rosto. A roupa escura sumiria no
        // vidro e deixaria uma cabeca miuda no alto da caixa.
        // Ombro e largo na base; queixo e estreito, e esse nao se corta.
        { int base = 0, yb = y1 > 3 ? y1 - 3 : y1;
          for (x = x0; x <= x1; x++) base += it->px[((size_t)yb * w + x) * 4 + 3] > 24;
          if (ok == 1 && y1 >= h - 2 && y1 - y0 > x1 - x0 && base * 10 > (x1 - x0) * 8) y1 = y0 + (x1 - x0); }
        lado = x1 - x0 > y1 - y0 ? x1 - x0 + 1 : y1 - y0 + 1;
        if (x1 > x0 && (q = calloc((size_t)lado * lado, 4)) != NULL) {
          int dx = (lado - (x1 - x0 + 1)) / 2, dy = lado - (y1 - y0 + 1);
          for (y = y0; y <= y1; y++) memcpy(q + ((size_t)(y - y0 + dy) * lado + dx) * 4, it->px + ((size_t)y * w + x0) * 4, (size_t)(x1 - x0 + 1) * 4);
          free(it->px); it->px = q; it->w = it->h = lado;
        }
      }
    }
  }
  if (c) SDL_FreeSurface(c);
  SDL_AtomicSet(&it->st, ok ? PRONTO : NEGADO);
  return 0;
}

GLuint avrec_textura(const char *url) {
  int i, livre = -1;
  Uint32 ag = SDL_GetTicks();
  Item *it = NULL;
  if (!url || !url[0] || strlen(url) >= sizeof itens[0].url) return 0;
  for (i = 0; i < AVREC_N; i++) {
    int st = SDL_AtomicGet(&itens[i].st);
    if (st != VAZIO && !strcmp(itens[i].url, url)) { it = &itens[i]; break; }
    if (st == FAZENDO || st == PRONTO) continue;
    if (livre < 0 || st == VAZIO || (SDL_AtomicGet(&itens[livre].st) != VAZIO && (Sint32)(itens[i].uso - itens[livre].uso) < 0)) livre = i;
  }
  if (!it) {
    if (livre < 0) return 0;
    it = &itens[livre];
    if (it->tex) { gfx_tex_esquecer(it->tex); glDeleteTextures(1, &it->tex); it->tex = 0; }
    snprintf(it->url, sizeof it->url, "%s", url);
    SDL_AtomicSet(&it->st, ESPERA);
  }
  it->uso = ag;
  switch (SDL_AtomicGet(&it->st)) {
    case ESPERA: {
      const char *arq;
      SDL_Thread *t;
      (void)tex_obter_larg(url, 96.0f);            // quem baixa e o cache de sempre
      arq = strstr(url, "://") ? tex_arquivo(url) : url;
      if (!arq || !arq[0]) return 0;
      snprintf(it->arq, sizeof it->arq, "%s", arq);
      SDL_AtomicSet(&it->st, FAZENDO);
      t = SDL_CreateThread(fio, "avrecorte", it);
      if (t) SDL_DetachThread(t); else SDL_AtomicSet(&it->st, NEGADO);
      return 0;
    }
    case PRONTO:
      glGenTextures(1, &it->tex);
      glBindTexture(GL_TEXTURE_2D, it->tex);
      glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
      glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
      glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
      glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
      glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
      glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, it->w, it->h, 0, GL_RGBA, GL_UNSIGNED_BYTE, it->px);
      gfx_tex_esquecer(0);
      free(it->px); it->px = NULL;
      SDL_AtomicSet(&it->st, SUBIU);
      return it->tex;
    case SUBIU: return it->tex;
  }
  return 0;
}

int avrec_desenhar(GfxRect r, const char *url, float a) {
  GLuint t = avrec_textura(url);
  if (!t) return 0;
  gfx_tex_aspect_atual = 0.0f;
  gfx_rect(r, t, GFX_TEXTO, 0, 0, 0, 0, 1, 1, 1, a);
  return 1;
}
