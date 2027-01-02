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
// POSSE POR TECLA FISICA: cada OK fisico e um gesto independente. Um OK
// diferente apertado no meio (Space, KP_Enter ou Select com o Return retido)
// e um aperto novo e NAO solta o que continua apertado; cada um so termina no
// proprio KEYUP. A identidade e o scancode (o .tpk manda Return, KP_Enter e
// Select como a mesma ACAO SDLK_RETURN, com o scancode da tecla fisica:
// tpkteclas.c); sem scancode, a tecla (sym).
// Perfis tambem retém as teclas Voltar e os dois conjuntos de dígitos.
#define OKGESTO_TECLAS 32
typedef struct {
  int id[OKGESTO_TECLAS];      // tecla fisica do gesto em curso (0 = livre)
  int dono[OKGESTO_TECLAS];    // a tela onde ele comecou
} OkGesto;

static inline int okgesto_tecla_ok(SDL_Keycode k) {
  return k == SDLK_RETURN || k == SDLK_KP_ENTER || k == SDLK_SPACE;
}
// Identidade fisica de um evento de OK (> 0), ou 0 se nao e OK.
static inline int okgesto_id(const SDL_Event *e) {
  if (e->type != SDL_KEYDOWN && e->type != SDL_KEYUP) return 0;
  SDL_Keycode k = e->key.keysym.sym;
  if (!okgesto_tecla_ok(k)) return 0;
  if (e->key.keysym.scancode != SDL_SCANCODE_UNKNOWN) return (int)e->key.keysym.scancode;
  return 1000 + (k == SDLK_RETURN ? 0 : k == SDLK_KP_ENTER ? 1 : 2);
}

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
  for (i = 0; i < OKGESTO_TECLAS; i++) if (g->id[i]) return 1;
  return 0;
}

// 1 = engolir o evento. `dono` = a tela atual se ela estiver no escopo, ou -1;
// `tela` = a tela atual (para saber se o gesto atravessou uma troca).
// O mesmo nucleo serve a outra tecla fisica (o Back do Comecar): `id` e a
// identidade dela no evento (> 0), ou 0 se o evento nao e dessa tecla.
static inline int okgesto_filtrar_id(OkGesto *g, const SDL_Event *e, int id, int dono, int tela) {
  int i, livre = -1;
  if (okgesto_perdeu_foco(e)) {
    for (i = 0; i < OKGESTO_TECLAS; i++) g->id[i] = 0;
    return 0;
  }
  if (e->type != SDL_KEYDOWN && e->type != SDL_KEYUP) return 0;
  if (!id) return 0;
  for (i = 0; i < OKGESTO_TECLAS && g->id[i] != id; i++)
    if (!g->id[i] && livre < 0) livre = i;
  if (e->type == SDL_KEYUP) {
    if (i == OKGESTO_TECLAS) return 0;
    g->id[i] = 0;
    // O KEYUP so chega a tela que recebeu o KEYDOWN.
    return tela != g->dono[i];
  }
  if (i < OKGESTO_TECLAS) return 1;
  if (dono >= 0 && !e->key.repeat && livre >= 0) {
    g->id[livre] = id;
    g->dono[livre] = dono;
  }
  return 0;
}
static inline int okgesto_filtrar(OkGesto *g, const SDL_Event *e, int dono, int tela) {
  return okgesto_filtrar_id(g, e, okgesto_id(e), dono, tela);
}
#endif
