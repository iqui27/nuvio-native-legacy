// RESPOSTAS DO SENSE SOBRE SERIES, PESSOAS E SAGAS (Fluxo 13, quadros 18 e 19).
//
// Duas partes, sem SDL e sem estado de tela:
//   sensepeca_entender (sensepecafrase.c): a frase vira um pedido — o que se quer
//     saber, de qual obra, de qual pessoa. Nao consulta nada.
//   sensepeca_responder (sensepeca.c): o pedido vira UMA linha, UMA peca, no maximo
//     um apoio e ate tres botoes, com os dados do TMDB e o que o perfil ja viu.
//     Bloqueia na rede: so do fio do Sense.
//
// NAO passa por `pessoa`, `equipe` nem `extras`: os tres guardam a pagina aberta, e
// usa-los daqui trocaria o que esta na tela.
//
// O dado que falta some da resposta; nenhum texto daqui inventa data, papel ou nota.
#ifndef NV_SENSEPECA_H
#define NV_SENSEPECA_H
#include <string.h>
#include <stddef.h>

typedef enum {
  PQ_NADA = 0, PQ_DATA, PQ_SITUACAO, PQ_ELENCO, PQ_PAPEL, PQ_EQUIPE, PQ_FILMES, PQ_FILEIRA,
  PQ_MELHOR_EP, PQ_FALTA, PQ_ORDEM, PQ_ONDE, PQ_PESSOA, PQ_TITULO
} PecaQuer;
enum { PORD_NOTA = 0, PORD_RECENTE, PORD_ANTIGO };
enum { PMID_TUDO = 0, PMID_FILME, PMID_SERIE };
enum { PEQ_DIRECAO = 0, PEQ_ROTEIRO, PEQ_MUSICA, PEQ_CRIACAO };
enum { PFATO_IDADE = 0, PFATO_ORIGEM, PFATO_NASCEU, PFATO_MORREU, PFATO_QUEM,      // pessoa
       PFATO_CUSTO, PFATO_BILHETERIA, PFATO_IDADE_MIN, PFATO_BASE,                 // titulo
       PFATO_TEMPORADAS, PFATO_EPISODIOS };
enum { PSEQ_TODOS = 0, PSEQ_DEPOIS, PSEQ_ANTES };   // `fato` quando quer == PQ_ORDEM

typedef struct {
  int  quer;            // PecaQuer
  char obra[96], pessoa[80], pessoa2[80], papel[80];
  long pessoaId;        // escolhida em "Qual Chris?"; 0 = achar pelo nome
  int  equipe, ordem, midia, fato;
  int  naoVistos;
  int  fraco;           // a frase tambem pode ser outra coisa: sem achado firme, segue o caminho normal
  char frase[240];
} PecaPedido;

// `antes` = o pedido da resposta que esta na tela ("e as series dele?"), ou NULL.
int sensepeca_entender(const char *frase, const PecaPedido *antes, PecaPedido *out);

typedef enum {
  PCT_NADA = 0, PCT_CENA, PCT_CARTAZES, PCT_PESSOAS, PCT_PESSOA_TITULOS, PCT_FILEIRA, PCT_TEMPORADAS, PCT_LINHAS
} PecaTipo;
typedef enum { PI_FILME = 0, PI_SERIE, PI_PESSOA, PI_EPISODIO, PI_SERVICO } PecaItemTipo;
typedef enum {
  PCA_NADA = 0, PCA_AVISAR, PCA_AVISAR_SAIR, PCA_PAGINA, PCA_PARECIDAS, PCA_FILMOGRAFIA, PCA_FILEIRA, PCA_ORDEM,
  PCA_DESFAZER, PCA_LUGAR, PCA_RENOMEAR, PCA_COMPARAR, PCA_TOCAR, PCA_EPISODIOS, PCA_RITMO, PCA_LEMBRAR,
  PCA_SEQUENCIA, PCA_SALVAR, PCA_ELENCO, PCA_DENOVO
} PecaAcao;

typedef struct {
  int  tipo;             // PecaItemTipo
  long tmdb;
  char imdb[24];
  char nome[120], sub[96], dir[16];
  char rot[120];         // o que a tela escreve quando nao e o nome ("2. As Duas Torres")
  char img[160], fundo[160];
  int  ano, t, e;
  long tituloTmdb;       // pessoa: o titulo por onde a pagina dela abre
  int  tituloSerie;
} PecaItem;

#define PC_ITENS 12
#define PC_TEMPS 16
typedef struct {
  int  tipo;             // PecaTipo; PCT_NADA = a resposta nao usa peca
  int  rede;             // 0 = nada saiu da TV para responder
  char linha[200], apoio[240];
  int  nPast;
  struct { char rot[80], foto[160], sem[240]; } past[3];   // `sem` = a pergunta sem a pastilha
  PecaItem cena;         // a obra (ou a pessoa) da resposta
  char grande[16], unidade[24], dado[160];
  int  nItens;
  PecaItem item[PC_ITENS];
  int  nTemp;
  struct { int t, n, vistos; } temp[PC_TEMPS];
  int  faltam, minEp;    // quanto falta: episodios e minutos de cada um
  int  nBot;
  struct { int acao; char rot[48]; const char *icone; } bot[3];
  char fileira[96], chave[32];   // titulo da fileira e a chave dela depois de criada
  char dataProx[12], dataUlt[12], status[32];            // para ligar o aviso
  int  proxT, proxE;
  PecaPedido pedido;
} PecaResposta;

// 1 = `out` tem a resposta (que pode ser "nao ha"). 0 = nao respondeu: siga o caminho normal.
// `hoje` = "AAAA-MM-DD"; `pais` = duas letras. `resta` devolve os ms que ainda ha (NULL = sem prazo).
typedef struct { const char *hoje, *pais; int (*resta)(void *); void *u; int *falhas; } PecaAmbiente;   // falhas: consultas sem volta
int  sensepeca_responder(const PecaPedido *p, const PecaAmbiente *amb, PecaResposta *out);
// A consulta nao voltou: diz isso e oferece repetir, em vez de "nada encontrado".
void sensepeca_sem_rede(const PecaPedido *p, int offline, PecaResposta *out);
// A data que a agenda desta TV ja sabe, sem rede. 0 = nao basta (siga por sensepeca_responder).
typedef struct { const char *imdb, *titulo, *poster, *fundo, *status, *dataProx, *dataUlt; int t, e; } PecaLocal;
int  sensepeca_data_local(const PecaPedido *p, const PecaLocal *l, const char *hoje, PecaResposta *out);
// Troca o ritmo (episodios por dia) da linha de "quanto falta", sem rede.
void sensepeca_ritmo(PecaResposta *r, int porDia, const char *hoje);
// "2026-12-28" + dias.
void sensepeca_somar_dias(const char *iso, int dias, char *dst, size_t n);
int  sensepeca_dias_entre(const char *de, const char *ate);

// Teste: troca a rede. Recebe o caminho ("/search/multi?query=silo") e devolve malloc ou NULL.
extern char *(*sensepeca_teste_baixar)(const char *caminho);
// Primeira letra em maiuscula, no lugar. todas = 1: a de cada palavra que nao seja ligacao
// ("tom hanks" vira "Tom Hanks"). So troca letras de um byte e as acentuadas do latim.
static inline void sensepeca_maiuscula(char *s, int todas) {
  for (int ini = 1; *s; s++) {
    unsigned char c = (unsigned char)*s;
    if (c == ' ') { ini = 1; continue; }
    if (!ini) continue;
    ini = 0;
    if (todas && ((!strncmp(s, "de ", 3)) || !strncmp(s, "da ", 3) || !strncmp(s, "do ", 3) || !strncmp(s, "e ", 2))) continue;
    if (c >= 'a' && c <= 'z') *s = (char)(c - 32);
    else if (c == 0xC3 && (unsigned char)s[1] >= 0xA0 && (unsigned char)s[1] != 0xB7 && (unsigned char)s[1] <= 0xBE) s[1] = (char)(s[1] - 0x20);
    if (!todas) return;
  }
}
#endif
