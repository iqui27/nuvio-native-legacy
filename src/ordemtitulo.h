#ifndef NV_ORDEMTITULO_H
#define NV_ORDEMTITULO_H

#include "buscanorm.h"
#include <stdlib.h>
#include <string.h>

// Ordenacao estavel por titulo normalizado, sem depender de qsort nem de
// estado global. A biblioteca pode juntar CAT_CAP_MAX + SALVOS_MAX +
// TRAKT_VISTOS_MAX entradas; a insercao antiga renormalizava o vizinho em
// cada recuo e virava dezenas de milhoes de comparacoes numa grade invertida.
// O merge sort mantem exatamente o mesmo resultado estavel com um rascunho de
// n inteiros (no maximo ~72 KiB no Android, ~49 KiB nas demais TVs). Sem essa
// memoria minuscula, cai no mesmo insertion sort de antes — mais lento, mas
// correto.
#define ORDEMTITULO_TEXTO_MAX 160

typedef const char *(*OrdemTituloTexto)(int valor, void *ctx);

static int ordemtitulo_cmp(OrdemTituloTexto texto, void *ctx, int a, int b) {
  char na[ORDEMTITULO_TEXTO_MAX], nb[ORDEMTITULO_TEXTO_MAX];
  busca_normalizar(texto(a, ctx), na, sizeof na);
  busca_normalizar(texto(b, ctx), nb, sizeof nb);
  return strcmp(na, nb);
}

static void ordemtitulo_insercao(int *v, int n, OrdemTituloTexto texto, void *ctx) {
  for (int i = 1; i < n; i++) {
    int x = v[i], j = i - 1;
    char titulo[ORDEMTITULO_TEXTO_MAX];
    busca_normalizar(texto(x, ctx), titulo, sizeof titulo);
    while (j >= 0) {
      char outro[sizeof titulo];
      busca_normalizar(texto(v[j], ctx), outro, sizeof outro);
      if (strcmp(outro, titulo) <= 0) break;
      v[j + 1] = v[j];
      j--;
    }
    v[j + 1] = x;
  }
}

static void ordemtitulo_merge_rec(int *v, int *tmp, int ini, int fim,
                                  OrdemTituloTexto texto, void *ctx) {
  int meio;
  if (fim - ini <= 24) {
    ordemtitulo_insercao(v + ini, fim - ini, texto, ctx);
    return;
  }
  meio = ini + (fim - ini) / 2;
  ordemtitulo_merge_rec(v, tmp, ini, meio, texto, ctx);
  ordemtitulo_merge_rec(v, tmp, meio, fim, texto, ctx);
  // As metades ja estao ordenadas; igualdade fica na esquerda e preserva a
  // ordem de entrada, exatamente como a insercao estavel.
  if (ordemtitulo_cmp(texto, ctx, v[meio - 1], v[meio]) <= 0) return;
  int x = ini, y = meio, k = ini;
  while (x < meio && y < fim) {
    if (ordemtitulo_cmp(texto, ctx, v[x], v[y]) <= 0) tmp[k++] = v[x++];
    else tmp[k++] = v[y++];
  }
  while (x < meio) tmp[k++] = v[x++];
  while (y < fim) tmp[k++] = v[y++];
  memcpy(v + ini, tmp + ini, (size_t)(fim - ini) * sizeof *v);
}

static void ordemtitulo_estavel(int *v, int n, OrdemTituloTexto texto, void *ctx) {
  int *tmp;
  if (!v || n < 2 || !texto) return;
  tmp = malloc((size_t)n * sizeof *tmp);
  if (!tmp) {
    ordemtitulo_insercao(v, n, texto, ctx);
    return;
  }
  ordemtitulo_merge_rec(v, tmp, 0, n, texto, ctx);
  free(tmp);
}

#endif
