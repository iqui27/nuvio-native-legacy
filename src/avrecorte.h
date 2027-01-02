// O AVATAR SEM FUNDO (dono, 24/12: "nao pode ter o fundo e o contorno").
//
// Os avatares do Nuvio chegam com um fundo de cor lisa pintado na imagem. Aqui
// ele sai: a cor da borda cresce para dentro ate encontrar o desenho, e a
// beirada fica com alfa parcial, sem franja. Foto de verdade (borda que nao e
// lisa) nao e tocada: avrec_textura devolve 0 e quem desenha usa o circulo.
//
// O recorte roda num fio proprio, uma vez por imagem; o fio de desenho so sobe
// a textura pronta.
#ifndef NV_AVRECORTE_H
#define NV_AVRECORTE_H
#include "gfx.h"
// A textura recortada (quadrada, alfa reto) ou 0: ainda nao ha, ou nao da.
GLuint avrec_textura(const char *url);
// So a conta, em RGBA8 (w*h*4), no lugar. 1 = recortou; 2 = ja veio recortada; 0 = fundo nao e liso.
int avrec_recortar(unsigned char *px, int w, int h);
// Desenha o avatar recortado em `r`. 0 = nao ha recorte (nada desenhado).
int avrec_desenhar(GfxRect r, const char *url, float a);
#endif
