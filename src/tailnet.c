#ifndef _GNU_SOURCE
#define _GNU_SOURCE   // dladdr
#endif
#include "tailnet.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#if defined(__EMSCRIPTEN__) || defined(_WIN32) || defined(NV_IOS)
void tailnet_info(TailnetInfo *o) { memset(o, 0, sizeof *o); }
void tailnet_arranque(void) {}
int tailnet_conectar(void) { return 0; }
void tailnet_cancelar(void) {}
void tailnet_sair(void) {}
int tailnet_e_dela(const char *u) { (void)u; return 0; }
const char *tailnet_proxy(const char *u, char *b, size_t n) { (void)u; if (n) b[0] = 0; return b; }
const char *tailnet_local(const char *u, char *b, size_t n) { (void)b; (void)n; return u; }
#else
#include "dados.h"
#include "js.h"
#include <arpa/inet.h>
#include <dirent.h>
#include <dlfcn.h>
#include <errno.h>
#include <netinet/tcp.h>
#include <poll.h>
#include <pthread.h>
#include <strings.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/time.h>
#include <time.h>
#include <unistd.h>
#ifndef MSG_NOSIGNAL
#define MSG_NOSIGNAL 0
#endif
#define MARCA "tailnet.txt"   // existe = a pessoa conectou; religar no arranque

static struct {
  int (*novo)(void), (*comecar)(int), (*fechar)(int), (*set_dir)(int, const char *), (*set_nome)(int, const char *), (*set_log)(int, int),
      (*set_control)(int, const char *), (*set_chave)(int, const char *), (*discar)(int, const char *, const char *, int *), (*loopback)(int, char *, size_t, char *, char *),
      (*status)(int, char **), (*erro)(int, char *, size_t);
} L;
static pthread_mutex_t trava = PTHREAD_MUTEX_INITIALIZER;
static TailnetInfo pub;                 // com a trava
static int tentou, tem, vivo, parar, sair, sd = -1;
static char lo[64], credProxy[40], credApi[40];

static int existeLib(char *p, size_t n) {
  Dl_info d;
  const char *e = getenv("NUVIO_TAILNET_LIB"), *b;
  if (e && e[0]) { snprintf(p, n, "%s", e); return access(p, R_OK) == 0; }
#ifdef NV_ANDROID
  snprintf(p, n, "libnuviotail.so");   // na pasta nativa do APK: o dlopen acha pelo nome
  if (dladdr((void *)(uintptr_t)existeLib, &d) && d.dli_fname && (b = strrchr(d.dli_fname, '/'))) {
    char q[600]; snprintf(q, sizeof q, "%.*s/libnuviotail.so", (int)(b - d.dli_fname), d.dli_fname);
    if (access(q, R_OK) == 0) return 1;
  }
  { void *h = dlopen(p, RTLD_LAZY | RTLD_NOLOAD); if (h) return 1; }
  return 0;
#else
  { char q[600]; ssize_t k = readlink("/proc/self/exe", q, sizeof q - 1);
    if (k > 0) { q[k] = 0; if ((b = strrchr(q, '/'))) { snprintf(p, n, "%.*s/libnuviotail.so", (int)(b - q), q); if (access(p, R_OK) == 0) return 1; } } }
  if (dladdr((void *)(uintptr_t)existeLib, &d) && d.dli_fname && (b = strrchr(d.dli_fname, '/'))) { snprintf(p, n, "%.*s/libnuviotail.so", (int)(b - d.dli_fname), d.dli_fname); return access(p, R_OK) == 0; }
  return 0;
#endif
}
static int ha(void) { char p[700]; if (!tentou) { tentou = 1; tem = existeLib(p, sizeof p); } return tem; }
static int abrirLib(void) {
  static int ok;
  char p[700];
  void *h;
  if (ok) return 1;
  if (!existeLib(p, sizeof p)) return 0;
  if (!(h = dlopen(p, RTLD_NOW | RTLD_LOCAL))) { const char *e = dlerror(); printf("[tailnet] dlopen: %s\n", e ? e : "?"); fflush(stdout); return 0; }
#define S(c, n) (*(void **)&L.c = dlsym(h, "tailscale_" n))
  ok = S(novo, "new") && S(comecar, "start") && S(fechar, "close") && S(set_dir, "set_dir") && S(set_nome, "set_hostname") && S(set_log, "set_logfd") &&
       S(set_control, "set_control_url") && S(set_chave, "set_authkey") && S(discar, "dial") && S(loopback, "loopback") && S(status, "status_json") && S(erro, "errmsg");
#undef S
  return ok;
}
static void pasta(char *p, size_t n) { snprintf(p, n, "%s/tailnet", dados_dir() ? dados_dir() : "."); }
static void apagar(const char *p, int fundo) {
  DIR *d = opendir(p);
  struct dirent *e;
  while (d && (e = readdir(d))) {
    char f[1200];
    struct stat s;
    if (!strcmp(e->d_name, ".") || !strcmp(e->d_name, "..") || snprintf(f, sizeof f, "%s/%s", p, e->d_name) >= (int)sizeof f || lstat(f, &s)) continue;
    if (S_ISDIR(s.st_mode)) { if (fundo < 6) apagar(f, fundo + 1); } else unlink(f);
  }
  if (d) closedir(d);
  rmdir(p);
}
static int ligar(const char *ip, int porta) {
  struct sockaddr_in a = { 0 };
  struct timeval t = { 5, 0 };
  int fd = socket(AF_INET, SOCK_STREAM, 0);
  if (fd < 0) return -1;
  a.sin_family = AF_INET; a.sin_port = htons((unsigned short)porta); inet_pton(AF_INET, ip, &a.sin_addr);
  setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &t, sizeof t); setsockopt(fd, SOL_SOCKET, SO_SNDTIMEO, &t, sizeof t);
  if (connect(fd, (struct sockaddr *)&a, sizeof a)) { close(fd); return -1; }
  return fd;
}
// Tira a TV da conta de verdade: so fechar deixaria o aparelho la, desligado.
static void logout(void) {
  static const char B[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
  char c[48], b64[80] = "", q[400], *p = strrchr(lo, ':');
  size_t i, k = 0, n;
  int fd;
  if (!p || (fd = ligar("127.0.0.1", atoi(p + 1))) < 0) return;
  n = (size_t)snprintf(c, sizeof c, ":%s", credApi);
  for (i = 0; i < n; i += 3) {
    unsigned v = (unsigned char)c[i] << 16 | (i + 1 < n ? (unsigned char)c[i + 1] << 8 : 0) | (i + 2 < n ? (unsigned char)c[i + 2] : 0);
    b64[k++] = B[v >> 18]; b64[k++] = B[v >> 12 & 63]; b64[k++] = i + 1 < n ? B[v >> 6 & 63] : '='; b64[k++] = i + 2 < n ? B[v & 63] : '=';
  }
  b64[k] = 0;
  n = (size_t)snprintf(q, sizeof q, "POST /localapi/v0/logout HTTP/1.1\r\nHost: %s\r\nSec-Tailscale: localapi\r\nAuthorization: Basic %s\r\nContent-Length: 0\r\nConnection: close\r\n\r\n", lo, b64);
  if (send(fd, q, n, MSG_NOSIGNAL) == (ssize_t)n) { ssize_t r = recv(fd, q, sizeof q - 1, 0); if (r > 12) { q[r] = 0; printf("[tailnet] logout %.3s\n", q + 9); fflush(stdout); } }
  close(fd);
}
// "Peer":{"nodekey":{...},...}
static void lerPares(const char *p, const char *f, TailnetInfo *o) {
  while (p && p < f && o->nPares < TAILNET_PARES) {
    const char *v, *vf, *ip, *q;
    TailnetPar *a = &o->par[o->nPares];
    char s[80];
    if (!(p = strchr(p, '"')) || p >= f || !(p = strchr(p + 1, '"')) || !(v = strchr(p, '{')) || v >= f || !(vf = js_fim(v)) || vf > f) return;
    p = vf;
    memset(a, 0, sizeof *a);
    if (!js_texto_raiz_em(v, vf, "HostName", a->nome, sizeof a->nome)) continue;
    if (js_texto_raiz_em(v, vf, "DNSName", s, sizeof s) && s[0] && s[0] != '.') { s[strcspn(s, ".")] = 0; snprintf(a->nome, sizeof a->nome, "%s", s); }
    if ((ip = js_valor_raiz_em(v, vf, "TailscaleIPs")) && *ip == '[' && (q = strchr(ip, '"')) && q < vf) snprintf(a->ip, sizeof a->ip, "%.*s", (int)strcspn(q + 1, "\""), q + 1);
    a->online = (q = js_valor_raiz_em(v, vf, "Online")) && !strncmp(q, "true", 4);
    if ((q = js_valor_raiz_em(v, vf, "Active")) && !strncmp(q, "true", 4)) a->caminho = js_texto_raiz_em(v, vf, "CurAddr", s, sizeof s) && s[0] ? 1 : 2;
    o->nPares++;
  }
}
#ifdef NV_TESTE_TAILNET
void tailnet_ler_teste(const char *j, TailnetInfo *o);
#endif
static void lerStatus(const char *j, TailnetInfo *o) {
  const char *f = j + strlen(j), *p, *pf;
  char st[24] = "", id[32] = "";
  js_texto_raiz(j, "BackendState", st, sizeof st);
  js_texto_raiz(j, "AuthURL", o->url, sizeof o->url);
  if ((p = js_valor_raiz_em(j, f, "Self")) && *p == '{' && (pf = js_fim(p))) {
    js_texto_raiz_em(p, pf, "HostName", o->nome, sizeof o->nome);
    snprintf(id, sizeof id, "%.0f", js_num(p, pf, "UserID", 0));
  }
  if ((p = js_valor_raiz_em(j, f, "User")) && *p == '{' && (pf = js_fim(p)) && id[0]) {
    const char *u = js_valor_raiz_em(p, pf, id), *uf;
    if (u && *u == '{' && (uf = js_fim(u))) js_texto_raiz_em(u, uf, "LoginName", o->conta, sizeof o->conta);
  }
  o->estado = !strcmp(st, "Running") ? TAILNET_CONECTADO : o->url[0] ? TAILNET_AGUARDANDO : TAILNET_LIGANDO;
  if (o->estado == TAILNET_CONECTADO) { o->url[0] = 0; if ((p = js_valor_raiz_em(j, f, "Peer")) && *p == '{' && (pf = js_fim(p))) lerPares(p + 1, pf, o); }
}
#ifdef NV_TESTE_TAILNET
void tailnet_ler_teste(const char *j, TailnetInfo *o) { memset(o, 0, sizeof *o); lerStatus(j, o); }
#endif
static void publicar(const TailnetInfo *i) { pthread_mutex_lock(&trava); pub = *i; pthread_mutex_unlock(&trava); }
static void falhar(const char *q, int s) {
  TailnetInfo i;
  char e[200] = "";
  memset(&i, 0, sizeof i); i.estado = TAILNET_ERRO;
  if (s >= 0) L.erro(s, e, sizeof e);
  snprintf(i.erro, sizeof i.erro, "%.150s", e[0] ? e : q);
  printf("[tailnet] %s\n", q); fflush(stdout);
  publicar(&i);
}
static void *fio(void *u) {
  char d[600];
  const char *e;
  int s, k = 0, fim;
  (void)u;
  if (!abrirLib()) { falhar("biblioteca", -1); goto fora; }
  pasta(d, sizeof d); mkdir(d, 0700);
  s = L.novo();
  L.set_dir(s, d); L.set_nome(s, "nuvio-tv"); L.set_log(s, getenv("NUVIO_TAILNET_LOG") ? 2 : -1);
  if ((e = getenv("NUVIO_TAILNET_CONTROL")) && e[0]) L.set_control(s, e);      // Headscale e testes
  if ((e = getenv("NUVIO_TAILNET_CHAVE")) && e[0]) L.set_chave(s, e);
  if (L.comecar(s) || L.loopback(s, lo, sizeof lo, credProxy, credApi)) { falhar("start", s); L.fechar(s); goto fora; }
  pthread_mutex_lock(&trava); sd = s; pthread_mutex_unlock(&trava);
  for (;;) {
    char *j = NULL;
    TailnetInfo i;
    pthread_mutex_lock(&trava); fim = parar; pthread_mutex_unlock(&trava);
    if (fim) break;
    memset(&i, 0, sizeof i);
    if (k++ % (pub.estado == TAILNET_CONECTADO ? 25 : 5) == 0 && !L.status(s, &j) && j) {
      lerStatus(j, &i);
      if (i.estado == TAILNET_CONECTADO && pub.estado != TAILNET_CONECTADO) { dados_gravar(MARCA, "1\n"); printf("[tailnet] conectado, %d aparelhos\n", i.nPares); fflush(stdout); }
      publicar(&i);
    }
    free(j);
    usleep(200000);
  }
  if (sair) logout();
  pthread_mutex_lock(&trava); sd = -1; pthread_mutex_unlock(&trava);
  L.fechar(s);
  if (sair) { dados_apagar(MARCA); apagar(d, 0); }
  { TailnetInfo i; memset(&i, 0, sizeof i); i.estado = TAILNET_DESLIGADO; publicar(&i); }
fora:
  pthread_mutex_lock(&trava); vivo = parar = sair = 0; pthread_mutex_unlock(&trava);
  return NULL;
}
void tailnet_info(TailnetInfo *o) {
  pthread_mutex_lock(&trava);
  *o = pub;
  if (!o->estado) o->estado = ha() ? TAILNET_DESLIGADO : TAILNET_FORA;
  pthread_mutex_unlock(&trava);
}
int tailnet_conectar(void) {
  pthread_t t;
  int ok = 1;
  pthread_mutex_lock(&trava);
  if (!ha()) ok = 0;
  else if (!vivo) {
    memset(&pub, 0, sizeof pub); pub.estado = TAILNET_LIGANDO; parar = sair = 0; vivo = 1;
    if (pthread_create(&t, NULL, fio, NULL)) { vivo = 0; pub.estado = TAILNET_ERRO; ok = 0; } else pthread_detach(t);
  }
  pthread_mutex_unlock(&trava);
  return ok;
}
void tailnet_cancelar(void) { pthread_mutex_lock(&trava); if (vivo && pub.estado != TAILNET_CONECTADO) parar = sair = 1; else if (!vivo) memset(&pub, 0, sizeof pub); pthread_mutex_unlock(&trava); }
void tailnet_sair(void) { pthread_mutex_lock(&trava); if (vivo) parar = sair = 1; pthread_mutex_unlock(&trava); }
void tailnet_arranque(void) { char *m = dados_ler(MARCA); if (m) tailnet_conectar(); free(m); }

// --- PARA ONDE VAI CADA ENDERECO -----------------------------------------------------------
static size_t hostDe(const char *u, char *h, size_t n, int *porta) {   // devolve onde comeca o caminho; 0 = nao e http
  const char *p = u && !strncasecmp(u, "http://", 7) ? u + 7 : u && !strncasecmp(u, "https://", 8) ? u + 8 : NULL, *f, *a;
  size_t k;
  if (!p) return 0;
  f = p + strcspn(p, "/?#");
  for (a = p; a < f; a++) if (*a == '@') p = a + 1;
  k = strcspn(p, ":/?#");
  if (!k || k >= n) return 0;
  memcpy(h, p, k); h[k] = 0;
  *porta = p[k] == ':' ? atoi(p + k + 1) : u[4] == 's' || u[4] == 'S' ? 443 : 80;
  return (size_t)(f - u);
}
int tailnet_e_dela(const char *u) {
  char h[256];
  struct in_addr a;
  int p;
  size_t k;
  if (!hostDe(u, h, sizeof h, &p)) return 0;
  if (inet_pton(AF_INET, h, &a) == 1) return ntohl(a.s_addr) >> 22 == 0x64400000u >> 22;
  k = strlen(h);
  return k > 7 && !strcasecmp(h + k - 7, ".ts.net");
}
const char *tailnet_proxy(const char *u, char *b, size_t n) {
  if (n) b[0] = 0;
  pthread_mutex_lock(&trava);
  if (sd >= 0 && pub.estado == TAILNET_CONECTADO && tailnet_e_dela(u)) snprintf(b, n, "socks5h://tsnet:%s@%s", credProxy, lo);
  pthread_mutex_unlock(&trava);
  return b;
}
#define PONTES 8
static struct { char h[256]; int porta, local, fd; } ponte[PONTES];   // com a trava
static int nPontes, conexoes;
typedef struct { int c; char alvo[280]; } Par;
static int tudo(int fd, const char *b, ssize_t n) { while (n > 0) { ssize_t w = write(fd, b, (size_t)n); if (w < 0 && errno == EINTR) continue; if (w <= 0) return 0; b += w; n -= w; } return 1; }
static void *levar(void *u) {
  Par *p = u;
  int t = -1, s, i, on = 1;
  char *b = malloc(65536);
  pthread_mutex_lock(&trava); s = sd; pthread_mutex_unlock(&trava);
  if (b && s >= 0 && !L.discar(s, "tcp", p->alvo, &t) && t >= 0) {
    struct pollfd f[2] = { { p->c, POLLIN, 0 }, { t, POLLIN, 0 } };
    setsockopt(p->c, IPPROTO_TCP, TCP_NODELAY, &on, sizeof on);
#ifdef SO_NOSIGPIPE
    setsockopt(p->c, SOL_SOCKET, SO_NOSIGPIPE, &on, sizeof on); setsockopt(t, SOL_SOCKET, SO_NOSIGPIPE, &on, sizeof on);
#endif
    for (;;) {
      int r = poll(f, 2, 120000);
      if (r < 0 && errno == EINTR) continue;
      if (r <= 0) break;   // dois minutos sem nada dos dois lados
      for (i = 0; i < 2; i++) if (f[i].revents) { ssize_t k = read(f[i].fd, b, 65536); if (k <= 0 || !tudo(f[!i].fd, b, k)) goto fim; }
    }
  }
fim:
  free(b);
  if (t >= 0) close(t);
  close(p->c); free(p);
  pthread_mutex_lock(&trava); conexoes--; pthread_mutex_unlock(&trava);
  return NULL;
}
static void *aceitar(void *u) {
  int k = (int)(intptr_t)u, fd = ponte[k].fd;
  for (;;) {
    int c = accept(fd, NULL, NULL), cheio;
    Par *p;
    pthread_t t;
    if (c < 0) { if (errno == EINTR || errno == ECONNABORTED) continue; usleep(200000); continue; }
    pthread_mutex_lock(&trava); cheio = conexoes >= 24; if (!cheio) conexoes++; pthread_mutex_unlock(&trava);
    if (cheio) { close(c); continue; }
    p = malloc(sizeof *p);
    if (p) { p->c = c; snprintf(p->alvo, sizeof p->alvo, "%s:%d", ponte[k].h, ponte[k].porta); }
    if (!p || pthread_create(&t, NULL, levar, p)) { free(p); close(c); pthread_mutex_lock(&trava); conexoes--; pthread_mutex_unlock(&trava); continue; }
    pthread_detach(t);
  }
  return NULL;
}
const char *tailnet_local(const char *u, char *b, size_t n) {
  char h[256];
  int porta = 0, k, local = 0;
  size_t c = hostDe(u, h, sizeof h, &porta);
  if (!c || u[4] == 's' || u[4] == 'S' || !tailnet_e_dela(u)) return u;   // https: o certificado e do nome dele
  pthread_mutex_lock(&trava);
  if (sd >= 0 && pub.estado == TAILNET_CONECTADO) {
    for (k = 0; k < nPontes && (strcmp(ponte[k].h, h) || ponte[k].porta != porta); k++) {}
    if (k < nPontes) local = ponte[k].local;
    else if (nPontes < PONTES) {
      struct sockaddr_in a = { 0 };
      socklen_t l = sizeof a;
      pthread_t t;
      int fd = socket(AF_INET, SOCK_STREAM, 0);
      a.sin_family = AF_INET; a.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
      if (fd >= 0 && !bind(fd, (struct sockaddr *)&a, sizeof a) && !listen(fd, 16) && !getsockname(fd, (struct sockaddr *)&a, &l)) {
        snprintf(ponte[k].h, sizeof ponte[k].h, "%s", h); ponte[k].porta = porta; ponte[k].fd = fd; ponte[k].local = ntohs(a.sin_port);
        if (!pthread_create(&t, NULL, aceitar, (void *)(intptr_t)k)) { pthread_detach(t); nPontes++; local = ponte[k].local; } else close(fd);
      } else if (fd >= 0) close(fd);
    }
  }
  pthread_mutex_unlock(&trava);
  if (!local || snprintf(b, n, "http://127.0.0.1:%d%s", local, u + c) >= (int)n) return u;
  return b;
}
#endif
