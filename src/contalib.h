#include "arteurl.h"
// Biblioteca e vistos DA CONTA — as duas superficies que o sync baixava e
// jogava fora.
//
// O DEFEITO QUE ISTO CONSERTA (issue do @Haylefal, LG webOS 4): "Library is
// empty and not carrying over from other instances running on other devices.
// Top right of library says 'Local'." Estava certo: `puxarSoLeitura` em sync.c
// chamava `sync_pull_library` e `sync_pull_watched_items`, CONTAVA as linhas e
// liberava o corpo. A conta respondia, o numero entrava no resumo dos ajustes,
// e a tela de Biblioteca continuava mostrando so o que o Trakt tivesse trazido.
// Sem Trakt vinculado ela ficava vazia com o selo "LOCAL" — que era a unica
// parte honesta da tela.
//
// O CONTRATO, LIDO NO APP WEB e nao suposto (NuvioWeb-0.3.38-beta,
// js/core/profile/savedLibrarySyncService.js e watchedItemsSyncService.js):
//
//   biblioteca: RPC `sync_pull_library`, parametros
//               { p_profile_id, p_limit, p_offset } — paginada, o web usa
//               p_limit=500 e soma paginas ate uma vir incompleta.
//               Linha: { content_id, content_type, name, poster, poster_shape,
//               background, description, release_info, imdb_rating, genres,
//               addon_base_url, added_at }.
//   vistos:     RPC `sync_pull_watched_items`, parametros
//               { p_profile_id, p_page, p_page_size } — p_page comeca em 1.
//               Linha: { content_id, content_type, title, season, episode,
//               watched_at }.
//
// E A CORRECAO MAIS IMPORTANTE DE TODAS: `sync_pull_saved_library` NAO EXISTE,
// e nao e so "este servidor nao tem" — a funcao nao existe em lugar nenhum. O
// servico do web que se chama savedLibrarySyncService chama `sync_pull_library`.
// A secao 1.4 do PLANO-CONTA-SYNC.md lista "Biblioteca" e "Biblioteca salva"
// como duas superficies; sao a MESMA, e os parametros paginados que a tabela
// atribui a segunda (`p_limit`/`p_offset`) sao os da primeira. O codigo antigo
// tinha as duas metades separadas e as duas erradas: chamava
// `sync_pull_library` SEM p_limit/p_offset e `sync_pull_saved_library` (que
// responde PGRST202) COM eles.
//
// ONDE ESTE MODULO PARA: ele le e guarda, e sabe aplicar no catalogo. Ele NAO
// fala com a rede — quem busca e sync.c, no fio dele, e entrega o corpo cru
// aqui no fio principal (mesma disciplina do colBlob/catHomeBlob). Assim este
// arquivo compila e e testado sem SDL, sem rede e sem descoberta.
#ifndef NV_CONTALIB_H
#define NV_CONTALIB_H

// Teto de itens guardados. NAO e arbitrario: cada item abaixo custa ~1,5 KB, e
// cada um que falta no catalogo vira um CatItem de ~15 KB (contalib_aplicar_
// catalogo). Esta TV ja bateu no teto de 128 MiB do WebAssembly com o catalogo
// publicado (TIZEN-MEMORIA.md). 500 itens sao ~750 KB aqui, alocados SO quando
// existe conta, e e o tamanho de pagina do app web (p_limit=500).
//
// ERA 200, E FOI O ISSUE DO Owlphibia29: "o contador nunca passou de 205; o que
// eu adiciono agora nao aparece nem substitui os antigos". 200 da conta + os
// poucos salvos locais/Trakt que estavam no catalogo = 205, e o corte era feito
// na ordem da resposta, que nao e a de adicao — o titulo novo era o que caia.
// Agora o corte, quando existe, guarda os MAIS RECENTES por `added_at` e o log
// diz quantos ficaram de fora.
#define CONTALIB_MAX        500
// Paginacao de `sync_pull_library`, como o web faz: paginas de CONTALIB_PAGINA
// ate uma vir incompleta. So assim da para saber quais sao os mais recentes
// quando a conta tem mais que o teto — o servidor nao promete ordem. Ate
// CONTALIB_PAGINAS paginas (10000 linhas, ~10 MB de corpo transitorio no fio do
// sync). Passou disso, o conjunto incompleto e DESCARTADO e o log diz; por isso
// o teto e folgado: com 4 paginas, 2000 salvos ja ficavam sem biblioteca.
#define CONTALIB_PAGINA     500
#define CONTALIB_PAGINAS    20
// Vistos custam 88 bytes cada; o teto aqui pode ser folgado.
#define CONTALIB_VISTO_MAX  2700
// Paginacao de `sync_pull_watched_items`, como o web (pullRemoteWatchedItems,
// watchedItemsSyncService.js:146): paginas de 900 ate uma vir incompleta. Era
// SO a primeira: a conta do issue #199 respondeu exatamente 900 linhas, uma
// pagina cheia — o resto nunca era pedido. Tres paginas cabem no teto acima.
#define CONTALIB_VISTO_PAGINA   900
#define CONTALIB_VISTO_PAGINAS  3

typedef struct {
  char id[24];        // content_id, "tt0111161"
  char tipo[8];       // "movie" | "series", ja normalizado
  char titulo[160];
  // poster com o teto de CatItem.poster (#433): cartaz de provedor com nota passa
  // de 500 caracteres. O fundo fica em 512, o tamanho do CatItem.backdrop que
  // ele alimenta; mais longo que isso e descartado com linha no registro.
  char poster[NV_ARTE_URL_MAX];
  char backdrop[512];
  char meta[96];      // release_info ("1994", "2008–2013")
  char genero[160];   // "Filme · Drama · Crime", ja composto
  long long addedMs;  // added_at, para a ordem "Ordem da lista"
  int  nota;          // imdb_rating em porcentagem; 0 = desconhecida
} ContaLibItem;

typedef struct {
  char id[64];                // CatItem.imdb: id de addon pode ser comprido
  char tipo[8];               // "movie" | "series" pelo content_type; "" = sem tipo (legado)
  int  temporada, episodio;   // 0 quando a linha e do TITULO inteiro
  long long vistoMs;
} ContaVisto;

// Bits de cat_tipos_do_id (catalogo.c): as copias do id no catalogo.
#define CONTALIB_TIPO_FILME 1   // alguma copia "movie"
#define CONTALIB_TIPO_OUTRO 2   // alguma copia serie ou de tipo incerto ("anime", vazio)
int cat_tipos_do_id(const char *id);
// O tipo efetivo de uma linha de visto: episodio = "series"; titulo = o
// content_type; titulo sem ele = "movie" so sem copia serie/incerta do id no
// catalogo, senao NULL (ambigua: nao marca nem filme nem serie).
const char *contalib_tipo_linha(const ContaVisto *v);

// Le a resposta de `sync_pull_library`. Devolve quantos itens entraram.
//
// -1 QUANDO A RESPOSTA FOI RECUSADA, e recusar faz parte do contrato: a regra 1
// da secao 1.6 do PLANO-CONTA-SYNC.md ("lista remota vazia nao e delecao") esta
// implementada aqui. Resposta que nao e array, ou array vazio com itens ja
// guardados, NAO substitui nada — uma resposta vazia pode ser perfil errado,
// 401 mal tratado ou o servidor fora do ar, e o web faz exatamente isto
// (`if (!remoteItems.length && localItems.length) return localItems;`).
int contalib_ler_biblioteca(const char *json);

// Idem para `sync_pull_watched_items`, com a mesma recusa de lista vazia.
int contalib_ler_vistos(const char *json);

// AS MESMAS LEITURAS EM DOIS TEMPOS. `preparar` so interpreta o corpo e roda em
// qualquer fio (o do sync, que acabou de baixa-lo); `adotar` roda no fio
// principal, decide com o estado daquele instante e consome o preparado. Ler
// e preparar + adotar. preparar devolve NULL so sem memoria; adotar(NULL) e -1,
// a mesma recusa de antes. `json` e o corpo que gerou o preparado.
typedef struct ContaBibPronta ContaBibPronta;
typedef struct ContaVistosPronta ContaVistosPronta;
ContaBibPronta *contalib_preparar_biblioteca(const char *json);
int contalib_adotar_biblioteca(ContaBibPronta *b, const char *json);
void contalib_soltar_biblioteca(ContaBibPronta *b);
ContaVistosPronta *contalib_preparar_vistos(const char *json);
int contalib_adotar_vistos(ContaVistosPronta *v);
void contalib_soltar_vistos(ContaVistosPronta *v);

// Quantos itens guardados continuam presentes no snapshot cru da biblioteca.
// So contagem para o registro de sync; nao altera estado nem aceita/responde
// nada sobre a lista.
int contalib_mantidos_contar(const char *json);
int contalib_mantidos_prontos(const ContaBibPronta *b, const char *json);
int contalib_n(void);
const ContaLibItem *contalib_item(int i);   // NULL fora da faixa
int contalib_n_vistos(void);
const ContaVisto *contalib_visto(int i);

// 1 quando a CONTA ja respondeu com pelo menos um item de biblioteca. E o que
// decide o selo de origem da tela de Biblioteca: sem isto o selo diria "CONTA"
// enquanto a conta ainda nao respondeu, que e a mesma familia de mentira do
// "NUVIO" cravado que ele tinha antes.
int contalib_tem_conta(void);

// Marca os itens da conta no catalogo (naLista) e acrescenta os que faltam.
// Devolve quantos itens do catalogo ficaram marcados. FIO PRINCIPAL apenas —
// mexe no vetor que o desenho le.
//
// Complete nonempty replacements clear previous account membership during
// parsing. Empty responses remain non-destructive; provider bits survive.
int contalib_aplicar_catalogo(void);

// Reaplica se o catalogo foi TROCADO desde a ultima aplicacao. Chamar por
// quadro; custa uma comparacao de inteiro e um strcmp de 16 bytes no caso
// comum.
//
// POR QUE PRECISA EXISTIR. A descoberta republica o catalogo inteiro
// (cat_definir_tudo) varias vezes por ciclo, e cada republicacao apaga tudo que
// nao veio dela — inclusive os itens da conta que este modulo acrescentou. Sem
// reconciliacao a biblioteca funcionava por ~20 s no arranque e voltava a ficar
// vazia quando a descoberta terminasse, que e o pior dos defeitos possiveis:
// intermitente e sem log.
void contalib_reconciliar(void);

// Alimenta o historico do catalogo (cat_historico_definir_id) com os vistos da
// conta. Devolve quantos titulos foram marcados. FIO PRINCIPAL apenas.
//
// SO LINHAS DE TITULO INTEIRO, sem season/episode. E a mesma regra que
// trakt.c ja aplica ao ler /sync/history (ele pula a linha que tem "episode"):
// o historico daqui responde "esta obra esta marcada como vista?", e um
// episodio nao responde isso por uma serie de oito temporadas.
int contalib_aplicar_vistos(void);
// Para o LOG por fonte (vistoep_fonte_log): quantas linhas de EPISODIO a conta
// tem para este titulo no ultimo pull, e em `*desmarcados` (pode ser NULL)
// quantas delas estao como NAO vistas no mapa desta TV. Qualquer fio.
int contalib_vistos_do_titulo(const char *id, int *desmarcados);
// Filtros do jornal da conta (contapend.h), ligados por app.c: 1 = a linha
// remota fica de fora porque a pessoa tirou/desmarcou o item nesta TV depois
// dela. NULL desliga (os testes deste modulo nao ligam).
// O filtro de visto recebe o TIPO da linha (contalib_tipo_linha): o titulo do
// filme e o da serie de mesmo id sao julgados cada um pela entrada da sua obra.
void contalib_filtros(int (*lista)(const char *id, long long ms),
                      int (*visto)(const char *id, const char *tipo, int t, int e, long long ms));

void contalib_esquecer(void);

// --- SEMENTES DO "A SEGUIR" DA CONTA (issue #199) ----------------------------
// Uma por serie dos vistos da conta: o proximo episodio depois do visto que
// ancora (o mais alto, ou o mais recente com `doMaisAlto` 0 — o ajuste
// nextUpFromFurthestEpisode). Episodios seguintes que a conta JA marcou como
// vistos sao pulados (resolveNextUpEpisode, homeScreen.js:11973). Mais recente
// primeiro, ate `max`. E selectNextUpProgressCandidates com
// includeWatchedItemSeeds (homeScreen.js:11786), sem o corte de 60 dias, que o
// web so aplica com a fonte Trakt.
//
// O episodio sugerido aqui pode nao existir (fim da temporada, fim da serie):
// quem confere e o enfeite (trakt.c), no meta do Cinemeta.
//
// Pode ser chamada de QUALQUER fio: copia sob a trava que contalib_ler_vistos
// e contalib_esquecer tambem tomam para trocar o vetor.
typedef struct {
  char id[64];
  int  temporada, episodio;   // o episodio SUGERIDO, nao o visto
  long long vistoMs;          // quando o episodio-ancora foi visto
} ContaSemente;
// Validade do retrato dos vistos: 24 h. Passou disso sem um pull bom (rede fora,
// 401), o "a seguir" da conta nao e confiavel e a funcao abaixo devolve -1.
#define CONTALIB_VISTOS_VALIDADE_S (24 * 3600)
// Devolve -1 quando os vistos nao foram puxados ou estao velhos.
int contalib_sementes_a_seguir(ContaSemente *saida, int max, int doMaisAlto);
// Sobe quando contalib_ler_vistos trouxe vistos DIFERENTES dos guardados. O
// sync refaz o "Continuar assistindo" so entao: o "a seguir" da conta depende
// deles, e os vistos costumam chegar depois da primeira montagem da fileira.
unsigned contalib_vistos_revisao(void);

// A regra acima sobre um vetor qualquer, sem trava — para o teste.
int contalib_sementes_de(const ContaVisto *v, int n, ContaSemente *saida, int max,
                         int doMaisAlto);

#endif
