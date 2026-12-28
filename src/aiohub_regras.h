/* Pure C11 business rules for the TV Hub (no SDL dependency).
 * Covers HR-01..04 resource/media checklist, HM-01..07 Marketplace filter/chips,
 * HS-01..04 >10 radio & multi-select picker, HS-05..08 NNTP server manager,
 * and HT-01..03 template preview/diff/conflict collector over aio_template_merge. */
#ifndef NV_AIOHUB_REGRAS_H
#define NV_AIOHUB_REGRAS_H

#include "aiostreams.h"
#include <ctype.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* --- Portable ISO C11 ASCII case-insensitive helpers & stable focus clamp --- */

static inline int hubAsciiLower(int c) {
  return (c >= 'A' && c <= 'Z') ? (c - 'A' + 'a') : c;
}

static inline int hubStrEqCi(const char *a, const char *b) {
  if (!a || !b) return 0;
  while (*a && *b) {
    if (hubAsciiLower((unsigned char)*a) != hubAsciiLower((unsigned char)*b)) return 0;
    a++;
    b++;
  }
  return *a == '\0' && *b == '\0';
}

static inline int hubStrContainsCi(const char *hay, const char *needle) {
  if (!needle || !*needle) return 1;
  if (!hay || !*hay) return 0;
  size_t nlen = strlen(needle);
  for (; *hay; hay++) {
    size_t i = 0;
    while (i < nlen && hay[i] &&
           hubAsciiLower((unsigned char)hay[i]) == hubAsciiLower((unsigned char)needle[i])) {
      i++;
    }
    if (i == nlen) return 1;
  }
  return 0;
}

static inline void hubWipeMem(void *ptr, size_t n) {
  if (!ptr || !n) return;
  volatile unsigned char *p = (volatile unsigned char *)ptr;
  while (n--) *p++ = 0;
}

/* Stable-ID focus restoration; returns -1 on empty list so itens[-1] is impossible. */
static inline int hubRestaurarFocoPorId(const char *const *ids, int count,
                                        const char *alvoId, int fallbackIdx) {
  if (!ids || count <= 0) return -1;
  if (alvoId && alvoId[0]) {
    for (int i = 0; i < count; i++) {
      if (ids[i] && !strcmp(ids[i], alvoId)) return i;
    }
  }
  if (fallbackIdx < 0) return 0;
  if (fallbackIdx >= count) return count - 1;
  return fallbackIdx;
}

/* ============================================================================
 * 1. Resource & Media Type Checklist (HR-01..04)
 * ============================================================================ */

enum {
  HUB_RES_STREAM = 0,
  HUB_RES_META = 1,
  HUB_RES_CATALOG = 2,
  HUB_RES_SUBTITLES = 3,
  HUB_RES_ADDON_CATALOG = 4,
  HUB_RES_COUNT = 5
};
#define HUB_RES_ALL_MASK ((1u << HUB_RES_COUNT) - 1u)

enum {
  HUB_MTYPE_MOVIE = 0,
  HUB_MTYPE_SERIES = 1,
  HUB_MTYPE_ANIME = 2,
  HUB_MTYPE_COUNT = 3
};
#define HUB_MTYPE_ALL_MASK ((1u << HUB_MTYPE_COUNT) - 1u)

#define HUB_CHECK_UNKNOWN_MAX 16
#define HUB_CHECK_TOKEN_LEN   256

typedef enum {
  HUB_CHECK_ALTERADO = 0,
  HUB_CHECK_NAO_SUPORTADO = 1,
  HUB_CHECK_ULTIMO = 2,
  HUB_CHECK_SOMENTE_LEITURA = 3
} HubChecklistRes;

typedef struct {
  unsigned ativosMask;
  unsigned suporteMask;
  int suporteConfirmado; /* 1 iff preset declared supportedResources (even if []) */
  int nDesconhecidos;
  int nDesconhecidosTotal;
  char desconhecidos[HUB_CHECK_UNKNOWN_MAX][HUB_CHECK_TOKEN_LEN];
  uint8_t desconhecidosBruto[HUB_CHECK_UNKNOWN_MAX];
  unsigned tiposAtivosMask;
  unsigned tiposSuporteMask;
  int tiposSuporteConfirmado;
  int nTiposDesconhecidos;
  int nTiposDesconhecidosTotal;
  char tiposDesconhecidos[HUB_CHECK_UNKNOWN_MAX][HUB_CHECK_TOKEN_LEN];
  uint8_t tiposDesconhecidosBruto[HUB_CHECK_UNKNOWN_MAX];
} HubChecklistEstado;

static inline const char *hubRecursoNome(unsigned idx) {
  static const char *const nomes[HUB_RES_COUNT] = {
    "stream", "meta", "catalog", "subtitles", "addon_catalog"
  };
  return idx < HUB_RES_COUNT ? nomes[idx] : NULL;
}

static inline int hubRecursoIndice(const char *nome) {
  if (!nome || !nome[0]) return -1;
  for (unsigned i = 0; i < HUB_RES_COUNT; i++) {
    if (hubStrEqCi(nome, hubRecursoNome(i))) return (int)i;
  }
  return -1;
}

static inline const char *hubTipoMidiaNome(unsigned idx) {
  static const char *const nomes[HUB_MTYPE_COUNT] = {
    "movie", "series", "anime"
  };
  return idx < HUB_MTYPE_COUNT ? nomes[idx] : NULL;
}

static inline int hubTipoMidiaIndice(const char *nome) {
  if (!nome || !nome[0]) return -1;
  for (unsigned i = 0; i < HUB_MTYPE_COUNT; i++) {
    if (hubStrEqCi(nome, hubTipoMidiaNome(i))) return (int)i;
  }
  return -1;
}

static inline unsigned hubContarBits(unsigned mask, unsigned nBits) {
  unsigned c = 0;
  for (unsigned i = 0; i < nBits; i++) {
    if (mask & (1u << i)) c++;
  }
  return c;
}

static inline void hubChecklistReset(HubChecklistEstado *st) {
  if (!st) return;
  memset(st, 0, sizeof *st);
  st->suporteMask = HUB_RES_ALL_MASK;
  st->tiposSuporteMask = HUB_MTYPE_ALL_MASK;
}

/* Configures support metadata from AioMarketplacePreset.
 * Strictly distinguishes hasSupportedResources==0 (HR-04 unknown -> all 5 open)
 * from hasSupportedResources==1 with empty array (confirmed -> supportedMask==0). */
static inline void hubChecklistAplicarPreset(HubChecklistEstado *st,
                                             const AioMarketplacePreset *mp) {
  if (!st) return;
  if (!mp || !mp->hasSupportedResources) {
    st->suporteConfirmado = 0;
    st->suporteMask = HUB_RES_ALL_MASK;
  } else {
    st->suporteConfirmado = 1;
    st->suporteMask = 0u;
    for (int i = 0; i < mp->nResources; i++) {
      int idx = hubRecursoIndice(mp->supportedResources[i]);
      if (idx >= 0) st->suporteMask |= (1u << (unsigned)idx);
    }
  }
  if (!mp || !mp->hasSupportedTypes) {
    st->tiposSuporteConfirmado = 0;
    st->tiposSuporteMask = HUB_MTYPE_ALL_MASK;
  } else {
    st->tiposSuporteConfirmado = 1;
    st->tiposSuporteMask = mp->supportedTypesMask & HUB_MTYPE_ALL_MASK;
  }
}

static inline void hubChecklistAdicionarDesconhecido(char dst[HUB_CHECK_UNKNOWN_MAX][HUB_CHECK_TOKEN_LEN],
                                                    uint8_t brutoDst[HUB_CHECK_UNKNOWN_MAX],
                                                    int *nDst, const char *tok, uint8_t isBruto) {
  if (!dst || !brutoDst || !nDst || !tok || !tok[0] || *nDst >= HUB_CHECK_UNKNOWN_MAX) return;
  for (int i = 0; i < *nDst; i++) {
    if (brutoDst[i] == isBruto && !strcmp(dst[i], tok)) return;
  }
  int slot = (*nDst)++;
  brutoDst[slot] = isBruto;
  snprintf(dst[slot], HUB_CHECK_TOKEN_LEN, "%s", tok);
}

static inline void hubChecklistCarregarRecursos(HubChecklistEstado *st,
                                                const char *const *itens, int nItens) {
  if (!st) return;
  st->ativosMask = 0u;
  st->nDesconhecidos = 0;
  if (!itens || nItens <= 0) return;
  for (int i = 0; i < nItens; i++) {
    if (!itens[i] || !itens[i][0]) continue;
    int idx = hubRecursoIndice(itens[i]);
    if (idx >= 0) st->ativosMask |= (1u << (unsigned)idx);
    else hubChecklistAdicionarDesconhecido(st->desconhecidos, st->desconhecidosBruto,
                                           &st->nDesconhecidos, itens[i], 0u);
  }
}

static inline void hubChecklistCarregarTipos(HubChecklistEstado *st,
                                             const char *const *itens, int nItens) {
  if (!st) return;
  st->tiposAtivosMask = 0u;
  st->nTiposDesconhecidos = 0;
  if (!itens || nItens <= 0) return;
  for (int i = 0; i < nItens; i++) {
    if (!itens[i] || !itens[i][0]) continue;
    int idx = hubTipoMidiaIndice(itens[i]);
    if (idx >= 0) st->tiposAtivosMask |= (1u << (unsigned)idx);
    else hubChecklistAdicionarDesconhecido(st->tiposDesconhecidos, st->tiposDesconhecidosBruto,
                                           &st->nTiposDesconhecidos, itens[i], 0u);
  }
}

static inline size_t hubChecklistArenaCap(size_t srcLen) {
  size_t need = 65536u;
  if (srcLen > 0u) {
    if (srcLen > (size_t)256u * 1024u) need = (size_t)4u * 1024u * 1024u;
    else need = srcLen * 16u + 65536u;
  }
  if (need < 65536u) need = 65536u;
  if (need > (size_t)4u * 1024u * 1024u) need = (size_t)4u * 1024u * 1024u;
  return need;
}

static inline int hubChecklistConhecidoNo(const AioJsonNode *node, int isTipos) {
  if (!node || node->type != AIOJSON_STRING || node->u.str.len == 0u || node->u.str.len > 32u) {
    return -1;
  }
  char tok[48];
  if (!aiojson_node_str(node, tok, sizeof tok) || !tok[0]) return -1;
  return isTipos ? hubTipoMidiaIndice(tok) : hubRecursoIndice(tok);
}

static inline int hubChecklistCarregarRecursosJson(HubChecklistEstado *st,
                                                   const char *jsonArr, size_t len) {
  if (!st) return 0;
  st->ativosMask = 0u;
  st->nDesconhecidos = 0;
  st->nDesconhecidosTotal = 0;
  if (!jsonArr || !len) return 0;
  AioJsonArena arena;
  if (!aiojson_arena_init(&arena, hubChecklistArenaCap(len))) return 0;
  AioJsonDoc doc;
  int ok = 0;
  if (aiojson_parse(&arena, jsonArr, len, &doc) == AIOJSON_OK &&
      doc.root && doc.root->type == AIOJSON_ARRAY) {
    ok = 1;
    for (const AioJsonElem *e = doc.root->u.arr.first; e; e = e->next) {
      if (!e->val) continue;
      int idx = hubChecklistConhecidoNo(e->val, 0);
      if (idx >= 0) {
        st->ativosMask |= (1u << (unsigned)idx);
        continue;
      }
      st->nDesconhecidosTotal++;
      if (e->val->type == AIOJSON_STRING && e->val->u.str.len < HUB_CHECK_TOKEN_LEN) {
        char buf[HUB_CHECK_TOKEN_LEN];
        if (aiojson_node_str(e->val, buf, sizeof buf) && buf[0]) {
          hubChecklistAdicionarDesconhecido(st->desconhecidos, st->desconhecidosBruto,
                                            &st->nDesconhecidos, buf, 0u);
          continue;
        }
      }
      const char *raw = NULL;
      size_t rawLen = 0u;
      if (aiojson_node_raw(&doc, e->val, &raw, &rawLen) && raw && rawLen > 0u &&
          rawLen < HUB_CHECK_TOKEN_LEN) {
        char rbuf[HUB_CHECK_TOKEN_LEN];
        memcpy(rbuf, raw, rawLen);
        rbuf[rawLen] = '\0';
        hubChecklistAdicionarDesconhecido(st->desconhecidos, st->desconhecidosBruto,
                                          &st->nDesconhecidos, rbuf, 1u);
      }
    }
  }
  aiojson_arena_free(&arena);
  return ok;
}

static inline int hubChecklistCarregarTiposJson(HubChecklistEstado *st,
                                                const char *jsonArr, size_t len) {
  if (!st) return 0;
  st->tiposAtivosMask = 0u;
  st->nTiposDesconhecidos = 0;
  st->nTiposDesconhecidosTotal = 0;
  if (!jsonArr || !len) return 0;
  AioJsonArena arena;
  if (!aiojson_arena_init(&arena, hubChecklistArenaCap(len))) return 0;
  AioJsonDoc doc;
  int ok = 0;
  if (aiojson_parse(&arena, jsonArr, len, &doc) == AIOJSON_OK &&
      doc.root && doc.root->type == AIOJSON_ARRAY) {
    ok = 1;
    for (const AioJsonElem *e = doc.root->u.arr.first; e; e = e->next) {
      if (!e->val) continue;
      int idx = hubChecklistConhecidoNo(e->val, 1);
      if (idx >= 0) {
        st->tiposAtivosMask |= (1u << (unsigned)idx);
        continue;
      }
      st->nTiposDesconhecidosTotal++;
      if (e->val->type == AIOJSON_STRING && e->val->u.str.len < HUB_CHECK_TOKEN_LEN) {
        char buf[HUB_CHECK_TOKEN_LEN];
        if (aiojson_node_str(e->val, buf, sizeof buf) && buf[0]) {
          hubChecklistAdicionarDesconhecido(st->tiposDesconhecidos, st->tiposDesconhecidosBruto,
                                            &st->nTiposDesconhecidos, buf, 0u);
          continue;
        }
      }
      const char *raw = NULL;
      size_t rawLen = 0u;
      if (aiojson_node_raw(&doc, e->val, &raw, &rawLen) && raw && rawLen > 0u &&
          rawLen < HUB_CHECK_TOKEN_LEN) {
        char rbuf[HUB_CHECK_TOKEN_LEN];
        memcpy(rbuf, raw, rawLen);
        rbuf[rawLen] = '\0';
        hubChecklistAdicionarDesconhecido(st->tiposDesconhecidos, st->tiposDesconhecidosBruto,
                                          &st->nTiposDesconhecidos, rbuf, 1u);
      }
    }
  }
  aiojson_arena_free(&arena);
  return ok;
}

typedef struct {
  char *data;
  size_t len;
  size_t cap;
} HubDynBuf;

static inline int hubDynBufAppend(HubDynBuf *b, const char *src, size_t n) {
  if (!b || (!src && n > 0u)) return 0;
  if (n > (size_t)-1 - b->len - 1u) return 0;
  size_t need = b->len + n + 1u;
  if (need > b->cap) {
    size_t next = b->cap ? b->cap : 256u;
    while (next < need) {
      if (next > ((size_t)-1) / 2u) { next = need; break; }
      next *= 2u;
    }
    char *p = (char *)realloc(b->data, next);
    if (!p) return 0;
    b->data = p;
    b->cap = next;
  }
  if (n > 0u) memcpy(b->data + b->len, src, n);
  b->len += n;
  b->data[b->len] = '\0';
  return 1;
}

/* 100% lossless in-place-semantics array patcher over the original JSON array:
 * - Preserves ALL unknown entries verbatim byte-for-byte in original order with
 *   no item count cap and no length cap (supports >16 items and >300-byte strings).
 * - Only toggles the known bits (5 resources or 3 mediaTypes).
 * - If origJson is non-empty and malformed or not a JSON array, or on OOM, returns 0
 *   without touching outJson. */
static inline int hubChecklistPatchJsonArray(const char *origJson, size_t origLen,
                                             unsigned targetMask, int isTipos,
                                             char **outJson, size_t *outLen) {
  if (outJson) *outJson = NULL;
  if (outLen) *outLen = 0u;
  if (!outJson) return 0;

  unsigned nKnown = isTipos ? (unsigned)HUB_MTYPE_COUNT : (unsigned)HUB_RES_COUNT;
  unsigned keptMask = 0u;
  unsigned emittedMask = 0u;
  int first = 1;
  HubDynBuf out = { NULL, 0u, 0u };
  if (!hubDynBufAppend(&out, "[", 1u)) {
    free(out.data);
    return 0;
  }

  AioJsonArena arena;
  AioJsonDoc doc;
  int hasOrig = (origJson && origLen > 0u);
  const AioJsonElem *lastKeptKnown = NULL;

  if (hasOrig) {
    if (!aiojson_arena_init(&arena, hubChecklistArenaCap(origLen))) {
      free(out.data);
      return 0;
    }
    if (aiojson_parse(&arena, origJson, origLen, &doc) != AIOJSON_OK ||
        !doc.root || doc.root->type != AIOJSON_ARRAY) {
      aiojson_arena_free(&arena);
      free(out.data);
      return 0;
    }
    for (const AioJsonElem *e = doc.root->u.arr.first; e; e = e->next) {
      if (!e->val) continue;
      int idx = hubChecklistConhecidoNo(e->val, isTipos);
      if (idx >= 0) {
        unsigned bit = 1u << (unsigned)idx;
        if ((targetMask & bit) && !(keptMask & bit)) {
          keptMask |= bit;
          lastKeptKnown = e;
        }
      }
    }
  }

  unsigned newMask = targetMask & ~keptMask;

  /* When there are no kept known items in the original array, emit newly enabled
     known items before existing unknown entries; otherwise insert them right
     after the last kept known item, preserving all unknown items verbatim and
     in their exact original relative order. */
  if (!lastKeptKnown) {
    for (unsigned i = 0u; i < nKnown; i++) {
      unsigned bit = 1u << i;
      if (!(newMask & bit)) continue;
      const char *nm = isTipos ? hubTipoMidiaNome(i) : hubRecursoNome(i);
      if (!nm || !nm[0]) continue;
      if (!first && !hubDynBufAppend(&out, ",", 1u)) {
        if (hasOrig) aiojson_arena_free(&arena);
        free(out.data);
        return 0;
      }
      if (!hubDynBufAppend(&out, "\"", 1u) ||
          !hubDynBufAppend(&out, nm, strlen(nm)) ||
          !hubDynBufAppend(&out, "\"", 1u)) {
        if (hasOrig) aiojson_arena_free(&arena);
        free(out.data);
        return 0;
      }
      first = 0;
    }
  }

  if (hasOrig) {
    for (const AioJsonElem *e = doc.root->u.arr.first; e; e = e->next) {
      if (!e->val) continue;
      const char *raw = NULL;
      size_t rawLen = 0u;
      if (!aiojson_node_raw(&doc, e->val, &raw, &rawLen) || !raw || rawLen == 0u) {
        aiojson_arena_free(&arena);
        free(out.data);
        return 0;
      }
      int idx = hubChecklistConhecidoNo(e->val, isTipos);
      if (idx >= 0) {
        unsigned bit = 1u << (unsigned)idx;
        if (!(targetMask & bit) || (emittedMask & bit)) continue;
        emittedMask |= bit;
      }
      if (!first && !hubDynBufAppend(&out, ",", 1u)) {
        aiojson_arena_free(&arena);
        free(out.data);
        return 0;
      }
      if (!hubDynBufAppend(&out, raw, rawLen)) {
        aiojson_arena_free(&arena);
        free(out.data);
        return 0;
      }
      first = 0;
      if (e == lastKeptKnown) {
        for (unsigned i = 0u; i < nKnown; i++) {
          unsigned bit = 1u << i;
          if (!(newMask & bit)) continue;
          const char *nm = isTipos ? hubTipoMidiaNome(i) : hubRecursoNome(i);
          if (!nm || !nm[0]) continue;
          if (!first && !hubDynBufAppend(&out, ",", 1u)) {
            aiojson_arena_free(&arena);
            free(out.data);
            return 0;
          }
          if (!hubDynBufAppend(&out, "\"", 1u) ||
              !hubDynBufAppend(&out, nm, strlen(nm)) ||
              !hubDynBufAppend(&out, "\"", 1u)) {
            aiojson_arena_free(&arena);
            free(out.data);
            return 0;
          }
          first = 0;
        }
      }
    }
    aiojson_arena_free(&arena);
  }

  if (!hubDynBufAppend(&out, "]", 1u)) {
    free(out.data);
    return 0;
  }
  *outJson = out.data;
  if (outLen) *outLen = out.len;
  return 1;
}

static inline int hubChecklistRecursoSuportado(const HubChecklistEstado *st, unsigned indice) {
  if (!st || indice >= HUB_RES_COUNT) return 0;
  if (!st->suporteConfirmado) return 1;
  return (st->suporteMask & (1u << indice)) != 0u;
}

static inline int hubChecklistTipoSuportado(const HubChecklistEstado *st, unsigned indice) {
  if (!st || indice >= HUB_MTYPE_COUNT) return 0;
  if (!st->tiposSuporteConfirmado) return 1;
  return (st->tiposSuporteMask & (1u << indice)) != 0u;
}

/* Exact rules of hub_referencia.c::alternar. */
static inline HubChecklistRes hubChecklistAlternarRecurso(HubChecklistEstado *st,
                                                          unsigned indice,
                                                          int somenteLeitura) {
  if (!st) return HUB_CHECK_NAO_SUPORTADO;
  if (somenteLeitura) return HUB_CHECK_SOMENTE_LEITURA;
  if (indice >= HUB_RES_COUNT) return HUB_CHECK_NAO_SUPORTADO;
  unsigned bit = 1u << indice;
  if (st->suporteConfirmado && !(st->suporteMask & bit)) return HUB_CHECK_NAO_SUPORTADO;
  if ((st->ativosMask & HUB_RES_ALL_MASK) == bit) return HUB_CHECK_ULTIMO;
  st->ativosMask ^= bit;
  return HUB_CHECK_ALTERADO;
}

static inline HubChecklistRes hubChecklistAlternarTipo(HubChecklistEstado *st,
                                                       unsigned indice,
                                                       int somenteLeitura) {
  if (!st) return HUB_CHECK_NAO_SUPORTADO;
  if (somenteLeitura) return HUB_CHECK_SOMENTE_LEITURA;
  if (indice >= HUB_MTYPE_COUNT) return HUB_CHECK_NAO_SUPORTADO;
  unsigned bit = 1u << indice;
  if (st->tiposSuporteConfirmado && !(st->tiposSuporteMask & bit)) return HUB_CHECK_NAO_SUPORTADO;
  if ((st->tiposAtivosMask & HUB_MTYPE_ALL_MASK) == bit) return HUB_CHECK_ULTIMO;
  st->tiposAtivosMask ^= bit;
  return HUB_CHECK_ALTERADO;
}

static inline unsigned hubChecklistContarLigados(const HubChecklistEstado *st) {
  return st ? hubContarBits(st->ativosMask, HUB_RES_COUNT) : 0u;
}

static inline unsigned hubChecklistContarDisponiveis(const HubChecklistEstado *st) {
  if (!st) return 0u;
  return st->suporteConfirmado ? hubContarBits(st->suporteMask, HUB_RES_COUNT) : (unsigned)HUB_RES_COUNT;
}

static inline int hubJsonAppendEscaped(char *out, size_t cap, size_t *pos, const char *s) {
  if (!out || !pos || !s) return 0;
  if (*pos + 2u >= cap) return 0;
  out[(*pos)++] = '"';
  for (; *s; s++) {
    unsigned char c = (unsigned char)*s;
    if (c == '"' || c == '\\') {
      if (*pos + 3u >= cap) return 0;
      out[(*pos)++] = '\\';
      out[(*pos)++] = (char)c;
    } else if (c < 0x20u) {
      if (*pos + 7u >= cap) return 0;
      int w = snprintf(out + *pos, cap - *pos, "\\u%04x", (unsigned)c);
      if (w <= 0) return 0;
      *pos += (size_t)w;
    } else {
      if (*pos + 2u >= cap) return 0;
      out[(*pos)++] = (char)c;
    }
  }
  if (*pos + 2u >= cap) return 0;
  out[(*pos)++] = '"';
  out[*pos] = '\0';
  return 1;
}

static inline int hubJsonAppendRaw(char *out, size_t cap, size_t *pos, const char *raw) {
  if (!out || !pos || !raw || !raw[0]) return 0;
  size_t rlen = strlen(raw);
  if (*pos + rlen + 1u >= cap) return 0;
  memcpy(out + *pos, raw, rlen);
  *pos += rlen;
  out[*pos] = '\0';
  return 1;
}

static inline size_t hubChecklistSerializarRecursosJson(const HubChecklistEstado *st,
                                                        char *out, size_t cap) {
  if (!st || !out || cap < 3u) return 0u;
  size_t pos = 0u;
  int first = 1;
  out[pos++] = '[';
  for (unsigned i = 0; i < HUB_RES_COUNT; i++) {
    if (!(st->ativosMask & (1u << i))) continue;
    if (!first) {
      if (pos + 2u >= cap) return 0u;
      out[pos++] = ',';
    }
    if (!hubJsonAppendEscaped(out, cap, &pos, hubRecursoNome(i))) return 0u;
    first = 0;
  }
  for (int i = 0; i < st->nDesconhecidos; i++) {
    if (!st->desconhecidos[i][0]) continue;
    if (!first) {
      if (pos + 2u >= cap) return 0u;
      out[pos++] = ',';
    }
    if (st->desconhecidosBruto[i]) {
      if (!hubJsonAppendRaw(out, cap, &pos, st->desconhecidos[i])) return 0u;
    } else {
      if (!hubJsonAppendEscaped(out, cap, &pos, st->desconhecidos[i])) return 0u;
    }
    first = 0;
  }
  if (pos + 2u > cap) return 0u;
  out[pos++] = ']';
  out[pos] = '\0';
  return pos;
}

static inline size_t hubChecklistSerializarTiposJson(const HubChecklistEstado *st,
                                                     char *out, size_t cap) {
  if (!st || !out || cap < 3u) return 0u;
  size_t pos = 0u;
  int first = 1;
  out[pos++] = '[';
  for (unsigned i = 0; i < HUB_MTYPE_COUNT; i++) {
    if (!(st->tiposAtivosMask & (1u << i))) continue;
    if (!first) {
      if (pos + 2u >= cap) return 0u;
      out[pos++] = ',';
    }
    if (!hubJsonAppendEscaped(out, cap, &pos, hubTipoMidiaNome(i))) return 0u;
    first = 0;
  }
  for (int i = 0; i < st->nTiposDesconhecidos; i++) {
    if (!st->tiposDesconhecidos[i][0]) continue;
    if (!first) {
      if (pos + 2u >= cap) return 0u;
      out[pos++] = ',';
    }
    if (st->tiposDesconhecidosBruto[i]) {
      if (!hubJsonAppendRaw(out, cap, &pos, st->tiposDesconhecidos[i])) return 0u;
    } else {
      if (!hubJsonAppendEscaped(out, cap, &pos, st->tiposDesconhecidos[i])) return 0u;
    }
    first = 0;
  }
  if (pos + 2u > cap) return 0u;
  out[pos++] = ']';
  out[pos] = '\0';
  return pos;
}

/* ============================================================================
 * 2. Marketplace Filter, Search & Category Chips (HM-01..07)
 * ============================================================================ */

#define HUB_MP_MAX_CATS    24
#define HUB_MP_CHIP_WINDOW 4

typedef struct {
  char nome[32]; /* "" = Todos */
  int total;
} HubMpCategoria;

typedef enum {
  HUB_MP_ADD_OK = 0,
  HUB_MP_ADD_DESABILITADO = 1,
  HUB_MP_ADD_DUPLICADO = 2,
  HUB_MP_ADD_SOMENTE_LEITURA = 3,
  HUB_MP_ADD_INVALIDO = 4
} HubMpAddRes;

typedef struct {
  HubMpCategoria categorias[HUB_MP_MAX_CATS];
  int nCategorias;
  int categoriaAtiva;
  int chipFocado;
  int chipInicio;
  int haAntes;
  int haDepois;
  char busca[96];
  int indices[AIO_MARKETPLACE_MAX];
  int nFiltrados;
  char focoId[48];
  int focoVisivel;
} HubMpFiltro;

static inline void hubMpFiltroReset(HubMpFiltro *f) {
  if (!f) return;
  memset(f, 0, sizeof *f);
  f->focoVisivel = -1;
}

static inline void hubMpAtualizarJanelaChips(HubMpFiltro *f) {
  if (!f || f->nCategorias <= 0) {
    if (f) {
      f->chipInicio = 0;
      f->haAntes = 0;
      f->haDepois = 0;
    }
    return;
  }
  if (f->chipFocado < 0) f->chipFocado = 0;
  if (f->chipFocado >= f->nCategorias) f->chipFocado = f->nCategorias - 1;
  if (f->chipFocado < f->chipInicio) f->chipInicio = f->chipFocado;
  if (f->chipFocado >= f->chipInicio + HUB_MP_CHIP_WINDOW) {
    f->chipInicio = f->chipFocado - HUB_MP_CHIP_WINDOW + 1;
  }
  int maxIni = f->nCategorias > HUB_MP_CHIP_WINDOW ? (f->nCategorias - HUB_MP_CHIP_WINDOW) : 0;
  if (f->chipInicio < 0) f->chipInicio = 0;
  if (f->chipInicio > maxIni) f->chipInicio = maxIni;
  f->haAntes = f->chipInicio > 0;
  f->haDepois = (f->chipInicio + HUB_MP_CHIP_WINDOW) < f->nCategorias;
}

static inline void hubMpExtrairCategorias(HubMpFiltro *f, const AioStatusCatalog *cat) {
  if (!f) return;
  char prevCat[32] = {0};
  if (f->categoriaAtiva > 0 && f->categoriaAtiva < f->nCategorias) {
    snprintf(prevCat, sizeof prevCat, "%s", f->categorias[f->categoriaAtiva].nome);
  }
  memset(f->categorias, 0, sizeof f->categorias);
  f->nCategorias = 1;
  f->categorias[0].nome[0] = '\0';
  f->categorias[0].total = cat ? cat->nPresets : 0;
  if (cat) {
    for (int i = 0; i < cat->nPresets; i++) {
      const char *c = cat->presets[i].category;
      if (!c || !c[0]) continue;
      int found = -1;
      for (int k = 1; k < f->nCategorias; k++) {
        if (hubStrEqCi(f->categorias[k].nome, c)) { found = k; break; }
      }
      if (found >= 0) {
        f->categorias[found].total++;
      } else if (f->nCategorias < HUB_MP_MAX_CATS) {
        snprintf(f->categorias[f->nCategorias].nome, sizeof f->categorias[0].nome, "%s", c);
        f->categorias[f->nCategorias].total = 1;
        f->nCategorias++;
      }
    }
  }
  f->categoriaAtiva = 0;
  if (prevCat[0]) {
    for (int k = 1; k < f->nCategorias; k++) {
      if (hubStrEqCi(f->categorias[k].nome, prevCat)) {
        f->categoriaAtiva = k;
        break;
      }
    }
  }
  if (f->chipFocado >= f->nCategorias) f->chipFocado = f->categoriaAtiva;
  hubMpAtualizarJanelaChips(f);
}

static inline void hubMpMoverChipFoco(HubMpFiltro *f, int delta) {
  if (!f || f->nCategorias <= 0) return;
  int next = f->chipFocado + delta;
  if (next < 0) next = 0;
  if (next >= f->nCategorias) next = f->nCategorias - 1;
  f->chipFocado = next;
  hubMpAtualizarJanelaChips(f);
}

static inline int hubMpFiltrar(HubMpFiltro *f, const AioStatusCatalog *cat) {
  if (!f) return 0;
  int prevVis = f->focoVisivel;
  f->nFiltrados = 0;
  if (!cat || cat->nPresets <= 0) {
    f->focoVisivel = -1;
    f->focoId[0] = '\0';
    return 0;
  }
  const char *catNome = (f->categoriaAtiva > 0 && f->categoriaAtiva < f->nCategorias)
                        ? f->categorias[f->categoriaAtiva].nome : NULL;
  if (!catNome && !f->busca[0] && f->nCategorias > 1) {
    /* Group contiguously by category order so section headers never repeat. */
    unsigned char emitido[AIO_MARKETPLACE_MAX];
    memset(emitido, 0, sizeof emitido);
    int nPresets = cat->nPresets < AIO_MARKETPLACE_MAX ? cat->nPresets : AIO_MARKETPLACE_MAX;
    int nCats = f->nCategorias < HUB_MP_MAX_CATS ? f->nCategorias : HUB_MP_MAX_CATS;
    for (int c = 1; c < nCats && f->nFiltrados < AIO_MARKETPLACE_MAX; c++) {
      const char *cn = f->categorias[c].nome;
      for (int i = 0; i < nPresets && f->nFiltrados < AIO_MARKETPLACE_MAX; i++) {
        if (!emitido[i] && hubStrEqCi(cat->presets[i].category, cn)) {
          f->indices[f->nFiltrados++] = i;
          emitido[i] = 1u;
        }
      }
    }
    /* Emit presets from overflow categories beyond HUB_MP_MAX_CATS, still grouped contiguously. */
    for (int i = 0; i < nPresets && f->nFiltrados < AIO_MARKETPLACE_MAX; i++) {
      if (emitido[i] || !cat->presets[i].category[0]) continue;
      const char *cn = cat->presets[i].category;
      for (int j = i; j < nPresets && f->nFiltrados < AIO_MARKETPLACE_MAX; j++) {
        if (!emitido[j] && hubStrEqCi(cat->presets[j].category, cn)) {
          f->indices[f->nFiltrados++] = j;
          emitido[j] = 1u;
        }
      }
    }
    /* Emit uncategorized presets last. */
    for (int i = 0; i < nPresets && f->nFiltrados < AIO_MARKETPLACE_MAX; i++) {
      if (!emitido[i]) {
        f->indices[f->nFiltrados++] = i;
        emitido[i] = 1u;
      }
    }
  } else {
    for (int i = 0; i < cat->nPresets && f->nFiltrados < AIO_MARKETPLACE_MAX; i++) {
      const AioMarketplacePreset *mp = &cat->presets[i];
      if (catNome && catNome[0] && !hubStrEqCi(mp->category, catNome)) continue;
      if (f->busca[0]) {
        int match = hubStrContainsCi(mp->name, f->busca) ||
                    hubStrContainsCi(mp->description, f->busca) ||
                    hubStrContainsCi(mp->category, f->busca);
        if (!match) continue;
      }
      f->indices[f->nFiltrados++] = i;
    }
  }
  if (f->nFiltrados <= 0) {
    f->focoVisivel = -1;
    return 0;
  }
  int found = -1;
  if (f->focoId[0]) {
    for (int v = 0; v < f->nFiltrados; v++) {
      if (!strcmp(cat->presets[f->indices[v]].type, f->focoId)) {
        found = v;
        break;
      }
    }
  }
  if (found >= 0) {
    f->focoVisivel = found;
  } else {
    int clamped = prevVis < 0 ? 0 : (prevVis >= f->nFiltrados ? f->nFiltrados - 1 : prevVis);
    f->focoVisivel = clamped;
    snprintf(f->focoId, sizeof f->focoId, "%s", cat->presets[f->indices[clamped]].type);
  }
  return f->nFiltrados;
}

static inline int hubMpAplicarChipFocado(HubMpFiltro *f, const AioStatusCatalog *cat) {
  if (!f || f->nCategorias <= 0) return 0;
  f->categoriaAtiva = f->chipFocado;
  hubMpAtualizarJanelaChips(f);
  return hubMpFiltrar(f, cat);
}

static inline int hubMpDefinirBusca(HubMpFiltro *f, const AioStatusCatalog *cat,
                                    const char *query) {
  if (!f) return 0;
  snprintf(f->busca, sizeof f->busca, "%s", query ? query : "");
  return hubMpFiltrar(f, cat);
}

/* HM-03: Clears search query while strictly preserving active category and chip focus. */
static inline int hubMpLimparBusca(HubMpFiltro *f, const AioStatusCatalog *cat) {
  if (!f) return 0;
  f->busca[0] = '\0';
  return hubMpFiltrar(f, cat);
}

static inline void hubMpFocarVisivel(HubMpFiltro *f, const AioStatusCatalog *cat, int visIdx) {
  if (!f || !cat || f->nFiltrados <= 0) {
    if (f) f->focoVisivel = -1;
    return;
  }
  if (visIdx < 0) visIdx = 0;
  if (visIdx >= f->nFiltrados) visIdx = f->nFiltrados - 1;
  f->focoVisivel = visIdx;
  snprintf(f->focoId, sizeof f->focoId, "%s", cat->presets[f->indices[visIdx]].type);
}

static inline int hubMpIndiceReal(const HubMpFiltro *f, int visIdx) {
  if (!f || visIdx < 0 || visIdx >= f->nFiltrados) return -1;
  return f->indices[visIdx];
}

static inline int hubMpPresetNoRascunho(const char *presetType,
                                        const char *const *tiposNoRascunho,
                                        int nNoRascunho) {
  if (!presetType || !presetType[0] || !tiposNoRascunho || nNoRascunho <= 0) return 0;
  for (int i = 0; i < nNoRascunho; i++) {
    if (tiposNoRascunho[i] && hubStrEqCi(presetType, tiposNoRascunho[i])) return 1;
  }
  return 0;
}

static inline HubMpAddRes hubMpPodeAdicionar(const AioMarketplacePreset *mp,
                                             const char *const *tiposNoRascunho,
                                             int nNoRascunho,
                                             int somenteLeitura) {
  if (!mp || !mp->type[0]) return HUB_MP_ADD_INVALIDO;
  if (somenteLeitura) return HUB_MP_ADD_SOMENTE_LEITURA;
  if (mp->disabled) return HUB_MP_ADD_DESABILITADO;
  if (hubMpPresetNoRascunho(mp->type, tiposNoRascunho, nNoRascunho)) return HUB_MP_ADD_DUPLICADO;
  return HUB_MP_ADD_OK;
}

/* ============================================================================
 * 3. Choice >10 Radio & Multi-select Picker (HS-01..04)
 * ============================================================================ */

typedef enum {
  HUB_PICK_OK = 0,
  HUB_PICK_LIMITE_MAX = 1,
  HUB_PICK_OBRIGATORIO = 2,
  HUB_PICK_MINIMO = 3,
  HUB_PICK_SOMENTE_LEITURA = 4,
  HUB_PICK_INVALIDO = 5
} HubPickerRes;

/* Um bit por escolha. */
typedef struct { uint32_t b[(AIO_PRESET_CHOICES_MAX + 31) / 32]; } HubMask;
static inline int hubMaskTem(const HubMask *m, int i) {
  return i >= 0 && i < AIO_PRESET_CHOICES_MAX && ((m->b[i / 32] >> (i % 32)) & 1u);
}
static inline void hubMaskPor(HubMask *m, int i, int on) {
  if (i < 0 || i >= AIO_PRESET_CHOICES_MAX) return;
  uint32_t bit = (uint32_t)1u << (i % 32);
  if (on) m->b[i / 32] |= bit; else m->b[i / 32] &= ~bit;
}

typedef struct {
  int multi;
  int required;
  int hasMin;
  int hasMax;
  int minSel;
  int maxSel;
  int nOpcoes;
  int extras; /* itens salvos que a instancia nao lista: contam e ficam */
  char valores[AIO_PRESET_CHOICES_MAX][AIO_CHOICE_VAL];
  char rotulos[AIO_PRESET_CHOICES_MAX][AIO_CHOICE_ROT];
  HubMask originalMask;
  HubMask rascunhoMask;
  int foco;
  char focoId[AIO_CHOICE_VAL];
} HubPickerEstado;

static inline int hubPickerPrecisaLista(const AioPresetOption *opt, int multi) {
  if (multi) return 1;
  return opt && (opt->nChoices > 10 || opt->custom);
}

static inline int hubPickerContar(HubMask mask, int nOpcoes) {
  int lim = nOpcoes < 0 ? 0 : (nOpcoes > AIO_PRESET_CHOICES_MAX ? AIO_PRESET_CHOICES_MAX : nOpcoes);
  int c = 0;
  for (int i = 0; i < lim; i++) {
    if (hubMaskTem(&mask, i)) c++;
  }
  return c;
}

static inline void hubPickerIniciar(HubPickerEstado *p, const AioPresetOption *opt,
                                    int multi, const char *const *selecionados,
                                    int nSelecionados) {
  if (!p) return;
  memset(p, 0, sizeof *p);
  p->foco = -1;
  if (!opt) return;
  p->multi = multi ? 1 : 0;
  p->required = opt->required ? 1 : 0;
  p->hasMin = opt->hasMin ? 1 : 0;
  p->hasMax = opt->hasMax ? 1 : 0;
  p->minSel = opt->hasMin && opt->minVal > 0.0 ? (int)opt->minVal : 0;
  p->maxSel = opt->hasMax && opt->maxVal > 0.0 ? (int)opt->maxVal : 0;
  p->nOpcoes = opt->nChoices < 0 ? 0 :
               (opt->nChoices > AIO_PRESET_CHOICES_MAX ? AIO_PRESET_CHOICES_MAX : opt->nChoices);
  for (int i = 0; i < p->nOpcoes; i++) {
    snprintf(p->valores[i], sizeof p->valores[0], "%.*s", (int)sizeof p->valores[0] - 1, opt->choices[i]);
    const char *lbl = opt->choiceLabels[i][0] ? opt->choiceLabels[i] : opt->choices[i];
    snprintf(p->rotulos[i], sizeof p->rotulos[0], "%.*s", (int)sizeof p->rotulos[0] - 1, lbl);
  }
  int primeiroSel = -1;
  if (selecionados && nSelecionados > 0) {
    for (int s = 0; s < nSelecionados; s++) {
      if (!selecionados[s] || !selecionados[s][0]) continue;
      for (int i = 0; i < p->nOpcoes; i++) {
        if (!strcmp(p->valores[i], selecionados[s])) {
          hubMaskPor(&p->originalMask, i, 1);
          if (primeiroSel < 0) primeiroSel = i;
          if (!p->multi) break;
        }
      }
      if (!p->multi && primeiroSel >= 0) break;
    }
  }
  p->rascunhoMask = p->originalMask;
  if (p->nOpcoes > 0) {
    p->foco = primeiroSel >= 0 ? primeiroSel : 0;
    snprintf(p->focoId, sizeof p->focoId, "%.*s", (int)sizeof p->focoId - 1, p->valores[p->foco]);
  }
}

static inline int hubPickerSujo(const HubPickerEstado *p) {
  return p && memcmp(&p->rascunhoMask, &p->originalMask, sizeof p->rascunhoMask) != 0;
}

static inline int hubPickerSelecionadosRascunho(const HubPickerEstado *p) {
  return p ? hubPickerContar(p->rascunhoMask, p->nOpcoes) + p->extras : 0;
}

static inline HubPickerRes hubPickerAlternar(HubPickerEstado *p, int idx, int somenteLeitura) {
  if (!p || idx < 0 || idx >= p->nOpcoes || idx >= AIO_PRESET_CHOICES_MAX) {
    return HUB_PICK_INVALIDO;
  }
  if (somenteLeitura) return HUB_PICK_SOMENTE_LEITURA;
  if (!p->multi) {
    memset(&p->rascunhoMask, 0, sizeof p->rascunhoMask);
    hubMaskPor(&p->rascunhoMask, idx, 1);
    return HUB_PICK_OK;
  }
  if (hubMaskTem(&p->rascunhoMask, idx)) {
    hubMaskPor(&p->rascunhoMask, idx, 0);
    return HUB_PICK_OK;
  }
  int atual = hubPickerSelecionadosRascunho(p);
  if (p->hasMax && p->maxSel > 0 && atual >= p->maxSel) {
    return HUB_PICK_LIMITE_MAX;
  }
  hubMaskPor(&p->rascunhoMask, idx, 1);
  return HUB_PICK_OK;
}

static inline HubPickerRes hubPickerLimpar(HubPickerEstado *p, int somenteLeitura) {
  if (!p) return HUB_PICK_INVALIDO;
  if (somenteLeitura) return HUB_PICK_SOMENTE_LEITURA;
  memset(&p->rascunhoMask, 0, sizeof p->rascunhoMask);
  p->extras = 0;
  return HUB_PICK_OK;
}

static inline HubPickerRes hubPickerPodeConcluir(const HubPickerEstado *p) {
  if (!p) return HUB_PICK_INVALIDO;
  int n = hubPickerSelecionadosRascunho(p);
  if (p->required && n == 0) return HUB_PICK_OBRIGATORIO;
  if (p->hasMin && p->minSel > 0 && n < p->minSel) return HUB_PICK_MINIMO;
  if (p->hasMax && p->maxSel > 0 && n > p->maxSel) return HUB_PICK_LIMITE_MAX;
  return HUB_PICK_OK;
}

static inline HubPickerRes hubPickerConfirmar(HubPickerEstado *p, int somenteLeitura) {
  if (!p) return HUB_PICK_INVALIDO;
  if (somenteLeitura) return HUB_PICK_SOMENTE_LEITURA;
  HubPickerRes v = hubPickerPodeConcluir(p);
  if (v != HUB_PICK_OK) return v;
  p->originalMask = p->rascunhoMask;
  return HUB_PICK_OK;
}

static inline void hubPickerCancelar(HubPickerEstado *p) {
  if (!p) return;
  p->rascunhoMask = p->originalMask;
}

static inline int hubPickerRestaurarFoco(HubPickerEstado *p, const char *idDesejado,
                                         int fallbackIdx) {
  if (!p || p->nOpcoes <= 0) {
    if (p) {
      p->foco = -1;
      p->focoId[0] = '\0';
    }
    return -1;
  }
  const char *alvo = (idDesejado && idDesejado[0]) ? idDesejado : p->focoId;
  int found = -1;
  if (alvo && alvo[0]) {
    for (int i = 0; i < p->nOpcoes; i++) {
      if (!strcmp(p->valores[i], alvo)) { found = i; break; }
    }
  }
  if (found < 0) {
    found = fallbackIdx < 0 ? 0 : (fallbackIdx >= p->nOpcoes ? p->nOpcoes - 1 : fallbackIdx);
  }
  p->foco = found;
  snprintf(p->focoId, sizeof p->focoId, "%s", p->valores[found]);
  return found;
}

static inline int hubPickerExtrairValores(const HubPickerEstado *p, int usarRascunho,
                                          const char **outVals, int maxOut) {
  if (!p || !outVals || maxOut <= 0) return 0;
  HubMask mask = usarRascunho ? p->rascunhoMask : p->originalMask;
  int n = 0;
  for (int i = 0; i < p->nOpcoes && n < maxOut; i++) {
    if (hubMaskTem(&mask, i)) outVals[n++] = p->valores[i];
  }
  return n;
}

/* ============================================================================
 * 4. NNTP Server Management (HS-05..08)
 * ============================================================================ */

#define HUB_NNTP_MAX       16
#define HUB_NNTP_PORT_MIN  1
#define HUB_NNTP_PORT_MAX  65535
#define HUB_NNTP_CONN_MIN  1
#define HUB_NNTP_CONN_MAX  50
#define HUB_NNTP_MASK      "\xE2\x80\xA2\xE2\x80\xA2\xE2\x80\xA2\xE2\x80\xA2\xE2\x80\xA2\xE2\x80\xA2"

typedef enum {
  HUB_NNTP_OK = 0,
  HUB_NNTP_ERR_HOST = 1,
  HUB_NNTP_ERR_PORTA = 2,
  HUB_NNTP_ERR_CONEXOES = 3,
  HUB_NNTP_ERR_LIMITE = 4,
  HUB_NNTP_ERR_SOMENTE_LEITURA = 5,
  HUB_NNTP_ERR_INDICE = 6
} HubNntpErr;

typedef struct {
  uint32_t id;
  char host[128];
  int port;
  int ssl;
  char username[96];
  char password[192];
  int maxConnections;
  int isBackup;
  int formatoUri;
  int origemIdx; /* índice estável no JSON carregado; -1 para servidor novo */
} HubNntpServidor;

typedef struct {
  HubNntpServidor itens[HUB_NNTP_MAX];
  int count;
  uint32_t proximoId;
  int foco;
  uint32_t confirmarRemId;
  int temBackupRem;
  int backupRemIdx;
  HubNntpServidor backupRem;
} HubNntpLista;

static inline int hubNntpValidarHost(const char *host) {
  if (!host || !host[0]) return 0;
  size_t len = strlen(host);
  if (len >= 128u) return 0;
  for (size_t i = 0; i < len; i++) {
    unsigned char c = (unsigned char)host[i];
    if (c <= 0x20u || c == 0x7Fu || c == '/' || c == '\\' || c == '@' || c == '?' || c == '#') {
      return 0;
    }
  }
  return 1;
}

static inline int hubNntpValidarPorta(int port) {
  return port >= HUB_NNTP_PORT_MIN && port <= HUB_NNTP_PORT_MAX;
}

static inline int hubNntpValidarConexoes(int conns) {
  return conns >= HUB_NNTP_CONN_MIN && conns <= HUB_NNTP_CONN_MAX;
}

static inline HubNntpErr hubNntpValidar(const HubNntpServidor *s) {
  if (!s || !hubNntpValidarHost(s->host)) return HUB_NNTP_ERR_HOST;
  if (!hubNntpValidarPorta(s->port)) return HUB_NNTP_ERR_PORTA;
  if (!hubNntpValidarConexoes(s->maxConnections)) return HUB_NNTP_ERR_CONEXOES;
  return HUB_NNTP_OK;
}

static inline void hubNntpPadrao(HubNntpServidor *s) {
  if (!s) return;
  memset(s, 0, sizeof *s);
  s->port = 563;
  s->ssl = 1;
  s->maxConnections = 10;
  s->origemIdx = -1;
}

static inline void hubNntpLimparServidor(HubNntpServidor *s) {
  if (!s) return;
  hubWipeMem(s->password, sizeof s->password);
  hubWipeMem(s->username, sizeof s->username);
  memset(s, 0, sizeof *s);
}

static inline void hubNntpMascararSenha(const char *senha, char *out, size_t cap) {
  if (!out || !cap) return;
  if (senha && senha[0]) snprintf(out, cap, "%s", HUB_NNTP_MASK);
  else out[0] = '\0';
}

/* Safe human-readable summary: never writes password or username credentials. */
static inline void hubNntpResumoSeguro(const HubNntpServidor *s, char *out, size_t cap) {
  if (!out || !cap) return;
  if (!s || !s->host[0]) {
    out[0] = '\0';
    return;
  }
  snprintf(out, cap, "%s:%d (%s · %d)", s->host, s->port,
           s->ssl ? "SSL" : "NNTP", s->maxConnections);
}

static inline int hubNntpHexVal(char c) {
  if (c >= '0' && c <= '9') return c - '0';
  if (c >= 'A' && c <= 'F') return 10 + (c - 'A');
  if (c >= 'a' && c <= 'f') return 10 + (c - 'a');
  return -1;
}

static inline int hubNntpUriUnreserved(unsigned char c) {
  return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') ||
         (c >= '0' && c <= '9') || c == '-' || c == '.' || c == '_' || c == '~';
}

static inline int hubNntpPercentEncode(const char *src, char *out, size_t cap) {
  static const char kHex[16] = {
    '0', '1', '2', '3', '4', '5', '6', '7',
    '8', '9', 'A', 'B', 'C', 'D', 'E', 'F'
  };
  if (!out || cap == 0u) return 0;
  if (!src) {
    out[0] = '\0';
    return 1;
  }
  size_t pos = 0u;
  for (size_t i = 0u; src[i] != '\0'; i++) {
    unsigned char c = (unsigned char)src[i];
    if (hubNntpUriUnreserved(c)) {
      if (pos + 1u >= cap) {
        hubWipeMem(out, cap);
        return 0;
      }
      out[pos++] = (char)c;
    } else {
      if (pos + 3u >= cap) {
        hubWipeMem(out, cap);
        return 0;
      }
      out[pos++] = '%';
      out[pos++] = kHex[(c >> 4) & 0x0Fu];
      out[pos++] = kHex[c & 0x0Fu];
    }
  }
  out[pos] = '\0';
  return 1;
}

static inline void hubNntpPercentDecode(const char *src, size_t srcLen,
                                        char *out, size_t cap) {
  if (!out || cap == 0u) return;
  if (!src || srcLen == 0u) {
    out[0] = '\0';
    return;
  }
  size_t pos = 0u;
  for (size_t i = 0u; i < srcLen && pos + 1u < cap; ) {
    if (src[i] == '%' && i + 2u < srcLen) {
      int hi = hubNntpHexVal(src[i + 1u]);
      int lo = hubNntpHexVal(src[i + 2u]);
      if (hi >= 0 && lo >= 0) {
        unsigned char decoded = (unsigned char)((hi << 4) | lo);
        if (decoded != 0u) {
          out[pos++] = (char)decoded;
          i += 3u;
          continue;
        }
      }
    }
    out[pos++] = src[i++];
  }
  out[pos] = '\0';
}

static inline int hubNntpParseUri(const char *uri, HubNntpServidor *out) {
  if (!uri || !out) return 0;
  hubNntpPadrao(out);
  int ssl = 0;
  const char *p = NULL;
  if (!strncmp(uri, "nntps://", 8u)) {
    ssl = 1;
    p = uri + 8;
  } else if (!strncmp(uri, "nntp://", 7u)) {
    ssl = 0;
    p = uri + 7;
  } else {
    return 0;
  }
  out->ssl = ssl;
  out->port = ssl ? 563 : 119;
  out->formatoUri = 1;
  const char *authEnd = p;
  while (*authEnd && *authEnd != '/' && *authEnd != '?' && *authEnd != '#') authEnd++;
  const char *slash = (*authEnd == '/') ? authEnd : NULL;
  size_t authLen = (size_t)(authEnd - p);
  const char *at = NULL;
  for (size_t i = 0; i < authLen; i++) {
    if (p[i] == '@') at = p + i;
  }
  const char *hostPart = p;
  size_t hostLen = authLen;
  if (at) {
    size_t credLen = (size_t)(at - p);
    const char *colon = NULL;
    for (size_t i = 0; i < credLen; i++) {
      if (p[i] == ':') { colon = p + i; break; }
    }
    if (colon) {
      size_t uLen = (size_t)(colon - p);
      size_t pwLen = (size_t)(at - (colon + 1));
      hubNntpPercentDecode(p, uLen, out->username, sizeof out->username);
      hubNntpPercentDecode(colon + 1, pwLen, out->password, sizeof out->password);
    } else {
      hubNntpPercentDecode(p, credLen, out->username, sizeof out->username);
    }
    hostPart = at + 1;
    hostLen = authLen - credLen - 1u;
  }
  if (hostLen == 0u) {
    hubNntpLimparServidor(out);
    return 0;
  }
  const char *hostStart = hostPart;
  size_t pureHostLen = 0u;
  const char *portStr = NULL;
  size_t portLen = 0u;
  if (hostPart[0] == '[') {
    const char *rbr = NULL;
    for (size_t i = 1u; i < hostLen; i++) {
      if (hostPart[i] == '[') {
        hubNntpLimparServidor(out);
        return 0;
      }
      if (hostPart[i] == ']') {
        rbr = hostPart + i;
        break;
      }
    }
    if (!rbr) {
      hubNntpLimparServidor(out);
      return 0;
    }
    hostStart = hostPart + 1;
    pureHostLen = (size_t)(rbr - hostStart);
    if (pureHostLen == 0u || pureHostLen >= sizeof out->host ||
        !memchr(hostStart, ':', pureHostLen)) {
      hubNntpLimparServidor(out);
      return 0;
    }
    size_t afterIdx = (size_t)(rbr - hostPart) + 1u;
    if (afterIdx < hostLen) {
      if (hostPart[afterIdx] != ':') {
        hubNntpLimparServidor(out);
        return 0;
      }
      portStr = hostPart + afterIdx + 1u;
      portLen = hostLen - afterIdx - 1u;
      if (portLen == 0u) {
        hubNntpLimparServidor(out);
        return 0;
      }
    }
  } else {
    const char *portColon = NULL;
    int colonCount = 0;
    for (size_t i = 0u; i < hostLen; i++) {
      if (hostPart[i] == '[' || hostPart[i] == ']') {
        hubNntpLimparServidor(out);
        return 0;
      }
      if (hostPart[i] == ':') {
        portColon = hostPart + i;
        colonCount++;
      }
    }
    if (colonCount > 1) {
      hubNntpLimparServidor(out);
      return 0;
    }
    pureHostLen = portColon ? (size_t)(portColon - hostPart) : hostLen;
    if (pureHostLen == 0u || pureHostLen >= sizeof out->host) {
      hubNntpLimparServidor(out);
      return 0;
    }
    if (portColon) {
      portStr = portColon + 1;
      portLen = hostLen - pureHostLen - 1u;
      if (portLen == 0u) {
        hubNntpLimparServidor(out);
        return 0;
      }
    }
  }
  memcpy(out->host, hostStart, pureHostLen);
  out->host[pureHostLen] = '\0';
  if (portStr) {
    if (portLen == 0u || portLen > 5u) {
      hubNntpLimparServidor(out);
      return 0;
    }
    int portVal = 0;
    for (size_t i = 0u; i < portLen; i++) {
      unsigned char ch = (unsigned char)portStr[i];
      if (ch < '0' || ch > '9') {
        hubNntpLimparServidor(out);
        return 0;
      }
      portVal = portVal * 10 + (int)(ch - '0');
    }
    out->port = portVal;
  }
  if (slash && slash[1]) {
    const char *cp = slash + 1;
    const char *ce = cp;
    while (*ce && *ce != '/' && *ce != '?' && *ce != '#') ce++;
    size_t cLen = (size_t)(ce - cp);
    if (cLen > 0u) {
      if (cLen > 3u) {
        hubNntpLimparServidor(out);
        return 0;
      }
      int connVal = 0;
      for (size_t i = 0u; i < cLen; i++) {
        unsigned char ch = (unsigned char)cp[i];
        if (ch < '0' || ch > '9') {
          hubNntpLimparServidor(out);
          return 0;
        }
        connVal = connVal * 10 + (int)(ch - '0');
      }
      out->maxConnections = connVal;
    }
  }
  if (hubNntpValidar(out) != HUB_NNTP_OK) {
    hubNntpLimparServidor(out);
    return 0;
  }
  return 1;
}

static inline int hubNntpFormatarUri(const HubNntpServidor *s, char *out, size_t cap) {
  if (!s || !out || cap == 0u || hubNntpValidar(s) != HUB_NNTP_OK) return 0;
  const char *scheme = s->ssl ? "nntps" : "nntp";
  int bracketHost = (strchr(s->host, ':') != NULL && s->host[0] != '[');
  const char *hbOpen = bracketHost ? "[" : "";
  const char *hbClose = bracketHost ? "]" : "";
  int w = 0;
  if (s->username[0] || s->password[0]) {
    char encUser[sizeof s->username * 3u];
    char encPass[sizeof s->password * 3u];
    int okU = hubNntpPercentEncode(s->username, encUser, sizeof encUser);
    int okP = okU ? hubNntpPercentEncode(s->password, encPass, sizeof encPass) : 0;
    if (okU && okP) {
      w = snprintf(out, cap, "%s://%s:%s@%s%s%s:%d/%d",
                   scheme, encUser, encPass, hbOpen, s->host, hbClose,
                   s->port, s->maxConnections);
    }
    hubWipeMem(encUser, sizeof encUser);
    hubWipeMem(encPass, sizeof encPass);
    if (!okU || !okP) {
      hubWipeMem(out, cap);
      return 0;
    }
  } else {
    w = snprintf(out, cap, "%s://%s%s%s:%d/%d",
                 scheme, hbOpen, s->host, hbClose, s->port, s->maxConnections);
  }
  if (w <= 0 || (size_t)w >= cap) {
    hubWipeMem(out, cap);
    return 0;
  }
  return 1;
}

/* Human-readable display names for AIOStreams service IDs (P3-2). */
static inline void hubNomeServicoExibicao(const char *id, char *out, size_t cap) {
  if (!out || cap == 0u) return;
  out[0] = '\0';
  if (!id || !id[0]) return;
  static const struct { const char *key; const char *disp; } kMap[] = {
    { "realdebrid", "Real-Debrid" },
    { "real-debrid", "Real-Debrid" },
    { "torbox", "TorBox" },
    { "torbox_pro", "TorBox Pro" },
    { "torbox-pro", "TorBox Pro" },
    { "torbox_usenet", "TorBox Usenet" },
    { "alldebrid", "AllDebrid" },
    { "premiumize", "Premiumize" },
    { "debridlink", "Debrid-Link" },
    { "debrid-link", "Debrid-Link" },
    { "easydebrid", "EasyDebrid" },
    { "debrider", "Debrider" },
    { "offcloud", "Offcloud" },
    { "pikpak", "PikPak" },
    { "putio", "Put.io" },
    { "put.io", "Put.io" },
    { "seedr", "Seedr" },
    { "torrin", "Torrin" },
    { "easynews", "Easynews" },
    { "nzbdav", "NzbDAV" },
    { "altmount", "AltMount" },
    { "stremthru_newz", "StremThru Newz" },
    { "stremthru-newz", "StremThru Newz" },
    { "stremio_nntp", "Stremio NNTP" },
    { "aiostreams", "AIOStreams" },
    { "stremthru", "StremThru" },
    { "mediaflow", "MediaFlow" }
  };
  for (size_t i = 0u; i < sizeof kMap / sizeof kMap[0]; i++) {
    if (hubStrEqCi(id, kMap[i].key)) {
      snprintf(out, cap, "%s", kMap[i].disp);
      return;
    }
  }
  snprintf(out, cap, "%.*s", (int)(cap - 1u), id);
  if (out[0] >= 'a' && out[0] <= 'z') out[0] = (char)(out[0] - 'a' + 'A');
}

static inline void hubNntpListaIniciar(HubNntpLista *l) {
  if (!l) return;
  memset(l, 0, sizeof *l);
  l->proximoId = 1u;
  l->foco = -1;
}

static inline void hubNntpListaLimpar(HubNntpLista *l) {
  if (!l) return;
  for (int i = 0; i < HUB_NNTP_MAX; i++) hubNntpLimparServidor(&l->itens[i]);
  hubNntpLimparServidor(&l->backupRem);
  hubNntpListaIniciar(l);
}

static inline HubNntpErr hubNntpListaAdicionar(HubNntpLista *l, const HubNntpServidor *s,
                                               int somenteLeitura) {
  if (!l || !s) return HUB_NNTP_ERR_INDICE;
  if (somenteLeitura) return HUB_NNTP_ERR_SOMENTE_LEITURA;
  if (l->count >= HUB_NNTP_MAX) return HUB_NNTP_ERR_LIMITE;
  HubNntpErr err = hubNntpValidar(s);
  if (err != HUB_NNTP_OK) return err;
  if (l->proximoId == 0u) l->proximoId = 1u;
  HubNntpServidor *dst = &l->itens[l->count];
  *dst = *s;
  dst->id = l->proximoId++;
  l->foco = l->count;
  l->count++;
  l->confirmarRemId = 0u;
  return HUB_NNTP_OK;
}

static inline HubNntpErr hubNntpListaAtualizar(HubNntpLista *l, int idx,
                                               const HubNntpServidor *s,
                                               int somenteLeitura) {
  if (!l || !s || idx < 0 || idx >= l->count) return HUB_NNTP_ERR_INDICE;
  if (somenteLeitura) return HUB_NNTP_ERR_SOMENTE_LEITURA;
  HubNntpErr err = hubNntpValidar(s);
  if (err != HUB_NNTP_OK) return err;
  uint32_t idPreservado = l->itens[idx].id;
  l->itens[idx] = *s;
  l->itens[idx].id = idPreservado;
  l->confirmarRemId = 0u;
  return HUB_NNTP_OK;
}

/* Reorder via CH+ (delta = -1) / CH- (delta = +1), clamped to valid bounds. */
static inline int hubNntpListaReordenar(HubNntpLista *l, int idx, int delta, int somenteLeitura) {
  if (!l || idx < 0 || idx >= l->count) return -1;
  if (somenteLeitura || delta == 0) return idx;
  int dst = idx + (delta < 0 ? -1 : 1);
  if (dst < 0) dst = 0;
  if (dst >= l->count) dst = l->count - 1;
  if (dst == idx) return idx;
  HubNntpServidor tmp = l->itens[idx];
  l->itens[idx] = l->itens[dst];
  l->itens[dst] = tmp;
  hubNntpLimparServidor(&tmp);
  l->foco = dst;
  l->confirmarRemId = 0u;
  return dst;
}

static inline void hubNntpCancelarRemocao(HubNntpLista *l) {
  if (!l) return;
  l->confirmarRemId = 0u;
}

/* HS-08 2-step deletion:
 * Returns -1 on invalid/read-only, 0 when armed on 1st OK, 1 when deleted on 2nd OK. */
static inline int hubNntpConfirmarRemocao(HubNntpLista *l, int idx, int somenteLeitura) {
  if (!l || somenteLeitura || idx < 0 || idx >= l->count) return -1;
  uint32_t id = l->itens[idx].id;
  if (l->confirmarRemId == 0u || l->confirmarRemId != id) {
    l->confirmarRemId = id;
    return 0;
  }
  hubNntpLimparServidor(&l->backupRem);
  l->backupRem = l->itens[idx];
  l->backupRemIdx = idx;
  l->temBackupRem = 1;
  for (int i = idx; i + 1 < l->count; i++) {
    l->itens[i] = l->itens[i + 1];
  }
  hubNntpLimparServidor(&l->itens[l->count - 1]);
  l->count--;
  l->confirmarRemId = 0u;
  if (l->count <= 0) {
    l->foco = -1;
  } else if (l->foco >= l->count) {
    l->foco = l->count - 1;
  } else if (l->foco < 0) {
    l->foco = 0;
  }
  return 1;
}

static inline int hubNntpDesfazerRemocao(HubNntpLista *l, int somenteLeitura) {
  if (!l || somenteLeitura || !l->temBackupRem || l->count >= HUB_NNTP_MAX) return 0;
  int ins = l->backupRemIdx;
  if (ins < 0) ins = 0;
  if (ins > l->count) ins = l->count;
  for (int i = l->count; i > ins; i--) {
    l->itens[i] = l->itens[i - 1];
  }
  l->itens[ins] = l->backupRem;
  hubNntpLimparServidor(&l->backupRem);
  l->temBackupRem = 0;
  l->count++;
  l->foco = ins;
  l->confirmarRemId = 0u;
  return 1;
}

/* ============================================================================
 * 5. Template Preview, Diff & Conflict Collector (HT-01..03)
 * ============================================================================ */

#define HUB_TMPL_MAX_ITEMS 64

typedef enum {
  HUB_TMPL_ITEM_ENTRA = 0,
  HUB_TMPL_ITEM_MUDA = 1,
  HUB_TMPL_ITEM_CONFLITO = 2,
  HUB_TMPL_ITEM_BLOQUEADO = 3
} HubTemplateItemTipo;

typedef enum {
  HUB_TMPL_RES_MANTER_MEU = 0,
  HUB_TMPL_RES_USAR_TEMPLATE = 1
} HubTemplateResolucao;

typedef struct {
  char path[128];
  char antes[96];
  char depois[96];
  HubTemplateItemTipo tipo;
  HubTemplateResolucao resolucao;
  int secreto;
} HubTemplateItem;

typedef struct {
  AioJsonErr err;
  AioTemplateMergeReport report;
  int nItens;
  int itensOmitidos;
  HubTemplateItem itens[HUB_TMPL_MAX_ITEMS];
  int somenteBloqueados;
} HubTemplatePrevia;

static inline int hubTmplPrivateField(const char *key) {
  static const char *const words[] = {
    "password", "credential", "apikey", "token", "secret", "uuid", "headers",
    "ip", "host", "url", "accesskey", "identifier", "instanceid",
    "aiostreamsauth", "username", "endpoint", "email", "clientid"
  };
  if (!key) return 1;
  size_t n = strlen(key);
  if (n >= 128u) return 1;
  if (!strcmp(key, "addonLogo") || !strcmp(key, "addonBackground")) return 1;
  char lower[128];
  for (size_t i = 0; i <= n; i++) lower[i] = (char)hubAsciiLower((unsigned char)key[i]);
  if (!strcmp(lower, "lock") || !strcmp(lower, "script") || !strcmp(lower, "auth")) return 1;
  for (size_t i = 0; i < sizeof words / sizeof *words; i++) {
    if (strstr(lower, words[i]) &&
        (strcmp(words[i], "ip") || !strcmp(lower, "ip") || !strcmp(lower, "publicip"))) {
      return 1;
    }
  }
  return 0;
}

static inline int hubTmplKeyProtected(const char *key, size_t keyLen) {
  static const char *const keys[] = {
    "key", "services", "debrid", "proxy", "parentConfig", "variants",
    "activeVariants", "autoVariants", "linkedAccounts", "appliedTemplates"
  };
  if (!key || strlen(key) != keyLen) return 1;
  if (hubTmplPrivateField(key) || aiojson_path_is_secret(key)) return 1;
  if (hubStrContainsCi(key, "override")) return 1;
  for (size_t i = 0; i < sizeof keys / sizeof *keys; i++) {
    if (hubStrEqCi(key, keys[i])) return 1;
  }
  return 0;
}

static inline int hubTmplHasProtected(const AioJsonNode *v, int preset) {
  if (!v) return 0;
  if (v->type == AIOJSON_OBJECT) {
    for (const AioJsonMember *m = v->u.obj.first; m; m = m->next) {
      if (preset && m->keyLen == sizeof "instanceId" - 1u &&
          !strcmp(m->key, "instanceId") && m->val && m->val->type == AIOJSON_STRING) {
        continue;
      }
      if (hubTmplKeyProtected(m->key, m->keyLen) || hubStrEqCi(m->key, "presets") ||
          hubTmplHasProtected(m->val, 0)) {
        return 1;
      }
    }
  } else if (v->type == AIOJSON_ARRAY) {
    for (const AioJsonElem *e = v->u.arr.first; e; e = e->next) {
      if (hubTmplHasProtected(e->val, preset && e->val && e->val->type == AIOJSON_OBJECT)) {
        return 1;
      }
    }
  }
  return 0;
}

static inline int hubTmplPathProtected(const char *path) {
  if (!path || !path[0]) return 1;
  if (aiojson_path_is_secret(path)) return 1;
  const char *p = path;
  while (*p) {
    const char *dot = strchr(p, '.');
    size_t segLen = dot ? (size_t)(dot - p) : strlen(p);
    if (segLen == 0u || segLen >= 128u) return 1;
    char seg[128];
    memcpy(seg, p, segLen);
    seg[segLen] = '\0';
    if (hubTmplKeyProtected(seg, segLen) || hubStrEqCi(seg, "presets")) return 1;
    if (!dot) break;
    p = dot + 1;
  }
  return 0;
}

static inline void hubTmplFormatNode(const AioJsonDoc *doc, const AioJsonNode *node,
                                     int secreto, char *out, size_t cap) {
  if (!out || !cap) return;
  if (!node) {
    snprintf(out, cap, "-");
    return;
  }
  if (secreto || hubTmplHasProtected(node, 0)) {
    snprintf(out, cap, "%s", HUB_NNTP_MASK);
    return;
  }
  if (node->type == AIOJSON_STRING) {
    if (!aiojson_node_str(node, out, cap)) snprintf(out, cap, "\"...\"");
    return;
  }
  if (node->type == AIOJSON_OBJECT) {
    snprintf(out, cap, "{%u}", (unsigned)node->u.obj.count);
    return;
  }
  if (node->type == AIOJSON_ARRAY) {
    const char *raw = NULL;
    size_t rawLen = 0;
    if (aiojson_node_raw(doc, node, &raw, &rawLen) && rawLen < cap) {
      memcpy(out, raw, rawLen);
      out[rawLen] = '\0';
    } else {
      snprintf(out, cap, "[%u]", (unsigned)node->u.arr.count);
    }
    return;
  }
  const char *raw = NULL;
  size_t rawLen = 0;
  if (aiojson_node_raw(doc, node, &raw, &rawLen)) {
    size_t copy = rawLen < cap - 1u ? rawLen : (cap - 1u);
    memcpy(out, raw, copy);
    out[copy] = '\0';
  } else {
    out[0] = '\0';
  }
}

static inline int hubTmplValUnchanged(const AioJsonDoc *atualDoc, const AioJsonNode *atual,
                                      const AioJsonDoc *antDoc, const AioJsonNode *anterior) {
  if (!atual || !anterior) return 0;
  size_t len = atual->end - atual->start;
  return len == (anterior->end - anterior->start) &&
         !memcmp(atualDoc->src + atual->start, antDoc->src + anterior->start, len);
}

static inline void hubTmplPushItem(HubTemplatePrevia *previa, const char *path,
                                   HubTemplateItemTipo tipo, int secreto,
                                   const AioJsonDoc *atualDoc, const AioJsonNode *local,
                                   const AioJsonDoc *templDoc, const AioJsonNode *novo) {
  if (!previa) return;
  if (previa->nItens >= HUB_TMPL_MAX_ITEMS) {
    previa->itensOmitidos++;
    return;
  }
  HubTemplateItem *it = &previa->itens[previa->nItens++];
  memset(it, 0, sizeof *it);
  snprintf(it->path, sizeof it->path, "%s", path);
  it->tipo = tipo;
  it->resolucao = HUB_TMPL_RES_MANTER_MEU;
  it->secreto = secreto ? 1 : 0;
  hubTmplFormatNode(atualDoc, local, it->secreto, it->antes, sizeof it->antes);
  hubTmplFormatNode(templDoc, novo, it->secreto, it->depois, sizeof it->depois);
}

static inline void hubTmplColetarObj(HubTemplatePrevia *previa, int inherited,
                                     const char *prefixo,
                                     const AioJsonDoc *atualDoc, const AioJsonNode *atual,
                                     const AioJsonDoc *antDoc, const AioJsonNode *anterior,
                                     const AioJsonDoc *templDoc, const AioJsonNode *templ) {
  if (!previa || !templ || templ->type != AIOJSON_OBJECT) return;
  for (const AioJsonMember *field = templ->u.obj.first; field; field = field->next) {
    char path[128];
    if (prefixo && prefixo[0]) snprintf(path, sizeof path, "%s.%s", prefixo, field->key);
    else snprintf(path, sizeof path, "%s", field->key);

    const AioJsonNode *novo = field->val;
    const AioJsonNode *local = atual ? aiojson_obj_get(atual, field->key) : NULL;
    const AioJsonNode *base = anterior ? aiojson_obj_get(anterior, field->key) : NULL;
    int keyProt = hubTmplKeyProtected(field->key, field->keyLen);
    int secreto = keyProt || aiojson_path_is_secret(path);

    if (keyProt || (local && hubStrEqCi(field->key, "presets"))) {
      hubTmplPushItem(previa, path, HUB_TMPL_ITEM_BLOQUEADO, secreto, atualDoc, local, templDoc, novo);
    } else if (local && local->type == AIOJSON_OBJECT && novo->type == AIOJSON_OBJECT &&
               (!base || base->type == AIOJSON_OBJECT) && novo->u.obj.count) {
      hubTmplColetarObj(previa, inherited, path, atualDoc, local, antDoc, base, templDoc, novo);
    } else if (aiojson_equal(atualDoc, local, templDoc, novo) ||
               aiojson_equal(antDoc, base, templDoc, novo)) {
      /* preserved: unchanged or already applied */
    } else if (!local && !base) {
      int newProtected = hubTmplHasProtected(novo, !strcmp(field->key, "presets") &&
                                             novo->type == AIOJSON_ARRAY);
      if (inherited || newProtected) {
        hubTmplPushItem(previa, path, HUB_TMPL_ITEM_BLOQUEADO, secreto || newProtected,
                        atualDoc, local, templDoc, novo);
      } else {
        hubTmplPushItem(previa, path, HUB_TMPL_ITEM_ENTRA, secreto, atualDoc, local, templDoc, novo);
      }
    } else if (hubTmplHasProtected(novo, 0) || (local && hubTmplHasProtected(local, 0))) {
      hubTmplPushItem(previa, path, HUB_TMPL_ITEM_BLOQUEADO, 1, atualDoc, local, templDoc, novo);
    } else if (local && local->type == novo->type && local->type != AIOJSON_OBJECT &&
               hubTmplValUnchanged(atualDoc, local, antDoc, base)) {
      hubTmplPushItem(previa, path, HUB_TMPL_ITEM_MUDA, secreto, atualDoc, local, templDoc, novo);
    } else {
      hubTmplPushItem(previa, path, HUB_TMPL_ITEM_CONFLITO, secreto, atualDoc, local, templDoc, novo);
    }
  }
}

/* Prepares preview, per-path items, and candidate JSON on a copy without touching atual. */
static inline AioJsonErr hubTemplatePreparar(const char *atual, size_t atualLen,
                                             const char *anterior, size_t anteriorLen,
                                             const char *templ, size_t templLen,
                                             HubTemplatePrevia *previa,
                                             char *candidatoOut, size_t candidatoCap,
                                             size_t *candidatoLen) {
  if (candidatoLen) *candidatoLen = 0u;
  if (!previa) return AIOJSON_ERR_ARG;
  memset(previa, 0, sizeof *previa);
  if (!atual || !templ || !candidatoOut || !candidatoCap || (!anterior && anteriorLen)) {
    previa->err = AIOJSON_ERR_ARG;
    return AIOJSON_ERR_ARG;
  }

  char *scratch = (char *)malloc(candidatoCap);
  if (!scratch) {
    previa->err = AIOJSON_ERR_LIMIT;
    return AIOJSON_ERR_LIMIT;
  }

  size_t outLen = 0u;
  AioJsonErr err = aio_template_merge(atual, atualLen, anterior, anteriorLen,
                                      templ, templLen, scratch, candidatoCap,
                                      &outLen, &previa->report);
  previa->err = err;
  if (err != AIOJSON_OK) {
    hubWipeMem(scratch, candidatoCap);
    free(scratch);
    return err;
  }

  AioJsonArena arena;
  if (aiojson_arena_init(&arena, AIOJSON_DEFAULT_ARENA_CAP)) {
    AioJsonDoc atualDoc = {0}, antDoc = {0}, templDoc = {0};
    AioJsonErr pe = aiojson_parse(&arena, atual, atualLen, &atualDoc);
    if (pe == AIOJSON_OK && anterior) pe = aiojson_parse(&arena, anterior, anteriorLen, &antDoc);
    if (pe == AIOJSON_OK) pe = aiojson_parse(&arena, templ, templLen, &templDoc);
    if (pe == AIOJSON_OK && atualDoc.root && templDoc.root &&
        atualDoc.root->type == AIOJSON_OBJECT && templDoc.root->type == AIOJSON_OBJECT) {
      const AioJsonNode *parent = aiojson_obj_get(atualDoc.root, "parentConfig");
      int inherited = parent && parent->type != AIOJSON_NULL;
      hubTmplColetarObj(previa, inherited, "", &atualDoc, atualDoc.root,
                        &antDoc, antDoc.root, &templDoc, templDoc.root);
    }
    if (arena.buf && arena.used) hubWipeMem(arena.buf, arena.used);
    aiojson_arena_free(&arena);
  }

  memmove(candidatoOut, scratch, outLen + 1u);
  if (candidatoLen) *candidatoLen = outLen;
  hubWipeMem(scratch, candidatoCap);
  free(scratch);

  previa->somenteBloqueados =
    (previa->report.bloqueados > 0u && previa->report.adicionados == 0u &&
     previa->report.atualizados == 0u && previa->report.conflitos == 0u);
  return AIOJSON_OK;
}

static inline int hubTemplateDefinirResolucao(HubTemplatePrevia *previa, const char *path,
                                              HubTemplateResolucao res) {
  if (!previa || !path || !path[0]) return 0;
  for (int i = 0; i < previa->nItens; i++) {
    if (!strcmp(previa->itens[i].path, path)) {
      if (previa->itens[i].tipo != HUB_TMPL_ITEM_CONFLITO) return 0;
      previa->itens[i].resolucao = res;
      return 1;
    }
  }
  return 0;
}

static inline size_t hubTemplateContarConflitos(const HubTemplatePrevia *previa,
                                                size_t *outUsarTemplate) {
  if (outUsarTemplate) *outUsarTemplate = 0u;
  if (!previa) return 0u;
  size_t usar = 0u;
  for (int i = 0; i < previa->nItens; i++) {
    if (previa->itens[i].tipo == HUB_TMPL_ITEM_CONFLITO &&
        previa->itens[i].resolucao == HUB_TMPL_RES_USAR_TEMPLATE) {
      usar++;
    }
  }
  if (outUsarTemplate) *outUsarTemplate = usar;
  return previa->report.conflitos;
}

static inline size_t hubTemplateMudancasEfetivas(const HubTemplatePrevia *previa) {
  if (!previa) return 0u;
  size_t usar = 0u;
  (void)hubTemplateContarConflitos(previa, &usar);
  return previa->report.adicionados + previa->report.atualizados + usar;
}

/* Rebuilds candidate JSON on a fresh copy applying safe changes + conflicts resolved
 * as HUB_TMPL_RES_USAR_TEMPLATE. On any error, candidatoOut and atual stay intact. */
static inline AioJsonErr hubTemplateReconstruirCandidato(const HubTemplatePrevia *previa,
                                                         const char *atual, size_t atualLen,
                                                         const char *anterior, size_t anteriorLen,
                                                         const char *templ, size_t templLen,
                                                         char *candidatoOut, size_t candidatoCap,
                                                         size_t *candidatoLen) {
  if (candidatoLen) *candidatoLen = 0u;
  if (!previa || !atual || !templ || !candidatoOut || !candidatoCap || (!anterior && anteriorLen)) {
    return AIOJSON_ERR_ARG;
  }
  if (previa->err != AIOJSON_OK) return previa->err;

  char *scratch = (char *)malloc(candidatoCap);
  if (!scratch) return AIOJSON_ERR_LIMIT;
  size_t curLen = 0u;
  AioTemplateMergeReport rep = {0};
  AioJsonErr err = aio_template_merge(atual, atualLen, anterior, anteriorLen,
                                      templ, templLen, scratch, candidatoCap,
                                      &curLen, &rep);
  if (err != AIOJSON_OK) {
    hubWipeMem(scratch, candidatoCap);
    free(scratch);
    return err;
  }

  size_t usarCount = 0u;
  (void)hubTemplateContarConflitos(previa, &usarCount);
  if (usarCount == 0u) {
    memcpy(candidatoOut, scratch, curLen + 1u);
    if (candidatoLen) *candidatoLen = curLen;
    hubWipeMem(scratch, candidatoCap);
    free(scratch);
    return AIOJSON_OK;
  }

  AioJsonArena arena;
  if (!aiojson_arena_init(&arena, AIOJSON_DEFAULT_ARENA_CAP)) {
    hubWipeMem(scratch, candidatoCap);
    free(scratch);
    return AIOJSON_ERR_LIMIT;
  }

  AioJsonDoc templDoc = {0};
  err = aiojson_parse(&arena, templ, templLen, &templDoc);
  const char *curPtr = scratch;
  if (err == AIOJSON_OK && templDoc.root && templDoc.root->type == AIOJSON_OBJECT) {
    for (int i = 0; i < previa->nItens && err == AIOJSON_OK; i++) {
      const HubTemplateItem *it = &previa->itens[i];
      if (it->tipo != HUB_TMPL_ITEM_CONFLITO ||
          it->resolucao != HUB_TMPL_RES_USAR_TEMPLATE) {
        continue;
      }
      if (hubTmplPathProtected(it->path)) {
        err = AIOJSON_ERR_PATCH;
        break;
      }
      const AioJsonNode *tv = aiojson_path(templDoc.root, it->path);
      if (!tv || hubTmplHasProtected(tv, 0)) {
        err = AIOJSON_ERR_PATCH;
        break;
      }
      const char *rawPtr = NULL;
      size_t rawLen = 0u;
      if (!aiojson_node_raw(&templDoc, tv, &rawPtr, &rawLen)) {
        err = AIOJSON_ERR_PATCH;
        break;
      }
      char *rawNull = aiojson_arena_strndup(&arena, rawPtr, rawLen);
      if (!rawNull) {
        err = AIOJSON_ERR_LIMIT;
        break;
      }
      char *nextPtr = NULL;
      size_t nextLen = 0u;
      err = aiojson_set_path_raw(&arena, curPtr, curLen, it->path, rawNull,
                                 &nextPtr, &nextLen);
      if (err == AIOJSON_OK) {
        curPtr = nextPtr;
        curLen = nextLen;
      }
    }
  } else if (err == AIOJSON_OK) {
    err = AIOJSON_ERR_SHAPE;
  }

  if (err == AIOJSON_OK && curLen >= candidatoCap) err = AIOJSON_ERR_LIMIT;
  if (err == AIOJSON_OK) {
    memmove(candidatoOut, curPtr, curLen);
    candidatoOut[curLen] = '\0';
    if (candidatoLen) *candidatoLen = curLen;
  }

  if (arena.buf && arena.used) hubWipeMem(arena.buf, arena.used);
  aiojson_arena_free(&arena);
  hubWipeMem(scratch, candidatoCap);
  free(scratch);
  return err;
}

#endif
