// SIMKL'S WATCHED EPISODES ON THE SHOW PAGE.
//
// Two things have to meet: the episode list the page shows (descoberta.c) and
// the saved Simkl library (simkl.c). Either can come first or change later, so
// the last lists are kept here and the marks are worked out again when a new
// library arrives. simkleps.h says which row each episode is; the result goes
// into vistoep.h, where Simkl's answer stays apart from the other sources'.
//
// When an add-on's list has to be compared with a provider's own, a thread
// fetches that one and the marks are written when it is done, all together: a
// part of them would send Play and the episode row to a wrong episode first.
// Nothing else waits for it.
//
// Not for the drawing thread, but for simklvisto_reaberta: the judges behind vistoep.h may write to disk.
#ifndef NV_SIMKLVISTO_H
#define NV_SIMKLVISTO_H
#include "simkleps.h"
#include <stdint.h>

// The list chosen for the page of `imdb` ("tt1234567" or "tmdb:1234", with or
// without an episode; any other id is ignored), as its provider answered it (the
// /meta body), not the rows on screen: reopening a page can leave rows of an
// earlier list beside the new ones. `fonte` says whose numbers it uses.
void simklvisto_lista(const char *imdb, SimklepsFonte fonte, const char *corpo,
                      uint64_t sessao);

// A page opened with the list it already had, so simklvisto_lista is not called:
// looks if Simkl has news, as that one does. Cheap; the drawing thread may call it.
void simklvisto_reaberta(void);

// The page is about to ask an add-on for the list of `imdb`: gets the list to
// compare it with in the meantime, when that show needs one.
void simklvisto_antecipar(const char *imdb, uint64_t sessao);

// A new library: works the marks of the last lists out again.
void simklvisto_refazer(void);

// Simkl was unlinked, and its library is gone: so are its marks.
void simklvisto_esquecer(void);

// A provider's own list, for simkleps to compare with. descoberta.c supplies
// it and may wait for the network; NULL (the default) = no comparison. The
// caller frees the body.
void simklvisto_referencia(char *(*f)(const char *imdb, SimklepsFonte fonte));

#endif
