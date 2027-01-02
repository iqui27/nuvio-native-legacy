// Prova objetiva do fundo social escondido pela cena estavel do Perfil.
// Inclui a implementacao para comparar, no mesmo binario, o quadro de producao
// com o quadro em que desenharFundo() e emitido manualmente antes dele.
#include "../src/perfil.c"
#include "dados.h"
#include <assert.h>
#include <SDL2/SDL_image.h>

static SDL_Window *win;

typedef struct { double fill, gpu, mist, rects; } Medida;

static void quadro(Uint32 agora, float dt, int comFundo, unsigned char *pix, Medida *m) {
  SDL_PumpEvents();
  txt_novo_quadro(); tex_novo_quadro(); gfx_novo_quadro();
  gfx_aquecer();
  tex_bombear(8);
  if (dt > 0.0f) perfil_atualizar(dt, agora);
  glClearColor(0.05f, 0.05f, 0.05f, 1.0f); glClear(GL_COLOR_BUFFER_BIT);
  if (comFundo) desenharFundo(1.0f);
  perfil_desenhar(agora);
  glFinish();
  if (pix) glReadPixels(0, 0, 1920, 1080, GL_RGBA, GL_UNSIGNED_BYTE, pix);
  if (m) { m->fill = gfx_fill; m->gpu = gfx_fill_gpu; m->mist = gfx_fill_gpu_mist; m->rects = gfx_n_rect; }
  SDL_GL_SwapWindow(win);
}

static void dadosPerfil(PerfilDados *d) {
  memset(d, 0, sizeof *d);
  snprintf(d->nome, sizeof d->nome, "Henrique Rocha");
  snprintf(d->usuario, sizeof d->usuario, "iqui27");
  snprintf(d->periodo, sizeof d->periodo, "DEZEMBRO 2026");
  d->minutos = 2384; d->plays = 41; d->filmes = 18; d->episodios = 23;
  d->diasAtivosMes = 18; d->streakAtual = 3; d->nDias = 31; d->primeiroDiaSemana = 2;
  for (int i = 0; i < 31; i++) d->atividade[i] = (unsigned short)((i * 7) % 5);
  d->nDestaques = 1;
  snprintf(d->destaques[0].id, sizeof d->destaques[0].id, "tt0000100");
  snprintf(d->destaques[0].titulo, sizeof d->destaques[0].titulo, "Filme local 100");
  snprintf(d->destaques[0].detalhe, sizeof d->destaques[0].detalhe, "Filme");
  snprintf(d->destaques[0].poster, sizeof d->destaques[0].poster, "deploy/app/art/poster/00.jpg");
  snprintf(d->destaques[0].backdrop, sizeof d->destaques[0].backdrop, "deploy/app/art/00.jpg");
  d->destaques[0].plays = 9; d->destaques[0].minutos = 480;
}

int main(void) {
  const char *dir = getenv("NUVIO_DADOS");
  char caminho[700];
  FILE *f;
  assert(dir && *dir);
  assert(SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER) == 0);
  IMG_Init(IMG_INIT_PNG | IMG_INIT_JPG);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 1);
  win = SDL_CreateWindow("perfil-fundo-oculto", 0, 0, 1920, 1080, SDL_WINDOW_OPENGL | SDL_WINDOW_HIDDEN);
  assert(win && SDL_GL_CreateContext(win));
  SDL_GL_SetSwapInterval(0);
  glViewport(0, 0, 1920, 1080); gfx_tamanho_alvo(1920, 1080);
  assert(gfx_iniciar()); assert(txt_iniciar("deploy/app", 1));
  gfx_definir_efeitos_minimos(0); gfx_definir_efeitos_leves(0);
  tex_iniciar(64); gfx_icones_dir("deploy/app/art");

  snprintf(caminho, sizeof caminho, "%s/ajustes.txt", dir);
  f = fopen(caminho, "w"); assert(f);
  fputs("idioma 0\nselected_theme 2\nvidroLocal 1\n", f); fclose(f);
  ajustes_dir(dir);
  dados_iniciar("deploy/app/art");
  assert(!strcmp(dados_dir(), dir));

  PerfilDados d; dadosPerfil(&d);
  perfil_iniciar(); perfil_abrir(); perfil_definir_dados(&d);
  Uint32 agora = SDL_GetTicks();
  for (int i = 0; i < 180; i++) quadro(agora + i * 16, 1.0f / 60.0f, 0, NULL, NULL);

  enum { W = 1920, H = 1080 };
  unsigned char *sem = malloc((size_t)W * H * 4), *com = malloc((size_t)W * H * 4);
  Medida a, b;
  assert(sem && com);
  quadro(agora, 0.0f, 0, sem, &a);
  quadro(agora, 0.0f, 1, com, &b);
  double dFill = b.fill - a.fill, dGpu = b.gpu - a.gpu, dMist = b.mist - a.mist;
  int igual = !memcmp(sem, com, (size_t)W * H * 4);
  printf("fundo-oculto: fill %.2f -> %.2f (delta %.2f), gpu delta %.2f, mist delta %.2f, rects delta %.0f, rgba %s\n",
         a.fill, b.fill, dFill, dGpu, dMist, b.rects - a.rects, igual ? "identico" : "DIFERENTE");
  assert(igual);
  assert(dFill >= 1.95 && dFill <= 2.05);
  assert(dGpu >= 0.95 && dGpu <= 1.05);
  assert(dMist >= 0.95 && dMist <= 1.05);
  free(sem); free(com);
  printf("PASS: fundo social oculto tem paridade RGBA byte-identica e custa uma tela de blend\n");
  return 0;
}
