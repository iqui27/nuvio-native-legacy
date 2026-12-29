#ifndef NV_FILMO_H
#define NV_FILMO_H
#include <SDL2/SDL.h>
void filmo_abrir(void);
// Returns true only after the reversed exit animation settles.
int filmo_atualizar(float dt);
int filmo_saindo(void);   // 1 desde o Voltar ate a folha sumir
// 1 requests closing the person screen; title requests use filmo_titulo().
int filmo_evento(const SDL_Event *e);
void filmo_desenhar(float a);
int filmo_titulo(void);
int filmo_tocar(void);   // 1 uma vez: o ultimo titulo pedido e para tocar

int filmo_foco(void);
int filmo_aba(void);
int filmo_camada(void);
#endif
