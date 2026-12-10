// Salvar na ilha — ver ilhasalvar.h.
#include "ilhasalvar.h"
#include "sessao.h"
#include "ilha.h"
#include "ilhaacao.h"
#include "ajustes.h"
#include "atividade.h"
#include "dados.h"
#include "descoberta.h"
#include "idioma.h"
#include "salvos.h"
#include "simkl.h"
#include "trakt.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define ARQ_PERGUNTADO           "salvar-perguntado.txt"
#define ARQ_PENDENTE             "salvar-pendente.txt"
#define ARQ_FILA_REMOTA          "salvar-fila-remota.txt"
#define ARQ_ANTIGO               "salvos-intro.txt"   // o explicador de salvosintro.c
#define CHAVE_ONDE               "salvar:onde"
#define ILHASALVAR_LIMITE_PERFIL SALVOS_MAX
#define ILHASALVAR_LIMITE_TOTAL  8192
#define REMOTA_TENTATIVAS_SESSAO 5

enum {
  OP_NENHUMA = 0,
  OP_PENDENTE = 1,
  OP_CONFIRMADA = 2,
  OP_FALHA = 3
};

extern int trakt_watchlist_tipo(const char *imdb, const char *tipo, int adicionar);
extern int trakt_operacao_estado(int tipo);

typedef struct {
  int perfil;
  char id[24];
  char tipo[8];
} PendenteItem;

typedef struct {
  PendenteItem *v;
  int n;
  int cap;
  int temLegado;
} PendenteLista;

typedef struct {
  int perfil;
  char id[24];
  char tipo[8];
  int destino;
  int tentativas;
} RemotoItem;

typedef struct {
  int ativo;
  int perfil;
  int destino;
  int cancelado;
  char id[24];
} RemotoEmVoo;

static int perguntaAberta;
static Uint32 perguntaDesde;
static int opcao[3];            // AJ_SALVOS_* de cada botao, na ordem em que saem
static int nOpcao;
static CatItem pendente;
static int pendenteEntrar;

static RemotoItem *filaRemota;
static int nFilaRemota;
static int capFilaRemota;
static int filaRemotaCarregada;
static RemotoEmVoo emVoo;
static int remotaEspera;
static Uint32 remotaEsperaMs;
static Uint32 remotaDesdeMs;

int ilhasalvar_pergunta_aberta(void) { return perguntaAberta; }

static int perfilAtual(void) {
  int p = salvos_perfil_atual();
  return p >= 1 ? p : 1;
}

static void limparPergunta(void) {
  perguntaAberta = pendenteEntrar = nOpcao = 0;
  perguntaDesde = 0;
  memset(opcao, 0, sizeof opcao);
  memset(&pendente, 0, sizeof pendente);
}

static void limparSessaoRemota(void) {
  free(filaRemota);
  filaRemota = NULL;
  nFilaRemota = capFilaRemota = 0;
  filaRemotaCarregada = 0;
  memset(&emVoo, 0, sizeof emVoo);
  remotaEspera = 0;
  remotaEsperaMs = 0;
  remotaDesdeMs = 0;
}

static const char *tipoDeItem(const CatItem *ci) {
  if (!ci) return "movie";
  return (!strcmp(ci->tipo, "series") || strchr(ci->imdb, ':')) ? "series" : "movie";
}

static const char *normalizarTipo(const char *tipo, const char *id) {
  if (tipo && !strcmp(tipo, "series")) return "series";
  if (id && strchr(id, ':')) return "series";
  return "movie";
}

static int parsePerfilTab(const char *s) {
  char *endp = NULL;
  long p;
  if (!s || !s[0]) return -1;
  p = strtol(s, &endp, 10);
  if (!endp || *endp != 0 || p < 1 || p > 1024) return -1;
  return (int)p;
}

static void pendenteListaZerar(PendenteLista *l) {
  if (!l) return;
  free(l->v);
  memset(l, 0, sizeof *l);
}

static int pendenteListaAdd(PendenteLista *l, int perfil, const char *id, const char *tipo) {
  char idLimpo[24];
  const char *tp;
  int nPerfil = 0;
  if (!l || perfil < 1 || !id || !id[0]) return 0;
  salvos_id_titulo(id, idLimpo, sizeof idLimpo);
  if (!idLimpo[0]) return 0;
  tp = normalizarTipo(tipo, id);
  for (int i = 0; i < l->n; i++) {
    if (l->v[i].perfil == perfil) {
      if (salvos_mesmo_titulo(l->v[i].id, idLimpo)) {
        snprintf(l->v[i].tipo, sizeof l->v[i].tipo, "%s", tp);
        return 1;
      }
      nPerfil++;
    }
  }
  if (nPerfil >= ILHASALVAR_LIMITE_PERFIL || l->n >= ILHASALVAR_LIMITE_TOTAL) return 0;
  if (l->n >= l->cap) {
    int novoCap = l->cap > 0 ? l->cap * 2 : 32;
    if (novoCap > ILHASALVAR_LIMITE_TOTAL) novoCap = ILHASALVAR_LIMITE_TOTAL;
    if (novoCap <= l->n) return 0;
    PendenteItem *nv = (PendenteItem *)realloc(l->v, sizeof *nv * (size_t)novoCap);
    if (!nv) return 0;
    l->v = nv;
    l->cap = novoCap;
  }
  memset(&l->v[l->n], 0, sizeof l->v[l->n]);
  l->v[l->n].perfil = perfil;
  snprintf(l->v[l->n].id, sizeof l->v[l->n].id, "%s", idLimpo);
  snprintf(l->v[l->n].tipo, sizeof l->v[l->n].tipo, "%s", tp);
  l->n++;
  return 1;
}

static void pendenteLer(PendenteLista *l) {
  char *b = dados_ler(ARQ_PENDENTE);
  memset(l, 0, sizeof *l);
  if (!b) return;
  for (char *lin = b, *prox; lin && *lin; lin = prox) {
    char *fim = strchr(lin, '\n');
    prox = fim ? fim + 1 : NULL;
    if (fim) *fim = 0;
    size_t k = strlen(lin);
    if (k > 0 && lin[k - 1] == '\r') lin[k - 1] = 0;
    if (!lin[0]) continue;
    char *t1 = strchr(lin, '\t');
    if (!t1) {
      l->temLegado = 1;
      continue;
    }
    *t1++ = 0;
    int p = parsePerfilTab(lin);
    if (p < 1) continue;
    char *t2 = strchr(t1, '\t');
    const char *rawTipo = "movie";
    if (t2) {
      *t2++ = 0;
      if (!strcmp(t2, "series")) rawTipo = "series";
    }
    pendenteListaAdd(l, p, t1, rawTipo);
  }
  free(b);
}

static int pendenteGravar(const PendenteLista *l) {
  if (!dados_dir()[0]) return 1;
  if (!l || l->n <= 0) {
    dados_apagar(ARQ_PENDENTE);
    return 1;
  }
  size_t cap = (size_t)l->n * 48u + 32u;
  char *buf = (char *)malloc(cap);
  size_t us = 0;
  int ok;
  if (!buf) return 0;
  for (int i = 0; i < l->n; i++) {
    int k = snprintf(buf + us, cap - us, "%d\t%s\t%s\n",
                     l->v[i].perfil, l->v[i].id, l->v[i].tipo);
    if (k <= 0 || (size_t)k >= cap - us) {
      free(buf);
      return 0;
    }
    us += (size_t)k;
  }
  buf[us] = 0;
  ok = dados_gravar(ARQ_PENDENTE, buf);
  free(buf);
  return ok;
}

static void pendenteRegistrar(const CatItem *ci) {
  PendenteLista lista;
  if (!ci || !ci->imdb[0] || !dados_dir()[0]) return;
  pendenteLer(&lista);
  if (pendenteListaAdd(&lista, perfilAtual(), ci->imdb, tipoDeItem(ci)))
    pendenteGravar(&lista);
  pendenteListaZerar(&lista);
}

static void pendenteRemover(const CatItem *ci) {
  PendenteLista lista;
  int novoN = 0, perfil = perfilAtual();
  if (!ci || !ci->imdb[0] || !dados_dir()[0]) return;
  pendenteLer(&lista);
  for (int i = 0; i < lista.n; i++) {
    if (lista.v[i].perfil == perfil && salvos_mesmo_titulo(lista.v[i].id, ci->imdb)) continue;
    lista.v[novoN++] = lista.v[i];
  }
  if (novoN != lista.n) {
    lista.n = novoN;
    pendenteGravar(&lista);
  }
  pendenteListaZerar(&lista);
}

static int idAceitoRemoto(const char *id, int destino) {
  if (!id || !id[0]) return 0;
  if (destino == AJ_SALVOS_TRAKT) return id[0] == 't';
  if (destino == AJ_SALVOS_SIMKL) {
    int i;
    if (id[0] != 't' || id[1] != 't' || !id[2]) return 0;
    for (i = 2; id[i] && id[i] != ':'; i++)
      if (id[i] < '0' || id[i] > '9') return 0;
    return i < 20;
  }
  return 0;
}

static int acharFilaRemota(int perfil, int destino, const char *id) {
  if (!id || !id[0]) return -1;
  for (int i = 0; i < nFilaRemota; i++) {
    if (filaRemota[i].perfil == perfil &&
        filaRemota[i].destino == destino &&
        salvos_mesmo_titulo(filaRemota[i].id, id))
      return i;
  }
  return -1;
}

static void removerFilaRemotaIdx(int idx) {
  if (idx < 0 || idx >= nFilaRemota) return;
  if (idx + 1 < nFilaRemota)
    memmove(&filaRemota[idx], &filaRemota[idx + 1],
            sizeof filaRemota[0] * (size_t)(nFilaRemota - idx - 1));
  nFilaRemota--;
}

static int enfileirarRemoto(int perfil, const char *id, const char *tipo, int destino, int resetTentativas) {
  char idLimpo[24];
  const char *tp;
  int nPerfil = 0;
  if (perfil < 1 || !id || !id[0]) return 0;
  salvos_id_titulo(id, idLimpo, sizeof idLimpo);
  if (!idAceitoRemoto(idLimpo, destino)) return 0;
  tp = normalizarTipo(tipo, id);
  for (int i = 0; i < nFilaRemota; i++) {
    if (filaRemota[i].perfil == perfil) {
      if (filaRemota[i].destino == destino && salvos_mesmo_titulo(filaRemota[i].id, idLimpo)) {
        snprintf(filaRemota[i].tipo, sizeof filaRemota[i].tipo, "%s", tp);
        if (resetTentativas) filaRemota[i].tentativas = 0;
        return 1;
      }
      nPerfil++;
    }
  }
  if (nPerfil >= ILHASALVAR_LIMITE_PERFIL || nFilaRemota >= ILHASALVAR_LIMITE_TOTAL) return 0;
  if (nFilaRemota >= capFilaRemota) {
    int novoCap = capFilaRemota > 0 ? capFilaRemota * 2 : 32;
    if (novoCap > ILHASALVAR_LIMITE_TOTAL) novoCap = ILHASALVAR_LIMITE_TOTAL;
    if (novoCap <= nFilaRemota) return 0;
    RemotoItem *nv = (RemotoItem *)realloc(filaRemota, sizeof *nv * (size_t)novoCap);
    if (!nv) return 0;
    filaRemota = nv;
    capFilaRemota = novoCap;
  }
  memset(&filaRemota[nFilaRemota], 0, sizeof filaRemota[nFilaRemota]);
  filaRemota[nFilaRemota].perfil = perfil;
  snprintf(filaRemota[nFilaRemota].id, sizeof filaRemota[nFilaRemota].id, "%s", idLimpo);
  snprintf(filaRemota[nFilaRemota].tipo, sizeof filaRemota[nFilaRemota].tipo, "%s", tp);
  filaRemota[nFilaRemota].destino = destino;
  filaRemota[nFilaRemota].tentativas = 0;
  nFilaRemota++;
  return 1;
}

static void filaRemotaGarantirCarregada(void) {
  char *b;
  if (filaRemotaCarregada) return;
  filaRemotaCarregada = 1;
  b = dados_ler(ARQ_FILA_REMOTA);
  if (!b) return;
  for (char *lin = b, *prox; lin && *lin; lin = prox) {
    char *fim = strchr(lin, '\n');
    prox = fim ? fim + 1 : NULL;
    if (fim) *fim = 0;
    size_t k = strlen(lin);
    if (k > 0 && lin[k - 1] == '\r') lin[k - 1] = 0;
    if (!lin[0]) continue;
    char *t1 = strchr(lin, '\t');
    if (!t1) continue;
    *t1++ = 0;
    int p = parsePerfilTab(lin);
    if (p < 1) continue;
    char *t2 = strchr(t1, '\t');
    if (!t2) continue;
    *t2++ = 0;
    char *endd = NULL;
    long d = strtol(t1, &endd, 10);
    if (!t1[0] || !endd || *endd != 0 || (d != AJ_SALVOS_TRAKT && d != AJ_SALVOS_SIMKL)) continue;
    char *t3 = strchr(t2, '\t');
    const char *rawTipo = "movie";
    if (t3) {
      *t3++ = 0;
      if (!strcmp(t3, "series")) rawTipo = "series";
    }
    enfileirarRemoto(p, t2, rawTipo, (int)d, 1);
  }
  free(b);
}

static int filaRemotaGravar(void) {
  if (!dados_dir()[0]) return 1;
  if (nFilaRemota <= 0) {
    dados_apagar(ARQ_FILA_REMOTA);
    return 1;
  }
  size_t cap = (size_t)nFilaRemota * 56u + 32u;
  char *buf = (char *)malloc(cap);
  size_t us = 0;
  int ok;
  if (!buf) return 0;
  for (int i = 0; i < nFilaRemota; i++) {
    int k = snprintf(buf + us, cap - us, "%d\t%d\t%s\t%s\n",
                     filaRemota[i].perfil, filaRemota[i].destino,
                     filaRemota[i].id, filaRemota[i].tipo);
    if (k <= 0 || (size_t)k >= cap - us) {
      free(buf);
      return 0;
    }
    us += (size_t)k;
  }
  buf[us] = 0;
  ok = dados_gravar(ARQ_FILA_REMOTA, buf);
  free(buf);
  return ok;
}

static void removerFilaRemota(int perfil, const char *imdb) {
  int novoN = 0;
  if (!imdb || !imdb[0]) return;
  filaRemotaGarantirCarregada();
  if (emVoo.ativo && emVoo.perfil == perfil && salvos_mesmo_titulo(emVoo.id, imdb))
    emVoo.cancelado = 1;
  for (int i = 0; i < nFilaRemota; i++) {
    if (filaRemota[i].perfil == perfil && salvos_mesmo_titulo(filaRemota[i].id, imdb))
      continue;
    filaRemota[novoN++] = filaRemota[i];
  }
  if (novoN != nFilaRemota) {
    nFilaRemota = novoN;
    filaRemotaGravar();
  }
}

static int temPendenciaRemotaPerfil(int perfil, int destino) {
  if (emVoo.ativo && emVoo.perfil == perfil && emVoo.destino == destino) return 1;
  for (int i = 0; i < nFilaRemota; i++) {
    if (filaRemota[i].perfil == perfil && filaRemota[i].destino == destino) return 1;
  }
  return 0;
}

static int estadoRemoto(int destino) {
  if (destino == AJ_SALVOS_TRAKT) return trakt_operacao_estado(1);
  if (destino == AJ_SALVOS_SIMKL) return simkl_lista_estado();
  return OP_NENHUMA;
}

static int provedorAtivo(int destino) {
  if (destino == AJ_SALVOS_TRAKT) return trakt_ativo();
  if (destino == AJ_SALVOS_SIMKL) return simkl_ativo();
  return 0;
}

static Uint32 backoffParaTentativas(int tentativas) {
  int shift = tentativas - 1;
  if (shift < 0) shift = 0;
  if (shift > 4) shift = 4;
  return 200u << shift;
}

static void marcarCatalogoItem(const char *imdb, int entrar, int destino) {
  if (!imdb || !imdb[0]) return;
  cat_definir_na_lista_imdb(imdb, entrar);
  if (entrar) {
    if (destino == AJ_SALVOS_TRAKT && trakt_ativo()) cat_marcar_fonte_imdb(imdb, CAT_FONTE_TRAKT);
    else if (destino == AJ_SALVOS_SIMKL && simkl_ativo()) cat_marcar_fonte_imdb(imdb, CAT_FONTE_SIMKL);
  }
}

static void drenarFilaRemota(Uint32 agora) {
  int perfil = perfilAtual();
  filaRemotaGarantirCarregada();

  if (emVoo.ativo) {
    if (emVoo.perfil != perfil) {
      memset(&emVoo, 0, sizeof emVoo);
      return;
    }
    int st = estadoRemoto(emVoo.destino);
    if (st == OP_PENDENTE) return;
    int cancelado = emVoo.cancelado;
    int vooDest = emVoo.destino;
    char vooId[24];
    snprintf(vooId, sizeof vooId, "%s", emVoo.id);
    int idx = acharFilaRemota(emVoo.perfil, vooDest, vooId);
    memset(&emVoo, 0, sizeof emVoo);
    if (!cancelado && idx >= 0) {
      if (st == OP_CONFIRMADA) {
        removerFilaRemotaIdx(idx);
        filaRemotaGravar();
        if (salvos_tem(vooId)) {
          marcarCatalogoItem(vooId, 1, vooDest);
          desc_remontar_fileiras();
        }
      } else {
        filaRemota[idx].tentativas++;
        remotaEspera = 1;
        remotaEsperaMs = backoffParaTentativas(filaRemota[idx].tentativas);
        remotaDesdeMs = agora;
        return;
      }
    }
  }

  if (remotaEspera && (Uint32)(agora - remotaDesdeMs) < remotaEsperaMs) return;
  remotaEspera = 0;
  remotaEsperaMs = 0;

  for (;;) {
    int mudou = 0;
    for (int i = 0; i < nFilaRemota; ) {
      if (filaRemota[i].perfil == perfil &&
          (!salvos_tem(filaRemota[i].id) ||
           !idAceitoRemoto(filaRemota[i].id, filaRemota[i].destino))) {
        removerFilaRemotaIdx(i);
        mudou = 1;
        continue;
      }
      i++;
    }
    if (mudou) filaRemotaGravar();

    int alvo = -1;
    for (int i = 0; i < nFilaRemota; i++) {
      if (filaRemota[i].perfil != perfil) continue;
      if (filaRemota[i].tentativas >= REMOTA_TENTATIVAS_SESSAO) continue;
      if (!provedorAtivo(filaRemota[i].destino)) continue;
      alvo = i;
      break;
    }
    if (alvo < 0) break;

    if (estadoRemoto(filaRemota[alvo].destino) == OP_PENDENTE) {
      remotaEspera = 1;
      remotaEsperaMs = 100u;
      remotaDesdeMs = agora;
      break;
    }

    int ok = 0, st;
    RemotoItem *r = &filaRemota[alvo];
    if (r->destino == AJ_SALVOS_TRAKT)
      ok = trakt_watchlist_tipo(r->id, r->tipo, 1);
    else if (r->destino == AJ_SALVOS_SIMKL)
      ok = simkl_lista_tipo(r->id, r->tipo, 1);
    st = estadoRemoto(r->destino);

    if (ok && st == OP_PENDENTE) {
      emVoo.ativo = 1;
      emVoo.perfil = perfil;
      emVoo.destino = r->destino;
      emVoo.cancelado = 0;
      snprintf(emVoo.id, sizeof emVoo.id, "%s", r->id);
      break;
    }
    if (ok && st == OP_CONFIRMADA) {
      char okId[24];
      int okDest = r->destino;
      snprintf(okId, sizeof okId, "%s", r->id);
      removerFilaRemotaIdx(alvo);
      filaRemotaGravar();
      if (salvos_tem(okId)) {
        marcarCatalogoItem(okId, 1, okDest);
        desc_remontar_fileiras();
      }
      continue;
    }
    if (!ok && st == OP_PENDENTE) {
      remotaEspera = 1;
      remotaEsperaMs = 100u;
      remotaDesdeMs = agora;
      break;
    }

    r->tentativas++;
    remotaEspera = 1;
    remotaEsperaMs = backoffParaTentativas(r->tentativas);
    remotaDesdeMs = agora;
    break;
  }
}

void ilhasalvar_abrir_sessao(void) {
  limparPergunta();
  limparSessaoRemota();
}

static void cancelarPendente(void) {
  limparPergunta();
  ilha_retirar(CHAVE_ONDE);
}

static int jaFoiPerguntado(void) {
  PendenteLista lista;
  int perfil = perfilAtual(), temPendPerfil = 0;
  char *s;

  pendenteLer(&lista);
  for (int i = 0; i < lista.n; i++) {
    if (lista.v[i].perfil == perfil && salvos_tem(lista.v[i].id)) {
      temPendPerfil = 1;
      break;
    }
  }
  if (temPendPerfil) {
    pendenteListaZerar(&lista);
    return 0;   // pendencia valida deste perfil vence marcas globais
  }

  s = dados_ler(ARQ_PERGUNTADO);
  if (s) {
    free(s);
    pendenteListaZerar(&lista);
    return 1;
  }
  if (lista.temLegado) {
    pendenteListaZerar(&lista);
    return 0;
  }
  pendenteListaZerar(&lista);

  s = dados_ler(ARQ_ANTIGO);
  if (s) { free(s); return 1; }
  return salvos_n() > 0;          // quem ja tem lista usa o "+" faz tempo
}

const char *ilhasalvar_destino(void) {
  if (ajustes_fonte_biblioteca() == AJ_SALVOS_TRAKT) return i18n("Watchlist do Trakt");
  if (ajustes_fonte_biblioteca() == AJ_SALVOS_SIMKL) return i18n("Plan to Watch do Simkl");
  return i18n("Lista do Nuvio");
}

typedef struct { CatItem ci; int entrou; } SalvarCtx;

static void gravarLista(const CatItem *ci, int entrar) {
  int perfil = perfilAtual();
  int destino = ajustes_fonte_biblioteca();
  int enviadoPelaFila = 0;
  if (!entrar) removerFilaRemota(perfil, ci->imdb);
  salvos_definir(ci, entrar);
  atividade_salvo(ci, entrar);
  if (entrar && (destino == AJ_SALVOS_TRAKT || destino == AJ_SALVOS_SIMKL)) {
    filaRemotaGarantirCarregada();
    if (temPendenciaRemotaPerfil(perfil, destino) && idAceitoRemoto(ci->imdb, destino)) {
      if (enfileirarRemoto(perfil, ci->imdb, tipoDeItem(ci), destino, 1))
        filaRemotaGravar();
      drenarFilaRemota(SDL_GetTicks());
      enviadoPelaFila = 1;
    }
  }
  if (!enviadoPelaFila) {
    int ok = 1;
    if (destino == AJ_SALVOS_TRAKT)
      ok = trakt_watchlist_tipo(ci->imdb, ci->tipo, entrar);
    else if (destino == AJ_SALVOS_SIMKL)
      ok = simkl_lista_tipo(ci->imdb, ci->tipo, entrar);
    if (!ok && entrar && (destino == AJ_SALVOS_TRAKT || destino == AJ_SALVOS_SIMKL) &&
        idAceitoRemoto(ci->imdb, destino)) {
      if (enfileirarRemoto(perfil, ci->imdb, tipoDeItem(ci), destino, 1))
        filaRemotaGravar();
      drenarFilaRemota(SDL_GetTicks());
    }
  }
  cat_definir_na_lista_imdb(ci->imdb, entrar);
  if (entrar) {
    if (ajustes_salvos_no_trakt() && trakt_ativo()) cat_marcar_fonte_imdb(ci->imdb, CAT_FONTE_TRAKT);
    else if (ajustes_salvos_no_simkl() && simkl_ativo()) cat_marcar_fonte_imdb(ci->imdb, CAT_FONTE_SIMKL);
  }
  desc_remontar_fileiras();
}

// DESFAZER do salvar/remover: o inverso exato, pelo mesmo caminho de gravacao.
static void desfazerSalvar(const void *p) {
  const SalvarCtx *c = p;
  gravarLista(&c->ci, !c->entrou);
}

void ilhasalvar_aviso(const CatItem *ci, int entrou) {
  char txt[200];
  static SalvarCtx c;
  IlhaAcao a;
  if (!ci) return;
  if (entrou) snprintf(txt, sizeof txt, i18n("Salvo em %s"), ilhasalvar_destino());
  else snprintf(txt, sizeof txt, "%s", i18n("Removido da lista"));
  c.ci = *ci; c.entrou = entrou;
  memset(&a, 0, sizeof a);
  a.icone = "aj_bookmark"; a.frase = txt; a.titulo = ci->titulo;
  a.onde = "";   // a frase ja diz onde
  a.thumb = ci->poster; a.arte = ci->backdrop; a.tipo = entrou ? ILHA_ACENTO : ILHA_INFO; a.voar = entrou;
  a.desfazer = desfazerSalvar; a.ctx = &c; a.ctxN = sizeof c;
  ilhaacao_feita(&a);
}

void ilhasalvar_executar(const CatItem *ci, int entrar) {
  if (!ci || !ci->imdb[0]) return;
  gravarLista(ci, entrar);
  ilhasalvar_aviso(ci, entrar);
}

static void concluir(int escolha /* AJ_SALVOS_* ou -1 = manter o padrao */) {
  PendenteLista lista, restantes;
  int perfil = perfilAtual();
  int destino, pendNaFila = 0, enfileirados = 0, filaOk = 1;
  char pendId[24] = {0};

  memset(&restantes, 0, sizeof restantes);
  pendenteLer(&lista);

  perguntaAberta = 0;
  if (escolha == AJ_SALVOS_LOCAL || escolha == AJ_SALVOS_TRAKT || escolha == AJ_SALVOS_SIMKL)
    ajustes_definir_salvos_destino(escolha);
  destino = ajustes_fonte_biblioteca();

  if (pendente.imdb[0]) salvos_id_titulo(pendente.imdb, pendId, sizeof pendId);

  if (destino == AJ_SALVOS_TRAKT || destino == AJ_SALVOS_SIMKL)
    filaRemotaGarantirCarregada();

  for (int i = 0; i < lista.n; i++) {
    if (lista.v[i].perfil != perfil) {
      pendenteListaAdd(&restantes, lista.v[i].perfil, lista.v[i].id, lista.v[i].tipo);
      continue;
    }
    int ehPend = pendId[0] && salvos_mesmo_titulo(lista.v[i].id, pendId);
    if (ehPend) {
      pendNaFila = 1;
      if (!pendenteEntrar) continue;
    } else if (!salvos_tem(lista.v[i].id)) {
      continue;
    }
    if ((destino == AJ_SALVOS_TRAKT || destino == AJ_SALVOS_SIMKL) &&
        enfileirarRemoto(perfil, lista.v[i].id, lista.v[i].tipo, destino, 1))
      enfileirados++;
    marcarCatalogoItem(lista.v[i].id, 1, destino);
  }

  if (pendente.imdb[0]) {
    salvos_definir(&pendente, pendenteEntrar);
    atividade_salvo(&pendente, pendenteEntrar);
    if (pendenteEntrar) {
      if (!pendNaFila && (destino == AJ_SALVOS_TRAKT || destino == AJ_SALVOS_SIMKL) &&
          enfileirarRemoto(perfil, pendId, tipoDeItem(&pendente), destino, 1))
        enfileirados++;
      marcarCatalogoItem(pendente.imdb, 1, destino);
    } else {
      marcarCatalogoItem(pendente.imdb, 0, destino);
    }
  }

  if (enfileirados > 0) filaOk = filaRemotaGravar();
  if (filaOk) {
    dados_gravar(ARQ_PERGUNTADO, "1\n");
    pendenteGravar(&restantes);
  }
  printf("[ilhasalvar] pergunta respondida: destino %d\n", escolha);

  if (pendente.imdb[0]) {
    desc_remontar_fileiras();
    ilhasalvar_aviso(&pendente, pendenteEntrar);
    memset(&pendente, 0, sizeof pendente);
    pendenteEntrar = 0;
  } else if (lista.n > 0) {
    desc_remontar_fileiras();
  }
  pendenteListaZerar(&restantes);
  pendenteListaZerar(&lista);
  if (!emVoo.ativo) {
    remotaEspera = 0;
    remotaEsperaMs = 0;
  }
  drenarFilaRemota(SDL_GetTicks());
}

int ilhasalvar_perguntar(const CatItem *ci, int entrar) {
  static IlhaModal m;
  IlhaAvisoEx e;
  int i;
  if (!ci || !ci->imdb[0]) return 0;
  if (!entrar) {
    pendenteRemover(ci);
    removerFilaRemota(perfilAtual(), ci->imdb);
    if (perguntaAberta && salvos_mesmo_titulo(ci->imdb, pendente.imdb))
      cancelarPendente();
    return 0;
  }
  if (perguntaAberta) {
    if (dados_dir()[0]) {
      pendenteRegistrar(ci);
      salvos_definir(ci, entrar);
    }
    return 1;
  }
  if (jaFoiPerguntado()) return 0;
  // Sem pasta de dados nao ha como gravar a marca: perguntaria a cada "+".
  if (!dados_dir()[0]) return 0;
  nOpcao = 0;
  opcao[nOpcao++] = AJ_SALVOS_LOCAL;
  if (trakt_ativo()) opcao[nOpcao++] = AJ_SALVOS_TRAKT;
  if (simkl_ativo()) opcao[nOpcao++] = AJ_SALVOS_SIMKL;
  memset(&m, 0, sizeof m);
  snprintf(m.kicker, sizeof m.kicker, "%s", i18n("Primeira vez na lista"));
  snprintf(m.titulo, sizeof m.titulo, "%s", i18n("Onde o + salva?"));
  // Com conta, a Lista do Nuvio tambem vai para o perfil (contapend.c).
  if (sessao_logada())
    snprintf(m.texto, sizeof m.texto, "%s", nOpcao > 1
             ? i18n("A Lista do Nuvio fica nesta TV e no seu perfil da conta. O Trakt e o Simkl guardam também nas contas deles. Dá para mudar em Ajustes.")
             : i18n("O título fica na Lista do Nuvio, nesta TV e no seu perfil da conta."));
  else
  snprintf(m.texto, sizeof m.texto, "%s", nOpcao > 1
           ? i18n("A Lista do Nuvio fica só nesta TV. O Trakt e o Simkl guardam na sua conta, e a lista desta TV também é gravada. Dá para mudar em Ajustes.")
           : i18n("O título fica na Lista do Nuvio, nesta TV. Conecte o Trakt ou o Simkl em Ajustes para guardar também na sua conta."));
  snprintf(m.icone, sizeof m.icone, "aj_bookmark");
  m.tipo = ILHA_ACENTO;
  m.nBotoes = nOpcao > 1 ? nOpcao : 1;
  for (i = 0; i < nOpcao; i++) {
    const char *r = opcao[i] == AJ_SALVOS_LOCAL ? (nOpcao > 1 ? i18n("Lista do Nuvio") : i18n("Salvar na Lista do Nuvio"))
                  : opcao[i] == AJ_SALVOS_TRAKT ? i18n("Trakt") : i18n("Simkl");
    snprintf(m.botao[i], sizeof m.botao[i], "%s", r);
  }
  snprintf(m.rodape, sizeof m.rodape, "%s", i18n("Voltar mantém o padrão."));
  memset(&e, 0, sizeof e);
  e.chave = CHAVE_ONDE; e.tipo = ILHA_ACENTO; e.icone = "aj_bookmark";
  e.texto = i18n("Onde o + salva?"); e.ms = 60000u; e.modal = &m; e.abrir = 1;
  ilha_avisar_ex(&e);
  pendente = *ci;
  pendenteEntrar = entrar;
  perguntaAberta = 1;
  perguntaDesde = SDL_GetTicks();
  // A LISTA LOCAL RECEBE O TITULO JA. Na TV a pergunta espera o OK na pilula
  // (os modais so abrem com OK) e pode ficar ate 60 s sem resposta: sair do
  // app nesse meio perdia o "+". Toda resposta grava a lista local (gravarLista),
  // entao isto nao antecipa escolha nenhuma — o destino remoto e a animacao
  // seguem para a resposta, e a regravacao local dela nao duplica (salvos.c).
  pendenteRegistrar(ci);
  salvos_definir(ci, entrar);
  printf("[ilhasalvar] primeira vez: pergunta na ilha (%d opcoes)\n", nOpcao);
  return 1;
}

void ilhasalvar_acao(const char *chave, int botao) {
  if (!chave || strcmp(chave, CHAVE_ONDE) || !perguntaAberta) return;
  // Com uma opcao so o botao confirma o padrao: nao troca o que esta em Ajustes
  // (o padrao e o Trakt, que sem conta cai na lista local e segue valendo
  // quando ela for ligada).
  concluir(nOpcao > 1 && botao >= 1 && botao <= nOpcao ? opcao[botao - 1] : -1);
}

void ilhasalvar_passo(Uint32 agora) {
  // VOLTAR: o modal recolheu sem entregar botao. Mantem o padrao e salva.
  if (perguntaAberta && agora - perguntaDesde > 600u && !ilha_tem(CHAVE_ONDE) &&
      !ilha_modal_aberto() && !ilha_modal_visivel())
    concluir(-1);
  drenarFilaRemota(agora);
}
