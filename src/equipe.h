// EQUIPE do titulo por grupo, com foto (Cinema B, CB-30/31: a lista de Elenco e
// equipe). A ficha so guarda nomes; aqui vem /tv/<id>/aggregate_credits ou
// /movie/<id>/credits, uma vez por titulo aberto. Nada fica em disco.
#ifndef NV_EQUIPE_H
#define NV_EQUIPE_H
#include "catalogo.h"
enum { EQ_DIRECAO = 0, EQ_ROTEIRO, EQ_PRODUCAO, EQ_MUSICA, EQ_N };
#define EQ_MAX 40
typedef struct { long id; int eps; char nome[80], foto[160], funcao[48]; } EquipePessoa;
void equipe_pedir(const CatItem *item);           // nao bloqueia; repetir e de graca, e refaz o que ficou sem resposta
int  equipe_n(int grupo);
int  equipe_pessoa(int grupo, int i, EquipePessoa *out);
#ifdef NV_SHOT_HOOKS
void equipe_shot(const CatItem *item, const char *json);
#endif
#endif
