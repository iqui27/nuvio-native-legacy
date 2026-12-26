#include "../src/liveturbo.h"
#include <assert.h>
#include <stdio.h>
/* O teste e das regras puras: a rede fica de fora. */
#include "../src/rede.h"
int ajustes_livetv_resolucao(void) { return 0; }
int ajustes_livetv_turbo(void) { return 0; }
int rede_pedir(const RedePedido *p, RedeResposta *r) { (void)p; (void)r; return 0; }
void rede_resposta_limpar(RedeResposta *r) { (void)r; }
int rede_baixar_fluxo(const char *u, int s, const char *const *c, int (*cb)(const char *, size_t, void *), void *x, long long m, int *st, long long *b) {
  (void)u; (void)s; (void)c; (void)cb; (void)x; (void)m; (void)st; (void)b; return 0; }
int main(void) {
  assert(!liveturbo_disponivel());                        // nas TVs, so com o ajuste ligado
  assert(liveturbo_paralelos_regra(3, 5, 90, 0) == 4);    // apertado: soma uma conexao
  assert(liveturbo_paralelos_regra(5, 5, 90, 0) == 5);    // nunca passa do teto
  assert(liveturbo_paralelos_regra(3, 5, 250, 0) == 3);   // com folga, nao pede mais
  assert(liveturbo_paralelos_regra(3, 5, 0, 3) == 2);     // tres recusas: menos uma
  assert(liveturbo_paralelos_regra(1, 5, 0, 9) == 1);     // nunca zero
  assert(liveturbo_esconder_regra(10, 2) == 2);
  assert(liveturbo_esconder_regra(4, 2) == 1);            // o player precisa de 3
  assert(liveturbo_esconder_regra(3, 2) == 0 && liveturbo_esconder_regra(1, 2) == 0);
  puts("liveturbo: ok");
  return 0;
}
