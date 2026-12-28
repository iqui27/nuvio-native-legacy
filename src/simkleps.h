// WHICH ROW OF THE PAGE'S EPISODE LIST IS EACH SIMKL EPISODE?
//
// Simkl gives two numbers per episode, TVDB's and TMDB's. The page's list may
// use either one: the Nuvio catalog follows TMDB, Cinemeta follows TVDB, and an
// add-on can follow a different one for each show. The two disagree mostly on
// anime (Bleach TYBW is S17 on TVDB and S2 on TMDB), and the same number can
// exist in both and mean different episodes (Cowboy Bebop), so counting how
// many numbers fit the list cannot tell them apart.
//
// Rule of the module: when it is not sure, the episode stays unmarked.
//
// Pure logic: no network, disk, threads or allocation. The caller keeps the
// lists alive during the call.
#ifndef NV_SIMKLEPS_H
#define NV_SIMKLEPS_H

typedef struct { int t, e; } SimklepsPar;   // t or e <= 0 = Simkl has no number

typedef struct {
  // For a regular show Simkl's own season/number IS the TVDB one.
  SimklepsPar tvdb, tmdb;
  // Its place in Simkl: the entry and the number there. An anime has one entry
  // per season. Not used to find the row.
  int entrada;
  SimklepsPar simkl;
} SimklepsEp;

typedef struct {
  int t, e;
  const char *data;   // ISO, "2004-10-05..."; NULL or "" = unknown
  const char *nome;   // NULL or "" = unknown
} SimklepsLinha;

// Rows in any order (season order is faster), one per season/episode pair.
typedef struct { const SimklepsLinha *l; int n; } SimklepsLista;

typedef enum {
  SIMKLEPS_ADDON = 0,   // numbering unknown
  SIMKLEPS_NUVIO,       // TMDB
  SIMKLEPS_CINEMETA     // TVDB
} SimklepsFonte;

typedef enum {
  SIMKLEPS_POR_TVDB = 0,
  SIMKLEPS_POR_TMDB,
  SIMKLEPS_SO_IGUAIS    // numbering not proven: only where both numbers agree
} SimklepsNumeracao;

#define SIMKLEPS_FALTA_NUVIO    1u
#define SIMKLEPS_FALTA_CINEMETA 2u

typedef struct {
  SimklepsNumeracao numeracao;
  int marcados;             // episodes that got a row
  int alemDoFim;            // numbers past the end of a season the list has
  // Too many past the end (the list splits its seasons in another way), or a
  // show with no TMDB numbers. Only episodes confirmed by date or title were
  // kept.
  unsigned char conferido;
  // A few watched episodes, none with a TMDB number, on a list that may follow
  // TMDB: the rows go by TVDB's number alone and can be another episode's (The
  // Office S4E2). Good enough to show, not to change anything in Simkl by.
  unsigned char incerto;
  // Reference lists that were not given and would settle more episodes; 0 =
  // nothing to gain. Fetch Nuvio's first and call again: it is enough for almost
  // every show, and Cinemeta's is then no longer asked for.
  unsigned falta;
} SimklepsResumo;

// `eps`: the show's watched episodes in story order (each Simkl season in air
// order, then by number). `linha[i]` receives the row of `lista`, or -1.
// `nuvio` and `cinemeta` are the show's lists in those two sources, used only
// to compare; NULL or empty = not available. Returns r->marcados. `r` may be NULL.
int simkleps_casar(const SimklepsEp *eps, int n, SimklepsFonte fonte,
                   const SimklepsLista *lista, const SimklepsLista *nuvio,
                   const SimklepsLista *cinemeta, int *linha, SimklepsResumo *r);

// Do the two numbers of any of these episodes differ? If not, no list has to be
// compared: every numbering says the same.
int simkleps_diferem(const SimklepsEp *eps, int n);

// The very same title, part number included, but for case and signs? "Episode 5"
// is nobody's: 0.
int simkleps_titulo_igual(const char *a, const char *b);

// Row that directly follows `atual`: the next number in the season, or the
// first episode of the next season. -1 when the list has a hole there or ends:
// a list missing a season must not make the show jump over it.
int simkleps_proximo(const SimklepsLista *lista, int atual);

// Same episode, by date and title? 1 yes, -1 no, 0 cannot tell.
int simkleps_mesmo(const char *dataA, const char *nomeA,
                   const char *dataB, const char *nomeB);

#endif
