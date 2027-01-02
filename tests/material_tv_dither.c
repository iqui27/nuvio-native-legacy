// TV 2.1 Material Dither verification (M5): tests highp/light Bayer 2x2 noise,
// zero-mean accuracy on dark ramps, GFX_ARTE without +bias, upscaled GFX_MINI,
// GFX_VEU_CSS smooth fade without 20 px stairsteps, and GFX_VIDRO uDither Off/Normal/Forte.
#include "gfx.h"
#include "ajustes.h"
#include "layout.h"
#include "text.h"
#include "tex_cache.h"
#include <SDL2/SDL.h>
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define W 1920
#define H 1080
static unsigned char pxA[W * H * 4], pxB[W * H * 4];
static GLuint fbo, fboTex;
static int falhas;

static void confere(int ok, const char *nome) {
  printf("%s: %s\n", ok ? "PASS" : "FAIL", nome);
  falhas += !ok;
}

static void ler(unsigned char *dst) {
  glFinish();
  glBindFramebuffer(GL_FRAMEBUFFER, fbo);
  glReadPixels(0, 0, W, H, GL_RGBA, GL_UNSIGNED_BYTE, dst);
  assert(glGetError() == GL_NO_ERROR);
}

static const unsigned char *pxAt(const unsigned char *buf, int x, int y) {
  return buf + ((size_t)(H - 1 - y) * W + x) * 4;
}

static double smoothstepd(double e0, double e1, double x) {
  double t = (x - e0) / (e1 - e0);
  if (t < 0.0) t = 0.0;
  if (t > 1.0) t = 1.0;
  return t * t * (3.0 - 2.0 * t);
}

int main(void) {
  static char dir[] = "/tmp/nuvio-mat-dither-XXXXXX";
  char path[512];
  FILE *f;
  GLuint grayTex;
  int opt;

  assert(mkdtemp(dir));
  assert(setenv("NUVIO_DADOS", dir, 1) == 0);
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
  SDL_Window *w = SDL_CreateWindow("material-tv-dither", 0, 0, 64, 64, SDL_WINDOW_OPENGL | SDL_WINDOW_HIDDEN);
  assert(w && SDL_GL_CreateContext(w));

  glGenTextures(1, &fboTex); glBindTexture(GL_TEXTURE_2D, fboTex);
  glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, W, H, 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
  glGenFramebuffers(1, &fbo); glBindFramebuffer(GL_FRAMEBUFFER, fbo);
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

  // 1x1 50% gray texture (128,128,128,255) for GFX_ARTE veil test
  { unsigned char pix[4] = { 128, 128, 128, 255 };
    glGenTextures(1, &grayTex); glBindTexture(GL_TEXTURE_2D, grayTex);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, 1, 1, 0, GL_RGBA, GL_UNSIGNED_BYTE, pix);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST); }

  // Warm up >= 3 frames so GFX_VIDRO program compiles cleanly
  for (int i = 0; i < 3; i++) {
    glBindFramebuffer(GL_FRAMEBUFFER, fbo); glViewport(0, 0, W, H);
    gfx_novo_quadro(); glClearColor(0.05f, 0.05f, 0.06f, 1.0f); glClear(GL_COLOR_BUFFER_BIT);
  }

  // 1) GFX_VEU_CSS vertical dark ramp: both uLeve=0 and uLeve=1 break bands on BOTH even & odd rows
  for (int leve = 0; leve < 2; leve++) {
    gfx_definir_efeitos_leves(leve);
    for (int rep = 0; rep < 2; rep++) {
      glBindFramebuffer(GL_FRAMEBUFFER, fbo); glViewport(0, 0, W, H);
      gfx_novo_quadro(); glDisable(GL_SCISSOR_TEST);
      glClearColor(0.04f, 0.04f, 0.05f, 1.0f); glClear(GL_COLOR_BUFFER_BIT);
      gfx_rect((GfxRect){0, 0, W, H}, 0, GFX_VEU_CSS, 1.0f, 0.0f, 1.0f, 0.0f, 0.14f, 0.14f, 0.16f, 0.65f);
      ler(rep == 0 ? pxA : pxB);
    }
    confere(memcmp(pxA, pxB, sizeof pxA) == 0, leve ? "GFX_VEU_CSS light bit-exact temporal determinism" : "GFX_VEU_CSS full bit-exact temporal determinism");

    long evenChg = 0, oddChg = 0;
    double errSum = 0.0;
    int cnt = 0, maxErr = 0;
    for (int y = 400; y < 560; y++) {
      for (int x = 500; x < 660; x++) {
        const unsigned char *p = pxAt(pxA, x, y);
        const unsigned char *q = pxAt(pxA, x + 1, y);
        if (x < 659) {
          if (p[0] != q[0]) { if (y & 1) oddChg++; else evenChg++; }
        }
        if (y >= 448 && y < 512 && x >= 548 && x < 612) {
          double d = 1.0 - (y + 0.5) / H;
          double g = 1.0 - smoothstepd(0.0, 1.0, d);
          double a = 0.65 * g;
          double expG = 255.0 * ((1.0 - a) * 0.04 + a * 0.14);
          double diff = (double)p[1] - expG;
          int ad = (int)fabs(diff + 0.5);
          if (ad > maxErr) maxErr = ad;
          errSum += diff;
          cnt++;
        }
      }
    }
    double meanBias = errSum / cnt;
    printf("veu leve=%d evenChg=%ld oddChg=%ld meanBias=%.3f maxErr=%d\n",
           leve, evenChg, oddChg, meanBias, maxErr);
    confere(evenChg > 150 && oddChg > 150, leve ? "GFX_VEU_CSS light breaks bands on both even and odd scanlines" : "GFX_VEU_CSS full breaks bands on both even and odd scanlines");
    confere(fabs(meanBias) <= 0.5 && maxErr <= 2, leve ? "GFX_VEU_CSS light zero-mean <=0.5 LSB" : "GFX_VEU_CSS full zero-mean <=0.5 LSB");
  }

  // 2) GFX_ARTE with veil (uFoco=0.5, parx=0.25, pary=0.25): check zero-mean symmetric dither (no +bias)
  gfx_definir_efeitos_leves(0);
  {
    glBindFramebuffer(GL_FRAMEBUFFER, fbo); glViewport(0, 0, W, H);
    gfx_novo_quadro(); glDisable(GL_SCISSOR_TEST);
    glClearColor(0, 0, 0, 1); glClear(GL_COLOR_BUFFER_BIT);
    gfx_rect((GfxRect){0, 0, W, H}, grayTex, GFX_ARTE, 0.5f, 0.25f, 0.25f, 0.0f, 1, 1, 1, 1);
    ler(pxA);
    double sumErr = 0.0;
    int neg = 0, pos = 0, n = 0;
    for (int y = 400; y < 464; y++) {
      for (int x = 928; x < 992; x++) {
        double ux = (x + 0.5) / W;
        double side = ux < 0.5 ? 0.25 * (1.0 - 2.0 * ux) : 0.25 * (2.0 * ux - 1.0);
        double v = 0.5 + 0.5 * side;
        double expV = (128.0 / 255.0) * (1.0 - v) * 255.0;
        double diff = (double)pxAt(pxA, x, y)[0] - expV;
        if (diff < -0.1) neg++;
        if (diff > 0.1) pos++;
        sumErr += diff;
        n++;
      }
    }
    printf("GFX_ARTE veil meanBias=%.3f neg=%d pos=%d\n", sumErr / n, neg, pos);
    confere(fabs(sumErr / n) <= 0.5 && neg > 0 && pos > 0, "GFX_ARTE veil symmetric zero-mean dither (no +bias)");
  }

  // 3) GFX_MINI 240x135 upscaled 8x to 1920x1080 breaks quantized 8-bit FBO plateaus
  {
    GfxMini m = {0};
    unsigned char ramp[135 * 4];
    GLuint rampTex;
    for (int y = 0; y < 135; y++) {
      unsigned char v = (unsigned char)(16 + y);
      ramp[y * 4 + 0] = v; ramp[y * 4 + 1] = v; ramp[y * 4 + 2] = v + 1; ramp[y * 4 + 3] = 255;
    }
    glGenTextures(1, &rampTex); glBindTexture(GL_TEXTURE_2D, rampTex);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, 1, 135, 0, GL_RGBA, GL_UNSIGNED_BYTE, ramp);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    assert(gfx_mini_alvo(&m, 240, 135));
    glBindFramebuffer(GL_FRAMEBUFFER, fbo); glViewport(0, 0, W, H);
    gfx_novo_quadro(); glDisable(GL_SCISSOR_TEST);
    gfx_mini_comecar(&m, 0, 0, 240.0f / W);
    gfx_tex_aspect_atual = 0.0f;
    gfx_rect((GfxRect){0, 0, W, H}, rampTex, GFX_SNAP, 0, 0, 0, 0, 1, 1, 1, 1);
    gfx_mini_terminar();

    // First verify Off (2) leaves flat rows (1920 px), then Forte (1) breaks them
    assert(ajustes_rapido_passo(opt, 1)); assert(ajustes_rapido_passo(opt, 1));
    assert(ajustes_suavizar_degrades() == 0.0f);
    glBindFramebuffer(GL_FRAMEBUFFER, fbo); glViewport(0, 0, W, H);
    glClearColor(0, 0, 0, 1); glClear(GL_COLOR_BUFFER_BIT);
    gfx_mini_desenhar(&m, (GfxRect){0, 0, W, H}, 0, 1);
    ler(pxB);
    long sameOff = 0;
    for (int x = 1; x < W; x++) sameOff += (pxAt(pxB, x, 200)[1] == pxAt(pxB, x - 1, 200)[1]);
    confere(sameOff == W - 1, "GFX_MINI uDither=0 preserves exact flat rows");

    assert(ajustes_rapido_passo(opt, 1)); assert(ajustes_rapido_passo(opt, 1));
    assert(ajustes_suavizar_degrades() == 2.0f);
    glBindFramebuffer(GL_FRAMEBUFFER, fbo); glViewport(0, 0, W, H);
    glClearColor(0, 0, 0, 1); glClear(GL_COLOR_BUFFER_BIT);
    gfx_mini_desenhar(&m, (GfxRect){0, 0, W, H}, 0, 1);
    ler(pxA);
    double eq = 0.0;
    int maxRun = 0, lines = 0;
    for (int lin = 0; lin < 12; lin++) {
      int y = 120 + lin * 72, run = 1, best = 1;
      long same = 0;
      for (int x = 1; x < W; x++) {
        if (pxAt(pxA, x, y)[1] == pxAt(pxA, x - 1, y)[1]) { same++; run++; }
        else { if (run > best) best = run; run = 1; }
      }
      if (run > best) best = run;
      if (best > maxRun) maxRun = best;
      eq += (double)same / (W - 1);
      lines++;
    }
    eq /= lines;
    printf("GFX_MINI upscaled eq=%.1f%% maxRun=%d\n", eq * 100.0, maxRun);
    confere(eq <= 0.85 && maxRun <= 32, "GFX_MINI upscaled breaks 8-bit ramp plateaus");
    assert(ajustes_rapido_passo(opt, -1));
    assert(ajustes_suavizar_degrades() == 1.0f);
    gfx_mini_liberar(&m);
    glDeleteTextures(1, &rampTex);
  }

  // 4) tvSombra horizontal GFX_VEU_CSS (300 px wide) has no 20 px flat plateaus
  {
    glBindFramebuffer(GL_FRAMEBUFFER, fbo); glViewport(0, 0, W, H);
    gfx_novo_quadro(); glDisable(GL_SCISSOR_TEST);
    glClearColor(0.5f, 0.5f, 0.5f, 1.0f); glClear(GL_COLOR_BUFFER_BIT);
    gfx_rect((GfxRect){400, 0, 300, H}, 0, GFX_VEU_CSS, 1.0f, 2.0f, 1.0f, 0.0f, 0, 0, 0, 0.22f);
    ler(pxA);
    int left = pxAt(pxA, 405, 540)[1];
    int mid = pxAt(pxA, 550, 540)[1];
    int right = pxAt(pxA, 695, 540)[1];
    int run = 1, maxRun = 1;
    for (int x = 440; x < 660; x++) {
      if (pxAt(pxA, x, 540)[1] == pxAt(pxA, x - 1, 540)[1]) { run++; if (run > maxRun) maxRun = run; }
      else run = 1;
    }
    printf("tvSombra ramp left=%d mid=%d right=%d midMaxRun=%d\n", left, mid, right, maxRun);
    confere(left < mid && mid < right && maxRun < 16, "GFX_VEU_CSS horizontal fade smooth without 20px steps");
  }

  // 5) GFX_VIDRO vd_dither honors suavizarDegradesLocal (0=Normal, 1=Forte, 2=Off)
  {
    int var[3] = {0, 0, 0};
    for (int step = 0; step < 3; step++) {
      int setting = (step == 0) ? 0 : (step == 1) ? 1 : 2;
      if (step) assert(ajustes_rapido_passo(opt, 1));
      assert(ajustes_suavizar_degrades() == (setting == 2 ? 0.0f : setting == 1 ? 2.0f : 1.0f));
      for (int rep = 0; rep < 2; rep++) {
        glBindFramebuffer(GL_FRAMEBUFFER, fbo); glViewport(0, 0, W, H);
        gfx_novo_quadro(); glDisable(GL_SCISSOR_TEST);
        glClearColor(0.25f, 0.25f, 0.28f, 1.0f); glClear(GL_COLOR_BUFFER_BIT);
        gfx_material_tv((GfxRect){200, 200, 600, 400}, 28.0f, GFX_MAT_ILHA, 1.0f);
        ler(rep == 0 ? pxA : pxB);
      }
      confere(memcmp(pxA, pxB, sizeof pxA) == 0, setting == 2 ? "GFX_VIDRO dither=Off bit-exact" : setting == 1 ? "GFX_VIDRO dither=Forte bit-exact" : "GFX_VIDRO dither=Normal bit-exact");
      int diffs = 0;
      for (int y = 380; y < 440; y++) {
        for (int x = 420; x < 580; x++) {
          diffs += pxAt(pxA, x, y)[1] != pxAt(pxA, x + 1, y)[1];
        }
      }
      var[setting] = diffs;
    }
    printf("GFX_VIDRO interior diffs: Normal=%d Forte=%d Off=%d\n", var[0], var[1], var[2]);
    confere(var[0] > 0 && var[1] >= var[0] && var[2] <= var[0] / 4, "GFX_VIDRO vd_dither scales with uDither and disables when Off");
  }

  printf("material_tv_dither: %d falha(s)\n", falhas);
  return falhas ? 1 : 0;
}
