// Fronteiras do teste de reproducao sem SDK de TV. O fluxo de trabalho,
// a contagem das rotas e o conserto do Sense usam codigo de producao.
// As acoes fora do cenario falham se forem chamadas, inclusive abrir a
// folha ou lembrar uma escolha manual durante uma recuperacao automatica.
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wunused-parameter"
#include "fontefalha_limites.h"

static int esperarFolha, folhas, contextos, recuperarInicial, guias;
static int resultadoRec, leiturasRec, cancelamentosRec;
void player_inicio_conferencia(int conferindo) { (void)conferindo; }
int addons_busca_parcial(void) { return coletaParcial; }
AddEstado addons_estado(void) { return coletaParcial ? ADD_BUSCANDO : ADD_PRONTO; }
void juntos_preferir_reserva(void) {}
void p2p_cancelar(void) { assert(sair || !aberto); }
static int foraCache;
int player_fonte_fora_cache(void) { return foraCache; }
// So resta outro corte: a fila responde por corteResta; a tela, por corteTela.
static int corteAjuste, corteResta, corteTela, corteResposta, cortePerguntas, corteGravados, corteAvisos, naSala;
static int corteLista;   // a consulta sem politica vale para a lista atual
int stream_resta_outro_corte(const FonteFalhaSessao *s, unsigned g, int i) {
  assert(s == fonteFalha && g == lista && i == 0);
  corteLista++;
  return corteResta;
}
int stream_outro_corte_por_ora(unsigned g, int i) { assert(g == lista && i == 0); return 0; }
int stream_troca_de_corte(int origem, int destino) { (void)origem; (void)destino; return corteResta; }
int ajustes_outro_corte(void) { return corteAjuste; }
void ajustes_definir_outro_corte(int v) { corteAjuste = v; corteGravados++; }
int player_outro_corte_perguntar(void) {
  assert(!corteTela && paradas && !aguardandoFonte && !fonteVODDesde && !fioFonteVivo);
  corteTela = 1; cortePerguntas++; return 1;
}
int player_outro_corte_aberta(void) { return corteTela; }
int player_outro_corte_resposta(void) {
  int r = corteResposta;
  if (r) corteTela = corteResposta = 0;
  return r;
}
void stream_folha_aviso(const char *t) {
  assert(!strcmp(t, "Só restaram fontes de outro corte. Escolha uma.")); corteAvisos++;
}
const char *player_linha_episodio(void) { return "linha"; }
float player_posicao_seg(void) { return (float)posicao; }
int player_retido(void) { return 0; }
static int folhaNaTela;   // 1 = a folha aberta pelo app conta como aberta
int stream_folha_aberta(void) { return folhaNaTela && folhas; }
int addonguia_aberto(void) { return 0; }
void addonguia_falha(void) { guias++; }
int stream_regra_bloqueou(void) { return 0; }
int tbabrir_recuperar(const Stream *s, const char *urlAtual) { return recuperarInicial; }
int tbabrir_servico(const Stream *s) { return recuperarInicial ? 0 : -1; }
const char *debrid_servico_nome(int servico) {
  if (!recuperarInicial) foraDoCenario(__func__);
  return "Teste";
}
int tbabrir_resultado(char *url, unsigned n, char *motivo, unsigned mn) {
  assert(recuperarInicial);
  leiturasRec++;
  if (resultadoRec == 1) snprintf(url, n, "https://resolved.invalid/renovada.mp4");
  return resultadoRec;
}
void tbabrir_cancelar(void) { assert(recuperarInicial); cancelamentosRec++; }
#ifndef I613_APP  // i613.c verifica os argumentos da renovacao Android.
void tbabrir_procurar_cedo(const Stream *s, const char *porque) {
  if (entradaTeste != FJOB_ADDON) foraDoCenario(__func__);
  assert(antAberta == 0 && s == &fontes[0] && !strcmp(porque, "Play"));
}
void audioesc_fonte_binge(const char *grupo) {
  if (entradaTeste == FJOB_ADDON) {
    assert(antAberta == 0 && grupo && !*grupo);
    return;
  }
  assert(recuperarInicial);
}
#endif
double video_pos_amostra(Uint64 *ticksDaAmostra) { if (ticksDaAmostra) *ticksDaAmostra = agora; return posicao; }
int video_tocando(void) { return pronto && !falhou; }
void vtregenvio_falha(int motivo, int abriu, int erroDecoder, int trocou) { assert(motivo > 0); }

int addons_consultar_sessao(const char *id, const char *tipo, const char *base, int fios, int (*cancelado)(void *), void *ctx, Stream **saida, uint64_t sessao) { foraDoCenario(__func__); }
unsigned detail_ciclo(void) { foraDoCenario(__func__); }
int detail_copia_obra(CatItem *saida) { foraDoCenario(__func__); }
static int trocaSense;
int farol_julgar(int sintoma) { if (semRegraSense) return 0; assert(reservaSense && sintoma == RES_S_NAO_COMECA); return 1; }
void farol_registrar_acao(int acao) { assert(acao == FAROL_A_FONTE_OUTRO_FORMATO); }
void farol_registrar_consertou(int acao) { foraDoCenario(__func__); }
void farol_registrar_resultado(int acao, int ok) { assert(acao == FAROL_A_FONTE_OUTRO_FORMATO && (ok || folhaNaTela)); }
const FarolVeredito *farol_veredito(void) {
  static FarolRegra regra = { .acao = FAROL_A_FONTE_OUTRO_FORMATO };
  static FarolVeredito v = { .regra = &regra };
  return &v;
}
int fontepref_guardar(const char *id, const Stream *s) { foraDoCenario(__func__); }
const char *guia_canal_origem(void) { foraDoCenario(__func__); }
const char *guia_canal_tipo(void) { foraDoCenario(__func__); }
int guia_variantes(const char *id, GuiaVariante *out, int max) { foraDoCenario(__func__); }
void ilhaacao_feita(const IlhaAcao *a) { foraDoCenario(__func__); }
const JsMotor *juntos_motor(void) { foraDoCenario(__func__); }
int juntos_no_player(void) { return naSala; }
int juntosui_escolhendo_filme(void) { assert(esperarFolha); return 0; }
void juntosui_sala_abriu(void) { foraDoCenario(__func__); }
void player_fim_proprio(int sim) { foraDoCenario(__func__); }
int player_minha_noite(void) { foraDoCenario(__func__); }
int player_passivo(void) { foraDoCenario(__func__); }
void player_passivo_armar(void) { foraDoCenario(__func__); }
void player_passivo_repor(int minhaNoite, int passiva) { foraDoCenario(__func__); }
void player_recomecar(void) { foraDoCenario(__func__); }
int player_recomeco_ativo(void) { foraDoCenario(__func__); }
int player_guarda_arquivo(void) { foraDoCenario(__func__); }
void player_registrar_erro_farol_silencioso(void) { assert(reservaSense || semRegraSense); }
int player_tocou_real(double *pos) { foraDoCenario(__func__); }
int player_ultimo_titulo(CatItem *out, int *temporada, int *episodio) {
  assert(esperarFolha && out); return 0;
}
int stalker_e_id(const char *id) { foraDoCenario(__func__); }
int stream_automatico_excluir_aviso(int indice) { assert(foraCache && indice == 0); return 1; }
void stream_definir_alvo(const char *id) { foraDoCenario(__func__); }
static int rotasRestantes, consultasRota;
int stream_falha_tem_proxima(const FonteFalhaSessao *sessao, unsigned lista) {
  (void)sessao; (void)lista;
  consultasRota++;
  return rotasRestantes;
}
int stream_falha_tem_saida(const FonteFalhaSessao *sessao, unsigned lista) {
  return stream_falha_tem_proxima(sessao, lista);
}
#ifndef FONTEFALHA_TESTA_PROXIMA
int stream_proxima_mesma(int atual) { foraDoCenario(__func__); }
#endif
int stream_farol_fontes(FarolFonteLinha *dst, int max, unsigned *geracao) {
  assert(reservaSense && max >= 3);
  *geracao = lista;
  dst[0] = (FarolFonteLinha){ .indice = 0, .atual = 1, .hevc = 1 };
  dst[1] = (FarolFonteLinha){ .indice = 1, .ok = 0 };
  dst[2] = (FarolFonteLinha){ .indice = 2, .ok = 1 };
  return 3;
}
int stream_farol_fontes_auto(FarolFonteLinha *dst, int max, unsigned *geracao, int nivel) {
  (void)nivel;
  if (semRegraSense) return 0;
  return stream_farol_fontes(dst, max, geracao);
}
int stream_farol_trocar(int indice, unsigned geracao) {
  assert(geracao == lista && indice == 2 && !trocaSense);
  trocaSense = indice;
  return 1;
}
void stream_filtro_atualizar(void) { foraDoCenario(__func__); }
void stream_folha_abrir(void) { assert(esperarFolha && !folhas); folhas++; }
void stream_folha_canal(int sim) { assert(esperarFolha && !sim); }
void stream_folha_contexto(const char *texto) {
  assert(esperarFolha && folhas && texto && *texto); contextos++;
}
void stream_folha_item(int indice) { assert(esperarFolha && indice == -1); }
void stream_folha_marca(unsigned marca) { assert(esperarFolha && marca); }
void stream_folha_nome(const char *nome) { assert(esperarFolha && nome); }
void stream_preferir(int indice) {
  if (entradaTeste != FJOB_NEXT_MANUAL) foraDoCenario(__func__);
  assert(esperarFolha && indice == -1);
}
int stream_verificar_indice_sessao(int indice, uint64_t sessao) {
  if (entradaTeste != FJOB_NEXT_MANUAL) foraDoCenario(__func__);
  assert(indice == 1 && perfis_fonte_atual(sessao) && fonteJob.listaGeracao == lista);
  return indice;
}
void tbabrir_chave(char *out, unsigned n, const char *url, const char *hash, const char *arquivo, uint64_t bytes) {
  assert(recuperarInicial); snprintf(out, n, "recuperar-teste");
}
void video_definir_dv(int dv) { assert(entradaTeste == FJOB_ADDON); }
#ifndef I613_APP
int stream_antecipada(int *estado) {
  unsigned geracao;
  int indice = fa_ver(estado, &geracao);
  if (geracao == lista) return indice;
  *estado = FA_NADA;
  return -1;
}
int fontepref_escolher_manual(const char *id) { foraDoCenario(__func__); }
int g5ui_fontes_vod_atual(void) { foraDoCenario(__func__); }
int stream_e_mp4(const Stream *s) { assert(entradaTeste == FJOB_ADDON); return 1; }
void video_definir_mp4(int mp4) { assert(entradaTeste == FJOB_ADDON); }
#endif
#pragma GCC diagnostic pop
