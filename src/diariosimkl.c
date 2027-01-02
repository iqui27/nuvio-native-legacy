// O SIMKL COMO FONTE DO DIARIO (diariosimkl.h).
#include "diariosimkl.h"
#include "diarionomes.h"
#include "dados.h"
#include "js.h"
#include "nuvem.h"
#include "perfis.h"
#include "rede.h"
#include "simklauth.h"
#include <limits.h>
#include <pthread.h>
#include <stdatomic.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define SMK_API       "https://api.simkl.com"
#define VOLTA_S       (6 * 3600)
#define ERRO_VOLTA_S  (5 * 60)
#define LOTE_SIMKL    8192

// Valor da chave `chave` na PROFUNDIDADE 1 do primeiro objeto de [ini, fim).
static int valorRaiz(const char *ini, const char *fim, const char *chave,
                     const char **vi, const char **vf) {
  const char *p = ini;
  size_t n = strlen(chave);
  int prof = 0;
  if (!p) return 0;
  if (!fim) fim = p + strlen(p);
  while (p < fim && *p != '{') p++;
  for (; p < fim && *p; p++) {
    if (*p == '"') {
      const char *a = p + 1, *q = a;
      while (q < fim && *q && *q != '"') q += (*q == '\\' && q[1]) ? 2 : 1;
      if (prof == 1 && (size_t)(q - a) == n && !strncmp(a, chave, n)) {
        const char *v = q + 1;
        while (v < fim && (unsigned char)*v <= ' ') v++;
        if (v < fim && *v == ':') {
          for (v++; v < fim && (unsigned char)*v <= ' '; v++) ;
          *vi = v;
          if (*v == '{' || *v == '[') *vf = js_fim(v);
          else if (*v == '"') {
            const char *r = v + 1;
            while (r < fim && *r && *r != '"') r += (*r == '\\' && r[1]) ? 2 : 1;
            *vf = r < fim ? r + 1 : fim;
          } else {
            const char *r = v;
            while (r < fim && *r != ',' && *r != '}' && *r != ']') r++;
            *vf = r;
          }
          return *vf > *vi;
        }
      }
      if (q >= fim || !*q) break;
      p = q;
      continue;
    }
    if (*p == '{' || *p == '[') prof++;
    else if ((*p == '}' || *p == ']') && --prof == 0) break;
  }
  return 0;
}

static int objetoRaiz(const char *ini, const char *fim, const char *chave,
                      const char **oi, const char **of) {
  return valorRaiz(ini, fim, chave, oi, of) && **oi == '{';
}

static void idsDe(const char *o, const char *fo, char *imdb, size_t n, int *tmdb) {
  const char *ii, *ifim;
  imdb[0] = 0;
  *tmdb = 0;
  if (!objetoRaiz(o, fo, "ids", &ii, &ifim)) return;
  js_texto(ii, ifim, "imdb", imdb, n);
  *tmdb = js_int(ii, ifim, "tmdb", 0);
}

static void nomeDe(const char *o, const char *fo, const char *imdb, char tipo) {
  char t[160];
  if (imdb[0] && js_texto_raiz_em(o, fo, "title", t, sizeof t) && t[0])
    diario_nome_definir_tipo(imdb, tipo, t, js_int(o, fo, "year", 0), NULL);
}

static int objetoJsonValido(const char *json, const char **iniOut, const char **fimOut) {
  const char *p = json, *fim, *q, *ev, *evf;
  if (!p) return 0;
  while (*p && (unsigned char)*p <= ' ') p++;
  if (*p != '{') return 0;
  fim = js_fim(p);
  if (!fim || fim <= p + 1 || fim[-1] != '}') return 0;
  for (q = fim; *q && (unsigned char)*q <= ' '; q++) ;
  if (*q || valorRaiz(p, fim, "error", &ev, &evf)) return 0;
  *iniOut = p;
  *fimOut = fim;
  return 1;
}

static int corpoVazio(const char *r) {
  const char *p = r;
  while (p && *p && (unsigned char)*p <= ' ') p++;
  if (!p || !*p) return 0;
  if (!strncmp(p, "null", 4)) p += 4;
  else if (*p == '[' || *p == '{') {
    const char *q = p + 1;
    while (*q && (unsigned char)*q <= ' ') q++;
    if ((*p == '[' && *q != ']') || (*p == '{' && *q != '}')) return 0;
    p = q + 1;
  } else return 0;
  while (*p && (unsigned char)*p <= ' ') p++;
  return !*p;
}

static void lerLista(const char *doc, const char *docFim, const char *lista, int filme,
                     DiarioEntrada *v, int max, int *n, long long *maisNovo) {
  const char *arr, *arrf, *p;
  if (*n >= max) return;
  if (!valorRaiz(doc, docFim, lista, &arr, &arrf) || *arr != '[' || !arrf || arrf > docFim) return;
  for (p = arr + 1; p < arrf && *n < max; ) {
    const char *f, *oi, *of;
    char imdb[24], quando[48];
    int tmdb;
    while (p < arrf && ((unsigned char)*p <= ' ' || *p == ',')) p++;
    if (p >= arrf || *p != '{') break;
    f = js_fim(p);
    if (!f || f <= p || f > arrf) break;
    if (filme) {
      if (!objetoRaiz(p, f, "movie", &oi, &of)) { p = f; continue; }
    } else {
      if (!objetoRaiz(p, f, "show", &oi, &of) &&
          (strcmp(lista, "anime") != 0 || !objetoRaiz(p, f, "anime", &oi, &of))) {
        p = f; continue;
      }
    }
    idsDe(oi, of, imdb, sizeof imdb, &tmdb);
    if (!imdb[0]) { p = f; continue; }
    nomeDe(oi, of, imdb, filme ? DIARIO_FILME : DIARIO_SERIE);
    if (filme) {
      long long q;
      DiarioEntrada *d;
      quando[0] = 0;
      if (!js_texto_raiz_em(p, f, "last_watched_at", quando, sizeof quando))
        js_texto_raiz_em(p, f, "watched_at", quando, sizeof quando);
      q = js_ms_iso(quando) / 1000;
      if (q > 0) {
        d = &v[*n];
        memset(d, 0, sizeof *d);
        snprintf(d->id, sizeof d->id, "%s", imdb);
        d->tipo = DIARIO_FILME;
        d->origem = DIARIO_ORIG_SIMKL;
        d->hora = -1;
        d->tmdb = tmdb > 0 ? tmdb : 0;
        d->quando = q;
        if (maisNovo && q > *maisNovo) *maisNovo = q;
        (*n)++;
      }
    } else {
      const char *sv, *svf, *s;
      if (valorRaiz(p, f, "seasons", &sv, &svf) && *sv == '[' && svf && svf <= f) {
        for (s = sv + 1; s < svf && *n < max; ) {
          const char *sf, *ev, *evf, *ep;
          int t;
          while (s < svf && ((unsigned char)*s <= ' ' || *s == ',')) s++;
          if (s >= svf || *s != '{') break;
          sf = js_fim(s);
          if (!sf || sf <= s || sf > svf) break;
          t = js_int(s, sf, "number", 0);
          // DiarioEntrada usa short. Não deixe uma temporada inválida virar outra.
          if (t < 0 || t > SHRT_MAX) { s = sf; continue; }
          if (valorRaiz(s, sf, "episodes", &ev, &evf) && *ev == '[' && evf && evf <= sf) {
            for (ep = ev + 1; ep < evf && *n < max; ) {
              const char *ef;
              int episodio;
              long long q;
              DiarioEntrada *d;
              while (ep < evf && ((unsigned char)*ep <= ' ' || *ep == ',')) ep++;
              if (ep >= evf || *ep != '{') break;
              ef = js_fim(ep);
              if (!ef || ef <= ep || ef > evf) break;
              quando[0] = 0;
              js_texto_raiz_em(ep, ef, "watched_at", quando, sizeof quando);
              q = js_ms_iso(quando) / 1000;
              episodio = js_int(ep, ef, "number", 0);
              if (q > 0 && episodio >= 0 && episodio <= SHRT_MAX) {
                d = &v[*n];
                memset(d, 0, sizeof *d);
                snprintf(d->id, sizeof d->id, "%s", imdb);
                d->tipo = DIARIO_SERIE;
                d->origem = DIARIO_ORIG_SIMKL;
                d->hora = -1;
                d->temporada = (short)t;
                d->episodio = (short)episodio;
                d->quando = q;
                if (maisNovo && q > *maisNovo) *maisNovo = q;
                (*n)++;
              }
              ep = ef;
            }
          }
          s = sf;
        }
      }
    }
    p = f;
  }
}

int diariosimkl_ler_vistos(const char *json, DiarioEntrada *v, int max, long long *maisNovo) {
  const char *doc, *docFim;
  int n = 0;
  if (maisNovo) *maisNovo = 0;
  if (!v || max <= 0 || !objetoJsonValido(json, &doc, &docFim)) return 0;
  lerLista(doc, docFim, "movies", 1, v, max, &n, maisNovo);
  lerLista(doc, docFim, "shows", 0, v, max, &n, maisNovo);
  lerLista(doc, docFim, "anime", 0, v, max, &n, maisNovo);
  return n;
}

// ------------------------------------------------------------------ fio

static _Atomic int vivo;
static _Atomic int erroPendente, erroPerfil, forcarPendente;
static _Atomic unsigned erroDono, forcarDono;
static pthread_mutex_t passoTrava = PTHREAD_MUTEX_INITIALIZER;
static long long proxima[CONTA_PERFIL_MAX + 1];
static long long arranque;
static unsigned donoUlt;
static unsigned long long credUlt;

typedef struct {
  int perfil;
  unsigned dono;
  unsigned long long cred;
  long long cursor;
  char tk[400];
} Volta;

static long long lerCursor(int p, unsigned hash) {
  char n[48], *b;
  long long c = 0;
  snprintf(n, sizeof n, "diario-simkl-%08x-p%d.txt", hash, p);
  b = dados_ler(n);
  if (b) { c = atoll(b); free(b); }
  return c;
}

static int baixarEPorTipo(Volta *vt, const char *const *cab, const char *cid,
                          const char *app, const char *desdeQ, const char *caminho,
                          DiarioEntrada *v, long long *novo, int *total, int *erroRede,
                          int *falhaDestino) {
  char url[720], *c;
  const char *doc, *docFim;
  int st = 0, n;
  long long mais = 0;
  snprintf(url, sizeof url,
           "%s%s?client_id=%s&app-name=%s&app-version=1.0.1&extended=full&episode_watched_at=yes%s",
           SMK_API, caminho, cid, app, desdeQ);
  c = rede_baixar_st(url, 45, cab, &st);
  if (vt->dono != diario_dono_geracao() || vt->cred != simklauth_credencial_copiar(NULL, 0)) {
    free(c);
    return 0;
  }
  if (!c || st < 200 || st >= 300) {
    *erroRede = 1;
    free(c);
    return 1;
  }
  if (!corpoVazio(c)) {
    if (!objetoJsonValido(c, &doc, &docFim)) {
      *erroRede = 1;
      free(c);
      return 1;
    }
    n = diariosimkl_ler_vistos(c, v, LOTE_SIMKL, &mais);
    if (n > 0) {
      int r = diario_adicionar_lote_se_dono(vt->perfil, v, n, vt->dono);
      if (r < 0) *falhaDestino = 1;
      else *total += r;
    }
    if (mais > *novo) *novo = mais;
  }
  free(c);
  return 1;
}

static void *fio(void *u) {
  Volta *vt = u;
  const char *cab[3];
  char aut[440], cid[200], app[120], desdeQ[160], url[720];
  DiarioEntrada *v = calloc(LOTE_SIMKL, sizeof *v);
  long long novo = vt->cursor, mais = 0;
  int n, total = 0, erroRede = 0, falhaDestino = 0, st = 0;
  char *c = NULL;
  const char *doc, *docFim;
  aut[0] = 0;
  if (vt->dono != diario_dono_geracao() || vt->cred != simklauth_credencial_copiar(NULL, 0)) goto fim;
  if (!v || !vt->tk[0] || !nuvem_simkl_cliente()[0]) { erroRede = 1; goto fim; }

  nuvem_url_escapar(nuvem_simkl_cliente(), cid, sizeof cid);
  nuvem_url_escapar(nuvem_simkl_app()[0] ? nuvem_simkl_app() : "nuvio", app, sizeof app);
  desdeQ[0] = 0;
  if (vt->cursor > 0) {
    time_t t = (time_t)(vt->cursor + 1);
    struct tm tmv;
    char iso[40], esc[96];
    gmtime_r(&t, &tmv);
    strftime(iso, sizeof iso, "%Y-%m-%dT%H:%M:%SZ", &tmv);
    nuvem_url_escapar(iso, esc, sizeof esc);
    snprintf(desdeQ, sizeof desdeQ, "&date_from=%s", esc);
  }
  snprintf(aut, sizeof aut, "Authorization: Bearer %s", vt->tk);
  cab[0] = aut;
  cab[1] = "Accept: application/json";
  cab[2] = NULL;

  snprintf(url, sizeof url,
           "%s/sync/all-items/all/completed?client_id=%s&app-name=%s&app-version=1.0.1&extended=full&episode_watched_at=yes%s",
           SMK_API, cid, app, desdeQ);
  c = rede_baixar_st(url, 45, cab, &st);
  if (vt->dono != diario_dono_geracao() || vt->cred != simklauth_credencial_copiar(NULL, 0)) {
    free(c); goto fim;
  }
  if (st == 400 && c && strstr(c, "max_items")) {
    static const char *const tipos[3] = {
      "/sync/all-items/movies/completed",
      "/sync/all-items/shows/completed",
      "/sync/all-items/anime/completed"
    };
    int k;
    free(c); c = NULL;
    for (k = 0; k < 3; k++) {
      if (!baixarEPorTipo(vt, cab, cid, app, desdeQ, tipos[k], v, &novo, &total, &erroRede,
                          &falhaDestino)) goto fim;
      if (erroRede) break;
    }
  } else if (!c || st < 200 || st >= 300) {
    erroRede = 1;
    free(c);
  } else {
    if (!corpoVazio(c)) {
      if (!objetoJsonValido(c, &doc, &docFim)) erroRede = 1;
      else {
        n = diariosimkl_ler_vistos(c, v, LOTE_SIMKL, &mais);
        if (n > 0) {
          int r = diario_adicionar_lote_se_dono(vt->perfil, v, n, vt->dono);
          if (r < 0) falhaDestino = 1;
          else total += r;
        }
        if (mais > novo) novo = mais;
      }
    }
    free(c);
  }
  if (vt->dono != diario_dono_geracao() || vt->cred != simklauth_credencial_copiar(NULL, 0)) goto fim;
  // Igual ao Trakt: cursor so avanca quando a rede completou e todos os
  // lotes foram aceitos. Item recusado por destino cheio/incerto precisa ser
  // relido na proxima volta, nao pulado para sempre.
  if (!erroRede && !falhaDestino) {
    if (novo > vt->cursor) diario_simkl_cursor(vt->perfil, novo, vt->dono);
    else if (!vt->cursor) diario_simkl_cursor(vt->perfil, (long long)time(NULL) - 86400, vt->dono);
  }
  printf("[diariosimkl] perfil %d: %d novas%s%s\n", vt->perfil, total,
         erroRede ? " (erro rede)" : "", falhaDestino ? " (destino cheio/incerto)" : "");
  fflush(stdout);
fim:
  if ((erroRede || falhaDestino) && vt->dono == diario_dono_geracao()) {
    atomic_store(&erroPerfil, vt->perfil);
    atomic_store(&erroDono, vt->dono);
    atomic_store(&erroPendente, 1);
  }
  memset(aut, 0, sizeof aut);
  memset(vt->tk, 0, sizeof vt->tk);
  free(v);
  free(vt);
  atomic_store(&vivo, 0);
  return NULL;
}

void diariosimkl_passo(void) {
  long long agora;
  int p, z = 0, forcar = 0;
  unsigned d = diario_dono_geracao();
  unsigned long long cred;
  char tk[400];
  pthread_t t;
  Volta *vt;
  cred = simklauth_credencial_copiar(tk, sizeof tk);
  pthread_mutex_lock(&passoTrava);
  if (d != donoUlt) {
    donoUlt = d;
    credUlt = cred;
    memset(proxima, 0, sizeof proxima);
    atomic_store(&erroPendente, 0);
    if (atomic_load(&forcarDono) != d) atomic_store(&forcarPendente, 0);
  } else if (cred != credUlt) {
    credUlt = cred;
    p = perfis_ativo();
    if (p >= 1 && p <= CONTA_PERFIL_MAX) proxima[p] = 0;
  }
  if (!tk[0] || !nuvem_simkl_cliente()[0]) {
    atomic_store(&forcarPendente, 0);
    memset(tk, 0, sizeof tk);
    pthread_mutex_unlock(&passoTrava);
    return;
  }
  if (atomic_load(&vivo)) {
    memset(tk, 0, sizeof tk);
    pthread_mutex_unlock(&passoTrava);
    return;
  }
  if (atomic_exchange(&erroPendente, 0)) {
    int ep = atomic_load(&erroPerfil);
    unsigned ed = atomic_load(&erroDono);
    if (ed == d && ep >= 1 && ep <= CONTA_PERFIL_MAX)
      proxima[ep] = (long long)time(NULL) + ERRO_VOLTA_S;
  }
  p = perfis_ativo();
  if (p < 1 || p > CONTA_PERFIL_MAX) {
    memset(tk, 0, sizeof tk);
    pthread_mutex_unlock(&passoTrava);
    return;
  }
  agora = (long long)time(NULL);
  if (!arranque) arranque = agora;
  forcar = atomic_exchange(&forcarPendente, 0);
  if (!forcar && (agora - arranque < 90 || agora < proxima[p])) {
    memset(tk, 0, sizeof tk);
    pthread_mutex_unlock(&passoTrava);
    return;
  }
  vt = calloc(1, sizeof *vt);
  if (!vt) {
    memset(tk, 0, sizeof tk);
    pthread_mutex_unlock(&passoTrava);
    return;
  }
  vt->perfil = p;
  vt->dono = d;
  vt->cred = cred;
  vt->cursor = lerCursor(p, diario_dono_hash());
  snprintf(vt->tk, sizeof vt->tk, "%s", tk);
  memset(tk, 0, sizeof tk);
  if (!atomic_compare_exchange_strong(&vivo, &z, 1)) {
    memset(vt->tk, 0, sizeof vt->tk);
    free(vt);
    pthread_mutex_unlock(&passoTrava);
    return;
  }
  proxima[p] = agora + VOLTA_S;
  pthread_mutex_unlock(&passoTrava);
  if (pthread_create(&t, NULL, fio, vt)) {
    pthread_mutex_lock(&passoTrava);
    if (donoUlt == d) proxima[p] = agora + ERRO_VOLTA_S;
    pthread_mutex_unlock(&passoTrava);
    atomic_store(&vivo, 0);
    memset(vt->tk, 0, sizeof vt->tk);
    free(vt);
    return;
  }
  pthread_detach(t);
}

void diariosimkl_forcar(void) {
  atomic_store(&forcarDono, diario_dono_geracao());
  atomic_store(&forcarPendente, 1);
  diariosimkl_passo();
}
