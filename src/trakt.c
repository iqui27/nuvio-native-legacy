#include "trakt.h"
#include "diario.h"
#include "provvinculo.h"
#include "perfisessao.h"
#include "vistoep.h"
#include "ajustes.h"
#include "artemetahub.h"
#include "descoberta.h"
#include "jsw.h"
#include "idioma.h"
#include "rede.h"
#include "metaprov.h"
#include "fichameta.h"
#include "js.h"
#include "nuvem.h"
#include "cwordem.h"
#include "traktscrobble.h"
#include "traktult.h"
#include "metaep.h"
#include "simkl.h"
#include "sha256.h"

extern int simkl_e_a_seguir(const char *) NV_PERFIL_OPCIONAL;
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <pthread.h>
#include <time.h>
#include <limits.h>
#include <stdint.h>
#include <math.h>
#include "provedorhttp.h"


static char token[128], cliente[80];
static _Atomic int ligado;
// Sessao confirmada morta (401 e o refresh tambem recusado): nenhum pedido
// autenticado sai ate um token novo (trakt_definir) — cada um era um 401 no log.
static _Atomic int sessaoMorta;
// Cabecalho e geracao pertencem a mesma credencial. Trocar/desvincular o
// Trakt no mesmo perfil tambem invalida respostas sem apagar provas da conta.
static pthread_mutex_t travaCred = PTHREAD_MUTEX_INITIALIZER;
static unsigned long long credGeracao = 1;
// Sob travaCred. So a restauracao de uma autorizacao local pode preencher.
static char notaVinculo[PROV_VINCULO_TAM];
static int notaPerfil;
static char filmesAtiv[40];
static unsigned long long filmesAtivMapa;
typedef struct {
  unsigned long long mapa, credencial;
  uint64_t sessao;
  char aut[200], chave[140];
} HistoricoPedido;
// The request owns its authentication. A response must also own the opening
// that issued it; profile A -> B -> A is not the same opening.
static HistoricoPedido historicoPedido(void) {
  HistoricoPedido p = {0};
  p.sessao = nv_perfil_sessao_ler();
  if (!nv_perfil_sessao_travar(p.sessao)) return p;
  p.mapa = cat_historico_geracao();
  pthread_mutex_lock(&travaCred);
  p.credencial = credGeracao;
  if (ligado && !sessaoMorta) {
    snprintf(p.aut, sizeof p.aut, "Authorization: Bearer %s", token);
    snprintf(p.chave, sizeof p.chave, "trakt-api-key: %s", cliente);
  }
  pthread_mutex_unlock(&travaCred);
  nv_perfil_sessao_destravar();
  return p;
}
// Lock order is profile opening -> credential -> leaf cache. Never HTTP.
static int pedidoCredTravar(HistoricoPedido p) {
  if (!nv_perfil_sessao_travar(p.sessao)) return 0;
  pthread_mutex_lock(&travaCred);
  if (p.credencial != credGeracao) {
    pthread_mutex_unlock(&travaCred); nv_perfil_sessao_destravar(); return 0;
  }
  return 1;
}
static int pedidoTravar(HistoricoPedido p) {
  if (!pedidoCredTravar(p)) return 0;
  if (p.mapa != cat_historico_geracao()) {
    pthread_mutex_unlock(&travaCred); nv_perfil_sessao_destravar(); return 0;
  }
  return 1;
}
static void pedidoDestravar(void) {
  pthread_mutex_unlock(&travaCred);
  nv_perfil_sessao_destravar();
}
static int historicoPedidoAtual(HistoricoPedido p) {
  if (!pedidoTravar(p)) return 0;
  pedidoDestravar();
  return 1;
}
// Protegido por travaCred. As respostas publicam com pedidoTravar e a cópia
// valida também a abertura e o mapa. O catálogo pode ser substituído à parte.
static TraktVisto *vistos;
static int nVistos, capVistos;
static unsigned revisaoVistos;
static uint64_t vistosSessao;
static unsigned long long vistosMapa;
#define VISTOS_BALDES (2 * TRAKT_VISTOS_MAX)
static int vistosIndice[VISTOS_BALDES];

static void vistosMudou(void) {
  __atomic_add_fetch(&revisaoVistos, 1u, __ATOMIC_RELEASE);
}
unsigned trakt_vistos_revisao(void) {
  return __atomic_load_n(&revisaoVistos, __ATOMIC_ACQUIRE);
}
static void vistosLimpar(void) {
  if (!nVistos) return;
  free(vistos);
  vistos = NULL;
  nVistos = capVistos = 0;
  memset(vistosIndice, 0, sizeof vistosIndice);
  vistosMudou();
}
static void vistosGuardar(const TraktVisto *v, HistoricoPedido pedido) {
  if (!v->imdb[0] || !v->titulo[0]) return;
  if (vistosSessao != pedido.sessao || vistosMapa != pedido.mapa) {
    vistosLimpar();
    vistosSessao = pedido.sessao;
    vistosMapa = pedido.mapa;
  }
  unsigned h = (unsigned)v->serie;
  for (const unsigned char *p = (const unsigned char *)v->imdb; *p; p++)
    h = h * 33u + *p;
  h %= VISTOS_BALDES;
  while (vistosIndice[h]) {
    TraktVisto *antigo = &vistos[vistosIndice[h] - 1];
    if (antigo->serie == v->serie && !strcmp(antigo->imdb, v->imdb)) {
      if (strcmp(antigo->titulo, v->titulo) || strcmp(antigo->genero, v->genero) ||
          strcmp(antigo->ano, v->ano) || antigo->quandoMs != v->quandoMs) {
        *antigo = *v;
        vistosMudou();
      }
      return;
    }
    h = (h + 1) % VISTOS_BALDES;
  }
  if (nVistos == TRAKT_VISTOS_MAX) return;
  if (nVistos == capVistos) {
    int cap = capVistos ? capVistos * 2 : 128;
    TraktVisto *novo = realloc(vistos, (size_t)cap * sizeof *novo);
    if (!novo) return;
    vistos = novo;
    capVistos = cap;
  }
  vistos[nVistos++] = *v;
  vistosIndice[h] = nVistos;
  vistosMudou();
}
static int vistosComparar(const void *a, const void *b) {
  const TraktVisto *va = a, *vb = b;
  int cmp = strcmp(va->imdb, vb->imdb);
  return cmp ? cmp : va->serie - vb->serie;
}
TraktVisto *trakt_vistos_snapshot(int *n) {
  uint64_t sessao = nv_perfil_sessao_ler();
  TraktVisto *copia = NULL;
  *n = 0;
  if (!nv_perfil_sessao_travar(sessao)) return NULL;
  pthread_mutex_lock(&travaCred);
  if (nVistos && vistosSessao == sessao && vistosMapa == cat_historico_geracao()) {
    copia = malloc((size_t)nVistos * sizeof *copia);
    if (copia) {
      memcpy(copia, vistos, (size_t)nVistos * sizeof *copia);
      *n = nVistos;
    }
  }
  pthread_mutex_unlock(&travaCred);
  nv_perfil_sessao_destravar();
  if (copia) qsort(copia, (size_t)*n, sizeof *copia, vistosComparar);
  return copia;
}
unsigned long long trakt_credencial_geracao(void) {
  unsigned long long g;
  pthread_mutex_lock(&travaCred); g = credGeracao; pthread_mutex_unlock(&travaCred);
  return g;
}
int trakt_historico_aplicar(const char *id, const char *tipo, int visto,
                            unsigned long long mapa, unsigned long long credencial) {
  HistoricoPedido p = { .mapa = mapa, .credencial = credencial,
                         .sessao = nv_perfil_sessao_ler() };
  if (!pedidoTravar(p)) return 0;
  int atual = cat_historico_definir_se_geracao(id, tipo, visto, p.mapa);
  pedidoDestravar();
  return atual;
}
static int historicoDefinirPedido(const char *id, const char *tipo, int visto,
                                   HistoricoPedido p) {
  if (!pedidoTravar(p)) return 0;
  int atual = cat_historico_definir_se_geracao(id, tipo, visto, p.mapa);
  pedidoDestravar();
  return atual;
}

// Estado da ultima escrita iniciada pelo menu. O corpo de um POST nao e prova
// de sucesso: o Trakt tambem devolve corpo em 4xx. O consumidor usa este
// estado para so espelhar a intencao local depois de um HTTP 2xx.
enum { TK_OP_NENHUMA, TK_OP_PENDENTE, TK_OP_CONFIRMADA, TK_OP_FALHA };
enum { TK_OP_LISTA = 1, TK_OP_HISTORICO = 2 };
static volatile int listaEstado, historicoEstado;

// Mantem o contrato antigo (so IMDb) sem perder o tipo quando o item ja esta
// no catalogo. O sufixo de episodio continua sendo um fallback para chamadas
// antigas feitas antes de o catalogo estar montado.
extern const char *cat_tipo_por_imdb(const char *imdb);
extern void cat_historico_definir_id(const char *imdb, const char *tipo, int visto);

static const char *tipo_item(const char *tipo, const char *imdb) {
  if (tipo && (!strcmp(tipo, "series") || !strcmp(tipo, "show"))) return "series";
  if (tipo && !strcmp(tipo, "movie")) return "movie";
  return cat_tipo_por_imdb(imdb);
}
static pthread_mutex_t travaLista = PTHREAD_MUTEX_INITIALIZER;
static pthread_mutex_t travaHistorico = PTHREAD_MUTEX_INITIALIZER;

static void estadoEscrever(volatile int *estado, int valor) {
  __atomic_store_n(estado, valor, __ATOMIC_RELEASE);
}

static int estadoLer(const volatile int *estado) {
  return __atomic_load_n(estado, __ATOMIC_ACQUIRE);
}

// Request ownership follows the calling thread to rede's URL-only 401
// notification. pthread keys also work on older Tizen loaders without TLS.
typedef struct { uint64_t sessao; unsigned long long credencial; } DonoHttp;
static pthread_once_t donoHttpUmaVez = PTHREAD_ONCE_INIT;
static pthread_key_t donoHttpChave;
static int donoHttpPronto;
static void donoHttpCriar(void) { donoHttpPronto = pthread_key_create(&donoHttpChave, free) == 0; }
static void donoHttpDefinir(HistoricoPedido p) {
  pthread_once(&donoHttpUmaVez, donoHttpCriar);
  if (!donoHttpPronto) return;
  DonoHttp *d = pthread_getspecific(donoHttpChave);
  if (!d) {
    d = malloc(sizeof *d);
    if (!d || pthread_setspecific(donoHttpChave, d)) { free(d); return; }
  }
  d->sessao = p.sessao; d->credencial = p.credencial;
}

// A dispatched action may finish for the outgoing profile using only the
// copied token; its completion must never publish into a different opening.
static int cabecalhosCongelados(HistoricoPedido p, const char **cab,
                                char *aut, size_t nAut, char *chave, size_t nChave) {
  if (!p.aut[0]) return 0;
  donoHttpDefinir(p);
  snprintf(aut, nAut, "%s", p.aut); snprintf(chave, nChave, "%s", p.chave);
  cab[0] = aut; cab[1] = "trakt-api-version: 2"; cab[2] = chave; cab[3] = NULL;
  return 1;
}

static int cabecalhosPedido(HistoricoPedido p, const char **cab,
                            char *aut, size_t nAut, char *chave, size_t nChave) {
  if (!p.aut[0] || !historicoPedidoAtual(p)) return 0;
  donoHttpDefinir(p);
  snprintf(aut, nAut, "%s", p.aut);
  snprintf(chave, nChave, "%s", p.chave);
  cab[0] = aut; cab[1] = "trakt-api-version: 2"; cab[2] = chave; cab[3] = NULL;
  return 1;
}

// API pequena e interna ao port: a declaracao fica no consumidor porque o
// contrato publico historico de trakt_watchlist/trakt_assistido continua void.
int trakt_operacao_estado(int tipo) {
  if (tipo == TK_OP_LISTA) return estadoLer(&listaEstado);
  if (tipo == TK_OP_HISTORICO) return estadoLer(&historicoEstado);
  return TK_OP_NENHUMA;
}

int trakt_conta_assinatura(char out[65]) {
  char copia[128];
  Sha s;
  unsigned char dig[32];
  if (!out) return 0;
  out[0] = 0;
  pthread_mutex_lock(&travaCred);
  snprintf(copia, sizeof copia, "%s", ligado ? token : "");
  pthread_mutex_unlock(&travaCred);
  if (!copia[0]) return 0;
  sha_ini(&s);
  sha_add(&s, (const unsigned char *)copia, strlen(copia));
  sha_fim(&s, dig);
  hex(dig, 32, out);
  memset(copia, 0, sizeof copia);
  memset(dig, 0, sizeof dig);
  memset(&s, 0, sizeof s);
  return 1;
}

#ifdef NV_SHOT_HOOKS
// Flag de captura (tests/fluxo02_3a6_shot.c): o menu More da prancha lista
// "Add to a list" com a conta Trakt presente, sem rede nenhuma no harness.
static int shotAtivoTrakt;
void trakt_shot_ativo(int v) { shotAtivoTrakt = v; }
#endif
int trakt_ativo(void) {
#ifdef NV_SHOT_HOOKS
  if (shotAtivoTrakt) return 1;
#endif
  return ligado;
}
int trakt_aguardando(void) { return provedorEspera(); }

void trakt_sessao_morta(void) {
  pthread_mutex_lock(&travaCred);
  if (ligado && !sessaoMorta) {
    sessaoMorta = 1;
    printf("[trakt] sessao expirada: sem pedidos ate reconectar\n");
  }
  pthread_mutex_unlock(&travaCred);
}
int trakt_sessao_e_morta(void) { return sessaoMorta; }

// Definida junto de trakt_social; declarada aqui porque trakt_definir a chama.
void trakt_social_reavaliar(void);

// A CREDENCIAL FOI RECUSADA (HTTP 401). O 401 so chegava ao log — a tela
// seguia dizendo "conectado" e o dono so percebia quando o "Continuar
// assistindo" nao vinha. Quem avisa e a camada de rede (rede_avisar_401),
// porque o 401 pode vir de qualquer chamada — continuar, historico, extras.
// traktauth_passo e quem age: tenta renovar pelo refresh guardado e, se o
// refresh tambem morreu, derruba o estado para invalido.
static volatile int credRecusada;
static void avisoHttp401(const char *url) {
  // /oauth/* responde 401 por credencial de APLICATIVO ruim — e problema do
  // pacote, nao da sessao do usuario.
  //
  // .../activities TAMBEM NAO E PROVA DE NADA. MEDIDO na LG com o token bom
  // desta TV: friends/activities e following/activities respondem 401 SEMPRE
  // (o feed agregado exige um escopo que esta conta nao tem), enquanto
  // sync/playback, sync/history e as listas respondem 200 com o MESMO token.
  // Como este aviso disparava neles, TODO arranque marcava "credencial
  // recusada", gastava o refresh token (que o Trakt gira a cada uso) e ainda
  // pedia remontagem da home. O fallback honesto ja existe em socialPorSeguidos.
  if (!strstr(url, "api.trakt.tv") || strstr(url, "/oauth/") ||
      strstr(url, "/activities")) return;
  trakt_http_recusada();
}

void trakt_http_recusada(void) {
  pthread_once(&donoHttpUmaVez, donoHttpCriar);
  if (!donoHttpPronto) return;
  DonoHttp *d = pthread_getspecific(donoHttpChave);
  if (!d || !nv_perfil_sessao_travar(d->sessao)) return;
  pthread_mutex_lock(&travaCred);
  if (d->credencial == credGeracao && ligado && !estadoLer(&credRecusada)) {
    estadoEscrever(&credRecusada, 1);
    printf("[trakt] HTTP 401: credencial recusada — renovacao pendente\n");
    fflush(stdout);
  }
  pthread_mutex_unlock(&travaCred);
  nv_perfil_sessao_destravar();
}
int trakt_recusada(void) { return estadoLer(&credRecusada); }
static pthread_once_t aviso401UmaVez = PTHREAD_ONCE_INIT;
static void aviso401Registrar(void) { rede_avisar_401(avisoHttp401); }

// As tabelas da ultima leitura (definidas mais abaixo, junto de quem as
// preenche). Os contadores ficam aqui porque trakt_esquecer os zera.
static int nUlt, nProxIds, nPlay, nEpVistos;
// play[]/nPlay: trakt_continuar (fio da sincronizacao) zera e reescreve;
// trakt_playback_remover (fio do menu, tirarremoto) le e apaga. Trava FOLHA:
// ninguem toma outra trava com ela na mao, e nunca atravessa uma chamada de rede.
static pthread_mutex_t playTrava = PTHREAD_MUTEX_INITIALIZER;
static void proxMemLimpar(void);   // memoria do "a seguir" (mais abaixo)
static void escritasAbrirSessao(void);
static void escritasEsquecerOperacoes(void);

void trakt_abrir_sessao(void) {
  pthread_mutex_lock(&travaCred);
  if (!++credGeracao) ++credGeracao;
  filmesAtiv[0] = 0;
  vistosLimpar();
  nUlt = nProxIds = nEpVistos = 0;
  pthread_mutex_lock(&playTrava); nPlay = 0; pthread_mutex_unlock(&playTrava);
  proxMemLimpar();
  pthread_mutex_unlock(&travaCred);
  escritasAbrirSessao();
  estadoEscrever(&credRecusada, 0);
  trakt_social_reavaliar();
}

void trakt_descartar_sessao(void) {
  int listaPendente = estadoLer(&listaEstado) == TK_OP_PENDENTE;
  int histPendente = estadoLer(&historicoEstado) == TK_OP_PENDENTE;
  pthread_mutex_lock(&travaCred);
  notaVinculo[0] = 0;
  pthread_mutex_unlock(&travaCred);
  trakt_abrir_sessao();
  if (listaPendente) estadoEscrever(&listaEstado, TK_OP_FALHA);
  if (histPendente) estadoEscrever(&historicoEstado, TK_OP_FALHA);
  pthread_mutex_lock(&travaCred);
  sessaoMorta = 0;
  token[0] = cliente[0] = 0;
  ligado = 0;
  pthread_mutex_unlock(&travaCred);
  printf("[trakt] credencial esquecida\n");
}

void trakt_esquecer(void) {
  trakt_descartar_sessao();
  // Saida da conta (sync.c): revogacao de TODOS os perfis. A desconexao de
  // um perfil so (traktauth_desconectar) NAO passa por aqui — ela revoga
  // escopada ao perfil e descarta so a sessao em uso.
  if (diario_provedor_revogar(0, -1) < 0)
    printf("[trakt] reenvio de notas isolado: revogacao sem marca confirmada\n");
}

int trakt_credencial_igual(const char *tk, const char *cli) {
  int igual;
  pthread_mutex_lock(&travaCred);
  const char *c = (cli && *cli) ? cli : cliente;
  igual = ligado && tk && *tk && strlen(tk) < sizeof token &&
    !strcmp(token, tk) && !strcmp(cliente, c);
  pthread_mutex_unlock(&travaCred);
  return igual;
}

static int definirInterno(const char *tk, const char *cli, int perfil, const char *vinculo) {
  if (!tk || !*tk || strlen(tk) >= sizeof token ||
      (cli && strlen(cli) >= sizeof cliente)) return 0;
  pthread_mutex_lock(&travaCred);
  if (!++credGeracao) ++credGeracao;
  sessaoMorta = 0;
  filmesAtiv[0] = 0;   // conta nova: o mapa de filmes vistos vem de novo
  vistosLimpar();
  snprintf(token, sizeof token, "%s", tk);
  if (cli && *cli) snprintf(cliente, sizeof cliente, "%s", cli);
  ligado = token[0] && cliente[0];
  notaPerfil = perfil;
  notaVinculo[0] = 0;
  if (ligado && vinculo && strlen(vinculo) == sizeof notaVinculo - 1)
    memcpy(notaVinculo, vinculo, sizeof notaVinculo);
  int ativo = ligado;
  nUlt = nProxIds = nEpVistos = 0;
  pthread_mutex_lock(&playTrava); nPlay = 0; pthread_mutex_unlock(&playTrava);
  proxMemLimpar();
  escritasEsquecerOperacoes();
  pthread_mutex_unlock(&travaCred);
  // Token NOVO limpa a marca de recusa — e o mesmo caminho por onde a
  // renovacao (traktauth) e o pareamento novo chegam.
  estadoEscrever(&credRecusada, 0);
  trakt_social_reavaliar();
  pthread_once(&aviso401UmaVez, aviso401Registrar);
  printf("[trakt] credencial da conta: %s\n",
         ativo ? "ativa" : "sem client id do aplicativo (ver tools/env.sh)");
  return ativo;
}

int trakt_definir(const char *tk, const char *cli) {
  if (!definirInterno(tk, cli, 0, NULL)) return 0;
  if (diario_provedor_revogar(0, 0) < 0)
    printf("[trakt] credencial ativa sem reenvio de notas: marca indisponivel\n");
  return 1;
}

int trakt_definir_restauracao(const char *tk, const char *cli, int perfil, const char *vinculo) {
  return definirInterno(tk, cli, perfil, vinculo);
}


int trakt_cabecalhos(const char **cab, char *aut, size_t nAut,
                     char *chave, size_t nChave) {
  HistoricoPedido pedido = historicoPedido();
  return cabecalhosPedido(pedido, cab, aut, nAut, chave, nChave);
}

// A chave do APLICATIVO, venha ela de onde vier. Duas fontes e nesta ordem:
// o `cliente` deste modulo (vinculo desta TV, ou art/trakt.txt) e, faltando
// ele, a chave compilada no pacote que nuvem.c guarda. A segunda e a que
// interessa aqui: e a unica que existe em quem nunca vinculou conta nenhuma.
int trakt_cabecalhos_publicos(const char **cab, char *chave, size_t nChave) {
  pthread_mutex_lock(&travaCred);
  const char *k = cliente[0] ? cliente : nuvem_trakt_cliente();
  int ok = k && k[0];
  if (ok) snprintf(chave, nChave, "trakt-api-key: %s", k);
  pthread_mutex_unlock(&travaCred);
  if (!ok) return 0;
  cab[0] = "trakt-api-version: 2"; cab[1] = chave; cab[2] = NULL;
  return 1;
}

int trakt_carregar(const char *dirArte) {
  char caminho[600], linha[300], *tab;
  FILE *f;
  // Vinculo feito NESTA TV (traktauth_carregar, que roda antes) ganha do
  // arquivo do pacote. MEDIDO: art/trakt.txt de desenvolvimento, com token de
  // 31/08 ja vencido, sobrescrevia o token recem-autorizado a cada arranque e
  // tudo do Trakt voltava a 401 — "autorizei e continua sem".
  if (token[0]) { printf("[trakt] vinculo deste perfil mantido; arquivo do pacote ignorado\n"); return 1; }
  snprintf(caminho, sizeof caminho, "%s/trakt.txt", dirArte ? dirArte : ".");
  f = fopen(caminho, "r");
  if (!f) { printf("[trakt] sem %s\n", caminho); return 0; }
  if (fgets(linha, sizeof linha, f)) {
    char *fim;
    tab = strchr(linha, '\t');
    if (tab) {
      *tab = 0;
      snprintf(cliente, sizeof cliente, "%s", tab + 1);
      fim = cliente + strlen(cliente);
      while (fim > cliente && (fim[-1] == '\n' || fim[-1] == '\r')) *--fim = 0;
    }
    snprintf(token, sizeof token, "%s", linha);
  }
  fclose(f);
  ligado = token[0] && cliente[0];
  // O ouvinte de 401 tambem vale para a credencial do PACOTE: este caminho nao
  // passa por trakt_definir, e sem o registro a sessao morta do arquivo seguia
  // invisivel — exatamente o caso que o dono relatou.
  pthread_once(&aviso401UmaVez, aviso401Registrar);
  printf("[trakt] %s\n", ligado ? "credencial carregada" : "credencial incompleta");
  return ligado;
}


// A PRIMEIRA URL DE UMA LISTA DE IMAGENS do bloco "images" do Trakt.
//
// `?extended=full` ja devolve, dentro de cada movie/show, um objeto assim:
//   "images":{"logo":["media.trakt.tv/.../x.png.webp"],"fanart":[...],
//             "poster":[...],"thumb":[],"banner":[],"clearart":[]}
// MEDIDO na LG: os 39 itens de /sync/playback traziam poster e fanart, 37
// traziam logo. Cada uma dessas artes custava um GET ao Cinemeta que agora nao
// precisa acontecer.
//
// js_texto nao serve: o valor e um ARRAY de strings, nao uma string. As URLs
// vem SEM esquema ("media.trakt.tv/..."), entao o https:// e colado aqui.
static int imagemTrakt(const char *bloco, const char *fim, const char *chave,
                       char *dst, size_t n) {
  char alvo[24];
  const char *img, *p, *ini;
  size_t L;
  if (!bloco || !dst || !n) return 0;
  img = strstr(bloco, "\"images\"");
  if (!img || (fim && img >= fim)) return 0;
  snprintf(alvo, sizeof alvo, "\"%s\"", chave);
  p = strstr(img, alvo);
  if (!p || (fim && p >= fim)) return 0;
  p = strchr(p + strlen(alvo), '[');
  if (!p) return 0;
  // Lista VAZIA ("thumb":[]) nao e arte: nao inventar uma.
  while (*++p && (unsigned char)*p <= ' ') { }
  if (*p != '"') return 0;
  ini = ++p;
  while (*p && *p != '"') p++;
  L = (size_t)(p - ini);
  if (!L || L + 9 >= n) return 0;
  if (!strncmp(ini, "http", 4)) snprintf(dst, n, "%.*s", (int)L, ini);
  else                          snprintf(dst, n, "https://%.*s", (int)L, ini);
  return 1;
}

// O QUE O PROPRIO TRAKT JA MANDOU, aproveitado em vez de rebaixado.
// Preenche arte, sinopse e a legenda (ano/duracao/minutos que faltam) a partir
// do bloco movie/show de `?extended=full`. Quem sai daqui com poster, backdrop
// e sinopse nao volta ao Cinemeta — ver a guarda em trakt_enfeitar_lote.
static void doBlocoTrakt(CatItem *d, const char *bloco, const char *fim,
                         const char *tipo) {
  int minutos, ano;
  if (!bloco) return;
  imagemTrakt(bloco, fim, "poster", d->poster, sizeof d->poster);
  imagemTrakt(bloco, fim, "fanart", d->backdrop, sizeof d->backdrop);
  snprintf(d->backdropTrakt, sizeof d->backdropTrakt, "%s", d->backdrop);
  imagemTrakt(bloco, fim, "logo",   d->logo,     sizeof d->logo);
  if (!d->backdrop[0] && strlen(d->poster) < sizeof d->backdrop)
    snprintf(d->backdrop, sizeof d->backdrop, "%s", d->poster);
  if (!d->sinopse[0]) js_texto(bloco, fim, "overview", d->sinopse, sizeof d->sinopse);
  minutos = js_int(bloco, fim, "runtime", 0.0);
  ano     = js_int(bloco, fim, "year", 0.0);
  if (ano > 0 || minutos > 0) {
    char a[16] = "", r[16] = "";
    if (ano > 0)     snprintf(a, sizeof a, "%d", ano);
    if (minutos > 0) snprintf(r, sizeof r, "%d min", minutos);
    snprintf(d->meta, sizeof d->meta, "%s%s%s", a,
             (a[0] && r[0]) ? "  \xc2\xb7  " : "", r);
  }
  // Mesma conta de enfeitar: a porcentagem e do Trakt, a duracao e daqui.
  if (minutos > 0) {
    if (d->progresso > 0 && d->progresso < 100)
      d->restanteMin = minutos - (minutos * d->progresso) / 100;
    else if (d->progresso == 0)
      d->restanteMin = minutos;
  }
  // ROTULO DE TIPO PASSA PELA TABELA. Este campo vai direto para a tela (a
  // linha "Programa de TV · 2025 · 51 min" do destaque), e composto ele nunca
  // casa com chave — o mesmo motivo que ja esta escrito em contalib.c, que
  // corrigiu a metade dele. Com o app em ingles a linha saia em portugues.
  snprintf(d->genero, sizeof d->genero, "%s",
           i18n((tipo && !strcmp(tipo, "series")) ? "Programa de TV" : "Filme"));
  // CLASSIFICACAO SO COM VALOR REAL (#243). Aqui havia um "14" cravado: era o
  // unico selo que sobrava numa linha de Continuar assistindo e nao era o do
  // titulo. O Trakt manda `certification` no bloco (extended=full); sem ele, vazio.
  if (!d->classificacao[0]) {
    char cert[sizeof d->classificacao] = "";
    if (js_texto(bloco, fim, "certification", cert, sizeof cert) && cert[0])
      snprintf(d->classificacao, sizeof d->classificacao, "%s", cert);
  }
}

// Arte e sinopse por id do IMDb. O Trakt devolve so identificadores e
// progresso; quem tem imagem e o Cinemeta, que e o mesmo indice que os addons
// usam — entao o que aparece na tela e o que da para pedir fonte.
// O ULTIMO EPISODIO VISTO DE CADA SERIE, pelo historico (issue #66).
//
// /sync/playback so traz o que esta PAUSADO no meio. Quem assiste um episodio
// ate o fim e para ali nao tem registro de playback — e a serie sumia de
// "Continuar assistindo" ate o proximo episodio ser comecado em algum lugar.
// E o "missing shows" do relato. O historico (/sync/history, que este ciclo
// ja baixa para marcar vistos) diz qual foi o ultimo episodio visto de cada
// serie; o proximo dele e o "a seguir". Tabela lateral e nao campo em
// CatItem, pelo motivo dito em `play[]`: sizeof(CatItem) e o cabecalho do
// cache em disco.
#define TK_ULT_MAX 64
// TkUltimo e a regra de empate: traktult.h (issue #213).
static TkUltimo *ult;   // nUlt: ver trakt_esquecer
static int ultCap;
// Keep Trakt-confirmed episodes distinct from guesses that metadata must validate.
typedef struct { char id[32]; int confirmado; } TkProximo;
static TkProximo proxIds[TK_ULT_MAX];   // nProxIds: ver trakt_esquecer

/* O historico reduzido a um episodio por serie serve ao "a seguir", mas nao
 * prova a conclusao de um episodio anterior depois que o seguinte tambem foi
 * visto. Guarda-se aqui cada evento episodico da mesma resposta (o endpoint ja
 * vem limitado aos mais recentes), com o instante; a checagem de retomada
 * consulta o episodio exato, inclusive depois de uma sequencia de concluidos. */
#define TK_EPVISTO_MAX 256
typedef struct {
  char imdb[24];
  int temporada, episodio;
  long long quandoMs;
  int tvdbEp;
} TkEpVisto;
static TkEpVisto epVistos[TK_EPVISTO_MAX];   // nEpVistos: ver trakt_esquecer
static void epvisto_anotar(TkEpVisto *v, int *n, int max, const char *imdb,
                           int t, int e, long long ms, int tvdbEp) {
  int i;
  if (!imdb || !imdb[0] || e <= 0 || ms <= 0) return;
  for (i = 0; i < *n; i++) {
    if (strcmp(v[i].imdb, imdb)) continue;
    int mesmo = (tvdbEp > 0 && v[i].tvdbEp > 0)
        ? v[i].tvdbEp == tvdbEp
        : v[i].temporada == t && v[i].episodio == e;
    if (mesmo) {
      if (ms > v[i].quandoMs) {
        v[i].quandoMs = ms;
        if (tvdbEp > 0) v[i].tvdbEp = tvdbEp;
      }
      return;
    }
  }
  if (*n >= max) return;
  snprintf(v[*n].imdb, sizeof v[*n].imdb, "%s", imdb);
  v[*n].temporada = t; v[*n].episodio = e;
  v[*n].quandoMs = ms; v[*n].tvdbEp = tvdbEp;
  (*n)++;
}
static int ehProximo(const char *id) {
  int i, achou = 0;
  pthread_mutex_lock(&travaCred);
  for (i = 0; i < nProxIds && !achou; i++)
    if (!strcmp(proxIds[i].id, id)) achou = proxIds[i].confirmado ? 2 : 1;
  pthread_mutex_unlock(&travaCred);
  return achou;
}
int trakt_e_a_seguir(const char *id) { return id && ehProximo(id) != 0; }
int trakt_cw_concluiu_tvdb(const char *id, int tvdbEp, long long progressoMs) {
  char base[24]; int t = 0, e = 0, i;
  const char *sep = id ? strchr(id, ':') : NULL;
  if (!sep || sscanf(sep + 1, "%d:%d", &t, &e) != 2) return 0;
  snprintf(base, sizeof base, "%.*s", (int)(sep - id), id);
  int concluiu = 0;
  pthread_mutex_lock(&travaCred);
  if (nEpVistos) {
    for (i = 0; i < nEpVistos && !concluiu; i++)
      concluiu = !strcmp(epVistos[i].imdb, base) && epVistos[i].quandoMs > progressoMs &&
          ((tvdbEp > 0 && epVistos[i].tvdbEp > 0) ? epVistos[i].tvdbEp == tvdbEp :
           (epVistos[i].temporada == t && epVistos[i].episodio == e));
  } else {
    for (i = 0; i < nUlt && !concluiu; i++)
      concluiu = !strcmp(ult[i].imdb, base) && ult[i].quandoMs > progressoMs &&
          ((tvdbEp > 0 && ult[i].tvdbEp > 0) ? ult[i].tvdbEp == tvdbEp :
           (ult[i].temporada == t && ult[i].episodio == e));
  }
  pthread_mutex_unlock(&travaCred);
  return concluiu;
}
int trakt_cw_concluiu(const char *id, long long progressoMs) {
  const char *sep = id ? strchr(id, ':') : NULL;
  int t = 0, e = 0, tvdb = 0;
  if (sep && sscanf(sep + 1, "%d:%d", &t, &e) == 2) {
    int indice = cat_indice_titulo(id, -1);
    if (indice >= 0) tvdb = cat_episodio_tvdb_qualquer(indice, id, t, e);
  }
  return trakt_cw_concluiu_tvdb(id, tvdb, progressoMs);
}
#ifdef NV_TEST_TRAKT_HOOKS
void trakt_teste_registrar_visto_tvdb(const char *id, int t, int e, long long ms, int tvdbEp) {
  pthread_mutex_lock(&travaCred);
  if (nUlt >= ultCap) {
    int cap = ultCap ? ultCap * 2 : TK_ULT_MAX;
    TkUltimo *novo = realloc(ult, sizeof *ult * (size_t)cap);
    if (novo) { ult = novo; ultCap = cap; }
  }
  if (nUlt < ultCap) tk_ult_anotar(ult, &nUlt, ultCap, id, t, e, ms);
  epvisto_anotar(epVistos, &nEpVistos, TK_EPVISTO_MAX, id, t, e, ms, tvdbEp);
  pthread_mutex_unlock(&travaCred);
}
void trakt_teste_registrar_visto(const char *id, int t, int e, long long ms) {
  trakt_teste_registrar_visto_tvdb(id, t, e, ms, 0);
}
#endif
// OBRAS JA TENTADAS NO CINEMETA PARA A NOTA, nesta sessao (#243). Sem isto, quem
// o Cinemeta nao da nota (ou que estoura o tempo) voltava a rede a cada refacao
// da fileira. Tentou uma vez (achou, sem nota ou falhou), conta como satisfeito.
#define TK_TENTADAS_MAX 64
static char tentadas[TK_TENTADAS_MAX][24];
static int nTentadas, proxTentada;
static pthread_mutex_t tentadasTrava = PTHREAD_MUTEX_INITIALIZER;
static void obraBase(const char *imdb, char *out, size_t n) {
  size_t i = 0;
  while (imdb[i] && imdb[i] != ':' && i + 1 < n) { out[i] = imdb[i]; i++; }
  out[i] = 0;
}
static int jaTentada(const char *imdb) {
  char b[24]; int i, r = 0;
  obraBase(imdb, b, sizeof b);
  pthread_mutex_lock(&tentadasTrava);
  for (i = 0; i < nTentadas && !r; i++) r = !strcmp(tentadas[i], b);
  pthread_mutex_unlock(&tentadasTrava);
  return r;
}
static void marcarTentada(const char *imdb) {
  char b[24];
  obraBase(imdb, b, sizeof b);
  if (jaTentada(imdb)) return;
  pthread_mutex_lock(&tentadasTrava);
  if (nTentadas < TK_TENTADAS_MAX) snprintf(tentadas[nTentadas++], sizeof tentadas[0], "%s", b);
  else { snprintf(tentadas[proxTentada], sizeof tentadas[0], "%s", b);
         proxTentada = (proxTentada + 1) % TK_TENTADAS_MAX; }
  pthread_mutex_unlock(&tentadasTrava);
}

// MEMORIA DAS FICHAS DO CATALOGO (B2, arranque). O log da C9 mostra os MESMOS
// ids sendo baixados de novo a cada volta da descoberta (tt4955642 tres vezes
// nos primeiros 40 s, a lista inteira do "Continuar" refeita 3x): cada volta
// pagava de novo uma ficha por titulo, ~12-20 GETs, para o texto e a duracao que
// nao mudam em minutos. Guarda o corpo por (tipo, id, idioma) por 15 min, no
// maximo 24 fichas e so as de ate 256 KB (o videos[] de serie longa e grande).
// Falha nunca e guardada: o proximo ciclo tenta a rede de novo.
#define TK_FICHA_MAX 24
#define TK_FICHA_TTL_S 900
#define TK_FICHA_BYTES (256 * 1024)
static struct { char chave[64]; char *corpo; time_t quando; } fichas[TK_FICHA_MAX];
static int fichaProx;
static pthread_mutex_t fichaTrava = PTHREAD_MUTEX_INITIALIZER;

static char *fichaChave(char *k, size_t n, const char *tipo, const char *id) {
  snprintf(k, n, "%s/%s/%s", tipo, id, metaprov_idioma());
  return k;
}
static char *fichaBuscar(const char *tipo, const char *id) {
  char k[64], *r = NULL;
  int i;
  fichaChave(k, sizeof k, tipo, id);
  pthread_mutex_lock(&fichaTrava);
  for (i = 0; i < TK_FICHA_MAX && !r; i++)
    if (fichas[i].corpo && !strcmp(fichas[i].chave, k) &&
        time(NULL) - fichas[i].quando < TK_FICHA_TTL_S)
      r = strdup(fichas[i].corpo);
  pthread_mutex_unlock(&fichaTrava);
  return r;
}
static void fichaGuardar(const char *tipo, const char *id, const char *corpo) {
  char k[64], *c;
  int i;
  if (!corpo || strlen(corpo) > TK_FICHA_BYTES) return;
  c = strdup(corpo);
  if (!c) return;
  fichaChave(k, sizeof k, tipo, id);
  pthread_mutex_lock(&fichaTrava);
  for (i = 0; i < TK_FICHA_MAX; i++)
    if (fichas[i].corpo && !strcmp(fichas[i].chave, k)) break;
  if (i == TK_FICHA_MAX) { i = fichaProx; fichaProx = (fichaProx + 1) % TK_FICHA_MAX; }
  free(fichas[i].corpo);
  snprintf(fichas[i].chave, sizeof fichas[i].chave, "%s", k);
  fichas[i].corpo = c; fichas[i].quando = time(NULL);
  pthread_mutex_unlock(&fichaTrava);
}

// CACHE NEGATIVO DO CINEMETA (P2). 329 linhas de "episodio ausente na
// ficha Nuvio; Cinemeta tambem nao tem" em 14 registros, com os MESMOS tt SxEy
// repetidos a cada sync (155 num so registro). Duas coisas se repetiam:
//   1. a LINHA, por episodio (tt:SxEy) — o ruido de log;
//   2. o GET ao Cinemeta, por serie — a rede.
// As duas ficam 24 h sem repetir. A chave do log e o EPISODIO (S9E19 nao
// some, mas nao reimprime; S9E2 continua sendo conferido, #356). A chave do GET
// e a SERIE, porque sem ficha nao ha o que conferir de qualquer episodio — e
// isso so vale quando a resposta foi "nao tem": serie que o Cinemeta tem fica
// no cache positivo (fichaGuardar), que vem antes.
#define TK_CINE_NEG_MAX 32
#define TK_CINE_NEG_S (24 * 3600)
static struct { char chave[32]; time_t quando; } cineNeg[TK_CINE_NEG_MAX];
static int cineNegProx;
static pthread_mutex_t cineNegTrava = PTHREAD_MUTEX_INITIALIZER;

// 1 = a chave (episodio "tt:SxEy" ou serie "tt") ja deu negativo no prazo.
static int cineNegSabe(const char *chave) {
  int i, r = 0;
  pthread_mutex_lock(&cineNegTrava);
  for (i = 0; i < TK_CINE_NEG_MAX && !r; i++)
    if (cineNeg[i].chave[0] && !strcmp(cineNeg[i].chave, chave) &&
        time(NULL) - cineNeg[i].quando < TK_CINE_NEG_S)
      r = 1;
  pthread_mutex_unlock(&cineNegTrava);
  return r;
}

static void cineNegMarcar(const char *chave) {
  int i;
  pthread_mutex_lock(&cineNegTrava);
  for (i = 0; i < TK_CINE_NEG_MAX; i++)
    if (!strcmp(cineNeg[i].chave, chave)) break;
  if (i == TK_CINE_NEG_MAX) {
    for (i = 0; i < TK_CINE_NEG_MAX; i++)
      if (!cineNeg[i].chave[0]) break;
    if (i == TK_CINE_NEG_MAX) { i = cineNegProx; cineNegProx = (cineNegProx + 1) % TK_CINE_NEG_MAX; }
  }
  snprintf(cineNeg[i].chave, sizeof cineNeg[i].chave, "%s", chave);
  cineNeg[i].quando = time(NULL);
  pthread_mutex_unlock(&cineNegTrava);
}

// Ficha do Cinemeta (so ele) em cache proprio, para conferir episodios que a
// ficha do Nuvio nao lista. Devolve copia (free) ou NULL.
static char *cinemetaDaSerie(const char *tipo, const char *serie) {
  MetaprovCineResult result;
  char *c = fichaBuscar("cinemeta-series", serie);
  if (c) return c;
  if (cineNegSabe(serie)) return NULL;   // ja nao tinha: nao pergunta de novo
  c = metaprov_meta_cinemeta_com(tipo, serie, 8, NULL, NULL, &result);
  if (result == METAPROV_CINE_FOUND) fichaGuardar("cinemeta-series", serie, c);
  else if (result == METAPROV_CINE_ABSENT) cineNegMarcar(serie);
  return c;
}

static int enfeitar(CatItem *d, const char *tipo, uint64_t sessao) {
  if (!nv_perfil_sessao_atual(sessao)) return 0;
  char url[300], *corpo;
  char serie[24];
  const char *dp;
  int precisaCinemeta, proximo, confirmado, daConta, virou = 0, provFicha = -1;
  const char *epc;   // de onde saem o nome e a data do episodio "a seguir"
  char *corpoCine = NULL;
  // Arte PRIMEIRO, sem rede: mesma URL que trakt_lista ja monta. Antes cada
  // item do historico/local fazia GET ao Cinemeta so para ler poster/logo —
  // medido 2,1 s no Mac com paralelismo, e pior: se o Cinemeta falhava o
  // item SUMIA da fileira (compactacao). Metahub e deterministico pelo tt.
  arte_metahub_preencher(d);
  // Cinemeta only understands IMDb. Keep confirmed Simkl next-up entries
  // with their title even when the provider has no artwork for a fallback ID.
  if (strncmp(d->imdb, "tt", 2))
    return d->poster[0] || (d->titulo[0] && simkl_e_a_seguir && simkl_e_a_seguir(d->imdb));
  snprintf(serie, sizeof serie, "%s", d->imdb);
  dp = strchr(serie, ':');
  if (dp) *(char *)dp = 0;
  // Cinemeta so para o que o metahub nao tem: validar "a seguir", sinopse,
  // runtime/meta e nota. Arte ja esta; falha la NAO apaga o item.
  // Metadata validates guesses; Trakt next_episode already confirms its target.
  if (!nv_perfil_sessao_travar(sessao)) return 0;
  daConta = cwo_conta_a_seguir(d->imdb);
  proximo = ehProximo(d->imdb);
  confirmado = proximo == 2;
  proximo = proximo || daConta;
  nv_perfil_sessao_destravar();
  precisaCinemeta = proximo || d->tvdbEp > 0 || !d->sinopse[0] ||
                    !d->meta[0] || d->nota <= 0;
  if (!precisaCinemeta)
    return d->poster[0] != 0;

  // 8 s e nao 20: ate oito destes em paralelo antes da primeira fileira.
  // Medido no Mac: 2,1 s no caso bom; com um item lento eram 20 s vazios.
  // Catalogo do Nuvio primeiro (5 s, e some por 1 min se cair), Cinemeta depois.
  { int deCache = 0;
    char dk[64];
    corpo = fichaBuscar(tipo, serie);
    if (!corpo) {
      // Disco: a ficha de uma execucao anterior (6 h). Mostra titulo, sinopse e
      // duracao na primeira volta sem rede; a memoria e a rede a renovam.
      fichaChave(dk, sizeof dk, tipo, serie);
      corpo = fichameta_ler(dk, 6 * 3600);
      if (corpo) fichaGuardar(tipo, serie, corpo);
    }
    deCache = corpo != NULL;
    // "A seguir" que o cache nao confirma pode ser episodio novo: pergunta a
    // rede antes de descartar o item.
    if (corpo && proximo && !confirmado &&
        !metaep_existe(corpo, d->temporada, d->episodio) &&
        !metaep_proximo(corpo, d->temporada, d->episodio, NULL)) {
      free(corpo); corpo = NULL; deCache = 0;
    }
    if (!corpo) {
      corpo = metaprov_meta(tipo, serie, 8, &provFicha);
      if (corpo) {
        fichaGuardar(tipo, serie, corpo);
        fichaChave(dk, sizeof dk, tipo, serie);
        fichameta_gravar(dk, corpo);
      }
    }
    (void)deCache; }
  marcarTentada(d->imdb);
  if (!corpo) {
    // A metadata outage cannot invalidate Trakt next_episode.
    if (proximo && !confirmado) return 0;
    return d->poster[0] != 0;
  }
  // O Trakt identifica o episodio por TVDB, enquanto addons de anime podem
  // expor outra numeracao de temporada. A ficha ja foi obtida pelo caminho
  // normal; casar o ID aqui nao acrescenta rede e deixa o card pedir a fonte
  // pelo par canonico do addon.
  if (!strcmp(tipo, "series") && d->tvdbEp > 0) {
    MetaEpInfo exato;
    if (metaep_buscar_tvdb(corpo, d->tvdbEp, &exato)) {
      d->temporada = exato.temporada; d->episodio = exato.episodio;
      snprintf(d->imdb, sizeof d->imdb, "%s:%d:%d", serie,
               d->temporada, d->episodio);
    }
  }
  // Only unconfirmed guesses may advance to another metadata episode.
  epc = corpo;
  if (proximo && !confirmado && !metaep_existe(corpo, d->temporada, d->episodio) &&
      !metaep_proximo(corpo, d->temporada, d->episodio, NULL) &&
      provFicha != METAPROV_CINEMETA && !strcmp(tipo, "series")) {
    // A ficha do Nuvio pode estar atras do Cinemeta (The Rookie: 1 futuro
    // contra 18). Antes de largar o item, confere la; a ficha do Nuvio segue
    // valendo para todo o resto.
    corpoCine = cinemetaDaSerie(tipo, serie);
    if (corpoCine) {
      MetaEpInfo prox;
      if (metaep_existe(corpoCine, d->temporada, d->episodio)) {
        printf("[trakt] episodio ausente na ficha Nuvio; Cinemeta tem: %s S%dE%d\n",
               serie, d->temporada, d->episodio);
        epc = corpoCine;
      } else if (metaep_proximo(corpoCine, d->temporada, d->episodio, &prox)) {
        printf("[trakt] episodio ausente na ficha Nuvio; Cinemeta tem: %s S%dE%d\n",
               serie, prox.temporada, prox.episodio);
        epc = corpoCine;
      }
    }
    if (epc == corpo && (corpoCine || cineNegSabe(serie))) {
      char chave[32];
      snprintf(chave, sizeof chave, "%s:%d:%d", serie, d->temporada, d->episodio);
      // A LINHA nao reimprime dentro de 24 h: era o ruido do mapa (155 vezes o
      // mesmo tt SxEy num registro). Outro episodio da mesma serie ainda sai.
      if (!cineNegSabe(chave)) {
        printf("[trakt] episodio ausente na ficha Nuvio; Cinemeta tambem nao tem: %s S%dE%d\n",
               serie, d->temporada, d->episodio);
        cineNegMarcar(chave);
      }
    }
  }
  int doSimkl = d->progresso == 0 && simkl_e_a_seguir && simkl_e_a_seguir(d->imdb);
  if (proximo) {
    MetaEpInfo prox;
    if (!confirmado && !metaep_existe(epc, d->temporada, d->episodio)) {
      if (metaep_proximo(epc, d->temporada, d->episodio, &prox)) {
        char velho[sizeof d->imdb];
        snprintf(velho, sizeof velho, "%s", d->imdb);
        d->temporada = prox.temporada;
        d->episodio = prox.episodio;
        snprintf(d->imdb, sizeof d->imdb, "%s:%d:%d", serie, d->temporada, d->episodio);
        // So o da conta acompanha o id novo. O do Trakt continua como era
        // (ehProximo do id novo da 0); mexer nele nao e deste conserto.
        if (daConta && nv_perfil_sessao_travar(sessao)) {
          cwo_conta_trocar(velho, d->imdb); nv_perfil_sessao_destravar();
        }
        virou = 1;
      } else { free(corpo); free(corpoCine); return 0; }
    }
    // It empties the field when the sheet has no name: on Simkl's it is done below.
    if (virou || !doSimkl)
      metaep_nome(epc, d->temporada, d->episodio, d->nomeEpisodio, sizeof d->nomeEpisodio);
  }
  // A DATA DE ESTREIA DO EPISODIO "A SEGUIR" (issue #127), do mesmo videos[]
  // que acabou de confirmar que ele existe. E ela que separa o que ja foi ao ar
  // do que ainda vai — a Ordenacao de Continuar assistindo (cwordem.h) poe os
  // futuros no fim ou numa fileira propria. Vale para o Simkl tambem: o lote
  // dele passa por aqui (simkl_continuar -> trakt_enfeitar_lote). Episodio sem
  // `released` fica sem data, e sem data conta como exibido, como no web.
  if (d->progresso == 0 && d->temporada >= 0 && d->episodio > 0 && !strcmp(tipo, "series")) {
    char quando[40] = "";
    long long ms;
    // Simkl's next episode takes the name of the sheet, in the person's language,
    // as Trakt's does above. When the sheet has none, the one Simkl sent stays.
    if (doSimkl) {
      char nome[sizeof d->nomeEpisodio];
      if (metaep_nome(epc, d->temporada, d->episodio, nome, sizeof nome) && nome[0])
        snprintf(d->nomeEpisodio, sizeof d->nomeEpisodio, "%s", nome);
    }
    if (metaep_lancamento(epc, d->temporada, d->episodio, quando, sizeof quando)) {
      ms = js_ms_iso(quando);
      if (nv_perfil_sessao_travar(sessao)) {
        cwo_marcar_estreia(d->imdb, ms > 0 ? ms : CWO_SEM_DATA); nv_perfil_sessao_destravar();
      }
      if (ms <= 0)
        printf("[trakt] estreia: %s sem released/firstAired no Cinemeta (\"%s\")\n",
               d->imdb, quando);
      // TEMPORADA NOVA DA CONTA: so com data, e ate 7 dias a frente
      // (cwo_virada_aceita). Serie terminada com a temporada seguinte so
      // anunciada nao vira "a seguir".
      if (daConta && virou &&
          !cwo_virada_aceita(ms > 0 ? ms : CWO_SEM_DATA, (long long)time(NULL) * 1000LL)) {
        printf("[trakt] a seguir da conta %s: temporada nova sem data ou a mais de 7 dias; fora\n",
               d->imdb);
        free(corpo); free(corpoCine);
        return 0;
      }
    } else {
      printf("[trakt] estreia: %s fora do videos[] do Cinemeta; sem data\n", d->imdb);
      if (daConta && virou) { free(corpo); free(corpoCine); return 0; }
    }
  }
  // So completa buracos: nao trocar metahub por vazio se o Cinemeta omitir.
  if (!d->poster[0])   js_texto(corpo, NULL, "poster", d->poster, sizeof d->poster);
  if (!d->backdrop[0]) js_texto(corpo, NULL, "background", d->backdrop, sizeof d->backdrop);
  if (!d->logo[0])     js_texto(corpo, NULL, "logo", d->logo, sizeof d->logo);
  // Continuar assistindo SEM arte: ids sem "tt" (ou metahub sem o titulo).
  // Com `tmdb_enrich_continue_watching`, o TMDB completa. Com tt o metahub
  // ja preencheu; este bloco quase nao roda mais no caminho quente.
  if (ajustes_tmdb_cw() && (!d->backdrop[0] || !d->poster[0])) {
    const char *chave = desc_chave_tmdb();
    if (chave[0]) {
      char *c2;
      snprintf(url, sizeof url,
               "https://api.themoviedb.org/3/find/%s?api_key=%s"
               "&external_source=imdb_id", serie, chave);
      c2 = rede_baixar(url, 8);
      if (c2) {
        long idT = 0;
        const char *p = js_array(c2, NULL,
                      !strcmp(tipo, "series") ? "tv_results" : "movie_results");
        if (p) idT = (long)js_num(p, js_fim(p), "id", 0.0);
        free(c2);
        if (idT > 0) {
          snprintf(url, sizeof url,
                   "https://api.themoviedb.org/3/%s/%ld?api_key=%s&language=%s",
                   !strcmp(tipo, "series") ? "tv" : "movie", idT, chave,
                   desc_tmdb_idioma());
          c2 = rede_baixar(url, 8);
          if (c2) {
            char pp[160] = "";
            if (!d->backdrop[0] &&
                js_texto(c2, NULL, "backdrop_path", pp, sizeof pp) &&
                pp[0] == '/')
              // w1280 como no resto do app: w780 esticado para o hero de
              // 1421 (ou 1920 em tela cheia) saia borrado — #54.
              snprintf(d->backdrop, sizeof d->backdrop,
                       "https://image.tmdb.org/t/p/w1280%s", pp);
            pp[0] = 0;
            if (!d->poster[0] &&
                js_texto(c2, NULL, "poster_path", pp, sizeof pp) &&
                pp[0] == '/')
              snprintf(d->poster, sizeof d->poster,
                       "https://image.tmdb.org/t/p/w342%s", pp);
            free(c2);
          }
        }
      }
    }
  }
  if (!d->titulo[0] || d->socialNome[0]) {
    char nomeLoc[sizeof d->titulo] = "";
    if (js_texto(corpo, NULL, "name", nomeLoc, sizeof nomeLoc) && nomeLoc[0])
      snprintf(d->titulo, sizeof d->titulo, "%s", nomeLoc);
  }
  if (!d->sinopse[0]) js_texto(corpo, NULL, "description", d->sinopse, sizeof d->sinopse);
  if (!d->backdrop[0] && strlen(d->poster) < sizeof d->backdrop)
    snprintf(d->backdrop, sizeof d->backdrop, "%s", d->poster);
  if (!d->meta[0] || d->restanteMin <= 0) {
    char r[24] = "", ano[24] = "";
    js_texto(corpo, NULL, "runtime", r, sizeof r);
    // O catalogo do Nuvio nao tem duracao de SERIE, so por episodio ("25min"):
    // a do primeiro episodio faz o papel da "54 min" do Cinemeta.
    if (!r[0]) { const char *v = js_videos_temporadas_falsas(corpo) ? NULL : js_array(corpo, NULL, "videos");
                 if (v) js_texto(v, js_fim(v), "runtime", r, sizeof r); }
    metaprov_duracao(r, sizeof r);
    js_texto(corpo, NULL, "releaseInfo", ano, sizeof ano);
    { char *tr = strstr(ano, "\xe2\x80\x93"); if (tr) *tr = 0; }
    if (ano[0] >= '0' && ano[0] <= '9' && ano[1] && ano[2] && ano[3] && ano[4] == '-') ano[4] = 0;
    if (!d->meta[0])
      snprintf(d->meta, sizeof d->meta, "%.20s%s%.20s", ano,
               (ano[0] && r[0]) ? "  \xc2\xb7  " : "", r);
    // Minutos que faltam: Trakt da a %, Cinemeta a duracao.
    if (d->restanteMin <= 0) {
      int total = atoi(r);
      const char *hp = strchr(r, 'h');
      if (hp && total > 0) {
        while (*hp == 'h' || *hp == ' ') hp++;
        total = total * 60 + atoi(hp);
      }
      if (d->progresso > 0 && d->progresso < 100) {
        if (total > 0) d->restanteMin = total - (total * d->progresso) / 100;
      } else if (d->progresso == 0) {
        d->restanteMin = total;
      }
    }
  }
  if (!d->genero[0])
    snprintf(d->genero, sizeof d->genero, "%s",
             i18n(strcmp(tipo, "series") ? "Filme" : "Programa de TV"));
  // A NOTA VEM DA RAIZ: em serie o meta tem videos[] embaixo, mas imdbRating
  // so existe no objeto de fora (mesmo campo do catalogo). x10, issue #87.
  if (d->nota <= 0) {
    double nota = js_num(corpo, NULL, "imdbRating", 0.0);
    if (nota > 0.0) {
      int n10 = (int)(nota * 10.0 + 0.5);
      if (n10 > 99) n10 /= 10;
      d->nota = n10;
    }
  }
  free(corpo);
  free(corpoCine);
  return d->poster[0] != 0;
}

// PRONTO = arte + sinopse + NOTA (#243). Sem a nota o item que veio do Trakt
// (extended=full traz arte e sinopse) nunca chegava ao Cinemeta, a unica fonte
// do `nota`, e o selo IMDb ficava em branco. A guarda continua: so pula a rede
// de quem ja tem tudo.
static int itemPronto(const CatItem *d) {
  return d->poster[0] && d->backdrop[0] && d->sinopse[0] &&
         (d->nota > 0 || jaTentada(d->imdb));
}

// ENFEITAR EM PARALELO.
//
// Arte vem do metahub (sem GET). O Cinemeta so entra quando falta sinopse/
// runtime/nota ou para validar "a seguir". Ate 8 GETs em paralelo no pior
// caso; quem ja veio do Trakt `extended=full` pula tudo.
//
// Cada `enfeitar` so escreve no seu proprio CatItem e nao toca estado
// compartilhado, entao a paralelizacao e direta. A ordem do historico e
// preservada porque cada fio escreve na posicao que ja era dele.
#define TK_FIOS 3

typedef struct { CatItem *d; char tipo[8]; int ok; } TarefaEnf;
// A FILA DE CADA LOTE E DO LOTE (B2, arranque). Eram globais (enfTarefas/enfN/
// enfProx), o que obrigava quem enfeita a rodar um de cada vez: o feed social
// esperava a fileira "Continuar assistindo" inteira (medido na LG: 7 s, e 2,7 s
// no Android) so porque os dois dividiam esta fila. Com a fila por lote, os dois
// lotes enfeitam ao mesmo tempo; cada fio so escreve no CatItem que pegou.
typedef struct {
  TarefaEnf *t;
  int n, prox;
  uint64_t sessao;
  pthread_mutex_t trava;
} FilaEnf;

static void *fioEnfeitar(void *u) {
  FilaEnf *f = (FilaEnf *)u;
  for (;;) {
    int meu;
    pthread_mutex_lock(&f->trava);
    if (f->prox >= f->n) { pthread_mutex_unlock(&f->trava); return NULL; }
    meu = f->prox++;
    pthread_mutex_unlock(&f->trava);
    { CatItem *d = f->t[meu].d;
      // Pronto = arte + sinopse. Arte so (metahub) ainda pode querer o
      // Cinemeta para texto; `ok` 1 sobrevive a compactacao.
      if (itemPronto(d)) f->t[meu].ok = 1;
      else f->t[meu].ok = enfeitar(d, f->t[meu].tipo, f->sessao); }
  }
}

// Roda a fila em TK_FIOS fios e espera todos.
static void enfeitarFila(FilaEnf *f) {
  pthread_t fios[TK_FIOS];
  int criados = 0, q;
  pthread_mutex_init(&f->trava, NULL);
  f->prox = 0;
  for (q = 0; q < TK_FIOS; q++)
    if (pthread_create(&fios[criados], NULL, fioEnfeitar, f) == 0) criados++;
  if (!criados) fioEnfeitar(f);      // sem fios: em serie, mesmo resultado
  for (q = 0; q < criados; q++) pthread_join(fios[q], NULL);
  pthread_mutex_destroy(&f->trava);
}

// ENFEITAR os n itens em TK_FIOS fios, e so entao compactar. Compacta quem
// ficou sem poster (id sem tt / sem metahub) ou "a seguir" cujo episodio o
// Cinemeta nao confirma — NAO compacta mais por falha generica do Cinemeta:
// a arte ja veio do metahub.
//
// Publico porque a fileira "Continuar assistindo" montada do progresso LOCAL
// (descoberta.c, sem Trakt) precisa exatamente do mesmo enfeite: tem imdb,
// tipo e porcentagem, e falta arte, sinopse e minutos restantes.
int trakt_enfeitar_lote_sessao(CatItem *saida, int n, uint64_t sessao) {
  int jaFeitos = 0, q0;
  if (!nv_perfil_sessao_atual(sessao) || n <= 0) return 0;
  // QUEM JA TEM TUDO NAO VOLTA A REDE. O item vindo do Trakt com
  // `?extended=full` chega com arte e sinopse (ver doBlocoTrakt); o item vindo
  // do progresso LOCAL chega zerado — metahub cobre a arte sem Cinemeta, e o
  // Cinemeta so e tentado para texto. Guarda por CONTEUDO, nao por origem.
  for (q0 = 0; q0 < n; q0++)
    if (itemPronto(&saida[q0])) jaFeitos++;
  if (jaFeitos) { printf("[trakt] enfeite: %d de %d ja vieram prontos\n", jaFeitos, n);
                  fflush(stdout); }
  if (jaFeitos == n) return n;
  { FilaEnf fila;
    fila.t = calloc((size_t)n, sizeof(TarefaEnf));
    fila.n = n; fila.sessao = sessao;
    if (fila.t) {
      int q, r, w;
      for (q = 0; q < n; q++) {
        fila.t[q].d = &saida[q];
        snprintf(fila.t[q].tipo, sizeof fila.t[q].tipo, "%s", saida[q].tipo);
      }
      enfeitarFila(&fila);
      for (r = 0, w = 0; r < n; r++)
        if (fila.t[r].ok) { if (w != r) saida[w] = saida[r]; w++; }
      n = w;
      free(fila.t);
    } else {
      // Sem memoria para a fila: em serie, no proprio fio.
      int r, w;
      for (r = 0, w = 0; r < n; r++)
        if (itemPronto(&saida[r]) ||
            enfeitar(&saida[r], saida[r].tipo, sessao)) { if (w != r) saida[w] = saida[r]; w++; }
      n = w;
    } }
  return nv_perfil_sessao_atual(sessao) ? n : 0;
}

int trakt_enfeitar_lote(CatItem *saida, int n) {
  return trakt_enfeitar_lote_sessao(saida, n, nv_perfil_sessao_ler());
}

// OS IDS DOS REGISTROS DE PLAYBACK da ultima leitura, para poder APAGAR.
// Preenchida em trakt_continuar; consumida por trakt_playback_remover. Cabe a
// mesma quantidade que a fileira mostra com folga.
#define TK_PLAY_MAX 64
typedef struct { char chave[64], visivel[64]; long long id; } TkPlay;
static TkPlay play[TK_PLAY_MAX];   // nPlay: ver trakt_esquecer

// Remove o item da barra de retomada do Trakt. `imdb` e a chave COMPOSTA, do
// mesmo jeito que trakt_continuar a montou ("tt123:2:8" em serie, "tt123" em
// filme) — que e exatamente o que CatItem.imdb carrega num item da fileira.
//
// Devolve 0 quando nao ha o que apagar: Trakt desligado, ou id desconhecido
// porque a fileira veio do progresso da CONTA e nao do Trakt. Nao e erro; o
// chamador tem a sua propria remocao a fazer de qualquer jeito.
int trakt_remocao_capturar(TraktRemocao *r, const char *imdb) {
  if (!r || !imdb || !*imdb) return 0;
  memset(r, 0, sizeof *r); snprintf(r->imdb, sizeof r->imdb, "%s", imdb);
  HistoricoPedido pedido = historicoPedido();
  if (!pedido.aut[0] || !pedidoTravar(pedido)) return 0;
  r->destino.sessao = pedido.sessao; r->destino.mapa = pedido.mapa; r->destino.credencial = pedido.credencial;
  snprintf(r->destino.aut, sizeof r->destino.aut, "%s", pedido.aut);
  snprintf(r->destino.chave, sizeof r->destino.chave, "%s", pedido.chave);
  pthread_mutex_lock(&playTrava);
  for (int i = 0; i < nPlay && r->n < TRAKT_REMOVER_MAX; i++)
    if (play[i].id && (!strcmp(play[i].chave, imdb) || !strcmp(play[i].visivel, imdb)))
      r->ids[r->n++] = play[i].id;
  pthread_mutex_unlock(&playTrava); pedidoDestravar();
  return 1;
}
int trakt_remocao_executar(const TraktRemocao *r) {
  if (!r || !r->destino.aut[0] || r->n < 1 || r->n > TRAKT_REMOVER_MAX) return 0;
  HistoricoPedido pedido = { .sessao = r->destino.sessao, .mapa = r->destino.mapa, .credencial = r->destino.credencial };
  snprintf(pedido.aut, sizeof pedido.aut, "%s", r->destino.aut);
  snprintf(pedido.chave, sizeof pedido.chave, "%s", r->destino.chave);
  const char *cab[4]; char aut[200], chave[140], url[96]; int todos = 1;
  if (!cabecalhosCongelados(pedido, cab, aut, sizeof aut, chave, sizeof chave)) return 0;
  for (int i = 0; i < r->n; i++) {
    int st = 0;
    snprintf(url, sizeof url, "https://api.trakt.tv/sync/playback/%lld", r->ids[i]);
    char *res = rede_apagar(url, 20, cab, &st); int ok = st >= 200 && st < 300; free(res);
    if (ok && pedidoTravar(pedido)) {
      pthread_mutex_lock(&playTrava);
      for (int k = 0; k < nPlay; k++)
        if (play[k].id == r->ids[i] &&
            (!strcmp(play[k].chave, r->imdb) || !strcmp(play[k].visivel, r->imdb))) {
          play[k].chave[0] = 0; play[k].visivel[0] = 0;
        }
      pthread_mutex_unlock(&playTrava); pedidoDestravar();
    }
    if (!ok) todos = 0;
    printf("[trakt] playback remover %s (id %lld) -> %s (HTTP %d)\n", r->imdb, r->ids[i], ok ? "ok" : "falhou", st);
  }
  fflush(stdout); return todos;
}
int trakt_playback_remover(const char *imdb) {
  TraktRemocao r;
  return trakt_remocao_capturar(&r, imdb) && trakt_remocao_executar(&r);
}

// OCULTA (ou desfaz) A SERIE NO "PROGRESS WATCHED" DO TRAKT (#203). E o que faz o
// "a seguir" nao voltar do Trakt em outro aparelho: /sync/playback so tem o
// pausado; o proximo episodio vem do progresso da serie, que o Trakt deixa
// esconder em /users/hidden/progress_watched. Um POST, sincrono: chamar de fio
// de trabalho. Limite do Trakt para POST: 1/s, e aqui sai um por gesto.
// So obra com IMDb (tt...); id de outro catalogo nao existe no Trakt.
int trakt_progresso_ocultar_destino(const TraktDestino *destino, const char *imdb, int ocultar) {
  const char *cab[5];
  char aut[200], chaveCab[140], id[24], url[96];
  Jsw w;
  char *r;
  int i, st = 0, ok;
  if (!destino || !destino->aut[0] || !imdb || imdb[0] != 't' || imdb[1] != 't') return 0;
  for (i = 0; imdb[i] && imdb[i] != ':' && i < (int)sizeof id - 1; i++) id[i] = imdb[i];
  id[i] = 0;
  jsw_iniciar(&w);
  jsw_obj_ini(&w);
  jsw_chave(&w, "shows");
  jsw_arr_ini(&w);
  jsw_obj_ini(&w);
  jsw_chave(&w, "ids");
  jsw_obj_ini(&w);
  jsw_cs(&w, "imdb", id);
  jsw_obj_fim(&w);
  jsw_obj_fim(&w);
  jsw_arr_fim(&w);
  jsw_obj_fim(&w);
  HistoricoPedido pedido = { .sessao = destino->sessao, .mapa = destino->mapa, .credencial = destino->credencial };
  snprintf(pedido.aut, sizeof pedido.aut, "%s", destino->aut);
  snprintf(pedido.chave, sizeof pedido.chave, "%s", destino->chave);
  if (!cabecalhosCongelados(pedido, cab, aut, sizeof aut, chaveCab, sizeof chaveCab)) { jsw_livre(&w); return 0; }
  snprintf(url, sizeof url, "https://api.trakt.tv/users/hidden/progress_watched%s",
           ocultar ? "" : "/remove");
  r = rede_postar_st(url, 20, cab, jsw_texto_final(&w), &st);
  jsw_livre(&w);
  ok = st >= 200 && st < 300;
  free(r);
  printf("[trakt] %s %s do progresso -> %s (HTTP %d)\n",
         ocultar ? "ocultar" : "reexibir", id, ok ? "ok" : "falhou", st);
  fflush(stdout);
  return ok;
}

int trakt_progresso_ocultar(const char *imdb, int ocultar) {
  TraktDestino d;
  return trakt_destino_capturar(&d) && trakt_progresso_ocultar_destino(&d, imdb, ocultar);
}

// MARCA OU DESMARCA UM LOTE DE EPISODIOS NO TRAKT.
//
// Um POST, nao um por episodio: /sync/history e /sync/history/remove aceitam
// shows[{ids:{imdb}, seasons:[{number, episodes:[{number}]}]}], e e essa forma
// que torna "ate aqui" e "a temporada inteira" uma requisicao so. Marcar 20
// episodios um a um seriam 20 viagens e 20 chances de terminar pela metade.
//
// SINCRONO, no fio de quem chamou. A tela ja aplicou o efeito local antes de
// chegar aqui (vistoep_marcar_lote), entao o que se espera aqui e a
// confirmacao, nao o desenho. Quem chamar do fio de desenho tem de mandar para
// um fio proprio — hoje o unico chamador vem de episodios.c por app.c.
//
// O lote chega ORDENADO por temporada, mas nao se assume isso: o laco agrupa
// procurando cada temporada uma vez, que para os poucos episodios de um gesto
// custa menos que ordenar.
int trakt_episodios_marcar_alvos_destino(const TraktDestino *destino, const char *imdb,
                           const TraktEpisodioAlvo *alvos, int qtd, int visto) {
  const char *cab[4];
  char aut[200], chaveCab[140], id[24], url[64];
  Jsw w;
  char *r;
  int i, j, st = 0, ok, numericos = 0, exatos = 0;
  // 256 e nao 64: o lote da temporada agora vem do catalogo tambem (visto.c),
  // e temporada de anime passa de 64 — com 64 o resto era cortado calado.
  char feita[256];
  if (!destino || !destino->aut[0] || !imdb || imdb[0] != 't' || imdb[1] != 't' || !alvos || qtd < 1) return 0;
  if (qtd > (int)sizeof feita) qtd = (int)sizeof feita;
  for (i = 0; imdb[i] && imdb[i] != ':' && i < (int)sizeof id - 1; i++) id[i] = imdb[i];
  id[i] = 0;
  if (!id[0]) return 0;
  memset(feita, 0, sizeof feita);
  for (i = 0; i < qtd; i++) {
    if (alvos[i].tvdbEp <= 0) numericos++;
    else {
      for (j = 0; j < i; j++) if (alvos[j].tvdbEp == alvos[i].tvdbEp) break;
      if (j == i) exatos++;
    }
  }

  jsw_iniciar(&w);
  jsw_obj_ini(&w);
  if (exatos) {
    jsw_chave(&w, "episodes");
    jsw_arr_ini(&w);
    for (i = 0; i < qtd; i++) if (alvos[i].tvdbEp > 0) {
      for (j = 0; j < i; j++) if (alvos[j].tvdbEp == alvos[i].tvdbEp) break;
      if (j < i) continue;
      jsw_obj_ini(&w); jsw_chave(&w, "ids"); jsw_obj_ini(&w);
      jsw_ci(&w, "tvdb", alvos[i].tvdbEp); jsw_obj_fim(&w); jsw_obj_fim(&w);
    }
    jsw_arr_fim(&w);
  }
  if (numericos) {
    jsw_chave(&w, "shows");
    jsw_arr_ini(&w);
    jsw_obj_ini(&w);
    jsw_chave(&w, "ids");
    jsw_obj_ini(&w);
    jsw_cs(&w, "imdb", id);
    jsw_obj_fim(&w);
    jsw_chave(&w, "seasons");
    jsw_arr_ini(&w);
    for (i = 0; i < qtd; i++) {
      if (feita[i] || alvos[i].tvdbEp > 0) continue;
      jsw_obj_ini(&w);
      jsw_ci(&w, "number", alvos[i].par.temporada);
      jsw_chave(&w, "episodes");
      jsw_arr_ini(&w);
      for (j = i; j < qtd; j++) {
        if (feita[j] || alvos[j].tvdbEp > 0 ||
            alvos[j].par.temporada != alvos[i].par.temporada) continue;
        feita[j] = 1;
        jsw_obj_ini(&w);
        jsw_ci(&w, "number", alvos[j].par.episodio);
        jsw_obj_fim(&w);
      }
      jsw_arr_fim(&w);
      jsw_obj_fim(&w);
    }
    jsw_arr_fim(&w);
    jsw_obj_fim(&w);
    jsw_arr_fim(&w);
  }
  jsw_obj_fim(&w);

  HistoricoPedido pedido = { .sessao = destino->sessao, .mapa = destino->mapa, .credencial = destino->credencial };
  snprintf(pedido.aut, sizeof pedido.aut, "%s", destino->aut);
  snprintf(pedido.chave, sizeof pedido.chave, "%s", destino->chave);
  if (!cabecalhosCongelados(pedido, cab, aut, sizeof aut, chaveCab, sizeof chaveCab)) { jsw_livre(&w); return 0; }
  snprintf(url, sizeof url, "https://api.trakt.tv/sync/history%s",
           visto ? "" : "/remove");
  r = rede_postar_st(url, 20, cab, jsw_texto_final(&w), &st);
  jsw_livre(&w);
  ok = st >= 200 && st < 300;
  // O corpo diz quantos o Trakt de fato mexeu (added/deleted/not_found): HTTP
  // 200 com "not_found" era indistinguivel de sucesso (Silo, 08/10).
  printf("[trakt] %s %d episodios de %s -> %s (HTTP %d) %.160s\n",
         visto ? "marcar" : "desmarcar", qtd, id, ok ? "ok" : "falhou", st,
         r ? r : "");
  free(r);
  fflush(stdout);
  return ok;
}

int trakt_episodios_marcar_token(const char *tok, const char *imdb, const VistoPar *pares, int qtd, int visto) {
  TraktDestino d = {0};
  const char *cli = cliente[0] ? cliente : nuvem_trakt_cliente();
  if (!tok || !*tok || !cli || !*cli) return 0;
  snprintf(d.aut, sizeof d.aut, "Authorization: Bearer %s", tok);
  snprintf(d.chave, sizeof d.chave, "trakt-api-key: %s", cli);
  return trakt_episodios_marcar_destino(&d, imdb, pares, qtd, visto);
}

int trakt_titulo_marcar_destino(const TraktDestino *d, const char *imdb, const char *tipo, int visto) {
  const char *cab[4];
  char aut[200], chave[140], corpo[200], url[80], id[24];
  int st = 0;
  if (!d || !imdb || imdb[0] != 't' || imdb[1] != 't') return 0;
  size_t n = strcspn(imdb, ":");
  if (n >= sizeof id) return 0;
  memcpy(id, imdb, n); id[n] = 0;
  HistoricoPedido p = { .sessao = d->sessao, .mapa = d->mapa, .credencial = d->credencial };
  snprintf(p.aut, sizeof p.aut, "%s", d->aut);
  snprintf(p.chave, sizeof p.chave, "%s", d->chave);
  if (!cabecalhosCongelados(p, cab, aut, sizeof aut, chave, sizeof chave)) return 0;
  snprintf(corpo, sizeof corpo, "{\"%s\":[{\"ids\":{\"imdb\":\"%s\"}}]}",
           tipo && !strcmp(tipo, "series") ? "shows" : "movies", id);
  snprintf(url, sizeof url, "https://api.trakt.tv/sync/history%s", visto ? "" : "/remove");
  char *r = rede_postar_st(url, 20, cab, corpo, &st);
  int ok = r && st >= 200 && st < 300;
  free(r);
  return ok;
}

int trakt_episodios_marcar_destino(const TraktDestino *destino, const char *imdb,
                                   const VistoPar *pares, int qtd, int visto) {
  TraktEpisodioAlvo alvos[256];
  if (!pares || qtd < 1) return 0;
  if (qtd > (int)(sizeof alvos / sizeof alvos[0])) qtd = (int)(sizeof alvos / sizeof alvos[0]);
  for (int i = 0; i < qtd; i++) { alvos[i].par = pares[i]; alvos[i].tvdbEp = 0; }
  return trakt_episodios_marcar_alvos_destino(destino, imdb, alvos, qtd, visto);
}

int trakt_destino_capturar(TraktDestino *d) {
  if (!d) return 0;
  HistoricoPedido p = historicoPedido();
  memset(d, 0, sizeof *d); d->sessao = p.sessao; d->mapa = p.mapa; d->credencial = p.credencial;
  snprintf(d->aut, sizeof d->aut, "%s", p.aut); snprintf(d->chave, sizeof d->chave, "%s", p.chave);
  return p.aut[0] != 0;
}
int trakt_episodios_marcar(const char *imdb, const VistoPar *pares, int qtd, int visto) {
  TraktDestino d;
  if (!trakt_destino_capturar(&d)) return 0;
  return trakt_episodios_marcar_destino(&d, imdb, pares, qtd, visto);
}

static TraktVisto vistoDoBloco(const char *ini, const char *fim, int serie) {
  TraktVisto v = {.serie = serie};
  const char *ids = js_valor_raiz_em(ini, fim, "ids");
  // Há fixtures antigas em que o IMDb está na raiz do título.
  js_texto_raiz_em(ids && *ids == '{' ? ids : ini,
                   ids && *ids == '{' ? js_fim(ids) : fim, "imdb", v.imdb, sizeof v.imdb);
  js_texto_raiz_em(ini, fim, "title", v.titulo, sizeof v.titulo);
  double ano = js_num(ini, fim, "year", 0);
  if (ano >= 1000 && ano <= 9999) snprintf(v.ano, sizeof v.ano, "%d", (int)ano);
  const char *p = js_array(ini, fim, "genres");
  while (p && p < fim && *p == '"') {
    char genero[32];
    const char *texto = p++;
    while (p < fim && *p != '"') p += *p == '\\' && p + 1 < fim ? 2 : 1;
    if (p == fim) break;
    p = js_prox(p + 1);
    if (!js_cadeia(texto, genero, sizeof genero) || !genero[0]) continue;
    if (genero[0] >= 'a' && genero[0] <= 'z') genero[0] -= 'a' - 'A';
    size_t usado = strlen(v.genero);
    if (usado + strlen(genero) + sizeof " · " > sizeof v.genero) break;
    snprintf(v.genero + usado, sizeof v.genero - usado, "%s%s", usado ? " · " : "", genero);
  }
  return v;
}
// A barra de retomada vem de /sync/playback e nao informa se o titulo foi
// marcado como assistido. Consultamos o historico real uma vez no mesmo ciclo
// de descoberta para que a modal nao trate progresso alto como prova de visto.
// Para series, registros com `episode` sao deliberadamente ignorados: ter
// visto um episodio nao significa ter marcado a serie inteira como assistida.
static void carregarHistoricoReal(const char *const *cab, HistoricoPedido pedido,
                                    TkUltimo *ultSaida, int *nUltSaida) {
  char *corpo = provedorBaixar("https://api.trakt.tv/sync/history?limit=100&extended=full", 25, cab);
  const char *p;
  TkEpVisto epLocal[TK_EPVISTO_MAX];
  int nEpLocal = 0;
  if (!corpo) return;
  if (!historicoPedidoAtual(pedido)) { free(corpo); return; }
  *nUltSaida = 0;
  p = strchr(corpo, '[');
  int historicoValido = p != NULL;
  p = p ? p + 1 : NULL;
  while (p && *p) {
    const char *f, *obj;
    while (*p && (unsigned char)*p <= ' ') p++;
    if (*p != '{') break;
    f = js_fim(p);
    const char *ep = js_valor_raiz_em(p, f, "episode");
    const char *sh = js_valor_raiz_em(p, f, "show");
    if (ep && *ep == '{' && sh && *sh == '{') {
      // Um episódio só registra o último ponto da série. O progresso confirma
      // se a série inteira foi vista.
      TraktVisto v = vistoDoBloco(sh, js_fim(sh), 1);
      if (v.imdb[0]) {
        const char *fe = js_fim(ep);
        char quando[40] = "";
        js_texto_raiz_em(p, f, "watched_at", quando, sizeof quando);
        if (quando[0]) v.quandoMs = js_ms_iso(quando);
        int tVista = js_int(ep, fe, "season", 0);
        int eVista = js_int(ep, fe, "number", 0);
        int tvdbVista = metaep_tvdb_video(ep, fe);
        tk_ult_anotar_tvdb(ultSaida, nUltSaida, TK_ULT_MAX, v.imdb,
                         tVista, eVista, v.quandoMs, tvdbVista);
        epvisto_anotar(epLocal, &nEpLocal, TK_EPVISTO_MAX, v.imdb,
                       tVista, eVista, v.quandoMs, tvdbVista);
        for (int i = 0; v.titulo[0] && i < *nUltSaida; i++)
          if (!strcmp(ultSaida[i].imdb, v.imdb)) {
            if (!ultSaida[i].tituloVisto.titulo[0]) ultSaida[i].tituloVisto = v;
            break;
          }
      }
    } else {
      obj = js_valor_raiz_em(p, f, "movie");
      if (obj && *obj == '{') {
        TraktVisto v = vistoDoBloco(obj, js_fim(obj), 0);
        if (v.imdb[0]) historicoDefinirPedido(v.imdb, "movie", 1, pedido);
      }
    }
    p = js_prox(f);
  }
  if (historicoValido && pedidoTravar(pedido)) {
    memcpy(epVistos, epLocal, sizeof *epLocal * (size_t)nEpLocal);
    nEpVistos = nEpLocal;
    pedidoDestravar();
  }
  free(corpo);
}

// TODAS AS SERIES VISTAS NO TRAKT (issue traktcw, log PRPMM8). O historico acima
// so tem as ultimas 100 reproducoes: quem assistiu series no app do Trakt (ou
// importou) e tem outra coisa recente nao tinha candidata a "a seguir" nem o
// selo de serie vista no cartaz — so apareciam depois de abrir o titulo
// (extras.c). /sync/watched/shows?extended=noseasons e leve (sem o mapa de
// episodios, que a medicao antiga mostrou nao confiavel) e traz o instante do
// ultimo episodio; quem diz o "proximo" e o /progress/watched de consultarProximos.
// Entra com temporada -1: sem progresso confirmado nao ha palpite de episodio.
static const char *filmesPula(const char *p);
static const char *filmesObjetoFim(const char *p);

static void carregarSeriesVistas(const char *const *cab, HistoricoPedido pedido,
                                 TkUltimo **ult, int *nUlt, int *ultCap) {
  TkUltimo *acc = NULL;
  int nAcc = 0, cap = 0, pagina = 1, ok = 0;
  char *anterior = NULL;
  if (!historicoPedidoAtual(pedido)) return;
  for (;; pagina++) {
    char url[160], *corpo;
    const char *p;
    int st = 0, objetos = 0;
    snprintf(url, sizeof url,
             "https://api.trakt.tv/sync/watched/shows?extended=full,noseasons&page=%d&limit=250", pagina);
    corpo = provedorBaixarSt(url, 25, cab, &st);
    if (!corpo || st != 200 || (anterior && !strcmp(anterior, corpo))) { free(corpo); break; }
    free(anterior); anterior = corpo;
    p = filmesPula(corpo);
    if (*p != '[') break;
    p = filmesPula(p + 1);
    while (*p == '{') {
      const char *f, *sh;
      f = filmesObjetoFim(p);
      if (!f) break;
      objetos++;
      sh = js_valor_raiz_em(p, f, "show");
      if (sh && *sh == '{') {
        TraktVisto v = vistoDoBloco(sh, filmesObjetoFim(sh), 1);
        if (!strncmp(v.imdb, "tt", 2)) {
          char quando[40] = "";
          js_texto_raiz_em(p, f, "last_watched_at", quando, sizeof quando);
          if (quando[0]) v.quandoMs = js_ms_iso(quando);
          if (nAcc == cap) {
            if (cap > INT_MAX / 2) goto fimSeries;
            int novaCap = cap ? cap * 2 : 128;
            TkUltimo *novo = realloc(acc, sizeof *acc * (size_t)novaCap);
            if (!novo) goto fimSeries;
            acc = novo;
            cap = novaCap;
          }
          TkUltimo *destino = &acc[nAcc++];
          snprintf(destino->imdb, sizeof destino->imdb, "%s", v.imdb);
          destino->temporada = -1;
          // ID sintético positivo: conserva os 30 bits baixos do timestamp em segundos.
          const long long mascaraEpisodio = (1LL << 30) - 1;
          destino->episodio = (int)((v.quandoMs / 1000) & mascaraEpisodio) + 1;
          destino->quandoMs = v.quandoMs;
          destino->tvdbEp = 0;
          destino->tituloVisto = v;
        }
      }
      p = filmesPula(f);
      if (*p == ']') break;
      if (*p != ',') break;
      p = filmesPula(p + 1);
      if (*p != '{') break;
    }
    if (*p != ']' || *filmesPula(p + 1)) break;
    if (!objetos) { ok = 1; break; }
    if (pagina == INT_MAX || !historicoPedidoAtual(pedido)) break;
  }
fimSeries:
  free(anterior);
  if (!ok || !historicoPedidoAtual(pedido)) {
    free(acc);
    printf("[trakt] series vistas: falhou na pagina %d; lista anterior mantida\n", pagina);
    fflush(stdout);
    return;
  }
  if (nAcc > INT_MAX - *nUlt) { free(acc); return; }
  if (*ultCap < *nUlt + nAcc) {
    TkUltimo *novo = realloc(*ult, sizeof **ult * (size_t)(*nUlt + nAcc));
    if (!novo) { free(acc); return; }
    *ult = novo; *ultCap = *nUlt + nAcc;
  }
  for (int i = 0; i < nAcc; i++) {
    int k;
    for (k = 0; k < *nUlt; k++) if (!strcmp((*ult)[k].imdb, acc[i].imdb)) break;
    if (k == *nUlt) (*ult)[(*nUlt)++] = acc[i];
    else if (acc[i].tituloVisto.titulo[0]) (*ult)[k].tituloVisto = acc[i].tituloVisto;
  }
  free(acc);
  printf("[trakt] series vistas: %d (%d pagina(s))\n", nAcc, pagina);
  fflush(stdout);
}

// O "A SEGUIR" DO PROPRIO TRAKT (issue #213). O historico so diz o ultimo
// episodio visto; quem sabe se ainda ha o que ver e /shows/<id>/progress/
// watched (next_episode). Um GET por serie candidata, TK_FIOS em paralelo,
// so para quem passou do filtro de playback. Falha de rede: fica o palpite do
// historico, como antes (o enfeitar ainda confere no Cinemeta).
typedef struct { int u, estado, t, e, tvdbEp; } TarefaProx;
typedef struct {
  TarefaProx *tarefas; const TkUltimo *ult;
  int n, prox; const char *const *cab; HistoricoPedido pedido;
  pthread_mutex_t trava;
} FilaProx;

// MEMORIA DO "A SEGUIR" CONFIRMADO (B2, arranque). Cada volta da descoberta
// (arranque, escolha de perfil, sync que trouxe addons, ciclo de 5 min) refazia
// um GET por serie candidata: 21 deles = ~4 s medidos na LG e no Android, quase
// sempre com a mesma resposta. O "proximo episodio" que o Trakt devolve e funcao
// do que foi visto, e o que foi visto aparece no ultimo episodio do historico;
// entao a chave (serie, temporada e episodio vistos) basta: assistiu mais um,
// a chave muda e o GET sai de novo. Guarda so a resposta POSITIVA (estado 1):
// "sem proximo" muda sozinho quando o episodio novo vai ao ar, e nao e guardado.
#define TK_PROX_MEM 64
static struct { char imdb[24]; int tv, ev, t, e, tvdbEp; } proxMem[TK_PROX_MEM];
static int nProxMem, proxMemProx;
static pthread_mutex_t proxMemTrava = PTHREAD_MUTEX_INITIALIZER;

static int proxMemBuscar(const char *imdb, int tv, int ev, int *t, int *e, int *tvdbEp) {
  int i, r = 0;
  pthread_mutex_lock(&proxMemTrava);
  for (i = 0; i < nProxMem && !r; i++)
    if (proxMem[i].tv == tv && proxMem[i].ev == ev && !strcmp(proxMem[i].imdb, imdb)) {
      *t = proxMem[i].t; *e = proxMem[i].e; *tvdbEp = proxMem[i].tvdbEp; r = 1;
    }
  pthread_mutex_unlock(&proxMemTrava);
  return r;
}
static void proxMemGuardar(const char *imdb, int tv, int ev, int t, int e, int tvdbEp,
                           HistoricoPedido pedido) {
  int i;
  if (!pedidoTravar(pedido)) return;
  pthread_mutex_lock(&proxMemTrava);
  for (i = 0; i < nProxMem; i++)
    if (!strcmp(proxMem[i].imdb, imdb)) break;
  if (i == nProxMem) {
    if (nProxMem < TK_PROX_MEM) i = nProxMem++;
    else { i = proxMemProx; proxMemProx = (proxMemProx + 1) % TK_PROX_MEM; }
  }
  snprintf(proxMem[i].imdb, sizeof proxMem[i].imdb, "%s", imdb);
  proxMem[i].tv = tv; proxMem[i].ev = ev; proxMem[i].t = t; proxMem[i].e = e;
  proxMem[i].tvdbEp = tvdbEp;
  pthread_mutex_unlock(&proxMemTrava);
  pedidoDestravar();
}
// Esquecida quando a credencial muda (outra conta Trakt, outro historico).
static void proxMemLimpar(void) {
  pthread_mutex_lock(&proxMemTrava);
  nProxMem = 0; proxMemProx = 0;
  pthread_mutex_unlock(&proxMemTrava);
}

// Os GETs de "a seguir" sao so espera de rede: mais fios que o enfeite.
#define TK_FIOS_PROX 6

static void *fioProximo(void *x) {
  FilaProx *fila = x;
  donoHttpDefinir(fila->pedido);
  for (;;) {
    int meu, tv, ev;
    char url[160], *corpo;
    const char *imdb;
    pthread_mutex_lock(&fila->trava);
    if (fila->prox >= fila->n) { pthread_mutex_unlock(&fila->trava); return NULL; }
    meu = fila->prox++;
    pthread_mutex_unlock(&fila->trava);
    if (!historicoPedidoAtual(fila->pedido)) return NULL;
    TarefaProx *tarefa = &fila->tarefas[meu];
    const TkUltimo *ultimo = &fila->ult[tarefa->u];
    imdb = ultimo->imdb; tv = ultimo->temporada; ev = ultimo->episodio;
    if (pedidoTravar(fila->pedido)) {
      int achou = proxMemBuscar(imdb, tv, ev, &tarefa->t, &tarefa->e, &tarefa->tvdbEp);
      pedidoDestravar();
      if (achou) {
        tarefa->estado = 1;
        historicoDefinirPedido(imdb, "series", 0, fila->pedido);
        continue;
      }
    } else return NULL;
    snprintf(url, sizeof url,
             "https://api.trakt.tv/shows/%s/progress/watched?hidden=false&specials=false", imdb);
    corpo = provedorBaixar(url, 8, fila->cab);
    tarefa->estado = tk_prog_proximo(corpo, &tarefa->t, &tarefa->e);
    if (tarefa->estado == 1 && corpo) {
      const char *p = strstr(corpo, "\"next_episode\"");
      p = p ? strchr(p, '{') : NULL;
      if (p) tarefa->tvdbEp = metaep_tvdb_video(p, js_fim(p));
    }
    // O SELO DE SERIE VISTA SAI DAQUI, nao da abertura do titulo: o cabecalho
    // (aired/completed, antes de "seasons") diz se tudo o que foi ao ar foi visto.
    if (corpo) {
      const char *sz = strstr(corpo, "\"seasons\"");
      const char *fimCab = sz ? sz : corpo + strlen(corpo);
      int exib = js_int(corpo, fimCab, "aired", 0.0);
      int vist = js_int(corpo, fimCab, "completed", 0.0);
      if (exib > 0 && pedidoTravar(fila->pedido)) {
        int atual = cat_historico_definir_se_geracao(imdb, "series", vist >= exib, fila->pedido.mapa);
        if (atual && vist >= exib) vistosGuardar(&ultimo->tituloVisto, fila->pedido);
        pedidoDestravar();
      }
    }
    if (tarefa->estado == 1)
      proxMemGuardar(imdb, tv, ev, tarefa->t, tarefa->e, tarefa->tvdbEp, fila->pedido);
    free(corpo);
  }
}

static void consultarProximos(TarefaProx *v, int n, const TkUltimo *ultimo,
                               const char *const *cab, HistoricoPedido pedido) {
  pthread_t fios[TK_FIOS_PROX];
  int q, criados = 0;
  if (n <= 0) return;
  FilaProx fila = { .tarefas = v, .ult = ultimo, .n = n, .cab = cab, .pedido = pedido };
  pthread_mutex_init(&fila.trava, NULL);
  for (q = 0; q < TK_FIOS_PROX && q < n; q++)
    if (pthread_create(&fios[criados], NULL, fioProximo, &fila) == 0) criados++;
  if (!criados) fioProximo(&fila);
  for (q = 0; q < criados; q++) pthread_join(fios[q], NULL);
  pthread_mutex_destroy(&fila.trava);
}

// TODOS OS FILMES VISTOS (#212). carregarHistoricoReal le as ultimas 100
// reproducoes, e quem ve serie enche esse limite de episodios: no log da #212
// ("historico: 12 serie(s) com ultimo episodio visto") nenhum filme entrou, e
// o selo de visto do cartaz e o olho do detalhe nao tinham de onde sair.
// O mapa completo vem de TODAS as paginas de /sync/watched/movies. Desde
// junho/2026, sem page/limit o Trakt so devolve os primeiros 100 filmes.
//
// So baixa de novo quando o Trakt diz que mudou: /sync/last_activities e um
// corpo de ~1 KB, e o ciclo da descoberta roda a cada 5 min. O que a pessoa
// marca nesta TV ja entrou no historico na hora (ctxmenu/app), sem esperar.
//
typedef struct { TraktVisto *titulos; size_t n, cap; } FilmesVistos;

static const char *filmesPula(const char *p) {
  while (*p && (unsigned char)*p <= ' ') p++;
  return p;
}

// O leitor compartilhado e tolerante com objeto truncado. Aqui um corpo
// incompleto nao pode confirmar a atividade nem publicar metade do mapa.
static const char *filmesObjetoFim(const char *p) {
  char pilha[64];
  size_t n = 0;
  int texto = 0;
  for (; *p; p++) {
    if (texto) {
      if (*p == '\\') { if (!p[1]) return NULL; p++; }
      else if (*p == '"') texto = 0;
    } else if (*p == '"') texto = 1;
    else if (*p == '{' || *p == '[') {
      if (n == sizeof pilha) return NULL;
      pilha[n++] = *p;
    } else if (*p == '}' || *p == ']') {
      if (!n || pilha[n - 1] != (*p == '}' ? '{' : '[')) return NULL;
      if (--n == 0) return p + 1;
    }
  }
  return NULL;
}

static int filmesAdicionar(FilmesVistos *v, const TraktVisto *titulo) {
  if (v->n >= INT_MAX) return 0;
  if (v->n == v->cap) {
    size_t cap = v->cap ? v->cap * 2 : 256;
    void *novo;
    if (cap < v->cap || cap > SIZE_MAX / sizeof *v->titulos) return 0;
    novo = realloc(v->titulos, cap * sizeof *v->titulos);
    if (!novo) return 0;
    v->titulos = novo; v->cap = cap;
  }
  v->titulos[v->n++] = *titulo;
  return 1;
}

// Devolve o numero de OBJETOS, inclusive filmes sem IMDb: esses nao entram
// no catalogo, mas nao podem ser confundidos com a pagina vazia que encerra.
static int filmesLerPagina(const char *corpo, FilmesVistos *v) {
  const char *p;
  int objetos = 0;
  if (!corpo) return -1;
  p = filmesPula(corpo);
  if (*p != '[') return -1;
  p = filmesPula(p + 1);
  while (*p != ']') {
    const char *f, *obj;
    TraktVisto titulo = {0};
    if (*p != '{' || objetos == INT_MAX) return -1;
    f = filmesObjetoFim(p);
    if (!f) return -1;
    obj = js_valor_raiz_em(p, f, "movie");
    if (obj && *obj == '{') titulo = vistoDoBloco(obj, filmesObjetoFim(obj), 0);
    if (titulo.imdb[0]) {
      char quando[40] = "";
      js_texto_raiz_em(p, f, "last_watched_at", quando, sizeof quando);
      if (quando[0]) titulo.quandoMs = js_ms_iso(quando);
      if (!filmesAdicionar(v, &titulo)) return -1;
    }
    objetos++;
    p = filmesPula(f);
    if (*p == ']') break;
    if (*p != ',') return -1;
    p = filmesPula(p + 1);
    if (*p != '{') return -1;
  }
  return *filmesPula(p + 1) ? -1 : objetos;
}

// Sob travaCred, depois de uma resposta COMPLETA de /sync/watched/movies.
// A projeção é a parte que a Biblioteca usa para títulos fora do catálogo;
// acrescentar sem reconciliar deixava nela um filme cuja única reprodução
// tinha sido removida do Trakt. O mapa compartilhado do catálogo não é
// reescrito aqui: ele também acumula prova local e de outras fontes.
static void vistosReconciliarFilmes(const FilmesVistos *v) {
  static int presentes[VISTOS_BALDES];
  int completo = 1, mudou = 0, w = 0;
  memset(presentes, 0, sizeof presentes);
  for (size_t i = 0; i < v->n; i++) {
    unsigned h = 0;
    for (const unsigned char *p = (const unsigned char *)v->titulos[i].imdb; *p; p++)
      h = h * 33u + *p;
    h %= VISTOS_BALDES;
    int inserido = 0;
    for (int probe = 0; probe < VISTOS_BALDES; probe++, h = (h + 1) % VISTOS_BALDES) {
      if (!presentes[h]) { presentes[h] = (int)i + 1; inserido = 1; break; }
      if (!strcmp(v->titulos[presentes[h] - 1].imdb, v->titulos[i].imdb)) { inserido = 1; break; }
    }
    if (!inserido) completo = 0;
  }
  if (!completo) return;
  for (int r = 0; r < nVistos; r++) {
    const TraktVisto *velho = &vistos[r];
    int manter = 1;
    if (!velho->serie) {
      unsigned h = 0;
      manter = 0;
      for (const unsigned char *p = (const unsigned char *)velho->imdb; *p; p++)
        h = h * 33u + *p;
      h %= VISTOS_BALDES;
      for (int probe = 0; presentes[h] && probe < VISTOS_BALDES;
           probe++, h = (h + 1) % VISTOS_BALDES)
        if (!strcmp(v->titulos[presentes[h] - 1].imdb, velho->imdb)) { manter = 1; break; }
    }
    if (!manter) { mudou = 1; continue; }
    if (w != r) vistos[w] = vistos[r];
    w++;
  }
  if (!mudou) return;
  nVistos = w;
  memset(vistosIndice, 0, sizeof vistosIndice);
  for (int i = 0; i < nVistos; i++) {
    unsigned h = (unsigned)vistos[i].serie;
    for (const unsigned char *p = (const unsigned char *)vistos[i].imdb; *p; p++)
      h = h * 33u + *p;
    h %= VISTOS_BALDES;
    while (vistosIndice[h]) h = (h + 1) % VISTOS_BALDES;
    vistosIndice[h] = i + 1;
  }
  vistosMudou();
}

static int filmesAplicar(const FilmesVistos *v, HistoricoPedido pedido, int reconciliar) {
  int atual;
  if (!pedidoTravar(pedido)) return 0;
  atual = 1;
  for (size_t i = 0; atual && i < v->n; i++) {
    atual = cat_historico_definir_se_geracao(v->titulos[i].imdb, "movie", 1, pedido.mapa);
    if (atual) vistosGuardar(&v->titulos[i], pedido);
  }
  if (atual && reconciliar) vistosReconciliarFilmes(v);
  pedidoDestravar();
  if (atual && v->n) {
    printf("[visto] marcado por trakt-importacao pos=0 dur=0 assistido=0s n=%zu filmes (sem reproducao local)\n", v->n);
    fflush(stdout);
  }
  return atual;
}

int trakt_ler_filmes_vistos(const char *corpo) {
  FilmesVistos v = {0};
  HistoricoPedido pedido = historicoPedido();
  int n = filmesLerPagina(corpo, &v);
  if (n >= 0) { if (filmesAplicar(&v, pedido, 0)) n = (int)v.n; else n = -1; }
  free(v.titulos);
  return n;
}

static void carregarFilmesVistos(const char *const *cab, HistoricoPedido pedido) {
  FilmesVistos v = {0};
  char ativ[40] = "";
  char url[128], *anterior = NULL;
  int pagina = 1, ok = 0;
  char *corpo = provedorBaixar("https://api.trakt.tv/sync/last_activities", 15, cab);
  if (corpo) {
    const char *m = strstr(corpo, "\"movies\"");
    const char *o = m ? strchr(m, '{') : NULL;
    if (o) js_texto(o, js_fim(o), "watched_at", ativ, sizeof ativ);
    free(corpo);
  }
  pthread_mutex_lock(&travaCred);
  int repetida = pedido.credencial == credGeracao && pedido.mapa == filmesAtivMapa &&
    ativ[0] && !strcmp(ativ, filmesAtiv);
  pthread_mutex_unlock(&travaCred);
  if (!historicoPedidoAtual(pedido) || repetida) return;
  for (;;) {
    int st = 0, n;
    snprintf(url, sizeof url, "https://api.trakt.tv/sync/watched/movies?page=%d&limit=250&extended=full", pagina);
    corpo = provedorBaixarSt(url, 25, cab, &st);
    if (!corpo || st != 200 || (anterior && !strcmp(anterior, corpo))) { free(corpo); break; }
    n = filmesLerPagina(corpo, &v);
    free(anterior); anterior = corpo;
    if (n < 0) break;
    // O Trakt pode capar a pagina abaixo do limit solicitado. So [] encerra;
    // uma pagina de 37 objetos ainda pode ter outra depois dela.
    if (!n) { ok = 1; break; }
    if (pagina == INT_MAX || !historicoPedidoAtual(pedido)) break;
    pagina++;
  }
  free(anterior);
  if (ok && filmesAplicar(&v, pedido, 1)) {
    if (pedidoTravar(pedido)) {
    if (ativ[0]) {
      snprintf(filmesAtiv, sizeof filmesAtiv, "%s", ativ);
      filmesAtivMapa = pedido.mapa;
    }
    pedidoDestravar();
    }
    printf("[trakt] filmes vistos: %d (%d pagina(s))\n", (int)v.n, pagina);
  } else printf("[trakt] filmes vistos: falhou na pagina %d; mapa anterior mantido\n", pagina);
  fflush(stdout);
  free(v.titulos);
}

static _Atomic int continuarFalhou;
int trakt_continuar_falhou(void) { return continuarFalhou; }

// UMA OBRA, UM CARD (#244). /sync/playback traz um registro por pausa: o mesmo
// episodio pausado em cinco aparelhos eram cinco CatItem iguais. Fica o de
// `retomadoMs` mais novo por obra (a mesma regra de continuarLocal), na posicao
// do primeiro. Os ids dos registros descartados passam para a chave de quem
// ficou, para trakt_playback_remover apagar TODOS de uma vez.
static size_t obraLen(const char *imdb) {
  const char *c = strchr(imdb, ':');
  return c ? (size_t)(c - imdb) : strlen(imdb);
}
static int dedupObras(CatItem *v, int n, TkPlay *playLocal, int nPlayLocal) {
  int i, j, w = 0;
  for (i = 0; i < n; i++) {
    size_t L = obraLen(v[i].imdb);
    int achou = -1;
    for (j = 0; j < w && achou < 0; j++)
      if (obraLen(v[j].imdb) == L && !strncmp(v[j].imdb, v[i].imdb, L)) achou = j;
    if (achou < 0) { if (w != i) v[w] = v[i]; w++; continue; }
    { char velho[sizeof v[0].imdb];
      int k;
      if (v[i].retomadoMs > v[achou].retomadoMs) {
        snprintf(velho, sizeof velho, "%s", v[achou].imdb);
        v[achou] = v[i];
      } else snprintf(velho, sizeof velho, "%s", v[i].imdb);
      for (k = 0; k < nPlayLocal; k++)
        if (!strcmp(playLocal[k].chave, velho))
          snprintf(playLocal[k].chave, sizeof playLocal[k].chave, "%s", v[achou].imdb);
      printf("[trakt] playback repetido de %.*s; fica o mais recente (%s)\n",
             (int)L, v[achou].imdb, v[achou].imdb); }
  }
  return w;
}

// O HISTORICO E OS FILMES VISTOS NAO DEPENDEM DO PLAYBACK (B2, arranque). Os tres
// GETs saiam um depois do outro (playback, historico, last_activities + paginas
// de filmes) e, na LG e no Android, eram ~4 s dos 9-14 s ate a fileira "Continuar
// assistindo". Agora saem juntos; cada um escreve em estado proprio (play[]/nPlay
// so o playback, ult[]/nUlt so o historico, o mapa de vistos sob travaCred).
typedef struct {
  const char *const *cab; HistoricoPedido pedido; TkUltimo **ult; int *nUlt, *ultCap;
} PedidoHist;

// *ult entra com TK_ULT_MAX vagas (o historico); as series vistas crescem a tabela.
static void carregarHistoricoTudo(const char *const *cab, HistoricoPedido pedido,
                                  TkUltimo **ult, int *nUlt, int *ultCap) {
  carregarHistoricoReal(cab, pedido, *ult, nUlt);
  carregarSeriesVistas(cab, pedido, ult, nUlt, ultCap);
}
static void *fioHistorico(void *u) {
  PedidoHist *h = (PedidoHist *)u;
  donoHttpDefinir(h->pedido);
  carregarHistoricoTudo(h->cab, h->pedido, h->ult, h->nUlt, h->ultCap);
  return NULL;
}
static void *fioFilmesVistos(void *u) {
  PedidoHist *h = (PedidoHist *)u;
  donoHttpDefinir(h->pedido);
  carregarFilmesVistos(h->cab, h->pedido);
  return NULL;
}

int trakt_continuar(CatItem *saida, int max) {
  const char *cab[4];
  char aut[200], chave[140];
  char *corpo;
  const char *p;
  int n = 0;
  TkPlay playLocal[TK_PLAY_MAX] = {0}; int nPlayLocal = 0;
  TkUltimo *ultLocal; int nUltLocal = 0, capUltLocal = TK_ULT_MAX;
  TkProximo proxIdsLocal[TK_ULT_MAX] = {0}; int nProxLocal = 0;
  HistoricoPedido pedido = historicoPedido();
  if (!cabecalhosPedido(pedido, cab, aut, sizeof aut, chave, sizeof chave)) return 0;
  if (pedidoTravar(pedido)) { continuarFalhou = 0; pedidoDestravar(); } else return 0;
  if (!(ultLocal = calloc(TK_ULT_MAX, sizeof *ultLocal))) {
    if (pedidoTravar(pedido)) { continuarFalhou = 1; pedidoDestravar(); }
    return 0;
  }
  // Historico e filmes vistos em fios proprios enquanto o playback baixa. Sem
  // fio (pthread_create falhou, ou WebAssembly sem threads): ficam em serie,
  // depois do playback, como antes.
  PedidoHist ph = { cab, pedido, &ultLocal, &nUltLocal, &capUltLocal };
  pthread_t fioHist, fioFilmes;
  int hist = pthread_create(&fioHist, NULL, fioHistorico, &ph) == 0;
  int filmes = pthread_create(&fioFilmes, NULL, fioFilmesVistos, &ph) == 0;
  corpo = provedorBaixar("https://api.trakt.tv/sync/playback?extended=full", 25, cab);
  if (!corpo) {
    if (hist) pthread_join(fioHist, NULL);
    if (filmes) pthread_join(fioFilmes, NULL);
    if (pedidoTravar(pedido)) { continuarFalhou = 1; pedidoDestravar(); }
    free(ultLocal);
    printf("[trakt] sem resposta\n"); return 0;
  }
  // A prova de conclusao precisa estar pronta antes de consumir vagas de playback.
  if (hist) pthread_join(fioHist, NULL);
  else carregarHistoricoTudo(cab, pedido, &ultLocal, &nUltLocal, &capUltLocal);
  if (!historicoPedidoAtual(pedido)) {
    free(corpo); free(ultLocal); if (filmes) pthread_join(fioFilmes, NULL); return 0;
  }
  // O corpo e um array na raiz; js_array procura por chave, entao anda-se a mao.
  p = strchr(corpo, '[');
  p = p ? p + 1 : NULL;
  while (p && *p && n < max) {
    const char *f;
    while (*p && (unsigned char)*p <= ' ') p++;
    if (*p != '{') break;
    f = js_fim(p);
    {
      CatItem *d = &saida[n];
      const char *ep = strstr(p, "\"episode\"");
      int serie = ep && ep < f;
      char imdb[24] = "";
      memset(d, 0, sizeof *d);
      d->progresso = js_int(p, f, "progress", 0.0);
      if (d->progresso < ajustes_cw_minimo() || d->progresso >= ajustes_cw_concluido()) {
        p = js_prox(f); continue;
      }
      // QUANDO foi pausado. E o unico dado desta resposta que permite comparar
      // um item do Trakt com um do progresso da conta Nuvio: sem ele a fileira
      // "Continuar assistindo" tinha de chutar a ordem entre as duas fontes.
      // Ver retomadoMs em catalogo.h e montarContinuar em descoberta.c.
      { char quando[40];
        if (js_texto(p, f, "paused_at", quando, sizeof quando))
          d->retomadoMs = js_ms_iso(quando); }
      // O bloco "movie"/"show" tem o titulo e os ids; o "episode" traz
      // temporada e numero. Procurar "imdb" na faixa inteira pegaria o do
      // episodio, que os addons tambem aceitam mas nao identifica a obra.
      { const char *bloco = strstr(p, serie ? "\"show\"" : "\"movie\"");
        if (bloco && bloco < f) {
          const char *fb = js_fim(strchr(bloco, '{'));
          js_texto(bloco, fb, "title", d->titulo, sizeof d->titulo);
          js_texto(bloco, fb, "imdb", imdb, sizeof imdb);
          // ARTE, SINOPSE E DURACAO JA VEM AQUI (extended=full). Sem isto cada
          // item custava um GET ao Cinemeta — ate 15 deles antes de a primeira
          // fileira da home existir.
          doBlocoTrakt(d, bloco, fb, serie ? "series" : "movie");
        } }
      if (!imdb[0]) { p = js_prox(f); continue; }
      if (serie) {
        const char *fe = js_fim(strchr(ep, '{'));
        d->temporada = js_int(ep, fe, "season", 1);
        d->episodio  = js_int(ep, fe, "number", 0);
        d->tvdbEp = metaep_tvdb_video(ep, fe);
        js_texto(ep, fe, "title", d->nomeEpisodio, sizeof d->nomeEpisodio);
        snprintf(d->imdb, sizeof d->imdb, "%s:%d:%d", imdb,
                 d->temporada >= 0 && d->episodio > 0 ? d->temporada : 1, d->episodio > 0 ? d->episodio : 1);
        snprintf(d->tipo, sizeof d->tipo, "series");
      } else {
        snprintf(d->imdb, sizeof d->imdb, "%s", imdb);
        snprintf(d->tipo, sizeof d->tipo, "movie");
      }
      // So o historico posterior do MESMO episodio confirma avancar um pausado.
      int concluiu = 0;
      for (int u = 0; u < nUltLocal && !concluiu; u++)
        concluiu = !strcmp(ultLocal[u].imdb, imdb) && ultLocal[u].quandoMs > d->retomadoMs &&
          ((d->tvdbEp > 0 && ultLocal[u].tvdbEp > 0) ? d->tvdbEp == ultLocal[u].tvdbEp :
           (ultLocal[u].temporada == d->temporada && ultLocal[u].episodio == d->episodio));
      if (serie && concluiu) { p = js_prox(f); continue; }
      // O ID DO REGISTRO DE PLAYBACK, guardado aqui e em lugar nenhum mais.
      //
      // O Trakt remove um item da barra de retomada por DELETE
      // /sync/playback/<id>, e esse <id> e do REGISTRO — nao do titulo, nao do
      // IMDb. Sem guarda-lo na leitura nao ha como apaga-lo depois, e era essa
      // a metade que faltava do issue #22: "seleciono remover, o prompt some e
      // nada e removido". O local era apagado; o do Trakt voltava no ciclo
      // seguinte.
      //
      // TABELA LATERAL, e nao um campo em CatItem: sizeof(CatItem) faz parte do
      // cabecalho do cache em disco (catalogo.c), e crescer a struct invalida
      // todo cache de Home ja gravado.
      //
      // O "id" do topo do objeto e o do registro; os blocos aninhados trazem
      // "ids" (plural), que nao casa com a busca por "id".
      { double pid = js_num(p, f, "id", 0.0);
        if (nPlayLocal < TK_PLAY_MAX && pid > 0.0) {
          snprintf(playLocal[nPlayLocal].chave, sizeof playLocal[nPlayLocal].chave, "%s", d->imdb);
          snprintf(playLocal[nPlayLocal].visivel, sizeof playLocal[nPlayLocal].visivel, "%s", d->imdb);
          playLocal[nPlayLocal].id = (long long)pid;
          nPlayLocal++;
        }
      }
      // Enfeitar fica para DEPOIS do laco, em paralelo. Aqui o item ja esta
      // montado: so falta a arte e a sinopse, que vem da rede.
      n++;
      n = dedupObras(saida, n, playLocal, nPlayLocal);
    }
    p = js_prox(f);
  }
  free(corpo);
  // Os filmes vistos seguem rodando durante os GETs de "a seguir" e do enfeite
  // abaixo; so sao esperados no fim, antes de a fileira sair.
  if (!filmes) carregarFilmesVistos(cab, pedido);
  printf("[trakt] historico: %d serie(s) com ultimo episodio visto\n", nUltLocal);
  // Up Next uses Trakt next_episode when available. Only history guesses
  // need episode validation during metadata enrichment.
  nProxLocal = 0;
  { int u, nTar = 0, acabou = 0;
    TarefaProx *tar = calloc((size_t)nUltLocal, sizeof *tar);
    int *tarDe = calloc((size_t)nUltLocal, sizeof *tarDe); // ultLocal[u] -> indice em tar[]
    if (nUltLocal && (!tar || !tarDe)) {
      free(tar); free(tarDe); free(ultLocal);
      if (filmes) pthread_join(fioFilmes, NULL);
      if (pedidoTravar(pedido)) { continuarFalhou = 1; pedidoDestravar(); }
      return 0;
    }
    // Sem o toggle "Proximo episodio" o GET ainda sai: e ele que da o selo.
    for (u = 0; u < nUltLocal; u++) {
      tarDe[u] = -1;
      if (ultLocal[u].temporada == 0 || ultLocal[u].episodio <= 0 || strncmp(ultLocal[u].imdb, "tt", 2)) continue;
      tar[nTar].u = u; tar[nTar].estado = -1; tar[nTar].t = tar[nTar].e = 0;
      tarDe[u] = nTar++;
    }
    consultarProximos(tar, nTar, ultLocal, cab, pedido);
    for (u = 0; ajustes_cw_proximo() && u < nUltLocal; u++) {
      int k, alvo, proxT = ultLocal[u].temporada, proxE = ultLocal[u].episodio + 1;
      int proxTvdb = 0;
      size_t L = strlen(ultLocal[u].imdb);
      if (ultLocal[u].temporada == 0 || ultLocal[u].episodio <= 0) continue;
      if (tarDe[u] >= 0) {
        TarefaProx *r = &tar[tarDe[u]];
        if (r->estado == 0) {
          // O Trakt diz que nao ha proximo: a serie acabou (ou tudo o que foi
          // ao ar ja foi visto). Nao e "continuar".
          printf("[trakt] a seguir: %s sem proximo no Trakt (ultimo visto T%dE%d); fora\n",
                 ultLocal[u].imdb, ultLocal[u].temporada, ultLocal[u].episodio);
          acabou++;
          continue;
        }
        if (r->estado == 1) { proxT = r->t; proxE = r->e; proxTvdb = r->tvdbEp; }
      }
      // Episodio desconhecido (vinda de /sync/watched/shows): sem o proximo do
      // Trakt nao ha palpite possivel.
      if (ultLocal[u].temporada < 0 && !(tarDe[u] >= 0 && tar[tarDe[u]].estado == 1)) continue;
      for (k = 0; k < n; k++)
        if (!strncmp(saida[k].imdb, ultLocal[u].imdb, L) &&
            (saida[k].imdb[L] == 0 || saida[k].imdb[L] == ':')) break;
      if (k < n) {
        const CatItem *pausa = &saida[k];
        if (pausa->temporada < 0 || pausa->episodio <= 0 || pausa->retomadoMs <= 0 ||
            ultLocal[u].quandoMs <= pausa->retomadoMs || proxT < pausa->temporada ||
            (proxT == pausa->temporada && proxE <= pausa->episodio)) continue;
        alvo = k;
      }
      // Pausados validos nunca cedem lugar a sugestoes de outras obras.
      else if (n < max) alvo = n++;
      else {
        int vel = -1;
        for (k = 0; k < n; k++)
          if (saida[k].progresso == 0 &&
              (vel < 0 || saida[k].retomadoMs < saida[vel].retomadoMs)) vel = k;
        if (vel < 0 || saida[vel].retomadoMs >= ultLocal[u].quandoMs) continue;
        alvo = vel;
      }
      { CatItem *d = &saida[alvo];
        memset(d, 0, sizeof *d);
        d->temporada = proxT;
        d->episodio = proxE;
        d->tvdbEp = proxTvdb;
        snprintf(d->imdb, sizeof d->imdb, "%s:%d:%d", ultLocal[u].imdb, d->temporada, d->episodio);
        snprintf(d->tipo, sizeof d->tipo, "series");
        d->progresso = 0;
        d->retomadoMs = ultLocal[u].quandoMs;
        if (nProxLocal < TK_ULT_MAX) {
          TkProximo *p = &proxIdsLocal[nProxLocal++];
          snprintf(p->id, sizeof p->id, "%s", d->imdb);
          p->confirmado = tarDe[u] >= 0 && tar[tarDe[u]].estado == 1;
        }
        printf("[trakt] a seguir: %s (ultimo visto T%dE%d, %lld)\n", d->imdb, ultLocal[u].temporada, ultLocal[u].episodio, ultLocal[u].quandoMs);
      }
    }
    if (nTar)
      printf("[trakt] a seguir conferido no Trakt: %d serie(s), %d sem proximo\n", nTar, acabou);
    free(tar); free(tarDe);
  }
  // Last watched first, including next episodes after a completed episode.
  { int a, b;
    for (a = 1; a < n; a++) {
      CatItem t = saida[a];
      for (b = a - 1; b >= 0 && saida[b].retomadoMs < t.retomadoMs; b--)
        saida[b + 1] = saida[b];
      saida[b + 1] = t;
    } }
  // O MAPA DE EPISODIOS VISTOS NAO SAI DAQUI. Ele e buscado por SERIE, em
  // extras.c, quando a lista de episodios daquele titulo abre — e de la
  // alimenta vistoep.h. Uma tentativa anterior usou /sync/watched/shows, que a
  // documentacao descreve como o mapa completo por temporada; MEDIDO na TV com
  // 75 series, ela devolveu 90675 bytes com ZERO ocorrencias de "seasons" e
  // "number", mesmo com ?extended=full. Nao retentar sem medicao nova.

  // Publish only complete request-owned tables. No old worker can refill
  // them after a new profile opening clears them.
  if (pedidoTravar(pedido)) {
    if (ultCap < nUltLocal) {
      TkUltimo *novo = realloc(ult, sizeof *ult * (size_t)nUltLocal);
      if (novo) { ult = novo; ultCap = nUltLocal; }
    }
    nUlt = ultCap >= nUltLocal ? nUltLocal : 0;
    if (nUlt) memcpy(ult, ultLocal, sizeof *ult * (size_t)nUlt);
    memcpy(proxIds, proxIdsLocal, sizeof proxIdsLocal); nProxIds = nProxLocal;
    pthread_mutex_lock(&playTrava);
    memcpy(play, playLocal, sizeof playLocal); nPlay = nPlayLocal;
    pthread_mutex_unlock(&playTrava);
    pedidoDestravar();
    n = trakt_enfeitar_lote_sessao(saida, n, pedido.sessao);
    // Enfeitar pode traduzir a numeracao Trakt para a numeracao canonica do
    // addon. Preserve a chave original para DELETE, mas publique tambem a
    // chave que o usuario passou a ver.
    for (int i = 0; i < nPlayLocal; i++) {
      size_t L = obraLen(playLocal[i].chave);
      for (int k = 0; k < n; k++)
        if (obraLen(saida[k].imdb) == L && !strncmp(saida[k].imdb, playLocal[i].chave, L)) {
          snprintf(playLocal[i].visivel, sizeof playLocal[i].visivel, "%s", saida[k].imdb);
          break;
        }
    }
    { TkProximo mapeados[TK_ULT_MAX] = {0}; int nm = 0;
      for (int i = 0; i < nProxLocal && nm < TK_ULT_MAX; i++) {
        size_t L = obraLen(proxIdsLocal[i].id);
        for (int k = 0; k < n; k++)
          if (obraLen(saida[k].imdb) == L && !strncmp(saida[k].imdb, proxIdsLocal[i].id, L)) {
            mapeados[nm] = proxIdsLocal[i];
            snprintf(mapeados[nm].id, sizeof mapeados[nm].id, "%s", saida[k].imdb);
            nm++;
            break;
          }
      }
      memset(proxIdsLocal, 0, sizeof proxIdsLocal);
      memcpy(proxIdsLocal, mapeados, sizeof mapeados); nProxLocal = nm;
    }
    if (pedidoTravar(pedido)) {
      memcpy(proxIds, proxIdsLocal, sizeof proxIdsLocal); nProxIds = nProxLocal;
      pthread_mutex_lock(&playTrava);
      memcpy(play, playLocal, sizeof playLocal); nPlay = nPlayLocal;
      pthread_mutex_unlock(&playTrava);
      pedidoDestravar();
    }
  } else n = 0;
  free(ultLocal);
  if (filmes) pthread_join(fioFilmes, NULL);

  printf("[trakt] %d em andamento\n", n);
  fflush(stdout);
  return historicoPedidoAtual(pedido) ? n : 0;
}

// Alguns clientes recebem 401 apenas no feed agregado. O grafo e o
// historico publico dos perfis continuam acessiveis com a mesma credencial.
static char *socialPorSeguidos(const char *const *cab, int max) {
  char *lista=provedorBaixar("https://api.trakt.tv/users/me/following?extended=full",10,cab);
  if(!lista)return NULL;
  char *out=calloc(1,262144);size_t used=1;int n=0,consultados=0;
  if(!out){free(lista);return NULL;}out[0]='[';
  const char *p=strchr(lista,'[');p=p?p+1:NULL;
  while(p&&*p&&n<max&&consultados<8) {
    while(*p&&(unsigned char)*p<=' ')p++;
    if(*p!='{')break;
    const char *f=js_fim(p),*u=strstr(p,"\"user\"");
    if(!u||u>=f){p=js_prox(f);continue;}
    u=strchr(u,'{');const char *uf=js_fim(u);char id[128]="",url[400];
    js_texto(u,uf,"slug",id,sizeof id);
    if(!id[0] || strspn(id,"abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789-_")!=strlen(id)){p=js_prox(f);continue;}
    consultados++;
    snprintf(url,sizeof url,"https://api.trakt.tv/users/%s/watching?extended=full",id);
    char *body=provedorBaixar(url,8,cab);int agora=body&&strchr(body,'{');
    if(!agora){free(body);snprintf(url,sizeof url,"https://api.trakt.tv/users/%s/history?limit=1&extended=full",id);body=provedorBaixar(url,8,cab);}
    const char *b=body?strchr(body,'{'):NULL,*bf=b?js_fim(b):NULL;
    if(b&&bf&&bf>b+1) {
      size_t un=(size_t)(uf-u),bn=(size_t)(bf-b-2);
      if(used+un+bn+80<262144){
        int k=snprintf(out+used,262144-used,"%s{\"user\":%.*s,%s%.*s}",n?",":"",(int)un,u,
            agora?"\"action\":\"watching\",":"",(int)bn,b+1);
        used+=(size_t)k;n++;
      }
    }
    free(body);p=js_prox(f);
  }
  out[used++]=']';out[used]=0;free(lista);
  printf("[trakt] social: %d seguidos consultados, %d atividades\n",consultados,n);
  return out;
}

// Zerada por trakt_definir: credencial nova pode ter o escopo que faltava.
static _Atomic int socialSemFeed;
void trakt_social_reavaliar(void) { socialSemFeed = 0; }

int trakt_social(CatItem *saida, int max) {
  const char *cab[4];
  char aut[200], chave[140], *corpo;
  const char *p;
  int n = 0;
  // O FEED AGREGADO NAO EXISTE PARA ESTA CONTA, e isso nao muda no meio da
  // sessao. MEDIDO na LG: os dois /activities respondem 401 sempre, e o app
  // pagava os dois em TODO ciclo da home antes de cair no fallback. Um token
  // novo (trakt_definir) zera a marca, porque ai a resposta pode mudar.
  if (!ligado || max < 1) return 0;
  HistoricoPedido pedido = historicoPedido();
  if (!cabecalhosPedido(pedido, cab, aut, sizeof aut, chave, sizeof chave)) return 0;
  corpo = NULL;
  if (!socialSemFeed) {
    corpo = provedorBaixar(
      "https://api.trakt.tv/users/me/friends/activities?extended=full&page=1&limit=12",
      20, cab);
    // Contas sem o escopo social novo podem receber 401 no grafo `friends`,
    // embora o token continue valido para historico. `following` e o fallback
    // honesto: ainda sao pessoas escolhidas pelo dono, nunca atividade global.
    if (!corpo) corpo = provedorBaixar(
      "https://api.trakt.tv/users/me/following/activities?extended=full&page=1&limit=12",
      20, cab);
    if (!corpo) {
      if (pedidoTravar(pedido)) { socialSemFeed = 1; pedidoDestravar(); }
      printf("[trakt] feed agregado indisponivel nesta conta; usando os seguidos\n");
      fflush(stdout);
    }
  }
  if (!corpo) corpo=socialPorSeguidos(cab,max);
  if (!corpo) { printf("[trakt] feed social indisponivel\n"); return 0; }
  p = strchr(corpo, '['); p = p ? p + 1 : NULL;
  while (p && *p && n < max) {
    const char *f, *bu, *bm, *bs, *be, *fb;
    CatItem *d;
    char imdb[24] = "", pessoa[64] = "", acao[32] = "";
    while (*p && (unsigned char)*p <= ' ') p++;
    if (*p != '{') break;
    f = js_fim(p);
    bu = strstr(p, "\"user\"");
    bm = strstr(p, "\"movie\"");
    bs = strstr(p, "\"show\"");
    be = strstr(p, "\"episode\"");
    if (!bu || bu >= f || ((!bm || bm >= f) && (!bs || bs >= f))) {
      p = js_prox(f); continue;
    }
    d = &saida[n]; memset(d, 0, sizeof *d);
    fb = js_fim(strchr(bu, '{'));
    js_texto(bu, fb, "name", pessoa, sizeof pessoa);
    if (!pessoa[0]) js_texto(bu, fb, "username", pessoa, sizeof pessoa);
    js_texto(bu, fb, "slug", d->socialSlug, sizeof d->socialSlug);
    const char *avatar = strstr(bu, "\"avatar\"");
    if (avatar && avatar < fb) js_texto(avatar, fb, "full", d->socialAvatar, sizeof d->socialAvatar);
    snprintf(d->socialNome, sizeof d->socialNome, "%s", pessoa[0] ? pessoa : "Amigo");
    js_texto(p, f, "action", acao, sizeof acao);
    snprintf(d->pais, sizeof d->pais, "%s", pessoa[0] ? pessoa : "Amigo");
    snprintf(d->provNome, sizeof d->provNome, "%s",
             !strcmp(acao,"watching") ? "assistindo agora" :
             !strcmp(acao, "watch") || !strcmp(acao, "scrobble") ? "assistiu" :
             !strcmp(acao, "checkin") ? "registrou um check-in" :
             !strcmp(acao, "rating") ? "avaliou" : "atividade recente");
    snprintf(d->socialAcao, sizeof d->socialAcao, "%s", d->provNome);
    if (bs && bs < f) {
      fb = js_fim(strchr(bs, '{'));
      js_texto(bs, fb, "title", d->titulo, sizeof d->titulo);
      js_texto(bs, fb, "imdb", imdb, sizeof imdb);
      snprintf(d->tipo, sizeof d->tipo, "series");
      doBlocoTrakt(d, bs, fb, "series");
      if (be && be < f) {
        const char *fe = js_fim(strchr(be, '{'));
        d->temporada = js_int(be, fe, "season", 0);
        d->episodio = js_int(be, fe, "number", 0);
        js_texto(be, fe, "title", d->nomeEpisodio, sizeof d->nomeEpisodio);
        // i18n aqui, num fio de trabalho: e seguro. A tabela e const e
        // idioma_registrar sai na primeira linha quando NUVIO_TEXTO_DUMP nao
        // esta ligado. O rotulo fica GUARDADO no item, entao trocar o idioma
        // exige remontar — e ajustes.c ja chama desc_repetir() nessa troca.
        snprintf(d->direcao, sizeof d->direcao, i18n("T%dE%d%s%s"), d->temporada,
                 d->episodio, d->nomeEpisodio[0] ? "  \xc2\xb7  " : "",
                 d->nomeEpisodio);
      }
    } else {
      fb = js_fim(strchr(bm, '{'));
      js_texto(bm, fb, "title", d->titulo, sizeof d->titulo);
      js_texto(bm, fb, "imdb", imdb, sizeof imdb);
      snprintf(d->tipo, sizeof d->tipo, "movie");
      doBlocoTrakt(d, bm, fb, "movie");
      snprintf(d->direcao, sizeof d->direcao, "Filme");
    }
    if (!imdb[0]) { p = js_prox(f); continue; }
    snprintf(d->imdb, sizeof d->imdb, "%s", imdb);
    n++;
    p = js_prox(f);
  }
  free(corpo);
  // O feed ja vem ordenado do mais recente. A arte e resolvida em paralelo,
  // com o mesmo limite de tres conexoes usado pelo Continue Assistindo.
  if (n > 0) {
    FilaEnf fila;
    fila.t = calloc((size_t)n, sizeof *fila.t);
    fila.n = n; fila.sessao = pedido.sessao;
    if (fila.t) {
      int q;
      for (q = 0; q < n; q++) {
        fila.t[q].d = &saida[q];
        snprintf(fila.t[q].tipo, sizeof fila.t[q].tipo, "%s", saida[q].tipo);
      }
      enfeitarFila(&fila);
      // Arte indisponivel nao pode apagar uma pessoa real do feed.
      free(fila.t);
    }
  }
  printf("[trakt] %d atividades de amigos\n", n); fflush(stdout);
  return historicoPedidoAtual(pedido) ? n : 0;
}

static void perfilGenero(PerfilDados *d, const char *nome) {
  int i;
  if (!nome || !*nome) return;
  static const char *en[]={"drama","science-fiction","comedy","crime","thriller","action","mystery","history","fantasy","horror","adventure","romance","documentary","animation"};
  static const char *pt[]={"Drama","Ficção científica","Comédia","Crime","Suspense","Ação","Mistério","História","Fantasia","Terror","Aventura","Romance","Documentário","Animação"};
  for (unsigned k=0;k<sizeof en/sizeof *en;k++) if(!strcmp(nome,en[k])) {nome=pt[k];break;}
  for (i=0;i<d->nGeneros;i++) if (!strcmp(d->generos[i].nome,nome)) {
    d->generos[i].quantidade++; return;
  }
  if (d->nGeneros < PERFIL_MAX_GENEROS) {
    PerfilGenero *g=&d->generos[d->nGeneros++];
    snprintf(g->nome,sizeof g->nome,"%s",nome); g->quantidade=1;
  }
}

static void perfilGenerosJson(PerfilDados *d, const char *b, const char *f) {
  const char *g = strstr(b,"\"genres\"");
  if (!g || g >= f || !(g=strchr(g,'[')) || g>=f) return;
  g++;
  while (g < f) {
    char nome[40]; size_t n=0;
    while (g<f && *g!='\"' && *g!=']') g++;
    if (g>=f || *g==']') break;
    g++;
    while (g<f && *g!='\"' && n+1<sizeof nome) nome[n++]=*g++;
    nome[n]=0; perfilGenero(d,nome);
    if (g<f) g++;
  }
}

int trakt_perfil(PerfilDados *d) {
  const char *cab[4]; char aut[200],chave[140],url[360],*corpo;
  time_t agora=time(NULL); struct tm tmv; if(!localtime_r(&agora,&tmv)) memset(&tmv,0,sizeof tmv);
  char inicio[48]; int diasNoMes;
  PerfilDestaque *ranking;
  int nRanking = 0;
  if (!d || !ligado) return 0;
  memset(d,0,sizeof *d);
  HistoricoPedido pedido = historicoPedido();
  if (!cabecalhosPedido(pedido,cab,aut,sizeof aut,chave,sizeof chave)) return 0;
  static const char *meses[]={"Janeiro","Fevereiro","Março","Abril","Maio","Junho","Julho","Agosto","Setembro","Outubro","Novembro","Dezembro"};
  // O MES PASSA PELA TABELA AQUI, na composicao: "Setembro 2026" e uma string
  // montada, e a traducao de text.c casa a string inteira — ela nunca acharia
  // chave para isso. A foto 06-profile.png mostrava "Setembro 2026" no meio de
  // uma tela em ingles.
  snprintf(d->periodo,sizeof d->periodo,"%s %d",i18n(meses[tmv.tm_mon]),tmv.tm_year+1900);
  struct tm primeiro=tmv;
  primeiro.tm_mday=1;primeiro.tm_hour=primeiro.tm_min=primeiro.tm_sec=0;primeiro.tm_isdst=-1;
  time_t limite=mktime(&primeiro);struct tm utc;
  gmtime_r(&limite,&utc);
  strftime(inicio,sizeof inicio,"%Y-%m-%dT%H%%3A%M%%3A%SZ",&utc);
  // Perfil e avatar. O avatar pode ser WebP no Trakt novo; o renderer so o
  // pede se o firmware aceitar, e a tela continua completa sem ele.
  corpo=provedorBaixar("https://api.trakt.tv/users/settings?extended=full",15,cab);
  if(corpo){ const char *u=strstr(corpo,"\"user\""); const char *fu=u?js_fim(strchr(u,'{')):NULL;
    if(u&&fu){js_texto(u,fu,"name",d->nome,sizeof d->nome);js_texto(u,fu,"username",d->usuario,sizeof d->usuario);
      js_texto(u,fu,"full",d->avatar,sizeof d->avatar);} free(corpo); }
  snprintf(url,sizeof url,
    "https://api.trakt.tv/users/me/history?start_at=%s&extended=full&page=1&limit=100",inicio);
  corpo=provedorBaixar(url,25,cab);
  if (!corpo || !strchr(corpo, '[')) { free(corpo); return 0; }
  ranking = calloc(100, sizeof *ranking);
  if (!ranking) { free(corpo); return 0; }
  d->parcial = 1;
  snprintf(d->aviso, sizeof d->aviso,
           "Recorte das 100 reproducoes mais recentes do mes. Duracoes informadas pelo Trakt.");
  { const char *p=strchr(corpo,'['); p=p?p+1:NULL;
    while(p&&*p){
      const char *f,*bm,*bs,*be,*obj,*fo; char watched[32]="",imdb[24]="",titulo[128]="";
      int runtime=0,t=0,e=0,hi=-1;
      while(*p&&(unsigned char)*p<=' ')p++;
      if(*p!='{')break;
      f=js_fim(p);
      js_texto(p,f,"watched_at",watched,sizeof watched);
      bm=strstr(p,"\"movie\""); bs=strstr(p,"\"show\""); be=strstr(p,"\"episode\"");
      obj=(bs&&bs<f)?bs:((bm&&bm<f)?bm:NULL); if(!obj){p=js_prox(f);continue;}
      fo=js_fim(strchr(obj,'{')); js_texto(obj,fo,"title",titulo,sizeof titulo); js_texto(obj,fo,"imdb",imdb,sizeof imdb);
      runtime=js_int(obj,fo,"runtime",0); perfilGenerosJson(d,obj,fo);
      if(be&&be<f){const char *fe=js_fim(strchr(be,'{'));t=js_int(be,fe,"season",0);e=js_int(be,fe,"number",0);
        {int re=js_int(be,fe,"runtime",0);if(re>0)runtime=re;} d->episodios++;}
      else d->filmes++;
      d->plays++; if (runtime > 0) d->minutos += runtime;
      { int y,m,day,h,mi,s;
        if(sscanf(watched,"%d-%d-%dT%d:%d:%d",&y,&m,&day,&h,&mi,&s)==6){
          struct tm wt={0},local;wt.tm_year=y-1900;wt.tm_mon=m-1;wt.tm_mday=day;
          wt.tm_hour=h;wt.tm_min=mi;wt.tm_sec=s;time_t stamp=timegm(&wt);
          localtime_r(&stamp,&local);
          if(local.tm_year==tmv.tm_year&&local.tm_mon==tmv.tm_mon&&local.tm_mday>=1&&local.tm_mday<=31)
            d->atividade[local.tm_mday-1]++;
        }
      }
      for(int i=0;i<nRanking;i++)if(imdb[0]&&!strcmp(ranking[i].id,imdb)){hi=i;break;}
      if(hi<0&&imdb[0]&&nRanking<100){hi=nRanking++;PerfilDestaque *h=&ranking[hi];
        snprintf(h->id,sizeof h->id,"%s",imdb);snprintf(h->titulo,sizeof h->titulo,"%s",titulo);
        if(t>=0&&e>0)snprintf(h->detalhe,sizeof h->detalhe,i18n("T%dE%d"),t,e);else snprintf(h->detalhe,sizeof h->detalhe,"Filme");
        if(imdb[0]){snprintf(h->poster,sizeof h->poster,"https://images.metahub.space/poster/medium/%s/img",imdb);
          snprintf(h->backdrop,sizeof h->backdrop,"https://images.metahub.space/background/medium/%s/img",imdb);}}
      if(hi>=0){ranking[hi].plays++;if(runtime>0)ranking[hi].minutos+=runtime;}
      p=js_prox(f);
    }
  }
  free(corpo);
  for(int i=0;i<nRanking;i++)for(int j=i+1;j<nRanking;j++)
    if(ranking[j].plays>ranking[i].plays){PerfilDestaque x=ranking[i];ranking[i]=ranking[j];ranking[j]=x;}
  d->nDestaques=nRanking<PERFIL_MAX_DESTAQUES?nRanking:PERFIL_MAX_DESTAQUES;
  memcpy(d->destaques,ranking,d->nDestaques*sizeof *ranking);
  free(ranking);
  diasNoMes=31; if(tmv.tm_mon==1) diasNoMes=((tmv.tm_year+1900)%4==0)?29:28;
  else if(tmv.tm_mon==3||tmv.tm_mon==5||tmv.tm_mon==8||tmv.tm_mon==10)diasNoMes=30;
  d->nDias=diasNoMes;
  d->diaHoje=tmv.tm_mday;
  {struct tm primeiro=tmv;primeiro.tm_mday=1;mktime(&primeiro);d->primeiroDiaSemana=primeiro.tm_wday;}
  for(int i=0;i<d->nDias;i++)if(d->atividade[i])d->diasAtivosMes++;
  // Um recorte mensal nao comprova a atividade anual.
  d->diasAtivosAno=0;
  for(int i=tmv.tm_mday-1;i>=0&&i<d->nDias;i--){if(!d->atividade[i])break;d->streakAtual++;}
  // Ordena destaques e generos por volume para a leitura visual ser honesta.
  for(int i=0;i<d->nDestaques;i++)for(int j=i+1;j<d->nDestaques;j++)if(d->destaques[j].plays>d->destaques[i].plays){PerfilDestaque x=d->destaques[i];d->destaques[i]=d->destaques[j];d->destaques[j]=x;}
  for(int i=0;i<d->nGeneros;i++)for(int j=i+1;j<d->nGeneros;j++)if(d->generos[j].quantidade>d->generos[i].quantidade){PerfilGenero x=d->generos[i];d->generos[i]=d->generos[j];d->generos[j]=x;}
  printf("[trakt] perfil: %d plays, %d min, %d destaques\n",d->plays,d->minutos,d->nDestaques);fflush(stdout);
  return historicoPedidoAtual(pedido);
}

// Watchlist pages follow response metadata, with empty/repeated-page fallback
// when headers are unavailable. Collection remains a single request per type.
#define TRAKT_LISTA_PAGINA 500
#define TRAKT_LISTA_PAGINAS_MAX 64

// `*pv`/`cap` fixos (cresce=0) ou crescendo por realloc (cresce=1). `max` e o
// teto de itens; `pag` recebe quantas paginas foram lidas e `total` quantos
// itens a conta tinha ate onde foi lido (inclui os que passaram do teto).
static int listaNucleo(const char *qual, CatItem **pv, int *cap, int cresce,
                       int max, int *pag, int *total) {
  const char *cab[4];
  char aut[200], chave[140], url[200], *corpo, *anterior;
  const char *p;
  int n = 0, passo, paginas = 0, visto = 0;
  int paginavel = !strcmp(qual, "watchlist");
  HistoricoPedido pedido = historicoPedido();
  if (!cabecalhosPedido(pedido, cab, aut, sizeof aut, chave, sizeof chave)) return 0;

  // Filmes e series vem em endpoints separados; misturar as duas listas na
  // mesma fileira e o que o dono ve como "Minha Lista".
  for (passo = 0; passo < 2; passo++) {
    const char *tipo = passo ? "shows" : "movies";
    int pagina = 1;
    anterior = NULL;
    for (;;) {
      int lidos = 0, proxima = -1, status = 0;
      if (paginavel)
        // added/desc: the most recently added title comes first (#610).
        snprintf(url, sizeof url, "https://api.trakt.tv/sync/%s/%s/added/desc?page=%d&limit=%d",
                 qual, tipo, pagina, TRAKT_LISTA_PAGINA);
      else
        snprintf(url, sizeof url, "https://api.trakt.tv/sync/%s/%s", qual, tipo);
      if (!historicoPedidoAtual(pedido)) break;
      corpo = provedorGet(url, 25, cab, &status, &proxima, pagina);
      if (!corpo) {
        free(anterior);
        return status ? TRAKT_LISTA_FALHA_HTTP : TRAKT_LISTA_FALHA_REDE;
      }
      if (anterior && !strcmp(anterior, corpo)) { free(corpo); break; }
      paginas++;
      p = strchr(corpo, '[');
      p = p ? p + 1 : NULL;
      while (p && *p) {
        const char *f;
        const char *bloco;
        char imdb[24] = "", titulo[160] = "";
        while (*p && (unsigned char)*p <= ' ') p++;
        if (*p != '{') break;
        f = js_fim(p);
        lidos++;   // Pagination counts server entries, including titles without IMDb.
        bloco = strstr(p, passo ? "\"show\"" : "\"movie\"");
        if (bloco && bloco < f) {
          const char *fb = js_fim(strchr(bloco, '{'));
          js_texto(bloco, fb, "title", titulo, sizeof titulo);
          js_texto(bloco, fb, "imdb", imdb, sizeof imdb);
        }
        if (imdb[0]) {
          visto++;
          if (n < max) {
            CatItem *d;
            if (cresce && n >= *cap) {
              int nc = *cap ? *cap * 2 : 256;
              CatItem *m;
              if (nc > max) nc = max;
              m = realloc(*pv, sizeof(CatItem) * (size_t)nc);
              if (!m) { max = n; p = js_prox(f); continue; }
              *pv = m; *cap = nc;
            }
            d = &(*pv)[n];
            memset(d, 0, sizeof *d);
            snprintf(d->titulo, sizeof d->titulo, "%s", titulo);
            snprintf(d->imdb, sizeof d->imdb, "%s", imdb);
            snprintf(d->tipo, sizeof d->tipo, "%s", passo ? "series" : "movie");
            if (paginavel) { d->naLista = 1; d->fontes = CAT_FONTE_TRAKT; d->listaFontes = 1u << AJ_SALVOS_TRAKT; }
            else           d->naColecao = 1;
            // Arte SEM consultar: metahub deterministico pelo IMDb (ver
            // artemetahub.h). Uma consulta por item limitava a lista a dez.
            arte_metahub_preencher(d);
            snprintf(d->genero, sizeof d->genero, "%s",
                     i18n(passo ? "Programa de TV" : "Filme"));
            n++;
          }
        }
        p = js_prox(f);
      }
      free(anterior); anterior = corpo;
      if (!paginavel || !lidos || !proxima || pagina >= TRAKT_LISTA_PAGINAS_MAX) break;
      if (n >= max) break;   // teto da plataforma: nao pede o resto
      pagina = proxima > pagina ? proxima : pagina + 1;
    }
    free(anterior);
  }
  if (pag) *pag = paginas;
  if (total) *total = visto;
  // GERACAO VELHA NAO E LISTA VAZIA (#639). Se a credencial/perfil/mapa virou
  // no meio da leitura, esta resposta nao e autoridade nenhuma — devolver 0
  // aqui era lido pelo chamador como "a conta esta vazia": a fileira da
  // watchlist sumia inteira ate a proxima leitura boa, e os titulos da
  // biblioteca "sumiam e voltavam sozinhos". Falha como qualquer outra: o
  // chamador cai na copia guardada da sessao (o padrao de "series vistas"
  // acima, que mantem a lista anterior).
  return historicoPedidoAtual(pedido) ? n : TRAKT_LISTA_DESATUALIZADA;
}

static void listaLog(const char *qual, int n, int total, int paginas, int max) {
  printf("[trakt] %s: %d de %d (paginas %d)\n", qual, n, total, paginas);
  if (total > n)
    printf("[trakt] %s: teto %d da plataforma; %d ficaram de fora\n", qual, max,
           total - n);
  fflush(stdout);
}

int trakt_lista(const char *qual, CatItem *saida, int max) {
  int pag = 0, total = 0, n, cap = max;
  CatItem *v = saida;
  if (max <= 0) return 0;
  n = listaNucleo(qual, &v, &cap, 0, max, &pag, &total);
  listaLog(qual, n, total, pag, max);
  return n < 0 ? 0 : n;
}

int trakt_lista_cresc(const char *qual, CatItem **saida, int max) {
  int pag = 0, total = 0, n, cap = 0;
  CatItem *v = NULL;
  *saida = NULL;
  if (max <= 0) return 0;
  n = listaNucleo(qual, &v, &cap, 1, max, &pag, &total);
  listaLog(qual, n, total, pag, max);
  *saida = v;
  return n;
}

// --- gravar progresso -------------------------------------------------------

// SCROBBLE (#179). Um trabalhador unico e uma vaga PENDENTE: o ultimo pedido
// vence, entao apertar pausa repetidamente nao empilha chamadas (o Trakt limita
// a taxa). A decisao de qual chamada mandar mora em traktscrobble.c.
static pthread_mutex_t travaScr = PTHREAD_MUTEX_INITIALIZER;
static ScrobbleEstado scrEstado;
// O alvo chega congelado pelo player. O trabalhador nao volta a consultar a
// ficha: isso poderia resolver start/pause/stop em snapshots diferentes. Sem
// TVDB provado pela lista final, conserva o par numerico escolhido; ids TMDB
// ou Trakt isolados continuam no fallback numerico em vez de prova tardia.
typedef struct ScrPendente {
  int acao; TraktScrobbleAlvo alvo; double pct; HistoricoPedido pedido; struct ScrPendente *proximo;
} ScrPendente;
static ScrPendente *scrPrimeiro, *scrUltimo;
static int scrFioVivo;

static void enviarScrobble(int acao, const TraktScrobbleAlvo *alvo, double pct, HistoricoPedido pedido) {
  const char *cab[4];
  char aut[200], chave[140], corpo[400], url[64], *r;
  int status = 0;
  if (!cabecalhosCongelados(pedido, cab, aut, sizeof aut, chave, sizeof chave)) return;
  scrobble_corpo_alvo(corpo, sizeof corpo, alvo, pct);
  snprintf(url, sizeof url, "https://api.trakt.tv/scrobble/%s", scrobble_nome(acao));
  r = rede_postar_st(url, 20, cab, corpo, &status);
  // O log NUNCA leva o token. rede_postar devolvia corpo nao nulo tambem em
  // 401/422, e o log antigo dizia "ok" para isso: o erro ficava invisivel.
  if (status >= 200 && status < 300)
    printf("[trakt] %s %s %.1f%% -> ok (%d)\n", scrobble_nome(acao), alvo->id, pct, status);
  else if (status == 409)
    printf("[trakt] %s %s %.1f%% -> 409 ja registrado, ignorado\n", scrobble_nome(acao), alvo->id, pct);
  else
    printf("[trakt] %s %s %.1f%% -> FALHOU http=%d%s%.80s\n", scrobble_nome(acao), alvo->id, pct,
           status, r && *r ? " corpo=" : "", r ? r : "");
  fflush(stdout);
  free(r);
}

static void *fioScrobble(void *u) {
  (void)u;
  for (;;) {
    int acao; TraktScrobbleAlvo alvo; double pct; HistoricoPedido pedido;
    pthread_mutex_lock(&travaScr);
    if (!scrPrimeiro) { scrFioVivo = 0; pthread_mutex_unlock(&travaScr); return NULL; }
    ScrPendente *pendente = scrPrimeiro;
    scrPrimeiro = pendente->proximo; if (!scrPrimeiro) scrUltimo = NULL;
    acao = pendente->acao; pct = pendente->pct; pedido = pendente->pedido;
    alvo = pendente->alvo;
    memset(pendente, 0, sizeof *pendente); free(pendente);
    pthread_mutex_unlock(&travaScr);
    enviarScrobble(acao, &alvo, pct, pedido);
  }
}

// Recusa. Na SAIDA a sessao acabou mesmo sem chamada: com o start ainda "em
// pe" a proxima abertura do mesmo titulo nao mandaria /scrobble/start.
static int recusar(int evento) {
  if (evento == SCR_EV_SAIU) {
    pthread_mutex_lock(&travaScr); scrEstado.ativo = 0; pthread_mutex_unlock(&travaScr);
  }
  return SCR_NADA;
}

// Enfileira. Devolve a acao decidida (SCR_NADA quando nao ha o que mandar).
int trakt_scrobble_alvo(int evento, const TraktScrobbleAlvo *alvo, double posSeg,
                        double durSeg, double assistidoSeg, int assistiu) {
  int acao;
  double pct;
  pthread_t t;
  (void)assistiu;
  const char *imdb = alvo ? alvo->id : NULL;
  if (!ligado || !imdb || !*imdb || !isfinite(posSeg) || !isfinite(durSeg) ||
      !isfinite(assistidoSeg) || durSeg < 120.0) return recusar(evento);
  // PARIDADE COM O NUVIOTV OFICIAL: o start exige reproducao continua (o player
  // so o pede depois de PLR_SCR_TOCOU_S), mas a SAIDA fala pela posicao, como
  // o flushPlaybackSnapshotForSwitchOrExit de la — inclusive depois de um seek.
  if (evento != SCR_EV_SAIU && assistidoSeg < 5.0) return recusar(evento);
  if (evento == SCR_EV_SAIU && (posSeg < 1.0 || assistidoSeg < 1.0)) return recusar(evento);
  pct = 100.0 * posSeg / durSeg;
  // As validacoes acima vem ANTES da vaga pendente: nem um stop sem reproducao
  // entra na fila.
  HistoricoPedido pedido = historicoPedido();
  if (!pedido.aut[0] || !nv_perfil_sessao_travar(pedido.sessao)) return recusar(evento);
  pthread_mutex_lock(&travaScr);
  acao = scrobble_decidir(&scrEstado, evento, imdb, pct);
  if (acao != SCR_NADA) {
    if (acao == SCR_STOP) {
      printf("[visto] marcado por trakt-scrobble-player pos=%.3f dur=%.3f assistido=%.3fs id=%s\n",
             posSeg, durSeg, assistidoSeg, imdb);
      fflush(stdout);
    }
    // Coalesce only within an opening. B's start must never overwrite A's
    // queued final pause/stop while A's previous request is still in flight.
    ScrPendente *pendente = scrUltimo;
    if (!pendente || pendente->pedido.sessao != pedido.sessao ||
        pendente->pedido.credencial != pedido.credencial ||
        strcmp(pendente->alvo.id, alvo->id) || pendente->alvo.tvdbEp != alvo->tvdbEp) {
      pendente = calloc(1, sizeof *pendente);
      if (pendente) {
        if (scrUltimo) scrUltimo->proximo = pendente; else scrPrimeiro = pendente;
        scrUltimo = pendente;
      }
    }
    if (!pendente) { acao = SCR_NADA; }
    else {
      pendente->acao = acao; pendente->pct = pct; pendente->pedido = pedido;
      pendente->alvo = *alvo;
    }
    if (!scrFioVivo) {
      scrFioVivo = 1;
      if (pthread_create(&t, NULL, fioScrobble, NULL) != 0) scrFioVivo = 0;
      else pthread_detach(t);
    }
  }
  pthread_mutex_unlock(&travaScr);
  nv_perfil_sessao_destravar();
  return acao;
}

int trakt_scrobble(int evento, const char *imdb, double posSeg, double durSeg,
                   double assistidoSeg, int assistiu) {
  TraktScrobbleAlvo alvo = {{0}, 0};
  if (imdb) snprintf(alvo.id, sizeof alvo.id, "%s", imdb);
  return trakt_scrobble_alvo(evento, &alvo, posSeg, durSeg, assistidoSeg, assistiu);
}

// Saida do player: stop (>= 90%) ou pause, como sempre foi.
void trakt_marcar(const char *imdb, double posSeg, double durSeg, double assistidoSeg, int assistiu) {
  trakt_scrobble(SCR_EV_SAIU, imdb, posSeg, durSeg, assistidoSeg, assistiu);
}

// --- WATCHLIST: escrever e ler ------------------------------------------------
//
// O botao "+" da tela de titulo so mexia num vetor local (biblioteca.c), entao
// a lista do dono nos outros aparelhos nunca soube. Agora ele fala com o Trakt,
// que ja e a fonte de verdade do resto do app.
//
// O ESTADO tambem importa: sem ler de volta, o botao mostrava "+" mesmo para um
// titulo que ja estava na lista, e um segundo toque adicionaria de novo.
// ci->naLista ja e preenchido por trakt_lista na descoberta; o que faltava era
// manter esse campo em dia depois de uma escrita nossa.
typedef struct {
  char id[24], tipo[8]; int adicionar; HistoricoPedido pedido;
  uint64_t autoria;
} ComandoTracker;
static int fioListaVivo, fioHistVivo;
static uint64_t listaSessao, histSessao;
// Prova de autoria das adicoes da watchlist. O contador `added` do Trakt e a
// unica parte da resposta que distingue criar de ja existir; HTTP 2xx ou a
// presenca posterior do titulo nao provam que esta operacao criou a entrada.
// Guardamos por autoria para salvar outro titulo nao apagar a prova do aviso
// anterior que ainda pode estar visivel.
typedef struct {
  int usado;
  uint64_t autoria;
  char id[24], tipo[8];
} ListaCriouRegistro;
static ListaCriouRegistro listaCriouReg[32];
static int listaCriouRodizio;
static void listaCriouRegistrarTrancado(uint64_t autoria, const char *id, const char *tipo) {
  int livre = -1;
  if (!autoria || !id || !tipo) return;
  for (int i = 0; i < 32; i++) {
    if (listaCriouReg[i].usado && listaCriouReg[i].autoria == autoria) {
      livre = i;
      break;
    }
    if (livre < 0 && !listaCriouReg[i].usado) livre = i;
  }
  if (livre < 0) livre = listaCriouRodizio++ % 32;
  memset(&listaCriouReg[livre], 0, sizeof listaCriouReg[livre]);
  listaCriouReg[livre].usado = 1;
  listaCriouReg[livre].autoria = autoria;
  snprintf(listaCriouReg[livre].id, sizeof listaCriouReg[livre].id, "%s", id);
  snprintf(listaCriouReg[livre].tipo, sizeof listaCriouReg[livre].tipo, "%s", tipo);
}
static void listaCriouInvalidarTituloTrancado(const char *id, const char *tipo) {
  if (!id || !tipo) return;
  for (int i = 0; i < 32; i++)
    if (listaCriouReg[i].usado && !strcmp(listaCriouReg[i].id, id) &&
        !strcmp(listaCriouReg[i].tipo, tipo))
      memset(&listaCriouReg[i], 0, sizeof listaCriouReg[i]);
}
static void escritasAbrirSessao(void) {
  pthread_mutex_lock(&travaScr);
  memset(&scrEstado, 0, sizeof scrEstado);
  // Keep an already queued final outgoing action with its immutable auth.
  pthread_mutex_unlock(&travaScr);
  escritasEsquecerOperacoes();
}
static void escritasEsquecerOperacoes(void) {
  pthread_mutex_lock(&travaLista);
  fioListaVivo = 0;
  memset(listaCriouReg, 0, sizeof listaCriouReg);
  pthread_mutex_unlock(&travaLista);
  pthread_mutex_lock(&travaHistorico); fioHistVivo = 0; pthread_mutex_unlock(&travaHistorico);
  estadoEscrever(&listaEstado, TK_OP_NENHUMA);
  estadoEscrever(&historicoEstado, TK_OP_NENHUMA);
}
static int watchlistRespostaCriou(const char *resp, const char *tipo) {
  const char *raiz, *fim, *added, *afim;
  char chave[8];
  double n;
  if (!resp) return 0;
  raiz = strchr(resp, '{');
  if (!raiz) return 0;
  fim = js_fim(raiz);
  if (!fim || fim <= raiz + 1 || fim[-1] != '}') return 0;
  added = js_valor_raiz_em(raiz, fim, "added");
  if (!added || *added != '{') return 0;
  afim = js_fim(added);
  if (!afim || afim <= added + 1 || afim[-1] != '}') return 0;
  snprintf(chave, sizeof chave, "%s", tipo && !strcmp(tipo, "series") ? "shows" : "movies");
  n = js_num(added, afim, chave, 0.0);
  return n >= 1.0;
}

static void *enviarComando(void *u, int historico) {
  ComandoTracker *a = u;
  const char *cab[4]; char aut[200], chave[140], url[120], corpo[200];
  int status = 0, confirmado = 0; char *resp = NULL;
  if (cabecalhosCongelados(a->pedido, cab, aut, sizeof aut, chave, sizeof chave)) {
    snprintf(corpo, sizeof corpo, "{\"%s\":[{\"ids\":{\"imdb\":\"%s\"}}]}",
             !strcmp(a->tipo, "series") ? "shows" : "movies", a->id);
    snprintf(url, sizeof url, "https://api.trakt.tv/sync/%s%s",
             historico ? "history" : "watchlist", a->adicionar ? "" : "/remove");
    resp = rede_postar_st(url, 20, cab, corpo, &status);
    confirmado = status >= 200 && status < 300;
    if (historico && confirmado)
      confirmado = historicoDefinirPedido(a->id, a->tipo, a->adicionar, a->pedido);
  }
  if (pedidoCredTravar(a->pedido)) {
    pthread_mutex_t *travaOp = historico ? &travaHistorico : &travaLista;
    pthread_mutex_lock(travaOp);
    if (!historico && confirmado) {
      if (a->adicionar) {
        if (watchlistRespostaCriou(resp, a->tipo))
          listaCriouRegistrarTrancado(a->autoria, a->id, a->tipo);
      } else listaCriouInvalidarTituloTrancado(a->id, a->tipo);
    }
    estadoEscrever(historico ? &historicoEstado : &listaEstado,
                   confirmado ? TK_OP_CONFIRMADA : TK_OP_FALHA);
    if (historico) fioHistVivo = 0; else fioListaVivo = 0;
    pthread_mutex_unlock(travaOp);
    pedidoDestravar();
  }
  printf("[trakt] %s %s %s (%s) -> HTTP %d\n", historico ? "historico" : "watchlist",
         a->adicionar ? "add" : "del", a->id, a->tipo, status);
  fflush(stdout); free(resp); memset(a, 0, sizeof *a); free(a);
  return NULL;
}
static void *enviarLista(void *u) { return enviarComando(u, 0); }
static void *enviarHistorico(void *u) { return enviarComando(u, 1); }
static int iniciarComandoAutoria(const char *imdb, const char *tipo, int adicionar,
                                 int historico, uint64_t autoria) {
  pthread_t fio;
  ComandoTracker *a;
  pthread_mutex_t *travaOp = historico ? &travaHistorico : &travaLista;
  volatile int *estado = historico ? &historicoEstado : &listaEstado;
  if (!imdb || imdb[0] != 't') { estadoEscrever(estado, TK_OP_FALHA); return 0; }
  a = calloc(1, sizeof *a); if (!a) return 0;
  a->pedido = historicoPedido();
  if (!a->pedido.aut[0] || !pedidoTravar(a->pedido)) { free(a); return 0; }
  pthread_mutex_lock(travaOp);
  int *vivo = historico ? &fioHistVivo : &fioListaVivo;
  uint64_t *sessao = historico ? &histSessao : &listaSessao;
  if (*vivo && *sessao == a->pedido.sessao) {
    pthread_mutex_unlock(travaOp); pedidoDestravar(); free(a); return 0;
  }
  size_t k = strcspn(imdb, ":"); if (k >= sizeof a->id) k = sizeof a->id - 1;
  memcpy(a->id, imdb, k); a->id[k] = 0;
  snprintf(a->tipo, sizeof a->tipo, "%s", tipo_item(tipo, imdb)); a->adicionar = adicionar;
  a->autoria = autoria;
  *vivo = 1; *sessao = a->pedido.sessao; estadoEscrever(estado, TK_OP_PENDENTE);
  int ok = pthread_create(&fio, NULL, historico ? enviarHistorico : enviarLista, a) == 0;
  if (ok) pthread_detach(fio);
  else { *vivo = 0; estadoEscrever(estado, TK_OP_FALHA); free(a); }
  pthread_mutex_unlock(travaOp); pedidoDestravar();
  return ok;
}
int trakt_assistido_tipo(const char *imdb, const char *tipo, int marcar) {
  return iniciarComandoAutoria(imdb, tipo, marcar, 1, 0);
}
int trakt_watchlist_tipo_autoria(const char *imdb, const char *tipo, int adicionar,
                                 uint64_t autoria) {
  return iniciarComandoAutoria(imdb, tipo, adicionar, 0, autoria);
}
int trakt_watchlist_tipo(const char *imdb, const char *tipo, int adicionar) {
  return trakt_watchlist_tipo_autoria(imdb, tipo, adicionar, 0);
}

// 1 somente quando uma escrita confirmada da watchlist foi a adicao com ESTA
// autoria, deste mesmo titulo/tipo, e o contador `added` da resposta provou
// criacao. `existing`, corpo ausente/incompleto, falha, autoria zero ou
// resposta ambigua voltam 0.
int trakt_watchlist_criou(const char *imdb, const char *tipo, uint64_t autoria) {
  char id[24];
  const char *tp;
  size_t k;
  int r = 0;
  if (!imdb || imdb[0] != 't' || !autoria) return 0;
  k = strcspn(imdb, ":");
  if (k >= sizeof id) k = sizeof id - 1;
  memcpy(id, imdb, k); id[k] = 0;
  tp = tipo_item(tipo, imdb);
  pthread_mutex_lock(&travaLista);
  for (int i = 0; i < 32; i++)
    if (listaCriouReg[i].usado && listaCriouReg[i].autoria == autoria &&
        !strcmp(listaCriouReg[i].id, id) && !strcmp(listaCriouReg[i].tipo, tp)) {
      r = 1;
      break;
    }
  pthread_mutex_unlock(&travaLista);
  return r;
}

void trakt_assistido(const char *imdb, int marcar) {
  (void)trakt_assistido_tipo(imdb, cat_tipo_por_imdb(imdb), marcar);
}

void trakt_watchlist(const char *imdb, int adicionar) {
  (void)trakt_watchlist_tipo(imdb, cat_tipo_por_imdb(imdb), adicionar);
}

// --- NOTA (/sync/ratings) ------------------------------------------------------
//
// A REACAO DOS CREDITOS (reacao.c) vira nota no Trakt quando ele esta ligado —
// decisao do dono. Um pedido por resposta, num fio proprio e destacado; o
// alvo viaja num bloco alocado, entao duas respostas seguidas nao disputam um
// buffer global (a reacao e rara: no maximo uma por titulo).
typedef struct { char id[40]; char tipo[8]; int nota; HistoricoPedido pedido;
  int perfil, conferirRemota; unsigned long long rev; char hexDono[65], vinculo[65]; } AlvoNota;

int trakt_nota_vinculo(int perfil, char *out) {
  pthread_mutex_lock(&travaCred);
  int ok = ligado && !sessaoMorta && perfil == notaPerfil && notaVinculo[0];
  if (ok) memcpy(out, notaVinculo, sizeof notaVinculo);
  pthread_mutex_unlock(&travaCred);
  return ok;
}

static HistoricoPedido pedidoNota(int perfil, const char *vinculo) {
  HistoricoPedido p = {0};
  p.sessao = nv_perfil_sessao_ler();
  pthread_mutex_lock(&travaCred);
  if (ligado && !sessaoMorta && !estadoLer(&credRecusada) && perfil == notaPerfil && notaVinculo[0] &&
      !strcmp(vinculo, notaVinculo)) {
    p.credencial = credGeracao;
    snprintf(p.aut, sizeof p.aut, "Authorization: Bearer %s", token);
    snprintf(p.chave, sizeof p.chave, "trakt-api-key: %s", cliente);
  }
  pthread_mutex_unlock(&travaCred);
  return p;
}

static int notaPedidoAtual(HistoricoPedido p) {
  if (!pedidoCredTravar(p)) return 0;
  int ok = ligado && !sessaoMorta && !estadoLer(&credRecusada);
  pedidoDestravar();
  return ok;
}

int trakt_nota_conta(int perfil, const char *vinculo, char *out, size_t tam) {
  HistoricoPedido p = pedidoNota(perfil, vinculo);
  const char *cab[4], *u, *fim;
  char aut[200], chave[140];
  if (!notaPedidoAtual(p) || !cabecalhosCongelados(p, cab, aut, sizeof aut, chave, sizeof chave)) return 0;
  char *r = provedorBaixar("https://api.trakt.tv/users/settings?extended=full", 15, cab);
  u = r ? js_valor_raiz_em(r, NULL, "user") : NULL;
  fim = u && *u == '{' ? js_fim(u) : NULL;
  int ok = fim && fim > u && fim[-1] == '}' && notaPedidoAtual(p) &&
           js_texto_raiz_em(u, fim, "username", out, tam) && strlen(out) + 1 < tam;
  free(r);
  return ok;
}

int trakt_nota_corpo(char *dst, size_t tam, const char *imdb, const char *tipo, int nota) {
  char id[24], extra; int t, e, n;
  if (!dst || !tam || !imdb || strncmp(imdb, "tt", 2) || nota < 0 || nota > 10) return 0;
  size_t k = strcspn(imdb, ":");
  if (k < 3 || k >= sizeof id) return 0;
  for (size_t i = 2; i < k; i++) if (imdb[i] < '0' || imdb[i] > '9') return 0;
  memcpy(id, imdb, k); id[k] = 0;
  if (imdb[k]) {
    if (sscanf(imdb + k, ":%d:%d%c", &t, &e, &extra) != 2 || t < 0 || e < 1) return 0;
    n = snprintf(dst, tam, "{\"shows\":[{\"ids\":{\"imdb\":\"%s\"},\"seasons\":[{\"number\":%d,\"episodes\":[{\"number\":%d,\"rating\":%d}]}]}]}", id, t, e, nota);
  } else n = snprintf(dst, tam, "{\"%s\":[{\"rating\":%d,\"ids\":{\"imdb\":\"%s\"}}]}",
                       tipo && !strcmp(tipo, "series") ? "shows" : "movies", nota, id);
  return n > 0 && (size_t)n < tam;
}

// -1: resposta incompleta, 0: ausente/diferente, 1: ja tem o mesmo valor.
static int notaRemotaPagina(const AlvoNota *a, const char *r, int *lidos) {
  if (!r) return -1;
  r += strspn(r, " \r\n\t");
  if (*r != '[') return -1;
  const char *fim = js_fim(r);
  if (!fim || fim <= r || fim[-1] != ']' || fim[strspn(fim, " \r\n\t")]) return -1;
  const char *suf = strchr(a->id, ':');
  const char *tipo = !strcmp(a->tipo, "series") ? "show" : "movie";
  int t = 0, e = 0;
  if (suf && sscanf(suf, ":%d:%d", &t, &e) != 2) return -1;
  for (const char *p = js_raiz_array(r); p && p < fim - 1; ) {
    const char *f = *p == '{' ? js_fim(p) : NULL;
    if (!f || f <= p || f > fim - 1 || f[-1] != '}') return -1;
    const char *obra = js_valor_raiz_em(p, f, tipo);
    const char *of = obra && *obra == '{' ? js_fim(obra) : NULL;
    const char *ids = of ? js_valor_raiz_em(obra, of, "ids") : NULL;
    const char *idf = ids && *ids == '{' ? js_fim(ids) : NULL;
    char imdb[24];
    size_t len = suf ? (size_t)(suf - a->id) : strlen(a->id);
    if (idf && js_texto_raiz_em(ids, idf, "imdb", imdb, sizeof imdb) &&
        strlen(imdb) == len && !strncmp(imdb, a->id, len)) {
      const char *ep = suf ? js_valor_raiz_em(p, f, "episode") : NULL;
      const char *ef = ep && *ep == '{' ? js_fim(ep) : NULL;
      if ((!suf || (ef && js_num(ep, ef, "season", -1) == t &&
                         js_num(ep, ef, "number", -1) == e)) &&
          js_num(p, f, "rating", -1) == a->nota) return 1;
    }
    (*lidos)++;
    const char *sep = f + strspn(f, " \r\n\t");
    if (sep == fim - 1) return 0;
    if (*sep != ',') return -1;
    p = sep + 1 + strspn(sep + 1, " \r\n\t");
    if (p == fim - 1) return -1;
  }
  return r + 1 + strspn(r + 1, " \r\n\t") == fim - 1 ? 0 : -1;
}

static int notaRemota(const AlvoNota *a, const char **cab) {
  const char *tipo = strchr(a->id, ':') ? "episodes" :
                     !strcmp(a->tipo, "series") ? "shows" : "movies";
  int pagina = 1;
  const int limite = 100;
  while (pagina > 0 && pagina <= 64 && notaPedidoAtual(a->pedido)) {
    char url[160];
    int proxima, lidos = 0;
    snprintf(url, sizeof url, "https://api.trakt.tv/sync/ratings/%s?page=%d&limit=%d",
             tipo, pagina, limite);
    char *r = provedorGet(url, 20, cab, NULL, &proxima, pagina);
    int igual = notaRemotaPagina(a, r, &lidos);
    free(r);
    if (igual != 0 || proxima == 0) return igual;
    // Sem cabecalho, uma pagina cheia nao prova que a busca terminou.
    if (proxima < 0) return lidos < limite ? 0 : -1;
    pagina = proxima;
  }
  return -1;
}

static void *enviarNota(void *u) {
  AlvoNota *a = (AlvoNota *)u;
  const char *cab[4];
  char aut[200], chave[140], corpo[300];
  char *resp;
  int status = 0;
  if ((a->rev && !notaPedidoAtual(a->pedido)) ||
      !cabecalhosCongelados(a->pedido, cab, aut, sizeof aut, chave, sizeof chave) ||
      !trakt_nota_corpo(corpo, sizeof corpo, a->id, a->tipo, a->nota)) goto tentar;
  if (a->conferirRemota) {
    int remoto = notaRemota(a, cab);
    if (remoto < 0 ||
        !diario_provedor_envio_atual(0, a->perfil, a->rev, a->hexDono, a->vinculo) ||
        !notaPedidoAtual(a->pedido)) goto tentar;
    if (remoto) goto concluir;
  }
  resp = rede_postar_st(a->nota ? "https://api.trakt.tv/sync/ratings" : "https://api.trakt.tv/sync/ratings/remove", 20, cab, corpo, &status);
  printf("[trakt] nota %d %s (%s) -> HTTP %d\n", a->nota, a->id, a->tipo, status);
  fflush(stdout);
  // a conclusao e vinculada a edicao exata pela revisao e ao dono de origem
  // que o fio carrega desde o despacho — ver diario.h
  int ok = status >= 200 && status < 300;
  if (resp && strstr(resp, "\"not_found\"") && strstr(strstr(resp, "\"not_found\""), "\"ids\"")) ok = 0;
  free(resp);
  if (!ok) goto tentar;
concluir:
  if (a->rev) diario_provedor_concluir(0, a->perfil, a->rev, a->hexDono);
  free(a);
  return NULL;
tentar:
  if (a->rev) diario_provedor_liberar(0, a->perfil, a->rev, a->hexDono);
  free(a);
  return NULL;
}

static int avaliarInterno(const char *imdb, const char *tipo, int nota, int perfil,
                          unsigned long long rev, const char *hexDono, const char *vinculo,
                          int conferirRemota) {
  AlvoNota *a;
  pthread_t f;
  char corpo[300];
  if (!trakt_nota_corpo(corpo, sizeof corpo, imdb, tipo, nota)) return 0;
  a = (AlvoNota *)calloc(1, sizeof *a);
  if (!a) return 0;
  snprintf(a->id, sizeof a->id, "%s", imdb);
  snprintf(a->tipo, sizeof a->tipo, "%s", tipo_item(tipo, imdb));
  a->nota = nota;
  a->pedido = vinculo ? pedidoNota(perfil, vinculo) : historicoPedido();
  a->perfil = perfil; a->rev = rev;
  a->conferirRemota = conferirRemota;
  if (vinculo) snprintf(a->vinculo, sizeof a->vinculo, "%s", vinculo);
  if (hexDono) snprintf(a->hexDono, sizeof a->hexDono, "%s", hexDono);
  if (!a->pedido.aut[0]) { free(a); return 0; }
  // a durabilidade da intencao e do journal do Diario (mesma edicao, mesmo
  // registro) — quem chama com rev e o proprio Diario; a reacao dos creditos
  // segue fire-and-forget sem rev, como sempre foi.
  if (pthread_create(&f, NULL, enviarNota, a) != 0) {
    free(a); return 0;
  }
  pthread_detach(f);
  return 1;
}
int trakt_avaliar(const char *imdb, const char *tipo, int nota) {
  return avaliarInterno(imdb, tipo, nota, 0, 0, NULL, NULL, 0);
}
int trakt_avaliar_rev(const char *imdb, const char *tipo, int nota, int perfil,
                      unsigned long long rev, const char *hexDono, const char *vinculo,
                      int conferirRemota) {
  if (!vinculo || !*vinculo) return 0;
  return avaliarInterno(imdb, tipo, nota, perfil, rev, hexDono, vinculo, conferirRemota);
}

// --- RESENHAS (/comments) -----------------------------------------------------
//
// Cinema B, CB-14b/CB-14c (pedido do dono em 20/12/2026): a resenha escrita no
// app vira comentario publico no Trakt, e Util curte a resenha de outra pessoa.
// Um pedido por vez, num fio destacado; o estado e lido no laco de desenho. O
// texto da resenha NUNCA vai para o log.
static pthread_mutex_t travaComent = PTHREAD_MUTEX_INITIALIZER;
static volatile int comentEstado, comentFioVivo;
typedef struct {
  HistoricoPedido pedido;
  char id[24], tipo[8];
  char *texto;
  int spoiler, curtir;
  long long comentario;   // > 0: curtir/descurtir este comentario
} AlvoComent;

int trakt_resenha_estado(void) {
  pthread_mutex_lock(&travaComent);
  int e = comentEstado;
  pthread_mutex_unlock(&travaComent);
  return e;
}
void trakt_resenha_estado_limpar(void) {
  pthread_mutex_lock(&travaComent);
  if (!comentFioVivo) comentEstado = TK_RESENHA_NADA;
  pthread_mutex_unlock(&travaComent);
}
static void *enviarComent(void *u) {
  AlvoComent *a = u;
  const char *cab[4]; char aut[200], chave[140], url[120];
  int st = 0, ok = 0; char *r = NULL;
  if (cabecalhosCongelados(a->pedido, cab, aut, sizeof aut, chave, sizeof chave)) {
    if (a->comentario > 0) {
      snprintf(url, sizeof url, "https://api.trakt.tv/comments/%lld/like", a->comentario);
      r = a->curtir ? rede_postar_st(url, 20, cab, "{}", &st) : rede_apagar(url, 20, cab, &st);
    } else {
      Jsw w;
      trakt_resenha_corpo(&w, a->id, a->tipo, a->texto, a->spoiler);
      snprintf(url, sizeof url, "https://api.trakt.tv/comments");
      r = rede_postar_st(url, 20, cab, jsw_texto_final(&w), &st);
      jsw_livre(&w);
    }
    ok = st >= 200 && st < 300;
  }
  pthread_mutex_lock(&travaComent);
  comentEstado = ok ? TK_RESENHA_OK : TK_RESENHA_FALHA;
  comentFioVivo = 0;
  pthread_mutex_unlock(&travaComent);
  printf("[trakt] resenha %s %s -> HTTP %d\n",
         a->comentario > 0 ? (a->curtir ? "curtir" : "descurtir") : "publicar", a->id, st);
  fflush(stdout);
  free(r);
  if (a->texto) { memset(a->texto, 0, strlen(a->texto)); free(a->texto); }
  memset(a, 0, sizeof *a); free(a);
  return NULL;
}
static int iniciarComent(AlvoComent *a) {
  pthread_t fio;
  int ok;
  a->pedido = historicoPedido();
  if (!a->pedido.aut[0]) { free(a->texto); free(a); return 0; }
  pthread_mutex_lock(&travaComent);
  if (comentFioVivo) { pthread_mutex_unlock(&travaComent); free(a->texto); free(a); return 0; }
  comentFioVivo = 1; comentEstado = TK_RESENHA_ENVIANDO;
  ok = pthread_create(&fio, NULL, enviarComent, a) == 0;
  if (ok) pthread_detach(fio);
  else { comentFioVivo = 0; comentEstado = TK_RESENHA_FALHA; free(a->texto); free(a); }
  pthread_mutex_unlock(&travaComent);
  return ok;
}
int trakt_resenha_publicar(const char *imdb, const char *tipo, const char *texto, int spoiler) {
  AlvoComent *a;
  size_t k;
  if (!imdb || imdb[0] != 't' || imdb[1] != 't' || !texto) return 0;
  if (trakt_resenha_palavras(texto) < TRAKT_RESENHA_MIN_PALAVRAS) return 0;
  a = calloc(1, sizeof *a); if (!a) return 0;
  k = strcspn(imdb, ":"); if (k >= sizeof a->id) k = sizeof a->id - 1;
  memcpy(a->id, imdb, k); a->id[k] = 0;
  snprintf(a->tipo, sizeof a->tipo, "%s", tipo_item(tipo, imdb));
  a->texto = strdup(texto); a->spoiler = spoiler ? 1 : 0;
  if (!a->texto) { free(a); return 0; }
  return iniciarComent(a);
}
int trakt_resenha_curtir(long long comentario, int curtir) {
  AlvoComent *a;
  if (comentario <= 0) return 0;
  a = calloc(1, sizeof *a); if (!a) return 0;
  snprintf(a->id, sizeof a->id, "%lld", comentario);
  a->comentario = comentario; a->curtir = curtir ? 1 : 0;
  return iniciarComent(a);
}
