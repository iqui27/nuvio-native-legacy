#define _POSIX_C_SOURCE 200809L
#include "dc_prefixo.h"
#include <errno.h>
#include <limits.h>
#include <unistd.h>

_Static_assert(sizeof(off_t) >= 8, "Use -D_FILE_OFFSET_BITS=64");

int dc_prefixo_iniciar(DcPrefixo *p, int fd, int64_t limite) {
  if (!p || fd < 0 || limite <= 0) return 0;
  p->fd = fd;
  p->limite = limite;
  p->publicado = 0;
  p->estado = DC_OK;
  return pthread_mutex_init(&p->trava, NULL) == 0;
}

void dc_prefixo_destruir(DcPrefixo *p) {
  pthread_mutex_destroy(&p->trava);
}

void dc_prefixo_cancelar(DcPrefixo *p) {
  pthread_mutex_lock(&p->trava);
  if (p->estado == DC_OK) p->estado = DC_CANCELADO;
  pthread_mutex_unlock(&p->trava);
}

// Nenhuma operação de disco sob a trava. O produtor só acrescenta bytes,
// portanto leituras já autorizadas nunca se sobrepõem à escrita em curso.
static DcResultado concluir(DcPrefixo *p, int sucesso, size_t gravados) {
  pthread_mutex_lock(&p->trava);
  if (p->estado == DC_OK) {
    if (sucesso) p->publicado += (int64_t)gravados;
    else p->estado = DC_ERRO;
  }
  DcResultado estado = p->estado;
  pthread_mutex_unlock(&p->trava);
  return estado;
}

DcResultado dc_prefixo_gravar(DcPrefixo *p, const void *dados, size_t tam) {
  pthread_mutex_lock(&p->trava);
  int64_t inicio = p->publicado;
  DcResultado estado = p->estado;
  pthread_mutex_unlock(&p->trava);
  if (estado != DC_OK) return estado;
  if (!dados || !tam || tam > SSIZE_MAX || tam > (uint64_t)(p->limite - inicio))
    return DC_FORA;

  ssize_t n;
  do {
    n = pwrite(p->fd, dados, tam, inicio);
  } while (n < 0 && errno == EINTR);
  return concluir(p, n == (ssize_t)tam, tam);
}

DcResultado dc_prefixo_ler(DcPrefixo *p, int64_t inicio, void *buf, size_t tam) {
  pthread_mutex_lock(&p->trava);
  int64_t fim = p->publicado;
  DcResultado estado = p->estado;
  pthread_mutex_unlock(&p->trava);
  if (estado != DC_OK) return estado;
  if (!buf || !tam || tam > SSIZE_MAX || inicio < 0 || inicio > fim ||
      tam > (uint64_t)(fim - inicio)) return DC_FORA;

  ssize_t n;
  do {
    n = pread(p->fd, buf, tam, inicio);
  } while (n < 0 && errno == EINTR);
  return concluir(p, n == (ssize_t)tam, 0);
}
