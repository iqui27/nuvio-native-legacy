#include "dc_seek.h"

DcSeek dc_seek_decidir(DcPrefixo *p, int64_t inicio, int64_t fim) {
  DcResultado estado;
  int64_t publicado, limite;
  if (!p) return DC_SEEK_ERRO;
  pthread_mutex_lock(&p->trava);
  estado = p->estado;
  publicado = p->publicado;
  limite = p->limite;
  pthread_mutex_unlock(&p->trava);
  if (estado == DC_CANCELADO) return DC_SEEK_CANCELADO;
  if (estado != DC_OK) return DC_SEEK_ERRO;
  if (inicio < 0 || fim <= inicio || fim > limite) return DC_SEEK_ERRO;
  if (fim <= publicado) return DC_SEEK_CACHE;
  return DC_SEEK_ORIGEM;
}
