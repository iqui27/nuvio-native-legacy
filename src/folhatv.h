// PECAS DAS FOLHAS DO PLAYER NA TV (Fluxo 11, 24/12/2026): cartao, linha, texto e
// a mola de foco de cada item. O foco nunca tem contorno: a superficie clareia,
// cresce 5 px por lado (linha de lista nao cresce) e ganha sombra; a tinta escurece.
// Isso e o Claro. No Discreto nada muda de cor: o item inteiro cresce e ganha sombra.
#ifndef NV_FOLHATV_H
#define NV_FOLHATV_H
#include "gfx.h"
#include "text.h"
typedef struct { float x, v; } FtvMola;
// Passo da mola de foco (0..1, passa um pouco do ponto ao entrar).
void ftv_foco(FtvMola *m, int on, float dt);
// Abre e fecha um item (cartao ou linha). No Discreto ele cresce inteiro e os outros apagam um
// pouco; no Claro nao faz nada, quem acende e o ftv_cartao/ftv_linha.
void ftv_item_ini(GfxRect r, float f);
void ftv_item_fim(void);
// Cartao em repouso + luz do foco `f`. `cresce` em px por lado.
void ftv_cartao(GfxRect r, float raioPx, float f, float cresce, float a);
// So a luz (linha de lista: sem superficie em repouso).
void ftv_linha(GfxRect r, float raioPx, float f, float a);
int  ftv_tinta(float f);                       // 243 em repouso, 11 com foco
// Texto centrado em yc. al: 0 esquerda, 1 direita, 2 centro. `forca` e a opacidade em repouso.
float ftv_texto(TxtEstilo e, const char *s, float x, float yc, float max, int al, float f, float forca, float a);
void ftv_icone(const char *ic, float x, float yc, float tam, float f, float forca, float a);
#endif
