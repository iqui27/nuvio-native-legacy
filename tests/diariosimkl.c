// Simkl -> Diario (diariosimkl.c): leitura de /sync/all-items/*/completed,
// cursor isolado por conta, guarda de dono/credencial, backoff e forcar.
// Sem rede (dubles).
#include "diariosimkl.h"
#include <assert.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static void import_free(void *p);
static unsigned import_owner(void);
#define free import_free
#define diario_dono_geracao import_owner
#include "../src/diariosimkl.c"
#undef diario_dono_geracao
#undef free

static int switchAt, requests, cursorWrites;
static int switchAfterParse, parsed, switchAfterCheck, checks;
static int failMode, maxItemsMode, simklLinked;
static unsigned long long simklCredGen = 1;
static char lastUrl[720], lastCursorFile[64], storedCursor[64];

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
  if (storedCursor[0] && !strcmp(n, lastCursorFile)) return strdup(storedCursor);
  return NULL;
}
int dados_gravar(const char *n, const char *c) {
  if (strstr(n, "diario-simkl-")) {
    cursorWrites++;
    snprintf(lastCursorFile, sizeof lastCursorFile, "%s", n);
    snprintf(storedCursor, sizeof storedCursor, "%s", c);
  }
  return 1;
}
int dados_apagar(const char *n) { (void)n; return 1; }
const char *nuvem_simkl_cliente(void) { return "simkl-client-id"; }
const char *nuvem_simkl_app(void) { return "nuvio"; }
void nuvem_url_escapar(const char *v, char *d, unsigned t) { snprintf(d, t, "%s", v ? v : ""); }
unsigned long long simklauth_credencial_copiar(char *dst, size_t tam) {
  if (dst && tam) snprintf(dst, tam, "%s", simklLinked ? "simkl-tok-1" : "");
  return simklCredGen;
}

static const char *COMPLETED =
"{"
 "\"movies\":["
   "{\"last_watched_at\":\"2026-10-01T20:00:00Z\","
    "\"movie\":{\"title\":\"Duna\",\"year\":2021,\"ids\":{\"simkl\":1,\"imdb\":\"tt1160419\",\"tmdb\":438631}}},"
   "{\"last_watched_at\":\"2026-09-01T10:00:00Z\","
    "\"movie\":{\"title\":\"Sem IMDb\",\"year\":2020,\"ids\":{\"simkl\":2}}}"
 "],"
 "\"shows\":["
   "{\"show\":{\"title\":\"Ruptura\",\"year\":2022,\"ids\":{\"simkl\":3,\"imdb\":\"tt11280740\",\"tmdb\":95396}},"
    "\"seasons\":[{\"number\":1,\"episodes\":["
      "{\"number\":1,\"watched_at\":\"2026-09-10T21:00:00Z\"},"
      "{\"number\":2,\"watched_at\":\"\"},"
      "{\"number\":3,\"watched_at\":\"2026-10-05T23:10:00Z\"}"
    "]}]}"
 "],"
 "\"anime\":["
   "{\"anime\":{\"title\":\"Frieren\",\"year\":2023,\"ids\":{\"simkl\":4,\"imdb\":\"tt22248376\",\"tmdb\":209867}},"
    "\"seasons\":[{\"number\":1,\"episodes\":["
      "{\"number\":4,\"watched_at\":\"2026-10-06T12:00:00Z\"}"
    "]}]}"
 "]"
"}";

char *rede_baixar_st(const char *u, int s, const char *const *c, int *st) {
  (void)s;
  assert(c && c[0] && strstr(c[0], "Authorization: Bearer simkl-tok-1"));
  snprintf(lastUrl, sizeof lastUrl, "%s", u);
  if (++requests == switchAt) diario_dono("account-b");
  if (failMode == 1) { *st = 0; return NULL; }
  if (failMode == 2) { *st = 500; return strdup("{\"error\":\"server\"}"); }
  if (maxItemsMode && strstr(u, "/all/completed")) {
    *st = 400;
    return strdup("{\"error\":\"max_items\"}");
  }
  *st = 200;
  if (maxItemsMode) {
    if (strstr(u, "/movies/completed"))
      return strdup("{\"movies\":[{\"last_watched_at\":\"2026-10-01T20:00:00Z\",\"movie\":{\"title\":\"Duna\",\"year\":2021,\"ids\":{\"imdb\":\"tt1160419\",\"tmdb\":438631}}}]}");
    if (strstr(u, "/shows/completed"))
      return strdup("{\"shows\":[{\"show\":{\"title\":\"Ruptura\",\"year\":2022,\"ids\":{\"imdb\":\"tt11280740\"}},\"seasons\":[{\"number\":2,\"episodes\":[{\"number\":1,\"watched_at\":\"2026-10-07T10:00:00Z\"}]}]}]}");
    if (strstr(u, "/anime/completed"))
      return strdup("{\"anime\":[]}");
  }
  return strdup(COMPLETED);
}

static void testar_limites_json(void) {
  const char json[] =
    "{\"movies\":[{\"last_watched_at\":\"2026-10-01T20:00:00Z\","
      "\"movie\":{\"ids\":{\"imdb\":\"tt1234567\",\"tmdb\":4294967296}}}],"
    "\"shows\":[{\"show\":{\"ids\":{\"imdb\":\"tt2345678\"}},\"seasons\":["
      "{\"number\":65537,\"episodes\":[{\"number\":1,\"watched_at\":\"2026-12-01T20:00:00Z\"}]},"
      "{\"number\":0,\"episodes\":["
        "{\"number\":65537,\"watched_at\":\"2026-11-01T20:00:00Z\"},"
        "{\"number\":2,\"watched_at\":\"2026-10-02T20:00:00Z\"}]}]}]}";
  DiarioEntrada v[4];
  long long novo;
  assert(diariosimkl_ler_vistos(json, v, 4, &novo) == 2);
  assert(v[0].tmdb == INT_MAX);
  assert(v[1].temporada == 0 && v[1].episodio == 2);
  assert(novo == v[1].quando);
}

int main(void) {
  DiarioEntrada v[8];
  long long novo = 0;
  char t[64];
  int ano = 0, n;

  testar_limites_json();

  // 1. Leitura pura: movies, shows, anime, nomes e maisNovo.
  n = diariosimkl_ler_vistos(COMPLETED, v, 8, &novo);
  assert(n == 4);
  assert(!strcmp(v[0].id, "tt1160419") && v[0].tipo == DIARIO_FILME && v[0].origem == DIARIO_ORIG_SIMKL);
  assert(v[0].hora == -1 && v[0].tmdb == 438631);
  assert(!strcmp(v[1].id, "tt11280740") && v[1].tipo == DIARIO_SERIE && v[1].temporada == 1 && v[1].episodio == 1);
  assert(v[1].tmdb == 0 && v[1].origem == DIARIO_ORIG_SIMKL && v[1].hora == -1);
  assert(!strcmp(v[2].id, "tt11280740") && v[2].temporada == 1 && v[2].episodio == 3);
  assert(!strcmp(v[3].id, "tt22248376") && v[3].tipo == DIARIO_SERIE && v[3].temporada == 1 && v[3].episodio == 4);
  assert(novo == v[3].quando);
  assert(diario_nome("tt1160419", t, sizeof t, &ano, NULL, 0) && !strcmp(t, "Duna") && ano == 2021);
  assert(diario_nome("tt11280740", t, sizeof t, &ano, NULL, 0) && !strcmp(t, "Ruptura") && ano == 2022);
  assert(diario_nome("tt22248376", t, sizeof t, &ano, NULL, 0) && !strcmp(t, "Frieren") && ano == 2023);
  assert(diariosimkl_ler_vistos(COMPLETED, v, 2, &novo) == 2);
  assert(diariosimkl_ler_vistos("{\"error\":1}", v, 8, &novo) == 0);
  assert(diariosimkl_ler_vistos("{", v, 8, &novo) == 0);

  // Confianca na fusao: player (5) > simkl (4) > conta (3).
  assert(diario_regra_confianca(DIARIO_ORIG_SIMKL) == 4);
  assert(diario_regra_confianca(DIARIO_ORIG_PLAYER) > diario_regra_confianca(DIARIO_ORIG_SIMKL));
  assert(diario_regra_confianca(DIARIO_ORIG_SIMKL) > diario_regra_confianca(DIARIO_ORIG_CONTA));

  // 2. Guarda de troca de dono no worker.
  simklLinked = 1;
  diario_dono("account-a");
  requests = cursorWrites = 0;
  switchAt = 1;
  Volta *vt = calloc(1, sizeof *vt);
  vt->perfil = 1; vt->dono = diario_dono_geracao(); vt->cred = simklCredGen;
  snprintf(vt->tk, sizeof vt->tk, "simkl-tok-1");
  fio(vt);
  switchAt = 0;
  assert(diario_n(1) == 0 && cursorWrites == 0);

  diario_dono("account-a");
  requests = cursorWrites = parsed = 0;
  switchAfterParse = 1;
  vt = calloc(1, sizeof *vt);
  vt->perfil = 1; vt->dono = diario_dono_geracao(); vt->cred = simklCredGen;
  snprintf(vt->tk, sizeof vt->tk, "simkl-tok-1");
  fio(vt);
  switchAfterParse = 0;
  assert(diario_n(1) == 0 && cursorWrites == 0);

  diario_dono("account-a");
  requests = cursorWrites = checks = 0;
  switchAfterCheck = 3;
  vt = calloc(1, sizeof *vt);
  vt->perfil = 1; vt->dono = diario_dono_geracao(); vt->cred = simklCredGen;
  snprintf(vt->tk, sizeof vt->tk, "simkl-tok-1");
  fio(vt);
  switchAfterCheck = 0;
  assert(diario_n(1) == 0 && cursorWrites == 0);

  // 3. Importacao bem-sucedida grava cursor isolado por hash e marca date_from depois.
  diario_dono("simkl-a");
  requests = cursorWrites = 0;
  storedCursor[0] = 0; lastCursorFile[0] = 0;
  vt = calloc(1, sizeof *vt);
  vt->perfil = 1; vt->dono = diario_dono_geracao(); vt->cred = simklCredGen;
  snprintf(vt->tk, sizeof vt->tk, "simkl-tok-1");
  fio(vt);
  assert(diario_n(1) == 4 && cursorWrites == 1);
  assert(strstr(lastUrl, "/sync/all-items/all/completed?"));
  assert(strstr(lastUrl, "episode_watched_at=yes"));
  assert(!strstr(lastUrl, "date_from="));
  { char expected[64];
    snprintf(expected, sizeof expected, "diario-simkl-%08x-p1.txt", diario_dono_hash());
    assert(!strcmp(lastCursorFile, expected)); }

  // Segunda volta usa date_from=.
  vt = calloc(1, sizeof *vt);
  vt->perfil = 1; vt->dono = diario_dono_geracao(); vt->cred = simklCredGen;
  vt->cursor = lerCursor(1, diario_dono_hash());
  assert(vt->cursor > 0);
  snprintf(vt->tk, sizeof vt->tk, "simkl-tok-1");
  fio(vt);
  assert(strstr(lastUrl, "date_from="));

  // 4. Erro de rede nao grava cursor e aplica backoff de 5 min.
  diario_dono("simkl-fail");
  storedCursor[0] = 0; cursorWrites = 0;
  atomic_store(&erroPendente, 0);
  arranque = (long long)time(NULL) - 100;
  donoUlt = diario_dono_geracao();
  memset(proxima, 0, sizeof proxima);
  failMode = 1;
  diariosimkl_passo();
  for (int w = 0; w < 1000 && atomic_load(&vivo); w++) usleep(1000);
  assert(cursorWrites == 0);
  diariosimkl_passo();
  assert(proxima[1] <= (long long)time(NULL) + ERRO_VOLTA_S + 2);
  failMode = 0;

  // 5. diariosimkl_forcar() ignora espera de arranque e cooldown de 6h; troca de dono reseta.
  arranque = (long long)time(NULL); // dentro dos 90s de arranque
  proxima[1] = (long long)time(NULL) + VOLTA_S;
  diariosimkl_forcar();
  for (int w = 0; w < 1000 && atomic_load(&vivo); w++) usleep(1000);
  assert(diario_n(1) == 4 && cursorWrites == 1);
  assert(proxima[1] >= (long long)time(NULL) + VOLTA_S - 5);

  // Fallback max_items (HTTP 400) busca por tipo.
  diario_dono("simkl-maxitems");
  storedCursor[0] = 0; cursorWrites = 0;
  maxItemsMode = 1;
  diariosimkl_forcar();
  for (int w = 0; w < 1000 && atomic_load(&vivo); w++) usleep(1000);
  maxItemsMode = 0;
  assert(diario_episodio(1, "tt11280740", 2, 1, NULL) == 1);
  assert(diario_n(1) == 2 && cursorWrites == 1);

  // Troca de credencial no meio do voo descarta o resultado.
  diario_dono("simkl-cred");
  cursorWrites = 0;
  vt = calloc(1, sizeof *vt);
  vt->perfil = 1; vt->dono = diario_dono_geracao(); vt->cred = simklCredGen;
  snprintf(vt->tk, sizeof vt->tk, "simkl-tok-1");
  simklCredGen++;
  fio(vt);
  assert(diario_n(1) == 0 && cursorWrites == 0);

  // Diario no teto: o lote e recusado e o cursor Simkl nao avanca. A proxima
  // volta relera a mesma janela em vez de pular atividade importada.
  { static DiarioEntrada cheio[DIARIO_MAX];
    diario_dono("simkl-full");
    for (int i = 0; i < DIARIO_MAX; i++) {
      memset(&cheio[i], 0, sizeof cheio[i]);
      snprintf(cheio[i].id, sizeof cheio[i].id, "tt77%05d", i);
      cheio[i].tipo = DIARIO_FILME;
      cheio[i].origem = DIARIO_ORIG_PLAYER;
      cheio[i].quando = 1790000000LL + i;
      cheio[i].hora = -1;
    }
    assert(diario_adicionar_lote(1, cheio, DIARIO_MAX) == DIARIO_MAX);
    storedCursor[0] = 0; cursorWrites = 0;
    vt = calloc(1, sizeof *vt);
    vt->perfil = 1; vt->dono = diario_dono_geracao(); vt->cred = simklCredGen;
    snprintf(vt->tk, sizeof vt->tk, "simkl-tok-1");
    fio(vt);
    assert(diario_n(1) == DIARIO_MAX);
    assert(cursorWrites == 0);
    assert(atomic_load(&erroPendente) == 1);
    atomic_store(&erroPendente, 0); }

  printf("diariosimkl: ok\n");
  return 0;
}
