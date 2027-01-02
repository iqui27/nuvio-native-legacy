// Offline Simkl API-shaped fixtures exercise the actual CW merge.
#define SIMKL_ANIME_FIXTURE
#define main simkl_existing_main
#define trakt_enfeitar_lote fixture_enfeitar_lote
#define trakt_enfeitar_lote_sessao fixture_enfeitar_lote_sessao
#define rede_baixar_st_retry previous_retry
#define rede_pedir previous_request
#define rede_resposta_limpar previous_response_clear
#include "simkl_cw.c"
#undef rede_baixar_st_retry
#undef rede_pedir
#undef rede_resposta_limpar
#undef main
#undef trakt_enfeitar_lote
#undef trakt_enfeitar_lote_sessao

#include "metaprov.h"
const char *metaprov_idioma(void) { return "en"; }
char *metaprov_meta_cinemeta_com(const char *t, const char *id, int s, MetaprovGet g, void *ctx, MetaprovCineResult *result) {
  (void)t; (void)id; (void)s; (void)g; (void)ctx;
  if (result) *result = METAPROV_CINE_RETRY;
  return NULL;
}
unsigned int SDL_GetTicks(void) { return 0; }
void marco(const char *m) { (void)m; }
char *rede_baixar(const char *u, int s) { (void)u; (void)s; return NULL; }
int cwo_conta_a_seguir(const char *id) { (void)id; return 0; }
void cwo_conta_trocar(const char *a, const char *b) { (void)a; (void)b; }
static char estreiaId[64]; static long long estreiaMs;
void cwo_marcar_estreia(const char *id, long long ms) { snprintf(estreiaId, sizeof estreiaId, "%s", id); estreiaMs = ms; }
int cwo_virada_aceita(long long e, long long a) { (void)e; (void)a; return 1; }
int ajustes_tmdb_cw(void) { return 0; }
const char *desc_chave_tmdb(void) { return ""; }
const char *desc_tmdb_idioma(void) { return "en"; }
char *metaprov_meta(const char *tipo, const char *id, int seg, int *prov) {
  (void)tipo; (void)id; (void)seg; (void)prov; return NULL;
}
void metaprov_duracao(char *s, size_t n) { (void)s; (void)n; }

// A public anime page: asked for without the account.
static int publicos, comConta;
static char *animePublico(const char *u, const char *const *c, int *st) {
  publicos++;
  for (; *c; c++) if (strstr(*c, "uthorization") || strstr(*c, TOKEN)) comConta++;
  if (strstr(u, TOKEN)) comConta++;
  *st = strstr(u, "/anime/404") ? 404 : 200;
  return strdup("{}");
}
char *rede_baixar_st_retry(const char *u, int s, const char *const *c, int *st, int *retry) {
  *retry = 0;
  if (strstr(u, "/anime/")) return animePublico(u, c, st);
  return rede_baixar_st(u, s, c, st);
}
int rede_pedir(const RedePedido *p, RedeResposta *r) {
  (void)p; r->erro = REDE_INDISPONIVEL; return 0;
}
void rede_resposta_limpar(RedeResposta *r) { (void)r; }

// Nothing here reads the art's sheet to number an episode any more.
char *fichameta_ler(const char *key, long ttl) { (void)key; (void)ttl; return NULL; }
void fichameta_gravar(const char *key, const char *body) { (void)key; (void)body; }

// simklprox.c, fake: what it is asked, and what it answers.
#include "simklprox.h"
#include <pthread.h>
static pthread_mutex_t pm = PTHREAD_MUTEX_INITIALIZER;
#include <unistd.h>
static int perguntas, salvos, temSalvo, responde;
static int demora, guarda, refeitas;   // ms an answer takes, whether it is saved, builds asked for
static int vencido, semNumero;         // the saved answer ran out; the new one is "no number"
static int soVencido;                  // the other show's holds: only One Piece's is asked for
void desc_refazer_continuar(void) { pthread_mutex_lock(&pm); refeitas++; pthread_mutex_unlock(&pm); }
#define SOB(...) { pthread_mutex_lock(&pm); __VA_ARGS__ pthread_mutex_unlock(&pm); }
static int lerSob(int *v) { pthread_mutex_lock(&pm); int x = *v; pthread_mutex_unlock(&pm); return x; }
static struct { char imdb[24], titulo[122], data[40]; long long simkl; int numero, n, ultimo; unsigned visto; SimklepsPar tvdb; } pergunta[16];
static unsigned vistoSalvo;   // of tt950, when its saved answer was asked for
static const char *listaData = "";
static int fotos; static char fotoDe[400];
void arte_reserva_still(const char *imdb, int t, int e, const char *foto, int absoluto, const char *data) {
  fotos++;
  snprintf(fotoDe, sizeof fotoDe, "%s %d %d %s %d %s", imdb, t, e, foto, absoluto, data);
}
int simklprox_salvo(const char *imdb, long long simkl, int numero, unsigned visto, SimklProx *r) {
  SOB(if (!strcmp(imdb, "tt950")) vistoSalvo = visto;)
  memset(r, 0, sizeof *r);
  if (!lerSob(&temSalvo)) {
    if (lerSob(&soVencido) && strcmp(imdb, "tt0388629")) return 1;
    if (lerSob(&vencido) && !strcmp(imdb, "tt0388629")) { r->t = 22; r->e = lerSob(&vencido) == 2 ? 37 : 38; snprintf(r->foto, sizeof r->foto, "https://a.example/38.jpg"); r->absoluto = 1122; }
    return 0;
  }
  if (lerSob(&semNumero)) return 1;
  assert(!strcmp(imdb, "tt0388629") ? simkl == 38636 && numero == 1123 : 1);
  pthread_mutex_lock(&pm); salvos++; pthread_mutex_unlock(&pm);
  if (!strcmp(imdb, "tt0388629")) { r->t = 22; r->e = 38; snprintf(r->foto, sizeof r->foto, "https://a.example/38.jpg"); SOB(snprintf(r->data, sizeof r->data, "%s", listaData);) r->absoluto = 1122; }
  return 1;
}
int simklprox_resolver(const SimklProxPedido *p, SimklProx *r) {
  memset(r, 0, sizeof *r);
  pthread_mutex_lock(&pm);
  if (!responde) { pthread_mutex_unlock(&pm); return 0; }
  assert(perguntas < 16);
  snprintf(pergunta[perguntas].imdb, 24, "%s", p->imdb);
  snprintf(pergunta[perguntas].titulo, 122, "%s", p->titulo);
  snprintf(pergunta[perguntas].data, 40, "%s", p->data);
  pergunta[perguntas].simkl = p->simkl;
  pergunta[perguntas].numero = p->numero;
  pergunta[perguntas].visto = p->visto;
  pergunta[perguntas].n = p->n;
  pergunta[perguntas].ultimo = p->ultimo;
  pergunta[perguntas].tvdb = p->ultimo >= 0 ? p->eps[p->ultimo].tvdb : (SimklepsPar){0, 0};
  perguntas++;
  int ms = demora;
  pthread_mutex_unlock(&pm);
  if (ms) {
    usleep((useconds_t)ms * 1000);
    pthread_mutex_lock(&pm); if (guarda) temSalvo = 1; pthread_mutex_unlock(&pm);
  }
  if (!responde || lerSob(&semNumero) || strcmp(p->imdb, "tt0388629")) return 0;
  r->t = 22; r->e = 1123;
  snprintf(r->titulo, sizeof r->titulo, "The list's title");
  snprintf(r->data, sizeof r->data, "2025-04-05T00:00:00.000Z");
  return 1;
}

// simklnova.c, fake: the cards it has, and what its look is given.
#include "simklnova.h"
static SimklNova novas_[70]; static int nNovas, passadas, avisa, passadaMs, vivoNoFim, epsNova, ped404, tocandoAgora;
static const char *tirado = "";
static SimklNovaItem itensVistos[16]; static int nItensVistos;
static int novaCartoes(const SimklNovaItem *it, int n, SimklNova *v, int max) {
  nItensVistos = n < 16 ? n : 16;
  memcpy(itensVistos, it, (size_t)nItensVistos * sizeof *it);
  int k = lerSob(&nNovas);
  if (k > max) k = max;
  memcpy(v, novas_, (size_t)k * sizeof *v);
  return k;
}
static int titMontados, titProx, titVivo;
static void *titMontar(const char *lib, const SimklNova *prox, int n) {
  assert(strstr(lib, "tt0388629") && (!n || prox[0].imdb[0]));
  SOB(titMontados++; titProx = n;)
  return malloc(1);
}
static void titPublicar(void *l) { SOB(titVivo = l != NULL;) free(l); }
static void novaPassar(const SimklNovaItem *it, int n, const SimklNovaFontes *f) {
  static const long long quais[] = { 38636, 50 };
  SimklepsEp *eps = NULL;
  int st = 0, k = f->vistos(f->ctx, quais, 2, &eps);
  char *a = f->pedir(f->ctx, "/anime/38636", &st), *b = f->pedir(f->ctx, "/anime/404", &st);
  assert(n > 0 && it[0].simkl > 0 && f->fios == 3 && (!a || st == 404) && !b);
  usleep((useconds_t)lerSob(&passadaMs) * 1000);
  SOB(passadas++; epsNova = k; ped404 = st == 404;)
  int vivo = f->vivo(f->ctx);
  SOB(vivoNoFim = vivo;)
  if (lerSob(&avisa)) f->avisar(f->ctx);
  free(eps); free(a); free(b);
}
static int novaOculto(const char *imdb, long long ms) { assert(ms > 0); return !strcmp(imdb, tirado); }
static int novaTocando(void) { return lerSob(&tocandoAgora); }
static int mostraFuturos = 1;
static int novaNaoExibidos(void) { return mostraFuturos; }
static SimklNova nova(const char *imdb, int t, int e, const char *visto, const char *estreia) {
  SimklNova n = {0};
  snprintf(n.imdb, sizeof n.imdb, "%s", imdb);
  snprintf(n.titulo, sizeof n.titulo, "Show %s", imdb);
  n.ano = 2022; n.vistoMs = js_ms_iso(visto); n.estreiaMs = js_ms_iso(estreia);
  n.quandoMs = n.estreiaMs > n.vistoMs && n.estreiaMs <= (long long)time(NULL) * 1000 ? n.estreiaMs : n.vistoMs;
  n.r.t = t; n.r.e = e; n.r.absoluto = 11;
  snprintf(n.r.titulo, sizeof n.r.titulo, "First of %s", imdb);
  snprintf(n.r.data, sizeof n.r.data, "%s", estreia);
  return n;
}

// simklvisto.c, fake: told once the library is gone, and only then.
static int semMarcas;
void simklvisto_esquecer(void) {
  SimklepsEp *e; long long *m;
  assert(simkl_eps_vistos("tt0388629", &e, &m, 1) == -1);
  semMarcas++;
}

int main(void) {
  // A bare number is Simkl's own count, not a season and episode of any list:
  // the reader leaves the card without one.
  CatItem mapped[1];
  assert(simkl_ler_assistindo("{\"anime\":[{\"next_to_watch\":\"E26\","
    "\"anime\":{\"title\":\"Attack on Titan\",\"ids\":{\"imdb\":\"tt2560140\"}}}]}", mapped, 1) == 1);
  assert(!strcmp(mapped[0].imdb, "tt2560140") && mapped[0].temporada == 0 && mapped[0].episodio == 0);
  static const char fixture[] =
    "{\"anime\":["
    "{\"last_watched\":\"E1122\",\"next_to_watch\":\"E1123\","
    "\"last_watched_at\":\"2026-01-22T21:00:00Z\",\"status\":\"watching\","
    "\"anime\":{\"title\":\"One Piece\",\"ids\":{\"simkl\":38636,\"mal\":21,\"anidb\":69,\"tmdb\":37854,\"imdb\":\"tt0388629\"}}},"
    "{\"last_watched\":\"S01E1122\",\"next_to_watch\":\"S01E1123\","
    "\"anime\":{\"title\":\"One Piece duplicate\",\"ids\":{\"imdb\":\"tt0388629\"}}},"
    "{\"last_watched\":\"E5\",\"next_to_watch\":\"E6\","
    "\"anime\":{\"title\":\"TMDB only\",\"ids\":{\"simkl\":8,\"tmdb\":123}}},"
    "{\"last_watched\":\"E9\",\"next_to_watch\":\"E10\","
    "\"anime\":{\"title\":\"Other TMDB\",\"ids\":{\"simkl\":9,\"tmdb\":456}}},"
    "{\"last_watched\":\"E1\",\"next_to_watch\":\"E2\","
    "\"anime\":{\"title\":\"Simkl only\",\"ids\":{\"simkl\":10,\"mal\":11,\"anidb\":12}}},"
    "{\"last_watched\":\"E1122\",\"next_to_watch\":null,"
    "\"anime\":{\"title\":\"Caught up\",\"ids\":{\"simkl\":11}}}]}";
  CatItem v[16];
  tokenAtual = TOKEN;
  PLAYBACK = "[]";
  WATCHING = "{\"shows\":[]}";
  WATCHING_ANIME = fixture;
  int n = simkl_continuar(v, 16);
  // #714: Cyberpunk (plantowatch COM historico, last_watched_at mais recente)
  // entra primeiro, no episodio T2E1; os absolutos seguem como antes.
  assert(n == 5);
  assert(!strcmp(v[0].imdb, "tt12590266:2:1") && v[0].temporada == 2 && v[0].episodio == 1);
  const char *expected[] = {"tt0388629", "tmdb:123", "tmdb:456", "simkl:10"};
  for (int i = 1; i < n; i++) {
    assert(!strcmp(v[i].imdb, expected[i - 1]));
    assert(!strcmp(v[i].tipo, "series") && v[i].progresso == 0);
    assert(simkl_e_a_seguir(v[i].imdb));
  }
  for (int i = 1; i < n; i++) assert(v[i].temporada == 0 && v[i].episodio == 0);
  assert(v[1].tmdb == 37854);
  assert(v[2].tmdb == 123 && v[3].tmdb == 456);
  // Simkl anime uses bare absolute numbers too. Prime bodies, then reuse them
  // with unchanged activities: the shared library is checked, not downloaded.
  simkl_esquecer();
  (void)simkl_continuar(v, 16);
  int requests = totalBatidas();
  n = simkl_continuar(v, 16);
  assert(totalBatidas() == requests + 1); // activities only, library is current
  assert(n == 5);
  for (int i = 1; i < n; i++) {
    assert(!strcmp(v[i].imdb, expected[i - 1]));
    assert(simkl_e_a_seguir(v[i].imdb));
    assert(v[i].temporada == 0 && v[i].episodio == 0); // unknown provider mapping
  }
  assert(v[1].tmdb == 37854);
  assert(simkl_ler_assistindo("{\"anime\":[{\"next_to_watch\":\"1123\","
    "\"anime\":{\"ids\":{\"imdb\":\"tt0388629\"}}}]}", mapped, 1) == 1);
  assert(simkl_ler_assistindo("{\"anime\":[{\"next_to_watch\":null,"
    "\"anime\":{\"ids\":{\"imdb\":\"tt0388629\"}}}]}", mapped, 1) == 0);

  // THE NEXT EPISODE'S NUMBER. Two seasons of one show are being watched (the
  // last one watched counts), with their watched episodes, a show Simkl gives
  // no title for, and one without an IMDb id.
#define SHOW(t, i, s) "\"show\":{\"title\":\"" t "\",\"ids\":{\"simkl\":" s ",\"imdb\":\"" i "\"}}"
#define EP(n, tv, tm) "{\"number\":" n ",\"watched_at\":\"2026-01-01T10:00:00Z\",\"tvdb\":" tv ",\"tmdb\":" tm "}"
  static const char dois[] = "{\"anime\":["
    "{\"next_to_watch\":\"E3\",\"last_watched_at\":\"2025-01-01T10:00:00Z\"," SHOW("Old season", "tt0388629", "50") ","
    "\"seasons\":[{\"number\":1,\"episodes\":[" EP("2", "{\"season\":1,\"episode\":2}", "{\"season\":1,\"episode\":2}") "]}]},"
    "{\"next_to_watch\":\"E1123\",\"last_watched_at\":\"2026-01-22T21:00:00Z\","
    "\"next_to_watch_info\":{\"title\":\"The World Shakes!\",\"episode\":1123,\"date\":\"2025-04-05T23:15:00+09:00\"},"
    SHOW("One Piece", "tt0388629", "38636") ",\"seasons\":["
    "{\"number\":0,\"episodes\":[" EP("1122", "{\"season\":0,\"episode\":9}", "null") "]},"
    "{\"number\":1,\"episodes\":["
    EP("1121", "{\"season\":22,\"episode\":36}", "{\"season\":22,\"episode\":1121}") ","
    EP("1122", "{\"season\":22,\"episode\":37}", "{\"season\":22,\"episode\":1122}") "]}]},"
    "{\"next_to_watch\":\"E2\",\"last_watched_at\":\"2026-01-21T21:00:00Z\"," SHOW("No number", "tt7", "7") "},"
    "{\"next_to_watch\":\"E6\",\"last_watched_at\":\"2026-01-20T21:00:00Z\","
    "\"show\":{\"title\":\"TMDB only\",\"ids\":{\"simkl\":8,\"tmdb\":123}}}]}";
  WATCHING_ANIME = dois;
  simkl_esquecer();
  free(bibTexto); bibTexto = NULL;
  perguntas = 0; responde = 1;
  n = simkl_continuar(v, 16);
  assert(n == 4);   // and Cyberpunk
  assert(!strcmp(v[1].imdb, "tt0388629:22:1123") && v[1].temporada == 22 && v[1].episodio == 1123);
  assert(!strcmp(v[1].titulo, "One Piece") && !strcmp(v[1].nomeEpisodio, "The list's title"));
  assert(simkl_e_a_seguir("tt0388629:22:1123") && !simkl_e_a_seguir("tt0388629"));
  assert(!strcmp(v[2].imdb, "tt7") && v[2].episodio == 0 && simkl_e_a_seguir("tt7"));
  assert(!strcmp(v[3].imdb, "tmdb:123"));
  // The hour it airs is Simkl's.
  assert(!strcmp(estreiaId, "tt0388629:22:1123") && estreiaMs == js_ms_iso("2025-04-05T14:15:00Z"));
  assert(perguntas == 2);
  for (int i = 0; i < 2; i++) {
    if (!strcmp(pergunta[i].imdb, "tt7")) { assert(pergunta[i].numero == 2 && pergunta[i].n == 0 && pergunta[i].ultimo == -1 && !pergunta[i].titulo[0]); continue; }
    assert(!strcmp(pergunta[i].imdb, "tt0388629") && pergunta[i].simkl == 38636 && pergunta[i].numero == 1123);
    // Every entry's episodes (two are the shared fixture's), and the last one is
    // this entry's regular E1122.
    assert(pergunta[i].n == 6 && pergunta[i].tvdb.t == 22 && pergunta[i].tvdb.e == 37);
    assert(!strcmp(pergunta[i].titulo, "The World Shakes!") && !strcmp(pergunta[i].data, "2025-04-05T23:15:00+09:00"));
  }
  // Saved answers: nothing is worked out again.
  temSalvo = 1; perguntas = 0;
  n = simkl_continuar(v, 16);
  assert(n == 4 && salvos == 2 && perguntas == 0);
  assert(!strcmp(v[1].imdb, "tt0388629:22:38") && !strcmp(v[1].nomeEpisodio, "The World Shakes!"));
  assert(simkl_e_a_seguir("tt0388629:22:38"));
  // And its picture is known before the card is drawn.
  assert(fotos == 2 && !strcmp(fotoDe, "tt0388629 22 38 https://a.example/38.jpg 1122 "));
  temSalvo = 0;

  // A SLOW ADD-ON does not hold the row: titles only, the answer is saved
  // later, and the row is built again once.
  { struct timespec a, b;
    SOB(perguntas = 0; demora = 900; guarda = 1;)
    clock_gettime(CLOCK_MONOTONIC, &a);
    n = simkl_continuar(v, 16);
    clock_gettime(CLOCK_MONOTONIC, &b);
    long ms = (b.tv_sec - a.tv_sec) * 1000 + (b.tv_nsec - a.tv_nsec) / 1000000;
    assert(ms >= 390 && ms < 850);
    assert(n == 4 && !strcmp(v[1].imdb, "tt0388629") && !v[1].episodio && !lerSob(&refeitas));
    // Built again meanwhile: nothing is asked twice, and there is no wait.
    clock_gettime(CLOCK_MONOTONIC, &a);
    n = simkl_continuar(v, 16);
    clock_gettime(CLOCK_MONOTONIC, &b);
    assert((b.tv_sec - a.tv_sec) * 1000 + (b.tv_nsec - a.tv_nsec) / 1000000 < 300);
    assert(n == 4 && !v[1].episodio && lerSob(&perguntas) == 2);
    usleep(1100000);
    assert(lerSob(&refeitas) == 1);
    n = simkl_continuar(v, 16);
    assert(!strcmp(v[1].imdb, "tt0388629:22:38") && lerSob(&perguntas) == 2);
    usleep(200000);
    assert(lerSob(&refeitas) == 1);
    // One that never gives an answer to save: no build after it, so no loop.
    SOB(temSalvo = guarda = 0; refeitas = perguntas = 0; demora = 600;)
    n = simkl_continuar(v, 16);
    assert(n == 4 && !v[1].episodio);
    usleep(700000);
    assert(!lerSob(&refeitas) && lerSob(&perguntas) == 2);
    // Unlinked, or another profile, before it ends: nothing is built.
    SOB(guarda = 1; demora = 700;)
    n = simkl_continuar(v, 16);
    assert(!v[1].episodio);
    simkl_esquecer();
    usleep(800000);
    assert(!lerSob(&refeitas));
    // An answer that ran out stays on the card while it is asked for again; then
    // the new one, also when that is "no number".
    for (int sem = 0; sem < 2; sem++) {
      SOB(temSalvo = 0; vencido = 2; guarda = 1; semNumero = sem; refeitas = perguntas = 0; demora = 700;)
      n = simkl_continuar(v, 16);
      assert(n == 4 && !strcmp(v[1].imdb, "tt0388629:22:37") && simkl_e_a_seguir(v[1].imdb) && lerSob(&perguntas) == 2);
      usleep(800000);
      assert(lerSob(&refeitas) == 1);
      n = simkl_continuar(v, 16);
      assert(n == 4 && !strcmp(v[1].imdb, sem ? "tt0388629" : "tt0388629:22:38"));
    }
    // The row does not wait for it, and is built again only if it changed.
    for (int caso = 0; caso < 3; caso++) {   // the same, another episode, no number
      SOB(temSalvo = 0; vencido = caso == 1 ? 2 : 1; soVencido = guarda = 1; semNumero = caso == 2; refeitas = perguntas = 0; demora = 300;)
      clock_gettime(CLOCK_MONOTONIC, &a);
      n = simkl_continuar(v, 16);
      clock_gettime(CLOCK_MONOTONIC, &b);
      assert((b.tv_sec - a.tv_sec) * 1000 + (b.tv_nsec - a.tv_nsec) / 1000000 < 200);
      assert(n == 4 && !strcmp(v[1].imdb, caso == 1 ? "tt0388629:22:37" : "tt0388629:22:38") && !lerSob(&refeitas));
      usleep(600000);
      assert(lerSob(&perguntas) == 1 && lerSob(&refeitas) == (caso > 0));
    }
    SOB(vencido = soVencido = semNumero = temSalvo = guarda = demora = 0;) }

  // THE AIR DATE. Simkl's copy can be weeks old: the list's wins when the
  // episode moved, and Simkl's hour is used when it did not.
  { static const struct { const char *lista, *vale; } d[] = {   // Simkl: 14:15 UTC on the 5th
      { "2025-04-05T00:00:00.000Z", "2025-04-05T14:15:00Z" }, { "2025-04-06T00:00:00.000Z", "2025-04-05T14:15:00Z" },
      { "2025-04-19T00:00:00.000Z", "2025-04-19T00:00:00Z" }, { "", "2025-04-05T14:15:00Z" } };
    SOB(temSalvo = 1;)
    for (int i = 0; i < 4; i++) {
      SOB(listaData = d[i].lista;)
      n = simkl_continuar(v, 16);
      assert(n == 4 && !strcmp(estreiaId, "tt0388629:22:38") && estreiaMs == js_ms_iso(d[i].vale));
    }
    SOB(listaData = ""; temSalvo = 0;) }

  // THE NEW SEASONS of finished shows. One out since the show was watched goes
  // by its date; an older one, and one still to come, by when it was watched.
  { SOB(temSalvo = 1;)   // the numbers of the shows being watched are not the subject here
    time_t daqui = time(NULL) + 17 * 86400; struct tm g; char depois[40];
    gmtime_r(&daqui, &g); strftime(depois, sizeof depois, "%Y-%m-%dT00:00:00Z", &g);
    novas_[0] = nova("tt31", 2, 1, "2022-01-01T10:00:00Z", "2026-02-01T00:00:00Z");
    novas_[1] = nova("tt32", 4, 1, "2025-06-01T10:00:00Z", "2022-10-10T00:00:00Z");
    novas_[2] = nova("tt33", 3, 13, "2025-05-01T10:00:00Z", depois);
    novas_[3] = nova("tt0388629", 23, 1, "2025-05-01T10:00:00Z", "2026-02-02T00:00:00Z");   // being watched: no second card
    snprintf(novas_[0].data, sizeof novas_[0].data, "2026-02-01T23:30:00+09:00");
    SOB(nNovas = 4;)
    n = simkl_continuar(v, 16);
    assert(n == 4 && !passadas);   // nobody handed the functions over: as before
    simkl_novas(&(SimklNovas){ novaCartoes, novaPassar, novaOculto, novaTocando, novaNaoExibidos });
    n = simkl_continuar(v, 16);
    const char *ordem[] = { "tt12590266:2:1", "tt31:2:1", "tt0388629:22:38", "tt7", "tmdb:123", "tt32:4:1", "tt33:3:13" };
    assert(n == 7);
    for (int i = 0; i < 7; i++) if (strcmp(v[i].imdb, ordem[i])) { fprintf(stderr, "%d: %s, not %s\n", i, v[i].imdb, ordem[i]); assert(0); }
    assert(v[1].temporada == 2 && v[1].episodio == 1 && v[1].progresso == 0 && !strcmp(v[1].tipo, "series"));
    assert(!strcmp(v[1].titulo, "Show tt31") && !strcmp(v[1].nomeEpisodio, "First of tt31") && !strcmp(v[1].meta, "2022"));
    assert(v[6].retomadoMs == js_ms_iso("2025-05-01T10:00:00Z"));   // never a time still to come
    assert(simkl_e_a_seguir("tt31:2:1") && simkl_e_a_seguir("tt33:3:13") && !simkl_e_a_seguir("tt0388629:23:1"));
    // Its date goes to the row, which can leave out what is not out yet; the hour is Simkl's.
    assert(!strcmp(estreiaId, "tt33:3:13") && estreiaMs == js_ms_iso(depois));
    SOB(nNovas = 1;) n = simkl_continuar(v, 16);
    assert(n == 5 && !strcmp(estreiaId, "tt31:2:1") && estreiaMs == js_ms_iso("2026-02-01T14:30:00Z"));
    // Taken off the row, and nothing watched since: a release does not bring it back.
    tirado = "tt31"; n = simkl_continuar(v, 16); assert(n == 4 && !simkl_e_a_seguir("tt31:2:1"));
    tirado = "";
    // A full row: the oldest go, never what is newer.
    SOB(nNovas = 3;) n = simkl_continuar(v, 3);
    assert(n == 3 && !strcmp(v[0].imdb, ordem[0]) && !strcmp(v[1].imdb, ordem[1]) && !strcmp(v[2].imdb, ordem[2]));
    // One still to come, in a full row: it takes the place of a show that is out,
    // but not when the row leaves out what is not out yet. Nobody gives it back.
    { SimklNova guarda = novas_[0];
      novas_[0] = nova("tt34", 2, 1, "2027-03-01T10:00:00Z", depois);
      SOB(nNovas = 1;)
      for (mostraFuturos = 1; mostraFuturos >= 0; mostraFuturos--) {
        int futuro = 0, fora = 0;
        n = simkl_continuar(v, 4);
        for (int i = 0; i < n; i++) { futuro += !strcmp(v[i].imdb, "tt34:2:1"); fora += !strcmp(v[i].imdb, "tmdb:123"); }
        assert(n == 4 && futuro == mostraFuturos && fora == !mostraFuturos && simkl_e_a_seguir("tt34:2:1") == mostraFuturos);
      }
      // Many still to come do not use up the places of those that are out.
      { static SimklNova antes[70]; memcpy(antes, novas_, sizeof antes);
        for (int i = 0; i < 70; i++) { char id[24]; snprintf(id, sizeof id, "tt9%03d", i); novas_[i] = nova(id, 2, 1, "2027-03-01T10:00:00Z", i < 64 ? depois : "2026-02-01T00:00:00Z"); }
        mostraFuturos = 0; SOB(nNovas = 70;)
        int ha = 0; n = simkl_continuar(v, 16);
        for (int i = 0; i < n; i++) ha += !strncmp(v[i].imdb, "tt9", 3);
        if (ha != 6) { fprintf(stderr, "%d of the 6 that are out\n", ha); assert(0); }
        memcpy(novas_, antes, sizeof antes); SOB(nNovas = 1;) }
      mostraFuturos = 0; novas_[0] = guarda;   // out already: as before
      n = simkl_continuar(v, 16); assert(n == 5 && !strcmp(v[1].imdb, "tt31:2:1"));
      mostraFuturos = 1; }
    // Many shows being watched, and many newer new seasons: those take the free
    // places, and only ten in all when there is none.
    { const char *antes = WATCHING; static char muitas[20000]; static CatItem cheia[64]; static const int vendo[] = { 12, 45 };
      for (int i = 0; i < 70; i++) { char id[24]; snprintf(id, sizeof id, "tt9%03d", i); novas_[i] = nova(id, 2, 1, "2020-01-01T10:00:00Z", "2026-02-01T00:00:00Z"); }
      SOB(nNovas = 70;)
      for (int c = 0; c < 2; c++) {
        size_t k = (size_t)snprintf(muitas, sizeof muitas, "{\"shows\":[");
        for (int i = 0; i < vendo[c]; i++)
          k += (size_t)snprintf(muitas + k, sizeof muitas - k, "%s{\"next_to_watch\":\"S01E05\",\"last_watched_at\":\"2024-01-%02dT%02d:00:00Z\","
            "\"show\":{\"title\":\"W\",\"ids\":{\"imdb\":\"tt8%03d\"}}}", i ? "," : "", 28 - i / 24, 23 - i % 24, i);
        snprintf(muitas + k, sizeof muitas - k, "]}");
        WATCHING = muitas; simkl_esquecer(); free(bibTexto); bibTexto = NULL;
        n = simkl_continuar(cheia, 40);
        int w = 0, nv = 0, outros = 0;
        for (int i = 0; i < n; i++) { if (!strncmp(cheia[i].imdb, "tt8", 3)) w++; else if (!strncmp(cheia[i].imdb, "tt9", 3)) nv++; else outros++; }
        if (n != 40 || (c ? nv != 10 : w != 12) || w + nv + outros != 40) { fprintf(stderr, "%d: %d watching, %d new, %d others\n", c, w, nv, outros); assert(0); }
        // Those that leave are the ones not watched for longest.
        for (int i = 0; i < w; i++) { char id[24]; int ha = 0; snprintf(id, sizeof id, "tt8%03d:1:5", i); for (int j = 0; j < n; j++) ha |= !strcmp(cheia[j].imdb, id); assert(ha); }
      }
      WATCHING = antes; simkl_esquecer(); free(bibTexto); bibTexto = NULL; }

    // THE LIBRARY as it is given.
    { const char *feito = FEITO_ANIME;
      novas_[0] = nova("tt31", 2, 1, "2022-01-01T10:00:00Z", "2026-02-01T00:00:00Z"); SOB(nNovas = 1;)
      FEITO_ANIME = "{\"anime\":["
        "{\"last_watched_at\":\"2027-02-01T10:00:00Z\",\"last_watched\":\"E10\",\"watched_episodes_count\":10,\"anime_type\":\"ova\","
        "\"show\":{\"title\":\"Extra\",\"year\":2023,\"ids\":{\"simkl\":31,\"imdb\":\"tt31\",\"tmdb\":5,\"tmdbtv\":6}}},"
        "{\"last_watched_at\":\"2027-02-01T10:00:00Z\",\"anime_type\":\"movie\"," SHOW("Film", "tt31", "32") "},"
        "{\"status\":\"hold\",\"anime_type\":\"ova\"," SHOW("Bonus", "tt31", "33") ",\"seasons\":[{\"number\":1,\"episodes\":[{\"number\":1,\"watched_at\":\"2027-01-01T10:00:00Z\",\"tvdb\":{\"season\":0,\"episode\":4}}]}]},"
        "{\"status\":\"hold\",\"anime_type\":\"special\"," SHOW("Part", "tt31", "34") ",\"seasons\":[{\"number\":1,\"episodes\":[{\"number\":1,\"watched_at\":\"2027-01-01T10:00:00Z\",\"tvdb\":{\"season\":0,\"episode\":5},\"tmdb\":{\"season\":4,\"episode\":29}}]}]},"
        "{\"status\":\"dropped\",\"anime_type\":\"tv\"," SHOW("Season", "tt31", "35") "}]}";
      simkl_esquecer(); free(bibTexto); bibTexto = NULL;
      n = simkl_continuar(v, 16);
      const SimklNovaItem *e = NULL, *filme = NULL, *vendo = NULL;
      for (int i = 0; i < nItensVistos; i++) { const SimklNovaItem *x = &itensVistos[i]; if (x->simkl == 31) e = x; if (x->simkl == 32) filme = x; if (x->simkl == 38636) vendo = x; }
      assert(e && !strcmp(e->imdb, "tt31") && !strcmp(e->titulo, "Extra") && e->ano == 2023 && e->tmdb == 6 && !e->filme && !e->principal);
      assert(e->estado == SIMKLNOVA_VISTA && e->visto && e->vistoMs == js_ms_iso("2027-02-01T10:00:00Z"));
      assert(filme && filme->filme && vendo && vendo->principal && vendo->estado == SIMKLNOVA_OUTRA);
      for (int i = 0, vistos = 0; i < nItensVistos; i++) {
        const SimklNovaItem *x = &itensVistos[i];
        if (x->simkl == 33 || x->simkl == 34 || x->simkl == 35) { vistos++; assert(x->extra == (x->simkl == 33)); }
        if (i == nItensVistos - 1) assert(vistos == 3);
      }
      FEITO_ANIME = feito; simkl_esquecer(); free(bibTexto); bibTexto = NULL; }

    // THE LOOK runs after the row, one at a time, and asks without the account.
    usleep(400000);
    SOB(passadas = refeitas = 0; passadaMs = 200;) publicos = comConta = 0;
    { struct timespec a, b;
      clock_gettime(CLOCK_MONOTONIC, &a); n = simkl_continuar(v, 16); clock_gettime(CLOCK_MONOTONIC, &b);
      assert((b.tv_sec - a.tv_sec) * 1000 + (b.tv_nsec - a.tv_nsec) / 1000000 < 700 && !lerSob(&passadas)); }
    for (int i = 0; i < 3; i++) (void)simkl_continuar(v, 16);
    usleep(500000);
    assert(lerSob(&passadas) == 1 && publicos == 2 && !comConta && !lerSob(&refeitas));
    assert(lerSob(&epsNova) == 5 && ped404 == 1 && lerSob(&vivoNoFim) == 1);   // both entries' episodes, no other's
    // It found one: the row is built again.
    SOB(avisa = 1;) (void)simkl_continuar(v, 16); usleep(500000);
    assert(lerSob(&refeitas) == 1);
    // Something starts to play: it is told to stop. While it plays none starts.
    SOB(refeitas = passadas = avisa = 0;) (void)simkl_continuar(v, 16); usleep(180000);
    SOB(tocandoAgora = 1;) usleep(300000);
    assert(lerSob(&passadas) == 1 && !lerSob(&vivoNoFim));
    (void)simkl_continuar(v, 16); usleep(500000);
    assert(lerSob(&passadas) == 1);
    SOB(tocandoAgora = 0;)
    // Turned off after the row scheduled a look, before the first request.
    SOB(passadas = 0;)
    (void)simkl_continuar(v, 16);
    proximoTeste = 0;
    usleep(400000);
    assert(!lerSob(&passadas));
    proximoTeste = 1;
    // Turned off during the request: no rebuild from the old answer.
    SOB(avisa = 1;)
    (void)simkl_continuar(v, 16);
    usleep(180000);
    proximoTeste = 0;
    usleep(300000);
    assert(lerSob(&passadas) == 1 && !lerSob(&vivoNoFim) && !lerSob(&refeitas));
    proximoTeste = 1;
    // Unlinked in the middle: it builds nothing. A row built meanwhile, for the
    // other account, is built once more, and has its own look then.
    SOB(passadas = 0; avisa = 1;) (void)simkl_continuar(v, 16); usleep(180000);
    simkl_esquecer(); usleep(300000);
    assert(lerSob(&passadas) == 1 && !lerSob(&refeitas) && !lerSob(&vivoNoFim));
    SOB(passadas = avisa = 0;) (void)simkl_continuar(v, 16); usleep(180000);
    simkl_esquecer(); (void)simkl_continuar(v, 16); usleep(400000);
    assert(lerSob(&passadas) == 1 && lerSob(&refeitas) == 1);
    // "Next episode" off: neither.
    proximoTeste = 0; SOB(passadas = 0;)
    assert(simkl_continuar(v, 16) == 0); usleep(400000);
    assert(!lerSob(&passadas));
    proximoTeste = 1;
    // Paused in the show: its resume card only.
    PLAYBACK = "[{\"id\":6,\"progress\":40,\"paused_at\":\"2027-01-23T10:00:00Z\",\"type\":\"episode\","
      "\"episode\":{\"season\":1,\"number\":2,\"tvdb_season\":1,\"tvdb_number\":2},"
      "\"anime\":{\"title\":\"Show\",\"ids\":{\"simkl\":31,\"imdb\":\"tt31\"}}}]";
    simkl_esquecer();
    n = simkl_continuar(v, 16);
    assert(n == 5 && !strcmp(v[0].imdb, "tt31:1:2") && !simkl_e_a_seguir("tt31:2:1"));
    PLAYBACK = "[]"; usleep(400000);
    simkl_novas(&(SimklNovas){0}); simkl_esquecer();
    SOB(nNovas = passadaMs = temSalvo = refeitas = 0;) }

  // THE WATCHED TITLES (simkltit.h): built from the library when it is loaded,
  // with the new seasons known, and again when a look finds one.
  { usleep(400000);
    simkl_esquecer(); free(bibTexto); bibTexto = NULL;
    simkl_titulos(&(SimklTitulos){ titMontar, titPublicar });
    simkl_novas(&(SimklNovas){ novaCartoes, novaPassar, novaOculto, novaTocando, novaNaoExibidos });
    SOB(nNovas = 1; passadas = refeitas = 0; avisa = 1;)
    (void)simkl_continuar(v, 16); usleep(500000);
    assert(lerSob(&titMontados) >= 2 && lerSob(&titProx) == 1 && lerSob(&titVivo) == 1);
    simkl_esquecer();
    assert(!lerSob(&titVivo));   // forgotten with the library
    // "Next episode" off, and no row asked for: the look runs, only for them.
    proximoTeste = 0; SOB(passadas = refeitas = titMontados = 0;)
    simkl_biblioteca_iniciar(); usleep(700000);
    assert(lerSob(&passadas) == 1 && !lerSob(&refeitas) && lerSob(&titMontados) >= 2 && lerSob(&titVivo) == 1);
    // Another account in the middle of it: its own look follows.
    SOB(passadas = 0;)
    simkl_esquecer(); simkl_biblioteca_iniciar(); usleep(180000);
    simkl_esquecer(); simkl_biblioteca_iniciar(); usleep(900000);
    assert(lerSob(&passadas) == 2 && lerSob(&titVivo) == 1);
    proximoTeste = 1;
    simkl_esquecer();
    simkl_titulos(&(SimklTitulos){0}); simkl_novas(&(SimklNovas){0});
    free(bibTexto); bibTexto = NULL;
    SOB(nNovas = avisa = refeitas = 0;) }

  // THE NEXT SEASON SIMKL MOVED TO WATCHING when the last one ended: nothing
  // watched in it, so no date. It goes by the season just finished.
  { const char *feito = FEITO_ANIME, *vendo = WATCHING_ANIME;
    FEITO_ANIME = "{\"anime\":["
      "{\"last_watched_at\":\"2015-12-21T00:00:00Z\"," SHOW("Season one", "tt4508902", "61") "},"
      "{\"last_watched_at\":\"2026-11-19T21:02:49Z\"," SHOW("Season two", "tt4508902", "62") "}]}";
    WATCHING_ANIME = "{\"anime\":["
      "{\"next_to_watch\":\"E5\",\"last_watched_at\":\"2026-11-03T20:50:45Z\"," SHOW("Older", "tt41", "41") "},"
      "{\"next_to_watch\":\"E1\",\"last_watched_at\":null," SHOW("Never seen", "tt42", "42") "},"
      "{\"next_to_watch\":\"E1\",\"last_watched_at\":null," SHOW("Season three", "tt4508902", "63") "}]}";
    simkl_esquecer(); free(bibTexto); bibTexto = NULL;
    n = simkl_continuar(v, 16);
    int a = -1, b = -1, c = -1;
    for (int i = 0; i < n; i++) { if (!strncmp(v[i].imdb, "tt4508902", 9)) a = i; if (!strncmp(v[i].imdb, "tt41", 4)) b = i; if (!strncmp(v[i].imdb, "tt42", 4)) c = i; }
    assert(a >= 0 && a < b && b < c && c == n - 1 && !v[c].retomadoMs);
    assert(v[a].retomadoMs == js_ms_iso("2026-11-19T21:02:49Z"));
    // A full row keeps it.
    n = simkl_continuar(v, 2);
    assert(n == 2 && (!strncmp(v[0].imdb, "tt4508902", 9) || !strncmp(v[1].imdb, "tt4508902", 9)));
    FEITO_ANIME = feito; WATCHING_ANIME = vendo;
    simkl_esquecer(); free(bibTexto); bibTexto = NULL; }

  // The same for a show with only a TMDB id, and with ids on the entry itself.
  // A film with that TMDB number is another title, and so is another entry.
  { const char *feito = FEITO_ANIME, *vendo = WATCHING_ANIME;
    FEITO_ANIME = "{\"anime\":["
      "{\"last_watched_at\":\"2026-11-19T21:02:49Z\",\"show\":{\"title\":\"T one\",\"ids\":{\"simkl\":71,\"tmdb\":900}}},"
      "{\"last_watched_at\":\"2026-11-18T21:02:49Z\",\"title\":\"R one\",\"ids\":{\"simkl\":73,\"imdb\":\"tt900\"}},"
      "{\"last_watched_at\":\"2026-12-01T21:02:49Z\",\"anime_type\":\"movie\",\"show\":{\"title\":\"Film\",\"ids\":{\"simkl\":75,\"tmdb\":901}}},"
      "{\"last_watched_at\":\"2026-11-17T21:02:49Z\",\"show\":{\"title\":\"M one\",\"ids\":{\"simkl\":78,\"tmdb\":902}}},"
      // With "tmdbtv", "tmdb" is a film's number: 77 here is another show.
      "{\"last_watched_at\":\"2026-12-02T21:02:49Z\",\"show\":{\"title\":\"Unrelated\",\"ids\":{\"simkl\":60,\"tmdb\":77}}},"
      "{\"last_watched_at\":\"2026-11-16T21:02:49Z\",\"show\":{\"title\":\"V one\",\"ids\":{\"simkl\":64,\"tmdb\":78}}}]}";
    WATCHING_ANIME = "{\"anime\":["
      // One show twice: the cards after it move up a place.
      "{\"next_to_watch\":\"E3\",\"last_watched_at\":\"2026-10-01T10:00:00Z\"," SHOW("Twice", "tt905", "91") "},"
      "{\"next_to_watch\":\"E4\",\"last_watched_at\":\"2026-10-02T10:00:00Z\"," SHOW("Twice, season 2", "tt905", "92") "},"
      "{\"next_to_watch\":\"E1\",\"last_watched_at\":null,\"show\":{\"title\":\"Not the film\",\"ids\":{\"simkl\":76,\"tmdb\":901}}},"
      "{\"next_to_watch\":\"E1\",\"last_watched_at\":null,\"show\":{\"title\":\"M two\",\"ids\":{\"simkl\":79,\"imdb\":\"tt902\",\"tmdb\":902}}},"
      "{\"next_to_watch\":\"E1\",\"last_watched_at\":null,\"show\":{\"title\":\"V two\",\"ids\":{\"simkl\":65,\"imdb\":\"tt903\",\"tmdb\":77,\"tmdbtv\":78}}},"
      "{\"next_to_watch\":null,\"last_watched_at\":null,\"show\":{\"title\":\"Film 77, show 79\",\"ids\":{\"simkl\":69,\"tmdb\":77,\"tmdbtv\":79}}},"
      "{\"next_to_watch\":\"E1\",\"last_watched_at\":null,\"show\":{\"title\":\"V three\",\"ids\":{\"simkl\":67,\"tmdb\":77,\"tmdbtv\":78}}},"
      "{\"next_to_watch\":\"E1\",\"last_watched_at\":null,\"anime_type\":\"movie\",\"show\":{\"title\":\"A film\",\"ids\":{\"simkl\":66,\"imdb\":\"tt904\",\"tmdb\":900}}},"
      "{\"next_to_watch\":\"E1\",\"last_watched_at\":null,\"show\":{\"title\":\"Only Simkl\",\"ids\":{\"simkl\":77}}},"
      // Not a card: no next episode. Its TMDB number is the next show's too.
      "{\"next_to_watch\":null,\"last_watched_at\":null,\"anime_type\":\"movie\",\"show\":{\"title\":\"Film 900\",\"ids\":{\"simkl\":68,\"tmdb\":900}}},"
      "{\"next_to_watch\":\"E1\",\"last_watched_at\":null,\"show\":{\"title\":\"T two\",\"ids\":{\"simkl\":72,\"tmdb\":900}}},"
      "{\"next_to_watch\":\"E1\",\"last_watched_at\":null,\"title\":\"R two\",\"ids\":{\"simkl\":74,\"imdb\":\"tt900\"}}]}";
    simkl_esquecer(); free(bibTexto); bibTexto = NULL;
    n = simkl_continuar(v, 16);
    int achados = 0;
    for (int i = 0; i < n; i++) {
      if (!strcmp(v[i].imdb, "tmdb:900")) { achados++; assert(v[i].retomadoMs == js_ms_iso("2026-11-19T21:02:49Z")); }
      if (!strcmp(v[i].imdb, "tt900")) { achados++; assert(v[i].retomadoMs == js_ms_iso("2026-11-18T21:02:49Z")); }
      if (!strcmp(v[i].imdb, "tt902")) { achados++; assert(v[i].retomadoMs == js_ms_iso("2026-11-17T21:02:49Z")); }
      if (!strcmp(v[i].imdb, "tt903") || !strcmp(v[i].imdb, "tmdb:77")) { achados++; assert(v[i].retomadoMs == js_ms_iso("2026-11-16T21:02:49Z")); }
      if (!strcmp(v[i].imdb, "tt904")) { achados++; assert(!v[i].retomadoMs); }
      if (!strcmp(v[i].imdb, "tmdb:901") || !strcmp(v[i].imdb, "simkl:77")) { achados++; assert(!v[i].retomadoMs); }
    }
    assert(achados == 8);
    FEITO_ANIME = feito; WATCHING_ANIME = vendo;
    simkl_esquecer(); free(bibTexto); bibTexto = NULL; }

  // WHAT WAS WATCHED goes with the question: a saved answer is for that alone.
  { const char *feito = FEITO_ANIME, *vendo = WATCHING_ANIME;
    unsigned antes, uma;
    WATCHING_ANIME = "{\"anime\":[{\"next_to_watch\":\"E1\",\"last_watched_at\":null,\"watched_episodes_count\":0," SHOW("Two", "tt950", "82") "}]}";
#define UMA(n) "{\"anime\":[{\"last_watched_at\":\"2026-01-01T10:00:00Z\",\"last_watched\":\"E" n "\",\"watched_episodes_count\":" n "," SHOW("One", "tt950", "81") "}]}"
    static const char *const c[] = { "{\"anime\":[]}", UMA("11"), UMA("12"), UMA("12") };
    antes = uma = 0;
    for (int i = 0; i < 4; i++) {
      FEITO_ANIME = c[i];
      simkl_esquecer(); free(bibTexto); bibTexto = NULL;
      perguntas = 0;
      simkl_continuar(v, 16);
      int q = 0;
      while (q < perguntas && strcmp(pergunta[q].imdb, "tt950")) q++;
      assert(q < perguntas && pergunta[q].visto == vistoSalvo);
      assert(i == 0 ? !vistoSalvo : i == 3 ? vistoSalvo == uma : vistoSalvo && vistoSalvo != antes);
      antes = uma = vistoSalvo;
    }
    FEITO_ANIME = feito; WATCHING_ANIME = vendo;
    simkl_esquecer(); free(bibTexto); bibTexto = NULL; }

  // A paused episode of the show: the resume card, no next one, no question.
  PLAYBACK = "[{\"id\":5,\"progress\":40,\"paused_at\":\"2027-01-23T10:00:00Z\",\"type\":\"episode\","
    "\"episode\":{\"season\":1,\"number\":1122,\"tvdb_season\":22,\"tvdb_number\":37},"
    "\"anime\":{\"title\":\"One Piece\",\"ids\":{\"simkl\":38636,\"imdb\":\"tt0388629\"}}}]";
  simkl_esquecer();
  perguntas = 0;
  n = simkl_continuar(v, 16);
  assert(n == 4 && !strcmp(v[0].imdb, "tt0388629:22:37") && v[0].progresso == 40);
  assert(perguntas == 1 && !strcmp(pergunta[0].imdb, "tt7"));
  PLAYBACK = "[]";
  semMarcas = 0;
  simkl_abrir_sessao();
  assert(!semMarcas);
  simkl_esquecer();
  assert(semMarcas == 1);
  proximoTeste = 0;
  perguntas = 0;
  assert(simkl_continuar(v, 16) == 0 && perguntas == 0);
  // #714: Simkl watching/anime may use `show` or root-level ids (log 596HEG).
  assert(simkl_ler_assistindo(
      "{\"anime\":[{\"next_to_watch\":\"S01E12\","
      "\"show\":{\"title\":\"Cyberpunk\",\"ids\":{\"imdb\":\"tt11093726\"}}}]}"
      , mapped, 1) == 1);
  assert(!strcmp(mapped[0].imdb, "tt11093726:1:12"));
  assert(simkl_ler_assistindo(
      "{\"anime\":[{\"next_to_watch\":\"S01E02\","
      "\"ids\":{\"tmdb\":105248},\"title\":\"Flat entry\"}]}"
      , mapped, 1) == 1);
  assert(!strcmp(mapped[0].imdb, "tmdb:105248:1:2"));
  assert(simkl_ler_assistindo(
      "{\"shows\":[{\"next_to_watch\":\"S01E02\","
      "\"ids\":{\"tmdb\":105248},\"title\":\"Not anime\"}]}"
      , mapped, 1) == 0);
  puts("PASS: anime next episode, title fallback, dedup and next-up setting");
  return 0;
}
