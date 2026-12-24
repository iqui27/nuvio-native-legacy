/* O interior de teclado.c que tests/guiav5_teclado.c olha: o cursor no meio do
 * texto (so o teclado do sistema o move) e onde fica o campo. */
#ifndef TECLADO_UNDER_TEST
#define TECLADO_UNDER_TEST "../src/teclado.c"
#endif
#include TECLADO_UNDER_TEST
void teclado_teste_cursor(int antes_do_fim) { cursorApp = teContarChars(texto) - antes_do_fim; }
void teclado_teste_campo(int *x0, int *x1, int *y0, int *y1) {
  *x0 = (int)(teX() + TE_ILHA_PX) + 24; *x1 = *x0 + (int)teEsqW() - 48 - 190;
  *y0 = (int)(teY() + TE_ILHA_PY + (kickerAtual[0] ? 22 : 0) + 48 + 30) + 12; *y1 = *y0 + 52;
}
