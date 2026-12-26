// CINEMA B (Fluxo 02, cinema-b.md · Artes): os fundos das secoes que nao tem
// imagem propria (Avaliacoes, Sobre, Elenco, Resenhas, Citacoes, Detalhes).
//
// A REGRA (dono, 16/12/2026): "os fundos seguintes da mesma lista do Trocar
// arte, na ordem, sem repetir e pulando os que trazem texto. Sem fundos
// bastantes, repete a do Hero." A lista e a do /images do TMDB que o
// trocaarte.c monta; aqui so os backdrops SEM idioma (iso_639_1 nulo = sem
// texto), na ordem de voto, em w1280 (o tamanho do card do trocaarte).
//
// "SEM REPETIR" e pela IMAGEM, nao pelo nome: o TMDB guarda a mesma foto em
// uploads diferentes, e a arte do hero costuma ser uma delas com outro nome.
// Cada candidata vem em miniatura w92; a que correlaciona com a arte do hero
// ou com uma ja aceita em CBARTES_PARECIDA ou mais (com busca de recorte e
// zoom) fica fora.
//
// Um fio por titulo aberto; o resultado de um titulo anterior e descartado
// pela geracao. Nada fica em disco.
#ifndef NV_CBARTES_H
#define NV_CBARTES_H
#include "catalogo.h"

#define CBARTES_MAX 12
#define CBARTES_PARECIDA 0.85f
// Pede os fundos de `item` (nao bloqueia). `hero` = a arte do hero agora (as
// iguais a ela ficam fora; NULL = sem comparar). Mesmo titulo de novo: nada.
void cbartes_pedir(const CatItem *item, const char *hero);
// Quantos fundos sem texto chegaram (0 enquanto busca ou sem TMDB).
int cbartes_n(void);
// O fundo `i` (URL completa) ou NULL.
const char *cbartes_url(int i);
// 1 enquanto o pedido do titulo atual ainda nao respondeu.
int cbartes_buscando(void);
#ifdef NV_SHOT_HOOKS
// Capturas: publica `n` fundos para `item` sem rede (o pedir seguinte do mesmo
// titulo nao refaz).
void cbartes_shot(const CatItem *item, const char *const *urls, int n);
#endif
#endif
