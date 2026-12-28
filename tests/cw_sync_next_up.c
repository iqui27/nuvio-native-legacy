// CONTINUE WATCHING: "S1E7 UP NEXT" WITH S1E7 ALREADY WATCHED.
//
// S1E6 and S1E7 were finished on another device, and Simkl already had S1E8 as
// the Next Up. The account sync wrote its rows on the card one after the other
// with no rule: S1E8 at 0% -> S1E7 at 100% -> S1E6 at 100%, which draws as S1E7.
// The other half, the late details that kept that card, is in detalheanime.c.
//
// Every case runs with the sync (S) and the row rebuild (B) in both orders.
//
//   bash tests/cw_sync_next_up.sh
#include "../src/catalogo.h"
#include "../src/progresso.h"
#include "../src/proximo.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int ajustes_cw_concluido(void) { return 90; }
int ajustes_idioma_ingles(void) { return 1; }
int ajustes_idioma(void) { return 0; }
const char *i18n(const char *s) { return s; }
const char *idioma_mes_data(int m, const char *s) { (void)m; return s; }
const char *dados_dir(void) { return ""; }
const char *sessao_usuario(void) { return ""; }
int perfis_ativo(void) { return 1; }
int ajustes_fonte_biblioteca(void) { return 0; }
const char *desc_genero_pt(const char *s) { return s; }

static int failures;
#define CHECK(c) do { if (!(c)) { failures++; printf("FAIL line %d: %s\n", __LINE__, #c); } } while (0)

static int failNextCatalogoMalloc, failedCatalogoMalloc;
void *nvTestMalloc(size_t size) {
  if (failNextCatalogoMalloc) {
    failNextCatalogoMalloc = 0;
    failedCatalogoMalloc = 1;
    return NULL;
  }
  return malloc(size);
}

// The disk, newest record first, as progresso.c returns it.
static ProgRegistro disk[8];
static int nDisk;
static int newest(const void *a, const void *b) {
  long long x = ((const ProgRegistro *)a)->lastWatchedMs, y = ((const ProgRegistro *)b)->lastWatchedMs;
  return x < y ? 1 : x > y ? -1 : 0;
}
int prog_ler(ProgRegistro *v, int max) {
  if (nDisk > max) return 0;
  memcpy(v, disk, sizeof *v * (size_t)nDisk);
  qsort(v, (size_t)nDisk, sizeof *v, newest);
  return nDisk;
}
int prog_gravar_local(const char *id, int t, int e, double p, double d, int tocou) {
  (void)id; (void)t; (void)e; (void)p; (void)d; (void)tocou; return 0;
}
int prog_gravar_local_video(const char *id, int t, int e, double p, double d, int tocou, const char *v) {
  (void)v; return prog_gravar_local(id, t, e, p, d, tocou);
}

typedef struct { int e, pct; long long ms; } Row;
static CatEp eps[10];

static void sync_rows(const Row *r, int n) {
  CatProgressoAplicacao a[4];
  int i;
  for (i = 0; i < n; i++) {
    ProgRegistro *p = &disk[nDisk++];
    memset(p, 0, sizeof *p);
    strcpy(p->contentId, "tt1");
    strcpy(p->tipo, "series");
    p->temporada = 1; p->episodio = r[i].e;
    p->posSeg = 30.0 * r[i].pct; p->durSeg = 3000; p->lastWatchedMs = r[i].ms;
    a[i] = (CatProgressoAplicacao){ .imdb = "tt1", .tipo = "series", .posSeg = 30.0 * r[i].pct,
                                    .durSeg = 3000, .temporada = 1, .episodio = r[i].e,
                                    .quandoMs = r[i].ms };
  }
  CHECK(cat_aplicar_progresso_lote(a, n) == n);
}
// What the card offers: episode * 1000 + percent; -1 = finished, nothing after.
static int shows(void) {
  const CatItem *c = cat_item(0);
  ProxSugestao x;
  if (c->progresso < 90) return c->episodio * 1000 + c->progresso;
  return prox_seguinte(c, eps, 10, 90, 1798355000000LL, &x) ? x.episodio * 1000 : -1;
}
static CatItem card(int e, int pct, long long ms) {
  CatItem c;
  memset(&c, 0, sizeof c);
  snprintf(c.imdb, sizeof c.imdb, "tt1:1:%d", e);
  strcpy(c.tipo, "series"); strcpy(c.titulo, "Show");
  c.temporada = 1; c.episodio = e; c.progresso = pct; c.retomadoMs = ms;
  return c;
}

static void orders(void) {
  static const struct { const char *name; Row seed, r[2]; int n, want; } C[] = {
    { "E7 then E6 finished elsewhere",  {8, 0, 1000}, {{7, 100, 999}, {6, 100, 900}}, 2, 8000 },
    { "E6 then E7 finished elsewhere",  {8, 0, 1000}, {{6, 100, 900}, {7, 100, 999}}, 2, 8000 },
    { "one episode finished",           {8, 0, 1000}, {{7, 100, 999}}, 1, 8000 },
    { "the account's clock is later",   {8, 0, 1000}, {{7, 100, 1400}}, 1, 8000 },
    { "E8 half watched elsewhere",      {8, 0, 1000}, {{8, 50, 1500}}, 1, 8050 },
    { "E8 finished, tracker is behind", {8, 0, 1000}, {{8, 100, 1500}}, 1, 9000 },
    { "back to E3 on purpose",          {8, 0, 1000}, {{3, 40, 2000}}, 1, 3040 },
  };
  static const char *O[] = { "SB", "BS" };
  int c, o;
  for (c = 0; c < (int)(sizeof C / sizeof C[0]); c++)
    for (o = 0; o < 2; o++) {
      CatItem seed = card(C[c].seed.e, C[c].seed.pct, C[c].seed.ms);
      const char *p;
      nDisk = 0;
      cat_definir(NULL, 0); cat_quadro();
      cat_trocar_continuar(&seed, 1);
      for (p = O[o]; *p; p++) {
        if (*p == 'S') sync_rows(C[c].r, C[c].n); else cat_trocar_continuar(&seed, 1);
        if (nDisk && shows() != C[c].want) {
          failures++;
          printf("FAIL %s, order %s, after %c: %d, not %d\n", C[c].name, O[o], *p, shows(), C[c].want);
        }
      }
    }
}

// Every copy of the title follows, and a film with the same id is left alone.
static void copies(void) {
  CatItem v[4];
  CatFileira f = { .chave = "x", .titulo = "x", .ini = 0, .n = 4 };
  CatProgressoAplicacao a[1] = {
    { .imdb = "tt1", .tipo = "series", .posSeg = 1500, .durSeg = 3000, .temporada = 1, .episodio = 4, .quandoMs = 50 },
  };
  nDisk = 0;
  v[0] = card(2, 10, 10); v[1] = card(0, 0, 0); v[2] = card(0, 0, 0); v[3] = card(0, 0, 0);
  strcpy(v[1].imdb, "tt1"); strcpy(v[2].imdb, "tt1"); strcpy(v[3].imdb, "tt2");
  strcpy(v[2].tipo, "movie");
  cat_definir_tudo(v, 4, &f, 1); cat_quadro();
  CHECK(cat_n() == 4);
  CHECK(cat_aplicar_progresso_lote(a, 1) == 1);
  CHECK(cat_item(0)->episodio == 4 && cat_item(0)->progresso == 50);
  CHECK(cat_item(1)->episodio == 4 && cat_item(1)->progresso == 50);
  CHECK(cat_item(2)->episodio == 0 && cat_item(2)->progresso == 0);
  CHECK(cat_item(3)->episodio == 0 && cat_item(3)->progresso == 0);
}

// The Next Up copy can be the first match. It stays ahead while a regular
// catalog copy still receives the account's progress, including on OOM.
static void nextUpCopyFirst(int failIndex) {
  CatItem v[4];
  CatFileira f = { .chave = "x", .titulo = "x", .ini = 0, .n = 4 };
  CatProgressoAplicacao a = {
    .imdb = "tt1", .tipo = "series", .posSeg = 1500, .durSeg = 3000,
    .temporada = 1, .episodio = 4, .quandoMs = 50,
  };
  nDisk = 0;
  v[0] = card(8, 0, 1000); v[1] = card(0, 0, 0);
  v[2] = card(0, 0, 0); v[3] = card(0, 0, 0);
  strcpy(v[1].imdb, "tt1"); strcpy(v[2].imdb, "tt1"); strcpy(v[3].imdb, "tt2");
  strcpy(v[2].tipo, "movie");
  cat_definir(NULL, 0); cat_quadro();
  cat_definir_tudo(v, 4, &f, 1); cat_quadro();
  if (failIndex) {
    failNextCatalogoMalloc = 1;
    failedCatalogoMalloc = 0;
  }
  CHECK(cat_aplicar_progresso_lote(&a, 1) == 1);
  CHECK(!failIndex || failedCatalogoMalloc);
  CHECK(cat_item(0)->episodio == 8 && cat_item(0)->progresso == 0);
  CHECK(cat_item(1)->episodio == 4 && cat_item(1)->progresso == 50);
  CHECK(cat_item(2)->episodio == 0 && cat_item(2)->progresso == 0);
  CHECK(cat_item(3)->episodio == 0 && cat_item(3)->progresso == 0);
}

// A zero-percent account row must not borrow the newer date of the preserved
// Next Up copy and then mask a newer local resume when the catalog is rebuilt.
static void nextUpZeroPercentTimestamp(int failIndex) {
  CatItem v[2], copy;
  CatFileira f = { .chave = "x", .titulo = "x", .ini = 0, .n = 2 };
  CatProgressoAplicacao a = {
    .imdb = "tt1", .tipo = "series", .posSeg = 1, .durSeg = 3000,
    .temporada = 1, .episodio = 4, .quandoMs = 500,
  };
  ProgRegistro *p;
  nDisk = 0;
  v[0] = card(8, 0, 1000); v[1] = card(0, 0, 0);
  strcpy(v[1].imdb, "tt1");
  cat_definir(NULL, 0); cat_quadro();
  cat_definir_tudo(v, 2, &f, 1); cat_quadro();
  if (failIndex) {
    failNextCatalogoMalloc = 1;
    failedCatalogoMalloc = 0;
  }
  CHECK(cat_aplicar_progresso_lote(&a, 1) == 1);
  CHECK(!failIndex || failedCatalogoMalloc);
  CHECK(cat_item(0)->episodio == 8 && cat_item(0)->progresso == 0);
  CHECK(cat_item(1)->episodio == 4 && cat_item(1)->progresso == 0);
  CHECK(cat_item(1)->retomadoMs == 500);
  copy = *cat_item(1);
  p = &disk[0]; memset(p, 0, sizeof *p); nDisk = 1;
  strcpy(p->contentId, "tt1"); strcpy(p->tipo, "series");
  p->temporada = 1; p->episodio = 5; p->posSeg = 30; p->durSeg = 3000; p->lastWatchedMs = 800;
  cat_definir_tudo(&copy, 1, NULL, 0);
  CHECK(cat_item(0)->episodio == 5 && cat_item(0)->progresso == 1);
}

// A friend's card comes first, with the friend's own time and episode: the
// viewer's progress still reaches the watchlist copy, on every sync.
static void check_friend(int series, int e, int pct, long long ms) {
  CatProgressoAplicacao a = { .imdb = "tt1", .tipo = series ? "series" : "movie", .posSeg = 30.0 * pct,
                              .durSeg = 3000, .temporada = series ? 1 : -1, .episodio = series ? e : -1,
                              .quandoMs = ms };
  ProgRegistro *p = &disk[nDisk++];
  CatItem other = card(1, 10, 10);
  int i, turn;
  memset(p, 0, sizeof *p);
  strcpy(p->contentId, a.imdb); strcpy(p->tipo, a.tipo);
  p->temporada = a.temporada; p->episodio = a.episodio;
  p->posSeg = a.posSeg; p->durSeg = a.durSeg; p->lastWatchedMs = ms;
  strcpy(other.imdb, "tt9:1:1");
  CHECK(cat_aplicar_progresso_lote(&a, 1) == 1);
  for (turn = 0; turn < 2; turn++) {
    int seen = 0;
    for (i = 0; i < cat_n(); i++) {
      const CatItem *c = cat_item(i);
      if (strcmp(c->imdb, "tt1") || c->socialNome[0]) continue;
      seen++;
      CHECK(c->progresso == pct && (!series || c->episodio == e));
    }
    CHECK(seen == 1);
    if (!turn) { cat_trocar_continuar(&other, 1); cat_quadro(); }
  }
}
static void friends(void) {
  int series;
  for (series = 0; series < 2; series++) {
    CatItem v[2];
    CatFileira f = { .chave = "x", .titulo = "x", .ini = 0, .n = 2 };
    nDisk = 0;
    v[0] = card(0, 0, 9000); v[1] = card(0, 0, 0);
    strcpy(v[0].imdb, "tt1"); strcpy(v[1].imdb, "tt1");
    strcpy(v[0].tipo, series ? "series" : "movie"); strcpy(v[1].tipo, v[0].tipo);
    strcpy(v[0].socialNome, "Friend");
    v[1].temporada = 0;
    if (series) { v[0].temporada = 3; v[0].episodio = 5; } else v[0].temporada = 0;
    cat_definir(NULL, 0); cat_quadro();
    cat_definir_tudo(v, 2, &f, 1); cat_quadro();
    if (series) { check_friend(1, 2, 100, 500); check_friend(1, 3, 50, 700); }
    else { check_friend(0, 0, 40, 500); check_friend(0, 0, 60, 700); }
  }
}

int main(void) {
  int i;
  for (i = 0; i < 10; i++) { eps[i].temporada = 1; eps[i].episodio = i + 1; }
  orders();
  copies();
  nextUpCopyFirst(0);
  nextUpCopyFirst(1);
  nextUpZeroPercentTimestamp(0);
  nextUpZeroPercentTimestamp(1);
  friends();
  printf(failures ? "cw_sync_next_up: %d failures\n" : "cw_sync_next_up: ok\n", failures);
  return failures != 0;
}
