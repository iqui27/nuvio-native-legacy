// #1340: no TPK, a escala 115% da interface tambem amplia o menu lateral
// padrao de 0,90 para 1,035, com teto para capturas acima de 115%.
#include "../src/menu.c"
#include <assert.h>
#include <math.h>
#include <stdio.h>

static int layoutTeste = HOME_LAYOUT_PADRAO;
int gfx_vidro_camada;
float gfx_tex_aspect_atual;
float gfx_card_forcar_cover_atual;
int ajustes_home_layout(void) { return layoutTeste; }
int ajustes_menu_explorar(void) { return 1; }
int ajustes_menu_guia(void) { return 1; }
int ajustes_menu_agenda(void) { return 1; }
int ajustes_menu_perfil(void) { return 1; }
int ajustes_rail_recolhida(void) { return 0; }
int ajustes_menu_topo(void) { return 0; }
static float escalaTeste = 1.0f;
float gfx_escala_ui(void) { return escalaTeste; }
float gfx_escala_txt(void) { return 1.0f; }
float gfx_escala_ui_base(void) { return escalaTeste; }
int home_streaming_barra(const int **p) { if (p) *p = NULL; return 0; }

static int nearf(float a, float b) { return fabsf(a - b) < 1e-4f; }

int main(void) {
#ifndef NV_TPK
#error este teste precisa de -DNV_TPK
#endif
  escalaTeste = 1.0f;
  assert(nearf(menuEscala(), 0.9f));
  escalaTeste = 1.15f;
  assert(nearf(menuEscala(), 1.035f));
  escalaTeste = 1.5f;
  assert(nearf(menuEscala(), 1.035f));
  escalaTeste = 0.8f;
  assert(nearf(menuEscala(), 0.72f));

  layoutTeste = HOME_LAYOUT_DINAMICA;
  escalaTeste = 1.15f;
  assert(nearf(menuEscala(), 1.035f));
  escalaTeste = 0.8f;
  assert(nearf(menuEscala(), 0.864f));

  printf("menu_tpk_escala.c: PASS\n");
  return 0;
}
