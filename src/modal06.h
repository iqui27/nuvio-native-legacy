/* Fluxo 06 (B4-09, B4-10, B4-11): maquina de estados de compartilhar e excluir
 * lista no controle remoto. C99 puro, 0 SDL. */
#ifndef NV_MODAL06_H
#define NV_MODAL06_H

#include "f06_mov.h"

typedef enum { PRIVADA06, PUBLICA06, EXCLUIR06 } Tela06;
typedef enum { ESQ06, DIR06, OK06, SOLTO06, VOLTAR06 } Tecla06;
typedef enum { SEM06, PUBLICAR06, RESTRINGIR06, APAGAR06, RETORNAR06, VIZINHO06 } Acao06;

typedef struct {
    uint64_t perfil, lista, pedido;
} Chave06;

typedef struct {
    Tela06 tela;
    int reduzido, secundario, travado, saindo, erro;
    uint32_t inicio;
    Faixa06 cartao, veu, conteudo;
    Acao06 pendente;
    Chave06 chave;
} Modal06;

typedef struct {
    int x, y, w, h, qr;
    float alpha, escala, veu, conteudo;
} Pose06;

/* Uma instancia por abertura. O roteador retem o pedido ate reconciliar o cache. */
Modal06 abrir06(Tela06 tela, uint64_t perfil, uint64_t lista, uint32_t ms,
                int reduzido, int ok_pressionado);
Pose06 pose06(const Modal06 *m, uint32_t ms, int url_valida);
Acao06 tecla06(Modal06 *m, Tecla06 tecla, uint32_t ms, int repeticao,
               int pode_editar, uint64_t pedido);
Acao06 concluir06(Modal06 *m, Chave06 chave, Acao06 operacao, int sucesso, uint32_t ms);

/* 1 quando a saida terminou por completo (saindo && alpha == 0 && veu == 0). */
int terminou06(const Modal06 *m, uint32_t ms);

/* Foco vizinho apos exclusao (VIZINHO06): dado o indice removido e a quantidade
 * restante na grade, devolve o mesmo indice se ainda existe, senao o anterior,
 * ou -1 quando a grade ficou vazia (focar a acao do vazio). */
int vizinho06(int pos_removida, int total_restante);

#endif
