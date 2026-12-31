// Worker, consumidor de app.c e sondas de streams.c reais; sem rede nem telas.
#define SDL_MAIN_HANDLED
#ifndef TROCA_FONTE_APP
#define SDL_GetTicks relogioApp
#endif
#define stream_primeira_boa teste_stream_primeira_boa
#define stream_canal_primeira_viva teste_stream_canal_primeira_viva
#define stream_folha_abrir teste_stream_folha_abrir
#define stream_folha_nome teste_stream_folha_nome
#define stream_folha_canal teste_stream_folha_canal
#define stream_folha_item teste_stream_folha_item
#include "../src/app.c"
#include "stub_m3u.h"
#ifndef TROCA_FONTE_APP
#include "stub_outro_corte.h"
#endif
#include <assert.h>
#include <unistd.h>
#include "addonmodo.h"
#include "fonteia.h"
#include "fonteparalela.h"
#include "fontesmortas_sessao.h"
#include "fontefalha_limites.h"
#include "consumir-fonte.h"

#ifdef NDEBUG
#error "fontesmortas_orcamento precisa das verificacoes de assert"
#endif

// O cenário termina na entrega da URL ao player ou na folha de fontes.
// Sem vídeo anterior, sala, IA, download local ou conserto em andamento.
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wunused-parameter"
static int falhaReal;
int player_fonte_falhou(void) { return falhaReal; }
float player_posicao_seg(void) { return 0; }
#ifdef TROCA_FONTE_APP
void player_registrar_erro_farol_silencioso(void) {}   // o Sense olha e nao tem regra
#else
void player_registrar_erro_farol_silencioso(void) { foraDoCenario(__func__); }
#endif
static int loteParcial, buscaParcial, voltar, vencerAoDecidir;
static int antecipadaTocou, mudouIdentidade, paradas, conferindo;
int video_falhou(void) { return 0; }
int video_pronto(void) { return 0; }
double video_pos(void) { return 0; }
// Medicao do Play: os motivos ficam anotados para o ensaio da troca conferir.
static PlayMotivo motivos[8];
static int nMotivos;
void player_inicio_motivo(PlayMotivo m) { if (nMotivos < 8) motivos[nMotivos++] = m; }
void player_inicio_folha(void) {}
void player_inicio_manter(void) {}
void player_inicio_soltar(void) {}
void player_inicio_saida(PlaySaida s) { (void)s; }
PlayEtapa addons_etapa_vazio(void) { return PE_VAZIO; }
#ifndef TROCA_FONTE_APP
void player_inicio_falha(void) {}
static int timeouts;
void vtregenvio_falha(int motivo, int abriu, int erroDecoder, int trocou) {
  assert(motivo == 2 && !abriu);
  timeouts++;
}
int video_reconectando(void) { return 0; }
int player_fonte_fora_cache(void) { return 0; }
unsigned video_bufferando_ms(void) { return 0; }
const char *video_erro_texto(void) { return ""; }
const char *video_url_atual(void) { return stream_item(0)->url; }
void video_parar(void) { foraDoCenario(__func__); }
int tbabrir_servico(const Stream *s) { return -1; }
int tbabrir_recuperar(const Stream *s, const char *url) { foraDoCenario(__func__); }
void tbabrir_chave(char *out, unsigned n, const char *url, const char *hash, const char *arquivo, uint64_t bytes) {
  foraDoCenario(__func__);
}
long memlog_livre_mb(void) { return 1024; }
int memlog_pode_reabrir(long (*livre)(void), void (*aliviar)(void)) { foraDoCenario(__func__); }
void tex_aliviar(void) {}
void txt_aliviar(void) {}
void assrender_aliviar(void) {}
void memlog_devolver(void) {}
int player_carregando(void) { return 1; }
int video_fonte_tocou(void) { return antecipadaTocou; }
int video_dv_ativo(void) { return 0; }
double video_buffer_fim(void) { return 0; }
int video_tocando(void) { return 0; }
double video_pos_amostra(Uint64 *quando) { if (quando) *quando = 0; return 0; }
#endif
int juntos_no_player(void) { return 0; }
void juntos_fonte_escolhida(void) {}
void addonguia_abrir(int i, int t, const char *nome) { foraDoCenario(__func__); }
const char *ajustes_tmdb_idioma(void) { return "pt-BR"; }
int debrid_servico_por_nome(const char *nome) { return -1; }
int debrid_resolver_escolhido(const char *hash, int idx, char *url, unsigned tam,
                             char *servico, unsigned ns, int *pct) { foraDoCenario(__func__); }
int farol_julgar(int sintoma) { return 0; }
const FarolVeredito *farol_veredito(void) { return NULL; }
int farolacao_fonte_acao_valida(int acao) { return 0; }
int farolacao_fonte_executar(int acao, int persistir) { foraDoCenario(__func__); }
int farolacao_fonte_executar_auto(int acao) { foraDoCenario(__func__); }
void farolacao_fonte_tentada_marcar(unsigned geracao, int indice) {}
int farolconsent_llm_ativo(void) { return 0; }
void fonteia_consultar(const FonteiaPedido *p, const FonteiaCand *c, int n) { (void)p; (void)c; (void)n; if (!loteParcial) foraDoCenario(__func__); }
int fonteia_aplicar(const char *id, const int *mapa, int n, int *fila, int nf, int pin, int total) { return 0; }
int fonteia_ordem_pronta(const char *id, int n, int *rank, int max) { return 0; }
void p2p_cancelar(void) {}
int p2p_ultimo_erro(void) { return 0; }
int p2p_usa_motor(void) { return 0; }
int p2pmotor_e_url(const char *url) { return 0; }
void p2pmotor_cancelar(void) {}
void p2pmotor_parar_fundo(void) {}
#pragma GCC diagnostic pop

void prepararOrcamento(int falhas);
int totalSondas(void);
static int reporVezes = 2;
int ajustes_fonte_repor(void) { return reporVezes; }
int ajustes_dolby_atmos(void) { return 0; }
int ajustes_dolby_vision(void) { return 0; }
int ajustes_dv_mkv(void) { return 0; }
int ajustes_fonte_hdr(void) { return 0; }
int ajustes_fonte_manual(void) { return 0; }
int ajustes_fonte_prioridade(void) { return 0; }
const char *ajustes_qualidade(void) { return "Automatica"; }
int ajustes_tamanho_max_gb(void) { return 0; }
int ajustes_tamanho_min_gb(void) { return 0; }
int badges_fonte_hdr_marca(uint64_t m) { (void)m; return 0; }
uint64_t badges_bit(const char *s) { (void)s; return 0; }
uint64_t badges_detectar(const char *s) { (void)s; return 0; }
uint64_t streamfit_agora_ms(void) { return 0; }
void streamfit_foto(StreamfitFoto *s, uint64_t ms) { (void)ms; memset(s, 0, sizeof *s); }
StreamfitClasse streamfit_classificar(const StreamfitFoto *f, const char *u,
    uint64_t b, double d, StreamfitResultado *s) {
  (void)f; (void)u; (void)b; (void)d; (void)s; return 0;
}
#ifdef TROCA_FONTE_APP
static int primeiraLista;
#endif
int ajustes_fonte_primeira(void) {
#ifdef TROCA_FONTE_APP
  return primeiraLista; // Zero: mesma política da matriz troca_fonte.
#else
  return !loteParcial;
#endif
}
int ajustes_fonte_idioma_audio(void) { return 0; }
int stream_primeira_boa(int n) { (void)n; assert(!"job inicial fora deste teste"); return -1; }
int stream_canal_primeira_viva(int n) { (void)n; return -1; }
void player_episodio_atual(int *t, int *e) { *t = *e = 0; }
const char *player_linha_episodio(void) { return ""; }
int cat_id_stream(int i, int t, int e, char *s, unsigned n) { (void)i; (void)t; (void)e; (void)s; (void)n; return 0; }
void player_fechar_mini(void) { }
int player_aberto(void) { return 1; }
int player_mini_ativo(void) { return 0; }
int player_quer_sair(void) { return voltar; }
int player_pausa_pessoa(void) { return 0; }
int rede_saude_offline(void) { return 0; }
void redesonda_passo(unsigned agora) { (void)agora; }
const char *player_id_canal(void) { return ""; }
#ifndef TROCA_FONTE_APP
static int entregas, erros, prazos, destinoEsperado = 2;
void player_definir_fonte(const char *u) {
  char esperado[64];
  snprintf(esperado, sizeof esperado, "https://exemplo.invalid/%d", destinoEsperado);
  assert(stream_atual() == destinoEsperado && !strcmp(u, esperado));
  entregas++;
}
#endif
void player_definir_retomada_fonte(double seconds) { (void)seconds; }
int addons_consulta_atual(const AddonsConsulta *query) { (void)query; return 1; }
int addons_consulta_consultar(const AddonsConsulta *query, const char *id, const char *tipo,
                              int fios, int (*cancelado)(void *), void *ctx, void *saida) {
  foraDoCenario(__func__);
}
void addons_consulta_liberar(AddonsConsulta *query) { (void)query; }
void player_inicio_conferencia(int pendente) { conferindo = pendente; }
void player_inicio_decisao(int parcial) { assert(parcial == buscaParcial); }
void player_definir_tentativa(int i, int n) { (void)i; (void)n; }
static int metadados;
void video_definir_dv(int d) { (void)d; metadados++; }
void video_definir_cabecalhos(const char *c) { (void)c; metadados++; }
void video_definir_mp4(int m) { (void)m; metadados++; }
static int vencerDuranteEntrega, testarListaNext;
static void vencerPedido(void) {
  if (mudouIdentidade) perfis_invalidar_sessao();
  else perfis_invalidar_token();
}
void marco(const char *s) {
  if (vencerAoDecidir && !strcmp(s, "fonte: escolha antes do ultimo addon")) {
    vencerAoDecidir = 0;
    vencerPedido();
  }
  if (vencerDuranteEntrega &&
      !strcmp(s, testarListaNext ? "nenhuma fonte serve" : "fonte escolhida")) {
    // O registro real pode aguardar o mutex ou a gravacao do arquivo.
    vencerDuranteEntrega = 0;
    vencerPedido();
  }
}
const char *i18n(const char *s) { return s; }
int addons_busca_parcial(void) { return buscaParcial; }
void addons_drenar(void) { }
int addons_origem_extra_ativa(void) { return 0; }
unsigned addons_parcial_rev(void) { return 1; }
int servidores_casamento_ativo(void) { return 0; }
AddEstado addons_estado(void) { return buscaParcial ? ADD_BUSCANDO : ADD_PRONTO; }
int addons_busca_incompleta(void) { return 0; }
int addons_faltam(char *nomes, unsigned n) { if (n) *nomes = 0; return buscaParcial; }
int addons_faltam_decisivos(void) { return buscaParcial; }
unsigned addons_busca_ms(void) { return 500; }
void addons_definir_espera_decisao(int ms) { (void)ms; }
int addons_pendente_grupo_min(int (*f)(const char *, int, void *), void *u) { (void)f; (void)u; return 0; }
int addons_pendente_antes_f(int idx, int (*f)(const char *, int, void *), void *u) { (void)idx; (void)f; (void)u; return 0; }
int fonteregra_grupo_pendente(const FonteRegraCfg *c, const char *nome, int plugin) { (void)c; (void)nome; (void)plugin; return 0; }
int addons_pendente_nome(const char *nome) { (void)nome; return 0; }
int ajustes_fonte_prazo_ms(void) { return 0; }
Uint32 player_aberto_ha_ms(void) { return 500; }
const FontePref *fontepref_do_titulo(const char *id) { (void)id; return NULL; }
const FontePref *fontepref_memoria(const char *id) { (void)id; return NULL; }
int fontepref_binge_tocando(const char *id) { (void)id; return -1; }
int fontepref_tocando_de(const char *id, char *prov, unsigned n, char *binge, unsigned m) {
  (void)id; (void)prov; (void)n; (void)binge; (void)m; return 0;
}
int debrid_recusa(char *s, unsigned n) { (void)s; (void)n; return 0; }
int debrid_sem_plano_novo(void) { return 0; }
int debrid_sem_plano(void) { return 0; }
int debrid_aviso_expiracao(int servico, DebridStatusConta *out) { return 0; }
int debrid_fora_de_cache(void) { return 0; }
const char *debrid_sem_plano_frase(int m) { (void)m; return ""; }
void player_toast_ex(const char *s, Uint32 ms, const char *i, int t) { (void)s; (void)ms; (void)i; (void)t; }
#ifndef TROCA_FONTE_APP
void player_erro_fonte(void) { erros++; }
void player_erro_fonte_motivo(const char *s, const char *d) {
  (void)d;
  erros++;
  if (s && !strcmp(s, "A fonte não respondeu a tempo.")) prazos++;
}
#endif
int addons_motivo_vazio(char *s, unsigned n) { snprintf(s, n, "vazio"); return 1; }
int addons_motivo_vazio_dica(char *s, unsigned n, const char **dica) {
  *dica = NULL;
  return addons_motivo_vazio(s, n);
}
int ajustes_livetv_proxy(void) { return 0; }
int proxyts_disponivel(void) { return 0; }
int proxyts_candidata(const char *u, int m) { (void)u; (void)m; return 0; }
void proxyts_definir_cabecalhos(const char *s) { (void)s; }
int xtream_e_id(const char *s) { (void)s; return 0; }
int stalker_e_id(const char *s) { (void)s; return 0; }
int stalker_resolver(const char *s, char *u, unsigned n) { (void)s; (void)u; (void)n; return 0; }
int player_indice(void) { return -1; }
static const CatItem *filmeTeste;
const CatItem *cat_item(int i) { (void)i; return filmeTeste; }
int detail_indice(void) { return -1; }
#ifndef TROCA_FONTE_APP
void player_voltar_a_esperar(void) { paradas++; }
#endif
PlrRecuperacao player_recuperacao_automatica(void) { return (PlrRecuperacao){0}; }
void player_recuperacao_restaurar(PlrRecuperacao estado) { (void)estado; }
// 98a847766 (26/10): fontes esgotadas num VOD abrem a folha para a pessoa escolher.
static int folhaAberta;
void stream_folha_abrir(void) { folhaAberta++; }
void stream_folha_nome(const char *s) { (void)s; }
void stream_folha_canal(int c) { (void)c; }
void stream_folha_item(int i) { (void)i; }
#ifndef TROCA_FONTE_APP
int stream_falha_verificar(FonteFalhaSessao *sessao, unsigned lista, int escolhida,
                          int (*cancelado)(void *), void *ctx,
                          int *indice, int *servico, char *url, unsigned tam) {
  (void)sessao; (void)lista; (void)escolhida; (void)cancelado; (void)ctx;
  (void)indice; (void)servico; (void)url; (void)tam;
  if (loteParcial && fontefalha_ativa()) return FONTEFALHA_FIM;
  assert(!"politica desligada nao pode substituir o worker legado");
  return FONTEFALHA_FIM;
}
int stream_falha_verificar_pedido(FonteFalhaSessao *sessao, unsigned lista, int escolhida,
                                  int (*cancelado)(void *), void *ctx,
                                  int *indice, int *servico, char *url, unsigned tam, int origemCurta) {
  (void)origemCurta;
  return stream_falha_verificar(sessao, lista, escolhida, cancelado, ctx, indice, servico, url, tam);
}
#endif
AddonModo addonmodo_get(uint64_t id) { (void)id; return AM_AUTO; }
int addonmodo_permite(uint64_t id, int direto, int debrid, int p2p) {
  (void)id; (void)direto; (void)debrid; (void)p2p; return 1;
}
int addons_consultar_sessao(const char *id, const char *tipo, const char *base,
                            int fios, int (*cancelado)(void *), void *ctx,
                            Stream **out, uint64_t sessao) {
  (void)id; (void)tipo; (void)base; (void)fios; (void)cancelado; (void)ctx;
  (void)sessao; if (out) *out = NULL; return 0;
}
const char *guia_canal_origem(void) { return ""; }
const char *guia_canal_tipo(void) { return "channel"; }
int guia_variantes(const char *id, GuiaVariante *out, int max) {
  (void)id; (void)out; (void)max; return 0;
}
void audioesc_fonte_binge(const char *binge) { (void)binge; }
int juntos_precarregando(void) { return 0; }
void juntos_preferir_reserva(void) { }
int juntosui_escolhendo_filme(void) { return 0; }
int ajustes_fonte_escopo(void) { return 0; }
int ajustes_fonte_regex_modo(void) { return 0; }
int ajustes_fonte_usar_outros(void) { return 0; }
int ajustes_buffer_preset(void) { return 0; }
int ajustes_cache_seek_mb(void) { return 0; }
int ajustes_fonte_conferir_varias(void) { return 0; }
int ajustes_fonte_ordem_uso(void) { return 0; }
int ajustes_fonte_precarregar(void) { return 0; }
int ajustes_fonte_preparar(void) { return 0; }
int ajustes_fonte_tocar_conferindo(void) { return 0; }
int ajustes_livetv_resolucao(void) { return 0; }
const char *ajustes_p2p_url(void) { return ""; }
int detail_aberto(void) { return 0; }
int detail_ep_foco(int *t, int *e) { (void)t; (void)e; return 0; }
int stalker_resolver_sessao(const char *s, char *u, unsigned n, uint64_t sessao) {
  (void)s; (void)u; (void)n; (void)sessao; return 0;
}
const char *sessao_usuario(void) { return "conta"; }
void sensesofa_reavaliar(void) {}
void debrid_contexto_capturar(DebridContexto *c) { if (c) memset(c, 0, sizeof *c); }
void debrid_contexto_entrar(const DebridContexto *c) { (void)c; }
void debrid_contexto_sair(void) {}
int debrid_servico_disponivel(int s) { (void)s; return 0; }
int debrid_resolver_servico_cache(int s, const char *h, int f, char *u,
                                  unsigned n, int *fora) {
  (void)s; (void)h; (void)f; (void)u; (void)n; (void)fora;
  return 0;
}
char *rede_baixar_medido_controle(const char *u, int s, const char *const *c,
                                  const RedeControle *ct, RedeMedida *m) {
  (void)u; (void)s; (void)c; (void)ct; if (m) memset(m, 0, sizeof *m); return NULL;
}
unsigned fonteregra_versao(void) { return 0; }
int fonteregra_no_escopo(const FonteRegraCfg *c, int plugin) { (void)c; (void)plugin; return 1; }
int fonteregra_ordem_n(void) { return 0; }
int fonteregra_ordem_rank(const char *nome) { (void)nome; return FR_ORDEM_SEM; }
int fonteregra_regex_estado(void) { return 0; }
int fonteregra_ativa(const FonteRegraCfg *c) { (void)c; return 0; }
int fonteregra_n(int plugin) { (void)plugin; return 0; }
int fonteparalela_prefixo(const int *fila, int nf, int max,
                          int (*pronta)(int, void *), void *u) {
  int k = 0;
  while (k < nf && k < max && pronta(fila[k], u)) k++;
  return k;
}
int fonteparalela_soltando(const int *fila, int nf, int kk,
                           int (*v)(int, void *), void (*f)(int, void *),
                           void *u, int *tocadas, unsigned prazoMs,
                           void (*soltar)(void *)) {
  (void)kk; (void)prazoMs;
  int r = fonteauto_primeira(fila, nf, v, f, u, tocadas);
  if (soltar) soltar(u);
  return r;
}

int fonteparalela_soltando_prio_foto(const int *fila, int nf, int kk, FonteVerificar v,
                                FonteFalhou f, void *u, int *tocadas, unsigned prazoMs,
                                void (*soltar)(void *), FontePrio prio, void *prioU,
                                FonteParalelaFoto *foto) {
  (void)prio; (void)prioU;
  if (foto) *foto = (FonteParalelaFoto){0};
  return fonteparalela_soltando(fila, nf, kk, v, f, u, tocadas, prazoMs, soltar);
}

#ifndef TROCA_FONTE_APP
static void aguardarWorker(void) {
  for (int i = 0; i < 2000 && atomic_load(&fonteJob.estado) != FJOB_DONE; i++) usleep(1000);
  assert(atomic_load(&fonteJob.estado) == FJOB_DONE);
}
static void concluirWorker(void) {
  aguardarWorker();
  processarFonteJob();
}

static Uint32 agora = 1000;
Uint32 relogioApp(void) { return agora; }

static void trocaCurta(const char *caso) {
  int inferior = !strcmp(caso, "inferior"), substituir = !strcmp(caso, "substituida");
  int normal = !strncmp(caso, "normal", 6);
  int aoRecolher = strstr(caso, "-resposta") != NULL;
  int aoEntregar = strstr(caso, "-entrega") != NULL;
  int noMarco = strstr(caso, "-marco") != NULL;
  // O token novo da mesma conta nao encerra a troca. Outro dono encerra.
  int token = strstr(caso, "-token") != NULL;
  mudouIdentidade = !token;
  int vencido = !token && (aoRecolher || aoEntregar || noMarco);
  int aceitar = !substituir && !vencido;
  assert(!aceitar || normal || inferior || token || !strcmp(caso, "equivalente"));
  // A primeira sonda falha. A inferior nunca é sondada e passa a vez.
  // No controle de prazo normal nenhuma comprova áudio e faixa equivalentes.
  destinoEsperado = inferior ? 3 : 2;
  prepararOrcamento(1);
  ling_local_audio("pt");
  Stream *lista = calloc(4, sizeof *lista);
  assert(lista);
  for (int i = 0; i < 4; i++) {
    strcpy(lista[i].provedor, "Addon");
    snprintf(lista[i].url, sizeof lista[i].url, "https://exemplo.invalid/%d", i);
    lista[i].fileIdx = -1;
    lista[i].altura = inferior && i == 2 ? 720 : 1080;
    strcpy(lista[i].rotulo, normal ? "Obra" : "Obra Theatrical SDR");
    strcpy(lista[i].audioIdiomas, normal ? "" : "pt");
  }
  stream_definir_lista(lista, 4);
  stream_definir_atual(0);
  fonteVODAutomatica = fonteVODTentativas = 1;
  fonteVODDesde = agora;
  agora += 15000;
  tentarProximaFonteVOD();
  assert(!timeouts && !fioFonteVivo && !trocaCurtaPendente() && totalSondas() == 0);
  if (normal) {
    const Uint32 limites[] = {15001, 30000};
    for (int i = 0; i < 2; i++) {
      agora = fonteVODDesde + limites[i];
      tentarProximaFonteVOD();
      assert(!timeouts && !fioFonteVivo && !entregas && !folhaAberta);
      assert(stream_atual() == 0 && totalSondas() == 0);
    }
  }
  agora++;
  tentarProximaFonteVOD();
  // No prazo curto a original continua abrindo. Ainda não houve falha.
  assert(timeouts == normal && trocaCurtaPendente() == !normal && fioFonteVivo);
  aguardarWorker();
  uint64_t identidade = perfis_identidade_geracao();
  if (aoRecolher) vencerPedido();
  processarFonteJob();
  assert(!fioFonteVivo && fonteJob.resultado == destinoEsperado && fonteJob.conferidas == 2);
  assert(totalSondas() == 2 && !entregas && stream_atual() == 0);
  assert(stream_item(1)->conferencia == FA_RUIM && stream_item(destinoEsperado)->conferencia == FA_OK);
  if (inferior) assert(stream_item(2)->conferencia == FA_NADA);
  if (noMarco) {
    assert(aguardandoFonte == 2 && fonteEscolhida == 2 && !erros);
    vencerDuranteEntrega = 1;
    if (vencido) {
      consumirFonte();
      assert(!vencerDuranteEntrega);
    }
  }
  if (aoEntregar) {
    assert(aguardandoFonte == 2 && fonteEscolhida == 2 && !erros);
    vencerPedido();
  }
  if (token) assert(perfis_identidade_atual(identidade));
  if (vencido) {
    assert(!perfis_identidade_atual(identidade) && !perfis_sessao_atual(fonteJob.sessaoPerfil));
    consumirFonte(); processarFonteJob(); tentarProximaFonteVOD(); consumirFonte();
    assert(!aguardandoFonte && fonteEscolhida == -1 && !trocaCurtaPendente());
    assert(!fioFonteVivo && !fontePendenteTipo && !fonteVODAutomatica);
    assert(erros == 1 && !folhaAberta && !entregas && !metadados && !prazos);
    assert(stream_atual() == 0 && totalSondas() == 2 && fonteVODTentativas == (aoRecolher ? 1 : 2));
    free(lista); stream_definir_lista(NULL, 0);
    printf("fontesmortas: PASS (sessao vencida, %s)\n", caso);
    return;
  }
  assert(aguardandoFonte == 2 && fonteEscolhida == destinoEsperado && trocaCurtaPendente() == !normal);
  if (substituir) {
    // Mesma origem, qualidade e índices. Só a geração deixou de valer.
    stream_definir_lista(lista, 4);
    stream_definir_atual(0);
    assert(stream_lista_geracao() != fonteCurtaLista);
  }
  free(lista);
  consumirFonte();
  assert(!aguardandoFonte && !trocaCurtaPendente() && !fioFonteVivo && !fontePendenteTipo);
  assert(entregas == aceitar && folhaAberta == !aceitar && erros == !aceitar && prazos == !aceitar);
  assert(metadados == 3 * aceitar && timeouts == (aceitar || normal));
  assert(fonteEscolhida == (aceitar ? destinoEsperado : -1) && stream_atual() == (aceitar ? destinoEsperado : 0));
  assert(fonteVODTentativas == (aceitar ? 3 : 0) && totalSondas() == 2);
  assert(stream_automatico_disponivel(3));
  stream_definir_lista(NULL, 0);
  printf("fontesmortas: PASS (prazo de abertura, %s)\n", caso);
}

static void antecipadaNoMarco(const char *caso) {
  prepararOrcamento(1);
  stream_definir_atual(0);
  antAberta = fonteEscolhida = 0;
  fa_publicar(fa_nova_rodada(), 0, stream_lista_geracao());
  fonteRespostaOrigem = origemPedidoFonte();
  aguardandoFonte = 2;
  fonteVODDesde = agora;
  temRespostaVOD = fonteVODAutomatica = fonteVODTentativas = 1;
  antecipadaTocou = strcmp(caso, "antecipada-abrindo") != 0;
  mudouIdentidade = !strcmp(caso, "antecipada-perfil");
  int manter = !mudouIdentidade; // tocando ou ainda abrindo
  vencerDuranteEntrega = conferindo = 1;
  consumirFonte();
  assert(!vencerDuranteEntrega && !aguardandoFonte && antAberta == -1);
  assert(conferindo == !manter); // a fonte mantida encerra a conferencia
  assert(!entregas && metadados == 3 * manter && !folhaAberta && !fioFonteVivo);
  assert(paradas == !manter && erros == !manter);
  assert(nMotivos == !manter && (manter || motivos[0] == PM_FALHA));
  assert(fonteVODAutomatica == manter && fonteVODTentativas == manter);
  stream_definir_lista(NULL, 0);
  printf("fontesmortas: PASS (%s)\n", caso);
}

// Simula a recusa de um Next pendente no despacho e usa o consumidor real.
static void nextLista(const char *caso) {
  prepararOrcamento(1);
  OrigemPedidoFonte origem = origemPedidoFonte();
  prepararOrcamento(1);
  assert(origem.lista != stream_lista_geracao());
  stream_definir_atual(0);
  fonteNextManualIdx = 1;
  aguardandoFonte = 2;
  fonteEscolhida = -2;
  assert(!validarOrigemVOD(origem));
  assert(fonteEscolhida == -1 && aguardandoFonte == 2 && !folhaAberta);
  int mesma = !strcmp(caso, "next-lista-mesma");
  if (!strcmp(caso, "next-lista-perfil")) perfis_invalidar_sessao();
  else if (!mesma) testarListaNext = mudouIdentidade = vencerDuranteEntrega = 1;
  consumirFonte(); consumirFonte();
  assert(!vencerDuranteEntrega && !aguardandoFonte && fonteNextManualIdx == -1);
  assert(!fioFonteVivo && !fontePendenteTipo && !entregas && !metadados && !totalSondas());
  assert(folhaAberta == mesma && erros == !mesma);
  assert(mesma || (falhaVODOrientada && stream_atual() == 0));
  stream_definir_lista(NULL, 0);
  printf("fontesmortas: PASS (%s)\n", caso);
}

// Uma busca, dois lotes: as duas primeiras fontes falham e a terceira so chega
// depois. Entre eles nao ha worker, mas o pedido continua sendo o mesmo.
static void parcial(const char *caso) {
#define CASO(nome) (!strcmp(caso, "parcial-" nome))
  int token = CASO("token"), perfil = CASO("perfil"), noMarco = CASO("marco");
  int sair = CASO("voltar") || CASO("novo-pedido"), novo = CASO("novo-pedido");
  int republicada = CASO("republicada"), primeira = CASO("primeira");
  int politica = CASO("politica"), fim = CASO("fim") || politica;
  int vencido = perfil || noMarco;
  mudouIdentidade = !token;
  int entregar = token || CASO("valida") || novo || republicada || primeira;
#undef CASO
  assert(vencido || sair || fim || entregar);
  loteParcial = buscaParcial = 1;
  prepararOrcamento(2);
  Stream *lista = calloc(3, sizeof *lista);
  assert(lista);
  for (int i = 0; i < 3; i++) lista[i] = *stream_item(i);
  stream_definir_lista(lista, 2);
  unsigned geracao = stream_lista_geracao();
  aguardandoFonte = 1;
  // Sem lote anterior nao ha origem: a primeira escolha usa a sessao corrente.
  if (primeira) perfis_invalidar_token();
  processarBusca();
  assert(fioFonteVivo && fonteJob.tipo == FJOB_ADDON);
  concluirWorker();
  assert(fonteEscolhida == -1 && !fioFonteVivo && totalSondas() == 2);
  consumirFonte();
  assert(aguardandoFonte == 1 && fonteParcial && autoEsperaN == 2 && !erros && !entregas);
  // Quadro sem crescimento: a espera so sobrevive enquanto o pedido vale.
  if (token) perfis_invalidar_token();
  if (perfil) {
    // addons.c esvazia a lista da busca cuja conta ou perfil mudou.
    perfis_invalidar_sessao();
    stream_definir_lista(NULL, 0);
  }
  voltar = sair;
  vencerAoDecidir = noMarco;
  cancelarFonteSeSaiu(); processarFonteJob(); processarBusca(); consumirFonte();
  assert(!fioFonteVivo && !entregas && totalSondas() == 2);
  assert(aguardandoFonte == !(perfil || sair) && erros == perfil);
  if (novo) {
    // Outro Play, ja em outra sessao, sobre a mesma lista ainda incompleta.
    voltar = 0;
    perfis_invalidar_token();
    assert(!fonteParcial && !autoEsperaN);
    aguardandoFonte = 1;
  }
  if (republicada) {
    // progRepublicar: a mesma busca devolve a lista com outra geracao.
    prepararOrcamento(2);
    stream_definir_lista(NULL, 0);
    stream_lista_acrescentar(lista, 2, 0);
    assert(geracao != stream_lista_geracao());
  }
  uint64_t origem = fonteParcialOrigem.perfil;
  // A politica ligada durante a espera decide quando a busca termina.
  if (politica) {
    fontefalha_dir(getenv("NUVIO_DADOS"));
    assert(fontefalha_definir_addons(1) && fontefalha_ativa());
  }
  if (fim) buscaParcial = 0;
  else stream_lista_acrescentar(lista + 2, 1, 1);
  free(lista);
  assert(republicada || perfil || geracao == stream_lista_geracao());
  cancelarFonteSeSaiu(); processarFonteJob(); processarBusca();
  assert(fioFonteVivo == (entregar || fim));
  assert(!fim || (fonteJob.sessaoPerfil == origem && fonteJob.listaGeracao == geracao));
  assert(!politica || fonteJob.tipo == FJOB_FALHA);
  if (fioFonteVivo) concluirWorker();
  consumirFonte(); processarBusca(); consumirFonte();
  assert(!vencerAoDecidir && !fioFonteVivo && !fontePendenteTipo);
  assert(!aguardandoFonte && !fonteParcial && !autoEsperaN);
  assert(entregas == entregar && metadados == 3 * entregar);
  // Lista esgotada: o cartao de sempre e a folha, uma vez cada.
  assert(folhaAberta == fim && erros == (vencido || fim));
  // A lista republicada perde as exclusoes: a contagem recomeca nela.
  assert(totalSondas() == 2 + entregar);
  stream_definir_lista(NULL, 0);
  printf("fontesmortas: PASS (entre lotes, %s)\n", caso);
}

int main(int argc, char **argv) {
  if (argc > 1 && !strcmp(argv[1], "qualidade")) {
    prepararOrcamento(1);
    Stream l[3] = {0};
    for (int i = 0; i < 3; i++) {
      strcpy(l[i].provedor, "Addon");
      snprintf(l[i].url, sizeof l[i].url, "https://exemplo.invalid/%d", i);
      l[i].altura = i == 2 ? 720 : 2160;
    }
    stream_definir_lista(l, 3);
    stream_definir_atual(0);
    assert(stream_automatico_excluir(0));
    fonteVODAutomatica = fonteVODTentativas = 1;
    fonteEscolhida = stream_verificar_proxima_vod(0, 2, NULL);
    // A 4K equivalente falhou na sonda. A 720p toca em vez do erro e da folha.
    assert(fonteEscolhida == 2 && totalSondas() == 2);
    aguardandoFonte = 2;
    consumirFonte();
    assert(!fioFonteVivo && !folhaAberta && !erros && entregas == 1);
    assert(stream_atual() == 2 && totalSondas() == 2);
    stream_definir_lista(NULL, 0);
    puts("fontesmortas: PASS (falha real desce para a qualidade seguinte)");
    return 0;
  }
  if (argc > 1 && !strncmp(argv[1], "parcial-", 8)) { parcial(argv[1]); return 0; }
  if (argc > 1 && !strncmp(argv[1], "next-lista-", 11)) { nextLista(argv[1]); return 0; }
  if (argc > 1 && !strncmp(argv[1], "antecipada-", 11)) { antecipadaNoMarco(argv[1]); return 0; }
  assert(!fontefalha_ativa());
  if (argc > 1 && strcmp(argv[1], "sucesso")) { trocaCurta(argv[1]); return 0; }
  int sucesso = argc > 1;
  prepararOrcamento(sucesso ? 2 : 3);
  // Primeira sonda falha; app.c tem duas reposicoes no mesmo orcamento.
  fonteEscolhida = stream_verificar_proxima_vod(-1, 1, NULL);
  aguardandoFonte = 2;
  consumirFonte();
  for (int rodada = 0; rodada < 3 && fioFonteVivo; rodada++) {
    concluirWorker();
    consumirFonte();
  }
  assert(totalSondas() == 3 && "limite total tres permitiu a quarta sonda");
  if (sucesso) {
    assert(fonteEscolhida == 2 && fonteVODTentativas == 3);
  } else assert(fonteEscolhida == -1 && "quarta candidata escolhida fora do orcamento");
  assert(entregas == sucesso);
  assert(folhaAberta == (sucesso ? 0 : 1) && "a folha so abre, uma vez, quando nada serviu");
  assert(stream_automatico_disponivel(3));
  stream_definir_lista(NULL, 0);
  puts("fontesmortas: PASS (worker e consumidor reais, tres sondas, quarta intocada)");
}
#endif
