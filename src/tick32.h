#ifndef NV_TICK32_H
#define NV_TICK32_H
#include <stdint.h>

/* Prazo de um relogio uint32 (SDL_GetTicks) vencido? A distancia modular
 * atravessa o wrap de 49,7 dias; vale para prazos muito abaixo de 2^31 ms. */
static inline int nv_tick32_venceu(uint32_t agora, uint32_t alvo) {
  return (uint32_t)(agora - alvo) < ((uint32_t)1u << 31);
}

#endif
