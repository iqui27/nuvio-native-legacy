#include "simkleps.h"

#include <ctype.h>
#include <stddef.h>
#include <string.h>

#define NOME_MAX 120
// This many watched episodes, and TMDB has a number for none: it does not number
// the show at all. With fewer they may be second halves it joins to the first.
#define SEM_TMDB_MIN 3

static int temPar(SimklepsPar p) { return p.t > 0 && p.e > 0; }
static int igual(SimklepsPar a, SimklepsPar b) { return a.t == b.t && a.e == b.e; }
// Do the two numbers disagree about a regular episode? Specials never get a
// row, so they are no reason to go and compare lists.
static int diferem(const SimklepsEp *e) { return (temPar(e->tvdb) || temPar(e->tmdb)) && !igual(e->tvdb, e->tmdb); }

// ---- date and title ------------------------------------------------------

// Days since 1970 of an ISO date. 0 = unreadable.
static int dias(const char *s, long *out) {
  int v[3] = {0, 0, 0}, casas[3] = {4, 2, 2};
  if (!s) return 0;
  for (int i = 0; i < 3; i++) {
    for (int c = 0; c < casas[i]; c++, s++) {
      if (*s < '0' || *s > '9') return 0;
      v[i] = v[i] * 10 + (*s - '0');
    }
    if (i < 2 && *s++ != '-') return 0;
  }
  if (v[1] < 1 || v[1] > 12 || v[2] < 1 || v[2] > 31) return 0;
  long a = v[0] - (v[1] <= 2), era = a / 400, ano = a - era * 400;
  long dia = (153L * (v[1] + (v[1] > 2 ? -3 : 9)) + 2) / 5 + v[2] - 1;
  *out = era * 146097L + ano * 365 + ano / 4 - ano / 100 + dia - 719468L;
  return 1;
}

// Past what some add-ons put before a title: "64. " (Xperience), "[Filler] "
// (AIOMetadata). A title that is nothing else stays whole.
static const char *semPrefixo(const char *s) {
  for (;;) {
    const char *p = s;
    if (*p == '[') {
      for (p++; isalpha((unsigned char)*p) || *p == ' ' || *p == '-'; p++) ;
      if (p == s + 1 || *p++ != ']') return s;
    } else {
      while (isdigit((unsigned char)*p)) p++;
      if (p == s || p - s > 4 || *p++ != '.') return s;
    }
    if (*p != ' ') return s;
    while (*p == ' ') p++;
    if (!*p) return s;
    s = p;
  }
}

// Lower-case ASCII letters and digits only, without the word "part" or a "(1)"
// marker: the catalogs disagree on how they write two-part episodes. `partes`
// keeps the marker's number, so "(1)" is "Part 1".
static int normalizar(const char *s, char *d, int partes) {
  int n = 0;
  char antes = 0;
  s = s ? semPrefixo(s) : "";
  while (*s && n < NOME_MAX) {
    unsigned char c = (unsigned char)*s;
    if (c == '(' && isdigit((unsigned char)s[1]) && s[2] == ')') { if (partes) d[n++] = s[1]; antes = ')'; s += 3; continue; }
    if (!isalnum((unsigned char)antes) && !(antes & 0x80) &&
        tolower(c) == 'p' && tolower((unsigned char)s[1]) == 'a' &&
        tolower((unsigned char)s[2]) == 'r' && tolower((unsigned char)s[3]) == 't' &&
        !isalnum((unsigned char)s[4]) && !(s[4] & 0x80)) { antes = 't'; s += 4; continue; }
    if (c < 0x80 && isalnum(c)) d[n++] = (char)tolower(c);
    antes = *s++;
  }
  d[n] = 0;
  return n;
}

// "Episode 5" names no episode. The words are as normalizar() leaves them,
// without the accented letters.
static int generico(const char *s) {
  static const char *const P[] = { "episode", "episodio", "episdio", "pisode", "folge",
    "aflevering", "odcinek", "avsnitt", "jakso", "blm", "ep" };
  for (size_t i = 0; i < sizeof P / sizeof *P; i++) {
    size_t k = strlen(P[i]);
    if (!strncmp(s, P[i], k)) { s += k; break; }
  }
  while (*s >= '0' && *s <= '9') s++;
  return !*s;
}

// Characters in common (longest shared run, then the same on each side of it).
static int emComum(const char *a, int na, const char *b, int nb) {
  int melhor = 0, ia = 0, ib = 0;
  unsigned char corrida[NOME_MAX + 1] = {0};
  if (na <= 0 || nb <= 0) return 0;
  for (int i = 0; i < na; i++)
    for (int j = nb - 1; j >= 0; j--) {
      corrida[j + 1] = a[i] == b[j] ? (unsigned char)(corrida[j] + 1) : 0;
      if (corrida[j + 1] > melhor || (corrida[j + 1] == melhor && melhor && i - melhor + 1 == ia && j - melhor + 1 < ib)) {
        melhor = corrida[j + 1]; ia = i - melhor + 1; ib = j - melhor + 1;
      }
    }
  if (!melhor) return 0;
  return melhor + emComum(a, ia, b, ib) +
         emComum(a + ia + melhor, na - ia - melhor, b + ib + melhor, nb - ib - melhor);
}

int simkleps_mesmo(const char *dataA, const char *nomeA, const char *dataB, const char *nomeB) {
  long da = 0, db = 0, dif = -1;
  if (dias(dataA, &da) && dias(dataB, &db)) dif = da > db ? da - db : db - da;
  // One day apart is the same broadcast in two time zones.
  if (dif >= 0 && dif <= 1) return 1;
  char a[NOME_MAX + 1], b[NOME_MAX + 1];
  int na = normalizar(nomeA, a, 0), nb = normalizar(nomeB, b, 0);
  if (!generico(a) && !generico(b))
    return emComum(a, na, b, nb) * 200 > 55 * (na + nb) ? 1 : -1;
  return dif > 8 ? -1 : 0;
}

int simkleps_titulo_igual(const char *a, const char *b) {
  char x[NOME_MAX + 1], y[NOME_MAX + 1];
  normalizar(a, x, 1); normalizar(b, y, 1);
  return !generico(x) && !strcmp(x, y);
}

// ---- lists ---------------------------------------------------------------

static int vazia(const SimklepsLista *l) { return !l || !l->l || l->n <= 0; }

// Starts at the row after the last hit: walking a season in order costs one
// step per episode.
static int achar(const SimklepsLista *l, SimklepsPar p, int *dica) {
  if (vazia(l) || !temPar(p)) return -1;
  int i = *dica >= 0 && *dica < l->n ? *dica : 0;
  for (int k = 0; k < l->n; k++) {
    if (l->l[i].t == p.t && l->l[i].e == p.e) { *dica = i + 1; return i; }
    if (++i == l->n) i = 0;
  }
  return -1;
}

static int mesmaLinha(const SimklepsLinha *a, const SimklepsLinha *b) {
  return simkleps_mesmo(a->data, a->nome, b->data, b->nome) == 1;
}

// How much of the two lists is the same episode under the same number.
typedef struct { int iguais, total; } Acordo;

static Acordo comparar(const SimklepsLista *x, const SimklepsLista *y) {
  Acordo a = {0, 0};
  int dica = 0, comuns = 0, nx = 0, ny = 0;
  if (vazia(x) || vazia(y)) return a;
  for (int i = 0; i < y->n; i++) ny += y->l[i].t > 0 && y->l[i].e > 0;
  for (int i = 0; i < x->n; i++) {
    SimklepsPar p = { x->l[i].t, x->l[i].e };
    if (!temPar(p)) continue;
    nx++;
    int j = achar(y, p, &dica);
    if (j < 0) continue;
    comuns++;
    a.iguais += mesmaLinha(&x->l[i], &y->l[j]);
  }
  a.total = nx + ny - comuns;
  return a;
}

static int fimDaTemporada(const SimklepsLista *l, int t) {
  int m = 0;
  for (int i = 0; i < l->n; i++) if (l->l[i].t == t && l->l[i].e > m) m = l->l[i].e;
  return m;
}

// ---- matching ------------------------------------------------------------

// Number of episode i in the chosen numbering.
static SimklepsPar numero(const SimklepsEp *eps, int n, int i, SimklepsNumeracao q, int temTmdb) {
  const SimklepsPar nada = {0, 0};
  if (q == SIMKLEPS_SO_IGUAIS) return igual(eps[i].tvdb, eps[i].tmdb) ? eps[i].tvdb : nada;
  // A show with no TMDB number at all: Simkl's own is all there is.
  if (q == SIMKLEPS_POR_TVDB || !temTmdb) return eps[i].tvdb;
  if (temPar(eps[i].tmdb)) return eps[i].tmdb;
  // One missing number between two neighbours has only one place to go. By
  // TVDB's numbers too: these are only the watched episodes, and one that was
  // skipped can be the owner of that place.
  if (i > 0 && i < n - 1) {
    SimklepsPar a = eps[i - 1].tmdb, b = eps[i + 1].tmdb;
    SimklepsPar va = eps[i - 1].tvdb, v = eps[i].tvdb, vb = eps[i + 1].tvdb;
    if (temPar(a) && temPar(b) && a.t == b.t && b.e == a.e + 2 &&
        temPar(va) && va.t == v.t && v.t == vb.t && v.e == va.e + 1 && vb.e == v.e + 1)
      return (SimklepsPar){ a.t, a.e + 1 };
  }
  return nada;
}

// Does the add-on use numbering `q`? `ref` is a provider's list and `qref` its
// numbering, so ref's row at an episode's `qref` number IS that episode. At the
// episodes whose two numbers differ, the add-on's row under `q` has to be the
// same one, and its row under the other number not. The second half matters for
// seasons released in one day, where dates always agree.
static int provadoPor(const SimklepsEp *eps, int n, const SimklepsLista *lista,
                      const SimklepsLista *ref, SimklepsNumeracao qref, SimklepsNumeracao q) {
  int casos = 0, sim = 0, soSim = 0, dx = 0, dy = 0, dr = 0;
  if (vazia(ref)) return 0;
  for (int i = 0; i < n; i++) {
    if (!diferem(&eps[i])) continue;
    SimklepsPar p = eps[i].tvdb, outro = eps[i].tmdb;
    int j = achar(ref, qref == SIMKLEPS_POR_TMDB ? outro : p, &dr);
    if (q == SIMKLEPS_POR_TMDB) { p = eps[i].tmdb; outro = eps[i].tvdb; }
    if (j < 0) continue;
    casos++;
    int x = achar(lista, p, &dx), y = achar(lista, outro, &dy);
    if (x < 0 || !mesmaLinha(&lista->l[x], &ref->l[j])) continue;
    sim++;
    soSim += y < 0 || !mesmaLinha(&lista->l[y], &ref->l[j]);
  }
  return casos && sim * 20 >= casos * 19 && soSim * 2 >= casos;
}

// Nuvio's list first and alone: the page often has it already, and the answer
// must not depend on whether Cinemeta's happens to be at hand too.
static SimklepsNumeracao doAddon(const SimklepsEp *eps, int n, const SimklepsLista *lista,
                                 const SimklepsLista *nuvio, const SimklepsLista *cinemeta,
                                 unsigned *falta) {
  if (provadoPor(eps, n, lista, nuvio, SIMKLEPS_POR_TMDB, SIMKLEPS_POR_TMDB)) return SIMKLEPS_POR_TMDB;
  if (provadoPor(eps, n, lista, nuvio, SIMKLEPS_POR_TMDB, SIMKLEPS_POR_TVDB)) return SIMKLEPS_POR_TVDB;
  if (vazia(nuvio) || vazia(cinemeta)) {
    if (provadoPor(eps, n, lista, cinemeta, SIMKLEPS_POR_TVDB, SIMKLEPS_POR_TVDB)) return SIMKLEPS_POR_TVDB;
    if (provadoPor(eps, n, lista, cinemeta, SIMKLEPS_POR_TVDB, SIMKLEPS_POR_TMDB)) return SIMKLEPS_POR_TMDB;
    if (vazia(nuvio)) *falta |= SIMKLEPS_FALTA_NUVIO;
    if (vazia(cinemeta)) *falta |= SIMKLEPS_FALTA_CINEMETA;
    return SIMKLEPS_SO_IGUAIS;
  }
  // Neither numbering all the way through: the closer list as a whole.
  Acordo x = comparar(lista, nuvio), y = comparar(lista, cinemeta);
  long long a = (long long)x.iguais * y.total, b = (long long)y.iguais * x.total;
  if (a == b) return SIMKLEPS_SO_IGUAIS;
  return a > b ? SIMKLEPS_POR_TMDB : SIMKLEPS_POR_TVDB;
}

int simkleps_diferem(const SimklepsEp *eps, int n) {
  for (int i = 0; i < n; i++) if (diferem(&eps[i])) return 1;
  return 0;
}

int simkleps_casar(const SimklepsEp *eps, int n, SimklepsFonte fonte,
                   const SimklepsLista *lista, const SimklepsLista *nuvio,
                   const SimklepsLista *cinemeta, int *linha, SimklepsResumo *r) {
  SimklepsResumo s;
  memset(&s, 0, sizeof s);
  if (n < 0 || !eps || !linha) n = 0;
  for (int i = 0; i < n; i++) linha[i] = -1;
  if (n && !vazia(lista)) {
    int temTmdb = 0, comTvdb = 0, difere = 0, dica = 0, dicaN = 0, tFim = -1, fim = 0;
    for (int i = 0; i < n; i++) { temTmdb |= temPar(eps[i].tmdb); comTvdb += temPar(eps[i].tvdb); }
    s.incerto = fonte != SIMKLEPS_CINEMETA && !temTmdb && comTvdb < SEM_TMDB_MIN;
    difere = simkleps_diferem(eps, n);
    if (fonte == SIMKLEPS_NUVIO) s.numeracao = SIMKLEPS_POR_TMDB;
    else if (fonte == SIMKLEPS_ADDON && temTmdb && difere)
      s.numeracao = doAddon(eps, n, lista, nuvio, cinemeta, &s.falta);

    for (int i = 0; i < n; i++) {
      SimklepsPar p = numero(eps, n, i, s.numeracao, temTmdb);
      linha[i] = achar(lista, p, &dica);
      if (linha[i] >= 0 || !temPar(p)) continue;
      if (p.t != tFim) { tFim = p.t; fim = fimDaTemporada(lista, p.t); }
      s.alemDoFim += fim > 0 && p.e > fim;
    }
    // Nuvio's list uses the very numbers asked for, so there a missing number
    // is only a short list. Anywhere else, more than 5% past the end means the
    // numbers that did land cannot be trusted either. Neither can they when
    // Simkl has no TMDB number for the show: with a few episodes seen, nothing
    // else would tell that the list splits its seasons in another way.
    if (fonte != SIMKLEPS_NUVIO && (!temTmdb || s.alemDoFim * 20 > n)) {
      s.conferido = 1;
      if (vazia(nuvio)) s.falta |= SIMKLEPS_FALTA_NUVIO;
      for (int i = 0; i < n; i++) {
        if (linha[i] < 0) continue;
        int j = achar(nuvio, temTmdb ? eps[i].tmdb : eps[i].tvdb, &dicaN);
        if (j < 0 || !mesmaLinha(&lista->l[linha[i]], &nuvio->l[j])) linha[i] = -1;
      }
    }
    for (int i = 0; i < n; i++) s.marcados += linha[i] >= 0;
  }
  if (r) *r = s;
  return s.marcados;
}

int simkleps_proximo(const SimklepsLista *lista, int atual) {
  if (vazia(lista) || atual < 0 || atual >= lista->n) return -1;
  int t = lista->l[atual].t, e = lista->l[atual].e, dica = atual + 1, prim = -1;
  if (t <= 0 || e <= 0) return -1;
  int i = achar(lista, (SimklepsPar){ t, e + 1 }, &dica);
  if (i >= 0) return i;
  if (fimDaTemporada(lista, t) > e) return -1;
  for (i = 0; i < lista->n; i++)
    if (lista->l[i].t == t + 1 && lista->l[i].e > 0 && (prim < 0 || lista->l[i].e < lista->l[prim].e)) prim = i;
  return prim;
}
