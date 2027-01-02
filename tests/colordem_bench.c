// Benchmark e fuzz diferencial da ordenacao das pastas de colecao.
// Sem rede, SDL ou arquivo: a colecao sintetica usa o teto real COL_MAX.
#include "colecoes.h"
#include "fileiras.h"
#include <assert.h>
#include <inttypes.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

const char *addons_base_por_id(const char *id) { (void)id; return ""; }
int perfis_ativo(void) { return 1; }

#ifdef NV_TEST_MALLOC
static size_t bytesPedidos, tetoBytes;
static int tetoAtivo, falhasInjetadas;
void *nvTestMalloc(size_t tam) {
  if (tetoAtivo && bytesPedidos + tam > tetoBytes) {
    falhasInjetadas++;
    return NULL;
  }
  bytesPedidos += tam;
  return calloc(1, tam);
}
#endif

static uint32_t rng = 0xC0107E57u;
static uint32_t rnd(void) {
  rng ^= rng << 13; rng ^= rng >> 17; rng ^= rng << 5;
  return rng;
}

static void appf(char *dst, size_t cap, size_t *u, const char *fmt, ...) {
  va_list ap;
  int n;
  assert(*u < cap);
  va_start(ap, fmt);
  n = vsnprintf(dst + *u, cap - *u, fmt, ap);
  va_end(ap);
  assert(n >= 0 && (size_t)n < cap - *u);
  *u += (size_t)n;
}

static uint64_t mistura(uint64_t h, const void *p, size_t n) {
  const unsigned char *b = p;
  while (n--) { h ^= *b++; h *= 1099511628211ULL; }
  return h;
}
static uint64_t dint(uint64_t h, long long v) { return mistura(h, &v, sizeof v); }
static uint64_t dstr(uint64_t h, const char *s) {
  if (!s) return dint(h, -1);
  h = mistura(h, s, strlen(s));
  return dint(h, 0x5221);
}

static void tituloCaso(char *dst, size_t tam, int i, int modo) {
  static const char *const bordas[] = {
    "A", "a", "Zebra 1881", "zebra 1881", "Ano 2099", "Ano 2100",
    "2008–2013", "Numero 0000", "Numero 99999", "sem ano"
  };
  if (modo == 1) {
    snprintf(dst, tam, "%s", bordas[i % 10]);   // duplicatas frequentes
    return;
  }
  if (modo == 2) {
    int n = 120 + (i % 19);                     // passa do title[128] da pasta
    memset(dst, 'a' + (i % 3), (size_t)n);
    if (n > 4) dst[3] = (char)('0' + (i % 10));
    dst[n] = 0;
    return;
  }
  if (modo == 3) {
    snprintf(dst, tam, "Ano %04d", 1880 + (i % 230));   // bordas de ano validas/invalidas
    return;
  }
  snprintf(dst, tam, "Titulo %c%c %04d", 'A' + (i % 5), 'a' + (i % 7), i % 17);
}

static void montarJson(char *dst, size_t cap, int n, int modo) {
  size_t u = 0;
  appf(dst, cap, &u, "{\"collections\":[{\"id\":\"c1\",\"title\":\"Benchmark\",\"folders\":[");
  for (int i = 0; i < n; i++) {
    char titulo[256];
    if (modo == 4) snprintf(titulo, sizeof titulo, "z%04d", n - i);   // reversa: pior caso do A-Z
    else if (modo == 5) snprintf(titulo, sizeof titulo, "Ano %04d", 1881 + i); // crescente: pior caso do ano
    else tituloCaso(titulo, sizeof titulo, i, modo);
    appf(dst, cap, &u,
         "%s{\"id\":\"f%d\",\"title\":\"%s\",\"sources\":[{\"addonBaseUrl\":\"https://addon.invalid/x\",\"type\":\"movie\",\"catalogId\":\"k\"}]}",
         i ? "," : "", i, titulo);
  }
  appf(dst, cap, &u, "]}]}");
}

static int carregar(const char *json, int esperado, int *indices, int max) {
  char chave[192];
  int n;
  assert(col_definir_json(json) == esperado);
  col_chave_grupo("Benchmark", chave, sizeof chave);
  n = col_grupo_chave(chave, indices, max);
  assert(n == esperado);
  return n;
}

static uint64_t digereOrdem(uint64_t h, const int *v, int n, const char *marca) {
  h = dstr(h, marca);
  h = dint(h, n);
  for (int i = 0; i < n; i++) h = dint(h, v[i]);
  return h;
}

static int fuzz(void) {
  static char json[720000];
  int v[COL_MAX];
  uint64_t h = 1469598103934665603ULL;
  rng = 0xC0107E57u;
  for (int caso = 0; caso < 96; caso++) {
    int modo = caso % 6, n;
    if ((caso % 31) == 30) n = COL_MAX;
    else n = 1 + (int)(rnd() % 137u);
    if ((caso % 17) == 5) n = 2;
    if ((caso % 19) == 7) n = 3;
    montarJson(json, sizeof json, n, modo == 0 ? 1 : modo);
    n = carregar(json, n, v, COL_MAX);
    col_ordenar_pastas(v, n, FIL_ORD_AZ, 0);
    h = digereOrdem(h, v, n, "az");
    n = carregar(json, n, v, COL_MAX);
    col_ordenar_pastas(v, n, FIL_ORD_ANO, 0);
    h = digereOrdem(h, v, n, "ano");
  }
  printf("colordem fuzz digest=%016" PRIx64 "\n", h);
  return 0;
}

static double agoraMs(void) {
  struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t);
  return t.tv_sec * 1000.0 + t.tv_nsec / 1e6;
}
static int cmpd(const void *a, const void *b) {
  double x = *(const double *)a, y = *(const double *)b;
  return x < y ? -1 : x > y;
}

static double medir(const char *json, int ordem, int esperado) {
  enum { REPS = 13 };
  static double t[REPS];
  int v[COL_MAX], n;
  for (int r = 0; r < REPS; r++) {
    double a;
    n = carregar(json, esperado, v, COL_MAX);
    a = agoraMs();
    col_ordenar_pastas(v, n, ordem, 0);
    t[r] = agoraMs() - a;
  }
  qsort(t, REPS, sizeof *t, cmpd);
  return t[REPS / 2];
}

static int bench(void) {
  static char az[720000], ano[720000];
  int v[COL_MAX], n;
  uint64_t h = 1469598103934665603ULL;
  montarJson(az, sizeof az, COL_MAX, 4);
  montarJson(ano, sizeof ano, COL_MAX, 5);
  double taz = medir(az, FIL_ORD_AZ, COL_MAX);
  double tano = medir(ano, FIL_ORD_ANO, COL_MAX);
  static char az300[140000];
  montarJson(az300, sizeof az300, 300, 4);
  double taz300 = medir(az300, FIL_ORD_AZ, 300);
  n = carregar(az, COL_MAX, v, COL_MAX);
  col_ordenar_pastas(v, n, FIL_ORD_AZ, 0);
  h = digereOrdem(h, v, n, "az2048");
  n = carregar(ano, COL_MAX, v, COL_MAX);
  col_ordenar_pastas(v, n, FIL_ORD_ANO, 0);
  h = digereOrdem(h, v, n, "ano2048");
  printf("digest=%016" PRIx64 " az2048_ms=%.3f ano2048_ms=%.3f az300_ms=%.3f\n", h, taz, tano, taz300);
  return 0;
}

static int fallback(void) {
  static char json[720000];
  int v[COL_MAX], n;
  uint64_t h = 1469598103934665603ULL;
  montarJson(json, sizeof json, COL_MAX, 4);
  n = carregar(json, COL_MAX, v, COL_MAX);
#ifdef NV_TEST_MALLOC
  tetoAtivo = 1; tetoBytes = 4096; bytesPedidos = 0;   // teto pequeno: indice novo nao cabe
#endif
  col_ordenar_pastas(v, n, FIL_ORD_AZ, 0);
  h = digereOrdem(h, v, n, "fallback-az");
#ifdef NV_TEST_MALLOC
  fprintf(stderr, "colordem fallback injetadas=%d bytes=%zu\n", falhasInjetadas, bytesPedidos);
#endif
  printf("colordem fallback digest=%016" PRIx64 "\n", h);
  return 0;
}

int main(int argc, char **argv) {
  if (argc > 1 && !strcmp(argv[1], "fuzz")) return fuzz();
  if (argc > 1 && !strcmp(argv[1], "fallback")) return fallback();
  return bench();
}
