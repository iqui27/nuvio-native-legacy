#define _GNU_SOURCE
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#include "../src/streams.c"

static void tecla(SDL_Keycode k) {
  SDL_Event e = {0};
  e.type = SDL_KEYDOWN;
  e.key.keysym.sym = k;
  stream_folha_evento(&e);
}

static void limparDados(const char *dir) {
  char cmd[512];
  snprintf(cmd, sizeof cmd, "rm -rf '%s'", dir);
  (void)system(cmd);
}

int main(void) {
  char dir[] = "/tmp/nv-transp-XXXXXX";
  assert(mkdtemp(dir) != NULL);
  setenv("NUVIO_DADOS", dir, 1);

  assert(SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER) == 0);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_ES);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 0);
  SDL_Window *win = SDL_CreateWindow("Transp Unit", 0, 0, 64, 64, SDL_WINDOW_OPENGL | SDL_WINDOW_HIDDEN);
  SDL_GLContext ctx = win ? SDL_GL_CreateContext(win) : NULL;
  if (!ctx) {
    if (win) SDL_DestroyWindow(win);
    SDL_GL_ResetAttributes();
    win = SDL_CreateWindow("Transp Unit", 0, 0, 64, 64, SDL_WINDOW_OPENGL | SDL_WINDOW_HIDDEN);
    ctx = win ? SDL_GL_CreateContext(win) : NULL;
  }
  if (!ctx) fprintf(stderr, "SDL_GL_CreateContext failed: %s\n", SDL_GetError());
  assert(win && ctx);
  GLuint color = 0, fbo = 0;
  glGenTextures(1, &color); glBindTexture(GL_TEXTURE_2D, color);
  glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, 1920, 1080, 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL);
  glGenFramebuffers(1, &fbo); glBindFramebuffer(GL_FRAMEBUFFER, fbo);
  glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, color, 0);
  assert(glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE);

  gfx_tamanho_alvo(1920, 1080);
  assert(gfx_iniciar());
  assert(txt_iniciar("deploy/app", 1));
  tex_iniciar(64);
  gfx_icones_dir("deploy/app/art");
  badges_carregar("deploy/app/art");
  ajustes_dir(dir);
  ajustes_iniciar();

  // 1. folhaLarg decoupled from AJ_FOLHA_CLASSICA
  AddonRemoto aio[1] = {{ .nome = "AIOStreams", .url = "https://example.invalid/stremio/manifest.json", .ativo = 1 }};
  addons_definir_lista(aio, 1);
  if (!folhaDesktop() && !folhaFone()) {
    assert(temAio());
    ajustes_shot_valor("folhaClassicaLocal", 0);
    float w0 = folhaLarg();
    ajustes_shot_valor("folhaClassicaLocal", 1);
    float w1 = folhaLarg();
    assert(w0 == w1 && w1 > 1000.0f);
    ajustes_shot_valor("folhaClassicaLocal", 0);
  }

  // 2. Personal servers exempted from soCache, folhaContagens[0] discounts dedup & filtroServidor,
  //    and fraseDicaChips not shadowed by incompatContar()/incompatRevelada.
  Stream v[5] = {0};
  // 0: AIOStreams cached MP4 4K DV (built-in / visual DV)
  snprintf(v[0].provedor, sizeof v[0].provedor, "AIOStreams");
  snprintf(v[0].addonChave, sizeof v[0].addonChave, "k_aio");
  snprintf(v[0].rotulo, sizeof v[0].rotulo, "4K DV MP4");
  snprintf(v[0].arquivo, sizeof v[0].arquivo, "Movie.2160p.DV.TrueHD.mkv");
  snprintf(v[0].url, sizeof v[0].url, "https://cdn.invalid/0.mp4");
  v[0].altura = 2160; v[0].tamanhoMB = 12000; v[0].emCache = 1; v[0].mp4 = 1; v[0].dolbyVision = 1;
  v[0].badges = badges_bit("r-4k") | badges_bit("v-dv") | badges_bit("a-truehd-dv");

  // 1: duplicate copy of 0 (same size & binge/name heuristic? force exact copia via same infoHash + fileIdx)
  v[0].infoHash[0] = 'a'; v[0].infoHash[1] = 'b'; v[0].fileIdx = 0;
  v[1] = v[0];
  snprintf(v[1].provedor, sizeof v[1].provedor, "Torrentio");
  snprintf(v[1].addonChave, sizeof v[1].addonChave, "k_tor");
  snprintf(v[1].url, sizeof v[1].url, "https://cdn.invalid/1.mp4");

  // 2: Plex personal server copy (no debrid cache)
  snprintf(v[2].provedor, sizeof v[2].provedor, "Local · Plex");
  snprintf(v[2].bingeGroup, sizeof v[2].bingeGroup, "plex|direct");
  snprintf(v[2].rotulo, sizeof v[2].rotulo, "4K HDR10");
  snprintf(v[2].url, sizeof v[2].url, "https://plex.invalid/2.mkv");
  v[2].altura = 2160; v[2].tamanhoMB = 8000;

  // 3: Jellyfin personal server copy
  snprintf(v[3].provedor, sizeof v[3].provedor, "Local · Jellyfin");
  snprintf(v[3].bingeGroup, sizeof v[3].bingeGroup, "jellyfin|direct");
  snprintf(v[3].rotulo, sizeof v[3].rotulo, "1080p");
  snprintf(v[3].url, sizeof v[3].url, "https://jf.invalid/3.mkv");
  v[3].altura = 1080; v[3].tamanhoMB = 4000;

  // 4: Incompat DV profile 5 or outside cache
  snprintf(v[4].provedor, sizeof v[4].provedor, "AIOStreams");
  snprintf(v[4].addonChave, sizeof v[4].addonChave, "k_aio");
  snprintf(v[4].rotulo, sizeof v[4].rotulo, "1080p DV P5");
  snprintf(v[4].descricao, sizeof v[4].descricao, "dvhe.05.06");
  snprintf(v[4].url, sizeof v[4].url, "https://cdn.invalid/4.mkv");
  v[4].altura = 1080; v[4].tamanhoMB = 3000; v[4].foraCache = 1; v[4].dolbyVision = 1;

  stream_definir_tela(1, 0);
  stream_definir_audio_capacidades(0, 1, 1, 1, 1);
  ajustes_shot_valor("fonteOcultarDvLocal", 1);

  stream_definir_alvo("tt99001122");
  stream_definir_lista(v, 5);
  stream_folha_abrir();
  filtro = 0;
  filtroServidor = -1;
  folhaDados();

  // v[0] & v[1] deduplicate -> 4 unique entries when v[4] is visible, 3 when v[4] incompat hidden
  montar(automaticaDaFolha());
  int visBase = nOrdem - 0; // exclude group header rows: count non-negative ordem if any, nFiltrados() == folhaContagens[0]
  assert(folhaContagens[0] == nFiltrados());
  assert(nOrdem == folhaContagens[0]); // confirmar que folhaContagens[0] bate com a deduplicacao

  // Applying filtroServidor must discount folhaContagens[0] too
  filtroServidor = 0; // "plex|"
  folhaDados(); montar(automaticaDaFolha());
  assert(folhaContagens[0] == 1 && nOrdem == 1);
  filtroServidor = -1;

  // Personal servers survive BT_CACHE ("Em cache")
  soCache = 1;
  assert(chipsOk(2) == 1 && "Plex personal server exempt from Em cache");
  assert(chipsOk(3) == 1 && "Jellyfin personal server exempt from Em cache");
  assert(chipsOk(4) == 0 && "ForaCache torrent filtered by Em cache");

  // Even when incompatContar()>0 AND incompatRevelada==1, fraseDicaChips must STILL show quick-filter pill count!
  incompatRevelada = 1;
  folhaDados();
  const char *dica = fraseDicaChips();
  assert(dica != NULL && strstr(dica, ": 1.") != NULL && "quick-filter count must not be shadowed by incompat");
  soCache = 0;
  incompatRevelada = 0;

  // 3. rotuloQualidade must omit redundant "DV", "HDR10", and "HDR10+" inline text when graphical badge is present
  {
    char rs[16], fx[16]; int hd = 0;
    int desktopText = folhaDesktop() && selospacote_ativo() < 0 && !ajustes_selos_coloridos();
    rotuloQualidade(&v[0], rs, sizeof rs, fx, sizeof fx, &hd);
    assert(!strcmp(rs, "4K"));
    assert(hd == 1);
    if (desktopText) assert(!strcmp(fx, "DV"));
    else assert(fx[0] == 0 && "redundant inline DV omitted when graphical DV badge is shown");

    Stream h10 = {0};
    h10.altura = 2160;
    h10.badges = badges_bit("r-4k") | badges_bit("v-hdr10");
    snprintf(h10.rotulo, sizeof h10.rotulo, "4K HDR10");
    snprintf(h10.arquivo, sizeof h10.arquivo, "Movie.2160p.HDR10.mkv");
    rotuloQualidade(&h10, rs, sizeof rs, fx, sizeof fx, &hd);
    assert(!strcmp(rs, "4K") && hd == 1);
    if (desktopText) assert(!strcmp(fx, "HDR10"));
    else assert(fx[0] == 0 && "redundant inline HDR10 omitted when graphical HDR10 badge is shown");

    Stream h10p = {0};
    h10p.altura = 2160;
    h10p.badges = badges_bit("r-4k") | badges_bit("v-hdr10plus");
    snprintf(h10p.rotulo, sizeof h10p.rotulo, "4K HDR10+");
    snprintf(h10p.arquivo, sizeof h10p.arquivo, "Movie.2160p.HDR10+.mkv");
    rotuloQualidade(&h10p, rs, sizeof rs, fx, sizeof fx, &hd);
    assert(!strcmp(rs, "4K") && hd == 1);
    if (desktopText) assert(!strcmp(fx, "HDR10+"));
    else assert(fx[0] == 0 && "redundant inline HDR10+ omitted when graphical HDR10+ badge is shown");
  }

  // 4. Tab UP navigation must never jump straight to BT_FECHAR
  filtro = 0; grupo = 0;
  tecla(SDLK_UP);
  assert(grupo == -1 && botaoDe(foco) != BT_FECHAR && "UP from tabs must not jump directly to BT_FECHAR");

  // 5. Focused header button expands short label when space allows
  for (int i = 0; i < nBotoes(); i++) {
    if (botaoDe(i) == BT_RECARREGAR) {
      grupo = -1; foco = i;
      medirCabecalho();
      if (!folhaFone()) assert(rotCab[foco] != NULL && "focused icon button expands short label");
    }
  }

  // 6. Persistent filter transparency + Inspector 1-click undo only clears blocking filter rule
  FonteFiltroConfig cfg = {0};
  cfg.maxGB = 10; // hides v[0] (12 GB) & v[1] (12 GB)
  assert(fontefalha_filtro_definir(&cfg));
  stream_filtro_atualizar();
  folhaDados();
  dica = fraseDicaChips();
  assert(dica != NULL && folhaFiltrosCfgOcultos > 0 && (strstr(dica, "Filtros") != NULL || strstr(dica, "Filters") != NULL));

  detalheAbrir(&lista[2]);
  assert(stream_detalhe_aberto());
  assert(detPorque[0] != 0 && detFit[0] != 0 && detOcultos[0] != 0);
  int undoIdx = -1;
  for (int k = 1; k < detNAcoes; k++)
    if (detAcoes[k].tipo == DET_ACT_FILTRO_MAXGB) { undoIdx = k; break; }
  assert(undoIdx >= 1);
  detAcaoExecutar(undoIdx);
  FonteFiltroConfig depois = {0};
  fontefalha_filtro(&depois);
  assert(depois.maxGB == 0 && "1-click undo cleared only blocking maxGB filter");

  // 7. Default Enter on detail modal still closes immediately
  detalheAbrir(&lista[2]);
  assert(detFoco == 0);
  tecla(SDLK_RETURN);
  assert(!stream_detalhe_aberto());

  // 8. Desktop Linux support + "Do add-on" mode rendering + BT_FECHAR tooltip + height wrap
#ifdef NV_DESKTOP_UI
  assert(layout_desktop_ativo());
  assert(folhaDesktop() == 1);
  assert(linhaTextoLarg() > 700.0f);
  ajustes_shot_valor("fonteTextoLocal", 1);
  stream_folha_atualizar(0.016f, 100);
  stream_folha_desenhar(100);
  assert(alturaLinha(0, automaticaDaFolha(), 1.0f) > 150.0f);
  ajustes_shot_valor("fonteTextoLocal", 0);
  stream_folha_atualizar(0.016f, 132);
  stream_folha_desenhar(132);
#endif
  // Verify folhaGeometria & fraseDicaChips reserved line height + desenhaDetalhe render
  stream_folha_atualizar(0.016f, 200);
  stream_folha_desenhar(200);
  detalheAbrir(&lista[2]);
  detAnim = 1.0f;
  stream_folha_desenhar(216);
  detAberto = 0;

  // 7b. Narrow sheet (!temAio(), 820px) with >=4 simultaneous actions wraps cleanly without negative widths or blind focus
  {
    addons_esquecer();
    if (temAio()) {
      AddonRemoto nonAio = {"Torrentio", "https://example.com/manifest.json", 1};
      assert(addons_definir_lista(&nonAio, 1));
    }
    assert(!temAio() && FOLHA_W == 820.0f);
    FonteFiltroConfig cfg4 = {0};
    cfg4.maxGB = 10;
    cfg4.cache = FONTEFILTRO_CACHE_SIM;
    assert(fontefalha_filtro_definir(&cfg4));
    soMp4 = 1;
    soCache = 1;
    stream_filtro_atualizar();
    detalheAbrir(&lista[2]);
    assert(detNAcoes >= 4 && "narrow sheet fixture must produce >=4 simultaneous actions");
    detAnim = 1.0f;
    anim = 1.0f;
    stream_folha_atualizar(0.016f, 218);
    stream_folha_desenhar(220);
    assert(detVisiveis == detNAcoes && detVisiveis >= 4);
    float sheetX = NV_TELA_W - FOLHA_W - FOLHA_MARGEM;
#ifdef NV_DESKTOP_UI
    if (folhaDesktop()) sheetX = folhaDesktopRect().x;
#endif
    float cw = FOLHA_W - 96.0f, cx = sheetX + (FOLHA_W - cw) * .5f;
    float ix = cx + 40.0f, iw = cw - 80.0f;
    int multiRow = 0;
    for (int k = 0; k < detVisiveis; k++) {
      assert(detAcaoRects[k].w > 0.0f && detAcaoRects[k].h > 0.0f);
      assert(detAcaoRects[k].x >= ix - 0.5f && detAcaoRects[k].x + detAcaoRects[k].w <= ix + iw + 0.5f);
      if (k > 0 && detAcaoRects[k].y > detAcaoRects[0].y + 1.0f) multiRow = 1;
      for (int m = k + 1; m < detVisiveis; m++) {
        int overlapX = detAcaoRects[k].x < detAcaoRects[m].x + detAcaoRects[m].w &&
                       detAcaoRects[m].x < detAcaoRects[k].x + detAcaoRects[k].w;
        int overlapY = detAcaoRects[k].y < detAcaoRects[m].y + detAcaoRects[m].h &&
                       detAcaoRects[m].y < detAcaoRects[k].y + detAcaoRects[k].h;
        assert(!(overlapX && overlapY));
      }
    }
    assert(multiRow && "narrow sheet with >=4 actions must wrap onto >=2 rows");
    tecla(SDLK_LEFT);
    assert(detFoco == detVisiveis - 1);
    tecla(SDLK_RIGHT);
    assert(detFoco == 0);
    soMp4 = 0; soCache = 0;
    detAberto = 0;
    memset(&cfg4, 0, sizeof cfg4);
    fontefalha_filtro_definir(&cfg4);
  }

  // Verify BT_FECHAR tooltip
  for (int i = 0; i < nBotoes(); i++) {
    if (botaoDe(i) == BT_FECHAR) {
      assert(rotuloBotaoCurto(BT_FECHAR) != NULL);
    }
  }

  // Cleanup temp filter
  memset(&cfg, 0, sizeof cfg);
  fontefalha_filtro_definir(&cfg);
  limparDados(dir);
  puts("fontes_transparencia_unit: ALL PASS");
  return 0;
}
