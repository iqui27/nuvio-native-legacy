// AS PAGINAS DO SENSE (pranchas "Sense · implementar" 1 a 7): Este ou aquele, A semana, A
// noite e Sua Home do seu jeito. Tela inteira sobre a Home, que fica parada por tras. O modulo
// desenha e escolhe; quem toca e abre titulo e a Home (sensepag_pediu).
#ifndef NV_SENSEPAG_H
#define NV_SENSEPAG_H
#include <SDL2/SDL.h>
#include "faroldica.h"
enum { SPG_NADA = 0, SPG_DUELO, SPG_SEMANA, SPG_NOITE, SPG_HOME };
// 1 = abriu. 0 = ainda nao ha o que mostrar (poucos titulos, noites ou sessoes).
int  sensepag_abrir(int qual);
int  sensepag_aberta(void);
void sensepag_fechar(void);
void sensepag_evento(const SDL_Event *e);
void sensepag_desenhar(void);
// O titulo escolhido. `tocar` 1 = tocar; 0 = abrir a pagina dele.
int  sensepag_pediu(FarolDica *alvo, int *tocar);
// O card do dia quando ele e uma destas paginas: Sua Home (uma vez por mes, com 14 noites),
// A semana (domingo) ou A noite (sexta e sabado). 0 = o dia e das dicas de sempre.
int  sensepag_proposta(int perfil, int dia, FarolDica *d);
// A NOITE EMENDADA. `imdb` toca como um bloco dela (o player fecha sozinho no fim); e, ao sair do
// player, 1 = terminou e a pagina ja esta aberta no bloco seguinte, tocando em `contagem` s
// (0 = espera o OK).
int  sensepag_noite_tocando(const char *imdb);
int  sensepag_noite_saiu(const char *imdb, int terminou, int contagem);
void sensepag_esquecer(void);         // a conta saiu: fecha e solta o que era dela
int  sensepag_pode_desfazer(void);
int  sensepag_desfazer(void);         // a Home de antes da ultima proposta aceita
#endif
