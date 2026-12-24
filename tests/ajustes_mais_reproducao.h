#include <assert.h>

// Wave 3 restored the local shortcut in Playback; since 22/12/2026 (pranchas 2.1)
// every section with advanced rows has one, and only one, "Mais opções" row.
static int conferirMaisReproducao(void) {
  int sec = uxSecaoDe(AJ_QUALIDADE), n[AJ_MAX_SECOES] = { 0 };
  for (int i = 0; i < AJ_N_TELA; i++) {
    int s = secDoItem[i];
    if (TELA[i].tipo != IT_MAIS) continue;
    assert(s >= 0 && s < nSecoes && !n[s]++);
    assert(maisItem[s] == i);
  }
  for (int i = 0; i < AJ_N_TELA; i++)   // never a section whose advanced rows have no door
    if (TELA[i].tipo == IT_OPC && uxAvancada(TELA[i].op) && secDoItem[i] >= 0) assert(maisItem[secDoItem[i]] >= 0);
  assert(maisItem[sec] >= 0);
  return maisItem[sec];
}
