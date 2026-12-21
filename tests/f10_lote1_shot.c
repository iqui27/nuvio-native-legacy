// Headless 1920x1080 captures for all 35 Fluxo 10 Lote 1 specs (CAPTURE-MAP.lote-1.json).
#define _GNU_SOURCE
#define NV_REC_URL "http://fixture.invalid"
#include "../src/juntos.c"
#include "ajustes.h"
#include "anim.h"
#include "badges.h"
#include "catalogo.h"
#include "central.h"
#include "dados.h"
#include "fonteantecipa.h"
#include "gfx.h"
#include "gl_compat.h"
#include "idioma.h"
#include "ilha.h"
#include "juntosui.h"
#include "juntosui_priv.h"
#include "layout.h"
#include "ondever.h"
#include "plrilha.h"
#include "salvospainel.h"
#include "streams.h"
#include "tex_cache.h"
#include "text.h"
#include "video.h"
#include <SDL2/SDL.h>
#include <SDL2/SDL_image.h>
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static SDL_Window *win;
static SDL_GLContext gl;
static GLuint fbo, fboTex, bgTex, f02VidTex, f02SolTex;
static char outDir[512], assetDir[512], fundosDir[512];
static Uint32 fakeTick = 10000;

static GLuint loadPngTex(const char *path) {
  SDL_Surface *s = IMG_Load(path);
  SDL_Surface *t;
  GLuint tex = 0;
  if (!s) {
    fprintf(stderr, "WARN: could not load texture: %s (%s)\n", path, IMG_GetError());
    return 0;
  }
  t = SDL_ConvertSurfaceFormat(s, SDL_PIXELFORMAT_ABGR8888, 0);
  SDL_FreeSurface(s);
  if (!t) return 0;
  glGenTextures(1, &tex);
  glBindTexture(GL_TEXTURE_2D, tex);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
  glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
  if (t->pitch == t->w * 4) {
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, t->w, t->h, 0, GL_RGBA, GL_UNSIGNED_BYTE, t->pixels);
  } else {
    size_t row = (size_t)t->w * 4;
    unsigned char *packed = malloc(row * (size_t)t->h);
    if (packed) {
      for (int y = 0; y < t->h; y++)
        memcpy(packed + (size_t)y * row, (const unsigned char *)t->pixels + (size_t)y * (size_t)t->pitch, row);
      glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, t->w, t->h, 0, GL_RGBA, GL_UNSIGNED_BYTE, packed);
      free(packed);
    }
  }
  SDL_FreeSurface(t);
  gfx_tex_esquecer(0);
  return tex;
}

static void renderFramesEx(int n, GLuint overrideBg, int showSheet) {
  for (int i = 0; i < n; i++) {
    fakeTick += 16;
    txt_novo_quadro();
    tex_novo_quadro();
    tex_bombear(6);
    gfx_novo_quadro();
    glBindFramebuffer(GL_FRAMEBUFFER, fbo);
    glViewport(0, 0, 1920, 1080);
    glClearColor(0.05f, 0.055f, 0.07f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);
    if (overrideBg) gfx_rect((GfxRect){ 0, 0, 1920, 1080 }, overrideBg, GFX_SNAP, 0, 0, 0, 0, 1, 1, 1, 1);
    else if (bgTex) gfx_rect((GfxRect){ 0, 0, 1920, 1080 }, bgTex, GFX_SNAP, 0, 0, 0, 0, 1, 1, 1, 1);
    anim_politica_reduzida = ajustes_animacoes_reduzidas_usuario();
    ilha_relogio_visivel(1);
    ilha_ancorar((1920 - 64) / gfx_escala_ui(), 36 / gfx_escala_ui(), 1);
    juntosui_atualizar(fakeTick);
    if (showSheet) stream_folha_atualizar(0.016f, fakeTick);
    juntosui_desenhar(fakeTick);
    if (showSheet) stream_folha_desenhar(fakeTick);
    glFinish();
  }
}

static void captura(const char *fileName) {
  unsigned char *pix = malloc(1920 * 1080 * 4);
  SDL_Surface *s;
  char path[768];
  int nonFlat = 0;
  assert(pix);
  glBindFramebuffer(GL_FRAMEBUFFER, fbo);
  glReadPixels(0, 0, 1920, 1080, GL_RGBA, GL_UNSIGNED_BYTE, pix);
  for (int y = 0; y < 1920 * 1080 && !nonFlat; y += 997)
    if (memcmp(pix + (size_t)y * 4, pix, 3)) nonFlat = 1;
  assert(nonFlat);
  s = SDL_CreateRGBSurfaceWithFormat(0, 1920, 1080, 32, SDL_PIXELFORMAT_RGBA32);
  assert(s);
  for (int y = 0; y < 1080; y++)
    memcpy((char *)s->pixels + y * s->pitch, pix + (1079 - y) * 1920 * 4, 1920 * 4);
  snprintf(path, sizeof path, "%s/%s", outDir, fileName);
  assert(IMG_SavePNG(s, path) == 0);
  SDL_FreeSurface(s);
  free(pix);
  printf("shot: %s\n", path);
}

static void keyPress(SDL_Keycode k) {
  SDL_Event e = {0};
  e.type = SDL_KEYDOWN;
  e.key.keysym.sym = k;
  juntosui_evento_sdl(&e);
  e.type = SDL_KEYUP;
  juntosui_evento_sdl(&e);
}

static void setupBaseRoom(const char *heroPath, const char *logoPath, const char *posterPath) {
  const char *friends[] = { "Rafa", "Bia", "Caio" };
  juntosui_shot_reset();
  juntosui_shot_hora("21:20");
  juntosui_shot_perfil("A");
  juntosui_shot_meta(logoPath, "Série · Temporada 2 · Episódio 4 · 52 min");
  juntosui_shot_arte(heroPath);
  juntosui_shot_arte_fundo(0);
  lobbyCaiu = reconectouAviso = 0;
  juntosui_shot_t38(0);
  juntosui_shot_t39(0, 0.0f);
  juntosui_shot_contagem(0);
  juntosui_shot_cinema_frame(NULL);
  juntosui_shot_qr_estado(0, "Ana");

  CatItem ci = {0};
  snprintf(ci.imdb, sizeof ci.imdb, "tt11280740");
  snprintf(ci.titulo, sizeof ci.titulo, "Ruptura");
  snprintf(ci.tipo, sizeof ci.tipo, "series");
  snprintf(ci.poster, sizeof ci.poster, "%s", posterPath);
  snprintf(ci.logo, sizeof ci.logo, "%s", logoPath);
  snprintf(ci.backdrop, sizeof ci.backdrop, "%s", heroPath);
  cat_definir(&ci, 1);

  juntosui_shot_folha(0, friends, 3);

  memset(&motor, 0, sizeof motor);
  JsPlayer jp = {0};
  jsm_iniciar(&motor, "nuvio:eu", "lg", "2.1", 'A', &jp, NULL, NULL);
  temMotor = 1;
  fase = JF_DENTRO;
  snprintf(salaId, sizeof salaId, "room-severance");
  snprintf(codigo, sizeof codigo, "K7M2QX");
  snprintf(tituloSala, sizeof tituloSala, "Severance");
  snprintf(webBase, sizeof webBase, "https://nuvio.app/j/");
  snprintf(urlCelular, sizeof urlCelular, "https://nuvio.app/j/K7M2QX");
  // O relógio da captura avança por quadro, independentemente do custo do render.
  urlCelularEm = fakeTick;

  motor.temSala = 1;
  motor.conectado = 1;
  snprintf(motor.eu, sizeof motor.eu, "nuvio:eu");
  snprintf(motor.sala.ep, sizeof motor.sala.ep, "tt11280740:2:4");
  snprintf(motor.sala.titulo, sizeof motor.sala.titulo, "Ruptura");
  snprintf(motor.sala.poster, sizeof motor.sala.poster, "%s", posterPath);
  snprintf(motor.sala.codigo, sizeof motor.sala.codigo, "K7M2QX");
  motor.sala.espera = 20;
  motor.sala.controleAnf = 1;
  motor.sala.rel.estado = JSE_LOBBY;
  motor.sala.autoMs = jsr_servidor(&motor.rel, (double)nv_ticks64()) + 12000.0;
  motor.sala.n = 2;

  snprintf(motor.sala.m[0].id, sizeof motor.sala.m[0].id, "nuvio:eu");
  snprintf(motor.sala.m[0].nome, sizeof motor.sala.m[0].nome, "Andre");
  snprintf(motor.sala.m[0].st, sizeof motor.sala.m[0].st, "pronto");
  snprintf(motor.sala.m[0].fonte, sizeof motor.sala.m[0].fonte, "mesma");
  snprintf(motor.sala.m[0].plat, sizeof motor.sala.m[0].plat, "lg");
  motor.sala.m[0].altura = 1080;
  motor.sala.m[0].anf = 1;
  motor.sala.m[0].on = 1;

  snprintf(motor.sala.m[1].id, sizeof motor.sala.m[1].id, "nuvio:0");
  snprintf(motor.sala.m[1].nome, sizeof motor.sala.m[1].nome, "Rafa");
  snprintf(motor.sala.m[1].st, sizeof motor.sala.m[1].st, "carregando");
  snprintf(motor.sala.m[1].plat, sizeof motor.sala.m[1].plat, "celular");
  motor.sala.m[1].pct = 62;
  motor.sala.m[1].on = 1;

  juntosui_sala_abriu();
  juntosui_shot_camada(3 /* CAMADA_SALA */, 1 /* Convidar */);
  renderFramesEx(25, 0, 0);
}

static void refreshAuto12s(void) {
  motor.sala.autoMs = jsr_servidor(&motor.rel, (double)nv_ticks64()) + 11900.0;
}

static void seedStreamsForL13(void) {
  static Stream s[11];
  OndeVer ov[2];
  memset(s, 0, sizeof s);
  memset(ov, 0, sizeof ov);
  snprintf(ov[0].nome, sizeof ov[0].nome, "Apple TV+");
  snprintf(ov[1].nome, sizeof ov[1].nome, "Prime Video");
  ondever_shot("tt11280740", ov, 2);

  // 0..1: hidden Dolby Vision Profile 5 streams (incompatContar() == 2 -> "2 ocultas para esta TV")
  snprintf(s[0].rotulo, sizeof s[0].rotulo, "Severance.S02E04.2160p.dvhe.05.mkv");
  snprintf(s[0].arquivo, sizeof s[0].arquivo, "Severance.S02E04.2160p.dvhe.05.mkv");
  snprintf(s[0].provedor, sizeof s[0].provedor, "Torrentio");
  snprintf(s[0].addonChave, sizeof s[0].addonChave, "torrentio");
  snprintf(s[0].url, sizeof s[0].url, "http://fixture.invalid/dv5a.mkv");
  s[0].altura = 2160; s[0].dolbyVision = 1; s[0].tamanhoMB = 4800;

  snprintf(s[1].rotulo, sizeof s[1].rotulo, "Severance.S02E04.1080p.dvhe.05.mkv");
  snprintf(s[1].arquivo, sizeof s[1].arquivo, "Severance.S02E04.1080p.dvhe.05.mkv");
  snprintf(s[1].provedor, sizeof s[1].provedor, "Comet");
  snprintf(s[1].addonChave, sizeof s[1].addonChave, "comet");
  snprintf(s[1].url, sizeof s[1].url, "http://fixture.invalid/dv5b.mkv");
  s[1].altura = 1080; s[1].dolbyVision = 1; s[1].tamanhoMB = 2100;

  // 2: 1080p SDR Remux row (row 0 winner & "Melhor para esta TV", MKV container)
  snprintf(s[2].rotulo, sizeof s[2].rotulo, "Ruptura · S2:E4");
  snprintf(s[2].arquivo, sizeof s[2].arquivo, "Severance.S02E04.1080p.Remux.mkv");
  snprintf(s[2].descricao, sizeof s[2].descricao, "1080p SDR REMUX DTS DD 5.1 PT EN");
  snprintf(s[2].provedor, sizeof s[2].provedor, "Torrentio");
  snprintf(s[2].addonChave, sizeof s[2].addonChave, "torrentio");
  snprintf(s[2].url, sizeof s[2].url, "http://fixture.invalid/1080remux.mkv");
  s[2].altura = 1080; s[2].tamanhoMB = 1843; s[2].mp4 = 0; s[2].conferencia = FA_OK;
  s[2].badges = badges_detectar("remux dts dd 5.1");
  snprintf(s[2].audioIdiomas, sizeof s[2].audioIdiomas, "pt,en");

  // 3..5: More 1080p SDR rows across Comet, Torrentio, Debrid (4 total in 1080p SDR)
  snprintf(s[3].rotulo, sizeof s[3].rotulo, "Ruptura · S2:E4");
  snprintf(s[3].arquivo, sizeof s[3].arquivo, "Severance.S02E04.1080p.WEB-DL.mkv");
  snprintf(s[3].provedor, sizeof s[3].provedor, "Comet");
  snprintf(s[3].addonChave, sizeof s[3].addonChave, "comet");
  snprintf(s[3].url, sizeof s[3].url, "http://fixture.invalid/1080web.mkv");
  s[3].altura = 1080; s[3].tamanhoMB = 2457; s[3].conferencia = FA_OK;
  s[3].badges = badges_detectar("web-dl dd 5.1");

  snprintf(s[4].rotulo, sizeof s[4].rotulo, "Ruptura · S2:E4");
  snprintf(s[4].arquivo, sizeof s[4].arquivo, "Severance.S02E04.1080p.x265.mkv");
  snprintf(s[4].provedor, sizeof s[4].provedor, "Torrentio");
  snprintf(s[4].addonChave, sizeof s[4].addonChave, "torrentio");
  snprintf(s[4].url, sizeof s[4].url, "http://fixture.invalid/1080x265.mkv");
  s[4].altura = 1080; s[4].tamanhoMB = 1126; s[4].conferencia = FA_OK;
  s[4].badges = badges_detectar("hevc dd");

  snprintf(s[5].rotulo, sizeof s[5].rotulo, "Ruptura · S2:E4");
  snprintf(s[5].arquivo, sizeof s[5].arquivo, "Severance.S02E04.1080p.WEB-DL.mkv");
  snprintf(s[5].provedor, sizeof s[5].provedor, "Debrid");
  snprintf(s[5].addonChave, sizeof s[5].addonChave, "debrid");
  snprintf(s[5].url, sizeof s[5].url, "http://fixture.invalid/1080deb.mkv");
  s[5].altura = 1080; s[5].tamanhoMB = 1945; s[5].conferencia = FA_OK;
  s[5].badges = badges_detectar("web-dl dd 5.1");

  // 6..10: 720p SDR rows below fold (giving Todos 9 · Torrentio 5 · Comet 3 · Debrid 1)
  snprintf(s[6].rotulo, sizeof s[6].rotulo, "Ruptura · S2:E4");
  snprintf(s[6].arquivo, sizeof s[6].arquivo, "Severance.S02E04.720p.WEB-DL.mkv");
  snprintf(s[6].provedor, sizeof s[6].provedor, "Torrentio");
  snprintf(s[6].addonChave, sizeof s[6].addonChave, "torrentio");
  snprintf(s[6].url, sizeof s[6].url, "http://fixture.invalid/720a.mkv");
  s[6].altura = 720; s[6].tamanhoMB = 850; s[6].conferencia = FA_OK;

  snprintf(s[7].rotulo, sizeof s[7].rotulo, "Ruptura · S2:E4");
  snprintf(s[7].arquivo, sizeof s[7].arquivo, "Severance.S02E04.720p.BluRay.mkv");
  snprintf(s[7].provedor, sizeof s[7].provedor, "Comet");
  snprintf(s[7].addonChave, sizeof s[7].addonChave, "comet");
  snprintf(s[7].url, sizeof s[7].url, "http://fixture.invalid/720b.mkv");
  s[7].altura = 720; s[7].tamanhoMB = 920; s[7].conferencia = FA_OK;

  snprintf(s[8].rotulo, sizeof s[8].rotulo, "Ruptura · S2:E4");
  snprintf(s[8].arquivo, sizeof s[8].arquivo, "Severance.S02E04.720p.x265.mkv");
  snprintf(s[8].provedor, sizeof s[8].provedor, "Torrentio");
  snprintf(s[8].addonChave, sizeof s[8].addonChave, "torrentio");
  snprintf(s[8].url, sizeof s[8].url, "http://fixture.invalid/720c.mkv");
  s[8].altura = 720; s[8].tamanhoMB = 640; s[8].conferencia = FA_OK;

  snprintf(s[9].rotulo, sizeof s[9].rotulo, "Ruptura · S2:E4");
  snprintf(s[9].arquivo, sizeof s[9].arquivo, "Severance.S02E04.720p.WEB-DL.mkv");
  snprintf(s[9].provedor, sizeof s[9].provedor, "Torrentio");
  snprintf(s[9].addonChave, sizeof s[9].addonChave, "torrentio");
  snprintf(s[9].url, sizeof s[9].url, "http://fixture.invalid/720d.mkv");
  s[9].altura = 720; s[9].tamanhoMB = 780; s[9].conferencia = FA_OK;

  snprintf(s[10].rotulo, sizeof s[10].rotulo, "Ruptura · S2:E4");
  snprintf(s[10].arquivo, sizeof s[10].arquivo, "Severance.S02E04.720p.x265.mkv");
  snprintf(s[10].provedor, sizeof s[10].provedor, "Comet");
  snprintf(s[10].addonChave, sizeof s[10].addonChave, "comet");
  snprintf(s[10].url, sizeof s[10].url, "http://fixture.invalid/720e.mkv");
  s[10].altura = 720; s[10].tamanhoMB = 610; s[10].conferencia = FA_OK;

  VideoSimulacao vs = {0};
  vs.aceita = 1;
  video_simular(&vs);
  video_shot_pode_forcar_sdr(1);
  stream_definir_tela(1, 0);
  stream_definir_decoder4k(1, 1, 1, 1);
  stream_filtro_tipo("series");
  stream_definir_alvo("tt11280740:2:4");
  stream_folha_nome("Ruptura");
  stream_folha_item(-1);
  stream_folha_contexto("Ruptura · S2:E4");
  stream_definir_lista(s, 11);
}

int main(int argc, char **argv) {
  const char *dados = getenv("NUVIO_DADOS");
  char heroPath[700], logoPath[700], posterPath[700];
  char f02VidPath[700], f02SolPath[700], aj[700];
  if (argc < 4) {
    fprintf(stderr, "Usage: %s <outDir> <assetDir> <fundosDir>\n", argv[0]);
    return 2;
  }
  snprintf(outDir, sizeof outDir, "%s", argv[1]);
  snprintf(assetDir, sizeof assetDir, "%s", argv[2]);
  snprintf(fundosDir, sizeof fundosDir, "%s", argv[3]);
  assert(dados && dados[0]);

  snprintf(aj, sizeof aj, "%s/ajustes.txt", dados);
  {
    FILE *f = fopen(aj, "w");
    assert(f);
    fprintf(f, "idioma 0\nselected_theme 2\ntamanhoUiLocal 0\nescalaTextoLocal 2\nanimacoesReduzidas 1\nocultarDvSemFallback 1\n");
    fclose(f);
  }
  ajustes_dir(dados);
  dados_iniciar("deploy/app");
  gfx_escala_ui_definir(1.0f);
  gfx_escala_txt_definir(1.0f);

  assert(SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER) == 0);
  IMG_Init(IMG_INIT_PNG | IMG_INIT_JPG);
#if defined(__APPLE__)
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 1);
#else
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_ES);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 0);
#endif
  win = SDL_CreateWindow("f10-lote1-shot", 0, 0, 64, 64, SDL_WINDOW_OPENGL | SDL_WINDOW_HIDDEN);
  assert(win);
  gl = SDL_GL_CreateContext(win);
  assert(gl);

  glGenTextures(1, &fboTex);
  glBindTexture(GL_TEXTURE_2D, fboTex);
  glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, 1920, 1080, 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL);
  glGenFramebuffers(1, &fbo);
  glBindFramebuffer(GL_FRAMEBUFFER, fbo);
  glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, fboTex, 0);
  assert(glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE);

  glViewport(0, 0, 1920, 1080);
  gfx_tamanho_alvo(1920, 1080);
  assert(gfx_iniciar());
  gfx_snap_iniciar(1920, 1080);
  assert(txt_iniciar("deploy/app", 1));
  txt_definir_fonte_interface(TXT_FAMILIA_INTER);
  badges_carregar("deploy/app/art");
  tex_iniciar(64);
  {
    char artAbs[4096];
    if (realpath("deploy/app/art", artAbs)) gfx_icones_dir(artAbs);
  }

  snprintf(heroPath, sizeof heroPath, "%s/severance-hero.jpg", assetDir);
  snprintf(logoPath, sizeof logoPath, "%s/severance-logo.png", assetDir);
  snprintf(posterPath, sizeof posterPath, "%s/severance-poster.jpg", assetDir);
  snprintf(f02VidPath, sizeof f02VidPath, "%s/F02-detalhe-vidro-sem-capsula-pt--ap0OB.png", fundosDir);
  snprintf(f02SolPath, sizeof f02SolPath, "%s/F02-detalhe-solido-sem-capsula--rKUtL.png", fundosDir);

  bgTex = loadPngTex(heroPath);
  f02VidTex = loadPngTex(f02VidPath);
  f02SolTex = loadPngTex(f02SolPath);

  // Warm assets
  setupBaseRoom(heroPath, logoPath, posterPath);
  renderFramesEx(25, 0, 0);

  for (int m = 0; m < 2; m++) {
    int vid = m == 0;
    const char *suf = vid ? "vidro" : "solido";
    char fn[128];

    ajustes_definir_vidro(vid);

    // L-01 sXk7z
    setupBaseRoom(heroPath, logoPath, posterPath);
    snprintf(fn, sizeof fn, "after-l-01-sXk7z-%s.png", suf);
    renderFramesEx(20, 0, 0);
    refreshAuto12s();
    renderFramesEx(2, 0, 0);
    captura(fn);

    // L-02 v9SQTN
    juntosui_shot_ajustes(0);
    snprintf(fn, sizeof fn, "after-l-02-v9SQTN-%s.png", suf);
    renderFramesEx(20, 0, 0);
    refreshAuto12s();
    renderFramesEx(2, 0, 0);
    captura(fn);

    // L-03 a5nuf (Solido only)
    if (!vid) {
      juntosui_shot_arte_fundo(1);
      juntosui_shot_ajustes(5);
      renderFramesEx(20, 0, 0);
      refreshAuto12s();
      renderFramesEx(2, 0, 0);
      captura("after-l-03-a5nuf-solido.png");
      juntosui_shot_arte_fundo(0);
    }

    // L-04 HotTj (closed Ajustes drawer behind confirmation modal)
    juntosui_shot_ajustes(-1);
    juntosui_shot_pergunta_entrar(0);
    snprintf(fn, sizeof fn, "after-l-04-HotTj-%s.png", suf);
    renderFramesEx(20, 0, 0);
    captura(fn);
    juntosui_shot_pergunta_entrar(-1);
    keyPress(SDLK_ESCAPE);

    // L-05 tTDg5
    setupBaseRoom(heroPath, logoPath, posterPath);
    juntosui_shot_camada(3, -2);
    snprintf(fn, sizeof fn, "after-l-05-tTDg5-%s.png", suf);
    renderFramesEx(20, 0, 0);
    refreshAuto12s();
    renderFramesEx(2, 0, 0);
    captura(fn);

    // L-06 WgCgu (QR valid + amigo Bia focused)
    setupBaseRoom(heroPath, logoPath, posterPath);
    juntosui_shot_qr_estado(0, "Ana");
    keyPress(SDLK_RETURN);
    assert(juntosui_shot_conv_modo_atual() == 0 && juntos_url_celular()[0]);
    snprintf(fn, sizeof fn, "after-l-06-WgCgu-%s.png", suf);
    renderFramesEx(20, 0, 0);
    refreshAuto12s();
    renderFramesEx(2, 0, 0);
    captura(fn);

    // L-07 sLWWB (N04 expired QR + "Gerar outro" focused)
    setupBaseRoom(heroPath, logoPath, posterPath);
    juntosui_shot_qr_estado(1, "Ana");
    keyPress(SDLK_RETURN);
    assert(juntosui_shot_conv_modo_atual() == 1);
    snprintf(fn, sizeof fn, "after-l-07-sLWWB-%s.png", suf);
    renderFramesEx(20, 0, 0);
    refreshAuto12s();
    renderFramesEx(2, 0, 0);
    captura(fn);

    // L-08 F4PKEm (Companion dispatched + amigo Bia focused)
    setupBaseRoom(heroPath, logoPath, posterPath);
    juntosui_shot_qr_estado(2, "Ana");
    keyPress(SDLK_RETURN);
    assert(juntosui_shot_conv_modo_atual() == 2);
    snprintf(fn, sizeof fn, "after-l-08-F4PKEm-%s.png", suf);
    renderFramesEx(20, 0, 0);
    refreshAuto12s();
    renderFramesEx(2, 0, 0);
    captura(fn);

    // L-09 xZVBu (T28a Reconnecting)
    setupBaseRoom(heroPath, logoPath, posterPath);
    fase = JF_RECONECTANDO;
    motor.conectado = 0;
    snprintf(fn, sizeof fn, "after-l-09-xZVBu-%s.png", suf);
    renderFramesEx(25, 0, 0);
    refreshAuto12s();
    renderFramesEx(2, 0, 0);
    assert(juntosui_shot_ilha_aviso_tipo() == F10_AVISO_RECONECTANDO);
    captura(fn);

    // L-10 efTew (T28b Connection lost frozen lobby)
    setupBaseRoom(heroPath, logoPath, posterPath);
    refreshAuto12s();
    fase = JF_RECONECTANDO;
    motor.conectado = 0;
    lobbyCaiu = 1;
    juntosui_shot_camada(3, 0);
    snprintf(fn, sizeof fn, "after-l-10-efTew-%s.png", suf);
    renderFramesEx(25, 0, 0);
    assert(juntosui_shot_ilha_aviso_tipo() == F10_AVISO_CAIU);
    captura(fn);

    // L-11 j6ka4v (T38a Rafa sem fonte)
    setupBaseRoom(heroPath, logoPath, posterPath);
    snprintf(motor.sala.m[1].st, sizeof motor.sala.m[1].st, "semfonte");
    snprintf(fn, sizeof fn, "after-l-11-j6ka4v-%s.png", suf);
    renderFramesEx(20, 0, 0);
    captura(fn);

    // L-12 TnEgq (T38b Voce sem fonte)
    setupBaseRoom(heroPath, logoPath, posterPath);
    snprintf(motor.sala.m[0].st, sizeof motor.sala.m[0].st, "semfonte");
    juntosui_fonte_diferente(JSF_NENHUMA, 0);
    snprintf(fn, sizeof fn, "after-l-12-TnEgq-%s.png", suf);
    renderFramesEx(25, 0, 0);
    captura(fn);

    // L-13 SKgjk (Folha Fontes aberta + room block + footer)
    setupBaseRoom(heroPath, logoPath, posterPath);
    snprintf(motor.sala.m[0].st, sizeof motor.sala.m[0].st, "semfonte");
    juntosui_shot_membro_disp(1, "Samsung · Tizen");
    seedStreamsForL13();
    stream_folha_abrir();
    renderFramesEx(25, 0, 1);
    snprintf(fn, sizeof fn, "after-l-13-SKgjk-%s.png", suf);
    captura(fn);
    {
      SDL_Event ev = {0};
      ev.type = SDL_KEYDOWN;
      ev.key.keysym.sym = SDLK_ESCAPE;
      stream_folha_evento(&ev);
      assert(!stream_folha_aberta());
    }
    renderFramesEx(10, 0, 1);

    // C-01..C-03 Countdown 3, 2, 1
    setupBaseRoom(heroPath, logoPath, posterPath);
    juntosui_shot_meta(logoPath, NULL);
    snprintf(motor.sala.m[1].st, sizeof motor.sala.m[1].st, "pronto");
    // A sala no estado de lobby cancela a contagem no quadro seguinte.
    motor.sala.rel.estado = JSE_TOCANDO;
    motor.sala.rel.t0 = jsr_servidor(&motor.rel, (double)nv_ticks64()) + 3000.0;
    juntosui_shot_contagem(3);
    renderFramesEx(10, 0, 0);
    assert(juntosui_shot_camada_atual() == F10_CAM_CONTAGEM);
    snprintf(fn, sizeof fn, "after-c-01-HLTS7-%s.png", suf);
    captura(fn);

    juntosui_shot_contagem(2);
    renderFramesEx(10, 0, 0);
    assert(juntosui_shot_camada_atual() == F10_CAM_CONTAGEM);
    snprintf(fn, sizeof fn, "after-c-02-e5W9xx-%s.png", suf);
    captura(fn);

    juntosui_shot_contagem(1);
    renderFramesEx(10, 0, 0);
    assert(juntosui_shot_camada_atual() == F10_CAM_CONTAGEM);
    snprintf(fn, sizeof fn, "after-c-03-BoE8W-%s.png", suf);
    captura(fn);
    juntosui_shot_contagem(0);

    // C-04 A5XGH (Cinema started)
    setupBaseRoom(heroPath, logoPath, posterPath);
    snprintf(motor.sala.m[1].st, sizeof motor.sala.m[1].st, "tocando");
    snprintf(motor.sala.m[0].st, sizeof motor.sala.m[0].st, "tocando");
    motor.sala.rel.estado = JSE_TOCANDO;
    motor.sala.rel.t0 = jsr_servidor(&motor.rel, (double)nv_ticks64()) - 5000.0;
    motor.prontoAnterior = 1;
    motor.playArmado = 0;
    juntosui_shot_cinema_frame(heroPath);
    renderFramesEx(30, 0, 0);
    snprintf(fn, sizeof fn, "after-c-04-A5XGH-%s.png", suf);
    captura(fn);

    // D-01 RERX7 (T39 Sala descartada over F02 Detail page)
    juntosui_sala_fechou();
    temMotor = 0;
    fase = JF_OCIOSO;
    juntosui_shot_hora("21:33");
    juntosui_shot_t39(1, 1.0f);
    renderFramesEx(15, vid ? f02VidTex : f02SolTex, 0);
    snprintf(fn, sizeof fn, "after-d-01-RERX7-%s.png", suf);
    captura(fn);
  }

  tex_encerrar();
  txt_encerrar();
  gfx_encerrar();
  SDL_GL_DeleteContext(gl);
  SDL_DestroyWindow(win);
  IMG_Quit();
  SDL_Quit();
  puts("ALL 35 SHOTS CAPTURED OK");
  return 0;
}
