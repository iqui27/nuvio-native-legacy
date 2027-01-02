// O veu da Dinamica assado em 480x270 e composto com a arte numa passada so tem de dar
// a mesma imagem das duas passadas de tela cheia que ele substitui (arte + veuHero).
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <SDL2/SDL.h>
#include "gl_compat.h"
#include "gfx.h"
#include "dados.h"

#define W 1920
#define H 1080
static const GfxRect TELA = { 0, 0, W, H };
static unsigned char *a, *b;

static GLuint textura(int w, int h, const unsigned char *px) {
  GLuint t = 0;
  glGenTextures(1, &t);
  glBindTexture(GL_TEXTURE_2D, t);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
  glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, px);
  return t;
}
static void comecar(void) {
  gfx_novo_quadro();
  gfx_ambiente_preparar();   // e aqui que o pedido do quadro anterior e assado
  glClearColor(0, 0, 0, 1);
  glClear(GL_COLOR_BUFFER_BIT);
}
static void ler(unsigned char *p) { glReadPixels(0, 0, W, H, GL_RGBA, GL_UNSIGNED_BYTE, p); }
static void comparar(const char *nome, float k, float q, float f) {
  int maior = 0;
  double vies = 0;
  for (int i = 0; i < W * H * 4; i++) {
    if (i % 4 == 3) continue;
    int d = b[i] - a[i];
    vies += d;
    if (abs(d) > maior) maior = abs(d);
  }
  vies /= W * H * 3.0;
  printf("[veudin] %s k=%.2f quente=%.1f fria=%.1f max=%d vies=%.3f gl=%d\n", nome, k, q, f, maior, vies, (int)glGetError());
  assert(maior <= 5);
  assert(fabs(vies) <= 0.12);
}
static void direto(GLuint arte, float k, float q, float f, float alfa) {
  comecar();
  gfx_arte_cover_pb(TELA, arte, 16.0f / 9.0f, 0, 0, 0, 1.0f);
  gfx_rect(TELA, 0, GFX_VINHETA, 0, -3.0f, k, 0, q, 0, f, alfa);   // veuHero(VEU_DIN)
  ler(a);
}

int main(void) {
  dados_iniciar("deploy/app/art");
  assert(SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER) == 0);
#ifdef NV_LINUX_DESKTOP
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_ES);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 0);
#endif
  SDL_Window *janela = SDL_CreateWindow("veu", 0, 0, 64, 64, SDL_WINDOW_OPENGL | SDL_WINDOW_HIDDEN);
  assert(janela && SDL_GL_CreateContext(janela));
  GLuint alvo = textura(W, H, NULL), fbo = 0;
  glGenFramebuffers(1, &fbo);
  glBindFramebuffer(GL_FRAMEBUFFER, fbo);
  glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, alvo, 0);
  assert(glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE);
  glViewport(0, 0, W, H);
  gfx_tamanho_alvo(W, H);
  assert(gfx_iniciar());
  a = malloc(W * H * 4); b = malloc(W * H * 4);
  unsigned char *px = malloc(W * H * 4);
  assert(a && b && px);
  for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) {
    unsigned char *p = px + (y * W + x) * 4;
    p[0] = x * 255 / (W - 1); p[1] = y * 255 / (H - 1); p[2] = ((x / 160 + y / 135) & 1) ? 230 : 40; p[3] = 255;
  }
  GLuint arte = textura(W, H, px);
  free(px);
  gfx_tex_esquecer(0);

  static const float K[] = { 0, .35f, .7f, 1 }, T[][2] = { { 0, 0 }, { 1, 0 }, { 0, 1 }, { .5f, 0 } };
  comecar();
  assert(!gfx_veu_din(0, 0, 0));   // nada assado ainda: quem chama usa o veu direto
  for (int t = 0; t < 4; t++) for (int i = 0; i < 4; i++) {
    const float k = K[i], q = T[t][0], f = T[t][1];
    if (i) { comecar(); assert(!gfx_veu_din(k, q, f)); }   // salto: o assado antigo nao serve
    else { comecar(); (void)gfx_veu_din(k, q, f); }
    direto(arte, k, q, f, 1.0f);
    comecar();
    assert(gfx_veu_din(k, q, f));
    assert(gfx_hero_veu_din(TELA, arte, 16.0f / 9.0f));
    ler(b);
    comparar("passada unica", k, q, f);
    direto(arte, k, q, f, 0.5f);
    comecar();
    gfx_arte_cover_pb(TELA, arte, 16.0f / 9.0f, 0, 0, 0, 1.0f);
    assert(gfx_veu_din(k, q, f) && gfx_veu_din_desenhar(TELA, 0.5f));
    ler(b);
    comparar("so o veu, meio alfa", k, q, f);
  }
  // Na mola (passo de um quadro) o assado do quadro anterior continua servindo.
  comecar(); assert(gfx_veu_din(1.0f - .08f, .5f, 0));
  gfx_encerrar();
  assert(!gfx_veu_din(1.0f - .08f, .5f, 0));   // contexto novo: nada dos alvos antigos
  assert(glGetError() == GL_NO_ERROR);
  puts("veu da Dinamica assado: PASS");
  return 0;
}
