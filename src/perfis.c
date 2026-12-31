void servidores_perfil_trocou(void);   // servidores.c: cancel in-flight work, load this profile
#include "perfis.h"
#include "sessao.h"
#include "nuvem.h"
#include "dados.h"
#include "ialegtrad_arquivos.h"
#include "fileiras.h"   /* fil_definir_perfil: a escolha de fileiras e por perfil */
#include "homefil.h"
// fontepref_definir_perfil DECLARADA A MAO, e nao por #include: fontepref.h
// puxa streams.h, que puxa SDL, e tests/perfilsel.sh compila perfis.c SOZINHO
// (com js.c e jsw.c) exatamente para provar que a regra de perfil nao depende
// de SDL nem de rede. Um include aqui quebraria esse teste sem que nada nesta
// tela tivesse mudado. A fonte lembrada e por perfil pela mesma razao que as
// fileiras sao — ver fontepref.h.
void fontepref_definir_perfil(int perfil);
// Mesma razao: a legenda escolhida a mao (legmemoria.h, 2.0.3) e por perfil.
void legmem_definir_perfil(int perfil);
void audiomem_definir_perfil(int perfil);
// Mesma razao (arteescolha.h nao puxa SDL, mas fica no mesmo molde).
void arteesc_definir_perfil(int perfil);
// Mesma razao: ajustes.h puxa SDL. O ajuste "Usar os addons do perfil
// principal" (Ajustes > Conta), ver perfis_ativo_addons.
int ajustes_addons_do_principal(void);
#include "trava.h"
#include "admin.h"
#include "perfilregras.h"
#include "js.h"
#include "jsw.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <pthread.h>
#include <stdatomic.h>

#if defined(__APPLE__) && (defined(__GNUC__) || defined(__clang__))
extern void sensesofa_reavaliar(void) __attribute__((weak_import));
extern void senseregras_apagar_perfil(int) __attribute__((weak_import));
extern void senseregras_esquecer(void) __attribute__((weak_import));
extern void sensebyok_esquecer_tudo(void) __attribute__((weak_import));
extern void avatar_store_apagar_perfil(int indice) __attribute__((weak_import));
extern void farolconsent_esquecer_perfil(int indice) __attribute__((weak_import));
extern unsigned long long farolconsent_identidade(int *, unsigned long long *) __attribute__((weak_import));
#elif defined(__GNUC__) || defined(__clang__)
#pragma weak sensesofa_reavaliar
#pragma weak senseregras_apagar_perfil
#pragma weak senseregras_esquecer
#pragma weak sensebyok_esquecer_tudo
extern void sensesofa_reavaliar(void);
extern void senseregras_apagar_perfil(int);
extern void senseregras_esquecer(void);
extern void sensebyok_esquecer_tudo(void);
extern void avatar_store_apagar_perfil(int indice) __attribute__((weak));
extern void farolconsent_esquecer_perfil(int indice) __attribute__((weak));
extern unsigned long long farolconsent_identidade(int *, unsigned long long *) __attribute__((weak));
#endif

static void esquecerPermissaoDaVaga(int indice) {
#if defined(__GNUC__) || defined(__clang__)
  if (farolconsent_esquecer_perfil) farolconsent_esquecer_perfil(indice);
#else
  (void)indice;
#endif
}

static unsigned long long contaDaLimpeza(void) {
#if defined(__GNUC__) || defined(__clang__)
  if (farolconsent_identidade) return farolconsent_identidade(NULL, NULL);
#endif
  return 0;
}

static void esquecerPerfilRemovido(int indice) {
  esquecerPermissaoDaVaga(indice);
  ialegtrad_cache_esquecer_perfil(contaDaLimpeza(), indice);
}

static _Atomic uint64_t sessaoGeracao = 1;
static _Atomic uint64_t identidadeGeracao = 1;
// Primeira sessao da identidade em uso. Dela ate a sessao atual so houve
// renovacao de token: o mesmo dono, com as mesmas fontes.
static _Atomic uint64_t sessaoBase = 1;
// Versão local das mutações de perfil. Uma consulta que começou antes de um
// push/delete local não pode publicar a lista antiga depois dele: isso tanto
// reverteria a interface quanto faria a limpeza de avatares confundir um
// perfil recém-criado com um perfil excluído.
static _Atomic uint64_t mutacaoGeracao = 1;
static atomic_int pinEstadoConfirmado;
static atomic_int arranqueAutomaticoEstado;
enum {
  ARRANQUE_AUTO_NENHUM = 0,
  ARRANQUE_AUTO_AGUARDA_INVALIDACAO = 1,
  ARRANQUE_AUTO_AGUARDA_CONFIRMACAO = 2,
  ARRANQUE_AUTO_ESCOLHIDO = 3
};
static pthread_mutex_t sessaoTrava;
typedef struct PullOrdem {
  uint64_t mutacao;
  struct PullOrdem *proximo;
} PullOrdem;
static pthread_mutex_t pullOrdemTrava;
static pthread_cond_t pullOrdemSinal;
static PullOrdem *pullFila;
static pthread_once_t sessaoUmaVez = PTHREAD_ONCE_INIT;
static void (*sessaoAntes)(void);
static void sessaoTravaIniciar(void) {
  pthread_mutexattr_t attr;
  pthread_mutexattr_init(&attr);
  pthread_mutexattr_settype(&attr, PTHREAD_MUTEX_RECURSIVE);
  pthread_mutex_init(&sessaoTrava, &attr);
  pthread_mutexattr_destroy(&attr);
  pthread_mutex_init(&pullOrdemTrava, NULL);
  pthread_cond_init(&pullOrdemSinal, NULL);
}
uint64_t perfis_sessao_geracao(void) {
  return atomic_load_explicit(&sessaoGeracao, memory_order_acquire);
}
int perfis_sessao_atual(uint64_t geracao) { return geracao == perfis_sessao_geracao(); }
uint64_t perfis_identidade_geracao(void) {
  return atomic_load_explicit(&identidadeGeracao, memory_order_acquire);
}
int perfis_identidade_atual(uint64_t geracao) { return geracao == perfis_identidade_geracao(); }
int perfis_sessao_travar(uint64_t geracao) {
  pthread_once(&sessaoUmaVez, sessaoTravaIniciar);
  pthread_mutex_lock(&sessaoTrava);
  if (perfis_sessao_atual(geracao)) return 1;
  pthread_mutex_unlock(&sessaoTrava);
  return 0;
}
int perfis_sessao_tentar(uint64_t geracao) {
  pthread_once(&sessaoUmaVez, sessaoTravaIniciar);
  if (pthread_mutex_trylock(&sessaoTrava) != 0) return -1;
  if (perfis_sessao_atual(geracao)) return 1;
  pthread_mutex_unlock(&sessaoTrava);
  return 0;
}
static int perfis_identidade_travar(uint64_t geracao) {
  pthread_once(&sessaoUmaVez, sessaoTravaIniciar);
  pthread_mutex_lock(&sessaoTrava);
  if (perfis_identidade_atual(geracao)) return 1;
  pthread_mutex_unlock(&sessaoTrava);
  return 0;
}
uint64_t perfis_fonte_base(void) {
  return atomic_load_explicit(&sessaoBase, memory_order_acquire);
}
int perfis_fonte_atual(uint64_t geracao) {
  return geracao >= perfis_fonte_base() && geracao <= perfis_sessao_geracao();
}
int perfis_fonte_travar(uint64_t geracao) {
  pthread_once(&sessaoUmaVez, sessaoTravaIniciar);
  pthread_mutex_lock(&sessaoTrava);
  if (perfis_fonte_atual(geracao)) return 1;
  pthread_mutex_unlock(&sessaoTrava);
  return 0;
}
void perfis_sessao_destravar(void) { pthread_mutex_unlock(&sessaoTrava); }
void perfis_ao_abrir_sessao(void (*antes)(void)) { sessaoAntes = antes; }
static void sessaoAvancar(void) {
  uint64_t g = atomic_fetch_add_explicit(&sessaoGeracao, 1, memory_order_acq_rel) + 1;
  if (!g) atomic_fetch_add_explicit(&sessaoGeracao, 1, memory_order_acq_rel);
}
static void identidadeAvancar(void) {
  uint64_t g = atomic_fetch_add_explicit(&identidadeGeracao, 1, memory_order_acq_rel) + 1;
  if (!g) atomic_fetch_add_explicit(&identidadeGeracao, 1, memory_order_acq_rel);
  // A base sobe antes da sessao: nenhum leitor aceita o dono anterior no meio.
  atomic_store_explicit(&sessaoBase, perfis_sessao_geracao() + 1, memory_order_release);
  sessaoAvancar();
}
void perfis_invalidar_sessao(void) {
  pthread_once(&sessaoUmaVez, sessaoTravaIniciar);
  pthread_mutex_lock(&sessaoTrava);
  identidadeAvancar();
  atomic_store_explicit(&pinEstadoConfirmado, 0, memory_order_release);
  pthread_mutex_unlock(&sessaoTrava);
  if (sensesofa_reavaliar) sensesofa_reavaliar();
}
void perfis_invalidar_token(void) {
  pthread_once(&sessaoUmaVez, sessaoTravaIniciar);
  pthread_mutex_lock(&sessaoTrava);
  sessaoAvancar();
  atomic_store_explicit(&pinEstadoConfirmado, 0, memory_order_release);
  pthread_mutex_unlock(&sessaoTrava);
  if (sensesofa_reavaliar) sensesofa_reavaliar();
}

#define ARQ_ATIVO "perfil.txt"
#define ARQ_LISTA "perfis.txt"

static ContaPerfil lista[CONTA_PERFIL_MAX];
static int n;
static char dono[64];
static atomic_int ativo = 1;
// ESCOLHIDO E DE SESSAO, GRAVADO E DE DISCO — e a diferenca entre as duas e a
// mudanca de comportamento inteira desta tela.
//
// Antes so existia `escolhido`, e perfis_carregar_ativo() o ligava ao ler
// perfil.txt: a tela aparecia UMA VEZ POR INSTALACAO e nunca mais. Numa TV de
// sala isso significa que quem liga o aparelho herda em silencio o perfil de
// quem o desligou — e como `p_profile_id` vai em quase toda RPC, o app passa a
// ESCREVER progresso no perfil da outra pessoa sem nunca ter perguntado.
//
// Agora `escolhido` zera a cada arranque (a pergunta vale uma vez por sessao) e
// `gravado` guarda que existe uma resposta de ontem — que e o que permite ao
// Voltar dispensar a tela sem escolher nada, e o que faz o cursor nascer no
// perfil certo.
static int escolhido;      // 1 depois que o usuario decidiu NESTA sessao
// A identidade (+1) em que a tela se dispensou por nao haver escolha: um perfil
// so, sem PIN. Ver perfis_sem_escolha_manter.
static _Atomic uint64_t semEscolhaIdentidade;
static int gravado;        // 1 quando perfil.txt existia no arranque
static int lembrarUltimo;  // opt-in startup policy, supplied by device Settings

void perfis_lembrar_ultimo_configurar(int ligado) { lembrarUltimo = ligado != 0; }

// Existing isolated fixtures omit sessao.c. A complete app always captures
// both fields locally, without refreshing or doing HTTP on the UI thread.
#if defined(__APPLE__) && (defined(__GNUC__) || defined(__clang__))
// This producer must keep its epoch definitions strong. Import only the two
// optional session helpers; Mach-O needs weak_import for an absent provider.
extern int sessao_identidade_local_copiar(char *, size_t, char *, size_t) __attribute__((weak_import));
extern void sessao_token_recusado(const char *) __attribute__((weak_import));
extern int perfil_infantil(int) __attribute__((weak_import));
extern int farolconsent_estado_perfil(int) __attribute__((weak_import));
#elif defined(__GNUC__) || defined(__clang__)
#pragma weak sessao_identidade_local_copiar
#pragma weak sessao_token_recusado
#pragma weak perfil_infantil
#pragma weak farolconsent_estado_perfil
extern int perfil_infantil(int);
extern int farolconsent_estado_perfil(int);
#endif
typedef struct {
  uint64_t sessao;
  uint64_t identidade;
  int usarIdentidade;
  char usuario[80], jwt[3000];
  int legado;
  const atomic_uint *edicao;
  unsigned geracaoEdicao;
  pthread_mutex_t *travaEdicao;
} PedidoPerfis;
static int pedidoPerfisAtual(const PedidoPerfis *p) {
  int gerOk = p->usarIdentidade ? perfis_identidade_atual(p->identidade)
                                : perfis_sessao_atual(p->sessao);
  return gerOk && !strcmp(p->usuario, sessao_usuario()) &&
         (!p->edicao || p->geracaoEdicao == atomic_load(p->edicao));
}
static char *rpcPerfisCorpo(PedidoPerfis *p, const char *funcao, const char *corpo, int *st) {
  char *r;
  int status = 0;
  if (st) *st = 0;
  if (!pedidoPerfisAtual(p) || (!p->legado && !p->jwt[0])) return NULL;
  r = p->legado ? sessao_rpc(funcao, corpo, &status)
                : nuvem_rpc_com(funcao, corpo, p->jwt, &status);
  if (!p->legado && status == 401 && pedidoPerfisAtual(p) &&
      sessao_identidade_local_copiar && sessao_token_recusado) {
    char usuario[80], jwt[3000];
    sessao_token_recusado(p->jwt);
    if (sessao_identidade_local_copiar(usuario, sizeof usuario, jwt, sizeof jwt) &&
        !strcmp(usuario, p->usuario) && strcmp(jwt, p->jwt) && pedidoPerfisAtual(p)) {
      snprintf(p->jwt, sizeof p->jwt, "%s", jwt);
      free(r); r = nuvem_rpc_com(funcao, corpo, p->jwt, &status);
    }
    memset(jwt, 0, sizeof jwt);
  }
  if (!pedidoPerfisAtual(p)) { free(r); return NULL; }
  if (st) *st = status;
  return r;
}
static char *rpcPerfis(PedidoPerfis *p, const char *funcao, int *st) {
  return rpcPerfisCorpo(p, funcao, "{}", st);
}
static void lerDono(PedidoPerfis *pedido, char destino[64]) {
  char *r;
  int st = 0;
  if (destino[0]) return;
  r = rpcPerfis(pedido, "get_sync_owner", &st);
  if (r && st >= 200 && st < 300) {
    // get_sync_owner returns a JSON string, rather than an object.
    const char *a = strchr(r, '"');
    const char *b = a ? strchr(a + 1, '"') : NULL;
    if (a && b && b > a + 1 && (size_t)(b - a - 1) < 64) {
      memcpy(destino, a + 1, (size_t)(b - a - 1));
      destino[b - a - 1] = 0;
    }
  }
  free(r);
  if (!destino[0]) {
    // The fallback belongs to the request that failed, never the current login.
    snprintf(destino, 64, "%.63s", pedido->usuario);
    printf("[perfis] get_sync_owner nao respondeu; usando o sub do token\n");
  }
}

// --- CACHE EM DISCO DA LISTA -------------------------------------------------
//
// Uma linha por perfil, campos separados por TAB:
//
//   indice \t temPin \t primario \t usaAddons \t corHex \t nome \t avatar \t fundo
//
// Formato de linha e nao JSON de proposito: e o mesmo estilo de perfil.txt e
// progresso.txt, nao precisa do leitor de JSON no caminho do arranque, e um
// arquivo truncado pela metade custa UMA linha, nao o arquivo inteiro.
//
// O TAB e o separador porque nenhum dos campos pode conte-lo: a gravacao troca
// tab e quebra de linha por espaco antes de escrever. Sem isso um nome de
// perfil com um tab dentro deslocaria todos os campos seguintes.
static void limpo(char *dst, size_t tam, const char *src) {
  size_t i = 0;
  if (!tam) return;
  for (; src && src[i] && i + 1 < tam; i++)
    dst[i] = (src[i] == '\t' || src[i] == '\n' || src[i] == '\r') ? ' ' : src[i];
  dst[i] = 0;
}

static void gravarCache(void) {
  // 8 perfis x (2 URLs de 300 + nome + cor + quatro numeros) cabe com folga.
  char buf[8192];
  size_t p = 0;
  int i;
  if (n <= 0) return;
  for (i = 0; i < n && p < sizeof buf; i++) {
    char nome[64], av[300], fu[300], cor[10];
    limpo(nome, sizeof nome, lista[i].nome);
    limpo(av, sizeof av, lista[i].avatarUrl);
    limpo(fu, sizeof fu, lista[i].fundoUrl);
    limpo(cor, sizeof cor, lista[i].corHex);
    p += (size_t)snprintf(buf + p, sizeof buf - p, "%d\t%d\t%d\t%d\t%s\t%s\t%s\t%s\t%d\n",
                          lista[i].indice, lista[i].temPin, lista[i].primario,
                          lista[i].usaAddonsDoPrimario, cor, nome, av, fu,
                          lista[i].usaPluginsDoPrimario);
  }
  if (p >= sizeof buf) return;   // nao gravar um arquivo truncado
  dados_gravar(ARQ_LISTA, buf);
}

// Le um campo ate o proximo TAB ou fim de linha e avanca `*p`.
static void campo(const char **p, char *dst, size_t tam) {
  const char *s = *p;
  size_t i = 0;
  while (*s && *s != '\t' && *s != '\n') {
    if (i + 1 < tam) dst[i++] = *s;
    s++;
  }
  if (tam) dst[i] = 0;
  if (*s == '\t') s++;
  *p = s;
}

static void lerCache(void) {
  char *b = dados_ler(ARQ_LISTA);
  const char *p;
  int novos = 0;
  if (!b) return;
  memset(lista, 0, sizeof lista);
  for (p = b; *p && novos < CONTA_PERFIL_MAX; ) {
    char num[16];
    ContaPerfil *d = &lista[novos];
    campo(&p, num, sizeof num); d->indice = atoi(num);
    campo(&p, num, sizeof num); d->temPin = atoi(num);
    campo(&p, num, sizeof num); d->primario = atoi(num);
    campo(&p, num, sizeof num); d->usaAddonsDoPrimario = atoi(num);
    campo(&p, d->corHex, sizeof d->corHex);
    campo(&p, d->nome, sizeof d->nome);
    campo(&p, d->avatarUrl, sizeof d->avatarUrl);
    campo(&p, d->fundoUrl, sizeof d->fundoUrl);
    campo(&p, num, sizeof num); d->usaPluginsDoPrimario = atoi(num);
    while (*p == '\n' || *p == '\r') p++;
    // Linha sem indice e lixo (arquivo de outra versao, escrita interrompida):
    // pular uma linha e melhor que desistir do arquivo inteiro.
    if (d->indice > 0) novos++;
    else memset(d, 0, sizeof *d);
  }
  free(b);
  if (novos > 0) {
    n = novos;
    printf("[perfis] %d perfil(is) do cache: a tela de escolha ja pode abrir\n", n);
  }
}

// --- CATALOGO DE AVATARES OFICIAIS -------------------------------------------
//
// get_avatar_catalog devolve 42 linhas com `id` e `storage_path`
// ("avatar_lalo" -> "animals/bram-v1.png"), e a imagem publica mora em
// <url>/storage/v1/object/public/avatars/<storage_path>. MEDIDO: a RPC responde
// com a chave ANONIMA, sem token de usuario — o catalogo e o mesmo para todo
// mundo, entao nao ha o que autorizar.
//
// Buscado UMA VEZ por sessao e guardado inteiro: sao ~4 KB de JSON, e pedir por
// perfil faria a mesma chamada ate oito vezes no arranque.
#define AV_MAX 64
typedef struct { char id[64], caminho[128]; } AvatarCat;
static AvatarCat avCat[AV_MAX];
static int nAvCat, avCatTentado;

static void avatarCatalogoCarregar(void) {
  char *r;
  int st = 0;
  const char *p;
  if (avCatTentado) return;
  avCatTentado = 1;
  r = nuvem_rpc_com("get_avatar_catalog", "{}", NULL, &st);
  if (!r || st < 200 || st >= 300) {
    if (st) printf("[perfis] catalogo de avatares: HTTP %d\n", st);
    free(r);
    return;
  }
  for (p = js_raiz_array(r); p && nAvCat < AV_MAX; p = js_prox(js_fim(p))) {
    const char *f = js_fim(p);
    AvatarCat *a = &avCat[nAvCat];
    a->id[0] = a->caminho[0] = 0;
    js_texto(p, f, "id", a->id, sizeof a->id);
    js_texto(p, f, "storage_path", a->caminho, sizeof a->caminho);
    if (a->id[0] && a->caminho[0]) nAvCat++;
  }
  free(r);
  printf("[perfis] %d avatares oficiais no catalogo\n", nAvCat);
  fflush(stdout);
}

// Monta a URL publica do avatar `id`. Devolve 1 quando achou.
static int avatarOficial(const char *id, char *dst, size_t tam) {
  int i;
  if (!id || !id[0] || !dst || !tam) return 0;
  avatarCatalogoCarregar();
  for (i = 0; i < nAvCat; i++) {
    if (strcmp(avCat[i].id, id)) continue;
    snprintf(dst, tam, "%s/storage/v1/object/public/avatars/%s",
             nuvem_url(), avCat[i].caminho);
    return 1;
  }
  return 0;
}

static int pedidoTravar(const PedidoPerfis *p) {
  return p->usarIdentidade ? perfis_identidade_travar(p->identidade)
                           : perfis_sessao_travar(p->sessao);
}
static void mutacaoAvancar(void) {
  uint64_t g = atomic_fetch_add_explicit(&mutacaoGeracao, 1, memory_order_acq_rel) + 1;
  if (!g) atomic_fetch_add_explicit(&mutacaoGeracao, 1, memory_order_acq_rel);
  pthread_once(&sessaoUmaVez, sessaoTravaIniciar);
  pthread_mutex_lock(&pullOrdemTrava);
  pthread_cond_broadcast(&pullOrdemSinal);
  pthread_mutex_unlock(&pullOrdemTrava);
}

static void pullEntrarFila(PullOrdem *no) {
  no->mutacao = atomic_load_explicit(&mutacaoGeracao, memory_order_acquire);
  no->proximo = NULL;
  pthread_mutex_lock(&pullOrdemTrava);
  PullOrdem **fim = &pullFila;
  while (*fim) fim = &(*fim)->proximo;
  *fim = no;
  pthread_mutex_unlock(&pullOrdemTrava);
}

static int pullInvalidado(const PullOrdem *no) {
  return no->mutacao != atomic_load_explicit(&mutacaoGeracao, memory_order_acquire);
}

static void pullAguardarVez(const PullOrdem *no) {
  pthread_mutex_lock(&pullOrdemTrava);
  for (;;) {
    int esperar = 0;
    for (PullOrdem *antes = pullFila; antes && antes != no; antes = antes->proximo) {
      // Uma leitura que uma mutação local já invalidou nunca vai publicar;
      // esperar por ela só acrescentaria latência ao envio do usuário.
      if (!pullInvalidado(antes)) { esperar = 1; break; }
    }
    if (!esperar) break;
    pthread_cond_wait(&pullOrdemSinal, &pullOrdemTrava);
  }
  pthread_mutex_unlock(&pullOrdemTrava);
}

static void pullSairFila(PullOrdem *no) {
  pthread_mutex_lock(&pullOrdemTrava);
  PullOrdem **atual = &pullFila;
  while (*atual && *atual != no) atual = &(*atual)->proximo;
  if (*atual) *atual = no->proximo;
  pthread_cond_broadcast(&pullOrdemSinal);
  pthread_mutex_unlock(&pullOrdemTrava);
}

static int puxarPerfisInterno(PedidoPerfis *pedido, PullOrdem *ordemPull) {
  char *r;
  int st = 0;
  const char *p;
  ContaPerfil tmp[CONTA_PERFIL_MAX], inicial[CONTA_PERFIL_MAX];
  char novoDono[64];
  uint64_t mutacaoVista;
  int novos, publicarCache = 0, snapshotPins = 0, listaDaRede = 0;
  if (!pedidoTravar(pedido)) return 0;
  if (!pedidoPerfisAtual(pedido)) { perfis_sessao_destravar(); return 0; }
  mutacaoVista = ordemPull->mutacao;
  memcpy(tmp, lista, sizeof tmp);
  memcpy(inicial, lista, sizeof inicial);
  novos = n;
  snprintf(novoDono, sizeof novoDono, "%s", dono);
  { int esperado = ARRANQUE_AUTO_AGUARDA_INVALIDACAO;
    if (!atomic_compare_exchange_strong_explicit(&arranqueAutomaticoEstado, &esperado,
        ARRANQUE_AUTO_AGUARDA_CONFIRMACAO, memory_order_acq_rel, memory_order_acquire)) {
      esperado = ARRANQUE_AUTO_ESCOLHIDO;
      atomic_compare_exchange_strong_explicit(&arranqueAutomaticoEstado, &esperado,
        ARRANQUE_AUTO_AGUARDA_CONFIRMACAO, memory_order_acq_rel, memory_order_acquire);
    }
  }
  atomic_store_explicit(&pinEstadoConfirmado, 0, memory_order_release);
  perfis_sessao_destravar();

  lerDono(pedido, novoDono);
  r = rpcPerfis(pedido, "sync_pull_profiles", &st);
  if (!r || st < 200 || st >= 300) { free(r); goto publicar; }

  // Lista vazia NAO apaga o que ja esta em memoria: e a mesma regra que o app
  // web aplica em toda superficie. Resposta vazia pode ser perfil errado, 401
  // mal tratado ou servidor fora do ar, e nenhum desses e "o usuario apagou os
  // perfis".
  { int recebidos = 0;
    ContaPerfil recebida[CONTA_PERFIL_MAX];
    memset(recebida, 0, sizeof recebida);
    for (p = js_raiz_array(r); p && recebidos < CONTA_PERFIL_MAX; p = js_prox(js_fim(p))) {
      const char *f = js_fim(p);
      double idx = js_num(p, f, "profile_index", 0);
      if (idx <= 0) idx = js_num(p, f, "id", 0);
      if (idx <= 0) continue;
      recebida[recebidos].indice = (int)idx;
      // "ContaPerfil %d" ficou aqui quando a struct Perfil virou ContaPerfil
      // para nao colidir com o trakt.h legado. O tipo mudou de nome; o que o
      // usuario le, nao.
      if (!js_texto(p, f, "name", recebida[recebidos].nome, sizeof recebida[recebidos].nome))
        snprintf(recebida[recebidos].nome, sizeof recebida[recebidos].nome, "Perfil %d", (int)idx);
      js_texto(p, f, "avatar_url", recebida[recebidos].avatarUrl, sizeof recebida[recebidos].avatarUrl);
      // O AVATAR OFICIAL VEM POR ID, e nao por URL. `avatar_url` so e
      // preenchido para foto que a pessoa subiu; quem escolhe um dos avatares
      // do Nuvio guarda `avatar_id` ("avatar_lalo") e a imagem sai do catalogo.
      // Ver avatarOficial: e uma RPC, get_avatar_catalog, e nao a tabela
      // `avatars` — foi por procurar a tabela que uma medicao antiga concluiu
      // que nao havia como resolver o id, e os perfis ficaram todos com a
      // inicial num circulo colorido.
      if (!recebida[recebidos].avatarUrl[0]) {
        char aid[64] = "";
        if (js_texto(p, f, "avatar_id", aid, sizeof aid) && aid[0] &&
            !avatarOficial(aid, recebida[recebidos].avatarUrl, sizeof recebida[recebidos].avatarUrl))
          // O perfil PEDE um avatar que o catalogo nao tem. Sem esta linha o
          // circulo cai na inicial e nada diz por que — indistinguivel de um
          // perfil que nunca escolheu avatar nenhum.
          printf("[perfis] avatar \"%s\" nao esta no catalogo\n", aid);
      }
      js_texto(p, f, "profile_background_url", recebida[recebidos].fundoUrl,
               sizeof recebida[recebidos].fundoUrl);
      if (!js_texto(p, f, "avatar_color_hex", recebida[recebidos].corHex, sizeof recebida[recebidos].corHex))
        snprintf(recebida[recebidos].corHex, sizeof recebida[recebidos].corHex, "#1E88E5");
      { char b[16];
        // Sem o campo, o perfil 1 e o primario — e a mesma regra do web.
        recebida[recebidos].primario = js_bruto(p, f, "is_primary", b, sizeof b)
                              ? (strcmp(b, "true") == 0) : ((int)idx == 1); }
      { char b[16];
        // `uses_primary_addons`, NAO `uses_primary_plugins`. Sao DUAS colunas
        // diferentes no servidor e este campo decide de qual perfil vem a lista
        // de ADDONS; a de plugins nao existe aqui. Relato do Mane155 que pegou
        // isto: o perfil 2 dele mostrava "0 addons" no nativo e 3 no app web.
        // Com uses_primary_addons=true e uses_primary_plugins=false, o web
        // resolvia para o perfil 1 (e achava as 3) enquanto o nativo pedia pelo
        // perfil 2, que nao tem linha nenhuma na tabela `addons` — resposta
        // vazia, sem erro, e a tela de ajustes dizendo zero.
        // O nome antigo fica como reserva: linha gravada por uma versao que so
        // conhecia aquela coluna continua sendo lida.
        recebida[recebidos].usaAddonsDoPrimario =
          js_bruto(p, f, "uses_primary_addons", b, sizeof b)
          ? (strcmp(b, "true") == 0)
          : (js_bruto(p, f, "uses_primary_plugins", b, sizeof b)
             ? (strcmp(b, "true") == 0) : 0);
        recebida[recebidos].usaPluginsDoPrimario =
          js_bruto(p, f, "uses_primary_plugins", b, sizeof b)
          && strcmp(b, "true") == 0; }
      recebidos++;
    }
    if (recebidos > 0) { memcpy(tmp, recebida, sizeof tmp); novos = recebidos; listaDaRede = 1; }
  }
  free(r);

  // Travas: um perfil com PIN nao pode ser aberto so por estar na lista.
  // O Sofa so participa depois de confirmar a lista inteira de travas.
  for (int i = 0; i < novos; i++) tmp[i].travaConfirmada = 0;
  r = rpcPerfis(pedido, "sync_pull_profile_locks", &st);
  if (r && st >= 200 && st < 300) {
    int vistos[CONTA_PERFIL_MAX] = {0};
    const char *inicio = r, *fim, *apos, *primeiro;
    int completo = 1;
    while (*inicio && (unsigned char)*inicio <= ' ') inicio++;
    if (*inicio != '[') completo = 0;
    fim = completo ? js_fim(inicio) : NULL;
    completo = completo && fim > inicio && fim[-1] == ']';
    apos = fim;
    while (apos && *apos && (unsigned char)*apos <= ' ') apos++;
    if (!apos || *apos) completo = 0;
    if (*inicio == '[') {
      primeiro = inicio + 1;
      while (*primeiro && (unsigned char)*primeiro <= ' ') primeiro++;
      if (novos == 0 && *primeiro != ']') completo = 0;
    }
    for (p = js_raiz_array(r); p; p = js_prox(js_fim(p))) {
      const char *f = js_fim(p);
      int idx = js_int(p, f, "profile_id", 0);
      char b[16];
      int i, travado, pinValido;
      if (!idx) idx = js_int(p, f, "profile_index", 0);
      // MEDIDO: esta RPC devolve UMA LINHA POR PERFIL, com `pin_enabled` false
      // quando nao ha PIN — nao e uma lista so dos travados. Marcar todo perfil
      // que aparece aqui trancava TODOS eles, e como nenhum tem PIN nenhuma
      // digitacao seria aceita: ninguem entraria na propria conta.
      pinValido = js_bruto(p, f, "pin_enabled", b, sizeof b) &&
                  (!strcmp(b, "true") || !strcmp(b, "false"));
      if (!pinValido) { completo = 0; continue; }
      travado = strcmp(b, "true") == 0;
      for (i = 0; i < novos; i++)
        if (tmp[i].indice == idx) {
          if (vistos[i]) completo = 0;
          tmp[i].temPin = travado;
          vistos[i] = 1;
        }
    }
    for (int i = 0; i < novos; i++) if (!vistos[i]) completo = 0;
    if (completo)
      for (int i = 0; i < novos; i++) tmp[i].travaConfirmada = 1;
    snapshotPins = completo;
  }
  free(r);

  publicarCache = 1;
publicar:
  // Publicações seguem a ordem de início das leituras, ainda que as respostas
  // cheguem fora de ordem. Assim uma releitura do editor não é descartada por
  // um sync posterior nem sobrescreve uma lista mais nova que ele já publicou.
  pullAguardarVez(ordemPull);
  if (!pedidoTravar(pedido)) return 0;
  if (pedido->travaEdicao) pthread_mutex_lock(pedido->travaEdicao);
  if (!pedidoPerfisAtual(pedido) ||
      mutacaoVista != atomic_load_explicit(&mutacaoGeracao, memory_order_acquire)) {
    if (pedido->travaEdicao) pthread_mutex_unlock(pedido->travaEdicao);
    perfis_sessao_destravar();
    return 0;
  }
  if (!listaDaRede && (n != novos || memcmp(lista, inicial, sizeof lista) != 0)) {
    // Falha de rede ou lista vazia reutiliza `tmp` como cópia do estado local.
    // A confirmação de PINs pode alterar `tmp`; a obsolescência é medida contra
    // `inicial`. Se outra leitura publicou enquanto esta estava em voo, essa
    // cópia já é velha: republicá-la apagaria o perfil novo e gravaria cache velho.
    int quantidade = n;
    if (pedido->travaEdicao) pthread_mutex_unlock(pedido->travaEdicao);
    perfis_sessao_destravar();
    return quantidade;
  }
  if (dono[0] && strcmp(dono, novoDono)) {
    admin_pin_esquecer();
    ialegtrad_cache_esquecer();
  }
  int avataresOrfaos[CONTA_PERFIL_MAX];
  int nAvataresOrfaos = 0;
  for (int i = 0; i < n; i++) {
    int j = 0;
    while (j < novos && tmp[j].indice != lista[i].indice) j++;
    if (j == novos && nAvataresOrfaos < CONTA_PERFIL_MAX)
      avataresOrfaos[nAvataresOrfaos++] = lista[i].indice;
  }
  // Um índice pode pertencer a outra pessoa após uma exclusão. Uma edição
  // do nome, uma leitura do cache ou o primeiro carregamento não são criação.
  if (listaDaRede && n && (!dono[0] || !strcmp(dono, novoDono))) {
    for (int i = 0; i < nAvataresOrfaos; ++i) {
      ialegtrad_cache_esquecer_perfil(contaDaLimpeza(), avataresOrfaos[i]);
      esquecerPermissaoDaVaga(avataresOrfaos[i]);
    }
    for (int i = 0; i < novos; ++i) {
      int j = 0;
      while (j < n && lista[j].indice != tmp[i].indice) j++;
      if (j == n) esquecerPermissaoDaVaga(tmp[i].indice);
    }
  }
  memcpy(lista, tmp, sizeof lista); n = novos;
  snprintf(dono, sizeof dono, "%s", novoDono);
  atomic_store_explicit(&pinEstadoConfirmado, snapshotPins, memory_order_release);
  { int esperado = ARRANQUE_AUTO_AGUARDA_CONFIRMACAO;
    // Revalidação completa: a dispensa vira uma escolha automática desta
    // sessão, mas nunca a escolha manual representada por `escolhido`. Senão
    // um PIN local adicionado depois continuaria dispensável pelo Voltar sem
    // nenhuma verificação. Existência/proteção são medidas diretamente aqui;
    // uma escolha manual zera este estado antes deste ponto.
    const ContaPerfil *ativoConfirmado = perfis_item_ativo();
    int valido = snapshotPins && gravado && ativoConfirmado &&
                 !perfis_acesso_protegido(ativoConfirmado);
    atomic_compare_exchange_strong_explicit(&arranqueAutomaticoEstado, &esperado,
        valido ? ARRANQUE_AUTO_ESCOLHIDO : ARRANQUE_AUTO_NENHUM,
        memory_order_acq_rel, memory_order_acquire); }
  if (publicarCache) gravarCache();
  printf("[perfis] %d perfil(is), dono=%s, ativo=%d\n", n, dono, ativo);
  int quantidade = n;
  if (pedido->travaEdicao) pthread_mutex_unlock(pedido->travaEdicao);
  perfis_sessao_destravar();
#if defined(__GNUC__) || defined(__clang__)
  // O avatar local é cache por índice, não parte da identidade sincronizada.
  // Quando outra instalação confirma a exclusão, apagar o cache aqui impede
  // que uma vaga reutilizada herde imagem/receita do perfil removido.
  if (avatar_store_apagar_perfil)
    for (int i = 0; i < nAvataresOrfaos; i++)
      avatar_store_apagar_perfil(avataresOrfaos[i]);
#endif
  if (sensesofa_reavaliar) sensesofa_reavaliar();
  return quantidade;
}

static int puxarPerfis(PedidoPerfis *pedido) {
  PullOrdem ordemPull;
  pthread_once(&sessaoUmaVez, sessaoTravaIniciar);
  pullEntrarFila(&ordemPull);
  int quantidade = puxarPerfisInterno(pedido, &ordemPull);
  pullSairFila(&ordemPull);
  return quantidade;
}

int perfis_reler_edicao(uint64_t sessao, const char *usuario, const char *jwt,
                        const atomic_uint *geracao, unsigned esperada, pthread_mutex_t *trava) {
  PedidoPerfis pedido = { .sessao = sessao, .edicao = geracao,
                          .geracaoEdicao = esperada, .travaEdicao = trava };
  if (!usuario || !*usuario || !jwt || !*jwt ||
      strlen(usuario) >= sizeof pedido.usuario || strlen(jwt) >= sizeof pedido.jwt) return 0;
  snprintf(pedido.usuario, sizeof pedido.usuario, "%s", usuario);
  snprintf(pedido.jwt, sizeof pedido.jwt, "%s", jwt);
  int quantidade = puxarPerfis(&pedido);
  memset(pedido.jwt, 0, sizeof pedido.jwt);
  return quantidade;
}
int perfis_puxar_sessao(uint64_t sessao, const char *usuario, const char *jwt) {
  return perfis_reler_edicao(sessao, usuario, jwt, NULL, 0, NULL);
}
int perfis_puxar(void) {
  PedidoPerfis pedido = { .sessao = perfis_sessao_geracao() };
  if (sessao_identidade_local_copiar) {
    if (!sessao_identidade_local_copiar(pedido.usuario, sizeof pedido.usuario,
                                      pedido.jwt, sizeof pedido.jwt)) return 0;
  } else {
    // Fixtures that omit sessao.c provide their original synchronous RPC fake.
    pedido.legado = 1;
    snprintf(pedido.usuario, sizeof pedido.usuario, "%s", sessao_usuario());
  }
  int quantidade = puxarPerfis(&pedido);
  memset(pedido.jwt, 0, sizeof pedido.jwt);
  return quantidade;
}

#if defined(AJUSTES_TESTE) || defined(NV_J1_SHOT)
// Capturas de Ajustes: uma lista de perfis de mentira, sem conta nem rede.
void perfis_teste_definir(const char *const *nomes, const int *pin, int quantos, int ativo_) {
  int i;
  n = quantos > CONTA_PERFIL_MAX ? CONTA_PERFIL_MAX : quantos;
  memset(lista, 0, sizeof lista);
  for (i = 0; i < n; i++) {
    lista[i].indice = i + 1;
    snprintf(lista[i].nome, sizeof lista[i].nome, "%s", nomes[i]);
    lista[i].primario = i == 0;
    lista[i].temPin = pin ? pin[i] : 0;
    lista[i].travaConfirmada = 1;
    if(getenv("NUVIO_AJ_QUADROS"))snprintf(lista[i].corHex,sizeof lista[i].corHex,"#7B55FF");
  }
  ativo = ativo_;
  atomic_store_explicit(&pinEstadoConfirmado, 1, memory_order_release);
}
#endif
int           perfis_n(void)         { return n; }
const ContaPerfil *perfis_item(int i)     { return (i >= 0 && i < n) ? &lista[i] : NULL; }

const ContaPerfil *perfis_item_ativo(void) {
  int i;
  for (i = 0; i < n; i++) if (lista[i].indice == ativo) return &lista[i];
  return NULL;
}
const char   *perfis_dono(void)      { return dono; }
int           perfis_ativo(void)     { int p = atomic_load_explicit(&ativo, memory_order_acquire); return p > 0 ? p : 1; }
int           perfis_principal(void) {
  int i;
  for (i = 0; i < n; i++) if (lista[i].primario) return lista[i].indice;
  return 1;
}

// Addons NAO sao por perfil quando o perfil diz herdar os do primario.
//
// MEDIDO no app web (js/data/local/pluginStore.js:26):
//   return profile?.usesPrimaryPlugins && normalized !== "1" ? "1" : normalized;
// O nativo ignorava isso e pedia sempre profile_id=<indice>, entao um perfil
// com a marca voltava com ZERO addons — o relato "os perfis nao sincronizam os
// addons". O perfil 1 nunca e redirecionado: ele E a origem.
//
// O AJUSTE LOCAL "Usar os addons do perfil principal" (padrao LIGADO) soma com a
// marca da conta, nao a substitui. Sem o campo no servidor a marca ficava 0 e o
// perfil 2 abria sem addon nenhum; com o ajuste ligado ele le os do principal
// mesmo assim. Desligado, vale so o que a conta diz: `uses_primary_addons=true`
// continua sendo respeitado, porque foi a pessoa que marcou isso no app web, e
// um ajuste desta TV nao deve desfazer a escolha da conta.
int perfis_ativo_addons(void) {
  const ContaPerfil *p = perfis_item_ativo();
  int a = perfis_ativo();
  if (a == 1) return 1;
  return ((p && p->usaAddonsDoPrimario) || ajustes_addons_do_principal()) ? 1 : a;
}

void perfis_carregar_ativo(void) {
  atomic_store_explicit(&pinEstadoConfirmado, 0, memory_order_release);
  char *b = dados_ler(ARQ_ATIVO);
  if (b) {
    int v = atoi(b);
    // `gravado`, e NAO `escolhido`: ler o arquivo prova que alguem escolheu
    // ontem, nao que quem esta na frente da TV agora e a mesma pessoa.
    if (v > 0) { ativo = v; gravado = 1; }
    free(b);
  }
  // A escolha de fileiras acompanha o perfil desde o arranque, senao a home
  // do perfil 1 e montada com o arquivo do perfil 2 ate a primeira troca.
  fil_definir_perfil(ativo);
  cf_definir_perfil(ativo);
  ov_definir_perfil(ativo);
  // A FONTE LEMBRADA ACOMPANHA O PERFIL desde o arranque, pela mesma razao das
  // fileiras: sem isto o perfil 2 retomaria na fonte dublada que o perfil 1
  // escolheu, ate a primeira troca.
  fontepref_definir_perfil(ativo);
  legmem_definir_perfil(ativo);
  audiomem_definir_perfil(ativo);
  arteesc_definir_perfil(ativo);
  lerCache();
}

// plugins.h puxa streams.h (SDL); perfis.c compila sem SDL nos testes.
void plugins_perfil_mudou(void);

void perfis_definir_ativo(int indice) {
  char linha[32];
  if (indice <= 0) return;
  if (ativo != indice) trava_invalidar_autorizacoes();
  if (sessaoAntes) sessaoAntes();
  pthread_once(&sessaoUmaVez, sessaoTravaIniciar);
  pthread_mutex_lock(&sessaoTrava);
  identidadeAvancar();
  atomic_store_explicit(&ativo, indice, memory_order_release);
  pthread_mutex_unlock(&sessaoTrava);
  fil_definir_perfil(indice);
  cf_definir_perfil(indice);
  ov_definir_perfil(indice);
  fontepref_definir_perfil(indice);
  legmem_definir_perfil(indice);
  audiomem_definir_perfil(indice);
  arteesc_definir_perfil(indice);
  // O estado dos plugins e da conta+perfil: trocar avanca a geracao, corta os
  // scrapers em voo e relê o liga/desliga e os repositorios do perfil novo.
  plugins_perfil_mudou();
  // Personal servers are per profile: drop the previous profile's in-flight
  // requests and load this profile's connection (jellyfin.h).
  servidores_perfil_trocou();
  escolhido = 1;
  gravado = 1;
  atomic_store_explicit(&arranqueAutomaticoEstado, ARRANQUE_AUTO_NENHUM, memory_order_release);
  snprintf(linha, sizeof linha, "%d\n", indice);
  dados_gravar(ARQ_ATIVO, linha);
  printf("[perfis] perfil ativo: %d\n", indice);
  if (sensesofa_reavaliar) sensesofa_reavaliar();
}

void perfis_manter_ativo(void) {
  escolhido = 1;
  atomic_store_explicit(&arranqueAutomaticoEstado, ARRANQUE_AUTO_NENHUM, memory_order_release);
}
void perfis_arranque_automatico_manter(void) {
  if (perfis_arranque_automatico_pronto())
    atomic_store_explicit(&arranqueAutomaticoEstado, ARRANQUE_AUTO_AGUARDA_INVALIDACAO, memory_order_release);
}
void perfis_exigir_escolha(void) {
  escolhido = gravado = 0;
  atomic_store_explicit(&arranqueAutomaticoEstado, ARRANQUE_AUTO_NENHUM, memory_order_release);
  trava_invalidar_autorizacoes();
  dados_apagar(ARQ_ATIVO);
}

int perfis_sem_escolha(void) {
  if (perfil_regra_tempo(0)) return 0;
  if (n <= 0) return atomic_load_explicit(&pinEstadoConfirmado, memory_order_acquire);
  if (n == 1) return !perfis_acesso_protegido(&lista[0]) &&
      !(gravado && !perfis_item_ativo());
  return 0;
}

void perfis_sem_escolha_manter(void) {
  if (n == 1 && perfis_sem_escolha())
    atomic_store_explicit(&semEscolhaIdentidade, perfis_identidade_geracao() + 1, memory_order_release);
}

int perfis_arranque_automatico_pronto(void) {
  return !escolhido && lembrarUltimo && gravado && perfis_pode_dispensar();
}

int perfis_precisa_escolher(void) {
  // A dispensa automática atravessa a revalidação sem virar escolha explícita
  // antes da hora. Depois de confirmada ela continua sendo automática: segue
  // valendo nesta sessão mesmo se a preferência for desligada, mas uma lista
  // completa que remove ou protege o perfil volta a exigir escolha. Escolha
  // manual zera este estado e preserva o comportamento já existente.
  int arranque = atomic_load_explicit(&arranqueAutomaticoEstado, memory_order_acquire);
  if (!escolhido && arranque && arranque != ARRANQUE_AUTO_ESCOLHIDO)
    return 0;
  if (arranque == ARRANQUE_AUTO_ESCOLHIDO) {
    const ContaPerfil *p = perfis_item_ativo();
    if (!atomic_load_explicit(&pinEstadoConfirmado, memory_order_acquire)) return 0;
    return !p || perfis_acesso_protegido(p);
  }
  if (perfis_arranque_automatico_pronto()) return 0;
  if (escolhido || perfis_sem_escolha()) return 0;
  // Todo ciclo de sync (e toda renovacao do token) desconfirma os PINs ate a
  // resposta chegar. Sem isto a conta de um perfil so, sem PIN, via a escolha
  // passar por cima da home a cada ciclo. So atravessa essa janela: com a
  // resposta confirmada, a regra normal decide.
  if (!atomic_load_explicit(&pinEstadoConfirmado, memory_order_acquire)) {
    if (n == 1 && !lista[0].temPin && !admin_perfil_pin_definido(lista[0].indice) &&
        !perfil_regra_tempo(0) &&
        atomic_load_explicit(&semEscolhaIdentidade, memory_order_acquire) == perfis_identidade_geracao() + 1)
      return 0;
  } else {
    // Confirmado que ha escolha (PIN novo, outro perfil): a dispensa acabou.
    atomic_store_explicit(&semEscolhaIdentidade, 0, memory_order_release);
  }
  return 1;
}

int perfis_pode_dispensar(void) {
  const ContaPerfil *p;
  if (perfil_regra_tempo(0)) return 0;
  if (escolhido) return 1;
  if (!gravado) return 0;
  p = perfis_item_ativo();
  // Sem o perfil na lista nao da para saber se ele esta travado; recusar e a
  // resposta segura. Com ele, o Voltar so vale quando nao ha PIN — senao a
  // tecla de voltar seria a chave da fechadura.
  return p && !perfis_acesso_protegido(p);
}

int perfis_indice_sugerido(void) {
  int i;
  for (i = 0; i < n; i++) if (lista[i].indice == ativo) return i;
  return 0;
}

PerfilAcao perfis_acao(int i) {
  if (i < 0 || i >= n) return PERFIL_ACAO_NADA;
  if (lista[i].indice == perfis_ativo() && perfil_regra_tempo(0)) return PERFIL_ACAO_NADA;
  if (!perfis_acesso_protegido(&lista[i])) return PERFIL_ACAO_ENTRAR;
  return lista[i].temPin || admin_perfil_pin_definido(lista[i].indice)
    ? PERFIL_ACAO_PIN : PERFIL_ACAO_BLOQUEADA;
}

int perfis_pin_snapshot_confirmado(void) {
  return atomic_load_explicit(&pinEstadoConfirmado, memory_order_acquire);
}

int perfis_acesso_protegido(const ContaPerfil *p) {
  return !p || !perfis_pin_snapshot_confirmado() ||
         p->temPin || admin_perfil_pin_definido(p->indice);
}

int perfis_entrada_autorizada(int i, int pinConfirmado) {
  if (i < 0 || i >= n) return 0;
  return pinConfirmado || !perfis_acesso_protegido(&lista[i]);
}

int perfis_trava_confirmada(int indice) {
  int i, ok = 0;
  if (indice <= 0) return 0;
  pthread_once(&sessaoUmaVez, sessaoTravaIniciar);
  pthread_mutex_lock(&sessaoTrava);
  for (i = 0; i < n; i++) {
    if (lista[i].indice == indice) {
      ok = lista[i].travaConfirmada != 0;
      break;
    }
  }
  pthread_mutex_unlock(&sessaoTrava);
  return ok;
}

int perfis_sofa_elegivel(int indice) {
  int pos = -1, ok = 0, i;
  if (indice <= 0) return 0;
  pthread_once(&sessaoUmaVez, sessaoTravaIniciar);
  pthread_mutex_lock(&sessaoTrava);
  for (i = 0; i < n; i++) {
    if (lista[i].indice == indice) { pos = i; break; }
  }
  if (pos >= 0 && lista[pos].travaConfirmada &&
      perfis_acao(pos) == PERFIL_ACAO_ENTRAR) {
    ok = 1;
    if (perfil_infantil && perfil_infantil(indice)) ok = 0;
    if (ok && farolconsent_estado_perfil &&
        farolconsent_estado_perfil(indice) == 0)
      ok = 0;
  }
  pthread_mutex_unlock(&sessaoTrava);
  return ok;
}

static int verificarPinConta(int indice, const char *pin) {
  Jsw w;
  char *r;
  int st = 0, ok = 0;
  jsw_iniciar(&w);
  jsw_obj_ini(&w);
  jsw_ci(&w, "p_profile_id", indice);
  jsw_cs(&w, "p_pin", pin ? pin : "");
  jsw_obj_fim(&w);
  r = sessao_rpc("verify_profile_pin", jsw_texto_final(&w), &st);
  jsw_livre(&w);
  // TRES respostas e nao duas. "Nao consegui perguntar" nao e "voce errou": com
  // dois valores, uma TV sem rede acusava a pessoa de errar o PIN que ela
  // digitou certo — e a tela ate tinha o aviso de conexao, so que inalcancavel.
  if (!r || st < 200 || st >= 300) { free(r); return -1; }
  // A RPC devolve um booleano; aceitar so o HTTP 200 deixaria passar um PIN
  // errado, que responde 200 com `false`.
  ok = (strstr(r, "true") != NULL);
  free(r);
  return ok;
}

int perfis_verificar_pin(int indice, const char *pin) {
  if(!admin_perfil_pin_definido(indice))return verificarPinConta(indice,pin);
  if(admin_perfil_pin_conferir(indice,pin) || admin_pin_conferir(pin))return 1;
  int result=0;
  for(int i=0;i<n;i++)if(lista[i].indice==indice && lista[i].temPin)result=verificarPinConta(indice,pin);
  if(result==1)return 1;
  // Both the profile account PIN and the principal's account PIN can recover a local override.
  for(int i=0;i<n;i++)if(lista[i].indice==perfis_principal() && lista[i].indice!=indice && lista[i].temPin) {
    int principal=verificarPinConta(lista[i].indice,pin);
    return principal==1?1:principal<0 || result<0?-1:0;
  }
  return result;
}

// --- CRIAR, EDITAR E REMOVER (2.1) ------------------------------------------
//
// Ver perfis.h: o contrato e o do app oficial (sync_push_profiles com a
// lista inteira; sync_delete_profile_data pelo indice). A TCP e BLOQUEAR e
// voltar com TRES respostas (1/-1), pelo mesmo motivo do PIN: quem chama
// mostra "sem conexão", e nao um erro generico.
int perfis_indice_livre(void) {
  int idx, i;
  for (idx = 1; idx <= CONTA_PERFIL_MAX; idx++) {
    int achou = 0;
    for (i = 0; i < n; i++)
      if (lista[i].indice == idx) { achou = 1; break; }
    if (!achou) return idx;
  }
  return 0;
}

int perfis_push_atuais(PerfisPush *dst, int max) {
  int i;
  if (!dst || max <= 0) return 0;
  for (i = 0; i < n && i < max; i++) {
    memset(&dst[i], 0, sizeof dst[i]);
    dst[i].indice = lista[i].indice;
    snprintf(dst[i].nome, sizeof dst[i].nome, "%s", lista[i].nome);
    snprintf(dst[i].corHex, sizeof dst[i].corHex, "%s", lista[i].corHex);
    snprintf(dst[i].avatarUrl, sizeof dst[i].avatarUrl, "%s", lista[i].avatarUrl);
    dst[i].usaAddons = lista[i].usaAddonsDoPrimario;
    dst[i].usaPlugins = lista[i].usaPluginsDoPrimario;
  }
  return i;
}

int perfis_push_corpo(const PerfisPush *l, int nl, char *dst, size_t tam) {
  Jsw w;
  const char *corpo;
  int i, ok;
  if (!l || nl <= 0 || !dst || tam == 0) return 0;
  jsw_iniciar(&w);
  jsw_obj_ini(&w);
  jsw_ci(&w, "p_client_max_profiles", CONTA_PERFIL_MAX);
  jsw_chave(&w, "p_profiles");
  jsw_arr_ini(&w);
  for (i = 0; i < nl; i++) {
    jsw_obj_ini(&w);
    jsw_ci(&w, "profile_index", l[i].indice);
    jsw_cs(&w, "name", l[i].nome);
    jsw_cs(&w, "avatar_color_hex", l[i].corHex);
    jsw_cb(&w, "uses_primary_addons", l[i].usaAddons ? 1 : 0);
    jsw_cb(&w, "uses_primary_plugins", l[i].usaPlugins ? 1 : 0);
    jsw_chave(&w, "avatar_id");
    jsw_nulo(&w);
    jsw_cs(&w, "avatar_url", l[i].avatarUrl[0] ? l[i].avatarUrl : NULL);
    jsw_obj_fim(&w);
  }
  jsw_arr_fim(&w);
  jsw_obj_fim(&w);
  corpo = jsw_texto_final(&w);
  ok = corpo && strlen(corpo) < tam;
  if (ok) snprintf(dst, tam, "%s", corpo);
  jsw_livre(&w);
  return ok;
}

int perfis_push_lista(const PerfisPush *l, int nl) {
  // 8 perfis x (nome 64 + URL 300 + campos) cabe com folga.
  char corpo[8192];
  char *r;
  int st = 0, ok;
  if (!perfis_push_corpo(l, nl, corpo, sizeof corpo)) return -1;
  // Avançar antes do envio invalida consultas que já estavam em voo. Se o push
  // falhar, o custo é apenas descartar uma resposta potencialmente velha.
  mutacaoAvancar();
  r = sessao_rpc("sync_push_profiles", corpo, &st);
  ok = r && st >= 200 && st < 300;
  free(r);
  return ok ? 1 : -1;
}

int perfis_remover(int indice) {
  Jsw w;
  char *r;
  int st = 0, ok;
  if (indice <= 0) return -1;
  jsw_iniciar(&w);
  jsw_obj_ini(&w);
  jsw_ci(&w, "p_profile_id", indice);
  jsw_obj_fim(&w);
  mutacaoAvancar();
  r = sessao_rpc("sync_delete_profile_data", jsw_texto_final(&w), &st);
  jsw_livre(&w);
  ok = r && st >= 200 && st < 300;
  free(r);
  if (ok) esquecerPerfilRemovido(indice);
  if (ok && senseregras_apagar_perfil) senseregras_apagar_perfil(indice);
#if defined(__GNUC__) || defined(__clang__)
  if (ok && avatar_store_apagar_perfil) avatar_store_apagar_perfil(indice);
#endif
  return ok ? 1 : -1;
}

int perfis_editar_sessao(uint64_t identidade, const char *usuario, const char *jwt,
                         const PerfisPush *l, int n, int apagar, const atomic_uint *geracao,
                         unsigned esperada, pthread_mutex_t *trava) {
  PedidoPerfis pedido = { .identidade = identidade, .usarIdentidade = 1, .edicao = geracao,
                         .geracaoEdicao = esperada, .travaEdicao = trava };
  char corpo[8192];
  const char *rpc = apagar ? "sync_delete_profile_data" : "sync_push_profiles";
  if (apagar) snprintf(corpo, sizeof corpo, "{\"p_profile_id\":%d}", apagar);
  else if (!perfis_push_corpo(l, n, corpo, sizeof corpo)) return 0;
  snprintf(pedido.usuario, sizeof pedido.usuario, "%s", usuario);
  snprintf(pedido.jwt, sizeof pedido.jwt, "%s", jwt);
  int st;
  mutacaoAvancar();
  char *r = rpcPerfisCorpo(&pedido, rpc, corpo, &st);
  int ok = r && st >= 200 && st < 300;
  free(r);
  // Mesmo que a releitura falhe, o servidor já confirmou a exclusão.
  if (ok && apagar && pedidoTravar(&pedido)) {
    if (pedidoPerfisAtual(&pedido)) esquecerPerfilRemovido(apagar);
    perfis_sessao_destravar();
  }
  if (ok) puxarPerfis(&pedido);
  memset(pedido.jwt, 0, sizeof pedido.jwt);
  return ok;
}

void perfis_esquecer(void) {
  admin_pin_esquecer();
  trava_invalidar_autorizacoes();
  // Sair da conta tambem e mudanca de identidade: a acao com Desfazer da
  // identidade anterior morre aqui, junto com o resto da sessao de perfil.
  if (sessaoAntes) sessaoAntes();
  pthread_once(&sessaoUmaVez, sessaoTravaIniciar);
  pthread_mutex_lock(&sessaoTrava);
  identidadeAvancar();
  atomic_store_explicit(&pinEstadoConfirmado, 0, memory_order_release);
  memset(lista, 0, sizeof lista);
  n = 0;
  dono[0] = 0;
  ativo = 1;
  pthread_mutex_unlock(&sessaoTrava);
  escolhido = 0;
  gravado = 0;
  atomic_store_explicit(&arranqueAutomaticoEstado, ARRANQUE_AUTO_NENHUM, memory_order_release);
  dados_apagar(ARQ_ATIVO);
  // O cache da LISTA sai junto. Ele guarda os nomes das pessoas da conta
  // anterior e as URLs dos avatares delas — deixa-lo no aparelho faria a tela
  // de escolha da proxima conta abrir mostrando a familia da conta passada.
  dados_apagar(ARQ_LISTA);
  printf("[perfis] perfis esquecidos (saiu da conta)\n");
  if (senseregras_esquecer) senseregras_esquecer();
  if (sensebyok_esquecer_tudo) sensebyok_esquecer_tudo();
  if (sensesofa_reavaliar) sensesofa_reavaliar();
}
