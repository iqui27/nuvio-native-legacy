// Render production Cinema B backgrounds and the Dynamic Home full-screen
// composition into an RGBA target. No network, profile or real catalogue.
#include "../src/detail.c"
#include <assert.h>

#define W_TEST 1920
#define H_TEST 1080
static unsigned char refPx[H_TEST][W_TEST][4], gotPx[H_TEST][W_TEST][4];
static void beginFrame(void) {
  gfx_novo_quadro();
  glClearColor(0, 0, 0, 0);
  glClear(GL_COLOR_BUFFER_BIT);
}
static void readFrame(void *p) {
  gfx_ambiente_descarregar();
  glReadPixels(0, 0, W_TEST, H_TEST, GL_RGBA, GL_UNSIGNED_BYTE, p);
  assert(glGetError() == GL_NO_ERROR);
}
static void compareFrame(int tolerance) {
  int peak = 0;
  readFrame(gotPx);
  for (int y=0;y<H_TEST;y++) for (int x=0;x<W_TEST;x++) {
    assert(refPx[y][x][3] == 255 && gotPx[y][x][3] == 255);
    for (int c=0;c<3;c++) {
      int delta = abs(gotPx[y][x][c] - refPx[y][x][c]);
      if (delta > peak) peak = delta;
    }
  }
  fprintf(stderr, "peak difference %d/255\n", peak);
  assert(peak <= tolerance);
}
static void detailFrames(GLuint art, int section) {
  beginFrame();
  assert(!gfx_fundo_fixo(art, 1.35f, section, cbFundoFixo));
  cbFundoFixo(art, 1.35f, section);
  readFrame(refPx);
  double cost = gfx_fill_gpu;
  assert(cost > 1.1);
  for (int i = 0; i < 2; ++i) {
    beginFrame();
    assert(gfx_fundo_fixo(art, 1.35f, section, cbFundoFixo));
    compareFrame(0);
    if (i) {
      assert(gfx_fill_modo[GFX_SNAP] == 1 && gfx_fill_gpu == 1);
      printf("detail %d: %.2f -> 1.00 screens\n", section, cost);
    }
  }
  gfx_opacidade_grupo = .6f;
  assert(!gfx_fundo_fixo(art, 1.35f, section, cbFundoFixo));
  gfx_opacidade_grupo = 1;
  gfx_transformar(10, 10, .9f, 0, 0);
  assert(!gfx_fundo_fixo(art, 1.35f, section, cbFundoFixo));
  gfx_sem_transformar();
  gfx_snap_comecar();
  assert(!gfx_fundo_fixo(art, 1.35f, section, cbFundoFixo));
  gfx_snap_terminar();
  assert(!gfx_fundo_fixo(art, 1.35f, section, cbFundoFixo));
  beginFrame();
  assert(gfx_fundo_fixo(art, 1.35f, section, cbFundoFixo));
  gfx_tex_esquecer(art);
  assert(!gfx_fundo_fixo(art, 1.35f, section, cbFundoFixo));
}
static void filmstripFrames(GLuint art, float alpha, int first, int warm) {
  const int expected[] = {96, first, warm};
  for (int pass = 0; pass < 3; ++pass) {
    beginFrame();
    gfx_arte_cover((GfxRect){0, 0, W_TEST, H_TEST}, art, 1.35f, 0, 0, 1);
    int before = gfx_n_rect;
    if (!pass) {
      for (int i = 0; i < 48; ++i) {
        float x = 112.0f + i * 36.0f;
        gfx_cor((GfxRect){x, 752, 18, 12}, .25f, 1, 1, 1, .15f * alpha);
        gfx_cor((GfxRect){x, 928, 18, 12}, .25f, 1, 1, 1, .15f * alpha);
      }
      readFrame(refPx);
    } else {
      gfx_fita_furos(112, 752, 928, alpha);
      compareFrame(0);
    }
    int draws = gfx_n_rect - before;
    fprintf(stderr, "filmstrip alpha %.2f pass %d: %d rects\n", alpha, pass, draws);
    assert(draws == expected[pass]);
  }
}
static void progressFrames(GLuint art, int pct) {
  beginFrame();
  // Same artwork, different progress must invalidate the previous snapshot.
  cbPrCompor(art, 1.35f, pct, 1.0f);
  assert(!gfx_fill_modo[GFX_SNAP]);
  readFrame(refPx);
  int draws = gfx_n_rect;
  for (int i = 0; i < 2; ++i) {
    beginFrame();
    cbPrCompor(art, 1.35f, pct, 1.0f);
    compareFrame(0);
  }
  assert(gfx_fill_modo[GFX_SNAP] == 1 && gfx_n_rect == 1 && draws > 1);
  printf("progress %d%%: %d -> %d rects\n", pct, draws, gfx_n_rect);
  beginFrame();
  cbPrCompor(art, 1.35f, pct, .5f);
  assert(!gfx_fill_modo[GFX_SNAP]);
}
static void crossfade(GLuint art, int section, float a, int two) {
  float incoming = two ? a * .4f : a;
  double before = 0;
  for (int fused = 0; fused <= 1; ++fused) {
    beginFrame();
    glClearColor(.55f, .1f, .8f, 1);
    glClear(GL_COLOR_BUFFER_BIT);
    if (!fused) {
      gfx_cor((GfxRect){0,0,W_TEST,H_TEST},0,GFX_TOK_RGB(NV_C_BG_NEUTRAL),a);
      if (two) dethero_fundo(art, 2.0f, a);
      dethero_fundo(art, 1.35f, incoming);
    } else assert(gfx_arte_cb(art,1.35f,incoming,two ? art : 0,2.0f,a));
    cbVeus(section,a,fused);
    if (!fused) { readFrame(refPx); before = gfx_fill_gpu; }
    else {
      assert(gfx_fill_modo[GFX_ARTE_CB] == 1.0 && gfx_fill_modo[GFX_VEUS_CB] == 1.0);
      assert(gfx_fill_gpu < before);
      compareFrame(4); // four layers, each rounded to 8 bits in the reference
    }
  }
}
static void homeFrames(GLuint art, float fade) {
  const float rgb[3] = {.06f,.02f,.12f};
  GfxRect box = {-200, -200, 2320, 1480};
  for (int fused = 0; fused <= 1; ++fused) {
    beginFrame();
    gfx_fundo_din_desenhar(rgb, .56f);
    if (!fused) gfx_ambiente_descarregar();
    gfx_arte_cover(box, art, 1.35f, 0, 0, .21f * (1-fade) / (1-.21f*fade));
    if (fade) gfx_arte_cover(box, art, 2.0f, 0, 0, .21f * fade);
    if (!fused) readFrame(refPx);
    else {
      assert(gfx_fill_modo[GFX_LUZ_DIN] > 0 && !gfx_fill_modo[GFX_FUNDO_DIN]);
      compareFrame(2);  // One fewer 8-bit rounding step.
    }
  }
}
// A full-screen background held back until its veil arrives leaves in one opaque pass.
static void heldVeil(GLuint art, int dither, int side) {
  GfxRect full = {0, 0, NV_TELA_W, NV_TELA_H};
  for (int fused = 0; fused <= 1; ++fused) {
    beginFrame();
    assert(gfx_luz_canal_adiar(art, dither));
    if (!fused) gfx_ambiente_descarregar();
    if (side < 0) gfx_cor(full, 0, GFX_TOK_RGB(NV_C_BG_NEUTRAL), .58f);
    else gfx_veu_css_base(full, side, 1.0f, 1.0f, .60f, .45f);
    if (!fused) readFrame(refPx);
    else {
      compareFrame(2);  // the blend unit rounds the veil and each product to 8 bits
      assert(gfx_fill_gpu == 1);
      assert(side < 0 || gfx_fill_modo[GFX_FUNDO_VEU] == 1);
    }
  }
}
// The horizontal and the vertical veil of one rect: same image, crossing painted once.
static void crossedVeils(GLuint art, GfxRect r, float radius) {
  static const float px[4] = {0, .28f, .52f, .78f}, py[3] = {.5f, .86f, 1}, pm[4] = {0, .2f, .7f, .9f};
  static const unsigned cx[4] = {0x040711FAu, 0x070914BDu, 0x07091440u, 0x07091400u},
                        cy[3] = {0x080B1200u, 0x080B12E6u, 0x080B12FFu},
                        cm[4] = {0x030610BAu, 0x03061000u, 0x070A1100u, 0x070A11FFu};
  for (int shape = 0; shape < 2; ++shape) {
    int ny = shape ? 4 : 3;
    const float *p = shape ? pm : py;
    const unsigned *c = shape ? cm : cy;
    double before = 0;
    for (int fused = 0; fused <= 1; ++fused) {
      beginFrame();
      gfx_arte_cover((GfxRect){0, 0, NV_TELA_W, NV_TELA_H}, art, 1.35f, 0, 0, 1);
      if (fused) gfx_degrade_par(r, radius, 4, px, cx, ny, p, c);
      else { gfx_degrade(r, radius, 1, 4, px, cx); gfx_degrade(r, radius, 0, ny, p, c); }
      if (!fused) { readFrame(refPx); before = gfx_fill_gpu; }
      else {
        compareFrame(3);  // two dithered layers rounded on their way in
        assert(gfx_fill_modo[GFX_DEGRADE_PAR] > 0 && gfx_fill_gpu < before);
        printf("crossed veils: %.2f -> %.2f screens\n", before, gfx_fill_gpu);
      }
    }
  }
}
int main(void) {
  SDL_SetHint("SDL_MAC_BACKGROUND_APP", "1");
  assert(!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER));
#ifdef NV_LINUX_DESKTOP
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_ES);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 0);
#endif
  SDL_Window *win = SDL_CreateWindow("cadencia", 0, 0, 64, 64, SDL_WINDOW_OPENGL | SDL_WINDOW_HIDDEN);
  assert(win && SDL_GL_CreateContext(win));
  GLuint target, fbo;
  glGenTextures(1, &target);
  glBindTexture(GL_TEXTURE_2D, target);
  glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, W_TEST, H_TEST, 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL);
  glGenFramebuffers(1, &fbo);
  glBindFramebuffer(GL_FRAMEBUFFER, fbo);
  glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, target, 0);
  assert(glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE);
  glViewport(0, 0, W_TEST, H_TEST);
  gfx_tamanho_alvo(W_TEST, H_TEST);
  assert(gfx_iniciar() && gfx_snap_iniciar(W_TEST, H_TEST));
  unsigned char pattern[80][108][4];
  for (int y=0;y<80;y++) for (int x=0;x<108;x++) {
    pattern[y][x][0] = x*2; pattern[y][x][1] = y*3;
    pattern[y][x][2] = (x+y)*7; pattern[y][x][3] = 255;
  }
  GLuint art = gfx_tex_rgba_criar(108, 80, &pattern[0][0][0]); assert(art);
  filmstripFrames(art, 1, 50, 2);
  filmstripFrames(art, .5f, 96, 96);
  gfx_transformar(0, 0, 1.05f, 0, 0);
  filmstripFrames(art, 1, 96, 96);
  gfx_sem_transformar();
  filmstripFrames(art, 1, 2, 2);
  progressFrames(art, 0);
  progressFrames(art, 50);
  progressFrames(art, 100);
  for (int section = -1; section < CB_NSEC; ++section)
    if (section != CB_MUSICA && section != CB_TRAIL && section != CB_PROG) detailFrames(art, section);
  for (int s = 0; s < CB_NSEC; ++s) {
    // The film's Reviews veil has five slopes, one more than GFX_VEUS_CB packs.
    if (s == CB_TRAIL || s == CB_PROG || s == CB_ELENCO || (s == CB_RESEN && !ehSerie())) continue;
    crossfade(art, s, .18f, 0);
    crossfade(art, s, .73f, 1);
    crossfade(art, s, 1, 1);
  }
  for (int side = -1; side < 4; ++side) { heldVeil(art, 0, side); heldVeil(art, 1, side); }
  crossedVeils(art, (GfxRect){0, 0, NV_TELA_W, NV_TELA_H}, 0);
  crossedVeils(art, (GfxRect){131.5f, 77.25f, 1403, 811}, 32);
  homeFrames(art, 0); homeFrames(art, .5f);
  gfx_snap_encerrar(); gfx_tex_rgba_destruir(art); gfx_encerrar(); SDL_Quit();
  puts("PASS cached detail + Dynamic Home crossfade");
  return 0;
}
