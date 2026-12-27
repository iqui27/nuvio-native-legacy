/* F11 P3: remote control, pointer and cast fallback, no GL context. */
#include <assert.h>
#include "../src/pausao.c"

static int pressionar(SDL_Keycode k, int repetir) {
  SDL_Event e = {0};
  e.type = SDL_KEYDOWN;
  e.key.keysym.sym = k;
  e.key.repeat = repetir;
  return pausao_evento(&e);
}

int main(void) {
  char ini[9];
  iniciaisElenco("  Yul  Vazquez  ", ini); assert(!strcmp(ini, "YV"));
  iniciaisElenco("Érica de Sá", ini); assert(!strcmp(ini, "ÉS"));
  iniciaisElenco("李", ini); assert(!strcmp(ini, "李"));
  iniciaisElenco(" ", ini); assert(!ini[0]);
  visivel = temSense = 1;
  assert(pressionar(SDLK_UP, 0) == PAUSAO_INTERNO && senseFoco);
  assert(pressionar(SDLK_RETURN, 1) == PAUSAO_INTERNO);
  assert(pressionar(SDLK_RETURN, 0) == PAUSAO_SENSE && visivel);
  assert(pressionar(SDLK_DOWN, 0) == PAUSAO_INTERNO && !senseFoco);
  ultimoNCom = 3;
  assert(pressionar(SDLK_UP, 0) == PAUSAO_INTERNO && comFoco);
  assert(pressionar(SDLK_UP, 0) == PAUSAO_INTERNO && senseFoco && !comFoco);
  assert(pressionar(SDLK_DOWN, 0) == PAUSAO_INTERNO && comFoco);
  assert(pressionar(SDLK_DOWN, 0) == PAUSAO_INTERNO && !comFoco);
  ativarSense(0, 0);
  assert(pausao_consumir_acao() == PAUSAO_SENSE && !pausao_consumir_acao());
  pausao_dispensar();
  assert(!senseFoco && !comFoco && !visivel);
  puts("F11 P3: focus, pointer and initials passed");
  return 0;
}
