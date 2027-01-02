// Jellyfin client (F11). Contract and limits in jellyfin.h; research in
// docs/plans/media-servers-1.8/README.md; status in
// docs/releases/1.8.0/F11-JELLYFIN-STATUS.md.
//
// Routes are pinned to Jellyfin 10.9+ (the /Items/{id}?userId= item route and
// the POST-only /QuickConnect/Initiate exist there). Older servers answer 404
// on the item route and the title page stays with the row data.
#include "jellyfin.h"
#include "srvprefs.h"
#include "srvsetup.h"
#include "servidores.h"
#include "dados.h"
#include "js.h"
#include "jsraiz.h"
#include "jsw.h"
#include "perfis.h"
#include "srvidx.h"
#include <ctype.h>
#include <errno.h>
#include <limits.h>

// catalogue.c's watched history (issue #617: the server's UserData.Played
// lands here so the watched badge reads it); tests stub it.
extern void cat_historico_definir_tempo(const char *imdb, const char *tipo,
                                        int visto, long long ms);
#include <fcntl.h>
#include <pthread.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <time.h>
#include <unistd.h>
#include <zlib.h>

#ifndef NV_JF_VERSAO
#define NV_JF_VERSAO "1.8.0"
#endif
#define JF_PRAZO_MS 15000u
#define JF_PRAZO_LISTA_MS 20000u
#define JF_CORPO_MAX (4u * 1024u * 1024u)
#define JF_ERR_CORPO_TETO (-1000) /* internal: retry a smaller episode page */
#define JF_QC_INTERVALO_MS 2000u
#define JF_QC_TETO_MS (5u * 60u * 1000u)
#define JF_SESSOES 16
#define JF_FILA_CTL 8
#define JF_FILA_REL 32
#define JF_TAXA_MAX 120000000
#define JF_PAGINA_INDICE 200
#define JF_EPS_BUSCADOS 16
#define JF_EPS_VALIDADE_MS (30u * 60u * 1000u)

// ------------------------------------------------------------ small helpers
long long jf_ticks(double seg) {
  if (!(seg > 0.0)) return 0;
  if (seg > 9.0e11) seg = 9.0e11;          // int64 ticks stay far from overflow
  return (long long)(seg * 10000000.0 + 0.5);
}
double jf_seg(long long ticks) { return ticks > 0 ? (double)ticks / 10000000.0 : 0.0; }

const char *jellyfin_metodo_nome(int m) {
  return m == JF_METODO_DIRETO ? "DirectPlay" : m == JF_METODO_STREAM ? "DirectStream" : "Transcode";
}

static int backendForcado = -1;
void jellyfin_backend_definir(int b) { backendForcado = b; }

JfBackend jellyfin_backend(void) {
  if (backendForcado >= 0) return (JfBackend)backendForcado;
#if defined(__EMSCRIPTEN__)
  return JF_BACKEND_WGT;
#elif defined(NV_ANDROID)
  return JF_BACKEND_ANDROID;
#elif defined(NV_TPK)
  return JF_BACKEND_TPK;
#elif defined(__APPLE__) || defined(NV_LINUX_DESKTOP) || defined(_WIN32)
  return JF_BACKEND_HOST;
#else
  return JF_BACKEND_WEBOS;
#endif
}
const char *jellyfin_backend_nome(JfBackend b) {
  switch (b) {
    case JF_BACKEND_ANDROID: return "Android TV";
    case JF_BACKEND_WEBOS: return "LG webOS";
    case JF_BACKEND_TPK: return "Samsung Tizen";
    case JF_BACKEND_WGT: return "Samsung Tizen web";
    default: return "Desktop";
  }
}

// ------------------------------------------------------------- URL / auth
// Emby serves its API under "<base>/emby/...". The person may type the base
// with or without that suffix: it is stripped here and re-added on every
// request (jf_prefixo), so a single stored base works for both spellings.
int jf_url_normalizar_tipo(int tipo, const char *entrada, char *dst, size_t tam) {
  int e = jf_url_normalizar(entrada, dst, tam);
  if (e == JF_OK && tipo == JF_TIPO_EMBY) {
    size_t n = strlen(dst);
    if (n > 5 && !strcasecmp(dst + n - 5, "/emby")) dst[n - 5] = 0;
  }
  return e;
}

int jf_url_normalizar(const char *entrada, char *dst, size_t tam) {
  const char *p = entrada ? entrada : "", *esquema = "http://", *aut, *fimAut;
  char tmp[600];
  size_t n, i;
  if (!dst || tam < 16) return JF_ERR_ENTRADA;
  dst[0] = 0;
  while (*p == ' ' || *p == '\t') p++;
  n = strlen(p);
  while (n && (p[n - 1] == ' ' || p[n - 1] == '\t')) n--;
  if (!n || n >= sizeof tmp - 8) return JF_ERR_ENTRADA;
  for (i = 0; i < n; i++) {
    unsigned char c = (unsigned char)p[i];
    if (c <= ' ' || c == 127 || c == '"' || c == '\\' || c == '?' || c == '#') return JF_ERR_ENTRADA;
  }
  if (n > 7 && !strncasecmp(p, "http://", 7)) { p += 7; n -= 7; }
  else if (n > 8 && !strncasecmp(p, "https://", 8)) { p += 8; n -= 8; esquema = "https://"; }
  else if (memchr(p, ':', n) && strstr(p, "://")) return JF_ERR_ENTRADA;   // ftp://, file://
  aut = p;
  fimAut = memchr(p, '/', n);
  if (!fimAut) fimAut = p + n;
  if (fimAut == aut || memchr(aut, '@', (size_t)(fimAut - aut))) return JF_ERR_ENTRADA;
  while (n && p[n - 1] == '/') n--;
  if (snprintf(tmp, sizeof tmp, "%s%.*s", esquema, (int)n, p) >= (int)sizeof tmp) return JF_ERR_ENTRADA;
  if (strlen(tmp) >= tam) return JF_ERR_ENTRADA;
  copiar(dst, tam, tmp);
  return JF_OK;
}

// Values inside MediaBrowser="..." pairs: printable, no quotes/commas.
static void campoAuth(char *dst, size_t tam, const char *src) {
  size_t k = 0;
  for (; src && *src && k + 1 < tam; src++) {
    unsigned char c = (unsigned char)*src;
    dst[k++] = (c < 32 || c == 127 || c == '"' || c == ',' || c == '\\' || c >= 128) ? '_' : (char)c;
  }
  dst[k] = 0;
}

const char *jf_prefixo(const JfConta *c) { return c && c->tipo == JF_TIPO_EMBY ? "/emby" : ""; }
const char *jf_tipo_nome(int tipo) { return tipo == JF_TIPO_EMBY ? "Emby" : "Jellyfin"; }

void jf_cabecalho_auth(const JfConta *c, char *dst, size_t tam) {
  char dev[64], devId[96], tok[JF_TOKEN_MAX];
  const char *nome = c && c->tipo == JF_TIPO_EMBY ? "X-Emby-Authorization" : "Authorization";
  campoAuth(dev, sizeof dev, c && c->dispositivoNome[0] ? c->dispositivoNome : jellyfin_backend_nome(jellyfin_backend()));
  campoAuth(devId, sizeof devId, c && c->dispositivoId[0] ? c->dispositivoId : "nuvio");
  campoAuth(tok, sizeof tok, c ? c->token : "");
  if (tok[0])
    snprintf(dst, tam, "%s: MediaBrowser Client=\"Nuvio\", Device=\"%s\", "
             "DeviceId=\"%s\", Version=\"%s\", Token=\"%s\"", nome, dev, devId, NV_JF_VERSAO, tok);
  else
    snprintf(dst, tam, "%s: MediaBrowser Client=\"Nuvio\", Device=\"%s\", "
             "DeviceId=\"%s\", Version=\"%s\"", nome, dev, devId, NV_JF_VERSAO);
  apagarSegredo(tok, sizeof tok);
}

typedef struct {
  int (*cancelado)(void *);
  void *ctx;
  RedeJob *job;
} JfPreparoParar;

static pthread_key_t jfPreparoChave;
static pthread_once_t jfPreparoOnce = PTHREAD_ONCE_INIT;
static void jfPreparoChaveInit(void) { pthread_key_create(&jfPreparoChave, NULL); }

static int jfPedidoInterrompido(void *u) {
  JfPreparoParar *p = u;
  if (!p) return 0;
  if (p->cancelado && p->cancelado(p->ctx)) {
    if (p->job) rede_job_cancelar(p->job);
    return 1;
  }
  return 0;
}

// One request. Logs operation/status/latency only.
static int pedirCancel(const JfConta *c, const char *base, RedeJob *job, const char *metodo,
                       const char *caminho, const char *corpo, const char *operacao,
                       unsigned prazo, RedeResposta *r, int (*cancelado)(void *), void *cancelCtx,
                       size_t maxBytes, int seguir) {
  char url[2048], auth[512 + JF_TOKEN_MAX], tokh[32 + JF_TOKEN_MAX];
  const char *cabs[5];
  int k = 0, emby = c && c->tipo == JF_TIPO_EMBY;
  RedePedido p;
  memset(r, 0, sizeof *r);
  if (!cancelado) {
    pthread_once(&jfPreparoOnce, jfPreparoChaveInit);
    JfPreparoParar *prep = pthread_getspecific(jfPreparoChave);
    if (prep && prep->cancelado) {
      cancelado = jfPedidoInterrompido;
      cancelCtx = prep;
    }
  }
  if (cancelado && cancelado(cancelCtx)) {
    r->erro = REDE_CANCELADO;
    return JF_ERR_CANCELADO;
  }
  if (!(rede_pedido_capacidades() & REDE_CAP_JOB)) return JF_ERR_INDISPONIVEL;
  if (!base || !base[0] || snprintf(url, sizeof url, "%s%s%s", base, jf_prefixo(c), caminho) >= (int)sizeof url)
    return JF_ERR_ENTRADA;
  jf_cabecalho_auth(c, auth, sizeof auth);
  cabs[k++] = "Accept: application/json";
  cabs[k++] = auth;
  tokh[0] = 0;
  if (emby && c->token[0]) {
    // Emby also reads the token from its own header; harmless duplicate of
    // the Token= pair above, and what older Emby builds look for first.
    snprintf(tokh, sizeof tokh, "X-Emby-Token: %s", c->token);
    cabs[k++] = tokh;
  }
  if (corpo) cabs[k++] = "Content-Type: application/json";
  cabs[k] = NULL;
  memset(&p, 0, sizeof p);
  p.metodo = metodo;
  p.url = url;
  p.cabecalhos = cabs;
  p.corpo = corpo;
  p.n_corpo = corpo ? strlen(corpo) : 0;
  p.prazo_ms = prazo ? prazo : JF_PRAZO_MS;
  p.max_bytes = maxBytes ? maxBytes : JF_CORPO_MAX;
  p.seguir = seguir;
  p.mesmo_host = 1;   // a redirect never takes this request to another machine
  p.job = job;
  p.parar = cancelado;
  p.parar_usuario = cancelCtx;
  // #290: the configured personal server may use a self-signed or LAN
  // certificate. Only this server's own origin skips verification (rede.h).
  p.tls_pessoal = 1;
  if (!strncmp(url, "https://", 8)) {
    static int avisado;
    if (!avisado) {
      avisado = 1;
      printf("[%s] TLS: certificado nao verificado (servidor pessoal)\n", emby ? "emby" : "jellyfin");
    }
  }
  rede_pedir(&p, r);
  apagarSegredo(auth, sizeof auth);
  apagarSegredo(tokh, sizeof tokh);
  // The curl code is what tells a certificate refusal (60/51), a missing CA
  // file (77) and a TLS handshake the TV cannot do (35) apart (#290).
  printf("[%s] %s: HTTP %d, %u ms%s", emby ? "emby" : "jellyfin", operacao, r->status, r->ms,
         r->erro == REDE_OK ? "" : r->erro == REDE_CANCELADO || r->erro == REDE_GERACAO
                                   ? " (cancelled)" : " (transport)");
  if (r->erro != REDE_OK && r->erro != REDE_CANCELADO && r->erro != REDE_GERACAO)
    printf(" erro=%d curl=%d %s", (int)r->erro, r->curl_erro, !strncmp(url, "https://", 8) ? "https" : "http");
  printf("\n");
  apagarSegredo(url, sizeof url);   // may carry nothing secret, but cheap
  fflush(stdout);
  int e, retry = r->retry_after_s;
  if (r->erro == REDE_CANCELADO || r->erro == REDE_GERACAO) e = JF_ERR_CANCELADO;
  else if (r->erro == REDE_INDISPONIVEL) e = JF_ERR_INDISPONIVEL;
  else if (r->erro == REDE_LIMITE_CORPO && maxBytes) e = JF_ERR_CORPO_TETO;
  else if (r->erro != REDE_OK) e = JF_ERR_REDE;
  else if (r->status == 401 || r->status == 403) e = JF_ERR_AUTH;
  else if (r->status == 404) e = JF_ERR_EXPIRADO;
  else if (r->status == 429 && !seguir) e = JF_ERR_LIMITE;
  else if (r->status < 200 || r->status >= 300) e = JF_ERR_HTTP;
  else return JF_OK;
  if (r->corpo) apagarSegredo(r->corpo, r->n_corpo);
  rede_resposta_limpar(r);
  r->retry_after_s = retry;
  return e;
}

static int pedir(const JfConta *c, const char *base, RedeJob *job, const char *metodo,
                 const char *caminho, const char *corpo, const char *operacao,
                 unsigned prazo, RedeResposta *r) {
  return pedirCancel(c, base, job, metodo, caminho, corpo, operacao, prazo, r, NULL, NULL, 0, 1);
}

// ----------------------------------------------------------- server/login
static int blocoObjeto(const char *ini, const char *fim, const char *chave,
                       const char **bi, const char **bf) {
  return blocoRaiz(ini, fim, chave, bi, bf) && **bi == '{' && *bf <= fim;
}

static int literalJson(const char *v, const char *fim, const char *literal) {
  size_t n = strlen(literal);
  return v && (size_t)(fim - v) >= n && !memcmp(v, literal, n) &&
         (fim == v + n || strchr(" \r\n\t,}", v[n]));
}

static int boolAio(const char *ini, const char *fim, const char *chave, int padrao) {
  const char *v = valorRaiz(ini, fim, chave);
  if (literalJson(v, fim, "true")) return 1;
  if (literalJson(v, fim, "false")) return 0;
  return padrao;
}

static int urlHttp(const char *url) {
  char origem[300];
  int tls;
  if (!rede_http_origem(url, origem, sizeof origem, &tls) || strpbrk(url, "\"<>")) return 0;
  const char *host = origem + (tls ? 8 : 7);
  if (*host != '[') return 1;
  const char *fim = strchr(host, ']');
  const char *zona = strchr(host, '%');
  const char *endereco = zona && zona < fim ? zona : fim;
  return endereco && memchr(host, ':', (size_t)(endereco - host)) &&
         strspn(host + 1, "0123456789abcdef:.") == (size_t)(endereco - host - 1);
}

static int txtCompleto(const char *ini, const char *fim, const char *chave, char *dst, size_t cap) {
  const char *v = valorRaiz(ini, fim, chave);
  if (!v || *v != '"') return 0;
  for (const char *p = v + 1; p < fim && (size_t)(p - v) <= cap; p++) {
    if (*p == '"') return js_cadeia(v, dst, cap);
    if (*p == '\\') {
      if (fim - p < 2 || (fim - p >= 6 && !memcmp(p, "\\u0000", 6))) return 0;
      p++;
    }
  }
  return 0;
}

static void lerUrl(const char *ini, const char *fim, const char *chave, char *dst, size_t cap) {
  if (!txtCompleto(ini, fim, chave, dst, cap) || !urlHttp(dst)) dst[0] = 0;
}

static void nomeArquivoMidia(const char *caminho, char *dst, size_t cap) {
  const char *fim, *ini;
  size_t n;
  if (!dst || !cap) return;
  dst[0] = 0;
  if (!caminho) return;
  fim = caminho + (urlHttp(caminho) ? strcspn(caminho, "?#") : strlen(caminho));
  while (fim > caminho && (fim[-1] == '/' || fim[-1] == '\\')) fim--;
  for (ini = fim; ini > caminho && ini[-1] != '/' && ini[-1] != '\\'; ini--) {}
  if (fim <= ini) return;
  n = (size_t)(fim - ini);
  if (n >= cap) n = cap - 1;
  memcpy(dst, ini, n);
  dst[n] = 0;
}

void jf_ler_aio(const char *corpo, size_t n, JfAio *out) {
  static const char *const nomes[JF_AIO_FEATURES] = {
    "users", "history", "playedUpTo", "dropped", "refreshVersions", "versions",
    "genreRequired", "fillers", "parties", "reports"
  };
  const char *ai, *af, *bi, *bf;
  memset(out, 0, sizeof *out);
  out->conhecido = 1;
  if (!corpo || !blocoObjeto(corpo, corpo + n, "aiostreams", &ai, &af)) return;
  lerUrl(ai, af, "logo", out->logo, sizeof out->logo);
  lerUrl(ai, af, "configureUrl", out->configureUrl, sizeof out->configureUrl);
  out->pinSignIn = boolAio(ai, af, "pinSignIn", 0);
  out->personal = boolAio(ai, af, "personal", 0);
  if (blocoObjeto(ai, af, "version", &bi, &bf)) {
    txtRaiz(bi, bf, "tag", out->version.tag, sizeof out->version.tag);
    txtRaiz(bi, bf, "channel", out->version.channel, sizeof out->version.channel);
    txtRaiz(bi, bf, "commit", out->version.commit, sizeof out->version.commit);
  }
  if (blocoObjeto(ai, af, "features", &bi, &bf)) {
    for (int i = 0; i < JF_AIO_FEATURES; i++) {
      double v = numRaiz(bi, bf, nomes[i], 0);
      if (v >= 1 && v <= UINT32_MAX && v == (unsigned)v) out->features[i] = (unsigned)v;
    }
  }
}

int jf_aio_tem(const JfConta *c, JfAioFeature feature) {
  return c && (unsigned)feature < JF_AIO_FEATURES && c->aio.features[feature] == 1u;
}

int jf_publico(const char *base, RedeJob *job, JfConta *c) {
  RedeResposta r;
  char id[64] = "", nome[96] = "", ver[24] = "", prod[64] = "";
  JfConta publico = {.tipo = c->tipo};
  int e = pedir(&publico, base, job, "GET", "/System/Info/Public", NULL, "server check", 0, &r);
  if (e == JF_ERR_EXPIRADO) return JF_ERR_FORMATO;   // 404: not this kind of server root
  if (e) return e;
  txtRaiz(r.corpo, r.corpo + r.n_corpo, "Id", id, sizeof id);
  txtRaiz(r.corpo, r.corpo + r.n_corpo, "ServerName", nome, sizeof nome);
  txtRaiz(r.corpo, r.corpo + r.n_corpo, "Version", ver, sizeof ver);
  txtRaiz(r.corpo, r.corpo + r.n_corpo, "ProductName", prod, sizeof prod);
  {
    char limpo[40];
    // The two servers answer the same route and each also answers the other's
    // prefix (Jellyfin keeps a legacy /emby alias): the product name decides,
    // so a Jellyfin address typed into the Emby row (or the reverse) is refused
    // instead of silently signing in against the wrong contract.
    { char *q; for (q = prod; *q; q++) if (*q >= 'A' && *q <= 'Z') *q = (char)(*q + 32);
      if (c->tipo == JF_TIPO_EMBY ? strstr(prod, "jellyfin") != NULL : strstr(prod, "emby") != NULL)
        { rede_resposta_limpar(&r); return JF_ERR_FORMATO; } }
    if (!jfid_hex_limpo(id, limpo, 32) || strlen(limpo) < JFID_TAG) {
      rede_resposta_limpar(&r);
      return JF_ERR_FORMATO;
    }
    if (strcmp(c->servidorId, limpo)) { c->playback = (SrvPlayback){0}; c->aioUsuarioLegado[0] = 0; }
    copiar(c->servidorId, sizeof c->servidorId, limpo);
  }
  if (c->base != base) copiar(c->base, sizeof c->base, base);
  copiar(c->servidorNome, sizeof c->servidorNome, nome);
  copiar(c->versao, sizeof c->versao, ver);
  jf_ler_aio(r.corpo, r.n_corpo, &c->aio);
  rede_resposta_limpar(&r);
  return JF_OK;
}

int jf_qc_habilitado(const JfConta *c, RedeJob *job) {
  RedeResposta r;
  if (c->tipo == JF_TIPO_EMBY) return 0;   // Emby has no Quick Connect: user + password only
  int e = pedir(c, c->base, job, "GET", "/QuickConnect/Enabled", NULL, "quick connect enabled", 0, &r), sim;
  if (e == JF_ERR_EXPIRADO) return 0;   // 404 on servers without the feature
  if (e) return e;
  sim = r.corpo && !strncmp(r.corpo + strspn(r.corpo, " \r\n\t"), "true", 4);
  rede_resposta_limpar(&r);
  return sim;
}

int jf_qc_iniciar(const JfConta *c, RedeJob *job, char *segredo, size_t ns, char *codigo, size_t nc) {
  RedeResposta r;
  if (c->tipo == JF_TIPO_EMBY) return JF_ERR_QC_DESLIGADO;
  int e = pedir(c, c->base, job, "POST", "/QuickConnect/Initiate", NULL, "quick connect initiate", 0, &r);
  if (e == JF_ERR_AUTH) return JF_ERR_QC_DESLIGADO;   // 401 when disabled
  if (e) return e;
  segredo[0] = codigo[0] = 0;
  txtRaiz(r.corpo, r.corpo + r.n_corpo, "Secret", segredo, ns);
  txtRaiz(r.corpo, r.corpo + r.n_corpo, "Code", codigo, nc);
  apagarSegredo(r.corpo, r.n_corpo);
  rede_resposta_limpar(&r);
  return segredo[0] && codigo[0] ? JF_OK : JF_ERR_FORMATO;
}

// Stock Jellyfin sends hex; AIOStreams sends URL-safe base64 ('-' and '_'),
// which also goes unescaped in the ?secret= query.
static int segredoValido(const char *s) {
  size_t n = 0;
  for (; s && *s; s++, n++)
    if (!((*s >= '0' && *s <= '9') || (*s >= 'a' && *s <= 'z') || (*s >= 'A' && *s <= 'Z') ||
          *s == '-' || *s == '_')) return 0;
  return n > 0 && n <= 128;
}

int jf_qc_conferir(const JfConta *c, RedeJob *job, const char *segredo) {
  RedeResposta r;
  char caminho[200];
  int e, ok;
  if (!segredoValido(segredo)) return JF_ERR_ENTRADA;
  snprintf(caminho, sizeof caminho, "/QuickConnect/Connect?secret=%s", segredo);
  e = pedir(c, c->base, job, "GET", caminho, NULL, "quick connect poll", 0, &r);
  apagarSegredo(caminho, sizeof caminho);
  if (e) return e;
  ok = boolRaiz(r.corpo, r.corpo + r.n_corpo, "Authenticated", 0);
  apagarSegredo(r.corpo, r.n_corpo);
  rede_resposta_limpar(&r);
  return ok;
}

// Parses an AuthenticateBy* answer (same shape on Jellyfin and Emby). Wipes
// the buffer: it holds the access token.
int jf_ler_autenticacao(JfConta *c, char *corpo, size_t n) {
  const char *ui, *uf, *v;
  int nul = 0;
  // Leave room for a complete UTF-8 character beyond the accepted limit;
  // the JSON decoder may otherwise discard a partially fitting escape.
  char tok[JF_TOKEN_MAX + 4] = "", uid[64] = "", nome[96] = "", limpo[40];
  v = valorRaiz(corpo, corpo + n, "AccessToken");
  if (v && *v == '"') {
    for (v++; v < corpo + n && *v && *v != '"'; v++) {
      if (*v == '\\' && v + 1 < corpo + n) {
        if (corpo + n - v >= 6 && !memcmp(v, "\\u0000", 6)) nul = 1;
        v++;
      }
    }
  }
  txtRaiz(corpo, corpo + n, "AccessToken", tok, sizeof tok);
  if (blocoRaiz(corpo, corpo + n, "User", &ui, &uf)) {
    txtRaiz(ui, uf, "Id", uid, sizeof uid);
    txtRaiz(ui, uf, "Name", nome, sizeof nome);
  }
  apagarSegredo(corpo, n);
  if (nul || !tok[0] || strlen(tok) >= sizeof c->token || !jfid_hex_limpo(uid, limpo, 32)) {
    apagarSegredo(tok, sizeof tok);
    return JF_ERR_FORMATO;
  }
  copiar(c->token, sizeof c->token, tok);
  copiar(c->usuarioId, sizeof c->usuarioId, limpo);
  copiar(c->usuarioNome, sizeof c->usuarioNome, nome);
  apagarSegredo(tok, sizeof tok);
  return JF_OK;
}
static int lerAutenticacao(JfConta *c, RedeResposta *r) {
  return jf_ler_autenticacao(c, r->corpo, r->n_corpo);
}

int jf_qc_autenticar(JfConta *c, RedeJob *job, const char *segredo) {
  RedeResposta r;
  Jsw w;
  int e;
  if (!segredoValido(segredo)) return JF_ERR_ENTRADA;
  jsw_iniciar(&w);
  jsw_obj_ini(&w); jsw_cs(&w, "Secret", segredo); jsw_obj_fim(&w);
  if (!jsw_texto_final(&w)) { jsw_livre(&w); return JF_ERR_ENTRADA; }
  e = pedir(c, c->base, job, "POST", "/Users/AuthenticateWithQuickConnect", jsw_texto_final(&w),
            "quick connect sign-in", 0, &r);
  if (w.p) apagarSegredo(w.p, w.cap);
  jsw_livre(&w);
  if (e) return e;
  e = lerAutenticacao(c, &r);
  rede_resposta_limpar(&r);
  return e;
}

int jf_autenticar_senha(JfConta *c, RedeJob *job, const char *usuario, char *senha) {
  RedeResposta r;
  Jsw w;
  int e;
  if (!usuario || !*usuario || strlen(usuario) > 128 || !senha || strlen(senha) > 256) {
    if (senha) apagarSegredo(senha, strlen(senha));
    return JF_ERR_ENTRADA;
  }
  jsw_iniciar(&w);
  jsw_obj_ini(&w); jsw_cs(&w, "Username", usuario); jsw_cs(&w, "Pw", senha); jsw_obj_fim(&w);
  apagarSegredo(senha, strlen(senha));
  if (!jsw_texto_final(&w)) { if (w.p) apagarSegredo(w.p, w.cap); jsw_livre(&w); return JF_ERR_ENTRADA; }
  e = pedir(c, c->base, job, "POST", "/Users/AuthenticateByName", jsw_texto_final(&w),
            "password sign-in", 0, &r);
  if (w.p) apagarSegredo(w.p, w.cap);
  jsw_livre(&w);
  if (e) return e;
  e = lerAutenticacao(c, &r);
  rede_resposta_limpar(&r);
  return e;
}

static int contaAutenticada(const JfConta *c) {
  return c && c->base[0] && c->token[0] && c->usuarioId[0];
}

int jf_ler_aio_usuarios(const JfConta *c, const char *corpo, size_t nCorpo,
                        JfAioUsuario *out, int max) {
  if (!c || !corpo || !out || max <= 0) return JF_ERR_ENTRADA;
  const char *p = corpo + strspn(corpo, " \t\r\n"), *fim;
  if (p >= corpo + nCorpo || *p != '[' || !(fim = js_fim(p)) || fim > corpo + nCorpo)
    return JF_ERR_FORMATO;
  int n = 0;
  for (p = elemento(p + 1, fim); p; p = elemento(p, fim)) {
    const char *ini = p, *ui, *uf;
    p = depoisElemento(p);
    if (!p || p > fim) return JF_ERR_FORMATO;
    if (*ini != '{' || !blocoObjeto(ini, p, "user", &ui, &uf)) continue;
    JfAioUsuario u = {0};
    char id[64], needs[32];
    if (!txtCompleto(ui, uf, "Id", id, sizeof id) || !jfid_hex_limpo(id, u.id, 32)) continue;
    u.hidden = boolAio(ini, p, "hidden", -1);
    if (u.hidden < 0 || (u.hidden && strcmp(u.id, c->usuarioId))) continue;
    const char *need = valorRaiz(ini, p, "needs");
    if (literalJson(need, p, "null")) u.needs = JF_AIO_NENHUM;
    else if (txtCompleto(ini, p, "needs", needs, sizeof needs)) {
      if (!strcmp(needs, "pin")) u.needs = JF_AIO_PIN;
      else if (!strcmp(needs, "password")) u.needs = JF_AIO_SENHA;
      else if (!strcmp(needs, "password-pin")) u.needs = JF_AIO_SENHA_PIN;
      else continue;
    } else continue;
    txtRaiz(ui, uf, "Name", u.nome, sizeof u.nome);
    lerUrl(ini, p, "avatar", u.avatar, sizeof u.avatar);
    if (u.hidden) {
      memset(out, 0, sizeof *out * (size_t)n);
      out[0] = u;
      return 1;
    }
    if (n < max) out[n++] = u;
  }
  return n;
}

static int pedirAio(const JfConta *c, RedeJob *job, const char *metodo, const char *caminho,
                    const char *corpo, const char *operacao, RedeResposta *r) {
  return pedirCancel(c, c->base, job, metodo, caminho, corpo, operacao, 0, r, NULL, NULL, 0, 0);
}

int jf_aio_usuarios(const JfConta *c, RedeJob *job, JfAioUsuario *out, int max) {
  RedeResposta r;
  if (!jf_aio_tem(c, JF_AIO_USERS)) return JF_ERR_FEATURE;
  if (!contaAutenticada(c) || !out || max <= 0) return JF_ERR_ENTRADA;
  int e = pedirAio(c, job, "GET", "/AIOStreams/Users", NULL, "AIO users", &r);
  if (e) return e;
  int n = jf_ler_aio_usuarios(c, r.corpo, r.n_corpo, out, max);
  rede_resposta_limpar(&r);
  return n;
}

int jf_aio_token(const JfConta *c, RedeJob *job, const char *id, char *senha,
                 JfConta *out, int *retryAfter) {
  size_t n = senha ? strlen(senha) : 0;
  int e = JF_ERR_ENTRADA;
  char limpo[40];
  Jsw w;
  jsw_iniciar(&w);
  if (retryAfter) *retryAfter = 0;
  if (out && out != c) apagarSegredo(out, sizeof *out);
  if (!jf_aio_tem(c, JF_AIO_USERS)) e = JF_ERR_FEATURE;
  else if (out && out != c && contaAutenticada(c) && senha && n <= 256 && jfid_hex_limpo(id, limpo, 32)) {
    // Allocate the worst-case escaped body before copying any secret so the
    // JSON writer never reallocates a buffer containing a password or PIN.
    w.cap = sizeof limpo + 32 + 6 * n;
    w.p = malloc(w.cap);
    if (w.p) {
      jsw_obj_ini(&w);
      jsw_cs(&w, "UserId", limpo);
      jsw_cs(&w, "Pw", senha);
      jsw_obj_fim(&w);
      e = JF_OK;
    } else e = JF_ERR_REDE;
  }
  if (senha) apagarSegredo(senha, n);
  if (e) return e;
  RedeResposta r;
  e = pedirAio(c, job, "POST", "/AIOStreams/Token", jsw_texto_final(&w), "AIO switch user", &r);
  apagarSegredo(w.p, w.cap);
  jsw_livre(&w);
  if (e) {
    if (retryAfter && e == JF_ERR_LIMITE) *retryAfter = r.retry_after_s;
    return e;
  }
  char servidor[64] = "", sid[40];
  int temServidor = txtRaiz(r.corpo, r.corpo + r.n_corpo, "ServerId", servidor, sizeof servidor);
  e = lerAutenticacao(out, &r);
  rede_resposta_limpar(&r);
  if (!e && (strcmp(out->usuarioId, limpo) ||
      (strcmp(c->usuarioId, limpo) && !strcmp(out->token, c->token)) ||
      (temServidor && (!jfid_hex_limpo(servidor, sid, 32) || strcmp(sid, c->servidorId)))))
    e = JF_ERR_FORMATO;
  if (!e && rede_job_estado(job) != REDE_OK) e = JF_ERR_CANCELADO;
  if (!e) {
    JfConta conta = *c;
    memcpy(conta.token, out->token, sizeof conta.token);
    copiar(conta.usuarioId, sizeof conta.usuarioId, out->usuarioId);
    copiar(conta.usuarioNome, sizeof conta.usuarioNome, out->usuarioNome);
    if (strcmp(c->usuarioId, conta.usuarioId)) {
      if (!conta.aioUsuarioLegado[0])
        copiar(conta.aioUsuarioLegado, sizeof conta.aioUsuarioLegado, c->usuarioId);
      conta.bibliotecas[0] = 0;
      apagarSegredo(conta.connectUser, sizeof conta.connectUser);
      apagarSegredo(conta.connectKey, sizeof conta.connectKey);
    }
    *out = conta;
    apagarSegredo(&conta, sizeof conta);
  } else apagarSegredo(out, sizeof *out);
  return e;
}

int jf_sair(const JfConta *c, RedeJob *job) {
  RedeResposta r;
  int e = pedir(c, c->base, job, "POST", "/Sessions/Logout", "{}", "sign out", 5000, &r);
  if (!e) rede_resposta_limpar(&r);
  return e;
}

// ----------------------------------------------------------- catalogue
static void imagem(const JfConta *c, const char *item, const char *tipo, const char *tag,
                   const char *tamanho, char *dst, size_t tam) {
  dst[0] = 0;
  if (!tag || !tag[0]) return;
  // Image routes are anonymous on Jellyfin: no token in poster URLs, so the
  // texture cache and the catalogue cache never hold a credential.
  snprintf(dst, tam, "%s%s/Items/%s/Images/%s?%s&quality=90&tag=%s", c->base, jf_prefixo(c), item, tipo,
           tamanho, tag);
}

static const char *prefixoId(const JfConta *c) {
  return c->tipo == JF_TIPO_EMBY ? JFID_PREFIXO_EMBY : JFID_PREFIXO;
}

static int itemPrivado(const JfConta *c, const char *privado, char item[JFID_ITEM + 1]) {
  char tag[JFID_TAG + 1];
  if (!contaAutenticada(c) || !jfid_partes_p(prefixoId(c), privado, tag, item)) return JF_ERR_ENTRADA;
  return strncmp(c->servidorId, tag, JFID_TAG) ? JF_ERR_OUTRO_SERVIDOR : JF_OK;
}

int jf_aio_played_up_to(const JfConta *c, RedeJob *job, const char *episodio) {
  char item[JFID_ITEM + 1], caminho[80];
  RedeResposta r;
  if (!jf_aio_tem(c, JF_AIO_PLAYED_UP_TO)) return JF_ERR_FEATURE;
  int e = itemPrivado(c, episodio, item);
  if (e) return e;
  snprintf(caminho, sizeof caminho, "/AIOStreams/PlayedUpTo/%s", item);
  e = pedirAio(c, job, "POST", caminho, NULL, "AIO played up to", &r);
  if (e) return e;
  e = r.status == 204 ? JF_OK : JF_ERR_FORMATO;
  rede_resposta_limpar(&r);
  return e;
}

void jf_ler_user_data(const char *corpo, size_t n, JfUserData *out) {
  *out = (JfUserData){-1, -1, -1};
  if (!corpo) return;
  const char *fim = corpo + n;
  out->played = (signed char)boolAio(corpo, fim, "Played", -1);
  out->favorite = (signed char)boolAio(corpo, fim, "IsFavorite", -1);
  out->likes = (signed char)boolAio(corpo, fim, "Likes", -1);
}

static void lerUserDataItem(const char *ini, const char *fim, JfUserData *out) {
  const char *bi, *bf;
  if (blocoObjeto(ini, fim, "UserData", &bi, &bf)) jf_ler_user_data(bi, (size_t)(bf - bi), out);
  else jf_ler_user_data(NULL, 0, out);
}

// ProviderIds of one item. The key spelling varies ("Imdb", "IMDB", "imdb"
// between servers, plugins and versions); values are strings on Jellyfin and
// Emby. Only well-formed ids are kept: "tt" + digits, positive numbers.
static int idProvedor(const char *bi, const char *bf, const char *const *chaves, char *dst, size_t tam) {
  for (; *chaves; chaves++) if (txtRaiz(bi, bf, *chaves, dst, tam) && dst[0]) return 1;
  dst[0] = 0;
  return 0;
}
void jf_ler_ids(const char *ini, const char *fim, char imdb[12], long *tmdb, long *tvdb) {
  static const char *const kImdb[] = { "Imdb", "IMDB", "imdb", NULL };
  static const char *const kTmdb[] = { "Tmdb", "TMDB", "tmdb", NULL };
  static const char *const kTvdb[] = { "Tvdb", "TVDB", "tvdb", NULL };
  const char *bi, *bf;
  char v[32];
  imdb[0] = 0; *tmdb = 0; *tvdb = 0;
  if (!blocoRaiz(ini, fim, "ProviderIds", &bi, &bf)) return;
  if (idProvedor(bi, bf, kImdb, v, sizeof v) && v[0] == 't' && v[1] == 't' && strlen(v) < 12 &&
      v[2] && strspn(v + 2, "0123456789") == strlen(v + 2))
    copiar(imdb, 12, v);
  if (idProvedor(bi, bf, kTmdb, v, sizeof v) && strspn(v, "0123456789") == strlen(v) && strlen(v) < 10)
    *tmdb = atol(v);
  if (idProvedor(bi, bf, kTvdb, v, sizeof v) && strspn(v, "0123456789") == strlen(v) && strlen(v) < 10)
    *tvdb = atol(v);
}

// `canonico`: a Home row item that has an IMDb or TMDB id IS that catalogue
// title ("tt..." / "tmdb:..."): it gets the normal title page, Trakt and the
// Nuvio account, and the server copy reaches it as a source (srvidx). Without
// an external id it keeps the opaque server id and its isolation.
static int itemDeEx(const JfConta *c, const char *ini, const char *fim, CatItem *it, int canonico) {
  char id[64] = "", tipo[24] = "", limpo[40], tag[64], imdb[12];
  const char *bi, *bf;
  double ano, ticks;
  long tmdb, tvdb;
  memset(it, 0, sizeof *it);
  txtRaiz(ini, fim, "Id", id, sizeof id);
  txtRaiz(ini, fim, "Type", tipo, sizeof tipo);
  if (!jfid_hex_limpo(id, limpo, 32)) return 0;
  if (!strcmp(tipo, "Movie")) copiar(it->tipo, sizeof it->tipo, "movie");
  else if (!strcmp(tipo, "Series") || !strcmp(tipo, "Episode")) copiar(it->tipo, sizeof it->tipo, "series");
  else if (!strcmp(tipo, "BoxSet")) copiar(it->tipo, sizeof it->tipo, "group");
  else if (!strcmp(tipo, "Playlist")) copiar(it->tipo, sizeof it->tipo, "list");
  else return 0;
  jf_ler_ids(ini, fim, imdb, &tmdb, &tvdb);
  if (canonico && it->tipo[0] != 'g' && it->tipo[0] != 'l' && imdb[0]) copiar(it->imdb, sizeof it->imdb, imdb);
  else if (canonico && it->tipo[0] != 'g' && it->tipo[0] != 'l' && tmdb > 0) snprintf(it->imdb, sizeof it->imdb, "tmdb:%ld", tmdb);
  else if (!jfid_montar_p(prefixoId(c), it->imdb, sizeof it->imdb, c->servidorId, limpo)) return 0;
  txtRaiz(ini, fim, "Name", it->titulo, sizeof it->titulo);
  txtRaiz(ini, fim, "Overview", it->sinopse, sizeof it->sinopse);
  txtRaiz(ini, fim, "OfficialRating", it->classificacao, sizeof it->classificacao);
  ano = numRaiz(ini, fim, "ProductionYear", 0);
  ticks = numRaiz(ini, fim, "RunTimeTicks", 0);
  if (ano > 0 && ticks > 0 && it->tipo[0] == 'm')
    snprintf(it->meta, sizeof it->meta, "%d · %d min", (int)ano, (int)(jf_seg((long long)ticks) / 60.0 + 0.5));
  else if (ano > 0) snprintf(it->meta, sizeof it->meta, "%d", (int)ano);
  { double r = numRaiz(ini, fim, "CommunityRating", 0);
    if (r > 0 && r <= 10) it->nota = (int)(r * 10.0 + 0.5); }
  if (blocoRaiz(ini, fim, "Genres", &bi, &bf)) {
    const char *p = bi + 1;
    size_t k = 0;
    while ((p = elemento(p, bf)) != NULL) {
      char g[64];
      if (*p == '"' && js_cadeia(p, g, sizeof g) && k + strlen(g) + 4 < sizeof it->genero) {
        k += (size_t)snprintf(it->genero + k, sizeof it->genero - k, "%s%s", k ? " · " : "", g);
      }
      p = depoisElemento(p);
    }
  }
  tag[0] = 0;
  if (blocoRaiz(ini, fim, "ImageTags", &bi, &bf)) {
    if (txtRaiz(bi, bf, "Primary", tag, sizeof tag))
      imagem(c, limpo, "Primary", tag, "maxHeight=600", it->poster, sizeof it->poster);
    tag[0] = 0;
    if (txtRaiz(bi, bf, "Logo", tag, sizeof tag))
      imagem(c, limpo, "Logo", tag, "maxWidth=600", it->logo, sizeof it->logo);
  }
  if (blocoRaiz(ini, fim, "BackdropImageTags", &bi, &bf)) {
    const char *p = elemento(bi + 1, bf);
    tag[0] = 0;
    if (p && *p == '"' && js_cadeia(p, tag, sizeof tag)) {
      imagem(c, limpo, "Backdrop", tag, "maxWidth=1280", it->backdrop, sizeof it->backdrop);
      copiar(it->backdropCatalogo, sizeof it->backdropCatalogo, it->backdrop);
    }
  }
  lerUserDataItem(ini, fim, &it->servidorUserData);
  if (blocoObjeto(ini, fim, "UserData", &bi, &bf)) {
    char data[64] = "";
    double pct = numRaiz(bi, bf, "PlayedPercentage", 0);
    double pos = numRaiz(bi, bf, "PlaybackPositionTicks", 0);
    if (txtRaiz(bi, bf, "LastPlayedDate", data, sizeof data))
      it->retomadoMs = srvidx_iso(data) * 1000LL;
    if (pct <= 0 && ticks > pos && pos > 0) pct = pos * 100.0 / ticks;
    if (pct > 0 && pct < 100) it->progresso = (int)pct;
    if (pos > 0 && ticks > pos) it->restanteMin = (int)(jf_seg((long long)(ticks - pos)) / 60.0 + 0.5);
  }
  if (!strcmp(tipo, "Episode")) {
    char serie[40];
    if (!txtRaiz(ini, fim, "SeriesId", serie, sizeof serie) ||
        !jfid_hex_limpo(serie, limpo, 32) ||
        !jfid_montar_p(prefixoId(c), it->imdb, sizeof it->imdb, c->servidorId, limpo)) return 0;
    copiar(it->nomeEpisodio, sizeof it->nomeEpisodio, it->titulo);
    txtRaiz(ini, fim, "SeriesName", it->titulo, sizeof it->titulo);
    it->temporada = (int)numRaiz(ini, fim, "ParentIndexNumber", 0);
    it->episodio = (int)numRaiz(ini, fim, "IndexNumber", 0);
  }
  copiar(it->origem, sizeof it->origem, c->tipo == JF_TIPO_EMBY ? "emby" : "jellyfin");
  return 1;
}
static int itemDe(const JfConta *c, const char *ini, const char *fim, CatItem *it) {
  return itemDeEx(c, ini, fim, it, 0);
}

// Emby has no /UserViews; its per-user views route is /Users/{id}/Views.
int jf_ler_bibliotecas(const char *corpo, size_t nCorpo, JfBiblioteca *out, int max) {
  const char *ai, *af, *p;
  int n = 0;
  if (blocoRaiz(corpo, corpo + nCorpo, "Items", &ai, &af)) {
    p = ai + 1;
    while (n < max && (p = elemento(p, af)) != NULL) {
      const char *f = depoisElemento(p);
      char id[64] = "", nome[96] = "", col[32] = "", limpo[40];
      if (!f) break;
      if (*p == '{') {
        txtRaiz(p, f, "Id", id, sizeof id);
        txtRaiz(p, f, "Name", nome, sizeof nome);
        txtRaiz(p, f, "CollectionType", col, sizeof col);
        // Mixed libraries have no CollectionType; catalog servers use boxsets/mixed.
        if (jfid_hex_limpo(id, limpo, 32) && (!strcmp(col, "movies") || !strcmp(col, "tvshows") ||
                                              !strcmp(col, "boxsets") || !strcmp(col, "mixed") || !col[0])) {
          const char *bi, *bf;
          memset(&out[n], 0, sizeof out[n]);
          copiar(out[n].id, sizeof out[n].id, limpo);
          copiar(out[n].nome, sizeof out[n].nome, nome);
          copiar(out[n].tipo, sizeof out[n].tipo, strcmp(col, "tvshows") ? "movie" : "series");
          if (blocoObjeto(p, f, "aiostreams", &bi, &bf))
            out[n].genreRequired = boolAio(bi, bf, "genreRequired", 0);
          n++;
        }
      }
      p = f;
    }
  }
  return n;
}

int jf_por_fileira(int nBibliotecas) {
  int p = nBibliotecas > 0 ? JF_ITENS_MAX / nBibliotecas : JF_POR_FILEIRA;
  return p > JF_POR_FILEIRA ? JF_POR_FILEIRA : p < 1 ? 1 : p;
}

int jf_bibliotecas(const JfConta *c, RedeJob *job, JfBiblioteca *out, int max) {
  RedeResposta r;
  char caminho[160];
  int n, e;
  if (c->tipo == JF_TIPO_EMBY) snprintf(caminho, sizeof caminho, "/Users/%s/Views", c->usuarioId);
  else snprintf(caminho, sizeof caminho, "/UserViews?userId=%s", c->usuarioId);
  e = pedir(c, c->base, job, "GET", caminho, NULL, "libraries", JF_PRAZO_LISTA_MS, &r);
  if (e) return e;
  n = jf_ler_bibliotecas(r.corpo, r.n_corpo, out, max);
  rede_resposta_limpar(&r);
  return n;
}

static int jf_ler_itensEx(const JfConta *c, const char *corpo, size_t nCorpo, CatItem *out, int max,
                 int *total, int *raw) {
  if (raw) *raw = 0;
  const char *ai, *af, *p;
  int n = 0;
  if (total) *total = (int)numRaiz(corpo, corpo + nCorpo, "TotalRecordCount", 0);
  if (blocoRaiz(corpo, corpo + nCorpo, "Items", &ai, &af)) {
    p = ai + 1;
    while (n < max && (p = elemento(p, af)) != NULL) {
      const char *f = depoisElemento(p);
      if (!f) break;
      if (raw) (*raw)++;
      if (*p == '{' && itemDeEx(c, p, f, &out[n], 1)) n++;
      p = f;
    }
  }
  return n;
}

int jf_ler_itens(const JfConta *c, const char *corpo, size_t n, CatItem *out, int max, int *total) {
  return jf_ler_itensEx(c, corpo, n, out, max, total, NULL);
}

static int jf_itensEx(const JfConta *c, RedeJob *job, const char *bib, int inicio, int limite,
             CatItem *out, int max, int *total, int *raw);

static int urlComponente(const char *valor, char *out, size_t cap) {
  size_t n = 0;
  const unsigned char *p = (const unsigned char *)(valor ? valor : "");
  for (; *p; p++) {
    if (n + 3 >= cap) return 0;
    if ((*p >= 'a' && *p <= 'z') || (*p >= 'A' && *p <= 'Z') ||
        (*p >= '0' && *p <= '9') || *p == '-' || *p == '_' || *p == '.' || *p == '~')
      out[n++] = (char)*p;
    else {
      snprintf(out + n, cap - n, "%%%02X", *p);
      n += 3;
    }
  }
  out[n] = 0;
  return 1;
}

static int itensDaBiblioteca(const JfConta *c, RedeJob *job, const char *bib,
                             const char *genero, const char *busca, int order, int colecoes,
                             int inicio, int limite, CatItem *out, int max, int *total, int *raw) {
  RedeResposta r;
  char caminho[1536], limpo[40], raiz[96], genre[385], search[385];
  if (total) *total = 0;
  if (!jfid_hex_limpo(bib, limpo, 32) || inicio < 0 || limite <= 0 ||
      !urlComponente(genero, genre, sizeof genre) || !urlComponente(busca, search, sizeof search))
    return JF_ERR_ENTRADA;
  if (limite > 100) limite = 100;
  if (c->tipo == JF_TIPO_EMBY) snprintf(raiz, sizeof raiz, "/Users/%s/Items?", c->usuarioId);
  else snprintf(raiz, sizeof raiz, "/Items?userId=%s&", c->usuarioId);
  snprintf(caminho, sizeof caminho,
           "%sParentId=%s&Recursive=true&IncludeItemTypes=%s"
           "&SortBy=%s&SortOrder=%s&Genres=%s&Fields=Overview,Genres,ProviderIds"
           "&EnableImageTypes=Primary,Backdrop,Logo&ImageTypeLimit=1&EnableUserData=true"
           "&StartIndex=%d&Limit=%d%s%s", raiz, limpo, colecoes ? "Movie,Series,BoxSet" : "Movie,Series",
           (const char *[]){"DateCreated,SortName", "SortName", "ProductionYear,SortName", "CommunityRating,SortName"}[order],
           order == 1 ? "Ascending" : "Descending", genre, inicio, limite, search[0] ? "&SearchTerm=" : "", search);
  int e = pedir(c, c->base, job, "GET", caminho, NULL, "library items", JF_PRAZO_LISTA_MS, &r);
  if (e) return e;
  int n = jf_ler_itensEx(c, r.corpo, r.n_corpo, out, max, total, raw);
  rede_resposta_limpar(&r);
  return n;
}

int jf_generos(const JfConta *c, RedeJob *job, const char *biblioteca, JfGenero *out, int max) {
  char id[40], caminho[160];
  RedeResposta r;
  if (!jf_aio_tem(c, JF_AIO_GENRE_REQUIRED)) return JF_ERR_FEATURE;
  if (!contaAutenticada(c) || !jfid_hex_limpo(biblioteca, id, 32) || !out || max <= 0)
    return JF_ERR_ENTRADA;
  snprintf(caminho, sizeof caminho, "/Genres?ParentId=%s&UserId=%s", id, c->usuarioId);
  int e = pedirAio(c, job, "GET", caminho, NULL, "library genres", &r), n = 0;
  if (e) return e;
  const char *ai, *af;
  if (!blocoRaiz(r.corpo, r.corpo + r.n_corpo, "Items", &ai, &af) || *ai != '[') n = JF_ERR_FORMATO;
  else for (const char *p = ai + 1; n < max && (p = elemento(p, af)); ) {
    const char *f = depoisElemento(p);
    if (!f || f > af) break;
    JfGenero g = {0};
    char bruto[64];
    if (*p == '{' && txtCompleto(p, f, "Name", g.nome, sizeof g.nome) &&
        txtCompleto(p, f, "Id", bruto, sizeof bruto) && jfid_hex_limpo(bruto, g.id, 32)) out[n++] = g;
    p = f;
  }
  rede_resposta_limpar(&r);
  return n;
}

int jf_itens_filtrar(const JfConta *c, RedeJob *job, const JfBiblioteca *bib, const char *genero,
                     const char *busca, int inicio, int limite, CatItem *out, int max, int *total) {
  if (!contaAutenticada(c) || !bib || !out || max <= 0 ||
      (bib->genreRequired && (!genero || !*genero))) return JF_ERR_ENTRADA;
  if (bib->genreRequired && !jf_aio_tem(c, JF_AIO_GENRE_REQUIRED)) return JF_ERR_FEATURE;
  return itensDaBiblioteca(c, job, bib->id, genero, busca, 0, 1, inicio, limite, out, max, total, NULL);
}

int jf_itens(const JfConta *c, RedeJob *job, const char *bib, int inicio, int limite,
             CatItem *out, int max, int *total) {
  return jf_itensEx(c, job, bib, inicio, limite, out, max, total, NULL);
}
static int jf_itensEx(const JfConta *c, RedeJob *job, const char *bib, int inicio, int limite,
             CatItem *out, int max, int *total, int *raw) {
  char library[40];
  const char *genero = NULL;
  int order = 0;
  // Internal pager suffix: library|sort|genre. Only a fixed sort and an
  // encoded genre reach the server; credentials remain in the request headers.
  const char *filter = bib ? strchr(bib, '|') : NULL;
  if (filter) {
    size_t len = (size_t)(filter - bib);
    if (!len || len >= sizeof library || filter[1] < '0' || filter[1] > '3' || filter[2] != '|') return JF_ERR_ENTRADA;
    memcpy(library, bib, len); library[len] = 0; bib = library; order = filter[1] - '0';
    genero = filter + 3;
  }
  return itensDaBiblioteca(c, job, bib, genero, NULL, order, 0, inicio, limite, out, max, total, raw);
}

int jf_ler_detalhe(const JfConta *c, const char *corpo, size_t nCorpo, CatItem *out) {
  const char *bi, *bf, *p;
  if (!itemDe(c, corpo, corpo + nCorpo, out)) return JF_ERR_FORMATO;
  if (blocoRaiz(corpo, corpo + nCorpo, "People", &bi, &bf)) {
    size_t kd = 0;
    p = bi + 1;
    while ((p = elemento(p, bf)) != NULL) {
      const char *f = depoisElemento(p);
      char tipo[24] = "", nome[64] = "", papel[64] = "", pid[64] = "", tag[64] = "", pl[40];
      if (!f) break;
      if (*p == '{') {
        txtRaiz(p, f, "Type", tipo, sizeof tipo);
        txtRaiz(p, f, "Name", nome, sizeof nome);
        if (!strcmp(tipo, "Actor") && out->nElenco < CAT_ELENCO_MAX && nome[0]) {
          int k = out->nElenco++;
          txtRaiz(p, f, "Role", papel, sizeof papel);
          txtRaiz(p, f, "Id", pid, sizeof pid);
          txtRaiz(p, f, "PrimaryImageTag", tag, sizeof tag);
          copiar(out->elenco[k].nome, sizeof out->elenco[k].nome, nome);
          copiar(out->elenco[k].papel, sizeof out->elenco[k].papel, papel);
          if (jfid_hex_limpo(pid, pl, 32))
            imagem(c, pl, "Primary", tag, "maxHeight=300", out->elenco[k].foto, sizeof out->elenco[k].foto);
        } else if (!strcmp(tipo, "Director") && nome[0] && kd + strlen(nome) + 3 < sizeof out->direcao) {
          kd += (size_t)snprintf(out->direcao + kd, sizeof out->direcao - kd, "%s%s", kd ? ", " : "", nome);
        }
      }
      p = f;
    }
  }
  return JF_OK;
}

static int pedirItem(const JfConta *c, RedeJob *job, const char *itemId, RedeResposta *r,
                     int (*cancelado)(void *), void *cancelCtx) {
  char caminho[200], limpo[40];
  if (!jfid_hex_limpo(itemId, limpo, 32)) return JF_ERR_ENTRADA;
  // Emby has no /Items/{id}?userId=; the per-user item route exists on both.
  if (c->tipo == JF_TIPO_EMBY) snprintf(caminho, sizeof caminho, "/Users/%s/Items/%s", c->usuarioId, limpo);
  else snprintf(caminho, sizeof caminho, "/Items/%s?userId=%s", limpo, c->usuarioId);
  return pedirCancel(c, c->base, job, "GET", caminho, NULL, "item", 0, r, cancelado, cancelCtx, 0, 1);
}

static int jf_detalhe_cancelavel(const JfConta *c, RedeJob *job, const char *itemId, CatItem *out,
                                 int (*cancelado)(void *), void *cancelCtx) {
  RedeResposta r;
  int e = pedirItem(c, job, itemId, &r, cancelado, cancelCtx);
  if (e) return e;
  e = cancelado && cancelado(cancelCtx) ? JF_ERR_CANCELADO : jf_ler_detalhe(c, r.corpo, r.n_corpo, out);
  rede_resposta_limpar(&r);
  return e;
}

int jf_detalhe(const JfConta *c, RedeJob *job, const char *itemId, CatItem *out) {
  return jf_detalhe_cancelavel(c, job, itemId, out, NULL, NULL);
}

int jf_aio_dropped(const JfConta *c, RedeJob *job, const char *serie, int dropped) {
  char item[JFID_ITEM + 1], caminho[128], tipo[24] = "";
  RedeResposta r;
  if (!jf_aio_tem(c, JF_AIO_DROPPED)) return JF_ERR_FEATURE;
  int e = itemPrivado(c, serie, item);
  if (e) return e;
  e = pedirItem(c, job, item, &r, NULL, NULL);
  if (e) return e;
  txtRaiz(r.corpo, r.corpo + r.n_corpo, "Type", tipo, sizeof tipo);
  rede_resposta_limpar(&r);
  if (strcmp(tipo, "Series")) return JF_ERR_ENTRADA;
  snprintf(caminho, sizeof caminho, "/UserItems/%s/Rating?userId=%s&Likes=%s",
           item, c->usuarioId, dropped ? "false" : "true");
  e = pedirAio(c, job, "POST", caminho, NULL, "AIO series rating", &r);
  if (!e) rede_resposta_limpar(&r);
  return e;
}

int jf_ler_episodios(const JfConta *c, const char *corpo, size_t nCorpo, CatEp *out, int max) {
  const char *ai, *af, *p;
  int n = 0;
  if (blocoRaiz(corpo, corpo + nCorpo, "Items", &ai, &af)) {
    p = ai + 1;
    while (n < max && (p = elemento(p, af)) != NULL) {
      const char *f = depoisElemento(p), *ti, *tf;
      char id[64] = "", el[40], data[32] = "", tag[64] = "";
      CatEp *ep = &out[n];
      double t, ix, tk;
      if (!f) break;
      if (*p == '{') {
        memset(ep, 0, sizeof *ep);
        txtRaiz(p, f, "Id", id, sizeof id);
        t = numRaiz(p, f, "ParentIndexNumber", 0);
        ix = numRaiz(p, f, "IndexNumber", 0);
        if (jfid_hex_limpo(id, el, 32) && t >= 0 && ix > 0 && t < 1000 && ix < 100000 &&
            jfid_montar_p(prefixoId(c), ep->vid, sizeof ep->vid, c->servidorId, el)) {
          ep->temporada = (int)t; ep->episodio = (int)ix;
          lerUserDataItem(p, f, &ep->servidorUserData);
          if (blocoObjeto(p, f, "aiostreams", &ti, &tf)) {
            ep->filler = (unsigned char)boolAio(ti, tf, "filler", 0);
            ep->recap = (unsigned char)boolAio(ti, tf, "recap", 0);
          }
          txtRaiz(p, f, "Name", ep->nome, sizeof ep->nome);
          txtRaiz(p, f, "Overview", ep->sinopse, sizeof ep->sinopse);
          tk = numRaiz(p, f, "RunTimeTicks", 0);
          if (tk > 0) snprintf(ep->duracao, sizeof ep->duracao, "%d min", (int)(jf_seg((long long)tk) / 60.0 + 0.5));
          if (txtRaiz(p, f, "PremiereDate", data, sizeof data) && strlen(data) >= 10) {
            snprintf(ep->dataIso, sizeof ep->dataIso, "%s", data);
            snprintf(ep->data, sizeof ep->data, "%.2s/%.2s/%.4s", data + 8, data + 5, data);
          }
          if (blocoRaiz(p, f, "ImageTags", &ti, &tf) && txtRaiz(ti, tf, "Primary", tag, sizeof tag))
            imagem(c, el, "Primary", tag, "maxWidth=640", ep->thumb, sizeof ep->thumb);
          n++;
        }
      }
      p = f;
    }
  }
  return n;
}

/* A shifting server page can otherwise replace one episode with a duplicate. */
static int jf_episodios_unicos(const CatEp *eps, int n, RedeJob *job,
                              int (*cancelado)(void *), void *ctx) {
  uint16_t indices[8192] = {0};
  if (n >= 8192) return JF_ERR_FORMATO;
  for (int i = 0; i < n; i++) {
    uint32_t h = 2166136261u;
    if (!(i % 64) && (rede_job_estado(job) != REDE_OK || (cancelado && cancelado(ctx))))
      return JF_ERR_CANCELADO;
    for (const unsigned char *p = (const unsigned char *)eps[i].vid; *p; p++) h = (h ^ *p) * 16777619u;
    h &= 8191u;
    while (indices[h]) {
      if (!strcmp(eps[indices[h] - 1].vid, eps[i].vid)) return JF_ERR_FORMATO;
      h = (h + 1) & 8191u;
    }
    indices[h] = (uint16_t)(i + 1);
  }
  return n;
}

static int jf_episodios_preparar(const JfConta *c, RedeJob *job, const char *serieId,
                                 CatEp **saida, int max, CatEpPreparar preparar, void *ctx,
                                 int (*cancelado)(void *), void *cancelCtx) {
  /* ponytail: oversized compressed lists retry with a cancellable workspace;
     each response is capped at 256 KiB while that workspace is held. */
  enum { PAGINA = 100, COMPACTO_MAX = 512 * 1024, DIRETO_MAX = 256 * 1024 };
  char caminho[256], limpo[40];
  unsigned char *compacto = NULL;
  CatEp *pagina = NULL;
  z_stream z = {0};
  int inicio = 0, n = 0, erro = JF_ERR_REDE, zAtivo = 0, direto = 0, contar = 0;
  int paginaLimite = PAGINA, capacidade = 0, rawEsperado = 0, repetiu = 0;
  if (!saida || !jfid_hex_limpo(serieId, limpo, 32)) return JF_ERR_ENTRADA;
  if (max <= 0) return 0;
  if (max > CAT_EP_MAX) max = CAT_EP_MAX;
  compacto = malloc(COMPACTO_MAX);
  pagina = malloc(PAGINA * sizeof *pagina);
  if (!compacto || !pagina || deflateInit(&z, Z_DEFAULT_COMPRESSION) != Z_OK) goto fim;
  zAtivo = 1;
  z.next_out = compacto; z.avail_out = COMPACTO_MAX;
 buscar_paginas:
  while (direto ? inicio < rawEsperado : n < max) {
    RedeResposta r;
    const char *ai, *af, *p;
    int limite = direto ? rawEsperado - inicio : max - n, raw = 0, total, qtd, e;
    if (limite > paginaLimite) limite = paginaLimite;
    if (rede_job_estado(job) != REDE_OK || (cancelado && cancelado(cancelCtx))) { erro = JF_ERR_CANCELADO; goto fim; }
    snprintf(caminho, sizeof caminho,
             "/Shows/%s/Episodes?userId=%s&Fields=Overview&EnableImageTypes=Primary"
             "&ImageTypeLimit=1&EnableUserData=true&StartIndex=%d&Limit=%d",
             limpo, c->usuarioId, inicio, limite);
    e = pedirCancel(c, c->base, job, "GET", caminho, NULL, "episodes", JF_PRAZO_LISTA_MS, &r,
                    cancelado, cancelCtx, direto ? DIRETO_MAX : 0, 1);
    if (e == JF_ERR_CORPO_TETO && direto && limite > 1) {
      paginaLimite = limite / 2;
      continue;
    }
    if (e) { erro = e == JF_ERR_CORPO_TETO ? JF_ERR_REDE : e; goto fim; }
    total = (int)numRaiz(r.corpo, r.corpo + r.n_corpo, "TotalRecordCount", -1);
    if (!blocoRaiz(r.corpo, r.corpo + r.n_corpo, "Items", &ai, &af)) {
      rede_resposta_limpar(&r); erro = JF_ERR_FORMATO; goto fim;
    }
    p = ai + 1;
    while ((p = elemento(p, af)) != NULL) {
      const char *f = depoisElemento(p);
      if (!f || ++raw > limite) { rede_resposta_limpar(&r); erro = JF_ERR_FORMATO; goto fim; }
      p = f;
    }
    qtd = jf_ler_episodios(c, r.corpo, r.n_corpo, pagina, limite);
    rede_resposta_limpar(&r);
    if (rede_job_estado(job) != REDE_OK || (cancelado && cancelado(cancelCtx))) { erro = JF_ERR_CANCELADO; goto fim; }
    if (direto) {
      if (qtd > capacidade - n) { erro = JF_ERR_FORMATO; goto fim; }
      memcpy(*saida + n, pagina, (size_t)qtd * sizeof *pagina);
    }
    if (!direto && !contar && qtd) {
      int zr;
      z.next_in = (Bytef *)pagina; z.avail_in = (uInt)((size_t)qtd * sizeof *pagina);
      zr = deflate(&z, Z_NO_FLUSH);
      if (!z.avail_out) {
        deflateEnd(&z); zAtivo = 0;
        free(compacto); compacto = NULL;
        contar = 1;
      } else if (zr != Z_OK || z.avail_in) goto fim;
    }
    n += qtd; inicio += raw;
    if (!raw && total > inicio) { erro = JF_ERR_FORMATO; goto fim; }
    if (!raw || (total >= 0 && inicio >= total) || (total < 0 && raw < limite)) break;
  }
  if (direto) {
    if (n != capacidade || inicio != rawEsperado) { erro = JF_ERR_FORMATO; goto fim; }
    erro = jf_episodios_unicos(*saida, n, job, cancelado, cancelCtx);
    if (erro == JF_ERR_FORMATO) goto repetir;
    goto fim;
  }
  if (contar) goto reserva;
  if (deflate(&z, Z_FINISH) != Z_STREAM_END) {
    if (!z.avail_out) goto reserva;
    goto fim;
  }
  size_t compactos = z.total_out;
  deflateEnd(&z); zAtivo = 0;
  free(pagina); pagina = NULL;
  if (rede_job_estado(job) != REDE_OK || (cancelado && cancelado(cancelCtx))) { erro = JF_ERR_CANCELADO; goto fim; }
  if (n && preparar) *saida = preparar(ctx, n);
  if (n && (!*saida || rede_job_estado(job) != REDE_OK || (cancelado && cancelado(cancelCtx)))) { erro = JF_ERR_CANCELADO; goto fim; }
  if (n) {
    uLongf bytes = (uLongf)((size_t)n * sizeof **saida);
    if (uncompress((Bytef *)*saida, &bytes, compacto, (uLong)compactos) != Z_OK ||
        bytes != (uLongf)((size_t)n * sizeof **saida)) goto fim;
  }
  erro = jf_episodios_unicos(*saida, n, job, cancelado, cancelCtx);
  if (erro == JF_ERR_FORMATO) {
    capacidade = n; rawEsperado = inicio;
    goto repetir;
  }
  goto fim;
 repetir:
  /* One retry, using the existing workspace and the cancellable page path. */
  if (repetiu || (preparar && !cancelado)) goto fim;
  if (rede_job_estado(job) != REDE_OK || (cancelado && cancelado(cancelCtx))) { erro = JF_ERR_CANCELADO; goto fim; }
  repetiu = 1;
  free(compacto); compacto = NULL;
  if (!pagina) pagina = malloc(PAGINA * sizeof *pagina);
  if (!pagina) { erro = JF_ERR_REDE; goto fim; }
  direto = 1; inicio = n = 0; paginaLimite = PAGINA;
  goto buscar_paginas;
 reserva:
  /* The caller's workspace lock may span network only with generation cancellation. */
  if (preparar && !cancelado) goto fim;
  if (zAtivo) { deflateEnd(&z); zAtivo = 0; }
  free(pagina); pagina = NULL;
  free(compacto); compacto = NULL;
  if (rede_job_estado(job) != REDE_OK || (cancelado && cancelado(cancelCtx))) { erro = JF_ERR_CANCELADO; goto fim; }
  capacidade = n; rawEsperado = inicio;
  if (preparar) *saida = preparar(ctx, capacidade);
  if (!*saida || rede_job_estado(job) != REDE_OK || (cancelado && cancelado(cancelCtx))) { erro = JF_ERR_CANCELADO; goto fim; }
  pagina = malloc(PAGINA * sizeof *pagina);
  if (!pagina) goto fim;
  direto = 1; inicio = n = 0;
  goto buscar_paginas;
 fim:
  if (zAtivo) deflateEnd(&z);
  free(pagina); free(compacto);
  return erro;
}
#ifdef NV_TEST_SERVIDOR_PREPARAR
int teste_jf_episodios_preparar(const JfConta *c, RedeJob *job, const char *id,
                                CatEp **out, int max, CatEpPreparar preparar, void *ctx) {
  return jf_episodios_preparar(c, job, id, out, max, preparar, ctx, NULL, NULL);
}
int teste_jf_episodios_cancelavel(const JfConta *c, RedeJob *job, const char *id,
                                  CatEp **out, int max, CatEpPreparar preparar, void *ctx,
                                  int (*cancelado)(void *), void *cancelCtx) {
  return jf_episodios_preparar(c, job, id, out, max, preparar, ctx, cancelado, cancelCtx);
}
#endif
int jf_episodios(const JfConta *c, RedeJob *job, const char *serieId, CatEp *out, int max) {
  return jf_episodios_preparar(c, job, serieId, &out, max, NULL, NULL, NULL, NULL);
}

// strcasestr is a GNU extension the webOS toolchain does not declare.
static int contemSemCaixa(const char *h, const char *n) {
  if (!h || !n) return 0;
  size_t ln = strlen(n);
  for (; *h; h++) if (!strncasecmp(h, n, ln)) return 1;
  return 0;
}

static unsigned char hdrDeTexto(const char *faixa) {
  if (!faixa || !faixa[0]) return SRVIDX_HDR_SDR;
  if (contemSemCaixa(faixa, "DOVI") || contemSemCaixa(faixa, "Dolby")) return SRVIDX_HDR_DV;
  if (contemSemCaixa(faixa, "HDR10Plus") || contemSemCaixa(faixa, "HDR10+")) return SRVIDX_HDR_HDR10P;
  if (contemSemCaixa(faixa, "HLG")) return SRVIDX_HDR_HLG;
  if (strcasecmp(faixa, "SDR") != 0 &&
      (contemSemCaixa(faixa, "HDR") || contemSemCaixa(faixa, "PQ") || contemSemCaixa(faixa, "2020")))
    return SRVIDX_HDR_HDR10;
  return SRVIDX_HDR_SDR;
}

static unsigned char melhorHdr(unsigned char a, unsigned char b) {
  static const unsigned char rank[] = { 0, 2, 3, 4, 1 };
  unsigned ra = a < sizeof rank ? rank[a] : 0;
  unsigned rb = b < sizeof rank ? rank[b] : 0;
  return rb > ra ? b : a;
}

static void lerStreamsHdr(const char *si, const char *sf, double *hMax, unsigned char *hdr) {
  const char *p = si + 1;
  while ((p = elemento(p, sf)) != NULL) {
    const char *f = depoisElemento(p);
    if (!f) break;
    if (*p == '{') {
      char tipoS[16] = "", faixa[48] = "";
      txtRaiz(p, f, "Type", tipoS, sizeof tipoS);
      if (!tipoS[0] || !strcmp(tipoS, "Video")) {
        double hv = numRaiz(p, f, "Height", 0);
        if (hv > *hMax) *hMax = hv;
        if (txtRaiz(p, f, "VideoRangeType", faixa, sizeof faixa))
          *hdr = melhorHdr(*hdr, hdrDeTexto(faixa));
        faixa[0] = 0;
        if (txtRaiz(p, f, "VideoRange", faixa, sizeof faixa))
          *hdr = melhorHdr(*hdr, hdrDeTexto(faixa));
      }
    }
    p = f;
  }
}

// ------------------------------------------------------- matching index
// One index row from a list item (Movie, Series or Episode). Titles only
// feed the hash; nothing of the title, path or overview is kept.
static int linhaIndice(const char *ini, const char *fim, const char *serieForcada, SrvIdxItem *e) {
  char id[64] = "", tipo[24] = "", nome[200] = "", data[40] = "", serie[64] = "", faixa[48] = "";
  const char *bi, *bf, *si, *sf;
  double h;
  memset(e, 0, sizeof *e);
  txtRaiz(ini, fim, "Id", id, sizeof id);
  txtRaiz(ini, fim, "Type", tipo, sizeof tipo);
  if (!jfid_hex_limpo(id, e->item, 32)) return 0;
  if (!strcmp(tipo, "Movie")) e->tipo = 'm';
  else if (!strcmp(tipo, "Series")) e->tipo = 's';
  else if (!strcmp(tipo, "Episode")) e->tipo = 'e';
  else return 0;
  jf_ler_ids(ini, fim, e->imdb, &e->tmdb, &e->tvdb);
  txtRaiz(ini, fim, "Name", nome, sizeof nome);
  e->tituloHash = srvidx_titulo_hash(nome);
  e->ano = (short)numRaiz(ini, fim, "ProductionYear", 0);
  if (txtRaiz(ini, fim, "DateLastSaved", data, sizeof data)) e->atualizado = srvidx_iso(data);
  h = numRaiz(ini, fim, "Height", 0);
  if (txtRaiz(ini, fim, "VideoRangeType", faixa, sizeof faixa)) e->hdr = melhorHdr(e->hdr, hdrDeTexto(faixa));
  faixa[0] = 0;
  if (txtRaiz(ini, fim, "VideoRange", faixa, sizeof faixa)) e->hdr = melhorHdr(e->hdr, hdrDeTexto(faixa));
  if (blocoRaiz(ini, fim, "MediaStreams", &si, &sf)) lerStreamsHdr(si, sf, &h, &e->hdr);
  if (blocoRaiz(ini, fim, "MediaSources", &si, &sf)) {
    const char *mp = si + 1;
    while ((mp = elemento(mp, sf)) != NULL) {
      const char *mf = depoisElemento(mp), *ms, *msf;
      if (!mf) break;
      if (*mp == '{' && blocoRaiz(mp, mf, "MediaStreams", &ms, &msf))
        lerStreamsHdr(ms, msf, &h, &e->hdr);
      mp = mf;
    }
  }
  e->altura = (unsigned short)(h >= 2000 ? 2160 : h >= 1000 ? 1080 : h >= 700 ? 720 : h > 0 ? 480 : 0);
  if (blocoRaiz(ini, fim, "UserData", &bi, &bf)) {
    e->visto = (unsigned char)boolRaiz(bi, bf, "Played", 0);
    data[0] = 0;
    if (txtRaiz(bi, bf, "LastPlayedDate", data, sizeof data)) e->vistoMs = srvidx_iso(data) * 1000LL;
    e->retomadoTicks = (long long)numRaiz(bi, bf, "PlaybackPositionTicks", 0);
  }
  if (e->tipo == 'e') {
    double t = numRaiz(ini, fim, "ParentIndexNumber", -1), ix = numRaiz(ini, fim, "IndexNumber", -1);
    e->duracaoTicks = (long long)numRaiz(ini, fim, "RunTimeTicks", 0);
    if (t < 0 || ix <= 0 || t > 999 || ix > 30000) return 0;
    e->temporada = (short)t; e->episodio = (short)ix;
    if (serieForcada && *serieForcada) copiar(e->serie, sizeof e->serie, serieForcada);
    else if (!txtRaiz(ini, fim, "SeriesId", serie, sizeof serie) || !jfid_hex_limpo(serie, e->serie, 32)) return 0;
    e->tituloHash = 0;
  }
  return 1;
}

int jf_ler_indice(const char *corpo, size_t nCorpo, const char *serie, SrvIdx *x, int *total) {
  const char *ai, *af, *p;
  int vistos = 0;
  if (total) *total = (int)numRaiz(corpo, corpo + nCorpo, "TotalRecordCount", 0);
  if (!blocoRaiz(corpo, corpo + nCorpo, "Items", &ai, &af)) return JF_ERR_FORMATO;
  p = ai + 1;
  while ((p = elemento(p, af)) != NULL) {
    const char *f = depoisElemento(p);
    SrvIdxItem e;
    if (!f) break;
    if (*p == '{') {
      vistos++;
      if (linhaIndice(p, f, serie, &e)) srvidx_por(x, &e);
    }
    p = f;
  }
  return vistos;
}

static int jf_indice_biblioteca(const JfConta *c, RedeJob *job, const char *parentId,
                                int inicio, int limite, long long desde, SrvIdx *x, int *total) {
  RedeResposta r;
  char caminho[768], raiz[96], iso[40] = "";
  int n, e;
  if (total) *total = 0;
  if (inicio < 0 || limite < 0 || limite > 500) return JF_ERR_ENTRADA;
  if (c->tipo == JF_TIPO_EMBY) snprintf(raiz, sizeof raiz, "/Users/%s/Items?", c->usuarioId);
  else snprintf(raiz, sizeof raiz, "/Items?userId=%s&", c->usuarioId);
  if (desde > 0) srvidx_iso_de(desde, iso, sizeof iso);
  snprintf(caminho, sizeof caminho,
           "%sRecursive=true&IncludeItemTypes=Movie,Series&Fields=ProviderIds,DateLastSaved,MediaStreams"
           "&EnableImages=false&EnableUserData=true&SortBy=DateCreated,SortName&SortOrder=Ascending"
           "&StartIndex=%d&Limit=%d%s%s", raiz, inicio, limite, iso[0] ? "&MinDateLastSaved=" : "", iso);
  if (parentId && parentId[0]) {
    if (strspn(parentId, "0123456789abcdefABCDEF-") != strlen(parentId)) return JF_ERR_ENTRADA;
    size_t used = strlen(caminho);
    if (snprintf(caminho + used, sizeof caminho - used, "&ParentId=%s", parentId) >= (int)(sizeof caminho - used))
      return JF_ERR_ENTRADA;
  }
  e = pedir(c, c->base, job, "GET", caminho, NULL, "library index", JF_PRAZO_LISTA_MS, &r);
  if (e) return e;
  n = jf_ler_indice(r.corpo, r.n_corpo, NULL, x, total);
  rede_resposta_limpar(&r);
  return n;
}

int jf_indice(const JfConta *c, RedeJob *job, int inicio, int limite, long long desde,
              SrvIdx *x, int *total) {
  if (total) *total = 0;
  if (!c->bibliotecas[0]) return jf_indice_biblioteca(c, job, NULL, inicio, limite, desde, x, total);
  char ids[JF_SELECAO_MAX];
  copiar(ids, sizeof ids, c->bibliotecas);
  int somaTotal = 0, somaVistos = 0, subTotal = 0;
  char *tok = ids;
  while (tok && *tok) {
    char *sep = strpbrk(tok, "\n,");
    if (sep) *sep = 0;
    if (*tok) {
      int pular = somaTotal < inicio ? inicio - somaTotal : 0;
      int resto = limite > 0 ? limite - somaVistos : 0;
      if (resto > 0 || limite <= 0) {
        int n = jf_indice_biblioteca(c, job, tok, pular, resto, desde, x, &subTotal);
        if (n < 0) return n;
        somaVistos += n;
        somaTotal += subTotal;
      }
    }
    tok = sep ? sep + 1 : NULL;
  }
  if (total) *total = somaTotal;
  return somaVistos;
}

int jf_indice_episodios(const JfConta *c, RedeJob *job, const char *serieId, SrvIdx *x) {
  RedeResposta r;
  char caminho[280], limpo[40];
  int n, e;
  if (!jfid_hex_limpo(serieId, limpo, 32)) return JF_ERR_ENTRADA;
  snprintf(caminho, sizeof caminho,
           "/Shows/%s/Episodes?userId=%s&Fields=ProviderIds,DateLastSaved,MediaStreams&EnableImages=false&EnableUserData=true",
           limpo, c->usuarioId);
  e = pedir(c, c->base, job, "GET", caminho, NULL, "episode index", JF_PRAZO_LISTA_MS, &r);
  if (e) return e;
  n = jf_ler_indice(r.corpo, r.n_corpo, limpo, x, NULL);
  rede_resposta_limpar(&r);
  return n;
}

// ------------------------------------------------------- device profiles
// What each pipeline is declared to open. CONSERVATIVE AND UNPROVEN on TVs:
// unknown capability is not announced (it would only trade a transcode for a
// black screen). DTS/TrueHD are absent everywhere: LG 2019+ and Samsung 2018+
// sets dropped DTS, and Android passthrough depends on the HDMI sink.
int jf_capacidades(JfBackend b, const char **cont, const char **vid, const char **aud) {
  switch (b) {
    case JF_BACKEND_ANDROID: *cont = "mp4,m4v,mkv,webm,mov,ts";
      *vid = "h264,hevc,vp9"; *aud = "aac,mp3,ac3,eac3,opus,flac,vorbis"; return 1;
    case JF_BACKEND_WEBOS: *cont = "mp4,m4v,mkv,mov,ts";
      *vid = "h264,hevc"; *aud = "aac,mp3,ac3,eac3"; return 1;
    case JF_BACKEND_TPK: *cont = "mp4,m4v,mkv,mov,ts";
      *vid = "h264,hevc"; *aud = "aac,mp3,ac3,eac3"; return 1;
    case JF_BACKEND_WGT: *cont = *vid = *aud = ""; return 0;   // no strict HTTP: never negotiated
    default: *cont = "mp4,m4v"; *vid = "h264"; *aud = "aac,mp3"; return 1;
  }
}

int jf_lista_tem(const char *lista, const char *item) {
  size_t n = item ? strlen(item) : 0;
  const char *p = lista;
  if (!n || !p) return 0;
  while (*p) {
    size_t k = strcspn(p, ",");
    if (k == n && !strncasecmp(p, item, n)) return 1;
    p += k;
    if (*p == ',') p++;
  }
  return 0;
}

static int perfilDispositivo(JfBackend b, int bitrate, char *json, size_t tam) {
  const char *nome, *cont, *vid, *aud;
  if (!jf_capacidades(b, &cont, &vid, &aud)) return 0;
  nome = b == JF_BACKEND_ANDROID ? "Nuvio Android TV" : b == JF_BACKEND_WEBOS ? "Nuvio LG webOS"
       : b == JF_BACKEND_TPK ? "Nuvio Samsung Tizen" : "Nuvio Desktop";
  return snprintf(json, tam,
    "{\"Name\":\"%s\",\"MaxStreamingBitrate\":%d,\"MaxStaticBitrate\":%d,"
    "\"DirectPlayProfiles\":[{\"Type\":\"Video\",\"Container\":\"%s\",\"VideoCodec\":\"%s\",\"AudioCodec\":\"%s\"}],"
    "\"TranscodingProfiles\":[{\"Type\":\"Video\",\"Container\":\"ts\",\"Protocol\":\"hls\",\"Context\":\"Streaming\","
    "\"VideoCodec\":\"h264\",\"AudioCodec\":\"aac,ac3\",\"MaxAudioChannels\":\"6\",\"MinSegments\":1,"
    "\"BreakOnNonKeyFrames\":true}],"
    "\"ContainerProfiles\":[],"
    "\"CodecProfiles\":[{\"Type\":\"Video\",\"Codec\":\"h264\",\"Conditions\":[{\"Condition\":\"LessThanEqual\","
    "\"Property\":\"VideoLevel\",\"Value\":\"51\",\"IsRequired\":false}]}],"
    "\"SubtitleProfiles\":[{\"Format\":\"srt\",\"Method\":\"External\"},{\"Format\":\"subrip\",\"Method\":\"External\"},"
    "{\"Format\":\"vtt\",\"Method\":\"External\"},{\"Format\":\"ass\",\"Method\":\"External\"},"
    "{\"Format\":\"ssa\",\"Method\":\"External\"}]}",
    nome, bitrate, JF_TAXA_MAX, cont, vid, aud) < (int)tam;
}
int jf_perfil_dispositivo(JfBackend b, char *json, size_t tam) {
  return perfilDispositivo(b, JF_TAXA_MAX, json, tam);
}

// Which query name carries the token in player URLs. Jellyfin 12.0 turned the
// legacy names off by default (EnableLegacyAuthorization=false): "api_key=" in
// the query answers 401 there, and only "ApiKey=" is still read from the query
// (the header path is unchanged). Jellyfin 10.8+ reads "ApiKey" as well, so it
// is the name for every Jellyfin we can tell apart. Older Jellyfin (10.7 and
// before) and Emby only know "api_key". An unknown version (empty or not
// numeric) gets the modern name: anything that old is out of support.
int jf_apikey_moderna(const JfConta *c) {
  int maior = 0, menor = 0;
  if (!c || c->tipo == JF_TIPO_EMBY) return 0;
  if (sscanf(c->versao, "%d.%d", &maior, &menor) < 1 || maior <= 0) return 1;
  return maior > 10 || (maior == 10 && menor >= 8);
}

static int mesmoServidorUrl(const JfConta *c, const char *url) {
  char servidor[300], midia[300];
  int tls;
  return rede_http_origem(c->base, servidor, sizeof servidor, &tls) &&
         rede_http_origem(url, midia, sizeof midia, &tls) && !strcmp(servidor, midia);
}

// Appends the token to a player URL, or renames a token the server already
// put there (a 10.x TranscodingUrl may say "api_key=") to the name this server
// reads. Never logged: the caller wipes and never prints these URLs.
void jf_anexar_apikey(const JfConta *c, char *url, size_t tam) {
  if (!c || !c->token[0] || !url || strchr(url, '#') || !mesmoServidorUrl(c, url)) return;
  const char *nome = jf_apikey_moderna(c) ? "ApiKey" : "api_key", *velho = jf_apikey_moderna(c) ? "api_key=" : "ApiKey=";
  char *p;
  size_t n = strlen(url);
  if (n >= tam) return;
  for (p = url; (p = strstr(p, velho)) != NULL; p++) {
    if (p == url || (p[-1] != '?' && p[-1] != '&')) continue;
    // "api_key" and "ApiKey" differ in length: shift the tail.
    { size_t lv = strlen(velho), ln = strlen(nome) + 1, cauda = strlen(p + lv);
      if (n - lv + ln >= tam) return;
      memmove(p + ln, p + lv, cauda + 1);
      memcpy(p, nome, ln - 1);
      p[ln - 1] = '=';
      n = n - lv + ln; }
  }
  if (strstr(url, "?api_key=") || strstr(url, "&api_key=") || strstr(url, "?ApiKey=") || strstr(url, "&ApiKey="))
    return;
  char token[3 * JF_TOKEN_MAX];
  if (urlComponente(c->token, token, sizeof token) && n + strlen(nome) + strlen(token) + 2 < tam)
    snprintf(url + n, tam - n, "%s%s=%s", strchr(url, '?') ? "&" : "?", nome, token);
  apagarSegredo(token, sizeof token);
}

// Capability flags are eligibility, not the negotiated conversion. Only
// codec choices in the returned URL justify a concrete HLS mode label.
static const char *modoHls(const char *url) {
  int video = -1, audio = -1, copiaVideo = 1, copiaAudio = 1;
  const char *p = strchr(url, '?');
  while (p && *p) {
    p++;
    const char *end = p + strcspn(p, "&");
    if (end - p > 11 && !strncasecmp(p, "VideoCodec=", 11)) video = end - p == 15 && !strncasecmp(p + 11, "copy", 4);
    if (end - p > 11 && !strncasecmp(p, "AudioCodec=", 11)) audio = end - p == 15 && !strncasecmp(p + 11, "copy", 4);
    if (end - p == 26 && !strncasecmp(p, "AllowVideoStreamCopy=false", 26)) copiaVideo = 0;
    if (end - p == 26 && !strncasecmp(p, "AllowAudioStreamCopy=false", 26)) copiaAudio = 0;
    p = *end ? end : NULL;
  }
  return video == 0 && !copiaVideo ? "Transcode (HLS)" : video == 1 && audio == 1 ? "Remux (HLS)"
       : video == 1 && audio == 0 && !copiaAudio ? "Direct stream (HLS)" : "HLS";
}
static void descreverFonte(const char *msi, const char *msf, Stream *s, int metodo,
                           const char *nomeFonte, const char *container, const char *servidor) {
  const char *p = msi + 1;
  char vcod[16] = "", acod[16] = "", faixa[24] = "";
  int altura = 0, canais = 0;
  while ((p = elemento(p, msf)) != NULL) {
    const char *f = depoisElemento(p);
    char tipo[16] = "";
    if (!f) break;
    if (*p == '{') {
      txtRaiz(p, f, "Type", tipo, sizeof tipo);
      if (!strcmp(tipo, "Video") && !vcod[0]) {
        txtRaiz(p, f, "Codec", vcod, sizeof vcod);
        // Jellyfin 10.9+ says VideoRangeType (HDR10, DOVI...); Emby says VideoRange.
        if (!txtRaiz(p, f, "VideoRangeType", faixa, sizeof faixa)) txtRaiz(p, f, "VideoRange", faixa, sizeof faixa);
        altura = (int)numRaiz(p, f, "Height", 0);
      } else if (!strcmp(tipo, "Audio") && !acod[0]) {
        txtRaiz(p, f, "Codec", acod, sizeof acod);
        canais = (int)numRaiz(p, f, "Channels", 0);
      }
    }
    p = f;
  }
  if (altura >= 2000) s->altura = 2160;
  else if (altura >= 1000) s->altura = 1080;
  else if (altura >= 700) s->altura = 720;
  else s->altura = altura;
  s->dolbyVision = strstr(faixa, "DOVI") != NULL;
  {
    char *u;
    for (u = vcod; *u; u++) if (*u >= 'a' && *u <= 'z') *u = (char)(*u - 32);
    for (u = acod; *u; u++) if (*u >= 'a' && *u <= 'z') *u = (char)(*u - 32);
  }
  {
    const char *m = metodo == JF_METODO_DIRETO ? "Direct play" : modoHls(s->url);
    if (s->altura) snprintf(s->rotulo, sizeof s->rotulo, "%dp · %s", s->altura, m);
    else copiar(s->rotulo, sizeof s->rotulo, m);
  }
  {
    // Second line of the card: version name, codecs, range, audio, container.
    // The media PATH is never used (it is a private filesystem path).
    char up[16] = "";
    size_t i, n;
    int hdr = faixa[0] && strcmp(faixa, "SDR");
    if (container && metodo == JF_METODO_DIRETO) {
      for (i = 0; container[i] && container[i] != ',' && i + 1 < sizeof up; i++)
        up[i] = (char)(container[i] >= 'a' && container[i] <= 'z' ? container[i] - 32 : container[i]);
      up[i] = 0;
    }
    n = (size_t)snprintf(s->descricao, sizeof s->descricao, "%s\n%s",
                         nomeFonte && *nomeFonte ? nomeFonte : servidor, vcod);
    if (n < sizeof s->descricao && hdr) n += (size_t)snprintf(s->descricao + n, sizeof s->descricao - n, " · %s", faixa);
    if (n < sizeof s->descricao && acod[0])
      n += (size_t)snprintf(s->descricao + n, sizeof s->descricao - n, " · %s%s", acod,
                            canais >= 8 ? " 7.1" : canais > 2 ? " 5.1" : "");
    if (n < sizeof s->descricao && up[0]) snprintf(s->descricao + n, sizeof s->descricao - n, " · %s", up);
  }
}

// MediaSource ids: Jellyfin uses 32 hex; Emby uses "mediasource_<n>" (or hex
// for extra versions). Both are URL-safe tokens; anything else is refused
// because the id is pasted into stream URLs and check-in bodies.
static int fonteIdValido(const char *id) {
  size_t n = 0;
  for (; id && *id; id++, n++) {
    char c = *id;
    if (!((c >= '0' && c <= '9') || (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_' || c == '-'))
      return 0;
  }
  return n > 0 && n < 64;
}

int jf_legenda_id(const char *corpo, size_t n, char *id, size_t tam) {
  if (!id || !tam) return 0;
  char imdb[12], tipo[24] = "";
  long tmdb, tvdb;
  jf_ler_ids(corpo, corpo + n, imdb, &tmdb, &tvdb);
  id[0] = 0;
  if (imdb[0]) copiar(id, tam, imdb);
  else if (tmdb > 0) snprintf(id, tam, "tmdb:%ld", tmdb);
  else return 0;
  txtRaiz(corpo, corpo + n, "Type", tipo, sizeof tipo);
  if (!strcmp(tipo, "Episode")) {
    int t = (int)numRaiz(corpo, corpo + n, "ParentIndexNumber", -1);
    int e = (int)numRaiz(corpo, corpo + n, "IndexNumber", 0);
    size_t k = strlen(id);
    if (t < 0 || e <= 0) { id[0] = 0; return 0; }
    snprintf(id + k, tam - k, ":%d:%d", t, e);
  }
  return id[0] != 0;
}

static int legendaTextoSuportada(const char *codec) {
  return !strcasecmp(codec, "subrip") || !strcasecmp(codec, "srt") ||
         !strcasecmp(codec, "ass") || !strcasecmp(codec, "ssa") ||
         !strcasecmp(codec, "webvtt") || !strcasecmp(codec, "vtt");
}

int jf_ler_legendas(const JfConta *c, const char *item, const char *fonte,
                    const char *corpo, size_t nCorpo, Legenda *out, int max) {
  const char *ai, *af, *p;
  char limpo[40]; int n = 0;
  if (!c || !out || max <= 0 || !corpo || !nCorpo ||
      !jfid_hex_limpo(item, limpo, 32) || !fonteIdValido(fonte)) return 0;
  if (!blocoRaiz(corpo, corpo + nCorpo, "MediaSources", &ai, &af) ||
      *ai != '[' || af > corpo + nCorpo) return 0;
  for (p = elemento(ai + 1, af); p && n < max; ) {
    const char *f = depoisElemento(p), *si, *sf;
    char fid[64] = "";
    if (!f || f > af) break;
    if (*p != '{' || (txtRaiz(p, f, "Id", fid, sizeof fid), strcmp(fid, fonte)) ||
        !blocoRaiz(p, f, "MediaStreams", &si, &sf) || *si != '[' || sf > f) {
      p = elemento(f, af);
      continue;
    }
    int nExt = 0;
    for (const char *s = elemento(si + 1, sf); s; ) {
      const char *end = depoisElemento(s);
      char tipo[24] = "", codec[24] = "";
      if (!end || end > sf) break;
      if (*s == '{') {
        int index = (int)numRaiz(s, end, "Index", -1);
        txtRaiz(s, end, "Type", tipo, sizeof tipo);
        txtRaiz(s, end, "Codec", codec, sizeof codec);
        if (!strcmp(tipo, "Subtitle") && index >= 0 && legendaTextoSuportada(codec) &&
            boolRaiz(s, end, "IsExternal", 0))
          nExt++;
      }
      s = elemento(end, sf);
    }
    int embResto = max - n > nExt ? (max - n) - nExt : 0;
    for (const char *s = elemento(si + 1, sf); s && n < max; ) {
      const char *end = depoisElemento(s); char tipo[24] = "", codec[24] = "", path[1024] = "";
      if (!end || end > sf) break;
      if (*s != '{') { s = elemento(end, sf); continue; }
      int index = (int)numRaiz(s, end, "Index", -1);
      txtRaiz(s, end, "Type", tipo, sizeof tipo); txtRaiz(s, end, "Codec", codec, sizeof codec);
      if (strcmp(tipo, "Subtitle") || index < 0 || !legendaTextoSuportada(codec)) {
        s = elemento(end, sf);
        continue;
      }
      int externa = boolRaiz(s, end, "IsExternal", 0);
      if (!externa) {
        if (embResto <= 0) { s = elemento(end, sf); continue; }
        embResto--;
      }
      Legenda *l = &out[n]; memset(l, 0, sizeof *l);
      const char *ext = !strcasecmp(codec, "ass") || !strcasecmp(codec, "ssa") ? "ass" : "srt";
      int k = snprintf(l->url, sizeof l->url, "%s%s/Videos/%s/%s/Subtitles/%d/Stream.%s",
                       c->base, jf_prefixo(c), limpo, fonte, index, ext);
      if (k < 0 || (size_t)k + strlen(c->token) + 16 >= sizeof l->url) {
        s = elemento(end, sf);
        continue;
      }
      jf_anexar_apikey(c, l->url, sizeof l->url);
      txtRaiz(s, end, "Language", l->idioma, sizeof l->idioma);
      txtRaiz(s, end, "DisplayTitle", l->rotulo, sizeof l->rotulo);
      if (!l->rotulo[0]) snprintf(l->rotulo, sizeof l->rotulo, "%s · %s", l->idioma, codec);
      txtRaiz(s, end, "Path", path, sizeof path);
      const char *name = strrchr(path, '/'); name = name ? name + 1 : path;
      const char *win = strrchr(name, '\\'); if (win) name = win + 1;
      copiar(l->arquivo, sizeof l->arquivo, name);
      copiar(l->provedor, sizeof l->provedor, jf_tipo_nome(c->tipo));
      snprintf(l->id, sizeof l->id, "%s:%s:%d", limpo, fonte, index);
      l->addonIndice = -10 - c->tipo;
      n++;
      s = elemento(end, sf);
    }
    p = elemento(f, af);
  }
  return n;
}

static int chaveMidia(const char *ini, const char *fim) {
  char nome[8];
  size_t n = 0;
  for (const char *p = ini; p < fim && *p != '='; p++) {
    unsigned char ch = (unsigned char)*p;
    if (ch == '%' && fim - p >= 3 && isxdigit((unsigned char)p[1]) && isxdigit((unsigned char)p[2])) {
      char hex[] = {p[1], p[2], 0};
      ch = (unsigned char)strtoul(hex, NULL, 16);
      p += 2;
    }
    if (!ch || n == sizeof nome - 1) return 0;
    nome[n++] = (char)tolower(ch);
  }
  nome[n] = 0;
  return !strcmp(nome, "apikey") || !strcmp(nome, "api_key");
}

// Inspect parameters before any cross-origin request. For a server-supplied
// absolute URL, copy its public parameters and discard Jellyfin auth keys.
static int parametrosPublicos(const char *url, char *out) {
  const char *p = url + strcspn(url, "?#");
  int limpo = 1, primeiro = 1;
  if (out) {
    memcpy(out, url, (size_t)(p - url));
    out += p - url;
  }
  while (*p == '?' || *p == '&' || *p == ';') {
    const char *ini = p + 1;
    p = ini + strcspn(ini, "&;#");
    if (chaveMidia(ini, p)) limpo = 0;
    else if (out && p != ini) {
      *out++ = primeiro ? '?' : ini[-1];
      memcpy(out, ini, (size_t)(p - ini));
      out += p - ini;
      primeiro = 0;
    }
  }
  if (out) *out = 0;
  return limpo;
}

static int urlMidiaAbsoluta(const JfConta *c, const char *url, char *out, size_t cap) {
  if (!urlHttp(url) || strlen(url) >= cap || strchr(url, '#')) return 0;
  if (mesmoServidorUrl(c, url)) copiar(out, cap, url);
  else {
    parametrosPublicos(url, out);
    if (c->token[0] && strstr(out, c->token)) return 0;
  }
  return 1;
}

static int lerPlaybackInfo(const JfConta *c, const char *itemLimpo, const char *corpo, size_t nCorpo,
                            const JfPlaybackOpcoes *opts, JfPlayback *out) {
  char sessao[64] = "";
  const char *ai, *af, *p, *pre = jf_prefixo(c), *nomeSrv = jf_tipo_nome(c->tipo);
  int pular = opts ? opts->inicio : 0;
  memset(out, 0, sizeof *out);
  if (!corpo || !blocoRaiz(corpo, corpo + nCorpo, "MediaSources", &ai, &af) ||
      *ai != '[' || af > corpo + nCorpo) return JF_ERR_FORMATO;
  txtCompleto(corpo, corpo + nCorpo, "PlaySessionId", sessao, sizeof sessao);
  if (!fonteIdValido(sessao)) sessao[0] = 0;
  p = ai + 1;
  while ((p = elemento(p, af)) != NULL) {
    const char *f = depoisElemento(p), *msi, *msf;
    char fid[64] = "", cont[32] = "", nomeF[160] = "", tr[4096] = "", path[4096] = "", caminho[4096] = "";
    int direto, stream, transc;
    JfFonte versao = {0};
    if (!f || f > af) break;
    if (*p != '{') { p = f; continue; }
    if (!txtCompleto(p, f, "Id", fid, sizeof fid) || !fonteIdValido(fid) ||
        (opts && opts->fonteId && strcmp(opts->fonteId, fid))) { p = f; continue; }
    txtRaiz(p, f, "Container", cont, sizeof cont);
    txtRaiz(p, f, "Name", nomeF, sizeof nomeF);
    direto = boolRaiz(p, f, "SupportsDirectPlay", 0);
    stream = boolRaiz(p, f, "SupportsDirectStream", 0);
    transc = txtCompleto(p, f, "TranscodingUrl", tr, sizeof tr);
    txtCompleto(p, f, "Path", caminho, sizeof caminho);
    if (jf_aio_tem(c, JF_AIO_VERSIONS) && blocoObjeto(p, f, "aiostreams", &msi, &msf)) {
      txtCompleto(msi, msf, "id", versao.id, sizeof versao.id);
      txtRaiz(msi, msf, "name", versao.nome, sizeof versao.nome);
      const char *desc = valorRaiz(msi, msf, "description");
      if (desc && *desc == '"') js_cadeia_linhas(desc, versao.descricao, sizeof versao.descricao);
      txtCompleto(msi, msf, "bingeGroup", versao.bingeGroup, sizeof versao.bingeGroup);
      lerUrl(p, f, "Path", path, sizeof path);
    }
    for (int k = 0; k < 2; k++) {
      if (k == 0 && !direto) continue;
      // A compatible server may ignore client flags. Enforce Direct Play-only locally.
      if (k == 1 && (!transc || c->playback.direto ||
          (!stream && !boolRaiz(p, f, "SupportsTranscoding", 1)))) continue;
      int metodo = k == 0 ? JF_METODO_DIRETO : (stream ? JF_METODO_STREAM : JF_METODO_TRANSCODE);
      char url[sizeof out->sessao[0].url];
      if (metodo == JF_METODO_DIRETO) {
        if (!path[0] || !urlMidiaAbsoluta(c, path, url, sizeof url))
          snprintf(url, sizeof url,
                   "%s%s/Videos/%s/stream?static=true&MediaSourceId=%s&PlaySessionId=%s&DeviceId=%s",
                   c->base, pre, itemLimpo, fid, sessao, c->dispositivoId);
      } else if (tr[0] == '/' && tr[1] != '/') {
        const char *raiz = c->tipo == JF_TIPO_EMBY && strncmp(tr, "/emby/", 6) ? "/emby" : "";
        if (snprintf(url, sizeof url, "%s%s%s", c->base, raiz, tr) >= (int)sizeof url || !urlHttp(url)) continue;
      } else if (!urlMidiaAbsoluta(c, tr, url, sizeof url)) continue;
      if (pular) { pular--; continue; }
      if (out->n == JF_FONTES_MAX) { out->mais = 1; return JF_OK; }
      JfSessaoPlay *sp = &out->sessao[out->n];
      Stream *s = &out->fonte[out->n];
      memset(sp, 0, sizeof *sp);
      memset(s, 0, sizeof *s);
      copiar(sp->itemId, sizeof sp->itemId, itemLimpo);
      copiar(sp->fonteId, sizeof sp->fonteId, fid);
      copiar(sp->sessaoId, sizeof sp->sessaoId, sessao);
      sp->metodo = metodo;
      sp->versao = versao;
      copiar(sp->url, sizeof sp->url, url);
      jf_anexar_apikey(c, sp->url, sizeof sp->url);
      memcpy(s->url, sp->url, strlen(sp->url) + 1);
      copiar(s->provedor, sizeof s->provedor, nomeSrv);
      s->fileIdx = -1;
      nomeArquivoMidia(caminho, s->arquivo, sizeof s->arquivo);
      copiar(s->container, sizeof s->container, cont);
      s->mp4 = metodo == JF_METODO_DIRETO && (!strcmp(cont, "mp4") || !strcmp(cont, "m4v"));
      // Display the original copy size; HLS playback bytes stay unknown.
      double originalSize = numRaiz(p, f, "Size", 0);
      double mb = originalSize / (1024u * 1024u);
      if (metodo == JF_METODO_DIRETO && originalSize > 0 && originalSize < (double)UINT64_MAX)
        s->tamanhoBytes = (uint64_t)originalSize;
      if (mb > 0 && mb < (double)LONG_MAX) s->tamanhoMB = (long)mb;
      {
        int prefLen = snprintf(s->bingeGroup, sizeof s->bingeGroup, "%s|%s",
                               c->tipo == JF_TIPO_EMBY ? "emby" : "jellyfin",
                               jellyfin_metodo_nome(metodo));
        if (versao.bingeGroup[0] && prefLen > 0 && (size_t)prefLen + 2 < sizeof s->bingeGroup) {
          size_t cap = sizeof s->bingeGroup - (size_t)prefLen - 2;
          size_t len = strlen(versao.bingeGroup);
          if (len > cap) len = cap;
          s->bingeGroup[prefLen++] = '|';
          memcpy(s->bingeGroup + prefLen, versao.bingeGroup, len);
          s->bingeGroup[(size_t)prefLen + len] = 0;
        }
      }
      if (blocoRaiz(p, f, "MediaStreams", &msi, &msf))
        descreverFonte(msi, msf, s, metodo, versao.nome[0] ? versao.nome : nomeF, cont, nomeSrv);
      else
        copiar(s->rotulo, sizeof s->rotulo, metodo == JF_METODO_DIRETO ? "Direct play" : modoHls(s->url));
      if (versao.descricao[0]) {
        if (!s->descricao[0]) {
          if (versao.nome[0]) snprintf(s->descricao, sizeof s->descricao, "%s\n%s", versao.nome, versao.descricao);
          else copiar(s->descricao, sizeof s->descricao, versao.descricao);
        } else {
          size_t nd = strlen(s->descricao);
          if (nd + 1 < sizeof s->descricao) {
            s->descricao[nd++] = '\n';
            s->descricao[nd] = 0;
            copiar(s->descricao + nd, sizeof s->descricao - nd, versao.descricao);
          }
        }
      } else if (versao.nome[0] && !s->descricao[0])
        copiar(s->descricao, sizeof s->descricao, versao.nome);
      out->n++;
    }
    p = f;
  }
  return JF_OK;
}

int jf_ler_playbackinfo(const JfConta *c, const char *itemLimpo, const char *corpo, size_t nCorpo,
                        JfPlayback *out) {
  return lerPlaybackInfo(c, itemLimpo, corpo, nCorpo, NULL, out);
}

int jf_playbackinfo_ex(const JfConta *c, RedeJob *job, const char *itemId, JfBackend b,
                       const JfPlaybackOpcoes *opts, JfPlayback *out) {
  RedeResposta r;
  char caminho[200], limpo[40], perfil[2048];
  Jsw w;
  int e;
  memset(out, 0, sizeof *out);
  if (!jfid_hex_limpo(itemId, limpo, 32)) return JF_ERR_ENTRADA;
  if (opts && (opts->inicio < 0 || (opts->fonteId && (!fonteIdValido(opts->fonteId) ||
      opts->inicio || opts->fresh || opts->refresh)))) return JF_ERR_ENTRADA;
  if (opts && ((opts->fresh && !jf_aio_tem(c, JF_AIO_VERSIONS)) ||
      (opts->refresh && !jf_aio_tem(c, JF_AIO_REFRESH_VERSIONS)))) return JF_ERR_FEATURE;
  int bitrate = srv_playback_bitrate(c->playback, JF_TAXA_MAX);
  if (!perfilDispositivo(b, bitrate, perfil, sizeof perfil)) return JF_ERR_INDISPONIVEL;
  jsw_iniciar(&w);
  jsw_obj_ini(&w);
  jsw_cs(&w, "UserId", c->usuarioId);
  if (opts && opts->fonteId) jsw_cs(&w, "MediaSourceId", opts->fonteId);
  if (opts && opts->fresh) jsw_cb(&w, "Fresh", 1);
  if (opts && opts->refresh) jsw_cb(&w, "Refresh", 1);
  if (opts && opts->inicio && jf_aio_tem(c, JF_AIO_VERSIONS)) jsw_cb(&w, "AllVersions", 1);
  jsw_chave(&w, "DeviceProfile"); jsw_bruto(&w, perfil);
  jsw_ci(&w, "MaxStreamingBitrate", bitrate);
  // ALWAYS FROM 0. A transcode started at StartTimeTicks restarts the
  // timeline at the offset, and the player's own resume seek would apply the
  // offset twice. Seeking inside a full HLS/direct timeline keeps one clock.
  jsw_ci(&w, "StartTimeTicks", 0);
  jsw_cb(&w, "EnableDirectPlay", 1);
  jsw_cb(&w, "EnableDirectStream", !c->playback.direto);
  jsw_cb(&w, "EnableTranscoding", !c->playback.direto);
  jsw_cb(&w, "AllowVideoStreamCopy", 1);
  jsw_cb(&w, "AllowAudioStreamCopy", 1);
  jsw_cb(&w, "AutoOpenLiveStream", 0);
  jsw_obj_fim(&w);
  snprintf(caminho, sizeof caminho, "/Items/%s/PlaybackInfo?userId=%s", limpo, c->usuarioId);
  e = jsw_texto_final(&w)
        ? pedir(c, c->base, job, "POST", caminho, jsw_texto_final(&w), "playback info", 0, &r)
        : JF_ERR_ENTRADA;
  jsw_livre(&w);
  if (e) return e;
  e = lerPlaybackInfo(c, limpo, r.corpo, r.n_corpo, opts, out);
  apagarSegredo(r.corpo, r.n_corpo);   // TranscodingUrl may embed the token
  rede_resposta_limpar(&r);
  return e;
}

int jf_playbackinfo(const JfConta *c, RedeJob *job, const char *itemId, JfBackend b, JfPlayback *out) {
  JfPlaybackOpcoes opts = {.fresh = jf_aio_tem(c, JF_AIO_VERSIONS)};
  return jf_playbackinfo_ex(c, job, itemId, b, &opts, out);
}

static int seguirMidiaAio(const char *url, void *usuario) {
  const JfConta *c = usuario;
  return urlHttp(url) && (mesmoServidorUrl(c, url) ||
         (parametrosPublicos(url, NULL) && (!c->token[0] || !strstr(url, c->token))));
}

int jf_aio_resolver_fonte(const JfConta *c, RedeJob *job, JfBackend b,
                          const JfSessaoPlay *selecionada, JfSessaoPlay *out) {
  if (out && out != selecionada) apagarSegredo(out, sizeof *out);
  if (!jf_aio_tem(c, JF_AIO_VERSIONS)) return JF_ERR_FEATURE;
  if (!contaAutenticada(c) || !selecionada || !out || !selecionada->versao.id[0])
    return JF_ERR_ENTRADA;
  JfPlaybackOpcoes opts = {.fonteId = selecionada->fonteId};
  JfPlayback *play = malloc(sizeof *play);
  if (!play) return JF_ERR_REDE;
  int e = jf_playbackinfo_ex(c, job, selecionada->itemId, b, &opts, play);
  int k = 0;
  if (!e) {
    for (; k < play->n; k++)
      if (play->sessao[k].metodo == selecionada->metodo &&
          !strcmp(play->sessao[k].versao.id, selecionada->versao.id)) break;
    if (k == play->n) e = JF_ERR_EXPIRADO;
  }
  if (!e) {
    JfSessaoPlay *s = &play->sessao[k];
    RedePedido p = {.metodo = "HEAD", .url = s->url, .job = job, .seguir = 1,
      .tls_pessoal = mesmoServidorUrl(c, s->url), .rebaixar_midia = 1,
      .aceitar_redirect = seguirMidiaAio, .redirect_usuario = (void *)c};
    RedeResposta r;
    rede_pedir(&p, &r);
    if (r.erro == REDE_CANCELADO || r.erro == REDE_GERACAO || rede_job_estado(job) != REDE_OK)
      e = JF_ERR_CANCELADO;
    else if (r.erro != REDE_OK) e = JF_ERR_REDE;
    else if (r.status < 200 || r.status >= 300) e = JF_ERR_HTTP;
    else {
      copiar(s->urlFinal, sizeof s->urlFinal, r.final);
      *out = *s;
    }
    rede_resposta_limpar(&r);
  }
  apagarSegredo(play, sizeof *play);
  free(play);
  return e;
}

int jf_reportar(const JfConta *c, RedeJob *job, int evento, const JfSessaoPlay *s, double posSeg) {
  RedeResposta r;
  Jsw w;
  const char *caminho, *op;
  int e;
  jsw_iniciar(&w);
  jsw_obj_ini(&w);
  jsw_cs(&w, "ItemId", s->itemId);
  jsw_cs(&w, "MediaSourceId", s->fonteId);
  if (s->sessaoId[0]) jsw_cs(&w, "PlaySessionId", s->sessaoId);
  jsw_ci(&w, "PositionTicks", jf_ticks(posSeg));
  if (evento != JF_REL_FIM) {
    jsw_cb(&w, "IsPaused", evento == JF_REL_PAUSA);
    jsw_cb(&w, "CanSeek", 1);
    jsw_cs(&w, "PlayMethod", jellyfin_metodo_nome(s->metodo));
    if (evento == JF_REL_PAUSA) jsw_cs(&w, "EventName", "pause");
    else if (evento == JF_REL_RETOMA) jsw_cs(&w, "EventName", "unpause");
    else if (evento == JF_REL_PROGRESSO) jsw_cs(&w, "EventName", "timeupdate");
  }
  jsw_obj_fim(&w);
  switch (evento) {
    case JF_REL_INICIO: caminho = "/Sessions/Playing"; op = "playback start"; break;
    case JF_REL_FIM: caminho = "/Sessions/Playing/Stopped"; op = "playback stopped"; break;
    default: caminho = "/Sessions/Playing/Progress"; op = "playback progress"; break;
  }
  e = jsw_texto_final(&w) ? pedir(c, c->base, job, "POST", caminho, jsw_texto_final(&w), op, 8000, &r)
                          : JF_ERR_ENTRADA;
  jsw_livre(&w);
  if (!e) rede_resposta_limpar(&r);
  // END OF SESSION: Stopped already ends it; the explicit release frees a
  // transcoder even if the server missed the stop (Jellyfin keeps encodes
  // alive while the session looks open).
  if (!e && evento == JF_REL_FIM && s->metodo != JF_METODO_DIRETO && s->sessaoId[0]) {
    char cam[300];
    snprintf(cam, sizeof cam, "/Videos/ActiveEncodings?deviceId=%s&playSessionId=%s",
             c->dispositivoId, s->sessaoId);
    if (!pedir(c, c->base, job, "DELETE", cam, NULL, "release transcode", 5000, &r))
      rede_resposta_limpar(&r);
  }
  return e;
}

int jf_marcar_visto(const JfConta *c, RedeJob *job, const char *itemId, int visto) {
  RedeResposta r;
  char caminho[256], id[40];
  int e;
  if (!c || !c->base[0] || !c->usuarioId[0] || !itemId || !itemId[0]) return JF_ERR_ENTRADA;
  if (c->tipo == JF_TIPO_EMBY) {
    if (strlen(itemId) >= sizeof id || strspn(itemId, "0123456789abcdefABCDEF-") != strlen(itemId))
      return JF_ERR_ENTRADA;
    snprintf(caminho, sizeof caminho, "/Users/%s/PlayedItems/%s", c->usuarioId, itemId);
  } else {
    if (!jfid_hex_limpo(itemId, id, 32)) return JF_ERR_ENTRADA;
    snprintf(caminho, sizeof caminho, "/UserPlayedItems/%s?userId=%s", id, c->usuarioId);
  }
  e = pedir(c, c->base, job, visto ? "POST" : "DELETE", caminho, NULL,
            visto ? "mark watched" : "unmark watched", 0, &r);
  if (!e) rede_resposta_limpar(&r);
  return e;
}

// ======================================================= app integration
typedef struct {
  int tipo;
  unsigned geracao;
  unsigned entrada;   // cancelEntrada when queued: a cancel BEFORE the worker starts must still win
  unsigned probeId;   // T_BIBLIOTECAS from "Testar conexao" (0: a background refresh)
  int perfil;         // profile loaded when queued (a probe only reports there)
  char a[600 + JF_TOKEN_MAX];   // T_SAIR: base \n token \n device
  char b[288];
} Tarefa;
enum { T_VERIFICAR = 1, T_QC, T_SENHA, T_BIBLIOTECAS, T_FONTES, T_SAIR };

typedef struct {
  int evento;
  unsigned geracao;
  double pos;
  JfSessaoPlay s;
  JfConta conta; // immutable original server/account at enqueue
} Relato;

typedef struct {
  int ativo, iniciado, pausado;
  double ultPos;
  unsigned geracao;
  unsigned long long ultimoMs, criadoMs;
  JfSessaoPlay s;
} Sessao;


// One integration instance per server kind. Instance 0 is Jellyfin
// (jellyfin_* API), instance 1 is Emby (emby_* API); each owns its token file,
// workers, generation, snapshot and check-in sessions, so signing out of one
// never disturbs the other.
typedef struct JfInst {
  int tipo;                       // JF_TIPO_*
  const char *arqFmt;             // "jellyfin-p%d.txt" / "emby-p%d.txt"
  const char *log;                // "jellyfin" / "emby"
  const char *prefixoFila;        // Home row key prefix: "jellyfin_" / "emby_"
  const char *prefixoId;          // "jf:" / "em:"
  pthread_mutex_t trava;
  pthread_cond_t sinalCtl, sinalRel;
  int iniciou;
  pthread_t fioCtl, fioRel;
  int fiosVivos, parar;
  RedeGrupo *grupo, *grupoRel;
  unsigned geracao;
  RedeJob *jobCtl;                // control job in flight (cancel on demand)
  unsigned cancelEntrada;         // bumps on "cancel sign-in"
  Tarefa filaCtl[JF_FILA_CTL];
  int iniCtl, nCtl;
  Relato filaRel[JF_FILA_REL];
  int iniRel, nRel, relEmVoo;
  JfConta conta;
  int perfilLido;
  JfEstado estado;
  char detalhe[160];
  int qcPermitido;
  CatItem *snapItens;
  CatFileira snapFils[JF_FIL_MAX + 1];   // libraries + Next Up
  int nSnapFils, nSnapItens, hlsVisto;
  unsigned snapVersao, idxVersao;
  char fontesAlvo[JFID_MAX];
  int fontesEstado;
  Stream *fontesLista;
  int nFontes;
  Sessao sessoes[JF_SESSOES];
  int ultimoErro;
  char curto[160], nomeUsuario[96];
  // Matching index (srvidx.h) of the connected server, this profile only.
  const char *idxTipo;            // file kind: "jf" / "em"
  SrvIdx idx;
  char idxTag[SRV_VISTO_TAG_MAX + 1]; // server, plus user for AIO switches
  struct { char serie[SRVIDX_ITEM]; unsigned long long ms; } eps[JF_EPS_BUSCADOS];
  int nEps;
  SrvVistoEnt vistoPend[SRV_VISTO_MAX];
  int nVistoPend, vistoEmVoo;
  struct { char serie[SRVIDX_ITEM]; short t, ep; } epDesm[64];
  int nEpDesm;
  struct { char item[SRVIDX_ITEM]; unsigned char visto; unsigned long long ms; } ultImport[32];
  int nUltImport;
  struct { char item[SRVIDX_ITEM]; unsigned char visto; unsigned long long seq; } vistoLocal[64];
  int nVistoLocal;
  unsigned long long vistoSeq;
  // "Testar conexao": every finished library refresh bumps bibSeq (even when
  // the rows did not change or the request failed); bibOk is its outcome.
  unsigned bibSeq;
  int bibOk;
  // Per-click "Testar conexao": bibProxId hands out ids; bibTesteId/bibTesteOk
  // hold the newest finished probe. Background refreshes never touch them.
  unsigned bibProxId, bibTesteId;
  int bibTesteOk;
  // The "Testar conexao" probe the control worker is running now (0: none or a
  // background task): set by trabalharCtl in the same critical section that
  // takes the task off the queue; ended once, by the task
  // (probeTarefaConcluirLocked) or at once by a cancel
  // (avancarComPlaybackLocked), never left "pending".
  unsigned probeAtivoId;
  int probeAtivoPerfil;
} JfInst;

static JfInst instJf = { .tipo = JF_TIPO_JELLYFIN, .arqFmt = "jellyfin-p%d.txt", .log = "jellyfin", .idxTipo = "jf",
  .prefixoFila = "jellyfin_", .prefixoId = JFID_PREFIXO, .trava = PTHREAD_MUTEX_INITIALIZER,
  .sinalCtl = PTHREAD_COND_INITIALIZER, .sinalRel = PTHREAD_COND_INITIALIZER, .geracao = 1,
  .perfilLido = -1, .estado = JF_EST_SEM_SERVIDOR, .qcPermitido = -1, .fontesEstado = JF_FONTES_NADA };
static JfInst instEm = { .tipo = JF_TIPO_EMBY, .arqFmt = "emby-p%d.txt", .log = "emby", .idxTipo = "em",
  .prefixoFila = "emby_", .prefixoId = JFID_PREFIXO_EMBY, .trava = PTHREAD_MUTEX_INITIALIZER,
  .sinalCtl = PTHREAD_COND_INITIALIZER, .sinalRel = PTHREAD_COND_INITIALIZER, .geracao = 1,
  .perfilLido = -1, .estado = JF_EST_SEM_SERVIDOR, .qcPermitido = -1, .fontesEstado = JF_FONTES_NADA };
static pthread_mutex_t travaInicio = PTHREAD_MUTEX_INITIALIZER;

// Forward declarations of the per-instance implementations.
static void jfi_carregar(JfInst *I);
static void jfi_perfil_trocou(JfInst *I);
static void jfi_esquecer(JfInst *I);
static void jfi_esquecer_todos(JfInst *I);
static void jfi_encerrar(JfInst *I);
static JfEstado jfi_estado(JfInst *I, char *det, size_t tam);
static int jfi_conectado(JfInst *I);
static int jfi_qc_permitido(JfInst *I);
static int jfi_ultimo_erro(JfInst *I);
static int jfi_definir_servidor(JfInst *I, const char *url);
static int jfi_entrar_quick_connect(JfInst *I);
static int jfi_entrar_senha(JfInst *I, const char *usuario, char *senha);
static void jfi_cancelar_entrada(JfInst *I);
static void jfi_recarregar_bibliotecas(JfInst *I);
static unsigned jfi_fileiras_versao(JfInst *I);
static int jfi_chave_fileira(JfInst *I, const char *chave);
static int jfi_atividade(JfInst *I, const char *modo, CatItem *out, int max);
static int jfi_fileiras_copiar(JfInst *I, CatItem *itens, int maxItens, CatFileira *fils, int maxFils, int *nItens);
static int jfi_relatorios_pendentes(JfInst *I);
static void jfi_reproducao_tick(JfInst *I, const char *url, double pos, double dur, int tocando);
static void jfi_reproducao_fim(JfInst *I, const char *url, double pos, double dur);
static int jfi_url_ativa(JfInst *I, const char *url, char *itemOut, size_t tam);
static int jfi_marcar_visto(JfInst *I, const char *id, const char *tipo, const VistoPar *pares, int n, int visto);
static int jfi_visto_pendentes(JfInst *I);
static void jfi_sincronizar_visto(JfInst *I);
static int jfi_fontes_pedir(JfInst *I, const char *alvo);
static int jfi_fontes_colher(JfInst *I, const char *alvo, Stream **lista, int *n);
static int jfi_ficha(JfInst *I, CatItem *item, CatEp **eps, int maxEps, CatEpPreparar preparar, void *ctx,
                     int (*cancelado)(void *), void *cancelCtx);


int jellyfin_disponivel(void) {
  return jellyfin_backend() != JF_BACKEND_WGT && (rede_pedido_capacidades() & REDE_CAP_JOB);
}

static void *trabalharCtl(void *u);
static void *trabalharRel(void *u);
static int idxAcharLocked(JfInst *I, const char *id, const char *tipo, const char *titulo, int ano,
                          int *temp, int *ep);
static void epsMarcarLocked(JfInst *I, const char *serie);

static void iniciar(JfInst *I) {
  I->grupo = rede_grupo_criar();
  I->grupoRel = rede_grupo_criar();
  if (pthread_create(&I->fioCtl, NULL, trabalharCtl, I) == 0) {
    if (pthread_create(&I->fioRel, NULL, trabalharRel, I) == 0) I->fiosVivos = 2;
    else I->fiosVivos = 1;
  }
}
// First use of an instance starts its two workers; later calls are a lock and
// a flag (no pthread_once: there is one start per instance).
static void garantir(JfInst *I) {
  pthread_mutex_lock(&travaInicio);
  if (!I->iniciou) { I->iniciou = 1; iniciar(I); }
  pthread_mutex_unlock(&travaInicio);
}

// -------------------------------------------------------------- storage
static void arquivo(JfInst *I, char *dst, size_t tam, int perfil) { snprintf(dst, tam, I->arqFmt, perfil); }

static void linha(char *dst, size_t tam, size_t *k, const char *chave, const char *v) {
  char limpo[600 + JF_TOKEN_MAX];
  size_t i = 0;
  for (; v && *v && i + 1 < sizeof limpo; v++) limpo[i++] = (*v == '\n' || *v == '\r') ? ' ' : *v;
  limpo[i] = 0;
  if (*k < tam) *k += (size_t)snprintf(dst + *k, tam - *k, "%s=%s\n", chave, limpo);
  apagarSegredo(limpo, sizeof limpo);
}

// 0600 and atomic rename: the token file is never world-readable on POSIX
// backends (dados_gravar uses fopen's default mode).
static int gravarConta(JfInst *I, const JfConta *c, int perfil) {
  char nome[40], caminho[640], tmp[660], txt[2048 + JF_TOKEN_MAX + JF_SELECAO_MAX];
  size_t k = 0;
  int fd, ok = 0;
  arquivo(I, nome, sizeof nome, perfil);
  if (!dados_caminho(caminho, sizeof caminho, nome)) return 0;
  linha(txt, sizeof txt, &k, "base", c->base);
  linha(txt, sizeof txt, &k, "sid", c->servidorId);
  linha(txt, sizeof txt, &k, "snome", c->servidorNome);
  linha(txt, sizeof txt, &k, "ver", c->versao);
  linha(txt, sizeof txt, &k, "uid", c->usuarioId);
  linha(txt, sizeof txt, &k, "unome", c->usuarioNome);
  linha(txt, sizeof txt, &k, "dev", c->dispositivoId);
  linha(txt, sizeof txt, &k, "token", c->token);
  char selection[JF_SELECAO_MAX]; copiar(selection, sizeof selection, c->bibliotecas);
  for (char *p = selection; *p; p++) if (*p == '\n') *p = ',';
  linha(txt, sizeof txt, &k, "libs", selection);
  char bitrate[16]; snprintf(bitrate, sizeof bitrate, "%d", c->playback.bitrate);
  linha(txt, sizeof txt, &k, "playDirect", c->playback.direto ? "1" : "0");
  linha(txt, sizeof txt, &k, "playBitrate", bitrate);
  linha(txt, sizeof txt, &k, "playHls", c->hlsVisto ? "1" : "0");
  linha(txt, sizeof txt, &k, "aioLegacyUser", c->aioUsuarioLegado);
  linha(txt, sizeof txt, &k, "connectUser", c->connectUser);
  linha(txt, sizeof txt, &k, "connectKey", c->connectKey);
  if (k >= sizeof txt) { apagarSegredo(txt, sizeof txt); return 0; }
  snprintf(tmp, sizeof tmp, "%s.tmp", caminho);
  dados_fs_travar();
  fd = open(tmp, O_WRONLY | O_CREAT | O_TRUNC, 0600);
  if (fd >= 0) {
    ok = write(fd, txt, k) == (ssize_t)k;
    if (close(fd) != 0) ok = 0;
    if (ok && rename(tmp, caminho) != 0) ok = 0;
    if (!ok) unlink(tmp);
  }
  dados_fs_liberar();
  apagarSegredo(txt, sizeof txt);
  return ok;
}

static void lerCampo(const char *txt, const char *chave, char *dst, size_t tam) {
  size_t nk = strlen(chave);
  const char *p = txt;
  dst[0] = 0;
  while (p && *p) {
    if (!strncmp(p, chave, nk) && p[nk] == '=') {
      const char *v = p + nk + 1, *e = strchr(v, '\n');
      size_t n = e ? (size_t)(e - v) : strlen(v);
      if (n >= tam) n = tam - 1;
      memcpy(dst, v, n); dst[n] = 0;
      return;
    }
    p = strchr(p, '\n');
    if (p) p++;
  }
}

static void novoDispositivo(char *dst, size_t tam) {
  unsigned char b[8];
  int fd = open("/dev/urandom", O_RDONLY), ok = 0;
  if (fd >= 0) { ok = read(fd, b, sizeof b) == (ssize_t)sizeof b; close(fd); }
  if (!ok) {
    unsigned long long x = agoraMs() ^ ((unsigned long long)getpid() << 20) ^ (unsigned long long)time(NULL);
    int i;
    for (i = 0; i < 8; i++) { b[i] = (unsigned char)(x >> (i * 8)); }
  }
  snprintf(dst, tam, "nuvio-%02x%02x%02x%02x%02x%02x%02x%02x-p%d",
           b[0], b[1], b[2], b[3], b[4], b[5], b[6], b[7], perfis_ativo());
}

static void epDesmDefinirLocked(JfInst *I, const char *serie, int t, int ep, int flag) {
  int i, freeIdx = -1;
  if (!serie || !serie[0]) return;
  for (i = 0; i < I->nEpDesm; i++) {
    if (I->epDesm[i].t == t && I->epDesm[i].ep == ep && !strcmp(I->epDesm[i].serie, serie)) {
      if (!flag) {
        if (i + 1 < I->nEpDesm) memmove(&I->epDesm[i], &I->epDesm[i + 1], (size_t)(I->nEpDesm - i - 1) * sizeof I->epDesm[0]);
        I->nEpDesm--;
      }
      return;
    }
  }
  if (!flag) return;
  if (I->nEpDesm < 64) freeIdx = I->nEpDesm++;
  else {
    memmove(&I->epDesm[0], &I->epDesm[1], 63 * sizeof I->epDesm[0]);
    freeIdx = 63;
  }
  copiar(I->epDesm[freeIdx].serie, sizeof I->epDesm[freeIdx].serie, serie);
  I->epDesm[freeIdx].t = (short)t;
  I->epDesm[freeIdx].ep = (short)ep;
}

static int epDesmTemLocked(const JfInst *I, const char *serie, int t, int ep) {
  for (int i = 0; i < I->nEpDesm; i++)
    if (I->epDesm[i].t == t && I->epDesm[i].ep == ep && !strcmp(I->epDesm[i].serie, serie)) return 1;
  return 0;
}

static void ultImportRegistrarLocked(JfInst *I, const char *item, int visto, unsigned long long ms) {
  int i, alvo = -1;
  if (!item || !item[0]) return;
  for (i = 0; i < I->nUltImport; i++) {
    if (!strcmp(I->ultImport[i].item, item)) { alvo = i; break; }
  }
  if (alvo < 0) {
    if (I->nUltImport < 32) alvo = I->nUltImport++;
    else { memmove(&I->ultImport[0], &I->ultImport[1], 31 * sizeof I->ultImport[0]); alvo = 31; }
  }
  copiar(I->ultImport[alvo].item, sizeof I->ultImport[alvo].item, item);
  I->ultImport[alvo].visto = (unsigned char)(visto ? 1 : 0);
  I->ultImport[alvo].ms = ms;
}

static int ultImportEcoLocked(JfInst *I, const char *item, int visto, unsigned long long agora) {
  if (!item || !item[0]) return 0;
  for (int i = 0; i < I->nUltImport; i++) {
    if (strcmp(I->ultImport[i].item, item)) continue;
    int mesmo = !!I->ultImport[i].visto == !!visto;
    unsigned long long idade = agora >= I->ultImport[i].ms ? agora - I->ultImport[i].ms : 0;
    if (mesmo && idade < 15000ull) return 1;
    // User explicitly flipped state or window expired: drop import echo lock.
    if (i + 1 < I->nUltImport)
      memmove(&I->ultImport[i], &I->ultImport[i + 1], (size_t)(I->nUltImport - i - 1) * sizeof I->ultImport[0]);
    I->nUltImport--;
    return 0;
  }
  return 0;
}

static void vistoLocalRegistrarLocked(JfInst *I, const char *item, int visto) {
  int i, alvo = -1;
  if (!item || !item[0]) return;
  I->vistoSeq++;
  for (i = 0; i < I->nVistoLocal; i++)
    if (!strcmp(I->vistoLocal[i].item, item)) { alvo = i; break; }
  if (alvo < 0) {
    if (I->nVistoLocal < 64) alvo = I->nVistoLocal++;
    else { memmove(&I->vistoLocal[0], &I->vistoLocal[1], 63 * sizeof I->vistoLocal[0]); alvo = 63; }
  }
  copiar(I->vistoLocal[alvo].item, sizeof I->vistoLocal[alvo].item, item);
  I->vistoLocal[alvo].visto = (unsigned char)(visto ? 1 : 0);
  I->vistoLocal[alvo].seq = I->vistoSeq;
}

static int vistoLocalRecenteLocked(const JfInst *I, const char *item, unsigned long long snapSeq, unsigned char *visto) {
  if (!item || !item[0]) return 0;
  for (int i = 0; i < I->nVistoLocal; i++)
    if (!strcmp(I->vistoLocal[i].item, item) && I->vistoLocal[i].seq > snapSeq) {
      if (visto) *visto = I->vistoLocal[i].visto;
      return 1;
    }
  return 0;
}

// Under I->trava. The index always belongs to the connected server: another
// server (or none) drops it and loads that server's file, if any.
static void idxConferirLocked(JfInst *I) {
  char tag[SRV_VISTO_TAG_MAX + 1];
  if (I->conta.aioUsuarioLegado[0] && I->conta.servidorId[0] && I->conta.usuarioId[0] &&
      strcmp(I->conta.aioUsuarioLegado, I->conta.usuarioId))
    snprintf(tag, sizeof tag, "%.8s-%.32s", I->conta.servidorId, I->conta.usuarioId);
  else snprintf(tag, sizeof tag, "%.8s", I->conta.servidorId);
  if (!strcmp(tag, I->idxTag)) return;
  srvidx_limpar(&I->idx);
  I->nEps = 0;
  I->nVistoPend = 0;
  I->nEpDesm = 0;
  I->nUltImport = 0;
  I->nVistoLocal = 0;
  copiar(I->idxTag, sizeof I->idxTag, tag);
  if (tag[0] && I->perfilLido >= 0) {
    int n = srvidx_ler(&I->idx, I->perfilLido, I->idxTipo, tag);
    if (n > 0) printf("[%s] index from disk: %d row(s)\n", I->log, n);
    I->nVistoPend = srvvisto_carregar(I->perfilLido, I->idxTipo, tag, I->vistoPend, SRV_VISTO_MAX);
    if (I->nVistoPend > 0 && I->estado == JF_EST_CONECTADO) pthread_cond_signal(&I->sinalRel);
  }
}

// Under I->trava. Reads the active profile's file into `I->conta`.
static void carregarLocked(JfInst *I) {
  char nome[40], *txt;
  int p = perfis_ativo();
  if (I->perfilLido != p) { I->bibTesteId = 0; I->bibTesteOk = 0; }
  I->perfilLido = p;
  I->bibOk = 0;
  memset(&I->conta, 0, sizeof I->conta);
  I->conta.tipo = I->tipo;
  I->qcPermitido = -1;
  arquivo(I, nome, sizeof nome, p);
  txt = dados_ler(nome);
  if (txt) {
    lerCampo(txt, "base", I->conta.base, sizeof I->conta.base);
    lerCampo(txt, "sid", I->conta.servidorId, sizeof I->conta.servidorId);
    lerCampo(txt, "snome", I->conta.servidorNome, sizeof I->conta.servidorNome);
    lerCampo(txt, "ver", I->conta.versao, sizeof I->conta.versao);
    lerCampo(txt, "uid", I->conta.usuarioId, sizeof I->conta.usuarioId);
    lerCampo(txt, "unome", I->conta.usuarioNome, sizeof I->conta.usuarioNome);
    lerCampo(txt, "dev", I->conta.dispositivoId, sizeof I->conta.dispositivoId);
    lerCampo(txt, "token", I->conta.token, sizeof I->conta.token);
    lerCampo(txt, "libs", I->conta.bibliotecas, sizeof I->conta.bibliotecas);
    char direct[8], bitrate[24], playHls[8];
    lerCampo(txt, "playDirect", direct, sizeof direct);
    lerCampo(txt, "playBitrate", bitrate, sizeof bitrate);
    lerCampo(txt, "playHls", playHls, sizeof playHls);
    I->conta.playback = srv_playback_ler(direct, bitrate, JF_TAXA_MAX);
    I->conta.hlsVisto = !strcmp(playHls, "1");
    I->hlsVisto = I->conta.hlsVisto;
    lerCampo(txt, "aioLegacyUser", I->conta.aioUsuarioLegado, sizeof I->conta.aioUsuarioLegado);
    lerCampo(txt, "connectUser", I->conta.connectUser, sizeof I->conta.connectUser);
    lerCampo(txt, "connectKey", I->conta.connectKey, sizeof I->conta.connectKey);
    for (char *p = I->conta.bibliotecas; *p; p++) if (*p == ',') *p = '\n';
    apagarSegredo(txt, strlen(txt));
    free(txt);
  }
  if (!I->conta.dispositivoId[0]) novoDispositivo(I->conta.dispositivoId, sizeof I->conta.dispositivoId);
  copiar(I->conta.dispositivoNome, sizeof I->conta.dispositivoNome, jellyfin_backend_nome(jellyfin_backend()));
  if (I->conta.token[0] && I->conta.usuarioId[0] && I->conta.servidorId[0]) I->estado = JF_EST_CONECTADO;
  else if (I->conta.base[0] && I->conta.servidorId[0]) I->estado = JF_EST_SERVIDOR_OK;
  else I->estado = JF_EST_SEM_SERVIDOR;
  I->detalhe[0] = 0;
  // A profile's index never serves another profile: reload from this one's file.
  srvidx_limpar(&I->idx);
  I->idxTag[0] = 0;
  I->nEps = 0;
  idxConferirLocked(I);
}

// Under I->trava. Drops everything bound to the previous identity.
static void soltarSnapshotLocked(JfInst *I, int manterPlayback) {
  int i;
  I->nSnapFils = I->nSnapItens = 0;
  if (!manterPlayback) { I->hlsVisto = 0; I->idxVersao++; }
  I->snapVersao++;
  free(I->fontesLista); I->fontesLista = NULL; I->nFontes = 0;
  I->fontesAlvo[0] = 0; I->fontesEstado = JF_FONTES_NADA;
  for (i = 0; i < JF_SESSOES; i++) {
    if (manterPlayback && I->sessoes[i].ativo && I->sessoes[i].iniciado) {
      I->sessoes[i].geracao = I->geracao; continue;
    }
    apagarSegredo(&I->sessoes[i].s, sizeof I->sessoes[i].s);
    I->sessoes[i].ativo = 0;
  }
  // Queued reports own their original account. Opening another profile
  // resets reads while its final stop still reaches the outgoing server.
}

// Under I->trava: new generation, every in-flight request of the old one is
// cancelled at its next progress callback and its result fenced out.
static void relatoriosDescartarLocked(JfInst *I) {
  for (int i = 0; i < JF_FILA_REL; i++) apagarSegredo(&I->filaRel[i], sizeof I->filaRel[i]);
  I->nRel = 0; I->iniRel = 0;
  if (I->grupoRel) rede_grupo_avancar(I->grupoRel);
}

// Under I->trava. A probe that ended (done, dropped or cancelled) in the
// profile that asked for it; an older id never overwrites a newer one, and a
// probe ends once: the worker returning after a cancel does not answer again.
static void probeConcluirIdLocked(JfInst *I, unsigned id, int perfil, int ok) {
  if (!id || perfil != I->perfilLido) return;
  if (I->bibTesteId && (int)(id - I->bibTesteId) <= 0) return;
  I->bibTesteId = id;
  I->bibTesteOk = ok;
}
static void probeConcluirLocked(JfInst *I, const Tarefa *t, int ok) {
  probeConcluirIdLocked(I, t->probeId, t->perfil, ok);
}
// Under I->trava. The probe of the task the control worker is running ends
// here, unless a cancel (avancarComPlaybackLocked) already ended it and cleared
// probeAtivoId: then the late or aborted return answers for nothing.
static void probeTarefaConcluirLocked(JfInst *I, const Tarefa *t, int ok) {
  if (!t->probeId || I->probeAtivoId != t->probeId || I->probeAtivoPerfil != t->perfil) return;
  probeConcluirIdLocked(I, t->probeId, t->perfil, ok);
  I->probeAtivoId = 0; I->probeAtivoPerfil = -1;
}

static void avancarComPlaybackLocked(JfInst *I, int manterPlayback) {
  int k;
  // Queued probes are dropped below: they end as failures, not as "pending".
  for (k = 0; k < I->nCtl; k++) probeConcluirLocked(I, &I->filaCtl[(I->iniCtl + k) % JF_FILA_CTL], 0);
  // ...and so does the one the worker is running now: its job is cancelled below.
  if (I->probeAtivoId) probeConcluirIdLocked(I, I->probeAtivoId, I->probeAtivoPerfil, 0);
  I->probeAtivoId = 0; I->probeAtivoPerfil = -1;
  I->geracao++;
  if (I->grupo) rede_grupo_avancar(I->grupo);
  if (I->jobCtl) rede_job_cancelar(I->jobCtl);
  I->nCtl = 0;
  soltarSnapshotLocked(I, manterPlayback);
}
static void avancarLocked(JfInst *I) { avancarComPlaybackLocked(I, 0); }

static void conferirPerfilLocked(JfInst *I) {
  if (I->perfilLido != perfis_ativo()) { avancarLocked(I); carregarLocked(I); }
}

static void jfi_carregar(JfInst *I) {
  garantir(I);
  pthread_mutex_lock(&I->trava);
  carregarLocked(I);
  pthread_mutex_unlock(&I->trava);
  if (jfi_conectado(I)) jfi_recarregar_bibliotecas(I);
}

static void jfi_perfil_trocou(JfInst *I) {
  int recarregar;
  garantir(I);
  pthread_mutex_lock(&I->trava);
  avancarLocked(I);
  carregarLocked(I);
  recarregar = I->estado == JF_EST_CONECTADO;
  pthread_mutex_unlock(&I->trava);
  printf("[%s] profile changed: in-flight requests dropped\n", I->log);
  if (recarregar) jfi_recarregar_bibliotecas(I);
}

static void jfi_suspender(JfInst *I) {
  garantir(I);
  pthread_mutex_lock(&I->trava);
  I->cancelEntrada++;
  I->nVistoPend = 0;
  I->nEpDesm = 0;
  I->nUltImport = 0;
  I->nVistoLocal = 0;
  avancarLocked(I);
  relatoriosDescartarLocked(I);
  pthread_mutex_unlock(&I->trava);
}

static int enfileirarLocked(JfInst *I, int tipo, const char *a, const char *b) {
  Tarefa *t;
  if (!I->fiosVivos || I->nCtl >= JF_FILA_CTL) return 0;
  t = &I->filaCtl[(I->iniCtl + I->nCtl) % JF_FILA_CTL];
  memset(t, 0, sizeof *t);
  t->tipo = tipo;
  t->geracao = I->geracao;
  t->entrada = I->cancelEntrada;
  t->perfil = I->perfilLido;
  copiar(t->a, sizeof t->a, a);
  copiar(t->b, sizeof t->b, b);
  I->nCtl++;
  pthread_cond_signal(&I->sinalCtl);
  return 1;
}

static void jfi_esquecer(JfInst *I) {
  char nome[40];
  garantir(I);
  pthread_mutex_lock(&I->trava);
  conferirPerfilLocked(I);
  // Best-effort revoke on the server, with the old token captured by value in
  // the task (base/token in b/a never touch logs). Queued AFTER advancing so
  // the new generation does not cancel it.
  avancarLocked(I);
  relatoriosDescartarLocked(I);
  if (I->conta.token[0] && I->conta.base[0]) {
    char a[sizeof ((Tarefa *)0)->a];
    snprintf(a, sizeof a, "%s\n%s\n%s", I->conta.base, I->conta.token, I->conta.dispositivoId);
    enfileirarLocked(I, T_SAIR, a, "");
    apagarSegredo(a, sizeof a);
  }
  arquivo(I, nome, sizeof nome, perfis_ativo());
  dados_apagar(nome);
  srvidx_apagar(perfis_ativo(), I->idxTipo);
  srvvisto_apagar(perfis_ativo(), I->idxTipo);
  srvvisto_apagar_tag(perfis_ativo(), I->idxTipo, I->idxTag);
  servidores_cache_apagar(perfis_ativo(), I->tipo == JF_TIPO_EMBY ? 2 : 1);
  I->nVistoPend = 0; I->nEpDesm = 0; I->nUltImport = 0; I->nVistoLocal = 0;
  apagarSegredo(&I->conta, sizeof I->conta);
  carregarLocked(I);
  pthread_mutex_unlock(&I->trava);
  printf("[%s] signed out on this profile\n", I->log);
}

static void jfi_esquecer_todos(JfInst *I) {
  char nome[40];
  int i;
  garantir(I);
  pthread_mutex_lock(&I->trava);
  avancarLocked(I);
  relatoriosDescartarLocked(I);
  for (i = 1; i <= 32; i++) { arquivo(I, nome, sizeof nome, i); dados_apagar(nome); }
  for (i = 0; i <= 32; i++) {
    srvidx_apagar(i, I->idxTipo);
    srvvisto_apagar(i, I->idxTipo);
    servidores_cache_apagar(i, I->tipo == JF_TIPO_EMBY ? 2 : 1);
  }
  I->nVistoPend = 0; I->nEpDesm = 0; I->nUltImport = 0; I->nVistoLocal = 0;
  apagarSegredo(&I->conta, sizeof I->conta);
  carregarLocked(I);
  pthread_mutex_unlock(&I->trava);
}

static void jfi_encerrar(JfInst *I) {
  int vivos;
  pthread_mutex_lock(&I->trava);
  I->parar = 1;
  avancarLocked(I);
  relatoriosDescartarLocked(I);
  vivos = I->fiosVivos;
  pthread_cond_broadcast(&I->sinalCtl);
  pthread_cond_broadcast(&I->sinalRel);
  pthread_mutex_unlock(&I->trava);
  if (vivos >= 1) pthread_join(I->fioCtl, NULL);
  if (vivos >= 2) pthread_join(I->fioRel, NULL);
  pthread_mutex_lock(&I->trava);
  I->fiosVivos = 0;
  free(I->snapItens); I->snapItens = NULL;
  free(I->fontesLista); I->fontesLista = NULL;
  if (I->grupo) { rede_grupo_cancelar(I->grupo); rede_grupo_soltar(I->grupo); I->grupo = NULL; }
  if (I->grupoRel) { rede_grupo_cancelar(I->grupoRel); rede_grupo_soltar(I->grupoRel); I->grupoRel = NULL; }
  apagarSegredo(&I->conta, sizeof I->conta);
  srvidx_limpar(&I->idx);
  I->idxTag[0] = 0;
  pthread_mutex_unlock(&I->trava);
}

// ----------------------------------------------------------- UI snapshot
static JfEstado jfi_estado(JfInst *I, char *det, size_t tam) {
  JfEstado e;
  garantir(I);
  pthread_mutex_lock(&I->trava);
  conferirPerfilLocked(I);
  e = I->estado;
  if (det && tam) copiar(det, tam, I->detalhe);
  pthread_mutex_unlock(&I->trava);
  return e;
}

const char *jfi_servidor_curto(JfInst *I) {
  const char *b;
  pthread_mutex_lock(&I->trava);
  b = I->conta.base;
  if (!strncmp(b, "https://", 8)) b += 8;
  else if (!strncmp(b, "http://", 7)) b += 7;
  copiar(I->curto, sizeof I->curto, b);
  pthread_mutex_unlock(&I->trava);
  return I->curto;
}
const char *jfi_usuario(JfInst *I) {
  pthread_mutex_lock(&I->trava);
  copiar(I->nomeUsuario, sizeof I->nomeUsuario, I->estado == JF_EST_CONECTADO ? I->conta.usuarioNome : "");
  pthread_mutex_unlock(&I->trava);
  return I->nomeUsuario;
}
static int jfi_conectado(JfInst *I) {
  int c;
  pthread_mutex_lock(&I->trava);
  c = I->estado == JF_EST_CONECTADO && I->conta.token[0];
  pthread_mutex_unlock(&I->trava);
  return c;
}
static int jfi_qc_permitido(JfInst *I) {
  int q;
  pthread_mutex_lock(&I->trava);
  q = I->qcPermitido;
  pthread_mutex_unlock(&I->trava);
  return q;
}

static const char *textoErro(JfInst *I, int e);
static void definirEstadoLocked(JfInst *I, JfEstado e, const char *det) {
  I->estado = e;
  copiar(I->detalhe, sizeof I->detalhe, det);
}
// Failure for the Settings row: the UI translates the code; the log gets the
// English reason (no secret, no address).
static void definirErroLocked(JfInst *I, int e) {
  I->estado = JF_EST_ERRO;
  I->ultimoErro = e;
  I->detalhe[0] = 0;
  printf("[%s] action failed: %s\n", I->log, textoErro(I, e));
}
static int jfi_ultimo_erro(JfInst *I) {
  int e;
  pthread_mutex_lock(&I->trava);
  e = I->ultimoErro;
  pthread_mutex_unlock(&I->trava);
  return e;
}

static int jfi_definir_servidor(JfInst *I, const char *url) {
  char norm[512];
  int ok;
  garantir(I);
  if (!jellyfin_disponivel()) return 0;
  if (jf_url_normalizar_tipo(I->tipo, url, norm, sizeof norm) != JF_OK) {
    pthread_mutex_lock(&I->trava);
    definirErroLocked(I, JF_ERR_ENTRADA);
    pthread_mutex_unlock(&I->trava);
    return 0;
  }
  pthread_mutex_lock(&I->trava);
  conferirPerfilLocked(I);
  // A NEW SERVER IS A NEW IDENTITY. The old token, rows and sessions belong
  // to the previous server and are dropped before the check even starts.
  avancarLocked(I);
  if (strcmp(norm, I->conta.base)) {
    char dev[80];
    copiar(dev, sizeof dev, I->conta.dispositivoId);
    apagarSegredo(&I->conta, sizeof I->conta);
    I->conta.tipo = I->tipo;
    copiar(I->conta.dispositivoId, sizeof I->conta.dispositivoId, dev);
    copiar(I->conta.dispositivoNome, sizeof I->conta.dispositivoNome, jellyfin_backend_nome(jellyfin_backend()));
  }
  definirEstadoLocked(I, JF_EST_VERIFICANDO, "");
  ok = enfileirarLocked(I, T_VERIFICAR, norm, "");
  pthread_mutex_unlock(&I->trava);
  return ok;
}

static int jfi_entrar_quick_connect(JfInst *I) {
  int ok = 0;
  garantir(I);
  pthread_mutex_lock(&I->trava);
  conferirPerfilLocked(I);
  if (I->tipo == JF_TIPO_JELLYFIN && I->conta.base[0] && I->conta.servidorId[0] &&
      I->estado != JF_EST_QC_CODIGO && I->estado != JF_EST_ENTRANDO) {
    I->cancelEntrada++;
    definirEstadoLocked(I, JF_EST_ENTRANDO, "");
    ok = enfileirarLocked(I, T_QC, "", "");
  }
  pthread_mutex_unlock(&I->trava);
  return ok;
}

static int jfi_entrar_senha(JfInst *I, const char *usuario, char *senha) {
  int ok = 0;
  garantir(I);
  pthread_mutex_lock(&I->trava);
  conferirPerfilLocked(I);
  if (I->conta.base[0] && I->conta.servidorId[0] && usuario && *usuario && senha &&
      strlen(usuario) < 128 && strlen(senha) < 256 && I->estado != JF_EST_ENTRANDO) {
    I->cancelEntrada++;
    definirEstadoLocked(I, JF_EST_ENTRANDO, "");
    ok = enfileirarLocked(I, T_SENHA, usuario, senha);
    // The queue slot holds the password until the worker wipes it.
  }
  pthread_mutex_unlock(&I->trava);
  if (senha) apagarSegredo(senha, strlen(senha));
  return ok;
}

static void jfi_cancelar_entrada(JfInst *I) {
  pthread_mutex_lock(&I->trava);
  I->cancelEntrada++;
  if (I->jobCtl) rede_job_cancelar(I->jobCtl);
  if (I->estado == JF_EST_QC_CODIGO || I->estado == JF_EST_ENTRANDO)
    definirEstadoLocked(I, I->conta.servidorId[0] ? JF_EST_SERVIDOR_OK : JF_EST_SEM_SERVIDOR, "");
  pthread_mutex_unlock(&I->trava);
}

static void jfi_recarregar_bibliotecas(JfInst *I) {
  garantir(I);
  pthread_mutex_lock(&I->trava);
  conferirPerfilLocked(I);
  if (I->estado == JF_EST_CONECTADO) enfileirarLocked(I, T_BIBLIOTECAS, "", "");
  pthread_mutex_unlock(&I->trava);
}

static unsigned jfi_bibliotecas_probe(JfInst *I, int *ultimoOk) {
  unsigned v;
  pthread_mutex_lock(&I->trava);
  conferirPerfilLocked(I);
  v = I->bibSeq;
  if (ultimoOk) *ultimoOk = I->bibOk;
  pthread_mutex_unlock(&I->trava);
  return v;
}

// "Testar conexao": one library refresh tagged with its own id (0 when not
// connected or the queue is full).
static unsigned jfi_testar_bibliotecas(JfInst *I) {
  unsigned id = 0;
  garantir(I);
  pthread_mutex_lock(&I->trava);
  conferirPerfilLocked(I);
  if (I->estado == JF_EST_CONECTADO) {
    unsigned novo = ++I->bibProxId;
    if (!novo) novo = ++I->bibProxId;
    if (enfileirarLocked(I, T_BIBLIOTECAS, "", "")) {
      I->filaCtl[(I->iniCtl + I->nCtl - 1) % JF_FILA_CTL].probeId = novo;
      id = novo;
    }
  }
  pthread_mutex_unlock(&I->trava);
  return id;
}

// 0 while probe `id` is pending; 1 when it ended (*ok: it succeeded). A newer
// probe that already ended settles an older one as not-OK.
static int jfi_teste_bibliotecas_estado(JfInst *I, unsigned id, int *ok) {
  int fim;
  if (ok) *ok = 0;
  if (!id) return 1;
  pthread_mutex_lock(&I->trava);
  conferirPerfilLocked(I);
  fim = I->bibTesteId && (int)(I->bibTesteId - id) >= 0;
  if (fim && ok) *ok = I->bibTesteId == id ? I->bibTesteOk : 0;
  pthread_mutex_unlock(&I->trava);
  return fim;
}

static unsigned jfi_fileiras_versao(JfInst *I) {
  unsigned v;
  pthread_mutex_lock(&I->trava);
  conferirPerfilLocked(I);
  v = I->snapVersao;
  pthread_mutex_unlock(&I->trava);
  return v;
}

static int jfi_chave_fileira(JfInst *I, const char *chave) { return chave && !strncmp(chave, I->prefixoFila, strlen(I->prefixoFila)); }

static int jfi_fileiras_copiar(JfInst *I, CatItem *itens, int maxItens, CatFileira *fils, int maxFils, int *nItens) {
  int r, nf = 0, ni = 0;
  if (nItens) *nItens = 0;
  pthread_mutex_lock(&I->trava);
  conferirPerfilLocked(I);
  for (r = 0; r < I->nSnapFils && nf < maxFils; r++) {
    const CatFileira *f = &I->snapFils[r];
    if (ni + f->n > maxItens) break;
    if (itens) memcpy(itens + ni, I->snapItens + f->ini, sizeof(CatItem) * (size_t)f->n);
    fils[nf] = *f;
    fils[nf].ini = ni;
    ni += f->n;
    nf++;
  }
  pthread_mutex_unlock(&I->trava);
  if (nItens) *nItens = ni;
  return nf;
}

static int jfi_pagina(JfInst *I, const char *chave, int inicio, int limite,
                      CatItem *out, int max, int *total, int *raw) {
  JfConta c;
  if (raw) *raw = 0;
  unsigned g;
  int n;
  if (total) *total = 0;
  if (!jfi_chave_fileira(I, chave) || !out || max <= 0 || inicio < 0 || limite <= 0) return -1;
  if (limite > 100) limite = 100;
  if (!strcmp(chave + strlen(I->prefixoFila), "nextup")) {
    if (total) *total = 0;
    if (inicio) return 0;
    n = jfi_atividade(I, "nextup", out, max);
    if (total && n > 0) *total = n;
    if (raw && n > 0) *raw = n;
    return n;
  }
  RedeJob *j = NULL;
  pthread_mutex_lock(&I->trava);
  conferirPerfilLocked(I);
  if (I->estado != JF_EST_CONECTADO) { pthread_mutex_unlock(&I->trava); return -1; }
  c = I->conta; g = I->geracao;
  if (I->grupo) j = rede_job_criar(I->grupo);
  pthread_mutex_unlock(&I->trava);
  { const char *id = chave + strlen(I->prefixoFila);
    if (!strcmp(id, "collections") || !strcmp(id, "playlists") || !strncmp(id, "list_", 5)) {
      RedeResposta r;
      char rota[480], limpo[40];
      int e;
      if (!strncmp(id, "list_", 5)) {
        if (!jfid_hex_limpo(id + 5, limpo, 32)) { apagarSegredo(&c, sizeof c); return -1; }
        snprintf(rota, sizeof rota, "/Playlists/%s/Items?UserId=%s&StartIndex=%d&Limit=%d&Fields=ProviderIds,Overview", limpo, c.usuarioId, inicio, limite);
      } else snprintf(rota, sizeof rota,
        "%s%s%sIncludeItemTypes=%s&Recursive=true&Fields=ProviderIds,Overview&StartIndex=%d&Limit=%d",
        c.tipo == JF_TIPO_EMBY ? "/Users/" : "/Items?userId=", c.usuarioId,
        c.tipo == JF_TIPO_EMBY ? "/Items?" : "&", !strcmp(id, "collections") ? "BoxSet" : "Playlist", inicio, limite);
      e = pedir(&c, c.base, j, "GET", rota, NULL, "collection items", JF_PRAZO_LISTA_MS, &r);
      n = e ? e : jf_ler_itensEx(&c, r.corpo, r.n_corpo, out, max, total, raw);
      rede_resposta_limpar(&r);
    } else {
      n = jf_itensEx(&c, j, id, inicio, limite, out, max, total, raw);
    }
  }
  rede_job_soltar(j);
  apagarSegredo(&c, sizeof c);
  pthread_mutex_lock(&I->trava);
  conferirPerfilLocked(I);
  if (g != I->geracao) n = -1;
  pthread_mutex_unlock(&I->trava);
  return n;
}

static int jfi_atividade(JfInst *I, const char *modo, CatItem *out, int max) {
  JfConta c;
  RedeJob *j = NULL;
  RedeResposta r;
  char caminho[480];
  unsigned g;
  int n, e;
  if (strcmp(modo, "resume") && strcmp(modo, "nextup")) return -1;
  pthread_mutex_lock(&I->trava);
  conferirPerfilLocked(I);
  if (I->estado != JF_EST_CONECTADO) { pthread_mutex_unlock(&I->trava); return 0; }
  c = I->conta; g = I->geracao;
  if (I->grupo) j = rede_job_criar(I->grupo);
  pthread_mutex_unlock(&I->trava);
  if (!strcmp(modo, "nextup"))
    snprintf(caminho, sizeof caminho, "/Shows/NextUp?userId=%s&Limit=%d&Fields=ProviderIds,Overview&EnableUserData=true", c.usuarioId, max);
  else if (c.tipo == JF_TIPO_EMBY)
    snprintf(caminho, sizeof caminho, "/Users/%s/Items/Resume?Limit=%d&Fields=ProviderIds,Overview&EnableUserData=true", c.usuarioId, max);
  else snprintf(caminho, sizeof caminho, "/UserItems/Resume?userId=%s&Limit=%d&Fields=ProviderIds,Overview&EnableUserData=true", c.usuarioId, max);
  e = pedir(&c, c.base, j, "GET", caminho, NULL, "activity", JF_PRAZO_LISTA_MS, &r);
  n = e;
  if (!e) {
    const char *ai, *af, *p;
    n = 0;
    if (blocoRaiz(r.corpo, r.corpo + r.n_corpo, "Items", &ai, &af)) {
      p = ai + 1;
      while (n < max && (p = elemento(p, af)) != NULL) {
        const char *f = depoisElemento(p), *ui, *uf;
        char tipo[24] = "", serie[40] = "", data[64] = "";
        CatItem *it = &out[n];
        if (!f) break;
        txtRaiz(p, f, "Type", tipo, sizeof tipo);
        if (!strcmp(tipo, "Episode") && txtRaiz(p, f, "SeriesId", serie, sizeof serie)) {
          SrvIdxItem s = {0};
          pthread_mutex_lock(&I->trava);
          for (int k = 0; k < I->idx.n; k++)
            if (I->idx.v[k].tipo == 's' && !strcmp(I->idx.v[k].item, serie)) { s = I->idx.v[k]; break; }
          pthread_mutex_unlock(&I->trava);
          if (jf_detalhe(&c, j, serie, it) == JF_OK) {
            double dur = numRaiz(p, f, "RunTimeTicks", 0), pos = 0;
            if (s.imdb[0]) copiar(it->imdb, sizeof it->imdb, s.imdb);
            else if (s.tmdb > 0) snprintf(it->imdb, sizeof it->imdb, "tmdb:%ld", s.tmdb);
            it->temporada = (int)numRaiz(p, f, "ParentIndexNumber", 0);
            it->episodio = (int)numRaiz(p, f, "IndexNumber", 0);
            txtRaiz(p, f, "Name", it->nomeEpisodio, sizeof it->nomeEpisodio);
            if (blocoRaiz(p, f, "UserData", &ui, &uf)) {
              pos = numRaiz(ui, uf, "PlaybackPositionTicks", 0);
              if (txtRaiz(ui, uf, "LastPlayedDate", data, sizeof data)) it->retomadoMs = srvidx_iso(data) * 1000LL;
            }
            it->progresso = dur > pos && pos > 0 ? (int)(pos * 100.0 / dur) : 0;
            it->restanteMin = dur > pos ? (int)(jf_seg((long long)(dur - pos)) / 60.0) : 0;
            n++;
          }
        } else if (itemDeEx(&c, p, f, it, 1)) n++;
        p = f;
      }
    }
  }
  rede_resposta_limpar(&r);
  rede_job_soltar(j);
  apagarSegredo(&c, sizeof c);
  pthread_mutex_lock(&I->trava);
  conferirPerfilLocked(I);
  if (g != I->geracao) n = -1;
  pthread_mutex_unlock(&I->trava);
  return n;
}

// ------------------------------------------------------ worker: control
// Snapshot of what a task needs, taken under I->trava; the network runs on the
// copy. Returns the job to use (NULL if the generation already moved).
static RedeJob *abrirTarefa(JfInst *I, const Tarefa *t, JfConta *c) {
  RedeJob *j = NULL;
  pthread_mutex_lock(&I->trava);
  if (t->geracao == I->geracao && I->grupo) {
    *c = I->conta;
    j = rede_job_criar(I->grupo);
    I->jobCtl = j;
  }
  pthread_mutex_unlock(&I->trava);
  return j;
}
// 1 when the task may still publish (same generation, job not cancelled).
static int aindaVale(JfInst *I, const Tarefa *t, RedeJob *j) {
  return t->geracao == I->geracao && rede_job_estado(j) == REDE_OK;
}
static void fecharTarefa(JfInst *I, RedeJob *j) {
  pthread_mutex_lock(&I->trava);
  // The probe is not cleared here: trabalharCtl ends whatever is left of it.
  if (I->jobCtl == j) I->jobCtl = NULL;
  pthread_mutex_unlock(&I->trava);
  rede_job_soltar(j);
}

static const char *textoErro(JfInst *I, int e) {
  switch (e) {
    case JF_ERR_REDE: return "server did not answer";
    case JF_ERR_AUTH: return "sign-in refused";
    case JF_ERR_ENTRADA: return "invalid address";
    case JF_ERR_HTTP: return "server error";
    case JF_ERR_FORMATO: return I->tipo == JF_TIPO_EMBY ? "not an Emby server" : "not a Jellyfin server";
    case JF_ERR_INDISPONIVEL: return "unavailable on this platform";
    case JF_ERR_EXPIRADO: return "code expired";
    case JF_ERR_QC_DESLIGADO: return "Quick Connect is off on this server";
    default: return "failed";
  }
}

// Under I->trava, after a 401 on an authenticated call: the token is dead. Keep
// the server so the person only signs in again.
static void expirouLocked(JfInst *I) {
  avancarLocked(I);
  apagarSegredo(I->conta.token, sizeof I->conta.token);
  I->conta.usuarioId[0] = 0;
  gravarConta(I, &I->conta, I->perfilLido);
  definirEstadoLocked(I, JF_EST_EXPIROU, "session expired");
}

static void publicarConta(JfInst *I, const Tarefa *t, RedeJob *j, JfConta *c) {
  int qc = -1;
  pthread_mutex_lock(&I->trava);
  if (aindaVale(I, t, j)) {
    int mesmoServidor = I->conta.servidorId[0] && !strcmp(I->conta.servidorId, c->servidorId);
    copiar(c->dispositivoNome, sizeof c->dispositivoNome, I->conta.dispositivoNome);
    c->hlsVisto = mesmoServidor ? (c->hlsVisto || I->hlsVisto) : 0;
    I->conta = *c;
    I->hlsVisto = I->conta.hlsVisto;
    gravarConta(I, &I->conta, I->perfilLido);
    idxConferirLocked(I);
    definirEstadoLocked(I, JF_EST_CONECTADO, I->conta.servidorNome);
    qc = enfileirarLocked(I, T_BIBLIOTECAS, "", "");
  }
  pthread_mutex_unlock(&I->trava);
  (void)qc;
}

static void tarefaVerificar(JfInst *I, const Tarefa *t) {
  JfConta c;
  RedeJob *j = abrirTarefa(I, t, &c);
  int e, qc;
  if (!j) return;
  e = jf_publico(t->a, j, &c);
  qc = e == JF_OK ? jf_qc_habilitado(&c, j) : 0;
  pthread_mutex_lock(&I->trava);
  if (aindaVale(I, t, j)) {
    if (e == JF_OK) {
      char det[160];
      I->conta = c;
      I->qcPermitido = qc > 0;
      gravarConta(I, &I->conta, I->perfilLido);
      idxConferirLocked(I);
      snprintf(det, sizeof det, "%s · %s", c.servidorNome[0] ? c.servidorNome : jf_tipo_nome(I->tipo), c.versao);
      definirEstadoLocked(I, JF_EST_SERVIDOR_OK, det);
    } else definirErroLocked(I, e);
  }
  pthread_mutex_unlock(&I->trava);
  fecharTarefa(I, j);
}

static void tarefaSenha(JfInst *I, Tarefa *t) {
  JfConta c;
  RedeJob *j = abrirTarefa(I, t, &c);
  int e;
  if (!j) { apagarSegredo(t->b, sizeof t->b); return; }
  e = jf_autenticar_senha(&c, j, t->a, t->b);   // wipes t->b
  apagarSegredo(t->b, sizeof t->b);
  if (e == JF_OK) publicarConta(I, t, j, &c);
  else {
    pthread_mutex_lock(&I->trava);
    if (aindaVale(I, t, j)) definirErroLocked(I, e);
    pthread_mutex_unlock(&I->trava);
  }
  apagarSegredo(&c, sizeof c);
  fecharTarefa(I, j);
}

static void tarefaQc(JfInst *I, const Tarefa *t) {
  JfConta c;
  RedeJob *j = abrirTarefa(I, t, &c);
  char segredo[160], codigo[16];
  unsigned meu, inicio;
  int e;
  if (!j) return;
  meu = t->entrada;
  e = jf_qc_iniciar(&c, j, segredo, sizeof segredo, codigo, sizeof codigo);
  if (e) {
    pthread_mutex_lock(&I->trava);
    if (aindaVale(I, t, j)) {
      if (e == JF_ERR_QC_DESLIGADO) I->qcPermitido = 0;
      definirErroLocked(I, e);
    }
    pthread_mutex_unlock(&I->trava);
    fecharTarefa(I, j);
    return;
  }
  pthread_mutex_lock(&I->trava);
  if (aindaVale(I, t, j) && meu == I->cancelEntrada) definirEstadoLocked(I, JF_EST_QC_CODIGO, codigo);
  pthread_mutex_unlock(&I->trava);
  inicio = (unsigned)agoraMs();
  // POLLING ENDS on approval, expiry (404), cancel, profile switch or the
  // 5-minute ceiling: no Quick Connect poll survives leaving the screen.
  for (;;) {
    unsigned k;
    int vivo;
    for (k = 0; k < JF_QC_INTERVALO_MS / 100u; k++) {
      struct timespec d = { 0, 100 * 1000000L };
      pthread_mutex_lock(&I->trava);
      vivo = aindaVale(I, t, j) && meu == I->cancelEntrada && !I->parar;
      pthread_mutex_unlock(&I->trava);
      if (!vivo) goto fim;
      nanosleep(&d, NULL);
    }
    if ((unsigned)agoraMs() - inicio > JF_QC_TETO_MS) { e = JF_ERR_EXPIRADO; break; }
    e = jf_qc_conferir(&c, j, segredo);
    if (e == 1) { e = jf_qc_autenticar(&c, j, segredo); break; }
    if (e < 0) break;
  }
  if (e == JF_OK) publicarConta(I, t, j, &c);
  else {
    pthread_mutex_lock(&I->trava);
    if (aindaVale(I, t, j) && meu == I->cancelEntrada) definirErroLocked(I, e);
    pthread_mutex_unlock(&I->trava);
  }
fim:
  apagarSegredo(segredo, sizeof segredo);
  apagarSegredo(&c, sizeof c);
  fecharTarefa(I, j);
}

// THE MATCHING INDEX PASS. With an index already loaded (disk or a previous
// pass) only items saved since its newest save time are asked; then the
// server's movie+series count is compared with the merged index, and only a
// difference (something was deleted) pays for a full rebuild. Episodes are
// fetched on demand (consultar) and survive a rebuild.
static void indexar(JfInst *I, const Tarefa *t, RedeJob *j, const JfConta *c, const JfBiblioteca *libs, int nl) {
  SrvIdx novo;
  char tag[SRV_VISTO_TAG_MAX + 1], *txt = NULL;
  long long marca;
  unsigned long long snapSeq;
  int nAtual, totalTodos = -1, total = 0, inicio, vistos, e = JF_OK, incremental, passada, perfil = -1;
  pthread_mutex_lock(&I->trava);
  if (!aindaVale(I, t, j)) { pthread_mutex_unlock(&I->trava); return; }
  idxConferirLocked(I);
  marca = I->idx.marca;
  nAtual = srvidx_n_tipo(&I->idx, 'm') + srvidx_n_tipo(&I->idx, 's');
  copiar(tag, sizeof tag, I->idxTag);
  snapSeq = I->vistoSeq;
  pthread_mutex_unlock(&I->trava);
  if (!tag[0]) return;
  incremental = marca > 0 && nAtual > 0;
  for (passada = 0; passada < 2; passada++) {
    srvidx_iniciar(&novo);
    if (!c->bibliotecas[0]) {
      if (incremental) {
        e = jf_indice_biblioteca(c, j, NULL, 0, 0, 0, &novo, &totalTodos);
        if (e < 0) break;
        e = JF_OK;
      }
      inicio = 0;
      do {
        pthread_mutex_lock(&I->trava);
        if (!aindaVale(I, t, j)) e = JF_ERR_CANCELADO;
        pthread_mutex_unlock(&I->trava);
        if (e != JF_OK) break;
        vistos = jf_indice_biblioteca(c, j, NULL, inicio, JF_PAGINA_INDICE, incremental ? marca : 0, &novo, &total);
        if (vistos < 0) { e = vistos; break; }
        if (!vistos) break;
        inicio += vistos;
      } while (inicio < total && novo.n < SRVIDX_MAX);
    } else {
      totalTodos = 0;
      for (int i = 0; i < nl && e == JF_OK; i++) {
        if (!srv_biblioteca_selecionada(c->bibliotecas, libs[i].id)) continue;
        int subTotal = 0;
        if (incremental) {
          e = jf_indice_biblioteca(c, j, libs[i].id, 0, 0, 0, &novo, &subTotal);
          if (e < 0) break;
          e = JF_OK;
          totalTodos += subTotal;
        }
        inicio = 0;
        total = 0;
        do {
          pthread_mutex_lock(&I->trava);
          if (!aindaVale(I, t, j)) e = JF_ERR_CANCELADO;
          pthread_mutex_unlock(&I->trava);
          if (e != JF_OK) break;
          vistos = jf_indice_biblioteca(c, j, libs[i].id, inicio, JF_PAGINA_INDICE, incremental ? marca : 0, &novo, &total);
          if (vistos < 0) { e = vistos; break; }
          if (!vistos) break;
          inicio += vistos;
        } while (inicio < total && novo.n < SRVIDX_MAX);
        if (!incremental && e == JF_OK) totalTodos += total;
      }
      total = totalTodos;
    }
    if (e != JF_OK) break;
    char desmImdb[64][12]; char desmTipo[64]; int nDesm = 0;
    long long agoraWall = (long long)time(NULL) * 1000LL;
    pthread_mutex_lock(&I->trava);
    if (!aindaVale(I, t, j) || strcmp(tag, I->idxTag)) {
      e = JF_ERR_CANCELADO;
    } else {
      unsigned long long agoraImp = agoraMs();
      for (int qi = 0; qi < novo.n; qi++) {
        SrvIdxItem *nv = &novo.v[qi];
        unsigned char pendV = 0;
        const SrvIdxItem *old = NULL;
        if (nv->tipo != 'm' && nv->tipo != 's') continue;
        if (srvvisto_pendencia(I->vistoPend, I->nVistoPend, nv->item, nv->imdb, 0, 0, &pendV) ||
            vistoLocalRecenteLocked(I, nv->item, snapSeq, &pendV)) {
          nv->visto = pendV;
          continue;
        }
        for (int oj = 0; oj < I->idx.n; oj++) {
          if (!strcmp(I->idx.v[oj].item, nv->item)) { old = &I->idx.v[oj]; break; }
        }
        if (nv->visto) {
          ultImportRegistrarLocked(I, nv->item, 1, agoraImp);
        } else if (old && old->visto) {
          ultImportRegistrarLocked(I, nv->item, 0, agoraImp);
          // Nao apaga o historico local quando outro servidor ainda marca o
          // titulo como visto. A consulta aos pares roda FORA do I->trava:
          // dois imports simultaneos travariam um ao outro na ordem inversa.
          if (nv->imdb[0] && nDesm < 64) {
            copiar(desmImdb[nDesm], sizeof desmImdb[0], nv->imdb);
            desmTipo[nDesm] = nv->tipo;
            nDesm++;
          }
        }
      }
      if (incremental) {
        srvidx_juntar(&I->idx, &novo);
        I->idxVersao++;
        nAtual = srvidx_n_tipo(&I->idx, 'm') + srvidx_n_tipo(&I->idx, 's');
      } else {
        int k;
        for (k = 0; k < I->idx.n; k++) if (I->idx.v[k].tipo == 'e') srvidx_por(&novo, &I->idx.v[k]);
        srvidx_limpar(&I->idx);
        I->idx = novo;
        I->idx.total = total;
        I->idxVersao++;
        srvidx_iniciar(&novo);
        nAtual = srvidx_n_tipo(&I->idx, 'm') + srvidx_n_tipo(&I->idx, 's');
      }
    }
    pthread_mutex_unlock(&I->trava);
    for (int di = 0; di < nDesm; di++) {
      SrvAchado oa;
      const char *tp = desmTipo[di] == 's' ? "series" : "movie";
      int outro = (I->tipo != JF_TIPO_JELLYFIN && jellyfin_tem(desmImdb[di], tp, &oa) && oa.visto) ||
                  (I->tipo != JF_TIPO_EMBY && emby_tem(desmImdb[di], tp, &oa) && oa.visto) ||
                  (plex_tem(desmImdb[di], tp, &oa) && oa.visto);
      if (!outro) cat_historico_definir_tempo(desmImdb[di], tp, 0, agoraWall);
    }
    srvidx_limpar(&novo);
    if (e != JF_OK) break;
    // WATCHED STATE BACK (#617): the per-user flag the server reports lands
    // in the catalogue history (cat_visto's remote-known path); the person's
    // own unmark still wins inside contapend.
    pthread_mutex_lock(&I->trava);
    { int i;
      for (i = 0; i < I->idx.n; i++) {
        unsigned char pendV = 0;
        if ((I->idx.v[i].tipo != 'm' && I->idx.v[i].tipo != 's') || !I->idx.v[i].imdb[0]) continue;
        if (srvvisto_pendencia(I->vistoPend, I->nVistoPend, I->idx.v[i].item, I->idx.v[i].imdb, 0, 0, &pendV) ||
            vistoLocalRecenteLocked(I, I->idx.v[i].item, snapSeq, NULL))
          continue;
        if (I->idx.v[i].visto) {
          ultImportRegistrarLocked(I, I->idx.v[i].item, 1, agoraMs());
          cat_historico_definir_tempo(I->idx.v[i].imdb, I->idx.v[i].tipo == 's' ? "series" : "movie",
                                    // Watched without a date: keep any newer known mark (ms 0 = "now").
                                    1, I->idx.v[i].vistoMs > 0 ? I->idx.v[i].vistoMs : 1);
        }
      }
    }
    snapSeq = I->vistoSeq;
    pthread_mutex_unlock(&I->trava);
    printf("[%s] index: %d title(s), %s pass\n", I->log, nAtual, incremental ? "incremental" : "full");
    // Deletions are invisible to an incremental pass: a count that disagrees
    // with the server's means rows to drop, so rebuild once.
    if (!incremental || totalTodos < 0 || totalTodos == nAtual) break;
    incremental = 0;
  }
  srvidx_limpar(&novo);
  if (e == JF_ERR_AUTH) {
    pthread_mutex_lock(&I->trava);
    if (aindaVale(I, t, j)) expirouLocked(I);
    pthread_mutex_unlock(&I->trava);
    return;
  }
  if (e != JF_OK) return;
  pthread_mutex_lock(&I->trava);
  if (aindaVale(I, t, j) && !strcmp(tag, I->idxTag)) {
    txt = srvidx_serializar(&I->idx, tag);
    perfil = I->perfilLido;
  }
  pthread_mutex_unlock(&I->trava);
  if (txt && perfil >= 0) srvidx_gravar_texto(perfil, I->idxTipo, txt);
  free(txt);
}

static void tarefaBibliotecas(JfInst *I, const Tarefa *t) {
  JfConta c;
  RedeJob *j = abrirTarefa(I, t, &c);
  JfBiblioteca libs[JF_FIL_MAX];
  CatItem *itens;
  CatFileira *fils;                      // libraries + Next Up, heap (see JF_FIL_MAX)
  int nl, nf = 0, ni = 0, e = JF_OK, i, por;
  if (!j) {
    pthread_mutex_lock(&I->trava);
    probeTarefaConcluirLocked(I, t, 0);
    pthread_mutex_unlock(&I->trava);
    return;
  }
  itens = calloc((size_t)JF_ITENS_MAX, sizeof *itens);
  fils = calloc((size_t)JF_FIL_MAX + 1, sizeof *fils);
  if (!itens || !fils) {
    free(itens); free(fils);
    pthread_mutex_lock(&I->trava);
    probeTarefaConcluirLocked(I, t, 0);
    pthread_mutex_unlock(&I->trava);
    fecharTarefa(I, j);
    return;
  }
  if (c.tipo == JF_TIPO_EMBY && c.connectKey[0] && c.connectUser[0]) {
    EmConnectServidor server = {0};
    copiar(server.id, sizeof server.id, c.servidorId); copiar(server.chave, sizeof server.chave, c.connectKey);
    copiar(server.local, sizeof server.local, c.base);
    e = em_connect_trocar(&c, &server, c.connectUser, j); apagarSegredo(&server, sizeof server);
    if (e == JF_OK) {
      pthread_mutex_lock(&I->trava);
      if (aindaVale(I, t, j)) { I->conta = c; gravarConta(I, &c, I->perfilLido); }
      pthread_mutex_unlock(&I->trava);
    }
  }
  if (e == JF_OK && !c.aio.conhecido) {
    JfConta publico = {.tipo = c.tipo};
    if (jf_publico(c.base, j, &publico) == JF_OK && !strcmp(c.servidorId, publico.servidorId)) {
      c.aio = publico.aio;
      pthread_mutex_lock(&I->trava);
      if (aindaVale(I, t, j)) I->conta.aio = c.aio;
      pthread_mutex_unlock(&I->trava);
    }
  }
  nl = e == JF_OK ? jf_bibliotecas(&c, j, libs, JF_FIL_MAX) : e;
  if (nl < 0) e = nl;
  int nsel = 0;
  for (i = 0; i < nl; i++)
    if (srv_biblioteca_selecionada(c.bibliotecas, libs[i].id)) nsel++;
  por = jf_por_fileira(nsel);
  // Reserve one row for Next Up within the fixed memory budget.
  if (nsel > 0 && por * nsel > JF_ITENS_MAX - JF_POR_FILEIRA) {
    por = (JF_ITENS_MAX - JF_POR_FILEIRA) / nsel;
    if (por < 1) por = 1;
  }
  for (i = 0; i < nl && e == JF_OK; i++) {
    if (!srv_biblioteca_selecionada(c.bibliotecas, libs[i].id)) continue;
    int total, n = jf_itens(&c, j, libs[i].id, 0, por, itens + ni, por, &total);
    if (n < 0) { e = n; break; }
    if (!n) continue;
    memset(&fils[nf], 0, sizeof fils[nf]);
    snprintf(fils[nf].chave, sizeof fils[nf].chave, "%s%s", I->prefixoFila, libs[i].id);
    snprintf(fils[nf].titulo, sizeof fils[nf].titulo, "%s · %s", libs[i].nome, jf_tipo_nome(I->tipo));
    copiar(fils[nf].tipo, sizeof fils[nf].tipo, libs[i].tipo);
    fils[nf].ini = ni; fils[nf].n = n;
    ni += n; nf++;
  }
  // NextUp episodes need the series index to become catalogue identities.
  if (e == JF_OK) indexar(I, t, j, &c, libs, nl);
  // Optional NextUp: an unsupported endpoint must not hide libraries.
  if (e == JF_OK && ni < JF_ITENS_MAX) {
    int room = JF_ITENS_MAX - ni;
    int n = jfi_atividade(I, "nextup", itens + ni, room < JF_POR_FILEIRA ? room : JF_POR_FILEIRA);
    if (n > 0) {
      memset(&fils[nf], 0, sizeof fils[nf]);
      snprintf(fils[nf].chave, sizeof fils[nf].chave, "%snextup", I->prefixoFila);
      copiar(fils[nf].titulo, sizeof fils[nf].titulo, c.servidorNome);
      copiar(fils[nf].tipo, sizeof fils[nf].tipo, "series");
      fils[nf].ini = ni; fils[nf].n = n;
      ni += n; nf++;
    }
  }
  pthread_mutex_lock(&I->trava);
  if (aindaVale(I, t, j)) {
    if (e == JF_ERR_AUTH) expirouLocked(I);
    else if (e == JF_OK) {
      // The periodic refresh usually brings the same rows: the Home is only
      // rebuilt when something a row shows changed.
      int igual = nf == I->nSnapFils && ni == I->nSnapItens && I->snapItens;
      for (i = 0; igual && i < nf; i++)
        igual = !strcmp(fils[i].chave, I->snapFils[i].chave) && fils[i].n == I->snapFils[i].n;
      for (i = 0; igual && i < ni; i++)
        igual = !strcmp(itens[i].imdb, I->snapItens[i].imdb) && itens[i].progresso == I->snapItens[i].progresso &&
                !strcmp(itens[i].poster, I->snapItens[i].poster);
      free(I->snapItens);
      I->snapItens = itens; itens = NULL;
      memcpy(I->snapFils, fils, sizeof(CatFileira) * (size_t)nf);
      I->nSnapFils = nf; I->nSnapItens = ni;
      if (!igual) I->snapVersao++;
    }
    I->bibOk = e == JF_OK;
    I->bibSeq++;
    probeTarefaConcluirLocked(I, t, e == JF_OK);
  } else probeTarefaConcluirLocked(I, t, 0);
  pthread_mutex_unlock(&I->trava);
  free(itens);
  free(fils);
  apagarSegredo(&c, sizeof c);
  fecharTarefa(I, j);
}

// Under I->trava. Check-in sessions by URL for freshly listed sources; the
// oldest one never started is evicted when the table is full.
static void registrarSessoesLocked(JfInst *I, const JfPlayback *pb, int n) {
  int novoHls = 0;
  for (int i = 0; i < n; i++) if (pb->sessao[i].metodo != JF_METODO_DIRETO) novoHls = 1;
  if (novoHls) {
    int gravar = !I->hlsVisto || !I->conta.hlsVisto;
    I->hlsVisto = 1;
    I->conta.hlsVisto = 1;
    if (gravar && I->perfilLido >= 0) gravarConta(I, &I->conta, I->perfilLido);
  }
  int i, k;
  for (i = 0; i < n && i < pb->n; i++) {
    int alvo = -1;
    unsigned long long velho = ~0ull;
    for (k = 0; k < JF_SESSOES; k++) {
      if (!I->sessoes[k].ativo) { alvo = k; break; }
      if (!I->sessoes[k].iniciado && I->sessoes[k].criadoMs < velho) { velho = I->sessoes[k].criadoMs; alvo = k; }
    }
    if (alvo < 0) break;
    memset(&I->sessoes[alvo], 0, sizeof I->sessoes[alvo]);
    I->sessoes[alvo].ativo = 1;
    I->sessoes[alvo].geracao = I->geracao;
    I->sessoes[alvo].criadoMs = agoraMs();
    I->sessoes[alvo].s = pb->sessao[i];
  }
}

static void tarefaFontes(JfInst *I, const Tarefa *t) {
  JfConta c;
  RedeJob *j = abrirTarefa(I, t, &c);
  char tag[JFID_TAG + 1], item[JFID_ITEM + 1];
  JfPlayback *pb;
  int e;
  if (!j) return;
  pb = malloc(sizeof *pb);
  if (!pb || !jfid_partes_p(I->prefixoId, t->a, tag, item)) e = JF_ERR_ENTRADA;
  else if (strncmp(c.servidorId, tag, JFID_TAG)) e = JF_ERR_OUTRO_SERVIDOR;
  else e = jf_playbackinfo(&c, j, item, jellyfin_backend(), pb);
  pthread_mutex_lock(&I->trava);
  if (aindaVale(I, t, j) && !strcmp(I->fontesAlvo, t->a)) {
    if (e == JF_ERR_AUTH) { expirouLocked(I); }
    else if (e != JF_OK) I->fontesEstado = JF_FONTES_FALHOU;
    else {
      int i, k;
      free(I->fontesLista);
      I->fontesLista = pb->n ? malloc(sizeof(Stream) * (size_t)pb->n) : NULL;
      I->nFontes = I->fontesLista ? pb->n : 0;
      if (I->nFontes) memcpy(I->fontesLista, pb->fonte, sizeof(Stream) * (size_t)I->nFontes);
      I->fontesEstado = JF_FONTES_PRONTO;
      (void)i; (void)k;
      registrarSessoesLocked(I, pb, I->nFontes);
    }
  }
  pthread_mutex_unlock(&I->trava);
  if (pb) { apagarSegredo(pb, sizeof *pb); free(pb); }
  apagarSegredo(&c, sizeof c);
  fecharTarefa(I, j);
}

static void tarefaSair(JfInst *I, Tarefa *t) {
  JfConta c;
  char *b, *tok, *dev;
  RedeJob *j;
  memset(&c, 0, sizeof c);
  c.tipo = I->tipo;
  b = t->a; tok = strchr(b, '\n');
  if (tok) { *tok++ = 0; dev = strchr(tok, '\n'); if (dev) *dev++ = 0; } else dev = NULL;
  copiar(c.base, sizeof c.base, b);
  copiar(c.token, sizeof c.token, tok);
  copiar(c.dispositivoId, sizeof c.dispositivoId, dev);
  apagarSegredo(t->a, sizeof t->a);
  pthread_mutex_lock(&I->trava);
  j = (t->geracao == I->geracao && I->grupo) ? rede_job_criar(I->grupo) : NULL;
  pthread_mutex_unlock(&I->trava);
  if (j && c.token[0]) jf_sair(&c, j);
  if (j) rede_job_soltar(j);
  apagarSegredo(&c, sizeof c);
}

static void *trabalharCtl(void *u) {
  JfInst *I = u;
  for (;;) {
    Tarefa t;
    pthread_mutex_lock(&I->trava);
    while (!I->parar && !I->nCtl) pthread_cond_wait(&I->sinalCtl, &I->trava);
    if (I->parar) { pthread_mutex_unlock(&I->trava); break; }
    t = I->filaCtl[I->iniCtl];
    apagarSegredo(&I->filaCtl[I->iniCtl], sizeof I->filaCtl[I->iniCtl]);
    I->iniCtl = (I->iniCtl + 1) % JF_FILA_CTL;
    I->nCtl--;
    // The probe leaves the queue and becomes the running one in the same
    // critical section: a cancel in between always sees it (and ends it once).
    I->probeAtivoId = t.probeId; I->probeAtivoPerfil = t.probeId ? t.perfil : -1;
    pthread_mutex_unlock(&I->trava);
    switch (t.tipo) {
      case T_VERIFICAR: tarefaVerificar(I, &t); break;
      case T_QC: tarefaQc(I, &t); break;
      case T_SENHA: tarefaSenha(I, &t); break;
      case T_BIBLIOTECAS: tarefaBibliotecas(I, &t); break;
      case T_FONTES: tarefaFontes(I, &t); break;
      case T_SAIR: tarefaSair(I, &t); break;
      default: break;
    }
    // No task returns with its probe still "running": it ends as a failure.
    pthread_mutex_lock(&I->trava);
    probeTarefaConcluirLocked(I, &t, 0);
    pthread_mutex_unlock(&I->trava);
    apagarSegredo(&t, sizeof t);
  }
  return NULL;
}

// ------------------------------------------------------ worker: check-ins & #617
static int vistoDevidoLocked(const JfInst *I, unsigned long long agora, unsigned long long *proxMinOut) {
  int escolhido = -1;
  unsigned long long menorProx = ~0ull;
  if (I->estado != JF_EST_CONECTADO || !I->conta.token[0] || !I->grupoRel) return -1;
  for (int i = 0; i < I->nVistoPend; i++) {
    unsigned long long px = I->vistoPend[i].proxMs > 0 ? (unsigned long long)I->vistoPend[i].proxMs : 0ull;
    if (px <= agora) return i;
    if (px < menorProx) menorProx = px;
  }
  if (proxMinOut && menorProx != ~0ull) *proxMinOut = menorProx;
  return escolhido;
}

static void *trabalharRel(void *u) {
  JfInst *I = u;
  for (;;) {
    Relato r;
    JfConta c;
    RedeJob *j = NULL;
    SrvVistoEnt ent;
    int e, perfil = -1, temVisto = 0;
    char tag[SRV_VISTO_TAG_MAX + 1] = "", serieLookup[SRVIDX_ITEM] = "";
    pthread_mutex_lock(&I->trava);
    for (;;) {
      unsigned long long agora = agoraMs(), proxMin = 0;
      if (I->parar || I->nRel > 0) break;
      int vi = vistoDevidoLocked(I, agora, &proxMin);
      if (vi >= 0) { temVisto = 1; ent = I->vistoPend[vi]; break; }
      if (proxMin > agora) {
        struct timespec ts;
        unsigned long long delta = proxMin - agora;
        if (delta > 5000ull) delta = 5000ull;
        clock_gettime(CLOCK_REALTIME, &ts);
        ts.tv_sec += (time_t)(delta / 1000ull);
        ts.tv_nsec += (long)((delta % 1000ull) * 1000000L);
        if (ts.tv_nsec >= 1000000000L) { ts.tv_sec++; ts.tv_nsec -= 1000000000L; }
        pthread_cond_timedwait(&I->sinalRel, &I->trava, &ts);
      } else {
        pthread_cond_wait(&I->sinalRel, &I->trava);
      }
    }
    if (I->parar) { pthread_mutex_unlock(&I->trava); break; }
    if (!temVisto) {
      r = I->filaRel[I->iniRel];
      apagarSegredo(&I->filaRel[I->iniRel], sizeof I->filaRel[I->iniRel]);
      I->iniRel = (I->iniRel + 1) % JF_FILA_REL;
      I->nRel--;
      if (I->grupoRel && r.conta.token[0]) {
        c = r.conta;
        j = rede_job_criar(I->grupoRel);
        I->relEmVoo = j != NULL;
      }
      pthread_mutex_unlock(&I->trava);
      if (j) {
        e = jf_reportar(&c, j, r.evento, &r.s, r.pos);
        pthread_mutex_lock(&I->trava);
        if (e == JF_ERR_AUTH && r.geracao == I->geracao && rede_job_estado(j) == REDE_OK) expirouLocked(I);
        I->relEmVoo = 0;
        pthread_mutex_unlock(&I->trava);
        rede_job_soltar(j);
        apagarSegredo(&c, sizeof c);
      }
      apagarSegredo(&r, sizeof r);
    } else {
      c = I->conta;
      perfil = I->perfilLido;
      copiar(tag, sizeof tag, I->idxTag);
      if (!ent.item[0] && ent.imdb[0]) {
        int ks = idxAcharLocked(I, ent.imdb, "series", NULL, 0, NULL, NULL);
        if (ks >= 0) copiar(serieLookup, sizeof serieLookup, I->idx.v[ks].item);
      }
      if (I->grupoRel && c.token[0]) {
        j = rede_job_criar(I->grupoRel);
        I->vistoEmVoo = j != NULL;
      }
      pthread_mutex_unlock(&I->trava);
      if (j) {
        int removidoSemItem = 0;
        e = JF_OK;
        if (!ent.item[0] && serieLookup[0] && ent.ep > 0) {
          SrvIdx eps;
          srvidx_iniciar(&eps);
          e = jf_indice_episodios(&c, j, serieLookup, &eps);
          if (e >= 0) {
            int ke = srvidx_achar_ep(&eps, serieLookup, ent.temp, ent.ep);
            if (ke >= 0) copiar(ent.item, sizeof ent.item, eps.v[ke].item);
            else removidoSemItem = 1;
            pthread_mutex_lock(&I->trava);
            if (perfil == I->perfilLido && !strcmp(tag, I->idxTag) && rede_job_estado(j) == REDE_OK) {
              srvidx_juntar(&I->idx, &eps);
              epsMarcarLocked(I, serieLookup);
            }
            pthread_mutex_unlock(&I->trava);
          }
          srvidx_limpar(&eps);
        } else if (!ent.item[0]) {
          removidoSemItem = 1;
        }
        if (e >= 0 && ent.item[0]) e = jf_marcar_visto(&c, j, ent.item, ent.visto);
        else if (removidoSemItem) e = JF_ERR_HTTP; // item ainda nao indexado: mantem na fila para a proxima indexacao
        pthread_mutex_lock(&I->trava);
        I->vistoEmVoo = 0;
        int atualizadoNaRam = 0;
        if (perfil == I->perfilLido && !strcmp(tag, I->idxTag)) {
          atualizadoNaRam = 1;
          if (e == JF_OK && ent.item[0]) {
            vistoLocalRegistrarLocked(I, ent.item, ent.visto);
            for (int k = 0; k < I->idx.n; k++) {
              if (!strcmp(I->idx.v[k].item, ent.item)) {
                I->idx.v[k].visto = ent.visto;
                if (I->idx.v[k].tipo == 'e')
                  epDesmDefinirLocked(I, I->idx.v[k].serie, I->idx.v[k].temporada, I->idx.v[k].episodio, !ent.visto);
                break;
              }
            }
          }
          for (int i = 0; i < I->nVistoPend; i++) {
            SrvVistoEnt *q = &I->vistoPend[i];
            int mesmoItem = (ent.item[0] && q->item[0] && !strcmp(q->item, ent.item)) ||
                            (ent.imdb[0] && q->imdb[0] && !strcmp(q->imdb, ent.imdb) &&
                             q->temp == ent.temp && q->ep == ent.ep);
            if (!mesmoItem) continue;
            if (q->ms == ent.ms && q->visto == ent.visto) {
              if (e == JF_OK) {
                srvvisto_remover_idx(I->vistoPend, &I->nVistoPend, i);
              } else {
                if (e == JF_ERR_AUTH && rede_job_estado(j) == REDE_OK) expirouLocked(I);
                if (q->tentativas < 250) q->tentativas++;
                unsigned shift = q->tentativas > 4 ? 4u : (unsigned)q->tentativas;
                long long backoff = 5000LL << shift;
                if (backoff > 60000LL) backoff = 60000LL;
                q->proxMs = (long long)agoraMs() + backoff;
                if (ent.item[0] && !q->item[0]) copiar(q->item, sizeof q->item, ent.item);
              }
              srvvisto_gravar(perfil, I->idxTipo, tag, I->vistoPend, I->nVistoPend);
            }
            break;
          }
        }
        pthread_mutex_unlock(&I->trava);
        if (!atualizadoNaRam && e == JF_OK && perfil >= 0 && tag[0]) {
          SrvVistoEnt disk[SRV_VISTO_MAX];
          int nd = srvvisto_carregar(perfil, I->idxTipo, tag, disk, SRV_VISTO_MAX);
          for (int i = 0; i < nd; i++) {
            int mesmoItem = (ent.item[0] && disk[i].item[0] && !strcmp(disk[i].item, ent.item)) ||
                            (ent.imdb[0] && disk[i].imdb[0] && !strcmp(disk[i].imdb, ent.imdb) &&
                             disk[i].temp == ent.temp && disk[i].ep == ent.ep);
            if (mesmoItem && disk[i].ms == ent.ms && disk[i].visto == ent.visto) {
              srvvisto_remover_idx(disk, &nd, i);
              srvvisto_gravar(perfil, I->idxTipo, tag, disk, nd);
              break;
            }
          }
        }
        rede_job_soltar(j);
        apagarSegredo(&c, sizeof c);
      }
    }
  }
  return NULL;
}

static int jfi_relatorios_pendentes(JfInst *I) {
  int n;
  pthread_mutex_lock(&I->trava);
  n = I->nRel + I->relEmVoo;
  pthread_mutex_unlock(&I->trava);
  return n;
}

static int jfi_visto_pendentes(JfInst *I) {
  int n;
  pthread_mutex_lock(&I->trava);
  n = I->nVistoPend + I->vistoEmVoo;
  pthread_mutex_unlock(&I->trava);
  return n;
}

static void jfi_sincronizar_visto(JfInst *I) {
  garantir(I);
  pthread_mutex_lock(&I->trava);
  conferirPerfilLocked(I);
  if (I->estado == JF_EST_CONECTADO && I->nVistoPend > 0) {
    for (int i = 0; i < I->nVistoPend; i++) I->vistoPend[i].proxMs = 0;
    pthread_cond_signal(&I->sinalRel);
  }
  pthread_mutex_unlock(&I->trava);
}

static int jfi_url_ativa(JfInst *I, const char *url, char *itemOut, size_t tam) {
  Sessao *s;
  int achou = 0;
  if (itemOut && tam) itemOut[0] = 0;
  if (!url || !*url) return 0;
  pthread_mutex_lock(&I->trava);
  for (int i = 0; i < JF_SESSOES; i++) {
    if (I->sessoes[i].ativo && I->sessoes[i].geracao == I->geracao && !strcmp(I->sessoes[i].s.url, url)) {
      s = &I->sessoes[i];
      if (itemOut && tam) copiar(itemOut, tam, s->s.itemId);
      achou = 1;
      break;
    }
  }
  pthread_mutex_unlock(&I->trava);
  return achou;
}

static int jfi_marcar_visto(JfInst *I, const char *id, const char *tipo,
                            const VistoPar *pares, int n, int visto) {
  char tag[JFID_TAG + 1], item[JFID_ITEM + 1], serieItem[SRVIDX_ITEM] = "";
  int k, gravar = 0, enq = 0, serie;
  unsigned long long agora;
  long long ms;
  if (!id || !id[0]) return 0;
  garantir(I);
  pthread_mutex_lock(&I->trava);
  conferirPerfilLocked(I);
  if (!I->idxTag[0] || !I->conta.servidorId[0]) { pthread_mutex_unlock(&I->trava); return 0; }
  agora = agoraMs();
  ms = (long long)time(NULL) * 1000LL;
  if (pares && n > 0) {
    // Serie so-no-servidor (fora do indice local): as marcas entram no diario
    // pelo imdb; sincronizam quando o item aparecer no indice.
    k = idxAcharLocked(I, id, "series", NULL, 0, NULL, NULL);
    if (k >= 0) copiar(serieItem, sizeof serieItem, I->idx.v[k].item);
    for (int i = 0; i < n; i++) {
      SrvVistoEnt ent = {0};
      int t = pares[i].temporada, ep = pares[i].episodio;
      if (t < 0 || ep <= 0) continue;
      int ke = srvidx_achar_ep(&I->idx, serieItem, t, ep);
      if (ke >= 0) {
        if (ultImportEcoLocked(I, I->idx.v[ke].item, visto, agora)) continue;
        copiar(ent.item, sizeof ent.item, I->idx.v[ke].item);
        I->idx.v[ke].visto = (unsigned char)(visto ? 1 : 0);
        vistoLocalRegistrarLocked(I, ent.item, visto);
        epDesmDefinirLocked(I, serieItem, t, ep, !visto);
      }
      copiar(ent.imdb, sizeof ent.imdb, id);
      ent.temp = (short)t;
      ent.ep = (short)ep;
      ent.visto = (unsigned char)(visto ? 1 : 0);
      ent.ms = ms;
      srvvisto_enfileirar(I->vistoPend, &I->nVistoPend, SRV_VISTO_MAX, &ent);
      gravar = 1;
      enq++;
    }
  } else {
    item[0] = 0;
    k = -1;
    if (jfid_partes_p(I->prefixoId, id, tag, item) && !strncasecmp(tag, I->conta.servidorId, JFID_TAG)) {
      for (int i = 0; i < I->idx.n; i++) if (!strcmp(I->idx.v[i].item, item)) { k = i; break; }
    } else if (!jfid_e(id)) {
      k = idxAcharLocked(I, id, tipo, NULL, 0, NULL, NULL);
      if (k >= 0) {
        serie = tipo && (!strcmp(tipo, "series") || !strcmp(tipo, "tv"));
        if (serie) {
          int temp = 0, ep = 0;
          srvidx_id_titulo(id, (char[16]){0}, &(long){0}, &temp, &ep);
          if (temp > 0 && ep > 0) {
            int ke = srvidx_achar_ep(&I->idx, I->idx.v[k].item, temp, ep);
            if (ke >= 0) { k = ke; }
            else {
              SrvVistoEnt ent = {0};
              copiar(ent.imdb, sizeof ent.imdb, id);
              // strip ":S:E" into imdb base for canonical storage
              char *col = strchr(ent.imdb, ':');
              if (col && strncmp(ent.imdb, "tmdb:", 5)) *col = 0;
              else if (col && !strncmp(ent.imdb, "tmdb:", 5)) {
                char *c2 = strchr(col + 1, ':');
                if (c2) *c2 = 0;
              }
              ent.temp = (short)temp;
              ent.ep = (short)ep;
              ent.visto = (unsigned char)(visto ? 1 : 0);
              ent.ms = ms;
              srvvisto_enfileirar(I->vistoPend, &I->nVistoPend, SRV_VISTO_MAX, &ent);
              gravar = 1;
              enq++;
              item[0] = 0;
              k = -1;
            }
          }
        }
        if (k >= 0) copiar(item, sizeof item, I->idx.v[k].item);
      }
    }
    if (item[0]) {
      if (!ultImportEcoLocked(I, item, visto, agora)) {
        SrvVistoEnt ent = {0};
        copiar(ent.item, sizeof ent.item, item);
        if (!jfid_e(id)) copiar(ent.imdb, sizeof ent.imdb, id);
        ent.visto = (unsigned char)(visto ? 1 : 0);
        ent.ms = ms;
        if (k >= 0) {
          I->idx.v[k].visto = (unsigned char)(visto ? 1 : 0);
          if (I->idx.v[k].tipo == 'e')
            epDesmDefinirLocked(I, I->idx.v[k].serie, I->idx.v[k].temporada, I->idx.v[k].episodio, !visto);
        }
        vistoLocalRegistrarLocked(I, ent.item, ent.visto);
        srvvisto_enfileirar(I->vistoPend, &I->nVistoPend, SRV_VISTO_MAX, &ent);
        gravar = 1;
        enq++;
      }
    }
  }
  if (gravar && I->perfilLido >= 0) {
    srvvisto_gravar(I->perfilLido, I->idxTipo, I->idxTag, I->vistoPend, I->nVistoPend);
    if (I->estado == JF_EST_CONECTADO) pthread_cond_signal(&I->sinalRel);
  }
  pthread_mutex_unlock(&I->trava);
  return enq;
}

// Under I->trava.
static void relatarLocked(JfInst *I, int evento, const Sessao *s, double pos) {
  Relato *r;
  if (!I->fiosVivos || s->geracao != I->geracao) return;
  if (I->nRel >= JF_FILA_REL) {
    // Full queue (server unreachable): drop the oldest PROGRESS, never a
    // start/stop, so the session keeps its boundaries.
    int i, alvo = -1;
    for (i = 0; i < I->nRel; i++) {
      int k = (I->iniRel + i) % JF_FILA_REL;
      if (I->filaRel[k].evento == JF_REL_PROGRESSO) { alvo = i; break; }
    }
    if (alvo < 0) return;
    for (i = alvo; i + 1 < I->nRel; i++)
      I->filaRel[(I->iniRel + i) % JF_FILA_REL] = I->filaRel[(I->iniRel + i + 1) % JF_FILA_REL];
    I->nRel--;
  }
  r = &I->filaRel[(I->iniRel + I->nRel) % JF_FILA_REL];
  memset(r, 0, sizeof *r);
  r->evento = evento;
  r->geracao = s->geracao;
  r->pos = pos;
  r->s = s->s; r->conta = I->conta;
  I->nRel++;
  pthread_cond_signal(&I->sinalRel);
}

static Sessao *sessaoDaUrlLocked(JfInst *I, const char *url) {
  int i;
  if (!url || !*url) return NULL;
  for (i = 0; i < JF_SESSOES; i++)
    if (I->sessoes[i].ativo && I->sessoes[i].geracao == I->geracao && !strcmp(I->sessoes[i].s.url, url))
      return &I->sessoes[i];
  return NULL;
}

static void jfi_reproducao_tick(JfInst *I, const char *url, double pos, double dur, int tocando) {
  Sessao *s;
  unsigned long long agora;
  (void)dur;
  if (!url || strncmp(url, "http", 4)) return;
  pthread_mutex_lock(&I->trava);
  s = sessaoDaUrlLocked(I, url);
  if (!s) { pthread_mutex_unlock(&I->trava); return; }
  agora = agoraMs();
  if (!s->iniciado) {
    // "Started" only once real playback runs, never on the probe/open.
    if (tocando) {
      int i;
      // SOURCE SWITCH inside the player: the previous session of this
      // generation is over, so it gets its stop (and transcode release)
      // before the new one starts.
      for (i = 0; i < JF_SESSOES; i++)
        if (&I->sessoes[i] != s && I->sessoes[i].ativo && I->sessoes[i].iniciado) {
          relatarLocked(I, JF_REL_FIM, &I->sessoes[i], I->sessoes[i].ultPos);
          apagarSegredo(&I->sessoes[i].s, sizeof I->sessoes[i].s);
          I->sessoes[i].ativo = 0;
        }
      s->iniciado = 1; s->pausado = 0; s->ultimoMs = agora;
      relatarLocked(I, JF_REL_INICIO, s, pos);
    }
  } else if (!tocando != !!s->pausado) {
    s->pausado = !tocando; s->ultimoMs = agora;
    relatarLocked(I, s->pausado ? JF_REL_PAUSA : JF_REL_RETOMA, s, pos);
  } else if (tocando && agora - s->ultimoMs >= JF_PROGRESSO_MS) {
    s->ultimoMs = agora;
    relatarLocked(I, JF_REL_PROGRESSO, s, pos);
  }
  if (pos > 0) s->ultPos = pos;
  pthread_mutex_unlock(&I->trava);
}

static void jfi_reproducao_fim(JfInst *I, const char *url, double pos, double dur) {
  Sessao *s;
  (void)dur;
  if (!url) return;
  pthread_mutex_lock(&I->trava);
  s = sessaoDaUrlLocked(I, url);
  if (s) {
    if (s->iniciado) relatarLocked(I, JF_REL_FIM, s, pos);
    apagarSegredo(&s->s, sizeof s->s);
    s->ativo = 0;
  }
  pthread_mutex_unlock(&I->trava);
}

// -------------------------------------------------------------- sources
static int jfi_fontes_pedir(JfInst *I, const char *alvo) {
  char tag[JFID_TAG + 1], item[JFID_ITEM + 1];
  int ok = 0;
  garantir(I);
  if (!jfid_partes_p(I->prefixoId, alvo, tag, item)) return 0;
  pthread_mutex_lock(&I->trava);
  conferirPerfilLocked(I);
  free(I->fontesLista); I->fontesLista = NULL; I->nFontes = 0;
  copiar(I->fontesAlvo, sizeof I->fontesAlvo, alvo);
  if (I->estado != JF_EST_CONECTADO || strncmp(I->conta.servidorId, tag, JFID_TAG)) {
    I->fontesEstado = JF_FONTES_FALHOU;
  } else {
    I->fontesEstado = JF_FONTES_PENDENTE;
    ok = enfileirarLocked(I, T_FONTES, alvo, "");
    if (!ok) I->fontesEstado = JF_FONTES_FALHOU;
  }
  pthread_mutex_unlock(&I->trava);
  return ok;
}

static int jfi_fontes_colher(JfInst *I, const char *alvo, Stream **lista, int *n) {
  int e;
  if (lista) *lista = NULL;
  if (n) *n = 0;
  pthread_mutex_lock(&I->trava);
  conferirPerfilLocked(I);
  if (!alvo || strcmp(alvo, I->fontesAlvo)) { pthread_mutex_unlock(&I->trava); return JF_FONTES_FALHOU; }
  e = I->fontesEstado;
  if (e == JF_FONTES_PRONTO) {
    if (lista) { *lista = I->fontesLista; I->fontesLista = NULL; }
    if (n) *n = I->nFontes;
    I->nFontes = 0;
    I->fontesEstado = JF_FONTES_NADA;
  } else if (e == JF_FONTES_FALHOU) I->fontesEstado = JF_FONTES_NADA;
  pthread_mutex_unlock(&I->trava);
  return e;
}

// ------------------------------------------------- matched catalogue titles
// Under I->trava: the index row of a catalogue title ("tt...", "tmdb:...")
// on this server, -1 none. Title + year only as the last rule (srvidx.h).
static int idxAcharLocked(JfInst *I, const char *id, const char *tipo, const char *titulo, int ano,
                          int *temp, int *ep) {
  char imdb[16];
  long tmdb;
  int k, serie;
  if (I->estado != JF_EST_CONECTADO || !I->idxTag[0] || strncmp(I->idxTag, I->conta.servidorId, JFID_TAG))
    return -1;
  if (!srvidx_id_titulo(id, imdb, &tmdb, temp, ep)) return -1;
  serie = tipo && (!strcmp(tipo, "series") || !strcmp(tipo, "tv"));
  k = srvidx_achar(&I->idx, imdb, tmdb, 0, serie ? 's' : 'm');
  if (k < 0 && titulo && *titulo) k = srvidx_achar_titulo(&I->idx, srvidx_titulo_hash(titulo), ano, serie ? 's' : 'm');
  return k >= 0 ? k : -1;
}

static int jfi_tem(JfInst *I, const char *id, const char *tipo, SrvAchado *info) {
  int k;
  garantir(I);
  pthread_mutex_lock(&I->trava);
  conferirPerfilLocked(I);
  k = idxAcharLocked(I, id, tipo, NULL, 0, NULL, NULL);
  if (k < 0) {
    char tag[JFID_TAG + 1], item[JFID_ITEM + 1];
    if (jfid_partes_p(prefixoId(&I->conta), id, tag, item) && !strncmp(tag, I->conta.servidorId, JFID_TAG))
      for (int i = 0; i < I->idx.n; i++)
        if (!strcmp(I->idx.v[i].item, item)) { k = i; break; }
  }
  if (k >= 0 && info) {
    memset(info, 0, sizeof *info);
    copiar(info->servidor, sizeof info->servidor, I->conta.servidorNome[0] ? I->conta.servidorNome : jf_tipo_nome(I->tipo));
    copiar(info->tipoSrv, sizeof info->tipoSrv, jf_tipo_nome(I->tipo));
    info->altura = I->idx.v[k].altura;
    info->hdr = I->idx.v[k].hdr;
    info->visto = I->idx.v[k].visto;
    info->local = srvidx_host_local(I->conta.base);
  }
  pthread_mutex_unlock(&I->trava);
  return k >= 0;
}

static int jfi_indice_n(JfInst *I) {
  int n;
  pthread_mutex_lock(&I->trava);
  n = I->idx.n;
  pthread_mutex_unlock(&I->trava);
  return n;
}

// Under I->trava: 1 when this series' episodes were fetched recently.
static int epsRecentesLocked(JfInst *I, const char *serie) {
  int i;
  for (i = 0; i < I->nEps; i++)
    if (!strcmp(I->eps[i].serie, serie)) return agoraMs() - I->eps[i].ms < JF_EPS_VALIDADE_MS;
  return 0;
}
static void epsMarcarLocked(JfInst *I, const char *serie) {
  int i, alvo = -1;
  for (i = 0; i < I->nEps; i++) if (!strcmp(I->eps[i].serie, serie)) alvo = i;
  if (alvo < 0) {
    if (I->nEps < JF_EPS_BUSCADOS) alvo = I->nEps++;
    else { memmove(I->eps, I->eps + 1, sizeof I->eps[0] * (JF_EPS_BUSCADOS - 1)); alvo = JF_EPS_BUSCADOS - 1; }
  }
  copiar(I->eps[alvo].serie, sizeof I->eps[alvo].serie, serie);
  I->eps[alvo].ms = agoraMs();
}

// Per-episode user data (issue #617). Offline when the index already has the
// episodes (a sources lookup fetched them); otherwise one
// /Shows/<serie>/Episodes request feeds the index and the answer, the same
// fetch-on-demand the source lookup does. Returns episodes filled, 0 none or
// not a series the server has, -1 cancelled/request failed.
static int jfi_episodios(JfInst *I, const char *id, SrvEp *out, int max) {
  char item[SRVIDX_ITEM], tag[SRV_VISTO_TAG_MAX + 1];
  JfConta c;
  RedeJob *j = NULL;
  SrvIdx eps;
  unsigned g;
  unsigned long long snapSeq = 0;
  int k, n = 0, buscar = 0, temSerie = 0;
  if (!id || !out || max <= 0) return 0;
  garantir(I);
  pthread_mutex_lock(&I->trava);
  conferirPerfilLocked(I);
  k = idxAcharLocked(I, id, "series", NULL, 0, NULL, NULL);
  if (k >= 0) {
    copiar(item, sizeof item, I->idx.v[k].item);
    temSerie = 1;
    buscar = !epsRecentesLocked(I, item);   // #617: expiry refreshes, not only an empty cache
    c = I->conta; g = I->geracao; snapSeq = I->vistoSeq;
    copiar(tag, sizeof tag, I->idxTag);
    if (buscar) j = rede_job_criar(I->grupo);
  }
  pthread_mutex_unlock(&I->trava);
  if (!temSerie) return 0;
  if (buscar) {
    char *txt = NULL;
    int perfil = -1, e;
    if (!j) { apagarSegredo(&c, sizeof c); return 0; }
    srvidx_iniciar(&eps);
    e = jf_indice_episodios(&c, j, item, &eps);
    pthread_mutex_lock(&I->trava);
    if (g == I->geracao && rede_job_estado(j) == REDE_OK && !strcmp(tag, I->idxTag)) {
      if (e >= 0) {
        unsigned long long agoraImp = agoraMs();
        for (int qi = 0; qi < eps.n; qi++) {
          SrvIdxItem *ep = &eps.v[qi];
          unsigned char pendV = 0;
          if (srvvisto_pendencia(I->vistoPend, I->nVistoPend, ep->item, id, ep->temporada, ep->episodio, &pendV) ||
              vistoLocalRecenteLocked(I, ep->item, snapSeq, &pendV)) {
            ep->visto = pendV;
            epDesmDefinirLocked(I, item, ep->temporada, ep->episodio, !pendV);
          } else {
            int ke = srvidx_achar_ep(&I->idx, item, ep->temporada, ep->episodio);
            if (ke >= 0 && I->idx.v[ke].visto && !ep->visto)
              epDesmDefinirLocked(I, item, ep->temporada, ep->episodio, 1);
            else if (ep->visto) {
              epDesmDefinirLocked(I, item, ep->temporada, ep->episodio, 0);
              ultImportRegistrarLocked(I, ep->item, 1, agoraImp);
            }
          }
        }
        srvidx_juntar(&I->idx, &eps);
        epsMarcarLocked(I, item);
        txt = srvidx_serializar(&I->idx, tag);
        perfil = I->perfilLido;
      } else if (e == JF_ERR_AUTH) expirouLocked(I);
    }
    pthread_mutex_unlock(&I->trava);
    srvidx_limpar(&eps);
    if (txt && perfil >= 0) srvidx_gravar_texto(perfil, I->idxTipo, txt);
    free(txt);
    rede_job_soltar(j);
    apagarSegredo(&c, sizeof c);
    if (e < 0) return -1;
  } else {
    apagarSegredo(&c, sizeof c);
  }
  pthread_mutex_lock(&I->trava);
  for (k = 0; k < I->idx.n && n < max; k++) {
    const SrvIdxItem *e = &I->idx.v[k];
    if (e->tipo != 'e' || strcmp(e->serie, item)) continue;
    memset(&out[n], 0, sizeof out[n]);
    out[n].temporada = e->temporada;
    out[n].episodio = e->episodio;
    out[n].visto = e->visto;
    out[n].desmarcado = (unsigned char)epDesmTemLocked(I, item, e->temporada, e->episodio);
    out[n].vistoMs = e->vistoMs;
    out[n].retomadoTicks = e->retomadoTicks;
    out[n].duracaoTicks = e->duracaoTicks;
    n++;
  }
  pthread_mutex_unlock(&I->trava);
  return n;
}

// Sources for a REGULAR catalogue title this server has. Runs on the
// extra-source thread of addons.c (it may block); every wait is a RedeJob of
// the current generation. No index hit: no request at all.
static int jfi_consultar(JfInst *I, const char *id, const char *tipo, const char *titulo, int ano,
                         int (*cancelado)(void *), void *ctx, Stream **saida) {
  char item[SRVIDX_ITEM] = "", serieItem[SRVIDX_ITEM] = "", tag[SRV_VISTO_TAG_MAX + 1];
  JfConta c;
  RedeJob *j = NULL;
  JfPlayback *pb = NULL;
  unsigned g = 0;
  int k, temp = 0, ep = 0, serie, e = JF_OK, n = 0, buscar = 0, achou = 1;
  *saida = NULL;
  garantir(I);
  serie = tipo && (!strcmp(tipo, "series") || !strcmp(tipo, "tv"));
  pthread_mutex_lock(&I->trava);
  conferirPerfilLocked(I);
  if (I->estado != JF_EST_CONECTADO) {
    pthread_mutex_unlock(&I->trava);
    return 0;
  }
  k = idxAcharLocked(I, id, tipo, titulo, ano, &temp, &ep);
  if (k >= 0 && I->grupo) {
    copiar(item, sizeof item, I->idx.v[k].item);
    if (serie) {
      int ke;
      // A series without an episode in the id means "the first one", as in addons.c.
      if (temp <= 0 || ep <= 0) { temp = temp > 0 ? temp : 1; ep = ep > 0 ? ep : 1; }
      copiar(serieItem, sizeof serieItem, item);
      ke = srvidx_achar_ep(&I->idx, serieItem, temp, ep);
      if (ke >= 0) copiar(item, sizeof item, I->idx.v[ke].item);
      else if (epsRecentesLocked(I, serieItem)) item[0] = 0;     // fetched: this episode is not there
      else buscar = 1;
    }
    if (item[0]) { c = I->conta; g = I->geracao; j = rede_job_criar(I->grupo); copiar(tag, sizeof tag, I->idxTag); }
  }
  pthread_mutex_unlock(&I->trava);
  if (!j) return 0;
  if (cancelado && cancelado(ctx)) {
    apagarSegredo(&c, sizeof c);
    rede_job_soltar(j);
    return -1;
  }
  JfPreparoParar prep = { cancelado, ctx, j };
  pthread_once(&jfPreparoOnce, jfPreparoChaveInit);
  pthread_setspecific(jfPreparoChave, &prep);
  if (buscar) {
    // Episodes come on demand, once per series per half hour, into the index.
    SrvIdx eps;
    char *txt = NULL;
    int perfil = -1;
    srvidx_iniciar(&eps);
    e = jf_indice_episodios(&c, j, serieItem, &eps);
    item[0] = 0;
    pthread_mutex_lock(&I->trava);
    if (g != I->geracao || rede_job_estado(j) != REDE_OK || strcmp(tag, I->idxTag)) {
      e = JF_ERR_CANCELADO;
    } else if (e >= 0) {
      int ke;
      srvidx_juntar(&I->idx, &eps);
      epsMarcarLocked(I, serieItem);
      ke = srvidx_achar_ep(&I->idx, serieItem, temp, ep);
      if (ke >= 0) copiar(item, sizeof item, I->idx.v[ke].item);
      else achou = 0;
      if (eps.n) { txt = srvidx_serializar(&I->idx, tag); perfil = I->perfilLido; }
      e = JF_OK;
    } else if (e == JF_ERR_AUTH) {
      expirouLocked(I);
    }
    pthread_mutex_unlock(&I->trava);
    srvidx_limpar(&eps);
    // On disk too: the next title page of this series finds it offline.
    if (txt && perfil >= 0) srvidx_gravar_texto(perfil, I->idxTipo, txt);
    free(txt);
  }
  if (e == JF_OK && achou && cancelado && cancelado(ctx)) e = JF_ERR_CANCELADO;
  if (e == JF_OK && achou) {
    pb = malloc(sizeof *pb);
    e = pb ? jf_playbackinfo(&c, j, item, jellyfin_backend(), pb) : JF_ERR_REDE;
    pthread_mutex_lock(&I->trava);
    if (g != I->geracao || rede_job_estado(j) != REDE_OK) e = JF_ERR_CANCELADO;
    else if (e == JF_ERR_AUTH) expirouLocked(I);
    else if (e == JF_OK && pb->n) registrarSessoesLocked(I, pb, pb->n);
    pthread_mutex_unlock(&I->trava);
  }
  pthread_setspecific(jfPreparoChave, NULL);
  if (e == JF_OK && achou && pb && pb->n) {
    Stream *l = malloc(sizeof(Stream) * (size_t)pb->n);
    if (l) {
      int i;
      memcpy(l, pb->fonte, sizeof(Stream) * (size_t)pb->n);
      // The server's own name: the facade turns it into "Local · <name>".
      for (i = 0; i < pb->n; i++) copiar(l[i].provedor, sizeof l[i].provedor, c.servidorNome[0] ? c.servidorNome : jf_tipo_nome(I->tipo));
      *saida = l;
      n = pb->n;
    } else n = -1;
  } else if (!achou && e == JF_OK) {
    n = 0;
  } else {
    n = e == JF_OK ? 0 : -1;
  }
  if (pb) { apagarSegredo(pb, sizeof *pb); free(pb); }
  apagarSegredo(&c, sizeof c);
  rede_job_soltar(j);
  return n;
}

struct JfPreparo {
  JfInst *inst;
  int perfil;
  unsigned geracao;
  unsigned idxVersao;
  int conectado;
};

static JfPreparo *jfi_preparo_capturar(JfInst *I) {
  JfPreparo *p = calloc(1, sizeof *p);
  if (!p) return NULL;
  garantir(I);
  pthread_mutex_lock(&I->trava);
  conferirPerfilLocked(I);
  p->inst = I;
  p->perfil = I->perfilLido;
  p->geracao = I->geracao;
  p->idxVersao = I->idxVersao;
  p->conectado = I->estado == JF_EST_CONECTADO;
  pthread_mutex_unlock(&I->trava);
  return p;
}

static int jfi_preparo_atual(const JfPreparo *p) {
  int atual;
  if (!p || !p->inst) return 0;
  pthread_mutex_lock(&p->inst->trava);
  atual = p->perfil == perfis_ativo() && p->perfil == p->inst->perfilLido &&
          p->geracao == p->inst->geracao && p->idxVersao == p->inst->idxVersao &&
          p->conectado == (p->inst->estado == JF_EST_CONECTADO);
  pthread_mutex_unlock(&p->inst->trava);
  return atual;
}

static int jfi_preparo_consultar(const JfPreparo *p, const char *id, const char *tipo,
                                 int (*cancelado)(void *), void *ctx, Stream **saida) {
  if (saida) *saida = NULL;
  if (!jfi_preparo_atual(p)) return -1;
  if (!p->conectado) return 0;
  return jfi_consultar(p->inst, id, tipo, NULL, 0, cancelado, ctx, saida);
}

static void jfi_preparo_liberar(JfPreparo *p) {
  free(p);
}

static int jfi_eh_sessao_url(JfInst *I, const char *url) {
  int achou = 0;
  if (!url || !url[0]) return 0;
  pthread_mutex_lock(&I->trava);
  if (I->estado == JF_EST_CONECTADO && I->grupo && I->perfilLido == perfis_ativo() &&
      sessaoDaUrlLocked(I, url))
    achou = 1;
  pthread_mutex_unlock(&I->trava);
  return achou;
}

static int jfi_legendas(JfInst *I, const char *url, Legenda *out, int max, char *id, size_t tam) {
  JfConta c; JfSessaoPlay sp = {0}; RedeJob *j = NULL; unsigned g;
  RedeResposta r = {0}; int n = -1;
  pthread_mutex_lock(&I->trava);
  conferirPerfilLocked(I); g = I->geracao;
  if (I->estado == JF_EST_CONECTADO && I->grupo && url && url[0]) {
    Sessao *s = sessaoDaUrlLocked(I, url);
    if (s) { sp = s->s; c = I->conta; j = rede_job_criar(I->grupo); }
  }
  pthread_mutex_unlock(&I->trava);
  if (!j) return -1;
  char rota[200]; if (id && tam) id[0] = 0;
  if (c.tipo == JF_TIPO_EMBY) snprintf(rota, sizeof rota, "/Users/%s/Items/%s?Fields=MediaSources,MediaStreams,ProviderIds", c.usuarioId, sp.itemId);
  else snprintf(rota, sizeof rota, "/Items/%s?userId=%s&Fields=MediaSources,MediaStreams,ProviderIds", sp.itemId, c.usuarioId);
  if (!pedir(&c, c.base, j, "GET", rota, NULL, "subtitle streams", JF_PRAZO_LISTA_MS, &r)) {
    n = jf_ler_legendas(&c, sp.itemId, sp.fonteId, r.corpo, r.n_corpo, out, max);
    jf_legenda_id(r.corpo, r.n_corpo, id, tam);
    // Episodes use the parent show's provider identity, with this episode's coordinates.
    char serie[40] = "";
    int t = (int)numRaiz(r.corpo, r.corpo + r.n_corpo, "ParentIndexNumber", -1);
    int e = (int)numRaiz(r.corpo, r.corpo + r.n_corpo, "IndexNumber", 0);
    txtRaiz(r.corpo, r.corpo + r.n_corpo, "SeriesId", serie, sizeof serie);
    rede_resposta_limpar(&r);
    char limpo[40];
    if (id && tam && t >= 0 && e > 0 && jfid_hex_limpo(serie, limpo, 32)) {
      if (c.tipo == JF_TIPO_EMBY) snprintf(rota, sizeof rota, "/Users/%s/Items/%s?Fields=ProviderIds", c.usuarioId, limpo);
      else snprintf(rota, sizeof rota, "/Items/%s?userId=%s&Fields=ProviderIds", limpo, c.usuarioId);
      if (!pedir(&c, c.base, j, "GET", rota, NULL, "subtitle identity", JF_PRAZO_LISTA_MS, &r)) {
        char parent[64];
        if (jf_legenda_id(r.corpo, r.n_corpo, parent, sizeof parent))
          snprintf(id, tam, "%s:%d:%d", parent, t, e);
        rede_resposta_limpar(&r);
      }
    }
  } else n = 0; // Registered source, failed request: never reuse the previous title.
  pthread_mutex_lock(&I->trava);
  conferirPerfilLocked(I);
  if (g != I->geracao || rede_job_estado(j) != REDE_OK) { n = 0; if (id && tam) id[0] = 0; }
  pthread_mutex_unlock(&I->trava);
  rede_job_soltar(j); apagarSegredo(&c, sizeof c);
  return n;
}
int jellyfin_legendas(const char *url, Legenda *out, int max, char *id, size_t tam) {
  return jfi_legendas(&instJf, url, out, max, id, tam);
}
int emby_legendas(const char *url, Legenda *out, int max, char *id, size_t tam) {
  return jfi_legendas(&instEm, url, out, max, id, tam);
}
int jellyfin_eh_sessao_url(const char *url) {
  return jfi_eh_sessao_url(&instJf, url);
}
int emby_eh_sessao_url(const char *url) {
  return jfi_eh_sessao_url(&instEm, url);
}

// The page where an already signed-in Jellyfin app approves a Quick Connect
// code: shown as a QR next to the code (display only, never logged).
int jellyfin_qc_url(char *dst, size_t tam) {
  JfInst *I = &instJf;
  int ok;
  pthread_mutex_lock(&I->trava);
  ok = I->conta.base[0] && snprintf(dst, tam, "%s/web/#/quickconnect", I->conta.base) < (int)tam;
  pthread_mutex_unlock(&I->trava);
  if (!ok && tam) dst[0] = 0;
  return ok;
}

// ---------------------------------------------------------- title page
static int jfi_ficha(JfInst *I, CatItem *item, CatEp **saida, int maxEps, CatEpPreparar preparar, void *ctx,
                     int (*cancelado)(void *), void *cancelCtx) {
  CatEp *eps = *saida;
  char tag[JFID_TAG + 1], id[JFID_ITEM + 1];
  JfConta c;
  RedeJob *j = NULL;
  unsigned g;
  CatItem novo;
  int ne = 0, e;
  garantir(I);
  if (!item || !jfid_partes_p(I->prefixoId, item->imdb, tag, id)) return -1;
  pthread_mutex_lock(&I->trava);
  conferirPerfilLocked(I);
  g = I->geracao;
  if (I->estado == JF_EST_CONECTADO && !strncmp(I->conta.servidorId, tag, JFID_TAG) && I->grupo) {
    c = I->conta;
    j = rede_job_criar(I->grupo);
  }
  pthread_mutex_unlock(&I->trava);
  if (!j) return -1;
  e = cancelado && cancelado(cancelCtx) ? JF_ERR_CANCELADO :
      jf_detalhe_cancelavel(&c, j, id, &novo, cancelado, cancelCtx);
  if (e == JF_OK && !strcmp(item->tipo, "series") && (eps || preparar) && maxEps > 0) {
    ne = jf_episodios_preparar(&c, j, id, saida, maxEps, preparar, ctx, cancelado, cancelCtx);
    eps = *saida;
    if (ne < 0) { e = ne; ne = 0; }
  }
  if (cancelado && cancelado(cancelCtx)) e = JF_ERR_CANCELADO;
  pthread_mutex_lock(&I->trava);
  if (g != I->geracao || rede_job_estado(j) != REDE_OK) e = JF_ERR_CANCELADO;
  else if (e == JF_ERR_AUTH) expirouLocked(I);
  pthread_mutex_unlock(&I->trava);
  rede_job_soltar(j);
  apagarSegredo(&c, sizeof c);
  if (e != JF_OK) return -1;
  // Keep what the row already had when the item route omits it.
  if (!novo.poster[0]) copiar(novo.poster, sizeof novo.poster, item->poster);
  if (!novo.backdrop[0]) copiar(novo.backdrop, sizeof novo.backdrop, item->backdrop);
  if (ne > 0) {
    int k, t;
    novo.nTemporadas = 0;
    for (k = 0; k < ne; k++) {
      int ja = 0;
      t = eps[k].temporada;
      for (int q = 0; q < novo.nTemporadas; q++) if (novo.temporadas[q] == t) ja = 1;
      if (!ja && novo.nTemporadas < CAT_TEMP_MAX) novo.temporadas[novo.nTemporadas++] = t;
    }
  }
  novo.temporada = item->temporada;
  novo.episodio = item->episodio;
  copiar(novo.nomeEpisodio, sizeof novo.nomeEpisodio, item->nomeEpisodio);
  novo.naLista = item->naLista;
  novo.listaFontes = item->listaFontes;
  novo.naColecao = item->naColecao;
  novo.retomadoMs = item->retomadoMs;
  *item = novo;
  return ne;
}

int jf_playback_hls(int emby) {
  JfInst *I = emby ? &instEm : &instJf;
  garantir(I); pthread_mutex_lock(&I->trava); conferirPerfilLocked(I);
  int hls = I->hlsVisto;
  pthread_mutex_unlock(&I->trava); return hls;
}
unsigned jf_setup_conta(int emby, JfConta *out, int *perfil) {
  JfInst *I = emby ? &instEm : &instJf;
  garantir(I); pthread_mutex_lock(&I->trava); conferirPerfilLocked(I);
  *out = I->conta; *perfil = I->perfilLido; unsigned g = I->geracao;
  pthread_mutex_unlock(&I->trava); return g;
}
int jf_setup_aceitar(int emby, const JfConta *c, int perfil, unsigned generation) {
  JfInst *I = emby ? &instEm : &instJf; int ok = 0;
  pthread_mutex_lock(&I->trava);
  if (perfil == perfis_ativo() && perfil == I->perfilLido && generation == I->geracao &&
      c->tipo == I->tipo && c->token[0] && c->usuarioId[0] && c->servidorId[0]) {
    int selectionChanged = strcmp(I->conta.bibliotecas, c->bibliotecas) != 0;
    int mesmoServidor = I->conta.servidorId[0] && !strcmp(I->conta.servidorId, c->servidorId);
    JfConta gravar = *c;
    gravar.hlsVisto = mesmoServidor ? (c->hlsVisto || I->hlsVisto) : 0;
    if (!gravarConta(I, &gravar, perfil)) {
      apagarSegredo(&gravar, sizeof gravar);
      pthread_mutex_unlock(&I->trava);
      return 0;
    }
    int mesmaConta = !selectionChanged && !strcmp(I->conta.servidorId, gravar.servidorId) &&
      !strcmp(I->conta.base, gravar.base) && !strcmp(I->conta.usuarioId, gravar.usuarioId) && !strcmp(I->conta.token, gravar.token);
    if (gravar.aioUsuarioLegado[0] && strcmp(I->conta.usuarioId, gravar.usuarioId)) relatoriosDescartarLocked(I);
    avancarComPlaybackLocked(I, mesmaConta); I->conta = gravar;
    I->hlsVisto = gravar.hlsVisto;
    if (selectionChanged) { srvidx_limpar(&I->idx); I->idxTag[0] = 0; srvidx_apagar(perfil, I->idxTipo); I->idxVersao++; }
    idxConferirLocked(I);
    definirEstadoLocked(I, JF_EST_CONECTADO, c->servidorNome);
    enfileirarLocked(I, T_BIBLIOTECAS, "", ""); ok = 1;
    apagarSegredo(&gravar, sizeof gravar);
  }
  pthread_mutex_unlock(&I->trava); return ok;
}

int jf_aio_trocar_usuario(int emby, const char *id, char *senha, int *retryAfter) {
  JfInst *I = emby ? &instEm : &instJf;
  JfConta c = {0}, nova;
  RedeJob *j = NULL;
  garantir(I);
  pthread_mutex_lock(&I->trava);
  conferirPerfilLocked(I);
  int perfil = I->perfilLido;
  unsigned geracao = I->geracao;
  int e = JF_ERR_ENTRADA;
  if (I->estado == JF_EST_CONECTADO) {
    e = JF_ERR_REDE;
    if (I->grupo && (j = rede_job_criar(I->grupo))) c = I->conta;
  }
  pthread_mutex_unlock(&I->trava);
  if (!j) {
    if (retryAfter) *retryAfter = 0;
    if (senha) apagarSegredo(senha, strlen(senha));
    return e;
  }
  e = jf_aio_token(&c, j, id, senha, &nova, retryAfter);
  if (e == JF_OK && !jf_setup_aceitar(emby, &nova, perfil, geracao)) {
    pthread_mutex_lock(&I->trava);
    e = geracao != I->geracao || perfil != perfis_ativo() || rede_job_estado(j) != REDE_OK
        ? JF_ERR_CANCELADO : JF_ERR_REDE;
    pthread_mutex_unlock(&I->trava);
  }
  apagarSegredo(&c, sizeof c);
  apagarSegredo(&nova, sizeof nova);
  rede_job_soltar(j);
  return e;
}

// ====================================================== public API (2 kinds)
// jellyfin_* drives instance 0, emby_* instance 1: thin forwards, no logic.
#define JF_API(P, I)                                                                         \
  void P##_carregar(void) { jfi_carregar(I); }                                                \
  void P##_perfil_trocou(void) { jfi_perfil_trocou(I); }                                      \
  void P##_suspender(void) { jfi_suspender(I); }                                              \
  void P##_esquecer(void) { jfi_esquecer(I); }                                                \
  void P##_esquecer_todos(void) { jfi_esquecer_todos(I); }                                    \
  void P##_encerrar(void) { jfi_encerrar(I); }                                                \
  JfEstado P##_estado(char *d, size_t t) { return jfi_estado(I, d, t); }                      \
  const char *P##_servidor_curto(void) { return jfi_servidor_curto(I); }                      \
  const char *P##_usuario(void) { return jfi_usuario(I); }                                    \
  int P##_conectado(void) { return jfi_conectado(I); }                                        \
  int P##_qc_permitido(void) { return jfi_qc_permitido(I); }                                  \
  int P##_ultimo_erro(void) { return jfi_ultimo_erro(I); }                                    \
  int P##_definir_servidor(const char *u) { return jfi_definir_servidor(I, u); }              \
  int P##_entrar_quick_connect(void) { return jfi_entrar_quick_connect(I); }                  \
  int P##_entrar_senha(const char *u, char *s) { return jfi_entrar_senha(I, u, s); }          \
  void P##_cancelar_entrada(void) { jfi_cancelar_entrada(I); }                                \
  void P##_recarregar_bibliotecas(void) { jfi_recarregar_bibliotecas(I); }                    \
  unsigned P##_fileiras_versao(void) { return jfi_fileiras_versao(I); }                       \
  unsigned P##_bibliotecas_probe(int *ok) { return jfi_bibliotecas_probe(I, ok); }            \
  unsigned P##_testar_bibliotecas(void) { return jfi_testar_bibliotecas(I); }                 \
  int P##_teste_bibliotecas_estado(unsigned id, int *ok) { return jfi_teste_bibliotecas_estado(I, id, ok); } \
  int P##_chave_fileira(const char *k) { return jfi_chave_fileira(I, k); }                    \
  int P##_atividade(const char *m, CatItem *out, int max) { return jfi_atividade(I, m, out, max); } \
  int P##_pagina(const char *k, int ini, int lim, CatItem *out, int max, int *total, int *raw) {        \
    return jfi_pagina(I, k, ini, lim, out, max, total, raw); }                                    \
  int P##_fileiras_copiar(CatItem *it, int mi, CatFileira *f, int mf, int *n) {               \
    return jfi_fileiras_copiar(I, it, mi, f, mf, n); }                                        \
  int P##_ficha(CatItem *it, CatEp *e, int m) { return jfi_ficha(I, it, &e, m, NULL, NULL, NULL, NULL); } \
  int P##_ficha_preparar(CatItem *it, CatEp **e, int m, CatEpPreparar f, void *c, int (*stop)(void *), void *sc) { return jfi_ficha(I, it, e, m, f, c, stop, sc); } \
  int P##_fontes_pedir(const char *a) { return jfi_fontes_pedir(I, a); }                      \
  int P##_fontes_colher(const char *a, Stream **l, int *n) { return jfi_fontes_colher(I, a, l, n); } \
  void P##_reproducao_tick(const char *u, double p, double d, int t) { jfi_reproducao_tick(I, u, p, d, t); } \
  void P##_reproducao_fim(const char *u, double p, double d) { jfi_reproducao_fim(I, u, p, d); } \
  int P##_url_ativa(const char *u, char *o, size_t tam) { return jfi_url_ativa(I, u, o, tam); } \
  int P##_relatorios_pendentes(void) { return jfi_relatorios_pendentes(I); }                  \
  int P##_marcar_visto(const char *id, const char *t, const VistoPar *p, int n, int v) { return jfi_marcar_visto(I, id, t, p, n, v); } \
  int P##_visto_pendentes(void) { return jfi_visto_pendentes(I); }                            \
  void P##_sincronizar_visto(void) { jfi_sincronizar_visto(I); }                              \
  int P##_tem(const char *id, const char *t, SrvAchado *a) { return jfi_tem(I, id, t, a); }   \
  int P##_episodios(const char *id, SrvEp *o, int m) { return jfi_episodios(I, id, o, m); }      \
  int P##_indice_n(void) { return jfi_indice_n(I); }                                          \
  int P##_consultar(const char *id, const char *t, const char *ti, int ano, int (*cc)(void *), \
                    void *ctx, Stream **s) { return jfi_consultar(I, id, t, ti, ano, cc, ctx, s); } \
  JfPreparo *P##_preparo_capturar(void) { return jfi_preparo_capturar(I); }                    \
  int P##_preparo_atual(const JfPreparo *p) { return jfi_preparo_atual(p); }                   \
  int P##_preparo_consultar(const JfPreparo *p, const char *id, const char *t, int (*cc)(void *), \
                            void *ctx, Stream **s) { return jfi_preparo_consultar(p, id, t, cc, ctx, s); } \
  void P##_preparo_liberar(JfPreparo *p) { jfi_preparo_liberar(p); }

JF_API(jellyfin, &instJf)
JF_API(emby, &instEm)
