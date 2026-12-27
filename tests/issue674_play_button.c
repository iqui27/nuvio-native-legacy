// #674: exercise real detail selection and focus with offline metadata workers.
#include "nvtmp.h"
#include "dados.h"
#include "rede.h"
#include <assert.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

int rede_pedir(const RedePedido *p, RedeResposta *r) {
  (void)p; memset(r, 0, sizeof *r); r->erro = REDE_INDISPONIVEL; return 0;
}
#include "../src/detail.c"

static void abrir(void) {
  HomeItem hi = {0}; hi.indice = 0; detail_abrir(&hi);
}
static void alvo(int t, int e) {
  int at, ae;
  assert(detail_ep_foco(&at, &ae) && at == t && ae == e);
}
static void ancora(int t, int e) {
  const CatEp *ep = cat_episodio(idx, epAbsoluto(epAncora));
  assert(ep && ep->temporada == t && ep->episodio == e);
  assert(foco.colunaLembrada[SEC_TEMPORADAS] == colTemp(temporada));
  assert(foco.colunaLembrada[SEC_EPISODIOS] == epAncora);
}
int main(void) {
  CatItem c = {0}; CatEp eps[20] = {{0}};
  char dir[NVT_MAX];
  nvt_set(dir, sizeof dir, "/nuvio-issue674-XXXXXX");
  assert(mkdtemp(dir)); assert(setenv("NUVIO_DADOS", dir, 1) == 0);
  assert(SDL_Init(SDL_INIT_TIMER) == 0);
  dados_iniciar(dir);
  strcpy(c.tipo, "series"); strcpy(c.titulo, "Series 674");
  strcpy(c.imdb, "tt0000674");
  c.temporadas[0] = 1; c.temporadas[1] = 2; c.nTemporadas = 2;
  cat_definir_tudo(&c, 1, NULL, 0);
  for (int i = 0; i < 20; i++) {
    eps[i].temporada = i / 10 + 1; eps[i].episodio = i % 10 + 1;
  }
  cat_definir_episodios(0, eps, 20);
  abrir(); alvo(1, 1); ancora(1, 1); // No history.

  // Watched marks only, no Trakt progress: S1E1..4 finished on this device
  // (or from Simkl), nothing unmarked. Play is S1E5, not S1E1.
  for (int i = 0; i < 4; i++)
    vistoep_definir(c.imdb, eps[i].temporada, eps[i].episodio, 1);
  abrir(); alvo(1, 5); ancora(1, 5);
  // Play's episode is kept between frames: a new mark must still move it.
  vistoep_definir(c.imdb, 1, 5, 1);
  abrir(); alvo(1, 6); ancora(1, 6);
  vistoep_esquecer();

  // History arrives after opening: S1 watched, S2E1..8 watched, next S2E9.
  for (int i = 0; i < 20; i++)
    vistoep_definir(c.imdb, eps[i].temporada, eps[i].episodio, i < 18);
  extras_teste_progresso(c.imdb, 18, 20, 2, 9);
  sincronizarEpisodioPadrao(); alvo(2, 9); ancora(2, 9);
  abrir(); alvo(2, 9); ancora(2, 9); // Local history also seeds reopening.

  // Browse another card deliberately; late history must preserve that choice.
  nivel = 1; foco.fileira = SEC_EPISODIOS; foco.coluna = 2;
  sincronizarEpisodioPadrao(); alvo(2, 3);
  assert(epEscolhido);
  // Back to the hero must play its advertised default, not the old row focus.
  nivel = 0; alvo(2, 9);

  // Fully watched starts at S1E1 even after browsing season 2.
  for (int i = 0; i < 20; i++)
    vistoep_definir(c.imdb, eps[i].temporada, eps[i].episodio, 1);
  extras_teste_progresso(c.imdb, 20, 20, 0, 0);
  abrir(); alvo(1, 1); ancora(1, 1);

  // A stray mark unmarked again past where the person is (Kaiju No. 8: S2E11
  // watched by mistake, then unmarked; S2E10 here, the last episode in this
  // list): S2E7, not the unmarked episode.
  vistoep_esquecer();
  extras_teste_progresso(c.imdb, 0, 20, 0, 0);
  for (int i = 0; i < 16; i++)
    vistoep_definir(c.imdb, eps[i].temporada, eps[i].episodio, 1);   // S1, S2E1..6
  vistoep_definir(c.imdb, 2, 10, 0);
  abrir(); alvo(2, 7); ancora(2, 7);
  // Unmarked inside a watched stretch still wins: S1E3 with S1E1..10, S2E1..6.
  vistoep_definir(c.imdb, 1, 3, 0);
  abrir(); alvo(1, 3); ancora(1, 3);
  for (int i = 0; i < 20; i++)
    vistoep_definir(c.imdb, eps[i].temporada, eps[i].episodio, 1);
  extras_teste_progresso(c.imdb, 20, 20, 0, 0);

  // Caught up on S2E6, with E7 and E8 still to air and E9, E10 without a date
  // (One-Punch Man S3): those are not out either, so Play starts over at S1E1.
  vistoep_esquecer();
  extras_teste_progresso(c.imdb, 0, 20, 0, 0);
  for (int i = 0; i < 16; i++)
    vistoep_definir(c.imdb, eps[i].temporada, eps[i].episodio, 1);
  strcpy(eps[16].dataIso, "2099-01-09T00:00:00.000Z");
  strcpy(eps[17].dataIso, "2099-01-16T00:00:00.000Z");
  cat_definir_episodios(0, eps, 20);
  abrir(); alvo(1, 1); ancora(1, 1);
  // E7 is out: S2E7. Watched too, E8 still holds back E9.
  strcpy(eps[16].dataIso, "2020-01-09T00:00:00.000Z");
  cat_definir_episodios(0, eps, 20);
  abrir(); alvo(2, 7); ancora(2, 7);
  vistoep_definir(c.imdb, 2, 7, 1);
  abrir(); alvo(1, 1); ancora(1, 1);
  // An episode with a past date is out, whatever comes before it.
  strcpy(eps[18].dataIso, "2020-01-23T00:00:00.000Z");
  cat_definir_episodios(0, eps, 20);
  abrir(); alvo(2, 9); ancora(2, 9);
  // Also with one without a date between it and the one still to air.
  strcpy(eps[19].dataIso, "2020-01-30T00:00:00.000Z");
  eps[18].dataIso[0] = 0;
  cat_definir_episodios(0, eps, 20);
  abrir(); alvo(2, 10); ancora(2, 10);
  // One without a date and none to air before it still comes first.
  eps[17].dataIso[0] = 0;
  strcpy(eps[18].dataIso, "2099-01-23T00:00:00.000Z");
  cat_definir_episodios(0, eps, 20);
  abrir(); alvo(2, 8); ancora(2, 8);
  // No dates at all: the next one, as before.
  for (int i = 16; i < 20; i++) eps[i].dataIso[0] = 0;
  cat_definir_episodios(0, eps, 20);
  abrir(); alvo(2, 8); ancora(2, 8);
  for (int i = 0; i < 20; i++)
    vistoep_definir(c.imdb, eps[i].temporada, eps[i].episodio, 1);
  extras_teste_progresso(c.imdb, 20, 20, 0, 0);

  // Resume still takes priority; use an unwatched, partially played episode.
  vistoep_definir(c.imdb, 2, 10, 0);
  c.progresso = 40; c.temporada = 2; c.episodio = 10;
  cat_definir_tudo(&c, 1, NULL, 0);
  cat_definir_episodios(0, eps, 20);
  abrir(); alvo(2, 10); ancora(2, 10);
  // A rewatch session wins over the title's old in-progress episode.
  assert(rewatch_iniciar(c.imdb, RW_ORIGEM_TITULO));
  abrir(); alvo(1, 1); ancora(1, 1);
  rewatch_parcial(c.imdb, 1, 4, 35);
  abrir(); alvo(1, 4); ancora(1, 4);
  rewatch_encerrar(c.imdb);

  // Each personal-server namespace preserves an explicit unwatched episode.
  const char *serverIds[] = {"jf:12345678.1", "em:12345678.1", "px:12345678.1"};
  for (int i = 0; i < 3; i++) {
    strcpy(c.imdb, serverIds[i]); c.progresso = 0;
    c.temporada = 2; c.episodio = 6;
    cat_definir_tudo(&c, 1, NULL, 0);
    cat_definir_episodios(0, eps, 20);
    abrir(); alvo(2, 6); ancora(2, 6);
  }
  puts("PASS #674: watched marks without Trakt, local/late history, hero target, manual focus, all watched, stray unmark, resume, rewatch, servers");
  return 0;
}
