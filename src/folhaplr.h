// PECAS DAS FOLHAS DO PLAYER NA TV (Fluxo 11, 24/12/2026): cartao, linha, texto e
// a mola de foco de cada item. O foco nunca tem contorno: a superficie clareia,
// cresce 5 px por lado (linha de lista nao cresce) e ganha sombra; a tinta escurece.
// Isso e o Claro. No Discreto nada muda de cor: o item inteiro cresce e ganha sombra.
#ifndef NV_FOLHAPLR_H
#define NV_FOLHAPLR_H
#include <SDL2/SDL.h>
#include "anim.h"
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
// Tom para desenhar, nunca para rasterizar. Vai de 243 a 11 (Claro) ou 255 (Discreto).
int  ftv_tinta(float f);
// Texto centrado em yc. al: 0 esquerda, 1 direita, 2 centro. `forca` e a opacidade em repouso.
float ftv_texto(TxtEstilo e, const char *s, float x, float yc, float max, int al, float f, float forca, float a);
void ftv_icone(const char *ic, float x, float yc, float tam, float f, float forca, float a);
// Interruptor: o botao anda junto com a mola do valor (0..1).
void ftv_chave(float x, float yc, float lig, float f, float a);

// A LINHA QUE CRESCE E CONTA MAIS (Episodios, Cenas, O que eu perdi, Fontes). A linha em foco
// vai de `fechada` a `aberta` px; a anterior fecha ao mesmo tempo, entao a folha nao muda de
// tamanho. A lista rola sozinha para manter a linha aberta inteira na janela.
#define FTV_LV_MAX 400
typedef struct {
  float f[FTV_LV_MAX], v[FTV_LV_MAX];   // 0 fechada .. 1 aberta
  float rol, vrol, fechada, aberta, vao;
  int n, foco, chave;                   // `chave`: mudou, a lista recomeca sem animar
  AnimRelogio t;
} FtvViva;
// Um passo por quadro. `foco` < 0 = nenhuma aberta. `janela` = altura visivel.
void ftv_viva_passo(FtvViva *l, int chave, int n, int foco, float janela);
// Altura de todas as linhas com uma aberta, e o retangulo da linha i (y relativo ao topo da lista).
float ftv_viva_altura(const FtvViva *l, int n);
float ftv_viva_y(const FtvViva *l, int i, float *h);
// A luz da linha: Claro pinta; Discreto nao. Devolve f preso em 0..1.
float ftv_viva_luz(GfxRect r, float f, float a);
// Opacidade do texto curto e do completo. A soma nunca cai abaixo de 0,5.
void ftv_viva_textos(float f, float *curto, float *completo);
// Na expansão a foto termina entre x + 99 e x + 298. O título curto
// acompanha a borda sem mudar a largura da textura a cada quadro.
static inline float ftv_viva_texto_x(GfxRect r, float f) {
  return r.x + 116.0f + 206.0f * f;
}
// Foto que cresce de `p` para `g` com a linha, e a barra de titulo comum das folhas.
GfxRect ftv_mistura(GfxRect p, GfxRect g, float f);
void ftv_foto(GfxRect r, float raio, const char *url, float a);
// Segmentado de temporadas e abas. A mola do grupo e o endereco estavel da lista.
void ftv_abas(GfxRect r, const char *const *rot, int n, int sel, FtvMola *foco, int on, float dt, float a);
#endif
