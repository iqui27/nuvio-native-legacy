// Tela cheia da primeira abertura da TV. Posição lógica em 1920 x 1080.
#ifndef NV_ESTREIA21_UI_H
#define NV_ESTREIA21_UI_H
#include "estreia21_modelo.h"

void estreia21_ui_desenhar(const E21Quadro *q);
// Mesmo índice de q->foco, ou -1 na área sem ação.
int estreia21_ui_alvo(const E21Quadro *q, int x, int y);
void estreia21_ui_liberar(void);

// Peças compartilhadas com o login. O retângulo é o de repouso. O foco
// de um botão usa E21_BOTOES+i, tal como na página de abertura.
void estreia21_ui_fundo(const E21Quadro *q);
void estreia21_ui_botao(const E21Quadro *q, int i, GfxRect r);
void estreia21_ui_titulo(const char *s, float x, float cy, float px, float largura, float a);
#endif
