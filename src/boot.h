#ifndef NV_BOOT_H
#define NV_BOOT_H

#include "gfx.h"

typedef struct {
  int ativo;
  int opaco;
  int estatico;
  int compacto;
  int qualidade;
  float fase;
  float frente;
} BootFundoInfo;

void boot_iniciar(int reduzido);
void boot_atualizar(float dt, int reduzido);
void boot_pular(void);
int boot_ativo(void);
int boot_painel_liberado(void);
GfxRect boot_logo(GfxRect canto, float *alfa);
// Índices da paleta de perfis. Valores intermediários animam a troca de passo.
enum { BOOT_VEU_TURQUESA = 1, BOOT_VEU_VIOLETA, BOOT_VEU_AZUL };
int boot_desenhar(float alfa, float tom);
void boot_soltar(void);
void boot_fundo_info(BootFundoInfo *out);

#ifdef AJUSTES_TESTE
void boot_teste_modo(int cheio);
void boot_teste_estado(float *tempo, float *frente, float *fase, int *qualidade);
#endif

#endif
