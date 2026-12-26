/* As folhas do Fluxo 10 exercitam streams.c sem o motor opcional do Farol.
 * O linker do macOS exige definições mesmo para referências weak em C. */
#ifdef __APPLE__
int farolacao_fonte_filtro_temporario(FonteFiltroConfig *out) { (void)out; return 0; }
int farolacao_fonte_filtro_temporario_definir(const FonteFiltroConfig *cfg) { (void)cfg; return 0; }
void farolacao_fonte_encerrar(void) {}
int farolacao_fonte_abandonada(unsigned geracao, int indice) { (void)geracao; (void)indice; return 0; }
int farolacao_addon_desfazer(const char *chave) { (void)chave; return 0; }
#endif
