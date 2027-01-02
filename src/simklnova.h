// THE NEXT SEASON OF A FINISHED ANIME ON CONTINUE WATCHING.
//
// Simkl keeps one entry per anime season, so a finished show says nothing about
// its next season: that is another entry, often one the account does not have.
// The page of the season watched last links to it ("relations" of /anime/{id}).
// Which row of the page's list it is, simklprox.c says, as for any anime's next
// episode: the row after the furthest watched one, when Simkl's title or date for
// that entry's first episode fits it. No fit, no card.
//
// Every kind of link counts, not only "sequel": Edgerunners II is an "other".
//
// The answers are kept here, "none yet" too, in one file for all profiles: they
// depend on what was watched and on the add-ons, both in the key. Not in
// simklprox.c's file: that one is small, and a library can have hundreds of these.
#ifndef NV_SIMKLNOVA_H
#define NV_SIMKLNOVA_H
#include "simklprox.h"

typedef enum { SIMKLNOVA_VISTA, SIMKLNOVA_QUER, SIMKLNOVA_OUTRA } SimklNovaEstado;   // completed; plan to watch; the rest

// An anime entry of the library, films left out.
typedef struct {
  long long simkl;
  char imdb[24];           // "" = none
  long tmdb;               // 0 = none
  char titulo[122];
  int ano, filme;
  int principal;           // a season (tv, ona), not an OVA or a special
  int extra;               // an OVA or a special, none of its watched episodes in a season
  SimklNovaEstado estado;
  unsigned visto;          // changes with what was watched of it
  long long vistoMs;       // when it was last watched
} SimklNovaItem;

typedef struct {
  char imdb[24];           // the show whose page opens: of its first finished season
  char titulo[122];
  int ano;
  long tmdb;
  long long vistoMs;       // when the show was last watched
  char tituloEp[122], data[40];   // Simkl's, of the new season's first episode
  long long estreiaMs;     // simklprox_estreia: the row uses the same
  long long quandoMs;      // its place in the row: out since the show was last watched, that date, else vistoMs
  SimklProx r;
} SimklNova;

// The cards, from the saved answers alone, by quandoMs, the latest first. Returns
// how many.
int simklnova_cartoes(const SimklNovaItem *itens, int n, SimklNova *v, int max);

// Gives arte_reserva_still their pictures, as simklprox_fotos: once, at launch,
// after it.
void simklnova_fotos(void);

typedef struct {
  void *ctx;
  // GET of a public Simkl path. NULL with *st 404 = it does not exist; any other
  // NULL = failed. The caller frees.
  char *(*pedir)(void *ctx, const char *caminho, int *st);
  // The watched episodes of these entries. -1 = failed.
  int (*vistos)(void *ctx, const long long *simkl, int n, SimklepsEp **eps);
  int (*vivo)(void *ctx);     // 0 = stop: another profile, or something is playing
  void (*avisar)(void *ctx);  // the cards changed: build the row again
  int fios;                   // shows at a time
} SimklNovaFontes;

// Looks up the shows that are due, the last watched first. All its functions may
// be called from any of the threads. May take minutes; one at a time.
void simklnova_passar(const SimklNovaItem *itens, int n, const SimklNovaFontes *f);

#endif
