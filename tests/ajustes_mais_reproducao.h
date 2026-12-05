#include <assert.h>

// Wave 3 restored the local shortcut in Playback only.
static int conferirMaisReproducao(void) {
  int sec = uxSecaoDe(AJ_QUALIDADE), mais = -1;
  for (int i = 0; i < AJ_N_TELA; i++) {
    if (TELA[i].tipo != IT_MAIS) continue;
    assert(mais < 0 && secDoItem[i] == sec);
    mais = i;
  }
  assert(mais >= 0 && mais == maisItem[sec]);
  return mais;
}
