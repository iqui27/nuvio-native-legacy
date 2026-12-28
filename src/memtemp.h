// Rascunho de funcao no heap, solto sozinho em qualquer saida do bloco.
//
// Os rascunhos grandes (24 a 40 CatItem, ~18 KB cada) eram `static` porque nao
// cabem na pilha de um fio. No .wgt isso e memoria do modulo desde o arranque,
// mesmo com a funcao parada: em 2.1 a soma passou dos 160 MiB que as TVs de
// 1 GB recebem (#205) e o pacote deixou de linkar. Com NV_TEMP o buffer existe
// so enquanto a funcao roda:
//
//   CatItem *lote NV_TEMP = malloc(sizeof *lote * CONT_MAX);
//   if (!lote) return 0;
//
// Declarar SEMPRE com valor inicial (malloc ou NULL). `return`, `goto` para fora
// do bloco, `break` e `continue` soltam o buffer; nao chamar free() nele.
#ifndef NV_MEMTEMP_H
#define NV_MEMTEMP_H
#include <stdlib.h>
#include <string.h>
static inline void nv_temp_soltar(void *var) {
  void *p;
  memcpy(&p, var, sizeof p);
  free(p);
}
#define NV_TEMP __attribute__((cleanup(nv_temp_soltar)))
#endif
