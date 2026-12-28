// CRISTAL DA PESSOA (fluxo 07, shaders/f07-cristal-v1.glsl, forma 1): a mesma conta
// do shader da prancha, feita uma vez por nivel num fio proprio e guardada em
// textura. Nada roda por quadro. Cor #F0A05A; nivel 0 a 5 (4 ouro, 5 platina).
#ifndef NV_CRISTALP_H
#define NV_CRISTALP_H
#include "gfx.h"
GLuint cristalp_tex(int nivel, int lado);   // 0 enquanto calcula; no fio de desenho
#endif
