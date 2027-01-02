// TRANSPARENCIA SOBRE O VIDEO (.tpk Tizen 8/9).
//
// O nosso GL escreve sobre o furo transparente com blend SRC_ALPHA: o RGB da
// camada sai JA multiplicado pelo alfa. O DALi compoe o GLView como alfa
// "reto" e multiplica de novo: tudo que e translucido sobre o video escurece.
// BlendPreMultipliedAlpha no Renderer do GLView diz a ele que a conta ja foi
// feita. Onde a interface e opaca (alfa 1) as duas contas dao o mesmo.
//
// Nasceu para a borda das legendas (dono 24/10/2026) e so ligava com uma
// legenda do app ou do libass na tela; os controles mudavam de tom quando ela
// entrava ou saia. Medido em 02/01/2027 numa QN80F (Tizen 9.0): sem legenda o
// branco a 50 % sobre preto lia 69 (certo: 128); com a correcao, 119, com e sem
// legenda. Por isso vale o player inteiro. Tizen 8 nao foi medido. Trailer e
// previa do Guia ficam fora de player_aberto() e seguem como antes.
//
// Quem troca e o host (Exibe.cs, Premult), no fio principal; nos pacotes
// 6.0/6.5 (GLWindow) nao ha GLView e nada muda.
#ifdef NV_TPK
#include "player.h"
#include <stdio.h>

typedef void (*TbFnInt)(int);
static TbFnInt hPremult;
static int reenviar;   // o host chegou depois: manda o estado atual de novo

// Host .NET (Exibe.cs). Host mais velho sem a chamada: nunca registra, nada muda.
__attribute__((visibility("default")))
void nv_tpk_premult_registrar(TbFnInt premult) {
  hPremult = premult;
  __atomic_store_n(&reenviar, 1, __ATOMIC_RELEASE);
}

// Fio do app, todo quadro (app.c).
void tpkborda_quadro(void) {
  static int estado;
  int quer = player_aberto();
  if (quer == estado && !__atomic_exchange_n(&reenviar, 0, __ATOMIC_ACQ_REL)) return;
  estado = quer;
  if (hPremult) hPremult(quer);
}
#endif
