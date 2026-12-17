// Ver lunaapp.h. A posse dos contextos segue o contrato visivel nos consumidores
// publicos do libhelpers (Kodi e Stremio webOS): quem assina mantem o HContext
// vivo e chama HUnregisterServiceCallback; uma chamada sem callback pode usar um
// HContext de pilha; uma chamada com callback de resposta unica e liberada na
// resposta. Ficar com um HContext novo por reproducao era um vazamento real e,
// pior, empilhava assinaturas do screensaver no servico de energia.
#include "lunaapp.h"
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifndef _WIN32
#include <dlfcn.h>
#endif

/* Layout publico do HContext do webos-userland/libhelpers. O terceiro
 * argumento do callback e observado como o proprio contexto; u aponta para o
 * mesmo invólucro para o caso de uma variante passar userdata. */
typedef struct NvHCtx {
  int (*cb)(void *sh, void *msg, struct NvHCtx *ctx);
  void *u;
  void *reservado;
  int multiple;
  int pub;
  unsigned long token;
} NvHCtx;

static int (*hCall)(const char *, const char *, NvHCtx *);
static const char *(*hMsg)(void *);
static int (*hUnreg)(NvHCtx *);

#ifndef _WIN32
static void iniciar(void) {
  void *lib = dlopen("libhelpers.so.2", RTLD_NOW);
  if (!lib) lib = dlopen("libhelpers.so", RTLD_NOW);
  if (lib && !hCall) {   // NV_LUNAAPP_TEST pode ter injetado a implementacao
    *(void **)(&hCall) = dlsym(lib, "HLunaServiceCall");
    *(void **)(&hMsg) = dlsym(lib, "HLunaServiceMessage");
    *(void **)(&hUnreg) = dlsym(lib, "HUnregisterServiceCallback");
  }
  if (!hCall || !hMsg || !hUnreg) {
    hCall = NULL;
    printf("[lunaapp] libhelpers indisponivel ou incompleto\n");
    fflush(stdout);
  }
}
#endif

int nv_lunaapp_pronto(void) {
#ifndef _WIN32
  static pthread_once_t once = PTHREAD_ONCE_INIT;
  pthread_once(&once, iniciar);
  return hCall != NULL;
#else
  return 0;
#endif
}

/* Resposta unica com callback: o invólucro vive ate a unica resposta e morre
 * nela, como no helper_send do Stremio webOS. */
typedef struct NvLunaUma {
  NvHCtx h;
  NvLunaAppCb cb;
  void *ctx;
} NvLunaUma;

static int umaResposta(void *sh, void *msg, NvHCtx *c) {
  NvLunaUma *u = (NvLunaUma *)c;
  (void)sh;
  if (u && u->cb) u->cb(hMsg(msg), u->ctx);
  free(u);
  return 1;
}

int nv_lunaapp_chamar(const char *uri, const char *carga, NvLunaAppCb cb, void *ctx) {
  NvLunaUma *u;
  int r;
  if (!nv_lunaapp_pronto() || !uri || !carga) return 0;
  if (!cb) {
    /* Kodi chama responseScreenSaverRequest exatamente assim: sem callback o
     * contexto nao precisa sobreviver ao retorno sincrono de HLunaServiceCall. */
    NvHCtx c;
    memset(&c, 0, sizeof c);
    c.pub = 1;
    r = hCall(uri, carga, &c);
    if (r != 0) printf("[lunaapp] %s falhou: %d\n", uri, r);
    return r == 0;
  }
  u = calloc(1, sizeof *u);
  if (!u) return 0;
  u->cb = cb; u->ctx = ctx;
  u->h.cb = umaResposta; u->h.u = u; u->h.pub = 1;
  r = hCall(uri, carga, &u->h);
  if (r != 0) {
    printf("[lunaapp] %s falhou: %d\n", uri, r);
    fflush(stdout);
    free(u);
    return 0;
  }
  return 1;
}

/* A assinatura do processo e uma so (clientName unico). Os invólucros sao
 * estaticos e revezados: cancelar nunca devolve ao helper um ponteiro morto, e
 * uma resposta atrasada da geracao anterior encontra o proprio compartimento
 * vazio em vez de herdar a geracao nova. */
#define LUNAAPP_SUB_SLOTS 4
typedef struct NvLunaAssinatura {
  NvHCtx h;
  NvLunaAppCb cb;
  void *ctx;
  int ativa;
} NvLunaAssinatura;
static NvLunaAssinatura subs[LUNAAPP_SUB_SLOTS];
static pthread_mutex_t subTrava = PTHREAD_MUTEX_INITIALIZER;
static int subAtual = -1, subProx;

static int subResposta(void *sh, void *msg, NvHCtx *c) {
  NvLunaAssinatura *s = (NvLunaAssinatura *)c;
  NvLunaAppCb cb;
  void *ctx;
  (void)sh;
  pthread_mutex_lock(&subTrava);
  cb = s ? s->cb : NULL;
  ctx = s ? s->ctx : NULL;
  pthread_mutex_unlock(&subTrava);
  if (cb) cb(hMsg(msg), ctx);
  return 1;
}

int nv_lunaapp_assinar(const char *uri, const char *carga, NvLunaAppCb cb, void *ctx) {
  NvLunaAssinatura *s;
  int r;
  if (!nv_lunaapp_pronto() || !uri || !carga || !cb) return 0;
  nv_lunaapp_cancelar_assinatura();
  s = &subs[subProx];
  subAtual = subProx;
  subProx = (subProx + 1) % LUNAAPP_SUB_SLOTS;
  pthread_mutex_lock(&subTrava);
  memset(s, 0, sizeof *s);
  s->cb = cb; s->ctx = ctx;
  s->h.cb = subResposta; s->h.u = s; s->h.pub = 1; s->h.multiple = 1;
  pthread_mutex_unlock(&subTrava);
  r = hCall(uri, carga, &s->h);
  if (r != 0) {
    printf("[lunaapp] assinatura %s falhou: %d\n", uri, r);
    fflush(stdout);
    if (hUnreg) (void)hUnreg(&s->h);   // como no Kodi: a chamada pode ter registrado antes de falhar
    pthread_mutex_lock(&subTrava);
    memset(s, 0, sizeof *s);
    pthread_mutex_unlock(&subTrava);
    subAtual = -1;
    return 0;
  }
  pthread_mutex_lock(&subTrava);
  s->ativa = 1;
  pthread_mutex_unlock(&subTrava);
  return 1;
}

void nv_lunaapp_cancelar_assinatura(void) {
  NvLunaAssinatura *s;
  if (subAtual < 0) return;
  s = &subs[subAtual];
  subAtual = -1;
  if (!s->ativa) return;
  if (hUnreg && hUnreg(&s->h) != 0)
    printf("[lunaapp] cancelamento da assinatura falhou\n");
  pthread_mutex_lock(&subTrava);
  s->ativa = 0;
  s->cb = NULL;
  s->ctx = NULL;
  pthread_mutex_unlock(&subTrava);
}

#ifdef NV_LUNAAPP_TEST
void nv_lunaapp_testar(void *chamar, void *mensagem, void *cancelar) {
  hCall = (int (*)(const char *, const char *, NvHCtx *))chamar;
  hMsg = (const char *(*)(void *))mensagem;
  hUnreg = (int (*)(NvHCtx *))cancelar;
  memset(subs, 0, sizeof subs);
  subAtual = -1;
  subProx = 0;
}
#endif
