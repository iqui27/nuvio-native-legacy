// Há uma sessão local de VOD, sem player anterior ou consulta antecipada.
// As fontes e a política de tentativas continuam sob controle de cada teste.
#ifndef TEST_FONTESMORTAS_SESSAO_H
#define TEST_FONTESMORTAS_SESSAO_H
unsigned detail_ciclo(void) { return 1; }
void player_fim_proprio(int sim) { (void)sim; }
int player_minha_noite(void) { return 0; }
int player_passivo(void) { return 0; }
void player_passivo_armar(void) { abort(); }
void player_passivo_repor(int minhaNoite, int passiva) { assert(!minhaNoite && !passiva); }
void player_recomecar(void) { abort(); }
int player_recomeco_ativo(void) { return 0; }
int player_guarda_arquivo(void) { return 0; }
double player_retomada_fonte_pendente(void) { return -1.0; }
int player_tocou_real(double *pos) { (void)pos; return 0; }
int player_ultimo_titulo(CatItem *out, int *t, int *e) { (void)out; (void)t; (void)e; return 0; }
void tbabrir_procurar_cedo(const Stream *s, const char *motivo) { (void)s; (void)motivo; }
#endif
