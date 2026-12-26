// #634: o idioma que vai ao provedor de poster tem de ser o da interface em
// TODOS os idiomas — nunca o "pt" de um fallback de tabela curta. Contrato
// offline sobre idiomacod.h (a mesma funcao que pstCodigoLingua usa).
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../src/idiomacod.h"

int main(void) {
  int i;
  for (i = 0; i < IDIOMA_N; i++) {
    const char *iso = idioma_iso(i);
    assert(iso && iso[0] && iso[1] && !iso[2]);
    // "pt" so e a resposta certa para o portugues (BR e PT). Qualquer outro
    // idioma caindo em "pt" e um poster em portugues na interface alheia.
    if (i != IDIOMA_PT && i != IDIOMA_PTPT)
      assert(strcmp(iso, "pt") != 0);
  }
  assert(!strcmp(idioma_iso(IDIOMA_EN), "en"));
  assert(!strcmp(idioma_iso(IDIOMA_IT), "it"));
  assert(!strcmp(idioma_iso(IDIOMA_PTPT), "pt"));
  assert(!strcmp(idioma_iso(IDIOMA_JA), "ja"));
  assert(!strcmp(idioma_iso(IDIOMA_ZHCN), "zh"));
  assert(!strcmp(idioma_iso(IDIOMA_AR), "ar"));
  assert(!strcmp(idioma_iso(IDIOMA_CA), "ca"));
  // Fora da tabela (arquivo corrompido): o fallback continua pt, como sempre.
  assert(!strcmp(idioma_iso(-1), "pt") && !strcmp(idioma_iso(999), "pt"));
  puts("poster634: PASS");
  return 0;
}
