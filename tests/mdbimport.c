#include "mdbimport.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static unsigned long long ativa = 7;
unsigned long long mdblist_sync_geracao(void) { return ativa; }

// Paginas como as devolvidas pelo contrato de mdblist_sync_ler.
static MdbPagina biblioteca = {
  .json = "{\"movies\":[{\"movie\":{\"ids\":{\"imdb\":\"tt11\"}}},"
          "{\"imdb_id\":\"tt11\"},{\"ids\":{\"tmdb\":22}},"
          "{\"imdb\":\"tt33\",\"ids\":{\"imdb\":\"tt44\"}}],"
          "\"shows\":[{\"show\":{\"ids\":{\"imdb\":\"tt22\"}}}]}",
  .cursor = "proxima"
};
static MdbPagina playback = {
  .json = "[{\"type\":\"movie\",\"movie\":{\"ids\":{\"imdb\":\"tt11\"}},\"progress\":13.5},"
          "{\"type\":\"episode\",\"episode\":{\"season\":0,\"number\":2,\"ids\":{\"imdb\":\"tt99\"}},"
          "\"show\":{\"ids\":{\"imdb\":\"tt22\"}},\"progress\":44.02},"
          "{\"type\":\"episode\",\"episode\":{\"ids\":{\"imdb\":\"tt99\"}},\"progress\":50},"
          "{\"type\":\"movie\",\"movie\":{\"imdb\":\"tt44\"},\"progress\":100}]"
};

int main(void) {
  MdbCapacidades c = mdbimport_capacidades(MDB_FONTE_WETRAKR);
  assert(c.autorizacao == MDB_DESCONHECIDO && c.escrita == MDB_DESCONHECIDO);
  assert(c.biblioteca == MDB_DESCONHECIDO && c.retomada == MDB_DESCONHECIDO);
  c = mdbimport_capacidades(MDB_FONTE_MDBLIST);
  assert(c.autorizacao && c.escrita && c.biblioteca && c.retomada);

  MdbRegistro itens[4] = {{.tipo = MDB_LE_WATCHLIST, .midia = MDB_SERIE, .ids.imdb = "tt22"}};
  MdbSnapshot local = {.geracao = 7, .itens = itens, .total = 1, .capacidade = 4};
  MdbMudanca mudancas[4];
  MdbPrevia p = {.itens = mudancas, .capacidade = 4};
  assert(mdbimport_prever(MDB_FONTE_WETRAKR, 7, MDB_LE_WATCHLIST, &biblioteca, &local, &p) == MDB_RECUSADO);
  assert(mdbimport_prever(MDB_FONTE_MDBLIST, 7, MDB_LE_WATCHLIST, &biblioteca, &local, &p) == MDB_OK);
  assert(p.total == 2 && p.conflitos == 1 && p.ignorados == 2 && p.repetidos == 1);
  assert(!strcmp(biblioteca.cursor, "proxima") && local.total == 1 && !itens[0].valor);
  assert(mudancas[1].anterior == 0 && mdbimport_aplicar(&p, 1, 0, &local) == MDB_RECUSADO);
  assert(mdbimport_aplicar(&p, 0, 0, &local) == MDB_OK);
  assert(mdbimport_aplicar(&p, 0, 0, &local) == MDB_DUPLICADO);
  assert(mdbimport_aplicar(&p, 1, 1, &local) == MDB_OK && itens[0].valor == 1);

  // Falha parcial por falta de espaco. Repetir a pagina so oferece o item pendente.
  local.capacidade = 3;
  assert(mdbimport_prever(MDB_FONTE_MDBLIST, 7, MDB_LE_PLAYBACK, &playback, &local, &p) == MDB_OK);
  assert(p.total == 2 && p.ignorados == 2 && !p.conflitos);
  assert(mdbimport_aplicar(&p, 0, 0, &local) == MDB_OK && itens[2].valor == 1350);
  assert(mdbimport_aplicar(&p, 1, 0, &local) == MDB_CHEIO);
  local.capacidade = 4;
  assert(mdbimport_prever(MDB_FONTE_MDBLIST, 7, MDB_LE_PLAYBACK, &playback, &local, &p) == MDB_OK);
  assert(p.total == 1 && p.repetidos == 1);
  assert(mdbimport_aplicar(&p, 0, 0, &local) == MDB_OK);
  assert(itens[3].midia == MDB_EPISODIO && itens[3].temporada == 0 && itens[3].episodio == 2);
  assert(!strcmp(itens[3].ids.imdb, "tt22") && itens[3].valor == 4402);
  assert(mdbimport_prever(MDB_FONTE_MDBLIST, 7, MDB_LE_PLAYBACK, &playback, &local, &p) == MDB_OK);
  assert(!p.total && p.repetidos == 2);

  itens[2].valor = 9000;
  assert(mdbimport_prever(MDB_FONTE_MDBLIST, 7, MDB_LE_PLAYBACK, &playback, &local, &p) == MDB_OK);
  assert(p.conflitos == 1 && mudancas[0].anterior == 9000);
  itens[2].valor = 9100;
  assert(mdbimport_aplicar(&p, 0, 1, &local) == MDB_RECUSADO && itens[2].valor == 9100);
  ativa = 0;
  assert(mdbimport_aplicar(&p, 0, 1, &local) == MDB_SESSAO);
  ativa = 8;
  assert(mdbimport_aplicar(&p, 0, 1, &local) == MDB_SESSAO);
  assert(mdbimport_prever(MDB_FONTE_MDBLIST, 8, MDB_LE_PLAYBACK, &playback, &local, &p) == MDB_SESSAO);
  assert(!p.total && !p.geracao);

  MdbPagina dupla = {.json = "[{\"type\":\"movie\",\"movie\":{\"imdb\":\"tt11\"},\"progress\":91},"
                              "{\"type\":\"movie\",\"movie\":{\"imdb\":\"tt11\"},\"progress\":12}]"};
  MdbSnapshot novo = {.geracao = 8};
  assert(mdbimport_prever(MDB_FONTE_MDBLIST, 8, MDB_LE_PLAYBACK, &dupla, &novo, &p) == MDB_OK);
  assert(p.total == 1 && p.conflitos == 1 && mudancas[0].ambiguo);
  assert(mdbimport_aplicar(&p, 0, 1, &novo) == MDB_RECUSADO);
  p.capacidade = 1;
  assert(mdbimport_prever(MDB_FONTE_MDBLIST, 8, MDB_LE_PLAYBACK, &playback, &novo, &p) == MDB_CHEIO);
  assert(!p.total && !p.geracao);
  MdbPagina ruim = {.json = "["};
  assert(mdbimport_prever(MDB_FONTE_MDBLIST, 8, MDB_LE_PLAYBACK, &ruim, &novo, &p) == MDB_FORMATO);
  assert(!novo.total && local.total == 4);
  puts("PASS mdbimport");
}
