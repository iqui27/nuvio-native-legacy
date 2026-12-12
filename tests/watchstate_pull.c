// watch_state v2: push manual (played/unplayed) e pull items (TTL + since + erros).
// Nao precisa de rede real nem SDL.
//
//   bash tests/watchstate_pull.sh
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
#include "addons.h"
#include "dados.h"
#include "perfis.h"
#include "rede.h"
#include "vistoep.h"
#include "watchstate_envio.h"

static int falhas;
#define OK(c) do { if (!(c)) { printf("FALHOU %d: %s\n", __LINE__, #c); falhas++; } } while (0)

typedef void (*TesteVistoFn)(const char *imdb, const char *tipo,
                             const VistoPar *pares, int n, int visto);
static TesteVistoFn g_ouvinte;
void visto_ao_marcar(TesteVistoFn fn) { g_ouvinte = fn; }

static pthread_mutex_t tr = PTHREAD_MUTEX_INITIALIZER;
static unsigned caps = REDE_CAP_CORPO;
static int nPosts, nGets, nPostsA, nPostsB;
static unsigned char epSeenA[256], epSeenB[256];
static char ultPostUrls[16][512];
static char ultPostCorpos[16][1024];
static char ultGetUrls[16][512];
static int proxGetStatus = 200;
static int proxPostStatus = 204;
static int proxRetryAfter;
static const char *proxGetCorpo = "{}";
static int atrasoGetMs;
static long long g_relogioFixoMs;

static long long realNowMs(void) {
  struct timespec ts;
  if (clock_gettime(CLOCK_REALTIME, &ts) == 0)
    return (long long)ts.tv_sec * 1000LL + (long long)(ts.tv_nsec / 1000000L);
  return (long long)time(NULL) * 1000LL;
}

long long wsenvio_agora_ms(void) {
  long long v;
  pthread_mutex_lock(&tr);
  v = g_relogioFixoMs;
  pthread_mutex_unlock(&tr);
  return v > 0 ? v : realNowMs();
}

unsigned rede_pedido_capacidades(void) { return caps; }
int rede_pedir(const RedePedido *p, RedeResposta *r) {
  int postSt;
  memset(r, 0, sizeof *r);
  if (p->metodo && !strcmp(p->metodo, "GET")) {
    if (atrasoGetMs > 0) usleep((unsigned)atrasoGetMs * 1000u);
    pthread_mutex_lock(&tr);
    if (nGets < 16) {
      snprintf(ultGetUrls[nGets], sizeof ultGetUrls[0], "%s", p->url ? p->url : "");
    }
    nGets++;
    r->erro = proxGetStatus ? REDE_OK : REDE_TRANSPORTE;
    r->status = proxGetStatus;
    r->retry_after_s = proxRetryAfter;
    if (proxGetStatus == 200 && proxGetCorpo) r->corpo = strdup(proxGetCorpo);
    pthread_mutex_unlock(&tr);
    return 0;
  }
  pthread_mutex_lock(&tr);
  if (nPosts < 16) {
    snprintf(ultPostUrls[nPosts], sizeof ultPostUrls[0], "%s", p->url ? p->url : "");
    snprintf(ultPostCorpos[nPosts], sizeof ultPostCorpos[0], "%.*s",
             (int)p->n_corpo, p->corpo ? (const char *)p->corpo : "");
  }
  if (p->url && strstr(p->url, "pull-a.test")) nPostsA++;
  if (p->url && strstr(p->url, "pull-b.test")) nPostsB++;
  if (p->corpo) {
    const char *epStr = strstr((const char *)p->corpo, "\"episode\":");
    if (epStr) {
      int ep = atoi(epStr + 10);
      if (ep > 0 && ep < 256) {
        if (p->url && strstr(p->url, "pull-a.test")) epSeenA[ep] = 1;
        if (p->url && strstr(p->url, "pull-b.test")) epSeenB[ep] = 1;
      }
    }
  }
  nPosts++;
  postSt = proxPostStatus;
  pthread_mutex_unlock(&tr);
  r->erro = REDE_OK;
  r->status = postSt;
  return 0;
}
void rede_resposta_limpar(RedeResposta *r) {
  if (r) { free(r->corpo); r->corpo = NULL; }
}

static char *disco;
int dados_gravar(const char *n, const char *c) {
  (void)n; pthread_mutex_lock(&tr); free(disco); disco = strdup(c); pthread_mutex_unlock(&tr); return 1;
}
char *dados_ler(const char *n) {
  char *s; (void)n; pthread_mutex_lock(&tr); s = disco ? strdup(disco) : NULL; pthread_mutex_unlock(&tr); return s;
}
int dados_apagar(const char *n) {
  (void)n; pthread_mutex_lock(&tr); free(disco); disco = NULL; pthread_mutex_unlock(&tr); return 1;
}

static int perfil = 1, perfilAddons = 1;
int perfis_ativo(void) { return perfil; }
int perfis_ativo_addons(void) { return perfilAddons; }
static const char *usuario = "conta-ws";
const char *sessao_usuario(void) { return usuario; }

static pthread_mutex_t listaTrava = PTHREAD_MUTEX_INITIALIZER;
static const char *bases[4] = {
  "https://pull-a.test/cfg?k=1",
  "https://pull-v.test/cfg?k=2",
  "https://pull-b.test/cfg?k=3",
  "http://plain-pull.test/cfg?k=4"
};
static WsDecl decls[4];
static int ativos[4] = {1, 1, 0, 0};
static int sondados[4] = {1, 1, 0, 0};
static int nAddons = 2;

void addons_lista_travar(void) { pthread_mutex_lock(&listaTrava); }
void addons_lista_destravar(void) { pthread_mutex_unlock(&listaTrava); }
int addons_n(void) { return nAddons; }
int addons_ativo(int i) { return i >= 0 && i < nAddons && ativos[i]; }
int addons_sondado(int i) { return i >= 0 && i < nAddons && sondados[i]; }
const char *addons_base(int i) { return i >= 0 && i < nAddons ? bases[i] : ""; }
int addons_watchstate(int i, WsDecl *d) {
  if (i < 0 || i >= nAddons) { memset(d, 0, sizeof *d); return 0; }
  *d = decls[i];
  return d->push || d->pull;
}

static void esperarPosts(int quer) {
  for (int i = 0; i < 200; i++) {
    int n;
    pthread_mutex_lock(&tr); n = nPosts; pthread_mutex_unlock(&tr);
    if (n >= quer) return;
    usleep(10000);
  }
}

static void limparPosts(void) {
  pthread_mutex_lock(&tr);
  nPosts = nPostsA = nPostsB = 0;
  memset(epSeenA, 0, sizeof epSeenA);
  memset(epSeenB, 0, sizeof epSeenB);
  memset(ultPostUrls, 0, sizeof ultPostUrls);
  memset(ultPostCorpos, 0, sizeof ultPostCorpos);
  pthread_mutex_unlock(&tr);
}

static void limparGets(void) {
  pthread_mutex_lock(&tr);
  nGets = 0;
  memset(ultGetUrls, 0, sizeof ultGetUrls);
  pthread_mutex_unlock(&tr);
}

static void definirPostStatus(int st) {
  pthread_mutex_lock(&tr);
  proxPostStatus = st;
  pthread_mutex_unlock(&tr);
}

static int contarPosts(void) {
  int n;
  pthread_mutex_lock(&tr);
  n = nPosts;
  pthread_mutex_unlock(&tr);
  return n;
}

static int esperarDiscoVazio(void) {
  for (int i = 0; i < 200; i++) {
    char *txt = dados_ler("watchstate_fila.txt");
    if (!txt) return 1;
    free(txt);
    usleep(10000);
  }
  return 0;
}

static int esperarRetryPersistido(int itens) {
  for (int i = 0; i < 200; i++) {
    char *txt = dados_ler("watchstate_fila.txt");
    if (txt) {
      WsFila tmp = {0};
      int ok;
      ws_fila_carregar(&tmp, txt);
      free(txt);
      ok = (tmp.n == itens && tmp.it[0].tentativas >= 1 && ws_fila_proxima(&tmp) > 0);
      ws_fila_limpar(&tmp);
      if (ok) return 1;
    }
    usleep(10000);
  }
  return 0;
}

static long long idAtMs(const char *id) {
  const char *p = id ? strrchr(id, '|') : NULL;
  return p ? strtoll(p + 1, NULL, 10) : -1;
}

static void testarParserPct(void) {
  WsPullResp resp;
  const char *json =
    "{\"version\":\"v9:ok\",\"items\":["
    "{\"type\":\"series\",\"metaId\":\"tt0903747\",\"videoId\":\"tt0903747:3:11\","
    "\"season\":3,\"episode\":11,\"progressPercent\":28.8,\"positionMs\":812160,\"durationMs\":2820000,"
    "\"played\":false,\"at\":1788974000},"
    "{\"type\":\"series\",\"metaId\":\"kitsu:42323\",\"videoId\":\"kitsu:42323:7\","
    "\"season\":null,\"episode\":7,\"progressPercent\":0.3,\"at\":1788973000},"
    "{\"type\":\"movie\",\"metaId\":\"tt0111161\",\"videoId\":\"tt0111161\","
    "\"season\":0,\"positionMs\":1500000,\"durationMs\":6000000,\"played\":false,\"at\":1788972000},"
    "{\"type\":\"movie\",\"metaId\":\"tt0133093\",\"videoId\":\"tt0133093\",\"played\":true,\"at\":1788971000},"
    "{\"type\":\"series\",\"metaId\":\"tt9\",\"videoId\":\"tt9:1:1\",\"season\":1,\"episode\":1,\"at\":1},"
    "{\"type\":\"unknown\",\"metaId\":\"tt2\",\"videoId\":\"tt2\",\"progressPercent\":50}"
    "]}";
  OK(ws_pull_ler(json, &resp));
  OK(!strcmp(resp.versao, "v9:ok") && resp.temItems && resp.nItems == 4);
  OK(!strcmp(resp.items[0].tipo, "series") && resp.items[0].temSeason &&
     resp.items[0].season == 3 && resp.items[0].episode == 11 &&
     ws_pull_pct(&resp.items[0]) == 29 && resp.items[0].atS == 1788974000);
  // season:null NUNCA vira season 1; 0.3% arredonda para 1%
  OK(!strcmp(resp.items[1].tipo, "series") && !resp.items[1].temSeason &&
     resp.items[1].season == -1 && resp.items[1].episode == 7 &&
     ws_pull_pct(&resp.items[1]) == 1);
  // season:0 preserva temSeason=1 e season=0; posMs/durMs vira 25%
  OK(resp.items[2].temSeason && resp.items[2].season == 0 && ws_pull_pct(&resp.items[2]) == 25);
  OK(resp.items[3].played && ws_pull_pct(&resp.items[3]) == 100);
  // Sem items -> temItems=0; JSON invalido -> 0
  OK(ws_pull_ler("{\"version\":\"same\"}", &resp) && !strcmp(resp.versao, "same") &&
     !resp.temItems && resp.nItems == 0);
  OK(ws_pull_ler("{\"version\":\"empty\",\"items\":[]}", &resp) &&
     resp.temItems && resp.nItems == 0);
  OK(!ws_pull_ler("not json", &resp));
  // JSON truncado ou malformado e rejeitado
  OK(!ws_pull_ler("{\"version\":\"v1\",\"items\":[{\"type\":\"movie\",\"metaId\":\"tt1\",\"videoId\":\"tt1\",\"progressPercent\":50}", &resp));
  OK(!ws_pull_ler("{\"version\":\"v1\",\"items\":[", &resp));
  OK(!ws_pull_ler("{\"version\":\"v1\"", &resp));
  // Objetos separados por espacos sem comer primeiro char do proximo
  OK(ws_pull_ler("{\"items\":[ {\"type\":\"movie\",\"metaId\":\"tt1\",\"videoId\":\"tt1\",\"progressPercent\":10,\"at\":1} , "
                 "{\"type\":\"movie\",\"metaId\":\"tt2\",\"videoId\":\"tt2\",\"progressPercent\":20,\"at\":2} ]}", &resp) &&
     resp.temItems && resp.nItems == 2 &&
     !strcmp(resp.items[0].videoId, "tt1") && !strcmp(resp.items[1].videoId, "tt2"));
  // Timestamps absurdos (ms / overflow) e duracoes/posicoes fora do limite sao rejeitados
  OK(ws_pull_ler("{\"items\":[{\"type\":\"movie\",\"metaId\":\"tt3\",\"videoId\":\"tt3\","
                 "\"progressPercent\":50,\"positionMs\":9999999999999,\"durationMs\":9999999999999,"
                 "\"at\":999999999999999999},{\"type\":\"movie\",\"metaId\":\"tt4\",\"videoId\":\"tt4\","
                 "\"progressPercent\":50,\"at\":1788974000000}]}", &resp) &&
     resp.temItems && resp.nItems == 2 &&
     resp.items[0].posMs == -1 && resp.items[0].durMs == 0 && resp.items[0].atS == 0 &&
     resp.items[1].atS == 0);
}

typedef struct {
  int n;
  int evs[8];
} Seq204;

static int envioSeq204(const char *addon, const char *caminho, const char *corpo,
                       int *retryAfterS, void *u) {
  Seq204 *s = u;
  (void)addon; (void)caminho;
  *retryAfterS = 0;
  if (s && s->n < 8 && corpo) {
    if (strstr(corpo, "\"event\":\"unplayed\"")) s->evs[s->n++] = 0;
    else if (strstr(corpo, "\"event\":\"played\"")) s->evs[s->n++] = 1;
  }
  return 204;
}

static void testarPushManual(void) {
  VistoPar pares[2] = {{1, 1}, {1, 2}};
  memset(decls, 0, sizeof decls);
  decls[0].push = 1; decls[0].eventos = WS_TODOS;
  decls[0].pull = 1; decls[0].pullPartes = WS_PULL_ITEMS; decls[0].pullTtlS = 1;
  decls[1].push = 1; decls[1].eventos = WS_TODOS; decls[1].viewers = 1;
  decls[1].pull = 1; decls[1].pullPartes = WS_PULL_ITEMS; decls[1].pullTtlS = 60;

  wsenvio_iniciar();
  OK(g_ouvinte != NULL);

  limparPosts();
  g_ouvinte("tt0111161", "movie", NULL, 0, 1);
  esperarPosts(1);
  OK(nPosts == 1);
  OK(strstr(ultPostUrls[0], "pull-a.test/cfg/watch_state/push/movie/tt0111161.json?k=1") != NULL);
  OK(strstr(ultPostCorpos[0], "\"event\":\"played\"") != NULL);
  OK(strstr(ultPostCorpos[0], "\"played\":true") != NULL);
  OK(!strstr(ultPostCorpos[0], "positionMs"));

  limparPosts();
  g_ouvinte("tt0903747", "series", pares, 2, 0);
  esperarPosts(2);
  OK(nPosts == 2);
  OK(strstr(ultPostCorpos[0], "\"event\":\"unplayed\"") != NULL &&
     strstr(ultPostCorpos[0], "\"episode\":1") != NULL &&
     strstr(ultPostCorpos[0], "\"played\":false") != NULL);
  OK(strstr(ultPostCorpos[1], "\"episode\":2") != NULL);

  // Serie inteira (n == 0) nao fabrica episodios
  limparPosts();
  g_ouvinte("tt0903747", "series", NULL, 0, 1);
  usleep(50000);
  OK(nPosts == 0);

  // Supressao durante stop(played=true) do player
  wsenvio_suprimir_visto(1);
  g_ouvinte("tt0111161", "movie", NULL, 0, 1);
  usleep(50000);
  OK(nPosts == 0);
  wsenvio_suprimir_visto(0);

  // Perfil herdado nao empurra visto
  perfil = 2; perfilAddons = 1;
  g_ouvinte("tt0111161", "movie", NULL, 0, 1);
  usleep(50000);
  OK(nPosts == 0);
  perfil = 1;

  // Point 2: Temporada > 64 episodios nao perde eventos (80 via API + 100 x 2 addons = 200 via ouvinte)
  { short ts[100], es[100];
    VistoPar vp[100];
    for (int k = 0; k < 100; k++) { ts[k] = 1; es[k] = (short)(k + 1); vp[k].temporada = 1; vp[k].episodio = (short)(k + 1); }
    limparPosts();
    wsenvio_marcar_visto("tt0903747", "series", ts, es, 80, 1);
    esperarPosts(80);
    OK(nPosts == 80 && nPostsA == 80);
    for (int k = 1; k <= 80; k++) OK(epSeenA[k] == 1);

    decls[2].push = 1; decls[2].eventos = WS_TODOS;
    ativos[2] = 1; sondados[2] = 1; nAddons = 3;
    limparPosts();
    g_ouvinte("tt0903747", "series", vp, 100, 1);
    esperarPosts(200);
    OK(nPosts == 200 && nPostsA == 100 && nPostsB == 100);
    for (int k = 1; k <= 100; k++) OK(epSeenA[k] == 1 && epSeenB[k] == 1);
    ativos[2] = 0; sondados[2] = 0; decls[2] = (WsDecl){0}; nAddons = 2;
    OK(esperarDiscoVazio());
  }

  // Codex P2: gestos rapidos no mesmo segundo (played -> unplayed -> played) nao colidem
  { WsFila f = {0};
    Seq204 seq = {0};
    char *txt = NULL;
    long long prox, fixoMs = ((realNowMs() / 1000LL) + 5LL) * 1000LL;
    limparPosts();
    definirPostStatus(503);
    pthread_mutex_lock(&tr);
    g_relogioFixoMs = fixoMs;
    pthread_mutex_unlock(&tr);
    g_ouvinte("tt0111161", "movie", NULL, 0, 1);
    g_ouvinte("tt0111161", "movie", NULL, 0, 0);
    g_ouvinte("tt0111161", "movie", NULL, 0, 1);
    OK(esperarRetryPersistido(3));
    OK(contarPosts() == 1);
    txt = dados_ler("watchstate_fila.txt");
    OK(txt != NULL);
    if (txt) {
      ws_fila_carregar(&f, txt);
      free(txt);
    }
    OK(f.n == 3);
    if (f.n == 3) {
      long long t0 = idAtMs(f.it[0].id), t1 = idAtMs(f.it[1].id), t2 = idAtMs(f.it[2].id);
      OK(t0 == fixoMs && t1 == fixoMs + 1 && t2 == fixoMs + 2);
      OK(t0 / 1000LL == t2 / 1000LL);
      OK(strstr(f.it[0].corpo, "\"event\":\"played\"") != NULL);
      OK(strstr(f.it[1].corpo, "\"event\":\"unplayed\"") != NULL);
      OK(strstr(f.it[2].corpo, "\"event\":\"played\"") != NULL);
      OK(strcmp(f.it[0].id, f.it[2].id) != 0);
      prox = ws_fila_proxima(&f);
      OK(prox > 0);
      OK(ws_fila_passo(&f, prox, envioSeq204, &seq) == 3 && f.n == 0);
      OK(seq.n == 3 && seq.evs[0] == 1 && seq.evs[1] == 0 && seq.evs[2] == 1);
    }
    ws_fila_limpar(&f);
    pthread_mutex_lock(&tr);
    g_relogioFixoMs = 0;
    pthread_mutex_unlock(&tr);
    definirPostStatus(204);
    wsenvio_podar_addon(bases[0]);
    OK(esperarDiscoVazio());
  }
}

static void testarPullEControles(void) {
  WsPullItem out[8];
  int got;

  // Perfil herdado nao puxa
  perfil = 2; perfilAddons = 1;
  limparGets();
  got = wsenvio_puxar_items(out, 8);
  OK(got == 0 && nGets == 0);
  perfil = 1;

  // Primeiro pull sem ?since=; viewers:true (addon 1) nao pede
  proxGetStatus = 200;
  proxGetCorpo =
    "{\"version\":\"tok:1\",\"items\":["
    "{\"type\":\"movie\",\"metaId\":\"tt0111161\",\"videoId\":\"tt0111161\","
    "\"progressPercent\":42.0,\"at\":2000},"
    "{\"type\":\"series\",\"metaId\":\"tt0903747\",\"videoId\":\"tt0903747:2:5\","
    "\"season\":2,\"episode\":5,\"positionMs\":600000,\"durationMs\":2400000,\"at\":3000}"
    "]}";
  limparGets();
  got = wsenvio_puxar_items(out, 8);
  OK(got == 2 && nGets == 1);
  OK(strstr(ultGetUrls[0], "pull-a.test/cfg/watch_state/pull.json?k=1") != NULL);
  OK(!strstr(ultGetUrls[0], "since="));
  // Ordenado newest-first
  OK(!strcmp(out[0].videoId, "tt0903747:2:5") && !strcmp(out[1].videoId, "tt0111161"));

  // Segunda chamada dentro do TTL (1s) usa cache sem HTTP
  limparGets();
  got = wsenvio_puxar_items(out, 8);
  OK(got == 2 && nGets == 0);

  // Apos vencer TTL (1s), manda ?since=tok%3A1 e preserva itens quando "items" vem omitido
  sleep(2);
  proxGetCorpo = "{\"version\":\"tok:1\"}";
  limparGets();
  got = wsenvio_puxar_items(out, 8);
  OK(got == 2 && nGets == 1);
  OK(strstr(ultGetUrls[0], "&since=tok%3A1") != NULL);

  // Erro 500 preserva cache valido anterior e entra em backoff
  sleep(2);
  proxGetStatus = 500;
  limparGets();
  got = wsenvio_puxar_items(out, 8);
  OK(got == 2 && nGets == 1);
  got = wsenvio_puxar_items(out, 8);
  OK(got == 2 && nGets == 1);   // em backoff de 60s

  // Podar addon limpa cache e encerra backoff
  wsenvio_podar_addon(bases[0]);
  limparGets();
  proxGetStatus = 200;
  proxGetCorpo = "{\"version\":\"tok:2\",\"items\":[]}";
  got = wsenvio_puxar_items(out, 8);
  OK(got == 0 && nGets == 1);
  OK(!strstr(ultGetUrls[0], "since="));   // versao anterior podada

  // Nova resposta com item seguida de 401 -> 401 limpa cache do addon
  sleep(2);
  proxGetCorpo = "{\"version\":\"tok:3\",\"items\":[{\"type\":\"movie\",\"metaId\":\"tt1\",\"videoId\":\"tt1\",\"progressPercent\":20,\"at\":5000}]}";
  got = wsenvio_puxar_items(out, 8);
  OK(got == 1);
  sleep(2);
  proxGetStatus = 401;
  got = wsenvio_puxar_items(out, 8);
  OK(got == 0);

  // Erro de transporte (REDE_TRANSPORTE) preserva cache valido e entra em backoff
  wsenvio_podar_addon(bases[0]);
  proxGetStatus = 200;
  proxGetCorpo = "{\"version\":\"tok:net\",\"items\":[{\"type\":\"movie\",\"metaId\":\"tt9\",\"videoId\":\"tt9\",\"progressPercent\":45,\"at\":5500}]}";
  got = wsenvio_puxar_items(out, 8);
  OK(got == 1);
  sleep(2);
  proxGetStatus = 0;
  limparGets();
  got = wsenvio_puxar_items(out, 8);
  OK(got == 1 && nGets == 1);
  got = wsenvio_puxar_items(out, 8);
  OK(got == 1 && nGets == 1);

  // HTTP 200 com JSON truncado preserva cache valido e entra em backoff de 60s
  wsenvio_podar_addon(bases[0]);
  proxGetStatus = 200;
  proxRetryAfter = 0;
  proxGetCorpo = "{\"version\":\"tok:good\",\"items\":[{\"type\":\"movie\",\"metaId\":\"tt8\",\"videoId\":\"tt8\",\"progressPercent\":55,\"at\":5800}]}";
  got = wsenvio_puxar_items(out, 8);
  OK(got == 1);
  sleep(2);
  proxGetStatus = 200;
  proxGetCorpo = "{\"version\":\"bad\",\"items\":[";
  limparGets();
  got = wsenvio_puxar_items(out, 8);
  OK(got == 1 && nGets == 1 && !strcmp(out[0].videoId, "tt8"));
  got = wsenvio_puxar_items(out, 8);
  OK(got == 1 && nGets == 1);

  // `at` no futuro distante e limitado a +1 dia e 503 com Retry-After entra em backoff
  {
    char futJson[256];
    long long agoraS = (long long)time(NULL);
    snprintf(futJson, sizeof futJson,
             "{\"version\":\"tok:fut\",\"items\":[{\"type\":\"movie\",\"metaId\":\"tt7\",\"videoId\":\"tt7\","
             "\"progressPercent\":40,\"at\":%lld}]}", agoraS + 9999999LL);
    wsenvio_podar_addon(bases[0]);
    proxGetStatus = 200;
    proxRetryAfter = 0;
    proxGetCorpo = futJson;
    got = wsenvio_puxar_items(out, 8);
    OK(got == 1 && out[0].atS <= agoraS + 86400 + 5 && out[0].atS >= agoraS + 86390);
    sleep(2);
    proxGetStatus = 503;
    proxRetryAfter = 120;
    limparGets();
    got = wsenvio_puxar_items(out, 8);
    OK(got == 1 && nGets == 1);
    got = wsenvio_puxar_items(out, 8);
    OK(got == 1 && nGets == 1);
    proxRetryAfter = 0;
  }

  // Supressao aninhada nao desliga cedo
  wsenvio_suprimir_visto(1);
  wsenvio_suprimir_visto(1);
  wsenvio_suprimir_visto(0);
  limparPosts();
  g_ouvinte("tt0111161", "movie", NULL, 0, 1);
  usleep(50000);
  OK(nPosts == 0);
  wsenvio_suprimir_visto(0);

  // Podar geral remove restante apos desligar addon
  wsenvio_podar_addon(bases[0]);
  proxGetStatus = 200;
  proxGetCorpo = "{\"version\":\"tok:4\",\"items\":[{\"type\":\"movie\",\"metaId\":\"tt2\",\"videoId\":\"tt2\",\"progressPercent\":33,\"at\":6000}]}";
  got = wsenvio_puxar_items(out, 8);
  OK(got == 1);
  ativos[0] = 0;
  wsenvio_podar();
  got = wsenvio_puxar_items(out, 8);
  OK(got == 0);

  // Point 6: Addon pull em HTTP claro nao envia GET; loopback 127.0.0.1 funciona
  decls[3].pull = 1; decls[3].pullPartes = WS_PULL_ITEMS; decls[3].pullTtlS = 60;
  ativos[3] = 1; sondados[3] = 1; nAddons = 4;
  limparGets();
  proxGetStatus = 200;
  proxGetCorpo = "{\"version\":\"tok:http\",\"items\":[{\"type\":\"movie\",\"metaId\":\"tt3\",\"videoId\":\"tt3\",\"progressPercent\":44,\"at\":7000}]}";
  got = wsenvio_puxar_items(out, 8);
  OK(got == 0 && nGets == 0);

  bases[3] = "http://127.0.0.1:7000/cfg?k=4";
  wsenvio_podar();
  limparGets();
  got = wsenvio_puxar_items(out, 8);
  OK(got == 1 && nGets == 1 && !strcmp(out[0].videoId, "tt3"));
  OK(strstr(ultGetUrls[0], "http://127.0.0.1:7000/cfg/watch_state/pull.json?k=4") != NULL);
  ativos[3] = 0; sondados[3] = 0; decls[3] = (WsDecl){0}; nAddons = 2;
  wsenvio_podar();
}

int main(void) {
  testarParserPct();
  testarPushManual();
  testarPullEControles();
  if (falhas) return 1;
  puts("watchstate_pull: ok");
  return 0;
}
