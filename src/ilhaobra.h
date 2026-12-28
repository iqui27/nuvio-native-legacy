// A linha de dados de um titulo na folha da ilha: "2024 · Ficção científica" no filme,
// "2022 · 3 temporadas" na serie. So le o CatItem; vazia quando ele nao sabe.
#ifndef NV_ILHAOBRA_H
#define NV_ILHAOBRA_H
#include "catalogo.h"
#include <stdio.h>
#include <string.h>

// O primeiro genero de "Filme · Drama · Crime", sem a palavra de tipo.
static inline void ilhaobra_genero(const char *genero, char *dst, size_t tam) {
  static const char *const TIPO[] = { "Filme", "Série", "Programa de TV", "Movie", "Series", "TV Show" };
  const char *p = genero;
  dst[0] = 0;
  while (p && *p) {
    const char *f = strstr(p, " \xc2\xb7 ");
    size_t n = f ? (size_t)(f - p) : strlen(p);
    int tipo = 0;
    for (size_t i = 0; i < sizeof TIPO / sizeof TIPO[0]; i++)
      tipo |= strlen(TIPO[i]) == n && !strncmp(TIPO[i], p, n);
    if (!tipo && n) { snprintf(dst, tam, "%.*s", (int)n, p); return; }
    p = f ? f + 4 : NULL;
  }
}

static inline const char *ilhaobra_linha(const CatItem *ci, char *dst, size_t tam) {
  char ano[8] = "", gen[64];
  if (!ci) { if (tam) dst[0] = 0; return dst; }
  if (!strncmp(ci->tipo, "series", 6) && ci->meta[0]) { snprintf(dst, tam, "%s", ci->meta); return dst; }
  if (strspn(ci->meta, "0123456789") == 4) snprintf(ano, sizeof ano, "%.4s", ci->meta);
  ilhaobra_genero(ci->genero, gen, sizeof gen);
  snprintf(dst, tam, "%s%s%s", ano, ano[0] && gen[0] ? " \xc2\xb7 " : "", gen);
  return dst;
}
#endif
