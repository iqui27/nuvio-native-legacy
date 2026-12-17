#ifndef SRVCATALOGO_H
#define SRVCATALOGO_H

#include "catalogo.h"

// Compacta em `items` so os titulos que ainda nao estao no catalogo global,
// removendo duplicatas exatas de IMDb e preservando a primeira ocorrencia.
// Devolve a nova contagem. Sem memoria para os indices temporarios, usa o
// percurso linear anterior com a mesma saida.
int srvcatalogo_compactar_novos(CatItem *items, int n);

#endif
