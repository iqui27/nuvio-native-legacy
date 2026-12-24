// Folha de Fontes: descer alem da tela e voltar. Cima anda linha a linha ate a
// primeira e so dali sai da lista; a busca por retangulo saltava para os botoes
// quando a linha de cima estava fora do recorte.
#include "../src/streams.c"
#include <assert.h>
static Uint32 relogio;
static void anda(int quadros) {
  while (quadros-- > 0) {
    relogio += 16;
    stream_folha_atualizar(1.0f / 60.0f, relogio);
    navigationCount = 0;
    stream_folha_desenhar(relogio);
  }
}
static void tecla(SDL_Keycode k, int quadros) {
  SDL_Event e = {0};
  e.type = SDL_KEYDOWN; e.key.keysym.sym = k;
  stream_folha_evento(&e);
  anda(quadros);
}
int main(void) {
  SDL_Window *w;
  static Stream v[32];
  int i, presa;
  assert(!SDL_Init(SDL_INIT_VIDEO));
  w = SDL_CreateWindow("fontes", 0, 0, 1920, 1080, SDL_WINDOW_OPENGL | SDL_WINDOW_HIDDEN);
  assert(w && SDL_GL_CreateContext(w) && gfx_iniciar());
  txt_iniciar("deploy/app/art", 1.0f);
  for (i = 0; i < 32; i++) {
    snprintf(v[i].url, sizeof v[i].url, "file:///fonte-%d.mp4", i);
    snprintf(v[i].rotulo, sizeof v[i].rotulo, "Fonte %d", i);
    snprintf(v[i].provedor, sizeof v[i].provedor, "Teste");
    v[i].altura = 1080;
  }
  relogio = SDL_GetTicks() + 2000;
  for (presa = 0; presa < 2; presa++) {      // tecla a tecla e com a tecla presa
    int q = presa ? 3 : 30, fundo;
    stream_definir_lista(v, 32);
    stream_folha_abrir(); anda(60);
    grupo = 1; foco = 0; anda(60);
    for (i = 0; i < 20; i++) tecla(SDLK_DOWN, q);
    fundo = foco;
    printf("descida %d: grupo %d linha %d\n", presa, grupo, fundo);
    assert(grupo == 1 && fundo == 20);
    for (i = 1; i <= fundo; i++) {
      tecla(SDLK_UP, q);
      if (grupo != 1 || foco != fundo - i) { printf("subida %d: na tecla %d foi para grupo %d linha %d\n", presa, i, grupo, foco); return 1; }
    }
    anda(60);
    tecla(SDLK_UP, q);
    assert(grupo != 1);
  }
  puts("fontes_sobe_desce: ok");
  return 0;
}
