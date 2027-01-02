#ifndef NV_ACERTAFOTOS_H
#define NV_ACERTAFOTOS_H
#include "gfx.h"
// ACERTAR A MINIATURA: com o video pausado, guarda as miniaturas em volta daquele ponto. Nos
// Ajustes a pessoa diz qual delas e a cena em que parou, e a diferenca vira o ajuste. O
// quadro do video em si a TV nao deixa copiar.
#define ACERTAFOTOS_N 7
// Todo quadro do player, no fio que desenha. `chave` = titulo e episodio.
void acertafotos_passo(const char *chave, double pos, int parado, unsigned agora);
// Quantas ha; `pos` = onde o video parou, `offsetMs` = o ajuste que valia ao guardar.
int  acertafotos_ler(double *pos, long *offsetMs);
double acertafotos_tempo(int i);
void acertafotos_desenhar(int i, GfxRect r, float raioPx, float a);
#endif
