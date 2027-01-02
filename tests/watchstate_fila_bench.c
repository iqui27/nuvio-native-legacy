// Benchmark e fuzz diferencial das cabeças de addon da fila watch_state.
// Sem rede, SDL ou arquivo: o transporte é roteirizado no próprio harness.
#include "watchstate.h"
#include <assert.h>
#include <inttypes.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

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

static uint32_t rng = 0xAA57A11u;
static uint32_t rnd(void) {
  rng ^= rng << 13; rng ^= rng >> 17; rng ^= rng << 5;
  return rng;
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
  return dint(h, 0x5757);
}

static void addonCaso(char *dst, size_t tam, int u, int modo) {
  if (modo == 1) {
    if (u % 13 == 0) snprintf(dst, tam, "aaaaaaaaaaaaaaaa");   // prefixo truncado dos demais
    else snprintf(dst, tam, "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa%03d", u);
  } else if (modo == 2) {
    static const char *const bordas[] = { "a", "0123456789abcdef-1", "zzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzz-9" };
    snprintf(dst, tam, "%s", bordas[u % 3]);
  } else if (modo == 3) {
    snprintf(dst, tam, "%016x-%d", u * 0x45d9f3b + 0x2710001, 1 + (u % 3));
  } else {
    snprintf(dst, tam, "addon-%03d-%x", u, u * 2654435761u);
  }
}

static void encherFila(WsFila *f, int n, int uniq, int modo, long long criado) {
  char addon[128], caminho[32], id[32];
  for (int i = 0; i < n; i++) {
    int u = i % uniq;
    if (modo == 0 && i && (rnd() % 5) == 0) u = (int)(rnd() % (unsigned)i) % uniq;
    addonCaso(addon, sizeof addon, u, modo);
    snprintf(caminho, sizeof caminho, "/%d", i);
    snprintf(id, sizeof id, "i%d", i);
    assert(ws_fila_empurrar(f, addon, caminho, id, "{}", criado + (i % 3)));
  }
}

static uint64_t digestFila(uint64_t h, const WsFila *f) {
  h = dint(h, f->n);
  for (int i = 0; i < f->n; i++) {
    h = dstr(h, f->it[i].addon);
    h = dstr(h, f->it[i].caminho);
    h = dstr(h, f->it[i].id);
    h = dint(h, f->it[i].criadoS);
    h = dint(h, f->it[i].proxS);
    h = dint(h, f->it[i].tentativas);
  }
  return h;
}

static uint64_t digestRede;
static int chamadasRede, roteiroErro;
static int enviaFalso(const char *addon, const char *caminho, const char *corpo,
                      int *retryAfterS, void *u) {
  int r;
  (void)corpo; (void)u;
  digestRede = dstr(digestRede, addon);
  digestRede = dstr(digestRede, caminho);
  *retryAfterS = 0;
  r = roteiroErro && chamadasRede % 7 == 3 ? 503 : 204;
  if (roteiroErro == 2 && chamadasRede % 5 == 2) r = 401;
  chamadasRede++;
  return r;
}

static uint64_t exercitarFila(WsFila *f, long long agora, int erro) {
  uint64_t h = 1469598103934665603ULL;
  digestRede = h;
  chamadasRede = 0;
  roteiroErro = erro;
  h = dint(h, ws_fila_proxima(f));
  h = dint(h, ws_fila_passo(f, agora, enviaFalso, NULL));
  h = dint(h, chamadasRede);
  h ^= digestRede + 0x9e3779b97f4a7c15ULL + (h << 6) + (h >> 2);
  h = digestFila(h, f);
  h = dint(h, ws_fila_proxima(f));
  return h;
}

static int fuzz(void) {
  uint64_t h = 1469598103934665603ULL;
  rng = 0xAA57A11u;
  for (int caso = 0; caso < 132; caso++) {
    WsFila f = {0}, g = {0};
    int n, uniq, modo = caso % 4;
    long long base = 1000000 + caso * 17;
    if ((caso % 33) == 32) n = 96;
    else if ((caso % 17) == 5) n = 1;
    else if ((caso % 19) == 7) n = 2;
    else if ((caso % 23) == 9) n = 7 + (caso % 3);
    else n = 3 + (int)(rnd() % 49u);
    uniq = 1 + (int)(rnd() % (unsigned)(n < 9 ? n : 9));
    if ((caso % 11) == 4) uniq = n;
    encherFila(&f, n, uniq, modo, base);
    for (int i = 0; i < f.n; i++) {
      int tipo = (int)(rnd() % 8u);
      if (tipo == 0) f.it[i].proxS = base - 100;
      else if (tipo == 1) f.it[i].proxS = base;
      else if (tipo == 2) f.it[i].proxS = base + 100;
      else if (tipo == 3) f.it[i].proxS = 0;
      else if (tipo == 4) f.it[i].proxS = 9223372036854775807LL;
      else f.it[i].proxS = base + (int)(rnd() % 240u) - 100;
    }
    h ^= exercitarFila(&f, base, caso % 3 == 2 ? 1 : (caso % 7 == 3 ? 2 : 0));
    h = dint(h, 0x5150 + caso);
    /* Ida e volta do diário preserva o cenário e exercita a mesma fila rearmada. */
    { char *s = ws_fila_serializar(&f);
      assert(s);
      ws_fila_carregar(&g, s);
      free(s);
      h ^= exercitarFila(&g, base + 200, caso % 5 == 4 ? 1 : 0);
    }
    ws_fila_limpar(&f);
    ws_fila_limpar(&g);
  }
  printf("watchstate fuzz digest=%016" PRIx64 "\n", h);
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

static double medirProxima(const WsFila *f) {
  enum { REPS = 15 };
  static double t[REPS];
  volatile long long x = 0;
  for (int r = 0; r < REPS; r++) {
    double a = agoraMs();
    x ^= ws_fila_proxima(f);
    t[r] = agoraMs() - a;
  }
  (void)x;
  qsort(t, REPS, sizeof *t, cmpd);
  return t[REPS / 2];
}

static double medirPassoFuturo(WsFila *f, long long agora) {
  enum { REPS = 15 };
  static double t[REPS];
  for (int r = 0; r < REPS; r++) {
    double a = agoraMs();
    int feitas = ws_fila_passo(f, agora, enviaFalso, NULL);
    t[r] = agoraMs() - a;
    assert(feitas == 0);
  }
  qsort(t, REPS, sizeof *t, cmpd);
  return t[REPS / 2];
}

static int bench(void) {
  enum { AGORA = 2000000 };
  WsFila real = {0}, hostil = {0};
  uint64_t h = 1469598103934665603ULL;
  encherFila(&real, WS_FILA_MAX, 128, 3, AGORA);
  encherFila(&hostil, WS_FILA_MAX, 512, 1, AGORA);
  for (int i = 0; i < WS_FILA_MAX; i++) {
    real.it[i].proxS = AGORA + 10000 + (i % 17);
    hostil.it[i].proxS = AGORA + 10000 + (i % 17);
  }
  double preal = medirProxima(&real);
  double phostil = medirProxima(&hostil);
  double passo = medirPassoFuturo(&hostil, AGORA);
  h = dint(h, ws_fila_proxima(&real));
  h = dint(h, ws_fila_proxima(&hostil));
  h = digestFila(h, &hostil);
  printf("digest=%016" PRIx64 " prox128_ms=%.3f proxhostil512_ms=%.3f passofuturo4096_ms=%.3f\n",
         h, preal, phostil, passo);
  ws_fila_limpar(&real);
  ws_fila_limpar(&hostil);
  return 0;
}

static int fallback(void) {
  enum { AGORA = 2000000 };
  WsFila f = {0};
  uint64_t h = 1469598103934665603ULL;
  encherFila(&f, WS_FILA_MAX, 512, 1, AGORA);
  for (int i = 0; i < WS_FILA_MAX; i++) f.it[i].proxS = AGORA + 10000 + (i % 17);
#ifdef NV_TEST_MALLOC
  tetoAtivo = 1; tetoBytes = 1024; bytesPedidos = 0;   // o índice de 4096 entradas não cabe
#endif
  h = dint(h, ws_fila_proxima(&f));
  h = dint(h, ws_fila_passo(&f, AGORA, enviaFalso, NULL));
#ifdef NV_TEST_MALLOC
  tetoAtivo = 0;
  fprintf(stderr, "watchstate fallback injetadas=%d bytes=%zu\n", falhasInjetadas, bytesPedidos);
#endif
  h = digestFila(h, &f);
  printf("watchstate fallback digest=%016" PRIx64 "\n", h);
  ws_fila_limpar(&f);
  return 0;
}

int main(int argc, char **argv) {
  if (argc > 1 && !strcmp(argv[1], "fuzz")) return fuzz();
  if (argc > 1 && !strcmp(argv[1], "fallback")) return fallback();
  return bench();
}
