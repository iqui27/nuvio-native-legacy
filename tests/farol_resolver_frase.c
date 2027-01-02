// A tela do Sense escreve as duas linhas do veredito pela mesma correcao do
// cartao do player (player_farol_frases).
#include "../src/resolver.c"
#include <assert.h>

const char *i18n(const char *s) { return s; }
void player_farol_frases(const FarolRegra *r, const char **l1, const char **l2) {
  (void)r; *l1 = "titulo corrigido"; *l2 = "corpo corrigido";
}

int main(void) {
  FarolRegra r = {0};
  r.l1 = "titulo da regra"; r.l2 = "corpo da regra";
  r.acao = FAROL_A_TENTAR_DE_NOVO;
  farol_painel(&r);
  assert(!strcmp(pTitulo, "titulo corrigido") && !strcmp(pCorpo, "corpo corrigido"));
  // Caiu para o registro: o corpo nao promete o que a regra prometia.
  r.acao = FAROL_A_NENHUMA;
  farol_painel(&r);
  assert(!strcmp(pTitulo, "titulo corrigido") && !strcmp(pCorpo, FT_NADA_ACHADO_L2));
  puts("farol_resolver_frase: ok");
  return 0;
}
