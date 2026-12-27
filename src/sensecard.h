// O CARD DO SENSE (Fluxo01 "Sense na Home", 25/12/2026): a frente, com o fato em
// destaque sobre a arte do titulo, e o verso, que se abre com o OK girando como no
// Mural: por que a fileira esta ali e o que da para fazer com ela.
// O modulo so desenha e escolhe; quem executa e a Home (sensecard_pediu).
#ifndef NV_SENSECARD_H
#define NV_SENSECARD_H
#include <SDL2/SDL.h>
#include "faroldica.h"
#include "farol.h"
#include "gfx.h"

typedef enum { SC_NADA = 0, SC_PRINCIPAL, SC_DETALHES, SC_SALVAR, SC_TROCAR, SC_ESTILO, SC_HOJE_NAO, SC_OCULTAR } SenseCardAcao;
#define SC_CENAS 7
typedef struct {
  char chave[64], titulo[160];
  int  nTitulos;
  char capa[4][512];        // cartazes da propria fileira (frente das perguntas e verso sem titulo)
  char cena[SC_CENAS][512];        // e as cenas deles: o card que abre uma pagina do Sense e feito delas
  FarolMotivoConta mot[4]; int nMot;
} SenseCardFil;

// A largura do card aberto na fileira, para a altura `h` dela.
float sensecard_largura(float w, float h);
// A frente. `raio` no padrao da Home (fracao da altura). `abre` 0 = resumo, do tamanho dos
// vizinhos; 1 = aberto no foco: a arte larga, o botao, uma frase e um desenho do fato.
void sensecard_frente(const FarolDica *d, const SenseCardFil *f, GfxRect r, float raio, float foco, float abre, float alpha);
// O contorno discreto dos outros cards da fileira. `raio` idem.
// O anel em volta do botao enquanto o OK esta seguro (0..1): cheio, o card vira.
void sensecard_segurando(float p);
void sensecard_contorno(GfxRect r, float raio, float alpha);
void sensecard_marca(GfxRect r, float alpha);

void sensecard_abrir(const FarolDica *d, const SenseCardFil *f, GfxRect origem, float raio);
int  sensecard_aberta(void);
void sensecard_evento(const SDL_Event *e);
// `congelado` = a Home esta no snapshot: quem pinta o fundo inteiro e o card.
void sensecard_desenhar(int congelado);
SenseCardAcao sensecard_pediu(char *chave, size_t cap);
void sensecard_fechar(void);          // sem animacao: a Home mudou por baixo
#endif
