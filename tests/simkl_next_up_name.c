// Which name Simkl's next episode carries. Simkl sends one for a show being
// watched and null for one in plan to watch; the show's sheet may have it, may
// lack the episode, or may list it without a name.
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
// These two are on the account's row too, which goes through the same lookup as Trakt's.
int cwo_conta_a_seguir(const char *id) { return !strcmp(id, "tt107:1:2") || !strcmp(id, "tt109:1:2"); }
void cwo_conta_trocar(const char *a, const char *b) { (void)a; (void)b; }
void cwo_marcar_estreia(const char *id, long long ms) { (void)id; (void)ms; }
int cwo_virada_aceita(long long e, long long a) { (void)e; (void)a; return 1; }
int ajustes_tmdb_cw(void) { return 0; }
const char *desc_chave_tmdb(void) { return ""; }
const char *desc_tmdb_idioma(void) { return "en"; }
void metaprov_duracao(char *s, size_t n) { (void)s; (void)n; }
char *rede_baixar_st_retry(const char *u, int s, const char *const *c, int *st, int *retry) {
  *retry = 0;
  return rede_baixar_st(u, s, c, st);
}
int rede_pedir(const RedePedido *p, RedeResposta *r) { (void)p; r->erro = REDE_INDISPONIVEL; return 0; }
void rede_resposta_limpar(RedeResposta *r) { (void)r; }
char *fichameta_ler(const char *key, long ttl) { (void)key; (void)ttl; return NULL; }
void fichameta_gravar(const char *key, const char *body) { (void)key; (void)body; }

#include "simklprox.h"
void desc_refazer_continuar(void) {}
void arte_reserva_still(const char *imdb, int t, int e, const char *foto, int absoluto, const char *data) {
  (void)imdb; (void)t; (void)e; (void)foto; (void)absoluto; (void)data;
}
// The anime's number is known at once, with the title of its own list.
int simklprox_salvo(const char *imdb, long long simkl, int numero, unsigned visto, SimklProx *r) {
  (void)imdb; (void)simkl; (void)numero; (void)visto;
  memset(r, 0, sizeof *r);
  r->t = 2; r->e = 5;
  snprintf(r->titulo, sizeof r->titulo, "Anime list title");
  return 1;
}
int simklprox_resolver(const SimklProxPedido *p, SimklProx *r) { (void)p; memset(r, 0, sizeof *r); return 0; }
void simklvisto_esquecer(void) {}

// The sheets, one episode each.
static int asked;
char *metaprov_meta(const char *tipo, const char *id, int seg, int *prov) {
  static const struct { const char *id; int t, e; const char *name; } sheet[] = {
    { "tt101", 3, 1, "Sheet name" },
    { "tt102", 1, 2, "Sheet name" },
    { "tt103", 1, 8, "Another episode" },
    { "tt104", 1, 2, NULL },
    { "tt107", 1, 2, NULL },
    { "tt109", 1, 3, NULL },
    { "tt108", 2, 5, "Other sheet's title" },
  };
  char b[400], name[80] = "";
  (void)tipo; (void)seg; (void)prov;
  __atomic_add_fetch(&asked, 1, __ATOMIC_RELAXED);
  for (size_t i = 0; i < sizeof sheet / sizeof *sheet; i++) {
    if (strcmp(sheet[i].id, id)) continue;
    if (sheet[i].name) snprintf(name, sizeof name, "\"name\":\"%s\",", sheet[i].name);
    snprintf(b, sizeof b, "{\"name\":\"Show\",\"description\":\"d\",\"imdbRating\":\"8.0\",\"videos\":["
             "{\"season\":%d,\"episode\":%d,%s\"released\":\"2022-09-28T11:00:00.000Z\"}]}", sheet[i].t, sheet[i].e, name);
    return strdup(b);
  }
  return NULL;
}

#define SHOW(id, next, info) \
  "{\"last_watched_at\":\"2026-12-20T10:00:00Z\",\"status\":\"watching\",\"next_to_watch\":\"" next "\"," \
  "\"next_to_watch_info\":" info ",\"show\":{\"title\":\"" id "\",\"year\":2020,\"ids\":{\"imdb\":\"" id "\"}}}"
#define NAMED(name) "{\"title\":\"" name "\",\"season\":1,\"episode\":2}"

int main(void) {
  static const struct { const char *id, *name, *what; } want[] = {
    { "tt101:3:1", "Sheet name", "nothing from Simkl: the sheet's name" },
    { "tt102:1:2", "Sheet name", "both: the sheet's name, in the person's language" },
    { "tt103:2:1", "Simkl name", "the sheet lacks the episode: Simkl's name" },
    { "tt104:1:2", "Simkl name", "the sheet has the episode without a name: Simkl's" },
    { "tt105:1:2", "Simkl name", "no sheet at all: Simkl's name" },
    { "tt106:1:2", "", "neither has one: no name" },
    { "tt107:1:2", "Simkl name", "another service has the same next episode, the sheet no name: Simkl's" },
    { "tt109:1:3", "", "the card moved to the sheet's next episode: not the name of the one before" },
    { "tt108:2:5", "Anime list title", "an anime keeps the title of the list its number came from" },
    { "tt0903747:1:5", "Episode 5", "a paused episode keeps the name that came with the pause" },
  };
  CatItem v[16];
  int bad = 0;
  tokenAtual = TOKEN;
  WATCHING = "{\"shows\":[" SHOW("tt101", "S03E01", "null") "," SHOW("tt102", "S01E02", NAMED("Simkl name")) ","
             SHOW("tt103", "S02E01", "{\"title\":\"Simkl name\",\"season\":2,\"episode\":1}") ","
             SHOW("tt104", "S01E02", NAMED("Simkl name")) "," SHOW("tt105", "S01E02", NAMED("Simkl name")) ","
             SHOW("tt106", "S01E02", "null") "," SHOW("tt107", "S01E02", NAMED("Simkl name")) ","
             SHOW("tt109", "S01E02", NAMED("Simkl name")) "]}";
  WATCHING_ANIME = "{\"anime\":[{\"last_watched\":\"E4\",\"next_to_watch\":\"E5\",\"status\":\"watching\","
    "\"next_to_watch_info\":{\"title\":\"Anime from Simkl\",\"episode\":5},\"last_watched_at\":\"2026-12-20T10:00:00Z\","
    "\"anime\":{\"title\":\"Anime\",\"ids\":{\"simkl\":108,\"imdb\":\"tt108\"}}}]}";
  int n = simkl_continuar(v, 16);
  for (size_t k = 0; k < sizeof want / sizeof *want; k++) {
    int i = 0;
    while (i < n && strcmp(v[i].imdb, want[k].id)) i++;
    int ok = i < n && !strcmp(v[i].nomeEpisodio, want[k].name);
    printf("%s %s%s%s%s\n", ok ? "ok  " : "FAIL", want[k].what, ok ? "" : " (got \"", ok ? "" : i < n ? v[i].nomeEpisodio : "no card", ok ? "" : "\")");
    bad += !ok;
  }
  printf("simkl_next_up_name: %d failure(s)\n", bad);
  return bad != 0;
}
