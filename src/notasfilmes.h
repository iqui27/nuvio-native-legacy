// AS NOTAS DOS FILMES: textos curtos, escritos a partir de uma fonte e aprovados
// um a um pelo dono (tools/notas-filmes.json guarda a fonte e a revisao dela).
// Em portugues e ingles; os outros idiomas leem o ingles. Sem nota aprovada, 0:
// a linha nao aparece na tela, nunca um texto inventado.
#ifndef NV_NOTASFILMES_H
#define NV_NOTASFILMES_H
enum { NOTA_ANTES = 0, NOTA_OLHE, NOTA_OUCA, NOTA_CURIOSIDADE, NOTA_N };
const char *nota_filme(const char *imdb, int campo);
int nota_filme_tem(const char *imdb);
// Uma frase sobre a decada (1920..2020), ou 0.
const char *nota_decada(int ano);
#endif
