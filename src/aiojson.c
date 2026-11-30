#include "aiojson.h"
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

typedef struct {
  AioJsonArena *arena;
  const char *src;
  size_t len;
  size_t pos;
  AioJsonErr err;
  size_t errOffset;
} Parser;

int aiojson_arena_init(AioJsonArena *arena, size_t maxBytes) {
  if (!arena || !maxBytes) return 0;
  memset(arena, 0, sizeof *arena);
  arena->buf = malloc(maxBytes);
  if (!arena->buf) return 0;
  arena->cap = maxBytes;
  return 1;
}

void aiojson_arena_reset(AioJsonArena *arena) {
  if (!arena) return;
  if (arena->buf && arena->used) memset(arena->buf, 0, arena->used);
  arena->used = 0;
  arena->failed = 0;
}

void aiojson_arena_free(AioJsonArena *arena) {
  if (!arena) return;
  if (arena->buf) {
    memset(arena->buf, 0, arena->cap);
    free(arena->buf);
  }
  memset(arena, 0, sizeof *arena);
}

void *aiojson_arena_alloc(AioJsonArena *arena, size_t size, size_t align) {
  size_t mask, offset;
  void *ptr;
  if (!arena || !arena->buf || arena->failed) return NULL;
  if (align == 0) align = 1;
  mask = align - 1;
  if (arena->used > arena->cap - 0) { arena->failed = 1; return NULL; }
  offset = (arena->used + mask) & ~mask;
  if (offset < arena->used || size > arena->cap || offset > arena->cap - size) {
    arena->failed = 1;
    return NULL;
  }
  ptr = arena->buf + offset;
  arena->used = offset + size;
  if (arena->used > arena->peak) arena->peak = arena->used;
  if (size) memset(ptr, 0, size);
  return ptr;
}

char *aiojson_arena_strndup(AioJsonArena *arena, const char *s, size_t len) {
  char *dst;
  if (!s) return NULL;
  dst = aiojson_arena_alloc(arena, len + 1, 1);
  if (!dst) return NULL;
  if (len) memcpy(dst, s, len);
  dst[len] = 0;
  return dst;
}

static void skipWs(Parser *p) {
  while (p->pos < p->len) {
    unsigned char c = (unsigned char)p->src[p->pos];
    if (c == ' ' || c == '\t' || c == '\r' || c == '\n') p->pos++;
    else break;
  }
}

static AioJsonErr setErr(Parser *p, AioJsonErr err) {
  if (p->err == AIOJSON_OK) {
    p->err = err;
    p->errOffset = p->pos;
  }
  return p->err;
}

static int hexVal(unsigned char c) {
  if (c >= '0' && c <= '9') return c - '0';
  if (c >= 'a' && c <= 'f') return c - 'a' + 10;
  if (c >= 'A' && c <= 'F') return c - 'A' + 10;
  return -1;
}

static int parseHex4(Parser *p, uint32_t *out) {
  uint32_t v = 0;
  if (p->pos + 4 > p->len) return 0;
  for (int i = 0; i < 4; i++) {
    int h = hexVal((unsigned char)p->src[p->pos + (size_t)i]);
    if (h < 0) return 0;
    v = (v << 4) | (uint32_t)h;
  }
  p->pos += 4;
  *out = v;
  return 1;
}

static int utf8ValidateCodepoint(const uint8_t *s, size_t rem, size_t *charBytes) {
  uint32_t cp;
  if (!rem) return 0;
  if (s[0] < 0x80) { *charBytes = 1; return 1; }
  if ((s[0] & 0xE0) == 0xC0) {
    if (rem < 2 || (s[1] & 0xC0) != 0x80) return 0;
    cp = ((uint32_t)(s[0] & 0x1F) << 6) | (uint32_t)(s[1] & 0x3F);
    if (cp < 0x80) return 0;
    *charBytes = 2;
    return 1;
  }
  if ((s[0] & 0xF0) == 0xE0) {
    if (rem < 3 || (s[1] & 0xC0) != 0x80 || (s[2] & 0xC0) != 0x80) return 0;
    cp = ((uint32_t)(s[0] & 0x0F) << 12) | ((uint32_t)(s[1] & 0x3F) << 6) | (uint32_t)(s[2] & 0x3F);
    if (cp < 0x800 || (cp >= 0xD800 && cp <= 0xDFFF)) return 0;
    *charBytes = 3;
    return 1;
  }
  if ((s[0] & 0xF8) == 0xF0) {
    if (rem < 4 || (s[1] & 0xC0) != 0x80 || (s[2] & 0xC0) != 0x80 || (s[3] & 0xC0) != 0x80) return 0;
    cp = ((uint32_t)(s[0] & 0x07) << 18) | ((uint32_t)(s[1] & 0x3F) << 12) |
         ((uint32_t)(s[2] & 0x3F) << 6) | (uint32_t)(s[3] & 0x3F);
    if (cp < 0x10000 || cp > 0x10FFFF) return 0;
    *charBytes = 4;
    return 1;
  }
  return 0;
}

static size_t appendUtf8(char *dst, uint32_t cp) {
  if (cp <= 0x7F) {
    dst[0] = (char)cp;
    return 1;
  }
  if (cp <= 0x7FF) {
    dst[0] = (char)(0xC0 | (cp >> 6));
    dst[1] = (char)(0x80 | (cp & 0x3F));
    return 2;
  }
  if (cp <= 0xFFFF) {
    dst[0] = (char)(0xE0 | (cp >> 12));
    dst[1] = (char)(0x80 | ((cp >> 6) & 0x3F));
    dst[2] = (char)(0x80 | (cp & 0x3F));
    return 3;
  }
  dst[0] = (char)(0xF0 | (cp >> 18));
  dst[1] = (char)(0x80 | ((cp >> 12) & 0x3F));
  dst[2] = (char)(0x80 | ((cp >> 6) & 0x3F));
  dst[3] = (char)(0x80 | (cp & 0x3F));
  return 4;
}

// Parse JSON string literal at p->pos, writing UTF-8 unescaped copy into arena.
static int parseString(Parser *p, const char **outText, size_t *outLen,
                       size_t *outStart, size_t *outEnd) {
  size_t rawStart, rawEnd, scan, outCap = 0;
  char *buf;
  size_t w = 0;
  if (p->pos >= p->len || p->src[p->pos] != '"') {
    setErr(p, AIOJSON_ERR_SYNTAX);
    return 0;
  }
  rawStart = p->pos;
  p->pos++;
  scan = p->pos;
  while (scan < p->len) {
    unsigned char c = (unsigned char)p->src[scan];
    if (c == '"') break;
    if (c < 0x20) { p->pos = scan; setErr(p, AIOJSON_ERR_SYNTAX); return 0; }
    if (c == '\\') {
      if (scan + 1 >= p->len) { p->pos = scan; setErr(p, AIOJSON_ERR_SYNTAX); return 0; }
      unsigned char esc = (unsigned char)p->src[scan + 1];
      scan += 2;
      if (esc == 'u') {
        if (scan + 4 > p->len) { p->pos = scan; setErr(p, AIOJSON_ERR_SYNTAX); return 0; }
        scan += 4;
        outCap += 4;
      } else outCap += 1;
    } else if (c >= 0x80) {
      size_t cb = 0;
      if (!utf8ValidateCodepoint((const uint8_t *)(p->src + scan), p->len - scan, &cb)) {
        p->pos = scan;
        setErr(p, AIOJSON_ERR_UTF8);
        return 0;
      }
      scan += cb;
      outCap += cb;
    } else {
      scan++;
      outCap++;
    }
  }
  if (scan >= p->len || p->src[scan] != '"') {
    p->pos = scan;
    setErr(p, AIOJSON_ERR_SYNTAX);
    return 0;
  }
  rawEnd = scan + 1;
  buf = aiojson_arena_alloc(p->arena, outCap + 1, 1);
  if (!buf) { setErr(p, AIOJSON_ERR_LIMIT); return 0; }

  while (p->pos < scan) {
    unsigned char c = (unsigned char)p->src[p->pos];
    if (c == '\\') {
      char esc;
      p->pos++;
      if (p->pos >= scan) { setErr(p, AIOJSON_ERR_SYNTAX); return 0; }
      esc = p->src[p->pos++];
      switch (esc) {
        case '"':  buf[w++] = '"';  break;
        case '\\': buf[w++] = '\\'; break;
        case '/':  buf[w++] = '/';  break;
        case 'b':  buf[w++] = '\b'; break;
        case 'f':  buf[w++] = '\f'; break;
        case 'n':  buf[w++] = '\n'; break;
        case 'r':  buf[w++] = '\r'; break;
        case 't':  buf[w++] = '\t'; break;
        case 'u': {
          uint32_t hi = 0;
          if (!parseHex4(p, &hi)) { setErr(p, AIOJSON_ERR_SYNTAX); return 0; }
          if (hi >= 0xD800 && hi <= 0xDBFF) {
            uint32_t lo = 0;
            if (p->pos + 6 > scan || p->src[p->pos] != '\\' || p->src[p->pos + 1] != 'u') {
              setErr(p, AIOJSON_ERR_UTF8);
              return 0;
            }
            p->pos += 2;
            if (!parseHex4(p, &lo) || lo < 0xDC00 || lo > 0xDFFF) {
              setErr(p, AIOJSON_ERR_UTF8);
              return 0;
            }
            uint32_t cp = 0x10000u + (((hi - 0xD800u) << 10) | (lo - 0xDC00u));
            w += appendUtf8(buf + w, cp);
          } else if (hi >= 0xDC00 && hi <= 0xDFFF) {
            setErr(p, AIOJSON_ERR_UTF8);
            return 0;
          } else {
            w += appendUtf8(buf + w, hi);
          }
          break;
        }
        default:
          setErr(p, AIOJSON_ERR_SYNTAX);
          return 0;
      }
    } else {
      buf[w++] = (char)c;
      p->pos++;
    }
  }
  buf[w] = 0;
  p->pos = rawEnd;
  if (outText) *outText = buf;
  if (outLen) *outLen = w;
  if (outStart) *outStart = rawStart;
  if (outEnd) *outEnd = rawEnd;
  return 1;
}

static int parseNumber(Parser *p, AioJsonNode *node) {
  size_t start = p->pos;
  if (p->pos < p->len && p->src[p->pos] == '-') p->pos++;
  if (p->pos >= p->len) { setErr(p, AIOJSON_ERR_SYNTAX); return 0; }
  if (p->src[p->pos] == '0') {
    p->pos++;
  } else if (p->src[p->pos] >= '1' && p->src[p->pos] <= '9') {
    while (p->pos < p->len && isdigit((unsigned char)p->src[p->pos])) p->pos++;
  } else {
    setErr(p, AIOJSON_ERR_SYNTAX);
    return 0;
  }
  if (p->pos < p->len && p->src[p->pos] == '.') {
    p->pos++;
    if (p->pos >= p->len || !isdigit((unsigned char)p->src[p->pos])) {
      setErr(p, AIOJSON_ERR_SYNTAX);
      return 0;
    }
    while (p->pos < p->len && isdigit((unsigned char)p->src[p->pos])) p->pos++;
  }
  if (p->pos < p->len && (p->src[p->pos] == 'e' || p->src[p->pos] == 'E')) {
    p->pos++;
    if (p->pos < p->len && (p->src[p->pos] == '+' || p->src[p->pos] == '-')) p->pos++;
    if (p->pos >= p->len || !isdigit((unsigned char)p->src[p->pos])) {
      setErr(p, AIOJSON_ERR_SYNTAX);
      return 0;
    }
    while (p->pos < p->len && isdigit((unsigned char)p->src[p->pos])) p->pos++;
  }
  node->type = AIOJSON_NUMBER;
  node->start = start;
  node->end = p->pos;
  return 1;
}

static AioJsonNode *parseValue(Parser *p, int depth);

static int keyExists(const AioJsonNode *obj, const char *key, size_t keyLen) {
  for (const AioJsonMember *m = obj->u.obj.first; m; m = m->next) {
    if (m->keyLen == keyLen && (keyLen == 0 || memcmp(m->key, key, keyLen) == 0)) return 1;
  }
  return 0;
}

static AioJsonNode *parseObject(Parser *p, int depth) {
  AioJsonNode *node = aiojson_arena_alloc(p->arena, sizeof *node, _Alignof(AioJsonNode));
  if (!node) { setErr(p, AIOJSON_ERR_LIMIT); return NULL; }
  node->type = AIOJSON_OBJECT;
  node->start = p->pos++;
  skipWs(p);
  if (p->pos < p->len && p->src[p->pos] == '}') {
    p->pos++;
    node->end = p->pos;
    return node;
  }
  for (;;) {
    AioJsonMember *m = aiojson_arena_alloc(p->arena, sizeof *m, _Alignof(AioJsonMember));
    if (!m) { setErr(p, AIOJSON_ERR_LIMIT); return NULL; }
    skipWs(p);
    if (!parseString(p, &m->key, &m->keyLen, &m->keyStart, &m->keyEnd)) return NULL;
    if (keyExists(node, m->key, m->keyLen)) {
      p->pos = m->keyStart;
      setErr(p, AIOJSON_ERR_DUP_KEY);
      return NULL;
    }
    skipWs(p);
    if (p->pos >= p->len || p->src[p->pos] != ':') {
      setErr(p, AIOJSON_ERR_SYNTAX);
      return NULL;
    }
    p->pos++;
    m->val = parseValue(p, depth + 1);
    if (!m->val) return NULL;
    if (!node->u.obj.first) node->u.obj.first = m;
    else node->u.obj.last->next = m;
    node->u.obj.last = m;
    node->u.obj.count++;
    skipWs(p);
    if (p->pos < p->len && p->src[p->pos] == ',') { p->pos++; continue; }
    if (p->pos < p->len && p->src[p->pos] == '}') { p->pos++; break; }
    setErr(p, AIOJSON_ERR_SYNTAX);
    return NULL;
  }
  node->end = p->pos;
  return node;
}

static AioJsonNode *parseArray(Parser *p, int depth) {
  AioJsonNode *node = aiojson_arena_alloc(p->arena, sizeof *node, _Alignof(AioJsonNode));
  if (!node) { setErr(p, AIOJSON_ERR_LIMIT); return NULL; }
  node->type = AIOJSON_ARRAY;
  node->start = p->pos++;
  skipWs(p);
  if (p->pos < p->len && p->src[p->pos] == ']') {
    p->pos++;
    node->end = p->pos;
    return node;
  }
  for (;;) {
    AioJsonElem *el = aiojson_arena_alloc(p->arena, sizeof *el, _Alignof(AioJsonElem));
    if (!el) { setErr(p, AIOJSON_ERR_LIMIT); return NULL; }
    el->val = parseValue(p, depth + 1);
    if (!el->val) return NULL;
    if (!node->u.arr.first) node->u.arr.first = el;
    else node->u.arr.last->next = el;
    node->u.arr.last = el;
    node->u.arr.count++;
    skipWs(p);
    if (p->pos < p->len && p->src[p->pos] == ',') { p->pos++; continue; }
    if (p->pos < p->len && p->src[p->pos] == ']') { p->pos++; break; }
    setErr(p, AIOJSON_ERR_SYNTAX);
    return NULL;
  }
  node->end = p->pos;
  return node;
}

static AioJsonNode *parseValue(Parser *p, int depth) {
  AioJsonNode *node;
  if (depth >= AIOJSON_MAX_DEPTH) { setErr(p, AIOJSON_ERR_DEPTH); return NULL; }
  skipWs(p);
  if (p->pos >= p->len) { setErr(p, AIOJSON_ERR_SYNTAX); return NULL; }
  char c = p->src[p->pos];
  if (c == '{') return parseObject(p, depth);
  if (c == '[') return parseArray(p, depth);
  node = aiojson_arena_alloc(p->arena, sizeof *node, _Alignof(AioJsonNode));
  if (!node) { setErr(p, AIOJSON_ERR_LIMIT); return NULL; }
  if (c == '"') {
    node->type = AIOJSON_STRING;
    if (!parseString(p, &node->u.str.text, &node->u.str.len, &node->start, &node->end)) return NULL;
    return node;
  }
  if (c == 't' && p->pos + 4 <= p->len && !memcmp(p->src + p->pos, "true", 4)) {
    node->type = AIOJSON_BOOL; node->u.boolVal = 1;
    node->start = p->pos; p->pos += 4; node->end = p->pos;
    return node;
  }
  if (c == 'f' && p->pos + 5 <= p->len && !memcmp(p->src + p->pos, "false", 5)) {
    node->type = AIOJSON_BOOL; node->u.boolVal = 0;
    node->start = p->pos; p->pos += 5; node->end = p->pos;
    return node;
  }
  if (c == 'n' && p->pos + 4 <= p->len && !memcmp(p->src + p->pos, "null", 4)) {
    node->type = AIOJSON_NULL;
    node->start = p->pos; p->pos += 4; node->end = p->pos;
    return node;
  }
  if (c == '-' || isdigit((unsigned char)c)) {
    if (!parseNumber(p, node)) return NULL;
    return node;
  }
  setErr(p, AIOJSON_ERR_SYNTAX);
  return NULL;
}

AioJsonErr aiojson_parse(AioJsonArena *arena, const char *json, size_t len, AioJsonDoc *out) {
  Parser p;
  if (!arena || !json || !out) return AIOJSON_ERR_ARG;
  memset(out, 0, sizeof *out);
  out->arena = arena;
  out->src = json;
  out->len = len;
  memset(&p, 0, sizeof p);
  p.arena = arena;
  p.src = json;
  p.len = len;
  out->root = parseValue(&p, 0);
  if (!out->root) {
    out->err = p.err ? p.err : AIOJSON_ERR_SYNTAX;
    out->errOffset = p.errOffset;
    return out->err;
  }
  skipWs(&p);
  if (p.pos != p.len) {
    out->err = AIOJSON_ERR_SYNTAX;
    out->errOffset = p.pos;
    out->root = NULL;
    return out->err;
  }
  out->err = AIOJSON_OK;
  return AIOJSON_OK;
}

AioJsonErr aiojson_parse_user_raw(AioJsonArena *arena, const char *envelope, size_t len,
                                  AioJsonDoc *outDoc, int *outHasParentConfig,
                                  int *outHasVariants, char *outVariantSummary, size_t nSummary) {
  AioJsonDoc env;
  const AioJsonNode *succ, *data, *ud, *parent, *variants;
  int succVal = 0;
  size_t rawLen;
  char *copy;
  AioJsonErr err;
  if (outHasParentConfig) *outHasParentConfig = 0;
  if (outHasVariants) *outHasVariants = 0;
  if (outVariantSummary && nSummary) outVariantSummary[0] = 0;
  if (!arena || !envelope || !outDoc) return AIOJSON_ERR_ARG;
  err = aiojson_parse(arena, envelope, len, &env);
  if (err != AIOJSON_OK) return err;
  if (!env.root || env.root->type != AIOJSON_OBJECT) return AIOJSON_ERR_SHAPE;
  succ = aiojson_obj_get(env.root, "success");
  if (succ && (!aiojson_node_bool(succ, &succVal) || !succVal)) return AIOJSON_ERR_SHAPE;
  data = aiojson_obj_get(env.root, "data");
  if (!data || data->type != AIOJSON_OBJECT) return AIOJSON_ERR_SHAPE;
  ud = aiojson_obj_get(data, "userData");
  if (!ud || ud->type != AIOJSON_OBJECT) return AIOJSON_ERR_SHAPE;
  rawLen = ud->end - ud->start;
  copy = aiojson_arena_strndup(arena, envelope + ud->start, rawLen);
  if (!copy) return AIOJSON_ERR_LIMIT;
  err = aiojson_parse(arena, copy, rawLen, outDoc);
  if (err != AIOJSON_OK || !outDoc->root || outDoc->root->type != AIOJSON_OBJECT) {
    return err != AIOJSON_OK ? err : AIOJSON_ERR_SHAPE;
  }
  parent = aiojson_obj_get(outDoc->root, "parentConfig");
  if (parent && parent->type != AIOJSON_NULL && outHasParentConfig) *outHasParentConfig = 1;
  variants = aiojson_obj_get(outDoc->root, "variants");
  if (variants && variants->type == AIOJSON_ARRAY && variants->u.arr.count > 0) {
    if (outHasVariants) *outHasVariants = 1;
    if (outVariantSummary && nSummary) {
      size_t enabled = 0;
      for (const AioJsonElem *e = variants->u.arr.first; e; e = e->next) {
        int en = 0;
        if (e->val && e->val->type == AIOJSON_OBJECT) {
          const AioJsonNode *enNode = aiojson_obj_get(e->val, "enabled");
          if (aiojson_node_bool(enNode, &en) && en) enabled++;
        }
      }
      snprintf(outVariantSummary, nSummary, "%zu/%zu", enabled, variants->u.arr.count);
    }
  }
  return AIOJSON_OK;
}

const AioJsonNode *aiojson_obj_get(const AioJsonNode *obj, const char *key) {
  size_t klen;
  if (!obj || obj->type != AIOJSON_OBJECT || !key) return NULL;
  klen = strlen(key);
  for (const AioJsonMember *m = obj->u.obj.first; m; m = m->next) {
    if (m->keyLen == klen && (klen == 0 || memcmp(m->key, key, klen) == 0)) return m->val;
  }
  return NULL;
}

const AioJsonNode *aiojson_arr_get(const AioJsonNode *arr, size_t idx) {
  size_t i = 0;
  if (!arr || arr->type != AIOJSON_ARRAY || idx >= arr->u.arr.count) return NULL;
  for (const AioJsonElem *e = arr->u.arr.first; e; e = e->next, i++) {
    if (i == idx) return e->val;
  }
  return NULL;
}

static int parseArrIndex(const char *seg, size_t *outIdx) {
  char *endPtr = NULL;
  unsigned long idx;
  if (!seg || !isdigit((unsigned char)seg[0])) return 0;
  idx = strtoul(seg, &endPtr, 10);
  if (!endPtr || *endPtr) return 0;
  *outIdx = (size_t)idx;
  return 1;
}

const AioJsonNode *aiojson_path(const AioJsonNode *root, const char *dotPath) {
  const AioJsonNode *cur = root;
  const char *p = dotPath;
  char seg[128];
  if (!cur || !dotPath || !*dotPath) return cur;
  while (*p && cur) {
    const char *dot = strchr(p, '.');
    size_t len = dot ? (size_t)(dot - p) : strlen(p);
    if (!len || len >= sizeof seg) return NULL;
    memcpy(seg, p, len);
    seg[len] = 0;
    if (cur->type == AIOJSON_OBJECT) {
      cur = aiojson_obj_get(cur, seg);
    } else if (cur->type == AIOJSON_ARRAY) {
      size_t idx = 0;
      if (!parseArrIndex(seg, &idx)) return NULL;
      cur = aiojson_arr_get(cur, idx);
    } else {
      return NULL;
    }
    if (!dot) break;
    p = dot + 1;
  }
  return cur;
}

int aiojson_node_raw(const AioJsonDoc *doc, const AioJsonNode *node, const char **outPtr, size_t *outLen) {
  if (!doc || !doc->src || !node || node->end < node->start || node->end > doc->len) return 0;
  if (outPtr) *outPtr = doc->src + node->start;
  if (outLen) *outLen = node->end - node->start;
  return 1;
}

int aiojson_node_int64(const AioJsonDoc *doc, const AioJsonNode *node, int64_t *out) {
  const char *s;
  size_t len, i = 0;
  int neg = 0;
  uint64_t acc = 0, limit;
  if (!node || node->type != AIOJSON_NUMBER || !aiojson_node_raw(doc, node, &s, &len) || !len) return 0;
  if (s[i] == '-') { neg = 1; i++; }
  if (i >= len) return 0;
  limit = neg ? (uint64_t)INT64_MAX + 1u : (uint64_t)INT64_MAX;
  for (; i < len; i++) {
    if (!isdigit((unsigned char)s[i])) return 0;
    uint64_t d = (uint64_t)(s[i] - '0');
    if (acc > (limit - d) / 10u) return 0;
    acc = acc * 10u + d;
  }
  if (out) *out = neg ? (acc == (uint64_t)INT64_MAX + 1u ? INT64_MIN : -(int64_t)acc) : (int64_t)acc;
  return 1;
}

int aiojson_node_bool(const AioJsonNode *node, int *out) {
  if (!node || node->type != AIOJSON_BOOL) return 0;
  if (out) *out = node->u.boolVal;
  return 1;
}

int aiojson_node_str(const AioJsonNode *node, char *dst, size_t cap) {
  size_t n;
  if (!node || node->type != AIOJSON_STRING || !dst || !cap) return 0;
  n = node->u.str.len < cap - 1 ? node->u.str.len : cap - 1;
  if (n) memcpy(dst, node->u.str.text, n);
  dst[n] = 0;
  return node->u.str.len < cap;
}

void aiojson_patch_init(AioJsonPatchList *list) {
  if (list) memset(list, 0, sizeof *list);
}

void aiojson_patch_free(AioJsonPatchList *list) {
  if (!list) return;
  free(list->items);
  memset(list, 0, sizeof *list);
}

int aiojson_patch_splice(AioJsonPatchList *list, size_t start, size_t end,
                         const char *repl, size_t replLen) {
  if (!list || end < start || (!repl && replLen)) return 0;
  if (list->count == list->cap) {
    size_t next = list->cap ? list->cap * 2 : 16;
    AioJsonSplice *arr = realloc(list->items, next * sizeof *arr);
    if (!arr) return 0;
    list->items = arr;
    list->cap = next;
  }
  list->items[list->count++] = (AioJsonSplice){
    .start = start, .end = end, .repl = repl ? repl : "", .replLen = replLen
  };
  return 1;
}

static const AioJsonMember *findMemberPrev(const AioJsonNode *obj, const char *key,
                                           const AioJsonMember **outPrev) {
  size_t klen = strlen(key);
  const AioJsonMember *prev = NULL;
  for (const AioJsonMember *m = obj->u.obj.first; m; prev = m, m = m->next) {
    if (m->keyLen == klen && (klen == 0 || memcmp(m->key, key, klen) == 0)) {
      if (outPrev) *outPrev = prev;
      return m;
    }
  }
  if (outPrev) *outPrev = NULL;
  return NULL;
}

static int detectIndent(const char *src, size_t openPos, size_t firstChildPos,
                        char *indentBuf, size_t cap) {
  size_t nl = 0, i;
  for (i = openPos; i < firstChildPos; i++) if (src[i] == '\n') nl = i + 1;
  if (!nl) return 0;
  size_t len = 0;
  for (i = nl; i < firstChildPos && (src[i] == ' ' || src[i] == '\t') && len + 1 < cap; i++) {
    indentBuf[len++] = src[i];
  }
  indentBuf[len] = 0;
  return 1;
}

int aiojson_encode_string(AioJsonArena *arena, const char *str, char **outLiteral) {
  size_t need = 3;
  char *out;
  size_t w = 0;
  if (!arena || !str || !outLiteral) return 0;
  for (const unsigned char *p = (const unsigned char *)str; *p; p++) {
    if (*p == '"' || *p == '\\' || *p == '\b' || *p == '\f' ||
        *p == '\n' || *p == '\r' || *p == '\t') need += 2;
    else if (*p < 0x20) need += 6;
    else need += 1;
  }
  out = aiojson_arena_alloc(arena, need, 1);
  if (!out) return 0;
  out[w++] = '"';
  for (const unsigned char *p = (const unsigned char *)str; *p; p++) {
    switch (*p) {
      case '"':  out[w++] = '\\'; out[w++] = '"';  break;
      case '\\': out[w++] = '\\'; out[w++] = '\\'; break;
      case '\b': out[w++] = '\\'; out[w++] = 'b';  break;
      case '\f': out[w++] = '\\'; out[w++] = 'f';  break;
      case '\n': out[w++] = '\\'; out[w++] = 'n';  break;
      case '\r': out[w++] = '\\'; out[w++] = 'r';  break;
      case '\t': out[w++] = '\\'; out[w++] = 't';  break;
      default:
        if (*p < 0x20) {
          snprintf(out + w, 7, "\\u%04x", (unsigned)*p);
          w += 6;
        } else {
          out[w++] = (char)*p;
        }
        break;
    }
  }
  out[w++] = '"';
  out[w] = 0;
  *outLiteral = out;
  return 1;
}

int aiojson_patch_replace(const AioJsonNode *node, const char *rawJson, AioJsonPatchList *list) {
  if (!node || !rawJson || !list) return 0;
  return aiojson_patch_splice(list, node->start, node->end, rawJson, strlen(rawJson));
}

int aiojson_patch_set_key(const AioJsonDoc *doc, const AioJsonNode *obj,
                          const char *key, const char *rawJson, AioJsonPatchList *list) {
  const AioJsonMember *m;
  char *keyLit = NULL, *ins;
  size_t rawLen, keyLitLen, insCap;
  char indent[32] = "";
  int multiline = 0;
  if (!doc || !doc->arena || !obj || obj->type != AIOJSON_OBJECT || !key || !rawJson || !list) return 0;
  m = findMemberPrev(obj, key, NULL);
  if (m) return aiojson_patch_replace(m->val, rawJson, list);
  if (!aiojson_encode_string(doc->arena, key, &keyLit)) return 0;
  keyLitLen = strlen(keyLit);
  rawLen = strlen(rawJson);
  if (obj->u.obj.first) {
    multiline = detectIndent(doc->src, obj->start, obj->u.obj.first->keyStart, indent, sizeof indent);
  }
  insCap = keyLitLen + rawLen + 64;
  ins = aiojson_arena_alloc(doc->arena, insCap, 1);
  if (!ins) return 0;
  if (!obj->u.obj.count) {
    snprintf(ins, insCap, "%s:%s", keyLit, rawJson);
    return aiojson_patch_splice(list, obj->start + 1, obj->end - 1, ins, strlen(ins));
  }
  if (multiline) {
    snprintf(ins, insCap, ",\n%s%s: %s", indent, keyLit, rawJson);
  } else {
    snprintf(ins, insCap, ",%s:%s", keyLit, rawJson);
  }
  return aiojson_patch_splice(list, obj->u.obj.last->val->end, obj->u.obj.last->val->end, ins, strlen(ins));
}

int aiojson_patch_delete_key(const AioJsonNode *obj, const char *key, AioJsonPatchList *list) {
  const AioJsonMember *prev = NULL, *m;
  if (!obj || obj->type != AIOJSON_OBJECT || !key || !list) return 0;
  m = findMemberPrev(obj, key, &prev);
  if (!m) return 0;
  if (obj->u.obj.count == 1) {
    return aiojson_patch_splice(list, obj->start + 1, obj->end - 1, "", 0);
  }
  if (!prev) {
    return aiojson_patch_splice(list, m->keyStart, m->next->keyStart, "", 0);
  }
  return aiojson_patch_splice(list, prev->val->end, m->val->end, "", 0);
}

int aiojson_patch_array_replace(const AioJsonNode *arr, size_t idx,
                                const char *rawJson, AioJsonPatchList *list) {
  const AioJsonNode *el = aiojson_arr_get(arr, idx);
  return el ? aiojson_patch_replace(el, rawJson, list) : 0;
}

int aiojson_patch_array_insert(const AioJsonDoc *doc, const AioJsonNode *arr, size_t idx,
                               const char *rawJson, AioJsonPatchList *list) {
  size_t rawLen;
  char *ins;
  char indent[32] = "";
  int multiline = 0;
  if (!doc || !doc->arena || !arr || arr->type != AIOJSON_ARRAY || !rawJson || !list) return 0;
  if (idx > arr->u.arr.count) return 0;
  rawLen = strlen(rawJson);
  if (!arr->u.arr.count) {
    return aiojson_patch_splice(list, arr->start + 1, arr->end - 1, rawJson, rawLen);
  }
  multiline = detectIndent(doc->src, arr->start, arr->u.arr.first->val->start, indent, sizeof indent);
  ins = aiojson_arena_alloc(doc->arena, rawLen + 64, 1);
  if (!ins) return 0;
  if (idx == arr->u.arr.count) {
    if (multiline) snprintf(ins, rawLen + 64, ",\n%s%s", indent, rawJson);
    else snprintf(ins, rawLen + 64, ",%s", rawJson);
    return aiojson_patch_splice(list, arr->u.arr.last->val->end, arr->u.arr.last->val->end, ins, strlen(ins));
  }
  const AioJsonNode *target = aiojson_arr_get(arr, idx);
  if (!target) return 0;
  if (multiline) snprintf(ins, rawLen + 64, "%s,\n%s", rawJson, indent);
  else snprintf(ins, rawLen + 64, "%s,", rawJson);
  return aiojson_patch_splice(list, target->start, target->start, ins, strlen(ins));
}

int aiojson_patch_array_remove(const AioJsonNode *arr, size_t idx, AioJsonPatchList *list) {
  const AioJsonElem *prev = NULL, *cur;
  size_t i = 0;
  if (!arr || arr->type != AIOJSON_ARRAY || idx >= arr->u.arr.count || !list) return 0;
  if (arr->u.arr.count == 1) {
    return aiojson_patch_splice(list, arr->start + 1, arr->end - 1, "", 0);
  }
  for (cur = arr->u.arr.first; cur && i < idx; prev = cur, cur = cur->next, i++) {}
  if (!cur) return 0;
  if (!prev) {
    return aiojson_patch_splice(list, cur->val->start, cur->next->val->start, "", 0);
  }
  return aiojson_patch_splice(list, prev->val->end, cur->val->end, "", 0);
}

int aiojson_patch_array_reorder(const AioJsonDoc *doc, const AioJsonNode *arr,
                                const size_t *order, size_t count, AioJsonPatchList *list) {
  const AioJsonNode **nodes;
  uint8_t *seen;
  if (!doc || !doc->arena || !arr || arr->type != AIOJSON_ARRAY || !order || !list) return 0;
  if (count != arr->u.arr.count) return 0;
  if (count <= 1) return 1;
  nodes = aiojson_arena_alloc(doc->arena, count * sizeof *nodes, _Alignof(AioJsonNode *));
  seen = aiojson_arena_alloc(doc->arena, count, 1);
  if (!nodes || !seen) return 0;
  size_t i = 0;
  for (const AioJsonElem *e = arr->u.arr.first; e; e = e->next) nodes[i++] = e->val;
  for (i = 0; i < count; i++) {
    if (order[i] >= count || seen[order[i]]) return 0;
    seen[order[i]] = 1;
  }
  for (i = 0; i < count; i++) {
    const AioJsonNode *dstSlot = nodes[i];
    const AioJsonNode *srcItem = nodes[order[i]];
    if (dstSlot == srcItem) continue;
    size_t srcLen = srcItem->end - srcItem->start;
    char *copy = aiojson_arena_strndup(doc->arena, doc->src + srcItem->start, srcLen);
    if (!copy) return 0;
    if (!aiojson_patch_splice(list, dstSlot->start, dstSlot->end, copy, srcLen)) return 0;
  }
  return 1;
}

static int cmpSplice(const void *a, const void *b) {
  const AioJsonSplice *sa = a, *sb = b;
  if (sa->start < sb->start) return -1;
  if (sa->start > sb->start) return 1;
  if (sa->end < sb->end) return -1;
  if (sa->end > sb->end) return 1;
  return 0;
}

AioJsonErr aiojson_apply(AioJsonArena *arena, const AioJsonDoc *doc,
                         const AioJsonPatchList *list, char **outText, size_t *outLen) {
  AioJsonSplice *sorted = NULL;
  size_t totalLen, cursor = 0, w = 0;
  char *out;
  AioJsonDoc check;
  AioJsonErr err;
  if (!arena || !doc || !doc->src || !list || !outText) return AIOJSON_ERR_ARG;
  if (!list->count) {
    char *dup = aiojson_arena_strndup(arena, doc->src, doc->len);
    if (!dup) return AIOJSON_ERR_LIMIT;
    *outText = dup;
    if (outLen) *outLen = doc->len;
    return AIOJSON_OK;
  }
  sorted = aiojson_arena_alloc(arena, list->count * sizeof *sorted, _Alignof(AioJsonSplice));
  if (!sorted) return AIOJSON_ERR_LIMIT;
  memcpy(sorted, list->items, list->count * sizeof *sorted);
  qsort(sorted, list->count, sizeof *sorted, cmpSplice);

  totalLen = doc->len;
  for (size_t i = 0; i < list->count; i++) {
    if (sorted[i].end > doc->len || sorted[i].start > sorted[i].end) return AIOJSON_ERR_PATCH;
    if (i > 0 && sorted[i].start < sorted[i - 1].end) return AIOJSON_ERR_PATCH;
    if (sorted[i].start == sorted[i].end && i > 0 &&
        sorted[i - 1].start == sorted[i - 1].end &&
        sorted[i].start == sorted[i - 1].start) return AIOJSON_ERR_PATCH;
    size_t span = sorted[i].end - sorted[i].start;
    if (totalLen < span) return AIOJSON_ERR_PATCH;
    totalLen -= span;
    if (sorted[i].replLen > arena->cap - totalLen) return AIOJSON_ERR_LIMIT;
    totalLen += sorted[i].replLen;
  }
  out = aiojson_arena_alloc(arena, totalLen + 1, 1);
  if (!out) return AIOJSON_ERR_LIMIT;
  for (size_t i = 0; i < list->count; i++) {
    size_t keep = sorted[i].start - cursor;
    if (keep) memcpy(out + w, doc->src + cursor, keep);
    w += keep;
    if (sorted[i].replLen) memcpy(out + w, sorted[i].repl, sorted[i].replLen);
    w += sorted[i].replLen;
    cursor = sorted[i].end;
  }
  if (doc->len > cursor) {
    size_t tail = doc->len - cursor;
    memcpy(out + w, doc->src + cursor, tail);
    w += tail;
  }
  out[w] = 0;

  err = aiojson_parse(arena, out, w, &check);
  if (err != AIOJSON_OK) return err;
  *outText = out;
  if (outLen) *outLen = w;
  return AIOJSON_OK;
}

AioJsonErr aiojson_set_path_raw(AioJsonArena *arena, const char *srcJson, size_t srcLen,
                                const char *dotPath, const char *rawValue,
                                char **outJson, size_t *outLen) {
  AioJsonDoc doc;
  AioJsonErr err;
  char *curText;
  size_t curLen;
  const char *p = dotPath;
  char segs[8][128];
  size_t nSegs = 0;
  if (!arena || !srcJson || !dotPath || !*dotPath || !outJson) return AIOJSON_ERR_ARG;

  while (*p) {
    const char *dot = strchr(p, '.');
    size_t len = dot ? (size_t)(dot - p) : strlen(p);
    if (!len || len >= sizeof segs[0] || nSegs >= 8) return AIOJSON_ERR_ARG;
    memcpy(segs[nSegs], p, len);
    segs[nSegs++][len] = 0;
    if (!dot) break;
    p = dot + 1;
  }
  if (rawValue) {
    AioJsonDoc valCheck;
    if (aiojson_parse(arena, rawValue, strlen(rawValue), &valCheck) != AIOJSON_OK) {
      return AIOJSON_ERR_SYNTAX;
    }
  }
  curText = aiojson_arena_strndup(arena, srcJson, srcLen);
  if (!curText) return AIOJSON_ERR_LIMIT;
  curLen = srcLen;
  err = aiojson_parse(arena, curText, curLen, &doc);
  if (err != AIOJSON_OK || !doc.root || doc.root->type != AIOJSON_OBJECT) {
    return err != AIOJSON_OK ? err : AIOJSON_ERR_SHAPE;
  }

  if (!rawValue) {
    const AioJsonNode *cur = doc.root;
    for (size_t i = 0; i + 1 < nSegs; i++) {
      if (cur->type != AIOJSON_OBJECT && cur->type != AIOJSON_ARRAY) return AIOJSON_ERR_SHAPE;
      size_t idx = 0;
      if (cur->type == AIOJSON_ARRAY && !parseArrIndex(segs[i], &idx)) return AIOJSON_ERR_SHAPE;
      cur = aiojson_path(cur, segs[i]);
      if (!cur) { *outJson = curText; if (outLen) *outLen = curLen; return AIOJSON_OK; }
    }
    AioJsonPatchList patches;
    aiojson_patch_init(&patches);
    int ok = 0;
    if (cur->type == AIOJSON_OBJECT) {
      if (!aiojson_obj_get(cur, segs[nSegs - 1])) {
        aiojson_patch_free(&patches);
        *outJson = curText;
        if (outLen) *outLen = curLen;
        return AIOJSON_OK;
      }
      ok = aiojson_patch_delete_key(cur, segs[nSegs - 1], &patches);
    } else if (cur->type == AIOJSON_ARRAY) {
      size_t idx = 0;
      if (!parseArrIndex(segs[nSegs - 1], &idx)) {
        aiojson_patch_free(&patches);
        return AIOJSON_ERR_SHAPE;
      }
      if (idx >= cur->u.arr.count) {
        aiojson_patch_free(&patches);
        *outJson = curText;
        if (outLen) *outLen = curLen;
        return AIOJSON_OK;
      }
      ok = aiojson_patch_array_remove(cur, idx, &patches);
    } else {
      aiojson_patch_free(&patches);
      return AIOJSON_ERR_SHAPE;
    }
    err = ok ? aiojson_apply(arena, &doc, &patches, &curText, &curLen) : AIOJSON_ERR_PATCH;
    aiojson_patch_free(&patches);
    if (err != AIOJSON_OK) return err;
    *outJson = curText;
    if (outLen) *outLen = curLen;
    return AIOJSON_OK;
  }

  // Create any missing parent objects incrementally so spans remain exact.
  for (size_t i = 0; i < nSegs; i++) {
    const AioJsonNode *cur = doc.root;
    for (size_t j = 0; j < i; j++) {
      if (cur->type != AIOJSON_OBJECT && cur->type != AIOJSON_ARRAY) return AIOJSON_ERR_SHAPE;
      size_t idx = 0;
      if (cur->type == AIOJSON_ARRAY && !parseArrIndex(segs[j], &idx)) return AIOJSON_ERR_SHAPE;
      cur = aiojson_path(cur, segs[j]);
      if (!cur) return AIOJSON_ERR_SHAPE;
    }
    int isLeaf = (i + 1 == nSegs);
    AioJsonPatchList patches;
    aiojson_patch_init(&patches);
    int ok = 0;
    if (cur->type == AIOJSON_OBJECT) {
      const AioJsonNode *existing = aiojson_obj_get(cur, segs[i]);
      if (!isLeaf && existing) {
        aiojson_patch_free(&patches);
        if (existing->type != AIOJSON_OBJECT && existing->type != AIOJSON_ARRAY) return AIOJSON_ERR_SHAPE;
        continue;
      }
      ok = aiojson_patch_set_key(&doc, cur, segs[i], isLeaf ? rawValue : "{}", &patches);
    } else if (cur->type == AIOJSON_ARRAY) {
      size_t idx = 0;
      if (!parseArrIndex(segs[i], &idx)) {
        aiojson_patch_free(&patches);
        return AIOJSON_ERR_SHAPE;
      }
      const AioJsonNode *existing = aiojson_arr_get(cur, idx);
      if (!isLeaf && existing) {
        aiojson_patch_free(&patches);
        if (existing->type != AIOJSON_OBJECT && existing->type != AIOJSON_ARRAY) return AIOJSON_ERR_SHAPE;
        continue;
      }
      if (existing) {
        ok = aiojson_patch_array_replace(cur, idx, isLeaf ? rawValue : "{}", &patches);
      } else if (idx == cur->u.arr.count) {
        ok = aiojson_patch_array_insert(&doc, cur, idx, isLeaf ? rawValue : "{}", &patches);
      } else {
        aiojson_patch_free(&patches);
        return AIOJSON_ERR_SHAPE;
      }
    } else {
      aiojson_patch_free(&patches);
      return AIOJSON_ERR_SHAPE;
    }
    err = ok ? aiojson_apply(arena, &doc, &patches, &curText, &curLen) : AIOJSON_ERR_PATCH;
    aiojson_patch_free(&patches);
    if (err != AIOJSON_OK) return err;
    err = aiojson_parse(arena, curText, curLen, &doc);
    if (err != AIOJSON_OK) return err;
  }
  *outJson = curText;
  if (outLen) *outLen = curLen;
  return AIOJSON_OK;
}

AioJsonErr aiojson_arr_insert_raw(AioJsonArena *arena, const char *srcJson, size_t srcLen,
                                  const char *arrDotPath, size_t idx, const char *rawElemJson,
                                  char **outJson, size_t *outLen) {
  AioJsonDoc doc;
  AioJsonErr err;
  const AioJsonNode *arr;
  if (!arena || !srcJson || !arrDotPath || !rawElemJson || !outJson) return AIOJSON_ERR_ARG;
  err = aiojson_parse(arena, srcJson, srcLen, &doc);
  if (err != AIOJSON_OK || !doc.root) return err != AIOJSON_OK ? err : AIOJSON_ERR_SHAPE;
  arr = aiojson_path(doc.root, arrDotPath);
  if (!arr) {
    char *withArr = NULL;
    size_t withArrLen = 0;
    if (idx != 0) return AIOJSON_ERR_SHAPE;
    err = aiojson_set_path_raw(arena, srcJson, srcLen, arrDotPath, "[]", &withArr, &withArrLen);
    if (err != AIOJSON_OK) return err;
    err = aiojson_parse(arena, withArr, withArrLen, &doc);
    if (err != AIOJSON_OK || !doc.root) return err != AIOJSON_OK ? err : AIOJSON_ERR_SHAPE;
    arr = aiojson_path(doc.root, arrDotPath);
  }
  if (!arr || arr->type != AIOJSON_ARRAY) return AIOJSON_ERR_SHAPE;
  AioJsonPatchList patches;
  aiojson_patch_init(&patches);
  int ok = aiojson_patch_array_insert(&doc, arr, idx, rawElemJson, &patches);
  err = ok ? aiojson_apply(arena, &doc, &patches, outJson, outLen) : AIOJSON_ERR_PATCH;
  aiojson_patch_free(&patches);
  return err;
}

AioJsonErr aiojson_arr_remove_raw(AioJsonArena *arena, const char *srcJson, size_t srcLen,
                                  const char *arrDotPath, size_t idx,
                                  char **outJson, size_t *outLen) {
  AioJsonDoc doc;
  AioJsonErr err;
  const AioJsonNode *arr;
  if (!arena || !srcJson || !arrDotPath || !outJson) return AIOJSON_ERR_ARG;
  err = aiojson_parse(arena, srcJson, srcLen, &doc);
  if (err != AIOJSON_OK || !doc.root) return err != AIOJSON_OK ? err : AIOJSON_ERR_SHAPE;
  arr = aiojson_path(doc.root, arrDotPath);
  if (!arr || arr->type != AIOJSON_ARRAY || idx >= arr->u.arr.count) return AIOJSON_ERR_SHAPE;
  AioJsonPatchList patches;
  aiojson_patch_init(&patches);
  int ok = aiojson_patch_array_remove(arr, idx, &patches);
  err = ok ? aiojson_apply(arena, &doc, &patches, outJson, outLen) : AIOJSON_ERR_PATCH;
  aiojson_patch_free(&patches);
  return err;
}

AioJsonErr aiojson_arr_reorder_raw(AioJsonArena *arena, const char *srcJson, size_t srcLen,
                                   const char *arrDotPath, const size_t *order, size_t count,
                                   char **outJson, size_t *outLen) {
  AioJsonDoc doc;
  AioJsonErr err;
  const AioJsonNode *arr;
  if (!arena || !srcJson || !arrDotPath || !order || !outJson) return AIOJSON_ERR_ARG;
  err = aiojson_parse(arena, srcJson, srcLen, &doc);
  if (err != AIOJSON_OK || !doc.root) return err != AIOJSON_OK ? err : AIOJSON_ERR_SHAPE;
  arr = aiojson_path(doc.root, arrDotPath);
  if (!arr || arr->type != AIOJSON_ARRAY || count != arr->u.arr.count) return AIOJSON_ERR_SHAPE;
  AioJsonPatchList patches;
  aiojson_patch_init(&patches);
  int ok = aiojson_patch_array_reorder(&doc, arr, order, count, &patches);
  err = ok ? aiojson_apply(arena, &doc, &patches, outJson, outLen) : AIOJSON_ERR_PATCH;
  aiojson_patch_free(&patches);
  return err;
}

static int buildUserEnvelope(AioJsonArena *arena, const char *prefix,
                             const char *userDataJson, size_t userDataLen,
                             const char *mid, const char *extraJson, size_t extraLen,
                             char **outBody, size_t *outLen) {
  AioJsonDoc check;
  size_t pLen, mLen, eLen, total;
  char *body;
  if (!arena || !prefix || !userDataJson || !outBody) return 0;
  if (aiojson_parse(arena, userDataJson, userDataLen, &check) != AIOJSON_OK ||
      !check.root || check.root->type != AIOJSON_OBJECT) return 0;
  if (extraJson) {
    if (aiojson_parse(arena, extraJson, extraLen, &check) != AIOJSON_OK ||
        !check.root || check.root->type != AIOJSON_OBJECT) return 0;
  }
  pLen = strlen(prefix);
  mLen = mid ? strlen(mid) : 0;
  eLen = extraJson ? extraLen : 0;
  total = pLen + userDataLen + mLen + eLen + 1;
  body = aiojson_arena_alloc(arena, total + 1, 1);
  if (!body) return 0;
  size_t w = 0;
  memcpy(body + w, prefix, pLen); w += pLen;
  memcpy(body + w, userDataJson, userDataLen); w += userDataLen;
  if (mLen) { memcpy(body + w, mid, mLen); w += mLen; }
  if (eLen) { memcpy(body + w, extraJson, eLen); w += eLen; }
  body[w++] = '}';
  body[w] = 0;
  *outBody = body;
  if (outLen) *outLen = w;
  return 1;
}

int aiojson_build_put_body(AioJsonArena *arena, const char *userDataJson, size_t userDataLen,
                           char **outBody, size_t *outLen) {
  return buildUserEnvelope(arena, "{\"config\":", userDataJson, userDataLen, NULL, NULL, 0, outBody, outLen);
}

int aiojson_build_user_data_body(AioJsonArena *arena, const char *userDataJson, size_t userDataLen,
                                 char **outBody, size_t *outLen) {
  return buildUserEnvelope(arena, "{\"userData\":", userDataJson, userDataLen, NULL, NULL, 0, outBody, outLen);
}

int aiojson_build_format_body(AioJsonArena *arena, const char *userDataJson, size_t userDataLen,
                              const char *streamJson, size_t streamLen,
                              char **outBody, size_t *outLen) {
  AioJsonDoc check;
  size_t need, w = 0;
  char *body;
  if (!arena || !streamJson || !streamLen || !outBody) return 0;
  if (aiojson_parse(arena, userDataJson, userDataLen, &check) != AIOJSON_OK ||
      !check.root || check.root->type != AIOJSON_OBJECT) return 0;
  if (aiojson_parse(arena, streamJson, streamLen, &check) != AIOJSON_OK ||
      !check.root || check.root->type != AIOJSON_OBJECT) return 0;
  need = streamLen + userDataLen + 64;
  body = aiojson_arena_alloc(arena, need + 1, 1);
  if (!body) return 0;
  w += (size_t)snprintf(body + w, need + 1 - w, "{\"stream\":");
  memcpy(body + w, streamJson, streamLen); w += streamLen;
  w += (size_t)snprintf(body + w, need + 1 - w, ",\"context\":{\"userData\":");
  memcpy(body + w, userDataJson, userDataLen); w += userDataLen;
  w += (size_t)snprintf(body + w, need + 1 - w, "}}");
  *outBody = body;
  if (outLen) *outLen = w;
  return 1;
}

static const AioJsonNode *pathNode(AioJsonDoc *doc, const char *path) {
  return doc && doc->root ? aiojson_path(doc->root, path) : NULL;
}

static int copyRaw(AioJsonArena *arena, AioJsonDoc *doc, const AioJsonNode *node,
                   const char **raw, size_t *len) {
  const char *p = NULL;
  size_t n = 0;
  if (!node) return 0;
  if (!aiojson_node_raw(doc, node, &p, &n)) return 0;
  *raw = aiojson_arena_strndup(arena, p, n);
  *len = n;
  return *raw != NULL;
}

int aiojson_build_variants_eval_body(AioJsonArena *arena, const char *userDataJson, size_t userDataLen,
                                     char **outBody, size_t *outLen) {
  AioJsonDoc doc;
  const char *vars = NULL, *health = NULL;
  size_t nv = 0, nh = 0, need, w = 0;
  char *body;
  if (!arena || aiojson_parse(arena, userDataJson, userDataLen, &doc) != AIOJSON_OK) return 0;
  copyRaw(arena, &doc, pathNode(&doc, "variants"), &vars, &nv);
  copyRaw(arena, &doc, pathNode(&doc, "healthChecks"), &health, &nh);
  need = 64 + nv + nh;
  body = aiojson_arena_alloc(arena, need + 1, 1);
  if (!body) return 0;
  w += (size_t)snprintf(body + w, need + 1 - w, "{");
  int first = 1;
  if (vars) { w += (size_t)snprintf(body + w, need + 1 - w, "\"variants\":"); memcpy(body + w, vars, nv); w += nv; first = 0; }
  if (health) { w += (size_t)snprintf(body + w, need + 1 - w, "%s\"healthChecks\":", first ? "" : ","); memcpy(body + w, health, nh); w += nh; }
  body[w++] = '}'; body[w] = 0;
  *outBody = body; if (outLen) *outLen = w;
  return 1;
}

int aiojson_build_health_test_body(AioJsonArena *arena, const char *userDataJson, size_t userDataLen,
                                   char **outBody, size_t *outLen) {
  AioJsonDoc doc;
  const AioJsonNode *checks, *first = NULL;
  const char *raw = NULL;
  size_t len = 0;
  if (!arena || aiojson_parse(arena, userDataJson, userDataLen, &doc) != AIOJSON_OK) return 0;
  checks = pathNode(&doc, "healthChecks");
  if (checks && checks->type == AIOJSON_ARRAY && checks->u.arr.first) first = checks->u.arr.first->val;
  else if (checks && checks->type == AIOJSON_OBJECT) first = checks;
  if (!copyRaw(arena, &doc, first, &raw, &len)) return 0;
  *outBody = (char *)raw; if (outLen) *outLen = len;
  return 1;
}

static size_t appendUrlArrayItems(AioJsonDoc *doc, const char *path,
                                  char *body, size_t w, size_t cap, int *count) {
  const AioJsonNode *arr = pathNode(doc, path);
  if (!arr || arr->type != AIOJSON_ARRAY) return w;
  for (const AioJsonElem *e = arr->u.arr.first; e; e = e->next) {
    const char *raw = NULL;
    size_t len = 0;
    if (!aiojson_node_raw(doc, e->val, &raw, &len) || *count >= 10 || w + len + 2 >= cap) continue;
    if (*count) body[w++] = ',';
    memcpy(body + w, raw, len); w += len;
    (*count)++;
  }
  return w;
}

int aiojson_build_sync_resolve_body(AioJsonArena *arena, const char *userDataJson, size_t userDataLen,
                                    char **outBody, size_t *outLen) {
  static const char *const rePaths[] = {
    "syncedIncludedRegexUrls", "syncedExcludedRegexUrls", "syncedPreferredRegexUrls"
  };
  static const char *const selPaths[] = {
    "syncedIncludedStreamExpressionUrls", "syncedExcludedStreamExpressionUrls", "syncedPreferredStreamExpressionUrls"
  };
  AioJsonDoc doc;
  size_t cap = userDataLen * 2 + 128, w = 0;
  int nr = 0, ns = 0;
  char *body;
  if (!arena || aiojson_parse(arena, userDataJson, userDataLen, &doc) != AIOJSON_OK) return 0;
  body = aiojson_arena_alloc(arena, cap + 1, 1);
  if (!body) return 0;
  w += (size_t)snprintf(body + w, cap + 1 - w, "{\"regexUrls\":[");
  for (size_t i = 0; i < 3; i++) w = appendUrlArrayItems(&doc, rePaths[i], body, w, cap, &nr);
  w += (size_t)snprintf(body + w, cap + 1 - w, "],\"selUrls\":[");
  for (size_t i = 0; i < 3; i++) w = appendUrlArrayItems(&doc, selPaths[i], body, w, cap, &ns);
  w += (size_t)snprintf(body + w, cap + 1 - w, "]}");
  if (!nr && !ns) return 0;
  *outBody = body; if (outLen) *outLen = w;
  return 1;
}

// Canonical decimal tuple comparison so int64 > 2^53 and decimal representations
// compare accurately without IEEE-754 double rounding.
typedef struct {
  int neg;
  const char *digits;
  size_t nDigits;
  long long exp;
} DecNorm;

static DecNorm normalizeDecimal(const char *s, size_t len, char *scratch, size_t cap) {
  DecNorm d = {0, "0", 1, 0};
  size_t i = 0, w = 0, firstNonZero = (size_t)-1, lastNonZero = 0;
  long long dotShift = 0, expPart = 0;
  int seenDot = 0;
  if (i < len && s[i] == '-') { d.neg = 1; i++; }
  for (; i < len; i++) {
    char c = s[i];
    if (c == '.') { seenDot = 1; continue; }
    if (c == 'e' || c == 'E') {
      i++;
      int eneg = 0;
      if (i < len && (s[i] == '+' || s[i] == '-')) { eneg = (s[i] == '-'); i++; }
      for (; i < len; i++) { if (expPart < 1000000000LL) expPart = expPart * 10 + (s[i] - '0'); }
      if (eneg) expPart = -expPart;
      break;
    }
    if (w < cap) {
      if (c != '0' && firstNonZero == (size_t)-1) firstNonZero = w;
      if (c != '0') lastNonZero = w + 1;
      scratch[w++] = c;
      if (!seenDot) dotShift++;
    }
  }
  if (firstNonZero == (size_t)-1) {
    d.neg = 0; d.digits = "0"; d.nDigits = 1; d.exp = 0;
    return d;
  }
  d.digits = scratch + firstNonZero;
  d.nDigits = lastNonZero - firstNonZero;
  d.exp = dotShift - (long long)firstNonZero + expPart;
  return d;
}

static int numbersEqual(const AioJsonDoc *docA, const AioJsonNode *a,
                        const AioJsonDoc *docB, const AioJsonNode *b) {
  const char *ra, *rb;
  size_t la, lb;
  char sa[256], sb[256];
  if (!aiojson_node_raw(docA, a, &ra, &la) || !aiojson_node_raw(docB, b, &rb, &lb)) return 0;
  if (la == lb && !memcmp(ra, rb, la)) return 1;
  if (la >= sizeof sa || lb >= sizeof sb) return 0;
  DecNorm na = normalizeDecimal(ra, la, sa, sizeof sa);
  DecNorm nb = normalizeDecimal(rb, lb, sb, sizeof sb);
  return na.neg == nb.neg && na.exp == nb.exp && na.nDigits == nb.nDigits &&
         !memcmp(na.digits, nb.digits, na.nDigits);
}

int aiojson_equal(const AioJsonDoc *docA, const AioJsonNode *a,
                  const AioJsonDoc *docB, const AioJsonNode *b) {
  if (!a || !b) return a == b;
  if (a->type != b->type) return 0;
  switch (a->type) {
    case AIOJSON_NULL: return 1;
    case AIOJSON_BOOL: return a->u.boolVal == b->u.boolVal;
    case AIOJSON_NUMBER: return numbersEqual(docA, a, docB, b);
    case AIOJSON_STRING:
      return a->u.str.len == b->u.str.len &&
             (a->u.str.len == 0 || memcmp(a->u.str.text, b->u.str.text, a->u.str.len) == 0);
    case AIOJSON_ARRAY: {
      if (a->u.arr.count != b->u.arr.count) return 0;
      const AioJsonElem *ea = a->u.arr.first, *eb = b->u.arr.first;
      while (ea && eb) {
        if (!aiojson_equal(docA, ea->val, docB, eb->val)) return 0;
        ea = ea->next; eb = eb->next;
      }
      return 1;
    }
    case AIOJSON_OBJECT: {
      if (a->u.obj.count != b->u.obj.count) return 0;
      for (const AioJsonMember *ma = a->u.obj.first; ma; ma = ma->next) {
        const AioJsonNode *vb = NULL;
        for (const AioJsonMember *mb = b->u.obj.first; mb; mb = mb->next) {
          if (mb->keyLen == ma->keyLen &&
              (ma->keyLen == 0 || memcmp(mb->key, ma->key, ma->keyLen) == 0)) {
            vb = mb->val;
            break;
          }
        }
        if (!vb || !aiojson_equal(docA, ma->val, docB, vb)) return 0;
      }
      return 1;
    }
  }
  return 0;
}

static int pathIsSecret(const char *path) {
  static const char *const secrets[] = {
    "apikey", "credentials", "password", "encryptedpassword",
    "token", "secret", "cookie", "url", "publicurl", "privateurl",
    "headers", "authorization", "oauth", "lock", "script"
  };
  char low[160];
  size_t n = 0;
  if (!path) return 1;
  for (; path[n] && n < sizeof low - 1; n++) low[n] = (char)tolower((unsigned char)path[n]);
  low[n] = 0;
  for (size_t i = 0; i < sizeof secrets / sizeof *secrets; i++) {
    if (strstr(low, secrets[i])) return 1;
  }
  for (size_t i = 0; i + 4 <= n; i++) {
    int prevBoundary = (i == 0) || !isalnum((unsigned char)path[i - 1]) ||
                       (islower((unsigned char)path[i - 1]) && isupper((unsigned char)path[i]));
    int nextBoundary = (i + 4 == n) || !isalnum((unsigned char)path[i + 4]) ||
                       isupper((unsigned char)path[i + 4]);
    if (!strncmp(low + i, "auth", 4) && prevBoundary && nextBoundary) return 1;
  }
  return 0;
}

int aiojson_path_is_secret(const char *path) {
  return pathIsSecret(path);
}

static int nodeContainsSecret(const AioJsonNode *node, int depth) {
  if (!node || depth > AIOJSON_MAX_DEPTH) return 1;
  if (node->type == AIOJSON_OBJECT) {
    for (const AioJsonMember *m = node->u.obj.first; m; m = m->next) {
      if (pathIsSecret(m->key) || nodeContainsSecret(m->val, depth + 1)) return 1;
    }
  } else if (node->type == AIOJSON_ARRAY) {
    for (const AioJsonElem *e = node->u.arr.first; e; e = e->next) {
      if (nodeContainsSecret(e->val, depth + 1)) return 1;
    }
  }
  return 0;
}

static void formatMaskedNode(const AioJsonDoc *doc, const AioJsonNode *node,
                             const char *path, char *out, size_t cap) {
  const char *raw = NULL;
  size_t len = 0;
  if (!out || !cap) return;
  if (!node) { snprintf(out, cap, "(ausente)"); return; }
  if (pathIsSecret(path)) { snprintf(out, cap, "***"); return; }
  if (node->type == AIOJSON_ARRAY && nodeContainsSecret(node, 0)) {
    snprintf(out, cap, "[%zu itens (segredos ocultos)]", node->u.arr.count);
    return;
  }
  if (node->type == AIOJSON_OBJECT && nodeContainsSecret(node, 0)) {
    snprintf(out, cap, "{%zu campos (segredos ocultos)}", node->u.obj.count);
    return;
  }
  if (node->type == AIOJSON_STRING) {
    if (!node->u.str.len) { snprintf(out, cap, "\"\""); return; }
    if (node->u.str.len < cap - 5) {
      out[0] = '"';
      memcpy(out + 1, node->u.str.text, node->u.str.len);
      out[1 + node->u.str.len] = '"';
      out[2 + node->u.str.len] = 0;
    } else {
      snprintf(out, cap, "\"%.*s…\"", cap > 6 ? (int)(cap - 6) : 0, node->u.str.text);
    }
    return;
  }
  if (!aiojson_node_raw(doc, node, &raw, &len)) { snprintf(out, cap, "?"); return; }
  if (len < cap) { memcpy(out, raw, len); out[len] = 0; }
  else { memcpy(out, raw, cap - 4); strcpy(out + cap - 4, "…"); }
}

int aiojson_diff_paths(AioJsonArena *arena, const AioJsonDoc *r0, const AioJsonDoc *draft,
                       const char *const *paths, size_t nPaths,
                       AioJsonDiffItem *outItems, size_t maxItems) {
  int count = 0;
  (void)arena;
  if (!r0 || !draft || !r0->root || !draft->root || !paths) return 0;
  for (size_t i = 0; i < nPaths; i++) {
    const AioJsonNode *a = aiojson_path(r0->root, paths[i]);
    const AioJsonNode *b = aiojson_path(draft->root, paths[i]);
    if (aiojson_equal(r0, a, draft, b)) continue;
    if (outItems && (size_t)count < maxItems) {
      AioJsonDiffItem *it = &outItems[count];
      snprintf(it->path, sizeof it->path, "%s", paths[i]);
      formatMaskedNode(r0, a, paths[i], it->before, sizeof it->before);
      formatMaskedNode(draft, b, paths[i], it->after, sizeof it->after);
    }
    count++;
  }
  return count;
}

static long presetIndexById(AioJsonDoc *doc, const char *id) {
  const AioJsonNode *arr = doc && doc->root ? aiojson_path(doc->root, "presets") : NULL;
  long at = 0;
  if (!arr || arr->type != AIOJSON_ARRAY) return -1;
  for (const AioJsonElem *e = arr->u.arr.first; e; e = e->next, at++) {
    char other[96] = "";
    if (e->val && e->val->type == AIOJSON_OBJECT)
      aiojson_node_str(aiojson_obj_get(e->val, "instanceId"), other, sizeof other);
    if (!strcmp(other, id)) return at;
  }
  return -1;
}

static int rebasePresetPaths(AioJsonDoc *d0, AioJsonDoc *dDraft, AioJsonDoc *d1,
                             const char *path, char *path0, size_t cap0,
                             char *path1, size_t cap1) {
  const char *p, *suffix;
  char *end = NULL;
  long idx, i0, i1;
  char id[96] = "", pp[160];
  if (!d0 || !dDraft || !d1 || !path || strncmp(path, "presets.", 8)) return 0;
  p = path + 8;
  idx = strtol(p, &end, 10);
  if (!end || *end != '.') return 0;
  suffix = end + 1;
  snprintf(pp, sizeof pp, "presets.%ld", idx);
  const AioJsonNode *obj = aiojson_path(dDraft->root, pp);
  if (!obj || obj->type != AIOJSON_OBJECT) return 0;
  aiojson_node_str(aiojson_obj_get(obj, "instanceId"), id, sizeof id);
  if (!id[0]) return 0;
  i0 = presetIndexById(d0, id);
  i1 = presetIndexById(d1, id);
  if (i1 < 0) return -1;
  if (i0 >= 0 && i0 != idx) snprintf(path0, cap0, "presets.%ld.%s", i0, suffix);
  if (i1 != idx) snprintf(path1, cap1, "presets.%ld.%s", i1, suffix);
  return 1;
}

AioJsonReconcileStatus aiojson_reconcile(AioJsonArena *arena,
                                         const char *r0Json, size_t r0Len,
                                         const char *draftJson, size_t draftLen,
                                         const char *r1Json, size_t r1Len,
                                         const char *const *paths, size_t nPaths, int force,
                                         char *conflictPath, size_t conflictCap,
                                         char **outMergedJson, size_t *outMergedLen) {
  AioJsonDoc d0, dDraft, d1;
  char *curText;
  size_t curLen;
  int remoteDiff = 0;
  if (conflictPath && conflictCap) conflictPath[0] = 0;
  if (!arena || !r0Json || !draftJson || !r1Json || !outMergedJson) return AIOJSON_RECONCILE_ERROR;
  if (aiojson_parse(arena, r0Json, r0Len, &d0) != AIOJSON_OK ||
      aiojson_parse(arena, draftJson, draftLen, &dDraft) != AIOJSON_OK ||
      aiojson_parse(arena, r1Json, r1Len, &d1) != AIOJSON_OK) {
    return AIOJSON_RECONCILE_ERROR;
  }
  remoteDiff = !aiojson_equal(&d0, d0.root, &d1, d1.root);

  curText = aiojson_arena_strndup(arena, r1Json, r1Len);
  if (!curText) return AIOJSON_RECONCILE_ERROR;
  curLen = r1Len;

  int hasPresetParent = 0;
  for (size_t j = 0; j < nPaths; j++) if (!strcmp(paths[j], "presets")) hasPresetParent = 1;
  for (size_t i = 0; i < nPaths; i++) {
    if (hasPresetParent && !strcmp(paths[i], "presets")) {
      /* A reorganizacao inteira ja carrega as edicoes filhas feitas depois dela. */
    } else if (hasPresetParent && !strncmp(paths[i], "presets.", 8)) {
      continue;
    }
    char rebased0[160], rebased1[160];
    snprintf(rebased0, sizeof rebased0, "%s", paths[i]);
    snprintf(rebased1, sizeof rebased1, "%s", paths[i]);
    int rb = rebasePresetPaths(&d0, &dDraft, &d1, paths[i], rebased0, sizeof rebased0, rebased1, sizeof rebased1);
    const char *basePath = rebased0;
    const char *serverPath = rebased1;
    if (rb < 0) {
      if (conflictPath && conflictCap) snprintf(conflictPath, conflictCap, "%s", paths[i]);
      return AIOJSON_RECONCILE_CONFLICT;
    }
    const AioJsonNode *v0 = aiojson_path(d0.root, basePath);
    const AioJsonNode *vD = aiojson_path(dDraft.root, paths[i]);
    const AioJsonNode *v1 = aiojson_path(d1.root, serverPath);
    if (aiojson_equal(&d0, v0, &dDraft, vD)) continue;
    if (!force && !aiojson_equal(&d0, v0, &d1, v1) && !aiojson_equal(&dDraft, vD, &d1, v1)) {
      if (conflictPath && conflictCap) snprintf(conflictPath, conflictCap, "%s", paths[i]);
      return AIOJSON_RECONCILE_CONFLICT;
    }
    const char *rawPtr = NULL;
    size_t rawLen = 0;
    char *rawCopy = NULL;
    if (vD) {
      if (!aiojson_node_raw(&dDraft, vD, &rawPtr, &rawLen)) return AIOJSON_RECONCILE_ERROR;
      rawCopy = aiojson_arena_strndup(arena, rawPtr, rawLen);
      if (!rawCopy) return AIOJSON_RECONCILE_ERROR;
    }
    if (aiojson_set_path_raw(arena, curText, curLen, serverPath, rawCopy, &curText, &curLen) != AIOJSON_OK) {
      return AIOJSON_RECONCILE_ERROR;
    }
  }
  *outMergedJson = curText;
  if (outMergedLen) *outMergedLen = curLen;
  return remoteDiff ? AIOJSON_RECONCILE_MERGED : AIOJSON_RECONCILE_CLEAN;
}
