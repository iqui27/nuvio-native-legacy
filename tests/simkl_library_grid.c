#include "../src/biblioteca.c"
#include <assert.h>

float gfx_poster_k(void) { return 1.0f; }
float gfx_escala_ui_base(void) { return 1.0f; }
float gfx_escala_tela_txt(void) { return 1.0f; }
float gfx_escala_txt(void) { return 1.0f; }
int layout_modo_mobile(void) { return 0; }
float gfx_escala_txt_entrar(void) { return 1.0f; }
void gfx_escala_sair(float previous) { (void)previous; }
void ajustes_area_conteudo(float left, float right, float *x, float *w) {
  if (x) *x = left;
  if (w) *w = 1920 - left - right;
}
void check_library_grid(int expected) {
  modo = MODO_LISTAS; temAberta = 1;
  assert(contarCelulas() == expected);
  nCelulas = contarCelulas();
  exibicao = VIS_LISTA;
  assert(nLinhas() == expected);
  exibicao = VIS_CARTAZ;
  assert(nLinhas() * colunas() >= expected);
}
