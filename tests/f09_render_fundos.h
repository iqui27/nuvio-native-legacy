#ifndef F09_RENDER_FUNDOS_H
#define F09_RENDER_FUNDOS_H

#include "gfx.h"
#include "tex_cache.h"
#include <assert.h>
#include <SDL2/SDL.h>

/* A primeira leitura de disco pode levar mais de 150 ms. Não use os blocos
 * de cor de reserva como se fossem a arte de uma captura de paridade. */
static void f09_carregar_fundos(GLuint *t0, GLuint *t1, GLuint *t2) {
  Uint32 inicio = SDL_GetTicks();
  do {
    SDL_PumpEvents();
    tex_novo_quadro();
    tex_bombear(12);
    *t0 = tex_obter("deploy/app/art/00.jpg");
    *t1 = tex_obter("deploy/app/art/03.jpg");
    *t2 = tex_obter("deploy/app/art/07.jpg");
    if (*t0 && *t1 && *t2) return;
    SDL_Delay(5);
  } while (SDL_GetTicks() - inicio < 20000u);
  assert(0 && "As três artes de fundo do Fluxo 09 não carregaram");
}

/* GFX_TEXTURA colore uma pílula com um recorte. Para testar o desfoque
 * e a invalidação do cache, use as três imagens inteiras como no app. */
static void desenhaFundoRico(GLuint t0, GLuint t1, GLuint t2, float brilho) {
  const GLuint capas[] = {t0, t1, t2};
  gfx_cor((GfxRect){0, 0, W, H}, 0.0f, 0.04f, 0.05f, 0.07f, 1.0f);
  for (int i = 0; i < 3; i++) {
    GfxRect area = {60.0f + i * 610.0f, 60.0f, 580.0f, 960.0f};
    gfx_textura(area, capas[i]);
    if (brilho < 1.0f) gfx_cor(area, 0.0f, 0, 0, 0, 1.0f - brilho);
  }
}

#endif
