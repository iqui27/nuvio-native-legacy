// OS ESTADOS DA BUSCA NA TV (pranchas "Estudo · Busca"): buscando, nada encontrado,
// avisos do microfone e o foco do teclado parado enquanto as respostas chegam. A rede e
// de mentira. Com um argumento, grava as capturas <arg>-*.bmp.
#include "descoberta.h"
#include "catalogo.h"
#include "dados.h"
#include "gfx.h"
#include "text.h"
#include "tex_cache.h"
#include <SDL2/SDL.h>
#include <SDL2/SDL_image.h>
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define NALVOS 3
static int respondeu[NALVOS], fios, porAlvo = 6;
static char termo[96];
static void t_buscar(const char *t) {
  if (!strcmp(t, termo)) return;
  snprintf(termo, sizeof termo, "%s", t); memset(respondeu, 0, sizeof respondeu); fios = NALVOS;
}
static int t_buscando(void) { return fios > 0; }
static int t_n_alvos(void) { return NALVOS; }
static int t_alvo_n(int a, const char *t) { return a >= 0 && a < NALVOS && respondeu[a] && !strcmp(t, termo) ? porAlvo : 0; }
static int t_n(const char *t) { int s = 0; for (int a = 0; a < NALVOS; a++) s += t_alvo_n(a, t); return s; }
static int t_chegou(const char *t) { if (strcmp(t, termo)) return 0; for (int a = 0; a < NALVOS; a++) if (respondeu[a]) return 1; return 0; }
static int t_item(int a, int i, CatItem *d) {
  memset(d, 0, sizeof *d);
  snprintf(d->imdb, sizeof d->imdb, "tt9%d%d%s", a, i, termo); snprintf(d->titulo, sizeof d->titulo, "%s %d%d", termo, a, i);
  snprintf(d->tipo, sizeof d->tipo, "movie"); return 1;
}
#define desc_buscar t_buscar
#define desc_buscando t_buscando
#define desc_busca_n_alvos t_n_alvos
#define desc_busca_alvo_n t_alvo_n
#define desc_busca_n t_n
#define desc_busca_chegou t_chegou
#define desc_busca_alvo_item t_item
#define desc_busca_alvo_titulo(a) ((a) == 0 ? "Filmes" : (a) == 1 ? "Séries" : "Documentários")
#define desc_busca_alvo_addon(a) "Addon"
#define desc_busca_alvo_nuvio(a) 0
#define desc_busca_n_fontes() 1
#define desc_busca_base_oculta(b) 0
#include "../src/busca.c"

static SDL_Window *janela;
static const char *saida;
static int olho, saltos, mn, mx, ant;   // o pixel da tecla em foco
static void quadro(void) {
  SDL_PumpEvents(); txt_novo_quadro(); tex_novo_quadro(); tex_bombear(12); gfx_novo_quadro();
  anim_dt_quadro = 1 / 60.f;
  busca_atualizar(1 / 60.f, SDL_GetTicks());
  glClearColor(.05f, .05f, .05f, 1); glClear(GL_COLOR_BUFFER_BIT);
  busca_desenhar(SDL_GetTicks());
  if (olho) {
    GfxRect r = retanguloTecla(focoKb.fileira, focoKb.coluna);
    unsigned char p[4]; int v;
    glReadPixels((int)(r.x + 12), 1080 - (int)(r.y + r.h * .5f), 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, p);
    v = p[0] + p[1] + p[2];
    if (ant >= 0 && abs(v - ant) > 4) saltos++;
    if (ant < 0) mn = mx = v;
    if (v < mn) mn = v;
    if (v > mx) mx = v;
    ant = v;
    assert(animTecla[focoKb.fileira][focoKb.coluna] > .97f);
  }
  SDL_GL_SwapWindow(janela);
}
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
  e.type = SDL_KEYDOWN; e.key.keysym.sym = k; busca_evento(&e); quadro();
  e.type = SDL_KEYUP; busca_evento(&e); quadro();
}
static void digitar(const char *s) { for (; *s; s++) tecla((SDL_Keycode)*s); }
static void responder(int a) { respondeu[a] = 1; fios--; }

int main(int argc, char **argv) {
  saida = argc > 1 ? argv[1] : NULL;
  assert(!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER)); IMG_Init(IMG_INIT_PNG | IMG_INIT_JPG);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2); SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 1);
  janela = SDL_CreateWindow("estados", 0, 0, 1920, 1080, SDL_WINDOW_OPENGL); assert(janela && SDL_GL_CreateContext(janela));
  glViewport(0, 0, 1920, 1080); gfx_tamanho_alvo(1920, 1080);
  assert(gfx_iniciar() && txt_iniciar("deploy/app", 1)); tex_iniciar(96); gfx_icones_dir("deploy/app/art");
  dados_iniciar(getenv("NUVIO_DADOS")); ajustes_iniciar();
  if (getenv("NUVIO_SHOT_SOLIDO")) ajustes_definir_vidro(0);
  cat_carregar("deploy/app/art");
  { CatFileira fl[1]; memset(fl, 0, sizeof fl); snprintf(fl[0].titulo, sizeof fl[0].titulo, "Populares");
    snprintf(fl[0].tipo, sizeof fl[0].tipo, "movie"); fl[0].n = cat_n() < 8 ? cat_n() : 8; cat_republicar_fileiras(fl, 1); }
  buscasrec_registrar("matrix"); buscasrec_registrar("silo");
  busca_iniciar(); espera(500);

  // 1) buscando: esqueleto, e o foco do teclado nao se mexe em nenhuma resposta
  digitar("zqx"); espera(500);
  assert(buscandoTela && !nada && nFil == 0 && fios == NALVOS); foto("buscando");
  olho = 1; ant = -1; espera(200);
  for (int a = 0; a < NALVOS; a++) { responder(a); espera(420); }
  olho = 0;
  printf("foco do teclado durante 3 respostas: %d saltos, soma rgb %d a %d\n", saltos, mn, mx);
  assert(!saltos && mx - mn <= 6);
  assert(temResultados() && !buscandoTela && !nada && avDesce.x < 1.f); foto("resultados");

  // 2) nada encontrado: aviso, recentes e Populares; DIREITA chega neles
  tecla(SDLK_w); porAlvo = 0; espera(500); for (int a = 0; a < NALVOS; a++) responder(a);
  espera(900);
  assert(nada && !buscandoTela && !temResultados() && nFil > 0 && recentesVisiveis());
  assert(strstr(buAv.t1, "zqxw") && buAv.a.x > .95f && avDesce.x > 100.f); foto("nada");
  while (painel == 0) tecla(SDLK_RIGHT);
  assert(painel == 2); espera(300); foto("nada-recente");
  tecla(SDLK_DOWN); assert(painel == 1); espera(400); foto("nada-popular");
  tecla(SDLK_ESCAPE); assert(painel == 0);
  // uma resposta atrasada ainda entra no lugar do aviso
  porAlvo = 6; espera(600); assert(!nada && temResultados()); espera(500); assert(avDesce.x < 1.f && buAv.a.x < .05f);
  // o termo apagado volta ao comeco, sem o aviso
  while (nConsulta) tecla(SDLK_BACKSPACE);
  espera(500); assert(sugestao && !nada && !buAv.t1[0]);

  // 3) o microfone fala fora do campo
  st_teste_ligar(1); campoFoco = 2;
  tecla(SDLK_RETURN); st_teste_evento("Spermissao"); espera(700);
  assert(buAv.t1[0] && !buAv.t2[0] && avDesce.x > 60.f); foto("mic-permissao");
  st_teste_evento("Souvindo"); espera(600); assert(!buAv.t1[0]); foto("mic-ouvindo");
  st_teste_evento("Enada"); espera(800);
  assert(buAv.t1[0] && buAv.t2[0] && campoFoco == 2); foto("mic-nao-entendi");
  campoFoco = 2; tecla(SDLK_RETURN); st_teste_evento("Enegada"); espera(800); assert(buAv.t1[0]); foto("mic-negado");
  digitar("zq"); espera(500); assert(!strstr(buAv.t1, "microfone")); st_teste_ligar(0);
  // sem o teclado do sistema: Voltar no botao do campo devolve as letras, e so depois fecha
  st_fechar(ST_BUSCA); campoFoco = 3; quadro();
  assert(buVoltaAoTeclado()); tecla(SDLK_ESCAPE); assert(!campoFoco && painel == 0 && !sair);
  puts("PASS busca_estados"); return 0;
}
