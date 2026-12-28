/* Quadros da Folha, da Pergunta e dos botoes em movimento, a 60 por segundo, no codigo
 * real (Sair do Nuvio e o aviso de versao nova). NV_SHOT_DIR recebe os quadros em BMP; sem ela, so confere. */
#include <SDL2/SDL_image.h>
#include "../src/home.c"
#include "atualizacao.h"
#include "padrao_nuvio.h"
#include "gpunivel.h"
#include "nvtmp.h"
#include <assert.h>
#define W 1920
#define H 1080
#include "f09_render_fundos.h"

/* Fraco: o mesmo arquivo compila numa arvore de antes desta peca. */
void modal21_botao_seta(int dir) __attribute__((weak));

static SDL_Window *win;
static GLuint t0, t1, t2;
static Uint32 agora = 1000;
static const char *saida;

static void salvar(const char *nome, int q) {
  static unsigned char p[W * H * 4], f[W * H * 4];
  char c[1024];
  if (!saida || !(q <= 9 || q == 10 || q == 12 || q == 15 || q == 16 || q == 18 || q == 20)) return;
  glFinish();
  glReadPixels(0, 0, W, H, GL_RGBA, GL_UNSIGNED_BYTE, p);
  for (int y = 0; y < H; y++) memcpy(f + y * W * 4, p + (H - 1 - y) * W * 4, W * 4);
  for (int i = 3; i < W * H * 4; i += 4) f[i] = 255;
  SDL_Surface *s = SDL_CreateRGBSurfaceWithFormatFrom(f, W, H, 32, W * 4, SDL_PIXELFORMAT_RGBA32);
  snprintf(c, sizeof c, "%s/%s_%02d.bmp", saida, nome, q);
  assert(s && SDL_SaveBMP(s, c) == 0);
  SDL_FreeSurface(s);
}

static int apertado, comFolha;
static void quadro(const char *nome, int q) {
  agora += 16; anim_quadro_id++; anim_dt_quadro = 1.0f / 60.0f;
  pn_toque_passo(apertado, anim_dt_quadro, anim_politica_reduzida);
  if (comFolha) atualizacao_atualizar(anim_dt_quadro, agora);
  else modal21_p5_atualizar(&sairP5, anim_dt_quadro);
  SDL_PumpEvents(); ponteiro_quadro(agora); txt_novo_quadro(); tex_novo_quadro(); tex_bombear(12); gfx_novo_quadro();
  glClearColor(0.055f, 0.058f, 0.07f, 1); glClear(GL_COLOR_BUFFER_BIT);
  desenhaFundoRico(t0, t1, t2, 1.0f);
  if (comFolha) atualizacao_desenhar(agora); else home_sair_modal_desenhar(agora);
  if (nome) salvar(nome, q);
  SDL_GL_SwapWindow(win);
}
static void trecho(const char *nome, int n) { for (int i = 1; i <= n; i++) quadro(nome, i); }

int main(void) {
  char dir[1024];
  saida = getenv("NV_SHOT_DIR");
  snprintf(dir, sizeof dir, "%s/modal21-mov-XXXXXX", nvt_dir());
  assert(mkdtemp(dir)); setenv("NUVIO_DADOS", dir, 1); dados_iniciar(dir);
  assert(SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER) == 0);
  IMG_Init(IMG_INIT_PNG | IMG_INIT_JPG);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_ES);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 0);
  win = SDL_CreateWindow("modal21_movimento", 0, 0, W, H, SDL_WINDOW_OPENGL | SDL_WINDOW_SHOWN);
  assert(win && SDL_GL_CreateContext(win));
  SDL_GL_SetSwapInterval(0);
  glViewport(0, 0, W, H); gfx_tamanho_alvo(W, H); layout_tela_definir(W, H);
  assert(gfx_iniciar() && txt_iniciar("deploy/app", 1));
  tex_iniciar(64); gfx_icones_dir("deploy/app/art"); ajustes_recursos("deploy/app/art"); ajustes_iniciar();
  gpun_definir_nivel(0);
  f09_carregar_fundos(&t0, &t1, &t2);
  quadro(NULL, 0);

  home_sair_modal_abrir();
  trecho("pergunta_abre", 30); trecho(NULL, 40);
  sairFoco = 1; if (modal21_botao_seta) modal21_botao_seta(1);
  trecho("botao_foco", 24); trecho(NULL, 40);
  if (modal21_botao_seta) modal21_botao_seta(1);
  trecho("botao_ponta", 20); trecho(NULL, 40);
  apertado = 1; trecho("botao_ok", 8); apertado = 0; trecho("botao_solta", 20); trecho(NULL, 40);
  home_sair_modal_fechar();
  trecho("pergunta_fecha", 20);
  assert(sairP5.estado == M21_FECHADO);

  /* Reabrir no meio da saida: sem salto. */
  home_sair_modal_abrir(); trecho(NULL, 60);
  home_sair_modal_fechar(); trecho(NULL, 5);
  float antes = sairP5.curRect.w;
  home_sair_modal_abrir();
  if (modal21_botao_seta) assert(sairP5.estado == M21_ABRINDO && fabsf(sairP5.curRect.w - antes) < 0.01f);
  trecho(NULL, 60); home_sair_modal_fechar(); trecho(NULL, 40);

  /* A Folha: o aviso de versao nova. A primeira abertura e a do teste, ja parada. */
  comFolha = 1;
  atualizacao_teste_f03(1, 0, "", "2.1.9", "- Item um\n- Item dois\n- Item tres", 0, 1);
  trecho(NULL, 2);
  SDL_Event e; memset(&e, 0, sizeof e); e.type = SDL_KEYDOWN; e.key.state = SDL_PRESSED; e.key.keysym.sym = SDLK_AC_BACK;
  atualizacao_evento(&e); trecho(NULL, 40);
  assert(!atualizacao_cobre_ilha());
  atualizacao_abrir();
  trecho("folha_abre", 30); trecho(NULL, 40);
  atualizacao_evento(&e);
  trecho("folha_fecha", 20);
  assert(!atualizacao_cobre_ilha());
  printf("modal21_movimento: tudo ok\n");
  return 0;
}
