// #1083 R1 [P1-1]: on the desktop layout (NV_DESKTOP_UI) every row of "Audio
// from another version" is hidden, the two the S7 added included ("Hide
// duplicates", "Sort like the addons"). Before, those two leaked into the list
// and the search, and OK on them switched AJ_EXT_AUDIO on (uxLigarRequisitos)
// with no row left to switch it off. TV builds keep them (LG/desktop block).
//   bash tests/desktop_ext_audio_ocultas.sh   (desktop and tv variants)
#include "../src/layout.c"
#include "../src/ajustes.c"
#include <assert.h>

static const int familia[] = {
  AJ_EXT_AUDIO, AJ_EXT_AUDIO_CACHE, AJ_EXT_AUDIO_PASSO, AJ_EXT_AUDIO_GRANDE,
  AJ_EXT_AUDIO_MODO, AJ_EXT_AUDIO_SERIE, AJ_EXT_AUDIO_SEGUIR, AJ_EXT_AUDIO_AVISO,
  AJ_EXT_AUDIO_AUTO, AJ_EXT_AUDIO_COPIAS, AJ_EXT_AUDIO_ORDEM,
};

int main(void) {
  size_t k;
  int i, linhas = 0;
  for (k = 0; k < sizeof familia / sizeof *familia; k++) {
    int op = familia[k];
#ifdef NV_DESKTOP_UI
    assert(ajDesktopOculta(op));
    assert(!ajOpcaoDisponivel(op));
    for (i = 0; i < AJ_N_TELA; i++) {
      if (TELA[i].tipo != IT_OPC || TELA[i].op != op) continue;
      linhas++;
      assert(!visivelSemMaisDep(i, 1));   // search results (ajustes_ux_dados.inc)
      assert(!visivel(i));                // the list on screen
    }
    uxAbrirOp = -1;
    ajustes_abrir_opcao(op);              // deep link / search jump
    assert(uxAbrirOp == -1);
#else
    assert(foraDestaPlataforma(op) || ajOpcaoDisponivel(op));
    for (i = 0; i < AJ_N_TELA; i++) if (TELA[i].tipo == IT_OPC && TELA[i].op == op) linhas++;
#endif
  }
  assert(linhas >= 2);   // COPIAS and ORDEM are in TELA on this platform
#ifdef NV_DESKTOP_UI
  printf("PASS: desktop hides all %zu external-audio rows (%d in TELA), search and deep link included\n",
         sizeof familia / sizeof *familia, linhas);
#else
  printf("PASS: TV keeps the %zu external-audio rows available (%d in TELA)\n",
         sizeof familia / sizeof *familia, linhas);
#endif
  return 0;
}
