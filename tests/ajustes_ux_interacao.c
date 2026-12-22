// Exercita o contrato do controle com persistência real numa pasta descartável.
#include "../src/ajustes.c"
#include "nvtmp.h"
#include "../src/addonsui.h"
#include "../src/pluginsui.h"
#include <assert.h>
#include <unistd.h>

static void key(SDL_Keycode k) {
  SDL_Event e = {0}; e.type = SDL_KEYDOWN; e.key.keysym.sym = k;
  ajustes_evento(&e);
}
static char *arquivo(void) {
  char path[700]; long n; FILE *f; char *b;
  snprintf(path, sizeof path, "%s/ajustes.txt", dirAjustes);
  f = fopen(path, "rb"); assert(f);
  fseek(f, 0, SEEK_END); n = ftell(f); rewind(f);
  b = calloc((size_t)n + 1, 1); assert(b);
  assert(fread(b, 1, n, f) == (size_t)n); fclose(f); return b;
}
static void igual(const char *antes) { char *depois = arquivo(); assert(!strcmp(antes, depois)); free(depois); }
static void abrir(int op) { focarOpcao(op); key(SDLK_RETURN); assert(uxEditor); }

int main(void) {
  char dir[1024], bad[1400]; char *antes;
  int original, foco, n, i;
  snprintf(dir, sizeof dir, "%s/nuvio-ajustes-interacao-XXXXXX", nvt_dir());
  assert(mkdtemp(dir)); assert(SDL_Init(SDL_INIT_TIMER) == 0);
  assert(setenv("NUVIO_DADOS", dir, 1) == 0);
  dados_iniciar(dir); assert(!strcmp(dados_dir(), dir)); snprintf(dirAjustes, sizeof dirAjustes, "%s", dir);
  player_dir(dir); // Keep subtitle preferences in this fixture's data folder too.
  ajustes_iniciar(); assert(gravar());

  // Update notifications: local preference preserves the default and
  // survives real disk reloads. Off suppresses automatic notices only.
  assert(ajustes_update_notifications());
  assert(ajustes_escopo(AJ_UPDATE_NOTIFICATIONS)==ESC_TV);
  assert(!ajustePortavel(AJ_UPDATE_NOTIFICATIONS) && !ajusteAparelho(AJ_UPDATE_NOTIFICATIONS));
  for(int enabled=0;enabled<2;enabled++) {
    assert(definirValorDireto(AJ_UPDATE_NOTIFICATIONS,enabled?0:1));
    ajustes_dir(dir);ajustes_iniciar();
    assert(ajustes_update_notifications()==enabled);
  }

  // Legacy secondary opacity keeps 100/75/50/25%; fine values and inheritance
  // survive reload, and the new key wins in either file order.
  {
    char path[700];snprintf(path,sizeof path,"%s/ajustes.txt",dir);
    const int legacyPct[]={0,100,75,50,25};
    VideoLegendaEstilo primary={120,0,0,3,1,0,0,0,0,-1},secondary;
    for(int old=0;old<=4;old++) {
      FILE *f=fopen(path,"w");assert(f);fprintf(f,"legenda2OpacidadeLocal %d\n",old);fclose(f);
      ajustes_dir(dir);ajustes_iniciar();ajustes_leg2_estilo(&primary,&secondary);
      assert(leg_opacidade_pct(secondary.opacidade)==(old?legacyPct[old]:100));
    }
    for(int order=0;order<2;order++) {
      FILE *f=fopen(path,"w");assert(f);
      const char *fine="legenda2OpacidadeFinaLocal 8\n",*old="legenda2OpacidadeLocal 4\n";
      fprintf(f,"%s%s",order?fine:old,order?old:fine);fclose(f);
      ajustes_dir(dir);ajustes_iniciar();ajustes_leg2_estilo(&primary,&secondary);
      assert(leg_opacidade_pct(secondary.opacidade)==65);
      assert(gravar());ajustes_dir(dir);ajustes_iniciar();ajustes_leg2_estilo(&primary,&secondary);
      assert(leg_opacidade_pct(secondary.opacidade)==65);
    }
    valor[AJ_LEG2_OPACIDADE]=0;primary.opacidade=leg_opacidade_modo(35);
    ajustes_leg2_estilo(&primary,&secondary);assert(leg_opacidade_pct(secondary.opacidade)==35);
    assert(remove(path)==0);ajustes_iniciar();assert(gravar());

    // F1-profile: ajustes-p<N>.txt from older builds carries the legacy key.
    // Switch, edit and the 2.1 migration must keep the profile's own value
    // (0 = follows primary), never the active profile's, and the new key wins.
    int keep[AJ_N];memcpy(keep,valor,sizeof keep);
    for(int old=0;old<=4;old++) {
      char line[64],*p2;snprintf(line,sizeof line,"legenda2OpacidadeLocal %d\n",old);
      int want=leg_opacidade_secundaria_migrar(old);
      snprintf(bad,sizeof bad,"legenda2OpacidadeFinaLocal %d\n",want);
      assert(dados_gravar("ajustes-p2.txt",line));
      valor[AJ_LEG2_OPACIDADE]=8;ajustes_perfil_restaurar(2);
      assert(valor[AJ_LEG2_OPACIDADE]==want);
      assert(dados_gravar("ajustes-p2.txt",line));
      valor[AJ_LEG2_OPACIDADE]=8;assert(ajustes_edicao_iniciar(2));
      assert(valor[AJ_LEG2_OPACIDADE]==want);
      ajustes_edicao_encerrar();assert(valor[AJ_LEG2_OPACIDADE]==8);
      p2=dados_ler("ajustes-p2.txt");assert(p2 && strstr(p2,bad));free(p2);
      assert(dados_gravar("ajustes-p2.txt",line));
      dados_apagar("ajustes-escopo.txt");
      { const int ps[]={2};assert(ajustes_migrar_escopo_para(ps,1,1)); }
      p2=dados_ler("ajustes-p2.txt");assert(p2 && strstr(p2,bad));free(p2);
    }
    for(int order=0;order<2;order++) {
      const char *fine="legenda2OpacidadeFinaLocal 8\n",*old="legenda2OpacidadeLocal 4\n";
      snprintf(bad,sizeof bad,"%s%s",order?fine:old,order?old:fine);
      assert(dados_gravar("ajustes-p2.txt",bad));
      valor[AJ_LEG2_OPACIDADE]=0;ajustes_perfil_restaurar(2);
      assert(valor[AJ_LEG2_OPACIDADE]==8);
    }
    dados_apagar("ajustes-p2.txt");dados_apagar("ajustes-escopo.txt");dados_apagar("ajustes.txt.pre21");
    memcpy(valor,keep,sizeof keep);valor[AJ_LEG2_OPACIDADE]=0;assert(gravar());

    // Device-backup restore uses stable player IDs (old leg_opacidade 2 =
    // 50%), and migrates the secondary key even without a local legacy file.
    const char *device=dados_aparelho_id();assert(*device);
    for(int old=0;old<=4;old++) {
      Jsw w;jsw_iniciar(&w);jsw_obj_ini(&w);
      jsw_chave(&w,"c_devices_v1");jsw_obj_ini(&w);
      jsw_chave(&w,device);jsw_obj_ini(&w);
      jsw_chave(&w,"values");jsw_obj_ini(&w);
      jsw_ci(&w,"c_legenda2OpacidadeLocal",old);jsw_obj_fim(&w);
      jsw_chave(&w,"files");jsw_obj_ini(&w);
      ajusteHex(&w,"file0","leg_opacidade 2\n");jsw_obj_fim(&w);
      jsw_obj_fim(&w);jsw_obj_fim(&w);jsw_obj_fim(&w);
      ajustesDeviceAplicar(jsw_texto_final(&w));jsw_livre(&w);
      assert(leg_opacidade_pct(player_leg_estilo()->opacidade)==50);
      ajustes_leg2_estilo(player_leg_estilo(),&secondary);
      assert(leg_opacidade_pct(secondary.opacidade)==(old?legacyPct[old]:50));
    }
    for(int order=0;order<2;order++) {
      char blob[700];snprintf(blob,sizeof blob,
        "{\"c_devices_v1\":{\"%s\":{\"values\":{%s}}}}",device,
        order?"\"c_legenda2OpacidadeFinaLocal\":8,\"c_legenda2OpacidadeLocal\":4":
              "\"c_legenda2OpacidadeLocal\":4,\"c_legenda2OpacidadeFinaLocal\":8");
      ajustesDeviceAplicar(blob);ajustes_leg2_estilo(player_leg_estilo(),&secondary);
      assert(leg_opacidade_pct(secondary.opacidade)==65);
    }
    // Every primary level survives disk reload. Review/undo receives the UI
    // position, not the stored ID; 75% (position 5) must not become ID 5 (90%).
    for(int pct=5;pct<=100;pct+=5) {
      int op=AJ_LEG1_OPACIDADE,index=(100-pct)/5;
      assert(rvEstiloLegenda(&op,&index,1));
      player_leg_estilo_carregar();
      assert(leg_opacidade_pct(player_leg_estilo()->opacidade)==pct);
    }
    // Old presets and fresh presets retain the same opacity after reloading.
    char presetFile[80];snprintf(presetFile,sizeof presetFile,"settings-presets-%d.txt",perfis_ativo());
    assert(dados_gravar(presetFile,"name=Legacy\n-legenda1Opacidade=1\nlegenda2OpacidadeLocal=3\n"));
    ajPenSavedForget();ajPenSavedProfile=-1;ajPenSavedLoad();
    assert(ajPenSavedValues[0][AJ_LEG1_OPACIDADE]==5);
    assert(ajPenSavedValues[0][AJ_LEG2_OPACIDADE]==11);
    ajPenSavedValues[0][AJ_LEG1_OPACIDADE]=13; // 35%
    assert(ajPenSavedWrite());ajPenSavedForget();ajPenSavedProfile=-1;ajPenSavedLoad();
    assert(ajPenSavedValues[0][AJ_LEG1_OPACIDADE]==13);
    assert(ajPenSavedValues[0][AJ_LEG2_OPACIDADE]==11);
    dados_apagar(presetFile);ajPenSavedForget();
    // Primary style is device-only: the account blob never carries the
    // percent-ordered Settings position (F2), only the stable player file.
    { char *up=ajustesExtras();assert(up && !strstr(up,"legenda1Opacidade"));free(up); }
    valor[AJ_LEG2_OPACIDADE]=0;assert(gravar());
  }

  // Remember last profile: device-local, OFF by default, survives reload.
  assert(!ajustes_lembrar_perfil());
  assert(ajustes_escopo(AJ_REMEMBER_PROFILE)==ESC_TV);
  assert(!ajustePortavel(AJ_REMEMBER_PROFILE) && !ajusteAparelho(AJ_REMEMBER_PROFILE));
  for(int enabled=0;enabled<2;enabled++) {
    assert(definirValorDireto(AJ_REMEMBER_PROFILE,enabled?0:1));
    ajustes_dir(dir);ajustes_iniciar();
    assert(ajustes_lembrar_perfil()==enabled);
  }

  // Seekr: sem chave abre fluxo de credencial ao ligar; chave propria permite ligar e recarregar.
  {
    assert(!ajustes_seekr_habilitado());
    antes = arquivo();
    assert(uxAlternarDireto(AJ_SEEKR_LIGADO));
    assert(teclado_aberto() && stCampo == AJ_SEEKR_CHAVE && !ajustes_seekr_ligado());
    { SDL_Event esc = { 0 }; esc.type = SDL_KEYDOWN; esc.key.keysym.sym = SDLK_ESCAPE; teclado_evento(&esc); }
    teclado_esquecer(); teclado_resultado(); stCampo = -1;
    igual(antes); free(antes);
    seekrDefinir("seekr-chave-ficticia");
    assert(uxAlternarDireto(AJ_SEEKR_LIGADO) && ajustes_seekr_ligado());
    ajustes_iniciar();
    assert(ajustes_seekr_ligado() && seekr_tem_chave());
    seekrDefinir("");
    assert(!ajustes_seekr_ligado() && !seekr_tem_chave());
    assert(uxValorAtual(AJ_SEEKR_LIGADO) == 1);
    assert(definirValorDireto(AJ_SEEKR_LIGADO, 1));
  }

  // Palco regression: OK on a three-value row normally cycles in place. For
  // the library source the next value can be a disabled service, so cycling
  // left Trakt stuck forever; OK must open the filtered editor instead.
  {
    int ant = valor[AJ_SALVOS_DEST];
    trakt_definir("token-de-teste", "cliente-de-teste");
    simklauth_esquecer();
    assert(definirValorDireto(AJ_SALVOS_DEST, AJ_SALVOS_TRAKT));
    focarOpcao(AJ_SALVOS_DEST);
    assert(triBladeLayout() && ajSegmentada(AJ_SALVOS_DEST) && nValores(AJ_SALVOS_DEST) == 3);
    key(SDLK_RETURN);
    assert(uxEditor && uxPendente == AJ_SALVOS_TRAKT);
    key(SDLK_UP); key(SDLK_RETURN);
    assert(!uxEditor && valor[AJ_SALVOS_DEST] == AJ_SALVOS_LOCAL);
    trakt_definir("", "");
    valor[AJ_SALVOS_DEST] = ant;
  }

  // Fonte da biblioteca: o editor so navega entre servicos ligados; Nuvio
  // (LOCAL) fica sempre. Simkl desligado nao pode ser focado nem confirmado.
  {
    int ant = valor[AJ_SALVOS_DEST];
    valor[AJ_SALVOS_DEST] = AJ_SALVOS_LOCAL;
    trakt_definir("token-de-teste", "cliente-de-teste");
    simklauth_esquecer();
    abrir(AJ_SALVOS_DEST);
    assert(uxPendente == AJ_SALVOS_LOCAL);
    key(SDLK_DOWN); assert(uxPendente == AJ_SALVOS_TRAKT);
    key(SDLK_DOWN); assert(uxPendente == AJ_SALVOS_TRAKT);   // Simkl nao entra
    key(SDLK_UP); assert(uxPendente == AJ_SALVOS_LOCAL);
    key(SDLK_RETURN); assert(!uxEditor && valor[AJ_SALVOS_DEST] == AJ_SALVOS_LOCAL);
    abrir(AJ_SALVOS_DEST); key(SDLK_DOWN); key(SDLK_RETURN);
    assert(!uxEditor && valor[AJ_SALVOS_DEST] == AJ_SALVOS_TRAKT);
    trakt_definir("", "");
    valor[AJ_SALVOS_DEST] = ant;
  }

  // #427: a saved request above the RAM cap stays visible, but cannot be selected again.
  {
    char t[160];
    int lingua = valor[AJ_IDIOMA];
    valor[AJ_IDIOMA] = IDIOMA_PT + 1;
    int cap = tex_teto_ram_mb();
    assert(cap == 160);   // no tex_iniciar: unknown RAM uses the conservative cap
    valor[AJ_TEX_MB] = 6;
    assert(gravar());
    assert(!strcmp(textoValor(AJ_TEX_MB), "512 MB → 160 MB nesta TV"));
    uxValorTexto(AJ_TEX_MB, 6, t, sizeof t);
    assert(!strcmp(t, textoValor(AJ_TEX_MB)));
    assert(ajustes_tex_mb() == 512 && valor[AJ_TEX_MB] == 6);
    assert(passoAdiante(AJ_TEX_MB, -1) == 2);
    assert(passoAdiante(AJ_TEX_MB, 1) == 0);
    uxAbrirEditor(AJ_TEX_MB);
    key(SDLK_UP); assert(uxPendente == 2);
    key(SDLK_DOWN); assert(uxPendente == 2);
    ajPontEdValor(6, 0); assert(uxPendente == 2);
    // Clicking a visible unavailable memory size must not confirm 160 MB.
    {
      const PonteiroAlvo *alvos;
      SDL_Event e = {0};
      int alvo, total;
      antes = arquivo();
      ponteiro_iniciar(); ponteiro_teste_janela(1920, 1080);
      ponteiro_teste_toque(1);
      ponteiro_quadro(SDL_GetTicks());
      ajPontEditor = 1;
      gfx_opacidade_grupo = 0;  // register real editor targets without a GL context
      GfxRect painel = aj2EditorR(); painel.w = 1100; painel.h = 1400;  // all RAM rows visible, no GPU preview
      aj2EditorEscolha(painel);
      ponteiro_desenhar();
      gfx_opacidade_grupo = 1;
      total = ponteiro_teste_lista(&alvos);
      for (alvo=0;alvo<total;alvo++) {
        int v=alvos[alvo].a;
        if(v>=0 && v<nValores(AJ_TEX_MB) && texAcima(v) && !alvos[alvo].focar && !alvos[alvo].ativar)break;
      }
      assert(alvo < total);
      e.type = SDL_MOUSEBUTTONDOWN; e.button.button = SDL_BUTTON_LEFT;
      e.button.x = (int)(alvos[alvo].x + alvos[alvo].w / 2);
      e.button.y = (int)(alvos[alvo].y + alvos[alvo].h / 2);
      assert(ponteiro_evento(&e, ajustes_evento));
      assert(uxEditor == 1 && uxPendente == 2 && valor[AJ_TEX_MB] == 6);
      igual(antes); free(antes);
      e.type = SDL_MOUSEBUTTONUP;
      assert(ponteiro_evento(&e, ajustes_evento));
      ponteiro_teste_toque(0); ajPontEditor = 0;
    }
    assert(!definirValorDireto(AJ_TEX_MB, 5));
    key(SDLK_ESCAPE);
    valor[AJ_TEX_MB] = 2;
    assert(passoAdiante(AJ_TEX_MB, 1) == 0);
    assert(!strcmp(textoValor(AJ_TEX_MB), "160 MB"));
    valor[AJ_TEX_MB] = 0;
    assert(passoAdiante(AJ_TEX_MB, -1) == 2);
    assert(!strcmp(textoValor(AJ_TEX_MB), "Automático"));
    valor[AJ_IDIOMA] = lingua;
  }

  // Glass is reachable without advanced settings; Wave 2 progressive disclosure
  // hides Glass outline while Glass is OFF, and Search can authorize enabling it.
  assert(!uxAvancada(AJ_VIDRO) && !uxAvancada(AJ_VIDRO_CONTORNO));
  original = valor[AJ_VIDRO]; valor[AJ_VIDRO] = 1;
  for (i = 0; i < AJ_N_TELA; i++) {
    if (TELA[i].tipo != IT_OPC) continue;
    if (TELA[i].op == AJ_VIDRO) {
      valor[AJ_AVANCADAS] = 1;   // global advanced toggle Desligado
      focarOpcao(AJ_VIDRO);
      assert(visivel(i) && focavel(i));
    } else if (TELA[i].op == AJ_VIDRO_CONTORNO) {
      // Prancha lRxKt (22/12/2026): no Sólido a linha fica à vista, indisponível.
      assert(visivel(i) && inativa(AJ_VIDRO_CONTORNO));
    }
  }
  assert(inativa(AJ_VIDRO_CONTORNO));
  assert(uxRequisito(AJ_VIDRO_CONTORNO) == AJ_VIDRO);
  assert(strstr(ajudaOpcao(AJ_VIDRO_CONTORNO), "Escolha Automática em Material da interface"));   // texto da TV (d616e5089)
  // Search deep-link to a dependency-hidden row prompts to authorize its parent.
  antes = arquivo();
  ajustes_abrir_opcao(AJ_VIDRO_CONTORNO); ajustes_iniciar();
  assert(triBuscaAuthOp == AJ_VIDRO_CONTORNO && valor[AJ_VIDRO] == 1);
  igual(antes); free(antes);
  triBuscaAutorizarExecutar();
  assert(lig(AJ_VIDRO) && focoOp == AJ_VIDRO_CONTORNO && visivel(focoItem));
  // Visible prerequisite switch: Exit player needs On-screen clock, OK turns it on.
  { int r0 = valor[AJ_RELOGIO], s0 = valor[AJ_SAIDA_PLAYER];
    valor[AJ_RELOGIO] = 1; valor[AJ_SAIDA_PLAYER] = 0;
    assert(gravar());
    assert(inativa(AJ_SAIDA_PLAYER) && visivel(focoItem));
    focarOpcao(AJ_SAIDA_PLAYER);
    antes = arquivo();
    assert(uxLigarRequisitos(AJ_SAIDA_PLAYER, 0) == 1); igual(antes);
    assert(ajLinhaAviso(focoItem));
    key(SDLK_RETURN); assert(!uxEditor && lig(AJ_RELOGIO) && !inativa(AJ_SAIDA_PLAYER) && focoOp == AJ_SAIDA_PLAYER);
    { char *d = arquivo(); assert(strcmp(antes, d)); free(d); } free(antes);
    valor[AJ_RELOGIO] = r0; valor[AJ_SAIDA_PLAYER] = s0; assert(gravar()); }
  // 2.0.3 (M3): "OK liga" also chains when the parent row requires a sibling.
  valor[AJ_CW_LIGADO] = 0; valor[AJ_CW_THUMB] = 1; valor[AJ_CW_BLUR_PROX] = 1;
  assert(inativa(AJ_CW_BLUR_PROX) && uxLigarRequisitos(AJ_CW_BLUR_PROX, 0) == 2);
  focarOpcao(AJ_CW_BLUR_PROX); key(SDLK_RETURN);
  assert(lig(AJ_CW_THUMB) && lig(AJ_CW_BLUR_PROX) && !inativa(AJ_CW_BLUR_PROX));
  // A child right under its parent is indented; the first row of a block is not.
  { int k, ti = -1, tb = -1;
    for (k = 0; k < AJ_N_TELA; k++) if (TELA[k].tipo == IT_OPC) {
      if (TELA[k].op == AJ_CW_THUMB) ti = k;
      if (TELA[k].op == AJ_CW_LIGADO) tb = k; }
    assert(ti > 0 && tb > 0 && ajLinhaFilha(ti) && !ajLinhaFilha(tb)); }
  valor[AJ_VIDRO] = original;

  // 2.1: OK flips a switch at once and persists it (no draft editor), like 2.0.3.
  valor[AJ_RELOGIO] = 0; assert(gravar()); assert(ehInterruptor(AJ_RELOGIO));
  focarOpcao(AJ_RELOGIO); antes = arquivo();
  key(SDLK_RETURN);
  assert(!uxEditor && !uxAvisoRisco && !uxRestaurar && valor[AJ_RELOGIO] == 1);
  { char *depois = arquivo(); assert(strcmp(antes, depois)); free(depois); } free(antes);
  assert(strstr(uxAviso, "salvo"));
  key(SDLK_RETURN);
  assert(!uxEditor && valor[AJ_RELOGIO] == 0);   // OK flips it back, still without an editor
  { char falho[1400]; snprintf(falho, sizeof falho, "%s/ausente", dir); snprintf(dirAjustes, sizeof dirAjustes, "%s", falho);
    key(SDLK_RETURN);   // the file cannot be written: the value stays and the row says so
    assert(valor[AJ_RELOGIO] == 0 && !uxEditor); assert(strstr(uxAviso, "salvar"));
    snprintf(dirAjustes, sizeof dirAjustes, "%s", dir); }
  // Inactive visible dependency: Exit player turns on On-screen clock on OK.
  { int r0 = valor[AJ_RELOGIO]; valor[AJ_RELOGIO] = 1; focarOpcao(AJ_SAIDA_PLAYER); key(SDLK_RETURN); assert(!uxEditor && lig(AJ_RELOGIO)); valor[AJ_RELOGIO] = r0; assert(gravar()); }
  focarOpcao(AJ_RELOGIO);

  // #238: opcao inativa explica a dependencia DELA, nunca a da profundidade.
  { int i0 = valor[AJ_FONTE_MANUAL], r0 = valor[AJ_RELOGIO], s0 = valor[AJ_SEEKR_LIGADO];
    int ops[] = { AJ_SAIDA_PLAYER, AJ_SEEKR_FITA, AJ_SEEKR_AJUSTE };
    valor[AJ_FONTE_MANUAL] = 0; valor[AJ_RELOGIO] = 1; valor[AJ_SEEKR_LIGADO] = 1;  // 0 = ligado (lig)
    for (i = 0; i < (int)(sizeof ops / sizeof ops[0]); i++) {
      assert(inativa(ops[i]));
      assert(!strstr(ajudaOpcao(ops[i]), "profundidade"));
    }
    assert(!inativa(AJ_FONTE_PRAZO));   /* #238: sem dependencia, nem da profundidade nem de Escolher a fonte */
    valor[AJ_FONTE_MANUAL] = 1; assert(!inativa(AJ_FONTE_PRAZO)); valor[AJ_FONTE_MANUAL] = 0;
    assert(strstr(ajudaOpcao(AJ_SAIDA_PLAYER), "Relógio na tela"));
    assert(strstr(ajudaOpcao(AJ_SEEKR_FITA), "Miniaturas na barra de tempo"));
    valor[AJ_FONTE_MANUAL] = i0; valor[AJ_RELOGIO] = r0; valor[AJ_SEEKR_LIGADO] = s0;
    for (i = 0; i < AJ_N; i++)
      if (inativa(i) && strstr(ajudaOpcao(i), "profundidade"))
        assert(!ajustes_profundidade());
  }

  // Palco (239b6fe6c) edits a short choice inline: OK cycles it and no key
  // opens the draft editor. The draft/cancel/persist contract below belongs to
  // the list layout, where OK opens the editor; pin it instead of depending on
  // the screen-width default.
  // 22/12/2026 (prancha L4TDnS): "Lista" na TV usa o esqueleto da TV deitada.
  valor[AJ_LAYOUT_AJUSTES] = 1; assert(triBladeLayout() && pgLista());
  // The editor is a vertical list in the inspector: Up/Down step the draft,
  // Right goes to "Restaurar padrao" and Left returns, the value only changes on OK, Back cancels.
  valor[AJ_HOME_LAYOUT] = 0; assert(gravar());
  original = valor[AJ_HOME_LAYOUT]; antes = arquivo(); abrir(AJ_HOME_LAYOUT);
  key(SDLK_DOWN); assert(uxPendente != original); assert(valor[AJ_HOME_LAYOUT] == original); igual(antes);
  key(SDLK_UP); assert(uxPendente == original); key(SDLK_RIGHT); assert(uxRodape && uxPendente == original);
  key(SDLK_LEFT); assert(!uxRodape && uxPendente == original); key(SDLK_DOWN); assert(uxPendente != original); assert(valor[AJ_HOME_LAYOUT] == original); igual(antes);
  SDL_Event repetida = {0}; repetida.type = SDL_KEYDOWN;
  repetida.key.keysym.sym = SDLK_RETURN; repetida.key.repeat = 1;
  ajustes_evento(&repetida); assert(uxEditor && valor[AJ_HOME_LAYOUT] == original); igual(antes);
  key(SDLK_ESCAPE); assert(!uxEditor); assert(valor[AJ_HOME_LAYOUT] == original); igual(antes); free(antes);
  abrir(AJ_HOME_LAYOUT); key(SDLK_DOWN); key(SDLK_RETURN);
  assert(!uxEditor && valor[AJ_HOME_LAYOUT] != original);
  antes = arquivo(); key(SDLK_LEFT); assert(triSubmenu < 0 && triIlha == TRI_LISTA);
  key(SDLK_LEFT); assert(focoIndice && triIlha == TRI_SECOES); igual(antes); free(antes);

  // Número só aplica o candidato final, sem gravar cada passo.
  original = valor[AJ_LARGURA_DP]; antes = arquivo(); abrir(AJ_LARGURA_DP);
  key(SDLK_RIGHT); key(SDLK_RIGHT); key(SDLK_RIGHT);
  assert(valor[AJ_LARGURA_DP] == original); igual(antes); free(antes);
  key(SDLK_RETURN); assert(valor[AJ_LARGURA_DP] == original + 3 * OPCOES[AJ_LARGURA_DP].passo);

  // Eixo horizontal, limites, cancelamento e estado visual continuo (Down vai a "Restaurar padrao", Up volta).
  abrir(AJ_LARGURA_DP); original = valor[AJ_LARGURA_DP];
  key(SDLK_LEFT); assert(uxPendente == original-OPCOES[AJ_LARGURA_DP].passo);
  key(SDLK_DOWN); assert(uxRodape && uxPendente == original-OPCOES[AJ_LARGURA_DP].passo);
  key(SDLK_UP); assert(!uxRodape);
  for (i=0;i<1000;i++) key(SDLK_LEFT);
  assert(uxPendente == OPCOES[AJ_LARGURA_DP].min);
  for (i=0;i<1000;i++) key(SDLK_RIGHT);
  assert(uxPendente == OPCOES[AJ_LARGURA_DP].max);
  key(SDLK_ESCAPE); assert(valor[AJ_LARGURA_DP] == original);
  valor[AJ_ANIM] = 0;
  ajMovPronto[AJ_RELOGIO] = 0; valor[AJ_RELOGIO] = 0;
  assert(ajMov(AJ_RELOGIO,0) == 0);
  valor[AJ_RELOGIO] = 1; ajMovAtualizar(0.016f);
  assert(ajMovValor[AJ_RELOGIO] > 0 && ajMovValor[AJ_RELOGIO] < 1);
  float meio = ajMovValor[AJ_RELOGIO];
  valor[AJ_RELOGIO] = 0; ajMovAtualizar(0.016f);
  assert(ajMovValor[AJ_RELOGIO] < meio && ajMovValor[AJ_RELOGIO] > 0);
  valor[AJ_ANIM] = 1; valor[AJ_RELOGIO] = 1; ajMovAtualizar(0.016f);
  assert(ajMovValor[AJ_RELOGIO] == 1); valor[AJ_ANIM] = 0;

  // Diferenças permanecem estáveis após restaurar; confirmação começa em Cancelar.
  uxListarDiferencas(); n = uxNDifs; assert(n >= 2);
  for (i = 0; i < uxNDifs && uxDifs[i] != AJ_LARGURA_DP; i++) { }
  assert(i < uxNDifs);
  uxIndice = 1; focoIndice = 0; uxDifFoco = i; foco = i;
  uxAbrirEditor(AJ_LARGURA_DP); key(SDLK_DOWN); key(SDLK_RETURN);
  assert(uxRestaurar && !uxConfirmar); antes = arquivo();
  key(SDLK_RETURN); assert(uxEditor && !uxRestaurar); igual(antes); free(antes);
  key(SDLK_RETURN); assert(uxRestaurar); key(SDLK_LEFT); key(SDLK_RETURN);
  assert(!uxEditor && valor[AJ_LARGURA_DP] == valorPadrao[AJ_LARGURA_DP]);
  assert(uxIndice == 1 && uxDifFoco == foco && uxNDifs == n);

  // Falha de disco deixa o editor aberto e preserva o valor anterior.
  valor[AJ_HOME_LAYOUT] = 0; abrir(AJ_HOME_LAYOUT); original = valor[AJ_HOME_LAYOUT]; key(SDLK_DOWN);
  snprintf(bad, sizeof bad, "%s/ausente", dir); snprintf(dirAjustes, sizeof dirAjustes, "%s", bad);
  key(SDLK_RETURN); assert(uxEditor && valor[AJ_HOME_LAYOUT] == original); assert(strstr(uxAviso, "salvar"));
  snprintf(dirAjustes, sizeof dirAjustes, "%s", dir); key(SDLK_ESCAPE);

  // Mudança externa durante edição exige rever o candidato antes de aplicar.
  valor[AJ_HOME_LAYOUT] = 0; abrir(AJ_HOME_LAYOUT); key(SDLK_DOWN); valor[AJ_HOME_LAYOUT] = 2; assert(gravar());
  key(SDLK_RETURN); assert(uxEditor && uxPendente == 2); assert(strstr(uxAviso, "outra tela")); key(SDLK_ESCAPE);

  // Wave 2: Avançado encontrado pela busca abre autorização global; confirmar revela e foca.
  valor[AJ_AVANCADAS] = 1; assert(gravar());
  ajustes_abrir_opcao(AJ_TEX_MB); ajustes_iniciar();
  assert(triBuscaAuthOp == AJ_TEX_MB && !lig(AJ_AVANCADAS));
  key(SDLK_ESCAPE); assert(triBuscaAuthOp < 0 && ajustes_pediu_busca() == 2 && !lig(AJ_AVANCADAS));
  ajustes_abrir_opcao(AJ_TEX_MB); ajustes_iniciar();
  assert(triBuscaAuthOp == AJ_TEX_MB);
  key(SDLK_RETURN);
  assert(triBuscaAuthOp < 0 && lig(AJ_AVANCADAS) && focoOp == AJ_TEX_MB && !focoIndice && visivel(focoItem));
  key(SDLK_ESCAPE); assert(ajustes_pediu_busca() == 2); assert(!ajustes_pediu_busca());
  assert(!uxVeioBusca);
  ajustes_abrir_opcao(AJ_TEX_MB); ajustes_iniciar(); assert(uxVeioBusca);
  ajustes_encerrar(); ajustes_iniciar(); assert(!uxVeioBusca);
  focarOpcao(AJ_TEX_MB);
  triIlha=TRI_CHIPS; triChip=TRI_C_BUSCA; key(SDLK_RETURN);
  // Na TV a busca e a folha "Buscar ajuste" (Lv4UN), sem sair de Ajustes; Voltar devolve o utilitario.
  assert(triUtil==TRI_U_BUSCA && !ajustes_pediu_busca());
  key(SDLK_ESCAPE); assert(!triUtil && triIlha==TRI_CHIPS && triChip==TRI_C_BUSCA);
  triIlha=TRI_LISTA; focoIndice=0;

  // Dependência (2.0.3): requisito interruptor, OK liga e o foco fica; requisito
  // que nao e interruptor (o layout), OK leva ate ele e Voltar devolve.
  valor[AJ_HERO_TRAILER] = 1; focarOpcao(AJ_HERO_TRAILER_ESPERA); key(SDLK_RETURN);
  assert(lig(AJ_HERO_TRAILER) && !inativa(AJ_HERO_TRAILER_ESPERA) && focoOp == AJ_HERO_TRAILER_ESPERA && !uxEditor);
  valor[AJ_HOME_LAYOUT] = 1; focarOpcao(AJ_HERO_CHEIO); assert(inativa(AJ_HERO_CHEIO) && !uxLigarRequisitos(AJ_HERO_CHEIO, 0));
  key(SDLK_RETURN); assert(focoOp == AJ_HOME_LAYOUT && !uxEditor && uxRetornarOp == AJ_HERO_CHEIO);
  key(SDLK_ESCAPE); assert(focoOp == AJ_HERO_CHEIO && !focoIndice);

  // 2.1: moving in the list forgets the pending return (as in 2.0.3); Back then
  // goes up one level to the topic row, then to the sections island.
  focarOpcao(AJ_HERO_CHEIO); key(SDLK_RETURN);
  assert(focoOp == AJ_HOME_LAYOUT && uxRetornarOp == AJ_HERO_CHEIO);
  key(SDLK_DOWN); assert(uxRetornarOp == -1);
  key(SDLK_ESCAPE); assert(triSubmenu < 0 && triIlha == TRI_LISTA && !sair);
  key(SDLK_ESCAPE); assert(focoIndice && triIlha == TRI_SECOES && !sair);
  valor[AJ_HOME_LAYOUT] = 0;

  // Category focus memory and global advanced visibility survive presentation changes.
  focarOpcao(AJ_TEX_MB);
  { int sec=secAtual, ti=focoItem;
    // Back from the topic lands on its row; leaving and returning keeps that row.
    int topico=triDono(ti); assert(topico>=0 && triSubmenu==topico);
    key(SDLK_ESCAPE); assert(triSubmenu<0 && focoItem==topico);
    focarSecao(0); assert(secAtual==0); focarSecao(sec); assert(secAtual==sec && focoItem==topico);
    assert(maisItem[sec] >= 0 && !maisAberto[sec]); valor[AJ_AVANCADAS]=1;
    assert(!visivel(ti));
    for(i=0;i<AJ_N_TELA;i++)if(TELA[i].tipo==IT_OPC && uxAvancada(TELA[i].op))assert(!visivel(i));
    valor[AJ_AVANCADAS]=0;
    for(i=0;i<AJ_N_TELA;i++)if(TELA[i].tipo==IT_OPC && uxAvancada(TELA[i].op))assert(visivel(i) || uxDepOculta(TELA[i].op) || !ajOpcaoDisponivel(TELA[i].op) || TELA[i].op==AJ_ICONE_APP);
  }
  // Three islands (2.1): sections move with Up/Down, Right enters, Left/Back restore the section.
  triIniciar();valor[AJ_AVANCADAS]=0; triFocarSecao(0);
  key(SDLK_DOWN); assert(triSecFoco==1 && secAtual==1);
  key(SDLK_UP); assert(triSecFoco==0);
  key(SDLK_RETURN); assert(!focoIndice && triIlha==TRI_LISTA);
  key(SDLK_ESCAPE); assert(focoIndice && triSecFoco==0);
  focarOpcao(AJ_PERFIL_ATIVO); key(SDLK_RETURN); assert(pfTela==PF_MENU);
  key(SDLK_ESCAPE); assert(!pfTela && focoOp==AJ_PERFIL_ATIVO);
  if(triSubmenu>=0){key(SDLK_ESCAPE);assert(triSubmenu<0 && !focoIndice);}
  key(SDLK_ESCAPE); assert(focoIndice);
  triIlha=TRI_CHIPS; triChip=TRI_C_DIF; key(SDLK_RETURN); assert(triUtil==TRI_U_DIF && !focoIndice);
  key(SDLK_ESCAPE); assert(focoIndice && !triUtil);
  // 2.0.3: as listas de addons/plugins voltam para a linha de onde sairam
  // (Fontes e addons), e nao para o indice; Voltar/ESC/Esquerda saem delas.
  { SDL_Event ev = { 0 };
    ajustes_voltar_de_lista(0); ajustes_iniciar();
    assert(!focoIndice && focoOp == AJ_ADDONS && !uxVeioBusca);
    ajustes_voltar_de_lista(1); ajustes_iniciar();
    assert(!focoIndice && focoOp == AJ_PLUGINS);
    ev.type = SDL_KEYDOWN;
    addonsui_abrir(); ev.key.keysym.sym = SDLK_ESCAPE; addonsui_evento(&ev); assert(addonsui_quer_sair());
    addonsui_abrir(); ev.key.keysym.sym = SDLK_LEFT; addonsui_evento(&ev); assert(addonsui_quer_sair());
    pluginsui_abrir(); ev.key.keysym.sym = SDLK_ESCAPE; pluginsui_evento(&ev); assert(pluginsui_quer_sair());
    uxIndice = 1; focoIndice = 1; uxTopo = -1; }
  valor[AJ_ANIM] = 1; ajustes_atualizar(1.0f, SDL_GetTicks());
  assert(animItem[focoItem] == 0);

  // Memória: uma confirmação para o valor final; cancelar não salva.
  valor[AJ_ITENS_FILEIRA] = 0; abrir(AJ_ITENS_FILEIRA); key(SDLK_DOWN); key(SDLK_DOWN);
  antes = arquivo(); key(SDLK_RETURN); assert(uxAvisoRisco && !uxConfirmar); igual(antes);
  key(SDLK_ESCAPE); key(SDLK_ESCAPE); assert(valor[AJ_ITENS_FILEIRA] == 0); igual(antes); free(antes);
  abrir(AJ_ITENS_FILEIRA); key(SDLK_DOWN); key(SDLK_RETURN);
  key(SDLK_LEFT); key(SDLK_RETURN); assert(!uxEditor && valor[AJ_ITENS_FILEIRA] == 1);

  // Guide source selection uses the existing explicit Confirm/Cancel editor.
  valor[AJ_GUIA_FONTE]=0;abrir(AJ_GUIA_FONTE);key(SDLK_DOWN);
  assert(uxEditor && ajustes_guia_fonte()==0);key(SDLK_ESCAPE);assert(ajustes_guia_fonte()==0);
  abrir(AJ_GUIA_FONTE);key(SDLK_DOWN);key(SDLK_RETURN);key(SDLK_LEFT);key(SDLK_RETURN);
  assert(!uxEditor && ajustes_guia_fonte()==1);
  assert(perfilLocal(AJ_GUIA_FONTE) && somenteDesteAparelho(AJ_GUIA_FONTE));
  valor[AJ_GUIA_FONTE]=0;assert(gravar());

  // Keep coverage for every explicit icon, including the new Live TV rows.
  // Unchanged upstream cc87bec3 already uses the generic icon for these two
  // unrelated settings; a Live TV fixture must not require changing their UI.
  int missingIcons=0; // List every gap before failing.
  for (i=0;i<AJ_N_TELA;i++) if (TELA[i].tipo == IT_OPC) {
    int op=TELA[i].op;
    if(op==AJ_MENU_CARTAZ || op==AJ_TRAILER_AUDIO)continue;
    if(!strcmp(ajVisualIcone(op),"aj_settings-2")){fprintf(stderr,"Missing icon: %s\n",OPCOES[op].rotulo);missingIcons++;}
  }
  assert(!missingIcons);

  // Apoiar o projeto: OK abre o painel dos QRs, o foco fica na linha, Voltar e OK fecham.
  assert(apoio_n() > 0);
  focarOpcao(AJ_APOIAR); assert(!apoioAberto);
  key(SDLK_RETURN); assert(apoioAberto && !uxEditor);
  key(SDLK_DOWN); assert(apoioAberto && focoOp == AJ_APOIAR);   // setas nao andam por tras
  key(SDLK_ESCAPE); assert(!apoioAberto && focoOp == AJ_APOIAR);
  key(SDLK_RETURN); assert(apoioAberto); key(SDLK_RETURN); assert(!apoioAberto && focoOp == AJ_APOIAR);

  // Ordered controls open the inspector editor on OK (22/12/2026: on the TV nothing edits on
  // the row); Down goes to "Restaurar padrao" and Up returns; draft never
  // mutates player_leg_estilo() or disk until OK; nominal 32-language list keeps active UI language until OK.
  {
    int layoutAntes = valor[AJ_LAYOUT_AJUSTES];
    valor[AJ_LAYOUT_AJUSTES] = 0; assert(triBladeLayout());
    {
      int tamOrig = player_leg_estilo()->tamanho;
      int atrOrig = player_leg_estilo()->atrasoMs;
      focarOpcao(AJ_LEG1_TAMANHO);
      assert(ajOrdenada(AJ_LEG1_TAMANHO) && !ajEmLinha(AJ_LEG1_TAMANHO));
      antes = arquivo();
      key(SDLK_RIGHT); assert(uxEditor == 1 && uxPendente == tamOrig && player_leg_estilo()->tamanho == tamOrig);   // Right also opens it, untouched
      key(SDLK_ESCAPE); assert(!uxEditor);
      key(SDLK_RETURN); assert(uxEditor == 1 && uxOp == AJ_LEG1_TAMANHO && triEditorBlade());
      key(SDLK_DOWN); assert(uxRodape); key(SDLK_UP); assert(!uxRodape);
      assert(uxEditor == 1 && uxOp == AJ_LEG1_TAMANHO && focoOp == AJ_LEG1_TAMANHO && player_leg_estilo()->tamanho == tamOrig);
      key(SDLK_RIGHT);
      assert(uxPendente == tamOrig + OPCOES[AJ_LEG1_TAMANHO].passo && player_leg_estilo()->tamanho == tamOrig);
      igual(antes);
      key(SDLK_ESCAPE);
      assert(!uxEditor && player_leg_estilo()->tamanho == tamOrig);
      igual(antes);
      key(SDLK_RETURN); key(SDLK_RIGHT); key(SDLK_RETURN);
      assert(!uxEditor && player_leg_estilo()->tamanho == tamOrig + OPCOES[AJ_LEG1_TAMANHO].passo);
      // Signed offset (AJ_LEG1_ATRASO): negative + positive steps work, cancel restores.
      focarOpcao(AJ_LEG1_ATRASO);
      assert(ajAssinado(AJ_LEG1_ATRASO) && ajOrdenada(AJ_LEG1_ATRASO) && !ajEmLinha(AJ_LEG1_ATRASO));
      key(SDLK_RETURN); assert(uxEditor == 1 && uxOp == AJ_LEG1_ATRASO);
      key(SDLK_LEFT); assert(uxPendente == atrOrig - OPCOES[AJ_LEG1_ATRASO].passo && uxPendente < 0);
      assert(player_leg_estilo()->atrasoMs == atrOrig);
      key(SDLK_ESCAPE); assert(!uxEditor && player_leg_estilo()->atrasoMs == atrOrig);
      key(SDLK_RETURN); key(SDLK_RIGHT); key(SDLK_RETURN);
      assert(!uxEditor && player_leg_estilo()->atrasoMs == atrOrig + OPCOES[AJ_LEG1_ATRASO].passo);
      // Restore original subtitle style cleanly.
      { VideoLegendaEstilo st = *player_leg_estilo(); st.tamanho = tamOrig; st.atrasoMs = atrOrig; assert(player_leg_estilo_definir(&st, -1)); }
      free(antes);
    }
    {
      // Nominal 32-language list (AJ_IDIOMA) opens as a blade and keeps UI language until OK.
      int langAntes = valor[AJ_IDIOMA], activeBefore = ajustes_idioma();
      focarOpcao(AJ_IDIOMA);
      assert(!ajOrdenada(AJ_IDIOMA) && !ajEmLinha(AJ_IDIOMA));
      key(SDLK_RETURN); assert(uxEditor == 1 && uxOp == AJ_IDIOMA && triEditorBlade());
      key(SDLK_DOWN); assert(uxPendente != langAntes && valor[AJ_IDIOMA] == langAntes && ajustes_idioma() == activeBefore);
      key(SDLK_ESCAPE); assert(!uxEditor && valor[AJ_IDIOMA] == langAntes && ajustes_idioma() == activeBefore);
    }
    valor[AJ_LAYOUT_AJUSTES] = layoutAntes; assert(gravar());
  }

  // Reabrir a tela preserva valores confirmados e não confirma rascunhos.
  int confirmado = valor[AJ_RELOGIO]; ajustes_encerrar(); ajustes_iniciar();
  assert(valor[AJ_RELOGIO] == confirmado);

  // Sair da tela descarta rascunho (Spotlight / troca de tela / fechamento).
  abrir(AJ_HOME_LAYOUT); original = valor[AJ_HOME_LAYOUT]; key(SDLK_DOWN);
  ajustes_encerrar(); assert(!uxEditor && valor[AJ_HOME_LAYOUT] == original);
  char path[700]; snprintf(path, sizeof path, "%s/ajustes.txt", dir); unlink(path);
  snprintf(path, sizeof path, "%s/ajustes-locais.txt", dir); unlink(path);
  rmdir(dir); SDL_Quit();
  puts("ajustes_ux_interacao: cenários OK"); return 0;
}
