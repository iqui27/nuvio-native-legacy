// Benchmark host da reaplicacao de progresso no catalogo.
//
// O cenario reproduz o pior caminho quente das TVs: CAT_MAX itens publicados
// e PROG_MAX registros locais. Nao usa rede nem dados reais; os stubs abaixo
// sao os mesmos limites do cache/catalogo, entao a unica variavel medida e o
// custo de casar ids e espalhar o progresso entre copias.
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

static ProgRegistro regs[PROG_MAX];
static int regsAtivos = PROG_MAX;
int prog_ler(ProgRegistro *saida, int max) {
  int n = max < regsAtivos ? max : regsAtivos;
  memcpy(saida, regs, sizeof(ProgRegistro) * (size_t)n);
  return n;
}
int prog_gravar_local(const char *imdb, int t, int e, double p, double d, int tocou) {
  (void)imdb; (void)t; (void)e; (void)p; (void)d; (void)tocou; return 0;
}
int prog_gravar_local_video(const char *imdb, int t, int e, double p, double d, int tocou,
                            const char *videoId) {
  (void)videoId; return prog_gravar_local(imdb, t, e, p, d, tocou);
}

static double agoraMs(void) {
  struct timespec t;
  clock_gettime(CLOCK_MONOTONIC, &t);
  return t.tv_sec * 1e3 + t.tv_nsec / 1e6;
}

static unsigned long long misturar(unsigned long long h, unsigned long long v) {
  h ^= v + 0x9e3779b97f4a7c15ULL + (h << 6) + (h >> 2);
  return h;
}

static unsigned long long digestCatalogo(void) {
  unsigned long long h = 1469598103934665603ULL;
  for (int i = 0; i < cat_n(); i++) {
    const CatItem *c = cat_item(i);
    const unsigned char *p = (const unsigned char *)c->imdb;
    while (*p) h = (h ^ *p++) * 1099511628211ULL;
    h = misturar(h, (unsigned)c->progresso);
    h = misturar(h, (unsigned)c->restanteMin);
    h = misturar(h, (unsigned)c->restanteSeg);
    h = misturar(h, (unsigned)c->temporada);
    h = misturar(h, (unsigned)c->episodio);
    h = misturar(h, (unsigned)c->tvdbEp);
    h = misturar(h, (unsigned long long)c->retomadoMs);
    p = (const unsigned char *)c->nomeEpisodio;
    while (*p) h = (h ^ *p++) * 1099511628211ULL;
  }
  return h;
}

int main(int argc, char **argv) {
  int nit = argc > 1 ? atoi(argv[1]) : 2000;
  int voltas = argc > 2 ? atoi(argv[2]) : 6;
  unsigned long long digest0 = 0;
  CatItem *l;
  if (nit < 1 || voltas < 1) return 2;
  l = calloc((size_t)nit, sizeof *l);
  assert(l);
  for (int i = 0; i < nit; i++) {
    int obra = i / 2;   // duas copias da mesma obra, como CW + fileira
    snprintf(l[i].imdb, sizeof l[i].imdb, "tt%07d", obra);
    snprintf(l[i].titulo, sizeof l[i].titulo, "Titulo %d", obra);
    snprintf(l[i].tipo, sizeof l[i].tipo, "movie");
    // Algumas obras ja chegam do CW mais novas que o registro do disco. Isso
    // tambem mede o espalhamento entre copias e cobre retomadoMs no digest.
    if (!(i & 1) && obra >= 300 && obra < 420) {
      l[i].progresso = 50;
      l[i].restanteMin = 30;
      l[i].restanteSeg = 1800;
      l[i].retomadoMs = 2000000 + obra;
    }
  }
  // Um id simples fora do formato de addon fica no catalogo grande de
  // proposito: ele nao pode derrubar o indice dos demais (regressao apontada
  // na revisao), e o digest prova que a saida continua a mesma.
  if (nit > 601) snprintf(l[nit - 1].imdb, sizeof l[nit - 1].imdb, "abc");
  for (int i = 0; i < PROG_MAX; i++) {
    memset(&regs[i], 0, sizeof regs[i]);
    regs[i].perfil = 1;
    snprintf(regs[i].contentId, sizeof regs[i].contentId, "tt%07d", i);
    snprintf(regs[i].chave, sizeof regs[i].chave, "%s", regs[i].contentId);
    snprintf(regs[i].tipo, sizeof regs[i].tipo, "movie");
    regs[i].posSeg = 120.0 + i;
    regs[i].durSeg = 3600.0;
    regs[i].lastWatchedMs = 1000000 - i;
    regs[i].tocou = 1;
  }
  for (int r = 0; r < voltas; r++) {
    double t0 = agoraMs();
    unsigned long long digest;
    cat_definir_tudo(l, nit, NULL, 0);
    digest = digestCatalogo();
    if (!r) digest0 = digest;
    if (digest != digest0) {
      fprintf(stderr, "catprog_bench: digest mudou entre voltas: %llx != %llx\n",
              digest, digest0);
      return 1;
    }
    printf("catprog_bench volta=%d total=%.2f ms digest=%llx\n",
           r, agoraMs() - t0, digest);
    cat_quadro();
  }
  assert(cat_n() == nit);
  assert(cat_item(0)->progresso == 3 && cat_item(1)->progresso == 3);
  if (nit > 601) {
    assert(cat_item(600)->progresso == 50 && cat_item(601)->progresso == 50);
    assert(cat_item(600)->retomadoMs == 2000300 && cat_item(601)->retomadoMs == 2000300);
  }
  if ((nit - 1) / 2 >= PROG_MAX) assert(cat_item(nit - 1)->progresso == 0);

  // Ids simples fora do formato "<prefixo>:<id>" caem no percurso linear de
  // compatibilidade. Estes dois casos preservam o casamento historico de
  // idbase_mesmo nos dois sentidos (item simples/registro com sufixo e item
  // com sufixo/registro simples).
  {
    CatItem edge;
    memset(&edge, 0, sizeof edge);
    memset(regs, 0, sizeof regs);
    regsAtivos = 1;
    regs[0].perfil = 1;
    snprintf(regs[0].tipo, sizeof regs[0].tipo, "movie");
    regs[0].posSeg = 1800.0;
    regs[0].durSeg = 3600.0;
    regs[0].lastWatchedMs = 1000000;
    regs[0].tocou = 1;

    snprintf(edge.imdb, sizeof edge.imdb, "abc");
    snprintf(edge.titulo, sizeof edge.titulo, "Edge");
    snprintf(edge.tipo, sizeof edge.tipo, "movie");
    snprintf(regs[0].contentId, sizeof regs[0].contentId, "abc:1");
    snprintf(regs[0].chave, sizeof regs[0].chave, "%s", regs[0].contentId);
    cat_definir_tudo(&edge, 1, NULL, 0);
    assert(cat_n() == 1 && cat_item(0)->progresso == 50);
    cat_quadro();

    memset(&edge, 0, sizeof edge);
    snprintf(edge.imdb, sizeof edge.imdb, "abc:123");
    snprintf(edge.titulo, sizeof edge.titulo, "Edge");
    snprintf(edge.tipo, sizeof edge.tipo, "movie");
    snprintf(regs[0].contentId, sizeof regs[0].contentId, "abc");
    snprintf(regs[0].chave, sizeof regs[0].chave, "%s", regs[0].contentId);
    cat_definir_tudo(&edge, 1, NULL, 0);
    assert(cat_n() == 1 && cat_item(0)->progresso == 50);
    cat_quadro();
    regsAtivos = PROG_MAX;
  }
  printf("catprog_bench: PASS itens=%d registros=%d digest=%llx\n",
         nit, PROG_MAX, digest0);
  free(l);
  return 0;
}
