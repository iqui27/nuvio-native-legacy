// Fluxo 00 da TV. Antes do login a capa usa a solicitação do próprio login.
// Depois do login, abrir somente após a escolha autorizada do perfil.
#ifndef NV_ESTREIA21_H
#define NV_ESTREIA21_H
#include <SDL2/SDL.h>
void estreia21_iniciar(int habilitar);
int estreia21_habilitada(void);
void estreia21_login(Uint32 agora);
int estreia21_capa(void);
void estreia21_fim_login(void);
void estreia21_retorno_login(void);
void estreia21_retomar(Uint32 agora);
int estreia21_perfil(Uint32 agora);
int estreia21_aberta(void);
// O filme da atualização, antes da escolha de perfil. Não usa dado de perfil.
int estreia21_filme(Uint32 agora);
int estreia21_filme_ativo(void);
int estreia21_filme_fim(void); // 1 uma única vez, no quadro em que ele sai
int estreia21_gesto(const SDL_Event *e);
int estreia21_evento(const SDL_Event *e);
void estreia21_atualizar(float dt, Uint32 agora);
void estreia21_desenhar(Uint32 agora);
int estreia21_pediu_inicio(void);
int estreia21_pediu_companion(void);
int estreia21_companion_ativo(void);
void estreia21_cancelar(void);
void estreia21_liberar(void);

#ifdef AJUSTES_TESTE
#include "estreia21_modelo.h"
void estreia21_quadro_teste(E21Quadro *q);
#endif
#endif
