// Ficha da pessoa no Cinema B, sem renderer: a duracao do filme sai da meta em
// qualquer idioma do app, e o texto sob o cartaz acaba antes da fileira de baixo.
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

// Titulo de 29 por linha, papeis de 27, personagem de 28 (fcGrade).
static void textoSobOCartaz(void) {
  for (int t = 1; t <= 2; t++)
    for (int p = 1; p <= 2; p++) {
      float h = 29.0f * (float)t + 14.0f + 27.0f * (float)p;
      int n = fcPersonagemLinhas(h);
      assert(FC_GR_H + 2.0f + h + 28.0f * (float)n <= FC_GR_PASSO_Y);
      assert(n == (t == 2 && p == 2 ? 1 : 2));
    }
}

int main(void) {
  duracoes();
  textoSobOCartaz();
  puts("filmocb_grade: OK");
  return 0;
}
