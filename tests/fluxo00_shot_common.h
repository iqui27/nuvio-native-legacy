#ifndef NV_FLUXO00_SHOT_COMMON_H
#define NV_FLUXO00_SHOT_COMMON_H

#include "gfx.h"
#include "gl_compat.h"
#include "text.h"
#include "tex_cache.h"
#include "ponteiro.h"
#include <SDL2/SDL_image.h>
#include <assert.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>

// Setup SDL/OpenGL e leitura do FBO compartilháveis entre os harnesses Fluxo 00.
enum { SHOT_W = 1920, SHOT_H = 1080 };
typedef struct {
  SDL_Window *janela;
  SDL_GLContext contexto;
  GLuint fbo, textura;
} Fluxo00Shot;

static Fluxo00Shot fluxo00_shot_iniciar(const char *titulo) {
  Fluxo00Shot s = {0};
  SDL_SetHint("SDL_MAC_BACKGROUND_APP", "1");
  assert(SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER) == 0);
  int formatos = IMG_INIT_PNG | IMG_INIT_JPG;
  assert((IMG_Init(formatos) & formatos) == formatos);
#if defined(__APPLE__)
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 1);
#else
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_ES);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 0);
#endif
  s.janela = SDL_CreateWindow(titulo, 0, 0, 64, 64, SDL_WINDOW_OPENGL | SDL_WINDOW_HIDDEN);
  assert(s.janela);
  s.contexto = SDL_GL_CreateContext(s.janela);
  assert(s.contexto);
  glGenTextures(1, &s.textura);
  glBindTexture(GL_TEXTURE_2D, s.textura);
  glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, SHOT_W, SHOT_H, 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL);
  glGenFramebuffers(1, &s.fbo);
  glBindFramebuffer(GL_FRAMEBUFFER, s.fbo);
  glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, s.textura, 0);
  assert(glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE);
  gfx_tamanho_alvo(SHOT_W, SHOT_H);
  assert(gfx_iniciar());
  assert(txt_iniciar("deploy/app", 1));
  tex_iniciar(96);
  gfx_tex_esquecer(0);
  return s;
}

static void fluxo00_shot_quadro(Fluxo00Shot s, Uint32 agora) {
  txt_novo_quadro();
  tex_novo_quadro();
  tex_bombear(12);
  gfx_novo_quadro();
  ponteiro_quadro(agora);
  glBindFramebuffer(GL_FRAMEBUFFER, s.fbo);
  glViewport(0, 0, SHOT_W, SHOT_H);
  glClear(GL_COLOR_BUFFER_BIT);
}

static void fluxo00_shot_png(Fluxo00Shot s, const char *caminho) {
  const size_t passo = SHOT_W * 4u;
  unsigned char *pixels = malloc(passo * SHOT_H);
  SDL_Surface *superficie = SDL_CreateRGBSurfaceWithFormat(0, SHOT_W, SHOT_H, 32, SDL_PIXELFORMAT_RGBA32);
  assert(pixels && superficie);
  glBindFramebuffer(GL_FRAMEBUFFER, s.fbo);
  glReadPixels(0, 0, SHOT_W, SHOT_H, GL_RGBA, GL_UNSIGNED_BYTE, pixels);
  assert(glGetError() == GL_NO_ERROR);
  for (int y = 0; y < SHOT_H; y++) {
    unsigned char *linha = pixels + (SHOT_H - 1 - y) * passo;
    for (int x = 0; x < SHOT_W; x++) linha[x * 4 + 3] = 255;
    memcpy((char *)superficie->pixels + y * superficie->pitch, linha, passo);
  }
  assert(IMG_SavePNG(superficie, caminho) == 0);
  SDL_FreeSurface(superficie);
  free(pixels);
}

static void fluxo00_shot_fechar(Fluxo00Shot s) {
  glDeleteFramebuffers(1, &s.fbo);
  glDeleteTextures(1, &s.textura);
  SDL_GL_DeleteContext(s.contexto);
  SDL_DestroyWindow(s.janela);
}

// Para o teste que e dono do SDL. Os decodificadores ainda aguardam nas
// condicoes do SDL e devem terminar antes de perder o contexto GL.
static inline void fluxo00_shot_encerrar(Fluxo00Shot s) {
  tex_encerrar();
  txt_encerrar();
  gfx_encerrar();
  fluxo00_shot_fechar(s);
  IMG_Quit();
  SDL_Quit();
}

#endif
