// O DISCO DAS FAIXAS (cinemablista.inc): um sulco por faixa, da borda para o centro, na
// largura da duracao dela. Pintado uma vez por album num fio proprio; nada por quadro.
#ifndef NV_VINIL_H
#define NV_VINIL_H
#include "gfx.h"
#define VINIL_FORA   0.965f   // raio da borda da primeira faixa, em fracao do disco
#define VINIL_DENTRO 0.360f   // onde a ultima acaba; dali para dentro e o selo
// Raios (fora, dentro) da faixa i, 0..1. `dur` em segundos; 0 conta como a media.
void vinil_sulco(const int *dur, int n, int i, float *fora, float *dentro);
GLuint vinil_tex(const int *dur, int n);   // 0 enquanto pinta; no fio de desenho
#endif
