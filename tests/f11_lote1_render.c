#define _DEFAULT_SOURCE
#include "catalogo.h"
#include "player.h"
#include "ajustes.h"
#include "central.h"
#include "plrilha.h"
#include "cenas.h"
#include "marcacena.h"
#include "estatvivoui.h"
#include "perfis.h"
#include "pausacom.h"
#include "extras.h"
#include "dados.h"
#include "seekr.h"
#include "intro.h"
#include "parental.h"
#include "artehero.h"
#include "descoberta.h"
#include "layout.h"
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

extern void gpun_definir_nivel(int nivel);

enum { W = 1920, H = 1080 };
static Uint32 mockNow = 200000u;
static GLuint texBackdrop = 0;
static char bdPath[1024] = "";
static const char *arte;
static GLuint texStrip[3] = { 0, 0, 0 };
static GLuint texCap[5] = { 0, 0, 0, 0, 0 };
static MkvCap capsFixture[5] = {
  { 0.0,    "Abertura" },
  { 310.0,  "O elevador" },
  { 754.0,  "Refinamento de Macrodados" },
  { 1420.0, "Bem-estar" },
  { 2180.0, "Contingência" },
};

static int fxSeekrEstado(void) { return SEEKR_PRONTO; }
static int fxSeekrTemChave(void) { return 1; }
static void fxSeekrPedir(const char *id, int t, int e, long d) { (void)id; (void)t; (void)e; (void)d; }
static int fxSeekrQuadros(double pos, int n, GLuint *t, double *cue) {
  for (int i = 0; i < n; i++) {
    int slot = (n == 1) ? 1 : (i < 3 ? i : 2);
    t[i] = texStrip[slot];
    if (cue) cue[i] = (n == 1) ? pos : pos + (i - 1) * 15.0;
  }
  return 1;
}
static int fxSeekrVelho(void) { return 0; }
static int fxSeekrCapQuadros(const int *idx, int n, GLuint *t) {
  for (int i = 0; i < n; i++) {
    int k = idx[i];
    t[i] = (k >= 0 && k < 5) ? texCap[k] : 0;
  }
  return 1;
}
static void fxIntroPedirIds(const char *imdb, long tmdb, int t, int e, double da, double dp) {
  (void)imdb; (void)tmdb; (void)t; (void)e; (void)da; (void)dp;
}
static void fxIntroPedirIdsMap(const char *imdb, long tmdb, int t, int e, int it, int ie, double da, double dp) {
  (void)imdb; (void)tmdb; (void)t; (void)e; (void)it; (void)ie; (void)da; (void)dp;
}
static void fxParentalPedir(const char *imdb) { (void)imdb; }
static void fxDescEpisodios(int idxItem, int temporada) {
  (void)idxItem; (void)temporada;
}
static void fxDescEpisodiosGarantir(int idxItem) { (void)idxItem; }
static void fxSeekrPedirFonte(const SeekrFonte *f) { (void)f; }
static void fxSeekprobeIniciar(const char *u, const char *h) { (void)u; (void)h; }
// P3 usa artehero diretamente. Sem logo local, exiba o título em texto e
// dispense o pedido virtual ao TMDB para manter as capturas offline.
static int fxArteRemota(const char *url) { return strstr(url, "://") != NULL; }
static void fxArteheroLogoIni(const CatItem *item) { (void)item; }
static const char *fxArteheroLogo(const CatItem *item) { return item && item->logo[0] ? item->logo : NULL; }
static const char *fxArteheroDestaque(const CatItem *item, int fonte, int dif) {
  (void)item; (void)fonte; (void)dif; return NULL;
}
#define SDL_GetTicks() mockNow
#define seekr_estado fxSeekrEstado
#define seekr_tem_chave fxSeekrTemChave
#define seekr_pedir fxSeekrPedir
#define seekr_pedir_fonte fxSeekrPedirFonte
#define seekprobe_iniciar fxSeekprobeIniciar
#define seekr_quadros fxSeekrQuadros
#define seekr_quadro_velho fxSeekrVelho
#define seekr_capitulo_quadros fxSeekrCapQuadros
#define intro_pedir_ids fxIntroPedirIds
#define intro_pedir_ids_mapeados fxIntroPedirIdsMap
#define parental_pedir fxParentalPedir
#define desc_episodios fxDescEpisodios
#define desc_episodios_garantir fxDescEpisodiosGarantir
#define artehero_logo_sessao_iniciar fxArteheroLogoIni
#define artehero_logo_sessao fxArteheroLogo
#define artehero_url_destaque fxArteheroDestaque
#include "../src/player.c"
#undef SDL_GetTicks
#undef seekr_estado
#undef seekr_tem_chave
#undef seekr_pedir
#undef seekr_pedir_fonte
#undef seekprobe_iniciar
#undef seekr_quadros
#undef seekr_quadro_velho
#undef seekr_capitulo_quadros
#undef intro_pedir_ids
#undef intro_pedir_ids_mapeados
#undef parental_pedir
#undef desc_episodios
#undef desc_episodios_garantir
#undef artehero_logo_sessao_iniciar
#undef artehero_logo_sessao
#undef artehero_url_destaque

static GLuint makeSceneTex(int tw, int th, int variant, const char *savePath) {
  unsigned char *px = malloc((size_t)tw * (size_t)th * 4u);
  assert(px != NULL);
  // Opcional: a mesma arte local das pranchas, sem redistribuir imagens no repo.
  if (arte) {
    char caminho[1024];
    if (variant) snprintf(caminho, sizeof caminho, "%s/images/f11/sev-cap%d.jpg", arte, variant);
    else snprintf(caminho, sizeof caminho, "%s/componentes2.lib-assets-2/f01/severance-hero.jpg", arte);
    SDL_Surface *src = IMG_Load(caminho);
    SDL_Surface *dst = SDL_CreateRGBSurfaceWithFormatFrom(px, tw, th, 32, tw * 4, SDL_PIXELFORMAT_RGBA32);
    assert(src && dst && SDL_BlitScaled(src, NULL, dst, NULL) == 0);
    SDL_FreeSurface(dst);
    SDL_FreeSurface(src);
  } else {
  float cx = (variant % 3 == 0) ? 0.50f : (variant % 3 == 1 ? 0.38f : 0.62f);
  float warmHue = (variant == 1 || variant == 5) ? 1.0f : 0.0f;
  for (int y = 0; y < th; y++) {
    float v = (float)y / (float)(th - 1);
    for (int x = 0; x < tw; x++) {
      float u = (float)x / (float)(tw - 1);
      float dx = u - cx;
      float dy = v - 0.42f;
      // Clean Lumon-like cool teal architectural corridor + warm highlight lamps
      float r = 14.0f + 22.0f * (1.0f - v) + warmHue * 65.0f * expf(-12.0f * (dx * dx + dy * dy));
      float g = 34.0f + 46.0f * (1.0f - v) + 42.0f * expf(-9.0f * dx * dx);
      float b = 48.0f + 64.0f * (1.0f - v) + 52.0f * expf(-7.0f * dx * dx);
      // Perspective corridor lines + ceiling light ribs
      if (v < 0.36f && fmodf(v * 22.0f, 1.0f) < 0.32f && fabsf(dx) < (0.36f - v) * 1.15f + 0.08f) {
        r += 95.0f; g += 118.0f; b += 115.0f;
      }
      // Subtle floor reflection & desk band near lower half
      if (v > 0.62f) {
        float fl = (v - 0.62f) / 0.38f;
        r = r * (0.65f - 0.25f * fl) + 18.0f * expf(-8.0f * dx * dx);
        g = g * (0.70f - 0.20f * fl) + 28.0f * expf(-8.0f * dx * dx);
        b = b * (0.72f - 0.18f * fl) + 34.0f * expf(-8.0f * dx * dx);
      }
      // Mid-right vertical architectural light bar so frosted blur shows rich contrast behind UI & Folha Opcoes
      float lx = u - (0.76f + 0.02f * (float)(variant % 3));
      float bar = expf(-95.0f * lx * lx) * (v > 0.10f && v < 0.85f ? 1.0f : 0.15f);
      r += 110.0f * bar; g += 145.0f * bar; b += 155.0f * bar;
      // Dark vignette
      float vig = 1.0f - 0.35f * (dx * dx * 1.2f + dy * dy);
      if (vig < 0.35f) vig = 0.35f;
      r *= vig; g *= vig; b *= vig;
      int ir = (int)(r < 0 ? 0 : (r > 255 ? 255 : r));
      int ig = (int)(g < 0 ? 0 : (g > 255 ? 255 : g));
      int ib = (int)(b < 0 ? 0 : (b > 255 ? 255 : b));
      size_t idx = ((size_t)y * (size_t)tw + (size_t)x) * 4u;
      px[idx + 0] = (unsigned char)ir;
      px[idx + 1] = (unsigned char)ig;
      px[idx + 2] = (unsigned char)ib;
      px[idx + 3] = 255;
    }
  }
  }
  if (savePath && savePath[0]) {
    SDL_Surface *sf = SDL_CreateRGBSurfaceWithFormatFrom(
        px, tw, th, 32, tw * 4, SDL_PIXELFORMAT_RGBA32);
    assert(sf != NULL);
    assert(IMG_SavePNG(sf, savePath) == 0);
    SDL_FreeSurface(sf);
  }
  GLuint tex = 0;
  glGenTextures(1, &tex);
  glBindTexture(GL_TEXTURE_2D, tex);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
  glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, tw, th, 0, GL_RGBA, GL_UNSIGNED_BYTE, px);
  free(px);
  return tex;
}

static void savePng(SDL_Window *win, const char *dir, const char *sub, const char *name) {
  unsigned char *raw = malloc((size_t)W * (size_t)H * 4u);
  unsigned char *flip = malloc((size_t)W * (size_t)H * 4u);
  assert(raw && flip);
  glFinish();
  glPixelStorei(GL_PACK_ALIGNMENT, 1);
  glReadPixels(0, 0, W, H, GL_RGBA, GL_UNSIGNED_BYTE, raw);
  for (int y = 0; y < H; y++) {
    memcpy(flip + (size_t)y * (size_t)W * 4u,
           raw + (size_t)(H - 1 - y) * (size_t)W * 4u,
           (size_t)W * 4u);
  }
  SDL_Surface *s = SDL_CreateRGBSurfaceWithFormatFrom(flip, W, H, 32, W * 4, SDL_PIXELFORMAT_RGBA32);
  assert(s != NULL);
  char path[1024];
  if (sub && sub[0]) snprintf(path, sizeof path, "%s/%s/%s", dir, sub, name);
  else snprintf(path, sizeof path, "%s/%s", dir, name);
  assert(IMG_SavePNG(s, path) == 0);
  SDL_FreeSurface(s);
  free(flip);
  free(raw);
  SDL_GL_SwapWindow(win);
  printf("PNG %s\n", path);
}

static void renderN(SDL_Window *win, int n, float dt) {
  (void)win;
  Uint32 stepMs = (Uint32)lroundf(dt * 1000.0f);
  for (int i = 0; i < n; i++) {
    mockNow += stepMs;
    SDL_PumpEvents();
    ponteiro_quadro(1);
    txt_novo_quadro();
    tex_novo_quadro();
    tex_bombear(8);
    player_atualizar(dt, mockNow);
    central_atualizar(dt, mockNow);
    gfx_novo_quadro();
    glViewport(0, 0, W, H);
    glClearColor(0.03f, 0.04f, 0.06f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);
    // Cinematic full-bleed backdrop before player UI + #1032 blur pass
    gfx_rect((GfxRect){ 0.0f, 0.0f, (float)W, (float)H }, texBackdrop,
             GFX_ARTE, 0, 0, 0, 0.0f, 1.0f, 1.0f, 1.0f, 1.0f);
    player_desenhar(mockNow);
    central_desenhar(mockNow);
    plrilha_desenhar(mockNow);
  }
}

// O decoder de PNG roda fora da thread de desenho. Espere o quadro inteiro,
// sem avancar o relogio da simulacao nem antecipar os quadros de motion.
static void aguardarArte(SDL_Window *win) {
  for (int j = 0; j < 100; ++j) {
    unsigned faltas = tex_n_falta;
    renderN(win, 1, 0);
    if (faltas == tex_n_falta) return;
    SDL_Delay(5);
  }
  assert(!"arte pendente na captura F11");
}

static void teclaPausa(SDL_Keycode tecla) {
  SDL_Event ev = {0};
  ev.type = SDL_KEYDOWN;
  ev.key.keysym.sym = tecla;
  assert(pausao_evento(&ev) == PAUSAO_INTERNO);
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

static VideoSimulacao v;
static void setupFixture(void) {
  CatItem c;
  memset(&c, 0, sizeof c);
  snprintf(c.imdb, sizeof c.imdb, "tt11280740");
  snprintf(c.tipo, sizeof c.tipo, "series");
  snprintf(c.titulo, sizeof c.titulo, "Severance");
  snprintf(c.meta, sizeof c.meta, "2022 · Drama · Ficção");
  snprintf(c.classificacao, sizeof c.classificacao, "16");
  if (arte) snprintf(c.logo, sizeof c.logo, "%s/componentes2.lib-assets-2/f01/severance-logo.png", arte);
  snprintf(c.sinopse, sizeof c.sinopse, "O lado de fora de Mark descobre mais sobre Petey. A rebelião de Helly cresce, e uma sessão de bem-estar deixa Irving abalado.");
  const char *nomes[] = {"Adam Scott", "Britt Lower", "Zach Cherry", "John Turturro", "Yul Vazquez"};
  const char *papeis[] = {"Mark S.", "Helly R.", "Dylan G.", "Irving B.", "Participação especial"};
  c.nElenco = 5;
  for (int i = 0; i < c.nElenco; ++i) {
    snprintf(c.elenco[i].nome, sizeof c.elenco[i].nome, "%s", nomes[i]);
    snprintf(c.elenco[i].papel, sizeof c.elenco[i].papel, "%s", papeis[i]);
  }
  if (bdPath[0]) snprintf(c.backdrop, sizeof c.backdrop, "%s", bdPath);
  c.temporada = 1;
  c.episodio = 4;
  snprintf(c.nomeEpisodio, sizeof c.nomeEpisodio, "O Você Que Você É");
  cat_definir(&c, 1);
  {
    CatEp eps[5] = {0};
    for (int i = 0; i < 5; i++) {
      eps[i].temporada = 1;
      eps[i].episodio = i + 1;
      snprintf(eps[i].duracao, sizeof eps[i].duracao, "57 min");
      snprintf(eps[i].nome, sizeof eps[i].nome, "Episódio %d", i + 1);
    }
    snprintf(eps[3].nome, sizeof eps[3].nome, "O Você Que Você É");
    eps[3].notaImdb = 86;
    eps[3].nota = 84;
    snprintf(eps[4].nome, sizeof eps[4].nome, "A Sinistra Barbárie da Óptica e Design");
    cat_definir_episodios(0, eps, 5);
  }
  player_abrir(0, NULL);
  player_definir_episodio(1, 4);
  player_shot_ep(1, 4, "O Você Que Você É", c.meta);
  player_erro_fonte();
  player_limpar_erro_fonte();

  memset(&v, 0, sizeof v);
  v.largura = 3840;
  v.altura = 2160;
  v.dv = 1;
  v.atmos = 1;
  v.nAudio = 1;
  v.audio[0].canais = 6;
  snprintf(v.audio[0].idioma, sizeof v.audio[0].idioma, "en");
  snprintf(v.audio[0].rotulo, sizeof v.audio[0].rotulo, "Inglês 5.1");
  v.bufferFim = 1786.0;
  v.aceita = 1;
  v.pronto = 1;
  v.tocando = 1;
  v.buscaMove = 1;
  v.duracao = 3430.0;
  v.pos = 1122.0;
  video_simular(&v);
  player_shot_tocou("fixture://severance-s01e04.mp4", 1122.0, 3430.0);
  player_shot_video(1);
  player_shot_quadro_cru(1); // O plano de vídeo real não recebe a sombra de repouso de GFX_CARD.
  intro_shot_definir(NULL, 0);
  parental_shot(NULL, NULL, 0);
  player_shot_thumbs(texStrip[1], texStrip[0], texStrip[2], texCap, 5);
  player_shot_capitulos(mockNow, capsFixture, 5, 0, 2);
}

int main(int argc, char **argv) {
  const char *outDir = argc > 1 ? argv[1] : "/home/ubuntu/nuvio-capturas-privado/fluxo11-lote1";
  const char *dados = getenv("NUVIO_DADOS");
  assert(dados && dados[0]);
  arte = getenv("NUVIO_F11_ARTE");
  if (arte && !*arte) arte = NULL;
  artehero_definir_falhou(fxArteRemota);

  writeFile(dados, "ajustes.txt",
            "idioma 0\n"
            "animacoes 0\n"
            "vidroLocal 1\n"
            "vidroContornoLocal 0\n"
            "escalaTextoLocal 2\n"
            "relogioTelaLocal 0\n"
            "relogioPosLocal 0\n"
            "classifPlayerLocal 1\n"
            "chaptersKindsLocal 7\n"
            "seekrLocal 0\n"
            "seekrFitaLocal 0\n"
            "marcarCenaLocal 0\n"
            "oQuePerdiLocal 0\n");
  writeFile(dados, "gemini.txt", "AIzaSyTestKeyForLote1RenderCapture\n");
  writeFile(dados, "perfis.txt", "1\t0\t1\t0\t#403478\tAna\t\t\t0\n");
  writeFile(dados, "perfil.txt", "1\n");
  {
    MarcaCena mc[3] = {
      { "tt11280740", 's', 1, 4, 320,  3430, 1700000100LL },
      { "tt11280740", 's', 1, 4, 980,  3430, 1700000200LL },
      { "tt11280740", 's', 1, 4, 1840, 3430, 1700000300LL },
    };
    char buf[512];
    marcacena_serializar(mc, 3, buf, sizeof buf);
    writeFile(dados, "cenas_1.txt", buf);
  }
  dados_iniciar("deploy/app/art");

  SDL_SetHint("SDL_MAC_BACKGROUND_APP", "1");
  assert(SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER) == 0);
  IMG_Init(IMG_INIT_PNG | IMG_INIT_JPG);
#ifdef __APPLE__
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 1);
#else
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_ES);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 0);
#endif
  SDL_GL_SetAttribute(SDL_GL_RED_SIZE, 8);
  SDL_GL_SetAttribute(SDL_GL_GREEN_SIZE, 8);
  SDL_GL_SetAttribute(SDL_GL_BLUE_SIZE, 8);
  SDL_GL_SetAttribute(SDL_GL_ALPHA_SIZE, 8);

  SDL_Window *win = SDL_CreateWindow("f11-lote1-render", 0, 0, W, H,
                                     SDL_WINDOW_OPENGL | SDL_WINDOW_SHOWN);
  assert(win != NULL);
  SDL_GLContext gl = SDL_GL_CreateContext(win);
  assert(gl != NULL);
  SDL_GL_SetSwapInterval(0);

  glViewport(0, 0, W, H);
  gfx_tamanho_alvo(W, H);
  layout_tela_definir(W, H);
  assert(gfx_iniciar());
  assert(txt_iniciar("deploy/app", 1));
  tex_iniciar(64);
  char *dirArte = realpath("deploy/app/art", NULL);
  assert(dirArte);
  gfx_icones_dir(dirArte);
  badges_carregar(dirArte);
  extras_carregar(dirArte);
  free(dirArte);

  ajustes_dir(dados);
  ajustes_iniciar();
  ajustes_teste_vidro_env();
  gpun_definir_nivel(0);
  ajustes_shot_valor("escalaTextoLocal", 2);
  ajustes_shot_valor("chaptersKindsLocal", 7);
  // A linha de formato da prancha F11-02 (o padrao de fabrica segue nas marcas).
  ajustes_shot_valor("plrFormatoLocal", PLR_FMT_TEXTO);
  ajustes_shot_valor("plrFormatoPosLocal", PLR_POS_ABAIXO);
  ajustes_shot_valor("seekrLocal", 0);
  ajustes_shot_valor("seekrFitaLocal", 0);
  ajustes_shot_valor("classifPlayerLocal", 1);
  ajustes_shot_valor("vidroFoscoLocal", 1);
  ajustes_shot_valor("vidroQualidadeLocal", 2);
  gfx_escala_txt_definir(1.0f);
  gfx_escala_ui_definir(1.0f);
  perfis_carregar_ativo();
  assert(cenas_n() == 3);

  {
    struct tm lt;
    time_t t = time(NULL);
    localtime_r(&t, &lt);
    lt.tm_hour = 21;
    lt.tm_min = 20;
    lt.tm_sec = 0;
    plrilha_shot_hora(mktime(&lt));
  }

  snprintf(bdPath, sizeof bdPath, "%s/backdrop_corridor.png", dados);
  texBackdrop = makeSceneTex(1920, 1080, 0, bdPath);
  for (int i = 0; i < 3; i++) texStrip[i] = makeSceneTex(384, 216, i + 2, NULL);
  for (int i = 0; i < 5; i++) texCap[i] = makeSceneTex(384, 216, i + 1, NULL);

  setupFixture();
  player_shot_estado(mockNow, 1122.0f, 3430.0f, 1, PLR_PLAY, 0, 0);
  player_shot_opcoes(mockNow, 1, 0, 0);
  for (int wu = 0; wu < 40; wu++) {
    SDL_Delay(5);
    renderN(win, 1, 1.0f / 60.0f);
    if (wu >= 24 && tex_obter_hero(bdPath) != 0) break;
  }
  assert(tex_obter_hero(bdPath) != 0);
  player_shot_opcoes(mockNow, 0, 0, 0);
  gfx_modal_blur_invalidar();

  const char *mats[2] = { "vidro", "solido" };
  for (int mi = 0; mi < 2; mi++) {
    int vidro = (mi == 0);
    const char *m = mats[mi];
    char fn[128];

    ajustes_definir_vidro(vidro);
    if (vidro) {
      ajustes_shot_valor("vidroFoscoLocal", 1);
      ajustes_shot_valor("vidroQualidadeLocal", 2);
    }
    gfx_modal_blur_invalidar();

    // F11-01: P0 clean playback + D21 capsule
    toastAte = 0; toastTexto[0] = 0;
    player_shot_opcoes(mockNow, 0, 0, 0);
    player_shot_buscando(0);
    player_shot_capitulos(mockNow, capsFixture, 5, 0, 2);
    player_shot_esconder();
    renderN(win, 25, 1.0f / 60.0f);
    snprintf(fn, sizeof fn, "after-f11-01-L5ZDt-%s.png", m);
    savePng(win, outDir, "", fn);

    // F11-02: P1 OSD + 6-action k4vOg row + segmented bar + Island
    player_shot_estado(mockNow, 1122.0f, 3430.0f, 1, PLR_PLAY, 0, 0);
    renderN(win, 30, 1.0f / 60.0f);
    aguardarArte(win);
    snprintf(fn, sizeof fn, "after-f11-02-wAFLe-%s.png", m);
    savePng(win, outDir, "", fn);

    // F11-03: P1b Folha Opcoes (#1032 blur in Vidro, solid in Solido)
    gfx_modal_blur_invalidar();
    player_shot_opcoes(mockNow, 1, 0, 0);
    renderN(win, 1, 1.0f / 60.0f);
    if (vidro) {
      assert(gfx_modal_blur_w == 480 && gfx_modal_blur_h == 270);
      assert(gfx_modal_blur_passadas == 2);
    }
    renderN(win, 7, 1.0f / 60.0f);
    if (vidro) {
      assert(gfx_modal_blur_w == 480 && gfx_modal_blur_h == 270);
      assert(gfx_modal_blur_passadas <= 2);
    }
    aguardarArte(win);
    snprintf(fn, sizeof fn, "after-f11-03-suuRr-%s.png", m);
    savePng(win, outDir, "", fn);
    player_shot_opcoes(mockNow, 0, 0, 0);
    renderN(win, 8, 1.0f / 60.0f);

    // F11-04: P2a Seek (pos=1675s = 27:55, faltam 29:15, Island keeps 21:58)
    player_shot_estado(mockNow, 1675.0f, 3430.0f, 0, PLR_PLAY, 1, 1);
    player_shot_buscando(1);
    scrubInicio = 1122.0f;
    renderN(win, 30, 1.0f / 60.0f);
    snprintf(fn, sizeof fn, "after-f11-04-nXSJg-%s.png", m);
    savePng(win, outDir, "", fn);
    player_shot_buscando(0);

    // F11-05: P2b Chapters row (focused 3 · Refinamento de Macrodados @ 12:34)
    player_shot_estado(mockNow, 1122.0f, 3430.0f, 1, PLR_PLAY, 1, 0);
    player_shot_capitulos(mockNow, capsFixture, 5, 1, 2);
    renderN(win, 30, 1.0f / 60.0f);
    snprintf(fn, sizeof fn, "after-f11-05-Y9qcH-%s.png", m);
    savePng(win, outDir, "", fn);
    player_shot_capitulos(mockNow, capsFixture, 5, 0, 2);

    // F11-06: P6d Technical toast in Island, zero top veil
    player_shot_esconder();
    renderN(win, 25, 1.0f / 60.0f);
    player_shot_toast(mockNow, i18n("Conexão caiu, reconectando…"), "aj_info", 0, 0);
    renderN(win, 35, 1.0f / 60.0f);
    aguardarArte(win);
    snprintf(fn, sizeof fn, "after-f11-06-j2Y4s-%s.png", m);
    savePng(win, outDir, "", fn);
    toastAte = 0; toastTexto[0] = 0;
  }

  // Motion proof keyframes + numeric log
  ajustes_definir_vidro(1);
  ajustes_shot_valor("vidroFoscoLocal", 1);
  ajustes_shot_valor("vidroQualidadeLocal", 2);
  char logPath[1024];
  snprintf(logPath, sizeof logPath, "%s/motion/motion-proof.log", outDir);
  FILE *lf = fopen(logPath, "w");
  assert(lf != NULL);

  float aV = 0.0f, cV = 0.0f, sV = 0.0f, capV = 0.0f, opP = 0.0f, opVeu = 0.0f;
  int opEst = 0;

  // M1 OSD open mid (NV_MOLA_FOCO)
  player_shot_esconder();
  renderN(win, 25, 1.0f / 60.0f);
  barraFoco = 0; soBarra = 0; cheio = 1.0f; fileira = 1.0f; botao = PLR_PLAY;
  for (int i = 0; i < PLR_NBTNS; i++) focoB[i] = (i == PLR_PLAY) ? 1.0f : 0.0f;
  visivel = 1; ultimoInput = mockNow;
  renderN(win, 1, 0.055f);
  player_shot_motion_ler(&aV, &cV, &sV, &capV, &opEst, &opP, &opVeu);
  fprintf(lf, "M1_open_55ms: anim=%.3f cheio=%.3f\n", aV, cV);
  savePng(win, outDir, "motion", "m1-osd-open-mid.png");
  renderN(win, 20, 1.0f / 60.0f);

  // M2 solo-bar y=900
  soBarra = 1; barraFoco = 1; ultimoInput = mockNow;
  renderN(win, 3, 1.0f / 60.0f);
  player_shot_motion_ler(&aV, &cV, &sV, &capV, &opEst, &opP, &opVeu);
  fprintf(lf, "M2_solobar_mid: anim=%.3f cheio=%.3f y_bar=%.1f\n", aV, cV, PLR_BARRA_Y_SO);
  savePng(win, outDir, "motion", "m2-solobar-mid.png");
  renderN(win, 20, 1.0f / 60.0f);

  // M3 seek mid
  scrubbing = 0; shotBusca = 0; seekAnim = 0.0f; seekCurva = (PlrCurvaAnim){0};
  renderN(win, 4, 1.0f / 60.0f);
  scrubbing = 1; scrubInicio = 1122.0f; posSeg = posVis = 1675.0f; posVisSolto = 1;
  capFoco = 0; visivel = 1; soBarra = 1; barraFoco = 1;
  ultimoInput = mockNow; scrubUltimo = mockNow;
  renderN(win, 1, 0.055f);
  player_shot_motion_ler(&aV, &cV, &sV, &capV, &opEst, &opP, &opVeu);
  fprintf(lf, "M3_seek_55ms: seekAnim=%.3f\n", sV);
  assert(sV > 0.05f && sV < 0.99f);
  savePng(win, outDir, "motion", "m3-seek-mid.png");
  scrubbing = 0; posVisSolto = 0; posSeg = posVis = 1122.0f;
  renderN(win, 20, 1.0f / 60.0f);

  // M4 chapters mid (320ms)
  scrubbing = 0; capFoco = 0; capAnim = 0.0f; capFocoCurva = (PlrCurvaAnim){0};
  renderN(win, 4, 1.0f / 60.0f);
  capFoco = 1; capSel = 2; capPos = 2.0f; capPosV = 0.0f;
  visivel = 1; barraFoco = 1; soBarra = 0; cheio = 1.0f; ultimoInput = mockNow;
  renderN(win, 1, 0.080f);
  player_shot_motion_ler(&aV, &cV, &sV, &capV, &opEst, &opP, &opVeu);
  fprintf(lf, "M4_caps_80ms: capAnim=%.3f\n", capV);
  assert(capV > 0.05f && capV < 0.99f);
  savePng(win, outDir, "motion", "m4-caps-mid.png");
  capFoco = 0;
  renderN(win, 20, 1.0f / 60.0f);

  // M12a Island expand mid
  player_shot_esconder();
  renderN(win, 25, 1.0f / 60.0f);
  player_shot_toast(mockNow, "Dolby Vision não abriu nesta fonte. Continuando em HDR10.", "aj_sparkles", 1, 0);
  renderN(win, 4, 1.0f / 60.0f);
  {
    GfxRect rm = {0};
    plrilha_rect(&rm);
    fprintf(lf, "M12a_expand_mid: w=%.1f x=%.1f right=%.1f\n", rm.w, rm.x, rm.x + rm.w);
  }
  savePng(win, outDir, "motion", "m12a-ilha-expand-mid.png");
  toastAte = 0; toastTexto[0] = 0;
  renderN(win, 20, 1.0f / 60.0f);

  // abriropcoes / fecharopcoes / opcoesvoltar normal
  gfx_modal_blur_invalidar();
  player_shot_estado(mockNow, 1122.0f, 3430.0f, 1, PLR_OPTIONS, 0, 0);
  renderN(win, 15, 1.0f / 60.0f);
  opcoesAbrir(0, OP_PROPORCAO);
  renderN(win, 4, 1.0f / 60.0f);
  player_shot_motion_ler(&aV, &cV, &sV, &capV, &opEst, &opP, &opVeu);
  fprintf(lf, "abriropcoes_mid: estado=%d p=%.3f veuA=%.3f blur=%dx%d\n",
          opEst, opP, opVeu, gfx_modal_blur_w, gfx_modal_blur_h);
  savePng(win, outDir, "motion", "abriropcoes-mid.png");
  renderN(win, 20, 1.0f / 60.0f);

  modal21_p5_fechar(&opcoes.p5);
  renderN(win, 3, 1.0f / 60.0f);
  player_shot_motion_ler(&aV, &cV, &sV, &capV, &opEst, &opP, &opVeu);
  fprintf(lf, "fecharopcoes_mid: estado=%d p=%.3f veuA=%.3f\n", opEst, opP, opVeu);
  savePng(win, outDir, "motion", "fecharopcoes-mid.png");
  renderN(win, 20, 1.0f / 60.0f);

  opcoesReabrirDeCentral();
  renderN(win, 3, 0.03f);
  fprintf(lf, "opcoesvoltar_normal_mid: voltarAtivo=%d voltarT=%.1f reduzida=%d\n",
          opcoes.voltarAtivo, opcoes.voltarT, opcoes.voltarReduzida);
  savePng(win, outDir, "motion", "opcoesvoltar-normal-mid.png");
  opcoesFecharAgora();

  // Reduced motion (120ms linear fade, dy=0)
  assert(ajustes_shot_valor("animacoes", 1));
  player_shot_esconder();
  barraFoco = 0; soBarra = 0; cheio = 1.0f; fileira = 1.0f; botao = PLR_PLAY;
  for (int i = 0; i < PLR_NBTNS; i++) focoB[i] = (i == PLR_PLAY) ? 1.0f : 0.0f;
  renderN(win, 20, 1.0f / 60.0f);
  visivel = 1; ultimoInput = mockNow;
  renderN(win, 2, 0.03f);
  player_shot_motion_ler(&aV, &cV, &sV, &capV, &opEst, &opP, &opVeu);
  fprintf(lf, "reduced_120ms_mid: anim=%.3f red=%d blur=%dx%d pass=%d\n",
          aV, playerAnimReduzida(), gfx_modal_blur_w, gfx_modal_blur_h, gfx_modal_blur_passadas);
  savePng(win, outDir, "motion", "reduced-120ms-mid.png");
  ajustes_shot_valor("animacoes", 0);
  fclose(lf);

  // P3 completo: o elenco vem desligado de fábrica; a prancha mostra ele ligado.
  assert(ajustes_shot_valor("pausaElencoLocal", 0));
  assert(ajustes_pausa_elenco());
  assert(ajustes_shot_valor("notaEpisodio", 3));
  for (int mi = 0; mi < 2; ++mi) {
    char fn[128];
    PcComentario comentarios[6] = {0};
    for (int j = 0; j < 6; ++j) {
      snprintf(comentarios[j].texto, sizeof comentarios[j].texto, "A cena da festa do waffle me fez voltar duas vezes. Melhor episódio da temporada até agora, e o final acerta em cheio.");
      snprintf(comentarios[j].autor, sizeof comentarios[j].autor, "marcus.l");
      snprintf(comentarios[j].lingua, sizeof comentarios[j].lingua, "pt");
      comentarios[j].nota = 9;
      comentarios[j].curtidas = 214;
    }
    ajustes_definir_vidro(mi == 0);
    v.tocando = 0;
    video_simular(&v);
    player_shot_buscando(0);
    player_shot_estado(mockNow, 1122, 3430, 0, PLR_PLAY, 0, 0);
    player_shot_esconder();
    renderN(win, 3, 1.0f / 60.0f);
    pausacom_definir_teste(comentarios, 6);
    mockNow += 4100;
    player_shot_engasgos(mockNow, 3);
    renderN(win, 36, 1.0f / 60.0f);
    assert(pausao_visivel());
    aguardarArte(win);
    snprintf(fn, sizeof fn, "after-f11-07-Mk2B6-%s.png", mats[mi]);
    savePng(win, outDir, "", fn);
    assert(ajustes_shot_valor("relogioTelaLocal", 1));
    renderN(win, 36, 1.0f / 60.0f);
    assert(!ajustes_relogio_ligado());
    snprintf(fn, sizeof fn, "after-f11-08-GGqW3-%s.png", mats[mi]);
    savePng(win, outDir, "", fn);
    assert(ajustes_shot_valor("relogioTelaLocal", 0));
    teclaPausa(SDLK_UP);
    renderN(win, 30, 1.0f / 60.0f);
    assert(pausao_foco_zona() == PAUSAO_FOCO_SENSE);
    snprintf(fn, sizeof fn, "m5-sense-%s.png", mats[mi]);
    savePng(win, outDir, "motion", fn);
    teclaPausa(SDLK_RIGHT);
    renderN(win, 30, 1.0f / 60.0f);
    assert(pausao_foco_zona() == PAUSAO_FOCO_COM);
    snprintf(fn, sizeof fn, "m5-comentario-%s.png", mats[mi]);
    savePng(win, outDir, "motion", fn);
    teclaPausa(SDLK_DOWN);
    for (int j = 0; j < 4; ++j) teclaPausa(SDLK_RIGHT);
    teclaPausa(SDLK_RETURN);
    renderN(win, 45, 1.0f / 60.0f);
    assert(pausao_ambiente_ativo());
    aguardarArte(win);
    snprintf(fn, sizeof fn, "after-f11-09-hcBxI-%s.png", mats[mi]);
    savePng(win, outDir, "", fn);
    teclaPausa(SDLK_RETURN);
    v.tocando = 1;
    video_simular(&v);
    player_shot_estado(mockNow, 1122, 3430, 1, PLR_PLAY, 0, 0);
    renderN(win, 20, 1.0f / 60.0f);
  }
  // F11-25: pergunta Retomar W1WJJ (840 px, y=398, 18:42 de 57:10).
  for (int mi = 0; mi < 2; ++mi) {
    char fn[128];
    ajustes_definir_vidro(mi == 0);
    player_shot_estado(mockNow, 1122.0f, 3430.0f, 0, PLR_PLAY, 0, 0);
    player_shot_ep(1, 4, "O Você Que Você É", "57:10");
    player_shot_retomar(mockNow, 1122.0, 3430.0, 0);
    renderN(win, 30, 1.0f / 60.0f);
    aguardarArte(win);
    snprintf(fn, sizeof fn, "after-f11-25-j9ADu5-%s.png", mats[mi]);
    savePng(win, outDir, "", fn);
  }

  // F11-26: o botão de pular aparece sozinho, com o OSD recolhido.
  for (int mi = 0; mi < 2; ++mi) {
    char fn[128];
    IntroTrecho abertura = {20, 96, INTRO_ABERTURA, 0, 0};
    ajustes_definir_vidro(mi == 0);
    v.pos = 25;
    video_simular(&v);
    player_shot_estado(mockNow, 25, 3430, 1, PLR_PLAY, 0, 0);
    player_shot_esconder();
    intro_shot_definir(&abertura, 1);
    // Passos largos: o botão some por relógio de parede e 30 quadros podem demorar mais que ele.
    renderN(win, 9, 0.05f);
    assert(skipAnim > 0.95f && !visivel);
    aguardarArte(win);
    snprintf(fn, sizeof fn, "after-f11-26-N6zH1H-%s.png", mats[mi]);
    savePng(win, outDir, "", fn);
  }
  glDeleteTextures(1, &texBackdrop);
  glDeleteTextures(3, texStrip);
  glDeleteTextures(5, texCap);
  player_shot_video(0);
  tex_encerrar();
  txt_encerrar();
  gfx_encerrar();
  SDL_GL_DeleteContext(gl);
  SDL_DestroyWindow(win);
  SDL_Quit();

  puts("f11_lote1_render: OK");
  return 0;
}
