// Benchmark e fuzz diferencial da aplicacao em lote de Salvos/conta no
// catalogo. A referencia copia a sequencia anterior (busca linear por id +
// cat_definir_na_lista/cat_marcar_fonte por item); ordem, indices devolvidos
// e bandeiras publicadas tem de ser byte a byte equivalentes.
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "catalogo.h"
#include "idbase.h"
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

static unsigned long long misturar(unsigned long long h, unsigned long long v) {
  h ^= v + 0x9e3779b97f4a7c15ULL + (h << 6) + (h >> 2);
  return h;
}

static unsigned long long digestItens(const CatItem *v, int n) {
  unsigned long long h = 1469598103934665603ULL;
  h = misturar(h, (unsigned long long)n);
  for (int i = 0; i < n; i++) {
    const unsigned char *p = (const unsigned char *)v[i].imdb;
    while (*p) h = (h ^ *p++) * 1099511628211ULL;
    h = misturar(h, (unsigned)v[i].naLista);
    h = misturar(h, (unsigned)v[i].fontes);
    h = misturar(h, (unsigned)v[i].listaFontes);
    p = (const unsigned char *)v[i].titulo;
    while (*p) h = (h ^ *p++) * 1099511628211ULL;
    p = (const unsigned char *)v[i].tipo;
    while (*p) h = (h ^ *p++) * 1099511628211ULL;
  }
  return h;
}

static unsigned long long digestIndices(const int *v, int n) {
  unsigned long long h = 1469598103934665603ULL;
  h = misturar(h, (unsigned long long)n);
  for (int i = 0; i < n; i++) h = misturar(h, (unsigned long long)(long long)v[i]);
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
    p = (const unsigned char *)c->titulo;
    while (*p) h = (h ^ *p++) * 1099511628211ULL;
    p = (const unsigned char *)c->tipo;
    while (*p) h = (h ^ *p++) * 1099511628211ULL;
  }
  return h;
}

static void aplicarListaRef(CatItem *v, int i, int naLista) {
  unsigned bit = 1u; // fonte LOCAL (0), como no duble ajustes_fonte_biblioteca
  unsigned fontes = naLista ? v[i].listaFontes | bit : v[i].listaFontes & ~(bit | 1u);
  int marcada = fontes != 0;
  if (v[i].naLista == marcada && v[i].listaFontes == fontes) return;
  v[i].fontes = ((fontes & 1u) ? CAT_FONTE_NUVIO : 0) |
                ((fontes & 2u) ? CAT_FONTE_TRAKT : 0) |
                ((fontes & 4u) ? CAT_FONTE_SIMKL : 0);
  v[i].listaFontes = fontes;
  v[i].naLista = marcada;
}

static void aplicarFonteRef(CatItem *v, int i, int fonte) {
  if (v[i].naLista && (v[i].fontes & fonte) == fonte) return;
  v[i].naLista = 1;
  v[i].fontes |= fonte;
  v[i].listaFontes |= ((fonte & CAT_FONTE_NUVIO) ? 1u : 0u) |
                      ((fonte & CAT_FONTE_TRAKT) ? 2u : 0u) |
                      ((fonte & CAT_FONTE_SIMKL) ? 4u : 0u);
}

static int primeiroRef(const CatItem *v, int n, const char *id) {
  if (!id || !id[0]) return -1;
  for (int i = 0; i < n; i++)
    if (v[i].imdb[0] && idbase_mesmo(v[i].imdb, id)) return i;
  return -1;
}

// Copia da sequencia anterior de Salvos: cat_indice_por_imdb(id) e depois
// cat_definir_na_lista(primeiro, naLista), que relia o catalogo inteiro com o
// id EXATO da primeira copia encontrada.
static void listaReferencia(CatItem *v, int n, const char *const *ids, int qtd,
                            int naLista, int *primeiros) {
  for (int k = 0; k < qtd; k++) {
    int primeiro = primeiroRef(v, n, ids[k]);
    char id[sizeof v[0].imdb];
    primeiros[k] = primeiro;
    if (primeiro < 0) continue;
    snprintf(id, sizeof id, "%s", v[primeiro].imdb);
    for (int j = 0; j < n; j++)
      if (j == primeiro || (id[0] && idbase_mesmo(v[j].imdb, id)))
        aplicarListaRef(v, j, naLista);
  }
}

// Copia da sequencia anterior da conta: cat_indice_por_imdb(id) e depois
// cat_marcar_fonte(primeiro, fonte), que muda apenas a primeira copia.
static void fonteReferencia(CatItem *v, int n, const char *const *ids, int qtd,
                            int fonte, int *primeiros) {
  for (int k = 0; k < qtd; k++) {
    int primeiro = primeiroRef(v, n, ids[k]);
    primeiros[k] = primeiro;
    if (primeiro >= 0) aplicarFonteRef(v, primeiro, fonte);
  }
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

static void prepararBase(CatItem *base, int n, int qtdPresentes) {
  int inicio = n - qtdPresentes;
  for (int i = 0; i < n; i++) {
    int id = i >= inicio ? 2000000 + i - inicio : 1000000 + i;
    snprintf(base[i].imdb, sizeof base[i].imdb, "tt%07d", id);
    snprintf(base[i].titulo, sizeof base[i].titulo, "Titulo %d", id);
    snprintf(base[i].tipo, sizeof base[i].tipo, "movie");
    base[i].naLista = 0;
    base[i].fontes = 0;
    base[i].listaFontes = 0;
  }
}

static void limparMarcas(CatItem *base, int n) {
  for (int i = 0; i < n; i++) {
    base[i].naLista = 0;
    base[i].fontes = 0;
    base[i].listaFontes = 0;
  }
}

static unsigned long long digestTotal(const CatItem *v, int n, const int *primeiros, int qtd) {
  return misturar(digestItens(v, n), digestIndices(primeiros, qtd));
}

static unsigned long long digestTotalCatalogo(const int *primeiros, int qtd) {
  return misturar(digestCatalogo(), digestIndices(primeiros, qtd));
}

enum { OP_LISTA = 1, OP_FONTE = 2 };

static int executarProducao(CatItem *base, int n, const char *const *ids, int qtd,
                            int op, int naLista, int fonte, int *primeiros, int falhaMalloc) {
  cat_definir_tudo(base, n, NULL, 0);
  if (falhaMalloc >= 0) armarFalhaMalloc(falhaMalloc);
  if (op == OP_LISTA) cat_definir_na_lista_lote(ids, qtd, naLista, primeiros);
  else cat_marcar_fonte_lote(ids, qtd, fonte, primeiros);
  desarmarFalhaMalloc();
  return 0;
}

static int cenario(const char *nome, int op, int qtd, int voltas) {
  int n = CAT_MAX;
  CatItem *base = calloc((size_t)n, sizeof *base);
  char (*textos)[64] = calloc((size_t)qtd, sizeof *textos);
  const char **ids = calloc((size_t)qtd, sizeof *ids);
  int *refPrimeiros = calloc((size_t)qtd, sizeof *refPrimeiros);
  int *prodPrimeiros = calloc((size_t)qtd, sizeof *prodPrimeiros);
  double *antes = calloc((size_t)voltas, sizeof *antes);
  double *depois = calloc((size_t)voltas, sizeof *depois);
  unsigned long long digestRef0 = 0, digestProd0 = 0;
  assert(base && textos && ids && refPrimeiros && prodPrimeiros && antes && depois);
  prepararBase(base, n, qtd);
  for (int k = 0; k < qtd; k++) {
    snprintf(textos[k], sizeof textos[k], "tt%07d", 2000000 + k);
    ids[k] = textos[k];
  }
  for (int r = 0; r < voltas; r++) {
    double t0, t1;
    unsigned long long dr, dp;
    limparMarcas(base, n);
    t0 = agoraMs();
    if (op == OP_LISTA) listaReferencia(base, n, ids, qtd, 1, refPrimeiros);
    else fonteReferencia(base, n, ids, qtd, CAT_FONTE_NUVIO, refPrimeiros);
    t1 = agoraMs();
    antes[r] = t1 - t0;
    dr = digestTotal(base, n, refPrimeiros, qtd);

    limparMarcas(base, n);
    cat_definir_tudo(base, n, NULL, 0);
    t0 = agoraMs();
    if (op == OP_LISTA) cat_definir_na_lista_lote(ids, qtd, 1, prodPrimeiros);
    else cat_marcar_fonte_lote(ids, qtd, CAT_FONTE_NUVIO, prodPrimeiros);
    t1 = agoraMs();
    depois[r] = t1 - t0;
    dp = digestTotalCatalogo(prodPrimeiros, qtd);
    cat_quadro();
    if (dp != dr) {
      fprintf(stderr, "%s divergiu: digest %llx/%llx\n", nome, dp, dr);
      return 1;
    }
    if (!r) { digestRef0 = dr; digestProd0 = dp; }
  }
  printf("catbatch_bench %s: antes=%.2f ms depois=%.2f ms digest=%llx/%llx\n",
         nome, mediana(antes, voltas), mediana(depois, voltas), digestRef0, digestProd0);
  free(antes); free(depois); free(base); free(textos); free(ids);
  free(refPrimeiros); free(prodPrimeiros);
  return 0;
}

static unsigned rndState = 1;
static unsigned rnd(void) {
  rndState = rndState * 1664525u + 1013904223u;
  return rndState >> 8;
}

static void idAleatorio(char *dst, size_t tam) {
  int id = (int)(rnd() % 23);
  switch (rnd() % 9) {
  case 0: snprintf(dst, tam, "tt%03d", id); break;
  case 1: snprintf(dst, tam, "tt%03d:%u:%u", id, 1 + rnd() % 3, 1 + rnd() % 8); break;
  case 2: snprintf(dst, tam, "kitsu:%d", id); break;
  case 3: snprintf(dst, tam, "kitsu:%d:%u", id, 1 + rnd() % 8); break;
  case 4: snprintf(dst, tam, "kitsu:%d:%u:%u", id, 1 + rnd() % 2, 1 + rnd() % 8); break;
  case 5: snprintf(dst, tam, "abc%d", id); break;
  case 6: snprintf(dst, tam, "abc%d:%u", id, 1 + rnd() % 3); break;
  case 7: snprintf(dst, tam, "tmdb:t%d", id); break;
  default:
    if ((rnd() & 7) == 0) dst[0] = 0;
    else snprintf(dst, tam, "tt%03d", id + 40);
    break;
  }
}

static int compararFuzz(CatItem *base, int n, const char *const *ids, int qtd,
                        int op, int naLista, int fonte, int falhaMalloc) {
  CatItem *ref = malloc(sizeof *ref * (size_t)n);
  int *refPrimeiros = malloc(sizeof *refPrimeiros * (size_t)qtd);
  int *prodPrimeiros = malloc(sizeof *prodPrimeiros * (size_t)qtd);
  unsigned long long dr, dp;
  int ok;
  assert(ref && refPrimeiros && prodPrimeiros);
  memcpy(ref, base, sizeof *ref * (size_t)n);
  if (op == OP_LISTA) listaReferencia(ref, n, ids, qtd, naLista, refPrimeiros);
  else fonteReferencia(ref, n, ids, qtd, fonte, refPrimeiros);
  dr = digestTotal(ref, n, refPrimeiros, qtd);

  executarProducao(base, n, ids, qtd, op, naLista, fonte, prodPrimeiros, falhaMalloc);
  dp = digestTotalCatalogo(prodPrimeiros, qtd);
  cat_quadro();
  ok = dr == dp;
  if (!ok) {
    fprintf(stderr, "digest ref=%llx prod=%llx n=%d qtd=%d op=%d\n", dr, dp, n, qtd, op);
    for (int i = 0; i < n && i < cat_n(); i++) {
      const CatItem *c = cat_item(i);
      if (strcmp(ref[i].imdb, c->imdb) || ref[i].naLista != c->naLista ||
          ref[i].fontes != c->fontes || ref[i].listaFontes != c->listaFontes)
        fprintf(stderr, " item%d %s ref(l=%d f=%x lf=%x) prod(l=%d f=%x lf=%x)\n",
                i, ref[i].imdb, ref[i].naLista, ref[i].fontes, ref[i].listaFontes,
                c->naLista, c->fontes, c->listaFontes);
    }
    for (int k = 0; k < qtd; k++)
      if (refPrimeiros[k] != prodPrimeiros[k])
        fprintf(stderr, " primeiro%d %s ref=%d prod=%d\n", k, ids[k], refPrimeiros[k], prodPrimeiros[k]);
  }
  free(ref); free(refPrimeiros); free(prodPrimeiros);
  return ok;
}

static int fuzz(void) {
  enum { CASOS = 400, MAXN = 70, MAXQ = 70 };
  CatItem *base = calloc(MAXN, sizeof *base);
  char (*textos)[64] = calloc(MAXQ, sizeof *textos);
  const char **ids = calloc(MAXQ, sizeof *ids);
  assert(base && textos && ids);
  rndState = 169;
  for (int caso = 0; caso < CASOS; caso++) {
    int n = 1 + (int)(rnd() % MAXN);
    int qtd = 1 + (int)(rnd() % MAXQ);
    int op = (rnd() & 1) ? OP_LISTA : OP_FONTE;
    int naLista = (int)(rnd() & 1);
    int fonte = (int[]){ CAT_FONTE_NUVIO, CAT_FONTE_TRAKT, CAT_FONTE_SIMKL }[rnd() % 3];
    memset(base, 0, sizeof *base * (size_t)MAXN);
    memset(textos, 0, sizeof *textos * (size_t)MAXQ);
    for (int i = 0; i < n; i++) {
      idAleatorio(base[i].imdb, sizeof base[i].imdb);
      snprintf(base[i].titulo, sizeof base[i].titulo, "Base %d", i);
      snprintf(base[i].tipo, sizeof base[i].tipo, "%s", (rnd() & 1) ? "movie" : "series");
      base[i].naLista = (int)(rnd() & 1);
      base[i].fontes = (int)(rnd() & 7);
      base[i].listaFontes = (int)(rnd() & 7);
    }
    for (int k = 0; k < qtd; k++) {
      idAleatorio(textos[k], sizeof textos[k]);
      ids[k] = textos[k];
    }
    if (!compararFuzz(base, n, ids, qtd, op, naLista, fonte, -1)) {
      fprintf(stderr, "catbatch fuzz divergiu no caso %d\n", caso);
      return 1;
    }
  }
  free(base); free(textos); free(ids);
  printf("catbatch fuzz: PASS %d casos\n", CASOS);
  return 0;
}

// Regressao deterministica da nao-transitividade de idbase_mesmo: a base
// "tt100" casa com dois episodios, mas os episodios nao casam entre si. A
// primeira copia encontrada muda o conjunto marcado e a ordem tem de ser a da
// varredura antiga.
static int identidade(void) {
  CatItem base[8];
  const char *ids[3] = { "tt100", "tt100:2:2", "kitsu:7" };
  memset(base, 0, sizeof base);
  snprintf(base[0].imdb, sizeof base[0].imdb, "tt100:1:1");
  snprintf(base[1].imdb, sizeof base[1].imdb, "tt100");
  snprintf(base[2].imdb, sizeof base[2].imdb, "tt100:2:2");
  snprintf(base[3].imdb, sizeof base[3].imdb, "kitsu:7:1");
  snprintf(base[4].imdb, sizeof base[4].imdb, "kitsu:7");
  snprintf(base[5].imdb, sizeof base[5].imdb, "kitsu:7:2");
  snprintf(base[6].imdb, sizeof base[6].imdb, "abc");
  snprintf(base[7].imdb, sizeof base[7].imdb, "abc:1");
  for (int i = 0; i < 8; i++) snprintf(base[i].titulo, sizeof base[i].titulo, "T%d", i);
  if (!compararFuzz(base, 8, ids, 3, OP_LISTA, 1, CAT_FONTE_NUVIO, -1)) {
    fprintf(stderr, "catbatch identidade: ids com episodio divergiram\n");
    return 1;
  }
  printf("catbatch identidade: PASS ids com episodio\n");
  return 0;
}

static int fallback(void) {
  enum { N = 36, Q = 24 };
  CatItem base[N];
  char textos[Q][64];
  const char *ids[Q];
  memset(base, 0, sizeof base);
  memset(textos, 0, sizeof textos);
  rndState = 916;
  for (int i = 0; i < N; i++) {
    idAleatorio(base[i].imdb, sizeof base[i].imdb);
    snprintf(base[i].titulo, sizeof base[i].titulo, "Base %d", i);
  }
  for (int k = 0; k < Q; k++) {
    idAleatorio(textos[k], sizeof textos[k]);
    ids[k] = textos[k];
  }
  if (!compararFuzz(base, N, ids, Q, OP_LISTA, 1, CAT_FONTE_NUVIO, 0)) {
    fprintf(stderr, "catbatch fallback lista: falha no malloc divergiu\n");
    return 1;
  }
  if (!compararFuzz(base, N, ids, Q, OP_FONTE, 1, CAT_FONTE_NUVIO, 0)) {
    fprintf(stderr, "catbatch fallback fonte: falha no malloc divergiu\n");
    return 1;
  }
  printf("catbatch fallback: PASS malloc do indice\n");
  return 0;
}

int main(int argc, char **argv) {
  const char *modo = argc > 1 ? argv[1] : "tudo";
  if (!strcmp(modo, "fallback")) return fallback();
  if (!strcmp(modo, "identidade")) return identidade();
  if (!strcmp(modo, "fuzz")) return fuzz();
  if (!strcmp(modo, "bench")) {
    int erro = 0;
    erro |= cenario("salvos2000", OP_LISTA, CAT_MAX < 2000 ? CAT_MAX : 2000, 5);
    erro |= cenario("conta500", OP_FONTE, CAT_MAX < 500 ? CAT_MAX : 500, 5);
    if (!erro) printf("catbatch_bench: PASS\n");
    return erro;
  }
  return 2;
}
