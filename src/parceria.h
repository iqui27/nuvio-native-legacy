// PARCERIAS da pessoa (Cinema B, CS-05 e CS-11): quem mais aparece no elenco dos
// titulos dela. Le o elenco dos mais votados no TMDB, uma vez por pessoa, quando a
// aba Sobre abre. Nada fica em disco.
#ifndef NV_PARCERIA_H
#define NV_PARCERIA_H
#include "filmomodelo.h"
#define PAR_MAX  12
#define PAR_TITS 24
typedef struct { long id; int n; char nome[80], foto[160]; long tmdb[PAR_TITS]; unsigned char tv[PAR_TITS]; } Parceiro;
void parceria_pedir(long pessoa, const FmCredito *c, int n);   // nao bloqueia; repetir e de graca, e refaz o que ficou sem resposta
int  parceria_n(void);
int  parceria_ler(int i, Parceiro *out);
#ifdef NV_SHOT_HOOKS
void parceria_shot(long pessoa, const Parceiro *p, int n);
#endif
#endif
