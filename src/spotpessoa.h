// PESSOAS DO TMDB PARA O SPOTLIGHT (spotlight.c).
//
// O Spotlight so achava pessoa no ELENCO dos titulos ja carregados: quem
// nunca tinha aberto um filme com o ator nao o achava. Isto pergunta ao TMDB
// (/search/person, com a chave e o idioma que o app ja usa, ver
// desc_chave_tmdb e desc_tmdb_idioma) e devolve nome, foto de perfil e os
// titulos pelos quais a pessoa e conhecida.
//
// DEBOUNCE: o pedido so sai quando o texto fica parado SPP_ESPERA_MS. Digitar
// "christian" no teclado de tela sao nove teclas em poucos segundos, e uma
// viagem por letra seriam nove pedidos que ninguem le. Um pedido por vez; se o
// texto mudou enquanto um estava na rede, o mais novo sai quando ele volta.
// As ultimas respostas ficam num cache curto: apagar uma letra e redigitar nao
// volta a rede.
//
// Nao bloqueia. pedir/atualizar/ler sao do fio de desenho; a rede e de um fio
// proprio.
#ifndef NV_SPOTPESSOA_H
#define NV_SPOTPESSOA_H

#include "catalogo.h"

#define SPP_MAX       5
#define SPP_ESPERA_MS 350u
#define SPP_MIN_CP    2       // codepoints antes de perguntar
#define SPP_FALHOU    (-2)

typedef struct {
  long tmdb;
  char nome[96];
  char foto[200];          // w185 do TMDB, ou ""
  char conhecido[200];     // "Duna · Wolverine · O Grande Truque"
  long tituloTmdb;         // o primeiro titulo conhecido: e por ele que a
  char tituloTipo[8];      // filmografia abre ("movie" / "tv")
  struct { char nome[96], poster[64]; } filmes[3];   // os titulos de `conhecido`; caminho do TMDB
} SpotPessoa;

// TITULOS DO TMDB PARA A MESMA BUSCA. Nao viram resultado sozinhos: dizem quais
// dos resultados dos addons sao obras conhecidas (votos, popularidade) e qual e a
// arte certa de cada uma. "silo" tem dez titulos de nome igual; um tem 3.018
// votos e os outros, de 0 a 10.
#define SPT_MAX 40
typedef struct {
  long  tmdb;
  int   serie, ano, votos, nota;     // nota x10; ano 0 = sem data
  float pop;
  char  nomeN[120], origN[120];      // normalizados: idioma do app e original
  char  poster[64], fundo[64];       // caminhos ("/abc.jpg") ou ""
} SpotTitulo;
int  spottitulo_extrair(const char *json, int serie, SpotTitulo *out, int max);
// -1 enquanto pendente (ou falhou), senao quantos.
int  spottitulo_n(const char *termo);
// O titulo do TMDB que e `ci`: mesmo id, ou mesmo nome e tipo com ano a no maximo
// um de distancia. Sem ano no resultado, so casa sem homonimo
// ou com um que tenha 20 vezes mais votos que os outros somados.
int  spottitulo_casa(const SpotTitulo *v, int n, const CatItem *ci);
// Copia a lista do termo (para pontuar varios sem tomar a trava a cada um).
int  spottitulo_lista(const char *termo, SpotTitulo *out, int max);
// Placar 0..1000 de `ci` para o termo ja normalizado. `t` = o casado ou NULL.
int  spottitulo_placar(const char *alvo, const CatItem *ci, const SpotTitulo *t, int daPessoa);
// 100 igual, 90 igual sem artigo, 80 comeca, 70, 60 palavra no meio, 40, 0.
int  spottitulo_nome(const char *t, const char *alvo);

// Le a resposta de /search/person. Pura (testes). So entra quem tem id e um
// titulo conhecido com id (sem ele nao ha pagina onde abrir a filmografia).
int  spotpessoa_extrair(const char *json, SpotPessoa *out, int max);

// O texto do campo mudou (ou nao): `agora` em ms. Barato, chamar a cada
// remontagem.
void spotpessoa_pedir(const char *termo, unsigned agora);
// Dispara o pedido quando o texto assentou. Chamar a cada quadro.
void spotpessoa_atualizar(unsigned agora);
// Quantas pessoas ha para `termo`, -1 enquanto pendente ou SPP_FALHOU.
// Uma falha vale apenas ate mudar o termo normalizado, inclusive ao limpar.
int  spotpessoa_n(const char *termo);
// 1 = ha chave e a resposta de `termo` ainda nao veio nem falhou: vale esperar.
int  spotpessoa_vem(const char *termo);
int  spotpessoa_item(const char *termo, int i, SpotPessoa *out);
// Muda quando chega resposta nova: o Spotlight remonta.
unsigned spotpessoa_geracao(void);

// Testes: troca o download (recebe a URL pronta) e conta os pedidos que
// sairam. Com `baixar` definido a chave vazia vira "TESTE".
void spotpessoa_teste(char *(*baixar)(const char *url));
int  spotpessoa_disparos(void);
#endif
