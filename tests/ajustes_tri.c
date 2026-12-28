// Three-island Settings contract (2.1): D-pad routes, reachability of every
// catalog option, batch review/undo, parental route, and Waves 1-3 contracts
// (Debrid/Servers gates, Hold-OK timing, mini-sheets, TRI_C_AV, ordered/signed scales).
// Isolated storage, no window, no network, no real profiles.
#include "../src/ajustes.c"
#include "nvtmp.h"
#include <assert.h>
#include <unistd.h>

static void key(SDL_Keycode k) {
  SDL_Event e = {0}; e.type = SDL_KEYDOWN; e.key.keysym.sym = k;
  ajustes_evento(&e);
}
static void keyT(SDL_Keycode k, Uint32 tipo, Uint32 ts, Uint8 repeat) {
  SDL_Event e = {0}; e.type = tipo; e.key.keysym.sym = k;
  e.key.timestamp = ts; e.key.repeat = repeat;
  ajustes_evento(&e);
}
static int itemDe(int op) {
  for (int i = 0; i < AJ_N_TELA; i++) if (TELA[i].tipo == IT_OPC && TELA[i].op == op) return i;
  return -1;
}
static int countBlockVisible(int sec, const char *titulo) {
  int inBlock = 0, c = 0;
  for (int i = secIni[sec] + 1; i < secFim(sec); i++) {
    if (TELA[i].tipo == IT_ROT || TELA[i].tipo == IT_SUB) {
      if (inBlock) break;
      inBlock = !strcmp(TELA[i].titulo, titulo);
    } else if (inBlock && TELA[i].tipo == IT_OPC && visivel(i)) c++;
  }
  return c;
}
// Percorre a lista aberta por Baixo e desce em todo submenu e grupo.
static void percorrer(unsigned char *seen, int nivel) {
  assert(nivel < 3);
  if (psAtiva()) {   // service page: a grid, walked with the four arrows
    static const SDL_Keycode S[] = { SDLK_UP, SDLK_DOWN, SDLK_LEFT, SDLK_RIGHT };
    PsAl al[PS_AL_N];
    unsigned char visto[PS_AL_N] = { 0 };
    float alt;
    int n = psMontar(psQuer(), psLarg(), al, &alt), fila[PS_AL_N], a = 0, b = 0;
    fila[b++] = psFoco(al, n); assert(fila[0] >= 0); visto[fila[0]] = 1;
    while (a < b) {
      int de = fila[a++];
      if (al[de].op >= 0) seen[al[de].op] = 1;
      for (int k = 0; k < 4; k++) {
        int f;
        psFocar(&al[de]);
        if (!psEvento(S[k])) continue;
        f = psFoco(al, n); assert(f >= 0);
        if (!visto[f]) { visto[f] = 1; fila[b++] = f; }
      }
    }
    psFocar(&al[fila[0]]);
    return;
  }
  for (int steps = 0; steps < AJ_N_TELA; steps++) {
    int item = focoItem;
    if (focoOp >= 0) seen[focoOp] = 1;
    if (triTopico(item)) {
      key(SDLK_RETURN); assert(focoItem != item);
      percorrer(seen, nivel + 1);
      key(SDLK_ESCAPE); assert(focoItem == item && "Back returns to the row that opened the menu");
    }
    key(SDLK_DOWN);
    if (focoItem == item) return;
  }
  assert(!"list never ends");
}
int main(void) {
  char dir[1024];
  snprintf(dir, sizeof dir, "%s/nuvio-ajustes-tri-XXXXXX", nvt_dir());
  assert(mkdtemp(dir)); assert(SDL_Init(SDL_INIT_TIMER) == 0);
  assert(setenv("NUVIO_DADOS", dir, 1) == 0);
  dados_iniciar(dir); snprintf(dirAjustes, sizeof dirAjustes, "%s", dir); player_dir(dir); fontefalha_dir(dir);
  ajustes_iniciar(); assert(gravar());
  int before[AJ_N];
  memcpy(before, valor, sizeof before);

  // Opens on the sections island, on the remembered section.
  assert(triIlha == TRI_SECOES && focoIndice && triSecFoco == secAtual);
  // Down/Up move the section and the list follows; Right enters, Left/Back leave.
  triSecFoco = 0; focarSecao(0);
  key(SDLK_DOWN); assert(triSecFoco == 1 && secAtual == 1 && focoIndice);
  // Colunas (rodada 2): na raiz, Right entra na seção; Left volta ao menu.
  key(SDLK_RIGHT); assert(triIlha == TRI_LISTA && !focoIndice && triSecFoco == 1);
  key(SDLK_LEFT); assert(triIlha == TRI_SECOES && focoIndice && triSecFoco == 1);
  key(SDLK_RETURN); assert(triIlha == TRI_LISTA && !focoIndice && secAtual == 1 && focavel(focoItem));
  key(SDLK_LEFT); assert(triIlha == TRI_SECOES && focoIndice && triSecFoco == 1);
  key(SDLK_RETURN); assert(triIlha == TRI_LISTA);
  key(SDLK_ESCAPE); assert(triIlha == TRI_SECOES && triSecFoco == 1 && !sair);
  key(SDLK_UP); assert(triSecFoco == 0);
  key(SDLK_UP); assert(triIlha == TRI_CHIPS && triChip == 0);
  key(SDLK_DOWN); assert(triIlha == TRI_SECOES);
  key(SDLK_ESCAPE); assert(sair); sair = 0;
  // Palco: focus stops at the end of a column. Up from the first row stays put;
  // the header buttons belong to the sections level.
  triEntrar(0); assert(focoItem == primeiroDaSecao(0));
  { int item = focoItem; key(SDLK_UP);
    if (triBladeLayout()) { assert(triIlha == TRI_LISTA && focoItem == item); triIrSecoes(); }
    else { assert(triIlha == TRI_CHIPS); key(SDLK_DOWN); } }
  assert(triIlha == TRI_SECOES && triSecFoco == 0);
  // Right in the list never changes a value; in the Palco it opens the
  // drill-in (the choice editor as a blade) without touching the value.
  triEntrar(0); if (triTopico(focoItem)) { key(SDLK_RIGHT); assert(triSubmenu >= 0 && focoOp >= 0); }
  { int v = valor[focoOp]; key(SDLK_RIGHT);
    assert(valor[focoOp] == v && triIlha == TRI_LISTA);
    assert(uxEditor == 1); uxCancelar(); assert(!uxEditor && triIlha == TRI_LISTA); }

  // Every visible option is reachable through the category and its topics once
  // global Avancado (TRI_C_AV) is enabled. Back restores the originating topic row.
  valor[AJ_AVANCADAS] = 0;   // 0 = Avancado ligado
  for (int s = 0; s < nSecoes; s++) {
    unsigned char seen[AJ_N] = {0};
    triEntrar(s);
    focar(primeiroDaSecao(s));
    percorrer(seen, 0);
    for (int i = secIni[s] + 1; i < secFim(s); i++)
      if (TELA[i].tipo == IT_OPC && visivel(i)) assert(seen[TELA[i].op] && "every visible option is reachable with the arrows");
    key(SDLK_ESCAPE); assert(triIlha == TRI_SECOES && triSecFoco == s);
  }

  // Wave 2: Deep-link to an OPCA item while Avancado is OFF opens authorization prompt;
  // Cancel returns to Search leaving Avancado OFF; Confirm enables Avancado and focuses row.
  valor[AJ_AVANCADAS] = 1; assert(gravar());
  ajustes_abrir_opcao(AJ_TEX_MB); ajustes_iniciar();
  assert(triBuscaAuthOp == AJ_TEX_MB && !lig(AJ_AVANCADAS));
  key(SDLK_ESCAPE);
  assert(triBuscaAuthOp < 0 && ajustes_pediu_busca() == 2 && !lig(AJ_AVANCADAS));
  ajustes_abrir_opcao(AJ_TEX_MB); ajustes_iniciar();
  assert(triBuscaAuthOp == AJ_TEX_MB);
  key(SDLK_RETURN);
  assert(triBuscaAuthOp < 0 && lig(AJ_AVANCADAS) && triIlha == TRI_LISTA && focoOp == AJ_TEX_MB);

  // Wave 2: TRI_C_AV toggles AJ_AVANCADAS and triContar reflects live counts.
  {
    int nOpOff = 0, nAvOff = 0, nOpOn = 0, nAvOn = 0;
    valor[AJ_AVANCADAS] = 1;
    triContar(AJS_HOME, &nOpOff, &nAvOff);
    assert(nOpOff > 0 && nAvOff == 0);
    triIniciar(); triIlha = TRI_CHIPS; triChip = TRI_C_AV; key(SDLK_RETURN);
    assert(lig(AJ_AVANCADAS));
    triContar(AJS_HOME, &nOpOn, &nAvOn);
    assert(nOpOn == nOpOff && nAvOn > 0);
    // TV keeps the normal appearance controls but hides advanced glass tuning.
    { int v0 = valor[AJ_VIDRO], nApOp = 0, nApAv = 0;
      valor[AJ_VIDRO] = 0; triContar(AJS_APARENCIA, &nApOp, &nApAv);
      assert(nApOp > 0);
      if (layout_tv_ativo()) {
        assert(ajOpcaoDisponivel(AJ_TEMA) && ajOpcaoDisponivel(AJ_FUNDO) && ajOpcaoDisponivel(AJ_VIDRO));
        assert(nOpcoesLista(AJ_VIDRO) == 2);
        assert(!ajOpcaoDisponivel(AJ_VIDRO_OPAC));
        assert(!ajOpcaoDisponivel(AJ_VIDRO_FOSCO));
        assert(!ajOpcaoDisponivel(AJ_VIDRO_QUALIDADE));
        assert(nApAv == 0);
        int modoMobile = layout_modo_mobile();
        layout_modo_definir(1);
        assert(layout_modo_mobile() && !layout_tv_ativo());
        assert(ajOpcaoDisponivel(AJ_VIDRO_OPAC));
        assert(ajOpcaoDisponivel(AJ_VIDRO_FOSCO));
        assert(ajOpcaoDisponivel(AJ_VIDRO_QUALIDADE));
        triContar(AJS_APARENCIA, &nApOp, &nApAv);
        assert(nApOp > 0 && nApAv > 0);
        layout_modo_definir(modoMobile);
        assert(layout_tv_ativo());
        triContar(AJS_APARENCIA, &nApOp, &nApAv);
        assert(nApOp > 0 && nApAv == 0);
      } else {
        assert(nApOp > 0 && nApAv > 0);
      }
      valor[AJ_VIDRO] = v0; }
    key(SDLK_RETURN); assert(!lig(AJ_AVANCADAS));
  }

  // The choice editor keeps the value until OK; Back cancels.
  focarOpcao(AJ_TEMA); uxAbrirEditor(AJ_TEMA); int theme = valor[AJ_TEMA];
  key(SDLK_DOWN); assert(uxPendente >= 0 && uxPendente < nValores(AJ_TEMA));
  key(SDLK_ESCAPE); assert(valor[AJ_TEMA] == theme && !uxEditor && triIlha == TRI_LISTA);
  // Switches flip on OK, without an editor, and the feature switches keep their effects.
  focarOpcao(AJ_PAUSA_OVERLAY); { int v = valor[AJ_PAUSA_OVERLAY]; key(SDLK_RETURN); assert(valor[AJ_PAUSA_OVERLAY] != v && !uxEditor); }
  debrid_definir_chave_local("realdebrid", "overview-test-key"); assert(debrid_ativo());
  focarOpcao(AJ_DEBRID_LIGADO); key(SDLK_RETURN); assert(!lig(AJ_DEBRID_LIGADO) && !debrid_ativo());
  assert(debrid_origem("realdebrid") > 0);
  key(SDLK_RETURN); assert(lig(AJ_DEBRID_LIGADO) && debrid_ativo());

  // Wave 2: Debrid (6/1) and Personal Servers (5/1 with AJ_SRV_GUIADO) progressive gates.
  valor[AJ_DEBRID_LIGADO] = 0; assert(countBlockVisible(AJS_FONTES, "Debrid") == 6);
  valor[AJ_DEBRID_LIGADO] = 1; assert(countBlockVisible(AJS_FONTES, "Debrid") == 1);
  valor[AJ_DEBRID_LIGADO] = 0;
  valor[AJ_JF_LIGADO] = 0; assert(countBlockVisible(AJS_FONTES, "Servidores pessoais") == 5);
  assert(visivel(itemDe(AJ_SRV_GUIADO)));
  valor[AJ_JF_LIGADO] = 1; assert(countBlockVisible(AJS_FONTES, "Servidores pessoais") == 1);

  // Wave 2: Short-OK vs Hold-OK (699 ms / 700 ms / 701 ms, repeat ignored, single KEYUP consumption,
  // and cancellation on focus/profile/modal change) + safe default focus in disconnect confirm.
  {
    focarOpcao(AJ_DEBRID_RD); assert(triSegElegivel(AJ_DEBRID_RD));
    for (int i = 0; i < 120; i++) ajustes_atualizar(1.0f / 60.0f, 0);   // a página assenta: na entrada a tecla fica na fila
    // Repeat while unarmed does not arm; short release at 699 ms opens the key actions in the inspector (I-20).
    keyT(SDLK_RETURN, SDL_KEYDOWN, 1000, 1); assert(!triSegDesde);
    keyT(SDLK_RETURN, SDL_KEYDOWN, 1000, 0); assert(triSegDesde == 1000 && triSegOp == AJ_DEBRID_RD);
    ajustes_atualizar(1.0f / 60.0f, 1699);   // 699 ms: NOT expired
    assert(!triSegDisparou && triSegDesde == 1000);
    keyT(SDLK_RETURN, SDL_KEYUP, 1699, 0);
    assert(!triSheetModo && debFolhaOp == AJ_DEBRID_RD && pgAcoesNoInsp() && debFolhaFoco == 2);   // with a key saved, "Testar a conta agora" comes first
    key(SDLK_ESCAPE); assert(!debFolhaOp && focoOp == AJ_DEBRID_RD);
    for (int i = 0; i < 120; i++) ajustes_atualizar(1.0f / 60.0f, 0);

    // Repeat while armed keeps waiting without re-arming; >= 700 ms fires Hold-OK and consumes KEYUP.
    keyT(SDLK_RETURN, SDL_KEYDOWN, 2000, 0);
    keyT(SDLK_RETURN, SDL_KEYDOWN, 2200, 1);
    assert(triSegDesde == 2000 && !triSegDisparou);
    ajustes_atualizar(1.0f / 60.0f, 2700);   // 700 ms: triggers Hold-OK
    assert(triSegDisparou && triSegConsumirUp && !triSheetModo);
    keyT(SDLK_RETURN, SDL_KEYUP, 2710, 0);
    assert(!triSegConsumirUp && !triSheetModo);

    // 701 ms fires cleanly; focus/route change cancels Hold-OK before 700 ms.
    keyT(SDLK_RETURN, SDL_KEYDOWN, 3000, 0);
    ajustes_atualizar(1.0f / 60.0f, 3701);
    assert(triSegDisparou && triSegConsumirUp);
    keyT(SDLK_RETURN, SDL_KEYUP, 3705, 0);

    keyT(SDLK_RETURN, SDL_KEYDOWN, 4000, 0); assert(triSegDesde == 4000);
    key(SDLK_DOWN); assert(!triSegDesde);   // D-pad move cancels pending hold
    focarOpcao(AJ_DEBRID_RD);
    keyT(SDLK_RETURN, SDL_KEYDOWN, 5000, 0);
    triSheetModo = 1; ajustes_atualizar(1.0f / 60.0f, 5800);   // modal cancels hold
    assert(!triSegDesde && !triSegDisparou);
    triSheetModo = 0;

    // Personal server mini-sheet (modo 2) -> Disconnect (modo 3) opens with safe focus on Manter (0).
    triSheetModo = 2; triSheetOp = AJ_PX_ENTRAR; triSheetFoco = 0;
    key(SDLK_DOWN); key(SDLK_DOWN); assert(triSheetFoco == 2);
    key(SDLK_RETURN);
    assert(triSheetModo == 3 && triSheetOp == AJ_PX_ENTRAR && triSheetFoco == 0);
    key(SDLK_ESCAPE); assert(!triSheetModo);
  }
  debrid_definir_chave_local("realdebrid", "");

  // The profile row opens the profile sheet; Back closes it and keeps the row.
  focarOpcao(AJ_PERFIL_ATIVO); key(SDLK_RETURN); assert(pfTela == PF_MENU);
  key(SDLK_ESCAPE); assert(!pfTela && focoOp == AJ_PERFIL_ATIVO && triIlha == TRI_LISTA);

  // Header chips: Diferente do padrao lists only reviewable differences, and
  // "Restaurar tudo" goes through the batch review before anything changes.
  memcpy(valor, before, sizeof before); valor[AJ_QUALIDADE] = 3; valor[AJ_GPU_EFEITOS] = 1; assert(gravar());
  triIniciar(); triIlha = TRI_CHIPS; triChip = TRI_C_DIF; key(SDLK_RETURN);
  assert(triUtil == TRI_U_DIF && uxNDifs >= 2 && uxIndice == 1 && triProfundidade() == 0);
  { int n = uxNDifs; key(SDLK_DOWN); for (int i = 1; i < n; i++) key(SDLK_DOWN); assert(triAcao == 1); }
  { int q = valor[AJ_QUALIDADE]; key(SDLK_RETURN); assert(triUtil == TRI_U_REVISAO && rvN == uxNDifs && valor[AJ_QUALIDADE] == q); }
  key(SDLK_RIGHT); assert(triAcao == 2); key(SDLK_RETURN); assert(triUtil == TRI_U_DIF && valor[AJ_QUALIDADE] == 3);
  key(SDLK_DOWN); for (int i = 1; i < uxNDifs; i++) key(SDLK_DOWN); key(SDLK_RETURN); assert(triUtil == TRI_U_REVISAO);
  key(SDLK_LEFT); assert(triAcao == 1); key(SDLK_RETURN);
  assert(triUtil == TRI_U_DIF && valor[AJ_QUALIDADE] == valorPadrao[AJ_QUALIDADE] && valor[AJ_GPU_EFEITOS] == valorPadrao[AJ_GPU_EFEITOS]);
  assert(rvUndoN >= 2);
  key(SDLK_DOWN); assert(triAcao == 1); key(SDLK_RIGHT); assert(triAcao == 2); key(SDLK_RETURN);
  assert(valor[AJ_QUALIDADE] == 3 && valor[AJ_GPU_EFEITOS] == 1 && !rvUndoN);
  key(SDLK_ESCAPE); assert(!triUtil && triIlha == TRI_CHIPS && triChip == TRI_C_DIF && uxIndice >= 2);
  // Presets: OK previews, Manter keeps, Aplicar applies; a saved preset round-trips.
  triChip = TRI_C_PRESETS; key(SDLK_RETURN); assert(triUtil == TRI_U_PRESETS && triLinha == 0);
  // A folha da TV mora sobre a raiz (pranchas SFXpL e kRhfo): a pilha fica no nivel 0, mesmo depois de uma secao funda.
  assert(triProfundidade() == 0);
  valor[AJ_DET_BLUR_NAO_VISTOS] = 1; valor[AJ_PAUSA_ELENCO] = 1; valor[AJ_HERO_TRAILER] = 1;
  key(SDLK_DOWN); key(SDLK_DOWN); assert(triLinha == 2);
  key(SDLK_RETURN); assert(triUtil == TRI_U_REVISAO && rvN == 3 && triUtilVolta == TRI_U_PRESETS);
  key(SDLK_ESCAPE); assert(triUtil == TRI_U_PRESETS && valor[AJ_HERO_TRAILER] == 1);
  key(SDLK_RETURN); key(SDLK_LEFT); key(SDLK_RETURN);
  assert(triUtil == TRI_U_PRESETS && valor[AJ_HERO_TRAILER] == 0 && valor[AJ_PAUSA_ELENCO] == 0);
  ajPenSavedProfile = 0; assert(ajPenSavedSave("Sexta")); ajPenSavedLoad(); assert(ajPenSavedCount == 1);
  valor[AJ_HERO_TRAILER] = 1;
  { int n = ajPenSavedPrepare(0), found = 0; assert(n >= 1); for (int i = 0; i < n; i++) found |= rvOps[i] == AJ_HERO_TRAILER && rvDepois[i] == 0; assert(found); }
  assert(ajPenSavedDelete(0) && !ajPenSavedCount);
  key(SDLK_ESCAPE); assert(!triUtil && triIlha == TRI_CHIPS && triChip == TRI_C_PRESETS);
  // The tour chip opens the tour; leaving it returns to the chip.
  triChip = TRI_C_TOUR; key(SDLK_RETURN); assert(tourAberto);
  tourSair(); assert(!tourAberto && triIlha == TRI_CHIPS && triChip == TRI_C_TOUR);

  // Parental + Wave 1: TRI_P_REMOVER_PIN hidden when no PIN is defined, shown when PIN exists.
  triIniciar();
  assert(!admin_perfil_pin_definido(perfis_ativo()) && !triParentalVisivel(TRI_P_REMOVER_PIN));
  triSecFoco = nSecoes; key(SDLK_RETURN);
  // Pranchas do Controle parental (22/12/2026): duas entradas, cada uma com a página dela.
  assert(triUtil == TRI_U_PARENTAL && triIlha == TRI_LISTA && pgParGrupo == -1);
  key(SDLK_DOWN); key(SDLK_RETURN); assert(pgParGrupo == 1 && triLinha == TRI_P_PERFIL);
  key(SDLK_DOWN); assert(triLinha == TRI_P_TEMPO);
  for (int i = 0; i < TRI_P_N + 2; i++) key(SDLK_DOWN); assert(triLinha == TRI_P_N - 1);
  key(SDLK_ESCAPE); assert(triUtil == TRI_U_PARENTAL && pgParGrupo == -1);
  key(SDLK_UP); key(SDLK_RETURN); assert(pgParGrupo == 0 && triLinha == TRI_P_INFANTIL);
  key(SDLK_DOWN); assert(triLinha == TRI_P_TRAVAR);
  key(SDLK_DOWN); assert(triLinha == TRI_P_PIN);
  key(SDLK_DOWN); assert(triLinha == TRI_P_PIN);   // TRI_P_REMOVER_PIN skipped!
  assert(admin_perfil_pin_definir(perfis_ativo(), "4826"));
  assert(triParentalVisivel(TRI_P_REMOVER_PIN));
  triLinha = TRI_P_PIN; key(SDLK_DOWN); assert(triLinha == TRI_P_REMOVER_PIN);
  admin_perfil_pin_remover(perfis_ativo());
  key(SDLK_ESCAPE); assert(triUtil == TRI_U_PARENTAL && pgParGrupo == -1);
  key(SDLK_ESCAPE); assert(!triUtil && triIlha == TRI_SECOES && triSecFoco == nSecoes);
  // Server master switch disables server actions and AJ_*_SAIR uses 2-OK confirm.
  assert(valor[AJ_JF_LIGADO] != 0 && inativa(AJ_JF_SAIR) && inativa(AJ_PX_SERVIDOR));
  assert(uxRequisito(AJ_JF_SAIR) == AJ_JF_LIGADO && uxRequisito(AJ_PX_SERVIDOR) == AJ_JF_LIGADO);
  valor[AJ_JF_LIGADO] = 0;
  assert(!inativa(AJ_JF_SAIR) && !inativa(AJ_PX_SERVIDOR));
  focarOpcao(AJ_JF_SAIR); triIlha = TRI_LISTA;
  key(SDLK_RETURN); assert(sairArmado == AJ_JF_SAIR);
  assert(strcmp(textoLeitura(AJ_JF_SAIR), i18n("OK de novo para sair")) == 0);
  key(SDLK_RETURN); assert(sairArmado == 0);
  // Debrid Provider Sheet opens cleanly, isolates test status per provider, and 2-OK removes local key.
  definirValorDireto(AJ_DEBRID_LIGADO, 0);
  debDefinir(AJ_DEBRID_RD, "rd-local-1234");
  assert(debrid_origem("realdebrid") == 2 && debTemLocal(AJ_DEBRID_RD));
  // Prancha WbsLZ: na página, Testar, Trocar a chave (pelo QR ou digitando) e Remover.
  // Remover pede 2 OK.
  focarOpcao(AJ_DEBRID_RD); keyT(SDLK_RETURN, SDL_KEYDOWN, 100, 0);
  assert(triSegDesde && triSegOp == AJ_DEBRID_RD);
  keyT(SDLK_RETURN, SDL_KEYUP, 300, 0);
  assert(!triSheetModo && debFolhaOp == AJ_DEBRID_RD && pgAcoesNoInsp() && debFolhaFoco == 2);   // with a key saved, "Testar a conta agora" comes first
  key(SDLK_DOWN); assert(debFolhaFoco == (celb_disponivel() ? 0 : 1));
  key(SDLK_DOWN); assert(debFolhaFoco == 3);
  debTesteSlot[DEBRID_TB].ok = 1;
  snprintf(debTesteSlot[DEBRID_TB].msg, sizeof debTesteSlot[DEBRID_TB].msg, "%s", "tb-only");
  atomic_store(&debTesteSlot[DEBRID_TB].est, 2);
  assert(strcmp(adTesteTexto(DEBRID_RD), adTesteTexto(DEBRID_TB)) != 0);
  key(SDLK_DOWN); assert(debFolhaFoco == 3);
  key(SDLK_RETURN); assert(debRemoverArmado == AJ_DEBRID_RD && debTemLocal(AJ_DEBRID_RD));
  key(SDLK_RETURN); assert(!debRemoverArmado && !debTemLocal(AJ_DEBRID_RD) && debrid_origem("realdebrid") == 0 && !triSheetModo);
  while (debFolhaOp) key(SDLK_ESCAPE);
  assert(focoOp == AJ_DEBRID_RD);
  // Dedicated 2-column sub-page geometry (Add-ons & Plugins) keeps header above both columns and wide left list.
  { GfxRect cab, lista, insp;
    ajSubGeometria(&cab, &lista, &insp);
    assert(lista.x == cab.x && lista.y >= cab.y + cab.h && insp.y >= cab.y + cab.h);
    assert(insp.x >= lista.x + lista.w && insp.x + insp.w <= cab.x + cab.w + 0.5f);
    assert(lista.w > cab.w * 0.50f); }


  // Wave 3: Ordered inline controls vs nominal lists, and signed offsets centered at 0.5.
  assert(!ajOrdenada(AJ_IDIOMA) && !ajOrdenada(AJ_AUD_LINGUA) && !ajOrdenada(AJ_FONTE_UI));
  assert(!ajOrdenada(AJ_VIDRO_FOSCO) && !ajOrdenada(AJ_TELA_ABERTURA) && ajOrdenada(AJ_LARGURA_DP));
  assert(ajOrdenada(AJ_LEG1_OPACIDADE) && ajOrdenada(AJ_ESCALA_TEXTO) && ajOrdenada(AJ_TAMANHO_AJUSTES));
  assert(ajAssinado(AJ_LEG1_ATRASO) && fabsf(ajFracao(AJ_LEG1_ATRASO, 0) - 0.5f) < 1e-4f);
  assert(ajAssinado(AJ_LEG2_ATRASO) && fabsf(ajFracao(AJ_LEG2_ATRASO, 0) - 0.5f) < 1e-4f);
  assert(ajAssinado(AJ_AUDIO_OFFSET) && fabsf(ajFracao(AJ_AUDIO_OFFSET, 0) - 0.5f) < 1e-4f);


  // Values other than the ones this test touched are untouched.
  memcpy(valor, before, sizeof before);
  puts("PASS: three-island Settings: routes, reachability, review/undo, presets, parental, Waves 1-3");
  return 0;
}
