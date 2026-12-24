// AFUNDAR NO TOQUE: o item em foco afunda enquanto o OK esta apertado e volta com um
// repique curto quando a tecla sobe. A resposta vem no KEYDOWN; a acao continua onde
// cada tela a decide (na Home, no KEYUP: so la se sabe se foi toque ou segurar).
//
// Um toque muito curto ainda afunda inteiro antes de voltar, senao o gesto some
// justo no controle mais rapido.
//
// A ideia veio do press.rs do plx-native; medidas e curva sao do estudo do dono
// (24/12/2026, docs/ui-direto/MOVIMENTO.md).
#ifndef NV_PRESSDIP_H
#define NV_PRESSDIP_H
#include "anim.h"

#define PRESSDIP_ESCALA NV_MOTION_PRESS_SCALE
#define PRESSDIP_RIGIDEZ 70.0f   // a descida: ~2 quadros

typedef struct { float d, v; int ap, fundo; } PressDip;   // d: 1 - escala (0 = em repouso)

// Escala multiplicadora do item em foco no proximo quadro (1 = em repouso).
static inline float pressdip_passo(PressDip *p, int apertado, float dt) {
  const float fim = 1.0f - PRESSDIP_ESCALA;
  if (apertado && !p->ap) p->fundo = 0;
  if (apertado || (p->ap && !p->fundo)) {
    p->d = anim_mola(p->d, fim, dt, PRESSDIP_RIGIDEZ);
    p->v = 0.0f;
    p->ap = 1;
    if (p->d >= fim * 0.95f) p->fundo = 1;
  } else if (p->ap || p->d != 0.0f || p->v != 0.0f) {
    p->ap = 0;
    p->d = anim_mola_z(&p->v, p->d, 0.0f, dt, (float)NV_MOTION_PRESS_W, NV_MOTION_PRESS_Z);
    if (fabsf(p->d) < 0.0008f && fabsf(p->v) < 0.01f) p->d = p->v = 0.0f;
  }
  return 1.0f - p->d;
}
static inline int pressdip_mexe(const PressDip *p) { return p->ap || p->d != 0.0f; }
#endif
