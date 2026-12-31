#include "proximopreparo.h"
#include "addons.h"
#include "ajustes.h"
#include "fonteantecipa.h"
#include "player.h"
#include "perfisessao.h"
#ifdef NV_ANDROID
#include "video.h"
#endif
#include <pthread.h>
#include <stdatomic.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

enum { PP_METADADOS, PP_META_PRONTA, PP_RESOLVENDO, PP_RESOLVIDO, PP_RENOVANDO };
typedef struct {
  _Atomic unsigned refs;
  _Atomic int estado, cancelado;
  unsigned geracao;
  NvPerfilSessao sessaoPerfil;
  uint64_t configuracao, rede;
  FontecacheEscopo escopo;
  AddonsConsulta *addons;
  StreamPreparo *fontes;
  Stream *metadados;
  int n, indice, resultado, renovou, bufferTentou, continuar;
  int solicitado; // somente UI, inclusive quando Next aguarda o worker
  int veioDoCache;
  int catalogo, temporada, episodio;
  ProximoOrigem origem;
  char atual[64], alvo[64];
  Stream escolhida;
  FonteFalhaSessao *politica;
  Uint32 metadadosEm, resolvidaEm;
  unsigned token;
} ProximoJob;

// O ponteiro pertence somente a UI; os workers guardam sua propria referencia.
// Cancelar solta imediatamente a referencia da UI. HTTP ja em voo termina com
// a copia antiga e nao pode voltar a publicar nem executar outra candidata.
static ProximoJob *proximo;
static _Atomic unsigned geracao = 1;
static pthread_mutex_t fiosTrava = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t fiosFim = PTHREAD_COND_INITIALIZER;
static unsigned fios;

#ifdef NV_ANDROID
int proximopreparo_tem_margem(void) {
  if (video_bufferando_ms() || video_reconectando()) return 0;
  VideoStats stats;
  video_estatisticas(&stats);
  // A amostra do VOD mede segundos de midia, inclusive em 0,5x e 2x.
  // Se o resto ja esta em memoria, o episodio nao disputa mais a rede.
  if (stats.bufferSeg > 0) {
    double fim = video_duracao();
    if (fim > 0 && video_pos_amostra(NULL) + stats.bufferSeg >= fim) return 1;
  }
  if (video_rede_lenta()) return 0;
  if (stats.bufferSeg < 0) return 1; // sem amostra, conservar a regra anterior
  int velocidade = player_velocidade_efetiva();
  // Reservar cinco segundos reais, o teto de uma carga de Next no
  // NvPlayer (PREPARO_MAX_US), antes de disputar a rede com o video atual.
  double reserva = 5.0 * (velocidade > 0 ? velocidade : 100) / 100.0;
  return stats.bufferSeg >= reserva;
}
#endif
static int podeAvancar(const ProximoJob *j) {
#ifdef NV_ANDROID
  return j->solicitado || proximopreparo_tem_margem();
#else
  (void)j;
  return 1;
#endif
}

static void soltar(ProximoJob *j) {
  if (!j || atomic_fetch_sub_explicit(&j->refs, 1, memory_order_acq_rel) != 1) return;
  addons_consulta_liberar(j->addons);
  stream_preparo_liberar(j->fontes);
  fontefalha_sessao_liberar(j->politica);
  free(j->metadados);
  free(j);
}
static int cancelado(void *u) {
  ProximoJob *j = u;
  return atomic_load_explicit(&j->cancelado, memory_order_acquire) ||
         j->geracao != atomic_load_explicit(&geracao, memory_order_acquire) ||
         !nv_perfil_fonte_atual(j->sessaoPerfil);
}
static int mesmoEscopo(const FontecacheEscopo *a, const FontecacheEscopo *b) {
  return a->perfil == b->perfil && a->addons == b->addons && a->geracao == b->geracao &&
         nv_perfil_fonte_mesma(a->sessao, b->sessao) && !strcmp(a->conta, b->conta);
}
static int contextoAtual(const ProximoJob *j) {
  FontecacheEscopo atual;
  if (!j || cancelado((void *)j) || !ajustes_fonte_precarregar() || ajustes_fonte_manual()) return 0;
  addons_capturar_escopo(&atual);
  return mesmoEscopo(&atual, &j->escopo) && addons_consulta_atual(j->addons) &&
         j->configuracao == stream_preparo_config_atual();
}
static void cancelarToken(ProximoJob *j) {
#ifdef NV_ANDROID
  if (j && j->token) player_precarregar_cancelar(j->token);
#endif
  if (j) j->token = 0;
}
static void liberarProximo(int invalidarIntento) {
  ProximoJob *j = proximo;
  proximo = NULL;
  if (invalidarIntento) atomic_fetch_add_explicit(&geracao, 1, memory_order_acq_rel);
  if (!j) return;
  atomic_store_explicit(&j->cancelado, 1, memory_order_release);
  cancelarToken(j);
  soltar(j);
}
void proximopreparo_cancelar(void) { liberarProximo(1); }
unsigned proximopreparo_geracao(void) {
  return atomic_load_explicit(&geracao, memory_order_acquire);
}

static void *trabalhar(void *u) {
  ProximoJob *j = u;
  int estado = atomic_load_explicit(&j->estado, memory_order_acquire);
  if (estado == PP_METADADOS) {
    j->n = cancelado(j) ? -1 : addons_consulta_consultar(j->addons, j->alvo, "series",
                                                       FONTECACHE_FIOS, cancelado, j, &j->metadados);
    j->metadadosEm = SDL_GetTicks();
    atomic_store_explicit(&j->estado, PP_META_PRONTA, memory_order_release);
  } else {
    if (estado == PP_RENOVANDO) {
      int ok = stream_preparo_renovar(j->fontes, j->indice, cancelado, j, &j->escolhida);
      if (!ok) j->indice = -1;
      if (!ok && !cancelado(j)) j->continuar = 1;
      j->resultado = ok;
    } else {
      j->resultado = stream_preparo_resolver(j->fontes, cancelado, j, &j->escolhida,
                                            &j->indice, &j->politica);
    }
    j->resolvidaEm = SDL_GetTicks();
    atomic_store_explicit(&j->estado, PP_RESOLVIDO, memory_order_release);
  }
  soltar(j);
  pthread_mutex_lock(&fiosTrava);
  if (--fios == 0) pthread_cond_broadcast(&fiosFim);
  pthread_mutex_unlock(&fiosTrava);
  return NULL;
}
static int despachar(ProximoJob *j, int estado) {
  pthread_t fio;
  pthread_attr_t a;
  atomic_store_explicit(&j->estado, estado, memory_order_release);
  atomic_fetch_add_explicit(&j->refs, 1, memory_order_relaxed);
  pthread_mutex_lock(&fiosTrava);
  fios++;
  pthread_mutex_unlock(&fiosTrava);
  pthread_attr_init(&a);
  pthread_attr_setdetachstate(&a, PTHREAD_CREATE_DETACHED);
  pthread_attr_setstacksize(&a, 512u * 1024u);
  int ok = pthread_create(&fio, &a, trabalhar, j) == 0;
  pthread_attr_destroy(&a);
  if (!ok) {
    soltar(j);
    pthread_mutex_lock(&fiosTrava);
    if (--fios == 0) pthread_cond_broadcast(&fiosFim);
    pthread_mutex_unlock(&fiosTrava);
  }
  return ok;
}

// So na UI, antes de ler o progresso ou entregar o resultado. Uma nova
// lista pode ainda atribuir outro ID de video ao mesmo T/E.
static int reancorar(ProximoJob *j) {
  char alvo[sizeof j->alvo];
  int indice = player_indice();
  if (!proximopreparo_origem_atual(&j->origem, indice) ||
      !cat_id_stream(indice, j->temporada, j->episodio, alvo, sizeof alvo) ||
      strcmp(j->alvo, alvo)) return 0;
  j->catalogo = indice;
  return 1;
}

int proximopreparo_agendar(int catalogo, int t, int e, const char *atual,
                          const char *alvo, const FontecacheEscopo *escopo) {
  if (!atual || !*atual || !alvo || !*alvo || !strcmp(atual, alvo) ||
      strlen(atual) >= sizeof ((ProximoJob *)0)->atual ||
      strlen(alvo) >= sizeof ((ProximoJob *)0)->alvo || !escopo || t < 0 || e < 1 ||
      !ajustes_fonte_precarregar() || ajustes_fonte_manual()) return 0;
  if (proximo && !strcmp(proximo->atual, atual) && !strcmp(proximo->alvo, alvo) &&
      t == proximo->temporada && e == proximo->episodio &&
      contextoAtual(proximo) && reancorar(proximo)) return 1;
  proximopreparo_cancelar();
  ProximoJob *j = calloc(1, sizeof *j);
  if (!j) return 0;
  atomic_init(&j->refs, 1);
  atomic_init(&j->estado, PP_METADADOS);
  atomic_init(&j->cancelado, 0);
  j->geracao = atomic_load_explicit(&geracao, memory_order_acquire);
  j->sessaoPerfil = nv_perfil_sessao_ler();
  if (!proximopreparo_fixar_origem(&j->origem, catalogo)) { free(j); return 0; }
  j->escopo = *escopo;
  j->rede = stream_preparo_rede();
  j->configuracao = stream_preparo_config_atual();
  j->addons = addons_consulta_capturar();
  j->catalogo = catalogo; j->temporada = t; j->episodio = e; j->indice = -1;
  snprintf(j->atual, sizeof j->atual, "%s", atual);
  snprintf(j->alvo, sizeof j->alvo, "%s", alvo);
  if (!j->addons || j->rede != stream_preparo_rede() || !contextoAtual(j)) { soltar(j); return 0; }
  proximo = j;
  Uint32 idade = 0;
  int cache = fontecache_vod_pegar(alvo, "series", "", escopo, &j->metadados, &j->n, &idade);
  if (cache == FC_ACERTO && j->metadados && j->n > 0) {
    j->veioDoCache = 1;
    j->metadadosEm = SDL_GetTicks() - idade;
    atomic_store_explicit(&j->estado, PP_META_PRONTA, memory_order_release);
  } else {
    free(j->metadados); j->metadados = NULL; j->n = 0;
    if (!despachar(j, PP_METADADOS)) { proximopreparo_cancelar(); return 0; }
  }
  return 1;
}

static void prepararVideo(ProximoJob *j) {
#ifdef NV_ANDROID
  if (!j->bufferTentou && j->resultado == 1 && j->indice >= 0 && j->escolhida.url[0]) {
    j->bufferTentou = 1;
    if (!reancorar(j)) return;
    unsigned token = player_precarregar_novo_token();
    if (token && player_precarregar_proxima_fonte(j->catalogo, j->temporada, j->episodio,
                                                 &j->escolhida, token)) j->token = token;
  }
#else
  (void)j;
#endif
}
static int fonteVale(const ProximoJob *j, Uint32 agora, int bufferPronto) {
  Uint32 idade = agora - j->resolvidaEm;
  return bufferPronto ? idade < FA_BUFFER_VALE_MS : idade < FA_PREPARADA_VALE_MS &&
         (j->escolhida.infoHash[0] || agora - j->metadadosEm < FA_LINK_VALE_MS);
}
static int continuarEscolha(ProximoJob *j) {
  cancelarToken(j);
  j->bufferTentou = 0; j->indice = -1; j->resultado = 0; j->continuar = 0;
  if (!podeAvancar(j)) { j->continuar = 1; return 1; }
  if (stream_preparo_continuar(j->fontes, &j->politica)) {
    if (despachar(j, PP_RESOLVENDO)) return 1;
    j->politica = stream_preparo_tomar_politica(j->fontes);
    // O proximo pedido explicito pode tentar despachar pelo roteador. Nao
    // repetir pthread_create em cada quadro nem perder o orcamento usado.
    j->indice = j->politica ? -2 : -1;
    atomic_store_explicit(&j->estado, PP_RESOLVIDO, memory_order_release);
  }
  return 0;
}
static void invalidarContexto(ProximoJob *j) {
#ifdef NV_ANDROID
  // Uma mudanca de rede descarta o preparo e seu token, mas nao o Next
  // ja pedido para o mesmo episodio e perfil. O roteador abrira a frio.
  if (j->solicitado && !cancelado(j) && !ajustes_fonte_manual() &&
      (!video_android_preparo_permitido() || j->rede != stream_preparo_rede())) {
    FontecacheEscopo atual;
    addons_capturar_escopo(&atual);
    if (mesmoEscopo(&atual, &j->escopo) && addons_consulta_atual(j->addons)) {
      liberarProximo(0); return;
    }
  }
#else
  (void)j;
#endif
  proximopreparo_cancelar();
}
void proximopreparo_passo(const char *atual) {
  ProximoJob *j = proximo;
  if (!j) return;
  if (!atual || strcmp(j->atual, atual) || !proximopreparo_mesmo_episodio(&j->origem)) {
    proximopreparo_cancelar(); return;
  }
  if (!contextoAtual(j)) { invalidarContexto(j); return; }
  int estado = atomic_load_explicit(&j->estado, memory_order_acquire);
  if (estado == PP_META_PRONTA) {
    // A metadata miss/failure has spent no resolver budget. Keep a pending
    // explicit Next intent valid so the router can run its cold fallback once.
    // User/profile/config cancellations still revoke the intent above.
    if (j->n <= 0 || !j->metadados || SDL_GetTicks() - j->metadadosEm >= FA_LINK_VALE_MS) {
      liberarProximo(0); return;
    }
    if (!podeAvancar(j)) return;
    // A resposta completa e opcionalmente reaproveitada pela busca real. O
    // cache pode recusá-la pelo teto; o snapshot abaixo conserva TODA a lista.
    // Uma lista lida do cache ja tem dono e validade. Evitar outra copia
    // na UI e nunca sobrescrever uma resposta mais recente com a antiga.
    if (!j->veioDoCache)
      fontecache_vod_guardar(j->alvo, "series", "", &j->escopo,
                             j->metadados, j->n, j->metadadosEm);
    j->fontes = stream_preparo_criar_alvo(j->metadados, j->n, -1, j->alvo);
    free(j->metadados); j->metadados = NULL;
    // A fronteira de conta pode ocorrer durante a captura do resolvedor.
    // A metadata pertence ao ator original, mesmo se o novo snapshot for atual.
    if (cancelado(j) || j->rede != stream_preparo_rede()) { invalidarContexto(j); return; }
    if (!j->fontes) { liberarProximo(0); return; }
    stream_preparo_definir_episodio(j->fontes, j->temporada, j->episodio);
    if (!despachar(j, PP_RESOLVENDO)) { liberarProximo(0); return; }
  } else if (estado == PP_RESOLVIDO) {
    if (!stream_preparo_contexto_atual(j->fontes)) { invalidarContexto(j); return; }
    if (j->resultado < 0) { proximopreparo_cancelar(); return; }
    if (j->continuar && continuarEscolha(j)) return;
#ifdef NV_ANDROID
    if (j->token) {
      int nativo = player_precarregar_estado(j->token);
      if (j->rede != stream_preparo_rede()) { invalidarContexto(j); return; }
      if (nativo < 0) {
        // Falha REAL de rede/parser: a candidata ja custou uma vaga. Continuar
        // devolve a MESMA politica ao resolvedor, sem repetir esta URL nem
        // recomecar o primeiro provedor. Cancelamento (0) nao entra aqui.
        if (continuarEscolha(j)) return;
      } else if (!nativo || !fonteVale(j, SDL_GetTicks(), nativo == 2) ||
                 (nativo == 1 && !podeAvancar(j))) {
        // Ceder a banda se o episodio atual travar durante o carregamento.
        // Conservar bytes prontos e a fonte escolhida para a transicao.
        cancelarToken(j);
      }
    }
#endif
    // Quando o Next ja chegou, o roteador pode abrir a URL imediatamente.
    // Nao iniciar outro carregamento nativo para adota-lo no mesmo quadro.
    if (!j->solicitado && !j->bufferTentou && j->resultado == 1 &&
        fonteVale(j, SDL_GetTicks(), 0) && podeAvancar(j)) prepararVideo(j);
  }
}
int proximopreparo_em_curso(const char *alvo) {
  ProximoJob *j = proximo;
  if (!j || !alvo || strcmp(j->alvo, alvo) || !contextoAtual(j)) return 0;
  return atomic_load_explicit(&j->estado, memory_order_acquire) != PP_RESOLVIDO;
}

// Uma renovacao do MESMO link, nao uma nova escolha nem outro orcamento. O
// posplay a pede perto da contagem final; trabalho ainda utilizavel fica intacto.
int proximopreparo_renovar(const char *atual, const char *alvo) {
  ProximoJob *j = proximo;
  if (!j || j->solicitado || j->renovou || !atual || !alvo ||
      strcmp(j->atual, atual) || strcmp(j->alvo, alvo)) return 0;
  // Recolher uma falha nativa antes de renovar: ela continua a politica gasta,
  // em vez de repetir a mesma candidata. passo pode soltar ou despachar o job.
  proximopreparo_passo(atual);
  j = proximo;
  if (!j || atomic_load_explicit(&j->estado, memory_order_acquire) != PP_RESOLVIDO ||
      j->solicitado || j->renovou || j->resultado != 1 || j->indice < 0 ||
      !podeAvancar(j)) return 0;
  Uint32 agora = SDL_GetTicks();
#ifdef NV_ANDROID
  int nativo = j->token ? player_precarregar_estado(j->token) : 0;
  if (nativo < 0) { continuarEscolha(j); return 0; }
  // Apenas READY tem bytes suficientes para ampliar a validade da URL.
  if (nativo > 0 && fonteVale(j, agora, nativo == 2)) return 0;
  if (!nativo && fonteVale(j, agora, 0)) {
    // O backend cancelou ou nao estava disponivel, mas a URL ja conferida
    // ainda serve. Uma tentativa nativa basta; nao repetir HTTP do resolvedor.
    j->renovou = 1;
    cancelarToken(j); j->bufferTentou = 0;
    prepararVideo(j);
    return 1;
  }
#else
  if (fonteVale(j, agora, 0)) return 0;
#endif
  // Sondar de novo a mesma URL do addon nao rejuvenesce a assinatura.
  // O hash nativo, por outro lado, pode ser resolvido de novo.
  if (!j->escolhida.infoHash[0] && agora - j->metadadosEm >= FA_LINK_VALE_MS) {
    cancelarToken(j);
    j->renovou = 1;
    return 0;
  }
  j->renovou = 1;
  cancelarToken(j);
  j->bufferTentou = 0;
  if (!despachar(j, PP_RENOVANDO)) {
    // The winner already spent resolver budget. Preserve that exact ledger
    // for the router's existing -2 continuation, without a new attempt here.
    if (!j->politica) j->politica = stream_preparo_tomar_politica(j->fontes);
    j->indice = j->politica ? -2 : -1; j->resultado = 0;
    atomic_store_explicit(&j->estado, PP_RESOLVIDO, memory_order_release);
    return 0;
  }
  return 1;
}
int proximopreparo_consumir(const char *alvo, ProximoPreparoResultado *saida) {
  ProximoJob *j = proximo;
  if (!saida) return 0;
  memset(saida, 0, sizeof *saida); saida->indiceFonte = -1;
  if (!j) return 0;
  if (!alvo || strcmp(j->alvo, alvo) || !contextoAtual(j) || !reancorar(j)) {
    proximopreparo_cancelar(); return 0;
  }
  // A falha pode chegar no mesmo quadro do OK. Recolher o estado nativo antes
  // de consumir impede entregar novamente a URL cujo aquecimento falhou.
  j->solicitado = 1;
  proximopreparo_passo(j->atual);
  j = proximo;
  if (!j) return 0;
  if (atomic_load_explicit(&j->estado, memory_order_acquire) != PP_RESOLVIDO) return 0;
  if (j->resultado < 0) { proximopreparo_cancelar(); return 0; }
  Uint32 agora = SDL_GetTicks();
  int bufferPronto = 0;
#ifdef NV_ANDROID
  bufferPronto = j->token && player_precarregar_estado(j->token) == 2;
#endif
  // O Android pode cancelar o token e trocar a rede durante a consulta JNI.
  if (!stream_preparo_contexto_atual(j->fontes)) { invalidarContexto(j); return 0; }
  // Um buffer real tem idade limitada propria. Fora dele, a URL assinada do
  // addon conserva sua idade original; native hash resolvido tem idade nova.
  int vale = fonteVale(j, agora, bufferPronto);
  if (!vale) {
    cancelarToken(j);
    if (j->resultado == 1) {
      if (!j->politica) j->politica = stream_preparo_tomar_politica(j->fontes);
      j->indice = j->politica ? -2 : -1;
    }
  }
  saida->fontes = stream_preparo_tomar_lista(j->fontes, &saida->n);
  if (!saida->fontes || saida->n <= 0) {
    free(saida->fontes); saida->fontes = NULL;
    proximopreparo_cancelar(); return 0;
  }
  saida->indiceFonte = j->indice;
  saida->sessaoPerfil = j->sessaoPerfil;
  saida->politica = j->politica; j->politica = NULL;
  saida->token = j->token; j->token = 0;
  saida->catalogo = j->catalogo; saida->temporada = j->temporada; saida->episodio = j->episodio;
  saida->idadeMs = agora - j->metadadosEm;
  proximo = NULL;
  soltar(j);
  return 1;
}
void proximopreparo_liberar_resultado(ProximoPreparoResultado *r) {
  if (!r) return;
#ifdef NV_ANDROID
  if (r->token) player_precarregar_cancelar(r->token);
#endif
  free(r->fontes);
  fontefalha_sessao_liberar(r->politica);
  memset(r, 0, sizeof *r); r->indiceFonte = -1;
}
void proximopreparo_encerrar(void) {
  proximopreparo_cancelar();
  pthread_mutex_lock(&fiosTrava);
  while (fios) pthread_cond_wait(&fiosFim, &fiosTrava);
  pthread_mutex_unlock(&fiosTrava);
}
