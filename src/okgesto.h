#ifndef NV_OKGESTO_H
#define NV_OKGESTO_H
#include <SDL2/SDL.h>

// OK SEGURADO E UM GESTO SO (Fluxo 00, Lote 1). O OK apertado no Login (ou no
// teclado aberto por ele) entra UMA vez; tudo o que vier dessa mesma tecla ate
// o KEYUP e engolido no despacho comum (app_evento), mesmo depois que a tela
// trocou (Login -> perfis). A bandeira `repeat` nao basta: a TV (TPK, webOS)
// manda a tecla segurada como KEYDOWNs separados, todos com repeat 0.
//
// So os gestos COMECADOS numa tela do escopo (dono >= 0) sao seguidos: o OK
// segurado nas outras telas continua chegando inteiro aos handlers de hold
// delas. Um KEYUP perdido (foco da janela, segundo plano) nao prende o OK:
// esses eventos zeram o gesto, e um KEYDOWN depois de OKGESTO_SILENCIO_MS sem
// a tecla e um gesto novo (o mesmo criterio do Back retido em app.c).
#define OKGESTO_SILENCIO_MS 1500u

typedef struct {
  int preso;          // o gesto esta em curso
  SDL_Keycode tecla;  // a tecla dele
  int dono;           // a tela onde ele comecou
  Uint32 ultimo;      // ultimo KEYDOWN da tecla
} OkGesto;

static inline int okgesto_tecla_ok(SDL_Keycode k) {
  return k == SDLK_RETURN || k == SDLK_KP_ENTER || k == SDLK_SPACE;
}

// 1 = engolir o evento. `dono` = a tela atual se ela estiver no escopo, ou -1;
// `tela` = a tela atual (para saber se o gesto atravessou uma troca).
static inline int okgesto_filtrar(OkGesto *g, const SDL_Event *e, int dono, int tela, Uint32 agora) {
  if ((e->type == SDL_WINDOWEVENT &&
       (e->window.event == SDL_WINDOWEVENT_FOCUS_LOST || e->window.event == SDL_WINDOWEVENT_HIDDEN)) ||
      e->type == SDL_APP_WILLENTERBACKGROUND) {
    g->preso = 0;
    return 0;
  }
  if (e->type == SDL_KEYUP) {
    if (!g->preso || e->key.keysym.sym != g->tecla) return 0;
    g->preso = 0;
    // O KEYUP so chega a tela que recebeu o KEYDOWN.
    return tela != g->dono;
  }
  if (e->type != SDL_KEYDOWN || !okgesto_tecla_ok(e->key.keysym.sym)) return 0;
  if (g->preso && e->key.keysym.sym == g->tecla &&
      (e->key.repeat || agora - g->ultimo < OKGESTO_SILENCIO_MS)) {
    g->ultimo = agora;
    return 1;
  }
  g->preso = 0;
  if (dono >= 0 && !e->key.repeat) {
    g->preso = 1;
    g->tecla = e->key.keysym.sym;
    g->dono = dono;
    g->ultimo = agora;
  }
  return 0;
}
#endif
