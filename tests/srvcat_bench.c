// Benchmark e fuzz diferencial da compactacao de catalogos pessoais
// (Plex/Jellyfin/Emby). A referencia repete a sequencia anterior: busca linear
// no catalogo para cada item e dedupe linear entre os aceitos. O resultado
// compactado precisa ser byte a byte equivalente.
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "catalogo.h"
#include "idbase.h"
#include "progresso.h"
#include "srvcatalogo.h"

int ajustes_idioma_ingles(void) { return 1; }
int ajustes_idioma(void) { return 1; }
int ajustes_fonte_biblioteca(void) { return 0; }
int ajustes_cw_concluido(void) { return 90; }
const char *desc_tmdb_idioma(void) { return "pt-BR"; }
const char *i18n(const char *s) { return s; }
const char *idioma_mes_data(int mes, const char *nomePt) { (void)mes; return nomePt; }
const char *dados_dir(void) { return "/tmp"; }
const char *nv_android_cache_dir(void) { return "/tmp"; }
const char *sessao_usuario(void) { return "bench-user"; }
int perfis_ativo(void) { return 1; }
const char *desc_genero_pt(const char *g) { return g; }
int prog_ler(ProgRegistro *saida, int max) { (void)saida; (void)max; return 0; }
int prog_gravar_local(const char *imdb, int t, int e, double p, double d, int tocou) {
  (void)imdb; (void)t; (void)e; (void)p; (void)d; (void)tocou; return 0;
}
int prog_gravar_local_video(const char *imdb, int t, int e, double p, double d, int tocou,
                            const char *videoId) {
  (void)videoId; return prog_gravar_local(imdb, t, e, p, d, tocou);
}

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

static unsigned long long misturar(unsigned long long h, unsigned long long v) {
  h ^= v + 0x9e3779b97f4a7c15ULL + (h << 6) + (h >> 2);
  return h;
}

static unsigned long long digestSaida(const CatItem *v, int w) {
  unsigned long long h = 1469598103934665603ULL;
  h = misturar(h, (unsigned long long)w);
  // Os itens nascem zerados no harness; inclusive preenchimento e bytes nao
  // usados entram no digest, entao a comparacao e byte a byte da saida.
  for (int i = 0; i < w; i++) {
    const unsigned char *p = (const unsigned char *)&v[i];
    for (size_t k = 0; k < sizeof v[i]; k++) h = (h ^ p[k]) * 1099511628211ULL;
  }
  return h;
}

// Sequencia anterior, incluindo a dedupe exata entre os titulos aceitos na
// ordem compactada. O catalogo global nao muda durante a compactacao.
static int compactarReferencia(CatItem *v, int n) {
  int w = 0;
  for (int i = 0; i < n; i++) {
    int j;
    if (cat_indice_por_imdb(v[i].imdb) >= 0) continue;
    for (j = 0; j < w && strcmp(v[j].imdb, v[i].imdb); j++) {}
    if (j == w) v[w++] = v[i];
  }
  return w;
}

static double agoraMs(void) {
  struct timespec t;
  clock_gettime(CLOCK_MONOTONIC, &t);
  return t.tv_sec * 1e3 + t.tv_nsec / 1e6;
}

static int cmpDouble(const void *a, const void *b) {
  double x = *(const double *)a, y = *(const double *)b;
  return x < y ? -1 : x > y;
}

static double mediana(double *v, int n) {
  qsort(v, (size_t)n, sizeof *v, cmpDouble);
  return v[n / 2];
}

static void prepararCatalogo(CatItem *base, int n) {
  memset(base, 0, sizeof *base * (size_t)n);
  for (int i = 0; i < n; i++) {
    snprintf(base[i].imdb, sizeof base[i].imdb, "tt%07d", 1000000 + i);
    snprintf(base[i].titulo, sizeof base[i].titulo, "Catalogo %d", i);
    snprintf(base[i].tipo, sizeof base[i].tipo, "movie");
  }
}

static void prepararImportacao(CatItem *v, int qtd, int nCat) {
  memset(v, 0, sizeof *v * (size_t)qtd);
  for (int i = 0; i < qtd; i++) {
    if (i % 3 == 0) {
      int cat = (i * 37) % nCat;
      snprintf(v[i].imdb, sizeof v[i].imdb, "tt%07d", 1000000 + cat);
    } else if (i % 11 == 0 && i > 0) {
      snprintf(v[i].imdb, sizeof v[i].imdb, "%s", v[i - 1].imdb);
    } else {
      snprintf(v[i].imdb, sizeof v[i].imdb, "tt%07d", 2000000 + i);
    }
    snprintf(v[i].titulo, sizeof v[i].titulo, "Importado %d", i);
    snprintf(v[i].tipo, sizeof v[i].tipo, i % 4 ? "movie" : "series");
    v[i].retomadoMs = 1700000000000LL + i;
    v[i].progresso = i % 97;
  }
}

static unsigned long long executarPar(const CatItem *base, int nCat,
                                      const CatItem *entrada, int qtd,
                                      double *antes, double *depois) {
  CatItem *trabalho = malloc(sizeof *trabalho * (size_t)qtd);
  unsigned long long dr, dp;
  double t0, t1;
  int wr, wp;
  assert(trabalho != NULL);
  cat_definir_tudo(base, nCat, NULL, 0);

  memcpy(trabalho, entrada, sizeof *trabalho * (size_t)qtd);
  t0 = agoraMs();
  wr = compactarReferencia(trabalho, qtd);
  t1 = agoraMs();
  *antes = t1 - t0;
  dr = digestSaida(trabalho, wr);

  memcpy(trabalho, entrada, sizeof *trabalho * (size_t)qtd);
  t0 = agoraMs();
  wp = srvcatalogo_compactar_novos(trabalho, qtd);
  t1 = agoraMs();
  *depois = t1 - t0;
  dp = digestSaida(trabalho, wp);
  free(trabalho);
  if (wr != wp || dr != dp) {
    printf("srvcat_bench: digest divergente %llx/%llx w=%d/%d\n", dr, dp, wr, wp);
    return 0;
  }
  return dr ? dr : 1;
}

static int bench(void) {
  enum { VOLTAS = 5 };
  int nCat = CAT_MAX, qtd = CAT_MAX / 2 + 120;
  CatItem *base = calloc((size_t)nCat, sizeof *base);
  CatItem *entrada = calloc((size_t)qtd, sizeof *entrada);
  double antes[VOLTAS], depois[VOLTAS];
  unsigned long long digest = 0;
  assert(base && entrada);
  prepararCatalogo(base, nCat);
  prepararImportacao(entrada, qtd, nCat);
  for (int i = 0; i < VOLTAS; i++) {
    unsigned long long d = executarPar(base, nCat, entrada, qtd, &antes[i], &depois[i]);
    if (!d) return 1;
    if (!digest) digest = d;
    if (digest != d) { printf("srvcat_bench: digest instavel\n"); return 1; }
  }
  printf("srvcat_bench importacao%d_cat%d: antes=%.2f ms depois=%.2f ms digest=%llx\n",
         qtd, nCat, mediana(antes, VOLTAS), mediana(depois, VOLTAS), digest);
  free(entrada);
  free(base);
  return 0;
}

static unsigned rndState = 0x9e3779b9u;
static unsigned rnd(void) {
  rndState ^= rndState << 13;
  rndState ^= rndState >> 17;
  rndState ^= rndState << 5;
  return rndState;
}

static void idFuzz(char *dst, size_t tam, unsigned x, int catN) {
  static const char *estranhos[] = { "", "abc", ":1:2", "cs:channel:abc", "tt0000001:2:3" };
  switch (x % 9) {
  case 0: snprintf(dst, tam, "tt%07d", 1000000 + (int)(x % (unsigned)catN)); break;
  case 1: snprintf(dst, tam, "tt%07d", 2000000 + (int)(x % 977)); break;
  case 2: snprintf(dst, tam, "tt%07d:%u:%u", 1000000 + (int)(x % (unsigned)catN), 1 + x % 3, 1 + x % 12); break;
  case 3: snprintf(dst, tam, "%s", estranhos[(x / 9) % 5]); break;
  default: snprintf(dst, tam, "tt%07d", 2100000 + (int)(x % 499)); break;
  }
}

static int fuzz(void) {
  rndState = 0x9e3779b9u;
  for (int caso = 0; caso < 500; caso++) {
    int nCat = 1 + (int)(rnd() % 173);
    int qtd = 1 + (int)(rnd() % 149);
    CatItem *base = calloc((size_t)nCat, sizeof *base);
    CatItem *entrada = calloc((size_t)qtd, sizeof *entrada);
    CatItem *a = calloc((size_t)qtd, sizeof *a);
    CatItem *b = calloc((size_t)qtd, sizeof *b);
    unsigned long long da, db;
    int wa, wb;
    assert(base && entrada && a && b);
    for (int i = 0; i < nCat; i++) {
      idFuzz(base[i].imdb, sizeof base[i].imdb, rnd() + (unsigned)i * 17u, nCat);
      if (!base[i].imdb[0]) snprintf(base[i].imdb, sizeof base[i].imdb, "tt%07d", 1000000 + i);
      snprintf(base[i].tipo, sizeof base[i].tipo, i % 5 ? "movie" : "series");
    }
    for (int i = 0; i < qtd; i++) {
      if (i && rnd() % 5 == 0) snprintf(entrada[i].imdb, sizeof entrada[i].imdb, "%s", entrada[i - 1].imdb);
      else idFuzz(entrada[i].imdb, sizeof entrada[i].imdb, rnd(), nCat);
      snprintf(entrada[i].tipo, sizeof entrada[i].tipo, i % 4 ? "movie" : "series");
    }
    cat_definir_tudo(base, nCat, NULL, 0);
    memcpy(a, entrada, sizeof *a * (size_t)qtd);
    memcpy(b, entrada, sizeof *b * (size_t)qtd);
    wa = compactarReferencia(a, qtd);
    wb = srvcatalogo_compactar_novos(b, qtd);
    da = digestSaida(a, wa);
    db = digestSaida(b, wb);
    if (wa != wb || da != db) {
      printf("srvcat fuzz: FAIL caso=%d digest=%llx/%llx w=%d/%d\n", caso, da, db, wa, wb);
      return 1;
    }
    free(b); free(a); free(entrada); free(base);
  }
  puts("srvcat fuzz: PASS 500 casos");
  return 0;
}

static int fallback(void) {
  int nCat = 401, qtd = 337, falhas = 0;
  CatItem *base = calloc((size_t)nCat, sizeof *base);
  CatItem *entrada = calloc((size_t)qtd, sizeof *entrada);
  CatItem *a = calloc((size_t)qtd, sizeof *a);
  CatItem *b = calloc((size_t)qtd, sizeof *b);
  assert(base && entrada && a && b);
  prepararCatalogo(base, nCat);
  prepararImportacao(entrada, qtd, nCat);
  cat_definir_tudo(base, nCat, NULL, 0);
  memcpy(a, entrada, sizeof *a * (size_t)qtd);
  { int wa = compactarReferencia(a, qtd);
    unsigned long long da = digestSaida(a, wa);
    for (int f = 0; f < 10; f++) {
      int wb;
      unsigned long long db;
      memcpy(b, entrada, sizeof *b * (size_t)qtd);
      armarFalhaMalloc(f);
      wb = srvcatalogo_compactar_novos(b, qtd);
      desarmarFalhaMalloc();
      db = digestSaida(b, wb);
      if (wa != wb || da != db) {
        printf("srvcat fallback: FAIL falha=%d digest=%llx/%llx w=%d/%d\n", f, da, db, wa, wb);
        return 1;
      }
      falhas++;
    }
  }
  printf("srvcat fallback: PASS %d pontos de malloc\n", falhas);
  free(b); free(a); free(entrada); free(base);
  return 0;
}

int main(int argc, char **argv) {
  if (argc > 1 && !strcmp(argv[1], "fuzz")) return fuzz();
  if (argc > 1 && !strcmp(argv[1], "fallback")) return fallback();
  if (argc > 1 && !strcmp(argv[1], "bench")) return bench();
  return fuzz() || fallback() || bench();
}
