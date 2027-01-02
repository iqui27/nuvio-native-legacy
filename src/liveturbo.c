// TURBO DA TV AO VIVO. Ver liveturbo.h.
#include "liveturbo.h"
#include "mediaurl.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int liveturbo_paralelos_regra(int atual, int max, int folga, int recusas) {
  if (recusas >= 3) return atual > 1 ? atual - 1 : 1;    // o provedor nao quer tantas
  if (folga > 0 && folga < 130 && atual < max) return atual + 1;
  return atual;
}
int liveturbo_esconder_regra(int segmentos, int folga) {
  int sobra = segmentos - 3;                             // o player comeca 3 antes do fim
  if (sobra < 0) sobra = 0;
  return sobra < folga ? sobra : folga;
}

// Provedor e conta de `url`, sem guardar o endereco: o servidor, mais usuario e senha
// quando vao no caminho (/live/u/s/1.m3u8 e /u/s/1.m3u8), que e onde mora o limite.
unsigned long long liveturbo_chave(const char *url) {
  const char *h = url ? strstr(url, "://") : NULL, *raiz, *fim, *p;
  unsigned long long x = 1469598103934665603ULL;
  int barras = 0;
  if (!h) return 0;
  h += 3; raiz = h + strcspn(h, "/?#"); fim = raiz + strcspn(raiz, "?#");
  for (p = raiz; p < fim; p++) barras += *p == '/';
  if (barras == 3 || (barras == 4 && !strncmp(raiz, "/live/", 6))) { while (fim > raiz && *fim != '/') fim--; }
  else fim = raiz;
  for (p = h; p < fim; p++) x = (x ^ (unsigned char)*p) * 1099511628211ULL;
  return x ? x : 1;
}
#if defined(__EMSCRIPTEN__) || (defined(_WIN32) && !defined(NV_DESKTOP_MPV))
int  liveturbo_disponivel(void) { return 0; }
void liveturbo_definir_cabecalhos(const char *c) { (void)c; }
const char *liveturbo_resolver(const char *f, char *b, size_t n) { (void)b; (void)n; return f; }
void liveturbo_aquecer(const char *f, const char *c) { (void)f; (void)c; }
void liveturbo_parar(void) {}
void liveturbo_vivo(void) {}
int  liveturbo_folga(void) { return 0; }
int  liveturbo_pausa_pedida(void) { return 0; }
int  liveturbo_limite(const char *f) { (void)f; return 0; }
#else
#include "dados.h"
#include "rede.h"
#include "nv_ticks.h"
#include "livetv_regras.h"
extern int ajustes_livetv_resolucao(void);
extern int ajustes_livetv_turbo(void);
#include <arpa/inet.h>
#include <errno.h>
#include <netinet/in.h>
#include <pthread.h>
#include <signal.h>
#include <stdatomic.h>
// O provedor pediu pausa (429) ou cortou por excesso (458).
static atomic_int pausaPedida;
static void anotarPausa(int st) { if (st == 429 || st == 458) atomic_store(&pausaPedida, st); }
int liveturbo_pausa_pedida(void) { return atomic_load(&pausaPedida); }
#include <stdint.h>
#include <strings.h>
#include <sys/socket.h>
#include <time.h>
#include <unistd.h>

#ifdef NV_DESKTOP_MPV
#define LT_PAR        5              // segmentos ao mesmo tempo, no maximo
#define LT_PAR_INI    3              // e no comeco
#define LT_ATRAS      6              // segmentos ja tocados que ficam na memoria
#else                                // TV: pouca memoria e, em geral, conta com menos conexoes
#define LT_PAR        3
#define LT_PAR_INI    2
#define LT_ATRAS      1
#endif
#define LT_FOLGA      2              // segmentos novos escondidos do player
#define LT_SEGS       96
#define LT_OCIOSO_MS  6000u          // sem leitor por isto: para de baixar
#define LT_SEG_TETO   (64u << 20)
#define LT_TENTATIVAS 4
#define LT_FALHAS     6              // playlist, antes da primeira

typedef struct LtSeg {
  int refs; unsigned id; char *url; double dur;
  unsigned char *b; size_t n, cap;
  int pego, fim, erro, quer;          // quer: o player esta parado esperando este
} LtSeg;
typedef struct LtSessao {
  int refs; unsigned num;
  char fonte[NV_MEDIA_URL_MAX], cabs[512];
  pthread_mutex_t trava; pthread_cond_t sinal;
  LtSeg *segs[LT_SEGS]; int nSegs;
  char *txt; size_t txtN;            // playlist entregue
  char chaves[8][NV_MEDIA_URL_MAX]; int nChaves;
  unsigned proxId;
  int avisou, parar, falhou, direto, leitores, par, parBom, recusas;
  int teto, prova, juntos, recebendo, naFila; // prova: 0 = limite conhecido, 1 = falta testar, 2 = testando com duas
  unsigned long long chave;
  int folga;                          // centesimos, media movel
  uint64_t uso, inicio;
} LtSessao;

static pthread_mutex_t global = PTHREAD_MUTEX_INITIALIZER;
static LtSessao *atual;
static unsigned contador;
static int ouvir = -1, porta;
static char cabsProx[512];
static uint64_t vivoEm;              // ultimo quadro com o video aberto
void liveturbo_vivo(void) { __atomic_store_n(&vivoEm, nv_ticks64(), __ATOMIC_RELAXED); }

// --- limite do provedor ---------------------------------------------------------
// Quantas conexoes cada provedor aceitou, para testar uma vez e nao a cada canal.
// Uma linha por provedor: chave, conexoes, quando. Sem endereco nem conta.
#define LT_LIM_ARQ "turbo-limites.txt"
#define LT_LIM_N   48
static pthread_mutex_t limTrava = PTHREAD_MUTEX_INITIALIZER;
static int limiteLer(unsigned long long chave) {      // 0 = ainda nao testado (ou velho demais)
  char *t; int achou = 0;
  pthread_mutex_lock(&limTrava);
  t = dados_ler(LT_LIM_ARQ);
  for (char *l = t; l && *l;) {
    unsigned long long k; int n; long long q; char *f = strchr(l, '\n');
    if (sscanf(l, "%llx %d %lld", &k, &n, &q) == 3 && k == chave) {
      long long idade = (long long)time(NULL) - q;    // o plano da pessoa pode mudar: o "nao" vence antes
      if (n >= 1 && idade >= 0 && idade < (n >= 5 ? 30 : 7) * 86400LL) achou = n;
    }
    l = f ? f + 1 : NULL;
  }
  free(t);
  pthread_mutex_unlock(&limTrava);
  return achou;
}
static void limiteGravar(unsigned long long chave, int n) {
  char novo[LT_LIM_N * 48], *t; size_t w; int linhas = 1;
  pthread_mutex_lock(&limTrava);
  t = dados_ler(LT_LIM_ARQ);
  w = (size_t)snprintf(novo, sizeof novo, "%llx %d %lld\n", chave, n, (long long)time(NULL));
  for (char *l = t; l && *l && linhas < LT_LIM_N;) {
    unsigned long long k; char *f = strchr(l, '\n'); size_t c = f ? (size_t)(f - l) : strlen(l);
    if (c && c < 47 && sscanf(l, "%llx", &k) == 1 && k != chave && w + c + 2 < sizeof novo) { memcpy(novo + w, l, c); w += c; novo[w++] = '\n'; linhas++; }
    l = f ? f + 1 : NULL;
  }
  novo[w] = 0;
  dados_gravar(LT_LIM_ARQ, novo);
  free(t);
  pthread_mutex_unlock(&limTrava);
}
static int recusou(int st) { return st == 403 || st == 429 || st == 458 || st == 509; }   // o 503 pode ser so queda

#define VIVA(s) (!__atomic_load_n(&(s)->parar, __ATOMIC_ACQUIRE))

static void segSoltar(LtSeg *g) {     // com a trava da sessao
  if (--g->refs > 0) return;
  free(g->url); free(g->b); free(g);
}
static void sessaoSoltar(LtSessao *s) {
  int fim;
  pthread_mutex_lock(&s->trava);
  fim = --s->refs == 0;
  pthread_mutex_unlock(&s->trava);
  if (!fim) return;
  for (int i = 0; i < s->nSegs; i++) segSoltar(s->segs[i]);
  free(s->txt);
  pthread_cond_destroy(&s->sinal); pthread_mutex_destroy(&s->trava);
  free(s);
}
static void sessaoParar(LtSessao *s) {
  __atomic_store_n(&s->parar, 1, __ATOMIC_RELEASE);
  pthread_mutex_lock(&s->trava); pthread_cond_broadcast(&s->sinal); pthread_mutex_unlock(&s->trava);
}
static void esperar(LtSessao *s, unsigned ms) {   // com a trava
  struct timespec t;
#ifdef _WIN32
  timespec_get(&t, TIME_UTC);
#else
  clock_gettime(CLOCK_REALTIME, &t);   // timespec_get falta no Android antigo e no webOS
#endif
  t.tv_sec += ms / 1000; t.tv_nsec += (long)(ms % 1000) * 1000000L;
  if (t.tv_nsec >= 1000000000L) { t.tv_nsec -= 1000000000L; t.tv_sec++; }
  pthread_cond_timedwait(&s->sinal, &s->trava, &t);
}
static const char *const *cabVetor(char *copia, const char **v) {
  char *ctx = NULL; int k = 0;
  for (char *l = strtok_r(copia, "\r\n", &ctx); l && k < 15; l = strtok_r(NULL, "\r\n", &ctx)) if (strchr(l, ':')) v[k++] = l;
  v[k] = NULL;
  return k ? v : NULL;
}
static void juntar(const char *base, const char *rel, char *d, size_t n) {
  const char *h = strstr(base, "://"), *raiz = h ? strchr(h + 3, '/') : NULL;
  if (!strncasecmp(rel, "http://", 7) || !strncasecmp(rel, "https://", 8)) { snprintf(d, n, "%s", rel); return; }
  if (rel[0] == '/' && rel[1] == '/') { snprintf(d, n, "%.*s:%s", h ? (int)(h - base) : 4, base, rel); return; }
  if (rel[0] == '/') { snprintf(d, n, "%.*s%s", raiz ? (int)(raiz - base) : (int)strlen(base), base, rel); return; }
  // Relativa: a pasta da base, resolvendo "./" e "../" sem passar da raiz.
  size_t lim = strcspn(base, "?#"), r = raiz ? (size_t)(raiz - base) : lim, p = lim;
  while (p > r && base[p - 1] != '/') p--;
  while (rel[0] == '.') {
    if (rel[1] == '/') rel += 2;
    else if (rel[1] == '.' && rel[2] == '/') { rel += 3; if (p > r + 1) { p--; while (p > r + 1 && base[p - 1] != '/') p--; } }
    else break;
  }
  snprintf(d, n, "%.*s%s%s", (int)p, base, p && base[p - 1] == '/' ? "" : "/", rel);
}

// --- playlist -----------------------------------------------------------------
typedef struct { char *p; size_t n, cap; } Texto;
static void por(Texto *t, const char *s, size_t k) {
  if (t->n + k + 1 > t->cap) { size_t c = (t->n + k + 1) * 2; char *q = realloc(t->p, c); if (!q) return; t->p = q; t->cap = c; }
  memcpy(t->p + t->n, s, k); t->n += k; t->p[t->n] = 0;
}
static int temSeg(LtSessao *s, const char *url) {
  for (int i = s->nSegs - 1; i >= 0; i--) if (!strcmp(s->segs[i]->url, url)) return i;
  return -1;
}
static int chaveId(LtSessao *s, const char *url) {
  for (int i = 0; i < s->nChaves; i++) if (!strcmp(s->chaves[i], url)) return i;
  // O player ainda pode pedir qualquer índice já publicado nesta sessão.
  if (s->nChaves == (int)(sizeof s->chaves / sizeof s->chaves[0])) return -1;
  snprintf(s->chaves[s->nChaves], sizeof s->chaves[0], "%s", url);
  return s->nChaves++;
}
// Escolhe a variante da mestre: a altura pedida nos Ajustes, senao a maior banda.
static int mestre(const char *x, const char *base, char *d, size_t n) {
  int alvo = nv_res_opcao_altura(ajustes_livetv_resolucao()), melhorDif = 1 << 30, prox = 0, alt = 0, achou = 0;
  long banda = 0, melhor = -1;
  for (const char *p = x; *p;) {
    size_t k = strcspn(p, "\r\n"); char l[NV_MEDIA_URL_MAX];
    snprintf(l, sizeof l, "%.*s", (int)(k < sizeof l ? k : sizeof l - 1), p);
    if (!strncmp(l, "#EXT-X-STREAM-INF", 17)) {
      const char *r = strstr(l, "RESOLUTION="), *b = strstr(l, "BANDWIDTH="); int w;
      alt = 0; if (r) sscanf(r + 11, "%dx%d", &w, &alt);
      banda = b ? atol(b + 10) : 0; prox = 1;
    } else if (prox && l[0] && l[0] != '#') {
      int dif = alvo ? abs(alt - alvo) : 0; prox = 0;
      if (dif < melhorDif || (dif == melhorDif && banda > melhor)) { melhorDif = dif; melhor = banda; juntar(base, l, d, n); achou = 1; }
    }
    p += k; while (*p == '\r' || *p == '\n') p++;
  }
  return achou;
}
// Reescreve a playlist de midia. Com a trava. Devolve quantos segmentos novos; -1 = o turbo nao trata.
static int midia(LtSessao *s, const char *x, const char *base, int *alvo) {
  int total = 0, i = 0, novos = 0, esconder, primeira = !s->txt, visivel;
  double dur = 0;
  Texto t = {0}, junto = {0};         // `junto`: as linhas que pertencem ao proximo segmento
  *alvo = 4;
  if (strstr(x, "#EXT-X-PART") || strstr(x, "#EXT-X-BYTERANGE") || strstr(x, "BYTERANGE=")) return -1;
  for (const char *p = x; *p;) { size_t k = strcspn(p, "\r\n"); if (k && *p != '#') total++; p += k; while (*p == '\r' || *p == '\n') p++; }
  // Não anunciar segmentos que a própria montagem da lista descartaria.
  if (total > LT_SEGS) return -1;
  if (!total) return 0;
  esconder = strstr(x, "#EXT-X-ENDLIST") ? 0 : liveturbo_esconder_regra(total, LT_FOLGA);
  visivel = total - esconder;
  for (const char *p = x; *p;) {
    size_t k = strcspn(p, "\r\n"); char l[NV_MEDIA_URL_MAX], u[NV_MEDIA_URL_MAX], o[NV_MEDIA_URL_MAX + 64]; const char *uri;
    snprintf(l, sizeof l, "%.*s", (int)(k < sizeof l ? k : sizeof l - 1), p);
    if (!strncmp(l, "#EXT-X-TARGETDURATION:", 22)) *alvo = atoi(l + 22);
    if (l[0] && l[0] != '#') {
      int j; juntar(base, l, u, sizeof u); j = temSeg(s, u);
      if (j < 0) {
        LtSeg *g = calloc(1, sizeof *g);
        if (g && (g->url = strdup(u))) {
          if (s->nSegs == LT_SEGS) { segSoltar(s->segs[0]); memmove(s->segs, s->segs + 1, sizeof *s->segs * (LT_SEGS - 1)); s->nSegs--; }
          g->refs = 1; g->id = ++s->proxId; g->dur = dur > 0 ? dur : *alvo;
          // Na abertura so interessam os que o player vai pedir (3 antes do fim visivel) e os escondidos.
          if (primeira && i < visivel - 3) g->pego = -1;
          else novos++;
          s->segs[j = s->nSegs++] = g;
        } else free(g);
      } else if (j < s->nSegs - 1) {
        // Mantenha os segmentos desta lista no fim da fila, inclusive se
        // a janela encolheu. Só os anteriores podem sair pela frente.
        LtSeg *g = s->segs[j];
        memmove(s->segs + j, s->segs + j + 1, (size_t)(s->nSegs - j - 1) * sizeof *s->segs);
        j = s->nSegs - 1;
        s->segs[j] = g;
      }
      if (j >= 0 && i < visivel) { snprintf(o, sizeof o, "/s%u-%u.ts\n", s->num, s->segs[j]->id); por(&t, junto.p ? junto.p : "", junto.n); por(&t, o, strlen(o)); }
      junto.n = 0; i++; dur = 0;
    } else if (l[0]) {
      int doSeg = !strncmp(l, "#EXTINF", 7) || !strncmp(l, "#EXT-X-DISCONTINUITY", 20) || !strncmp(l, "#EXT-X-PROGRAM-DATE", 19) ||
                  !strncmp(l, "#EXT-X-KEY", 10) || !strncmp(l, "#EXT-X-MAP", 10) || !strncmp(l, "#EXT-X-GAP", 10);
      if (!strncmp(l, "#EXT-X-DISCONTINUITY-SEQUENCE", 29)) doSeg = 0;
      if (!strncmp(l, "#EXTINF:", 8)) dur = atof(l + 8);
      uri = strstr(l, "URI=\"");
      if (uri) {
        char r[NV_MEDIA_URL_MAX]; size_t z = strcspn(uri + 5, "\"");
        snprintf(r, sizeof r, "%.*s", (int)z, uri + 5); juntar(base, r, u, sizeof u);
        int id = chaveId(s, u);
        if (id < 0) {
          free(junto.p);
          free(t.p);
          return -1;
        }
        snprintf(o, sizeof o, "%.*s/k%u-%d%s\n", (int)(uri + 5 - l), l, s->num, id, uri + 5 + z);
      } else snprintf(o, sizeof o, "%s\n", l);
      // EXT-X-START conta do fim da playlist inteira; com o fim escondido ele nao vale mais.
      if (strncmp(l, "#EXT-X-START", 12)) por(doSeg ? &junto : &t, o, strlen(o));
    }
    p += k; while (*p == '\r' || *p == '\n') p++;
  }
  if (strstr(x, "#EXT-X-ENDLIST") && junto.n) por(&t, junto.p, junto.n);
  free(junto.p);
  if (t.p) { free(s->txt); s->txt = t.p; s->txtN = t.n; }
  // Memoria: fica o que a playlist ainda lista e mais LT_ATRAS para tras.
  while (s->nSegs > total + LT_ATRAS && s->segs[0]->refs == 1 && (s->segs[0]->fim || s->segs[0]->pego < 0)) {
    segSoltar(s->segs[0]); memmove(s->segs, s->segs + 1, sizeof *s->segs * (size_t)(s->nSegs - 1)); s->nSegs--;
  }
  return novos;
}
static void *fioPlaylist(void *u) {
  LtSessao *s = u;
  char url[NV_MEDIA_URL_MAX]; int falhas = 0, alvo = 4;
  snprintf(url, sizeof url, "%s", s->fonte);
  while (VIVA(s)) {
    char copia[512]; const char *v[16]; RedePedido p = {0}; RedeResposta r = {0};
    int ok, novos = 0; unsigned dorme;
    pthread_mutex_lock(&s->trava);
    ok = !s->leitores && nv_ticks64() - s->uso > LT_OCIOSO_MS && nv_ticks64() - __atomic_load_n(&vivoEm, __ATOMIC_RELAXED) > LT_OCIOSO_MS;
    pthread_mutex_unlock(&s->trava);
    if (ok) { printf("[turbo] sem leitor: encerrada\n"); fflush(stdout); break; }
    snprintf(copia, sizeof copia, "%s", s->cabs);
    p.url = url; p.cabecalhos = cabVetor(copia, v); p.prazo_ms = 15000; p.max_bytes = 1u << 20; p.seguir = 1;
    rede_pedir(&p, &r);
    ok = r.status == 200 && r.corpo && !strncmp(r.corpo, "#EXTM3U", 7);
    if (ok && strstr(r.corpo, "#EXT-X-STREAM-INF")) {
      const char *a = strstr(r.corpo, "TYPE=AUDIO"); char prox[NV_MEDIA_URL_MAX];
      if (a && strstr(a, "URI=\"")) novos = -1;       // audio em playlist separada: direto
      else if (mestre(r.corpo, r.final[0] ? r.final : url, prox, sizeof prox)) { snprintf(url, sizeof url, "%s", prox); rede_resposta_limpar(&r); continue; }
      else ok = 0;
    }
    if (ok) {
      pthread_mutex_lock(&s->trava);
      if (novos >= 0) novos = midia(s, r.corpo, r.final[0] ? r.final : url, &alvo);
      if (novos < 0) s->direto = 1;
      else if (!s->avisou && s->txt) { s->avisou = 1;
        printf("[turbo] playlist em %u ms, alvo %d s, %d segmentos\n", (unsigned)(nv_ticks64() - s->inicio), alvo, s->nSegs); }
      ok = s->txt || s->direto;
      pthread_cond_broadcast(&s->sinal);
      pthread_mutex_unlock(&s->trava);
      fflush(stdout);
    } else if (r.status == 200 && r.n_corpo > 0 && r.corpo && (unsigned char)r.corpo[0] == 0x47) {
      pthread_mutex_lock(&s->trava); s->direto = 1; pthread_cond_broadcast(&s->sinal); pthread_mutex_unlock(&s->trava);
      rede_resposta_limpar(&r); break;                // TS continuo
    }
    if (!ok) {
      falhas++; anotarPausa(r.status);
      printf("[turbo] playlist falhou %d (HTTP %d, %u B)\n", falhas, r.status, (unsigned)r.n_corpo); fflush(stdout);
    } else {
      // A playlist tambem tinha caido: era o servidor fora do ar, nao recusa por
      // excesso. Volta ao que funcionava, sem subir de um em um travando.
      if (falhas && !atomic_load(&pausaPedida)) {
        pthread_mutex_lock(&s->trava);
        if (!s->prova && s->parBom > s->par && s->parBom <= s->teto) { s->par = s->parBom; s->recusas = 0; pthread_cond_broadcast(&s->sinal);
          printf("[turbo] servidor voltou: %d ao mesmo tempo\n", s->par); fflush(stdout); }
        pthread_mutex_unlock(&s->trava);
      }
      falhas = 0;
    }
    rede_resposta_limpar(&r);
    if (s->direto) break;
    pthread_mutex_lock(&s->trava);
    if (falhas >= LT_FALHAS && !s->txt) { s->falhou = 1; pthread_cond_broadcast(&s->sinal); pthread_mutex_unlock(&s->trava); break; }
    // RFC 8216: um alvo depois de playlist nova, meio alvo depois de repetida.
    dorme = falhas ? (falhas < 5 ? 400u * (unsigned)falhas : 2000u) : (unsigned)(alvo > 0 ? alvo : 4) * (novos ? 800u : 400u);
    if (dorme < 400) dorme = 400;
    for (uint64_t ate = nv_ticks64() + dorme; VIVA(s) && nv_ticks64() < ate;) esperar(s, (unsigned)(ate - nv_ticks64()) + 1);
    pthread_mutex_unlock(&s->trava);
  }
  if (!s->direto) sessaoParar(s);
  sessaoSoltar(s);
  return NULL;
}

// --- segmentos ----------------------------------------------------------------
typedef struct { LtSessao *s; LtSeg *g; size_t lido, tinha; int conta, junto; } LtCb;
static int chegou(const char *d, size_t n, void *u) {
  LtCb *c = u; LtSeg *g = c->g; size_t pula, ini = c->lido;
  if (!VIVA(c->s)) return 0;
  if (!c->conta) {                                    // esta conexao foi aceita
    pthread_mutex_lock(&c->s->trava); c->conta = 1; c->junto = ++c->s->recebendo > 1; pthread_mutex_unlock(&c->s->trava);
  }
  c->lido += n;
  if (c->lido <= c->tinha) return 1;                  // retomada: o player ja recebeu isto
  pula = c->tinha > ini ? c->tinha - ini : 0;
  pthread_mutex_lock(&c->s->trava);
  if (g->n + n - pula > g->cap) {
    size_t cap = g->cap ? g->cap * 2 : 1u << 20; unsigned char *q;
    while (cap < g->n + n) cap *= 2;
    q = cap <= LT_SEG_TETO ? realloc(g->b, cap) : NULL;
    if (!q) { pthread_mutex_unlock(&c->s->trava); return 0; }
    g->b = q; g->cap = cap;
  }
  memcpy(g->b + g->n, d + pula, n - pula); g->n += n - pula;
  // A primeira conexao ja entrega: hora de ver se o provedor aceita outra.
  if (c->s->prova == 1 && g->n > 65536) { c->s->prova = 2; c->s->par = 2; }
  pthread_cond_broadcast(&c->s->sinal);
  pthread_mutex_unlock(&c->s->trava);
  return 1;
}
// `g` ja vem com uma referencia de quem chama.
static void baixar(LtSessao *s, LtSeg *g) {
  uint64_t t0 = nv_ticks64(); int ok = 0, st = 0, junto = 0, sozinho = 0, limite = 0, filas = 0;
  for (int vez = 0; vez < LT_TENTATIVAS && VIVA(s) && !ok; vez++) {
    char copia[512]; const char *v[16]; LtCb c = { s, g, 0, 0, 0, 0 }; long long bytes = 0;
    pthread_mutex_lock(&s->trava); c.tinha = g->n; pthread_mutex_unlock(&s->trava);
    snprintf(copia, sizeof copia, "%s", s->cabs);
    st = 0;
    ok = rede_baixar_fluxo(g->url, 60, cabVetor(copia, v), chegou, &c, LT_SEG_TETO, &st, &bytes) && c.lido > 0;
    pthread_mutex_lock(&s->trava);
    if (c.conta) { s->recebendo--; junto = c.junto; pthread_cond_broadcast(&s->sinal); }
    pthread_mutex_unlock(&s->trava);
    if (ok || !VIVA(s)) break;
    pthread_mutex_lock(&s->trava);
    // RECUSADO (ou cortado) COM OUTRA CONEXAO ENTREGANDO: nao e o pedaco, e a vaga.
    // Espera uma abrir e pede de novo, sem gastar tentativa.
    if (s->recebendo > 0 && filas < 6 && (recusou(st) || st == 503 || (st == 200 && s->prova == 2))) {
      int cabem = s->recebendo; uint64_t ate = nv_ticks64() + 30000;
      vez--;
      // O provedor leva um instante para soltar a vaga de quem acabou: antes de
      // concluir qualquer coisa, uma segunda chance.
      if (!filas++) {
        ate = nv_ticks64() + 1200;
        while (VIVA(s) && nv_ticks64() < ate) esperar(s, 400);
        pthread_mutex_unlock(&s->trava);
        continue;
      }
      if (s->par > cabem) { s->par = cabem; printf("[turbo] provedor recusou (HTTP %d): %d ao mesmo tempo\n", st, cabem); fflush(stdout); }
      // No teste, fica sozinho de proposito: se o MESMO pedaco vier, o limite e uma.
      if (s->prova == 2) { sozinho = 1; cabem = 1; }
      else if (!s->prova && recusou(st)) { s->teto = cabem; limite = cabem > 2 ? cabem : 2; }
      s->naFila++;                                    // ninguem comeca outro na frente deste
      while (VIVA(s) && s->recebendo >= cabem && nv_ticks64() < ate) esperar(s, 500);
      s->naFila--;
      pthread_mutex_unlock(&s->trava);
      continue;
    }
    anotarPausa(st);
    if (recusou(st) || st == 503) {
      int era = s->par; s->recusas++;
      s->par = liveturbo_paralelos_regra(s->par, LT_PAR, 0, s->recusas);
      if (s->par != era) { s->recusas = 0; printf("[turbo] provedor recusou (HTTP %d): %d ao mesmo tempo\n", st, s->par); fflush(stdout); }
    }
    esperar(s, 300u * (unsigned)(vez + 1));
    pthread_mutex_unlock(&s->trava);
  }
  pthread_mutex_lock(&s->trava);
  g->fim = 1; g->erro = !ok;
  if (s->prova == 2) {
    if (ok && sozinho) {
      s->prova = 0; s->par = s->teto = limite = 1;
      printf("[turbo] teste: o provedor aceita uma conexao so\n");
    } else if (sozinho) s->prova = 1;                 // nem sozinho veio: queda, testa depois
    else if (ok && junto && ++s->juntos == 2) {
      s->prova = 0; limite = s->teto = LT_PAR; s->par = LT_PAR_INI;
      printf("[turbo] teste: o provedor aceita conexoes ao mesmo tempo\n");
    }
  }
  if (ok) {
    unsigned ms = (unsigned)(nv_ticks64() - t0); int f, era = s->par;
    if (!ms) ms = 1;
    // Uma conexao sozinha, vezes quantas andam juntas: a folga da sessao.
    f = (int)(g->dur * 100000.0 / ms) * s->par;
    s->folga = s->folga ? (s->folga * 3 + f) / 4 : f;
    if (!s->prova) s->par = liveturbo_paralelos_regra(s->par, s->teto, s->folga, 0);
    s->parBom = s->par;
    if (g->id <= 6 || g->id % 20 == 0 || s->par != era)
      printf("[turbo] seg %u: %.1f s em %u ms, %.1f Mbps, folga %d%%, %d ao mesmo tempo\n", g->id, g->dur, ms,
             (double)g->n * 8 / 1000.0 / ms, s->folga, s->par);
  } else if (VIVA(s)) printf("[turbo] seg %u perdido (HTTP %d)\n", g->id, st);
  fflush(stdout);
  segSoltar(g);
  pthread_cond_broadcast(&s->sinal);
  pthread_mutex_unlock(&s->trava);
  if (limite) limiteGravar(s->chave, limite == LT_PAR ? 5 : limite);
}
typedef struct { LtSessao *s; int n; LtSeg *g; } LtFio;
static void *fioBaixar(void *u) {
  LtFio a = *(LtFio *)u; LtSessao *s = a.s;
  free(u);
  if (a.g) { baixar(s, a.g); sessaoSoltar(s); return NULL; }   // pedido avulso do player
  while (VIVA(s)) {
    LtSeg *g = NULL;
    pthread_mutex_lock(&s->trava);
    if (a.n < s->par && !s->naFila) {
      for (int i = 0; i < s->nSegs; i++) {
        LtSeg *seg = s->segs[i];
        // Em modo direto, só atender pedidos pendentes da lista anterior.
        if (seg->pego || (s->direto && !seg->quer)) continue;
        if (!g || (seg->quer && !g->quer)) g = seg;
      }
    }
    if (g) { g->pego = 1; g->refs++; } else esperar(s, 500);
    pthread_mutex_unlock(&s->trava);
    if (g) baixar(s, g);
  }
  sessaoSoltar(s);
  return NULL;
}
static int lancar(void *(*f)(void *), void *a) {
  pthread_t t;
  if (pthread_create(&t, NULL, f, a)) return 0;
  pthread_detach(t);
  return 1;
}
static void segurarSessao(LtSessao *s) { pthread_mutex_lock(&s->trava); s->refs++; pthread_mutex_unlock(&s->trava); }

// --- servidor local -------------------------------------------------------------
static int enviar(int k, const void *b, size_t n) {
  const char *p = b;
  while (n) {
    int r = (int)send(k, p, n > 1 << 20 ? 1 << 20 : n, MSG_NOSIGNAL);
    if (r <= 0) return 0;
    p += r; n -= (size_t)r;
  }
  return 1;
}
static void responder(int k, const char *cod, const char *tipo, const void *b, size_t n) {
  char h[256];
  snprintf(h, sizeof h, "HTTP/1.1 %s\r\nContent-Type: %s\r\nContent-Length: %u\r\nCache-Control: no-store\r\nConnection: close\r\n\r\n", cod, tipo, (unsigned)n);
  if (enviar(k, h, strlen(h)) && n) enviar(k, b, n);
}
static void servirLista(LtSessao *s, int k) {
  char *x = NULL, h[NV_MEDIA_URL_MAX + 96]; size_t n = 0; int direto;
  uint64_t ate = nv_ticks64() + 40000;
  pthread_mutex_lock(&s->trava);
  while (!s->txt && !s->falhou && !s->direto && VIVA(s) && nv_ticks64() < ate) { s->uso = nv_ticks64(); esperar(s, 500); }
  direto = s->direto;
  if (!direto && s->txt && (x = malloc(s->txtN))) memcpy(x, s->txt, n = s->txtN);
  pthread_mutex_unlock(&s->trava);
  if (direto) { snprintf(h, sizeof h, "HTTP/1.1 302 Found\r\nLocation: %s\r\nContent-Length: 0\r\nConnection: close\r\n\r\n", s->fonte); enviar(k, h, strlen(h)); }
  else if (x) responder(k, "200 OK", "application/vnd.apple.mpegurl", x, n);
  else responder(k, "502 Bad Gateway", "text/plain", "", 0);
  free(x);
}
static void servirSeg(LtSessao *s, int k, unsigned id) {
  static const char CAB[] = "HTTP/1.1 200 OK\r\nContent-Type: video/mp2t\r\nCache-Control: no-store\r\nConnection: close\r\n\r\n";
  LtSeg *g = NULL; size_t i = 0; int avulso = 0, ok, cab = 0; unsigned char *bloco = malloc(65536);
  pthread_mutex_lock(&s->trava);
  for (int j = 0; j < s->nSegs; j++) if (s->segs[j]->id == id) g = s->segs[j];
  if (g) { g->refs++; 
    // Ainda nao comecou: na frente da fila. Fora dela so com vaga sobrando, senao o
    // pedido do player passaria do limite do provedor e derrubaria os outros.
    if (g->pego <= 0) {
      if (s->recebendo < s->par && !s->prova && !s->naFila) { g->pego = 1; avulso = 1; g->refs++; s->refs++; }
      else { g->pego = 0; g->quer = 1; pthread_cond_broadcast(&s->sinal); }
    } }
  pthread_mutex_unlock(&s->trava);
  if (avulso) {
    LtFio *a = malloc(sizeof *a);
    if (a) *a = (LtFio){ s, 0, g };
    if (!a || !lancar(fioBaixar, a)) { free(a); pthread_mutex_lock(&s->trava); g->fim = g->erro = 1; segSoltar(g); s->refs--; pthread_mutex_unlock(&s->trava); }
  }
  if (!g || !bloco) { responder(k, "404 Not Found", "text/plain", "", 0); free(bloco); if (g) { pthread_mutex_lock(&s->trava); segSoltar(g); pthread_mutex_unlock(&s->trava); } return; }
  for (ok = 1; ok;) {
    size_t n; int fim, erro;
    pthread_mutex_lock(&s->trava);
    while (g->n == i && !g->fim && VIVA(s)) esperar(s, 1000);
    n = g->n - i; if (n > 65536) n = 65536;
    if (n) memcpy(bloco, g->b + i, n);
    fim = g->fim || !VIVA(s); erro = g->erro;
    pthread_mutex_unlock(&s->trava);
    if (!n && fim) { if (!cab) responder(k, erro ? "502 Bad Gateway" : "200 OK", "video/mp2t", "", 0); break; }
    if (!cab) { ok = enviar(k, CAB, sizeof CAB - 1); cab = 1; }
    if (ok) ok = enviar(k, bloco, n);
    i += n;
  }
  free(bloco);
  pthread_mutex_lock(&s->trava); segSoltar(g); pthread_mutex_unlock(&s->trava);
}
static void servirChave(LtSessao *s, int k, unsigned i) {
  char url[NV_MEDIA_URL_MAX] = "", copia[512]; const char *v[16]; RedePedido p = {0}; RedeResposta r = {0};
  pthread_mutex_lock(&s->trava); if (i < (unsigned)s->nChaves) snprintf(url, sizeof url, "%s", s->chaves[i]); pthread_mutex_unlock(&s->trava);
  snprintf(copia, sizeof copia, "%s", s->cabs);
  p.url = url; p.cabecalhos = cabVetor(copia, v); p.prazo_ms = 15000; p.max_bytes = 4u << 20; p.seguir = 1;
  if (url[0]) rede_pedir(&p, &r);
  if (r.status == 200 && r.corpo) responder(k, "200 OK", "application/octet-stream", r.corpo, r.n_corpo);
  else responder(k, "502 Bad Gateway", "text/plain", "", 0);
  rede_resposta_limpar(&r);
}
static void *atender(void *u) {
  int k = (int)(intptr_t)u, n = 0; char b[4096], tipo = 0; unsigned num = 0, id = 0; LtSessao *s = NULL;
  while (n < (int)sizeof b - 1) {
    int r = (int)recv(k, b + n, sizeof b - 1 - (size_t)n, 0);
    if (r <= 0) break;
    n += r; b[n] = 0;
    if (strstr(b, "\r\n\r\n")) break;
  }
  b[n] = 0;
  if (sscanf(b, "GET /%c%u-%u", &tipo, &num, &id) >= 2) {
    pthread_mutex_lock(&global);
    if (atual && atual->num == num) { s = atual; segurarSessao(s); }
    pthread_mutex_unlock(&global);
  }
  if (!s) responder(k, "404 Not Found", "text/plain", "", 0);
  else {
    pthread_mutex_lock(&s->trava); s->leitores++; pthread_mutex_unlock(&s->trava);
    if (tipo == 'c') servirLista(s, k);
    else if (tipo == 's') servirSeg(s, k, id);
    else if (tipo == 'k') servirChave(s, k, id);
    else responder(k, "404 Not Found", "text/plain", "", 0);
    pthread_mutex_lock(&s->trava); s->leitores--; s->uso = nv_ticks64(); pthread_mutex_unlock(&s->trava);
    sessaoSoltar(s);
  }
  shutdown(k, SHUT_RDWR); close(k);
  return NULL;
}
static void *fioOuvir(void *u) {
  (void)u;
  for (;;) {
    int k = (int)accept(ouvir, NULL, NULL);
    if (k < 0) { usleep(100 * 1000); continue; }
#ifdef SO_NOSIGPIPE
    { int um = 1; setsockopt(k, SOL_SOCKET, SO_NOSIGPIPE, &um, sizeof um); }
#endif
    if (!lancar(atender, (void *)(intptr_t)k)) close(k);
  }
  return NULL;
}
static int subir(void) {              // com a trava global
  struct sockaddr_in a; socklen_t al = sizeof a;
  if (ouvir >= 0) return 1;
#ifdef _WIN32
  { WSADATA w; if (WSAStartup(MAKEWORD(2, 2), &w)) return 0; }
#else
  signal(SIGPIPE, SIG_IGN);
#endif
  ouvir = (int)socket(AF_INET, SOCK_STREAM, 0);
  if (ouvir < 0) return 0;
  memset(&a, 0, sizeof a);
  a.sin_family = AF_INET; a.sin_addr.s_addr = htonl(INADDR_LOOPBACK); a.sin_port = 0;
  if (bind(ouvir, (struct sockaddr *)&a, sizeof a) || listen(ouvir, 16) || getsockname(ouvir, (struct sockaddr *)&a, &al) ||
      (porta = ntohs(a.sin_port), !lancar(fioOuvir, NULL))) { close(ouvir); ouvir = -1; return 0; }
  printf("[turbo] ouvindo em 127.0.0.1:%d\n", porta); fflush(stdout);
  return 1;
}

#ifdef NV_DESKTOP_MPV
int liveturbo_disponivel(void) { static int v = -1; if (v < 0) v = !getenv("NUVIO_SEM_TURBO"); return v; }   // a variavel so serve para comparar
#else
int liveturbo_disponivel(void) { return ajustes_livetv_turbo(); }
#endif
void liveturbo_definir_cabecalhos(const char *c) {
  pthread_mutex_lock(&global); snprintf(cabsProx, sizeof cabsProx, "%s", c ? c : ""); pthread_mutex_unlock(&global);
}
void liveturbo_parar(void) {
  LtSessao *s;
  pthread_mutex_lock(&global); s = atual; atual = NULL; pthread_mutex_unlock(&global);
  if (s) { sessaoParar(s); sessaoSoltar(s); }
}
int liveturbo_folga(void) {
  int f = 0;
  pthread_mutex_lock(&global);
  if (atual) { pthread_mutex_lock(&atual->trava); f = atual->folga; pthread_mutex_unlock(&atual->trava); }
  pthread_mutex_unlock(&global);
  return f;
}
const char *liveturbo_resolver(const char *fonte, char *buf, size_t n) {
  LtSessao *s; size_t cam;
  liveturbo_parar(); atomic_store(&pausaPedida, 0);
  if (!fonte || (strncasecmp(fonte, "http://", 7) && strncasecmp(fonte, "https://", 8)) || strlen(fonte) >= NV_MEDIA_URL_MAX) return fonte;
  cam = strcspn(fonte, "?#");
  if (cam < 5 || strncasecmp(fonte + cam - 5, ".m3u8", 5)) return fonte;
  { unsigned long long chave = liveturbo_chave(fonte); int lim = limiteLer(chave);
    if (lim == 1) { printf("[turbo] provedor de uma conexao so: canal direto\n"); fflush(stdout); return fonte; }
    if (!(s = calloc(1, sizeof *s))) return fonte;
    s->chave = chave; s->teto = !lim || lim > LT_PAR ? LT_PAR : lim; s->prova = !lim; }
  pthread_mutex_init(&s->trava, NULL); pthread_cond_init(&s->sinal, NULL);
  s->refs = 1; s->par = s->prova ? 1 : s->teto < LT_PAR_INI ? s->teto : LT_PAR_INI; s->uso = s->inicio = nv_ticks64() ;
  snprintf(s->fonte, sizeof s->fonte, "%s", fonte);
  pthread_mutex_lock(&global);
  snprintf(s->cabs, sizeof s->cabs, "%s", cabsProx);
  s->num = ++contador;
  if (!subir()) { pthread_mutex_unlock(&global); sessaoSoltar(s); return fonte; }
  atual = s;
  pthread_mutex_unlock(&global);
  segurarSessao(s);
  if (!lancar(fioPlaylist, s)) { sessaoSoltar(s); liveturbo_parar(); return fonte; }
  for (int i = 0; i < LT_PAR; i++) {
    LtFio *a = malloc(sizeof *a);
    if (!a) break;
    *a = (LtFio){ s, i, NULL }; segurarSessao(s);
    if (!lancar(fioBaixar, a)) { free(a); sessaoSoltar(s); }
  }
  snprintf(buf, n, "http://127.0.0.1:%d/c%u-0.m3u8", porta, s->num);
  return buf;
}
typedef struct { char url[NV_MEDIA_URL_MAX], cabs[512]; } LtAquece;
static atomic_int aquecendo;
static void *fioAquecer(void *u) {
  LtAquece *a = u; const char *v[16]; RedePedido p = {0}; RedeResposta r = {0};
  p.url = a->url; p.cabecalhos = cabVetor(a->cabs, v); p.prazo_ms = 12000; p.max_bytes = 1u << 20; p.seguir = 1;
  rede_pedir(&p, &r); rede_resposta_limpar(&r);
  free(a); atomic_fetch_sub(&aquecendo, 1);
  return NULL;
}
void liveturbo_aquecer(const char *fonte, const char *cabs) {
  LtAquece *a; size_t cam = fonte ? strcspn(fonte, "?#") : 0;
  if (cam < 5 || strlen(fonte) >= NV_MEDIA_URL_MAX || strncasecmp(fonte + cam - 5, ".m3u8", 5) || atomic_load(&aquecendo) >= 2) return;
  if (limiteLer(liveturbo_chave(fonte)) == 1) return;
  if (!(a = calloc(1, sizeof *a))) return;
  snprintf(a->url, sizeof a->url, "%s", fonte); snprintf(a->cabs, sizeof a->cabs, "%s", cabs ? cabs : "");
  atomic_fetch_add(&aquecendo, 1);
  if (!lancar(fioAquecer, a)) { free(a); atomic_fetch_sub(&aquecendo, 1); }
}
int liveturbo_limite(const char *fonte) { return limiteLer(liveturbo_chave(fonte)); }
#endif
