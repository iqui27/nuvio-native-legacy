// Simkl episode -> row of the page's list (simkleps.c).
//
// The shows come from a text file, one record per line, fields split by tabs:
//   S  id  title
//   E  tvdb  tmdb  date  title     a Simkl episode, in story order ("-" = none)
//   L  source                      n Nuvio, c Cinemeta, x and a = add-ons
//   R  season:episode  date  title a row of that list
//   M  source  row row ...         expected row of each E, "-" = unmarked
#include "../src/simkleps.c"

#include <stdio.h>
#include <stdlib.h>
#include <time.h>

static int falhas, provas;
#define OK(c, ...) do { provas++; if (!(c)) { falhas++; printf("FAIL %s:%d ", __FILE__, __LINE__); printf(__VA_ARGS__); puts(""); } } while (0)

#define MAXE 2048
#define FONTES "ncxa"
typedef struct { SimklepsEp ep; const char *data, *nome; } Ep;
static char titulo[200], serie[32];
static Ep eps[MAXE]; static int nEps;
static SimklepsLinha linhas[4][MAXE]; static int nLinhas[4];
static SimklepsPar espera[4][MAXE]; static int nEspera[4];
static double msTotal, msPior;
static int nAddon, nPedeNuvio, nPedeCine;
static int nSemRef[4], nSeries, nMarcas, nErradas, nParadas;

static SimklepsPar par(const char *s) {
  SimklepsPar p = {0, 0};
  if (sscanf(s, "%d:%d", &p.t, &p.e) != 2) p.t = p.e = 0;
  return p;
}
static SimklepsLista lista(int f) { SimklepsLista l = { linhas[f], nLinhas[f] }; return l; }
static SimklepsFonte fonte(int f) { return f == 0 ? SIMKLEPS_NUVIO : f == 1 ? SIMKLEPS_CINEMETA : SIMKLEPS_ADDON; }

// The caller's steps: the page's list, then Nuvio's, then Cinemeta's, each only
// when asked for. Returns how many lists it took.
static int passos(const SimklepsEp *e, int n, int f, const SimklepsLista *l, const SimklepsLista *ref, int *linha, SimklepsResumo *r) {
  simkleps_casar(e, n, fonte(f), l, NULL, NULL, linha, r);
  if (!(r->falta & SIMKLEPS_FALTA_NUVIO)) return 0;
  simkleps_casar(e, n, fonte(f), l, &ref[0], NULL, linha, r);
  if (!(r->falta & SIMKLEPS_FALTA_CINEMETA)) return 1;
  simkleps_casar(e, n, fonte(f), l, &ref[0], &ref[1], linha, r);
  return 2;
}

static void conferirSerie(int paradas) {
  static SimklepsEp e[MAXE]; static int linha[MAXE];
  SimklepsLista ref[2] = { lista(0), lista(1) };
  if (!nEps) return;
  nSeries++;
  for (int i = 0; i < nEps; i++) e[i] = eps[i].ep;
  for (int f = 0; f < 4; f++) {
    if (!nLinhas[f]) continue;
    SimklepsLista l = lista(f);
    SimklepsResumo r;
    struct timespec a, b;
    clock_gettime(CLOCK_MONOTONIC, &a);
    int m = simkleps_casar(e, nEps, fonte(f), &l, &ref[0], &ref[1], linha, &r);
    clock_gettime(CLOCK_MONOTONIC, &b);
    double ms = (b.tv_sec - a.tv_sec) * 1e3 + (b.tv_nsec - a.tv_nsec) / 1e6;
    msTotal += ms; if (ms > msPior) msPior = ms;
    nMarcas += m;
    OK(m == r.marcados, "%s: count", titulo);
    OK(nEspera[f] == nEps, "%s/%c: %d expected rows for %d episodes", titulo, FONTES[f], nEspera[f], nEps);
    int dif = 0, prim = -1;
    for (int i = 0; i < nEps && i < nEspera[f]; i++) {
      SimklepsPar p = {0, 0};
      if (linha[i] >= 0) p = (SimklepsPar){ l.l[linha[i]].t, l.l[linha[i]].e };
      if (!igual(p, espera[f][i])) { dif++; if (prim < 0) prim = i; }
    }
    if (dif) {
      SimklepsPar p = {0, 0};
      if (linha[prim] >= 0) p = (SimklepsPar){ l.l[linha[prim]].t, l.l[linha[prim]].e };
      OK(0, "%s/%c: %d of %d differ, first #%d got %d:%d want %d:%d (numbering %d checked %d missing %u)", titulo, FONTES[f],
         dif, nEps, prim, p.t, p.e, espera[f][prim].t, espera[f][prim].e, r.numeracao, r.conferido, r.falta);
    } else provas++;
    // Without one or both reference lists an add-on may lose marks, never move them.
    for (int q = 1; q < 4 && f > 1; q++) {
      static int menos[MAXE];
      SimklepsResumo s;
      int movidas = 0, contra = 0;
      simkleps_casar(e, nEps, fonte(f), &l, q & 1 ? NULL : &ref[0], q & 2 ? NULL : &ref[1], menos, &s);
      for (int i = 0; i < nEps; i++) {
        movidas += menos[i] >= 0 && linha[i] >= 0 && menos[i] != linha[i];
        contra += menos[i] >= 0 && linha[i] < 0;
      }
      nSemRef[q] += s.marcados;
      OK(!movidas, "%s/%c without %d: %d marks moved (numbering %d, was %d)", titulo, FONTES[f], q, movidas, s.numeracao, r.numeracao);
      if (contra) printf("extra marks without %d: %s/%c %d (was %d)\n", q, titulo, FONTES[f], contra, m);
    }
    if (f > 1) nSemRef[0] += m;
    { static int aos[MAXE];
      SimklepsResumo s;
      int k = passos(e, nEps, f, &l, ref, aos, &s);
      if (f > 1) { nAddon++; nPedeNuvio += k > 0; nPedeCine += k > 1; }
      OK(!memcmp(aos, linha, sizeof *aos * (size_t)nEps), "%s/%c: step by step differs from both lists at once", titulo, FONTES[f]); }
    // Someone who stopped after any episode: no mark may contradict Simkl's own
    // date and title for that episode.
    int pior = 0, onde = 0;
    for (int k = 1; paradas && k <= nEps; k++) {
      int erradas = 0;
      nParadas++;
      SimklepsResumo s;
      passos(e, k, f, &l, ref, linha, &s);
      for (int i = 0; i < k; i++)
        if (linha[i] >= 0 && simkleps_mesmo(eps[i].data, eps[i].nome, l.l[linha[i]].data, l.l[linha[i]].nome) < 0) erradas++;
      if (erradas > pior) { pior = erradas; onde = k; }
    }
    // Someone who saw only one episode: few numbers, so little to judge the
    // list by.
    for (int i = 0; paradas && i < nEps; i++) {
      SimklepsResumo s;
      passos(&e[i], 1, f, &l, ref, linha, &s);
      OK(linha[0] < 0 || simkleps_mesmo(eps[i].data, eps[i].nome, l.l[linha[0]].data, l.l[linha[0]].nome) >= 0,
         "%s/%c: only S%dE%d seen, S%dE%d marked", titulo, FONTES[f], eps[i].ep.tvdb.t, eps[i].ep.tvdb.e,
         l.l[linha[0]].t, l.l[linha[0]].e);
    }
    if (pior) { nErradas += pior; printf("contradicts Simkl: %s/%c %d marks (stop %d of %d)\n", titulo, FONTES[f], pior, onde, nEps); }
  }
}

static char *campo(char **p) {
  char *s = *p, *t = s ? strchr(s, '\t') : NULL;
  if (t) { *t = 0; *p = t + 1; } else *p = NULL;
  return s ? s : (char *)"";
}

static void lerCasos(const char *arq, int paradas) {
  FILE *f = fopen(arq, "rb");
  OK(f != NULL, "cannot open %s", arq);
  if (!f) return;
  fseek(f, 0, SEEK_END); long tam = ftell(f); rewind(f);
  char *tudo = malloc((size_t)tam + 1);
  if (!tudo || fread(tudo, 1, (size_t)tam, f) != (size_t)tam) { OK(0, "cannot read %s", arq); fclose(f); free(tudo); return; }
  fclose(f); tudo[tam] = 0;
  int atual = -1;
  for (char *l = tudo, *prox; l && *l; l = prox) {
    prox = strchr(l, '\n'); if (prox) *prox++ = 0;
    char *c = l, *tipo = campo(&c);
    if (*tipo == 'S') {
      conferirSerie(paradas);
      nEps = 0; memset(nLinhas, 0, sizeof nLinhas); memset(nEspera, 0, sizeof nEspera);
      snprintf(serie, sizeof serie, "%s", campo(&c)); snprintf(titulo, sizeof titulo, "%s", campo(&c));
    } else if (*tipo == 'E' && nEps < MAXE) {
      Ep *e = &eps[nEps++];
      e->ep.tvdb = par(campo(&c)); e->ep.tmdb = par(campo(&c)); e->data = campo(&c); e->nome = campo(&c);
    } else if (*tipo == 'L' || *tipo == 'M') {
      const char *q = strchr(FONTES, *campo(&c));
      atual = q && *q ? (int)(q - FONTES) : -1;
      if (*tipo == 'M' && atual >= 0)
        for (char *t = strtok(c, " "); t && nEspera[atual] < MAXE; t = strtok(NULL, " ")) espera[atual][nEspera[atual]++] = par(t);
    } else if (*tipo == 'R' && atual >= 0 && nLinhas[atual] < MAXE) {
      SimklepsLinha *r = &linhas[atual][nLinhas[atual]++];
      SimklepsPar p = par(campo(&c));
      r->t = p.t; r->e = p.e; r->data = campo(&c); r->nome = campo(&c);
    }
  }
  conferirSerie(paradas);
  free(tudo);
}

#define N(a) ((int)(sizeof(a) / sizeof *(a)))

static void regras(void) {
  // Date and title.
  OK(simkleps_mesmo("2004-10-05T22:00:00Z", "", "2004-10-06", "") == 1, "one day apart");
  OK(simkleps_mesmo("2004-12-31", "", "2005-01-01", "") == 1, "year turn");
  OK(simkleps_mesmo("2024-02-29", "", "2024-03-01", "") == 1, "leap day");
  OK(simkleps_mesmo("2004-10-05", "Episode 5", "2004-10-08", "Episode 5") == 0, "numbered titles prove nothing");
  OK(simkleps_mesmo("2004-10-05", "Episode 5", "2004-11-05", "Episode 5") == -1, "same number, a month apart");
  OK(simkleps_mesmo("", "The Substitute", NULL, "The Substitute!") == 1, "title alone");
  OK(simkleps_mesmo("", "Asteroid Blues", "", "Honky Tonk Women") == -1, "different titles");
  OK(simkleps_mesmo("", "Real Folk Blues Part 1", "", "Real Folk Blues (1)") == 1, "two-part spelling");
  // What some lists put before a title.
  OK(simkleps_mesmo("", "The Substitute", "", "64. The Substitute") == 1, "place in the show before the title");
  OK(simkleps_mesmo("", "The Substitute", "", "[Filler] The Substitute") == 1, "filler mark before the title");
  OK(simkleps_mesmo("", "The Substitute", "", "64. Honky Tonk Women") == -1, "place before another title");
  OK(!simkleps_titulo_igual("3.5 Seconds", "5 Seconds"), "a number with a point is the title");
  OK(simkleps_mesmo(NULL, NULL, NULL, NULL) == 0, "nothing known");
  OK(simkleps_mesmo("rubbish", "x", "2004-1-5", "x") == 1, "unreadable dates are ignored");
  char longo[400]; memset(longo, 'a', sizeof longo - 1); longo[sizeof longo - 1] = 0;
  OK(simkleps_mesmo("", longo, "", longo) == 1, "very long title");

  // Two lists with the same numbers and the episodes in another order.
  SimklepsLinha tm[] = {{1,1,"2020-01-01","Alpha"},{1,2,"2020-02-01","Bravo"},{1,3,"2020-03-01","Charlie"},{1,4,"2020-04-01","Delta"}};
  SimklepsLinha tv[] = {{1,1,"2020-02-01","Bravo"},{1,2,"2020-01-01","Alpha"},{1,3,"2020-03-01","Charlie"},{1,4,"2020-04-01","Delta"}};
  SimklepsEp e[] = {{{1,2},{1,1}},{{1,1},{1,2}},{{1,3},{1,3}},{{1,4},{1,4}}};
  SimklepsLista lm = {tm, N(tm)}, lv = {tv, N(tv)}, vz = {NULL, 0};
  int o[8]; SimklepsResumo r;
  simkleps_casar(e, 4, SIMKLEPS_NUVIO, &lm, NULL, NULL, o, &r);
  OK(o[0] == 0 && o[1] == 1 && r.falta == 0, "Nuvio uses TMDB numbers");
  simkleps_casar(e, 4, SIMKLEPS_CINEMETA, &lv, NULL, NULL, o, &r);
  OK(o[0] == 1 && o[1] == 0 && r.falta == 0, "Cinemeta uses TVDB numbers");
  simkleps_casar(e, 4, SIMKLEPS_ADDON, &lm, &lm, &lv, o, &r);
  OK(o[0] == 0 && r.numeracao == SIMKLEPS_POR_TMDB, "add-on in TMDB order");
  simkleps_casar(e, 4, SIMKLEPS_ADDON, &lv, &lm, &lv, o, &r);
  OK(o[0] == 1 && r.numeracao == SIMKLEPS_POR_TVDB, "add-on in TVDB order");
  simkleps_casar(e, 4, SIMKLEPS_ADDON, &lm, NULL, &vz, o, &r);
  OK(o[0] < 0 && o[1] < 0 && o[2] == 2 && o[3] == 3, "unproven numbering marks only where both agree");
  OK(r.falta == (SIMKLEPS_FALTA_NUVIO | SIMKLEPS_FALTA_CINEMETA), "asks for both references");
  simkleps_casar(e, 4, SIMKLEPS_ADDON, &lm, NULL, &lv, o, &r);
  OK(o[0] == 0 && r.numeracao == SIMKLEPS_POR_TMDB && !r.falta, "Cinemeta alone proves TMDB order");
  simkleps_casar(e, 4, SIMKLEPS_ADDON, &lv, &lm, NULL, o, &r);
  OK(o[0] == 1 && o[1] == 0 && r.numeracao == SIMKLEPS_POR_TVDB && !r.falta, "Nuvio alone proves TVDB order");
  simkleps_casar(e, 4, SIMKLEPS_ADDON, &lv, NULL, &lv, o, &r);
  OK(o[0] == 1 && o[1] == 0 && !r.falta, "Cinemeta alone proves TVDB order");
  simkleps_casar(e, 4, SIMKLEPS_ADDON, &lm, &lm, NULL, o, &r);
  OK(o[0] == 0 && o[1] == 1 && !r.falta, "Nuvio alone proves TMDB order");
  // A whole season out in one day and no usable titles: dates prove nothing.
  SimklepsLinha dia[] = {{1,1,"2020-01-01",""},{1,2,"2020-01-01",""},{1,3,"2020-01-01",""},{1,4,"2020-01-01",""}};
  SimklepsLista ld = {dia, N(dia)};
  simkleps_casar(e, 4, SIMKLEPS_ADDON, &ld, NULL, &ld, o, &r);
  OK(o[0] < 0 && o[2] == 2, "same-day season is no proof");
  simkleps_casar(e, 4, SIMKLEPS_ADDON, &ld, &ld, &ld, o, &r);
  OK(o[0] < 0 && o[2] == 2, "a tie is no proof");

  // Regular show: the numbers agree, no reference needed.
  SimklepsEp ig[] = {{{1,1},{1,1}},{{1,2},{1,2}}};
  OK(simkleps_casar(ig, 2, SIMKLEPS_ADDON, &lm, NULL, NULL, o, &r) == 2 && !r.falta, "equal numbers need no reference");

  SimklepsEp esp[] = {{{1,1},{1,1}},{{0,2},{0,1}},{{0,3},{0,0}},{{1,2},{1,2}}};
  OK(simkleps_casar(esp, 4, SIMKLEPS_ADDON, &lm, NULL, NULL, o, &r) == 2 && !r.falta && o[1] < 0 && o[2] < 0, "specials do not ask for a reference");

  // A single hole between neighbours is filled; anything wider is not.
  SimklepsEp b1[] = {{{1,1},{1,1}},{{1,2},{0,0}},{{1,3},{1,3}}};
  simkleps_casar(b1, 3, SIMKLEPS_NUVIO, &lm, NULL, NULL, o, &r);
  OK(o[1] == 1, "single gap filled");
  SimklepsEp b2[] = {{{1,1},{1,1}},{{1,9},{0,0}},{{1,4},{1,4}}};
  simkleps_casar(b2, 3, SIMKLEPS_NUVIO, &lm, NULL, NULL, o, &r);
  OK(o[1] < 0, "wider gap stays unmarked");
  simkleps_casar(b1, 2, SIMKLEPS_NUVIO, &lm, NULL, NULL, o, &r);
  OK(o[1] < 0, "gap at the end stays unmarked");
  // TMDB joins TVDB's E2 to E1, so its own E2 is TVDB's E3, which was skipped.
  SimklepsEp b3[] = {{{1,1},{1,1}},{{1,2},{0,0}},{{1,4},{1,3}}};
  simkleps_casar(b3, 3, SIMKLEPS_NUVIO, &lm, NULL, NULL, o, &r);
  OK(o[0] == 0 && o[1] < 0 && o[2] == 2, "a skipped episode owns the gap: unmarked");
  SimklepsEp b4[] = {{{1,1},{1,1}},{{1,3},{0,0}},{{1,4},{1,3}}};
  simkleps_casar(b4, 3, SIMKLEPS_NUVIO, &lm, NULL, NULL, o, &r);
  OK(o[1] < 0, "the same with the hole on the other side");
  SimklepsEp b5[] = {{{1,1},{1,1}},{{2,1},{0,0}},{{2,2},{1,3}}};
  simkleps_casar(b5, 3, SIMKLEPS_NUVIO, &lm, NULL, NULL, o, &r);
  OK(o[1] < 0, "nor across TVDB's seasons");
  SimklepsEp semT[] = {{{1,1},{0,0}},{{1,2},{0,0}}};
  OK(simkleps_casar(semT, 2, SIMKLEPS_NUVIO, &lm, NULL, NULL, o, &r) == 2, "no TMDB number in the show: Simkl's own");

  OK(r.incerto, "two episodes without a TMDB number prove nothing about the show");
  // The second half of a double episode, the only one seen: S1E2 is another one.
  SimklepsEp meia[] = {{{1,2},{0,0}}};
  SimklepsLinha tj[] = {{1,1,"2020-01-01","Run (1)"},{1,2,"2020-02-01","Bravo"},{1,3,"2020-03-01","Charlie"}};
  SimklepsLista lj = {tj, N(tj)};
  simkleps_casar(meia, 1, SIMKLEPS_NUVIO, &lj, NULL, NULL, o, &r);
  OK(o[0] == 1 && r.incerto, "second half alone, Nuvio's list: uncertain");
  simkleps_casar(meia, 1, SIMKLEPS_ADDON, &lj, &lj, NULL, o, &r);
  OK(o[0] == 1 && r.incerto, "second half alone, an add-on in TMDB order: uncertain");
  simkleps_casar(meia, 1, SIMKLEPS_CINEMETA, &lj, &lj, NULL, o, &r);
  OK(o[0] == 1 && !r.incerto, "Cinemeta uses TVDB numbers: certain");
  SimklepsEp nenhum[] = {{{1,1},{0,0}},{{0,1},{0,0}},{{1,2},{0,0}},{{1,3},{0,0}}};
  simkleps_casar(nenhum, 3, SIMKLEPS_NUVIO, &lm, NULL, NULL, o, &r);
  OK(r.incerto, "a special does not count");
  simkleps_casar(nenhum, 4, SIMKLEPS_NUVIO, &lm, NULL, NULL, o, &r);
  OK(r.marcados == 3 && !r.incerto, "three without one: TMDB does not number the show");
  SimklepsEp um[] = {{{1,2},{0,0}},{{1,1},{1,1}}};
  simkleps_casar(um, 2, SIMKLEPS_NUVIO, &lm, NULL, NULL, o, &r);
  OK(o[0] < 0 && o[1] == 0 && !r.incerto, "one TMDB number: the others are left out");

  // Cinemeta splitting the seasons in another way than Simkl.
  SimklepsLinha cu[] = {{1,1,"2020-01-01","Alpha"},{1,2,"2020-02-01","Bravo"},{2,1,"2020-03-01","Charlie"},{2,2,"2020-04-01","Delta"}};
  SimklepsLista lc = {cu, N(cu)};
  SimklepsEp s4[] = {{{1,1},{1,1}},{{1,2},{1,2}},{{1,3},{1,3}},{{1,4},{1,4}}};
  simkleps_casar(s4, 4, SIMKLEPS_CINEMETA, &lc, &lm, NULL, o, &r);
  OK(r.conferido && o[0] == 0 && o[1] == 1 && o[2] < 0 && o[3] < 0 && !r.falta, "other split: only confirmed episodes");
  simkleps_casar(s4, 4, SIMKLEPS_CINEMETA, &lc, NULL, NULL, o, &r);
  OK(r.conferido && !r.marcados && r.falta == SIMKLEPS_FALTA_NUVIO, "other split and nothing to confirm with");

  // Nuvio's list cut short: what is there keeps its marks.
  SimklepsLista curta = {tm, 2};
  simkleps_casar(s4, 4, SIMKLEPS_NUVIO, &curta, NULL, NULL, o, &r);
  OK(r.marcados == 2 && r.alemDoFim == 2 && !r.conferido, "short Nuvio list");
  SimklepsEp fora[] = {{{1,1},{1,1}},{{3,1},{3,1}}};
  simkleps_casar(fora, 2, SIMKLEPS_NUVIO, &lm, NULL, NULL, o, &r);
  OK(r.marcados == 1 && r.alemDoFim == 0, "a season the list does not have is not past an end");

  // Next episode.
  OK(simkleps_proximo(&lc, 0) == 1 && simkleps_proximo(&lc, 1) == 2 && simkleps_proximo(&lc, 3) == -1, "next");
  SimklepsLinha fu[] = {{3,1,"",""},{1,1,"",""},{1,3,"",""},{0,1,"",""}};
  SimklepsLista lf = {fu, N(fu)};
  OK(simkleps_proximo(&lf, 1) == -1, "hole in the season is not jumped");
  SimklepsLinha bu[] = {{1,1,"",""},{1,3,"",""},{2,1,"",""}};
  SimklepsLista lb = {bu, N(bu)};
  OK(simkleps_proximo(&lb, 0) == -1 && simkleps_proximo(&lb, 1) == 2, "hole with a next season after it");
  OK(simkleps_proximo(&lf, 2) == -1, "missing season is not jumped");
  OK(simkleps_proximo(&lf, 3) == -1, "specials have no next");
  OK(simkleps_proximo(&vz, 0) == -1 && simkleps_proximo(NULL, 0) == -1 && simkleps_proximo(&lc, 99) == -1, "bad input");

  // Empty input.
  OK(simkleps_casar(NULL, 0, SIMKLEPS_NUVIO, &lm, NULL, NULL, o, &r) == 0, "no episodes");
  o[0] = 7;
  OK(simkleps_casar(e, 1, SIMKLEPS_NUVIO, &vz, NULL, NULL, o, NULL) == 0 && o[0] == -1, "no list");
}

int main(int argc, char **argv) {
  regras();
  for (int i = 1; i < argc; i++) lerCasos(argv[i], !getenv("SIMKLEPS_SEM_PARADAS"));
  printf("%d shows, %d marks, %d stops, %d contradictions; full match %.2f ms total, %.2f ms worst\n",
         nSeries, nMarcas, nParadas, nErradas, msTotal, msPior);
  printf("add-on marks: %d with both references, %d without Nuvio, %d without Cinemeta, %d without either\n",
         nSemRef[0], nSemRef[1], nSemRef[2], nSemRef[3]);
  printf("add-on lists: %d, %d need Nuvio's list, %d Cinemeta's too\n", nAddon, nPedeNuvio, nPedeCine);
  printf("simkleps: %d checks, %d failures\n", provas, falhas);
  return falhas ? 1 : 0;
}
