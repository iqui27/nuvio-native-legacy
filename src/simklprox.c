// See simklprox.h for the rule and why the answer is saved.
#include "simklprox.h"
#include "simkllista.h"
#include "dados.h"
#include "artereserva.h"

#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

// ---- the rule -------------------------------------------------------------

// Does another row fit Simkl's title and date better than this one? Any that
// fits, when this one does not. When it does, one of the same day with Simkl's
// very title: two episodes aired together may be the other way round here.
static int eOutra(const SimklProxPedido *p, const SimklepsLista *l, int linha) {
  const SimklepsLinha *a = &l->l[linha];
  int nao = simkleps_mesmo(p->data, p->titulo, a->data, a->nome) == -1;
  if (simkleps_titulo_igual(p->titulo, a->nome)) return 0;
  for (int i = 0; i < l->n; i++) {
    const SimklepsLinha *b = &l->l[i];
    if (i == linha || b->t <= 0) continue;
    if (nao ? simkleps_mesmo(p->data, p->titulo, b->data, b->nome) == 1
            : simkleps_titulo_igual(p->titulo, b->nome) && simkleps_mesmo(p->data, "", b->data, "") == 1) return 1;
  }
  return 0;
}

// A list can end a season with a bonus episode Simkl does not count (Dragon Ball
// Kai S1E98). More rows than this are episodes not watched yet, maybe a whole
// season of them.
#define SOBRA_MAX 2

int simklprox_escolher(const SimklProxPedido *p, SimklepsFonte fonte, const SimklepsLista *lista,
                       const SimklepsLista *nuvio, const SimklepsLista *cinemeta,
                       SimklProx *r, unsigned *falta) {
  SimklepsResumo s = {0};
  int *linha, prox = -1;
  memset(r, 0, sizeof *r);
  *falta = 0;
  if (!lista || lista->n <= 0 || p->numero <= 0 || p->n < 0) return 0;
  if (!(linha = malloc((size_t)(p->n + 1) * sizeof *linha))) return 0;
  simkleps_casar(p->eps, p->n, fonte, lista, nuvio, cinemeta, linha, &s);
  *falta = s.falta;
  if (p->ultimo >= 0 && p->ultimo < p->n) {
    prox = simkleps_proximo(lista, linha[p->ultimo]);
    if (prox >= 0 && eOutra(p, lista, prox)) prox = -1;
  } else if (p->numero == 1) {
    // The first episode of this entry: a new season, or a show not started. No
    // watched episode of its own points at the row, so Simkl's title or date
    // has to.
    int fim = -1;
    for (int i = 0; i < p->n; i++) if (linha[i] > fim) fim = linha[i];
    if (p->n) prox = simkleps_proximo(lista, fim);
    else for (int i = 0; i < lista->n && prox < 0; i++) if (lista->l[i].t == 1 && lista->l[i].e == 1) prox = i;
    for (int sobra = 0; prox >= 0; sobra++) {
      const SimklepsLinha *l = &lista->l[prox];
      int daMesma = fim >= 0 && l->t == lista->l[fim].t;
      if (simkleps_mesmo(p->data, p->titulo, l->data, l->nome) == 1 && !eOutra(p, lista, prox)) {
        // Only a season boundary can justify skipping trailing bonuses.
        if (sobra && daMesma) prox = -1;
        else r->mesma = daMesma;
        break;
      }
      prox = daMesma && sobra < SOBRA_MAX ? simkleps_proximo(lista, prox) : -1;
    }
  }
  free(linha);
  if (prox < 0) return 0;
  r->t = lista->l[prox].t;
  r->e = lista->l[prox].e;
  snprintf(r->titulo, sizeof r->titulo, "%s", lista->l[prox].nome ? lista->l[prox].nome : "");
  snprintf(r->data, sizeof r->data, "%s", lista->l[prox].data ? lista->l[prox].data : "");
  return 1;
}

// ---- the saved answers -----------------------------------------------------

// The first line ends with the signature last in use. Then one line per answer:
// when it runs out, signature, Simkl id, number, what was watched, season,
// episode, place in the list, IMDb id, date, picture, title.
#define ARQ "simkl-proximos.txt"
#define CAB "nuvio-simkl-proximos 3 "
#define MAX 200            // ~60 KB; the first to run out go first
#define DIA 86400L
#define VALE_COM  (7 * DIA)   // a list can be renumbered, but rarely
#define VALE_SEM  DIA         // the list may get the episode any day
#define VALE_DUVIDA 3600L     // a list that could change it did not come

// An episode still to air may be moved or get its title: worth a day only.
static int porEstrear(const char *data) {
  char agora[26];
  time_t t = time(NULL);
  struct tm g;
  return data[0] && gmtime_r(&t, &g) && strftime(agora, sizeof agora, "%Y-%m-%dT%H:%M", &g) && strcmp(data, agora) > 0;
}

typedef struct {
  long long vence;
  unsigned assinatura;
  long long simkl;
  int numero;
  unsigned visto;
  char imdb[24];
  SimklProx r;
} Salvo;

static pthread_mutex_t trava = PTHREAD_MUTEX_INITIALIZER;
static Salvo *salvos;
static int nSalvos, carregado;
static unsigned usada;   // signature of the last answer given: its pictures are the ones in use
static unsigned epoca;   // goes up when they are forgotten: a lookup on its way saves nothing
static SimklProxListas listas;

void simklprox_listas(const SimklProxListas *l) {
  pthread_mutex_lock(&trava);
  listas = *l;
  pthread_mutex_unlock(&trava);
}

// The title is last and may hold anything but a line break.
static void carregar(void) {
  char *buf, *p, *fim;
  if (carregado) return;
  if (!(salvos = calloc(MAX, sizeof *salvos))) return;
  carregado = 1;
  if (!(buf = dados_ler(ARQ))) return;
  if (sscanf(buf, CAB "%x", &usada) == 1 && (p = strchr(buf, '\n')))
    for (p++; *p && nSalvos < MAX && (fim = strchr(p, '\n')); p = fim + 1) {
      Salvo s = {0};
      int k = 0;
      *fim = 0;
      if (sscanf(p, "%lld %x %lld %d %x %d %d %d %23s %25s %299s %n", &s.vence, &s.assinatura, &s.simkl, &s.numero, &s.visto,
                 &s.r.t, &s.r.e, &s.r.absoluto, s.imdb, s.r.data, s.r.foto, &k) != 11 || !k) continue;
      if (!strcmp(s.r.foto, "-")) s.r.foto[0] = 0;
      if (!strcmp(s.r.data, "-")) s.r.data[0] = 0;
      snprintf(s.r.titulo, sizeof s.r.titulo, "%s", p + k);
      salvos[nSalvos++] = s;
    }
  free(buf);
}

static void escrever(void) {
  size_t cap = strlen(CAB) + 10 + (size_t)nSalvos * 600, k = 0;
  char *buf = malloc(cap);
  if (!buf) return;
  k += (size_t)snprintf(buf, cap, CAB "%x\n", usada);
  for (int i = 0; i < nSalvos; i++) {
    const Salvo *s = &salvos[i];
    k += (size_t)snprintf(buf + k, cap - k, "%lld %x %lld %d %x %d %d %d %s %s %s %s\n", s->vence, s->assinatura, s->simkl, s->numero, s->visto,
                          s->r.t, s->r.e, s->r.absoluto, s->imdb, s->r.data[0] ? s->r.data : "-",
                          s->r.foto[0] ? s->r.foto : "-", s->r.titulo);
  }
  dados_gravar_leve(ARQ, buf);
  free(buf);
}

static Salvo *acharSalvo(const char *imdb, long long simkl, int numero, unsigned visto, unsigned assinatura) {
  for (int i = 0; i < nSalvos; i++)
    if (salvos[i].simkl == simkl && salvos[i].numero == numero && salvos[i].visto == visto && salvos[i].assinatura == assinatura && !strcmp(salvos[i].imdb, imdb)) return &salvos[i];
  return NULL;
}

// Lock held. Another add-on list or language: the pictures handed over are the
// other list's, and the same number may be another episode there. 1 = changed.
static int usar(unsigned assinatura) {
  if (usada == assinatura) return 0;
  usada = assinatura;
  arte_reserva_stills_esquecer();
  return 1;
}

static void guardar(const SimklProxPedido *p, unsigned assinatura, const SimklProx *r, long vale, unsigned daEpoca) {
  Salvo *s;
  pthread_mutex_lock(&trava);
  carregar();
  if (salvos && daEpoca == epoca) {
    usar(assinatura);
    s = acharSalvo(p->imdb, p->simkl, p->numero, p->visto, assinatura);
    if (!s && nSalvos < MAX) s = &salvos[nSalvos++];
    if (!s) { s = salvos; for (int i = 1; i < nSalvos; i++) if (salvos[i].vence < s->vence) s = &salvos[i]; }
    s->vence = (long long)time(NULL) + vale;
    s->assinatura = assinatura;
    s->simkl = p->simkl;
    s->numero = p->numero;
    s->visto = p->visto;
    snprintf(s->imdb, sizeof s->imdb, "%s", p->imdb);
    s->r = *r;
    for (char *c = s->r.titulo; *c; c++) if (*c == '\n' || *c == '\r') *c = ' ';
    for (char *c = s->r.data; *c; c++) if ((unsigned char)*c <= ' ') *c = 'T';
    // A space would break the line, and is not valid in an address.
    for (char *c = s->r.foto; *c; c++) if ((unsigned char)*c <= ' ') { s->r.foto[0] = 0; break; }
    escrever();
  }
  pthread_mutex_unlock(&trava);
}

// An answer kept elsewhere (simklnova.c) is on screen under these add-ons too.
static void emUsoAgora(unsigned assinatura, unsigned daEpoca) {
  pthread_mutex_lock(&trava);
  carregar();
  if (salvos && daEpoca == epoca && usar(assinatura)) escrever();
  pthread_mutex_unlock(&trava);
}

void simklprox_esquecer(void) {
  pthread_mutex_lock(&trava);
  epoca++;
  nSalvos = 0;
  usada = 0;
  dados_apagar(ARQ);
  dados_apagar(SIMKLNOVA_ARQ);
  arte_reserva_stills_esquecer();
  pthread_mutex_unlock(&trava);
}

// ---- both ------------------------------------------------------------------

// An id with a space, or longer than the field, would break its line.
static int idServe(const char *imdb) {
  return imdb && !strncmp(imdb, "tt", 2) && strlen(imdb) < sizeof ((Salvo *)0)->imdb && !strpbrk(imdb, " \t\r\n");
}

static SimklProxListas asListas(void) {
  SimklProxListas de;
  pthread_mutex_lock(&trava);
  de = listas;
  pthread_mutex_unlock(&trava);
  return de;
}

// 0 = none, 1 = ran out, 2 = holds.
static int lerSalvo(const char *imdb, long long simkl, int numero, unsigned visto, unsigned assinatura, SimklProx *r) {
  Salvo *s;
  int estado = 0;
  pthread_mutex_lock(&trava);
  carregar();
  if (salvos && (s = acharSalvo(imdb, simkl, numero, visto, assinatura))) {
    long long resta = s->vence - (long long)time(NULL);
    *r = s->r;
    estado = resta > 0 && resta <= VALE_COM ? 2 : 1;   // more than that: the clock went back
    if (estado == 2 && usar(assinatura)) escrever();
  }
  pthread_mutex_unlock(&trava);
  return estado;
}

void simklprox_fotos(void) {
  pthread_mutex_lock(&trava);
  carregar();
  for (int i = 0; salvos && i < nSalvos; i++)
    if (salvos[i].r.e > 0 && salvos[i].assinatura == usada)
      arte_reserva_still(salvos[i].imdb, salvos[i].r.t, salvos[i].r.e, salvos[i].r.foto, salvos[i].r.absoluto, salvos[i].r.data);
  pthread_mutex_unlock(&trava);
}

int simklprox_salvo(const char *imdb, long long simkl, int numero, unsigned visto, SimklProx *r) {
  SimklProxListas de = asListas();
  memset(r, 0, sizeof *r);
  if (!de.pagina || !idServe(imdb)) return 0;
  return lerSalvo(imdb, simkl, numero, visto, de.assinatura ? de.assinatura() : 0, r) == 2;
}

int simklprox_pronto(void) {
  SimklProxListas de = asListas();
  return de.pagina && (!de.esperar || de.esperar());
}

unsigned simklprox_assinatura(unsigned *emUso) {
  SimklProxListas de = asListas();
  if (emUso) {
    pthread_mutex_lock(&trava);
    carregar();
    *emUso = usada;
    pthread_mutex_unlock(&trava);
  }
  return de.assinatura ? de.assinatura() : 0;
}

unsigned simklprox_epoca(void) {
  pthread_mutex_lock(&trava);
  unsigned e = epoca;
  pthread_mutex_unlock(&trava);
  return e;
}

int simklprox_resolver(const SimklProxPedido *p, SimklProx *r) {
  return simklprox_resolver_se(p, r, NULL, NULL);
}

int simklprox_resolver_se(const SimklProxPedido *p, SimklProx *r, int (*vivo)(void *), void *ctx) {
  static const char *const fontes[] = { "add-on", "Nuvio", "Cinemeta" };
  SimklLista pag = {0}, ref[3] = {{0}};
  SimklProxListas de = asListas();
  SimklProx velho = {0};
  SimklepsFonte fonte = SIMKLEPS_ADDON;
  unsigned assinatura, falta = 0, pedidas = 0, daEpoca;
  int temVelho, firme = 0, ok = 0, faltou = 0;
  char *corpo, *daPagina, achado[40] = "title only";
  memset(r, 0, sizeof *r);
  if (!de.pagina || !idServe(p->imdb)) return 0;
  if (p->duvida) *p->duvida = 1;   // until the end is reached
  pthread_mutex_lock(&trava);
  daEpoca = epoca;
  pthread_mutex_unlock(&trava);
  if (vivo && !vivo(ctx)) return 0;
  if (de.esperar && !de.esperar()) {
    printf("[simkl] next of %s E%d: another profile was opened\n", p->imdb, p->numero);
    fflush(stdout);
    return 0;
  }
  assinatura = de.assinatura ? de.assinatura() : 0;
  temVelho = p->duvida ? 0 : lerSalvo(p->imdb, p->simkl, p->numero, p->visto, assinatura, &velho);
  if (temVelho == 2) { *r = velho; return r->e > 0; }   // saved under the add-ons now known

  if (vivo && !vivo(ctx)) return 0;
  daPagina = de.pagina(p->imdb, &fonte, &firme);
  simkllista_ler(daPagina, &pag);
  // No list, or maybe not the one the page ends up with: an answer that ran out
  // is the better guess, and no number better than another list's.
  if (!pag.n || !firme) {
    if (temVelho) *r = velho;
    printf("[simkl] next of %s E%d: %s%s\n", p->imdb, p->numero, pag.n ? "the add-ons or metadata settings changed" : "no episode list",
           temVelho ? ", keeping the saved answer" : "");
    fflush(stdout);
    simkllista_liberar(&pag);
    free(daPagina);
    return r->e > 0;
  }
  for (;;) {
    SimklepsLista l = { pag.l, pag.n }, n = { ref[SIMKLEPS_NUVIO].l, ref[SIMKLEPS_NUVIO].n },
                  c = { ref[SIMKLEPS_CINEMETA].l, ref[SIMKLEPS_CINEMETA].n };
    SimklepsFonte qual;
    ok = simklprox_escolher(p, fonte, &l, &n, &c, r, &falta);
    falta &= ~pedidas;
    if (!falta || !de.referencia) break;
    qual = falta & SIMKLEPS_FALTA_NUVIO ? SIMKLEPS_NUVIO : SIMKLEPS_CINEMETA;
    pedidas |= qual == SIMKLEPS_NUVIO ? SIMKLEPS_FALTA_NUVIO : SIMKLEPS_FALTA_CINEMETA;
    if (vivo && !vivo(ctx)) break;
    corpo = de.referencia(p->imdb, qual);
    simkllista_ler(corpo, &ref[qual]);
    free(corpo);
    if (!ref[qual].n) faltou = 1;
  }
  if (ok) {
    for (int i = 0; i < pag.n; i++) if (pag.l[i].t == r->t && pag.l[i].e == r->e) r->absoluto = i + 1;
    simkllista_foto(daPagina, r->t, r->e, r->foto, sizeof r->foto);
  }
  free(daPagina);
  if (ok) snprintf(achado, sizeof achado, "is S%dE%d", r->t, r->e);
  if (ok || !p->duvida) printf("[simkl] next of %s E%d: %s (list: %s, %d rows%s)\n", p->imdb, p->numero, achado, fontes[fonte], pag.n, firme < 2 ? ", a source did not answer" : "");
  fflush(stdout);
  // The profile or the add-ons may have changed meanwhile: maybe half of each.
  if ((vivo && !vivo(ctx)) || (de.assinatura && de.assinatura() != assinatura)) { memset(r, 0, sizeof *r); ok = 0; }
  else if (p->duvida) {
    *p->duvida = faltou || firme < 2;
    if (ok) emUsoAgora(assinatura, daEpoca);
  }
  else guardar(p, assinatura, r, faltou || firme < 2 ? VALE_DUVIDA : ok && !porEstrear(r->data) ? VALE_COM : VALE_SEM, daEpoca);
  simkllista_liberar(&pag);
  for (int i = 0; i < 3; i++) simkllista_liberar(&ref[i]);
  return ok;
}
