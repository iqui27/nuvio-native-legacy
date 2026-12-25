// M2 Contrast & Solid Hierarchy test across Backdrops, Accents, Tier B & C,
// Focused Rows (P1-13), and Video Hole Transparency.
#include "gfx.h"
#include "ajustes.h"
#include "corviva.h"
#include "dados.h"
#include "layout.h"
#include "tela21.h"
#include <SDL2/SDL.h>
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

extern void ajustes_teste_vidro_env(void);

static double srgbToLin(double c) {
  return c <= 0.04045 ? c / 12.92 : pow((c + 0.055) / 1.055, 2.4);
}

static double relLum(const unsigned char rgb[4]) {
  return 0.2126 * srgbToLin(rgb[0] / 255.0) +
         0.7152 * srgbToLin(rgb[1] / 255.0) +
         0.0722 * srgbToLin(rgb[2] / 255.0);
}

static double contrastRatio(double l1, double l2) {
  double hi = l1 > l2 ? l1 : l2;
  double lo = l1 < l2 ? l1 : l2;
  return (hi + 0.05) / (lo + 0.05);
}

static void readCenter(GfxRect r, unsigned char out[4]) {
  int cx = (int)(r.x + r.w * 0.5f);
  int cy = 1080 - 1 - (int)(r.y + r.h * 0.5f);
  glFinish();
  glReadPixels(cx, cy, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, out);
}

static void readPixel(int x, int y, unsigned char out[4]) {
  glFinish();
  glReadPixels(x, 1080 - 1 - y, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, out);
}

static void setGlassStateEx(const char *dir, int glass, int fosco, int focoAcento, int tema, int contorno) {
  static int migrationReady;
  char cfg[512];
  FILE *f;
  snprintf(cfg, sizeof cfg, "%s/ajustes.txt", dir);
  if (!migrationReady) {
    f = fopen(cfg, "w");
    assert(f);
    fputs("vidroContornoLocal 1\n", f);
    fclose(f);
    ajustes_dir(dir);
    migrationReady = 1;
  }
  f = fopen(cfg, "w");
  assert(f);
  fprintf(f, "performanceAutoVersaoLocal 1\nvidroLocal %d\nvidroContornoLocal %d\nfocoAcentoLocal %d\nselected_theme %d\n",
          glass ? 2 : 1, contorno ? 0 : 1, focoAcento ? 0 : 1, tema);
  fclose(f);
  ajustes_dir(dir);
  if (glass) {
    setenv("NUVIO_SHOT_VIDRO_FOSCO", fosco ? "1" : "0", 1);
    ajustes_teste_vidro_env();
  } else {
    unsetenv("NUVIO_SHOT_VIDRO_FOSCO");
  }
}

static void setGlassState(const char *dir, int glass, int fosco, int focoAcento, int tema) {
  setGlassStateEx(dir, glass, fosco, focoAcento, tema, 0);
}

static int checkSolidSeat(const char *dir, GfxRect panel) {
  unsigned char pixels[2][3][4];
  const float backgrounds[2] = { 0.0f, 1.0f };
  int points[3][2] = {
    { (int)panel.x, (int)(panel.y + panel.h * 0.5f) },
    { (int)panel.x + 5, (int)(panel.y + panel.h * 0.5f) },
    { (int)(panel.x + panel.w * 0.5f), (int)(panel.y + panel.h * 0.5f) },
  };
  setGlassState(dir, 1, 1, 0, 0);
  for (int bg = 0; bg < 2; bg++) {
    gfx_novo_quadro();
    glClearColor(backgrounds[bg], backgrounds[bg], backgrounds[bg], 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);
    t21_ilha_solida(panel, 28.0f, 1.0f);
    for (int i = 0; i < 3; i++) readPixel(points[i][0], points[i][1], pixels[bg][i]);
  }
  for (int i = 0; i < 3; i++) for (int c = 0; c < 3; c++) {
    int delta = abs((int)pixels[0][i][c] - (int)pixels[1][i][c]);
    if (delta > 8) {
      fprintf(stderr, "FAIL solid seat opacity point=%d channel=%d background delta=%d\n", i, c, delta);
      return 1;
    }
  }
  for (int bg = 0; bg < 2; bg++) for (int c = 0; c < 3; c++) {
    int delta = abs((int)pixels[bg][0][c] - (int)pixels[bg][1][c]);
    if (delta > 12) {
      fprintf(stderr, "FAIL solid seat rim bg=%d channel=%d edge/inner delta=%d\n", bg, c, delta);
      return 1;
    }
  }
  puts("PASS solid seat stays opaque (.98 alpha) and rimless over black/white backdrops");
  return 0;
}

static int checkFocusRim(const char *dir) {
  static const int darkThemes[] = { 1, 19, 6, 5, 4, 20, 2, 21, 3 };
  GfxRect focus = { 400.0f, 300.0f, 600.0f, 90.0f };
  layout_modo_definir(0);
  if (!layout_tv_ativo()) {
    fprintf(stderr, "FAIL focus rim regression did not enter the TV layout\n");
    return 1;
  }
  for (size_t i = 0; i < sizeof darkThemes / sizeof *darkThemes; i++) {
    unsigned char offFill[4], offEdge[4], fill[4], rim[4];
    setGlassStateEx(dir, 1, 1, 1, darkThemes[i], 0);
    if (!ajustes_vidro() || ajustes_vidro_contorno() || !ajustes_foco_acento()) {
      fprintf(stderr, "FAIL focus rim setup theme=%d glass/outline-off/accent inactive\n", darkThemes[i]);
      return 1;
    }
    gfx_novo_quadro();
    glClearColor(0.08f, 0.085f, 0.10f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);
    if (!gfx_foco_placa(focus, 0.5f, 1.0f, 1.0f)) {
      fprintf(stderr, "FAIL TV focus plate missing with outline off for theme=%d\n", darkThemes[i]);
      return 1;
    }
    readPixel(430, 345, offFill);
    readPixel(400, 345, offEdge);
    int edgeDelta = 0;
    for (int c = 0; c < 3; c++) {
      int delta = abs((int)offEdge[c] - (int)offFill[c]);
      if (delta > edgeDelta) edgeDelta = delta;
    }
    printf("TV focus theme=%d outline=off edge=%d,%d,%d fill=%d,%d,%d delta=%d\n",
           darkThemes[i], offEdge[0], offEdge[1], offEdge[2], offFill[0], offFill[1], offFill[2], edgeDelta);
    if (edgeDelta > 8) {
      fprintf(stderr, "FAIL TV focus outline off drew an accent rim theme=%d delta=%d\n",
              darkThemes[i], edgeDelta);
      return 1;
    }

    setGlassStateEx(dir, 1, 1, 1, darkThemes[i], 1);
    if (!ajustes_vidro() || !ajustes_vidro_contorno() || !ajustes_foco_acento()) {
      fprintf(stderr, "FAIL focus rim setup theme=%d glass/outline-on/accent inactive\n", darkThemes[i]);
      return 1;
    }
    gfx_novo_quadro();
    glClearColor(0.08f, 0.085f, 0.10f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);
    if (!gfx_foco_placa(focus, 0.5f, 1.0f, 1.0f)) {
      fprintf(stderr, "FAIL TV focus plate missing with outline on for theme=%d\n", darkThemes[i]);
      return 1;
    }
    readPixel(430, 345, fill);
    readPixel(400, 345, rim);
    double contrast = contrastRatio(relLum(fill), relLum(rim));
    printf("TV focus theme=%d rim=%d,%d,%d fill=%d,%d,%d contrast=%.2f:1\n",
           darkThemes[i], rim[0], rim[1], rim[2], fill[0], fill[1], fill[2], contrast);
    if (contrast < 3.0) {
      fprintf(stderr, "FAIL TV focus rim contrast theme=%d: %.2f:1 (<3:1)\n", darkThemes[i], contrast);
      return 1;
    }
  }
  puts("PASS TV focus contour OFF renders no accent rim on every fixed deep accent theme");
  puts("PASS TV focus rim meets 3:1 on every fixed deep accent theme");
  return 0;
}

// The fill shader adds relief after the palette has chosen the text colour.
// Read the opaque label area, away from the antialiased edge of the pill.
// NUVIO_MATERIAL_TV_CHECK=gradient-ink FAROL_SHOT_FONTE=tests/material_tv_contraste.c bash tests/farol_shot.sh
static int checkGradientInk(const char *dir) {
  static const unsigned char colors[][4] = { {255, 230, 26, 255}, {255, 26, 153, 255} };
  static const char *const keys[] = { "art/light", "art/deep" };
  const GfxRect rect = {760, 506, 400, 68};
  unsigned char image[64 * 64][4], pixels[24 * 240][4];
  double worst[2] = {INFINITY, INFINITY};
  setGlassState(dir, 0, 0, 1, 14);
  assert(ajustes_cor_viva() == CORVIVA_GRADIENTE);
  corviva_zerar();
  for (int i = 0; i < 2; i++) {
    CorvivaPaleta palette;
    for (int j = 0; j < 64 * 64; j++) memcpy(image[j], colors[i], 4);
    assert(corviva_extrair(image[0], 64, 64, 64 * 4, &palette));
    corviva_anotar(keys[i], &palette);
  }
  for (int frame = 0; frame < 140; frame++) {
    int deep = frame >= 20 && frame < 80;
    corviva_definir(keys[deep], CORVIVA_HOME);
    corviva_quadro(1.0f / 60, CORVIVA_GRADIENTE, 0, frame < 20);
    if (frame < 19) continue;
    assert(nv_grad_ativo);
    float r, g, b;
    ajustes_acento(&r, &g, &b);
    int ink = ajustes_tinta_foco();
    int white = ink == 255;
    double lum = srgbToLin(ink / 255.0);
    gfx_novo_quadro();
    glClear(GL_COLOR_BUFFER_BIT);
    gfx_cor(rect, 0.5f, r, g, b, 1.0f);
    glReadPixels(840, 528, 240, 24, GL_RGBA, GL_UNSIGNED_BYTE, pixels);
    assert(glGetError() == GL_NO_ERROR);
    for (int i = 0; i < 24 * 240; i++) {
      assert(pixels[i][3] == 255);
      worst[white] = fmin(worst[white], contrastRatio(lum, relLum(pixels[i])));
    }
    if (frame == 19 || frame == 79 || frame == 139) {
      assert(white == deep);
      // A flat accent would pass the ratio check without rendering the gradient.
      int delta = 0;
      for (int k = 0; k < 3; k++) delta += abs(pixels[0][k] - pixels[239][k]);
      assert(delta > 5);
    }
  }
  corviva_zerar();
  printf("TV gradient minimum contrast: dark %.3f:1, white %.3f:1\n", worst[0], worst[1]);
  return worst[0] < 4.5 || worst[1] < 4.5;
}

int main(void) {
  static char dir[] = "/tmp/nuvio-mat-ctr-XXXXXX";
  assert(mkdtemp(dir));
  setenv("NUVIO_DADOS", dir, 1);
  assert(SDL_Init(SDL_INIT_VIDEO) == 0);
#ifdef NV_LINUX_DESKTOP
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_ES);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 0);
#else
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 1);
#endif
  SDL_Window *win = SDL_CreateWindow("material_tv_contraste", 0, 0, 64, 64, SDL_WINDOW_OPENGL | SDL_WINDOW_HIDDEN);
  assert(win && SDL_GL_CreateContext(win));
  layout_modo_definir(0);
  layout_tela_definir(1920, 1080);

  GLuint tex, fbo;
  glGenTextures(1, &tex);
  glBindTexture(GL_TEXTURE_2D, tex);
  glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, 1920, 1080, 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL);
  glGenFramebuffers(1, &fbo);
  glBindFramebuffer(GL_FRAMEBUFFER, fbo);
  glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, tex, 0);
  assert(glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE);
  glViewport(0, 0, 1920, 1080);
  gfx_tamanho_alvo(1920, 1080);
  assert(gfx_iniciar());
  dados_iniciar(dir);
  const char *only = getenv("NUVIO_MATERIAL_TV_CHECK");
  if (only) {
    int failures = 1;
    if (!strcmp(only, "solid-seat")) failures = checkSolidSeat(dir, (GfxRect){200, 200, 600, 300});
    else if (!strcmp(only, "focus-rim")) failures = checkFocusRim(dir);
    else if (!strcmp(only, "gradient-ink")) failures = checkGradientInk(dir);
    else fprintf(stderr, "FAIL unknown NUVIO_MATERIAL_TV_CHECK=%s\n", only);
    glDeleteFramebuffers(1, &fbo);
    glDeleteTextures(1, &tex);
    return failures;
  }

  const unsigned char pInk[4] = { 243, 242, 239, 255 }; // #F3F2EF
  const unsigned char sInk[4] = { 196, 200, 208, 255 }; // ~#C4C8D0
  const double lp = relLum(pInk), ls = relLum(sInk);

  const float bgs[4][3] = {
    { 0.0f, 0.0f, 0.0f },
    { 0.5f, 0.5f, 0.5f },
    { 1.0f, 1.0f, 1.0f },
    { 0.95f, 0.15f, 0.15f },
  };
  const int roles[3] = { GFX_MAT_ILHA, GFX_MAT_MODAL, GFX_MAT_CHROME };
  GfxRect panel = { 200.0f, 200.0f, 600.0f, 300.0f };
  GfxRect row = { 240.0f, 280.0f, 520.0f, 96.0f };

  // Warm up past frame 3 so GFX_VIDRO is compiled & linked.
  for (int q = 0; q < 4; q++) {
    gfx_novo_quadro();
    glClearColor(0.2f, 0.2f, 0.2f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);
    setGlassState(dir, 1, 0, 0, 0);
    gfx_material_tv(panel, 28.0f / panel.h, GFX_MAT_ILHA, 1.0f);
  }

  // 1. WCAG contrast for Tier A (Blur+Glass), Tier B (Glass) & Tier C (Solid) over extreme backdrops + focused rows.
  for (int tierGlass = 0; tierGlass <= 2; tierGlass++) {
    int useGlass = tierGlass > 0;
    int useFosco = tierGlass == 2;
    for (int bi = 0; bi < 4; bi++) {
      for (int ri = 0; ri < 3; ri++) {
        gfx_novo_quadro();
        glClearColor(bgs[bi][0], bgs[bi][1], bgs[bi][2], 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);
        setGlassState(dir, useGlass, useFosco, 0, 0);
        gfx_material_tv(panel, 28.0f / panel.h, roles[ri], 1.0f);
        unsigned char px[4];
        readCenter(panel, px);
        double lb = relLum(px);
        double cp = contrastRatio(lp, lb), cs = contrastRatio(ls, lb);
        if (cp < 7.0 || cs < 4.5) {
          fprintf(stderr, "FAIL contrast tier=%d bg=%d role=%d rgb=(%d,%d,%d) cp=%.2f cs=%.2f\n",
                  tierGlass, bi, roles[ri], px[0], px[1], px[2], cp, cs);
          return 1;
        }
      }
      // Focused row checks across neutral and vivid/light accents (themes 0, 6, 18).
      const int temas[3] = { 0, 6, 18 };
      for (int ti = 0; ti < 3; ti++) {
        gfx_novo_quadro();
        glClearColor(bgs[bi][0], bgs[bi][1], bgs[bi][2], 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);
        setGlassState(dir, useGlass, useFosco, 1, temas[ti]);
        gfx_material_tv(panel, 28.0f / panel.h, GFX_MAT_ILHA, 1.0f);
        gfx_vidro_foco(row, 16.0f / row.h, 1.0f, 1.0f);
        unsigned char px[4];
        readCenter(row, px);
        double cp = contrastRatio(lp, relLum(px));
        if (cp < 7.0) {
          fprintf(stderr, "FAIL focus contrast tier=%d bg=%d tema=%d rgb=(%d,%d,%d) cp=%.2f\n",
                  tierGlass, bi, temas[ti], px[0], px[1], px[2], cp);
          return 1;
        }
      }
    }
  }

  // 1b. Tier A soft-knee luminance monotonicity over 10 gray backdrop steps (0.0 .. 1.0).
  {
    double prevLum = -1.0;
    for (int step = 0; step <= 10; step++) {
      float g = (float)step / 10.0f;
      gfx_novo_quadro();
      glClearColor(g, g, g, 1.0f);
      glClear(GL_COLOR_BUFFER_BIT);
      setGlassState(dir, 1, 1, 0, 0);
      gfx_material_tv(panel, 28.0f / panel.h, GFX_MAT_ILHA, 1.0f);
      unsigned char px[4];
      readCenter(panel, px);
      double l = relLum(px);
      if (l + 0.002 < prevLum) {
        fprintf(stderr, "FAIL knee monotonicity step=%d g=%.1f luma=%.4f prev=%.4f\n",
                step, g, l, prevLum);
        return 1;
      }
      prevLum = l;
    }
  }

  // 2. Tier C Solid Hierarchy: ILHA (#121316) < MODAL (#181A1F) < CONTROLE (#1C1D22)
  //    < CONTROLE_ANINHADO (#24262C) < Focused Row (#2B2D34).
  {
    const int seq[4] = { GFX_MAT_ILHA, GFX_MAT_MODAL, GFX_MAT_CONTROLE, GFX_MAT_CONTROLE_ANINHADO };
    unsigned char vals[5][4];
    setGlassState(dir, 0, 0, 0, 0);
    for (int i = 0; i < 4; i++) {
      gfx_novo_quadro();
      glClearColor(0, 0, 0, 1);
      glClear(GL_COLOR_BUFFER_BIT);
      gfx_material_tv(panel, 28.0f / panel.h, seq[i], 1.0f);
      readCenter(panel, vals[i]);
      assert(vals[i][3] == 255);
    }
    gfx_novo_quadro();
    glClearColor(0, 0, 0, 1);
    glClear(GL_COLOR_BUFFER_BIT);
    gfx_vidro_foco(row, 16.0f / row.h, 1.0f, 1.0f);
    readCenter(row, vals[4]);
    for (int i = 0; i < 4; i++) {
      assert(vals[i][1] < vals[i + 1][1]);
    }
  }

  if (checkSolidSeat(dir, panel) || checkFocusRim(dir) || checkGradientInk(dir)) return 1;

  // 3. Video hole safety: translucent over gfx_furo so video plane shows through.
  for (int tierGlass = 0; tierGlass <= 1; tierGlass++) {
    for (int ri = 0; ri < 4; ri++) {
      int role = ri < 3 ? roles[ri] : GFX_MAT_CONTROLE;
      gfx_novo_quadro();
      glClearColor(0, 0, 0, 1);
      glClear(GL_COLOR_BUFFER_BIT);
      setGlassState(dir, tierGlass, 1, 0, 0);
      gfx_furo(panel);
      gfx_material_tv(panel, 28.0f / panel.h, role, 1.0f);
      unsigned char px[4];
      readCenter(panel, px);
      double al = px[3] / 255.0;
      if (al <= 0.35 || al >= 0.88) {
        fprintf(stderr, "FAIL video hole alpha glass=%d role=%d alpha=%.3f\n", tierGlass, role, al);
        return 1;
      }
    }
  }

  glDeleteFramebuffers(1, &fbo);
  glDeleteTextures(1, &tex);
  puts("material_tv_contraste: ok");
  return 0;
}
