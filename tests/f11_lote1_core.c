#define _DEFAULT_SOURCE
#include "catalogo.h"
#include "player.h"
#include "ajustes.h"
#include "dados.h"
#include "central.h"
#include "plrilha.h"
#include "cenas.h"
#include "estatvivoui.h"
#include "perfis.h"
#include "ponteiro.h"
#include "gfx.h"
#include "text.h"
#include "tex_cache.h"
#include "badges.h"
#include "video.h"
#include "idioma.h"
#include <SDL2/SDL.h>
#include <SDL2/SDL_image.h>
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

static Uint32 mockNow = 100000u;
static int mockPonteiro = 0;

typedef struct {
  float x, y, w, h;
  PonteiroFn focar, ativar;
  int a, b;
} SpyAlvo;

static SpyAlvo spyAlvos[128];
static int spyN = 0;

static void spyPonteiroAlvo(float x, float y, float w, float h,
                            PonteiroFn focar, PonteiroFn ativar, int a, int b) {
  if (spyN < (int)(sizeof spyAlvos / sizeof spyAlvos[0])) {
    spyAlvos[spyN++] = (SpyAlvo){ x, y, w, h, focar, ativar, a, b };
  }
  ponteiro_alvo(x, y, w, h, focar, ativar, a, b);
}

#define SDL_GetTicks() mockNow
#define ponteiro_alvo spyPonteiroAlvo
#define ponteiro_ativo() mockPonteiro
#include "../src/player.c"
#undef SDL_GetTicks
#undef ponteiro_alvo
#undef ponteiro_ativo

static GLuint fbo = 0, fboTex = 0;
static void renderFrame(float dt);

static void stepFrames(int n, float dt) {
  Uint32 stepMs = (Uint32)lroundf(dt * 1000.0f);
  for (int i = 0; i < n; i++) {
    mockNow += stepMs;
    SDL_PumpEvents();
    txt_novo_quadro();
    tex_novo_quadro();
    tex_bombear(4);
    player_atualizar(dt, mockNow);
    central_atualizar(dt, mockNow);
  }
}

static void renderFrame(float dt) {
  stepFrames(1, dt);
  spyN = 0;
  ponteiro_quadro(1);
  glBindFramebuffer(GL_FRAMEBUFFER, fbo);
  glViewport(0, 0, NV_TELA_W, NV_TELA_H);
  glClearColor(0.05f, 0.06f, 0.08f, 1.0f);
  glClear(GL_COLOR_BUFFER_BIT);
  player_desenhar(mockNow);
  central_desenhar(mockNow);
  plrilha_desenhar(mockNow);
}

static void sendKey(SDL_Keycode sym, int repeat) {
  SDL_Event e;
  memset(&e, 0, sizeof e);
  e.type = SDL_KEYDOWN;
  e.key.keysym.sym = sym;
  e.key.repeat = (Uint8)repeat;
  if (central_aberta()) central_evento(&e);
  else player_evento(&e);
  if (!repeat) {
    SDL_Event up;
    memset(&up, 0, sizeof up);
    up.type = SDL_KEYUP;
    up.key.keysym.sym = sym;
    if (central_aberta()) central_evento(&up);
    else player_evento(&up);
  }
}

static void writeFile(const char *dir, const char *name, const char *txt) {
  char p[1024];
  FILE *f;
  snprintf(p, sizeof p, "%s/%s", dir, name);
  f = fopen(p, "w");
  assert(f != NULL);
  fputs(txt, f);
  fclose(f);
}

static void setupSeries(CatItem *out, int isSeries) {
  memset(out, 0, sizeof *out);
  snprintf(out->imdb, sizeof out->imdb, "tt11280740");
  snprintf(out->tipo, sizeof out->tipo, "%s", isSeries ? "series" : "movie");
  snprintf(out->titulo, sizeof out->titulo, "%s", isSeries ? "Ruptura" : "Project Hail Mary");
  snprintf(out->meta, sizeof out->meta, "2022 · Drama · Ficção · 16");
  if (isSeries) {
    out->temporada = 1;
    out->episodio = 4;
    snprintf(out->nomeEpisodio, sizeof out->nomeEpisodio, "O Você Que Você É");
  }
  cat_definir(out, 1);
  player_abrir(0, NULL);
  if (isSeries) {
    player_definir_episodio(1, 4);
    player_shot_ep(1, 4, "O Você Que Você É", out->meta);
  } else {
    epT = epE = -1;
    linhaEp[0] = 0;
  }
  player_erro_fonte();
  player_limpar_erro_fonte();
  {
    VideoSimulacao v;
    memset(&v, 0, sizeof v);
    v.largura = 3840;
    v.altura = 1606;
    v.dv = 1;
    v.atmos = 1;
    v.pronto = 1;
    v.duracao = 3430.0;
    v.pos = 1122.0;
    video_simular(&v);
  }
  player_shot_video(1);
  renderFrame(1.0f / 60.0f);
  renderFrame(1.0f / 60.0f);
}

static int findSpyBtn(int id, SpyAlvo *out) {
  for (int i = 0; i < spyN; i++) {
    if (spyAlvos[i].focar == ponteiroBotao && spyAlvos[i].a == id) {
      if (out) *out = spyAlvos[i];
      return 1;
    }
  }
  return 0;
}

static int findSpyBar(SpyAlvo *out) {
  for (int i = 0; i < spyN; i++) {
    if (spyAlvos[i].focar == ponteiroBarra) {
      if (out) *out = spyAlvos[i];
      return 1;
    }
  }
  return 0;
}

int main(void) {
  const char *dados = getenv("NUVIO_DADOS");
  assert(dados && dados[0]);

  writeFile(dados, "ajustes.txt",
            "idioma 0\n"
            "animacoes 0\n"
            "vidroLocal 1\n"
            "vidroContornoLocal 0\n"
            "relogioTelaLocal 0\n"
            "escalaTextoLocal 2\n"
            "relogioPosLocal 0\n"
            "classifPlayerLocal 1\n"
            "marcarCenaLocal 0\n"
            "oQuePerdiLocal 0\n"
            "chaptersKindsLocal 7\n");
  writeFile(dados, "gemini.txt", "AIzaSyTestKeyForLote1CoreVerification\n");
  writeFile(dados, "perfis.txt", "1\t0\t1\t0\t#2E7CF6\tAna\t\t\t0\n");
  writeFile(dados, "perfil.txt", "1\n");
  dados_iniciar("deploy/app/art");

  SDL_SetHint("SDL_MAC_BACKGROUND_APP", "1");
  assert(SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER) == 0);
  IMG_Init(IMG_INIT_PNG | IMG_INIT_JPG);
#ifdef NV_LINUX_DESKTOP
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_ES);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 0);
#else
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 1);
#endif
  SDL_Window *w = SDL_CreateWindow("f11-lote1-core", 0, 0, 64, 64,
                                   SDL_WINDOW_OPENGL | SDL_WINDOW_HIDDEN);
  assert(w != NULL);
  SDL_GLContext gl = SDL_GL_CreateContext(w);
  assert(gl != NULL);
  SDL_GL_SetSwapInterval(0);

  glGenTextures(1, &fboTex);
  glBindTexture(GL_TEXTURE_2D, fboTex);
  glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, NV_TELA_W, NV_TELA_H, 0,
               GL_RGBA, GL_UNSIGNED_BYTE, NULL);
  glGenFramebuffers(1, &fbo);
  glBindFramebuffer(GL_FRAMEBUFFER, fbo);
  glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0,
                         GL_TEXTURE_2D, fboTex, 0);
  assert(glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE);
  glViewport(0, 0, NV_TELA_W, NV_TELA_H);
  gfx_tamanho_alvo(NV_TELA_W, NV_TELA_H);
  assert(gfx_iniciar());
  assert(txt_iniciar("deploy/app", 1));
  tex_iniciar(32);
  gfx_icones_dir("deploy/app/art");
  badges_carregar("deploy/app/art");

  ajustes_dir(dados);
  ajustes_iniciar();
  ajustes_shot_valor("escalaTextoLocal", 2);
  ajustes_shot_valor("chaptersKindsLocal", 7);
  gfx_escala_txt_definir(1.0f);
  gfx_escala_ui_definir(1.0f);
  ajustes_definir_vidro(1);
  perfis_carregar_ativo();
  assert(perfis_item_ativo() != NULL);
  assert(strcmp(perfis_item_ativo()->nome, "Ana") == 0);
  assert(ajustes_perdi() == 1);
  assert(ajustes_marcar_cena() == 1);

  {
    struct tm lt;
    time_t t = time(NULL);
    localtime_r(&t, &lt);
    lt.tm_hour = 21;
    lt.tm_min = 20;
    lt.tm_sec = 0;
    plrilha_shot_hora(mktime(&lt));
  }

  CatItem itemSer;
  setupSeries(&itemSer, 1);

  // 1. D21 P0 capsule geometry (x1699..1872, y31, h64)
  player_shot_esconder();
  for (int i = 0; i < 45; i++) renderFrame(1.0f / 60.0f);
  GfxRect rP0 = {0};
  assert(plrilha_rect(&rP0) == 1);
  fprintf(stderr, "[core] P0 rect: x=%.1f y=%.1f w=%.1f h=%.1f\n", rP0.x, rP0.y, rP0.w, rP0.h);
  assert(fabsf(rP0.x - 1699.0f) <= 2.0f);
  assert(fabsf(rP0.y - 31.0f) <= 1.0f);
  assert(fabsf(rP0.h - 64.0f) <= 1.0f);
  assert(fabsf((rP0.x + rP0.w) - 1872.0f) <= 2.0f);

  // 2. P1 Island expansion ("Termina as") + P6d technical toast
  player_shot_estado(mockNow, 1122.0f, 3430.0f, 1, PLR_PLAY, 0, 0);
  for (int i = 0; i < 45; i++) renderFrame(1.0f / 60.0f);
  GfxRect rP1 = {0};
  int temFim = 0;
  float txtX = 0.0f, fimX = 0.0f;
  assert(plrilha_rect(&rP1) == 1);
  plrilha_shot_linha(&txtX, &fimX, &temFim);
  assert(temFim == 1);
  assert(rP1.w > 220.0f);
  assert(fabsf((rP1.x + rP1.w) - 1872.0f) <= 2.0f);

  player_shot_toast(mockNow, "Dolby Vision sem compatibilidade nesta TV.", "aj_sparkles", 1, 0);
  for (int i = 0; i < 45; i++) renderFrame(1.0f / 60.0f);
  GfxRect rP6d = {0};
  assert(plrilha_rect(&rP6d) == 1);
  assert(rP6d.w > 340.0f);
  assert(fabsf((rP6d.x + rP6d.w) - 1872.0f) <= 2.0f);
  assert(strcmp(player_shot_toast_texto(mockNow), "Dolby Vision sem compatibilidade nesta TV.") == 0);
  toastAte = 0; toastTexto[0] = 0;
  player_shot_esconder();
  for (int i = 0; i < 40; i++) renderFrame(1.0f / 60.0f);

  // 3. 6-action transport row, #13 parts preservation, 48px pills, and bar y=900 zero-jump
  {
    PlrAcao ac[PLR_NBTNS];
    int n = transporteAcoes(ac);
    assert(n == 6);
    assert(ac[0].id == PLR_PLAY && ac[1].id == PLR_PROXIMO && ac[2].id == PLR_CC &&
           ac[3].id == PLR_FONTES && ac[4].id == PLR_EPISODIOS && ac[5].id == PLR_OPTIONS);
    assert(strcmp(rotuloBotao(PLR_CC), "Legendas e áudio") == 0);

    ParteArq arqs[3];
    PartesLista pl;
    char alvo[64];
    memset(arqs, 0, sizeof arqs);
    memset(&pl, 0, sizeof pl);
    for (int pi = 0; pi < 3; pi++) {
      arqs[pi].id = pi + 1;
      arqs[pi].tipo = PARTE_EP;
      snprintf(arqs[pi].nome, sizeof arqs[pi].nome, "Part %d.mkv", pi + 1);
    }
    pl.estado = PARTES_PRONTO;
    pl.n = 3;
    pl.arq = arqs;
    pl.atual = 1;
    alvoStream(alvo, sizeof alvo);
    partes_sessao_iniciar(alvo, &pl, 1);
    int nPartes = transporteAcoes(ac);
    assert(nPartes == 8);
    assert(ac[2].id == PLR_PARTE_ANT && ac[3].id == PLR_PARTE_PROX);
    partes_sessao_parar("test");
  }

  mockPonteiro = 1;
  player_shot_estado(mockNow, 1122.0f, 3430.0f, 1, PLR_PLAY, 0, 0);
  renderFrame(1.0f / 60.0f);
  {
    SpyAlvo playBtn = {0}, ccBtn = {0}, optBtn = {0}, barOsd = {0};
    assert(findSpyBtn(PLR_PLAY, &playBtn));
    assert(findSpyBtn(PLR_CC, &ccBtn));
    assert(findSpyBtn(PLR_OPTIONS, &optBtn));
    assert(findSpyBar(&barOsd));
    assert(fabsf(playBtn.h - 48.0f) < 0.5f);
    assert(playBtn.w > 70.0f);
    assert(fabsf(ccBtn.w - 48.0f) < 0.5f && fabsf(ccBtn.h - 48.0f) < 0.5f);
    assert(fabsf(optBtn.w - 48.0f) < 0.5f && fabsf(optBtn.h - 48.0f) < 0.5f);
    float barOsdY = barOsd.y + (barOsd.h - 6.0f) * 0.5f;
    assert(fabsf(barOsdY - 900.0f) < 0.5f);

    // Switch to M2 solo-bar and confirm zero vertical jump at y=900
    player_shot_estado(mockNow, 1122.0f, 3430.0f, 1, PLR_PLAY, 1, 1);
    for (int i = 0; i < 30; i++) renderFrame(1.0f / 60.0f);
    SpyAlvo barSolo = {0};
    assert(findSpyBar(&barSolo));
    float barSoloY = barSolo.y + (barSolo.h - 6.0f) * 0.5f;
    assert(fabsf(barSoloY - barOsdY) < 0.1f);
  }
  mockPonteiro = 0;

  // 4. Folha Opcoes: open, suppress Island, UP/DOWN, repeat guard, gating, actions, Central round-trip, Back
  player_shot_estado(mockNow, 1122.0f, 3430.0f, 1, PLR_OPTIONS, 0, 0);
  for (int i = 0; i < 15; i++) renderFrame(1.0f / 60.0f);
  sendKey(SDLK_RETURN, 0);
  assert(opcoesAberta());
  assert(fabsf(opcoes.p5.destino.w - 640.0f) < 0.5f);
  assert(fabsf(opcoes.p5.destino.x - 1232.0f) < 0.5f);
  assert(fabsf(opcoes.p5.destino.y - 31.0f) < 0.5f);
  for (int i = 0; i < 30; i++) renderFrame(1.0f / 60.0f);
  assert(opcoes.p5.estado == M21_ABERTO);
  assert(opcoes.ultimoN == 9);
  {
    GfxRect rSup = {0};
    assert(plrilha_rect(&rSup) == 0);
  }

  // Repeat guard on Enter + non-repeat activation on OP_PROPORCAO
  {
    int aspAntes = aspecto;
    sendKey(SDLK_RETURN, 1);
    assert(aspecto == aspAntes);
    sendKey(SDLK_RETURN, 0);
    assert(aspecto != aspAntes);
  }

  // OP_COMECAR restarts position cleanly via ativarAcaoInterna (removed from 6-btn row)
  sendKey(SDLK_DOWN, 0);
  assert(opcoes.ultimoItens[opcoes.foco] == OP_COMECAR);
  sendKey(SDLK_RETURN, 0);
  assert(posSeg == 0.0f);
  for (int i = 0; i < 30; i++) renderFrame(1.0f / 60.0f);
  assert(!opcoesAberta());

  // Reopen Opcoes, toggle OP_ESTAT, open Central via OP_MAIS, test "< Opcoes" + opcoesvoltar
  player_shot_estado(mockNow, 1122.0f, 3430.0f, 1, PLR_OPTIONS, 0, 0);
  for (int i = 0; i < 10; i++) renderFrame(1.0f / 60.0f);
  sendKey(SDLK_RETURN, 0);
  for (int i = 0; i < 30; i++) renderFrame(1.0f / 60.0f);
  int estAntes = estatvivo_aberto();
  while (opcoes.ultimoItens[opcoes.foco] != OP_ESTAT) sendKey(SDLK_DOWN, 0);
  sendKey(SDLK_RETURN, 0);
  assert(estatvivo_aberto() != estAntes);
  if (estatvivo_aberto()) estatvivo_fechar();

  while (opcoes.ultimoItens[opcoes.foco] != OP_MAIS) sendKey(SDLK_DOWN, 0);
  sendKey(SDLK_RETURN, 0);
  assert(!opcoesAberta());
  assert(central_aberta());
  assert(central_veio_de_opcoes() == 1);
  renderFrame(1.0f / 60.0f);
  sendKey(SDLK_ESCAPE, 0);
  assert(!central_aberta());
  renderFrame(1.0f / 60.0f);
  assert(opcoesAberta());
  assert(opcoes.ultimoItens[opcoes.foco] == OP_MAIS);
  assert(opcoes.voltarAtivo == 1);
  for (int i = 0; i < 20; i++) renderFrame(1.0f / 60.0f);
  assert(opcoes.voltarAtivo == 0);
  sendKey(SDLK_ESCAPE, 0);
  for (int i = 0; i < 30; i++) renderFrame(1.0f / 60.0f);
  assert(!opcoesAberta());
  assert(aberto && !saindo);

  // Movie hides OP_NESTE (8 items)
  setupSeries(&itemSer, 0);
  {
    int mvItens[OP_N];
    int mvN = opcoesItensVisiveis(mvItens);
    assert(mvN == 8);
    for (int i = 0; i < mvN; i++) assert(mvItens[i] != OP_NESTE);
  }
  setupSeries(&itemSer, 1);

  // 5. Active scrub + Back cancels scrub (cancelarSalto)
  player_shot_estado(mockNow, 1122.0f, 3430.0f, 1, PLR_PLAY, 1, 0);
  for (int i = 0; i < 10; i++) renderFrame(1.0f / 60.0f);
  assert(barraFoco == 1);
  sendKey(SDLK_RIGHT, 0);
  assert(scrubbing == 1);
  assert(posSeg > 1122.0f);
  sendKey(SDLK_ESCAPE, 0);
  assert(scrubbing == 0);
  assert(fabsf(posSeg - 1122.0f) < 1.0f);
  assert(aberto && !saindo);

  // 6. Chapters row dual time + 150ms focus hold
  {
    MkvCap caps[5] = {
      { 0.0,   "Cold Open" },
      { 310.0, "Despertar" },
      { 754.0, "Relatório Matinal" },
      { 1420.0,"Bem-estar" },
      { 2180.0,"Contingência" },
    };
    player_shot_capitulos(mockNow, caps, 5, 1, 2);
    assert(capFoco == 1 && capSel == 2);
    renderFrame(1.0f / 60.0f);
    assert(fabsf(posSeg - 1122.0f) < 1.0f);
    capUltSel = 2;
    capHeldCap = -1;
    sendKey(SDLK_RIGHT, 0);
    assert(capSel == 3);
    renderFrame(1.0f / 60.0f);
    assert(capUltSel == 3);
    assert(capFocoDesde == mockNow);
    renderFrame(0.05f);
    assert(mockNow - capFocoDesde < 150u);
    renderFrame(0.12f);
    assert(mockNow - capFocoDesde >= 150u);
    player_shot_capitulos(mockNow, caps, 5, 0, 2);
  }

  // 7. Timed motion contracts (M1/M2/M3/M4 normal + reduced 120ms linear fade)
  {
    float aVal = 0.0f, cVal = 0.0f, sVal = 0.0f, capVal = 0.0f, opP = 0.0f, opV = 0.0f;
    int opEst = 0;

    // Normal M1 220/180 (expo-out reaches ~0.82 at 55ms, ~0.97 at 110ms, 1.0 at >=220ms)
    player_shot_esconder();
    for (int i = 0; i < 20; i++) renderFrame(1.0f / 60.0f);
    visivel = 1; ultimoInput = mockNow;
    stepFrames(1, 0.055f);
    player_shot_motion_ler(&aVal, &cVal, &sVal, &capVal, &opEst, &opP, &opV);
    assert(aVal > 0.70f && aVal < 0.90f);
    stepFrames(1, 0.055f);
    player_shot_motion_ler(&aVal, &cVal, &sVal, &capVal, &opEst, &opP, &opV);
    assert(aVal > 0.92f && aVal < 0.995f);
    stepFrames(3, 0.05f);
    player_shot_motion_ler(&aVal, &cVal, &sVal, &capVal, &opEst, &opP, &opV);
    assert(aVal >= 0.999f);

    visivel = 0;
    stepFrames(2, 0.045f);
    player_shot_motion_ler(&aVal, &cVal, &sVal, &capVal, &opEst, &opP, &opV);
    assert(aVal > 0.15f && aVal < 0.40f);
    stepFrames(3, 0.045f);
    player_shot_motion_ler(&aVal, &cVal, &sVal, &capVal, &opEst, &opP, &opV);
    assert(aVal <= 0.001f);

    // Normal M4 320/180
    capFoco = 1; visivel = 1; ultimoInput = mockNow; anim = 1.0f; osdCurva = (PlrCurvaAnim){1, 1, 1};
    renderFrame(0.08f);
    player_shot_motion_ler(&aVal, &cVal, &sVal, &capVal, &opEst, &opP, &opV);
    assert(capVal > 0.70f && capVal < 0.90f);
    renderFrame(0.08f);
    renderFrame(0.08f);
    renderFrame(0.09f);
    player_shot_motion_ler(&aVal, &cVal, &sVal, &capVal, &opEst, &opP, &opV);
    assert(capVal >= 0.999f);
    capFoco = 0;
    renderFrame(0.08f);
    renderFrame(0.08f);
    renderFrame(0.08f);

    // Reduced motion: 120ms linear fade, no hard cut, voltarReduzida == 1
    assert(ajustes_shot_valor("animacoes", 1));
    assert(playerAnimReduzida() == 1);
    player_shot_esconder();
    for (int i = 0; i < 15; i++) renderFrame(1.0f / 60.0f);
    visivel = 1; ultimoInput = mockNow;
    stepFrames(2, 0.03f);
    player_shot_motion_ler(&aVal, &cVal, &sVal, &capVal, &opEst, &opP, &opV);
    assert(fabsf(aVal - 0.50f) < 0.12f);
    stepFrames(2, 0.04f);
    player_shot_motion_ler(&aVal, &cVal, &sVal, &capVal, &opEst, &opP, &opV);
    assert(aVal >= 0.99f);

    opcoesReabrirDeCentral();
    assert(opcoes.voltarReduzida == 1);
    opcoesFecharAgora();
    assert(ajustes_shot_valor("animacoes", 0));
  }

  // 8. #56 keyboard shortcuts (Space play/pause, 0 aspect, m mark scene)
  {
    int prevToc = tocando;
    sendKey(SDLK_SPACE, 0);
    assert(tocando != prevToc);
    int prevAsp = aspecto;
    sendKey(SDLK_0, 0);
    assert(aspecto != prevAsp);
    pedMarcarCena = 0;
    sendKey(SDLK_m, 0);
    assert(pedMarcarCena == 1);
  }

  player_shot_video(0);
  glBindFramebuffer(GL_FRAMEBUFFER, 0);
  glDeleteFramebuffers(1, &fbo);
  glDeleteTextures(1, &fboTex);
  SDL_GL_DeleteContext(gl);
  SDL_DestroyWindow(w);
  SDL_Quit();

  puts("f11_lote1_core: PASS");
  return 0;
}
