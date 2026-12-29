// Fluxo 11, B · Ilha. Uma interrupcao pode passar por varias URLs e pelo
// Sense. A espera pertence a reproducao, nao ao pipeline de cada tentativa.
#ifndef NV_PLAYER_RECUPERACAO_H
#define NV_PLAYER_RECUPERACAO_H
#include <stdint.h>

typedef struct {
  int tocou, ativa;
  uint32_t desde;
} PlrRecuperacao;

static inline void plr_recuperacao_esperar(PlrRecuperacao *r, uint32_t agora, uint32_t bufferMs) {
  if (!r->tocou || r->ativa) return;
  r->ativa = 1;
  r->desde = agora - bufferMs;
}

static inline int plr_recuperacao_mostrar(PlrRecuperacao r, uint32_t agora) {
  // O job pode comecar alguns ms depois do tick do quadro. Zero e um
  // instante valido, inclusive quando o contador de 32 bits vira.
  return r.ativa && (int32_t)(agora - r.desde) >= 900;
}

#endif
