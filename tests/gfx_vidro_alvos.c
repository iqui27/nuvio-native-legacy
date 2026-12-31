// Os alvos do vidro nascem so quando um caminho os usa: a copia da tela
// (vidGrab) e o meio alvo H2 nao existem com o fundo retido; o modal e a
// largura impar os criam. O framebuffer de cada quadro vai para argv[1], e o
// .sh compara byte a byte com NUVIO_OPT_OFF=vidpreguica.
#include "gfx.h"
#include "ajustes.h"
#include "layout.h"
#include <SDL2/SDL.h>
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

extern int gfx_vidro_so_fundo;

static int falhas, preguica;
static FILE *saida;

// Soma dos texels RGB/RGBA de todas as texturas vivas, e quantas tem o tamanho da tela.
static long memoria(int w, int h, int *cheias, int *texturas) {
  long b = 0;
  GLint ant = 0;
  *cheias = *texturas = 0;
  glGetIntegerv(GL_TEXTURE_BINDING_2D, &ant);
  for (GLuint id = 1; id < 2048; id++) {
    GLint tw = 0, th = 0, f = 0;
    if (!glIsTexture(id)) continue;
    glBindTexture(GL_TEXTURE_2D, id);
    glGetTexLevelParameteriv(GL_TEXTURE_2D, 0, GL_TEXTURE_WIDTH, &tw);
    glGetTexLevelParameteriv(GL_TEXTURE_2D, 0, GL_TEXTURE_HEIGHT, &th);
    glGetTexLevelParameteriv(GL_TEXTURE_2D, 0, GL_TEXTURE_INTERNAL_FORMAT, &f);
    b += (long)tw * th * (f == GL_RGB || f == GL_RGB8 ? 3 : 4);
    if (tw == w && th == h) ++*cheias;
    ++*texturas;
  }
  glBindTexture(GL_TEXTURE_2D, (GLuint)ant);
  return b;
}

static void conferir(const char *o, int ok) {
  printf("%s: %s\n", ok ? "PASS" : "FAIL", o);
  if (!ok) falhas++;
}

static void gravar(int w, int h) {
  unsigned char *px = malloc((size_t)w * h * 4);
  assert(px);
  glReadPixels(0, 0, w, h, GL_RGBA, GL_UNSIGNED_BYTE, px);
  fwrite(px, 4, (size_t)w * h, saida);
  free(px);
}

static void fundo(void) {
  glClearColor(0.1f, 0.1f, 0.12f, 1);
  glClear(GL_COLOR_BUFFER_BIT);
  for (int i = 0; i < 24; i++)
    gfx_cor((GfxRect){ i * 80.0f, (i % 5) * 200.0f, 70, 260 }, 0.0f,
            (i % 3) / 2.0f, (i % 4) / 3.0f, (i % 7) / 6.0f, 1.0f);
}

static void cena(int w, int h) {
  char o[120];
  int cheias, texturas, H2 = w > 2 * (w / 2 < 960 ? w / 2 : 960);
  long b;
  glViewport(0, 0, w, h);
  gfx_tamanho_alvo(w, h);
  // Home: fundo, depois o painel de vidro. O fundo e retido numa textura de
  // tela cheia e nada copia a tela por cima do primeiro plano.
  for (int f = 0; f < 6; f++) {
    gfx_novo_quadro();
    fundo();
    gfx_vidro((GfxRect){ 100, 100, 600, 400 }, 0.1f, GFX_VIDRO_BARRA, 0.0f, 0.0f, 1.0f);
    gravar(w, h);
  }
  b = memoria(w, h, &cheias, &texturas);
  printf("MEM %dx%d home: %ld bytes, %d texturas, %d de tela cheia\n", w, h, b, texturas, cheias);
  snprintf(o, sizeof o, "%dx%d home: %d alvos de tela cheia (esperado %d)", w, h, cheias, preguica ? 1 : 2);
  conferir(o, cheias == (preguica ? 1 : 2));
  // Modal: veu de tela cheia por cima e vidro em cima dele. Le a tela viva.
  for (int f = 0; f < 3; f++) {
    gfx_novo_quadro();
    fundo();
    gfx_vidro((GfxRect){ 100, 100, 600, 400 }, 0.1f, GFX_VIDRO_BARRA, 0.0f, 0.0f, 1.0f);
    gfx_cor((GfxRect){ 0, 0, NV_TELA_W, NV_TELA_H }, 0.0f, 0.0f, 0.0f, 0.0f, 0.5f);
    gfx_vidro_cobrir();   // como os modais do app: os vidros de baixo viraram fundo
    gfx_vidro((GfxRect){ 500, 300, 700, 500 }, 0.1f, GFX_VIDRO_BARRA, 0.0f, 0.0f, 1.0f);
    gravar(w, h);
  }
  memoria(w, h, &cheias, &texturas);
  snprintf(o, sizeof o, "%dx%d modal: copia da tela criada no uso (%d)", w, h, cheias);
  conferir(o, cheias == 2);
  snprintf(o, sizeof o, "%dx%d: sem erro GL (H2 %d)", w, h, H2);
  conferir(o, glGetError() == GL_NO_ERROR);
}

int main(int argc, char **argv) {
  static const int tam[][2] = { { 1920, 1080 }, { 1365, 767 }, { 1280, 720 }, { 1920, 1080 } };
  SDL_Window *janela;
  SDL_GLContext gl;
  int cheias, texturas, antes;
  assert(argc > 1 && (saida = fopen(argv[1], "wb")));
  { const char *e = getenv("NUVIO_OPT_OFF"); preguica = !(e && strstr(e, "vidpreguica")); }
  assert(SDL_Init(SDL_INIT_VIDEO) == 0);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 1);
  janela = SDL_CreateWindow("vidro alvos", SDL_WINDOWPOS_UNDEFINED, SDL_WINDOWPOS_UNDEFINED,
                            1920, 1080, SDL_WINDOW_OPENGL | SDL_WINDOW_HIDDEN);
  assert(janela);
  gl = SDL_GL_CreateContext(janela);
  assert(gl);
  gfx_vidro_so_fundo = 1;
  // Duas voltas: a segunda e o contexto refeito (gfx_encerrar + gfx_iniciar).
  for (int volta = 0; volta < 2; volta++) {
    memoria(0, 0, &cheias, &antes);
    gfx_tamanho_alvo(1920, 1080);
    assert(gfx_iniciar());
    assert(ajustes_vidro() && ajustes_vidro_fosco());
    for (int i = 0; i < (volta ? 1 : 4); i++) cena(tam[i][0], tam[i][1]);
    gfx_encerrar();
    memoria(1920, 1080, &cheias, &texturas);
    conferir("encerrar nao deixa alvo de tela cheia", cheias == 0);
  }
  fclose(saida);
  SDL_GL_DeleteContext(gl);
  SDL_DestroyWindow(janela);
  SDL_Quit();
  printf("%s\n", falhas ? "FALHOU" : "tudo ok");
  return falhas != 0;
}
