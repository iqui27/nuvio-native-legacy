/* Fundo continuo GPU-friendly do Perfis 8/8 (veu 320x180 em textura unica). */
#ifndef NUVIO_P8_VEU_H
#define NUVIO_P8_VEU_H
#include "perfis8.h"

void p8_veu_desenhar(const P8 *cena, int reduzido, float alfa);
void p8_veu_liberar(void);

#endif
