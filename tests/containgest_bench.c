// Benchmark e digest diferencial da ingestao de snapshots da biblioteca da
// conta. O script compila duas vezes o mesmo harness: uma com contalib.c da
// base e outra com contalib.c da branch. O digest cobre retorno, itens finais
// byte a byte e a sequencia de remocoes remotas observada no espelho local.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "contalib.h"

int testSalvosRemovidosN(void);
const char *testSalvosRemovido(int i);
void testSalvosRemovidosZerar(void);

#ifdef NV_TEST_MALLOC
static int nvSucessosAntesFalha = -1, nvMallocsVistos, nvJaFalhou;
void *nvTestMalloc(size_t tam) {
  if (nvSucessosAntesFalha >= 0 && !nvJaFalhou &&
      nvMallocsVistos++ >= nvSucessosAntesFalha) {
    nvJaFalhou = 1;
    return NULL;
  }
  return calloc(1, tam);
}
static void armarFalhaMalloc(int sucessos) {
  nvSucessosAntesFalha = sucessos;
  nvMallocsVistos = 0;
  nvJaFalhou = 0;
}
static void desarmarFalhaMalloc(void) { nvSucessosAntesFalha = -1; }
#else
static void armarFalhaMalloc(int sucessos) { (void)sucessos; }
static void desarmarFalhaMalloc(void) {}
#endif

static double agoraMs(void) {
  struct timespec ts;
  clock_gettime(CLOCK_MONOTONIC, &ts);
  return (double)ts.tv_sec * 1000.0 + (double)ts.tv_nsec / 1000000.0;
}

static unsigned long long misturar(unsigned long long h, unsigned long long v) {
  h ^= v + 0x9e3779b97f4a7c15ULL + (h << 6) + (h >> 2);
  return h;
}

static unsigned long long misturarBytes(unsigned long long h, const void *mem, size_t n) {
  const unsigned char *p = mem;
  for (size_t i = 0; i < n; i++) h = (h ^ p[i]) * 1099511628211ULL;
  return misturar(h, (unsigned long long)n);
}

static unsigned long long misturarTexto(unsigned long long h, const char *s) {
  return misturarBytes(h, s, strlen(s) + 1);
}

static unsigned rndState = 0x9e3779b9u;
static unsigned rnd(void) {
  rndState ^= rndState << 13;
  rndState ^= rndState >> 17;
  rndState ^= rndState << 5;
  return rndState;
}

static void idDo(char out[24], int n) {
  snprintf(out, 24, "tt%07d", n);
}

typedef struct {
  char id[24];
  long long addedMs;
} LinhaSpec;

static char *jsonLinhas(const LinhaSpec *v, int n) {
  size_t cap = (size_t)(n + 1) * 190u + 16u, k = 0;
  char *json = malloc(cap);
  if (!json) return NULL;
  k += (size_t)snprintf(json + k, cap - k, "[");
  for (int i = 0; i < n; i++) {
    k += (size_t)snprintf(json + k, cap - k,
                          "%s{\"content_id\":\"%s\",\"content_type\":\"movie\","
                          "\"name\":\"T%d\",\"added_at\":%lld}",
                          i ? "," : "", v[i].id, i, v[i].addedMs);
  }
  snprintf(json + k, cap - k, "]");
  return json;
}

static char *jsonFixo(int linhas, int baseId) {
  LinhaSpec *v = malloc(sizeof *v * (size_t)linhas);
  char *json;
  if (!v) return NULL;
  for (int i = 0; i < linhas; i++) {
    idDo(v[i].id, baseId + i);
    v[i].addedMs = 1700000000000LL + (long long)i;
  }
  json = jsonLinhas(v, linhas);
  free(v);
  return json;
}

static unsigned long long digestEstado(unsigned long long h, int ret) {
  int n = contalib_n(), nr = testSalvosRemovidosN();
  h = misturar(h, (unsigned long long)(unsigned)ret);
  h = misturar(h, (unsigned long long)n);
  for (int i = 0; i < n; i++) {
    const ContaLibItem *it = contalib_item(i);
    h = it ? misturarBytes(h, it, sizeof *it) : misturar(h, 0xdeadbeefULL);
  }
  h = misturar(h, (unsigned long long)nr);
  for (int i = 0; i < nr; i++) h = misturarTexto(h, testSalvosRemovido(i));
  return h;
}

static int prepararPiorCaso(char **velho, char **novo) {
  *velho = jsonFixo(500, 3000000);
  *novo = jsonFixo(2000, 1000000);
  return *velho && *novo;
}

static int cmpDouble(const void *a, const void *b) {
  double x = *(const double *)a, y = *(const double *)b;
  return (x > y) - (x < y);
}

static double mediana3(double v[3]) {
  qsort(v, 3, sizeof v[0], cmpDouble);
  return v[1];
}

static int bench(void) {
  char *velho = NULL, *novo = NULL;
  double vezes[3];
  unsigned long long digest = 0, primeira = 0;
  if (!prepararPiorCaso(&velho, &novo)) return 1;
  for (int r = 0; r < 3; r++) {
    double a;
    int ret;
    contalib_esquecer();
    testSalvosRemovidosZerar();
    if (contalib_ler_biblioteca(velho) != 500) return 1;
    testSalvosRemovidosZerar();
    a = agoraMs();
    ret = contalib_ler_biblioteca(novo);
    vezes[r] = agoraMs() - a;
    digest = digestEstado(1469598103934665603ULL, ret);
    if (!r) primeira = digest;
    if (digest != primeira) return 1;
  }
  printf("digest=%016llx ms=%.2f\n", primeira, mediana3(vezes));
  free(velho);
  free(novo);
  contalib_esquecer();
  return 0;
}

// Casos deterministicos variando tamanho, sobreposicao, duplicatas, ordem de
// added_at e resposta acima/abaixo do teto de exibicao. O modo fuzz nao mede;
// so imprime o digest agregado para o shell comparar base x branch.
static int fuzz(void) {
  enum { CASOS = 160, MAX_LINHA = 700 };
  LinhaSpec *velho = malloc(sizeof *velho * MAX_LINHA);
  LinhaSpec *novo = malloc(sizeof *novo * MAX_LINHA);
  unsigned long long h = 1469598103934665603ULL;
  if (!velho || !novo) return 1;
  rndState = 0x9e3779b9u;
  for (int c = 0; c < CASOS; c++) {
    int nv = (int)(rnd() % 121u);
    int nn = 1 + (int)(rnd() % 620u);
    char *jv, *jn;
    int rv, rn;
    for (int i = 0; i < nv; i++) {
      idDo(velho[i].id, 4000000 + c * 1000 + i);
      velho[i].addedMs = 1700000000000LL + (long long)i;
    }
    for (int i = 0; i < nn; i++) {
      unsigned modo = rnd() % 100u;
      if (modo < 34u && nv) {
        snprintf(novo[i].id, sizeof novo[i].id, "%s", velho[rnd() % (unsigned)nv].id);
      } else if (modo < 46u && i) {
        snprintf(novo[i].id, sizeof novo[i].id, "%s", novo[rnd() % (unsigned)i].id);
      } else {
        idDo(novo[i].id, 5000000 + c * 1000 + i);
      }
      novo[i].addedMs = modo < 8u ? 0 : 1700000000000LL + (long long)(rnd() % 2000u);
    }
    jv = jsonLinhas(velho, nv);
    jn = jsonLinhas(novo, nn);
    if (!jv || !jn) return 1;
    contalib_esquecer();
    testSalvosRemovidosZerar();
    rv = contalib_ler_biblioteca(jv);
    testSalvosRemovidosZerar();
    rn = contalib_ler_biblioteca(jn);
    h = digestEstado(h, rn);
    h = misturar(h, (unsigned long long)(unsigned)rv);
    free(jv);
    free(jn);
  }
  free(velho);
  free(novo);
  contalib_esquecer();
  printf("digest=%016llx\n", h);
  return 0;
}

// Nos quatro malloc deste caminho, os dois primeiros sao a ordenacao antiga;
// os pontos 2 e 3 sao o conjunto hash novo. A saida tem de continuar byte a
// byte igual porque o conjunto cai no percurso linear.
static int fallback(void) {
  char *velho = NULL, *novo = NULL;
  unsigned long long esperado = 0;
  int ok = 1, pontos = 0;
  if (!prepararPiorCaso(&velho, &novo)) return 1;
  for (int ponto = 2; ponto <= 3; ponto++) {
    int ret;
    unsigned long long h;
    contalib_esquecer();
    testSalvosRemovidosZerar();
    if (contalib_ler_biblioteca(velho) != 500) return 1;
    testSalvosRemovidosZerar();
    ret = contalib_ler_biblioteca(novo);
    esperado = digestEstado(1469598103934665603ULL, ret);
    contalib_esquecer();
    testSalvosRemovidosZerar();
    if (contalib_ler_biblioteca(velho) != 500) return 1;
    testSalvosRemovidosZerar();
    armarFalhaMalloc(ponto);
    ret = contalib_ler_biblioteca(novo);
    desarmarFalhaMalloc();
    h = digestEstado(1469598103934665603ULL, ret);
    pontos++;
    if (h != esperado) {
      printf("fallback digest=%016llx esperado=%016llx ponto=%d\n", h, esperado, ponto);
      ok = 0;
    }
  }
  free(velho);
  free(novo);
  contalib_esquecer();
  if (!ok) return 1;
  printf("fallback PASS %d pontos\n", pontos);
  return 0;
}

int main(int argc, char **argv) {
  if (argc > 1 && !strcmp(argv[1], "bench")) return bench();
  if (argc > 1 && !strcmp(argv[1], "fallback")) return fallback();
  return fuzz();
}
