// Benchmark e prova diferencial do indice do cache de livecat. A referencia
// abaixo copia a procura linear e a mesma politica de substituicao anteriores.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <time.h>

#ifdef LIVECAT_TEST_MALLOC
static void *nvTestMalloc(size_t n);
#define malloc nvTestMalloc
#endif
#include "../src/livecat.c"
#ifdef LIVECAT_TEST_MALLOC
#undef malloc
#endif

static time_t agoraFake = 1800000000;
time_t time(time_t *out) {
  if (out) *out = agoraFake;
  return agoraFake;
}

int dados_gravar(const char *nome, const char *conteudo) {
  (void)nome; (void)conteudo;
  return 1;
}
char *dados_ler(const char *nome) {
  (void)nome;
  return NULL;
}
char *rede_postar_st(const char *url, int segundos, const char *const *cabecalhos,
                     const char *corpo, int *status) {
  (void)url; (void)segundos; (void)cabecalhos; (void)corpo;
  if (status) *status = 500;
  return NULL;
}
int js_bruto(const char *ini, const char *fim, const char *chave, char *dst, size_t tam) {
  (void)ini; (void)fim; (void)chave; (void)dst; (void)tam;
  return 0;
}
int js_cadeia(const char *p, char *dst, size_t tam) {
  (void)p; (void)dst; (void)tam;
  return 0;
}

#ifdef LIVECAT_TEST_MALLOC
static int falhaIndice;
static void *nvTestMalloc(size_t n) {
  if (falhaIndice && n == sizeof *cacheIdx * LIVECAT_HASH_CAP) return NULL;
  return malloc(n);
}
#endif

typedef struct { char base[BASE_MAX]; signed char sec; int dia; } RefEnt;
static RefEnt refCache[CACHE_MAX];
static int refN, refProximo;

static int refAchar(const char *base) {
  for (int i = 0; i < refN; i++)
    if (!strcmp(refCache[i].base, base)) return i;
  return -1;
}

// Copia da implementacao linear anterior, incluindo a substituicao do mais
// antigo quando os 3000 lugares estao cheios.
static void refGuardar(const char *base, int sec) {
  int i = refAchar(base);
  if (i < 0) {
    if (refN >= CACHE_MAX) {
      i = refProximo;
      for (int j = 0; j < refN; j++)
        if (refCache[j].dia < refCache[i].dia) i = j;
      refProximo = (i + 1) % CACHE_MAX;
    } else i = refN++;
    snprintf(refCache[i].base, sizeof refCache[i].base, "%s", base);
  }
  refCache[i].sec = (signed char)sec;
  refCache[i].dia = hoje();
}

static void refExpirar(void) {
  for (int i = refN - 1; i >= 0; i--)
    if (hoje() - refCache[i].dia >= VALIDADE_DIAS || refCache[i].dia > hoje())
      refCache[i] = refCache[--refN];
}

static const char *refSecao(const char *nome, int *resolvido) {
  char base[BASE_MAX];
  int k;
  if (resolvido) *resolvido = 0;
  nv_nome_base(nome, base, sizeof base);
  k = refAchar(base);
  if (k < 0 || refCache[k].dia > hoje() || hoje() - refCache[k].dia >= VALIDADE_DIAS) return NULL;
  if (resolvido) *resolvido = 1;
  return refCache[k].sec < 0 ? NULL : SECAO[refCache[k].sec];
}

static uint64_t misturar(uint64_t h, const void *dado, size_t n) {
  const unsigned char *p = dado;
  for (size_t i = 0; i < n; i++) {
    h ^= p[i];
    h *= UINT64_C(1099511628211);
  }
  return h;
}

static uint64_t digestCache(int referencia) {
  int n = referencia ? refN : nCache;
  uint64_t h = UINT64_C(14695981039346656037);
  h = misturar(h, &n, sizeof n);
  for (int i = 0; i < n; i++) {
    const char *base = referencia ? refCache[i].base : cache[i].base;
    int sec = referencia ? refCache[i].sec : cache[i].sec;
    int dia = referencia ? refCache[i].dia : cache[i].dia;
    h = misturar(h, base, strlen(base) + 1);
    h = misturar(h, &sec, sizeof sec);
    h = misturar(h, &dia, sizeof dia);
  }
  return h;
}

static uint64_t digestConsultas(const char **consultas, int qtd, int referencia) {
  uint64_t h = UINT64_C(14695981039346656037);
  for (int i = 0; i < qtd; i++) {
    int resolvido = -1;
    const char *sec = referencia ? refSecao(consultas[i], &resolvido) : livecat_secao(consultas[i], &resolvido);
    h = misturar(h, &resolvido, sizeof resolvido);
    h = misturar(h, sec ? sec : "<null>", strlen(sec ? sec : "<null>") + 1);
  }
  return h;
}

static double agoraMsReal(void) {
  struct timespec ts;
  clock_gettime(CLOCK_MONOTONIC, &ts);
  return (double)ts.tv_sec * 1000.0 + (double)ts.tv_nsec / 1000000.0;
}

static int cmpDouble(const void *a, const void *b) {
  double x = *(const double *)a, y = *(const double *)b;
  return (x > y) - (x < y);
}
static double mediana(double *v, int n) {
  qsort(v, (size_t)n, sizeof *v, cmpDouble);
  return v[n / 2];
}

static void prepararIndiceProducao(void) {
  if (!cache) cache = malloc(sizeof *cache * CACHE_MAX);
  nCache = 0;
  cacheIdxMontar();
}

static void limparEstado(void) {
  nCache = 0;
  if (cacheIdx) memset(cacheIdx, 0, sizeof *cacheIdx * LIVECAT_HASH_CAP);
  refN = 0;
  memset(refCache, 0, sizeof refCache);
}

static void produzirExpirar(void) {
  const char *nome = "expelidor";
  const char *out[1];
  unsigned char sem = 0;
  (void)livecat_sugerir(&nome, &sem, 1, out, NULL);
}

static int verificarIndice(void) {
  for (int i = 0; i < nCache; i++)
    if (achar(cache[i].base) != i) return 0;
  return 1;
}

static int modoFuzz(void) {
  static char bases[4200][32];
  uint64_t estado = UINT64_C(0x9e3779b97f4a7c15);
  prepararIndiceProducao();
  for (int i = 0; i < 4200; i++) snprintf(bases[i], sizeof bases[i], "canal base %04d", i);
  for (int passo = 0; passo < 1200; passo++) {
    estado ^= estado << 13; estado ^= estado >> 7; estado ^= estado << 17;
    unsigned r = (unsigned)(estado % 100);
    if (r < 76) {
      int id = (int)((estado >> 24) % 4200);
      int sec = (int)((estado >> 40) % 10) - 1;
      guardar(bases[id], sec);
      refGuardar(bases[id], sec);
    } else if (r < 88) {
      agoraFake += 86400 + (time_t)(estado % 3) * 86400;
      produzirExpirar();
      refExpirar();
    } else {
      int id = (int)((estado >> 24) % 4200);
      int a = achar(bases[id]);
      int b = refAchar(bases[id]);
      if ((a < 0) != (b < 0) || (a >= 0 && (cache[a].sec != refCache[b].sec || cache[a].dia != refCache[b].dia))) {
        printf("livecat fuzz: divergencia consulta passo=%d id=%d\n", passo, id);
        return 1;
      }
    }
  }
  uint64_t da = digestCache(0), db = digestCache(1);
  if (da != db || !verificarIndice()) {
    printf("livecat fuzz: divergencia digest=%llx/%llx indice=%d\n",
           (unsigned long long)da, (unsigned long long)db, verificarIndice());
    return 1;
  }
  printf("livecat fuzz: PASS 1200 passos digest=%llx\n", (unsigned long long)da);
  return 0;
}

static int modoFallback(void) {
#ifdef LIVECAT_TEST_MALLOC
  falhaIndice = 1;
  prepararIndiceProducao();
  if (cacheIdx) {
    printf("livecat fallback: indice alocado apesar da falha\n");
    return 1;
  }
  { int rc = modoFuzz();
    if (!rc) printf("livecat fallback: PASS malloc do indice\n");
    return rc; }
#else
  printf("livecat fallback: binario sem injecao\n");
  return 1;
#endif
}

static int modoBench(void) {
  enum { QTD = 2000, RODADAS = 12, REPETE = 5 };
  static char bases[CACHE_MAX][32];
  static char nomes[QTD][64];
  static const char *consultas[QTD];
  double antes[REPETE], depois[REPETE], antesCarga[REPETE], depoisCarga[REPETE];
  uint64_t digestAntes = 0, digestDepois = 0, digestConsultaAntes = 0, digestConsultaDepois = 0;
  prepararIndiceProducao();
  for (int i = 0; i < CACHE_MAX; i++) snprintf(bases[i], sizeof bases[i], "canal base %04d", i);
  for (int i = 0; i < QTD; i++) {
    if (i % 5 == 0) snprintf(nomes[i], sizeof nomes[i], "ausente %04d hd", i);
    else snprintf(nomes[i], sizeof nomes[i], "canal base %04d hd", (i * 37) % CACHE_MAX);
    consultas[i] = nomes[i];
  }
  for (int r = 0; r < REPETE; r++) {
    double t0, t1;
    limparEstado();
    t0 = agoraMsReal();
    for (int i = 0; i < CACHE_MAX; i++) refGuardar(bases[i], i % NSECAO);
    t1 = agoraMsReal();
    antesCarga[r] = t1 - t0;
    digestAntes = digestCache(1);

    limparEstado();
    t0 = agoraMsReal();
    for (int i = 0; i < CACHE_MAX; i++) guardar(bases[i], i % NSECAO);
    t1 = agoraMsReal();
    depoisCarga[r] = t1 - t0;
    digestDepois = digestCache(0);
  }
  if (digestAntes != digestDepois) {
    printf("livecat_bench carga: digest divergente %llx/%llx\n",
           (unsigned long long)digestAntes, (unsigned long long)digestDepois);
    return 1;
  }

  /* Deixa a producao no estado final; a referencia e refeita igual. */
  limparEstado();
  for (int i = 0; i < CACHE_MAX; i++) refGuardar(bases[i], i % NSECAO);
  for (int i = 0; i < CACHE_MAX; i++) guardar(bases[i], i % NSECAO);
  digestConsultaAntes = digestConsultas(consultas, QTD, 1);
  digestConsultaDepois = digestConsultas(consultas, QTD, 0);
  if (digestConsultaAntes != digestConsultaDepois) {
    printf("livecat_bench consulta: digest divergente %llx/%llx\n",
           (unsigned long long)digestConsultaAntes, (unsigned long long)digestConsultaDepois);
    return 1;
  }

  for (int r = 0; r < REPETE; r++) {
    double t0 = agoraMsReal();
    unsigned long long usa = 0;
    for (int volta = 0; volta < RODADAS; volta++)
      for (int i = 0; i < QTD; i++) {
        int resolvido = 0;
        const char *sec = refSecao(consultas[i], &resolvido);
        usa += (unsigned long long)resolvido + (sec ? (unsigned long long)sec[0] : 0);
      }
    antes[r] = (agoraMsReal() - t0) / RODADAS;
    if (!usa) return 1;

    t0 = agoraMsReal();
    usa = 0;
    for (int volta = 0; volta < RODADAS; volta++)
      for (int i = 0; i < QTD; i++) {
        int resolvido = 0;
        const char *sec = livecat_secao(consultas[i], &resolvido);
        usa += (unsigned long long)resolvido + (sec ? (unsigned long long)sec[0] : 0);
      }
    depois[r] = (agoraMsReal() - t0) / RODADAS;
    if (!usa) return 1;
  }

  printf("livecat_bench carga3000: antes=%.2f ms depois=%.2f ms digest=%llx/%llx\n",
         mediana(antesCarga, REPETE), mediana(depoisCarga, REPETE),
         (unsigned long long)digestAntes, (unsigned long long)digestDepois);
  printf("livecat_bench consulta2000: antes=%.2f ms depois=%.2f ms digest=%llx/%llx\n",
         mediana(antes, REPETE), mediana(depois, REPETE),
         (unsigned long long)digestConsultaAntes, (unsigned long long)digestConsultaDepois);
  printf("livecat_bench: PASS\n");
  return 0;
}

int main(int argc, char **argv) {
  const char *modo = argc > 1 ? argv[1] : "bench";
  int rc;
  if (!strcmp(modo, "fuzz")) rc = modoFuzz();
  else if (!strcmp(modo, "fallback")) rc = modoFallback();
  else rc = modoBench();
  free(cache);
  free(cacheIdx);
  return rc;
}
