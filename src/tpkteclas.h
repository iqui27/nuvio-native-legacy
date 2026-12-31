// Tecla do controle Samsung pelo NOME (Key.KeyPressedName do NUI) -> evento SDL.
//
// Mora fora de tpk.c (que so compila com NV_TPK) para o simulador do Mac usar a
// MESMA tabela: "XF86Blue" escrito em /tmp/nuvio-key faz o caminho da TV, e
// nao um atalho de teclado parecido com ele. Foi assim que a AZUL/CH+ digitando
// "s" passou dois consertos sem ninguem ver (05/10/2026).
#ifndef NV_TPKTECLAS_H
#define NV_TPKTECLAS_H
#include <SDL2/SDL.h>

// Preenche `e` (KEYDOWN/KEYUP) e devolve 1; 0 se o nome nao tem mapa (ja
// registra "[tecla] tpk sem mapa: <nome>" no log).
int tpkteclas_evento(const char *nome, int apertou, SDL_Event *e);

// O TPK entrega Return, KP_Enter e Select como RETURN com scancodes distintos.
// O SDL marca a entrada na fila. Desenhar um quadro entre pressionar e soltar
// pode atrasar só a leitura da soltura e fazer um toque curto parecer longo.
typedef struct {
  Uint32 marca;
  SDL_Scancode tecla;
} TpkInicioOk;

static inline TpkInicioOk tpkteclas_inicio_ok(const SDL_Event *e, Uint32 agora, int ponteiro) {
  TpkInicioOk inicio = {0};
  if (ponteiro || e->type != SDL_KEYDOWN || e->key.repeat || e->key.keysym.sym != SDLK_RETURN ||
      !e->key.timestamp || agora - e->key.timestamp > 5000u) return inicio;
  SDL_Scancode tecla = e->key.keysym.scancode;
  if (tecla == SDL_SCANCODE_RETURN || tecla == SDL_SCANCODE_KP_ENTER || tecla == SDL_SCANCODE_SELECT) {
    inicio.marca = e->key.timestamp;
    inicio.tecla = tecla;
  }
  return inicio;
}

// 5 s limitam a confiança no relógio da fila, sem encerrar ou cortar o gesto.
// Aritmética modular de 32 bits. Duas marcas iguais e não nulas são válidas.
static inline Uint32 tpkteclas_duracao_ok(TpkInicioOk inicio, const SDL_Event *e, Uint32 agora,
                                         int ponteiro, Uint32 original) {
  if (!inicio.marca || ponteiro || e->type != SDL_KEYUP || e->key.repeat ||
      e->key.keysym.sym != SDLK_RETURN || e->key.keysym.scancode != inicio.tecla ||
      !e->key.timestamp || agora - inicio.marca > 5000u || agora - e->key.timestamp > 5000u ||
      e->key.timestamp - inicio.marca > 5000u) return original;
  return e->key.timestamp - inicio.marca;
}

#endif
