/* A rota real das teclas (app_evento) para tests/guiav5_teclado.c: o roteador e
 * a tela atual sao `static` em app.c. */
#ifndef APP_UNDER_TEST
#define APP_UNDER_TEST "../src/app.c"
#endif
#include APP_UNDER_TEST
void teste_app_no_guia(void) { tela = TELA_GUIA; }
int teste_app_tela_do_guia(void) { return tela == TELA_GUIA; }
