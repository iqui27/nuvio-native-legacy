// See simklnova.h for the rule. WHEN a show is looked up:
//   - at once: never looked up, something watched since, or other add-ons;
//   - every day: its links, one small page. The linked seasons and the list are
//     asked for again only when the links changed, a season is about to start or
//     out but not on the list, and once a week;
//   - after an hour: something did not answer.
#include "simklnova.h"
#include "artereserva.h"
#include "dados.h"
#include "js.h"

#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define CAB "nuvio-simkl-temporadas 2\n"
#define HORA 3600LL
#define DIA 86400LL
#define SEMANA (7 * DIA)
#define RECENTE (60 * DIA)   // out for less than this: the list may still get it
#define ADIANTE 7            // days before the premiere the card comes in, as cwo_virada_aceita
#define LIGADAS_MAX 48       // linked entries read from one page
#define SALVAS_MAX 2000      // ~100 bytes each, ~400 with a season
#define PRIMEIRAS 20         // shows after which the row is built, before the rest

// ---- the shows ---------------------------------------------------------------

typedef struct {
  const SimklNovaItem *primeira, *ultima;   // finished seasons: whose page opens, whose links are read
  int grupo;
  unsigned visto;
  long long vistoMs;
} Serie;

static int doGrupo(const int *g, int i) { while (g[i] != i) i = g[i]; return i; }

static long long numImdb(const char *s) { return !strncmp(s, "tt", 2) ? atoll(s + 2) : 0; }

// `g[i]`: the show of itens[i]. Seasons of one show share the IMDb id or, when
// that was split (Demon Slayer, Sword Art Online), TMDB's. A film is no season.
// Returns the shows with every season finished or only planned, or NULL: a bonus
// episode left on hold or dropped is not one.
static Serie *seriesLer(const SimklNovaItem *it, int n, int *g, int *quantas) {
  Serie *s = calloc((size_t)n + 1, sizeof *s);
  long long *im = malloc(((size_t)n + 1) * sizeof *im);
  int w = 0;
  *quantas = 0;
  if (!s || !im) { free(s); free(im); return NULL; }
  for (int i = 0; i < n; i++) {
    g[i] = i;
    im[i] = numImdb(it[i].imdb);
    for (int j = 0; j < i && !it[i].filme; j++)
      if (!it[j].filme && ((im[i] && im[i] == im[j]) || (it[i].tmdb > 0 && it[i].tmdb == it[j].tmdb)))
        g[doGrupo(g, j)] = doGrupo(g, i);
  }
  for (int i = 0; i < n; i++) {
    int k = g[i] = doGrupo(g, i);
    const SimklNovaItem *x = &it[i];
    Serie *a = &s[k];
    if (x->filme || x->estado == SIMKLNOVA_QUER || (x->extra && x->estado != SIMKLNOVA_VISTA)) continue;
    if (x->estado != SIMKLNOVA_VISTA) a->grupo = -1;
    a->visto += x->visto;   // a sum: in any order
    if (x->vistoMs > a->vistoMs) a->vistoMs = x->vistoMs;
    if (im[i] && (!a->primeira || x->principal > a->primeira->principal ||
                  (x->principal == a->primeira->principal && (x->ano ? x->ano : 9999) < (a->primeira->ano ? a->primeira->ano : 9999))))
      a->primeira = x;
    if (!a->ultima || x->principal > a->ultima->principal ||
        (x->principal == a->ultima->principal && (x->ano > a->ultima->ano || (x->ano == a->ultima->ano && x->vistoMs > a->ultima->vistoMs))))
      a->ultima = x;
  }
  for (int i = 0; i < n; i++)
    if (s[i].ultima && s[i].primeira && s[i].grupo != -1) { s[w] = s[i]; s[w++].grupo = i; }
  free(im);
  *quantas = w;
  return s;
}

// Watched, being watched, on hold or dropped: not a season to offer.
static int estaFora(const SimklNovaItem *it, int n, long long simkl) {
  // Plan to Watch with history already has its own next-up entry, even
  // when this season has a different IMDb id from the finished one.
  for (int i = 0; i < n; i++)
    if (it[i].simkl == simkl) return it[i].estado != SIMKLNOVA_QUER || it[i].vistoMs > 0;
  return 0;
}

// ---- the saved answers -------------------------------------------------------

// One line each: IMDb id, what was watched, signature, links, when to look
// again, when to look at more than the links, the next season's entry (0 =
// none), its number and what else the card needs from the list, Simkl's date, the
// list's date and picture; then Simkl's title, a tab, and the list's.
typedef struct {
  char imdb[24];
  unsigned visto, assinatura, ligadas;
  long long confere, inteira;
  long long simkl;
  char data[40], titulo[122];
  SimklProx r;
} Salva;

static pthread_mutex_t trava = PTHREAD_MUTEX_INITIALIZER;
static Salva *salvas;
static int nSalvas, cabem, lidas;
static unsigned minhaEpoca;

static Salva *lugar(void) {
  if (nSalvas == SALVAS_MAX) {
    Salva *s = salvas;
    for (int i = 1; i < nSalvas; i++) if (salvas[i].confere < s->confere) s = &salvas[i];
    return s;
  }
  if (nSalvas == cabem) {
    int novo = cabem ? cabem * 2 : 64;
    Salva *v = realloc(salvas, (size_t)novo * sizeof *v);
    if (!v) return NULL;
    salvas = v; cabem = novo;
  }
  return &salvas[nSalvas++];
}

// Lock held, here and below.
static void carregar(void) {
  unsigned e = simklprox_epoca();
  char *buf, *p, *fim;
  if (e != minhaEpoca) { nSalvas = 0; lidas = 1; minhaEpoca = e; }   // forgotten, the file too
  if (lidas) return;
  lidas = 1;
  if (!(buf = dados_ler(SIMKLNOVA_ARQ))) return;
  if (!strncmp(buf, CAB, sizeof CAB - 1))
    for (p = buf + sizeof CAB - 1; (fim = strchr(p, '\n')); p = fim + 1) {
      Salva s = {0}, *l;
      int k = 0;
      *fim = 0;
      char *meio;
      if (sscanf(p, "%23s %x %x %x %lld %lld %lld %d %d %d %d %39s %25s %299s%n", s.imdb, &s.visto, &s.assinatura, &s.ligadas, &s.confere,
                 &s.inteira, &s.simkl, &s.r.t, &s.r.e, &s.r.absoluto, &s.r.mesma, s.data, s.r.data, s.r.foto, &k) != 14 ||
          p[k] != ' ' || !(meio = strchr(p + k, '\t'))) continue;
      *meio = 0;
      if (!strcmp(s.data, "-")) s.data[0] = 0;
      if (!strcmp(s.r.data, "-")) s.r.data[0] = 0;
      if (!strcmp(s.r.foto, "-")) s.r.foto[0] = 0;
      snprintf(s.titulo, sizeof s.titulo, "%s", p + k + 1);
      snprintf(s.r.titulo, sizeof s.r.titulo, "%s", meio + 1);
      if (nSalvas == SALVAS_MAX || !(l = lugar())) break;
      *l = s;
    }
  free(buf);
}

static void escrever(void) {
  long long agora = (long long)time(NULL);
  size_t cap, k = sizeof CAB - 1;
  char *buf;
  int w = 0;
  // What nobody asked for in two months: another list of episodes watched, or of
  // add-ons, has its own line by now.
  for (int i = 0; i < nSalvas; i++) if (salvas[i].confere > agora - RECENTE) salvas[w++] = salvas[i];
  nSalvas = w;
  cap = k + 1 + (size_t)nSalvas * (sizeof(Salva) + 160);
  if (!(buf = malloc(cap))) return;
  memcpy(buf, CAB, k + 1);
  for (int i = 0; i < nSalvas; i++) {
    const Salva *s = &salvas[i];
    k += (size_t)snprintf(buf + k, cap - k, "%s %x %x %x %lld %lld %lld %d %d %d %d %s %s %s %s\t%s\n", s->imdb, s->visto, s->assinatura,
                          s->ligadas, s->confere, s->inteira, s->simkl, s->r.t, s->r.e, s->r.absoluto, s->r.mesma, s->data[0] ? s->data : "-",
                          s->r.data[0] ? s->r.data : "-", s->r.foto[0] ? s->r.foto : "-", s->titulo, s->r.titulo);
  }
  dados_gravar_leve(SIMKLNOVA_ARQ, buf);
  free(buf);
  // Signed out meanwhile: simklprox_esquecer goes up first and deletes after, so
  // either it deletes this file, or it is seen here.
  if (simklprox_epoca() != minhaEpoca) dados_apagar(SIMKLNOVA_ARQ);
}

static Salva *achar(const char *imdb, unsigned visto, unsigned assinatura) {
  for (int i = 0; i < nSalvas; i++)
    if (salvas[i].visto == visto && salvas[i].assinatura == assinatura && !strcmp(salvas[i].imdb, imdb)) return &salvas[i];
  return NULL;
}

// What the row shows until this show is looked up under the add-ons of now: the
// answer for those in use, else the last one. At launch, and after a change.
static Salva *acharOuAntes(const char *imdb, unsigned visto, unsigned assinatura, unsigned emUso) {
  Salva *s = achar(imdb, visto, assinatura);
  if (!s) s = achar(imdb, visto, emUso);
  for (int i = 0, tem = s != NULL; i < nSalvas && !tem; i++)
    if (salvas[i].visto == visto && !strcmp(salvas[i].imdb, imdb) && (!s || salvas[i].confere > s->confere)) s = &salvas[i];
  return s;
}

// ---- the cards ---------------------------------------------------------------

// The season of `a`, with its number, in `v`. 0 = none to show now.
static int cartao(const Serie *s, const Salva *a, SimklNova *v) {
  long long agora = (long long)time(NULL);
  memset(v, 0, sizeof *v);
  if (!a->simkl || a->r.e <= 0) return 0;
  v->r = a->r;
  v->estreiaMs = simklprox_estreia(v->r.data, a->data);
  // The rule of cwo_virada_aceita, for a new season on the page's list. The rest
  // of the season watched last (One-Punch Man S3E13) shows at any distance, as
  // the next episode of any show.
  if (v->estreiaMs <= 0 || (!v->r.mesma && v->estreiaMs / 1000 / DIA - agora / DIA > ADIANTE)) return 0;
  snprintf(v->imdb, sizeof v->imdb, "%s", s->primeira->imdb);
  snprintf(v->titulo, sizeof v->titulo, "%s", s->primeira->titulo);
  v->ano = s->primeira->ano;
  v->tmdb = s->primeira->tmdb;
  v->vistoMs = s->vistoMs;
  v->quandoMs = v->estreiaMs > s->vistoMs && v->estreiaMs / 1000 <= agora ? v->estreiaMs : s->vistoMs;
  snprintf(v->tituloEp, sizeof v->tituloEp, "%s", a->titulo);
  snprintf(v->data, sizeof v->data, "%s", a->data);
  return 1;
}

static int porVisto(const void *a, const void *b) {
  const Serie *x = a, *y = b;
  return x->vistoMs != y->vistoMs ? (x->vistoMs < y->vistoMs ? 1 : -1) : strcmp(x->primeira->imdb, y->primeira->imdb);
}

static int porQuando(const void *a, const void *b) {
  const SimklNova *x = a, *y = b;
  return x->quandoMs != y->quandoMs ? (x->quandoMs < y->quandoMs ? 1 : -1) : strcmp(x->imdb, y->imdb);
}

int simklnova_cartoes(const SimklNovaItem *it, int n, SimklNova *v, int max) {
  int *g = n > 0 ? malloc((size_t)n * sizeof *g) : NULL, nS = 0, w = 0;
  Serie *s = g ? seriesLer(it, n, g, &nS) : NULL;
  long long *postas = nS ? malloc((size_t)nS * sizeof *postas) : NULL;
  SimklNova *todas = nS ? malloc((size_t)nS * sizeof *todas) : NULL;
  unsigned emUso, assinatura = simklprox_assinatura(&emUso);
  if (s) qsort(s, (size_t)nS, sizeof *s, porVisto);
  for (int i = 0; postas && todas && i < nS; i++) {
    Salva a, *l;
    int ha = 0;
    pthread_mutex_lock(&trava);
    carregar();
    if ((l = acharOuAntes(s[i].primeira->imdb, s[i].visto, assinatura, emUso))) { a = *l; ha = 1; }
    pthread_mutex_unlock(&trava);
    if (!ha || !a.simkl || estaFora(it, n, a.simkl)) continue;
    // Two shows of the account can lead to one season: the one watched last.
    for (int k = 0; k < w; k++) if (postas[k] == a.simkl) ha = 0;
    if (ha && cartao(&s[i], &a, &todas[w])) postas[w++] = a.simkl;
  }
  if (w) qsort(todas, (size_t)w, sizeof *todas, porQuando);
  if (w > max) w = max > 0 ? max : 0;
  if (w) memcpy(v, todas, (size_t)w * sizeof *v);
  free(s); free(g); free(postas); free(todas);
  return w;
}

void simklnova_fotos(void) {
  unsigned emUso;
  simklprox_assinatura(&emUso);
  pthread_mutex_lock(&trava);
  carregar();
  for (int i = 0; i < nSalvas; i++) {
    const Salva *a = &salvas[i];
    if (a->simkl && a->r.e > 0 && a->assinatura == emUso) arte_reserva_still(a->imdb, a->r.t, a->r.e, a->r.foto, a->r.absoluto, a->r.data);
  }
  pthread_mutex_unlock(&trava);
}

// ---- the look ----------------------------------------------------------------

typedef struct {
  long long simkl;
  int comum, ids;              // an id in common with the season watched last; has any
  SimklepsPar tmdb, tvdb;      // of its first episode
  char titulo[122], data[40];
  long long seg;               // 0 = no date
  int ano;                     // 0 = Simkl does not know yet
} Ligada;

static const char *objeto(const char *p, const char *f, const char *chave, const char **fim) {
  const char *v = js_valor_raiz_em(p, f, chave);
  if (!v || *v != '{') return NULL;
  *fim = js_fim(v);
  return v;
}
static long long numero(const char *p, const char *f, const char *chave) {
  const char *v = p ? js_valor_raiz_em(p, f, chave) : NULL;
  if (v && *v == '"') v++;   // some ids come as text
  return v && *v >= '0' && *v <= '9' ? atoll(v) : -1;
}
static SimklepsPar par(const char *p, const char *f, const char *chave) {
  const char *of, *o = objeto(p, f, chave, &of);
  return o ? (SimklepsPar){ (int)numero(o, of, "season"), (int)numero(o, of, "episode") } : (SimklepsPar){ -1, -1 };
}

// The entries linked to the season `s->ultima` that could come after it.
static int ligadasLer(const char *corpo, const Serie *s, const SimklNovaItem *it, int nIt, Ligada *v, unsigned *soma) {
  const char *fim = corpo + strlen(corpo), *mf = NULL, *meus = objeto(corpo, fim, "ids", &mf);
  char imdb[24] = "", tipo[16];
  int n = 0;
  long long tmdb = numero(meus, mf, "tmdb"), tvdb = numero(meus, mf, "tvdb");
  if (meus) js_texto_raiz_em(meus, mf, "imdb", imdb, sizeof imdb);
  *soma = 0;
  for (const char *p = js_array(corpo, NULL, "relations"); p && *p == '{' && n < LIGADAS_MAX; p = js_prox(js_fim(p))) {
    const char *f = js_fim(p), *idf, *ids = objeto(p, f, "ids", &idf);
    long long id = numero(ids, idf, "simkl"), ano = numero(p, f, "year"), tm = numero(ids, idf, "tmdb"), tv = numero(ids, idf, "tvdb");
    char im[24] = "";
    int ja = 0;
    tipo[0] = 0;
    js_texto_raiz_em(p, f, "anime_type", tipo, sizeof tipo);
    // An older one is no next season: a remake has its titles (JoJo's first OVAs).
    if (id <= 0 || (ano > 0 && ano < s->ultima->ano) || !strcmp(tipo, "movie") || !strcmp(tipo, "music video") || estaFora(it, nIt, id)) continue;
    for (int i = 0; i < n && !ja; i++) ja = v[i].simkl == id;
    if (ja) continue;
    js_texto_raiz_em(ids, idf, "imdb", im, sizeof im);
    memset(&v[n], 0, sizeof v[n]);
    v[n].simkl = id;
    v[n].ano = ano > 0 ? (int)ano : 0;
    v[n].ids = im[0] || tm > 0 || tv > 0;
    v[n].comum = (im[0] && (!strcmp(im, imdb) || !strcmp(im, s->primeira->imdb))) || (tm > 0 && tm == tmdb) || (tv > 0 && tv == tvdb);
    // The year too: Simkl gives it once it knows when an announced season starts.
    *soma += (unsigned)(((unsigned long long)id * 4096 + (unsigned)v[n].ano) * 11400714819323198485ULL >> 32);   // a sum: in any order
    n++;
  }
  return n;
}

// Nothing that would break the file's lines: in a date (`por` = 'T') no space either.
static void limpar(char *c, char por) {
  for (; *c; c++) if ((unsigned char)*c < ' ' || (por != ' ' && *c == ' ')) *c = por;
}

// The whole of a JSON object or array, and not half of it or some other page (a
// network's login, an error): those say nothing about the show.
static int inteiro(const char *c, char raiz) {
  const char *espacos = " \n\r\t";
  char fecha[64];
  size_t n = 0;
  c += strspn(c, espacos);
  if (raiz == '[' && !strncmp(c, "null", 4)) {
    c += 4;
    return c[strspn(c, espacos)] == 0;
  }
  if (*c != raiz) return 0;
  // A closing brace may belong to a nested object in a truncated response.
  for (; *c; c++) {
    if (*c == '"') {
      for (c++; *c && *c != '"'; c++) if (*c == '\\' && c[1]) c++;
      if (!*c) return 0;
    } else if (*c == '{' || *c == '[') {
      if (n == sizeof fecha) return 0;
      fecha[n++] = *c == '{' ? '}' : ']';
    } else if (*c == '}' || *c == ']') {
      if (!n || *c != fecha[n - 1]) return 0;
      if (--n == 0) {
        c++;
        return c[strspn(c, espacos)] == 0;
      }
    }
  }
  return 0;
}

static int temId(const char *corpo) {   // the show's page always has its own id
  const char *f, *ids = objeto(corpo, corpo + strlen(corpo), "ids", &f);
  return ids && numero(ids, f, "simkl") > 0;
}

// Its first regular episode. 0 = no answer.
static int primeiroLer(const SimklNovaFontes *f, Ligada *l) {
  char caminho[64], tipo[16], *corpo;
  int st = 0;
  snprintf(caminho, sizeof caminho, "/anime/episodes/%lld", l->simkl);
  corpo = f->pedir(f->ctx, caminho, &st);
  if (corpo ? !inteiro(corpo, '[') : st != 404) { free(corpo); return 0; }
  l->tmdb = l->tvdb = (SimklepsPar){ -1, -1 };
  for (const char *p = corpo ? js_raiz_array(corpo) : NULL; p && *p == '{'; p = js_prox(js_fim(p))) {
    const char *pf = js_fim(p);
    tipo[0] = 0;
    js_texto_raiz_em(p, pf, "type", tipo, sizeof tipo);
    if (strcmp(tipo, "episode") || numero(p, pf, "episode") != 1) continue;
    js_texto_raiz_em(p, pf, "title", l->titulo, sizeof l->titulo);
    js_texto_raiz_em(p, pf, "date", l->data, sizeof l->data);
    l->tmdb = par(p, pf, "tmdb");
    l->tvdb = par(p, pf, "tvdb");
    l->seg = simklprox_ms(l->data) / 1000;
    break;
  }
  free(corpo);
  limpar(l->titulo, ' ');
  limpar(l->data, 'T');
  return 1;
}

// Can it be a later season of this show? Its row is compared by title and date
// only, and another show's, or an extra's, can fit by chance.
static int serve(const Ligada *l, long long agora) {
  int tm = l->tmdb.t, tv = l->tvdb.t;
  if (!l->data[0] && !l->titulo[0]) return 0;
  if ((tm == 0 && tv <= 0) || (tv == 0 && tm < 0)) return 0;   // a special on both, or on the only one that has it
  if (l->comum || tm > 1 || tv > 1 || (tm == 1 && l->tmdb.e > 1) || (tv == 1 && l->tvdb.e > 1)) return 1;
  // Just added to Simkl, with no ids yet.
  return !l->ids && l->seg > agora - RECENTE;
}

static int anoDe(long long seg) {
  time_t t = (time_t)seg;
  struct tm g;
  return gmtime_r(&t, &g) ? g.tm_year + 1900 : 0;
}

static int porData(const void *a, const void *b) {
  const Ligada *x = a, *y = b;
  long long p = x->seg ? x->seg : 1LL << 60, q = y->seg ? y->seg : 1LL << 60;
  return p < q ? -1 : p > q;
}

typedef struct {
  const SimklNovaItem *it; int n;
  const int *g;
  const Serie *s;
  const SimklNovaFontes *f;
  unsigned assinatura, epoca;
  int *fila, nFila, prox, prontos;
  int mudou, porGravar, falhas, parou;
} Passe;

// Fills `a` with the new answer. 0 = something did not answer: `a` is as it was.
static int olhar(const Passe *p, const Serie *s, Salva *a) {
  const SimklNovaFontes *f = p->f;
  Ligada lig[LIGADAS_MAX];
  Salva nova = *a;
  char caminho[64], *corpo;
  long long agora = (long long)time(NULL), espera = SEMANA;
  int st = 0, n, nEps = 0, duvida = 0, tentadas = 0;
  SimklepsEp *eps = NULL;
  SimklProx r = {0};
  snprintf(caminho, sizeof caminho, "/anime/%lld", s->ultima->simkl);
  if (!f->vivo(f->ctx)) return 0;
  corpo = f->pedir(f->ctx, caminho, &st);
  if (corpo ? !inteiro(corpo, '{') || !temId(corpo) : st != 404) { free(corpo); return 0; }
  n = corpo ? ligadasLer(corpo, s, p->it, p->n, lig, &nova.ligadas) : 0;
  free(corpo);
  nova.confere = agora + DIA;
  if (nova.ligadas == a->ligadas && agora < a->inteira) {
    if (nova.confere > a->inteira) nova.confere = a->inteira;
    *a = nova;
    return 1;
  }
  nova.simkl = 0;
  nova.titulo[0] = nova.data[0] = 0;
  nova.r = r;
  for (int i = 0; i < n; i++) if (!f->vivo(f->ctx) || !primeiroLer(f, &lig[i])) return 0;
  qsort(lig, (size_t)n, sizeof *lig, porData);   // two that fit the same row: the first one out
  for (int i = 0; i < n && !nova.simkl; i++) {
    long long ate = lig[i].seg - ADIANTE * DIA - agora;
    int d = 0;
    if (!lig[i].seg && lig[i].ano >= anoDe(agora)) espera = DIA;   // its date may come any day; without a year, the links tell
    if (!serve(&lig[i], agora)) continue;
    if (!f->vivo(f->ctx)) { free(eps); return 0; }
    if (!eps) {
      long long *ids = malloc((size_t)p->n * sizeof *ids);
      int k = 0;
      for (int j = 0; ids && j < p->n; j++) if (p->g[j] == s->grupo && !p->it[j].filme && p->it[j].estado == SIMKLNOVA_VISTA) ids[k++] = p->it[j].simkl;
      nEps = k ? f->vistos(f->ctx, ids, k, &eps) : 0;
      free(ids);
      if (nEps < 0) return 0;
      if (!nEps) break;   // finished, but no episode is marked: nothing to go by
    }
    tentadas++;
    SimklProxPedido q = { s->primeira->imdb, lig[i].simkl, 1, s->visto, eps, nEps, -1, lig[i].titulo, lig[i].data, &d };
    if (simklprox_resolver_se(&q, &r, f->vivo, f->ctx) && r.e > 0) {
      nova.simkl = lig[i].simkl;
      snprintf(nova.titulo, sizeof nova.titulo, "%s", lig[i].titulo);
      snprintf(nova.data, sizeof nova.data, "%s", lig[i].data);
      nova.r = r;
      limpar(nova.r.titulo, ' ');
      limpar(nova.r.data, 'T');
      // A space would break the line, and is not valid in an address.
      for (char *c = nova.r.foto; *c; c++) if ((unsigned char)*c <= ' ') { nova.r.foto[0] = 0; break; }
    } else if (d && a->simkl == lig[i].simkl) {   // the list did not come: what it said last
      nova.simkl = a->simkl;
      memcpy(nova.titulo, a->titulo, sizeof nova.titulo);
      memcpy(nova.data, a->data, sizeof nova.data);
      nova.r = a->r;
    }
    duvida |= d;
    // Still to come, or out but not on the list: that can change any day. Far
    // ahead, a week before it starts is soon enough.
    if (lig[i].seg > agora - RECENTE && !(nova.simkl && lig[i].seg <= agora)) {
      if (ate < DIA) ate = DIA;
      if (ate < espera) espera = ate;
    }
  }
  free(eps);
  if (duvida) espera = HORA;
  nova.inteira = agora + espera;
  if (nova.confere > nova.inteira) nova.confere = nova.inteira;
  *a = nova;
  if (nova.simkl) printf("[simkl] new season of %s: S%dE%d", nova.imdb, nova.r.t, nova.r.e);
  else printf("[simkl] new season of %s: none", nova.imdb);
  printf(", %d linked, %d compared with the list, full check in %lld h%s\n", n, tentadas, espera / HORA, duvida ? ", a source did not answer" : "");
  fflush(stdout);
  return 1;
}

static int vale(const Passe *p) {
  return p->f->vivo(p->f->ctx) && simklprox_epoca() == p->epoca && simklprox_assinatura(NULL) == p->assinatura;
}

static int diferente(int haA, const SimklNova *a, int haB, const SimklNova *b) {
  if (haA != haB) return 1;
  return haA && (a->r.t != b->r.t || a->r.e != b->r.e || a->estreiaMs != b->estreiaMs || strcmp(a->r.titulo, b->r.titulo) || strcmp(a->r.foto, b->r.foto));
}

static void *passeFio(void *arg) {
  Passe *p = arg;
  for (;;) {
    const Serie *s = NULL;
    Salva a = {0}, *l;
    SimklNova antes, depois;
    int ha = 0, ok, avisar = 0;
    unsigned emUso;
    if (!vale(p)) break;
    simklprox_assinatura(&emUso);
    pthread_mutex_lock(&trava);
    carregar();
    if (!p->parou && p->prox < p->nFila) {
      s = &p->s[p->fila[p->prox++]];
      if ((l = acharOuAntes(s->primeira->imdb, s->visto, p->assinatura, emUso))) { a = *l; ha = 1; }
    }
    pthread_mutex_unlock(&trava);
    if (!s) break;
    ha = ha && cartao(s, &a, &antes);
    if (a.assinatura != p->assinatura || !a.imdb[0]) {
      // The season of the other add-ons stays only while something does not answer.
      snprintf(a.imdb, sizeof a.imdb, "%s", s->primeira->imdb);
      a.visto = s->visto;
      a.assinatura = p->assinatura;
      a.inteira = 0;
    }
    ok = olhar(p, s, &a);
    if (!vale(p)) break;   // the next build starts again
    if (!ok) a.confere = (long long)time(NULL) + HORA;
    int tem = cartao(s, &a, &depois);
    pthread_mutex_lock(&trava);
    carregar();
    if (minhaEpoca == p->epoca && ((l = achar(a.imdb, a.visto, a.assinatura)) || (l = lugar()))) { *l = a; p->porGravar++; }
    if (ok && diferente(ha, &antes, tem, &depois)) p->mudou = 1;
    p->falhas = ok ? 0 : p->falhas + 1;
    if (p->falhas >= 3) p->parou = 1;   // no network
    if (++p->prontos == PRIMEIRAS && p->mudou && p->prontos < p->nFila) { avisar = 1; p->mudou = 0; }
    if (p->porGravar >= PRIMEIRAS) { escrever(); p->porGravar = 0; }
    pthread_mutex_unlock(&trava);
    if (avisar) p->f->avisar(p->f->ctx);
  }
  return NULL;
}

#define FIOS_MAX 4

void simklnova_passar(const SimklNovaItem *it, int n, const SimklNovaFontes *f) {
  long long agora = (long long)time(NULL);
  int *g = n > 0 ? malloc((size_t)n * sizeof *g) : NULL, nS = 0, criados = 0;
  Serie *s = g ? seriesLer(it, n, g, &nS) : NULL;
  Passe p = { .it = it, .n = n, .g = g, .s = s, .f = f, .epoca = simklprox_epoca() };
  pthread_t fios[FIOS_MAX];
  if (nS && f->vivo(f->ctx) && (p.fila = malloc((size_t)nS * sizeof *p.fila)) && simklprox_pronto() && f->vivo(f->ctx)) {
    p.assinatura = simklprox_assinatura(NULL);
    qsort(s, (size_t)nS, sizeof *s, porVisto);
    pthread_mutex_lock(&trava);
    carregar();
    for (int i = 0; i < nS; i++) {
      const Salva *a = achar(s[i].primeira->imdb, s[i].visto, p.assinatura);
      // More than a day: the clock went back.
      if (!a || a->confere <= agora || a->confere > agora + DIA + HORA) p.fila[p.nFila++] = i;
    }
    pthread_mutex_unlock(&trava);
  }
  if (p.nFila) {
    unsigned antes, depois;
    simklprox_assinatura(&antes);
    printf("[simkl] new seasons: checking %d of %d finished shows\n", p.nFila, nS);
    fflush(stdout);
    // This thread is one of them.
    while (criados < FIOS_MAX && criados + 1 < f->fios && criados + 1 < p.nFila && !pthread_create(&fios[criados], NULL, passeFio, &p)) criados++;
    passeFio(&p);
    for (int i = 0; i < criados; i++) pthread_join(fios[i], NULL);
    pthread_mutex_lock(&trava);
    carregar();
    if (p.porGravar && minhaEpoca == p.epoca) escrever();
    pthread_mutex_unlock(&trava);
    printf("[simkl] new seasons: %d of %d checked in %lld s%s\n", p.prontos, p.nFila, (long long)time(NULL) - agora, p.parou ? ", stopped: no answer" : "");
    fflush(stdout);
    // Other add-ons: the pictures were forgotten, and the row may stay as it is.
    simklprox_assinatura(&depois);
    if (antes != depois) { simklprox_fotos(); simklnova_fotos(); }
    if (p.mudou && f->vivo(f->ctx)) f->avisar(f->ctx);
  }
  free(p.fila); free(s); free(g);
}
