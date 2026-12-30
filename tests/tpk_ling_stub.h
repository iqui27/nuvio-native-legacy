// Os testes de abertura usam as preferencias neutras e ling_casa do proprio teste.
#include "linguas.h"
const char *ling_audio_preferido(void) { return ""; }
int ling_prefere_original(void) { return 0; }
int ling_prefere_regional(const char *p) { (void)p; return 0; }
int ling_regiao_pref(const char *p) { (void)p; return 0; }
int ling_regioes_rotulo(const char *s) { (void)s; return 0; }
int ling_afinidade(const char *c, const char *p) { return ling_casa(c, p); }
