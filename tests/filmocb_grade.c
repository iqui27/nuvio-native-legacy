// Ficha da pessoa no Cinema B, sem renderer: a duracao do filme sai da meta em
// qualquer idioma do app.
#include "../src/filmo.c"
#include <assert.h>
#include "descoberta.h"
#include "idiomacod.h"

static int idioma;
int ajustes_idioma(void) { return idioma; }

static void duracoes(void) {
  static const int MIN[] = { 45, 60, 95, 120, 201 };
  CatItem it;
  char d[64];
  memset(&it, 0, sizeof it);
  snprintf(it.tipo, sizeof it.tipo, "movie");
  for (idioma = 0; idioma < IDIOMA_N; idioma++)
    for (size_t i = 0; i < sizeof MIN / sizeof *MIN; i++) {
      desc_duracao_min(MIN[i], d, sizeof d);
      snprintf(it.meta, sizeof it.meta, "2015 · %s", d);
      if (fcMetaMin(&it) != MIN[i]) { printf("idioma %d: \"%s\" lido como %d\n", idioma, it.meta, fcMetaMin(&it)); assert(0); }
      snprintf(it.meta, sizeof it.meta, "2015 · %s · Drama", d);
      assert(fcMetaMin(&it) == MIN[i]);
      // A meta gravada antes da troca de idioma continua valendo.
      snprintf(it.meta, sizeof it.meta, "2015 · 1h 35min");
      assert(fcMetaMin(&it) == 95);
      snprintf(it.meta, sizeof it.meta, "2015");
      assert(fcMetaMin(&it) == 0);
    }
  idioma = 0;
}

int main(void) {
  duracoes();
  puts("filmocb_grade: OK");
  return 0;
}
