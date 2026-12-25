// O CELULAR PAREADO NO LUGAR DO TECLADO (digitarcel.h), na Busca e, com -DSPOT, no
// Spotlight: a pergunta da primeira vez, "Sempre", "Teclado da TV" e sem celular. O
// companion e de mentira. Com um argumento, grava as capturas <arg>-*.bmp.
#include "companion.h"
#include "companionui.h"
#include "ajustes.h"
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
static int pares, ligados, chamadas;
static int t_disp(CompDispositivo *d, int max) {
  (void)max;
  if (!pares) return 0;
  memset(d, 0, sizeof *d); strcpy(d->nome, "Pixel 8"); strcpy(d->celId, "p"); d->online = ligados > 0;
  return 1;
}
static int t_chamar(const char *id, const char *m) { (void)id; assert(!strcmp(m, COMP_MOTIVO_BUSCA)); chamadas++; return 1; }
#define companion_dispositivos t_disp
#define companion_conectado_n() ligados
#define companion_disponivel() 1
#define companion_chamar_celular t_chamar
#ifdef SPOT
#include "../src/spotlight.c"
#define PAINEL dcSp
#define ATUALIZAR(dt, t) spot_atualizar(dt, t)
#define DESENHAR(t) spot_desenhar(t, 0)
#define EVENTO spot_evento
#define ABRIR() (spot_fechar(), spot_abrir(0))
#define NOVO spot_celular_novo
#define NOME "spot"
#else
#include "../src/busca.c"
#define PAINEL dcBu
#define ATUALIZAR(dt, t) busca_atualizar(dt, t)
#define DESENHAR(t) busca_desenhar(t)
#define EVENTO busca_evento
#define ABRIR() busca_iniciar()
#define NOVO busca_celular_novo
#define NOME "busca"
#endif

static SDL_Window *janela;
static const char *saida;
static int comIlha;
static void quadro(void) {
  SDL_PumpEvents(); txt_novo_quadro(); tex_novo_quadro(); tex_bombear(12); gfx_novo_quadro(); anim_dt_quadro = 1 / 60.f;
  ATUALIZAR(1 / 60.f, SDL_GetTicks());
  glClearColor(.12f, .10f, .16f, 1); glClear(GL_COLOR_BUFFER_BIT);
  DESENHAR(SDL_GetTicks());
  if (comIlha) { ilha_relogio_visivel(1); ilha_desenhar(SDL_GetTicks()); }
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
  snprintf(arq, sizeof arq, "%s-" NOME "-%s.bmp", saida, n); SDL_SaveBMP(s, arq); SDL_FreeSurface(s); free(p);
}
static void tecla(SDL_Keycode k) {
  SDL_Event e = { 0 };
  e.type = SDL_KEYDOWN; e.key.keysym.sym = k; EVENTO(&e); quadro();
  e.type = SDL_KEYUP; EVENTO(&e); quadro();
}
static void grade(void) {   // ate a ilha do teclado estar na tela, com o foco nela
#ifdef SPOT
  espera(300); tecla(SDLK_RETURN);
#endif
  espera(700);
}
int main(int argc, char **argv) {
  saida = argc > 1 ? argv[1] : NULL;
  assert(!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER)); IMG_Init(IMG_INIT_PNG | IMG_INIT_JPG);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2); SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 1);
  janela = SDL_CreateWindow("celular", 0, 0, 1920, 1080, SDL_WINDOW_OPENGL); assert(janela && SDL_GL_CreateContext(janela));
  glViewport(0, 0, 1920, 1080); gfx_tamanho_alvo(1920, 1080);
  assert(gfx_iniciar() && txt_iniciar("deploy/app", 1)); tex_iniciar(96); gfx_icones_dir("deploy/app/art");
  dados_iniciar(getenv("NUVIO_DADOS")); ajustes_iniciar();
  if (getenv("NUVIO_SHOT_SOLIDO")) ajustes_definir_vidro(0);
  cat_carregar("deploy/app/art");
  { CatFileira fl[1]; memset(fl, 0, sizeof fl); snprintf(fl[0].titulo, sizeof fl[0].titulo, "Populares");
    snprintf(fl[0].tipo, sizeof fl[0].tipo, "movie"); fl[0].n = cat_n() < 12 ? cat_n() : 12; cat_republicar_fileiras(fl, 1); }
  buscasrec_registrar("matrix"); buscasrec_registrar("fallout");
  assert(ajustes_busca_celular() == 0);

  // sem celular: o teclado de sempre
  ABRIR(); grade(); assert(!PAINEL.modo && !chamadas);
  // pareou agora: a pergunta entra no lugar das teclas
  pares = 1; NOVO(); espera(800); assert(PAINEL.modo == DC_PERGUNTA && !chamadas); foto("pergunta");
  // "Teclado da TV": as teclas voltam e a TV nao pergunta de novo
  tecla(SDLK_DOWN); assert(PAINEL.foco == 1); tecla(SDLK_DOWN); assert(PAINEL.foco == 1);
  tecla(SDLK_RETURN); espera(400); assert(!PAINEL.modo && ajustes_busca_celular() == 2);
  ABRIR(); grade(); assert(!PAINEL.modo && !chamadas);
  // de volta a perguntar (Ajustes); "Sim, sempre" chama o celular
  ajustes_definir_busca_celular(0); ABRIR(); grade(); assert(PAINEL.modo == DC_PERGUNTA);
  tecla(SDLK_RETURN); espera(700); assert(PAINEL.modo == DC_CELULAR && ajustes_busca_celular() == 1 && chamadas == 1);
  assert(ilha_tem(DIGITARCEL_AVISO)); foto("sempre");
  // sem teclado nem cartao: na Busca o campo sobe e os resultados usam a largura toda
#ifdef SPOT
  assert(!kbAberto && painel == P_CAMPO);
  { int apagou = 0;   // o painel encolhendo nao apaga as recentes
    dc_teclado(&dcSp); okCampo(); espera(900); kbAberto = 0; painel = P_CAMPO; espera(250);
    for (int q = 0; q < 60; q++) {
      float vis = corpoH - SP_CPAD_T - SP_CPAD_B, v2 = fmaxf(vis, fminf(listaVisivel(), vis + SP_R(24)));
      quadro();
      for (int i = 0; i < nLin; i++) if (kbAnim < .01f && lin[i].tipo == L_RECENTE && tvBorda(lin[i].y - scrollY, lin[i].h, 0, v2) < .5f) apagou = 1;
    }
    assert(!apagou); }
#else
  assert(celLivre && campoFoco == 1 && buCampoTopo() && BU_RES_X < 200.0f && buTopoEsq() < 40.0f);
#endif
  // abrir de novo so avisa na ilha, uma vez por abertura
  ABRIR(); espera(500); assert(PAINEL.modo == DC_CELULAR && chamadas == 2); espera(700); assert(chamadas == 2);
#ifndef SPOT
  { // a ilha do relogio nunca encosta no campo: nem com o aviso, nem aberta
    float x, y, w, h; GfxRect c;
    comIlha = 1; pares = ligados = 1; ABRIR();
    for (int i = 0; i < 90; i++) { quadro(); c = buCampoRect(); if (ilha_rect(&x, &y, &w, &h)) assert(c.x + c.w <= x - 12.0f); }
    espera(600); foto("aviso"); assert(ajustes_relogio_ligado() && ilha_rect(&x, &y, &w, &h) && ilha_tem(DIGITARCEL_AVISO));
    assert(ilha_aviso_abrir()); espera(1500); foto("aberta"); c = buCampoRect();
    ilha_rect(&x, &y, &w, &h); printf("ilha %.1f %.1f %.1f %.1f campo %.1f %.1f\n", x, y, w, h, c.x, c.w); fflush(stdout);
    assert(fabsf(w - 640.0f) < 2.0f && x + w > 1800.0f && y < 60.0f && c.w >= 420.0f && c.w < 700.0f && c.x + c.w <= x - 12.0f);
    ilha_modal_fechar(0); espera(1200); assert(buCampoRect().w > 700.0f); comIlha = 0; chamadas = 2; }
#endif
  tecla(SDLK_DOWN); espera(500); foto("resultados"); tecla(SDLK_ESCAPE); espera(200);
  // OK no campo: o teclado da TV so desta vez
  tecla(SDLK_RETURN); espera(900); assert(!PAINEL.modo && ajustes_busca_celular() == 1); foto("teclado");
#ifdef SPOT
  assert(kbAberto);
#else
  assert(!celLivre && !buCampoTopo() && !campoFoco);
#endif
  // a escolha sobrevive a reabrir o app; sem o celular pareado, o teclado
  ajustes_iniciar(); assert(ajustes_busca_celular() == 1);
  pares = ligados = 0; ABRIR(); espera(700); ABRIR(); grade(); assert(!PAINEL.modo);
  puts("PASS busca_celular " NOME); return 0;
}
