// O TEXTO QUE MUDA DE PESO COM O FOCO. Os dois pesos (e as vezes os dois corpos) tem
// larguras diferentes: cruzar um sobre o outro parado mostra a frase dobrada, e trocar no
// meio da um tranco. As duas linhas prontas sao esticadas para a MESMA caixa, que vai de
// uma a outra com `f`, e so entao se cruzam: le-se um texto so, encorpando no lugar.
// Nada e rasterizado por quadro. `x` e a borda esquerda e `cy` o meio da linha.
#ifndef NV_TEXTOPESO_H
#define NV_TEXTOPESO_H
#include "text.h"
#include "anim.h"
#ifdef RESOLVER_TESTE
#pragma weak txt_desenhar_rect
#pragma weak txt_desenhar_tom
#endif

static inline float texto_peso_larg(TxtLinha leve, TxtLinha forte, float f) {
  return anim_mistura((float)leve.w, (float)forte.w, f);
}
static inline void texto_peso(TxtLinha leve, TxtLinha forte, float x, float cy, float f,
                              float r, float g, float b, float a) {
  if (f <= 0.004f || f >= 0.996f) {
    TxtLinha l = f <= 0.004f ? leve : forte;
#ifdef RESOLVER_TESTE
    if (!txt_desenhar_tom) { txt_desenhar_alpha(l, x, cy - (float)l.h * 0.5f, a); return; }
#endif
    txt_desenhar_tom(l, x, cy - (float)l.h * 0.5f, r, g, b, a);
    return;
  }
  float h = anim_mistura((float)leve.h, (float)forte.h, f);
  GfxRect q = { x, cy - h * 0.5f, texto_peso_larg(leve, forte, f), h };
  // O forte sobe por cima do leve inteiro: a tinta nao afina no meio do caminho.
  txt_desenhar_rect(leve, q, r, g, b, a * (1.0f - f * f));
  txt_desenhar_rect(forte, q, r, g, b, a * f);
}
#endif
