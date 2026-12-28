/* F11 P3: remote control, pointer and cast fallback, no GL context. */
#include <assert.h>
#include "../src/pausao.c"

/* TV sem janela, sem perfil e com a escala padrão. */
int layout_modo_mobile(void) { return 0; }
float gfx_escala_ui(void) { return 1.0f; }
int ajustes_animacoes_reduzidas(void) { return 0; }

static int pressionar(SDL_Keycode k, int repetir) {
  SDL_Event e = {0};
  e.type = SDL_KEYDOWN;
  e.key.keysym.sym = k;
  e.key.repeat = repetir;
  return pausao_evento(&e);
}

int main(void) {
  char ini[9];
  pausao_iniciais("  Yul  Vazquez  ", ini, sizeof ini); assert(!strcmp(ini, "YV"));
  pausao_iniciais("Érica de Sá", ini, sizeof ini); assert(!strcmp(ini, "ÉS"));
  pausao_iniciais("李", ini, sizeof ini); assert(!strcmp(ini, "李"));
  pausao_iniciais(" ", ini, sizeof ini); assert(!ini[0]);
  pausao_fechar();
  visivel = temSense = 1;
  assert(ptvAtivo());
  assert(pressionar(SDLK_SPACE, 1) == PAUSAO_INTERNO && visivel);
  assert(pressionar(SDLK_KP_ENTER, 1) == PAUSAO_INTERNO && visivel);
  assert(pressionar(SDLK_UP, 0) == PAUSAO_INTERNO && senseFoco);
  assert(pressionar(SDLK_RETURN, 1) == PAUSAO_INTERNO && !pausao_sense_consumir());
  assert(pressionar(SDLK_RETURN, 0) == PAUSAO_SENSE && visivel);
  assert(pausao_sense_consumir() && !pausao_sense_consumir());
  assert(pressionar(SDLK_DOWN, 0) == PAUSAO_INTERNO && !senseFoco);
  ultimoNCom = 3;
  /* Sem elenco, a direita de Sense leva ao comentário. */
  assert(pressionar(SDLK_UP, 0) == PAUSAO_INTERNO && senseFoco && !comFoco);
  assert(pressionar(SDLK_RIGHT, 0) == PAUSAO_INTERNO && !senseFoco && comFoco);
  assert(pressionar(SDLK_DOWN, 0) == PAUSAO_INTERNO && !comFoco);
  /* A ação da direita sobe direto ao comentário. */
  acaoIdx = 3;
  assert(pressionar(SDLK_UP, 0) == PAUSAO_INTERNO && comFoco);
  assert(pressionar(SDLK_UP, 0) == PAUSAO_INTERNO && comFoco && !senseFoco);
  assert(pressionar(SDLK_RETURN, 1) == PAUSAO_INTERNO && comManual == 0);
  assert(pressionar(SDLK_RIGHT, 1) == PAUSAO_INTERNO && comManual == 1);
  assert(pressionar(SDLK_DOWN, 0) == PAUSAO_INTERNO && !comFoco);
  ativarSense(0, 0);
  assert(pausao_consumir_acao() == PAUSAO_SENSE && !pausao_consumir_acao());
  pausao_dispensar();
  /* O foco visual persiste durante a saída, mas não recebe mais ações. */
  assert(senseFoco && !visivel && pressionar(SDLK_RETURN, 0) == PAUSAO_LIVRE);
  assert(!pausao_consumir_acao() && !pausao_sense_consumir());
  pausao_fechar();
  assert(!senseFoco && !comFoco && !visivel);
  puts("F11 P3: focus, pointer and initials passed");
  return 0;
}
