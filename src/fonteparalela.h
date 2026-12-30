// CONFERIR VARIAS FONTES AO MESMO TEMPO (2.0.2, ligado de fabrica, so para fontes ja prontas no debrid).
//
// A verificacao do automatico e em SERIE de proposito (issue #130, fonteauto.h):
// conferir uma fonte de debrid faz o servico adicionar o arquivo ao painel, e
// uma por vez e o que garante que so a fonte que vai tocar vira arquivo. Com
// "Conferir varias fontes ao mesmo tempo" (ligado) so as que ja estao em cache no
// debrid — conferir uma delas nao baixa nada — saem da serie por velocidade: as
// primeiras `k` da fila (todas em cache) sao conferidas JUNTAS, e a escolhida e a primeira que
// serve NA ORDEM DA FILA — a resposta mais rapida de uma fonte pior nunca passa
// na frente de uma melhor que ainda esta conferindo. Isto so muda quanto se
// espera, e nunca a qualidade escolhida.
//
// Sem rede e sem a lista de streams: quem confere e o callback (o mesmo
// FonteVerificar de fonteauto.h, que aqui roda em varios fios e tem de ser seguro
// para isso).
#ifndef NV_FONTEPARALELA_H
#define NV_FONTEPARALELA_H
#include "fonteauto.h"

#define FONTEPARALELA_MAX 4

// Confere fila[0..k-1] em paralelo (k limitado a n e a FONTEPARALELA_MAX) e
// devolve o primeiro, na ordem da fila, que serve — assim que ele e conhecido,
// sem esperar as que vem depois dele —, ou -1 se nenhuma das k serve.
// falhou(), se nao NULL, e chamada (num fio da conferencia) para cada uma que
// nao serviu. Fios que ainda conferem quando a funcao volta terminam sozinhos.
// *tocadas (se nao NULL) recebe quantas conferencias comecaram.
// `prazoMs` > 0 trata o que nao respondeu ate la como "nao serviu".
int fonteparalela(const int *fila, int n, int k, FonteVerificar verificar,
                  FonteFalhou falhou, void *u, int *tocadas, unsigned prazoMs);

// A MESMA, para quando `u` tem de viver ate o ULTIMO fio terminar. Os fios que
// ainda conferem quando a funcao volta continuam usando `u`; com `u` na pilha de
// quem chamou, eles liam e escreviam num quadro ja desfeito (o ASAN pegou no
// Mac: SEGV em verificarOuParar lendo a Conferencia de stream_primeira_boa,
// cujo fio ja tinha acabado). soltarU(u), se nao NULL, e chamada UMA vez, no
// fio que soltar a ultima referencia, depois que nenhum fio usa mais `u`.
int fonteparalela_soltando(const int *fila, int n, int k, FonteVerificar verificar,
                           FonteFalhou falhou, void *u, int *tocadas, unsigned prazoMs,
                           void (*soltarU)(void *u));

// A MESMA, com PRIORIDADE VIVA na varredura: a cada rodada de decisao o scan
// pergunta a prio(prioU, k) a ordem de preferencia das posicoes (permutacao de
// 0..k-1; NULL = a ordem da fila, com a varredura de sempre). Quando ha ordem,
// ela rege a preferencia ENTRE AS QUE JA SERVEM — e nunca a espera: vence a
// primeira que serve na ordem informada no momento em que existir uma, e uma
// pendente promovida jamais segura a decisao (senao a recomendacao estaria
// acrescentando espera a uma decisao local que ja era possivel). A resposta
// do worker de IA que chega no meio da corrida passa a valer na mesma hora,
// sem nenhum fio a mais e sem esperar nada alem do que a corrida sempre
// esperou. O retorno da prio tem de valer ate a chamada seguinte.
// *pinPos (saida, se nao NULL): posicao que mantem a SEMANTICA LOCAL de
// preferencia explicita do usuario (a preferida pregada) — se estiver
// verificando, a decisao espera por ela como a corrida sempre esperou pela
// primeira da fila; servindo, vence; falhando, o resto segue a ordem
// informada. -1 = nenhuma. Sem isso, a ordem do worker rege so a preferencia
// entre as que ja servem.
typedef const int *(*FontePrio)(void *u, int k, int *pinPos);
int fonteparalela_soltando_prio(const int *fila, int n, int k, FonteVerificar verificar,
                                FonteFalhou falhou, void *u, int *tocadas, unsigned prazoMs,
                                void (*soltarU)(void *u), FontePrio prio, void *prioU);

// Estado no instante da decisão. Bit q = posição q da fila, não índice da
// lista. Pendências e timeout não contam como reprovação. Sem vencedor,
// a foto fica vazia. Os fios que terminam depois não a modificam.
typedef struct { unsigned servem, falharam; } FonteParalelaFoto;
int fonteparalela_soltando_prio_foto(const int *fila, int n, int k, FonteVerificar verificar,
                                FonteFalhou falhou, void *u, int *tocadas, unsigned prazoMs,
                                void (*soltarU)(void *u), FontePrio prio, void *prioU,
                                FonteParalelaFoto *foto);

// Quantas das primeiras da fila entram na conferencia conjunta: o PREFIXO de
// fila[] (ate `max`) em que pronta(fila[i]) e verdadeiro — fontes ja em cache no
// debrid. A primeira que nao esta pronta corta a corrida: dai em diante tudo e
// conferido em serie, uma por vez (#130), e nenhum download extra comeca.
int fonteparalela_prefixo(const int *fila, int n, int max, int (*pronta)(int i, void *u), void *u);

#endif
