// CALIBRAR A INTERFACE (fluxo10, "Calibração"; dono, 25/12/2026). Numa LG OLED e numa
// TCL a mesma pessoa pediu ajustes opostos: menos luz e texto mais claro numa, mais luz
// e texto suave na outra. Duas perguntas com a Home na tela, e um antes e depois. Abre
// sozinha uma vez por TV e fica em Ajustes › Esta TV. So grava os dois ajustes locais.
#ifndef NV_CALIBRA_H
#define NV_CALIBRA_H
#include <SDL2/SDL.h>
void calibra_decidir(int pode);   // com a Home limpa: abre se esta TV nunca calibrou
void calibra_abrir(void);
int  calibra_aberta(void);
void calibra_evento(const SDL_Event *e);
void calibra_desenhar(void);
int  calibra_modelo_oled(const char *modelo);   // LG de linha OLED ("OLED65C9PSA")
#endif
