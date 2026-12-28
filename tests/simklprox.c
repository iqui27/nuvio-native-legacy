// The next episode of an anime on the Continue watching card (simklprox.c).
//
// The shows are real, from a text file, one record per line, split by tabs:
//   S  id  title
//   E  entry  number  tvdb  tmdb  date  title   a Simkl episode, in story order
//   L  source                                   n Nuvio, c Cinemeta, x and a = add-ons
//   R  season:episode  date  title              a row of that list
// A list equal to an earlier one of the show is left out. One Piece starts at
// its season 22, or the file would be ten times as long.
#define time tempo
#include <time.h>
#undef time
static long long agora = 1800000000;
static long long tempoFalso(void *p) { (void)p; return agora; }
#define time(x) tempoFalso(x)
#include "../src/simklprox.c"
#undef time

static int falhas, provas;
#define OK(c, ...) do { provas++; if (!(c)) { falhas++; printf("FAIL line %d: ", __LINE__); printf(__VA_ARGS__); puts(""); } } while (0)

#define MAXE 2048
typedef struct { SimklepsEp ep; long long entrada; int numero; char *data, *nome; } Ep;
typedef struct {
  char id[24], titulo[80];
  Ep *eps; int nEps;
  SimklepsLinha *l[4]; int n[4];
} Serie;
static Serie series[16]; static int nSeries;

static SimklepsPar par(const char *s) {
  SimklepsPar p = {0, 0};
  if (sscanf(s, "%d:%d", &p.t, &p.e) != 2) p.t = p.e = 0;
  return p;
}

static void ler(const char *arq) {
  static char linha[600];
  FILE *f = fopen(arq, "r");
  int qual = 0;
  Serie *s = NULL;
  if (!f) { perror(arq); exit(1); }
  while (fgets(linha, sizeof linha, f)) {
    char *c[7] = {0};
    int k = 0;
    linha[strcspn(linha, "\n")] = 0;
    for (char *p = linha; k < 7; k++) { c[k] = p; if (!(p = strchr(p, '\t'))) break; *p++ = 0; }
    if (c[0][0] == 'S') {
      s = &series[nSeries++];
      snprintf(s->id, sizeof s->id, "%s", c[1]); snprintf(s->titulo, sizeof s->titulo, "%s", c[2]);
      s->eps = calloc(MAXE, sizeof *s->eps);
    } else if (c[0][0] == 'E')
      s->eps[s->nEps++] = (Ep){ { par(c[3]), par(c[4]) }, atoll(c[1]), atoi(c[2]), strdup(c[5]), strdup(c[6]) };
    else if (c[0][0] == 'L') { qual = (int)(strchr("ncxa", c[1][0]) - "ncxa"); s->l[qual] = calloc(MAXE, sizeof **s->l); }
    else if (c[0][0] == 'R') {
      SimklepsPar p = par(c[1]);
      s->l[qual][s->n[qual]++] = (SimklepsLinha){ p.t, p.e, strdup(c[2]), strdup(c[3]) };
    }
  }
  fclose(f);
}

static Serie *serie(const char *id) {
  for (int i = 0; i < nSeries; i++) if (!strcmp(series[i].id, id)) return &series[i];
  printf("no show %s\n", id); exit(1);
}
static int epDe(const Serie *s, long long entrada, int numero) {
  for (int i = 0; i < s->nEps; i++) if (s->eps[i].entrada == entrada && s->eps[i].numero == numero) return i;
  return -1;
}

// The card when every episode before `alvo` has been watched and `alvo` is next.
// `info`: Simkl's title and date are known.
static int escolher(const Serie *s, int alvo, int f, int info, SimklProx *r) {
  static SimklepsEp e[MAXE];
  static const SimklepsFonte fontes[] = { SIMKLEPS_NUVIO, SIMKLEPS_CINEMETA, SIMKLEPS_ADDON, SIMKLEPS_ADDON };
  SimklepsLista l = { s->l[f], s->n[f] }, n = { s->l[0], s->n[0] }, c = { s->l[1], s->n[1] };
  const Ep *a = &s->eps[alvo];
  unsigned falta;
  for (int i = 0; i < alvo; i++) e[i] = s->eps[i].ep;
  SimklProxPedido p = { s->id, a->entrada, a->numero, 0, e, alvo, a->numero > 1 ? epDe(s, a->entrada, a->numero - 1) : -1,
                        info ? a->nome : "", info ? a->data : "" };
  return simklprox_escolher(&p, fontes[f], &l, &n, &c, r, &falta);
}

static void cartao(const char *id, long long entrada, int numero, int f, int t, int e) {
  Serie *s = serie(id);
  SimklProx r;
  int alvo = epDe(s, entrada, numero);
  if (alvo < 0 || !s->l[f]) { OK(0, "%s %lld E%d: not in the file", id, entrada, numero); return; }
  escolher(s, alvo, f, 1, &r);
  OK(r.t == t && r.e == e, "%s %lld E%d on list %c: S%dE%d, expected S%dE%d", s->titulo, entrada, numero, "ncxa"[f], r.t, r.e, t, e);
}

// ---- known cases -------------------------------------------------------------

static void casos(void) {
  // The same episode is S22E1123 on one list and S22E38 on another.
  cartao("tt0388629", 38636, 1123, 0, 22, 1123);
  cartao("tt0388629", 38636, 1123, 1, 22, 38);
  // Nuvio's list has the episodes in another order: Heavy Metal Queen follows
  // the third one there, and Simkl's fourth is Gateway Shuffle. No number.
  cartao("tt0213338", 37089, 4, 1, 1, 4);
  cartao("tt0213338", 37089, 4, 0, 0, 0);
  cartao("tt0213338", 37089, 3, 0, 1, 2);
  // Season 2 is S2 on TVDB and goes on as S1E13 on TMDB, first episode included.
  cartao("tt21975436", 2532478, 1, 0, 1, 13);
  cartao("tt21975436", 2532478, 2, 0, 1, 14);
  cartao("tt21975436", 2532478, 1, 1, 2, 1);
  // The numbers inside a later entry start at 1 again.
  cartao("tt4508902", 1977094, 12, 0, 3, 12);
  // Its second part, still a placeholder on Simkl: the list has it by date.
  cartao("tt4508902", 2978034, 1, 0, 3, 13);
}

// Every point of every show: a number that belongs to another episode is a bug.
static void varredura(void) {
  int pontos = 0, com = 0, semInfo = 0, errados = 0;
  for (int k = 0; k < nSeries; k++) {
    Serie *s = &series[k];
    int passo = s->nEps > 200 ? 7 : 1;
    for (int f = 0; f < 4; f++) {
      if (!s->l[f]) continue;
      for (int i = 0; i < s->nEps; i += s->nEps - i > 60 ? passo : 1) {
        SimklProx r;
        const Ep *a = &s->eps[i];
        pontos++;
        if (escolher(s, i, f, 1, &r)) {
          com++;
          if (simkleps_mesmo(a->data, a->nome, r.data, r.titulo) == -1) {
            // Not the same by date and title: only fine when no other row is.
            for (int j = 0; j < s->n[f]; j++)
              if (simkleps_mesmo(a->data, a->nome, s->l[f][j].data, s->l[f][j].nome) == 1) {
                errados++;
                printf("wrong: %s E%d \"%s\" on %c -> S%dE%d \"%s\"\n", s->titulo, a->numero, a->nome, "ncxa"[f], r.t, r.e, r.titulo);
                break;
              }
          }
        }
        // Without Simkl's title and date the first episode of an entry cannot
        // be proven; the others still get their number.
        if (escolher(s, i, f, 0, &r)) { semInfo++; OK(a->numero > 1, "%s: first episode without proof", s->titulo); }
      }
    }
  }
  printf("%d points: %d with a number, %d title only, %d wrong; without Simkl's title %d with a number\n",
         pontos, com, pontos - com, errados, semInfo);
  OK(errados == 0, "%d wrong", errados);
  // The rest: One Piece's coming episodes, which no list has yet, and Cowboy
  // Bebop's rows in another order.
  OK(com * 100 >= pontos * 93, "only %d of %d got a number", com, pontos);
}

static void regra(void) {
  SimklepsLinha l[] = { {1, 1, "2020-01-01", "One"}, {1, 2, "2020-01-08", "Two"}, {1, 3, "2020-01-15", "Three"}, {3, 1, "2022-01-01", "Later"} };
  SimklepsEp e[] = { {{1, 1}, {1, 1}}, {{1, 2}, {1, 2}}, {{1, 3}, {1, 3}} };
  SimklepsLista lista = { l, 4 }, nada = { NULL, 0 };
  SimklProxPedido p = { "tt9", 1, 3, 0, e, 2, 1, "", "" };
  SimklProx r;
  unsigned falta;
#define ESC() simklprox_escolher(&p, SIMKLEPS_CINEMETA, &lista, NULL, NULL, &r, &falta)
  OK(ESC() == 1 && r.t == 1 && r.e == 3 && !strcmp(r.titulo, "Three"), "plain next");
  // A title the list has in another language, same day: no reason to doubt.
  p.titulo = "Drei"; p.data = "2020-01-15";
  OK(ESC() == 1 && r.e == 3, "other language");
  // Disagrees, but nothing else on the list fits either: the count stands.
  p.titulo = "Rescheduled"; p.data = "2020-06-01";
  OK(ESC() == 1 && r.e == 3, "no better row");
  // Disagrees and is plainly another row.
  p.titulo = "One"; p.data = "2020-01-01";
  OK(ESC() == 0 && r.t == 0 && r.e == 0 && !r.titulo[0], "another row fits");
  // The last one of the season, and the next season on the list is not season 2.
  p = (SimklProxPedido){ "tt9", 1, 4, 0, e, 3, 2, "", "" };
  OK(ESC() == 0, "a hole in the list");
  // Episode number - 1 is not among the watched ones.
  p = (SimklProxPedido){ "tt9", 1, 3, 0, e, 1, -1, "Three", "2020-01-15" };
  OK(ESC() == 0, "last watched one unknown");
  // Nothing watched yet: only the first episode, and only when it is that one.
  p = (SimklProxPedido){ "tt9", 1, 1, 0, NULL, 0, -1, "One", "2020-01-01" };
  OK(ESC() == 1 && r.t == 1 && r.e == 1, "never started");
  p.titulo = "Spin-off"; p.data = "2021-05-05";
  OK(ESC() == 0, "a spin-off's first episode");
  p.titulo = p.data = "";
  OK(ESC() == 0, "never started, no title");
  // A new entry whose first episode is not on the list yet (its title is only
  // "Episode 1"), after three watched ones.
  p = (SimklProxPedido){ "tt9", 2, 1, 0, e, 3, -1, "Episode 1", "2027-01-09" };
  OK(ESC() == 0, "new season not listed");
  // A second part TVDB keeps in season 1 (Spy x Family): its E2 follows S1E3,
  // it is not S1E2.
  SimklepsLinha l2[] = { {1, 1, "2020-01-01", "One"}, {1, 2, "2020-01-08", "Two"}, {1, 3, "2020-07-01", "Three"}, {1, 4, "2020-07-08", "Four"} };
  lista = (SimklepsLista){ l2, 4 };
  p = (SimklProxPedido){ "tt9", 2, 2, 0, e, 3, 2, "Four", "2020-07-08" };
  OK(ESC() == 1 && r.t == 1 && r.e == 4, "second part of season 1");
  // Two episodes of one day, the other way round on this list: the date alone
  // proves nothing when the title is on the other row.
  SimklepsLinha l3[] = { {1, 1, "2020-01-01", "One"}, {1, 2, "2020-01-08", "The Escape"}, {1, 3, "2020-01-08", "The Trial"}, {1, 4, "2020-01-15", "The Escape Again"} };
  lista = (SimklepsLista){ l3, 4 };
  p = (SimklProxPedido){ "tt9", 1, 2, 0, e, 1, 0, "The Trial", "2020-01-08" };
  OK(ESC() == 0, "same day, other order: S%dE%d", r.t, r.e);
  p.titulo = "The Escape";
  OK(ESC() == 1 && r.e == 2, "same day, same order");
  p.titulo = "O Julgamento";
  OK(ESC() == 1 && r.e == 2, "same day, title in another language");
  p.titulo = "Episode 2";
  OK(ESC() == 1 && r.e == 2, "same day, no title yet");
  // Two halves with one title, aired together: the count says which.
  l3[1].nome = "The Trial (1)"; l3[2].nome = "The Trial (2)"; p.titulo = "The Trial (1)";
  OK(ESC() == 1 && r.e == 2, "two parts in one day");
  // The catalogs write the halves in different ways: "(2)" is "Part 2".
  l3[1].nome = "The Trial Part 2"; l3[2].nome = "The Trial (1)"; p.titulo = "The Trial (2)";
  OK(ESC() == 1 && r.e == 2, "two parts, written in two ways");
  p.titulo = "The Trial (1)";
  OK(ESC() == 0, "two parts, the other way round: S%dE%d", r.t, r.e);
  l3[1].nome = "The Trial (1)"; l3[2].nome = "The Trial (2)"; p.titulo = "The Trial";
  OK(ESC() == 1 && r.e == 2, "two parts here, no part number on Simkl");
  l3[1].nome = "The Escape"; l3[2].nome = "The Trial";
  // The title of an episode of another day is no reason to doubt the date.
  p.titulo = "One";
  OK(ESC() == 1 && r.e == 2, "a title used twice");
  // The same for the first episode of an entry.
  l3[0] = (SimklepsLinha){1, 1, "2020-01-08", "The Beginning"};
  p = (SimklProxPedido){ "tt9", 1, 1, 0, NULL, 0, -1, "The Trial", "2020-01-08" };
  OK(ESC() == 0, "first episode, same day, other order");
  p.titulo = "The Beginning";
  OK(ESC() == 1 && r.e == 1, "first episode, same day");
  // The next entry's first episode, after one or two bonus episodes of the
  // season watched (Dragon Ball Kai S1E98): only when its date or title says so.
  { SimklepsLinha k[] = { {1, 1, "2020-01-01", "One"}, {1, 2, "2020-01-08", "Two"}, {1, 3, "2020-03-01", "Bonus"},
                          {1, 4, "2020-03-08", "Bonus Again"}, {2, 1, "2021-01-01", "Back"}, {2, 2, "2021-01-08", "Again"} };
    SimklepsLista kai = { k, 6 };
#define KAI() simklprox_escolher(&p, SIMKLEPS_CINEMETA, &kai, NULL, NULL, &r, &falta)
    p = (SimklProxPedido){ "tt9", 3, 1, 0, e, 2, -1, "Back", "2021-01-01" };
    OK(KAI() == 1 && r.t == 2 && r.e == 1 && !r.mesma, "after two bonus episodes: S%dE%d %d", r.t, r.e, r.mesma);
    p.titulo = "Unknown"; p.data = "2022-01-01";
    OK(KAI() == 0 && !r.mesma, "nothing on the list fits: S%dE%d", r.t, r.e);
    // One step into another season is not a leftover.
    p.titulo = "Again"; p.data = "2021-01-08";
    OK(KAI() == 0, "second episode of the next season: S%dE%d", r.t, r.e);
    // Three rows are a season somebody has not watched.
    k[4] = (SimklepsLinha){1, 5, "2020-03-15", "Bonus Three"}; k[5] = (SimklepsLinha){2, 1, "2021-01-01", "Back"};
    p.titulo = "Back"; p.data = "2021-01-01";
    OK(KAI() == 0, "after three rows: S%dE%d", r.t, r.e);
    // A second half the list keeps in the season watched.
    p.titulo = "Bonus"; p.data = "2020-03-01";
    OK(KAI() == 1 && r.t == 1 && r.e == 3 && r.mesma == 1, "same season: S%dE%d %d", r.t, r.e, r.mesma);
    p.titulo = "Bonus Again"; p.data = "2020-03-08";
    OK(KAI() == 0, "do not skip an unwatched row inside the same season");
    // An episode in the middle of an entry never steps over anything.
    p = (SimklProxPedido){ "tt9", 1, 3, 0, e, 2, 1, "Back", "2021-01-01" };
    OK(KAI() == 0, "only for a first episode: S%dE%d", r.t, r.e);
#undef KAI
  }
  lista = nada;
  OK(ESC() == 0, "no list");
  lista = (SimklepsLista){ l, 4 };
  p.numero = 0;
  OK(ESC() == 0, "no number");
}

// ---- the saved answers -------------------------------------------------------

static char *disco;
static int gravacoes, paginas, referencias, firmeza = 2, semLista, semReferencia;
static unsigned assin = 7;
static int trocaNoMeio, saiNoMeio;
static pthread_mutex_t gm = PTHREAD_MUTEX_INITIALIZER;
char *dados_ler(const char *nome) { OK(!strcmp(nome, "simkl-proximos.txt"), "%s", nome); return disco ? strdup(disco) : NULL; }
int dados_gravar_leve(const char *nome, const char *t) { (void)nome; free(disco); disco = strdup(t); gravacoes++; return 1; }
static int temporadas;
int dados_apagar(const char *nome) {
  if (!strcmp(nome, SIMKLNOVA_ARQ)) { temporadas++; return 1; }   // goes with it (simklnova.c)
  OK(!strcmp(nome, "simkl-proximos.txt"), "%s", nome); free(disco); disco = NULL; return 1; }

static const char LISTA[] = "{\"meta\":{\"videos\":["
  "{\"season\":0,\"episode\":1,\"title\":\"Special\"},"
  "{\"season\":2,\"episode\":2,\"title\":\"B 2\",\"thumbnail\":\"https://a.example/b 2.jpg\",\"released\":\"2021-01-08T15:00:00.000Z\"},"
  "{\"season\":1,\"episode\":2,\"title\":\"A \\\"2\\\"\\nline\",\"thumbnail\":\"https:\\/\\/a.example\\/s1e2.jpg?x=1&y=%20\",\"released\":\"2020-01-08T15:00:00.000Z\"},"
  "{\"season\":1,\"episode\":1,\"title\":\"A 1\",\"released\":\"2020-01-01T15:00:00.000Z\"},"
  "{\"season\":2,\"episode\":1,\"title\":\"B 1\",\"released\":\"2021-01-01T15:00:00.000Z\"}]}}";
static SimklepsFonte daFonte = SIMKLEPS_CINEMETA;
static char *pagina(const char *id, SimklepsFonte *f, int *firme) {
  pthread_mutex_lock(&gm);
  paginas++;
  if (trocaNoMeio) assin = 9;
  if (saiNoMeio) simklprox_esquecer();
  *f = daFonte; *firme = firmeza;
  char *r = semLista ? NULL : strdup(LISTA);
  pthread_mutex_unlock(&gm);
  (void)id;
  return r;
}
static char *referencia(const char *id, SimklepsFonte f) {
  (void)id; (void)f;
  pthread_mutex_lock(&gm); referencias++; pthread_mutex_unlock(&gm);
  return semReferencia ? NULL : strdup(LISTA);
}
static unsigned assinatura(void) { return assin; }
static unsigned aoEsperar;   // the add-ons that arrive during the wait
static int outroPerfil;
static int esperar(void) { if (aoEsperar) assin = aoEsperar; return !outroPerfil; }
static int antesDaPagina(void *ctx) { return paginas == *(int *)ctx; }
static void reabrir(void) { free(salvos); salvos = NULL; nSalvos = carregado = 0; }   // the app starts again

static int fotos; static char fotoUma[400];
void arte_reserva_still(const char *imdb, int t, int e, const char *foto, int absoluto, const char *data) {
  fotos++;
  if (e == 2 && t == 1) snprintf(fotoUma, sizeof fotoUma, "%s %d %d %s %d %s", imdb, t, e, foto, absoluto, data);
}

static int limpas;   // times the pictures handed over were forgotten
void arte_reserva_stills_esquecer(void) { limpas++; }

static void *concorrente(void *u) {
  static const SimklepsEp e[] = { {{1, 1}, {1, 1}} };
  char id[24];
  SimklProx r;
  for (int i = 0; i < 40; i++) {
    snprintf(id, sizeof id, "tt%d", 500 + i % 20);
    SimklProxPedido p = { id, (long long)(size_t)u, 2, 0, e, 1, 0, "", "" };
    if (!simklprox_salvo(id, p.simkl, 2, 0, &r)) simklprox_resolver(&p, &r);
    if (r.t != 1 || r.e != 2) { pthread_mutex_lock(&gm); falhas++; pthread_mutex_unlock(&gm); }
  }
  return NULL;
}

// THE FIRST EPISODE OF A NEW SEASON (simklnova.c), which keeps the answer itself:
// none of it is saved here, and it is told when a source did not answer.
static void novas(void) {
  SimklepsEp a[] = { {{1, 1}, {1, 1}}, {{1, 2}, {1, 2}} };
  int duvida = 0, g = gravacoes, n = nSalvos, p;
  SimklProxPedido s = { "tt70", 700, 1, 5, a, 2, -1, "B 1", "2021-01-01", &duvida };
  SimklProx r;
  unsigned uso, ep = simklprox_epoca();
  semLista = semReferencia = 1;
  OK(!simklprox_resolver(&s, &r) && duvida == 1, "no list: may be there (%d)", duvida);
  semLista = semReferencia = 0; firmeza = 1;
  OK(simklprox_resolver(&s, &r) && duvida == 1, "an add-on did not answer (%d)", duvida);
  firmeza = 2;
  s.titulo = "Not there"; s.data = "2029-01-01"; p = paginas;
  OK(!simklprox_resolver(&s, &r) && duvida == 0 && paginas == p + 1, "not on the list (%d)", duvida);
  s.titulo = "B 1"; s.data = "2021-01-01";
  for (int i = 0; i < 2; i++) OK(simklprox_resolver(&s, &r) && r.t == 2 && r.e == 1 && !r.mesma && r.absoluto == 3 && duvida == 0, "found: S%dE%d", r.t, r.e);
  s = (SimklProxPedido){ "tt71", 710, 1, 5, a, 1, -1, "", "2020-01-08", &duvida };
  OK(simklprox_resolver(&s, &r) && r.t == 1 && r.e == 2 && r.mesma == 1 && r.foto[0], "same season: S%dE%d %d", r.t, r.e, r.mesma);
  OK(nSalvos == n && gravacoes == g, "saved here: %d answers, %d writes", nSalvos - n, gravacoes - g);
  // At launch the add-ons are not known yet: those of the answers on screen are,
  // also when all of them are kept elsewhere.
  assin = 8;
  OK(simklprox_resolver(&s, &r) && gravacoes == g + 1, "other add-ons");
  assin = 1; reabrir();
  OK(simklprox_assinatura(&uso) == 1 && uso == 8, "in use: %x", uso);
  assin = 7;
  outroPerfil = 1; OK(!simklprox_pronto(), "the profile changed"); outroPerfil = 0;
  OK(simklprox_pronto() && simklprox_assinatura(NULL) == 7, "ready");
  OK(simklprox_epoca() == ep, "nothing was forgotten");
  g = temporadas;
  simklprox_esquecer();
  OK(simklprox_epoca() != ep && temporadas == g + 1, "signed out: both files go");
}

static void salvas(void) {
  SimklepsEp a[] = { {{1, 1}, {1, 1}} }, b[] = { {{1, 1}, {1, 1}}, {{2, 1}, {2, 1}} };
  SimklProxPedido s1 = { "tt1", 10, 2, 0, a, 1, 0, "", "" }, s2 = { "tt1", 20, 2, 0, b, 2, 1, "", "" };
  SimklProxListas l = { esperar, pagina, referencia, assinatura };
  SimklProx r;
  OK(!simklprox_resolver(&s1, &r) && !r.e, "no lists connected");
  OK(!simklprox_salvo("tt1", 10, 2, 0, &r), "no lists connected, saved");
  simklprox_listas(&l);

  OK(!simklprox_salvo("tt1", 10, 2, 0, &r), "nothing saved yet");
  OK(simklprox_resolver(&s1, &r) && r.t == 1 && r.e == 2 && paginas == 1 && gravacoes == 1, "first time");
  OK(!strcmp(r.foto, "https://a.example/s1e2.jpg?x=1&y=%20") && r.absoluto == 2, "picture %s, place %d", r.foto, r.absoluto);
  // Two seasons of one show, both at episode 2: Simkl's id tells them apart.
  OK(!simklprox_salvo("tt1", 20, 2, 0, &r), "the other season's answer was used");
  OK(simklprox_resolver(&s2, &r) && r.t == 2 && r.e == 2, "second season S%dE%d", r.t, r.e);
  for (int volta = 0; volta < 2; volta++, reabrir()) {
    OK(simklprox_salvo("tt1", 10, 2, 0, &r) && r.t == 1 && r.e == 2 && !strcmp(r.data, "2020-01-08T15:00:00.000Z"), "saved: S%dE%d %s", r.t, r.e, r.data);
    OK(!strncmp(r.titulo, "A \"2\"", 5) && !strchr(r.titulo, '\n'), "title with quotes and a line break: %s", r.titulo);
    OK(!strcmp(r.foto, "https://a.example/s1e2.jpg?x=1&y=%20") && r.absoluto == 2, "saved picture %s, place %d", r.foto, r.absoluto);
    OK(simklprox_salvo("tt1", 20, 2, 0, &r) && r.t == 2, "saved, second season");
    OK(!r.foto[0] && r.absoluto == 4 && !strcmp(r.titulo, "B 2"), "an address with a space is not kept: %s, %d, %s", r.foto, r.absoluto, r.titulo);
  }
  // At launch, before anything is asked.
  reabrir();
  simklprox_fotos();
  OK(fotos == 2 && !strcmp(fotoUma, "tt1 1 2 https://a.example/s1e2.jpg?x=1&y=%20 2 2020-01-08T15:00:00.000Z"), "%d pictures at launch, %s", fotos, fotoUma);
  OK(!simklprox_salvo("tt1", 10, 3, 0, &r), "another episode");
  assin = 8;
  OK(!simklprox_salvo("tt1", 10, 2, 0, &r), "another list is in use");
  assin = 7;

  agora += 7 * 86400 - 5;
  OK(simklprox_salvo("tt1", 10, 2, 0, &r), "holds for a week");
  agora += 10;
  OK(!simklprox_salvo("tt1", 10, 2, 0, &r) && r.t == 1 && r.e == 2, "not longer: only a guess");
  assin = 8;
  OK(!simklprox_salvo("tt1", 10, 2, 0, &r) && !r.e, "no guess from another list");
  assin = 7;
  semLista = 1;
  OK(simklprox_resolver(&s1, &r) && r.e == 2, "no list now: the old answer");
  OK(!simklprox_salvo("tt1", 10, 2, 0, &r), "and it stays run out");
  semLista = 0;
  // Add-ons not known yet: not the final list. Nothing is saved.
  firmeza = 0;
  int g = gravacoes;
  OK(simklprox_resolver(&s1, &r) && r.e == 2 && gravacoes == g, "old answer while the add-ons load");
  { SimklProxPedido n = s1; n.imdb = "tt2"; OK(!simklprox_resolver(&n, &r) && !r.e && gravacoes == g, "a number from a list that may not be the page's"); }
  // An add-on that did not answer: for an hour.
  firmeza = 1;
  OK(simklprox_resolver(&s1, &r) && gravacoes == g + 1, "saved");
  agora += 3590;
  OK(simklprox_salvo("tt1", 10, 2, 0, &r), "an hour");
  agora += 20;
  OK(!simklprox_salvo("tt1", 10, 2, 0, &r), "not longer than an hour");
  firmeza = 2;
  // Without a number: a day.
  { SimklProxPedido n = { "tt3", 30, 9, 0, a, 1, -1, "", "" };
    OK(!simklprox_resolver(&n, &r) && !r.e, "no number");
    OK(simklprox_salvo("tt3", 30, 9, 0, &r) && !r.e, "saved without a number");
    agora += 86410;
    OK(!simklprox_salvo("tt3", 30, 9, 0, &r), "a day"); }
  // Two profiles with the same entry at episode 1. One never watched season 1:
  // no number. The other finished it, and must not get that answer.
  { SimklepsEp t1[] = { {{1, 1}, {1, 1}}, {{1, 2}, {1, 2}} };
    SimklProxPedido sem = { "tt5", 50, 1, 0, NULL, 0, -1, "B 1", "2021-01-01" }, com = { "tt5", 50, 1, 77, t1, 2, -1, "B 1", "2021-01-01" };
    OK(!simklprox_resolver(&sem, &r) && simklprox_salvo("tt5", 50, 1, 0, &r) && !r.e, "season 1 not watched");
    OK(!simklprox_salvo("tt5", 50, 1, 77, &r), "the other profile's answer was used");
    OK(simklprox_resolver(&com, &r) && r.t == 2 && r.e == 1, "season 1 watched: S%dE%d", r.t, r.e);
    reabrir();
    OK(simklprox_salvo("tt5", 50, 1, 77, &r) && r.t == 2 && simklprox_salvo("tt5", 50, 1, 0, &r) && !r.e, "each its own, saved"); }
  // The clock was wrong when it was saved.
  OK(simklprox_resolver(&s1, &r), "again");
  agora -= 400LL * 86400;
  OK(!simklprox_salvo("tt1", 10, 2, 0, &r), "saved in the future");
  agora += 400LL * 86400;

  // An add-on's list with numbers that differ needs another to compare with.
  { SimklepsEp d[] = { {{1, 1}, {2, 1}} };
    SimklProxPedido n = { "tt4", 40, 2, 0, d, 1, 0, "", "" };
    daFonte = SIMKLEPS_ADDON; semReferencia = 1; referencias = 0;
    int antes = paginas;
    OK(!simklprox_resolver_se(&n, &r, antesDaPagina, &antes) && paginas == antes + 1 && !referencias,
       "cancelled after the page: %d reference lists", referencias);
    simklprox_resolver(&n, &r);
    OK(referencias == 1 || referencias == 2, "%d reference lists", referencias);
    agora += 3700;
    OK(!simklprox_salvo("tt4", 40, 2, 0, &r), "a missing reference list: an hour");
    daFonte = SIMKLEPS_CINEMETA; semReferencia = 0; }

  // Ids that are not IMDb's, or would break the file.
  { const char *ruins[] = { "tmdb:1", "tt1 2", "", "tt123456789012345678901234567890" };
    for (int i = 0; i < 4; i++) { SimklProxPedido n = s1; n.imdb = ruins[i]; g = gravacoes; OK(!simklprox_resolver(&n, &r) && gravacoes == g, "\"%s\"", ruins[i]); } }

  // A damaged file, a file of another version.
  { const char *ruins[] = { "", "nuvio-simkl-proximos 3 7\n", "nuvio-simkl-proximos 3", "nuvio-simkl-proximos 3 7\nxx\n1 2\n\n9 9 9 9 0 9 9 9 tt1", "nuvio-simkl-proximos 9\n1 1 1 1 1 1 1 tt1 - - x\n",
      "nuvio-simkl-proximos 2\n1800700000 7 10 2 1 2 2 tt1 - - A 2\n" };
    for (int i = 0; i < 6; i++) { reabrir(); free(disco); disco = strdup(ruins[i]); OK(!simklprox_salvo("tt1", 10, 2, 0, &r), "damaged file %d", i); } }
  // The add-ons change while the lists are on their way: not saved.
  reabrir(); free(disco); disco = NULL;
  { g = gravacoes; trocaNoMeio = 1;
    OK(!simklprox_resolver(&s1, &r) && !r.e && gravacoes == g, "a number after the add-ons changed");
    trocaNoMeio = 0; assin = 7; }
  // Another list in use: its pictures only, now and at the next launch.
  { SimklProxPedido n = s1;
    int f0, l0 = limpas;
    assin = 7; simklprox_resolver(&n, &r);
    OK(limpas == l0, "same list, pictures forgotten");
    assin = 8; n.imdb = "tt6"; simklprox_resolver(&n, &r);
    OK(limpas == l0 + 1, "another list, pictures kept");
    reabrir(); f0 = fotos; simklprox_fotos();
    OK(fotos == f0 + 1 && !strncmp(fotoUma, "tt6 ", 4), "%d pictures at launch, %s", fotos - f0, fotoUma);
    // A list of no saved answer (the add-ons still coming in) changes nothing.
    assin = 5; g = gravacoes; l0 = limpas;
    OK(!simklprox_salvo("tt1", 10, 2, 0, &r) && limpas == l0 && gravacoes == g, "an unknown list");
    // Back to the first: known from its saved answer, without a lookup.
    assin = 7;
    OK(simklprox_salvo("tt1", 10, 2, 0, &r) && limpas == l0 + 1 && gravacoes == g + 1, "back to the first list");
    OK(simklprox_salvo("tt1", 10, 2, 0, &r) && limpas == l0 + 1 && gravacoes == g + 1, "written once");
    reabrir(); f0 = fotos; simklprox_fotos();
    OK(fotos == f0 + 1 && !strncmp(fotoUma, "tt1 ", 4), "%d pictures at launch, %s", fotos - f0, fotoUma); }
  // The account signs out: nothing is left, and a lookup on its way saves nothing.
  OK(simklprox_resolver(&s1, &r) && disco && simklprox_salvo("tt1", 10, 2, 0, &r), "before signing out");
  simklprox_esquecer();
  OK(!disco && !simklprox_salvo("tt1", 10, 2, 0, &r) && !r.e, "saved after signing out");
  { g = gravacoes; saiNoMeio = 1;
    simklprox_resolver(&s1, &r);
    OK(!disco && gravacoes == g && !simklprox_salvo("tt1", 10, 2, 0, &r), "saved while signing out");
    saiNoMeio = 0; }
  // Another profile opens during the wait: nothing is read or saved.
  { int lidas = paginas; g = gravacoes; outroPerfil = 1;
    OK(!simklprox_resolver(&s1, &r) && !r.e && paginas == lidas && gravacoes == g, "another profile");
    outroPerfil = 0; }
  // At launch the add-ons come during the wait: saved under theirs, and the
  // next launch does not read the list again.
  { assin = 5; aoEsperar = 7; g = gravacoes;
    OK(simklprox_resolver(&s1, &r) && r.e == 2 && gravacoes == g + 1 && simklprox_salvo("tt1", 10, 2, 0, &r), "launch");
    reabrir(); assin = 5; int lidas = paginas;
    OK(!simklprox_salvo("tt1", 10, 2, 0, &r) && simklprox_resolver(&s1, &r) && r.e == 2 && paginas == lidas, "the list was read again");
    aoEsperar = 0; reabrir(); free(disco); disco = NULL; }
  // An episode still to air: its list is read again the next day.
  { long long antes = agora;
    agora = 1577800000;   // 2019-12-31
    OK(simklprox_resolver(&s1, &r) && r.e == 2, "to air");
    agora += 86400 - 5; OK(simklprox_salvo("tt1", 10, 2, 0, &r), "a day");
    agora += 10; OK(!simklprox_salvo("tt1", 10, 2, 0, &r), "not longer than a day");
    agora = antes; }
  // More shows than fit.
  reabrir(); free(disco); disco = NULL;
  for (int i = 0; i < MAX + 30; i++) {
    char id[24];
    snprintf(id, sizeof id, "tt%d", 1000 + i);
    SimklProxPedido n = s1; n.imdb = id;
    agora++;
    simklprox_resolver(&n, &r);
  }
  reabrir();
  OK(simklprox_salvo("tt1229", 10, 2, 0, &r) && !simklprox_salvo("tt1000", 10, 2, 0, &r) && nSalvos == MAX, "%d saved", nSalvos);

  pthread_t f[4];
  for (size_t i = 0; i < 4; i++) pthread_create(&f[i], NULL, concorrente, (void *)(i + 1));
  for (int i = 0; i < 4; i++) pthread_join(f[i], NULL);
  free(disco); disco = NULL; reabrir();
}

int main(int argc, char **argv) {
  if (argc < 2) return 2;
  ler(argv[1]);
  casos();
  varredura();
  regra();
  salvas();
  novas();
  printf("%s: %d checks, %d failed\n", falhas ? "FAIL" : "PASS", provas, falhas);
  return falhas != 0;
}
