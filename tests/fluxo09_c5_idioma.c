#include "idioma.h"
#include "idiomacod.h"
#include "fluxo09_c5_idioma_casos.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static int lingua;
int ajustes_idioma(void) { return lingua; }

int main(void) {
  const size_t n = sizeof casos / sizeof *casos;
  assert(n == 22);
  for (lingua = 0; lingua < IDIOMA_N; lingua++) {
    for (size_t i = 0; i < n; i++) {
      const char *valor = i18n(casos[i].legado);
      assert(!strstr(valor, "Farol") && !strstr(valor, "Beacon"));
      assert(!strcmp(valor, i18n(casos[i].pt)));
      if (lingua == IDIOMA_PT) assert(!strcmp(valor, casos[i].pt));
      if (lingua == IDIOMA_EN) assert(!strcmp(valor, casos[i].en));
    }
    const char *filme = "O Farol (2019)";
    assert(i18n(filme) == filme);
    assert(!i18n(NULL));
    assert(!*i18n(""));
  }
  printf("B11 OK (%zu chaves, %d idiomas)\n", n, IDIOMA_N);

  for (lingua = 0; lingua < IDIOMA_N; lingua++) {
    char taxa[96], singular[96], plural[96];
    int nt = snprintf(taxa, sizeof taxa, i18n("%d Mb/s"), 42);
    int ns = snprintf(singular, sizeof singular, i18n("%d de %d respondeu"), 1, 5);
    int np = snprintf(plural, sizeof plural, i18n("%d de %d responderam"), 3, 5);
    assert(nt > 0 && (size_t)nt < sizeof taxa && strstr(taxa, "42"));
    assert(ns > 0 && (size_t)ns < sizeof singular && strstr(singular, "1") && strstr(singular, "5"));
    assert(np > 0 && (size_t)np < sizeof plural && strstr(plural, "3") && strstr(plural, "5"));
    if (lingua == IDIOMA_EN) {
      assert(!strcmp(taxa, "42 Mb/s"));
      assert(!strcmp(singular, "1 of 5 responded"));
      assert(!strcmp(plural, "3 of 5 responded"));
    }
  }
  printf("Formatos de rede OK (3 chaves, %d idiomas)\n", IDIOMA_N);
  return 0;
}
