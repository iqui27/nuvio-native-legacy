// PROXY DE TS DA LIVE TV. Ver proxyts.h para o porque.
#include "mediaurl.h"
#include "idioma.h"
#include "proxyts.h"
#include <string.h>

int proxyts_candidata(const char *url, int mp4) {
  const char *q;
  size_t n;
  if (!url || mp4) return 0;
  if (strncmp(url, "http://", 7) && strncmp(url, "https://", 8)) return 0;
  // A extensao do caminho, sem a query: ".../video.mp4?token=..." e arquivo.
  q = strchr(url, '?');
  n = q ? (size_t)(q - url) : strlen(url);
  if (n >= 4 && (!strncmp(url + n - 4, ".mp4", 4) || !strncmp(url + n - 4, ".mkv", 4))) return 0;
  return 1;
}

#if defined(__EMSCRIPTEN__) || defined(NV_ANDROID) || defined(_WIN32)
void proxyts_definir_cabecalhos(const char *c) { (void)c; }
int  proxyts_redirecionou(void) { return 0; }
int  proxyts_disponivel(void) { return 0; }
int  proxyts_url(const char *f, char *s, size_t n) { (void)f; (void)s; (void)n; return 0; }
void proxyts_parar(void) {}
int  proxyts_e_url(const char *u) { (void)u; return 0; }
void proxyts_definir_timeshift(const char *d) { (void)d; }
void proxyts_timeshift_encerrar(void) {}
void proxyts_timeshift_segurar(int s) { (void)s; }
int  proxyts_timeshift_janela_s(void) { return 0; }
int  proxyts_timeshift_url(int a, char *s, size_t n) { (void)a; (void)s; (void)n; return 0; }
const char *proxyts_resolver(const char *url, char *buf, size_t n) {
  (void)buf; (void)n;
  return url && !strncmp(url, PROXYTS_PREFIXO, 8) ? url + 8 : url;
}
#else

#include "rede.h"
#include "livetv_regras.h"
// Keep the network proxy independent of SDL headers.
extern int ajustes_livetv_resolucao(void);
#include <arpa/inet.h>
#include <errno.h>
#include <netinet/in.h>
#include <pthread.h>
#include <signal.h>
#include <stdatomic.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <time.h>
#include <unistd.h>

#ifndef MSG_NOSIGNAL
#define MSG_NOSIGNAL 0   // Mac: SO_NOSIGPIPE no socket
#endif

#define PX_SEG_MAX      64        // segmentos lidos de uma playlist
#define PX_SEG_TETO     (48L << 20)  // um segmento nunca passa disto
#define PX_PONTA        3         // comeca 3 segmentos antes do fim (como os players)
#define PX_SEM_NOVO_S   40        // sem segmento novo por isto: a fonte morreu
#define PX_FALHAS_MAX   6         // pedidos de playlist seguidos que falharam

static pthread_mutex_t trava = PTHREAD_MUTEX_INITIALIZER;
static int sockOuvir = -1, porta;
static char fonteAtual[NV_MEDIA_URL_MAX];
// Cabecalhos do addon: os pendentes (proxima sessao) e os da sessao em curso.
static char cabsPendentes[512], cabsAtual[512];
static atomic_uint sessaoAtual, sessaoRedirecionada;
// O download do segmento em curso, para a troca de canal cortar na hora (a
// conta de 1 tela recusaria o canal novo com o velho ainda baixando).
static volatile int *cancelarEmCurso;

// --- playlist -----------------------------------------------------------------
typedef struct {
  int  alvo;            // EXT-X-TARGETDURATION (s)
  long seq0;            // EXT-X-MEDIA-SEQUENCE
  int  n;
  char uri[PX_SEG_MAX][1024];
  int  mestre;          // e master playlist: uri[0] e a variante escolhida
  int  fim;             // EXT-X-ENDLIST
  // O que o proxy NAO converte (#283): segmento cifrado (EXT-X-KEY com METHOD
  // diferente de NONE) e segmento fMP4 (EXT-X-MAP). Os dois chegariam ao uMS
  // como lixo; o certo e encerrar e deixar o app tentar a fonte direto.
  int  cifrado, fmp4;
} PxLista;

// "Nome: valor" por linha -> vetor terminado em NULL para rede.h (ate 7).
static const char *const *pxVetor(char *copia, const char **v) {
  char *l, *ctx = NULL;
  int k = 0;
  for (l = strtok_r(copia, "\n", &ctx); l && k < 7; l = strtok_r(NULL, "\n", &ctx))
    if (*l) v[k++] = l;
  v[k] = NULL;
  return k ? v : NULL;
}

static void pxJuntar(const char *base, const char *rel, char *dst, size_t n) {
  size_t semQuery = strcspn(base, "?"), barra = 0, i;
  if (!strncmp(rel, "http://", 7) || !strncmp(rel, "https://", 8)) { snprintf(dst, n, "%s", rel); return; }
  if (rel[0] == '/') {
    const char *h = strstr(base, "://"), *b = h ? strchr(h + 3, '/') : NULL;
    snprintf(dst, n, "%.*s%s", b ? (int)(b - base) : (int)strlen(base), base, rel);
    return;
  }
  for (i = 0; i < semQuery; i++) if (base[i] == '/') barra = i;
  snprintf(dst, n, "%.*s/%s", (int)barra, base, rel);
}

// Parse a media/master playlist. Automatic uses the highest variant; an
// explicit resolution uses the nearest height. Re-read settings on each open.
static int pxLer(const char *texto, const char *base, PxLista *l) {
  const char *p = texto;
  int proximaEhVariante = 0, altura = 0, melhorAltura = -1;
  int alvo = nv_res_opcao_altura(ajustes_livetv_resolucao()), melhorDif = 1 << 30;
  long banda = 0, melhorBanda = -1;
  memset(l, 0, sizeof *l);
  l->alvo = 6;
  if (!texto || strncmp(texto, "#EXTM3U", 7)) return 0;
  while (p && *p) {
    size_t k = strcspn(p, "\r\n");
    char linha[1024];
    snprintf(linha, sizeof linha, "%.*s", (int)(k < sizeof linha ? k : sizeof linha - 1), p);
    if (!strncmp(linha, "#EXT-X-TARGETDURATION:", 22)) l->alvo = atoi(linha + 22);
    else if (!strncmp(linha, "#EXT-X-MEDIA-SEQUENCE:", 22)) l->seq0 = atol(linha + 22);
    else if (!strncmp(linha, "#EXT-X-ENDLIST", 14)) l->fim = 1;
    else if (!strncmp(linha, "#EXT-X-KEY:", 11) && !strstr(linha, "METHOD=NONE")) l->cifrado = 1;
    else if (!strncmp(linha, "#EXT-X-MAP:", 11)) l->fmp4 = 1;
    else if (!strncmp(linha, "#EXT-X-STREAM-INF", 17)) {
      const char *r = strstr(linha, "RESOLUTION="), *b = strstr(linha, "BANDWIDTH=");
      int largura;
      altura = 0; banda = b ? atol(b + 10) : 0;
      if (r) sscanf(r + 11, "%dx%d", &largura, &altura);
      proximaEhVariante = 1;
    }
    else if (linha[0] && linha[0] != '#') {
      if (proximaEhVariante) {
        int dif = abs(altura - alvo);
        if (!l->mestre || (alvo ? dif < melhorDif :
            altura > melhorAltura || (altura == melhorAltura && banda > melhorBanda))) {
          melhorAltura = altura; melhorBanda = banda; melhorDif = dif;
          l->mestre = 1; pxJuntar(base, linha, l->uri[0], sizeof l->uri[0]); l->n = 1;
        }
        proximaEhVariante = 0;
      } else if (!l->mestre && l->n < PX_SEG_MAX) {
        pxJuntar(base, linha, l->uri[l->n], sizeof l->uri[0]);
        l->n++;
      }
    }
    p += k;
    while (*p == '\r' || *p == '\n') p++;
  }
  if (l->alvo < 1) l->alvo = 1;
  if (l->alvo > 15) l->alvo = 15;
  return l->n > 0;
}

// --- MPEG-TS ------------------------------------------------------------------
// Guarda o PAT e o PMT do segmento (o ultimo visto) para repor no comeco de um
// segmento que nao comece por eles.
typedef struct { unsigned char pat[188], pmt[188]; int temPat, temPmt, pmtPid; } PxTabelas;

static int pxPid(const unsigned char *k) { return ((k[1] & 0x1F) << 8) | k[2]; }

static void pxColher(const unsigned char *b, long n, PxTabelas *t) {
  long i;
  for (i = 0; i + 188 <= n; i += 188) {
    const unsigned char *k = b + i;
    int pid;
    if (k[0] != 0x47) break;
    pid = pxPid(k);
    if (pid == 0 && (k[1] & 0x40)) {
      int af = (k[3] >> 4) & 3, off = 4 + (af == 3 ? 1 + k[4] : 0), p, sl, j;
      if (off >= 187) continue;
      p = off + 1 + k[off];
      if (p + 12 > 188 || k[p] != 0) continue;
      sl = ((k[p + 1] & 0x0F) << 8) | k[p + 2];
      for (j = p + 8; j + 4 <= p + 3 + sl - 4 && j + 4 <= 188; j += 4)
        if ((k[j] << 8 | k[j + 1]) != 0) { t->pmtPid = ((k[j + 2] & 0x1F) << 8) | k[j + 3]; break; }
      memcpy(t->pat, k, 188); t->temPat = 1;
    } else if (t->pmtPid && pid == t->pmtPid && (k[1] & 0x40)) {
      memcpy(t->pmt, k, 188); t->temPmt = 1;
    }
    if (t->temPat && t->temPmt && i > 188 * 64) break;
  }
}

// Onde comecam os pacotes alinhados (pode haver lixo antes); -1 = nao e TS.
static long pxInicio(const unsigned char *b, long n) {
  long i;
  for (i = 0; i < 188 && i + 376 < n; i++)
    if (b[i] == 0x47 && b[i + 188] == 0x47 && b[i + 376] == 0x47) return i;
  return -1;
}

// --- envio ----------------------------------------------------------------------
static int pxEnviar(int s, const void *b, size_t n) {
  const char *p = b;
  while (n) {
    ssize_t r = send(s, p, n, MSG_NOSIGNAL);
    if (r < 0 && errno == EINTR) continue;
    if (r <= 0) return 0;
    p += r; n -= (size_t)r;
  }
  return 1;
}

#include "timeshift_disco.h"
// TIMESHIFT LOCAL: a pasta onde a proxima ingestao HLS tambem grava ("" = nao
// grava). Protegida pela trava global.
static char tsDir[700];
// Ate quando a ingestao segue SEM leitor (pausa do player), em time().
static _Atomic long tsSegurarAte;
static int64_t pxAgoraMs(void) {
  struct timespec t;
  clock_gettime(CLOCK_MONOTONIC, &t);
  return (int64_t)t.tv_sec * 1000 + t.tv_nsec / 1000000;
}

typedef struct PxFluxo PxFluxo;
typedef struct PxConexao {
  int s; unsigned sessao; char fonte[NV_MEDIA_URL_MAX]; volatile int cancelar;
  PxFluxo *fluxo;
  struct PxConexao *proxima;
  uint64_t pos;
  int proteger;                    // cursor entregue, protegido por fluxo->trava
  int atrasS;                      // > 0: leitor do timeshift, serve do disco (&atras=N); -1: &atras=0, a ponta
} PxConexao;

// O uMS faz mais de um GET durante o mesmo load (sonda e leitura). Uma
// segunda conexao nao pode fechar a primeira: isso virava endOfStream depois
// de 10..20s na C4. Uma ingestao HLS alimenta todos os leitores locais.
#define PX_BUFFER ((16U << 20) / 188 * 188)
#define PX_BLOCO (188U * 256)
struct PxFluxo {
  pthread_mutex_t trava;
  pthread_cond_t chegou;
  unsigned char *buffer;
  uint64_t inicio, fim;
  uint64_t segmentos[64];
  unsigned nSegmentos;
  PxTabelas tabelas;
  unsigned refs;                    // protegido pela trava global
  int encerrado, leitores;
  PxConexao *clientes;
  time_t semLeitorDesde;
  char lista[4096];
  char cabs[512];                   // os do addon, para playlist e segmentos
  int tsContinuo;                   // 1 = fonte MPEG-TS continua retransmitida (#302), 0 = playlist HLS
  TsDisco *disco;                   // timeshift local; NULL = so o buffer em memoria
  PxConexao produtor;
};
static PxFluxo *fluxoAtual;
static uint64_t pxCursorInicio(const PxFluxo *f);

// "Voltar ao vivo" (&atras=0): o segmento mais novo do buffer, nao o mais
// antigo (que pode estar 16 MiB atras).
static uint64_t pxCursorRecente(const PxFluxo *f) {
  uint64_t ini = f->inicio;
  unsigned n = f->nSegmentos < 64 ? f->nSegmentos : 64, achou = 0;
  for (unsigned i = 0; i < n; i++)
    if (f->segmentos[i] >= f->inicio && f->segmentos[i] < f->fim && (!achou || f->segmentos[i] > ini)) {
      ini = f->segmentos[i]; achou = 1;
    }
  return achou ? ini : pxCursorInicio(f);
}

static void pxFluxoDestruir(PxFluxo *f) {
  pthread_cond_destroy(&f->chegou);
  pthread_mutex_destroy(&f->trava);
  tsd_fechar(f->disco);
  free(f->buffer); free(f);
}

static void pxFluxoSoltar(PxFluxo *f) {
  int destruir;
  pthread_mutex_lock(&trava);
  destruir = --f->refs == 0;
  pthread_mutex_unlock(&trava);
  if (destruir) pxFluxoDestruir(f);
}

// Chamado com trava global; produtor/leitores conservam suas referencias.
static void pxFluxoParar(void) {
  PxFluxo *f = fluxoAtual;
  if (!f) return;
  fluxoAtual = NULL;
  __atomic_store_n(&f->produtor.cancelar, 1, __ATOMIC_RELEASE);
  pthread_mutex_lock(&f->trava);
  f->encerrado = 1; pthread_cond_broadcast(&f->chegou);
  pthread_mutex_unlock(&f->trava);
  if (--f->refs == 0) pxFluxoDestruir(f);
}

static int pxViva(const PxConexao *c) {
  if (__atomic_load_n(&c->cancelar, __ATOMIC_ACQUIRE) || atomic_load(&sessaoAtual) != c->sessao) return 0;
  if (c->s < 0 && c->fluxo) {
    int ocioso;
    pthread_mutex_lock(&c->fluxo->trava);
    // Com timeshift a ingestao sobrevive a pausa (o player para de ler e a
    // conexao dele cai) enquanto o player pedir (proxyts_timeshift_segurar).
    ocioso = c->fluxo->semLeitorDesde && time(NULL) - c->fluxo->semLeitorDesde >=
             3 && !(c->fluxo->disco && !c->fluxo->disco->erro && (long)time(NULL) < atomic_load(&tsSegurarAte));
    pthread_mutex_unlock(&c->fluxo->trava);
    if (ocioso) return 0;
  }
  return 1;
}

static void pxDormir(const PxConexao *c, int ms) {
  while (ms > 0 && pxViva(c)) { usleep(100 * 1000); ms -= 100; }
}

// A playlist (de midia) ao vivo, com a variante resolvida. `final` recebe o
// endereco depois dos redirecionamentos — e a base dos segmentos.
//
// COM CABECALHOS DO ADDON (#283) o pedido sai por rede_baixar_bin_medido_
// controle, que os aceita mas nao diz o endereco final: a base dos segmentos
// e o endereco pedido. O redirecionamento da FONTE ja foi resolvido uma vez em
// pxAtender (rede_url_final_cab), e e esse endereco que chega aqui.
static int pxPlaylist(const char *url, const char *cabs, PxLista *l, char *final, size_t nf) {
  char atual[NV_MEDIA_URL_MAX];
  int volta;
  snprintf(atual, sizeof atual, "%s", url);
  for (volta = 0; volta < 3; volta++) {
    long n = 0;
    int st = 0, er = 0;
    char fin[NV_MEDIA_URL_MAX];
    char *b;
    fin[0] = 0;
    if (cabs && *cabs) {
      char copia[512];
      const char *v[8];
      RedeMedida md;
      RedeControle ctl;
      memset(&md, 0, sizeof md);
      ctl.max_bytes = 1048576; ctl.cancelado = NULL;
      snprintf(copia, sizeof copia, "%s", cabs);
      b = rede_baixar_bin_medido_controle(atual, 8, pxVetor(copia, v), &ctl, &n, &md);
      if (b && (md.status < 200 || md.status >= 300)) { free(b); b = NULL; }
    } else
      b = rede_baixar_trecho_st(atual, 8, 0, 1048575, &n, &st, &er, fin, sizeof fin);
    if (!b || n <= 0) { free(b); return 0; }
    if (fin[0]) snprintf(atual, sizeof atual, "%s", fin);
    if (!pxLer(b, atual, l)) { free(b); return 0; }
    free(b);
    if (!l->mestre) { snprintf(final, nf, "%s", atual); return 1; }
    snprintf(atual, sizeof atual, "%s", l->uri[0]);
  }
  return 0;
}

static void pxInicioSegmento(PxFluxo *f) {
  pthread_mutex_lock(&f->trava);
  f->segmentos[f->nSegmentos++ % 64] = f->fim;
  pthread_mutex_unlock(&f->trava);
}

static int pxEntregar(PxConexao *c, const void *b, size_t n) {
  PxFluxo *f = c->fluxo;
  const unsigned char *p = b;
  while (n) {
    size_t guardar = n < PX_BLOCO ? n : PX_BLOCO, off, primeira;
    uint64_t limite;
    struct timespec prazo;
    pthread_mutex_lock(&f->trava);
    limite = f->fim + guardar > PX_BUFFER ? f->fim + guardar - PX_BUFFER : 0;
    clock_gettime(CLOCK_REALTIME, &prazo); prazo.tv_nsec += 250000000;
    if (prazo.tv_nsec >= 1000000000) { prazo.tv_nsec -= 1000000000; prazo.tv_sec++; }
    for (;;) {
      uint64_t maisAdiantado = 0;
      int ativos = 0, r;
      PxConexao *leitor;
      for (leitor = f->clientes; leitor; leitor = leitor->proxima)
        if (leitor->proteger) {
          ativos++;
          if (leitor->pos > maisAdiantado) maisAdiantado = leitor->pos;
        }
      if (!ativos || maisAdiantado >= limite || f->encerrado) break;
      // Destravar permite ao leitor ativo consumir o comeco de um segmento
      // maior que o ring. Uma sonda parada nao prende o fluxo indefinidamente.
      r = pthread_cond_timedwait(&f->chegou, &f->trava, &prazo);
      if (r == ETIMEDOUT) {
        for (leitor = f->clientes; leitor; leitor = leitor->proxima)
          if (leitor->pos < limite) leitor->proteger = 0;
        break;
      }
    }
    if (f->encerrado) { pthread_mutex_unlock(&f->trava); return 0; }
    off = (size_t)(f->fim % PX_BUFFER);
    primeira = guardar < PX_BUFFER - off ? guardar : PX_BUFFER - off;
    memcpy(f->buffer + off, p, primeira);
    memcpy(f->buffer, p + primeira, guardar - primeira);
    f->fim += guardar;
    if (f->fim - f->inicio > PX_BUFFER) f->inicio = f->fim - PX_BUFFER;
    pthread_cond_broadcast(&f->chegou);
    pthread_mutex_unlock(&f->trava);
    p += guardar; n -= guardar;
  }
  return 1;
}

static void pxHls(PxConexao *c, const char *urlLista, const char *cabs) {
  PxLista *lp = malloc(sizeof *lp);
  PxTabelas tab;
  char base[NV_MEDIA_URL_MAX];
  long ultimo = -1, segs = 0, bytes = 0;
  int falhas = 0, avisouDisco = 0;
  time_t desdeNovo = time(NULL), t0 = time(NULL);
  memset(&tab, 0, sizeof tab);
  if (!lp) return;
#define l (*lp)
  while (pxViva(c)) {
    int i, novos = 0;
    if (!pxPlaylist(urlLista, cabs, &l, base, sizeof base)) {
      if (++falhas >= PX_FALHAS_MAX) { printf("[proxy-ts] playlist falhou %d vezes: fim\n", falhas); break; }
      pxDormir(c, 1000);
      continue;
    }
    falhas = 0;
    if (l.cifrado || l.fmp4) {
      printf("[proxy-ts] HLS %s: o proxy nao converte, fim (o app tenta a fonte direto)\n",
             l.cifrado ? "cifrado (EXT-X-KEY)" : "fMP4 (EXT-X-MAP)");
      fflush(stdout);
      break;
    }
    // A PRIMEIRA LEITURA comeca perto da ponta; playlist que voltou atras
    // (painel reiniciou o canal) recomeca da ponta tambem.
    if (ultimo < 0 || l.seq0 + l.n - 1 < ultimo) {
      long ini = l.seq0 + (l.n > PX_PONTA ? l.n - PX_PONTA : 0);
      if (ultimo >= 0) printf("[proxy-ts] a playlist voltou (seq %ld < %ld): recomecando da ponta\n",
                              l.seq0 + l.n - 1, ultimo);
      else printf("[proxy-ts] HLS: %d segmento(s), alvo %d s, comecando no %ld\n", l.n, l.alvo,
                  ini - l.seq0);
      fflush(stdout);
      ultimo = ini - 1;
    }
    for (i = 0; i < l.n && pxViva(c); i++) {
      long seq = l.seq0 + i, n = 0, ini;
      RedeMedida md;
      RedeControle ctl;
      unsigned char *b;
      if (seq <= ultimo) continue;
      memset(&md, 0, sizeof md);
      ctl.max_bytes = PX_SEG_TETO;
      ctl.cancelado = &c->cancelar;
      pthread_mutex_lock(&trava); cancelarEmCurso = &c->cancelar; pthread_mutex_unlock(&trava);
      { char copia[512];
        const char *v[8];
        snprintf(copia, sizeof copia, "%s", cabs ? cabs : "");
        b = (unsigned char *)rede_baixar_bin_medido_controle(l.uri[i], 15, pxVetor(copia, v), &ctl,
                                                             &n, &md); }
      pthread_mutex_lock(&trava); if (cancelarEmCurso == &c->cancelar) cancelarEmCurso = NULL; pthread_mutex_unlock(&trava);
      if (!pxViva(c)) { free(b); break; }
      ultimo = seq;
      if (!b || n < 188 || (ini = pxInicio(b, n)) < 0) {
        printf("[proxy-ts] segmento %ld sem TS (HTTP %d, %ld B): pulado\n", seq, md.status, n);
        fflush(stdout);
        free(b);
        continue;
      }
      // PAT/PMT ANTES DO PRIMEIRO PACOTE do segmento (o "203 AV Type Not
      // Founded" do segmento unico na C9): se o segmento nao abre com o PAT,
      // repoe o ultimo PAT/PMT visto antes dele.
      pxColher(b + ini, n - ini, &tab);
      pthread_mutex_lock(&c->fluxo->trava);
      c->fluxo->tabelas = tab;
      pthread_mutex_unlock(&c->fluxo->trava);
      pxInicioSegmento(c->fluxo);
      // TIMESHIFT: o mesmo que vai para o buffer vai para o disco, com PAT/PMT
      // na frente de cada segmento (um leitor pode comecar em qualquer um).
      if (c->fluxo->disco) {
        int64_t ag = pxAgoraMs();
        int tabs = tab.temPat && tab.temPmt;
        if (tabs) {
          tsd_gravar(c->fluxo->disco, tab.pat, 188, 1, ag);
          tsd_gravar(c->fluxo->disco, tab.pmt, 188, 0, ag);
        }
        if (!tsd_gravar(c->fluxo->disco, b + ini, (size_t)((n - ini) / 188 * 188), !tabs, ag) &&
            c->fluxo->disco->erro && !avisouDisco) {
          avisouDisco = 1;
          printf("[proxy-ts] timeshift: gravacao desligada (%s)\n", strerror(c->fluxo->disco->erro));
          fflush(stdout);
        }
      }
      if (pxPid(b + ini) != 0 && tab.temPat && tab.temPmt) {
        if (!pxEntregar(c, tab.pat, 188) || !pxEntregar(c, tab.pmt, 188)) { free(b); goto fim; }
      }
      if (!pxEntregar(c, b + ini, (size_t)((n - ini) / 188 * 188))) { free(b); goto fim; }
      segs++; bytes += n - ini; novos++;
      if (segs <= 3 || segs % 30 == 0) {
        printf("[proxy-ts] segmento %ld: %ld KB em %lu ms (%s)\n", segs, (n - ini) / 1024, md.ms,
               pxPid(b + ini) == 0 ? "abre com PAT" : tab.temPat ? "PAT/PMT reposto" : "sem PAT");
        fflush(stdout);
      }
      free(b);
      desdeNovo = time(NULL);
    }
    if (l.fim) { printf("[proxy-ts] playlist com ENDLIST: fim\n"); break; }
    if (!novos && time(NULL) - desdeNovo > PX_SEM_NOVO_S) {
      printf("[proxy-ts] %d s sem segmento novo: fim\n", PX_SEM_NOVO_S);
      break;
    }
    // REFRESH: metade do alvo quando nada veio (o segmento seguinte esta para
    // sair), o alvo inteiro depois de entregar.
    pxDormir(c, (novos ? l.alvo * 1000 : l.alvo * 500));
  }
fim:
#undef l
  free(lp);
  printf("[proxy-ts] sessao %u encerrada: %ld segmento(s), %ld KB em %ld s\n", c->sessao, segs,
         bytes / 1024, (long)(time(NULL) - t0));
  fflush(stdout);
}

// TS CONTINUO RETRANSMITIDO (#302). O painel Xtream costuma fechar a conexao
// a cada ~30 s; antes o proxy mandava o player direto a fonte (302) e cada
// queda virava fim de stream visivel — pausa, aviso de reconexao e, em parte
// dos aparelhos, dessincronia de audio/video na reabertura. Aqui a conexao e
// refeita DENTRO do proxy: o player recebe um fluxo continuo so, e a janela
// sem bytes da reconexao (uma lerpa de TCP/TLS) cabe no ring de 16 MiB — para
// live basta, porque o fluxo nao tem posicao a perder. Desiste de vez depois
// de PX_SEM_NOVO_S sem byte nenhum (fonte morta): o fluxo encerra, o player
// ve o fim e o watchdog de canal decide como antes.
typedef struct {
  PxConexao *c;
  long long bytes;          // entregues nesta conexao
  unsigned char resto[188]; // cauda nao alinhada do pedaco anterior
  size_t nResto;
} PxTsCtx;

// O fluxo entregue ao player fica alinhado a pacote inteiro mesmo quando o
// servidor fecha no meio de um: a cauda parcial de cada pedaco e costurada no
// seguinte, e o resto de menos de 188 bytes de uma conexao que acabou e
// descartado — a proxima comeca de um fluxo novo, alinhado por natureza.
static int pxTsCb(const char *dados, size_t n, void *u) {
  PxTsCtx *x = u;
  if (!pxViva(x->c) || __atomic_load_n(&x->c->cancelar, __ATOMIC_ACQUIRE)) return 0;
  while (n) {
    if (x->nResto) {
      // Fecha o pacote que ficou pela metade antes de entregar direto.
      size_t faltam = 188 - x->nResto, usar = n < faltam ? n : faltam;
      memcpy(x->resto + x->nResto, dados, usar);
      x->nResto += usar; dados += usar; n -= usar;
      if (x->nResto < 188) return 1;
      if (!pxEntregar(x->c, x->resto, 188)) return 0;
      x->bytes += 188;
      x->nResto = 0;
      continue;
    }
    {
      size_t enviar = n / 188 * 188;
      if (enviar) {
        if (!pxEntregar(x->c, dados, enviar)) return 0;
        x->bytes += (long long)enviar;
        dados += enviar; n -= enviar;
      }
      if (n) {   // cauda parcial espera o proximo pedaco
        memcpy(x->resto, dados, n);
        x->nResto = n;
        n = 0;
      }
    }
  }
  return 1;
}

static void pxTs(PxConexao *c, const char *url, const char *cabs) {
  time_t t0 = time(NULL), desdeBytes = time(NULL);
  long long total = 0;
  int conexoes = 0, quedas = 0;
  while (pxViva(c)) {
    PxTsCtx x = { 0 };
    x.c = c;
    int st = 0, ok;
    long long bytes = 0;
    char copia[512], resolvida[4096];
    const char *v[8], *cabv, *alvo = url;
    snprintf(copia, sizeof copia, "%s", cabs ? cabs : "");
    cabv = pxVetor(copia, v);
    // Re-resolve redirects on every reconnect; CDN URLs from the probe can expire.
    // Keep the original URL on failure instead of truncating a long source URL.
    if (rede_url_final_cab(url, 8, cabv, resolvida, sizeof resolvida, NULL)) alvo = resolvida;
    conexoes++;
    // Prazo total generoso: uma conexao sadia nao deve morrer de temporizador
    // a cada minuto; a queda real do painel chega por EOF/erro muito antes, e
    // o silencio de conexao morta e coberto pelo keepalive (15/5 s em rede.c).
    ok = rede_baixar_fluxo(alvo, 8 * 3600, cabv, pxTsCb, &x, 0, &st, &bytes);
    if (!pxViva(c)) break;
    total += bytes;
    if (bytes > 0) {
      desdeBytes = time(NULL);
      quedas++;
      if (quedas <= 3 || quedas % 20 == 0) {
        printf("[proxy-ts] sessao %u: TS cortado com %lld KB nesta conexao (HTTP %d): reabrindo\n",
               c->sessao, bytes / 1024, st);
        fflush(stdout);
      }
      pxDormir(c, 200);
      continue;
    }
    // NADA veio: fonte recusando ou rede fora. Algumas tentativas rapidas e
    // depois uma por segundo; passando de PX_SEM_NOVO_S sem byte, encerra.
    if (time(NULL) - desdeBytes > PX_SEM_NOVO_S) {
      printf("[proxy-ts] sessao %u: %d s sem byte da fonte TS (HTTP %d): fim\n",
             c->sessao, PX_SEM_NOVO_S, st);
      fflush(stdout);
      break;
    }
    (void)ok;
    pxDormir(c, 1000);
  }
  printf("[proxy-ts] sessao %u TS encerrada: %d conexao(oes), %lld KB em %ld s\n",
         c->sessao, conexoes, total / 1024, (long)(time(NULL) - t0));
  fflush(stdout);
}

static void *pxProduzir(void *u) {
  PxFluxo *f = u;
  if (f->tsContinuo) pxTs(&f->produtor, f->lista, f->cabs);
  else pxHls(&f->produtor, f->lista, f->cabs);
  pthread_mutex_lock(&f->trava);
  f->encerrado = 1; pthread_cond_broadcast(&f->chegou);
  pthread_mutex_unlock(&f->trava);
  pxFluxoSoltar(f);
  return NULL;
}

static PxFluxo *pxFluxoPegar(PxConexao *c, const char *lista, const char *cabs, int tsContinuo) {
  PxFluxo *f;
  pthread_t t;
  pthread_mutex_lock(&trava);
  if (!pxViva(c)) { pthread_mutex_unlock(&trava); return NULL; }
  f = fluxoAtual;
  if (f) {
    int encerrado;
    pthread_mutex_lock(&f->trava); encerrado = f->encerrado; pthread_mutex_unlock(&f->trava);
    if (encerrado) { pxFluxoParar(); f = NULL; }
  }
  if (!f && lista) {
    f = calloc(1, sizeof *f);
    if (f) f->buffer = malloc(PX_BUFFER);
    if (!f || !f->buffer) { if (f) free(f); pthread_mutex_unlock(&trava); return NULL; }
    if (pthread_mutex_init(&f->trava, NULL) != 0) {
      free(f->buffer); free(f); pthread_mutex_unlock(&trava); return NULL;
    }
    if (pthread_cond_init(&f->chegou, NULL) != 0) {
      pthread_mutex_destroy(&f->trava); free(f->buffer); free(f);
      pthread_mutex_unlock(&trava); return NULL;
    }
    f->refs = 2; // sessao e produtor
    f->produtor.s = -1; f->produtor.sessao = c->sessao; f->produtor.fluxo = f;
    snprintf(f->lista, sizeof f->lista, "%s", lista);
    snprintf(f->cabs, sizeof f->cabs, "%s", cabs ? cabs : "");
    f->tsContinuo = tsContinuo;
    // Timeshift em disco continua so na ingestao HLS: os pedacos do TS
    // continuo nao chegam alinhados a pacote nem a segmento, e o leitor do
    // disco espera PAT/PMT na frente de cada trecho gravado.
    if (tsDir[0] && !tsContinuo) {
      f->disco = tsd_abrir(tsDir, 0);
      if (f->disco) printf("[proxy-ts] timeshift: gravando ate %llu MB no disco\n",
                           (unsigned long long)(f->disco->ix.teto >> 20));
      else printf("[proxy-ts] timeshift: pasta sem escrita ou sem espaco; so ao vivo\n");
      fflush(stdout);
    }
    fluxoAtual = f;
    if (pthread_create(&t, NULL, pxProduzir, f) != 0) {
      fluxoAtual = NULL; pxFluxoDestruir(f); pthread_mutex_unlock(&trava); return NULL;
    }
    pthread_detach(t);
  }
  if (f) {
    f->refs++;
    pthread_mutex_lock(&f->trava);
    f->leitores++; f->semLeitorDesde = 0;
    if (f->tsContinuo) {
      // TS continuo nao tem fronteira de segmento: um leitor novo entra
      // perto da ponta viva (o decoder ressincroniza no proximo 0x47 e nas
      // tabelas, que o fluxo repete o tempo todo), nao no buffer inteiro
      // atrasado.
      uint64_t atras = 512 * 1024 / 188 * 188;
      c->pos = f->fim - f->inicio > atras ? f->fim - atras : f->inicio;
    } else
      c->pos = c->atrasS < 0 ? pxCursorRecente(f) : pxCursorInicio(f);
    c->proteger = c->atrasS <= 0;   // leitor do disco nao segura o produtor
    c->proxima = f->clientes; f->clientes = c;
    pthread_mutex_unlock(&f->trava);
  }
  pthread_mutex_unlock(&trava);
  return f;
}

static uint64_t pxCursorInicio(const PxFluxo *f) {
  uint64_t ini = f->fim;
  unsigned n = f->nSegmentos < 64 ? f->nSegmentos : 64;
  for (unsigned i = 0; i < n; i++)
    if (f->segmentos[i] >= f->inicio && f->segmentos[i] < ini) ini = f->segmentos[i];
  // Um segmento pode exceder o buffer. Ainda ha TS alinhado disponivel;
  // o leitor repoe PAT/PMT e o decoder reencontra o proximo quadro chave.
  return ini == f->fim ? f->inicio : ini;
}

static void pxServirFluxo(PxConexao *c) {
  const char cab[] = "HTTP/1.1 200 OK\r\nContent-Type: video/mp2t\r\n"
    "Cache-Control: no-cache\r\nConnection: close\r\n\r\n";
  PxFluxo *f = c->fluxo;
  unsigned char *b = malloc(PX_BLOCO);
  uint64_t pos;
  int reporTabelas = 1;
  if (c->s < 0) { free(b); return; }
  if (!b || !pxEnviar(c->s, cab, sizeof cab - 1)) { free(b); return; }
  pthread_mutex_lock(&f->trava); pos = c->pos; pthread_mutex_unlock(&f->trava);
  while (pxViva(c)) {
    size_t n, off, primeira;
    PxTabelas tab = {0};
    pthread_mutex_lock(&f->trava);
    if (pos >= f->fim && !f->encerrado) {
      struct timespec ts;
      clock_gettime(CLOCK_REALTIME, &ts); ts.tv_sec++;
      pthread_cond_timedwait(&f->chegou, &f->trava, &ts);
    }
    if (pos < f->inicio) { pos = pxCursorInicio(f); reporTabelas = 1; }
    if (pos >= f->fim) {
      int fim = f->encerrado;
      unsigned char byte;
      ssize_t r;
      pthread_mutex_unlock(&f->trava);
      if (fim) break;
      // Detecta a sonda fechada mesmo sem segmento novo, sem conservar um
      // leitor fantasma e a ingestao apos o uMS sair.
      r = recv(c->s, &byte, 1, MSG_PEEK | MSG_DONTWAIT);
      if (r == 0 || (r < 0 && errno != EINTR && errno != EAGAIN && errno != EWOULDBLOCK)) break;
      continue;
    }
    n = f->fim - pos > PX_BLOCO ? PX_BLOCO : (size_t)(f->fim - pos);
    off = (size_t)(pos % PX_BUFFER);
    primeira = n < PX_BUFFER - off ? n : PX_BUFFER - off;
    memcpy(b, f->buffer + off, primeira);
    memcpy(b + primeira, f->buffer, n - primeira);
    if (reporTabelas) { tab = f->tabelas; reporTabelas = 0; }
    pos += n;
    pthread_mutex_unlock(&f->trava);
    if (tab.temPat && tab.temPmt &&
        (!pxEnviar(c->s, tab.pat, 188) || !pxEnviar(c->s, tab.pmt, 188))) break;
    if (!pxEnviar(c->s, b, n)) break;
    pthread_mutex_lock(&f->trava);
    c->pos = pos; c->proteger = 1;
    pthread_cond_broadcast(&f->chegou);
    pthread_mutex_unlock(&f->trava);
  }
  free(b);
}

// LEITOR ATRASADO (?atras=N): tudo vem do disco, do comeco do segmento que
// cobre "N segundos atras" ate alcancar a ponta, e ai segue a gravacao. O
// player consome em tempo real, entao o atraso se mantem sozinho.
static void pxServirDisco(PxConexao *c) {
  const char cab[] = "HTTP/1.1 200 OK\r\nContent-Type: video/mp2t\r\n"
    "Cache-Control: no-cache\r\nConnection: close\r\n\r\n";
  PxFluxo *f = c->fluxo;
  TsDisco *d = f->disco;
  TsLeitor l = { -1, 0 };
  unsigned char *b = malloc(PX_BLOCO);
  uint64_t pos = tsd_pos_atras(d, (int64_t)c->atrasS * 1000, pxAgoraMs());
  if (!b || !pxEnviar(c->s, cab, sizeof cab - 1)) { free(b); return; }
  while (pxViva(c)) {
    int pulou = 0, fim;
    long n = tsd_ler(d, &l, &pos, b, PX_BLOCO, &pulou);
    if (n < 0) break;
    if (n > 0) { if (!pxEnviar(c->s, b, (size_t)n)) break; continue; }
    // Na ponta: espera o produtor, e nota o player que fechou.
    pthread_mutex_lock(&f->trava);
    fim = f->encerrado;
    if (!fim) {
      struct timespec ts;
      clock_gettime(CLOCK_REALTIME, &ts); ts.tv_sec++;
      pthread_cond_timedwait(&f->chegou, &f->trava, &ts);
    }
    pthread_mutex_unlock(&f->trava);
    if (fim || d->erro) break;
    { unsigned char byte;
      ssize_t r = recv(c->s, &byte, 1, MSG_PEEK | MSG_DONTWAIT);
      if (r == 0 || (r < 0 && errno != EINTR && errno != EAGAIN && errno != EWOULDBLOCK)) break; }
  }
  tsd_leitor_fechar(&l);
  free(b);
}

static void *pxAtender(void *u) {
  PxConexao *c = u;
  char req[4096], cabs[512];
  ssize_t r, tot = 0;
  unsigned s = 0;
  const char *q;
  // O PEDIDO: so a primeira linha interessa (GET /live.ts?s=N).
  while (tot < (ssize_t)sizeof req - 1) {
    r = recv(c->s, req + tot, sizeof req - 1 - (size_t)tot, 0);
    if (r <= 0) break;
    tot += r; req[tot] = 0;
    if (strstr(req, "\r\n\r\n") || strstr(req, "\n\n")) break;
  }
  req[tot > 0 ? tot : 0] = 0;
  q = strstr(req, "?s=");
  if (q) s = (unsigned)strtoul(q + 3, NULL, 10);
  { const char *fimLinha = strpbrk(req, "\r\n"), *a = strstr(req, "&atras=");
    if (a && (!fimLinha || a < fimLinha)) {
      long v = strtol(a + 7, NULL, 10);
      c->atrasS = v > 0 ? (v > 86400 ? 86400 : (int)v) : -1;   // 0 explicito = a ponta
    } }
  pthread_mutex_lock(&trava);
  if (s && s == atomic_load(&sessaoAtual)) snprintf(c->fonte, sizeof c->fonte, "%s", fonteAtual);
  else c->fonte[0] = 0;
  snprintf(cabs, sizeof cabs, "%s", c->fonte[0] ? cabsAtual : "");
  pthread_mutex_unlock(&trava);
  c->sessao = s;
  if (!c->fonte[0] || strncmp(req, "GET ", 4)) {
    static const char nao[] = "HTTP/1.1 404 Not Found\r\nContent-Length: 0\r\nConnection: close\r\n\r\n";
    pxEnviar(c->s, nao, sizeof nao - 1);
    goto sair;
  }
  { const char *p = req, *range = "absent";
    while ((p = strchr(p, '\n')) != NULL) {
      p++;
      if (!strncasecmp(p, "Range:", 6)) {
        const char *v = p + 6;
        while (*v == ' ' || *v == '\t') v++;
        range = !strncmp(v, "bytes=0-", 8) ? "inicio" : "outro";
        break;
      }
    }
    // A URI e os demais cabecalhos podem conter credenciais. Somente a
    // categoria do Range ajuda a confirmar as sondas do uMS no aparelho.
    printf("[proxy-ts] sessao %u: GET (Range %s)\n", c->sessao, range);
    fflush(stdout); }
  // Uma conexao da mesma sessao usa a ingestao que ja esta em andamento.
  c->fluxo = pxFluxoPegar(c, NULL, NULL, 0);
  if (c->fluxo) {
    if (c->atrasS > 0 && c->fluxo->disco && tsd_janela_ms(c->fluxo->disco, pxAgoraMs()) > 0) {
      printf("[proxy-ts] sessao %u: GET do timeshift, %d s atras\n", c->sessao, c->atrasS);
      fflush(stdout); pxServirDisco(c); goto sair;
    }
    printf("[proxy-ts] sessao %u: GET compartilha a ingestao HLS\n", c->sessao);
    fflush(stdout); pxServirFluxo(c); goto sair;
  }
  // O QUE A FONTE E: um trecho do comeco decide entre TS continuo e playlist.
  { long n = 0;
    int st = 0, er = 0;
    char fin[NV_MEDIA_URL_MAX];
    char *b;
    fin[0] = 0;
    if (cabs[0]) {
      // Com os cabecalhos do addon (#283): sem eles o CDN recusa, e a sonda
      // concluiria "nao e playlist" e mandaria o uMS direto — que e o caminho
      // que nao toca. O endereco final sai de um pedido a parte, de 64 bytes.
      char copia[512];
      const char *v[8];
      RedeMedida md;
      RedeControle ctl;
      memset(&md, 0, sizeof md);
      ctl.max_bytes = 65536; ctl.cancelado = NULL;
      snprintf(copia, sizeof copia, "%s", cabs);
      b = rede_baixar_bin_medido_controle(c->fonte, 8, pxVetor(copia, v), &ctl, &n, &md);
      st = md.status;
      if (b && n >= 7 && !strncmp(b, "#EXTM3U", 7) && st >= 200 && st < 300) {
        snprintf(copia, sizeof copia, "%s", cabs);
        if (!rede_url_final_cab(c->fonte, 8, pxVetor(copia, v), fin, sizeof fin, NULL)) fin[0] = 0;
      }
    } else
      b = rede_baixar_trecho_st(c->fonte, 8, 0, 65535, &n, &st, &er, fin, sizeof fin);
    if (b && n >= 7 && !strncmp(b, "#EXTM3U", 7) && (!st || (st >= 200 && st < 300))) {
      free(b);
      c->fluxo = pxFluxoPegar(c, fin[0] ? fin : c->fonte, cabs, 0);
      if (c->fluxo) {
        printf("[proxy-ts] sessao %u: a fonte e playlist HLS; entregando TS continuo\n", c->sessao);
        fflush(stdout); pxServirFluxo(c);
      }
    } else {
      int ts = b && n > 376 && pxInicio((unsigned char *)b, n) >= 0;
      free(b);
      if (ts) {
        // TS CONTINUO (#302): retransmitido pelo proxy, que reabre a conexao
        // por dentro quando o painel corta (~30 s no Xtream) em vez de mandar
        // o player direto a fonte e deixar cada queda virar fim de stream.
        c->fluxo = pxFluxoPegar(c, c->fonte, cabs, 1);
        if (c->fluxo) {
          printf("[proxy-ts] sessao %u: a fonte e TS continuo; retransmitindo com reconexao interna\n",
                 c->sessao);
          fflush(stdout);
          pxServirFluxo(c);
          goto sair;
        }
        // Sem fluxo (memoria/fio): cai no 302 de sempre, o caminho anterior.
      }
      // QUALQUER OUTRA COISA (ou o fluxo TS nao subiu): o player vai direto
      // a fonte, como antes do proxy. O 302 nao custa nada ao caminho que
      // ja tocava.
      printf("[proxy-ts] sessao %u: a fonte %s (HTTP %d, %ld B): redirecionando o player\n",
             c->sessao, ts ? "nao subiu em fluxo" : "nao e playlist", st, n);
      atomic_store(&sessaoRedirecionada, c->sessao);
      fflush(stdout);
      static const char redirFmt[] = "HTTP/1.1 302 Found\r\nLocation: %s\r\nContent-Length: 0\r\n"
                                     "Connection: close\r\n\r\n";
      char cab[sizeof c->fonte + sizeof redirFmt];
      snprintf(cab, sizeof cab, redirFmt, c->fonte);
      pxEnviar(c->s, cab, strlen(cab));
    }
  }
sair:
  if (c->fluxo) {
    PxConexao **p;
    pthread_mutex_lock(&c->fluxo->trava);
    for (p = &c->fluxo->clientes; *p && *p != c; p = &(*p)->proxima) {}
    if (*p) *p = c->proxima;
    if (--c->fluxo->leitores == 0) c->fluxo->semLeitorDesde = time(NULL);
    pthread_cond_broadcast(&c->fluxo->chegou);
    pthread_mutex_unlock(&c->fluxo->trava);
    pxFluxoSoltar(c->fluxo);
  }
  close(c->s);
  free(c);
  return NULL;
}

static void *pxOuvir(void *u) {
  (void)u;
  for (;;) {
    int s = accept(sockOuvir, NULL, NULL);
    PxConexao *c;
    pthread_t t;
    if (s < 0) { if (errno == EINTR) continue; usleep(200 * 1000); continue; }
#ifdef SO_NOSIGPIPE
    { int um = 1; setsockopt(s, SOL_SOCKET, SO_NOSIGPIPE, &um, sizeof um); }
#endif
    { struct timeval tv = { 10, 0 };
      setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof tv);
      setsockopt(s, SOL_SOCKET, SO_SNDTIMEO, &tv, sizeof tv); }
    c = calloc(1, sizeof *c);
    if (!c) { close(s); continue; }
    c->s = s;
    if (pthread_create(&t, NULL, pxAtender, c) == 0) pthread_detach(t);
    else { close(s); free(c); }
  }
  return NULL;
}

static int pxSubir(void) {
  struct sockaddr_in a;
  socklen_t al = sizeof a;
  pthread_t t;
  int um = 1;
  if (sockOuvir >= 0) return 1;
  signal(SIGPIPE, SIG_IGN);
  sockOuvir = socket(AF_INET, SOCK_STREAM, 0);
  if (sockOuvir < 0) return 0;
  setsockopt(sockOuvir, SOL_SOCKET, SO_REUSEADDR, &um, sizeof um);
  memset(&a, 0, sizeof a);
  a.sin_family = AF_INET;
  a.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
  a.sin_port = 0;   // porta livre
  if (bind(sockOuvir, (struct sockaddr *)&a, sizeof a) < 0 || listen(sockOuvir, 8) < 0 ||
      getsockname(sockOuvir, (struct sockaddr *)&a, &al) < 0) {
    close(sockOuvir); sockOuvir = -1; return 0;
  }
  porta = ntohs(a.sin_port);
  if (pthread_create(&t, NULL, pxOuvir, NULL) != 0) { close(sockOuvir); sockOuvir = -1; return 0; }
  pthread_detach(t);
  printf("[proxy-ts] ouvindo em 127.0.0.1:%d\n", porta);
  fflush(stdout);
  return 1;
}

int proxyts_disponivel(void) { return 1; }

void proxyts_definir_cabecalhos(const char *cabs) {
  pthread_mutex_lock(&trava);
  snprintf(cabsPendentes, sizeof cabsPendentes, "%s", cabs ? cabs : "");
  pthread_mutex_unlock(&trava);
}

int proxyts_redirecionou(void) {
  unsigned s = atomic_load(&sessaoAtual);
  return s && atomic_load(&sessaoRedirecionada) == s;
}

int proxyts_url(const char *fonte, char *saida, size_t n) {
  unsigned s;
  if (!fonte || !fonte[0] || !saida || n < 40) return 0;
  pthread_mutex_lock(&trava);
  if (!pxSubir()) { pthread_mutex_unlock(&trava); return 0; }
  if (cancelarEmCurso) __atomic_store_n(cancelarEmCurso, 1, __ATOMIC_RELEASE);
  pxFluxoParar();
  snprintf(fonteAtual, sizeof fonteAtual, "%s", fonte);
  snprintf(cabsAtual, sizeof cabsAtual, "%s", cabsPendentes);
  s = atomic_fetch_add(&sessaoAtual, 1) + 1;
  pthread_mutex_unlock(&trava);
  snprintf(saida, n, "http://127.0.0.1:%d/live.ts?s=%u", porta, s);
  return 1;
}

void proxyts_parar(void) {
  pthread_mutex_lock(&trava);
  if (cancelarEmCurso) __atomic_store_n(cancelarEmCurso, 1, __ATOMIC_RELEASE);
  pxFluxoParar();
  atomic_fetch_add(&sessaoAtual, 1);
  fonteAtual[0] = 0;
  cabsAtual[0] = 0;
  pthread_mutex_unlock(&trava);
}

void proxyts_definir_timeshift(const char *dir) {
  pthread_mutex_lock(&trava);
  snprintf(tsDir, sizeof tsDir, "%s", dir ? dir : "");
  pthread_mutex_unlock(&trava);
}

// Sair do canal: a sessao que gravava termina ja, para o pendrive ficar limpo
// (sem isto o fluxo, e os arquivos, esperam a proxima fonte).
void proxyts_timeshift_encerrar(void) {
  int gravava;
  atomic_store(&tsSegurarAte, 0);
  pthread_mutex_lock(&trava);
  gravava = fluxoAtual && fluxoAtual->disco;
  pthread_mutex_unlock(&trava);
  if (gravava) proxyts_parar();
}

void proxyts_timeshift_segurar(int segundos) {
  atomic_store(&tsSegurarAte, segundos > 0 ? (long)time(NULL) + segundos : 0);
}

int proxyts_timeshift_janela_s(void) {
  int64_t j = 0;
  pthread_mutex_lock(&trava);
  if (fluxoAtual && !fluxoAtual->encerrado && fluxoAtual->disco) j = tsd_janela_ms(fluxoAtual->disco, pxAgoraMs());
  pthread_mutex_unlock(&trava);
  return (int)(j / 1000);
}

int proxyts_timeshift_url(int atrasS, char *saida, size_t n) {
  unsigned s = atomic_load(&sessaoAtual);
  int temFluxo;
  if (!saida || n < 56) return 0;
  pthread_mutex_lock(&trava);
  // Ao vivo (0) nao depende do disco: e a saida quando a gravacao falha.
  temFluxo = fluxoAtual && !fluxoAtual->encerrado && fonteAtual[0] && (atrasS <= 0 || (fluxoAtual->disco && !fluxoAtual->disco->erro));
  pthread_mutex_unlock(&trava);
  if (!temFluxo) return 0;
  snprintf(saida, n, "http://127.0.0.1:%d/live.ts?s=%u&atras=%d", porta, s, atrasS > 0 ? atrasS : 0);
  return 1;
}

int proxyts_e_url(const char *url) {
  return url && !strncmp(url, "http://127.0.0.1:", 17) && strstr(url, "/live.ts?s=");
}

const char *proxyts_resolver(const char *url, char *buf, size_t n) {
  if (url && !strncmp(url, PROXYTS_PREFIXO, 8)) {
    if (proxyts_url(url + 8, buf, n)) return buf;
    return url + 8;
  }
  if (atomic_load(&sessaoAtual) && fonteAtual[0]) proxyts_parar();
  return url;
}

#endif

// ============================================================================
// DVR agendado: captura em segundo plano para disco/USB (Android TV e Desktop)
// ============================================================================
#if defined(__EMSCRIPTEN__) || defined(NV_WEBOS) || defined(NV_TPK)
int  proxyts_dvr_iniciar(const char *url, const char *cabs, const char *arquivoSaida, long long fimEpoch) {
  (void)url; (void)cabs; (void)arquivoSaida; (void)fimEpoch; return -1;
}
int  proxyts_dvr_ativo(int slot) { (void)slot; return 0; }
int  proxyts_dvr_estado(int slot, ProxytsDvrEstado *out) {
  (void)slot; if (out) memset(out, 0, sizeof *out); return 0;
}
void proxyts_dvr_parar(int slot) { (void)slot; }
#elif defined(_WIN32)
int  proxyts_dvr_iniciar(const char *url, const char *cabs, const char *arquivoSaida, long long fimEpoch) {
  (void)url; (void)cabs; (void)arquivoSaida; (void)fimEpoch; return -1;
}
int  proxyts_dvr_ativo(int slot) { (void)slot; return 0; }
int  proxyts_dvr_estado(int slot, ProxytsDvrEstado *out) {
  (void)slot; if (out) memset(out, 0, sizeof *out); return 0;
}
void proxyts_dvr_parar(int slot) { (void)slot; }
#else
#include "rede.h"
#include <ctype.h>
#include <errno.h>
#include <pthread.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <strings.h>
#include <time.h>
#include <unistd.h>

#define DVR_CAP_SLOTS 4
#define DVR_SEG_VISTO_CAP 128

typedef struct {
  int ocupado;
  int ativo;
  int concluiu;
  int erro;
  volatile int parar;
  unsigned long long bytes;
  long long inicioEm;
  long long fimEpoch;
  char url[1024];
  char cabs[512];
  char arquivo[512];
  char erroMsg[160];
  pthread_t fio;
  int fioValido;
} DvrCapSlot;

static pthread_mutex_t dvrCapTrava = PTHREAD_MUTEX_INITIALIZER;
static DvrCapSlot dvrSlots[DVR_CAP_SLOTS];

typedef struct {
  DvrCapSlot *s;
  FILE *fp;
  int checandoHls;
  int detectouHls;
  char probeBuf[512];
  size_t probeN;
  uint64_t bytesLocal;
} DvrSinkCtx;

static const char *const *dvrCabVetor(char *copia, size_t ncopia, const char **v, const char *cabs) {
  int k = 0;
  char *p, *nl;
  if (!cabs || !cabs[0]) return NULL;
  snprintf(copia, ncopia, "%s", cabs);
  for (p = copia; *p && k < 16; ) {
    while (*p == '\r' || *p == '\n') p++;
    if (!*p) break;
    nl = strpbrk(p, "\r\n");
    if (nl) *nl++ = 0;
    v[k++] = p;
    p = nl ? nl : p + strlen(p);
  }
  v[k] = NULL;
  return k ? v : NULL;
}

static void dvrUrlJuntar(const char *base, const char *rel, char *dst, size_t n) {
  const char *p, *q;
  if (!rel || !rel[0]) { snprintf(dst, n, "%s", base ? base : ""); return; }
  if (!strncmp(rel, "http://", 7) || !strncmp(rel, "https://", 8)) {
    snprintf(dst, n, "%s", rel); return;
  }
  if (!strncmp(rel, "//", 2) && base) {
    const char *sch = strstr(base, "://");
    if (sch) { snprintf(dst, n, "%.*s:%s", (int)(sch - base), base, rel); return; }
  }
  if (!base || !base[0]) { snprintf(dst, n, "%s", rel); return; }
  if (rel[0] == '/') {
    const char *s = strstr(base, "://");
    const char *host = s ? strchr(s + 3, '/') : strchr(base, '/');
    size_t rootLen = host ? (size_t)(host - base) : strlen(base);
    snprintf(dst, n, "%.*s%s", (int)rootLen, base, rel);
    return;
  }
  q = strchr(base, '?');
  p = base;
  {
    const char *lim = q ? q : base + strlen(base);
    const char *sl = lim;
    while (sl > p && sl[-1] != '/') sl--;
    if (sl == p) sl = lim;
    snprintf(dst, n, "%.*s%s", (int)(sl - base), base, rel);
  }
}

static uint64_t dvrFnv64(const char *s) {
  uint64_t h = UINT64_C(14695981039346656037);
  for (; *s; s++) { h ^= (unsigned char)*s; h *= UINT64_C(1099511628211); }
  return h;
}

static int dvrDormirPasso(DvrCapSlot *s, int ms) {
  int left = ms;
  while (left > 0) {
    int step = left > 200 ? 200 : left;
    usleep((useconds_t)step * 1000u);
    if (s->parar || (s->fimEpoch > 0 && (long long)time(NULL) >= s->fimEpoch))
      return 0;
    left -= step;
  }
  return 1;
}

static int dvrCapPararCb(void *u) {
  return ((DvrCapSlot *)u)->parar;
}

static int dvrSinkCb(const char *dados, size_t n, void *u) {
  DvrSinkCtx *ctx = (DvrSinkCtx *)u;
  DvrCapSlot *s = ctx->s;
  if (s->parar || (s->fimEpoch > 0 && (long long)time(NULL) >= s->fimEpoch))
    return 0;
  if (ctx->checandoHls) {
    size_t copyN = sizeof ctx->probeBuf - 1 - ctx->probeN;
    const char *p;
    if (n < copyN) copyN = n;
    memcpy(ctx->probeBuf + ctx->probeN, dados, copyN);
    ctx->probeN += copyN;
    ctx->probeBuf[ctx->probeN] = 0;
    p = ctx->probeBuf;
    while (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n') p++;
    if (strlen(p) >= 7) {
      ctx->checandoHls = 0;
      if (!strncmp(p, "#EXTM3U", 7)) {
        ctx->detectouHls = 1;
        return 0;
      }
      if (ctx->probeN > 0) {
        if (fwrite(ctx->probeBuf, 1, ctx->probeN, ctx->fp) != ctx->probeN) return 0;
        ctx->bytesLocal += ctx->probeN;
        pthread_mutex_lock(&dvrCapTrava);
        s->bytes += ctx->probeN;
        pthread_mutex_unlock(&dvrCapTrava);
      }
      if (n > copyN) {
        size_t rem = n - copyN;
        if (fwrite(dados + copyN, 1, rem, ctx->fp) != rem) return 0;
        ctx->bytesLocal += rem;
        pthread_mutex_lock(&dvrCapTrava);
        s->bytes += rem;
        pthread_mutex_unlock(&dvrCapTrava);
      }
      return 1;
    }
    return 1;
  }
  if (n > 0) {
    if (fwrite(dados, 1, n, ctx->fp) != n) {
      pthread_mutex_lock(&dvrCapTrava);
      s->erro = 1;
      snprintf(s->erroMsg, sizeof s->erroMsg, i18n("Erro ao gravar no arquivo local (%s)"), strerror(errno));
      pthread_mutex_unlock(&dvrCapTrava);
      return 0;
    }
    ctx->bytesLocal += n;
    pthread_mutex_lock(&dvrCapTrava);
    s->bytes += n;
    pthread_mutex_unlock(&dvrCapTrava);
  }
  return !(s->parar || (s->fimEpoch > 0 && (long long)time(NULL) >= s->fimEpoch));
}

typedef struct {
  int mestre;
  int encerrada;
  int targetSeg;
  char melhorUri[1024];
  char segs[64][1024];
  int nSegs;
} DvrHlsLista;

static void dvrParseM3u8(const char *txt, const char *base, DvrHlsLista *out) {
  const char *p = txt;
  long nextBw = -1, bestBw = -1;
  int expectUri = 0;
  memset(out, 0, sizeof *out);
  out->targetSeg = 2;
  if (!txt) return;
  while (*p) {
    const char *eol = strpbrk(p, "\r\n");
    size_t len = eol ? (size_t)(eol - p) : strlen(p);
    char linha[1024];
    if (len >= sizeof linha) len = sizeof linha - 1;
    memcpy(linha, p, len); linha[len] = 0;
    while (len > 0 && (linha[len - 1] == ' ' || linha[len - 1] == '\t')) linha[--len] = 0;
    if (!strncmp(linha, "#EXT-X-TARGETDURATION:", 22)) {
      int td = atoi(linha + 22);
      if (td >= 1 && td <= 30) out->targetSeg = td;
    } else if (!strncmp(linha, "#EXT-X-ENDLIST", 14)) {
      out->encerrada = 1;
    } else if (!strncmp(linha, "#EXT-X-STREAM-INF:", 18)) {
      const char *bw = strstr(linha, "BANDWIDTH=");
      out->mestre = 1;
      nextBw = bw ? atol(bw + 10) : 0;
    } else if (!strncmp(linha, "#EXTINF:", 8)) {
      expectUri = 1;
    } else if (linha[0] && linha[0] != '#') {
      if (out->mestre && nextBw >= 0) {
        if (nextBw >= bestBw || !out->melhorUri[0]) {
          bestBw = nextBw;
          dvrUrlJuntar(base, linha, out->melhorUri, sizeof out->melhorUri);
        }
        nextBw = -1;
      } else if (expectUri || !out->mestre) {
        if (out->nSegs < 64) {
          dvrUrlJuntar(base, linha, out->segs[out->nSegs], sizeof out->segs[0]);
          out->nSegs++;
        }
        expectUri = 0;
      }
    }
    p = eol ? (*eol == '\r' && eol[1] == '\n' ? eol + 2 : eol + 1) : p + strlen(p);
  }
}

static void *dvrCapFio(void *u) {
  DvrCapSlot *s = (DvrCapSlot *)u;
  // Retomar a mesma captura apos reinicio preserva o trecho ja gravado.
  FILE *fp = fopen(s->arquivo, "ab");
  char cabBuf[512];
  const char *cabVec[17];
  const char *const *cabs;
  char mediaUrl[1024];
  uint64_t vistos[DVR_SEG_VISTO_CAP];
  int nVistos = 0, vistoCur = 0;
  int modoHls = 0, falhas = 0;
  if (!fp) {
    pthread_mutex_lock(&dvrCapTrava);
    s->erro = 1;
    s->ativo = 0;
    snprintf(s->erroMsg, sizeof s->erroMsg, i18n("Não foi possível abrir destino DVR: %s"), strerror(errno));
    pthread_mutex_unlock(&dvrCapTrava);
    return NULL;
  }
  cabs = dvrCabVetor(cabBuf, sizeof cabBuf, cabVec, s->cabs);
  snprintf(mediaUrl, sizeof mediaUrl, "%s", s->url);
  if (strstr(mediaUrl, ".m3u8")) modoHls = 1;
  memset(vistos, 0, sizeof vistos);
  rede_parar_quando(dvrCapPararCb, s);

  while (!s->parar && (s->fimEpoch <= 0 || (long long)time(NULL) < s->fimEpoch)) {
    if (!modoHls) {
      DvrSinkCtx ctx = { s, fp, s->bytes == 0, 0, {0}, 0, 0 };
      int status = 0;
      long long chunk = 0;
      int segTimeout = 24 * 3600;
      if (s->fimEpoch > 0) {
        long long falt = s->fimEpoch - (long long)time(NULL);
        if (falt <= 0) break;
        segTimeout = falt + 2 > 24 * 3600 ? 24 * 3600 : (int)falt + 2;
      }
      int ok = rede_baixar_fluxo(mediaUrl, segTimeout, cabs, dvrSinkCb, &ctx, 0, &status, &chunk);
      fflush(fp);
      if (ctx.detectouHls) {
        modoHls = 1;
        continue;
      }
      if (ctx.checandoHls && ctx.probeN > 0 && !s->erro) {
        if (fwrite(ctx.probeBuf, 1, ctx.probeN, fp) == ctx.probeN) {
          fflush(fp);
          pthread_mutex_lock(&dvrCapTrava);
          s->bytes += ctx.probeN;
          pthread_mutex_unlock(&dvrCapTrava);
          ctx.bytesLocal += ctx.probeN;
        }
      }
      if (s->parar || (s->fimEpoch > 0 && (long long)time(NULL) >= s->fimEpoch)) break;
      if (!ok && status == 0 && ctx.bytesLocal == 0) {
        if (++falhas >= 3) {
          pthread_mutex_lock(&dvrCapTrava);
          s->erro = 1;
          snprintf(s->erroMsg, sizeof s->erroMsg, "%s", i18n("Falha de conexão no fluxo ao vivo DVR"));
          pthread_mutex_unlock(&dvrCapTrava);
          break;
        }
        if (!dvrDormirPasso(s, 1000)) break;
      } else {
        falhas = 0;
        if (ok && status >= 200 && status < 300) {
          if (s->fimEpoch <= 0) break;
          if (!dvrDormirPasso(s, 500)) break;
        } else if (!ok) {
          if (++falhas >= 3) {
            pthread_mutex_lock(&dvrCapTrava);
            s->erro = 1;
            snprintf(s->erroMsg, sizeof s->erroMsg, i18n("Erro HTTP %d ao gravar fluxo"), status);
            pthread_mutex_unlock(&dvrCapTrava);
            break;
          }
          if (!dvrDormirPasso(s, 1000)) break;
        }
      }
    } else {
      long mlen = 0;
      RedeMedida md = {0};
      RedeControle ctl = { 2 * 1024 * 1024, &s->parar };
      char *body = rede_baixar_bin_medido_controle(mediaUrl, 8, cabs, &ctl, &mlen, &md);
      if (!body || mlen <= 0) {
        free(body);
        if (++falhas >= 4) {
          pthread_mutex_lock(&dvrCapTrava);
          s->erro = 1;
          snprintf(s->erroMsg, sizeof s->erroMsg, i18n("Playlist HLS indisponível para gravação (HTTP %d)"), md.status);
          pthread_mutex_unlock(&dvrCapTrava);
          break;
        }
        if (!dvrDormirPasso(s, 1000)) break;
        continue;
      }
      {
        char *txt = (char *)malloc((size_t)mlen + 1);
        DvrHlsLista lst;
        if (!txt) { free(body); break; }
        memcpy(txt, body, (size_t)mlen);
        txt[mlen] = 0;
        free(body);
        dvrParseM3u8(txt, mediaUrl, &lst);
        free(txt);
        if (lst.mestre && lst.melhorUri[0]) {
          snprintf(mediaUrl, sizeof mediaUrl, "%s", lst.melhorUri);
          continue;
        }
        falhas = 0;
        for (int i = 0; i < lst.nSegs; i++) {
          uint64_t hv;
          int ja = 0;
          if (s->parar || (s->fimEpoch > 0 && (long long)time(NULL) >= s->fimEpoch)) break;
          hv = dvrFnv64(lst.segs[i]);
          for (int j = 0; j < nVistos; j++) if (vistos[j] == hv) { ja = 1; break; }
          if (ja) continue;
          {
            DvrSinkCtx sctx = { s, fp, 0, 0, {0}, 0, 0 };
            int segStatus = 0;
            long long segBytes = 0;
            if (rede_baixar_fluxo(lst.segs[i], 12, cabs, dvrSinkCb, &sctx, 0, &segStatus, &segBytes) || segBytes > 0) {
              fflush(fp);
              vistos[vistoCur] = hv;
              vistoCur = (vistoCur + 1) % DVR_SEG_VISTO_CAP;
              if (nVistos < DVR_SEG_VISTO_CAP) nVistos++;
            }
          }
        }
        if (lst.encerrada) break;
        if (!dvrDormirPasso(s, (lst.targetSeg * 1000) / 2)) break;
      }
    }
  }
  fflush(fp);
  fclose(fp);
  pthread_mutex_lock(&dvrCapTrava);
  s->ativo = 0;
  s->concluiu = !s->erro;
  pthread_mutex_unlock(&dvrCapTrava);
  return NULL;
}

int proxyts_dvr_iniciar(const char *url, const char *cabs, const char *arquivoSaida, long long fimEpoch) {
  int idx = -1;
  if (!url || !url[0] || !arquivoSaida || !arquivoSaida[0]) return -1;
  pthread_mutex_lock(&dvrCapTrava);
  for (int i = 0; i < DVR_CAP_SLOTS; i++) {
    if (!dvrSlots[i].ocupado) { idx = i; break; }
  }
  if (idx < 0) {
    for (int i = 0; i < DVR_CAP_SLOTS; i++) {
      if (!dvrSlots[i].ativo) {
        if (dvrSlots[i].fioValido) {
          pthread_t old = dvrSlots[i].fio;
          dvrSlots[i].fioValido = 0;
          pthread_mutex_unlock(&dvrCapTrava);
          pthread_join(old, NULL);
          pthread_mutex_lock(&dvrCapTrava);
        }
        idx = i;
        break;
      }
    }
  }
  if (idx < 0) { pthread_mutex_unlock(&dvrCapTrava); return -1; }
  {
    DvrCapSlot *s = &dvrSlots[idx];
    if (s->fioValido) {
      pthread_t old = s->fio;
      s->fioValido = 0;
      pthread_mutex_unlock(&dvrCapTrava);
      pthread_join(old, NULL);
      pthread_mutex_lock(&dvrCapTrava);
    }
    memset(s, 0, sizeof *s);
    s->ocupado = 1;
    s->ativo = 1;
    s->inicioEm = (long long)time(NULL);
    s->fimEpoch = fimEpoch;
    snprintf(s->url, sizeof s->url, "%s", url);
    snprintf(s->cabs, sizeof s->cabs, "%s", cabs ? cabs : "");
    snprintf(s->arquivo, sizeof s->arquivo, "%s", arquivoSaida);
    if (pthread_create(&s->fio, NULL, dvrCapFio, s) != 0) {
      s->ocupado = 0;
      s->ativo = 0;
      pthread_mutex_unlock(&dvrCapTrava);
      return -1;
    }
    s->fioValido = 1;
  }
  pthread_mutex_unlock(&dvrCapTrava);
  return idx + 1;
}

int proxyts_dvr_ativo(int slot) {
  int i = slot - 1, a = 0;
  if (i < 0 || i >= DVR_CAP_SLOTS) return 0;
  pthread_mutex_lock(&dvrCapTrava);
  a = dvrSlots[i].ocupado && dvrSlots[i].ativo;
  pthread_mutex_unlock(&dvrCapTrava);
  return a;
}

int proxyts_dvr_estado(int slot, ProxytsDvrEstado *out) {
  int i = slot - 1;
  if (!out || i < 0 || i >= DVR_CAP_SLOTS) return 0;
  pthread_mutex_lock(&dvrCapTrava);
  memset(out, 0, sizeof *out);
  if (!dvrSlots[i].ocupado) { pthread_mutex_unlock(&dvrCapTrava); return 0; }
  out->ativo = dvrSlots[i].ativo;
  out->concluiu = dvrSlots[i].concluiu;
  out->erro = dvrSlots[i].erro;
  out->bytes = dvrSlots[i].bytes;
  out->inicioEm = dvrSlots[i].inicioEm;
  snprintf(out->url, sizeof out->url, "%s", dvrSlots[i].url);
  snprintf(out->arquivo, sizeof out->arquivo, "%s", dvrSlots[i].arquivo);
  snprintf(out->erroMsg, sizeof out->erroMsg, "%s", dvrSlots[i].erroMsg);
  pthread_mutex_unlock(&dvrCapTrava);
  return 1;
}

void proxyts_dvr_parar(int slot) {
  int i = slot - 1, juntar = 0;
  pthread_t fio;
  if (i < 0 || i >= DVR_CAP_SLOTS) return;
  pthread_mutex_lock(&dvrCapTrava);
  if (dvrSlots[i].ocupado) {
    dvrSlots[i].parar = 1;
    if (dvrSlots[i].fioValido) {
      fio = dvrSlots[i].fio;
      dvrSlots[i].fioValido = 0;
      juntar = 1;
    }
  }
  pthread_mutex_unlock(&dvrCapTrava);
  if (juntar) pthread_join(fio, NULL);
}
#endif
