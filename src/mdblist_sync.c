#include "mdblist_sync.h"
#include "aiojson.h"
#include "dados.h"
#include "jsw.h"
#include "perfis.h"
#include "perfisessao.h"
#include "rede.h"
#include "sha256.h"
#include <limits.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <time.h>
#ifdef _WIN32
#include <windows.h>
#include <bcrypt.h>
#endif

#define MDB_BASE "https://api.mdblist.com"
#define MDB_AUTORIZAR "https://mdblist.com/oauth/authorize/"
#define MDB_TOKEN "/oauth/token/"
#define MDB_REVOGAR "/oauth/revoke_token/"
#define MDB_INTROSPECTAR "/oauth/introspect/"
#define MDB_TOKEN_TAM 1025
#define MDB_KEY_TAM 257
#define MDB_CLIENTE_TAM 129
#define MDB_REDIRECT_TAM 513
#define MDB_PAGINA_MAX 1000
#define MDB_JSON_MAX (1024u * 1024u)
#define MDB_DIARIO_MAX (128u * 1024u)
#define MDB_RETRY_MAX 3600
#define MDB_RETRY_AFTER_MAX 86400
#define MDB_PADRAO_429 60
#define MDB_PKCE_VIDA 600
#define MDB_AUTH_VIDA_MAX (366 * 86400)
#define MDB_PRAZO_MS 15000

typedef struct {
  char acesso[MDB_TOKEN_TAM], refresh[MDB_TOKEN_TAM], cliente[MDB_CLIENTE_TAM];
  char vinculo[65];
  long long expira;
} Token;
typedef struct {
  char verifier[44], state[44], cliente[MDB_CLIENTE_TAM], redirect[MDB_REDIRECT_TAM];
  long long expira;
} Pkce;
typedef struct {
  MdbEvento itens[MDB_FILA_MAX];
  char vinculo[65];
  unsigned n, falhas;
  long long tentarEm;    // freio da cabeca da fila.
  long long limiteEm;    // Retry-After para todas as operacoes do perfil.
} Fila;
typedef struct {
  unsigned long long ger;
  NvPerfilSessao sessao;
  int perfil;
  char conta[65];
  RedeJob *job;
} Trabalho;

static pthread_mutex_t trava = PTHREAD_MUTEX_INITIALIZER;
static struct {
  unsigned long long ger;
  NvPerfilSessao sessao;
  int perfil, ocupado, enviando, discoOk;
  char conta[65], apikey[MDB_KEY_TAM], vinculoChave[65];
  RedeGrupo *grupo;
  Token token;
  Pkce pkce;
  Fila fila;
} ctx;
static char baseApi[96] = MDB_BASE;

static MdbResultado estado(MdbEstado e) { return (MdbResultado){.estado = e}; }
static long long agora(void) { return (long long)time(NULL); }
static int cabe(int n, size_t tam) { return n >= 0 && (size_t)n < tam; }
static int digito(unsigned char c) { return c >= '0' && c <= '9'; }
static int semEscape(unsigned char c) {
  return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || digito(c) ||
         c == '-' || c == '_' || c == '.' || c == '~';
}

static void apagarMemoria(void *p, size_t n) {
  volatile unsigned char *b = p;
  while (n--) *b++ = 0;
}

static int textoSeguro(const char *s, size_t tam) {
  if (!s) return 0;
  size_t n = strnlen(s, tam);
  if (!n || n == tam) return 0;
  for (size_t i = 0; i < n; i++) if ((unsigned char)s[i] < 33 || (unsigned char)s[i] > 126) return 0;
  return 1;
}

static int bearerValido(const char *s) {
  if (!textoSeguro(s, MDB_TOKEN_TAM)) return 0;
  size_t n = strspn(s, "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-._~+/");
  return n && !s[n + strspn(s + n, "=")];
}

// URL/form: todos os valores dinamicos passam pelo mesmo percent-encoding.
static int parametro(char *dst, size_t tam, const char *sep, const char *nome, const char *v) {
  static const char alg[] = "0123456789ABCDEF";
  size_t n = strlen(dst);
  int prefixo = snprintf(dst + n, tam - n, "%s%s=", sep, nome);
  if (!cabe(prefixo, tam - n)) return 0;
  n += (size_t)prefixo;
  for (const unsigned char *p = (const unsigned char *)v; *p; p++) {
    if (semEscape(*p)) {
      if (tam - n < 2) return 0;
      dst[n++] = (char)*p;
    } else {
      if (tam - n < 4) return 0;
      dst[n++] = '%'; dst[n++] = alg[*p >> 4]; dst[n++] = alg[*p & 15];
    }
  }
  dst[n] = 0;
  return 1;
}

static const char *loopbackFim(const char *url) {
  static const char prefixo[] = "http://127.0.0.1:";
  if (strncmp(url, prefixo, sizeof prefixo - 1)) return NULL;
  const char *p = url + sizeof prefixo - 1;
  unsigned porta = 0;
  for (; digito((unsigned char)*p); p++) {
    porta = porta * 10 + (unsigned)(*p - '0');
    if (porta > 65535) return NULL;
  }
  return porta ? p : NULL;
}

static int redirectValido(const char *url) {
  if (!textoSeguro(url, MDB_REDIRECT_TAM) || strpbrk(url, "#\\")) return 0;
  const char *p = loopbackFim(url);
  if (p) return *p == '/';
  // URI registrada: HTTPS, ou scheme nativo com caminho. Bloqueia HTTP remoto.
  if (!strncmp(url, "https://", 8)) {
    size_t n = strcspn(url + 8, "/?");
    return n && !memchr(url + 8, '@', n);
  }
  size_t n = strspn(url, "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789+.-");
  return n > 0 && n < 64 && url[n] == ':' && url[n + 1] == '/' &&
         strncmp(url + n, "://", 3) && !(n == 4 && !strncasecmp(url, "http", 4));
}

static void digest(const char *s, unsigned char out[32]) {
  Sha sha;
  sha_ini(&sha);
  sha_add(&sha, (const unsigned char *)s, strlen(s));
  sha_fim(&sha, out);
  apagarMemoria(&sha, sizeof sha);
}

static void identidade(const char *s, char out[65]) {
  unsigned char sum[32];
  digest(s, sum);
  hex(sum, sizeof sum, out);
}

static void base64url(const unsigned char bytes[32], char out[44]) {
  static const char alg[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-_";
  unsigned bits = 0, acc = 0;
  size_t n = 0;
  for (size_t i = 0; i < 32; i++) {
    acc = (acc << 8) | bytes[i];
    bits += 8;
    while (bits >= 6) { bits -= 6; out[n++] = alg[(acc >> bits) & 63]; }
  }
  out[n++] = alg[(acc << (6 - bits)) & 63];
  out[n] = 0;
}

static int aleatorio(char out[44]) {
  unsigned char b[32];
#ifdef _WIN32
  int ok = BCryptGenRandom(NULL, b, sizeof b, BCRYPT_USE_SYSTEM_PREFERRED_RNG) == 0;
#else
  FILE *f = fopen("/dev/urandom", "rb");
  int ok = f && fread(b, 1, sizeof b, f) == sizeof b;
  if (f) fclose(f);
#endif
  if (ok) base64url(b, out);
  apagarMemoria(b, sizeof b);
  return ok;
}

int mdblist_pkce_desafio(const char *verifier, char out[44]) {
  if (!out) return 0;
  out[0] = 0;
  if (!textoSeguro(verifier, 129) || strlen(verifier) < 43) return 0;
  for (const unsigned char *p = (const unsigned char *)verifier; *p; p++)
    if (!semEscape(*p)) return 0;
  unsigned char sum[32];
  digest(verifier, sum);
  base64url(sum, out);
  return 1;
}

static int parteData(const char *p, size_t n) {
  int v = 0;
  for (size_t i = 0; i < n; i++) {
    if (!digito((unsigned char)p[i])) return -1;
    v = v * 10 + (p[i] - '0');
  }
  return v;
}

static int dataValida(const char *s) {
  static const int dias[] = {31,28,31,30,31,30,31,31,30,31,30,31};
  size_t n = strnlen(s, MDB_DATA_TAM);
  if (n < 10 || n == MDB_DATA_TAM || s[4] != '-' || s[7] != '-') return 0;
  int ano = parteData(s, 4), mes = parteData(s + 5, 2), dia = parteData(s + 8, 2);
  int bissexto = ano % 4 == 0 && (ano % 100 != 0 || ano % 400 == 0);
  if (ano < 1 || mes < 1 || mes > 12 || dia < 1 || dia > dias[mes - 1] + (mes == 2 && bissexto)) return 0;
  if (n == 10) return 1;
  if (n < 19 || (s[10] != 'T' && s[10] != ' ') || s[13] != ':' || s[16] != ':') return 0;
  int h = parteData(s + 11, 2), m = parteData(s + 14, 2), seg = parteData(s + 17, 2);
  if (h < 0 || h > 23 || m < 0 || m > 59 || seg < 0 || seg > 59) return 0;
  const char *p = s + 19;
  if (*p == '.') {
    const char *frac = ++p;
    while (digito((unsigned char)*p)) p++;
    if (p == frac || p - frac > 9) return 0;
  }
  if (!*p || (*p == 'Z' && !p[1])) return 1;
  if ((*p != '+' && *p != '-') || strlen(p) != 6 || p[3] != ':') return 0;
  h = parteData(p + 1, 2); m = parteData(p + 4, 2);
  return h >= 0 && h <= 23 && m >= 0 && m <= 59;
}

static int textoJson(const AioJsonNode *n, char *dst, size_t tam) {
  return n && n->type == AIOJSON_STRING && !memchr(n->u.str.text, 0, n->u.str.len) &&
         aiojson_node_str(n, dst, tam);
}

static int inteiro(const AioJsonDoc *d, const AioJsonNode *obj, const char *chave,
                   int64_t min, int64_t max, int64_t *out) {
  return aiojson_node_int64(d, aiojson_obj_get(obj, chave), out) && *out >= min && *out <= max;
}

static int dataJson(const AioJsonNode *n, char out[MDB_DATA_TAM]) {
  if (!n || n->type == AIOJSON_NULL) { out[0] = 0; return 1; }
  return textoJson(n, out, MDB_DATA_TAM) && dataValida(out);
}

static int json(AioJsonArena *a, AioJsonDoc *d, const char *s, size_t n) {
  return s && n && n <= MDB_JSON_MAX && aiojson_arena_init(a, AIOJSON_DEFAULT_ARENA_CAP) &&
         aiojson_parse(a, s, n, d) == AIOJSON_OK;
}

static int idsValidos(const MdbIds *ids) {
  size_t n = strnlen(ids->imdb, sizeof ids->imdb);
  if (n && (n < 3 || n == sizeof ids->imdb || strncmp(ids->imdb, "tt", 2) ||
            strspn(ids->imdb + 2, "0123456789") != n - 2)) return 0;
  return ids->tmdb >= 0 && ids->tvdb >= 0 && ids->kitsu >= 0 &&
         (n || ids->tmdb || ids->tvdb || ids->kitsu);
}

static int eventoValido(const MdbEvento *e) {
  if (!e || (unsigned)e->operacao > MDB_SCROBBLE_STOP || (unsigned)e->midia > MDB_EPISODIO_ID ||
      !idsValidos(&e->ids)) return 0;
  if ((e->midia == MDB_TEMPORADA || e->midia == MDB_EPISODIO) &&
      (e->temporada < 0 || e->temporada > 32767)) return 0;
  if (e->midia == MDB_EPISODIO && (e->episodio < 1 || e->episodio > 32767)) return 0;
  if (e->midia == MDB_EPISODIO_ID && (!e->ids.tmdb && !e->ids.tvdb)) return 0;
  switch (e->operacao) {
    case MDB_MARCAR_VISTO: return dataValida(e->quando);
    case MDB_REMOVER_VISTO: return 1;
    case MDB_MARCAR_DROPPED: return e->midia == MDB_SERIE && dataValida(e->quando);
    case MDB_REMOVER_DROPPED: return e->midia == MDB_SERIE;
    case MDB_ADD_WATCHLIST: case MDB_REMOVER_WATCHLIST: return e->midia <= MDB_SERIE;
    default: return (e->midia == MDB_FILME || e->midia == MDB_EPISODIO) && e->progresso <= 10000;
  }
}

static void idsEscrever(Jsw *w, const MdbIds *i) {
  jsw_chave(w, "ids");
  jsw_obj_ini(w);
  if (i->imdb[0]) jsw_cs(w, "imdb", i->imdb);
  if (i->tmdb) jsw_ci(w, "tmdb", i->tmdb);
  if (i->tvdb) jsw_ci(w, "tvdb", i->tvdb);
  if (i->kitsu) jsw_ci(w, "kitsu", i->kitsu);
  jsw_obj_fim(w);
}

static int idsIguais(const MdbIds *a, const MdbIds *b) {
  return !strcmp(a->imdb, b->imdb) && a->tmdb == b->tmdb && a->tvdb == b->tvdb && a->kitsu == b->kitsu;
}

static int scrobble(MdbOperacao op) { return op >= MDB_SCROBBLE_START; }
static int eventoMesmaMidia(const MdbEvento *a, const MdbEvento *b) {
  if (a->midia != b->midia || !idsIguais(&a->ids, &b->ids)) return 0;
  return (a->midia != MDB_TEMPORADA && a->midia != MDB_EPISODIO) ||
         (a->temporada == b->temporada && (a->midia == MDB_TEMPORADA || a->episodio == b->episodio));
}

static int mesmaFamilia(MdbOperacao a, MdbOperacao b) {
  return (scrobble(a) && scrobble(b)) || (a / 2 == b / 2 && !scrobble(a) && !scrobble(b));
}

static int eventoIgual(const MdbEvento *a, const MdbEvento *b) {
  return a->operacao == b->operacao && eventoMesmaMidia(a, b) &&
         a->progresso == b->progresso && !strcmp(a->quando, b->quando);
}

static int duplicado(const MdbEvento *e) {
  unsigned minimo = ctx.enviando ? 1u : 0u;
  for (unsigned i = ctx.fila.n; i > minimo; i--) {
    const MdbEvento *p = &ctx.fila.itens[i - 1];
    if (!eventoMesmaMidia(p, e) || !mesmaFamilia(p->operacao, e->operacao)) continue;
    return p->operacao == e->operacao && p->progresso == e->progresso && !strcmp(p->quando, e->quando);
  }
  return 0;
}

static const char *const destinos[] = {
  "/sync/watched", "/sync/watched/remove", "/sync/dropped", "/sync/dropped/remove",
  "/watchlist/items/add", "/watchlist/items/remove", "/scrobble/start", "/scrobble/pause", "/scrobble/stop"
};

static void corpoEvento(Jsw *w, const MdbEvento *e) {
  jsw_obj_ini(w);
  if (scrobble(e->operacao)) {
    char progresso[16];
    snprintf(progresso, sizeof progresso, "%u.%02u", e->progresso / 100, e->progresso % 100);
    jsw_chave(w, e->midia == MDB_FILME ? "movie" : "show");
    jsw_obj_ini(w);
    idsEscrever(w, &e->ids);
    if (e->midia == MDB_EPISODIO) {
      jsw_ci(w, "season", e->temporada);
      jsw_ci(w, "episode", e->episodio);
    }
    jsw_obj_fim(w);
    jsw_chave(w, "progress");
    jsw_bruto(w, progresso);
    jsw_cs(w, "app_name", "Nuvio");
  } else {
    jsw_chave(w, e->midia == MDB_FILME ? "movies" : e->midia == MDB_EPISODIO_ID ? "episodes" : "shows");
    jsw_arr_ini(w);
    jsw_obj_ini(w);
    idsEscrever(w, &e->ids);
    if (e->midia == MDB_TEMPORADA || e->midia == MDB_EPISODIO) {
      jsw_chave(w, "seasons"); jsw_arr_ini(w); jsw_obj_ini(w);
      jsw_ci(w, "number", e->temporada);
    }
    if (e->midia == MDB_EPISODIO) {
      jsw_chave(w, "episodes"); jsw_arr_ini(w); jsw_obj_ini(w);
      jsw_ci(w, "number", e->episodio);
    }
    if (e->operacao == MDB_MARCAR_VISTO) jsw_cs(w, "watched_at", e->quando);
    if (e->operacao == MDB_MARCAR_DROPPED) jsw_cs(w, "dropped_at", e->quando);
    if (e->midia == MDB_EPISODIO) { jsw_obj_fim(w); jsw_arr_fim(w); }
    if (e->midia == MDB_TEMPORADA || e->midia == MDB_EPISODIO) { jsw_obj_fim(w); jsw_arr_fim(w); }
    jsw_obj_fim(w); jsw_arr_fim(w);
  }
  jsw_obj_fim(w);
}

static int vinculoValido(const char *v) {
  return strlen(v) == 64 && strspn(v, "0123456789abcdef") == 64;
}

static void nomeArquivo(char out[48], int perfil, const char *tipo) {
  snprintf(out, 48, "mdblist-%s-p%d.json", tipo, perfil);
}

static int gravarPara(int perfil, const char *tipo, const Jsw *w) {
  char nome[48];
  nomeArquivo(nome, perfil, tipo);
  const char *s = jsw_texto_final(w);
  return s && w->n <= MDB_DIARIO_MAX && dados_gravar(nome, s);
}

static int gravar(const char *tipo, const Jsw *w) {
  return gravarPara(ctx.perfil, tipo, w);
}

static void envelopePara(Jsw *w, const char *conta) {
  jsw_obj_ini(w);
  jsw_ci(w, "versao", 1);
  jsw_cs(w, "conta", conta);
}

static void envelope(Jsw *w) {
  envelopePara(w, ctx.conta);
}

static int gravarFila(const Fila *fila, unsigned pular) {
  Jsw w;
  jsw_iniciar(&w);
  envelope(&w);
  jsw_cs(&w, "vinculo", fila->vinculo);
  jsw_ci(&w, "tentar_em", fila->tentarEm);
  jsw_ci(&w, "limite_em", fila->limiteEm);
  jsw_ci(&w, "falhas", fila->falhas);
  jsw_chave(&w, "itens"); jsw_arr_ini(&w);
  for (unsigned i = pular; i < fila->n; i++) {
    const MdbEvento *e = &fila->itens[i];
    jsw_obj_ini(&w);
    jsw_ci(&w, "operacao", e->operacao);
    jsw_ci(&w, "midia", e->midia);
    idsEscrever(&w, &e->ids);
    jsw_ci(&w, "temporada", e->temporada);
    jsw_ci(&w, "episodio", e->episodio);
    jsw_ci(&w, "progresso", e->progresso);
    jsw_cs(&w, "quando", e->quando);
    jsw_obj_fim(&w);
  }
  jsw_arr_fim(&w); jsw_obj_fim(&w);
  int ok = gravar("fila", &w);
  jsw_livre(&w);
  return ok;
}

// Commit the empty journal before accepting a replacement credential.
static int limparFila(void) {
  static const Fila vazia;
  if (!gravarFila(&vazia, 0)) return 0;
  memset(&ctx.fila, 0, sizeof ctx.fila);
  ctx.discoOk = 1;
  return 1;
}

static int gravarTokenPara(int perfil, const char *conta, const Token *tk) {
  Jsw w;
  jsw_iniciar(&w);
  envelopePara(&w, conta);
  jsw_cs(&w, "acesso", tk->acesso);
  jsw_cs(&w, "refresh", tk->refresh);
  jsw_cs(&w, "cliente", tk->cliente);
  jsw_cs(&w, "vinculo", tk->vinculo);
  jsw_ci(&w, "expira", tk->expira);
  jsw_obj_fim(&w);
  int ok = gravarPara(perfil, "oauth", &w);
  if (w.p) apagarMemoria(w.p, w.n);
  jsw_livre(&w);
  return ok;
}

static int gravarToken(const Token *tk) {
  return gravarTokenPara(ctx.perfil, ctx.conta, tk);
}

static int diarioPara(int perfil, const char *conta, const char *tipo,
                      AioJsonArena *arena, AioJsonDoc *d, char **texto, size_t *n) {
  char nome[48], dono[65];
  DadosLerEstado st;
  int64_t versao;
  nomeArquivo(nome, perfil, tipo);
  *texto = dados_ler_bytes_ate(nome, MDB_DIARIO_MAX, n, &st);
  if (st == DADOS_LER_AUSENTE) return 0;
  if (st != DADOS_LER_OK) return -1;
  if (!json(arena, d, *texto, *n) ||
      !inteiro(d, d->root, "versao", 1, 1, &versao) ||
      !textoJson(aiojson_obj_get(d->root, "conta"), dono, sizeof dono) || !vinculoValido(dono)) return -1;
  return !strcmp(conta, dono);
}

static int diario(const char *tipo, AioJsonArena *arena, AioJsonDoc *d, char **texto, size_t *n) {
  return diarioPara(ctx.perfil, ctx.conta, tipo, arena, d, texto, n);
}

static int lerEvento(const AioJsonDoc *d, const AioJsonNode *no, MdbEvento *e) {
  int64_t op, midia, t, ep, pct;
  const AioJsonNode *ids = aiojson_obj_get(no, "ids");
  const AioJsonNode *imdb = aiojson_obj_get(ids, "imdb");
  const char *campos[] = {"tmdb", "tvdb", "kitsu"};
  int64_t *valores[] = {&e->ids.tmdb, &e->ids.tvdb, &e->ids.kitsu};
  for (size_t i = 0; i < sizeof campos / sizeof campos[0]; i++) {
    if (aiojson_obj_get(ids, campos[i]) && !inteiro(d, ids, campos[i], 1, INT64_MAX, valores[i])) return 0;
  }
  if ((imdb && !textoJson(imdb, e->ids.imdb, sizeof e->ids.imdb)) ||
      !inteiro(d, no, "operacao", MDB_MARCAR_VISTO, MDB_SCROBBLE_STOP, &op) ||
      !inteiro(d, no, "midia", MDB_FILME, MDB_EPISODIO_ID, &midia) ||
      !inteiro(d, no, "temporada", 0, 32767, &t) || !inteiro(d, no, "episodio", 0, 32767, &ep) ||
      !inteiro(d, no, "progresso", 0, 10000, &pct) ||
      !textoJson(aiojson_obj_get(no, "quando"), e->quando, sizeof e->quando)) return 0;
  e->operacao = (MdbOperacao)op; e->midia = (MdbMidia)midia;
  e->temporada = (int)t; e->episodio = (int)ep; e->progresso = (unsigned)pct;
  return eventoValido(e);
}

static int carregarFila(void) {
  AioJsonArena a = {0}; AioJsonDoc d;
  char *s; size_t n;
  int ok = diario("fila", &a, &d, &s, &n);
  if (ok > 0) {
    int64_t tentar, limite, falhas;
    const AioJsonNode *itens = aiojson_obj_get(d.root, "itens");
    if (!itens || itens->type != AIOJSON_ARRAY || itens->u.arr.count > MDB_FILA_MAX ||
        !textoJson(aiojson_obj_get(d.root, "vinculo"), ctx.fila.vinculo, sizeof ctx.fila.vinculo) ||
        (ctx.fila.vinculo[0] && !vinculoValido(ctx.fila.vinculo)) ||
        (itens->u.arr.count && !ctx.fila.vinculo[0]) ||
        !inteiro(&d, d.root, "tentar_em", 0, INT64_MAX, &tentar) ||
        !inteiro(&d, d.root, "limite_em", 0, INT64_MAX, &limite) ||
        !inteiro(&d, d.root, "falhas", 0, 16, &falhas)) ok = -1;
    else {
      long long tetoLimite = agora() + MDB_RETRY_AFTER_MAX;
      if (limite > tetoLimite) limite = tetoLimite;
      ctx.fila.tentarEm = tentar;
      ctx.fila.limiteEm = limite;
      ctx.fila.falhas = (unsigned)falhas;
      for (const AioJsonElem *i = itens->u.arr.first; i; i = i->next) {
        if (!lerEvento(&d, i->val, &ctx.fila.itens[ctx.fila.n])) { ok = -1; break; }
        ctx.fila.n++;
      }
    }
  }
  aiojson_arena_free(&a); free(s);
  if (ok < 0) memset(&ctx.fila, 0, sizeof ctx.fila);
  return ok >= 0;
}

static int lerToken(const AioJsonDoc *d, Token *tk) {
  int64_t expira;
  const AioJsonNode *o = d->root;
  if (!textoJson(aiojson_obj_get(o, "acesso"), tk->acesso, sizeof tk->acesso) || !bearerValido(tk->acesso) ||
      !textoJson(aiojson_obj_get(o, "refresh"), tk->refresh, sizeof tk->refresh) ||
      !textoSeguro(tk->refresh, sizeof tk->refresh) ||
      !textoJson(aiojson_obj_get(o, "cliente"), tk->cliente, sizeof tk->cliente) ||
      !textoSeguro(tk->cliente, sizeof tk->cliente) ||
      !textoJson(aiojson_obj_get(o, "vinculo"), tk->vinculo, sizeof tk->vinculo) || !vinculoValido(tk->vinculo) ||
      !inteiro(d, o, "expira", 1, INT64_MAX, &expira)) return 0;
  tk->expira = expira;
  return 1;
}

static int oauthNoDiscoCorresponde(int perfil, const char *conta, const Token *tk) {
  AioJsonArena a = {0}; AioJsonDoc d;
  char *s = NULL; size_t n = 0;
  Token disco = {0};
  int ok = diarioPara(perfil, conta, "oauth", &a, &d, &s, &n) > 0 &&
           lerToken(&d, &disco) && !strcmp(disco.vinculo, tk->vinculo);
  apagarMemoria(&disco, sizeof disco);
  if (a.buf) apagarMemoria(a.buf, a.used);
  aiojson_arena_free(&a);
  if (s) { apagarMemoria(s, n); free(s); }
  return ok;
}

static void carregarToken(void) {
  AioJsonArena a = {0}; AioJsonDoc d;
  char *s; size_t n;
  if (diario("oauth", &a, &d, &s, &n) > 0 && !lerToken(&d, &ctx.token))
    apagarMemoria(&ctx.token, sizeof ctx.token);
  if (a.buf) apagarMemoria(a.buf, a.used);
  aiojson_arena_free(&a);
  if (s) { apagarMemoria(s, n); free(s); }
}

static void invalidar(void) {
  if (ctx.grupo) rede_grupo_avancar(ctx.grupo);
  if (++ctx.ger == 0) ++ctx.ger;
  ctx.ocupado = 0;
  ctx.enviando = 0;
}

static void limparContexto(void) {
  invalidar();
  ctx.perfil = 0;
  ctx.enviando = 0;
  ctx.discoOk = 0;
  ctx.conta[0] = 0;
  apagarMemoria(ctx.apikey, sizeof ctx.apikey);
  ctx.vinculoChave[0] = 0;
  apagarMemoria(&ctx.pkce, sizeof ctx.pkce);
  apagarMemoria(&ctx.token, sizeof ctx.token);
  memset(&ctx.fila, 0, sizeof ctx.fila);
}

unsigned long long mdblist_sync_contexto(const char *conta, int perfil, uint64_t sessao) {
  char dono[65];
  if (!conta && !perfil && nv_perfil_sessao_travar(sessao)) {
    pthread_mutex_lock(&trava);
    limparContexto();
    pthread_mutex_unlock(&trava);
    nv_perfil_sessao_destravar();
    return 0;
  }
  if (!textoSeguro(conta, 129) || perfil < 1 || perfil > CONTA_PERFIL_MAX ||
      !nv_perfil_sessao_travar(sessao)) return 0;
  identidade(conta, dono);
  pthread_mutex_lock(&trava);
  if (!ctx.grupo) ctx.grupo = rede_grupo_criar();
  if (ctx.grupo && (ctx.perfil != perfil || ctx.sessao != sessao || strcmp(ctx.conta, dono))) {
    limparContexto();
    ctx.sessao = sessao;
    ctx.perfil = perfil;
    memcpy(ctx.conta, dono, sizeof dono);
    carregarToken();
    ctx.discoOk = carregarFila();
  }
  unsigned long long ger = ctx.grupo ? ctx.ger : 0;
  pthread_mutex_unlock(&trava);
  nv_perfil_sessao_destravar();
  return ger;
}

unsigned long long mdblist_sync_geracao(void) {
  return mdblist_sync_geracao_perfil(0);
}

unsigned long long mdblist_sync_geracao_perfil(int perfil) {
  pthread_mutex_lock(&trava);
  int ativo = ctx.perfil && (!perfil || perfil == ctx.perfil);
  unsigned long long ger = ativo && nv_perfil_sessao_atual(ctx.sessao) ? ctx.ger : 0;
  pthread_mutex_unlock(&trava);
  return ger;
}

void mdblist_sync_logout(void) {
  pthread_mutex_lock(&trava);
  limparContexto();
  for (int p = 1; p <= CONTA_PERFIL_MAX; p++) {
    char nome[48];
    nomeArquivo(nome, p, "fila"); dados_apagar(nome);
    nomeArquivo(nome, p, "oauth"); dados_apagar(nome);
  }
  pthread_mutex_unlock(&trava);
}

// Order all local publications with the app's profile transition. The
// network cancel callback reads just the app's atomic session generation.
static int travarAtual(unsigned long long ger) {
  NvPerfilSessao sessao = nv_perfil_sessao_ler();
  if (!nv_perfil_sessao_travar(sessao)) return 0;
  pthread_mutex_lock(&trava);
  if (ctx.perfil && ger == ctx.ger && ctx.sessao == sessao) return 1;
  pthread_mutex_unlock(&trava);
  nv_perfil_sessao_destravar();
  return 0;
}
static void destravar(void) {
  pthread_mutex_unlock(&trava);
  nv_perfil_sessao_destravar();
}

MdbResultado mdblist_sync_apikey(unsigned long long ger, const char *chave) {
  if (!chave || (*chave && !textoSeguro(chave, MDB_KEY_TAM))) return estado(MDB_INVALIDO);
  if (!travarAtual(ger)) return estado(MDB_SESSAO);
  MdbEstado resultado = MDB_OK;
  int mudou = strcmp(ctx.apikey, chave) != 0;
  int trocouChave = ctx.apikey[0] && mudou;
  if (mudou) {
    // If a request is using the old key, invalidate its result as well.
    if (ctx.apikey[0] && !ctx.token.acesso[0]) invalidar();
    apagarMemoria(ctx.apikey, sizeof ctx.apikey);
    strcpy(ctx.apikey, chave);
    ctx.vinculoChave[0] = 0;
    if (*chave) identidade(chave, ctx.vinculoChave);
  }
  if (!ctx.token.acesso[0] && *chave &&
      ((ctx.fila.n && strcmp(ctx.fila.vinculo, ctx.vinculoChave)) || (trocouChave && !ctx.discoOk))) {
    // The account returned a different key, so the former destination can
    // no longer receive this backlog. Publish the discard before accepting work.
    if (!limparFila()) resultado = MDB_DISCO;
  }
  destravar();
  return estado(resultado);
}

static const char *vinculoAtual(void) { return ctx.token.acesso[0] ? ctx.token.vinculo : ctx.vinculoChave; }

#ifdef NV_MDBLIST_TESTE
int mdblist_sync_teste_base(const char *base) {
  if (!textoSeguro(base, sizeof baseApi)) return 0;
  const char *fim = loopbackFim(base);
  if (!fim || *fim) return 0;
  pthread_mutex_lock(&trava);
  int ok = !ctx.perfil;
  if (ok) strcpy(baseApi, base);
  pthread_mutex_unlock(&trava);
  return ok;
}
#endif

static MdbResultado iniciar(unsigned long long ger, Trabalho *t) {
  MdbResultado r = estado(MDB_OK);
  if (!travarAtual(ger)) return estado(MDB_SESSAO);
  if (ctx.ocupado) r = estado(MDB_OCUPADO);
  else if (ctx.fila.limiteEm > agora()) r = (MdbResultado){MDB_AGUARDAR, 0, ctx.fila.limiteEm};
  else {
    t->job = rede_job_criar(ctx.grupo);
    if (!t->job) r = estado(MDB_REDE);
    else { ctx.ocupado = 1; t->ger = ger; t->sessao = ctx.sessao; t->perfil = ctx.perfil; memcpy(t->conta, ctx.conta, sizeof t->conta); }
  }
  destravar();
  return r;
}

static MdbResultado terminar(Trabalho *t, MdbResultado r) {
  rede_job_soltar(t->job);
  if (!travarAtual(t->ger)) return estado(MDB_SESSAO);
  ctx.ocupado = 0;
  destravar();
  return r;
}

static int sessaoMudou(void *p) {
  const Trabalho *t = p;
  return !nv_perfil_sessao_atual(t->sessao);
}

// Never log request URLs, headers, OAuth bodies or responses, even on HTTP
// errors. rede_pedir verifies TLS and we leave redirects disabled.
static MdbResultado pedido(Trabalho *t, const char *rota, const char *query,
                            const char *corpo, int form, const char *chave,
                            const char *bearer, RedeResposta *resp) {
  char url[4096], auth[MDB_TOKEN_TAM + 32] = "";
  const char *cab[4];
  unsigned ncab = 0;
  *resp = (RedeResposta){0};
  if (!cabe(snprintf(url, sizeof url, "%s%s%s", baseApi, rota, query ? query : ""), sizeof url) ||
      (chave && *chave && !parametro(url, sizeof url, query && *query ? "&" : "?", "apikey", chave)))
    return estado(MDB_INVALIDO);
  cab[ncab++] = "Accept: application/json";
  if (corpo) cab[ncab++] = form ? "Content-Type: application/x-www-form-urlencoded" : "Content-Type: application/json";
  if (bearer && *bearer) {
    snprintf(auth, sizeof auth, "Authorization: Bearer %s", bearer);
    cab[ncab++] = auth;
  }
  cab[ncab] = NULL;
  RedePedido p = { .metodo = corpo ? "POST" : "GET", .url = url, .cabecalhos = cab,
    .corpo = corpo, .n_corpo = corpo ? strlen(corpo) : 0, .prazo_ms = MDB_PRAZO_MS,
    .max_bytes = form ? 16384 : MDB_JSON_MAX, .job = t->job,
    .parar = sessaoMudou, .parar_usuario = t };
  int ok = rede_pedir(&p, resp);
  apagarMemoria(url, sizeof url);
  apagarMemoria(auth, sizeof auth);
  MdbResultado r = {MDB_OK, resp->status, 0};
  if (!travarAtual(t->ger)) return estado(MDB_SESSAO);
  if (resp->status == 429 || (resp->status == 503 && resp->retry_after_s > 0)) {
    int atraso = resp->retry_after_s > 0 ? resp->retry_after_s : MDB_PADRAO_429;
    if (atraso > MDB_RETRY_AFTER_MAX) atraso = MDB_RETRY_AFTER_MAX;
    r = (MdbResultado){MDB_AGUARDAR, resp->status, agora() + atraso};
    if (r.tentar_em > ctx.fila.limiteEm) ctx.fila.limiteEm = r.tentar_em;
    if (ctx.discoOk) gravarFila(&ctx.fila, 0); // Mantem o freio em memoria mesmo sem escrita.
  } else if (!ok) {
    r.estado = resp->erro == REDE_LIMITE_CORPO || resp->erro == REDE_LIMITE_CABECALHOS ? MDB_FORMATO : MDB_REDE;
  } else if (r.http < 200 || r.http >= 300) r.estado = MDB_HTTP;
  destravar();
  return r;
}

static void limparResposta(RedeResposta *r) {
  if (r->corpo) apagarMemoria(r->corpo, r->n_corpo);
  if (r->cabecalhos) apagarMemoria(r->cabecalhos, r->n_cabecalhos);
  apagarMemoria(r->final, sizeof r->final);
  rede_resposta_limpar(r);
}

static MdbResultado oauthPedido(Trabalho *t, const char *rota, const char *cliente,
                                 const char *grant, const char *nome, const char *valor,
                                 const Pkce *pkce, const char *hint, RedeResposta *resp) {
  char form[8192] = "";
  MdbResultado r = estado(MDB_INVALIDO);
  *resp = (RedeResposta){0};
  if (parametro(form, sizeof form, "", "client_id", cliente) &&
      (!grant || parametro(form, sizeof form, "&", "grant_type", grant)) &&
      parametro(form, sizeof form, "&", nome, valor) &&
      (!hint || parametro(form, sizeof form, "&", "token_type_hint", hint)) &&
      (!pkce || (parametro(form, sizeof form, "&", "redirect_uri", pkce->redirect) &&
                 parametro(form, sizeof form, "&", "code_verifier", pkce->verifier))))
    r = pedido(t, rota, NULL, form, 1, NULL, NULL, resp);
  apagarMemoria(form, sizeof form);
  return r;
}

static int scopeTemWrite(const char *s) {
  for (;;) {
    while (*s == ' ') s++;
    if (!*s) return 0;
    size_t n = strcspn(s, " ");
    if (n == 5 && !strncmp(s, "write", 5)) return 1;
    s += n;
  }
}

static int tokenResposta(const RedeResposta *resp, Token *tk, int exigirRefresh) {
  AioJsonArena a = {0}; AioJsonDoc d;
  Token proximo = *tk;
  char tipo[16], scope[128];
  int64_t expira;
  int ok = json(&a, &d, resp->corpo, resp->n_corpo) &&
    textoJson(aiojson_obj_get(d.root, "token_type"), tipo, sizeof tipo) && !strcasecmp(tipo, "Bearer") &&
    textoJson(aiojson_obj_get(d.root, "access_token"), proximo.acesso, sizeof proximo.acesso) &&
    bearerValido(proximo.acesso) &&
    inteiro(&d, d.root, "expires_in", 1, MDB_AUTH_VIDA_MAX, &expira);
  if (ok) {
    const AioJsonNode *sc = aiojson_obj_get(d.root, "scope");
    if (sc && (!textoJson(sc, scope, sizeof scope) || !scopeTemWrite(scope))) ok = 0;
  }
  if (ok) {
    const AioJsonNode *rf = aiojson_obj_get(d.root, "refresh_token");
    if (rf) ok = textoJson(rf, proximo.refresh, sizeof proximo.refresh) && textoSeguro(proximo.refresh, sizeof proximo.refresh);
    else if (exigirRefresh || !proximo.refresh[0]) ok = 0;
  }
  if (ok) { proximo.expira = agora() + expira; *tk = proximo; }
  apagarMemoria(&proximo, sizeof proximo);
  if (a.buf) apagarMemoria(a.buf, a.used);
  aiojson_arena_free(&a);
  return ok;
}

static MdbResultado publicarToken(Trabalho *t, MdbResultado r, const Token *tk, int novo) {
  if (!travarAtual(t->ger)) {
    if (!novo) {
      NvPerfilSessao sessao = nv_perfil_sessao_ler();
      if (nv_perfil_sessao_travar(sessao)) {
        pthread_mutex_lock(&trava);
        if (ctx.sessao == sessao && ctx.perfil > 0 && ctx.perfil != t->perfil &&
            !strcmp(ctx.conta, t->conta) && oauthNoDiscoCorresponde(t->perfil, t->conta, tk))
          (void)gravarTokenPara(t->perfil, t->conta, tk);
        pthread_mutex_unlock(&trava);
        nv_perfil_sessao_destravar();
      }
    }
    return estado(MDB_SESSAO);
  }
  if (novo && (ctx.fila.n || !ctx.discoOk) && !limparFila()) r.estado = MDB_DISCO;
  ctx.token = *tk; // A rotacao ja ocorreu no servidor, mesmo se o disco falhar.
  if (novo) apagarMemoria(&ctx.pkce, sizeof ctx.pkce);
  if (!gravarToken(tk)) r.estado = MDB_DISCO;
  destravar();
  return r;
}

static MdbResultado renovar(Trabalho *t, Token *tk) {
  RedeResposta resp;
  MdbResultado r = oauthPedido(t, MDB_TOKEN, tk->cliente, "refresh_token", "refresh_token", tk->refresh,
                                NULL, NULL, &resp);
  if (r.estado == MDB_OK) {
    if (!tokenResposta(&resp, tk, 0)) r.estado = MDB_FORMATO;
    else r = publicarToken(t, r, tk, 0);
  } else if (r.estado == MDB_HTTP && (r.http == 400 || r.http == 401 || r.http == 403)) {
    // An OAuth error does not reject the queued sync mutation.
    r.estado = MDB_SEM_CREDENCIAL;
  }
  limparResposta(&resp);
  return r;
}

static MdbResultado consulta(Trabalho *t, const char *rota, const char *query, const char *corpo,
                             RedeResposta *resp) {
  Token tk;
  char chave[MDB_KEY_TAM] = "";
  *resp = (RedeResposta){0};
  if (!travarAtual(t->ger)) return estado(MDB_SESSAO);
  tk = ctx.token;
  if (!tk.acesso[0]) strcpy(chave, ctx.apikey);
  destravar();
  MdbResultado r = estado(MDB_OK);
  if (!tk.acesso[0] && !chave[0]) r = estado(MDB_SEM_CREDENCIAL);
  else if (tk.acesso[0] && tk.expira <= agora()) r = renovar(t, &tk);
  if (r.estado == MDB_OK) {
    r = pedido(t, rota, query, corpo, 0, chave, tk.acesso, resp);
    if (r.estado == MDB_HTTP && r.http == 401 && tk.acesso[0]) {
      limparResposta(resp);
      r = renovar(t, &tk);
      if (r.estado == MDB_OK) r = pedido(t, rota, query, corpo, 0, NULL, tk.acesso, resp);
    }
  }
  apagarMemoria(&tk, sizeof tk);
  apagarMemoria(chave, sizeof chave);
  return r;
}

MdbResultado mdblist_oauth_iniciar(unsigned long long ger, const char *cliente,
                                  const char *redirect, char *url, size_t tam) {
  Pkce fluxo = {0};
  char desafio[44];
  if (!url || !tam) return estado(MDB_INVALIDO);
  url[0] = 0;
  if (!textoSeguro(cliente, sizeof fluxo.cliente) || !redirectValido(redirect)) return estado(MDB_INVALIDO);
  if (!travarAtual(ger)) return estado(MDB_SESSAO);
  MdbResultado r = estado(MDB_OK);
  if (ctx.ocupado) r.estado = MDB_OCUPADO;
  else if (!aleatorio(fluxo.verifier) || !aleatorio(fluxo.state) || !mdblist_pkce_desafio(fluxo.verifier, desafio))
    r.estado = MDB_REDE;
  else if (!cabe(snprintf(url, tam, "%s?response_type=code&scope=write&code_challenge_method=S256", MDB_AUTORIZAR), tam) ||
           !parametro(url, tam, "&", "client_id", cliente) || !parametro(url, tam, "&", "redirect_uri", redirect) ||
           !parametro(url, tam, "&", "state", fluxo.state) || !parametro(url, tam, "&", "code_challenge", desafio)) {
    url[0] = 0;
    r.estado = MDB_INVALIDO;
  } else {
    strcpy(fluxo.cliente, cliente);
    strcpy(fluxo.redirect, redirect);
    fluxo.expira = agora() + MDB_PKCE_VIDA;
    ctx.pkce = fluxo;
  }
  apagarMemoria(&fluxo, sizeof fluxo);
  destravar();
  return r;
}

MdbResultado mdblist_oauth_trocar_codigo(unsigned long long ger, const char *code, const char *state) {
  Trabalho t;
  Pkce fluxo = {0};
  if (!textoSeguro(code, MDB_TOKEN_TAM) || !textoSeguro(state, sizeof fluxo.state)) return estado(MDB_INVALIDO);
  MdbResultado r = iniciar(ger, &t);
  if (r.estado != MDB_OK) return r;
  if (!travarAtual(ger)) return terminar(&t, estado(MDB_SESSAO));
  if (ctx.pkce.expira <= agora() || strcmp(state, ctx.pkce.state)) r.estado = MDB_INVALIDO;
  else fluxo = ctx.pkce;
  destravar();
  if (r.estado == MDB_OK) {
    RedeResposta resp;
    Token tk = {0};
    strcpy(tk.cliente, fluxo.cliente);
    // Stable over refresh. A new authorization must not replay a former account's queue.
    identidade(fluxo.state, tk.vinculo);
    r = oauthPedido(&t, MDB_TOKEN, fluxo.cliente, "authorization_code", "code", code, &fluxo, NULL, &resp);
    if (r.estado == MDB_OK) {
      if (!tokenResposta(&resp, &tk, 1)) r.estado = MDB_FORMATO;
      else r = publicarToken(&t, r, &tk, 1);
    }
    apagarMemoria(&tk, sizeof tk);
    limparResposta(&resp);
  }
  apagarMemoria(&fluxo, sizeof fluxo);
  return terminar(&t, r);
}

static MdbResultado iniciarToken(unsigned long long ger, Trabalho *t, Token *tk) {
  MdbResultado r = iniciar(ger, t);
  if (r.estado != MDB_OK) return r;
  if (!travarAtual(ger)) return terminar(t, estado(MDB_SESSAO));
  *tk = ctx.token;
  destravar();
  return tk->acesso[0] ? r : terminar(t, estado(MDB_SEM_CREDENCIAL));
}

MdbResultado mdblist_oauth_renovar(unsigned long long ger) {
  Trabalho t;
  Token tk;
  MdbResultado r = iniciarToken(ger, &t, &tk);
  if (r.estado != MDB_OK) return r;
  r = renovar(&t, &tk);
  apagarMemoria(&tk, sizeof tk);
  return terminar(&t, r);
}

MdbResultado mdblist_oauth_revogar(unsigned long long ger) {
  Trabalho t;
  Token tk;
  MdbResultado r = iniciarToken(ger, &t, &tk);
  if (r.estado != MDB_OK) return r;
  RedeResposta resp;
  r = oauthPedido(&t, MDB_REVOGAR, tk.cliente, NULL, "token", tk.refresh, NULL, "refresh_token", &resp);
  limparResposta(&resp);
  if (r.estado == MDB_OK) {
    r = oauthPedido(&t, MDB_REVOGAR, tk.cliente, NULL, "token", tk.acesso, NULL, "access_token", &resp);
    limparResposta(&resp);
  }
  apagarMemoria(&tk, sizeof tk);
  if (r.estado == MDB_OK && travarAtual(ger)) {
    // A tombstone written with the same atomic replacement also survives when
    // removing the credential file is unavailable.
    apagarMemoria(&ctx.token, sizeof ctx.token);
    if (!gravarToken(&ctx.token)) r.estado = MDB_DISCO;
    if (ctx.fila.n && !limparFila()) r.estado = MDB_DISCO;
    apagarMemoria(&ctx.pkce, sizeof ctx.pkce);
    destravar();
  }
  return terminar(&t, r);
}

MdbResultado mdblist_oauth_introspectar(unsigned long long ger, int *ativo) {
  if (!ativo) return estado(MDB_INVALIDO);
  *ativo = 0;
  Trabalho t;
  Token tk;
  MdbResultado r = iniciarToken(ger, &t, &tk);
  if (r.estado != MDB_OK) return r;
  RedeResposta resp;
  int valor = 0;
  r = oauthPedido(&t, MDB_INTROSPECTAR, tk.cliente, NULL, "token", tk.acesso, NULL, "access_token", &resp);
  if (r.estado == MDB_OK) {
    AioJsonArena a = {0}; AioJsonDoc d;
    if (!json(&a, &d, resp.corpo, resp.n_corpo) || !aiojson_node_bool(aiojson_obj_get(d.root, "active"), &valor))
      r.estado = MDB_FORMATO;
    aiojson_arena_free(&a);
  }
  apagarMemoria(&tk, sizeof tk);
  limparResposta(&resp);
  r = terminar(&t, r);
  if (r.estado == MDB_OK) *ativo = valor;
  return r;
}

MdbResultado mdblist_sync_atividades(unsigned long long ger, MdbAtividades *out) {
  if (!out) return estado(MDB_INVALIDO);
  *out = (MdbAtividades){0};
  Trabalho t;
  MdbResultado r = iniciar(ger, &t);
  if (r.estado != MDB_OK) return r;
  RedeResposta resp;
  MdbAtividades atividades = {0};
  r = consulta(&t, "/sync/last_activities", NULL, NULL, &resp);
  if (r.estado == MDB_OK) {
    AioJsonArena a = {0}; AioJsonDoc d;
    int ok = json(&a, &d, resp.corpo, resp.n_corpo) && d.root->type == AIOJSON_OBJECT;
    unsigned campos = 0;
#define MDB_ATIVIDADE(campo) do { \
      if (ok) { \
        const AioJsonNode *n = aiojson_obj_get(d.root, #campo); \
        campos += n != NULL; \
        ok = dataJson(n, atividades.campo); \
      } \
    } while (0)
    MDB_ATIVIDADE(watchlisted_at);
    MDB_ATIVIDADE(watched_at);
    MDB_ATIVIDADE(season_watched_at);
    MDB_ATIVIDADE(episode_watched_at);
    MDB_ATIVIDADE(watched_removed_at);
    MDB_ATIVIDADE(season_watched_removed_at);
    MDB_ATIVIDADE(episode_watched_removed_at);
    MDB_ATIVIDADE(rated_at);
    MDB_ATIVIDADE(collected_at);
    MDB_ATIVIDADE(dropped_at);
    MDB_ATIVIDADE(paused_at);
    MDB_ATIVIDADE(episode_paused_at);
    MDB_ATIVIDADE(list_updated_at);
    MDB_ATIVIDADE(external_lists_updated_at);
    MDB_ATIVIDADE(commented_at);
    MDB_ATIVIDADE(journal_at);
    MDB_ATIVIDADE(server_time);
#undef MDB_ATIVIDADE
    if (!ok || !campos) r.estado = MDB_FORMATO;
    aiojson_arena_free(&a);
  }
  limparResposta(&resp);
  r = terminar(&t, r);
  if (r.estado == MDB_OK) *out = atividades;
  return r;
}

// The headers returned by Rede are bounded and include CRLF. Refuse an
// oversized or conflicting cursor instead of continuing at a truncated one.
static int cabecalho(const RedeResposta *r, const char *nome, char *out, size_t tam) {
  size_t n = strlen(nome);
  out[0] = 0;
  if (!r->cabecalhos) return 1;
  const char *fim = r->cabecalhos + r->n_cabecalhos;
  for (const char *p = r->cabecalhos; p < fim;) {
    const char *q = memchr(p, '\n', (size_t)(fim - p));
    if (!q) q = fim;
    if ((size_t)(q - p) > n && p[n] == ':' && !strncasecmp(p, nome, n)) {
      const char *v = p + n + 1, *f = q;
      while (v < f && (*v == ' ' || *v == '\t')) v++;
      while (f > v && (f[-1] == '\r' || f[-1] == ' ' || f[-1] == '\t')) f--;
      size_t len = (size_t)(f - v);
      if (len >= tam || memchr(v, 0, len) || (*out && (strlen(out) != len || memcmp(out, v, len)))) return 0;
      memcpy(out, v, len); out[len] = 0;
    }
    p = q == fim ? fim : q + 1;
  }
  return 1;
}

static int cursorPagina(const AioJsonNode *raiz, const RedeResposta *resp,
                         const char *atual, char out[MDB_CURSOR_TAM]) {
  const AioJsonNode *p = aiojson_obj_get(raiz, "pagination");
  if (p && p->type != AIOJSON_OBJECT) return 0;
  const AioJsonNode *raizCursor = aiojson_obj_get(raiz, "next_cursor");
  const AioJsonNode *dentroCursor = aiojson_obj_get(p, "next_cursor");
  const AioJsonNode *n = dentroCursor ? dentroCursor : raizCursor;
  char h[MDB_CURSOR_TAM], outro[MDB_CURSOR_TAM], mais[8];
  if (n && n->type != AIOJSON_NULL && !textoJson(n, out, MDB_CURSOR_TAM)) return 0;
  if (dentroCursor && raizCursor && raizCursor->type != AIOJSON_NULL &&
      (!textoJson(raizCursor, outro, sizeof outro) || strcmp(out, outro))) return 0;
  if (!cabecalho(resp, "X-Next-Cursor", h, sizeof h) || (*out && *h && strcmp(out, h))) return 0;
  if (!*out) strcpy(out, h);
  if (!cabecalho(resp, "X-Has-More", mais, sizeof mais)) return 0;
  if (*mais) {
    if (!strcasecmp(mais, "true") || !strcmp(mais, "1")) { if (!*out) return 0; }
    else if (strcasecmp(mais, "false") && strcmp(mais, "0")) return 0;
  }
  return !*out || (textoSeguro(out, MDB_CURSOR_TAM) && (!atual || strcmp(atual, out)));
}

static int progressoValido(const AioJsonDoc *d, const AioJsonNode *no) {
  const char *s; size_t n;
  if (!no || no->type != AIOJSON_NUMBER || !aiojson_node_raw(d, no, &s, &n) || n >= 64) return 0;
  char valor[64], *fim;
  memcpy(valor, s, n); valor[n] = 0;
  double v = strtod(valor, &fim);
  return !*fim && v >= 0 && v <= 100;
}

static int identidadeRemota(const AioJsonDoc *d, const AioJsonNode *o) {
  static const char *const numeros[] = {"tmdb", "tvdb", "trakt", "kitsu", "id", "tvdb_id"};
  static const char *const textos[] = {"imdb", "mdblist", "imdb_id"};
  if (!o || o->type != AIOJSON_OBJECT) return 0;
  const AioJsonNode *ids = aiojson_obj_get(o, "ids");
  if (ids && ids->type != AIOJSON_NULL && ids->type != AIOJSON_OBJECT) return 0;
  int tem = 0;
  const AioJsonNode *objetos[] = {o, ids};
  for (size_t j = 0; j < sizeof objetos / sizeof objetos[0]; j++) {
    for (size_t i = 0; i < sizeof numeros / sizeof numeros[0]; i++) {
      const AioJsonNode *n = aiojson_obj_get(objetos[j], numeros[i]);
      int64_t v;
      if (!n || n->type == AIOJSON_NULL) continue;
      // Some ids_only snapshots expose an opaque MDBList id as "id".
      if (!strcmp(numeros[i], "id") && n->type == AIOJSON_STRING) {
        char id[129];
        if (textoJson(n, id, sizeof id) && textoSeguro(id, sizeof id)) tem = 1;
      } else if (aiojson_node_int64(d, n, &v) && v > 0) tem = 1;
    }
    for (size_t i = 0; i < sizeof textos / sizeof textos[0]; i++) {
      char id[129];
      if (textoJson(aiojson_obj_get(objetos[j], textos[i]), id, sizeof id) && textoSeguro(id, sizeof id)) tem = 1;
    }
  }
  return tem;
}

static int registros(const AioJsonDoc *d, const AioJsonNode *itens, MdbLeitura tipo, const char *midia) {
  if (itens->type != AIOJSON_ARRAY || itens->u.arr.count > MDB_PAGINA_MAX) return 0;
  for (const AioJsonElem *i = itens->u.arr.first; i; i = i->next) {
    const AioJsonNode *o = i->val;
    if (o->type != AIOJSON_OBJECT || !o->u.obj.count) return 0;
    char data[MDB_DATA_TAM];
    if (tipo == MDB_LE_WATCHED &&
        (!dataJson(aiojson_obj_get(o, "watched_at"), data) || !dataJson(aiojson_obj_get(o, "last_watched_at"), data))) return 0;
    if (tipo == MDB_LE_DROPPED && !dataJson(aiojson_obj_get(o, "dropped_at"), data)) return 0;
    if (tipo == MDB_LE_PLAYBACK) {
      char tipoItem[12];
      if (!textoJson(aiojson_obj_get(o, "type"), tipoItem, sizeof tipoItem) ||
          (strcmp(tipoItem, "movie") && strcmp(tipoItem, "episode")) ||
          !progressoValido(d, aiojson_obj_get(o, "progress"))) return 0;
      const AioJsonNode *alvo = aiojson_obj_get(o, tipoItem);
      if (!identidadeRemota(d, alvo) &&
          (strcmp(tipoItem, "episode") || !alvo || alvo->type != AIOJSON_OBJECT ||
           !identidadeRemota(d, aiojson_obj_get(o, "show")))) return 0;
      if (!dataJson(aiojson_obj_get(o, "paused_at"), data) || !dataJson(aiojson_obj_get(o, "updated_at"), data)) return 0;
    } else {
      const AioJsonNode *alvo = aiojson_obj_get(o, midia);
      if (!identidadeRemota(d, alvo ? alvo : o) &&
          (strcmp(midia, "season") || !identidadeRemota(d, aiojson_obj_get(o, "show")))) return 0;
    }
  }
  return 1;
}

static int validaPagina(const RedeResposta *resp, MdbLeitura tipo, const char *cursor, MdbPagina *out) {
  AioJsonArena a = {0}; AioJsonDoc d;
  int ok = json(&a, &d, resp->corpo, resp->n_corpo);
  if (ok && tipo == MDB_LE_PLAYBACK) ok = registros(&d, d.root, tipo, NULL);
  else if (ok) {
    const char *const secoes[] = {"movies", "shows", "seasons", "episodes"};
    const char *const midias[] = {"movie", "show", "season", "episode"};
    unsigned presentes = 0;
    size_t total = 0;
    ok = d.root->type == AIOJSON_OBJECT;
    for (size_t i = 0; ok && i < sizeof secoes / sizeof secoes[0]; i++) {
      if (tipo == MDB_LE_DROPPED && i != 1) continue;
      const AioJsonNode *itens = aiojson_obj_get(d.root, secoes[i]);
      if (itens) {
        presentes++;
        ok = registros(&d, itens, tipo, midias[i]);
        if (ok) total += itens->u.arr.count;
      }
    }
    ok = ok && presentes && total <= MDB_PAGINA_MAX && cursorPagina(d.root, resp, cursor, out->cursor);
  }
  aiojson_arena_free(&a);
  return ok;
}

MdbResultado mdblist_sync_ler(unsigned long long ger, MdbLeitura tipo, const char *since,
                             const char *cursor, unsigned limite, MdbPagina *out) {
  static const char *const rotas[] = {"/sync/watched", "/sync/dropped", "/watchlist/items", "/sync/playback"};
  char query[1792] = "";
  if (!out) return estado(MDB_INVALIDO);
  *out = (MdbPagina){0};
  if ((unsigned)tipo > MDB_LE_PLAYBACK || limite > MDB_PAGINA_MAX ||
      (tipo == MDB_LE_PLAYBACK && (limite || (since && *since) || (cursor && *cursor))) ||
      (since && *since && (tipo > MDB_LE_DROPPED || !dataValida(since))) ||
      (cursor && *cursor && !textoSeguro(cursor, MDB_CURSOR_TAM))) return estado(MDB_INVALIDO);
  if (tipo != MDB_LE_PLAYBACK) {
    snprintf(query, sizeof query, "?limit=%u", limite ? limite : 100);
    if ((since && *since && !parametro(query, sizeof query, "&", "since", since)) ||
        (cursor && *cursor && !parametro(query, sizeof query, "&", "cursor", cursor))) return estado(MDB_INVALIDO);
  }
  Trabalho t;
  MdbResultado r = iniciar(ger, &t);
  if (r.estado != MDB_OK) return r;
  RedeResposta resp;
  MdbPagina pagina = {0};
  r = consulta(&t, rotas[tipo], query, NULL, &resp);
  if (r.estado == MDB_OK) {
    if (!validaPagina(&resp, tipo, cursor, &pagina)) r.estado = MDB_FORMATO;
    else { pagina.json = resp.corpo; resp.corpo = NULL; }
  }
  limparResposta(&resp);
  r = terminar(&t, r);
  if (r.estado == MDB_OK) *out = pagina;
  else mdblist_pagina_limpar(&pagina);
  return r;
}

void mdblist_pagina_limpar(MdbPagina *out) {
  if (out) { free(out->json); *out = (MdbPagina){0}; }
}

MdbResultado mdblist_sync_enfileirar(unsigned long long ger, const MdbEvento *evento) {
  if (!eventoValido(evento)) return estado(MDB_INVALIDO);
  if (!travarAtual(ger)) return estado(MDB_SESSAO);
  MdbEstado e = MDB_OK;
  const char *vinculo = vinculoAtual();
  if (!ctx.discoOk) ctx.discoOk = carregarFila();
  if (!ctx.discoOk) e = MDB_DISCO;
  else if (!*vinculo) e = MDB_SEM_CREDENCIAL;
  else if (ctx.fila.n && strcmp(vinculo, ctx.fila.vinculo)) e = MDB_DISCO;
  else {
    MdbEvento item = *evento;
    if (item.midia != MDB_TEMPORADA && item.midia != MDB_EPISODIO) item.temporada = 0;
    if (item.midia != MDB_EPISODIO) item.episodio = 0;
    if (!scrobble(item.operacao)) item.progresso = 0;
    if (item.operacao != MDB_MARCAR_VISTO && item.operacao != MDB_MARCAR_DROPPED) item.quando[0] = 0;
    if (duplicado(&item)) e = MDB_DUPLICADO;
    else {
      Fila proxima = ctx.fila;
      if (scrobble(item.operacao)) {
        unsigned inicio = (ctx.enviando && proxima.n > 0) ? 1u : 0u;
        unsigned dst = inicio;
        for (unsigned i = inicio; i < proxima.n; i++) {
          const MdbEvento *p = &proxima.itens[i];
          if (scrobble(p->operacao) && eventoMesmaMidia(p, &item)) {
            if (i == 0) { proxima.falhas = 0; proxima.tentarEm = 0; }
            continue;
          }
          proxima.itens[dst++] = *p;
        }
        proxima.n = dst;
      }
      if (proxima.n == MDB_FILA_MAX) e = MDB_CHEIO;
      else {
        if (!proxima.n) strcpy(proxima.vinculo, vinculo);
        proxima.itens[proxima.n++] = item;
        if (!gravarFila(&proxima, 0)) e = MDB_DISCO;
        else ctx.fila = proxima;
      }
    }
  }
  destravar();
  return estado(e);
}

static int resultadoRemotoNaoVazio(const AioJsonDoc *d, const AioJsonNode *n) {
  int64_t contagem;
  if (!n || n->type == AIOJSON_NULL) return 0;
  if (n->type == AIOJSON_ARRAY) return n->u.arr.count != 0;
  if (n->type == AIOJSON_NUMBER) return !aiojson_node_int64(d, n, &contagem) || contagem != 0;
  if (n->type != AIOJSON_OBJECT) return 1;
  for (const AioJsonMember *m = n->u.obj.first; m; m = m->next)
    if (resultadoRemotoNaoVazio(d, m->val)) return 1;
  return 0;
}

static int contagensValidas(const AioJsonDoc *d, const AioJsonNode *n) {
  int64_t v;
  if (!n) return 0;
  if (n->type == AIOJSON_NUMBER) return aiojson_node_int64(d, n, &v) && v >= 0;
  if (n->type != AIOJSON_OBJECT) return 0;
  for (const AioJsonMember *m = n->u.obj.first; m; m = m->next)
    if (!aiojson_node_int64(d, m->val, &v) || v < 0) return 0;
  return 1;
}

static MdbEstado validarEnvio(const RedeResposta *resp, MdbOperacao op) {
  AioJsonArena a = {0}; AioJsonDoc d;
  MdbEstado e = MDB_FORMATO;
  if (resp->status == 204 && !resp->n_corpo) return MDB_OK;
  if (json(&a, &d, resp->corpo, resp->n_corpo) && d.root->type == AIOJSON_OBJECT) {
    const char *resumo;
    if (scrobble(op)) resumo = "action";
    else if (op == MDB_ADD_WATCHLIST || op == MDB_REMOVER_WATCHLIST)
      resumo = op == MDB_ADD_WATCHLIST || aiojson_obj_get(d.root, "added") ? "added" : "removed";
    else resumo = op == MDB_MARCAR_VISTO || op == MDB_MARCAR_DROPPED ? "updated" : "deleted";
    const AioJsonNode *n = aiojson_obj_get(d.root, resumo);
    if (resultadoRemotoNaoVazio(&d, aiojson_obj_get(d.root, "errors")) ||
        resultadoRemotoNaoVazio(&d, aiojson_obj_get(d.root, "not_found")) ||
        resultadoRemotoNaoVazio(&d, aiojson_obj_get(d.root, "error"))) e = MDB_RECUSADO;
    else if (scrobble(op)) {
      char acao[32];
      if (textoJson(n, acao, sizeof acao) && textoSeguro(acao, sizeof acao) &&
          progressoValido(&d, aiojson_obj_get(d.root, "progress"))) e = MDB_OK;
    } else if (contagensValidas(&d, n)) e = MDB_OK;
  }
  aiojson_arena_free(&a);
  return e;
}

static MdbResultado registrarEnvio(MdbResultado r, const MdbEvento *enviado) {
  if (!ctx.fila.n || !eventoIgual(&ctx.fila.itens[0], enviado)) return r;
  if (r.estado == MDB_OK || r.estado == MDB_RECUSADO ||
      (r.estado == MDB_HTTP && r.http >= 400 && r.http < 500 &&
       r.http != 401 && r.http != 403 && r.http != 408 && r.http != 429)) {
    unsigned falhas = ctx.fila.falhas;
    long long anterior = ctx.fila.tentarEm;
    ctx.fila.falhas = 0;
    ctx.fila.tentarEm = 0;
    if (!gravarFila(&ctx.fila, 1)) {
      ctx.fila.falhas = falhas;
      ctx.fila.tentarEm = anterior;
      r.estado = MDB_DISCO;
      return r;
    }
    ctx.fila.n--;
    memmove(ctx.fila.itens, ctx.fila.itens + 1, ctx.fila.n * sizeof ctx.fila.itens[0]);
  } else if (r.estado == MDB_REDE || r.estado == MDB_FORMATO ||
             r.estado == MDB_SEM_CREDENCIAL || r.estado == MDB_HTTP) {
    MdbEstado orig = r.estado;
    if (ctx.fila.falhas < 16) ctx.fila.falhas++;
    unsigned atraso = 30u << (ctx.fila.falhas > 8 ? 7 : ctx.fila.falhas - 1);
    if (atraso > MDB_RETRY_MAX || r.http == 401 || r.http == 403 || orig == MDB_SEM_CREDENCIAL)
      atraso = MDB_RETRY_MAX;
    ctx.fila.tentarEm = agora() + atraso;
    gravarFila(&ctx.fila, 0);
    r.tentar_em = ctx.fila.tentarEm;
    if (orig != MDB_SEM_CREDENCIAL) r.estado = MDB_AGUARDAR;
  }
  return r;
}

MdbResultado mdblist_sync_enviar(unsigned long long ger) {
  Trabalho t;
  MdbResultado r = iniciar(ger, &t);
  if (r.estado != MDB_OK) return r;
  MdbEvento e = {0};
  if (!travarAtual(ger)) return terminar(&t, estado(MDB_SESSAO));
  if (!ctx.discoOk) ctx.discoOk = carregarFila();
  if (!ctx.discoOk) r.estado = MDB_DISCO;
  else if (!ctx.fila.n) r.estado = MDB_VAZIO;
  else if (strcmp(vinculoAtual(), ctx.fila.vinculo)) r.estado = MDB_SEM_CREDENCIAL;
  else if (ctx.fila.tentarEm > agora()) r = (MdbResultado){MDB_AGUARDAR, 0, ctx.fila.tentarEm};
  else { e = ctx.fila.itens[0]; ctx.enviando = 1; }
  destravar();
  if (r.estado == MDB_OK) {
    Jsw w;
    RedeResposta resp;
    jsw_iniciar(&w);
    corpoEvento(&w, &e);
    const char *s = jsw_texto_final(&w);
    if (s) {
      r = consulta(&t, destinos[e.operacao], NULL, s, &resp);
      if (r.estado == MDB_OK) r.estado = validarEnvio(&resp, e.operacao);
      limparResposta(&resp);
    } else r.estado = MDB_REDE;
    jsw_livre(&w);
    if (travarAtual(ger)) { ctx.enviando = 0; r = registrarEnvio(r, &e); destravar(); }
  }
  return terminar(&t, r);
}
