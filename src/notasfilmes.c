#include "notasfilmes.h"
#include "ajustes.h"
#include "idiomacod.h"
#include <stdlib.h>
#include <string.h>

typedef struct { const char *imdb; const char *t[NOTA_N][2]; } NotaFilme;   // [campo][0 pt, 1 en]
typedef struct { int ano; const char *t[2]; } NotaDecada;
#include "notasfilmes_dados.inc"

static int emIngles(void) {
  int i = ajustes_idioma();
  return i != IDIOMA_PT && i != IDIOMA_PTPT;
}
static int cmp(const void *k, const void *v) { return strcmp(k, ((const NotaFilme *)v)->imdb); }
static const NotaFilme *achar(const char *imdb) {
  return imdb && imdb[0] ? bsearch(imdb, NOTAS, sizeof NOTAS / sizeof *NOTAS, sizeof *NOTAS, cmp) : NULL;
}

const char *nota_filme(const char *imdb, int campo) {
  const NotaFilme *n = campo >= 0 && campo < NOTA_N ? achar(imdb) : NULL;
  return n ? n->t[campo][emIngles()] : NULL;
}
int nota_filme_tem(const char *imdb) { return achar(imdb) != NULL; }
const char *nota_decada(int ano) {
  for (size_t i = 0; i < sizeof DECADAS / sizeof *DECADAS; i++)
    if (DECADAS[i].ano == ano - ano % 10) return DECADAS[i].t[emIngles()];
  return NULL;
}
