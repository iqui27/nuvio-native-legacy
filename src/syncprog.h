// Progresso de reproducao <-> conta (sync_pull_watch_progress /
// sync_push_watch_progress). Separado de sync.c para ter teste sem subir o
// ciclo inteiro: as tres funcoes so dependem de sessao_rpc, progresso.c e do
// catalogo, e todas as tres sao dublaveis.
//
// Formato da RPC com a conta: content_id (titulo puro), content_type
// movie|series, video_id (id publicado do episodio quando disponivel; senao
// content_id:S:E no IMDb ou content_id:E em addons; content_id em filme),
//   season/episode (null em filme), position/duration em MS,
//   last_watched em ms, progress_key "tt123_s4e9" | "tt123".
// Era aqui que este app divergia (PLANO-PROGRESSO.md 1.1, 1.2, 1.7).
#include "vistoep.h"
#ifndef NV_SYNCPROG_H
#define NV_SYNCPROG_H
#include <stdint.h>

// FIO DE SYNC. Puxa as linhas do perfil ativo para uma caixa interna. Nao
// aplica nada: a aplicacao mexe em progresso.c e no catalogo, que sao do fio
// principal. Devolve quantas linhas vieram; -1 em erro de rede.
int  syncprog_puxar(void);
int syncprog_puxar_sessao(int perfil, uint64_t sessao);

// FIO DE SYNC. Empurra as linhas PENDENTES do perfil ativo. Vazio nunca vira
// push. Em 2xx, marca as chaves enviadas como empurradas. Devolve quantas
// mandou; -1 em erro.
int  syncprog_empurrar(void);
int syncprog_empurrar_sessao(int perfil, uint64_t sessao);

// FIO PRINCIPAL. Aplica a caixa puxada: prog_aplicar_remoto decide (pendente
// local vence; senao o mais novo), e o que ele aceitou vai para o item do
// catalogo quando o titulo esta la. Esvazia a caixa. Devolve quantas linhas o
// progresso aceitou; `casaram`, se nao NULL, recebe quantas dessas acharam
// item no catalogo.
int  syncprog_aplicar(int *casaram);

// Quantas linhas ha na caixa (para o resumo da tela de ajustes).
int  syncprog_puxadas(void);

// Esvazia a caixa sem aplicar (logout).
// Apaga uma entrada de progresso NA CONTA (sync_delete_watch_progress), pela
// chave de prog_chave. Ver a nota longa em syncprog.c.
typedef struct {
  uint64_t sessao; int perfil, autenticada; char usuario[80], jwt[3000];
} SyncProgRemocao;
int syncprog_remocao_capturar(SyncProgRemocao *);
int syncprog_remover_pedido(const SyncProgRemocao *, const char *chave);
int syncprog_remover_sessao(const char *chave, int perfil, uint64_t sessao, const char *usuario);
int  syncprog_remover(const char *chave);
void syncprog_esquecer(void);

#endif
