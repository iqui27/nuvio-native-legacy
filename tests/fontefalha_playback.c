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

static int poucaMemoria, semResposta;
long memlog_livre_mb(void) { return poucaMemoria ? 30 : 1024; }
int memlog_pode_reabrir(long (*livre)(void), void (*aliviar)(void)) { (void)livre; (void)aliviar; return !poucaMemoria; }
void tex_aliviar(void) {}
void txt_aliviar(void) {}
void mkvass_parar(void) {}
void assrender_aliviar(void) {}
void memlog_devolver(void) {}

static Uint32 agora;
static unsigned lista = 41;
static int errosGenericos, vencerAoCapturar, vencerAoAplicar, vencerAoConferir;
static Stream fontes[3];
static int reservaSense, entradaTeste, vencerNaAntecipada;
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
static int semRede;
int rede_saude_offline(void) { return semRede; }
static int perguntasRede;
void redesonda_passo(unsigned t) { (void)t; perguntasRede++; }
int redesonda_origem(const char *b, char *d, unsigned n) { (void)b; if (n) d[0] = 0; return 0; }
void redesonda_extra(const char *o) { (void)o; }
int redesonda_extra_falhou(void) { return 0; }
int addons_n(void) { return 0; }
const char *addons_base(int i) { (void)i; return ""; }
static int pausado, pedidoDuracao, semAlternativa, bit4k;
int player_pausa_pessoa(void) { return pausado; }
int player_pediu_proxima_fonte(void) { int p = pedidoDuracao; pedidoDuracao = 0; return p; }
void player_duracao_sem_alternativa(void) { semAlternativa++; }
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
void player_inicio_motivo(PlayMotivo m) { (void)m; }
void player_inicio_folha(void) {}
static char ultimoAviso[96];
void player_toast(const char *txt, unsigned ms) {
  assert(txt && ms);
  snprintf(ultimoAviso, sizeof ultimoAviso, "%s", txt);
  avisosRecuperacao++;
}
void player_toast_ex(const char *t, unsigned ms, const char *ic, int tom) { (void)ic; (void)tom; player_toast(t, ms); }
void player_erro_fonte(void) { errosGenericos++; playerFalhou = 1; }
void player_erro_fonte_motivo(const char *titulo, const char *subtitulo) {
  (void)subtitulo;
  if (titulo && !strcmp(titulo, "A fonte não respondeu a tempo.")) errosPrazo++;
}
void player_fechar_mini(void) { mini = 0; }
static int ganchoSoToken;
// No meio de uma chamada: token novo da mesma conta ou outro dono.
static void vencerNoGancho(void) {
  if (ganchoSoToken) perfis_invalidar_token(); else perfis_invalidar_sessao();
}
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
  if (vencerAoConferir) { vencerNoGancho(); vencerAoConferir = 0; }
  return ger == lista && destino == 1 && aprovarSonda;
}
void stream_vod_falhou(int i) { (void)i; mortas++; }
int stream_automatico_excluir(int i) { (void)i; mortas++; return 1; }
static int recusadas, semProxima;
int stream_automatico_recusar_arquivo(int i, int sim) { (void)i; recusadas = sim; return 1; }
int stream_automatico_excluir_irmas(int i) { (void)i; irmas++; return 1; }
int stream_proxima_vod(int i) { (void)i; legadas++; return semProxima ? -1 : 1; }
static int trocaDesligada;
int ajustes_fonte_repor(void) { return trocaDesligada ? 0 : 2; }
int debrid_servico_disponivel(int servico) { return servico == 0 || servico == 1; }
int debrid_fora_de_cache(void) { return 0; }
const char *i18n(const char *s) { return s; }
void marco(const char *s) {
  if (vencerNaAntecipada && !strcmp(s, "fonte: tocando enquanto confere")) {
    vencerNaAntecipada = 0;
    vencerNoGancho();
  }
}
uint64_t badges_bit(const char *s) { return bit4k && !strcmp(s, "r-4k"); }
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
void stream_definir_atual(int i) {
  if (entradaTeste == FJOB_ADDON && antAberta == 0) {
    assert(i == 0 && aguardandoFonte == 2 && fonteEscolhida == -2);
    return;
  }
  assert(!"VOD consumer opens in the later UI phase");
}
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
  if (entradaTeste == FJOB_ADDON) { assert(perfis_fonte_atual(sessao) && fonteJob.listaGeracao == lista); return 1; }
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
  assert(perfis_fonte_atual(sessao));
  if (geracao != lista) { *conferidas = 0; return -1; }
  return stream_verificar_proxima_vod(i, n, conferidas);
}
int stream_canal_primeira_viva_sessao(int n, uint64_t sessao) {
  if (entradaTeste == FJOB_CANAL) { assert(perfis_fonte_atual(sessao)); return 1; }
  (void)sessao; return stream_canal_primeira_viva(n);
}
int stalker_resolver_sessao(const char *id, char *url, unsigned n, uint64_t sessao) {
  (void)sessao; return stalker_resolver(id, url, n);
}
#ifdef NV_PERFIL_SESSAO_FORTE
// O teste de playback usa a geracao real, inclusive na renovacao sem logout.
void sensesofa_reavaliar(void) {}
#else
// Outros executaveis incluem esta fixture sem o modulo de perfis.
static uint64_t perfilAtual = 1, identidadeAtual = 1;
uint64_t perfis_identidade_geracao(void) { return identidadeAtual; }
int perfis_identidade_atual(uint64_t geracao) { return geracao == identidadeAtual; }
void perfis_invalidar_sessao(void) { identidadeAtual++; perfilAtual++; }
void perfis_invalidar_token(void) { perfilAtual++; }
uint64_t perfis_sessao_geracao(void) { return perfilAtual; }
int perfis_sessao_atual(uint64_t geracao) { return geracao == perfilAtual; }
int perfis_sessao_travar(uint64_t geracao) { return geracao == perfilAtual; }
void perfis_sessao_destravar(void) {}
int perfis_ativo(void) { return 1; }
#endif
const char *sessao_usuario(void) { return ""; }
void debrid_contexto_capturar(DebridContexto *c) {
  if (vencerAoCapturar) { vencerNoGancho(); vencerAoCapturar = 0; }
  if (c) memset(c, 0, sizeof *c);
}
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
  assert(perfis_fonte_atual(sessao));
  if (vencerAoAplicar) { vencerNoGancho(); vencerAoAplicar = 0; }
  if (!perfis_fonte_travar(sessao)) return 0;
  int ok = stream_falha_aplicar(idx, ger, serv, url);
  perfis_sessao_destravar();
  return ok;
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
  poucaMemoria = semResposta = conexaoUnica = 0;
  recusadas = semProxima = semRede = pausado = pedidoDuracao = semAlternativa = bit4k = 0;
  falhasAntesDeParar = 0;
  assert(!worker && !fioFonteVivo);
  errosGenericos = vencerAoCapturar = vencerAoAplicar = vencerAoConferir = 0;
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
    if (caso == 0) { bufferMs = 120000; rotasRestantes = 0; } // travado e sem outra rota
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
// Travada além do prazo é falha real: segue para a rota seguinte, que pode ter
// qualidade menor. Antes do prazo, nada muda.
static void travadaLongaTrocaFonte(void) {
  resetar(); rotasRestantes = 1; posicao = 90.0; guardarPosicaoFonteFalha();
  agora += 1000;   // a negativa do cenário anterior vale por um segundo
  bufferMs = VOD_FONTE_BUFFER_MS;
  tentarProximaFonteVOD(); assert(!worker && !paradas);
  bufferMs++;
  tentarProximaFonteVOD();
  assert(worker && paradas == 1 && retomadas == 1 && retomada == 90.0);
  assert(fonteJob.tipo == FJOB_FALHA && !mortas && !irmas && !legadas);
  bufferMs = 0; concluirWorker(); processarFonteJob();
  assert(fonteEscolhida == 1 && aplicacoes == 1);
  // Sem rota o filme continua na mesma fonte e a lista é relida uma vez por segundo.
  resetar(); rotasRestantes = consultasRota = 0; bufferMs = 120000; agora = 50000;
  for (int quadro = 0; quadro < 120; quadro++, agora += 16) tentarProximaFonteVOD();
  assert(!worker && !paradas && consultasRota == 2);
  rotasRestantes = 1; agora += 1000;
  tentarProximaFonteVOD(); assert(worker && paradas == 1);
  bufferMs = 0; concluirWorker(); processarFonteJob();
}
// Android e TPK contam o primeiro buffer como travada: antes de a fonte abrir
// vale o prazo de abertura, 60 s num 4K.
static void primeiroBufferNaoEncurtaAbertura(void) {
  resetar(); rotasRestantes = 1; bit4k = 1; fontes[0].badges = 1;
  carregando = 1; pronto = 0; agora = fonteVODDesde + 50000; bufferMs = 50000;
  tentarProximaFonteVOD(); assert(!worker && !paradas);
  agora = fonteVODDesde + 60001; bufferMs = 60001;
  tentarProximaFonteVOD(); assert(worker && paradas == 1);
  bufferMs = 0; concluirWorker(); processarFonteJob();
}
// Pausar para o buffer encher não troca a fonte; ao voltar o prazo recomeça.
static void pausaNaoTrocaFonte(void) {
  resetar(); rotasRestantes = 1; agora = 200000; bufferMs = 10000; pausado = 1;
  for (int s = 0; s < 120; s++, agora += 1000, bufferMs += 1000) tentarProximaFonteVOD();
  pausado = 0;
  for (int s = 0; s < 30; s++, agora += 1000, bufferMs += 1000) tentarProximaFonteVOD();
  assert(!worker && !paradas);
  agora += 1000; tentarProximaFonteVOD(); assert(worker && paradas == 1);
  bufferMs = 0; concluirWorker(); processarFonteJob();
}
// A contagem do primeiro buffer não vale no quadro em que a fonte abre.
static void aberturaZeraContagemDaTravada(void) {
  resetar(); rotasRestantes = 1; bit4k = 1; fontes[0].badges = 1;
  carregando = 1; pronto = 0; agora = fonteVODDesde + 50000; bufferMs = 50000;
  tentarProximaFonteVOD(); assert(!worker && !paradas);
  carregando = 0; pronto = 1;
  for (int s = 0; s < 30; s++, agora += 1000, bufferMs += 1000) tentarProximaFonteVOD();
  assert(!worker && !paradas);
  agora += 1000; bufferMs += 1000; tentarProximaFonteVOD(); assert(worker && paradas == 1);
  bufferMs = 0; concluirWorker(); processarFonteJob();
}
// Sem internet nenhuma outra fonte ajuda; quando volta, a atual tem o prazo.
static void quedaDaInternetNaoTrocaFonte(void) {
  resetar(); rotasRestantes = 1; agora = 300000; bufferMs = 1000; semRede = 1;
  for (int s = 0; s < 120; s++, agora += 1000, bufferMs += 1000) tentarProximaFonteVOD();
  semRede = 0;
  for (int s = 0; s < 30; s++, agora += 1000, bufferMs += 1000) tentarProximaFonteVOD();
  assert(!worker && !paradas);
  agora += 1000; tentarProximaFonteVOD(); assert(worker && paradas == 1);
  bufferMs = 0; concluirWorker(); processarFonteJob();
  // Queda curta que acaba antes dos 30 s: o prazo também recomeça da volta.
  resetar(); rotasRestantes = 1; agora = 500000; bufferMs = 1000;
  for (int s = 1; s < 58; s++, agora += 1000, bufferMs += 1000) {
    semRede = s >= 5 && s < 29; tentarProximaFonteVOD();
  }
  assert(!worker && !paradas);
  for (int s = 0; s < 3; s++, agora += 1000, bufferMs += 1000) tentarProximaFonteVOD();
  assert(worker && paradas == 1);
  bufferMs = 0; concluirWorker(); processarFonteJob();
  // Quem pergunta pela internet e a propria travada: nem a parada curta, nem a
  // pausa da pessoa, nem o filme andando.
  resetar(); rotasRestantes = 1; agora = 700000; perguntasRede = 0;
  tentarProximaFonteVOD(); bufferMs = 4999; tentarProximaFonteVOD();
  bufferMs = 9000; pausado = 1; tentarProximaFonteVOD(); assert(!perguntasRede);
  pausado = 0; tentarProximaFonteVOD(); assert(perguntasRede == 1);
  bufferMs = 1; semRede = 1; tentarProximaFonteVOD(); assert(perguntasRede == 2 && !worker);
}
// Fim da contagem do aviso de duração: segue para a rota restante; sem rota o
// filme continua e o aviso volta.
static void outraObraTrocaFonte(void) {
  resetar(); rotasRestantes = 0; pedidoDuracao = 2;
  atenderPedidoProximaFonte();
  assert(semAlternativa == 1 && !worker && !paradas && !legadas);
  FonteFalhaCandidata mesmo = { .indice = 0, .nativa = 1, .identidade = "hash-a:0" };
  strcpy(mesmo.addon, "addon-a");
  FonteFalhaSessao *copia = fontefalha_sessao_clonar(fonteFalha);
  assert(copia && fontefalha_tentar(copia, &mesmo, 1));   // a recusa caiu
  fontefalha_sessao_liberar(copia);
  rotasRestantes = 1; pedidoDuracao = 2;
  atenderPedidoProximaFonte();
  assert(semAlternativa == 1 && worker && paradas == 1 && fonteJob.tipo == FJOB_FALHA);
  assert(tentativaN == 2 && !mortas && !legadas);
  assert(!fontefalha_tentar(fonteFalha, &mesmo, 1));   // o segundo debrid traria a mesma obra
  concluirWorker(); processarFonteJob();
  assert(fonteEscolhida == 1 && aplicacoes == 1);
  // Sem failover e sem outro arquivo: o aviso volta e nada sai do automático.
  resetar(); fontefalha_sessao_liberar(fonteFalha); fonteFalha = NULL;
  fonteVODTentativas = 1; semProxima = 1; recusadas = -1; pedidoDuracao = 2;
  atenderPedidoProximaFonte();
  assert(semAlternativa == 1 && !worker && !paradas && recusadas == 0 && legadas == 1);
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
static void pedidoNovoEsperaSlotSemHerdarOrcamento(int outroPerfil) {
  resetar(); falhou = 1; tentarProximaFonteVOD(); concluirWorker();
  assert(fontefalha_tentativas(fonteJob.falha) == 2);
  if (outroPerfil) { perfis_invalidar_sessao(); lista++; fonteFalhaLista = lista; }
  fontefalha_sessao_liberar(fonteFalha);
  fonteFalha = fontefalha_sessao_nova(&configuracao, 3, 1); assert(fonteFalha);
  FonteFalhaSessao *nova = fonteFalha;
  fonteFalhaManual = 1;
  assert(pedirProximaFonteVOD(0, 0));
  assert(fontePendenteTipo == FJOB_FALHA && !worker);
  processarFonteJob(); // Reject old DONE clone, then give its slot to latest request.
  assert(worker && fioFonteVivo && fontePendenteTipo == FJOB_NONE);
  assert(fonteJob.sessaoPerfil == perfis_sessao_geracao() && fonteJob.listaGeracao == lista);
  assert(fonteJob.geracao == fontePedidoGeracao && fonteFalha == nova && !errosGenericos);
  assert(!aplicacoes && fonteEscolhida == -2 && fontefalha_tentativas(fonteFalha) == 0);
  concluirWorker(); processarFonteJob();
  assert(aplicacoes == 1 && fonteEscolhida == 1 && fontefalha_tentativas(fonteFalha) == 1);
  assert(!aberturas && !legadas && !errosGenericos);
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
  esperarFolha = folhas = contextos = folhaParaTocar = guias = 0;
  orientarFalhaVOD(); // Sem erro ativo no inicio de cada reproducao.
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
static void conferirRecusa(void) {
  assert(!aguardandoFonte && fonteEscolhida == -1 && !fonteVODAutomatica);
  assert(!worker && !fioFonteVivo && !fonteFalha && !fonteJob.falha);
  assert(!trocaCurtaPendente() && !aplicacoes && !aberturas && !trocaSense);
  assert(folhaParaTocar && folhas == 1 && contextos == 1 && errosPrazo == 1);
  tentarProximaFonteVOD();
  assert(!worker && folhas == 1);
  esperarFolha = folhaParaTocar = folhas = contextos = 0;
}
static void conferirPedidoVencido(int erros) {
  assert(!aguardandoFonte && fonteEscolhida == -1 && !fonteVODAutomatica);
  assert(!fonteFalhaEsperando && !fonteFalhaAutoHealMotivo && !trocaCurtaPendente());
  assert(!fonteVODDesde && !fonteManualDesde && !fonteJob.falha && !fontePendenteTipo);
  assert(!worker && !fioFonteVivo && !aplicacoes && !aberturas);
  assert(!folhaParaTocar && !folhas && !contextos && !trocaSense && errosGenericos == erros);
  processarFonteJob(); tentarProximaFonteVOD();
  orientarFalhaVOD(); orientarFalhaVOD();
  assert(!worker && errosGenericos == erros && !guias);
}
#ifndef I613_APP
// A politica pode ser o primeiro pedido, sem uma fonte previa para substituir.
static void entradaPoliticaFria(void) {
  trocaSense = reservaSense = 0;
  assert(fontefalha_definir_provedores(1) && fontefalha_ativa());
  for (int vencer = 0; vencer < 2; ++vencer) {
    prepararCurta(1); limparFonteVOD();
    aguardandoFonte = 2; fonteEscolhida = -2;
    vencerAoCapturar = vencer;
    iniciarPoliticaAutomatica(-1, fontePedidoGeracao, NULL);
    assert(!vencerAoCapturar);
    if (vencer) {
      assert(!fonteFalha);
      conferirPedidoVencido(1);
      assert(falhaVODOrientada && !guias);
    } else {
      assert(worker && fonteFalha && fonteJob.tipo == FJOB_FALHA);
      concluirWorker(); processarFonteJob(); validarEntregaVOD();
      assert(fonteEscolhida == 0 && aplicacoes == 1 && !errosGenericos && !guias);
      assert(fontefalha_tentativas(fonteFalha) == 1);
    }
  }
  assert(fontefalha_definir_provedores(0));
  puts("entrada VOD: politica fria, sessao vencida sem guia e controle valido OK");
}
// Controle da entrada sem politica. O Next segue so a correspondencia manual.
static void pedirEntradaTeste(int tipo) {
  entradaTeste = tipo;
  fontePedidoGeracao = novaGeracaoFonte();
  limparFontePendente();
  aguardandoFonte = 2;
  fonteEscolhida = -2;
  fonteNextManualIdx = -1;
  if (tipo == FJOB_NEXT_MANUAL) (void)iniciarEscolhaManualNext(fontePedidoGeracao, 1);
  else if (pedirFonteJob(tipo, fontePedidoGeracao, NULL, 0) < 0 && aguardandoFonte == 2) {
    aguardandoFonte = 0;
    player_erro_fonte();
  }
}
static void iniciarEntradaTeste(int tipo) {
  prepararCurta(0);
  limparFonteVOD();
  fa_nova_rodada();
  pedirEntradaTeste(tipo);
  assert(worker && fioFonteVivo && fonteJob.tipo == tipo && !fonteFalha);
}
static void colherEntradaTeste(void) {
  processarFonteJob(); vigiarAntecipada(); validarEntregaVOD(); orientarFalhaVOD();
}
static void entradaVODSemPolitica(void) {
  trocaSense = reservaSense = 0;
  const int tipos[] = {FJOB_ADDON, FJOB_NEXT_MANUAL};
  for (int i = 0; i < 2; ++i) {
    int tipo = tipos[i];
    for (int quando = 0; quando < 3; ++quando) {
      iniciarEntradaTeste(tipo);
      if (quando == 0) perfis_invalidar_sessao();
      concluirWorker();
      if (quando == 1) perfis_invalidar_sessao();
      if (quando == 2) {
        processarFonteJob(); assert(fonteEscolhida == 1);
        perfis_invalidar_sessao();
      }
      colherEntradaTeste(); conferirPedidoVencido(1);
      assert(fonteNextManualIdx == -1);
    }
    prepararCurta(0); limparFonteVOD(); vencerAoCapturar = 1;
    pedirEntradaTeste(tipo); colherEntradaTeste(); conferirPedidoVencido(1);
    for (int quando = 0; quando < 3; ++quando) {
      iniciarEntradaTeste(tipo);
      if (quando != 0) concluirWorker();
      if (quando == 2) processarFonteJob();
      sair = 1; cancelarFonteSeSaiu();
      if (worker) concluirWorker();
      colherEntradaTeste(); conferirPedidoVencido(0);
    }
    // Uma publicacao tardia nunca autoriza o sucessor, mesmo na mesma lista.
    for (int mesma = 0; mesma < 2; ++mesma) {
      iniciarEntradaTeste(FJOB_ADDON);
      if (mesma) {
        entradaTeste = tipo; fonteNextManualIdx = i ? 1 : -1;
        assert(pedirFonteJob(tipo, fontePedidoGeracao, NULL, 0) == 1);
      } else pedirEntradaTeste(tipo);
      fa_publicar(fa_rodada_atual(), 0, lista);
      vigiarAntecipada(); assert(!aberturas);
      entradaTeste = FJOB_ADDON;
      concluirWorker(); processarFonteJob();
      entradaTeste = tipo; vigiarAntecipada();
      assert(worker && fonteEscolhida == -2 && !errosGenericos && !aberturas);
      concluirWorker(); colherEntradaTeste();
      assert(fonteEscolhida == 1 && !worker && !errosGenericos);
    }
    // Resposta velha, lista nova. So o sucessor deve usar o slot.
    iniciarEntradaTeste(tipos[!i]); concluirWorker();
    perfis_invalidar_sessao(); lista++;
    pedirEntradaTeste(tipo); assert(fontePendenteTipo == tipo);
    colherEntradaTeste();
    assert(worker && !errosGenericos && !guias && !folhas && fonteEscolhida == -2);
    assert(fonteJob.sessaoPerfil == perfis_sessao_geracao() && fonteJob.listaGeracao == lista);
    concluirWorker(); colherEntradaTeste();
    assert(fonteEscolhida == 1 && !worker && !errosGenericos);
    for (int modo = 0; modo < 3; ++modo) {
      iniciarEntradaTeste(tipo); concluirWorker(); pedirEntradaTeste(tipo);
      if (modo == 0) perfis_invalidar_sessao();
      if (modo == 1) vencerAoCapturar = 1;
      if (modo == 2) { sair = 1; cancelarFonteSeSaiu(); }
      colherEntradaTeste(); conferirPedidoVencido(modo != 2);
    }
    for (int troca = 0; troca < 3; ++troca) {
      iniciarEntradaTeste(tipo);
      if (!troca) lista++;
      concluirWorker();
      if (troca == 2) pedirEntradaTeste(tipo);
      if (troca) lista++;
      colherEntradaTeste();
      assert(!worker && !fioFonteVivo && !aberturas);
      if (!i) conferirPedidoVencido(1);
      else {
        assert(aguardandoFonte == 2 && fonteEscolhida == -1 && fonteNextManualIdx == 1);
        assert(!errosGenericos && !guias);
        esperarFolha = 1;
        assert(abrirFolhaManualSeNextFalhou(1) && folhas == 1);
        esperarFolha = folhaParaTocar = 0;
      }
    }
    iniciarEntradaTeste(tipo); aberto = 0; mini = 1;
    cancelarFonteSeSaiu(); concluirWorker(); colherEntradaTeste();
    assert(fonteEscolhida == 1 && !errosGenericos && !guias);
    iniciarEntradaTeste(tipo); fa_publicar(fa_rodada_atual(), 0, lista);
    perfis_invalidar_sessao(); vigiarAntecipada(); assert(!aberturas);
    concluirWorker(); colherEntradaTeste(); conferirPedidoVencido(1);
  }
  // A lista nova invalida a URL, mas a folha ainda pertence a sessao inicial.
  for (int pendente = 0; pendente < 2; ++pendente) {
    iniciarEntradaTeste(FJOB_NEXT_MANUAL); concluirWorker();
    if (pendente) pedirEntradaTeste(FJOB_NEXT_MANUAL);
    lista++; colherEntradaTeste();
    assert(!worker && !fioFonteVivo && aguardandoFonte == 2 && fonteEscolhida == -1);
    perfis_invalidar_sessao();
    validarEntregaVOD(); conferirPedidoVencido(1);
    assert(fonteNextManualIdx == -1);
  }
  iniciarEntradaTeste(FJOB_ADDON);
  fa_publicar(fa_rodada_atual(), 0, lista);
  vencerNaAntecipada = 1;
  vigiarAntecipada();
  assert(!vencerNaAntecipada && !aberturas && antAberta == -1);
  concluirWorker(); colherEntradaTeste(); conferirPedidoVencido(1);
  // A antecipada pertence a quem a abriu: outro dono ou outra lista a encerram,
  // mesmo tocando. A renovacao do token esta em tokenRenovadoContinua.
  for (int modo = 0; modo < 5; ++modo) {
    iniciarEntradaTeste(FJOB_ADDON);
    fa_publicar(fa_rodada_atual(), 0, lista);
    vigiarAntecipada();
    assert(antAberta == 0 && aberturas == 1 && fonteVODTentativas == 1);
    pronto = tocou = modo != 1;
    if (modo == 2) fa_concluir(fa_rodada_atual(), 0, 0);
    if (modo == 3) { concluirWorker(); processarFonteJob(); }
    if (modo == 4) lista++; else perfis_invalidar_sessao();
    if (worker) concluirWorker();
    colherEntradaTeste();
    assert(!worker && !aguardandoFonte && antAberta == -1 && aberturas == 1);
    assert(errosGenericos == 1 && paradas == 1 && fonteEscolhida == -1);
    assert(!guias && !folhas);
  }
  iniciarEntradaTeste(FJOB_CANAL); concluirWorker(); colherEntradaTeste();
  assert(!temRespostaVOD && !errosGenericos && fonteEscolhida == 1);
  entradaTeste = 0;
  puts("entrada VOD: addon, Next manual, antecipada, fila, cancelamento e canal OK");
}
#endif
static void sessaoVencidaNaTroca(void) {
  for (int politica = 0; politica <= 1; politica++) {
    for (int curta = 0; curta <= 1; curta++) {
      for (int depois = 0; depois <= 1; depois++) {
        prepararCurta(politica);
        if (!curta) agora = fonteVODDesde + 30001;
        aprovarSonda = 1;
        tentarProximaFonteVOD();
        assert(worker && trocaCurtaPendente() == curta && fonteJob.sessaoPerfil == perfis_sessao_geracao());
        assert(fonteJob.tipo == (politica ? FJOB_FALHA : FJOB_PROXIMA_VOD));
        FonteFalhaSessao *viva = fonteFalha;
        int tentativas = fonteVODTentativas;
        if (!depois) perfis_invalidar_sessao();
        concluirWorker();
        if (depois) { assert(fonteJob.resultado == 1); perfis_invalidar_sessao(); }
        processarFonteJob();
        conferirPedidoVencido(1);
        assert(fonteVODTentativas == tentativas && fonteFalha == viva);
        if (politica) assert(fontefalha_tentativas(fonteFalha) == 1);
      }
    }
  }
  // Player fechado, Voltar ou PiP entre a resposta e o consumo.
  for (int modo = 0; modo < 3; modo++) {
    prepararCurta(1); tentarProximaFonteVOD(); concluirWorker();
    perfis_invalidar_sessao(); aberto = sair = modo == 1; mini = modo == 2;
    processarFonteJob(); conferirPedidoVencido(mini);
    if (mini) { aberto = 1; mini = 0; orientarFalhaVOD(); assert(!guias); }
  }
  // Depois da recuperacao, um erro real ainda pode abrir o guia uma vez.
  playerFalhou = 0; orientarFalhaVOD();
  playerFalhou = 1; orientarFalhaVOD(); orientarFalhaVOD(); assert(guias == 1);
}
static void sessaoNaEntrega(void) {
  for (int entrega = 0; entrega <= 1; entrega++) {
    prepararCurta(0); aprovarSonda = 1;
    tentarProximaFonteVOD(); concluirWorker();
    if (entrega) processarFonteJob();
    vencerAoConferir = 1;
    if (entrega) validarEntregaVOD(); else processarFonteJob();
    assert(!vencerAoConferir);
    conferirPedidoVencido(1);
  }
  for (int curta = 0; curta <= 1; curta++) {
    prepararCurta(1); aprovarSonda = 1;
    if (!curta) agora = fonteVODDesde + 30001;
    tentarProximaFonteVOD(); concluirWorker();
    vencerAoAplicar = 1;
    // No prazo curto o link so e publicado na entrega, com a original viva.
    processarFonteJob(); if (curta) validarEntregaVOD();
    conferirPedidoVencido(1);
    assert(!vencerAoAplicar && fontefalha_tentativas(fonteFalha) == 1 + curta);

    for (int politica = 0; politica <= 1; politica++) {
      prepararCurta(politica); aprovarSonda = 1;
      if (!curta) agora = fonteVODDesde + 30001;
      tentarProximaFonteVOD(); concluirWorker(); processarFonteJob();
      assert(fonteEscolhida == 1 && aplicacoes == (politica && !curta) && !aberturas);
      // A lista recebeu a resposta valida, mas o player ainda nao a abriu.
      perfis_invalidar_sessao(); validarEntregaVOD();
      assert(!aguardandoFonte && fonteEscolhida == -1 && errosGenericos == 1);
      orientarFalhaVOD();
      assert(!aberturas && !folhas && !guias && !trocaCurtaPendente());
    }
  }
}
static void sessaoDaFila(void) {
  for (int politica = 0; politica <= 1; politica++) {
    int tipo = politica ? FJOB_FALHA : FJOB_PROXIMA_VOD;
    prepararCurta(politica); vencerAoCapturar = 1;
    tentarProximaFonteVOD(); conferirPedidoVencido(1);
    // O segundo pedido vence na fila ou entre a validacao e o despacho.
    for (int durante = 0; durante <= 1; durante++) {
      prepararCurta(politica); tentarProximaFonteVOD(); concluirWorker();
      assert(pedirProximaFonteVOD(0, 2) && fontePendenteTipo == tipo);
      if (durante) vencerAoCapturar = 1; else perfis_invalidar_sessao();
      processarFonteJob();
      assert(!vencerAoCapturar);
      conferirPedidoVencido(1);
    }
    // Um sucessor valido na mesma geracao tambem tem direito ao slot.
    prepararCurta(politica); agora = fonteVODDesde + 30001;
    tentarProximaFonteVOD(); concluirWorker();
    perfis_invalidar_sessao(); aprovarSonda = 1;
    assert(pedirFonteJob(tipo, fontePedidoGeracao, NULL, 0) == 1);
    processarFonteJob();
    assert(worker && !errosGenericos && !aplicacoes && fonteEscolhida == -2);
    assert(fonteJob.sessaoPerfil == perfis_sessao_geracao() && fonteJob.geracao == fontePedidoGeracao);
    concluirWorker(); processarFonteJob();
    assert(fonteEscolhida == 1 && aplicacoes == politica && !errosGenericos);
    // A troca antecipada pertence ao perfil que a iniciou, mesmo na fila.
    prepararCurta(politica); tentarProximaFonteVOD(); concluirWorker();
    perfis_invalidar_sessao(); aprovarSonda = 1;
    assert(pedirFonteJob(tipo, fontePedidoGeracao, NULL, 0) == 1);
    processarFonteJob(); conferirPedidoVencido(1);
  }
}
static void sessaoDaColetaParcial(void) {
  for (int curta = 0; curta <= 1; curta++) {
    prepararCurta(1);
    if (!curta) agora = fonteVODDesde + 30001;
    tentarProximaFonteVOD(); workerEsperar = 1;
    concluirWorker(); processarFonteJob();
    coletaParcial = 1; workerEsperar = 0;
    retomarPoliticaFonte();
    assert(fonteFalhaEsperando && !worker && trocaCurtaPendente() == curta);
    // Mesmo sem novo lote, o prazo da espera termina com a sessao.
    perfis_invalidar_sessao(); retomarPoliticaFonte();
    conferirPedidoVencido(1);
    coletaParcial = 0; retomarPoliticaFonte();
    assert(!worker && errosGenericos == 1 && fontefalha_tentativas(fonteFalha) == 1);
  }
  // Se so a lista mudou no prazo curto, a escolha continua manual.
  prepararCurta(1); tentarProximaFonteVOD(); workerEsperar = 1;
  concluirWorker(); processarFonteJob();
  coletaParcial = esperarFolha = 1; lista++;
  retomarPoliticaFonte(); conferirRecusa();

  // Outra candidata chegou sem encerrar a coleta do mesmo perfil.
  prepararCurta(1); tentarProximaFonteVOD(); workerEsperar = 1;
  concluirWorker(); processarFonteJob();
  coletaParcial = reservaSense = aprovarSonda = 1; workerEsperar = 0;
  retomarPoliticaFonte(); assert(worker && !fonteFalhaEsperando);
  concluirWorker(); processarFonteJob(); validarEntregaVOD();
  assert(aplicacoes == 1 && fonteEscolhida == 1 && !errosGenericos);
  reservaSense = 0;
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
      if (mudanca == 1) { lista++; esperarFolha = 1; }
      if (mudanca == 2) perfis_invalidar_sessao();
      if (mudanca == 3) novaGeracaoFonte();
      if (mudanca == 4) pronto = 1;
      if (mudanca == 5) bufferFim = 0.8;
      if (mudanca == 6) tocou = 1;
      if (mudanca == 7) reconectando = 1;
      if (mudanca == 8) dv = 1;
      confirmarTrocaCurta(); confirmarTrocaCurta();
      if (mudanca == 1) conferirRecusa();
      else if (mudanca == 2) conferirPedidoVencido(1);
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
    tentarProximaFonteVOD(); concluirWorker(); perfis_invalidar_sessao();
    processarFonteJob(); conferirPedidoVencido(1);
    prepararCurta(politica); tentarProximaFonteVOD();
    concluirWorker(); lista++; esperarFolha = 1;
    processarFonteJob(); conferirRecusa();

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
    conferirPedidoVencido(1);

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
  perfis_invalidar_sessao(); retomarPoliticaFonte();
  conferirPedidoVencido(1);

  // O slot ocupado so fica livre depois de a lista ser substituida.
  for (int politica = 0; politica <= 1; politica++) {
    prepararCurta(politica); tentarProximaFonteVOD(); concluirWorker();
    assert(pedirProximaFonteVOD(0, 2) && fontePendenteTipo);
    if (politica) perfis_invalidar_sessao(); else { lista++; esperarFolha = 1; }
    processarFonteJob();
    if (politica) conferirPedidoVencido(1); else conferirRecusa();
  }

  // A recuperacao do mesmo arquivo ultrapassa 30 s sem autorizar perda.
  prepararCurta(1); agora = fonteVODDesde + 20000; recuperarInicial = 1;
  tentarProximaFonteVOD(); assert(tbRec.fase && !worker);
  agora += TB_REC_PRAZO_MS; vigiarTbRecuperar();
  assert(!tbRec.fase && tbRecForcarMotivo == 2);
  recuperarInicial = 0; tentarProximaFonteVOD();
  assert(worker && trocaCurtaPendente());
  esperarFolha = 1; concluirWorker(); processarFonteJob(); conferirRecusa();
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
  lista++; esperarFolha = 1;
  vigiarTbRecuperar();
  assert(!tbRec.fase && cancelamentosRec == 1 && !leiturasRec);
  conferirRecusa();
  // O mesmo arquivo pode ter sido solicitado à mão ou após erro real.
  // Nenhum deles pode entregar um link depois de uma troca de perfil.
  for (int manual = 0; manual <= 1; manual++) {
    resetar(); tbTentadosN = leiturasRec = cancelamentosRec = 0;
    recuperarInicial = resultadoRec = 1;
    if (manual) assert(tbRecuperarComecar(1, "teste"));
    else { falhou = 1; tentarProximaFonteVOD(); }
    assert(tbRec.fase && !worker && fonteCurtaOrigem == -1);
    perfis_invalidar_sessao(); vigiarTbRecuperar();
    assert(!tbRec.fase && cancelamentosRec == 1 && !leiturasRec && !tbRecForcarMotivo);
    conferirPedidoVencido(1);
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
#if !defined(I613_APP) && defined(NV_PERFIL_SESSAO_FORTE)
typedef struct {
  int escolhida, erros, aplicacoes, aberturas, paradas, aguardando, antecipada;
  int tentativas, esperando, automatica;
  Uint32 desde;
} FotoPedido;
static FotoPedido fotografar(void) {
  assert(!worker && !fioFonteVivo && !folhas && !guias && !fontePendenteTipo);
  return (FotoPedido){fonteEscolhida, errosGenericos, aplicacoes, aberturas, paradas,
    aguardandoFonte, antAberta, fonteVODTentativas, fonteFalhaEsperando,
    fonteVODAutomatica, fonteVODDesde};
}
static void renovarSe(int agoraSim) { if (agoraSim) perfis_invalidar_token(); }
// Primeira escolha do titulo e Next manual, com ou sem uma fonte ja aberta.
static FotoPedido percorrerEntrada(int tipo, int antecipada, int quando) {
  prepararCurta(0); limparFonteVOD(); fa_nova_rodada();
  vencerAoCapturar = quando == 1;
  pedirEntradaTeste(tipo);
  assert(worker && !vencerAoCapturar);
  if (antecipada) {
    fa_publicar(fa_rodada_atual(), 0, lista);
    vencerNaAntecipada = quando == 2;
    vigiarAntecipada();
    assert(!vencerNaAntecipada && antAberta == 0 && aberturas == 1);
    pronto = tocou = antecipada == 2;
  }
  renovarSe(quando == 3); vigiarAntecipada();
  concluirWorker(); renovarSe(quando == 4);
  processarFonteJob(); renovarSe(quando == 5);
  colherEntradaTeste();
  entradaTeste = 0;
  return fotografar();
}
// Troca depois de uma falha: prazo curto ou normal, com ou sem politica.
static FotoPedido percorrerTroca(int politica, int curta, int quando) {
  prepararCurta(politica); aprovarSonda = 1;
  if (!curta) agora = fonteVODDesde + 30001;
  vencerAoCapturar = quando == 1;
  tentarProximaFonteVOD();
  assert(worker && !vencerAoCapturar);
  renovarSe(quando == 3);
  concluirWorker(); renovarSe(quando == 4);
  vencerAoConferir = quando == 6 && curta;
  vencerAoAplicar = quando == 7 && politica;
  processarFonteJob(); renovarSe(quando == 5);
  validarEntregaVOD();
  assert(!vencerAoConferir && !vencerAoAplicar);
  return fotografar();
}
static FotoPedido percorrerEspera(int curta, int quando) {
  prepararCurta(1); aprovarSonda = 1;
  if (!curta) agora = fonteVODDesde + 30001;
  tentarProximaFonteVOD(); workerEsperar = 1;
  concluirWorker(); processarFonteJob();
  coletaParcial = 1; workerEsperar = 0;
  renovarSe(quando == 3);
  retomarPoliticaFonte(); assert(fonteFalhaEsperando && !worker);
  renovarSe(quando == 4);
  coletaParcial = 0; retomarPoliticaFonte(); assert(worker);
  concluirWorker(); processarFonteJob(); validarEntregaVOD();
  return fotografar();
}
// O token vence e renova na mesma conta em qualquer ponto do pedido. O
// resultado tem de ser identico ao do mesmo pedido sem renovacao.
static void tokenRenovadoContinua(void) {
  trocaSense = reservaSense = 0;
  ganchoSoToken = 1;
  uint64_t dono = perfis_identidade_geracao(), sessao = perfis_sessao_geracao();
  int casos = 0;
  for (int quando = 1; quando <= 5; quando++) {
    for (int modo = 0; modo < 4; modo++) {
      int tipo = modo == 3 ? FJOB_NEXT_MANUAL : FJOB_ADDON;
      if (quando == 2 && (!modo || modo == 3)) continue;
      FotoPedido sem = percorrerEntrada(tipo, modo % 3, 0);
      FotoPedido com = percorrerEntrada(tipo, modo % 3, quando);
      assert(!memcmp(&sem, &com, sizeof sem));
      assert(com.escolhida == 1 && !com.erros && !com.paradas);
      casos++;
    }
  }
  for (int quando = 1; quando <= 7; quando++) {
    if (quando == 2) continue;
    for (int i = 0; i < 4; i++) {
      // Ganchos que so existem no prazo curto (6) ou com politica (7).
      if ((quando == 6 && !(i >> 1)) || (quando == 7 && !(i & 1))) continue;
      FotoPedido sem = percorrerTroca(i & 1, i >> 1, 0);
      FotoPedido com = percorrerTroca(i & 1, i >> 1, quando);
      assert(!memcmp(&sem, &com, sizeof sem));
      assert(com.escolhida == 1 && !com.erros);
      casos++;
    }
  }
  for (int quando = 3; quando <= 4; quando++) for (int curta = 0; curta <= 1; curta++) {
    FotoPedido sem = percorrerEspera(curta, 0), com = percorrerEspera(curta, quando);
    assert(!memcmp(&sem, &com, sizeof sem));
    assert(com.escolhida == 1 && !com.erros);
    casos++;
  }
  // O mesmo arquivo sendo renovado no servico tambem chega ao player.
  iniciarRecuperacaoCurta(1);
  perfis_invalidar_token(); vigiarTbRecuperar();
  assert(!tbRec.fase && !cancelamentosRec && leiturasRec == 1 && aberturas == 1 && !errosGenericos);
  recuperarInicial = resultadoRec = 0;
  // Se o servico desiste depois da renovacao, a troca curta segue para a proxima.
  iniciarRecuperacaoCurta(-1);
  perfis_invalidar_token(); vigiarTbRecuperar();
  assert(!tbRec.fase && tbRecForcarMotivo == 2);
  recuperarInicial = resultadoRec = 0; aprovarSonda = 1;
  tentarProximaFonteVOD(); assert(worker && trocaCurtaPendente());
  concluirWorker(); processarFonteJob(); validarEntregaVOD();
  assert(fonteEscolhida == 1 && !errosGenericos && !folhas);
  assert(perfis_identidade_atual(dono) && perfis_sessao_geracao() >= sessao + (uint64_t)casos);
  ganchoSoToken = 0;
  printf("token renovado: %d pontos do pedido com o mesmo resultado OK\n", casos + 2);
}
#endif
// Politica ligada e fila esgotada no worker: a falha real fica para o cartao.
static void filaDaPoliticaGuardaACausa(void) {
  enum { ESGOTA, SEM_MOTIVO, ESPERA, PARCIAL, FOLHA, SENSE_ESCALA, CASOS };
  for (int caso = 0; caso < CASOS; caso++) {
    resetar(); trocaSense = 0;
    esperarFolha = 1; folhas = contextos = folhaParaTocar = 0; folhaNaTela = 1;
    semResposta = 1; workerEsperar = caso == ESPERA;
    // Miniatura: o Sense nunca assume.
    aberto = caso == SENSE_ESCALA; mini = !aberto;
    assert(pedirProximaFonteVOD(0, caso == SEM_MOTIVO ? 0 : 2) && worker);
    concluirWorker();
    coletaParcial = caso == PARCIAL;
    if (caso == FOLHA) folhas = 1;
    if (caso == SENSE_ESCALA) {
      // O conserto em curso vence neste passo: o Sense escala e abre a folha.
      reservaSense = 1;
      assert(farol_conserto_iniciar(&senseConserto, FAROL_A_FONTE_OUTRO_FORMATO, FAROL_A_NENHUMA, agora, farolanel_seq()));
      senseConsertoTitulo = 0; senseConsertoMotivo = 2; agora += FAROL_CONSERTO_PRAZO_MS;
    }
    processarFonteJob();
    assert(fonteEscolhida == (caso == ESPERA ? -2 : -1) && aguardandoFonte == 2);
    assert(fonteEsgotadaMotivo == (caso == ESGOTA || caso == SENSE_ESCALA ? 2 : 0));
    assert(folhas == (caso == FOLHA || caso == SENSE_ESCALA));
    limparFonteVOD(); assert(!fonteEsgotadaMotivo);
    senseCancelarConserto(); reservaSense = aguardandoFonte = 0;
  }
  esperarFolha = folhas = contextos = folhaParaTocar = folhaNaTela = 0;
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
#ifndef I613_APP
// SO RESTA OUTRO CORTE: a fonte falhou e a fila comum so tem outro corte.
static void prepararCorte(int motivo) {
  resetar(); fontefalha_sessao_liberar(fonteFalha); fonteFalha = NULL;
  foraCache = corteAjuste = corteTela = corteResposta = cortePerguntas = corteGravados = corteAvisos = naSala = 0;
  trocaDesligada = 0; ultimoAviso[0] = 0;
  folhas = contextos = folhaParaTocar = 0; folhaNaTela = 1; esperarFolha = 1;
  fonteVODTentativas = 1; corteResta = semProxima = semRegraSense = 1;
  posicao = 321.5; guardarPosicaoFonteFalha();
  if (motivo == 1) { posicao = 0.0; falhou = 1; tocou = 0; fonteVODRetentou = 1; }
  if (motivo == 2) { pronto = 0; carregando = 1; agora = 32001; }
  if (motivo == 3) { (void)travadaPedeTroca(); bufferMs = 120000; }
}
static void conferirPergunta(void) {
  assert(cortePerguntas == 1 && corteTela && !folhas && !folhaParaTocar);
  assert(!errosGenericos && !errosPrazo && !ultimoAviso[0]);
  assert(retomada == 321.5 && eventoRetomada && paradas >= 1);
  assert(fonteFalhaPos == 321.5 && fonteVODAutomatica);
  // Enquanto espera: nada em curso, nada aberto, nenhuma segunda pergunta.
  int p = paradas;
  for (int i = 0; i < 3; i++) {
    agora += 60000;
    atenderOutroCorte(); tentarProximaFonteVOD(); processarFonteJob();
  }
  assert(cortePerguntas == 1 && paradas == p && !aberturas && !aplicacoes && !worker && !fioFonteVivo);
  assert(!aguardandoFonte && !fonteVODDesde && !fonteManualDesde && !folhas && !corteGravados);
}
static void limparCorte(void) {
  limparFonteVOD(); senseCancelarConserto();
  esperarFolha = folhas = contextos = folhaParaTocar = folhaNaTela = corteResta = corteTela = semProxima = 0;
  corteAjuste = naSala = foraCache = trocaDesligada = reservaSense = trocaSense = semRegraSense = aguardandoFonte = 0;
}
static void outroCortePergunta(void) {
  for (int motivo = 1; motivo <= 3; motivo++)
    for (int r = PLR_OUTRO_CORTE_AUTOMATICO; r <= PLR_OUTRO_CORTE_VOLTAR; r++) {
      prepararCorte(motivo);
      tentarProximaFonteVOD();
      conferirPergunta();
      corteResposta = r;
      atenderOutroCorte();
      assert(!corteTela && !errosGenericos && !errosPrazo);
      assert(corteGravados == (r != PLR_OUTRO_CORTE_VOLTAR));
      if (r == PLR_OUTRO_CORTE_AUTOMATICO) {
        assert(corteAjuste == OUTRO_CORTE_AUTOMATICO && worker && fonteJob.tipo == FJOB_PROXIMA_VOD);
        assert(!folhas && aguardandoFonte == 2 && fonteVODAutomatica && retomada == 321.5);
        assert(!strcmp(ultimoAviso, "Fonte falhou. Tentando outro corte"));
        concluirWorker(); processarFonteJob(); assert(fonteEscolhida == 1);
      } else {
        assert(corteAjuste == (r == PLR_OUTRO_CORTE_MANUAL ? OUTRO_CORTE_MANUAL : OUTRO_CORTE_PERGUNTAR));
        assert(folhas == 1 && corteAvisos == 1 && folhaParaTocar && !worker && !aberturas && !fonteVODAutomatica);
        assert(retomada == 321.5);
      }
      atenderOutroCorte();   // a resposta sai uma vez
      assert(corteGravados <= 1 && folhas <= 1);
      limparCorte();
    }
}
static void outroCorteLista(void) {
  // Lista ou perfil novos por baixo da pergunta: a folha abre, nada troca.
  for (int perfil = 0; perfil < 2; perfil++) {
    prepararCorte(1); tentarProximaFonteVOD(); conferirPergunta();
    if (perfil) perfis_invalidar_sessao(); else lista++;
    corteResposta = PLR_OUTRO_CORTE_AUTOMATICO; atenderOutroCorte();
    assert(folhas == 1 && contextos == 1 && !corteAvisos && !worker && !aberturas && !fonteVODAutomatica);
    limparCorte();
  }
  // Sair com a resposta por ler: nao grava.
  prepararCorte(1); tentarProximaFonteVOD(); conferirPergunta();
  corteResposta = PLR_OUTRO_CORTE_MANUAL; sair = 1; atenderOutroCorte();
  assert(!corteGravados && !folhas);
  limparCorte();
}
static void outroCorteSemPergunta(void) {
  enum { SALA, SALA_MANUAL, SEM_REDE, DESLIGADA, PARTES, MANUAL, AUTOMATICO, SEM_CORTE, ESGOTADA, CASOS };
  for (int caso = 0; caso < CASOS; caso++) {
    prepararCorte(1);
    if (caso == SALA || caso == SALA_MANUAL) naSala = 1;
    if (caso == SALA_MANUAL || caso == MANUAL) corteAjuste = OUTRO_CORTE_MANUAL;
    if (caso == SEM_REDE) semRede = 1;
    if (caso == DESLIGADA) trocaDesligada = 1;
    if (caso == PARTES) parteFase = PF_NADA + 1;
    if (caso == AUTOMATICO) { corteAjuste = OUTRO_CORTE_AUTOMATICO; semProxima = 0; }
    if (caso == SALA) semProxima = 0;
    if (caso == SEM_CORTE) corteResta = 0;
    if (caso == ESGOTADA) fonteVODTentativas = VOD_FONTE_MAX_TENTATIVAS;
    tentarProximaFonteVOD();
    assert(!cortePerguntas && !corteTela && !corteGravados);
    if (caso == PARTES) assert(!paradas && !worker && !folhas);
    else if (caso == MANUAL) assert(folhas == 1 && corteAvisos == 1 && !errosGenericos && paradas && !worker);
    else if (caso == AUTOMATICO || caso == SALA) {
      assert(worker && !folhas && !errosGenericos);
      assert(!strcmp(ultimoAviso, caso == SALA ? "Fonte falhou, tentando a próxima" : "Fonte falhou. Tentando outro corte"));
      concluirWorker(); processarFonteJob();
    } else assert(errosGenericos == 1 && folhas == 1 && !corteAvisos && !worker);
    parteFase = PF_NADA; limparCorte();
  }
}
static void outroCorteForaDoCache(void) {
  prepararCorte(1); foraCache = 1; tentarProximaFonteVOD();
  assert(worker && fonteJob.tipo == FJOB_PROXIMA_VOD && fonteVODAutomatica && !folhas);
  concluirWorker(); processarFonteJob(); limparCorte();
  prepararCorte(1); foraCache = 1; corteResta = 0; tentarProximaFonteVOD();
  assert(!worker && !paradas && !fonteVODAutomatica);
  limparCorte();
}
static void outroCorteDepoisDoSense(void) {
  for (int fila = 0; fila < 2; fila++) {
    prepararCorte(1); reservaSense = 1; trocaSense = semRegraSense = 0; esperarFolha = 0;
    assert(farol_conserto_iniciar(&senseConserto, FAROL_A_FONTE_OUTRO_FORMATO, FAROL_A_NENHUMA, agora, farolanel_seq()));
    senseConsertoTitulo = 0; senseConsertoMotivo = 1; agora += FAROL_CONSERTO_PRAZO_MS;
    if (fila) {   // a fila nega e o conserto vence no mesmo passo
      semResposta = 1;
      assert(pedirProximaFonteVOD(0, 1) && worker);
      concluirWorker(); processarFonteJob();
      assert(!aguardandoFonte && fonteEscolhida == -1);
    } else senseAvancarConserto(agora);
    semResposta = 0;
    assert(farol_conserto_estado(&senseConserto) == FCS_OCIOSO);
    conferirPergunta();
    limparCorte();
  }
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
  sinaisQueNaoTrocamFonte();
  travadaLongaTrocaFonte(); primeiroBufferNaoEncurtaAbertura(); pausaNaoTrocaFonte();
  aberturaZeraContagemDaTravada(); quedaDaInternetNaoTrocaFonte();
  outraObraTrocaFonte(); respostaObsoletaNaoGastaSessaoAtual();
  cancelarNaoPublicaWorker();
  pedidoNovoEsperaSlotSemHerdarOrcamento(0); pedidoNovoEsperaSlotSemHerdarOrcamento(1);
  listaParcialPreservaEspera(); escolhaManualContaPrimeiroLink();
#ifdef FONTEFALHA_PLAYBACK_ISOLADO
  validarAposSonda();
  sessaoVencidaNaTroca(); sessaoDaFila(); sessaoDaColetaParcial(); sessaoNaEntrega();
  recuperarApenasPedidoAtual();
  outraFonteRecusadaChegaAoSense();
  filaDaPoliticaGuardaACausa();
#ifndef I613_APP
  outroCortePergunta(); outroCorteLista(); outroCorteSemPergunta();
  outroCorteForaDoCache(); outroCorteDepoisDoSense();
#endif
#ifndef I613_APP
  entradaVODSemPolitica();
  entradaPoliticaFria();
#ifdef NV_PERFIL_SESSAO_FORTE
  tokenRenovadoContinua();
#endif
#endif
#endif
  limparFonteVOD(); puts("fontefalha playback: trigger, resume and stale-worker regressions passed");
  return 0;
}
