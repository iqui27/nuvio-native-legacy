// O PISO DO PAINEL DA DOCK (spainel_fundo/pisoGuardar): com o painel assentado
// as camadas paradas saem de uma copia da tela. A copia so vale se for a MESMA
// imagem: aqui cada aba, nos dois materiais, e desenhada com o piso e sem ele e
// os pixels sao comparados. Animacoes reduzidas param a seda do Sense, que e
// desenhada por cima do piso e andaria entre os dois quadros. Tambem compara o painel
// sem copia nenhuma mas pintado so em volta do miolo, como nos quadros em que a altura muda.
//
//   bash tests/spainel_piso.sh
#include "ajustes.h"
#include "catalogo.h"
#include "dados.h"
#include "gfx.h"
#include "home.h"
#include "layout.h"
#include "salvos.h"
#include "salvospainel.h"
#include "tex_cache.h"
#include "text.h"
#include <SDL2/SDL.h>
#include <SDL2/SDL_image.h>
#include "gl_compat.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define NFIL   6
#define PORFIL 20
#define NCAT   (NFIL * PORFIL)

static SDL_Window *janela;
static CatItem itens[NCAT];
static CatFileira fils[NFIL];
static void homeFundo(void *ctx) { (void)ctx; home_desenhar(SDL_GetTicks()); }


static void desenhar(void) {
  Uint32 agora = SDL_GetTicks();
  gfx_novo_quadro();
  tex_novo_quadro();
  gfx_sem_recorte();
  glClearColor(0.051f, 0.051f, 0.051f, 1.0f);
  glClear(GL_COLOR_BUFFER_BIT);
  txt_novo_quadro();
  spainel_fundo(1, cat_revisao(), homeFundo, NULL);
  spainel_desenhar(agora);
  glFinish();
}
static void quadro(void) {
  float dt = 1.0f / 60.0f;
  SDL_PumpEvents();
  tex_bombear(3);
  home_painel_aberto(spainel_aberto() ? 2 : 0);
  home_atualizar(dt, SDL_GetTicks());
  spainel_atualizar(dt, SDL_GetTicks());
  desenhar();
  SDL_GL_SwapWindow(janela);
}
static void rodarMs(Uint32 ms) {
  Uint32 ate = SDL_GetTicks() + ms;
  while (SDL_GetTicks() < ate) { quadro(); SDL_Delay(4); }
}
static unsigned char com[1920 * 1080 * 4], sem[1920 * 1080 * 4], vaz[1920 * 1080 * 4];
static int falhas;
// A Home do teste pode ter arte que nunca chega, e ai o fundo e repintado de
// tempos em tempos: vale o primeiro quadro em que nada foi repintado.
static int assentar(int piso) {
  int k, n;
  for (k = 0; k < 60; k++) {
    n = spainel_n_fundos();
    desenhar();
    if (spainel_n_fundos() == n && spainel_no_piso() == piso && (piso || k > 2)) return 1;
  }
  return 0;
}
static void comparar(const char *rotulo) {
  int maior = 0, k, x0 = 1920, y0 = 1080, x1 = 0, y1 = 0, n;
  double fCom, fSem;
  long dif = 0;
  if (!assentar(1)) { printf("FALHA %s: o piso nao entrou\n", rotulo); falhas++; }
  glReadPixels(0, 0, 1920, 1080, GL_RGBA, GL_UNSIGNED_BYTE, com);
  fCom = gfx_fill;
  { int f = spainel_n_fundos();
    n = spainel_n_pisos();
    desenhar();
    if (spainel_n_fundos() == f && spainel_n_pisos() != n) { printf("FALHA %s: o painel parado copiou de novo\n", rotulo); falhas++; } }
  spainel_piso_teste(0);
  assentar(0);
  glReadPixels(0, 0, 1920, 1080, GL_RGBA, GL_UNSIGNED_BYTE, sem);
  fSem = gfx_fill;
  spainel_piso_teste(2);
  assentar(0);
  glReadPixels(0, 0, 1920, 1080, GL_RGBA, GL_UNSIGNED_BYTE, vaz);
  { long dv = 0; int mv = 0;
    for (k = 0; k < 1920 * 1080 * 4; k++) if (k % 4 != 3) {
      int d = abs(vaz[k] - sem[k]);
      if (d) dv++;
      if (d > mv) mv = d;
    }
    printf("%-22s so em volta: canais diferentes=%ld maior=%d\n", rotulo, dv, mv);
    if (mv) { printf("FALHA %s: pintar so em volta do painel mudou a imagem\n", rotulo); falhas++; } }
  spainel_piso_teste(1);
  for (k = 0; k < 1920 * 1080 * 4; k++) if (k % 4 != 3) {
    int d = abs(com[k] - sem[k]), x = k / 4 % 1920, y = 1079 - k / 4 / 1920;
    if (!d) continue;
    dif++;
    if (d > maior) maior = d;
    if (x < x0) x0 = x;
    if (x > x1) x1 = x;
    if (y < y0) y0 = y;
    if (y > y1) y1 = y;
  }
  if (dif) printf("  diferenca em x %d..%d y %d..%d\n", x0, x1, y0, y1);
  printf("%-22s canais diferentes=%ld maior=%d | telas pintadas %.2f -> %.2f\n", rotulo, dif, maior, fSem, fCom);
  if (maior > 0) { printf("FALHA %s: a copia nao e a mesma imagem\n", rotulo); falhas++; }
  if (fCom > fSem - 0.2) { printf("FALHA %s: o piso nao poupou nada\n", rotulo); falhas++; }
  if (getenv("PISO_PPM") && *getenv("PISO_PPM")) {
    char nome[600]; FILE *f; int x, y;
    snprintf(nome, sizeof nome, "%s-%s.ppm", getenv("PISO_PPM"), rotulo);
    if ((f = fopen(nome, "wb"))) {
      fprintf(f, "P6 1920 1080 255\n");
      for (y = 1079; y >= 0; y--) for (x = 0; x < 1920; x++) fwrite(com + (y * 1920 + x) * 4, 1, 3, f);
      fclose(f);
    }
  }
}
static void povoar(void) {
  int f, i;
  memset(itens, 0, sizeof itens);
  memset(fils, 0, sizeof fils);
  for (f = 0; f < NFIL; f++) {
    snprintf(fils[f].chave, sizeof fils[f].chave, f ? "t_movie_%02d" : "continue_watching", f);
    snprintf(fils[f].titulo, sizeof fils[f].titulo, f ? "Fileira %d" : "Continuar assistindo", f);
    snprintf(fils[f].tipo, sizeof fils[f].tipo, "movie");
    fils[f].ini = f * PORFIL;
    fils[f].n = PORFIL;
    for (i = 0; i < PORFIL; i++) {
      int k = f * PORFIL + i, t = k % 40;
      CatItem *c = &itens[k];
      snprintf(c->imdb, sizeof c->imdb, "tt%07d", 1000000 + k);
      snprintf(c->tipo, sizeof c->tipo, "movie");
      snprintf(c->titulo, sizeof c->titulo, "Titulo %d", k);
      snprintf(c->meta, sizeof c->meta, "%d", 1990 + t);
      snprintf(c->genero, sizeof c->genero, "Filme");
      snprintf(c->poster, sizeof c->poster, "deploy/app/art/%02d.jpg", t);
      snprintf(c->backdrop, sizeof c->backdrop, "deploy/app/art/%02d.jpg", (t + 7) % 40);
      if (f == 0) { c->progresso = 30; c->restanteMin = 20; }
    }
  }
  cat_definir_tudo(itens, NCAT, fils, NFIL);
}

int main(void) {
  static const char *const ABA[] = { "salvos", "agenda", "atividade", "sense", "avisos", "amigos" };
  static const int ABAS_ID[] = { 0, 4, 1, 5, 3, 2 };   // SP_ABA_* de salvospainel.c
  const char *dir = getenv("NUVIO_DADOS");
  SDL_GLContext gl;
  int v, k, n;
  if (!dir || !dir[0]) { printf("NUVIO_DADOS ausente; recusando\n"); return 2; }
  dados_iniciar(dir);
  if (strcmp(dados_dir(), dir)) { printf("dados_dir() != NUVIO_DADOS; recusando\n"); return 2; }
  { char caminho[700]; FILE *f;
    snprintf(caminho, sizeof caminho, "%s/ajustes.txt", dir);
    f = fopen(caminho, "w"); assert(f);
    fprintf(f, "idioma 0\nperformanceAutoVersaoLocal 1\nanimacoes 1\n"); fclose(f);
    ajustes_dir(dir); }
  SDL_SetHint("SDL_MAC_BACKGROUND_APP", "1");
  assert(SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER) == 0);
  IMG_Init(IMG_INIT_PNG | IMG_INIT_JPG);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 1);
  janela = SDL_CreateWindow("spainel fundo tempo", 0, 0, 1920, 1080,
                            SDL_WINDOW_OPENGL | SDL_WINDOW_HIDDEN);
  assert(janela);
  gl = SDL_GL_CreateContext(janela);
  assert(gl);
  SDL_GL_SetSwapInterval(0);
  glViewport(0, 0, 1920, 1080);
  gfx_tamanho_alvo(1920, 1080);
  assert(gfx_iniciar());
  gfx_snap_iniciar((int)NV_TELA_W, (int)NV_TELA_H);
  assert(txt_iniciar("deploy/app", 1));
  tex_iniciar(getenv("SLOTS") ? atoi(getenv("SLOTS")) : 64);
  gfx_icones_dir("deploy/app/art");
  assert(home_iniciar("deploy/app/art"));
  salvos_iniciar();
  povoar();

  if (!ajustes_animacoes_reduzidas()) { printf("FALHA: o teste precisa das animacoes reduzidas\n"); return 2; }
  rodarMs(1500);
  for (v = 2; v >= 0; v--) {   // 2 = Vidro sem desfoque, o dos aparelhos fracos
    ajustes_definir_vidro(v != 0);
    gfx_definir_efeitos_leves(v == 2);
    spainel_abrir();
    rodarMs(5500);      // entrada + as tres repinturas da Home
    for (k = 0; k < (int)(sizeof ABAS_ID / sizeof *ABAS_ID); k++) {
      char rot[64];
      spainel_ir_aba(ABAS_ID[k]);
      rodarMs(1500);
      snprintf(rot, sizeof rot, "%s-%s", v == 2 ? "vidroleve" : v ? "vidro" : "solido", ABA[k]);
      comparar(rot);
    }
    // Mudou por tras (catalogo republicado): copia nova, e nunca a velha.
    n = spainel_n_pisos();
    cat_trocar_continuar(itens, PORFIL);
    rodarMs(5500);
    if (spainel_n_pisos() == n) { printf("FALHA: a Home mudou e o piso ficou\n"); falhas++; }
    comparar(v == 2 ? "vidroleve-republicado" : v ? "vidro-republicado" : "solido-republicado");
    spainel_fechar();
    rodarMs(1500);
  }
  printf(falhas ? "piso do painel: %d FALHA(S)\n" : "piso do painel: ok\n", falhas);
  SDL_GL_DeleteContext(gl);
  return falhas ? 1 : 0;
}
