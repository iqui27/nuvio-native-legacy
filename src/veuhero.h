#ifndef NV_VEUHERO_H
#define NV_VEUHERO_H
#include <math.h>
#include "gfx.h"
#include "corviva.h"
#include "ajustes.h"

typedef struct { float p, v; } VeuMola;
// Solucao exata da mola critica. Uma inversao conserva a velocidade.
static inline void veuPasso(VeuMola *m, float alvo, float dt, float w, int salto, int reduz) {
  if (salto) { m->p = alvo; m->v = 0; return; }
  if (reduz) {
    m->p += fminf(dt/.12f, fmaxf(-dt/.12f, alvo-m->p));
    m->v = 0;
  } else {
    float d=m->p-alvo, b=m->v+w*d, e=expf(-w*dt);
    m->p=alvo+(d+b*dt)*e;
    m->v=(m->v-w*b*dt)*e;
  }
  if (fabsf(m->p-alvo)<.001f && fabsf(m->v)<.025f) { m->p=alvo; m->v=0; }
}
enum { VEU_DET=1, VEU_MOD, VEU_DIN };
static inline float veuTemperatura(void) {
  // A luz vem da arte, independente da cor complementar do botao.
  return ajustes_cor_viva()==CORVIVA_IMERSIVA ? nv_luz_viva[0]-nv_luz_viva[2] : 0;
}
static inline void veuHero(GfxRect tela, int tipo, float k, float a) {
  if (a<=.002f) return;
  float t=veuTemperatura();
  float quente=fminf(1,fmaxf(0,(t-.025f)*5));
  float fria=fminf(1,fmaxf(0,(-t-.025f)*5));
  gfx_rect(tela,0,GFX_VINHETA,0,-(float)tipo,k,0,quente,0,fria,a);
}
#endif
