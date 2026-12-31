#ifndef NV_LEITOR_TV_H
#define NV_LEITOR_TV_H
#ifdef NV_TV_ATK
#include <SDL2/SDL.h>
#include "gfx.h"

// Uma camada por quadro. Textos emprestados ate leitor_publicar na thread SDL.
typedef int (*LeitorAcao)(int linha, int coluna, int ativar);
extern int leitor_ativo;
void leitor_iniciar(SDL_Window *win);
void leitor_painel(const char *nome, const char *valor, LeitorAcao acao);
void leitor_botao(int indice, int linha, int coluna, const char *nome,
                  int foco, GfxRect rect, float escala);
void leitor_descartar(void);
void leitor_publicar(int frente);
void leitor_encerrar(void);
#endif
#endif
