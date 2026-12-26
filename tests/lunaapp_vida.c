// Regressao portavel da posse dos contextos do libhelpers webOS: resposta sem
// callback nao aloca; resposta unica com callback se libera na resposta; a
// assinatura e cancelada e reutiliza armazenamento estatico em vez de empilhar
// contextos a cada ciclo de player.
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

static int alocVivos;
static void libertar_real(void *p) { free(p); }
static void *calloc_teste(size_t n, size_t z) {
  void *p = malloc(n * z);
  if (p) memset(p, 0, n * z);
  if (p) alocVivos++;
  return p;
}
static void free_teste(void *p) {
  if (p) alocVivos--;
  libertar_real(p);
}
#define calloc calloc_teste
#define free free_teste
#include "../src/lunaapp.c"
#undef calloc
#undef free

static int chamadas, cancelamentos, respostasUma, respostasSub;
static NvHCtx *ctxUma, *ctxSub;
static const char *ultimaUma, *ultimaSub;
static void *ctxSubUsuario;
static int chamadasSemCallback;

static int fakeCall(const char *uri, const char *carga, NvHCtx *ctx) {
  (void)carga;
  chamadas++;
  assert(ctx->pub == 1);
  if (!strcmp(uri, "sub")) {
    assert(ctx->multiple == 1 && ctx->cb);
    ctxSub = ctx;
  } else if (!strcmp(uri, "sem-callback")) {
    assert(!ctx->cb && !ctx->multiple);
    chamadasSemCallback++;
  } else {
    assert(!ctx->multiple && ctx->cb);
    ctxUma = ctx;
  }
  return 0;
}
static const char *fakeMsg(void *m) { return (const char *)m; }
// Literais de string NAO servem de sentinela comparada direto: fundir ou
// nao duas ocorrencias e unspecified (clang -Werror,-Wstring-compare). O
// endereco unico mora nestas estaticas — e o que o fluxo de ctx opaco mede.
static void *sentUma = (void *)"usuario-uma";
static void *sentGer1 = (void *)"geracao-1";
static int fakeUnreg(NvHCtx *ctx) {
  assert(ctx == ctxSub);
  cancelamentos++;
  return 0;
}
static void cbUma(const char *p, void *ctx) {
  respostasUma++;
  ultimaUma = p;
  assert(ctx == sentUma);
}
static void cbSub(const char *p, void *ctx) {
  respostasSub++;
  ultimaSub = p;
  ctxSubUsuario = ctx;
}

int main(void) {
  nv_lunaapp_testar((void *)fakeCall, (void *)fakeMsg, (void *)fakeUnreg);

  assert(nv_lunaapp_chamar("sem-callback", "{}", NULL, NULL));
  assert(chamadasSemCallback == 1);
  assert(alocVivos == 0);   // responseScreenSaverRequest nao vaza um par por evento

  assert(nv_lunaapp_chamar("uma", "{}", cbUma, sentUma));
  assert(alocVivos == 1 && ctxUma);
  ctxUma->cb(NULL, (void *)"carga-uma", ctxUma);
  assert(respostasUma == 1 && ultimaUma && !strcmp(ultimaUma, "carga-uma"));
  assert(alocVivos == 0);   // a resposta unica libera contexto e pedido

  assert(nv_lunaapp_assinar("sub", "{}", cbSub, sentGer1));
  assert(ctxSub && alocVivos == 0);   // assinatura reutiliza armazenamento estatico
  ctxSub->cb(NULL, (void *)"ativa", ctxSub);
  assert(respostasSub == 1 && ctxSubUsuario == sentGer1);
  nv_lunaapp_cancelar_assinatura();
  assert(cancelamentos == 1);

  NvHCtx *vistos[LUNAAPP_SUB_SLOTS];
  int nVistos = 0;
  for (int i = 0; i < 40; i++) {
    int novo = 1;
    assert(nv_lunaapp_assinar("sub", "{}", cbSub, (void *)(uintptr_t)(i + 2)));
    for (int j = 0; j < nVistos; j++) if (vistos[j] == ctxSub) novo = 0;
    if (novo) {
      assert(nVistos < LUNAAPP_SUB_SLOTS);   // armazenamento estatico limitado
      vistos[nVistos++] = ctxSub;
    }
    nv_lunaapp_cancelar_assinatura();
  }
  assert(cancelamentos == 41);
  assert(alocVivos == 0);

  int antes = respostasSub;
  ctxSub->cb(NULL, (void *)"tarde", ctxSub);   // resposta atrasada apos cancelar
  assert(respostasSub == antes);

  puts("lunaapp_vida: resposta unica sem leak e assinatura cancelada/reutilizada");
  return 0;
}
