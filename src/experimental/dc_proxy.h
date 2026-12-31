#ifndef NV_DC_PROXY_H
#define NV_DC_PROXY_H

#include "dc_prefixo.h"
#include <pthread.h>
#include <stdint.h>

// Lê [inicio, inicio+tam) da origem. 1 = leu o intervalo inteiro.
typedef int (*DcProxyBuscar)(void *ctx, int64_t inicio, void *buf, size_t tam);

typedef struct {
  DcPrefixo prefixo;
  int fd;
  int ouvir;
  int cliente;
  int porta;
  int parar;
  int64_t tamanho;
  int64_t teto;
  DcProxyBuscar buscar;
  void *ctx;
  pthread_t aceitar, produzir;
  pthread_mutex_t trava;
  pthread_mutex_t buscaTrava;
  pthread_cond_t mudou;
  unsigned cacheHits, origemHits;
  char token[17];
  char url[96];
  int vivo;
} DcProxy;

// Experimento host (#764). Serve o arquivo em 127.0.0.1 enquanto o
// produtor alimenta o prefixo. Pedido fora do prefixo cai para a origem.
// Falha do cache também cai para a origem. O dono mantém o fd aberto
// até dc_proxy_parar.
int dc_proxy_iniciar(DcProxy *p, int fd, int64_t tamanho,
                     DcProxyBuscar buscar, void *ctx);
void dc_proxy_teto(DcProxy *p, int64_t teto);
int64_t dc_proxy_publicado(DcProxy *p);
unsigned dc_proxy_cache_hits(DcProxy *p);
unsigned dc_proxy_origem_hits(DcProxy *p);
const char *dc_proxy_url(const DcProxy *p);
void dc_proxy_parar(DcProxy *p);

#endif
