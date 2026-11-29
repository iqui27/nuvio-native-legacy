#ifndef NV_OKGESTO_H
#define NV_OKGESTO_H
#include <SDL2/SDL.h>

// OK SEGURADO E UM GESTO SO (Fluxo 00, Lote 1). O OK apertado no Login (ou no
// teclado aberto por ele) entra UMA vez; tudo o que vier dessa mesma tecla ate
// o KEYUP e engolido no despacho comum (app_evento), mesmo depois que a tela
// trocou (Login -> perfis). A bandeira `repeat` nao basta: a TV (TPK, webOS)
// manda a tecla segurada como KEYDOWNs separados, todos com repeat 0.
//
// SEM RELOGIO: o gesto so termina no KEYUP real da tecla ou numa PERDA REAL DE
// FOCO (janela sem foco, oculta ou minimizada, app indo para o segundo plano).
// Toda origem entrega o KEYUP: SDL (desktop, webOS, Android), o .tpk
// (Program.Tecla -> nv_tpk_tecla(nome, 0) -> tpkteclas_evento) e o .wgt
// (keyup do tizen-shell). O ciclo do .tpk empurra SDL_APP_WILLENTERBACKGROUND.
//
// So os gestos COMECADOS numa tela do escopo (dono >= 0) sao seguidos: o OK
// segurado nas outras telas continua chegando inteiro aos handlers de hold
// delas.
typedef struct {
  int preso;          // o gesto esta em curso
  SDL_Keycode tecla;  // a tecla dele
  int dono;           // a tela onde ele comecou
} OkGesto;

static inline int okgesto_tecla_ok(SDL_Keycode k) {
  return k == SDLK_RETURN || k == SDLK_KP_ENTER || k == SDLK_SPACE;
}

static inline int okgesto_perdeu_foco(const SDL_Event *e) {
  if (e->type == SDL_WINDOWEVENT)
    return e->window.event == SDL_WINDOWEVENT_FOCUS_LOST || e->window.event == SDL_WINDOWEVENT_HIDDEN ||
           e->window.event == SDL_WINDOWEVENT_MINIMIZED;
  return e->type == SDL_APP_WILLENTERBACKGROUND || e->type == SDL_APP_DIDENTERBACKGROUND;
}

// 1 = engolir o evento. `dono` = a tela atual se ela estiver no escopo, ou -1;
// `tela` = a tela atual (para saber se o gesto atravessou uma troca).
static inline int okgesto_filtrar(OkGesto *g, const SDL_Event *e, int dono, int tela) {
  if (okgesto_perdeu_foco(e)) {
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
  if (g->preso && e->key.keysym.sym == g->tecla) return 1;
  g->preso = 0;
  if (dono >= 0 && !e->key.repeat) {
    g->preso = 1;
    g->tecla = e->key.keysym.sym;
    g->dono = dono;
  }
  return 0;
}
#endif
