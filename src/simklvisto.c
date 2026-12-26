#include "simklvisto.h"
#include "idbase.h"
#include "js.h"
#include "perfisessao.h"
#include "simkl.h"
#include "vistoep.h"

#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

// Rows with their texts in one block, so a page's list costs ~100 KB and not
// the ~1 MB of a long show's /meta body.
typedef struct { SimklepsLinha *l; int n; char *texto; } Lista;

// One lock for the matching: two threads working the same show out at once
// would undo each other's marks. Never held during a download, and never taken
// by the drawing thread, except to unlink Simkl.
static pthread_mutex_t trava = PTHREAD_MUTEX_INITIALIZER;
static char *(*referencia)(const char *, SimklepsFonte);

// The last lists shown: a new library redoes the marks of these. The page loads
// the lists of both neighbours too, so this is some 8 shows opened. A list takes
// 130 bytes per episode.
#define VAGAS 24
typedef struct {
  char id[24];
  uint64_t sessao;
  SimklepsFonte fonte;
  Lista lista;
  Lista ref[3];         // the providers' own lists, by SimklepsFonte
  unsigned falta;       // SIMKLEPS_FALTA_*: lists that would settle more episodes
  unsigned pedidas;     // the same bits, already asked for since the list came
  int buscando;         // a thread is getting them
  unsigned voando;      // the bit it is waiting for now
  int escrita;          // 1 + whose numbers the marks in the map follow; 0 = none
  unsigned uso;
} Vaga;
static Vaga vagas[VAGAS];
static unsigned relogio;

void simklvisto_referencia(char *(*f)(const char *, SimklepsFonte)) {
  pthread_mutex_lock(&trava);
  referencia = f;
  pthread_mutex_unlock(&trava);
}

static void listaLiberar(Lista *x) {
  free(x->l); free(x->texto);
  memset(x, 0, sizeof *x);
}

static int linhaComparar(const void *a, const void *b) {
  const SimklepsLinha *x = a, *y = b;
  if (x->t != y->t) return x->t < y->t ? -1 : 1;
  if (x->e != y->e) return x->e < y->e ? -1 : 1;
  return x->nome < y->nome ? -1 : x->nome > y->nome;   // as the body had them
}

// The regular episodes of a /meta body, in order and without repeats: the same
// reading of "season" and "episode" as descoberta.c's list.
static int listaLer(const char *corpo, Lista *x) {
  size_t usado = 0, cabe = 0;
  int n = 0, cap = 0, w = 0;
  memset(x, 0, sizeof *x);
  if (!corpo || js_videos_temporadas_falsas(corpo)) return 0;
  for (const char *p = js_array(corpo, NULL, "videos"); p; p = js_prox(js_fim(p))) cap++;
  if (!cap) return 0;
  cabe = (size_t)cap * (12 + 122);
  x->l = malloc((size_t)cap * sizeof *x->l);
  x->texto = malloc(cabe);
  if (!x->l || !x->texto) { listaLiberar(x); return 0; }
  for (const char *p = js_array(corpo, NULL, "videos"); p && n < cap; p = js_prox(js_fim(p))) {
    const char *f = js_fim(p);
    int t = js_int(p, f, "season", -1), e = js_int(p, f, "episode", 0);
    char *data = x->texto + usado, *nome = data + 12;
    if (t < 0) t = 1;
    if (t < 1 || e < 1) continue;
    data[0] = nome[0] = 0;
    { char d[40] = "";
      if (!js_texto(p, f, "released", d, sizeof d) || !d[0]) js_texto(p, f, "firstAired", d, sizeof d);
      snprintf(data, 12, "%.10s", d); }
    if (!js_texto(p, f, "title", nome, 122) || !nome[0]) js_texto(p, f, "name", nome, 122);
    x->l[n++] = (SimklepsLinha){ t, e, data, nome };
    usado += 12 + strlen(nome) + 1;
  }
  qsort(x->l, (size_t)n, sizeof *x->l, linhaComparar);
  for (int i = 0; i < n; i++)
    if (!w || x->l[i].t != x->l[w - 1].t || x->l[i].e != x->l[w - 1].e) x->l[w++] = x->l[i];
  x->n = w;
  if (!w) listaLiberar(x);
  return w;
}

static SimklepsLista ver(const Lista *x) { return (SimklepsLista){ x->l, x->n }; }

// The show a page's id names, without the episode; 0 = none that Simkl's
// library can be searched by.
static int tituloDe(const char *pagina, char *id, size_t tam) {
  idbase_copiar(pagina, id, tam);
  if (!strncmp(id, "tt", 2)) return 1;
  return !strncmp(id, "tmdb:", 5) && id[5] && !id[5 + strspn(id + 5, "0123456789")];
}

static Vaga *vagaDe(const char *id, uint64_t sessao) {
  for (int i = 0; i < VAGAS; i++)
    if (vagas[i].sessao == sessao && !strcmp(vagas[i].id, id)) return &vagas[i];
  return NULL;
}

static void refazer(Vaga *v);

// The lists to compare with, one at a time: Nuvio's settles almost every show.
typedef struct { char id[24]; uint64_t sessao; } Busca;
static void *buscarFio(void *arg) {
  Busca b = *(Busca *)arg;
  Vaga *v;
  free(arg);
  pthread_mutex_lock(&trava);
  while ((v = vagaDe(b.id, b.sessao)) && nv_perfil_sessao_atual(b.sessao)) {
    char *(*f)(const char *, SimklepsFonte) = referencia;
    SimklepsFonte qual;
    Lista nova;
    char *corpo;
    unsigned falta = v->falta & ~v->pedidas;
    if (!falta || !f) break;
    qual = falta & SIMKLEPS_FALTA_NUVIO ? SIMKLEPS_NUVIO : SIMKLEPS_CINEMETA;
    v->voando = qual == SIMKLEPS_NUVIO ? SIMKLEPS_FALTA_NUVIO : SIMKLEPS_FALTA_CINEMETA;
    v->pedidas |= v->voando;
    pthread_mutex_unlock(&trava);
    corpo = f(b.id, qual);
    listaLer(corpo, &nova);
    free(corpo);
    pthread_mutex_lock(&trava);
    // By show, not by list: the page may have changed its list meanwhile, and
    // the comparison serves the new one just as well. Gone = nobody needs it.
    if (!(v = vagaDe(b.id, b.sessao))) { listaLiberar(&nova); break; }
    if (nova.n) { listaLiberar(&v->ref[qual]); v->ref[qual] = nova; }
    v->voando = 0;
    refazer(v);
  }
  if (v) { v->buscando = 0; v->voando = 0; }
  pthread_mutex_unlock(&trava);
  return NULL;
}

// Gets what v->falta names, unless a thread already is.
static void buscar(Vaga *v) {
  Busca *b;
  pthread_t fio;
  if (!(v->falta & ~v->pedidas) || v->buscando || !referencia || !(b = malloc(sizeof *b))) return;
  snprintf(b->id, sizeof b->id, "%s", v->id);
  b->sessao = v->sessao;
  v->buscando = 1;
  if (pthread_create(&fio, NULL, buscarFio, b) == 0) pthread_detach(fio);
  else { v->buscando = 0; free(b); }
}

// Works a show out and writes its marks. Under trava; no network.
static void refazer(Vaga *v) {
  static const char *const fontes[] = { "add-on", "Nuvio", "Cinemeta" };
  static const char *const numeros[] = { "TVDB", "TMDB", "equal only" };
  SimklepsEp *eps = NULL;
  long long *ms = NULL;
  int *linha = NULL, n, k = 0;
  VistoPar *pares = NULL;
  VistoOrigem *origens = NULL;
  VistoFonte c = {0};
  SimklepsLista l = ver(&v->lista), nuvio = ver(&v->ref[SIMKLEPS_NUVIO]), cine = ver(&v->ref[SIMKLEPS_CINEMETA]);
  SimklepsResumo r;
  if (!v->lista.n || !nv_perfil_sessao_atual(v->sessao)) return;
  n = simkl_eps_vistos(v->id, &eps, &ms, v->sessao);
  if (n < 0) return;   // no library yet: it calls simklvisto_refazer
  linha = malloc((size_t)(n + 1) * sizeof *linha);
  pares = malloc((size_t)(n + 1) * sizeof *pares);
  origens = malloc((size_t)(n + 1) * sizeof *origens);
  if (linha && pares && origens) {
    simkleps_casar(eps, n, v->fonte, &l, &nuvio, &cine, linha, &r);
    for (int i = 0; i < n; i++) {
      if (linha[i] < 0) continue;
      pares[k] = (VistoPar){ (short)l.l[linha[i]].t, (short)l.l[linha[i]].e };
      // Without it, "not watched" on this row takes nothing back from Simkl.
      origens[k] = r.incerto ? (VistoOrigem){0}
                 : (VistoOrigem){ eps[i].entrada, (short)eps[i].simkl.t, (short)eps[i].simkl.e };
      ms[k++] = ms[i];
    }
    v->falta = r.falta;
    buscar(v);
    // Still coming: what the page has stays as it is until then, unless it
    // follows the numbers of another list.
    int espera = v->buscando && (r.falta & (~v->pedidas | v->voando)) &&
                 (!v->escrita || v->escrita == 1 + (int)v->fonte);
    if (!espera) {
      vistoep_simkl(v->id, pares, origens, ms, k, &c, v->sessao);
      v->escrita = 1 + (int)v->fonte;
    }
    if (n) {
      printf("[simkl] %s: %d of %d watched episodes placed (list: %s, %d rows; numbers: %s%s%s)\n",
             v->id, r.marcados, n, fontes[v->fonte], l.n, numeros[r.numeracao],
             r.conferido ? ", checked one by one" : "", espera ? ", waiting for another list" : r.falta ? ", no list to compare with" : "");
      for (int i = 0, m = 0; i < n && m < 8 && !r.falta; i++)
        if (linha[i] < 0 && eps[i].tvdb.t > 0) {   // a special has no row, ever
          m++;
          printf("[simkl] %s: no row for TVDB S%dE%d / TMDB S%dE%d\n", v->id,
                 eps[i].tvdb.t, eps[i].tvdb.e, eps[i].tmdb.t, eps[i].tmdb.e);
        }
      if (!espera) vistoep_fonte_log(v->id, "simkl", &c);
    }
    fflush(stdout);
  }
  free(linha); free(pares); free(origens); free(eps); free(ms);
}

void simklvisto_refazer(void) {
  pthread_mutex_lock(&trava);
  for (int i = 0; i < VAGAS; i++) refazer(&vagas[i]);
  pthread_mutex_unlock(&trava);
}

// Under the lock, so marks being worked out now are written before and go too.
// The lists stay: linking again marks their shows without opening them.
void simklvisto_esquecer(void) {
  pthread_mutex_lock(&trava);
  for (int i = 0; i < VAGAS; i++) vagas[i].escrita = 0;
  vistoep_simkl_esquecer();
  pthread_mutex_unlock(&trava);
}

// The show's slot, or the oldest one emptied for it.
static Vaga *vagaPara(const char *id, uint64_t sessao) {
  Vaga *v = vagaDe(id, sessao);
  if (!v) {
    v = &vagas[0];
    for (int i = 1; i < VAGAS; i++) if (vagas[i].uso < v->uso) v = &vagas[i];
    listaLiberar(&v->lista);
    for (int i = 0; i < 3; i++) listaLiberar(&v->ref[i]);
    memset(v, 0, sizeof *v);
    snprintf(v->id, sizeof v->id, "%s", id);
    v->sessao = sessao;
  }
  v->uso = ++relogio;
  return v;
}

void simklvisto_antecipar(const char *imdb, uint64_t sessao) {
  SimklepsEp *eps = NULL;
  long long *ms = NULL;
  char id[24];
  int n;
  if (!tituloDe(imdb, id, sizeof id) || !simkl_ativo()) return;
  pthread_mutex_lock(&trava);
  n = nv_perfil_sessao_atual(sessao) ? simkl_eps_vistos(id, &eps, &ms, sessao) : 0;
  if (n > 0 && simkleps_diferem(eps, n)) {
    Vaga *v = vagaPara(id, sessao);
    if (!v->ref[SIMKLEPS_NUVIO].n) {
      v->falta |= SIMKLEPS_FALTA_NUVIO;
      buscar(v);
    }
  }
  pthread_mutex_unlock(&trava);
  free(eps); free(ms);
}

void simklvisto_lista(const char *imdb, SimklepsFonte fonte, const char *corpo, uint64_t sessao) {
  Lista nova;
  Vaga *v;
  char id[24];
  // Kept with Simkl not linked too: once it is, a page opened before does not
  // load its list again, so nothing else would bring it here.
  if (!tituloDe(imdb, id, sizeof id) || !listaLer(corpo, &nova)) return;
  pthread_mutex_lock(&trava);
  v = vagaPara(id, sessao);
  // The same show again keeps what it was compared with, so its marks do not
  // blink; what could not be fetched is asked for once more.
  listaLiberar(&v->lista);
  v->lista = nova;
  v->fonte = fonte;
  if (!v->buscando) v->pedidas = 0;
  refazer(v);
  pthread_mutex_unlock(&trava);
  if (simkl_ativo()) simkl_biblioteca_conferir();
}

static void *reabertaFio(void *arg) {
  (void)arg;
  simkl_biblioteca_conferir();
  return NULL;
}

// Its own thread: the check takes the session's lock, which another thread may
// hold while it writes to the network. simkl.c decides if it is time to ask
// Simkl; the minute here only saves threads.
void simklvisto_reaberta(void) {
  static pthread_mutex_t t = PTHREAD_MUTEX_INITIALIZER;
  static uint64_t sessao;
  static time_t quando;
  uint64_t s = nv_perfil_sessao_ler();
  time_t agora = time(NULL);
  pthread_t fio;
  int cedo;
  if (!simkl_ativo()) return;
  pthread_mutex_lock(&t);
  cedo = quando && sessao == s && agora >= quando && agora - quando < 60;
  if (!cedo) { sessao = s; quando = agora; }
  pthread_mutex_unlock(&t);
  if (!cedo && pthread_create(&fio, NULL, reabertaFio, NULL) == 0) pthread_detach(fio);
}
