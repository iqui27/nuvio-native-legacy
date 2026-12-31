#ifndef NV_PONTOLEG_H
#define NV_PONTOLEG_H
#include "autosync.h"
/* O PONTO PELA LEGENDA. Na troca de fonte, acha no video novo a mesma fala em
 * que a pessoa estava no antigo, comparando so o RITMO das falas (autosync.h):
 * as palavras nao contam, entao os idiomas podem ser diferentes.
 * Puro: sem rede, sem SDL, sem estado global. Rode num worker. Ainda nao esta
 * ligado ao player. Errar a cena e pior que nao achar: na duvida, recusa. */
#define PONTOLEG_RECUO 2.0 /* s: a volta comeca antes da fala */
typedef enum {
  PONTOLEG_OK,
  PONTOLEG_INVALIDO,      /* ponto, duracao ou prazo sem sentido */
  PONTOLEG_SEM_LINHA,     /* falta linha, ou ela e parcial, forced ou letreiro */
  PONTOLEG_POUCAS_FALAS,  /* menos de 20 falas ou 60 s em volta do ponto */
  PONTOLEG_SEM_CASAMENTO, /* o ritmo nao apareceu na fonte nova */
  PONTOLEG_INCERTO,       /* apareceu, mas nao se sustenta no ponto */
  PONTOLEG_LONGE,         /* a diferenca de duracao nao explica o salto */
  PONTOLEG_CANCELADO,
  PONTOLEG_PRAZO,
  PONTOLEG_MEMORIA
} PontoLegMotivo;
typedef struct {
  /* Linhas inteiras, da mesma sessao; nao sao alteradas nem retidas. */
  const LegendaDocumento *antiga, *nova;
  double ponto;                 /* s, no tempo da linha antiga */
  double durAntiga, durNova;    /* s, as reais dos dois videos */
  int orcamentoMs;              /* teto da conta inteira; 0 = 4000 */
  AutoSyncCancelar cancelar;
  void *usuario;
} PontoLegPedido;
typedef struct {
  int aceito;
  PontoLegMotivo motivo;
  double ponto;      /* s na fonte nova: a mesma cena */
  double destino;    /* ponto - PONTOLEG_RECUO, nunca abaixo de 0: onde buscar */
  int emenda;        /* 1 = o ponto cai num corte: volta para as falas antes dele */
  int trecho;        /* 1 em volta, 2 antes, 3 depois, 4 = 2 e 3 juntos */
  int falas;         /* falas da linha antiga no trecho usado */
  double confianca, cobertura;
  AutoSyncMotivo motor; /* ultima resposta do alinhador, para o registro */
  int tempoMs;
} PontoLegResultado;
PontoLegResultado pontoleg_achar(const PontoLegPedido *pedido);
const char *pontoleg_motivo(PontoLegMotivo motivo); /* estavel, para o registro */
#endif
