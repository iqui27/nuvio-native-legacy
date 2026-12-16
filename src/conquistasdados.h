// Dados das Conquistas (2.1): o que a tela le e escreve. Ver conquistas.h.
//
// LOCAL de verdade: o estado por conta e perfil (conquistas-<conta>-p<N>.txt, regra em
// conquistasregra.h). O resto sao FONTES QUE PRECISAM DO NOSSO SERVIDOR: cada
// funcao abaixo devolve "nada" hoje e a tela mostra o vazio honesto. Quando o
// servidor existir, so o corpo de cada uma muda — a tela ja pergunta por elas.
// Nenhuma faz rede aqui, e nenhuma guarda token ou URL.
#ifndef NV_CONQUISTASDADOS_H
#define NV_CONQUISTASDADOS_H
#include "conquistasregra.h"

// Estado da conta e perfil ativos. Arquivos antigos sem conta sao ignorados.
// Arquivo ausente ou ruim = estado vazio.
void cqd_carregar(CqEstado *s);
// Grava o estado do perfil ativo (atomico). 1 se gravou.
int  cqd_gravar(const CqEstado *s);
// Reconta o catalogo local do Oscar pelo historico e progresso do perfil. Sem rede.
void cqd_atualizar_local(void);
// Player confirmou um filme: baseline silencioso e conclusao nova com aviso.
// Chamar ANTES de substituir a posicao de retomada desta sessao.
void cqd_concluir_local(const char *id);

// Fotografa o contexto no fio principal. O worker usa apenas essa copia e o
// disco. Quem criou a copia libera com free() depois do join.
typedef struct CqdLocal CqdLocal;
CqdLocal *cqd_local_fotografar(const char *id);
void cqd_local_atualizar(const CqdLocal *local);
int cqd_local_ativo(const CqdLocal *local);

// ---- Fonte: nosso servidor (ambar). Hoje nenhuma entrega nada.
// Raridade anonima de um emblema, em partes de mil; -1 = nao se sabe.
int  cqd_raridade(const char *chave);

// "Seu mapa de descobertas": 11 decadas (1920..2020), paises e idiomas
// calculados pelo Diario + catalogo + farolficha, mesclados com /v1/conquistas.
#include <stddef.h>
#define CQD_DECADA_INI 1920
#define CQD_DECADAS    11
typedef struct {
  int ok;                            // 0 = sem dados
  unsigned char decada[11];          // 1 = viu algum filme da decada (1920..2020)
  int decadaQtd[11];                 // filmes vistos na decada
  char decadaEx[11][2][64];          // ate 2 titulos exemplo por decada
  int decadas, paises, idiomas;
} CqMapa;
void cqd_mapa(CqMapa *m);

// "Amigos nesta trilha": quantos amigos mostram esta trilha e seus nomes. 0 = nenhum.
int  cqd_amigos_na_trilha(const char *chave);
int  cqd_amigos_na_trilha_nomes(const char *chave, char *dst, size_t tam);

// Comunidade (8I) e temporada (8J): contagem de emblemas que o servidor reconhece.
int  cqd_comunidade(void);
int  cqd_temporada(void);

// Busca assincrona nao-bloqueante de GET /v1/conquistas (seguro sem NV_REC_URL).
void cqd_sincronizar_servidor(void);

// Sugestao baseada no Diario: ate `max` trilhas/sagas nao iniciadas.
typedef struct {
  int  tipo;         // CACA_TRILHA ou CACA_SAGA
  long alvo;         // TMDB id quando saga
  char lista[64];    // id da trilha
  char chave[88];    // "trilha:..." ou "saga:..."
  char nome[96];
  char lema[64];
  int  vistos;
  int  total;
  int  familia;      // CQ_FAM_PREMIO ou CQ_FAM_TRILHA
} CqSugestao;
int  cqd_sugestoes_diario(CqSugestao *dst, int max);

#endif
