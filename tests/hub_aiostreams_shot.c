// Offline 1920x1080 GLES2 screenshots (Vidro & Solido) across HUB-1..4 + MV-REDUZIDO.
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
static char sFullUserDataJson[32768];
static unsigned char pixels[1920 * 1080 * 4];

static void savePng(const char *dir, const char *name) {
  glFinish();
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
    renderNow(agora + (Uint32)(pass * 15));
    int pend = 0;
    tex_estatisticas(NULL, &pend, NULL, NULL, NULL);
    if (pass >= 5 && pend == 0 && tex_n_falta == 0) break;
    SDL_Delay(15);
  }
}

static void seedSearchCatalog(void) {
  static CatItem items[3];
  memset(items, 0, sizeof items);
  snprintf(items[0].imdb, sizeof items[0].imdb, "tt31510819");
  snprintf(items[0].titulo, sizeof items[0].titulo, "MobLand");
  snprintf(items[0].tipo, sizeof items[0].tipo, "series");
  snprintf(items[0].meta, sizeof items[0].meta, "2025 · 2 temporadas");

  snprintf(items[1].imdb, sizeof items[1].imdb, "tt31510820");
  snprintf(items[1].titulo, sizeof items[1].titulo, "MobLand: The Movie");
  snprintf(items[1].tipo, sizeof items[1].tipo, "movie");
  snprintf(items[1].meta, sizeof items[1].meta, "2025");

  snprintf(items[2].imdb, sizeof items[2].imdb, "tt0189999");
  snprintf(items[2].titulo, sizeof items[2].titulo, "Mob Land (1999)");
  snprintf(items[2].tipo, sizeof items[2].tipo, "series");
  snprintf(items[2].meta, sizeof items[2].meta, "1999");
  cat_definir(items, 3);
}

static void buildFullFixture(AioSnapshot *s) {
  memset(s, 0, sizeof *s);
  aio_manifesto(s,
    "{\"id\":\"aiostreams.elfhosted\",\"name\":\"AIOStreams\",\"version\":\"2.4.0\","
    "\"resources\":[\"stream\",\"catalog\",\"subtitles\",\"meta\"],"
    "\"catalogs\":[{\"id\":\"cinemeta.movies\",\"name\":\"Filmes populares\",\"type\":\"movie\"},"
    "{\"id\":\"tmdb.series\",\"name\":\"Séries em alta\",\"type\":\"series\"},"
    "{\"id\":\"kitsu.anime\",\"name\":\"Anime da temporada\",\"type\":\"anime\"},"
    "{\"id\":\"mediafusion.4k\",\"name\":\"Lançamentos 4K\",\"type\":\"movie\"},"
    "{\"id\":\"trakt.eps\",\"name\":\"Novos episódios\",\"type\":\"series\"}]}");
  aio_configuracao(s,
    "{\"data\":{\"userData\":{\"services\":[{\"id\":\"Real-Debrid\",\"enabled\":true},{\"id\":\"TorBox\",\"enabled\":true}],"
    "\"presets\":[{\"type\":\"Torrentio\",\"enabled\":true},{\"type\":\"Comet\",\"enabled\":true},{\"type\":\"Easynews++\",\"enabled\":false}],"
    "\"requiredResolutions\":[\"2160p\",\"1080p\"],\"excludedResolutions\":[\"480p\"],"
    "\"requiredSeederRange\":[10,10000],\"preferredLanguages\":[\"Portuguese\",\"English\"],"
    "\"excludeCached\":false,\"excludeUncached\":true,"
    "\"sortCriteria\":{\"global\":[{\"key\":\"cached\"},{\"key\":\"resolution\"}]},"
    "\"formatter\":{\"id\":\"aiostreams\"}}}}");
  FILE *fixture = fopen("tests/fixtures/aiostreams-full.json", "rb");
  if (fixture) {
    char full[65536];
    size_t n = fread(full, 1, sizeof full - 1, fixture);
    fclose(fixture);
    full[n] = 0;
    aio_configuracao(s, full);
    const char *udKey = strstr(full, "\"userData\":");
    if (udKey) {
      const char *brace = strchr(udKey + 11, '{');
      if (brace) {
        int depth = 0, inStr = 0, esc = 0;
        const char *q = brace;
        for (; *q; q++) {
          if (esc) { esc = 0; continue; }
          if (*q == '\\' && inStr) { esc = 1; continue; }
          if (*q == '"') { inStr = !inStr; continue; }
          if (inStr) continue;
          if (*q == '{') depth++;
          else if (*q == '}') {
            if (--depth == 0) { q++; break; }
          }
        }
        size_t ulen = (size_t)(q - brace);
        if (depth == 0 && ulen > 2 && ulen < sizeof sFullUserDataJson) {
          memcpy(sFullUserDataJson, brace, ulen);
          sFullUserDataJson[ulen] = 0;
        }
      }
    }
  }
  aio_status(s, "{\"success\":true,\"data\":{\"version\":\"2.4.0\",\"channel\":\"stable\",\"settings\":{\"searchApiDisabled\":false}}}");
  aio_search(s,
    "{\"success\":true,\"data\":{\"statistics\":[{\"title\":\"Torrentio\",\"description\":\"14 fontes · em cache\"},"
    "{\"title\":\"Comet\",\"description\":\"8 fontes · em cache\"},"
    "{\"title\":\"MediaFusion\",\"description\":\"2 fontes · 58 GB REMUX\"}],"
    "\"errors\":[{\"title\":\"Jacketio\",\"description\":\"tempo esgotado (2,9 s)\"}],\"filtered\":6}}");
  aio_resultados(s,
    "{\"streams\":["
    "{\"name\":\"Torrentio · 2160p HDR · 14 GB\",\"url\":\"https://example.invalid/v1\",\"streamData\":{\"cached\":true,\"addon\":\"Torrentio\",\"parsedFile\":{\"resolution\":\"2160p\"}}},"
    "{\"name\":\"Comet · 1080p · 4 GB\",\"url\":\"https://example.invalid/v2\",\"streamData\":{\"cached\":true,\"addon\":\"Comet\",\"parsedFile\":{\"resolution\":\"1080p\"}}}"
    "]}");
  aio_legendas(s,
    "{\"subtitles\":["
    "{\"lang\":\"por\",\"name\":\"Português\",\"forced\":false,\"sdh\":false},"
    "{\"lang\":\"eng\",\"name\":\"English\",\"forced\":false,\"sdh\":true}"
    "]}");

  s->valida = 1;
  s->configurada = 1;
  snprintf(s->versao, sizeof s->versao, "v2.4.0");
  snprintf(s->versaoInstancia, sizeof s->versaoInstancia, "v2.4.0");
  snprintf(s->canal, sizeof s->canal, "estável");
  snprintf(s->host, sizeof s->host, "aiostreams.elfhosted.com");

  s->catalogos = 5;
  s->catalogTotal = 11;
  s->catalogOmitted = 1;
  const char *cIds[5] = {"cinemeta.movies", "tmdb.series", "kitsu.anime", "mediafusion.4k", "trakt.eps"};
  const char *cNames[5] = {"Filmes populares", "Séries em alta", "Anime da temporada", "Lançamentos 4K", "Novos episódios"};
  const char *cTypes[5] = {"movie", "series", "anime", "movie", "series"};
  for (int i = 0; i < 5; i++) {
    snprintf(s->catalogo[i].id, sizeof s->catalogo[i].id, "%s", cIds[i]);
    snprintf(s->catalogo[i].nome, sizeof s->catalogo[i].nome, "%s", cNames[i]);
    snprintf(s->catalogo[i].tipo, sizeof s->catalogo[i].tipo, "%s", cTypes[i]);
  }

  s->addons = 5;
  snprintf(s->addon[0].nome, sizeof s->addon[0].nome, "Torrentio"); s->addon[0].ativo = 1; s->addon[0].legenda = 0;
  snprintf(s->addon[1].nome, sizeof s->addon[1].nome, "Comet"); s->addon[1].ativo = 1; s->addon[1].legenda = 0;
  snprintf(s->addon[2].nome, sizeof s->addon[2].nome, "Easynews++"); s->addon[2].ativo = 0; s->addon[2].legenda = 0;
  snprintf(s->addon[3].nome, sizeof s->addon[3].nome, "OpenSubtitles v3 Plus"); s->addon[3].ativo = 1; s->addon[3].legenda = 1;
  snprintf(s->addon[4].nome, sizeof s->addon[4].nome, "SubDL"); s->addon[4].ativo = 1; s->addon[4].legenda = 1;

  s->servicos = 2;
  snprintf(s->servico[0].nome, sizeof s->servico[0].nome, "Real-Debrid"); s->servico[0].ativo = 1;
  snprintf(s->servico[1].nome, sizeof s->servico[1].nome, "TorBox"); s->servico[1].ativo = 1;

  s->detalhes = 14;
  s->links = 2;
  s->estatisticas = 24;
  s->playable = 18;
  s->erros = 2;
  s->proxyEnabled = 1;
  s->http[0] = 200; s->ms[0] = 212;
  s->http[1] = 200; s->ms[1] = 180;
  s->http[2] = 200; s->ms[2] = 420;
  s->http[3] = 200; s->ms[3] = 1420;
  s->http[4] = 200; s->ms[4] = 340;
  s->http[5] = 504; s->ms[5] = 2900;
}

int main(int argc, char **argv) {
  assert(argc == 2);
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
  SDL_Window *w = SDL_CreateWindow("AIOStreams HUB Shots", 0, 0, 64, 64, SDL_WINDOW_OPENGL | SDL_WINDOW_HIDDEN);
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
  if (getenv("HUB_SHOT_DISCRETO") && !ajustes_foco_estilo()) ajustes_foco_estilo_trocar();   // "Estilo do foco"
  gfx_escala_txt_definir(1.0f);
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

  seedSearchCatalog();
  static AioSnapshot sFull;
  buildFullFixture(&sFull);

  /* Pump backdrop + logo async textures before capturing */
  aioui_shot(5, &sFull);
  for (int i = 0; i < 20; i++) {
    renderNow(SDL_GetTicks());
    SDL_Delay(15);
  }

  typedef struct {
    int specId;
    const char *slug;
    int vidro;   /* 1 = capture -vidro */
    int solido;  /* 1 = capture -solido */
    int reduced; /* 1 = reducedMotion */
  } ShotCase;

  const ShotCase cases[] = {
    { AIO_HUB_SHOT_HV01,        "HV-01",       1, 1, 0 },
    { AIO_HUB_SHOT_HW01,        "HW-01",       1, 0, 0 },
    { AIO_HUB_SHOT_HM01,        "HM-01",       1, 1, 0 },
    { AIO_HUB_SHOT_HM03,        "HM-03",       1, 0, 0 },
    { AIO_HUB_SHOT_HM07,        "HM-07",       1, 1, 0 },
    { AIO_HUB_SHOT_HR01,        "HR-01",       1, 1, 0 },
    { AIO_HUB_SHOT_HR02,        "HR-02",       1, 0, 0 },
    { AIO_HUB_SHOT_HS01,        "HS-01",       1, 0, 0 },
    { AIO_HUB_SHOT_HS02,        "HS-02",       1, 1, 0 },
    { AIO_HUB_SHOT_HS05,        "HS-05",       1, 0, 0 },
    { AIO_HUB_SHOT_HF01,        "HF-01",       1, 0, 0 },
    { AIO_HUB_SHOT_HF02,        "HF-02",       0, 1, 0 },
    { AIO_HUB_SHOT_HF03,        "HF-03",       1, 0, 0 },
    { AIO_HUB_SHOT_HF06,        "HF-06",       1, 0, 0 },
    { AIO_HUB_SHOT_HT01,        "HT-01",       1, 1, 0 },
    { AIO_HUB_SHOT_HT02,        "HT-02",       1, 0, 0 },
    { AIO_HUB_SHOT_HT04,        "HT-04",       1, 0, 0 },
    { AIO_HUB_SHOT_HT06,        "HT-06",       1, 0, 0 },
    { AIO_HUB_SHOT_HP02,        "HP-02",       1, 1, 0 },
    { AIO_HUB_SHOT_HP06,        "HP-06",       1, 0, 0 },
    { AIO_HUB_SHOT_MV_REDUZIDO, "MV-REDUZIDO", 1, 0, 1 },
    { AIO_HUB_SHOT_LEVE_LINHA,    "LEVE-LINHA",    1, 1, 0 },
    { AIO_HUB_SHOT_LEVE_PERGUNTA, "LEVE-PERGUNTA", 1, 1, 0 },
    { AIO_HUB_SHOT_SEM_LOGIN,     "SEM-LOGIN",     1, 1, 0 },
    { AIO_HUB_SHOT_ENVIO_FALHOU,  "ENVIO-FALHOU",  1, 1, 0 },
  };

  int totalSaved = 0;
  for (size_t i = 0; i < sizeof cases / sizeof cases[0]; i++) {
    for (int g = 1; g >= 0; g--) {
      if (g == 1 && !cases[i].vidro) continue;
      if (g == 0 && !cases[i].solido) continue;
      ajustes_definir_vidro(g);
      AioHub1ShotCfg cfg = {
        .snap = &sFull,
        .userDataJson = sFullUserDataJson[0] ? sFullUserDataJson : NULL,
        .hostOverride = "aiostreams.elfhosted.com",
        .foco = 0,
        .clockText = "21:20",
        .avatarInitial = "M",
        .reducedMotion = cases[i].reduced
      };
      aioui_shot_hub(cases[i].specId, &cfg);
      renderAndPump(SDL_GetTicks());
      char outName[128];
      snprintf(outName, sizeof outName, "%s-%s", cases[i].slug, g ? "vidro" : "solido");
      savePng(outDir, outName);
      totalSaved++;
    }
  }
  printf("hub_aiostreams_shot: %d PNGs 1920x1080 gerados em %s\n", totalSaved, outDir);
  return 0;
}
