#include "rede.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static unsigned char visto[64];
static size_t visto_n;
static int chamou;

char *nv_host_http_limit_cancel_bin(const char *verbo, const char *url, const char *cabs,
                         const void *corpo, size_t n_corpo, int prazoMs, size_t maxBytes,
                         int (*parar)(void *), void *context,
                         int *status, int *retryAfter, long *n, char *erro, size_t nErro) {
  (void)url; (void)cabs; (void)prazoMs; (void)maxBytes; (void)parar; (void)context;
  (void)retryAfter; (void)erro; (void)nErro;
  assert(verbo && !strcmp(verbo, "POST"));
  assert(n_corpo <= sizeof visto);
  memcpy(visto, corpo, n_corpo); visto_n = n_corpo; chamou = 1;
  if (status) *status = 200;
  if (n) *n = 2;
  char *r = malloc(3);
  assert(r); memcpy(r, "ok", 3);
  return r;
}

int main(void) {
  const unsigned char gz[] = { 0x1f, 0x8b, 0x00, 0x61, 0x00, 0x62, 0xff };
  RedePedido p; RedeResposta r;
  memset(&p, 0, sizeof p);
  p.metodo = "POST";
  p.url = "https://example.invalid/upload";
  p.corpo = gz;
  p.n_corpo = sizeof gz;
  p.prazo_ms = 1000;
  assert(rede_pedir(&p, &r) == 1);
  assert(r.erro == REDE_OK);
  assert(r.status == 200);
  assert(r.n_corpo == 2);
  assert(r.corpo && !memcmp(r.corpo, "ok", 2));
  assert(chamou == 1);
  assert(visto_n == sizeof gz);
  assert(!memcmp(visto, gz, sizeof gz));
  rede_resposta_limpar(&r);
  puts("PASS ios binary body keeps embedded NUL bytes");
  return 0;
}
