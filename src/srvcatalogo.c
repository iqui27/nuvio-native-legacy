#include "srvcatalogo.h"

#include <stdlib.h>
#include <string.h>

// Consultas de importacao Plex/Jellyfin/Emby. A etapa antiga chamava
// cat_indice_por_imdb para cada item e depois relia os aceitos para deduzir
// duplicatas; em catalogo cheio isso vira dezenas de milhoes de comparacoes.
// Os dois indices abaixo sao transitórios e pequenos; cada falta de memoria
// desliga so aquela aceleracao e deixa o percurso linear equivalente.
static unsigned srvHashImdb(const char *s) {
  unsigned h = 2166136261u;
  while (*s) h = (h ^ (unsigned char)*s++) * 16777619u;
  return h;
}

static int srvDupAchar(const unsigned short *slots, int cap, const CatItem *v, const char *id) {
  unsigned slot;
  if (!slots) return -1;
  slot = srvHashImdb(id) & (unsigned)(cap - 1);
  while (slots[slot]) {
    int i = slots[slot] - 1;
    if (!strcmp(v[i].imdb, id)) return i;
    slot = (slot + 1) & (unsigned)(cap - 1);
  }
  return -1;
}

static void srvDupInserir(unsigned short *slots, int cap, const CatItem *v, int i) {
  unsigned slot = srvHashImdb(v[i].imdb) & (unsigned)(cap - 1);
  while (slots[slot]) slot = (slot + 1) & (unsigned)(cap - 1);
  slots[slot] = (unsigned short)(i + 1);
}

typedef void (*SrvExistenteFn)(int indice, const CatItem *entrada);

static int srvCompactarNovoEx(CatItem *items, int n, int filtrarMeta,
                              SrvExistenteFn existenteFn) {
  const char **ids;
  unsigned short *slots = NULL;
  int *existentes;
  int cap = 16, w = 0;
  if (!items || n < 1) return 0;

  ids = malloc(sizeof *ids * (size_t)n);
  existentes = malloc(sizeof *existentes * (size_t)n);
  if (ids && existentes) {
    for (int i = 0; i < n; i++) ids[i] = items[i].imdb;
    cat_indices_por_imdb_lote(ids, n, existentes);
  } else {
    free(existentes);
    existentes = NULL;
  }
  free(ids);

  if (n < 65535) {
    while (cap < n * 2) cap *= 2;
    slots = malloc(sizeof *slots * (size_t)cap);
    if (slots) memset(slots, 0, sizeof *slots * (size_t)cap);
  }

  for (int i = 0; i < n; i++) {
    int existente, dup = 0;
    if (filtrarMeta &&
        (!items[i].imdb[0] || !strcmp(items[i].tipo, "group") || !strcmp(items[i].tipo, "list")))
      continue;
    existente = existentes ? existentes[i] : cat_indice_por_imdb(items[i].imdb);
    if (existente >= 0) {
      if (existenteFn) existenteFn(existente, &items[i]);
      continue;
    }
    if (slots) dup = srvDupAchar(slots, cap, items, items[i].imdb) >= 0;
    else {
      for (int j = 0; j < w; j++)
        if (!strcmp(items[j].imdb, items[i].imdb)) { dup = 1; break; }
    }
    if (dup) continue;
    if (w != i) items[w] = items[i];
    if (slots) srvDupInserir(slots, cap, items, w);
    w++;
  }
  free(slots);
  free(existentes);
  return w;
}

int srvcatalogo_compactar_novos(CatItem *items, int n) {
  return srvCompactarNovoEx(items, n, 0, NULL);
}

// Mesma regra de atualizacao que a mescla da Biblioteca fazia item a item:
// o progresso do servidor so substitui o catalogo quando a retomada e mais nova.
static void srvBibliotecaExistente(int existing, const CatItem *item) {
  const CatItem *old = cat_item(existing);
  if (old && item->retomadoMs > old->retomadoMs) {
    CatItem updated = *old;
    updated.retomadoMs = item->retomadoMs;
    updated.progresso = item->progresso;
    cat_atualizar_item(existing, &updated);
  }
}

int srvcatalogo_mesclar_biblioteca(CatItem *items, int n) {
  return srvCompactarNovoEx(items, n, 1, srvBibliotecaExistente);
}
