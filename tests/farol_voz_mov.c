#include "farolvozmov.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>

static void perto(float a, float b) {
  assert(fabsf(a - b) < 1e-4f);
}

int main(void) {
  /* T5a/T5b entrada linear 55% -> 100% em 160 ms */
  float ms = 0.0f;
  perto(fv_opacidade(ms), 0.55f);

  /* dt negativo ou zero nao recua */
  ms = fv_avancar(ms, -0.050f, 0);
  perto(ms, 0.0f);
  perto(fv_opacidade(ms), 0.55f);

  /* 80 ms -> 77.5% */
  ms = fv_avancar(ms, 0.080f, 0);
  perto(ms, 80.0f);
  perto(fv_opacidade(ms), 0.775f);

  /* 160 ms -> 100%, saturado acima de 160 ms */
  ms = fv_avancar(ms, 0.080f, 0);
  perto(ms, 160.0f);
  perto(fv_opacidade(ms), 1.0f);
  ms = fv_avancar(ms, 0.500f, 0);
  perto(ms, 160.0f);
  perto(fv_opacidade(ms), 1.0f);

  /* Movimento reduzido: corte imediato (160 ms / 100%) e nao repete ao desligar RM */
  ms = fv_avancar(0.0f, 0.0f, 1);
  perto(ms, FV_ENTRADA_MS);
  perto(fv_opacidade(ms), 1.0f);
  ms = fv_avancar(ms, 0.016f, 0);
  perto(ms, FV_ENTRADA_MS);
  perto(fv_opacidade(ms), 1.0f);

  /* A6 pulso cosseno 2000 ms: 1.0 em 0/2000 ms, 0.45 em 1000 ms, 0.66 em RM */
  perto(fv_pulso(0.0f, 0), 1.0f);
  perto(fv_pulso(500.0f, 0), 0.725f);
  perto(fv_pulso(1000.0f, 0), 0.45f);
  perto(fv_pulso(1500.0f, 0), 0.725f);
  perto(fv_pulso(2000.0f, 0), 1.0f);
  perto(fv_pulso(0.0f, 1), 0.66f);
  perto(fv_pulso(500.0f, 1), 0.66f);
  perto(fv_pulso(1000.0f, 1), 0.66f);
  perto(fv_pulso(2000.0f, 1), 0.66f);

  printf("farol_voz_mov: tudo ok\n");
  return 0;
}
