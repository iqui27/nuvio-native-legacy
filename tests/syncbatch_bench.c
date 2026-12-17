// Benchmark e fuzz diferencial da aplicacao do pull de progresso da conta no
// catalogo. O script compila o mesmo harness com catalogo.c/syncprog.c da base
// e da branch; o digest cobre o estado final do progresso e do catalogo.
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "catalogo.h"
#include "progresso.h"
#include "syncprog.h"

// ---- borda de conta/perfil/armazenamento -----------------------------------
static char *arquivo;
char *dados_ler(const char *n) { (void)n; return arquivo ? strdup(arquivo) : NULL; }
int dados_gravar(const char *n, const char *c) {
  (void)n;
  free(arquivo);
  arquivo = strdup(c ? c : "");
  return arquivo != NULL;
}
int dados_apagar(const char *n) { (void)n; free(arquivo); arquivo = NULL; return 1; }
const char *dados_cliente_id(void) { return "syncbatch-cliente"; }
const char *dados_dir(void) { return "/tmp"; }
const char *nv_android_cache_dir(void) { return "/tmp"; }
int perfis_ativo(void) { return 1; }
uint64_t perfis_sessao_geracao(void) { return 0; }
int perfis_sessao_atual(uint64_t g) { return !g; }
int perfis_sessao_travar(uint64_t g) { return !g; }
void perfis_sessao_destravar(void) {}
const char *sessao_usuario(void) { return "syncbatch-user"; }
int sessao_identidade_local_copiar(char *u, size_t nu, char *j, size_t nj) {
  snprintf(u, nu, "syncbatch-user");
  snprintf(j, nj, "syncbatch-token");
  return 1;
}
int sessao_token_copiar(char *j, size_t nj) { snprintf(j, nj, "syncbatch-token"); return 1; }
void sessao_token_recusado(const char *t) { (void)t; }

// ---- borda de catalogo ------------------------------------------------------
int ajustes_idioma_ingles(void) { return 1; }
int ajustes_idioma(void) { return 1; }
int ajustes_fonte_biblioteca(void) { return 0; }
int ajustes_cw_concluido(void) { return 90; }
const char *desc_tmdb_idioma(void) { return "pt-BR"; }
const char *i18n(const char *s) { return s; }
const char *idioma_mes_data(int mes, const char *nomePt) { (void)mes; return nomePt; }
const char *desc_genero_pt(const char *g) { return g; }

// ---- rede falsa -------------------------------------------------------------
static char *resposta;
static int chamadasRpc;
char *sessao_rpc(const char *funcao, const char *corpo, int *status) {
  (void)funcao; (void)corpo;
  chamadasRpc++;
  if (status) *status = 200;
  return strdup(resposta ? resposta : "[]");
}
char *nuvem_rpc_com(const char *funcao, const char *corpo, const char *jwt, int *status) {
  (void)jwt;
  return sessao_rpc(funcao, corpo, status);
}

// ---- malloc injetavel, usado so no objeto catalogo.c do build de fallback ---
#ifdef NV_TEST_MALLOC
static size_t falhaTam;
static int falhaModo, falhaVistos, falhasInjetadas;
void *nvTestMalloc(size_t tam) {
  int falhar = 0;
  if (falhaModo && tam == falhaTam) {
    falhaVistos++;
    falhar = falhaVistos == 1;
  }
  if (falhar) { falhasInjetadas++; return NULL; }
  return calloc(1, tam);
}
static void armarFalha(size_t tam, int modo) { falhaTam = tam; falhaModo = modo; falhaVistos = 0; }
static void desarmarFalha(void) { falhaModo = 0; falhaVistos = 0; }
#else
static void armarFalha(size_t tam, int modo) { (void)tam; (void)modo; }
static void desarmarFalha(void) {}
#endif

static size_t indiceBytes(int m) {
  int baldes = 16;
  if (m < 1 || m >= 65535) return 0;
  while (baldes < m && baldes < 32768) baldes *= 2;
  return (size_t)(baldes + 1) * sizeof(unsigned short) + (size_t)m * sizeof(unsigned short);
}

// ---- digest -----------------------------------------------------------------
static unsigned long long misturar(unsigned long long h, unsigned long long v) {
  h ^= v + 0x9e3779b97f4a7c15ULL + (h << 6) + (h >> 2);
  return h;
}
static unsigned long long misturarTexto(unsigned long long h, const char *s) {
  const unsigned char *p = (const unsigned char *)(s ? s : "");
  while (*p) h = (h ^ *p++) * 1099511628211ULL;
  return misturar(h, 0xfeedULL);
}
static unsigned long long digestProgresso(unsigned long long h) {
  ProgRegistro regs[PROG_MAX];
  int n = prog_ler(regs, PROG_MAX);
  h = misturar(h, (unsigned long long)n);
  for (int i = 0; i < n; i++) {
    const ProgRegistro *r = &regs[i];
    h = misturarTexto(h, r->chave);
    h = misturarTexto(h, r->contentId);
    h = misturarTexto(h, r->tipo);
    h = misturarTexto(h, r->videoId);
    h = misturar(h, (unsigned long long)r->perfil);
    h = misturar(h, (unsigned long long)r->temporada);
    h = misturar(h, (unsigned long long)r->episodio);
    h = misturar(h, (unsigned long long)llround(r->posSeg * 1000.0));
    h = misturar(h, (unsigned long long)llround(r->durSeg * 1000.0));
    h = misturar(h, (unsigned long long)r->lastWatchedMs);
    h = misturar(h, (unsigned long long)r->pendente);
    h = misturar(h, (unsigned long long)r->tocou);
    h = misturar(h, (unsigned long long)r->videoIdPendente);
  }
  return h;
}
static unsigned long long digestCatalogo(unsigned long long h) {
  int n = cat_n();
  h = misturar(h, (unsigned long long)n);
  for (int i = 0; i < n; i++) {
    const CatItem *c = cat_item(i);
    if (!c) { h = misturar(h, 0xdeadbeefULL); continue; }
    h = misturarTexto(h, c->imdb);
    h = misturarTexto(h, c->tipo);
    h = misturarTexto(h, c->nomeEpisodio);
    h = misturar(h, (unsigned long long)c->progresso);
    h = misturar(h, (unsigned long long)c->restanteMin);
    h = misturar(h, (unsigned long long)c->restanteSeg);
    h = misturar(h, (unsigned long long)c->temporada);
    h = misturar(h, (unsigned long long)c->episodio);
    h = misturar(h, (unsigned long long)c->retomadoMs);
    h = misturar(h, (unsigned long long)c->tvdbEp);
  }
  return h;
}

// ---- cenarios ---------------------------------------------------------------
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

static void idAlvo(char *dst, size_t tam, int k) {
  snprintf(dst, tam, "tt%07d", 9000000 + k);
}
static void prepararBaseBench(CatItem *base, int n, int qtd) {
  int primeiro = n - 2 * qtd;
  memset(base, 0, sizeof *base * (size_t)n);
  for (int i = 0; i < n; i++) {
    int alvo = i >= primeiro ? (i - primeiro) % qtd : -1;
    if (alvo >= 0) idAlvo(base[i].imdb, sizeof base[i].imdb, alvo);
    else snprintf(base[i].imdb, sizeof base[i].imdb, "tt%07d", 1000000 + i);
    snprintf(base[i].titulo, sizeof base[i].titulo, "Titulo %d", i);
    snprintf(base[i].tipo, sizeof base[i].tipo, "%s", alvo >= 0 && (alvo & 1) ? "series" : "movie");
    base[i].retomadoMs = 1000 + i;
  }
}
static void prepararRespostaBench(char *dst, size_t cap, int qtd) {
  size_t u = 0;
  int w = snprintf(dst + u, cap - u, "[");
  assert(w > 0 && (size_t)w < cap - u);
  u += (size_t)w;
  for (int k = 0; k < qtd; k++) {
    char id[24];
    int serie = k & 1;
    idAlvo(id, sizeof id, k);
    if (serie)
      w = snprintf(dst + u, cap - u,
        "%s{\"content_id\":\"%s\",\"content_type\":\"series\",\"season\":%d,\"episode\":%d,"
        "\"position_ms\":%d,\"duration_ms\":7200000,\"last_watched\":1766000000000}",
        k ? "," : "", id, 1 + k % 5, 1 + k % 12, 900000 + k * 1000);
    else
      w = snprintf(dst + u, cap - u,
        "%s{\"content_id\":\"%s\",\"content_type\":\"movie\",\"season\":null,\"episode\":null,"
        "\"position_ms\":%d,\"duration_ms\":7200000,\"last_watched\":1766000000000}",
        k ? "," : "", id, 900000 + k * 1000);
    assert(w > 0 && (size_t)w < cap - u);
    u += (size_t)w;
  }
  w = snprintf(dst + u, cap - u, "]");
  assert(w > 0 && (size_t)w < cap - u);
}

static void resetar(void) {
  dados_apagar("progresso.txt");
  prog_invalidar();
  syncprog_esquecer();
  chamadasRpc = 0;
}

static unsigned long long executar(CatItem *base, int n, int falhaMalloc,
                                   int *aceitos, int *casaram, double *ms) {
  unsigned long long h = 1469598103934665603ULL;
  double t0, t1;
  int puxados;
  resetar();
  cat_definir_tudo(base, n, NULL, 0);
  puxados = syncprog_puxar_sessao(1, 0);
  assert(puxados > 0);
  armarFalha(indiceBytes(cat_n()), falhaMalloc);
  t0 = agoraMs();
  *aceitos = syncprog_aplicar(casaram);
  t1 = agoraMs();
  desarmarFalha();
  if (ms) *ms = t1 - t0;
  h = misturar(h, (unsigned long long)puxados);
  h = misturar(h, (unsigned long long)*aceitos);
  h = misturar(h, (unsigned long long)*casaram);
  h = digestProgresso(h);
  h = digestCatalogo(h);
  cat_quadro();
  return h;
}

static int bench(void) {
  enum { QTD = 240, VOLTAS = 3 };
  int n = CAT_MAX;
  CatItem *base = calloc((size_t)n, sizeof *base);
  double medidas[VOLTAS];
  unsigned long long d0 = 0;
  size_t capResposta = (size_t)QTD * 320 + 16;
  assert(base);
  resposta = malloc(capResposta);
  assert(resposta);
  prepararBaseBench(base, n, QTD);
  prepararRespostaBench(resposta, capResposta, QTD);
  // O binario e inteiro da base OU inteiro da branch; o script compara os dois.
  for (int r = 0; r < VOLTAS; r++) {
    int aceitos = 0, casaram = 0;
    double ms = 0;
    unsigned long long d = executar(base, n, 0, &aceitos, &casaram, &ms);
    medidas[r] = ms;
    if (!r) d0 = d;
    else if (d != d0) {
      fprintf(stderr, "syncbatch bench: digest instavel %llx/%llx\n", d, d0);
      return 1;
    }
    if (aceitos != QTD || casaram != QTD) {
      fprintf(stderr, "syncbatch bench: aceitos/casaram %d/%d\n", aceitos, casaram);
      return 1;
    }
  }
  printf("digest=%016llx ms=%.2f\n", d0, mediana(medidas, VOLTAS));
  return 0;
}

// ---- fuzz deterministico ----------------------------------------------------
static unsigned rndState = 1;
static unsigned rnd(void) {
  rndState = rndState * 1664525u + 1013904223u;
  return rndState >> 8;
}
static void idAleatorio(char *dst, size_t tam, unsigned r) {
  int id = (int)(r % 19);
  switch ((r / 19) % 8) {
  case 0: snprintf(dst, tam, "tt%03d", id); break;
  case 1: snprintf(dst, tam, "tt%03d:%u:%u", id, 1 + r % 3, 1 + (r / 7) % 8); break;
  case 2: snprintf(dst, tam, "kitsu:%d", id); break;
  case 3: snprintf(dst, tam, "kitsu:%d:%u", id, 1 + (r / 5) % 8); break;
  case 4: snprintf(dst, tam, "kitsu:%d:%u:%u", id, 1 + r % 2, 1 + (r / 3) % 8); break;
  case 5: snprintf(dst, tam, "abc%d", id); break;
  case 6: snprintf(dst, tam, "abc%d:%u", id, 1 + r % 3); break;
  default: snprintf(dst, tam, "tmdb:t%d", id); break;
  }
}
static void prepararRespostaFuzz(char *dst, size_t cap, char ids[][64], int qtd, unsigned sal) {
  size_t u = 0;
  int w = snprintf(dst + u, cap - u, "[");
  assert(w > 0);
  u += (size_t)w;
  for (int k = 0; k < qtd; k++) {
    int serie = (rnd() & 3) != 0;
    unsigned pos = 90000 + (rnd() % 1800000);
    unsigned dur = pos + 120000 + (rnd() % 3600000);
    long long ms = 1766000000000LL + (long long)(rnd() % 1000000);
    if (serie)
      w = snprintf(dst + u, cap - u,
        "%s{\"content_id\":\"%s\",\"season\":%u,\"episode\":%u,"
        "\"position_ms\":%u,\"duration_ms\":%u,\"last_watched\":%lld}",
        k ? "," : "", ids[k], (sal + k) % 4, 1 + (sal + k) % 9, pos, dur, ms);
    else
      w = snprintf(dst + u, cap - u,
        "%s{\"content_id\":\"%s\",\"season\":null,\"episode\":null,"
        "\"position_ms\":%u,\"duration_ms\":%u,\"last_watched\":%lld}",
        k ? "," : "", ids[k], pos, dur, ms);
    assert(w > 0 && (size_t)w < cap - u);
    u += (size_t)w;
  }
  w = snprintf(dst + u, cap - u, "]");
  assert(w > 0 && (size_t)w < cap - u);
}
static unsigned long long fuzzCaso(int caso, int falhaMalloc) {
  enum { MAXN = 90, MAXQ = 28 };
  CatItem base[MAXN];
  char ids[MAXQ][64];
  char respostaLocal[MAXQ * 360 + 16];
  unsigned sal = rnd();
  int n = 1 + (int)(rnd() % MAXN);
  int qtd = 1 + (int)(rnd() % MAXQ);
  int aceitos = 0, casaram = 0;
  unsigned long long h;
  memset(base, 0, sizeof base);
  memset(ids, 0, sizeof ids);
  for (int i = 0; i < n; i++) {
    idAleatorio(base[i].imdb, sizeof base[i].imdb, rnd() + sal);
    snprintf(base[i].titulo, sizeof base[i].titulo, "Fuzz %d/%d", caso, i);
    switch (rnd() % 5) {
    case 0: snprintf(base[i].tipo, sizeof base[i].tipo, "series"); break;
    case 1: snprintf(base[i].tipo, sizeof base[i].tipo, "show"); break;
    case 2: snprintf(base[i].tipo, sizeof base[i].tipo, "movie"); break;
    case 3: snprintf(base[i].tipo, sizeof base[i].tipo, "anime"); break;
    default: base[i].tipo[0] = 0; break;
    }
    base[i].retomadoMs = 1000 + (long long)(rnd() % 1000);
  }
  for (int k = 0; k < qtd; k++) {
    // Metade tende a existir no catalogo; o resto mistura ids validos,
    // malformados e ausentes.
    if ((rnd() & 1) && n) snprintf(ids[k], sizeof ids[k], "%s", base[rnd() % n].imdb);
    else idAleatorio(ids[k], sizeof ids[k], rnd() + sal * 3u);
  }
  if (n >= 8 && caso % 4 == 0) {
    // Caso dirigido de ids nao transitivos, tipo colidido, prefixo de addon e
    // evento duplicado. A relacao base<->episodio nao e transitiva: tt100 casa
    // com os dois episodios, mas :1:1 e :2:1 nao casam entre si.
    snprintf(base[0].imdb, sizeof base[0].imdb, "tt100");
    snprintf(base[0].tipo, sizeof base[0].tipo, "movie");
    snprintf(base[1].imdb, sizeof base[1].imdb, "tt100:1:1");
    snprintf(base[1].tipo, sizeof base[1].tipo, "movie");
    snprintf(base[2].imdb, sizeof base[2].imdb, "tt100:2:1");
    snprintf(base[2].tipo, sizeof base[2].tipo, "series");
    snprintf(base[3].imdb, sizeof base[3].imdb, "tt100");
    snprintf(base[3].tipo, sizeof base[3].tipo, "series");
    snprintf(base[4].imdb, sizeof base[4].imdb, "abc");
    snprintf(base[4].tipo, sizeof base[4].tipo, "movie");
    snprintf(base[5].imdb, sizeof base[5].imdb, "abc:1");
    snprintf(base[5].tipo, sizeof base[5].tipo, "movie");
    snprintf(base[6].imdb, sizeof base[6].imdb, "kitsu:44");
    snprintf(base[6].tipo, sizeof base[6].tipo, "series");
    snprintf(base[7].imdb, sizeof base[7].imdb, "kitsu:44:3");
    snprintf(base[7].tipo, sizeof base[7].tipo, "series");
    if (qtd >= 8) {
      snprintf(ids[0], sizeof ids[0], "tt100");
      snprintf(ids[1], sizeof ids[1], "tt100:1:1");
      snprintf(ids[2], sizeof ids[2], "tt100:2:1");
      snprintf(ids[3], sizeof ids[3], "tt100");
      snprintf(ids[4], sizeof ids[4], "abc");
      snprintf(ids[5], sizeof ids[5], "abc:1");
      snprintf(ids[6], sizeof ids[6], "kitsu:44");
      snprintf(ids[7], sizeof ids[7], "kitsu:44:3");
    }
  }
  prepararRespostaFuzz(respostaLocal, sizeof respostaLocal, ids, qtd, sal);
  free(resposta);
  resposta = strdup(respostaLocal);
  assert(resposta);
  h = executar(base, n, falhaMalloc, &aceitos, &casaram, NULL);
  h = misturar(h, (unsigned long long)caso);
  return h;
}
static int fuzzComModo(const char *nome, int casos, int modoCiclico) {
  unsigned long long h = 1469598103934665603ULL;
  rndState = 220;
  for (int caso = 0; caso < casos; caso++) {
    int modo = modoCiclico ? 1 : 0;
    h = misturar(h, fuzzCaso(caso, modo));
  }
  printf("syncbatch %s digest=%016llx\n", nome, h);
#ifdef NV_TEST_MALLOC
  if (modoCiclico) fprintf(stderr, "syncbatch fallback injetadas=%d\n", falhasInjetadas);
#endif
  return 0;
}

int main(int argc, char **argv) {
  const char *modo = argc > 1 ? argv[1] : "bench";
  if (!strcmp(modo, "fuzz")) return fuzzComModo("fuzz", 120, 0);
  if (!strcmp(modo, "fallback")) return fuzzComModo("fallback", 36, 1);
  return bench();
}
