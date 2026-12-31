#ifndef NV_DC_SEEK_H
#define NV_DC_SEEK_H

#include "dc_prefixo.h"
#include <stdint.h>

typedef enum {
  DC_SEEK_CACHE, DC_SEEK_ORIGEM, DC_SEEK_CANCELADO, DC_SEEK_ERRO
} DcSeek;

// Contrato de seek/fallback (#764), sobre o prefixo publicado.
// [inicio, fim) só sai do cache quando o intervalo inteiro já cabe no
// prefixo. Qualquer byte fora cai para a origem. Intervalo inválido é
// DC_SEEK_ERRO. A decisão nunca espera o produtor.
DcSeek dc_seek_decidir(DcPrefixo *p, int64_t inicio, int64_t fim);

#endif
