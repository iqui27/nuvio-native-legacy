// O Trakt como fonte do Diario: leitura de /sync/history e /sync/watched/*
// com os formatos da documentacao do Trakt. Sem rede (dubles).
#include "diariotrakt.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>
static void import_free(void *p);
static unsigned import_owner(void);
#define free import_free
#define diario_dono_geracao import_owner
#include "../src/diariotrakt.c"
#undef diario_dono_geracao
#undef free
static int switchAt, requests, cursorWrites;
static int switchAfterParse, parsed, switchAfterCheck, checks;
static int traktAtivoMock, failUrlMode, pageMode;
static char lastCursorFile[64], mockReadOldCursor;

static void import_free(void *p) {
  if (switchAfterParse && ++parsed == switchAfterParse) diario_dono("account-b");
  free(p);
}
static unsigned import_owner(void) {
  unsigned g = diario_dono_geracao();
  if (switchAfterCheck && ++checks == switchAfterCheck) diario_dono("account-b");
  return g;
}

int perfis_ativo(void) { return 1; }
char *dados_ler(const char *n) {
  if (mockReadOldCursor && !strcmp(n, "diario-trakt-p1.txt")) return strdup("1790005555\n");
  return NULL;
}
int dados_gravar(const char *n, const char *c) {
  (void)c;
  if (strstr(n, "diario-trakt-")) {
    cursorWrites++;
    snprintf(lastCursorFile, sizeof lastCursorFile, "%s", n);
  }
  return 1;
}
int dados_apagar(const char *n) { (void)n; return 1; }
int trakt_ativo(void) { return traktAtivoMock; }
int trakt_cabecalhos(const char **c, char *a, size_t na, char *k, size_t nk) { (void)c; (void)a; (void)na; (void)k; (void)nk; return 1; }
char *rede_baixar_com(const char *u, int s, const char *const *c);
// Dubles do farolsinal (issue 43): por padrao o Farol nao pede notas e o fio
// segue o comportamento anterior; o caso final liga e confere a entrega.
static int farolQuer, notasN, notasPerfil;
static char notasJson[64];
int farolsinal_trakt_quer(void) { return farolQuer; }
void farolsinal_trakt_notas(int perfil, const char *json) {
  notasN++; notasPerfil = perfil; snprintf(notasJson, sizeof notasJson, "%s", json);
}
static const char *NOTAS = "[{\"rating\":9,\"type\":\"movie\"}]";

static const char *HIST =
"[{\"id\":1,\"watched_at\":\"2026-10-05T23:10:00.000Z\",\"action\":\"watch\",\"type\":\"episode\","
 "\"episode\":{\"season\":2,\"number\":5,\"title\":\"X\",\"ids\":{\"trakt\":9,\"tvdb\":1,\"imdb\":\"tt7777777\",\"tmdb\":555}},"
 "\"show\":{\"title\":\"Ruptura\",\"year\":2022,\"ids\":{\"trakt\":2,\"slug\":\"severance\",\"imdb\":\"tt11280740\",\"tmdb\":95396}}},"
 "{\"id\":2,\"watched_at\":\"2026-10-01T20:00:00.000Z\",\"action\":\"scrobble\",\"type\":\"movie\","
 "\"movie\":{\"title\":\"Duna\",\"year\":2021,\"ids\":{\"trakt\":3,\"slug\":\"dune\",\"imdb\":\"tt1160419\",\"tmdb\":438631}}},"
 "{\"id\":3,\"watched_at\":\"2026-09-01T20:00:00.000Z\",\"type\":\"movie\",\"movie\":{\"title\":\"Sem imdb\",\"ids\":{\"trakt\":4}}}]";

static const char *FILMES =
"[{\"plays\":2,\"last_watched_at\":\"2026-03-01T21:00:00.000Z\",\"last_updated_at\":\"x\","
 "\"movie\":{\"title\":\"Duna\",\"year\":2021,\"ids\":{\"imdb\":\"tt1160419\",\"tmdb\":438631}}}]";
static const char *SERIES =
"[{\"plays\":3,\"last_watched_at\":\"2026-10-05T23:10:00.000Z\",\"show\":{\"title\":\"Ruptura\",\"year\":2022,"
 "\"ids\":{\"imdb\":\"tt11280740\",\"tmdb\":95396}},\"seasons\":[{\"number\":1,\"episodes\":["
 "{\"number\":1,\"plays\":1,\"last_watched_at\":\"2025-01-01T10:00:00.000Z\"},"
 "{\"number\":2,\"plays\":1,\"last_watched_at\":\"2025-01-02T10:00:00.000Z\"}]},"
 "{\"number\":2,\"episodes\":[{\"number\":5,\"plays\":1,\"last_watched_at\":\"2026-10-05T23:10:00.000Z\"}]}]}]";

char *rede_baixar_com(const char *u, int s, const char *const *c) {
  (void)s; (void)c;
  if (++requests == switchAt) diario_dono("account-b");
  if (failUrlMode == 1) return NULL;
  if (failUrlMode == 2 && strstr(u, "watched/movies")) return NULL;
  if (failUrlMode == 3 && strstr(u, "page=2")) return NULL;
  if (pageMode && strstr(u, "sync/history")) {
    if (strstr(u, "page=1")) {
      size_t cap = 16384;
      char *buf = malloc(cap);
      size_t pos = 0;
      pos += (size_t)snprintf(buf + pos, cap - pos, "[");
      for (int i = 0; i < 100; i++) {
        if (i > 0) pos += (size_t)snprintf(buf + pos, cap - pos, ",");
        if (i < 5) {
          pos += (size_t)snprintf(buf + pos, cap - pos,
            "{\"id\":%d,\"watched_at\":\"2026-10-05T20:%02d:00.000Z\",\"type\":\"movie\",\"movie\":{\"title\":\"NoId%d\",\"ids\":{\"trakt\":%d}}}",
            i + 1, i % 60, i, i + 1);
        } else {
          pos += (size_t)snprintf(buf + pos, cap - pos,
            "{\"id\":%d,\"watched_at\":\"2026-10-04T20:%02d:00.000Z\",\"type\":\"movie\",\"movie\":{\"title\":\"M%d\",\"ids\":{\"imdb\":\"tt800%04d\"}}}",
            i + 1, i % 60, i, i);
        }
      }
      snprintf(buf + pos, cap - pos, "]");
      return buf;
    }
    if (strstr(u, "page=2")) {
      return strdup("[{\"id\":200,\"watched_at\":\"2026-10-01T10:00:00.000Z\",\"type\":\"movie\",\"movie\":{\"title\":\"Page2\",\"ids\":{\"imdb\":\"tt9990001\"}}}]");
    }
  }
  return strdup(strstr(u, "ratings") ? NOTAS : strstr(u, "movies") ? FILMES : strstr(u, "shows") ? SERIES : HIST);
}

int main(void) {
  DiarioEntrada v[8];
  long long novo;
  char t[64]; int ano;
  int n = diariotrakt_ler_historico(HIST, v, 8, &novo);
  assert(n == 2);
  // O imdb e o da SERIE (nao o do episodio, que vem antes no JSON).
  assert(!strcmp(v[0].id, "tt11280740") && v[0].temporada == 2 && v[0].episodio == 5 && v[0].tipo == 's');
  assert(v[0].tmdb == 0 && v[0].origem == 't' && v[0].hora == -1);
  assert(!strcmp(v[1].id, "tt1160419") && v[1].tipo == 'm' && v[1].tmdb == 438631);
  assert(novo == v[0].quando && v[0].quando > v[1].quando);
  assert(diario_nome("tt11280740", t, sizeof t, &ano, NULL, 0) && !strcmp(t, "Ruptura") && ano == 2022);
  assert(diariotrakt_ler_vistos(FILMES, 0, v, 8) == 1 && !strcmp(v[0].id, "tt1160419") && v[0].tmdb == 438631);
  n = diariotrakt_ler_vistos(SERIES, 1, v, 8);
  assert(n == 3 && v[0].temporada == 1 && v[0].episodio == 1 && v[2].temporada == 2 && v[2].episodio == 5);
  assert(diariotrakt_ler_vistos(SERIES, 1, v, 2) == 2);     // teto
  assert(diariotrakt_ler_historico("{\"error\":1}", v, 8, &novo) == 0);
  // Historico e completude da MESMA vez se fundem no Diario (mesmo instante).
  n = diariotrakt_ler_historico(HIST, v, 8, &novo);
  diario_adicionar_lote(1, v, n);
  n = diariotrakt_ler_vistos(SERIES, 1, v, 8);
  diario_adicionar_lote(1, v, n);
  assert(diario_episodio(1, "tt11280740", 2, 5, NULL) == 1 && diario_n(1) == 4);
  for (switchAt = 1; switchAt <= 3; switchAt++) {
    diario_dono("account-a");
    requests = cursorWrites = 0;
    Volta *vt = calloc(1, sizeof *vt);
    vt->perfil = 1; vt->dono = diario_dono_geracao();
    fio(vt);
    assert(diario_n(1) == 0);
    assert(cursorWrites == 0);
  }
  switchAt = 0;
  // stale_batch_after_parse: switch after each response passed its owner
  // check and was parsed, immediately before the real diary insertion.
  for (int response = 1; response <= 3; response++) {
    diario_dono("account-a");
    requests = cursorWrites = parsed = 0;
    switchAfterParse = response;
    Volta *vt = calloc(1, sizeof *vt);
    vt->perfil = 1; vt->dono = diario_dono_geracao();
    fio(vt);
    switchAfterParse = 0;
    assert(diario_n(1) == 0);
    assert(cursorWrites == 0);
  }
  // stale_cursor_after_final_check: switch just after the final generation
  // read returns A's generation, before the cursor write reaches storage.
  diario_dono("account-a");
  requests = cursorWrites = checks = 0;
  switchAfterCheck = 5;
  Volta *vt = calloc(1, sizeof *vt);
  vt->perfil = 1; vt->dono = diario_dono_geracao();
  fio(vt);
  switchAfterCheck = 0;
  assert(checks == 5 && diario_n(1) == 0);
  assert(cursorWrites == 0);
  // Current owner still imports watched/history entries and persists progress.
  diario_dono("account-a");
  requests = cursorWrites = 0;
  vt = calloc(1, sizeof *vt);
  vt->perfil = 1; vt->dono = diario_dono_geracao();
  fio(vt);
  assert(diario_n(1) == 5 && cursorWrites == 1);
  assert(notasN == 0);                              // sem pedido do Farol, sem /sync/ratings
  // Diario sem capacidade segura: o lote devolve erro e o cursor nao avanca,
  // para a mesma janela ser relida quando houver espaco/destino.
  { static DiarioEntrada cheio[DIARIO_MAX];
    diario_dono("account-full");
    for (int i = 0; i < DIARIO_MAX; i++) {
      char id[32]; snprintf(id, sizeof id, "tt66%05d", i);
      memset(&cheio[i], 0, sizeof cheio[i]);
      snprintf(cheio[i].id, sizeof cheio[i].id, "%s", id);
      cheio[i].tipo = 'm'; cheio[i].origem = 'p'; cheio[i].quando = 1790000000LL + i;
      cheio[i].hora = -1;
    }
    assert(diario_adicionar_lote(1, cheio, DIARIO_MAX) == DIARIO_MAX);
    requests = cursorWrites = 0;
    vt = calloc(1, sizeof *vt);
    vt->perfil = 1; vt->dono = diario_dono_geracao();
    fio(vt);
    assert(diario_n(1) == DIARIO_MAX);
    assert(cursorWrites == 0);
    assert(atomic_load(&erroPendente) == 1);
    atomic_store(&erroPendente, 0);
  }
  // Farol pede as notas: uma leitura de /sync/ratings, entregue ao perfil certo.
  farolQuer = 1;
  diario_dono("account-c");
  requests = cursorWrites = 0;
  vt = calloc(1, sizeof *vt);
  vt->perfil = 1; vt->dono = diario_dono_geracao();
  fio(vt);
  assert(requests == 4 && notasN == 1 && notasPerfil == 1 && !strcmp(notasJson, NOTAS));
  assert(diario_n(1) == 5 && cursorWrites == 1);
  // Troca de conta durante /sync/ratings: as notas nao chegam e o cursor nao grava.
  diario_dono("account-a");
  requests = cursorWrites = notasN = 0;
  switchAt = 4;
  vt = calloc(1, sizeof *vt);
  vt->perfil = 1; vt->dono = diario_dono_geracao();
  fio(vt);
  switchAt = farolQuer = 0;
  assert(notasN == 0 && cursorWrites == 0);
  // Nao grava cursor quando pedidos iniciais falham (c == NULL).
  for (int fm = 1; fm <= 3; fm++) {
    diario_dono(fm == 1 ? "fail-1" : fm == 2 ? "fail-2" : "fail-3");
    requests = cursorWrites = 0;
    atomic_store(&erroPendente, 0);
    failUrlMode = fm;
    pageMode = (fm == 3);
    vt = calloc(1, sizeof *vt);
    vt->perfil = 1; vt->dono = diario_dono_geracao();
    fio(vt);
    failUrlMode = pageMode = 0;
    assert(cursorWrites == 0);
    assert(atomic_load(&erroPendente) == 1);
  }
  // Paginacao continua quando pagina 1 tem 100 itens brutos e alguns sem IMDb (n == 95 < 100).
  diario_dono("paginacao-bruta");
  requests = cursorWrites = 0;
  atomic_store(&erroPendente, 0);
  lastCursorFile[0] = 0;
  pageMode = 1;
  vt = calloc(1, sizeof *vt);
  vt->perfil = 1; vt->dono = diario_dono_geracao();
  fio(vt);
  pageMode = 0;
  assert(diario_episodio(1, "tt9990001", 0, 0, NULL) == 1);
  assert(cursorWrites == 1);
  { char expected[64];
    snprintf(expected, sizeof expected, "diario-trakt-%08x-p1.txt", diario_dono_hash());
    assert(!strcmp(lastCursorFile, expected)); }
  // Fallback de leitura do arquivo antigo de cursor.
  mockReadOldCursor = 1;
  assert(lerCursor(1, diario_dono_hash()) == 1790005555LL);
  mockReadOldCursor = 0;
  // diariotrakt_passo(): backoff de 5 min em erro vs 6h em sucesso, e reset de proxima[] ao trocar dono.
  diario_dono("passo-a");
  traktAtivoMock = 1;
  arranque = (long long)time(NULL) - 100;
  donoUlt = diario_dono_geracao();
  memset(proxima, 0, sizeof proxima);
  atomic_store(&erroPendente, 0);
  failUrlMode = 1;
  diariotrakt_passo();
  for (int w = 0; w < 1000 && atomic_load(&vivo); w++) usleep(1000);
  assert(proxima[1] > (long long)time(NULL) + 1000);
  diariotrakt_passo(); // aplica erroPendente -> backoff de 5 min (ERRO_VOLTA_S)
  assert(proxima[1] <= (long long)time(NULL) + ERRO_VOLTA_S + 2);
  failUrlMode = 0;
  // Troca de dono reseta proxima[] para permitir sincronizacao imediata da nova conta.
  diario_dono("passo-b");
  diariotrakt_passo();
  for (int w = 0; w < 1000 && atomic_load(&vivo); w++) usleep(1000);
  assert(proxima[1] >= (long long)time(NULL) + VOLTA_S - 5);
  traktAtivoMock = 0;
  printf("diariotrakt: ok\n");
  return 0;
}
