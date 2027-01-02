// An episode just finished, and the Simkl library on this TV: Continue watching is
// built when the player closes, before Simkl has taken the stop, and the Library
// reads the same copy. A fake Simkl whose lists move when the stop arrives, or late.
// The stubs are simkl_scrobble.c's; the network is this file's.
#define main scrobbleMain
#define rede_postar_st postarVelho
#define rede_baixar_st baixarVelho
#define rede_baixar_st_retry retryVelho
#define rede_pedir pedirVelho
#define trakt_enfeitar_lote_sessao enfeitarVelho
#include "simkl_scrobble.c"
#undef main
#undef rede_postar_st
#undef rede_baixar_st
#undef rede_baixar_st_retry
#undef rede_pedir
#undef trakt_enfeitar_lote_sessao

int trakt_enfeitar_lote_sessao(CatItem *saida, int n, uint64_t sessao) { (void)saida; (void)sessao; return n; }

static pthread_mutex_t servidor = PTHREAD_MUTEX_INITIALIZER;
static int vistos = 1, naLista = 1;      // episodes of 3: taken by Simkl, and shown in its lists
static int atraso;                       // checks that still see the old lists
static int pausas;                       // moves the playback date only
static int stopMs;                       // how long a stop takes
static int nAtiv, nDelta, deltaFalha;
static int ativMs;                       // the next check answers what it saw, this much later

char *rede_postar_st(const char *url, int s, const char *const *cab, const char *corpo, int *st) {
  (void)s; (void)cab; (void)corpo;
  if (strstr(url, "/scrobble/stop")) {
    if (stopMs) usleep((useconds_t)stopMs * 1000);
    pthread_mutex_lock(&servidor);
    if (vistos < 3) vistos++;
    if (!atraso) naLista = vistos;
    pthread_mutex_unlock(&servidor);
  } else if (strstr(url, "/scrobble/")) {
    pthread_mutex_lock(&servidor); pausas++; pthread_mutex_unlock(&servidor);
  }
  *st = 201;
  return strdup("{\"id\":1}");
}
char *rede_baixar_st(const char *url, int s, const char *const *cab, int *st) {
  char *r = malloc(2000);
  (void)s; (void)cab;
  *st = 200;
  pthread_mutex_lock(&servidor);
  if (strstr(url, "/sync/activities")) {
    nAtiv++;
    snprintf(r, 2000, "{\"all\":\"2027-01-01T10:%02d:%02dZ\",\"tv_shows\":{\"all\":\"x\",\"playback\":\"2027-01-01T09:00:%02dZ\","
             "\"plantowatch\":null,\"watching\":\"2027-01-01T10:%02d:00Z\",\"completed\":null,\"hold\":null,\"dropped\":null,\"removed_from_list\":null},"
             "\"anime\":{\"all\":null},\"movies\":{\"all\":null}}", naLista, pausas, pausas, naLista);
    if (atraso && naLista != vistos && !--atraso) naLista = vistos;   // from the next one on
  } else if (strstr(url, "/sync/playback")) {
    snprintf(r, 2000, "[]");
  } else if (strstr(url, "/sync/all-items")) {
    char prox[24] = "null";
    if (strstr(url, "date_from=")) { nDelta++; if (deltaFalha) { deltaFalha--; *st = 500; } }
    if (naLista < 3) snprintf(prox, sizeof prox, "\"S01E%02d\"", naLista + 1);
    if (strstr(url, "/anime") || strstr(url, "/movies")) snprintf(r, 2000, "{}");
    else snprintf(r, 2000, "{\"shows\":[{\"status\":\"watching\",\"last_watched_at\":\"2027-01-01T10:%02d:00Z\",\"next_to_watch\":%s,"
                  "\"watched_episodes_count\":%d,\"total_episodes_count\":3,\"not_aired_episodes_count\":0,"
                  "\"show\":{\"title\":\"Show\",\"year\":2022,\"ids\":{\"simkl\":7,\"imdb\":\"tt9000001\"}}}]}", naLista, prox, naLista);
  } else snprintf(r, 2000, "{}");
  int demora = strstr(url, "/sync/activities") ? ativMs : 0;
  if (demora) ativMs = 0;
  pthread_mutex_unlock(&servidor);
  if (demora) usleep((useconds_t)demora * 1000);
  return r;
}

char *rede_baixar_st_retry(const char *u, int s, const char *const *c, int *st, int *ra) { if (ra) *ra = 0; return rede_baixar_st(u, s, c, st); }
int rede_pedir(const RedePedido *p, RedeResposta *r) {
  memset(r, 0, sizeof *r);
  r->corpo = rede_baixar_st(p->url, 20, p->cabecalhos, &r->status);
  return 1;
}

static void carga(void) { for (int i = 0; i < 2000 && simkl_biblioteca_carregando(); i++) usleep(5000); assert(!simkl_biblioteca_carregando()); }
// Episodes watched in the copy on this TV.
static int naCopia(void) {
  char *l = simkl_lista_corpo("shows", "watching"), *p = l ? strstr(l, "\"watched_episodes_count\":") : NULL;
  int n = p ? atoi(p + 25) : -1;
  free(l);
  return n;
}
// simkl.c calls it between its two reads (SMK_TESTE_ENTRE).
static int entre;
void simklEntre(void) { if (entre) { entre = 0; esperar(); } }
static char proximo[64];
static long fileiraMs;   // how long the last row took
static void fileira(void) {
  static CatItem v[16];
  struct timespec t0, t1;
  clock_gettime(CLOCK_MONOTONIC, &t0);
  int n = simkl_continuar(v, 16);
  clock_gettime(CLOCK_MONOTONIC, &t1);
  fileiraMs = (t1.tv_sec - t0.tv_sec) * 1000 + (t1.tv_nsec - t0.tv_nsec) / 1000000;
  snprintf(proximo, sizeof proximo, "%s", n ? v[0].imdb : "");
}
// The end of an episode, as the player sends it, and the row built on leaving.
static void terminar(int ep) {
  char id[32];
  snprintf(id, sizeof id, "tt9000001:1:%d", ep);
  assert(simkl_scrobble(SCR_EV_TOCANDO, id, 100, 1750, 100, 0) == SCR_START);
  esperar();
  usleep(SMK_SCR_ESPACO_MS * 1000);
  assert(simkl_scrobble(SCR_EV_PAUSOU, id, 1750, 1750, 1700, 0) == SCR_PAUSE);
  usleep(60 * 1000);   // on its way: the stop goes out after Simkl's pause between two
  assert(simkl_scrobble(SCR_EV_SAIU, id, 1750, 1750, 1700, 1) == SCR_STOP);
  fileira();
}
static void recomecar(void) {
  esperar(); carga();
  pthread_mutex_lock(&servidor); vistos = naLista = 1; atraso = stopMs = deltaFalha = 0; pthread_mutex_unlock(&servidor);
  simkl_esquecer(); simkl_biblioteca_iniciar(); carga(); fileira();
  assert(!strcmp(proximo, "tt9000001:1:2"));
}
// What the Library does on opening. Returns the checks it took.
static int abrir(void) { int a = nAtiv; simkl_biblioteca_renovar(); carga(); return nAtiv - a; }

int main(void) {
  snprintf(disco, sizeof disco, "%s", getenv("SIMKL_TEST_DIR"));
  tokenAtual = TOKEN;

  // The row built on leaving has the episode: one check, no second build.
  recomecar();
  int a = nAtiv;
  terminar(2);
  assert(!strcmp(proximo, "tt9000001:1:3") && nAtiv - a == 1);
  terminar(3);
  assert(!proximo[0] && naCopia() == 3);
  a = nAtiv;
  assert(!abrir() && !abrir() && nAtiv == a);   // nothing sent since: the Library asks nothing
  OK("finished, and the row built on leaving the player has it");

  // Simkl takes the stop but its lists move later: the next check, whoever asks.
  recomecar();
  atraso = 1;
  terminar(2);
  assert(!strcmp(proximo, "tt9000001:1:2"));
  simkl_biblioteca_iniciar(); carga();
  assert(naCopia() == 2);
  OK("lists that move after the stop: found by the next check");

  // Simkl takes the stop between the two questions "is one on its way?" and "was
  // one taken?": the row and the Library still check.
  for (int lib = 0; lib < 2; lib++) {
    recomecar();
    stopMs = 200;
    simkl_scrobble(SCR_EV_SAIU, "tt9000001:1:2", 1750, 1750, 1700, 1);
    entre = 1;
    a = nAtiv;
    if (lib) abrir(); else fileira();
    assert(!entre && nAtiv - a == 1 && naCopia() == 2);
  }
  OK("a stop taken between the two reads");

  // A check already running, that asked before the stop: the row takes another.
  recomecar();
  ativMs = 700;
  a = nAtiv;
  simkl_biblioteca_iniciar();
  for (int i = 0, n = a; i < 400 && n == a; i++) {
    usleep(5000);
    pthread_mutex_lock(&servidor); n = nAtiv; pthread_mutex_unlock(&servidor);
  }
  simkl_scrobble(SCR_EV_SAIU, "tt9000001:1:2", 1750, 1750, 1700, 1);
  fileira();
  assert(!strcmp(proximo, "tt9000001:1:3") && nAtiv - a == 2);
  OK("a check that was running before the stop");

  // A stop slower than the wait: the row does not hang, the Library finds it.
  recomecar();
  stopMs = 1500;
  terminar(2);
  assert(!strcmp(proximo, "tt9000001:1:2"));
  assert(fileiraMs < 1400);   // the wait is 900 here
  esperar();
  assert(abrir() == 1 && naCopia() == 2);
  OK("a slow stop: the row does not wait for ever, and the Library finds it");

  // The stop still on its way when the Library opens: that check waits for it.
  recomecar();
  stopMs = 200;
  simkl_scrobble(SCR_EV_SAIU, "tt9000001:1:2", 1750, 1750, 1700, 1);
  assert(abrir() == 1 && naCopia() == 2);
  OK("the Library opened before Simkl answered");

  // Watched before (a rewatch): the lists do not move, and nobody keeps asking.
  recomecar();
  vistos = naLista = 3; simkl_esquecer(); simkl_biblioteca_iniciar(); carga(); fileira();
  a = nAtiv;
  terminar(3);
  for (int i = 0; i < 3; i++) abrir();
  assert(nAtiv - a == 1);
  OK("lists that do not move: one check");

  // A download that fails keeps the need for one.
  recomecar();
  deltaFalha = 1;
  terminar(2);
  assert(!strcmp(proximo, "tt9000001:1:2"));
  assert(abrir() == 1 && naCopia() == 2);
  OK("a failed download is tried again");

  // No Simkl.
  esperar(); carga();
  tokenAtual = ""; credGeracao++; simkl_esquecer();
  assert(!abrir());
  puts("simkl_fim: ok");
  return 0;
}
