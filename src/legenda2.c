// Second subtitle session. See legenda2.h for the contract.
#include "legenda2.h"
#include "rede.h"
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

static pthread_mutex_t trava = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t sinal = PTHREAD_COND_INITIALIZER;
static pthread_t fio;
static int fioCriado, encerrar;

// Owned by the UI thread, read by the worker under `trava`.
static uint64_t sessao = 1;
static unsigned selecao;
static Leg2Estado estado;
static int traducao, falhaPublicacao;
static char ident[128];
static LegendaDocumento *doc;
static int offManual, offAuto;
static Leg2SalvarAtraso salvarAtraso;
static unsigned atrasoVinculo;

typedef struct {
  int pendente;
  LegendaCue *cues; // A posse passa ao worker quando o pedido e consumido.
  int nCues;
  char url[1400], ident[128], idioma[24], origem[96];
  uint64_t sessao;
  unsigned selecao;
} Pedido;
static Pedido pedido;

static int baixarPadrao(const char *url, long maxBytes, unsigned prazoMs,
                        int (*parar)(void *), void *u, char **corpo, long *n) {
  RedePedido p;
  RedeResposta r;
  int ok;
  memset(&p, 0, sizeof p);
  p.url = url; p.seguir = 1; p.prazo_ms = prazoMs;
  p.max_bytes = (size_t)maxBytes; p.parar = parar; p.parar_usuario = u;
  ok = rede_pedir(&p, &r);
  if (!ok || r.erro != REDE_OK || r.status < 200 || r.status > 299 || !r.corpo) {
    printf("[legenda2] download failed: http=%d err=%d curl=%d\n", r.status, (int)r.erro, r.curl_erro);
    fflush(stdout);
    rede_resposta_limpar(&r);
    return -1;
  }
  *corpo = r.corpo; *n = (long)r.n_corpo; r.corpo = NULL;
  rede_resposta_limpar(&r);
  return 0;
}
static Leg2Baixador baixador = baixarPadrao;
void legenda2_definir_baixador(Leg2Baixador b) {
  pthread_mutex_lock(&trava);
  baixador = b ? b : baixarPadrao;
  pthread_mutex_unlock(&trava);
}

typedef struct { uint64_t sessao; unsigned selecao; } Dono;
static int donoAtual(const Dono *d) {
  return !encerrar && d->sessao == sessao && d->selecao == selecao;
}
static int pararDownload(void *u) {
  int r;
  pthread_mutex_lock(&trava);
  r = !donoAtual((const Dono *)u);
  pthread_mutex_unlock(&trava);
  return r;
}

static unsigned agoraMs(void) {
  struct timespec ts;
  clock_gettime(CLOCK_MONOTONIC, &ts);
  return (unsigned)(ts.tv_sec * 1000u + ts.tv_nsec / 1000000u);
}

static const char *nomeEstado(Leg2Estado e) {
  return e == LEG2_ATIVA ? "active" : e == LEG2_FALHOU ? "failed"
       : e == LEG2_NAO_SUPORTADA ? "unsupported" : e == LEG2_CARREGANDO ? "loading" : "none";
}

static void *trabalhar(void *u) {
  (void)u;
  for (;;) {
    Pedido p;
    Dono d;
    Leg2Baixador b;
    char *bruto = NULL, *texto = NULL;
    long n = 0;
    int rc, nCues = 0;
    unsigned t0;
    Leg2Estado fim = LEG2_FALHOU;
    LegendaDocumento *novo = NULL, *velho = NULL;
    pthread_mutex_lock(&trava);
    while (!encerrar && !pedido.pendente) pthread_cond_wait(&sinal, &trava);
    if (encerrar) { pthread_mutex_unlock(&trava); return NULL; }
    p = pedido; pedido.cues = NULL; pedido.pendente = 0;
    b = baixador;
    pthread_mutex_unlock(&trava);
    d.sessao = p.sessao; d.selecao = p.selecao;
    t0 = agoraMs();
    if (p.cues) rc = 0;
    else rc = b(p.url, LEG2_MAX_BYTES, LEG2_PRAZO_MS, pararDownload, &d, &bruto, &n);
    if (!rc && bruto && n > LEG2_MAX_BYTES) rc = -1;   // a downloader that ignored the cap
    if (!rc && bruto && !pararDownload(&d)) {
      texto = legenda_utf8_idioma(bruto, n, p.idioma, p.url, NULL);
      if (texto && legenda_eh_ass(texto)) fim = LEG2_NAO_SUPORTADA;
    }
    if ((p.cues || texto) && fim != LEG2_NAO_SUPORTADA && !pararDownload(&d)) {
        LegendaDocumentoInfo info;
        memset(&info, 0, sizeof info);
        snprintf(info.idioma, sizeof info.idioma, "%s", p.idioma);
        snprintf(info.origem, sizeof info.origem, "%s", p.origem);
        snprintf(info.identidade, sizeof info.identidade, "%s", p.ident);
        info.sessao = p.sessao;
        info.flags = p.cues ? 0 : LEGENDA_DOC_COMPLETO;
        // Falas traduzidas ja sao texto puro, com o tempo e estilo originais.
        // Nunca interpretar a resposta como arquivo, marcacao ou novos tempos.
#ifdef NV_TESTE_PUBLICACAO_LEGENDA
        extern int falharAdocaoTraduzida(void);
        if (p.cues && falharAdocaoTraduzida()) free(p.cues);
        else
#endif
        novo = p.cues ? legenda_documento_adotar(p.cues, p.nCues, &info)
                      : legenda_documento_criar(texto, &info);
        p.cues = NULL;
        if (novo) legenda_documento_dados(novo, &nCues);
        if (novo && nCues > 0) fim = LEG2_ATIVA;
        else { legenda_documento_liberar(novo); novo = NULL; }
    }
    free(p.cues); free(bruto); free(texto);
    pthread_mutex_lock(&trava);
    if (donoAtual(&d)) {
      falhaPublicacao = traducao && fim != LEG2_ATIVA;
      if (!falhaPublicacao || !doc) {
        velho = doc; doc = novo; novo = NULL;
        estado = fim;
      }
      // English, no URL, no title, no file name.
      printf("[legenda2] second subtitle %s: bytes=%ld cues=%d ms=%u\n",
             nomeEstado(fim), n, nCues, agoraMs() - t0);
    } else {
      printf("[legenda2] stale result dropped (session/selection changed)\n");
    }
    fflush(stdout);
    pthread_mutex_unlock(&trava);
    legenda_documento_liberar(novo);
    legenda_documento_liberar(velho);
  }
}

static void garantirFio(void) {
  // Caller holds `trava`.
  if (fioCriado || encerrar) return;
  if (pthread_create(&fio, NULL, trabalhar, NULL) == 0) fioCriado = 1;
}

// Drops the selection/document. Caller holds `trava`; returns the document to
// release outside the lock.
static LegendaDocumento *limpar(void) {
  LegendaDocumento *d = doc;
  doc = NULL;
  selecao++;
  free(pedido.cues); pedido.cues = NULL;
  pedido.pendente = 0;
  estado = LEG2_NENHUMA;
  traducao = falhaPublicacao = 0;
  ident[0] = 0;
  offAuto = 0;
  return d;
}

void legenda2_reiniciar(void) {
  LegendaDocumento *d;
  pthread_mutex_lock(&trava);
  d = limpar();
  sessao++;
  if (!salvarAtraso) offManual = 0;   // the unbound loader keeps its original session contract
  pthread_mutex_unlock(&trava);
  legenda_notificar_troca();
  legenda_documento_liberar(d);
}

uint64_t legenda2_sessao(void) {
  uint64_t s;
  pthread_mutex_lock(&trava); s = sessao; pthread_mutex_unlock(&trava);
  return s;
}

static unsigned escolher(const char *identidade, const char *url, const char *idioma,
                          const char *origem, LegendaCue *cues, int n, unsigned dona) {
  LegendaDocumento *d;
  unsigned s;
  pthread_mutex_lock(&trava);
  // Uma resposta tardia tambem perde para uma acao de DESLIGAR a faixa.
  if (cues && (dona != selecao || (!traducao && estado != LEG2_NENHUMA))) {
    pthread_mutex_unlock(&trava);
    free(cues);
    return 0;
  }
  if (cues && traducao && estado == LEG2_ATIVA) {
    // Atualizacao da mesma faixa: preservar o quadro ate a troca atomica.
    selecao++;
    free(pedido.cues); pedido.cues = NULL; pedido.pendente = 0;
    d = NULL;
  } else d = limpar();
  if ((cues || (url && *url)) && identidade && *identidade) {
    snprintf(ident, sizeof ident, "%s", identidade);
    traducao = cues != NULL;
    falhaPublicacao = 0;
    if (!doc) estado = LEG2_CARREGANDO;
    snprintf(pedido.url, sizeof pedido.url, "%s", url ? url : "");
    snprintf(pedido.ident, sizeof pedido.ident, "%s", identidade);
    snprintf(pedido.idioma, sizeof pedido.idioma, "%s", idioma ? idioma : "");
    snprintf(pedido.origem, sizeof pedido.origem, "%s", origem ? origem : "");
    pedido.sessao = sessao;
    pedido.selecao = selecao;
    garantirFio();
    if (fioCriado) {
      pedido.cues = cues;
      pedido.nCues = n;
      cues = NULL;
      pedido.pendente = 1;
      pthread_cond_signal(&sinal);
    } else {
      falhaPublicacao = traducao;
      if (!doc) estado = LEG2_FALHOU;
    }
  }
  s = selecao;
  pthread_mutex_unlock(&trava);
  free(cues);
  legenda_documento_liberar(d);
  return s;
}

unsigned legenda2_escolher(const char *identidade, const char *url,
                           const char *idioma, const char *origem) {
  unsigned s = escolher(identidade, url, idioma, origem, NULL, 0, 0);
  legenda_notificar_troca();
  return s;
}

unsigned legenda2_selecao(void) {
  unsigned s;
  pthread_mutex_lock(&trava); s = selecao; pthread_mutex_unlock(&trava);
  return s;
}

unsigned legenda2_publicar_traducao(unsigned dona, const char *identidade, LegendaCue *cues, int n) {
  if (!cues || n <= 0 || !identidade || !*identidade) { free(cues); return 0; }
  return escolher(identidade, NULL, "por", "ia-traducao", cues, n, dona);
}

int legenda2_traduzida(void) {
  int r;
  pthread_mutex_lock(&trava); r = traducao && estado == LEG2_ATIVA; pthread_mutex_unlock(&trava);
  return r;
}

int legenda2_falas_traduzidas(int *erro) {
  int n = 0;
  pthread_mutex_lock(&trava);
  if (erro) *erro = falhaPublicacao;
  if (traducao && estado == LEG2_ATIVA) legenda_documento_dados(doc, &n);
  pthread_mutex_unlock(&trava);
  return n;
}

void legenda2_remover_traducao(void) {
  LegendaDocumento *d = NULL;
  pthread_mutex_lock(&trava);
  if (traducao) d = limpar();
  pthread_mutex_unlock(&trava);
  legenda_documento_liberar(d);
}

void legenda2_desligar(void) {
  LegendaDocumento *d;
  pthread_mutex_lock(&trava);
  d = limpar();
  pthread_mutex_unlock(&trava);
  legenda_notificar_troca();
  legenda_documento_liberar(d);
}

Leg2Estado legenda2_estado(void) {
  Leg2Estado e;
  pthread_mutex_lock(&trava); e = estado; pthread_mutex_unlock(&trava);
  return e;
}

// Leitura exclusiva da UI. Uma revogacao de perfil pode apagar a selecao
// em segundo plano. Entregar a UI uma copia estavel ate a proxima leitura.
const char *legenda2_identidade(void) {
  static char copia[sizeof ident];
  pthread_mutex_lock(&trava);
  memcpy(copia, ident, sizeof copia);
  pthread_mutex_unlock(&trava);
  return copia;
}

static int limitarManual(int ms) {
  return ms > LEG_ATRASO_MANUAL_MAX ? LEG_ATRASO_MANUAL_MAX : ms < -LEG_ATRASO_MANUAL_MAX ? -LEG_ATRASO_MANUAL_MAX : ms;
}
static int limitar(int ms) { return ms > 30000 ? 30000 : ms < -30000 ? -30000 : ms; }
void legenda2_vincular_atraso(int ms, Leg2SalvarAtraso salvar) {
  pthread_mutex_lock(&trava);
  offManual = limitarManual(ms);
  salvarAtraso = salvar;
  atrasoVinculo++;
  pthread_mutex_unlock(&trava);
}
void legenda2_atualizar_offset_manual(int ms) {
  pthread_mutex_lock(&trava); offManual = limitarManual(ms); pthread_mutex_unlock(&trava);
}
int legenda2_offset_manual(void) {
  int v;
  pthread_mutex_lock(&trava); v = offManual; pthread_mutex_unlock(&trava);
  return v;
}
void legenda2_definir_offset_manual(int ms) {
  Leg2SalvarAtraso salvar;
  unsigned vinculo;
  ms = limitarManual(ms);
  pthread_mutex_lock(&trava); salvar = salvarAtraso; vinculo = atrasoVinculo; pthread_mutex_unlock(&trava);
  // Settings may write to disk and publish the committed value back to us.
  // Neither filesystem work nor callbacks run while the subtitle lock is held.
  if (salvar && !salvar(ms)) return;
  pthread_mutex_lock(&trava);
  if (vinculo == atrasoVinculo) offManual = ms;
  pthread_mutex_unlock(&trava);
}
void legenda2_definir_offset_auto(int ms) {
  pthread_mutex_lock(&trava); offAuto = limitar(ms); pthread_mutex_unlock(&trava);
}
int legenda2_offset_total(void) {
  int v;
  pthread_mutex_lock(&trava);
  v = traducao ? 0 : limitarManual(offManual + offAuto);
  pthread_mutex_unlock(&trava);
  return v;
}

static LegendaDocumento *obterDocumento(int soManual) {
  LegendaDocumento *d = NULL;
  pthread_mutex_lock(&trava);
  if (doc && estado == LEG2_ATIVA && !(soManual && traducao))
    d = legenda_documento_reter(doc);
  pthread_mutex_unlock(&trava);
  return d;
}

LegendaDocumento *legenda2_documento(void) { return obterDocumento(0); }
LegendaDocumento *legenda2_documento_manual(void) { return obterDocumento(1); }

static double (*tempoMapa)(double);
void legenda2_definir_tempo(double (*tempo)(double)) {
  pthread_mutex_lock(&trava); tempoMapa = tempo; pthread_mutex_unlock(&trava);
}
static Leg2Relogio relogioSobTrava(void) {
  if (traducao) return (Leg2Relogio){0};
  // Atraso manual positivo exibe mais tarde. AutoSync já usa o sinal de busca.
  return (Leg2Relogio){tempoMapa, limitarManual(offAuto - offManual)};
}

Leg2Relogio legenda2_relogio(void) {
  pthread_mutex_lock(&trava);
  Leg2Relogio relogio = relogioSobTrava();
  pthread_mutex_unlock(&trava);
  return relogio;
}

int legenda2_cues(double posSeg, LegendaCue *dst, int max) {
  pthread_mutex_lock(&trava);
  LegendaDocumento *d = doc && estado == LEG2_ATIVA ? legenda_documento_reter(doc) : NULL;
  Leg2Relogio relogio = relogioSobTrava();
  pthread_mutex_unlock(&trava);
  if (!d) return 0;
  // Fora da trava: legsync tem a sua.
  if (relogio.mapa) posSeg = relogio.mapa(posSeg);
  int n = legenda_documento_cues(d, posSeg, relogio.offsetMs, dst, max);
  legenda_documento_liberar(d);
  return n;
}

void legenda2_encerrar(void) {
  LegendaDocumento *d;
  int juntar;
  pthread_mutex_lock(&trava);
  encerrar = 1;
  d = limpar();
  juntar = fioCriado; fioCriado = 0;
  pthread_cond_broadcast(&sinal);
  pthread_mutex_unlock(&trava);
  legenda_notificar_troca();
  if (juntar) pthread_join(fio, NULL);
  legenda_documento_liberar(d);
  pthread_mutex_lock(&trava);
  encerrar = 0;   // a later session may start again (tests)
  pthread_mutex_unlock(&trava);
}
