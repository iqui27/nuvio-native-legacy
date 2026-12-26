#include "../src/notasfilmes.c"
#include <assert.h>
#include <stdio.h>
static int idioma;
int ajustes_idioma(void) { return idioma; }
int main(void) {
  int n = (int)(sizeof NOTAS / sizeof *NOTAS), textos = 0;
  for (int i = 0; i < n; i++) {
    if (i) assert(strcmp(NOTAS[i - 1].imdb, NOTAS[i].imdb) < 0);          // a busca binaria depende disto
    assert(!strncmp(NOTAS[i].imdb, "tt", 2) && nota_filme_tem(NOTAS[i].imdb));
    for (int k = 0; k < NOTA_N; k++) {
      assert(!NOTAS[i].t[k][0] == !NOTAS[i].t[k][1]);                     // nunca um idioma so
      if (NOTAS[i].t[k][0]) { textos++; assert(strlen(NOTAS[i].t[k][0]) > 12 && strlen(NOTAS[i].t[k][0]) < 240); }
    }
  }
  idioma = IDIOMA_PT; const char *pt = nota_filme("tt0816692", NOTA_ANTES); assert(pt);
  idioma = IDIOMA_EN; const char *en = nota_filme("tt0816692", NOTA_ANTES); assert(en && strcmp(pt, en));
  idioma = IDIOMA_DE; assert(nota_filme("tt0816692", NOTA_ANTES) == en);   // sem traducao: ingles
  assert(!nota_filme("tt9999999", 0) && !nota_filme("", 0) && !nota_filme(NULL, 0) && !nota_filme("tt0816692", 9));
  const NotaFicha *f = nota_filme_ficha("tt0816692");
  assert(f && !strcmp(f->musica, "Hans Zimmer") && f->minutos == 169 && !nota_filme_ficha("tt9999999"));
  assert(nota_decada(1994) && nota_decada(1990) == nota_decada(1999) && !nota_decada(1890));
  printf("notasfilmes: ok (%d textos em %d titulos)\n", textos, n);
  return 0;
}
