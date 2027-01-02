// Viagem de luz do Fluxo 00. Tudo é função da posição no filme.
// Nenhum relógio ou recurso de janela pertence ao guia.
#ifndef NV_GFX_AURORA_H
#define NV_GFX_AURORA_H
#include "gfx.h"
typedef struct {
  float t, viagem, velocidade, giro;  // segundos, profundidade, unidades/s, radianos
  float x, y, intensidade, luz;       // ponto de fuga (0..1), faixa e foco
  float acento, estrelas;             // temperatura e intensidade das partículas
} GfxAurora;
// A cortina e as estrelas podem ser compostas em lados diferentes do título.
// Retorna zero se faltar suporte gráfico. O chamador desenha a capa leve.
int gfx_aurora(GfxRect r, const GfxAurora *p, float alfa);
void gfx_aurora_estrelas(GfxRect r, const GfxAurora *p, float alfa);
int gfx_aurora_marca(GfxRect r, float giro, float rolar, float brilho, float alfa);
#endif
