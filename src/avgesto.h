// TOCAR OU SEGURAR no canal ao vivo. Puro, para testar sem janela (tests/aovivo.c).
#ifndef NV_AVGESTO_H
#define NV_AVGESTO_H
#include <SDL2/SDL.h>
#include <string.h>

// Com o video limpo, OK, CIMA e BAIXO tem duas acoes: a do toque, que sai ao
// SOLTAR, e a de segurar, que sai aos AV_SEGURA_MS com o dedo ainda na tecla.
// O KEYUP das setas nao e garantido em todo aparelho: sem ele e sem nenhuma
// repeticao, a seta vale como toque (trocar de canal por engano e pior).
// Depois de segurar, a tecla fica morta ate soltar: as repeticoes caem no canal
// que acabou de abrir e apertariam o Pausar dele.
#define AV_SEGURA_MS 500u
#define AV_GESTO_SILENCIO_MS 400u   // KEYUP perdido: sem repeticao por isto, soltou
#define AV_GESTO_PRIMEIRA_MS 600u   // a primeira repeticao demora mais que as outras
#define AV_GESTO_SEM_KEYUP_MS (AV_GESTO_PRIMEIRA_MS + AV_GESTO_SILENCIO_MS)
enum { AV_T_NADA, AV_T_OK, AV_T_CIMA, AV_T_BAIXO };
enum { AV_G_NADA, AV_G_TOQUE, AV_G_SEGURO };
typedef struct { int tecla, repetiu, feito; Uint32 desde, ultimo; } AoVivoGesto;
// 1 quando a tecla ja virou "segurar" e quem chama deve ignora-la.
static inline int aovivo_gesto_morta(AoVivoGesto *g, int tecla, Uint32 agora) {
  if (!g->feito || g->tecla != tecla || (Sint32)(agora - g->ultimo) > (Sint32)AV_GESTO_SILENCIO_MS) return 0;
  g->ultimo = agora;
  return 1;
}
// A tecla ja agiu no KEYDOWN (CIMA fechando os controles): morta ate soltar.
static inline void aovivo_gesto_gastar(AoVivoGesto *g, int tecla, Uint32 agora) {
  g->tecla = tecla; g->repetiu = 0; g->feito = 1; g->desde = agora;
  g->ultimo = agora + (AV_GESTO_PRIMEIRA_MS - AV_GESTO_SILENCIO_MS);
}
static inline void aovivo_gesto_baixar(AoVivoGesto *g, int tecla, Uint32 agora) {
  if (aovivo_gesto_morta(g, tecla, agora)) return;
  // Nem todo aparelho marca a repeticao: a mesma tecla de novo, sem soltar, e uma.
  if (g->tecla == tecla && !g->feito) { g->repetiu = 1; g->ultimo = agora; return; }
  g->tecla = tecla; g->repetiu = g->feito = 0; g->desde = g->ultimo = agora;
}
// AV_G_TOQUE ou AV_G_NADA.
static inline int aovivo_gesto_soltar(AoVivoGesto *g, int tecla) {
  int toque = g->tecla == tecla && !g->feito;
  if (g->tecla == tecla) memset(g, 0, sizeof *g);
  return toque ? AV_G_TOQUE : AV_G_NADA;
}
// Por quadro. `lido` e o instante da ultima leitura de eventos (ver segurar.h).
static inline int aovivo_gesto_passo(AoVivoGesto *g, Uint32 lido) {
  if (!g->tecla || g->feito || (Sint32)(lido - g->desde) < (Sint32)AV_SEGURA_MS) return AV_G_NADA;
  // A primeira repeticao de algumas TVs chega depois do limiar de segurar.
  // Aguarda essa janela antes de concluir que uma seta sem KEYUP foi toque.
  if (g->tecla != AV_T_OK && !g->repetiu &&
      (Sint32)(lido - g->desde) < (Sint32)AV_GESTO_SEM_KEYUP_MS) return AV_G_NADA;
  g->feito = 1; g->ultimo = lido;
  return g->tecla == AV_T_OK || g->repetiu ? AV_G_SEGURO : AV_G_TOQUE;
}
#endif
