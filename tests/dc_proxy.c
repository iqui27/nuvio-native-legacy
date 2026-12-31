#define _POSIX_C_SOURCE 200809L
#include <arpa/inet.h>
#include <assert.h>
#include <netinet/in.h>
#include <pthread.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>
#include "../src/experimental/dc_seek.h"
#include "../src/experimental/dc_proxy.h"

#define TAM (1024 * 1024)
#define PREFIXO (256 * 1024)

static unsigned char origem[TAM];

static unsigned char byteEm(int64_t i) {
  return (unsigned char)(i * 131 + 17);
}

static int buscar(void *ctx, int64_t inicio, void *buf, size_t tam) {
  (void)ctx;
  if (inicio < 0 || tam > (size_t)(TAM - inicio)) return 0;
  memcpy(buf, origem + inicio, tam);
  return 1;
}

static void encher(void) {
  for (int64_t i = 0; i < TAM; i++) origem[i] = byteEm(i);
}

static int portaDe(const char *url) {
  const char *p = strrchr(url, ':');
  assert(p);
  return atoi(p + 1);
}

static const char *caminhoDe(const char *url) {
  const char *p = strstr(url, "://");
  assert(p);
  p = strchr(p + 3, '/');
  assert(p && p[1]);
  return p;
}

static int conectar(int porta) {
  int fd = socket(AF_INET, SOCK_STREAM, 0);
  struct sockaddr_in a;
  assert(fd >= 0);
  memset(&a, 0, sizeof a);
  a.sin_family = AF_INET;
  a.sin_port = htons((uint16_t)porta);
  a.sin_addr.s_addr = htonl(0x7f000001u);
  assert(connect(fd, (struct sockaddr *)&a, sizeof a) == 0);
  return fd;
}

static size_t pedir(int porta, const char *req, char *resp, size_t n) {
  int fd = conectar(porta);
  size_t got = 0;
  assert(send(fd, req, strlen(req), 0) == (ssize_t)strlen(req));
  while (got + 1 < n) {
    ssize_t r = recv(fd, resp + got, n - 1 - got, 0);
    if (r <= 0) break;
    got += (size_t)r;
  }
  resp[got] = 0;
  close(fd);
  return got;
}

static const char *corpo(const char *resp) {
  const char *p = strstr(resp, "\r\n\r\n");
  assert(p);
  return p + 4;
}

static void esperarPublicado(DcProxy *p, int64_t alvo) {
  for (int i = 0; i < 5000; i++) {
    if (dc_proxy_publicado(p) >= alvo) return;
    usleep(1000);
  }
  assert(dc_proxy_publicado(p) >= alvo);
}

static void contrato(void) {
  FILE *f = tmpfile();
  DcPrefixo p;
  assert(f && dc_prefixo_iniciar(&p, fileno(f), TAM));
  assert(dc_seek_decidir(&p, 0, 4096) == DC_SEEK_ORIGEM);
  assert(dc_prefixo_gravar(&p, origem, PREFIXO) == DC_OK);
  assert(dc_seek_decidir(&p, 0, 4096) == DC_SEEK_CACHE);
  assert(dc_seek_decidir(&p, PREFIXO - 16, PREFIXO) == DC_SEEK_CACHE);
  assert(dc_seek_decidir(&p, PREFIXO - 8, PREFIXO + 8) == DC_SEEK_ORIGEM);
  assert(dc_seek_decidir(&p, 800000, 804096) == DC_SEEK_ORIGEM);
  assert(dc_seek_decidir(&p, -1, 10) == DC_SEEK_ERRO);
  assert(dc_seek_decidir(&p, 10, 10) == DC_SEEK_ERRO);
  assert(dc_seek_decidir(&p, 0, TAM + 1) == DC_SEEK_ERRO);
  dc_prefixo_cancelar(&p);
  assert(dc_seek_decidir(&p, 0, 16) == DC_SEEK_CANCELADO);
  dc_prefixo_destruir(&p);
  fclose(f);
}

static void proxyHttp(void) {
  FILE *f = tmpfile();
  DcProxy p;
  char resp[PREFIXO + 4096];
  char req[256];
  int porta;
  const char *caminho;
  unsigned cache0, origem0;
  assert(f && dc_proxy_iniciar(&p, fileno(f), TAM, buscar, NULL));
  assert(!strncmp(dc_proxy_url(&p), "http://127.0.0.1:", 17));
  porta = portaDe(dc_proxy_url(&p));
  caminho = caminhoDe(dc_proxy_url(&p));
  dc_proxy_teto(&p, PREFIXO);
  esperarPublicado(&p, PREFIXO);
  assert(dc_proxy_publicado(&p) == PREFIXO);

  cache0 = dc_proxy_cache_hits(&p);
  origem0 = dc_proxy_origem_hits(&p);
  snprintf(req, sizeof req,
           "GET %s HTTP/1.1\r\nHost: 127.0.0.1\r\nRange: bytes=0-4095\r\n\r\n",
           caminho);
  pedir(porta, req, resp, sizeof resp);
  assert(!strncmp(resp, "HTTP/1.1 206", 12));
  assert(strstr(resp, "Content-Range: bytes 0-4095/"));
  assert(dc_proxy_cache_hits(&p) == cache0 + 1);
  assert(dc_proxy_origem_hits(&p) == origem0);
  assert(!memcmp(corpo(resp), origem, 4096));

  cache0 = dc_proxy_cache_hits(&p);
  origem0 = dc_proxy_origem_hits(&p);
  snprintf(req, sizeof req,
           "GET %s HTTP/1.1\r\nHost: 127.0.0.1\r\nRange: bytes=800000-804095\r\n\r\n",
           caminho);
  pedir(porta, req, resp, sizeof resp);
  assert(!strncmp(resp, "HTTP/1.1 206", 12));
  assert(strstr(resp, "Content-Range: bytes 800000-804095/"));
  assert(dc_proxy_origem_hits(&p) == origem0 + 1);
  assert(dc_proxy_cache_hits(&p) == cache0);
  assert(!memcmp(corpo(resp), origem + 800000, 4096));

  cache0 = dc_proxy_cache_hits(&p);
  origem0 = dc_proxy_origem_hits(&p);
  snprintf(req, sizeof req,
           "GET %s HTTP/1.1\r\nHost: 127.0.0.1\r\nRange: bytes=%d-%d\r\n\r\n",
           caminho, PREFIXO - 8, PREFIXO + 7);
  pedir(porta, req, resp, sizeof resp);
  assert(!strncmp(resp, "HTTP/1.1 206", 12));
  assert(dc_proxy_origem_hits(&p) == origem0 + 1);
  assert(dc_proxy_cache_hits(&p) == cache0);
  assert(!memcmp(corpo(resp), origem + PREFIXO - 8, 16));

  dc_proxy_teto(&p, TAM);
  esperarPublicado(&p, TAM);
  cache0 = dc_proxy_cache_hits(&p);
  origem0 = dc_proxy_origem_hits(&p);
  snprintf(req, sizeof req,
           "GET %s HTTP/1.1\r\nHost: 127.0.0.1\r\nRange: bytes=800000-804095\r\n\r\n",
           caminho);
  pedir(porta, req, resp, sizeof resp);
  assert(!strncmp(resp, "HTTP/1.1 206", 12));
  assert(dc_proxy_cache_hits(&p) == cache0 + 1);
  assert(dc_proxy_origem_hits(&p) == origem0);
  assert(!memcmp(corpo(resp), origem + 800000, 4096));

  dc_proxy_parar(&p);
  fclose(f);
}

static void faixaClamp(void) {
  FILE *f = tmpfile();
  DcProxy p;
  char resp[TAM + 4096];
  char req[256];
  int porta;
  const char *caminho;
  assert(f && dc_proxy_iniciar(&p, fileno(f), TAM, buscar, NULL));
  porta = portaDe(dc_proxy_url(&p));
  caminho = caminhoDe(dc_proxy_url(&p));
  esperarPublicado(&p, TAM);

  snprintf(req, sizeof req,
           "GET %s HTTP/1.1\r\nHost: 127.0.0.1\r\nRange: bytes=16-%d\r\n\r\n",
           caminho, TAM + 4096);
  pedir(porta, req, resp, sizeof resp);
  assert(!strncmp(resp, "HTTP/1.1 206", 12));
  assert(strstr(resp, "Content-Range: bytes 16-1048575/1048576"));
  assert(!memcmp(corpo(resp), origem + 16, TAM - 16));

  snprintf(req, sizeof req,
           "GET %s HTTP/1.1\r\nHost: 127.0.0.1\r\nRange: bytes=-16\r\n\r\n",
           caminho);
  pedir(porta, req, resp, sizeof resp);
  assert(!strncmp(resp, "HTTP/1.1 206", 12));
  assert(strstr(resp, "Content-Range: bytes 1048560-1048575/1048576"));
  assert(!memcmp(corpo(resp), origem + TAM - 16, 16));

  dc_proxy_parar(&p);
  fclose(f);
}

static void cacheFalhaCaiOrigem(void) {
  FILE *f = tmpfile();
  DcProxy p;
  char resp[8192];
  char req[256];
  char lixo;
  int porta, fd;
  const char *caminho;
  unsigned origem0;
  assert(f && dc_proxy_iniciar(&p, fileno(f), TAM, buscar, NULL));
  porta = portaDe(dc_proxy_url(&p));
  caminho = caminhoDe(dc_proxy_url(&p));
  dc_proxy_teto(&p, PREFIXO);
  esperarPublicado(&p, PREFIXO);
  fd = fileno(f);
  assert(fd >= 0);
  close(fd);
  assert(dc_prefixo_ler(&p.prefixo, 0, &lixo, 1) != DC_OK);

  origem0 = dc_proxy_origem_hits(&p);
  snprintf(req, sizeof req,
           "GET %s HTTP/1.1\r\nHost: 127.0.0.1\r\nRange: bytes=0-4095\r\n\r\n",
           caminho);
  pedir(porta, req, resp, sizeof resp);
  assert(!strncmp(resp, "HTTP/1.1 206", 12));
  assert(strstr(resp, "Content-Range: bytes 0-4095/"));
  assert(dc_proxy_origem_hits(&p) == origem0 + 1);
  assert(!memcmp(corpo(resp), origem, 4096));

  dc_proxy_parar(&p);
}

static void pararComClientePendurado(void) {
  FILE *f = tmpfile();
  DcProxy p;
  int porta, fd, i;
  assert(f && dc_proxy_iniciar(&p, fileno(f), TAM, buscar, NULL));
  porta = portaDe(dc_proxy_url(&p));
  fd = conectar(porta);
  for (i = 0; i < 200; i++) usleep(1000);
  dc_proxy_parar(&p);
  close(fd);
  fclose(f);
}

int main(void) {
  alarm(20);
  encher();
  contrato();
  proxyHttp();
  faixaClamp();
  cacheFalhaCaiOrigem();
  pararComClientePendurado();
  puts("dc_proxy: ok");
  return 0;
}
