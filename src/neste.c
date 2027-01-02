#include "neste.h"
#include "rede.h"
#include "js.h"
#include "idbase.h"
#include <errno.h>
#include "descoberta.h"
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define TAB 6

typedef struct { char chave[48]; int estado; long quando; NesteElenco el; } Entrada;
static Entrada tab[TAB];
static int nTab, prox;
static pthread_mutex_t mtx = PTHREAD_MUTEX_INITIALIZER;

static Entrada *achar(const char *chave) {
  for (int i = 0; i < nTab; i++) if (!strcmp(tab[i].chave, chave)) return &tab[i];
  return NULL;
}
static Entrada *reservar(const char *chave) {
  Entrada *e = achar(chave);
  if (e) return e;
  if (nTab < TAB) e = &tab[nTab++];
  else { e = &tab[prox]; prox = (prox + 1) % TAB; }
  memset(e, 0, sizeof *e);
  snprintf(e->chave, sizeof e->chave, "%s", chave);
  return e;
}

static int lerLista(const char *json, const char *campo, NestePessoa *v, int max) {
  int n = 0;
  for (const char *p = js_array(json, NULL, campo); p && n < max; p = js_prox(js_fim(p))) {
    const char *f = js_fim(p);
    char foto[96] = "";
    if (!f) break;
    memset(&v[n], 0, sizeof v[n]);
    v[n].tmdb = (long)js_num(p, f, "id", 0);
    js_texto(p, f, "name", v[n].nome, sizeof v[n].nome);
    js_texto(p, f, "character", v[n].personagem, sizeof v[n].personagem);
    js_texto(p, f, "profile_path", foto, sizeof foto);
    if (foto[0] == '/') snprintf(v[n].foto, sizeof v[n].foto, "https://image.tmdb.org/t/p/w185%s", foto);
    if (v[n].nome[0]) n++;
  }
  return n;
}
int neste_interpretar(const char *json, NesteElenco *out) {
  memset(out, 0, sizeof *out);
  if (!json) return 0;
  out->n = lerLista(json, "guest_stars", out->p, NESTE_MAX);
  out->nf = lerLista(json, "cast", out->f, NESTE_FIXO_MAX);
  return out->n;
}

// Continuar assistindo pode trazer o sufixo :T:E. O player informa
// o episodio em reproducao separadamente, inclusive depois de avancar.
static int serieValida(const char *id) {
  if (!id) return 0;
  size_t prefixo = idbase_e_imdb(id) ? 2 : !strncmp(id, "tmdb:t", 6) ? 6 : 0;
  size_t n = idbase_len(id);
  return prefixo && n > prefixo && n < 24 &&
         strspn(id + prefixo, "0123456789") == n - prefixo &&
         (!id[n] || idbase_sufixo_ep(id + n, 0));
}

static void chaveDe(char *dst, unsigned tam, const char *imdb, int t, int e) {
  snprintf(dst, tam, "%.*s:%d:%d", (int)idbase_len(imdb), imdb, t, e);
}

typedef struct { char imdb[24]; int t, e; } Pedido;

static void *buscar(void *arg) {
  Pedido pd = *(Pedido *)arg;
  char url[300], chave[48];
  const char *key = desc_chave_tmdb();
  char *corpo;
  NesteElenco el;
  int achou = 0, ok = 0;
  Entrada *e;
  free(arg);
  el.n = el.nf = 0;
  if (key && key[0]) {
    long id = 0;
    if (idbase_e_imdb(pd.imdb)) {
      snprintf(url, sizeof url,
               "https://api.themoviedb.org/3/find/%s?api_key=%s&external_source=imdb_id", pd.imdb, key);
      corpo = rede_baixar(url, 10);
      if (corpo) {
        const char *v = js_array(corpo, NULL, "tv_results");
        ok = 1;
        if (v) id = (long)js_num(v, js_fim(v), "id", 0.0);
        free(corpo);
      }
    } else {
      errno = 0;
      id = strtol(pd.imdb + 6, NULL, 10);
      if (errno == ERANGE) id = 0;
    }
    if (id > 0) {
      snprintf(url, sizeof url,
               "https://api.themoviedb.org/3/tv/%ld/season/%d/episode/%d/credits?api_key=%s&language=%s",
               id, pd.t, pd.e, key, desc_tmdb_idioma());
      corpo = rede_baixar(url, 10);
      ok = corpo != NULL;
      if (corpo) {
        neste_interpretar(corpo, &el);
        achou = el.n + el.nf;
        free(corpo);
      }
    }
  }
  chaveDe(chave, sizeof chave, pd.imdb, pd.t, pd.e);
  pthread_mutex_lock(&mtx);
  e = reservar(chave);
  e->quando = (long)time(NULL);
  if (achou) { e->el = el; e->estado = NESTE_PRONTO; }
  else e->estado = ok ? NESTE_VAZIO : NESTE_ERRO;
  pthread_mutex_unlock(&mtx);
  return NULL;
}

void neste_pedir(const char *imdb, int temp, int ep) {
  char chave[48];
  Entrada *e;
  Pedido *pd;
  pthread_t f;
  if (!serieValida(imdb) || temp < 0 || ep <= 0) return;
  chaveDe(chave, sizeof chave, imdb, temp, ep);
  pthread_mutex_lock(&mtx);
  e = reservar(chave);
  if (e->estado == NESTE_CARREGANDO || e->estado == NESTE_PRONTO || e->estado == NESTE_VAZIO ||
      (e->estado == NESTE_ERRO && (long)time(NULL) - e->quando < 60)) {
    pthread_mutex_unlock(&mtx);
    return;
  }
  e->estado = NESTE_CARREGANDO;
  pthread_mutex_unlock(&mtx);
  pd = calloc(1, sizeof *pd);
  if (!pd) {
    pthread_mutex_lock(&mtx);
    e = achar(chave);
    if (e && e->estado == NESTE_CARREGANDO) e->estado = NESTE_NADA;
    pthread_mutex_unlock(&mtx);
    return;
  }
  idbase_copiar(imdb, pd->imdb, sizeof pd->imdb);
  pd->t = temp; pd->e = ep;
  if (pthread_create(&f, NULL, buscar, pd) == 0) pthread_detach(f);
  else {
    free(pd);
    pthread_mutex_lock(&mtx);
    e = achar(chave);
    if (e && e->estado == NESTE_CARREGANDO) e->estado = NESTE_ERRO;
    pthread_mutex_unlock(&mtx);
  }
}

NesteEstado neste_estado(const char *imdb, int temp, int ep, NesteElenco *out) {
  char chave[48];
  Entrada *e;
  NesteEstado r = NESTE_NADA;
  if (!serieValida(imdb) || temp < 0 || ep <= 0) return r;
  chaveDe(chave, sizeof chave, imdb, temp, ep);
  pthread_mutex_lock(&mtx);
  e = achar(chave);
  if (e) { r = (NesteEstado)e->estado; if (out && r == NESTE_PRONTO) *out = e->el; }
  pthread_mutex_unlock(&mtx);
  return r;
}

#ifdef NV_SHOT_HOOKS
void neste_shot(const char *imdb, int temp, int ep, const NesteElenco *el) {
  char chave[48];
  Entrada *e;
  chaveDe(chave, sizeof chave, imdb, temp, ep);
  pthread_mutex_lock(&mtx);
  e = reservar(chave);
  e->estado = NESTE_PRONTO;
  e->el = *el;
  pthread_mutex_unlock(&mtx);
}
#endif
