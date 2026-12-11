#ifndef NV_BOOT_H
#define NV_BOOT_H

#include "gfx.h"

void boot_iniciar(int reduzido);
void boot_atualizar(float dt, int reduzido);
void boot_pular(void);
int boot_ativo(void);
int boot_painel_liberado(void);
GfxRect boot_logo(GfxRect canto, float *alfa);
int boot_desenhar(float alfa);
void boot_soltar(void);

#ifdef AJUSTES_TESTE
void boot_teste_modo(int cheio);
void boot_teste_estado(float *tempo, float *frente, float *fase, int *qualidade);
#endif

#endif
