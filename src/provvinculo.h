#ifndef PROVVINCULO_H
#define PROVVINCULO_H

#include <string.h>
#include "sha256.h"

#define PROV_EPOCA_TAM 37
#define PROV_VINCULO_TAM 65

// Impressao da autorizacao no pareamento: epoca local, bearer e client ID.
// O Trakt pode preservar essa impressao via refresh comprovado. O Simkl
// exige a credencial exata durante toda a vida da pendencia.
static inline int prov_epoca_valida(const char *s) {
  if (!s || strlen(s) != PROV_EPOCA_TAM - 1 || s[14] != '4') return 0;
  for (int i = 0; i < PROV_EPOCA_TAM - 1; i++)
    if (i == 8 || i == 13 || i == 18 || i == 23) {
      if (s[i] != '-') return 0;
    } else if (!strchr("0123456789abcdef", s[i])) return 0;
  return 1;
}

static inline int prov_vinculo(const char *provedor, const char *epoca,
                                const char *tk, const char *cliente, char out[PROV_VINCULO_TAM]) {
  Sha sha;
  unsigned char digest[32];
  if (!prov_epoca_valida(epoca) || !tk || !tk[0] || !cliente || !cliente[0]) return 0;
  sha_ini(&sha);
  sha_add(&sha, (const unsigned char *)provedor, strlen(provedor) + 1);
  sha_add(&sha, (const unsigned char *)epoca, strlen(epoca) + 1);
  sha_add(&sha, (const unsigned char *)tk, strlen(tk) + 1);
  sha_add(&sha, (const unsigned char *)cliente, strlen(cliente) + 1);
  sha_fim(&sha, digest);
  hex(digest, sizeof digest, out);
  return 1;
}
#endif
