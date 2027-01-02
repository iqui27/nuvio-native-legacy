// FUSAO DE CENA COM MOVIMENTO REDUZIDO (regra 8 de docs/ui-direto/MOVIMENTO.md): o foco
// troca direto, mas superficie e cena ainda se fundem em 120 ms. As funcoes de anim.h
// devolvem o alvo no mesmo quadro quando reduzidas; estas seguram a fusao.
#ifndef NV_FUSAO_H
#define NV_FUSAO_H
#include "anim.h"

#define FUSAO_REDUZIDA_MS 120.0f

static inline float fusao_rampa(float v, float alvo, float dt, float ms) {
  if (anim_politica_reduzida && ms > FUSAO_REDUZIDA_MS) ms = FUSAO_REDUZIDA_MS;
  float passo = dt * 1000.0f / ms;
  return alvo > v ? fminf(alvo, v + passo) : fmaxf(alvo, v - passo);
}
// Mola de tela: reduzida, vira a fusao de 120 ms. Quem desloca zera o deslocamento.
static inline float fusao_mola(float v, float alvo, float dt, float mola) {
  return anim_politica_reduzida ? fusao_rampa(v, alvo, dt, FUSAO_REDUZIDA_MS) : anim_mola(v, alvo, dt, mola);
}
#endif
