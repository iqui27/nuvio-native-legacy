#ifndef NV_REWATCHUI_H
#define NV_REWATCHUI_H
#include "catalogo.h"
#include <SDL2/SDL.h>
// A mesma ilha de contexto para titulo e Continuar assistindo.
void rewatchui_abrir(const CatItem *ci, int origem, int t, int e);
int rewatchui_aberta(void);
void rewatchui_evento(const SDL_Event *ev);
void rewatchui_desenhar(void);
int rewatchui_tocar(char *id, size_t tam, int *t, int *e);

// CONFIRMACAO "PLAY FROM THE BEGINNING" (Fluxo 02, vcR3S): a linha "Play from
// the beginning" do More no hero [spec] pergunta antes de recomecar um ponto
// salvo. Painel em 560,330 (800 de largura): kicker do episodio, pergunta,
// texto e duas pilulas, Start over (foco) e Resume · <restante>. ESQ/DIR sem
// wrap; OK escolhe; Voltar cancela. Quem abriu le a escolha com _pedido.
enum { RWC_NADA = 0, RWC_RECOMECAR, RWC_RETOMAR };
enum { RWC_BOTAO_RECOMECAR = 0, RWC_BOTAO_RETOMAR, RWC_BOTOES };
// `kicker` e `restante` ("22m") ja traduzidos; t/e do episodio do ponto salvo.
void rewatchui_confirmar_abrir(const char *kicker, const char *restante, int t, int e);
int  rewatchui_confirmar_aberta(void);
void rewatchui_confirmar_fechar(void);
int  rewatchui_confirmar_foco(void);
void rewatchui_confirmar_evento(const SDL_Event *ev);
void rewatchui_confirmar_desenhar(float a);
// RWC_* da ultima escolha (uma vez; depois volta a RWC_NADA).
int  rewatchui_confirmar_pedido(void);
#endif
