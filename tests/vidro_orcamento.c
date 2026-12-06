// Orcamento do vidro por quadro (a ideia de widgets_glass_budget_tests.rs do
// PlxNative: as superficies de vidro de um quadro convergem numa captura so).
// A barra do topo (trilha + circulo do perfil), a ilha do relogio e um painel
// de vidro, com a pagina por baixo MUDANDO a cada quadro (rolagem). The
// glasses read only the backdrop layer (docs/fosco-nova.md): rows scrolling
// over a static backdrop cost no capture; a changing backdrop costs ONE
// capture and its 3 passes per 1080p frame. With nothing moving, none.
//   bash tests/vidro_orcamento.sh
#include "gfx.h"
#include "ajustes.h"
#include "corviva.h"
#include "ctxmenu.h"
#include "dados.h"
#include "ilha.h"
#include "layout.h"
#include "menu.h"
#include "perftv.h"
#include "text.h"
#include "tex_cache.h"
#include <SDL2/SDL.h>
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#define PASSADAS_POR_CAPTURA 3   // 1/4, 1/8, volta a 1/4 (vidCapturar)

static const int LW = 1920, LH = 1080;
static int falhas;

static void confere(int ok, const char *nome) {
  printf("%s: %s\n", ok ? "PASSA" : "FALHA", nome);
  falhas += !ok;
}

// Um quadro da home: a pagina (um degrade que desce `rola` px), a barra, a
// ilha e um painel de vidro por cima da pagina.
static float fundo = 0.05f;   // the backdrop layer: a full-screen color
static void quadro(float rola, Uint32 agora) {
  int i;
  gfx_novo_quadro();
  glClearColor(0, 0, 0, 1); glClear(GL_COLOR_BUFFER_BIT);
  gfx_cor((GfxRect){ 0, 0, 1920, 1080 }, 0, fundo, fundo, fundo * 1.2f, 1.0f);
  for (i = 0; i < 12; i++)
    gfx_cor((GfxRect){ 0, i * 90.0f - rola, 1920, 90 }, 0, .1f + .06f * i, .2f, .5f - .03f * i, 1.0f);
  menu_atualizar(0.016f, agora);
  menu_desenhar(agora);
  ilha_desenhar(agora);
  gfx_vidro_painel((GfxRect){ 1240, 300, 560, 600 }, 36.0f / 600.0f, 0.80f, 1.0f);
}

static void quadroCtx(float deslocamento, float altura, GLuint arte, float fade, float veu) {
  gfx_novo_quadro();
  perftv_blur = perftv_glass = 0;
  glClearColor(0, 0, 0, 1); glClear(GL_COLOR_BUFFER_BIT);
  gfx_cor((GfxRect){ 0, 0, NV_TELA_W, NV_TELA_H }, 0, .25f, .36f, .55f, 1.0f);
  // Foreground closes the clean backdrop; the context veil needs the live one.
  gfx_rect((GfxRect){ 200, 395, 1000, 640 }, arte, GFX_TEXTURA,
           0, 0, 0, 0, 1, 1, 1, 1);
  gfx_cor((GfxRect){ 220, 470, 950, 240 }, 0, .8f, .22f, .12f, fade);
  gfx_rect((GfxRect){ 280, 410, 260, 120 }, 0, GFX_COR_GRAD,
           0, 0, 0, 0, .3f, .5f, .7f, 1.0f);
  gfx_cor((GfxRect){ 0, 0, NV_TELA_W, NV_TELA_H }, 0, 0, 0, 0, veu);
  ctx_menu_ilha((GfxRect){ 250.25f + deslocamento, 405.25f, 470, altura }, 30, 1);
  ctx_menu_ilha((GfxRect){ 748.25f, 405.25f, 420, 380 }, 30, 1);
}

static int ctxUmaCaptura(void) {
  return gfx_vidro_capturas == 1 && perftv_blur == PASSADAS_POR_CAPTURA &&
         perftv_glass == 2 && gfx_vidro_com_fonte == 2;
}

static void quadroImersivo(float tempo, int modal) {
  gfx_novo_quadro();
  perftv_blur = perftv_glass = 0;
  nv_tempo_viva = tempo;
  gfx_ambiente_preparar();
  glClearColor(0, 0, 0, 1); glClear(GL_COLOR_BUFFER_BIT);
  gfx_ambiente(1.0f);
  gfx_cor((GfxRect){ 220, 470, 950, 240 }, 0, .8f, .22f, .12f, .75f);
  if (modal) gfx_cor((GfxRect){ 0, 0, NV_TELA_W, NV_TELA_H }, 0, 0, 0, 0, .6f);
  ctx_menu_ilha((GfxRect){ 250, 405, 470, 410 }, 30, 1);
  ctx_menu_ilha((GfxRect){ 748, 405, 420, 380 }, 30, 1);
}

static void orcamentoImersivo(void) {
  int passes = 0, pico = 0, fontes = 0;
  float forcaAnt = nv_ambiente_forca, tempoAnt = nv_tempo_viva;
  float luzAnt = nv_ambiente_viva[0][0];
  nv_ambiente_forca = 1.0f;
  perftv_enabled = 1;
  for (int i = 0; i < 3; i++) quadroImersivo(0.0f, 1);
  int soModal = !perftv_blur && gfx_vidro_copia == 0.0;
  for (int i = 1; i <= 60; i++) {
    quadroImersivo(i / 20.0f, 1);
    passes += perftv_blur;
    if (perftv_blur > pico) pico = perftv_blur;
    fontes += gfx_vidro_com_fonte;
    soModal &= gfx_vidro_copia < 1.0;
  }
  printf("immersive context at 20 FPS: blur_pf=%.2f peak=%d\n", passes / 60.0, pico);
  confere(passes == 3 * PASSADAS_POR_CAPTURA && pico <= PASSADAS_POR_CAPTURA && fontes == 120,
          "immersive context shares three captures in 60 frames (blur_pf <= 0.25)");
  confere(soModal, "immersive context skips the full-screen clean backdrop copy");

  nv_ambiente_viva[0][0] = luzAnt < .5f ? .9f : .1f;
  quadroImersivo(3.0f, 1);
  confere(ctxUmaCaptura(), "changing immersive light refreshes the modal source immediately");
  quadroImersivo(3.0f, 1);
  confere(!perftv_blur && gfx_vidro_com_fonte == 2, "unchanged immersive light reuses the modal source");

  for (int i = 0; i < 3; i++) quadroImersivo(0.0f, 0);
  static const int capturas[] = {0, 1, 0, 1, 1, 0, 1, 0};
  int ritmo = 1;
  for (int i = 1; i <= 8; i++) {
    quadroImersivo(i / 20.0f, 0);
    ritmo &= gfx_vidro_capturas == capturas[i - 1] &&
             perftv_blur == capturas[i - 1] * PASSADAS_POR_CAPTURA && gfx_vidro_com_fonte == 2;
  }
  confere(ritmo, "non-modal immersive glass refreshes only on 12 Hz ticks");
  confere(glGetError() == GL_NO_ERROR, "immersive glass leaves GL state valid");
  nv_ambiente_viva[0][0] = luzAnt;
  nv_ambiente_forca = forcaAnt;
  nv_tempo_viva = tempoAnt;
  perftv_enabled = 0;
}

static void orcamentoCtx(void) {
  static unsigned char cache[960 * 480 * 4], fresco[sizeof cache];
  static const unsigned char cores[2][4] = {{64, 92, 140, 255}, {140, 64, 92, 255}};
  GLuint arte[2];
  unsigned char inicio[4], fim[4];
  int passes = 0, glasses = 0, sources = 0;
  float altura = 410.0f;
  glGenTextures(2, arte);
  for (int i = 0; i < 2; i++) {
    glBindTexture(GL_TEXTURE_2D, arte[i]);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, 1, 1, 0, GL_RGBA, GL_UNSIGNED_BYTE, cores[i]);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
  }
  gfx_tex_esquecer(0);
  perftv_enabled = 1;
  for (int i = 0; i < 3; i++) {
    quadroCtx(0, altura, arte[0], 1.0f, .5f);
    // First appearance may use one slot per panel because neither has a
    // previous-frame neighbor yet. Refresh once after that first frame so the
    // cache under test has the same shared capture layout as the fresh blur.
    if (!i) gfx_vidro_sujar();
  }
  for (int i = 1; i <= 8; i++) {
    // Motion below the precision of the draw hash still grows the raw read box.
    quadroCtx(i / 8192.0f, altura, arte[0], 1.0f, .5f);
    passes += perftv_blur;
    glasses += perftv_glass;
    sources += gfx_vidro_com_fonte;
  }
  printf("context-menu: blur_pf=%.2f glass_pf=%.2f sources_pf=%.2f\n",
         passes / 8.0, glasses / 8.0, sources / 8.0);
  confere(!passes && glasses == 16 && sources == 16,
          "settled context menu reuses both blurred sources with subpixel drift");
  glReadPixels(230, 250, 960, 480, GL_RGBA, GL_UNSIGNED_BYTE, cache);
  gfx_vidro_sujar(); quadroCtx(8 / 8192.0f, altura, arte[0], 1.0f, .5f);
  glReadPixels(230, 250, 960, 480, GL_RGBA, GL_UNSIGNED_BYTE, fresco);
  confere(!memcmp(cache, fresco, sizeof cache), "cached context menu matches a fresh blur");

  glReadPixels(500, 540, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, inicio);
  int atualizou = 1;
  for (int i = 1; i <= 4; i++) {
    quadroCtx(0, altura, arte[0], 1.0f - i / 8.0f, .5f);
    atualizou &= ctxUmaCaptura();
  }
  glReadPixels(500, 540, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, fim);
  confere(atualizou && memcmp(inicio, fim, sizeof inicio) != 0,
          "one capture refreshes both panels on each backdrop crossfade step");
  quadroCtx(0, altura, arte[1], .5f, .5f);
  confere(ctxUmaCaptura(), "changing backdrop art refreshes the shared source immediately");
  quadroCtx(0, altura, arte[1], .5f, .6f);
  printf("context veil: blur_pf=%d.00\n", perftv_blur);
  confere(ctxUmaCaptura(), "changing the modal veil refreshes both panels in one capture");

  passes = 0; sources = 0;
  for (int i = 21; i <= 50; i++) {
    altura += (458.0f - altura) * .22f;
    quadroCtx(0, altura, arte[1], .5f, .6f);
    passes += perftv_blur;
    sources += gfx_vidro_com_fonte;
  }
  printf("context panel growing: blur_pf=%.2f\n", passes / 30.0);
  confere(!passes && sources == 60, "growing inside the capture margin reuses both sources");
  altura = 560.0f;
  quadroCtx(0, altura, arte[1], .5f, .6f);
  confere(ctxUmaCaptura(), "growing past the capture margin refreshes the shared source");
  quadroCtx(0, altura, arte[1], .5f, .6f);

  passes = 0; sources = 0;
  for (int i = 1; i <= 60; i++) {
    nv_tempo_viva = i * .05f;
    quadroCtx(0, altura, arte[1], .5f, .6f);
    passes += perftv_blur;
    sources += gfx_vidro_com_fonte;
  }
  printf("context shader at 20 FPS: blur_pf=%.2f\n", passes / 60.0);
  confere(passes == 3 * PASSADAS_POR_CAPTURA && sources == 120,
          "only three shared captures for three seconds of shader animation");
  ajustes_definir_vidro(0);
  quadroCtx(0, altura, arte[1], .5f, .6f);
  confere(!perftv_blur && !perftv_glass, "solid context menu draws without glass or blur");
  confere(glGetError() == GL_NO_ERROR, "context menu leaves GL state valid");
  glDeleteTextures(2, arte);
  perftv_enabled = 0;
}

int main(void) {
  static char dir[] = "/tmp/nuvio-vidro-orc-XXXXXX";
  char cam[700];
  FILE *f;
  int k, cap, pas;
  Uint64 t0;
  GLuint fbo, tex;
  SDL_SetHint("SDL_MAC_BACKGROUND_APP", "1");
  assert(SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER) == 0);
#ifdef NV_LINUX_DESKTOP
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_ES);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 0);
#else
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2); SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 1);
#endif
  SDL_Window *w = SDL_CreateWindow("vidro", 0, 0, 64, 64, SDL_WINDOW_OPENGL | SDL_WINDOW_HIDDEN); assert(w);
  assert(SDL_GL_CreateContext(w));
  glGenTextures(1, &tex); glBindTexture(GL_TEXTURE_2D, tex);
  glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, LW, LH, 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL);
  glGenFramebuffers(1, &fbo); glBindFramebuffer(GL_FRAMEBUFFER, fbo);
  glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, tex, 0);
  assert(glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE);
  glViewport(0, 0, LW, LH); gfx_tamanho_alvo(LW, LH); assert(gfx_iniciar());
  assert(txt_iniciar("deploy/app", 1)); tex_iniciar(64);

  assert(mkdtemp(dir));
  assert(setenv("NUVIO_DADOS", dir, 1) == 0);
  dados_iniciar(dir);
  snprintf(cam, sizeof cam, "%s/ajustes.txt", dir);
  f = fopen(cam, "w"); assert(f);
  fputs("homeLayoutLocal 0\nmodernSidebar 0\nmenuTopoLocal 1\nidioma 0\n", f); fclose(f);
  ajustes_dir(dir);
  setenv("NUVIO_SHOT_VIDRO_FOSCO", "1", 1); ajustes_teste_vidro_env();
  assert(ajustes_vidro() && ajustes_vidro_fosco() && ajustes_menu_topo());
  menu_iniciar();
  menu_pilula_mostrar(1.0f);
  ilha_relogio_visivel(1);

  // Aquece: o primeiro quadro nao sabe onde estarao os vidros seguintes, e as
  // molas da barra (alfa da capsula) assentam em ~2 s.
  for (k = 0; k < 150; k++) quadro(0.0f, 16u * k);

  // Rolando: the rows change every frame, the backdrop does not: no capture.
  // O ms (com glFinish) so informa: a GPU do Mac nao e a da TV.
  cap = pas = 0;
  glFinish(); t0 = SDL_GetPerformanceCounter();
  for (k = 0; k < 20; k++) {
    quadro(4.0f * (k + 1), 16u * (150 + k));
    if (gfx_vidro_capturas > cap) cap = gfx_vidro_capturas;
    if (gfx_vidro_passadas > pas) pas = gfx_vidro_passadas;
  }
  glFinish();
  printf("rolando: ate %d capturas e %d passadas por quadro, %.2f ms/quadro\n", cap, pas,
         (double)(SDL_GetPerformanceCounter() - t0) * 1000.0 / SDL_GetPerformanceFrequency() / 20.0);
  confere(cap == 0 && pas == 0, "rows scrolling over a static backdrop: no capture");

  // The backdrop itself changes every frame (hero crossfade): ONE capture.
  cap = pas = 0;
  for (k = 0; k < 20; k++) {
    fundo = 0.05f + 0.01f * (k + 1);
    quadro(80.0f, 16u * (170 + k));
    if (gfx_vidro_capturas > cap) cap = gfx_vidro_capturas;
    if (gfx_vidro_passadas > pas) pas = gfx_vidro_passadas;
  }
  printf("fundo mudando: ate %d capturas e %d passadas por quadro\n", cap, pas);
  confere(cap == 1, "barra, perfil, ilha e painel dividem uma captura por quadro");
  confere(pas <= PASSADAS_POR_CAPTURA, "no maximo as 3 passadas de uma captura");

  // Parada: nada atras mudou, o backdrop desfocado do quadro anterior serve.
  quadro(80.0f, 16u * 190);
  cap = pas = 0;
  for (k = 0; k < 5; k++) {
    quadro(80.0f, 16u * 190);
    cap += gfx_vidro_capturas; pas += gfx_vidro_passadas;
  }
  printf("parada: %d capturas, %d passadas em 5 quadros\n", cap, pas);
  confere(cap == 0 && pas == 0, "pagina parada: zero passadas de desfoque");

  orcamentoImersivo();
  orcamentoCtx();

  unlink(cam);
  { char t[700]; snprintf(t, sizeof t, "%s/ajustes.tmp", dir); unlink(t); }
  printf("vidro_orcamento: %s\n", falhas ? "FALHA" : "ok");
  return falhas ? 1 : 0;
}
