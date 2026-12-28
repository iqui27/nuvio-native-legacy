#include "nav21.h"
#include "../src/conquistas.c"
// Os 18 cristais numa prateleira so: Esquerda e Direita, sem dar a volta.
static void openFixture(void) { conquistas_teste_esquecer(); conquistas_abrir_grade(); }
static void stepFixture(float dt) { conquistas_atualizar(dt, SDL_GetTicks()); }
static void drawFixture(void) {
  conquistas_desenhar(SDL_GetTicks());
  Item items[MAX_ITENS];
  int n = montar(items);
  for (int i = 0; i < n; i++) nav21_target(items[i].id, items[i].r);
}
static void selectFixture(int i) { foco = i; crSel = i - C_CARD0; guardar_foco(); }
static int ownsArrow(SDL_Keycode key) { return key == SDLK_LEFT || key == SDLK_RIGHT; }
static float transitionFixture(void) { return entrada; }
static int pageFixture(void) { return aberto ? view : -1; }
void nav21_achievements(void) {
  CqEstado state = {0};
  cqregra_registrar(&state, "dir:fixture", CQ_FAM_DIRETOR, "Fixture", 2, 7, 12, 1700000000L);
  cqregra_marcar_avisados(&state);
  cqd_gravar(&state);
  Nav21Screen s = {"Achievements/crystals", openFixture, conquistas_evento, stepFixture, drawFixture,
                   conquistas_foco, selectFixture, pageFixture, C_CARD0 + 3, transitionFixture, ownsArrow};
  nav21_check(s);
  for (int i = 0; i < CR_N; i++)
    for (int step = -1; step <= 1; step += 2) {
      openFixture();
      selectFixture(C_CARD0 + i);
      SDL_Event event = {.type = SDL_KEYDOWN};
      event.key.keysym.sym = step < 0 ? SDLK_LEFT : SDLK_RIGHT;
      conquistas_evento(&event);
      int next = i + step;
      nav21_expect("Achievements/crystals", step < 0 ? "Left" : "Right", foco, C_CARD0 + (next < 0 || next >= CR_N ? i : next));
    }
}
