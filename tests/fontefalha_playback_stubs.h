// Fronteiras do teste de reproducao sem SDK de TV. O fluxo de trabalho,
// a contagem das rotas e o conserto do Sense usam codigo de producao.
// As acoes fora do cenario falham se forem chamadas, inclusive abrir a
// folha ou lembrar uma escolha manual durante uma recuperacao automatica.
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wunused-parameter"
static _Noreturn void foraDoCenario(const char *nome) {
  fprintf(stderr, "chamada inesperada no failover: %s\n", nome);
  abort();
}

int addons_busca_parcial(void) { return 0; }
void juntos_preferir_reserva(void) {}
void p2p_cancelar(void) { assert(sair || !aberto); }
int player_fonte_fora_cache(void) { return 0; }
float player_posicao_seg(void) { return (float)posicao; }
int player_retido(void) { return 0; }
int stream_folha_aberta(void) { return 0; }
int stream_regra_bloqueou(void) { return 0; }
int tbabrir_recuperar(const Stream *s, const char *urlAtual) { return 0; }
int tbabrir_servico(const Stream *s) { return -1; }
double video_pos_amostra(Uint64 *ticksDaAmostra) { if (ticksDaAmostra) *ticksDaAmostra = agora; return posicao; }
int video_tocando(void) { return pronto && !falhou; }
void vtregenvio_falha(int motivo, int abriu, int erroDecoder, int trocou) { assert(motivo > 0); }

int addons_consultar_sessao(const char *id, const char *tipo, const char *base, int fios, int (*cancelado)(void *), void *ctx, Stream **saida, uint64_t sessao) { foraDoCenario(__func__); }
int cat_indice_reabrir(int indice, const CatItem *copia) { foraDoCenario(__func__); }
const char *debrid_servico_nome(int servico) { foraDoCenario(__func__); }
unsigned detail_ciclo(void) { foraDoCenario(__func__); }
int detail_copia_obra(CatItem *saida) { foraDoCenario(__func__); }
void diagnostico_cancelar_vazao(void) { foraDoCenario(__func__); }
const char *extras_ficha_classificacao(void) { foraDoCenario(__func__); }
void farol_fatos_ler(FarolFatos *out) { foraDoCenario(__func__); }
static int trocaSense;
int farol_julgar(int sintoma) { assert(reservaSense && sintoma == RES_S_NAO_COMECA); return 1; }
void farol_registrar_acao(int acao) { assert(acao == FAROL_A_FONTE_OUTRO_FORMATO); }
void farol_registrar_consertou(int acao) { foraDoCenario(__func__); }
void farol_registrar_resultado(int acao, int ok) { assert(acao == FAROL_A_FONTE_OUTRO_FORMATO && ok); }
const FarolVeredito *farol_veredito(void) {
  static FarolRegra regra = { .acao = FAROL_A_FONTE_OUTRO_FORMATO };
  static FarolVeredito v = { .regra = &regra };
  return &v;
}
int farolacao_addon_isolar_lento(void) { foraDoCenario(__func__); }
int farolacao_audio_executar(int acao, const FarolFatos *fatos) { foraDoCenario(__func__); }
int farolacao_rede_acao_valida(int acao) { foraDoCenario(__func__); }
int farolacao_rede_buffer_maior_ativo(void) { foraDoCenario(__func__); }
int farolacao_rede_executar(int acao, int persistir) { foraDoCenario(__func__); }
const char *farolilha_conserto(int acao, int sozinho) { foraDoCenario(__func__); }
int fontepref_guardar(const char *id, const Stream *s) { foraDoCenario(__func__); }
void glem_aviso_curto(const char *texto) { foraDoCenario(__func__); }
const char *guia_canal_origem(void) { foraDoCenario(__func__); }
const char *guia_canal_tipo(void) { foraDoCenario(__func__); }
int guia_variantes(const char *id, GuiaVariante *out, int max) { foraDoCenario(__func__); }
void ilhaacao_feita(const IlhaAcao *a) { foraDoCenario(__func__); }
const JsMotor *juntos_motor(void) { foraDoCenario(__func__); }
int juntos_no_player(void) { foraDoCenario(__func__); }
void juntos_retomar_player(int escolherFonte) { foraDoCenario(__func__); }
int juntosui_escolhendo_filme(void) { foraDoCenario(__func__); }
void juntosui_sala_abriu(void) { foraDoCenario(__func__); }
void partes_arquivo_limpar(void) { foraDoCenario(__func__); }
void partes_link_cancelar(void) { foraDoCenario(__func__); }
void partes_ponto_esquecer(const char *alvo, const char *conta, int perfil) { foraDoCenario(__func__); }
#ifndef I613_APP
const PartesLista *partes_sessao_lista(void) { foraDoCenario(__func__); }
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
void player_fim_proprio(int sim) { foraDoCenario(__func__); }
void player_limpar_erro_fonte(void) { foraDoCenario(__func__); }
int player_minha_noite(void) { foraDoCenario(__func__); }
int player_passivo(void) { foraDoCenario(__func__); }
void player_passivo_armar(void) { foraDoCenario(__func__); }
void player_passivo_repor(int minhaNoite, int passiva) { foraDoCenario(__func__); }
void player_recomecar(void) { foraDoCenario(__func__); }
int player_recomeco_ativo(void) { foraDoCenario(__func__); }
void player_registrar_erro_farol_silencioso(void) { assert(reservaSense); }
int player_tocou_real(double *pos) { foraDoCenario(__func__); }
int player_ultimo_titulo(CatItem *out, int *temporada, int *episodio) { foraDoCenario(__func__); }
int stalker_e_id(const char *id) { foraDoCenario(__func__); }
int stream_automatico_excluir_aviso(int indice) { foraDoCenario(__func__); }
void stream_definir_alvo(const char *id) { foraDoCenario(__func__); }
int stream_falha_tem_proxima(const FonteFalhaSessao *sessao, unsigned lista) { foraDoCenario(__func__); }
int stream_farol_fontes(FarolFonteLinha *dst, int max, unsigned *geracao) {
  assert(reservaSense && max >= 3);
  *geracao = lista;
  dst[0] = (FarolFonteLinha){ .indice = 0, .atual = 1, .hevc = 1 };
  dst[1] = (FarolFonteLinha){ .indice = 1, .ok = 0 };
  dst[2] = (FarolFonteLinha){ .indice = 2, .ok = 1 };
  return 3;
}
int stream_farol_trocar(int indice, unsigned geracao) {
  assert(geracao == lista && indice == 2 && !trocaSense);
  trocaSense = indice;
  return 1;
}
void stream_filtro_atualizar(void) { foraDoCenario(__func__); }
void stream_folha_abrir(void) { foraDoCenario(__func__); }
void stream_folha_canal(int sim) { foraDoCenario(__func__); }
void stream_folha_contexto(const char *texto) { foraDoCenario(__func__); }
void stream_folha_item(int indice) { foraDoCenario(__func__); }
void stream_folha_marca(unsigned marca) { foraDoCenario(__func__); }
void stream_folha_nome(const char *nome) { foraDoCenario(__func__); }
void stream_preferir(int indice) { foraDoCenario(__func__); }
int stream_verificar_indice_sessao(int indice, uint64_t sessao) { foraDoCenario(__func__); }
void tbabrir_chave(char *out, unsigned n, const char *url, const char *hash, const char *arquivo, uint64_t bytes) { foraDoCenario(__func__); }
int travaui_abrir_espera(int idxCat, int t, int e) { foraDoCenario(__func__); }
void video_definir_dv(int dv) { foraDoCenario(__func__); }
#pragma GCC diagnostic pop
