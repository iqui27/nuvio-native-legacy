// The watched titles of the Simkl library (simkltit.c): the rules, what was
// marked in the app, and what the reader answers.
#include "simkltit.h"
#include "catalogo.h"
#include "contapend.h"
#include "js.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

static int proprioTeste, rewatchTeste;
int rewatch_ativa(const char *imdb) { (void)imdb; return rewatchTeste; }
int cat_visto_proprio(const CatItem *c) { (void)c; return proprioTeste; }
static unsigned avisos;
void cat_historico_reserva_mudou(void) { avisos++; }
static struct { const char *id, *tipo; int op; long long ms; } gesto;
int contapend_titulo_gesto(const char *id, const char *tipo, long long *ms) {
  *ms = 0;
  if (!gesto.id || strcmp(gesto.id, id) || strcmp(gesto.tipo, tipo)) return -1;
  *ms = gesto.ms;
  return gesto.op;
}

// ---- a library, an entry at a time -----------------------------------------
static char corpo[3][16384];
static void limpar(void) { memset(corpo, 0, sizeof corpo); memset(&gesto, 0, sizeof gesto); }
static void entrada(int lista, const char *json) {
  size_t n = strlen(corpo[lista]);
  snprintf(corpo[lista] + n, sizeof corpo[lista] - n, "%s%s", n ? "," : "", json);
}
static void filme(const char *id, const char *estado, const char *quando) {
  char b[512];
  snprintf(b, sizeof b, "{\"status\":\"%s\",\"last_watched_at\":\"%s\",\"movie\":{\"title\":\"F %s\",\"year\":2001,"
           "\"ids\":{\"simkl\":1,\"imdb\":\"%s\"}}}", estado, quando, id, id);
  entrada(0, b);
}
// `prox` is next_to_watch, NULL = null; `sai` its date.
static void serie(int lista, const char *id, const char *tipo, const char *titulo, int ano, const char *estado,
                  int vistos, int total, int porVir, const char *prox, const char *sai) {
  char b[900], p[200] = "null,\"next_to_watch_info\":null", q[64] = "null";
  if (prox) snprintf(p, sizeof p, "\"%s\",\"next_to_watch_info\":{\"title\":\"x\",\"date\":\"%s\"}", prox, sai ? sai : "");
  if (vistos) snprintf(q, sizeof q, "\"2025-06-%02dT00:00:00Z\"", vistos % 28 + 1);
  snprintf(b, sizeof b, "{\"status\":\"%s\",\"last_watched_at\":%s,\"anime_type\":%s%s%s,\"watched_episodes_count\":%d,"
           "\"total_episodes_count\":%d,\"not_aired_episodes_count\":%d,\"next_to_watch\":%s,"
           "\"show\":{\"title\":\"%s\",\"year\":%d,\"ids\":{\"simkl\":2,\"imdb\":\"%s\"}}}",
           estado, q, tipo ? "\"" : "", tipo ? tipo : "null", tipo ? "\"" : "", vistos, total, porVir, p, titulo, ano, id);
  entrada(lista, b);
}
static void publicarCom(const SimklNova *prox, int n) {
  static char lib[sizeof corpo + 100];
  snprintf(lib, sizeof lib, "{\"movies\":[%s],\"shows\":[%s],\"anime\":[%s]}", corpo[0], corpo[1], corpo[2]);
  void *l = simkltit_montar(lib, prox, n);
  assert(l);
  simkltit_publicar(l);
}
static void publicar(void) { publicarCom(NULL, 0); }
static int estado(const char *id, const char *tipo) {
  long long ms = 0;
  return simkltit_estado(id, tipo, -1, &ms);
}
static int estadoCom(const char *id, const char *tipo, int proprio, const char *iso) {
  long long ms = iso ? js_ms_iso(iso) : 0;
  return simkltit_estado(id, tipo, proprio, &ms);
}
static int quantos(void) { int n; free(simkltit_vistos(&n)); return n; }

static void filmes(void) {
  limpar();
  filme("tt10", "completed", "2025-01-02T03:04:05Z");
  filme("tt11", "plantowatch", "");
  filme("tt12", "dropped", "2025-01-02T03:04:05Z");
  filme("kitsu:5", "completed", "2025-01-02T03:04:05Z");
  serie(2, "tt13", "movie", "Anime film", 2010, "completed", 1, 1, 0, NULL, NULL);
  publicar();
  long long ms = 0;
  assert(simkltit_estado("tt10", "movie", -1, &ms) == 1 && ms == js_ms_iso("2025-01-02T03:04:05Z"));
  assert(estado("tt11", "movie") == -1 && estado("tt12", "movie") == -1 && estado("kitsu:5", "movie") == -1);
  // A film: what a list calls a series finds it, a film never finds a show.
  assert(estado("tt13", "movie") == 1 && estado("tt13", "series") == 1 && estado("tt13", "anime") == 1);
  int n;
  SimklTitulo *v = simkltit_vistos(&n);
  assert(n == 2 && !strcmp(v[0].imdb, "tt10") && !v[0].serie && !strcmp(v[0].titulo, "F tt10") && !strcmp(v[0].ano, "2001"));
  free(v);
  assert(estado(NULL, "movie") == -1 && estado("", "movie") == -1 && estado("tt999", "movie") == -1);
}

// A film and a show under one id: the film says nothing about the show.
static void mesmoId(void) {
  static const struct { const char *estado; int vistos, porVir; } s[] = {
    { "watching", 3, 0 }, { "plantowatch", 0, 0 }, { "plantowatch", 0, 12 }, { "completed", 12, 0 } };
  for (int i = 0; i < 4; i++) {
    limpar();
    serie(2, "tt60", "movie", "Film", 2020, "completed", 1, 1, 0, NULL, NULL);
    serie(2, "tt60", "tv", "Show", 2019, s[i].estado, s[i].vistos, 12, s[i].porVir, NULL, NULL);
    publicar();
    assert(estado("tt60", "movie") == 1 && estado("tt60", "series") == (i == 3 ? 1 : -1) && estado("tt60", "anime") == (i == 3 ? 1 : -1));
    assert(quantos() == (i == 3 ? 2 : 1));
  }
  // A film marked not watched on a card that says series, after a restart.
  limpar();
  serie(2, "tt61", "movie", "Film", 2020, "completed", 1, 1, 0, NULL, NULL);
  gesto.id = "tt61"; gesto.tipo = "series"; gesto.ms = js_ms_iso("2026-01-01T00:00:00Z");
  publicar();
  assert(!quantos() && estadoCom("tt61", "series", 0, NULL) == 0);
  // An OVA watched, its show not out yet: all there is.
  limpar();
  serie(2, "tt62", "ova", "OVA", 2020, "completed", 1, 1, 0, NULL, NULL);
  serie(2, "tt62", "tv", "Show", 2027, "plantowatch", 0, 12, 12, "E1", NULL);
  publicar();
  assert(estado("tt62", "series") == 1);
}

static void series(void) {
  limpar();
  serie(1, "tt20", NULL, "All", 2010, "completed", 10, 10, 0, NULL, NULL);
  serie(1, "tt21", NULL, "Up to date", 2010, "watching", 8, 10, 2, NULL, NULL);
  serie(1, "tt22", NULL, "Behind", 2010, "watching", 7, 10, 2, "S01E08", "2025-12-01T00:00:00Z");
  serie(1, "tt23", NULL, "Not begun", 2010, "watching", 0, 10, 0, "S01E01", "2025-12-01T00:00:00Z");
  serie(1, "tt24", NULL, "Planned", 2010, "plantowatch", 0, 10, 0, "S01E01", "2025-12-01T00:00:00Z");
  serie(1, "tt25", NULL, "Old counts", 2010, "watching", 8, 8, 0, "S02E01", "2025-12-01T00:00:00Z");
  serie(1, "tt26", NULL, "New season", 2010, "completed", 8, 8, 0, "S02E01", "2025-12-01T00:00:00Z");
  serie(1, "tt27", NULL, "Dropped at the end", 2010, "dropped", 8, 8, 0, NULL, NULL);
  serie(1, "tt28", NULL, "Dropped", 2010, "dropped", 2, 8, 0, "S01E03", "2025-01-01T00:00:00Z");
  serie(1, "tt29", NULL, "Nothing out yet", 2027, "watching", 0, 8, 8, NULL, NULL);
  publicar();
  assert(estado("tt20", "series") == 1 && estado("tt20", "show") == 1 && estado("tt20:1:3", "series") == 1);
  assert(estado("tt20", "movie") == -1);   // the same id as a film: not this one
  assert(estado("tt21", "series") == 1 && estado("tt27", "series") == 1);
  for (const char *const *id = (const char *const[]){ "tt22", "tt23", "tt24", "tt25", "tt26", "tt28", "tt29", NULL }; *id; id++)
    assert(estado(*id, "series") == -1);
  assert(quantos() == 3);
}

static void animes(void) {
  time_t t = time(NULL);
  SimklNova prox[2] = { { .imdb = "tt30", .estreiaMs = js_ms_iso("2025-11-01T00:00:00Z") },
                        { .imdb = "tt30", .estreiaMs = ((long long)t + 86400) * 1000 } };
  limpar();
  serie(2, "tt30", "tv", "Iruma 2", 2021, "completed", 21, 21, 0, "E1", "2021-04-17T00:00:00Z");
  serie(2, "tt30", "tv", "Iruma", 2019, "completed", 23, 23, 0, NULL, NULL);
  publicar();
  assert(estado("tt30", "series") == 1);
  int n;
  SimklTitulo *v = simkltit_vistos(&n);
  assert(n == 1 && !strcmp(v[0].titulo, "Iruma") && !strcmp(v[0].ano, "2019") && v[0].quandoMs == js_ms_iso("2025-06-24T00:00:00Z"));
  free(v);
  // A later season only linked: out counts, to come does not.
  publicarCom(prox, 1);
  assert(estado("tt30", "series") == -1 && !quantos());
  publicarCom(prox + 1, 1);
  assert(estado("tt30", "series") == 1);
  // The same season in the library: planned, watching, and not out yet.
  serie(2, "tt30", "tv", "Iruma 4", 2026, "plantowatch", 0, 24, 24, "E1", "2027-04-01T00:00:00Z");
  publicar();
  assert(estado("tt30", "series") == 1);
  serie(2, "tt30", "tv", "Iruma 3", 2022, "plantowatch", 0, 21, 0, "E1", "2022-10-08T00:00:00Z");
  publicar();
  assert(estado("tt30", "series") == -1);
  // OVAs, specials and films beside the seasons do not count...
  limpar();
  serie(2, "tt31", "tv", "Show", 2019, "completed", 12, 12, 0, NULL, NULL);
  serie(2, "tt31", "ova", "Show OVA", 2018, "plantowatch", 0, 2, 0, "E1", "2018-01-01T00:00:00Z");
  serie(2, "tt31", "special", "Show SP", 2020, "watching", 1, 2, 0, "E2", "2020-01-01T00:00:00Z");
  serie(2, "tt31", "movie", "Show film", 2020, "plantowatch", 0, 1, 0, NULL, NULL);
  // ...and do not stand for them either, unless they are all there is.
  serie(2, "tt32", "tv", "Other", 2019, "plantowatch", 0, 12, 0, "E1", "2019-01-01T00:00:00Z");
  serie(2, "tt32", "ova", "Other OVA", 2020, "completed", 2, 2, 0, NULL, NULL);
  serie(2, "tt33", "ova", "Only OVA", 2020, "completed", 2, 2, 0, NULL, NULL);
  publicar();
  assert(estado("tt31", "series") == 1 && estado("tt32", "series") == -1 && estado("tt33", "series") == 1);
  assert(estado("tt31", "movie") == -1);
}

// Two IMDb ids, one show on TMDB (Sword Art Online).
static void animeDividido(void) {
#define TEMP(est, v, ids, prox) "{\"status\":\"" est "\",\"last_watched_at\":\"2025-06-01T00:00:00Z\",\"anime_type\":\"tv\",\"watched_episodes_count\":" #v \
  ",\"total_episodes_count\":12,\"not_aired_episodes_count\":0,\"next_to_watch\":" prox ",\"show\":{\"title\":\"S\",\"year\":2012,\"ids\":{" ids "}}}"
  static const struct { const char *outra; int visto; } c[] = {
    { TEMP("watching", 3, "\"imdb\":\"tt71\",\"tmdb\":\"900\"", "\"E4\""), 0 },
    { TEMP("plantowatch", 0, "\"imdb\":\"tt71\",\"tmdb\":900", "\"E1\""), 0 },
    { TEMP("watching", 3, "\"imdb\":\"tt71\",\"tmdb\":5,\"tmdbtv\":\"900\"", "\"E4\""), 0 },
    { TEMP("completed", 12, "\"imdb\":\"tt71\",\"tmdb\":\"900\"", "null"), 1 },
    { TEMP("watching", 3, "\"imdb\":\"tt71\",\"tmdb\":\"901\"", "\"E4\""), 1 },
    { TEMP("watching", 3, "\"imdb\":\"tt71\"", "\"E4\""), 1 },
    // A new season can have no IMDb id yet.
    { TEMP("watching", 3, "\"tmdb\":\"900\"", "\"E4\""), 0 },
    { TEMP("completed", 12, "\"tmdb\":\"900\"", "null"), 1 },
    { TEMP("watching", 3, "\"simkl\":5", "\"E4\""), 1 } };
  for (size_t i = 0; i < sizeof c / sizeof *c; i++) {
    limpar();
    entrada(2, TEMP("completed", 12, "\"imdb\":\"tt70\",\"tmdb\":\"900\"", "null"));
    entrada(2, c[i].outra);
    publicar();
    assert(estado("tt70", "series") == (c[i].visto ? 1 : -1));
    int n;
    SimklTitulo *v = simkltit_vistos(&n);   // and never one without an id
    for (int k = 0; k < n; k++) assert(!strncmp(v[k].imdb, "tt", 2));
    free(v);
  }
  // The type can come with the title: a special, with or without an IMDb id, and a film.
#define DENTRO(tipo, est, v, ids) "{\"status\":\"" est "\",\"last_watched_at\":\"2025-06-01T00:00:00Z\",\"watched_episodes_count\":" #v \
  ",\"total_episodes_count\":1,\"not_aired_episodes_count\":0,\"show\":{\"title\":\"X\",\"anime_type\":\"" tipo "\",\"year\":2013,\"ids\":{" ids "}}}"
  limpar();
  entrada(2, TEMP("completed", 12, "\"imdb\":\"tt70\",\"tmdb\":\"900\"", "null"));
  entrada(2, DENTRO("special", "plantowatch", 0, "\"tmdb\":\"900\""));
  entrada(2, DENTRO("special", "plantowatch", 0, "\"imdb\":\"tt70\""));
  entrada(2, DENTRO("movie", "completed", 0, "\"imdb\":\"tt74\""));
  publicar();
  assert(estado("tt70", "series") == 1 && estado("tt74", "movie") == 1);
  limpar();
  entrada(2, TEMP("completed", 12, "\"imdb\":\"tt70\",\"tmdb\":\"900\"", "null"));
  entrada(2, DENTRO("tv", "plantowatch", 0, "\"tmdb\":\"900\""));
  publicar();
  assert(estado("tt70", "series") == -1);
  // An anime with its title and ids in the entry itself. Not a show of the other list.
#define PLANO(id) "{\"status\":\"completed\",\"title\":\"Flat\",\"year\":2011,\"ids\":{\"imdb\":\"" id "\"},\"last_watched_at\":\"2025-06-01T00:00:00Z\",\"watched_episodes_count\":12,\"total_episodes_count\":12}"
  limpar();
  entrada(2, PLANO("tt72")); entrada(1, PLANO("tt73"));
  publicar();
  int n;
  SimklTitulo *v = simkltit_vistos(&n);
  assert(n == 1 && !strcmp(v[0].imdb, "tt72") && !strcmp(v[0].titulo, "Flat") && !strcmp(v[0].ano, "2011"));
  free(v);
}

static void noApp(void) {
  // Watched on Simkl on 2025-06-13.
  limpar();
  serie(1, "tt40", NULL, "Seen", 2010, "completed", 12, 12, 0, NULL, NULL);
  serie(1, "tt41", NULL, "New episode", 2010, "watching", 12, 13, 0, "S02E01", "2025-12-01T00:00:00Z");
  serie(1, "tt42", NULL, "Behind, no date", 2010, "watching", 12, 13, 0, "S02E01", NULL);
  publicar();
  // The app's own state, and its date.
  assert(estadoCom("tt40", "series", 1, "2025-01-01T00:00:00Z") == 1);
  assert(estadoCom("tt40", "series", 0, "2025-01-01T00:00:00Z") == 1);   // watched after
  assert(estadoCom("tt40", "series", 0, "2025-07-01T00:00:00Z") == 0);   // taken off after
  assert(estadoCom("tt40", "series", 0, NULL) == 0);
  assert(estadoCom("tt41", "series", 1, "2025-07-01T00:00:00Z") == -1);  // an episode came out since: not "never watched"
  assert(estadoCom("tt41", "series", 1, "2025-12-05T00:00:00Z") == 1);   // marked after it
  assert(estadoCom("tt41", "series", 1, NULL) == 1 && estadoCom("tt42", "series", 1, "2025-07-01T00:00:00Z") == 1);
  assert(estadoCom("tt99", "series", 1, NULL) == 1 && estadoCom("tt99", "series", 0, NULL) == 0);
  // After a restart only the journal knows, with its date.
  gesto.id = "tt40"; gesto.tipo = "series"; gesto.op = 0; gesto.ms = js_ms_iso("2025-07-01T00:00:00Z");
  publicar();
  assert(!quantos() && estadoCom("tt40", "series", 0, NULL) == 0);
  // The history has an older "watched" of the account under that gesture.
  assert(estadoCom("tt40", "series", 0, "2025-01-01T00:00:00Z") == 0);
  gesto.ms = js_ms_iso("2025-01-01T00:00:00Z");
  publicar();
  assert(quantos() == 1 && estadoCom("tt40", "series", 0, NULL) == 1);
  // Taken off, and then an OVA of it watched (on the 28th): still off.
  limpar();
  serie(2, "tt43", "tv", "Show", 2019, "completed", 12, 12, 0, NULL, NULL);
  serie(2, "tt43", "ova", "Show OVA", 2020, "completed", 27, 27, 0, NULL, NULL);
  gesto.id = "tt43"; gesto.tipo = "series"; gesto.op = 0; gesto.ms = js_ms_iso("2025-06-20T00:00:00Z");
  publicar();
  assert(!quantos());
  limpar();
  serie(1, "tt41", NULL, "New episode", 2010, "watching", 12, 13, 0, "S02E01", "2025-12-01T00:00:00Z");
  gesto.tipo = "series";
  gesto.id = "tt41"; gesto.op = 1; gesto.ms = js_ms_iso("2025-07-01T00:00:00Z");
  publicar();
  assert(estadoCom("tt41", "series", 1, NULL) == -1);
  gesto.ms = js_ms_iso("2025-12-05T00:00:00Z");
  publicar();
  assert(estadoCom("tt41", "series", 1, NULL) == 1);
}

// Watched on Simkl on 2025-06-13 at midnight.
static int revendo(const char *id, int progresso, const char *iso) {
  CatItem c = { .progresso = progresso, .retomadoMs = iso ? js_ms_iso(iso) : 0 };
  snprintf(c.imdb, sizeof c.imdb, "%s", id);
  snprintf(c.tipo, sizeof c.tipo, "series");
  return simkltit_revendo(&c);
}
static void deNovo(void) {
  limpar();
  serie(1, "tt45", NULL, "Seen", 2010, "watching", 12, 12, 0, NULL, NULL);
  serie(1, "tt46", NULL, "Behind", 2010, "watching", 12, 13, 0, "S02E01", "2025-06-01T00:00:00Z");
  publicar();
  assert(revendo("tt45:1:2", 40, "2025-08-01T00:00:00Z"));
  // The position of the episode that finished it: whole, or stopped at the credits.
  assert(!revendo("tt45", 100, "2025-08-01T00:00:00Z") && !revendo("tt45", 85, "2025-06-13T00:10:00Z"));
  // Older than the last watch, no date, nothing begun.
  assert(!revendo("tt45", 40, "2025-05-01T00:00:00Z") && !revendo("tt45", 40, NULL) && !revendo("tt45", 0, "2025-08-01T00:00:00Z"));
  assert(!revendo("tt46", 40, "2025-08-01T00:00:00Z") && !revendo("tt47", 40, "2025-08-01T00:00:00Z"));
  // A rewatch of the app, between two episodes. Not of a show not finished.
  rewatchTeste = 1;
  assert(revendo("tt45", 0, "2025-06-01T00:00:00Z") && revendo("tt45", 100, NULL) && !revendo("tt46", 0, NULL) && !revendo("tt47", 0, NULL));
  rewatchTeste = 0;
  proprioTeste = 1; assert(!revendo("tt45", 40, "2025-08-01T00:00:00Z")); proprioTeste = 0;
}

static void revisoes(void) {
  limpar();
  filme("tt50", "completed", "2025-01-02T03:04:05Z");
  publicar();
  unsigned r = simkltit_revisao(), a = avisos;
  publicar();
  assert(simkltit_revisao() == r && avisos == a);   // the same: nothing to draw again
  filme("tt51", "completed", "2025-01-02T03:04:05Z");
  publicar();
  assert(simkltit_revisao() != r && avisos == a + 1 && quantos() == 2);
  // Another profile, or Simkl unlinked.
  simkltit_publicar(NULL);
  assert(avisos == a + 2 && !quantos() && estado("tt50", "movie") == -1);
  simkltit_publicar(NULL);
  assert(avisos == a + 2);
  void *l = simkltit_montar("{}", NULL, 0);
  assert(l);
  simkltit_publicar(l);
  assert(avisos == a + 2 && !quantos());
}

int main(void) {
  filmes();
  mesmoId();
  series();
  animes();
  animeDividido();
  noApp();
  deNovo();
  revisoes();
  puts("simkltit: ok");
  return 0;
}
