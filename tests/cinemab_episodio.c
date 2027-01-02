// CINEMA B: the Episodes row opens on Play's episode, also when the watched
// marks arrive after the page did. The hero asks for the next section's artwork
// early, and the row used to keep the column of that moment: One Piece showed
// S22E38 on the button and S22E1 in the row. No window, no network.
#include "nvtmp.h"
#include "dados.h"
#include <assert.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "../src/detail.c"

static Uint32 agora = 1000;
static void quadros(int n) {
  for (int i = 0; i < n; i++) {
    agora += 16;
    detail_atualizar(1.0f / 60.0f, agora);
    // What drawing the hero does (cbPreCarregar), without a window.
    cbConferirTitulo();
    if (cat_n_episodios(idx) > 0) (void)cbArteUrl(CB_EPI);
  }
}
static void desenhar(void) { cbConferirTitulo(); cbMontar(); cbEpSincronizar(); }   // cbIniciarQuadro, cbEpisodios
static void tecla(SDL_Keycode k) {
  SDL_Event e = {0};
  e.type = SDL_KEYDOWN; e.key.keysym.sym = k; detail_evento(&e);
  e.type = SDL_KEYUP; detail_evento(&e);
}
static void marcar(int ate) {   // the first `ate` episodes, 10 per season
  VistoPar p[64];
  for (int i = 0; i < ate; i++) p[i] = (VistoPar){ (short)(1 + i / 10), (short)(1 + i % 10) };
  vistoep_marcar_lote("tt0000999", p, ate, 1);
}
static void naFileira(int t, int e) {
  const CatEp *ep = cat_episodio(idx, epAbsoluto(foco.coluna));
  assert(nivel == 1 && foco.fileira == SEC_EPISODIOS && ep);
  printf("  row on S%dE%d, expected S%dE%d\n", ep->temporada, ep->episodio, t, e);
  assert(ep->temporada == t && ep->episodio == e);
}

int main(void) {
  static char dir[NVT_MAX];
  CatItem c = {0};
  CatEp eps[40] = {0};
  HomeItem h = {0};
  nvt_set(dir, sizeof dir, "/nuvio-cinemab-ep-XXXXXX");
  assert(mkdtemp(dir) && setenv("NUVIO_DADOS", dir, 1) == 0);
  dados_iniciar(dir);
  ajustes_dir(dir);
  snprintf(c.tipo, sizeof c.tipo, "series");
  snprintf(c.titulo, sizeof c.titulo, "Show");
  snprintf(c.imdb, sizeof c.imdb, "tt0000999");
  for (int i = 0; i < 4; i++) c.temporadas[c.nTemporadas++] = i + 1;
  for (int i = 0; i < 40; i++) { eps[i].temporada = 1 + i / 10; eps[i].episodio = 1 + i % 10; }
  cat_definir_tudo(&c, 1, NULL, 0);
  h.rect = (GfxRect){ 96, 160, 420, 260 }; h.titulo = c.titulo; h.meta = c.meta;
  detail_abrir(&h);
  quadros(20);
  assert(cbAtivo());
  cat_definir_episodios(0, eps, 40);
  quadros(20);
  marcar(3);
  quadros(20);
  marcar(26);
  quadros(20);
  { int t, e; assert(episodioPadrao(&t, &e, NULL) && t == 3 && e == 7); }
  tecla(SDLK_DOWN);
  quadros(20);
  naFileira(3, 7);

  // Now the person is in the row: what arrives later does not move it, and
  // neither does going up to the hero and down again.
  tecla(SDLK_RIGHT);
  quadros(20);
  marcar(33);
  quadros(20);
  naFileira(3, 8);
  tecla(SDLK_ESCAPE);
  quadros(20);
  assert(nivel == 0);
  tecla(SDLK_DOWN);
  quadros(20);
  naFileira(3, 8);

  // The show enters Continue watching with its page open: the page is the new
  // card's now, without episodes for some frames, and stays on the same episode.
  // The swap comes from another thread and may fall between updating and drawing:
  // that frame finds another title, or none, in the page's place.
  CatItem card = c, todos[4] = {{0}};
  snprintf(card.imdb, sizeof card.imdb, "tt0000999:3:9");
  for (int i = 0; i < 3; i++) {
    snprintf(todos[i].imdb, sizeof todos[i].imdb, "tt000010%d", i);
    snprintf(todos[i].tipo, sizeof todos[i].tipo, "movie");
  }
  todos[3] = c;
  for (int vez = 0; vez < 4; vez++) {
    if (vez == 2) cat_definir_tudo(todos, 4, NULL, 0);          // the page's title goes to the end
    else cat_trocar_continuar(&card, 1);
    if (vez == 1) cat_definir_tudo(NULL, 0, NULL, 0);           // in the middle of a swap
    desenhar();
    printf("  swap %d, drawn: section %d, expected %d\n", vez, cbSecao(), CB_EPI);
    assert(nivel == 1 && cbSecao() == CB_EPI);
    if (vez == 1) cat_definir_tudo(&card, 1, NULL, 0);
    quadros(3); desenhar();
    assert(nivel == 1 && cbSecao() == CB_EPI && !cat_n_episodios(idx));
    cat_definir_episodios(idx, eps, 40);
    quadros(3); desenhar();
    assert(cbSecao() == CB_EPI);
    naFileira(3, 8);
  }
  // Opened again from another place, with the other id, it starts over.
  cat_definir_tudo(&c, 1, NULL, 0);
  detail_abrir(&h);
  quadros(3);
  assert(!nivel && !cbAt);
  puts("cinemab_episodio ok");
  fflush(stdout);
  _exit(0);   // the page's own threads may still be waiting for the network
}
