#ifndef NV_FLUXO07_SHOT_TEXTURAS_H
#define NV_FLUXO07_SHOT_TEXTURAS_H

#include "tex_cache.h"
#include <SDL2/SDL.h>
#include <stdio.h>
#include <stdlib.h>

// O tempo de disco não deve avançar a cena nem consumir o limite de desenhos.
// Retorna a fila inicial para o chamador descartar o desenho incompleto.
static inline int fluxo07_aguardar_texturas_ate(const char *cena, unsigned segundos) {
  int iniciais = 0;
  tex_estatisticas(NULL, &iniciais, NULL, NULL, NULL);
  if (!iniciais) return 0;

  // Os testes de movimento podem congelar SDL_GetTicks() no instante
  // do evento. O limite de I/O usa um relógio monotônico independente.
  Uint64 inicio = SDL_GetPerformanceCounter();
  Uint64 limite = SDL_GetPerformanceFrequency() * segundos;
  int restantes = iniciais;
  while (restantes) {
    tex_bombear(12);
    tex_estatisticas(NULL, &restantes, NULL, NULL, NULL);
    if (!restantes) break;
    if (SDL_GetPerformanceCounter() - inicio >= limite) {
      fprintf(stderr, "Fluxo 07 · %s: %d texturas pendentes após %u s\n", cena, restantes, segundos);
      exit(EXIT_FAILURE);
    }
    SDL_Delay(5);
  }
  return iniciais;
}

static inline int fluxo07_aguardar_texturas(const char *cena) {
  return fluxo07_aguardar_texturas_ate(cena, 15u);
}

#endif
