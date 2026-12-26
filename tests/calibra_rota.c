// A CALIBRACAO E AS TECLAS: quem esta na tela e quem recebe o controle.
// app_central_pode, a ordem de app_evento e a condicao de app_desenhar saem do
// proprio src/app.c (calibra_rota.sh); as telas aqui sao dubles.
#include <SDL2/SDL.h>
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "layout.h"
enum { TELA_LOGIN, TELA_ESCOLHA_PERFIL, TELA_HOME, TELA_PERFIL };
enum { SP_SENSE_NADA, SP_SENSE_PERGUNTAS };
static int tela = TELA_HOME, senseDockPedido, calibra, player, central, sense, emblemaDaTrilha;
static struct { int azulArmado, soAviso; } relogioFoco;
static const char *quem;
static int calibra_aberta(void) { return calibra; }
static int player_aberto(void) { return player; }
static int central_aberta(void) { return central; }
static int senseui_aberto(void) { return sense; }
int layout_modo_mobile(void) { return 0; }
static int mnAppPronto(void) { return 1; }
static void calibra_evento(const SDL_Event *e) { (void)e; quem = "calibra"; }
static void central_evento(const SDL_Event *e) { (void)e; quem = "central"; }
static void senseui_evento(const SDL_Event *e) { (void)e; quem = "sense"; }
#include "rota.h"
static const char *tecla(void) {
  SDL_Event e = {0};
  e.type = SDL_KEYDOWN; e.key.keysym.sym = SDLK_RIGHT;
  quem = ""; rotear(&e); return quem;
}
int main(void) {
  // Home livre: o CH+ segurado abre a Central.
  assert(app_central_pode() && !calibraDesenha() && !strcmp(tecla(), "resto"));
  // Calibracao na tela: nada abre atras dela e as teclas sao dela.
  calibra = 1;
  assert(calibraDesenha() && !app_central_pode() && !strcmp(tecla(), "calibra"));
  // Camada que abriu por fora (o celular): so aparece depois, e nao rouba o controle.
  central = 1; assert(!strcmp(tecla(), "calibra")); central = 0;
  sense = 1; assert(!strcmp(tecla(), "calibra")); sense = 0;
  // O player cobriu a calibracao: teclas e Central voltam a ser do player.
  player = 1;
  assert(!calibraDesenha() && app_central_pode() && !strcmp(tecla(), "resto"));
  central = 1; assert(!strcmp(tecla(), "central")); central = 0;
  // O video acabou: ela volta de onde estava.
  player = 0;
  assert(calibraDesenha() && !strcmp(tecla(), "calibra"));
  puts("calibra_rota: ok");
  return 0;
}
