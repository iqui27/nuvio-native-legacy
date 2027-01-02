// The next season of a finished anime on Continue watching (simklnova.c), with
// the real list matching. Simkl, the lists, the disk and the clock are fake.
#define time tempo
#include <time.h>
#undef time
static long long agora;
static long long tempoFalso(void *p) { (void)p; return agora; }
#define time(x) tempoFalso(x)
#define carregar proxCarregar
#define escrever proxEscrever
#define trava proxTrava
#include "../src/simklprox.c"
#undef carregar
#undef escrever
#undef trava
#undef CAB
#undef DIA
#undef MAX
#include "../src/simklnova.c"
#undef time
#include <unistd.h>

static int falhas, provas;
#define OK(c, ...) do { provas++; if (!(c)) { falhas++; printf("FAIL line %d: ", __LINE__); printf(__VA_ARGS__); puts(""); } } while (0)

// ---- the fakes ---------------------------------------------------------------

static char *disco[2];
static int qualArq(const char *n) { return !strcmp(n, SIMKLNOVA_ARQ); }
char *dados_ler(const char *n) { return disco[qualArq(n)] ? strdup(disco[qualArq(n)]) : NULL; }
static int saiAoGravar;   // the account signs out while the file is on its way to the disk
int dados_gravar_leve(const char *n, const char *t) {
  if (saiAoGravar && qualArq(n)) { saiAoGravar = 0; simklprox_esquecer(); }
  free(disco[qualArq(n)]); disco[qualArq(n)] = strdup(t); return 1;
}
int dados_apagar(const char *n) { free(disco[qualArq(n)]); disco[qualArq(n)] = NULL; return 1; }
static int fotos;
void arte_reserva_stills_esquecer(void) { fotos = 0; }
static char foto[400];
void arte_reserva_still(const char *i, int t, int e, const char *f, int a, const char *d) { (void)d; fotos++; snprintf(foto, sizeof foto, "%s %d %d %s %d", i, t, e, f, a); }

static pthread_mutex_t pm = PTHREAD_MUTEX_INITIALIZER;
#define SOB(...) do { pthread_mutex_lock(&pm); __VA_ARGS__ pthread_mutex_unlock(&pm); } while (0)
static int lerSob(int *x) { int r; SOB(r = *x;); return r; }

// What the network has: path or IMDb id -> body.
static struct { char nome[64]; char corpo[2600]; } rede[24]; static int nRede;
static int pedidos, paginas, fora, foraDaRede, firmeza, paraNo, noAr, maisNoAr, esqueceNo;
static void por(const char *nome, const char *corpo) {
  int i = 0;
  while (i < nRede && strcmp(rede[i].nome, nome)) i++;
  if (i == nRede) nRede++;
  snprintf(rede[i].nome, sizeof rede[i].nome, "%s", nome);
  snprintf(rede[i].corpo, sizeof rede[i].corpo, "%s", corpo);
}
// Any number of shows: tt<n> has S1E1 watched, and S2E1 is the entry <n> + 400000.
static char *umaDeMuitas(const char *nome) {
  char b[700];
  int n, ano;
  if (sscanf(nome, "/anime/episodes/%d", &n) == 1 && n >= 500000)
    snprintf(b, sizeof b, "[{\"title\":\"Back %d\",\"episode\":1,\"type\":\"episode\",\"date\":\"%d-02-01T00:00:00Z\",\"tvdb\":{\"season\":2,\"episode\":1}}]", n - 400000, n == 500499 ? 2026 : 2021);
  else if (sscanf(nome, "/anime/%d", &n) == 1 && n >= 100000)
    snprintf(b, sizeof b, "{\"ids\":{\"simkl\":%d,\"imdb\":\"tt%d\"},\"relations\":[{\"year\":2021,\"anime_type\":\"tv\",\"ids\":{\"simkl\":%d,\"imdb\":\"tt%d\"}}]}", n, n, n + 400000, n);
  else if (sscanf(nome, "tt%d", &n) == 1 && n >= 100000) {
    ano = n == 100499 ? 2026 : 2021;
    snprintf(b, sizeof b, "{\"meta\":{\"videos\":[{\"season\":1,\"episode\":1,\"title\":\"One\",\"released\":\"2020-01-01T00:00:00Z\"},"
             "{\"season\":2,\"episode\":1,\"title\":\"Back %d\",\"released\":\"%d-02-01T00:00:00Z\"}]}}", n, ano);
  } else return NULL;
  return strdup(b);
}
static char *ver(const char *nome) {
  char *m = umaDeMuitas(nome);
  if (m) return m;
  for (int i = 0; i < nRede; i++) if (!strcmp(rede[i].nome, nome)) return strdup(rede[i].corpo);
  return NULL;
}
static char *pedir(void *u, const char *caminho, int *st) {
  char *r;
  int n;
  (void)u;
  SOB(n = ++pedidos; if (++noAr > maisNoAr) maisNoAr = noAr;);
  if (n == esqueceNo) simklprox_esquecer();
  if (n == paraNo) SOB(fora = 1;);
  if (nRede > 9) usleep(500);
  SOB(noAr--;);
  *st = 0;
  if (lerSob(&foraDaRede)) return NULL;
  r = ver(caminho);
  *st = r ? 200 : 404;
  return r;
}
static unsigned assin;
static char *pagina(const char *id, SimklepsFonte *f, int *firme) { SOB(paginas++;); *f = SIMKLEPS_CINEMETA; *firme = firmeza; return firmeza < 0 ? NULL : ver(id); }
static unsigned assinatura(void) { unsigned r; SOB(r = assin;); return r; }
static int vivo(void *u) { (void)u; return !lerSob(&fora); }

// The library, and which TVDB episodes of each entry were watched.
static SimklNovaItem itens[600]; static struct { int t, de, ate; } eps[600]; static int nItens;
static SimklNovaItem *item(long long simkl, const char *imdb, const char *titulo, int ano, SimklNovaEstado e, int t, int de, int ate, const char *visto) {
  SimklNovaItem *x = &itens[nItens];
  memset(x, 0, sizeof *x);
  x->simkl = simkl; x->ano = ano; x->principal = 1; x->estado = e; x->vistoMs = js_ms_iso(visto);
  x->visto = (unsigned)(simkl * 31 + ate);
  snprintf(x->imdb, sizeof x->imdb, "%s", imdb);
  snprintf(x->titulo, sizeof x->titulo, "%s", titulo);
  eps[nItens].t = t; eps[nItens].de = de; eps[nItens++].ate = ate;
  return x;
}
static int vistos(void *u, const long long *ids, int n, SimklepsEp **out) {
  int k = 0;
  (void)u;
  *out = malloc(4096 * sizeof **out);
  for (int j = 0; j < n; j++)
    for (int i = 0; i < nItens; i++)
      for (int e = eps[i].de; itens[i].simkl == ids[j] && e <= eps[i].ate; e++)
        (*out)[k++] = (SimklepsEp){ { eps[i].t, e }, { eps[i].t, e }, (int)ids[j], { 1, e } };
  return k;
}

static SimklNova v[600];
static int avisos, noAviso, fios = 1;
static int cartoes(void) { return simklnova_cartoes(itens, nItens, v, 600); }
static void avisar(void *u) { (void)u; if (!avisos++) noAviso = cartoes(); }
static int passar(void) {   // returns the requests it took
  SimklNovaFontes f = { NULL, pedir, vistos, vivo, avisar, fios };
  int p = pedidos;
  simklnova_passar(itens, nItens, &f);
  return pedidos - p;
}
static void reabrir(void) { free(salvos); salvos = NULL; nSalvas = lidas = nSalvos = carregado = 0; usada = 0; }   // the app starts again
static void doZero(const char *hoje) {
  static const SimklProxListas l = { NULL, pagina, NULL, assinatura };
  simklprox_listas(&l);
  for (int i = 0; i < 2; i++) { free(disco[i]); disco[i] = NULL; }
  reabrir();
  agora = js_ms_iso(hoje) / 1000;
  nRede = nItens = pedidos = paginas = fora = foraDaRede = maisNoAr = esqueceNo = avisos = 0;
  firmeza = 2; assin = 7; fios = 1; noAviso = -1;
}

#define EP1(titulo, data, nums) "[{\"title\":\"x\",\"episode\":1,\"type\":\"special\",\"date\":\"2001-01-01T00:00:00+09:00\"}," \
  "{\"title\":" titulo ",\"episode\":1,\"type\":\"episode\",\"date\":" data nums "}]"
#define TVDB(t, e) ",\"tvdb\":{\"season\":" #t ",\"episode\":" #e "}"
#define TMDB(t, e) ",\"tmdb\":{\"season\":" #t ",\"episode\":" #e "}"
#define LIGA(id, ano, tipo, ids) "{\"title\":\"x\",\"year\":" ano ",\"anime_type\":\"" tipo "\",\"ids\":{\"simkl\":" id ids "}}"
#define TT(x) ",\"imdb\":\"" x "\""
#define PAGINA(ids, x) "{\"title\":\"x\",\"ids\":{\"simkl\":1" ids "},\"relations\":[" x "]}"
#define LINHA(t, e, nome, data) "{\"season\":" #t ",\"episode\":" #e ",\"title\":\"" nome "\",\"released\":\"" data "\",\"thumbnail\":\"https://a.example/" #t "x" #e ".jpg\"}"
#define VIDEOS(x) "{\"meta\":{\"videos\":[" x "]}}"

// Edgerunners: the second season is another entry, linked as "other".
static void edgerunners(const char *hoje) {
  doZero(hoje);
  item(100, "tt1", "Edgerunners", 2022, SIMKLNOVA_VISTA, 1, 1, 2, "2023-01-05T10:00:00Z");
  por("/anime/100", PAGINA(TT("tt1"), LIGA("900", "2024", "movie", TT("tt1")) "," LIGA("200", "2026", "ona", TT("tt1")) "," LIGA("50", "2010", "tv", TT("tt1"))));
  por("/anime/episodes/200", EP1("\"Second Start\"", "\"2026-10-20T00:00:00+09:00\"", TVDB(2, 1)));
  por("tt1", VIDEOS(LINHA(1, 1, "Let You Down", "2022-09-13T07:00:00.000Z") "," LINHA(1, 2, "Like a Boy", "2022-09-13T07:00:00.000Z") ","
                    LINHA(2, 1, "Second Start", "2026-10-20T07:00:00.000Z") "," LINHA(2, 2, "More", "2026-10-20T07:00:00.000Z")));
}
#define E_S2E1 (cartoes() == 1 && v[0].r.t == 2 && v[0].r.e == 1)

static void regra(void) {
  edgerunners("2026-12-23T12:00:00Z");
  OK(cartoes() == 0, "a card before the first look");
  // One page of links, one season's episodes: not the film's, nor the older show's.
  { int p = passar(); OK(p == 2 && paginas == 1 && avisos == 1, "%d requests, %d lists, %d builds", p, paginas, avisos); }
  OK(E_S2E1 && !strcmp(v[0].imdb, "tt1") && !strcmp(v[0].titulo, "Edgerunners") && v[0].ano == 2022, "S%dE%d", v[0].r.t, v[0].r.e);
  OK(!strcmp(v[0].r.foto, "https://a.example/2x1.jpg") && !strcmp(v[0].tituloEp, "Second Start") && !strcmp(v[0].data, "2026-10-20T00:00:00+09:00"), "texts");
  OK(v[0].estreiaMs == js_ms_iso("2026-10-19T15:00:00Z") && v[0].vistoMs == js_ms_iso("2023-01-05T10:00:00Z") && v[0].quandoMs == v[0].estreiaMs, "dates");
  OK(passar() == 0 && avisos == 1, "asked again at once");
  // The app starts again, the add-ons not known yet: the card is there.
  reabrir(); assin = 1;
  OK(E_S2E1, "after a restart");
  assin = 7;
  OK(passar() == 0 && E_S2E1, "asked after a restart");
  OK(!strcmp(v[0].r.foto, "https://a.example/2x1.jpg") && v[0].r.absoluto == 3 && !strcmp(v[0].r.titulo, "Second Start") && !strcmp(v[0].tituloEp, "Second Start") &&
     !strcmp(v[0].r.data, "2026-10-20T07:00:00.000Z") && !strcmp(v[0].data, "2026-10-20T00:00:00+09:00"), "texts after a restart: %s, %s", v[0].r.titulo, v[0].r.data);
  // Its picture is known before the row is built.
  reabrir(); fotos = 0; simklnova_fotos();
  OK(fotos == 1 && !strcmp(foto, "tt1 2 1 https://a.example/2x1.jpg 3"), "%d pictures at launch, %s", fotos, foto);
  // Other add-ons: looked up again, the old answer meanwhile.
  assin = 8;
  OK(E_S2E1 && passar() == 2 && E_S2E1 && avisos == 1, "other add-ons, the same card: %d builds", avisos);
  por("tt1", VIDEOS(LINHA(1, 1, "Let You Down", "2022-09-13T07:00:00.000Z") "," LINHA(1, 2, "Like a Boy", "2022-09-13T07:00:00.000Z")));
  assin = 9;
  passar();
  OK(cartoes() == 0 && avisos == 2, "add-ons without the season: %d builds", avisos);

  // What the account says of the new season, under the show's id or another.
  edgerunners("2026-12-23T12:00:00Z"); passar();
  for (int mesma = 0; mesma < 2; mesma++)
    for (int e = SIMKLNOVA_VISTA; e <= SIMKLNOVA_OUTRA; e++) {
      nItens = 1; item(200, mesma ? "tt1" : "tt55", "II", 2026, (SimklNovaEstado)e, 2, 1, 0, "");
      int tem = 0;
      for (int k = 0, n = cartoes(); k < n; k++) tem += !strcmp(v[k].imdb, "tt1");
      OK(tem == (e == SIMKLNOVA_QUER), "new season in state %d, %s id: %d", e, mesma ? "same" : "other", tem);
      if (e == SIMKLNOVA_QUER) {
        itens[1].vistoMs = agora * 1000LL;
        OK(!cartoes(), "already started, %s id", mesma ? "same" : "other");
      }
    }
  // A bonus episode on hold or dropped is no season left to finish. One that is
  // part of a season is, and so is a season.
  for (int extra = 0; extra < 2; extra++) {
    nItens = 1; item(150, "tt1", "OVA", 2023, SIMKLNOVA_OUTRA, 0, 1, 1, "2024-01-05T10:00:00Z")->principal = 0;
    itens[1].extra = extra;
    OK(cartoes() == extra && (!extra || v[0].r.t == 2), "an OVA put on hold, extra %d: %d cards", extra, cartoes());
  }
  nItens = 1;
  // The show is not finished, or only planned.
  for (int e = SIMKLNOVA_QUER; e <= SIMKLNOVA_OUTRA; e++) { itens[0].estado = (SimklNovaEstado)e; agora += 9 * DIA; OK(cartoes() == 0 && passar() == 0, "state %d", e); }
}

// One linked entry, the page's next row being S2E1 "Second Start" of 2026-10-20.
static int com(const char *ligada, const char *primeiro) {
  edgerunners("2026-12-23T12:00:00Z");
  char p[1200];
  snprintf(p, sizeof p, "{\"ids\":{\"simkl\":100,\"imdb\":\"tt1\",\"tmdb\":\"77\",\"tvdb\":\"88\"},\"relations\":[%s]}", ligada);
  por("/anime/100", p);
  por("/anime/episodes/200", primeiro);
  passar();
  return cartoes();
}
#define T "\"Second Start\""
#define D "\"2026-10-20T00:00:00+09:00\""
static void quais(void) {
  OK(com(LIGA("200", "2026", "tv", ",\"tmdb\":\"77\""), EP1(T, D, "")) == 1, "a TMDB id in common");
  OK(com(LIGA("200", "2026", "tv", ",\"tvdb\":\"88\""), EP1(T, D, TVDB(1, 1))) == 1, "a TVDB id in common");
  OK(com(LIGA("200", "null", "special", TT("tt1")), EP1(T, D, TVDB(0, 4) TMDB(4, 29))) == 1, "a special that is a regular episode on TMDB");
  OK(com(LIGA("200", "2026", "ova", TT("tt1")), EP1(T, D, TVDB(0, 4) TMDB(0, 2))) == 0, "season 0 on both");
  OK(com(LIGA("200", "2026", "ova", TT("tt1")), EP1(T, D, TVDB(0, 4))) == 0, "season 0 on the only one");
  OK(com(LIGA("200", "2026", "tv", TT("tt9") ",\"tmdb\":\"5\""), EP1(T, D, TVDB(1, 1) TMDB(1, 1))) == 0, "another show");
  OK(com(LIGA("200", "2026", "tv", TT("tt9") ",\"tmdb\":\"5\""), EP1(T, D, TVDB(3, 1) TMDB(1, 1))) == 1, "a split show: a later season by TVDB");
  OK(com(LIGA("200", "2026", "tv", TT("tt9")), EP1(T, D, TVDB(1, 13))) == 1, "a split show: goes on in season 1");
  OK(com(LIGA("200", "2010", "tv", TT("tt1")), EP1(T, D, TVDB(2, 1))) == 0, "older than the season watched");
  OK(com(LIGA("200", "2026", "tv", ""), EP1(T, "\"2026-12-20T00:00:00+09:00\"", "")) == 1, "no ids yet, just out");
  OK(com(LIGA("200", "2026", "tv", ""), EP1(T, "\"2026-10-19T00:00:00+09:00\"", "")) == 0, "no ids, out for long");
  // Neither its title nor its date is the row's.
  OK(com(LIGA("200", "2026", "tv", TT("tt1")), EP1("\"Something Else\"", "\"2026-01-20T00:00:00+09:00\"", TVDB(2, 1))) == 0, "no proof");
  OK(com(LIGA("200", "2026", "tv", TT("tt1")), "[]") == 0 && com(LIGA("200", "2026", "tv", TT("tt1")), "null") == 0, "no episodes");
}

static void quando(void) {
  // A new season comes in a week ahead, looked up before without a build.
  edgerunners("2026-10-01T12:00:00Z"); passar();
  OK(cartoes() == 0 && avisos == 0 && salvas[0].simkl == 200, "19 days ahead");
  agora = js_ms_iso("2026-10-13T01:00:00Z") / 1000;
  OK(E_S2E1 && v[0].quandoMs == v[0].vistoMs, "7 days ahead: by when it was watched");
  // The rest of the season watched last, at any distance.
  por("tt1", VIDEOS(LINHA(1, 1, "Let You Down", "2022-09-13T07:00:00.000Z") "," LINHA(1, 2, "Like a Boy", "2022-09-13T07:00:00.000Z") ","
                    LINHA(1, 3, "Second Start", "2026-10-20T07:00:00.000Z")));
  agora = js_ms_iso("2026-08-01T12:00:00Z") / 1000; assin = 9; passar();
  OK(cartoes() == 1 && v[0].r.t == 1 && v[0].r.e == 3 && v[0].r.mesma, "the season goes on");
  reabrir();
  assin = 9;
  OK(cartoes() == 1 && v[0].r.mesma, "and so after a restart");

  // The day it airs, as the row has it (animesFechar): Simkl's hour, which is
  // Japan's, unless the list says the episode moved.
  static const struct { const char *lista, *hoje, *vale; int ha; } dias[] = {   // Simkl: 15:30 UTC on the 7th
    { "", "2026-12-30T23:59:00Z", NULL, 0 }, { "", "2026-12-31T12:00:00Z", "2027-01-07T15:30:00Z", 1 },
    { "2027-01-08T00:00:00.000Z", "2026-12-31T12:00:00Z", "2027-01-07T15:30:00Z", 1 },
    { "2027-01-08T00:00:00.000Z", "2027-01-07T16:00:00Z", "2027-01-07T15:30:00Z", 1 },
    { "2027-01-22T00:00:00.000Z", "2027-01-07T16:00:00Z", NULL, 0 }, { "2027-01-22T00:00:00.000Z", "2027-01-15T01:00:00Z", "2027-01-22T00:00:00Z", 1 } };
  for (int i = 0; i < 6; i++) {
    char b[900];
    edgerunners(dias[i].hoje);
    por("/anime/episodes/200", EP1("\"Second Start\"", "\"2027-01-08T00:30:00+09:00\"", TVDB(2, 1)));
    snprintf(b, sizeof b, VIDEOS(LINHA(1, 1, "Let You Down", "2022-09-13T07:00:00.000Z") "," LINHA(1, 2, "Like a Boy", "2022-09-13T07:00:00.000Z") ","
                                 LINHA(2, 1, "Second Start", "%s")), dias[i].lista);
    por("tt1", b); passar();
    int n = cartoes();
    OK(salvas[0].simkl == 200 && n == dias[i].ha, "premiere %d: %d cards", i, n);
    if (n) OK(v[0].estreiaMs == js_ms_iso(dias[i].vale) && v[0].quandoMs == (v[0].estreiaMs / 1000 <= agora ? v[0].estreiaMs : v[0].vistoMs), "premiere %d: %lld", i, v[0].estreiaMs);
  }

  // Every day the links alone. More when they change, and every week.
  edgerunners("2026-12-23T12:00:00Z"); passar();
  agora += DIA; OK(passar() == 1 && paginas == 1, "the second day");
  agora += DIA; por("/anime/100", PAGINA(TT("tt1"), LIGA("200", "2026", "ona", TT("tt1")) "," LIGA("300", "null", "tv", TT("tt1"))));
  OK(passar() == 3, "a new link");
  agora += DIA; OK(passar() == 1, "the same links");
  agora += DIA; por("/anime/100", PAGINA(TT("tt1"), LIGA("200", "2026", "ona", TT("tt1")) "," LIGA("300", "2027", "tv", TT("tt1"))));
  OK(passar() == 3, "a link got its year");
  agora += DIA; OK(passar() == 1, "the next season is known: a later one can wait");
  por("/anime/100", PAGINA(TT("tt1"), LIGA("300", "2027", "tv", TT("tt1")))); agora += DIA; passar();
  agora += DIA; OK(cartoes() == 0 && passar() == 2, "this year or later, without a date: every day");
  edgerunners("2026-12-23T12:00:00Z"); passar();
  agora += 7 * DIA + 1; OK(passar() == 2 && E_S2E1, "a week later");
  agora -= 40 * DIA; OK(passar() == 1, "the clock went back");
  // Out, and not on the list yet.
  edgerunners("2026-10-22T12:00:00Z");
  por("tt1", VIDEOS(LINHA(1, 1, "Let You Down", "2022-09-13T07:00:00.000Z") "," LINHA(1, 2, "Like a Boy", "2022-09-13T07:00:00.000Z")));
  passar(); agora += DIA + 1;
  OK(cartoes() == 0 && passar() == 2 && paginas == 2, "%d lists", paginas);

  // Something did not answer: the card stays, and again in an hour.
  edgerunners("2026-12-23T12:00:00Z"); passar();
  agora += 7 * DIA + 1; foraDaRede = 1; passar();
  OK(E_S2E1 && avisos == 1, "the card went without network");
  OK(passar() == 0, "at once"); agora += HORA; foraDaRede = 0; OK(passar() == 2, "after an hour");
  edgerunners("2026-12-23T12:00:00Z"); firmeza = -1; passar();
  OK(cartoes() == 0, "no list"); firmeza = 2; agora += HORA; passar(); OK(E_S2E1, "the list came back");
  // The other file is full, or gone: nothing is asked again for it.
  nSalvos = 0; OK(E_S2E1 && passar() == 0, "the number is not in the other file");
  // The list does not come at the weekly check: the number it had stays.
  agora += 7 * DIA + 1; firmeza = -1; passar(); OK(E_S2E1 && !strcmp(v[0].tituloEp, "Second Start"), "the card went with the list"); firmeza = 2;
  agora += HORA; OK(passar() == 2 && E_S2E1, "again in an hour");
  // Another episode watched: at once.
  itens[0].visto++; OK(cartoes() == 0 && passar() == 2 && E_S2E1, "watched since");

  // Stopped (another profile, or something plays), forgotten.
  edgerunners("2026-12-23T12:00:00Z"); fora = 1; OK(passar() == 0, "stopped");
  fora = 0; paraNo = 2;
  OK(passar() == 2 && !paginas && !cartoes(), "cancelled before the catalogue");
  paraNo = 0;
  fora = 0; passar(); simklprox_esquecer();
  OK(cartoes() == 0 && !disco[0] && !disco[1], "forgotten");
  edgerunners("2026-12-23T12:00:00Z"); esqueceNo = 2; passar();
  OK(cartoes() == 0 && (!disco[1] || !strstr(disco[1], "tt1")), "forgotten in the middle of a look");
  edgerunners("2026-12-23T12:00:00Z"); saiAoGravar = 1; passar();
  OK(cartoes() == 0 && !disco[1], "signed out while the answers were being saved: the file came back");
  // Damaged files.
  { const char *ruins[] = { "", "nuvio-simkl-temporadas 2", "nuvio-simkl-temporadas 9\ntt1 0 7 0 1 1 200 - x\n", "nuvio-simkl-temporadas 2\nxx\n\ntt1 7 7\n",
      "nuvio-simkl-temporadas 2\ntt1 c1e 7 0 1 1 200 2 1 3 0 - - - no tab\n" };
    for (int i = 0; i < 5; i++) { edgerunners("2026-12-23T12:00:00Z"); disco[1] = strdup(ruins[i]); OK(cartoes() == 0 && passar() == 2 && E_S2E1, "damaged file %d", i); } }
}

// Sword Art Online: two IMDb ids, one TMDB id. The first season's page opens.
static void dividida(void) {
  doZero("2026-12-23T12:00:00Z");
  item(2, "tt20", "SAO II", 2014, SIMKLNOVA_VISTA, 2, 1, 1, "2024-01-05T10:00:00Z")->tmdb = 45;
  item(1, "tt10", "SAO", 2012, SIMKLNOVA_VISTA, 1, 1, 2, "2023-01-05T10:00:00Z")->tmdb = 45;
  item(3, "tt20", "SAO Extra", 2016, SIMKLNOVA_VISTA, 0, 1, 1, "2024-02-05T10:00:00Z")->principal = 0;
  item(4, "tt10", "SAO the film", 2017, SIMKLNOVA_OUTRA, 1, 1, 0, "")->filme = 1;
  por("/anime/2", PAGINA(TT("tt20"), LIGA("7", "2018", "tv", TT("tt20"))));
  por("/anime/episodes/7", EP1("\"Underworld\"", "\"2018-10-07T00:00:00+09:00\"", TVDB(3, 1)));
  por("tt10", VIDEOS(LINHA(1, 1, "A", "2012-07-08") "," LINHA(1, 2, "B", "2012-07-15") "," LINHA(2, 1, "C", "2014-07-05") "," LINHA(3, 1, "Underworld", "2018-10-07")));
  passar();
  OK(cartoes() == 1 && !strcmp(v[0].imdb, "tt10") && !strcmp(v[0].titulo, "SAO") && v[0].r.t == 3 && v[0].vistoMs == js_ms_iso("2024-02-05T10:00:00Z"), "%s S%d", v[0].imdb, v[0].r.t);
  itens[0].estado = SIMKLNOVA_OUTRA;
  OK(cartoes() == 0, "a season under the other id is being watched");
  // Not joined (no TMDB id): one card for the season both lead to.
  itens[0].estado = SIMKLNOVA_VISTA; itens[0].tmdb = 0;
  por("/anime/1", PAGINA(TT("tt10"), LIGA("7", "2018", "tv", TT("tt20"))));
  por("tt10", VIDEOS(LINHA(1, 1, "A", "2012-07-08") "," LINHA(1, 2, "B", "2012-07-15") "," LINHA(2, 1, "Underworld", "2018-10-07")));
  por("tt20", VIDEOS(LINHA(2, 1, "C", "2014-07-05") "," LINHA(3, 1, "Underworld", "2018-10-07")));
  passar();
  OK(cartoes() == 1 && !strcmp(v[0].imdb, "tt20"), "%d cards, %s", cartoes(), v[0].imdb);
}

// Two that could follow: the first one out, and the one whose row is next.
static void duas(void) {
  edgerunners("2026-12-23T12:00:00Z");
  por("/anime/100", PAGINA(TT("tt1"), LIGA("300", "2026", "tv", TT("tt1")) "," LIGA("200", "2026", "ona", TT("tt1")) "," LIGA("200", "2026", "ona", TT("tt1"))));
  por("/anime/episodes/300", EP1("\"Second Start\"", "\"2026-12-01T00:00:00+09:00\"", TVDB(3, 1)));
  passar();
  OK(E_S2E1 && salvas[0].simkl == 200, "%lld", salvas[0].simkl);
}

// Many shows, several at a time: the first cards do not wait for the last show.
static void muitas(void) {
  static char ids[300][24];
  doZero("2026-12-23T12:00:00Z");
  fios = 3;
  for (int i = 0; i < 260; i++) {
    snprintf(ids[i], sizeof ids[i], "tt%d", 1000 + i);
    char q[40]; snprintf(q, sizeof q, "2023-01-05T%02d:%02d:00Z", 23 - i / 60, 59 - i % 60);
    item(5000 + i, ids[i], "Show", 2020, SIMKLNOVA_VISTA, 1, 1, 1, q);
  }
  for (int i = 0; i < 10; i++) {   // those watched last, and one of the last
    int k = i < 9 ? i : 250;
    char a[64], b[600];
    snprintf(a, sizeof a, "/anime/%d", 5000 + k);
    snprintf(b, sizeof b, "{\"ids\":{\"simkl\":1,\"imdb\":\"%.20s\"},\"relations\":[{\"year\":2022,\"anime_type\":\"tv\",\"ids\":{\"simkl\":%d,\"imdb\":\"%.20s\"}}]}", ids[k], 9000 + k, ids[k]);
    por(a, b);
    por(ids[k], VIDEOS(LINHA(1, 1, "A", "2020-01-01") "," LINHA(2, 1, "New", "2022-01-01")));
  }
  // The linked season of the first three and of the last one has an episode.
  for (int i = 0; i < 4; i++) {
    char a[64];
    snprintf(a, sizeof a, "/anime/episodes/%d", 9000 + (i < 3 ? i : 250));
    por(a, EP1("\"New\"", "\"2022-01-01T00:00:00+09:00\"", TVDB(2, 1)));
  }
  passar();
  int n = cartoes();
  OK(n == 4 && avisos == 2 && noAviso == 3, "%d cards, %d builds, %d cards at the first", n, avisos, noAviso);
  OK(maisNoAr > 1 && maisNoAr <= 3, "%d at a time", maisNoAr);
  OK(!strcmp(v[0].imdb, "tt1000") && !strcmp(v[3].imdb, "tt1250"), "last watched first");
  OK(passar() == 0, "all of them are saved");
  reabrir(); assin = 7;
  OK(cartoes() == 4 && passar() == 0, "and on disk");
  // No network: it gives up, and the rest stay due.
  agora += 2 * DIA; foraDaRede = 1;
  { int p = passar(); OK(p >= 3 && p <= 6 && cartoes() == 4, "%d requests without network", p); }
}

// Hundreds of shows with a season to watch: every answer is kept, so nothing is
// asked twice and the row is not built over and over.
static void centenas(void) {
  static char ids[500][24];
  doZero("2026-12-23T12:00:00Z");
  fios = 3;
  for (int i = 0; i < 500; i++) {
    char q[40];
    snprintf(ids[i], sizeof ids[i], "tt%d", 100000 + i);
    snprintf(q, sizeof q, "%d-%02d-%02dT10:00:00Z", 2025 - i / 336, 12 - i / 28 % 12, 28 - i % 28);
    item(100000 + i, ids[i], "Show", 2020, SIMKLNOVA_VISTA, 1, 1, 1, q);
  }
  { int p = passar(); OK(p == 1000 && avisos == 2 && cartoes() == 500, "%d requests, %d builds, %d cards", p, avisos, cartoes()); }
  for (int k = 0; k < 3; k++) { agora += 600; OK(passar() == 0 && avisos == 2, "asked again, build %d", k); }
  // Not watched for longest, but its new season is this year's: first, however few fit.
  OK(simklnova_cartoes(itens, nItens, v, 64) == 64 && !strcmp(v[0].imdb, "tt100499") && !strcmp(v[1].imdb, "tt100000") && !strcmp(v[63].imdb, "tt100062"), "%s %s %s", v[0].imdb, v[1].imdb, v[63].imdb);
  reabrir();
  OK(cartoes() == 500 && passar() == 0 && nSalvos == 0, "after a restart");
  agora += DIA; OK(passar() == 500 && paginas == 500, "the next day, the links alone");
}

// What a review looked for: answers that are not Simkl's, and other add-ons in
// the middle of a look.
static void estranhas(void) {
  // A page of the network's own (a hotel's login), an error or half an answer
  // instead of Simkl's: as no answer.
  static const char *ruins[] = { "<html><body>Log in</body></html>", "{\"error\":\"x\"}", "", "{\"title\":\"x\",\"ids\":{\"simkl\":100},\"relations\":[{\"year\":2026,\"anime_",
                                 "{\"ids\":{\"simkl\":100}", "[{\"ids\":[1]", "nullx" };
  OK(inteiro(" {\"title\":\"\\\"}][\", \"ids\":{}} \n", '{'), "escaped quote and brackets in a title");
  for (int i = 0; i < (int)(sizeof ruins / sizeof *ruins); i++)
    for (int qual = 0; qual < 2; qual++) {
      edgerunners("2026-12-23T12:00:00Z"); passar();
      agora += 7 * DIA + 1;
      char *bom = ver(qual ? "/anime/episodes/200" : "/anime/100");
      por(qual ? "/anime/episodes/200" : "/anime/100", ruins[i]);
      passar();
      OK(E_S2E1, "the card went with a bad answer (%d, %d)", i, qual);
      por(qual ? "/anime/episodes/200" : "/anime/100", bom); free(bom);
      agora += HORA; OK(passar() == 2 && E_S2E1, "asked again in an hour (%d, %d)", i, qual);
    }
  // A show with no links at all: an answer, asked again the next day.
  edgerunners("2026-12-23T12:00:00Z"); por("/anime/100", "{\"title\":\"x\",\"ids\":{\"simkl\":100}}"); passar();
  agora += HORA; OK(cartoes() == 0 && passar() == 0, "no links");
  // Other add-ons, and Simkl or the list does not answer: the card stays.
  for (int qual = 0; qual < 2; qual++) {
    edgerunners("2026-12-23T12:00:00Z"); passar();
    assin = 8; if (qual) firmeza = -1; else foraDaRede = 1;
    passar();
    OK(E_S2E1, "other add-ons, no answer: the card went (%d)", qual);
    foraDaRede = 0; firmeza = 2; agora += HORA; passar();
    OK(E_S2E1, "and answered later (%d)", qual);
  }
  // Other add-ons, the same card: the pictures handed over were forgotten, and
  // the row is not built again to give this one back.
  edgerunners("2026-12-23T12:00:00Z"); passar();
  assin = 8; fotos = 0; passar();
  OK(E_S2E1 && avisos == 1 && fotos == 1 && !strcmp(foto, "tt1 2 1 https://a.example/2x1.jpg 3"), "other add-ons: %d pictures", fotos);
  // Other add-ons with many shows: the cards of those not looked up yet stay.
  static char ids[60][24];
  doZero("2026-12-23T12:00:00Z");
  for (int i = 0; i < 60; i++) { snprintf(ids[i], sizeof ids[i], "tt%d", 100000 + i); item(100000 + i, ids[i], "Show", 2020, SIMKLNOVA_VISTA, 1, 1, 1, "2025-01-01T10:00:00Z"); }
  passar(); OK(cartoes() == 60, "%d of 60", cartoes());
  assin = 8; avisos = 0; paraNo = pedidos + 50; passar(); paraNo = 0; fora = 0;
  OK(cartoes() == 60, "half way through the look: %d of 60", cartoes());
  passar(); OK(cartoes() == 60 && !avisos, "%d of 60, %d builds for the same cards", cartoes(), avisos);
}

int main(void) {
  regra();
  quais();
  quando();
  dividida();
  duas();
  muitas();
  centenas();
  estranhas();
  printf("%s: %d checks, %d failed\n", falhas ? "FAIL" : "PASS", provas, falhas);
  return falhas != 0;
}
