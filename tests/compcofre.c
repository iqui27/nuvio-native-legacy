/* Cofre do Companion: usado por tests/compcofre.sh, que cruza com o TweetNaCl da pagina.
   `chave` imprime a chave; depois, por linha: "A k n c" abre e "F k texto" fecha. */
#include "../src/compcofre.h"
#include <stdio.h>
#include <string.h>
#include <assert.h>
/* Fecha para a propria chave: crypto_box com o mesmo par abre dos dois lados. */
static void auto_teste(void) {
  char k[COMPCOFRE_K_MAX], n[COMPCOFRE_N_MAX];
  static char c[COMPCOFRE_C_MAX], d[COMPCOFRE_TEXTO_MAX + 1], g[COMPCOFRE_TEXTO_MAX + 2];
  snprintf(k, sizeof k, "%s", compcofre_chave());
  assert(strlen(k) == 44);
  assert(compcofre_fechar(k, "{\"s\":5,\"x\":\"ação\"}", n, sizeof n, c, sizeof c));
  assert(compcofre_abrir(k, n, c, d, sizeof d) > 0 && strstr(d, "ação"));
  assert(compcofre_abrir(k, n, c, d, sizeof d) < 0);            /* repetida */
  assert(compcofre_fechar(k, "{\"s\":4}", n, sizeof n, c, sizeof c) && compcofre_abrir(k, n, c, d, sizeof d) < 0);
  assert(compcofre_fechar(k, "{\"s\":6}", n, sizeof n, c, sizeof c));
  c[3] = c[3] == 'A' ? 'B' : 'A';
  assert(compcofre_abrir(k, n, c, d, sizeof d) < 0);            /* adulterada */
  assert(compcofre_abrir("x", "y", "z", d, sizeof d) < 0 && compcofre_abrir(k, n, "", d, sizeof d) < 0);
  assert(compcofre_fechar(k, "sem objeto", n, sizeof n, c, sizeof c) && compcofre_abrir(k, n, c, d, sizeof d) < 0);
  memset(g, 'a', sizeof g - 1);
  assert(!compcofre_fechar(k, g, n, sizeof n, c, sizeof c));    /* grande demais */
  g[COMPCOFRE_TEXTO_MAX] = 0;
  assert(compcofre_fechar(k, g, n, sizeof n, c, sizeof c));
  puts("COFRE_OK");
}
int main(int argc, char **argv) {
  if (argc > 1 && !strcmp(argv[1], "auto")) { auto_teste(); return 0; }
  static char l[20000], d[COMPCOFRE_TEXTO_MAX + 1], c[COMPCOFRE_C_MAX];
  char n[COMPCOFRE_N_MAX];
  printf("%s\n", compcofre_chave()); fflush(stdout);
  while (fgets(l, sizeof l, stdin)) {
    l[strcspn(l, "\n")] = 0;
    char *op = strtok(l, " "), *k = strtok(NULL, " ");
    if (*op == 'A') {
      char *nn = strtok(NULL, " "), *cc = strtok(NULL, " ");
      printf("%s\n", compcofre_abrir(k, nn, cc, d, sizeof d) > 0 ? d : "RECUSADO");
    } else printf(compcofre_fechar(k, strtok(NULL, ""), n, sizeof n, c, sizeof c) ? "%s %s\n" : "RECUSADO\n", n, c);
    fflush(stdout);
  }
  return 0;
}
