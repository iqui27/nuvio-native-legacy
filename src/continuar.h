#ifndef NV_CONTINUAR_H
#define NV_CONTINUAR_H
#include "catalogo.h"
#include "gfx.h"

// Conteudo sobre a capa; a home continua responsavel por imagem e foco.
// `raio`: o MESMO raio da arte do cartao (fracao da altura, raioDe em home.c).
void continuar_desenhar(const CatItem *item, GfxRect card, float raio);
// O "a seguir" que AINDA NAO FOI AO AR (issue #127) diz quando estreia:
// "Estreia 20 dez" (`maiusc`: "ESTREIA 20 DEZ") em `out`. 0 = nao e estreia
// futura e quem chamou segue com "A seguir" ou o tempo que falta. Uma decisao
// so para o card classico, o cartao e o destaque do M6 (homem6.c).
int continuar_estreia(const CatItem *item, int maiusc, char *out, size_t n);
// O veu da base que continuar_desenhar pede (gfx_veu_base): a home o poe
// dentro da arte (gfx_veu_card_por) antes de desenha-la.
#define NV_CW_VEU_F 0.66f
#define NV_CW_VEU_A 0.88f
#endif
