// "Not watched" on a mark that came from Simkl: which episode is taken back
// there. The real modules from the library to the request (simkl.c,
// simklvisto.c, vistoep.c, visto.c, contapend.c), on tests/visto.c's fake
// network. simkl.c is included so the library can be put in its memory.
#include "../src/simkl.c"
#include "../src/simklvisto.h"
#define main visto_main
#include "visto.c"
#undef main

// One IMDb title, two Simkl entries of one season each; TMDB has them as one
// season of 24. So the page's S1E13 is S1E1 of the second entry, and the page's
// S1E1 the first entry's. 100: E1 to E3 seen. 200: E1, E2 and E5 seen.
#define EP(n, tt, te, m) "{\"number\":" #n ",\"watched_at\":\"2020-01-01T00:00:00Z\"," \
  "\"tvdb\":{\"season\":" #tt ",\"episode\":" #te "},\"tmdb\":{\"season\":1,\"episode\":" #m "}}"
#define ENTRADA(id, eps) "{\"anime_type\":\"tv\",\"show\":{\"ids\":{\"simkl\":" #id ",\"imdb\":\"tt0000001\",\"tmdb\":\"77\"}}," \
  "\"seasons\":[{\"number\":1,\"episodes\":[" eps "]}]}"
static const char BIB[] = "{\"shows\":[],\"anime\":["
  ENTRADA(100, EP(2,1,2,2) "," EP(3,1,3,3)) ","
  ENTRADA(200, EP(1,2,1,13) "," EP(2,2,2,14) "," EP(5,2,5,17)) "],\"movies\":[]}";

static void biblioteca(const char *corpo) {
  pthread_mutex_lock(&trava);
  trocar(&bibCorpo, corpo ? strdup(corpo) : NULL);
  bibSessao = corpo ? 1 : 0; bibGeracao = cacheGeracao; bibConferida = time(NULL);
  pthread_mutex_unlock(&trava);
}
static void pagina(const char *id) {   // Nuvio's list: TMDB's numbers
  char corpo[4096];
  size_t u = (size_t)snprintf(corpo, sizeof corpo, "{\"meta\":{\"videos\":[");
  for (int e = 1; e <= 24; e++)
    u += (size_t)snprintf(corpo + u, sizeof corpo - u, "%s{\"season\":1,\"episode\":%d,\"title\":\"T%d\"}", e > 1 ? "," : "", e, e);
  snprintf(corpo + u, sizeof corpo - u, "]}}");
  simklvisto_lista(id, SIMKLEPS_NUVIO, corpo, 1);
}
static void comecar(const char *id) {
  free(journal); journal = NULL; contapend_esquecer(); vistoep_esquecer();
  now += 1000; zerar(); nWorkers = 0;
  biblioteca(BIB); pagina(id);
}
// The gesture as the page makes it: the map first, then the services.
static int gesto(const char *id, const VistoPar *p, int n, int visto) {
  now += 1000;
  vistoep_marcar_lote(id, p, n, visto);
  return visto_episodios_ja(id, "series", p, n, visto, VISTO_SIMKL);
}
#define CORPO(...) "{\"shows\":[" __VA_ARGS__ "]}"
#define DE200(eps) "{\"ids\":{\"simkl\":200},\"seasons\":[{\"number\":1,\"episodes\":[" eps "]}]}"
#define DE100(eps) "{\"ids\":{\"simkl\":100},\"seasons\":[{\"number\":1,\"episodes\":[" eps "]}]}"
static int saiu(int i, int remover, const char *corpo) {
  int ok = i < nPost && !strcmp(post[i].corpo, corpo) && !strstr(post[i].url, "/remove") == !remover;
  if (!ok) fprintf(stderr, "sent (%d): %s %s\nwanted: %s\n", nPost, i < nPost ? post[i].url : "-", i < nPost ? post[i].corpo : "-", corpo);
  return ok;
}

int main(void) {
  static const char ID[] = "tt0000001", TM[] = "tmdb:77";
  VistoPar e13 = {1,13}, e1 = {1,1}, e5 = {1,5}, e20 = {1,20};
  contapend_relogio(clockMs);
  visto_iniciar();
  tokenSimkl = TK_SIMKL;

  comecar(ID);
  assert(vistoep_estado(ID, 1, 13) == 1 && vistoep_estado(ID, 1, 1) != 1);
  assert(gesto(ID, &e13, 1, 0));
  assert(nPost == 1 && saiu(0, 1, CORPO(DE200("{\"number\":1}"))));
  assert(vistoep_estado(ID, 1, 13) == 0 && vistoep_estado(ID, 1, 2) == 1);
  simklvisto_refazer();   // the library in memory still has it
  assert(vistoep_estado(ID, 1, 13) == 0);
  OK("the episode behind the mark is taken back, not the page's number");

  // Marked again and unmarked again: still that episode.
  zerar();
  assert(gesto(ID, &e13, 1, 1) && gesto(ID, &e13, 1, 0));
  assert(nPost == 2 && !strstr(post[0].url, "/remove") && saiu(1, 1, CORPO(DE200("{\"number\":1}"))));
  OK("the same after a second thought");

  // From the drawing thread, as the page sends it.
  comecar(ID);
  now += 1000;
  vistoep_marcar_lote(ID, &e13, 1, 0);
  assert(visto_episodios(ID, "series", &e13, 1, 0, VISTO_SIMKL) && nWorkers == 1 && !nPost);
  vistoep_esquecer();   // the marks may be gone when the thread runs
  workers[0].run(workers[0].arg);
  assert(nPost == 1 && saiu(0, 1, CORPO(DE200("{\"number\":1}"))) && !contapend_pendentes());
  OK("the background send too");

  // Several, over both entries and out of order: one request, each entry once.
  comecar(ID);
  { VistoPar varios[] = { {1,17}, {1,3}, {1,13}, {1,2} };
    assert(gesto(ID, varios, 4, 0)); }
  assert(nPost == 1 && saiu(0, 1, CORPO(DE200("{\"number\":5},{\"number\":1}") "," DE100("{\"number\":3},{\"number\":2}"))));
  OK("a batch: one request, by entry");

  // Offline, then the app restarts: no page, no marks, no library.
  comecar(ID);
  offline = 1;
  assert(!gesto(ID, &e13, 1, 0));
  offline = 0; zerar();
  contapend_esquecer(); vistoep_esquecer(); biblioteca(NULL);
  assert(contapend_reenviar() >= 0);
  assert(nPost == 1 && saiu(0, 1, CORPO(DE200("{\"number\":1}"))));
  assert(!contapend_pendentes());
  OK("a retry after a restart takes the same episode back");

  // Not from Simkl (say, Trakt has the mark). S1E1 and S1E5 are numbers of the
  // second entry's episodes there, which the person did watch.
  comecar(ID);
  vistoep_fonte(ID, 1, 1, 1, 0, NULL); vistoep_fonte(ID, 1, 5, 1, 0, NULL);
  assert(gesto(ID, &e1, 1, 0) && gesto(ID, &e5, 1, 0));
  assert(nPost == 0 && !contapend_pendentes());
  { VistoPar dois[] = { {1,1}, {1,13} }; assert(gesto(ID, dois, 2, 0)); }
  assert(nPost == 1 && saiu(0, 1, CORPO(DE200("{\"number\":1}"))));
  OK("a mark Simkl does not have never takes another episode back");

  // Marked here a moment ago: taken back the way it was sent.
  comecar(ID);
  assert(gesto(ID, &e20, 1, 1) && gesto(ID, &e20, 1, 0));
#define PELA_PAGINA "{\"shows\":[{\"ids\":{\"imdb\":\"tt0000001\"},\"seasons\":[{\"number\":1,\"episodes\":[{\"number\":20}]}]}]}"
  assert(nPost == 2 && saiu(0, 0, PELA_PAGINA) && saiu(1, 1, PELA_PAGINA));
  // And with no library: as before.
  comecar(ID); biblioteca(NULL); vistoep_esquecer(); zerar();
  assert(gesto(ID, &e20, 1, 0) && nPost == 1 && saiu(0, 1, PELA_PAGINA));
  OK("the app's own mark is undone as it was made");

  // A page opened by its TMDB number.
  comecar(TM);
  assert(vistoep_estado(TM, 1, 13) == 1);
  { VistoPar dois[] = { {1,20}, {1,13} }; assert(gesto(TM, dois, 2, 0)); }
  assert(nPost == 1 && saiu(0, 1, CORPO(DE200("{\"number\":1}"))) && !contapend_pendentes());
  OK("a TMDB page takes it back too");

  // The Office: TMDB joins "Fun Run (2)", TVDB's S4E2, to the first half, and
  // its own S4E2 is the next episode. Seen alone, that one gets the mark;
  // clearing it must not delete the episode that was seen.
#define SO(n) "{\"number\":" #n ",\"watched_at\":\"2020-01-01T00:00:00Z\"}"
#define SHOW(eps) "{\"shows\":[{\"show\":{\"ids\":{\"simkl\":300,\"imdb\":\"tt0000001\",\"tmdb\":\"77\"}},\"seasons\":[{\"number\":1,\"episodes\":[" eps "]}]}],\"anime\":[]}"
  for (int tm = 0; tm < 2; tm++) {
    const char *id = tm ? TM : ID;
    VistoPar e2 = {1,2};
    comecar(id); biblioteca(SHOW(SO(2))); pagina(id);
    assert(vistoep_estado(id, 1, 2) == 1);
    assert(gesto(id, &e2, 1, 0));
    assert(nPost == 0 && !contapend_pendentes() && vistoep_estado(id, 1, 2) == 0);
    simklvisto_refazer();
    assert(vistoep_estado(id, 1, 2) == 0);   // cleared here all the same
    // Money Heist: TMDB has a number for none of them, so TVDB's are the page's.
    comecar(id); biblioteca(SHOW(SO(1) "," SO(2) "," SO(3))); pagina(id);
    assert(gesto(id, &e2, 1, 0));
    assert(nPost == 1 && saiu(0, 1, CORPO("{\"ids\":{\"simkl\":300},\"seasons\":[{\"number\":1,\"episodes\":[{\"number\":2}]}]}")));
  }
  // E1, E2 and E4 seen, E3 skipped; TMDB joins E2 to E1. Its S1E2 is E3: no
  // mark there, and clearing the row deletes nothing.
#define COM(n, m) "{\"number\":" #n ",\"watched_at\":\"2020-01-01T00:00:00Z\",\"tmdb\":{\"season\":1,\"episode\":" #m "}}"
  { VistoPar e2 = {1,2};
    comecar(ID); biblioteca(SHOW(COM(1,1) "," SO(2) "," COM(4,3))); pagina(ID);
    assert(vistoep_estado(ID, 1, 1) == 1 && vistoep_estado(ID, 1, 2) != 1 && vistoep_estado(ID, 1, 3) == 1);
    vistoep_fonte(ID, 1, 2, 1, 0, NULL);   // marked by another service
    assert(gesto(ID, &e2, 1, 0) && nPost == 0); }
  OK("an uncertain mark is cleared without deleting another episode");

  // Another session's marks, and an unlinked account's, leave no origin behind.
  comecar(ID);
  { VistoOrigem o;
    assert(vistoep_origem("tt0000001:1:13", 1, 13, &o) && o.entrada == 200 && o.temp == 1 && o.ep == 1);
    vistoep_marcar_lote(ID, &e13, 1, 1);
    simklvisto_esquecer();
    assert(vistoep_estado(ID, 1, 13) == 1 && !vistoep_origem(ID, 1, 13, &o) && !o.entrada); }

  // The largest batch, each in its own entry, fits; bad input makes no body.
  { static VistoOrigem o[SMK_LOTE_MAX + 1];
    static char corpo[SMK_LOTE_MAX * 100 + 64];
    for (int i = 0; i <= SMK_LOTE_MAX; i++) o[i] = (VistoOrigem){ 2147483000 + i, 32767, 32767 };
    assert(simkl_corpo_desmarcar_origens(corpo, sizeof corpo, o, SMK_LOTE_MAX));
    assert(conta(corpo, "\"simkl\"") == SMK_LOTE_MAX && conta(corpo, "\"episodes\"") == SMK_LOTE_MAX);
    assert(!simkl_corpo_desmarcar_origens(corpo, sizeof corpo, o, SMK_LOTE_MAX + 1));
    assert(!simkl_corpo_desmarcar_origens(corpo, 200, o, SMK_LOTE_MAX));
    o[3].entrada = 0;
    assert(!simkl_corpo_desmarcar_origens(corpo, sizeof corpo, o, 5)); }
  OK("limits");
  biblioteca(NULL);
  fprintf(stderr, "simkl_desmarcar ok\n");
  return 0;
}
