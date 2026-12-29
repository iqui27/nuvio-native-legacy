#include "mdbprevia.h"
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
static int bloquear = 1, erro;

MdbResultado mdblist_sync_ler(unsigned long long ger, MdbLeitura tipo, const char *since,
                             const char *cursor, unsigned limite, MdbPagina *out) {
  assert(!pthread_equal(principal, pthread_self()));
  assert(ger == geracao && tipo == MDB_LE_WATCHLIST && !since && !limite);
  pthread_mutex_lock(&trava);
  while (bloquear) pthread_cond_wait(&cond, &trava);
  pthread_mutex_unlock(&trava);
  if (!cursor) {
    out->json = strdup("{\"movies\":[{\"imdb\":\"tt11\"}]}");
    strcpy(out->cursor, "segunda");
  } else {
    assert(!strcmp(cursor, "segunda"));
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
  assert(mdbprevia_iniciar() == MDB_OK);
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
  geracao++;
  assert(mdbprevia_ler(&saida).estado == MDB_SESSAO && !saida);
  mdbprevia_descartar();
  puts("PASS mdbprevia");
}
