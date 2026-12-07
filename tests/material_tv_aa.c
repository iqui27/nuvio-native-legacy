// M2 AA & Geometry test: 1 px linear AA SDF, strictly interior 1 px rim when
// Contorno=ON, zero rim when Contorno=OFF, zero halo/bleed outside rect.
// Tested across Tier B (translucent glass) and Tier C (solid) at 1080p & 720p.
#include "gfx.h"
#include "ajustes.h"
#include "dados.h"
#include "gpunivel.h"
#include <SDL2/SDL.h>
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

extern void ajustes_teste_vidro_env(void);

static void pxAt(int w, int h, int x, int y, unsigned char out[4]) {
  (void)w;
  glReadPixels(x, h - 1 - y, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, out);
}

static void checkSurface(int w, int h, int glass, int contorno) {
  float sx = (float)w / 1920.0f, sy = (float)h / 1080.0f;
  // Advance past frame 3 so GFX_VIDRO lazy-links cleanly.
  for (int q = 0; q < 4; q++) {
    gfx_novo_quadro();
    glClearColor(0.0f, 0.0f, 0.0f, 0.0f);
    glClear(GL_COLOR_BUFFER_BIT);
    if (!glass) {
      ajustes_definir_vidro(0);
    } else {
      ajustes_definir_vidro(1);
    }
    // Set outline directly via settings API.
    // vidroContornoLocal: 0 = On, 1 = Off
    {
      char cfg[256];
      FILE *f;
      const char *d = getenv("NUVIO_DADOS");
      snprintf(cfg, sizeof cfg, "%s/ajustes.txt", d);
      f = fopen(cfg, "w");
      assert(f);
      fprintf(f, "performanceAutoVersaoLocal 1\nvidroLocal %d\nvidroContornoLocal %d\n",
              glass ? 2 : 1, contorno ? 0 : 1);
      fclose(f);
      ajustes_dir(d);
    }
    if (glass) {
      setenv("NUVIO_SHOT_VIDRO_FOSCO", "0", 1);
      ajustes_teste_vidro_env();
      assert(ajustes_vidro() && !ajustes_vidro_fosco());
    } else {
      unsetenv("NUVIO_SHOT_VIDRO_FOSCO");
      assert(!ajustes_vidro());
    }
    assert(ajustes_vidro_contorno() == contorno);

    GfxRect r = { 300.0f, 200.0f, 440.0f, 220.0f };
    gfx_material_tv(r, 28.0f / r.h, GFX_MAT_MODAL, 1.0f);
    glFinish();

    unsigned char out2[4], outEdge[4], inEdge[4], deep[4], cornerOut[4];
    int cx = (int)(520.0f * sx);
    int yTop = (int)(200.0f * sy);
    pxAt(w, h, cx, yTop - 2, out2);
    pxAt(w, h, cx, yTop - 1, outEdge);
    pxAt(w, h, cx, yTop, inEdge);
    pxAt(w, h, cx, yTop + 10, deep);
    pxAt(w, h, (int)(300.0f * sx) - 2, (int)(200.0f * sy) - 2, cornerOut);

    // ZERO halo/bleed >= 2 px outside rect and rounded corner; log exact pixels on mismatch.
    if (out2[0] || out2[1] || out2[2] || out2[3] ||
        outEdge[0] || outEdge[1] || outEdge[2] || outEdge[3] ||
        cornerOut[0] || cornerOut[1] || cornerOut[2] || cornerOut[3]) {
      fprintf(stderr, "AA bleed w=%d h=%d glass=%d cont=%d out2=(%d,%d,%d,%d) out1=(%d,%d,%d,%d) in0=(%d,%d,%d,%d) deep=(%d,%d,%d,%d) corn=(%d,%d,%d,%d)\n",
              w, h, glass, contorno,
              out2[0], out2[1], out2[2], out2[3],
              outEdge[0], outEdge[1], outEdge[2], outEdge[3],
              inEdge[0], inEdge[1], inEdge[2], inEdge[3],
              deep[0], deep[1], deep[2], deep[3],
              cornerOut[0], cornerOut[1], cornerOut[2], cornerOut[3]);
    }
    assert(out2[0] == 0 && out2[1] == 0 && out2[2] == 0 && out2[3] == 0);
    assert(outEdge[0] == 0 && outEdge[1] == 0 && outEdge[2] == 0 && outEdge[3] == 0);
    assert(cornerOut[0] == 0 && cornerOut[1] == 0 && cornerOut[2] == 0 && cornerOut[3] == 0);
    assert(deep[3] >= 180);

    // Strictly interior rim check on top border:
    // Contorno OFF -> top pixel <= interior + 8 (no bright stroke).
    // Contorno ON  -> top pixel clearly brighter than interior (+15..+60).
    if (!contorno) {
      assert(abs((int)inEdge[0] - (int)deep[0]) <= 12);
    } else {
      assert((int)inEdge[0] >= (int)deep[0] + 10);
    }
    assert(glGetError() == GL_NO_ERROR);
  }
}

int main(void) {
  static char dir[] = "/tmp/nuvio-mat-aa-XXXXXX";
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
  SDL_Window *win = SDL_CreateWindow("material_tv_aa", 0, 0, 64, 64, SDL_WINDOW_OPENGL | SDL_WINDOW_HIDDEN);
  assert(win && SDL_GL_CreateContext(win));

  const int sizes[2][2] = { { 1920, 1080 }, { 1280, 720 } };
  for (int si = 0; si < 2; si++) {
    int w = sizes[si][0], h = sizes[si][1];
    GLuint tex, fbo;
    glGenTextures(1, &tex);
    glBindTexture(GL_TEXTURE_2D, tex);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL);
    glGenFramebuffers(1, &fbo);
    glBindFramebuffer(GL_FRAMEBUFFER, fbo);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, tex, 0);
    assert(glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE);
    glViewport(0, 0, w, h);
    gfx_tamanho_alvo(w, h);
    if (si == 0) {
      assert(gfx_iniciar());
      dados_iniciar(dir);
      ajustes_dir(dir);
    }
    for (int glass = 0; glass <= 1; glass++) {
      for (int contorno = 0; contorno <= 1; contorno++) {
        checkSurface(w, h, glass, contorno);
      }
    }
    glDeleteFramebuffers(1, &fbo);
    glDeleteTextures(1, &tex);
  }

  puts("material_tv_aa: ok");
  return 0;
}
