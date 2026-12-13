// Paridade visual FBO GLES2 1920x1080 da otimizacao A3 (Home M6: arte do hero
// + veus lateral/base em passada unica opaca sem blend e sem discard).
//
// Verifica:
//   1. Chave runtime NUVIO_OPT_OFF / /tmp/nuvio-opt-off (padrao ON; off com
//      "a3" ou "all"; outros tokens nao desligam a3).
//   2. Paridade FBO 1920x1080 direta (GFX_COR + GFX_ARTE_M6 + m6_hero_veus vs
//      gfx_hero_m6) em dither = {0, 1, 2} x leve = {0, 1} com textura de
//      gradiente sintetico e arte fotografica local.
//   3. Pipeline completo da Home M6 (pt, sem credenciais):
//      - Moderna Solido (A3 OFF vs ON): economia de 3 passadas de tela cheia +
//        paridade de pixels;
//      - Moderna Vidro (A3 OFF vs ON): paridade incluindo blur do vidro;
//      - Moderna Solido dither OFF (uDither = 0): max delta <= 1/255;
//      - Padrao Solido (h=528 nao-tela-cheia): fundo preservado + paridade;
//      - Crossfade de hero (meio da transicao): fallback limpo para caminho
//        legado (GFX_HERO_M6 == 0) + 0/255 bit-a-bit.
//   4. Opcional: grava PNGs 1920x1080 (pt, sem credenciais) quando um
//      diretorio de saida e passado em argv[1].
#include <assert.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <SDL2/SDL.h>
#include <SDL2/SDL_image.h>
#include "gl_compat.h"
#include "addons.h"
#include "ajustes.h"
#include "anim.h"
#include "artehero.h"
#include "catalogo.h"
#include "corviva.h"
#include "dados.h"
#include "fileiras.h"
#include "gfx.h"
#include "home.h"
#include "homefil.h"
#include "homem6.h"
#include "idiomacod.h"
#include "ilha.h"
#include "layout.h"
#include "menu.h"
#include "nv_tokens.h"
#include "posterprov.h"
#include "tex_cache.h"
#include "text.h"

#define W 1920
#define H 1080

typedef struct {
  int maxDiff;
  int maxAlphaDiff;
  int maxX, maxY;
  unsigned char offPx[4], onPx[4];
  double meanDiff;
  double pctGt0;
  double pctGt1;
  double pctGt2;
  double pctGt3;
} DiffStats;

static DiffStats comparaBuffers(const unsigned char *a, const unsigned char *b, int w, int h) {
  DiffStats s = { 0 };
  long long sum = 0;
  long long gt0 = 0, gt1 = 0, gt2 = 0, gt3 = 0;
  const long long nPix = (long long)w * (long long)h;
  for (long long i = 0; i < nPix; i++) {
    int md = 0;
    for (int c = 0; c < 3; c++) {
      int d = (int)a[i * 4 + c] - (int)b[i * 4 + c];
      if (d < 0) d = -d;
      sum += d;
      if (d > md) md = d;
    }
    int da = (int)a[i * 4 + 3] - (int)b[i * 4 + 3];
    if (da < 0) da = -da;
    if (da > s.maxAlphaDiff) s.maxAlphaDiff = da;
    if (md > s.maxDiff) {
      s.maxDiff = md;
      s.maxX = (int)(i % w);
      s.maxY = (int)(i / w);
      memcpy(s.offPx, a + i * 4, 4);
      memcpy(s.onPx, b + i * 4, 4);
    }
    if (md > 0) gt0++;
    if (md > 1) gt1++;
    if (md > 2) gt2++;
    if (md > 3) gt3++;
  }
  s.meanDiff = (double)sum / (double)(nPix * 3);
  s.pctGt0 = 100.0 * (double)gt0 / (double)nPix;
  s.pctGt1 = 100.0 * (double)gt1 / (double)nPix;
  s.pctGt2 = 100.0 * (double)gt2 / (double)nPix;
  s.pctGt3 = 100.0 * (double)gt3 / (double)nPix;
  return s;
}

static void lerFbo(unsigned char *dst) {
  glReadPixels(0, 0, W, H, GL_RGBA, GL_UNSIGNED_BYTE, dst);
}

static void salvarPng(const char *path, const unsigned char *rgba) {
  if (!path || !path[0]) return;
  SDL_Surface *surf = SDL_CreateRGBSurfaceWithFormat(0, W, H, 32, SDL_PIXELFORMAT_RGBA32);
  assert(surf != NULL);
  for (int y = 0; y < H; y++) {
    unsigned char *lin = (unsigned char *)surf->pixels + y * surf->pitch;
    memcpy(lin, rgba + (size_t)(H - 1 - y) * W * 4, W * 4);
    for (int x = 0; x < W; x++) lin[x * 4 + 3] = 255;
  }
  assert(IMG_SavePNG(surf, path) == 0);
  SDL_FreeSurface(surf);
}

static GLuint criarTexturaGradiente(void) {
  const int tw = 512, th = 288;
  unsigned char *px = malloc((size_t)tw * th * 4);
  assert(px != NULL);
  for (int y = 0; y < th; y++) {
    for (int x = 0; x < tw; x++) {
      int i = (y * tw + x) * 4;
      int bx = (x * 255) / (tw - 1);
      int by = (y * 255) / (th - 1);
      int faixa = ((x / 32) ^ (y / 32)) & 1;
      px[i + 0] = (unsigned char)bx;
      px[i + 1] = (unsigned char)((by * 3 + (faixa ? 64 : 16)) / 4);
      px[i + 2] = (unsigned char)(255 - (bx + by) / 2);
      px[i + 3] = 255;
    }
  }
  GLuint t = 0;
  glGenTextures(1, &t);
  glBindTexture(GL_TEXTURE_2D, t);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
  glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, tw, th, 0, GL_RGBA, GL_UNSIGNED_BYTE, px);
  free(px);
  return t;
}

static GLuint carregarTexturaArquivo(const char *path, float *aspOut) {
  SDL_Surface *raw = IMG_Load(path);
  assert(raw != NULL);
  SDL_Surface *rgba = SDL_ConvertSurfaceFormat(raw, SDL_PIXELFORMAT_RGBA32, 0);
  SDL_FreeSurface(raw);
  assert(rgba != NULL);
  if (aspOut) *aspOut = (float)rgba->w / (float)rgba->h;
  GLuint t = 0;
  glGenTextures(1, &t);
  glBindTexture(GL_TEXTURE_2D, t);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
  glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, rgba->w, rgba->h, 0,
               GL_RGBA, GL_UNSIGNED_BYTE, rgba->pixels);
  SDL_FreeSurface(rgba);
  return t;
}

static void testarChaveRuntime(void) {
  unsetenv("NUVIO_OPT_OFF");
  if (getenv("NV_TEST_OPT_FILE")) unlink("/tmp/nuvio-opt-off");
  assert(gfx_opt_a3_ativo() == 1);

  setenv("NUVIO_OPT_OFF", "a3", 1);
  assert(gfx_opt_a3_ativo() == 0);
  setenv("NUVIO_OPT_OFF", "A3", 1);
  assert(gfx_opt_a3_ativo() == 0);
  setenv("NUVIO_OPT_OFF", "a1,a2,a3", 1);
  assert(gfx_opt_a3_ativo() == 0);
  setenv("NUVIO_OPT_OFF", "all", 1);
  assert(gfx_opt_a3_ativo() == 0);
  setenv("NUVIO_OPT_OFF", "a1,a2,a5,a30", 1);
  assert(gfx_opt_a3_ativo() == 1);
  unsetenv("NUVIO_OPT_OFF");
  assert(gfx_opt_a3_ativo() == 1);

  if (getenv("NV_TEST_OPT_FILE")) {
    FILE *f = fopen("/tmp/nuvio-opt-off", "w");
    assert(f != NULL);
    fputs("a1 a3\n", f);
    fclose(f);
    assert(gfx_opt_a3_ativo() == 0);

    f = fopen("/tmp/nuvio-opt-off", "w");
    assert(f != NULL);
    fputs("a1,a2\n", f);
    fclose(f);
    assert(gfx_opt_a3_ativo() == 1);

    f = fopen("/tmp/nuvio-opt-off", "w");
    assert(f != NULL);
    fputs("all\n", f);
    fclose(f);
    assert(gfx_opt_a3_ativo() == 0);

    unlink("/tmp/nuvio-opt-off");
    assert(gfx_opt_a3_ativo() == 1);
  }
  printf("[a3] runtime toggle checks: PASS\n");
}

static void gravarAjustes(const char *dirDados, int layout, int vidro, int suavizarDither) {
  char cam[700];
  snprintf(cam, sizeof cam, "%s/ajustes.txt", dirDados);
  FILE *a = fopen(cam, "w");
  assert(a != NULL);
  fprintf(a,
          "idioma %d\n"
          "trailerHero 1\n"
          "homeLayoutLocal %d\n"
          "modernSidebar 0\n"
          "menuTopoLocal 1\n"
          "vidroLocal %d\n"
          "socialLocal 1\n"
          "heroSectionEnabled 0\n"
          "animacoes 0\n"
          "itensFileiraLocal 2\n"
          "relogioTelaLocal 1\n"
          "selected_theme 6\n"
          "suavizarDegradesLocal %d\n"
          "escalaTextoLocal 2\n"
          "escalaTextoVersaoLocal 1\n"
          "performanceAutoVersaoLocal 1\n"
          "vidroOpacVersaoLocal 1\n",
          IDIOMA_PT, layout, vidro ? 0 : 1, suavizarDither);
  fclose(a);
  ajustes_dir(dirDados);
  ajustes_definir_vidro(vidro ? 1 : 0);
  assert(ajustes_vidro() == (vidro ? 1 : 0));
  gfx_escala_txt_definir(ajustes_escala_texto());
  artehero_fundo_addon(ajustes_fundo_addon());
  posterprov_preferir_addon(ajustes_poster_addon());
}

static void testarParidadeDireta(const char *dirDados, GLuint tex, float asp, const char *nome,
                                 unsigned char *bufOff, unsigned char *bufOn) {
  const GfxRect tela = { 0.0f, 0.0f, NV_TELA_W, NV_TELA_H };
  const int ditherVals[3] = { 2, 0, 1 }; // 2 -> uDither=0, 0 -> uDither=1 (Auto), 1 -> uDither=2 (Forte)
  // Tolerancia de arredondamento documentada:
  // - uDither=0: 2 passadas de blend 8-bit UNORM vs 1 mistura float -> <= 2/255
  // - uDither=1 (Auto): 2 passadas de nv_dither (com alpha noise 2*n) vs 1 -> <= 4/255
  // - uDither=2 (Forte): amplitude dobrada -> <= 6/255
  const int ditherTol[3]  = { 2, 4, 6 };

  for (int di = 0; di < 3; di++) {
    gravarAjustes(dirDados, HOME_LAYOUT_MODERNA, 0, ditherVals[di]);
    const float amp = ajustes_suavizar_degrades();
    for (int leve = 0; leve <= 1; leve++) {
      gfx_definir_efeitos_leves(leve);

      // A3 OFF: base GFX_COR + GFX_ARTE_M6 + m6_hero_veus (2x GFX_GRAD4)
      setenv("NUVIO_OPT_OFF", "a2,a3", 1);
      gfx_novo_quadro();
      gfx_sem_recorte();
      glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
      glClear(GL_COLOR_BUFFER_BIT);
      gfx_cor(tela, 0.0f, GFX_TOK_RGB(NV_C_BG_NEUTRAL), 1.0f);
      gfx_arte_cover(tela, tex, asp, 0.0f, 0, 1.0f);
      m6_hero_veus(tela);
      lerFbo(bufOff);
      assert(gfx_fill_modo[GFX_HERO_M6] == 0.0);
      assert(gfx_fill_modo[GFX_ARTE_M6] >= 0.99);
      assert(gfx_fill_modo[GFX_GRAD4] >= 1.99);

      // A3 ON: passada unica opaca GFX_HERO_M6
      unsetenv("NUVIO_OPT_OFF");
      gfx_novo_quadro();
      gfx_sem_recorte();
      glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
      glClear(GL_COLOR_BUFFER_BIT);
      assert(gfx_hero_m6(tela, tex, asp, NV_C_BG_NEUTRAL) == 1);
      lerFbo(bufOn);
      assert(gfx_fill_modo[GFX_HERO_M6] >= 0.99);
      assert(gfx_fill_modo[GFX_COR] == 0.0);
      assert(gfx_fill_modo[GFX_ARTE_M6] == 0.0);
      assert(gfx_fill_modo[GFX_GRAD4] == 0.0);

      DiffStats ds = comparaBuffers(bufOff, bufOn, W, H);
      printf("[a3] direct %-8s dither=%.0f leve=%d: maxDiff=%d@(%d,%d) off=(%u,%u,%u,%u) on=(%u,%u,%u,%u) maxAlpha=%d mean=%.4f >0=%.2f%% >1=%.2f%% >2=%.2f%% >3=%.2f%%\n",
             nome, amp, leve, ds.maxDiff, ds.maxX, ds.maxY,
             ds.offPx[0], ds.offPx[1], ds.offPx[2], ds.offPx[3],
             ds.onPx[0], ds.onPx[1], ds.onPx[2], ds.onPx[3],
             ds.maxAlphaDiff, ds.meanDiff,
             ds.pctGt0, ds.pctGt1, ds.pctGt2, ds.pctGt3);
      fflush(stdout);
      assert(ds.maxAlphaDiff == 0);
      assert(ds.maxDiff <= ditherTol[di]);
      assert(ds.meanDiff < (amp == 0.0f ? 0.30 : 0.80));
    }
  }
  gfx_definir_efeitos_leves(0);
}

static void popularCatalogoPt(void) {
  static const struct {
    const char *imdb, *titulo, *tipo, *genero, *meta, *sinopse;
    int nota;
    int artIdx;
  } ITENS[] = {
    { "tt15239678", "Duna: Parte Dois", "movie", "Filme · Ficcao cientifica", "2024 · 2 h 46",
      "Paul Atreides se une a Chani e aos Fremen em uma jornada de vinganca contra os conspiradores que destruiram sua familia.", 85, 0 },
    { "tt15398776", "Oppenheimer", "movie", "Filme · Drama · Historia", "2023 · 3 h 01",
      "A historia do fisico J. Robert Oppenheimer e seu papel decisivo no desenvolvimento do Projeto Manhattan.", 83, 1 },
    { "tt0816692", "Interestelar", "movie", "Filme · Ficcao cientifica", "2014 · 2 h 49",
      "Uma equipe de exploradores viaja atraves de um buraco de minhoca no espaco para garantir a sobrevivencia da humanidade.", 87, 2 },
    { "tt2543164", "A Chegada", "movie", "Filme · Ficcao cientifica", "2016 · 1 h 56",
      "Uma linguista e recrutada para decifrar a comunicacao de visitantes extraterrestres apos doze naves pousarem na Terra.", 79, 3 },
    { "tt1856101", "Blade Runner 2049", "movie", "Filme · Ficcao cientifica", "2017 · 2 h 44",
      "Um jovem agente descobre um segredo enterrado ha decadas que pode mergulhar o que resta da sociedade no caos.", 80, 4 },
    { "tt13238346", "Vidas Passadas", "movie", "Filme · Drama · Romance", "2023 · 1 h 46",
      "Dois amigos de infancia profundamente conectados se reencontram em Nova York duas decadas depois.", 78, 5 },
    { "tt1877830", "Batman", "movie", "Filme · Acao · Crime", "2022 · 2 h 56",
      "Apos dois anos patrulhando as ruas de Gotham, Bruce Wayne investiga uma serie de crimes ligados a corrupcao da cidade.", 78, 6 },
    { "tt9253284", "Andor", "series", "Serie · Ficcao cientifica", "2022 · 2 temporadas",
      "A jornada de Cassian Andor em uma era marcada pelo perigo, intriga e o nascimento da Rebeliao contra o Imperio.", 84, 7 },
    { "tt11280740", "Ruptura", "series", "Serie · Suspense · Drama", "2022 · 2 temporadas",
      "Funcionarios de uma empresa tem suas memorias cirurgicamente divididas entre a vida profissional e a vida pessoal.", 87, 8 },
    { "tt0110912", "Pulp Fiction", "movie", "Filme · Crime · Drama", "1994 · 2 h 34",
      "As vidas de dois assassinos, um boxeador e um casal de assaltantes se entrelacam em historias de violencia e redencao.", 89, 9 },
  };
  const int n = (int)(sizeof ITENS / sizeof *ITENS);
  static CatItem itens[32];
  static CatFileira fils[2];
  memset(itens, 0, sizeof itens);
  memset(fils, 0, sizeof fils);
  int total = 0;
  snprintf(fils[0].chave, sizeof fils[0].chave, "destaques");
  snprintf(fils[0].titulo, sizeof fils[0].titulo, "Em alta");
  snprintf(fils[0].tipo, sizeof fils[0].tipo, "movie");
  snprintf(fils[0].base, sizeof fils[0].base, "https://addon.invalid/x");
  snprintf(fils[0].catId, sizeof fils[0].catId, "destaques");
  fils[0].ini = total;
  fils[0].n = n;
  for (int i = 0; i < n; i++) {
    CatItem *it = &itens[total + i];
    snprintf(it->imdb, sizeof it->imdb, "%s", ITENS[i].imdb);
    snprintf(it->titulo, sizeof it->titulo, "%s", ITENS[i].titulo);
    snprintf(it->tipo, sizeof it->tipo, "%s", ITENS[i].tipo);
    snprintf(it->genero, sizeof it->genero, "%s", ITENS[i].genero);
    snprintf(it->meta, sizeof it->meta, "%s", ITENS[i].meta);
    snprintf(it->sinopse, sizeof it->sinopse, "%s", ITENS[i].sinopse);
    snprintf(it->poster, sizeof it->poster, "deploy/app/art/poster/%02d.jpg", ITENS[i].artIdx);
    snprintf(it->backdrop, sizeof it->backdrop, "deploy/app/art/%02d.jpg", ITENS[i].artIdx);
    snprintf(it->backdropCatalogo, sizeof it->backdropCatalogo, "%s", it->backdrop);
    snprintf(it->logo, sizeof it->logo, "deploy/app/art/logo/%02d.png", ITENS[i].artIdx);
    it->nota = ITENS[i].nota;
  }
  total += n;

  snprintf(fils[1].chave, sizeof fils[1].chave, "ficcao");
  snprintf(fils[1].titulo, sizeof fils[1].titulo, "Ficcao cientifica");
  snprintf(fils[1].tipo, sizeof fils[1].tipo, "movie");
  snprintf(fils[1].base, sizeof fils[1].base, "https://addon.invalid/x");
  snprintf(fils[1].catId, sizeof fils[1].catId, "ficcao");
  fils[1].ini = total;
  fils[1].n = n;
  for (int i = 0; i < n; i++) {
    int src = (i + 3) % n;
    itens[total + i] = itens[src];
    snprintf(itens[total + i].imdb, sizeof itens[total + i].imdb, "tt900%04d", i);
  }
  total += n;
  cat_definir_tudo(itens, total, fils, 2);
}

static void renderizarQuadroHome(float dt, Uint32 agora) {
  SDL_PumpEvents();
  tex_bombear(16);
  home_atualizar(dt, agora);
  corviva_quadro(dt, ajustes_cor_viva(), ajustes_cor_logo(), ajustes_animacoes_reduzidas());
  menu_pilula_mostrar(1.0f);
  menu_atualizar(dt, agora);
  txt_novo_quadro();
  tex_novo_quadro();
  gfx_novo_quadro();
  gfx_ambiente_preparar();
  glClearColor(NV_COR_FUNDO_R, NV_COR_FUNDO_G, NV_COR_FUNDO_B, 1.0f);
  glClear(GL_COLOR_BUFFER_BIT);
  gfx_ambiente(1.0f);
  home_desenhar(agora);
  menu_desenhar(agora);
  home_holofote_desenhar(agora);
  ilha_relogio_visivel(0);
  ilha_desenhar(agora);
}

static void prepararHome(const char *dirDados, int layout, int vidro, int suavizarDither, Uint32 *agora) {
  gravarAjustes(dirDados, layout, vidro, suavizarDither);
  popularCatalogoPt();
  home_teste_carrossel_parado(1);
  home_abrir_sessao();
  home_ir_topo();
  home_focar_titulo(0);
  gfx_vidro_sujar();
  for (int i = 0; i < 40; i++) {
    *agora += 16;
    renderizarQuadroHome(1.0f / 60.0f, *agora);
  }
}

static void aquecerCatalogo(const char *dirDados) {
  Uint32 agora = 1000;
  prepararHome(dirDados, HOME_LAYOUT_MODERNA, 1, 0, &agora);
  // Garante todas as artes locais da fixture (backdrops, logos, posters) ja em GPU
  // antes de comparar A3 OFF vs A3 ON, evitando variacao de decode assincrono.
  for (int passo = 0; passo < 120; passo++) {
    int faltam = 0;
    for (int i = 0; i < 10; i++) {
      char pBg[64], pLogo[64], pPos[64];
      snprintf(pBg, sizeof pBg, "deploy/app/art/%02d.jpg", i);
      snprintf(pLogo, sizeof pLogo, "deploy/app/art/logo/%02d.png", i);
      snprintf(pPos, sizeof pPos, "deploy/app/art/poster/%02d.jpg", i);
      if (!tex_obter_hero(pBg)) faltam++;
      if (!tex_obter_logo_larg(pLogo, 520.0f)) faltam++;
      if (!tex_obter_larg(pPos, 300.0f)) faltam++;
    }
    tex_bombear(32);
    if (!faltam) break;
    SDL_Delay(10);
  }
}

static void enviarTecla(SDL_Keycode key) {
  SDL_Event e;
  memset(&e, 0, sizeof e);
  e.type = SDL_KEYDOWN;
  e.key.keysym.sym = key;
  home_evento(&e);
  e.type = SDL_KEYUP;
  home_evento(&e);
}

static void testarNavegacao(const char *dirDados, const char *saidaDir, unsigned char *buf, int rica) {
  Uint32 agora = rica ? 30000 : 20000;
  if (rica) {
    assert(fil_definir_tipo("destaques", FIL_TIPO_RICO));
    assert(fil_definir_tipo("ficcao", FIL_TIPO_RICO));
  }
  prepararHome(dirDados, HOME_LAYOUT_DINAMICA, 0, 0, &agora);
  const SDL_Keycode teclas[] = {SDLK_DOWN, SDLK_DOWN, SDLK_RIGHT, SDLK_LEFT, SDLK_RIGHT, SDLK_LEFT, SDLK_UP};
  const int etapas = rica ? (int)(sizeof teclas / sizeof teclas[0]) : 3;
  unsigned sombrasLargas = 0;
  for (int etapa = 0; etapa < etapas; etapa++) {
    enviarTecla(teclas[etapa]);
    for (int quadro = 0; quadro < 48; quadro++) {
      const int corteAnterior = gfx_cortar_invisiveis;
      const int sombraAnterior = gfx_sombra_larga;
      agora += 16;
      renderizarQuadroHome(1.0f / 60.0f, agora);
      printf("[C9] %s etapa=%d quadro=%d fill=%.6f gpu=%.6f rects=%d mist=%.6f",
             rica ? "rica" : "home", etapa, quadro, gfx_fill, gfx_fill_gpu, gfx_n_rect, gfx_fill_gpu_mist);
      for (int modo = 0; modo < GFX_NMODOS; modo++)
        if (gfx_fill_modo[modo] >= .01) printf(" %d=%.3f", modo, gfx_fill_modo[modo]);
      puts("");
      assert(gfx_fill <= 2.5);
      assert(gfx_fill_gpu <= 2.5);
      assert(gfx_cortar_invisiveis == corteAnterior);
      assert(gfx_sombra_larga == sombraAnterior);
      if (rica) {
        assert(gfx_shot_sombras_cx > 0);
        assert(gfx_shot_sombras_largas == gfx_shot_sombras_cx);
        assert(!gfx_shot_corte_ativo);
        sombrasLargas += gfx_shot_sombras_largas;
      }
      if (rica && (etapa == 0 || etapa == 6) && (quadro == 39 || quadro == 47))
        assert(gfx_n_rect <= 258);
      if (rica && quadro == 47) {
        GfxRect ancora;
        const M6Medida *medida = m6_medida(M6_RICO);
        assert(!strcmp(home_fileira_focada(), etapa == 0 || etapa == 6 ? "destaques" : "ficcao"));
        assert(home_coluna_focada() == (etapa == 2 || etapa == 4));
        assert(home_ancora_foco(&ancora));
        assert(fabsf(ancora.w - medida->fw) < 0.01f && fabsf(ancora.h - medida->fh) < 0.01f);
      }
      if (saidaDir && *saidaDir && (quadro == 5 || quadro == 47 || (rica && etapa == 1 && quadro == 10) ||
                                    (rica && etapa == 6 && quadro >= 6 && quadro <= 8))) {
        char nome[768];
        snprintf(nome, sizeof nome, "%s/%s-%d-%d.png", saidaDir, rica ? "rica" : "dinamica", etapa, quadro);
        lerFbo(buf);
        salvarPng(nome, buf);
      }
    }
  }
  if (rica) printf("[a3] sombras largas=%u em %d quadros sem descarte\n", sombrasLargas, etapas * 48);
}

static void testarTextoSnapshot(unsigned char *bufOff, unsigned char *bufOn) {
  const int corteAnterior = gfx_cortar_invisiveis;
  const GfxRect limites = {210, 320, 60, 60};
  const GfxGlifoQuad glifo = {limites.x, limites.y, limites.w, limites.h, 0, 0, 1, 1};
  GLuint atlas = criarTexturaGradiente();
  assert(gfx_snap_iniciar(W, H));
  for (int corte = 0; corte <= 1; corte++) {
    gfx_snap_comecar();
    assert(gfx_snap_ativo());
    glViewport(120, 0, W, H);
    gfx_sem_recorte();
    glClearColor(0, 0, 0, 1);
    glClear(GL_COLOR_BUFFER_BIT);
    gfx_recorte(300.65f, 300.25f, 200.8f, 200.65f);
    gfx_cortar_invisiveis = corte;
    const int textos = gfx_n_text;
    assert(gfx_texto_lote(atlas, &glifo, 1, limites, 1, 1, 1, 1));
    lerFbo(corte ? bufOn : bufOff);
    assert(gfx_n_text == textos + 1);
    gfx_sem_recorte();
    gfx_snap_terminar();
  }
  int visiveis = 0;
  for (int pixel = 0; pixel < W * H; pixel++)
    if (bufOff[4 * pixel] || bufOff[4 * pixel + 1] || bufOff[4 * pixel + 2]) visiveis++;
  assert(visiveis > 0);
  assert(memcmp(bufOff, bufOn, (size_t)W * H * 4) == 0);
  gfx_cortar_invisiveis = corteAnterior;
  gfx_snap_encerrar();
  glDeleteTextures(1, &atlas);
}

static void testarFocoRico(void) {
  M6Cartao cartao = {.estilo = M6_RICO, .r = {111, 563, 296, 394},
                     .arte = criarTexturaGradiente(), .arteAsp = 16.0f / 9.0f, .alfa = 1.0f};
  for (int quadro = 0; quadro <= 48; quadro++) {
    if (quadro) cartao.f = anim_mola(cartao.f, 1.0f, 1.0f / 60.0f, NV_MOLA_FOCO);
    if (quadro != 0 && quadro != 6 && quadro != 48) continue;
    gfx_novo_quadro();
    gfx_sem_recorte();
    m6_cartao(&cartao);
    printf("[C9] rico quadro=%d foco=%.10f grad=%.6f\n", quadro, cartao.f, gfx_fill_modo[GFX_GRAD4]);
    assert(gfx_fill_modo[GFX_ARTE_M6] > 0);
    assert((gfx_fill_modo[GFX_GRAD4] > 0) == (quadro == 6));
  }
  glDeleteTextures(1, &cartao.arte);
}

static void testarCenaHome(const char *dirDados, const char *saidaDir, const char *nome,
                           int layout, int vidro, int suavizarDither, int esperarTelaCheia,
                           unsigned char *bufOff, unsigned char *bufOn) {
  Uint32 agora = 10000;
  double fillCorOff = 0, fillArteOff = 0, fillGradOff = 0, fillHeroOff = 0;
  double fillCorOn = 0, fillArteOn = 0, fillGradOn = 0, fillHeroOn = 0;
  int cheiasOff = 0, cheiasOn = 0;

  // A3 OFF
  setenv("NUVIO_OPT_OFF", "a2,a3", 1);
  prepararHome(dirDados, layout, vidro, suavizarDither, &agora);
  agora += 16;
  renderizarQuadroHome(1.0f / 60.0f, agora);
  lerFbo(bufOff);
  fillCorOff  = gfx_fill_modo[GFX_COR];
  fillArteOff = gfx_fill_modo[GFX_ARTE_M6];
  fillGradOff = gfx_fill_modo[GFX_GRAD4];
  fillHeroOff = gfx_fill_modo[GFX_HERO_M6];
  cheiasOff   = gfx_n_cheio;

  // A3 ON
  setenv("NUVIO_OPT_OFF", "a2", 1);
  agora = 10000;
  prepararHome(dirDados, layout, vidro, suavizarDither, &agora);
  agora += 16;
  renderizarQuadroHome(1.0f / 60.0f, agora);
  lerFbo(bufOn);
  fillCorOn  = gfx_fill_modo[GFX_COR];
  fillArteOn = gfx_fill_modo[GFX_ARTE_M6];
  fillGradOn = gfx_fill_modo[GFX_GRAD4];
  fillHeroOn = gfx_fill_modo[GFX_HERO_M6];
  cheiasOn   = gfx_n_cheio;
  const double fillVidroOn = gfx_fill_modo[GFX_VIDRO];
  if (vidro) assert(fillVidroOn > 0.0);
  else assert(fillVidroOn == 0.0);

  DiffStats ds = comparaBuffers(bufOff, bufOn, W, H);
  printf("[a3] home %-22s: maxDiff=%d maxAlpha=%d mean=%.4f >0=%.2f%% >1=%.2f%% >2=%.2f%% | "
         "fill OFF(cor=%.2f arte=%.2f grad4=%.2f heroM6=%.2f cheias=%d) -> "
         "ON(cor=%.2f arte=%.2f grad4=%.2f heroM6=%.2f vidro=%.3f cheias=%d)\n",
         nome, ds.maxDiff, ds.maxAlphaDiff, ds.meanDiff, ds.pctGt0, ds.pctGt1, ds.pctGt2,
         fillCorOff, fillArteOff, fillGradOff, fillHeroOff, cheiasOff,
         fillCorOn, fillArteOn, fillGradOn, fillHeroOn, fillVidroOn, cheiasOn);
  fflush(stdout);

  assert(fillHeroOff == 0.0);
  if (esperarTelaCheia) {
    assert(fillHeroOn >= 0.99);
    assert(fillCorOff - fillCorOn >= 0.99);
    assert(fillArteOff - fillArteOn >= 0.99);
    assert(fillGradOff - fillGradOn >= 1.99);
    assert(cheiasOff - cheiasOn >= 3);
  } else {
    // M6 Padrao: hero 1920x528 (~0.489 tela); fundo GFX_COR permanece desenhado.
    assert(fillHeroOn >= 0.45 && fillHeroOn <= 0.55);
    assert(fabs(fillCorOff - fillCorOn) < 0.01);
    assert(fillArteOff - fillArteOn >= 0.45);
    assert(fillGradOff - fillGradOn >= 0.90);
  }

  const float amp = ajustes_suavizar_degrades();
  assert(ds.maxAlphaDiff == 0);
  assert(ds.maxDiff <= (amp == 0.0f ? 2 : 4));
  assert(ds.meanDiff < (amp == 0.0f ? 0.30 : 0.70));

  if (saidaDir && saidaDir[0]) {
    char pOff[768], pOn[768];
    snprintf(pOff, sizeof pOff, "%s/%s_a3_off.png", saidaDir, nome);
    snprintf(pOn, sizeof pOn, "%s/%s_a3_on.png", saidaDir, nome);
    salvarPng(pOff, bufOff);
    salvarPng(pOn, bufOn);
  }
}

static void testarCrossfadeHome(const char *dirDados, const char *saidaDir, int vidro,
                                const char *nome, unsigned char *bufOff, unsigned char *bufOn) {
  double fillHeroOn = 0.0, fillArteOn = 0.0, fillGradOn = 0.0;
  Uint32 agora = 10000;

  // A3 OFF: entra, muda para o segundo titulo e captura no meio do crossfade (~96ms / 220ms).
  setenv("NUVIO_OPT_OFF", "a2,a3", 1);
  prepararHome(dirDados, HOME_LAYOUT_MODERNA, vidro, 0, &agora);
  enviarTecla(SDLK_RIGHT);
  for (int i = 0; i < 6; i++) {
    agora += 16;
    renderizarQuadroHome(1.0f / 60.0f, agora);
  }
  lerFbo(bufOff);

  // A3 ON: exatamente a mesma sequencia -> deve cair no caminho legado de crossfade.
  const double fillArteOff = gfx_fill_modo[GFX_ARTE_M6];
  setenv("NUVIO_OPT_OFF", "a2", 1);
  agora = 10000;
  prepararHome(dirDados, HOME_LAYOUT_MODERNA, vidro, 0, &agora);
  enviarTecla(SDLK_RIGHT);
  for (int i = 0; i < 6; i++) {
    agora += 16;
    renderizarQuadroHome(1.0f / 60.0f, agora);
  }
  lerFbo(bufOn);
  fillHeroOn = gfx_fill_modo[GFX_HERO_M6];
  fillArteOn = gfx_fill_modo[GFX_ARTE_M6];
  fillGradOn = gfx_fill_modo[GFX_GRAD4];
  const double fillVidroOn = gfx_fill_modo[GFX_VIDRO];
  if (vidro) assert(fillVidroOn > 0.0);
  else assert(fillVidroOn == 0.0);

  DiffStats ds = comparaBuffers(bufOff, bufOn, W, H);
  const size_t idx = ((size_t)ds.maxY * W + (size_t)ds.maxX) * 4u;
  printf("[a3] crossfade %-17s: maxDiff=%d@(%d,%d) off=(%u,%u,%u,%u) on=(%u,%u,%u,%u) "
         "maxAlpha=%d mean=%.4f >0=%.2f%% | ON(heroM6=%.2f arte=%.2f grad4=%.2f vidro=%.3f)\n",
         nome, ds.maxDiff, ds.maxX, ds.maxY,
         bufOff[idx], bufOff[idx + 1], bufOff[idx + 2], bufOff[idx + 3],
         bufOn[idx], bufOn[idx + 1], bufOn[idx + 2], bufOn[idx + 3],
         ds.maxAlphaDiff, ds.meanDiff, ds.pctGt0,
         fillHeroOn, fillArteOn, fillGradOn, fillVidroOn);
  fflush(stdout);

  // Durante crossfade ativo, A3 cai no caminho padrao (sem GFX_HERO_M6) e produz
  // frame identico (em Vidro, a borda do blur reduzido com folga=0 pode amostrar
  // 1 texel residual do quadro estavel anterior com <= 1/255 e media ~0).
  assert(fillHeroOn == 0.0);
  assert(fillArteOn >= 0.99 && fillArteOn < 1.50);
  assert(fabs(fillArteOn - fillArteOff) < 0.001);
  assert(fillGradOn >= 1.99);
  assert(ds.maxAlphaDiff == 0);
  assert(ds.maxDiff <= (vidro ? 1 : 0));
  assert(ds.meanDiff < 0.001);

  if (saidaDir && saidaDir[0]) {
    char pOff[768], pOn[768];
    snprintf(pOff, sizeof pOff, "%s/%s_a3_off.png", saidaDir, nome);
    snprintf(pOn, sizeof pOn, "%s/%s_a3_on.png", saidaDir, nome);
    salvarPng(pOff, bufOff);
    salvarPng(pOn, bufOn);
  }
}

int main(int argc, char **argv) {
  const char *saidaDir = argc > 1 ? argv[1] : "";
  char cache[700];

  dados_iniciar("deploy/app/art");
  const char *dirDados = dados_dir();
  assert(dirDados && dirDados[0]);

  testarChaveRuntime();

  assert(SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER) == 0);
  IMG_Init(IMG_INIT_PNG | IMG_INIT_JPG);
#ifdef NV_LINUX_DESKTOP
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_ES);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 0);
  SDL_GL_SetAttribute(SDL_GL_ALPHA_SIZE, 8);
#else
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 1);
#endif
  SDL_Window *janela = SDL_CreateWindow("Nuvio: A3 FBO Parity",
                                        SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
                                        W, H, SDL_WINDOW_OPENGL | SDL_WINDOW_SHOWN);
  assert(janela != NULL);
  SDL_GLContext gl = SDL_GL_CreateContext(janela);
  assert(gl != NULL);
  SDL_GL_SetSwapInterval(0);

  // FBO GLES2 explicito 1920x1080 RGBA8
  GLuint fbo = 0, fboTex = 0;
  glGenTextures(1, &fboTex);
  glBindTexture(GL_TEXTURE_2D, fboTex);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
  glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, W, H, 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL);
  glGenFramebuffers(1, &fbo);
  glBindFramebuffer(GL_FRAMEBUFFER, fbo);
  glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, fboTex, 0);
  assert(glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE);

  glViewport(0, 0, W, H);
  gfx_tamanho_alvo(W, H);
  assert(gfx_iniciar());
  assert(txt_iniciar("deploy/app", 1));
  tex_iniciar(256);
  gfx_borrao_iniciar(480, 270);
  artehero_definir_falhou(tex_falhou);
  snprintf(cache, sizeof cache, "%s/cache", dirDados);
  tex_cache_dir(cache);
  gfx_icones_dir("deploy/app/art");
  gravarAjustes(dirDados, HOME_LAYOUT_MODERNA, 0, 0);
  menu_iniciar();
  assert(home_iniciar("deploy/app/art"));
  AddonRemoto addon = { .nome = "Fixture", .url = "http://127.0.0.1:1/manifest.json", .ativo = 1 };
  assert(addons_definir_lista(&addon, 1));

  unsigned char *bufOff = malloc((size_t)W * H * 4);
  unsigned char *bufOn  = malloc((size_t)W * H * 4);
  assert(bufOff && bufOn);

  GLuint texGrad = criarTexturaGradiente();
  float fotoAsp = 16.0f / 9.0f;
  GLuint texFoto = carregarTexturaArquivo("deploy/app/art/00.jpg", &fotoAsp);

  testarParidadeDireta(dirDados, texGrad, 16.0f / 9.0f, "grad", bufOff, bufOn);
  testarParidadeDireta(dirDados, texFoto, fotoAsp, "foto", bufOff, bufOn);

  const GfxRect luz = {-200, -200, 2320, 1480};
  for (int passo = 0; passo <= 4; passo++) {
    const float atual = .21f * passo / 4.0f;
    const float anterior = (.21f - atual) / (1.0f - atual);
    gfx_novo_quadro();
    gfx_sem_recorte();
    gfx_cor((GfxRect){0, 0, W, H}, 0, GFX_TOK_RGB(NV_C_BG_NEUTRAL), 1);
    gfx_arte_cover(luz, texFoto, fotoAsp, 0, 0, anterior);
    gfx_arte_cover(luz, texGrad, 1.2f, 0, 0, atual);
    lerFbo(bufOff);
    gfx_novo_quadro();
    assert(gfx_luz_m6(luz, (GfxArteM6){texGrad, 1.2f, atual},
                      (GfxArteM6){texFoto, fotoAsp, anterior}, (GfxArteM6){0}, 0, NULL, 0));
    lerFbo(bufOn);
    DiffStats delta = comparaBuffers(bufOff, bufOn, W, H);
    printf("[C9] luz passo=%d fill=%.3f gpu=%.3f rects=%d maxDiff=%d\n",
           passo, gfx_fill, gfx_fill_gpu, gfx_n_rect, delta.maxDiff);
    assert(delta.maxDiff <= 2 && delta.maxAlphaDiff == 0);
    assert(gfx_fill <= 1.001 && gfx_n_rect == 1);
  }

  // Modo 62 desligado via gfx_modos_desligados deve recusar passe unico e cair no fallback.
  gfx_modos_desligados = 1ull << (unsigned)GFX_HERO_M6;
  assert(gfx_hero_m6((GfxRect){0, 0, (float)W, (float)H}, texGrad, 16.0f / 9.0f, NV_C_BG_NEUTRAL) == 0);
  gfx_modos_desligados = 0;

  glDeleteTextures(1, &texGrad);
  glDeleteTextures(1, &texFoto);

  aquecerCatalogo(dirDados);
  testarCenaHome(dirDados, saidaDir, "m6_moderna_solido", HOME_LAYOUT_MODERNA, 0, 0, 1, bufOff, bufOn);
  testarCenaHome(dirDados, saidaDir, "m6_moderna_vidro", HOME_LAYOUT_MODERNA, 1, 0, 1, bufOff, bufOn);
  testarCenaHome(dirDados, "", "m6_moderna_dither_off", HOME_LAYOUT_MODERNA, 0, 2, 1, bufOff, bufOn);
  testarCenaHome(dirDados, "", "m6_padrao_solido", HOME_LAYOUT_PADRAO, 0, 0, 0, bufOff, bufOn);
  testarCrossfadeHome(dirDados, saidaDir, 1, "m6_moderna_crossfade_vidro", bufOff, bufOn);
  testarCrossfadeHome(dirDados, saidaDir, 0, "m6_moderna_crossfade_solido", bufOff, bufOn);
  unsetenv("NUVIO_OPT_OFF");
  testarNavegacao(dirDados, saidaDir, bufOn, 0);
  testarNavegacao(dirDados, saidaDir, bufOn, 1);
  testarFocoRico();
  testarTextoSnapshot(bufOff, bufOn);

  free(bufOff);
  free(bufOn);
  glBindFramebuffer(GL_FRAMEBUFFER, 0);
  glDeleteFramebuffers(1, &fbo);
  glDeleteTextures(1, &fboTex);
  tex_encerrar();
  txt_encerrar();
  gfx_encerrar();
  SDL_GL_DeleteContext(gl);
  SDL_DestroyWindow(janela);
  SDL_Quit();
  printf("[a3] ALL FBO 1920x1080 PARITY CHECKS: PASS\n");
  return 0;
}
