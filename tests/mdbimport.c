#include "mdbimport.h"
#include "aiojson.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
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

static struct {
  const char *cursor, *json, *proximo;
  MdbResultado erro;
  int trocar;
} respostas[MDB_IMPORT_MAX_PAGINAS];
static size_t chamadas, limpezas;

MdbResultado mdblist_sync_ler(unsigned long long ger, MdbLeitura tipo, const char *since,
                             const char *cursor, unsigned limite, MdbPagina *out) {
  assert(ger == ativa && tipo == MDB_LE_WATCHLIST && !since && !limite);
  assert(chamadas < MDB_IMPORT_MAX_PAGINAS);
  size_t i = chamadas++;
  assert(!strcmp(cursor ? cursor : "", respostas[i].cursor));
  if (respostas[i].trocar) ativa++;
  if (respostas[i].erro.estado) return respostas[i].erro;
  out->json = strdup(respostas[i].json);
  assert(out->json);
  strcpy(out->cursor, respostas[i].proximo);
  return (MdbResultado){.http = 200};
}

void mdblist_pagina_limpar(MdbPagina *pagina) {
  free(pagina->json);
  *pagina = (MdbPagina){0};
  limpezas++;
}

static MdbResultado ler(MdbSnapshot *local, MdbPrevia *p, size_t esperado) {
  chamadas = limpezas = 0;
  MdbMudanca antes;
  memcpy(&antes, p->itens, sizeof antes);
  MdbResultado r = mdbimport_watchlist(MDB_FONTE_MDBLIST, local->geracao, local, p);
  assert(chamadas == esperado && limpezas == chamadas);
  assert(local->total == 2 && local->itens[0].valor == 1 && !local->itens[1].valor);
  if (r.estado != MDB_OK) {
    assert(!p->total && !p->geracao && !p->ignorados && !p->repetidos && !p->conflitos);
    assert(!memcmp(&antes, p->itens, sizeof antes));
  }
  return r;
}

static void paginacao(void) {
  MdbRegistro itens[] = {
    {.tipo = MDB_LE_WATCHLIST, .ids.imdb = "tt11", .valor = 1},
    {.tipo = MDB_LE_WATCHLIST, .midia = MDB_SERIE, .ids.imdb = "tt22"}
  };
  MdbSnapshot local = {.geracao = ativa, .itens = itens, .total = 2, .capacidade = 2};
  MdbMudanca mudancas[3] = {0};
  MdbPrevia p = {.itens = mudancas, .capacidade = 3};
  respostas[0].cursor = "";
  respostas[0].json = biblioteca.json;
  respostas[0].proximo = "a";
  respostas[1].cursor = "a";
  respostas[1].json = "{\"movies\":[{\"imdb\":\"tt11\"},{\"imdb\":\"tt55\"}],"
                      "\"shows\":[{\"imdb\":\"tt22\"}]}";
  respostas[1].proximo = "";
  respostas[1].erro = (MdbResultado){MDB_AGUARDAR, 429, 12345};
  MdbResultado r = ler(&local, &p, 2);
  assert(r.estado == MDB_AGUARDAR && r.http == 429 && r.tentar_em == 12345);
  respostas[1].erro = (MdbResultado){.estado = MDB_REDE};
  assert(ler(&local, &p, 2).estado == MDB_REDE);
  respostas[1].erro = (MdbResultado){0};
  assert(ler(&local, &p, 2).estado == MDB_OK);
  assert(p.total == 2 && p.repetidos == 4 && p.conflitos == 1 && p.ignorados == 2);
  assert(p.geracao == ativa && mudancas[0].anterior == 0 && !strcmp(mudancas[0].remoto.ids.imdb, "tt22"));
  assert(!strcmp(mudancas[1].remoto.ids.imdb, "tt55"));
  assert(mdbimport_aplicar(&p, 0, 0, &local) == MDB_RECUSADO);
  p.capacidade = 2;
  assert(ler(&local, &p, 2).estado == MDB_CHEIO);
  p.capacidade = 3;
  respostas[1].trocar = 1;
  assert(ler(&local, &p, 2).estado == MDB_SESSAO);
  assert(ler(&local, &p, 0).estado == MDB_SESSAO);
  local.geracao = ativa;
  respostas[1].trocar = 0;
  respostas[1].json = "{}";
  assert(ler(&local, &p, 2).estado == MDB_FORMATO);
  respostas[1].json = biblioteca.json;
  respostas[1].proximo = "b";
  respostas[2].cursor = "b";
  respostas[2].json = biblioteca.json;
  respostas[2].proximo = "a";
  assert(ler(&local, &p, 3).estado == MDB_FORMATO);

  char cursores[MDB_IMPORT_MAX_PAGINAS + 1][16] = {0};
  for (int i = 0; i < MDB_IMPORT_MAX_PAGINAS; i++) {
    snprintf(cursores[i+1], sizeof cursores[i+1], "%d", i);
    respostas[i].cursor = cursores[i];
    respostas[i].json = "{\"movies\":[]}";
    respostas[i].proximo = cursores[i+1];
  }
  assert(ler(&local, &p, MDB_IMPORT_MAX_PAGINAS).estado == MDB_CHEIO);
  respostas[MDB_IMPORT_MAX_PAGINAS-1].proximo = "";
  assert(ler(&local, &p, MDB_IMPORT_MAX_PAGINAS).estado == MDB_OK && !p.total);
}

static void planejamentoWeTrakr(void) {
  const char json[] =
      "[{\"type\":\"movie\",\"id\":126,\"ids\":{\"tmdb\":155,\"imdb\":\"tt0468569\"},\"status\":\"planning\"},"
      "{\"type\":\"show\",\"ids\":{\"imdb\":\"tt0903747\"},\"status\":\"planning\"},"
      "{\"type\":\"episode\",\"ids\":{\"imdb\":\"tt11\"},\"status\":\"planning\"},"
      "{\"type\":\"movie\",\"ids\":{\"imdb\":\"tt11\"},\"status\":\"watched\"},"
      "{\"type\":\"show\",\"ids\":{\"tmdb\":123},\"status\":\"planning\"},"
      "{\"type\":\"movie\",\"imdb\":\"tt12\",\"ids\":{\"imdb\":\"tt11\"},\"status\":\"planning\"},"
      "{\"type\":\"movie\\u0000x\",\"ids\":{\"imdb\":\"tt11\"},\"status\":\"planning\"}]";
  AioJsonArena arena = {0};
  AioJsonDoc doc;
  assert(aiojson_arena_init(&arena, AIOJSON_DEFAULT_ARENA_CAP));
  assert(aiojson_parse(&arena, json, strlen(json), &doc) == AIOJSON_OK);
  const AioJsonElem *e = doc.root->u.arr.first;
  MdbRegistro r;
  assert(mdbimport_wetrakr_planejado(e->val, &r));
  assert(r.tipo == MDB_LE_WATCHLIST && r.valor == 1 && r.midia == MDB_FILME);
  assert(!strcmp(r.ids.imdb, "tt0468569"));
  e = e->next;
  assert(mdbimport_wetrakr_planejado(e->val, &r));
  assert(r.midia == MDB_SERIE && !strcmp(r.ids.imdb, "tt0903747"));
  for (e = e->next; e; e = e->next) {
    assert(!mdbimport_wetrakr_planejado(e->val, &r));
    assert(r.midia == MDB_SERIE && !strcmp(r.ids.imdb, "tt0903747"));
  }
  aiojson_arena_free(&arena);
}

typedef struct {
  unsigned long long geracao;
  int chamadas, trocar, ciclo;
  const char *segunda;
} WeFixture;

static unsigned long long sessaoWe(void *ctx) {
  return ((WeFixture *)ctx)->geracao;
}

static MdbResultado lerWe(void *ctx, unsigned long long geracao, const char *caminho,
                          const char *after, MdbPagina *pagina) {
  WeFixture *f = ctx;
  assert(geracao == f->geracao);
  assert(!strcmp(caminho, "/sync/tracking/planning/all?compact=true"));
  f->chamadas++;
  if (!after) {
    pagina->json = strdup("[{\"type\":\"movie\",\"ids\":{\"imdb\":\"tt11\"},\"status\":\"planning\"}]");
    strcpy(pagina->cursor, "opaco+/=");
  } else {
    assert(!strcmp(after, "opaco+/="));
    if (!f->segunda) return (MdbResultado){.estado = MDB_HTTP, .http = 503};
    pagina->json = strdup(f->segunda);
    if (f->ciclo) strcpy(pagina->cursor, after);
    if (f->trocar) f->geracao++;
  }
  assert(pagina->json);
  return (MdbResultado){.http = 200};
}

static void previaWeTrakr(void) {
  WeFixture f = {.geracao = 42};
  WeTrakrCliente cliente = {&f, sessaoWe, lerWe};
  MdbRegistro item = {.tipo = MDB_LE_WATCHLIST, .midia = MDB_SERIE, .ids.imdb = "tt22"};
  MdbSnapshot local = {.geracao = 42, .itens = &item, .total = 1, .capacidade = 1};
  MdbMudanca itens[2] = {{.anterior = 123}};
  MdbPrevia p = {.itens = itens, .capacidade = 2};
  MdbResultado r = mdbimport_wetrakr_planning(&cliente, &local, &p);
  assert(r.estado == MDB_HTTP && r.http == 503 && f.chamadas == 2);
  assert(!p.total && !p.geracao && itens[0].anterior == 123);
  f.segunda = "{}";
  assert(mdbimport_wetrakr_planning(&cliente, &local, &p).estado == MDB_FORMATO);
  f.segunda = "[{\"type\":\"movie\",\"ids\":{\"imdb\":\"tt11\"},\"status\":\"planning\"},"
              "{\"type\":\"show\",\"ids\":{\"imdb\":\"tt22\"},\"status\":\"planning\"},"
              "{\"type\":\"episode\",\"ids\":{\"imdb\":\"tt33\"},\"status\":\"planning\"}]";
  f.ciclo = 1;
  assert(mdbimport_wetrakr_planning(&cliente, &local, &p).estado == MDB_FORMATO);
  f.ciclo = 0;
  p.capacidade = 1;
  assert(mdbimport_wetrakr_planning(&cliente, &local, &p).estado == MDB_CHEIO);
  assert(!p.total && !p.geracao && itens[0].anterior == 123);
  p.capacidade = 2;
  assert(mdbimport_wetrakr_planning(&cliente, &local, &p).estado == MDB_OK);
  assert(p.fonte == MDB_FONTE_WETRAKR && p.geracao == 42 && p.total == 2);
  assert(p.repetidos == 1 && p.ignorados == 1 && p.conflitos == 1);
  assert(itens[0].anterior == -1 && !strcmp(itens[0].remoto.ids.imdb, "tt11"));
  assert(itens[1].anterior == 0 && itens[1].remoto.midia == MDB_SERIE);
  ativa = 42; // Mesmo numero de geracao em outro provedor.
  assert(mdbimport_aplicar(&p, 1, 1, &local) == MDB_RECUSADO && !item.valor);
  ativa = 7;
  f.trocar = 1;
  f.chamadas = 0;
  assert(mdbimport_wetrakr_planning(&cliente, &local, &p).estado == MDB_SESSAO);
  assert(!p.total && !p.geracao && !p.repetidos);
  f.geracao = 0;
  assert(mdbimport_wetrakr_planning(&cliente, &local, &p).estado == MDB_SESSAO);
  assert(f.chamadas == 2);
}

static MdbResultado lerRetomadasWe(void *ctx, unsigned long long geracao, const char *caminho,
                                   const char *after, MdbPagina *pagina) {
  WeFixture *f = ctx;
  assert(geracao == f->geracao);
  f->chamadas++;
  if (!strcmp(caminho, "/sync/tracking/playing/movies?compact=true")) {
    assert(!after);
    pagina->json = strdup("[{\"type\":\"movie\",\"ids\":{\"imdb\":\"tt11\"},"
                          "\"playback\":{\"status\":\"paused\",\"progress_percent\":13.5}},"
                          "{\"type\":\"movie\",\"ids\":{\"imdb\":\"tt22\"},"
                          "\"playback\":{\"status\":\"playing\",\"progress_percent\":100}}]");
  } else {
    assert(!strcmp(caminho, "/sync/tracking/playing/episodes?compact=true"));
    if (!after) {
      pagina->json = strdup("[{\"type\":\"episode\",\"ids\":{\"imdb\":\"tt99\"},"
                            "\"show_ids\":{\"imdb\":\"tt22\"},\"season_number\":0,\"number\":1,"
                            "\"playback\":{\"status\":\"playing\",\"progress_percent\":44.01}},"
                            "{\"type\":\"episode\",\"ids\":{\"imdb\":\"tt98\"},"
                            "\"season_number\":0,\"number\":2,"
                            "\"playback\":{\"status\":\"paused\",\"progress_percent\":20}}]");
      strcpy(pagina->cursor, "ep+/=");
    } else {
      assert(!strcmp(after, "ep+/="));
      if (!f->segunda) return (MdbResultado){.estado = MDB_HTTP, .http = 503};
      pagina->json = strdup(f->segunda);
      if (f->trocar) f->geracao = 0;
    }
  }
  assert(pagina->json);
  return (MdbResultado){.http = 200};
}

static void retomadasWeTrakr(void) {
  WeFixture f = {.geracao = 7};
  WeTrakrCliente cliente = {&f, sessaoWe, lerRetomadasWe};
  MdbRegistro filme = {.tipo = MDB_LE_PLAYBACK, .midia = MDB_FILME, .ids.imdb = "tt11", .valor = 500};
  MdbSnapshot local = {.geracao = 7, .itens = &filme, .total = 1, .capacidade = 1};
  MdbMudanca itens[2] = {{.anterior = 123}};
  MdbPrevia p = {.itens = itens, .capacidade = 2};
  MdbResultado r = mdbimport_wetrakr_retomadas(&cliente, &local, &p);
  assert(r.estado == MDB_HTTP && r.http == 503 && f.chamadas == 3);
  assert(!p.total && !p.geracao && itens[0].anterior == 123);
  f.segunda = "[]";
  assert(mdbimport_wetrakr_retomadas(&cliente, &local, &p).estado == MDB_OK);
  assert(p.fonte == MDB_FONTE_WETRAKR && p.geracao == 7 && p.total == 2);
  assert(p.ignorados == 2 && p.conflitos == 1);
  assert(itens[0].anterior == 500 && itens[0].remoto.valor == 1350);
  const MdbRegistro *ep = &itens[1].remoto;
  assert(ep->midia == MDB_EPISODIO && ep->temporada == 0 && ep->episodio == 1);
  assert(!strcmp(ep->ids.imdb, "tt22") && ep->valor == 4401 && ep->tipo == MDB_LE_PLAYBACK);
  assert(mdbimport_aplicar(&p, 0, 1, &local) == MDB_RECUSADO && filme.valor == 500);
  f.segunda = "[{\"type\":\"episode\",\"show_ids\":{\"imdb\":\"tt22\"},"
              "\"season_number\":0,\"number\":1,"
              "\"playback\":{\"status\":\"paused\",\"progress_percent\":45}}]";
  assert(mdbimport_wetrakr_retomadas(&cliente, &local, &p).estado == MDB_OK);
  assert(p.total == 2 && p.conflitos == 2 && itens[1].ambiguo);
  f.trocar = 1;
  assert(mdbimport_wetrakr_retomadas(&cliente, &local, &p).estado == MDB_SESSAO);
  assert(!p.total && !p.geracao);
}

int main(void) {
  retomadasWeTrakr();
  previaWeTrakr();
  planejamentoWeTrakr();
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
  // A primeira versao coincide com o local e a segunda diverge.
  local.geracao = ativa;
  p.capacidade = 4;
  assert(mdbimport_prever(MDB_FONTE_MDBLIST, ativa, MDB_LE_PLAYBACK, &dupla, &local, &p) == MDB_OK);
  assert(p.total == 1 && p.conflitos == 1 && mudancas[0].ambiguo && mudancas[0].anterior == 9100);
  paginacao();
  puts("PASS mdbimport");
}
