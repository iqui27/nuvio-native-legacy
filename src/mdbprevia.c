#include "mdbprevia.h"
#include "perfis.h"
#include "progresso.h"
#include "salvos.h"

#include <math.h>
#include <pthread.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
  MdbLeitura tipo;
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

static int descartado(void) {
  pthread_mutex_lock(&trava);
  // emCurso impede que outro pedido ocupe a vaga antes deste terminar.
  int cancelado = !atual;
  pthread_mutex_unlock(&trava);
  return cancelado;
}

static void *consultar(void *arg) {
  Pedido *p = arg;
  p->previa.capacidade = MDB_IMPORT_MAX_ITENS;
  p->previa.itens = calloc(p->previa.capacidade, sizeof *p->previa.itens);
  if (!p->previa.itens)
    p->resultado.estado = MDB_CHEIO;
  else if (p->tipo == MDB_LE_PLAYBACK)
    p->resultado = mdbimport_retomadas(MDB_FONTE_MDBLIST, p->local.geracao,
                                       &p->local, &p->previa);
  else
    p->resultado = mdbimport_watchlist_cancelavel(MDB_FONTE_MDBLIST, p->local.geracao,
                                                  &p->local, &p->previa, descartado);

  pthread_mutex_lock(&trava);
  emCurso = 0;
  if (!atual) liberar(p);
  pthread_mutex_unlock(&trava);
  return NULL;
}

static MdbEstado reservarLocal(Pedido *p, int n) {
  if (!n) return MDB_OK;
  p->local.itens = calloc(n, sizeof *p->local.itens);
  if (!p->local.itens) return MDB_CHEIO;
  p->local.capacidade = n;
  return MDB_OK;
}

static MdbEstado copiarSalvos(Pedido *p) {
  int n = salvos_n();
  if (reservarLocal(p, n) != MDB_OK) return MDB_CHEIO;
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

static MdbEstado copiarRetomadas(Pedido *p) {
  ProgRegistro *regs = calloc(PROG_MAX, sizeof *regs);
  if (!regs) return MDB_CHEIO;
  int n = prog_ler(regs, PROG_MAX);
  MdbEstado estado = reservarLocal(p, n);
  for (int i = 0; estado == MDB_OK && i < n; i++) {
    const ProgRegistro *s = &regs[i];
    if (s->perfil != p->perfil) {
      estado = MDB_SESSAO;
      break;
    }
    MdbRegistro *r = &p->local.itens[p->local.total];
    size_t tam = strlen(s->contentId);
    if (tam < 3 || tam >= sizeof r->ids.imdb || strncmp(s->contentId, "tt", 2) ||
        strspn(s->contentId + 2, "0123456789") != tam - 2) continue;
    if (!isfinite(s->durSeg) || !(s->durSeg > 1 && s->posSeg > 0 && s->posSeg < s->durSeg))
      continue;
    int valor = (int)(s->posSeg / s->durSeg * 10000 + 0.5);
    if (!valor || valor >= 10000) continue;
    int serie = !strcmp(s->tipo, "series");
    if (serie) {
      if (s->temporada < 0 || s->episodio <= 0) continue;
    } else if (strcmp(s->tipo, "movie") || s->temporada || s->episodio) continue;
    r->tipo = MDB_LE_PLAYBACK;
    r->midia = serie ? MDB_EPISODIO : MDB_FILME;
    r->temporada = s->temporada;
    r->episodio = s->episodio;
    memcpy(r->ids.imdb, s->contentId, tam + 1);
    r->valor = valor;
    p->local.total++;
  }
  free(regs);
  return estado;
}

static int perfilAtual(MdbLeitura tipo) {
  return tipo == MDB_LE_PLAYBACK ? perfis_ativo() : salvos_perfil_atual();
}

static unsigned revisaoAtual(MdbLeitura tipo) {
  return tipo == MDB_LE_PLAYBACK ? prog_revisao() : salvos_revisao();
}

static int vigente(const Pedido *p) {
  return p->perfil == perfilAtual(p->tipo) && p->revisao == revisaoAtual(p->tipo) &&
         p->local.geracao == mdblist_sync_geracao_perfil(p->perfil);
}

static MdbEstado copiar(Pedido *p, MdbLeitura tipo) {
  p->tipo = tipo;
  p->perfil = perfilAtual(tipo);
  if (p->perfil <= 0) return MDB_SESSAO;
  p->local.geracao = mdblist_sync_geracao_perfil(p->perfil);
  if (!p->local.geracao) return MDB_SESSAO;
  p->revisao = revisaoAtual(tipo);
  MdbEstado estado = tipo == MDB_LE_PLAYBACK ? copiarRetomadas(p) : copiarSalvos(p);
  if (estado == MDB_OK && !vigente(p)) return MDB_SESSAO;
  return estado;
}

static MdbEstado iniciar(MdbLeitura tipo) {
  pthread_mutex_lock(&trava);
  if (emCurso || atual) {
    pthread_mutex_unlock(&trava);
    return MDB_OCUPADO;
  }
  Pedido *p = calloc(1, sizeof *p);
  MdbEstado estado = p ? copiar(p, tipo) : MDB_CHEIO;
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

MdbEstado mdbprevia_iniciar(void) {
  return iniciar(MDB_LE_WATCHLIST);
}

MdbEstado mdbprevia_iniciar_retomadas(void) {
  return iniciar(MDB_LE_PLAYBACK);
}

MdbResultado mdbprevia_ler(const MdbPrevia **saida) {
  if (!saida) return (MdbResultado){.estado = MDB_INVALIDO};
  *saida = NULL;
  pthread_mutex_lock(&trava);
  Pedido *p = atual;
  MdbResultado r = {.estado = MDB_VAZIO};
  if (p) {
    if (!vigente(p))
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
