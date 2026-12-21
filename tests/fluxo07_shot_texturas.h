#ifndef NV_FLUXO07_SHOT_TEXTURAS_H
#define NV_FLUXO07_SHOT_TEXTURAS_H

#include "tex_cache.h"
#include <SDL2/SDL.h>
#include <stdio.h>
#include <stdlib.h>

// O tempo de disco não deve avançar a cena nem consumir o limite de desenhos.
// Retorna a fila inicial para o chamador descartar o desenho incompleto.
static int fluxo07_aguardar_texturas(const char *cena) {
  int iniciais = 0;
  tex_estatisticas(NULL, &iniciais, NULL, NULL, NULL);
  if (!iniciais) return 0;

  Uint32 inicio = SDL_GetTicks();
  int restantes = iniciais;
  while (restantes) {
    tex_bombear(12);
    tex_estatisticas(NULL, &restantes, NULL, NULL, NULL);
    if (!restantes) break;
    if (SDL_GetTicks() - inicio >= 15000u) {
      fprintf(stderr, "Fluxo 07 · %s: %d texturas pendentes após 15 s\n", cena, restantes);
      exit(EXIT_FAILURE);
    }
    SDL_Delay(5);
  }
  return iniciais;
}

#endif
