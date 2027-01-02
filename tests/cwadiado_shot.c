// "ADIAR POR 7 DIAS" na Home de TV, em PNG: menu com a linha em foco, pilula,
// folha, "Desfeito" e o reinicio. Home, menu e ilha sao os de producao; sem rede.
//   bash tests/cwadiado_shot.sh <pasta>
#include "ajustes.h"
#include "addons.h"
#include "catalogo.h"
#include "corviva.h"
#include "ctxmenu.h"
#include "dados.h"
#include "gfx.h"
#include "home.h"
#include "ilha.h"
#include "ilhaacao.h"
#include "ilhasinais.h"
#include "layout.h"
#include "progresso.h"
#include "tex_cache.h"
#include "text.h"
#include <SDL2/SDL.h>
#include <SDL2/SDL_image.h>
#include "gl_compat.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// Relogio dos quadros: o render em software e lento e os prazos da ilha venciam.
static Uint32 tique = 1000;
Uint32 __wrap_SDL_GetTicks(void) { return tique; }

static SDL_Window *janela;
static const char *saida;

static void gravar(const char *nome) {
  unsigned char *pix = malloc(1920 * 1080 * 4);
  SDL_Surface *s = SDL_CreateRGBSurfaceWithFormat(0, 1920, 1080, 32, SDL_PIXELFORMAT_RGBA32);
  char png[800];
  int y;
  assert(pix && s);
  glReadPixels(0, 0, 1920, 1080, GL_RGBA, GL_UNSIGNED_BYTE, pix);
  for (y = 0; y < 1080; y++)
    memcpy((char *)s->pixels + y * s->pitch, pix + (1079 - y) * 1920 * 4, 1920 * 4);
  snprintf(png, sizeof png, "%s/%s.png", saida, nome);
  assert(IMG_SavePNG(s, png) == 0);
  SDL_FreeSurface(s);
  free(pix);
  printf("captura: %s\n", png);
}

static void quadros(int n, const char *nome) {
  int i;
  for (i = 0; i < n; i++) {
    Uint32 agora = tique += 16;
    SDL_Event e;
    while (SDL_PollEvent(&e)) {}
    tex_bombear(8);
    home_atualizar(1.0f / 60.0f, agora);
    corviva_quadro(1.0f / 60.0f, ajustes_cor_viva(), ajustes_cor_logo(), ajustes_animacoes_reduzidas());
    txt_novo_quadro();
    tex_novo_quadro();
    gfx_novo_quadro();
    gfx_ambiente_preparar();
    glClearColor(NV_COR_FUNDO_R, NV_COR_FUNDO_G, NV_COR_FUNDO_B, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);
    gfx_ambiente(1.0f);
    home_desenhar(agora);
    ctx_atualizar(1.0f / 60.0f, agora);
    ctx_desenhar(agora);
    ilhasinais_passo(agora);
    ilha_relogio_visivel(!ctx_aberto());
    ilha_posicionar(1);
    ilha_desenhar(agora);
    if (nome && i == n - 1) gravar(nome);
    SDL_GL_SwapWindow(janela);
    SDL_Delay(4);
  }
}

static SDL_Event ev(Uint32 tipo, SDL_Keycode k) {
  SDL_Event e;
  memset(&e, 0, sizeof e);
  e.type = tipo; e.key.keysym.sym = k;
  return e;
}
static void naHome(SDL_Keycode k) {
  SDL_Event e = ev(SDL_KEYDOWN, k);
  home_evento(&e);
  e = ev(SDL_KEYUP, k); home_evento(&e);
  quadros(30, NULL);
}
static void noMenu(SDL_Keycode k) {
  SDL_Event e = ev(SDL_KEYDOWN, k);
  ctx_evento(&e);
  e = ev(SDL_KEYUP, k); ctx_evento(&e);
  quadros(30, NULL);
}
static void segurar(void) {
  SDL_Event e = ev(SDL_KEYDOWN, SDLK_RETURN);
  home_evento(&e);
  quadros(1, NULL); tique += NV_HOLD_MS + 150; quadros(2, NULL);
  e = ev(SDL_KEYUP, SDLK_RETURN); ctx_evento(&e); home_evento(&e);
  quadros(60, NULL);
}
static void abrirFolha(void) {
  ilha_relogio_focar(1);
  ilha_ok_armar();
  assert(ilha_ok_soltar() == ILHA_OK_CONSUMIDO);
  ilha_relogio_focar(0);
  quadros(90, NULL);
  assert(ilha_modal_aberto());
}
static void naFolha(SDL_Keycode k) {
  SDL_Event e = ev(SDL_KEYDOWN, k);
  ilha_evento(&e);
  e = ev(SDL_KEYUP, k); ilha_evento(&e);
  quadros(40, NULL);
}

static long long relogio(void) { return 1798812540000LL; }   // sexta, 1/1/2027
static const char *NOMES[] = { "Fallout", "From", "Widow's Bay", "3 Body Problem", "Extrapolations", "Duna" };
static CatItem itens[20];
static CatFileira fils[2];

// O lugar na fileira da tela: o adiado fica no catalogo, fora dela.
static int naFileira(const char *imdb) {
  int i, r, k = 0;
  for (r = 0; r < cat_n_fileiras(); r++) {
    const CatFileira *f = cat_fileira(r);
    if (strcmp(f->chave, "continue_watching")) continue;
    for (i = 0; i < f->n; i++) {
      const CatItem *c = cat_item(f->ini + i);
      if (prog_adiado_vence(c->imdb, c->tipo, c->retomadoMs)) continue;
      if (!strncmp(c->imdb, imdb, strlen(imdb))) return k;
      k++;
    }
  }
  return -1;
}

// n = 1: a fileira tem so um filme.
static void semear(int n) {
  int i, k, total = 0;
  memset(itens, 0, sizeof itens);
  memset(fils, 0, sizeof fils);
  for (k = 0; k < 2; k++) {
    CatFileira *f = &fils[k];
    snprintf(f->chave, sizeof f->chave, "%s", k ? "pop_movie" : "continue_watching");
    snprintf(f->titulo, sizeof f->titulo, "%s", k ? "Em alta - Filme" : "Continuar assistindo");
    snprintf(f->tipo, sizeof f->tipo, "%s", k ? "movie" : "series");
    if (k) { snprintf(f->base, sizeof f->base, "https://addon.invalid/x");
             snprintf(f->catId, sizeof f->catId, "pop_movie"); }
    f->ini = total; f->n = k ? 8 : n;
    for (i = 0; i < f->n; i++) {
      CatItem *c = &itens[total + i];
      int a = (total + i + 3) % 30;
      int filme = k || i == 5 || n == 1;
      snprintf(c->imdb, sizeof c->imdb, "tt90%05d", total + i);
      snprintf(c->tipo, sizeof c->tipo, "%s", filme ? "movie" : "series");
      snprintf(c->titulo, sizeof c->titulo, "%s", NOMES[i % 6]);
      snprintf(c->genero, sizeof c->genero, "%s", "Ação · Aventura");
      snprintf(c->meta, sizeof c->meta, "2024");
      snprintf(c->sinopse, sizeof c->sinopse, "%s", "Numa Los Angeles devastada, quem sobreviveu vive em abrigos.");
      snprintf(c->backdrop, sizeof c->backdrop, "deploy/app/art/%02d.jpg", a);
      snprintf(c->backdropCatalogo, sizeof c->backdropCatalogo, "%s", c->backdrop);
      snprintf(c->poster, sizeof c->poster, "deploy/app/art/poster/%02d.jpg", a);
      if (!k) {
        c->progresso = 62; c->restanteMin = 21 + i * 4;
        if (!filme) { c->temporada = 1; c->episodio = 3 + i; }
        c->retomadoMs = relogio() - 60000LL * (i + 1);
      }
    }
    total += f->n;
  }
  cat_definir_tudo(itens, total, fils, 2);
}

// Menu aberto no cartao em foco: desce ate "Adiar por 7 dias" (2a linha).
static void adiarPeloMenu(const char *captura) {
  segurar();
  assert(ctx_aberto());
  noMenu(SDLK_DOWN);
  if (captura) { quadros(30, NULL); quadros(1, captura); }
  noMenu(SDLK_RETURN);
  assert(!ctx_aberto());
}

int main(int argc, char **argv) {
  char cam[700], imdb[32];
  const char *dir;
  SDL_GLContext gl;
  FILE *a;
  saida = argc > 1 ? argv[1] : ".";
  setvbuf(stdout, NULL, _IOLBF, 0);
  prog_definir_relogio(relogio);
  dados_iniciar("deploy/app/art");
  dir = dados_dir();
  assert(dir && strstr(dir, "nuvio-cwadiado"));
  snprintf(cam, sizeof cam, "%s/ajustes.txt", dir);
  a = fopen(cam, "w"); assert(a);
  fprintf(a, "idioma 0\ntrailerHero 0\nhomeLayoutLocal 0\nmodernLandscapePostersEnabled 1\n");
  fclose(a);
  ajustes_dir(dir);
  assert(SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER) == 0);
  IMG_Init(IMG_INIT_PNG | IMG_INIT_JPG);
#ifndef NV_LINUX_DESKTOP
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 1);
#else
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_ES);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 0);
#endif
  janela = SDL_CreateWindow("Nuvio: adiar", 0, 0, 1920, 1080, SDL_WINDOW_OPENGL | SDL_WINDOW_HIDDEN);
  assert(janela);
  gl = SDL_GL_CreateContext(janela);
  assert(gl);
  SDL_GL_SetSwapInterval(0);
  glViewport(0, 0, 1920, 1080);
  gfx_tamanho_alvo(1920, 1080);
  assert(gfx_iniciar());
  assert(gfx_snap_iniciar(1920, 1080));
  assert(txt_iniciar("deploy/app", 1));
  tex_iniciar(192);
  gfx_borrao_iniciar(480, 270);
  snprintf(cam, sizeof cam, "%s/cache", dir);
  tex_cache_dir(cam);
  gfx_icones_dir("deploy/app/art");
  { AddonRemoto addon = { "Shot", "https://addon.invalid/x/manifest.json", 1 };
    assert(addons_definir_lista(&addon, 1)); }
  assert(home_iniciar("deploy/app/art"));
  semear(6);
  quadros(90, NULL);
  naHome(SDLK_DOWN);
  quadros(90, NULL);

  adiarPeloMenu("1-menu");
  assert(naFileira("tt9000000") < 0 && naFileira("tt9000001") == 0);
  assert(home_fileira_n("continue_watching") == 5);
  quadros(90, NULL); quadros(1, "2-aviso");
  abrirFolha();
  quadros(1, "3-folha");
  naFolha(SDLK_RETURN);   // Desfazer
  assert(naFileira("tt9000000") == 0);
  quadros(60, NULL); quadros(1, "4-desfeito");

  // O vizinho do meio: sai, o foco vai ao lado, e o reinicio (catalogo do
  // cache) nao o traz.
  quadros(400, NULL);
  naHome(SDLK_RIGHT);
  adiarPeloMenu(NULL);
  assert(naFileira("tt9000001") < 0 || naFileira("tt9000000") < 0);
  quadros(30, NULL); quadros(1, "5-meio");
  { int sumiu = naFileira("tt9000001") < 0 ? 1 : 0;
    snprintf(imdb, sizeof imdb, "tt90%05d", sumiu);
    prog_invalidar();
    semear(6);
    assert(naFileira(imdb) < 0); }

  // Filme, e o unico da fileira: ela some.
  prog_esquecer_tudo();
  semear(1);
  quadros(90, NULL);
  adiarPeloMenu("6-unico-menu");
  assert(naFileira("tt9000000") < 0 && home_fileira_n("continue_watching") < 0);
  quadros(90, NULL); quadros(1, "7-unico-aviso");
  abrirFolha();
  quadros(1, "8-unico-folha");
  naFolha(SDLK_RETURN);
  assert(naFileira("tt9000000") == 0);
  quadros(60, NULL); quadros(1, "9-unico-desfeito");

  puts("cwadiado_shot: PASSOU");
  SDL_GL_DeleteContext(gl); SDL_DestroyWindow(janela); SDL_Quit();
  return 0;
}
