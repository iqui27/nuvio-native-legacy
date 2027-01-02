#ifndef NV_SENSE_MOVIMENTO_H
#define NV_SENSE_MOVIMENTO_H
#include <stdint.h>

/* Progresso linear reversivel. 0 = Dock, 1 = ilha. */
static inline float sense_tempo(float t, float dt, int abrirDock, int reduzido) {
  if (reduzido) return abrirDock ? 0 : 1;
  t += dt * (abrirDock ? -1.0f/.320f : 1.0f/.420f);
  return t <= .000001f ? 0 : t >= .999999f ? 1 : t;
}
static inline float sense_expansao(float t) {
  return 1 - t*t*(3 - 2*t);
}

/* O destino logico muda na tecla. O desenho parte dos pesos atuais,
   inclusive se a tecla repetir antes dos 240 ms. -1 = fora da fileira. */
typedef struct {
  uint32_t inicio;
  int alvo;
  float de[3];
} SenseMov;
static inline void sense_pesos(SenseMov *m, int alvo, uint32_t agora,
                               int reduzido, float pesos[3]) {
  uint32_t dt = agora - m->inicio;
  float u = dt >= 240 ? 0 : 1 - dt/240.0f;
  float resto = u*u*u;
  for (int i=0; i<3; ++i) {
    pesos[i] = reduzido ? (float)(i == alvo) :
      m->de[i]*resto + (float)(i == m->alvo)*(1-resto);
    if (reduzido || alvo != m->alvo) m->de[i] = pesos[i];
  }
  if (reduzido || alvo != m->alvo) m->inicio = agora;
  m->alvo = alvo;
}
#endif
