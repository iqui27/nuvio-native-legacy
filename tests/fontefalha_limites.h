// Limites comuns dos testes de troca automática. Uma rota que abre outra
// sessão, chama um serviço ou muda o perfil deve falhar de forma explícita.
#ifndef TEST_FONTEFALHA_LIMITES_H
#define TEST_FONTEFALHA_LIMITES_H
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wunused-parameter"
static _Noreturn void foraDoCenario(const char *nome) {
  fprintf(stderr, "chamada inesperada no failover: %s\n", nome);
  abort();
}

int cat_indice_reabrir(int indice, const CatItem *copia) { foraDoCenario(__func__); }
#ifndef FONTEFALHA_PLAYBACK_ISOLADO
const char *debrid_servico_nome(int servico) { foraDoCenario(__func__); }
#endif
void diagnostico_cancelar_vazao(void) { foraDoCenario(__func__); }
const char *extras_ficha_classificacao(void) { foraDoCenario(__func__); }
void farol_fatos_ler(FarolFatos *out) { foraDoCenario(__func__); }
int farolacao_addon_isolar_lento(void) { foraDoCenario(__func__); }
int farolacao_audio_executar(int acao, const FarolFatos *fatos) { foraDoCenario(__func__); }
static int semRegraSense;   // 1 = o Sense olha a falha e nao acha conserto
int farolacao_rede_acao_valida(int acao) { if (semRegraSense) return 0; foraDoCenario(__func__); }
int farolacao_rede_buffer_maior_ativo(void) { if (semRegraSense) return 1; foraDoCenario(__func__); }
int farolacao_rede_executar(int acao, int persistir) { foraDoCenario(__func__); }
const char *farolilha_conserto(int acao, int sozinho) { foraDoCenario(__func__); }
void glem_aviso_curto(const char *texto) { foraDoCenario(__func__); }
void juntos_retomar_player(int escolherFonte) { foraDoCenario(__func__); }
void partes_arquivo_limpar(void) { foraDoCenario(__func__); }
void partes_link_cancelar(void) { foraDoCenario(__func__); }
void partes_ponto_esquecer(const char *alvo, const char *conta, int perfil) { foraDoCenario(__func__); }
#ifndef I613_APP
const PartesLista *partes_sessao_lista(void) { return NULL; }
#endif
void partes_sessao_parar(const char *porque) { foraDoCenario(__func__); }
void partescartao_fechar(void) { foraDoCenario(__func__); }
int perfil_infantil_ativo(void) { foraDoCenario(__func__); }
int perfil_regra_classif(const char *certificate) { foraDoCenario(__func__); }
int perfil_regra_tempo(float seconds) { foraDoCenario(__func__); }
void player_abrir(int indiceCatalogo, const char *url) { foraDoCenario(__func__); }
void player_definir_episodio(int temporada, int episodio) { foraDoCenario(__func__); }
void player_do_inicio(void) { foraDoCenario(__func__); }
void player_encerrar(void) { foraDoCenario(__func__); }
void player_encerrar_fonte(void) { foraDoCenario(__func__); }
void player_limpar_erro_fonte(void) { foraDoCenario(__func__); }
int travaui_abrir_espera(int idxCat, int t, int e) { foraDoCenario(__func__); }
#pragma GCC diagnostic pop
#endif
