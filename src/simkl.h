// SIMKL COMO FONTE DE "CONTINUAR ASSISTINDO" E DESTINO DO "+" (issue #110).
//
// O relato: "consigo vincular o Simkl em Ajustes, mas ele nao e usado no
// Continuar assistindo nem na watchlist — so aparecem Nuvio e Trakt". Era
// verdade: simklauth.c guardava o token e o unico consumidor era a aba Listas
// da Biblioteca. Este modulo e o paralelo de trakt.c para as duas coisas que o
// relato pede, e so elas.
//
// ROTAS, TODAS CONFERIDAS NA DOCUMENTACAO OFICIAL em 22/09/2026
// (https://simkl.docs.apiary.io, congelada, e https://api.simkl.org, a nova):
//   GET  /sync/activities                 carimbos por lista; "chame primeiro"
//   GET  /sync/playback                   pausados (<80%) de todos os tipos —
//                                         "Useful for Continue Watching rails"
//   DEL  /sync/playback/{id}              apaga um pausado pelo id do registro
//   GET  /sync/all-items/shows/watching   series em "watching", com o campo
//                                         next_to_watch ("S01E05")
//   GET  /sync/all-items/anime/<estado>   anime e um TERCEIRO tipo (raiz e
//                                         objeto interno "anime"): os mesmos
//                                         endpoints, o mesmo envelope
//   GET  /sync/all-items/{movies|shows}/plantowatch
//   POST /sync/add-to-list                {"movies":[{"to":"plantowatch",
//                                          "ids":{"imdb":".."}}]}
//   POST /sync/history                    marcar visto (conferido em 22/09 em
//                                         api.simkl.org/api-reference/simkl/
//                                         add-to-history e guides/mark-as-
//                                         watched): shows[{ids,seasons[{number,
//                                         episodes[{number}]}]}]; filme em
//                                         movies[{ids}]; serie so com ids marca
//                                         todos os episodios
//   POST /sync/history/remove             desmarcar, MESMA forma (remove-from-
//                                         history). Sem seasons tira o titulo
//                                         da biblioteca do Simkl;
//                                         a doc nova diz que e o caminho
//                                         canonico de "Remove from list" (o
//                                         `to:"remove"` do add-to-list existe
//                                         mas e NAO documentado — nao usado)
// Toda chamada leva client_id, app-name e app-version NA QUERY (a doc nova
// chama os tres de obrigatorios) e Authorization: Bearer. O `simkl-api-key` em
// cabecalho e alternativa documentada ao client_id da query; NAO e mandado
// porque na Samsung o pedido sai pelo fetch do navegador, e um cabecalho a
// mais e mais um nome que o CORS do servidor precisa aceitar. User-Agent sai
// de rede.c.
//
// Anime next_to_watch 12, "12" or "E12" uses absolute numbering. Cached provider videos
// map it to season/episode; missing mapping keeps a title-only CW entry.
// Paused anime uses tvdb_season/tvdb_number from /sync/playback.
// Scrobble (start/pause/stop) and history are declared below.
//
// MODELO DE FIOS: o de trakt.c. Leituras BLOQUEIAM e so sao chamadas do fio de
// descoberta (montarContinuar, montar); escritas do "+" e do "tirar da
// retomada" saem num fio proprio e o fio de desenho so le um estado.
#ifndef NV_SIMKL_H
#define NV_SIMKL_H
#include "catalogo.h"
#include "farolsinal.h"
#include "perfildados.h"
#include "simkleps.h"
#include "vistoep.h"
#include <stddef.h>
#include <time.h>
#include <stdint.h>

// 1 quando ha token do Simkl nesta TV (vinculo feito em Ajustes).
int simkl_ativo(void);
int simkl_aguardando(void);

// Snapshot mensal da tela Perfil e Stats. A leitura de JSON e separada da
// rede para os testes cobrirem a forma oficial de /users/settings e
// /sync/all-items. `agora` escolhe o mes mostrado.
int simkl_perfil_ler(const char *settings, const char *itens,
                     PerfilDados *saida, time_t agora);
int simkl_perfil(PerfilDados *saida);  // bloqueia; chamar de worker

// A frase honesta para quando a opcao escolhida e o Simkl e nao ha vinculo.
// Chave de idioma_tab.h; quem desenha passa por i18n como qualquer texto.
#define SIMKL_VINCULE "Vincule o Simkl em Ajustes"
// SIMKL_VINCULE quando a opcao pede Simkl e nao ha token; NULL quando esta
// tudo certo (ou quando a opcao nao e Simkl — `querSimkl` 0).
const char *simkl_aviso_sem_vinculo(int querSimkl);

// --- leitores PUROS (sem rede), publicos para o teste -------------------------

// GET /sync/playback -> itens da fileira. `ids` recebe o id do REGISTRO de
// playback (o que o DELETE pede), na mesma posicao do item; pode ser NULL.
// Item sem ids.imdb nao entra: sem imdb nao ha arte, fonte nem retomada.
int simkl_ler_playback(const char *json, CatItem *dst, long long *ids, int max);
int simkl_ler_playback_ids(const char *json, CatItem *dst, long long *ids,
                           long long *simklIds, int max);

// GET /sync/all-items/<shows|anime>/watching -> o PROXIMO episodio de cada
// serie ou anime (next_to_watch "S02E05"), com progresso 0 e o last_watched_at
// como instante. Serie sem next_to_watch (em dia com o que foi ao ar) nao entra.
int simkl_ler_assistindo(const char *json, CatItem *dst, int max);

// GET /sync/all-items/<movies|shows|anime>/plantowatch -> itens com
// naLista = 1. `serie` = 0 le "movies"; 1 le "shows" e "anime".
int simkl_ler_plantowatch(const char *json, int serie, CatItem *dst, int max);

// Corpo e rota do "+" (adicionar = 1) e do "-" (0). 1 quando montou; 0 para id
// que nao e um tt do IMDb (o corpo iria com lixo dentro).
int simkl_corpo_lista(char *dst, size_t tam, const char *imdb,
                      const char *tipo, int adicionar);
const char *simkl_rota_lista(int adicionar);

// --- leituras de rede: BLOQUEIAM, so do fio de descoberta ---------------------

// Pausados + "a seguir", mais recente primeiro, ja com arte. Devolve 0 sem
// vinculo. Pula a rede quando /sync/activities responde igual a ultima vez
// (a doc manda nao baixar all-items "on a timer").
int simkl_continuar(CatItem *saida, int max);
// O id ("tt:S:E") e um "a seguir" do Simkl da ultima leitura (progresso 0).
int simkl_e_a_seguir(const char *id);

// O Plan to Watch inteiro (filmes e series), com naLista = 1.
int simkl_plantowatch(CatItem *saida, int max);
// 1 depois que uma leitura do Plan to Watch desta sessao foi aplicada a `ptw`.
// Escritas locais marcam o titulo escrito, mas nao substituem essa leitura
// inicial como prova para remover outros titulos.
int simkl_plantowatch_pronto(void);
// 1 so quando essa leitura e completa, sem corte de capacidade/parse, e a copia
// da biblioteca foi conferida com o Simkl nesta sessao. Ausencia so e prova
// de remocao ja satisfeita com este bit; cache velho ou indisponivel nao vale.
int simkl_plantowatch_conclusivo(void);
// 1 quando a presenca de `imdb` tem prova suficiente para uma remocao
// destrutiva: presenca em leitura atual e integralmente parseada, mesmo que
// a saida da tela esteja cortada, ou escrita de adicao confirmada nesta sessao.
int simkl_plantowatch_remocao_provada(const char *imdb);
// 1 quando `imdb` estava no Plan to Watch na ultima leitura (ou foi posto la
// por este app depois dela). E so indice local; para escrita destrutiva ver
// simkl_plantowatch_remocao_provada.
int simkl_na_plantowatch(const char *imdb);

// --- historico visto do Simkl de OUTRO perfil desta TV (issue #643) ----------

// Um titulo que a pessoa terminou, com a hora ORIGINAL do watched_at (nao a
// da importacao). Filme: temporada/episodio 0; episodio: T:E do ep visto.
typedef struct {
  char imdb[24], tipo[8], titulo[160], poster[NV_ARTE_URL_MAX];
  int temporada, episodio;
  long long quando;          // epoch s
} SimklVisto;

// Corpo de /sync/all-items/all/completed (com episode_watched_at=yes): um
// objeto {"movies":[...],"shows":[...],"anime":[...]}. Filme vira um item
// por titulo (last_watched_at); serie/anime vira um por episodio visto
// (watched_at). Mais novo primeiro; o mesmo episodio duas vezes conta um
// (fica o mais novo). ATE 24 titulos por chamada — e a fileira do amigo, nao
// um arquivo.
int simkl_ler_vistos(const char *json, SimklVisto *dst, int max);

// Helpers puros (Onda 3 B) para detectar alteracao de rated_at em /sync/activities
// e extrair notas pessoais de /sync/ratings (-1 em JSON invalido/truncado).
int simkl_atividades_notas_mudaram(const char *velho, const char *novo);
int simkl_ler_notas(const char *json, FarolNotaSync *dst, int max,
                    char *maisNovaOut, size_t maisNovaCap);

// O visto de OUTRO perfil desta conta, LENDO O ARQUIVO DO PERFIL PEDIDO
// (simkl-p<N>.txt) sem copiar o token para o perfil ativo nem mexer no estado
// de simklauth. Returns the mutex-protected cache immediately; a worker checks
// completed activities and merges date_from updates into 24 persisted items.
// 0 = no cached history yet. HTTP failures retain the last successful cache.
int simkl_vistos_perfil(int perfil, SimklVisto *dst, int max);
unsigned simkl_vistos_revisao(void);

// --- escritas: NAO bloqueiam --------------------------------------------------

// Estados de uma escrita, com os MESMOS numeros que ctxmenu.c usa para o
// Trakt (CTX_PENDENTE = 1, CONFIRMADA = 2, FALHA = 3).
enum { SMK_OP_NENHUMA = 0, SMK_OP_PENDENTE, SMK_OP_CONFIRMADA, SMK_OP_FALHA };

// Poe (1) ou tira (0) o titulo do Plan to Watch, num fio. 1 quando a escrita
// saiu; 0 sem vinculo, com outra escrita no ar, ou — no "-" — quando o titulo
// nao esta no Plan to Watch conhecido. Nesse ultimo caso nada e mandado DE
// PROPOSITO: /sync/history/remove sem temporadas apaga o titulo da biblioteca
// INTEIRA do Simkl, historico de episodios vistos junto. Um "-" num titulo que
// esta nos Salvos por causa do Trakt ou da lista local, e que no Simkl esta
// em "completed", apagaria o que a pessoa assistiu.
int simkl_lista_tipo(const char *imdb, const char *tipo, int adicionar);
int simkl_lista_estado(void);
// Prova de criacao da ultima adicao. Hoje sempre 0: a resposta documentada do
// Simkl nao distingue criacao de item que ja estava na mesma lista.
int simkl_lista_criou(const char *imdb, const char *tipo);

// POST /sync/ratings (1 a 10), num fio. 0 sem vinculo ou imdb/nota invalidos.
int simkl_avaliar(const char *imdb, const char *tipo, int nota);
int simkl_avaliar_rev(const char *imdb, const char *tipo, int nota, int perfil, unsigned long long rev,
                      const char *hexDono, const char *vinculo, int conferirRemota);
int simkl_nota_vinculo(int perfil, char *out);
int simkl_nota_conta(int perfil, const char *vinculo, char *out, size_t tam);

// DELETE /sync/playback/<id> do item da fileira, num fio. `imdb` e a chave
// composta da fileira ("tt:S:E" ou "tt"). 0 quando nao ha id conhecido — o
// item nao veio do Simkl.
int simkl_playback_remover(const char *imdb);

// --- historico ("marcar como assistido") --------------------------------------

// Teto do lote por pedido. Uma temporada de anime passa de 64; 256 cobre
// qualquer temporada real e ainda cabe num corpo de ~5 KB.
#define SMK_LOTE_MAX 256

// Corpo de /sync/history (e /remove, mesma forma) para um lote de episodios,
// agrupado por temporada. 0 para id que nao e tt, lote vazio ou buffer curto.
int simkl_corpo_historico_eps(char *dst, size_t tam, const char *imdb,
                              const VistoPar *pares, int qtd);
// Corpo do titulo inteiro. Filme: movies[{ids}]. Serie marcada: shows[{ids}].
// Serie DESMARCADA precisa de `temporadas` (numeros), senao 0 — ver simkl.c.
int simkl_corpo_historico_titulo(char *dst, size_t tam, const char *imdb,
                                 const char *tipo, const int *temporadas,
                                 int nt, int visto);
const char *simkl_rota_historico(int visto);

// SINCRONAS, bloqueiam ate 20 s: so de um fio (visto.c). 1 = 2xx sem
// not_found; 0 sem vinculo, sem corpo ou recusado.
typedef struct {
  uint64_t sessao, geracao; char aut[400], cid[200], nome[120];
} SimklDestino;
int simkl_destino_capturar(SimklDestino *);
int simkl_episodios_marcar_destino(const SimklDestino *, const char *, const VistoPar *, int, int);
int simkl_titulo_marcar_destino(const SimklDestino *, const char *, const char *, const int *, int, int);
// Takes watched marks back. `origens[i]` is the Simkl episode behind the page's
// row `pares[i]` (vistoep_origem), and that one is removed: the page may number
// it in another way. Without an origin the page's number goes, unless Simkl may
// read it as another episode the person watched; that one is left out and does
// not fail the batch.
int simkl_episodios_desmarcar_destino(const SimklDestino *, const char *titulo, const VistoPar *pares,
                                      const VistoOrigem *origens, int n);
// Its body for the episodes with an origin, by entry and season.
int simkl_corpo_desmarcar_origens(char *dst, size_t tam, const VistoOrigem *o, int n);
int simkl_episodios_marcar(const char *imdb, const VistoPar *pares, int qtd, int visto);
int simkl_titulo_marcar(const char *imdb, const char *tipo, const int *temporadas,
                        int nt, int visto);

// A biblioteca do vinculo vive na memoria da sessao: simkl_biblioteca_iniciar
// (ao abrir o perfil) a traz em segundo plano — a copia guardada
// (simklbib.h) primeiro, e a rede so quando /sync/activities mudou. Nao
// bloqueia.
void simkl_biblioteca_iniciar(void);
// The same check for a show page: only when the last one is over 10 minutes old.
void simkl_biblioteca_conferir(void);
// The same for the Library screen: only when this app sent Simkl something since
// the last check. Does not block.
void simkl_biblioteca_renovar(void);
// The watched episodes of a show (regular or anime; `titulo` is "tt1234567" or
// "tmdb:1234", with no episode) in the library in memory,
// with both of Simkl's numbers, and when each was watched. No network. Returns
// how many, 0 when the show has none, -1 without a library for `sessao`. The
// caller frees *eps and *ms.
int simkl_eps_vistos(const char *titulo, SimklepsEp **eps, long long **ms, uint64_t sessao);
// Uma lista de estado da biblioteca, na forma de /sync/all-items/<tipo>/<estado>
// ({"<tipo>":[...]}, sem o historico de episodios): tipo "shows", "anime" ou
// "movies"; estado "watching", "plantowatch", "hold", "completed", "dropped".
// Bloqueia (fio de trabalho): a biblioteca conferida com o Simkl ha pouco.
// NULL sem vinculo ou sem biblioteca. free pelo chamador.
char *simkl_lista_corpo(const char *tipo, const char *estado);
// 1 enquanto algum fio de carga roda (tambem o de uma sessao ja encerrada,
// que so termina o pedido em voo e nao publica nada).
int simkl_biblioteca_carregando(void);

// --- scrobble do player (#459) ------------------------------------------------

// Mesma interface de trakt_scrobble (traktscrobble.h), decisao Simkl: `evento`
// e SCR_EV_*, `id` e "tt123" (filme) ou "tt123:T:E" (episodio), e a posicao,
// a duracao e o assistido sao em segundos. Manda /scrobble/start|pause|stop com
// a porcentagem, num fio (nunca bloqueia o desenho). Devolve a acao decidida
// (SCR_*); SCR_NADA sem vinculo, com id que nao e IMDb ou sem prova de
// reproducao. Pause aceita 80-90% sem visto. 401 desfaz o vinculo do perfil;
// 429/5xx/400 RATE_LIMIT abrem espera (30 s, dobra ate 5 min). Um STOP que
// nao chega cai em simkl_*_marcar; fica em disco ate confirmacao para retry.
int simkl_scrobble(int evento, const char *id, double posSeg, double durSeg,
                   double assistidoSeg, int assistiu);
// 1 quando o fio de envio nao tem nada pendente nem em voo (para o teste).
int simkl_scrobble_ocioso(void);
// Retoma stops persistidos do vinculo atual, no maximo uma tentativa a cada
// 30 s. Chamar do laco principal sem player aberto; rede continua no fio.
void simkl_scrobble_retentar(void);
// Espera ate `ms` o fio esvaziar. Stops sem resposta sobrevivem em disco.
void simkl_scrobble_drenar(unsigned ms);

// Esquece caches, tabelas e o estado do scrobble (logout, troca de perfil,
// desvincular). O token e de simklauth.c.
void simkl_esquecer(void);
void simkl_abrir_sessao(void);

// The new seasons of finished anime on Continue watching (simklnova.h). main.c
// hands the functions over once, at launch; without them there are none.
#include "simklnova.h"
typedef struct {
  int (*cartoes)(const SimklNovaItem *itens, int n, SimklNova *v, int max);
  void (*passar)(const SimklNovaItem *itens, int n, const SimklNovaFontes *f);
  int (*oculto)(const char *imdb, long long vistoMs);   // taken off the row since it was last watched
  int (*tocando)(void);                                 // nothing is looked up meanwhile
  int (*naoExibidos)(void);                             // 0 = the row leaves out what is not out yet
} SimklNovas;
void simkl_novas(const SimklNovas *f);

// THE WATCHED TITLES (simkltit.h), given by main.c as above. `montar` builds the
// list from the library and the next seasons known, off the drawing thread;
// `publicar` takes it, NULL = the library was forgotten.
typedef struct {
  void *(*montar)(const char *lib, const SimklNova *prox, int nProx);
  void (*publicar)(void *lista);
} SimklTitulos;
void simkl_titulos(const SimklTitulos *f);

#endif
