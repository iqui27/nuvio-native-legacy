// XTREAM CODES, como mais uma fonte de canais do guia.
//
// O QUE E: o formato de IPTV mais comum do mercado — um servidor, um usuario e
// uma senha. A API e HTTP puro em JSON:
//   <servidor>/player_api.php?username=U&password=P&action=get_live_categories
//   <servidor>/player_api.php?username=U&password=P&action=get_live_streams
// e o canal toca por uma URL previsivel, sem "criar link":
//   <servidor>/live/U/P/<stream_id>.m3u8
// (a mesma coisa que um M3U de Xtream traz linha a linha).
//
// POR QUE EXISTE: gente chegou com "I've tried putting my xtream address but
// nothing happens" — colava o servidor no campo "Portal IPTV" dos Ajustes, que
// e Stalker (portal + MAC), e nada acontecia. Este modulo e o irmao de
// stalker.c: mesma forma de cadastro por perfil, mesma entrega de canais ao
// guia (guia.c), mesma resolucao de URL na hora de tocar (app.c). O que muda
// e que aqui NAO HA token, NAO HA link que expira e NAO HA handshake — a URL
// e estavel e leva a credencial dentro.
//
// A CREDENCIAL E A URL. Usuario e senha viajam no caminho de toda URL de
// canal. Por isso: (1) mora em xtream-p<N>.txt, por perfil, nunca no pacote
// nem no git — ver a lista de exclusao em tools/arm.sh e tizen-art.sh; (2)
// nunca sai em printf — registro.c mostra o stdout NA TELA; (3) a tela de
// Ajustes so mostra o servidor e o usuario, a senha nunca volta em claro; (4)
// a URL do canal so existe na lista de fontes do player, que morre com ele —
// nao entra em favoritos, cache de catalogo nem progresso (o id "xtream:<n>"
// e o que se guarda).
#ifndef NV_XTREAM_H
#define NV_XTREAM_H

#include <time.h>
#include <stdint.h>

// ---------------------------------------------------------------- cadastro
void xtream_carregar(void);
int  xtream_configurado(void);          // servidor, usuario e senha presentes
int xtream_definir_servidor(const char *servidor);
int xtream_conta_definir(const char *servidor,const char *usuario,const char *senha);
void xtream_definir_usuario(const char *usuario);
void xtream_definir_senha(const char *senha);
void xtream_esquecer(void);
// Para a tela de Ajustes. O servidor sem esquema; o usuario inteiro (nao e
// segredo sozinho); a senha como "••••" com o tamanho real. Memoria do modulo,
// valida ate a proxima chamada.
const char *xtream_servidor_curto(void);
const char *xtream_usuario(void);
const char *xtream_senha_mascarada(void);

// Per-account connection policy: 0 Auto, 1 On, 2 Off. Unknown limits stay Off.
int xtream_conexoes_modo(void);
void xtream_definir_conexoes_modo(int modo);
int xtream_conexoes_limitadas(void);
// O mesmo, pela conta DONA do canal, e nao pela escolhida em Ajustes. 0 = o id
// nao e de Xtream ou a conta dele nao tem limite.
int xtream_canal_limitado(const char *id);
int xtream_url_limitada(const char *url);
/* Draft setup requests reuse the same proxy and serialized transport without
 * persisting credentials before confirmation. Never log returned bodies/URLs. */
char *xtream_consultar(const char *server, const char *user, const char *password,
                       const char *action, int seconds, int *status);
/* Background metadata has its own transport lane and keeps the caller's timeout. */
char *xtream_consultar_metadata(const char *server, const char *user, const char *password,
                               const char *action, int seconds, int *status);
int xtream_vod_url(const char *id, const char *ext, int episode, char *out, unsigned cap);
char *xtream_consultar_salvo(const char *action, int seconds, int *status);
void xtream_dados_copiar(char *server,unsigned ns,char *user,unsigned nu,char *password,unsigned np);

// ----------------------------------------------------------------- canais
typedef struct {
  char id[80];        // "xtream:<stream_id>"
  char nome[140];
  char logo[480];
  char categoria[64];
  char epgId[64];     // epg_channel_id do servidor, quando ha
} XtreamCanal;

// A mesma lista EM FLUXO (guia de TV): `cat` recebe as categorias na ordem do
// painel com a contagem de cada uma (antes de qualquer canal), `cb` cada canal
// (0 = parar). Sem vetor intermediario. Devolve o total do painel.
typedef struct {
  const char *id, *nome, *logo, *categoria, *epgId;
  int num;           // "num" do painel (0 = nao veio)
  int catOrdem;      // posicao da categoria na lista do painel
  int semCategoria;  // category id absent/unknown; preserve a real provider group named Outros
  int arquivo, arquivoDias;   // tv_archive (catch-up, v2)
  int kind;                  // 0 live, 1 movie, 2 series, 3 episode
  const char *url;            // Direct VOD URL, valid during the callback only.
} XtreamItem;
typedef int (*XtreamCb)(const XtreamItem *c, void *u);
int xtream_canais_cb(void (*cat)(const char *nome, int ordem, int n, void *u),
                     XtreamCb cb, void *u, int *total);
int xtream_canais_cb_sessao(void (*cat)(const char *, int, int, void *),
                     XtreamCb cb, void *u, int *total, uint64_t sessao);
// Baixa categorias + canais ao vivo e preenche `saida`. Devolve quantos; 0 sem
// cadastro ou sem resposta. BLOQUEIA: e do fio do guia.
int xtream_canais(XtreamCanal *saida, int max);
// Mesmo pedido, com a abertura do guia capturada antes de criar o worker.
int xtream_canais_sessao(XtreamCanal *saida, int max, uint64_t sessao);
// Por que a ULTIMA xtream_canais devolveu 0 (issue #112): XT_OK (respondeu,
// mesmo vazia, ou sem cadastro), XT_SEM_RESPOSTA, XT_RECUSOU (auth 0). O guia
// diz isso na tela; antes o "0" do Xtream sumia no meio dos canais dos addons
// e so o log sabia.
// XT_PAGINA (#158): respondeu, mas com uma pagina HTML (Cloudflare, WAF,
// portal cativo) em vez da lista — nao e senha errada, e a primeira versao
// dizia que era. XT_HTTP: respondeu 4xx/5xx que nao e de credencial; o codigo
// esta em xtream_ultimo_http (403 bloqueio, 429 rajada, 458 telas, 5xx painel).
enum { XT_OK, XT_SEM_RESPOSTA, XT_RECUSOU, XT_PAGINA, XT_HTTP };
int xtream_ultima_falha(void);
int xtream_ultimo_http(void);
// Quantos canais o servidor mandou na ULTIMA xtream_canais, mesmo os que nao
// couberam em `max` (o guia usa para dizer "Mostrando N de M").
int xtream_ultimo_total(void);

// ----------------------------------------------------------------- conta
// user_info do player_api.php (#158). Tudo opcional: -1/0/"" = nao veio.
typedef struct {
  int  valido;             // houve user_info na resposta
  int  http;               // status do pedido (0 = sem resposta)
  int  auth;
  char status[24];         // "Active", "Expired", "Banned", "Disabled"
  long long expira;        // epoch; 0 = sem vencimento
  int  conexoes, maxConexoes;
  int  teste;              // is_trial
  int  formatosDeclarados; // allowed_output_formats veio
  int  temM3u8, temTs;
  int  fusoS, temFuso;     // relogio do painel, em segundos a leste de UTC (catch-up)
} XtreamConta;
// Vai a rede (BLOQUEIA: fio do guia) e guarda a copia. 1 se veio user_info.
int xtream_conta_ler(XtreamConta *c);
// A ultima copia, sem rede. 1 se valida.
int xtream_conta(XtreamConta *c);
// So o parse, para os testes.
int xtream_conta_parse(const char *json, XtreamConta *c);
// O que a tela deve avisar sobre a conta em `agora` (epoch).
enum { XA_NADA, XA_RECUSOU, XA_EXPIRADA, XA_DESATIVADA, XA_TELAS_CHEIAS, XA_VENCE_LOGO };
int xtream_conta_aviso(const XtreamConta *c, long long agora);

// ------------------------------------------------------------ reproducao
int xtream_e_id(const char *id);
// Monta a URL do canal em `url`. Nao vai a rede: e so o cadastro + o id. 0
// quando o id nao e deste modulo ou nao ha cadastro.
int xtream_url(const char *id, char *url, unsigned n);
// Os formatos a tentar, em ordem ("m3u8"/"ts"), pelo que a conta declara e
// pelo que ja tocou nesta sessao. Devolve quantos (1 ou 2).
int xtream_formatos(const char *ext[2]);
// A URL com a extensao pedida.
int xtream_url_formato(const char *id, const char *ext, char *url, unsigned n);
// Avisa que esta URL tocou (loadCompleted): o formato dela vai primeiro nos
// proximos canais da sessao.
void xtream_formato_funcionou(const char *url);

// --------------------------------------------------------- grade curta
// get_short_epg de UM canal (#158): sem o XMLTV inteiro. `titulo` ja
// decodificado do base64. xtream_epg_curto BLOQUEIA (rede); devolve quantos,
// ou -1 em falha (status HTTP em *status, 0 = sem resposta).
typedef struct { time_t ini, fim; char titulo[112]; } XtreamProg;
int xtream_epg_curto(const char *id, XtreamProg *out, int cap, int *status);
// Retry-After (s) da ultima resposta do painel; 0 = nao veio.
int xtream_ultimo_retry_after(void);
int xtream_epg_parse(const char *json, XtreamProg *out, int cap);
// A grade XMLTV do proprio provedor (<servidor>/xmltv.php), que e onde o
// epg_channel_id de cada canal existe (#158). Leva a credencial: nunca em log.
// 0 sem cadastro, ou na Samsung com painel http (bloqueado, ver xtream.c).
int xtream_url_xmltv(char *url, unsigned n);

void xtream_fonte_selecionar(unsigned id);
int xtream_fonte_configurado(unsigned id);
int xtream_fonte_canais(unsigned id, XtreamCanal *out, int max, uint64_t sessao);
int xtream_fonte_canais_cb(unsigned id, void (*cat)(const char *, int, int, void *),
                         XtreamCb cb, void *u, int *total, uint64_t sessao);
int xtream_fonte_xmltv(unsigned id, char *out, unsigned n);
int xtream_fonte_total(unsigned id);
int xtream_fonte_estado(unsigned id, int *http);
void xtream_fonte_esquecer(unsigned id);
// Editar uma conta: a senha nunca sai daqui, e senha vazia em `definir` mantem a atual.
void xtream_fonte_dados(unsigned id, char *server, unsigned ns, char *user, unsigned nu);
int xtream_fonte_definir(unsigned id, const char *server, const char *user, const char *password);
int xtream_formatos_canal(const char *id, const char *ext[2]);
int xtream_conta_canal(const char *id, XtreamConta *out);
int xtream_fonte_conta(unsigned id, XtreamConta *out);   // xtream_conta of account `id`
void xtream_formato_canal_funcionou(const char *id, const char *url);
void xtream_fontes_invalidar(void);
#endif
