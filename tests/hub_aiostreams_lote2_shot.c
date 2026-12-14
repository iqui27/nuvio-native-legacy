#include "aiostreamsui.h"
#include "aiopair.h"
#include "addonsui.h"
#include "addons.h"
#include "ajustes.h"
#include "fontefalha.h"
#include "linguas.h"
#include "catalogo.h"
#include "gfx.h"
#include "gl_compat.h"
#include "text.h"
#include "tex_cache.h"
#include <SDL2/SDL.h>
#include <SDL2/SDL_image.h>
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static GLuint fbo, colorTex;
static Uint32 shotTime;
#define SDL_GetTicks() shotTime
#include "../src/aiostreamsui.c"
#undef SDL_GetTicks
static unsigned char pixels[1920 * 1080 * 4];

static void savePng(const char *dir, const char *name) {
  glPixelStorei(GL_PACK_ALIGNMENT, 1);
  glReadPixels(0, 0, 1920, 1080, GL_RGBA, GL_UNSIGNED_BYTE, pixels);
  SDL_Surface *surf = SDL_CreateRGBSurfaceWithFormat(0, 1920, 1080, 32, SDL_PIXELFORMAT_RGBA32);
  assert(surf);
  for (int y = 0; y < 1080; y++) {
    memcpy((char *)surf->pixels + y * surf->pitch, pixels + (1079 - y) * 1920 * 4, 1920 * 4);
  }
  char path[4096];
  snprintf(path, sizeof path, "%s/%s.png", dir, name);
  assert(!IMG_SavePNG(surf, path));
  SDL_FreeSurface(surf);
  printf("PNG %s\n", path);
}

static void renderNow(Uint32 agora) {
  SDL_PumpEvents();
  txt_novo_quadro();
  tex_novo_quadro();
  tex_bombear(32);
  glBindFramebuffer(GL_FRAMEBUFFER, fbo);
  glViewport(0, 0, 1920, 1080);
  glClearColor(0.05f, 0.05f, 0.05f, 1.0f);
  glClear(GL_COLOR_BUFFER_BIT);
  gfx_novo_quadro();
  aioui_desenhar(agora);
}

static void renderAndPump(Uint32 agora) {
  for (int pass = 0; pass < 40; pass++) {
    renderNow(agora);
    int pend = 0;
    tex_estatisticas(NULL, &pend, NULL, NULL, NULL);
    if (pass >= 5 && pend == 0 && tex_n_falta == 0) break;
    SDL_Delay(15);
  }
}

static void capture(const char *dir, const char *id) {
  char path[4096];
  snprintf(path, sizeof path, "%s/ajustes.txt", getenv("NUVIO_DADOS"));
  FILE *file = fopen(path, "r");
  assert(file);
  char line[256];
  int ui = -1, text = -1;
  while (fgets(line, sizeof line, file)) {
    sscanf(line, "tamanhoUiLocal %d", &ui);
    sscanf(line, "escalaTextoLocal %d", &text);
  }
  fclose(file);
  assert(ui == 0 && ajustes_tamanho_ui() == 1.f);
  assert(text == 2 && ajustes_escala_texto() == 1.f);
  assert(ajustes_idioma() == IDIOMA_PT);
  assert(gfx_escala_ui_base() == 1.f && gfx_escala_txt() == 1.f);
  char name[128];
  snprintf(name, sizeof name, "%s/%s", ajustes_vidro() ? "vidro" : "solido", id);
  printf("%s 1920x1080 pt tamanhoUiLocal=%d ajustes_tamanho_ui=%.2f escalaTextoLocal=%d ajustes_escala_texto=%.2f ticks=%u reduced=%d\n",
         name, ui, ajustes_tamanho_ui(), text, ajustes_escala_texto(), shotTime, hubReduzido());
  renderAndPump(shotTime);
  savePng(dir, name);
}

static void fixture(int resources, int state) {
  static AioSnapshot s;
  s.valida = s.configurada = 1;
  s.http[1] = resources ? (state == 4 ? 503 : 200) : state == 5 ? 503 : 200;
  const char *presets = "{\"presets\":[{\"type\":\"Jackettio\"},{\"type\":\"Comet\",\"enabled\":true,\"options\":{\"mediaTypes\":[\"movie\",\"series\"],\"resources\":[\"stream\"]}},"
                        "{\"type\":\"SABnzbd Bridge\"},{\"type\":\"Example1\"},{\"type\":\"Example2\"},{\"type\":\"Example3\"}]}";
  AioHub1ShotCfg cfg = { .snap = &s, .userDataJson = resources ? presets : "{\"presets\":[{\"type\":\"Jackettio\"},{\"type\":\"SABnzbd Bridge\"}]}",
    .hostOverride = "aiostreams.elfhosted.com", .clockText = "21:20", .avatarInitial = "M" };
  aioui_shot_hub1(AIO_HUB1_SHOT_HX01, &cfg);
  subEditReset();
  freeStatusCat();
  shotTime = 1000;
  if (s.http[1] == 200 && (resources || state != 4)) {
    AioStatusCatalog *sc = calloc(1, sizeof *sc);
    assert(sc);
    editState.statusCat = sc;
    sc->loaded = 1;
    snprintf(sc->version, sizeof sc->version, "v2.4.0");
    const char *names[] = {"Torrentio", "Comet", "MediaFusion", "Jackettio", "Easynews++", "Newznab", "NZBHydra2", "SABnzbd Bridge", "Altmount", "NzbDAV", "News", "Torrentz Stream", "TorBox Search"};
    const char *desc[] = {"Fontes de torrents públicos, com resultados em cache quando há debrid configurado.",
      "Busca fontes em cache nos serviços debrid e em torrents públicos. Rápido para filmes e séries populares.",
      "torrent e usenet", "indexadores próprios", "conta Easynews", "indexador por URL", "agregador de indexadores", "baixa e transmite", "NNTP direto", "NZB", "NZB", "torrent público", "cache TorBox"};
    sc->nPresets = 64;
    for (int i = 0; i < sc->nPresets; i++) {
      AioMarketplacePreset *mp = &sc->presets[i];
      if (i < 13) snprintf(mp->name, sizeof mp->name, "%s", names[i]);
      else snprintf(mp->name, sizeof mp->name, "Add-on %d", i);
      if (i < 13) snprintf(mp->description, sizeof mp->description, "%s", desc[i]);
      if (state == 2 && (i == 1 || i == 2)) mp->description[0] = 0;
      if (i == 2 && state == 6) { snprintf(mp->name, sizeof mp->name, "Peerflix"); mp->disabled = 1; }
      if (i == 3 && state == 6) snprintf(mp->name, sizeof mp->name, "MediaFusion");
      if (i == 12) snprintf(mp->type, sizeof mp->type, "torrent-search");
      else snprintf(mp->type, sizeof mp->type, "%s", mp->name);
      const char *category = i < 4 ? "Fontes" : i < 11 ? "Usenet" : i == 11 ? "Fontes" : i < 21 ? "Debrid" : i < 27 ? "Legendas" : i < 53 ? "Fontes" : "Outros";
      snprintf(mp->category, sizeof mp->category, "%s", category);
      mp->builtin = i == 0;
      mp->nResources = resources && i == 1 ? 4 : 1;
      for (int j = 0; j < mp->nResources; j++) snprintf(mp->supportedResources[j], sizeof mp->supportedResources[j], "%s", resourceIds[j]);
      mp->nOptions = 1;
      AioPresetOption *opt = &mp->options[0];
      snprintf(opt->id, sizeof opt->id, "mediaTypes");
      opt->nChoices = i == 1 ? 3 : 2;
      for (int j = 0; j < opt->nChoices; j++) snprintf(opt->choices[j], sizeof opt->choices[j], "%s", mediaIds[j]);
      const char *services[] = {"Real-Debrid", "TorBox", "AllDebrid", "Premiumize", "Offcloud", "PikPak", "Seedr"};
      mp->nServices = i == 0 ? 3 : i == 1 ? 7 : 0;
      for (int j = 0; j < mp->nServices; j++) snprintf(mp->supportedServices[j], sizeof mp->supportedServices[j], "%s", services[j]);
    }
  }
  if (resources) {
    if (state != 2) assert(editSetRawPath("presets.1.options.resources", state == 4 ? "[\"stream\",\"catalog\"]" : "[\"stream\",\"meta\"]"));
    openSub(SUB_FONTES_PRESET_DET, 1, 1);
    foco = 6;
    acao();
    assert(subModo == SUB_PRESET_RESOURCES);
    foco = state == 1 ? 3 : state == 2 ? 1 : state == 3 ? 5 : 2;
  } else {
    openSub(SUB_FONTES_MARKETPLACE, 0, 0);
    if (state == 1) foco = 1;
    if (state == 2 || state == 3) {
      marketInput(state == 2 ? "torr" : "xyzflix", shotTime - 150);
      marketUpdate(shotTime);
      assert(market.visible.count == (state == 2 ? 3 : 0));
    }
    if (state == 4) pendente = 1;
    if (state == 6) foco = 2;
    if (state == 7) { foco = MARKET_CHIPS; marketSelect(3, 0); }
  }
}
int main(int argc, char **argv) {
  assert(argc == 3);
  const char *outDir = argv[1];

  SDL_SetHint("SDL_MAC_BACKGROUND_APP", "1");
  assert(!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER));
  IMG_Init(IMG_INIT_PNG | IMG_INIT_JPG);
#if defined(__APPLE__)
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 1);
#else
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_ES);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 0);
#endif
  SDL_Window *w = SDL_CreateWindow("AIOStreams HUB2", 0, 0, 64, 64, SDL_WINDOW_OPENGL | SDL_WINDOW_HIDDEN);
  assert(w);
  assert(SDL_GL_CreateContext(w));
  glGenTextures(1, &colorTex);
  glBindTexture(GL_TEXTURE_2D, colorTex);
  glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, 1920, 1080, 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL);
  glGenFramebuffers(1, &fbo);
  glBindFramebuffer(GL_FRAMEBUFFER, fbo);
  glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, colorTex, 0);
  assert(glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE);
  glViewport(0, 0, 1920, 1080);
  gfx_tamanho_alvo(1920, 1080);
  assert(gfx_iniciar());
  assert(txt_iniciar("deploy/app", 1));
  assert(tex_iniciar(32));
  char arte[4096];
  assert(realpath("deploy/app/art", arte));
  gfx_icones_dir(arte);
  aioui_arte(arte);
  ajustes_dir(getenv("NUVIO_DADOS"));
  ajustes_iniciar();
  gfx_escala_ui_definir(ajustes_tamanho_ui());
  gfx_escala_txt_definir(ajustes_escala_texto());
  {
    FonteFiltroConfig ff = {0};
    ff.maxGB = 40;
    fontefalha_filtro_definir(&ff);
  }
  ling_local_legenda("pt");
  ling_local_legenda2("en");
  setenv("NUVIO_SHOT_VIDRO_FOSCO", "1", 1);
  ajustes_teste_vidro_env();
  assert(ajustes_vidro_fosco());

  int checkpoint = !strcmp(argv[2], "checkpoint");
  for (int g = 0; g <= 1; g++) {
    ajustes_definir_vidro(g);
    assert(!!ajustes_vidro() == g);
    for (int resources = 0; resources <= 1; resources++) {
      int total = checkpoint ? 1 : resources ? 4 : 7;
      for (int state = 1; state <= total; state++) {
        fixture(resources, state);
        char id[64];
        snprintf(id, sizeof id, "H%c-%02d", resources ? 'R' : 'M', state);
        capture(outDir, id);
      }
    }
    if (checkpoint) continue;
    for (int mv = 3; mv <= 4; mv++) for (int red = 0; red <= 1; red++) {
      fixture(mv == 3, 1);
      hubShotCfg.reducedMotion = red;
      if (mv == 3) acao();
      else { foco = MARKET_CHIPS; marketSelect(3, shotTime); }
      int duration = red ? 120 : mv == 3 ? 180 : 240;
      const char *frame[] = {"inicio", "meio", "fim"};
      for (int step = 0; step < 3; step++) {
        shotTime = 1000 + step * duration / 2;
        char id[64];
        snprintf(id, sizeof id, "MV-%02d-%s-%s", mv, red ? "reduzido" : "normal", frame[step]);
        capture(outDir, id);
      }
    }
  }
  return 0;
}
