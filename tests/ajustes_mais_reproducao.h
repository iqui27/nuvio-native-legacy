#include <assert.h>

// Fluxo 08 rodada 2: every section has at most one "Mais N opções" marker, and
// the menu that holds hidden rows offers it. Returns the one in Playback.
static int conferirMaisReproducao(void) {
  int sec = uxSecaoDe(AJ_QUALIDADE), visto[AJ_MAX_SECOES] = {0};
  for (int i = 0; i < AJ_N_TELA; i++) {
    int s = secDoItem[i];
    if (TELA[i].tipo != IT_MAIS) continue;
    assert(!visto[secDoItem[i]]++ && maisItem[secDoItem[i]] == i);
  }
  assert(visto[sec]);
  return maisItem[sec];
}
