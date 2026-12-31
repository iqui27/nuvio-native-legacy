// Qualidade Alta nao pode amostrar a copia menor do cartaz. Com folga 1,60 o
// cartaz fica a ~1,6 texel por pixel e, sem o vies de -0,5 (NV_NIT em gfx.c),
// o MIPMAP_NEAREST lia o nivel 1 e ampliava. Pinta o nivel 1 de vermelho e
// desenha pelo caminho do app: nada vermelho. O controle em 60 px (mais de 2
// texel por pixel) tem de sair vermelho, senao o teste nao esta medindo nada.
// argv[1] = pasta opcional para o recorte em PPM.
#include "../src/sdlcompat.h"
#include <SDL2/SDL_image.h>
#include <unistd.h>
#include "../src/tex_cache.c"
#include "../src/layout.h"
#include <assert.h>
#include <stdio.h>

#define POSTER "tests/fixtures/fileirarepensar/tt34440854-poster.jpg"

// % de pixels que sairam do nivel 1.
static double cartaz(int larg, const char *arq) {
  int alt = larg * 3 / 2;
  unsigned char *px = malloc((size_t)larg * alt * 4);
  GLuint t = 0;
  GLint w = 0, w1 = 0, h1 = 0;
  long verm = 0;
  tex_encerrar();
  assert(tex_iniciar(16));
  for (int i = 0; i < 600 && !t; i++) {
    tex_novo_quadro();
    t = tex_obter_larg(POSTER, (float)larg);
    tex_bombear(3);
    SDL_Delay(5);
  }
  assert(t);
  glBindTexture(GL_TEXTURE_2D, t);
  glGetTexLevelParameteriv(GL_TEXTURE_2D, 0, GL_TEXTURE_WIDTH, &w);
  if (!arq) {
    unsigned char *v;
    glGetTexLevelParameteriv(GL_TEXTURE_2D, 1, GL_TEXTURE_WIDTH, &w1);
    glGetTexLevelParameteriv(GL_TEXTURE_2D, 1, GL_TEXTURE_HEIGHT, &h1);
    assert(w1 > 0 && h1 > 0);
    v = calloc((size_t)w1 * h1, 4);
    for (int i = 0; i < w1 * h1; i++) { v[i * 4] = 255; v[i * 4 + 3] = 255; }
    glTexSubImage2D(GL_TEXTURE_2D, 1, 0, 0, w1, h1, GL_RGBA, GL_UNSIGNED_BYTE, v);
    free(v);
  }
  gfx_tex_esquecer(0);
  glClearColor(0, 0, 0, 1);
  glClear(GL_COLOR_BUFFER_BIT);
  gfx_novo_quadro();
  gfx_tex_aspect_atual = tex_aspecto(POSTER);
  gfx_textura((GfxRect){ 0, 0, (float)larg, (float)alt }, t);
  glReadPixels(0, 1080 - alt, larg, alt, GL_RGBA, GL_UNSIGNED_BYTE, px);
  assert(glGetError() == GL_NO_ERROR);
  for (long i = 0; i < (long)larg * alt; i++)
    verm += px[i * 4] > 200 && px[i * 4 + 1] < 30 && px[i * 4 + 2] < 30;
  if (arq) {
    FILE *f = fopen(arq, "wb"); assert(f);
    fprintf(f, "P6\n%d %d\n255\n", larg, alt);
    for (int y = alt - 1; y >= 0; y--)
      for (int x = 0; x < larg; x++) fwrite(px + ((size_t)y * larg + x) * 4, 1, 3, f);
    fclose(f);
  }
  printf("%d px: textura %d (%.2f texel/px), %.0f%% no nivel 1\n", larg, (int)w,
         (double)w / larg, 100.0 * verm / ((long)larg * alt));
  free(px);
  return 100.0 * verm / ((long)larg * alt);
}

int main(int argc, char **argv) {
  SDL_Window *win; SDL_GLContext gl;
  assert(SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER) == 0);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 1);
  win = SDL_CreateWindow("texalta", 0, 0, 1920, 1080, SDL_WINDOW_OPENGL | SDL_WINDOW_HIDDEN);
  assert(win); gl = SDL_GL_CreateContext(win); assert(gl);
  glViewport(0, 0, 1920, 1080);
  gfx_tamanho_alvo(1920, 1080);
  assert(gfx_iniciar());
  tex_qualidade(2);
  if (argc > 1) {
    char arq[600];
    snprintf(arq, sizeof arq, "%s/cartaz-186-alta.ppm", argv[1]);
    cartaz(186, arq);
  } else {
    assert(cartaz(60, NULL) > 50.0);
    assert(cartaz(186, NULL) < 1.0);
    assert(cartaz(212, NULL) < 1.0);
    puts("texalta: tudo ok");
  }
  tex_encerrar();
  gfx_encerrar();
  SDL_GL_DeleteContext(gl); SDL_DestroyWindow(win); SDL_Quit();
  return 0;
}
