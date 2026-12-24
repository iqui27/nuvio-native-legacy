#ifndef NUVIO_HORIZONTE_H
#define NUVIO_HORIZONTE_H
#include <stdlib.h>
#include <string.h>
/* Horizonte de uma arte 16:9: por coluna, onde termina o ceu liso ligado ao
 * topo da faixa. So a previa de Perfis usa (p8DesenharCinema). A faixa e a que
 * o painel de 450 px mostra da arte de 1080 com ancora 0.59.
 * out[c] = altura do ceu em 1/510 da faixa (255 = metade).
 * Devolve 0 quando nao ha horizonte claro: rosto, interior, ceu ate a base. */
#define HORIZ_N 320
#define HORIZ_ALT 180
#define HORIZ_Y0 0.344f
#define HORIZ_Y1 0.761f
static inline int horizonte_px(const unsigned char *px, int w, int h, int pitch,
                               int gx, float fy, int c) {
  int x = (2 * gx + 1) * w / (2 * HORIZ_N), y = (int)(fy * (float)h), s = 0, j;
  if (x > w - 2) x = w - 2;
  if (y > h - 2) y = h - 2;
  if (y < 0) y = 0;
  for (j = 0; j < 4; j++) s += px[(size_t)(y + j / 2) * (size_t)pitch + (size_t)(x + j % 2) * 4 + (size_t)c];
  return s / 4;
}
static inline int horizonte_medir(const unsigned char *px, int w, int h, int pitch,
                                  unsigned char out[HORIZ_N]) {
  enum { T = 62, B = 137, L = B - T };   /* linhas da faixa na grade de 180 */
  unsigned char (*g)[3], *m;
  int *fila, ini = 0, fim = 0, x, y, c, soma = 0, com = 0, ok = 1;
  if (!px || w < 2 || h < 2 || w * 10 < h * 16 || w * 10 > h * 19) return 0;
  g = malloc((size_t)L * HORIZ_N * 3);
  m = calloc((size_t)L * HORIZ_N, 1);
  fila = malloc((size_t)L * HORIZ_N * sizeof *fila);
  if (!g || !m || !fila) { free(g); free(m); free(fila); return 0; }
  for (y = 0; y < L; y++) for (x = 0; x < HORIZ_N; x++) for (c = 0; c < 3; c++)
    g[y * HORIZ_N + x][c] = (unsigned char)horizonte_px(px, w, h, pitch, x, ((float)(T + y) + 0.5f) / HORIZ_ALT, c);
  /* Semente so em trecho liso de 5% da largura: textura miuda nao e ceu. */
  for (x = 0; x < HORIZ_N; ) {
    int f = x + 1, lisa = 1;
    while (f < HORIZ_N && lisa) {
      for (c = 0; c < 3; c++) if (abs(g[f][c] - g[f - 1][c]) > 8) lisa = 0;
      if (lisa) f++;
    }
    if (f - x >= HORIZ_N / 20) for (; x < f; x++) { m[x] = 1; fila[fim++] = x; }
    x = f;
  }
  while (ini < fim) {
    static const int dx[3] = { 0, 1, -1 }, dy[3] = { 1, 0, 0 };
    int at = fila[ini++], k;
    for (k = 0; k < 3; k++) {
      int nx = at % HORIZ_N + dx[k], ny = at / HORIZ_N + dy[k], n = ny * HORIZ_N + nx, passa = 1;
      if (nx < 0 || nx >= HORIZ_N || ny >= L || m[n]) continue;
      for (c = 0; c < 3; c++)
        if (abs(g[n][c] - g[at][c]) > 8 || abs(g[n][c] - g[nx][c]) > 48) passa = 0;
      if (passa) { m[n] = 1; fila[fim++] = n; }
    }
  }
  for (x = 0; x < HORIZ_N && ok; x++) {
    int prof = 0, melhor = -1, k;
    float yb;
    while (prof < L && m[prof * HORIZ_N + x]) prof++;
    if (prof * 100 > L * 48) { ok = 0; break; }
    if (prof > 2) com++;
    soma += prof;
    /* Refina na resolucao da arte: o maior salto vertical perto da borda. */
    yb = ((float)(T + prof)) / HORIZ_ALT;
    if (prof > 1) {
      float centro = yb;
      for (k = -8; k <= 8; k++) {
        float fy = centro + (float)k / (HORIZ_ALT * 6.0f);
        int s = 0;
        for (c = 0; c < 3; c++)
          s += abs(horizonte_px(px, w, h, pitch, x, fy + 1.0f / (HORIZ_ALT * 6.0f), c) -
                   horizonte_px(px, w, h, pitch, x, fy - 1.0f / (HORIZ_ALT * 6.0f), c));
        if (s > melhor) { melhor = s; yb = fy; }
      }
    }
    yb = (yb - HORIZ_Y0) / (HORIZ_Y1 - HORIZ_Y0) * 510.0f;
    out[x] = (unsigned char)(yb < 0.0f ? 0.0f : yb > 255.0f ? 255.0f : yb);
  }
  /* Encosta ingreme: fica com o vizinho mais baixo, senao sobra lasca de ceu. */
  if (ok) {
    unsigned char ant = out[0];
    for (x = 0; x < HORIZ_N; x++) {
      unsigned char eu = out[x], prox = x + 1 < HORIZ_N ? out[x + 1] : eu;
      out[x] = ant > eu ? ant : eu;
      if (prox > out[x]) out[x] = prox;
      ant = eu;
    }
  }
  free(g); free(m); free(fila);
  /* Ceu em pelo menos 70% das colunas e 6% da altura media. */
  return ok && com * 10 >= HORIZ_N * 7 && soma * 100 >= L * HORIZ_N * 6;
}
#endif
