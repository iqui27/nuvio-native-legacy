// Relógio local desde video_tocar até os pixels na superfície GL do app.
// A janela é oculta. Nenhum valor representa latência do monitor físico.
#include "video.h"
#include <SDL2/SDL.h>
#include <SDL2/SDL_opengl.h>
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void liveturbo_vivo(void) {}  // Sem canais de TV nesta bancada.

int main(int argc, char **argv) {
  assert(argc == 3);
  int porta = atoi(argv[1]), alvo = atoi(argv[2]);
  assert(porta > 0 && porta <= 65535 && (alvo == 0 || alvo == 12));
  char url[80];
  snprintf(url, sizeof url, "http://127.0.0.1:%d/clip.mp4", porta);
  assert(!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER));
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 1);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_COMPATIBILITY);
  SDL_GL_SetAttribute(SDL_GL_ALPHA_SIZE, 8);
  SDL_Window *janela = SDL_CreateWindow("Play local", 0, 0, 640, 360,
                                        SDL_WINDOW_OPENGL | SDL_WINDOW_HIDDEN);
  assert(janela);
  SDL_GLContext ctx = SDL_GL_CreateContext(janela);
  assert(ctx && video_iniciar());
  video_volume(0);
  video_janela(0, 0, 1920, 1080);
  Uint64 inicio = SDL_GetTicks64();
  assert(alvo ? video_tocar_retomada(url, alvo, 0.0) : video_tocar(url));
  assert(!video_mpv_quadro_pronto());
  int viu = 0;
  Uint64 pixels = 0, troca = 0;
  while (!video_falhou() && !video_terminou() && SDL_GetTicks64() - inicio < 12000) {
    SDL_PumpEvents();
    video_bombear();
    glClearColor(0, 0, 0, 0);
    glClear(GL_COLOR_BUFFER_BIT);
    int desenhou = video_desktop_render(640, 360);
    int primeiro = !viu && video_mpv_quadro_pronto();
    if (primeiro) {
      assert(desenhou);
      // As propriedades observadas do arquivo podem vir no próximo ciclo.
      if (video_largura() != 1280 || video_altura() != 720)
        fprintf(stderr, "Primeiro quadro antes das dimensões, %d x %d\n", video_largura(), video_altura());
      unsigned char cor[4] = {0};
      glReadPixels(320, 180, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, cor);
      pixels = SDL_GetTicks64() - inicio;
      // No início o centro é vermelho. Na retomada ele precisa ser azul já
      // no primeiro quadro que o backend divulga, sem aceitar um flash antigo.
      assert(cor[alvo ? 2 : 0] > 150 && cor[1] < 85 && cor[alvo ? 0 : 2] < 85);
      viu = 1;
    }
    SDL_GL_SwapWindow(janela);
    video_desktop_swap();
    if (primeiro) troca = SDL_GetTicks64() - inicio;
    if (viu && video_tocando() && video_pos() >= alvo - 0.1 && video_pos() < alvo + 1.0 &&
        video_largura() && video_altura()) break;
    SDL_Delay(5);
  }
  assert(video_largura() == 1280 && video_altura() == 720);
  assert(viu && video_tocando() && !video_falhou() && !video_terminou());
  assert(video_pos() >= alvo - 0.1 && video_pos() < alvo + 1.0);
  printf("mpv_bancada %llu %llu %llu\n", (unsigned long long)pixels,
         (unsigned long long)troca, (unsigned long long)(SDL_GetTicks64() - inicio));
  video_encerrar();
  SDL_GL_DeleteContext(ctx);
  SDL_DestroyWindow(janela);
  SDL_Quit();
  return 0;
}
