#include "watchstate_envio.h"
#include "addonurl.h"
#include "addons.h"
#include "dados.h"
#include "perfis.h"
#include "rede.h"
#include "sessao.h"
#include "vistoep.h"
#include <ctype.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define ARQ_FILA "watchstate_fila.txt"
#define WS_PULL_CACHE_MAX 8

typedef void (*WsVistoOuvinte)(const char *imdb, const char *tipo,
                               const VistoPar *pares, int n, int visto);
__attribute__((weak)) void visto_ao_marcar(WsVistoOuvinte fn) { (void)fn; }

static pthread_mutex_t trava = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t  acorda = PTHREAD_COND_INITIALIZER;
static WsFila *fila;
static int     iniciado;
static int     suprimirVisto;
static long long ultVistoMs;

typedef struct {
  int        usado;
  char       destino[20];
  char       versao[WS_VERSAO_MAX];
  long long  buscadoS;
  long long  bloqueadoAteS;
  int        ttlS;
  WsPullItem items[WS_PULL_MAX];
  int        nItems;
  int        valido;
} WsPullCache;

static pthread_mutex_t pullTrava = PTHREAD_MUTEX_INITIALIZER;
static WsPullCache *pullCache;

// Com a trava. Diario pequeno (<= WS_FILA_MAX linhas): regravar inteiro basta.
static void gravar(void) {
  char *s = fila->n ? ws_fila_serializar(fila) : NULL;
  if (s) { dados_gravar(ARQ_FILA, s); free(s); }
  else if (!fila->n) dados_apagar(ARQ_FILA);
}

typedef struct {
  int sondado;
  char base[NV_ADDON_URL_MAX], destino[20];
  WsDecl decl;
} Destino;

// Com a trava da lista, copia tudo: nenhum ponteiro para um slot sobrevive.
static int copiarDestino(int i, Destino *s) {
  if (perfis_ativo() != perfis_ativo_addons() || !addons_ativo(i)) return 0;
  memset(s, 0, sizeof *s);
  snprintf(s->base, sizeof s->base, "%s", addons_base(i));
  s->sondado = addons_sondado(i);
  addons_watchstate(i, &s->decl);
  ws_destino(s->base, sessao_usuario(), perfis_ativo(), s->destino);
  return 1;
}

// O manifesto pode ainda estar por sondar no arranque.
static int destinoAtual(const char *addon, Destino *s) {
  int i, achou = 0;
  addons_lista_travar();
  for (i = 0; i < addons_n(); i++) {
    if (copiarDestino(i, s) && !strcmp(s->destino, addon)) { achou = 1; break; }
  }
  addons_lista_destravar();
  return achou;
}

static int autorizado(const char *addon, void *u) {
  Destino s;
  (void)u;
  return destinoAtual(addon, &s);
}

// Chamado por ws_fila_passo COM a trava: solta durante o pedido para o desenho
// poder enfileirar sem esperar os 15 s de um addon fora do ar.
static int enviaReal(const char *addon, const char *caminho, const char *corpo,
                     int *retryAfterS, void *u) {
  static const char *const cab[] = {"Content-Type: application/json", NULL};
  RedePedido p;
  RedeResposta r;
  char url[NV_ADDON_PEDIDO_MAX];
  Destino s, atual;
  int st = 0;
  (void)u;
  // FORA DA LISTA DE AGORA NAO E ERRO DO ADDON nem ordem de descarte: no
  // arranque o diario e lido com a lista do PACOTE (art/addons.txt, a de
  // exemplo), que nao e a lista da conta — o pendente do addon da conta fica
  // segurado (WS_AUSENTE) ate a lista certa voltar, e nada e POSTado nem
  // perdido antes disso. Quem o usuario tirou de verdade ja foi podado na
  // hora, por quem tirou (addons_definir_lista/addons_esquecer/addons_alternar).
  if (!destinoAtual(addon, &s)) return WS_AUSENTE;
  if (!s.decl.push) return s.sondado ? 410 : WS_AUSENTE;
  if (s.decl.viewers || !ws_base_segura(s.base) ||
      nv_addon_url(url, sizeof url, s.base, "%s", caminho) <= 0 || !url[0]) return 410;
  memset(&p, 0, sizeof p);
  p.metodo = "POST"; p.url = url; p.cabecalhos = cab;
  p.corpo = corpo; p.n_corpo = strlen(corpo);
  p.prazo_ms = 15000; p.seguir = 0;
  // A UI pode reordenar ou substituir a lista antes da poda. Revalida a
  // identidade em toda a lista; o pedido usa somente a copia de A.
  if (!destinoAtual(s.destino, &atual) || strcmp(atual.base, s.base)) return 410;
  pthread_mutex_unlock(&trava);
  rede_pedir(&p, &r);
  if (r.erro == REDE_OK) st = r.status;   // 4xx/5xx e resposta; 0 = rede ou prazo
  *retryAfterS = r.retry_after_s > 0 ? r.retry_after_s : 0;
  rede_resposta_limpar(&r);
  pthread_mutex_lock(&trava);
  return st;
}

static void *fio(void *arg) {
  (void)arg;
  pthread_mutex_lock(&trava);
  for (;;) {
    long long agora = (long long)time(NULL), prox;
    // Expiracao e WS_AUSENTE tambem alteram a fila, mesmo sem pedido.
    if (fila->n) { ws_fila_passo(fila, agora, enviaReal, NULL); gravar(); }
    prox = ws_fila_proxima(fila);
    if (prox < 0) pthread_cond_wait(&acorda, &trava);
    else {
      struct timespec ate;
      agora = (long long)time(NULL);
      if (prox <= agora) continue;
      ate.tv_sec = (time_t)prox; ate.tv_nsec = 0;
      pthread_cond_timedwait(&acorda, &trava, &ate);
    }
  }
  return NULL;
}

static void aoMarcarVisto(const char *imdb, const char *tipo,
                          const VistoPar *pares, int n, int visto);

static void pullPodar(int (*ainda)(const char *addon, void *u), void *u) {
  int i;
  pthread_mutex_lock(&pullTrava);
  if (pullCache) {
    for (i = 0; i < WS_PULL_CACHE_MAX; i++)
      if (pullCache[i].usado && (!ainda || !ainda(pullCache[i].destino, u)))
        memset(&pullCache[i], 0, sizeof pullCache[i]);
  }
  pthread_mutex_unlock(&pullTrava);
}

void wsenvio_iniciar(void) {
  static int ouvinteLigado;
  int ligarOuvinte = 0;
  pthread_t t;
  char *txt;
  pthread_mutex_lock(&trava);
  if (!ouvinteLigado) {
    ouvinteLigado = 1;
    ligarOuvinte = 1;
  }
  if (!iniciado) {
    iniciado = 1;
    fila = calloc(1, sizeof *fila);
    if (fila && (rede_pedido_capacidades() & REDE_CAP_CORPO) &&
        pthread_create(&t, NULL, fio, NULL) == 0) {
      pthread_detach(t);
      // O diario entra INTEIRO. Nenhuma poda aqui: no arranque a lista de
      // agora e a do PACOTE (o addons_carregar do art/addons.txt roda antes
      // desta linha), e podar contra ela apagava o pendente dos addons da
      // CONTA em todo boot — o destino (base+conta+perfil) nunca casava.
      // Quem a lista de agora nao conhece fica segurado no envio (WS_AUSENTE)
      // ate a lista da conta voltar; quem o usuario tirou e podado na hora,
      // por quem tirou.
      if ((txt = dados_ler(ARQ_FILA))) { ws_fila_carregar(fila, txt); free(txt); }
      pthread_cond_signal(&acorda);
    } else { free(fila); fila = NULL; }
  }
  pthread_mutex_unlock(&trava);
  if (ligarOuvinte) visto_ao_marcar(aoMarcarVisto);
}

// Poda o diario EM DISCO, com o fio ainda nao nascido.
static void podarDisco(int (*ainda)(const char *addon, void *u), void *u) {
  char *txt = dados_ler(ARQ_FILA);
  WsFila f = {0};
  if (txt) { ws_fila_carregar(&f, txt); free(txt); }
  ws_fila_podar(&f, ainda, u);
  { char *s = f.n ? ws_fila_serializar(&f) : NULL;
    if (s) { dados_gravar(ARQ_FILA, s); free(s); }
    else dados_apagar(ARQ_FILA); }
  ws_fila_limpar(&f);
}

void wsenvio_podar(void) {
  pthread_mutex_lock(&trava);
  if (fila) { ws_fila_podar(fila, autorizado, NULL); gravar(); }
  else podarDisco(autorizado, NULL);
  pthread_mutex_unlock(&trava);
  pullPodar(autorizado, NULL);
}

// 0 = e ESTE destino e sai do diario; o resto fica.
static int naoDestino(const char *addon, void *u) { return strcmp(addon, (const char *)u); }

void wsenvio_podar_addon(const char *base) {
  char destino[20];
  if (!base || !base[0]) return;
  ws_destino(base, sessao_usuario(), perfis_ativo(), destino);
  pthread_mutex_lock(&trava);
  if (fila) { ws_fila_podar(fila, naoDestino, destino); gravar(); }
  else podarDisco(naoDestino, destino);
  pthread_mutex_unlock(&trava);
  pullPodar(naoDestino, destino);
}

void wsenvio_suprimir_visto(int ativar) {
  pthread_mutex_lock(&trava);
  if (ativar) suprimirVisto++;
  else if (suprimirVisto > 0) suprimirVisto--;
  pthread_mutex_unlock(&trava);
}

static int imdbValido(const char *imdb) {
  size_t i, l;
  if (!imdb || imdb[0] != 't' || imdb[1] != 't' || !isdigit((unsigned char)imdb[2]))
    return 0;
  l = strlen(imdb);
  if (l < 3 || l >= 16) return 0;
  for (i = 2; i < l; i++) if (!isdigit((unsigned char)imdb[i])) return 0;
  return 1;
}

static void emitirLote(const WsEvento *evs, int nEvs);

#if defined(__GNUC__) || defined(__clang__)
__attribute__((weak))
#endif
long long wsenvio_agora_ms(void) {
  struct timespec ts;
  if (clock_gettime(CLOCK_REALTIME, &ts) == 0)
    return (long long)ts.tv_sec * 1000LL + (long long)(ts.tv_nsec / 1000000L);
  return (long long)time(NULL) * 1000LL;
}

void wsenvio_marcar_visto(const char *imdb, const char *tipo,
                          const short *temps, const short *eps, int n, int visto) {
  int sup, i, lim, emitidos = 0;
  long long agoraMs, ms;
  WsEvento *lote;
  if (!imdbValido(imdb) || perfis_ativo() != perfis_ativo_addons()) return;
  ms = wsenvio_agora_ms();
  if (ms < 1000LL) ms = 1000LL;
  pthread_mutex_lock(&trava);
  sup = suprimirVisto;
  if (!sup) {
    if (ms <= ultVistoMs) ms = ultVistoMs + 1;
    ultVistoMs = ms;
  }
  pthread_mutex_unlock(&trava);
  if (sup) return;
  agoraMs = ms;
  if (n <= 0) {
    WsEvento e;
    if (tipo && tipo[0] && strcmp(tipo, "movie")) return;
    memset(&e, 0, sizeof e);
    e.ev = visto ? WS_PLAYED : WS_UNPLAYED;
    snprintf(e.tipo, sizeof e.tipo, "movie");
    snprintf(e.metaId, sizeof e.metaId, "%s", imdb);
    snprintf(e.videoId, sizeof e.videoId, "%s", imdb);
    snprintf(e.imdb, sizeof e.imdb, "%s", imdb);
    e.atMs = agoraMs;
    e.posMs = -1;
    e.durMs = 0;
    e.played = visto ? 1 : 0;
    e.season = e.episode = -1;
    emitirLote(&e, 1);
    return;
  }
  if (!temps || !eps) return;
  lim = n > 8192 ? 8192 : n;
  lote = calloc((size_t)lim, sizeof *lote);
  if (!lote) return;
  for (i = 0; i < lim; i++) {
    WsEvento *e = &lote[emitidos];
    if (temps[i] < 0 || eps[i] <= 0) continue;
    memset(e, 0, sizeof *e);
    e->ev = visto ? WS_PLAYED : WS_UNPLAYED;
    snprintf(e->tipo, sizeof e->tipo, "series");
    snprintf(e->metaId, sizeof e->metaId, "%s", imdb);
    snprintf(e->videoId, sizeof e->videoId, "%s:%d:%d", imdb, (int)temps[i], (int)eps[i]);
    snprintf(e->imdb, sizeof e->imdb, "%s", imdb);
    e->atMs = agoraMs;
    e->posMs = -1;
    e->durMs = 0;
    e->played = visto ? 1 : 0;
    e->season = (int)temps[i];
    e->episode = (int)eps[i];
    emitidos++;
  }
  if (emitidos > 0) emitirLote(lote, emitidos);
  free(lote);
}

static void aoMarcarVisto(const char *imdb, const char *tipo,
                          const VistoPar *pares, int n, int visto) {
  int i, lim;
  short *temps, *eps;
  if (n <= 0 || !pares) {
    wsenvio_marcar_visto(imdb, tipo, NULL, NULL, 0, visto);
    return;
  }
  lim = n > 8192 ? 8192 : n;
  temps = malloc(sizeof *temps * (size_t)lim);
  eps = malloc(sizeof *eps * (size_t)lim);
  if (temps && eps) {
    for (i = 0; i < lim; i++) { temps[i] = pares[i].temporada; eps[i] = pares[i].episodio; }
    wsenvio_marcar_visto(imdb, tipo, temps, eps, lim, visto);
  }
  free(temps);
  free(eps);
}

static WsPullCache *pullSlot(const char *destino, int criar) {
  int i, livre = -1, maisVelho = 0;
  if (!pullCache && criar) pullCache = calloc(WS_PULL_CACHE_MAX, sizeof *pullCache);
  if (!pullCache) return NULL;
  for (i = 0; i < WS_PULL_CACHE_MAX; i++) {
    if (pullCache[i].usado && !strcmp(pullCache[i].destino, destino)) return &pullCache[i];
    if (!pullCache[i].usado && livre < 0) livre = i;
    if (pullCache[i].usado && pullCache[i].buscadoS < pullCache[maisVelho].buscadoS) maisVelho = i;
  }
  if (!criar) return NULL;
  if (livre < 0) livre = maisVelho;
  memset(&pullCache[livre], 0, sizeof pullCache[livre]);
  pullCache[livre].usado = 1;
  snprintf(pullCache[livre].destino, sizeof pullCache[livre].destino, "%s", destino);
  return &pullCache[livre];
}

int wsenvio_puxar_items(WsPullItem *out, int max) {
  Destino *alvos;
  int i, n, nAlvos = 0, totalOut = 0;
  long long agora;
  if (!out || max <= 0 || !(rede_pedido_capacidades() & REDE_CAP_CORPO) ||
      perfis_ativo() != perfis_ativo_addons())
    return 0;
  alvos = calloc(ADDONS_MAX, sizeof *alvos);
  if (!alvos) return 0;
  addons_lista_travar();
  n = addons_n();
  for (i = 0; i < n && nAlvos < ADDONS_MAX; i++) {
    Destino s;
    if (copiarDestino(i, &s) && s.base[0] && s.sondado &&
        ws_decl_aceita_pull(&s.decl, WS_PULL_ITEMS))
      alvos[nAlvos++] = s;
  }
  addons_lista_destravar();
  if (!nAlvos) { free(alvos); return 0; }

  agora = (long long)time(NULL);
  for (i = 0; i < nAlvos; i++) {
    Destino *a = &alvos[i];
    char since[WS_VERSAO_MAX] = "", url[NV_ADDON_PEDIDO_MAX];
    int precisaRede = 1;
    WsPullCache *c;
    pthread_mutex_lock(&pullTrava);
    c = pullSlot(a->destino, 0);
    if (c) {
      if (agora < c->bloqueadoAteS) precisaRede = 0;
      else if (c->valido && c->ttlS > 0 && agora >= c->buscadoS &&
               agora - c->buscadoS < c->ttlS)
        precisaRede = 0;
      if (c->valido && c->versao[0]) snprintf(since, sizeof since, "%s", c->versao);
    }
    pthread_mutex_unlock(&pullTrava);
    if (!precisaRede) continue;
    if (!ws_pull_url(a->base, since[0] ? since : NULL, url, sizeof url)) continue;
    {
      RedePedido p = {0};
      RedeResposta r = {0};
      p.metodo = "GET";
      p.url = url;
      p.prazo_ms = 10000;
      p.seguir = 0;
      rede_pedir(&p, &r);
      agora = (long long)time(NULL);
      if (r.erro == REDE_OK && r.status == 200 && r.corpo) {
        WsPullResp *resp = calloc(1, sizeof *resp);
        Destino atual;
        if (resp && ws_pull_ler(r.corpo, resp)) {
          if (destinoAtual(a->destino, &atual) && !strcmp(atual.base, a->base) &&
              ws_decl_aceita_pull(&atual.decl, WS_PULL_ITEMS)) {
            pthread_mutex_lock(&pullTrava);
            c = pullSlot(a->destino, 1);
            if (c) {
              int ttl = atual.decl.pullTtlS > 0 ? atual.decl.pullTtlS : 300;
              c->valido = 1;
              c->buscadoS = agora;
              c->bloqueadoAteS = 0;
              c->ttlS = ttl > 86400 ? 86400 : ttl;
              if (resp->versao[0]) snprintf(c->versao, sizeof c->versao, "%s", resp->versao);
              if (resp->temItems) {
                c->nItems = resp->nItems < WS_PULL_MAX ? resp->nItems : WS_PULL_MAX;
                if (c->nItems > 0) {
                  int k;
                  memcpy(c->items, resp->items, sizeof *c->items * (size_t)c->nItems);
                  for (k = 0; k < c->nItems; k++) {
                    if (c->items[k].atS > agora + 86400) c->items[k].atS = agora + 86400;
                  }
                }
              }
            }
            pthread_mutex_unlock(&pullTrava);
          }
        } else if (destinoAtual(a->destino, &atual) && !strcmp(atual.base, a->base) &&
                   ws_decl_aceita_pull(&atual.decl, WS_PULL_ITEMS)) {
          pthread_mutex_lock(&pullTrava);
          c = pullSlot(a->destino, 1);
          if (c) c->bloqueadoAteS = agora + 60;
          pthread_mutex_unlock(&pullTrava);
        }
        free(resp);
      } else if (r.erro == REDE_OK && (r.status == 401 || r.status == 403 || r.status == 404)) {
        Destino atual;
        if (destinoAtual(a->destino, &atual) && !strcmp(atual.base, a->base) &&
            ws_decl_aceita_pull(&atual.decl, WS_PULL_ITEMS)) {
          pthread_mutex_lock(&pullTrava);
          c = pullSlot(a->destino, 1);
          if (c) {
            c->nItems = 0;
            c->versao[0] = 0;
            c->valido = 0;
            c->bloqueadoAteS = agora + 60;
          }
          pthread_mutex_unlock(&pullTrava);
        }
      } else {
        Destino atual;
        if (destinoAtual(a->destino, &atual) && !strcmp(atual.base, a->base) &&
            ws_decl_aceita_pull(&atual.decl, WS_PULL_ITEMS)) {
          long long espera = r.retry_after_s > 60 ? (r.retry_after_s > 3600 ? 3600 : r.retry_after_s) : 60;
          pthread_mutex_lock(&pullTrava);
          c = pullSlot(a->destino, 1);
          if (c) c->bloqueadoAteS = agora + espera;
          pthread_mutex_unlock(&pullTrava);
        }
      }
      rede_resposta_limpar(&r);
    }
  }

  pthread_mutex_lock(&pullTrava);
  for (i = 0; i < nAlvos; i++) {
    WsPullCache *c = pullSlot(alvos[i].destino, 0);
    int k;
    if (!c || !c->valido) continue;
    for (k = 0; k < c->nItems; k++) {
      const WsPullItem *it = &c->items[k];
      int j, dup = -1;
      for (j = 0; j < totalOut; j++) {
        if (!strcmp(out[j].videoId, it->videoId)) { dup = j; break; }
      }
      if (dup >= 0) {
        if (it->atS > out[dup].atS) out[dup] = *it;
        continue;
      }
      if (totalOut < max) {
        out[totalOut++] = *it;
      } else {
        int maisVelho = 0;
        for (j = 1; j < totalOut; j++)
          if (out[j].atS < out[maisVelho].atS) maisVelho = j;
        if (it->atS > out[maisVelho].atS) out[maisVelho] = *it;
      }
    }
  }
  pthread_mutex_unlock(&pullTrava);
  for (i = 1; i < totalOut; i++) {
    WsPullItem tmp = out[i];
    int j = i - 1;
    while (j >= 0 && out[j].atS < tmp.atS) { out[j + 1] = out[j]; j--; }
    out[j + 1] = tmp;
  }
  free(alvos);
  return totalOut;
}

static void emitirLote(const WsEvento *evs, int nEvs) {
  Destino *dests;
  int i, n, nDest = 0, novo = 0;
  if (!evs || nEvs <= 0 || !(rede_pedido_capacidades() & REDE_CAP_CORPO)) return;
  // viewers:false manda o evento para o dono da configuracao do addon. Perfil
  // que usa os addons de outro nao empurra o que ele assiste para esse dono.
  if (perfis_ativo() != perfis_ativo_addons()) return;
  dests = calloc(ADDONS_MAX, sizeof *dests);
  if (!dests) return;
  wsenvio_iniciar();
  addons_lista_travar();
  n = addons_n();
  for (i = 0; i < n && nDest < ADDONS_MAX; i++) {
    Destino s;
    if (copiarDestino(i, &s) && s.base[0]) dests[nDest++] = s;
  }
  addons_lista_destravar();
  for (i = 0; i < nDest; i++) {
    const Destino *d = &dests[i];
    int k;
    for (k = 0; k < nEvs; k++) {
      const WsEvento *e = &evs[k];
      char url[NV_ADDON_PEDIDO_MAX], id[WS_ID_MAX + 64], corpo[1024];
      if (!ws_decl_aceita(&d->decl, e->ev, e->tipo, e->metaId, e->videoId)) continue;
      if (!ws_url(d->base, e, url, sizeof url) || !ws_id(e, id, sizeof id) ||
          !ws_corpo(e, corpo, sizeof corpo)) continue;
      // Tira a base e a query; nenhuma credencial entra no diario.
      { size_t lb = strcspn(d->base, "?");
        char *q;
        while (lb && d->base[lb - 1] == '/') lb--;
        memmove(url, url + lb, strlen(url + lb) + 1);
        if ((q = strchr(url, '?'))) *q = 0;
      }
      pthread_mutex_lock(&trava);
      if (fila && autorizado(d->destino, NULL) &&
          ws_fila_empurrar(fila, d->destino, url, id, corpo, (long long)time(NULL))) novo = 1;
      pthread_mutex_unlock(&trava);
    }
  }
  free(dests);
  if (novo) {
    pthread_mutex_lock(&trava);
    if (fila) gravar();
    pthread_cond_signal(&acorda);
    pthread_mutex_unlock(&trava);
  }
}

void wsenvio_emitir(const WsEvento *e) {
  if (e) emitirLote(e, 1);
}
