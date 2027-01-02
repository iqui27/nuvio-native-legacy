// Corpo e contagem de palavras da resenha publicada no Trakt (Cinema B,
// CB-14c). Sem rede: so o montador. Uso: bash tests/traktresenha.sh
#include "../src/jsw.h"
#include <stdio.h>
#include <string.h>
int trakt_resenha_palavras(const char *t);
void trakt_resenha_corpo(Jsw *w, const char *imdb, const char *tipo, const char *texto, int spoiler);
static int falhas;
#define OK(c) do { if (!(c)) { printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #c); falhas++; } } while (0)
int main(void) {
  Jsw w;
  OK(trakt_resenha_palavras("") == 0);
  OK(trakt_resenha_palavras("  um  dois\ttres\nquatro ") == 4);
  OK(trakt_resenha_palavras("Ótima série, muito boa mesmo") == 5);
  trakt_resenha_corpo(&w, "tt11280740", "series", "Diz \"oi\"\nfim", 1);
  OK(!strcmp(jsw_texto_final(&w),
             "{\"show\":{\"ids\":{\"imdb\":\"tt11280740\"}},\"comment\":\"Diz \\\"oi\\\"\\nfim\",\"spoiler\":true}"));
  printf("%s\n", jsw_texto_final(&w));
  jsw_livre(&w);
  trakt_resenha_corpo(&w, "tt1856101", "movie", "a b c d e", 0);
  OK(!strcmp(jsw_texto_final(&w),
             "{\"movie\":{\"ids\":{\"imdb\":\"tt1856101\"}},\"comment\":\"a b c d e\",\"spoiler\":false}"));
  jsw_livre(&w);
  printf(falhas ? "traktresenha: FAIL\n" : "traktresenha: PASS\n");
  return falhas != 0;
}
