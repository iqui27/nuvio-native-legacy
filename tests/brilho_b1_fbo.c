// Prova FBO GLES2 1920x1080 da otimizacao B1 (brilho do cartao em foco:
// chave de cache estabilizada durante a mola + Dual Kawase em piramide).
//   bash tests/brilho_b1_fbo.sh [pasta_png]
#include "gfx.h"
#include "homem6.h"
#include "nv_tokens.h"
#include "text.h"
#include <SDL2/SDL.h>
#include <SDL2/SDL_image.h>
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#define W 1920
#define H 1080

static int falhas;

static void confere(int ok, const char *msg) {
  printf("%s: %s\n", ok ? "PASSA" : "FALHA", msg);
  falhas += !ok;
}

static GLuint criarArteSintetica(int tw, int th, int variante) {
  unsigned char *px = calloc((size_t)tw * (size_t)th * 4u, 1u);
  assert(px != NULL);
  for (int y = 0; y < th; y++) {
    float v = ((float)y + 0.5f) / (float)th;
    for (int x = 0; x < tw; x++) {
      float u = ((float)x + 0.5f) / (float)tw;
      float r, g, b;
      if (variante == 0) {
        // Assimétrica: topo vermelho/âmbar quente, base ciano/azul frio.
        float wTop = 1.0f - v;
        float wBot = v;
        r = 0.92f * wTop + 0.08f * wBot + 0.10f * sinf(u * 3.14159f);
        g = 0.34f * wTop + 0.62f * wBot + 0.16f * sinf(v * 3.14159f) * u;
        b = 0.14f * wTop + 0.96f * wBot;
      } else if (variante == 1) {
        // Esmeralda no topo + violeta na base.
        r = 0.15f * (1.0f - v) + 0.72f * v;
        g = 0.88f * (1.0f - v) + 0.22f * v + 0.12f * u;
        b = 0.45f * (1.0f - v) + 0.94f * v;
      } else {
        // Dourado/laranja à esquerda + índigo/magenta à direita.
        r = 0.96f * (1.0f - u) + 0.52f * u;
        g = 0.64f * (1.0f - u) + 0.18f * u + 0.10f * (1.0f - v);
        b = 0.12f * (1.0f - u) + 0.88f * u;
      }
      if (r < 0.0f) r = 0.0f;
      if (r > 1.0f) r = 1.0f;
      if (g < 0.0f) g = 0.0f;
      if (g > 1.0f) g = 1.0f;
      if (b < 0.0f) b = 0.0f;
      if (b > 1.0f) b = 1.0f;
      size_t idx = ((size_t)y * (size_t)tw + (size_t)x) * 4u;
      px[idx + 0] = (unsigned char)(r * 255.0f + 0.5f);
      px[idx + 1] = (unsigned char)(g * 255.0f + 0.5f);
      px[idx + 2] = (unsigned char)(b * 255.0f + 0.5f);
      px[idx + 3] = 255u;
    }
  }
  GLuint tex = 0;
  glGenTextures(1, &tex);
  glBindTexture(GL_TEXTURE_2D, tex);
  glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, tw, th, 0, GL_RGBA, GL_UNSIGNED_BYTE, px);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
  free(px);
  return tex;
}

static void lerFboTopDown(unsigned char *dst) {
  unsigned char *raw = malloc((size_t)W * (size_t)H * 4u);
  assert(raw != NULL);
  glFinish();
  glReadPixels(0, 0, W, H, GL_RGBA, GL_UNSIGNED_BYTE, raw);
  assert(glGetError() == GL_NO_ERROR);
  for (int y = 0; y < H; y++)
    memcpy(dst + (size_t)y * W * 4u, raw + (size_t)(H - 1 - y) * W * 4u, W * 4u);
  free(raw);
}

static void salvarPngRgba(const char *dir, const char *nome, const unsigned char *topDown) {
  if (!dir || !dir[0] || !nome || !nome[0]) return;
  char path[1024];
  snprintf(path, sizeof path, "%s/%s.png", dir, nome);
  SDL_Surface *surf = SDL_CreateRGBSurfaceWithFormatFrom(
      (void *)topDown, W, H, 32, W * 4, SDL_PIXELFORMAT_RGBA32);
  assert(surf != NULL);
  assert(IMG_SavePNG(surf, path) == 0);
  SDL_FreeSurface(surf);
  printf("PNG %s\n", path);
}

static void titulo(const char *texto, float x, float y, int grande) {
  TxtLinha l = txt_linha(grande ? TXT_TITULO2 : TXT_CAPTION, texto, 236, 239, 245, 255);
  if (l.tex) txt_desenhar_alpha(l, x, y, 1.0f);
}

static void desenharCenaAssentada(GLuint fbo, GLuint tPoster, GLuint tRico, GLuint tPais,
                                  const char *rotulo, int comCartoes) {
  glBindFramebuffer(GL_FRAMEBUFFER, fbo);
  glViewport(0, 0, W, H);
  txt_novo_quadro();
  gfx_novo_quadro();
  glClearColor(0.055f, 0.058f, 0.070f, 1.0f);
  glClear(GL_COLOR_BUFFER_BIT);
  gfx_cor((GfxRect){ 0, 0, W, H }, 0.0f, 0.055f, 0.058f, 0.070f, 1.0f);

  GfxRect cPoster = { 210.0f, 340.0f, 225.0f, 341.0f };
  GfxRect cRico   = { 680.0f, 315.0f, 296.0f, 394.0f };
  GfxRect cPais   = { 1220.0f, 385.0f, 444.0f, 250.0f };

  m6_brilho(cPoster, tPoster, 2.0f / 3.0f, 1.0f);
  m6_brilho(cRico,   tRico,   296.0f / 394.0f, 1.0f);
  m6_brilho(cPais,   tPais,   16.0f / 9.0f, 1.0f);

  if (comCartoes) {
    gfx_arte_cover(cPoster, tPoster, 2.0f / 3.0f, NV_R_CARD, 0, 1.0f);
    gfx_arte_cover(cRico,   tRico,   296.0f / 394.0f, NV_R_CONTAINER, 0, 1.0f);
    gfx_arte_cover(cPais,   tPais,   16.0f / 9.0f, NV_R_CARD, 0, 1.0f);
    gfx_anel(cPoster, NV_R_CARD / cPoster.h, 2.0f, 1, 1, 1, 0.90f);
    gfx_anel(cRico, NV_R_CONTAINER / cRico.h, 2.0f, 1, 1, 1, 0.90f);
    gfx_anel(cPais, NV_R_CARD / cPais.h, 2.0f, 1, 1, 1, 0.90f);
  }
  if (rotulo) {
    titulo(rotulo, 96.0f, 64.0f, 1);
    titulo("Pôster M (225x341)", 210.0f, 790.0f, 0);
    titulo("Cartão Rico (296x394)", 680.0f, 790.0f, 0);
    titulo("Paisagem (444x250)", 1220.0f, 790.0f, 0);
  }
}

static void desenharSequenciaMola(GLuint fbo, GLuint tPoster, int gerOff, int fboOff,
                                  int gerOn, int fboOn) {
  glBindFramebuffer(GL_FRAMEBUFFER, fbo);
  glViewport(0, 0, W, H);
  txt_novo_quadro();
  gfx_novo_quadro();
  glClearColor(0.055f, 0.058f, 0.070f, 1.0f);
  glClear(GL_COLOR_BUFFER_BIT);
  gfx_cor((GfxRect){ 0, 0, W, H }, 0.0f, 0.055f, 0.058f, 0.070f, 1.0f);

  char sub[256];
  titulo("B1 · Mola de foco (15 quadros · equivalente H1)", 96.0f, 64.0f, 1);
  snprintf(sub, sizeof sub,
           "B1 OFF: %d regenerações / %d trocas FBO   |   B1 ON: %d regeneração / %d trocas FBO",
           gerOff, fboOff, gerOn, fboOn);
  titulo(sub, 96.0f, 134.0f, 0);

  const int quadros[5] = { 1, 4, 8, 12, 15 };
  for (int i = 0; i < 5; i++) {
    float t = (float)(quadros[i] - 1) / 14.0f;
    // Curva de mola suave (ease-out com leve overshoot)
    float s = 1.0f - powf(1.0f - t, 2.2f);
    float cw = 212.0f + (225.0f - 212.0f) * s;
    float ch = 322.0f + (341.0f - 322.0f) * s;
    float cx = 140.0f + (float)i * 345.0f + (225.0f - cw) * 0.5f;
    float cy = 350.0f + (341.0f - ch) * 0.5f;
    GfxRect capa = { cx, cy, cw, ch };
    m6_brilho(capa, tPoster, 2.0f / 3.0f, 0.25f + 0.75f * s);
    gfx_arte_cover(capa, tPoster, 2.0f / 3.0f, NV_R_CARD, 0, 1.0f);
    gfx_anel(capa, NV_R_CARD / capa.h, 2.0f, 1, 1, 1, 0.30f + 0.60f * s);
    char rot[64];
    snprintf(rot, sizeof rot, "Quadro %02d (%.0fx%.0f)", quadros[i], cw, ch);
    titulo(rot, 140.0f + (float)i * 345.0f, 770.0f, 0);
  }
}

static void executarMola15(GLuint fbo, GLuint tex, float texAsp,
                           float w0, float h0, float w1, float h1,
                           int *gerOut, int *fboOut) {
  gfx_brilho_encerrar();
  gfx_brilho_geracoes = 0;
  gfx_brilho_fbo_trocas = 0;
  for (int q = 0; q < 15; q++) {
    float t = (float)q / 14.0f;
    float cw = w0 + (w1 - w0) * t;
    float ch = h0 + (h1 - h0) * t;
    glBindFramebuffer(GL_FRAMEBUFFER, fbo);
    glViewport(0, 0, W, H);
    gfx_novo_quadro();
    glClearColor(0.055f, 0.058f, 0.070f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);
    GfxRect capa = { 400.0f, 300.0f, cw, ch };
    m6_brilho(capa, tex, texAsp, 0.20f + 0.80f * t);
  }
  *gerOut = gfx_brilho_geracoes;
  *fboOut = gfx_brilho_fbo_trocas;
}

static void mediaRegiao(const unsigned char *img, int x0, int y0, int x1, int y1,
                        double *rOut, double *gOut, double *bOut) {
  double sr = 0, sg = 0, sb = 0;
  int n = 0;
  for (int y = y0; y < y1; y++) {
    for (int x = x0; x < x1; x++) {
      size_t idx = ((size_t)y * W + (size_t)x) * 4u;
      sr += img[idx + 0];
      sg += img[idx + 1];
      sb += img[idx + 2];
      n++;
    }
  }
  *rOut = n ? sr / n : 0.0;
  *gOut = n ? sg / n : 0.0;
  *bOut = n ? sb / n : 0.0;
}

int main(int argc, char **argv) {
  const char *outDir = argc > 1 ? argv[1] : getenv("NUVIO_B1_OUT_DIR");
  assert(SDL_Init(SDL_INIT_VIDEO) == 0);
#ifdef NV_LINUX_DESKTOP
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_ES);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 0);
#else
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 1);
#endif
  SDL_GL_SetAttribute(SDL_GL_RED_SIZE, 8);
  SDL_GL_SetAttribute(SDL_GL_GREEN_SIZE, 8);
  SDL_GL_SetAttribute(SDL_GL_BLUE_SIZE, 8);
  SDL_GL_SetAttribute(SDL_GL_ALPHA_SIZE, 8);
  SDL_Window *win = SDL_CreateWindow("brilho_b1_fbo", SDL_WINDOWPOS_UNDEFINED,
                                     SDL_WINDOWPOS_UNDEFINED, 320, 180,
                                     SDL_WINDOW_OPENGL | SDL_WINDOW_HIDDEN);
  if (!win) { fprintf(stderr, "SDL_CreateWindow falhou: %s\n", SDL_GetError()); return 1; }
  SDL_GLContext gl = SDL_GL_CreateContext(win);
  if (!gl) { fprintf(stderr, "SDL_GL_CreateContext falhou: %s\n", SDL_GetError()); return 1; }
  SDL_GL_SetSwapInterval(0);

  // FBO de prova 1920x1080 GLES2
  GLuint fboTex = 0, fbo = 0;
  glGenTextures(1, &fboTex);
  glBindTexture(GL_TEXTURE_2D, fboTex);
  glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, W, H, 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
  glGenFramebuffers(1, &fbo);
  glBindFramebuffer(GL_FRAMEBUFFER, fbo);
  glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, fboTex, 0);
  assert(glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE);

  glViewport(0, 0, W, H);
  gfx_tamanho_alvo(W, H);
  assert(gfx_iniciar());
  assert(txt_iniciar("deploy/app", 1.0f));

  GLuint tPoster = criarArteSintetica(256, 384, 0);
  GLuint tRico   = criarArteSintetica(256, 340, 1);
  GLuint tPais   = criarArteSintetica(384, 216, 2);
  GLuint tExtra  = criarArteSintetica(256, 384, 1);

  // 1) Chave runtime NUVIO_OPT_OFF (b1 / all / delimitador de token)
  unsetenv("NUVIO_OPT_OFF");
  gfx_brilho_encerrar();
  gfx_brilho_geracoes = gfx_brilho_fbo_trocas = 0;
  assert(gfx_brilho_gerar(tPoster, 2.0f / 3.0f, 320.0f, 416.0f, M6_BRILHO_BLUR) > 0);
  confere(gfx_brilho_geracoes == 1 && gfx_brilho_fbo_trocas == 4,
          "padrao (b1 ON) usa 4 trocas de FBO (Dual Kawase)");

  setenv("NUVIO_OPT_OFF", "b10", 1);
  gfx_brilho_encerrar();
  gfx_brilho_geracoes = gfx_brilho_fbo_trocas = 0;
  assert(gfx_brilho_gerar(tPoster, 2.0f / 3.0f, 320.0f, 416.0f, M6_BRILHO_BLUR) > 0);
  confere(gfx_brilho_fbo_trocas == 4, "NUVIO_OPT_OFF=b10 nao desliga b1");

  setenv("NUVIO_OPT_OFF", "a2,b1,b3", 1);
  gfx_brilho_geracoes = gfx_brilho_fbo_trocas = 0;
  assert(gfx_brilho_gerar(tPoster, 2.0f / 3.0f, 320.0f, 416.0f, M6_BRILHO_BLUR) > 0);
  confere(gfx_brilho_fbo_trocas == 7, "NUVIO_OPT_OFF=a2,b1,b3 desliga b1 (7 trocas FBO)");

  setenv("NUVIO_OPT_OFF", "all", 1);
  gfx_brilho_encerrar();
  gfx_brilho_geracoes = gfx_brilho_fbo_trocas = 0;
  assert(gfx_brilho_gerar(tPoster, 2.0f / 3.0f, 320.0f, 416.0f, M6_BRILHO_BLUR) > 0);
  confere(gfx_brilho_fbo_trocas == 7, "NUVIO_OPT_OFF=all desliga b1 (7 trocas FBO)");
  unsetenv("NUVIO_OPT_OFF");

  if (access("/tmp/nuvio-opt-off", F_OK) != 0) {
    FILE *fOpt = fopen("/tmp/nuvio-opt-off", "w");
    assert(fOpt != NULL);
    fputs("b1\n", fOpt);
    fclose(fOpt);
    gfx_brilho_encerrar();
    gfx_brilho_geracoes = gfx_brilho_fbo_trocas = 0;
    assert(gfx_brilho_gerar(tPoster, 2.0f / 3.0f, 320.0f, 416.0f, M6_BRILHO_BLUR) > 0);
    confere(gfx_brilho_fbo_trocas == 7, "/tmp/nuvio-opt-off=b1 desliga b1 (7 trocas FBO)");
    unlink("/tmp/nuvio-opt-off");
    gfx_brilho_encerrar();
    gfx_brilho_geracoes = gfx_brilho_fbo_trocas = 0;
    assert(gfx_brilho_gerar(tPoster, 2.0f / 3.0f, 320.0f, 416.0f, M6_BRILHO_BLUR) > 0);
    confere(gfx_brilho_fbo_trocas == 4, "sem /tmp/nuvio-opt-off volta para b1 ON (4 trocas FBO)");
  }

  // 2) Sequencia de 15 quadros da mola de foco (Poster + Paisagem)
  int gerOffP = 0, fboOffP = 0, gerOnP = 0, fboOnP = 0;
  int gerOffL = 0, fboOffL = 0, gerOnL = 0, fboOnL = 0;
  setenv("NUVIO_OPT_OFF", "b1", 1);
  executarMola15(fbo, tPoster, 2.0f / 3.0f, 212.0f, 322.0f, 225.0f, 341.0f, &gerOffP, &fboOffP);
  executarMola15(fbo, tPais,   16.0f / 9.0f, 419.0f, 236.0f, 444.0f, 250.0f, &gerOffL, &fboOffL);
  unsetenv("NUVIO_OPT_OFF");
  executarMola15(fbo, tPoster, 2.0f / 3.0f, 212.0f, 322.0f, 225.0f, 341.0f, &gerOnP, &fboOnP);
  executarMola15(fbo, tPais,   16.0f / 9.0f, 419.0f, 236.0f, 444.0f, 250.0f, &gerOnL, &fboOnL);
  printf("Mola 15 quadros Poster:   OFF=%d ger / %d FBO  ->  ON=%d ger / %d FBO (-%.1f%%)\n",
         gerOffP, fboOffP, gerOnP, fboOnP, 100.0 * (fboOffP - fboOnP) / fboOffP);
  printf("Mola 15 quadros Paisagem: OFF=%d ger / %d FBO  ->  ON=%d ger / %d FBO (-%.1f%%)\n",
         gerOffL, fboOffL, gerOnL, fboOnL, 100.0 * (fboOffL - fboOnL) / fboOffL);
  confere(gerOffP == 15 && fboOffP == 105 && gerOnP == 1 && fboOnP == 4,
          "mola 15q Poster: 15->1 regeneracao, 105->4 trocas de FBO");
  confere(gerOffL == 15 && fboOffL == 105 && gerOnL == 1 && fboOnL == 4,
          "mola 15q Paisagem: 15->1 regeneracao, 105->4 trocas de FBO");

  // 3) 4 cartoes simultaneos em decaimento (H1 passo rapido)
  GLuint quatro[4] = { tPoster, tRico, tPais, tExtra };
  int ger4Off = 0, fbo4Off = 0, ger4On = 0, fbo4On = 0;
  setenv("NUVIO_OPT_OFF", "b1", 1);
  gfx_brilho_encerrar();
  gfx_brilho_geracoes = gfx_brilho_fbo_trocas = 0;
  for (int q = 0; q < 10; q++)
    for (int i = 0; i < 4; i++)
      assert(gfx_brilho_gerar(quatro[i], 0.7f, 320.0f, 416.0f, M6_BRILHO_BLUR) > 0);
  ger4Off = gfx_brilho_geracoes; fbo4Off = gfx_brilho_fbo_trocas;
  unsetenv("NUVIO_OPT_OFF");
  gfx_brilho_encerrar();
  gfx_brilho_geracoes = gfx_brilho_fbo_trocas = 0;
  for (int q = 0; q < 10; q++)
    for (int i = 0; i < 4; i++)
      assert(gfx_brilho_gerar(quatro[i], 0.7f, 320.0f, 416.0f, M6_BRILHO_BLUR) > 0);
  ger4On = gfx_brilho_geracoes; fbo4On = gfx_brilho_fbo_trocas;
  printf("H1 4 brilhos ativos (10q): OFF=%d ger / %d FBO -> ON=%d ger / %d FBO (-%.1f%%)\n",
         ger4Off, fbo4Off, ger4On, fbo4On, 100.0 * (fbo4Off - fbo4On) / fbo4Off);
  confere(ger4Off == 40 && fbo4Off == 280 && ger4On == 4 && fbo4On == 16,
          "4 brilhos simultaneos: 40->4 regeneracoes, 280->16 trocas de FBO");

  // 4) Invalida cache quando aspecto muda drasticamente (poster vs paisagem)
  gfx_brilho_encerrar();
  gfx_brilho_geracoes = 0;
  assert(gfx_brilho_gerar(tPoster, 2.0f / 3.0f, 320.0f, 416.0f, M6_BRILHO_BLUR) > 0);
  assert(gfx_brilho_gerar(tPoster, 2.0f / 3.0f, 630.0f, 305.0f, M6_BRILHO_BLUR) > 0);
  confere(gfx_brilho_geracoes == 2, "mudanca real de aspecto gera nova textura no cache");

  // 5) Comparacao visual pura (somente brilho, foco assentado) B1 OFF vs B1 ON
  unsigned char *imgOff = malloc((size_t)W * H * 4u);
  unsigned char *imgOn  = malloc((size_t)W * H * 4u);
  assert(imgOff && imgOn);

  setenv("NUVIO_OPT_OFF", "b1", 1);
  gfx_brilho_encerrar();
  desenharCenaAssentada(fbo, tPoster, tRico, tPais, NULL, 0);
  lerFboTopDown(imgOff);

  unsetenv("NUVIO_OPT_OFF");
  gfx_brilho_encerrar();
  desenharCenaAssentada(fbo, tPoster, tRico, tPais, NULL, 0);
  lerFboTopDown(imgOn);

  // Orientacao Y: halo acima do Poster deve ser vermelho; abaixo deve ser azul.
  double trOff, tgOff, tbOff, brOff, bgOff, bbOff;
  double trOn, tgOn, tbOn, brOn, bgOn, bbOn;
  mediaRegiao(imgOff, 240, 250, 400, 320, &trOff, &tgOff, &tbOff);
  mediaRegiao(imgOff, 240, 700, 400, 770, &brOff, &bgOff, &bbOff);
  mediaRegiao(imgOn,  240, 250, 400, 320, &trOn,  &tgOn,  &tbOn);
  mediaRegiao(imgOn,  240, 700, 400, 770, &brOn,  &bgOn,  &bbOn);
  printf("Halo Poster topo  OFF=(%.1f,%.1f,%.1f) ON=(%.1f,%.1f,%.1f)\n",
         trOff, tgOff, tbOff, trOn, tgOn, tbOn);
  printf("Halo Poster base  OFF=(%.1f,%.1f,%.1f) ON=(%.1f,%.1f,%.1f)\n",
         brOff, bgOff, bbOff, brOn, bgOn, bbOn);
  confere(trOff > tbOff + 20.0 && bbOff > brOff + 20.0 &&
          trOn > tbOn + 20.0 && bbOn > brOn + 20.0,
          "orientacao Y preservada (topo quente, base fria em OFF e ON)");

  // Diferenca de pixel OFF vs ON na regiao dos 3 brilhos (sem texto)
  double somaAbs = 0.0, somaQuad = 0.0;
  int maxDiff = 0, nPx = 0;
  for (int y = 140; y < 900; y++) {
    for (int x = 40; x < 1880; x++) {
      size_t idx = ((size_t)y * W + (size_t)x) * 4u;
      for (int c = 0; c < 3; c++) {
        int d = abs((int)imgOff[idx + c] - (int)imgOn[idx + c]);
        somaAbs += d;
        somaQuad += (double)d * (double)d;
        if (d > maxDiff) maxDiff = d;
      }
      nPx += 3;
    }
  }
  double mae = somaAbs / nPx;
  double rmse = sqrt(somaQuad / nPx);
  printf("Visual OFF vs ON (brilhos assentados): RGB_MAE=%.3f/255 RGB_RMSE=%.3f/255 RGB_MAX=%d/255\n",
         mae, rmse, maxDiff);
  confere(mae < 1.5 && rmse < 2.5 && maxDiff <= 12,
          "fidelidade visual B1 ON vs OFF dentro da tolerancia (MAE<1.5, MAX<=12)");

  // Borda externa do quad do brilho deve voltar ao fundo (sem recorte duro)
  double er, eg, eb;
  mediaRegiao(imgOn, 50, 120, 190, 160, &er, &eg, &eb);
  double bgR = 0.055 * 255.0, bgG = 0.058 * 255.0, bgB = 0.070 * 255.0;
  confere(fabs(er - bgR) < 2.0 && fabs(eg - bgG) < 2.0 && fabs(eb - bgB) < 2.0,
          "borda externa do brilho dissolve ate o fundo sem corte duro");

  // 6) Capturas PNG 1920x1080 em pt (sem credenciais) se outDir foi informado
  if (outDir && outDir[0]) {
    setenv("NUVIO_OPT_OFF", "b1", 1);
    gfx_brilho_encerrar();
    desenharCenaAssentada(fbo, tPoster, tRico, tPais,
                          "Brilho B1 OFF · Gaussiano 3x H+V (7 trocas FBO)", 1);
    lerFboTopDown(imgOff);
    salvarPngRgba(outDir, "b1-foco-assentado-off-pt", imgOff);

    unsetenv("NUVIO_OPT_OFF");
    gfx_brilho_encerrar();
    desenharCenaAssentada(fbo, tPoster, tRico, tPais,
                          "Brilho B1 ON · Dual Kawase (4 trocas FBO)", 1);
    lerFboTopDown(imgOn);
    salvarPngRgba(outDir, "b1-foco-assentado-on-pt", imgOn);

    gfx_brilho_encerrar();
    desenharSequenciaMola(fbo, tPoster, gerOffP, fboOffP, gerOnP, fboOnP);
    lerFboTopDown(imgOn);
    salvarPngRgba(outDir, "b1-mola-foco-seq-pt", imgOn);
  }

  free(imgOff);
  free(imgOn);
  gfx_brilho_encerrar();
  glDeleteTextures(1, &tPoster);
  glDeleteTextures(1, &tRico);
  glDeleteTextures(1, &tPais);
  glDeleteTextures(1, &tExtra);
  glDeleteFramebuffers(1, &fbo);
  glDeleteTextures(1, &fboTex);
  SDL_GL_DeleteContext(gl);
  SDL_DestroyWindow(win);
  SDL_Quit();
  printf("brilho_b1_fbo: %s\n", falhas ? "FALHA" : "ok");
  return falhas ? 1 : 0;
}
