// Prova focal da reconstrução de Assistidos quando a última fileira some.
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int removido;
static char filmesAntes[8192], filmesDepois[8192];

char *trakt_foco_baixar(const char *url, int segundos, const char *const *cab,
                        int *status, int *retry) {
  (void)segundos; (void)cab;
  if (retry) *retry = 0;
  *status = 200;
  const char *resp = "[]";
  if (strstr(url, "/sync/watched/movies") && strstr(url, "page=1&"))
    resp = removido ? filmesDepois : filmesAntes;
  return strdup(resp);
}
#define rede_baixar_st_retry trakt_foco_baixar
#include "../src/trakt.c"
#undef rede_baixar_st_retry
#include "../src/biblioteca.c"

static void montarFixture(void) {
  static const char *datas[] = {
    "2026-12-08T00:00:00.000Z", "2026-12-07T00:00:00.000Z",
    "2026-12-06T00:00:00.000Z", "2026-12-05T00:00:00.000Z",
    "2026-12-04T00:00:00.000Z", "2026-12-03T00:00:00.000Z",
    "2026-12-02T00:00:00.000Z", "2026-12-01T00:00:00.000Z"
  };
  size_t a = 0, d = 0;
  filmesAntes[0] = filmesDepois[0] = 0;
  a += (size_t)snprintf(filmesAntes + a, sizeof filmesAntes - a, "[");
  d += (size_t)snprintf(filmesDepois + d, sizeof filmesDepois - d, "[");
  for (int i = 0; i < 8; i++) {
    if (i) {
      a += (size_t)snprintf(filmesAntes + a, sizeof filmesAntes - a, ",");
      if (i > 1) d += (size_t)snprintf(filmesDepois + d, sizeof filmesDepois - d, ",");
    }
    char ent[768];
    snprintf(ent, sizeof ent,
      "{\"last_watched_at\":\"%s\",\"movie\":{\"title\":\"Filme %d\",\"year\":2020,"
      "\"genres\":[\"drama\"],\"ids\":{\"imdb\":\"tt900000%d\"}}}", datas[i], i, i);
    a += (size_t)snprintf(filmesAntes + a, sizeof filmesAntes - a, "%s", ent);
    if (i) d += (size_t)snprintf(filmesDepois + d, sizeof filmesDepois - d, "%s", ent);
  }
  snprintf(filmesAntes + a, sizeof filmesAntes - a, "]");
  snprintf(filmesDepois + d, sizeof filmesDepois - d, "]");
}
static int celulaPorId(const char *id) {
  for (int i = 0; i < nFiltro; i++) {
    CatItem tmp;
    const CatItem *ci = itemFiltro(filtro[i], &tmp);
    if (ci && !strcmp(ci->imdb, id)) return i;
  }
  return -1;
}
static void focarCelula(int i) {
  int nc = colunas();
  foco.fileira = gradeIni() + i / nc;
  foco.coluna = i % nc;
}
static void idFoco(char *dst, size_t cap) {
  int i = (foco.fileira - gradeIni()) * colunas() + foco.coluna;
  CatItem tmp;
  const CatItem *ci;
  dst[0] = 0;
  if (i < 0 || i >= nFiltro) return;
  ci = itemFiltro(filtro[i], &tmp);
  if (ci) snprintf(dst, cap, "%s", ci->imdb);
}
int main(void) {
  const char *cab[] = {NULL};
  char antes[64], depois[64];
  assert(SDL_Init(SDL_INIT_TIMER) == 0);
  montarFixture();
  perfis_invalidar_sessao();
  cat_historico_contexto("fixture", 1);
  trakt_abrir_sessao();
  biblioteca_abrir_sessao();
  cat_definir_tudo(NULL, 0, NULL, 0);
  cat_quadro();
  modo = MODO_ASSISTIDOS;
  origem = ORIG_TODAS;
  serverFilter = -1;

  carregarFilmesVistos(cab, historicoPedido());
  reconstruirFonte(0, 0);
  assert(nFiltro == 8 && colunas() == 7);
  int celulaFoco = celulaPorId("tt9000007");
  assert(celulaFoco == 7);
  focarCelula(celulaFoco);
  idFoco(antes, sizeof antes);

  removido = 1;
  carregarFilmesVistos(cab, historicoPedido());
  reconstruirFonte(0, 1);
  idFoco(depois, sizeof depois);
  printf("antes=%s depois=%s nFiltro=%d foco_fileira=%d gradeIni=%d linhas=%d celula_foco=%d\n",
         antes, depois, nFiltro, foco.fileira, gradeIni(), nLinhas(),
         (foco.fileira - gradeIni()) * colunas() + foco.coluna);
  assert(!strcmp(depois, "tt9000007"));
  assert((foco.fileira - gradeIni()) * colunas() + foco.coluna == 6);
  puts("caso foco quando some a última fileira de Assistidos: PASS");
  return 0;
}
