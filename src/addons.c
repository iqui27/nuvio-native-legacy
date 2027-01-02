#include "addons.h"
#include "usbvideos.h"
#include "addonevent.h"
#include "farolanel.h"
#include "plugins.h"
#include "idbase.h"
#include "armids.h"
#include "idtt.h"
#include "idcanal.h"
#include "addonmodo.h"
#include "idioma.h"
#include "linguas.h"
#include "streams.h"
#include "livetv_regras.h"
#include "debrid.h"
#include "perfisessao.h"
#include "rede.h"
#include "js.h"
#include "marco.h"
#include "ondever.h"
#include "addonstats.h"
#if defined(__GNUC__) || defined(__clang__)
__attribute__((weak)) int addonstats_isolado_s(const char *chave) { (void)chave; return 0; }
__attribute__((weak)) int rede_saude_offline(void) { return 0; }
// A chave do TMDB mora em descoberta.c; sem ela (testes) nada e traduzido.
__attribute__((weak)) const char *idtt_chave(void) { return ""; }
#endif
#include "faroltexto.h"
#include "aionotice.h"
#include "fontecache.h"
#include "fontefalha.h"
#include "sessao.h"
#include "sync.h"
#include "perfis.h"
#include "fontesmortas.h"
#include "servidores.h"
#include "badges.h"
// So para a cache UNICA de manifesto (desc_manifesto_cache_obter/guardar): ver
// a nota grande em sondar(), mais abaixo.
#include "descoberta.h"
#include "legextras.h"
#include "watchstate.h"
#include "watchstate_envio.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <ctype.h>
#include <pthread.h>
#include <time.h>
#include <stdatomic.h>
#include <fcntl.h>
#include <unistd.h>

// 16, e nao 12. O sync le ate SY_ADD_MAX (16) addons da conta e entregava a
// lista inteira aqui; o laco de addons_definir_lista cortava no 12o EM SILENCIO
// — o log dizia "12 vindos da conta" como se fossem todos. Quem tem mais de
// doze addons via os ultimos sumirem sem nenhuma explicacao, que e exatamente o
// "some addons were missing (i dont know the reason)" do #42. Os dois tetos
// agora sao o mesmo numero, e o corte, se um dia voltar a acontecer, e dito.
// 32 e nao 16 (30/09): o app oficial passou a 32, e quem tem muitos addons
// perdia justamente os de legenda, que costumam ser os ultimos da lista.
// 128: contas com 100 add-ons ultrapassavam o teto anterior e perdiam o resto.
// O teto de lerAddons (sync.c) e o mesmo numero; o corte continua no log.
#define ADD_MAX ADDONS_MAX
#define ADD_PREF_MAX 8
#define ADD_PREF_TAM 24

// `fonte` marca quem realmente entrega stream. Descoberto pelo manifesto: o
// Xperience declara resources catalog/meta/subtitles e NENHUM stream, entao
// respondia {"streams":[]} para tudo. Consultar quem nao fornece e um
// round-trip jogado fora em CADA abertura de titulo.
// `ativo` existe porque a lista precisa MOSTRAR o que esta desligado. Antes, um
// addon desligado na conta era descartado na leitura, entao nao havia como
// ve-lo nem religa-lo pela TV — so pelo celular.
// `sondado` diz se as capacidades vieram do MANIFESTO ou sao a suposicao
// inicial. A diferenca importa na tela: "ainda nao sei" e diferente de "nao
// fornece".
static struct {
  char nome[64]; char base[NV_ADDON_URL_MAX];
  int fonte, catalogo, legenda;
  int meta;      // declara o resource "meta" (ficha e lista de episodios)
  int ativo, sondado;
  // sondado=1 e capPresumida=1: o manifesto foi lido mas sem "resources"
  // legivel na raiz (FrostView, 23/10) — fonte/catalogo/legenda continuam
  // sendo a suposicao inicial, e um /stream/ malformado ou sem o recurso
  // desse addon nunca e erro para o usuario.
  int capPresumida;
  // Com capPresumida: o manifesto declara POSITIVAMENTE so conteudo ao vivo
  // (types/catalogos so tv|channel|live|iptv, ou idPrefixes que nao casam
  // "tt"). So ele dispensa a consulta de filme/serie; presumido sem essa
  // declaracao continua tentando.
  int soVivo;
  char id[96];   // "id" do manifesto; as colecoes da conta apontam para ele
  int identidadeFalhou;   // tentativa terminou sem id; nao e ausencia confirmada
  // Catalogos de canal do manifesto (ver addons_catalogos_canal). `canalLido`
  // separa "nao declara nenhum" de "manifesto ainda nao lido".
  AddCatCanal canal[ADD_CANAL_MAX]; int nCanal, canalLido;
  char tipoCatalogo[16];  // Exact first non-VOD catalog type for stream fallback.
  // #182: consultas SEGUIDAS em que o addon ficou sem resposta nas duas
  // tentativas. Com 2 ou mais ele e dado como fora do ar e nao ganha a segunda
  // chance (senao um addon morto somaria o prazo dela a toda abertura).
  int mudoSeg;
  // O QUE O RESOURCE "meta" DECLARA (addons_aceita_id). `metaTipos` e "|series|movie|"
  // em minuscula, vazio = o manifesto nao disse; `metaPref` sao os idPrefixes
  // do resource (ou, na falta, os do manifesto), nMetaPref = 0 = nao disse.
  char metaTipos[64];
  char metaPref[ADD_PREF_MAX][ADD_PREF_TAM]; int nMetaPref;
  char streamTipos[64];
  char streamPref[ADD_PREF_MAX][ADD_PREF_TAM]; int nStreamPref;
  WsDecl ws;     // resource "watch_state" v2 (watchstate.h); zerado = nao participa
  AevDecl ae;    // resources "player"/"library" do protocolo Stremio
} addon[ADD_MAX];
static pthread_mutex_t addonTrava = PTHREAD_MUTEX_INITIALIZER;
static uint64_t statsEscopo;
static int nAddon;
static pthread_mutex_t listaTrava = PTHREAD_MUTEX_INITIALIZER;
void addons_lista_travar(void) { pthread_mutex_lock(&listaTrava); }
void addons_lista_destravar(void) { pthread_mutex_unlock(&listaTrava); }
// Ordem: addonTrava (snapshot por sessao) -> listaTrava (leitores de fora).
static _Atomic unsigned versaoLista;   // ver addons_versao
typedef struct {
  uint64_t statsSession;
  char nome[64], base[NV_ADDON_URL_MAX], estatistica[32], tipoCanal[16];
  int ativo, fonte, legenda, sondado, capPresumida, soVivo, mudoSeg, aio;
  int isolado;   // quarentena de 24 h (Farol #17): fora da busca de FONTES, nao da lista
  char streamTipos[64];
  char streamPref[ADD_PREF_MAX][ADD_PREF_TAM]; int nStreamPref;
} AddonPedido;
static uint64_t hashTexto(uint64_t h, const char *s) {
  for (; s && *s; s++) { h ^= (unsigned char)*s; h *= UINT64_C(1099511628211); }
  return h;
}
static void chaveEstatistica(const char *id, int plugin, char chave[32]) {
  uint64_t h = hashTexto(statsEscopo, id);
  snprintf(chave, 32, "%c-%016llx", plugin ? 'p' : 'a', (unsigned long long)h);
}
static void copiarPedido(int i, AddonPedido *p) {
  memset(p, 0, sizeof *p);
  snprintf(p->nome, sizeof p->nome, "%s", addon[i].nome);
  snprintf(p->base, sizeof p->base, "%s", addon[i].base);
  p->ativo = addon[i].ativo; p->fonte = addon[i].fonte;
  p->legenda = addon[i].legenda; p->sondado = addon[i].sondado;
  p->capPresumida = addon[i].capPresumida;
  p->soVivo = addon[i].soVivo;
  p->statsSession=nv_perfil_sessao_ler();
  p->mudoSeg = addon[i].mudoSeg;
  p->aio = !strncasecmp(addon[i].nome,"AIOStreams",10) ||
    !strncasecmp(addon[i].id,"aiostreams",10) ||
    !strncasecmp(addon[i].id,"com.aiostreams.",14) || !strcasecmp(addon[i].id,"org.aiostreams");
  memcpy(p->streamTipos, addon[i].streamTipos, sizeof p->streamTipos);
  chaveEstatistica(p->base, 0, p->estatistica);
  snprintf(p->tipoCanal, sizeof p->tipoCanal, "%s", addon[i].tipoCatalogo);
  p->nStreamPref = addon[i].nStreamPref;
  memcpy(p->streamPref, addon[i].streamPref, sizeof p->streamPref);
}
static AddonPedido *capturarPedidos(uint64_t sessao, int *n, unsigned *versao) {
  AddonPedido *p = NULL;
  *n = 0;
  if (!nv_perfil_fonte_travar(sessao)) return NULL;
  pthread_mutex_lock(&addonTrava);
  if (versao) *versao = versaoLista;
  if (nAddon > 0) {
    p = calloc((size_t)nAddon, sizeof *p);
    if (p) {
      *n = nAddon;
      for (int i = 0; i < *n; i++) copiarPedido(i, &p[i]);
    }
  }
  pthread_mutex_unlock(&addonTrava);
  nv_perfil_sessao_destravar();
  return p;
}
static void chaveDoAddon(int i, char chave[32]) {
  pthread_mutex_lock(&addonTrava);
  chaveEstatistica(i >= 0 && i < nAddon ? addon[i].base : "", 0, chave);
  pthread_mutex_unlock(&addonTrava);
}
int addons_aio_history(int index,const char *type,struct AddonAioRequest *out,int max) {
  char key[32]; chaveDoAddon(index,key);
  return addonstats_aio_history(key,type,out,max);
}
typedef struct { char addon[32], plugin[32]; } ChavesEstatistica;
static pthread_key_t chavesStats;
static pthread_once_t chavesStatsUmaVez = PTHREAD_ONCE_INIT;
static int chavesStatsProntas;
static void iniciarChavesStats(void) {
  chavesStatsProntas = pthread_key_create(&chavesStats, free) == 0;
}
static ChavesEstatistica *chavesEstatistica(void) {
  pthread_once(&chavesStatsUmaVez, iniciarChavesStats);
  if (!chavesStatsProntas) return NULL;
  ChavesEstatistica *c = pthread_getspecific(chavesStats);
  if (!c) {
    c = calloc(1, sizeof *c);
    if (c && pthread_setspecific(chavesStats, c)) { free(c); c = NULL; }
  }
  return c;
}
static const char *chaveEstatisticaAddon(int i) {
  ChavesEstatistica *c = chavesEstatistica();
  if (!c) return "";
  chaveDoAddon(i, c->addon); return c->addon;
}
static const char *chaveEstatisticaPlugin(const char *nome) {
  ChavesEstatistica *c = chavesEstatistica();
  if (!c) return "";
  chaveEstatistica(nome, 1, c->plugin); return c->plugin;
}
static _Atomic AddEstado estado = ADD_PARADO;
static pthread_t fio;
static char alvoId[64], alvoTipo[16];
// The current target is a personal-server item (jfid.h: Jellyfin/Emby/Plex): sources come from the
// server's PlaybackInfo, never from addons (an opaque server id must not
// reach third-party addons).
static int jfAlvo;
// BASE DO ADDON QUE PUBLICOU O ALVO, quando se sabe (canal vindo do guia).
// Com ela, a consulta vai SO a esse addon. Vazia = todos, como sempre foi.
//
// POR QUE: um canal do "Meu Futebol" perguntava fonte ao FrostView, ao
// Debridio, ao AIOStreams — e o FrostView, fora do ar com 408 o dia inteiro,
// segurava a resposta ate o timeout dele. MEDIDO na C9 em 18/09, dono no
// controle: FrostView ligado, dezenas de segundos e cartao de erro; desligado,
// 1,6 s da tecla ate a fonte. O canal nunca foi dele. Nao ha motivo para
// perguntar a quem nao publicou o canal — o id do canal e do addon que o
// declarou, e outro addon nao o conhece (o Meu Futebol responde 404 a id
// alheio, ja se mediu hoje).
static char alvoBase[NV_ADDON_URL_MAX];
// A COPIA QUE O FIO LE. app.c chama addons_definir_origem(NULL) logo depois de
// addons_buscar, e o fio so acorda depois disso: lendo alvoBase direto ele
// achava a origem vazia e perguntava a TODOS os addons — MEDIDO na C9 em
// 18/09 (Debridio e AIOStreams consultados por canal do Meu Futebol com a
// origem definida). A busca copia no disparo; o que o app zere depois nao
// importa mais.
static char fioBase[NV_ADDON_URL_MAX];
static int fioVivo;
static _Atomic int fioTerminou;
static _Atomic int fioAbortar;
static int cancelarBusca(void *u);
static Stream *resultado;
static int nResultado;
static Uint32 resultadoQuando;
static int resultadoCacheavel;
static FontecacheEscopo fioEscopo;
static char pendId[64], pendTipo[16];
// A ORIGEM DO PEDIDO QUE FICOU NA FILA. Zapear com uma busca de canal ainda no
// ar enfileira o canal novo (pendId), mas app.c zera a origem logo depois de
// addons_buscar: ao tirar o pedido da fila alvoBase estava vazio e a consulta
// ia a TODOS os add-ons de fontes. MEDIDO no relato #283 (2.0.2, LG): o canal
// do Fenix TV, que sozinho levava 0,3-0,5 s, passou a esperar ProwJack (16,4 s),
// UnioFlix (9,1 s) e tres timeouts de 12 s. A origem acompanha o pedido.
static char pendBase[NV_ADDON_URL_MAX];
static int pendRenovar;
// O alvo corrente esta sendo buscado pelo PREFETCH do guia (fontecache.c), e
// nao por `fio`: addons_buscar o encontrou a caminho e resolveu esperar em vez
// de repetir. addons_estado e quem colhe. Ver addons_buscar.
static int adotado;
static void dispararBusca(void);
static void progDrenar(void);

// A FOLHA ENCHE A CADA ADDON QUE RESPONDE (#221). Medido no D1 (1.7.0,
// tizen-tpk, 1186 consultas): a primeira fonte chega em 0,85 s (p90), a lista
// so era publicada no fim — p90 de 12,2 s, maximo de 34,7 s —, porque
// consultar() esperava o ultimo addon, e o que nao respondia em 12 s ainda
// ganhava a segunda chance de 20 s ANTES da publicacao. Na TV do relato
// (UE55RU7170, Tizen 5.0): Torrentio com 29 fontes em 0,2 s e a lista na tela
// aos 32,9 s, segurada por um StreamViX mudo nas duas rodadas.
//
// Agora a busca real (so VOD; canal continua de uma vez, a lista dele e de um
// addon so) deixa cada resposta nesta fila, no fio de rede, e addons_estado /
// addons_drenar publicam no fio da UI com stream_lista_acrescentar. A lista
// final continua sendo montada por consultar() NA ORDEM DOS ADDONS para o
// cache; a da tela e a mesma ordem (streams.c ordena a exibicao por addon).
//
// `progEstado` diz quem falta, para a folha: 1 = esperando, 2 = respondeu,
// 3 = desistiu (sem resposta e sem segunda chance pela frente).
// 4 = consulta encerrada sem poder confirmar as fontes (HTTP, pausa ou aviso).
//
// OS PLUGINS (F09) SAO MAIS ORIGENS NA MESMA FILA. Cada scraper da origem
// extra (plugins.c) tem a sua vaga em `progEstadoEx`, com o nome dele, e as
// fontes dele entram na folha com ordem ADD_MAX + k: depois de todos os
// addons, na ordem do manifesto.
#define ADD_EXTRA_MAX 160   // = PLUG_SCRAPERS_MAX (plugins.h)
typedef struct { int idx; Stream *a; int n; } Chegada;
static pthread_mutex_t progTrava = PTHREAD_MUTEX_INITIALIZER;
enum { PROG_INCONCLUSIVO = 4 };
static unsigned char progEstado[ADD_MAX];
static unsigned char progEstadoEx[ADD_EXTRA_MAX];
static char progNomeEx[ADD_EXTRA_MAX][48];
// A chave da aba do plugin nasce do ID do scraper ("plugin:<id>"), o mesmo que
// fonteExtraChave tira do bingeGroup das fontes — chavear pelo nome de exibicao
// abria uma aba duplicada para cada plugin que entregasse fontes.
static char progChaveEx[ADD_EXTRA_MAX][FONTEFALHA_CHAVE];
// Sobe a cada progMarcar/progMarcarEx: a folha observa e reavalie as abas
// mesmo quando a parte terminou sem fontes (0 ou falha nao geram Chegada).
static _Atomic unsigned progRev;
static Chegada progFila[ADD_MAX * 2 + ADD_EXTRA_MAX];
static int progN;
static int progLigado, progPublicou, progExtraPublicou;
// O QUE JA FOI PUBLICADO NESTA BUSCA, na ordem de chegada (bloqueador 2.0.3,
// TCL do dono). Se a lista da tela for apagada com a busca no ar e o MESMO alvo
// for pedido de novo, a busca em curso nao repete a rede (buscarPedido volta
// cedo) — e sem isto as fontes de add-on ja publicadas sumiam enquanto as de
// plugin que chegassem depois entravam: "28 fontes ... descartadas", depois
// "+2 de MegaEmbed (lista com 2)" e o automatico escolhendo com 2. So o fio da
// UI mexe aqui (progDrenar, buscarPedido, progLimpar). Custo: uma copia das
// fontes enquanto a busca dura; progLimpar solta no fim.
static Chegada progPub[ADD_MAX * 2 + ADD_EXTRA_MAX];
static int progPubN;
static Uint32 progInicio;

// O nome do manifesto e so para exibicao: duas instalacoes do AIOStreams
// podem ter o mesmo nome e bases/configuracoes diferentes. O carimbo nasce
// antes de qualquer copia para publicacao parcial ou cache, sem guardar URL.
static void fonteAddonCarimbar(Stream *l, int n, int i, const char *base) {
  char chave[FONTEFALHA_CHAVE];
  if (!l || n <= 0 || i < 0 || i >= ADD_MAX || !base || !*base) return;
  fontefalha_addon_chave(base, chave, sizeof chave);
  for (int k = 0; k < n; k++) {
    snprintf(l[k].addonChave, sizeof l[k].addonChave, "%s", chave);
    l[k].addonOrdem = i;
  }
}
// A origem extra nao entrega a URL do repositorio no callback. Para plugins,
// o ID estavel do scraper vem no bingeGroup; qualidade nao faz parte do ID.
// IDs iguais em repositorios diferentes compartilham este fallback. Outros
// extras sem ID (Plex) ficam sem chave; nunca adivinhar pelo nome da tela.
static void fonteExtraChave(const Stream *s, char *chave, unsigned n) {
  const char *id, *fim;
  char base[80];
  if (!chave || !n) return;
  chave[0] = 0;
  if (!s || strncmp(s->bingeGroup, "nuvio-plugin|", 13)) return;
  id = s->bingeGroup + 13; fim = strchr(id, '|');
  if (!fim || fim == id || fim - id > 64) return;
  snprintf(base, sizeof base, "plugin:%.*s", (int)(fim - id), id);
  fontefalha_addon_chave(base, chave, n);
}
static void fonteExtraCarimbar(Stream *l, int n, int k) {
  for (int i = 0; l && i < n; i++) {
    if (!l[i].addonChave[0]) fonteExtraChave(&l[i], l[i].addonChave, sizeof l[i].addonChave);
    l[i].addonOrdem = ADD_MAX + k;
  }
}

static void progMarcar(int i, const Stream *a, int n, int estadoNovo) {
  Stream *copia = NULL;
  if (i < 0 || i >= ADD_MAX) return;
  stream_preparar_dica_p2p(a, n);
  if (a && n > 0) {
    copia = malloc(sizeof(Stream) * (size_t)n);
    if (copia) memcpy(copia, a, sizeof(Stream) * (size_t)n);
  }
  pthread_mutex_lock(&progTrava);
  progEstado[i] = (unsigned char)estadoNovo;
  if (copia && progN < (int)(sizeof progFila / sizeof *progFila)) {
    progFila[progN].idx = i; progFila[progN].a = copia; progFila[progN].n = n;
    progN++; copia = NULL;
  }
  // Quem vir a nova revisão deve encontrar o novo estado sob a trava.
  atomic_fetch_add(&progRev, 1);
  pthread_mutex_unlock(&progTrava);
  free(copia);
}

// A parte `k` da origem extra (um scraper). Mesmo contrato de progMarcar,
// com a ordem de exibicao ADD_MAX + k. `id` identifica o scraper na chave da
// aba ("plugin:<id>", a mesma das fontes); fallback: a das proprias fontes.
static void progMarcarEx(int k, const char *nome, const char *id, const Stream *a, int n, int estadoNovo) {
  Stream *copia = NULL;
  char chave[FONTEFALHA_CHAVE];
  if (k < 0 || k >= ADD_EXTRA_MAX) return;
  stream_preparar_dica_p2p(a, n);
  if (a && n > 0) {
    copia = malloc(sizeof(Stream) * (size_t)n);
    if (copia) {
      memcpy(copia, a, sizeof(Stream) * (size_t)n);
      fonteExtraCarimbar(copia, n, k);
    }
  }
  chave[0] = 0;
  if (id && *id) {
    char base[80];
    snprintf(base, sizeof base, "plugin:%s", id);
    fontefalha_addon_chave(base, chave, sizeof chave);
  } else if (a && n > 0)
    fonteExtraChave(a, chave, sizeof chave);
  pthread_mutex_lock(&progTrava);
  progEstadoEx[k] = (unsigned char)estadoNovo;
  if (nome) snprintf(progNomeEx[k], sizeof progNomeEx[k], "%s", nome);
  if (chave[0]) snprintf(progChaveEx[k], sizeof progChaveEx[k], "%s", chave);
  if (copia && progN < (int)(sizeof progFila / sizeof *progFila)) {
    progFila[progN].idx = ADD_MAX + k; progFila[progN].a = copia; progFila[progN].n = n;
    progN++; copia = NULL;
  }
  atomic_fetch_add(&progRev, 1);
  pthread_mutex_unlock(&progTrava);
  free(copia);
}

// The personal servers' sources: order -1, before addon 0 (streams.c).
static void progMarcarSrv(const Stream *a, int n) {
  Stream *copia;
  if (!a || n <= 0) return;
  copia = malloc(sizeof(Stream) * (size_t)n);
  if (!copia) return;
  memcpy(copia, a, sizeof(Stream) * (size_t)n);
  pthread_mutex_lock(&progTrava);
  if (progN < (int)(sizeof progFila / sizeof *progFila)) {
    progFila[progN].idx = -1; progFila[progN].a = copia; progFila[progN].n = n;
    progN++; copia = NULL;
    atomic_fetch_add(&progRev, 1);
  }
  pthread_mutex_unlock(&progTrava);
  free(copia);
}

static void progMarcarSessao(uint64_t sessao, int i, const Stream *a, int n, int estadoNovo) {
  if (!nv_perfil_fonte_travar(sessao)) return;
  progMarcar(i, a, n, estadoNovo);
  nv_perfil_sessao_destravar();
}

static void progLimpar(void) {
  int q;
  pthread_mutex_lock(&progTrava);
  for (q = 0; q < progN; q++) free(progFila[q].a);
  progN = 0;
  memset(progEstado, 0, sizeof progEstado);
  memset(progEstadoEx, 0, sizeof progEstadoEx);
  memset(progChaveEx, 0, sizeof progChaveEx);
  pthread_mutex_unlock(&progTrava);
  for (q = 0; q < progPubN; q++) free(progPub[q].a);
  progPubN = 0;
}

void addons_capturar_escopo(FontecacheEscopo *e) {
  memset(e, 0, sizeof *e);
  e->sessao = nv_perfil_sessao_ler();
  if (!nv_perfil_fonte_travar(e->sessao)) return;
  snprintf(e->conta, sizeof e->conta, "%s", sessao_usuario());
  e->perfil = perfis_ativo();
  e->sessao = nv_perfil_sessao_ler();
  e->addons = versaoLista;
  e->geracao = fontecache_vod_geracao();
  nv_perfil_sessao_destravar();
}

static int mesmaIdentidadeBusca(const FontecacheEscopo *a, const FontecacheEscopo *b) {
  return nv_perfil_fonte_atual(a->sessao) && nv_perfil_fonte_mesma(a->sessao, b->sessao) &&
         a->perfil == b->perfil && a->addons == b->addons && !strcmp(a->conta, b->conta);
}

static int escopoAindaAtual(const FontecacheEscopo *e) {
  FontecacheEscopo atual;
  addons_capturar_escopo(&atual);
  return mesmaIdentidadeBusca(e, &atual) && atual.geracao == e->geracao;
}

static int alvoVod(void) {
  return !strcmp(alvoTipo, "movie") || !strcmp(alvoTipo, "series");
}

// Escritor entra com listaTrava; a poda toma envio -> lista, nunca o inverso.
static void listaMudou(void) {
  versaoLista++;
  addons_lista_destravar();
  fontecache_vod_limpar();
  // A PODA DO DIARIO NAO VEM AQUI. "A lista mudou" tambem e dito pelo
  // addons_carregar do PACOTE (art/addons.txt, a lista de exemplo), que no
  // arranque roda logo DEPOIS de a conta ter restaurado a lista dela:
  // podar contra a lista de exemplo apagava o diario pendente dos addons da
  // conta em TODO boot. A poda mora em quem remove por vontade do usuario
  // (addons_definir_lista, addons_esquecer, addons_alternar); o que a lista
  // de agora nao conhece fica segurado no envio ate a lista da conta voltar.
}

// A BASE de um addon a partir da URL guardada (arquivo local ou conta). A URL
// aponta para o manifesto; a base e ela sem o sufixo, e e dela que saem
// <base>/catalog/..., <base>/stream/... e <base>/manifest.json.
//
// A REGRA E UMA SO, E MORA AQUI. Havia tres copias dela (arquivo local, conta
// e a comparacao "a lista mudou?") e as tres tinham o mesmo furo: so
// reconheciam "/manifest.json" no FIM EXATO da string. O Bingecat entrega a
// URL como .../manifest.json?ver=N — com query string — e o sufixo nao casava.
// A "base" ficava sendo a URL inteira, e TODO pedido virava
// .../manifest.json?ver=N/catalog/movie/<id>.json. O servidor dele responde a
// isso com o proprio manifesto (HTTP 200, corpo com "catalogs" e sem "metas"),
// entao lerCatalogo via "respondeu, zero itens" e o log dizia "catalogo vazio"
// para os 21 catalogos, inclusive "Because you watched Silo" — um catalogo que,
// pedido pela base certa, devolve 12 titulos. E a issue #24 inteira: nao era
// falta de parametro, era a URL.
//
// A QUERY AGORA FICA (paridade com o Nuvio oficial, ver nv_addon_base em
// addonurl.h): o Bingecat continua certo porque todo pedido e montado com
// nv_addon_url, que poe o caminho ANTES da query
// (".../catalog/movie/<id>.json?ver=N", o que o Nuvio web e o Stremio pedem).
// Medido na TV do dono que, para o Bingecat, o catalogo responde igual com ou
// sem a query; um addon que guarde a configuracao nela precisa dela.
static void baseNormalizada(const char *url, char *dst, size_t tam) {
  nv_addon_base(url, dst, tam);
}

// O MESMO ADDON JA ESTA entre addon[0..ate)? (B4) A conta, a copia salva e o
// addons.txt podiam trazer o addon repetido em variantes de URL, e cada copia
// virava uma linha da lista, um manifesto, uma consulta. Fica a primeira.
static int jaNaLista(const char *url, int ate) {
  char c[NV_ADDON_URL_MAX], ci[NV_ADDON_URL_MAX];
  int i;
  nv_addon_chave(url, c, sizeof c);
  for (i = 0; i < ate; i++) {
    nv_addon_chave(addon[i].base, ci, sizeof ci);
    if (!strcmp(c, ci)) return 1;
  }
  return 0;
}

// O pedido ao addon `i` coube no buffer? Ver nv_addon_pedido_coube (addonurl.h).
// --- leitura do arquivo de configuracao -------------------------------------

// Perfil cuja conta mandou a lista atual; 0 = pacote ou nada. Ver addons.h.
// Lida pela descoberta (outro fio) e escrita pelo sync: atomica.
static int perfilLista;
void addons_marcar_da_conta(int perfil) {
  __atomic_store_n(&perfilLista, perfil > 0 ? perfil : 0, __ATOMIC_SEQ_CST);
}
int  addons_perfil_da_lista(void) { return __atomic_load_n(&perfilLista, __ATOMIC_SEQ_CST); }

static int carregarSemTrava(const char *dirArte) {
  // A linha e nome<TAB>url<TAB>colunas: a URL inteira mais folga para o resto.
  char caminho[600], linha[NV_ADDON_URL_MAX + 256];
  FILE *f;
  addons_marcar_da_conta(0);
  snprintf(caminho, sizeof caminho, "%s/addons.txt", dirArte ? dirArte : ".");
  f = fopen(caminho, "r");
  if (!f) { printf("[addons] sem %s\n", caminho); return 0; }
  addons_lista_travar();
  nAddon = 0;
  while (nAddon < ADD_MAX && fgets(linha, sizeof linha, f)) {
    char *tab = strchr(linha, '\t');
    char *fim;
    // LINHA MAIOR QUE O BUFFER: o fgets devolveria o resto dela como se fosse
    // outra linha. Come o resto e pula o addon, dizendo — metade de uma URL e
    // outra URL (addonurl.h).
    if (!strchr(linha, '\n') && !feof(f)) {
      int c, extra = 0;
      while ((c = fgetc(f)) != EOF && c != '\n') extra++;
      if (tab) *tab = 0;
      nv_addon_url_cabe(tab ? linha : "addons.txt", sizeof linha - 1 + (size_t)extra);
      continue;
    }
    // TAB e nao "|" como separador: nome de addon contem "|" de verdade
    // ("AIOStreams | ElfHosted") e partir no primeiro pipe corrompia a URL.
    if (!tab) continue;
    *tab = 0;
    fim = tab + 1 + strlen(tab + 1);
    while (fim > tab + 1 && (fim[-1] == '\n' || fim[-1] == '\r' || fim[-1] == ' ')) *--fim = 0;
    if (linha[0] == '#' || !tab[1]) continue;
    { const char *fimUrl = strchr(tab + 1, '\t');
      size_t lenUrl = fimUrl ? (size_t)(fimUrl - (tab + 1)) : strlen(tab + 1);
      if (!nv_addon_url_cabe(linha, lenUrl)) continue; }
    memset(&addon[nAddon], 0, sizeof addon[nAddon]);
    // Sem coluna de capacidade vale 1 como na conta (ver addons_definir_lista):
    // legenda=0 escondia addon de legenda ate a sonda, e uma sonda que falha
    // o deixava fora das legendas para sempre (#552).
    addon[nAddon].fonte = 1;
    addon[nAddon].catalogo = 1;
    addon[nAddon].legenda = 1;
    { char *tab2 = strchr(tab + 1, '\t');
      if (tab2) {
        char *tab3;
        *tab2 = 0;
        tab3 = strchr(tab2 + 1, '\t');
        if (tab3) {
          char *tab4 = strchr(tab3 + 1, '\t');
          *tab3 = 0;
          if (tab4) { *tab4 = 0; addon[nAddon].legenda = atoi(tab4 + 1); }
          addon[nAddon].catalogo = atoi(tab3 + 1);
        }
        addon[nAddon].fonte = atoi(tab2 + 1);
      } }
    // LIGADO. O arquivo nao tem coluna de ligado/desligado — quem o escreve
    // esta dizendo "use estes". Faltava esta linha, e a entrada nascia com
    // ativo=0 (o vetor e estatico, nasce zerado): addons_consultar exige
    // `ativo && fonte`, entao NENHUM addon do arquivo era consultado por
    // fonte, por legenda (laco de buscarLegendas) nem por catalogo
    // (addons_tem_catalogo) — apareciam na lista e nao serviam para nada. So
    // nao deu relato porque a lista da conta chega logo depois e substitui a
    // do arquivo em quase todo aparelho; quem nao tem conta ficava sem nada.
    addon[nAddon].ativo = 1;
    snprintf(addon[nAddon].nome, sizeof addon[nAddon].nome, "%s", linha);
    baseNormalizada(tab + 1, addon[nAddon].base, sizeof addon[nAddon].base);
    if (jaNaLista(addon[nAddon].base, nAddon)) continue;
    nAddon++;
  }
  fclose(f);
  listaMudou();
  { int f = 0, k;
    for (k = 0; k < nAddon; k++) f += addon[k].fonte;
    printf("[addons] %d configurados, %d fornecem stream\n", nAddon, f); }
  return nAddon;
}

// A lista que chegou e IGUAL a que ja esta valendo?
//
// Sem esta pergunta, `remontar` era ligado a cada ciclo de sync so porque a
// resposta chegou — e a resposta chega a cada cinco minutos, identica. O
// resultado era um ciclo de descoberta completo (Trakt, todos os manifestos,
// todos os catalogos) a cada cinco minutos, para sempre, e a home reassentando
// junto. Tambem e ele que republica o catalogo por baixo de quem esta parado
// numa pagina de titulo.
static int listaIgual(const AddonRemoto *nova, int n) {
  int i, k = 0;
  for (i = 0; i < n && k < ADD_MAX; i++) {
    char base[NV_ADDON_URL_MAX];
    if (!nova[i].url[0]) continue;
    baseNormalizada(nova[i].url, base, sizeof base);
    if (jaNaLista(base, k)) continue;   // a duplicata que addons_definir_lista pula
    if (k >= nAddon) return 0;
    if (strcmp(addon[k].base, base)) return 0;
    if (addon[k].ativo != (nova[i].ativo ? 1 : 0)) return 0;
    k++;
  }
  return k == nAddon;
}

static int definirListaSemTrava(const AddonRemoto *nova, int n) {
  int i, aceitos = 0, dup = 0;
  if (!nova || n <= 0) {
    // Vazio nao substitui. Ver o comentario no cabecalho: uma resposta vazia
    // nao se distingue de uma delecao, e a diferenca entre as duas e a pessoa
    // ficar ou nao sem nenhuma fonte.
    printf("[addons] lista da conta veio vazia; mantendo a local (%d)\n", nAddon);
    return 0;
  }
  // NADA MUDOU: nao substitui e diz que nao mudou. Substituir seria pior do que
  // inutil — o laco abaixo zera `sondado` e o `id` do manifesto, entao reaplicar
  // uma lista identica jogaria fora o que a sonda aprendeu e faria as colecoes
  // da conta perderem a URL dos addons ate a proxima leitura.
  addons_lista_travar();
  if (listaIgual(nova, n)) { addons_lista_destravar(); return 0; }
  for (i = 0; i < n && aceitos < ADD_MAX; i++) {
    // Addon DESLIGADO tambem entra: ele aparece na lista e pode ser religado
    // aqui. So nao e consultado (ver ativoParaConsulta).
    if (!nova[i].url[0]) continue;
    // ZERAR A ENTRADA INTEIRA, e nao so os campos que a conta traz.
    //
    // `id` (o do manifesto) so e preenchido pela sonda, e este laco nunca o
    // tocava: numa segunda chamada — e ela acontece a cada ciclo de sync — o
    // slot herdava o id do addon que estava ANTES naquela posicao, agora com
    // uma base diferente. addons_base_por_id passava a devolver a base ERRADA
    // para aquele id, e quem consulta esse mapa sao as fontes das colecoes da
    // conta (colecoes.c): a pasta abria o catalogo de outro addon, ou nenhum.
    memset(&addon[aceitos], 0, sizeof addon[aceitos]);
    snprintf(addon[aceitos].nome, sizeof addon[aceitos].nome, "%s",
             nova[i].nome[0] ? nova[i].nome : "Addon");
    baseNormalizada(nova[i].url, addon[aceitos].base, sizeof addon[aceitos].base);
    if (jaNaLista(addon[aceitos].base, aceitos)) { dup++; continue; }
    // A conta nao diz o que cada addon fornece; o manifesto e que diria, e
    // consultar todos no arranque custaria uma viagem por addon. Assumir que
    // fornece tudo faz no maximo uma consulta vazia a mais por titulo — o
    // contrario (assumir que nao fornece) esconderia fontes de verdade.
    // Ate o manifesto responder, assume-se que fornece tudo — inclusive
    // LEGENDA, que antes ficava em 0 e contradizia o comentario acima. O
    // efeito de legenda=0 era pior do que uma consulta a mais: buscarLegendas
    // pula quem nao declara legenda, entao numa conta sincronizada o
    // OpenSubtitles nunca era consultado e nao havia legenda nenhuma.
    addon[aceitos].fonte = 1;
    addon[aceitos].catalogo = 1;
    addon[aceitos].legenda = 1;
    addon[aceitos].sondado = 0;
    addon[aceitos].canalLido = 0; addon[aceitos].nCanal = 0; addon[aceitos].mudoSeg = 0;
    addon[aceitos].ativo = nova[i].ativo ? 1 : 0;
    aceitos++;
  }
  if (aceitos == 0) {
    addons_lista_destravar();
    printf("[addons] a conta veio sem addons utilizaveis; mantendo a local\n");
    return 0;
  }
  nAddon = aceitos;
  printf("[addons] %d vindos da conta\n", nAddon);
  { static int avisou; int q, off = 0;
    for (q = 0; q < nAddon; q++) if (!addon[q].ativo) off++;
    if (off && !avisou) {
      avisou = 1;
      printf("[addons] %d desligados na conta: nao consultados\n", off);
    } }
  // DIZER QUANDO CORTOU. Um addon que some sem uma linha de log e indistinguivel
  // de um addon que a conta nao tem.
  { int uteis = 0, q;
    for (q = 0; q < n; q++) if (nova[q].url[0]) uteis++;
    if (dup) printf("[addons] %d repetidos na conta: ficou um de cada\n", dup);
    if (uteis > aceitos + dup)
      printf("[addons] %d da conta ficaram de fora: o app guarda no maximo %d\n",
             uteis - aceitos - dup, ADD_MAX); }
  listaMudou();
  // A lista da conta E a lista certa do usuario: o diario pode ser podado
  // contra ela — e so agora, com a trava da lista ja solta (a poda toma
  // envio -> lista, nunca o inverso). Addon que a conta nao tem mais nao
  // recebe o que ficou pendente.
  wsenvio_podar();
  return 1;
}

int addons_exportar(AddonRemoto *saida, int max) {
  int i, k = 0;
  for (i = 0; i < nAddon && k < max; i++) {
    snprintf(saida[k].nome, sizeof saida[k].nome, "%s", addon[i].nome);
    snprintf(saida[k].url, sizeof saida[k].url, "%s", addon[i].base);
    saida[k].ativo = addon[i].ativo;
    k++;
  }
  return k;
}

static int listaPos(const AddonRemoto *l, int n, const char *url) {
  int i;
  for (i = 0; i < n; i++) if (!strcmp(l[i].url, url)) return i;
  return -1;
}
void addons_diferenca(const AddonRemoto *antes, int na, const AddonRemoto *depois, int nd,
                      int *entraram, int *sairam, int *mudaram) {
  int i, e = 0, s = 0, m = 0, k = 0;
  for (i = 0; i < nd; i++) if (listaPos(antes, na, depois[i].url) < 0) e++;
  for (i = 0; i < na; i++) if (listaPos(depois, nd, antes[i].url) < 0) s++;
  // Os que ficaram: ligado/desligado diferente, ou fora da ordem relativa de
  // antes (k e a posicao do anterior que ficou; andar para tras e reordenar).
  for (i = 0; i < nd; i++) {
    int j = listaPos(antes, na, depois[i].url);
    if (j < 0) continue;
    if ((antes[j].ativo ? 1 : 0) != (depois[i].ativo ? 1 : 0) || j < k) m++;
    if (j > k) k = j;
  }
  if (entraram) *entraram = e;
  if (sairam) *sairam = s;
  if (mudaram) *mudaram = m;
}

static void esquecerSemTrava(void) {
  addons_lista_travar();
  memset(addon, 0, sizeof addon);
  nAddon = 0;
  addons_marcar_da_conta(0);
  listaMudou();
  wsenvio_podar();   // lista vazia: nada do diario sobra para quem logou depois
  printf("[addons] lista esquecida (saiu da conta)\n");
}

int addons_travar_lista(unsigned versao, int perfil) {
  pthread_mutex_lock(&addonTrava);
  if (perfil > 0 && versao == versaoLista && perfil == addons_perfil_da_lista()) return 1;
  pthread_mutex_unlock(&addonTrava);
  return 0;
}
void addons_destravar_lista(void) { pthread_mutex_unlock(&addonTrava); }

int addons_copiar_identidades(AddonIdentidade *saida, int max, unsigned versao, int perfil) {
  int n = -1;
  if (!saida || max < 0 || perfil <= 0) return -1;
  pthread_mutex_lock(&addonTrava);
  if (versao == versaoLista && perfil == addons_perfil_da_lista() && nAddon <= max) {
    n = nAddon;
    for (int i = 0; i < n; i++) {
      snprintf(saida[i].id, sizeof saida[i].id, "%s", addon[i].id);
      snprintf(saida[i].base, sizeof saida[i].base, "%s", addon[i].base);
      saida[i].ativo = addon[i].ativo;
    }
    if (perfil != addons_perfil_da_lista()) n = -1;
  }
  pthread_mutex_unlock(&addonTrava);
  return n;
}

int addons_saude_copiar(AddonSaudeRef *out, int max, unsigned versao, int perfil) {
  int n = -1;
  if (!out || max < 0 || perfil < 0) return -1;
  pthread_mutex_lock(&addonTrava);
  if (versao == versaoLista && perfil == addons_perfil_da_lista() && nAddon <= max) {
    n = nAddon;
    for (int i = 0; i < n; i++) {
      const char *nm = addon[i].nome[0] ? addon[i].nome : addon[i].id;
      size_t j = 0;
      memset(&out[i], 0, sizeof out[i]);
      if (nm) {
        while (nm[j] && j + 1 < sizeof out[i].nome) {
          unsigned char c = (unsigned char)nm[j];
          out[i].nome[j] = (c < 0x20 || c == 0x7F) ? ' ' : (char)c;
          j++;
        }
        out[i].nome[j] = 0;
      }
      chaveEstatistica(addon[i].base, 0, out[i].chave);
      out[i].ativo = addon[i].ativo;
      out[i].temFontes = addon[i].fonte && !addon[i].soVivo;
    }
    if (perfil != addons_perfil_da_lista()) n = -1;
  }
  pthread_mutex_unlock(&addonTrava);
  return n;
}

int addons_n(void) { return nAddon; }
// Sobe a cada mudanca na LISTA (conta, liga/desliga, adicao, esquecer). Quem
// ja consultou fontes com a lista antiga refaz a consulta ao ver mudar.
unsigned addons_versao(void) { return versaoLista; }

// O id do manifesto ("com.frostview"), ou "" enquanto a sonda nao o leu. E o
// prefixo da homeCatalogKey dos catalogos deste addon — e por isso a poda de
// fantasmas de fileiras.c pede por ele.
// Preserve the first instance's legacy row settings; further instances use URL keys.
void addons_catalogo_chave(const char *id, const char *base, const char *tipo,
                           const char *catalogo, char *dst, unsigned tam) {
  int matches = 0;
  char instance[32];
  addons_lista_travar();
  for (int i = 0; id && *id && i < nAddon; i++) {
    if (!strcmp(addon[i].base, base)) break;
    if (!strcmp(addon[i].id, id)) matches++;
  }
  addons_lista_destravar();
  if (matches || !id || !*id) {
    nv_addon_chave(base, instance, sizeof instance);
    id = instance;
  }
  snprintf(dst, tam, "%s_%s_%s", id, tipo, catalogo);
}

const char *addons_id_manifesto(int i) {
  return (i >= 0 && i < nAddon) ? addon[i].id : "";
}
// Nome de exibicao pelo id do manifesto; "" quando nenhum addon da lista tem
// esse id (addon removido, ou sonda ainda nao leu o manifesto).
const char *addons_nome_por_id(const char *id) {
  int i;
  if (!id || !id[0]) return "";
  for (i = 0; i < nAddon; i++) {
    if (addon[i].id[0] && !strcmp(addon[i].id, id)) return addon[i].nome;
    if (id[0] == '#') {
      unsigned h = 2166136261u;
      for (const unsigned char *p = (const unsigned char *)addon[i].base; *p; p++) h = (h ^ *p) * 16777619u;
      char key[16]; snprintf(key, sizeof key, "#%08x", h);
      if (!strcmp(key, id)) return addon[i].nome;
    }
  }
  return "";
}

const char *addons_base(int i) {
  return (i >= 0 && i < nAddon) ? addon[i].base : "";
}

// Quarta coluna de addons.txt. Como a de stream, ausente vale 1 — arquivo
// antigo continua funcionando, so faz uma consulta a mais que pode dar vazio.
int addons_tem_catalogo(int i) {
  return (i >= 0 && i < nAddon) ? (addon[i].ativo && addon[i].catalogo) : 0;
}
static void invalidarResumo(void);
AddEstado addons_estado(void) {
  AddEstado e = atomic_load(&estado);
  if (jfAlvo) {
    Stream *l = NULL;
    int n = 0, r = servidores_fontes_colher(alvoId, &l, &n);
    if (r == JF_FONTES_PENDENTE) return ADD_BUSCANDO;
    jfAlvo = 0;
    if (r == JF_FONTES_PRONTO) {
      servidores_rotular(l, n);
      stream_definir_lista(l, n);
      printf("[addons] %d personal-server source(s)\n", n);
    } else {
      stream_definir_lista(NULL, 0);
      printf("[addons] personal-server sources unavailable\n");
    }
    free(l);
    estado = n ? ADD_PRONTO : ADD_VAZIO;
    return atomic_load(&estado);
  }
  // As respostas que ja chegaram vao para a folha antes de tudo (#221).
  progDrenar();
  // Publica no fio da UI: nenhum desenho observa uma lista parcialmente escrita.
  if (fioVivo && atomic_load_explicit(&fioTerminou, memory_order_acquire)) {
    pthread_join(fio, NULL);
    fioVivo = 0;
    // O que o fio deixou na fila depois da ultima drenagem.
    progDrenar();
    if (atomic_load(&fioAbortar) && !pendId[0] && escopoAindaAtual(&fioEscopo)) {
      snprintf(pendId, sizeof pendId, "%s", alvoId);
      snprintf(pendTipo, sizeof pendTipo, "%s", alvoTipo);
      snprintf(pendBase, sizeof pendBase, "%s", fioBase);
    }
    if (!escopoAindaAtual(&fioEscopo)) {
      // Conta/perfil/configuracao mudaram durante a rede. Essa resposta nao
      // pertence mais a tela, nem pode recriar o cache depois do logout.
      free(resultado); resultado = NULL; nResultado = 0;
      invalidarResumo();
      estado = ADD_PARADO;
      if (progPublicou && !pendId[0]) stream_invalidar("account or profile changed during the search");
    } else {
      if (alvoVod() && resultadoCacheavel)
        fontecache_vod_guardar(alvoId, alvoTipo, fioBase, &fioEscopo,
                              resultado, nResultado, resultadoQuando);
      // PUBLICADA AOS POUCOS, a lista da tela ja e a inteira: substitui-la
      // agora zeraria o foco da folha, a fonte tocando e a verificacao em
      // curso — exatamente o que a publicacao por addon existe para preservar.
      if (!pendId[0] && !progPublicou) {
        if (alvoVod())
          stream_definir_lista_idade(resultado, nResultado, SDL_GetTicks() - resultadoQuando);
        else stream_definir_lista(resultado, nResultado);
      }
      if (progPublicou)
        printf("[addons] busca %s em %u ms\n", addons_busca_incompleta() ? "parcial encerrada" : "completa",
               (unsigned)(SDL_GetTicks() - progInicio));
    }
    progLigado = 0; progPublicou = 0; progExtraPublicou = 0;
    progLimpar();
    free(resultado); resultado = NULL; nResultado = 0;
    if (pendId[0]) {
      char id[64], tipo[16];
      int renovar = pendRenovar;
      snprintf(id, sizeof id, "%s", pendId);
      snprintf(tipo, sizeof tipo, "%s", pendTipo);
      pendId[0] = 0;
      pendRenovar = 0;
      snprintf(alvoBase, sizeof alvoBase, "%s", pendBase);
      pendBase[0] = 0;
      if (renovar) addons_buscar_renovar(id, tipo);
      else addons_buscar(id, tipo);
      return ADD_BUSCANDO;
    }
    e = atomic_load(&estado);
  }
  // O alvo esta a caminho pelo prefetch: colhe quando chegar. Se o prefetch
  // cedeu ou nao trouxe nada, a busca real sai daqui — o pedido nunca fica
  // pendurado em "buscando" por causa de um atalho que nao deu certo.
  if (adotado && !fioVivo) {
    Stream *l; int n; Uint32 idade;
    FontecacheEscopo atual;
    addons_capturar_escopo(&atual);
    if (!mesmaIdentidadeBusca(&fioEscopo, &atual)) {
      adotado = 0;
      estado = ADD_PARADO;
      return ADD_PARADO;
    }
    // Limpar o cache (Farol) invalida a antecipacao, mas a mesma conta,
    // sessao, perfil e lista de addons ainda podem fazer o pedido real.
    int r = atual.geracao != fioEscopo.geracao ? FC_NADA :
            fontecache_canal_pegar(alvoId, alvoTipo, fioBase, &l, &n, &idade);
    if (r == FC_ACERTO) {
      adotado = 0;
      printf("[addons] %s: %d fontes do prefetch\n", alvoId, n);
      stream_definir_lista_idade(l, n, idade);
      free(l);
      estado = n ? ADD_PRONTO : ADD_VAZIO;
      return atomic_load(&estado);
    }
    if (r == FC_NADA) {
      adotado = 0;
      // O app ja zerou alvoBase. A tentativa real continua no mesmo publicador.
      snprintf(alvoBase, sizeof alvoBase, "%s", fioBase);
      dispararBusca();
    }
    return ADD_BUSCANDO;
  }
  // Busca principal ociosa: e a vez do prefetch pendente, se houver.
  if (e != ADD_BUSCANDO && !fioVivo) fontecache_avancar();
  if (fioVivo && !atomic_load_explicit(&fioTerminou, memory_order_acquire) && escopoAindaAtual(&fioEscopo))
    return ADD_BUSCANDO;
  return e;
}

// --- publicacao por addon (#221) ---------------------------------------------
// No fio da UI. Resposta de busca que ja nao e a da tela (pedido novo na fila,
// conta/perfil trocados) e jogada fora aqui, sem nunca chegar a lista.
static void progDrenar(void) {
  static Chegada local[ADD_MAX * 2 + ADD_EXTRA_MAX]; // so o fio da UI drena
  int q, k;
  if (!progLigado) return;
  pthread_mutex_lock(&progTrava);
  k = progN;
  memcpy(local, progFila, sizeof(Chegada) * (size_t)k);
  progN = 0;
  pthread_mutex_unlock(&progTrava);
  for (q = 0; q < k; q++) {
    if (!pendId[0] && escopoAindaAtual(&fioEscopo)) {
      if (!progPublicou)
        printf("[addons] primeira resposta em %u ms: %s\n",
               (unsigned)(SDL_GetTicks() - progInicio),
               local[q].idx >= 0 && local[q].idx < ADD_MAX ? addon[local[q].idx].nome : local[q].a[0].provedor);
      if (local[q].idx >= ADD_MAX && !progExtraPublicou) {
        progExtraPublicou = 1;
        printf("[plugins] primeira fonte de plugin em %u ms: %s\n",
               (unsigned)(SDL_GetTicks() - progInicio), local[q].a[0].provedor);
      }
      stream_lista_acrescentar(local[q].a, local[q].n, local[q].idx);
      progPublicou = 1;
      if (progPubN < (int)(sizeof progPub / sizeof *progPub)) {
        progPub[progPubN++] = local[q];
        continue;
      }
    }
    free(local[q].a);
  }
}

// A lista da tela nao e mais a desta busca (apagada no meio: troca de alvo
// desfeita, "episode changed"), e o mesmo alvo foi pedido de novo: ela volta a
// ser desta busca, com tudo o que ja chegou — add-on e plugin juntos, na ordem
// em que chegaram — e o resto continua entrando aos poucos.
static void progRepublicar(void) {
  int q, k = 0;
  stream_definir_lista(NULL, 0);
  for (q = 0; q < progPubN; q++) {
    stream_lista_acrescentar(progPub[q].a, progPub[q].n, progPub[q].idx);
    k += progPub[q].n;
  }
  printf("[addons] %s: lista apagada com a busca no ar; %d fonte(s) ja recebida(s) de volta\n",
         alvoId, k);
  fflush(stdout);
}

void addons_drenar(void) { progDrenar(); }

int addons_busca_parcial(void) {
  return fioVivo && progLigado && atomic_load(&estado) == ADD_BUSCANDO;
}

unsigned addons_parcial_rev(void) { return atomic_load(&progRev); }

unsigned addons_busca_ms(void) {
  return addons_busca_parcial() ? SDL_GetTicks() - progInicio : 0;
}

static void juntarNome(char *nomes, unsigned tam, size_t *usado, int k, const char *nome) {
  if (nomes && tam && *usado + 1 < tam) {
    int w = snprintf(nomes + *usado, tam - *usado, "%s%s", k ? ", " : "", nome);
    if (w > 0) *usado += (size_t)w;
    if (*usado >= tam) *usado = tam - 1;
  }
}

int addons_faltam_tipo(char *nomes, unsigned tam, int *plugins) {
  int i, k = 0, p = 0;
  size_t usado = 0;
  if (nomes && tam) nomes[0] = 0;
  if (plugins) *plugins = 0;
  if (!addons_busca_parcial()) return 0;
  pthread_mutex_lock(&progTrava);
  for (i = 0; i < nAddon && i < ADD_MAX; i++) {
    if (progEstado[i] != 1) continue;
    juntarNome(nomes, tam, &usado, k, addon[i].nome);
    k++;
  }
  // Os plugins depois dos addons, como na folha.
  for (i = 0; i < ADD_EXTRA_MAX; i++) {
    if (progEstadoEx[i] != 1) continue;
    juntarNome(nomes, tam, &usado, k, progNomeEx[i]);
    k++; p++;
  }
  pthread_mutex_unlock(&progTrava);
  if (plugins) *plugins = p;
  return k;
}

int addons_faltam(char *nomes, unsigned tam) { return addons_faltam_tipo(nomes, tam, NULL); }

// QUEM NAO SEGURA MAIS A DECISAO AUTOMATICA (#202, addonstats.h). A espera de
// Ajustes ("Espera pelos add-ons") vale como limite do "lento": um add-on que
// nesta TV passa dela na maioria das buscas quase nunca chega a tempo, e
// esperar por ele so gasta o prazo inteiro. 0 = ninguem e ignorado (Instantaneo
// nao espera ninguem; "Todos os add-ons" e a pessoa pedindo para esperar).
// Ele segue sendo consultado e, quando responde, entra na lista como sempre.
static atomic_uint espDecisaoMs;
// PSEUDONIMO COM SAL — a forma "h:<8 hex>" que o redator do Farol 4 exige
// (o addon_<8 hex> sem sal e recusado). O catalogo de add-ons e publico e
// curto: um hash sem sal do identificador e estavel entre instalacoes e
// revertido por forca bruta por quem le o registro. O sal e a identidade
// estavel da INSTALACAO (dados_cliente_id, a mesma que o sync ja usa); em
// fixtures isolados sem dados.c a importacao fraca cai em NULL e o sal vira
// aleatorio por processo — em ambos, imprevisivel para quem so ve o registro.
// Convencao NV_PERFIL_OPCIONAL de perfisessao.h: importacao fraca conferida
// antes da chamada, sem simbolo novo no link.
#if defined(__APPLE__) && (defined(__GNUC__) || defined(__clang__))
#define NV_DADOS_OPCIONAL __attribute__((weak_import))
#elif defined(__GNUC__) || defined(__clang__)
#define NV_DADOS_OPCIONAL __attribute__((weak))
#else
#define NV_DADOS_OPCIONAL
#endif
extern const char *dados_cliente_id(void) NV_DADOS_OPCIONAL;
// Mach-O: a importacao fraca INDEFINIDA ainda reprova o link estatico do
// ld64 — a mesma regra dos NV_DUBLE_* de perfisessao.h — entao o modulo
// emite um default fraco. dados.c (forte) sobrepoe no app completo; no
// fixture isolado ele devolve NULL e cai no mesmo sal aleatorio por
// processo que a importacao indefinida dava no ELF.
#if defined(__GNUC__) || defined(__clang__)
__attribute__((weak)) const char *dados_cliente_id(void) { return NULL; }
#endif
static pthread_once_t salUmaVez = PTHREAD_ONCE_INIT;
static unsigned char salProcesso[16];
static void salProcessoIniciar(void) {
  int i, f = open("/dev/urandom", O_RDONLY);
  if (f >= 0) {
    if (read(f, salProcesso, 16) != 16) f = -1; else close(f);
  }
  if (f < 0) {   // sem urandom: relogio + endereco, o mesmo plano B de admin.c
    unsigned long long t = (unsigned long long)time(NULL) * 2654435761u ^ (unsigned long long)(size_t)salProcesso;
    for (i = 0; i < 16; i++) { t = t * 6364136223846793005ULL + 1442695040888963407ULL; salProcesso[i] = (unsigned char)(t >> 33); }
  }
}
static void pseudonimoAddon(const char *chave, char dst[FAROL_TOKEN_N]) {
  unsigned hash = 2166136261u;
  const char *sal = dados_cliente_id ? dados_cliente_id() : NULL;
  if (sal && *sal) {
    for (const unsigned char *p = (const unsigned char *)sal; *p; p++)
      hash = (hash ^ *p) * 16777619u;
  } else {
    pthread_once(&salUmaVez, salProcessoIniciar);
    for (int i = 0; i < 16; i++)
      hash = (hash ^ salProcesso[i]) * 16777619u;
  }
  for (const unsigned char *p = (const unsigned char *)chave; *p; p++)
    hash = (hash ^ *p) * 16777619u;
  snprintf(dst, FAROL_TOKEN_N, "h:%08x", hash);
}
static void registrarLatencia(const char *chave, unsigned ms, int respondeu) {
  unsigned limite = atomic_load(&espDecisaoMs);
  addonstats_registrar(chave, ms, respondeu);
  if (!respondeu || (limite && ms > limite)) {
    char token[FAROL_TOKEN_N];
    pseudonimoAddon(chave, token);
    farol_ev(FM_ADDON, FE_ADDON_LENTO, 1, ms, !respondeu, token);
  }
}
void addons_definir_espera_decisao(int ms) { espDecisaoMs = ms > 0 ? (unsigned)ms : 0; }
static int naoSegura(const char *nome) {
  return nome && nome[0] && (addonstats_isolado_s(nome) > 0 || addonstats_ignoravel(nome, espDecisaoMs));
}

int addons_faltam_decisivos(void) {
  int i, k = 0;
  if (!addons_busca_parcial()) return 0;
  pthread_mutex_lock(&progTrava);
  for (i = 0; i < nAddon && i < ADD_MAX; i++)
    if (progEstado[i] == 1 && !naoSegura(chaveEstatisticaAddon(i))) k++;
  for (i = 0; i < ADD_EXTRA_MAX; i++)
    if (progEstadoEx[i] == 1 && !naoSegura(chaveEstatisticaPlugin(progNomeEx[i]))) k++;
  pthread_mutex_unlock(&progTrava);
  return k;
}

// O que a ilha do player diz sobre a espera (inicio.h): o primeiro que a
// decisao ainda espera, e o primeiro que desistiu nesta busca.
void addons_inicio_info(AddonsInicioInfo *o) {
  int i;
  memset(o, 0, sizeof *o);
  if (!addons_busca_parcial()) return;
  pthread_mutex_lock(&progTrava);
  for (i = 0; i < nAddon && i < ADD_MAX; i++) {
    if (progEstado[i] == 1 && !naoSegura(chaveEstatisticaAddon(i))) {
      if (!o->pendentes++) {
        snprintf(o->pendente, sizeof o->pendente, "%s", addon[i].nome);
        o->pendenteMudo = addonstats_mudo_seguidas(chaveEstatisticaAddon(i)) > 0;
      }
    } else if (progEstado[i] == 3 && !o->semResposta++)
      snprintf(o->semRespostaNome, sizeof o->semRespostaNome, "%s", addon[i].nome);
  }
  for (i = 0; i < ADD_EXTRA_MAX; i++) {
    if (progEstadoEx[i] == 1 && !naoSegura(chaveEstatisticaPlugin(progNomeEx[i]))) {
      if (!o->pendentes++) {
        snprintf(o->pendente, sizeof o->pendente, "%s", progNomeEx[i]);
        o->pendenteMudo = addonstats_mudo_seguidas(chaveEstatisticaPlugin(progNomeEx[i])) > 0;
      }
    } else if (progEstadoEx[i] == 3 && !o->semResposta++)
      snprintf(o->semRespostaNome, sizeof o->semRespostaNome, "%s", progNomeEx[i]);
  }
  pthread_mutex_unlock(&progTrava);
}

int addons_pendente_antes(int idx) {
  int i, r = 0;
  if (!addons_busca_parcial()) return 0;
  pthread_mutex_lock(&progTrava);
  for (i = 0; i < idx && i < nAddon && i < ADD_MAX; i++)
    if (progEstado[i] == 1 && !naoSegura(chaveEstatisticaAddon(i))) { r = 1; break; }
  for (i = 0; !r && i < idx - ADD_MAX && i < ADD_EXTRA_MAX; i++)
    if (progEstadoEx[i] == 1 && !naoSegura(chaveEstatisticaPlugin(progNomeEx[i]))) r = 1;
  pthread_mutex_unlock(&progTrava);
  return r;
}

int addons_pendente_antes_f(int idx, int (*f)(const char *nome, int plugin, void *u), void *u) {
  int i, r = 0;
  if (!f) return addons_pendente_antes(idx);
  if (!addons_busca_parcial()) return 0;
  pthread_mutex_lock(&progTrava);
  for (i = 0; i < idx && i < nAddon && i < ADD_MAX; i++)
    if (progEstado[i] == 1 && !naoSegura(chaveEstatisticaAddon(i)) && f(addon[i].nome, 0, u) >= 0) { r = 1; break; }
  for (i = 0; !r && i < idx - ADD_MAX && i < ADD_EXTRA_MAX; i++)
    if (progEstadoEx[i] == 1 && !naoSegura(chaveEstatisticaPlugin(progNomeEx[i])) && f(progNomeEx[i], 1, u) >= 0) r = 1;
  pthread_mutex_unlock(&progTrava);
  return r;
}

int addons_pendente_nome(const char *nome) {
  int i, r = 0;
  if (!nome || !*nome || !addons_busca_parcial()) return 0;
  pthread_mutex_lock(&progTrava);
  for (i = 0; i < nAddon && i < ADD_MAX; i++)
    if (progEstado[i] == 1 && !strcasecmp(addon[i].nome, nome)) { r = 1; break; }
  for (i = 0; !r && i < ADD_EXTRA_MAX; i++)
    if (progEstadoEx[i] == 1 && !strcasecmp(progNomeEx[i], nome)) r = 1;
  pthread_mutex_unlock(&progTrava);
  return r;
}

// O MELHOR GRUPO (fonteregra.h, #202) que algum addon/plugin que ainda nao
// respondeu pode trazer: o menor `f(nome, plugin)` >= 0 entre os pendentes;
// 99 quando nenhum pendente pode mudar a escolha.
int addons_pendente_grupo_min(int (*f)(const char *nome, int plugin, void *u), void *u) {
  int i, m = 99;
  if (!f || !addons_busca_parcial()) return m;
  pthread_mutex_lock(&progTrava);
  for (i = 0; i < nAddon && i < ADD_MAX; i++)
    if (progEstado[i] == 1 && !naoSegura(chaveEstatisticaAddon(i))) { int g = f(addon[i].nome, 0, u); if (g >= 0 && g < m) m = g; }
  for (i = 0; i < ADD_EXTRA_MAX; i++)
    if (progEstadoEx[i] == 1 && !naoSegura(chaveEstatisticaPlugin(progNomeEx[i]))) { int g = f(progNomeEx[i], 1, u); if (g >= 0 && g < m) m = g; }
  pthread_mutex_unlock(&progTrava);
  return m;
}

static int abaEstado(unsigned char est) {
  if (est == 1) return ADDON_ABA_BUSCANDO;
  if (est == 3) return ADDON_ABA_FALHOU;
  if (est == PROG_INCONCLUSIVO) return ADDON_ABA_INCONCLUSIVA;
  return ADDON_ABA_PRONTO;
}

int addons_parcial_abas(AddonAba *out, int max) {
  int i, k = 0;
  if (!out || max <= 0) return 0;
  // O worker antigo pode continuar vivo até o join. Uma aba pronta dele
  // não valida uma escolha da próxima conta, lista ou consulta pendente.
  if (!addons_busca_parcial() || pendId[0] || !escopoAindaAtual(&fioEscopo)) return 0;
  pthread_mutex_lock(&progTrava);
  for (i = 0; i < nAddon && i < ADD_MAX && k < max; i++) {
    if (!progEstado[i]) continue;
    snprintf(out[k].nome, sizeof out[k].nome, "%s", addon[i].nome);
    fontefalha_addon_chave(addon[i].base, out[k].chave, sizeof out[k].chave);
    out[k].ordem = i;
    out[k].estado = abaEstado(progEstado[i]);
    k++;
  }
  for (i = 0; i < ADD_EXTRA_MAX && k < max; i++) {
    if (!progEstadoEx[i]) continue;
    snprintf(out[k].nome, sizeof out[k].nome, "%s", progNomeEx[i]);
    snprintf(out[k].chave, sizeof out[k].chave, "%s", progChaveEx[i]);
    out[k].ordem = ADD_MAX + i;
    out[k].estado = abaEstado(progEstadoEx[i]);
    k++;
  }
  pthread_mutex_unlock(&progTrava);
  return k;
}

int addons_ocupado(void) {
  return fioVivo || adotado || atomic_load(&estado) == ADD_BUSCANDO;
}

// --- leitura tolerante de JSON ----------------------------------------------
// Um analisador completo nao se paga aqui: o formato e conhecido e raso, e o
// que importa e nunca travar com campo faltando. Cada funcao devolve o que
// achou ou nada, e quem chama decide.

static const char *pulaEspaco(const char *p) {
  while (*p && (unsigned char)*p <= ' ') p++;
  return p;
}

// Copia o valor textual de "chave" dentro do objeto que comeca em `obj`,
// respeitando escapes. Devolve 1 se achou.
static int campoTexto(const char *obj, const char *fimObj, const char *chave,
                      char *dst, size_t tam) {
  char busca[48];
  const char *p;
  size_t k = 0;
  snprintf(busca, sizeof busca, "\"%s\"", chave);
  p = strstr(obj, busca);
  if (!p || p >= fimObj) return 0;
  p = pulaEspaco(p + strlen(busca));
  if (*p != ':') return 0;
  p = pulaEspaco(p + 1);
  if (*p != '"') return 0;
  p++;
  while (*p && *p != '"' && k + 1 < tam) {
    if (*p == '\\' && p[1]) {
      p++;
      // \u..... vira "?" de proposito: os nomes vem cheios de emoji e o texto
      // e so para exibicao. Decodificar UTF-16 aqui seria trabalho sem retorno.
      if (*p == 'u') { p += 5; dst[k++] = ' '; continue; }
      if (*p == 'n' || *p == 't' || *p == 'r') { p++; dst[k++] = ' '; continue; }
    }
    dst[k++] = *p++;
  }
  dst[k] = 0;
  return k > 0;
}

// Acha o fim do objeto JSON que comeca em `p` (que aponta para '{').
static const char *fimObjeto(const char *p) {
  int prof = 0, texto = 0;
  for (; *p; p++) {
    if (texto) { if (*p == '\\') p++; else if (*p == '"') texto = 0; continue; }
    if (*p == '"') texto = 1;
    else if (*p == '{') prof++;
    else if (*p == '}' && --prof == 0) return p + 1;
  }
  return p;
}

// --- legendas ---------------------------------------------------------------

static Legenda legs[LEG_MAX];
static int nLegs;
static pthread_t fioLeg;
static int fioLegVivo, fioLegCriado, legParar;
static char legId[64], legTipo[16];
static unsigned legGeracao;
static uint64_t legVersao;
static uint64_t legSessao;
// Extras do Stremio do arquivo que toca (#201). Valem so para `id`: o titulo
// seguinte nao herda o nome nem o hash do anterior.
typedef struct {
  char id[64];
  char arquivo[256];
  unsigned long long tamanho;
  char hash[20];
  char video[4096];
  int exigeCab;
} LegExtras;
static pthread_mutex_t legTrava = PTHREAD_MUTEX_INITIALIZER;
static LegExtras legExt;
static int (*legServidor)(const char *, Legenda *, int, char *, size_t);
static int (*legServidorUrl)(const char *);
void addons_legendas_servidor(int (*resolver)(const char *, Legenda *, int, char *, size_t),
                              int (*ehSessaoUrl)(const char *)) {
  pthread_mutex_lock(&legTrava);
  legServidor = resolver;
  legServidorUrl = resolver ? ehSessaoUrl : NULL;
  pthread_mutex_unlock(&legTrava);
}
// Na segunda busca, a lista antiga continua disponivel para escolha manual.
static int legManter;
static int legNovas;  // prefixo da consulta atual, sem as reservas
static char legUrlManual[sizeof legs[0].url];

void addons_legendas_manual(const Legenda *l) {
  pthread_mutex_lock(&legTrava);
  snprintf(legUrlManual, sizeof legUrlManual, "%s", l ? l->url : "");
  pthread_mutex_unlock(&legTrava);
}

// Hash ja medido, para a mesma fonte nao ir de novo ao CDN a cada busca.
static char hashDeUrl[4096], hashMedido[20];
static unsigned long long hashTam;

int addons_n_legendas(void) {
  int n;
  pthread_mutex_lock(&legTrava); n = nLegs; pthread_mutex_unlock(&legTrava);
  return n;
}
int addons_legendas_prontas(void) {
  int r;
  pthread_mutex_lock(&legTrava); r = !fioLegVivo && legId[0]; pthread_mutex_unlock(&legTrava);
  return r;
}
int addons_legendas_para_auto(int prazo, int *prontas) {
  int n;
  pthread_mutex_lock(&legTrava);
  *prontas = !fioLegVivo && legId[0];
  n = !prazo && fioLegVivo && legManter ? legNovas : nLegs;
  pthread_mutex_unlock(&legTrava);
  return n;
}
// Tizen 4/5's manual ELF loader cannot initialize compiler TLS.
static pthread_key_t legCopiaChave;
static pthread_once_t legCopiaUmaVez = PTHREAD_ONCE_INIT;
static int legCopiaPronta;
static void iniciarLegCopia(void) {
  legCopiaPronta = pthread_key_create(&legCopiaChave, free) == 0;
}
const Legenda *addons_legenda(int i) {
  pthread_once(&legCopiaUmaVez, iniciarLegCopia);
  if (!legCopiaPronta) return NULL;
  Legenda *copia = pthread_getspecific(legCopiaChave);
  if (!copia) {
    copia = malloc(sizeof *copia);
    if (!copia) return NULL;
    if (pthread_setspecific(legCopiaChave, copia)) { free(copia); return NULL; }
  }
  const Legenda *r = NULL;
  pthread_mutex_lock(&legTrava);
  if (i >= 0 && i < nLegs) { *copia = legs[i]; r = copia; }
  pthread_mutex_unlock(&legTrava);
  return r;
}

uint64_t addons_legendas_versao(void) {
  uint64_t v;
  pthread_mutex_lock(&legTrava); v = legVersao; pthread_mutex_unlock(&legTrava);
  return v;
}

// Call under legTrava. A NULL list with count zero clears the snapshot.
static void legSubstituirLista(const Legenda *v, int n) {
  size_t bytes = (size_t)n * sizeof *v;
  if (!v) legUrlManual[0] = 0;
  if (n == nLegs && (!bytes || !memcmp(legs, v, bytes))) return;
  if (bytes) memcpy(legs, v, bytes);
  nLegs = n;
  legVersao++;
}

int addons_legendas_copiar(Legenda *dst, int max, unsigned *geracao, int *prontas) {
  int n, i;
  pthread_mutex_lock(&legTrava);
  n = nLegs < max ? nLegs : max;
  if (n < 0) n = 0;
  for (i = 0; i < n; i++) dst[i] = legs[i];
  if (geracao) *geracao = legGeracao;
  if (prontas) *prontas = !fioLegVivo && legId[0];
  pthread_mutex_unlock(&legTrava);
  return n;
}

#ifdef NV_SHOT_HOOKS
// Captures (tests/legendas_shot.c): a subtitle list without network.
void addons_shot_legendas(const Legenda *v, int n) {
  pthread_mutex_lock(&legTrava);
  if (n > LEG_MAX) n = LEG_MAX;
  if (n < 0) n = 0;
  legSubstituirLista(v, n);
  legGeracao++;
  pthread_mutex_unlock(&legTrava);
}
#endif

// Grupos de idioma da busca de legenda, NA ORDEM em que aparecem.
//
// O QUE ESTAVA AQUI: duas listas cravadas ("pob","pt-br",... e "eng","en",...)
// com o comentario "o usuario pediu explicitamente estes dois grupos". Toda
// legenda de outro idioma era descartada sem aviso — quem instala o pacote e
// fala espanhol abria o player e nao achava legenda nenhuma.
//
// AGORA: os grupos vem da preferencia (Ajustes desta TV, senao a conta) e o
// INGLES entra por ultimo quando ha preferencia. Sem preferencia (inclusive
// "Todas" nesta TV), a lista aceita qualquer idioma ate LEG_MAX. Com idiomas
// escolhidos, o ingles continua como reserva para quem nao acha o proprio.
static int gruposIdioma(const char *g[3]) {
  const char *a = ling_legenda(), *b = ling_legenda2();
  int n = 0;
  // Empty preferences include the explicit local "All" choice. One
  // unfiltered group must keep every language, rather than only English.
  if (!a[0] && !b[0]) { g[0] = ""; return 1; }
  if (a[0] && strcasecmp(a, "none")) g[n++] = a;
  if (b[0] && strcasecmp(b, "none") && !(n && ling_casa(b, a))) g[n++] = b;
  { int i, tem = 0;
    for (i = 0; i < n; i++) if (ling_casa("en", g[i])) tem = 1;
    if (!tem) g[n++] = "en"; }
  return n;
}


static int pedidoMudou(unsigned geracao) {
  int mudou;
  pthread_mutex_lock(&legTrava);
  mudou = legParar || geracao != legGeracao;
  pthread_mutex_unlock(&legTrava);
  return mudou;
}

static void episodioPedido(const char *id, int *temporada, int *episodio) {
  // idbase_episodio, e nao o corte no primeiro ':': "kitsu:41370:5" lia
  // temporada 41370 e filtrava toda fonte fora (idbase.h).
  idbase_episodio(id, temporada, episodio);
  // Kitsu id:E nao informa temporada; zero ali nao quer dizer especial.
  // O zero explicito de id:T:E precisa filtrar o especial certo.
  if (id && !idbase_e_imdb(id)) {
    const char *p = id + idbase_len(id);
    int t, e;
    if (*p == ':' && sscanf(p + 1, "%d:%d", &t, &e) == 1) *temporada = -1;
  }
}

static int episodioCorreto(const char *obj, const char *fim, int temporada, int episodio) {
  int t, e;
  if (temporada < 0 || episodio <= 0) return 1;
  t = js_int(obj, fim, "season", -1);
  e = js_int(obj, fim, "episode", -1);
  // Alguns addons antigos nao devolvem os campos. Quando devolvem, eles sao
  // uma garantia: nunca mostre T2E3 numa busca por T2E4.
  if ((t >= 0 && t != temporada) || (e >= 0 && e != episodio)) return 0;
  if (t >= 0 || e >= 0) return 1;
  // Alguns addons omitem season/episode mas devolvem o episodio no nome do
  // arquivo. Antes aceitavamos S02E03 numa busca por T2E4 e depois fabricavamos
  // o rotulo T2E4 com base no pedido, escondendo o erro. Se o nome traz uma
  // identidade verificavel, ela precisa casar; nome sem marcador segue aceito.
  { char nome[160] = "", baixo[160]; size_t i;
    if (!js_texto(obj, fim, "subtitleFileName", nome, sizeof nome))
      js_texto(obj, fim, "movieReleaseName", nome, sizeof nome);
    for (i = 0; nome[i] && i + 1 < sizeof baixo; i++)
      baixo[i] = (char)tolower((unsigned char)nome[i]);
    baixo[i] = 0;
    for (i = 0; baixo[i]; i++) {
      int nt = -1, ne = -1;
      if (sscanf(baixo + i, "s%2de%2d", &nt, &ne) == 2 ||
          sscanf(baixo + i, "%2dx%2d", &nt, &ne) == 2)
        return nt == temporada && ne == episodio;
    }
  }
  return 1;
}

// Um balde limitado por addon, antes do teto da folha. O primeiro addon pode
// responder com centenas de legendas; isso nao lhe da todos os 12 lugares
// nem impede a consulta dos seguintes (#158).
typedef struct {
  Legenda itens[LEG_MAX];
  unsigned char grupo[LEG_MAX];
  int n;
} LegLote;

static int arrayDeLegendas(const char *corpo) {
  const char *p;
  if (!corpo) return 0;
  for (p = corpo; *p; p++) {
    const char *fim, *valor;
    if (*p != '"') continue;
    for (fim = p + 1; *fim && *fim != '"'; fim++)
      if (*fim == '\\' && fim[1]) fim++;
    if (!*fim) return 0;
    valor = pulaEspaco(fim + 1);
    if (fim - p == 10 && !strncmp(p + 1, "subtitles", 9) && *valor == ':')
      return *pulaEspaco(valor + 1) == '[';
    p = fim;
  }
  return 0;
}

static int legendaRepetida(const Legenda *v, int n, const Legenda *l) {
  int i;
  for (i = 0; i < n; i++)
    if (!strcmp(v[i].url, l->url) ||
        (l->id[0] && v[i].addonIndice == l->addonIndice && !strcmp(v[i].id, l->id))) return 1;
  return 0;
}

#define LEG_TETO_PREF  12   // por idioma da preferencia (principal, secundario, ingles)
#define LEG_TETO_OUTRO  6   // por idioma fora dela
static int contaIdioma(const Legenda *v, int n, const char *cod) {
  int i, k = 0;
  for (i = 0; i < n; i++) if (!strcmp(v[i].idioma, cod)) k++;
  return k;
}

static int distribuirLegendas(const LegLote *lotes, int nLotes, int nGrupos,
                              Legenda *saida) {
  int gi, n = 0;
  // Grupos da preferencia na ordem, depois "os outros" (gi == nGrupos): se o
  // teto de seguranca LEG_MAX chegar, quem fica de fora sao os outros idiomas.
  for (gi = 0; gi <= nGrupos && n < LEG_MAX; gi++) {
    static int prox[ADD_MAX]; // publicacao serializada por B->m
    int avancou = 1, teto = gi < nGrupos ? LEG_TETO_PREF : LEG_TETO_OUTRO;
    memset(prox, 0, sizeof prox);
    // Um resultado por provider por volta. Mantem a ordem principal ->
    // secundario -> ingles -> outros e, dentro de cada idioma, o teto por
    // idioma, preenchendo com quem ainda tem candidatos quando um addon
    // respondeu vazio/falhou.
    while (avancou && n < LEG_MAX) {
      int i;
      avancou = 0;
      for (i = 0; i < nLotes && n < LEG_MAX; i++) {
        const Legenda *l;
        while (prox[i] < lotes[i].n && (lotes[i].grupo[prox[i]] != gi ||
               contaIdioma(saida, n, lotes[i].itens[prox[i]].idioma) >= teto)) prox[i]++;
        if (prox[i] >= lotes[i].n) continue;
        l = &lotes[i].itens[prox[i]++];
        avancou = 1;
        if (legendaRepetida(saida, n, l)) continue;
        saida[n++] = *l;
      }
    }
  }
  return n;
}

// BUSCA DE LEGENDAS EM PARALELO (legenda automatica, 04/10).
//
// Era SERIAL: um addon por vez, 25 s de teto cada, e a lista so aparecia para o
// resto do app quando o ULTIMO terminava. Um addon lento segurava a legenda
// automatica (addons_legendas_prontas) e a folha por ate 75 s, e no log da TV
// os tres addons respondiam um depois do outro (0,5 + 0,4 + 0,6 s).
// Agora cada addon tem o seu fio, o teto e de LEG_TETO_S, e a lista e PUBLICADA
// a cada resposta (a folha ganha linhas ao vivo); "prontas" so quando todos
// voltaram.
//
// 30 s e nao 8 (#202, "o add-on Subtitlesync.stream nao esta carregando"). O
// Nuvio web da 20 s por addon de legenda (subtitleRepository,
// PER_ADDON_TIMEOUT_MS) e o Stremio espera mais. O Subtitle Sync alinha a
// legenda ao video ANTES de responder e documenta "usually a few seconds, at
// most about 25" na primeira vez de cada video (faq.wait em
// subtitlesync.stream/web/i18n.mjs): com 8 s ele era cortado sempre que o
// video era novo. Como a lista sai a cada resposta, o prazo longo so pesa no
// "prontas", e a legenda automatica decide sozinha em FX_AUTO_FIM_MS (faixas.c).
#define LEG_TETO_S 30

typedef struct {
  LegLote *lotes;          // um por addon
  int nLotes, nGrupos;
  int proximo;            // fila dos trabalhadores: proximo addon a consultar
  int consultados;        // para o log do "concluida"
  int manter;              // preserva a lista anterior como reserva
  char extras[1200];       // segmento legextras_segmento; "" = sem extras
  const char *grupos[3];
  char gruposTexto[3][16];
  char id[64], tipo[16];
  int temporada, episodio;
  unsigned geracao;
  uint64_t sessao;
  AddonPedido *origens;
  pthread_mutex_t m;       // guarda lotes
} LegBusca;

typedef struct { LegBusca *B; int i; } LegFio;

// Grupo da legenda: 0..nGrupos-1 = idiomas da preferencia (na ordem), nGrupos
// = qualquer outro. Sem preferencia (grupo unico vazio) tudo cai no grupo 0.
static int legGrupo(const LegBusca *B, const char *cod) {
  int g;
  for (g = 0; g < B->nGrupos; g++) {
    if (!B->grupos[g][0]) return g;
    if (ling_casa(cod, B->grupos[g])) return g;
  }
  return B->nGrupos;
}
static int legIdiomaTeto(const LegBusca *B, int grupo) { return grupo < B->nGrupos ? LEG_TETO_PREF : LEG_TETO_OUTRO; }
static int legNoLote(const LegLote *l, const char *cod) { return contaIdioma(l->itens, l->n, cod); }
static int legIdiomasNoLote(const LegLote *l) {
  int i, k = 0;
  for (i = 0; i < l->n; i++) if (contaIdioma(l->itens, i, l->itens[i].idioma) == 0) k++;
  return k;
}

static void publicarLegendas(LegBusca *B, int final) {
  Legenda *achadas;
  int n;
  if (B->manter && !B->extras[0] && !final) return;
  achadas = calloc(LEG_MAX, sizeof *achadas);
  if (!achadas) return;
  pthread_mutex_lock(&B->m);
  n = distribuirLegendas(B->lotes, B->nLotes, B->nGrupos, achadas);
  int atual = nv_perfil_fonte_travar(B->sessao);
  pthread_mutex_lock(&legTrava);
  if (atual && !legParar && B->geracao == legGeracao) {
    if (B->manter && B->extras[0]) {
      // #1096: id e URL podem mudar juntos. Publique primeiro as respostas
      // do arquivo, sem esperar um addon lento nem perder a escolha manual.
      int i = legNovas;
      legNovas = n;
      for (; i < nLegs && n < LEG_MAX; i++) {
        achadas[n] = legs[i];
        if (legendaRepetida(achadas, legNovas, &legs[i])) {
          if (strcmp(legs[i].url, legUrlManual)) continue;
          // O id agora pertence a nova URL. A escolha manual usa provedor
          // e URL; mantenha a copia antiga apenas se a URL for diferente.
          achadas[n].id[0] = 0;
          if (legendaRepetida(achadas, legNovas, &achadas[n])) continue;
        }
        n++;
      }
      legSubstituirLista(achadas, n);
    } else if (B->manter) {
      int i, antes = nLegs;
      // Mantem ordem e indices atuais: a escolha ativa continua na mesma entrada.
      for (i = 0; i < n && nLegs < LEG_MAX; i++)
        if (!legendaRepetida(legs, nLegs, &achadas[i])) legs[nLegs++] = achadas[i];
      if (nLegs != antes) legVersao++;
    } else legSubstituirLista(achadas, n);
  }
  pthread_mutex_unlock(&legTrava);
  if (atual) nv_perfil_sessao_destravar();
  pthread_mutex_unlock(&B->m);
  free(achadas);
}

static void *buscarUmAddon(void *u) {
  LegFio *F = u;
  LegBusca *B = F->B;
  AddonPedido copia;
  const AddonPedido *origem;
  if (B->origens) origem = &B->origens[F->i];
  else { pthread_mutex_lock(&addonTrava); copiarPedido(F->i, &copia); pthread_mutex_unlock(&addonTrava); origem = &copia; }
  int i = F->i, array = 0, recebidas = 0, comExtras = 0, recuou = 0, cortadas = 0, porIdioma = 0;
  char url[NV_ADDON_PEDIDO_MAX], *corpo = NULL;
  const char *p, *q;
  RedeMedida medida = {0};
  LegLote *lote = calloc(1, sizeof *lote);
  if (!lote) return NULL;
  if ((!nv_perfil_fonte_atual(B->sessao) || pedidoMudou(B->geracao)) || !origem->ativo) { free(lote); return NULL; }
  // Com extras (#201) quando ha; o formato antigo continua sendo o pedido de
  // quem nao sabe o arquivo. O protocolo diz que extra e opcional, mas um addon
  // que responder 4xx/5xx ao caminho com extras ganha o pedido antigo em
  // seguida: legenda generica e melhor que nenhuma.
  if (B->extras[0] && legextras_url(url, sizeof url, origem->base, B->tipo, B->id, B->extras)) {
    comExtras = 1;
    corpo = rede_baixar_medido_controle(url, LEG_TETO_S, NULL, NULL, &medida);
    if ((!nv_perfil_fonte_atual(B->sessao) || pedidoMudou(B->geracao))) { free(corpo); free(lote); return NULL; }
    if (medida.status >= 400) { free(corpo); corpo = NULL; recuou = 1; }
  }
  if (!comExtras || recuou) {
    memset(&medida, 0, sizeof medida);
    corpo = nv_addon_pedido_coube(origem->nome, legextras_url(url, sizeof url, origem->base, B->tipo, B->id, NULL)
                             ? (int)strlen(url) : (int)sizeof url, sizeof url)
            ? rede_baixar_medido_controle(url, LEG_TETO_S, NULL, NULL, &medida) : NULL;
  }
  if ((!nv_perfil_fonte_atual(B->sessao) || pedidoMudou(B->geracao))) { free(corpo); free(lote); return NULL; }
  p = js_array(corpo, NULL, "subtitles");
  // js_array devolve NULL tambem para []: o diagnostico precisa distinguir
  // um array vazio de uma resposta sem o resource esperado.
  array = arrayDeLegendas(corpo);
  for (q = p; q;) {
    const char *f = js_fim(q);
    if (!f || f <= q) break;
    { char id[256] = "";
      js_texto(q, f, "id", id, sizeof id);
      if (!strncmp(id, "error.", 6)) {
        // id/lang podem repetir URL autenticada, configuracao ou quebras de linha.
        printf("[legendas] addon avisou: erro na resposta de legendas\n");
      } else recebidas++;
    }
    q = js_prox(f);
  }
  // TODOS OS IDIOMAS (06/11): a lista vai agrupada por idioma na tela, entao
  // nada e descartado por idioma. Teto POR IDIOMA: 12 nos da preferencia
  // (principal, secundario, ingles), 6 em cada um dos outros; legIdiomaTeto.
  {
    for (q = p; q && lote->n < LEG_MAX;) {
      const char *f = js_fim(q);
      char l[64] = "", cod[16], nome[120] = "", link[2048], id[256] = "";
      Legenda *d = &lote->itens[lote->n];
      if (!f || f <= q) break;
      js_texto(q, f, "id", id, sizeof id);
      // Subtitle Sync serves explanatory SRTs as notice-* entries, not dialogue.
      if (!strncmp(id, "error.", 6) || !strncmp(id, "notice-", 7)) { q = js_prox(f); continue; }
      if (*q == '{' && episodioCorreto(q, f, B->temporada, B->episodio) &&
          (js_texto(q, f, "lang", l, sizeof l) ||
           js_texto(q, f, "language", l, sizeof l))) {
        // "PORTUGUESE" / "Portuguese (Brazil)" / "por" / "pt-BR" viram um
        // codigo so; antes o nome entrava cortado em 8 bytes ("PORTUGU") e
        // nao casava com a preferencia.
        int grupo;
        ling_normalizar(l, cod, sizeof cod);
        grupo = legGrupo(B, cod);
        // Link lido num buffer MAIOR que o campo: o que nao cabe em d->url e
        // descartado e contado, em vez de virar um link cortado que so falha
        // na hora de baixar.
        if (legNoLote(lote, cod) >= legIdiomaTeto(B, grupo)) { q = js_prox(f); porIdioma++; continue; }
        if (js_texto(q, f, "url", link, sizeof link) &&
            !(strlen(link) >= sizeof d->url && ++cortadas)) {
          snprintf(d->url, sizeof d->url, "%s", link);
          snprintf(d->id, sizeof d->id, "%s", id);
          d->addonIndice = i;
          d->comExtras = comExtras && !recuou;
          if (legendaRepetida(lote->itens, lote->n, d)) { q = js_prox(f); continue; }
          js_texto(q, f, "subtitleFileName", nome, sizeof nome);
          if (!nome[0]) js_texto(q, f, "movieReleaseName", nome, sizeof nome);
          if (!nome[0]) js_texto(q, f, "filename", nome, sizeof nome);
          if (!nome[0]) js_texto(q, f, "fileName", nome, sizeof nome);
          if (!nome[0]) js_texto(q, f, "name", nome, sizeof nome);
          if (!nome[0]) js_texto(q, f, "title", nome, sizeof nome);
          if (!nome[0]) js_texto(q, f, "release", nome, sizeof nome);
          if (!nome[0]) {
            const char *host = strstr(link, "://");
            const char *path = host ? host + 3 : link;
            const char *end = path + strcspn(path, "?#"), *last = end;
            while (last > path && last[-1] != '/') last--;
            if (last > path) snprintf(nome, sizeof nome, "%.*s", (int)(end - last), last);
          }
          snprintf(d->idioma, sizeof d->idioma, "%s", cod);
          snprintf(d->provedor, sizeof d->provedor, "%s", origem->nome);
          snprintf(d->arquivo, sizeof d->arquivo, "%s", nome);
          if (B->temporada >= 0 && B->episodio > 0)
            snprintf(d->rotulo, sizeof d->rotulo, i18n("T%dE%d  \xc2\xb7  %s%s%.22s"),
                     B->temporada, B->episodio, i18n(ling_nome(cod)), nome[0] ? "  \xc2\xb7  " : "", nome);
          else
            snprintf(d->rotulo, sizeof d->rotulo, "%s%s%.36s",
                     i18n(ling_nome(cod)), nome[0] ? "  \xc2\xb7  " : "", nome);
          // Stremio labels carry sync status and release details for providers
          // that omit subtitleFileName. Keep them separate from release matching.
          js_texto(q, f, "label", nome, sizeof nome);
          if (nome[0]) snprintf(d->rotulo, sizeof d->rotulo, "%s", nome);
          lote->grupo[lote->n++] = (unsigned char)grupo;
        }
      }
      q = js_prox(f);
    }
  }
  // Somente medidas e enumeracoes publicas. Nao registrar URL, id do
  // titulo, corpo, nome de arquivo, nome configurado ou cabecalhos.
  printf("[addon-recurso] addon=%d resource=subtitles tipo=%s http=%d bytes=%ld ms=%lu array=%d recebidas=%d candidatas=%d extras=%d%s cortadas=%d acima_do_teto_por_idioma=%d idiomas=%d\n",
         i + 1, !strcmp(B->tipo, "movie") ? "movie" : !strcmp(B->tipo, "series") ? "series" : "outro",
         medida.status, medida.bytes, medida.ms, array, recebidas, lote->n,
         comExtras && !recuou, recuou ? " (recusou extras: pedido antigo)" : "", cortadas, porIdioma, legIdiomasNoLote(lote));
  // A MESMA LINHA DAS FONTES, com o nome (#202). "addon=3" nao dizia qual era o
  // Subtitle Sync num log de usuario, e "[legendas] concluida: 3" nao separava
  // "respondeu vazio" de "estourou o prazo". O nome do addon ja vai no log das
  // fontes ("[addons] X: N fontes"); URL, id e corpo continuam fora (o corpo de
  // erro pode repetir a configuracao, ver tests/addons_legendas.sh). O texto da
  // libcurl so diz o tipo da falha e o host.
  { const char *erro = medida.status ? "" : rede_ultimo_erro();
    printf("[legendas] %s: %d legendas, %d mantidas (HTTP %d, %ld bytes, %lu ms)%s%s%s\n",
           origem->nome, recebidas, lote->n, medida.status, medida.bytes, medida.ms,
           comExtras && !recuou ? ", com extras" : "",
           erro && erro[0] ? ": " : "", erro ? erro : ""); }
  fflush(stdout);
  free(corpo);
  pthread_mutex_lock(&B->m);
  B->lotes[i] = *lote;
  pthread_mutex_unlock(&B->m);
  free(lote);
  publicarLegendas(B, 0);
  return NULL;
}

// UM TRABALHADOR da busca de legendas (B4): puxa o proximo addon da fila ate
// ela acabar. A fila substitui a LEVA (esperar o lote inteiro antes de criar o
// proximo fio): a leva prendia o addon rapido ao MAIS LENTO do lote — 12
// lentos de 30 s seguravam o 13. por 60 s, e a escolha automatica desiste em
// FX_AUTO_FIM_MS (faixas.c). O teto cobre a lista inteira aceita pelo app,
// para nenhum addon esperar um pedido lento liberar um trabalhador.
static void *legFioPuxa(void *u) {
  LegBusca *B = ((LegFio *)u)->B;
  LegFio F;
  for (;;) {
    int i;
    pthread_mutex_lock(&B->m);
    i = B->proximo < B->nLotes ? B->proximo++ : -1;
    pthread_mutex_unlock(&B->m);
    if (i < 0) return NULL;
    // Preserve assumed subtitle capability until probing finishes (#552).
    // An explicit manifest exclusion still clears legenda.
    if (!B->origens || !B->origens[i].ativo || !B->origens[i].legenda) continue;
    pthread_mutex_lock(&B->m);
    B->consultados++;
    pthread_mutex_unlock(&B->m);
    F.B = B; F.i = i;
    buscarUmAddon(&F);
  }
}

static unsigned relogioMs(void) {
  struct timespec t;
  clock_gettime(CLOCK_MONOTONIC, &t);
  return (unsigned)(t.tv_sec * 1000u + t.tv_nsec / 1000000u);
}

// HASH DO OPENSUBTITLES PELA REDE (#201): dois Range de 64 KiB, comeco e fim.
// So 206 com o trecho inteiro vale — servidor que ignora o Range devolve o
// comeco do arquivo com 200, e somar isso como "o fim" daria um hash errado,
// pior que nenhum (o addon casaria a legenda de OUTRO arquivo).
static int medirHash(const char *url, unsigned long long tam, char out[17],
                     char *motivo, size_t nMotivo) {
  long n1 = 0, n2 = 0;
  int st1 = 0, st2 = 0, e1 = 0, e2 = 0, ok = 0, tent = 0;
  char *a, *b = NULL;
  unsigned inicio = relogioMs();
  a = rede_baixar_trecho_st(url, 6, 0, LEGEXTRAS_BLOCO - 1, &n1, &st1, &e1, NULL, 0);
  if (a && st1 == 206 && n1 == LEGEXTRAS_BLOCO) {
    // Seek frio no debrid: ate 8 s e UMA nova tentativa, mas os dois Range
    // juntos conservam o teto anterior de 12 s. O addon ainda precisa responder
    // antes dos 30 s da selecao automatica; hash e opcional, legenda nao.
    while (!b && tent < 2) {
      unsigned gasto = relogioMs() - inicio;
      int segundos;
      if (gasto >= 12000u) break;
      segundos = (int)((12000u - gasto) / 1000u);
      if (!segundos) break;
      if (segundos > 8) segundos = 8;
      tent++;
      b = rede_baixar_trecho_st(url, segundos, (long long)(tam - LEGEXTRAS_BLOCO), (long long)(tam - 1),
                                &n2, &st2, &e2, NULL, 0);
    }
  }
  if (b && st2 == 206 && n2 == LEGEXTRAS_BLOCO)
    ok = legextras_hash((const unsigned char *)a, (size_t)n1, (const unsigned char *)b,
                        (size_t)n2, tam, out);
  // So numeros: nunca o URL (leva o token do debrid).
  snprintf(motivo, nMotivo, "%s st1=%d n1=%ld e1=%d st2=%d n2=%ld e2=%d tent=%d",
           ok ? "measured" : !a ? "first range failed" : st1 != 206 ? "first range not 206"
           : n1 != LEGEXTRAS_BLOCO ? "first range short" : !b ? "tail range failed"
           : st2 != 206 ? "tail range not 206" : "tail range short",
           st1, n1, e1, st2, n2, e2, tent);
  free(a); free(b);
  return ok;
}

// Prepara o segmento de extras de uma busca, com o hash quando da para
// medir. Roda no fio da busca, antes dos addons: o hash custa dois pedidos
// curtos (ate 12 s no total, incluindo retry) e o resultado vale para todos eles.
static void prepararExtras(LegBusca *B) {
  LegExtras e;
  char hash[20] = "", nome[256];
  const char *motivo = "no source";
  char motivoMedido[160];
  pthread_mutex_lock(&legTrava);
  e = legExt;
  pthread_mutex_unlock(&legTrava);
  B->extras[0] = 0;
  if (!nv_perfil_fonte_atual(B->sessao) || !e.id[0] || strcmp(e.id, B->id)) return;
  snprintf(nome, sizeof nome, "%s", e.arquivo);
  if (!nome[0]) legextras_nome_da_url(e.video, nome, sizeof nome);
  if (e.hash[0]) { snprintf(hash, sizeof hash, "%s", e.hash); motivo = "from the addon"; }
  else if (!e.video[0] || !legextras_url_remota(e.video)) motivo = "local or P2P";
  else if (e.exigeCab) motivo = "source needs headers";
  else if (e.tamanho < 2ull * LEGEXTRAS_BLOCO) motivo = "no exact size";
  else {
    int cache;
    pthread_mutex_lock(&legTrava);
    cache = hashMedido[0] && hashTam == e.tamanho && !strcmp(hashDeUrl, e.video);
    if (cache) snprintf(hash, sizeof hash, "%s", hashMedido);
    pthread_mutex_unlock(&legTrava);
    if (cache) motivo = "measured (cached)";
    else {
      int ok = medirHash(e.video, e.tamanho, hash, motivoMedido, sizeof motivoMedido);
      motivo = motivoMedido;
      if (ok && nv_perfil_fonte_travar(B->sessao)) {
      pthread_mutex_lock(&legTrava);
      snprintf(hashDeUrl, sizeof hashDeUrl, "%s", e.video);
      snprintf(hashMedido, sizeof hashMedido, "%s", hash);
      hashTam = e.tamanho;
      pthread_mutex_unlock(&legTrava);
      nv_perfil_sessao_destravar();
      }
    }
  }
  if (legextras_segmento(B->extras, sizeof B->extras, nome, e.tamanho, hash) < 0)
    legextras_segmento(B->extras, sizeof B->extras, NULL, e.tamanho, hash);   // nome enorme: sem ele
  // Sem valores no log: nome de arquivo e hash identificam o que a pessoa ve.
  printf("[legendas] extras: nome=%d tamanho=%d hash=%d (%s)\n", nome[0] != 0,
         e.tamanho != 0, hash[0] != 0, motivo);
  fflush(stdout);
}

// Todos os addons aceitos precisam iniciar antes do prazo da selecao
// automatica: 32 pedidos lentos nao podem esconder o 33o por 30 s.
#define LEG_FIOS ADD_MAX
static void *buscarLegendas(void *u) {
  (void)u;
  for (;;) {
    LegBusca B;
    LegFio fio[LEG_FIOS]; // uma busca de legendas por vez
    pthread_t th[LEG_FIOS];
    unsigned t0 = relogioMs();
    int i, nFios = 0;

    memset(&B, 0, sizeof B);
    pthread_mutex_init(&B.m, NULL);
    pthread_mutex_lock(&legTrava);
    if (legParar || !legId[0]) { fioLegVivo = 0; pthread_mutex_unlock(&legTrava); pthread_mutex_destroy(&B.m); return NULL; }
    snprintf(B.id, sizeof B.id, "%s", legId);
    snprintf(B.tipo, sizeof B.tipo, "%s", legTipo);
    B.geracao = legGeracao; B.sessao = legSessao;
    B.manter = legManter;
    int (*srv)(const char *, Legenda *, int, char *, size_t) = legServidor;
    int (*srvUrl)(const char *) = legServidorUrl;
    pthread_mutex_unlock(&legTrava);
    // Server URLs must not enter the addon hash/extras path.
    if (!srv) prepararExtras(&B);
    episodioPedido(B.id, &B.temporada, &B.episodio);
    B.nGrupos = gruposIdioma(B.grupos);
    for (i = 0; i < B.nGrupos; i++) {
      snprintf(B.gruposTexto[i], sizeof B.gruposTexto[i], "%s", B.grupos[i]);
      B.grupos[i] = B.gruposTexto[i];
    }
    LegExtras selected;
    pthread_mutex_lock(&legTrava); selected = legExt; pthread_mutex_unlock(&legTrava);
    int ehSrvUrl = srv && !strcmp(selected.id, B.id) && selected.video[0] &&
                   (!srvUrl || srvUrl(selected.video));
    Legenda *server = ehSrvUrl ? calloc(LEG_MAX, sizeof *server) : NULL;
    char serverId[64] = "";
    int ns = server ? srv(selected.video, server, LEG_MAX, serverId, sizeof serverId) : -1;
    if (ns >= 0) {
      B.extras[0] = 0;
      if (serverId[0]) snprintf(B.id, sizeof B.id, "%s", serverId);
      else if (jfid_e(B.id)) B.id[0] = 0;
      episodioPedido(B.id, &B.temporada, &B.episodio);
      int current = nv_perfil_fonte_travar(B.sessao);
      pthread_mutex_lock(&legTrava);
      if (current && B.geracao == legGeracao && !legParar) legSubstituirLista(server, ns);
      pthread_mutex_unlock(&legTrava);
      if (current) nv_perfil_sessao_destravar();
      B.manter = 1;
    }
    free(server);
    if (srv && ns < 0 && !jfid_e(B.id)) prepararExtras(&B);
    // Addon de legendas tambem casa pelo IMDb. Os extras acima ja sairam pelo id
    // do item; daqui em diante B.id so monta o pedido.
    if (idtt_externo(B.id)) {
      char tt[ARM_ALT_TAM];
      if (idtt_stream(B.id, B.tipo, idtt_chave(), tt, sizeof tt) > 0) snprintf(B.id, sizeof B.id, "%s", tt);
    }
    B.origens = B.id[0] && !jfid_e(B.id) ? capturarPedidos(B.sessao, &B.nLotes, NULL) : NULL;
    B.lotes = calloc((size_t)(B.nLotes > 0 ? B.nLotes : 1), sizeof *B.lotes);
    if (!B.lotes) printf("[legendas] candidatos: memoria indisponivel\n");

    // A lista ja elimina duplicatas. Cobrir todos os addons permite que o
    // ultimo responda mesmo quando os anteriores ocupam todo o teto de rede.
    for (i = 0; B.lotes && i < B.nLotes && i < LEG_FIOS; i++) {
      fio[i].B = &B;
      if (pthread_create(&th[i], NULL, legFioPuxa, &fio[i]) == 0) nFios++;
      else { legFioPuxa(&fio[i]); break; }   // sem fio novo: drena a fila aqui mesmo
    }
    for (i = 0; i < nFios; i++) pthread_join(th[i], NULL);

    // Publicacao final inclui tambem as reservas.
    if (B.manter && B.lotes) publicarLegendas(&B, 1);
    free(B.lotes); free(B.origens);
    pthread_mutex_destroy(&B.m);
    pthread_mutex_lock(&legTrava);
    if (legParar) { fioLegVivo = 0; pthread_mutex_unlock(&legTrava); return NULL; }
    if (B.geracao != legGeracao || !nv_perfil_fonte_atual(B.sessao)) { pthread_mutex_unlock(&legTrava); continue; }
    fioLegVivo = 0;
    legManter = 0;
    legNovas = 0;
    i = nLegs;
    pthread_mutex_unlock(&legTrava);
    printf("[legendas] concluida: %d (%d addon(s) em paralelo, %u ms)\n", i, B.consultados,
           relogioMs() - t0);
    fflush(stdout);
    return NULL;
  }
}


// ------------------------------------------------------------ lista e sonda

int addons_ativo(int i)   { return (i >= 0 && i < nAddon) ? addon[i].ativo : 0; }

// --- quarentena de 24 h (Farol #17, farolacao_addon.h) -------------------------
// O prazo mora em addonstats; aqui so a ponte entre o indice da lista e a chave
// de estatistica, e o que a tela de add-ons le.
int addons_chave_estatistica(int i, char chave[32]) {
  if (!chave) return 0;
  chave[0] = 0;
  pthread_mutex_lock(&addonTrava);
  int ok = i >= 0 && i < nAddon;
  if (ok) chaveEstatistica(addon[i].base, 0, chave);
  pthread_mutex_unlock(&addonTrava);
  return ok;
}
int addons_isolado_s(int i) {
  char chave[32];
  // Sem quarentena viva nao ha o que casar, e a chave e o hash da URL inteira:
  // a folha de Fontes pergunta isto de cada add-on todo quadro.
  if (!addonstats_isolados_n()) return 0;
  return addons_chave_estatistica(i, chave) ? addonstats_isolado_s(chave) : 0;
}
// "De lado ate amanha" quando em quarentena; "" fora dela.
const char *addons_estado_texto(int i) {
  return addons_isolado_s(i) > 0 ? i18n(FT_ADDON_DE_LADO) : "";
}
// Add-ons ligados que fornecem fontes e NAO estao de lado: o que sobra para
// tocar. A politica nunca isola o ultimo.
int addons_fontes_vivas_n(void) {
  int k = 0;
  for (int i = 0; ; i++) {
    char chave[32];
    int ativo, fonte;
    pthread_mutex_lock(&addonTrava);
    int fim = i >= nAddon;
    ativo = !fim && addon[i].ativo; fonte = !fim && addon[i].fonte;
    if (!fim) chaveEstatistica(addon[i].base, 0, chave);
    pthread_mutex_unlock(&addonTrava);
    if (fim) break;
    if (ativo && fonte && !addonstats_isolado_s(chave)) k++;
  }
  return k;
}
// As chaves de todos os add-ons ligados que fornecem fontes, de lado ou nao:
// a guarda do ultimo (addonstats_isolar_guarda) desconta a quarentena sob a
// trava dela, sem a janela entre contar e isolar.
int addons_fontes_chaves(char (*chaves)[32], int max) {
  int k = 0;
  if (!chaves || max <= 0) return 0;
  pthread_mutex_lock(&addonTrava);
  for (int i = 0; i < nAddon && k < max; i++)
    if (addon[i].ativo && addon[i].fonte) chaveEstatistica(addon[i].base, 0, chaves[k++]);
  pthread_mutex_unlock(&addonTrava);
  return k;
}
// O add-on de fontes que mais segura a lista (mudo seguido ou lento) e ainda
// nao esta de lado; -1 quando nenhum merece. Mais mudo primeiro, depois o mais lento.
int addons_lento_isolavel(void) {
  int melhor = -1;
  unsigned long ponto = 0;
  for (int i = 0; ; i++) {
    char chave[32];
    int ativo, fonte;
    pthread_mutex_lock(&addonTrava);
    int fim = i >= nAddon;
    ativo = !fim && addon[i].ativo; fonte = !fim && addon[i].fonte;
    if (!fim) chaveEstatistica(addon[i].base, 0, chave);
    pthread_mutex_unlock(&addonTrava);
    if (fim) break;
    if (!ativo || !fonte || addonstats_isolado_s(chave)) continue;
    int mudo = addonstats_mudo_seguidas(chave);
    if (!(mudo >= ADDONSTATS_MUDO_IGNORA || naoSegura(chave))) continue;
    unsigned long v = (unsigned long)mudo * 1000000UL + addonstats_mediana(chave) + 1;
    if (v > ponto) { ponto = v; melhor = i; }
  }
  return melhor;
}

// O PREDICADO UNICO DE "ESTE ADDON FOI DESLIGADO NA CONTA". Todo pedido a um
// addon por BASE (catalogo, busca, "ver tudo", guia, meta) passa por aqui. O
// log do dono (D1 58666) mostrou "Minha TV: desligado na conta" e, depois de um
// OK, a TV pedindo e esperando 20 s o minhatv: desligar so tirava a fileira.
// Base que nenhum addon da lista reclama (portal Stalker, Cinemeta, addon
// removido) NAO e desligada.
int addons_base_desligada(const char *base) {
  char alvo[NV_ADDON_URL_MAX], mine[NV_ADDON_URL_MAX];
  int i;
  if (!base || !*base) return 0;
  baseNormalizada(base, alvo, sizeof alvo);
  for (i = 0; i < nAddon; i++) {
    baseNormalizada(addon[i].base, mine, sizeof mine);
    if (!strcmp(mine, alvo)) return !addon[i].ativo;
  }
  return 0;
}
int addons_sondado(int i) { return (i >= 0 && i < nAddon) ? addon[i].sondado : 0; }
int addons_catalogos_canal(int i, AddCatCanal *saida, int max) {
  int k;
  if (i < 0 || i >= nAddon || !addon[i].canalLido) return -1;
  for (k = 0; k < addon[i].nCanal && k < max; k++) saida[k] = addon[i].canal[k];
  return k;
}
const char *addons_nome(int i) {
  return (i >= 0 && i < nAddon) ? addon[i].nome : "";
}
int addons_fornece(int i, int oque) {
  if (i < 0 || i >= nAddon) return 0;
  if (oque == ADD_CATALOGO) return addon[i].catalogo;
  if (oque == ADD_STREAM)   return addon[i].fonte;
  if (oque == ADD_META)     return addon[i].meta;
  return addon[i].legenda;
}
static int alternarSemTrava(int i) {
  int novo;
  char base[NV_ADDON_URL_MAX];
  addons_lista_travar();
  if (i < 0 || i >= nAddon) { addons_lista_destravar(); return 0; }
  addon[i].ativo = !addon[i].ativo;
  novo = addon[i].ativo;
  snprintf(base, sizeof base, "%s", addon[i].base);   // antes de soltar a trava
  listaMudou();
  // Desligou: o pendente DESTE addon sai do diario — e so dele. Poda por
  // ausencia nao serve aqui: a lista de agora pode ser ainda a de exemplo
  // do pacote, e ela nao pode apagar o diario dos addons da conta.
  if (!novo) wsenvio_podar_addon(base);
  printf("[addons] %s: %s\n", addon[i].nome, novo ? "ligado" : "desligado");
  fflush(stdout);
  return novo;
}

// ACRESCENTA UM ADDON, sem passar por addons_definir_lista.
//
// POR QUE NAO REUSAR addons_definir_lista: ela REFAZ a lista inteira, e com
// isso zera `sondado` e o `id` de manifesto de TODOS os addons — inclusive dos
// que ja estavam sondados e nada tinham a ver com a instalacao. O id do
// manifesto e a chave que as colecoes da conta usam (addons_base_por_id), entao
// perde-lo faz colecao abrir vazia ate a proxima sonda. Ela tambem registra
// "[addons] N vindos da conta", que seria mentira para uma lista que veio do
// guia.
//
// Capacidades nascem SUPOSTAS como na lista da conta: tudo 1, inclusive
// legenda (ver addons_definir_lista). `sondado` em 0 ate a sonda do
// manifesto: ate la uma consulta vazia a mais e melhor que um addon de
// legenda instalado pelo guia nunca ser consultado (#552).
//
// Devolve 1 se entrou, 0 se a lista esta cheia ou o addon ja existe. Comparacao
// por base NORMALIZADA, e nao pela URL crua: "<base>", "<base>/" e
// "<base>/manifest.json" sao o mesmo addon.
static int adicionarSemTrava(const char *nome, const char *urlManifest) {
  char nova[NV_ADDON_URL_MAX];
  if (!urlManifest || !*urlManifest) return 0;
  // Antes de normalizar: o que nao cabe nao entra, nem cortado (addonurl.h).
  // #203: URL grande vira apelido (addonurl.h) em vez de ser recusada.
  { static char ap[NV_ADDON_URL_MAX];   // so o fio principal instala
    if (!nv_addon_url_guardar(nome, urlManifest, ap, sizeof ap)) return 0;
    urlManifest = ap; }
  baseNormalizada(urlManifest, nova, sizeof nova);
  if (!nova[0]) return 0;
  addons_lista_travar();
  if (nAddon >= ADD_MAX) {
    addons_lista_destravar();
    printf("[addons] nao coube: a lista ja tem %d\n", ADD_MAX);
    fflush(stdout);
    return 0;
  }
  if (jaNaLista(nova, nAddon)) {
    printf("[addons] ja instalado\n");
    fflush(stdout);
    addons_lista_destravar();
    return 0;
  }
  memset(&addon[nAddon], 0, sizeof addon[nAddon]);
  snprintf(addon[nAddon].nome, sizeof addon[nAddon].nome, "%s",
           nome && *nome ? nome : nova);
  snprintf(addon[nAddon].base, sizeof addon[nAddon].base, "%s", nova);
  addon[nAddon].fonte = 1;
  addon[nAddon].catalogo = 1;
  addon[nAddon].legenda = 1;
  addon[nAddon].ativo = 1;
  addon[nAddon].sondado = 0;
  addon[nAddon].canalLido = 0; addon[nAddon].nCanal = 0; addon[nAddon].mudoSeg = 0;
  addon[nAddon].tipoCatalogo[0] = 0;
  nAddon++;
  listaMudou();
  // So o host: a base inteira ia para o log aqui, com a chave do addon no
  // caminho (ver rede_url_publica em rede.h).
  { char seg[120];
    printf("[addons] instalado pelo guia: %s (%s)\n",
           addon[nAddon - 1].nome, rede_url_publica(nova, seg, sizeof seg)); }
  fflush(stdout);
  return 1;
}

// SONDA DO MANIFESTO. Ate ela responder, o app assume que todo addon fornece
// tudo — e essa suposicao custa no maximo uma consulta vazia. O manifesto diz a
// verdade, e e o que a tela mostra: sem isso a lista so poderia repetir a
// suposicao, que e o mesmo que nao informar nada.
//
// Roda em fio proprio e UMA vez por lista: sao N viagens, e faze-las no
// arranque atrasaria a primeira tela por addon configurado.
static pthread_t fioSonda;
static _Atomic int sondaViva;

// --- O QUE O RESOURCE "meta" DECLARA (idPrefixes e types) -------------------
//
// Um manifesto Stremio pode dizer PARA QUE IDS cada resource serve, de dois
// jeitos: na raiz ("idPrefixes":["tt"]) ou dentro do resource, como objeto
// ({"name":"meta","types":["anime"],"idPrefixes":["kitsu:"]}). O de dentro
// vence o da raiz. Sem isto o app so sabia que o addon TEM "meta", nunca de
// quais ids — e para decidir a quem perguntar a ficha de "kitsu:41370" e o
// prefixo que responde.

// Valor (posicao do '[' , '{' ou do texto) de `chave` na PROFUNDIDADE 1 de
// [ini,fim): as chaves de dentro de catalogs[]/resources[] nao contam. NULL sem
// ela. `fim` NULL = ate o fim da string.
static const char *chaveNaRaiz(const char *ini, const char *fim, const char *chave) {
  size_t kl = strlen(chave);
  int prof = 0;
  const char *p;
  if (!ini) return NULL;
  if (!fim) fim = ini + strlen(ini);
  for (p = ini; p < fim; p++) {
    if (*p == '"') {
      const char *a = p + 1, *q = a;
      while (q < fim && *q != '"') { if (*q == '\\' && q + 1 < fim) q++; q++; }
      if (prof == 1 && (size_t)(q - a) == kl && !strncmp(a, chave, kl)) {
        const char *v = q + 1;
        while (v < fim && (*v == ' ' || *v == '\t' || *v == '\n' || *v == '\r')) v++;
        if (v < fim && *v == ':') {          // era chave, nao valor de outra
          v++;
          while (v < fim && (*v == ' ' || *v == '\t' || *v == '\n' || *v == '\r')) v++;
          return v < fim ? v : NULL;
        }
      }
      p = q;
    } else if (*p == '{' || *p == '[') prof++;
    else if (*p == '}' || *p == ']') prof--;
  }
  return NULL;
}

// Strings de um array JSON (v aponta para o '['). Devolve quantas copiou.
static int lerStringsDoArray(const char *v, char (*out)[ADD_PREF_TAM], int max) {
  const char *fim, *p;
  int n = 0;
  if (!v || *v != '[') return 0;
  fim = js_fim(v);
  if (!fim) return 0;
  for (p = v + 1; p < fim && n < max; p++) {
    if (*p == '"') {
      size_t k = 0;
      for (p++; p < fim && *p != '"'; p++) {
        if (*p == '\\' && p + 1 < fim) p++;
        if (k + 1 < ADD_PREF_TAM) out[n][k++] = *p;
      }
      out[n][k] = 0;
      if (k) n++;
    }
  }
  return n;
}

static void lerDeclaracao(const char *corpo, const char *resources, const char *recurso,
                           char tipos[64], char pref[ADD_PREF_MAX][ADD_PREF_TAM], int *nPref) {
  char lista[ADD_PREF_MAX][ADD_PREF_TAM];
  char tiposTopo[ADD_PREF_MAX][ADD_PREF_TAM];
  char prefTopo[ADD_PREF_MAX][ADD_PREF_TAM];
  int nT, nPT, n, k;
  (*nPref) = 0;
  tipos[0] = 0;
  nT  = lerStringsDoArray(chaveNaRaiz(corpo, NULL, "types"), tiposTopo, ADD_PREF_MAX);
  nPT = lerStringsDoArray(chaveNaRaiz(corpo, NULL, "idPrefixes"), prefTopo, ADD_PREF_MAX);
  // Resource declarations override the manifest defaults.
  for (k = 0; k < nPT; k++)
    snprintf(pref[k], ADD_PREF_TAM, "%s", prefTopo[k]);
  (*nPref) = nPT;
  n = nT;
  for (k = 0; k < nT; k++) snprintf(lista[k], ADD_PREF_TAM, "%s", tiposTopo[k]);
  if (resources && *resources == '[') {
    const char *fimR = js_fim(resources), *e;
    e = resources + 1;
    while (fimR && e < fimR) {
      while (e < fimR && (*e == ' ' || *e == ',' || *e == '\n' || *e == '\t' || *e == '\r')) e++;
      if (e >= fimR) break;
      if (*e == '{') {
        const char *fe = js_fim(e);
        char nome[24] = "";
        if (!fe) break;
        js_texto_raiz_em(e, fe, "name", nome, sizeof nome);
        if (!strcasecmp(nome, recurso)) {
          const char *tp = chaveNaRaiz(e, fe, "types");
          const char *pf = chaveNaRaiz(e, fe, "idPrefixes");
          if (tp) n = lerStringsDoArray(tp, lista, ADD_PREF_MAX);
          if (pf) {
            char pr[ADD_PREF_MAX][ADD_PREF_TAM];
            int np = lerStringsDoArray(pf, pr, ADD_PREF_MAX);
            for (k = 0; k < np; k++) snprintf(pref[k], ADD_PREF_TAM, "%s", pr[k]);
            (*nPref) = np;
          }
          break;
        }
        e = fe + 1;
      } else if (*e == '"') {       // Short resource names inherit root declarations.
        for (e++; e < fimR && *e != '"'; e++) if (*e == '\\') e++;
        e++;
      } else e++;
    }
  }
  if (n > 0) {
    size_t o = 0;
    tipos[o++] = '|';
    for (k = 0; k < n; k++) {
      const char *t = lista[k];
      for (; *t && o + 2 < 64; t++)
        tipos[o++] = (char)tolower((unsigned char)*t);
      tipos[o++] = '|';
    }
    tipos[o] = 0;
  }
}

// O addon `i` aceita pedir /meta/<tipo>/<id> ?
//   1  = declara meta para esse tipo E esse prefixo de id;
//   0  = nao serve: nao tem "meta", ou declarou tipos/prefixos e este nao esta;
//  -1  = nao da para saber (manifesto ainda nao lido, ou sem idPrefixes) —
//        quem chama decide se vale tentar UMA vez.
// O tipo "" ou NULL nao filtra por tipo.
int addons_aceita_id(int i, const char *tipo, const char *id) {
  int k;
  if (i < 0 || i >= nAddon || !id || !id[0]) return 0;
  if (!addon[i].sondado) return -1;
  if (!addon[i].meta) return 0;
  if (tipo && tipo[0] && addon[i].metaTipos[0]) {
    char marca[40];
    snprintf(marca, sizeof marca, "|%s|", tipo);
    for (k = 0; marca[k]; k++) marca[k] = (char)tolower((unsigned char)marca[k]);
    if (!strstr(addon[i].metaTipos, marca)) return 0;
  }
  if (addon[i].nMetaPref <= 0) return -1;
  for (k = 0; k < addon[i].nMetaPref; k++) {
    size_t l = strlen(addon[i].metaPref[k]);
    if (l && !strncmp(id, addon[i].metaPref[k], l)) return 1;
  }
  return 0;
}

int addons_watchstate(int i, WsDecl *out) {
  if (!out || i < 0 || i >= nAddon || !addon[i].ativo ||
      (!addon[i].ws.push && !addon[i].ws.pull)) return 0;
  *out = addon[i].ws;
  return 1;
}

// Chamador segura addons_lista_travar(). `resource` e "player" ou "library".
int addons_evento_aceita(int i, const char *resource, const char *tipo, const char *id) {
  const AevRecurso *r;
  if (i < 0 || i >= nAddon || !addon[i].ativo || !resource) return 0;
  if (!strcmp(resource, "player")) r = &addon[i].ae.player;
  else if (!strcmp(resource, "library")) r = &addon[i].ae.library;
  else return 0;
  return aev_decl_aceita(r, tipo, id);
}

static int identidadeDoManifesto(int i, const char *corpo) {
  char id[sizeof addon[i].id];
  if (corpo && js_texto_raiz(corpo, "id", id, sizeof id) && id[0]) {
    snprintf(addon[i].id, sizeof addon[i].id, "%s", id);
    addon[i].identidadeFalhou = 0;
    return 1;
  }
  if (!addon[i].id[0]) addon[i].identidadeFalhou = 1;
  return 0;
}

int addons_identidade_recebida(const char *base, unsigned versao, uint64_t sessao,
                               const char *corpo) {
  int aplicada = 0;
  if (!base || !base[0] || !nv_perfil_fonte_travar(sessao)) return 0;
  pthread_mutex_lock(&addonTrava);
  if (versao == versaoLista)
    for (int i = 0; i < nAddon; i++) if (!strcmp(addon[i].base, base)) {
      identidadeDoManifesto(i, corpo);
      aplicada = 1;
      break;
    }
  pthread_mutex_unlock(&addonTrava);
  nv_perfil_sessao_destravar();
  return aplicada;
}

// O manifesto declara so conteudo AO VIVO? Usado quando "resources" nao da
// para ler: types/catalogos so tv|channel|live|iptv, ou idPrefixes declarados
// que nao casam "tt" (id de filme/serie), marcam um addon de canais — a
// consulta de movie/series e dispensada. Sem declaracao nenhuma fica-se no
// otimista, como antes.
static int tipoVivo(const char *t) {
  return !strcasecmp(t, "tv") || !strcasecmp(t, "channel") ||
         !strcasecmp(t, "channels") || !strcasecmp(t, "live") ||
         !strcasecmp(t, "iptv");
}
static int manifestoSoVivo(const char *corpo, const AddCatCanal *canal, int nCanal) {
  char tipos[ADD_PREF_MAX][ADD_PREF_TAM];
  char pref[ADD_PREF_MAX][ADD_PREF_TAM];
  int n = lerStringsDoArray(chaveNaRaiz(corpo, NULL, "types"), tipos, ADD_PREF_MAX);
  int nP = lerStringsDoArray(chaveNaRaiz(corpo, NULL, "idPrefixes"), pref, ADD_PREF_MAX);
  int k;
  if (n > 0) {
    for (k = 0; k < n; k++) if (!tipoVivo(tipos[k])) return 0;
    return 1;
  }
  if (nCanal > 0) {
    for (k = 0; k < nCanal; k++) if (!tipoVivo(canal[k].tipo)) return 0;
    return 1;
  }
  if (nP > 0) {
    for (k = 0; k < nP; k++) if (!strncmp(pref[k], "tt", 2)) return 0;
    return 1;
  }
  return 0;
}

static void capacidadesDoManifesto(int i, const char *corpo) {
  // chaveNaRaiz, nao strstr: o primeiro "resources" do documento pode estar
  // dentro de uma STRING (description: "resources required..."), dentro de
  // catalogs[]/resources[] ou em outra chave — o strstr pegava esse, o
  // strchr seguinte achava o ':' de outra coisa e o trecho ficava ilegivel.
  // O do FrostView TV (TCL, 23/10): um "resources" assim antes do verdadeiro
  // fazia o addon inteiro cair no ramo "suposto", e um /stream/ 200 sem o
  // recurso virava erro na tela — ele so serve canais.
  const char *r = corpo ? chaveNaRaiz(corpo, NULL, "resources") : NULL;
  int cat = 0, str = 0, leg = 0, met = 0;
  // O ID E O NOME VEM PRIMEIRO, ANTES DE QUALQUER RETORNO CEDO.
  //
  // Estavam no fim da funcao, depois de tres `return` que dependem de
  // "resources" — um campo que o protocolo pede mas que addon real as vezes
  // omite ou escreve de forma que este leitor nao alcanca. Nesse caso o addon
  // ficava PARA SEMPRE sem id, addons_base_por_id devolvia "" e as pastas de
  // colecao da conta abriam sem nenhuma fileira (issue #10). As capacidades
  // seguem sendo suposicao otimista quando o campo nao da para ler, que e o
  // que `sondado` distingue.
  // O "id" DA RAIZ, e nao o primeiro "id" do documento: um manifesto Stremio
  // tem "id" tambem dentro de catalogs[] e de behaviorHints. Ver js_texto_raiz
  // em js.h, que e onde este leitor mora agora — o TMDB precisou do mesmo.
  // O HOST, redigido, ANTES do resto. Sem ele nao da para dizer de onde um
  // addon fala, e "de onde?" e a primeira pergunta quando um addon funciona
  // num aparelho e nao no outro. O caminho fica de fora porque nele viaja
  // credencial — o Xperience embute um JWT ali; ver rede_url_publica em rede.h.
  { char seg[120];
    printf("[addons] %s: de %s\n", addon[i].nome,
           rede_url_publica(addons_base(i), seg, sizeof seg)); }
  if (identidadeDoManifesto(i, corpo))
    printf("[addons] %s: id do manifesto = %s\n", addon[i].nome, addon[i].id);
  // js_texto_raiz, e nao js_texto: exatamente a mesma armadilha que o
  // comentario acima descreve para o "id", repetida na instrucao seguinte. Um
  // manifesto Stremio tem "name" tambem dentro de cada catalogs[], e o leitor
  // solto pega o PRIMEIRO do documento. O Bingecat declara um catalogo chamado
  // "search" e o addon inteiro passava a se chamar "search" — no log, na folha
  // de fileiras dos Ajustes e em qualquer lugar que mostre de onde a fileira
  // veio.
  { char nome[64];
    if (js_texto_raiz(corpo, "name", nome, sizeof nome) && nome[0])
      snprintf(addon[i].nome, sizeof addon[i].nome, "%s", nome); }
  ws_decl_ler(corpo, &addon[i].ws);   // antes dos retornos cedo, como o id
  aev_decl_ler(corpo, &addon[i].ae);  // player/library tambem valem sem os demais recursos
  // CATALOGOS DE CANAL, antes do retorno cedo de "resources": um manifesto
  // sem resources legivel ainda declara catalogs[], e o guia precisa deles.
  { const char *p = js_array(corpo, NULL, "catalogs");
    addon[i].nCanal = 0;
    addon[i].tipoCatalogo[0] = 0;
    while (p && addon[i].nCanal < ADD_CANAL_MAX) {
      const char *f = js_fim(p);
      AddCatCanal c;
      memset(&c, 0, sizeof c);
      js_texto(p, f, "type", c.tipo, sizeof c.tipo);
      js_texto(p, f, "id",   c.id,   sizeof c.id);
      js_texto_raiz_em(p, f, "name", c.nome, sizeof c.nome);
      if (!addon[i].tipoCatalogo[0] && c.tipo[0] &&
          strcasecmp(c.tipo, "movie") && strcasecmp(c.tipo, "series"))
        snprintf(addon[i].tipoCatalogo, sizeof addon[i].tipoCatalogo, "%s", c.tipo);
      if (c.id[0] && (!strcasecmp(c.tipo, "channel") || !strcasecmp(c.tipo, "tv") ||
                      !strcasecmp(c.tipo, "channels") || !strcasecmp(c.tipo, "live") ||
                      !strcasecmp(c.tipo, "iptv")))
        addon[i].canal[addon[i].nCanal++] = c;
      p = js_prox(f);
    }
    addon[i].canalLido = 1; }
  // Sem "resources" na raiz, ou com um valor que nao e array nem objeto: as
  // capacidades ficam a suposicao inicial, `sondado` marca que o manifesto ja
  // respondeu e `capPresumida` separa "suposto" de "declarado" — um /stream/
  // 200 sem o recurso desse addon vale "sem fonte para o titulo", nunca erro.
  // A regra e UMA: ausente ou nao-array/nao-objeto ("resources":0, null, "",
  // true) valem o mesmo "nao da para ler".
  if (!r || (*r != '[' && *r != '{')) {
    addon[i].capPresumida = 1;
    addon[i].soVivo = manifestoSoVivo(corpo, addon[i].canal, addon[i].nCanal);
    __atomic_store_n(&addon[i].sondado, 1, __ATOMIC_RELEASE);
    printf("[addons] %s: manifesto sem \"resources\" legivel; capacidades ficam supostas%s\n",
           addon[i].nome, addon[i].soVivo ? " soVivo=1" : "");
    fflush(stdout);
    return;
  }
  addon[i].capPresumida = 0;
  addon[i].soVivo = 0;
  // chaveNaRaiz ja devolve O VALOR. (Antes se pulava a chave com
  // strchr +11 a partir de um strstr solto — que pegava "resources" dentro
  // de catalogs[] ou de uma string, e o ':' seguinte era de outra chave.)
  // O campo aceita duas formas no protocolo Stremio: lista de strings
  // ("catalog") e lista de objetos ({"name":"stream",...}). Procurar o NOME
  // solto cobre as duas sem escrever dois analisadores.
  //
  // SEM CAIXA (#83): alguns manifestos usam "Stream"/"Catalog". strstr
  // case-sensitive marcava stream=0 e o addon sumia da folha de fontes.
  { const char *fim = js_fim(r);
    if (!fim) fim = corpo + strlen(corpo);
    { size_t n = (size_t)(fim - r);
      char *trecho = malloc(n + 1);
      size_t k;
      if (!trecho) return;
      memcpy(trecho, r, n); trecho[n] = 0;
      for (k = 0; k < n; k++)
        trecho[k] = (char)tolower((unsigned char)trecho[k]);
      cat = strstr(trecho, "catalog")   != NULL;
      str = strstr(trecho, "stream")    != NULL;
      leg = strstr(trecho, "subtitles") != NULL;
      met = strstr(trecho, "\"meta\"") != NULL;
      free(trecho); } }
  lerDeclaracao(corpo, r, "meta", addon[i].metaTipos, addon[i].metaPref, &addon[i].nMetaPref);
  lerDeclaracao(corpo, r, "stream", addon[i].streamTipos, addon[i].streamPref, &addon[i].nStreamPref);
  addon[i].catalogo = cat;
  // Atomico: a descoberta pode republicar o manifesto (addons_manifesto_lido)
  // enquanto um fio da busca le fonte em semStreamSondado.
  __atomic_store_n(&addon[i].fonte, str, __ATOMIC_RELAXED);
  addon[i].legenda  = leg;
  addon[i].meta     = met;
  // Publica DEPOIS das capacidades: quem le sondado com acquire (semStreamSondado,
  // nos fios da busca) ve o fonte certo.
  __atomic_store_n(&addon[i].sondado, 1, __ATOMIC_RELEASE);
  printf("[addons] %s: catalogo=%d stream=%d legenda=%d meta=%d\n",
         addon[i].nome, cat, str, leg, met);
  fflush(stdout);
}

// UNIFICACAO COM O CACHE DE MANIFESTO DA DESCOBERTA (descoberta.c: maniCache).
//
// Antes esta sonda baixava manifest.json por conta propria, sem saber que a
// descoberta (desc_iniciar/desc_repetir) muitas vezes ja tinha acabado de
// baixar o MESMO manifesto na mesma versao de lista — dois GET identicos, as
// vezes na mesma rodada de arranque. `desc_manifesto_cache_obter` primeiro
// evita o download quando a descoberta ja fez o trabalho; `_guardar` no fim
// deixa o corpo disponivel para a descoberta reaproveitar, se ela pedir depois
// (mesma url + mesma addons_versao()).
//
// FIO: continua sendo o fio proprio da sonda (fioSonda). A cache em si e
// protegida por uma trava dentro de descoberta.c (maniTrava).
// Cache calls must stay outside addon locks: discovery takes maniTrava
// before the addon-list lock. No network runs under the cache lock.
typedef struct {
  AddonPedido *origens;
  int n;
  unsigned versao;
  uint64_t sessao;
} PedidoSonda;
int addons_manifesto_recebido(const char *base, unsigned versao, uint64_t sessao,
                              const char *corpo) {
  int aplicada = 0;
  if (!base || !base[0] || !corpo || !nv_perfil_fonte_travar(sessao)) return 0;
  pthread_mutex_lock(&addonTrava);
  if (versao == versaoLista)
    for (int i = 0; i < nAddon; i++) if (!strcmp(addon[i].base, base)) {
      capacidadesDoManifesto(i, corpo);
      aplicada = 1;
      break;
    }
  pthread_mutex_unlock(&addonTrava);
  nv_perfil_sessao_destravar();
  return aplicada;
}

static void *sondar(void *u) {
  PedidoSonda *pedido = u;
  for (int i = 0; i < pedido->n; i++) {
    const AddonPedido *a = &pedido->origens[i];
    char url[NV_ADDON_PEDIDO_MAX], *corpo;
    if (!nv_perfil_fonte_atual(pedido->sessao) || pedido->versao != addons_versao()) break;
    if (a->sondado) continue;
    if (!nv_addon_pedido_coube(a->nome, nv_addon_url(url, sizeof url, a->base, "/manifest.json"), sizeof url)) continue;
    corpo = desc_manifesto_cache_obter(url, pedido->versao);
    if (!corpo) corpo = rede_baixar(url, 12);
    addons_identidade_recebida(a->base, pedido->versao, pedido->sessao, corpo);
    if (corpo && nv_perfil_fonte_travar(pedido->sessao)) {
      int publicar = 0;
      pthread_mutex_lock(&addonTrava);
      addons_lista_travar();
      if (pedido->versao == versaoLista && i < nAddon && !strcmp(a->base, addon[i].base)) {
        capacidadesDoManifesto(i, corpo);
        publicar = 1;
      }
      addons_lista_destravar();
      pthread_mutex_unlock(&addonTrava);
      if (publicar) desc_manifesto_cache_guardar(url, pedido->versao, corpo);
      nv_perfil_sessao_destravar();
    }
    free(corpo);
  }
  free(pedido->origens); free(pedido);
  sondaViva = 0;
  return NULL;
}

void addons_manifesto_lido(int i, const char *corpo) {
  pthread_mutex_lock(&addonTrava);
  addons_lista_travar();
  if (i >= 0 && i < nAddon && corpo && *corpo) capacidadesDoManifesto(i, corpo);
  addons_lista_destravar();
  pthread_mutex_unlock(&addonTrava);
}

// O CAMINHO DA DESCOBERTA. O manifesto e baixado com a lista de um instante
// (rede_baixar, ate 20 s) e o slot pode ter virado OUTRO addon quando a
// resposta chega: a conta trocou ou reordenou a lista durante a viagem. Sem o
// recheck de identidade — o mesmo da sonda, la em sondar() — o manifesto
// atrasado de A gravava a declaracao watch_state e as capacidades de A no
// slot de B, e o fio de envio passava a entregar eventos de reproducao para
// a URL de B, addon que nunca pediu o resource. Resposta que nao e do addon
// do slot agora: descartada.
void addons_manifesto_lido_base(int i, const char *base, const char *destino,
                                unsigned versao, const char *corpo) {
  char atual[NV_ADDON_URL_MAX], identidade[20];
  int atrasado = 0;
  if (!base || !*base) return;
  pthread_mutex_lock(&addonTrava);
  addons_lista_travar();
  baseNormalizada(base, atual, sizeof atual);
  if (i >= 0 && i < nAddon && corpo && *corpo) {
    ws_destino(addon[i].base, sessao_usuario(), perfis_ativo(), identidade);
    if (versao == versaoLista && destino && !strcmp(destino, identidade) &&
        !strcmp(addon[i].base, atual)) capacidadesDoManifesto(i, corpo);
    else atrasado = 1;
  }
  addons_lista_destravar();
  pthread_mutex_unlock(&addonTrava);
  if (atrasado) {
    printf("[addons] manifesto atrasado descartado: o slot %d ja e outro addon\n", i);
    fflush(stdout);
  }
}

void addons_sondar_manifestos(void) {
  if (sondaViva || nAddon <= 0) return;
  PedidoSonda *pedido = calloc(1, sizeof *pedido);
  if (!pedido) return;
  pedido->sessao = nv_perfil_sessao_ler();
  pedido->origens = capturarPedidos(pedido->sessao, &pedido->n, &pedido->versao);
  sondaViva = 1;
  if (pthread_create(&fioSonda, NULL, sondar, pedido) != 0) {
    free(pedido->origens); free(pedido); sondaViva = 0;
  } else pthread_detach(fioSonda);
}

void addons_legendas_reiniciar(void) {
  char id[64], tp[16];
  pthread_mutex_lock(&legTrava);
  snprintf(id, sizeof id, "%s", legId);
  snprintf(tp, sizeof tp, "%s", legTipo);
  // Zerar o alvo e o que desarma a guarda de "mesmo pedido" logo abaixo; a
  // geracao nova faz o fio vivo, se houver, descartar o que ja tinha juntado.
  legId[0] = 0; legTipo[0] = 0;
  legSubstituirLista(NULL, 0);
  legGeracao++;
  pthread_mutex_unlock(&legTrava);
  if (id[0]) addons_buscar_legendas(id, tp[0] ? tp : "movie");
}

static void dispararLegendas(int juntar);

void addons_buscar_legendas(const char *imdb, const char *tipo) {
  int serie, juntar = 0;
  char id[64], tp[16];
  if (!imdb || !*imdb) return; // Clear stale lists; worker never sends opaque ids to addons.
  if (usbvideos_e_id(imdb)) {   // O30: nem pergunta; a lista do titulo anterior sai
    pthread_mutex_lock(&legTrava);
    legId[0] = legTipo[0] = 0; legGeracao++; legManter = 0;
    memset(&legExt, 0, sizeof legExt);
    legSubstituirLista(NULL, 0);
    pthread_mutex_unlock(&legTrava);
    return;
  }
  serie = tipo && !strcmp(tipo, "series");
  if (serie && !jfid_e(imdb) && !idbase_tem_episodio(imdb))
    snprintf(id, sizeof id, idbase_e_imdb(imdb) ? "%s:1:1" : "%s:1", imdb);
  else
    snprintf(id, sizeof id, "%s", imdb);
  snprintf(tp, sizeof tp, "%s", serie ? "series" : "movie");

  pthread_mutex_lock(&legTrava);
  if (!strcmp(id, legId) && !strcmp(tp, legTipo) && (fioLegVivo || nLegs > 0)) {
    pthread_mutex_unlock(&legTrava);
    return;
  }
  if (strcmp(id, legExt.id)) memset(&legExt, 0, sizeof legExt);
  snprintf(legId, sizeof legId, "%s", id);
  snprintf(legTipo, sizeof legTipo, "%s", tp);
  legGeracao++; legSessao = nv_perfil_sessao_ler();
  legManter = 0;
  legSubstituirLista(NULL, 0);
  if (fioLegVivo) { pthread_mutex_unlock(&legTrava); return; }
  juntar = fioLegCriado;
  pthread_mutex_unlock(&legTrava);
  dispararLegendas(juntar);
}

// Ver addons.h. Mesmo id normalizado de addons_buscar_legendas, para que os
// extras e a lista falem do MESMO pedido.
void addons_legendas_fonte(const char *imdb, const char *tipo, const char *arquivo,
                           unsigned long long tamanho, const char *hash,
                           const char *urlVideo, int exigeCabecalhos) {
  int serie, juntar, manter;
  char id[64], tp[16];
  LegExtras novo;
  if (!imdb || !*imdb || usbvideos_e_id(imdb)) return;
  serie = tipo && !strcmp(tipo, "series");
  if (serie && !jfid_e(imdb) && !idbase_tem_episodio(imdb))
    snprintf(id, sizeof id, idbase_e_imdb(imdb) ? "%s:1:1" : "%s:1", imdb);
  else
    snprintf(id, sizeof id, "%s", imdb);
  snprintf(tp, sizeof tp, "%s", serie ? "series" : "movie");
  memset(&novo, 0, sizeof novo);
  snprintf(novo.id, sizeof novo.id, "%s", id);
  snprintf(novo.arquivo, sizeof novo.arquivo, "%s", arquivo ? arquivo : "");
  novo.tamanho = tamanho;
  snprintf(novo.hash, sizeof novo.hash, "%s", hash ? hash : "");
  snprintf(novo.video, sizeof novo.video, "%s", urlVideo ? urlVideo : "");
  novo.exigeCab = exigeCabecalhos != 0;
  int (*srv)(const char *, Legenda *, int, char *, size_t);
  int (*srvUrl)(const char *);
  pthread_mutex_lock(&legTrava);
  srv = legServidor;
  srvUrl = legServidorUrl;
  pthread_mutex_unlock(&legTrava);
  int servidor = srv && srvUrl && novo.video[0] && srvUrl(novo.video);
  // Nada que um addon possa usar: o pedido sem extras ja e o que esta feito.
  if (!servidor && !novo.arquivo[0] && !novo.tamanho && !novo.hash[0] &&
      !legextras_url_remota(novo.video)) return;

  pthread_mutex_lock(&legTrava);
  if (!memcmp(&novo, &legExt, sizeof novo) && !strcmp(id, legId) && !strcmp(tp, legTipo)) {
    pthread_mutex_unlock(&legTrava);
    return;
  }
  legExt = novo;
  // Mesmo titulo: preserva as reservas, mesmo se a primeira busca ainda roda.
  // Personal-server sources clear pre-fetched addon subtitles so auto-select
  // waits for in-folder server subtitles first.
  manter = !servidor && !strcmp(id, legId) && !strcmp(tp, legTipo);
  snprintf(legId, sizeof legId, "%s", id);
  snprintf(legTipo, sizeof legTipo, "%s", tp);
  legGeracao++; legSessao = nv_perfil_sessao_ler();
  legManter = manter;
  legNovas = 0;
  if (!manter) legSubstituirLista(NULL, 0);
  else {
    // O arquivo anterior deixa de valer ja na troca, mesmo se a nova
    // consulta falhar ou o prazo vencer antes da primeira resposta.
    int mudou = 0;
    for (int i = 0; i < nLegs; i++) {
      mudou |= legs[i].comExtras;
      legs[i].comExtras = 0;
    }
    if (mudou) legVersao++;
  }
  printf("[legendas] fonte conhecida: refazendo a busca com extras%s\n",
         manter ? " (preserva reservas)" : "");
  fflush(stdout);
  if (fioLegVivo) { pthread_mutex_unlock(&legTrava); return; }
  juntar = fioLegCriado;
  pthread_mutex_unlock(&legTrava);
  dispararLegendas(juntar);
}

// So a thread da UI solicita uma nova busca, como em addons_legendas_fonte.
// O worker publica por geracao e soma os resultados sem mover os indices.
int addons_legendas_busca_manual(int pedir) {
#ifdef NV_PLAYER_DEBUG
  if (getenv("NUVIO_TESTE_LEGENDAS")) return 1;
#endif
  pthread_mutex_lock(&legTrava);
  int estado = !legId[0] || legParar || !nv_perfil_fonte_atual(legSessao) ? 0 :
               fioLegVivo ? 2 : 1;
  int juntar = fioLegCriado;
  if (pedir && estado == 1) {
    legGeracao++;
    legManter = 1;
  }
  pthread_mutex_unlock(&legTrava);
  if (pedir && estado == 1) {
    dispararLegendas(juntar);
    return addons_legendas_busca_manual(0);
  }
  return estado;
}

static void dispararLegendas(int juntar) {
  if (juntar) pthread_join(fioLeg, NULL);
  pthread_mutex_lock(&legTrava);
  fioLegCriado = 0;
  legParar = 0;
  fioLegVivo = 1;
  if (pthread_create(&fioLeg, NULL, buscarLegendas, NULL) != 0) fioLegVivo = 0;
  else fioLegCriado = 1;
  pthread_mutex_unlock(&legTrava);
}

// UM FIO POR ADDON DE FONTE.
//
// MEDIDO NA TV, na sessao do dono: 16,5 s entre abrir o titulo e ter uma fonte
// escolhida (detail_abrir 51098 -> fonte escolhida 67659). Eram consultas em
// SERIE com 25 s de timeout cada; um addon lento atrasa todos os outros, e a
// tela fica com "buscando" o tempo todo.
//
// Os addons sao independentes e `extrair` so escreve no balde que recebe, entao
// cada um le no proprio. A ORDEM e preservada na juncao: ela decide qual fonte
// o automatico ve primeiro, e trocar a ordem trocaria a fonte escolhida.
//
// QUATRO TAMBEM NO TIZEN. Na 1.3.4-rc1 eram 2 la (#72): a hipotese era que
// os fios/Workers travavam o fio principal. Os dados a derrubaram — a causa
// era o decode de imagem, e com ele fora do fio principal a rc1 ficou fluida
// com os mesmos addons. O que sobrou de 2 fios foi o efeito colateral: com
// seis addons e um deles preso nos 25 s, a lista de fontes so fechava na
// terceira rodada ("some streams take a very long time to open, especially
// the first time", rawldon na rc1). O fio de rede passa a vida esperando o
// socket; nao e ele que custa.
// NV_ADD_FIOS por -D: a build de comparacao do #80 (rawldon: "v1.3.4, now
// it's back to freezing") volta a 2 no Tizen para isolar se foi isto.
#ifdef NV_ADD_FIOS
#define ADD_FIOS NV_ADD_FIOS
#elif defined(__EMSCRIPTEN__)
// 2 NO TIZEN (1.3.5): a rc1 (2 fios) foi "lisa" no AU7000 e a 1.3.4 (4 fios,
// junto com o GIF a 3 quadros) voltou a travar (#80). Nao esta provado qual
// dos dois foi; os dois voltam ao valor da rc1 e o longtask do [navegador]
// e quem separa.
#define ADD_FIOS 2
#else
// UM FIO POR ADDON (#221), ate 12. Com 4, a quinta consulta so saia quando um
// dos quatro primeiros soltasse — e um addon mudo segura o fio dele os 12 s
// inteiros. No D1 da 1.7.0 o .tpk tem de 4 a 13 addons de fonte por consulta;
// com fila, o addon rapido instalado por ultimo esperava o lento da frente.
// O fio passa a vida esperando socket (ver acima): doze nao custam CPU.
#define ADD_FIOS 12
#endif

typedef struct {
  int    idx;                 // qual addon
  Stream *achados;
  int    n;
  int    respondeu;           // 1 = veio corpo (mesmo com 0 fontes)
  unsigned ms;                // do disparo da consulta ate a resposta (addonstats)
  int falhaVod;               // 0 sem sinal HTTP, 4xx/5xx, -1 resposta inconclusiva
  int recusaVod;              // qualquer id recusou ou pediu pausa, ate em causas mistas
  int semPedido;              // o IMDb do titulo nao veio: o addon nem foi perguntado
} BaldeFonte;

// SO DE LEGENDA (ou catalogo) SEGUNDO A SONDA (TCL do dono, 09/10). Quem vem da
// conta entra com fonte=1 ate sondar() ler o manifesto, que pode chegar com a
// busca ja no ar: o OpenSubtitles v3 recebia /stream/ na 1a rodada e na
// segunda chance, tomava 404 e a folha dizia que ele "nao respondeu". So
// LEITURA dos campos que a sonda publica: o balde dele sai da segunda chance e
// do resumo (nao conta como consultado, mudo nem vazio).
// O QUE A ULTIMA BUSCA REAL VIU, para a folha de fontes vazia dizer a causa
// (B6/#107 e D5). A folha so dizia "Nenhuma fonte direta disponivel", e tres
// situacoes diferentes davam essa mesma frase:
//   - id 1504 (#107): 4 addons de fonte consultados, os 4 responderam
//     {"streams":[]} (14 bytes) — o titulo nao existe neles;
//   - id 1220 (rel. 22 §2): a conta tem 2 addons e NENHUM declara stream — nao
//     havia a quem perguntar;
//   - addon fora do ar (FrostView com 408, 18/09): "sem resposta".
// Cada uma pede uma acao diferente de quem esta no sofa (esperar, instalar
// um addon, recarregar), e a frase unica nao dizia qual.
//
// Escrito pelo fio de `buscar` ANTES do atomic_store de `estado`, lido pela UI
// depois de ver o estado mudar: a mesma ordem que ja publica `resultado`.
// `valido` = 0 quando a lista veio do cache/prefetch (nao se sabe quem
// respondeu) — ai a folha cai na frase generica.
typedef struct {
  int valido;
  int instalados, comFonte, ligadosComFonte;   // da lista
  int consultados, responderam, semResposta, comFontes;   // da consulta
  int falhasVod, causaVod;    // causa comum das falhas comprovadas, sem URL nem corpo
  unsigned versao;           // uma nova lista invalida o diagnostico da anterior
  uint64_t sessao;
  int extraConsultada, extraIncompleta;
  char mudo[64], vazio[64];   // um nome de exemplo de cada, para o singular
} Resumo;
static Resumo resumo;
static void invalidarResumo(void) { resumo.valido = 0; }

// UMA CONSULTA INTEIRA, com tudo que os fios dela compartilham. Era um punhado
// de estaticos (baldes, proxBalde, alvoId, alvoTipo), o que amarrava o modulo
// a UMA consulta por vez: o prefetch dos vizinhos do guia (fontecache.c)
// precisa consultar sem tocar no alvo da busca real, entao o estado passou a
// viajar aqui e cada consulta tem o seu. A trava e por consulta tambem: duas
// consultas ao mesmo tempo nao disputam nada.
typedef struct {
  const char *id, *tipo;
  BaldeFonte *baldes;
  int nBaldes, proxBalde;
  int (*cancelado)(void *);   // NULL = nunca cancela
  void *ctx;
  int timeout;                // seconds per addon round, shared by type fallbacks
  int progresso;              // 1 = a busca real que publica aos poucos (#221)
  int rodada;                 // 0/1 = primeira, 2 = segunda chance
  Uint32 inicio;              // SDL_GetTicks do disparo, para o log por addon
  AddonPedido *origens;
  int nOrigens;
  unsigned versao;
  uint64_t sessao;
  int congelada;             // immutable provider capabilities captured on the UI thread
  int vizinho;               // uma unica consulta do tipo publicado pelo guia
  pthread_mutex_t trava;
  struct ArmFontes *arm;      // ids do mesmo titulo em outros sites (streamIdsExtras)
} Consulta;

// O MESMO EPISODIO COM OUTRO ID (armids.h). Em anime cada id acha fontes que o
// outro nao acha: o Torrentio responde "kitsu:41370:5" com os lancamentos de
// numeracao absoluta (fansubs, pacotes) e "tt9335498:1:5" com os de temporada;
// addon so de "tt" nao responde nada a um "kitsu:", e addon so de anime nada a
// um "tt". Um addon que declara no "stream" idPrefixes de outra familia de ids
// tambem e perguntado por ela, e as listas se somam sem repetir fonte. A
// consulta ao ARM e UMA por busca, feita pelo primeiro fio que precisar.
struct ArmFontes {
  pthread_mutex_t trava;
  int feito, n;
  char alt[ARM_COLS + 1][ARM_ALT_TAM];
  // Item de catalogo com id do TMDB/TVDB: o "tt" do mesmo titulo (idtt.h).
  int ttFeito, ttRes;
  Uint32 ttQuando;
  char tt[ARM_ALT_TAM];
};

// O "tt" do titulo da consulta, resolvido uma vez para todos os addons. "" sem
// traducao; `*falhou` = 1 quando nao deu para saber. A falha vale 5 s: os fios
// que esperavam nao repetem o prazo, e a segunda tentativa pergunta de novo.
static int consultaCancelada(const Consulta *c);
static int pararTraducao(void *u) { return consultaCancelada(u); }
extern RedePararEstado rede_parar_trocar(int (*parar)(void *), void *usuario) __attribute__((weak));
static const char *ttDaConsulta(Consulta *c, int *falhou) {
  struct ArmFontes *arm = c->arm;
  *falhou = 0;
  if (!arm || !idtt_externo(c->id)) return "";
  pthread_mutex_lock(&arm->trava);
  if (!arm->ttFeito || (arm->ttRes < 0 && SDL_GetTicks() - arm->ttQuando > 5000u)) {
    RedePararEstado anterior = {0};
    // Fechar o titulo tambem solta quem espera o TMDB.
    if (rede_parar_trocar) anterior = rede_parar_trocar(pararTraducao, c);
    arm->ttRes = idtt_stream(c->id, c->tipo, idtt_chave(), arm->tt, sizeof arm->tt);
    if (anterior.instalado) rede_parar_trocar(anterior.parar, anterior.usuario);
    arm->ttFeito = 1;
    arm->ttQuando = SDL_GetTicks();
    printf("[addons] id do catalogo %s: %s\n", c->id,
           arm->ttRes > 0 ? arm->tt : arm->ttRes < 0 ? "IMDb nao respondeu" : "sem IMDb");
    fflush(stdout);
  }
  *falhou = arm->ttRes < 0;
  pthread_mutex_unlock(&arm->trava);
  return arm->ttRes > 0 ? arm->tt : "";
}

// 1 = o /stream do addon declara este prefixo; 0 = declara outros; -1 = nao disse.
static int streamAceita(const AddonPedido *a, const char *id) {
  int k;
  char longo[IDCANAL_LONGO_MAX + 1];
  if (a->nStreamPref <= 0) return -1;
  id = idcanal_longo(id, longo, sizeof longo);
  for (k = 0; k < a->nStreamPref; k++) {
    size_t l = strlen(a->streamPref[k]);
    if (l && !strncmp(id, a->streamPref[k], l)) return 1;
  }
  return 0;
}

// Query each declared mapped namespace once; ARM returns unique alternate IDs.
// `id` e o da consulta, ou o "tt" dele (ttDaConsulta): o mesmo para todos os addons.
static int streamIdsExtras(Consulta *c, const AddonPedido *a, const char *id, int cobreOriginal,
                           char (*out)[ARM_ALT_TAM]) {
  struct ArmFontes *arm = c->arm;
  int n = 0, k;
  if (!arm || a->nStreamPref <= 0) return 0;

  // Avoid ARM when the addon accepts only the original namespace.
  { int precisa = 0;
    // Quem ja foi perguntado pelo id do TMDB/TVDB nao recebe tambem o "tt".
    if ((!cobreOriginal || (!idbase_e_imdb(id) && !idtt_externo(id))) && streamAceita(a, "tt1") == 1) precisa = 1;
    for (k = 0; k < ARM_COLS && !precisa; k++) {
      char amostra[32];
      if (cobreOriginal && !strncmp(id, arm_prefixo(k), strlen(arm_prefixo(k)))) continue;
      snprintf(amostra, sizeof amostra, "%s1", arm_prefixo(k));
      if (streamAceita(a, amostra) == 1) precisa = 1;
    }
    if (!precisa) return 0; }
  // O ARM e perguntado UMA vez por busca, e nao traduz "tmdb:"/"tvdb:". Um addon
  // que aceita o id do catalogo chega aqui com ele: sem isto a resposta vazia
  // ficava guardada, e os outros perdiam o "kitsu:"/"mal:" do mesmo episodio.
  if (idtt_externo(id)) {
    int falhou = 0;
    id = ttDaConsulta(c, &falhou);
    if (!id[0]) return 0;
  }
  pthread_mutex_lock(&arm->trava);
  if (!arm->feito) {
    arm->feito = 1;
    arm->n = arm_ids_stream(id, c->tipo, arm->alt, ARM_COLS + 1);
    if (arm->n > 0) {
      printf("[addons] ARM: %d ids do mesmo titulo para as fontes\n", arm->n);
      fflush(stdout);
    }
  }
  pthread_mutex_unlock(&arm->trava);
  for (k = 0; k < arm->n && n < ARM_COLS + 1; k++) {
    if (!strcmp(id, arm->alt[k]) || streamAceita(a, arm->alt[k]) != 1) continue;
    snprintf(out[n++], ARM_ALT_TAM, "%s", arm->alt[k]);
  }
  return n;
}

// A mesma fonte vinda pelos dois ids. Mesma URL; mesmo torrent (infoHash +
// arquivo); ou, quando a fonte ja vem com URL (AIOStreams/MediaFusion com
// debrid: a URL de playback leva o pedido dentro e muda com o id), o mesmo
// hashTorrent, ou o mesmo nome de arquivo com o mesmo videoSize.
static int mesmaFonte(const Stream *x, const Stream *y) {
  if (stream_nzb_pendente(x) != stream_nzb_pendente(y)) return 0;
  if (x->url[0] && !strcmp(x->url, y->url)) return 1;
  if (x->infoHash[0] && y->infoHash[0])
    return !strcasecmp(x->infoHash, y->infoHash) && x->fileIdx == y->fileIdx;
  if (x->hashTorrent[0] && y->hashTorrent[0] && strcasecmp(x->hashTorrent, y->hashTorrent)) return 0;
  if (x->arquivo[0] && !strcmp(x->arquivo, y->arquivo))
    return x->hashTorrent[0] && y->hashTorrent[0] ? 1
         : x->tamanhoBytes && x->tamanhoBytes == y->tamanhoBytes;
  return 0;
}
static int consultaCancelada(const Consulta *c) {
  return !nv_perfil_fonte_atual(c->sessao) || (c->cancelado && c->cancelado(c->ctx));
}
static int semStreamSondado(const Consulta *c, int i) {
  const AddonPedido *p = &c->origens[i];
  int semStream = p->sondado && !p->fonte;
  if (c->congelada || semStream || !nv_perfil_fonte_travar(c->sessao)) return semStream;
  pthread_mutex_lock(&addonTrava);
  // Accept a late manifest only for the same session and addon instance.
  if (c->versao == versaoLista && i < nAddon && !strcmp(addon[i].base, p->base))
    semStream = addon[i].sondado && !addon[i].fonte;
  pthread_mutex_unlock(&addonTrava);
  nv_perfil_sessao_destravar();
  return semStream;
}

#define ADD_PRAZO_VOD_S 30   // 1a rodada de filme/serie; a 2a soma mais 30 = 60 s do oficial
// O QUE A SEGUNDA TENTATIVA DE UM ADD-ON MUDO CUSTA (#202). Medido no D1:
// 396 linhas "sem resposta: segunda tentativa (30 s)" — quem nao respondeu em
// 30 s ganhava mais 30 s, e a busca completa so fechava depois. Quem ja foi
// mudo na ultima busca desta TV tenta de novo por 10 s; mudo as ultimas tres
// vezes nem tenta (addonstats.h). Responder rapido na segunda continua
// possivel para quem so estava frio (AIOStreams, #182): a primeira falha dele
// nao o marca como mudo seguido.
static int semSegunda(const AddonPedido *a) {
  return a->mudoSeg >= 2 || addonstats_segunda_s(a->estatistica, ADD_PRAZO_VOD_S) == 0;
}
static atomic_int fontesHabilitadas = 1;
void addons_habilitar(int ligado) {
  if(atomic_exchange(&fontesHabilitadas,ligado!=0)!=(ligado!=0)) {
    addons_lista_travar();listaMudou();
  }
}
static int aceitaStream(const AddonPedido *p, const char *tipo, const char *id) {
  if (!atomic_load(&fontesHabilitadas) || !p->ativo || !p->fonte) return 0;
  // Capacidades so PRESUMIDAS: a consulta continua otimista, EXCETO quando o
  // manifesto declara positivamente so conteudo ao vivo (soVivo) — o
  // FrostView TV, um addon de canais, respondia 200 sem o recurso e virava
  // "stream query failed" na tela (TCL, 23/10).
  if (p->capPresumida && p->soVivo && tipo &&
      (!strcmp(tipo, "movie") || !strcmp(tipo, "series"))) return 0;
  if (p->streamTipos[0]) {
    char marca[40];
    snprintf(marca, sizeof marca, "|%s|", tipo);
    if (!strstr(p->streamTipos, marca)) {
      if (!nv_tipo_canal(tipo)) return 0;
      const char *tipos[] = {p->tipoCanal, "tv", "channel", "channels", "live", "iptv"};
      int aceita = 0;
      for (unsigned k = 0; k < sizeof tipos / sizeof *tipos; k++) {
        if (!tipos[k][0]) continue;
        snprintf(marca, sizeof marca, "|%s|", tipos[k]);
        if (strstr(p->streamTipos, marca)) { aceita = 1; break; }
      }
      if (!aceita) return 0;
    }
  }
  if (!id || !p->nStreamPref) return 1;
  char longo[IDCANAL_LONGO_MAX + 1];
  id = idcanal_longo(id, longo, sizeof longo);
  for (int k = 0; k < p->nStreamPref; k++)
    if (!strncmp(id, p->streamPref[k], strlen(p->streamPref[k]))) return 1;
  return 0;
}

/* Standalone addon transports have no guide preferences. The guide supplies
 * the per-profile source switch in the application. */
__attribute__((weak)) int guia_fonte_playback_permitida(const char *base) { (void)base; return 1; }
// Keep declared type filtering while admitting IDs that ARM can translate.
static int candidatoStream(const AddonPedido *p, const char *tipo, const char *id) {
  if (!guia_fonte_playback_permitida(p->base)) return 0;
  if (aceitaStream(p, tipo, id)) return 1;
  if (!aceitaStream(p, tipo, NULL) ||
      (strcmp(tipo, "movie") && strcmp(tipo, "series")) ||
      (!idbase_e_imdb(id) && !arm_id_anime(id) && !idtt_externo(id))) return 0;
  if (streamAceita(p, "tt1") == 1) return 1;
  for (int k = 0; k < ARM_COLS; k++) {
    char sample[32];
    snprintf(sample, sizeof sample, "%s1", arm_prefixo(k));
    if (streamAceita(p, sample) == 1) return 1;
  }
  return 0;
}

// Resolve unknown capabilities inside the search worker, never on the UI thread.
// A failed manifest keeps the legacy optimistic stream fallback.
static int resolverStream(Consulta *c, int i) {
  AddonPedido *p = &c->origens[i];
  if (!p->sondado && !c->congelada) {
    char url[NV_ADDON_PEDIDO_MAX];
    char *corpo = NULL;
    if (nv_addon_pedido_coube(p->nome,
          nv_addon_url(url, sizeof url, p->base, "/manifest.json"), sizeof url)) {
      corpo = rede_baixar(url, 12);
      if (corpo) addons_manifesto_recebido(p->base, c->versao, c->sessao, corpo);
      free(corpo);
    }
    if (consultaCancelada(c) || !nv_perfil_fonte_travar(c->sessao)) return 0;
    pthread_mutex_lock(&addonTrava);
    int atual = c->versao == versaoLista && i < nAddon && !strcmp(addon[i].base, p->base);
    int iso = p->isolado;
    if (atual) { copiarPedido(i, p); p->isolado = iso; }
    pthread_mutex_unlock(&addonTrava);
    nv_perfil_sessao_destravar();
    if (!atual) return 0;
  }
  return candidatoStream(p, c->tipo, c->id);
}

static int prazoDoAddon(const Consulta *c, int i) {
  int s = c->timeout > 0 ? c->timeout : 12;
  if (c->rodada == 2) {
    int m = addonstats_segunda_s(c->origens[i].estatistica, s);
    if (m > 0) s = m;
  }
  return s;
}

static int buscaAbortada(void *ctx) { (void)ctx; return atomic_load(&fioAbortar); }
extern RedePararEstado rede_parar_trocar(int (*parar)(void *), void *usuario) __attribute__((weak));

// AIO em pausa por um 429 anterior. Nao inventar status HTTP em RedeMedida
// quando nenhum pedido saiu. So o diagnostico do titulo usa a causa da pausa.
enum { STREAM_EM_PAUSA = -2, VOD_INCONCLUSIVO = -1 };
// Diagnose stream failures without logging provider URLs or payloads.
// `semRecurso` (quando nao NULL) recebe 1 = HTTP ok mas o corpo nao traz o
// array "streams" — resposta valida de quem nao serve esse endpoint, e nao
// uma falha; 0 = veio o array (vazio conta). 4xx/sem corpo: *semRecurso = -1.
static char *baixarStream(const AddonPedido *origin, const char *type, const char *url, int segundos,
                          int *semRecurso, RedeMedida *medida, int principal) {
  int status = 0;
  RedeMedida m = {0};
  int aio=origin->aio;
  if (semRecurso) *semRecurso = -1;
  if (principal && buscaAbortada(NULL)) return NULL;
  char host[256];
  const char *h = strstr(url, "://");
  h = h ? h + 3 : url;
  size_t len = strcspn(h, "/?#");
  const char *at = memchr(h, '@', len);
  if (at) { len -= (size_t)(at + 1 - h); h = at + 1; }
  snprintf(host, sizeof host, "%.*s", (int)len, h);
  const char *headers[]={"User-Agent: AIO-NuvioLegacy",NULL};
  char *corpo=NULL;
  if(aio) {
    if (addonstats_aio_wait(origin->estatistica, type)) {
      if (semRecurso) *semRecurso = STREAM_EM_PAUSA;
      return NULL;
    }
    RedeResposta response={0};
#ifdef __EMSCRIPTEN__
    // WGT's request API rejects buffered headers/redirects; use its existing transport.
    response.corpo=rede_baixar_medido(url,segundos,headers,&m);
    response.status=m.status; response.n_corpo=m.bytes>0?(size_t)m.bytes:0; response.ms=m.ms;
    response.erro=m.limitado?REDE_LIMITE_CORPO:m.status?REDE_OK:REDE_TRANSPORTE;
#else
    RedePedido request={.url=url,.cabecalhos=headers,.prazo_ms=(unsigned)segundos*1000u,.max_bytes=REDE_CORPO_PADRAO,.seguir=1};
    if (principal) request.parar = buscaAbortada;
    rede_pedir(&request,&response);
    m.status=response.status; m.bytes=(long)response.n_corpo; m.ms=response.ms;
#endif
    if (principal && buscaAbortada(NULL)) { rede_resposta_limpar(&response); return NULL; }
    if(!origin->statsSession || nv_perfil_fonte_travar(origin->statsSession)) {
      addonstats_aio_complete(origin->estatistica,type,response.corpo,response.status,response.erro,response.ms,response.retry_after_s);
      if(origin->statsSession) nv_perfil_sessao_destravar();
    }
    if(response.erro==REDE_OK && aio_json_valid(response.corpo)) { corpo=response.corpo; response.corpo=NULL; }
    rede_resposta_limpar(&response);
  } else {
    RedePararEstado anterior = {0};
    if (principal && rede_parar_trocar) anterior = rede_parar_trocar(buscaAbortada, NULL);
    corpo = rede_baixar_medido(url, segundos, NULL, &m);
    if (anterior.instalado) rede_parar_trocar(anterior.parar, anterior.usuario);
    if (principal && buscaAbortada(NULL)) { free(corpo); return NULL; }
  }
  status = m.status;
  if (medida) *medida = m;
  printf("[addons] stream host=%s HTTP %d\n", host, status);
  if (status >= 400) {
    free(corpo); return NULL;
  }
  if (!corpo) {
    return NULL;
  }
  {
    // Só a lista do objeto principal descreve a resposta deste add-on.
    // js_array devolve o primeiro item. [] e [  ] não têm item, mas contam
    // como resposta. A ausência do recurso "streams" é erro de formato.
    if (!js_campo_array_raiz(corpo, "streams")) {
      printf("[addons] stream host=%s HTTP %d (missing streams array)\n", host, status);
      if (semRecurso) *semRecurso = 1;
      free(corpo); return NULL;
    }
    if (semRecurso) *semRecurso = 0;
  }
  return corpo;
}

// Os ids a mais de UM addon (streamIdsExtras) num fio proprio, ao mesmo tempo
// que o pedido pelo id do item: um agregador lento (AIOStreams espera os
// scrapers dele a cada pedido) nao soma os dois tempos, e o que vier pelo id do
// item ja vai para a tela antes. `ac` 1 = o fio escolhe os ids (o ARM pode
// demorar); 0 = `extra[xi..]` ja escolhidos.
typedef struct {
  Consulta *c;
  const AddonPedido *a;
  Uint32 inicio;
  int prazoS, ac, nExtra, xi;
  const char *id;            // o id que o addon recebeu no pedido principal
  char extra[ARM_COLS + 1][ARM_ALT_TAM];
  Stream *l;
  int n, respondeu, falhaVod, falhas, recusaVod;
  _Atomic int parar;
} IdsExtras;
// Cada id alternativo pode ter outro resultado. Uma fonte valida continua
// valendo. Sem fonte, uma mistura de causas nao prova um motivo unico.
static int falhaDaConsulta(int status, int recurso) {
  if (recurso == STREAM_EM_PAUSA) return 429;
  if (status >= 400 && status <= 599) return status;
  return status ? VOD_INCONCLUSIVO : 0;
}
// Um novo pedido identico nao altera a autorizacao e ignora a pausa do 429.
// Os demais provedores e uma nova busca do usuario conservam seu fluxo.
static int semRepetirVod(int causa) {
  return causa == 401 || causa == 403 || causa == 429;
}
static int combinarFalhas(int a, int b) {
  // A pausa vale para o provedor. A causa exibida exige consenso dos ids.
  return a == b ? a : VOD_INCONCLUSIVO;
}
static int arrayDeFontesCompleto(const char *corpo);
// O parser ignora os avisos AIO. Se nao sobrou fonte, um aviso de erro
// nao prova ausencia do titulo. Uma estatistica isolada nao e uma falha.
static int avisoDeErroVod(const char *corpo) {
  for (const char *p = js_raiz_array(js_campo_array_raiz(corpo, "streams")); p && *p == '{'; ) {
    const char *fim = js_fim(p);
    if (!fim || fim <= p) break;
    if (aio_notice(p, fim) == 2) return 1;
    p = js_prox(fim);
  }
  return 0;
}
static void *fioIdsExtras(void *u) {
  IdsExtras *x = u;
  char url[NV_ADDON_PEDIDO_MAX], idX[3 * IDCANAL_LONGO_MAX + 1];
  if (x->ac == 1) { x->nExtra = streamIdsExtras(x->c, x->a, x->id, 1, x->extra); x->xi = 0; }
  for (; x->xi < x->nExtra && !consultaCancelada(x->c); x->xi++) {
    char *cx;
    Stream *ax = NULL;
    int nx, novos = 0, restanteS;
    Uint32 gasto = SDL_GetTicks() - x->inicio;
    if (gasto >= (Uint32)x->prazoS * 1000u) break;
    restanteS = (int)(((Uint32)x->prazoS * 1000u - gasto) / 1000u);
    if (restanteS <= 0) break;
    if (!nv_addon_id(idX, sizeof idX, x->extra[x->xi]) || !idX[0]) continue;
    if (atomic_load(&x->parar)) break;
    RedeMedida medida = {0};
    int recurso = -1;
    cx = nv_addon_pedido_coube(x->a->nome, nv_addon_url(url, sizeof url, x->a->base, "/stream/%s/%s.json",
                                 x->c->tipo, idX), sizeof url)
         ? baixarStream(x->a, x->c->tipo, url, restanteS, &recurso, &medida, x->c->cancelado == cancelarBusca) : NULL;
    if (cx && x->c->congelada && !arrayDeFontesCompleto(cx)) { free(cx); cx = NULL; }
    nx = cx ? stream_extrair(cx, x->a->nome, &ax) : 0;
    if (cx && !nx && (!aio_json_valid(cx) || !arrayDeFontesCompleto(cx))) {
      free(cx); free(ax); cx = NULL;
    }
    if (!cx) {
      int causa = falhaDaConsulta(medida.status, recurso);
      x->falhaVod = x->falhas++ ? combinarFalhas(x->falhaVod, causa) : causa;
      if (semRepetirVod(causa)) x->recusaVod = 1;
      if (causa == 429) break;
      continue;
    }
    if (!nx && avisoDeErroVod(cx)) {
      x->falhaVod = VOD_INCONCLUSIVO;
      x->falhas++;
    }
    x->respondeu = 1;
    free(cx);
    if (nx > 0) {
      Stream *tmp = realloc(x->l, sizeof(Stream) * (size_t)(x->n + nx));
      if (tmp) {
        x->l = tmp;
        for (int j = 0; j < nx; j++) {
          int dup = 0;
          for (int q = 0; q < x->n + novos && !dup; q++) dup = mesmaFonte(&x->l[q], &ax[j]);
          if (!dup) x->l[x->n + novos++] = ax[j];
        }
        x->n += novos;
      }
    }
    free(ax);
    printf("[addons] %s: %d fontes pelo id %s\n", x->a->nome, novos, x->extra[x->xi]);
  }
  return NULL;
}
// Junta ao fim de `*l` (com `*n`) o que o fio trouxe e o pedido do item nao.
// Devolve quantas entraram.
static int idsExtrasJuntar(IdsExtras *x, Stream **l, int *n) {
  int novos = 0;
  if (x->n > 0) {
    Stream *tmp = realloc(*l, sizeof(Stream) * (size_t)(*n + x->n));
    if (tmp) {
      *l = tmp;
      for (int j = 0; j < x->n; j++) {
        int dup = 0;
        for (int q = 0; q < *n && !dup; q++) dup = mesmaFonte(&(*l)[q], &x->l[j]);
        if (!dup) (*l)[*n + novos++] = x->l[j];
      }
      *n += novos;
    }
  }
  free(x->l); x->l = NULL; x->n = 0;
  return novos;
}

static void *fioFontes(void *u) {
  Consulta *c = u;
  for (;;) {
    int meu, i, n, prazoS;
    const AddonPedido *origem;
    char url[NV_ADDON_PEDIDO_MAX], idUrl[3 * IDCANAL_LONGO_MAX + 1], *corpo;
    const char *t1;
    const char *tipos[7];
    int nTipos;
    Stream *achados;
    pthread_mutex_lock(&c->trava);
    if (c->proxBalde >= c->nBaldes) { pthread_mutex_unlock(&c->trava); return NULL; }
    meu = c->proxBalde++;
    pthread_mutex_unlock(&c->trava);
    // Cancelamento entre um addon e outro: o download em curso nao se
    // interrompe (libcurl), mas o proximo nem comeca.
    if (consultaCancelada(c)) continue;
    i = c->baldes[meu].idx; origem = &c->origens[i];
    if (!origem->ativo) continue;   // desligado na conta: nunca consultado
    if (!resolverStream(c, i)) continue;
    if (semStreamSondado(c, i)) continue;   // a sonda terminou depois dos baldes
    // Id que o addon atende. Filme/serie de anime: se o /stream dele declara
    // outros prefixos e nao o do item, vai o MESMO episodio no id que ele fala
    // (streamIdsExtras); sem traducao, o id do item como sempre.
    const char *primario = c->id;
    char extra[ARM_COLS + 1][ARM_ALT_TAM];
    int nExtra = 0, xi = 0, ac = -1;
    int vod = !strcmp(c->tipo, "movie") || !strcmp(c->tipo, "series");
    if (vod) ac = streamAceita(origem, c->id);
    // Titulo com id do TMDB/TVDB: quem nao declara esse id recebe o "tt", e dai
    // em diante e a consulta de um titulo do IMDb.
    if (vod && ac != 1 && idtt_externo(c->id)) {
      int falhou = 0;
      const char *tt = ttDaConsulta(c, &falhou);
      if (consultaCancelada(c)) continue;
      if (tt[0]) { primario = tt; ac = streamAceita(origem, tt); }
      // Sem saber o IMDb nao se diz que o addon "nao tem este titulo".
      else if (falhou && ac == 0) { c->baldes[meu].semPedido = 1; continue; }
    }
    if (ac == 0) {
      nExtra = streamIdsExtras(c, origem, primario, 0, extra);
      if (!nExtra) { c->baldes[meu].respondeu = 1; continue; }
      primario = extra[0]; xi = 1;
    }
    IdsExtras ex;
    pthread_t exFio;
    int exVivo = 0, exUsar = ac == 1 || (ac == 0 && nExtra > 1), publicados = 0;
    // Id codificado como o Nuvio web (nv_addon_id): "tt123:1:2" sai igual.
    { char longo[IDCANAL_LONGO_MAX + 1];   // apelido de canal longo (idcanal.h)
      if (!nv_addon_id(idUrl, sizeof idUrl, idcanal_longo(primario, longo, sizeof longo)) || !idUrl[0]) {
        printf("[addons] %s: stream build error (invalid or oversized ID; request not sent)\n", origem->nome);
        continue;
      } }
    // #588: preserve the clicked type, then the exact catalog type, before
    // legacy channel names. Movie/series requests keep their single type.
    t1 = c->tipo;
    tipos[0] = t1; tipos[1] = origem->tipoCanal;
    tipos[2] = "channel"; tipos[3] = "tv"; tipos[4] = "channels";
    tipos[5] = "live"; tipos[6] = "iptv";
    nTipos = c->vizinho || !strcmp(t1, "movie") || !strcmp(t1, "series") ? 1 : 7;
    // A busca real e o proximo episodio usam os prazos de consultar().
    // A antecipacao de canal tem um unico pedido de FONTECACHE_VIZINHO_S.
    prazoS = prazoDoAddon(c, i);
    RedeMedida medida = {0};
    uint64_t identidade = addonmodo_id(origem->base);
    Uint32 inicioAddon = SDL_GetTicks();
    if (exUsar) {
      memset(&ex, 0, sizeof ex);
      atomic_init(&ex.parar, 0);
      ex.c = c; ex.a = origem; ex.inicio = inicioAddon; ex.prazoS = prazoS; ex.ac = ac; ex.id = primario;
      ex.nExtra = nExtra; ex.xi = xi;
      memcpy(ex.extra, extra, sizeof ex.extra);
      exVivo = pthread_create(&exFio, NULL, fioIdsExtras, &ex) == 0;
    }
    int semRecurso = -1, semRecursoAlt = -1;
    corpo = nv_addon_pedido_coube(origem->nome, nv_addon_url(url, sizeof url, origem->base, "/stream/%s/%s.json",
                                    t1, idUrl), sizeof url) && idUrl[0]
            ? baixarStream(origem, c->tipo, url, prazoS, &semRecurso, &medida, c->cancelado == cancelarBusca) : NULL;
    if (consultaCancelada(c)) {
      if (exVivo) pthread_join(exFio, NULL);
      if (exUsar) free(ex.l);
      free(corpo); break;
    }
    if (exUsar && falhaDaConsulta(medida.status, semRecurso) == 429)
      atomic_store(&ex.parar, 1);
    if (c->congelada && corpo && !arrayDeFontesCompleto(corpo)) { free(corpo); corpo = NULL; }
    achados = NULL; n = 0;
    if (corpo) n = stream_extrair(corpo, origem->nome, &achados);
    // O extrator valida o JSON e retorna zero tanto para erro quanto para [].
    // Distinguir os dois apenas no vazio, sem reprocessar as fontes validas.
    if (vod && corpo && !n && (!aio_json_valid(corpo) || !arrayDeFontesCompleto(corpo))) {
      free(corpo); free(achados); corpo = NULL; achados = NULL;
    }
    // Retry the remaining type names after an empty or failed response.
    //
    // MEDIDO em 18/09 contra o addon de um relato ("canal aparece no guia e nao
    // abre", com "Could not open the source" na tela):
    //   /stream/tv/meufutebol:premiereclubes.json       -> 200
    //   /stream/channel/meufutebol:premiereclubes.json  -> 404
    // O manifesto dele declara "types":["tv"]. O app pedia SEMPRE "channel"
    // (app.c), entao a resposta era 404, "sem resposta", nenhuma fonte, e o
    // erro aparecia sem o player nunca ter tentado.
    //
    // Trocar "channel" por "tv" e so mover o defeito para quem usa o outro
    // nome. Entao pergunta-se o SEGUNDO nome ao addon que nao trouxe fonte
    // com o primeiro — E "NAO TROUXE" INCLUI A LISTA VAZIA, nao so a falta de
    // resposta (issue #112). MEDIDO em 22/09 com curl contra o FrostView TV,
    // manifesto "types":["channel"]:
    //   /stream/tv/cs:channel:axn.json       -> 200 {"streams":[]}  (14 bytes)
    //   /stream/channel/cs:channel:axn.json  -> 200 com 4 fontes
    // O 200 vazio passava pelo `if (!corpo)` antigo, o segundo nome nunca era
    // perguntado e TODO canal do FrostView dava "nenhuma fonte serve" — nos
    // dois alvos, porque este caminho nao tem ramo de plataforma (o log do
    // #112 e de uma Samsung, mas a URL e montada igual na LG). Com e sem
    // Origin: null e User-Agent a resposta e a mesma, byte a byte.
    for (int t = 1; t < nTipos && n <= 0 && !consultaCancelada(c); t++) {
      const char *t2 = tipos[t];
      int repetido = 0;
      if (!t2[0]) continue;
      for (int k = 0; k < t; k++)
        if (!strcmp(t2, tipos[k])) { repetido = 1; break; }
      if (repetido) continue;
      // The transport takes whole seconds: never round past the shared deadline.
      Uint32 gasto = SDL_GetTicks() - inicioAddon;
      if (gasto >= (Uint32)prazoS * 1000u) break;
      int restanteS = ((Uint32)prazoS * 1000u - gasto) / 1000u;
      if (restanteS <= 0) break;
      char *alt;
      RedeMedida alternativa = {0};
      alt = nv_addon_pedido_coube(origem->nome, nv_addon_url(url, sizeof url, origem->base, "/stream/%s/%s.json",
                                    t2, idUrl), sizeof url) && idUrl[0]
            ? baixarStream(origem, c->tipo, url, restanteS, &semRecursoAlt, &alternativa, c->cancelado == cancelarBusca) : NULL;
      if (consultaCancelada(c)) {
        if (exVivo) pthread_join(exFio, NULL);
        if (exUsar) free(ex.l);
        free(alt); free(corpo); free(achados); return NULL;
      }
      if (c->congelada && alt && !arrayDeFontesCompleto(alt)) { free(alt); alt = NULL; }
      if (alt) {
        Stream *a2 = NULL;
        int n2 = stream_extrair(alt, origem->nome, &a2);
        // O segundo so substitui o primeiro quando traz fonte, ou quando o
        // primeiro nem respondeu: um 404 no segundo nome nao apaga o "respondeu
        // vazio" do primeiro, que e o que a mensagem de erro vai citar.
        if (n2 > 0 || !corpo) {
          free(achados); free(corpo);
          achados = a2; n = n2; corpo = alt; medida = alternativa;
          semRecurso = semRecursoAlt;
          printf("[addons] %s: respondeu como \"%s\" (nao como \"%s\")\n",
                 origem->nome, t2, t1);
        } else { free(a2); free(alt); }
      }
    }
    int diretos = 0, torrents = 0;
    for (int a = 0; a < n; a++) {
      achados[a].addonIdentidade = identidade;
      if (achados[a].url[0]) diretos++;
      else if (achados[a].infoHash[0]) torrents++;
    }
    if (c->progresso && !(c->cancelado && c->cancelado(c->ctx))) {
      int valida = corpo && js_fim(corpo) && js_campo_array_raiz(corpo, "streams");
      addonmodo_resposta(identidade, medida.status ? medida.status : -1, valida, diretos, torrents);
    }
    // O mesmo episodio pelo id da outra familia que o addon aceita (Torrentio,
    // AIOStreams: "tt" e "kitsu"). O que ja veio pelo id do item vai para a tela
    // enquanto o outro pedido termina; depois so entra fonte que ainda nao veio.
    if (exUsar) {
      if (exVivo && c->progresso && corpo && n > 0) {
        fonteAddonCarimbar(achados, n, i, origem->base);
        progMarcarSessao(c->sessao, i, achados, n, 1);
        publicados = n;
      }
      if (exVivo) pthread_join(exFio, NULL);
      else fioIdsExtras(&ex);
      if (consultaCancelada(c)) { free(ex.l); free(corpo); free(achados); return NULL; }
      { int novos = idsExtrasJuntar(&ex, &achados, &n);
        if (novos > 0) {
          for (int a = n - novos; a < n; a++) achados[a].addonIdentidade = identidade;
          printf("[addons] %s: +%d fontes pelos ids do mesmo titulo\n", origem->nome, novos);
        }
      }
    }
    // Addon que nao diz os ids que aceita: o "tt" veio vazio, vale o do catalogo.
    int voltaFalhou = 0, voltaRecusou = 0;
    if (vod && !n && corpo && ac == -1 && primario != c->id && !consultaCancelada(c)) {
      IdsExtras volta = { .c = c, .a = origem, .inicio = inicioAddon, .prazoS = prazoS, .id = c->id, .nExtra = 1 };
      snprintf(volta.extra[0], sizeof volta.extra[0], "%s", c->id);
      fioIdsExtras(&volta);
      if (consultaCancelada(c)) { free(volta.l); free(corpo); free(achados); return NULL; }
      idsExtrasJuntar(&volta, &achados, &n);
      for (int a = 0; a < n; a++) achados[a].addonIdentidade = identidade;
      // 400/404 e so quem nao conhece esse id: vale o vazio do "tt". Recusa,
      // limite, erro do servico ou silencio nao provam que o titulo falta.
      voltaFalhou = !n && volta.falhas && !(volta.falhaVod >= 400 && volta.falhaVod < 500 && !volta.recusaVod);
      voltaRecusou = !n && volta.recusaVod;
    }
    if (vod && !n) {
      int causa = corpo ? 0 : falhaDaConsulta(medida.status, semRecurso);
      c->baldes[meu].recusaVod = semRepetirVod(causa) || (exUsar && ex.recusaVod) || voltaRecusou;
      if (exUsar && ex.falhas)
        causa = corpo ? ex.falhaVod : combinarFalhas(causa, ex.falhaVod);
      if (exUsar && (ex.respondeu || corpo) && (!corpo || ex.falhas))
        causa = VOD_INCONCLUSIVO;
      if (voltaFalhou || (corpo && avisoDeErroVod(corpo))) causa = VOD_INCONCLUSIVO;
      c->baldes[meu].falhaVod = causa;
    }
    if (exUsar && !corpo && ex.respondeu) corpo = strdup("{\"streams\":[]}");
    // 200 SEM o array "streams" de um addon de canais cujo manifesto so
    // declara conteudo ao vivo (capPresumida + soVivo — ver
    // capacidadesDoManifesto): vale como "respondeu vazio", nao como falha.
    // Presumido sem essa declaracao segue a regra de sempre: resposta sem o
    // recurso e erro, nenhuma excecao.
    if (!corpo && semRecurso == 1 && origem->capPresumida && origem->soVivo)
      corpo = strdup("{\"streams\":[]}");
    if (!corpo) {
      free(achados);
      printf("[addons] %s: stream query failed (%u ms, budget %d s; reason above)\n",
             origem->nome, (unsigned)(SDL_GetTicks() - inicioAddon), prazoS);
      // Desistiu de vez quando nao ha segunda chance pela frente: a mesma regra
      // de segundaChance (mudoSeg ainda e o da consulta anterior aqui).
      if (c->progresso) {
        int fim = c->rodada == 2 || c->baldes[meu].recusaVod || semSegunda(origem);
        int estadoFim = c->baldes[meu].falhaVod ? PROG_INCONCLUSIVO : 3;
        progMarcarSessao(c->sessao, i, NULL, 0, fim ? estadoFim : 1);
      }
      continue;
    }
    fonteAddonCarimbar(achados, n, i, origem->base);
    if (c->progresso) progMarcarSessao(c->sessao, i, n > publicados ? achados + publicados : NULL,
                                       n - publicados, c->baldes[meu].falhaVod ? PROG_INCONCLUSIVO : 2);
    c->baldes[meu].respondeu = 1;
    c->baldes[meu].ms = (unsigned)(SDL_GetTicks() - c->inicio);
    c->baldes[meu].n = n;
    c->baldes[meu].achados = achados;
    // O TEMPO DE CADA ADDON NO LOG (#221): sem ele o D1 so dava o total da
    // consulta, e "quem segura" tinha de ser adivinhado pela ordem das linhas.
    printf("[addons] %s: %d fontes (%u bytes, %u ms)\n",
           origem->nome, c->baldes[meu].n, (unsigned)strlen(corpo),
           (unsigned)(SDL_GetTicks() - c->inicio));
    free(corpo);
  }
  return NULL;
}

// --- saude por addon (ver addons_fora_do_ar) ------------------------------------
static pthread_mutex_t foraTrava = PTHREAD_MUTEX_INITIALIZER;
static char foraNome[64];
static unsigned foraSeq;
static void foraAnotar(const char *nome) {
  pthread_mutex_lock(&foraTrava);
  snprintf(foraNome, sizeof foraNome, "%s", nome ? nome : "");
  foraSeq++;
  pthread_mutex_unlock(&foraTrava);
}
unsigned addons_fora_do_ar(char *nome, unsigned tam) {
  unsigned s;
  pthread_mutex_lock(&foraTrava);
  s = foraSeq;
  if (nome && tam) snprintf(nome, tam, "%s", foraNome);
  pthread_mutex_unlock(&foraTrava);
  return s;
}

// SEGUNDA CHANCE (#182: "addons sometimes not loading, I must reload source a
// few times to see the addon fetch (AIOStreams)"). Um addon que agrega varios
// scrapers (AIOStreams) demora mais que os 12 s na primeira consulta de um
// titulo e responde rapido na seguinte, porque ja guardou o resultado — o que
// o dono fazia a mao com Recarregar. A lista era publicada sem ele e nada mais
// o perguntava. Agora quem NAO respondeu (timeout ou erro; lista vazia conta
// como resposta) e perguntado UMA vez mais, em paralelo, com 20 s (30 s em
// filme/serie, #202), antes de a
// lista ser publicada. Custo limitado: um addon que falha nas duas rodadas
// duas consultas seguidas deixa de ganhar a segunda (mudoSeg).
static void segundaChance(Consulta *c, int fios) {
  Consulta c2;
  int q, m = 0, criados = 0, pulados = 0;
  pthread_t f[ADD_FIOS];
  int *orig;
  if (consultaCancelada(c)) return;
  orig = calloc((size_t)c->nBaldes, sizeof *orig);
  memset(&c2, 0, sizeof c2);
  c2.baldes = calloc((size_t)c->nBaldes, sizeof(BaldeFonte));
  if (!orig || !c2.baldes) { free(orig); free(c2.baldes); return; }
  for (q = 0; q < c->nBaldes; q++) {
    int i = c->baldes[q].idx;
    if (c->baldes[q].respondeu || semStreamSondado(c, i)) continue;
    if (c->baldes[q].recusaVod || semSegunda(&c->origens[i])) { pulados++; continue; }
    c2.baldes[m].idx = i; orig[m++] = q;
  }
  if (m > 0) {
    c2.origens = c->origens; c2.nOrigens = c->nOrigens; c2.sessao = c->sessao; c2.versao = c->versao;
    c2.id = c->id; c2.tipo = c->tipo; c2.arm = c->arm;
    c2.nBaldes = m; c2.cancelado = c->cancelado; c2.ctx = c->ctx;
    c2.timeout = c->timeout > 20 ? c->timeout : 20;
    c2.progresso = c->progresso; c2.rodada = 2; c2.inicio = c->inicio;
    pthread_mutex_init(&c2.trava, NULL);
    printf("[addons] %d sem resposta: segunda tentativa (%d s%s)", m, c2.timeout,
           pulados ? "; " : "");
    if (pulados) printf("%d mudo(s) seguidos pulado(s)", pulados);
    printf("\n");
    fflush(stdout);
    if (fios > ADD_FIOS) fios = ADD_FIOS;
    for (q = 0; q < fios && q < m; q++)
      if (pthread_create(&f[criados], NULL, fioFontes, &c2) == 0) criados++;
    if (!criados) fioFontes(&c2);
    for (q = 0; q < criados; q++) pthread_join(f[q], NULL);
    for (q = 0; q < m; q++) {
      if (!c2.baldes[q].respondeu) {
        // Preservar a evidencia da ultima resposta, sem reter o corpo.
        if (c2.baldes[q].falhaVod) c->baldes[orig[q]].falhaVod = c2.baldes[q].falhaVod;
        c->baldes[orig[q]].recusaVod = c2.baldes[q].recusaVod;
        c->baldes[orig[q]].semPedido = c2.baldes[q].semPedido;
        continue;
      }
      c->baldes[orig[q]] = c2.baldes[q];
      printf("[addons] %s: respondeu na segunda tentativa\n", c2.origens[c2.baldes[q].idx].nome);
    }
    pthread_mutex_destroy(&c2.trava);
  }
  free(c2.baldes); free(orig);
}

// MAIS UMA ORIGEM DE FONTES: os plugins Nuvio (plugins.c, F09), ligados por
// ponteiro para este modulo continuar compilando sozinho nos testes. Roda num
// fio proprio AO MESMO TEMPO que os addons; cada scraper entra na folha como
// mais uma origem (progMarcarEx) e a lista final soma as fontes dele depois
// das dos addons, com o nome do scraper como provedor.
// Ate duas origens (plugins Nuvio e o servidor Plex casado por IMDb/TMDB), cada
// uma no proprio fio: a consulta rapida ao Plex nao espera os scrapers e os
// scrapers nao seguram a fonte do servidor. As listas se somam na ordem de
// registro.
#define ORIGENS_EXTRA_MAX 2   // Nuvio plugins + the personal servers (one origin for all)
static OrigemExtra origensExtra[ORIGENS_EXTRA_MAX];
static int (*origensExtraAtiva[ORIGENS_EXTRA_MAX])(void);
static OrigemPreparoOps origensExtraPreparo[ORIGENS_EXTRA_MAX];
static int nOrigensExtra;
void addons_definir_origem_extra(OrigemExtra f, int (*ativa)(void)) {
  int i;
  if (!f) return;
  for (i = 0; i < nOrigensExtra; i++)
    if (origensExtra[i] == f) { origensExtraAtiva[i] = ativa; return; }
  if (nOrigensExtra < ORIGENS_EXTRA_MAX) {
    origensExtra[nOrigensExtra] = f;
    origensExtraAtiva[nOrigensExtra] = ativa;
    nOrigensExtra++;
  }
}
static int origemExtraViva(int i) {
  return origensExtra[i] && origensExtraAtiva[i] && origensExtraAtiva[i]();
}
void addons_definir_origem_extra_preparo(OrigemExtra f, const OrigemPreparoOps *ops) {
  for (int i = 0; i < nOrigensExtra; i++) if (origensExtra[i] == f) {
    origensExtraPreparo[i] = ops ? *ops : (OrigemPreparoOps){0};
    return;
  }
}
int addons_origem_extra_ativa(void) {
  int i;
  for (i = 0; i < nOrigensExtra; i++) if (origemExtraViva(i)) return 1;
  return 0;
}

typedef struct {
  const char *id, *tipo;
  int (*cancelado)(void *); void *ctx;
  int progresso;
  uint64_t sessao;
  Stream *l; int n;
  _Atomic int pendentes, incompleta;
} PedidoExtra;

// Depois do join, inclusive quando só há plugins ou servidores. A folha
// precisa da origem que participou desta busca, mesmo se ela já mudou.
static void resumirExtra(Resumo *rs, const PedidoExtra *extra) {
  if (!rs) return;
  rs->extraConsultada = extra->id != NULL;
  rs->extraIncompleta = extra->pendentes != 0 || extra->incompleta;
  if (extra->n > 0) rs->comFontes++;
}

typedef struct {
  PedidoExtra *pai;
  OrigemExtra f;
  Stream *l; int n, indice; _Atomic int avisos;
  // Callbacks de scrapers distintos escrevem linhas distintas; a leitura
  // final acontece so depois de a origem terminar e juntar seus workers.
  char chaves[ADD_EXTRA_MAX][FONTEFALHA_CHAVE];
} UmaOrigem;
static int cancelaExtra(void *u) {
  PedidoExtra *p = u;
  return !nv_perfil_fonte_atual(p->sessao) || (p->cancelado && p->cancelado(p->ctx));
}
static void avisoExtra(void *u, int k, const char *nome, const char *id,
                       int estado, const void *fontes, int n) {
  UmaOrigem *o = u;
  PedidoExtra *p = o->pai;
  if (cancelaExtra(p)) return;
  atomic_fetch_add(&o->avisos, 1);
  if (fontes && n > 0 && k >= 0 && k < ADD_EXTRA_MAX) {
    const Stream *s = fontes;
    if (s->addonChave[0]) snprintf(o->chaves[k], sizeof o->chaves[k], "%s", s->addonChave);
    else fonteExtraChave(s, o->chaves[k], sizeof o->chaves[k]);
  }
  // Cada parte anuncia inicio (1) e fim (2/3), inclusive no prefetch.
  // Contadores atomicos cobrem scrapers paralelos e indices de origens distintas.
  if (estado == 1) atomic_fetch_add(&p->pendentes, 1);
  if (estado == 2 || estado == 3) atomic_fetch_sub(&p->pendentes, 1);
  if (estado == 3) atomic_store(&p->incompleta, 1);
  if (!p->progresso) return;
  // Scraper que terminou (2) ou desistiu (3): entra na memoria de latencia.
  if ((estado == 2 || estado == 3) && nome && !(cancelaExtra(p)))
    if (nv_perfil_fonte_travar(p->sessao)) {
      char chave[32]; chaveEstatistica(nome, 1, chave);
      registrarLatencia(chave, (unsigned)(SDL_GetTicks() - progInicio), estado == 2);
      nv_perfil_sessao_destravar();
    }
  if (nv_perfil_fonte_travar(p->sessao)) {
    if (k == ORIGEM_SERVIDOR) progMarcarSrv((const Stream *)fontes, n);
    else progMarcarEx(k, nome, id, (const Stream *)fontes, n, estado);
    nv_perfil_sessao_destravar();
  }
}
static void *fioUmaOrigem(void *u) {
  UmaOrigem *o = u;
  o->n = o->f(o->pai->id, o->pai->tipo, cancelaExtra, o->pai, avisoExtra, o, &o->l);
  for (int i = 0; o->l && i < o->n; i++) {
    int ordem = o->indice;
    fonteExtraCarimbar(&o->l[i], 1, ordem);
    if (o->l[i].addonChave[0])
      for (int k = 0; k < ADD_EXTRA_MAX; k++)
        if (!strcmp(o->l[i].addonChave, o->chaves[k])) { ordem = k; break; }
    o->l[i].addonOrdem = ADD_MAX + ordem;
  }
  // 0 com aviso completo (2) significa resposta valida sem fontes (ex.: sem copia no servidor).
  // Retorno < 0, lista ausente ou retorno 0 sem nenhum callback (falha silenciosa) tornam incompleta.
  if (o->n < 0 || (o->n > 0 && !o->l) || (!o->l && atomic_load(&o->avisos) == 0)) atomic_store(&o->pai->incompleta, 1);
  return NULL;
}
static void *fioExtra(void *u) {
  PedidoExtra *p = u;
  UmaOrigem o[ORIGENS_EXTRA_MAX];
  pthread_t f[ORIGENS_EXTRA_MAX];
  int vivo[ORIGENS_EXTRA_MAX], i, total = 0;
  memset(o, 0, sizeof o);
  for (i = 0; i < nOrigensExtra; i++) {
    vivo[i] = 0;
    if (!origemExtraViva(i)) continue;
    o[i].pai = p; o[i].f = origensExtra[i]; o[i].indice = i;
    // A ultima origem roda neste fio; as anteriores em fios proprios.
    if (i + 1 < nOrigensExtra) {
      pthread_attr_t a;
      pthread_attr_init(&a);
      pthread_attr_setstacksize(&a, 512u * 1024);
      vivo[i] = pthread_create(&f[i], &a, fioUmaOrigem, &o[i]) == 0;
      pthread_attr_destroy(&a);
      if (!vivo[i]) fioUmaOrigem(&o[i]);
    } else fioUmaOrigem(&o[i]);
  }
  for (i = 0; i < nOrigensExtra; i++) {
    if (vivo[i]) pthread_join(f[i], NULL);
    if (o[i].n > 0) total += o[i].n;
  }
  if (total > 0) {
    Stream *l = malloc(sizeof(Stream) * (size_t)total);
    int k = 0;
    if (l) {
      for (i = 0; i < nOrigensExtra; i++)
        if (o[i].n > 0) { memcpy(l + k, o[i].l, sizeof(Stream) * (size_t)o[i].n); k += o[i].n; }
      p->l = l; p->n = k;
    }
  }
  // Scraper que o corte (30 s) deixou sem resposta: mudo nesta busca. Cancelada
  // a busca, nao prova nada.
  if (p->progresso && !cancelaExtra(p) && nv_perfil_fonte_travar(p->sessao)) {
    pthread_mutex_lock(&progTrava);
    for (i = 0; i < ADD_EXTRA_MAX; i++)
      if (progEstadoEx[i] == 1 && progNomeEx[i][0]) {
        char chave[32]; chaveEstatistica(progNomeEx[i], 1, chave);
        registrarLatencia(chave, (unsigned)(SDL_GetTicks() - progInicio), 0);
      }
    pthread_mutex_unlock(&progTrava);
    nv_perfil_sessao_destravar();
  }
  for (i = 0; i < nOrigensExtra; i++) free(o[i].l);
  return NULL;
}

static int consultar(const char *id, const char *tipo, const char *base, int fios,
                     int (*cancelado)(void *), void *ctx, Stream **saida,
                     Resumo *rs, int progresso, uint64_t sessao) {
  Consulta c;
  Stream *achados = NULL;
  int n = 0, i, q;
  PedidoExtra extra;
  pthread_t fioEx;
  int temExtra = 0;
  *saida = NULL;
  if (!id || !*id || !tipo || !*tipo) return 0;
  if (!nv_perfil_fonte_atual(sessao)) return -1;
  memset(&c, 0, sizeof c); c.sessao = sessao;
  c.inicio = SDL_GetTicks();
  c.origens = capturarPedidos(sessao, &c.nOrigens, &c.versao);
  for (i = 0; i < c.nOrigens; i++)
    c.origens[i].isolado = addonstats_isolado_s(c.origens[i].estatistica) > 0;
  // So na busca ampla: canal com origem conhecida pergunta a um addon so.
  memset(&extra, 0, sizeof extra);
  if (!(base && *base) && addons_origem_extra_ativa()) {
    pthread_attr_t a;
    extra.id = id; extra.tipo = tipo; extra.cancelado = cancelado; extra.ctx = ctx;
    extra.progresso = progresso; extra.sessao = sessao;
    pthread_attr_init(&a);
    pthread_attr_setstacksize(&a, 512u * 1024);
    temExtra = pthread_create(&fioEx, &a, fioExtra, &extra) == 0;
    pthread_attr_destroy(&a);
    if (!temExtra) fioExtra(&extra);
  }
  if (c.nOrigens <= 0) {
    if (temExtra) pthread_join(fioEx, NULL);
    resumirExtra(rs, &extra);
    free(c.origens);
    if (!nv_perfil_fonte_atual(sessao) || (cancelado && cancelado(ctx))) { free(extra.l); return -1; }
    // Busca so com plugins tambem conclui: o mesmo evento do caminho com
    // add-ons (sem origens consultadas, `b` fica so com o extra incompleto).
    if (progresso)
      farol_ev(FM_ADDON, FE_ADDON_BUSCA, 0, (int32_t)(SDL_GetTicks() - c.inicio),
               (rs ? rs->semResposta : 0) + (rs && rs->extraIncompleta), "busca");
    if (extra.n > 0) { *saida = extra.l; return extra.n; }
    free(extra.l);
    return 0;
  }
  c.id = id; c.tipo = tipo;
  c.cancelado = cancelado; c.ctx = ctx;
  c.progresso = progresso;
  // Filme/serie: os ids do mesmo titulo em outros sites, sob demanda (armids.h).
  struct ArmFontes arm;
  memset(&arm, 0, sizeof arm);
  pthread_mutex_init(&arm.trava, NULL);
  if (!strcmp(tipo, "movie") || !strcmp(tipo, "series")) c.arm = &arm;
  // PRAZO DA BUSCA DE FILME/SERIE (paridade com o Nuvio oficial, #202). O
  // Nuvio web espera 60 s por addon (streamRepository,
  // STREAM_SOURCE_REQUEST_TIMEOUT_MS) num pedido so. Aqui eram 12 s e, para
  // quem nao respondeu, um pedido NOVO de 20 s: addon que raspa indexadores na
  // hora (StreamFusion, WAStream, Comet sem cache) era cortado no meio do
  // trabalho e perguntado de novo do zero. Log do .tpk (2.0.0):
  // "StreamFusionReborn falha 28 ... after 12002 milliseconds with 0 bytes",
  // e so a segunda volta trouxe fonte. Com a lista publicada aos poucos (#221)
  // o prazo longo nao segura quem ja respondeu, e a fonte automatica tem prazo
  // proprio (fonteauto). Canal ao vivo e prefetch continuam com 12 s.
  c.timeout = progresso ? ADD_PRAZO_VOD_S : 12;
  pthread_mutex_init(&c.trava, NULL);
  c.baldes = calloc((size_t)c.nOrigens, sizeof(BaldeFonte));
  if (c.baldes) {
    // SO O ADDON DE ORIGEM, quando se sabe qual e. Comparacao por base
    // normalizada — "<base>" e "<base>/manifest.json" sao o mesmo addon.
    if (base && *base) {
      char alvo[NV_ADDON_URL_MAX], mine[NV_ADDON_URL_MAX];
      baseNormalizada(base, alvo, sizeof alvo);
      for (i = 0; i < c.nOrigens; i++) {
        if (!candidatoStream(&c.origens[i], tipo, id)) continue;
        baseNormalizada(c.origens[i].base, mine, sizeof mine);
        if (!strcmp(mine, alvo)) c.baldes[c.nBaldes++].idx = i;
      }
    }
    // Um id de canal pertence ao publicador. Se ele sumiu ou foi desligado,
    // consultar os demais poderia devolver outro canal com o mesmo id.
    int canalComOrigem = base && *base && nv_tipo_canal(tipo);
    // O add-on em quarentena de 24 h (Farol #17) fica de fora da busca ampla
    // ate o prazo vencer; so volta se SEM ele ninguem seria perguntado.
    if (c.nBaldes == 0 && !canalComOrigem)
      for (i = 0; i < c.nOrigens; i++)
        if (!c.origens[i].isolado && candidatoStream(&c.origens[i], tipo, id)) c.baldes[c.nBaldes++].idx = i;
    if (c.nBaldes == 0 && !canalComOrigem)
      for (i = 0; i < c.nOrigens; i++)
        if (candidatoStream(&c.origens[i], tipo, id)) c.baldes[c.nBaldes++].idx = i;
  }

  // QUEM FICOU DE FORA, E POR QUE (issue #83).
  //
  // Um addon nao consultado nao imprime NADA: nem "N fontes", nem "sem
  // resposta". No log do usuario ele some, e "desligado na conta" fica
  // indistinguivel de "consultado e nao respondeu" — que e exatamente a
  // duvida do #83 ("either the addons aren't being searched or frostview
  // might be overriding the two others"). MEDIDO nos registros 1.3.12 do D1:
  // no id 1383 o manifesto do PenguPlay diz stream=1 e ele nao aparece em
  // NENHUMA das sete consultas da sessao; nao ha como dizer, pelo log, se foi
  // `ativo` ou `fonte` que o barrou.
  //
  // UMA VEZ POR VERSAO DE LISTA, e nao por consulta: a mesma resposta em toda
  // abertura de titulo seria ruido, e a lista so muda quando muda.
  //
  // SO NA BUSCA AMPLA. Com origem conhecida (canal do guia) a consulta vai de
  // proposito a um addon so, e contar "1 de 16" ali seria alarme falso.
  //
  // Os dois estaticos ficam sem trava de proposito: o prefetch e a busca real
  // podem entrar aqui ao mesmo tempo, e o pior que acontece e a folha sair
  // duas vezes. Uma trava para nao repetir uma linha de log custaria mais do
  // que vale.
  { static unsigned ultimaFolha;
    static int folhaFeita;
    if (!(base && *base) && (!folhaFeita || ultimaFolha != versaoLista)) {
      ultimaFolha = versaoLista; folhaFeita = 1;
      for (i = 0; i < c.nOrigens; i++) {
        if (c.origens[i].ativo && c.origens[i].sondado && c.origens[i].fonte && !c.origens[i].isolado) continue;
        printf("[addons] fora da busca de fontes: %s (%s)\n", c.origens[i].nome,
               !c.origens[i].ativo ? "desligado" :
               c.origens[i].isolado ? "de lado por 24 h" :
               c.origens[i].sondado ? "o manifesto nao declara stream"
                                : "ainda sem manifesto");
      }
      printf("[addons] %d de %d consultados por fonte\n", c.nBaldes, c.nOrigens);
      fflush(stdout);
    } }

  if (progresso && c.baldes && nv_perfil_fonte_travar(sessao)) {
    pthread_mutex_lock(&progTrava);
    for (q = 0; q < c.nBaldes; q++)
      if (c.baldes[q].idx < ADD_MAX) progEstado[c.baldes[q].idx] = 1;
    pthread_mutex_unlock(&progTrava);
    nv_perfil_sessao_destravar();
  }

  if (c.baldes && c.nBaldes > 0) {
    pthread_t f[ADD_FIOS];
    int criados = 0;
    if (fios > ADD_FIOS) fios = ADD_FIOS;
    for (q = 0; q < fios && q < c.nBaldes; q++)
      if (pthread_create(&f[criados], NULL, fioFontes, &c) == 0) criados++;
    if (!criados) fioFontes(&c);          // sem fios: em serie, mesmo resultado
    for (q = 0; q < criados; q++) pthread_join(f[q], NULL);
    segundaChance(&c, fios);
    // Junta NA ORDEM DOS ADDONS, que e a ordem em que o dono os instalou.
    for (q = 0; q < c.nBaldes; q++) {
      int k = c.baldes[q].n;
      // Tambem quem respondeu 200 vazio: sem recurso stream (declarado ou so
      // presumido, capPresumida), "veio vazio" nao diz nada. Limite que fica:
      // a sonda terminando DEPOIS deste resumo.
      if (k <= 0 && semStreamSondado(&c, c.baldes[q].idx)) {
        printf("[addons] %s: o manifesto nao declara stream; fora do resumo da busca\n",
               c.origens[c.baldes[q].idx].nome);
        if (c.progresso && c.baldes[q].idx < ADD_MAX) progMarcarSessao(c.sessao, c.baldes[q].idx, NULL, 0, 0);
        free(c.baldes[q].achados);
        continue;
      }
      // Late work cannot alter the health or retry budget of a new session.
      if (!consultaCancelada(&c) && nv_perfil_fonte_travar(c.sessao)) {
        pthread_mutex_lock(&addonTrava);
        int idx = c.baldes[q].idx;
        const AddonPedido *a = &c.origens[idx];
        if (c.versao == versaoLista && idx < nAddon && !strcmp(addon[idx].base, a->base)) {
          int causa = c.baldes[q].falhaVod;
          // Recusa ou limite nao medem a saude do provedor. Manter o
          // orcamento de repeticao para falhas de servico e transporte.
          int recusou = c.baldes[q].recusaVod;
          // Quem nao foi perguntado nao ficou mudo: a falha foi do TMDB.
          if (c.baldes[q].semPedido) recusou = 1;
          if (c.progresso && !recusou)
            registrarLatencia(a->estatistica,
                c.baldes[q].respondeu ? c.baldes[q].ms : (unsigned)(SDL_GetTicks() - c.inicio),
                c.baldes[q].respondeu);
          if (!recusou) {
            if (c.baldes[q].respondeu) addon[idx].mudoSeg = 0;
            else if (++addon[idx].mudoSeg == 1 && !causa && rs && rs->valido) foraAnotar(a->nome);
          }
        }
        pthread_mutex_unlock(&addonTrava);
        nv_perfil_sessao_destravar();
      }
      if (rs) {
        const char *nome = c.origens[c.baldes[q].idx].nome;
        rs->consultados++;
        if (!c.baldes[q].respondeu || c.baldes[q].falhaVod) {
          int causa = c.baldes[q].falhaVod;
          if (causa) {
            if (!rs->falhasVod) rs->causaVod = causa;
            else if (rs->causaVod != causa) rs->causaVod = VOD_INCONCLUSIVO;
            rs->falhasVod++;
          }
          if (!rs->semResposta++) snprintf(rs->mudo, sizeof rs->mudo, "%s", nome);
        } else if (k > 0) rs->comFontes++;
        else if (!rs->responderam++) snprintf(rs->vazio, sizeof rs->vazio, "%s", nome);
      }
      if (k > 0) {
        Stream *tmp = realloc(achados, sizeof(Stream) * (size_t)(n + k));
        if (tmp) { achados = tmp;
          memcpy(achados + n, c.baldes[q].achados, sizeof(Stream) * (size_t)k);
          n += k;
        } else printf("[addons] memoria insuficiente para %d fontes\n", k);
      }
      free(c.baldes[q].achados);
    }
  }
  free(c.baldes); free(c.origens);
  pthread_mutex_destroy(&c.trava);
  pthread_mutex_destroy(&arm.trava);
  if (temExtra) pthread_join(fioEx, NULL);
  resumirExtra(rs, &extra);
  if (progresso) addonstats_salvar();
  if (extra.n > 0) {
    Stream *tmp = realloc(achados, sizeof(Stream) * (size_t)(n + extra.n));
    if (tmp) { achados = tmp; memcpy(achados + n, extra.l, sizeof(Stream) * (size_t)extra.n); n += extra.n; }
  }
  free(extra.l);
  // Cancelada, a lista pode estar pela metade: nao e resposta, e lixo.
  if (!nv_perfil_fonte_atual(sessao) || (cancelado && cancelado(ctx))) { free(achados); return -1; }
  if (!progresso) stream_preparar_dica_p2p(achados, n);
  if (progresso)
    farol_ev(FM_ADDON, FE_ADDON_BUSCA, 0, SDL_GetTicks() - c.inicio,
             (rs ? rs->semResposta : 0) + (rs && rs->extraIncompleta), "busca");
  *saida = achados;
  return n;
}

int addons_consultar(const char *id, const char *tipo, const char *base, int fios,
                     int (*cancelado)(void *), void *ctx, Stream **saida) {
  // Uma resposta VOD incompleta nao pode esconder o addon que falhou na
  // busca real seguinte. O cache da busca principal aplica a mesma guarda.
  Resumo rs = {0};
  int vod = tipo && !strcmp(tipo, "series");
  int n = consultar(id, tipo, base, fios, cancelado, ctx, saida, vod ? &rs : NULL, 0, nv_perfil_sessao_ler());
  if (vod && (rs.semResposta || rs.extraIncompleta)) { free(*saida); *saida = NULL; return -1; }
  return n;
}

// Consulta especulativa independente. A configuracao e copiada na UI e
// cada filho recebe tambem as credenciais capturadas; a busca em andamento,
// suas fontes, suas marcas de latencia e seus plugins ficam intactos.
typedef AddonPedido AddonCapturado;
typedef struct {
  OrigemExtra origem;
  OrigemPreparoOps ops;
  void *dados;
  int ativa, ordem;
} OrigemCapturada;
struct AddonsConsulta {
  AddonCapturado *addons;
  int n;
  OrigemCapturada extras[ORIGENS_EXTRA_MAX];
  int nExtras;
  unsigned versao;
  DebridContexto debrid;
  uint64_t sessao;
};
AddonsConsulta *addons_consulta_capturar(void) {
  AddonsConsulta *c = calloc(1, sizeof *c);
  if (!c) return NULL;
  c->sessao = nv_perfil_sessao_ler();
  if (!nv_perfil_fonte_travar(c->sessao)) { free(c); return NULL; }
  c->n = nAddon; c->versao = addons_versao();
  debrid_contexto_capturar(&c->debrid);
  if (c->n) c->addons = calloc((size_t)c->n, sizeof *c->addons);
  if (c->n && !c->addons) {
    nv_perfil_sessao_destravar(); free(c); return NULL;
  }
  for (int i = 0; i < c->n; i++) {
    AddonCapturado *a = &c->addons[i];
    copiarPedido(i, a);
    a->ativo = atomic_load(&fontesHabilitadas) && a->ativo;
  }
  nv_perfil_sessao_destravar();
  for (int i = 0; i < c->n; i++)
    c->addons[i].isolado = addonstats_isolado_s(c->addons[i].estatistica) > 0;
  // O registro e estavel na UI. Cada origem conserva somente suas copias;
  // nenhuma conta ou manifesto ativo e consultado no fio especulativo.
  c->nExtras = nOrigensExtra;
  for (int i = 0; i < c->nExtras; i++) {
    OrigemCapturada *o = &c->extras[i];
    o->origem = origensExtra[i]; o->ops = origensExtraPreparo[i];
    o->ativa = origemExtraViva(i); o->ordem = i;
    if (!o->ativa) continue;
    if (!o->ops.capturar || !o->ops.atual || !o->ops.consultar || !o->ops.liberar ||
        !(o->dados = o->ops.capturar())) { addons_consulta_liberar(c); return NULL; }
  }
  if (!addons_consulta_atual(c)) { addons_consulta_liberar(c); return NULL; }
  return c;
}
int addons_consulta_atual(const AddonsConsulta *c) {
  if (!c || !nv_perfil_fonte_travar(c->sessao)) return 0;
  int atual = c->versao == addons_versao() && c->n == nAddon;
  for (int i = 0; atual && i < c->n; i++) {
    const AddonCapturado *a = &c->addons[i];
    if (a->ativo != (atomic_load(&fontesHabilitadas) && addon[i].ativo) || a->fonte != __atomic_load_n(&addon[i].fonte, __ATOMIC_ACQUIRE) ||
        strcmp(a->nome, addon[i].nome) || strcmp(a->base, addon[i].base)) atual = 0;
  }
  nv_perfil_sessao_destravar();
  if (!atual) return 0;
  // Farol #17: isolar, vencer as 24 h ou Desfazer depois da captura a deixam velha.
  for (int i = 0; i < c->n; i++)
    if (c->addons[i].isolado != (addonstats_isolado_s(c->addons[i].estatistica) > 0)) return 0;
  DebridContexto debridAtual = {0}; debrid_contexto_capturar(&debridAtual);
  if (c->debrid.sessao != debridAtual.sessao || c->debrid.busca != debridAtual.busca ||
      memcmp(c->debrid.chave, debridAtual.chave, sizeof debridAtual.chave)) return 0;
  if (c->nExtras != nOrigensExtra) return 0;
  for (int i = 0; i < c->nExtras; i++) {
    const OrigemCapturada *o = &c->extras[i];
    const OrigemPreparoOps *ops = &origensExtraPreparo[i];
    if (o->origem != origensExtra[i] || o->ativa != origemExtraViva(i) ||
        o->ops.capturar != ops->capturar || o->ops.atual != ops->atual ||
        o->ops.consultar != ops->consultar || o->ops.liberar != ops->liberar ||
        (o->ativa && !o->ops.atual(o->dados))) return 0;
  }
  return nv_perfil_fonte_atual(c->sessao);
}
void addons_consulta_liberar(AddonsConsulta *c) {
  if (!c) return;
  for (int i = 0; i < c->nExtras; i++)
    if (c->extras[i].dados) c->extras[i].ops.liberar(c->extras[i].dados);
  if (c->addons) memset(c->addons, 0, (size_t)c->n * sizeof *c->addons);
  free(c->addons); memset(c, 0, sizeof *c); free(c);
}
typedef struct {
  const AddonsConsulta *snapshot;
  const char *id, *tipo;
  int (*cancelado)(void *); void *ctx;
  int proximo, temNaoIsolado;
  unsigned char *isolado;   // quarentena na HORA da consulta (capturaIsolados)
  BaldeFonte *baldes;
  struct ArmFontes arm;
  pthread_mutex_t trava;
} ConsultaCapturada;
// Uma pagina de erro/truncamento nao equivale a {"streams":[]}.
static int arrayDeFontesCompleto(const char *corpo) {
  if (!corpo) return 0;
  const char *ini = pulaEspaco(corpo), *fim = js_fim(ini);
  if (*ini != '{' || !fim || fim <= ini || fim[-1] != '}' || *pulaEspaco(fim)) return 0;
  const char *v = js_campo_array_raiz(ini, "streams");
  if (!v) return 0;
  const char *af = js_fim(v);
  if (!af || af <= v || af > fim || af[-1] != ']') return 0;
  const char *q = pulaEspaco(v + 1);
  while (q < af - 1) {
    const char *of = js_fim(q);
    if (*q != '{' || !of || of <= q || of > af - 1 || of[-1] != '}') return 0;
    q = pulaEspaco(of);
    if (q == af - 1) break;
    if (*q != ',') return 0;
    q = pulaEspaco(q + 1);
    if (q == af - 1) return 0;
  }
  return q == af - 1;
}
// Farol #17: a quarentena vale na HORA da consulta (relogio de addonstats), nao
// a gravada na captura: isolar, vencer as 24 h ou Desfazer depois dela contam.
// 1 por add-on de lado agora; NULL so sem memoria (n > 0).
static unsigned char *capturaIsolados(const AddonsConsulta *c) {
  unsigned char *iso = calloc(c->n > 0 ? (size_t)c->n : 1u, 1);
  for (int i = 0; iso && i < c->n; i++)
    iso[i] = addonstats_isolado_s(c->addons[i].estatistica) > 0;
  return iso;
}
int addons_consulta_filme(const AddonsConsulta *c, const char *id,
                          int (*cancelado)(void *), void *ctx) {
  if (!c || !id || !*id) return -1;
  Uint32 inicio = SDL_GetTicks();
  int resultado = 0, temNaoIsolado = 0;
  unsigned char *iso = capturaIsolados(c);
  if (!iso) return -1;
  // Como a busca ampla: se SO restassem add-ons de lado, pergunta a eles.
  for (int i = 0; i < c->n; i++)
    if (c->addons[i].ativo && c->addons[i].fonte && !iso[i]) { temNaoIsolado = 1; break; }
  for (int i = 0; i < c->n; i++) {
    if (!nv_perfil_fonte_atual(c->sessao) || (cancelado && cancelado(ctx)) ||
        SDL_GetTicks() - inicio >= 15000u) { resultado = -1; break; }
    const AddonCapturado *a = &c->addons[i];
    if (!a->ativo || !a->fonte || (temNaoIsolado && iso[i])) continue;
    char url[NV_ADDON_PEDIDO_MAX], idUrl[768];
    if (!nv_addon_id(idUrl, sizeof idUrl, id) ||
        !nv_addon_url(url, sizeof url, a->base, "/stream/movie/%s.json", idUrl)) continue;
    // ponytail: one request, at most five seconds; whole movie at most 15 s.
    Uint32 gasto = SDL_GetTicks() - inicio;
    int restante = gasto >= 15000u ? 0 : (int)((15000u - gasto) / 1000u);
    if (restante <= 0) { resultado = -1; break; }
    // Background check: a huge add-on answer is cut off (and rejected as an
    // incomplete array) instead of growing memory during playback.
    RedeControle teto = { 2L * 1024 * 1024, NULL };
    RedeMedida medida;
    char *corpo = rede_baixar_medido_controle(url, restante < 5 ? restante : 5, NULL, &teto, &medida);
    if (!nv_perfil_fonte_atual(c->sessao) || (cancelado && cancelado(ctx))) { free(corpo); resultado = -1; break; }
    if (medida.limitado || !arrayDeFontesCompleto(corpo)) { free(corpo); resultado = -1; continue; }
    Stream *fontes = NULL;
    debrid_contexto_entrar(&c->debrid);
    int n = stream_extrair(corpo, a->nome, &fontes), disponivel = 0;
    free(corpo);
    for (int k = 0; k < n; k++) if (stream_fonte_disponivel(&fontes[k])) { disponivel = 1; break; }
    debrid_contexto_sair();
    free(fontes);
    if (disponivel) { resultado = 1; break; }
  }
  free(iso);
  return resultado;
}

static void *fioConsultaCapturada(void *u) {
  ConsultaCapturada *c = u;
  debrid_contexto_entrar(&c->snapshot->debrid);
  for (;;) {
    pthread_mutex_lock(&c->trava);
    int i = c->proximo++;
    pthread_mutex_unlock(&c->trava);
    if (i >= c->snapshot->n) break;
    if (!nv_perfil_fonte_atual(c->snapshot->sessao) || (c->cancelado && c->cancelado(c->ctx))) break;
    AddonPedido *a = &c->snapshot->addons[i];
    if ((c->temNaoIsolado && c->isolado[i]) || !candidatoStream(a, c->tipo, c->id)) { c->baldes[i].respondeu = 1; continue; }
    // Use Detail's exact namespace translation, type and configured provider URL.
    BaldeFonte balde = { .idx = i };
    Consulta pedido = { .id = c->id, .tipo = c->tipo, .baldes = &balde, .nBaldes = 1,
      .cancelado = c->cancelado, .ctx = c->ctx, .timeout = 12,
      .origens = c->snapshot->addons, .nOrigens = c->snapshot->n,
      .sessao = c->snapshot->sessao, .congelada = 1, .arm = &c->arm };
    pthread_mutex_init(&pedido.trava, NULL);
    fioFontes(&pedido);
    if (!balde.respondeu && !balde.recusaVod && !consultaCancelada(&pedido)) {
      balde.falhaVod = 0;
      pedido.proxBalde = 0;
      fioFontes(&pedido);
    }
    pthread_mutex_destroy(&pedido.trava);
    c->baldes[i] = balde;
  }
  debrid_contexto_sair();
  return NULL;
}
typedef struct {
  ConsultaCapturada *pai;
  const OrigemCapturada *origem;
  Stream *fontes;
  int n; _Atomic int avisos;
  _Atomic int pendentes, incompleta;
  char chaves[ADD_EXTRA_MAX][FONTEFALHA_CHAVE];
} ResultadoExtraCapturado;
static int cancelaConsultaCapturada(void *u) {
  ConsultaCapturada *c = u;
  if (!nv_perfil_fonte_atual(c->snapshot->sessao)) return 1;
  return c->cancelado && c->cancelado(c->ctx);
}
static void avisoExtraCapturado(void *u, int k, const char *nome, const char *id,
                                int estado, const void *fontes, int n) {
  ResultadoExtraCapturado *o = u;
  (void)nome; (void)id;
  atomic_fetch_add(&o->avisos, 1);
  if (fontes && n > 0 && k >= 0 && k < ADD_EXTRA_MAX) {
    const Stream *s = fontes;
    if (s->addonChave[0]) snprintf(o->chaves[k], sizeof o->chaves[k], "%s", s->addonChave);
    else fonteExtraChave(s, o->chaves[k], sizeof o->chaves[k]);
  }
  if (estado == 1) atomic_fetch_add(&o->pendentes, 1);
  if (estado == 2 || estado == 3) atomic_fetch_sub(&o->pendentes, 1);
  if (estado == 3) atomic_store(&o->incompleta, 1);
}
static void *fioExtraCapturado(void *u) {
  ResultadoExtraCapturado *o = u;
  if (cancelaConsultaCapturada(o->pai)) { o->n = -1; return NULL; }
  debrid_contexto_entrar(&o->pai->snapshot->debrid);
  o->n = o->origem->ops.consultar(o->origem->dados, o->pai->id, o->pai->tipo,
                                cancelaConsultaCapturada, o->pai,
                                avisoExtraCapturado, o, &o->fontes);
  debrid_contexto_sair();
  // Uma consulta extra que volta vazia e sem avisos e legimita (o provedor nao
  // tem fontes extras para o titulo); nao marca incompleta, senao derruba a
  // busca VOD inteira na guarda de extraIncompleta.
  if (o->n > 0 && !o->fontes) o->n = -1;
  if (o->n < 0 ||
      atomic_load(&o->pendentes) || cancelaConsultaCapturada(o->pai)) atomic_store(&o->incompleta, 1);
  for (int i = 0; o->fontes && i < o->n; i++) {
    int ordem = o->origem->ordem;
    fonteExtraCarimbar(&o->fontes[i], 1, ordem);
    if (o->fontes[i].addonChave[0])
      for (int k = 0; k < ADD_EXTRA_MAX; k++)
        if (!strcmp(o->fontes[i].addonChave, o->chaves[k])) { ordem = k; break; }
    o->fontes[i].addonOrdem = ADD_MAX + ordem;
  }
  return NULL;
}
static int consultaCapturadaFazer(const AddonsConsulta *snapshot, const char *id, const char *tipo,
                                  int fios, int (*cancelado)(void *), void *ctx, void *saida, int parcial) {
  Stream **out = saida;
  if (!out) return -1;
  *out = NULL;
  if (!snapshot || !id || !*id || !tipo || !*tipo) return -1;
  ConsultaCapturada c = {0};
  c.snapshot = snapshot; c.id = id; c.tipo = tipo; c.cancelado = cancelado; c.ctx = ctx;
  if (cancelaConsultaCapturada(&c)) return -1;
  if (snapshot->n) {
    c.baldes = calloc((size_t)snapshot->n, sizeof *c.baldes);
    if (!c.baldes) return -1;
  }
  if (!(c.isolado = capturaIsolados(snapshot))) { free(c.baldes); return -1; }
  for (int i = 0; i < snapshot->n; i++)
    if (!c.isolado[i] && candidatoStream(&snapshot->addons[i], tipo, id)) { c.temNaoIsolado = 1; break; }
  pthread_mutex_init(&c.trava, NULL);
  pthread_mutex_init(&c.arm.trava, NULL);
  // As origens extras comecam junto do fanout de addons, nunca depois dele.
  ResultadoExtraCapturado extras[ORIGENS_EXTRA_MAX] = {0};
  pthread_t fe[ORIGENS_EXTRA_MAX]; int extraVivo[ORIGENS_EXTRA_MAX] = {0};
  for (int i = 0; i < snapshot->nExtras; i++) {
    if (!snapshot->extras[i].ativa) continue;
    extras[i].pai = &c; extras[i].origem = &snapshot->extras[i];
    pthread_attr_t a; pthread_attr_init(&a); pthread_attr_setstacksize(&a, 512u * 1024);
    extraVivo[i] = pthread_create(&fe[i], &a, fioExtraCapturado, &extras[i]) == 0;
    pthread_attr_destroy(&a);
    if (!extraVivo[i]) fioExtraCapturado(&extras[i]);
  }
  pthread_t f[ADD_FIOS]; int vivos = 0;
  if (fios < 1) fios = 1; if (fios > ADD_FIOS) fios = ADD_FIOS;
  for (int i = 0; snapshot->n && i < fios; i++)
    if (pthread_create(&f[vivos], NULL, fioConsultaCapturada, &c) == 0) vivos++;
  if (snapshot->n && !vivos) fioConsultaCapturada(&c);
  for (int i = 0; i < vivos; i++) pthread_join(f[i], NULL);
  for (int i = 0; i < snapshot->nExtras; i++) if (extraVivo[i]) pthread_join(fe[i], NULL);
  int total = 0, faltou = 0, incompleta = cancelaConsultaCapturada(&c);
  for (int i = 0; i < snapshot->n; i++) {
    if (!c.baldes[i].respondeu || c.baldes[i].falhaVod) faltou = 1;
    if (c.baldes[i].n > 0) total += c.baldes[i].n;
  }
  for (int i = 0; i < snapshot->nExtras; i++) {
    if (atomic_load(&extras[i].incompleta)) faltou = 1;
    if (extras[i].n > 0) total += extras[i].n;
  }
  // Partial: what the add-ons that answered sent is enough (one add-on down
  // must not hide the others); nothing at all with one missing is a failure.
  if (faltou && (!parcial || !total)) incompleta = 1;
  Stream *resultado = !incompleta && total ? malloc((size_t)total * sizeof *resultado) : NULL;
  if (total && !resultado) incompleta = 1;
  int n = 0;
  for (int i = 0; i < snapshot->n; i++) {
    if (!incompleta && c.baldes[i].n > 0) {
      memcpy(resultado + n, c.baldes[i].achados, (size_t)c.baldes[i].n * sizeof *resultado);
      n += c.baldes[i].n;
    }
    free(c.baldes[i].achados);
  }
  // Mesma ordem foreground: addons instalados, depois origem/scraper.
  for (int i = 0; i < snapshot->nExtras; i++) {
    if (!incompleta && extras[i].n > 0) {
      memcpy(resultado + n, extras[i].fontes, (size_t)extras[i].n * sizeof *resultado);
      n += extras[i].n;
    }
    free(extras[i].fontes);
  }
  free(c.baldes); free(c.isolado); pthread_mutex_destroy(&c.trava);
  pthread_mutex_destroy(&c.arm.trava);
  if (incompleta) { free(resultado); return -1; }
  *out = resultado; return n;
}
int addons_consulta_consultar(const AddonsConsulta *snapshot, const char *id, const char *tipo,
                              int fios, int (*cancelado)(void *), void *ctx, void *saida) {
  return consultaCapturadaFazer(snapshot, id, tipo, fios, cancelado, ctx, saida, 0);
}
int addons_consulta_consultar_parcial(const AddonsConsulta *snapshot, const char *id, const char *tipo,
                                      int fios, int (*cancelado)(void *), void *ctx, void *saida) {
  return consultaCapturadaFazer(snapshot, id, tipo, fios, cancelado, ctx, saida, 1);
}

// O fio do guia ja esta fora da UI. So o /stream do publicador exato,
// sem sondar manifesto, perguntar a outros addons, tentar aliases ou mudar
// o orcamento de segunda chance do pedido real. Reusa o parser, a validacao
// do JSON completo e os mesmos carimbos de origem de fioFontes.
int addons_consultar_vizinho(const char *id, const char *tipo, const char *base,
                             int (*cancelado)(void *), void *ctx, Stream **saida, uint64_t sessao) {
  if (!saida) return -1;
  *saida = NULL;
  if (!id || !*id || !nv_tipo_canal(tipo) || !base || !*base) return 0;
  BaldeFonte balde = {0};
  Consulta c = {.id = id, .tipo = tipo, .cancelado = cancelado, .ctx = ctx,
                .timeout = FONTECACHE_VIZINHO_S, .inicio = SDL_GetTicks(), .sessao = sessao,
                .congelada = 1, .vizinho = 1, .baldes = &balde, .nBaldes = 1};
  if (consultaCancelada(&c)) return -1;
  char alvo[NV_ADDON_URL_MAX], origem[NV_ADDON_URL_MAX];
  baseNormalizada(base, alvo, sizeof alvo);
  if (!alvo[0]) return 0;
  c.origens = capturarPedidos(sessao, &c.nOrigens, &c.versao);
  for (int i = 0; i < c.nOrigens; i++) {
    const AddonPedido *a = &c.origens[i];
    baseNormalizada(a->base, origem, sizeof origem);
    if (strcmp(origem, alvo)) continue;
    // O orcamento AIO e compartilhado com VOD. Nao gastar em especulacao.
    if (!a->ativo || !a->fonte || a->aio || addonstats_isolado_s(a->estatistica) > 0) break;
    balde.idx = i;
    pthread_mutex_init(&c.trava, NULL);
    RedePararEstado anterior = {0};
    if (cancelado && rede_parar_trocar) anterior = rede_parar_trocar(cancelado, ctx);
    fioFontes(&c);
    if (anterior.instalado) rede_parar_trocar(anterior.parar, anterior.usuario);
    pthread_mutex_destroy(&c.trava);
    break;
  }
  free(c.origens);
  if (consultaCancelada(&c) || c.versao != addons_versao()) { free(balde.achados); return -1; }
  *saida = balde.achados;
  return balde.n;
}

// Contagens da LISTA (nao da consulta), para "nao ha a quem perguntar".
// Contagens da LISTA (nao da consulta), para "nao ha a quem perguntar".
int addons_consultar_sessao(const char *id, const char *tipo, const char *base, int fios,
                     int (*cancelado)(void *), void *ctx, Stream **saida, uint64_t sessao) {
  Resumo rs = {0};
  int vod = tipo && !strcmp(tipo, "series");
  int n = consultar(id, tipo, base, fios, cancelado, ctx, saida, vod ? &rs : NULL, 0, sessao);
  if (vod && (rs.semResposta || rs.extraIncompleta)) { free(*saida); *saida = NULL; return -1; }
  return n;
}

static void resumoDaLista(Resumo *rs) {
  int i;
  memset(rs, 0, sizeof *rs);
  rs->valido = 1;
  rs->versao = versaoLista;
  rs->sessao = nv_perfil_sessao_ler();
  rs->instalados = nAddon;
  for (i = 0; i < nAddon; i++) {
    if (!addon[i].fonte) continue;
    rs->comFonte++;
    if (addon[i].ativo) rs->ligadosComFonte++;
  }
}

// Frases curtas, uma por causa. `responderam` conta so quem respondeu SEM
// fonte: quem trouxe fonte nao explica lista vazia (se ha fonte e a lista
// esta vazia, a causa e o descarte de torrent sem debrid, e quem diz isso e
// streams.c).
//
// CANAL TEM FRASE PROPRIA (issue #112). "nao tem este titulo" le como se o
// canal nao existisse no addon; o que o FrostView diz com {"streams":[]} e que
// AGORA nao ha link para ele — os mesmos canais voltam a ter fonte depois.
static int resumoPublicado(void) {
  // A lista tambem pode mudar depois do join, sem disparar outra busca.
  return !addons_ocupado() && resumo.valido && resumo.versao == versaoLista &&
         nv_perfil_fonte_atual(resumo.sessao);
}
int addons_busca_incompleta(void) {
  return resumoPublicado() && (resumo.semResposta || resumo.extraIncompleta);
}

static void addons_log765_scrapers(int term, int enq, int inst, int lig) {
  static int uTerm = -1, uEnq = -1, uInst = -1, uLig = -1;
  if (term == uTerm && enq == uEnq && inst == uInst && lig == uLig) return;
  uTerm = term; uEnq = enq; uInst = inst; uLig = lig;
  printf("[addons] #765: sem fontes addon — scrapers %d/%d, add-ons instalados=%d ligados=%d\n",
         term, enq, inst, lig);
  fflush(stdout);
}

// resumo.valido cai a cada pedido novo antes de alvoId mudar, entao resumo
// valido + alvoId e o par exato da busca publicada. O fio da busca escreve
// `resumo` ANTES do atomic_store de `estado` e so deixa de ser lido por ele
// depois do join: addons_estado() faz o join (acquire) e addons_ocupado() diz
// se ainda ha busca no ar. So com a UI sozinha em `resumo`/`alvoId` o trio
// (id, tipo, motivo) sai do mesmo resultado.
int addons_alvo_atual(char *id, unsigned nId, char *tipo, unsigned nTipo,
                      char *motivo, unsigned nMotivo) {
  (void)addons_estado();
  if (!resumoPublicado() || !nAddon || !alvoId[0] || !id || !nId) return 0;
  snprintf(id, nId, "%s", alvoId);
  if (tipo && nTipo) snprintf(tipo, nTipo, "%s", alvoTipo);
  if (motivo && nMotivo) {
    motivo[0] = 0;
    if (!addons_motivo_vazio(motivo, nMotivo)) motivo[0] = 0;
  }
  return 1;
}

int addons_motivo_vazio(char *dst, unsigned n) {
  return addons_motivo_vazio_dica(dst, n, NULL);
}

int addons_motivo_vazio_dica(char *dst, unsigned n, const char **dica) {
  const Resumo *r = &resumo;
  if (dica) *dica = NULL;
  if (!dst || !n || !resumoPublicado() || r->comFontes) return 0;
  // Um plugin vazio não desfaz uma recusa. Com mais de uma origem
  // possível, a orientação vale para a busca, sem atribuir uma causa única.
  if (r->falhasVod) {
    if (dica) *dica = i18n("Tente novamente mais tarde");
    if (r->falhasVod != r->consultados || r->causaVod < 0 || r->extraConsultada) {
      snprintf(dst, n, "%s", i18n("Não foi possível verificar"));
    } else if (r->causaVod == 429) {
      snprintf(dst, n, "%s", dica ? i18n("Limite atingido") :
               i18n("Muitas tentativas. Tente de novo mais tarde."));
    } else if (r->causaVod == 401 || r->causaVod == 403) {
      snprintf(dst, n, i18n("O provedor recusou (HTTP %d)"), r->causaVod);
      if (dica) *dica = i18n("Confira a conta ou a chave em Ajustes › Fontes e addons.");
    } else {
      snprintf(dst, n, i18n("Erro HTTP %d"), r->causaVod);
    }
    return 1;
  }
  // Ninguem respondeu e a TV esta sem internet: a culpa nao e do add-on.
  if (r->consultados && !r->responderam && r->semResposta && rede_saude_offline()) {
    snprintf(dst, n, "%s", i18n("A TV está sem internet."));
    if (dica) *dica = i18n("Confira a internet da TV e tente de novo.");   // lista vazia: nao ha outra
    return 2;
  }
  int canal = !strcmp(alvoTipo, "tv") || !strcmp(alvoTipo, "channel") ||
              !strcmp(alvoTipo, "channels") || !strcmp(alvoTipo, "live") ||
              !strcmp(alvoTipo, "iptv");
  PlugResumo plugins;
  plugins_resumo(alvoId, alvoTipo, &plugins);
  if (plugins.enfileirados) {
    addons_log765_scrapers(plugins.terminados, plugins.enfileirados,
                           r->instalados, r->ligadosComFonte);
    snprintf(dst, n, i18n("Plugins não encontraram fontes (%d de %d scrapers verificados)"),
             plugins.terminados, plugins.enfileirados);
  }
  // Other extra providers are absent from the Stremio summary. Let callers
  // use their generic source wording while one is active.
  else if (addons_origem_extra_ativa()) return 0;
  else if (!r->instalados || !r->comFonte)
    snprintf(dst, n, "%s", i18n("Nenhum add-on de fontes instalado"));
  else if (!r->ligadosComFonte)
    snprintf(dst, n, "%s", i18n("Os add-ons de fontes estão desligados"));
  else if (!r->consultados)
    return 0;
  else if (!r->semResposta && canal)
    r->responderam == 1
      ? snprintf(dst, n, i18n("%s não tem fonte para este canal agora"), r->vazio)
      : snprintf(dst, n, i18n("%d add-ons responderam: nenhum tem fonte para este canal agora"), r->responderam);
  else if (!r->semResposta)
    r->responderam == 1
      ? snprintf(dst, n, i18n("%s respondeu: não tem este título"), r->vazio)
      : snprintf(dst, n, i18n("%d add-ons responderam: nenhum tem este título"), r->responderam);
  else if (!r->responderam)
    r->semResposta == 1
      ? snprintf(dst, n, i18n("%s não respondeu"), r->mudo)
      : snprintf(dst, n, i18n("%d add-ons não responderam"), r->semResposta);
  else
    snprintf(dst, n, i18n("%d sem este título · %d sem resposta"),
             r->responderam, r->semResposta);
  return 1;
}

PlayEtapa addons_etapa_vazio(void) {
  const Resumo *r = &resumo;
  if (r->falhasVod)
    return r->causaVod == 429 ? PE_LIMITE
         : r->causaVod == 401 || r->causaVod == 403 ? PE_RECUSA : PE_DESCONHECIDA;
  return r->semResposta && !r->responderam ? PE_SEM_RESPOSTA : PE_VAZIO;
}

typedef struct {
  char id[64], tipo[16], base[NV_ADDON_URL_MAX];
  FontecacheEscopo escopo;
  Resumo resumo;
  int progresso;
} PedidoBusca;
static int cancelarBusca(void *u) {
  PedidoBusca *p = u;
  return atomic_load(&fioAbortar) || !nv_perfil_fonte_atual(p->escopo.sessao) || p->escopo.addons != addons_versao();
}
static void *buscar(void *u) {
  Stream *achados = NULL;
  int n;
  PedidoBusca *pedido = u;
  Resumo rs = pedido->resumo;
  marco("addons: consulta inicio");
  n = consultar(pedido->id, pedido->tipo, pedido->base, ADD_FIOS, cancelarBusca, pedido, &achados, &rs,
                pedido->progresso, pedido->escopo.sessao);
  if (n < 0) n = 0;
  // Only the original profile opening can publish or refill a cache.
  if (nv_perfil_fonte_travar(pedido->escopo.sessao)) {
    if (!cancelarBusca(pedido)) {
      resultadoQuando = SDL_GetTicks();
      resultadoCacheavel = n > 0 && rs.semResposta == 0 && !rs.extraIncompleta && !servidores_tem(pedido->id, pedido->tipo);
      resumo = rs;
      // So contagens: nem nome de add-on, nem titulo, nem endereco. `responderam`
      // ja e so quem respondeu sem fonte (com fonte conta em comFontes).
      printf("[fonte] resumo consultados=%d com_fontes=%d vazios=%d sem_resposta=%d recusas=%d causa=%d\n",
             rs.consultados, rs.comFontes, rs.responderam, rs.semResposta,
             rs.falhasVod, rs.causaVod);
      fflush(stdout);
      if (resultadoCacheavel && nv_tipo_canal(pedido->tipo))
        fontecache_canal_guardar(pedido->id, pedido->tipo, pedido->base, achados, n,
                                 pedido->escopo.sessao, pedido->escopo.geracao);
      resultado = achados; nResultado = n; achados = NULL;
      atomic_store(&estado, n ? ADD_PRONTO : ADD_VAZIO);
    } else atomic_store(&estado, ADD_PARADO);
    nv_perfil_sessao_destravar();
  } else atomic_store(&estado, ADD_PARADO);
  free(achados); free(pedido);
  atomic_store_explicit(&fioTerminou, 1, memory_order_release);
  return NULL;
}

// A busca real do alvo corrente vai a rede. Chamado com fioVivo == 0.
static void dispararBusca(void) {
  // Pedido real tem prioridade: o prefetch em curso (de OUTRO canal — o deste
  // teria sido adotado em addons_buscar) larga os addons que faltam.
  fontecache_ceder();
  estado = ADD_BUSCANDO;
  addonmodo_nova_busca();
  fioVivo = 1; atomic_store(&fioTerminou, 0);
  atomic_store(&fioAbortar, 0);
  progLimpar();
  progLigado = alvoVod();
  progPublicou = 0; progExtraPublicou = 0;
  progInicio = SDL_GetTicks();
  addons_capturar_escopo(&fioEscopo);
  snprintf(fioBase, sizeof fioBase, "%s", alvoBase);
  alvoBase[0] = 0;   // consumida: origem e do pedido, nao de sessao
  PedidoBusca *pedido = calloc(1, sizeof *pedido);
  if (pedido) {
    snprintf(pedido->id, sizeof pedido->id, "%s", alvoId);
    snprintf(pedido->tipo, sizeof pedido->tipo, "%s", alvoTipo);
    snprintf(pedido->base, sizeof pedido->base, "%s", fioBase);
    pedido->escopo = fioEscopo; pedido->progresso = progLigado;
    resumoDaLista(&pedido->resumo);
  }
  if (!pedido || pthread_create(&fio, NULL, buscar, pedido) != 0) {
    free(pedido); fioVivo = 0; progLigado = 0; estado = ADD_PARADO;
  }
}

// Diz de que addon o PROXIMO alvo veio. Chamar ANTES de addons_buscar; a
// busca seguinte consome e zera — origem e do pedido, nao de sessao.
void addons_definir_origem(const char *base) {
  snprintf(alvoBase, sizeof alvoBase, "%s", base ? base : "");
}

static void buscarPedido(const char *imdb, const char *tipo, int forcar) {
  int serie, renovar;
  char id[sizeof alvoId];
  if (!imdb || !*imdb || usbvideos_e_id(imdb)) return;   // O30: o arquivo do pendrive nao sai da TV
  stream_filtro_tipo(tipo);
  stream_folha_canal(nv_tipo_canal(tipo));
  if (!nv_tipo_canal(tipo)) fontecache_sair_guia();
  if (jfid_e(imdb)) {
    // PERSONAL SERVER ITEM. No addon, no source cache, no "where to watch":
    // the target is already the exact movie/episode item on that server.
    if (fioVivo) {
      snprintf(pendId, sizeof pendId, "%s", imdb);
      snprintf(pendTipo, sizeof pendTipo, "%s", tipo ? tipo : "movie");
      pendRenovar = forcar;
      pendBase[0] = 0;
      atomic_store(&fioAbortar, 1);
      stream_invalidar("pending personal-server target");
      return;
    }
    invalidarResumo();
    adotado = 0;
    snprintf(alvoId, sizeof alvoId, "%s", imdb);
    snprintf(alvoTipo, sizeof alvoTipo, "%s", tipo && *tipo ? tipo : "movie");
    alvoBase[0] = 0;
    stream_definir_lista(NULL, 0);
    jfAlvo = servidores_fontes_pedir(alvoId);
    estado = jfAlvo ? ADD_BUSCANDO : ADD_VAZIO;
    return;
  }
  jfAlvo = 0;
  if (idbase_e_imdb(imdb))
    ondever_pedir(imdb, tipo && (!strcmp(tipo, "tv") || !strcmp(tipo, "series")), 0);
  // Recusa de conta do debrid vale por busca: a nova volta a tentar todos.
  debrid_nova_busca();
  if (!fioVivo && !nAddon && !addons_origem_extra_ativa()) { stream_definir_lista(NULL, 0); resumoDaLista(&resumo); estado = ADD_VAZIO; return; }
  // Only IMDb has a known episode convention. Custom IDs are opaque, including
  // videos[].id values without a numeric suffix: never append an episode.
  serie = tipo && !strcmp(tipo, "series");
  if (serie && idbase_e_imdb(imdb) && !idbase_tem_episodio(imdb))
    snprintf(id, sizeof id, "%s:1:1", imdb);
  else
    snprintf(id, sizeof id, "%s", imdb);
  // O CARIMBO E O ID QUE VAI AOS ADDONS (bloqueador 2.0.3, TCL do dono). O
  // detalhe aberto antes de a lista de episodios chegar carimba o id cru
  // ("tt8714904"; app.c idDoAlvo) e a pergunta sai como "tt8714904:1:1"; o
  // player confere "tt8714904:1:1", acha a lista "de outro alvo" e descartava
  // as 28 fontes do MESMO episodio ("episode changed"). Quem pediu carimbou o
  // id cru agora mesmo; aqui ele vira o que de fato foi perguntado.
  if (strcmp(id, imdb)) stream_definir_alvo(id);
  if (fioVivo) {
    if (forcar || !escopoAindaAtual(&fioEscopo) || strcmp(id, alvoId) ||
        strcmp(tipo ? tipo : "movie", alvoTipo) || (nv_tipo_canal(tipo) && strcmp(alvoBase, fioBase))) {
      snprintf(pendId, sizeof pendId, "%s", imdb);
      snprintf(pendTipo, sizeof pendTipo, "%s", tipo ? tipo : "movie");
      pendRenovar = forcar;
      snprintf(pendBase, sizeof pendBase, "%s", alvoBase);
      atomic_store(&fioAbortar, 1);
      // The running search is now obsolete; its partial list must not feed
      // Play while the new target waits for this worker to finish (#413).
      stream_invalidar("pending source target");
    } else {
      pendId[0] = pendBase[0] = 0;
      pendRenovar = 0;
      // O MESMO alvo, com a busca dele no ar, e a lista da tela nao e mais
      // dela: devolve o que ja chegou em vez de esperar (ou perder) — senao so
      // as fontes que chegarem daqui em diante entram (as de plugin, quase
      // sempre as mais lentas) e o automatico escolhe entre elas.
      if (progLigado && !stream_lista_do_alvo(id)) progRepublicar();
    }
    return;
  }
  // A busca repetida acima ainda pertence ao mesmo worker. Ele pode ter
  // publicado o motivo, mesmo antes do join na UI.
  invalidarResumo();
  // Um pedido novo desfaz a espera pelo prefetch do anterior; o prefetch em si
  // segue ou cede conforme o que vem abaixo.
  adotado = 0;
  snprintf(alvoId, sizeof alvoId, "%s", id);
  snprintf(alvoTipo, sizeof alvoTipo, "%s", tipo && *tipo ? tipo : "movie");
  // Pedir de novo a lista que ainda esta ativa e renovar/recarregar, inclusive
  // depois de falha de reproducao: esse pedido continua indo a rede.
  renovar = forcar || (stream_n() > 0 && stream_lista_do_alvo(alvoId));
  stream_definir_lista(NULL, 0);
  { int t = 0, e = 0;
    idbase_episodio(alvoId, &t, &e);
    debrid_definir_episodio(t, e); }
  if (alvoVod()) {
    FontecacheEscopo escopo;
    Stream *l;
    int n;
    Uint32 idade;
    addons_capturar_escopo(&escopo);
    if (renovar || servidores_tem(alvoId, alvoTipo)) fontecache_vod_apagar(alvoId, alvoTipo, alvoBase, &escopo);
    else if (fontecache_vod_pegar(alvoId, alvoTipo, alvoBase, &escopo,
                            &l, &n, &idade) == FC_ACERTO) {
      stream_definir_lista_idade(l, n, idade);
      free(l);
      alvoBase[0] = 0;
      estado = ADD_PRONTO;
      printf("[addons] %d fontes VOD reaproveitadas (%u ms)\n", n, (unsigned)idade);
      return;
    }
  }
  // O CACHE ANTES DA REDE. Canal que o guia engatilhou (ou que acabou de sair
  // do ar) responde daqui, sem fio nenhum; canal cujo prefetch esta na rede
  // AGORA e adotado — esperar o que ja esta a caminho e mais curto que repetir
  // as mesmas requisicoes, e addons_estado publica quando chegar.
  if (nv_tipo_canal(alvoTipo)) {
    Stream *l; int n; Uint32 idade;
    int r = fontecache_canal_pegar(alvoId, alvoTipo, alvoBase, &l, &n, &idade);
    if (forcar && r == FC_ACERTO) { free(l); r = FC_NADA; }
    if (forcar && r == FC_EM_CURSO) r = FC_NADA;
    if (r == FC_ACERTO) {
      printf("[addons] %s: %d fontes do cache\n", alvoId, n);
      stream_definir_lista_idade(l, n, idade);
      free(l);
      alvoBase[0] = 0;
      estado = n ? ADD_PRONTO : ADD_VAZIO;
      return;
    }
    if (r == FC_EM_CURSO) {
      printf("[addons] %s: prefetch em curso, esperando por ele\n", alvoId);
      // Nao ha fio real durante a adocao. Preserva a origem mesmo apos
      // addons_definir_origem(NULL) e em caso de resposta vazia.
      addons_capturar_escopo(&fioEscopo);
      snprintf(fioBase, sizeof fioBase, "%s", alvoBase);
      alvoBase[0] = 0;
      adotado = 1;
      estado = ADD_BUSCANDO;
      return;
    } }
  dispararBusca();
}

void addons_buscar(const char *imdb, const char *tipo) { buscarPedido(imdb, tipo, 0); }
void addons_buscar_renovar(const char *imdb, const char *tipo) { buscarPedido(imdb, tipo, 1); }
void addons_tentar_de_novo(void) {
  if (alvoId[0]) {
    char id[sizeof alvoId], tipo[sizeof alvoTipo];
    snprintf(id, sizeof id, "%s", alvoId);
    snprintf(tipo, sizeof tipo, "%s", alvoTipo);
    addons_buscar_renovar(id, tipo);
  } else addons_sondar_manifestos();
}

void addons_encerrar(void) {
  int juntarLeg;
  fontecache_encerrar();
  adotado = 0;
  if (fioVivo) pthread_join(fio, NULL);
  fioVivo = 0;
  progLigado = 0; progPublicou = 0;
  progLimpar();
  pthread_mutex_lock(&legTrava);
  legParar = 1; legGeracao++; juntarLeg = fioLegCriado;
  pthread_mutex_unlock(&legTrava);
  if (juntarLeg) pthread_join(fioLeg, NULL);
  pthread_mutex_lock(&legTrava);
  fioLegCriado = fioLegVivo = 0; legSubstituirLista(NULL, 0);
  pthread_mutex_unlock(&legTrava);
  free(resultado); resultado = NULL; nResultado = 0;
  estado = ADD_PARADO;
}

// As fontes de colecao da conta trazem addonId (o "id" do manifesto), nao a
// URL. So a sonda sabe o id, entao a resposta e vazia ate ela passar por
// aquele addon — quem chama tenta de novo depois.
const char *addons_base_por_id(const char *id) {
  const char *base = "";
  if (!id || !*id) return "";
  pthread_mutex_lock(&addonTrava);
  for (int i = 0; i < nAddon; i++)
    if (addon[i].id[0] && !strcmp(addon[i].id, id)) { base = addon[i].base; break; }
  pthread_mutex_unlock(&addonTrava);
  return base;
}

int addons_base_por_id_copiar(const char *id, char *base, unsigned tam) {
  int copiada = 0;
  if (!base || !tam) return 0;
  base[0] = 0;
  if (!id || !id[0]) return 0;
  pthread_mutex_lock(&addonTrava);
  for (int i = 0; i < nAddon; i++) if (addon[i].id[0] && !strcmp(addon[i].id, id)) {
    size_t n = strlen(addon[i].base);
    if (n < tam) { memcpy(base, addon[i].base, n + 1); copiada = 1; }
    break;
  }
  pthread_mutex_unlock(&addonTrava);
  return copiada;
}

AddonIdentidadeEstado addons_identidade_estado(const char *id) {
  AddonIdentidadeEstado estado = ADD_IDENTIDADE_AUSENTE;
  if (!id || !id[0]) return estado;
  pthread_mutex_lock(&addonTrava);
  for (int i = 0; i < nAddon; i++) {
    if (addon[i].id[0] && !strcmp(addon[i].id, id)) {
      estado = ADD_IDENTIDADE_PRONTA;
      break;
    }
    if (!addon[i].id[0]) {
      // Disabled addons outside discovery's parallel slots may never be
      // probed. An unknown disabled identity cannot keep a collection loading.
      if (addon[i].ativo && !addon[i].identidadeFalhou) estado = ADD_IDENTIDADE_PENDENTE;
      else if (estado != ADD_IDENTIDADE_PENDENTE) estado = ADD_IDENTIDADE_FALHOU;
    }
  }
  pthread_mutex_unlock(&addonTrava);
  return estado;
}

// Published configuration is copied before starting asynchronous requests.
int addons_carregar(const char *dirArte) {
  int r;
  pthread_mutex_lock(&addonTrava);
  r = carregarSemTrava(dirArte);
  pthread_mutex_unlock(&addonTrava);
  return r;
}

int addons_definir_lista(const AddonRemoto *nova, int n) {
  int r;
  pthread_mutex_lock(&addonTrava);
  r = definirListaSemTrava(nova, n);
  pthread_mutex_unlock(&addonTrava);
  return r;
}

int addons_adicionar(const char *nome, const char *urlManifest) {
  int r;
  pthread_mutex_lock(&addonTrava);
  r = adicionarSemTrava(nome, urlManifest);
  pthread_mutex_unlock(&addonTrava);
  return r;
}

int addons_alternar(int i) {
  int r;
  char base[NV_ADDON_URL_MAX] = "";
  pthread_mutex_lock(&addonTrava);
  if (i >= 0 && i < nAddon) snprintf(base, sizeof base, "%s", addon[i].base);
  r = alternarSemTrava(i);
  pthread_mutex_unlock(&addonTrava);
  if (base[0]) sync_sujar_addons(base);
  return r;
}

void addons_esquecer(void) {
  pthread_mutex_lock(&addonTrava);
  esquecerSemTrava();
  pthread_mutex_unlock(&addonTrava);
}

void addons_abrir_sessao(void) {
  uint64_t sessao = nv_perfil_sessao_ler();
  char perfil[24];
  snprintf(perfil, sizeof perfil, ":%d", perfis_ativo());
  pthread_mutex_lock(&addonTrava);
  statsEscopo = hashTexto(hashTexto(UINT64_C(14695981039346656037), sessao_usuario()), perfil);
  pthread_mutex_unlock(&addonTrava);
  addons_esquecer();
  fontecache_abrir_sessao();
  fontesmortas_definir_escopo(sessao_usuario(), perfis_ativo());
  pendId[0] = pendTipo[0] = pendBase[0] = alvoId[0] = alvoTipo[0] = alvoBase[0] = 0;
  pendRenovar = adotado = jfAlvo = 0;
  progLigado = progPublicou = progExtraPublicou = 0;
  progLimpar();
  memset(&resumo, 0, sizeof resumo);
  if (!fioVivo || atomic_load(&estado) != ADD_BUSCANDO) {
    free(resultado); resultado = NULL; nResultado = 0;
    if (!fioVivo) atomic_store(&estado, ADD_PARADO);
  }
  stream_invalidar("profile opened");
  pthread_mutex_lock(&legTrava);
  legId[0] = legTipo[0] = 0; legManter = 0; legSubstituirLista(NULL, 0);
  memset(legs, 0, sizeof legs); memset(&legExt, 0, sizeof legExt);
  hashDeUrl[0] = hashMedido[0] = 0; hashTam = 0;
  legGeracao++; legSessao = sessao;
  pthread_mutex_unlock(&legTrava);
  pthread_mutex_lock(&foraTrava); foraNome[0] = 0; pthread_mutex_unlock(&foraTrava);
}
