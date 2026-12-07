#include "debrid_auth.h"
#include "js.h"
#include "jsw.h"
#include "rede.h"

#include <limits.h>
#include <pthread.h>
#include <stdatomic.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <time.h>

#define INTERVALO_MS 5000u
#define PRAZO_INICIAL_MS 600000u
#define OAUTH_RD "/oauth/v2"
#define DEVICE_TB "/v1/api/user/auth/device"
#define GRANT_RD "http%3A%2F%2Foauth.net%2Fgrant_type%2Fdevice%2F1.0"

typedef enum { INICIAR, CONSULTAR, TROCAR, RENOVAR, CONCLUIDO } Fase;

struct DebridAuth {
  pthread_mutex_t trava;
  atomic_int cancelado;
  int emRede, servico;
  unsigned geracao;
  Fase fase;
  uint64_t prazo, intervalo, espera;
  DebridAuthEstado estado;
  DebridAuthStatus publico;
  DebridAuthCredencial credencial;
  char base[64], idPublico[200], app[80];
  char codigoPrivado[200], idRD[200], segredoRD[200];
};

typedef struct {
  char url[1536], corpo[2304];
  const char *const *cab;
  DebridAuth *auth;
  unsigned geracao;
} Consulta;

static uint64_t somar(uint64_t t, uint64_t ms) {
  return ms > UINT64_MAX - t ? UINT64_MAX : t + ms;
}

static uint64_t duracao(const char *json, const char *campo) {
  double s = js_num(json, js_fim(json), campo, 0);
  return s >= 1 && s <= UINT32_MAX ? (uint64_t)(s * 1000) : 0;
}

static int alfanumerico(unsigned char c) {
  return (c >= '0' && c <= '9') || (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z');
}

static void form(char *dest, const char *src) {
  static const char hex[] = "0123456789ABCDEF";
  while (*src) {
    unsigned char c = *src++;
    if (alfanumerico(c) || c == '-' || c == '_' || c == '.' || c == '~') *dest++ = (char)c;
    else { *dest++ = '%'; *dest++ = hex[c >> 4]; *dest++ = hex[c & 15]; }
  }
  *dest = 0;
}

static int lerTexto(const char *json, const char *campo, char *out, size_t n) {
  if (!json || !js_texto_raiz_em(json, js_fim(json), campo, out, n) || !out[0]) return 0;
  // These values go into request fields or into Authorization later.
  for (const unsigned char *p = (const unsigned char *)out; *p; p++)
    if (*p <= 32 || *p >= 127) { out[0] = 0; return 0; }
  return 1;
}

static int baseValida(const char *base, const char *oficial) {
  if (!strcmp(base, oficial)) return 1;
  const char *p = !strncmp(base, "https://", 8) ? base + 8 :
                  !strncmp(base, "http://", 7) ? base + 7 : "";
  if (strncmp(p, "127.0.0.1", 9)) return 0;
  p += 9;
  if (!*p) return 1;
  if (*p++ != ':' || !*p || strlen(p) > 5 || strspn(p, "0123456789") != strlen(p)) return 0;
  unsigned long porta = strtoul(p, NULL, 10);
  return porta > 0 && porta <= 65535;
}

static int hostIgual(const char *host, size_t n, const char *esperado) {
  return n == strlen(esperado) && !strncasecmp(host, esperado, n);
}

static int urlVerificacao(int q, const char *url) {
  if (strncmp(url, "https://", 8)) return 0;
  const char *host = url + 8;
  size_t n = strcspn(host, "/?");
  for (const unsigned char *p = (const unsigned char *)host; *p; p++)
    if (*p <= 32 || *p >= 127 || strchr("\\\"'<>#", *p)) return 0;
  if (n > 4 && !strncasecmp(host, "www.", 4)) { host += 4; n -= 4; }
  if (q == DEBRID_RD) return hostIgual(host, n, "real-debrid.com");
  if (q == DEBRID_AD) return hostIgual(host, n, "alldebrid.com");
  return hostIgual(host, n, "torbox.app") || hostIgual(host, n, "tor.box");
}

DebridAuth *debrid_auth_criar(const DebridAuthConfig *config) {
  if (!config) return NULL;
  const char *oficial;
  switch (config->servico) {
    case DEBRID_RD: oficial = "https://api.real-debrid.com"; break;
    case DEBRID_AD: oficial = "https://api.alldebrid.com"; break;
    case DEBRID_TB: oficial = "https://api.torbox.app"; break;
    default: return NULL;
  }
  const char *base = config->baseUrl ? config->baseUrl : oficial;
  const char *app = config->app && *config->app ? config->app : "Nuvio";
  const char *id = config->clientId ? config->clientId : "";
  DebridAuth *a;
  if (!baseValida(base, oficial) || strlen(id) >= sizeof a->idPublico || strlen(app) >= sizeof a->app ||
      (config->servico == DEBRID_RD && !*id)) return NULL;
  a = calloc(1, sizeof *a);
  if (!a) return NULL;
  if (pthread_mutex_init(&a->trava, NULL)) { free(a); return NULL; }
  atomic_init(&a->cancelado, 0);
  a->servico = config->servico;
  a->geracao = debrid_conta_geracao(a->servico);
  a->estado = DEBRID_AUTH_PEDINDO;
  a->intervalo = INTERVALO_MS;
  snprintf(a->base, sizeof a->base, "%s", base);
  snprintf(a->app, sizeof a->app, "%s", app);
  snprintf(a->idPublico, sizeof a->idPublico, "%s", id);
  return a;
}

static void concluir(DebridAuth *a, DebridAuthEstado estado) {
  a->estado = estado;
  a->fase = CONCLUIDO;
  memset(&a->publico, 0, sizeof a->publico);
  memset(a->codigoPrivado, 0, sizeof a->codigoPrivado);
  if (estado == DEBRID_AUTH_VINCULADO) return;
  memset(&a->credencial, 0, sizeof a->credencial);
  memset(a->idRD, 0, sizeof a->idRD);
  memset(a->segredoRD, 0, sizeof a->segredoRD);
}

static void conferirGeracao(DebridAuth *a) {
  if ((a->fase != CONCLUIDO || a->estado == DEBRID_AUTH_VINCULADO) &&
      a->geracao != debrid_conta_geracao(a->servico)) concluir(a, DEBRID_AUTH_DESCARTADO);
}

static int parar(void *u) {
  Consulta *c = u;
  return atomic_load(&c->auth->cancelado) || c->geracao != debrid_conta_geracao(c->auth->servico);
}

static int prepararConsulta(DebridAuth *a, Consulta *c) {
  static const char *const formCab[] = { "Content-Type: application/x-www-form-urlencoded", NULL };
  static const char *const jsonCab[] = { "Content-Type: application/json", NULL };
  char x[600], y[600], z[600];
  int q = a->servico;
  c->auth = a;
  c->geracao = a->geracao;
  if (a->fase == INICIAR) {
    form(x, q == DEBRID_RD ? a->idPublico : a->app);
    const char *rota = q == DEBRID_RD ? OAUTH_RD "/device/code?new_credentials=yes&client_id=" :
                       q == DEBRID_AD ? "/v4.1/pin/get?agent=" : DEVICE_TB "/start?app=";
    snprintf(c->url, sizeof c->url, "%s%s%s", a->base, rota, x);
  } else if (a->fase == TROCAR || a->fase == RENOVAR) {
    form(x, a->idRD);
    form(y, a->segredoRD);
    form(z, a->fase == TROCAR ? a->codigoPrivado : a->credencial.refreshToken);
    snprintf(c->url, sizeof c->url, "%s" OAUTH_RD "/token", a->base);
    snprintf(c->corpo, sizeof c->corpo, "client_id=%s&client_secret=%s&code=%s&grant_type=%s", x, y, z, GRANT_RD);
    c->cab = formCab;
  } else if (q == DEBRID_RD) {
    form(x, a->idPublico);
    form(y, a->codigoPrivado);
    snprintf(c->url, sizeof c->url, "%s" OAUTH_RD "/device/credentials?client_id=%s&code=%s", a->base, x, y);
  } else if (q == DEBRID_AD) {
    form(x, a->publico.codigo);
    form(y, a->codigoPrivado);
    snprintf(c->url, sizeof c->url, "%s/v4/pin/check", a->base);
    snprintf(c->corpo, sizeof c->corpo, "pin=%s&check=%s", x, y);
    c->cab = formCab;
  } else {
    Jsw w;
    jsw_iniciar(&w);
    jsw_obj_ini(&w);
    jsw_cs(&w, "device_code", a->codigoPrivado);
    jsw_obj_fim(&w);
    const char *corpo = jsw_texto_final(&w);
    int pronto = corpo != NULL;
    if (pronto) snprintf(c->corpo, sizeof c->corpo, "%s", corpo);
    jsw_livre(&w);
    if (!pronto) return 0;
    snprintf(c->url, sizeof c->url, "%s" DEVICE_TB "/token", a->base);
    c->cab = jsonCab;
  }
  return 1;
}

static const char *objeto(const char *json, const char *campo) {
  const char *v = json ? js_valor_raiz_em(json, js_fim(json), campo) : NULL;
  return v && *v == '{' && js_fim(v) ? v : NULL;
}

static int literal(const char *json, const char *campo, const char *valor) {
  const char *v = json ? js_valor_raiz_em(json, js_fim(json), campo) : NULL;
  size_t n = strlen(valor);
  return v && !strncmp(v, valor, n) && v[n] && strchr(" \t\n\r,}", v[n]);
}

static const char *dados(int q, const char *json) {
  if (q == DEBRID_RD) return json;
  char status[16];
  if (q == DEBRID_AD && (!lerTexto(json, "status", status, sizeof status) || strcmp(status, "success"))) return NULL;
  if (q == DEBRID_TB && !literal(json, "success", "true")) return NULL;
  return objeto(json, "data");
}

static int lerUrl(int q, const char *data, const char *campo, char *out, size_t n) {
  return lerTexto(data, campo, out, n) && urlVerificacao(q, out);
}

static int isoUtc(const char *iso, long long *msOut) {
  size_t n = strlen(iso);
  if (n < 19 || n > 63) return 0;
  for (int i = 0; i < 19; i++) {
    char c = iso[i];
    if (i == 4 || i == 7) { if (c != '-') return 0; }
    else if (i == 10) { if (c != 'T' && c != ' ') return 0; }
    else if (i == 13 || i == 16) { if (c != ':') return 0; }
    else if (c < '0' || c > '9') return 0;
  }
  int mes = (iso[5] - '0') * 10 + (iso[6] - '0');
  int dia = (iso[8] - '0') * 10 + (iso[9] - '0');
  int h = (iso[11] - '0') * 10 + (iso[12] - '0');
  int m = (iso[14] - '0') * 10 + (iso[15] - '0');
  int s = (iso[17] - '0') * 10 + (iso[18] - '0');
  if (mes < 1 || mes > 12 || dia < 1 || dia > 31 || h > 23 || m > 59 || s > 60) return 0;
  const char *p = iso + 19;
  if (*p == '.') {
    p++;
    if (*p < '0' || *p > '9') return 0;
    while (*p >= '0' && *p <= '9') p++;
  }
  if (strcmp(p, "Z") && strcmp(p, "z") && strcmp(p, "+00:00") &&
      strcmp(p, "+0000") && strcmp(p, "-00:00"))
    return 0;
  long long ms = js_ms_iso(iso);
  if (ms <= 0) return 0;
  *msOut = ms;
  return 1;
}

static int inicio(DebridAuth *a, const char *json, uint64_t agora) {
  int q = a->servico;
  DebridAuthStatus *s = &a->publico;
  const char *data = dados(q, json);
  char url[sizeof s->urlVerificacao], opcional[sizeof s->urlVerificacao];
  if (!data || !lerTexto(data, q == DEBRID_AD ? "check" : "device_code", a->codigoPrivado, sizeof a->codigoPrivado) ||
      !lerTexto(data, q == DEBRID_AD ? "pin" : q == DEBRID_TB ? "code" : "user_code", s->codigo, sizeof s->codigo) ||
      strspn(s->codigo, "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz-") != strlen(s->codigo) ||
      !lerUrl(q, data, q == DEBRID_AD ? "user_url" : "verification_url", url, sizeof url)) return 0;
  const char *qr = url;
  if (lerUrl(q, data, "verification_url_complete", opcional, sizeof opcional) && strlen(opcional) <= QR_MAX_BYTES)
    qr = opcional;
  if (strlen(qr) <= QR_MAX_BYTES) memcpy(s->urlQr, qr, strlen(qr) + 1);
  if (lerUrl(q, data, q == DEBRID_AD ? "base_url" : "friendly_verification_url", opcional, sizeof opcional))
    snprintf(s->urlVerificacao, sizeof s->urlVerificacao, "%s", opcional);
  else snprintf(s->urlVerificacao, sizeof s->urlVerificacao, "%s", url);
  uint64_t validade = duracao(data, "expires_in");
  if (!validade && q == DEBRID_TB) {
    const char *fim = js_fim(data);
    if (fim && js_tem(data, fim, "expires_at") && !literal(data, "expires_at", "null")) {
      char iso[64];
      long long expMs = 0;
      if (!js_texto_raiz_em(data, fim, "expires_at", iso, sizeof iso) || !isoUtc(iso, &expMs))
        return 0;
      time_t wall = time(NULL);
      if (wall > 0 && (long long)wall <= LLONG_MAX / 1000LL) {
        long long wallMs = (long long)wall * 1000LL;
        if (expMs <= wallMs) {
          concluir(a, DEBRID_AUTH_EXPIRADO);
          return 1;
        }
        uint64_t diff = (uint64_t)(expMs - wallMs);
        uint64_t teto = (uint64_t)UINT32_MAX * 1000ULL;
        validade = diff > teto ? teto : diff;
      } else {
        validade = PRAZO_INICIAL_MS;
      }
    } else {
      validade = PRAZO_INICIAL_MS;
    }
  }
  if (!validade) return 0;
  a->intervalo = duracao(data, "interval");
  if (!a->intervalo) a->intervalo = INTERVALO_MS;
  a->prazo = s->expiraEmMs = somar(agora, validade);
  s->proximaConsultaEmMs = somar(agora, a->intervalo);
  a->espera = 0;
  a->fase = CONSULTAR;
  a->estado = DEBRID_AUTH_AGUARDANDO;
  return 1;
}

static int instalar(DebridAuth *a, const char *data, uint64_t agora) {
  DebridAuthCredencial cred = { .servico = a->servico };
  if (!lerTexto(data, a->servico == DEBRID_AD ? "apikey" : "access_token", cred.apiKey, sizeof cred.apiKey)) return 0;
  if (a->servico == DEBRID_RD) {
    uint64_t validade = duracao(data, "expires_in");
    if (!validade || !lerTexto(data, "refresh_token", cred.refreshToken, sizeof cred.refreshToken)) return 0;
    cred.expiraEmMs = somar(agora, validade);
  }
  if (debrid_definir_chave_local_se_atual(a->servico, cred.apiKey, &a->geracao)) {
    cred.geracao = a->geracao;
    a->credencial = cred;
    concluir(a, DEBRID_AUTH_VINCULADO);
  } else concluir(a, DEBRID_AUTH_DESCARTADO);
  return 1;
}

static void responder(DebridAuth *a, const RedeResposta *r, uint64_t agora) {
  const char *json = r->corpo;
  int q = a->servico, st = r->status;
  char erro[64] = "";
  if (json) json += strspn(json, " \t\r\n");
  if (!json || *json != '{' || !js_fim(json)) json = NULL;
  const char *objErro = objeto(json, "error");
  lerTexto(objErro ? objErro : json, objErro ? "code" : "error", erro, sizeof erro);
  if (st == 429 || !strcasecmp(erro, "slow_down")) {
    uint64_t retry = r->retry_after_s > 0 ? (uint64_t)r->retry_after_s * 1000 : 0;
    uint64_t anterior = a->espera ? a->espera : a->intervalo;
    a->espera = anterior < 30000 ? anterior * 2 : (anterior < 60000 ? 60000 : anterior);
    if (retry > a->espera) a->espera = retry;
    a->publico.proximaConsultaEmMs = somar(agora, a->espera);
    return;
  }
  if (!strcasecmp(erro, "expired_token") || !strcmp(erro, "PIN_EXPIRED") ||
      (q == DEBRID_TB && a->fase == CONSULTAR && !strcmp(erro, "ITEM_NOT_FOUND")) || st == 410) {
    concluir(a, DEBRID_AUTH_EXPIRADO);
    return;
  }
  if (!strcasecmp(erro, "access_denied") || !strcmp(erro, "PIN_INVALID") || !strcmp(erro, "DEVICE_CODE_USED")) {
    concluir(a, DEBRID_AUTH_NEGADO);
    return;
  }
  const char *data = dados(q, json);
  if (a->fase == CONSULTAR && (st == 0 || !strcasecmp(erro, "authorization_pending") ||
      (q == DEBRID_RD && st == 403 && !strcmp(erro, "permission_denied")) ||
      (q == DEBRID_TB && !strcmp(erro, "DEVICE_CODE_NOT_USED")) ||
      (q == DEBRID_AD && st == 200 && literal(data, "activated", "false")))) {
    if (st == 0 && r->erro != REDE_TRANSPORTE && r->erro != REDE_PRAZO) {
      concluir(a, DEBRID_AUTH_ERRO);
      return;
    }
    uint64_t intervalo = a->espera ? a->espera : a->intervalo;
    a->publico.proximaConsultaEmMs = somar(agora, intervalo);
    return;
  }
  if (st >= 200 && st < 300 && data) {
    if (a->fase == INICIAR) {
      if (inicio(a, json, agora)) return;
    } else if (q == DEBRID_RD && a->fase == CONSULTAR) {
      if (lerTexto(data, "client_id", a->idRD, sizeof a->idRD) &&
          lerTexto(data, "client_secret", a->segredoRD, sizeof a->segredoRD)) {
        a->fase = TROCAR;
        a->publico.proximaConsultaEmMs = agora;
        return;
      }
    } else if ((q != DEBRID_AD || literal(data, "activated", "true")) && instalar(a, data, agora)) return;
  }
  concluir(a, DEBRID_AUTH_ERRO);
}

DebridAuthEstado debrid_auth_passo(DebridAuth *a, uint64_t agora) {
  if (!a) return DEBRID_AUTH_ERRO;
  Consulta c = {0};
  pthread_mutex_lock(&a->trava);
  conferirGeracao(a);
  if (a->fase == CONCLUIDO || a->emRede) goto fim;
  if (!a->prazo) a->prazo = somar(agora, PRAZO_INICIAL_MS);
  if (agora >= a->prazo) { concluir(a, DEBRID_AUTH_EXPIRADO); goto fim; }
  if (agora < a->publico.proximaConsultaEmMs) goto fim;
  if (!prepararConsulta(a, &c)) { concluir(a, DEBRID_AUTH_ERRO); goto fim; }
  unsigned prazo = a->prazo - agora < 15000 ? (unsigned)(a->prazo - agora) : 15000;
  a->emRede = 1;
  pthread_mutex_unlock(&a->trava);
  const RedePedido pedido = { .url = c.url, .metodo = c.cab ? "POST" : "GET", .cabecalhos = c.cab,
    .corpo = c.cab ? c.corpo : NULL, .n_corpo = strlen(c.corpo), .prazo_ms = prazo,
    .max_bytes = 16384, .parar = parar, .parar_usuario = &c };
  RedeResposta r;
  rede_pedir(&pedido, &r);
  agora = somar(agora, r.ms);
  pthread_mutex_lock(&a->trava);
  a->emRede = 0;
  conferirGeracao(a);
  if (a->fase != CONCLUIDO) {
    if (agora >= a->prazo) concluir(a, DEBRID_AUTH_EXPIRADO);
    else responder(a, &r, agora);
  }
  rede_resposta_limpar(&r);
fim:;
  DebridAuthEstado estado = a->estado;
  pthread_mutex_unlock(&a->trava);
  return estado;
}

DebridAuthEstado debrid_auth_status(DebridAuth *a, DebridAuthStatus *out) {
  if (out) *out = (DebridAuthStatus){0};
  if (!a) return DEBRID_AUTH_ERRO;
  pthread_mutex_lock(&a->trava);
  conferirGeracao(a);
  if (out) *out = a->publico;
  DebridAuthEstado estado = a->estado;
  pthread_mutex_unlock(&a->trava);
  return estado;
}

int debrid_auth_renovar(DebridAuth *a) {
  if (!a) return 0;
  pthread_mutex_lock(&a->trava);
  conferirGeracao(a);
  int renovar = a->fase == CONCLUIDO && a->estado == DEBRID_AUTH_VINCULADO && a->credencial.refreshToken[0];
  if (renovar) {
    a->fase = RENOVAR;
    a->prazo = a->espera = 0;
  }
  pthread_mutex_unlock(&a->trava);
  return renovar;
}

void debrid_auth_cancelar(DebridAuth *a) {
  if (!a) return;
  pthread_mutex_lock(&a->trava);
  if (a->fase != CONCLUIDO) {
    atomic_store(&a->cancelado, 1);
    concluir(a, DEBRID_AUTH_CANCELADO);
  }
  pthread_mutex_unlock(&a->trava);
}

int debrid_auth_credencial_copiar(DebridAuth *a, DebridAuthCredencial *out) {
  if (!out) return 0;
  *out = (DebridAuthCredencial){0};
  if (!a) return 0;
  pthread_mutex_lock(&a->trava);
  conferirGeracao(a);
  int tem = a->estado == DEBRID_AUTH_VINCULADO;
  if (tem) *out = a->credencial;
  pthread_mutex_unlock(&a->trava);
  return tem;
}

void debrid_auth_liberar(DebridAuth *a) {
  if (!a) return;
  concluir(a, DEBRID_AUTH_CANCELADO);
  pthread_mutex_destroy(&a->trava);
  free(a);
}
