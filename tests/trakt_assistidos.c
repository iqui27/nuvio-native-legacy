// Integra o importador, a publicação do catálogo e a grade real da Biblioteca.
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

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

static int semSobreposto;
static const char filmesSemSobreposto[] =
  "[{\"last_watched_at\":\"2026-12-01T00:00:00.000Z\",\"movie\":{\"title\":\"Filme ausente\","
  "\"year\":2020,\"genres\":[\"drama\",\"action\"],\"ids\":{\"imdb\":\"tt1000001\"}}}]";

// O único transporte chamado neste ensaio. Respostas determinísticas, sem rede.
char *trakt_assistidos_baixar(const char *url, int segundos, const char *const *cab,
                              int *status, int *retry) {
  (void)segundos;
  (void)cab;
  if (retry) *retry = 0;
  *status = 200;
  const char *resp = "[]";
  if (strstr(url, "/sync/watched/movies") && strstr(url, "page=1&"))
    resp = semSobreposto ? filmesSemSobreposto : filmesFixture;
  if (strstr(url, "/sync/watched/shows") && strstr(url, "page=1&")) resp = seriesFixture;
  if (strstr(url, "/shows/tt2000001/progress"))
    resp = "{\"aired\":4,\"completed\":1,\"next_episode\":{\"season\":1,\"number\":2}}";
  if (strstr(url, "/shows/tt2000002/progress"))
    resp = "{\"aired\":4,\"completed\":4,\"next_episode\":null}";
  return strdup(resp);
}
#define rede_baixar_st_retry trakt_assistidos_baixar
#include "../src/trakt.c"
#undef rede_baixar_st_retry
#include "../src/biblioteca.c"

static void publicarGenero(const char *id, const char *nome, const char *genero) {
  CatItem item = {0};
  snprintf(item.imdb, sizeof item.imdb, "%s", id);
  snprintf(item.tipo, sizeof item.tipo, "%s", "movie");
  snprintf(item.titulo, sizeof item.titulo, "%s", nome);
  if (genero) snprintf(item.genero, sizeof item.genero, "%s", genero);
  cat_definir_tudo(&item, 1, NULL, 0);
  cat_quadro();
}
static void publicar(const char *id, const char *nome) {
  publicarGenero(id, nome, NULL);
}
static void publicarCheio(int emFileiras) {
  CatItem *v = calloc((size_t)CAT_MAX, sizeof *v);
  CatFileira *fs = NULL;
  int nFs = 0;
  assert(v);
  for (int i = 0; i < CAT_MAX; i++) {
    snprintf(v[i].imdb, sizeof v[i].imdb, "tt9%05d", i);
    snprintf(v[i].tipo, sizeof v[i].tipo, "movie");
    snprintf(v[i].titulo, sizeof v[i].titulo, "Carga %d", i);
  }
  if (emFileiras) {
    int porFileira = CAT_MAX / CAT_FIL_MAX;
    fs = calloc((size_t)CAT_FIL_MAX, sizeof *fs);
    assert(fs);
    nFs = CAT_FIL_MAX;
    for (int r = 0; r < nFs; r++) {
      snprintf(fs[r].chave, sizeof fs[r].chave, "fixture_%d", r);
      snprintf(fs[r].titulo, sizeof fs[r].titulo, "Carga %d", r);
      snprintf(fs[r].tipo, sizeof fs[r].tipo, "movie");
      fs[r].ini = r * porFileira;
      fs[r].n = r + 1 == nFs ? CAT_MAX - fs[r].ini : porFileira;
    }
  }
  cat_definir_tudo(v, CAT_MAX, fs, nFs);
  free(fs);
  free(v);
  cat_quadro();
}
static void catalogoVazio(void) {
  cat_definir_tudo(NULL, 0, NULL, 0);
  cat_quadro();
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
static int abrirCelulaComOk(int i) {
  SDL_Event ev;
  int idx = -1;
  focarCelula(i);
  memset(&ev, 0, sizeof ev);
  ev.type = SDL_KEYDOWN;
  ev.key.keysym.sym = SDLK_RETURN;
  biblioteca_evento_(&ev);
  ev.type = SDL_KEYUP;
  biblioteca_evento_(&ev);
  assert(biblioteca_pediu_abrir(&idx));
  return idx;
}
static void abrirDetalheIndice(int idx) {
  const CatItem *ci = cat_item(idx);
  HomeItem hi;
  assert(ci);
  memset(&hi, 0, sizeof hi);
  hi.indice = idx;
  hi.arte = ci->poster[0] ? ci->poster : ci->backdrop;
  hi.titulo = ci->titulo;
  hi.genero = ci->genero;
  hi.meta = ci->meta;
  detail_abrir(&hi);
  assert(detail_aberto());
  assert(detail_indice() == idx);
}
static void voltarDetalhe(void) {
  SDL_Event ev;
  memset(&ev, 0, sizeof ev);
  ev.type = SDL_KEYDOWN;
  ev.key.keysym.sym = SDLK_ESCAPE;
  detail_evento(&ev);
  ev.type = SDL_KEYUP;
  detail_evento(&ev);
  detail_atualizar(0.016f, SDL_GetTicks());
  assert(!detail_aberto());
}
static void assertOriginaisAcessiveis(int extras) {
  assert(cat_n() == CAT_MAX + extras);
  for (int i = 0; i < CAT_MAX; i++) {
    char esperado[32];
    const CatItem *ci;
    snprintf(esperado, sizeof esperado, "tt9%05d", i);
    ci = cat_item(i);
    assert(ci && !strcmp(ci->imdb, esperado));
  }
}
static void assertFileirasInteiras(void) {
  int total = 0;
  assert(cat_n_fileiras() == CAT_FIL_MAX);
  for (int r = 0; r < CAT_FIL_MAX; r++) {
    const CatFileira *f = cat_fileira(r);
    assert(f);
    total += f->n;
  }
  assert(total == CAT_MAX);
  assert(cat_fileira(CAT_FIL_MAX - 1)->n == CAT_MAX / CAT_FIL_MAX);
}
static void assertFocoEm(const char *id) {
  int i = celulaEmFoco();
  CatItem tmp;
  const CatItem *ci;
  assert(i >= 0 && i < nFiltro);
  ci = itemFiltro(filtro[i], &tmp);
  assert(ci && !strcmp(ci->imdb, id));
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
  assert(SDL_Init(SDL_INIT_TIMER) == 0);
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

  // Caso: a reconstrução preserva a identidade focada, não só a coordenada.
  int celulaCompleta = celulaPorId(completa);
  assert(celulaCompleta >= 0);
  focarCelula(celulaCompleta);
  assert(indiceDaCelula(celulaCompleta) >= 0);
  reconstruirFonte(0, 1);
  assertFocoEm(completa);
  puts("caso identidade do título após reordenar: PASS");

  origem = ORIG_TRAKT;
  generoSel = 3; // Ação: segundo gênero do filme ausente.
  reconstruirFonte(0, 0);
  assert(nFiltro == 1 && ocorrencias(filme, NULL) == 1);
  generoSel = 0;
  publicar("tt7000000", "Republicação");
  reconstruirFonte(0, 1);
  assert(nFiltro == 3 && ocorrencias(filme, NULL) == 1);
  assert(ocorrencias(sobreposto, NULL) == 1);
  publicarGenero(filme, "Ficha após republicação", "Filme");
  reconstruirFonte(0, 1);
  assert(nFiltro == 3 && ocorrencias(filme, "Ficha após republicação") == 1);

  // Caso: a ficha incompleta ("Filme" como gênero) não esconde o gênero
  // importado do histórico nem na grade nem na contagem do modo.
  origem = ORIG_TRAKT;
  generoSel = 3; // Ação: segundo gênero do filme ausente.
  reconstruirFonte(0, 0);
  assert(nFiltro == 1 && contaModo[MODO_ASSISTIDOS] == 1);
  assert(ocorrencias(filme, "Ficha após republicação") == 1);
  puts("caso gênero com ficha importada incompleta: PASS");
  generoSel = 0;
  origem = ORIG_TODAS;

  // Caso: uma resposta completa sem o filme reconcilia a projeção importada.
  semSobreposto = 1;
  carregarFilmesVistos(cab, historicoPedido());
  reconstruirFonte(0, 1);
  assert(ocorrencias(filme, NULL) == 1);
  assert(!ocorrencias(sobreposto, NULL));
  puts("caso removido do Trakt em Assistidos: PASS");

  // Caso: o OK no importado abre com catálogo vazio e no teto CAT_MAX.
  catalogoVazio();
  reconstruirFonte(0, 1);
  int celulaFilme = celulaPorId(filme);
  assert(celulaFilme >= 0);
  int idxVazio = indiceDaCelula(celulaFilme);
  assert(idxVazio >= 0 && cat_indice_por_imdb(filme) == idxVazio);
  puts("caso abrir importado com catálogo vazio: PASS");

  publicarCheio(0);
  reconstruirFonte(0, 1);
  celulaCompleta = celulaPorId(completa);
  assert(celulaCompleta >= 0);
  int idxCheio = abrirCelulaComOk(celulaCompleta);
  const CatItem *aberto = cat_item(idxCheio);
  assert(idxCheio == CAT_MAX && cat_n() == CAT_MAX + 1);
  assert(aberto && !strcmp(aberto->imdb, completa));
  assertOriginaisAcessiveis(1);

  // A ficha real abre nesse índice. A lista sintética já está publicada para
  // que o carregador de episódios não precise de rede no ensaio offline.
  { CatEp ep = {0};
    ep.temporada = ep.episodio = 1;
    snprintf(ep.nome, sizeof ep.nome, "Episódio sintético");
    cat_definir_episodios(idxCheio, &ep, 1);
    assert(cat_n_episodios(idxCheio) == 1);
    assert(cat_episodio(idxCheio, 0) && cat_episodio(idxCheio, 0)->episodio == 1); }
  abrirDetalheIndice(idxCheio);
  voltarDetalhe();

  // Voltar da ficha e deixar a grade se reconstruir não altera o catálogo.
  // O item passa da projeção Trakt para a entrada real sem duplicar; repetir
  // o OK reabre o mesmo índice manual em vez de acrescentar ou expulsar alguém.
  reconstruirFonte(0, 1);
  assert(ocorrencias(completa, NULL) == 1);
  celulaCompleta = celulaPorId(completa);
  assert(celulaCompleta >= 0);
  assert(abrirCelulaComOk(celulaCompleta) == idxCheio);
  abrirDetalheIndice(idxCheio);
  voltarDetalhe();
  assert(cat_n() == CAT_MAX + 1);
  assertOriginaisAcessiveis(1);

  // Com até a última posição em fileiras, a cauda manual continua fora das
  // janelas: as 2.000 referências originais e os limites das fileiras ficam
  // byte a byte na mesma identidade de índice.
  publicarCheio(1);
  reconstruirFonte(0, 1);
  celulaCompleta = celulaPorId(completa);
  assert(celulaCompleta >= 0);
  idxCheio = abrirCelulaComOk(celulaCompleta);
  aberto = cat_item(idxCheio);
  assert(idxCheio == CAT_MAX && cat_n() == CAT_MAX + 1);
  assert(aberto && !strcmp(aberto->imdb, completa));
  assertOriginaisAcessiveis(1);
  assertFileirasInteiras();
  { CatEp ep = {0};
    ep.temporada = ep.episodio = 1;
    snprintf(ep.nome, sizeof ep.nome, "Episódio sintético");
    cat_definir_episodios(idxCheio, &ep, 1); }
  abrirDetalheIndice(idxCheio);
  voltarDetalhe();
  reconstruirFonte(0, 1);
  assert(ocorrencias(completa, NULL) == 1);
  celulaCompleta = celulaPorId(completa);
  assert(celulaCompleta >= 0);
  assert(abrirCelulaComOk(celulaCompleta) == idxCheio);
  abrirDetalheIndice(idxCheio);
  voltarDetalhe();
  assertOriginaisAcessiveis(1);
  assertFileirasInteiras();
  assert(cat_n_episodios(idxCheio) == 1);
  assert(cat_episodio(idxCheio, 0) && cat_episodio(idxCheio, 0)->episodio == 1);
  puts("caso abrir-voltar-repetir importado no limite CAT_MAX sem expulsão: PASS");

  catalogoVazio();
  FilmesVistos resposta = {0};
  assert(filmesLerPagina(filmesFixture, &resposta) == 3);
  abrirPerfil(2);
  assert(!filmesAplicar(&resposta, antigo, 0));
  reconstruirFonte(0, 0);
  assert(!nFiltro);
  abrirPerfil(1);
  assert(!filmesAplicar(&resposta, antigo, 0));
  reconstruirFonte(0, 0);
  assert(!nFiltro);
  assert(filmesAplicar(&resposta, historicoPedido(), 0));
  reconstruirFonte(0, 0);
  assert(nFiltro == 2 && ocorrencias(filme, NULL) == 1);
  free(resposta.titulos);
  puts("trakt_assistidos: PASS (ausente, sobreposição, filtros, série parcial, republicação, regressões e A–B–A)");
  return 0;
}
