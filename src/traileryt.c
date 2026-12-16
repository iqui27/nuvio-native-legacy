#include "traileryt.h"
#include "js.h"
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#if !defined(__EMSCRIPTEN__) && !defined(TRAILERYT_SO_PARSER)
#include "ajustes.h"
#include "extras.h"
#include "mediaurl.h"
#include "rede.h"
#include "trailer.h"
#include "trailerfonte.h"
#include <pthread.h>
#ifdef NV_TPK
#include <arpa/inet.h>
#include <ifaddrs.h>
#include <netinet/in.h>
#endif
#endif

#define TR_YT_MAX           32
#define TR_YT_PORTA_PADRAO  8102
#define TR_YT_PROBE_MS      1500u
#define TR_YT_PEDIDO_MS     8000u
#define TR_YT_SONDA_COOLDOWN_S 60
#define TR_YT_ERRO_TTL_S    300
#define TR_YT_FALHA_URL_TTL_S 120
#define TR_YT_EXPIRA_MAX_S  7200
#define TR_YT_EXPIRA_FOLGA_S 60

int traileryt_id_valido(const char *ytId) {
  size_t i;
  if (!ytId) return 0;
  for (i = 0; ytId[i]; i++) {
    unsigned char c = (unsigned char)ytId[i];
    if (!((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') ||
          (c >= '0' && c <= '9') || c == '_' || c == '-'))
      return 0;
  }
  return i == 11;
}

static int parseOcteto(const char **p, int *out) {
  int v = 0, dig = 0;
  while (**p >= '0' && **p <= '9') {
    v = v * 10 + (**p - '0');
    if (v > 255) return 0;
    (*p)++;
    dig++;
  }
  if (!dig) return 0;
  *out = v;
  return 1;
}

static int ipv4Local(const char *host, size_t len) {
  char buf[24];
  const char *p;
  int a, b, c, d;
  if (len == 0 || len >= sizeof buf) return 0;
  memcpy(buf, host, len);
  buf[len] = 0;
  p = buf;
  if (!parseOcteto(&p, &a) || *p++ != '.' ||
      !parseOcteto(&p, &b) || *p++ != '.' ||
      !parseOcteto(&p, &c) || *p++ != '.' ||
      !parseOcteto(&p, &d) || *p != 0)
    return 0;
  if (a == 127) return 1;
  if (a == 10) return 1;
  if (a == 192 && b == 168) return 1;
  if (a == 172 && b >= 16 && b <= 31) return 1;
  return 0;
}

int traileryt_base_valida(const char *base) {
  const char *host, *colon, *p;
  size_t hostLen;
  long porta;
  if (!base || strncmp(base, "http://", 7)) return 0;
  for (p = base; *p; p++) {
    unsigned char c = (unsigned char)*p;
    if (c <= ' ' || c == 127 || c == '@' || c == '?' || c == '#' || c == '\\')
      return 0;
  }
  host = base + 7;
  if (*host == '[') {
    const char *fim = strchr(host + 1, ']');
    if (!fim || fim[1] != ':') return 0;
    hostLen = (size_t)(fim - (host + 1));
    if (hostLen != 3 || memcmp(host + 1, "::1", 3) != 0) return 0;
    colon = fim + 1;
  } else {
    colon = strchr(host, ':');
    if (!colon || colon == host) return 0;
    hostLen = (size_t)(colon - host);
    if (!((hostLen == 9 && !memcmp(host, "localhost", 9)) ||
          ipv4Local(host, hostLen)))
      return 0;
  }
  p = colon + 1;
  if (!*p) return 0;
  porta = 0;
  while (*p) {
    if (*p < '0' || *p > '9') return 0;
    porta = porta * 10 + (*p - '0');
    if (porta > 65535) return 0;
    p++;
  }
  return porta >= 1 && porta <= 65535;
}

int traileryt_qualidade_teto(int ajusteQual) {
  if (ajusteQual <= 0) return 1080;
  if (ajusteQual <= 480) return 480;
  if (ajusteQual <= 720) return 720;
  return 1080;
}

static int valorBoolTrue(const char *v) {
  if (!v || strncmp(v, "true", 4)) return 0;
  return v[4] == 0 || v[4] == ',' || v[4] == '}' || v[4] == ']' ||
         v[4] == ' ' || v[4] == '\t' || v[4] == '\r' || v[4] == '\n';
}

int traileryt_ler_saude(const char *json, char *versao, size_t nVersao) {
  const char *ok;
  if (versao && nVersao) versao[0] = 0;
  if (!json || !json[0]) return 0;
  ok = js_valor_raiz_em(json, NULL, "ok");
  if (!valorBoolTrue(ok)) return 0;
  if (versao && nVersao)
    js_texto_raiz(json, "version", versao, nVersao);
  return 1;
}

int traileryt_ler_resposta(const char *json, const char *baseEsperada,
                           char *urlOut, size_t nUrl,
                           int *tipoOut, long *expiraMsOut,
                           int *rateLimitedOut, long *retryAfterMsOut) {
  const char *ok;
  char url[1024], st[32], reason[64];
  size_t baseLen, i;
  double expMs, retryMs;

  if (urlOut && nUrl) urlOut[0] = 0;
  if (tipoOut) *tipoOut = TRYT_TIPO_DESCONHECIDO;
  if (expiraMsOut) *expiraMsOut = 0;
  if (rateLimitedOut) *rateLimitedOut = 0;
  if (retryAfterMsOut) *retryAfterMsOut = 0;
  if (!json || !json[0] || !baseEsperada || !traileryt_base_valida(baseEsperada))
    return 0;

  ok = js_valor_raiz_em(json, NULL, "ok");
  if (!valorBoolTrue(ok)) {
    reason[0] = 0;
    if (js_texto_raiz(json, "reason", reason, sizeof reason) &&
        !strcmp(reason, "rate_limited")) {
      if (rateLimitedOut) *rateLimitedOut = 1;
      retryMs = js_num(json, NULL, "retryAfterMs", 15000.0);
      if (retryMs < 1000.0) retryMs = 1000.0;
      if (retryMs > 300000.0) retryMs = 300000.0;
      if (retryAfterMsOut) *retryAfterMsOut = (long)retryMs;
    }
    return 0;
  }

  url[0] = 0;
  if (!js_texto_raiz(json, "url", url, sizeof url) || !url[0]) return 0;
  baseLen = strlen(baseEsperada);
  if (strncmp(url, baseEsperada, baseLen) != 0 || url[baseLen] != '/')
    return 0;
  for (i = 0; url[i]; i++) {
    unsigned char c = (unsigned char)url[i];
    if (c <= ' ' || c == 127 || c == '"' || c == '\\') return 0;
  }
  if (urlOut && nUrl) {
    if (strlen(url) + 1 > nUrl) return 0;
    memcpy(urlOut, url, strlen(url) + 1);
  }

  st[0] = 0;
  if (js_texto_raiz(json, "streamType", st, sizeof st)) {
    if (!strcmp(st, "dash")) {
      if (tipoOut) *tipoOut = TRYT_TIPO_DASH;
    } else if (!strcmp(st, "hls")) {
      if (tipoOut) *tipoOut = TRYT_TIPO_HLS;
    } else if (!strcmp(st, "mp4")) {
      if (tipoOut) *tipoOut = TRYT_TIPO_MP4;
    }
  }

  expMs = js_num(json, NULL, "expiresInMs", 1800000.0);
  if (expMs < 60000.0) expMs = 60000.0;
  if (expMs > (double)TR_YT_EXPIRA_MAX_S * 1000.0)
    expMs = (double)TR_YT_EXPIRA_MAX_S * 1000.0;
  if (expiraMsOut) *expiraMsOut = (long)expMs;
  return 1;
}

#if defined(__EMSCRIPTEN__) || defined(TRAILERYT_SO_PARSER)

void traileryt_registrar(void) {}
void traileryt_sondar(void) {}
int  traileryt_disponivel(void) { return 0; }
void traileryt_pedir(const char *ytId, const char *lang, int maxHeight) {
  (void)ytId; (void)lang; (void)maxHeight;
}
const char *traileryt_url(const char *ytId, int *tipo) {
  (void)ytId; if (tipo) *tipo = TRYT_TIPO_DESCONHECIDO; return NULL;
}
int  traileryt_respondeu(const char *ytId) { (void)ytId; return 1; }
void traileryt_falhou_url(const char *url) { (void)url; }

#else

typedef struct {
  char ytId[16];
  int  maxHeight;
  char url[1024];
  int  tipo;
  long expira;
  int  emVoo, respondeu;
} EntradaYt;

typedef struct {
  char ytId[16];
  char lang[16];
  char base[128];
  int  maxHeight;
} PedidoYt;

static pthread_mutex_t trava = PTHREAD_MUTEX_INITIALIZER;
static EntradaYt tab[TR_YT_MAX];
static int nTab, prox;
static char baseAtual[128];
static int disponivel, sondando;
static long proximaSondaEm, backoffAte;

static EntradaYt *achar(const char *ytId) {
  int i;
  for (i = 0; i < nTab; i++)
    if (!strcmp(tab[i].ytId, ytId)) return &tab[i];
  return NULL;
}

static EntradaYt *reservar(const char *ytId) {
  EntradaYt *e = achar(ytId);
  if (e) return e;
  if (nTab < TR_YT_MAX) e = &tab[nTab++];
  else { e = &tab[prox]; prox = (prox + 1) % TR_YT_MAX; }
  memset(e, 0, sizeof *e);
  snprintf(e->ytId, sizeof e->ytId, "%s", ytId);
  return e;
}

static void normalizarEnvBase(const char *env, char *dst, size_t n) {
  size_t len;
  dst[0] = 0;
  if (!env || !env[0]) return;
  len = strlen(env);
  while (len > 0 && env[len - 1] == '/') len--;
  if (len == 0 || len >= n) return;
  memcpy(dst, env, len);
  dst[len] = 0;
  if (!traileryt_base_valida(dst)) dst[0] = 0;
}

#ifdef NV_TPK
// Match vetro-trailer-resolver/address.js:lanAddress() for Tizen 9+ LAN mode
// fallback when loopback is blocked or unavailable.
static int lanIpv4(char *dst, size_t n) {
  struct ifaddrs *lista = NULL, *it;
  int achou = 0;
  dst[0] = 0;
  if (getifaddrs(&lista) != 0 || !lista) return 0;
  for (it = lista; it; it = it->ifa_next) {
    struct sockaddr_in *sa;
    char ip[INET_ADDRSTRLEN];
    if (!it->ifa_addr || it->ifa_addr->sa_family != AF_INET) continue;
    sa = (struct sockaddr_in *)it->ifa_addr;
    if (!inet_ntop(AF_INET, &sa->sin_addr, ip, sizeof ip)) continue;
    if (!strncmp(ip, "127.", 4) || !strncmp(ip, "169.254.", 8)) continue;
    if (!ipv4Local(ip, strlen(ip))) continue;
    snprintf(dst, n, "%s", ip);
    achou = 1;
    break;
  }
  freeifaddrs(lista);
  return achou;
}
#endif

static int testarSaude(const char *base, char *versao, size_t nVersao) {
  char url[192];
  RedePedido req;
  RedeResposta resp;
  int ok = 0;
  if (!traileryt_base_valida(base)) return 0;
  snprintf(url, sizeof url, "%s/health", base);
  memset(&req, 0, sizeof req);
  memset(&resp, 0, sizeof resp);
  req.url = url;
  req.prazo_ms = TR_YT_PROBE_MS;
  req.max_bytes = 16 * 1024;
  if (rede_pedir(&req, &resp) && resp.erro == REDE_OK &&
      resp.status == 200 && resp.corpo &&
      traileryt_ler_saude(resp.corpo, versao, nVersao)) {
    ok = 1;
  }
  rede_resposta_limpar(&resp);
  return ok;
}

static void *fioSondar(void *arg) {
  char cand[2][128];
  char ver[32];
  int nCand = 0, i, achou = 0;
  char baseOk[128];
  (void)arg;
  baseOk[0] = 0;
  ver[0] = 0;

  normalizarEnvBase(getenv("NUVIO_TRAILER_RESOLVER_URL"), cand[0], sizeof cand[0]);
  if (cand[0][0]) {
    nCand = 1;
  }
#ifdef NV_TPK
  else {
    char ip[32];
    snprintf(cand[nCand++], sizeof cand[0], "http://127.0.0.1:%d", TR_YT_PORTA_PADRAO);
    if (lanIpv4(ip, sizeof ip))
      snprintf(cand[nCand++], sizeof cand[0], "http://%s:%d", ip, TR_YT_PORTA_PADRAO);
  }
#endif

  for (i = 0; i < nCand; i++) {
    if (testarSaude(cand[i], ver, sizeof ver)) {
      snprintf(baseOk, sizeof baseOk, "%s", cand[i]);
      achou = 1;
      break;
    }
  }

  pthread_mutex_lock(&trava);
  sondando = 0;
  if (achou) {
    snprintf(baseAtual, sizeof baseAtual, "%s", baseOk);
    disponivel = 1;
    proximaSondaEm = 0;
    backoffAte = 0;
  } else {
    disponivel = 0;
    baseAtual[0] = 0;
    proximaSondaEm = (long)time(NULL) + TR_YT_SONDA_COOLDOWN_S;
  }
  pthread_mutex_unlock(&trava);

  trailerfonte_definir_yt_local(achou);
  if (achou) {
    printf("[trailer] yt-local: ativo em %s%s%s\n", baseOk,
           ver[0] ? " v" : "", ver);
    fflush(stdout);
  }
  return NULL;
}

static int sondaHabilitada(void) {
  char envBase[128];
  normalizarEnvBase(getenv("NUVIO_TRAILER_RESOLVER_URL"), envBase, sizeof envBase);
  if (envBase[0]) return 1;
#ifdef NV_TPK
  return 1;
#else
  return 0;
#endif
}

void traileryt_sondar(void) {
  pthread_t f;
  long agora;
  if (!sondaHabilitada()) return;
  agora = (long)time(NULL);
  pthread_mutex_lock(&trava);
  if (disponivel || sondando || (proximaSondaEm && agora < proximaSondaEm)) {
    pthread_mutex_unlock(&trava);
    return;
  }
  sondando = 1;
  pthread_mutex_unlock(&trava);
  if (pthread_create(&f, NULL, fioSondar, NULL) == 0) {
    pthread_detach(f);
  } else {
    pthread_mutex_lock(&trava);
    sondando = 0;
    proximaSondaEm = agora + TR_YT_SONDA_COOLDOWN_S;
    pthread_mutex_unlock(&trava);
  }
}

int traileryt_disponivel(void) {
  int d;
  pthread_mutex_lock(&trava);
  d = disponivel;
  pthread_mutex_unlock(&trava);
  return d;
}

static void sanitizarLang(const char *src, char *dst, size_t n) {
  size_t i = 0;
  if (!n) return;
  if (src) {
    while (*src && i + 1 < n) {
      unsigned char c = (unsigned char)*src++;
      if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
          (c >= '0' && c <= '9') || c == '-')
        dst[i++] = (char)tolower(c);
      else break;
    }
  }
  dst[i] = 0;
  if (!dst[0]) snprintf(dst, n, "en");
}

static const char *nomeTipo(int tipo) {
  switch (tipo) {
    case TRYT_TIPO_DASH: return "dash";
    case TRYT_TIPO_HLS:  return "hls";
    case TRYT_TIPO_MP4:  return "mp4";
    default:             return "stream";
  }
}

static void *fioBuscar(void *arg) {
  PedidoYt *p = (PedidoYt *)arg;
  char consulta[320];
  char urlRes[1024];
  RedePedido req;
  RedeResposta resp;
  int tipo = TRYT_TIPO_DESCONHECIDO, rateLim = 0, ok = 0, erroTransp = 0;
  long expMs = 0, retryMs = 0, agora;
  EntradaYt *e;

  snprintf(consulta, sizeof consulta, "%s/trailer?v=%s&lang=%s&maxHeight=%d",
           p->base, p->ytId, p->lang, p->maxHeight);
  memset(&req, 0, sizeof req);
  memset(&resp, 0, sizeof resp);
  req.url = consulta;
  req.prazo_ms = TR_YT_PEDIDO_MS;
  req.max_bytes = 64 * 1024;
  urlRes[0] = 0;

  if (rede_pedir(&req, &resp) && resp.erro == REDE_OK) {
    if (resp.status == 200 && resp.corpo) {
      ok = traileryt_ler_resposta(resp.corpo, p->base, urlRes, sizeof urlRes,
                                  &tipo, &expMs, &rateLim, &retryMs);
    } else if (resp.corpo) {
      (void)traileryt_ler_resposta(resp.corpo, p->base, NULL, 0,
                                   NULL, NULL, &rateLim, &retryMs);
    }
    if (resp.status == 429) {
      rateLim = 1;
      if (retryMs <= 0) retryMs = resp.retry_after_s > 0 ? (long)resp.retry_after_s * 1000L : 15000L;
    }
  } else {
    erroTransp = 1;
  }

  agora = (long)time(NULL);
  pthread_mutex_lock(&trava);
  e = reservar(p->ytId);
  e->emVoo = 0;
  e->respondeu = 1;
  e->maxHeight = p->maxHeight;
  if (ok) {
    long ttl = expMs / 1000L - TR_YT_EXPIRA_FOLGA_S;
    if (ttl < 30) ttl = 30;
    if (ttl > TR_YT_EXPIRA_MAX_S) ttl = TR_YT_EXPIRA_MAX_S;
    snprintf(e->url, sizeof e->url, "%s", urlRes);
    e->tipo = tipo;
    e->expira = agora + ttl;
  } else {
    e->url[0] = 0;
    e->tipo = TRYT_TIPO_DESCONHECIDO;
    if (rateLim) {
      long waitS = (retryMs + 999L) / 1000L;
      if (waitS < 5) waitS = 5;
      if (waitS > 300) waitS = 300;
      backoffAte = agora + waitS;
      e->expira = backoffAte;
    } else {
      e->expira = agora + (erroTransp ? 30 : TR_YT_ERRO_TTL_S);
    }
    if (erroTransp) {
      disponivel = 0;
      baseAtual[0] = 0;
      proximaSondaEm = agora + TR_YT_SONDA_COOLDOWN_S;
    }
  }
  pthread_mutex_unlock(&trava);

  if (erroTransp) {
    trailerfonte_definir_yt_local(0);
    printf("[trailer] yt-local: sem resposta (%s), voltando as fontes padrao\n",
           p->ytId);
    fflush(stdout);
  } else if (ok) {
    printf("[trailer] yt-local %s: %s (%dp)\n", p->ytId, nomeTipo(tipo), p->maxHeight);
    fflush(stdout);
  } else {
    printf("[trailer] yt-local %s: indisponivel (http %d%s)\n",
           p->ytId, resp.status, rateLim ? ", backoff" : "");
    fflush(stdout);
  }

  rede_resposta_limpar(&resp);
  free(p);
  return NULL;
}

void traileryt_pedir(const char *ytId, const char *lang, int maxHeight) {
  EntradaYt *e;
  PedidoYt *p;
  pthread_t f;
  long agora;
  int teto;

  if (!traileryt_id_valido(ytId)) return;
  teto = traileryt_qualidade_teto(maxHeight);
  agora = (long)time(NULL);

  pthread_mutex_lock(&trava);
  if (!disponivel || !baseAtual[0]) {
    pthread_mutex_unlock(&trava);
    return;
  }
  e = reservar(ytId);
  if (e->emVoo || (e->respondeu && e->maxHeight == teto && e->expira > agora)) {
    pthread_mutex_unlock(&trava);
    return;
  }
  if (backoffAte && agora < backoffAte) {
    e->emVoo = 0;
    e->respondeu = 1;
    e->url[0] = 0;
    e->tipo = TRYT_TIPO_DESCONHECIDO;
    e->maxHeight = teto;
    e->expira = backoffAte;
    pthread_mutex_unlock(&trava);
    return;
  }
  p = calloc(1, sizeof *p);
  if (!p) {
    pthread_mutex_unlock(&trava);
    return;
  }
  snprintf(p->ytId, sizeof p->ytId, "%s", ytId);
  sanitizarLang(lang, p->lang, sizeof p->lang);
  snprintf(p->base, sizeof p->base, "%s", baseAtual);
  p->maxHeight = teto;
  e->emVoo = 1;
  e->respondeu = 0;
  e->url[0] = 0;
  e->tipo = TRYT_TIPO_DESCONHECIDO;
  e->maxHeight = teto;
  pthread_mutex_unlock(&trava);

  if (pthread_create(&f, NULL, fioBuscar, p) == 0) {
    pthread_detach(f);
  } else {
    free(p);
    pthread_mutex_lock(&trava);
    e = achar(ytId);
    if (e) { e->emVoo = 0; e->respondeu = 1; e->expira = agora + 30; }
    pthread_mutex_unlock(&trava);
  }
}

const char *traileryt_url(const char *ytId, int *tipo) {
  EntradaYt *e;
  const char *r = NULL;
  long agora;
  if (tipo) *tipo = TRYT_TIPO_DESCONHECIDO;
  if (!traileryt_id_valido(ytId)) return NULL;
  agora = (long)time(NULL);
  pthread_mutex_lock(&trava);
  if (disponivel) {
    e = achar(ytId);
    if (e && e->respondeu && e->url[0] && e->expira > agora) {
      r = e->url;
      if (tipo) *tipo = e->tipo;
    }
  }
  pthread_mutex_unlock(&trava);
  return r;
}

int traileryt_respondeu(const char *ytId) {
  EntradaYt *e;
  int r = 1;
  if (!traileryt_id_valido(ytId)) return 1;
  pthread_mutex_lock(&trava);
  if (disponivel) {
    e = achar(ytId);
    r = !e || e->respondeu;
  }
  pthread_mutex_unlock(&trava);
  return r;
}

void traileryt_falhou_url(const char *url) {
  int i;
  long agora;
  if (!url || !url[0]) return;
  agora = (long)time(NULL);
  pthread_mutex_lock(&trava);
  for (i = 0; i < nTab; i++) {
    if (tab[i].url[0] && !strcmp(tab[i].url, url)) {
      tab[i].url[0] = 0;
      tab[i].tipo = TRYT_TIPO_DESCONHECIDO;
      tab[i].respondeu = 1;
      tab[i].expira = agora + TR_YT_FALHA_URL_TTL_S;
    }
  }
  pthread_mutex_unlock(&trava);
}

static const char *hookYtId(int k, int *preferido, const char **nome, int *carregando) {
  int idx = k;
  const char *yt = NULL;
  if (preferido) *preferido = 0;
  if (nome) *nome = NULL;
  if (carregando) *carregando = extras_carregando();
  if (idx >= 0 && idx < extras_n_trailers() && extras_trailer_yt(idx)[0]) {
    yt = extras_trailer_yt(idx);
  } else if (extras_n_trailers() > 0 && extras_trailer_yt(0)[0]) {
    idx = 0;
    yt = extras_trailer_yt(0);
  }
  if (preferido) *preferido = extras_trailer_idioma_preferido(idx >= 0 ? idx : 0);
  if (nome && yt && idx >= 0 && idx < extras_n_trailers())
    *nome = extras_trailer_nome(idx);
  return yt;
}

static void hookPedir(const char *ytId) {
  char lang[16];
  lang[0] = 0;
  extras_trailer_audio_iso(lang);
  traileryt_pedir(ytId, lang, ajustes_trailer_qualidade());
}

static const char *hookUrl(const char *ytId, int *ehMp4) {
  int tipo = TRYT_TIPO_DESCONHECIDO;
  const char *u = traileryt_url(ytId, &tipo);
  if (ehMp4) *ehMp4 = tipo == TRYT_TIPO_MP4;
  return u;
}

void traileryt_registrar(void) {
  static const TrailerYtLocal hooks = {
    traileryt_disponivel,
    hookYtId,
    hookPedir,
    hookUrl,
    traileryt_respondeu,
    traileryt_falhou_url
  };
  trailer_definir_yt_local(&hooks);
}

#endif
