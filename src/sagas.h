// SAGAS DA BIBLIOTECA (prancha B1-06): de qual colecao do TMDB cada filme faz
// parte. A resposta sai de /movie/<id> (belongs_to_collection), fica guardada
// em disco e so e pedida para os titulos da aba Coleções, com ela aberta.
#ifndef NV_SAGAS_H
#define NV_SAGAS_H
#include "catalogo.h"
// Liga este modulo a Biblioteca. Chamar antes de biblioteca_iniciar; repetir
// nao custa nada.
void sagas_ligar(void);
// 1 = faz parte da saga (*id e nome), 0 = nao faz parte de nenhuma,
// -1 = ainda nao se sabe. Fio principal, so memoria.
int sagas_de(const CatItem *ci, long *id, char *nome, size_t n);
// Pede a rede o que ainda nao se sabe. Um fio, um titulo por vez.
void sagas_pedir(const CatItem *ci);
// Muda quando chega resposta nova, em lotes.
unsigned sagas_revisao(void);
// Abre a grade da saga (todos os filmes dela, pelo TMDB).
void sagas_abrir(long id, const char *nome);
// Le uma resposta de /movie/<id>. 1 = saga, 0 = sem saga, -1 = corpo ruim.
int sagas_ler(const char *json, long *id, char *nome, size_t n);
#endif
