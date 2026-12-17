// Benchmark e fuzz da ordenacao estavel por titulo da Biblioteca. A copia de
// referencia e a insercao que estava inline em biblioteca.c; a implementacao
// medida vem de src/ordemtitulo.h, sem duplicar a nova logica aqui.
//
//   bash tests/bibtitulo_bench.sh 6000 3

#include "../src/ordemtitulo.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

static double agoraMs(void) {
  struct timespec ts;
  clock_gettime(CLOCK_MONOTONIC, &ts);
  return (double)ts.tv_sec * 1000.0 + (double)ts.tv_nsec / 1000000.0;
}

static unsigned long long misturar(unsigned long long h, unsigned long long v) {
  return (h ^ v) * 1099511628211ULL;
}

typedef struct {
  char (*titulos)[ORDEMTITULO_TEXTO_MAX];
  int n;
} TitulosCtx;

static int tituloIndice(int v, int n) {
  int i = v >= 0 ? v : -v - 1;
  return i % n;
}

static const char *tituloNoCtx(int v, void *u) {
  TitulosCtx *c = u;
  return c->titulos[tituloIndice(v, c->n)];
}

// Insercao estavel exatamente como a versao anterior da Biblioteca: a chave do
// item corrente era normalizada uma vez por volta externa e a do vizinho era
// renormalizada em cada recuo.
static void insercaoReferencia(int *v, int n, OrdemTituloTexto texto, void *ctx) {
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

static unsigned long long digestOrdem(const int *v, int n, OrdemTituloTexto texto, void *ctx) {
  unsigned long long h = 1469598103934665603ULL;
  h = misturar(h, (unsigned)n);
  for (int i = 0; i < n; i++) {
    const unsigned char *p = (const unsigned char *)texto(v[i], ctx);
    h = misturar(h, (unsigned)v[i]);
    while (*p) h = (h ^ *p++) * 1099511628211ULL;
  }
  return h;
}

static unsigned rndState = 1;
static unsigned rnd(void) {
  rndState = rndState * 1664525u + 1013904223u;
  return rndState >> 8;
}

static void tituloAleatorio(char *dst, unsigned n, int id) {
  static const char *partes[] = {
    "agua", "banana", "abacate", "cidade", "filme", "Água", "Éden",
    "Ωmega", "À Beira", "the", "The", "007", "último", "série"
  };
  snprintf(dst, n, "%s %03d", partes[(unsigned)id % (sizeof partes / sizeof *partes)], id % 17);
}

static int fuzzDiferencial(void) {
  enum { CASOS = 500, MAXN = 180, MAXT = 36 };
  char titulos[MAXT][ORDEMTITULO_TEXTO_MAX];
  int a[MAXN], b[MAXN];
  rndState = 1;
  for (int caso = 0; caso < CASOS; caso++) {
    int nt = 1 + (int)(rnd() % MAXT);
    int n = 1 + (int)(rnd() % MAXN);
    TitulosCtx ctx = { titulos, nt };
    for (int i = 0; i < nt; i++) tituloAleatorio(titulos[i], sizeof titulos[i], i);
    for (int i = 0; i < n; i++) {
      int id = (int)(rnd() % (unsigned)nt);
      a[i] = b[i] = (rnd() & 1) ? id : -id - 1;
    }
    insercaoReferencia(a, n, tituloNoCtx, &ctx);
    ordemtitulo_estavel(b, n, tituloNoCtx, &ctx);
    if (memcmp(a, b, (size_t)n * sizeof *a)) {
      fprintf(stderr, "bibtitulo fuzz divergiu caso=%d n=%d\n", caso, n);
      return 1;
    }
  }
  puts("bibtitulo fuzz: PASS 500 casos");
  return 0;
}

static double medir(void (*ordenar)(int *, int, OrdemTituloTexto, void *),
                    int *dst, const int *fonte, int n, OrdemTituloTexto texto, void *ctx,
                    unsigned long long *digest) {
  double a, b;
  memcpy(dst, fonte, (size_t)n * sizeof *dst);
  a = agoraMs();
  ordenar(dst, n, texto, ctx);
  b = agoraMs();
  *digest = digestOrdem(dst, n, texto, ctx);
  return b - a;
}

int main(int argc, char **argv) {
  int n = argc > 1 ? atoi(argv[1]) : 6000;
  int voltas = argc > 2 ? atoi(argv[2]) : 3;
  char (*titulos)[ORDEMTITULO_TEXTO_MAX];
  int *fonte, *a, *b;
  double *antiga, *nova;
  unsigned long long da = 0, dn = 0;
  TitulosCtx ctx;
  if (n < 2 || n > 20000 || voltas < 1 || fuzzDiferencial()) return 2;
  titulos = malloc((size_t)n * sizeof *titulos);
  fonte = malloc((size_t)n * sizeof *fonte);
  a = malloc((size_t)n * sizeof *a);
  b = malloc((size_t)n * sizeof *b);
  antiga = malloc((size_t)voltas * sizeof *antiga);
  nova = malloc((size_t)voltas * sizeof *nova);
  if (!titulos || !fonte || !a || !b || !antiga || !nova) return 2;
  // Pior caso canonico da insercao: entradas ja em ordem alfabeticamente
  // invertida. O sufixo Unicode mantem o normalizador UTF-8 no caminho quente.
  for (int i = 0; i < n; i++) {
    snprintf(titulos[i], sizeof titulos[i], "titulo %06d Água", n - i);
    fonte[i] = i;
  }
  ctx.titulos = titulos; ctx.n = n;
  for (int v = 0; v < voltas; v++) {
    antiga[v] = medir(insercaoReferencia, a, fonte, n, tituloNoCtx, &ctx, &da);
    nova[v] = medir(ordemtitulo_estavel, b, fonte, n, tituloNoCtx, &ctx, &dn);
    if (da != dn || memcmp(a, b, (size_t)n * sizeof *a)) {
      fprintf(stderr, "ordem divergiu: digest ref=%llx novo=%llx\n", da, dn);
      return 1;
    }
    printf("bibtitulo_bench volta=%d antes=%.2f ms depois=%.2f ms digest=%llx\n",
           v, antiga[v], nova[v], dn);
  }
  for (int lado = 0; lado < 2; lado++) {
    double *t = lado ? nova : antiga;
    for (int i = 1; i < voltas; i++) {
      double x = t[i];
      int j = i - 1;
      while (j >= 0 && t[j] > x) { t[j + 1] = t[j]; j--; }
      t[j + 1] = x;
    }
  }
  printf("bibtitulo_bench: PASS itens=%d voltas=%d antes=%.2f ms depois=%.2f ms digest=%llx\n",
         n, voltas, antiga[voltas / 2], nova[voltas / 2], dn);
  free(titulos); free(fonte); free(a); free(b); free(antiga); free(nova);
  return 0;
}
