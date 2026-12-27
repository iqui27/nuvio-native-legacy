// O FIO: por que ESTE titulo. O que a pessoa ja viu (ate dois titulos, com a nota dela) e a
// pessoa, o tema ou o genero que os liga ao titulo em foco. So com prova: sem um titulo
// visto por tras nao ha fio, e o Sense nao inventa motivo.
#ifndef NV_FAROLFIO_H
#define NV_FAROLFIO_H
#include "catalogo.h"
#include "farolficha.h"
enum { FFIO_NADA = 0, FFIO_PESSOA, FFIO_TEMA, FFIO_GENERO };
typedef struct { FarolFicha ficha; int nota10, terminou; long long quando; } FarolFioVisto;
typedef struct { char imdb[64], titulo[160], poster[512]; int nota10, terminou; } FarolFioProva;
typedef struct { int nEv; FarolFioProva ev[2]; int liga; char quem[80], foto[512]; } FarolFio;
// A REGRA, pura: o elo mais forte entre `alvo` e os vistos. Pessoa vale 3, tema 2, genero 1;
// dois titulos valem mais que um, e um genero so vale com dois. Nota abaixo de 7 nao e prova.
// Escreve os indices em `ev` e o id do elo; devolve FFIO_*.
int farolfio_ligar(const FarolFicha *alvo, const FarolFioVisto *v, int n, int ev[2], int *nEv, int32_t *id);
// No fio principal (le o catalogo e o Diario; guarda os vistos ate eles mudarem).
int farolfio_de(int perfil, const CatItem *ci, FarolFio *out);
#endif
