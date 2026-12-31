#define _POSIX_C_SOURCE 200809L
#include "dc_proxy.h"
#include "dc_seek.h"
#include <arpa/inet.h>

#include <errno.h>
#include <fcntl.h>
#include <netinet/in.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <unistd.h>

#ifndef MSG_NOSIGNAL
#define MSG_NOSIGNAL 0
#endif

#define DC_PEDIDO_MAX 8192
#define DC_BLOCO 65536
#define DC_IO_SEG 2

static int novoToken(char *out) {
  unsigned char b[8];
  int fd = open("/dev/urandom", O_RDONLY);
  int i;
  if (fd < 0) return 0;
  if (read(fd, b, sizeof b) != (ssize_t)sizeof b) {
    close(fd);
    return 0;
  }
  close(fd);
  for (i = 0; i < 8; i++) sprintf(out + i * 2, "%02x", b[i]);
  out[16] = 0;
  return 1;
}

static void prazoIo(int fd) {
  struct timeval tv;
  tv.tv_sec = DC_IO_SEG;
  tv.tv_usec = 0;
  setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof tv);
  setsockopt(fd, SOL_SOCKET, SO_SNDTIMEO, &tv, sizeof tv);
#ifdef SO_NOSIGPIPE
  {
    int um = 1;
    setsockopt(fd, SOL_SOCKET, SO_NOSIGPIPE, &um, sizeof um);
  }
#endif
}

static int enviarTudo(int fd, const void *dados, size_t tam) {
  const char *p = dados;
  while (tam) {
    ssize_t n = send(fd, p, tam, MSG_NOSIGNAL);
    if (n < 0 && errno == EINTR) continue;
    if (n <= 0) return 0;
    p += n;
    tam -= (size_t)n;
  }
  return 1;
}

static int lerPedido(int fd, char *buf, size_t n) {
  size_t got = 0;
  while (got + 1 < n) {
    ssize_t r = recv(fd, buf + got, n - 1 - got, 0);
    if (r < 0 && errno == EINTR) continue;
    if (r <= 0) break;
    got += (size_t)r;
    buf[got] = 0;
    if (strstr(buf, "\r\n\r\n")) return 1;
  }
  return 0;
}

static int caminhoOk(const DcProxy *p, const char *req) {
  const char *s = strchr(req, ' ');
  const char *e;
  size_t n, t;
  if (!s) return 0;
  s++;
  e = strchr(s, ' ');
  if (!e) return 0;
  n = (size_t)(e - s);
  t = strlen(p->token);
  return n == t + 1 && s[0] == '/' && !memcmp(s + 1, p->token, t);
}

static int lerNum(const char **s, long long *out) {
  const char *p = *s;
  unsigned long long v = 0;
  if (*p < '0' || *p > '9') return 0;
  while (*p >= '0' && *p <= '9') {
    unsigned d = (unsigned)(*p - '0');
    if (v > (9223372036854775807ULL - d) / 10ULL) return 0;
    v = v * 10ULL + d;
    p++;
  }
  *s = p;
  *out = (long long)v;
  return 1;
}

static int faixa(const char *req, int64_t tamanho, int64_t *inicio, int64_t *fim) {
  const char *h = req;
  const char *r;
  long long a = 0, b = -1;
  *inicio = 0;
  *fim = tamanho;
  while (h && *h) {
    if (!strncasecmp(h, "Range:", 6)) break;
    h = strstr(h, "\r\n");
    if (!h) return 1;
    h += 2;
  }
  if (!h || !*h) return 1;
  r = h + 6;
  while (*r == ' ') r++;
  if (strncasecmp(r, "bytes=", 6)) return 0;
  r += 6;
  while (*r == ' ') r++;
  if (*r == '-') {
    long long n;
    r++;
    if (!lerNum(&r, &n) || n <= 0) return 0;
    if (n > tamanho) n = tamanho;
    *inicio = tamanho - n;
    *fim = tamanho;
    return 1;
  }
  if (!lerNum(&r, &a) || *r != '-') return 0;
  r++;
  if (*r >= '0' && *r <= '9') {
    if (!lerNum(&r, &b)) return 0;
  } else {
    b = tamanho - 1;
  }
  if (a < 0 || a >= tamanho) return 0;
  if (b >= tamanho) b = tamanho - 1;
  if (b < a) return 0;
  *inicio = a;
  *fim = b + 1;
  return 1;
}

static void marcar(DcProxy *p, int cache) {
  pthread_mutex_lock(&p->trava);
  if (cache) p->cacheHits++;
  else p->origemHits++;
  pthread_mutex_unlock(&p->trava);
}

static int buscarSeguro(DcProxy *p, int64_t inicio, void *buf, size_t tam) {
  int ok;
  pthread_mutex_lock(&p->buscaTrava);
  ok = p->buscar(p->ctx, inicio, buf, tam);
  pthread_mutex_unlock(&p->buscaTrava);
  return ok;
}

static int corpoCache(DcProxy *p, int fd, int64_t inicio, int64_t fim) {
  char bloco[DC_BLOCO];
  while (inicio < fim) {
    size_t n = (size_t)(fim - inicio);
    if (n > sizeof bloco) n = sizeof bloco;
    if (dc_prefixo_ler(&p->prefixo, inicio, bloco, n) != DC_OK) return 0;
    if (!enviarTudo(fd, bloco, n)) return 0;
    inicio += (int64_t)n;
  }
  return 1;
}

static int corpoOrigem(DcProxy *p, int fd, int64_t inicio, int64_t fim) {
  char bloco[DC_BLOCO];
  while (inicio < fim) {
    size_t n = (size_t)(fim - inicio);
    if (n > sizeof bloco) n = sizeof bloco;
    if (!buscarSeguro(p, inicio, bloco, n)) return 0;
    if (!enviarTudo(fd, bloco, n)) return 0;
    inicio += (int64_t)n;
  }
  return 1;
}

static int cacheAindaServe(DcProxy *p, int64_t inicio) {
  char b;
  return dc_prefixo_ler(&p->prefixo, inicio, &b, 1) == DC_OK;
}

static void atender(DcProxy *p, int fd) {
  char req[DC_PEDIDO_MAX];
  char cab[512];
  int64_t inicio, fim, tam;
  int head, parcial;
  DcSeek onde;
  if (!lerPedido(fd, req, sizeof req)) return;
  head = !strncmp(req, "HEAD ", 5);
  if (!head && strncmp(req, "GET ", 4)) {
    const char *nao = "HTTP/1.1 405 Method Not Allowed\r\nConnection: close\r\nContent-Length: 0\r\n\r\n";
    enviarTudo(fd, nao, strlen(nao));
    return;
  }
  if (!caminhoOk(p, req)) {
    const char *nao = "HTTP/1.1 404 Not Found\r\nConnection: close\r\nContent-Length: 0\r\n\r\n";
    enviarTudo(fd, nao, strlen(nao));
    return;
  }
  if (!faixa(req, p->tamanho, &inicio, &fim)) {
    snprintf(cab, sizeof cab,
             "HTTP/1.1 416 Range Not Satisfiable\r\nContent-Range: bytes */%lld\r\n"
             "Connection: close\r\nContent-Length: 0\r\n\r\n",
             (long long)p->tamanho);
    enviarTudo(fd, cab, strlen(cab));
    return;
  }
  parcial = !(inicio == 0 && fim == p->tamanho);
  onde = dc_seek_decidir(&p->prefixo, inicio, fim);
  if (onde == DC_SEEK_CANCELADO) {
    const char *indisp = "HTTP/1.1 503 Service Unavailable\r\nConnection: close\r\nContent-Length: 0\r\n\r\n";
    enviarTudo(fd, indisp, strlen(indisp));
    return;
  }
  if (onde == DC_SEEK_ERRO ||
      (onde == DC_SEEK_CACHE && !cacheAindaServe(p, inicio)))
    onde = DC_SEEK_ORIGEM;
  tam = fim - inicio;
  if (parcial)
    snprintf(cab, sizeof cab,
             "HTTP/1.1 206 Partial Content\r\nAccept-Ranges: bytes\r\n"
             "Content-Range: bytes %lld-%lld/%lld\r\nContent-Length: %lld\r\n"
             "Connection: close\r\n\r\n",
             (long long)inicio, (long long)(fim - 1), (long long)p->tamanho,
             (long long)tam);
  else
    snprintf(cab, sizeof cab,
             "HTTP/1.1 200 OK\r\nAccept-Ranges: bytes\r\nContent-Length: %lld\r\n"
             "Connection: close\r\n\r\n",
             (long long)tam);
  if (!enviarTudo(fd, cab, strlen(cab)) || head) {
    if (head) marcar(p, onde == DC_SEEK_CACHE);
    return;
  }
  marcar(p, onde == DC_SEEK_CACHE);
  if (onde == DC_SEEK_CACHE && corpoCache(p, fd, inicio, fim)) return;
  if (onde == DC_SEEK_CACHE) {
    // Cabeçalhos já saíram; o cliente vê corpo curto se o cache cair agora.
    return;
  }
  corpoOrigem(p, fd, inicio, fim);
}

static void *fioAceitar(void *arg) {
  DcProxy *p = arg;
  for (;;) {
    int fd, parar;
    pthread_mutex_lock(&p->trava);
    parar = p->parar;
    pthread_mutex_unlock(&p->trava);
    if (parar) break;
    fd = accept(p->ouvir, NULL, NULL);
    if (fd < 0) {
      if (errno == EINTR || errno == ECONNABORTED) continue;
      pthread_mutex_lock(&p->trava);
      parar = p->parar;
      pthread_mutex_unlock(&p->trava);
      if (parar) break;
      usleep(1000);
      continue;
    }
    prazoIo(fd);
    pthread_mutex_lock(&p->trava);
    p->cliente = fd;
    parar = p->parar;
    pthread_mutex_unlock(&p->trava);
    if (!parar) atender(p, fd);
    pthread_mutex_lock(&p->trava);
    if (p->cliente == fd) p->cliente = -1;
    pthread_mutex_unlock(&p->trava);
    close(fd);
  }
  return NULL;
}

static void *fioProduzir(void *arg) {
  DcProxy *p = arg;
  char bloco[DC_BLOCO];
  for (;;) {
    int64_t inicio, teto, tamanho, publicado;
    size_t n;
    pthread_mutex_lock(&p->prefixo.trava);
    publicado = p->prefixo.publicado;
    pthread_mutex_unlock(&p->prefixo.trava);
    pthread_mutex_lock(&p->trava);
    while (!p->parar && publicado >= p->teto && publicado < p->tamanho) {
      pthread_cond_wait(&p->mudou, &p->trava);
      pthread_mutex_unlock(&p->trava);
      pthread_mutex_lock(&p->prefixo.trava);
      publicado = p->prefixo.publicado;
      pthread_mutex_unlock(&p->prefixo.trava);
      pthread_mutex_lock(&p->trava);
    }
    if (p->parar || publicado >= p->tamanho) {
      pthread_mutex_unlock(&p->trava);
      break;
    }
    inicio = publicado;
    teto = p->teto;
    tamanho = p->tamanho;
    pthread_mutex_unlock(&p->trava);
    n = (size_t)(tamanho - inicio);
    if ((int64_t)n > teto - inicio) n = (size_t)(teto - inicio);
    if (n > sizeof bloco) n = sizeof bloco;
    if (!n || !buscarSeguro(p, inicio, bloco, n)) break;
    if (dc_prefixo_gravar(&p->prefixo, bloco, n) != DC_OK) break;
  }
  return NULL;
}

int dc_proxy_iniciar(DcProxy *p, int fd, int64_t tamanho,
                     DcProxyBuscar buscar, void *ctx) {
  struct sockaddr_in a;
  socklen_t alen = sizeof a;
  int um = 1;
  if (!p || fd < 0 || tamanho <= 0 || !buscar) return 0;
  memset(p, 0, sizeof *p);
  p->fd = fd;
  p->tamanho = tamanho;
  p->teto = tamanho;
  p->buscar = buscar;
  p->ctx = ctx;
  p->ouvir = -1;
  p->cliente = -1;
  if (!novoToken(p->token)) return 0;
  if (!dc_prefixo_iniciar(&p->prefixo, fd, tamanho)) return 0;
  if (pthread_mutex_init(&p->trava, NULL)) goto falhaPrefixo;
  if (pthread_mutex_init(&p->buscaTrava, NULL)) goto falhaTrava;
  if (pthread_cond_init(&p->mudou, NULL)) goto falhaBusca;
  p->ouvir = socket(AF_INET, SOCK_STREAM, 0);
  if (p->ouvir < 0) goto falhaCond;
  setsockopt(p->ouvir, SOL_SOCKET, SO_REUSEADDR, &um, sizeof um);
  memset(&a, 0, sizeof a);
  a.sin_family = AF_INET;
  if (inet_pton(AF_INET, "127.0.0.1", &a.sin_addr) != 1) goto falhaSock;
  a.sin_port = 0;
  if (bind(p->ouvir, (struct sockaddr *)&a, sizeof a) ||
      listen(p->ouvir, 8) ||
      getsockname(p->ouvir, (struct sockaddr *)&a, &alen))
    goto falhaSock;
  p->porta = ntohs(a.sin_port);
  if (snprintf(p->url, sizeof p->url, "http://127.0.0.1:%d/%s", p->porta, p->token) >= (int)sizeof p->url)
    goto falhaSock;
  if (pthread_create(&p->produzir, NULL, fioProduzir, p)) goto falhaSock;
  if (pthread_create(&p->aceitar, NULL, fioAceitar, p)) {
    pthread_mutex_lock(&p->trava);
    p->parar = 1;
    pthread_cond_signal(&p->mudou);
    pthread_mutex_unlock(&p->trava);
    pthread_join(p->produzir, NULL);
    goto falhaSock;
  }
  p->vivo = 1;
  return 1;
falhaSock:
  if (p->ouvir >= 0) close(p->ouvir);
falhaCond:
  pthread_cond_destroy(&p->mudou);
falhaBusca:
  pthread_mutex_destroy(&p->buscaTrava);
falhaTrava:
  pthread_mutex_destroy(&p->trava);
falhaPrefixo:
  dc_prefixo_destruir(&p->prefixo);
  return 0;
}

void dc_proxy_teto(DcProxy *p, int64_t teto) {
  if (!p || !p->vivo) return;
  pthread_mutex_lock(&p->trava);
  if (teto < 0) teto = 0;
  if (teto > p->tamanho) teto = p->tamanho;
  p->teto = teto;
  pthread_cond_signal(&p->mudou);
  pthread_mutex_unlock(&p->trava);
}

int64_t dc_proxy_publicado(DcProxy *p) {
  int64_t n;
  if (!p) return 0;
  pthread_mutex_lock(&p->prefixo.trava);
  n = p->prefixo.publicado;
  pthread_mutex_unlock(&p->prefixo.trava);
  return n;
}

unsigned dc_proxy_cache_hits(DcProxy *p) {
  unsigned n;
  pthread_mutex_lock(&p->trava);
  n = p->cacheHits;
  pthread_mutex_unlock(&p->trava);
  return n;
}

unsigned dc_proxy_origem_hits(DcProxy *p) {
  unsigned n;
  pthread_mutex_lock(&p->trava);
  n = p->origemHits;
  pthread_mutex_unlock(&p->trava);
  return n;
}

const char *dc_proxy_url(const DcProxy *p) {
  return p && p->vivo ? p->url : "";
}

void dc_proxy_parar(DcProxy *p) {
  int cliente;
  if (!p || !p->vivo) return;
  pthread_mutex_lock(&p->trava);
  p->parar = 1;
  cliente = p->cliente;
  pthread_cond_signal(&p->mudou);
  pthread_mutex_unlock(&p->trava);
  dc_prefixo_cancelar(&p->prefixo);
  if (p->ouvir >= 0) {
    shutdown(p->ouvir, SHUT_RDWR);
    close(p->ouvir);
    p->ouvir = -1;
  }
  if (cliente >= 0) shutdown(cliente, SHUT_RDWR);
  pthread_join(p->aceitar, NULL);
  pthread_join(p->produzir, NULL);
  pthread_cond_destroy(&p->mudou);
  pthread_mutex_destroy(&p->buscaTrava);
  pthread_mutex_destroy(&p->trava);
  dc_prefixo_destruir(&p->prefixo);
  p->vivo = 0;
  p->url[0] = 0;
}
