#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <SDL2/SDL.h>
#include "../src/detmais.c"

static void key(SDL_Keycode k, SDL_EventType t) {
  SDL_Event e; memset(&e, 0, sizeof e);
  e.type = t; e.key.keysym.sym = k; detmais_evento(&e);
}
int main(void) {
  int disp[DMAIS_N], i;
  assert(SDL_Init(SDL_INIT_TIMER) == 0);
  for (i = 0; i < DMAIS_N; i++) disp[i] = 0;
  disp[DMAIS_FONTES] = disp[DMAIS_LISTA] = disp[DMAIS_INICIO] = disp[DMAIS_REWATCH] = 1;
  disp[DMAIS_VISTO] = disp[DMAIS_SINOPSE] = disp[DMAIS_EXPLORAR] = disp[DMAIS_ARTE] = 1;
  disp[DMAIS_COMPARAR] = disp[DMAIS_MAIS_ASSIM] = disp[DMAIS_NAO_PARA_MIM] = 1;
  disp[DMAIS_LEMBRAR] = disp[DMAIS_TRAVAR] = 1;  // 13 linhas da revisao
  detmais_abrir(disp);
  detmais_shot_mola(1.0f);
  for (i = 0; i < 100; i++) detmais_avancar(1.0f / 60.0f);
  assert(detmais_pronto());

  gfx_escala_txt_definir(1.3f);
  float ant = gfx_escala_txt_entrar();
  int vis = linhasVisiveis();
  GfxRect anc = { 650, 700, 64, 64 };
  GfxRect caixa = detmais_caixa(anc);
  printf("n=%d vis=%d h=%.1f tela=%.1f y=%.1f bottom=%.1f\n", n, vis, caixa.h, NV_TELA_H, caixa.y, caixa.y + caixa.h);
  assert(vis < n);
  assert(caixa.y >= DM_BORDA - 0.1f);
  assert(caixa.y + caixa.h <= NV_TELA_H - DM_BORDA + 0.1f);

  for (i = 0; i < n + 2; i++) { key(SDLK_DOWN, SDL_KEYDOWN); key(SDLK_DOWN, SDL_KEYUP); }
  printf("foco=%d rol=%d vis=%d ultimo=%s\n", foco, rol, vis, detmais_rotulo(detmais_acao(foco)));
  assert(foco == n - 1);
  assert(foco >= rol && foco < rol + vis);
  assert(rol + vis <= n);
  key(SDLK_ESCAPE, SDL_KEYDOWN); key(SDLK_ESCAPE, SDL_KEYUP);
  assert(!detmais_aberto());
  gfx_escala_sair(ant);
  puts("detmais_scroll_test: PASS");
  return 0;
}
