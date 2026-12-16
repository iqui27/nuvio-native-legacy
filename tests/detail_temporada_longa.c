// Temporada com mais de 240 episodios (novela diaria): a fileira tem de
// mostrar todos, e o foco tem de chegar ao ultimo.
#include "nvtmp.h"
#include "dados.h"
#include <assert.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>

#include "../src/detail.c"

#define N_EPS 1500

int main(void) {
  static CatEp eps[N_EPS];
  char dir[NVT_MAX];
  CatItem c;
  int i;

  nvt_set(dir, sizeof dir, "/nuvio-detail-longa-XXXXXX");
  assert(mkdtemp(dir));
  assert(setenv("NUVIO_DADOS", dir, 1) == 0);
  dados_iniciar(dir);
  ajustes_dir(dir);

  memset(&c, 0, sizeof c);
  snprintf(c.tipo, sizeof c.tipo, "series");
  snprintf(c.titulo, sizeof c.titulo, "Novela");
  snprintf(c.imdb, sizeof c.imdb, "tt0000240");
  c.temporadas[0] = 1; c.nTemporadas = 1;
  cat_definir_tudo(&c, 1, NULL, 0); idx = 0;
  for (i = 0; i < N_EPS; i++) {
    eps[i].temporada = 1;
    eps[i].episodio = i + 1;
  }
  cat_definir_episodios(0, eps, N_EPS);

  assert(epVisiveis() == N_EPS);
  assert(secaoN(SEC_EPISODIOS) == N_EPS && "a fileira corta a temporada");

  aberto = 1; saindo = 0; nivel = 1;
  anim_politica_reduzida = 1;
  foco.fileira = SEC_EPISODIOS; foco.coluna = N_EPS - 1;
  foco.nColunas[SEC_EPISODIOS] = secaoN(SEC_EPISODIOS);
  detail_atualizar(1.0f / 60.0f, 1000);
  assert(animFoco[SEC_EPISODIOS][N_EPS - 1] == 1.0f);

  // O indice da temporada e guardado: tem de acompanhar a troca de temporada
  // e cada reescrita dos episodios, mesmo com a MESMA contagem.
  assert(xItem(SEC_EPISODIOS, N_EPS - 1) - xItem(SEC_EPISODIOS, N_EPS - 2) == epCardPasso());
  c.temporadas[1] = 2; c.nTemporadas = 2;
  cat_definir_tudo(&c, 1, NULL, 0);
  for (i = 0; i < N_EPS; i++) {
    eps[i].temporada = i < 1000 ? 1 : 2;
    eps[i].episodio = i < 1000 ? i + 1 : i - 999;
  }
  cat_definir_episodios(0, eps, N_EPS);
  temporada = 0;
  assert(epVisiveis() == 1000 && epAbsoluto(999) == 999 && epAbsoluto(1000) == -1);
  temporada = 1;
  assert(epVisiveis() == 500 && epAbsoluto(0) == 1000 && epAbsoluto(-1) == -1);
  assert(!notasCatDisponiveis());
  eps[1000].temporada = 1; eps[1000].nota = 80;
  cat_definir_episodios(0, eps, N_EPS);
  assert(epVisiveis() == 499 && epAbsoluto(0) == 1001);
  assert(notasCatDisponiveis());

  puts("detail temporada longa: PASS");
  return 0;
}
