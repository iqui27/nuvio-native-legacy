// A folha "Digitar pelo celular" sobre a Busca: estados, foco, OK e conexao, com o
// companion de mentira. Com um argumento, grava as capturas <arg>-*.bmp.
#include "busca.h"
#include "dados.h"
#include "ajustes.h"
#include "catalogo.h"
#include "gfx.h"
#include "text.h"
#include "tex_cache.h"
#include "companionui.h"
#include <SDL2/SDL.h>
#include <SDL2/SDL_image.h>
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static CompPareamentoInfo servidor;
static int pedidos, cancelados, resposta = -1;
static int t_iniciar(int casa) {
  servidor = (CompPareamentoInfo){ .estado = COMP_PAR_PRONTO, .restanteS = 272, .escopoCasa = casa };
  snprintf(servidor.codigo, sizeof servidor.codigo, "%06d", 731904 + pedidos++);
  snprintf(servidor.url, sizeof servidor.url, "https://example.invalid/companion/teste/%s", servidor.codigo);
  return 1;
}
static int t_confirmar(const char *id, int sim) {
  (void)id; resposta = sim; servidor.estado = sim ? COMP_PAR_CONFIRMADO : COMP_PAR_RECUSADO; return 1;
}
// Os dois botoes de sempre; os tres (Celular de visita) estao em celular_visita.c.
#include "celbotao.h"
static int t_celdig(void) { return 0; }
#define celb_digitar_disponivel t_celdig
#define companion_iniciar_pareamento t_iniciar
#define companion_confirmar_pareamento t_confirmar
#define companion_estado_pareamento(out) (*(out) = servidor)
#define companion_cancelar_pareamento() (cancelados++, servidor.estado = COMP_PAR_NENHUM)
#define companion_recarregar_dispositivos() ((void)0)
#include "../src/companionui.c"
#undef celb_digitar_disponivel

static SDL_Window *janela;
static const char *saida;
static void quadro(void) {
  SDL_PumpEvents(); txt_novo_quadro(); tex_novo_quadro(); tex_bombear(12); gfx_novo_quadro();
  busca_atualizar(1 / 60.f, SDL_GetTicks());
  companionui_atualizar(1 / 60.f, SDL_GetTicks());
  glClearColor(.05f, .05f, .05f, 1); glClear(GL_COLOR_BUFFER_BIT);
  busca_desenhar(SDL_GetTicks());
  companionui_desenhar(SDL_GetTicks());
  SDL_GL_SwapWindow(janela);
}
// Pelo menos `ms` e tantos quadros de 1/60 quantos cabem nele: numa placa por
// software o relogio anda e as molas (dt fixo) ficariam no meio.
static void espera(Uint32 ms) {
  Uint32 t = SDL_GetTicks(); int n = (int)(ms * 60 / 1000);
  while (SDL_GetTicks() - t < ms || n > 0) { quadro(); n--; if (SDL_GetTicks() - t < ms) SDL_Delay(4); }
}
static void foto(const char *n) {
  char arq[600]; unsigned char *p; SDL_Surface *s;
  if (!saida) return;
  p = malloc(1920 * 1080 * 4); glReadPixels(0, 0, 1920, 1080, GL_RGBA, GL_UNSIGNED_BYTE, p);
  s = SDL_CreateRGBSurfaceWithFormat(0, 1920, 1080, 32, SDL_PIXELFORMAT_RGBA32);
  for (int y = 0; y < 1080; y++) memcpy((char *)s->pixels + y * s->pitch, p + (1079 - y) * 7680, 7680);
  snprintf(arq, sizeof arq, "%s-%s.bmp", saida, n); SDL_SaveBMP(s, arq); SDL_FreeSurface(s); free(p);
}
static void tecla(SDL_Keycode k) {
  SDL_Event e = { 0 };
  e.type = SDL_KEYDOWN; e.key.keysym.sym = k; companionui_evento(&e); quadro();
  e.type = SDL_KEYUP; companionui_evento(&e); quadro();
}
int main(int argc, char **argv) {
  CatItem base = { 0 };
  saida = argc > 1 ? argv[1] : NULL;
  assert(!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER)); IMG_Init(IMG_INIT_PNG | IMG_INIT_JPG);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2); SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 1);
  janela = SDL_CreateWindow("folha", 0, 0, 1920, 1080, SDL_WINDOW_OPENGL | SDL_WINDOW_HIDDEN); assert(janela && SDL_GL_CreateContext(janela));
  glViewport(0, 0, 1920, 1080); gfx_tamanho_alvo(1920, 1080);
  assert(gfx_iniciar() && txt_iniciar("deploy/app", 1)); tex_iniciar(96); gfx_icones_dir("deploy/app/art");
  dados_iniciar(getenv("NUVIO_DADOS")); ajustes_iniciar();
  if (getenv("NUVIO_SHOT_SOLIDO")) ajustes_definir_vidro(0);
  snprintf(base.imdb, sizeof base.imdb, "tt1"); snprintf(base.titulo, sizeof base.titulo, "Base"); snprintf(base.tipo, sizeof base.tipo, "movie");
  cat_definir(&base, 1); busca_iniciar(); espera(400);

  companionui_abrir_digitar(i18n("Buscar"));
  espera(120); foto("entrando"); espera(1600);
  assert(companionui_aberta() && pedidos == 1 && U.parInfo.estado == COMP_PAR_PRONTO && !U.parCol);
  foto("pronto");
  tecla(SDLK_RETURN); assert(pedidos == 2 && companionui_aberta());   // outro codigo, no lugar
  tecla(SDLK_RIGHT); assert(U.parCol == 1); espera(400); foto("voltar");
  tecla(SDLK_RIGHT); assert(U.parCol == 1);
  // Expirar ou falhar nao tira o foco de Voltar (#1831).
  servidor.estado = COMP_PAR_EXPIRADO; espera(300); assert(U.parCol == 1); foto("venceu");
  servidor.estado = COMP_PAR_ERRO; espera(200); assert(U.parCol == 1); foto("erro");
  tecla(SDLK_LEFT); assert(U.parCol == 0);
  tecla(SDLK_RETURN); espera(100); assert(pedidos == 3 && U.parInfo.estado == COMP_PAR_PRONTO);
  // um celular pede para entrar: a tecla que ia para o QR nao autoriza ninguem
  strcpy(servidor.celId, "x"); strcpy(servidor.celNome, "Pixel 8"); servidor.estado = COMP_PAR_PENDENTE; espera(500);
  assert(resposta == -1 && U.parCol == 0); foto("permitir");
  tecla(SDLK_RIGHT); assert(U.parCol == 1);
  tecla(SDLK_RETURN); assert(resposta == 1); espera(200);
  assert(!companionui_aberta() && companionui_digitar_conectou() && !companionui_digitar_conectou());
  // Voltar fecha e cancela o codigo
  companionui_abrir_digitar("Spotlight"); espera(300); cancelados = 0;
  tecla(SDLK_RIGHT); tecla(SDLK_RETURN); espera(700); assert(!companionui_aberta() && cancelados == 1);
  // a pagina Celulares continua sendo a pagina: sem a folha
  companionui_abrir_parear(); quadro(); assert(!U.digitar && !U.parRow); companionui_fechar_imediato();
  puts("PASS digitar_celular"); return 0;
}
