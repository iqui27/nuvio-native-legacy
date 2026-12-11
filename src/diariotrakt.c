// O TRAKT COMO FONTE DO DIARIO (diariotrakt.h).
#include "diariotrakt.h"
#include "farolsinal.h"
#include "js.h"
#include "perfis.h"
#include "perfisessao.h"
#include "rede.h"
#include "trakt.h"
#include "dados.h"
#include <pthread.h>
#include <stdatomic.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

extern __attribute__((weak)) int farolsinal_importacao_pode(
    int perfil, FarolNotaOrigem origem, unsigned long long contaSig,
    char *cursorOut, size_t cursorCap, int *completoOut);
extern __attribute__((weak)) int farolsinal_importar_notas(
    int perfil, uint64_t sessao, const FarolNotaSync *itens, int n);
extern __attribute__((weak)) int farolsinal_importacao_marcar(
    int perfil, uint64_t sessao, FarolNotaOrigem origem,
    unsigned long long contaSig, const char *cursor, int completo);
extern __attribute__((weak)) void farol_gosto_atualizado_fundo(void);

#define VOLTA_S       (6 * 3600)
#define ERRO_VOLTA_S  (5 * 60)
#define PAGINAS_MAX   20
#define LOTE_TRAKT    4096

// Bloco "<nome>":{...} DENTRO de [p, f). NULL se nao ha.
static const char *bloco(const char *p, const char *f, const char *nome, const char **fim) {
  char k[24];
  const char *b, *a;
  snprintf(k, sizeof k, "\"%s\"", nome);
  b = strstr(p, k);
  if (!b || b >= f) return NULL;
  a = strchr(b + strlen(k), '{');
  if (!a || a >= f) return NULL;
  *fim = js_fim(a);
  return *fim ? a : NULL;
}

static void idsDe(const char *o, const char *fo, char *imdb, size_t n, int *tmdb) {
  const char *fi, *ids = bloco(o, fo, "ids", &fi);
  imdb[0] = 0; *tmdb = 0;
  if (!ids) return;
  js_texto(ids, fi, "imdb", imdb, n);
  *tmdb = (int)js_num(ids, fi, "tmdb", 0);
}

static void nomeDe(const char *o, const char *fo, const char *imdb) {
  char t[160];
  if (imdb[0] && js_texto(o, fo, "title", t, sizeof t) && t[0])
    diario_nome_definir(imdb, t, (int)js_num(o, fo, "year", 0), NULL);
}

static int lerHistorico(const char *json, DiarioEntrada *v, int max, long long *maisNovo, int *brutos) {
  const char *p = json ? js_raiz_array(json) : NULL;
  int n = 0, raw = 0;
  if (maisNovo) *maisNovo = 0;
  for (; p && *p == '{' && n < max; p = js_prox(js_fim(p))) {
    const char *f = js_fim(p), *o, *fo, *ep, *fe;
    char quando[40], imdb[24];
    int tmdb;
    DiarioEntrada *d = &v[n];
    if (!f) break;
    raw++;
    memset(d, 0, sizeof *d);
    if (!js_texto(p, f, "watched_at", quando, sizeof quando)) continue;
    d->quando = js_ms_iso(quando) / 1000;
    if (d->quando <= 0) continue;
    ep = bloco(p, f, "episode", &fe);
    if (ep) {
      o = bloco(p, f, "show", &fo);
      if (!o) continue;
      d->temporada = (short)js_num(ep, fe, "season", 0);
      d->episodio = (short)js_num(ep, fe, "number", 0);
      d->tipo = DIARIO_SERIE;
    } else {
      o = bloco(p, f, "movie", &fo);
      if (!o) continue;
      d->tipo = DIARIO_FILME;
    }
    idsDe(o, fo, imdb, sizeof imdb, &tmdb);
    if (!imdb[0]) continue;                 // o app inteiro fala imdb
    snprintf(d->id, sizeof d->id, "%s", imdb);
    d->tmdb = d->tipo == DIARIO_FILME ? tmdb : 0;   // tmdb da serie nao e o do filme
    d->origem = DIARIO_ORIG_TRAKT;
    d->hora = -1;
    nomeDe(o, fo, imdb);
    if (maisNovo && d->quando > *maisNovo) *maisNovo = d->quando;
    n++;
  }
  if (brutos) *brutos = raw;
  return n;
}

int diariotrakt_ler_historico(const char *json, DiarioEntrada *v, int max, long long *maisNovo) {
  return lerHistorico(json, v, max, maisNovo, NULL);
}

int diariotrakt_ler_vistos(const char *json, int series, DiarioEntrada *v, int max) {
  const char *p = json ? js_raiz_array(json) : NULL;
  int n = 0;
  for (; p && *p == '{' && n < max; p = js_prox(js_fim(p))) {
    const char *f = js_fim(p), *o, *fo;
    char imdb[24], quando[40];
    int tmdb;
    if (!f) break;
    o = bloco(p, f, series ? "show" : "movie", &fo);
    if (!o) continue;
    idsDe(o, fo, imdb, sizeof imdb, &tmdb);
    if (!imdb[0]) continue;
    nomeDe(o, fo, imdb);
    if (!series) {
      DiarioEntrada *d = &v[n];
      if (!js_texto(p, f, "last_watched_at", quando, sizeof quando)) continue;
      memset(d, 0, sizeof *d);
      snprintf(d->id, sizeof d->id, "%s", imdb);
      d->tipo = DIARIO_FILME; d->tmdb = tmdb; d->origem = DIARIO_ORIG_TRAKT; d->hora = -1;
      d->quando = js_ms_iso(quando) / 1000;
      if (d->quando > 0) n++;
    } else {
      const char *temps = js_array(p, f, "seasons"), *s;
      for (s = temps; s && *s == '{' && n < max; s = js_prox(js_fim(s))) {
        const char *fs = js_fim(s), *eps, *e;
        int t;
        if (!fs) break;
        t = (int)js_num(s, fs, "number", 0);
        eps = js_array(s, fs, "episodes");
        for (e = eps; e && *e == '{' && n < max; e = js_prox(js_fim(e))) {
          const char *fe = js_fim(e);
          DiarioEntrada *d = &v[n];
          if (!fe) break;
          if (!js_texto(e, fe, "last_watched_at", quando, sizeof quando)) continue;
          memset(d, 0, sizeof *d);
          snprintf(d->id, sizeof d->id, "%s", imdb);
          d->tipo = DIARIO_SERIE; d->origem = DIARIO_ORIG_TRAKT; d->hora = -1;
          d->temporada = (short)t; d->episodio = (short)js_num(e, fe, "number", 0);
          d->quando = js_ms_iso(quando) / 1000;
          if (d->quando > 0) n++;
        }
      }
    }
  }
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

static unsigned long long traktContaSig(const char *aut) {
  unsigned long long h = 1469598103934665603ULL;
  if (!aut || !aut[0]) return 0;
  for (const unsigned char *p = (const unsigned char *)aut; *p; p++) {
    h ^= *p;
    h *= 1099511628211ULL;
  }
  return h ? h : 1ULL;
}

static int traktLerNotasArray(const char *json, FarolNotaSync **out, int *outN,
                              char *maxIso, size_t maxIsoCap) {
  const char *q = json, *arrEnd, *p;
  FarolNotaSync *v = NULL;
  int n = 0, cap = 0;
  long long agora = (long long)time(NULL);
  *out = NULL; *outN = 0;
  if (maxIso && maxIsoCap) maxIso[0] = 0;
  if (!q) return 0;
  while (*q && (unsigned char)*q <= ' ') q++;
  if (*q != '[') return 0;
  arrEnd = js_fim(q);
  if (!arrEnd || arrEnd[-1] != ']') return 0;
  {
    const char *tail = arrEnd;
    while (*tail && (unsigned char)*tail <= ' ') tail++;
    if (*tail) return 0;
  }
  for (p = js_raiz_array(q); p && p < arrEnd; p = js_prox(js_fim(p))) {
    const char *f = js_fim(p), *o, *fo;
    char tipo[16], imdb[24], quando[48];
    int nota, tmdb = 0;
    FarolNotaSync it;
    if (!f || f > arrEnd) { free(v); return 0; }
    if (!js_texto(p, f, "type", tipo, sizeof tipo)) continue;
    memset(&it, 0, sizeof it);
    if (!strcmp(tipo, "movie")) { it.tipo = DIARIO_FILME; o = bloco(p, f, "movie", &fo); }
    else if (!strcmp(tipo, "show")) { it.tipo = DIARIO_SERIE; o = bloco(p, f, "show", &fo); }
    else continue;
    nota = (int)js_num(p, f, "rating", 0);
    if (nota < 1 || nota > 10 || !o || !fo) continue;
    idsDe(o, fo, imdb, sizeof imdb, &tmdb);
    if (!imdb[0]) {
      if (tmdb <= 0) continue;
      snprintf(it.id, sizeof it.id, "tmdb:%d", tmdb);
    } else {
      snprintf(it.id, sizeof it.id, "%s", imdb);
    }
    it.tmdb = (long)tmdb;
    it.nota = (int8_t)nota;
    it.origem = FSIN_ORIG_TRAKT;
    it.quando = agora;
    if (js_texto(p, f, "rated_at", quando, sizeof quando)) {
      long long ms = js_ms_iso(quando);
      if (ms > 0) {
        it.quando = ms / 1000;
        if (maxIso && maxIsoCap && strcmp(quando, maxIso) > 0)
          snprintf(maxIso, maxIsoCap, "%s", quando);
      }
    }
    if (n == cap) {
      int nCap = cap ? cap * 2 : 64;
      FarolNotaSync *nv = realloc(v, sizeof *nv * (size_t)nCap);
      if (!nv) { free(v); return 0; }
      v = nv; cap = nCap;
    }
    v[n++] = it;
  }
  *out = v;
  *outN = n;
  return 1;
}

typedef struct { int perfil; unsigned dono; long long cursor; uint64_t sessao; } Volta;

static long long lerCursor(int p, unsigned hash) {
  char n[48], *b;
  long long c = 0;
  snprintf(n, sizeof n, "diario-trakt-%08x-p%d.txt", hash, p);
  b = dados_ler(n);
  if (!b) {
    snprintf(n, sizeof n, "diario-trakt-p%d.txt", p);
    b = dados_ler(n);
  }
  if (b) { c = atoll(b); free(b); }
  return c;
}

static void *fio(void *u) {
  Volta *vt = u;
  const char *cab[4];
  char aut[400], chave[160], url[320], inicio[40];
  DiarioEntrada *v = calloc(LOTE_TRAKT, sizeof *v);
  long long novo = vt->cursor;
  int pag, n, total = 0, erroRede = 0, erroNotas = 0, falha = 0;
  if (vt->dono != diario_dono_geracao()) goto fim;
  if (!v || !trakt_cabecalhos(cab, aut, sizeof aut, chave, sizeof chave)) { erroRede = 1; goto fim; }
  // 1. Completude: so na primeira volta (sem cursor). Depois o historico basta.
  if (!vt->cursor) {
    char *c = rede_baixar_com("https://api.trakt.tv/sync/watched/movies", 30, cab);
    if (vt->dono != diario_dono_geracao()) { free(c); goto fim; }
    if (!c) erroRede = 1;
    else {
      n = diariotrakt_ler_vistos(c, 0, v, LOTE_TRAKT); free(c);
      if (n > 0) {
        int r = diario_adicionar_lote_se_dono(vt->perfil, v, n, vt->dono);
        if (r < 0) falha = 1; else total += r;
      }
    }
    c = rede_baixar_com("https://api.trakt.tv/sync/watched/shows", 45, cab);
    if (vt->dono != diario_dono_geracao()) { free(c); goto fim; }
    if (!c) erroRede = 1;
    else {
      n = diariotrakt_ler_vistos(c, 1, v, LOTE_TRAKT); free(c);
      if (n > 0) {
        int r = diario_adicionar_lote_se_dono(vt->perfil, v, n, vt->dono);
        if (r < 0) falha = 1; else total += r;
      }
    }
  }
  // 2/3. Historico: do 1 de janeiro (primeira volta) ou do cursor.
  { long long desde = vt->cursor;
    struct tm tmv;
    time_t t;
    if (!desde) {
      time_t agora = time(NULL);
      localtime_r(&agora, &tmv);
      tmv.tm_mon = 0; tmv.tm_mday = 1; tmv.tm_hour = tmv.tm_min = tmv.tm_sec = 0; tmv.tm_isdst = -1;
      desde = (long long)mktime(&tmv);
    } else desde += 1;
    t = (time_t)desde;
    gmtime_r(&t, &tmv);
    strftime(inicio, sizeof inicio, "%Y-%m-%dT%H%%3A%M%%3A%SZ", &tmv); }
  for (pag = 1; pag <= PAGINAS_MAX; pag++) {
    long long mais = 0;
    int brutos = 0;
    char *c;
    snprintf(url, sizeof url, "https://api.trakt.tv/sync/history?start_at=%s&page=%d&limit=100", inicio, pag);
    c = rede_baixar_com(url, 30, cab);
    if (vt->dono != diario_dono_geracao()) { free(c); goto fim; }
    if (!c) { erroRede = 1; break; }
    n = lerHistorico(c, v, LOTE_TRAKT, &mais, &brutos);
    free(c);
    if (n > 0) {
      int r = diario_adicionar_lote_se_dono(vt->perfil, v, n, vt->dono);
      if (r < 0) falha = 1; else total += r;
    }
    if (mais > novo) novo = mais;
    if (falha || brutos < 100) break;
  }
  // 4. Notas antigas: UMA leitura de /sync/ratings por conta, aqui no fio do
  // Trakt — nunca no da UI (issue 43, PLANO-GOSTO 1.3). A marca so grava
  // quando o perfil que pediu ainda e o residente; rede caida nao marca e a
  // volta seguinte tenta de novo.
  if (farolsinal_importacao_pode && farolsinal_importar_notas &&
      farolsinal_importacao_marcar) {
    unsigned long long sig = traktContaSig(aut);
    int comp = 0;
    char impCur[48] = "";
    if (sig && vt->dono == diario_dono_geracao() &&
        nv_perfil_sessao_atual(vt->sessao) &&
        farolsinal_importacao_pode(vt->perfil, FSIN_ORIG_TRAKT, sig,
                                   impCur, sizeof impCur, &comp) &&
        !comp) {
      char *c = rede_baixar_com("https://api.trakt.tv/sync/ratings", 30, cab);
      if (vt->dono != diario_dono_geracao() ||
          !nv_perfil_sessao_atual(vt->sessao)) {
        free(c);
        goto fim;
      }
      if (c) {
        FarolNotaSync *itens = NULL;
        int nItens = 0;
        char maxIso[48] = "";
        int valido = traktLerNotasArray(c, &itens, &nItens, maxIso, sizeof maxIso);
        free(c);
        if (valido && vt->dono == diario_dono_geracao() &&
            nv_perfil_sessao_atual(vt->sessao)) {
          if (farolsinal_importar_notas(vt->perfil, vt->sessao, itens, nItens) &&
              vt->dono == diario_dono_geracao() &&
              nv_perfil_sessao_atual(vt->sessao)) {
            if (farolsinal_importacao_marcar(vt->perfil, vt->sessao,
                                             FSIN_ORIG_TRAKT, sig, maxIso, 1) &&
                farol_gosto_atualizado_fundo)
              farol_gosto_atualizado_fundo();
          }
        }
        free(itens);
      }
    }
  } else if (farolsinal_trakt_quer()) {
    char *c = rede_baixar_com("https://api.trakt.tv/sync/ratings", 30, cab);
    if (vt->dono != diario_dono_geracao()) { free(c); goto fim; }
    if (!c) erroNotas = 1;
    else { farolsinal_trakt_notas(vt->perfil, c); free(c); }
  }
  if (vt->dono != diario_dono_geracao()) goto fim;
  // Cursor so avanca quando todos os lotes desta volta foram aceitos e a
  // rede completou. Se algum item ficou de fora por falta de gravacao segura,
  // a proxima volta precisa reler a mesma janela em vez de pular atividade.
  if (!erroRede && !falha) {
    if (novo > vt->cursor) diario_trakt_cursor(vt->perfil, novo, vt->dono);
    else if (!vt->cursor) diario_trakt_cursor(vt->perfil, (long long)time(NULL) - 86400, vt->dono);
  }
  printf("[diariotrakt] perfil %d: %d novas%s%s\n", vt->perfil, total,
         erroRede ? " (erro rede)" : "", falha ? " (destino cheio/incerto)" : "");
  fflush(stdout);
fim:
  if ((erroRede || erroNotas || falha) && vt->dono == diario_dono_geracao()) {
    atomic_store(&erroPerfil, vt->perfil);
    atomic_store(&erroDono, vt->dono);
    atomic_store(&erroPendente, 1);
  }
  free(v);
  free(vt);
  atomic_store(&vivo, 0);
  return NULL;
}

void diariotrakt_passo(void) {
  long long agora;
  int p, z = 0, forcar = 0;
  unsigned d = diario_dono_geracao();
  pthread_t t;
  Volta *vt;
  pthread_mutex_lock(&passoTrava);
  if (d != donoUlt) {
    donoUlt = d;
    memset(proxima, 0, sizeof proxima);
    atomic_store(&erroPendente, 0);
    if (atomic_load(&forcarDono) != d) atomic_store(&forcarPendente, 0);
  }
  if (!trakt_ativo()) {
    atomic_store(&forcarPendente, 0);
    pthread_mutex_unlock(&passoTrava);
    return;
  }
  if (atomic_load(&vivo)) {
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
  if (p < 1 || p > CONTA_PERFIL_MAX) { pthread_mutex_unlock(&passoTrava); return; }
  agora = (long long)time(NULL);
  // Nao disputa com a Home: a primeira volta so 90 s depois do arranque.
  if (!arranque) arranque = agora;
  forcar = atomic_exchange(&forcarPendente, 0);
  if (!forcar && (agora - arranque < 90 || agora < proxima[p])) {
    pthread_mutex_unlock(&passoTrava);
    return;
  }
  vt = calloc(1, sizeof *vt);
  if (!vt) { pthread_mutex_unlock(&passoTrava); return; }
  vt->perfil = p;
  vt->dono = d;
  vt->cursor = lerCursor(p, diario_dono_hash());
  vt->sessao = nv_perfil_sessao_ler();
  if (!atomic_compare_exchange_strong(&vivo, &z, 1)) {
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
    free(vt);
    return;
  }
  pthread_detach(t);
}

void diariotrakt_forcar(void) {
  atomic_store(&forcarDono, diario_dono_geracao());
  atomic_store(&forcarPendente, 1);
  diariotrakt_passo();
}
