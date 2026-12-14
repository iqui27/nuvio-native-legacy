// dt de um contador de alta resolucao (SDL_GetPerformanceCounter), em segundos.
//
// SDL_GetTicks em ms inteiros entrega dt=0 ou 1 ms a ~1000 fps e as molas andam
// em degraus. Aqui o dt e calculado em double e NUNCA vira NaN nem salto:
//   - `ult` zero (nenhum quadro antes) ou `freq` zero (timer indisponivel): 0;
//   - `agora` <= `ult` (relogio nao monotonico): 0, nao o underflow de uint64
//     que dividiria para ~1,8e19 e bateria no teto;
//   - acima de `teto` (voltar de suspensao): `teto`.
// Funcao pura: o teste (tests/anim_vocabulario.c) dirige os contadores que quiser.
#ifndef NV_ANIMDT_H
#define NV_ANIMDT_H
#include <stdint.h>

static inline float anim_dt_contador(uint64_t agora, uint64_t ult, uint64_t freq, float teto) {
  if (!ult || !freq || agora <= ult) return 0.0f;
  double segundos = (double)(agora - ult) / (double)freq;
  return segundos > (double)teto ? teto : (float)segundos;
}

#endif
