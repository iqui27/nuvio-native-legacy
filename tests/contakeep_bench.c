// Benchmark e fuzz diferencial da contagem de titulos mantidos na biblioteca
// da conta. A referencia repete o percurso anterior de sync.c: para cada item
// guardado, reler o array JSON inteiro ate achar o content_id. A saida publica
// e a contagem inteira; o digest agrega os bytes dessas contagens em serie.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "contalib.h"
#include "js.h"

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

static unsigned rndState = 0x9e3779b9u;
static unsigned rnd(void) {
  rndState ^= rndState << 13;
  rndState ^= rndState >> 17;
  rndState ^= rndState << 5;
  return rndState;
}

// A contagem anterior, copiada do laco que sync.c fazia sobre bibBlob.
static int mantidosReferencia(const char *json) {
  int before = contalib_n(), kept = 0;
  for (int i = 0; i < before; i++) {
    const ContaLibItem *old = contalib_item(i);
    for (const char *p = js_raiz_array(json); p; p = js_prox(js_fim(p))) {
      char id[24];
      if (js_texto(p, js_fim(p), "content_id", id, sizeof id) &&
          !strcmp(old->id, id)) {
        kept++;
        break;
      }
    }
  }
  return kept;
}

static void idDo(char out[24], int n) {
  snprintf(out, 24, "tt%07d", n);
}

static char *jsonFixo(int linhas, int idsAntigos, int novosBase) {
  size_t cap = (size_t)linhas * 180u + 16u, k = 0;
  char *json = malloc(cap);
  if (!json) return NULL;
  k += (size_t)snprintf(json + k, cap - k, "[");
  for (int i = 0; i < linhas; i++) {
    char id[24];
    idDo(id, i < idsAntigos ? i : novosBase + i);
    k += (size_t)snprintf(json + k, cap - k,
                          "%s{\"content_id\":\"%s\",\"content_type\":\"movie\","
                          "\"name\":\"T%d\",\"added_at\":%lld}",
                          i ? "," : "", id, i, 1700000000000LL + (long long)i);
  }
  snprintf(json + k, cap - k, "]");
  return json;
}

static int semearConta(const char *json) {
  int n;
  contalib_esquecer();
  n = contalib_ler_biblioteca(json);
  return n >= 0 ? n : -1;
}

static int cmpDouble(const void *a, const void *b) {
  double x = *(const double *)a, y = *(const double *)b;
  return (x > y) - (x < y);
}

static double mediana5(int (*fn)(const char *), const char *json) {
  double v[5];
  for (int i = 0; i < 5; i++) {
    double a = agoraMs();
    volatile int r = fn(json);
    (void)r;
    v[i] = agoraMs() - a;
  }
  qsort(v, 5, sizeof v[0], cmpDouble);
  return v[2];
}

static int prepararPiorCaso(char **velho, char **novo) {
  *velho = jsonFixo(500, 500, 900000);
  *novo = jsonFixo(2000, 300, 1000000);
  if (!*velho || !*novo) return 0;
  return semearConta(*velho) == 500;
}

static int bench(void) {
  char *velho = NULL, *novo = NULL;
  double antes, depois;
  int ref, novoN;
  unsigned long long digest;
  if (!prepararPiorCaso(&velho, &novo)) {
    puts("contakeep bench setup: FAIL");
    return 1;
  }
  ref = mantidosReferencia(novo);
  novoN = contalib_mantidos_contar(novo);
  digest = misturar(1469598103934665603ULL, (unsigned)ref);
  digest = misturar(digest, (unsigned)novoN);
  if (ref != 300 || novoN != ref) {
    printf("contakeep bench digest: FAIL ref=%d novo=%d\n", ref, novoN);
    return 1;
  }
  antes = mediana5(mantidosReferencia, novo);
  depois = mediana5(contalib_mantidos_contar, novo);
  printf("contakeep_bench bib500_snap2000: antes=%.2f ms depois=%.2f ms digest=%016llx\n",
         antes, depois, digest);
  free(velho);
  free(novo);
  contalib_esquecer();
  return 0;
}

// Caso aleatorio pequeno. Algumas linhas do snapshot repetem ids, algumas nao
// tem content_id e algumas apontam fora da lista guardada; a referencia e a
// implementacao precisam concordar em todos.
static char *jsonCaso(int linhas, char ids[][24], int *nIds, int velhoN) {
  size_t cap = (size_t)(linhas + 1) * 180u + 16u, k = 0;
  char *json = malloc(cap);
  if (!json) return NULL;
  k += (size_t)snprintf(json + k, cap - k, "[");
  for (int i = 0; i < linhas; i++) {
    unsigned modo = rnd() % 100u;
    char id[24];
    int temId = 1;
    if (modo < 4u) {
      id[0] = 0;
      temId = 0;
    } else if (modo < 44u && velhoN > 0) {
      snprintf(id, sizeof id, "%s", ids[rnd() % (unsigned)velhoN]);
    } else if (modo < 58u && *nIds > 0) {
      snprintf(id, sizeof id, "%s", ids[velhoN + (rnd() % (unsigned)*nIds)]);
    } else {
      idDo(id, 2000000 + *nIds);
      if (*nIds + velhoN < 900) {
        snprintf(ids[velhoN + *nIds], 24, "%s", id);
        (*nIds)++;
      }
    }
    if (temId) {
      k += (size_t)snprintf(json + k, cap - k,
                            "%s{\"content_id\":\"%s\",\"content_type\":\"movie\","
                            "\"name\":\"R%d\",\"added_at\":%lld}",
                            i ? "," : "", id, i,
                            1700000000000LL + (long long)(rnd() % 100000u));
    } else {
      k += (size_t)snprintf(json + k, cap - k,
                            "%s{\"content_type\":\"movie\",\"name\":\"sem id\"}",
                            i ? "," : "");
    }
  }
  snprintf(json + k, cap - k, "]");
  return json;
}

static char *jsonInicial(char ids[][24], int n) {
  size_t cap = (size_t)(n + 1) * 180u + 16u, k = 0;
  char *json = malloc(cap);
  if (!json) return NULL;
  k += (size_t)snprintf(json + k, cap - k, "[");
  for (int i = 0; i < n; i++) {
    k += (size_t)snprintf(json + k, cap - k,
                          "%s{\"content_id\":\"%s\",\"content_type\":\"movie\","
                          "\"name\":\"O%d\",\"added_at\":%lld}",
                          i ? "," : "", ids[i], i, 1700000000000LL + (long long)i);
  }
  snprintf(json + k, cap - k, "]");
  return json;
}

static int fuzz(void) {
  enum { CASOS = 240, IDS_MAX = 900 };
  static char ids[IDS_MAX][24];
  unsigned long long digestRef = 1469598103934665603ULL, digestNovo = digestRef;
  int falhou = 0;
  rndState = 0x9e3779b9u;
  for (int c = 0; c < CASOS; c++) {
    int velhoN = (int)(rnd() % 121u), remotoN = (int)(rnd() % 221u), nIds = 0;
    char *inicial, *remoto;
    int ref, novo;
    for (int i = 0; i < velhoN; i++) idDo(ids[i], 3000000 + c * 128 + i);
    inicial = jsonInicial(ids, velhoN);
    remoto = inicial ? jsonCaso(remotoN, ids, &nIds, velhoN) : NULL;
    if (!inicial || !remoto || semearConta(inicial) != velhoN) {
      printf("contakeep fuzz setup: FAIL caso=%d\n", c);
      falhou = 1;
    } else {
      ref = mantidosReferencia(remoto);
      novo = contalib_mantidos_contar(remoto);
      digestRef = misturar(digestRef, (unsigned)ref);
      digestNovo = misturar(digestNovo, (unsigned)novo);
      if (ref != novo) {
        printf("contakeep fuzz: FAIL caso=%d ref=%d novo=%d\n", c, ref, novo);
        falhou = 1;
      }
    }
    free(inicial);
    free(remoto);
    if (falhou) break;
  }
  contalib_esquecer();
  if (falhou || digestRef != digestNovo) return 1;
  printf("contakeep fuzz: PASS %d casos digest=%016llx\n", CASOS, digestNovo);
  return 0;
}

#define CLB_TETO_TESTE_LINHAS 2001

static int fallback(void) {
  char *velho = NULL, *novo = NULL;
  int esperado, ok = 1, pontos = 0;
  if (!prepararPiorCaso(&velho, &novo)) return 1;
  esperado = mantidosReferencia(novo);
  for (int ponto = 0; ponto < 4; ponto++) {
    int obtido;
    armarFalhaMalloc(ponto);
    obtido = contalib_mantidos_contar(novo);
    desarmarFalhaMalloc();
    pontos++;
    if (obtido != esperado) {
      printf("contakeep fallback: FAIL ponto=%d obtido=%d esperado=%d\n",
             ponto, obtido, esperado);
      ok = 0;
    }
  }
  free(velho);
  free(novo);
  contalib_esquecer();
  if (!ok) return 1;

  // A linha 2001 ultrapassa o teto documentado de quatro paginas e obriga o
  // percurso linear mesmo sem falha de malloc; a resposta continua exata.
  velho = jsonFixo(10, 10, 900000);
  novo = jsonFixo(CLB_TETO_TESTE_LINHAS, 10, 1000000);
  if (!velho || !novo || semearConta(velho) != 10 ||
      contalib_mantidos_contar(novo) != mantidosReferencia(novo)) {
    puts("contakeep teto linear: FAIL");
    ok = 0;
  } else {
    puts("contakeep teto linear: PASS 2001 linhas");
  }
  free(velho);
  free(novo);
  contalib_esquecer();
  if (!ok) return 1;
  printf("contakeep fallback: PASS %d pontos de malloc\n", pontos);
  return 0;
}

int main(int argc, char **argv) {
  if (argc > 1 && !strcmp(argv[1], "bench")) return bench();
  if (argc > 1 && !strcmp(argv[1], "fallback")) return fallback();
  return fuzz();
}
