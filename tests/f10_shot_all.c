// Headless 1920x1080 Mesa GLES2 capture suite for Fluxo 10 (Assistir Juntos) Onda 2.
// Renders Vidro & Solido captures covering Sala (L-01..L-13), Contagem/Cinema (C-01..C-04),
// Player (P-01..P-23), Detalhe (D-01 T39), and Reduced Motion (F10-REDUZIDO).
#define _GNU_SOURCE
#define NV_REC_URL "http://fixture.invalid"
#include "../src/juntos.c"
#include "ajustes.h"
#include "anim.h"
#include "badges.h"
#include "catalogo.h"
#include "central.h"
#include "dados.h"
#include "detail.h"
#include "fonteantecipa.h"
#include "gfx.h"
#include "gl_compat.h"
#include "home.h"
#include "idioma.h"
#include "ilha.h"
#include "intro.h"
#include "juntosui.h"
#include "juntosui_priv.h"
#include "layout.h"
#include "ondever.h"
#include "parental.h"
#include "pausao.h"
#include "perfis.h"
#include "player.h"
#include "plrilha.h"
#include "ponteiro.h"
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
#include <time.h>

static SDL_Window *win;
static SDL_GLContext gl;
static GLuint fbo, fboTex, heroTex, detailBgTex;
static char outDir[512];
static char heroPath[512], posterPath[512], detailPath[512];
static Uint32 fakeTick = 20000;
static int shotCount = 0;

static GLuint loadImageTex(const char *path) {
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

static time_t makeLocalTime(int hour, int minute) {
  time_t now = time(NULL);
  struct tm lt;
  localtime_r(&now, &lt);
  lt.tm_hour = hour;
  lt.tm_min = minute;
  lt.tm_sec = 0;
  lt.tm_isdst = -1;
  return mktime(&lt);
}

static void writeFixtures(const char *dados) {
  char p[700];
  FILE *f;
  snprintf(p, sizeof p, "%s/perfis.txt", dados);
  f = fopen(p, "w");
  assert(f != NULL);
  fprintf(f, "1\t0\t1\t0\t#7C5CFF\tAna\t%s%s\t\t0\n", getenv("NUVIO_F10_ROSTOS") ? getenv("NUVIO_F10_ROSTOS") : "",
          getenv("NUVIO_F10_ROSTOS") ? "/a.png" : "");
  fclose(f);

  snprintf(p, sizeof p, "%s/perfil.txt", dados);
  f = fopen(p, "w");
  assert(f != NULL);
  fprintf(f, "1\n");
  fclose(f);

  snprintf(p, sizeof p, "%s/gemini.txt", dados);
  f = fopen(p, "w");
  assert(f != NULL);
  fprintf(f, "AIzaFixtureKeyForShot1234567890\n");
  fclose(f);

  snprintf(p, sizeof p, "%s/cenas_1.txt", dados);
  f = fopen(p, "w");
  assert(f != NULL);
  fprintf(f,
          "tt11280740 s 2 4 420 3120 1760000001\n"
          "tt11280740 s 2 4 945 3120 1760000002\n"
          "tt11280740 s 2 4 1620 3120 1760000003\n");
  fclose(f);
}

static void writeAjustes(const char *dados, int reduzidas, int vidro) {
  char p[700];
  FILE *f;
  snprintf(p, sizeof p, "%s/ajustes.txt", dados);
  f = fopen(p, "w");
  assert(f != NULL);
  fprintf(f,
          "idioma 0\n"
          "selected_theme 2\n"
          "tamanhoUiLocal 0\n"
          "escalaTextoLocal 2\n"
          "performanceAutoVersaoLocal 1\n"
          "animacoes %d\n"
          "vidroLocal %d\n"
          "vidroContornoLocal 0\n"
          "relogioTelaLocal 0\n"
          "relogioPosLocal 0\n"
          "oQuePerdiLocal 0\n"
          "marcarCenaLocal 0\n"
          "pauseOverlayEnabled 0\n"
          "classifPlayerLocal 0\n"
          "ocultarDvSemFallback 1\n",
          reduzidas ? 1 : 0, vidro ? 1 : 0);
  fclose(f);
  ajustes_dir(dados);
  ajustes_definir_vidro(vidro ? 1 : 0);
}

static void renderFramesEx(int n, GLuint overrideBg, int drawPlayer, int drawSheet, int drawDetail) {
  for (int i = 0; i < n; i++) {
    fakeTick += 16;
    ponteiro_quadro(fakeTick);
    txt_novo_quadro();
    tex_novo_quadro();
    tex_bombear(8);
    anim_politica_reduzida = ajustes_animacoes_reduzidas_usuario();
    ilha_relogio_visivel(1);
    ilha_ancorar((1920 - 64) / gfx_escala_ui(), 36 / gfx_escala_ui(), 1);
    if (drawDetail) detail_atualizar(0.016f, fakeTick);
    if (drawPlayer) player_atualizar(0.016f, fakeTick);
    juntosui_atualizar(fakeTick);
    if (drawSheet) stream_folha_atualizar(0.016f, fakeTick);

    gfx_novo_quadro();
    glBindFramebuffer(GL_FRAMEBUFFER, fbo);
    glViewport(0, 0, 1920, 1080);
    glClearColor(0.04f, 0.045f, 0.06f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);
    if (drawDetail) {
      detail_desenhar(fakeTick);
    } else if (overrideBg) {
      gfx_rect((GfxRect){ 0, 0, 1920, 1080 }, overrideBg, GFX_SNAP, 0, 0, 0, 0, 1, 1, 1, 1);
    } else if (heroTex) {
      gfx_rect((GfxRect){ 0, 0, 1920, 1080 }, heroTex, GFX_SNAP, 0, 0, 0, 0, 1, 1, 1, 1);
    }
    if (drawPlayer) {
      player_desenhar(fakeTick);
      plrilha_desenhar(fakeTick);
    }
    juntosui_desenhar(fakeTick);
    if (drawSheet) stream_folha_desenhar(fakeTick);
    glFinish();
  }
}

static void renderFrames(int n, GLuint overrideBg, int drawPlayer, int drawSheet) {
  renderFramesEx(n, overrideBg, drawPlayer, drawSheet, 0);
}

static void captura(const char *fileName) {
  unsigned char *pix = malloc(1920 * 1080 * 4);
  SDL_Surface *s;
  char path[768];
  int nonFlat = 0;
  assert(pix != NULL);
  glBindFramebuffer(GL_FRAMEBUFFER, fbo);
  glReadPixels(0, 0, 1920, 1080, GL_RGBA, GL_UNSIGNED_BYTE, pix);
  for (int y = 0; y < 1920 * 1080 && !nonFlat; y += 997) {
    if (memcmp(pix + (size_t)y * 4, pix, 3)) nonFlat = 1;
  }
  assert(nonFlat);
  s = SDL_CreateRGBSurfaceWithFormat(0, 1920, 1080, 32, SDL_PIXELFORMAT_RGBA32);
  assert(s != NULL);
  for (int y = 0; y < 1080; y++) {
    memcpy((char *)s->pixels + y * s->pitch, pix + (1079 - y) * 1920 * 4, 1920 * 4);
  }
  snprintf(path, sizeof path, "%s/%s", outDir, fileName);
  assert(IMG_SavePNG(s, path) == 0);
  SDL_FreeSurface(s);
  free(pix);
  shotCount++;
  printf("shot[%02d]: %s\n", shotCount, path);
}

static void keyPress(SDL_Keycode k) {
  SDL_Event e = {0};
  e.type = SDL_KEYDOWN;
  e.key.keysym.sym = k;
  juntosui_evento_sdl(&e);
  e.type = SDL_KEYUP;
  juntosui_evento_sdl(&e);
}

static void refreshAuto12s(void) {
  motor.sala.autoMs = jsr_servidor(&motor.rel, (double)juntosui_shot_relogio()) + 12000.0 + 24.0 * 16.0;
}

static void setupCatalogAndPlayer(void) {
  CatItem ci = {0};
  snprintf(ci.imdb, sizeof ci.imdb, "tt11280740");
  snprintf(ci.titulo, sizeof ci.titulo, "Ruptura");
  snprintf(ci.tipo, sizeof ci.tipo, "series");
  snprintf(ci.genero, sizeof ci.genero, "Drama · Ficção científica");
  snprintf(ci.meta, sizeof ci.meta, "2022 · Drama · Ficção · 16");
  snprintf(ci.sinopse, sizeof ci.sinopse,
           "Mark lidera uma equipe cujas memórias foram separadas cirurgicamente entre trabalho e vida pessoal.");
  snprintf(ci.elenco[0].nome, sizeof ci.elenco[0].nome, "Adam Scott");
  snprintf(ci.elenco[1].nome, sizeof ci.elenco[1].nome, "Britt Lower");
  snprintf(ci.elenco[2].nome, sizeof ci.elenco[2].nome, "Zach Cherry");
  snprintf(ci.elenco[3].nome, sizeof ci.elenco[3].nome, "John Turturro");
  ci.nElenco = 4;
  snprintf(ci.poster, sizeof ci.poster, "%s", posterPath);
  snprintf(ci.backdrop, sizeof ci.backdrop, "%s", heroPath);
  if (getenv("NUVIO_F10_LOGO")) snprintf(ci.logo, sizeof ci.logo, "%s", getenv("NUVIO_F10_LOGO"));
  ci.progresso = 35;
  ci.temporada = 2;
  ci.episodio = 4;
  snprintf(ci.nomeEpisodio, sizeof ci.nomeEpisodio, "O Vazio de Woe");
  cat_definir(&ci, 1);

  CatEp eps[4] = {0};
  for (int i = 0; i < 4; i++) {
    eps[i].temporada = 2;
    eps[i].episodio = i + 1;
    snprintf(eps[i].duracao, sizeof eps[i].duracao, "52 min");
    snprintf(eps[i].nome, sizeof eps[i].nome, "Episódio %d", i + 1);
    snprintf(eps[i].thumb, sizeof eps[i].thumb, "%s", heroPath);
  }
  snprintf(eps[3].nome, sizeof eps[3].nome, "O Vazio de Woe");
  snprintf(eps[3].sinopse, sizeof eps[3].sinopse,
           "Mark e sua equipe enfrentam um retiro inesperado fora do escritório da Lumon.");
  cat_definir_episodios(0, eps, 4);

  VideoSimulacao vs = {0};
  vs.largura = 3840;
  vs.altura = 2160;
  vs.aceita = 1;
  vs.pronto = 1;
  vs.tocando = 1;
  vs.buscaMove = 1;
  vs.duracao = 3120.0;
  vs.pos = 945.0;
  video_simular(&vs);
  video_shot_pode_forcar_sdr(1);

  player_abrir(0, NULL);
  player_definir_episodio(2, 4);
  player_shot_ep(2, 4, "O Vazio de Woe", ci.meta);
  player_shot_tocou("fixture://ruptura-s02e04.mkv", 945.0, 3120.0);
  player_shot_video(1);
  intro_shot_definir(NULL, 0);
  parental_shot(NULL, NULL, 0);
  player_shot_esconder();
  player_shot_opcoes(fakeTick, 0, 0, 0);
}

static void mensagemRafa(void) {
  JsEvento ev = {0};
  ev.tipo = JSV_CHAT;
  snprintf(ev.quem, sizeof ev.quem, "nuvio:1");
  snprintf(ev.nome, sizeof ev.nome, "Rafa");
  snprintf(ev.txt, sizeof ev.txt, "Volta 10 s? Perdi a fala");
  juntosui_evento(&ev);
}

/* `nova`: 1 = a reacao de Bia chega por ultimo. A pilha do video poe a mais nova
 * em cima (P-01 e P-02); o painel lista da mais antiga para a mais nova (P-03). */
static void seedChat3Ordem(int nova) {
  JsEvento ev1 = {0}, ev2 = {0};
  ev1.tipo = JSV_REACAO;
  snprintf(ev1.quem, sizeof ev1.quem, "nuvio:2");
  snprintf(ev1.nome, sizeof ev1.nome, "Bia");
  snprintf(ev1.k, sizeof ev1.k, "coracao");
  if (!nova) juntosui_evento(&ev1);
  else mensagemRafa();

  ev2.tipo = JSV_FRASE;
  snprintf(ev2.quem, sizeof ev2.quem, "nuvio:1");
  snprintf(ev2.nome, sizeof ev2.nome, "Rafa");
  snprintf(ev2.k, sizeof ev2.k, "que_cena");
  motor.sala.m[1].cel = 0;   /* a frase saiu da TV; o texto livre, do celular */
  snprintf(motor.sala.m[1].plat, sizeof motor.sala.m[1].plat, "lg");
  juntosui_evento(&ev2);

  motor.sala.m[1].cel = 1;
  if (!nova) mensagemRafa();
  else juntosui_evento(&ev1);
}
static void seedChat3(void) { seedChat3Ordem(0); }

/* Rostos sinteticos das pranchas (arquivos locais), se a pasta vier no ambiente. */
static const char *rosto(const char *arquivo) {
  static char p[4][600];
  static int k;
  const char *dir = getenv("NUVIO_F10_ROSTOS");
  if (!dir || !dir[0]) return "";
  k = (k + 1) & 3;
  snprintf(p[k], sizeof p[k], "%s/%s", dir, arquivo);
  return p[k];
}

static void setupBaseRoom(int inLobby) {
  /* Mesma ordem da prancha: Rafa ja esta na sala; Bia e Caio ainda nao. */
  const char *friends[] = { "Rafa", "Bia", "Caio" };
  juntosui_shot_reset();
  plrilha_shot_hora(makeLocalTime(21, 20));
  juntosui_shot_hora("21:20");
  juntosui_shot_perfil("A");
  juntosui_shot_meta(getenv("NUVIO_F10_LOGO"), "Série · Temporada 2 · Episódio 4 · 52 min");
  juntosui_shot_arte(getenv("NUVIO_F10_ARTE_SALA") ? getenv("NUVIO_F10_ARTE_SALA") : heroPath);
  juntosui_shot_arte_fundo(0);
  juntosui_shot_t28(0);
  juntosui_shot_t38(0);
  juntosui_shot_t39(0, 0.0f);
  juntosui_shot_contagem(0);
  juntosui_shot_cinema_frame(NULL);
  juntosui_shot_qr_estado(0, "Ana");
  juntosui_shot_folha(0, friends, 3);
  juntosui_shot_amigo(0, "nuvio:1", rosto("r.png"));
  juntosui_shot_amigo(1, "nuvio:2", rosto("b.png"));
  juntosui_shot_amigo(2, "nuvio:3", rosto("c.png"));
  juntosui_shot_player(1);

  setupCatalogAndPlayer();

  memset(&motor, 0, sizeof motor);
  JsPlayer jp = {0};
  jsm_iniciar(&motor, "nuvio:eu", "lg", "2.1", 'A', &jp, NULL, NULL);
  temMotor = 1;
  fase = JF_DENTRO;
  lobbyCaiu = reconectouAviso = 0;
  juntos_limpar_envio_celular();
  juntos_trava_limpar();
  snprintf(salaId, sizeof salaId, "room-ruptura");
  snprintf(codigo, sizeof codigo, "K7M2QX");
  snprintf(tituloSala, sizeof tituloSala, "Ruptura");
  snprintf(webBase, sizeof webBase, "https://nuvio.app/j/");
  snprintf(urlCelular, sizeof urlCelular, "https://nuvio.app/j/K7M2QX");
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
  motor.sala.rel.estado = inLobby ? JSE_LOBBY : JSE_TOCANDO;
  motor.sala.autoMs = jsr_servidor(&motor.rel, (double)nv_ticks64()) + 12000.0;
  motor.sala.n = 3;

  snprintf(motor.sala.m[0].id, sizeof motor.sala.m[0].id, "nuvio:eu");
  snprintf(motor.sala.m[0].nome, sizeof motor.sala.m[0].nome, "Ana");
  snprintf(motor.sala.m[0].st, sizeof motor.sala.m[0].st, inLobby ? "pronto" : "tocando");
  snprintf(motor.sala.m[0].fonte, sizeof motor.sala.m[0].fonte, "mesma");
  snprintf(motor.sala.m[0].plat, sizeof motor.sala.m[0].plat, "lg");
  motor.sala.m[0].altura = 1080;
  motor.sala.m[0].anf = 1;
  motor.sala.m[0].on = 1;

  snprintf(motor.sala.m[1].id, sizeof motor.sala.m[1].id, "nuvio:1");
  snprintf(motor.sala.m[1].nome, sizeof motor.sala.m[1].nome, "Rafa");
  snprintf(motor.sala.m[1].st, sizeof motor.sala.m[1].st, inLobby ? "carregando" : "tocando");
  snprintf(motor.sala.m[1].fonte, sizeof motor.sala.m[1].fonte, "mesma");
  snprintf(motor.sala.m[1].plat, sizeof motor.sala.m[1].plat, "celular");
  motor.sala.m[1].cel = 1;
  motor.sala.m[1].pct = 62;
  motor.sala.m[1].on = 1;

  snprintf(motor.sala.m[2].id, sizeof motor.sala.m[2].id, "nuvio:2");
  snprintf(motor.sala.m[2].nome, sizeof motor.sala.m[2].nome, "Bia");
  snprintf(motor.sala.m[2].st, sizeof motor.sala.m[2].st, inLobby ? "pronto" : "tocando");
  snprintf(motor.sala.m[2].fonte, sizeof motor.sala.m[2].fonte, "mesma");
  snprintf(motor.sala.m[2].plat, sizeof motor.sala.m[2].plat, "wgt");
  motor.sala.m[2].altura = 1080;
  motor.sala.m[2].on = 1;
  {
    static const char *const R[3] = { "a.png", "r.png", "b.png" };
    for (int i = 0; i < 3; i++) snprintf(motor.sala.m[i].av, sizeof motor.sala.m[i].av, "%s", rosto(R[i]));
  }

  if (inLobby) {
    motor.sala.n = 2; // Canonical 2-member lobby + 1 empty seat
    juntosui_sala_abriu();
    juntosui_shot_camada(3 /* F10_CAM_SALA */, 1);
    renderFrames(26, 0, 0, 0);
  } else {
    juntosui_shot_anel_pressao(0, 0);
    renderFrames(12, 0, 1, 0);
    player_shot_esconder();
    renderFrames(4, 0, 1, 0);
  }
}

static void seedStreamsForL13(void) {
  static Stream s[6];
  OndeVer ov[2];
  memset(s, 0, sizeof s);
  memset(ov, 0, sizeof ov);
  snprintf(ov[0].nome, sizeof ov[0].nome, "Apple TV+");
  snprintf(ov[1].nome, sizeof ov[1].nome, "Prime Video");
  ondever_shot("tt11280740", ov, 2);

  snprintf(s[0].rotulo, sizeof s[0].rotulo, "Ruptura · T2:E4");
  snprintf(s[0].arquivo, sizeof s[0].arquivo, "Severance.S02E04.1080p.Remux.mkv");
  snprintf(s[0].descricao, sizeof s[0].descricao, "1080p SDR REMUX DD 5.1 PT EN");
  snprintf(s[0].provedor, sizeof s[0].provedor, "Torrentio");
  snprintf(s[0].addonChave, sizeof s[0].addonChave, "torrentio");
  snprintf(s[0].url, sizeof s[0].url, "http://fixture.invalid/1080remux.mkv");
  s[0].altura = 1080; s[0].tamanhoMB = 1843; s[0].conferencia = FA_OK;
  s[0].badges = badges_detectar("remux dd 5.1");
  snprintf(s[0].audioIdiomas, sizeof s[0].audioIdiomas, "pt,en");

  snprintf(s[1].rotulo, sizeof s[1].rotulo, "Ruptura · T2:E4");
  snprintf(s[1].arquivo, sizeof s[1].arquivo, "Severance.S02E04.1080p.WEB-DL.mkv");
  snprintf(s[1].provedor, sizeof s[1].provedor, "Comet");
  snprintf(s[1].addonChave, sizeof s[1].addonChave, "comet");
  snprintf(s[1].url, sizeof s[1].url, "http://fixture.invalid/1080web.mkv");
  s[1].altura = 1080; s[1].tamanhoMB = 2457; s[1].conferencia = FA_OK;
  s[1].badges = badges_detectar("web-dl dd 5.1");

  snprintf(s[2].rotulo, sizeof s[2].rotulo, "Ruptura · T2:E4");
  snprintf(s[2].arquivo, sizeof s[2].arquivo, "Severance.S02E04.1080p.x265.mkv");
  snprintf(s[2].provedor, sizeof s[2].provedor, "Debrid");
  snprintf(s[2].addonChave, sizeof s[2].addonChave, "debrid");
  snprintf(s[2].url, sizeof s[2].url, "http://fixture.invalid/1080x265.mkv");
  s[2].altura = 1080; s[2].tamanhoMB = 1126; s[2].conferencia = FA_OK;
  s[2].badges = badges_detectar("hevc dd");

  snprintf(s[3].rotulo, sizeof s[3].rotulo, "Ruptura · T2:E4");
  snprintf(s[3].arquivo, sizeof s[3].arquivo, "Severance.S02E04.720p.WEB-DL.mkv");
  snprintf(s[3].provedor, sizeof s[3].provedor, "Torrentio");
  snprintf(s[3].addonChave, sizeof s[3].addonChave, "torrentio");
  snprintf(s[3].url, sizeof s[3].url, "http://fixture.invalid/720a.mkv");
  s[3].altura = 720; s[3].tamanhoMB = 850; s[3].conferencia = FA_OK;

  snprintf(s[4].rotulo, sizeof s[4].rotulo, "Severance.S02E04.2160p.dvhe.05.mkv");
  snprintf(s[4].arquivo, sizeof s[4].arquivo, "Severance.S02E04.2160p.dvhe.05.mkv");
  snprintf(s[4].provedor, sizeof s[4].provedor, "Torrentio");
  snprintf(s[4].addonChave, sizeof s[4].addonChave, "torrentio");
  snprintf(s[4].url, sizeof s[4].url, "http://fixture.invalid/dv5.mkv");
  s[4].altura = 2160; s[4].dolbyVision = 1; s[4].tamanhoMB = 4800;

  snprintf(s[5].rotulo, sizeof s[5].rotulo, "Ruptura · T2:E4");
  snprintf(s[5].arquivo, sizeof s[5].arquivo, "Severance.S02E04.720p.BluRay.mkv");
  snprintf(s[5].provedor, sizeof s[5].provedor, "Comet");
  snprintf(s[5].addonChave, sizeof s[5].addonChave, "comet");
  snprintf(s[5].url, sizeof s[5].url, "http://fixture.invalid/720b.mkv");
  s[5].altura = 720; s[5].tamanhoMB = 920; s[5].conferencia = FA_OK;

  stream_definir_tela(1, 0);
  stream_definir_decoder4k(1, 1, 1, 1);
  stream_filtro_tipo("series");
  stream_definir_alvo("tt11280740:2:4");
  stream_folha_nome("Ruptura");
  stream_folha_item(-1);
  stream_folha_contexto("Ruptura · T2:E4");
  stream_definir_lista(s, 6);
}

static void capturaPlayer(int estado, int vidro) {
  char nome[64];
  snprintf(nome, sizeof nome, "f10-P-%02d-%s.png", estado, vidro ? "vidro" : "solido");
  captura(nome);
}

static void capturarPlayerPorTema(int vid) {
  ajustes_definir_vidro(vid);
  // P-01 (vidro & solido): Chat M7 a direita sem superficie (reacao + frase + texto), Ilha em repouso
  setupBaseRoom(0);
  seedChat3Ordem(1);
  juntosui_shot_ilha_aviso(0, NULL, NULL, 0);
  renderFrames(16, 0, 1, 0);
  capturaPlayer(1, vid);

  // P-02 (vidro & solido): Regua M8 (1200x80, 5 reacoes + 3 frases, foco 0 = coracao, sem veu)
  setupBaseRoom(0);
  seedChat3Ordem(1);
  juntosui_shot_ilha_aviso(0, NULL, NULL, 0);
  juntosui_shot_abrir_regua(0);
  renderFrames(24, 0, 1, 0);
  capturaPlayer(2, vid);

  // P-03 (vidro & solido): Painel da sala (760x842, foco em "Passar o controle" de Rafa + Mensagens)
  setupBaseRoom(0);
  snprintf(motor.sala.m[1].st, sizeof motor.sala.m[1].st, "carregando");
  snprintf(motor.sala.m[2].st, sizeof motor.sala.m[2].st, "tocando");
  seedChat3();
  juntosui_shot_ilha_aviso(0, NULL, NULL, 0);
  juntosui_shot_abrir_painel(0);
  renderFrames(12, 0, 1, 0);
  keyPress(SDLK_DOWN);
  keyPress(SDLK_RIGHT);
  renderFrames(16, 0, 1, 0);
  capturaPlayer(3, vid);

  // P-04. O chat recebido com o painel fechado deve acionar o aviso da Ilha.
  setupBaseRoom(0);
  mensagemRafa();
  renderFrames(24, 0, 1, 0);
  assert(juntosui_shot_ilha_aviso_tipo() == F10_AVISO_MSG);
  capturaPlayer(4, vid);

  // P-05 (vidro & solido): Sair da sala? modal convidado no player ("Os outros continuam assistindo sem voce.")
  setupBaseRoom(0);
  motor.sala.m[0].anf = 0;
  motor.sala.m[1].anf = 1;
  juntosui_perguntar_sair();
  renderFrames(24, 0, 1, 0);
  capturaPlayer(5, vid);

  // P-06. O anfitrião recebe o pedido de pausa de Rafa.
  setupBaseRoom(0);
  juntosui_shot_pausa_pedida("nuvio:1", "Rafa");
  renderFrames(24, 0, 1, 0);
  capturaPlayer(6, vid);

  // P-07. O servidor confirmou quem assume o controle se o anfitrião sair.
  setupBaseRoom(0);
  snprintf(motor.sala.proximoAnf, sizeof motor.sala.proximoAnf, "nuvio:1");
  juntosui_perguntar_sair();
  renderFrames(24, 0, 1, 0);
  capturaPlayer(7, vid);

  // P-08 a P-10. O motor fornece os estados transitórios de conexão.
  setupBaseRoom(0);
  fase = JF_RECONECTANDO;
  renderFrames(24, 0, 1, 0);
  assert(juntosui_shot_ilha_aviso_tipo() == F10_AVISO_RECONECTANDO);
  capturaPlayer(8, vid);
  fase = JF_DENTRO;
  reconectouAviso = 1;
  renderFrames(24, 0, 1, 0);
  assert(juntosui_shot_ilha_aviso_tipo() == F10_AVISO_RECONECTADO);
  capturaPlayer(9, vid);
  setupBaseRoom(0);
  lobbyCaiu = 1;
  renderFrames(24, 0, 1, 0);
  assert(juntosui_shot_ilha_aviso_tipo() == F10_AVISO_CAIU);
  capturaPlayer(10, vid);
  lobbyCaiu = 0;

  // P-11 (vidro & solido): Painel 760x879 queda de conexao + "Tentar de novo" + historico + ajustes congelados
  setupBaseRoom(0);
  snprintf(motor.sala.m[1].st, sizeof motor.sala.m[1].st, "carregando");
  snprintf(motor.sala.m[2].st, sizeof motor.sala.m[2].st, "tocando");
  seedChat3();
  juntosui_shot_ilha_aviso(0, NULL, NULL, 0);
  lobbyCaiu = 1;
  juntosui_shot_abrir_painel(1);
  renderFrames(24, 0, 1, 0);
  capturaPlayer(11, vid);
  lobbyCaiu = 0;

  // P-12 (vidro & solido): P3 Filme pausao real (sem Ilha propria) atras da Ilha N05 (1419,31 . 453x64)
  setupBaseRoom(0);
  {
    VideoSimulacao vs = {0};
    vs.largura = 3840; vs.altura = 2160; vs.aceita = 1; vs.pronto = 1;
    vs.tocando = 0; vs.buscaMove = 1; vs.duracao = 3120.0; vs.pos = 945.0;
    video_simular(&vs);
    player_juntos_pausar(1);
    pausao_definir_sem_ilha(1);
    pausao_definir_sense("Mark e Helly avançam pelo corredor branco do andar de ruptura.", 0);
    renderFrames(4, 0, 1, 0);
    fakeTick += 4800u; /* ultrapassa PAUSAO_ESPERA_MS (4000 ms) para P3 Filme subir */
    renderFrames(24, 0, 1, 0);
  }
  motor.sala.rel.estado = JSE_ESPERANDO;
  motor.n05PrazoLocalMs = juntosui_shot_relogio() + 17000u;
  snprintf(motor.n05Quem, sizeof motor.n05Quem, "nuvio:1");
  snprintf(motor.n05Nome, sizeof motor.n05Nome, "Rafa");
  juntosui_shot_ilha_aviso((int)F10_AVISO_N05_ESPERA, "Rafa", "Esperando Rafa · 12 s", 12);
  assert(juntosui_suprime_plrilha_player() == 1);
  renderFrames(24, 0, 1, 0);
  /* O relógio da sala é o real: acerta o prazo no fim para a captura mostrar os 12 s da prancha. */
  motor.n05PrazoLocalMs = juntosui_shot_relogio() + 12000u;
  renderFrames(2, 0, 1, 0);
  capturaPlayer(12, vid);
  pausao_fechar();

  // P-13 (vidro & solido): Folha Opcoes real (player.c) com N05 ativo -> "Comecar sem Rafa" (640x998)
  setupBaseRoom(0);
  motor.sala.rel.estado = JSE_ESPERANDO;
  motor.n05PrazoLocalMs = nv_ticks64() + 18000u;
  snprintf(motor.n05Quem, sizeof motor.n05Quem, "nuvio:1");
  snprintf(motor.n05Nome, sizeof motor.n05Nome, "Rafa");
  juntosui_shot_ilha_aviso(0, NULL, NULL, 0);
  player_shot_opcoes(fakeTick, 1, 1, 0);
  renderFrames(26, 0, 1, 0);
  capturaPlayer(13, vid);
  player_shot_opcoes(fakeTick, 0, 0, 0);

  // P-14 (vidro & solido): Ilha N02 anfitriao saiu + contagem de posse
  setupBaseRoom(0);
  motor.n02PrazoLocalMs = juntosui_shot_relogio() + 24000u;
  snprintf(motor.n02AntigoAnf, sizeof motor.n02AntigoAnf, "Rafa");
  snprintf(motor.n02ProximoAnf, sizeof motor.n02ProximoAnf, "nuvio:eu");
  juntosui_shot_ilha_aviso((int)F10_AVISO_N02_CONTROLE, "Rafa", "Rafa saiu · controle em 24 s", 24);
  assert(juntosui_suprime_plrilha_player() == 1);
  renderFrames(24, 0, 1, 0);
  motor.n02PrazoLocalMs = juntosui_shot_relogio() + 24000u;
  renderFrames(2, 0, 1, 0);
  capturaPlayer(14, vid);

  // P-15 (vidro & solido): Ilha N02 posse confirmada ("Voce controla a sala") com avatar do usuario
  setupBaseRoom(0);
  motor.n02PosseConfirmada = 1;
  juntosui_shot_ilha_aviso((int)F10_AVISO_N02_POSSE, "Ana", "Você controla a sala", 4);
  assert(juntosui_suprime_plrilha_player() == 1);
  renderFrames(24, 0, 1, 0);
  capturaPlayer(15, vid);

  // P-16. A confirmação pertence à sessão atual. O player consome o envio uma vez.
  setupBaseRoom(0);
  assert(juntosui_shot_ilha_aviso_tipo() != F10_AVISO_COMPANION);
  assert(juntos_confirmar_envio_celular_sessao(salaId, juntos_sessao_gen(), "Ana", 1));
  renderFrames(24, 0, 1, 0);
  assert(juntosui_shot_ilha_aviso_tipo() == F10_AVISO_COMPANION);
  assert(!juntos_celular_enviado_confirmado(NULL, 0));
  capturaPlayer(16, vid);

  // P-17 (vidro & solido): Anel de carga (250/500 ms = 50%) em volta do avatar na Ilha compacta (1699,31 . 173x64)
  setupBaseRoom(0);
  juntosui_shot_ilha_aviso(0, NULL, NULL, 0);
  juntosui_shot_anel_pressao(1, 250u - 16u);
  assert(juntosui_suprime_plrilha_player() == 0);
  renderFrames(12, 0, 1, 0);
  juntosui_shot_anel_pressao(1, 250u - 16u);
  renderFrames(1, 0, 1, 0);
  capturaPlayer(17, vid);
  juntosui_shot_anel_pressao(0, 0);

  // P-18. Sem espera N05, Reagir ocupa a segunda linha das opções da sala.
  setupBaseRoom(0);
  player_shot_opcoes(fakeTick, 1, 1, 0);
  renderFrames(26, 0, 1, 0);
  capturaPlayer(18, vid);
  player_shot_opcoes(fakeTick, 0, 0, 0);

  // P-19. Reconexão com o painel aberto. Mantém o foco no próprio usuário.
  setupBaseRoom(0);
  snprintf(motor.sala.m[1].st, sizeof motor.sala.m[1].st, "carregando");
  seedChat3();
  juntosui_shot_abrir_painel(0);
  fase = JF_RECONECTANDO;
  renderFrames(24, 0, 1, 0);
  capturaPlayer(19, vid);
  fase = JF_DENTRO;

  // P-20. Bia está em perfil infantil. O anfitrião selecionou a ação em Rafa.
  setupBaseRoom(0);
  snprintf(motor.sala.m[1].st, sizeof motor.sala.m[1].st, "carregando");
  motor.sala.m[2].infantil = 1;
  seedChat3();
  juntosui_shot_abrir_painel(0);
  renderFrames(12, 0, 1, 0);
  keyPress(SDLK_DOWN);
  keyPress(SDLK_RIGHT);
  renderFrames(16, 0, 1, 0);
  capturaPlayer(20, vid);

  // P-21 (vidro & solido): Perfil infantil -> Regua compacta 672x80 (so 5 reacoes, coracao #F34468) + chat filtrado
  setupBaseRoom(0);
  jsm_definir_infantil(&motor, 1);
  motor.sala.m[1].cel = 0; /* a prancha não mostra "pelo celular" no perfil infantil */
  snprintf(motor.sala.m[1].plat, sizeof motor.sala.m[1].plat, "lg");
  {
    JsEvento evR = {0}, evC = {0};
    evR.tipo = JSV_REACAO;
    snprintf(evR.quem, sizeof evR.quem, "nuvio:1");
    snprintf(evR.nome, sizeof evR.nome, "Rafa");
    snprintf(evR.k, sizeof evR.k, "coracao");
    juntosui_evento(&evR);
    evC.tipo = JSV_CHAT;
    snprintf(evC.quem, sizeof evC.quem, "nuvio:1");
    snprintf(evC.nome, sizeof evC.nome, "Rafa");
    snprintf(evC.txt, sizeof evC.txt, "Texto livre bloqueado no infantil");
    juntosui_evento(&evC);
  }
  juntosui_shot_ilha_aviso(0, NULL, NULL, 0);
  juntosui_shot_abrir_regua(0);
  renderFrames(24, 0, 1, 0);
  capturaPlayer(21, vid);

  // P-22. Demais participantes recebem o aviso do motor quando Rafa sai pela trava.
  setupBaseRoom(0);
  {
    JsEvento ev = {0};
    ev.tipo = JSV_AVISO;
    snprintf(ev.quem, sizeof ev.quem, "nuvio:1");
    snprintf(ev.nome, sizeof ev.nome, "Rafa");
    snprintf(ev.k, sizeof ev.k, "trava");
    juntosui_evento(&ev);
  }
  renderFrames(24, 0, 1, 0);
  assert(juntosui_shot_ilha_aviso_tipo() == F10_AVISO_TRAVA_SAIU);
  capturaPlayer(22, vid);

  // P-23 (vidro & solido): Trava parental T41b (540,276 . 840x529, 3 acoes de 66 px, thumbnail + Bruno)
  setupBaseRoom(0);
  juntos_sair_por_trava("tt11280740", 2, 4, "Bruno");
  juntosui_shot_trava_abrir();
  renderFrames(24, 0, 1, 0);
  capturaPlayer(23, vid);
  juntos_trava_limpar();
}

int main(int argc, char **argv) {
  const char *dados = getenv("NUVIO_DADOS");
  assert(dados && dados[0]);
  snprintf(outDir, sizeof outDir, "%s", argc > 1 ? argv[1] : "/dev/shm/f10-onda2-shots");
  const char *arte = getenv("NUVIO_F10_ARTE");
  snprintf(heroPath, sizeof heroPath, "%s", arte && arte[0] ? arte : "deploy/app/art/00.jpg");
  snprintf(detailPath, sizeof detailPath, "deploy/app/art/01.jpg");
  snprintf(posterPath, sizeof posterPath, "%s",
           getenv("NUVIO_F10_POSTER") ? getenv("NUVIO_F10_POSTER") : "deploy/app/art/02.jpg");

  writeFixtures(dados);
  writeAjustes(dados, 0, 1);
  dados_iniciar("deploy/app");
  perfis_carregar_ativo();
  ajustes_gemini_recarregar();
  plrilha_shot_hora(makeLocalTime(21, 20));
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
  win = SDL_CreateWindow("f10-shot-all", 0, 0, 64, 64, SDL_WINDOW_OPENGL | SDL_WINDOW_HIDDEN);
  assert(win != NULL);
  gl = SDL_GL_CreateContext(win);
  assert(gl != NULL);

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
  ponteiro_iniciar();
  {
    char artAbs[4096];
    if (realpath("deploy/app/art", artAbs)) gfx_icones_dir(artAbs);
  }

  heroTex = loadImageTex(heroPath);
  detailBgTex = loadImageTex(detailPath);
  assert(heroTex != 0 && detailBgTex != 0);

  // Warm textures
  setupBaseRoom(1);
  renderFrames(20, 0, 0, 0);

  // =========================================================================
  // 1. SALA / LOBBY (L-01, L-02, L-03, L-04, L-07, L-12, L-13)
  // =========================================================================

  // L-01 (vidro & solido)
  for (int m = 0; m < 2; m++) {
    int vid = (m == 0);
    ajustes_definir_vidro(vid);
    setupBaseRoom(1);
    refreshAuto12s();
    renderFrames(24, 0, 0, 0);
    captura(vid ? "f10-L-01-vidro.png" : "f10-L-01-solido.png");
  }

  // L-02 (vidro): Ajustes drawer
  ajustes_definir_vidro(1);
  setupBaseRoom(1);
  juntosui_shot_ajustes(0);
  refreshAuto12s();
  renderFrames(24, 0, 0, 0);
  captura("f10-L-02-vidro.png");

  // L-03 (solido): Ajustes with Arte de fundo ligado
  ajustes_definir_vidro(0);
  setupBaseRoom(1);
  juntosui_shot_arte_fundo(1);
  juntosui_shot_ajustes(5);
  refreshAuto12s();
  renderFrames(24, 0, 0, 0);
  captura("f10-L-03-solido.png");
  juntosui_shot_arte_fundo(0);

  // L-04 (vidro & solido): Sair desta sala para entrar em outra?
  for (int m = 0; m < 2; m++) {
    int vid = (m == 0);
    ajustes_definir_vidro(vid);
    setupBaseRoom(1);
    juntosui_shot_ajustes(-1);
    juntosui_shot_pergunta_entrar(0);
    renderFrames(24, 0, 0, 0);
    captura(vid ? "f10-L-04-vidro.png" : "f10-L-04-solido.png");
  }

  // L-05: foco no lugar de Rafa. O foco inicial está em Convidar.
  for (int vid = 1; vid >= 0; vid--) {
    ajustes_definir_vidro(vid);
    setupBaseRoom(1);
    keyPress(SDLK_LEFT);
    refreshAuto12s();
    renderFrames(24, 0, 0, 0);
    captura(vid ? "f10-L-05-vidro.png" : "f10-L-05-solido.png");
  }

  // L-06: convite pelo QR. L-08: convite pelo celular pareado.
  for (int vid = 1; vid >= 0; vid--) {
    ajustes_definir_vidro(vid);
    setupBaseRoom(1);
    keyPress(SDLK_RETURN);
    refreshAuto12s();
    renderFrames(24, 0, 0, 0);
    captura(vid ? "f10-L-06-vidro.png" : "f10-L-06-solido.png");
    setupBaseRoom(1);
    juntosui_shot_qr_estado(2, "Ana");
    keyPress(SDLK_RETURN);
    refreshAuto12s();
    renderFrames(24, 0, 0, 0);
    captura(vid ? "f10-L-08-vidro.png" : "f10-L-08-solido.png");
  }

  // L-09 a L-11: reconexão, queda e convidado sem fonte.
  for (int vid = 1; vid >= 0; vid--) {
    ajustes_definir_vidro(vid);
    setupBaseRoom(1);
    fase = JF_RECONECTANDO;
    refreshAuto12s();
    renderFrames(24, 0, 0, 0);
    captura(vid ? "f10-L-09-vidro.png" : "f10-L-09-solido.png");
    fase = JF_DENTRO;
    setupBaseRoom(1);
    lobbyCaiu = 1;
    renderFrames(24, 0, 0, 0);
    captura(vid ? "f10-L-10-vidro.png" : "f10-L-10-solido.png");
    lobbyCaiu = 0;
    setupBaseRoom(1);
    snprintf(motor.sala.m[1].st, sizeof motor.sala.m[1].st, "semfonte");
    motor.sala.autoMs = 0.0;
    renderFrames(24, 0, 0, 0);
    captura(vid ? "f10-L-11-vidro.png" : "f10-L-11-solido.png");
  }

  // L-07 (vidro): QR expirado (N04) + "Gerar outro" focado
  ajustes_definir_vidro(1);
  setupBaseRoom(1);
  juntosui_shot_qr_estado(1, "Ana");
  keyPress(SDLK_RETURN);
  refreshAuto12s();
  renderFrames(24, 0, 0, 0);
  captura("f10-L-07-vidro.png");

  // L-12 (vidro): T38b sem fonte nesta TV + "Escolher fonte"
  ajustes_definir_vidro(1);
  setupBaseRoom(1);
  snprintf(motor.sala.m[0].st, sizeof motor.sala.m[0].st, "semfonte");
  juntosui_fonte_diferente(JSF_NENHUMA, 0);
  renderFrames(24, 0, 0, 0);
  captura("f10-L-12-vidro.png");

  // L-13 (vidro & solido): Folha Fontes real (streams.c) + bloco da sala
  for (int m = 0; m < 2; m++) {
    int vid = (m == 0);
    ajustes_definir_vidro(vid);
    setupBaseRoom(1);
    snprintf(motor.sala.m[0].st, sizeof motor.sala.m[0].st, "semfonte");
    juntosui_shot_membro_disp(1, "Samsung · Tizen");
    seedStreamsForL13();
    stream_folha_abrir();
    renderFrames(26, 0, 0, 1);
    captura(vid ? "f10-L-13-vidro.png" : "f10-L-13-solido.png");
    {
      SDL_Event ev = {0};
      ev.type = SDL_KEYDOWN;
      ev.key.keysym.sym = SDLK_ESCAPE;
      stream_folha_evento(&ev);
    }
    renderFrames(8, 0, 0, 1);
  }

  // =========================================================================
  // 2. CONTAGEM / CINEMA (C-01, C-04)
  // =========================================================================

  // C-01 (vidro & solido): Contagem regressiva 3
  for (int m = 0; m < 2; m++) {
    int vid = (m == 0);
    ajustes_definir_vidro(vid);
    setupBaseRoom(1);
    snprintf(motor.sala.m[1].st, sizeof motor.sala.m[1].st, "pronto");
    motor.sala.rel.estado = JSE_TOCANDO;
    motor.sala.rel.t0 = jsr_servidor(&motor.rel, (double)fakeTick) + 3000.0;
    juntosui_shot_arte(heroPath);   /* a prancha usa a arte inteira, sem o recorte da sala */
    juntosui_shot_contagem(3);
    renderFrames(12, 0, 0, 0);
    captura(vid ? "f10-C-01-vidro.png" : "f10-C-01-solido.png");
    juntosui_shot_contagem(0);
  }

  // C-02 e C-03: os outros dois dígitos da contagem.
  for (int n = 2; n >= 1; n--) {
    for (int vid = 1; vid >= 0; vid--) {
      char nome[64];
      ajustes_definir_vidro(vid);
      setupBaseRoom(1);
      snprintf(motor.sala.m[1].st, sizeof motor.sala.m[1].st, "pronto");
      motor.sala.rel.estado = JSE_TOCANDO;
      motor.sala.rel.t0 = jsr_servidor(&motor.rel, (double)fakeTick) + 1000.0 * n;
      juntosui_shot_arte(heroPath);
      juntosui_shot_contagem(n);
      renderFrames(12, 0, 0, 0);
      snprintf(nome, sizeof nome, "f10-C-%02d-%s.png", 4 - n, vid ? "vidro" : "solido");
      captura(nome);
      juntosui_shot_contagem(0);
    }
  }

  // C-04 (vidro): O titulo comecou (Cinema)
  ajustes_definir_vidro(1);
  setupBaseRoom(1);
  snprintf(motor.sala.m[0].st, sizeof motor.sala.m[0].st, "tocando");
  snprintf(motor.sala.m[1].st, sizeof motor.sala.m[1].st, "tocando");
  motor.sala.rel.estado = JSE_TOCANDO;
  motor.sala.rel.t0 = jsr_servidor(&motor.rel, (double)fakeTick) - 5000.0;
  juntosui_shot_arte(heroPath);
  motor.prontoAnterior = 1;
  motor.playArmado = 0;
  juntosui_shot_cinema_frame(heroPath);
  renderFrames(28, 0, 0, 0);
  captura("f10-C-04-vidro.png");

  // =========================================================================
  // 3. PLAYER (P-01 a P-23 em Vidro e Sólido)
  // =========================================================================

  capturarPlayerPorTema(1);
  capturarPlayerPorTema(0);

  // =========================================================================
  // 4. DETALHE (D-01 T39) & MOVIMENTO REDUZIDO (F10-REDUZIDO)
  // =========================================================================

  // D-01 (vidro): T39 "Sala descartada" (1472,31 . 400x64) passivo sobre Detalhe F02 real
  ajustes_definir_vidro(1);
  juntosui_sala_fechou();
  temMotor = 0;
  fase = JF_OCIOSO;
  juntosui_shot_player(0);
  plrilha_shot_hora(makeLocalTime(21, 33));
  juntosui_shot_hora("21:33");
  juntosui_shot_perfil("A");
  {
    const CatItem *ci = cat_item(0);
    HomeItem hi = {0};
    hi.indice = 0;
    hi.rect = (GfxRect){ 0.0f, 0.0f, 1920.0f, 1080.0f };
    hi.arte = heroPath;
    hi.titulo = ci ? ci->titulo : "Ruptura";
    hi.genero = ci ? ci->genero : "Drama · Ficção científica";
    hi.meta = ci ? ci->meta : "2022 · Drama · Ficção · 16";
    detail_abrir(&hi);
    detail_selecionar_episodio(2, 2);
  }
  juntosui_shot_t39(1, 1.0f);
  renderFramesEx(28, detailBgTex, 0, 0, 1);
  captura("f10-D-01-vidro.png");
  juntosui_shot_t39(0, 0.0f);
  detail_fechar_seco();

  // F10-REDUZIDO (vidro): animacoesReduzidas=1 (120 ms opacidade pura, 0 zoom/deslocamento, foco #F2F7FC)
  writeAjustes(dados, 1, 1);
  assert(ajustes_animacoes_reduzidas_usuario() == 1);
  setupBaseRoom(1);
  refreshAuto12s();
  renderFrames(24, 0, 0, 0);
  captura("f10-REDUZIDO-vidro.png");

  tex_encerrar();
  txt_encerrar();
  gfx_encerrar();
  SDL_GL_DeleteContext(gl);
  SDL_DestroyWindow(win);
  IMG_Quit();
  SDL_Quit();
  printf("f10_shot_all: ALL %d CAPTURES 1920x1080 OK\n", shotCount);
  assert(shotCount == 15 + 2 * 8 + 2 * 23);
  return 0;
}
