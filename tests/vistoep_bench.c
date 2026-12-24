// Benchmark e fuzz diferencial do índice do mapa de episódios vistos.
// Sem rede, SDL ou disco: só o mapa em memória e seus leitores públicos.
#include "vistoep.h"
#include <assert.h>
#include <inttypes.h>
#include <limits.h>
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

uint64_t perfis_sessao_geracao(void) { return 0; }
int perfis_sessao_travar(uint64_t g) { (void)g; return 1; }
void perfis_sessao_destravar(void) {}

static uint32_t rng = 0x5EEDB11u;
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
  return dint(h, 0x7645);
}

static const char *idCaso(char *dst, size_t tam, int v) {
  switch (v % 8) {
    case 0: snprintf(dst, tam, "tt%07d", 1000 + v); break;
    case 1: snprintf(dst, tam, "tt1234567890123456789"); break;   // trunca em 15
    case 2: snprintf(dst, tam, "tt1234567890123450000"); break;   // mesma base truncada
    case 3: snprintf(dst, tam, "tt000f646"); break;               // colisão FNV medida
    case 4: snprintf(dst, tam, "tt00175a9"); break;               // colisão FNV medida
    case 5: snprintf(dst, tam, "tt%07d:2:3", 2000 + v); break;    // sufixo de episódio
    case 6: snprintf(dst, tam, "kitsu:%d", 3000 + v); break;
    default: snprintf(dst, tam, "tt%012dabcdef", 4000 + v); break;
  }
  return dst;
}

static uint64_t digestConsultas(uint64_t h) {
  static const int temps[] = { 0, 1, 2, 3, 5, 7, 120, SHRT_MAX, -1, SHRT_MAX + 1 };
  static const int eps[] = { 1, 2, 3, 17, 80, 236, 943, SHRT_MAX, 0, SHRT_MAX + 1 };
  char id[96];
  for (int k = 0; k < 8; k++) {
    idCaso(id, sizeof id, k);
    h = dint(h, vistoep_contar(id));
    h = dint(h, vistoep_total(id));
    h = dint(h, vistoep_conhecido(id));
    h = dstr(h, id);
    for (unsigned a = 0; a < sizeof temps / sizeof *temps; a++)
      for (unsigned b = 0; b < sizeof eps / sizeof *eps; b++)
        h = dint(h, vistoep_estado(id, temps[a], eps[b]));
    {
      VistoPar lote[80];
      int n = vistoep_temporada(id, 1, lote, 80);
      h = dint(h, n);
      for (int i = 0; i < n; i++) {
        h = dint(h, lote[i].temporada);
        h = dint(h, lote[i].episodio);
      }
    }
  }
  h = dint(h, vistoep_n());
  h = dint(h, vistoep_revisao());
  return h;
}

static int fuzz(void) {
  uint64_t h = 1469598103934665603ULL;
  char id[96];
  rng = 0x5EEDB11u;
  vistoep_esquecer();
  /* A colisão FNV conhecida precisa coexistir: a sonda tem de comparar a
     chave inteira, não confiar no hash. */
  vistoep_definir("tt000f646", 5, 236, 1);
  vistoep_definir("tt00175a9", 3, 943, 0);
  assert(vistoep_estado("tt000f646", 5, 236) == 1);
  assert(vistoep_estado("tt00175a9", 3, 943) == 0);
  for (int passo = 0; passo < 2400; passo++) {
    int v = (int)(rnd() % 8u);
    int t, e, op = (int)(rnd() % 7u);
    idCaso(id, sizeof id, v + passo % 3);
    switch ((int)(rnd() % 9u)) {
      case 0: t = 0; break;
      case 1: t = SHRT_MAX; break;
      case 2: t = -1; break;
      case 3: t = SHRT_MAX + 1; break;
      default: t = 1 + (int)(rnd() % 9u); break;
    }
    switch ((int)(rnd() % 9u)) {
      case 0: e = 1; break;
      case 1: e = SHRT_MAX; break;
      case 2: e = 0; break;
      case 3: e = SHRT_MAX + 1; break;
      case 4: e = 236; break;
      case 5: e = 943; break;
      default: e = 1 + (int)(rnd() % 120u); break;
    }
    if (op <= 1) {
      vistoep_definir(id, t, e, (int)(rnd() & 1u));
      h = dint(h, vistoep_estado(id, t, e));
    } else if (op == 2) {
      h = dint(h, vistoep_fonte(id, t, e, (int)(rnd() & 1u), 1700000000000LL + passo, NULL));
    } else if (op == 3) {
      VistoPar lote[5], envio[5];
      int ja = -1, k;
      for (int i = 0; i < 5; i++) {
        lote[i].temporada = (short)(t + (i == 4));
        lote[i].episodio = (short)(e + i - 2);
      }
      k = vistoep_aplicar(id, lote, 5, (int)(rnd() & 1u), envio, &ja);
      h = dint(h, k); h = dint(h, ja);
      for (int i = 0; i < k; i++) {
        h = dint(h, envio[i].temporada);
        h = dint(h, envio[i].episodio);
      }
    } else if (op == 4) {
      VistoPar lote[3] = { { (short)t, (short)e }, { (short)t, (short)(e + 1) }, { -1, 1 } };
      h = dint(h, vistoep_marcar_lote(id, lote, 3, (int)(rnd() & 1u)));
    } else {
      h = dint(h, vistoep_estado(id, t, e));
    }
    if ((passo % 97) == 0) h ^= digestConsultas(1469598103934665603ULL) + (uint64_t)passo;
  }
  h ^= digestConsultas(0x9e3779b97f4a7c15ULL);
  printf("vistoep fuzz digest=%016" PRIx64 "\n", h);
  vistoep_esquecer();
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

static void encher100x80(void) {
  char id[32];
  vistoep_esquecer();
  for (int s = 0; s < 100; s++) {
    snprintf(id, sizeof id, "tt%07d", s + 1);
    for (int e = 1; e <= 80; e++) vistoep_definir(id, 1, e, 1);
  }
}

static int bench(void) {
  enum { REPS = 7 };
  static double tf[REPS], ta[REPS];
  uint64_t h = 1469598103934665603ULL;
  VistoPar lote[80], envio[80];
  int ja = 0, k = 0;
  for (int r = 0; r < REPS; r++) {
    double a = agoraMs();
    encher100x80();
    tf[r] = agoraMs() - a;
  }
  for (int i = 0; i < 80; i++) {
    lote[i].temporada = 1;
    lote[i].episodio = (short)(i + 1);
  }
  for (int r = 0; r < REPS; r++) {
    double a = agoraMs();
    /* Aplicar na última série mede a procura com o mapa quase cheio. */
    k = vistoep_aplicar("tt0000100", lote, 80, r & 1, envio, &ja);
    ta[r] = agoraMs() - a;
  }
  qsort(tf, REPS, sizeof *tf, cmpd);
  qsort(ta, REPS, sizeof *ta, cmpd);
  h = digestConsultas(h);
  h = dint(h, k);
  printf("digest=%016" PRIx64 " fill100x80_ms=%.3f aplicar80_ms=%.3f\n",
         h, tf[REPS / 2], ta[REPS / 2]);
  vistoep_esquecer();
  return 0;
}

static int fallback(void) {
  uint64_t h = 1469598103934665603ULL;
  char id[32];
  vistoep_esquecer();
#ifdef NV_TEST_MALLOC
  tetoAtivo = 1; tetoBytes = 128; bytesPedidos = 0;   // a primeira tabela de 512 inteiros não cabe
#endif
  for (int s = 0; s < 12; s++) {
    snprintf(id, sizeof id, "tt%07d", s + 1);
    for (int e = 1; e <= 40; e++) vistoep_definir(id, 1 + (e > 20), e, e & 1);
  }
#ifdef NV_TEST_MALLOC
  tetoAtivo = 0;
  fprintf(stderr, "vistoep fallback injetadas=%d bytes=%zu\n", falhasInjetadas, bytesPedidos);
#endif
  h ^= digestConsultas(0x51f15eedu);
  printf("vistoep fallback digest=%016" PRIx64 "\n", h);
  vistoep_esquecer();
  return 0;
}

int main(int argc, char **argv) {
  if (argc > 1 && !strcmp(argv[1], "fuzz")) return fuzz();
  if (argc > 1 && !strcmp(argv[1], "fallback")) return fallback();
  return bench();
}
