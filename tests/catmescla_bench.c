// Benchmark e fuzz diferencial da mescla das listas da conta no catalogo.
// A referencia abaixo copia o algoritmo linear anterior; a saida publicada
// (ordem, ids e bandeiras) tem de ser byte a byte equivalente.
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "catalogo.h"
#include "progresso.h"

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

typedef struct {
  CatItem *v;
  int n, ret, proprio;
} RefMescla;

static int cobreRef(const CatItem *c, const CatItem *v) {
  return (!v->naLista || c->naLista) &&
         (v->fontes & ~c->fontes) == 0 &&
         (c->listaFontes & v->listaFontes) == v->listaFontes &&
         (!v->naColecao || c->naColecao);
}

// Copia fiel do laco linear anterior, inclusive a alocacao n + qtd e a
// atualizacao de TODAS as copias com o mesmo IMDb exato.
static RefMescla mesclaReferencia(const CatItem *base, int n,
                                  const CatItem *in, int qtd) {
  RefMescla r;
  int falta = 0, m, novos = 0;
  memset(&r, 0, sizeof r);
  for (int k = 0; k < qtd && !falta; k++) {
    int achou = 0;
    if (!in[k].imdb[0]) continue;
    for (int i = 0; i < n && !achou; i++)
      if (!strcmp(base[i].imdb, in[k].imdb) && cobreRef(&base[i], &in[k])) achou = 1;
    if (!achou) falta = 1;
  }
  if (!falta) {
    r.v = (CatItem *)base;
    r.n = n;
    r.ret = 0;
    r.proprio = 0;
    return r;
  }
  r.v = malloc(sizeof(CatItem) * (size_t)(n + qtd > 0 ? n + qtd : 1));
  assert(r.v);
  if (n > 0) memcpy(r.v, base, sizeof(CatItem) * (size_t)n);
  r.proprio = 1;
  m = n;
  for (int k = 0; k < qtd; k++) {
    int achou = 0;
    if (!in[k].imdb[0]) continue;
    for (int i = 0; i < m; i++) {
      if (strcmp(r.v[i].imdb, in[k].imdb)) continue;
      if (in[k].naLista)   r.v[i].naLista = 1;
      r.v[i].fontes |= in[k].fontes;
      r.v[i].listaFontes |= in[k].listaFontes;
      if (in[k].naColecao) r.v[i].naColecao = 1;
      achou = 1;
    }
    if (achou) continue;
    if (m >= CAT_MAX) continue;
    r.v[m] = in[k];
    m++; novos++;
  }
  r.n = m;
  r.ret = novos;
  return r;
}

static unsigned long long misturar(unsigned long long h, unsigned long long v) {
  h ^= v + 0x9e3779b97f4a7c15ULL + (h << 6) + (h >> 2);
  return h;
}

static unsigned long long digestMescla(const CatItem *v, int n) {
  unsigned long long h = 1469598103934665603ULL;
  h = misturar(h, (unsigned long long)n);
  for (int i = 0; i < n; i++) {
    const unsigned char *p = (const unsigned char *)v[i].imdb;
    while (*p) h = (h ^ *p++) * 1099511628211ULL;
    h = misturar(h, (unsigned)v[i].naLista);
    h = misturar(h, (unsigned)v[i].fontes);
    h = misturar(h, (unsigned)v[i].listaFontes);
    h = misturar(h, (unsigned)v[i].naColecao);
    p = (const unsigned char *)v[i].titulo;
    while (*p) h = (h ^ *p++) * 1099511628211ULL;
  }
  return h;
}

static unsigned long long digestCatalogo(void) {
  unsigned long long h = 1469598103934665603ULL;
  h = misturar(h, (unsigned long long)cat_n());
  for (int i = 0; i < cat_n(); i++) {
    const CatItem *c = cat_item(i);
    const unsigned char *p = (const unsigned char *)c->imdb;
    while (*p) h = (h ^ *p++) * 1099511628211ULL;
    h = misturar(h, (unsigned)c->naLista);
    h = misturar(h, (unsigned)c->fontes);
    h = misturar(h, (unsigned)c->listaFontes);
    h = misturar(h, (unsigned)c->naColecao);
    p = (const unsigned char *)c->titulo;
    while (*p) h = (h ^ *p++) * 1099511628211ULL;
  }
  return h;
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

static void prepararBase(CatItem *base, int n, int desloc) {
  for (int i = 0; i < n; i++) {
    snprintf(base[i].imdb, sizeof base[i].imdb, "tt%07d", i + desloc);
    snprintf(base[i].titulo, sizeof base[i].titulo, "Titulo %d", i + desloc);
    snprintf(base[i].tipo, sizeof base[i].tipo, "movie");
  }
}

static int cenario(const char *nome, int repetida, int voltas) {
  int n = repetida ? CAT_MAX : CAT_MAX - 400;
  int qtd = 400;
  CatItem *base = calloc((size_t)n, sizeof *base);
  CatItem *in = calloc((size_t)qtd, sizeof *in);
  double *antes = calloc((size_t)voltas, sizeof *antes);
  double *depois = calloc((size_t)voltas, sizeof *depois);
  unsigned long long digestRef0 = 0, digestProd0 = 0;
  assert(base && in && antes && depois);
  prepararBase(base, n, 0);
  for (int k = 0; k < qtd; k++) {
    int id = repetida ? n - qtd + k : n + 1000 + k;
    snprintf(in[k].imdb, sizeof in[k].imdb, "tt%07d", id);
    snprintf(in[k].titulo, sizeof in[k].titulo, "Entrada %d", id);
    snprintf(in[k].tipo, sizeof in[k].tipo, "movie");
    if (!repetida) {
      in[k].naLista = 1;
      in[k].fontes = 1;
      in[k].listaFontes = 1;
    }
  }
  for (int r = 0; r < voltas; r++) {
    double t0, t1;
    RefMescla ref;
    unsigned long long dr, dp;
    int retRef, retProd;
    t0 = agoraMs();
    ref = mesclaReferencia(base, n, in, qtd);
    t1 = agoraMs();
    antes[r] = t1 - t0;
    dr = digestMescla(ref.v, ref.n);
    retRef = ref.ret;

    cat_definir_tudo(base, n, NULL, 0);
    t0 = agoraMs();
    retProd = cat_mesclar_listas(in, qtd);
    t1 = agoraMs();
    depois[r] = t1 - t0;
    dp = digestCatalogo();
    cat_quadro();
    if (retProd != retRef || dp != dr) {
      fprintf(stderr, "%s divergiu: ret %d/%d digest %llx/%llx\n",
              nome, retProd, retRef, dp, dr);
      return 1;
    }
    if (!r) { digestRef0 = dr; digestProd0 = dp; }
    if (ref.proprio) free(ref.v);
  }
  printf("catmescla_bench %s: antes=%.2f ms depois=%.2f ms digest=%llx/%llx\n",
         nome, mediana(antes, voltas), mediana(depois, voltas), digestRef0, digestProd0);
  free(antes); free(depois); free(base); free(in);
  return 0;
}

static unsigned rndState = 1;
static unsigned rnd(void) {
  rndState = rndState * 1664525u + 1013904223u;
  return rndState >> 8;
}

static int compararProducao(CatItem *base, int n, CatItem *in, int qtd, int falhaMalloc) {
  RefMescla ref = mesclaReferencia(base, n, in, qtd);
  unsigned long long dr = digestMescla(ref.v, ref.n);
  unsigned long long dp;
  int retRef = ref.ret, retProd;
  cat_definir_tudo(base, n, NULL, 0);
  if (falhaMalloc >= 0) armarFalhaMalloc(falhaMalloc);
  retProd = cat_mesclar_listas(in, qtd);
  desarmarFalhaMalloc();
  dp = digestCatalogo();
  cat_quadro();
  if (ref.proprio) free(ref.v);
  return retProd == retRef && dp == dr;
}

static int fuzz(void) {
  enum { CASOS = 400, MAXN = 80, MAXQ = 80 };
  CatItem *base = calloc(MAXN, sizeof *base);
  CatItem *in = calloc(MAXQ, sizeof *in);
  assert(base && in);
  rndState = 164;
  for (int caso = 0; caso < CASOS; caso++) {
    int n = 1 + (int)(rnd() % MAXN);
    int qtd = 1 + (int)(rnd() % MAXQ);
    memset(base, 0, sizeof *base * (size_t)MAXN);
    memset(in, 0, sizeof *in * (size_t)MAXQ);
    for (int i = 0; i < n; i++) {
      int id = (int)(rnd() % 31);
      if ((rnd() & 31) == 0) id += 1000;
      snprintf(base[i].imdb, sizeof base[i].imdb, "tt%07d", id);
      snprintf(base[i].titulo, sizeof base[i].titulo, "Base %d", id);
      base[i].naLista = (int)(rnd() & 1);
      base[i].fontes = (int)(rnd() & 7);
      base[i].listaFontes = (int)(rnd() & 7);
      base[i].naColecao = (int)(rnd() & 1);
    }
    for (int k = 0; k < qtd; k++) {
      int id = (int)(rnd() % 37);
      if ((rnd() & 15) != 0)
        snprintf(in[k].imdb, sizeof in[k].imdb, "tt%07d", id);
      snprintf(in[k].titulo, sizeof in[k].titulo, "Entrada %d", id);
      in[k].naLista = (int)(rnd() & 1);
      in[k].fontes = (int)(rnd() & 7);
      in[k].listaFontes = (int)(rnd() & 7);
      in[k].naColecao = (int)(rnd() & 1);
    }
    if (!compararProducao(base, n, in, qtd, -1)) {
      fprintf(stderr, "catmescla fuzz divergiu no caso %d\n", caso);
      return 1;
    }
  }
  free(base); free(in);
  printf("catmescla fuzz: PASS %d casos\n", CASOS);
  return 0;
}

static int capacidade(void) {
  CatItem *base = calloc((size_t)CAT_MAX, sizeof *base);
  CatItem in[6];
  int ok;
  assert(base);
  memset(in, 0, sizeof in);
  prepararBase(base, CAT_MAX, 0);
  for (int k = 0; k < 6; k++) {
    int id = 9000 + (k == 5 ? 0 : k);
    snprintf(in[k].imdb, sizeof in[k].imdb, "tt%07d", id);
    snprintf(in[k].titulo, sizeof in[k].titulo, "Entrada %d", id);
    in[k].naLista = 1;
    in[k].fontes = 1;
    in[k].listaFontes = 1;
  }
  ok = compararProducao(base, CAT_MAX, in, 6, -1);
  if (!ok) {
    fprintf(stderr, "catmescla capacidade: catalogo cheio divergiu\n");
    free(base);
    return 1;
  }
  prepararBase(base, CAT_MAX - 2, 0);
  ok = compararProducao(base, CAT_MAX - 2, in, 6, -1);
  free(base);
  if (!ok) {
    fprintf(stderr, "catmescla capacidade: duas vagas divergiu\n");
    return 1;
  }
  printf("catmescla capacidade: PASS cheio e duas vagas\n");
  return 0;
}

static int fallback(void) {
  CatItem base[24], in[20];
  memset(base, 0, sizeof base);
  memset(in, 0, sizeof in);
  prepararBase(base, 24, 0);
  for (int k = 0; k < 20; k++) {
    snprintf(in[k].imdb, sizeof in[k].imdb, "tt%07d", k < 12 ? k : 100 + k);
    snprintf(in[k].titulo, sizeof in[k].titulo, "Entrada %d", k);
    in[k].naLista = 1;
    in[k].fontes = 1;
    in[k].listaFontes = 1;
  }
  if (!compararProducao(base, 24, in, 20, 0)) {
    fprintf(stderr, "catmescla fallback: falha no primeiro malloc divergiu\n");
    return 1;
  }
  if (!compararProducao(base, 24, in, 20, 1)) {
    fprintf(stderr, "catmescla fallback: falha no segundo malloc divergiu\n");
    return 1;
  }
  printf("catmescla fallback: PASS primeiro e segundo malloc\n");
  return 0;
}

int main(int argc, char **argv) {
  const char *modo = argc > 1 ? argv[1] : "tudo";
  if (!strcmp(modo, "fallback")) return fallback();
  if (!strcmp(modo, "capacidade")) return capacidade();
  if (!strcmp(modo, "fuzz")) return fuzz();
  if (!strcmp(modo, "bench")) {
    int erro = 0;
    erro |= cenario("repetida", 1, 5);
    erro |= cenario("chegada", 0, 5);
    if (!erro) printf("catmescla_bench: PASS\n");
    return erro;
  }
  return 2;
}
