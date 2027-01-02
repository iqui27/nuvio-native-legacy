// So resta outro corte: dubles para quem inclui app.c sem streams.c, ajustes.c
// ou player.c. Fracos: o teste que exercita a pergunta define os seus.
#ifndef STUB_OUTRO_CORTE_H
#define STUB_OUTRO_CORTE_H
#define STUB_CORTE __attribute__((weak))
struct FonteFalhaSessao;
STUB_CORTE int stream_resta_outro_corte(const FonteFalhaSessao *s, unsigned lista, int i) { (void)s; (void)lista; (void)i; return 0; }
STUB_CORTE int stream_outro_corte_por_ora(unsigned lista, int i) { (void)lista; (void)i; return 0; }
STUB_CORTE int stream_troca_de_corte(int origem, int destino) { (void)origem; (void)destino; return 0; }
STUB_CORTE void stream_folha_aviso(const char *s) { (void)s; }
STUB_CORTE int ajustes_outro_corte(void) { return 0; }
STUB_CORTE void ajustes_definir_outro_corte(int v) { (void)v; }
STUB_CORTE int player_outro_corte_perguntar(void) { return 0; }
STUB_CORTE int player_outro_corte_aberta(void) { return 0; }
STUB_CORTE int player_outro_corte_resposta(void) { return 0; }
#undef STUB_CORTE
#endif
