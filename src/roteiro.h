// ROTEIRO: dirige o app real por arquivo (NUVIO_ROTEIRO) e fotografa a tela.
#ifndef NV_ROTEIRO_H
#define NV_ROTEIRO_H
#include <SDL2/SDL.h>
void roteiro_iniciar(void);
void roteiro_quadro(void);
void roteiro_antes_swap(SDL_Window *win);
int  roteiro_quer_sair(void);
int  roteiro_evento(SDL_Event *e);
int  roteiro_perfil_frio(void);
int  roteiro_sense_lento_ms(void);
int  roteiro_sem_rede(void);
int  roteiro_pediu_trocar_perfil(void);
int  roteiro_sense_falha(void);
#endif
