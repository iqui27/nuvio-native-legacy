#include "simkllista.h"
#include "js.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void simkllista_liberar(SimklLista *x) {
  free(x->l); free(x->texto);
  memset(x, 0, sizeof *x);
}

static int linhaComparar(const void *a, const void *b) {
  const SimklepsLinha *x = a, *y = b;
  if (x->t != y->t) return x->t < y->t ? -1 : 1;
  if (x->e != y->e) return x->e < y->e ? -1 : 1;
  return x->nome < y->nome ? -1 : x->nome > y->nome;   // as the body had them
}

#define DATA 26   // "2004-10-05T00:00:00.000Z"

// The same reading of "season" and "episode" as descoberta.c's list.
int simkllista_ler(const char *corpo, SimklLista *x) {
  size_t usado = 0, cabe = 0;
  int n = 0, cap = 0, w = 0;
  memset(x, 0, sizeof *x);
  if (!corpo || js_videos_temporadas_falsas(corpo)) return 0;
  for (const char *p = js_array(corpo, NULL, "videos"); p; p = js_prox(js_fim(p))) cap++;
  if (!cap) return 0;
  cabe = (size_t)cap * (DATA + 122);
  x->l = malloc((size_t)cap * sizeof *x->l);
  x->texto = malloc(cabe);
  if (!x->l || !x->texto) { simkllista_liberar(x); return 0; }
  for (const char *p = js_array(corpo, NULL, "videos"); p && n < cap; p = js_prox(js_fim(p))) {
    const char *f = js_fim(p);
    int t = js_int(p, f, "season", -1), e = js_int(p, f, "episode", 0);
    char *data = x->texto + usado, *nome = data + DATA;
    if (t < 0) t = 1;
    if (t < 1 || e < 1) continue;
    data[0] = nome[0] = 0;
    { char d[40] = "";
      if (!js_texto(p, f, "released", d, sizeof d) || !d[0]) js_texto(p, f, "firstAired", d, sizeof d);
      snprintf(data, DATA, "%.25s", d); }
    if (!js_texto(p, f, "title", nome, 122) || !nome[0]) js_texto(p, f, "name", nome, 122);
    x->l[n++] = (SimklepsLinha){ t, e, data, nome };
    usado += DATA + strlen(nome) + 1;
  }
  qsort(x->l, (size_t)n, sizeof *x->l, linhaComparar);
  for (int i = 0; i < n; i++)
    if (!w || x->l[i].t != x->l[w - 1].t || x->l[i].e != x->l[w - 1].e) x->l[w++] = x->l[i];
  x->n = w;
  if (!w) simkllista_liberar(x);
  return w;
}

int simkllista_foto(const char *corpo, int t, int e, char *foto, size_t tam) {
  char u[2048];
  foto[0] = 0;
  for (const char *p = corpo ? js_array(corpo, NULL, "videos") : NULL; p && !foto[0]; p = js_prox(js_fim(p))) {
    const char *f = js_fim(p);
    int lt = js_int(p, f, "season", -1);
    if ((lt < 0 ? 1 : lt) != t || js_int(p, f, "episode", 0) != e) continue;
    if (js_texto(p, f, "thumbnail", u, sizeof u) && strlen(u) < tam) snprintf(foto, tam, "%s", u);
  }
  return foto[0] != 0;
}
