// O que o Sense anota nesta TV: pedidos recentes e recusas, por perfil, em disco.
#include "../src/sensememo.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static char arq[2][40000]; static int tem[2];
static int qual(const char *n) { return !strcmp(n, "sense-recusas.txt"); }
int dados_gravar_leve(const char *n, const char *c) { snprintf(arq[qual(n)], sizeof arq[0], "%s", c); tem[qual(n)] = 1; return 1; }
char *dados_ler(const char *n) { return tem[qual(n)] ? strdup(arq[qual(n)]) : NULL; }
int main(void) {
  SenseMemoPedido p[5];
  const long long H = 1766700000LL;   // um dia qualquer
  assert(sensememo_pedidos(1, p, 5) == 0);
  sensememo_pedido(1, "  algo curto\tpara hoje \n", H);
  sensememo_pedido(1, "parecido com A Chegada", H + 1);
  sensememo_pedido(2, "do outro perfil", H + 2);
  sensememo_pedido(1, "o que a Ana quer ver", H + 3);
  sensememo_pedido(1, "Algo Curto para hoje", H + 4);   // repetir sobe, nao duplica
  assert(sensememo_pedidos(1, p, 5) == 3 && !strcmp(p[0].frase, "Algo Curto para hoje") && !strcmp(p[2].frase, "parecido com A Chegada"));
  sensememo_pedido(1, "novo", H + 5);
  sensememo_pedido(1, "   ", H + 6);
  assert(sensememo_pedidos(1, p, 5) == 3 && !strcmp(p[0].frase, "novo") && !strcmp(p[2].frase, "o que a Ana quer ver"));
  sensememo_esquecer();                                  // relido do disco
  assert(sensememo_pedidos(1, p, 5) == 3 && p[0].quando == H + 5 && sensememo_pedidos(2, p, 5) == 1);
  { char g[600]; memset(g, 0, sizeof g); for (int i = 0; i < 90; i++) strcat(g, "ção"); sensememo_pedido(3, g, H);
    assert(sensememo_pedidos(3, p, 1) == 1); size_t n = strlen(p[0].frase); assert(n && !((unsigned char)p[0].frase[n - 1] >= 0xC0)); }

  sensememo_recusar(1, "tt1", "Terror", SENSEMEMO_HOJE_NAO, H);
  assert(sensememo_recusado(1, "tt1", "", H + 60) && sensememo_recusado(1, "tt9", "terror", H + 60));
  assert(!sensememo_recusado(2, "tt1", "Terror", H) && !sensememo_recusado(1, "tt9", "Drama", H));
  assert(!sensememo_recusado(1, "tt1", "Terror", H + 86400));
  sensememo_recusar(1, "tt2", "Drama", SENSEMEMO_NAO_INTERESSA, H);
  sensememo_esquecer();
  assert(sensememo_recusado(1, "tt2", "", H + 400 * 86400LL) && !sensememo_recusado(1, "tt3", "Drama", H));
  sensememo_desfazer(1, "tt2");
  assert(!sensememo_recusado(1, "tt2", "", H));
  for (int i = 0; i < SENSEMEMO_RECUSAS + 5; i++) { char id[24]; snprintf(id, sizeof id, "tx%d", i); sensememo_recusar(1, id, "", SENSEMEMO_JA_VI, H); }
  assert(!sensememo_recusado(1, "tx0", "", H) && sensememo_recusado(1, "tx204", "", H));
  puts("sensememo ok");
  return 0;
}
