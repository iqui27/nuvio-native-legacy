// B3: 1920x1080 GLES2 FBO verification for mediump Bayer 4x4 dither on
// GFX_VINHETA and GFX_GRAD4, comparing B3 OFF (highp Jimenez) vs B3 ON
// (mediump Bayer 4x4), runtime toggle (NUVIO_OPT_OFF & /tmp/nuvio-opt-off),
// anti-banding across full 1080p (including x>=1024 and y>=1024), and clean
// GLSL ES 1.00 compilation/linking.
#include "gfx.h"
#include "layout.h"
#include "ajustes.h"
#include "nv_tokens.h"
#include "text.h"
#include "tex_cache.h"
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

static unsigned char pxOff[W * H * 4];
static unsigned char pxOn[W * H * 4];
static unsigned char pxTmp[W * H * 4];
static GLuint fbo, fboTex;
static int falhas;

static void confere(int ok, const char *nome) {
  printf("%s: %s\n", ok ? "PASS" : "FAIL", nome);
  falhas += !ok;
}

static void lerFbo(unsigned char *dst) {
  glFinish();
  glBindFramebuffer(GL_FRAMEBUFFER, fbo);
  glReadPixels(0, 0, W, H, GL_RGBA, GL_UNSIGNED_BYTE, dst);
  assert(glGetError() == GL_NO_ERROR);
}

static const unsigned char *pxAt(const unsigned char *buf, int x, int y) {
  return buf + ((size_t)(H - 1 - y) * W + x) * 4;
}

static void salvarPng(const char *dir, const char *nome, const unsigned char *buf) {
  char path[512];
  SDL_Surface *sf;
  int y;
  if (!dir || !*dir) return;
  snprintf(path, sizeof path, "%s/%s", dir, nome);
  sf = SDL_CreateRGBSurfaceWithFormat(0, W, H, 32, SDL_PIXELFORMAT_RGBA32);
  assert(sf);
  for (y = 0; y < H; y++) {
    const unsigned char *src = buf + (size_t)(H - 1 - y) * W * 4;
    unsigned char *dst = (unsigned char *)sf->pixels + (size_t)y * sf->pitch;
    memcpy(dst, src, W * 4);
  }
  assert(IMG_SavePNG(sf, path) == 0);
  SDL_FreeSurface(sf);
  printf("png: %s\n", path);
}

static void desenharVinheta(void) {
  glBindFramebuffer(GL_FRAMEBUFFER, fbo);
  glViewport(0, 0, W, H);
  gfx_novo_quadro();
  glDisable(GL_SCISSOR_TEST);
  glClearColor(38.0f / 255.0f, 38.0f / 255.0f, 44.0f / 255.0f, 1.0f);
  glClear(GL_COLOR_BUFFER_BIT);
  gfx_rect((GfxRect){ 0, 0, NV_TELA_W, NV_TELA_H }, 0, GFX_VINHETA, 0.0f,
           0.35f, 1.0f, 0.0f,
           GFX_TOK_RGB(NV_C_FLOW00_VIGNETTE_EDGE),
           GFX_TOK_A(NV_C_FLOW00_VIGNETTE_EDGE));
}

static void desenharGrad4Simples(void) {
  const float posL[3] = { 0.0f, 0.38f, 0.72f };
  const unsigned corL[3] = {
    NV_C_FLOW00_HERO_SCRIM_95,
    NV_C_FLOW00_HERO_SCRIM_65,
    NV_C_FLOW00_HERO_SCRIM_OPEN
  };
  glBindFramebuffer(GL_FRAMEBUFFER, fbo);
  glViewport(0, 0, W, H);
  gfx_novo_quadro();
  glDisable(GL_SCISSOR_TEST);
  glClearColor(36.0f / 255.0f, 40.0f / 255.0f, 48.0f / 255.0f, 1.0f);
  glClear(GL_COLOR_BUFFER_BIT);
  gfx_degrade((GfxRect){ 0, 0, NV_TELA_W, NV_TELA_H }, 0.0f, 1, 3, posL, corL);
}

static void desenharGrad4Hero(void) {
  const float posL[3] = { 0.0f, 0.38f, 0.72f };
  const unsigned corL[3] = {
    NV_C_FLOW00_HERO_SCRIM_95,
    NV_C_FLOW00_HERO_SCRIM_65,
    NV_C_FLOW00_HERO_SCRIM_OPEN
  };
  const float posB[3] = { 0.50f, 0.86f, 1.0f };
  const unsigned corB[3] = {
    NV_C_FLOW00_HERO_SCRIM_OPEN,
    NV_C_FLOW00_HERO_SCRIM_90,
    NV_C_BG_NEUTRAL
  };
  glBindFramebuffer(GL_FRAMEBUFFER, fbo);
  glViewport(0, 0, W, H);
  gfx_novo_quadro();
  glDisable(GL_SCISSOR_TEST);
  glClearColor(36.0f / 255.0f, 40.0f / 255.0f, 48.0f / 255.0f, 1.0f);
  glClear(GL_COLOR_BUFFER_BIT);
  gfx_degrade((GfxRect){ 0, 0, NV_TELA_W, NV_TELA_H }, 0.0f, 1, 3, posL, corL);
  gfx_degrade((GfxRect){ 0, 0, NV_TELA_W, NV_TELA_H }, 0.0f, 0, 3, posB, corB);
}

static void desenharGrad4RampaEscura(void) {
  const float pos[4] = { 0.0f, 0.35f, 0.70f, 1.0f };
  const unsigned cor[4] = {
    0x0E0E11FFu,
    0x131317FFu,
    0x18181DFFu,
    0x1D1D23FFu
  };
  glBindFramebuffer(GL_FRAMEBUFFER, fbo);
  glViewport(0, 0, W, H);
  gfx_novo_quadro();
  glDisable(GL_SCISSOR_TEST);
  glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
  glClear(GL_COLOR_BUFFER_BIT);
  gfx_degrade((GfxRect){ 0, 0, NV_TELA_W, NV_TELA_H }, 0.0f, 0, 4, pos, cor);
}

typedef struct {
  int maxDiffRgb;
  int maxDiffA;
  double meanAbsRgb;
  double meanBiasRgb;
  long diffPixels;
} DiffStats;

static DiffStats comparar(const unsigned char *a, const unsigned char *b) {
  DiffStats s = { 0, 0, 0.0, 0.0, 0 };
  double sumAbs = 0.0, sumBias = 0.0;
  size_t total = (size_t)W * H;
  for (size_t i = 0; i < total; i++) {
    int changed = 0;
    for (int c = 0; c < 3; c++) {
      int d = (int)b[i * 4 + c] - (int)a[i * 4 + c];
      int ad = d < 0 ? -d : d;
      if (ad > s.maxDiffRgb) s.maxDiffRgb = ad;
      if (ad) changed = 1;
      sumAbs += ad;
      sumBias += d;
    }
    int da = (int)b[i * 4 + 3] - (int)a[i * 4 + 3];
    if (da < 0) da = -da;
    if (da > s.maxDiffA) s.maxDiffA = da;
    s.diffPixels += changed;
  }
  s.meanAbsRgb = sumAbs / ((double)total * 3.0);
  s.meanBiasRgb = sumBias / ((double)total * 3.0);
  return s;
}

typedef struct {
  double eqRatio;
  double maxBlkMeanDiff;
  int midMaxRun;
  long tilesTotal;
  long tilesBroken;
  long chgLeft;
  long chgRight;
  long chgBottom;
} BandStats;

static BandStats checarBanding(const unsigned char *bufOn, const unsigned char *bufOff,
                               int y0, int y1) {
  BandStats s = { 0.0, 0.0, 1, 0, 0, 0, 0, 0 };
  double eqSum = 0.0;
  int lines = 0;
  for (int y = y0; y < y1; y += 8) {
    long eq = 0;
    for (int x = 1; x < W; x++) {
      int cur = pxAt(bufOn, x, y)[2];
      int prev = pxAt(bufOn, x - 1, y)[2];
      if (cur == prev) eq++;
      else if (x < 1024) s.chgLeft++;
      else s.chgRight++;
    }
    eqSum += (double)eq / (W - 1);
    lines++;
  }
  for (int y = 0; y < H; y += 4) {
    double sumOn = 0.0, sumOff = 0.0;
    for (int dy = 0; dy < 4 && y + dy < H; dy++) {
      for (int x = 0; x < W; x++) {
        sumOn += pxAt(bufOn, x, y + dy)[2];
        sumOff += pxAt(bufOff, x, y + dy)[2];
      }
    }
    double mOn = sumOn / (4.0 * W);
    double mOff = sumOff / (4.0 * W);
    double bd = fabs(mOn - mOff);
    if (bd > s.maxBlkMeanDiff) s.maxBlkMeanDiff = bd;
    if (y >= y0 && y + 4 <= y1) {
      double frac = mOff - floor(mOff);
      if (frac >= 0.15 && frac <= 0.85) {
        for (int x = 0; x < W; x += 4) {
          int v0 = pxAt(bufOn, x, y)[2], diff = 0;
          for (int dy = 0; dy < 4 && !diff; dy++)
            for (int dx = 0; dx < 4; dx++)
              if (pxAt(bufOn, x + dx, y + dy)[2] != v0) { diff = 1; break; }
          s.tilesTotal++;
          s.tilesBroken += diff;
        }
      }
      if (frac >= 0.40 && frac <= 0.60) {
        for (int dy = 0; dy < 4; dy++) {
          int run = 1, best = 1;
          for (int x = 1; x < W; x++) {
            if (pxAt(bufOn, x, y + dy)[2] == pxAt(bufOn, x - 1, y + dy)[2]) run++;
            else { if (run > best) best = run; run = 1; }
          }
          if (run > best) best = run;
          if (best > s.midMaxRun) s.midMaxRun = best;
        }
      }
    }
  }
  for (int y = 1024; y < H; y++) {
    for (int x = 1025; x < W; x++) {
      if (pxAt(bufOn, x, y)[2] != pxAt(bufOn, x - 1, y)[2]) s.chgBottom++;
    }
  }
  s.eqRatio = lines ? eqSum / lines : 1.0;
  return s;
}

int main(void) {
  static char dir[] = "/tmp/nuvio-b3-dither-XXXXXX";
  char path[512];
  FILE *f;
  const char *dumpDir = getenv("NV_B3_DUMP_DIR");
  int testFile = getenv("NV_B3_TEST_FILE") && atoi(getenv("NV_B3_TEST_FILE")) != 0;
  int opt;

  assert(mkdtemp(dir));
  assert(setenv("NUVIO_DADOS", dir, 1) == 0);
  unsetenv("NUVIO_OPT_OFF");
  snprintf(path, sizeof path, "%s/ajustes.txt", dir);
  f = fopen(path, "w"); assert(f);
  fprintf(f, "idioma 0\nsuavizarDegradesLocal 0\n");
  fclose(f);

  SDL_SetHint("SDL_MAC_BACKGROUND_APP", "1");
  assert(SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER) == 0);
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
  SDL_Window *win = SDL_CreateWindow("b3-dither", 0, 0, 64, 64,
                                     SDL_WINDOW_OPENGL | SDL_WINDOW_HIDDEN);
  if (!win) { fprintf(stderr, "SDL_CreateWindow failed: %s\n", SDL_GetError()); assert(win); }
  SDL_GLContext ctx = SDL_GL_CreateContext(win);
  if (!ctx) { fprintf(stderr, "SDL_GL_CreateContext failed: %s\n", SDL_GetError()); assert(ctx); }
  printf("GL: %s | %s\n", (const char *)glGetString(GL_VERSION),
         (const char *)glGetString(GL_RENDERER));

  glGenTextures(1, &fboTex);
  glBindTexture(GL_TEXTURE_2D, fboTex);
  glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, W, H, 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
  glGenFramebuffers(1, &fbo);
  glBindFramebuffer(GL_FRAMEBUFFER, fbo);
  glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, fboTex, 0);
  assert(glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE);

  glViewport(0, 0, W, H);
  gfx_tamanho_alvo(W, H);
  assert(gfx_iniciar());
  assert(txt_iniciar("deploy/app", 1));
  tex_iniciar(64);
  ajustes_dir(dir);
  ajustes_iniciar();
  opt = ajustes_rapido_op("suavizarDegradesLocal");
  assert(opt >= 0);
  assert(ajustes_suavizar_degrades() == 1.0f);
  gfx_definir_efeitos_leves(0);

  // 1) GFX_VINHETA: B3 ON vs B3 OFF
  unsetenv("NUVIO_OPT_OFF");
  desenharVinheta(); lerFbo(pxOn);
  desenharVinheta(); lerFbo(pxTmp);
  confere(memcmp(pxOn, pxTmp, sizeof pxOn) == 0, "GFX_VINHETA B3 ON temporal determinism");

  assert(setenv("NUVIO_OPT_OFF", "b3", 1) == 0);
  desenharVinheta(); lerFbo(pxOff);
  {
    DiffStats d = comparar(pxOff, pxOn);
    printf("GFX_VINHETA OFF vs ON: maxDiffRgb=%d maxDiffA=%d meanAbsRgb=%.4f meanBiasRgb=%.4f diffPx=%ld\n",
           d.maxDiffRgb, d.maxDiffA, d.meanAbsRgb, d.meanBiasRgb, d.diffPixels);
    confere(d.diffPixels > 10000, "GFX_VINHETA B3 ON uses distinct Bayer 4x4 pattern vs highp Jimenez");
    confere(d.maxDiffRgb <= 2 && d.maxDiffA <= 2, "GFX_VINHETA OFF vs ON max per-pixel diff <= 2 LSB");
    confere(fabs(d.meanBiasRgb) <= 0.15, "GFX_VINHETA OFF vs ON signed mean bias <= 0.15 LSB");
  }
  salvarPng(dumpDir, "b3-vinheta-off.png", pxOff);
  salvarPng(dumpDir, "b3-vinheta-on.png", pxOn);

  // Check toggle parsing edge cases on GFX_VINHETA
  assert(setenv("NUVIO_OPT_OFF", "a1, B3, c2", 1) == 0);
  desenharVinheta(); lerFbo(pxTmp);
  confere(memcmp(pxTmp, pxOff, sizeof pxOff) == 0, "NUVIO_OPT_OFF token list (case-insensitive B3) disables B3");

  assert(setenv("NUVIO_OPT_OFF", "ALL", 1) == 0);
  desenharVinheta(); lerFbo(pxTmp);
  confere(memcmp(pxTmp, pxOff, sizeof pxOff) == 0, "NUVIO_OPT_OFF=ALL disables B3");

  assert(setenv("NUVIO_OPT_OFF", "a1,b2,b30,small", 1) == 0);
  desenharVinheta(); lerFbo(pxTmp);
  confere(memcmp(pxTmp, pxOn, sizeof pxOn) == 0, "NUVIO_OPT_OFF unrelated/prefix tokens keep B3 ON");

  if (testFile) {
    unsetenv("NUVIO_OPT_OFF");
    f = fopen("/tmp/nuvio-opt-off", "w"); assert(f);
    fprintf(f, "a2 b3\n"); fclose(f);
    desenharVinheta(); lerFbo(pxTmp);
    confere(memcmp(pxTmp, pxOff, sizeof pxOff) == 0, "/tmp/nuvio-opt-off with b3 disables B3");
    remove("/tmp/nuvio-opt-off");
    desenharVinheta(); lerFbo(pxTmp);
    confere(memcmp(pxTmp, pxOn, sizeof pxOn) == 0, "removing /tmp/nuvio-opt-off re-enables B3");
  }

  // 2a) GFX_GRAD4 single-pass veil: B3 ON vs B3 OFF
  unsetenv("NUVIO_OPT_OFF");
  desenharGrad4Simples(); lerFbo(pxOn);
  assert(setenv("NUVIO_OPT_OFF", "b3", 1) == 0);
  desenharGrad4Simples(); lerFbo(pxOff);
  {
    DiffStats d = comparar(pxOff, pxOn);
    printf("GFX_GRAD4 single OFF vs ON: maxDiffRgb=%d maxDiffA=%d meanAbsRgb=%.4f meanBiasRgb=%.4f diffPx=%ld\n",
           d.maxDiffRgb, d.maxDiffA, d.meanAbsRgb, d.meanBiasRgb, d.diffPixels);
    confere(d.diffPixels > 10000, "GFX_GRAD4 single B3 ON uses Bayer 4x4 vs highp Jimenez");
    confere(d.maxDiffRgb <= 2 && d.maxDiffA <= 2, "GFX_GRAD4 single OFF vs ON max per-pixel diff <= 2 LSB");
    confere(fabs(d.meanBiasRgb) <= 0.15, "GFX_GRAD4 single OFF vs ON signed mean bias <= 0.15 LSB");
  }

  // 2b) GFX_GRAD4 (Home M6 2-pass hero veils): B3 ON vs B3 OFF
  unsetenv("NUVIO_OPT_OFF");
  desenharGrad4Hero(); lerFbo(pxOn);
  assert(setenv("NUVIO_OPT_OFF", "b3", 1) == 0);
  desenharGrad4Hero(); lerFbo(pxOff);
  {
    DiffStats d = comparar(pxOff, pxOn);
    printf("GFX_GRAD4 hero OFF vs ON: maxDiffRgb=%d maxDiffA=%d meanAbsRgb=%.4f meanBiasRgb=%.4f diffPx=%ld\n",
           d.maxDiffRgb, d.maxDiffA, d.meanAbsRgb, d.meanBiasRgb, d.diffPixels);
    confere(d.diffPixels > 10000, "GFX_GRAD4 hero B3 ON uses Bayer 4x4 vs highp Jimenez");
    confere(d.maxDiffRgb <= 4 && d.maxDiffA <= 2, "GFX_GRAD4 2-pass hero OFF vs ON max per-pixel diff <= 4 LSB");
    confere(fabs(d.meanBiasRgb) <= 0.15, "GFX_GRAD4 hero OFF vs ON signed mean bias <= 0.15 LSB");
  }
  salvarPng(dumpDir, "b3-grad4-hero-off.png", pxOff);
  salvarPng(dumpDir, "b3-grad4-hero-on.png", pxOn);

  // 3) GFX_GRAD4 slow dark 4-stop ramp (17..35 over 1080 rows): anti-banding & x>=1024/y>=1024 precision
  unsetenv("NUVIO_OPT_OFF");
  desenharGrad4RampaEscura(); lerFbo(pxOn);
  assert(setenv("NUVIO_OPT_OFF", "b3", 1) == 0);
  desenharGrad4RampaEscura(); lerFbo(pxOff);
  {
    DiffStats d = comparar(pxOff, pxOn);
    BandStats bOn = checarBanding(pxOn, pxOff, 80, 1000);
    BandStats bOff = checarBanding(pxOff, pxOff, 80, 1000);
    printf("GFX_GRAD4 rampa OFF vs ON: maxDiffRgb=%d meanAbsRgb=%.4f meanBiasRgb=%.4f maxBlkMeanDiff=%.4f\n",
           d.maxDiffRgb, d.meanAbsRgb, d.meanBiasRgb, bOn.maxBlkMeanDiff);
    printf("GFX_GRAD4 rampa banding ON:  eq=%.1f%% tiles=%ld/%ld midMaxRun=%d chgLeft=%ld chgRight=%ld chgBottom=%ld\n",
           bOn.eqRatio * 100.0, bOn.tilesBroken, bOn.tilesTotal, bOn.midMaxRun,
           bOn.chgLeft, bOn.chgRight, bOn.chgBottom);
    printf("GFX_GRAD4 rampa banding OFF: eq=%.1f%% tiles=%ld/%ld midMaxRun=%d chgLeft=%ld chgRight=%ld chgBottom=%ld\n",
           bOff.eqRatio * 100.0, bOff.tilesBroken, bOff.tilesTotal, bOff.midMaxRun,
           bOff.chgLeft, bOff.chgRight, bOff.chgBottom);
    confere(d.maxDiffRgb <= 1, "GFX_GRAD4 opaque dark ramp OFF vs ON max diff <= 1 LSB");
    confere(fabs(d.meanBiasRgb) <= 0.10, "GFX_GRAD4 opaque dark ramp signed mean bias <= 0.10 LSB");
    confere(bOn.maxBlkMeanDiff <= 0.10, "GFX_GRAD4 B3 ON 4-row block mean error <= 0.10 LSB across 1080p");
    confere(bOn.eqRatio <= 0.85 && bOn.tilesTotal > 50000 && bOn.tilesBroken == bOn.tilesTotal && bOn.midMaxRun <= 4,
            "GFX_GRAD4 B3 ON breaks 100% of fractional 4x4 tiles (midMaxRun <= 4)");
    confere(bOn.chgLeft > 5000 && bOn.chgRight > 4000 && bOn.chgBottom > 5000,
            "GFX_GRAD4 B3 ON has active transitions across x<1024, x>=1024, and y>=1024");
  }
  salvarPng(dumpDir, "b3-rampa-escura-off.png", pxOff);
  salvarPng(dumpDir, "b3-rampa-escura-on.png", pxOn);

  // Verify uDither=0 produces flat rows and uLeve=1 runs cleanly under B3 ON
  unsetenv("NUVIO_OPT_OFF");
  assert(ajustes_rapido_passo(opt, 1));
  assert(ajustes_rapido_passo(opt, 1));
  assert(ajustes_suavizar_degrades() == 0.0f);
  desenharGrad4RampaEscura(); lerFbo(pxTmp);
  {
    long same = 0;
    for (int x = 1; x < W; x++) same += (pxAt(pxTmp, x, 540)[2] == pxAt(pxTmp, x - 1, 540)[2]);
    confere(same == W - 1, "GFX_GRAD4 B3 ON honors uDither=0 (flat rows)");
  }
  assert(ajustes_rapido_passo(opt, 1));
  assert(ajustes_suavizar_degrades() == 1.0f);
  gfx_definir_efeitos_leves(1);
  desenharVinheta(); lerFbo(pxTmp);
  desenharGrad4Hero(); lerFbo(pxTmp);
  confere(glGetError() == GL_NO_ERROR, "GFX_VINHETA and GFX_GRAD4 with uLeve=1 have zero GL errors");

  gfx_encerrar();
  glDeleteFramebuffers(1, &fbo);
  glDeleteTextures(1, &fboTex);
  SDL_GL_DeleteContext(ctx);
  SDL_DestroyWindow(win);
  SDL_Quit();

  if (falhas) {
    printf("b3_dither_bayer: %d falha(s)\n", falhas);
    return 1;
  }
  printf("b3_dither_bayer: PASS\n");
  return 0;
}
