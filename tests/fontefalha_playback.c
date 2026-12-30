// Exercise the production app worker mailbox and playback guards. Only player,
// network and UI boundaries are mocked; the failover session is the real policy.
#define _GNU_SOURCE
#define SDL_MAIN_HANDLED
#include <pthread.h>
static int fake_create(pthread_t *, const pthread_attr_t *, void *(*)(void *), void *);
static int fake_join(pthread_t, void **);
#define pthread_create fake_create
#define pthread_join fake_join
#include "../src/app.c"
#include "stub_m3u.h"
#undef pthread_create
#undef pthread_join
#include <assert.h>
static int conexaoUnica;
int xtream_url_limitada(const char *url) { (void)url; return conexaoUnica; }

static int poucaMemoria, errosGenericos, semResposta;
long memlog_livre_mb(void) { return poucaMemoria ? 30 : 1024; }
int memlog_pode_reabrir(long (*livre)(void), void (*aliviar)(void)) { (void)livre; (void)aliviar; return !poucaMemoria; }
void tex_aliviar(void) {}
void txt_aliviar(void) {}
void mkvass_parar(void) {}
void assrender_aliviar(void) {}
void memlog_devolver(void) {}

static Uint32 agora;
static unsigned lista = 41;
static Stream fontes[3];
static int reservaSense;
static int aberto, mini, sair, carregando, pronto, falhou, playerFalhou;
static int reconectando, tocou, dv, bufferMs, proximaSemPerda;
static int aprovarSonda, previsoes, revalidacoes, coletaParcial;
static int origemVerificada, errosPrazo;
static double posicao, bufferFim;
static int paradas, retomadas, aberturas, aplicacoes, legadas, mortas, irmas;
static int avisosRecuperacao;
static char ultimaUrl[128];
static PlrRecuperacao esperaTV;
static int tentativaN, tentativaT, evento, eventoRetomada, eventoParada;
static double retomada;
static double alvoPendente = -1.0;
double player_retomada_fonte_pendente(void) { return alvoPendente; }
static void *(*worker)(void *);
static void *workerArg;
static FonteFalhaConfig configuracao;
static int workerEsperar, workerEscolhida;
#ifdef FONTEFALHA_PLAYBACK_ISOLADO
#include "fontefalha_playback_stubs.h"
#endif

static int fake_create(pthread_t *t, const pthread_attr_t *attr,
                       void *(*fn)(void *), void *arg) {
  (void)attr; assert(!worker); *t = (pthread_t)1; worker = fn; workerArg = arg; return 0;
}
static int fake_join(pthread_t t, void **ret) {
  (void)t; (void)ret; assert(!worker && "UI only joins after worker completion"); return 0;
}
static void concluirWorker(void) {
  assert(worker); void *(*fn)(void *) = worker; void *arg = workerArg;
  worker = NULL; workerArg = NULL; fn(arg);
}

Uint32 SDL_GetTicks(void) { return agora; }
int player_aberto(void) { return aberto; }
int player_mini_ativo(void) { return mini; }
int player_quer_sair(void) { return sair; }
const char *player_id_canal(void) { return ""; }
const char *player_tipo_canal(void) { return ""; }
int player_carregando(void) { return carregando; }
int player_fonte_falhou(void) { return playerFalhou; }
PlrRecuperacao player_recuperacao_automatica(void) {
  plr_recuperacao_esperar(&esperaTV, agora, bufferMs);
  return esperaTV;
}
void player_recuperacao_restaurar(PlrRecuperacao estado) { esperaTV = estado; }
void player_voltar_a_esperar(void) {
  paradas++; eventoParada = ++evento; posicao = 0.0; pronto = 0; carregando = 1;
}
void player_definir_retomada_fonte(double p) {
  retomadas++; retomada = p; eventoRetomada = ++evento;
}
void player_definir_fonte(const char *url) {
  snprintf(ultimaUrl, sizeof ultimaUrl, "%s", url ? url : "");
  aberturas++;
}
void player_definir_tentativa(int n, int t) { tentativaN = n; tentativaT = t; }
void player_toast(const char *txt, unsigned ms) {
  assert(txt && ms);
  avisosRecuperacao++;
}
void player_toast_ex(const char *t, unsigned ms, const char *ic, int tom) { (void)ic; (void)tom; player_toast(t, ms); }
void player_erro_fonte(void) { errosGenericos++; }
void player_erro_fonte_motivo(const char *titulo, const char *subtitulo) {
  (void)subtitulo;
  if (titulo && !strcmp(titulo, "A fonte não respondeu a tempo.")) errosPrazo++;
}
void player_fechar_mini(void) { mini = 0; }
int video_falhou(void) { return falhou; }
int video_reconectando(void) { return reconectando; }
int video_pronto(void) { return pronto; }
int video_fonte_tocou(void) { return tocou; }
int video_dv_ativo(void) { return dv; }
unsigned video_bufferando_ms(void) { return (unsigned)bufferMs; }
double video_pos(void) { return posicao; }
double video_buffer_fim(void) { return bufferFim; }
const char *video_url_atual(void) { return ""; }
#ifndef I613_APP
const char *video_erro_texto(void) { return "fixture playback error"; }
#endif
int stream_atual(void) { return 0; }
unsigned stream_lista_geracao(void) { return lista; }
unsigned stream_lista_revisao(void) { return lista; }
int stream_n(void) { return reservaSense ? 3 : 2; }
const Stream *stream_item(int i) { return i >= 0 && i < stream_n() ? &fontes[i] : NULL; }
int stream_proxima_sem_perda(int i) {
  assert(!fonteFalha && i == 0); previsoes++; return proximaSemPerda;
}
int stream_falha_proxima_sem_perda(const FonteFalhaSessao *s, unsigned ger) {
  assert(s && s == fonteFalha && ger == lista && ger == fonteFalhaLista);
  previsoes++; return !coletaParcial && proximaSemPerda;
}
int stream_troca_sem_perda(unsigned ger, int atual, int destino) {
  assert(atual == 0);
  revalidacoes++;
  return ger == lista && destino == 1 && aprovarSonda;
}
void stream_vod_falhou(int i) { (void)i; mortas++; }
int stream_automatico_excluir(int i) { (void)i; mortas++; return 1; }
int stream_automatico_excluir_irmas(int i) { (void)i; irmas++; return 1; }
int stream_proxima_vod(int i) { (void)i; legadas++; return 1; }
int ajustes_fonte_repor(void) { return 2; }
int debrid_servico_disponivel(int servico) { return servico == 0 || servico == 1; }
const char *i18n(const char *s) { return s; }
void marco(const char *s) { (void)s; }
uint64_t badges_bit(const char *s) { (void)s; return 0; }
int player_indice(void) { return 0; }
void player_episodio_atual(int *t, int *e) { *t = *e = 0; }
#ifndef I613_APP
AddonsConsulta *addons_consulta_capturar(void) { return NULL; }
int addons_consulta_atual(const AddonsConsulta *c) { (void)c; return 0; }
void addons_consulta_liberar(AddonsConsulta *c) { (void)c; }
int stream_vod_renovar(const AddonsConsulta *c, const char *id, const char *tipo,
                       int i, unsigned g, int (*cancelado)(void *), void *ctx, Stream *s) {
  (void)c; (void)id; (void)tipo; (void)i; (void)g; (void)cancelado; (void)ctx; (void)s;
  assert(!"legacy failover must not renew VOD implicitly"); return 0;
}
int stream_vod_renovada_aplicar(int i, unsigned g, const Stream *s, uint64_t sessao) {
  (void)i; (void)g; (void)s; (void)sessao; return 0;
}
void video_definir_cabecalhos(const char *s) { (void)s; }
const CatItem *cat_item(int i) { (void)i; return NULL; }
#endif
int cat_id_stream(int i, int t, int e, char *url, unsigned n) {
  (void)i; (void)t; (void)e; (void)n; url[0] = 0; return 0;
}
void stream_definir_lista(const Stream *s, int n) { (void)s; (void)n; assert(!"VOD policy must not replace list"); }
#ifndef I613_APP
void stream_definir_atual(int i) { (void)i; assert(!"VOD consumer opens in the later UI phase"); }
#endif
void stream_definir_atual_automatico(int i) { stream_definir_atual(i); }
int stream_automatico_disponivel(int i) { (void)i; return 1; }
Uint32 stream_idade_ms(void) { return 0; }
int stalker_resolver(const char *id, char *url, unsigned n) {
  (void)id; (void)url; (void)n; assert(!"VOD policy must not dispatch Stalker"); return 0;
}
int stream_canal_primeira_viva(int n) { (void)n; assert(!"VOD policy must not dispatch channel"); return -1; }
int stream_canal_prazo_longo(int i) { (void)i; return 0; }
int stream_automatico_canal(void) { assert(!"VOD policy must not dispatch channel"); return -1; }
int stream_primeira_boa(int n) { (void)n; legadas++; assert(!"VOD policy must bypass legacy selection"); return -1; }
int stream_primeira_boa_sessao(int n, uint64_t sessao) {
  (void)sessao; return stream_primeira_boa(n);
}
int stream_filtro_permite(const Stream *s) { (void)s; return 1; }
void stream_filtro_dados(const Stream *s, FonteFiltroDados *dados) {
  *dados = s ? s->filtro : (FonteFiltroDados){0};
}
int stream_verificar_proxima_vod(int i, int n, int *conferidas) {
  (void)i; (void)n; legadas++; *conferidas = 1; return reservaSense || semResposta ? -1 : 1;
}
int stream_verificar_proxima_vod_pedido(int i, int n, int *conferidas, uint64_t sessao,
                                       unsigned geracao, int curta, int (*cancelado)(void *), void *ctx) {
  assert(cancelado && ctx);
  if (cancelado(ctx)) { *conferidas = 0; return -1; }
  origemVerificada = curta ? i : -1;
  assert(sessao == 1);
  if (geracao != lista) { *conferidas = 0; return -1; }
  return stream_verificar_proxima_vod(i, n, conferidas);
}
int stream_canal_primeira_viva_sessao(int n, uint64_t sessao) {
  (void)sessao; return stream_canal_primeira_viva(n);
}
int stalker_resolver_sessao(const char *id, char *url, unsigned n, uint64_t sessao) {
  (void)sessao; return stalker_resolver(id, url, n);
}
static uint64_t perfilAtual = 1;
uint64_t perfis_sessao_geracao(void) { return perfilAtual; }
int perfis_sessao_atual(uint64_t geracao) { return geracao == perfilAtual; }
int perfis_sessao_travar(uint64_t geracao) { return geracao == perfilAtual; }
void perfis_sessao_destravar(void) {}
int perfis_ativo(void) { return 1; }
const char *sessao_usuario(void) { return ""; }
void debrid_contexto_capturar(DebridContexto *c) { if (c) memset(c, 0, sizeof *c); }
void debrid_contexto_entrar(const DebridContexto *c) { (void)c; }
void debrid_contexto_sair(void) {}
void debrid_dica_fonte(const char *h, int i, const char *a, const char *f) { (void)h; (void)i; (void)a; (void)f; }
unsigned fonteregra_versao(void) { return 0; }
int detail_aberto(void) { return 0; }
int detail_indice(void) { return 0; }
int detail_ep_foco(int *t, int *e) { if (t) *t = 0; if (e) *e = 0; return 0; }
int stream_lista_do_alvo(const char *id) { (void)id; return 1; }
int ajustes_fonte_preparar(void) { return 0; }
int ajustes_fonte_ocultar(int regra) { (void)regra; return 0; }
int ajustes_fonte_idioma_audio(void) { return 0; }
int ajustes_fonte_precarregar(void) { return 0; }
int ajustes_fonte_manual(void) { return 0; }
int ajustes_fonte_primeira(void) { return 0; }
int ajustes_fonte_escopo(void) { return 0; }
int ajustes_fonte_regex_modo(void) { return 0; }
int ajustes_fonte_usar_outros(void) { return 0; }
int ajustes_fonte_ordem_uso(void) { return 0; }
int ajustes_fonte_prioridade(void) { return 0; }
int ajustes_fonte_hdr(void) { return 0; }
int ajustes_fonte_conferir_varias(void) { return 0; }
int ajustes_fonte_tocar_conferindo(void) { return 0; }
int ajustes_dolby_vision(void) { return 0; }
int ajustes_dv_mkv(void) { return 0; }
int ajustes_dolby_atmos(void) { return 0; }
int ajustes_tamanho_min_gb(void) { return 0; }
int ajustes_tamanho_max_gb(void) { return 0; }
int ajustes_buffer_preset(void) { return 0; }
int ajustes_cache_seek_mb(void) { return 0; }
const char *ajustes_qualidade(void) { return ""; }
int rede_url_final_tipo(const char *url, int seg, const char *const *cab,
                        char *fim, unsigned tam, int *status,
                        char *mime, unsigned mimeTam, long *corpo) {
  (void)url; (void)seg; (void)cab; (void)fim; (void)tam; (void)status;
  (void)mime; (void)mimeTam; (void)corpo; assert(!"fixture error is not a connection-probe error"); return 0;
}

// Simulated network worker asks the real policy for its next route, consumes a
// distinct link, and publishes only its private cloned session.
int stream_falha_verificar(FonteFalhaSessao *s, unsigned ger, int escolhida,
                          int (*cancelado)(void *), void *ctx,
                          int *idx, int *serv, char *url, unsigned n) {
  workerEscolhida = escolhida; *idx = *serv = -1; url[0] = 0;
  if (cancelado(ctx) || ger != lista) return FONTEFALHA_FIM;
  if (workerEsperar) return FONTEFALHA_ESPERAR;
  FonteFalhaCandidata c[2] = {{0}};
  for (int i = 0; i < 2; i++) {
    c[i].indice = i; c[i].nativa = 1; c[i].ordemAddon = 0;
    strcpy(c[i].addon, "addon-a"); c[i].identidade = i ? "hash-b:0" : "hash-a:0";
  }
  FonteFalhaRota r;
  int estado = fontefalha_proxima(s, c, 2, 1, &r);
  if (estado != FONTEFALHA_PROXIMA) return estado;
  assert(fontefalha_tentar(s, &c[r.candidata], r.servico));
  if (semResposta) return FONTEFALHA_FIM;
  snprintf(url, n, "https://resolved.invalid/%d/%d.mp4", r.servico, r.indice);
  assert(fontefalha_url_registrar(s, url)); *idx = r.indice; *serv = r.servico;
  return estado;
}
int stream_falha_verificar_pedido(FonteFalhaSessao *s, unsigned ger, int escolhida,
                                 int (*cancelado)(void *), void *ctx,
                                 int *idx, int *serv, char *url, unsigned n, int origemCurta) {
  origemVerificada = origemCurta;
  return stream_falha_verificar(s, ger, escolhida, cancelado, ctx, idx, serv, url, n);
}
int stream_falha_aplicar_sessao(int idx, unsigned ger, int serv, const char *url, uint64_t sessao) {
  (void)sessao; return stream_falha_aplicar(idx, ger, serv, url);
}
int stream_falha_renovar(int indice, unsigned ger, int servico,
                         int (*cancelado)(void *), void *ctx, char *url, unsigned tam) {
  (void)indice; (void)ger; (void)servico; (void)cancelado; (void)ctx; (void)tam;
  if (url) url[0] = 0;
  return 0;
}
int stream_falha_aplicar(int idx, unsigned ger, int serv, const char *url) {
  assert(ger == lista); assert(idx >= 0 && idx < 2); assert(url && *url);
  aplicacoes++; memmove(fontes[idx].url, url, strlen(url) + 1);
  fontes[idx].debridServico = serv + 1; return 1;
}
void stream_falha_identidade(const Stream *s, char *dst, unsigned tam) {
  assert(s == &fontes[0] || s == &fontes[1]);
  snprintf(dst, tam, "%s", s == &fontes[0] ? "hash-a:0" : "hash-b:0");
}

int stream_falha_semear_manual(FonteFalhaSessao *sessao, int indice, unsigned ger, const char *url) {
  assert(ger == lista && indice == 0 && fontes[0].debridServico == 1);
  FonteFalhaCandidata c = { .indice = 0, .nativa = 1, .identidade = "hash-a:0" };
  strcpy(c.addon, "addon-a");
  return fontefalha_semear(sessao, &c, 0, url);
}

static int falhasAntesDeParar;
void player_inicio_falha(void) {
  if (!paradas) falhasAntesDeParar++;
}
static void resetar(void) {
  perfilAtual = 1;
  errosGenericos = poucaMemoria = semResposta = conexaoUnica = 0;
  falhasAntesDeParar = 0;
  assert(!worker && !fioFonteVivo);
  limparFonteVOD(); memset(&fonteJob, 0, sizeof fonteJob); limparFontePendente();
  fonteEscolhida = -2; fontePedidoGeracao = novaGeracaoFonte(); aguardandoFonte = 0;
  aberto = pronto = 1; mini = sair = carregando = falhou = playerFalhou = 0;
  reconectando = tocou = dv = bufferMs = proximaSemPerda = 0;
  aprovarSonda = previsoes = revalidacoes = coletaParcial = errosPrazo = 0;
  origemVerificada = -2;
  esperaTV = (PlrRecuperacao){0}; avisosRecuperacao = 0;
  posicao = bufferFim = 0.0; agora = 1001;
  alvoPendente = -1.0;
  paradas = retomadas = aberturas = aplicacoes = legadas = mortas = irmas = 0;
  evento = eventoRetomada = eventoParada = tentativaN = tentativaT = workerEsperar = 0;
  workerEscolhida = -1;
  memset(fontes, 0, sizeof fontes);
  for (int i = 0; i < 2; i++) { fontes[i].fileIdx = 0; strcpy(fontes[i].addonChave, "addon-a"); }
  strcpy(fontes[0].infoHash, "hash-a"); strcpy(fontes[1].infoHash, "hash-b");
  strcpy(fontes[0].url, "https://resolved.invalid/first.mp4");
  memset(&configuracao, 0, sizeof configuracao);
  configuracao.provedores = 1; configuracao.nAddons = 1;
  strcpy(configuracao.addon[0].chave, "addon-a"); configuracao.addon[0].limite = 3;
  for (int i = 0; i < 4; i++) { configuracao.ordem[i] = i; configuracao.limites[i] = 2; }
  fonteFalha = fontefalha_sessao_nova(&configuracao, 3, -1); assert(fonteFalha);
  FonteFalhaCandidata c = { .indice = 0, .nativa = 1, .identidade = "hash-a:0" };
  strcpy(c.addon, "addon-a");
  assert(fontefalha_semear(fonteFalha, &c, 0, fontes[0].url));
  fontefalha_marcar_aberta(fonteFalha);
  fonteFalhaLista = lista; fonteVODAutomatica = 1; fonteVODDesde = 1000;
  // Exhaust the legacy fallback count deliberately: the independent policy
  // still has routes, and must never call the legacy selector or blacklist.
  fonteVODTentativas = 99;
}

static void erroRetomaAntesDeParar(void) {
  resetar(); posicao = 123.5; guardarPosicaoFonteFalha(); falhou = 1;
  esperaTV.tocou = 1;
  tentarProximaFonteVOD();
  assert(esperaTV.ativa && !avisosRecuperacao);
  assert(paradas == 1 && retomadas == 1 && retomada == 123.5);
  assert(falhasAntesDeParar == 1);
  assert(eventoRetomada < eventoParada && posicao == 0.0);
  assert(aguardandoFonte == 2 && fonteJob.tipo == FJOB_FALHA && worker);
  assert(!aberturas && !mortas && !irmas && !legadas);
  assert(fontefalha_tentativas(fonteFalha) == 1);
  concluirWorker(); processarFonteJob();
  assert(!fioFonteVivo && fonteJob.falha == NULL && fonteEscolhida == 1);
  assert(aplicacoes == 1 && fontefalha_tentativas(fonteFalha) == 2);
  assert(fonteVODTentativas == 99 && !aberturas);
}
static void ultimoQuadroSobreviveAoBackendZerado(void) {
  resetar(); posicao = 234.25; guardarPosicaoFonteFalha();
  playerFalhou = 1; posicao = 0.0; guardarPosicaoFonteFalha();
  assert(fonteFalhaPos == 234.25);
  tentarProximaFonteVOD(); assert(retomadas == 1 && retomada == 234.25);
  concluirWorker(); processarFonteJob();
}
static void seekParaInicioRetomaZero(void) {
  resetar(); posicao = 100.0; guardarPosicaoFonteFalha(); assert(fonteFalhaPos == 100.0);
  posicao = 0.0; guardarPosicaoFonteFalha(); assert(fonteFalhaPos == 0.0);
  falhou = 1; tentarProximaFonteVOD();
  assert(retomadas == 1 && retomada == 0.0 && eventoRetomada < eventoParada);
  concluirWorker(); processarFonteJob();
}
static void amostrasInvalidasNaoSubstituemQuadro(void) {
  resetar(); posicao = 100.0; guardarPosicaoFonteFalha();
  const double invalidas[] = {-1.0, NAN, INFINITY};
  for (unsigned i = 0; i < sizeof invalidas / sizeof invalidas[0]; i++) {
    posicao = invalidas[i]; guardarPosicaoFonteFalha(); assert(fonteFalhaPos == 100.0);
    alvoPendente = invalidas[i];
    assert(posicaoRecuperacaoVOD(0.0, 1) == 100.0);
    assert(posicaoRecuperacaoVOD(120.0, 0) == 120.0);
    alvoPendente = -1.0;
  }
  pronto = 0; posicao = 0.0; guardarPosicaoFonteFalha(); assert(fonteFalhaPos == 100.0);
}
static void prazoDeAbertura(void) {
  resetar(); carregando = 1; pronto = 0; agora = 32001;
  tentarProximaFonteVOD(); assert(paradas == 1 && !retomadas && worker);
  concluirWorker(); processarFonteJob();
}
static void sinaisQueNaoTrocamFonte(void) {
  for (int caso = 0; caso < 6; caso++) {
    resetar();
    if (caso == 0) bufferMs = 120000;                 // mid-play stall/buffer
    if (caso == 1) { falhou = 1; reconectando = 1; } // same-URL recovery owns error
    if (caso == 2) { falhou = 1; sair = 1; }         // explicit Back/Stop
    if (caso == 3) { falhou = 1; aberto = 0; }       // player already closed
    if (caso == 4) { carregando = 1; tocou = 1; agora = 120000; } // track reload
    if (caso == 5) { carregando = 1; dv = 1; agora = 120000; }    // DV backend owns open
    tentarProximaFonteVOD();
    assert(!worker && !paradas && !retomadas && !aplicacoes);
    assert(!falhasAntesDeParar);
    assert(fontefalha_tentativas(fonteFalha) == 1 && !mortas && !irmas && !legadas);
  }
}
static void respostaObsoletaNaoGastaSessaoAtual(void) {
  for (int caso = 0; caso < 5; caso++) {
    resetar(); falhou = 1; tentarProximaFonteVOD(); assert(worker);
    concluirWorker();
    assert(fontefalha_tentativas(fonteJob.falha) == 2);
    FonteFalhaSessao *viva = fonteFalha;
    if (caso == 0) novaGeracaoFonte(); // cancelled request
    if (caso == 1) lista++;           // replaced stream list
    if (caso == 2) sair = 1;          // explicit Stop/Back
    if (caso == 3) aberto = 0;        // playback closed before completion
    if (caso == 4) fonteJob.sessaoPerfil++; // account refreshed, player still waiting
    processarFonteJob();
    assert(!fioFonteVivo && !fonteJob.falha && !aplicacoes && !aberturas);
    assert(fonteFalha == viva);
    assert(fontefalha_tentativas(fonteFalha) == 1 && fonteVODTentativas == 99);
    if (caso == 1 || caso == 4) assert(fonteEscolhida == -1 && !fonteFalhaEsperando);
  }
}
static void cancelarNaoPublicaWorker(void) {
  for (int miniAtivo = 0; miniAtivo < 2; miniAtivo++) {
    resetar(); falhou = 1; tentarProximaFonteVOD(); assert(worker);
    unsigned antes = atomic_load(&stalkerGeracao);
    aberto = 0; mini = miniAtivo; sair = 1; cancelarFonteSeSaiu();
    assert(atomic_load(&stalkerGeracao) == antes + 1);
    assert(!fonteFalha && aguardandoFonte == 0 && !fonteVODAutomatica);
    concluirWorker(); processarFonteJob();
    assert(!fonteJob.falha && !aplicacoes && !aberturas && fonteEscolhida == -1);
  }
}
static void pedidoNovoEsperaSlotSemHerdarOrcamento(void) {
  resetar(); falhou = 1; tentarProximaFonteVOD(); concluirWorker();
  assert(fontefalha_tentativas(fonteJob.falha) == 2);
  fontefalha_sessao_liberar(fonteFalha);
  fonteFalha = fontefalha_sessao_nova(&configuracao, 3, 1); assert(fonteFalha);
  fonteFalhaManual = 1;
  assert(pedirProximaFonteVOD(0, 0));
  assert(fontePendenteTipo == FJOB_FALHA && !worker);
  processarFonteJob(); // Reject old DONE clone, then give its slot to latest request.
  assert(worker && fioFonteVivo && fontePendenteTipo == FJOB_NONE);
  assert(!aplicacoes && fonteEscolhida == -2 && fontefalha_tentativas(fonteFalha) == 0);
  concluirWorker(); processarFonteJob();
  assert(aplicacoes == 1 && fonteEscolhida == 1 && fontefalha_tentativas(fonteFalha) == 1);
  assert(!aberturas && !legadas);
}
static void listaParcialPreservaEspera(void) {
  resetar(); falhou = 1; workerEsperar = 1; tentarProximaFonteVOD();
  assert(!esperaTV.ativa && avisosRecuperacao == 1); // primeira abertura
  concluirWorker(); processarFonteJob();
  assert(fonteFalhaEsperando && fonteEscolhida == -2 && aguardandoFonte == 2);
  assert(!aplicacoes && !aberturas && fontefalha_tentativas(fonteFalha) == 1);
}
static void escolhaManualContaPrimeiroLink(void) {
  resetar(); limparFonteVOD();
  assert(stream_falha_aplicar(0, lista, 0, "https://resolved.invalid/first.mp4"));
  assert(!fontefalha_ativa());
  assert(!armarPoliticaFonteAberta(0, 1, fontes[0].url));
  assert(fontefalha_definir_provedores(1));
  assert(armarPoliticaFonteAberta(0, 1, fontes[0].url));
  assert(fonteVODAutomatica && fonteVODTentativas == 1 && fonteFalhaManual == 0);
  assert(fontefalha_tentativas(fonteFalha) == 1 && fontes[0].debridServico == 1);
  assert(aplicacoes == 1 && !paradas && !aberturas && !worker);
  // The link already opened by manual resolution is consumed once; failure
  // advances to another distinct route instead of reopening that first URL.
  falhou = 1; tentarProximaFonteVOD(); concluirWorker(); processarFonteJob();
  assert(fonteEscolhida == 1 && fontefalha_tentativas(fonteFalha) == 2);
  assert(!strcmp(fontes[0].url, "https://resolved.invalid/first.mp4"));
  // Ordinary manual selection uses the enabled policy worker too, preserving
  // the explicitly selected source as first and enabling later failover.
  resetar();
  assert(iniciarPoliticaFonte(1, 1)); assert(fontefalha_tentativas(fonteFalha) == 0);
  aguardandoFonte = 2;
  assert(pedirFonteJob(FJOB_FALHA, fontePedidoGeracao, NULL, 0) == 0);
  concluirWorker(); processarFonteJob();
  assert(workerEscolhida == 1 && fonteEscolhida == 1 && aplicacoes == 1);
  assert(fontefalha_tentativas(fonteFalha) == 1 && !aberturas && !legadas);
  assert(fontefalha_definir_provedores(0));
}
static void retomadaSemPoliticaComDecoderZerado(void) {
  resetar(); fontefalha_sessao_liberar(fonteFalha); fonteFalha = NULL;
  fonteVODTentativas = 1; tocou = 1;
  esperaTV.tocou = 1;
  posicao = 1122.5; guardarPosicaoFonteFalha();
  posicao = 0.0; falhou = 1;
  tentarProximaFonteVOD();
  assert(retomadas == 1 && retomada == 1122.5 && eventoRetomada < eventoParada);
  assert(aberturas == 1 && !worker);
  assert(esperaTV.ativa && !avisosRecuperacao);
  agora += 899u;
  // O backend ja esta pronto, mas ainda nao confirmou o seek da reabertura.
  pronto = 1; falhou = 0; tocou = 0; alvoPendente = 1122.5;
  posicao = 0.0; guardarPosicaoFonteFalha(); assert(fonteFalhaPos == alvoPendente);
  posicao = 0.2; guardarPosicaoFonteFalha(); assert(fonteFalhaPos == alvoPendente);
  falhou = 1; tentarProximaFonteVOD(); alvoPendente = -1.0;
  assert(retomadas == 2 && retomada == 1122.5 && worker);
  assert(!avisosRecuperacao && !plr_recuperacao_mostrar(esperaTV, agora));
  assert(plr_recuperacao_mostrar(esperaTV, agora + 1u));
  concluirWorker(); processarFonteJob();
  assert(fonteEscolhida == 1);
}
static void cancelarTrocaComum(void) {
  for (int concluida = 0; concluida <= 1; concluida++) {
    resetar(); fontefalha_sessao_liberar(fonteFalha); fonteFalha = NULL;
    fonteVODTentativas = falhou = 1;
    tentarProximaFonteVOD();
    assert(worker && fonteJob.tipo == FJOB_PROXIMA_VOD && aguardandoFonte == 2);
    if (concluida) concluirWorker();
    int antes = legadas;
    sair = 1; cancelarFonteSeSaiu();
    assert(!aguardandoFonte && !fonteVODAutomatica && !fonteFalhaAutoHealMotivo);
    if (!concluida) concluirWorker();
    processarFonteJob();
    assert(!fioFonteVivo && fonteEscolhida == -1 && !aberturas && legadas == antes);
  }
  resetar(); fontefalha_sessao_liberar(fonteFalha); fonteFalha = NULL;
  fonteVODTentativas = falhou = 1;
  tentarProximaFonteVOD();
  aberto = 0; mini = 1; cancelarFonteSeSaiu();
  assert(aguardandoFonte == 2 && worker);
  concluirWorker(); processarFonteJob();
  assert(fonteEscolhida == 1 && !aberturas);
}
#ifdef FONTEFALHA_PLAYBACK_ISOLADO
static void prepararCurta(int politica) {
  resetar();
  if (!politica) {
    fontefalha_sessao_liberar(fonteFalha); fonteFalha = NULL;
    fonteVODTentativas = 1;
  }
  folhaParaTocar = 0;
  pronto = 0; proximaSemPerda = carregando = 1;
  agora = fonteVODDesde + 15001;
}
static void conferirOriginalMantida(int politica) {
  assert(!aguardandoFonte && fonteEscolhida == -1 && fonteVODAutomatica);
  assert(!worker && !fioFonteVivo && !fonteJob.falha && (!!fonteFalha == politica));
  assert(!trocaCurtaPendente() && !aplicacoes && !aberturas && !trocaSense);
  assert(!folhaParaTocar && !errosPrazo && !errosGenericos && !mortas);
  assert(!paradas && !avisosRecuperacao && !falhasAntesDeParar && fonteVODDesde == 1000);
  int feitas = previsoes;
  tentarProximaFonteVOD(); confirmarTrocaCurta();
  assert(!worker && previsoes == feitas && !folhaParaTocar && !paradas);
}
static void conferirPedidoVencido(void) {
  assert(!aguardandoFonte && fonteEscolhida == -1 && !fonteVODAutomatica);
  assert(!worker && !fioFonteVivo && !fonteJob.falha && !trocaCurtaPendente());
  assert(!aplicacoes && !aberturas && !trocaSense && !folhaParaTocar && !errosPrazo);
  tentarProximaFonteVOD(); confirmarTrocaCurta();
  assert(!worker && errosGenericos == 1 && !fonteFalhaEsperando);
}
static void validarAposSonda(void) {
  for (int politica = 0; politica <= 1; politica++) {
    for (int aceita = 0; aceita <= 1; aceita++) {
      prepararCurta(politica);
      agora--; tentarProximaFonteVOD();
      assert(!previsoes && !worker);
      agora++; tentarProximaFonteVOD();
      assert(previsoes == 1 && worker && trocaCurtaPendente());
      assert(!paradas && !mortas && !avisosRecuperacao && !falhasAntesDeParar);
      assert(fonteJob.tipo == (politica ? FJOB_FALHA : FJOB_PROXIMA_VOD));
      aprovarSonda = aceita;
      concluirWorker(); processarFonteJob();
      assert(revalidacoes == 1 && origemVerificada == 0 && !aplicacoes && !paradas);
      if (aceita) {
        assert(fonteEscolhida == 1 && !folhaParaTocar && !aberturas);
        confirmarTrocaCurta(); confirmarTrocaCurta();
        assert(revalidacoes == 2 && !trocaCurtaPendente() && !errosPrazo && fonteEscolhida == 1);
        assert(aplicacoes == politica && paradas == 1 && falhasAntesDeParar == 1);
      } else conferirOriginalMantida(politica);
    }
    // A resposta era válida, mas a original avançou ou a autorização mudou
    // entre a conclusão da verificação e a entrega ao player.
    for (int mudanca = 0; mudanca < 9; mudanca++) {
      prepararCurta(politica);
      tentarProximaFonteVOD(); aprovarSonda = 1;
      concluirWorker(); processarFonteJob();
      assert(trocaCurtaPendente() && fonteEscolhida == 1 && !aplicacoes);
      if (mudanca == 0) aprovarSonda = 0;
      if (mudanca == 1) lista++;
      if (mudanca == 2) perfilAtual++;
      if (mudanca == 3) novaGeracaoFonte();
      if (mudanca == 4) pronto = 1;
      if (mudanca == 5) bufferFim = 0.8;
      if (mudanca == 6) tocou = 1;
      if (mudanca == 7) reconectando = 1;
      if (mudanca == 8) dv = 1;
      confirmarTrocaCurta(); confirmarTrocaCurta();
      if (mudanca == 1 || mudanca == 2) conferirPedidoVencido();
      else conferirOriginalMantida(politica);
    }
    // Sem reserva comprovada, a fonte inicial conserva o prazo. A tentativa
    // feita não é devolvida ao orçamento da próxima verificação.
    prepararCurta(politica); tentarProximaFonteVOD();
    semResposta = 1; concluirWorker(); processarFonteJob();
    conferirOriginalMantida(politica);
    assert((politica ? fontefalha_tentativas(fonteFalha) : fonteVODTentativas) == 2);
    agora = fonteVODDesde + 30000; tentarProximaFonteVOD();
    assert(!worker && !paradas && !errosPrazo);
    agora++; semResposta = 0; tentarProximaFonteVOD();
    assert(worker && paradas == 1 && !trocaCurtaPendente());
    concluirWorker(); processarFonteJob();
    assert(origemVerificada == -1 && !errosPrazo);
    // O mesmo motivo de timeout com prazo normal continua seguindo a fila.
    prepararCurta(politica);
    proximaSemPerda = 0; agora = fonteVODDesde + 30000;
    tentarProximaFonteVOD(); assert(!worker);
    agora++; tentarProximaFonteVOD(); assert(worker);
    concluirWorker(); processarFonteJob();
    assert(!revalidacoes && !folhaParaTocar && fonteEscolhida == 1 && aplicacoes == politica);
    assert(origemVerificada == -1 && !errosPrazo);
    // A sessão venceu durante a chamada. O caminho comum também não pode
    // retornar à fila anterior com as credenciais do perfil novo.
    prepararCurta(politica); agora = fonteVODDesde + 30001;
    tentarProximaFonteVOD(); concluirWorker(); perfilAtual++;
    processarFonteJob(); conferirPedidoVencido();
    prepararCurta(politica); tentarProximaFonteVOD();
    concluirWorker(); lista++;
    processarFonteJob(); conferirPedidoVencido();

    // A imagem chega durante a rede. O cancelamento é enviado antes de
    // recolher o resultado e não inicia a segunda sonda.
    prepararCurta(politica); tentarProximaFonteVOD();
    assert(worker && !fonteJobCancelado(&fonteJob));
    tocou = 1; observarOrigemCurta();
    assert(fonteJobCancelado(&fonteJob));
    concluirWorker(); processarFonteJob();
    conferirOriginalMantida(politica);
    assert(!legadas && (politica ? fontefalha_tentativas(fonteFalha) : fonteVODTentativas) == 1);

    // Com a reserva já aprovada a origem pode falhar de fato. Verificar
    // a memória antes de publicar a nova URL ou iniciar outro pipeline.
    prepararCurta(politica); tentarProximaFonteVOD(); aprovarSonda = 1;
    concluirWorker(); processarFonteJob();
    falhou = poucaMemoria = 1;
    confirmarTrocaCurta();
    conferirPedidoVencido();

    // Conta de uma conexão. A sonda nunca concorre com a abertura atual.
    prepararCurta(politica); conexaoUnica = 1;
    tentarProximaFonteVOD();
    assert(!worker && !previsoes && !paradas);
    agora = fonteVODDesde + 30001; tentarProximaFonteVOD();
    assert(worker && paradas == 1 && !trocaCurtaPendente());
    concluirWorker(); processarFonteJob();
  }
  // Busca encerrada sem mudar o tamanho ou a revisao da lista.
  prepararCurta(1); coletaParcial = 1;
  tentarProximaFonteVOD(); tentarProximaFonteVOD();
  assert(!worker && previsoes == 1);
  coletaParcial = 0; tentarProximaFonteVOD();
  assert(worker && previsoes == 2);
  workerEsperar = 1; concluirWorker(); processarFonteJob();
  assert(fonteFalhaEsperando && trocaCurtaPendente() && !revalidacoes);
  workerEsperar = 0;
  retomarPoliticaFonte();
  assert(worker && !fonteFalhaEsperando);
  concluirWorker(); processarFonteJob(); conferirOriginalMantida(1);

  // Um novo perfil não herda a fila incompleta, nem no prazo normal.
  prepararCurta(1); agora = fonteVODDesde + 30001;
  tentarProximaFonteVOD(); workerEsperar = 1;
  concluirWorker(); processarFonteJob();
  assert(fonteFalhaEsperando && !trocaCurtaPendente());
  perfilAtual++; retomarPoliticaFonte();
  conferirPedidoVencido();

  // O slot ocupado so fica livre depois de a lista ser substituida.
  for (int politica = 0; politica <= 1; politica++) {
    prepararCurta(politica); tentarProximaFonteVOD(); concluirWorker();
    assert(pedirProximaFonteVOD(0, 2) && fontePendenteTipo);
    if (politica) perfilAtual++; else lista++;
    processarFonteJob(); conferirPedidoVencido();
  }

  // A recuperacao do mesmo arquivo ultrapassa 30 s sem autorizar perda.
  prepararCurta(1); agora = fonteVODDesde + 20000; recuperarInicial = 1;
  tentarProximaFonteVOD(); assert(tbRec.fase && !worker);
  agora += TB_REC_PRAZO_MS; vigiarTbRecuperar();
  assert(!tbRec.fase && tbRecForcarMotivo == 2);
  recuperarInicial = 0; tentarProximaFonteVOD();
  assert(worker && trocaCurtaPendente());
  concluirWorker(); processarFonteJob(); confirmarTrocaCurta();
  assert(!worker && !trocaCurtaPendente() && !fonteFalha && !aguardandoFonte);
  assert(!aplicacoes && !aberturas && !folhaParaTocar && !trocaSense && errosPrazo == 1);
}
static void iniciarRecuperacaoCurta(int resultado) {
  prepararCurta(1);
  assert(!tbRec.fase && !tbRecForcarMotivo);
  tbTentadosN = leiturasRec = cancelamentosRec = 0;
  ultimaUrl[0] = 0;
  recuperarInicial = 1; resultadoRec = resultado;
  tentarProximaFonteVOD();
  assert(tbRec.fase && !worker && fonteCurtaOrigem == 0);
}
static void recuperarApenasPedidoAtual(void) {
  // O proximo titulo pode abrir no mesmo quadro, com o mesmo indice e lista.
  // Nem um link novo nem a falha do pedido anterior pertencem a ele.
  for (int resultado = 1; resultado >= -1; resultado -= 2) {
    iniciarRecuperacaoCurta(resultado);
    resetar();
    FonteFalhaSessao *nova = fonteFalha;
    vigiarTbRecuperar();
    assert(!tbRec.fase && cancelamentosRec == 1 && !leiturasRec && !tbRecForcarMotivo);
    assert(!aberturas && !worker && !folhaParaTocar && !tbTentadosN);
    assert(fonteFalha == nova && fonteVODAutomatica && fonteVODDesde == 1000);
  }
  // Se a falha de A ja foi lida, o watchdog de B nao deve herdar o motivo.
  iniciarRecuperacaoCurta(-1);
  vigiarTbRecuperar();
  assert(!tbRec.fase && tbRecForcarMotivo == 2 && leiturasRec == 1);
  resetar(); vigiarTbRecuperar();
  assert(!tbRecForcarMotivo && !tbTentadosN && !cancelamentosRec && !aberturas);
  // Mesmo pedido, mas a lista mudou antes de o link recuperado chegar.
  iniciarRecuperacaoCurta(1);
  lista++;
  vigiarTbRecuperar();
  assert(!tbRec.fase && cancelamentosRec == 1 && !leiturasRec);
  conferirPedidoVencido();
  // O mesmo arquivo pode ter sido solicitado à mão ou após erro real.
  // Nenhum deles pode entregar um link depois de uma troca de perfil.
  for (int manual = 0; manual <= 1; manual++) {
    resetar(); tbTentadosN = leiturasRec = cancelamentosRec = 0;
    recuperarInicial = resultadoRec = 1;
    if (manual) assert(tbRecuperarComecar(1, "teste"));
    else { falhou = 1; tentarProximaFonteVOD(); }
    assert(tbRec.fase && !worker && fonteCurtaOrigem == -1);
    perfilAtual++; vigiarTbRecuperar();
    assert(!tbRec.fase && cancelamentosRec == 1 && !leiturasRec && !tbRecForcarMotivo);
    conferirPedidoVencido();
  }
  iniciarRecuperacaoCurta(-1);
  vigiarTbRecuperar(); poucaMemoria = 1;
  tentarProximaFonteVOD();
  assert(!worker && !aberturas && errosGenericos == 1 && !fonteVODAutomatica);
  // Na lista original, a recuperacao do proprio arquivo deve continuar abrindo.
  iniciarRecuperacaoCurta(1);
  vigiarTbRecuperar();
  assert(!tbRec.fase && !cancelamentosRec && leiturasRec == 1);
  assert(aberturas == 1 && fonteVODDesde == agora && fonteCurtaOrigem == -1);
  assert(!strcmp(ultimaUrl, "https://resolved.invalid/renovada.mp4"));
  vigiarTbRecuperar();
  assert(aberturas == 1 && !worker && !folhaParaTocar);
  recuperarInicial = resultadoRec = 0;
}
static void outraFonteRecusadaChegaAoSense(void) {
  resetar(); fontefalha_sessao_liberar(fonteFalha); fonteFalha = NULL;
  reservaSense = fonteVODTentativas = tocou = 1;
  posicao = 1122.5; guardarPosicaoFonteFalha();
  posicao = 0.0; falhou = 1;
  tentarProximaFonteVOD();       // A falhou e reabriu.
  tocou = 0; tentarProximaFonteVOD();
  assert(aguardandoFonte == 2 && worker && !trocaSense);
  concluirWorker();              // B foi recusada na verificacao.
  assert(!trocaSense);
  processarFonteJob();           // Sense selecionou C, de outro formato.
  assert(!aguardandoFonte && trocaSense == 2 && !folhaParaTocar);
  assert(farolPosicaoRetomada() == 1122.5);
  assert(farol_conserto_estado(&senseConserto) == FCS_OBSERVANDO);
  senseCancelarConserto(); reservaSense = 0;
}
#endif
static void autoplayPostOpenRetry(void) {
  resetar(); fontefalha_sessao_liberar(fonteFalha); fonteFalha = NULL;
  fonteVODTentativas = 1; tocou = 1; posicao = 42.0; falhou = 1;
  tentarProximaFonteVOD();
  assert(aberturas == 1 && paradas == 1 && retomada == 42.0);
  assert(!mortas && !irmas && !worker && fonteVODTentativas == 1);
  // Retry fails before another frame: the original post-open status survives.
  tocou = 0; falhou = 1;
  tentarProximaFonteVOD();
  assert(irmas == 0 && mortas == 1 && worker);
  concluirWorker(); processarFonteJob();
  assert(fonteEscolhida == 1 && fonteVODAutomatica);
}
int main(int argc, char **argv) {
  assert(argc == 2); fontefalha_dir(argv[1]); assert(!fontefalha_ativa());
  autoplayPostOpenRetry();
  retomadaSemPoliticaComDecoderZerado();
  cancelarTrocaComum();
  erroRetomaAntesDeParar(); ultimoQuadroSobreviveAoBackendZerado(); seekParaInicioRetomaZero();
  amostrasInvalidasNaoSubstituemQuadro(); prazoDeAbertura();
  sinaisQueNaoTrocamFonte(); respostaObsoletaNaoGastaSessaoAtual();
  cancelarNaoPublicaWorker(); pedidoNovoEsperaSlotSemHerdarOrcamento();
  listaParcialPreservaEspera(); escolhaManualContaPrimeiroLink();
#ifdef FONTEFALHA_PLAYBACK_ISOLADO
  validarAposSonda();
  recuperarApenasPedidoAtual();
  outraFonteRecusadaChegaAoSense();
#endif
  limparFonteVOD(); puts("fontefalha playback: trigger, resume and stale-worker regressions passed");
  return 0;
}
