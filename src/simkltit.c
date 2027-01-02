#include "simkltit.h"
#include "contapend.h"
#include "js.h"
#include "rewatch.h"

#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

typedef struct { int n; SimklTitulo v[]; } Lista;

// ---- one entry of the library -------------------------------------------------

typedef struct {
  SimklTitulo t;
  int principal;    // a season, not an OVA or a special
  int comecada;
  int falta;        // an episode that is out was not watched
  int ano;
  long tmdb;        // an anime's seasons share it when IMDb split the show. 0 = none
} Entrada;

// 0 = nothing to use. Without an IMDb id, only an anime's season with an episode
// out and not watched, for the ones it shares TMDB's with.
static int entradaLer(const char *p, const char *f, const char *lista, long long agora, Entrada *e) {
  static const char *obras[] = { "movie", "show", "anime" };
  const char *o = NULL, *ids, *info;
  char estado[16] = "", tipo[16] = "", quando[40] = "", prox[16] = "";
  int filme = !strcmp(lista, "movies"), anime = !strcmp(lista, "anime");
  memset(e, 0, sizeof *e);
  for (int i = 0; i < 3 && !(o && *o == '{'); i++) o = js_valor_raiz_em(p, f, obras[i]);
  if (!o || *o != '{') {
    if (!anime) return 0;
    o = p;   // an anime can come flat (obraDeAssistindo in simkl.c)
  }
  const char *of = js_fim(o);
  ids = js_valor_raiz_em(o, of, "ids");
  if (!ids || *ids != '{') return 0;
  js_texto_raiz_em(ids, js_fim(ids), "imdb", e->t.imdb, sizeof e->t.imdb);
  if (strncmp(e->t.imdb, "tt", 2)) {
    if (!anime) return 0;
    e->t.imdb[0] = 0;
  }
  js_texto_raiz_em(p, f, "status", estado, sizeof estado);
  // In the entry, or with the title (listas.c).
  if (anime && !(js_texto_raiz_em(p, f, "anime_type", tipo, sizeof tipo) && tipo[0]))
    js_texto_raiz_em(o, of, "anime_type", tipo, sizeof tipo);
  filme |= !strcmp(tipo, "movie") || !strcmp(tipo, "music video");
  js_texto_raiz_em(o, of, "title", e->t.titulo, sizeof e->t.titulo);
  e->ano = js_int(o, of, "year", 0);
  if (js_texto_raiz_em(p, f, "last_watched_at", quando, sizeof quando)) e->t.quandoMs = js_ms_iso(quando);
  e->t.serie = !filme;
  int completa = !strcmp(estado, "completed"), planejada = !strcmp(estado, "plantowatch");
  if (filme) {
    e->principal = 1;
    e->comecada = completa;
    return e->t.imdb[0] != 0;
  }
  int vistos = js_int(p, f, "watched_episodes_count", 0);
  int noAr = js_int(p, f, "total_episodes_count", 0) - js_int(p, f, "not_aired_episodes_count", 0);
  e->principal = !tipo[0] || !strcmp(tipo, "tv") || !strcmp(tipo, "ona");
  e->comecada = vistos > 0 || completa;
  if (anime && e->principal) {   // "tmdbtv" is there when "tmdb" is a film's
    e->tmdb = (long)js_num(ids, js_fim(ids), "tmdbtv", 0);
    if (e->tmdb <= 0) e->tmdb = (long)js_num(ids, js_fim(ids), "tmdb", 0);
  }
  // Simkl fills next_to_watch when an episode comes out; the counts can be old.
  // Without news in it: a planned season always has its first, and so do some
  // completed anime.
  int proximo = js_texto_raiz_em(p, f, "next_to_watch", prox, sizeof prox) && prox[0] &&
                !planejada && !(anime && completa);
  e->falta = vistos < noAr || proximo;
  info = proximo ? js_valor_raiz_em(p, f, "next_to_watch_info") : NULL;
  quando[0] = 0;
  if (info && *info == '{' && js_texto_raiz_em(info, js_fim(info), "date", quando, sizeof quando)) {
    long long ms = js_ms_iso(quando);
    if (ms > 0 && ms <= agora) e->t.faltaMs = ms;
  }
  return e->t.imdb[0] || (e->tmdb > 0 && e->falta);
}

// ---- the list -----------------------------------------------------------------

static int porId(const void *a, const void *b) {
  const SimklTitulo *x = a, *y = b;   // the first field of Entrada too
  int c = strcmp(x->imdb, y->imdb);
  return c ? c : x->serie - y->serie;
}

// The entries e[0..n) are one title. `outras`: every season with an episode out and
// not watched, for the shows IMDb has under two ids. 0 = nothing to say about it.
static int juntar(const Entrada *e, int n, int comSerie, const Entrada *const *outras, int nOutras, const SimklNova *prox, int nProx, long long agora, SimklTitulo *t) {
  int principal = 0, comecada = 0, falta = 0;
  const Entrada *nome = NULL;
  // Not begun and with nothing out yet: as if it was not there.
  for (int i = 0; i < n; i++) principal |= e[i].principal && (e[i].comecada || e[i].falta);
  *t = e[0].t;
  t->quandoMs = t->faltaMs = 0;
  t->comSerie = comSerie;
  for (int i = 0; i < n; i++) {
    const Entrada *x = &e[i];
    if (x->principal != principal) continue;   // an OVA's date is not the show's either
    if (x->t.quandoMs > t->quandoMs) t->quandoMs = x->t.quandoMs;
    comecada |= x->comecada;
    falta |= x->falta;
    if (x->t.faltaMs > t->faltaMs) t->faltaMs = x->t.faltaMs;
    for (int k = 0; x->tmdb > 0 && k < nOutras; k++)
      if (outras[k]->tmdb == x->tmdb) {
        falta = 1;
        if (outras[k]->t.faltaMs > t->faltaMs) t->faltaMs = outras[k]->t.faltaMs;
      }
    // Named after its first season.
    if (x->comecada && x->t.titulo[0] && (!nome || (x->ano > 0 && (!nome->ano || x->ano < nome->ano)))) nome = x;
  }
  if (!comecada || !nome) return 0;
  for (int i = 0; t->serie && i < nProx; i++)
    if (prox[i].estreiaMs > 0 && prox[i].estreiaMs <= agora && !strcmp(prox[i].imdb, t->imdb)) {
      falta = 1;
      if (prox[i].estreiaMs > t->faltaMs) t->faltaMs = prox[i].estreiaMs;
    }
  memcpy(t->titulo, nome->t.titulo, sizeof t->titulo);
  if (nome->ano > 1800 && nome->ano < 10000) snprintf(t->ano, sizeof t->ano, "%d", nome->ano);
  t->visto = !falta;
  // What was marked in the app: the last word is the newer one.
  int gesto = contapend_titulo_gesto(t->imdb, t->serie ? "series" : "movie", &t->gestoMs);
  if (!t->serie && !t->comSerie) {   // its card can be a series
    long long ms;
    int g = contapend_titulo_gesto(t->imdb, "series", &ms);
    if (g >= 0 && ms > t->gestoMs) { gesto = g; t->gestoMs = ms; }
  }
  if (!gesto && t->quandoMs <= t->gestoMs) t->visto = 0;
  return t->visto || t->faltaMs > 0;
}

void *simkltit_montar(const char *lib, const SimklNova *prox, int nProx) {
  static const char *listas[] = { "movies", "shows", "anime" };
  long long agora = (long long)time(NULL) * 1000;
  Entrada *e = NULL;
  int n = 0, cabem = 0;
  for (int k = 0; lib && k < 3; k++)
    for (const char *f, *p = js_array(lib, NULL, listas[k]); p && *p == '{'; p = js_prox(f)) {
      f = js_fim(p);
      if (n == cabem) {
        int novo = cabem ? cabem * 2 : 256;
        Entrada *v = realloc(e, (size_t)novo * sizeof *v);
        if (!v) { free(e); return NULL; }
        e = v; cabem = novo;
      }
      n += entradaLer(p, f, listas[k], agora, &e[n]);
    }
  Lista *l = calloc(1, sizeof *l + (size_t)n * sizeof l->v[0]);
  const Entrada **outras = l && n ? malloc((size_t)n * sizeof *outras) : NULL;
  if (l && n && !outras) { free(l); l = NULL; }
  if (l && n) {
    int nOutras = 0;
    qsort(e, (size_t)n, sizeof *e, porId);
    for (int i = 0; i < n; i++) if (e[i].tmdb > 0 && e[i].falta) outras[nOutras++] = &e[i];
    for (int i = 0, j; i < n; i = j) {
      for (j = i + 1; j < n && !porId(&e[i], &e[j]); j++) ;
      if (!e[i].t.imdb[0]) continue;
      SimklTitulo t;
      int comSerie = !e[i].t.serie && j < n && !strcmp(e[i].t.imdb, e[j].t.imdb);
      if (juntar(e + i, j - i, comSerie, outras, nOutras, prox, nProx, agora, &t)) l->v[l->n++] = t;
    }
  }
  free(outras); free(e);
  return l;
}

// ---- what the others read -------------------------------------------------------

static pthread_mutex_t trava = PTHREAD_MUTEX_INITIALIZER;   // nothing else is locked under it
static Lista *atual;
static unsigned revisao;

static int iguais(const Lista *a, const Lista *b) {
  int n = a ? a->n : 0;
  if (n != (b ? b->n : 0)) return 0;
  for (int i = 0; i < n; i++) {
    const SimklTitulo *x = &a->v[i], *y = &b->v[i];
    if (strcmp(x->imdb, y->imdb) || x->serie != y->serie || x->comSerie != y->comSerie || x->visto != y->visto || x->quandoMs != y->quandoMs ||
        x->faltaMs != y->faltaMs || x->gestoMs != y->gestoMs ||
        strcmp(x->titulo, y->titulo) || strcmp(x->ano, y->ano)) return 0;
  }
  return 1;
}

void simkltit_publicar(void *lista) {
  Lista *l = lista, *sai;
  pthread_mutex_lock(&trava);
  int mudou = !iguais(atual, l);
  sai = mudou ? atual : l;
  if (mudou) {
    atual = l;
    __atomic_add_fetch(&revisao, 1u, __ATOMIC_RELEASE);
  }
  pthread_mutex_unlock(&trava);
  free(sai);
  if (mudou) cat_historico_reserva_mudou();
}

unsigned simkltit_revisao(void) { return __atomic_load_n(&revisao, __ATOMIC_ACQUIRE); }

SimklTitulo *simkltit_vistos(int *n) {
  SimklTitulo *v = NULL;
  *n = 0;
  pthread_mutex_lock(&trava);
  if (atual && atual->n && (v = malloc((size_t)atual->n * sizeof *v)))
    for (int i = 0; i < atual->n; i++) if (atual->v[i].visto) v[(*n)++] = atual->v[i];
  pthread_mutex_unlock(&trava);
  return v;
}

// Lock held.
static const SimklTitulo *achar(const char *id, int serie) {
  int lo = 0, hi = atual ? atual->n : 0;
  while (lo < hi) {
    int m = lo + (hi - lo) / 2;
    const SimklTitulo *t = &atual->v[m];
    int c = strcmp(t->imdb, id);
    if (!c) c = t->serie - serie;
    if (!c) return t;
    if (c < 0) lo = m + 1; else hi = m;
  }
  return NULL;
}

// Lock held. The title of a card: its id can have an episode.
static const SimklTitulo *doCartao(const char *imdb, const char *tipo) {
  char id[24];
  if (!imdb || strncmp(imdb, "tt", 2)) return NULL;
  snprintf(id, sizeof id, "%.*s", (int)strcspn(imdb, ":"), imdb);
  int filme = !tipo || !strcmp(tipo, "movie");
  const SimklTitulo *t = achar(id, !filme);
  if (t || filme) return t;
  // An anime film is a series to some lists. Not when the show has the id too.
  t = achar(id, 0);
  return t && !t->comSerie ? t : NULL;
}

int simkltit_estado(const char *imdb, const char *tipo, int proprio, long long *ms) {
  int r = proprio;
  pthread_mutex_lock(&trava);
  const SimklTitulo *t = doCartao(imdb, tipo);
  if (t) {
    // The newer one has it. A mark with no date at all stays.
    long long marca = *ms > t->gestoMs ? *ms : t->gestoMs;
    if (proprio == 1) {
      if (!t->visto && marca > 0 && t->faltaMs > marca) { r = -1; *ms = 0; }
    } else if (t->visto && (proprio < 0 || (marca > 0 && t->quandoMs > marca))) {
      r = 1;
      *ms = t->quandoMs;
    }
  }
  pthread_mutex_unlock(&trava);
  return r;
}

// The app saves where it stopped a little after Simkl counts the episode.
#define FOLGA_MS (60 * 60 * 1000LL)

int simkltit_revendo(const CatItem *ci) {
  int meio = ci->progresso > 0 && ci->progresso < 90;
  if (cat_visto_proprio(ci)) return 0;
  int sessao = rewatch_ativa(ci->imdb);
  if (!meio && !sessao) return 0;
  pthread_mutex_lock(&trava);
  const SimklTitulo *t = doCartao(ci->imdb, ci->tipo);
  int r = t && t->visto && (sessao || ci->retomadoMs > t->quandoMs + FOLGA_MS);
  pthread_mutex_unlock(&trava);
  return r;
}
