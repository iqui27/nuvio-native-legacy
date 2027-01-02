#include "introcontrib.h"
#include "intro.h"
#include "dados.h"
#include "rede.h"
#include "sha256.h"
#include <pthread.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <ctype.h>

static pthread_mutex_t trava = PTHREAD_MUTEX_INITIALIZER;
static char chaveLocal[128], chaveConta[128];
static char submitter[40];
static int verEstado = ICV_NAO_TESTADA, verFio;
static unsigned verGer;

static int charChave(int c) {
  // API keys costumam ser base64/urlsafe (+, /, =) ou UUID; so ficam fora
  // controles/espaco e os dois caracteres que quebrariam o JSON da conta.
  return c >= 33 && c <= 126 && c != '"' && c != '\\';
}
static void chaveLimpar(char *dst, size_t n, const char *txt) {
  size_t i, k = 0;
  for (i = 0; txt && txt[i] && k + 1 < n; i++)
    if (charChave((unsigned char)txt[i])) dst[k++] = txt[i];
  dst[k] = 0;
}
static int chaveValida(const char *s) {
  size_t n;
  if (!s) return 0;
  n = strlen(s);
  return n >= 8 && n < 128;
}
static const char *chaveEfetiva(void) {
  return chaveLocal[0] ? chaveLocal : chaveConta;
}

void introcontrib_definir_introdb_local(const char *txt) {
  char nova[128];
  chaveLimpar(nova, sizeof nova, txt);
  pthread_mutex_lock(&trava);
  snprintf(chaveLocal, sizeof chaveLocal, "%s", nova);
  verEstado = ICV_NAO_TESTADA;
  verGer++;
  verFio = 0;
  pthread_mutex_unlock(&trava);
  if (nova[0]) dados_gravar("introdb.txt", nova);
  else dados_apagar("introdb.txt");
  memset(nova, 0, sizeof nova);
}
void introcontrib_definir_introdb_conta(const char *txt) {
  char nova[128];
  chaveLimpar(nova, sizeof nova, txt);
  pthread_mutex_lock(&trava);
  snprintf(chaveConta, sizeof chaveConta, "%s", nova);
  if (!chaveLocal[0]) { verEstado = ICV_NAO_TESTADA; verGer++; verFio = 0; }
  pthread_mutex_unlock(&trava);
  memset(nova, 0, sizeof nova);
}
int introcontrib_introdb_chave(char *dst, size_t n) {
  int ok = 0;
  if (!dst || !n) return 0;
  pthread_mutex_lock(&trava);
  ok = chaveValida(chaveEfetiva());
  if (ok) snprintf(dst, n, "%s", chaveEfetiva());
  pthread_mutex_unlock(&trava);
  return ok;
}
int introcontrib_introdb_configurada(void) {
  char k[128];
  int ok = introcontrib_introdb_chave(k, sizeof k);
  memset(k, 0, sizeof k);
  return ok;
}
static void impressaoDe(const char *chave, char *dst) {
  unsigned char d[32];
  Sha s;
  sha_ini(&s);
  sha_add(&s, (const unsigned char *)chave, strlen(chave));
  sha_fim(&s, d);
  hex(d, 32, dst);
  memset(d, 0, sizeof d);
}
int introcontrib_introdb_chave_impressao(char *chave, size_t nChave, char *fp, size_t nFp) {
  int ok = 0;
  if (!chave || !nChave || !fp || nFp < 65) return 0;
  pthread_mutex_lock(&trava);
  ok = chaveValida(chaveEfetiva());
  if (ok) snprintf(chave, nChave, "%s", chaveEfetiva());
  pthread_mutex_unlock(&trava);
  if (ok) impressaoDe(chave, fp);
  return ok;
}
int introcontrib_introdb_impressao(char *dst, size_t n) {
  char chave[128];
  int ok = introcontrib_introdb_chave_impressao(chave, sizeof chave, dst, n);
  memset(chave, 0, sizeof chave);
  return ok;
}
const char *introcontrib_introdb_mascarada(void) {
  static char m[32];
  size_t n;
  pthread_mutex_lock(&trava);
  n = strlen(chaveEfetiva());
  if (!n) m[0] = 0;
  else snprintf(m, sizeof m, "····%s", n > 4 ? chaveEfetiva() + n - 4 : "");
  pthread_mutex_unlock(&trava);
  return m[0] ? m : NULL;
}

// Transporte unico dos POSTs. A funcao injetada recebe a mesma assinatura e
// nunca precisa conhecer RedePedido.
static int postReal(const char *url, const char *auth, const char *corpo,
                    int *status, int *retryAfter) {
  const char *cabs[4];
  char bearer[180];
  RedePedido q;
  RedeResposta r;
  int n = 0, ok;
  memset(&q, 0, sizeof q);
  memset(&r, 0, sizeof r);
  cabs[n++] = "Content-Type: application/json";
  if (auth && auth[0]) {
    snprintf(bearer, sizeof bearer, "Authorization: Bearer %s", auth);
    cabs[n++] = bearer;
  }
  cabs[n] = NULL;
  q.metodo = "POST";
  q.url = url;
  q.cabecalhos = cabs;
  q.corpo = corpo;
  q.n_corpo = strlen(corpo);
  q.prazo_ms = 12000;
  q.max_bytes = 65536;
  q.max_cabecalhos = 8192;
  q.seguir = 0;
  ok = rede_pedir(&q, &r);
  if (ok) {
    if (status) *status = r.status;
    if (retryAfter) *retryAfter = r.retry_after_s;
  } else {
    if (status) *status = 0;
    if (retryAfter) *retryAfter = 0;
  }
  rede_resposta_limpar(&r);
  memset(bearer, 0, sizeof bearer);
  return ok;
}
static IntroContribPostFn postador = postReal;
void introcontrib_definir_postador(IntroContribPostFn fn) {
  postador = fn ? fn : postReal;
}

typedef struct { char *chave; unsigned geracao; } Verificacao;
static void *verificarFio(void *u) {
  Verificacao *v = u;
  int st = 0, ra = 0, ok;
  ok = postador("https://api.theintrodb.org/v4/map", v->chave, "{}", &st, &ra);
  int estado = !ok ? ICV_SEM_RESPOSTA
             : st == 401 || st == 403 ? ICV_INVALIDA
             : st == 400 ? ICV_VALIDA
             : ICV_SEM_RESPOSTA;
  pthread_mutex_lock(&trava);
  if (verFio && v->geracao == verGer) { verEstado = estado; verFio = 0; }
  pthread_mutex_unlock(&trava);
  memset(v->chave, 0, strlen(v->chave));
  free(v->chave);
  memset(v, 0, sizeof *v);
  free(v);
  return NULL;
}
void introcontrib_introdb_testar(void) {
  Verificacao *v;
  pthread_t fio;
  pthread_mutex_lock(&trava);
  if (verFio || !chaveValida(chaveEfetiva())) { pthread_mutex_unlock(&trava); return; }
  v = calloc(1, sizeof *v);
  if (!v) { pthread_mutex_unlock(&trava); return; }
  v->chave = strdup(chaveEfetiva());
  if (!v->chave) { free(v); pthread_mutex_unlock(&trava); return; }
  verGer++;
  v->geracao = verGer;
  verFio = 1;
  verEstado = ICV_TESTANDO;
  pthread_mutex_unlock(&trava);
  if (pthread_create(&fio, NULL, verificarFio, v) == 0) pthread_detach(fio);
  else {
    memset(v->chave, 0, strlen(v->chave));
    free(v->chave);
    free(v);
    pthread_mutex_lock(&trava);
    verFio = 0;
    verEstado = ICV_SEM_RESPOSTA;
    pthread_mutex_unlock(&trava);
  }
}
int introcontrib_introdb_verificacao(void) {
  int v;
  pthread_mutex_lock(&trava);
  v = verEstado;
  pthread_mutex_unlock(&trava);
  return v;
}

static int uuidValido(const char *s) {
  int grupos[5] = { 8, 4, 4, 4, 12 }, g = 0, n = 0;
  if (!s) return 0;
  for (const char *p = s; *p; p++) {
    if (*p == '-') {
      if (g > 3 || n != grupos[g]) return 0;
      g++; n = 0;
    } else {
      if (!isxdigit((unsigned char)*p)) return 0;
      n++;
    }
  }
  return g == 4 && n == grupos[4];
}
const char *introcontrib_aniskip_uuid(char *dst, size_t n) {
  char novo[40] = "";
  pthread_mutex_lock(&trava);
  if (!uuidValido(submitter)) {
    dados_uuid(novo, sizeof novo);
    if (uuidValido(novo)) {
      snprintf(submitter, sizeof submitter, "%s", novo);
      dados_gravar("aniskip-contrib.txt", submitter);
    }
  }
  if (dst && n) snprintf(dst, n, "%s", submitter);
  pthread_mutex_unlock(&trava);
  return submitter;
}
const char *introcontrib_aniskip_mascarado(void) {
  static char m[48];
  char id[40];
  size_t n;
  introcontrib_aniskip_uuid(id, sizeof id);
  n = strlen(id);
  if (!n) return NULL;
  snprintf(m, sizeof m, "····%s", n > 4 ? id + n - 4 : "");
  return m;
}
void introcontrib_aniskip_regenerar(void) {
  char novo[40] = "";
  dados_uuid(novo, sizeof novo);
  if (!uuidValido(novo)) return;
  pthread_mutex_lock(&trava);
  snprintf(submitter, sizeof submitter, "%s", novo);
  pthread_mutex_unlock(&trava);
  dados_gravar("aniskip-contrib.txt", novo);
}

void introcontrib_carregar(void) {
  char *a, *b;
  a = dados_ler("introdb.txt");
  b = dados_ler("aniskip-contrib.txt");
  pthread_mutex_lock(&trava);
  chaveLimpar(chaveLocal, sizeof chaveLocal, a);
  if (!uuidValido(b)) submitter[0] = 0;
  else snprintf(submitter, sizeof submitter, "%s", b);
  verEstado = ICV_NAO_TESTADA;
  pthread_mutex_unlock(&trava);
  if (a) memset(a, 0, strlen(a));
  free(a);
  free(b);
}

static int imdbValido(const char *s) {
  size_t n;
  if (!s || s[0] != 't' || s[1] != 't') return 0;
  n = strlen(s + 2);
  if (n < 7 || n > 8) return 0;
  for (const char *p = s + 2; *p; p++) if (!isdigit((unsigned char)*p)) return 0;
  return 1;
}
static const char *segmento(int tipo) {
  switch (tipo) {
    case INTRO_ABERTURA: return "intro";
    case INTRO_RESUMO: return "recap";
    case INTRO_CREDITOS: return "credits";
    case INTRO_PREVIA: return "preview";
    default: return NULL;
  }
}
static int temposValidos(int tipo, int ini, int fim) {
  long dur;
  if (ini < 0 || ini > 21600000) return 0;
  if (fim == 0) return tipo == INTRO_CREDITOS || tipo == INTRO_PREVIA;
  if (fim <= ini || fim > 21600000) return 0;
  dur = (long)fim - ini;
  if (dur < 5000) return 0;
  if (tipo == INTRO_ABERTURA) return dur <= 200000;
  if (tipo == INTRO_RESUMO) return dur <= 1200000;
  if (tipo == INTRO_CREDITOS || tipo == INTRO_PREVIA) return dur <= 1800000;
  return 0;
}
int introcontrib_payload_introdb(char *dst, size_t n, const IntroContribEnvio *p) {
  const char *seg;
  int tv, k;
  if (!dst || !n || !p || !segmento(p->tipo) || !temposValidos(p->tipo, p->iniMs, p->fimMs)) return 0;
  if (p->tmdb > 10000000) return 0;
  if (p->tmdb <= 0 && !imdbValido(p->imdb)) return 0;
  seg = segmento(p->tipo);
  tv = p->episodio > 0;
  k = snprintf(dst, n, "{");
  if (k < 0 || (size_t)k >= n) return 0;
  if (p->tmdb > 0) k += snprintf(dst + k, n - (size_t)k, "\"tmdb_id\":%ld,", p->tmdb);
  else k += snprintf(dst + k, n - (size_t)k, "\"imdb_id\":\"%s\",", p->imdb);
  if (k < 0 || (size_t)k >= n) return 0;
  k += snprintf(dst + k, n - (size_t)k, "\"type\":\"%s\",\"segment\":\"%s\",", tv ? "tv" : "movie", seg);
  if (tv) {
    int t = p->tmdb > 0 ? p->temporada : p->imdbT;
    int e = p->tmdb > 0 ? p->episodio : p->imdbE;
    if (t < 0 || t > 1000 || e < 1 || e > 10000) return 0;
    if (k < 0 || (size_t)k >= n) return 0;
    k += snprintf(dst + k, n - (size_t)k, "\"season\":%d,\"episode\":%d,", t, e);
  }
  // Em filme season/episode sao OMITIDOS: o cliente v4 recusa ate null aqui.
  if (k < 0 || (size_t)k >= n) return 0;
  if ((p->tipo == INTRO_ABERTURA || p->tipo == INTRO_RESUMO) && p->iniMs == 0)
    k += snprintf(dst + k, n - (size_t)k, "\"start_ms\":null,");
  else
    k += snprintf(dst + k, n - (size_t)k, "\"start_ms\":%d,", p->iniMs);
  if (k < 0 || (size_t)k >= n) return 0;
  if (p->fimMs > 0) k += snprintf(dst + k, n - (size_t)k, "\"end_ms\":%d", p->fimMs);
  else k += snprintf(dst + k, n - (size_t)k, "\"end_ms\":null");
  if (k < 0 || (size_t)k >= n) return 0;
  if (p->durMs >= 300000 && p->durMs <= 21600000)
    k += snprintf(dst + k, n - (size_t)k, ",\"video_duration_ms\":%d", p->durMs);
  if (k < 0 || (size_t)k >= n) return 0;
  k += snprintf(dst + k, n - (size_t)k, "}");
  return k > 0 && (size_t)k < n;
}
int introcontrib_payload_introdb_map(char *dst, size_t n, const IntroContribEnvio *p) {
  int tv, k;
  if (!dst || !n || !p) return 0;
  if (p->tmdb > 10000000) return 0;
  if (p->tmdb <= 0 && !imdbValido(p->imdb)) return 0;
  tv = p->episodio > 0;
  k = snprintf(dst, n, "{");
  if (p->tmdb > 0) k += snprintf(dst + k, n - (size_t)k, "\"tmdb_id\":%ld,", p->tmdb);
  else k += snprintf(dst + k, n - (size_t)k, "\"imdb_id\":\"%s\",", p->imdb);
  if (k < 0 || (size_t)k >= n) return 0;
  k += snprintf(dst + k, n - (size_t)k, "\"type\":\"%s\"", tv ? "tv" : "movie");
  if (tv) {
    int t = p->tmdb > 0 ? p->temporada : p->imdbT;
    int e = p->tmdb > 0 ? p->episodio : p->imdbE;
    if (t < 0 || t > 1000 || e < 1 || e > 10000) return 0;
    if (k < 0 || (size_t)k >= n) return 0;
    k += snprintf(dst + k, n - (size_t)k, ",\"season\":%d,\"episode\":%d", t, e);
  }
  if (k < 0 || (size_t)k >= n) return 0;
  k += snprintf(dst + k, n - (size_t)k, "}");
  return k > 0 && (size_t)k < n;
}
int introcontrib_payload_aniskip(char *dst, size_t n, const IntroContribEnvio *p,
                                 const char *sub, const char **skipType) {
  const char *tipo = NULL;
  int k;
  double ini, fim;
  if (!dst || !n || !p || !uuidValido(sub) || p->fimMs <= p->iniMs || p->iniMs < 0) return 0;
  if (p->tipo == INTRO_ABERTURA) tipo = "op";
  else if (p->tipo == INTRO_CREDITOS) tipo = "ed";
  else if (p->tipo == INTRO_RESUMO) tipo = "recap";
  else return 0;
  ini = p->iniMs / 1000.0;
  fim = p->fimMs / 1000.0;
  // episodeLength e obrigatorio no schema v2. Melhor segurar na fila/local do
  // que mandar um corpo que a API tem de recusar.
  if (p->durMs < 1000) return 0;
  k = snprintf(dst, n, "{\"skipType\":\"%s\",\"startTime\":%.3f,\"endTime\":%.3f,\"episodeLength\":%.3f,\"submitterId\":\"%s\",\"providerName\":\"Nuvio Legacy\"}",
               tipo, ini, fim, p->durMs / 1000.0, sub);
  if (skipType) *skipType = tipo;
  return k > 0 && (size_t)k < n;
}
int introcontrib_post_introdb(const char *url, const char *chave, const char *corpo,
                              int *status, int *retryAfter) {
  if (!url || !chaveValida(chave) || !corpo) return 0;
  return postador(url, chave, corpo, status, retryAfter);
}
int introcontrib_post_aniskip(long mal, int episodio, const char *corpo,
                              int *status, int *retryAfter) {
  char url[192];
  if (mal <= 0 || episodio < 1 || !corpo) return 0;
  snprintf(url, sizeof url, "https://api.aniskip.com/v2/skip-times/%ld/%d", mal, episodio);
  return postador(url, NULL, corpo, status, retryAfter);
}

int introcontrib_payload_aniskip_voto(char *dst, size_t n, int voto) {
  const char *tipo;
  int k;
  if (!dst || n < 32 || (voto != INTRO_VOTO_NEGATIVO && voto != INTRO_VOTO_POSITIVO)) return 0;
  tipo = voto == INTRO_VOTO_NEGATIVO ? "downvote" : "upvote";
  k = snprintf(dst, n, "{\"voteType\":\"%s\"}", tipo);
  return k > 0 && (size_t)k < n;
}

int introcontrib_post_aniskip_voto(const char *skipId, int voto,
                                   int *status, int *retryAfter) {
  char url[224], corpo[48];
  if (!uuidValido(skipId) || !introcontrib_payload_aniskip_voto(corpo, sizeof corpo, voto)) return 0;
  snprintf(url, sizeof url, "https://api.aniskip.com/v2/skip-times/vote/%s", skipId);
  return postador(url, NULL, corpo, status, retryAfter);
}
