// CANAIS SOBRE O VIDEO (Fluxo 05, O-13 a O-23, O-26 e O-27; movimento T21 e T22):
// a lista que ESQUERDA abre, a mesma lista curta do CH+/CH-, as categorias, os
// recentes de DIREITA e o aviso dos atalhos.
//
// A IMAGEM ACOMPANHA O FOCO ("espiar"): parado num canal, ele abre atras da
// lista; Voltar devolve o canal de antes. Este modulo decide QUANDO e QUAL;
// quem abre o canal e app.c, pelo pedido de canallista_pediu.
#ifndef NV_CANALLISTA_H
#define NV_CANALLISTA_H
#include "addonurl.h"
#include <SDL2/SDL.h>
#include "catalogo.h"
#include "aovivo.h"
#include "esportes.h"

// Pedidos a app.c. `origem` e o canal que estava no ar quando a lista abriu.
enum {
  CL_P_NADA,
  CL_P_ESPIAR,    // abre sem mexer no "ultimo canal"
  CL_P_FICAR,     // escolhido: abre se ainda nao toca e a origem vira o ultimo canal
  CL_P_VOLTAR     // devolve a origem
};
typedef struct { int tipo, comOk; CatItem item; char origemId[80], origemNome[140], origemBase[NV_ADDON_URL_MAX]; } CanalListaPedido;

int  canallista_abrir(void);              // 0 = guia ainda sem lista
int  canallista_zap(int dir);             // CH+/CH- e segurar CIMA/BAIXO; 0 = use o zap antigo
int  canallista_recentes(void);
int  canallista_abrir_em(const char *id); // vindo do guia rapido, na linha dele
// O jogo que passa no canal do ar (canaljogo.inc): o botao Jogo e a folha dele.
int  canallista_tem_jogo(void);
int  canallista_jogo(void);
// VARIOS JOGOS JUNTOS (M-11): os canais e os jogos escolhidos, o do ar primeiro.
#define CL_JUNTOS 4
typedef struct CanalListaJuntos { int n; char id[CL_JUNTOS][96]; EspEvento ev[CL_JUNTOS]; } CanalListaJuntos;
int  canallista_pediu_juntos(CanalListaJuntos *j);
// Preenche a linha do jogo para o OSD, com a faixa do programa no ar. 0 = sem jogo.
int  canallista_jogo_osd(const AoVivoEpg *epg, AoVivoJogo *jogo);
int  canallista_jogo_rever(int idx);      // OK num lance; -1 = mostrar o placar oculto
int  canallista_jogo_revendo(void);
void canallista_jogo_ao_vivo(void);
int  canallista_aberta(void);
float canallista_lista_saida(void);   // 1..0: a lista apagando (ou reabrindo no meio), 0 fora disso
// O-24: 1 = CIMA e BAIXO trocam de canal; 0 = guia e controles.
int  canallista_setas_canal(void);
void canallista_setas_definir(int trocam);
void canallista_atalhos_ver(void);        // O-17 a pedido, tambem fora do player
int  canallista_atalhos_aberto(void);
// O-19: numero, nome e programa do canal que acabou de abrir.
void canallista_faixa(void);
int  canallista_faixa_no_ar(void);
void canallista_fechar(void);             // sem pedir nada
int  canallista_evento(const SDL_Event *e);   // 1 = a tecla era dela
void canallista_passo(float dt, Uint32 agora);
int  canallista_pediu(CanalListaPedido *p);
void canallista_desenhar(Uint32 agora);

// Regras puras (tests/canallista.c).
// Espera antes de abrir a imagem: 0 no toque isolado do CH+/-, 600 ms andando,
// 1,5 s depois de 3 imagens em 10 s (rajada trava a conta no provedor).
static inline Uint32 canallista_espera(int isolado, int imagens10s) {
  return isolado ? 0u : imagens10s > 2 ? 1500u : 600u;
}
// Quantos canais anda a repeticao `rep` de uma tecla segurada numa lista de `n`.
// ponytail: o degrau de 25 e so para listas de milhares; sem ele, ir ao fim de
// 30 mil canais levaria minutos.
static inline int canallista_salto(int rep, int n) { return rep > 45 && n > 2000 ? 25 : rep > 14 ? 5 : 1; }
// Toque da a volta; segurar para na ponta.
static inline int canallista_andar(int n, int atual, int dir, int rep) {
  int v = atual + dir * canallista_salto(rep, n);
  if (n < 1) return 0;
  if (rep) return v < 0 ? 0 : v >= n ? n - 1 : v;
  return (v % n + n) % n;
}
#endif
