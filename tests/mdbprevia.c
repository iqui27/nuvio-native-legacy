#include "mdbprevia.h"
#include "perfis.h"
#include "progresso.h"
#include "salvos.h"

#include <assert.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static pthread_t principal;
static int perfil = 1, quantidade = 2;
static unsigned revisao;
static unsigned long long geracao = 7;
static int ativo = 1, alterarDuranteCopia;
static unsigned revProg;
static ProgRegistro progresso[] = {
  {.perfil = 1, .tipo = "movie", .contentId = "tt11", .posSeg = 27, .durSeg = 200},
  {.perfil = 1, .tipo = "series", .contentId = "tt22", .temporada = 2, .episodio = 4,
   .posSeg = 44.006, .durSeg = 100, .pendente = 1},
  {.perfil = 1, .tipo = "series", .contentId = "tt22", .temporada = 2, .episodio = 5,
   .posSeg = 60, .durSeg = 0}
};

int perfis_ativo(void) { return ativo; }
unsigned prog_revisao(void) { return revProg; }
int prog_ler(ProgRegistro *saida, int max) {
  assert(pthread_equal(principal, pthread_self()) && max == PROG_MAX);
  memcpy(saida, progresso, sizeof progresso);
  if (alterarDuranteCopia) revProg++;
  return sizeof progresso / sizeof progresso[0];
}
static SalvoItem lista[] = {
  {.id = "tt11", .tipo = "movie"},
  {.id = "tt22", .tipo = "series"}
};

int salvos_perfil_atual(void) { return perfil; }
unsigned salvos_revisao(void) { return revisao; }
int salvos_n(void) { return quantidade; }
const SalvoItem *salvos_item(int i) {
  assert(pthread_equal(principal, pthread_self()));
  return &lista[i];
}
void salvos_id_titulo(const char *id, char *out, size_t tam) {
  snprintf(out, tam, "%s", id);
}
unsigned long long mdblist_sync_geracao(void) { return geracao; }
unsigned long long mdblist_sync_geracao_perfil(int p) { return p == 1 ? geracao : 0; }

static pthread_mutex_t trava = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t cond = PTHREAD_COND_INITIALIZER;
static int bloquear = 1, erro, lendo, segundas;

MdbResultado mdblist_sync_ler(unsigned long long ger, MdbLeitura tipo, const char *since,
                             const char *cursor, unsigned limite, MdbPagina *out) {
  assert(!pthread_equal(principal, pthread_self()));
  assert(ger == geracao && !since && !limite);
  pthread_mutex_lock(&trava);
  lendo = 1;
  pthread_cond_signal(&cond);
  while (bloquear) pthread_cond_wait(&cond, &trava);
  lendo = 0;
  pthread_mutex_unlock(&trava);
  if (tipo == MDB_LE_PLAYBACK) {
    assert(!cursor);
    if (erro) return (MdbResultado){.estado = MDB_HTTP, .http = 503};
    out->json = strdup("[{\"type\":\"movie\",\"movie\":{\"imdb\":\"tt11\"},\"progress\":13.5},"
                       "{\"type\":\"episode\",\"show\":{\"imdb\":\"tt22\"},\"progress\":25,"
                       "\"episode\":{\"season\":2,\"number\":4}},"
                       "{\"type\":\"episode\",\"show\":{\"imdb\":\"tt22\"},\"progress\":50,"
                       "\"episode\":{\"season\":2,\"number\":5}}]");
  } else if (!cursor) {
    assert(tipo == MDB_LE_WATCHLIST);
    out->json = strdup("{\"movies\":[{\"imdb\":\"tt11\"}]}");
    strcpy(out->cursor, "segunda");
  } else {
    assert(!strcmp(cursor, "segunda"));
    segundas++;
    if (erro) return (MdbResultado){.estado = MDB_HTTP, .http = 503};
    out->json = strdup("{\"shows\":[{\"imdb\":\"tt22\"},{\"imdb\":\"tt33\"}]}");
  }
  return (MdbResultado){.estado = MDB_OK};
}

void mdblist_pagina_limpar(MdbPagina *p) { free(p->json); }

static void soltar(void) {
  pthread_mutex_lock(&trava);
  bloquear = 0;
  pthread_cond_signal(&cond);
  pthread_mutex_unlock(&trava);
}

static MdbResultado aguardar(const MdbPrevia **saida) {
  MdbResultado r;
  do {
    usleep(1000);
    r = mdbprevia_ler(saida);
  } while (r.estado == MDB_AGUARDAR);
  return r;
}

static void testarRetomadas(void) {
  const MdbPrevia *saida;
  ativo = 2;
  assert(mdbprevia_iniciar_retomadas() == MDB_SESSAO);
  ativo = 1;
  alterarDuranteCopia = 1;
  assert(mdbprevia_iniciar_retomadas() == MDB_SESSAO);
  alterarDuranteCopia = 0;
  assert(mdbprevia_ler(&saida).estado == MDB_VAZIO && !saida);

  erro = 1;
  assert(mdbprevia_iniciar_retomadas() == MDB_OK);
  MdbResultado r = aguardar(&saida);
  assert(r.estado == MDB_HTTP && r.http == 503 && !saida);
  mdbprevia_descartar();

  erro = 0;
  bloquear = 1;
  assert(mdbprevia_iniciar_retomadas() == MDB_OK);
  assert(mdbprevia_iniciar() == MDB_OCUPADO);
  assert(mdbprevia_ler(&saida).estado == MDB_AGUARDAR && !saida);
  progresso[1].posSeg = 25;
  revisao++; // Alterar Salvos nao invalida retomadas.
  soltar();
  assert(aguardar(&saida).estado == MDB_OK);
  assert(saida->total == 2 && saida->repetidos == 1 && saida->conflitos == 1);
  assert(saida->itens[0].anterior == 4401 && saida->itens[0].remoto.valor == 2500);
  assert(saida->itens[0].remoto.episodio == 4);
  assert(saida->itens[1].anterior == -1 && saida->itens[1].remoto.episodio == 5);
  revProg++;
  assert(mdbprevia_ler(&saida).estado == MDB_SESSAO && !saida);
  mdbprevia_descartar();

  assert(mdbprevia_iniciar_retomadas() == MDB_OK);
  assert(aguardar(&saida).estado == MDB_OK && saida->repetidos == 2);
  ativo = 2;
  assert(mdbprevia_ler(&saida).estado == MDB_SESSAO && !saida);
  mdbprevia_descartar();
}

int main(void) {
  alarm(15);
  principal = pthread_self();
  const MdbPrevia *saida;
  perfil = 2;
  assert(mdbprevia_iniciar() == MDB_SESSAO);
  perfil = 1;
  assert(mdbprevia_iniciar() == MDB_OK);
  assert(mdbprevia_iniciar() == MDB_OCUPADO);
  assert(mdbprevia_ler(&saida).estado == MDB_AGUARDAR && !saida);
  strcpy(lista[0].id, "tt44"); // A copia deve continuar contendo tt11.
  soltar();
  assert(aguardar(&saida).estado == MDB_OK);
  assert(saida->total == 1 && saida->repetidos == 2);
  assert(!strcmp(saida->itens[0].remoto.ids.imdb, "tt33"));
  revisao++;
  assert(mdbprevia_ler(&saida).estado == MDB_SESSAO && !saida);
  mdbprevia_descartar();

  erro = 1;
  assert(mdbprevia_iniciar() == MDB_OK);
  MdbResultado r = aguardar(&saida);
  assert(r.estado == MDB_HTTP && r.http == 503 && !saida);
  mdbprevia_descartar();

  bloquear = 1;
  erro = 0;
  segundas = 0;
  assert(mdbprevia_iniciar() == MDB_OK);
  pthread_mutex_lock(&trava);
  while (!lendo) pthread_cond_wait(&cond, &trava);
  pthread_mutex_unlock(&trava);
  mdbprevia_descartar();
  assert(mdbprevia_ler(&saida).estado == MDB_VAZIO && !saida);
  assert(mdbprevia_iniciar() == MDB_OCUPADO);
  soltar();
  quantidade = 0;
  MdbEstado estado;
  do {
    usleep(1000);
    estado = mdbprevia_iniciar();
  } while (estado == MDB_OCUPADO);
  assert(estado == MDB_OK);
  assert(aguardar(&saida).estado == MDB_OK && saida->total == 3);
  assert(segundas == 1); // Somente a nova previa pode seguir o cursor.
  geracao++;
  assert(mdbprevia_ler(&saida).estado == MDB_SESSAO && !saida);
  mdbprevia_descartar();
  testarRetomadas();
  puts("PASS mdbprevia");
}
