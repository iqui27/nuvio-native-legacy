// WHICH TITLES SIMKL SAYS WERE WATCHED, from the library in memory: for the
// Watched tab, and for cat_visto when the app has no answer of its own. Nothing
// is written into the app's history: what leaves Simkl leaves here too.
//
// A film is watched when it is completed. A show, when every episode that is out
// was watched, in all its seasons. An anime has one Simkl entry per season and
// one card here, so its entries are read together, by IMDb id: a later season
// that is out and was not watched counts, planned or only linked (simklnova.h), and
// under another IMDb id, or none, when the two share TMDB's.
// Its films, OVAs and specials do not, unless they are all there is.
#ifndef NV_SIMKLTIT_H
#define NV_SIMKLTIT_H
#include "catalogo.h"
#include "simklnova.h"

typedef struct {
  char imdb[24], titulo[160], ano[12];
  int serie;
  int comSerie;         // a film: the library has a show under the same id
  int visto;
  long long quandoMs;   // when it was last watched
  long long faltaMs;    // a show: when an episode not watched came out. 0 = none, or no date
  long long gestoMs;    // when it was last marked in the app, watched or not. 0 = never
} SimklTitulo;

// For simkl.c (SimklTitulos in simkl.h). simkltit_montar runs off the drawing
// thread: `lib` is the body of the library, `prox` the next seasons known. NULL =
// out of memory. simkltit_publicar takes the list; NULL = no library.
void *simkltit_montar(const char *lib, const SimklNova *prox, int nProx);
void simkltit_publicar(void *lista);

// The watched titles, by IMDb id and then films first. The caller frees.
SimklTitulo *simkltit_vistos(int *n);
// Moves when the list changes.
unsigned simkltit_revisao(void);

// For cat_historico_reserva: the state (-1, 0, 1) once Simkl is heard too. A show
// marked watched before an episode not watched came out is -1: not all, not none.
// `proprio` is the app's own and `*ms` its date, 0 = none; `*ms` becomes Simkl's
// when that is the answer. O(log n): every card asks, every frame.
int simkltit_estado(const char *imdb, const char *tipo, int proprio, long long *ms);

// 1 = watched for Simkl and being watched again: a rewatch was started
// (rewatch.h), or something was stopped halfway since. The position the app keeps
// of the last episode is not that.
int simkltit_revendo(const CatItem *ci);
#endif
