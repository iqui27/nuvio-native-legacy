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
enum { AV_T_NADA, AV_T_OK, AV_T_CIMA, AV_T_BAIXO };
enum { AV_G_NADA, AV_G_TOQUE, AV_G_SEGURO };
typedef struct { int tecla, repetiu, feito; Uint32 desde, ultimo; } AoVivoGesto;
// 1 quando a tecla ja virou "segurar" e quem chama deve ignora-la.
static inline int aovivo_gesto_morta(AoVivoGesto *g, int tecla, Uint32 agora) {
  if (!g->feito || g->tecla != tecla || (Uint32)(agora - g->ultimo) > AV_GESTO_SILENCIO_MS) return 0;
  g->ultimo = agora;
  return 1;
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
  g->feito = 1; g->ultimo = lido;
  return g->tecla == AV_T_OK || g->repetiu ? AV_G_SEGURO : AV_G_TOQUE;
}
#endif
