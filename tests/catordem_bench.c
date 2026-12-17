// Benchmark e fuzz diferencial da ordem/ocultacao de catalogos da conta.
// Sem rede, SDL ou arquivo: a resposta sintetica usa o teto real CATORD_MAX.
#include "catordem.h"
#include <assert.h>
#include <inttypes.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#ifdef NV_TEST_MALLOC
static int falhaVistos, falhasInjetadas;
void *nvTestMalloc(size_t tam) {
  falhaVistos++;
  if (falhaVistos) { falhasInjetadas++; return NULL; }
  return calloc(1, tam);
}
#endif

static uint32_t rng = 0xC407D237u;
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
  return dint(h, 0x4321);
}

static void chaveCanonica(char *dst, size_t tam, int id) {
  snprintf(dst, tam, "org.xperience.addon.muito.longo.compartilhado%02d_movie_catalogo.compartilhado.abcdefgh%03d",
           id % 9, id);
}
static void chaveLonga(char *dst, size_t tam, int id) {
  snprintf(dst, tam, "https://url-base bastante longa proibida espaços_movie_catalogo%03d_Nome do Catalogo %03d",
           id, id);
}

static size_t montarModerno(char *dst, size_t cap, int n, int reverso, int duplicar) {
  size_t u = 0;
  appf(dst, cap, &u, "{\"items\":[");
  for (int i = 0; i < n; i++) {
    char add[128], cat[128], tipo[16];
    int id = duplicar && i > 4 && (rnd() % 5) == 0 ? (int)(rnd() % (unsigned)i) : i;
    int pos = reverso ? n - 1 - i : (int)(rnd() % (unsigned)(n * 3 + 1));
    snprintf(add, sizeof add, "org.xperience.addon.muito.longo.compartilhado%02d", id % 9);
    snprintf(cat, sizeof cat, "catalogo.compartilhado.abcdefgh%03d", id);
    snprintf(tipo, sizeof tipo, "%s", (rnd() & 1) ? "MOVIE" : "movie");
    appf(dst, cap, &u, "%s{\"addon_id\":\"%s\",\"type\":\"%s\",\"catalog_id\":\"%s\",\"enabled\":%s,\"order\":%d}",
         i ? "," : "", add, tipo, cat, (rnd() % 5) ? "true" : "false", pos);
  }
  appf(dst, cap, &u, "],\"hide_unreleased_content\":%s,\"hide_catalog_underline\":%s}",
       (rnd() & 1) ? "true" : "false", (rnd() & 1) ? "true" : "false");
  return u;
}

static void digerirEstado(uint64_t *h, const char *marca) {
  int n = catordem_n();
  *h = dstr(*h, marca);
  *h = dint(*h, n);
  for (int i = 0; i < n; i++) *h = dstr(*h, catordem_chave(i));
  *h = dint(*h, catordem_tem_ordem());
  *h = dint(*h, catordem_tem_ocultar_nao_lancados());
  *h = dint(*h, catordem_ocultar_nao_lancados());
  *h = dint(*h, catordem_tem_ocultar_sublinhado());
  *h = dint(*h, catordem_ocultar_sublinhado());
  *h = dint(*h, catordem_revisao());
  for (int i = 0; i < 12; i++) {
    char curta[220], longa[420];
    chaveCanonica(curta, sizeof curta, i * 17);
    chaveLonga(longa, sizeof longa, i * 17);
    *h = dint(*h, catordem_oculta(curta, ""));
    *h = dint(*h, catordem_oculta(curta, longa));
  }
}

static void digerirUniao(uint64_t *h, int caso) {
  enum { NL = 96, MAXOUT = 73 };
  static char texto[NL][CATORD_CHAVE];
  static const char *locais[NL];
  int saida[NL], q;
  for (int i = 0; i < NL; i++) {
    int id = (int)(rnd() % 160u);
    if ((i + caso) % 9 == 4) id = (i + caso) % 37;   // duplicatas provaveis
    if ((i + caso) % 13 == 5) texto[i][0] = 0;
    else chaveCanonica(texto[i], sizeof texto[i], id);
    locais[i] = texto[i];
  }
  if ((caso % 7) == 3) snprintf(texto[11], sizeof texto[11], "%s", texto[3]);
  q = catordem_unir(locais, NL, saida, MAXOUT);
  *h = dstr(*h, "unir");
  *h = dint(*h, q);
  for (int i = 0; i < q; i++) *h = dint(*h, saida[i]);
}

static int fuzz(void) {
  static char inner[262144], resp[270000];
  uint64_t h = 1469598103934665603ULL;
  rng = 0xC407D237u;
  catordem_esquecer();
  for (int caso = 0; caso < 180; caso++) {
    size_t u = 0, r = 0;
    int tipo = caso % 12, n = 1 + (int)(rnd() % 110u);
    if ((caso % 37) == 20) n = 500;
    if ((caso % 5) == 0) catordem_esquecer();
    if (tipo == 0) {
      snprintf(inner, sizeof inner, "{\"items\":[]}");
    } else if (tipo == 1) {
      snprintf(inner, sizeof inner, "{}");
    } else if (tipo < 8) {
      montarModerno(inner, sizeof inner, n, (caso & 1), 1);
    } else {
      // Formato legado, com chaves curtas e longas de desativar misturadas.
      appf(inner, sizeof inner, &u, "{\"catalog_order_keys\":[");
      for (int i = 0; i < n; i++) {
        char k[220];
        int id = (i % 7 == 3 && i) ? i - 1 : i + caso;
        chaveCanonica(k, sizeof k, id);
        appf(inner, sizeof inner, &u, "%s\"%s\"", i ? "," : "", k);
      }
      appf(inner, sizeof inner, &u, "],\"hidden_catalog_keys\":[");
      for (int i = 0; i < n / 3; i++) {
        char k[420];
        if (i & 1) chaveLonga(k, sizeof k, i + caso);
        else chaveCanonica(k, sizeof k, i + caso);
        appf(inner, sizeof inner, &u, "%s\"%s\"", i ? "," : "", k);
      }
      appf(inner, sizeof inner, &u, "],\"hide_unreleased_content\":%s}",
           (caso & 2) ? "true" : "false");
    }
    if (caso & 1) {
      snprintf(resp, sizeof resp, "[{\"settings_json\":%s}]", inner);
    } else {
      snprintf(resp, sizeof resp, "%s", inner);
    }
    (void)r;
    h = dint(h, catordem_ler(resp));
    if ((caso % 6) == 2) h = dint(h, catordem_ler(resp));   // repeticao exata
    digerirEstado(&h, "estado");
    digerirUniao(&h, caso);
  }
  // Caso dirigido de truncamento: a extensao entra primeiro e o prefixo curto
  // depois. A dedupe tem de enxergar o texto realmente gravado, como na base.
  { char curta[CATORD_CHAVE], ext[CATORD_CHAVE + 8], blob[600];
    memset(curta, 'a', CATORD_CHAVE - 1);
    curta[CATORD_CHAVE - 1] = 0;
    snprintf(ext, sizeof ext, "%sx", curta);
    snprintf(blob, sizeof blob, "{\"catalog_order_keys\":[\"%s\",\"%s\"]}", ext, curta);
    catordem_esquecer();
    h = dint(h, catordem_ler(blob));
    digerirEstado(&h, "truncamento");
    digerirUniao(&h, 999); }
  printf("catordem fuzz digest=%016" PRIx64 "\n", h);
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

static int bench(void) {
  enum { N = CATORD_MAX, REPS = 23 };
  static char json[700000];
  static char texto[N][CATORD_CHAVE];
  static const char *locais[N];
  static int ord[N];
  static double tl[REPS], tu[REPS], to[REPS];
  uint64_t h = 1469598103934665603ULL;
  montarModerno(json, sizeof json, N, 1, 0);
  catordem_esquecer();
  catordem_ler(json);
  for (int r = 0; r < REPS; r++) {
    double a = agoraMs(), b, c, d;
    catordem_ler(json);
    b = agoraMs();
    for (int i = 0; i < N; i++) {
      chaveCanonica(texto[i], sizeof texto[i], i);
      locais[i] = texto[i];
    }
    catordem_unir(locais, N, ord, N);
    c = agoraMs();
    { int x = 0;
      for (int i = 0; i < N; i++) x += catordem_oculta(locais[i], locais[i]);
      (void)x; }
    d = agoraMs();
    tl[r] = b - a; tu[r] = c - b; to[r] = d - c;
  }
  qsort(tl, REPS, sizeof *tl, cmpd);
  qsort(tu, REPS, sizeof *tu, cmpd);
  qsort(to, REPS, sizeof *to, cmpd);
  digerirEstado(&h, "bench");
  h = dint(h, catordem_unir(locais, N, ord, N));
  for (int i = 0; i < N; i++) h = dint(h, ord[i]);
  printf("digest=%016" PRIx64 " ler_ms=%.3f unir_ms=%.3f oculta_ms=%.3f\n",
         h, tl[REPS / 2], tu[REPS / 2], to[REPS / 2]);
  return 0;
}

static int fallback(void) {
  static char inner[262144], resp[270000];
  uint64_t h = 1469598103934665603ULL;
  rng = 0x51233789u;
  catordem_esquecer();
  for (int caso = 0; caso < 12; caso++) {
    montarModerno(inner, sizeof inner, 80 + caso, caso & 1, 1);
    snprintf(resp, sizeof resp, "%s", inner);
    h = dint(h, catordem_ler(resp));
    digerirEstado(&h, "fallback");
    digerirUniao(&h, caso);
  }
#ifdef NV_TEST_MALLOC
  fprintf(stderr, "catordem fallback injetadas=%d\n", falhasInjetadas);
#endif
  printf("catordem fallback digest=%016" PRIx64 "\n", h);
  return 0;
}

int main(int argc, char **argv) {
  if (argc > 1 && !strcmp(argv[1], "fuzz")) return fuzz();
  if (argc > 1 && !strcmp(argv[1], "fallback")) return fallback();
  return bench();
}
