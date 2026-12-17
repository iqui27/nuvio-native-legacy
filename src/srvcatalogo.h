#ifndef SRVCATALOGO_H
#define SRVCATALOGO_H

#include "catalogo.h"

// Compacta em `items` so os titulos que ainda nao estao no catalogo global,
// removendo duplicatas exatas de IMDb e preservando a primeira ocorrencia.
// Devolve a nova contagem. Sem memoria para os indices temporarios, usa o
// percurso linear anterior com a mesma saida.
int srvcatalogo_compactar_novos(CatItem *items, int n);

// Variante da mescla da Biblioteca: ignora grupos/listas/entradas sem IMDb,
// propaga retomada/progresso mais novos para titulos ja catalogados e devolve
// a contagem compactada dos titulos novos. Mesma saida do percurso linear.
int srvcatalogo_mesclar_biblioteca(CatItem *items, int n);

#endif
