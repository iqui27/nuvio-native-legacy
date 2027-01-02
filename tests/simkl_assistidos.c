// What Simkl says was watched, on the real Library: the Watched tab with and
// without Trakt, the sources, a title taken off, and one watched again.
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "trakt.h"

static TraktVisto doTrakt[4];
static int nTrakt;
static unsigned traktRev;
static unsigned traktRevisao(void) { return traktRev; }
static TraktVisto *traktLista(int *n) {
  TraktVisto *v = malloc(sizeof doTrakt);
  assert(v);
  memcpy(v, doTrakt, sizeof doTrakt);
  *n = nTrakt;
  return v;
}
#define trakt_vistos_revisao traktRevisao
#define trakt_vistos_snapshot traktLista
#include "../src/biblioteca.c"
#undef trakt_vistos_revisao
#undef trakt_vistos_snapshot
#include "../src/simkltit.h"
#include "../src/rewatch.h"

static void publicar(const CatItem *v, int n) {
  CatItem *c = malloc((size_t)(n + 1) * sizeof *c);
  assert(c);
  if (n) memcpy(c, v, (size_t)n * sizeof *c);
  cat_definir_tudo(c, n, NULL, 0);
  cat_quadro();
  free(c);
}
static CatItem item(const char *id, const char *tipo, const char *titulo) {
  CatItem c = {0};
  snprintf(c.imdb, sizeof c.imdb, "%s", id);
  snprintf(c.tipo, sizeof c.tipo, "%s", tipo);
  snprintf(c.titulo, sizeof c.titulo, "%s", titulo);
  return c;
}
static void simkl(const char *lib) {
  void *l = lib ? simkltit_montar(lib, NULL, 0) : NULL;
  assert(!lib || l);
  simkltit_publicar(l);
}
static int nRenovar;
static void renovar(void) { nRenovar++; }
static const CatItem *na(int i) {
  static CatItem tmp;
  assert(i < nFiltro);
  return itemFiltro(filtro[i], &tmp);
}
static int tem(const char *id) {
  int n = 0;
  for (int i = 0; i < nFiltro; i++) n += !strcmp(na(i)->imdb, id);
  return n;
}
static void refazer(int m, int o) { modo = m; origem = o; reconstruirFonte(0, 0); }

#define FILME(id, t, q) "{\"status\":\"completed\",\"last_watched_at\":\"" q "\",\"movie\":{\"title\":\"" t "\",\"year\":2001,\"ids\":{\"imdb\":\"" id "\"}}}"
#define SERIE(id, t, q, v, prox) "{\"status\":\"watching\",\"last_watched_at\":\"" q "\",\"watched_episodes_count\":" #v ",\"total_episodes_count\":8," \
  "\"not_aired_episodes_count\":0,\"next_to_watch\":" prox ",\"show\":{\"title\":\"" t "\",\"year\":2002,\"ids\":{\"imdb\":\"" id "\"}}}"
#define ANIMEF "{\"status\":\"completed\",\"anime_type\":\"movie\",\"last_watched_at\":\"2025-04-01T00:00:00Z\",\"show\":{\"title\":\"Anime film\",\"year\":2003,\"ids\":{\"imdb\":\"tt3000004\"}}}"
static const char LIB[] = "{\"movies\":[" FILME("tt3000001", "Film", "2025-01-01T00:00:00Z") "," FILME("tt3000002", "Both", "2025-06-01T00:00:00Z")
  "],\"shows\":[" SERIE("tt3000003", "Show", "2025-03-01T00:00:00Z", 8, "null") "," SERIE("tt3000005", "Behind", "2025-03-01T00:00:00Z", 7, "\"S01E08\"") "],\"anime\":[" ANIMEF "]}";

int main(void) {
  assert(SDL_Init(SDL_INIT_TIMER) == 0);
  perfis_invalidar_sessao();
  cat_historico_contexto("fixture", 1);
  biblioteca_abrir_sessao();
  serverFilter = -1;
  publicar(NULL, 0);

  // Not handed over (every other platform's test, and no Simkl): Trakt's alone.
  simkl(LIB);
  refazer(MODO_ASSISTIDOS, ORIG_TODAS);
  assert(!nFiltro && !contaModo[MODO_ASSISTIDOS]);

  cat_historico_reserva(simkltit_estado);
  biblioteca_vistos_simkl(&(BibVistosSimkl){ simkltit_vistos, simkltit_revisao, simkltit_revendo, cat_historico_estado_proprio, renovar });
  refazer(MODO_ASSISTIDOS, ORIG_TODAS);
  assert(nFiltro == 4 && contaModo[MODO_ASSISTIDOS] == 4 && !tem("tt3000005"));
  // The one watched last first.
  assert(!strcmp(na(0)->imdb, "tt3000002") && !strcmp(na(1)->imdb, "tt3000004"));
  assert(!strcmp(na(2)->imdb, "tt3000003") && !strcmp(na(3)->imdb, "tt3000001"));
  assert(!strcmp(na(2)->tipo, "series") && !strcmp(na(2)->titulo, "Show") && !strcmp(na(2)->meta, "2002") && na(2)->fontes == CAT_FONTE_SIMKL);
  assert(contaOrigem[ORIG_TODAS] == 4 && contaOrigem[ORIG_SIMKL] == 4 && !contaOrigem[ORIG_TRAKT] && !contaOrigem[ORIG_NUVIO]);
  tipo = TIPO_SERIE; refazer(MODO_ASSISTIDOS, ORIG_TODAS); assert(nFiltro == 1 && contaOrigem[ORIG_SIMKL] == 1);
  tipo = TIPO_FILME; refazer(MODO_ASSISTIDOS, ORIG_SIMKL); assert(nFiltro == 3);
  tipo = 0;
  puts("Simkl alone: ok");

  // Trakt too: one title in both, one of its own.
  snprintf(doTrakt[0].imdb, sizeof doTrakt[0].imdb, "tt3000002");
  snprintf(doTrakt[0].titulo, sizeof doTrakt[0].titulo, "Both, Trakt");
  snprintf(doTrakt[0].genero, sizeof doTrakt[0].genero, "Drama");
  snprintf(doTrakt[1].imdb, sizeof doTrakt[1].imdb, "tt3000009");
  snprintf(doTrakt[1].titulo, sizeof doTrakt[1].titulo, "Trakt's");
  nTrakt = 2; traktRev++;
  cat_historico_definir_id("tt3000002", "movie", 1);
  cat_historico_definir_id("tt3000009", "movie", 1);
  refazer(MODO_ASSISTIDOS, ORIG_TODAS);
  assert(nFiltro == 5 && tem("tt3000002") == 1);
  assert(contaOrigem[ORIG_TODAS] == 5 && contaOrigem[ORIG_SIMKL] == 4 && contaOrigem[ORIG_TRAKT] == 2);
  assert(!strcmp(na(0)->titulo, "Both, Trakt") && na(0)->fontes == (CAT_FONTE_TRAKT | CAT_FONTE_SIMKL) && !strcmp(na(0)->genero, "Drama"));
  refazer(MODO_ASSISTIDOS, ORIG_TRAKT); assert(nFiltro == 2 && contaModo[MODO_ASSISTIDOS] == 2 && tem("tt3000002") && tem("tt3000009"));
  refazer(MODO_ASSISTIDOS, ORIG_SIMKL); assert(nFiltro == 4 && !tem("tt3000009"));
  refazer(MODO_ASSISTIDOS, ORIG_NUVIO); assert(!nFiltro && !contaModo[MODO_ASSISTIDOS]);
  nTrakt = 0; traktRev++;
  cat_historico_definir_id("tt3000009", "movie", 0);
  puts("with Trakt: ok");

  // Titles the catalogue has: its card, once, under Simkl; the anime film as a
  // series too. Watched again, a show is in progress as well.
  CatItem v[3] = { item("tt3000001", "movie", "Card"), item("tt3000004", "series", "Anime card"), item("tt3000003:1:2", "series", "Again") };
  v[2].retomadoMs = 1756000000000; v[2].progresso = 40;   // after the 1st of March
  publicar(v, 3);
  refazer(MODO_ASSISTIDOS, ORIG_SIMKL);
  assert(nFiltro == 4 && tem("tt3000001") == 1 && tem("tt3000004") == 1 && contaOrigem[ORIG_SIMKL] == 4);
  assert(cat_visto(cat_item(0)) && !cat_visto_proprio(cat_item(0)));
  refazer(MODO_ANDAMENTO, ORIG_TODAS);
  assert(nFiltro == 1 && tem("tt3000003:1:2"));
  // Watched again: its card has the bar there, and the check in the other tabs.
  float fr = 0;
  v[2].restanteMin = 20; publicar(v, 3);
  const CatItem *rev = cat_item(2);
  assert(cat_visto(rev) && !bibCartaoVisto(rev) && bibProgressoFracao(rev, &fr) && fr > .39f && fr < .41f);
  assert(bibCartaoVisto(cat_item(0)));   // finished and not watched again
  modo = MODO_ASSISTIDOS; assert(bibCartaoVisto(rev) && !bibProgressoFracao(rev, &fr));
  modo = MODO_ANDAMENTO;
  // The position of its last episode, kept when it ended: finished.
  v[2].progresso = 100; publicar(v, 3);
  refazer(MODO_ANDAMENTO, ORIG_TODAS); assert(!nFiltro);
  refazer(MODO_ASSISTIDOS, ORIG_TODAS); assert(nFiltro == 4);
  v[2].progresso = 40; publicar(v, 3);
  // A rewatch started in the app, between two episodes.
  v[2].progresso = 0; publicar(v, 3);
  refazer(MODO_ANDAMENTO, ORIG_TODAS); assert(!nFiltro);
  assert(rewatch_iniciar("tt3000003", 0));
  refazer(MODO_ANDAMENTO, ORIG_TODAS); assert(nFiltro == 1 && !bibCartaoVisto(cat_item(2)) && !bibProgressoFracao(cat_item(2), &fr));
  // Just begun, or begun on another TV: nothing saved here about where it stopped.
  v[2].retomadoMs = 0; publicar(v, 3);
  refazer(MODO_ANDAMENTO, ORIG_TODAS); assert(nFiltro == 1 && tem("tt3000003:1:2"));
  refazer(MODO_ASSISTIDOS, ORIG_TODAS); assert(nFiltro == 4);
  rewatch_encerrar("tt3000003");
  refazer(MODO_ANDAMENTO, ORIG_TODAS); assert(!nFiltro);
  v[2].retomadoMs = 1756000000000; publicar(v, 3);
  refazer(MODO_ANDAMENTO, ORIG_TODAS); assert(!nFiltro);
  v[2].progresso = 40; publicar(v, 3);
  // Marked in the app itself: finished, as ever.
  cat_historico_definir_id("tt3000003", "series", 1);
  refazer(MODO_ANDAMENTO, ORIG_TODAS);
  assert(!nFiltro);
  puts("cards of the catalogue: ok");

  // The Nuvio account has it too: under both, with a card and without.
  for (int comCard = 1; comCard >= 0; comCard--) {
    if (!comCard) publicar(NULL, 0);
    refazer(MODO_ASSISTIDOS, ORIG_NUVIO);
    assert(nFiltro == 2 && contaOrigem[ORIG_NUVIO] == 2 && tem("tt3000002") && tem("tt3000003") + tem("tt3000003:1:2") == 1);
    refazer(MODO_ASSISTIDOS, ORIG_SIMKL);
    assert(nFiltro == 4 && contaOrigem[ORIG_NUVIO] == 2);
  }

  // Trakt knows only a part of the show: its answer has no date, and is no newer
  // word than Simkl's. What the person takes off is, also after that answer.
  simkl(LIB); publicar(NULL, 0);
  cat_historico_contexto("fixture", 2); cat_historico_contexto("fixture", 1);
  assert(cat_historico_definir_se_geracao("tt3000003", "series", 0, cat_historico_geracao()));
  assert(cat_historico_estado_id("tt3000003", "series") == 1 && cat_historico_estado_proprio("tt3000003", "series") == 0);
  assert(cat_historico_definir_se_geracao("tt3000005", "series", 0, cat_historico_geracao()) && !cat_historico_estado_id("tt3000005", "series"));
  refazer(MODO_ASSISTIDOS, ORIG_TODAS); assert(nFiltro == 4 && tem("tt3000003"));
  cat_historico_definir_id("tt3000003", "series", 0);
  refazer(MODO_ASSISTIDOS, ORIG_TODAS); assert(nFiltro == 3 && !tem("tt3000003"));
  puts("an undated answer of Trakt: ok");

  // An anime film and its show under one id, the show not finished, and only the
  // show has a card, under either type: the film is there, and opens as the film.
  simkl("{\"anime\":[" ANIMEF ",{\"status\":\"watching\",\"anime_type\":\"tv\",\"watched_episodes_count\":3,\"total_episodes_count\":12,"
        "\"show\":{\"title\":\"Its show\",\"year\":2002,\"ids\":{\"imdb\":\"tt3000004\"}}}]}");
  for (int i = 0; i < 2; i++) {
    CatItem s = item("tt3000004", i ? "anime" : "series", "Its show");
    publicar(&s, 1);
    refazer(MODO_ASSISTIDOS, ORIG_TODAS);
    assert(nFiltro == 1 && !strcmp(na(0)->titulo, "Anime film") && !strcmp(na(0)->tipo, "movie"));
    nCelulas = nFiltro;
    int idx = indiceDaCelula(0);
    assert(idx > 0 && !strcmp(cat_item(idx)->tipo, "movie") && !strcmp(cat_item(idx)->titulo, "Anime film"));
    refazer(MODO_ASSISTIDOS, ORIG_TODAS); assert(nFiltro == 1 && filtro[0] == idx);   // its own card now
  }
  puts("a film and a show under one id: ok");
  simkl(LIB); publicar(NULL, 0);
  cat_historico_contexto("fixture", 2); cat_historico_contexto("fixture", 1);

  // Marked not watched in the app: gone at once.
  publicar(NULL, 0);
  cat_historico_definir_id("tt3000001", "movie", 0);
  refazer(MODO_ASSISTIDOS, ORIG_TODAS);
  assert(!tem("tt3000001") && nFiltro == 3);
  // Simkl unlinked: only what the app knows by itself, and the open tab notices.
  unsigned antes = bibVistosRevisao();
  simkl(NULL);
  assert(bibVistosRevisao() != antes && bibVistosRev != bibVistosRevisao());
  refazer(MODO_ASSISTIDOS, ORIG_TODAS);
  assert(!nFiltro && cat_historico_estado_id("tt3000004", "movie") == -1);
  // The screen asks for what this app changed on Simkl each time it is entered.
  assert(!nRenovar);
  biblioteca_iniciar(); assert(nRenovar == 1);
  biblioteca_retomar(); assert(nRenovar == 2);
  puts("simkl_assistidos: ok");
  return 0;
}
