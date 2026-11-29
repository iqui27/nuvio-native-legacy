// NUVIO SENSE — MOTOR DE INTENCOES, GENERATIVE UI E ACOES REVERSIVEIS (Onda 2).
//
// Recebe uma frase (voz, teclado ou chip), consulta POST /v1/farol/assistente
// quando houver consentimento (FAROL_CONSENT_SIM), rede e perfil elegivel, ou
// resolve deterministica e localmente usando o catalogo vivo da TV e a base de
// conhecimento do Nuvio.
//
// EXECUCAO NO FIO PRINCIPAL + DESFAZER EM 1 CLIQUE:
//   - Pedidos mutaveis (criar lista/categoria, criar lembrete, criar fileira na
//     Home, mudar ajuste) sao executados automaticamente na transicao para
//     SENSE_EST_PRONTO dentro de senseacao_estado() no fio principal, nunca em
//     fio de rede.
//   - Cada acao guarda retrato exato para Desfazer em 1 clique via
//     senseacao_desfazer().
//   - Sem armazenamento por thread; zero logs de frase, titulo, perfil, URL ou token.
#ifndef NV_SENSEACAO_H
#define NV_SENSEACAO_H

#include <stddef.h>
#include <stdint.h>

#define SENSE_BLOCOS_MAX    4
#define SENSE_FATOS_MAX     6
#define SENSE_TITULOS_MAX   6
#define SENSE_SUGESTOES_MAX 4
#define SENSE_FRASE_MAX   240

typedef enum {
  SENSE_EST_LIVRE = 0,
  SENSE_EST_PENSANDO,
  SENSE_EST_PRONTO,
  SENSE_EST_ERRO
} SenseEstado;

typedef enum {
  SENSE_B_TEXTO = 0,
  SENSE_B_FICHA,
  SENSE_B_TITULOS,
  SENSE_B_COMPARAR,
  SENSE_B_ACAO
} SenseBlocoTipo;

typedef enum {
  SENSE_AC_NENHUMA = 0,
  SENSE_AC_CRIAR_LISTA,
  SENSE_AC_CRIAR_LEMBRETE,
  SENSE_AC_CRIAR_FILEIRA,
  SENSE_AC_MUDAR_AJUSTE,
  SENSE_AC_ABRIR_TELA,
  SENSE_AC_DIAGNOSTICAR
} SenseAcaoTipo;

typedef struct {
  char imdb[64];
  char tipo[8];
  char titulo[160];
  char ano[12];
  char nota[16];
  char poster[512];
  char backdrop[512];
  char sinopse[320];
  char motivo[160];
  int  catIndice;
} SenseTitulo;

typedef struct {
  SenseBlocoTipo tipo;
  char cabecalho[96];
  char corpo[640];
  int  nFatos;
  char fatos[SENSE_FATOS_MAX][2][96];
  int  nTitulos;
  SenseTitulo titulos[SENSE_TITULOS_MAX];
  SenseAcaoTipo acaoTipo;
  char acaoAlvo[128];
  char acaoChave[64];
  char acaoValor[64];
  int  acaoExecutada;
  int  acaoDesfeita;
  int  acaoBloqueada;
  char acaoResumo[160];
  char acaoUndoId[64];
} SenseBloco;

typedef struct {
  uint64_t   geracao;
  char       intencao[32];
  char       fala[280];
  int        usouServidor;
  int        nBlocos;
  SenseBloco blocos[SENSE_BLOCOS_MAX];
  int        nSugestoes;
  char       sugestoes[SENSE_SUGESTOES_MAX][80];
  int        temUndo;
  int        undoDisponivel;
  int        undoDesfeito;
  char       undoResumo[160];
} SenseResposta;

void        senseacao_iniciar(void);
void        senseacao_encerrar(void);
void        senseacao_cancelar(void);
void        senseacao_limpar(void);

uint64_t    senseacao_pedir(const char *frase);
void        senseacao_resolver_local(const char *frase, SenseResposta *out);
SenseEstado senseacao_estado(SenseResposta *out);

int         senseacao_executar_acao(SenseResposta *resp);
int         senseacao_desfazer(void);
int         senseacao_consumir_navegacao(char *destinoOut, size_t cap);
int         senseacao_titulos_ctx(SenseTitulo *out, int max);

// Gancho de parse do JSON retornado por /v1/farol/assistente (exposto p/ teste).
int         senseacao_parsear_resposta(const char *json, size_t len, SenseResposta *out);

// Gancho deterministico para testes sem esperar worker/rede (-1 = real).
void        senseacao_teste_rede_desligada(int off);
void        senseacao_teste_relogio(long long (*fn)(void));

#endif
