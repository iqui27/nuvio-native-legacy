#ifndef NV_COMPANIONUI_H
#define NV_COMPANIONUI_H

#include <SDL2/SDL.h>
#include "companion.h"

void companionui_abrir_gerenciar(void);
void companionui_abrir_parear(void);
void companionui_abrir_confirmacao(const CompConfirmacao *c);
void companionui_fechar(void);

int  companionui_aberta(void);
int  companionui_evento(const SDL_Event *e);
void companionui_atualizar(float dt, Uint32 agora);
void companionui_desenhar(Uint32 agora);

#endif /* NV_COMPANIONUI_H */
