// THE NEXT EPISODE OF AN ANIME ON THE CONTINUE WATCHING CARD.
//
// For a regular show Simkl's next_to_watch is "S02E04". For an anime it is only
// "E1123": the number inside Simkl's own entry, with no TVDB or TMDB number. The
// watched episodes do carry both, so the answer is the row right after the last
// watched one, in the same episode list the show page uses (One Piece is S22E38
// on one list and S22E1123 on another). simkleps.h finds the last watched row.
//
// Simkl also says that episode's title and air date. When they fit another row
// of the list and not the one found, the card gets no number: the page then
// opens as for any show without one. A wrong episode is worse than none.
//
// Working it out needs the show's whole list (~700 KB for One Piece), so the
// answer is kept in one small file: Continue watching is rebuilt all the time
// and the answer only changes with the next episode or the list used.
#ifndef NV_SIMKLPROX_H
#define NV_SIMKLPROX_H
#include "simkleps.h"

typedef struct {
  const char *imdb;        // "tt0388629"
  long long simkl;         // the entry's own id: two seasons can share `imdb` and `numero`
  int numero;              // the 1123 of "E1123"
  unsigned visto;          // changes with what was watched of the show, any season
  const SimklepsEp *eps;   // the show's watched episodes, all its Simkl entries
  int n;
  int ultimo;              // which of them is number - 1 of this entry; -1 = none
  const char *titulo, *data;   // Simkl's, of the next episode; "" = unknown
} SimklProxPedido;

typedef struct {
  int t, e;                // 0, 0 = no number for the card
  char titulo[122], data[26];   // the list's; the date is ISO, "" = unknown
  // For the card's picture (arte_reserva_still); only simklprox_resolver and
  // simklprox_salvo fill them.
  char foto[300];          // the list's own; "" = none
  int absoluto;            // the row's place in the list, from 1
} SimklProx;

// The rule alone: no network, no file. Returns 1 with a number in `r`, 0
// without. `falta` gets SIMKLEPS_FALTA_* when another list would settle it.
int simklprox_escolher(const SimklProxPedido *p, SimklepsFonte fonte, const SimklepsLista *lista,
                       const SimklepsLista *nuvio, const SimklepsLista *cinemeta,
                       SimklProx *r, unsigned *falta);

// Where the lists come from; descoberta.c supplies it. Without it no card gets
// a number.
typedef struct {
  // Waits until the add-ons are known: at launch the row is built before them,
  // and the page's list may be one of theirs. Gives up on one that does not
  // answer. 0 = the profile changed meanwhile: no lookup. NULL = nothing to wait
  // for.
  int (*esperar)(void);
  // The list the page of `imdb` would show now, and whose numbers it uses. May
  // wait for the network. *firme: 2 = the page's choice is settled; 1 = a source
  // that could change it did not answer; 0 = the add-ons changed meanwhile, so
  // it may be another in a moment: no number from it. The caller frees the body.
  char *(*pagina)(const char *imdb, SimklepsFonte *fonte, int *firme);
  // One provider's own list, to compare an add-on's with.
  char *(*referencia)(const char *imdb, SimklepsFonte fonte);
  // Changes with everything the choice of list depends on.
  unsigned (*assinatura)(void);
} SimklProxListas;
void simklprox_listas(const SimklProxListas *l);

// Gives arte_reserva_still the pictures of the saved answers last in use. Once,
// at launch: the saved Home is drawn before Continue watching is built.
void simklprox_fotos(void);

// The saved answer alone, without network or the watched episodes: 1 = there is
// one and it still holds (r->e == 0: the card has no number). 0 = ask for it; one
// that ran out is still in `r`, the best guess until then.
int simklprox_salvo(const char *imdb, long long simkl, int numero, unsigned visto, SimklProx *r);

// Forgets every saved answer, the file too: the account signed out.
void simklprox_esquecer(void);

// The lists and the rule, and saves the answer. Thread safe; may wait for the
// network. Returns as simklprox_escolher.
int simklprox_resolver(const SimklProxPedido *p, SimklProx *r);

#endif
