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
// wrap; OK, toque ou clique escolhem; Voltar cancela. Quem abriu le a escolha
// com _pedido UMA vez por quadro (fora do evento: o toque escolhe sem tecla) e
// confere o alvo com _alvo antes de agir.
enum { RWC_NADA = 0, RWC_RECOMECAR, RWC_RETOMAR };
enum { RWC_BOTAO_RECOMECAR = 0, RWC_BOTAO_RETOMAR, RWC_BOTOES };
// `alvo` e o id do titulo (imdb) do ponto salvo; `kicker` ja traduzido;
// `restMin` os minutos que faltam (0 = duracao desconhecida); t/e do episodio
// do ponto salvo (0/0 no filme).
void rewatchui_confirmar_abrir(const char *alvo, const char *kicker, int restMin, int t, int e);
int  rewatchui_confirmar_aberta(void);
void rewatchui_confirmar_fechar(void);
// Perda de foco: o OK descido na confirmacao deixa de valer; ela fica aberta.
void rewatchui_confirmar_soltar_ok(void);
int  rewatchui_confirmar_foco(void);
void rewatchui_confirmar_evento(const SDL_Event *ev);
void rewatchui_confirmar_desenhar(float a);
// RWC_* da ultima escolha (uma vez; depois volta a RWC_NADA).
int  rewatchui_confirmar_pedido(void);
// O alvo que a confirmacao apresentou (id e t/e). 0 sem alvo.
int  rewatchui_confirmar_alvo(char *alvo, size_t n, int *t, int *e);
// As frases que a confirmacao aberta mostra (texto e o botao Resume). 0 fechada.
int  rewatchui_confirmar_texto(char *texto, size_t nt, char *retomar, size_t nr);
#endif
