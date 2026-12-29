#include "mdbprevia.h"
#include "salvos.h"

#include <pthread.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
  int perfil;
  unsigned revisao;
  MdbSnapshot local;
  MdbPrevia previa;
  MdbResultado resultado;
} Pedido;

static pthread_mutex_t trava = PTHREAD_MUTEX_INITIALIZER;
static Pedido *atual;
static int emCurso;

static void liberar(Pedido *p) {
  free(p->local.itens);
  free(p->previa.itens);
  free(p);
}

static void *consultar(void *arg) {
  Pedido *p = arg;
  p->previa.capacidade = MDB_IMPORT_MAX_ITENS;
  p->previa.itens = calloc(p->previa.capacidade, sizeof *p->previa.itens);
  if (p->previa.itens)
    p->resultado = mdbimport_watchlist(MDB_FONTE_MDBLIST, p->local.geracao,
                                       &p->local, &p->previa);
  else
    p->resultado.estado = MDB_CHEIO;

  pthread_mutex_lock(&trava);
  emCurso = 0;
  if (!atual) liberar(p);
  pthread_mutex_unlock(&trava);
  return NULL;
}

static MdbEstado copiarSalvos(Pedido *p) {
  p->perfil = salvos_perfil_atual();
  if (p->perfil <= 0) return MDB_SESSAO;
  p->local.geracao = mdblist_sync_geracao_perfil(p->perfil);
  if (!p->local.geracao) return MDB_SESSAO;
  p->revisao = salvos_revisao();
  int n = salvos_n();
  if (!n) return MDB_OK;
  p->local.itens = calloc(n, sizeof *p->local.itens);
  if (!p->local.itens) return MDB_CHEIO;
  p->local.capacidade = n;
  for (int i = 0; i < n; i++) {
    const SalvoItem *s = salvos_item(i);
    if (!s) return MDB_SESSAO;
    if (strcmp(s->tipo, "movie") && strcmp(s->tipo, "series")) continue;
    MdbRegistro *r = &p->local.itens[p->local.total++];
    r->tipo = MDB_LE_WATCHLIST;
    r->midia = !strcmp(s->tipo, "series") ? MDB_SERIE : MDB_FILME;
    salvos_id_titulo(s->id, r->ids.imdb, sizeof r->ids.imdb);
    r->valor = 1;
  }
  return MDB_OK;
}

MdbEstado mdbprevia_iniciar(void) {
  pthread_mutex_lock(&trava);
  if (emCurso || atual) {
    pthread_mutex_unlock(&trava);
    return MDB_OCUPADO;
  }
  Pedido *p = calloc(1, sizeof *p);
  MdbEstado estado = p ? copiarSalvos(p) : MDB_CHEIO;
  if (estado == MDB_OK) {
    pthread_t fio;
    if (pthread_create(&fio, NULL, consultar, p)) estado = MDB_OCUPADO;
    else {
      pthread_detach(fio);
      atual = p;
      emCurso = 1;
    }
  }
  if (p && estado != MDB_OK) liberar(p);
  pthread_mutex_unlock(&trava);
  return estado;
}

MdbResultado mdbprevia_ler(const MdbPrevia **saida) {
  if (!saida) return (MdbResultado){.estado = MDB_INVALIDO};
  *saida = NULL;
  pthread_mutex_lock(&trava);
  Pedido *p = atual;
  MdbResultado r = {.estado = MDB_VAZIO};
  if (p) {
    if (p->perfil != salvos_perfil_atual() || p->revisao != salvos_revisao() ||
        p->local.geracao != mdblist_sync_geracao_perfil(p->perfil))
      r.estado = MDB_SESSAO;
    else if (emCurso) r.estado = MDB_AGUARDAR;
    else {
      r = p->resultado;
      if (r.estado == MDB_OK) *saida = &p->previa;
    }
  }
  pthread_mutex_unlock(&trava);
  return r;
}

void mdbprevia_descartar(void) {
  pthread_mutex_lock(&trava);
  if (atual && !emCurso) liberar(atual);
  atual = NULL;
  pthread_mutex_unlock(&trava);
}
