// Marca Lume: i18n() troca "Nuvio"/"Nuvio Legacy" por "Lume" na saida (idioma.c,
// marcaLume), menos quando "Nuvio" e o nome do SERVICO de conta (pt: "conta
// Nuvio"; en: "Nuvio account"). Nomes de arquivo em minuscula nao mudam.
#include "idioma.h"
#include "idiomacod.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static int lg = IDIOMA_PT;
int ajustes_idioma(void) { return lg; }
int ajustes_idioma_ingles(void) { return lg == IDIOMA_EN; }

static void igual(const char *chave, const char *esperado) {
  const char *r = i18n(chave);
  if (strcmp(r, esperado)) { printf("FALHOU: \"%s\" -> \"%s\" (esperava \"%s\")\n", chave, r, esperado); assert(0); }
}

int main(void) {
  char copia[64];
  lg = IDIOMA_PT;
  igual("A Lista do Nuvio fica nesta TV", "A Lista do Lume fica nesta TV");
  igual("Nuvio Legacy 2.0", "Lume 2.0");
  igual("Nuvio e Nuvio Legacy", "Lume e Lume");
  igual("sua conta Nuvio", "sua conta Nuvio");              // servico de login: fica
  igual("Conta Nuvio e o Nuvio", "Conta Nuvio e o Lume");    // so o segundo troca
  igual("sem marca nenhuma", "sem marca nenhuma");
  igual("nuvio.log da pasta de dados", "nuvio.log da pasta de dados");
  lg = IDIOMA_EN;
  igual("A senha da sua conta Nuvio. Ela não aparece na tela.",
        "Your Nuvio account password. It is not shown on screen.");
  igual("Aa  Nuvio  0123", "Aa  Lume  0123");
  // Buffer reaproveitado com outro conteudo: a cache por ponteiro nao pode devolver o antigo.
  lg = IDIOMA_PT;
  strcpy(copia, "Titulo do Nuvio");   igual(copia, "Titulo do Lume");
  strcpy(copia, "Outro Titulo");      igual(copia, "Outro Titulo");
  strcpy(copia, "Mais um Nuvio aqui"); igual(copia, "Mais um Lume aqui");
  puts("marca: ok");
  return 0;
}
