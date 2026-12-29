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
#include "sensepeca.h"

#define SENSE_BLOCOS_MAX    4
#define SENSE_FATOS_MAX     16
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
  SENSE_B_ACAO,
  SENSE_B_ESCOLHA5,
  SENSE_B_SOFA,
  SENSE_B_TV,
  SENSE_B_MIX,
  // Fluxo 04 Lote 5: blocos dedicados de pergunta guiada e diagnostico em cadeia.
  // A pergunta vem da escolha guiada (farolescolha.c); o diagnostico, das
  // leituras do player desta TV (senseacao_diag_amostrar).
  SENSE_B_PERGUNTA,
  SENSE_B_DIAG
} SenseBlocoTipo;

typedef enum {
  SENSE_AC_NENHUMA = 0,
  SENSE_AC_CRIAR_LISTA,
  SENSE_AC_CRIAR_LEMBRETE,
  SENSE_AC_CRIAR_FILEIRA,
  SENSE_AC_MUDAR_AJUSTE,
  SENSE_AC_ABRIR_TELA,
  SENSE_AC_DIAGNOSTICAR,
  SENSE_AC_RETOMAR_ADDON,
  SENSE_AC_AVALIAR_TV,
  SENSE_AC_CALIBRAR_CINCO,
  SENSE_AC_SOFA,
  SENSE_AC_FAMILIA,
  SENSE_AC_REGRAS,
  SENSE_AC_MIX
} SenseAcaoTipo;

typedef enum {
  SENSE_PED_NENHUM = 0,
  SENSE_PED_SAUDE,
  SENSE_PED_SAUDE_DEBRID,
  SENSE_PED_AVALIAR_TV,
  SENSE_PED_ESCOLHA5,
  SENSE_PED_SOFA,
  SENSE_PED_FAMILIA,
  SENSE_PED_REGRAS,
  SENSE_PED_MIX
} SensePedidoLocalTipo;

typedef struct {
  SensePedidoLocalTipo tipo;
  int                  arg;
  char                 chave[64];
  char                 frase[160];
} SensePedidoLocal;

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
  int  temporada;
  int  episodio;
  char epVid[64];
  char epNome[120];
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

typedef enum { SENSE_VAZIO_NENHUM = 0, SENSE_VAZIO_SEM_PAR, SENSE_VAZIO_NAO_SEI, SENSE_VAZIO_CARREGANDO, SENSE_VAZIO_PERFIL } SenseVazio;

typedef struct {
  uint64_t   geracao;
  int        vazio;            // SenseVazio: por que nao ha titulos (0 = ha resposta)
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
  // Series, pessoas e sagas (Fluxo 13, 18 e 19): com `peca.tipo` a Dock desenha a peca, e os blocos
  // acima trazem a mesma resposta para quem nao a desenha.
  PecaResposta peca;
} SenseResposta;

void        senseacao_iniciar(void);
void        senseacao_encerrar(void);
void        senseacao_cancelar(void);
void        senseacao_limpar(void);

uint64_t    senseacao_pedir(const char *frase);
// O mesmo pedido ja entendido: a pessoa escolhida em "Qual Chris?", outra ordem, a fileira do que esta
// na tela. `p->frase` e o que aparece no campo.
uint64_t    senseacao_pedir_peca(const PecaPedido *p);
// Voltar: poe de novo no ar uma peca que ja tinha chegado, sem consultar nada.
uint64_t    senseacao_repor_peca(const PecaResposta *p);
// 1 = o pedido em andamento procura uma peca; 2 = a peca ja esta pronta (nada saiu da TV).
// `out` recebe o que foi pedido.
int         senseacao_peca_pensando(PecaPedido *out);
// Janela de tempo informada nesta sessao (segundos; 0 = nenhuma ou invalida
// para o perfil/sessao atuais). So uma frase explicita a define (D8-13).
int  senseacao_janela_segundos(void);
void senseacao_janela_definir(int segundos);
uint64_t    senseacao_pedir_local(SensePedidoLocal pedido);
void        senseacao_resolver_local(const char *frase, SenseResposta *out);
SenseEstado senseacao_estado(SenseResposta *out);

int         senseacao_pagina_atual(void);
int         senseacao_pagina_total(void);
void        senseacao_saude_atualizar(void);   /* D8-09: refaz a lista apos Desfazer */
int         senseacao_pagina_mover(int delta);
int         senseacao_retomar_addon(const char *chave);

// Fluxo interativo "Escolha 5 para comecar" (Onda 3 B).
int         senseacao_escolha5_ativo(void);
int         senseacao_escolha5_contagem(void);
int         senseacao_escolha5_selecionado(const char *tipo, const char *imdb);
int         senseacao_escolha5_alternar(const char *tipo, const char *imdb);
int         senseacao_escolha5_concluir(void);
void        senseacao_escolha5_descartar(void);
// Guarda as marcas atuais como rascunho do perfil (antes de fechar).
void        senseacao_escolha5_guardar(void);
// O1-05: volta a resposta Pronta que antecedeu o pedido atual (mesmo perfil e
// sessao). 0 = nao ha resposta para voltar (o overlay fecha).
int         senseacao_voltar_resposta(void);

// Fluxo interativo "Quem esta no sofa?" e "Noite em familia" (Onda 3 C).
int         senseacao_sofa_ativo(void);
int         senseacao_sofa_slot_n(void);
int         senseacao_sofa_slot(int pos, int *indiceOut, char *nomeOut,
                                size_t cap, int *estadoOut, int *selOut);
int         senseacao_sofa_selecionado(int indice);
int         senseacao_sofa_contagem(void);
int         senseacao_sofa_alternar(int indice);
int         senseacao_sofa_combinar(void);
int         senseacao_sofa_encerrar(void);
void        senseacao_sofa_descartar(void);

// Avaliacao da TV e aplicacao/desfazer atomica de ajustes (Onda 3 E).
int         senseacao_tv_ativo(void);
int         senseacao_tv_aplicado(void);
int         senseacao_tv_proposta_n(void);
int         senseacao_tv_proposta_linha(int pos, char *dst, size_t cap);
int         senseacao_tv_linha_n(void);
int         senseacao_tv_linha(int pos, char *nomeOut, size_t nomeCap,
                               char *resOut, size_t resCap,
                               char *valOut, size_t valCap,
                               char *justOut, size_t justCap,
                               int *estadoOut);
int         senseacao_tv_aplicar(void);
int         senseacao_tv_desfazer_tudo(void);
void        senseacao_tv_descartar(void);

// Mixes reais (Onda 3 Lote F2).
int         senseacao_mix_ativo(void);
int         senseacao_mix_tipo(void);
int         senseacao_mix_fixado(void);
int         senseacao_mix_sortear_outro(void);
int         senseacao_mix_trocar_tipo(int mixTipo);
int         senseacao_mix_fixar_home(void);
int         senseacao_mix_desfazer_fixar(void);
int         senseacao_mix_revalidar_titulo(int slotIdx, int *catIdxOut,
                                           int *tempOut, int *epOut);
void        senseacao_mix_descartar(void);

int         senseacao_executar_acao(SenseResposta *resp);
int         senseacao_desfazer(void);
int         senseacao_consumir_navegacao(char *destinoOut, size_t cap);
int         senseacao_titulos_ctx(SenseTitulo *out, int max);

// Gancho de parse do JSON retornado por /v1/farol/assistente (exposto p/ teste).
int         senseacao_parsear_resposta(const char *json, size_t len, SenseResposta *out);

// Gancho deterministico para testes sem esperar worker/rede (-1 = real).
void        senseacao_teste_rede_desligada(int off);
void        senseacao_teste_relogio(long long (*fn)(void));

// Uma leitura do player por quadro (custa duas comparacoes fora do segundo
// cheio): alimenta o diagnostico da reproducao (O7-04..06). Fio principal.
void        senseacao_diag_amostrar(unsigned agoraMs);
// O3-03: liga/desliga o aviso de estreia da obra em cena. 1 = ficou ligado.
int         senseacao_avisar_titulo(void);

// O7: ha resposta da escolha guiada para desfazer com Voltar.
int senseacao_guiada_pode_voltar(void);
#endif
