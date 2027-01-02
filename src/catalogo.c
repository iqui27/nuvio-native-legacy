#define NV_DUBLE_SESSAO
#define NV_DUBLE_CONTAPEND
#include "jfid.h"
#include "catalogo.h"
#include "idbase.h"
#include "armids.h"
#include "tendencia.h"
#include "artereserva.h"
// FRACO: os testes leves compilam catalogo.c sozinho (tests/catcache.sh e
// cinco irmaos) e nao querem historico de ordem nenhum. No app inteiro
// tendencia.c define a de verdade e vence esta.
__attribute__((weak)) void tend_registrar(const CatFileira *f, const CatItem *itens) { (void)f; (void)itens; }
__attribute__((weak)) int arte_reserva_registrar(const char *url, const char *imdb, int poster) { (void)url; (void)imdb; (void)poster; return 1; }
__attribute__((weak)) int servidores_visto(const char *id, const char *tipo) { (void)id; (void)tipo; return 0; }
#include "idioma.h"
#include "descoberta.h"
#include "progresso.h"
// O cache em disco depende destes tres: dados.h diz ONDE se pode gravar,
// sessao.h e perfis.h dizem DE QUEM e o que esta gravado. Ver a nota longa
// sobre caminhoCache mais abaixo.
#include "dados.h"
#include "androidcache.h"
#include "sessao.h"
#include "perfis.h"
#include "perfisessao.h"
#include <pthread.h>
#include <stdio.h>
#include <sys/stat.h>
#include <unistd.h>
#include <dirent.h>

static int mesmoTitulo(const char *a, const char *b);
static int cat_id_stream_locked(int indiceItem, int t, int e, char *dst, unsigned tam);
static ProgRegistro *lerProgresso(int *k);
static int aplicarProgressoEm(CatItem *v, int m, const ProgRegistro *regs, int k);
static int removidoVence(const CatItem *c, const void *u);

// --- QUEM PODE TROCAR O VETOR ------------------------------------------------
// Dois publicadores podem se encontrar: o fio da descoberta (cat_definir_tudo)
// e o fio que refaz so a fileira "Continuar assistindo" (cat_trocar_continuar,
// ver desc_refazer_continuar). A trava e so ENTRE publicadores — o desenho
// nunca a pega e segue lendo pelo protocolo de ordem de escrita: `n` zera
// antes de o ponteiro trocar, e o bloco velho nao e liberado na hora.
static pthread_mutex_t pubTrava = PTHREAD_MUTEX_INITIALIZER;

// ESPERA PELA TRAVA DE PUBLICACAO, MEDIDA. trylock primeiro: o caso normal
// (livre) nao paga relogio nenhum. So a espera real e cronometrada, e so a
// acima de 8 ms vira linha de log (no maximo uma por segundo) — e o que separa
// "o fio principal ficou parado esperando o catalogo" de "foi outra coisa".
// `catFioPrincipal` e preenchido por cat_quadro (que roda no fio de desenho).
#include <time.h>
static pthread_t catFioPrincipal;
static int catFioPrincipalOk;
double cat_relogio_ms(void) {
  struct timespec ts;
  clock_gettime(CLOCK_MONOTONIC, &ts);
  return (double)ts.tv_sec * 1000.0 + (double)ts.tv_nsec / 1e6;
}
// Quantos fios esperam por ela agora: quem copia o acervo por partes
// (cwCopiar) da a vez antes de pega-la de novo.
static int catEsperando;
static void catTravar(void) {
  double t0, ms;
  static double ultimoLog;
  if (pthread_mutex_trylock(&pubTrava) == 0) return;
  t0 = cat_relogio_ms();
  __atomic_add_fetch(&catEsperando, 1, __ATOMIC_RELAXED);
  pthread_mutex_lock(&pubTrava);
  __atomic_sub_fetch(&catEsperando, 1, __ATOMIC_RELAXED);
  ms = cat_relogio_ms() - t0;
  if (ms > 8.0 && t0 - ultimoLog > 1000.0) {
    ultimoLog = t0;
    printf("[perf] cat: espera de %.0f ms pela trava de publicacao (%s)\n", ms,
           catFioPrincipalOk && pthread_equal(pthread_self(), catFioPrincipal)
             ? "fio principal" : "outro fio");
    fflush(stdout);
  }
}
#include <string.h>
#include <strings.h>
#include <stdlib.h>
#ifdef NV_CAT_TEST_ANTES_TRAVA
// Teste (tests/catcorrida.c): outra troca de bloco entre a entrada e a trava.
extern void NV_CAT_TEST_ANTES_TRAVA(void);
#define CAT_TESTE_ANTES_TRAVA() NV_CAT_TEST_ANTES_TRAVA()
#else
#define CAT_TESTE_ANTES_TRAVA() ((void)0)
#endif
#ifdef NV_CAT_TEST_CACHE_MEIO
// Teste (tests/catcachecorrida.c): outro fio mexe no catalogo no meio da
// codificacao do cache.
extern void NV_CAT_TEST_CACHE_MEIO(void);
#define CAT_TESTE_CACHE_MEIO() NV_CAT_TEST_CACHE_MEIO()
#else
#define CAT_TESTE_CACHE_MEIO() ((void)0)
#endif
#ifdef NV_CAT_TEST_CW_MEIO
// Teste (tests/cwtrava.c): outro fio entra entre duas partes da copia de
// cat_trocar_continuar. Chamado sem trava nenhuma.
extern void NV_CAT_TEST_CW_MEIO(void);
#define CAT_TESTE_CW_MEIO() NV_CAT_TEST_CW_MEIO()
#else
#define CAT_TESTE_CW_MEIO() ((void)0)
#endif

// --- QUANDO O BLOCO VELHO PODE MORRER ----------------------------------------
// O bloco trocado fora morria na troca SEGUINTE. Isso protegia o leitor de UMA
// troca, e o desenho precisa de mais: ele pega `cat_item(i)->backdrop` no
// comeco do quadro e so o entrega a tex_obter_* mais adiante, e um quadro da C9
// passa de 100 ms. Duas trocas nesse meio — a publicacao por fileira do
// arranque, a montagem publicando junto do fio de "Continuar assistindo", ou
// um cat_acrescentar* de outro fio — e o bloco era liberado debaixo dele.
//
// Pior: eram TRES lixos (lixoTroca, lixoLote, lixoAcr), cada um liberado pela
// proxima troca DO SEU TIPO, e a guarda de "uma troca" nem sempre valia.
//
// O sintoma no campo (1.3.3, 1.4.1, 1.4.3, sempre logo depois de a home
// remontar com os catalogos dos addons):
//   [tex] decode falhou (Couldn't open ���̑C) tam=-1 magica=00000000: ���̑C
// `backdrop` e o PRIMEIRO campo do CatItem, entao o backdrop do item 0 — o
// destaque, o primeiro card de "Continuar assistindo" — e o primeiro byte do
// bloco, onde o alocador escreve os ponteiros dele depois do free. O cache de
// textura copiou esses bytes como caminho. tests/catvida.sh reproduz com ASan.
//
// Agora o bloco vai para uma lista unica e so e liberado por cat_quadro(), no
// fio de desenho, quando o quadro em que ele foi trocado ja TERMINOU. O mais
// recente e mantido sempre, para quem le fora do desenho continuar com a
// folga de uma troca que ja tinha. O teto existe para a memoria nao crescer se
// o desenho parar de virar quadro; bate-lo e sinal de algo muito errado.
#define CAT_APOSENTADOS_MAX 16
static CatItem *aposentados[CAT_APOSENTADOS_MAX];
static int nAposentados;

// Sob pubTrava.
static void aposentar(CatItem *bloco) {
  if (!bloco) return;
  if (nAposentados == CAT_APOSENTADOS_MAX) {
    static int avisou;
    if (!avisou) {
      avisou = 1;
      printf("[cat] %d blocos trocados sem virada de quadro; liberando o mais velho\n",
             CAT_APOSENTADOS_MAX);
      fflush(stdout);
    }
    free(aposentados[0]);
    memmove(aposentados, aposentados + 1,
            sizeof aposentados[0] * (size_t)(CAT_APOSENTADOS_MAX - 1));
    nAposentados--;
  }
  aposentados[nAposentados++] = bloco;
}

// Roda no comeco do quadro, entao tudo que esta na lista foi trocado durante um
// quadro que ja acabou. Sobra so o mais recente (a folga de uma troca).
void cat_quadro(void) {
  int k;
  if (!catFioPrincipalOk) { catFioPrincipal = pthread_self(); catFioPrincipalOk = 1; }
  catTravar();
  if (nAposentados > 1) {
    for (k = 0; k < nAposentados - 1; k++) free(aposentados[k]);
    aposentados[0] = aposentados[nAposentados - 1];
    nAposentados = 1;
  }
  pthread_mutex_unlock(&pubTrava);
}

int cat_blocos_aposentados(void) {
  int q;
  catTravar();
  q = nAposentados;
  pthread_mutex_unlock(&pubTrava);
  return q;
}

// Alocado conforme chega, nao dimensionado por um numero chutado.
static CatItem *itens;
static int n;
static CatFileira fils[CAT_FIL_MAX];
// Janelas do Sense continuam pertencendo à conta quando a Home oculta a fileira.
// Os marcadores seguem os índices de itens e são escritos sob pubTrava.
enum { ITEM_SENSE = 1, ITEM_OUTRA_FILEIRA = 2 };
static unsigned char itensSense[CAT_CAP_MAX];

static int fileiraSense(const char *chave) {
  return !strncmp(chave, CAT_PREFIXO_SENSE_USR, sizeof CAT_PREFIXO_SENSE_USR - 1);
}

static int fileiraDinamica(const char *chave) {
  return fileiraSense(chave) || !strncmp(chave, CAT_PREFIXO_FAROL, sizeof CAT_PREFIXO_FAROL - 1);
}

static void marcarJanela(unsigned char *marcas, int qtd, const CatFileira *f,
                         unsigned char marca) {
  if (f->ini < 0 || f->ini >= qtd || f->n <= 0) return;
  int fim = f->ini + (f->n < qtd - f->ini ? f->n : qtd - f->ini);
  for (int i = f->ini; i < fim; i++) marcas[i] |= marca;
}

static int vagaExtra(const CatItem *it) {
  return !it->imdb[0] && !it->titulo[0] && !it->tipo[0];
}
static int nFils;
static int nAlocado;
// LUGAR VAGO NO FIM DO BLOCO (23/12/2026). A cada catalogo publicado a fileira
// de amigos acrescenta os titulos do feed que faltam (cat_acrescentar_lote, no
// fio de desenho), e o bloco exato obrigava a copiar o acervo inteiro para
// somar meia duzia: 8 a 10 ms de um quadro de 72 ms na entrada da Home da TCL,
// de novo a cada republicacao. 64 e o feed inteiro (SV_EVENTOS_MAX). Pagina
// nunca escrita nao ocupa memoria; no WASM ocuparia, e la fica o bloco exato.
#ifdef __EMSCRIPTEN__
#define CAT_FOLGA_LOTE 0
#else
#define CAT_FOLGA_LOTE 64
#endif
// 1 enquanto o catalogo na tela veio do cache em disco, e nao da rede desta
// sessao. Ver a nota em catalogo.h.
static int veioDoCache;
static long long homeFrescaEm;   // relogio de parede; 0 = sem rede inteira conhecida

// Garante espaco para `quero` itens. Devolve 0 se nao deu (e o chamador segue
// com o que ja tinha, que e melhor que perder tudo).
static void garantirFaixas(int quantos);
static void zerarFaixas(int quantos);

static int garantirEspaco(int quero) {
  CatItem *novo;
  int alvo;
  if (quero <= nAlocado) return 1;
  if (quero > CAT_CAP_MAX) quero = CAT_CAP_MAX;
  alvo = nAlocado ? nAlocado * 2 : 64;
  while (alvo < quero) alvo *= 2;
  novo = realloc(itens, sizeof(CatItem) * (size_t)alvo);
  if (!novo) return 0;
  memset(novo + nAlocado, 0, sizeof(CatItem) * (size_t)(alvo - nAlocado));
  itens = novo;
  nAlocado = alvo;
  return 1;
}
static char dirGravacao[512];

// Episodios de todos os titulos numa fila unica de CAT_EP_MAX posicoes, com
// faixa por titulo. Uma matriz [titulo][episodio] gastaria memoria pelo pior
// caso em 40 titulos dos quais a maioria e filme e nao tem episodio nenhum.
// CAT_EP_MAX is shared with discovery; wrap invalidation remains unchanged.
//
// A POSICAO E A MEMORIA SAO SEPARADAS: epIni[] segue sendo a posicao na fila
// (e dela saem a volta e o CatEpToken), e epFaixa[posicao inicial] aponta para
// a memoria da faixa, contigua, num bloco alocado quando os episodios chegam.
// O vetor inteiro eram 5,9 MiB desde o arranque; uma sessao comum guarda
// algumas centenas de episodios. NENHUM BLOCO E SOLTO: cat_episodio devolve
// ponteiro para dentro dele (ver a nota da epTrava), e a volta so o reaproveita.
#define EP_BLOCO     1024
#define EP_BLOCO_MEU 512   // faixa maior vai para o bloco grande, de CAT_EP_MAX
typedef struct EpBloco { struct EpBloco *prox; int cap, usado; CatEp v[]; } EpBloco;
static EpBloco *epBlocos, *epGrande;
static CatEp *epFaixa[CAT_EP_MAX];
static EpBloco *epBlocoNovo(int cap) {
  EpBloco *b = calloc(1, sizeof *b + sizeof(CatEp) * (size_t)cap);
  if (b) b->cap = cap;
  return b;
}
// Memoria contigua para `qtd` episodios, sob epTrava. NULL = sem memoria. O
// bloco grande comporta sozinho uma volta inteira, entao nunca falta nele.
static CatEp *epReservar(int qtd) {
  EpBloco *b;
  if (qtd > EP_BLOCO_MEU) {
    if (!epGrande) epGrande = epBlocoNovo(CAT_EP_MAX);
    b = epGrande;
    if (b && b->cap - b->usado < qtd) b = NULL;
  } else {
    // Bloco novo entra no fim: depois da volta, a faixa reescrita primeiro e a
    // mais antiga, como no vetor unico, e nao a que a tela acabou de abrir.
    EpBloco **fim = &epBlocos;
    while (*fim && (*fim)->cap - (*fim)->usado < qtd) fim = &(*fim)->prox;
    if (!*fim) *fim = epBlocoNovo(EP_BLOCO);
    b = *fim;
  }
  if (!b) return NULL;
  b->usado += qtd;
  return b->v + b->usado - qtd;
}
static void epBlocosReusar(void) {   // a fila deu a volta (ou recomecou)
  for (EpBloco *b = epBlocos; b; b = b->prox) b->usado = 0;
  if (epGrande) epGrande->usado = 0;
}
// Faixas de episodio por titulo, do mesmo tamanho do vetor de itens — que
// agora cresce, entao estes tambem.
static int  *epIni, *epQtd, nEps;

// --- A TRAVA DOS EPISODIOS (#203) --------------------------------------------
// epIni/epQtd/nFaixas/nEps e o CONTEUDO dos episodios so se tocam com epTrava.
//
// A corrida, provada com TSAN no app inteiro: garantirFaixas (realloc de
// epIni/epQtd) rodava no fio de "Continuar assistindo" (cat_trocar_continuar,
// DEPOIS de soltar pubTrava) enquanto o desenho, sem trava nenhuma, fazia
// cat_n_episodios -> epQtd[i]. realloc que muda o bloco = leitura de memoria
// liberada no fio principal; e cat_definir_episodios (fio buscarEps, um por
// pagina de serie) escrevia epIni[i]/epQtd[i] no ponteiro que acabara de ser
// liberado = ESCRITA em heap liberado, que so explode depois, num free()
// qualquer (aquecer_pedir, os SIGSEGV de #271).
//
// Mutex e nao copia-na-escrita porque o que se guarda e pequeno e quente: o
// leitor pega a trava, le DOIS inteiros e solta (dezenas de ns sem disputa); o
// escritor mais longo e o memcpy de ate CAT_EP_MAX episodios.
// Nada de rede, disco, printf nem desenho dentro dela.
//
// ORDEM DAS TRAVAS (de fora para dentro; nunca o contrario):
//   contTrava (descoberta.c)  ->  pubTrava  ->  epTrava
// epTrava e FOLHA: com ela presa nao se chama nada que trave. histTrava
// (abaixo) nunca e tomada junto com pubTrava/epTrava. cat_n_episodios,
// cat_episodio e cat_episodios podem ser chamados com pubTrava presa (respeitam a ordem).
// As travas de fora deste arquivo que andam perto (verTrava em streams.c, a
// `trava` de vistoep.c) podem estar presas quando se pega epTrava; o contrario
// nunca acontece, porque com epTrava presa nao se sai de catalogo.c.
//
// O que o leitor recebe de cat_episodio e um ponteiro para dentro de um bloco,
// que nunca e liberado, entao guardar o ponteiro pelo quadro nao e uso
// de memoria liberada. Quem anda a partir dele precisa da quantidade da mesma
// publicacao: cat_episodios le os dois de uma vez. O conteudo de uma vaga so e reescrito quando o vetor
// da a volta (nEps + qtd > CAT_EP_MAX), e por isso a troca de catalogo NAO
// zera mais nEps — so as faixas. Ver cat_definir_episodios.
// O que RESTA (aceito, nao provado em TV): quem segura o ponteiro enquanto a
// vaga e reescrita na volta le texto misturado por um quadro. Nao e heap
// liberado e nao cresce; copiar para fora mudaria as 35 chamadas.
static pthread_mutex_t epTrava = PTHREAD_MUTEX_INITIALIZER;

typedef struct {
  int  ativo;
  char chaveFil[64];
  char imdb[64];
  int  temporada;
  int  episodio;
  char epVid[64];
} CatEpFixo;

#define CAT_EP_FIXO_MAX 128
static CatEpFixo epFixos[CAT_EP_FIXO_MAX];
// SOBE A CADA TROCA DO CATALOGO INTEIRO. Quem guarda um indice (a pagina de
// detalhe guarda) precisa saber que ele deixou de valer — e, no caso dos
// episodios, que a faixa dele foi ZERADA junto e ninguem vai repedir sozinho.
static unsigned catRevisao;
// Atomica (#203): sobe em fios diferentes (descoberta, "Continuar
// assistindo", o principal ao tirar um card) e e lida pelo desenho a cada
// quadro. O TSAN pegou cat_trocar_continuar x cat_revisao; o incremento
// nao-atomico de dois fios ainda podia perder uma subida — e uma subida
// perdida e a home que nao se reconstroi.
static void revisaoSobe(void) { __atomic_add_fetch(&catRevisao, 1u, __ATOMIC_RELEASE); }
// GERACAO DAS FAIXAS DE EPISODIO (2.0.3): sobe TODA vez que uma faixa e
// apagada — troca de bloco (zerarFaixas) e, principalmente, a VOLTA do vetor
// comum em cat_definir_episodios, que zera as faixas de TODOS os titulos sem
// mexer em catRevisao. Quem mostra episodios (detalhe, player) so repedia
// quando a revisao andava: a volta apagava a lista da serie aberta e ninguem
// a pedia de novo (TCL do dono, 08/10: pagina da serie aberta pela ilha sem
// os cartoes de episodio, e "[posplay] sem lista de episodios" no player).
// Desde 1a5d1670 a troca de catalogo nao zera mais nEps, entao a volta deixou
// de ser rara: acontece a cada CAT_EP_MAX episodios publicados na sessao.
static unsigned epGeracao;
// VERSAO DE CONTEUDO dos episodios (review #205, achado 4): sobe a CADA
// escrita — inclusive redefinir a mesma lista com a duracao preenchida (o
// metadado chega depois da fonte abrir) e tirar um item do meio. Para quem
// mantem CACHE derivado dos episodios (duracao esperada da fonte, player.c)
// recalcular em O(1). Nao confundir com epGeracao acima: aquela so sobe
// quando listas sao PERDIDAS (zerarFaixas, wrap do vetor comum) e faz quem
// mostra episodios REPEDIR pela rede.
static unsigned epVersao;
static void epVersaoSobe(void) { __atomic_add_fetch(&epVersao, 1u, __ATOMIC_RELEASE); }
unsigned cat_versao_episodios(void) { return __atomic_load_n(&epVersao, __ATOMIC_ACQUIRE); }
static void epGeracaoSobe(void) { epVersaoSobe(); __atomic_add_fetch(&epGeracao, 1u, __ATOMIC_RELEASE); }
unsigned cat_geracao_episodios(void) { return __atomic_load_n(&epGeracao, __ATOMIC_ACQUIRE); }
// SOBE A CADA MUDANCA EM ITEM, e nao so na troca do bloco: marca de lista
// (naLista), progresso, item acrescentado ou substituido. Existe para quem
// mostra uma LISTA DERIVADA do catalogo (o painel de Salvos) poder perguntar
// "mudou alguma coisa?" em O(1) por quadro, em vez de comparar a contagem e o
// primeiro item — o retrato que o painel usava nao via mudanca de marca e,
// quando disparava, a reconstrucao percorria o catalogo inteiro (2000 itens
// de 15 KB cada, um desencontro de cache por item no ARM da TV). Atomico: a
// descoberta escreve de outro fio. Ver cat_revisao_itens em catalogo.h.
static unsigned catMudancas, catConteudo;
static void mudou(void) {
  __atomic_add_fetch(&catConteudo, 1u, __ATOMIC_RELEASE);
  __atomic_add_fetch(&catMudancas, 1u, __ATOMIC_RELEASE);
}

// O progresso de reproducao e uma posicao, nao uma prova de que o titulo foi
// marcado como assistido. O historico do Trakt fica separado, por identidade
// estavel, para que uma troca do catalogo nao transforme indice em identidade
// e para que um progresso alto nao masque um historico real conhecido.
typedef struct {
  char imdb[32];
  char tipo[8];
  int conhecido;
  int visto;
  int presumido; // 1: ms e "agora"; 2: instantaneo sem data. Os dois cedem a data real
  long long ms;
} CatHistorico;

// TETO PROPRIO, e nao CAT_MAX (#212). A tabela agora recebe o mapa INTEIRO de
// filmes vistos do Trakt (/sync/watched/movies, trakt.c), e quem assiste muito
// passa de 2000 filmes; o catalogo nao tem nada com isso.
#define HIST_MAX 8192
// INDICE POR HASH (#212): o selo de visto e lido por cartaz, por quadro, e a
// busca linear de antes (ate HIST_MAX strcmp por cartaz) custaria fps numa
// fileira cheia. Endereçamento aberto, 2x a capacidade; cada balde guarda
// posicao+1 (0 = vazio). Leitura, insercao e reset compartilham histTrava,
// entao nenhum consumidor observa uma chave pela metade.
#define HIST_BALDES (HIST_MAX * 2)
static CatHistorico historico[HIST_MAX];
static int nHistorico;
static int histBalde[HIST_BALDES];
// O hash continua O(1), mas a tabela e mutavel: escritores concorrentes e
// troca de identidade nao podem publicar a chave enquanto outro fio a limpa.
static pthread_mutex_t histTrava = PTHREAD_MUTEX_INITIALIZER;
static unsigned long long histGeracao = 1;
static char histUsuario[128];
static int histPerfil;

void cat_historico_contexto(const char *usuario, int perfil) {
  const char *u = usuario ? usuario : "";
  pthread_mutex_lock(&histTrava);
  if (histPerfil != perfil || strcmp(histUsuario, u)) {
    snprintf(histUsuario, sizeof histUsuario, "%s", u);
    histPerfil = perfil;
    if (!++histGeracao) ++histGeracao;
    nHistorico = 0;
    memset(histBalde, 0, sizeof histBalde);
    mudou();
  }
  pthread_mutex_unlock(&histTrava);
}

unsigned long long cat_historico_geracao(void) {
  unsigned long long g;
  pthread_mutex_lock(&histTrava);
  g = histGeracao;
  pthread_mutex_unlock(&histTrava);
  return g;
}

static void id_base(const char *origem, char *destino, size_t tam) {
  size_t n = 0;
  if (!destino || tam == 0) return;
  if (origem) {
    while (origem[n] && origem[n] != ':' && n + 1 < tam) n++;
    memcpy(destino, origem, n);
  }
  destino[n] = 0;
}

static const char *tipo_base(const char *tipo) {
  if (tipo && (!strcmp(tipo, "series") || !strcmp(tipo, "show"))) return "series";
  return "movie";
}

// "movie"/"series"/"show" are certain types; anything else ("anime" from AIOMetadata
// catalogs, empty) is a catalog guess that buscarEps resolves via /meta (10da34b0).
static int tipo_certo(const char *tipo) {
  return tipo && (!strcmp(tipo, "movie") || !strcmp(tipo, "series") || !strcmp(tipo, "show"));
}

static unsigned hist_hash(const char *id, const char *tipo) {
  unsigned h = 2166136261u;
  while (*id) { h ^= (unsigned char)*id++; h *= 16777619u; }
  h ^= (unsigned char)tipo[0];
  h *= 16777619u;
  return h;
}

static int historico_pos(const char *imdb, const char *tipo, int criar) {
  char id[32];
  const char *tb = tipo_base(tipo);
  unsigned b;
  int k;
  id_base(imdb, id, sizeof id);
  if (!id[0]) return -1;
  b = hist_hash(id, tb) % HIST_BALDES;
  for (k = 0; k < HIST_BALDES; k++, b = (b + 1) % HIST_BALDES) {
    int v = histBalde[b];
    if (!v) break;
    if (!strcmp(historico[v - 1].imdb, id) && !strcmp(historico[v - 1].tipo, tb))
      return v - 1;
  }
  if (!criar || nHistorico >= HIST_MAX || k >= HIST_BALDES) return -1;
  snprintf(historico[nHistorico].imdb, sizeof historico[nHistorico].imdb, "%s", id);
  snprintf(historico[nHistorico].tipo, sizeof historico[nHistorico].tipo, "%s", tb);
  historico[nHistorico].conhecido = 0;
  historico[nHistorico].visto = 0;
  historico[nHistorico].presumido = 0;
  historico[nHistorico].ms = 0;
  histBalde[b] = nHistorico + 1;
  return nHistorico++;
}

// Leitura interna da modal: -1 = historico ainda nao consultado, 0 = nao
// visto confirmado, 1 = visto confirmado.
int cat_historico_estado_item(int indice) {
  char id[64], tipo[16];
  catTravar();
  if (!itens || indice < 0 || indice >= n || !itens[indice].imdb[0]) {
    pthread_mutex_unlock(&pubTrava);
    return -1;
  }
  snprintf(id, sizeof id, "%s", itens[indice].imdb);
  snprintf(tipo, sizeof tipo, "%s", itens[indice].tipo);
  pthread_mutex_unlock(&pubTrava);
  return cat_historico_estado_id(id, tipo);
}

// O hash e consultado sob uma trava curta: nenhum ponteiro da tabela escapa,
// e reset de perfil e insercao de outro fio nunca deixam chave pela metade.
int cat_historico_estado_id(const char *imdb, const char *tipo) {
  return cat_historico_estado_tempo(imdb, tipo, NULL);
}

int cat_historico_estado_tempo(const char *imdb, const char *tipo, long long *ms) {
  int p, estado;
  if (ms) *ms = 0;
  if (!imdb || !imdb[0]) return -1;
  pthread_mutex_lock(&histTrava);
  p = historico_pos(imdb, tipo ? tipo : "movie", 0);
  estado = p >= 0 && historico[p].conhecido ? historico[p].visto : -1;
  if (ms && estado >= 0) *ms = historico[p].ms;
  pthread_mutex_unlock(&histTrava);
  return contapend_estado ? contapend_estado(imdb, tipo, 0, 0, 0, estado) : estado;
}

// A data que uma FONTE deu (ou o instante da marca feita aqui). 0 quando a marca
// veio de um instantaneo sem data: a tela nao inventa "hoje" no lugar dela.
long long cat_historico_data_id(const char *imdb, const char *tipo) {
  long long ms = 0;
  if (!imdb || !imdb[0]) return 0;
  pthread_mutex_lock(&histTrava);
  int p = historico_pos(imdb, tipo ? tipo : "movie", 0);
  if (p >= 0 && historico[p].conhecido && historico[p].presumido != 2) ms = historico[p].ms;
  pthread_mutex_unlock(&histTrava);
  return ms;
}

// Sob histTrava. Ausencia num snapshot Trakt nao apaga uma marca que veio
// da conta ou de acao local: cada fonte continua acrescentando suas provas.
static void historico_definir(const char *imdb, const char *tipo, int visto, long long ms) {
  int p = historico_pos(imdb, tipo, 1);
  if (p < 0) return;
  int presumido = 0;
  // Um snapshot sem data grava "agora". Quando a fonte manda a data de verdade
  // do MESMO estado, ela substitui o palpite, ainda que mais antiga.
  int corrige = ms > 0 && historico[p].conhecido && historico[p].presumido &&
                historico[p].visto == (visto ? 1 : 0);
  if (ms > 0 && !corrige && historico[p].ms > ms) return;
  if (ms <= 0) {
    presumido = ms < 0 ? 2 : 1;
    // Snapshot repetido conserva a data; um jornal fornece a data original.
    if (historico[p].conhecido && historico[p].visto == (visto ? 1 : 0)) return;
    struct timespec ts;
    clock_gettime(CLOCK_REALTIME, &ts);
    ms = (long long)ts.tv_sec * 1000 + ts.tv_nsec / 1000000;
  }
  if (historico[p].conhecido && historico[p].visto == (visto ? 1 : 0) && historico[p].ms == ms) return;
  historico[p].ms = ms;
  historico[p].presumido = presumido;
  historico[p].visto = visto ? 1 : 0;
  historico[p].conhecido = 1;
  mudou();
}

void cat_historico_definir_id(const char *imdb, const char *tipo, int visto) {
  cat_historico_definir_tempo(imdb, tipo, visto, 0);
}

void cat_historico_definir_tempo(const char *imdb, const char *tipo, int visto, long long ms) {
  pthread_mutex_lock(&histTrava);
  historico_definir(imdb, tipo, visto, ms);
  pthread_mutex_unlock(&histTrava);
}

int cat_historico_definir_se_geracao(const char *imdb, const char *tipo,
                                     int visto, unsigned long long geracao) {
  int atual;
  pthread_mutex_lock(&histTrava);
  atual = geracao == histGeracao;
  if (atual) historico_definir(imdb, tipo, visto, -1); // instantaneo: sem data
  pthread_mutex_unlock(&histTrava);
  return atual;
}

// O ESTADO "VISTO" DE UM TITULO INTEIRO, para o selo do cartaz e o olho do
// detalhe (#212). Antes os dois liam so `progresso >= 90` — a posicao de
// retomada, que o Trakt so manda para o que esta PAUSADO. Filme terminado em
// outro aparelho, ou marcado pelo menu, nunca tinha progresso aqui: o selo
// nao aparecia e o olho ficava riscado em todo titulo (medido no log da #212:
// "historico add ... HTTP 201" e nada na tela).
//
// Ordem: historico conhecido (Trakt /sync/watched/movies, /sync/history, conta
// Nuvio, a acao da pessoa) manda — inclusive o "nao visto" de quem desmarcou;
// sem ele, o progresso de sempre (so filme). Leitura O(1): o hash acima.
int cat_visto(const CatItem *c) {
  int h;
  if (!c) return 0;
  h = c->imdb[0] ? cat_historico_estado_id(c->imdb, c->tipo) : -1;
  if (h >= 0) return h;
  // SERIE sem historico: nao visto. O progresso de um item de serie e de UM
  // episodio, nao da serie; quem decide a serie inteira e o historico, que
  // extras.c escreve com os contadores de /shows/<id>/progress/watched.
  if (!strcmp(tipo_base(c->tipo), "series")) {
    if (c->imdb[0] && !strchr(c->imdb, ':') && servidores_visto(c->imdb, c->tipo)) return 1;
    return 0;
  }
  // Posicao alcancada por seek (#205) nao e visto: o registro local diz.
  return c->progresso >= 90 && prog_tocou(c->imdb) != 0;
}

// Compatibilidade para chamadores antigos que so conhecem o IMDb. A serie e
// inferida do proprio catalogo quando possivel; o sufixo de episodio e o
// fallback para itens que ainda nao entraram no vetor.
const char *cat_tipo_por_imdb(const char *imdb) {
  int i = cat_indice_por_imdb(imdb);
  const CatItem *it = i >= 0 ? cat_item(i) : NULL;   // um so: a troca pode zerar n entre duas chamadas
  if (it) return it->tipo;
  return (imdb && strchr(imdb, ':')) ? "series" : "movie";
}

// Quantas faixas ja existem. Sem este numero nao da para zerar SO a cauda nova,
// e era por nao existir que a funcao abaixo zerava tudo.
static int nFaixas;

// CRESCER O VETOR NAO PODE APAGAR OS EPISODIOS DE QUEM JA ESTAVA NELE.
//
// Esta funcao fazia memset no vetor INTEIRO, e e chamada por cat_acrescentar e
// pelo append em lote — dois caminhos que so ADICIONAM ao fim e NAO mexem no
// indice de ninguem. O efeito, medido na C9: a pagina de detalhe de "Os
// Aspones" publicava os 7 episodios aos 13,8 s (`[desc] ... 7 episodios
// publicados`, `[t] episodios na tela`), o proximo titulo que a descoberta
// acrescentava zerava epQtd de todo mundo, e a secao de episodios sumia da
// pagina — com o D-pad pulando de "Temporadas" direto para as abas, porque
// secao com zero colunas e intransponivel (focus.c). O dono via a pagina de uma
// serie sem lugar nenhum onde ver os episodios.
//
// Quem PRECISA invalidar tudo e cat_definir_tudo, onde os indices realmente
// mudam — e la a chamada e explicita, junto da troca do bloco.
//
// SOB epTrava (as duas): o realloc troca o bloco, e leitor nenhum pode estar
// dentro dele. Ver "A TRAVA DOS EPISODIOS" no topo.
static void garantirFaixas(int quantos) {
  int *a, *b;
  if (quantos < 1) return;
  a = realloc(epIni, sizeof(int) * (size_t)quantos);
  if (a) epIni = a;
  b = realloc(epQtd, sizeof(int) * (size_t)quantos);
  if (b) epQtd = b;
  // Sem memoria: as faixas valem so ate o MENOR dos dois blocos. Antes
  // nFaixas virava `quantos` de qualquer jeito, e o leitor indexava alem.
  if (!a || !b) { if (nFaixas > quantos) nFaixas = quantos; return; }
  // realloc NAO inicializa o que cresceu: a cauda nova sai com lixo, e um
  // epQtd de lixo faz cat_episodio ler fora do vetor de episodios.
  if (quantos > nFaixas) {
    size_t novos = (size_t)(quantos - nFaixas);
    if (epIni) memset(epIni + nFaixas, 0, sizeof(int) * novos);
    if (epQtd) memset(epQtd + nFaixas, 0, sizeof(int) * novos);
  }
  nFaixas = quantos;
}

// Troca de catalogo: os indices mudaram e nenhuma faixa antiga vale.
static void zerarFaixas(int quantos) {
  nFaixas = 0;
  epGeracaoSobe();
  garantirFaixas(quantos);
}

// Copia o campo ate o proximo '|' (ou fim de linha), sem estourar o destino.
static const char *campo(const char *p, char *destino, size_t tam) {
  size_t k = 0;
  while (*p && *p != '|' && *p != '\n') {
    if (k + 1 < tam) destino[k++] = *p;
    p++;
  }
  destino[k] = 0;
  return (*p == '|') ? p + 1 : p;
}

int cat_carregar(const char *dirArte) {
  char caminho[600];
  snprintf(caminho, sizeof caminho, "%s/catalogo.txt", dirArte);
  FILE *f = fopen(caminho, "r");
  if (!f) { printf("catalogo: %s ausente, seguindo sem ele\n", caminho); return 0; }

  char linha[2048];
  memset(itensSense, 0, sizeof itensSense);
  // A folga do fim (CAT_FOLGA_LOTE) nunca foi escrita: garantirEspaco so zera
  // o que cresce, entao ela nao conta como espaco pronto.
  if (nAlocado > n) nAlocado = n;
  n = 0;
  while (n < CAT_MAX && garantirEspaco(n + 1) && fgets(linha, sizeof linha, f)) {
    if (linha[0] == '\n' || linha[0] == '#') continue;
    CatItem *it = &itens[n];
    char rel[512];
    const char *p = linha;
    p = campo(p, rel, sizeof rel);
    // os caminhos no arquivo sao relativos a pasta de arte
    if (rel[0]) snprintf(it->backdrop, sizeof it->backdrop, "%s/%s", dirArte, rel);
    else it->backdrop[0] = 0;
    snprintf(it->backdropCatalogo, sizeof it->backdropCatalogo, "%s", it->backdrop);
    p = campo(p, rel, sizeof rel);
    if (rel[0]) snprintf(it->poster, sizeof it->poster, "%s/%s", dirArte, rel);
    else it->poster[0] = 0;
    p = campo(p, rel, sizeof rel);
    if (rel[0]) snprintf(it->logo, sizeof it->logo, "%s/%s", dirArte, rel);
    else it->logo[0] = 0;
    p = campo(p, it->titulo, sizeof it->titulo);
    p = campo(p, it->genero, sizeof it->genero);
    // O catalogo do pacote guarda o genero JA COMPOSTO e em ingles
    // ("Filme  ·  Science Fiction  ·  Action"). Traduz cada pedaco entre os
    // separadores; o primeiro ("Filme"/"Programa de TV") ja vem em portugues e
    // atravessa a tabela sem mudanca. Feito aqui, na leitura, porque `genero` e
    // lido por varias telas e traduzir no desenho deixaria cada uma resolver
    // por conta propria.
    { char saida[sizeof it->genero]; size_t o = 0;
      const char *q = it->genero;
      const char *SEP = "  \xc2\xb7  ";
      while (*q && o + 1 < sizeof saida) {
        const char *sp = strstr(q, SEP);
        char parte[64]; size_t n = sp ? (size_t)(sp - q) : strlen(q);
        const char *pt;
        if (n >= sizeof parte) n = sizeof parte - 1;
        memcpy(parte, q, n); parte[n] = 0;
        // O PRIMEIRO PEDACO NAO E GENERO, e por isso nao pode ir por
        // desc_genero_pt. Ele e o rotulo do tipo, e o pacote ja o guarda em
        // PORTUGUES ("Filme  ·  Science Fiction"): desc_genero_pt so sabe
        // ingles->portugues e, com o ingles ligado, devolve tudo intacto. O
        // resultado era "Programa de TV  ·  Action  ·  Adventure" numa
        // interface inteira em ingles — generos certos, so o tipo em
        // portugues. Relatado numa OLED48A2PUA e reproduzido aqui.
        // i18n() e quem tem as chaves Filme->Movie e Programa de TV->TV Show.
        pt = o ? desc_genero_pt(parte) : i18n(parte);
        o += (size_t)snprintf(saida + o, sizeof saida - o, "%s%s",
                              o ? SEP : "", pt);
        if (!sp) break;
        q = sp + strlen(SEP);
      }
      if (o) snprintf(it->genero, sizeof it->genero, "%s", saida); }
    p = campo(p, it->meta, sizeof it->meta);
    p = campo(p, it->classificacao, sizeof it->classificacao);
    campo(p, it->sinopse, sizeof it->sinopse);
    it->imdb[0] = 0;
    snprintf(it->tipo, sizeof it->tipo, "movie");
    n++;
  }
  fclose(f);

  // ids.txt e um arquivo A PARTE, uma linha "tt1234567<TAB>movie|series" por
  // titulo, na mesma ordem. Ficou fora de catalogo.txt para nao mexer na ordem
  // das colunas de um arquivo que ja tem parser e dados. Sem ele o app roda
  // igual, so nao consegue perguntar fontes aos addons.
  snprintf(caminho, sizeof caminho, "%s/ids.txt", dirArte);
  f = fopen(caminho, "r");
  if (f) {
    int i = 0;
    while (i < n && fgets(linha, sizeof linha, f)) {
      char *tab = strchr(linha, '\t');
      char *fim;
      if (tab) {
        *tab = 0;
        snprintf(itens[i].tipo, sizeof itens[i].tipo, "%s", tab + 1);
        fim = itens[i].tipo + strlen(itens[i].tipo);
        while (fim > itens[i].tipo && (fim[-1] == '\n' || fim[-1] == '\r')) *--fim = 0;
      }
      snprintf(itens[i].imdb, sizeof itens[i].imdb, "%s", linha);
      { char *e = itens[i].imdb + strlen(itens[i].imdb);
        while (e > itens[i].imdb && (e[-1] == '\n' || e[-1] == '\r')) *--e = 0; }
      i++;
    }
    fclose(f);
    printf("catalogo: %d ids\n", i);
  }
  // Os ids acima sao escritos no lugar: o indice por IMDb (idxProximo) refaz.
  __atomic_add_fetch(&catMudancas, 1u, __ATOMIC_RELEASE);

  // Elenco vem num arquivo separado, uma linha por titulo, na mesma ordem:
  // "nome~papel~foto;nome~papel~foto|direcao". Separado porque tem tamanho bem
  // diferente do resto e mudaria a linha do catalogo a cada ator a mais.
  snprintf(caminho, sizeof caminho, "%s/elenco.txt", dirArte);
  FILE *fe = fopen(caminho, "r");
  if (fe) {
    for (int i = 0; i < n && fgets(linha, sizeof linha, fe); i++) {
      char *barra = strchr(linha, '|');
      if (barra) {
        *barra = 0;
        char *d = barra + 1, *fim = d + strlen(d);
        while (fim > d && (fim[-1] == '\n' || fim[-1] == '\r')) *--fim = 0;
        snprintf(itens[i].direcao, sizeof itens[i].direcao, "%s", d);
      }
      char *p2 = linha;
      while (*p2 && itens[i].nElenco < CAT_ELENCO_MAX) {
        char *pv = strchr(p2, ';');
        if (pv) *pv = 0;
        char *t1 = strchr(p2, '~');
        if (t1) {
          *t1 = 0;
          char *t2 = strchr(t1 + 1, '~');
          if (t2) *t2 = 0;
          int k = itens[i].nElenco;
          snprintf(itens[i].elenco[k].nome, 64, "%s", p2);
          snprintf(itens[i].elenco[k].papel, 64, "%s", t1 + 1);
          if (t2 && t2[1] && t2[1] != '\n')
            snprintf(itens[i].elenco[k].foto, 512, "%s/%s", dirArte, t2 + 1);
          itens[i].nElenco++;
        }
        if (!pv) break;
        p2 = pv + 1;
      }
    }
    fclose(fe);
  }

  // extra.txt: "nota|logoProv|nomeProv|progresso|temporada|episodio|restanteMin", na
  // mesma ordem. O progresso entrou como QUARTA coluna para nao invalidar
  // arquivos antigos: faltando, o campo fica 0 e a barra some, que e o
  // comportamento certo para quem nunca comecou o titulo.
  snprintf(caminho, sizeof caminho, "%s/extra.txt", dirArte);
  FILE *fx = fopen(caminho, "r");
  if (fx) {
    for (int i = 0; i < n && fgets(linha, sizeof linha, fx); i++) {
      char c1[32] = "", c2[512] = "", c3[64] = "", c4[16] = "";
      char c5[16] = "", c6[16] = "", c7[16] = "";
      const char *q = linha;
      q = campo(q, c1, sizeof c1);
      q = campo(q, c2, sizeof c2);
      q = campo(q, c3, sizeof c3);
      q = campo(q, c4, sizeof c4);
      q = campo(q, c5, sizeof c5);
      q = campo(q, c6, sizeof c6);
      campo(q, c7, sizeof c7);
      itens[i].nota = atoi(c1);
      // PROGRESSO E MINUTOS RESTANTES NAO ENTRAM, e as colunas ficam para nao
      // invalidar o arquivo de quem ainda o gera.
      //
      // extra.txt e um retrato do acervo de QUEM EMPACOTOU, e a quarta coluna e
      // o quanto ELE assistiu de cada titulo. Num pacote distribuido isso vira
      // barra de progresso em filme que a pessoa nunca abriu — e, junto com a
      // fileira de reserva da home, "Continuar assistindo" cheio de titulo de
      // estranho no primeiro arranque. E o issue #19, e e a mesma classe do
      // art/collections.json que saiu do .ipk: dado do empacotador exibido como
      // se fosse do usuario.
      //
      // O progresso de verdade chega logo abaixo, de progresso.c, e depois da
      // conta e do Trakt pelo sync. Temporada e episodio ficam: sao metadados do
      // titulo (qual episodio o pacote descreve), nao consumo de ninguem.
      (void)c4; (void)c7;
      itens[i].temporada = atoi(c5);
      itens[i].episodio  = atoi(c6);
      if (c2[0]) snprintf(itens[i].provLogo, sizeof itens[i].provLogo, "%s/%s", dirArte, c2);
      snprintf(itens[i].provNome, sizeof itens[i].provNome, "%s", c3);
    }
    fclose(fx);
  }

  // Progresso gravado NESTE app (progresso.c). Vem depois de extra.txt de
  // proposito — o que se assistiu aqui e mais recente que o retrato trazido do
  // app web.
  { int k, aplicados;
    ProgRegistro *regs = lerProgresso(&k);
    aplicados = aplicarProgressoEm(itens, n, regs, k);
    free(regs);
    if (aplicados) { mudou(); printf("catalogo: %d progressos deste app\n", aplicados); } }

  // episodios.txt: "indice|temporada|episodio|nome|duracao|data|sinopse".
  // Indice na frente porque so parte dos titulos tem episodio — uma linha por
  // titulo, como nos outros arquivos, desperdicaria a maioria das linhas.
  snprintf(caminho, sizeof caminho, "%s/episodios.txt", dirArte);
  { FILE *fe2 = fopen(caminho, "r");
    pthread_mutex_lock(&epTrava);
    nEps = 0;
    epBlocosReusar();
    zerarFaixas(nAlocado);   // carga do zero: nenhuma faixa antiga vale
    // Leitura de arquivo com epTrava presa: e o arranque, antes de qualquer
    // fio da descoberta existir, entao ninguem espera por ela.
    if (fe2 && !epGrande) epGrande = epBlocoNovo(CAT_EP_MAX);
    if (fe2 && epGrande) {
      while (nEps < CAT_EP_MAX && fgets(linha, sizeof linha, fe2)) {
        char c1[8], c2[8], c3[8];
        const char *q = linha;
        int alvo;
        CatEp *ep = epFaixa[nEps] = &epGrande->v[nEps];
        memset(ep, 0, sizeof *ep);
        q = campo(q, c1, sizeof c1);
        alvo = atoi(c1);
        if (alvo < 0 || alvo >= n) continue;
        q = campo(q, c2, sizeof c2);
        q = campo(q, c3, sizeof c3);
        ep->temporada = atoi(c2);
        ep->episodio  = atoi(c3);
        q = campo(q, ep->nome, sizeof ep->nome);
        q = campo(q, ep->duracao, sizeof ep->duracao);
        q = campo(q, ep->data, sizeof ep->data);
        q = campo(q, ep->sinopse, sizeof ep->sinopse);
        { char rel[512] = "";
          campo(q, rel, sizeof rel);
          if (rel[0]) snprintf(ep->thumb, sizeof ep->thumb, "%s/%s", dirArte, rel); }
        if (!epQtd[alvo]) epIni[alvo] = nEps;
        epQtd[alvo]++;
        nEps++;
      }
      epGrande->usado = nEps;
    }
    if (fe2) fclose(fe2);
    { int lidos = nEps;
      pthread_mutex_unlock(&epTrava);
      if (fe2) printf("catalogo: %d episodios\n", lidos); }
  }

  int comElenco = 0;
  for (int i = 0; i < n; i++) if (itens[i].nElenco) comElenco++;
  printf("catalogo: %d titulos, %d com elenco (item0: %d atores, dir='%s')\n",
         n, comElenco, n ? itens[0].nElenco : 0, n ? itens[0].direcao : "");
  return n;
}

// --- CACHE EM DISCO ----------------------------------------------------------
//
// Ver a nota em catalogo.h. O cabecalho carrega a versao E o sizeof(CatItem):
// e o sizeof que protege de verdade, porque acrescentar um campo na struct
// muda o layout sem que ninguem se lembre de subir a versao a mao.
// SO O PROTOTIPO, e nao #include "ajustes.h": aquele cabecalho puxa
// <SDL2/SDL.h>, e catalogo.c e compilado sem SDL por tests/catcache.sh — que e
// justamente o teste deste cache. Incluir o cabecalho troca um teste leve por
// um que precisa da biblioteca grafica inteira para conferir um fwrite.
int ajustes_idioma(void);
extern const char *desc_tmdb_idioma(void) __attribute__((weak));
static const char *cacheMetadataLanguage(void) {
  return desc_tmdb_idioma ? desc_tmdb_idioma() : "";
}

#define CACHE_MAGIA  0x4E56434Bu   /* "NVCK" */
// VERSAO 2: o cabecalho passou a carregar a identidade do dono. Subir a versao
// nao e formalidade — um arquivo da versao 1 lido com esta struct daria um
// usuario de lixo e um perfil de lixo, e a comparacao abaixo o recusaria por
// acaso em vez de por regra.
// VERSAO 3: o cabecalho passou a carregar o IDIOMA. `CatItem.genero` guarda o
// rotulo do tipo JA TRADUZIDO ("Programa de TV · Drama"), montado na hora de
// analisar — e o cache grava o CatItem inteiro. Sem este campo, uma home
// gravada em portugues continuava dizendo "Programa de TV" e "Filme" depois de
// a pessoa mudar para ingles, para sempre, enquanto o resto da tela (que passa
// por i18n a cada desenho) ja estava traduzido. Relatado numa OLED48A2PUA.
// VERSAO 4: CatItem.elenco cresceu de 6 para CAT_ELENCO_MAX (12) no issue #94.
// O cabecalho ja grava sizeof(CatItem) e recusaria o arquivo por tamanho — a
// versao sobe mesmo assim para o motivo da recusa ser o campo novo, e nao um
// "tamanho diferente" que ninguem lembra de onde veio.
// VERSAO 6: o vinculo do Trakt passou a ser POR PERFIL (traktauth.c). Ate a 5
// o perfil 2 sem Trakt proprio usava o do perfil 1, e o cache gravado com o
// perfil 2 guarda a watchlist, o "continuar" e as listas do Trakt do 1 com o
// cabecalho dizendo "perfil 2" — a identidade confere e a home do 2 abriria
// com o Trakt do 1 ate a rede substituir. O formato NAO mudou: um arquivo da 5
// com perfil 1 continua certo (era o dono daquele Trakt) e e aceito, para o
// perfil 1 nao pagar um arranque sem cache por nada; o de qualquer outro
// perfil e recusado e apagado.
// VERSAO 7: novo campo CatItem.posCreditos (cena pós-créditos, TMDB
// 179430/179431). O sizeof recusaria o arquivo sozinho; a versao sobe mesmo
// assim para o motivo da recusa ser o campo novo.
// VERSAO 8: CatItem.fontes ocupou o padding antes de `imdb`. sizeof(CatItem)
// nao mudou (17816), mas `imdb` e `tipo` deslocaram 4 bytes: um arquivo da 7
// passaria no sizeof e leria "tt1234567" como "34567". So a versao recusa. A 5
// deixou de ser aceita no perfil 1 pelo mesmo motivo (layout sem `fontes`).
// Version 8 adds per-source Saved membership, including builds where padding
// keeps sizeof(CatItem) unchanged. Old shared marks cannot identify a source.
// Version 9 records metadata language: cached poster URLs are localized too.
// Version 10 adds exact remote episode identity, even if padding keeps sizeof stable.
// Version 11 records when the rows last came whole from the network (frescoEm).
// Version 12 omits exclusive Sense items even when the Home hides their row.
// Version 11 has no provenance for items whose Sense row was already hidden.
#define CACHE_VERSAO 12
// Mesmo cabecalho, itens CODIFICADOS (zeros em corrida). Um CatItem tem ~16 KB
// e quase tudo e zero (buffers de URL dimensionados para o pior caso): 1600
// titulos eram 25,6 MB gravados na MEMFS dentro da trava do sistema de arquivos
// e levados ao IndexedDB pela syncfs, SINCRONA, no fio principal — e relidos
// por inteiro a cada abertura. A magia diferente (e nao a versao) mantem o
// teste de versao 5 e o formato do cabecalho como estavam; uma build antiga
// que encontre este arquivo o descarta como "outra build".
#define CACHE_MAGIA_RLE 0x4E56434Cu
#define RLE_ZMIN 16u   /* corrida de zeros que vale separar */

/* Formato: pares {u32 zeros, u32 literal, bytes[literal]} ate cobrir `n`.
   dst == NULL so mede. */
static size_t rleCodificar(const unsigned char *src, size_t n, unsigned char *dst) {
  size_t i = 0, saida = 0;
  while (i < n) {
    size_t z = 0, l = 0, j;
    unsigned zz, ll;
    while (i + z < n && src[i + z] == 0) z++;
    j = i + z;
    while (j + l < n) {
      size_t k = 0;
      if (src[j + l] == 0) {
        while (j + l + k < n && src[j + l + k] == 0 && k < RLE_ZMIN) k++;
        if (k >= RLE_ZMIN || j + l + k >= n) break;
        l += k;       /* zeros curtos ficam no literal */
        continue;
      }
      l++;
    }
    zz = (unsigned)z; ll = (unsigned)l;
    if (dst) { memcpy(dst + saida, &zz, 4); memcpy(dst + saida + 4, &ll, 4); memcpy(dst + saida + 8, src + j, l); }
    saida += 8 + l;
    i = j + l;
  }
  return saida;
}
static int rleDecodificar(const unsigned char *enc, size_t encN, unsigned char *dst, size_t n) {
  size_t i = 0, o = 0;
  memset(dst, 0, n);
  while (i < encN) {
    unsigned zz, ll;
    if (i + 8 > encN) return 0;
    memcpy(&zz, enc + i, 4); memcpy(&ll, enc + i + 4, 4);
    i += 8;
    if (zz > n - o || ll > n - o - zz || ll > encN - i) return 0;
    o += zz;
    memcpy(dst + o, enc + i, ll);
    o += ll; i += ll;
  }
  return o <= n;
}

typedef struct {
  unsigned magia, versao, tamItem, tamFileira;
  int nItens, nFileiras;
  // DE QUEM E ESTE CACHE. Ver a nota de cat_apagar_cache em catalogo.h: sem
  // estes dois campos, a primeira abertura depois de trocar de conta ou de
  // perfil mostrava a home da ANTERIOR — watchlist, continuar assistindo e o
  // feed de amigos com nome e avatar — ate a rede substituir. E nao e so
  // estetico: cada CatFileira leva `base` (addonurl.h), campo desse tamanho porque o
  // Xperience embute um JWT no CAMINHO (ver catalogo.h). O arquivo carrega
  // credencial de addon do usuario anterior.
  char usuario[64];   // `sub` do JWT; "" quando deslogado
  int  perfil;        // perfis_ativo()
  int  ingles;        // ajustes_idioma() (IDIOMA_*; 0 pt, 1 en como antes) quando o arquivo foi escrito
  char metadataLanguage[16];
  // Relogio de parede em que as fileiras vieram INTEIRAS da rede. Nao e a
  // hora da gravacao: uma volta servida da home precomputada grava de novo
  // sem renovar a validade (ver cat_home_fresca_em em catalogo.h).
  long long frescoEm;
} CacheCab;

// Quem esta logado AGORA. Chamada nas duas pontas — gravar e ler — e por isso o
// arquivo so e aceito por quem o escreveu.
//
// `sub` e nao o token: o access_token ROTACIONA na renovacao, e chavear por ele
// faria a mesma pessoa perder o cache toda vez que a sessao se renovasse.
static void identidadeAtual(char *usr, size_t tam, int *perfil) {
  const char *u = sessao_usuario();
  snprintf(usr, tam, "%s", u ? u : "");
  *perfil = perfis_ativo();
}

// Ultima pasta em que o cache foi procurado ou gravado. Existe so para
// cat_apagar_cache, que e chamada do logout e nao tem `dirArte` nenhum na mao.
//
// Sem trava, e de proposito: dados_dir() nao muda depois de dados_iniciar,
// entao o fio da descoberta reescreve aqui sempre os MESMOS bytes que o fio
// principal ja escreveu no arranque. Uma trava protegeria uma escrita que nao
// muda nada — e o unico caso em que o valor difere, dados_dir() vazia, e o
// aparelho onde nada e gravavel e portanto nao ha cache nenhum em disputa.
static char dirCache[512];
static int cachePorPerfil;
static char cacheUltimoUsuario[64];
void cat_cache_perfis(int ligado) { cachePorPerfil = !!ligado; }
static unsigned long long cacheDonoHash(const char *u) {
  unsigned long long h = 14695981039346656037ULL;
  for (; u && *u; u++) { h ^= (unsigned char)*u; h *= 1099511628211ULL; }
  return h;
}
static void caminhoCachePerfil(char *dst, size_t tam, const char *usuario, int perfil) {
  snprintf(dst, tam, "%s/catalogo-%016llx-p%d.bin", dirCache,
           cacheDonoHash(usuario), perfil);
}

// A PASTA GRAVAVEL GANHA DE `dirArte`, E A ESCOLHA MORA AQUI E NAO NOS
// CHAMADORES.
//
// `dirArte` e o PACOTE. No alvo Tizen ele e /app/art, que vem de
// --preload-file (tools/tizen.sh) e portanto e MEMFS: RAM, apagada a cada
// recarga. Gravar la NAO FALHA — o fopen devolve um FILE*, o fwrite escreve, o
// rename funciona, e nada disso sobrevive a fechar o app. O efeito medido e que
// no Tizen este cache nunca existiu na pratica: toda abertura refazia os ~30
// pedidos e esperava os 14,5 s que a nota de catalogo.h registra.
//
// O app ja resolveu isto uma vez para o cache de ARTE — src/main.c aponta
// tex_cache_dir para dados_dir()/cache pelo mesmo motivo e com a mesma nota.
//
// Aqui a regra fica DENTRO do modulo, e nao nos chamadores, porque o leitor
// (home.c) e o escritor (descoberta.c) sao arquivos diferentes: corrigindo num
// so, os dois passariam a discordar sobre onde o arquivo esta, que e pior que o
// defeito. Assim as duas pontas mudam juntas por construcao.
//
// ORDEM DE ARRANQUE, que e o que faz isto funcionar: dados_iniciar roda em
// main.c ANTES de app_iniciar, e e app_iniciar quem chama home_iniciar e
// portanto cat_ler_cache. dados_dir() ja e valido na leitura.
//
// `dados_dir()` pode ser "" quando nenhum candidato aceitou escrita (ver
// src/dados.h) — nesse caso volta-se ao comportamento de sempre.
static void caminhoCache(const char *dirArte, char *dst, size_t tam) {
  const char *d = dados_dir();
#ifdef NV_ANDROID
  d = nv_android_cache_dir();
#endif
  if (!d || !*d) d = (dirArte && *dirArte) ? dirArte
                                           : (dirCache[0] ? dirCache : ".");
  if (d != dirCache) snprintf(dirCache, sizeof dirCache, "%s", d);
  if (cachePorPerfil && sessao_usuario()[0]) {
    snprintf(cacheUltimoUsuario, sizeof cacheUltimoUsuario, "%s", sessao_usuario());
    caminhoCachePerfil(dst, tam, cacheUltimoUsuario, perfis_ativo());
  } else snprintf(dst, tam, "%s/catalogo-rede.bin", d);
}

// GRAVAR BINARIO POR FORA DE dados_gravar, DE PROPOSITO E COM AS CONTAS FEITAS.
//
// dados_gravar mede o conteudo com strlen (ver src/dados.h) e portanto para no
// primeiro zero — inutil para um despejo de struct. Mas ela nao e so um fwrite:
// ela tambem toma a trava do sistema de arquivos e marca a descarga. Quem grava
// por fora fica devendo as duas, e as duas importam justamente no alvo para
// onde este arquivo esta se mudando:
//
//   TRAVA — cat_gravar_cache roda no FIO DA DESCOBERTA. No WASM o sistema de
//   arquivos e uma estrutura JavaScript compartilhada entre os workers e NAO e
//   segura entre fios; o sintoma medido em dados.c de ignorar isso foi o app
//   inteiro CONGELAR, sem erro nenhum, com o fio de sync escrevendo enquanto o
//   laco principal descarregava. Despejar 1,7 MB de catalogo e esse cenario.
//
//   DESCARGA — no Emscripten o fclose so mexe no IDBFS em RAM. Quem leva o
//   arquivo ao IndexedDB e dados_sincronizar(), no laco principal, e ela so faz
//   algo quando alguem marcou sujo. Sem dados_marcar_sujo aqui, trocar de pasta
//   nao resolveria nada: o cache continuaria morrendo ao fechar, so que numa
//   pasta diferente.
//
// Estas tres funcoes publicas de dados.h nao tinham NENHUM chamador ate agora
// (tex_cache.c grava sem elas); as travas internas equivalentes ja rodam dentro
// de dados_gravar e de dados_sincronizar, entao o mecanismo esta vivo — o que
// faltava era alguem de fora usa-lo.
//
// SUJO PESADO (0) e nao leve (1), ao contrario do cache de imagens: este
// arquivo e escrito UMA vez por sessao, quando o catalogo completo chega
// (~14,5 s depois de abrir), e nao a cada quadro. O atraso do leve e de 15 s —
// o bastante para o dono fechar o app logo depois de a home assentar e perder
// exatamente o que este cache existe para guardar. Uma descarga a mais por
// sessao e o preco, e ela ainda pega carona na proxima escrita do sync.
//
// Fora do Emscripten as tres sao no-op dentro de dados.c; mante-las fora do
// build nativo evita arrastar dados.c para testes que so querem o catalogo.
#ifdef __EMSCRIPTEN__
#define CACHE_FS_TRAVAR()   dados_fs_travar()
#define CACHE_FS_LIBERAR()  dados_fs_liberar()
#define CACHE_MARCAR_SUJO() dados_marcar_sujo(0)
#else
#define CACHE_FS_TRAVAR()   ((void)0)
#define CACHE_FS_LIBERAR()  ((void)0)
#define CACHE_MARCAR_SUJO() ((void)0)
#endif

static int cacheApagarTemporarios(const char *prefixo) {
  DIR *dir = opendir(dirCache);
  struct dirent *e;
  size_t nPrefixo = strlen(prefixo);
  int removeu = 0;
  if (!dir) return 0;
  while ((e = readdir(dir))) {
    char caminho[700];
    if (strncmp(e->d_name, prefixo, nPrefixo)) continue;
    snprintf(caminho, sizeof caminho, "%s/%s", dirCache, e->d_name);
    if (remove(caminho) == 0) removeu = 1;
  }
  closedir(dir);
  return removeu;
}

int cat_apagar_cache(void) {
  char caminho[600];
  int foi;
  caminhoCache(NULL, caminho, sizeof caminho);
  __atomic_store_n(&homeFrescaEm, 0, __ATOMIC_RELEASE);
  CACHE_FS_TRAVAR();
  foi = (remove(caminho) == 0);
  if (cachePorPerfil && cacheUltimoUsuario[0]) {
    for (int p = 1; p <= CONTA_PERFIL_MAX; p++) {
      caminhoCachePerfil(caminho, sizeof caminho, cacheUltimoUsuario, p);
      if (remove(caminho) == 0) foi = 1;
      snprintf(caminho, sizeof caminho, "%s/catalogo-%016llx-p%d.bin.tmp", dirCache,
               cacheDonoHash(cacheUltimoUsuario), p);
      remove(caminho);
      { char prefixo[100];
        snprintf(prefixo, sizeof prefixo, "catalogo-%016llx-p%d.bin.tmp-",
                 cacheDonoHash(cacheUltimoUsuario), p);
        foi |= cacheApagarTemporarios(prefixo);
      }
    }
    snprintf(caminho, sizeof caminho, "%s/catalogo-rede.bin", dirCache);
    if (remove(caminho) == 0) foi = 1;
  }
  foi |= cacheApagarTemporarios("catalogo-rede.bin.tmp-");
  CACHE_FS_LIBERAR();
  // A REMOCAO TAMBEM PRECISA SER DESCARREGADA. No Tizen apagar so do IDBFS em
  // RAM deixa o arquivo intacto no IndexedDB, e ele volta inteiro na proxima
  // abertura — um logout que nao apagou nada, com a aparencia de ter apagado.
  if (foi) {
    CACHE_MARCAR_SUJO();
    printf("[cat] cache do catalogo apagado\n");
    fflush(stdout);
  }
  return foi;
}

// Chamado pela descoberta quando o catalogo COMPLETO da rede substitui o do
// cache. A partir daqui a tela ja e a desta sessao.
void cat_cache_substituido(void) { veioDoCache = 0; }

int cat_gravar_cache_se_sessao(const char *dirArte, const char *donoEsperado,
                                int perfilEsperado, uint64_t sessaoEsperada) {
  char caminho[600], tmp[640];
  CacheCab c;
  FILE *f;
  CatItem *copia;
  CatFileira *copiaFils;
  int qtd, qf;
  if (!nv_perfil_sessao_travar(sessaoEsperada)) return 0;
  if (n < 1 && nFils < 1) { nv_perfil_sessao_destravar(); return 0; }
  caminhoCache(dirArte, caminho, sizeof caminho);
  // Grava num temporario e renomeia: quem le na proxima abertura nunca pega
  // arquivo pela metade se o app for fechado no meio da escrita.
  snprintf(tmp, sizeof tmp, "%s.tmp-XXXXXX", caminho);
  // Zerar o cabecalho INTEIRO antes de preencher: `usuario` tem 64 bytes e o
  // `sub` usa 36. Sem isto o resto seria lixo de pilha, e o arquivo deixaria de
  // ser identico para o mesmo estado — o que torna qualquer conferencia byte a
  // byte impossivel e vaza pedaco de pilha para o disco.
  memset(&c, 0, sizeof c);
  c.magia = CACHE_MAGIA; c.versao = CACHE_VERSAO;
  c.ingles = ajustes_idioma();
  snprintf(c.metadataLanguage, sizeof c.metadataLanguage, "%s", cacheMetadataLanguage());
  c.frescoEm = __atomic_load_n(&homeFrescaEm, __ATOMIC_ACQUIRE);
  c.tamItem = (unsigned)sizeof(CatItem);
  c.tamFileira = (unsigned)sizeof(CatFileira);
  identidadeAtual(c.usuario, sizeof c.usuario, &c.perfil);
  if (!donoEsperado || strcmp(c.usuario, donoEsperado) || c.perfil != perfilEsperado) {
    nv_perfil_sessao_destravar(); return 0;
  }
  // RETRATO DO BLOCO SOB pubTrava, e so dele se codifica (queda "double free
  // or corruption (!prev)" / "malloc(): invalid next size" da 2.0.0, LG webOS).
  // As duas passadas do RLE liam `itens` e `n` da tela sem trava, no fio da
  // descoberta, logo depois de "fileiras remontadas sem rede" — o instante em
  // que o fio principal aplica a biblioteca da conta (cat_definir_na_lista no
  // bloco, cat_acrescentar_lote trocando o bloco). Um naLista que vira 1 entre
  // a passada que MEDE e a que ESCREVE quebra uma corrida de zeros, a segunda
  // sai maior que o malloc da primeira e escreve alem do fim. Ler o bloco fora
  // da trava tambem nao garante que ele viva: cat_quadro libera os trocados.
  // A copia custa um memcpy do catalogo (o mesmo de cada troca de bloco) e
  // tira a codificacao de dentro da trava. tests/catcachecorrida.sh.
  catTravar();
  // A cauda manual e transitória e fica fora das fileiras; persisti-la faria o
  // cache exceder o teto de leitura e invalidaria o retrato inteiro da rede.
  qtd = n > CAT_MAX ? CAT_MAX : n; qf = nFils;
  copia = malloc(sizeof(CatItem) * (size_t)(qtd > 0 ? qtd : 1));
  copiaFils = malloc(sizeof(CatFileira) * (size_t)(qf > 0 ? qf : 1));
  if (!copia || !copiaFils) {
    pthread_mutex_unlock(&pubTrava); nv_perfil_sessao_destravar();
    free(copia); free(copiaFils); return 0;
  }
  if (qtd > 0) memcpy(copia, itens, sizeof(CatItem) * (size_t)qtd);
  int qfCache = 0;
  for (int r = 0; r < qf; r++)
    if (!fileiraSense(fils[r].chave)) copiaFils[qfCache++] = fils[r];
  qf = qfCache;
  for (int i = 0; i < qtd; i++)
    if (itensSense[i] == ITEM_SENSE) memset(&copia[i], 0, sizeof copia[i]);
  pthread_mutex_unlock(&pubTrava);
  nv_perfil_sessao_destravar();
  c.nItens = qtd; c.nFileiras = qf;
  { /* CODIFICA FORA DA TRAVA DO SISTEMA DE ARQUIVOS: so o fwrite fica dentro. */
    double t0 = cat_relogio_ms(), t1, t2;
    size_t rawN = sizeof(CatItem) * (size_t)qtd, encN;
    unsigned char *enc;
    unsigned long long encN64;
    encN = rleCodificar((const unsigned char *)copia, rawN, NULL);
    enc = malloc(encN ? encN : 1);
    if (!enc) { free(copia); free(copiaFils); return 0; }
    CAT_TESTE_CACHE_MEIO();
    rleCodificar((const unsigned char *)copia, rawN, enc);
    free(copia);
    c.magia = CACHE_MAGIA_RLE;
    encN64 = encN;
    t1 = cat_relogio_ms();
    if (!nv_perfil_sessao_atual(sessaoEsperada)) { free(enc); free(copiaFils); return 0; }
    CACHE_FS_TRAVAR();
    { int fd = mkstemp(tmp);
      f = NULL;
      if (fd >= 0) {
        if (fchmod(fd, 0600) == 0) f = fdopen(fd, "wb");
        if (!f) { close(fd); remove(tmp); }
      }
    }
    if (!f) { CACHE_FS_LIBERAR(); free(enc); free(copiaFils); return 0; }
    if (fwrite(&c, sizeof c, 1, f) != 1 ||
        fwrite(&encN64, sizeof encN64, 1, f) != 1 ||
        fwrite(enc, 1, encN, f) != encN ||
        (qf > 0 &&
         fwrite(copiaFils, sizeof(CatFileira), (size_t)qf, f) != (size_t)qf)) {
      fclose(f); remove(tmp); CACHE_FS_LIBERAR(); free(enc); free(copiaFils); return 0;
    }
    free(enc);
    free(copiaFils);
    t2 = cat_relogio_ms();
    printf("[perf] cat cache: %zu KB -> %zu KB, codifica %.1f ms (fora da trava), escreve %.1f ms (dentro da trava do FS)\n",
           rawN / 1024, encN / 1024, t1 - t0, t2 - t1);
    fflush(stdout);
  }
  fclose(f);
  CACHE_FS_LIBERAR();
  // Serialization and file writes do not block opening another profile.
  // Only the final rename publishes, under the original visit's epoch.
  if (!nv_perfil_sessao_travar(sessaoEsperada)) { remove(tmp); return 0; }
  { char donoAgora[sizeof c.usuario]; int perfilAgora;
    identidadeAtual(donoAgora, sizeof donoAgora, &perfilAgora);
    if (strcmp(donoAgora, donoEsperado) || perfilAgora != perfilEsperado) {
      remove(tmp); nv_perfil_sessao_destravar(); return 0;
    }
  }
  CACHE_FS_TRAVAR();
  if (rename(tmp, caminho) != 0) {
    remove(tmp); CACHE_FS_LIBERAR(); nv_perfil_sessao_destravar(); return 0;
  }
  CACHE_FS_LIBERAR();
  nv_perfil_sessao_destravar();
  CACHE_MARCAR_SUJO();
  printf("[cat] cache gravado em %s: %d titulos, %d fileiras\n",
         caminho, qtd, qf);
  fflush(stdout);
  return 1;
}

int cat_gravar_cache_se_identidade(const char *dirArte, const char *donoEsperado,
                                   int perfilEsperado) {
  return cat_gravar_cache_se_sessao(dirArte, donoEsperado, perfilEsperado,
                                   nv_perfil_sessao_ler());
}

int cat_gravar_cache(const char *dirArte) {
  char dono[64]; int perfil;
  identidadeAtual(dono, sizeof dono, &perfil);
  return cat_gravar_cache_se_identidade(dirArte, dono, perfil);
}

int cat_ler_cache(const char *dirArte) {
  char caminho[600];
  char usuario[64];
  int perfil = 0;
  CacheCab c;
  FILE *f;
  CatItem *novo;
  // static: 40 x 1 KB nao pertence a pilha. Roda uma vez, no arranque.
  static CatFileira lidas[CAT_FIL_MAX];
  int nLidas = 0, legado = 0;
  // Sem cache valido para esta identidade, a validade da home anterior (de
  // outro perfil, por exemplo) nao passa para a de agora.
  __atomic_store_n(&homeFrescaEm, 0, __ATOMIC_RELEASE);
  caminhoCache(dirArte, caminho, sizeof caminho);
  f = fopen(caminho, "rb");
  if (!f && cachePorPerfil) {
    snprintf(caminho, sizeof caminho, "%s/catalogo-rede.bin", dirCache);
    f = fopen(caminho, "rb");
    legado = f != NULL;
  }
  if (!f) return 0;
  if (fread(&c, sizeof c, 1, f) != 1) { fclose(f); return 0; }
  // RECUSA em vez de ler torto. Struct diferente = arquivo de outra build.
  if ((c.magia != CACHE_MAGIA && c.magia != CACHE_MAGIA_RLE) ||
      c.versao != CACHE_VERSAO ||
      c.tamItem != sizeof(CatItem) || c.tamFileira != sizeof(CatFileira) ||
      c.nItens < 0 || c.nItens > CAT_MAX ||
      c.nFileiras < 0 || c.nFileiras > CAT_FIL_MAX) {
    fclose(f);
    printf("[cat] cache descartado (formato de outra build)\n");
    remove(caminho);
    return 0;
  }
  // CACHE DE OUTRA PESSOA E RECUSADO E APAGADO, nao apenas ignorado.
  //
  // Ignorar deixaria o arquivo em disco, e ele leva os catalogos da conta
  // anterior com a `base` de cada fileira — que no Xperience carrega um JWT
  // dentro do proprio caminho. Um cache que sobra e credencial que sobra.
  //
  // Apagar aqui e a rede de seguranca, nao a porta da frente: o logout deve
  // chamar cat_apagar_cache (ver catalogo.h). Esta verificacao tambem cobre o
  // caso que o logout nao ve — trocar de PERFIL dentro da mesma conta, que nao
  // passa por sync_esquecer_usuario.
  c.usuario[sizeof c.usuario - 1] = 0;
  identidadeAtual(usuario, sizeof usuario, &perfil);
  // O IDIOMA ENTRA NA MESMA COMPARACAO, e pelo mesmo motivo dos outros dois:
  // o arquivo carrega texto ja montado para um idioma. Subir a versao invalida
  // os arquivos antigos UMA VEZ; sem esta linha, trocar de idioma depois disso
  // nao invalidaria nada e a home voltaria a dizer "Programa de TV" em ingles.
  if (strcmp(c.usuario, usuario) != 0 || c.perfil != perfil ||
      c.ingles != ajustes_idioma() ||
      strncmp(c.metadataLanguage, cacheMetadataLanguage(), sizeof c.metadataLanguage)) {
    fclose(f);
    printf("[cat] cache descartado (era de outro usuario/perfil/idioma)\n");
    fflush(stdout);
    CACHE_FS_TRAVAR();
    if (!legado) remove(caminho);
    CACHE_FS_LIBERAR();
    CACHE_MARCAR_SUJO();
    return 0;
  }
  novo = malloc(sizeof(CatItem) * (size_t)(c.nItens > 0 ? c.nItens : 1));
  if (!novo) { fclose(f); return 0; }
  if (c.magia == CACHE_MAGIA_RLE) {
    unsigned long long encN64 = 0;
    size_t rawN = sizeof(CatItem) * (size_t)c.nItens;
    unsigned char *enc;
    if (fread(&encN64, sizeof encN64, 1, f) != 1 || encN64 > (unsigned long long)rawN * 2 + 64) {
      free(novo); fclose(f); remove(caminho); return 0;
    }
    enc = malloc(encN64 ? (size_t)encN64 : 1);
    if (!enc || fread(enc, 1, (size_t)encN64, f) != (size_t)encN64 ||
        !rleDecodificar(enc, (size_t)encN64, (unsigned char *)novo, rawN)) {
      free(enc); free(novo); fclose(f); remove(caminho); return 0;
    }
    free(enc);
  } else if (fread(novo, sizeof(CatItem), (size_t)c.nItens, f) != (size_t)c.nItens) {
    free(novo); fclose(f); remove(caminho); return 0;
  }
  if (c.nFileiras > 0) {
    if (fread(lidas, sizeof(CatFileira), (size_t)c.nFileiras, f)
        != (size_t)c.nFileiras) {
      free(novo); fclose(f); remove(caminho); return 0;
    }
    nLidas = c.nFileiras;
  }
  fclose(f);
  // Fileiras do Farol so aparecem quando o compositor as reentrega na volta;
  // a copia do disco nunca e desenhada antes disso.
  unsigned char marcas[CAT_CAP_MAX] = {0};
  int manter = 0;
  for (int r = 0; r < nLidas; r++) {
    int dinamica = fileiraDinamica(lidas[r].chave);
    marcarJanela(marcas, c.nItens, &lidas[r], dinamica ? 1 : 2);
    if (!dinamica) lidas[manter++] = lidas[r];
  }
  nLidas = manter;
  for (int i = 0; i < c.nItens; i++)
    if (marcas[i] == 1) memset(&novo[i], 0, sizeof novo[i]);
  while (c.nItens > 0 && marcas[c.nItens - 1] < 2 && vagaExtra(&novo[c.nItens - 1]))
    c.nItens--;
  // Reaproveita o caminho de troca de bloco, que ja e o seguro para o fio de
  // desenho — e o que corta as janelas de fileira pelo tamanho real.
  cat_definir_tudo(novo, c.nItens, lidas, nLidas);
  veioDoCache = 1;
  __atomic_store_n(&homeFrescaEm, c.frescoEm, __ATOMIC_RELEASE);
  free(novo);
  printf("[cat] cache lido: %d titulos, %d fileiras\n", c.nItens, nLidas);
  fflush(stdout);
  if (legado) cat_gravar_cache(dirArte);
  return 1;
}

int cat_do_cache(void) { return veioDoCache; }

static int janelaExtraExclusiva(int r) {
  const CatFileira *f = &fils[r];
  if (f->n <= 0 || f->ini < 0 || f->ini > n - f->n) return 0;
  for (int i = 0; i < nFils; i++) {
    if (i != r && fils[i].n > 0 && fils[i].ini < f->ini + f->n &&
        f->ini < fils[i].ini + fils[i].n) return 0;
  }
  return 1;
}

// As vagas são reutilizáveis sem deslocar índices persistidos pelo player e
// sem mexer nas janelas de fileiras temporariamente ocultas pela Home.
static void publicarItensExtra(CatItem *novo, int qtd) {
  int novoN = qtd;
  while (novoN > 0 && vagaExtra(&novo[novoN - 1])) novoN--;
  if (novoN > nFaixas) garantirFaixas(novoN);
  if (nFaixas > novoN) nFaixas = novoN;
  epVersaoSobe();
  if (novoN < n) __atomic_store_n(&n, novoN, __ATOMIC_RELEASE);
  aposentar(itens);
  __atomic_store_n(&itens, novo, __ATOMIC_RELEASE);
  nAlocado = qtd;
  __atomic_store_n(&n, novoN, __ATOMIC_RELEASE);
}

static int removerFileirasLocked(const char *chave, size_t prefixo) {
  static CatFileira manter[CAT_FIL_MAX];
  CatItem *novo = NULL;
  int m = 0, tiradas = 0;
  unsigned char marcas[CAT_CAP_MAX] = {0};
  int limparOrfas = prefixo == sizeof CAT_PREFIXO_SENSE_USR - 1 && fileiraSense(chave);
  unsigned char mascara = ITEM_OUTRA_FILEIRA | (limparOrfas ? ITEM_SENSE : 0);
  for (int i = 0; i < n; i++) marcas[i] = itensSense[i] & mascara;
  for (int r = 0; r < nFils; r++) {
    CatFileira *f = &fils[r];
    int corresponde = prefixo ? !strncmp(f->chave, chave, prefixo) : !strcmp(f->chave, chave);
    if (!corresponde) {
      manter[m++] = *f;
      marcarJanela(marcas, n, f, ITEM_OUTRA_FILEIRA);
    } else {
      tiradas++;
      if (fileiraSense(f->chave)) marcarJanela(marcas, n, f, ITEM_SENSE);
    }
  }
  int limparItens = 0;
  for (int i = 0; i < n && !limparItens; i++) limparItens = marcas[i] == ITEM_SENSE;
  if (limparItens) {
    novo = malloc(sizeof *novo * (size_t)n);
    if (novo) memcpy(novo, itens, sizeof *novo * (size_t)n);
  }
  pthread_mutex_lock(&epTrava);
  for (int i = 0; i < CAT_EP_FIXO_MAX; i++) {
    CatEpFixo *ep = &epFixos[i];
    if (ep->ativo && (prefixo ? !strncmp(ep->chaveFil, chave, prefixo) : !strcmp(ep->chaveFil, chave)))
      memset(ep, 0, sizeof *ep);
  }
  if (limparItens) {
    // Sob pressão de memória, a limpeza de conta ainda precisa acontecer.
    CatItem *destino = novo ? novo : itens;
    nFils = 0;
    for (int i = 0; i < n; i++) {
      if (marcas[i] != ITEM_SENSE) continue;
      memset(&destino[i], 0, sizeof *destino);
      itensSense[i] = 0;
      if (i < nFaixas) epQtd[i] = epIni[i] = 0;
    }
    if (novo) publicarItensExtra(novo, n);
    else {
      int novoN = n;
      while (novoN > 0 && vagaExtra(&itens[novoN - 1])) novoN--;
      epVersaoSobe();
      __atomic_store_n(&n, novoN, __ATOMIC_RELEASE);
    }
  }
  pthread_mutex_unlock(&epTrava);
  if (tiradas || limparItens) {
    nFils = 0;
    memcpy(fils, manter, sizeof *manter * (size_t)m);
    nFils = m;
    revisaoSobe(); mudou();
  }
  return tiradas;
}

int cat_remover_fileiras_prefixo(const char *dirArte, const char *prefixo) {
  if (!prefixo || !prefixo[0]) return 0;
  catTravar();
  int tiradas = removerFileirasLocked(prefixo, strlen(prefixo));
  pthread_mutex_unlock(&pubTrava);
  if (tiradas) cat_gravar_cache(dirArte);
  return tiradas;
}

void cat_descartar_fileiras_sense(void) {
  catTravar();
  (void)removerFileirasLocked(CAT_PREFIXO_SENSE_USR, sizeof CAT_PREFIXO_SENSE_USR - 1);
  pthread_mutex_unlock(&pubTrava);
}

int cat_remover_fileira_chave(const char *chave) {
  if (!chave || !chave[0]) return 0;
  catTravar();
  int tiradas = removerFileirasLocked(chave, 0);
  pthread_mutex_unlock(&pubTrava);
  return tiradas != 0;
}

int cat_publicar_fileira_extra(const CatFileira *meta, const CatItem *novos, int nNovos) {
  if (!meta || !meta->chave[0] || !novos || nNovos < 1 || nNovos > CAT_MAX) return 0;
  catTravar();
  int pos = 0;
  while (pos < nFils && strcmp(fils[pos].chave, meta->chave)) pos++;
  int novaFileira = pos == nFils;
  if (novaFileira && nFils == CAT_FIL_MAX) { pthread_mutex_unlock(&pubTrava); return 0; }

  int iniAntiga = 0, fimAntiga = 0;
  if (!novaFileira && janelaExtraExclusiva(pos)) {
    iniAntiga = fils[pos].ini;
    fimAntiga = iniAntiga + fils[pos].n;
  }
  int ini = n, livres = 0;
  for (int i = 0; i < n; i++) {
    if ((i >= iniAntiga && i < fimAntiga) || vagaExtra(&itens[i])) livres++;
    else livres = 0;
    if (livres == nNovos) { ini = i + 1; break; }
  }
  ini -= livres;
  int qtd = ini + nNovos > n ? ini + nNovos : n;
  if (qtd > CAT_MAX) { pthread_mutex_unlock(&pubTrava); return 0; }
  CatItem *novo = malloc(sizeof *novo * (size_t)qtd);
  if (!novo) { pthread_mutex_unlock(&pubTrava); return 0; }
  if (n > 0) memcpy(novo, itens, sizeof *novo * (size_t)n);
  memset(novo + iniAntiga, 0, sizeof *novo * (size_t)(fimAntiga - iniAntiga));
  memcpy(novo + ini, novos, sizeof *novo * (size_t)nNovos);
  for (int r = 0; r < nNovos; r++) {
    if (novos[r].poster[0]) arte_reserva_registrar(novos[r].poster, novos[r].imdb, 1);
    if (novos[r].backdrop[0]) arte_reserva_registrar(novos[r].backdrop, novos[r].imdb, 0);
  }

  int v = nFils;
  nFils = 0;
  pthread_mutex_lock(&epTrava);
  for (int i = iniAntiga; i < fimAntiga && i < nFaixas; i++) epQtd[i] = epIni[i] = 0;
  for (int i = ini; i < ini + nNovos && i < nFaixas; i++) epQtd[i] = epIni[i] = 0;
  memset(itensSense + iniAntiga, 0, (size_t)(fimAntiga - iniAntiga));
  memset(itensSense + ini, fileiraSense(meta->chave) ? ITEM_SENSE : ITEM_OUTRA_FILEIRA,
         (size_t)nNovos);
  publicarItensExtra(novo, qtd);
  pthread_mutex_unlock(&epTrava);
  if (novaFileira) {
    pos = v > 0 && !strcmp(fils[0].chave, "continue_watching");
    memmove(fils + pos + 1, fils + pos, sizeof *fils * (size_t)(v - pos));
    v++;
  }
  fils[pos] = *meta;
  fils[pos].base[0] = 0;
  fils[pos].ini = ini;
  fils[pos].n = nNovos;
  nFils = v;
  revisaoSobe(); mudou();
  pthread_mutex_unlock(&pubTrava);
  return 1;
}

void cat_home_fresca(long long quando) {
  __atomic_store_n(&homeFrescaEm, quando, __ATOMIC_RELEASE);
}
long long cat_home_fresca_em(void) {
  return __atomic_load_n(&homeFrescaEm, __ATOMIC_ACQUIRE);
}
int cat_home_fresca_valida(long long agora, int validadeS) {
  long long em = cat_home_fresca_em();
  // Relogio que andou para tras (TV sem NTP no arranque) nao estende a
  // validade: sem prova de idade, a home vai a rede.
  return em > 0 && validadeS > 0 && agora >= em && agora - em < validadeS;
}

// ASSINATURA DE UM CATALOGO: o que a home DESENHA dele — fileiras (chave,
// titulo, janela) e a identidade de cada item (imdb, tipo). FNV-1a sobre isso.
// Arte, sinopse e contagens nao entram: mudam sem que a home mude de forma.
// Serve para a descoberta saber se o que ela acabou de montar e o MESMO que ja
// esta na tela, e nesse caso nao publicar — publicar igual e remontar a home
// por nada, que e o "ela fica recarregando" do dono.
unsigned long cat_assinatura_de(const CatItem *lista, int qtd,
                                const CatFileira *fl, int nf) {
  unsigned long h = 2166136261UL;
  int i;
  const char *p;
#define MIX(str) for (p = (str); p && *p; p++) { h ^= (unsigned char)*p; h *= 16777619UL; }
  for (i = 0; i < nf; i++) {
    MIX(fl[i].chave); MIX(fl[i].titulo); MIX(fl[i].tipo);
    // A URL efetiva faz parte do contrato visual: trocar a origem mantendo o
    // mesmo id deve forcar a nova linha a chegar a Home.
    MIX(fl[i].base); MIX(fl[i].catId);
    h ^= (unsigned long)fl[i].ini * 31UL + (unsigned long)fl[i].n; h *= 16777619UL;
    h ^= (unsigned long)fl[i].estado; h *= 16777619UL;
    h ^= (unsigned long)fl[i].socialGeracao; h *= 16777619UL;
  }
  for (i = 0; i < qtd; i++) {
    MIX(lista[i].imdb); MIX(lista[i].tipo); MIX(lista[i].titulo);
    MIX(lista[i].poster); MIX(lista[i].backdrop); MIX(lista[i].logo);
    MIX(lista[i].backdropCatalogo); MIX(lista[i].backdropTmdb);
    MIX(lista[i].backdropTrakt); MIX(lista[i].genero); MIX(lista[i].meta);
    MIX(lista[i].classificacao); MIX(lista[i].sinopse);
    h ^= lista[i].listaFontes; h *= 16777619UL;
  }
#undef MIX
  return h;
}

unsigned long cat_assinatura(void) {
  unsigned long h;
  catTravar();
  h = cat_assinatura_de(itens, n, fils, nFils);
  pthread_mutex_unlock(&pubTrava);
  return h;
}

int cat_n(void) { return __atomic_load_n(&n, __ATOMIC_ACQUIRE); }

// PONTEIRO E CONTAGEM DA MESMA TROCA. A troca publica `n = 0`, o ponteiro e
// `n` novo, nessa ordem — mas o ARM da TV nao garante que outro fio veja as
// escritas na ordem feita sem barreira, e ler o `n` novo (maior) com o ponteiro
// velho indexa alem do fim do bloco velho. Com release/acquire, reler o
// ponteiro depois da contagem e achar o mesmo prova que os dois sao do mesmo
// bloco; se mudou no meio, le de novo.
const CatItem *cat_item(int i) {
  for (;;) {
    CatItem *p = __atomic_load_n(&itens, __ATOMIC_ACQUIRE);
    int k = __atomic_load_n(&n, __ATOMIC_ACQUIRE);
    if (!p || k <= 0) return NULL;
    if (__atomic_load_n(&itens, __ATOMIC_ACQUIRE) == p) {
      // As duas divisoes sao chamadas de funcao no ARMv7 (__udivsi3), por item
      // varrido; o indice valido, que e quase todo mundo, nao precisa delas.
      if (i >= 0 && i < k) return &p[i];
      return &p[((i % k) + k) % k];
    }
  }
}

// A regra nao adivinha pelo prefixo: ou os dois ids sao iguais, ou o que
// sobra de um lado e EXATAMENTE ":<temporada>:<episodio>". E o unico sufixo
// que este codigo mesmo cria. A historia inteira (o corte cego no primeiro
// ':' que fazia todo canal "cs:channel:<hash>" virar o mesmo titulo, #37, e
// o episodio absoluto de anime, #697) esta em idbase_mesmo, idbase.h — uma
// regra so, usada tambem por mapa.c, explorar.c e farolsinal.c (CATREVB).
static int mesmoTitulo(const char *a, const char *b) {
  return idbase_mesmo(a, b);
}

void cat_dir_gravacao(const char *dir) {
  if (dir && *dir) snprintf(dirGravacao, sizeof dirGravacao, "%s", dir);
}

// --- INDICE POR IMDb (23/12/2026) --------------------------------------------
// A procura por id andava o acervo inteiro: um CatItem tem ~16 KB, entao era
// uma falha de cache e um strcmp por titulo, e a montagem do feed de amigos a
// fazia duas vezes por evento (ate 128 por passada, no fio de desenho; a pilha
// dos quadros de 72 e 41 ms da TCL cai aqui). Agora fica guardado um hash de 32
// bits por item, contiguo, e so quem casa nele paga a comparacao de verdade.
//
// O HASH IGNORA OS SUFIXOS ":<digitos>" do fim, todos: e o unico jeito de
// idbase_mesmo dizer que dois ids diferentes sao o mesmo titulo, entao ids do
// mesmo titulo tem SEMPRE o mesmo hash. O contrario nao vale ("kitsu:1" e
// "kitsu:2" empatam) e por isso mesmoTitulo continua decidindo.
//
// VALIDADE: bloco, contagem e catMudancas, que sobe em toda escrita de item.
// A mudanca e lida ANTES dos itens: escrita no meio da montagem do indice sobe
// o contador depois, e a proxima procura refaz. Refazer custa uma varredura, o
// mesmo que UMA procura de antes.
static pthread_mutex_t idxTrava = PTHREAD_MUTEX_INITIALIZER; // folha: nada trava sob ela
static uint32_t idxHash[CAT_CAP_MAX];
static const CatItem *idxBloco;
static int idxN = -1;
static unsigned idxMud;

static uint32_t idxHashDe(const char *s) {
  uint32_t h = 2166136261u, base = h;
  int sufixo = 0;               // dentro de um possivel ":<digitos>" final
  if (!s[0]) return 0;
  for (; *s; s++) {
    if (*s == ':') { if (!sufixo) base = h; sufixo = 1; }
    else if (*s < '0' || *s > '9') sufixo = 0;
    h = (h ^ (unsigned char)*s) * 16777619u;
  }
  if (sufixo) h = base;
  return h ? h : 1u;
}

// O primeiro item de indice >= `de` que e o titulo `imdb`, ou -1: a mesma
// resposta da varredura. Trava ocupada (outro fio refazendo o indice) nao faz o
// desenho esperar: ele varre como antes.
static int idxProximo(const char *imdb, int de) {
  int i, achou = -1;
  if (pthread_mutex_trylock(&idxTrava) == 0) {
    unsigned mud = __atomic_load_n(&catMudancas, __ATOMIC_ACQUIRE);
    const CatItem *bloco = __atomic_load_n(&itens, __ATOMIC_ACQUIRE);
    int m = cat_n();
    if (m <= CAT_CAP_MAX) {
      uint32_t h = idxHashDe(imdb);
      if (bloco != idxBloco || m != idxN || mud != idxMud) {
        for (i = 0; i < m; i++) {
          const CatItem *c = cat_item(i);
          idxHash[i] = c ? idxHashDe(c->imdb) : 0;
        }
        idxBloco = bloco; idxN = m; idxMud = mud;
      }
      for (i = de; i < m; i++) {
        const CatItem *c;
        if (idxHash[i] != h) continue;
        c = cat_item(i);
        if (c && c->imdb[0] && mesmoTitulo(c->imdb, imdb)) { achou = i; break; }
      }
      pthread_mutex_unlock(&idxTrava);
      return achou;
    }
    pthread_mutex_unlock(&idxTrava);
  }
  for (i = de; i < cat_n(); i++) {
    const CatItem *c = cat_item(i);
    if (c && c->imdb[0] && mesmoTitulo(c->imdb, imdb)) return i;
  }
  return -1;
}

int cat_indice_por_imdb(const char *imdb) {
  if (!imdb || !imdb[0]) return -1;
  return idxProximo(imdb, 0);
}

int cat_indice_por_imdb_tipo(const char *imdb, const char *tipo) {
  int i, achou = -1;
  if (!imdb || !imdb[0] || !tipo_certo(tipo)) return -1;
  catTravar();
  for (i = 0; itens && i < n; i++) {
    if (tipo_certo(itens[i].tipo) &&
        !strcmp(tipo_base(itens[i].tipo), tipo_base(tipo)) &&
        mesmoTitulo(itens[i].imdb, imdb)) { achou = i; break; }
  }
  pthread_mutex_unlock(&pubTrava);
  return achou;
}

// Os TIPOS das copias de um id (contalib.h): bit 1 = alguma "movie"; bit 2 =
// alguma serie ou de tipo incerto ("anime", vazio). 0 = o id nao esta aqui.
int cat_tipos_do_id(const char *id) {
  int r = 0;
  if (!id || !id[0]) return 0;
  catTravar();
  for (int i = 0; itens && i < n; i++) {
    if (!itens[i].imdb[0] || !mesmoTitulo(itens[i].imdb, id)) continue;
    r |= !strcmp(itens[i].tipo, "movie") ? 1 : 2;
  }
  pthread_mutex_unlock(&pubTrava);
  return r;
}

int cat_tipo_confirmado_por_id(const char *id, char *tipo, unsigned tam) {
  const char *certo = NULL;
  int ok = 0;
  if (!tipo || !tam) return 0;
  tipo[0] = 0;
  if (!id || !id[0]) return 0;
  catTravar();
  for (int i = 0; itens && i < n; i++) {
    const char *t;
    if (!mesmoTitulo(itens[i].imdb, id) || !tipo_certo(itens[i].tipo)) continue;
    t = tipo_base(itens[i].tipo);
    if (certo && strcmp(certo, t)) goto fim;
    certo = t;
  }
  if (certo && strlen(certo) < tam) { snprintf(tipo, tam, "%s", certo); ok = 1; }
fim:
  pthread_mutex_unlock(&pubTrava);
  return ok;
}

// O MESMO TITULO EM DUAS FILEIRAS (#151). A serie que a pessoa esta vendo
// costuma estar em "Continuar assistindo" E na fileira de onde o detalhe foi
// aberto — e os episodios so sao publicados na copia do detalhe. O player
// re-resolvia pelo IMDb com cat_indice_por_imdb, que devolve a PRIMEIRA copia
// (a do CW, no topo): ao trocar de fonte dentro do player, ele reabria nessa
// copia, sem lista, e o "Proximo episodio" sumia. No log do #151 (id 4439):
// detalhe com 132 episodios e, na troca de fonte, "lista com 0 episodios".
//
// Ordem: a copia que o chamador ja tinha, se ainda e o mesmo titulo e tem
// episodios; senao qualquer copia com episodios; senao a do chamador (filme
// nao tem lista); senao a primeira.
int cat_indice_titulo(const char *imdb, int preferido) {
  int i, m = cat_n(), primeiro = -1, comEps = -1, prefOk = 0;
  const CatItem *c;
  if (!imdb || !imdb[0] || m < 1) return -1;
  if (preferido >= 0 && preferido < m && (c = cat_item(preferido)) &&
      c->imdb[0] && mesmoTitulo(c->imdb, imdb)) {
    if (cat_n_episodios(preferido) > 0) return preferido;
    prefOk = 1;
  }
  for (i = 0; comEps < 0 && (i = idxProximo(imdb, i)) >= 0 && i < m; i++) {
    if (primeiro < 0) primeiro = i;
    if (cat_n_episodios(i) > 0) comEps = i;
  }
  if (comEps >= 0) return comEps;
  return prefOk ? preferido : primeiro;
}

int cat_indice_vivo(int indice, const char *imdb) {
  const CatItem *c;
  if (!imdb || !imdb[0]) return indice;
  if (indice >= 0 && indice < cat_n() && (c = cat_item(indice)) && !strcmp(c->imdb, imdb))
    return indice;
  return cat_indice_titulo(imdb, indice);
}

// A IDENTIDADE DA REABERTURA e id base + TIPO. O filme de mesmo id
// republicado no slot da serie (ou em qualquer outro) nao e o titulo da
// sessao: reabrir nele entregava a URL do episodio a um filme. Estrito = o
// mesmo texto, ou os dois certos e da mesma base ("show" = "series"). Lasso =
// um dos lados incerto ("anime", vazio: o /meta ainda confirma), nunca dois
// tipos certos diferentes.
static int reabrirCompat(const CatItem *c, const CatItem *copia, int estrito) {
  if (!c || !c->imdb[0] || !mesmoTitulo(c->imdb, copia->imdb)) return 0;
  if (!strcmp(c->tipo, copia->tipo)) return 1;
  if (tipo_certo(c->tipo) && tipo_certo(copia->tipo)) return !strcmp(tipo_base(c->tipo), tipo_base(copia->tipo));
  return !estrito;
}
// A ordem de cat_indice_vivo/cat_indice_titulo (#151, #697), so entre as
// copias compativeis: o slot do chamador com o id exato; senao a que tem
// episodios (o do chamador primeiro); senao o do chamador; senao a primeira.
static int reabrirAchar(int indice, const CatItem *copia, int estrito) {
  int i, m = cat_n(), primeiro = -1, prefOk = 0;
  const CatItem *c;
  if (indice >= 0 && indice < m && (c = cat_item(indice)) && reabrirCompat(c, copia, estrito)) {
    if (!strcmp(c->imdb, copia->imdb) || cat_n_episodios(indice) > 0) return indice;
    prefOk = 1;
  }
  for (i = 0; i < m; i++) {
    if (!reabrirCompat(cat_item(i), copia, estrito)) continue;
    if (cat_n_episodios(i) > 0) return i;
    if (primeiro < 0) primeiro = i;
  }
  return prefOk ? indice : primeiro;
}
int cat_indice_reabrir(int indice, const CatItem *copia) {
  int i;
  if (!copia || !copia->imdb[0]) return cat_indice_vivo(indice, NULL);
  // Correspondencia ESTRITA primeiro (a serie, nao o slot homonimo); so
  // depois a de tipo incerto; sem nenhuma, a copia volta ao catalogo.
  if ((i = reabrirAchar(indice, copia, 1)) < 0) i = reabrirAchar(indice, copia, 0);
  return i < 0 ? cat_acrescentar(copia) : i;
}

static int normalizarIndice(int indice) {
  int i = cat_n();
  if (i < 1) return -1;
  return ((indice % i) + i) % i;
}

// Sob pubTrava; aplicarUm ja a segura. Ordem: pubTrava -> epTrava.
static void apontarEpisodio(int indice, int temporada, int episodio) {
  int e;
  if (!(temporada >= 0 && episodio > 0)) return;
  if (itens[indice].temporada != temporada || itens[indice].episodio != episodio) {
    itens[indice].nomeEpisodio[0] = 0;
    itens[indice].tvdbEp = 0;
  }
  itens[indice].temporada = temporada;
  itens[indice].episodio  = episodio;
  mudou();
  for (e = 0; e < cat_n_episodios(indice); e++) {
    const CatEp *ep = cat_episodio(indice, e);
    if (ep && ep->temporada == temporada && ep->episodio == episodio) {
      snprintf(itens[indice].nomeEpisodio, sizeof itens[indice].nomeEpisodio, "%s", ep->nome);
      break;
    }
  }
}

// Mutacao por evento, sem acrescentar trava as leituras do desenho.
void cat_apontar_episodio(int indice, int temporada, int episodio) {
  CAT_TESTE_ANTES_TRAVA();
  catTravar();
  indice = normalizarIndice(indice);
  if (indice >= 0) apontarEpisodio(indice, temporada, episodio);
  pthread_mutex_unlock(&pubTrava);
}

static void aplicarUm(int indice, double posSeg, double durSeg, int temporada, int episodio) {
  itens[indice].progresso = (int)(100.0 * posSeg / durSeg);
  itens[indice].restanteMin = (int)((durSeg - posSeg) / 60.0 + 0.5);
  itens[indice].restanteSeg = (int)((durSeg - posSeg) + 0.999);
  apontarEpisodio(indice, temporada, episodio);
}

// AS COPIAS DA MESMA OBRA (issue #208). O mesmo filme costuma estar em
// "Continuar assistindo" E numa fileira de catalogo, e cada copia e um CatItem
// com o seu `progresso` — e e o da copia ABERTA que o botao do detalhe
// ("Retomar"/"Reproduzir") e o player (retomarPct) leem. Quem gravava so
// numa copia (o player na que tocou, o sync em cat_indice_por_imdb = a
// primeira, o disco na primeira que casava) deixava o tile da outra fileira
// em "Reproduzir", comecando do zero. Medido em tests/retomar_copias.sh: CW a
// 40%, tile da fileira de catalogo a 0.
static int mesmaCopiaEm(const CatItem *v, int a, int b) {
  if (a == b || !v[a].imdb[0] || !v[b].imdb[0]) return 0;
  if (v[a].tipo[0] && v[b].tipo[0] && strcmp(v[a].tipo, v[b].tipo)) return 0;
  return mesmoTitulo(v[a].imdb, v[b].imdb);
}
static int mesmaCopia(int a, int b) { return mesmaCopiaEm(itens, a, b); }

// A COPIA E DA MESMA OBRA DA SESSAO? O mesmo texto de tipo, ou os dois certos
// e da mesma base ("show" = "series"). NUNCA pela base de um tipo incerto:
// tipo_base("anime") e tipo_base("") dao "movie", e era assim que gravar 50% do
// filme espelhava 50% no card anime (ou sem tipo) de mesmo id.
static int espelhoMesmoTipo(const char *copia, const char *sessao) {
  if (!strcmp(copia, sessao)) return 1;
  return tipo_certo(copia) && tipo_certo(sessao) && !strcmp(tipo_base(copia), tipo_base(sessao));
}
// O ESPELHO EM MEMORIA por identidade (id + tipo), numa so trava de publicacao:
// todas as copias do mesmo titulo (mesmoTitulo + espelhoMesmoTipo) recebem a
// posicao. Nenhum indice de quem chama. 1 = havia ao menos uma copia.
static int aplicarPorIdTravado(const char *imdb, const char *tipo, double posSeg, double durSeg,
                               int temporada, int episodio) {
  int j, primeiro = -1;
  if (!tipo) tipo = "";
  for (j = 0; itens && j < n; j++) {
    if (!itens[j].imdb[0] || !mesmoTitulo(itens[j].imdb, imdb)) continue;
    if (!espelhoMesmoTipo(itens[j].tipo, tipo)) continue;
    aplicarUm(j, posSeg, durSeg, temporada, episodio);
    if (primeiro < 0) primeiro = j;
    else itens[j].retomadoMs = itens[primeiro].retomadoMs;
  }
  if (primeiro >= 0) mudou();
  return primeiro >= 0;
}
// O PROGRESSO DE UM TITULO PELA IDENTIDADE, nunca por slot: a regra dos
// servidores pessoais (jfid: so a memoria, nunca a conta) e decidida pelo id;
// o arquivo (progresso.c) e gravado pelo id FORA da trava do catalogo; e o
// espelho em memoria cobre, sob UMA trava, todas as copias do titulo. Uma
// republicacao no meio (CAT_TESTE_ANTES_TRAVA) so muda quais slots sao copias.
int cat_salvar_progresso_id(const char *imdb, const char *tipo, double posSeg, double durSeg,
                            int temporada, int episodio, int tocou) {
  char id[sizeof(((CatItem *)0)->imdb)], videoId[64] = "";
  int ok;
  if (!imdb || !imdb[0] || durSeg <= 1.0) return 0;
  snprintf(id, sizeof id, "%s", imdb);
  if (!jfid_e(id)) {
    // O id do video do episodio pela copia do MESMO tipo (o filme homonimo
    // nao e fonte), sob a trava so pelo tempo de copiar o texto: o arquivo
    // abaixo e gravado FORA da trava do catalogo.
    if (episodio > 0) {
      int j, k = -1;
      catTravar();
      for (j = 0; itens && j < n && k < 0; j++)
        if (itens[j].imdb[0] && mesmoTitulo(itens[j].imdb, id) && espelhoMesmoTipo(itens[j].tipo, tipo ? tipo : "")) k = j;
      if (k >= 0) cat_id_stream_locked(k, temporada, episodio, videoId, sizeof videoId);
      pthread_mutex_unlock(&pubTrava);
    }
    if (!prog_gravar_local_video(id, temporada, episodio, posSeg, durSeg, tocou,
                                 videoId[0] ? videoId : NULL)) return 0;
  } else prog_gravar_local_video(id, temporada, episodio, posSeg, durSeg, tocou, NULL);   // nao grava; solta o adiado
  CAT_TESTE_ANTES_TRAVA();
  catTravar();
  ok = aplicarPorIdTravado(id, tipo, posSeg, durSeg, temporada, episodio);
  pthread_mutex_unlock(&pubTrava);
  return ok || !jfid_e(id);
}

void cat_aplicar_progresso(int indice, double posSeg, double durSeg, int temporada, int episodio) {
  int j;
  if (durSeg <= 1.0) return;
  CAT_TESTE_ANTES_TRAVA();
  catTravar();
  indice = normalizarIndice(indice);
  if (indice < 0) { pthread_mutex_unlock(&pubTrava); return; }
  aplicarUm(indice, posSeg, durSeg, temporada, episodio);
  for (j = 0; j < n; j++)
    if (mesmaCopia(indice, j)) {
      aplicarUm(j, posSeg, durSeg, temporada, episodio);
      itens[j].retomadoMs = itens[indice].retomadoMs;
    }
  mudou();
  pthread_mutex_unlock(&pubTrava);
}

// O PROGRESSO DO DISCO E APLICADO NO BLOCO NOVO, ANTES DE ELE SER PUBLICADO
// (#203). Era aplicado depois da troca, sem trava, direto em itens[] — e o TSAN
// pegou: aplicarUm escrevendo no bloco que o desenho estava lendo
// (continuar_desenhar). Pior que a corrida de leitura era o que podia vir junto:
// `m = cat_n()` lido no comeco e itens[j] indexado ate m depois de outro fio
// trocar o bloco por um MENOR (cat_trocar_continuar encolhendo a fileira,
// cat_tirar_continuar), e escrita num bloco ja aposentado que cat_quadro libera
// no quadro seguinte. E o `static ProgRegistro regs[]` era o mesmo para dois
// publicadores (o fio de montar() e o de "Continuar assistindo", o segundo as
// vezes sem contTrava: desc_continuar_otimista so tenta).
//
// Agora: o disco e lido FORA de qualquer trava, num vetor de quem chama
// (lerProgresso), e aplicado no vetor `v` que so quem chama enxerga.
//
// Sem procurar o nome do episodio (cat_apontar_episodio faria): o bloco novo
// tem as faixas de episodio zeradas na publicacao, entao a busca nunca achava
// nada aqui — so limpava o nome quando o episodio muda, e isso continua.
static void apontarEm(CatItem *v, int i, int temporada, int episodio) {
  if (!(temporada >= 0 && episodio > 0)) return;
  if (v[i].temporada != temporada || v[i].episodio != episodio) {
    v[i].nomeEpisodio[0] = 0;
    v[i].tvdbEp = 0;
  }
  v[i].temporada = temporada;
  v[i].episodio  = episodio;
}
static void aplicarUmEm(CatItem *v, int i, double posSeg, double durSeg, int temporada, int episodio) {
  v[i].progresso = (int)(100.0 * posSeg / durSeg);
  v[i].restanteMin = (int)((durSeg - posSeg) / 60.0 + 0.5);
  v[i].restanteSeg = (int)((durSeg - posSeg) + 0.999);
  apontarEm(v, i, temporada, episodio);
}

// Depois do disco: a copia sem progresso OU com progresso mais velho herda
// o da copia mais nova (inclusive CW remoto sem registro local). Pular toda
// copia nao zerada deixava episodio e percentual antigos na copia com meta:
// escolher fonte reabria nela e player_definir_episodio zerava a retomada.
// As fontes sao poucas (o que tem barra), entao o laco interno e sobre elas e
// nao sobre o catalogo inteiro — milhares de itens ao quadrado na TV, nao.
//
// A COPIA QUE A PESSOA TIROU NAO E FONTE. Isto rodava DEPOIS de
// podarContinuar(removidoVence) e o card tirado ja nao estava no vetor; agora
// roda antes da publicacao (e da poda), entao a mesma regra entra aqui.
// A Next Up seed shares the watched episode's timestamp, but points ahead.
// Replaying that episode's progress must not turn the seed back into it.
//
// A FINISHED earlier episode never pulls the seed back, whatever the clocks
// say. Trakt's watched_at comes to the minute and the local record is written
// when the player closes, so the record is often seconds NEWER than the seed
// (02:12:52 against 02:12:00, Dexter S2E4 on the C5). The card then went back
// to the finished episode, and with the next one not aired yet
// continuar_desenhar had nothing to swap it for: S2E4 at 100% instead of S2E5
// with its air date. A partial record still needs the timestamp.
extern int ajustes_cw_concluido(void) __attribute__((weak));
static int aSeguirAdiante(const CatItem *item, int t, int e, long long ms, int pct) {
  int concluido = ajustes_cw_concluido ? ajustes_cw_concluido() : 90;
  if (strcmp(item->tipo, "series") || item->progresso != 0 || e <= 0 ||
      !(item->temporada > t || (item->temporada == t && item->episodio > e)))
    return 0;
  if (pct >= concluido) return 1;
  return item->retomadoMs > 0 && item->retomadoMs >= ms;
}
// A ORIGEM DO PROGRESSO de cada card no vetor (`origem`, m bytes; NULL = todos
// nativos): ORIGEM_FILME = o registro de FILME do disco o pos ali (o card
// "movie", ou o card sem tipo como copia legada dele, #208). O card sem tipo
// e uma ponte (mesmaCopiaEm o casa com qualquer tipo), entao o progresso que
// ele so tem POR SER copia do filme nao segue para o card "anime" (ou de outro
// tipo) de mesmo id: filme -> sem tipo -> anime seria o filme gravado no anime.
// O que o card sem tipo tem de seu (ORIGEM_NATIVA) espalha como sempre.
enum { ORIGEM_NATIVA = 0, ORIGEM_FILME = 1 };
static int origemCabe(const CatItem *v, const unsigned char *origem, int fonte, int alvo) {
  if (!origem || origem[fonte] != ORIGEM_FILME) return 1;
  return !v[alvo].tipo[0] || !strcmp(v[alvo].tipo, "movie");
}

// Indice temporario por id-base para a reaplicacao de progresso. O caminho
// antigo comparava cada registro do disco com cada item do catalogo
// (480 x ate 8000 ids no Android, duas vezes por publicacao). A tabela so
// escolhe candidatos; `mesmoTitulo` continua decidindo a identidade, entao a
// ordem e o resultado ficam os mesmos e qualquer falta de memoria cai no
// percurso linear original.
typedef struct {
  int nBaldes;
  uint16_t *head;
  uint16_t *next;
  unsigned char *mem;
} CatTituloIndice;

// Fora do IMDb, um id sem nenhum ':' nao tem o "<prefixo>:<id>" esperado.
// idbase_mesmo ainda pode casa-lo pelo sufixo numerico generico ("abc" com
// "abc:1"), quando a chave indexada dos dois lados seria diferente. Esse caso
// patologico fica num balde extra examinado por toda busca indexada; uma
// busca que ja nasce patologica usa a varredura linear. Assim a saida exata e
// preservada sem derrubar o indice do catalogo inteiro.
static int tituloSemPrefixoIndexavel(const char *id) {
  return id && id[0] && !idbase_e_imdb(id) && !strchr(id, ':');
}

static unsigned tituloHash(const char *s, size_t len) {
  unsigned h = 2166136261u;
  for (size_t i = 0; i < len; i++) {
    h ^= (unsigned char)s[i];
    h *= 16777619u;
  }
  return h;
}

static void tituloIndiceLibertar(CatTituloIndice *ix) {
  if (!ix) return;
  free(ix->mem);
  memset(ix, 0, sizeof *ix);
}

static int tituloIndiceMontar(CatTituloIndice *ix, const CatItem *v, int m) {
  size_t bytes;
  if (!ix || !v || m < 1 || m >= UINT16_MAX) return 0;
  memset(ix, 0, sizeof *ix);
  ix->nBaldes = 16;
  while (ix->nBaldes < m && ix->nBaldes < 32768) ix->nBaldes *= 2;
  bytes = (size_t)(ix->nBaldes + 1) * sizeof(uint16_t) + (size_t)m * sizeof(uint16_t);
  ix->mem = malloc(bytes);
  if (!ix->mem) return 0;
  ix->head = (uint16_t *)ix->mem;
  ix->next = (uint16_t *)(ix->mem + (size_t)(ix->nBaldes + 1) * sizeof(uint16_t));
  for (int i = 0; i <= ix->nBaldes; i++) ix->head[i] = UINT16_MAX;
  // Insercao de tras para frente: a lista de cada balde sai em ordem crescente
  // de item, exatamente como a varredura linear original.
  for (int i = m - 1; i >= 0; i--) {
    size_t len;
    ix->next[i] = UINT16_MAX;
    if (!v[i].imdb[0]) continue;
    len = idbase_len(v[i].imdb);
    // Id fora do formato esperado (comecando em ':', longo demais ou sem o
    // prefixo de addon) vai para o balde extra nBaldes. Ele participa de toda
    // busca indexada na ordem certa, porque idbase_mesmo pode casa-lo mesmo
    // quando a chave calculada dos dois lados difere.
    unsigned b = (unsigned)ix->nBaldes;
    if (len && len <= 255 && !tituloSemPrefixoIndexavel(v[i].imdb))
      b = tituloHash(v[i].imdb, len) & (unsigned)(ix->nBaldes - 1);
    ix->next[i] = ix->head[b];
    ix->head[b] = (uint16_t)i;
  }
  return 1;
}

typedef struct {
  const CatItem *v;
  const CatTituloIndice *ix;
  const char *id;
  size_t len;
  int m;
  int j;
  int jFora;
} CatTituloIter;

static void tituloIterInicio(CatTituloIter *it, const CatItem *v, int m,
                             const CatTituloIndice *ix, const char *id) {
  memset(it, 0, sizeof *it);
  it->v = v;
  it->ix = ix;
  it->id = id;
  it->m = m;
  it->len = idbase_len(id);
  if (!ix || !it->len || it->len > 255 || tituloSemPrefixoIndexavel(id)) {
    it->ix = NULL;
    it->j = 0;
    return;
  }
  {
    unsigned b = tituloHash(id, it->len) & (unsigned)(ix->nBaldes - 1);
    it->j = ix->head[b] == UINT16_MAX ? -1 : (int)ix->head[b];
    it->jFora = ix->head[ix->nBaldes] == UINT16_MAX ? -1 : (int)ix->head[ix->nBaldes];
  }
}

// Devolve o proximo indice candidato na ordem original. Sem indice, percorre
// o vetor inteiro como o codigo anterior; com indice, intercala o balde do
// prefixo-base e o balde extra de ids fora do formato. Colisoes de hash podem
// sair aqui: o teste final de identidade continua no chamador, como na
// varredura original.
static int tituloIterProximo(CatTituloIter *it) {
  int j;
  if (!it->ix) return it->j < it->m ? it->j++ : -1;
  if (it->j < 0 && it->jFora < 0) return -1;
  if (it->jFora >= 0 && (it->j < 0 || it->jFora < it->j)) {
    j = it->jFora;
    it->jFora = it->ix->next[j] == UINT16_MAX ? -1 : (int)it->ix->next[j];
    return j;
  }
  j = it->j;
  it->j = it->ix->next[j] == UINT16_MAX ? -1 : (int)it->ix->next[j];
  return j;
}

// The card is a Next Up already past this account row (aSeguirAdiante, as on the
// disk path). Without this, S1E7 and S1E6 finished on another device turned a
// Next Up on S1E8 into "S1E6 at 100%", and the card offered S1E7 again.
// A friend's card has the friend's episode and time, so it says nothing here.
static int cardAdiante(const CatItem *c, const CatProgressoAplicacao *p) {
  return !c->socialNome[0] &&
         aSeguirAdiante(c, p->temporada, p->episodio, p->quandoMs,
                        (int)(100.0 * p->posSeg / p->durSeg));
}

// Resolve e aplica um lote de progresso remoto sob a mesma trava. Cada evento
// continua na ordem de entrada e o criterio de copia e o mesmo de
// cat_aplicar_progresso; o indice temporario so evita reler o catalogo inteiro
// para procurar o titulo e as copias. Resolver e aplicar juntos tambem impede
// que uma republicacao no meio transforme o indice em apontador para outro
// titulo. Sem memoria para o indice, o fallback varre linearmente com as
// mesmas guardas por copia.
int cat_aplicar_progresso_lote(const CatProgressoAplicacao *v, int qtd) {
  CatTituloIndice ix;
  int k, encontrados = 0, temIx;
  if (!v || qtd < 1) return 0;
  CAT_TESTE_ANTES_TRAVA();
  catTravar();
  temIx = tituloIndiceMontar(&ix, itens, n);
  if (!temIx) {
    for (k = 0; k < qtd; k++) {
      int indice = -1, j, aplicou = 0, indiceAdiante;
      if (!v[k].imdb || !v[k].imdb[0] || !tipo_certo(v[k].tipo) || !itens || n < 1) continue;
      for (j = 0; j < n; j++)
        if (tipo_certo(itens[j].tipo) &&
            !strcmp(tipo_base(itens[j].tipo), tipo_base(v[k].tipo)) &&
            mesmoTitulo(itens[j].imdb, v[k].imdb)) { indice = j; break; }
      if (indice < 0) continue;
      encontrados++;
      if (v[k].durSeg <= 1.0) continue;
      indiceAdiante = cardAdiante(&itens[indice], &v[k]);
      if (!indiceAdiante) {
        aplicarUm(indice, v[k].posSeg, v[k].durSeg, v[k].temporada, v[k].episodio);
        aplicou = 1;
      }
      for (j = 0; j < n; j++)
        if (j != indice && mesmaCopia(indice, j) && !cardAdiante(&itens[j], &v[k])) {
          aplicarUm(j, v[k].posSeg, v[k].durSeg, v[k].temporada, v[k].episodio);
          itens[j].retomadoMs = indiceAdiante && v[k].quandoMs > 0
                                ? v[k].quandoMs : itens[indice].retomadoMs;
          aplicou = 1;
        }
      if (aplicou) mudou();
    }
    pthread_mutex_unlock(&pubTrava);
    return encontrados;
  }
  for (k = 0; k < qtd; k++) {
    CatTituloIter it;
    int indice = -1, j, aplicou = 0, indiceAdiante;
    if (!v[k].imdb || !v[k].imdb[0] || !tipo_certo(v[k].tipo) || !itens || n < 1) continue;
    tituloIterInicio(&it, itens, n, &ix, v[k].imdb);
    while ((j = tituloIterProximo(&it)) >= 0)
      if (tipo_certo(itens[j].tipo) &&
          !strcmp(tipo_base(itens[j].tipo), tipo_base(v[k].tipo)) &&
          mesmoTitulo(itens[j].imdb, v[k].imdb)) { indice = j; break; }
    if (indice < 0) continue;
    encontrados++;
    if (v[k].durSeg <= 1.0) continue;
    indiceAdiante = cardAdiante(&itens[indice], &v[k]);
    if (!indiceAdiante) {
      aplicarUm(indice, v[k].posSeg, v[k].durSeg, v[k].temporada, v[k].episodio);
      aplicou = 1;
    }
    tituloIterInicio(&it, itens, n, &ix, itens[indice].imdb);
    while ((j = tituloIterProximo(&it)) >= 0)
      if (mesmaCopia(indice, j) && !cardAdiante(&itens[j], &v[k])) {
        aplicarUm(j, v[k].posSeg, v[k].durSeg, v[k].temporada, v[k].episodio);
        itens[j].retomadoMs = indiceAdiante && v[k].quandoMs > 0
                              ? v[k].quandoMs : itens[indice].retomadoMs;
        aplicou = 1;
      }
    if (aplicou) mudou();
  }
  tituloIndiceLibertar(&ix);
  pthread_mutex_unlock(&pubTrava);
  return encontrados;
}

static void espalharEm(CatItem *v, int m, const unsigned char *origem,
                       const CatTituloIndice *ix) {
  int i, j, nf = 0;
  unsigned char *ehFonte;
  for (i = 0; i < m; i++) if (v[i].progresso > 0 && v[i].imdb[0]) nf++;
  if (!nf) return;
  ehFonte = calloc(((size_t)m + 7) / 8, 1);
  if (!ehFonte) return;
  for (i = 0, nf = 0; i < m; i++)
    if (v[i].progresso > 0 && v[i].imdb[0] && !removidoVence(&v[i], NULL)) {
      ehFonte[i >> 3] |= (unsigned char)(1u << (i & 7));
      nf++;
    }
  for (j = 0; j < m && nf; j++) {
    CatTituloIter it;
    int melhor = -1;
    if (!v[j].imdb[0]) continue;
    tituloIterInicio(&it, v, m, ix, v[j].imdb);
    while ((i = tituloIterProximo(&it)) >= 0) {
      if (!(ehFonte[i >> 3] & (unsigned char)(1u << (i & 7))) ||
          !mesmaCopiaEm(v, i, j) || !origemCabe(v, origem, i, j)) continue;
      if (aSeguirAdiante(&v[j], v[i].temporada, v[i].episodio, v[i].retomadoMs,
                         v[i].progresso)) continue;
      if (v[j].progresso > 0 && v[i].retomadoMs <= v[j].retomadoMs) continue;
      if (melhor < 0 || v[i].retomadoMs > v[melhor].retomadoMs) melhor = i;
    }
    if (melhor < 0) continue;
    v[j].progresso   = v[melhor].progresso;
    v[j].restanteMin = v[melhor].restanteMin;
    v[j].restanteSeg = v[melhor].restanteSeg;
    v[j].retomadoMs  = v[melhor].retomadoMs;
    apontarEm(v, j, v[melhor].temporada, v[melhor].episodio);
    v[j].tvdbEp = v[melhor].tvdbEp;
  }
  free(ehFonte);
}

// O ponto de um titulo adiado (ver progresso.h): o cartao de Continuar nao esta
// no lote para espalhar, entao as copias o herdam do que foi guardado.
__attribute__((weak)) int prog_adiados_validos(ProgAdiado *saida, int max) {
  (void)saida; (void)max; return 0;
}
static void aplicarAdiadosEm(CatItem *v, int m, const CatTituloIndice *ix) {
  ProgAdiado *a = malloc(sizeof *a * 64);
  int i, j, k = a ? prog_adiados_validos(a, 64) : 0;
  for (i = 0; i < k; i++) {
    CatTituloIter it;
    tituloIterInicio(&it, v, m, ix, a[i].obra);
    while ((j = tituloIterProximo(&it)) >= 0) {
      if (!v[j].imdb[0] || !mesmoTitulo(v[j].imdb, a[i].obra)) continue;
      if (v[j].retomadoMs > a[i].pontoMs ||
          (v[j].progresso > 0 && v[j].retomadoMs >= a[i].pontoMs)) continue;
      if (aSeguirAdiante(&v[j], a[i].temporada, a[i].episodio, a[i].pontoMs, a[i].pct)) continue;
      v[j].progresso   = a[i].pct;
      v[j].restanteMin = a[i].restanteMin;
      v[j].restanteSeg = a[i].restanteSeg;
      v[j].retomadoMs  = a[i].pontoMs;
      apontarEm(v, j, a[i].temporada, a[i].episodio);
    }
  }
  free(a);
}

// Fora de trava: prog_ler tem a dele. NULL com *k = 0 se nao ha nada (ou sem
// memoria) — aplicarProgressoEm aceita e so espalha.
static ProgRegistro *lerProgresso(int *k) {
  ProgRegistro *regs = malloc(sizeof(ProgRegistro) * PROG_MAX);
  *k = regs ? prog_ler(regs, PROG_MAX) : 0;
  if (*k < 1) { free(regs); regs = NULL; *k = 0; }
  return regs;
}

// Reaplica o que esta em progresso.c sobre `v` (m itens). Os registros vem do
// mais novo para o mais antigo, e cada titulo recebe so o primeiro que casar:
// numa serie com varios episodios gravados, e o episodio mais recente que a
// fileira e o "Retomar" querem mostrar.
static int aplicarProgressoEm(CatItem *v, int m, const ProgRegistro *regs, int k) {
  char *tocado;
  unsigned char *origem;
  CatTituloIndice ix;
  const CatTituloIndice *pix;
  int i, aplicados = 0;
  if (!v || m < 1) return 0;
  pix = tituloIndiceMontar(&ix, v, m) ? &ix : NULL;
  if (k < 1 || !regs) {
    espalharEm(v, m, NULL, pix);
    aplicarAdiadosEm(v, m, pix);
    tituloIndiceLibertar(&ix);
    return 0;
  }
  tocado = calloc((size_t)m, 1);
  if (!tocado) { tituloIndiceLibertar(&ix); return 0; }
  origem = calloc((size_t)m, 1);
  if (!origem) { free(tocado); tituloIndiceLibertar(&ix); return 0; }
  for (i = 0; i < k; i++) {
    CatTituloIter it;
    int j, maisNova = 0;
    // O instante decide pela OBRA, nao por copia: se alguma copia (o card do
    // Trakt) e mais nova que este registro, nenhuma copia recebe o registro —
    // espalharEm, no fim, da a todas o estado da mais nova.
    tituloIterInicio(&it, v, m, pix, regs[i].contentId);
    while ((j = tituloIterProximo(&it)) >= 0)
      if (v[j].imdb[0] && mesmoTitulo(v[j].imdb, regs[i].contentId) &&
          v[j].retomadoMs > 0 && v[j].retomadoMs > regs[i].lastWatchedMs) maisNova = 1;
    tituloIterInicio(&it, v, m, pix, regs[i].contentId);
    while ((j = tituloIterProximo(&it)) >= 0) {
      if (tocado[j] || !v[j].imdb[0] || !mesmoTitulo(v[j].imdb, regs[i].contentId)) continue;
      // O REGISTRO DO FILME (sem T/E) so vai a card de filme: o card "anime"
      // (ou serie) de mesmo id nunca e normalizado para filme. Card sem tipo
      // segue como copia de qualquer uma (mesmaCopiaEm, #208).
      if (regs[i].episodio <= 0 && !strcmp(regs[i].tipo, "movie") && v[j].tipo[0] && strcmp(v[j].tipo, "movie"))
        continue;
      if (maisNova || aSeguirAdiante(&v[j], regs[i].temporada, regs[i].episodio,
                                   regs[i].lastWatchedMs,
                                   regs[i].durSeg > 1.0 ? (int)(100.0 * regs[i].posSeg / regs[i].durSeg) : 0)) {
        tocado[j] = 1; continue;
      }
      // O ITEM QUE JA E MAIS NOVO QUE O DISCO NAO VOLTA NO TEMPO. O item do
      // Trakt (pausado ou "a seguir", issue #66) traz o instante em
      // retomadoMs; um registro local mais velho — o S1E1 a 3% de 8/9 quando
      // o Trakt diz "viu o S1E1 inteiro em 19/9, a seguir o S1E2" — punha o
      // episodio ja visto de volta no card, com o selo do outro. Mesma regra
      // de montarContinuar: o instante decide.
      // TODAS as copias, e nao so a primeira (#208): o `break` daqui dava o
      // registro so ao card do CW, que vem antes da fileira de catalogo.
      if (regs[i].durSeg > 1.0) {
        aplicarUmEm(v, j, regs[i].posSeg, regs[i].durSeg, regs[i].temporada, regs[i].episodio);
        aplicados++;
      }
      // O estado deste card e o do registro do FILME (aplicado agora, ou ja
      // igual a ele numa reaplicacao): ele nao e ponte para outro tipo.
      if (regs[i].episodio <= 0 && !strcmp(regs[i].tipo, "movie")) origem[j] = ORIGEM_FILME;
      tocado[j] = 1;
    }
  }
  free(tocado);
  espalharEm(v, m, origem, pix);
  aplicarAdiadosEm(v, m, pix);
  free(origem);
  tituloIndiceLibertar(&ix);
  return aplicados;
}

// TIRA O ITEM DA JANELA DA FILEIRA QUE O CONTEM. Issue #22.
//
// cat_zerar_progresso, logo abaixo, apaga o que a legenda desenha — mas o card
// CONTINUA na fileira, agora sem barra, ate a proxima remontagem do catalogo.
// Foi o que o relator descreveu depois do conserto das tres fontes: "e removido
// mesmo, mas so some quando eu fecho o app e abro de novo".
//
// COMO, sem quebrar as outras fileiras: as janelas sao disjuntas e contiguas
// (ver CatFileira em catalogo.h), entao um item pertence a UMA fileira so.
// Encolher `n` e deslocar o resto DENTRO da janela nao move nenhum indice de
// outra fileira — o que sobra e um slot orfao no fim, que fileira nenhuma
// referencia. Compactar o vetor de itens, que seria o reflexo obvio, faria o
// contrario: mudaria o `ini` de todas as fileiras seguintes.
//
// ORDEM DAS DUAS ESCRITAS, e ela importa porque o fio de desenho le sem trava:
// `n` desce PRIMEIRO. Um leitor no meio disso ve a fileira uma unidade menor
// com o conteudo ainda antigo — um quadro com o card repetido no pior caso —,
// nunca um indice fora da janela. Na ordem inversa ele leria o slot orfao.
//
// A REVISAO SOBE AQUI TAMBEM (medido em 22/09, tests/cwremover.sh). A home
// (sincronizarFileiras) ganhou na 1.4 um guarda curto por contadores: com
// cat_revisao, fil_revisao, col_revisao e o numero de fileiras iguais ela sai
// sem olhar as janelas. Esta funcao encolhia `n` sem bumpar nada, entao a home
// seguia com a contagem VELHA: o card tirado era coberto pelo vizinho e o
// ultimo aparecia duas vezes (o slot orfao), e so a proxima republicacao
// acertava a fileira. So quando a fileira esvaziava — nFils mudava — a home
// via na hora. E o mesmo contrato de cat_trocar_continuar, que faz a mesma
// operacao por troca de bloco e sempre bumpou.
//
// AS FAIXAS DE EPISODIO ANDAM JUNTO com os itens: epIni/epQtd sao por indice,
// e deslocar so os itens deixava cada titulo apos o tirado com os episodios do
// vizinho na pagina de detalhe.
//
// Chamar com pubTrava tomada. `r` e a fileira que contem `indice`.
static void tirarDaJanela(int r, int indice) {
  CatFileira *f = &fils[r];
  int quantos, orfao;
  f->n--;
  quantos = f->ini + f->n - indice;
  orfao = f->ini + f->n;
  if (quantos > 0) {
    memmove(&itens[indice], &itens[indice + 1], sizeof(CatItem) * (size_t)quantos);
    memmove(itensSense + indice, itensSense + indice + 1, (size_t)quantos);
  }
  pthread_mutex_lock(&epTrava);
  if (quantos > 0 && epIni && epQtd && orfao < nFaixas) {
    memmove(&epIni[indice], &epIni[indice + 1], sizeof(int) * (size_t)quantos);
    memmove(&epQtd[indice], &epQtd[indice + 1], sizeof(int) * (size_t)quantos);
  }
  if (epQtd && orfao < nFaixas) epQtd[orfao] = 0;
  epVersaoSobe();   // os indices andaram: caches derivados recalculam
  pthread_mutex_unlock(&epTrava);
  // Fileira que esvaziou sai da lista, senao a home desenha um titulo com
  // nada embaixo. Mesmo protocolo: zera a contagem antes de mexer no vetor.
  if (f->n < 1) {
    int k, total = nFils;
    nFils = 0;
    for (k = r; k + 1 < total; k++) fils[k] = fils[k + 1];
    nFils = total - 1;
  }
  revisaoSobe(); mudou();
}

// Devolve 1 se achou e tirou.
int cat_tirar_item_da_fileira(int indice) {
  int r;
  if (indice < 0 || indice >= n) return 0;
  catTravar();
  for (r = 0; r < nFils; r++) {
    CatFileira *f = &fils[r];
    char nome[sizeof f->chave];
    if (indice < f->ini || indice >= f->ini + f->n) continue;
    // COPIA O NOME ANTES, porque a compactacao em tirarDaJanela sobrescreve
    // fils[r] com a fileira seguinte — ler f->chave depois dela imprime o nome
    // ERRADO. O teste pegou: tirando os tres itens da "retomada", a terceira
    // linha dizia "populares".
    snprintf(nome, sizeof nome, "%s", f->chave);
    tirarDaJanela(r, indice);
    printf("[cat] item %d tirado da fileira \"%s\"\n", indice, nome);
    fflush(stdout);
    pthread_mutex_unlock(&pubTrava);
    return 1;
  }
  pthread_mutex_unlock(&pubTrava);
  return 0;
}

// FRACO pelo mesmo motivo de tend_registrar no topo: os testes leves compilam
// catalogo.c sem progresso.c. No app progresso.c define a de verdade.
__attribute__((weak)) int prog_removido_vence(const char *imdb, long long instanteMs) {
  (void)imdb; (void)instanteMs; return 0;
}
__attribute__((weak)) int prog_adiado_vence(const char *imdb, long long instanteMs) {
  (void)imdb; (void)instanteMs; return 0;
}
__attribute__((weak)) int prog_tocou(const char *imdb) { (void)imdb; return -1; }

static int fileiraContinuar(void) {
  int r;
  for (r = 0; r < nFils; r++) if (!strcmp(fils[r].chave, "continue_watching")) return r;
  return -1;
}

// Tira da janela de "Continuar assistindo" os itens para os quais `quer`
// responde 1. Do fim para o comeco, para o indice seguinte nao andar debaixo
// do laco. pubTrava tomada. Devolve quantos saíram.
static int podarContinuar(int (*quer)(const CatItem *, const void *), const void *u) {
  int r = fileiraContinuar(), i, tirados = 0;
  if (r < 0) return 0;
  for (i = fils[r].ini + fils[r].n - 1; r >= 0 && i >= fils[r].ini; i--) {
    if (!quer(&itens[i], u)) continue;
    { int era = nFils;
      tirarDaJanela(r, i);
      tirados++;
      if (nFils != era) break; }   // esvaziou: a fileira nao existe mais
  }
  return tirados;
}

static int mesmaObraQue(const CatItem *c, const void *u) {
  char a[32], b[32];
  id_base(c->imdb, a, sizeof a);
  id_base((const char *)u, b, sizeof b);
  return a[0] && !strcmp(a, b);
}

// A remocao vence o item: ver prog_removido_vence. retomadoMs e o paused_at do
// Trakt/Simkl ou o lastWatched da conta; 0 perde, e a propria funcao consulta o
// registro local para o caso "assistiu de novo aqui".
static int removidoVence(const CatItem *c, const void *u) {
  (void)u;
  return c->imdb[0] && prog_removido_vence(c->imdb, c->retomadoMs);
}

// Fora da fileira: removido, ou adiado (que nao deixa de ser fonte de ponto).
static int foraDoContinuar(const CatItem *c, const void *u) {
  return removidoVence(c, u) || (c->imdb[0] && prog_adiado_vence(c->imdb, c->retomadoMs));
}

// "TIRAR DE CONTINUAR ASSISTINDO", NA HORA E POR IDENTIDADE.
//
// Por imdb, e nao pelo indice que a modal guardou: o fio de
// desc_refazer_continuar troca o bloco (cat_trocar_continuar) a qualquer
// instante, e um indice de antes da troca tiraria OUTRO titulo. Sob pubTrava a
// busca e a remocao enxergam o mesmo bloco. Tira TODOS os cards da mesma obra
// na janela — episodios diferentes da mesma serie sao um card so para quem
// esta olhando.
int cat_tirar_continuar(const char *imdb) {
  int k;
  if (!imdb || !imdb[0]) return 0;
  catTravar();
  k = podarContinuar(mesmaObraQue, imdb);
  pthread_mutex_unlock(&pubTrava);
  printf("[cat] %s tirado de Continuar assistindo: %d card(s)\n", imdb, k);
  fflush(stdout);
  return k;
}

static void zerarUm(int indice);
void cat_zerar_progresso(int indice) {
  int j;
  if (indice < 0 || indice >= n) return;
  // Todas as copias da obra (#208): "Assistir do comeco"/"Tirar" numa copia
  // deixava a do outro card retomando um registro que ja foi apagado.
  for (j = 0; j < n; j++) if (mesmaCopia(indice, j)) zerarUm(j);
  zerarUm(indice);
  mudou();
}
static void zerarUm(int indice) {
  // Os quatro campos que a home le para decidir se o card entra em "Continuar
  // assistindo" e o que escrever na legenda dele. Zerar so `progresso` deixaria
  // a linha "T1, E8 · 16 min" desenhada sobre um card sem barra.
  itens[indice].progresso   = 0;
  itens[indice].restanteMin = 0;
  itens[indice].restanteSeg = 0;
  itens[indice].temporada   = 0;
  itens[indice].episodio    = 0;
  mudou();
}

void cat_salvar_progresso(int indice, double posSeg, double durSeg) {
  cat_salvar_progresso_ep(indice,posSeg,durSeg,0,0,-1);
}

int cat_salvar_progresso_ep(int indice, double posSeg, double durSeg, int temporada, int episodio,
                             int tocou) {
  char videoId[64] = "";
  indice = normalizarIndice(indice);
  if (indice < 0 || !itens[indice].imdb[0]) return 0;
  // O arquivo e de progresso.c: chave igual a do web, pendente, com hora. O
  // Mantem a identidade da serie em content_id/progress_key e persiste o
  // video_id publicado do episodio como campo separado.
  // PERSONAL SERVER ITEMS never enter the Nuvio account progress: the
  // server's own check-ins (jellyfin.c) are their authority, and an opaque
  // server id would sync to every device of the account. The card still
  // shows the new position in this session.
  if (jfid_e(itens[indice].imdb)) {
    prog_gravar_local_video(itens[indice].imdb, temporada, episodio, posSeg, durSeg, tocou, NULL);   // nao grava; solta o adiado
    cat_aplicar_progresso(indice, posSeg, durSeg, temporada, episodio); return 1;
  }
  if (episodio > 0) cat_id_stream(indice, temporada, episodio, videoId, sizeof videoId);
  if (!prog_gravar_local_video(itens[indice].imdb, temporada, episodio,
                               posSeg, durSeg, tocou,
                               videoId[0] ? videoId : NULL)) return 0;
  cat_aplicar_progresso(indice, posSeg, durSeg, temporada, episodio);
  return 1;
}

unsigned cat_revisao(void) { return __atomic_load_n(&catRevisao, __ATOMIC_ACQUIRE); }
unsigned cat_revisao_itens(void) { return __atomic_load_n(&catMudancas, __ATOMIC_ACQUIRE); }
unsigned cat_revisao_conteudo(void) { return __atomic_load_n(&catConteudo, __ATOMIC_ACQUIRE); }

// Leitores: epTrava so pelo tempo de ler dois inteiros. `indiceItem` alem de
// nFaixas e "sem episodios", e nao leitura fora do vetor: cat_acrescentar*
// publicavam `n` maior ANTES de garantirFaixas crescer as faixas.
int cat_n_episodios(int indiceItem) {
  int m = cat_n(), q = 0;
  // epQtd so nasce em garantirFaixas, que em cat_carregar vem DEPOIS de
  // aplicar o progresso do disco — e aplicar progresso de serie pergunta
  // pelos episodios. Sem esta guarda o arranque caia com progresso gravado.
  if (m < 1) return 0;
  indiceItem = ((indiceItem % m) + m) % m;
  pthread_mutex_lock(&epTrava);
  if (epQtd && indiceItem < nFaixas) q = epQtd[indiceItem];
  pthread_mutex_unlock(&epTrava);
  return q;
}

const CatEp *cat_episodio(int indiceItem, int i) {
  int m = cat_n();
  const CatEp *e = NULL;
  if (m < 1 || i < 0) return NULL;
  indiceItem = ((indiceItem % m) + m) % m;
  pthread_mutex_lock(&epTrava);
  if (epQtd && epIni && indiceItem < nFaixas && i < epQtd[indiceItem] &&
      epIni[indiceItem] + i < CAT_EP_MAX)
    e = &epFaixa[epIni[indiceItem]][i];
  pthread_mutex_unlock(&epTrava);
  return e;
}

const CatEp *cat_episodios(int indiceItem, int *qtd) {
  int m = cat_n();
  const CatEp *e = NULL;
  *qtd = 0;
  if (m < 1) return NULL;
  indiceItem = ((indiceItem % m) + m) % m;
  pthread_mutex_lock(&epTrava);
  if (epQtd && epIni && indiceItem < nFaixas && epQtd[indiceItem] > 0 &&
      epIni[indiceItem] < CAT_EP_MAX) {
    e = epFaixa[epIni[indiceItem]];
    if (e) *qtd = epQtd[indiceItem];
  }
  pthread_mutex_unlock(&epTrava);
  return e;
}

static int temporadasSnapshot(int item, int *temps, int cap, int *neps,
                              unsigned *versao, CatEpToken *token) {
  int n = 0;
  if (item < 0 || !temps || cap < 1 || !neps || (!versao && !token)) return -1;
  pthread_mutex_lock(&epTrava);
  if (!epIni || !epQtd || item >= nFaixas || epQtd[item] <= 0 ||
      epIni[item] > CAT_EP_MAX - epQtd[item]) n = -1;
  else {
    *neps = epQtd[item];
    if (versao) *versao = cat_versao_episodios();
    if (token) *token = ((CatEpToken)cat_geracao_episodios() << 32) | (unsigned)(epIni[item] + 1);
    for (int i = 0; i < *neps; i++) {
      int t = epFaixa[epIni[item]][i].temporada, j;
      for (j = 0; j < n && temps[j] != t; j++) {}
      if (j == n) { if (n == cap) { n = -1; break; } temps[n++] = t; }
    }
  }
  pthread_mutex_unlock(&epTrava);
  return n;
}
int cat_temporadas_snapshot(int item, int *temps, int cap, int *neps, unsigned *versao) {
  return temporadasSnapshot(item, temps, cap, neps, versao, NULL);
}
int cat_temporadas_snapshot_token(int item, int *temps, int cap, int *neps, CatEpToken *token) {
  return temporadasSnapshot(item, temps, cap, neps, NULL, token);
}
int cat_episodios_copiar_versao(int item, CatEp *out, int n, unsigned versao) {
  int ok = 0;
  if (item < 0 || !out || n < 1) return 0;
  pthread_mutex_lock(&epTrava);
  if (epIni && epQtd && item < nFaixas && epQtd[item] == n &&
      epIni[item] <= CAT_EP_MAX - n && cat_versao_episodios() == versao) {
    memcpy(out, epFaixa[epIni[item]], (size_t)n * sizeof *out); ok = 1;
  }
  pthread_mutex_unlock(&epTrava);
  return ok;
}

/* epTrava protects the append-only offset and ring generation. */
static CatEpToken epToken(int item) {
  if (!epIni || !epQtd || item < 0 || item >= nFaixas || epQtd[item] < 1 ||
      epIni[item] < 0 || epIni[item] > CAT_EP_MAX - epQtd[item]) return 0;
  return ((CatEpToken)cat_geracao_episodios() << 32) | (unsigned)(epIni[item] + 1);
}
CatEpToken cat_episodios_token(int item, unsigned versao) {
  CatEpToken token = 0;
  pthread_mutex_lock(&epTrava);
  if (cat_versao_episodios() == versao) token = epToken(item);
  pthread_mutex_unlock(&epTrava);
  return token;
}
// O nome que o TMDB devolve quando NAO tem traducao e "Episodio 3" (ou o
// equivalente no idioma pedido): pior que o titulo original. Generico = o
// numero do episodio como palavra inteira e, tirado ele, sobra no maximo UMA
// palavra ("Episode 3", "Серія 3", "Episodul 3", "#3 Episodio"). Titulo de
// verdade com mais de uma palavra sobrando ("Season Finale 3") nao cai aqui.
int cat_nome_episodio_generico(const char *nome, int episodio) {
  char num[16];
  const char *p = nome;
  size_t nn;
  int palavras = 0, achou = 0, emPalavra = 0;
  if (!nome || !nome[0]) return 1;
  snprintf(num, sizeof num, "%d", episodio);
  nn = strlen(num);
  for (; *p; p++) {
    unsigned char c = (unsigned char)*p;
    if (c >= '0' && c <= '9') {
      const char *q = p;
      while (*q >= '0' && *q <= '9') q++;
      if ((size_t)(q - p) == nn && !strncmp(p, num, nn)) achou = 1;
      else if (!emPalavra) { palavras++; emPalavra = 1; }
      p = q - 1;
      continue;
    }
    if (c == ' ' || c == '#' || c == '.' || c == ':' || c == '-' || c == ',') {
      emPalavra = 0;
      continue;
    }
    if (!emPalavra) { palavras++; emPalavra = 1; }
  }
  return achou && palavras <= 1;
}

// Presentation only: cloud metadata can use a release filename as the episode
// name. Neither the video ID nor the provider's season/episode pair is changed.
int cat_nome_episodio_arquivo(const char *nome) {
  static const char *ext[] = {".mkv", ".mp4", ".m4v", ".avi", ".webm", ".mov", ".wmv", ".ts", ".m2ts"};
  char baixo[1024];
  size_t n = strlen(nome);
  while(n && (unsigned char)nome[n-1] <= ' ') n--;
  for(unsigned i=0;i<sizeof ext/sizeof *ext;i++) {
    size_t k=strlen(ext[i]);
    if(n>k && !strncasecmp(nome+n-k,ext[i],k))return 1;
  }
  // Also catch truncated/extensionless release names. Require both an episode
  // token and technical tags separated like a filename, not just "1080p".
  if(n>=sizeof baixo)n=sizeof baixo-1;
  for(size_t i=0;i<n;i++)baixo[i]=nome[i]>='A'&&nome[i]<='Z'?nome[i]+('a'-'A'):nome[i];
  baixo[n]=0;
  if(!strchr(baixo,'.') && !strchr(baixo,'_'))return 0;
  for(const char *p=baixo;*p;p++)if(*p=='s' && p[1]>='0' && p[1]<='9') {
    const char *q=p+1;
    while(*q>='0' && *q<='9')q++;
    if(*q=='e' && q[1]>='0' && q[1]<='9' &&
       (strstr(baixo,"1080p") || strstr(baixo,"2160p") || strstr(baixo,"720p") ||
        strstr(baixo,"h265") || strstr(baixo,"h264") || strstr(baixo,"x265") || strstr(baixo,"x264")))return 1;
  }
  return 0;
}
// Placeholder check across languages: exact current-language label, or any
// "word + episode number" label (catches labels stored before a language
// switch). Real titles never become "missing" unless they are that generic.
int cat_nome_episodio_reserva(const char *nome, int episodio) {
  char reserva[64];
  if (!nome || !nome[0]) return 0;
  snprintf(reserva, sizeof reserva, i18n("Episódio %d"), episodio);
  return cat_nome_episodio_arquivo(nome) || !strcmp(nome, reserva) ||
         cat_nome_episodio_generico(nome, episodio);
}
int cat_episodios_chaves_token(int item, CatEpChave *out, int n, CatEpToken token) {
  int ok = 0;
  if (!out || n < 1 || !token) return 0;
  pthread_mutex_lock(&epTrava);
  if (epToken(item) == token && epQtd[item] == n) {
    for (int i = 0; i < n; i++) {
      out[i].temporada = epFaixa[epIni[item]][i].temporada;
      out[i].episodio = epFaixa[epIni[item]][i].episodio;
      // A release filename or a localized placeholder is NOT a resolved name:
      // the TMDB pass must still be allowed to replace it.
      out[i].temNome = epFaixa[epIni[item]][i].nome[0] != 0 &&
                       !cat_nome_episodio_reserva(epFaixa[epIni[item]][i].nome,
                                                  epFaixa[epIni[item]][i].episodio);
      out[i].temSinopse = epFaixa[epIni[item]][i].sinopse[0] != 0;
    }
    ok = 1;
  }
  pthread_mutex_unlock(&epTrava);
  return ok;
}
int cat_episodios_copiar_token(int item, CatEp *out, int n, CatEpToken token) {
  int ok = 0;
  if (!out || n < 1 || !token) return 0;
  pthread_mutex_lock(&epTrava);
  if (epToken(item) == token && epQtd[item] == n) {
    memcpy(out, epFaixa[epIni[item]], (size_t)n * sizeof *out); ok = 1;
  }
  pthread_mutex_unlock(&epTrava);
  return ok;
}

// O chamador já segura pubTrava. A consulta só adquire epTrava.
static int episodioFixadoLocked(int indice, int *temporada, int *episodio,
                                char *vidOut, size_t vidCap);

static int cat_id_stream_locked(int indiceItem, int t, int e, char *dst, unsigned tam) {
  const CatItem *c = cat_item(indiceItem);
  char base[96];
  int i, n;
  if (!dst || !tam) return 0;
  dst[0] = 0;
  if (!c || !c->imdb[0]) return 0;
  idbase_copiar(c->imdb, base, sizeof base);
  if (t < 0 || e <= 0) { snprintf(dst, tam, "%s", c->imdb); return 1; }
  {
    int ft = 0, fe = 0;
    char fvid[64];
    if (episodioFixadoLocked(indiceItem, &ft, &fe, fvid, sizeof fvid) &&
        ft == t && fe == e && fvid[0]) {
      snprintf(dst, tam, "%s", fvid);
      return 1;
    }
    // CW copies may have no episodes; reuse the loaded copy's published IDs.
    indiceItem = cat_indice_titulo(c->imdb, indiceItem);
    n = cat_n_episodios(indiceItem);
    for (i = 0; i < n; i++) {
      const CatEp *ep = cat_episodio(indiceItem, i);
      if (ep && ep->temporada == t && ep->episodio == e && ep->vid[0]) {
        snprintf(dst, tam, "%s", ep->vid);
        return 1;
      }
    }
    // Sem id publicado nao se inventa o endereco de um especial do addon.
    if (t == 0 && !idbase_e_imdb(c->imdb)) return 0;
    // Sem o video: a convencao "<id>:<episodio>" e a dos addons de anime.
    // Para id proprio que NAO e de anime nao ha contrato conhecido — entao se
    // procura um SINAL VERIFICAVEL na propria serie: os videos irmaos que o
    // /meta publicou com id. Se algum irmao tem id "<base>:<num>:<num>", o
    // addon fala temporada+episodio e o fallback monta nesse formato; se so
    // ha irmao "<base>:<num>", fala episodio absoluto. Sem irmao publicado
    // (contrato desconhecido, id opaco) o comportamento e o de sempre.
    if (!idbase_e_imdb(c->imdb)) {
      int formato = arm_id_anime(base) ? 0 : -1;  // 0=":e", 1=":t:e", -1=sem sinal
      if (formato < 0) {
        // O sinal so vale INEQUIVOCO: todos os irmaos com id legivel concordam
        // no formato, e no formato temporada+episodio os numeros do id sao os
        // das coordenadas publicadas do proprio irmao — "base:99:88" no
        // episodio t1e4 nao comprova formato nenhum. Um conflito, uma
        // abreviacao da base ou um formato ambiguo devolvem o comportamento
        // de sempre, em qualquer ordem de varredura.
        int idx2 = cat_indice_titulo(c->imdb, indiceItem);
        int nn = idx2 >= 0 ? cat_n_episodios(idx2) : 0, j;
        int vistote = 0, vistoabs = 0, conflito = 0;
        size_t lb = strlen(base);
        for (j = 0; j < nn && !conflito; j++) {
          const CatEp *irmao = cat_episodio(idx2, j);
          const char *r;
          int d1 = 0, d2 = 0, n1 = 0, n2 = 0;
          if (!irmao) continue;
          // O par veio publicado com ids contraditorios: o addon nao e fonte
          // inequivoca de formato — conflito, comportamento de sempre. A
          // contradicao vale ANTES do filtro de prefixo e mesmo quando a
          // copia mantida ficou vazia: se ela escondesse o conflito, o
          // resultado dependeria da ordem das publicacoes.
          if (irmao->vidFormatoConflito) { conflito = 1; break; }
          if (!irmao->vid[0]) continue;
          if (strncmp(irmao->vid, base, lb) || irmao->vid[lb] != ':') continue;
          // Vid original maior que o buffer (medido com o valor ainda
          // inteiro) vira apelido — ou, sem tabela, corte. Nos dois casos a
          // forma visivel nao e a publicada: nao e evidencia nem conflito.
          // Id completo de 63 bytes tem vidClipado limpo e vale normalmente.
          if (irmao->vidClipado) continue;
          r = irmao->vid + lb + 1;
          { const char *q = r;
            while (*r >= '0' && *r <= '9') { if (d1 < 9) n1 = n1 * 10 + (*r - '0'); r++; d1++; }
            (void)q; }
          if (!d1) continue;                            // opaco: nao e sinal
          if (!*r) {
            // Absoluto com grafia canonica: zero a esquerda ou estouro nao
            // comprovam formato textual — ambiguo, nao e sinal nem conflito.
            const char *q = irmao->vid + lb + 1;
            if (d1 > 9 || (d1 > 1 && *q == '0')) continue;
            vistoabs = 1;
            if (vistote) conflito = 1;                  // misturou os dois formatos
          } else if (*r == ':') {
            const char *r2 = r + 1, *q2 = r2;
            while (*r2 >= '0' && *r2 <= '9') { if (d2 < 9) n2 = n2 * 10 + (*r2 - '0'); r2++; d2++; }
            if (d2 && !*r2) {
              // A guarda de grafia so vale para cauda LIMPA: "<num>:<lixo>"
              // ("1:004-extra") e ambiguo e nao derruba sinal valido de
              // outro irmao. Com cauda limpa, zero a esquerda ou estouro
              // nao comprovam formato — tambem ambiguo.
              const char *q1 = irmao->vid + lb + 1;
              if (d1 > 9 || d2 > 9 || (d1 > 1 && *q1 == '0') || (d2 > 1 && *q2 == '0'))
                continue;
              // so comprova o formato se os numeros sao os das coordenadas
              // publicadas do proprio episodio; senao e ambiguo
              if (n1 == irmao->temporada && n2 == irmao->episodio) {
                vistote = 1;
                if (vistoabs) conflito = 1;
              } else conflito = 1;
            }
            // "<base>:<num>:<lixo>" e ambiguo: nao e sinal, nao e conflito
          }
        }
        if (!conflito && vistote) formato = 1;
        else if (!conflito && vistoabs) formato = 0;
        else formato = 0;   // sem sinal ou conflito: comportamento anterior
      }
      // Id cortado e pior que nenhum: sem caber inteiro nao se devolve nada —
      // um sufixo truncado ("...:1:10" virando "...:1:1") escolhe OUTRO episodio.
      { int precisa = formato == 1 ? snprintf(NULL, 0, "%s:%d:%d", base, t, e)
                                   : snprintf(NULL, 0, "%s:%d", base, e);
        if ((unsigned)precisa >= tam) return 0; }
      if (formato == 1) snprintf(dst, tam, "%s:%d:%d", base, t, e);
      else snprintf(dst, tam, "%s:%d", base, e);
      return 1;
    }
  }
  snprintf(dst, tam, "%s:%d:%d", base, t, e);
  return 1;
}

int cat_id_stream(int indiceItem, int t, int e, char *dst, unsigned tam) {
  int ok;
  catTravar();
  ok = cat_id_stream_locked(indiceItem, t, e, dst, tam);
  pthread_mutex_unlock(&pubTrava);
  return ok;
}

int cat_id_stream_por_id(const char *id, int t, int e, char *dst, unsigned tam) {
  int indice, ok;
  catTravar();
  indice = id && *id ? cat_indice_titulo(id, -1) : -1;
  ok = indice >= 0 ? cat_id_stream_locked(indice, t, e, dst, tam) : 0;
  pthread_mutex_unlock(&pubTrava);
  return ok;
}

static int episodioFaixaValidaEx(int indice, const char *id, int exigirFinal) {
  size_t a, b;
  if (!id || indice < 0 || indice >= n || !itens || !epIni || !epQtd ||
      indice >= nFaixas || (exigirFinal && itens[indice].epsParciais) ||
      strcmp(itens[indice].tipo, "series") || epIni[indice] < 0 ||
      epQtd[indice] <= 0 || epIni[indice] > CAT_EP_MAX - epQtd[indice]) return 0;
  a = idbase_len(itens[indice].imdb);
  b = idbase_len(id);
  return a == b && !strncmp(itens[indice].imdb, id, a);
}

static int episodioFaixaValida(int indice, const char *id) {
  return episodioFaixaValidaEx(indice, id, 1);
}

// O tipo guardado por quem pede contra o do slot: o mesmo texto, ou os dois
// certos e da mesma base ("show" = "series"). Filme de mesmo id nao e a serie.
static int mesmoTipo(const char *slot, const char *pedido) {
  if (!slot || !pedido || !pedido[0]) return 0;
  if (!strcmp(slot, pedido)) return 1;
  return tipo_certo(slot) && tipo_certo(pedido) && !strcmp(tipo_base(slot), tipo_base(pedido));
}

// UM INSTANTANEO COERENTE do titulo e da faixa de episodios dele: sob a trava
// de publicacao e a dos episodios (pubTrava -> epTrava), a copia do item e,
// se a faixa e DESTE id (episodioFaixaValidaEx, sem exigir a faixa final), os
// T/E dela. Sem I/O dentro. `id` + `tipo` = quem pede (o titulo que o menu
// abriu); outro ocupante no slot — outro id, ou o MESMO id com outro tipo (o
// filme homonimo republicado no slot da serie) — = 0. Devolve 1 com o item;
// *nEps = quantos T/E (0 = sem faixa).
int cat_titulo_episodios_copiar(int indice, const char *id, const char *tipo, CatItem *item,
                                short (*te)[2], int cap, int *nEps) {
  int ok = 0, k = 0;
  if (nEps) *nEps = 0;
  if (!id || !id[0] || !tipo || !tipo[0] || !item) return 0;
  catTravar();
  if (itens && indice >= 0 && indice < n && idbase_len(itens[indice].imdb) == idbase_len(id) &&
      !strncmp(itens[indice].imdb, id, idbase_len(id)) && mesmoTipo(itens[indice].tipo, tipo)) {
    *item = itens[indice];
    ok = 1;
    pthread_mutex_lock(&epTrava);
    if (te && cap > 0 && episodioFaixaValidaEx(indice, id, 0)) {
      const CatEp *v = epFaixa[epIni[indice]];
      int q = epQtd[indice];
      for (int i = 0; i < q && k < cap; i++) { te[k][0] = (short)v[i].temporada; te[k][1] = (short)v[i].episodio; k++; }
    }
    pthread_mutex_unlock(&epTrava);
  }
  pthread_mutex_unlock(&pubTrava);
  if (nEps) *nEps = k;
  return ok;
}

int cat_episodios_finais(int indice, const char *id) {
  int ok;
  catTravar();
  pthread_mutex_lock(&epTrava);
  ok = episodioFaixaValida(indice, id);
  pthread_mutex_unlock(&epTrava);
  pthread_mutex_unlock(&pubTrava);
  return ok;
}

int cat_episodio_tvdb(int indice, const char *id, int t, int e) {
  int tvdb = 0;
  catTravar();
  pthread_mutex_lock(&epTrava);
  if (episodioFaixaValida(indice, id)) {
    const CatEp *v = epFaixa[epIni[indice]];
    int q = epQtd[indice];
    for (int i = 0; i < q; i++) if (v[i].temporada == t && v[i].episodio == e) {
      if (v[i].tvdbEp <= 0 || (tvdb && tvdb != v[i].tvdbEp)) { tvdb = 0; break; }
      tvdb = v[i].tvdbEp;
    }
    if (tvdb) {
      int mt = 0, me = 0, achou = 0;
      for (int i = 0; i < q; i++) if (v[i].tvdbEp == tvdb) {
        if (!achou) { mt = v[i].temporada; me = v[i].episodio; achou = 1; }
        else if (mt != v[i].temporada || me != v[i].episodio) { tvdb = 0; break; }
      }
    }
  }
  pthread_mutex_unlock(&epTrava);
  pthread_mutex_unlock(&pubTrava);
  return tvdb;
}

// Playback can open while the fast provisional list is still visible. A
// proven TVDB id from that snapshot remains the same episode after an addon
// replaces its season/episode numbering, so capture it before replacement.
int cat_episodio_tvdb_qualquer(int indice, const char *id, int t, int e) {
  int tvdb = 0;
  catTravar();
  pthread_mutex_lock(&epTrava);
  if (episodioFaixaValidaEx(indice, id, 0)) {
    const CatEp *v = epFaixa[epIni[indice]];
    int q = epQtd[indice];
    for (int i = 0; i < q; i++) if (v[i].temporada == t && v[i].episodio == e) {
      if (v[i].tvdbEp <= 0 || (tvdb && tvdb != v[i].tvdbEp)) { tvdb = 0; break; }
      tvdb = v[i].tvdbEp;
    }
    if (tvdb) {
      int mt = 0, me = 0, achou = 0;
      for (int i = 0; i < q; i++) if (v[i].tvdbEp == tvdb) {
        if (!achou) { mt = v[i].temporada; me = v[i].episodio; achou = 1; }
        else if (mt != v[i].temporada || me != v[i].episodio) { tvdb = 0; break; }
      }
    }
  }
  pthread_mutex_unlock(&epTrava);
  pthread_mutex_unlock(&pubTrava);
  return tvdb;
}

int cat_episodio_existe(int indice, const char *id, int t, int e) {
  int ok = 0;
  catTravar();
  pthread_mutex_lock(&epTrava);
  if (episodioFaixaValidaEx(indice, id, 0)) {
    const CatEp *v = epFaixa[epIni[indice]];
    int q = epQtd[indice];
    for (int i = 0; i < q; i++)
      if (v[i].temporada == t && v[i].episodio == e) { ok = 1; break; }
  }
  pthread_mutex_unlock(&epTrava);
  pthread_mutex_unlock(&pubTrava);
  return ok;
}

int cat_episodio_na_cortada(int indice, const char *id, int t, int e) {
  int r = 0;
  catTravar();
  pthread_mutex_lock(&epTrava);
  if (episodioFaixaValidaEx(indice, id, 0) && itens[indice].epsParciais == CAT_EPS_CORTADA) {
    const CatEp *v = epFaixa[epIni[indice]];
    int q = epQtd[indice];
    r = 1;
    for (int i = 0; i < q; i++)
      if (v[i].temporada == t && v[i].episodio == e) { r = 2; break; }
  }
  pthread_mutex_unlock(&epTrava);
  pthread_mutex_unlock(&pubTrava);
  return r;
}

int cat_episodio_existe_final(int indice, const char *id, int t, int e) {
  int ok = 0;
  catTravar();
  pthread_mutex_lock(&epTrava);
  if (episodioFaixaValida(indice, id)) {
    const CatEp *v = epFaixa[epIni[indice]];
    int q = epQtd[indice];
    for (int i = 0; i < q; i++)
      if (v[i].temporada == t && v[i].episodio == e) { ok = 1; break; }
  }
  pthread_mutex_unlock(&epTrava);
  pthread_mutex_unlock(&pubTrava);
  return ok;
}

int cat_episodio_por_tvdb(int indice, const char *id, int tvdb, int *t, int *e) {
  int ok = 0, mt = 0, me = 0;
  catTravar();
  pthread_mutex_lock(&epTrava);
  if (tvdb > 0 && episodioFaixaValida(indice, id)) {
    const CatEp *v = epFaixa[epIni[indice]];
    int q = epQtd[indice];
    for (int i = 0; i < q; i++) if (v[i].tvdbEp == tvdb) {
      if (!ok) { mt = v[i].temporada; me = v[i].episodio; ok = mt >= 0 && me > 0; }
      else if (mt != v[i].temporada || me != v[i].episodio) { ok = 0; break; }
    }
  }
  pthread_mutex_unlock(&epTrava);
  pthread_mutex_unlock(&pubTrava);
  if (ok) { if (t) *t = mt; if (e) *e = me; }
  return ok;
}

int cat_copiar_por_id(const char *id, const char *tipo, CatItem *saida) {
  size_t tam;
  int i, melhor = -1;
  if (!id || !*id || !saida) return 0;
  tam = idbase_len(id);
  catTravar();
  for (i = 0; itens && i < n; i++) {
    if (idbase_len(itens[i].imdb) != tam || strncmp(itens[i].imdb, id, tam) ||
        (tipo && *tipo && !espelhoMesmoTipo(itens[i].tipo, tipo))) continue;
    if (melhor < 0 || (!itens[melhor].poster[0] && itens[i].poster[0])) melhor = i;
  }
  if (melhor >= 0) *saida = itens[melhor];
  pthread_mutex_unlock(&pubTrava);
  return melhor >= 0;
}

// A SERIE CONFIRMADA ("series"/"show") da obra `id`, com a IDENTIDADE CANONICA:
// o id do titulo, nunca o da copia do Continuar assistindo com o episodio
// grudado ("tt123:2:2"). A copia de id canonico vem antes (duplicadas: a com
// poster, senao a primeira); sem nenhuma, a copia com sufixo do mesmo titulo
// serve, com o id dela reduzido ao do titulo. 0 sem serie confirmada.
int cat_copiar_serie_canonica(const char *id, CatItem *saida) {
  char base[sizeof(((CatItem *)0)->imdb)];
  int i, canon = -1, sufixo = -1;
  if (!id || !*id || !saida) return 0;
  idbase_copiar(id, base, sizeof base);
  if (!base[0]) return 0;
  catTravar();
  for (i = 0; itens && i < n; i++) {
    const CatItem *c = &itens[i];
    int *m;
    if (!c->imdb[0] || !mesmoTitulo(c->imdb, base) || !tipo_certo(c->tipo) || strcmp(tipo_base(c->tipo), "series"))
      continue;
    m = !strcmp(c->imdb, base) ? &canon : &sufixo;
    if (*m < 0 || (!itens[*m].poster[0] && c->poster[0])) *m = i;
  }
  i = canon >= 0 ? canon : sufixo;
  if (i >= 0) {
    *saida = itens[i];
    snprintf(saida->imdb, sizeof saida->imdb, "%s", base);
  }
  pthread_mutex_unlock(&pubTrava);
  return i >= 0;
}

int cat_n_fileiras(void) { return nFils; }
const CatFileira *cat_fileira(int r) {
  return (r >= 0 && r < nFils) ? &fils[r] : NULL;
}

int cat_home_apenas_fixas(void) {
  int r, i, inicial = 1;
  catTravar();
  for (r = 0; r < nFils; r++)
    if (strcmp(fils[r].chave, "continue_watching") &&
        strcmp(fils[r].chave, "social_activity")) { inicial = 0; break; }
  /* Lists may have been merged before any catalogue row. Replacing those
   * items with an early CW/social batch would erase ready watchlist data.
   * Treat unassigned metadata and collection/list flags conservatively too. */
  for (i = 0; inicial && i < n; i++) {
    int dentro = 0;
    if (!itens || itens[i].naLista || itens[i].naColecao) { inicial = 0; break; }
    for (r = 0; r < nFils; r++)
      if (i >= fils[r].ini && i - fils[r].ini < fils[r].n) { dentro = 1; break; }
    if (!dentro) inicial = 0;
  }
  pthread_mutex_unlock(&pubTrava);
  return inicial;
}

int cat_copiar_fileira(const char *chave, CatItem *saida, int max,
                       CatFileira *meta) {
  int r, qtd;
  if (!chave || !*chave || !saida || max < 1) return 0;
  catTravar();
  for (r = 0; r < nFils; r++) {
    CatFileira *f = &fils[r];
    if (strcmp(f->chave, chave) || f->n < 1) continue;
    qtd = f->n < max ? f->n : max;
    if (f->ini < 0 || f->ini + qtd > n || !itens) break;
    memcpy(saida, itens + f->ini, sizeof(CatItem) * (size_t)qtd);
    if (meta) *meta = *f;
    pthread_mutex_unlock(&pubTrava);
    return qtd;
  }
  pthread_mutex_unlock(&pubTrava);
  return 0;
}

// Os imdb de UMA fileira, capturados sob pubTrava. cat_fileira()/cat_item()
// sao leituras soltas (o desenho as usa lock-free), mas quem so quer os ids
// NAO pode montar a leitura por partes: cat_trocar_continuar reescreve a
// fileira no meio e a coleta sai de uma janela que nunca existiu. Quem usa
// e o Farol (coleta do Continuar em farol.c — revisao FAROL45 r1).
int cat_fileira_imdb(const char *chave, char (*dst)[64], int max, int tam) {
  int r, qtd = 0, i;
  if (!chave || !*chave || !dst || max < 1 || tam < 2) return 0;
  catTravar();
  for (r = 0; r < nFils; r++) {
    CatFileira *f = &fils[r];
    if (strcmp(f->chave, chave) || f->n < 1) continue;
    if (f->ini < 0 || f->ini + f->n > n || !itens) break;
    for (i = 0; i < f->n && qtd < max; i++)
      if (itens[f->ini + i].imdb[0]) {
        snprintf(dst[qtd], (size_t)tam, "%s", itens[f->ini + i].imdb);
        qtd++;
      }
    break;
  }
  pthread_mutex_unlock(&pubTrava);
  return qtd;
}

// ACRESCENTA UM titulo ao fim do catalogo e devolve o indice dele.
//
// Existe para o titulo que veio de FORA: um credito na filmografia de um ator
// ou um item de "Mais como este" que o catalogo do dono nao tem. Sem isto o
// item ficava apagado e nao abria, o que deixava a filmografia decorativa.
//
// Usa a MESMA troca de bloco de cat_definir_tudo, pelo mesmo motivo (leitor no
// fio de desenho dentro do bloco antigo), com duas diferencas:
//   - acrescenta no FIM, entao as janelas (ini,n) das fileiras continuam
//     valendo e nao precisam ser derrubadas;
//   - `n` NAO e zerado: subir a contagem depois que o bloco novo ja esta
//     publicado e seguro, e zerar faria a home piscar a cada titulo aberto.
// Sob pubTrava; as APIs publicas nao chamam umas as outras com a trava presa.
int ajustes_fonte_biblioteca(void);
static void definir_na_lista_fonte(int i, int naLista, int fonte) {
  if (!itens || n <= 0 || i < 0 || i >= n) return;
  if (fonte < 0 || fonte > 2) return;
  unsigned bit = 1u << fonte;
  // Removal also deletes the local save; retain only unrelated remote sources.
  unsigned fontes = naLista ? itens[i].listaFontes | bit : itens[i].listaFontes & ~(bit | 1u);
  int marcada = fontes != 0;
  if (itens[i].naLista == marcada && itens[i].listaFontes == fontes) return;
  itens[i].fontes = ((fontes & 1u) ? CAT_FONTE_NUVIO : 0) |
                    ((fontes & 2u) ? CAT_FONTE_TRAKT : 0) |
                    ((fontes & 4u) ? CAT_FONTE_SIMKL : 0);
  itens[i].listaFontes = fontes;
  itens[i].naLista = marcada;
  mudou();
}

static void definir_na_lista(int i, int naLista) {
  definir_na_lista_fonte(i, naLista, ajustes_fonte_biblioteca());
}

static void marcarFonteLocked(int i, int fonte) {
  if (itens && n > 0 && i >= 0 && i < n &&
      (!itens[i].naLista || (itens[i].fontes & fonte) != fonte)) {
    itens[i].naLista = 1;
    itens[i].fontes |= fonte;
    itens[i].listaFontes |= ((fonte & CAT_FONTE_NUVIO) ? 1u : 0u) |
                           ((fonte & CAT_FONTE_TRAKT) ? 2u : 0u) |
                           ((fonte & CAT_FONTE_SIMKL) ? 4u : 0u);
    mudou();
  }
}

void cat_marcar_fonte(int i, int fonte) {
  CAT_TESTE_ANTES_TRAVA();
  catTravar();
  marcarFonteLocked(i, fonte);
  pthread_mutex_unlock(&pubTrava);
}

// Primeiro item que cat_indice_por_imdb acharia. O iterador do indice
// temporario so escolhe candidatos; `mesmoTitulo` continua sendo a regra.
static int tituloPrimeiroLocked(const CatTituloIndice *ix, const char *id) {
  CatTituloIter it;
  int j;
  if (!id || !id[0] || !itens || n < 1) return -1;
  tituloIterInicio(&it, itens, n, ix, id);
  while ((j = tituloIterProximo(&it)) >= 0)
    if (itens[j].imdb[0] && mesmoTitulo(itens[j].imdb, id)) return j;
  return -1;
}

// Mesma consulta de cat_indice_por_imdb para um lote de ids. Importacoes de
// servidores pessoais testam centenas/milhares de itens contra o catalogo; uma
// montagem do indice temporario evita reler CatItem por CatItem a cada id.
// Sem memoria, destrava e reproduz exatamente a sequencia antiga, item a item.
int cat_indices_por_imdb_lote(const char *const *ids, int qtd, int *saida) {
  CatTituloIndice ix;
  int k, achados = 0, temIx;
  if (!ids || !saida || qtd < 1) return 0;
  CAT_TESTE_ANTES_TRAVA();
  catTravar();
  temIx = tituloIndiceMontar(&ix, itens, n);
  if (!temIx) {
    pthread_mutex_unlock(&pubTrava);
    for (k = 0; k < qtd; k++) {
      saida[k] = cat_indice_por_imdb(ids[k]);
      if (saida[k] >= 0) achados++;
    }
    return achados;
  }
  for (k = 0; k < qtd; k++) {
    saida[k] = tituloPrimeiroLocked(&ix, ids[k]);
    if (saida[k] >= 0) achados++;
  }
  tituloIndiceLibertar(&ix);
  pthread_mutex_unlock(&pubTrava);
  return achados;
}

// Lote usado pela reconciliacao de Salvos/conta. Antes cada id fazia uma
// varredura inteira para achar a primeira copia e, no caso de Salvos, outra
// para marcar as copias da obra: 2000 salvos x 8000 itens no Android liam
// centenas de MB de CatItem por republicacao. O indice e montado uma vez sob
// a trava; sem memoria, o iterador cai na varredura linear com a mesma saida.
int cat_marcar_fonte_lote(const char *const *ids, int qtd, int fonte, int *primeiros) {
  CatTituloIndice ix;
  int k, achados = 0, temIx;
  if (!ids || qtd < 1) return 0;
  CAT_TESTE_ANTES_TRAVA();
  catTravar();
  temIx = tituloIndiceMontar(&ix, itens, n);
  if (!temIx) {
    // Sem o indice, nao segure a trava dos publicadores por um lote inteiro
    // potencialmente quadratico: reproduz o percurso antigo, item a item.
    pthread_mutex_unlock(&pubTrava);
    for (k = 0; k < qtd; k++) {
      int primeiro = cat_indice_por_imdb(ids[k]);
      if (primeiros) primeiros[k] = primeiro;
      if (primeiro < 0) continue;
      cat_marcar_fonte(primeiro, fonte);
      achados++;
    }
    return achados;
  }
  for (k = 0; k < qtd; k++) {
    int primeiro = tituloPrimeiroLocked(&ix, ids[k]);
    if (primeiros) primeiros[k] = primeiro;
    if (primeiro < 0) continue;
    marcarFonteLocked(primeiro, fonte);
    achados++;
  }
  tituloIndiceLibertar(&ix);
  pthread_mutex_unlock(&pubTrava);
  return achados;
}

// Por titulo, como cat_definir_na_lista_imdb: o servico confirmou o salvo e
// todas as copias passam a aparecer no filtro de Origem dele na hora.
int cat_marcar_fonte_imdb(const char *imdb, int fonte) {
  int i, k = 0;
  char id[64];
  if (!imdb || !imdb[0]) return 0;
  snprintf(id, sizeof id, "%s", imdb);
  CAT_TESTE_ANTES_TRAVA();
  catTravar();
  for (i = 0; itens && i < n; i++)
    if (mesmoTitulo(itens[i].imdb, id) &&
        (!itens[i].naLista || (itens[i].fontes & fonte) != fonte)) {
      itens[i].naLista = 1;
      itens[i].fontes |= fonte;
    itens[i].listaFontes |= ((fonte & CAT_FONTE_NUVIO) ? 1u : 0u) |
                           ((fonte & CAT_FONTE_TRAKT) ? 2u : 0u) |
                           ((fonte & CAT_FONTE_SIMKL) ? 4u : 0u);
      mudou();
      k++;
    }
  pthread_mutex_unlock(&pubTrava);
  return k;
}

void cat_remover_conta(const char *imdb) {
  if (!imdb || !imdb[0]) return;
  CAT_TESTE_ANTES_TRAVA();
  catTravar();
  for (int i = 0; itens && i < n; i++) {
    if (!mesmoTitulo(itens[i].imdb, imdb)) continue;
    if (!(itens[i].listaFontes & 1u) && !(itens[i].fontes & CAT_FONTE_NUVIO)) continue;
    itens[i].listaFontes &= ~1u;
    itens[i].fontes &= ~CAT_FONTE_NUVIO;
    itens[i].naLista = itens[i].listaFontes != 0;
    mudou();
  }
  pthread_mutex_unlock(&pubTrava);
}

void cat_definir_na_lista(int i, int naLista) {
  CAT_TESTE_ANTES_TRAVA();
  catTravar();
  if (itens && i >= 0 && i < n) {
    // Index callers also change title membership, across every Home row.
    const char *id = itens[i].imdb;
    for (int j = 0; j < n; j++)
      if (j == i || (id[0] && mesmoTitulo(itens[j].imdb, id)))
        definir_na_lista(j, naLista);
  }
  pthread_mutex_unlock(&pubTrava);
}

// Mesma sequencia de cat_indice_por_imdb + cat_definir_na_lista para cada id,
// com uma so trava e uma so montagem do indice temporario. `primeiros[k]`
// recebe a primeira copia encontrada (ou -1), porque Salvos reconcilia pelo
// ultimo indice tocado. A segunda iteracao usa o id EXATO dessa primeira
// copia, preservando inclusive os casos patologicos de ids com episodio em
// que idbase_mesmo nao e transitivo.
int cat_definir_na_lista_lote(const char *const *ids, int qtd, int naLista, int *primeiros) {
  CatTituloIndice ix;
  int k, achados = 0, temIx;
  if (!ids || qtd < 1) return 0;
  CAT_TESTE_ANTES_TRAVA();
  catTravar();
  temIx = tituloIndiceMontar(&ix, itens, n);
  if (!temIx) {
    // Idem: sem indice, o fallback e a sequencia antiga item a item, nao um
    // lote quadratico inteiro dentro da trava dos publicadores.
    pthread_mutex_unlock(&pubTrava);
    for (k = 0; k < qtd; k++) {
      int primeiro = cat_indice_por_imdb(ids[k]);
      if (primeiros) primeiros[k] = primeiro;
      if (primeiro < 0) continue;
      cat_definir_na_lista(primeiro, naLista);
      achados++;
    }
    return achados;
  }
  for (k = 0; k < qtd; k++) {
    int primeiro = tituloPrimeiroLocked(&ix, ids[k]);
    CatTituloIter it;
    int j;
    if (primeiros) primeiros[k] = primeiro;
    if (primeiro < 0) continue;
    achados++;
    tituloIterInicio(&it, itens, n, &ix, itens[primeiro].imdb);
    while ((j = tituloIterProximo(&it)) >= 0)
      if (j == primeiro || (itens[primeiro].imdb[0] && mesmoTitulo(itens[j].imdb, itens[primeiro].imdb)))
        definir_na_lista(j, naLista);
  }
  tituloIndiceLibertar(&ix);
  pthread_mutex_unlock(&pubTrava);
  return achados;
}

// Um mesmo titulo vive em varias fileiras. A contagem, o ponteiro e cada
// marca pertencem ao mesmo bloco publicado durante toda a varredura.
int cat_definir_na_lista_na_fonte_imdb(const char *imdb, int naLista, int fonte) {
  int i, k = 0;
  char id[64];
  if (!imdb || !imdb[0] || fonte < 0 || fonte > 2) return 0;
  snprintf(id, sizeof id, "%s", imdb);
  CAT_TESTE_ANTES_TRAVA();
  catTravar();
  for (i = 0; itens && i < n; i++)
    if (mesmoTitulo(itens[i].imdb, id)) { definir_na_lista_fonte(i, naLista, fonte); k++; }
  pthread_mutex_unlock(&pubTrava);
  return k;
}

int cat_definir_na_lista_imdb(const char *imdb, int naLista) {
  return cat_definir_na_lista_na_fonte_imdb(imdb, naLista, ajustes_fonte_biblioteca());
}
int cat_imdb_na_lista(const char *imdb) {
  int i, achou = 0;
  char id[64];
  if (!imdb || !imdb[0]) return 0;
  snprintf(id, sizeof id, "%s", imdb);
  CAT_TESTE_ANTES_TRAVA();
  catTravar();
  for (i = 0; itens && i < n; i++)
    if (itens[i].naLista && mesmoTitulo(itens[i].imdb, id)) { achou = 1; break; }
  pthread_mutex_unlock(&pubTrava);
  return achou;
}

int cat_imdb_na_lista_fonte(const char *imdb) {
  return cat_imdb_na_lista_na_fonte(imdb, ajustes_fonte_biblioteca());
}

int cat_imdb_na_lista_na_fonte(const char *imdb, int fonte) {
  int i, achou = 0;
  char id[64];
  if (!imdb || !imdb[0]) return 0;
  snprintf(id, sizeof id, "%s", imdb);
  CAT_TESTE_ANTES_TRAVA();
  catTravar();
  for (i = 0; itens && i < n; i++)
    if (itens[i].naLista && mesmoTitulo(itens[i].imdb, id) &&
        (itens[i].listaFontes & (1u << fonte))) { achou = 1; break; }
  pthread_mutex_unlock(&pubTrava);
  return achou;
}

// Resolve only the selected person; preserve concurrent metadata updates.
int cat_elenco_tmdb(int i, const char *imdb, const char *tipo,
                    const char *nome, long tmdb) {
  int ok = 0;
  catTravar();
  if (tmdb > 0 && itens && i >= 0 && i < n &&
      !strcmp(itens[i].imdb, imdb) && !strcmp(itens[i].tipo, tipo)) {
    for (int k = 0; k < itens[i].nElenco; k++) {
      if (strcmp(itens[i].elenco[k].nome, nome)) continue;
      if (!itens[i].elenco[k].tmdb) { itens[i].elenco[k].tmdb = tmdb; mudou(); }
      ok = itens[i].elenco[k].tmdb == tmdb;
      break;
    }
  }
  pthread_mutex_unlock(&pubTrava);
  return ok;
}

// Propagacao atomica da retomada vista num servidor pessoal. O indice veio de
// uma consulta anterior; revalidar id e teto sob a mesma trava impede que uma
// reconstrucao do catalogo no meio despeje o progresso no titulo errado.
int cat_propagar_retomada(int i, const char *imdb, long long retomadoMs, int progresso) {
  int ok = 0;
  if (!imdb || !imdb[0]) return 0;
  CAT_TESTE_ANTES_TRAVA();
  catTravar();
  if (itens && i >= 0 && i < n && mesmoTitulo(itens[i].imdb, imdb) &&
      retomadoMs > itens[i].retomadoMs) {
    itens[i].retomadoMs = retomadoMs;
    itens[i].progresso = progresso;
    mudou();
    ok = 1;
  }
  pthread_mutex_unlock(&pubTrava);
  return ok;
}

// O indice so e valido se ainda aponta ao titulo da resposta. Copiar a
// resposta antes da trava tambem aceita um item pertencente ao bloco atual.
void cat_atualizar_item(int i, const CatItem *item) {
  CatItem copia;
  if (!item) return;
  copia = *item;
  CAT_TESTE_ANTES_TRAVA();
  catTravar();
  if (itens && i >= 0 && i < n &&
      !strcmp(itens[i].imdb, copia.imdb) &&
      (!tipo_certo(itens[i].tipo) || !strcmp(tipo_base(itens[i].tipo), tipo_base(copia.tipo)))) {
    if (itens[i].posCreditos) copia.posCreditos = 1;   // marca de outro fio sobrevive
    itens[i] = copia;   // an uncertain stored type may be resolved to movie/series
    mudou();
  }
  pthread_mutex_unlock(&pubTrava);
}

void cat_atualizar_item_sem_abas(int i, const CatItem *item) {
  CatItem copia;
  if (!item) return;
  copia = *item;
  CAT_TESTE_ANTES_TRAVA();
  catTravar();
  if (itens && i >= 0 && i < n &&
      !strcmp(itens[i].imdb, copia.imdb) &&
      (!tipo_certo(itens[i].tipo) || !strcmp(tipo_base(itens[i].tipo), tipo_base(copia.tipo)))) {
    copia.epsParciais = itens[i].epsParciais;
    copia.nTemporadas = itens[i].nTemporadas;
    memcpy(copia.temporadas, itens[i].temporadas, sizeof copia.temporadas);
    // A marca da cena chega por cat_marcar_pos_creditos noutro fio; uma copia
    // tirada antes dela nao pode apaga-la.
    if (itens[i].posCreditos) copia.posCreditos = 1;
    itens[i] = copia;
    mudou();
  }
  pthread_mutex_unlock(&pubTrava);
}

// Copia do item `i` sob pubTrava: o bloco nao pode ser trocado nem liberado
// no meio. Para fios fora do desenho, que nao tem a garantia de cat_item()
// (o ponteiro so vale ate o fim do quadro).
int cat_copiar_item(int i, CatItem *saida) {
  int ok = 0;
  if (!saida) return 0;
  catTravar();
  if (itens && i >= 0 && i < n && !vagaExtra(&itens[i])) { *saida = itens[i]; ok = 1; }
  pthread_mutex_unlock(&pubTrava);
  return ok;
}

// Escrita PARCIAL: so a sinopse (e o titulo, se o item nao tem). Revalida a
// identidade e o "ainda sem sinopse" sob a trava; qualquer outro campo que
// outro fio tenha mudado desde a leitura fica como esta (revisao 2.0.3).
int cat_completar_sinopse(int i, const char *imdb, const char *sinopse,
                          const char *titulo) {
  char id[sizeof itens->imdb];
  int ok = 0;
  if (!imdb || !imdb[0] || !sinopse || !sinopse[0]) return 0;
  snprintf(id, sizeof id, "%s", imdb);
  CAT_TESTE_ANTES_TRAVA();
  catTravar();
  if (itens && i >= 0 && i < n && !strcmp(itens[i].imdb, id) && !itens[i].sinopse[0]) {
    snprintf(itens[i].sinopse, sizeof itens[i].sinopse, "%s", sinopse);
    if (!itens[i].titulo[0] && titulo && titulo[0])
      snprintf(itens[i].titulo, sizeof itens[i].titulo, "%s", titulo);
    mudou();
    ok = 1;
  }
  pthread_mutex_unlock(&pubTrava);
  return ok;
}

// Ficha curta do Explorar: direcao, generos (quando o item so tem o rotulo do
// tipo) e a meta com a duracao. So lacunas, identidade sob a mesma trava.
int cat_completar_ficha(int i, const CatItem *c) {
  if (!c || !c->imdb[0]) return 0;
  int ok = 0;
  catTravar();
  if (itens && i >= 0 && i < n && !strcmp(itens[i].imdb, c->imdb) &&
      !strcmp(itens[i].tipo, c->tipo)) {
    if (!itens[i].direcao[0] && c->direcao[0]) {
      snprintf(itens[i].direcao, sizeof itens[i].direcao, "%s", c->direcao); ok = 1;
    }
    if (!strstr(itens[i].genero, " \xc2\xb7 ") && c->genero[0] && strcmp(itens[i].genero, c->genero)) {
      snprintf(itens[i].genero, sizeof itens[i].genero, "%s", c->genero); ok = 1;
    }
    if (!strstr(itens[i].meta, "min") && strstr(c->meta, "min")) {
      snprintf(itens[i].meta, sizeof itens[i].meta, "%s", c->meta); ok = 1;
    }
    if (ok) mudou();
  }
  pthread_mutex_unlock(&pubTrava);
  return ok;
}

// Campos basicos da pre-busca: so lacunas, com identidade sob a mesma trava.
int cat_completar_basico(int i, const CatItem *c) {
  if (!c || !c->imdb[0]) return 0;
  int ok = 0;
  catTravar();
  if (itens && i >= 0 && i < n && !strcmp(itens[i].imdb, c->imdb) &&
      !strcmp(itens[i].tipo, c->tipo)) {
    if (!itens[i].logo[0] && c->logo[0]) {
      snprintf(itens[i].logo, sizeof itens[i].logo, "%s", c->logo); ok = 1;
    }
    if (!itens[i].meta[0] && c->meta[0]) {
      snprintf(itens[i].meta, sizeof itens[i].meta, "%s", c->meta); ok = 1;
    }
    if (!itens[i].nota && c->nota > 0) { itens[i].nota = c->nota; ok = 1; }
    if (!itens[i].nElenco && c->nElenco > 0 && c->nElenco <= CAT_ELENCO_MAX) {
      itens[i].nElenco = c->nElenco;
      memcpy(itens[i].elenco, c->elenco, sizeof itens[i].elenco); ok = 1;
    }
    if (ok) mudou();
  }
  pthread_mutex_unlock(&pubTrava);
  return ok;
}

// Escrita PARCIAL do texto localizado (fioLocalizar): titulo, sinopse, logo e
// fundo (backdrop e backdropCatalogo), cada um so se veio e e diferente — campo
// vazio nao apaga, como aplicarLocItem. Revalida a identidade sob a trava;
// nenhum outro campo do item e tocado (revisao 2.0.3, como cat_completar_sinopse).
static int localizarTravado(int i, const char *id, const char *tipo, const char *titulo,
                            const char *sinopse, const char *logo, const char *fundo) {
  int ok = 0;
  if (itens && i >= 0 && i < n && !strcmp(itens[i].imdb, id)) {
    CatItem *c = &itens[i];
    // Um filme e uma serie podem compartilhar o mesmo numero TMDB.
    if (tipo && tipo[0] && strcmp(c->tipo, tipo)) return 0;
    if (titulo && titulo[0] && strcmp(titulo, c->titulo)) {
      snprintf(c->titulo, sizeof c->titulo, "%s", titulo); ok = 1; }
    if (sinopse && sinopse[0] && strcmp(sinopse, c->sinopse)) {
      snprintf(c->sinopse, sizeof c->sinopse, "%s", sinopse); ok = 1; }
    if (logo && logo[0] && strcmp(logo, c->logo)) {
      snprintf(c->logo, sizeof c->logo, "%s", logo); ok = 1; }
    if (fundo && fundo[0] && strcmp(fundo, c->backdrop)) {
      snprintf(c->backdrop, sizeof c->backdrop, "%s", fundo);
      snprintf(c->backdropCatalogo, sizeof c->backdropCatalogo, "%s", fundo);
      ok = 1;
    }
  }
  return ok;
}
int cat_aplicar_localizado(int i, const char *imdb, const char *titulo,
                           const char *sinopse, const char *logo, const char *fundo) {
  char id[sizeof itens->imdb];
  int ok;
  if (!imdb || !imdb[0]) return 0;
  snprintf(id, sizeof id, "%s", imdb);
  CAT_TESTE_ANTES_TRAVA();
  catTravar();
  ok = localizarTravado(i, id, NULL, titulo, sinopse, logo, fundo);
  if (ok) mudou();
  pthread_mutex_unlock(&pubTrava);
  return ok;
}
// Cada revisao de conteudo refaz as fileiras da Home no fio de desenho: varios
// titulos prontos juntos saem numa so.
int cat_aplicar_localizado_lote(const CatLocalizado *v, int qtd) {
  int k, ok = 0;
  if (!v || qtd < 1) return 0;
  CAT_TESTE_ANTES_TRAVA();
  catTravar();
  for (k = 0; k < qtd; k++)
    if (v[k].imdb[0])
      ok += localizarTravado(v[k].indice, v[k].imdb, v[k].tipo, v[k].titulo,
                             v[k].sinopse, v[k].logo, NULL);
  if (ok) mudou();
  pthread_mutex_unlock(&pubTrava);
  return ok;
}

// Acrescenta N de UMA VEZ. cat_acrescentar copia o catalogo inteiro a cada
// chamada, e a busca a chamava POR RESULTADO: com 300 titulos no acervo sao
// ~2,3 MB por copia, vezes 40 resultados, no fio de DESENHO, a cada tecla. Era
// o travamento que aparecia como "a busca engasga quando digito".
//
// Uma troca de bloco so, seguindo a mesma ordem de cat_definir: zera `n` antes
// de trocar o ponteiro (o desenho ve catalogo vazio por um quadro em vez de ler
// memoria liberada) e nao libera o bloco velho aqui — um leitor pode estar
// dentro dele; ele morre em cat_quadro, depois do quadro em curso.
int cat_acrescentar_lote(const CatItem *v, int qtd, int *saidaIdx) {
  CatItem *novo;
  int novoN, k;
  if (!v || qtd < 1) return 0;
  // `n` SO SE LE COM A TRAVA (queda "free(): invalid pointer", 1.7.0 .tpk).
  // O tamanho era calculado antes dela: se a descoberta ou o fio de
  // "Continuar assistindo" publicasse um catalogo maior nesse meio, o memcpy
  // abaixo copiava o `n` novo para dentro do bloco do `n` velho e passava do
  // fim — heap corrompido, abort no proximo free. tests/catcorrida.sh.
  CAT_TESTE_ANTES_TRAVA();
  catTravar();
  if (n < 1) { pthread_mutex_unlock(&pubTrava); return 0; }
  if (n + qtd > CAT_MAX) qtd = CAT_MAX - n;
  if (qtd < 1) { pthread_mutex_unlock(&pubTrava); return 0; }
  novoN = n + qtd;
  // CABE NO LUGAR VAGO: nao copia nem aposenta nada. Leitor nenhum passa de
  // `n`, que so sobe depois do item escrito e da faixa pronta (abaixo); os
  // indices e os ponteiros que alguem ja tem continuam valendo.
  novo = NULL;
  if (!itens || novoN > nAlocado) {
    novo = malloc(sizeof(CatItem) * (size_t)(novoN + CAT_FOLGA_LOTE));
    if (!novo) { pthread_mutex_unlock(&pubTrava); return 0; }
    memcpy(novo, itens, sizeof(CatItem) * (size_t)n);
  }
  memcpy(&(novo ? novo : itens)[n], v, sizeof(CatItem) * (size_t)qtd);
  { int k; for (k = 0; k < qtd; k++) {
      if (v[k].poster[0])   arte_reserva_registrar(v[k].poster,   v[k].imdb, 1);
      if (v[k].backdrop[0]) arte_reserva_registrar(v[k].backdrop, v[k].imdb, 0); } }
  if (saidaIdx) for (k = 0; k < qtd; k++) saidaIdx[k] = n + k;
  if (novo) {
    aposentar(itens);
    __atomic_store_n(&itens, novo, __ATOMIC_RELEASE);
    nAlocado = novoN + CAT_FOLGA_LOTE;
  }
  // Faixas ANTES de `n` subir: um leitor que ve o `n` novo acha a faixa dele.
  pthread_mutex_lock(&epTrava);
  garantirFaixas(novoN);
  pthread_mutex_unlock(&epTrava);
  __atomic_store_n(&n, novoN, __ATOMIC_RELEASE);
  // Search appends preserve row windows. Saved items also change Home's
  // Library row, so retain content invalidation for account imports.
  int saved = 0;
  for (k = 0; k < qtd; k++) if (v[k].naLista) { saved = 1; break; }
  if (saved) mudou();
  else __atomic_add_fetch(&catMudancas, 1u, __ATOMIC_RELEASE);
  pthread_mutex_unlock(&pubTrava);
  return qtd;
}

// Indice temporario por IMDb exato para a mescla das listas da conta. O
// caminho antigo relia o catalogo inteiro para cada um dos ate 400 itens do
// Trakt; como CatItem passa de 15 KB, cada varredura cruzava dezenas de MB no
// cache. A tabela guarda so inteiros de 16 bits e some antes da copia grande.
// Sem ela, o percurso linear original continua disponivel.
#define CAT_EXATO_VAZIO UINT16_MAX
typedef struct {
  uint16_t *mem, *head, *next;
  int nBaldes, cap;
} CatExatoIndice;

static unsigned catExatoHash(const char *s) {
  unsigned h = 2166136261u;
  while (*s) h = (h ^ (unsigned char)*s++) * 16777619u;
  return h;
}

static int catExatoMontar(CatExatoIndice *ix, int cap) {
  size_t bytes;
  int b = 16;
  memset(ix, 0, sizeof *ix);
  if (cap < 1 || cap >= CAT_EXATO_VAZIO) return 0;
  while (b < cap * 2 && b < 16384) b *= 2;
  bytes = (size_t)b * sizeof(uint16_t) + (size_t)cap * sizeof(uint16_t);
  ix->mem = malloc(bytes);
  if (!ix->mem) return 0;
  ix->nBaldes = b;
  ix->cap = cap;
  ix->head = ix->mem;
  ix->next = ix->mem + b;
  memset(ix->head, 0xff, (size_t)b * sizeof(uint16_t));
  return 1;
}

static void catExatoLimpar(CatExatoIndice *ix) {
  memset(ix->head, 0xff, (size_t)ix->nBaldes * sizeof(uint16_t));
}

static void catExatoInserir(CatExatoIndice *ix, int pos, const char *id) {
  unsigned b;
  if (!ix->mem || pos < 0 || pos >= ix->cap || !id[0]) return;
  b = catExatoHash(id) & (unsigned)(ix->nBaldes - 1);
  ix->next[pos] = ix->head[b];
  ix->head[b] = (uint16_t)pos;
}

static void catExatoPopular(CatExatoIndice *ix, const CatItem *v, int n) {
  int i;
  catExatoLimpar(ix);
  for (i = n - 1; i >= 0; i--)
    if (v[i].imdb[0]) catExatoInserir(ix, i, v[i].imdb);
}

static void catExatoLibertar(CatExatoIndice *ix) {
  free(ix->mem);
  memset(ix, 0, sizeof *ix);
}

static int catExatoExiste(const CatExatoIndice *ix, const CatItem *v,
                          const char *id, int limite) {
  uint16_t p;
  unsigned b = catExatoHash(id) & (unsigned)(ix->nBaldes - 1);
  for (p = ix->head[b]; p != CAT_EXATO_VAZIO; p = ix->next[p])
    if ((int)p < limite && !strcmp(v[p].imdb, id)) return 1;
  return 0;
}

static int catMesclaCobre(const CatItem *c, const CatItem *v) {
  return (!v->naLista || c->naLista) &&
         (v->fontes & ~c->fontes) == 0 &&
         (c->listaFontes & v->listaFontes) == v->listaFontes &&
         (!v->naColecao || c->naColecao);
}

static int catMesclaCoberta(const CatExatoIndice *ix, const CatItem *v,
                            const CatItem *quer) {
  uint16_t p;
  unsigned b = catExatoHash(quer->imdb) & (unsigned)(ix->nBaldes - 1);
  for (p = ix->head[b]; p != CAT_EXATO_VAZIO; p = ix->next[p])
    if (!strcmp(v[p].imdb, quer->imdb) && catMesclaCobre(&v[p], quer)) return 1;
  return 0;
}

static int catMesclaMarcar(CatItem *v, const CatExatoIndice *ix,
                           const CatItem *quer) {
  uint16_t p;
  int achou = 0;
  unsigned b = catExatoHash(quer->imdb) & (unsigned)(ix->nBaldes - 1);
  for (p = ix->head[b]; p != CAT_EXATO_VAZIO; p = ix->next[p]) {
    if (strcmp(v[p].imdb, quer->imdb)) continue;
    if (quer->naLista)   v[p].naLista = 1;
    v[p].fontes |= quer->fontes;
    v[p].listaFontes |= quer->listaFontes;
    if (quer->naColecao) v[p].naColecao = 1;
    achou = 1;
  }
  return achou;
}

// Ver catalogo.h. Mesma troca de bloco de cat_acrescentar_lote (acrescenta no
// FIM, janelas continuam valendo, `n` nao zera), feita inteira sob pubTrava:
// quem chama e o fio da descoberta, e o de "Continuar assistindo" pode estar
// trocando o bloco ao mesmo tempo.
int cat_mesclar_listas(const CatItem *v, int qtd) {
  CatItem *novo = NULL;
  CatExatoIndice ixCat, ixIn;
  int m = 0, k, i, marcados = 0, novos = 0;
  if (!v || qtd < 1) return 0;
  catTravar();
  memset(&ixCat, 0, sizeof ixCat);
  memset(&ixIn, 0, sizeof ixIn);
  if (catExatoMontar(&ixCat, n + qtd) && catExatoMontar(&ixIn, qtd)) {
    int falta = 0, previstos = 0;
    catExatoPopular(&ixCat, itens, n);
    for (k = 0; k < qtd; k++) {
      int existe;
      if (!v[k].imdb[0]) continue;
      if (!catMesclaCoberta(&ixCat, itens, &v[k])) falta = 1;
      existe = catExatoExiste(&ixCat, itens, v[k].imdb, n) ||
               catExatoExiste(&ixIn, v, v[k].imdb, qtd);
      if (!existe && n + previstos < CAT_MAX) {
        catExatoInserir(&ixIn, k, v[k].imdb);
        previstos++;
      }
    }
    catExatoLibertar(&ixIn);
    if (!falta) {
      catExatoLibertar(&ixCat);
      pthread_mutex_unlock(&pubTrava);
      return 0;
    }
    // O lote antigo reservava n + qtd CatItems mesmo quando so uma bandeira
    // mudava. `previstos` e o numero exato de entradas novas, descontando
    // duplicatas dentro da propria resposta; a copia publicada e identica.
    novo = malloc(sizeof(CatItem) * (size_t)(n + previstos > 0 ? n + previstos : 1));
    if (novo) {
      if (n > 0) memcpy(novo, itens, sizeof(CatItem) * (size_t)n);
      m = n;
      catExatoPopular(&ixCat, novo, n);
      for (k = 0; k < qtd; k++) {
        int achou;
        if (!v[k].imdb[0]) continue;
        achou = catMesclaMarcar(novo, &ixCat, &v[k]);
        if (achou) { marcados++; continue; }
        if (m >= CAT_MAX) continue;
        novo[m] = v[k];
        catExatoInserir(&ixCat, m, novo[m].imdb);
        if (v[k].poster[0])   arte_reserva_registrar(v[k].poster,   v[k].imdb, 1);
        if (v[k].backdrop[0]) arte_reserva_registrar(v[k].backdrop, v[k].imdb, 0);
        m++; novos++;
      }
    }
    catExatoLibertar(&ixCat);
  } else {
    catExatoLibertar(&ixCat);
    catExatoLibertar(&ixIn);
    // Fallback de memoria: exatamente o percurso linear anterior.
    { int falta = 0;
      for (k = 0; k < qtd && !falta; k++) {
        int achou = 0;
        if (!v[k].imdb[0]) continue;
        for (i = 0; i < n && !achou; i++)
          if (!strcmp(itens[i].imdb, v[k].imdb) && catMesclaCobre(&itens[i], &v[k])) achou = 1;
        if (!achou) falta = 1;
      }
      if (!falta) { pthread_mutex_unlock(&pubTrava); return 0; } }
    novo = malloc(sizeof(CatItem) * (size_t)(n + qtd > 0 ? n + qtd : 1));
    if (novo) {
      if (n > 0) memcpy(novo, itens, sizeof(CatItem) * (size_t)n);
      m = n;
      for (k = 0; k < qtd; k++) {
        int achou = 0;
        if (!v[k].imdb[0]) continue;
        for (i = 0; i < m; i++) {
          if (strcmp(novo[i].imdb, v[k].imdb)) continue;
          if (v[k].naLista)   novo[i].naLista = 1;
          novo[i].fontes |= v[k].fontes;
          novo[i].listaFontes |= v[k].listaFontes;
          if (v[k].naColecao) novo[i].naColecao = 1;
          achou = 1;
        }
        if (achou) { marcados++; continue; }
        if (m >= CAT_MAX) continue;
        novo[m] = v[k];
        if (v[k].poster[0])   arte_reserva_registrar(v[k].poster,   v[k].imdb, 1);
        if (v[k].backdrop[0]) arte_reserva_registrar(v[k].backdrop, v[k].imdb, 0);
        m++; novos++;
      }
    }
  }
  if (!novo) { pthread_mutex_unlock(&pubTrava); return 0; }
  aposentar(itens);
  __atomic_store_n(&itens, novo, __ATOMIC_RELEASE);
  nAlocado = m;
  pthread_mutex_lock(&epTrava);
  garantirFaixas(nAlocado);
  pthread_mutex_unlock(&epTrava);
  __atomic_store_n(&n, m, __ATOMIC_RELEASE);
  mudou();
  pthread_mutex_unlock(&pubTrava);
  printf("[cat] listas do Trakt na tela: %d marcado(s), %d novo(s)\n", marcados, novos);
  fflush(stdout);
  return novos;
}

// Vaga vazia que já não pertence a nenhuma janela. Ela pode ser reutilizada
// sem deslocar índices; um item válido jamais é sacrificado por uma abertura.
static int vagaVaziaForaFileiraLocked(void) {
  int i, r;
  for (i = n - 1; i >= 0; i--) {
    int emFileira = 0;
    if (!vagaExtra(&itens[i])) continue;
    for (r = 0; r < nFils; r++)
      if (i >= fils[r].ini && i < fils[r].ini + fils[r].n) { emFileira = 1; break; }
    if (!emFileira) return i;
  }
  return -1;
}

// Como CAT_MAX segue sendo o teto de TODA publicação em lote, os índices a
// partir dele só podem ser da cauda manual. Quando ela enche, a abertura é
// recusada: nenhum item válido, de rede ou manual, é sacrificado.

int cat_acrescentar(const CatItem *item) {
  CatItem *novo;
  int novoN, destino, substituindo = 0;
  if (!item) return -1;
  // Mesma regra de cat_acrescentar_lote: `n` so com a trava.
  CAT_TESTE_ANTES_TRAVA();
  catTravar();
  if (n < 1) { novoN = 1; destino = 0; }
  else {
    int vaga = vagaVaziaForaFileiraLocked();
    if (vaga >= 0) {
      novoN = n; destino = vaga; substituindo = 1;
    } else if (n < CAT_CAP_MAX) {
      novoN = n + 1; destino = n;
    } else { pthread_mutex_unlock(&pubTrava); return -1; }
  }
  novo = malloc(sizeof(CatItem) * (size_t)novoN);
  if (!novo) { pthread_mutex_unlock(&pubTrava); return -1; }
  if (n > 0) memcpy(novo, itens, sizeof(CatItem) * (size_t)n);
  memcpy(&novo[destino], item, sizeof(CatItem));
  aposentar(itens);
  __atomic_store_n(&itens, novo, __ATOMIC_RELEASE);
  nAlocado = novoN;
  pthread_mutex_lock(&epTrava);
  garantirFaixas(nAlocado);
  if (substituindo && destino < nFaixas) {
    epIni[destino] = epQtd[destino] = 0;
    epVersaoSobe();
  }
  pthread_mutex_unlock(&epTrava);
  itensSense[destino] = 0;
  __atomic_store_n(&n, novoN, __ATOMIC_RELEASE);
  mudou();
  if (item->poster[0]) arte_reserva_registrar(item->poster, item->imdb, 1);
  if (item->backdrop[0]) arte_reserva_registrar(item->backdrop, item->imdb, 0);
  pthread_mutex_unlock(&pubTrava);
  return destino;
}

void cat_definir(const CatItem *lista, int qtd) {
  cat_definir_tudo(lista, qtd, NULL, 0);
}

void cat_republicar_fileiras(const CatFileira *novasFils, int nNovas) {
  int k, q, v = 0;
  // nNovas == 0 e valido (#319): tirar a ultima fileira tem de esvaziar a tela;
  // com o guarda antigo (< 1) a fileira de addon removido ficava publicada.
  if (!novasFils || nNovas < 0 || n < 1) return;
  q = nNovas > CAT_FIL_MAX ? CAT_FIL_MAX : nNovas;
  catTravar();
  // A JANELA QUE ESTA PUBLICADA VENCE A DA MONTAGEM, para a mesma chave. Quem
  // chama (desc_remontar_fileiras) republica o retrato da ultima montagem
  // completa, e ele nao sabe do que mudou depois SEM REDE: um card tirado de
  // "Continuar assistindo" (cat_tirar_continuar) ou uma refacao da fileira
  // (cat_trocar_continuar, que desliza o `ini` das seguintes). Sem isto o
  // proximo sync que remonta as fileiras devolvia n=3 a uma janela que ja era
  // n=2 — o card "voltava" como o primeiro item da fileira de baixo.
  { static CatFileira ajust[CAT_FIL_MAX];
    int r;
    for (k = 0; k < q; k++) {
      ajust[k] = novasFils[k];
      for (r = 0; r < nFils; r++)
        if (!strcmp(fils[r].chave, ajust[k].chave)) {
          ajust[k].ini = fils[r].ini; ajust[k].n = fils[r].n; break;
        }
      // Chave que saiu da lista publicada porque ESVAZIOU (o ultimo card de
      // "Continuar assistindo" tirado) nao volta com a janela velha.
      if (r == nFils && !strcmp(ajust[k].chave, "continue_watching")) ajust[k].n = 0;
    }
    // E a que NASCEU depois da montagem (cat_trocar_continuar cria a fileira
    // quando o primeiro titulo entra em progresso) nao some: entra na frente,
    // onde montar() e cat_trocar_continuar a poem.
    { int cw = fileiraContinuar(), tem = 0;
      for (k = 0; k < q; k++) if (!strcmp(ajust[k].chave, "continue_watching")) tem = 1;
      if (cw >= 0 && !tem && q < CAT_FIL_MAX) {
        memmove(ajust + 1, ajust, sizeof *ajust * (size_t)q);
        ajust[0] = fils[cw];
        q++;
      } }
    novasFils = ajust; }
  // IGUAL AO QUE ESTA: nao mexe. A remontagem sem rede roda a cada sync e a
  // cada ajuste de fileira; quando o resultado e o mesmo conjunto na mesma
  // ordem, zerar e reescrever as fileiras faz a home se reconstruir por nada.
  if (q == nFils) {
    int igual = 1;
    for (k = 0; k < q && igual; k++)
      if (strcmp(novasFils[k].chave, fils[k].chave) ||
          strcmp(novasFils[k].base, fils[k].base) ||
          strcmp(novasFils[k].catId, fils[k].catId) ||
          novasFils[k].ini != fils[k].ini || novasFils[k].n != fils[k].n ||
          novasFils[k].estado != fils[k].estado ||
          novasFils[k].socialGeracao != fils[k].socialGeracao) igual = 0;
    if (igual) { pthread_mutex_unlock(&pubTrava); return; }
  }
  nFils = 0;                 // ver a nota em catalogo.h: zera antes de mexer
  for (k = 0; k < q; k++) {
    CatFileira f = novasFils[k];
    if (f.ini < 0 || f.ini > n || (f.n < 1 && !f.estado)) continue;
    if (f.ini + f.n > n) f.n = n - f.ini;
    marcarJanela(itensSense, n, &f,
                 fileiraSense(f.chave) ? ITEM_SENSE : ITEM_OUTRA_FILEIRA);
    fils[v++] = f;
  }
  nFils = v;
  // BUMPA A REVISAO sempre que as fileiras mudaram. cat_definir_tudo e
  // cat_trocar_continuar ja fazem isto; sem isto aqui, cat_republicar_fileiras
  // (usada por desc_remontar_fileiras na mudanca de ordem/colecao/limite sem
  // rede) trocava fils[] sem avisar ninguem — e a home so percebia na proxima
  // publicacao da descoberta. Agora cat_revisao() e um guarda correto do
  // estado das fileiras, usado por sincronizarFileiras em home.c.
  revisaoSobe(); mudou();
  pthread_mutex_unlock(&pubTrava);
}

void cat_definir_tudo(const CatItem *lista, int qtd,
                      const CatFileira *novasFils, int nNovas) {
  double tIni = cat_relogio_ms(), tFora = 0, tTrava = 0, tProg = 0;
  if (qtd < 0 || qtd > CAT_MAX || (qtd > 0 && !lista)) return;
  // TROCA DE BLOCO, sem realloc no lugar.
  //
  // cat_definir roda no fio da descoberta enquanto o desenho le itens[] no fio
  // principal. Com realloc, o bloco antigo e LIBERADO e o desenho passa a ler
  // memoria morta — foi assim que o app comecou a morrer em home_desenhar
  // assim que o catalogo cresceu de 40 para 303. Enquanto era vetor estatico o
  // endereco nunca mudava e o problema nao existia.
  //
  // A ordem das tres linhas abaixo e o que torna isto seguro sem trava:
  // zerar `n` primeiro faz o desenho tratar o catalogo como vazio por um
  // quadro (nao desenha nada), e so depois o ponteiro e a contagem sobem. O
  // bloco antigo NAO e liberado aqui: um leitor pode estar dentro dele neste
  // instante. Ele morre em cat_quadro, quando o quadro em curso termina (ver
  // aposentar, no topo).
  {
    int novoN = qtd > CAT_MAX ? CAT_MAX : qtd;
    CatItem *novo = malloc(sizeof(CatItem) * (size_t)((novoN > 0 ? novoN : 1) + CAT_FOLGA_LOTE));
    if (!novo) return;
    if (novoN > 0) memcpy(novo, lista, sizeof(CatItem) * (size_t)novoN);
    // Historico de ORDEM por fileira (tendencia.h), ANTES da troca e sobre os
    // parametros — le e grava arquivo, e depois da troca `novo` pode ser
    // liberado por uma publicacao seguinte.
    // Arte de host de addon -> imdb, para a reserva de arte (#67).
    { int k; for (k = 0; k < novoN; k++) {
        if (novo[k].poster[0])   arte_reserva_registrar(novo[k].poster,   novo[k].imdb, 1);
        if (novo[k].backdrop[0]) arte_reserva_registrar(novo[k].backdrop, novo[k].imdb, 0); } }
    if (novasFils) {
      int k;
      for (k = 0; k < nNovas && k < CAT_FIL_MAX; k++) {
        CatFileira f = novasFils[k];
        if (f.ini < 0 || f.ini > novoN || (f.n < 1 && !f.estado)) continue;
        if (f.ini + f.n > novoN) f.n = novoN - f.ini;
        if (f.n > 0) tend_registrar(&f, novo);
      }
    }
    // O progresso e por imdb e vive em progresso.c, entao sobrevive a troca —
    // mas precisa ser reaplicado, porque os itens novos nasceram zerados. E aqui
    // que uma linha da conta que antes nao casava com nada passa a casar, quando
    // o titulo dela entra no catalogo. No bloco NOVO, antes de publicar e fora
    // da trava: ver aplicarProgressoEm.
    tProg = cat_relogio_ms();
    { int k; ProgRegistro *regs = lerProgresso(&k);
      aplicarProgressoEm(novo, novoN, regs, k);
      free(regs); }
    tProg = cat_relogio_ms() - tProg;
    // As fileiras caem JUNTO com `n`. Elas sao janelas (ini,n) no vetor de
    // itens; deixar as antigas de pe por um quadro enquanto o vetor troca faz o
    // desenho ler fora da faixa.
    tFora = cat_relogio_ms() - tIni;
    catTravar();
    tTrava = cat_relogio_ms();
    __atomic_store_n(&n, 0, __ATOMIC_RELEASE);
    nFils = 0;
    aposentar(itens);
    __atomic_store_n(&itens, novo, __ATOMIC_RELEASE);
    nAlocado = novoN + CAT_FOLGA_LOTE;
    // Episodios do catalogo anterior nao valem para o novo: os indices mudaram.
    // Zerados com `n` em 0, ANTES de o `n` novo subir — nenhum leitor ve item
    // novo com faixa velha. Era feito depois de soltar pubTrava (#203).
    pthread_mutex_lock(&epTrava);
    zerarFaixas(novoN);
    pthread_mutex_unlock(&epTrava);
    memset(itensSense, 0, sizeof itensSense);
    __atomic_store_n(&n, novoN, __ATOMIC_RELEASE);
    if (novasFils && nNovas > 0) {
      int k, q = nNovas > CAT_FIL_MAX ? CAT_FIL_MAX : nNovas;
      int v = 0;
      for (k = 0; k < q; k++) {
        CatFileira f = novasFils[k];
        // Corta a janela pelo que sobrou de verdade. Um catalogo que respondeu
        // menos itens do que o esperado deixaria a fileira apontando para o
        // vizinho.
        if (f.ini < 0 || f.ini > n || (f.n < 1 && !f.estado)) continue;
        if (f.n > n - f.ini) f.n = n - f.ini;
        marcarJanela(itensSense, n, &f,
                     fileiraSense(f.chave) ? ITEM_SENSE : ITEM_OUTRA_FILEIRA);
        fils[v++] = f;
      }
      nFils = v;
    }
    // O CICLO COMPLETO TAMBEM NAO TRAZ DE VOLTA. montar() chama
    // montarContinuar no comeco e publica aqui dezenas de segundos depois (os
    // manifestos): uma remocao feita nesse meio passaria. Ver a mesma poda em
    // cat_trocar_continuar. As faixas de episodio que ela desloca ja foram
    // zeradas acima.
    podarContinuar(foraDoContinuar, NULL);
    revisaoSobe(); mudou();
    pthread_mutex_unlock(&pubTrava);
    tTrava = cat_relogio_ms() - tTrava;
  }
  printf("[perf] cat_definir_tudo: %d itens, fora da trava %.1f ms, DENTRO da trava %.1f ms, progresso do disco %.1f ms (fora da trava), total %.1f ms\n",
         qtd, tFora, tTrava, tProg, cat_relogio_ms() - tIni);
  fflush(stdout);
}

// TROCA SO A JANELA DE "CONTINUAR ASSISTINDO" (issue #38).
//
// A fileira so era refeita dentro de montar(), no ciclo completo da descoberta.
// Fora dele, nada a recompunha: sair do player atualizava o progresso do item
// no lugar (cat_salvar_progresso_ep), mas um titulo que ENTROU em progresso
// nao aparecia na fileira e um que TERMINOU nao saia dela ate o ciclo
// seguinte — o "nao atualiza ou demora" do relato. O progresso da conta, que
// chega pelo sync fora de qualquer ciclo, caia no mesmo vazio.
//
// A cirurgia e uma troca de bloco igual a de cat_definir_tudo: a janela da
// fileira fica sempre em ini=0 (os dois pontos de publicacao a poem la), entao
// o vetor novo e [itens novos][resto do acervo a partir do fim da janela
// velha]. As fileiras seguintes andam `delta` posicoes no `ini` — janelas sao
// disjuntas, entao nenhuma outra muda de conteudo. Fileira esvaziada sai da
// lista; fileira que nao existia entra na posicao 0, onde montar() a poria.
//
// A TROCA roda sob pubTrava: a descoberta pode estar trocando o catalogo neste
// mesmo instante, e duas trocas simultaneas liberariam o mesmo bloco duas vezes.
//
// A COPIA DO ACERVO, NAO. Sao 3,6 MB em ~200 itens, e copiar tudo com a trava
// tomada segurava o desenho que pedisse o catalogo: 24 a 51 ms na TCL ao sair
// do player ("[perf] cat: espera de 17 ms ... (fio principal)"). O bloco novo e
// montado antes, com a trava so por parte copiada, e vale se bloco, contagem e
// catMudancas (que sobe em toda escrita de item) forem os mesmos do comeco ao
// fim: o resultado e o de ter copiado tudo no instante da troca. Mudou no meio,
// refaz; mudou de novo, copia tudo com a trava, como sempre foi.
typedef struct {
  const CatItem *bloco;
  unsigned mud;
  int total;                       // `n` inteiro, com a cauda manual
  int cw, ini, n;                  // a janela velha; cw = -1 sem a fileira
  int baseN, qtd, delta, novoN;    // o bloco novo
} CwPlano;

// Sob pubTrava. A cauda manual não participa de fileiras nem pode deslocar a
// janela do CW. A cirurgia opera sobre o catálogo de rede (no máximo CAT_MAX);
// a cauda é descartada junto desta revisão e o detalhe a recria pela cópia se
// ainda estiver aberto.
static void cwPlanejar(CwPlano *p, int qtd) {
  int r;
  p->bloco = itens; p->total = n;
  p->mud = __atomic_load_n(&catMudancas, __ATOMIC_ACQUIRE);
  p->cw = -1; p->ini = p->n = 0;
  for (r = 0; r < nFils; r++)
    if (!strcmp(fils[r].chave, "continue_watching")) {
      p->cw = r; p->ini = fils[r].ini; p->n = fils[r].n; break;
    }
  p->baseN = n > CAT_MAX ? CAT_MAX : n;
  p->qtd = qtd;
  p->delta = qtd - p->n;
  p->novoN = p->baseN + p->delta;
  if (p->novoN > CAT_MAX) {
    p->qtd -= p->novoN - CAT_MAX;
    p->delta = p->qtd - p->n; p->novoN = CAT_MAX;
  }
}
static int cwMesmo(const CwPlano *p) {
  return itens == p->bloco && n == p->total &&
         __atomic_load_n(&catMudancas, __ATOMIC_ACQUIRE) == p->mud;
}
static CatItem *cwAlocar(const CwPlano *p) {
  return malloc(sizeof(CatItem) * (size_t)((p->novoN > 0 ? p->novoN : 1) + CAT_FOLGA_LOTE));
}
// itens[de..de+k) -> dst. Com `partes`, sem trava na entrada: pega-a a cada
// CW_PARTE itens e devolve 0 se o catalogo mudou no meio. Sem, ela ja e de quem
// chama.
#define CW_PARTE 8
static int cwCopiar(CatItem *dst, const CwPlano *p, int de, int k, int partes) {
  if (k <= 0) return 1;
  if (!partes) { memcpy(dst, itens + de, sizeof(CatItem) * (size_t)k); return 1; }
  while (k > 0) {
    int q = k < CW_PARTE ? k : CW_PARTE, vez, mesmo;
    size_t o;
    CAT_TESTE_CW_MEIO();
    // Bloco recem-alocado: a primeira escrita em cada pagina e do nucleo do
    // sistema, e custa mais que a copia. Fora da trava.
    for (o = 0; o < sizeof(CatItem) * (size_t)q; o += 4096) ((volatile char *)dst)[o] = 0;
    // A trava do sistema nao e justa: soltar e pegar em seguida passaria na
    // frente de quem ja dormia nela. Com teto, para nunca virar espera sem fim.
    for (vez = 0; vez < 20 && __atomic_load_n(&catEsperando, __ATOMIC_RELAXED) > 0; vez++)
      usleep(100);
    catTravar();
    mesmo = cwMesmo(p);
    if (mesmo) memcpy(dst, itens + de, sizeof(CatItem) * (size_t)q);
    pthread_mutex_unlock(&pubTrava);
    if (!mesmo) return 0;
    dst += q; de += q; k -= q;
  }
  return 1;
}
static int cwMontar(CatItem *novo, const CwPlano *p, const CatItem *lista,
                    const ProgRegistro *regs, int nRegs, int partes) {
  if (!cwCopiar(novo, p, 0, p->ini, partes)) return 0;
  if (p->qtd > 0) memcpy(novo + p->ini, lista, sizeof(CatItem) * (size_t)p->qtd);
  if (!cwCopiar(novo + p->ini + p->qtd, p, p->ini + p->n,
                p->baseN - p->ini - p->n, partes)) return 0;
  // Ainda privado: ninguem mais enxerga `novo`.
  aplicarProgressoEm(novo, p->novoN, regs, nRegs);
  return 1;
}

void cat_trocar_continuar(const CatItem *lista, int qtd) {
  // static (40 KB): so e usado depois de pubTrava, que serializa as chamadas.
  static CatFileira novas[CAT_FIL_MAX];
  CatItem *novo = NULL;
  CwPlano p;
  int r, cw, cwIni, cwN, delta, novoN, nv = 0, nRegs, vez;
  double tTrava, tFora = cat_relogio_ms();
  // O disco e lido ANTES da trava (#203); a aplicacao e no bloco novo, antes
  // de ele ser publicado. Ver aplicarProgressoEm. E relido a cada copia: a
  // mudanca que a refaz pode ser o progresso que o player acabou de gravar, e o
  // retrato velho o apagaria do item.
  ProgRegistro *regs;
  if (qtd < 0) qtd = 0;
  for (vez = 0; ; vez++) {
    regs = lerProgresso(&nRegs);
    catTravar();
    cwPlanejar(&p, qtd);
    if (p.novoN < 0) { pthread_mutex_unlock(&pubTrava); free(regs); return; }
    if (vez == 2) break;                       // segue com a trava, la embaixo
    pthread_mutex_unlock(&pubTrava);
    novo = cwAlocar(&p);
    if (!novo) { free(regs); return; }
    if (cwMontar(novo, &p, lista, regs, nRegs, 1)) {
      catTravar();
      if (cwMesmo(&p)) break;
      pthread_mutex_unlock(&pubTrava);
    }
    free(novo); novo = NULL;
    free(regs);
  }
  tTrava = cat_relogio_ms();
  tFora = tTrava - tFora;
  if (!novo) {
    novo = cwAlocar(&p);
    if (!novo) { pthread_mutex_unlock(&pubTrava); free(regs); return; }
    cwMontar(novo, &p, lista, regs, nRegs, 0);
  }
  cw = p.cw; cwIni = p.ini; cwN = p.n; qtd = p.qtd; delta = p.delta; novoN = p.novoN;
  for (r = 0; r < nFils; r++) {
    CatFileira f = fils[r];
    if (r == cw) { f.n = qtd; }
    else if (f.ini >= cwIni + cwN) f.ini += delta;
    if (f.n < 1 && !f.estado) continue;
    novas[nv++] = f;
  }
  if (cw < 0 && qtd > 0 && nv < CAT_FIL_MAX) {
    memmove(novas + 1, novas, sizeof *novas * (size_t)nv);
    memset(&novas[0], 0, sizeof novas[0]);
    snprintf(novas[0].chave,  sizeof novas[0].chave,  "continue_watching");
    snprintf(novas[0].titulo, sizeof novas[0].titulo, "%s", i18n("Continuar assistindo"));
    snprintf(novas[0].tipo,   sizeof novas[0].tipo,   "movie");
    novas[0].ini = 0; novas[0].n = qtd;
    nv++;
  }
  __atomic_store_n(&n, 0, __ATOMIC_RELEASE);
  nFils = 0;
  aposentar(itens);
  __atomic_store_n(&itens, novo, __ATOMIC_RELEASE);
  nAlocado = novoN + CAT_FOLGA_LOTE;
  // Os indices andaram: nenhuma faixa de episodio vale para o item novo.
  // Com `n` em 0 e sob pubTrava (#203) — antes era depois de solta-la, e o
  // realloc de garantirFaixas corria com o desenho lendo epQtd.
  pthread_mutex_lock(&epTrava);
  zerarFaixas(novoN);
  pthread_mutex_unlock(&epTrava);
  __atomic_store_n(&n, novoN, __ATOMIC_RELEASE);
  memmove(itensSense + cwIni + qtd, itensSense + cwIni + cwN,
          (size_t)(novoN - cwIni - qtd));
  memset(itensSense + cwIni, 0, (size_t)qtd);
  memset(itensSense + novoN, 0, (size_t)(CAT_CAP_MAX - novoN));
  memcpy(fils, novas, sizeof *novas * (size_t)nv);
  nFils = nv;
  // A REFACAO NAO TRAZ DE VOLTA O QUE FOI TIRADO. montarContinuar ja filtra,
  // mas um fio que montou ANTES da remocao e publica DEPOIS dela passaria o
  // item velho; sob a mesma trava de cat_tirar_continuar, ou a remocao ja
  // marcou (e a poda pega aqui) ou ela vem depois (e tira por imdb).
  { int podados = podarContinuar(foraDoContinuar, NULL);
    qtd -= podados; }
  revisaoSobe(); mudou();
  pthread_mutex_unlock(&pubTrava);
  tTrava = cat_relogio_ms() - tTrava;
  free(regs);
  printf("[cat] continuar assistindo refeita: %d item(ns), trava %.1f ms (fora dela %.1f ms, %d copia(s))\n",
         qtd, tTrava, tFora, vez + 1);
  fflush(stdout);
}

// Roda no fio buscarEps (um por pagina de serie) e no de montar(), com o
// desenho lendo. Tudo sob epTrava (#203): antes, epIni/epQtd eram escritos no
// ponteiro que garantirFaixas, noutro fio, podia ter acabado de liberar.
// CENA POS-CREDITOS (TMDB 179430/179431): o fio do detalhe descobre o sinal
// depois de o item ja estar publicado; escreve so este bit, sem repubicar o
// CatItem inteiro (que trocaria faixas de episodios no meio de uma leitura).
// Roda em fio fora do desenho, como cat_definir_episodios.
void cat_marcar_pos_creditos(const char *imdb, int pos) {
  int i;
  if (!imdb || !imdb[0]) return;
  pthread_mutex_lock(&pubTrava);
  if (itens)
    for (i = 0; i < n; i++)
      if (!strcmp(itens[i].imdb, imdb) && itens[i].posCreditos != (pos ? 1 : 0)) {
        itens[i].posCreditos = pos ? 1 : 0;   // toda fileira com a obra, nao so a primeira
        mudou();
      }
  pthread_mutex_unlock(&pubTrava);
}

static int definirEpisodios(int indiceItem, const CatEp *lista, int qtd,
                            int condicional, unsigned versao, CatEpToken token) {
  int m = cat_n();
  if (!lista || qtd < 1 || m < 1) return 0;
  indiceItem = ((indiceItem % m) + m) % m;
  if (qtd > CAT_EP_MAX) qtd = CAT_EP_MAX;
  pthread_mutex_lock(&epTrava);
  // Faixa ainda nao criada para este indice (o `n` subiu antes): nao ha onde
  // escrever. Quem pediu repede quando a revisao andar.
  if (!epIni || !epQtd || indiceItem >= nFaixas ||
      ((condicional == 1 && cat_versao_episodios() != versao) ||
       (condicional == 2 && (!token || epToken(indiceItem) != token)))) {
    pthread_mutex_unlock(&epTrava);
    return 0;
  }
  // Anexa no fim do vetor comum. Trocar de temporada varias vezes acumula, mas
  // o teto de CAT_EP_MAX segura e o custo de compactar nao se paga.
  if (nEps + qtd > CAT_EP_MAX) {
    nEps = 0;
    epBlocosReusar();
    // Invalidar os indices antes de reutilizar o armazenamento: senao outra
    // serie passa a exibir os episodios da obra que acabou de ser carregada.
    memset(epQtd,0,(size_t)nFaixas*sizeof *epQtd);
    memset(epIni,0,(size_t)nFaixas*sizeof *epIni);
    epGeracaoSobe();   // as outras series perderam a lista: quem mostra repede
  }
  { CatEp *faixa = epReservar(qtd);
    if (!faixa) { pthread_mutex_unlock(&epTrava); return 0; }
    memcpy(faixa, lista, sizeof(CatEp) * (size_t)qtd);
    epFaixa[nEps] = faixa; }
  epIni[indiceItem] = nEps;
  epQtd[indiceItem] = qtd;
  nEps += qtd;
  epVersaoSobe();   // conteudo novo (mesma contagem conta): caches derivados
  pthread_mutex_unlock(&epTrava);
  return 1;
}
int cat_definir_episodios_publicar(int indiceItem, const CatEp *lista, int qtd) {
  return definirEpisodios(indiceItem, lista, qtd, 0, 0, 0);
}
void cat_definir_episodios(int indiceItem, const CatEp *lista, int qtd) {
  (void)cat_definir_episodios_publicar(indiceItem, lista, qtd);
}
int cat_definir_episodios_versao(int indiceItem, const CatEp *lista, int qtd, unsigned versao) {
  return definirEpisodios(indiceItem, lista, qtd, 1, versao, 0);
}

int cat_definir_episodios_token(int item, const CatEp *lista, int n, CatEpToken token) {
  return definirEpisodios(item, lista, n, 2, 0, token);
}

// Generos de um item, como uma lista de trechos separados por " · ". O primeiro
// campo e sempre "Filme"/"Programa de TV" e nao conta como genero.
static int compartilhaGenero(const CatItem *a, const CatItem *b) {
  const char *p = a->genero;
  int primeiro = 1;
  while (p && *p) {
    const char *sep = strstr(p, "\xc2\xb7");
    char termo[64];
    size_t n;
    if (!sep) break;
    p = sep + 2;
    while (*p == ' ') p++;
    sep = strstr(p, "\xc2\xb7");
    n = sep ? (size_t)(sep - p) : strlen(p);
    while (n && (p[n - 1] == ' ')) n--;
    if (n && n < sizeof termo) {
      memcpy(termo, p, n);
      termo[n] = 0;
      if (strstr(b->genero, termo)) return 1;
    }
    primeiro = 0;
    if (!sep) break;
  }
  (void)primeiro;
  return 0;
}

int cat_similares(int indice, int *saida, int max) {
  int m = cat_n(), i, k = 0;
  const CatItem *base;
  if (m < 1 || !saida || max < 1) return 0;
  indice = ((indice % m) + m) % m;
  base = &itens[indice];
  for (i = 0; i < m && k < max; i++) {
    if (i == indice) continue;
    if (base->tipo[0] && itens[i].tipo[0] && strcmp(base->tipo, itens[i].tipo)) continue;
    if (!compartilhaGenero(base, &itens[i])) continue;
    saida[k++] = i;
  }
  // Sem nenhum genero em comum a fileira ficaria vazia; ai vale mais mostrar os
  // vizinhos do mesmo tipo que sumir com a secao.
  for (i = 0; i < m && k < max; i++) {
    int j, ja = 0;
    if (i == indice) continue;
    for (j = 0; j < k; j++) if (saida[j] == i) { ja = 1; break; }
    if (ja) continue;
    if (base->tipo[0] && itens[i].tipo[0] && strcmp(base->tipo, itens[i].tipo)) continue;
    saida[k++] = i;
  }
  // Nota alta primeiro.
  { int a, b, t;
    for (a = 0; a < k; a++)
      for (b = a + 1; b < k; b++)
        if (itens[saida[b]].nota > itens[saida[a]].nota) {
          t = saida[a]; saida[a] = saida[b]; saida[b] = t;
        } }
  return k;
}

void cat_fixar_episodio_fileira(const char *chaveFil, const char *imdb,
                                int temporada, int episodio, const char *epVid) {
  int i, livre = -1;
  if (!chaveFil || !chaveFil[0] || !imdb || !imdb[0] || episodio <= 0 || temporada < 0)
    return;
  pthread_mutex_lock(&epTrava);
  for (i = 0; i < CAT_EP_FIXO_MAX; i++) {
    if (epFixos[i].ativo) {
      if (!strcmp(epFixos[i].chaveFil, chaveFil) && !strcmp(epFixos[i].imdb, imdb)) {
        livre = i;
        break;
      }
    } else if (livre < 0) {
      livre = i;
    }
  }
  if (livre < 0) {
    memmove(&epFixos[0], &epFixos[1], sizeof epFixos[0] * (CAT_EP_FIXO_MAX - 1));
    livre = CAT_EP_FIXO_MAX - 1;
  }
  memset(&epFixos[livre], 0, sizeof epFixos[livre]);
  epFixos[livre].ativo = 1;
  snprintf(epFixos[livre].chaveFil, sizeof epFixos[livre].chaveFil, "%s", chaveFil);
  snprintf(epFixos[livre].imdb, sizeof epFixos[livre].imdb, "%s", imdb);
  epFixos[livre].temporada = temporada;
  epFixos[livre].episodio = episodio;
  if (epVid && epVid[0])
    snprintf(epFixos[livre].epVid, sizeof epFixos[livre].epVid, "%s", epVid);
  pthread_mutex_unlock(&epTrava);
}

void cat_desfixar_episodio_fileira(const char *chaveFil) {
  int i;
  if (!chaveFil || !chaveFil[0]) return;
  pthread_mutex_lock(&epTrava);
  for (i = 0; i < CAT_EP_FIXO_MAX; i++) {
    if (epFixos[i].ativo && !strcmp(epFixos[i].chaveFil, chaveFil))
      memset(&epFixos[i], 0, sizeof epFixos[i]);
  }
  pthread_mutex_unlock(&epTrava);
}

static int episodioFixadoLocked(int indice, int *temporada, int *episodio,
                                char *vidOut, size_t vidCap) {
  int r, i, achou = 0;
  if (temporada) *temporada = 0;
  if (episodio) *episodio = 0;
  if (vidOut && vidCap) vidOut[0] = 0;
  if (indice >= 0 && indice < n && itens && itens[indice].imdb[0]) {
    const char *imdb = itens[indice].imdb;
    const char *chaveFil = NULL;
    for (r = 0; r < nFils && r < CAT_FIL_MAX; r++) {
      if (indice >= fils[r].ini && indice < fils[r].ini + fils[r].n) {
        chaveFil = fils[r].chave;
        break;
      }
    }
    if (chaveFil && chaveFil[0]) {
      pthread_mutex_lock(&epTrava);
      for (i = 0; i < CAT_EP_FIXO_MAX; i++) {
        if (epFixos[i].ativo &&
            !strcmp(epFixos[i].chaveFil, chaveFil) &&
            !strcmp(epFixos[i].imdb, imdb) &&
            epFixos[i].episodio > 0) {
          if (temporada) *temporada = epFixos[i].temporada;
          if (episodio) *episodio = epFixos[i].episodio;
          if (vidOut && vidCap && epFixos[i].epVid[0])
            snprintf(vidOut, vidCap, "%s", epFixos[i].epVid);
          achou = 1;
          break;
        }
      }
      pthread_mutex_unlock(&epTrava);
    }
  }
  return achou;
}

int cat_episodio_fixado_item(int indice, int *temporada, int *episodio,
                            char *vidOut, size_t vidCap) {
  int achou;
  catTravar();
  achou = episodioFixadoLocked(indice, temporada, episodio, vidOut, vidCap);
  pthread_mutex_unlock(&pubTrava);
  return achou;
}
