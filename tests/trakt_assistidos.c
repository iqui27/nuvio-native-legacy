// Integra o importador, a publicação do catálogo e a grade real da Biblioteca.
#include <assert.h>
#include <stdio.h>
#include "../src/trakt.c"
#include "../src/biblioteca.c"

static const char *filme = "tt1000001", *sobreposto = "tt1000002";
static const char *parcial = "tt2000001", *completa = "tt2000002";
static const char filmesFixture[] =
  "[{\"last_watched_at\":\"2026-12-01T00:00:00.000Z\",\"movie\":{\"title\":\"Filme ausente\","
  "\"year\":2020,\"genres\":[\"drama\",\"action\"],\"ids\":{\"imdb\":\"tt1000001\"}}},"
  "{\"movie\":{\"title\":\"Sobreposto\",\"ids\":{\"imdb\":\"tt1000002\"}}},"
  "{\"movie\":{\"title\":\"Sobreposto\",\"ids\":{\"imdb\":\"tt1000002\"}}}]";
static const char seriesFixture[] =
  "[{\"show\":{\"title\":\"Série parcial\",\"ids\":{\"imdb\":\"tt2000001\"}}},"
  "{\"show\":{\"title\":\"Série completa\",\"ids\":{\"imdb\":\"tt2000002\"}}}]";

// O único transporte chamado neste ensaio. Respostas determinísticas, sem rede.
char *__wrap_rede_baixar_st_retry(const char *url, int segundos, const char *const *cab,
                                 int *status, int *retry) {
  (void)segundos;
  (void)cab;
  if (retry) *retry = 0;
  *status = 200;
  const char *resp = "[]";
  if (strstr(url, "/sync/watched/movies") && strstr(url, "page=1&")) resp = filmesFixture;
  if (strstr(url, "/sync/watched/shows") && strstr(url, "page=1&")) resp = seriesFixture;
  if (strstr(url, "/shows/tt2000001/progress"))
    resp = "{\"aired\":4,\"completed\":1,\"next_episode\":{\"season\":1,\"number\":2}}";
  if (strstr(url, "/shows/tt2000002/progress"))
    resp = "{\"aired\":4,\"completed\":4,\"next_episode\":null}";
  return strdup(resp);
}

static void publicar(const char *id, const char *nome) {
  CatItem item = {0};
  snprintf(item.imdb, sizeof item.imdb, "%s", id);
  snprintf(item.tipo, sizeof item.tipo, "%s", "movie");
  snprintf(item.titulo, sizeof item.titulo, "%s", nome);
  cat_definir_tudo(&item, 1, NULL, 0);
  cat_quadro();
}
static void abrirPerfil(int perfil) {
  perfis_invalidar_sessao();
  cat_historico_contexto("fixture", perfil);
  trakt_abrir_sessao();
  biblioteca_abrir_sessao();
  modo = MODO_ASSISTIDOS;
  origem = ORIG_TODAS;
  serverFilter = -1;
}
static int ocorrencias(const char *id, const char *titulo) {
  int n = 0;
  for (int i = 0; i < nFiltro; i++) {
    CatItem tmp;
    const CatItem *ci = itemFiltro(filtro[i], &tmp);
    if (!ci || strcmp(ci->imdb, id)) continue;
    if (titulo) assert(!strcmp(ci->titulo, titulo));
    n++;
  }
  return n;
}
int main(void) {
  const char *cab[] = {NULL};
  abrirPerfil(1);
  publicar(sobreposto, "Ficha da descoberta");
  assert(cat_indice_por_imdb(filme) < 0);
  HistoricoPedido antigo = historicoPedido();
  carregarFilmesVistos(cab, antigo);
  int n = 0, cap = 0;
  TkUltimo *ultimo = NULL;
  carregarSeriesVistas(cab, antigo, &ultimo, &n, &cap);
  assert(n == 2);
  TarefaProx tarefas[] = {{.u = 0}, {.u = 1}};
  consultarProximos(tarefas, 2, ultimo, cab, antigo);
  free(ultimo);
  reconstruirFonte(0, 0);
  assert(nFiltro == 3 && contaModo[MODO_ASSISTIDOS] == 3);
  assert(ocorrencias(filme, "Filme ausente") == 1);
  for (int i = 0; i < nFiltro; i++) {
    CatItem tmp;
    const CatItem *ci = itemFiltro(filtro[i], &tmp);
    if (!strcmp(ci->imdb, filme))
      assert(bibVistoCatalogo(ci)->quandoMs == js_ms_iso("2026-12-01T00:00:00.000Z"));
  }
  assert(ocorrencias(sobreposto, "Ficha da descoberta") == 1);
  assert(!ocorrencias(parcial, NULL) && ocorrencias(completa, "Série completa") == 1);
  assert(cat_historico_estado_id(parcial, "series") == 0);
  assert(contaOrigem[ORIG_TRAKT] == 3 && contaOrigem[ORIG_TODAS] == 3);
  origem = ORIG_TRAKT;
  generoSel = 3; // Ação: segundo gênero do filme ausente.
  reconstruirFonte(0, 0);
  assert(nFiltro == 1 && ocorrencias(filme, NULL) == 1);
  generoSel = 0;
  publicar("tt7000000", "Republicação");
  reconstruirFonte(0, 1);
  assert(nFiltro == 3 && ocorrencias(filme, NULL) == 1);
  assert(ocorrencias(sobreposto, NULL) == 1);
  publicar(filme, "Ficha após republicação");
  reconstruirFonte(0, 1);
  assert(nFiltro == 3 && ocorrencias(filme, "Ficha após republicação") == 1);
  FilmesVistos resposta = {0};
  assert(filmesLerPagina(filmesFixture, &resposta) == 3);
  abrirPerfil(2);
  assert(!filmesAplicar(&resposta, antigo));
  reconstruirFonte(0, 0);
  assert(!nFiltro);
  abrirPerfil(1);
  assert(!filmesAplicar(&resposta, antigo));
  reconstruirFonte(0, 0);
  assert(!nFiltro);
  assert(filmesAplicar(&resposta, historicoPedido()));
  reconstruirFonte(0, 0);
  assert(nFiltro == 2 && ocorrencias(filme, NULL) == 1);
  free(resposta.titulos);
  puts("trakt_assistidos: PASS (ausente, sobreposição, filtros, série parcial, republicação e A–B–A)");
  return 0;
}
