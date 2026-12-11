// Unit test: changing, removing, or falling back MDBList API keys clears the
// MDBList library tab cache, advances its generation, and discards late
// responses from prior generations. Purely in-memory with fictional items and
// simulated generations; network calls abort immediately.
#define rede_baixar_st_retry fail_rede_baixar_st_retry
#include "../src/listas.c"
#undef rede_baixar_st_retry
#include "stub_perfisessao.h"
#include <assert.h>
#include <stdatomic.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

char *fail_rede_baixar_st_retry(const char *url, int segundos,
                                const char *const *cab, int *st, int *ra) {
  (void)url; (void)segundos; (void)cab; (void)st; (void)ra;
  assert(0 && "network prohibited in in-memory unit test");
  return NULL;
}

// ---- minimal stubs for symbols referenced by extras.c and listas.c
int perfis_ativo(void) { return 1; }
char *dados_ler(const char *nome) { (void)nome; return NULL; }
int dados_gravar(const char *nome, const char *conteudo) {
  (void)nome; (void)conteudo; return 1;
}
int dados_apagar(const char *nome) { (void)nome; return 0; }
int col_extra_definir(const ColFolder *v, int n) { (void)v; (void)n; return 0; }
const char *recomenda_identidade_trakt(void) { return ""; }
int fil_estado_chave(const char *c) { (void)c; return -1; }
void fil_registrar(const char *c, const char *t, const char *b, const char *g, int a) {
  (void)c; (void)t; (void)b; (void)g; (void)a;
}
void fil_gravar_registro(void) {}
int fil_n(void) { return 0; }
const char *fil_chave(int i) { (void)i; return ""; }
int fil_estado(int i) { (void)i; return -1; }
int fil_adicionar(int i, int *s) { (void)i; if (s) *s = 0; return 0; }
int fil_remover(int i) { (void)i; return 0; }
int col_n(void) { return 0; }
const ColFolder *col_folder(int i) { (void)i; return NULL; }
void col_chave_grupo(const char *g, char *d, unsigned n) { (void)g; if (d && n) d[0] = 0; }
void desc_repetir_silencioso(void) {}
const char *nuvem_trakt_cliente(void) { return ""; }
int trakt_cabecalhos(const char **c, char *a, size_t na, char *k, size_t nk) {
  (void)c; if (a && na) a[0] = 0; if (k && nk) k[0] = 0; return 0;
}
int trakt_cabecalhos_publicos(const char **c, char *k, size_t nk) {
  (void)c; if (k && nk) k[0] = 0; return 0;
}
char *rede_baixar_com(const char *u, int s, const char *const *c) {
  (void)u; (void)s; (void)c; return NULL;
}
char *rede_baixar(const char *u, int s) { (void)u; (void)s; return NULL; }
char *rede_baixar_st(const char *u, int s, const char *const *c, int *st) {
  (void)u; (void)s; (void)c; if (st) *st = 0; return NULL;
}
char *rede_postar(const char *u, int s, const char *const *c, const char *b) {
  (void)u; (void)s; (void)c; (void)b; return NULL;
}
const char *rede_url_log(const char *u, char *d, unsigned t) {
  (void)u;
  if (d && t) d[0] = 0;
  return d;
}
int caca_n_trilhas(void) { return 0; }
int caca_trilha(int i, CacaTrilha *t) { (void)i; (void)t; return 0; }
int servidores_pagina(const char *k, int in, int lim, CatItem *o, int m, int *t, int *r) {
  (void)k; (void)in; (void)lim; (void)o; (void)m; if (t) *t = 0; if (r) *r = 0; return 0;
}
void desc_vertudo_fonte(const ColSource *s) { (void)s; }
void desc_vertudo_filtro(const char *b, const char *t, const char *i, const char *g) {
  (void)b; (void)t; (void)i; (void)g;
}
const char *addons_base_por_id(const char *id) { (void)id; return ""; }
const char *simklauth_token(void) { return ""; }
char *simkl_lista_corpo(const char *t, const char *e) { (void)t; (void)e; return NULL; }
const char *simkl_item_poster(const char *p, int m) { (void)p; (void)m; return ""; }
int music_buscar(const char *q) { (void)q; return 0; }
int musica_ativa(void) { return 0; }
int mus_listar(MusSalva *out, int max) { (void)out; (void)max; return 0; }
uint64_t rede_grupo_avancar(RedeGrupo *g) { (void)g; return 0; }
void caca_abrir_trilha(int tipo, long alvo) { (void)tipo; (void)alvo; }
int caca_n_filmes(int s) { (void)s; return 0; }
int caca_filme(int s, int i, CacaFilme *f) { (void)s; (void)i; (void)f; return 0; }
int caca_info(int s, CacaInfo *c) { (void)s; (void)c; return 0; }
int desc_vertudo_n_bruto(void) { return 0; }
int desc_vertudo_item_bruto(int i, CatItem *o) { (void)i; (void)o; return 0; }
int desc_vertudo_carregando(void) { return 0; }
int desc_vertudo_erro(void) { return 0; }
int desc_vertudo_extra(int r, DescItemLista *o) { (void)r; (void)o; return 0; }
void desc_vertudo_mais(void) {}
void desc_simkl_definir_itens(const CatItem *v, int n) { (void)v; (void)n; }
const char *i18n(const char *s) { return s; }

// stubs required by extras.c
int ajustes_mdblist_ligado(void) { return 1; }
int ajustes_mdblist_fonte(int f) { (void)f; return 1; }
int ajustes_nota_titulo(int f) { (void)f; return 1; }
int ajustes_tmdb_ficha(void) { return 0; }
int ajustes_tmdb_datas(void) { return 0; }
int ajustes_tmdb_trailers(void) { return 0; }
int ajustes_tmdb_mais(void) { return 0; }
int ajustes_tmdb_col(void) { return 0; }
int ajustes_tmdb_prod(void) { return 0; }
int ajustes_tmdb_eps(void) { return 0; }
int ajustes_tmdb_redes(void) { return 0; }
int ajustes_idioma(void) { return 0; }
int trakt_ativo(void) { return 0; }
unsigned long long trakt_credencial_geracao(void) { return 0; }
unsigned long long cat_historico_geracao(void) { return 0; }
int trakt_historico_aplicar(const char *i, const char *t, int v,
                            unsigned long long g, unsigned long long c) {
  (void)i; (void)t; (void)v; (void)g; (void)c; return 0;
}
void cat_historico_definir_id(const char *i, const char *t, int v) {
  (void)i; (void)t; (void)v;
}
void cat_marcar_pos_creditos(const char *i, int v) { (void)i; (void)v; }
int contalib_vistos_do_titulo(const char *i, int *d) { (void)i; if (d) *d = 0; return 0; }
const char *desc_chave_tmdb(void) { return ""; }
const char *desc_tmdb_idioma(void) { return "en"; }
const char *ajustes_trailer_audio(void) { return ""; }
int desc_tmdb_pos_creditos(const char *j) { (void)j; return 0; }
void imdbnota_publicar(const char *i, int r) { (void)i; (void)r; }
void imdbnota_alias_tmdb(const char *i, long t, int s) { (void)i; (void)t; (void)s; }
void intro_registrar_tmdb(const char *i, long t, const char *j) { (void)i; (void)t; (void)j; }
void agenda_registrar(const char *i, const char *t, const char *p,
                      const char *s, int te, int e, const char *n,
                      const char *dp, const char *du) {
  (void)i; (void)t; (void)p; (void)s; (void)te; (void)e; (void)n; (void)dp; (void)du;
}
void stream_fit_duracao(const char *a, double s, StreamfitDuracao o) {
  (void)a; (void)s; (void)o;
}
void marco(const char *m) { (void)m; }
int vistoep_fonte(const char *i, int t, int e, int v, long long q, VistoFonte *c) {
  (void)i; (void)t; (void)e; (void)v; (void)q; (void)c; return 0;
}
int vistoep_fonte_se_sessao(const char *i, int t, int e, int v, long long q,
                            VistoFonte *c, uint64_t sessao) {
  (void)sessao; return vistoep_fonte(i, t, e, v, q, c);
}
void vistoep_fonte_log(const char *i, const char *f, const VistoFonte *c) {
  (void)i; (void)f; (void)c;
}
int vistoep_estado(const char *i, int t, int e) { (void)i; (void)t; (void)e; return -1; }
int vistoep_total(const char *i) { (void)i; return 0; }
int vistoep_contar(const char *i) { (void)i; return 0; }
unsigned vistoep_revisao(void) { return 0; }
int vistoep_primeiro_nao_visto(const char *i, int *t, int *e) {
  (void)i; (void)t; (void)e; return 0;
}
int vistoep_conhecido(const char *i) { (void)i; return 0; }
int vistoep_ajustar_vistos(int b, int cb, int ca, int ex) {
  (void)cb; (void)ca; (void)ex; return b;
}
const char *ling_audio_preferencia(void) { return "en"; }
const char *comentordem_lingua(void) { return "en"; }
const char *posterprov_url(const char *id, const char *t, long tm) {
  (void)id; (void)t; (void)tm; return NULL;
}
unsigned desc_tmdb_sessao_atual(void) { return 0; }
const char *idiomacod_nome(const char *c) { return c ? c : ""; }
int idiomas_codigo_valido(const char *c) { (void)c; return 0; }

// ---- fictional test helpers
static LstLista mkFictMdb(const char *colId, const char *title) {
  LstLista l = {0};
  l.fonte = LST_MDB;
  l.itens = -1;
  l.curtidas = -1;
  snprintf(l.colId, sizeof l.colId, "%s", colId);
  snprintf(l.titulo, sizeof l.titulo, "%s", title);
  snprintf(l.midia, sizeof l.midia, "MOVIE");
  return l;
}

static void populateFictMdbTab(const LstLista *items, int count) {
  pthread_mutex_lock(&trava);
  fonteAtual = LST_TAB_MDB;
  unsigned g = ++tabs[LST_TAB_MDB].geracao;
  tabs[LST_TAB_MDB].fioVivo++;
  pthread_mutex_unlock(&trava);
  assert(publicarMdbTab(g, 0, items, count, 1, 0, 200) == 1);
  assert(tabs[LST_TAB_MDB].fioVivo == 0);
}

static unsigned readTabGenLocked(int tabIdx) {
  unsigned g;
  pthread_mutex_lock(&trava);
  g = tabs[tabIdx].geracao;
  pthread_mutex_unlock(&trava);
  return g;
}

typedef struct {
  _Atomic int *stop;
  LstLista mdbA;
  LstLista mdbB;
  LstLista mdbPool[2];
  LstLista traktEntry;
} TsanStressCtx;

static void *tsanPreviewWorker(void *arg) {
  TsanStressCtx *ctx = arg;
  CatItem one[1];
  CatItem two[2];
  memset(one, 0, sizeof one);
  memset(two, 0, sizeof two);
  snprintf(one[0].imdb, sizeof one[0].imdb, "tt0003001");
  snprintf(one[0].titulo, sizeof one[0].titulo, "Fict Worker Title");
  snprintf(one[0].poster, sizeof one[0].poster, "https://poster.invalid/w1.jpg");
  two[0] = one[0];
  snprintf(two[1].imdb, sizeof two[1].imdb, "tt0003002");
  snprintf(two[1].titulo, sizeof two[1].titulo, "Fict Worker Title B");
  snprintf(two[1].poster, sizeof two[1].poster, "https://poster.invalid/w2.jpg");

  for (int i = 0; i < 4000 && !atomic_load(ctx->stop); i++) {
    LstPrevia pv;
    const CatItem *src = (i & 1) ? two : one;
    int cnt = (i & 1) ? 2 : 1;
    lst_previa_registrar(&ctx->mdbA, src, cnt);
    lst_previa_resumo(&ctx->mdbA, (i & 1) ? "Fict note odd" : "Fict note even", i % 5);
    if (lst_previa(&ctx->mdbA, &pv)) {
      assert(pv.n >= 1 && pv.n <= 2);
      assert(pv.poster[0][0] != '\0');
      for (int k = pv.n; k < 4; k++) assert(pv.poster[k][0] == '\0');
      assert(!strcmp(pv.titulo, "Fict Worker Title"));
    }
    lst_previa_registrar(&ctx->mdbB, one, 1);
    (void)lst_lista(0);
    (void)lst_aviso();
  }
  return NULL;
}

static void *tsanInvalidatorWorker(void *arg) {
  TsanStressCtx *ctx = arg;
  for (int i = 0; i < 4000 && !atomic_load(ctx->stop); i++) {
    switch (i % 5) {
      case 0: extras_definir_chave("fict-tsan-a"); break;
      case 1: extras_definir_chave("fict-tsan-b"); break;
      case 2: extras_definir_chave(""); break;
      case 3: extras_abrir_sessao(); break;
      case 4: lst_invalidar_mdblist(); break;
    }
  }
  return NULL;
}

static void *tsanPublisherReaderWorker(void *arg) {
  TsanStressCtx *ctx = arg;
  for (int i = 0; i < 4000 && !atomic_load(ctx->stop); i++) {
    pthread_mutex_lock(&trava);
    unsigned g = ++tabs[LST_TAB_MDB].geracao;
    tabs[LST_TAB_MDB].fioVivo++;
    pthread_mutex_unlock(&trava);
    (void)publicarMdbTab(g, 0, ctx->mdbPool, 2, 1, 0, 200);
    (void)lst_n();
    (void)lst_carregando();
    const char *av = lst_aviso();
    assert(av != NULL);
    assert(strlen(av) < 160);
    const LstLista *p0 = lst_lista(0);
    if (p0) {
      char snapId[sizeof p0->colId];
      snprintf(snapId, sizeof snapId, "%s", p0->colId);
      const LstLista *p1 = lst_lista(1);
      (void)p1;
      assert(!strcmp(p0->colId, snapId));
      assert(p0->fonte == LST_MDB);
    }
  }
  return NULL;
}

static void *tsanTraktObserverWorker(void *arg) {
  TsanStressCtx *ctx = arg;
  for (int i = 0; i < 4000 && !atomic_load(ctx->stop); i++) {
    LstPrevia pvTrakt;
    assert(lst_previa(&ctx->traktEntry, &pvTrakt));
    assert(pvTrakt.n == 1 && pvTrakt.vistos == 2);
    assert(!strcmp(pvTrakt.titulo, "Fictional Movie"));
    assert(!strcmp(pvTrakt.nota, "Trakt curator"));
    assert(!strcmp(pvTrakt.poster[0], "https://poster.invalid/1.jpg"));
    for (int k = 1; k < 4; k++) assert(pvTrakt.poster[k][0] == '\0');

    LstPrevia pvMdb;
    if (lst_previa(&ctx->mdbA, &pvMdb)) {
      assert(pvMdb.n >= 1 && pvMdb.n <= 2);
      assert(pvMdb.poster[0][0] != '\0');
      for (int k = pvMdb.n; k < 4; k++) assert(pvMdb.poster[k][0] == '\0');
    }
  }
  return NULL;
}

static void *tsanFullClearWorker(void *arg) {
  TsanStressCtx *ctx = arg;
  for (int i = 0; i < 2000 && !atomic_load(ctx->stop); i++) {
    lst_previa_limpar();
  }
  return NULL;
}

static void *tsanClearPreviewWorker(void *arg) {
  TsanStressCtx *ctx = arg;
  CatItem items[2];
  memset(items, 0, sizeof items);
  snprintf(items[0].imdb, sizeof items[0].imdb, "tt0004001");
  snprintf(items[0].titulo, sizeof items[0].titulo, "Fict PhaseB");
  snprintf(items[0].poster, sizeof items[0].poster, "https://poster.invalid/b1.jpg");
  snprintf(items[1].imdb, sizeof items[1].imdb, "tt0004002");
  snprintf(items[1].titulo, sizeof items[1].titulo, "Fict PhaseB Two");
  snprintf(items[1].poster, sizeof items[1].poster, "https://poster.invalid/b2.jpg");

  for (int i = 0; i < 2000 && !atomic_load(ctx->stop); i++) {
    LstPrevia pv;
    lst_previa_registrar(&ctx->mdbA, items, (i & 1) ? 2 : 1);
    lst_previa_resumo(&ctx->mdbA, "PhaseB note", i % 3);
    if (lst_previa(&ctx->mdbA, &pv)) {
      assert(pv.n >= 1 && pv.n <= 2);
      for (int k = pv.n; k < 4; k++) assert(pv.poster[k][0] == '\0');
    }
    lst_previa_registrar(&ctx->traktEntry, items, 1);
    lst_previa_resumo(&ctx->traktEntry, "Trakt phaseB", 1);
    if (lst_previa(&ctx->traktEntry, &pv)) {
      assert(pv.n == 1 && !pv.poster[1][0]);
    }
  }
  return NULL;
}

static void *tsanClearInvalidatorWorker(void *arg) {
  TsanStressCtx *ctx = arg;
  for (int i = 0; i < 2000 && !atomic_load(ctx->stop); i++) {
    lst_invalidar_mdblist();
  }
  return NULL;
}

int main(void) {
  LstLista fict[2] = {
    mkFictMdb("1001", "Fictional A"),
    mkFictMdb("1002", "Fictional B")
  };
  CatItem prevItems[1];
  memset(prevItems, 0, sizeof prevItems);
  snprintf(prevItems[0].imdb, sizeof prevItems[0].imdb, "tt0001001");
  snprintf(prevItems[0].titulo, sizeof prevItems[0].titulo, "Fictional Movie");
  snprintf(prevItems[0].poster, sizeof prevItems[0].poster, "https://poster.invalid/1.jpg");

  // 1. Key change clears MDBList tab cache, preview, and bumps generation (same key is no-op)
  extras_definir_chave("fict-key-alpha");
  assert(extras_mdblist_tem_chave());
  populateFictMdbTab(fict, 2);
  lst_previa_registrar(&fict[0], prevItems, 1);
  lst_previa_resumo(&fict[0], "Fict curator", 1);
  assert(lst_n() == 2);
  unsigned ger1 = tabs[LST_TAB_MDB].geracao;
  LstPrevia pv = {0};
  assert(lst_previa(&fict[0], &pv) && pv.vistos == 1);

  extras_definir_chave("fict-key-alpha");
  assert(tabs[LST_TAB_MDB].geracao == ger1);
  assert(lst_n() == 2);
  assert(lst_previa(&fict[0], &pv) && pv.vistos == 1);

  extras_definir_chave("fict-key-beta");
  assert(tabs[LST_TAB_MDB].geracao == ger1 + 1);
  assert(lst_n() == 0);
  assert(lst_lista(0) == NULL);
  assert(!tabs[LST_TAB_MDB].v[0].colId[0] && !tabs[LST_TAB_MDB].v[0].titulo[0]);
  assert(!lst_aviso()[0] && lst_carregando() == 0);
  memset(&pv, 0, sizeof pv);
  assert(!lst_previa(&fict[0], &pv) && pv.vistos == -1 && !pv.titulo[0]);

  // 2. Removing effective key (empty account key, no package key) invalidates and bumps generation
  LstLista fict3 = mkFictMdb("1003", "Fictional C");
  populateFictMdbTab(&fict3, 1);
  assert(lst_n() == 1);
  unsigned ger2 = tabs[LST_TAB_MDB].geracao;

  extras_definir_chave("");
  assert(!extras_mdblist_tem_chave());
  assert(tabs[LST_TAB_MDB].geracao == ger2 + 1);
  assert(lst_n() == 0 && lst_lista(0) == NULL);
  assert(!tabs[LST_TAB_MDB].v[0].titulo[0]);

  extras_definir_chave("");
  assert(tabs[LST_TAB_MDB].geracao == ger2 + 1);

  lst_pedir(LST_MDB);
  assert(lst_n() == 0 && lst_carregando() == 0);
  assert(!strcmp(lst_aviso(), "Este pacote não tem a chave do MDBList"));

  // 3. Simulated in-flight requests from older generations are discarded cleanly
  extras_definir_chave("fict-key-alpha");
  fonteAtual = LST_TAB_MDB;
  pthread_mutex_lock(&trava);
  unsigned gerA = ++tabs[LST_TAB_MDB].geracao;
  tabs[LST_TAB_MDB].fioVivo = 1;
  pthread_mutex_unlock(&trava);

  // Mid-flight key change increments generation and clears fioVivo
  extras_definir_chave("fict-key-beta");
  assert(tabs[LST_TAB_MDB].geracao == gerA + 1);
  assert(tabs[LST_TAB_MDB].fioVivo == 0);

  // Start newer generation gerB
  pthread_mutex_lock(&trava);
  unsigned gerB = ++tabs[LST_TAB_MDB].geracao;
  tabs[LST_TAB_MDB].fioVivo = 1;
  pthread_mutex_unlock(&trava);

  // Late response & late error from gerA must be discarded and must not decrement gerB's fioVivo
  LstLista staleItem = mkFictMdb("1999", "Late Stale");
  assert(publicarMdbTab(gerA, 0, &staleItem, 1, 1, 0, 200) == 0);
  assert(publicarMdbTab(gerA, 0, NULL, 0, 0, 0, 401) == 0);
  assert(lst_n() == 0 && !lst_aviso()[0] && tabs[LST_TAB_MDB].fioVivo == 1);

  // Current generation gerB succeeds
  LstLista curItem = mkFictMdb("2001", "Current Gen");
  assert(publicarMdbTab(gerB, 0, &curItem, 1, 1, 0, 200) == 1);
  assert(lst_n() == 1 && lst_lista(0) && !strcmp(lst_lista(0)->colId, "2001"));
  assert(tabs[LST_TAB_MDB].fioVivo == 0);

  // Mid-flight key removal discards subsequent late result
  pthread_mutex_lock(&trava);
  unsigned gerC = ++tabs[LST_TAB_MDB].geracao;
  tabs[LST_TAB_MDB].fioVivo = 1;
  pthread_mutex_unlock(&trava);
  extras_definir_chave("");
  assert(tabs[LST_TAB_MDB].geracao == gerC + 1 && tabs[LST_TAB_MDB].fioVivo == 0);
  assert(publicarMdbTab(gerC, 0, &staleItem, 1, 1, 0, 200) == 0);
  assert(publicarMdbTab(gerC, 0, NULL, 0, 1, 1, 401) == 0);
  assert(lst_n() == 0 && !lst_aviso()[0] && tabs[LST_TAB_MDB].fioVivo == 0);

  // Stale queued task with old generation never hits the network in fioListas
  ListaTarefa *staleTask = calloc(1, sizeof *staleTask);
  assert(staleTask);
  staleTask->qual = PED_MDB_MINHAS;
  staleTask->tab = LST_TAB_MDB;
  staleTask->geracao = gerC;
  snprintf(staleTask->chave, sizeof staleTask->chave, "fict-old");
  fioListas(staleTask);
  assert(lst_n() == 0 && !lst_aviso()[0] && tabs[LST_TAB_MDB].fioVivo == 0);

  // 4. Package key fallback + session reopen
  char pkgDir[] = "/tmp/nv-mdb-pkg-XXXXXX";
  assert(mkdtemp(pkgDir) != NULL);
  char keyPath[512];
  snprintf(keyPath, sizeof keyPath, "%s/mdblist.txt", pkgDir);
  FILE *kf = fopen(keyPath, "w");
  assert(kf);
  fputs("fict-pkg-key\n", kf);
  fclose(kf);

  unsigned beforePkg = tabs[LST_TAB_MDB].geracao;
  extras_carregar(pkgDir);
  unlink(keyPath);
  rmdir(pkgDir);
  assert(extras_mdblist_tem_chave());
  assert(tabs[LST_TAB_MDB].geracao == beforePkg + 1);

  populateFictMdbTab(&curItem, 1);
  unsigned gerPkg = tabs[LST_TAB_MDB].geracao;
  extras_definir_chave(""); // reverts to package key == still fict-pkg-key: no-op
  assert(tabs[LST_TAB_MDB].geracao == gerPkg);
  assert(lst_n() == 1);

  extras_definir_chave("fict-acct-key");
  assert(tabs[LST_TAB_MDB].geracao == gerPkg + 1);
  assert(lst_n() == 0);

  populateFictMdbTab(&curItem, 1);
  unsigned gerAcct = tabs[LST_TAB_MDB].geracao;
  extras_definir_chave(""); // falls back from fict-acct-key to fict-pkg-key -> invalidates
  assert(extras_mdblist_tem_chave());
  assert(tabs[LST_TAB_MDB].geracao == gerAcct + 1);
  assert(lst_n() == 0);

  extras_definir_chave("fict-acct-key");
  populateFictMdbTab(&curItem, 1);
  unsigned gerSess = tabs[LST_TAB_MDB].geracao;
  extras_abrir_sessao(); // resets effective key back to fict-pkg-key -> invalidates MDB tab
  fonteAtual = LST_TAB_MDB;
  assert(tabs[LST_TAB_MDB].geracao == gerSess + 1);
  assert(lst_n() == 0 && !lst_aviso()[0]);

  // 5. Isolation: Trakt tab and Trakt preview remain untouched by MDBList invalidation
  fonteAtual = LST_TAB_TRAKT;
  const char *traktJson = "[{\"name\":\"Fictional Trakt\",\"ids\":{\"trakt\":42}}]";
  assert(lst_ler_trakt(traktJson, 0) == 1);
  LstLista traktEntry = *lst_lista(0);
  lst_previa_registrar(&traktEntry, prevItems, 1);
  lst_previa_resumo(&traktEntry, "Trakt curator", 2);
  unsigned traktGer = tabs[LST_TAB_TRAKT].geracao;
  unsigned mdbGer5 = tabs[LST_TAB_MDB].geracao;

  extras_definir_chave("fict-another-key");
  assert(tabs[LST_TAB_MDB].geracao == mdbGer5 + 1);
  fonteAtual = LST_TAB_TRAKT;
  assert(lst_n() == 1 && !strcmp(lst_lista(0)->titulo, "Fictional Trakt"));
  assert(tabs[LST_TAB_TRAKT].geracao == traktGer);
  assert(lst_previa(&traktEntry, &pv) && pv.vistos == 2);

  // 5b. Slot reuse cleanliness, zero-poster overwrite, and monotonic lst_esquecer() generation
  CatItem threeItems[3];
  memset(threeItems, 0, sizeof threeItems);
  snprintf(threeItems[0].titulo, sizeof threeItems[0].titulo, "Fict Three");
  snprintf(threeItems[0].poster, sizeof threeItems[0].poster, "https://poster.invalid/3a.jpg");
  snprintf(threeItems[1].poster, sizeof threeItems[1].poster, "https://poster.invalid/3b.jpg");
  snprintf(threeItems[2].poster, sizeof threeItems[2].poster, "https://poster.invalid/3c.jpg");
  lst_previa_registrar(&fict[0], threeItems, 3);
  memset(&pv, 0, sizeof pv);
  assert(lst_previa(&fict[0], &pv) && pv.n == 3 && pv.poster[2][0] != '\0');

  lst_previa_registrar(&fict[0], prevItems, 1);
  memset(&pv, 0, sizeof pv);
  assert(lst_previa(&fict[0], &pv) && pv.n == 1 &&
         pv.poster[0][0] != '\0' && pv.poster[1][0] == '\0' && pv.poster[2][0] == '\0');

  CatItem emptyPoster = {0};
  snprintf(emptyPoster.titulo, sizeof emptyPoster.titulo, "Fict No Poster");
  lst_previa_registrar(&fict[0], &emptyPoster, 1);
  memset(&pv, 0, sizeof pv);
  assert(!lst_previa(&fict[0], &pv) && pv.n == 0);
  assert(lst_previa(&traktEntry, &pv) && pv.n == 1 && pv.vistos == 2);

  unsigned gerBeforeForget = readTabGenLocked(LST_TAB_MDB);
  lst_esquecer();
  assert(readTabGenLocked(LST_TAB_MDB) == gerBeforeForget + 1);
  assert(!lst_previa(&traktEntry, &pv));

  // 6. Multi-threaded TSan stress on previas[] cache, MDBList invalidation,
  //    Trakt preservation, and per-thread lst_lista()/lst_aviso() buffers.
  pthread_mutex_lock(&trava);
  fonteAtual = LST_TAB_TRAKT;
  pthread_mutex_unlock(&trava);
  assert(lst_ler_trakt(traktJson, 0) == 1);
  lst_previa_registrar(&traktEntry, prevItems, 1);
  lst_previa_resumo(&traktEntry, "Trakt curator", 2);
  pthread_mutex_lock(&trava);
  fonteAtual = LST_TAB_MDB;
  pthread_mutex_unlock(&trava);

  _Atomic int stopFlag = 0;
  TsanStressCtx ctx = {
    .stop = &stopFlag,
    .mdbA = fict[0],
    .mdbB = fict[1],
    .mdbPool = { fict[0], fict[1] },
    .traktEntry = traktEntry
  };
  unsigned mdbGerBeforeStress = readTabGenLocked(LST_TAB_MDB);
  unsigned traktGerBeforeStress = readTabGenLocked(LST_TAB_TRAKT);

  pthread_t tPrev, tInv, tPub, tObs;
  assert(pthread_create(&tPrev, NULL, tsanPreviewWorker, &ctx) == 0);
  assert(pthread_create(&tInv, NULL, tsanInvalidatorWorker, &ctx) == 0);
  assert(pthread_create(&tPub, NULL, tsanPublisherReaderWorker, &ctx) == 0);
  assert(pthread_create(&tObs, NULL, tsanTraktObserverWorker, &ctx) == 0);
  pthread_join(tPrev, NULL);
  pthread_join(tInv, NULL);
  pthread_join(tPub, NULL);
  pthread_join(tObs, NULL);

  assert(readTabGenLocked(LST_TAB_MDB) > mdbGerBeforeStress);
  assert(readTabGenLocked(LST_TAB_TRAKT) == traktGerBeforeStress);
  pthread_mutex_lock(&trava);
  fonteAtual = LST_TAB_TRAKT;
  pthread_mutex_unlock(&trava);
  assert(lst_n() == 1 && lst_lista(0) && !strcmp(lst_lista(0)->titulo, "Fictional Trakt"));
  assert(lst_previa(&traktEntry, &pv) && pv.n == 1 && pv.vistos == 2 &&
         !strcmp(pv.nota, "Trakt curator"));

  // Phase 6B: full clear (lst_previa_limpar) racing with preview ops & lst_invalidar_mdblist
  pthread_t tClrA, tClrB, tClrC;
  assert(pthread_create(&tClrA, NULL, tsanClearPreviewWorker, &ctx) == 0);
  assert(pthread_create(&tClrB, NULL, tsanClearInvalidatorWorker, &ctx) == 0);
  assert(pthread_create(&tClrC, NULL, tsanFullClearWorker, &ctx) == 0);
  pthread_join(tClrA, NULL);
  pthread_join(tClrB, NULL);
  pthread_join(tClrC, NULL);

  lst_esquecer();
  puts("mdblist_tab_invalidation: PASS (key change, removal, fallback, session reset, late gen discard, trakt isolation, previas tsan stress)");
  return 0;
}
