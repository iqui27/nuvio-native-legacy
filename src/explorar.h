// Explorar 2.0: climas na entrada e, por titulo, a vizinhanca (pessoa, tema,
// recomendados, amigos) com uma trilha de onde a pessoa veio. Os dados vem de
// mapa.c (catalogo local na hora, TMDB num fio, com cache); este modulo so
// desenha e navega.
#ifndef NV_EXPLORAR_H
#define NV_EXPLORAR_H

#include <SDL2/SDL.h>
#include "mapa.h"
#include "gfx.h"

void explorar_iniciar(void);
// Comeca a toca no titulo `o` (o circular "Explorar" da pagina do titulo).
// Chamar DEPOIS de explorar_iniciar: Voltar no primeiro degrau pede a pagina
// do titulo de volta (explorar_pediu_abrir).
void explorar_abrir_titulo(const MapaObra *o);
// Variante do selo do Farol: desce filtrada pelo fio (kw de tema ou genero).
// `temaEhGenero` = 1 quando o fio e nome de genero local, nao palavra-chave.
void explorar_abrir_titulo_fio(const MapaObra *o, const char *temaFio, int temaEhGenero);
// Variante com id canonico do genero (> 0 quando conhecido pelo Detalhe).
void explorar_abrir_titulo_selo(const MapaObra *o, const char *temaFio, int temaEhGenero,
                                long generoId);
// Abertura direta de fluxos do Nuvio Sense dentro do Explorar.
enum { EX_SENSE_PEDIR = 1, EX_SENSE_PERGUNTAS, EX_SENSE_ACHAR, EX_SENSE_MIXES };
void explorar_abrir_sense(int modo, int arg);
void explorar_encerrar(void);
void explorar_evento(const SDL_Event *e);
void explorar_atualizar(float dt, Uint32 agora);
void explorar_desenhar(Uint32 agora);

// Flags de navegacao no mesmo contrato das outras telas: a leitura consome o
// pedido, evitando reabrir o detalhe ou a barra lateral em todos os quadros.
int explorar_quer_sair(void);
// F-04/F-05: os resultados do Sense tem a barra no topo (48,48); a pilula do
// menu nao aparece por cima deles.
int explorar_resultados_ativos(void);
// F-04: abre a resposta de titulos pronta na ilha como resultado do Explorar;
// `origem` e a pilula da ilha (vira a barra em 465 ms).
void explorar_abrir_resposta(const char *titulo, const int *catIdx, int n, GfxRect origem);
int explorar_pediu_relogio(void);
int explorar_pediu_abrir(int *indice);
int explorar_pediu_abrir_ep(int *indice, int *temporada, int *episodio);

#endif
