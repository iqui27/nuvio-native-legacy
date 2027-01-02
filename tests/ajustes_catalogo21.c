// No option lost (2.1): every key the integracao/2.1 catalog could reach (its
// TELA and the Pencil pages) still has a route. A route is a TELA row that some
// platform shows and that Down reaches with "Mais opcoes" open, or the parent
// sheet that really opens the sub-editor. Removals are listed with the reason;
// the shell proves nothing outside Settings reads them.
#include "../src/ajustes.c"
#include "ajustes_mais_reproducao.h"
#include "nvtmp.h"
#include "cat21.h"
#include <assert.h>
#include <unistd.h>

#define N(a) ((int)(sizeof a / sizeof *a))
// Rows that exist in TELA but only some builds show (foraDestaPlataforma #ifdef).
static const int PLATAFORMA[] = {
  AJ_INTERFACE_MODO, AJ_MENU_ESPORTES,                // touch builds
  AJ_TECLADO_ANDROID,                                 // system keyboard builds
  AJ_DV7, AJ_DV7_MAPPING, AJ_MP4_BD_TEST, AJ_HDR10P_STRIP, // webOS / DV7 conversion builds
  AJ_BUFFER_NATIVE_CONNECTIONS, AJ_BUFFER_CONVERSION_CONNECTIONS, AJ_BUFFER_DADOS,
  AJ_RAM_OVERLAY, AJ_RAM_VERDE, AJ_BUFFER_RAM_REDUZ,  // webOS buffer/RAM diagnostics
  AJ_TV_HOME, AJ_PLAYER_EXTERNO, AJ_PLAYER_ANIME,     // Android (#501)
  AJ_FONTE_PRECARREGAR, AJ_LEG_SYNC_AUDIO, AJ_LEG_SYNC_AUDIO_MOVEL, AJ_LIMPAR_CACHE, AJ_TUNNELING, AJ_AFR, // Android
  AJ_TRAILER_AUDIO,                                   // web (YouTube id)
  AJ_TRAILER_ZOOM_TPK, AJ_AUDIO_OFFSET, AJ_LEG_QUEIMAR,               // .tpk
  AJ_MIC_BUSCA,                                       // .tpk 6+ and .wgt
  AJ_LEG_ASS_PESO,                                       // libass builds
  AJ_MINIATURA_RES,                                   // Android, .tpk and webOS (#456)
};
// Contextual mini-sheet / chip options: omitted from TELA[] on purpose in Wave 2,
// reached via TRI_C_AV, short-OK mini-sheets (triSheetModo 1/2), or Search aliases.
static const int CONTEXTUAL[] = {
  AJ_AVANCADAS,
  AJ_DEBRID_AD_TESTAR, AJ_DEBRID_RD_TESTAR, AJ_DEBRID_TB_TESTAR, AJ_DEBRID_PM_TESTAR,
  AJ_JF_SERVIDOR, AJ_JF_SAIR, AJ_EM_SERVIDOR, AJ_EM_SAIR, AJ_PX_SERVIDOR, AJ_PX_SAIR,
};
// Sub-editors: no row of their own, opened from the parent sheet (checked below).
static const int COMPOSTO[] = {
  AJ_FALHA_RD_LIMITE, AJ_FALHA_TB_LIMITE, AJ_FALHA_PM_LIMITE, AJ_FALHA_AD_LIMITE,
  AJ_FILTRO_TAM_MAX, AJ_FILTRO_GRUPOS,
  AJ_DEBRID_RD_TESTAR, AJ_DEBRID_TB_TESTAR, AJ_DEBRID_PM_TESTAR, AJ_DEBRID_AD_TESTAR,
};
// Removed features: the value is kept for sync/migration, nothing reads it.
static const int REMOVIDA[] = {
  AJ_DESCOBRIR,        // the web Discover screen does not exist on the TV
  AJ_DET_TRAILER_SOM,  // #509: one sound switch (AJ_HERO_TRAILER_SOM), migration only
  AJ_RELOGIO_POS,      // 7d69643a: the clock island is always top right
  AJ_HDR_INTERFACE,    // c09e7470a: experimental HDR menus removed, getter returns 0
  AJ_BORDA_FOCO,       // 2.1: retired in favor of unified scale + elevation focus
  // 2.0.5 (owner, 12/10): depth is one switch plus one intensity. The per-place
  // and edge keys stay for sync; no renderer reads them (only the 2.1 Pencil
  // page listed them, as switches that changed nothing).
  AJ_PROF_BORDA, AJ_PROF_COBERTURA, AJ_PROF_POSTERS, AJ_PROF_CW,
  AJ_PROF_EPS, AJ_PROF_ELENCO, AJ_PROF_TRAILERS,
};
static int naFonte(const char *nome) {
  for (int i = 0; i < N(TELA_FONTE); i++) if (!strcmp(TELA_FONTE[i], nome)) return 1;
  return 0;
}
static int em(const int *v, int n, int op) { for (int i = 0; i < n; i++) if (v[i] == op) return 1; return 0; }
static int linha(int op) {
  for (int i = 0; i < AJ_N_TELA; i++) if (TELA[i].tipo == IT_OPC && TELA[i].op == op) return i;
  return -1;
}
static void key(SDL_Keycode k) {
  SDL_Event e = {0}; e.type = SDL_KEYDOWN; e.key.keysym.sym = k;
  ajustes_evento(&e);
}
static unsigned char visto[AJ_N];
// Walks the open list with Down. Rows are options, menus (IT_ROT) or submenus
// that hold groups (IT_SUB): Enter opens each one and Back returns to its row.
static void percorrerLista(int nivel) {
  assert(nivel < 3);
  for (int passos = 0; passos <= AJ_N_TELA; passos++) {
    int item = focoItem;
    if (focoOp >= 0) visto[focoOp] = 1;
    if (triTopico(item)) {
      int pai = triPai, sub = triSubmenu;
      key(SDLK_RETURN);
      assert(TELA[item].tipo == IT_SUB ? triPai == item && triSubmenu < 0 : triSubmenu == item);
      percorrerLista(nivel + 1);
      key(SDLK_ESCAPE); assert(triPai == pai && triSubmenu == sub && focoItem == item);
    }
    key(SDLK_DOWN);
    if (focoItem == item) break;
  }
}
static void percorrer(void) {
  int avAntes = valor[AJ_AVANCADAS];
  valor[AJ_AVANCADAS] = 0;   // 0 = Avancado ligado, so Down visits OPCA() rows too
  for (int s = 0; s < nSecoes; s++) {
    triEntrar(s); focar(primeiroDaSecao(s));
    percorrerLista(0);
    key(SDLK_ESCAPE);
  }
  valor[AJ_AVANCADAS] = avAntes;
}

int main(void) {
  char dir[1024];
  snprintf(dir, sizeof dir, "%s/nuvio-catalogo21-XXXXXX", nvt_dir());
  assert(mkdtemp(dir)); assert(SDL_Init(SDL_INIT_TIMER) == 0);
  assert(setenv("NUVIO_DADOS", dir, 1) == 0);
  dados_iniciar(dir); snprintf(dirAjustes, sizeof dirAjustes, "%s", dir); player_dir(dir); fontefalha_dir(dir);
  ajustes_iniciar(); assert(gravar());
  layout_modo_definir(0);
  percorrer();
  assert(!visto[AJ_MENU_ESPORTES]);
#ifdef NV_TOUCH_UI
  AjusteBuscaResultado esportes[AJ_N];
  assert(!visivel(linha(AJ_MENU_ESPORTES)));
  int nEsportes = ajustes_buscar("Esportes", esportes, N(esportes));
  for (int i = 0; i < nEsportes; i++) assert(esportes[i].op != AJ_MENU_ESPORTES);
  uxAbrirOp = -1;
  ajustes_abrir_opcao(AJ_MENU_ESPORTES);
  assert(uxAbrirOp == -1);

  assert(definirValorDireto(AJ_INTERFACE_MODO, 1));
  assert(layout_modo_mobile());
  percorrer();
  assert(visto[AJ_MENU_ESPORTES]);
  nEsportes = ajustes_buscar("Esportes", esportes, N(esportes));
  int achouEsportes = 0;
  for (int i = 0; i < nEsportes; i++) achouEsportes |= esportes[i].op == AJ_MENU_ESPORTES;
  assert(achouEsportes);
  ajustes_abrir_opcao(AJ_MENU_ESPORTES);
  assert(uxAbrirOp == AJ_MENU_ESPORTES);
  uxAbrirOp = -1;
  uxVeioBusca = 0;
  assert(somenteDesteAparelho(AJ_MENU_ESPORTES));
  assert(ajustes_menu_esportes());
  focarOpcao(AJ_MENU_ESPORTES); key(SDLK_RETURN);
  assert(!ajustes_menu_esportes());
  ajustes_dir(dir);
  assert(layout_modo_mobile());
  assert(!ajustes_menu_esportes());
  focarOpcao(AJ_MENU_ESPORTES); key(SDLK_RETURN);
  assert(ajustes_menu_esportes());
  assert(definirValorDireto(AJ_INTERFACE_MODO, 0));
  assert(!layout_modo_mobile());
#endif

  int falhas = 0, rotas = 0;
  for (int c = 0; c < N(CAT21); c++) {
    int op = CAT21[c], i = linha(op);
    const char *porque = NULL;
    if (em(REMOVIDA, N(REMOVIDA), op) || em(COMPOSTO, N(COMPOSTO), op) ||
        em(CONTEXTUAL, N(CONTEXTUAL), op)) continue;
    if (i < 0 || foraDestaPlataforma(op)) {
      if (!em(PLATAFORMA, N(PLATAFORMA), op)) porque = "no row on any platform";
      else if (!naFonte(CAT21_NOME[c])) porque = "platform row missing from ajustes_ux_tela.inc";
    } else if (visivel(i) && !visto[op]) porque = "visible row that Down never reaches";
    if (porque) { printf("FAIL %s: %s\n", CAT21_NOME[c], porque); falhas++; }
    else rotas++;
  }

  // Composite editors: the parent row is routed and its sheet opens each child.
  int filhos = 0;
  assert(linha(AJ_FILTROS_FONTES) >= 0 && visto[AJ_FILTROS_FONTES]);
  ffAbrir(); assert(frAberta == 6);
  ffFoco = 3; ffEscolher(); assert(uxEditor && uxOp == AJ_FILTRO_TAM_MAX); filhos++;
  uxCancelar(); ffAbrir(); ffFoco = 9; ffEscolher();
  assert(teclado_aberto() && stCampo == AJ_FILTRO_GRUPOS); filhos++;
  { SDL_Event e = {0}; e.type = SDL_KEYDOWN; e.key.keysym.sym = SDLK_ESCAPE; teclado_evento(&e); }
  teclado_esquecer(); teclado_resultado(); stCampo = -1;
  frAberta = 0;
  assert(linha(AJ_FALHA_PROVEDOR_ORDEM) >= 0 && visto[AJ_FALHA_PROVEDOR_ORDEM]);
  for (int s = 0; s < 4; s++) {
    faAbrir(1); assert(frAberta == 4 && faN == 4);
    int achou = 0;
    for (int j = 0; j < faN; j++)
      if (faItem[j].servico == s) { faAbrirLimite(j); achou = 1; break; }
    assert(achou && uxEditor && uxOp == AJ_FALHA_RD_LIMITE + s); filhos++;
    uxCancelar(); frAberta = 0;
  }
  {
    static const int DEB_OPS[4] = { AJ_DEBRID_RD, AJ_DEBRID_TB, AJ_DEBRID_PM, AJ_DEBRID_AD };
    for (int s = 0; s < 4; s++) {
      assert(linha(DEB_OPS[s]) >= 0 && visto[DEB_OPS[s]]);
      debFolhaAbrir(DEB_OPS[s]); assert(debFolhaOp == DEB_OPS[s]);
      debFolhaFoco = 2; debFolhaExecutar(2);
      while (debTesteSlot[s].fioVivo && atomic_load(&debTesteSlot[s].est) != 3) SDL_Delay(1);
      adTesteRecolher();
      assert(atomic_load(&debTesteSlot[s].est) == 2);
      debFolhaFechar(); assert(!debFolhaOp);
      filhos++;
    }
  }
  assert(filhos == N(COMPOSTO));

  // Playback alone has a local shortcut; TRI_C_AV still toggles advanced options
  // globally. Debrid test and server actions live in contextual mini-sheets
  // and Spotlight aliases.
  for (int op = AJ_MDB_TRAKT; op <= AJ_MDB_MAL; op++)
    assert(linha(op) >= 0 && uxAvancada(op) && visto[op]);
  conferirMaisReproducao();
  valor[AJ_AVANCADAS] = 1;
  assert(!visivel(linha(AJ_MDB_MAL)));
  triIniciar(); triIlha = TRI_CHIPS; triChip = TRI_C_AV; key(SDLK_RETURN);
  assert(lig(AJ_AVANCADAS) && visivel(linha(AJ_MDB_MAL)));
  key(SDLK_RETURN); assert(!lig(AJ_AVANCADAS) && !visivel(linha(AJ_MDB_MAL)));

  // Verify CONTEXTUAL[] keys resolve cleanly via mini-sheets or Search aliases.
  {
    AjusteBuscaResultado res[AJ_N];
    debrid_definir_chave_local("realdebrid", "cat21-key");
    triAbrirAcaoCurta(AJ_DEBRID_RD);
    // 22/12/2026 (I-14 a I-18): on the TV the actions live in the inspector.
    if (triBladeLayout()) { assert(debFolhaOp == AJ_DEBRID_RD && triSheetModo == 0); debFolhaFechar(); }
    else assert(triSheetModo == 1 && triSheetOp == AJ_DEBRID_RD);
    triSheetModo = 0; triSheetOp = -1;
    debrid_definir_chave_local("realdebrid", "");
    int n = ajustes_buscar("Testar TorBox", res, AJ_N), hasTest = 0, hasSair = 0;
    for (int i = 0; i < n; i++) if (res[i].op == AJ_DEBRID_TB && res[i].subacao == 1) hasTest = 1;
    assert(hasTest);
    n = ajustes_buscar("Sair do Plex", res, AJ_N);
    for (int i = 0; i < n; i++) if (res[i].op == AJ_PX_ENTRAR && res[i].subacao == 2) hasSair = 1;
    assert(hasSair);
  }

  if (falhas) { printf("FAIL: %d of %d catalog options have no route\n", falhas, N(CAT21)); return 1; }
  printf("PASS: %d catalog options routed, %d sub-editors opened, %d removals documented\n",
         rotas, filhos, N(REMOVIDA));
  return 0;
}
