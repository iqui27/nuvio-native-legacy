// The regular episodes of a /meta body, as simkleps.h wants them. Shared by the
// show page's marks (simklvisto.c) and the Continue watching card (simklprox.c),
// so both read a list the same way.
#ifndef NV_SIMKLLISTA_H
#define NV_SIMKLLISTA_H
#include "simkleps.h"
#include <stddef.h>

// Rows with their texts in one block, so a page's list costs ~100 KB and not
// the ~1 MB of a long show's /meta body.
typedef struct { SimklepsLinha *l; int n; char *texto; } SimklLista;

// In season and episode order, without specials or repeats. Returns the rows;
// 0 leaves `x` empty. `x` is overwritten, not freed.
int simkllista_ler(const char *corpo, SimklLista *x);
void simkllista_liberar(SimklLista *x);

// The picture `corpo` has for one episode. 0 and "" when it has none, or one
// that does not fit.
int simkllista_foto(const char *corpo, int t, int e, char *foto, size_t tam);

#endif
