// The Simkl library from the inside (src/simkl.c): /sync/all-items answers
// (one per type, or per status over max_items) joined into the one body it
// keeps, status lists built from it, and how often list readers check it
// with Simkl (SMK_BIB_FRESCA, the real value here). Built like tests/i610.c: simkl.c is included so its static helpers
// are reachable, and simkl_cw.c brings the stubs and the fake account.
#include "../src/simkl.c"
#define SIMKL_CW_EMBUTIDO 1
#define main simkl_cw_main
#define atividades fixture_activities
#include "simkl_cw.c"
#undef atividades
#undef main
#include <stdatomic.h>

#define VINCULO_NOTA_TESTE "vvvvvvvvvvvvvvvvvvvvvvvvvvvvvvvvvvvvvvvvvvvvvvvvvvvvvvvvvvvvvvvv"
unsigned long long simklauth_nota_copiar(int p, const char *cliente, char *vinculo,
                                       char *tk, size_t tam) {
  (void)cliente;
  if (p != 2 || !tokenAtual[0]) return 0;
  if (vinculo) memcpy(vinculo, VINCULO_NOTA_TESTE, sizeof(VINCULO_NOTA_TESTE));
  if (tk && strlen(tokenAtual) >= tam) return 0;
  if (tk) snprintf(tk, tam, "%s", tokenAtual);
  return credGeracao;
}

static _Atomic int notaSimklConcluida, notaSimklLiberada;
void diario_provedor_concluir(int destino, int perfil, unsigned long long rev, const char *hexDono) {
  (void)destino; (void)perfil; (void)rev; (void)hexDono;
  atomic_fetch_add_explicit(&notaSimklConcluida, 1, memory_order_release);
}
void diario_provedor_liberar(int destino, int perfil, unsigned long long rev, const char *hexDono) {
  (void)destino; (void)perfil; (void)rev; (void)hexDono;
  atomic_fetch_add_explicit(&notaSimklLiberada, 1, memory_order_release);
}
int diario_provedor_envio_atual(int destino, int perfil, unsigned long long rev,
                                const char *hexDono, const char *vinculo) {
  (void)destino; (void)perfil; (void)rev; (void)hexDono; (void)vinculo;
  return 1;
}
static int esperarNotaSimkl(_Atomic int *contador) {
  for (int i = 0; i < 2000; i++) {
    if (atomic_load_explicit(contador, memory_order_acquire)) return 1;
    usleep(1000);
  }
  return 0;
}

static char *juntar(const char *const *respostas, int n) {
  SmkTexto tipos[3] = {{0}};
  char *r = NULL;
  int ok = 1;
  for (int i = 0; ok && i < n; i++) ok = bibliotecaJuntarEstado(tipos, respostas[i], NULL);
  if (ok) r = bibliotecaMontar(tipos);
  for (int i = 0; i < 3; i++) free(tipos[i].p);
  return r;
}

// Watched episodes in the library in memory (each one's "watched_at").
static int episodiosVistos(void) {
  int n = 0;
  pthread_mutex_lock(&trava);
  for (const char *p = bibCorpo; p && (p = strstr(p, "\"watched_at\"")); p++) n++;
  pthread_mutex_unlock(&trava);
  return n;
}

int main(void) {
  char *r;
  { const char *p[] = {
      "{\"shows\":[{\"a\":1},{\"a\":2}],\"anime\":[],\"movies\":[{\"m\":1}]}",
      " {\"shows\":[ {\"a\":3} ],\"movies\":[]}\n",
      "{\"anime\":[{\"x\":\"[,]\"}],\"shows\":[]}" };
    r = juntar(p, 3);
    assert(r && !strcmp(r, "{\"shows\":[{\"a\":1},{\"a\":2},{\"a\":3}],"
                           "\"anime\":[{\"x\":\"[,]\"}],\"movies\":[{\"m\":1}]}"));
    assert(perfilHistoricoValido(r));
    free(r); }
  printf("ok  answers join list by list, commas only between items, any key order\n");

  { const char *p[] = { "{}", "{\"movies\":[]}" };
    r = juntar(p, 2);
    assert(r && !strcmp(r, "{\"shows\":[],\"anime\":[],\"movies\":[]}"));
    assert(perfilHistoricoValido(r));
    free(r); }
  printf("ok  an empty library is three empty lists\n");

  { const char *p[] = { "{\"shows\":[{\"a\":1}]}", "<html>busy</html>" };
    assert(!juntar(p, 2)); }
  { const char *p[] = { "{\"error\":\"x\",\"shows\":[]}" };
    assert(!juntar(p, 1)); }
  printf("ok  an answer that is not all-items stops the join\n");

  // Status lists: the items with that status, without their episode history,
  // in the shape of /sync/all-items/<type>/<status>.
  { const char *lib =
      "{\"shows\":["
      "{\"seasons\":[{\"number\":1}],\"status\":\"watching\",\"show\":{\"title\":\"A\"}},"
      "{\"status\":\"completed\",\"show\":{\"title\":\"B\"},\"seasons\":[]},"
      "{\"status\":\"watching\",\"seasons\" : [{\"title\":\"ep\"}] ,\"show\":{\"title\":\"C\"}},"
      "{\"show\":{\"title\":\"no status\"}}],"
      "\"anime\":[],\"movies\":[{\"status\":\"watching\",\"movie\":{}}]}";
    r = bibLista(lib, "shows", "watching");
    assert(r && !strcmp(r, "{\"shows\":[{\"status\":\"watching\",\"show\":{\"title\":\"A\"}},"
                           "{\"status\":\"watching\" ,\"show\":{\"title\":\"C\"}}]}"));
    assert(perfilHistoricoValido(r));
    free(r);
    r = bibLista(lib, "shows", "completed");
    assert(r && !strcmp(r, "{\"shows\":[{\"status\":\"completed\",\"show\":{\"title\":\"B\"}}]}"));
    free(r);
    r = bibLista(lib, "anime", "watching");
    assert(r && !strcmp(r, "{\"anime\":[]}"));
    free(r);
    r = bibLista(lib, "shows", "hold");
    assert(r && !strcmp(r, "{\"shows\":[]}"));
    free(r);
    assert(!bibLista(NULL, "shows", "watching")); }
  printf("ok  status lists: by status, without the episode history, any key order\n");

  // A show's watched episodes with both numbers, from every entry with its IMDb.
  { SimklepsEp *e = NULL; long long *ms = NULL;
    static const char lib[] =
      "{\"shows\":[{\"show\":{\"title\":\"imdb tt9\",\"ids\":{\"imdb\":\"tt1\"}},\"seasons\":[{\"number\":2,\"episodes\":["
      "{\"number\":5,\"watched_at\":\"1970-01-01T00:00:02Z\",\"tmdb\":{\"season\":1,\"episode\":15},\"ids\":{\"tvdb_id\":7}},"
      "{\"number\":6,\"watched_at\":null},"
      "{\"tmdb\":{\"episode\":17,\"season\":1},\"watched_at\":\"1970-01-01T00:00:03Z\",\"number\":7},"
      "{\"number\":8,\"watched_at\":\"1970-01-01T00:00:04Z\"}]}]},"
      "{\"show\":{\"ids\":{\"imdb\":\"tt11\"}},\"seasons\":[{\"number\":1,\"episodes\":[{\"number\":1,\"watched_at\":\"1970-01-01T00:00:04Z\"}]}]}],"
      "\"anime\":[{\"show\":{\"ids\":{\"simkl\":38,\"imdb\":\"tt2\"},"
      // as Simkl sends it: another "seasons" inside the title's block
      "\"ext_ids\":{\"x\":{\"seasons\":[0],\"episodes\":[1]}}},\"seasons\":[{\"number\":1,\"episodes\":["
      "{\"number\":1,\"watched_at\":\"1970-01-01T00:00:05Z\",\"tvdb\":{\"season\":1,\"episode\":1},\"tmdb\":{\"season\":1,\"episode\":1}}]}]},"
      "{\"show\":{\"ids\":{\"simkl\":39,\"imdb\":\"tt2\"}},\"seasons\":[{\"number\":1,\"episodes\":["
      "{\"number\":1,\"watched_at\":\"1970-01-01T00:00:06Z\",\"tvdb\":{\"season\":2,\"episode\":1},\"tmdb\":{\"season\":1,\"episode\":13}},"
      "{\"number\":2,\"watched_at\":\"1970-01-01T00:00:07Z\"}]}]},"
      "{\"show\":{\"ids\":{\"imdb\":\"tt3\"}}},"
      // the IDs in the entry itself, as the library's other readers accept
      "{\"title\":\"Flat\",\"ids\":{\"simkl\":40,\"imdb\":\"tt4\",\"tmdb\":\"44\"},\"seasons\":[{\"number\":1,\"episodes\":["
      "{\"number\":3,\"watched_at\":\"1970-01-01T00:00:08Z\",\"tvdb\":{\"season\":2,\"episode\":3},\"tmdb\":{\"season\":1,\"episode\":15}}]}]}],\"movies\":[]}";
    pthread_mutex_lock(&trava);
    trocar(&bibCorpo, strdup(lib)); bibSessao = 41; bibGeracao = cacheGeracao;
    pthread_mutex_unlock(&trava);
    assert(simkl_eps_vistos("tt1", &e, &ms, 41) == 3);
    assert(e[0].tvdb.t == 2 && e[0].tvdb.e == 5 && e[0].tmdb.t == 1 && e[0].tmdb.e == 15 && ms[0] == 2000);
    assert(e[1].simkl.t == 2 && e[1].simkl.e == 7 && e[1].entrada == 0);   // its own place in Simkl
    assert(e[1].tvdb.e == 7 && e[1].tmdb.e == 17 && e[2].tvdb.e == 8 && e[2].tmdb.e == 0 && ms[2] == 4000);
    free(e); free(ms);
    assert(simkl_eps_vistos("tt2", &e, &ms, 41) == 3);
    assert(e[0].tvdb.t == 1 && e[1].tvdb.t == 2 && e[1].tmdb.e == 13);
    assert(e[2].tvdb.e == 0 && e[2].tmdb.e == 0);   // AniDB's own number is neither
    assert(e[0].entrada == 38 && e[1].entrada == 39 && e[1].simkl.t == 1 && e[1].simkl.e == 1 && e[2].simkl.e == 2);
    free(e); free(ms);
    assert(simkl_eps_vistos("tt3", &e, &ms, 41) == 0 && !e && !ms);
    for (int q = 0; q < 2; q++) {
      assert(simkl_eps_vistos(q ? "tmdb:44" : "tt4", &e, &ms, 41) == 1);
      assert(e[0].entrada == 40 && e[0].tvdb.e == 3 && e[0].tmdb.e == 15 && ms[0] == 8000);
      free(e); free(ms); }
    assert(simkl_eps_vistos("tt404", &e, &ms, 41) == 0);
    assert(simkl_eps_vistos("tt1", &e, &ms, 42) == -1);   // another profile's session
    // The same shows by TMDB number. A film's number can be equal to a show's.
    { static const char tm[] =
#define V(t, n, s) "\"seasons\":[{\"number\":1,\"episodes\":[{\"number\":" n ",\"watched_at\":\"1970-01-01T00:00:05Z\",\"tvdb\":{\"season\":" t ",\"episode\":" n "}" s "}]}]"
        "{\"shows\":[{\"show\":{\"ids\":{\"tmdb\":\"77\",\"imdb\":\"tt1\"}}," V("1", "1", "") "},"
        "{\"show\":{\"ids\":{\"tmdb\":\"770\"}}," V("1", "2", "") "}],"
        "\"anime\":[{\"anime_type\":\"tv\",\"show\":{\"ids\":{\"tmdb\":78}}," V("1", "3", "") "},"
        "{\"anime_type\":\"ona\",\"show\":{\"ids\":{\"tmdb\":\"78\"}}," V("2", "4", "") "},"
        "{\"anime_type\":\"movie\",\"show\":{\"ids\":{\"tmdb\":\"78\"}}," V("0", "5", "") "},"
        "{\"anime_type\":\"special\",\"show\":{\"ids\":{\"tmdb\":\"77\",\"tmdbtv\":\"78\"}}," V("0", "6", "") "}],\"movies\":[]}";
#undef V
      pthread_mutex_lock(&trava); trocar(&bibCorpo, strdup(tm)); pthread_mutex_unlock(&trava);
      assert(simkl_eps_vistos("tmdb:77", &e, &ms, 41) == 1 && e[0].tvdb.e == 1);
      free(e); free(ms);
      assert(simkl_eps_vistos("tmdb:78", &e, &ms, 41) == 3 && e[0].tvdb.e == 3 && e[1].tvdb.t == 2 && e[2].tvdb.e == 6);
      free(e); free(ms);
      assert(simkl_eps_vistos("tmdb:7", &e, &ms, 41) == 0 && simkl_eps_vistos("tmdb:", &e, &ms, 41) == 0);
      assert(simkl_eps_vistos("", &e, &ms, 41) == 0); }
    pthread_mutex_lock(&trava);
    trocar(&bibCorpo, NULL); bibSessao = 0; bibGeracao = 0;
    pthread_mutex_unlock(&trava);
    assert(simkl_eps_vistos("tt1", &e, &ms, 41) == -1); }
  printf("ok  a show's watched episodes carry both numbers; no guess for an anime without them\n");

  // The merge, by Simkl ID across the three lists.
  { const char *lib =
      "{\"shows\":[{\"status\":\"watching\",\"show\":{\"title\":\"X\",\"ids\":{\"simkl\":1}}},"
      "{\"status\":\"plantowatch\",\"show\":{\"title\":\"Y\",\"ids\":{\"simkl\":2}}}],"
      "\"anime\":[],\"movies\":[{\"status\":\"completed\",\"movie\":{\"ids\":{\"simkl\":3}}}]}";
    SmkIds atuais = {0};
    int trocados, removidos, ambiguo;
    // X turns out to be anime: it leaves shows, lands in anime once.
    r = bibliotecaFundir(lib, "{\"anime\":[{\"status\":\"watching\",\"show\":{\"title\":\"X2\","
                              "\"ids\":{\"simkl\":1}}}]}", NULL, &trocados, &removidos, &ambiguo);
    assert(r && trocados == 1 && removidos == 0);
    assert(!strstr(r, "\"X\"") && strstr(r, "\"anime\":[{\"status\":\"watching\",\"show\":{\"title\":\"X2\""));
    assert(strstr(r, "\"Y\"") && strstr(r, "\"simkl\":3") && perfilHistoricoValido(r));
    free(r);
    // An empty delta changes nothing.
    r = bibliotecaFundir(lib, "{\"shows\":[],\"anime\":[],\"movies\":[]}", NULL, &trocados, &removidos, &ambiguo);
    assert(r && trocados == 0 && removidos == 0 && strstr(r, "\"X\"") && strstr(r, "\"Y\""));
    free(r);
    // The IDs-only list drops what is gone (the movie, 3).
    assert(idsLer(&atuais, "{\"shows\":[{\"show\":{\"ids\":{\"simkl\":2}}},{\"ids\":{\"simkl\":1}}]}"));
    assert(atuais.n == 2 && idsTem(&atuais, 1) && !idsTem(&atuais, 3));
    r = bibliotecaFundir(lib, "{}", &atuais, &trocados, &removidos, &ambiguo);
    assert(r && removidos == 1 && !strstr(r, "\"simkl\":3") && strstr(r, "\"X\""));
    free(r);
    free(atuais.v);
    // Empty answers.
    assert(corpoVazio("null") && corpoVazio(" [ ] ") && corpoVazio("{}") && corpoVazio("\n{ }\n"));
    assert(!corpoVazio("{\"shows\":[]}") && !corpoVazio("nullx") && !corpoVazio(""));
  }
  printf("ok  merge: by Simkl ID across lists; empty delta; IDs-only list drops; empty answers\n");

  // Items without a Simkl ID: matched by their other IDs.
  { const char *lib =
      "{\"shows\":[{\"status\":\"watching\",\"show\":{\"title\":\"B\",\"ids\":{\"simkl\":2,\"imdb\":\"tt2\",\"tmdb\":\"7\"}}},"
      "{\"status\":\"watching\",\"show\":{\"title\":\"NoId\",\"ids\":{\"imdb\":\"tt9\"}}}],"
      "\"anime\":[{\"status\":\"watching\",\"show\":{\"title\":\"K1\",\"ids\":{\"simkl\":10,\"imdb\":\"tt8\",\"mal\":\"100\"}}},"
      "{\"status\":\"watching\",\"show\":{\"title\":\"K2\",\"ids\":{\"simkl\":11,\"imdb\":\"tt8\",\"mal\":\"200\"}}}],"
      "\"movies\":[]}";
    SmkIds atuais = {0};
    int trocados, removidos, ambiguo;
    // One match by IMDb; TMDB as a number equals TMDB as text.
    r = bibliotecaFundir(lib, "{\"shows\":[{\"status\":\"completed\",\"show\":{\"title\":\"B2\","
                              "\"ids\":{\"imdb\":\"tt2\",\"tmdb\":7}}}]}", NULL, &trocados, &removidos, &ambiguo);
    assert(r && trocados == 1 && !ambiguo && strstr(r, "\"B2\"") && !strstr(r, "\"B\"") && perfilHistoricoValido(r));
    free(r);
    // An ID that differs means another title: added, B stays.
    r = bibliotecaFundir(lib, "{\"shows\":[{\"show\":{\"title\":\"B3\",\"ids\":{\"imdb\":\"tt2\",\"tmdb\":\"8\"}}}]}",
                         NULL, &trocados, &removidos, &ambiguo);
    assert(r && trocados == 0 && strstr(r, "\"B3\"") && strstr(r, "\"B\""));
    free(r);
    // Kaiju: IMDb + MAL picks season 2 alone; IMDb alone fits both.
    r = bibliotecaFundir(lib, "{\"anime\":[{\"show\":{\"title\":\"K2b\",\"ids\":{\"imdb\":\"tt8\",\"mal\":\"200\"}}}]}",
                         NULL, &trocados, &removidos, &ambiguo);
    assert(r && trocados == 1 && strstr(r, "\"K1\"") && strstr(r, "\"K2b\"") && !strstr(r, "\"K2\""));
    free(r);
    r = bibliotecaFundir(lib, "{\"anime\":[{\"show\":{\"title\":\"K?\",\"ids\":{\"imdb\":\"tt8\"}}}]}",
                         NULL, &trocados, &removidos, &ambiguo);
    assert(!r && ambiguo);
    // A movie never matches a show: TMDB numbers them apart.
    r = bibliotecaFundir(lib, "{\"movies\":[{\"movie\":{\"title\":\"M\",\"ids\":{\"tmdb\":\"7\"}}}]}",
                         NULL, &trocados, &removidos, &ambiguo);
    assert(r && trocados == 0 && strstr(r, "\"B\"") && strstr(r, "\"M\""));
    free(r);
    // No IDs at all: added.
    r = bibliotecaFundir(lib, "{\"shows\":[{\"show\":{\"title\":\"Bare\"}}]}", NULL, &trocados, &removidos, &ambiguo);
    assert(r && trocados == 0 && strstr(r, "\"Bare\"") && strstr(r, "\"NoId\""));
    free(r);
    // The library's item without an ID is replaced once Simkl sends it with one.
    r = bibliotecaFundir(lib, "{\"shows\":[{\"show\":{\"title\":\"WithId\",\"ids\":{\"simkl\":9,\"imdb\":\"tt9\"}}}]}",
                         NULL, &trocados, &removidos, &ambiguo);
    assert(r && trocados == 1 && strstr(r, "\"WithId\"") && !strstr(r, "\"NoId\""));
    free(r);
    // The IDs-only list cannot vouch for it: it stays; K2 (11) is gone.
    assert(idsLer(&atuais, "{\"shows\":[{\"ids\":{\"simkl\":2}}],\"anime\":[{\"ids\":{\"simkl\":10}}]}"));
    r = bibliotecaFundir(lib, "{}", &atuais, &trocados, &removidos, &ambiguo);
    assert(r && removidos == 1 && strstr(r, "\"NoId\"") && !strstr(r, "\"K2\""));
    free(r);
    free(atuais.v);
  }
  printf("ok  merge without a Simkl ID: other IDs, one match only, movies apart, kept on removals\n");

  // Continue watching's playback copy: keyed on the three playback
  // timestamps; without any, on the whole activities as before.
  { const char *a = "{\"all\":\"1\",\"tv_shows\":{\"playback\":\"p\",\"watching\":\"w\"},"
                    "\"anime\":{\"playback\":null},\"movies\":{\"playback\":\"m\"}}";
    const char *b = "{\"all\":\"2\",\"tv_shows\":{\"playback\":\"p\",\"watching\":\"w2\"},"
                    "\"anime\":{\"playback\":null},\"movies\":{\"playback\":\"m\"}}";
    const char *c = "{\"all\":\"2\",\"tv_shows\":{\"playback\":\"p\",\"watching\":\"w2\"},"
                    "\"anime\":{\"playback\":\"x\"},\"movies\":{\"playback\":\"m\"}}";
    assert(assinarPlayback(a) && assinarPlayback(a) == assinarPlayback(b));
    assert(assinarPlayback(b) != assinarPlayback(c));
    assert(assinarPlayback("{\"all\":\"1\"}") != assinarPlayback("{\"all\":\"2\"}"));
    assert(!assinarPlayback(NULL)); }
  printf("ok  playback signature: its timestamps only; whole activities without them\n");

  // Which activities move the library.
  { int m, rm;
    const char *a = "{\"all\":\"1\",\"tv_shows\":{\"playback\":\"p\",\"watching\":\"w\",\"removed_from_list\":null},"
                    "\"anime\":{\"watching\":null},\"movies\":{\"plantowatch\":\"x\"}}";
    ativComparar(a, "{\"all\":\"2\",\"tv_shows\":{\"playback\":\"p2\",\"rated_at\":\"r\",\"watching\":\"w\","
                    "\"removed_from_list\":null},\"anime\":{\"watching\":null},\"movies\":{\"plantowatch\":\"x\"}}", &m, &rm);
    assert(!m && !rm);
    ativComparar(a, "{\"all\":\"2\",\"tv_shows\":{\"playback\":\"p\",\"watching\":\"w2\",\"removed_from_list\":null},"
                    "\"anime\":{\"watching\":null},\"movies\":{\"plantowatch\":\"x\"}}", &m, &rm);
    assert(m && !rm);
    ativComparar(a, "{\"all\":\"2\",\"tv_shows\":{\"playback\":\"p\",\"watching\":\"w\",\"removed_from_list\":\"z\"},"
                    "\"anime\":{\"watching\":null},\"movies\":{\"plantowatch\":\"x\"}}", &m, &rm);
    assert(!m && rm);
    ativComparar(a, "{\"all\":\"2\"}", &m, &rm);
    assert(m);
  }
  printf("ok  activities: playback/ratings move nothing; a bucket asks a delta; removals the IDs\n");

  // How often list readers ask Simkl: once per SMK_BIB_FRESCA, and again
  // right after a write from this app.
  { CatItem v[12];
    int ativ;
    tokenAtual = TOKEN;
    simkl_esquecer();
    memset(batidas, 0, sizeof batidas);
    assert(simkl_continuar(v, 12) > 0);
    assert(batidas[0] == 1 && batidas[9] == 1);
    assert(simkl_plantowatch(v, 12) > 0);
    r = simkl_lista_corpo("shows", "watching");
    assert(r && strstr(r, "Severance") && !strstr(r, "\"seasons\""));
    free(r);
    assert(batidas[0] == 1 && batidas[9] == 1 && batidas[2] == 0 && batidas[3] == 0);
    printf("ok  list readers within %d s share one check: no request\n", SMK_BIB_FRESCA);

    ativ = batidas[0];
    assert(simkl_lista_tipo("tt1375666", "movie", 1) == 1);
    assert(esperarEscrita() == SMK_OP_CONFIRMADA);
    assert(simkl_plantowatch(v, 12) > 0);
    assert(batidas[0] == ativ + 1);
    assert(simkl_plantowatch(v, 12) > 0);
    assert(batidas[0] == ativ + 1);
    printf("ok  a write from this app makes the next reader check again, once\n");
    bibEsperar(); }

  // A status list joined: an item without its own status gets the list's,
  // one with it keeps it.
  { SmkTexto tipos[3] = {{0}};
    assert(bibliotecaJuntarEstado(tipos,
             "{\"shows\":[{\"show\":{\"title\":\"A\"}}, {}, {\"status\":\"hold\",\"x\":1}]}",
             "completed"));
    r = bibliotecaMontar(tipos);
    assert(r && !strcmp(r, "{\"shows\":[{\"status\":\"completed\",\"show\":{\"title\":\"A\"}},"
                           "{\"status\":\"completed\"},{\"status\":\"hold\",\"x\":1}],"
                           "\"anime\":[],\"movies\":[]}"));
    free(r);
    for (int i = 0; i < 3; i++) free(tipos[i].p); }
  printf("ok  a status list's items carry its status\n");

  // Over Simkl's max_items: shows asked status by status, and its completed
  // list (over the episode cap) with only the recorded episodes. The library
  // holds the same lists and the same watched episodes as a pull in one
  // piece, and is saved. Every item has a status, as on Simkl (the default
  // fake library's watched history has none, so a status list leaves it out).
  { static const char *const estados[] = { "watching", "plantowatch", "hold", "completed",
                                           "dropped" };
    static const char *const BIB_DIVIDIR =
      "{\"shows\":["
      "{\"status\":\"watching\",\"show\":{\"title\":\"Watching\",\"ids\":{\"simkl\":901,"
        "\"imdb\":\"tt0000901\"}},\"seasons\":[{\"number\":1,\"episodes\":["
        "{\"number\":1,\"watched_at\":\"2026-10-01T12:00:00Z\"},"
        "{\"number\":2,\"watched_at\":\"2026-10-02T12:00:00Z\"}]}]},"
      "{\"status\":\"completed\",\"show\":{\"title\":\"Done\",\"ids\":{\"simkl\":902,"
        "\"imdb\":\"tt0000902\"}},\"seasons\":[{\"number\":1,\"episodes\":["
        "{\"number\":1,\"watched_at\":\"2026-09-01T12:00:00Z\"}]}]},"
      "{\"status\":\"plantowatch\",\"show\":{\"title\":\"Later\",\"ids\":{\"simkl\":903,"
        "\"imdb\":\"tt0000903\"}}}],"
      "\"anime\":[],\"movies\":[]}";
    char *inteira[5], *dividida;
    int vistosInteira, vistosDividida;
    tokenAtual = TOKEN;
    historicoCorpo = BIB_DIVIDIR;
    bibEsperar();
    simkl_esquecer();
    free(bibTexto); bibTexto = NULL;
    for (int i = 0; i < 5; i++) assert((inteira[i] = simkl_lista_corpo("shows", estados[i])));
    vistosInteira = episodiosVistos();
    bibEsperar();
    simkl_esquecer();
    free(bibTexto); bibTexto = NULL;
    grandeTipo = "shows"; grandeEstado = "completed";
    pedidosEstado = pedidosOriginal = 0;
    for (int i = 0; i < 5; i++) {
      assert((dividida = simkl_lista_corpo("shows", estados[i])));
      assert(!strcmp(dividida, inteira[i]));
      free(dividida);
      free(inteira[i]);
    }
    vistosDividida = episodiosVistos();
    assert(vistosInteira == 3 && vistosDividida == vistosInteira);
    assert(pedidosEstado == 6 && pedidosOriginal == 1 && bibTexto);
    grandeTipo = grandeEstado = NULL;
    historicoCorpo = NULL;
    bibEsperar(); }
  printf("ok  max_items: a type status by status, a status with its recorded episodes\n");

  // A status still over the cap with original: no library, nothing saved,
  // and no request after it (the other statuses, the other types).
  { bibEsperar();
    simkl_esquecer();
    free(bibTexto); bibTexto = NULL;
    grandeTipo = "shows"; grandeEstado = "plantowatch"; grandeSempre = 1;
    pedidosEstado = pedidosOriginal = 0;
    assert(!simkl_lista_corpo("shows", "watching"));
    assert(pedidosEstado == 3 && pedidosOriginal == 1 && !bibTexto);
    grandeTipo = grandeEstado = NULL; grandeSempre = 0;
    bibEsperar();
    simkl_esquecer(); }
  printf("ok  max_items even with original: no library, nothing saved\n");

  // Plan to Watch confidence for destructive removals: only a complete parse
  // of a copy checked with Simkl in this session is conclusive. The output cap
  // does not truncate the membership scan, which reads the full filtered lists;
  // a saved copy kept because activities are unavailable is only a cache: it
  // can feed the UI, never prove absence.
  { CatItem v[12];
    int completo = -1;
    tokenAtual = TOKEN;
    bibEsperar();
    simkl_esquecer();
    free(bibTexto); bibTexto = NULL;
    // 4: a massa compartilhada de simkl_cw ganhou Cyberpunk (#714) — presente
    // na listagem Plan to Watch independentemente de entrar ou nao no CW.
    assert(simkl_plantowatch(v, 12) == 4);
    assert(simkl_plantowatch_pronto() && simkl_plantowatch_conclusivo());
    assert(simkl_plantowatch(v, 3) == 3); // com teto 3, ainda corta em 3
    assert(simkl_plantowatch_pronto() && simkl_plantowatch_conclusivo());
    assert(simkl_plantowatch_remocao_provada("tt1160419"));
    assert(simkl_plantowatch(v, 12) == 4);
    assert(simkl_plantowatch_conclusivo());

    r = bibListaEx("{\"shows\":[{\"status\":\"plantowatch\",\"show\":{}},"
                   "{\"status\":\"plantowatch\"", "shows", "plantowatch", &completo);
    assert(r && !completo);
    free(r);
    completo = -1;
    r = bibListaEx("{\"shows\":[]}", "shows", "plantowatch", &completo);
    assert(r && completo);
    free(r);

    assert(bibTexto);
    bibEsperar();
    simkl_esquecer();
    atividadesFalham = 1;
    assert(simkl_plantowatch(v, 12) == 4);
    assert(simkl_plantowatch_pronto() && !simkl_plantowatch_conclusivo());
    assert(simkl_na_plantowatch("tt1160419"));
    assert(simkl_lista_tipo("tt1160419", "movie", 0) == 0);
    atividadesFalham = 0;
    pthread_mutex_lock(&trava);
    bibTentarApos = 0;
    pthread_mutex_unlock(&trava);
    assert(simkl_plantowatch(v, 12) == 4);
    assert(simkl_plantowatch_conclusivo());
    bibEsperar();
    simkl_esquecer(); }
  printf("ok  plantowatch confidence: current complete read only; stale cache inconclusive\n");

  // Com mais de 400 entradas o cache interno trunca a lista e nao prova
  // ausencia. Mas um titulo visivel dentro das 400 primeiras entradas de uma
  // copia fresca/integra esta comprovadamente presente, entao a remocao dele
  // nao depende da lista inteira caber no cache.
  { CatItem v[4];
    size_t cap = 1024 + 401 * 150;
    char *grande = malloc(cap), *p = grande;
    size_t resto = cap;
    int w;
    assert(grande);
    w = snprintf(p, resto, "{\"shows\":[");
    p += w; resto -= (size_t)w;
    for (int i = 0; i < 401; i++) {
      w = snprintf(p, resto, "%s{\"status\":\"plantowatch\",\"show\":{\"title\":\"Ficticio %d\",\"ids\":{\"simkl\":%d,\"imdb\":\"tt%07d\"}}}",
                   i ? "," : "", i, 7000000 + i, 7000000 + i);
      p += w; resto -= (size_t)w;
    }
    snprintf(p, resto, "],\"anime\":[],\"movies\":[]}");
    tokenAtual = TOKEN;
    bibEsperar();
    simkl_esquecer();
    free(bibTexto); bibTexto = NULL;
    historicoCorpo = grande;
    assert(simkl_plantowatch(v, 4) >= 1);
    assert(simkl_plantowatch_pronto());
    assert(!simkl_plantowatch_conclusivo());
    assert(simkl_na_plantowatch("tt7000000"));
    assert(simkl_plantowatch_remocao_provada("tt7000000"));
    assert(simkl_lista_tipo("tt7000000", "series", 0) == 1);
    assert(esperarEscrita() == SMK_OP_CONFIRMADA);
    historicoCorpo = NULL;
    free(grande);
    bibEsperar();
    simkl_esquecer(); }
  printf("ok  plantowatch >400: presenca fresca/integra permite remover o titulo\n");

  // POST automatico de nota do Diario: falha de entrega devolve a vez ao
  // journal (`liberar`), nunca conclui a pendencia duravel. Sucesso conclui.
  { static const char vinculo[] = VINCULO_NOTA_TESTE;
    tokenAtual = TOKEN;
    ratingPostStatus = 500;
    assert(simkl_avaliar_rev("tt1234567", "movie", 8, 2, 88, "dono", vinculo, 0));
    assert(esperarNotaSimkl(&notaSimklLiberada));
    assert(atomic_load_explicit(&notaSimklConcluida, memory_order_acquire) == 0 &&
           atomic_load_explicit(&notaSimklLiberada, memory_order_acquire) == 1);
    ratingPostStatus = 200;
    assert(simkl_avaliar_rev("tt1234567", "movie", 8, 2, 89, "dono", vinculo, 0));
    assert(esperarNotaSimkl(&notaSimklConcluida));
    assert(atomic_load_explicit(&notaSimklConcluida, memory_order_acquire) == 1 &&
           atomic_load_explicit(&notaSimklLiberada, memory_order_acquire) == 1);
    ratingPostStatus = 0; }
  printf("ok  failed automatic rating POST is released, successful POST concludes\n");

  printf("simkl_biblioteca: tudo ok\n");
  return 0;
}
