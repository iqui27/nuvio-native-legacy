#ifndef NV_GRUPOUI_H
#define NV_GRUPOUI_H

#include <SDL2/SDL.h>
#include <stddef.h>
#include <stdint.h>
#include "grupo.h"

void      grupoui_abrir(void);
void      grupoui_fechar(void);
int       grupoui_aberta(void);
int       grupoui_evento_sdl(const SDL_Event *e);
void      grupoui_atualizar(float dt, Uint32 agora);
void      grupoui_desenhar(Uint32 agora);

/* Evento unico ao confirmar Watch Together com imdb e titulo do vencedor */
int       grupoui_pediu_assistir_juntos(char *imdbOut, size_t nImdb,
                                        char *tituloOut, size_t nTit);
int       grupoui_codigo_ativo(char *cod, size_t n);
GrupoFase grupoui_fase_atual(void);

/* Helpers limpos para testes automatizados e GLES2 */
void        grupoui_teste_esquecer(void);
GrupoMotor *grupoui_teste_motor_mut(void);
void        grupoui_teste_foco(int *zona, int *idx);
void        grupoui_teste_modal_sugerir(int *aberta, int *idx);
int         grupoui_teste_sorteando(void);
unsigned    grupoui_teste_qr_tex(void);
int         grupoui_teste_ultimo_qr_url(char *dst, size_t n);

#endif /* NV_GRUPOUI_H */
