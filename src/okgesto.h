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
//
// POSSE POR TECLA: Return, KP_Enter e Space sao tres gestos independentes. Um
// OK diferente apertado no meio (Space com o Return retido) e um gesto novo e
// NAO solta o que continua apertado; cada um so termina no proprio KEYUP.
#define OKGESTO_TECLAS 3
typedef struct {
  int preso[OKGESTO_TECLAS];   // o gesto desta tecla esta em curso
  int dono[OKGESTO_TECLAS];    // a tela onde ele comecou
} OkGesto;

// Indice da tecla OK (0..2), ou -1.
static inline int okgesto_indice(SDL_Keycode k) {
  return k == SDLK_RETURN ? 0 : k == SDLK_KP_ENTER ? 1 : k == SDLK_SPACE ? 2 : -1;
}
static inline int okgesto_tecla_ok(SDL_Keycode k) { return okgesto_indice(k) >= 0; }

// Perda REAL de foco: o KEYUP pode nunca chegar. main.c entrega estes eventos
// (inclusive MINIMIZED) a app_evento antes de descartar os avisos de janela.
static inline int okgesto_perdeu_foco(const SDL_Event *e) {
  if (e->type == SDL_WINDOWEVENT)
    return e->window.event == SDL_WINDOWEVENT_FOCUS_LOST || e->window.event == SDL_WINDOWEVENT_HIDDEN ||
           e->window.event == SDL_WINDOWEVENT_MINIMIZED;
  return e->type == SDL_APP_WILLENTERBACKGROUND || e->type == SDL_APP_DIDENTERBACKGROUND;
}

static inline int okgesto_algum_preso(const OkGesto *g) {
  int i;
  for (i = 0; i < OKGESTO_TECLAS; i++) if (g->preso[i]) return 1;
  return 0;
}

// 1 = engolir o evento. `dono` = a tela atual se ela estiver no escopo, ou -1;
// `tela` = a tela atual (para saber se o gesto atravessou uma troca).
static inline int okgesto_filtrar(OkGesto *g, const SDL_Event *e, int dono, int tela) {
  int i;
  if (okgesto_perdeu_foco(e)) {
    for (i = 0; i < OKGESTO_TECLAS; i++) g->preso[i] = 0;
    return 0;
  }
  if (e->type != SDL_KEYDOWN && e->type != SDL_KEYUP) return 0;
  i = okgesto_indice(e->key.keysym.sym);
  if (i < 0) return 0;
  if (e->type == SDL_KEYUP) {
    if (!g->preso[i]) return 0;
    g->preso[i] = 0;
    // O KEYUP so chega a tela que recebeu o KEYDOWN.
    return tela != g->dono[i];
  }
  if (g->preso[i]) return 1;
  if (dono >= 0 && !e->key.repeat) {
    g->preso[i] = 1;
    g->dono[i] = dono;
  }
  return 0;
}
#endif
