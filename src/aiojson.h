#ifndef NV_AIOJSON_H
#define NV_AIOJSON_H

#include <stddef.h>
#include <stdint.h>

// Lossless span-based JSON engine for AIOStreams configuration editing.
// Every value retains its UTF-8 byte range [start, end) in the parsed source so
// patches preserve unknown keys, int64 > 2^53, UTF-8 escapes, parentConfig,
// variants, key ordering outside edits, and absent vs null vs empty states.

#define AIOJSON_DEFAULT_ARENA_CAP (2u * 1024u * 1024u)
#define AIOJSON_MAX_DEPTH         64

typedef enum {
  AIOJSON_OK = 0,
  AIOJSON_ERR_ARG,
  AIOJSON_ERR_SYNTAX,
  AIOJSON_ERR_DEPTH,
  AIOJSON_ERR_DUP_KEY,
  AIOJSON_ERR_UTF8,
  AIOJSON_ERR_LIMIT,
  AIOJSON_ERR_SHAPE,
  AIOJSON_ERR_PATCH,
  AIOJSON_ERR_CONFLICT
} AioJsonErr;

typedef enum {
  AIOJSON_NULL = 0,
  AIOJSON_BOOL,
  AIOJSON_NUMBER,
  AIOJSON_STRING,
  AIOJSON_ARRAY,
  AIOJSON_OBJECT
} AioJsonType;

typedef struct AioJsonNode AioJsonNode;
typedef struct AioJsonMember AioJsonMember;
typedef struct AioJsonElem AioJsonElem;

struct AioJsonMember {
  size_t keyStart;
  size_t keyEnd;
  const char *key;
  size_t keyLen;
  AioJsonNode *val;
  AioJsonMember *next;
};

struct AioJsonElem {
  AioJsonNode *val;
  AioJsonElem *next;
};

struct AioJsonNode {
  AioJsonType type;
  size_t start;
  size_t end;
  union {
    int boolVal;
    struct {
      const char *text;
      size_t len;
    } str;
    struct {
      AioJsonMember *first;
      AioJsonMember *last;
      size_t count;
    } obj;
    struct {
      AioJsonElem *first;
      AioJsonElem *last;
      size_t count;
    } arr;
  } u;
};

typedef struct {
  uint8_t *buf;
  size_t used;
  size_t cap;
  size_t peak;
  int failed;
} AioJsonArena;

typedef struct {
  AioJsonArena *arena;
  const char *src;
  size_t len;
  AioJsonNode *root;
  AioJsonErr err;
  size_t errOffset;
} AioJsonDoc;

typedef struct {
  size_t start;
  size_t end;
  const char *repl;
  size_t replLen;
} AioJsonSplice;

typedef struct {
  AioJsonSplice *items;
  size_t count;
  size_t cap;
} AioJsonPatchList;

typedef struct {
  char path[160];
  char before[160];
  char after[160];
} AioJsonDiffItem;

typedef enum {
  AIOJSON_RECONCILE_CLEAN = 0,
  AIOJSON_RECONCILE_MERGED,
  AIOJSON_RECONCILE_CONFLICT,
  AIOJSON_RECONCILE_ERROR
} AioJsonReconcileStatus;

// Session-bounded memory arena lifecycle.
int aiojson_arena_init(AioJsonArena *arena, size_t maxBytes);
void aiojson_arena_reset(AioJsonArena *arena);
void aiojson_arena_free(AioJsonArena *arena);
void *aiojson_arena_alloc(AioJsonArena *arena, size_t size, size_t align);
char *aiojson_arena_strndup(AioJsonArena *arena, const char *s, size_t len);

// Parse arbitrary RFC-8259 JSON text, rejecting duplicate keys and invalid UTF-8.
AioJsonErr aiojson_parse(AioJsonArena *arena, const char *json, size_t len, AioJsonDoc *out);

// Extract data.userData slice verbatim from GET /api/v1/user?raw=true response
// and parse it into outDoc (outDoc->src points to the copied userData slice in arena).
AioJsonErr aiojson_parse_user_raw(AioJsonArena *arena, const char *envelope, size_t len,
                                  AioJsonDoc *outDoc, int *outHasParentConfig,
                                  int *outHasVariants, char *outVariantSummary, size_t nSummary);

// Node queries and typed exact-span readers.
const AioJsonNode *aiojson_obj_get(const AioJsonNode *obj, const char *key);
const AioJsonNode *aiojson_path(const AioJsonNode *root, const char *dotPath);
const AioJsonNode *aiojson_arr_get(const AioJsonNode *arr, size_t idx);
int aiojson_node_raw(const AioJsonDoc *doc, const AioJsonNode *node, const char **outPtr, size_t *outLen);
int aiojson_node_int64(const AioJsonDoc *doc, const AioJsonNode *node, int64_t *out);
int aiojson_node_bool(const AioJsonNode *node, int *out);
int aiojson_node_str(const AioJsonNode *node, char *dst, size_t cap);

// Lossless byte-span patch operations (operate on original offsets in doc->src).
void aiojson_patch_init(AioJsonPatchList *list);
void aiojson_patch_free(AioJsonPatchList *list);
int aiojson_patch_splice(AioJsonPatchList *list, size_t start, size_t end,
                         const char *repl, size_t replLen);
int aiojson_patch_replace(const AioJsonNode *node, const char *rawJson, AioJsonPatchList *list);
int aiojson_patch_set_key(const AioJsonDoc *doc, const AioJsonNode *obj,
                          const char *key, const char *rawJson, AioJsonPatchList *list);
int aiojson_patch_delete_key(const AioJsonNode *obj, const char *key, AioJsonPatchList *list);
int aiojson_patch_array_replace(const AioJsonNode *arr, size_t idx,
                                const char *rawJson, AioJsonPatchList *list);
int aiojson_patch_array_insert(const AioJsonDoc *doc, const AioJsonNode *arr, size_t idx,
                               const char *rawJson, AioJsonPatchList *list);
int aiojson_patch_array_remove(const AioJsonNode *arr, size_t idx, AioJsonPatchList *list);
int aiojson_patch_array_reorder(const AioJsonDoc *doc, const AioJsonNode *arr,
                                const size_t *order, size_t count, AioJsonPatchList *list);

// Apply non-overlapping splices cleanly inside arena and re-validate syntax/duplicates.
AioJsonErr aiojson_apply(AioJsonArena *arena, const AioJsonDoc *doc,
                         const AioJsonPatchList *list, char **outText, size_t *outLen);

// Convenience: mutate a single dot-separated path (creating missing intermediate
// objects if rawValue != NULL, or deleting key if rawValue == NULL) cleanly via arena.
AioJsonErr aiojson_set_path_raw(AioJsonArena *arena, const char *srcJson, size_t srcLen,
                                const char *dotPath, const char *rawValue,
                                char **outJson, size_t *outLen);
AioJsonErr aiojson_arr_insert_raw(AioJsonArena *arena, const char *srcJson, size_t srcLen,
                                  const char *arrDotPath, size_t idx, const char *rawElemJson,
                                  char **outJson, size_t *outLen);
AioJsonErr aiojson_arr_remove_raw(AioJsonArena *arena, const char *srcJson, size_t srcLen,
                                  const char *arrDotPath, size_t idx,
                                  char **outJson, size_t *outLen);
AioJsonErr aiojson_arr_reorder_raw(AioJsonArena *arena, const char *srcJson, size_t srcLen,
                                   const char *arrDotPath, const size_t *order, size_t count,
                                   char **outJson, size_t *outLen);

// Envelope builders preserving rawUserData verbatim.
int aiojson_build_put_body(AioJsonArena *arena, const char *userDataJson, size_t userDataLen,
                           char **outBody, size_t *outLen);
int aiojson_build_user_data_body(AioJsonArena *arena, const char *userDataJson, size_t userDataLen,
                                 char **outBody, size_t *outLen);
int aiojson_build_format_body(AioJsonArena *arena, const char *userDataJson, size_t userDataLen,
                              const char *streamJson, size_t streamLen,
                              char **outBody, size_t *outLen);
int aiojson_build_variants_eval_body(AioJsonArena *arena, const char *userDataJson, size_t userDataLen,
                                     char **outBody, size_t *outLen);
int aiojson_build_health_test_body(AioJsonArena *arena, const char *userDataJson, size_t userDataLen,
                                   char **outBody, size_t *outLen);
int aiojson_build_sync_resolve_body(AioJsonArena *arena, const char *userDataJson, size_t userDataLen,
                                    char **outBody, size_t *outLen);
int aiojson_path_is_secret(const char *path);

// Canonical semantic equality (ignores object key order & formatting; preserves exact
// decimal/int64>2^53 numbers, UTF-8 codepoints, array order, and null vs absent vs empty).
int aiojson_equal(const AioJsonDoc *docA, const AioJsonNode *a,
                  const AioJsonDoc *docB, const AioJsonNode *b);

// Masked diff summary (secret keys redacted) + conflict detection/reconciliation.
int aiojson_diff_paths(AioJsonArena *arena, const AioJsonDoc *r0, const AioJsonDoc *draft,
                       const char *const *paths, size_t nPaths,
                       AioJsonDiffItem *outItems, size_t maxItems);

// Reconcile draft paths from R0 onto fresh R1:
// - If R1 modified any path also modified in draft (and R1[p] != draft[p]): returns CONFLICT.
// - Otherwise replays only modified paths (draft != R0) onto R1, preserving unrelated edits on R1.
AioJsonReconcileStatus aiojson_reconcile(AioJsonArena *arena,
                                         const char *r0Json, size_t r0Len,
                                         const char *draftJson, size_t draftLen,
                                         const char *r1Json, size_t r1Len,
                                         const char *const *paths, size_t nPaths, int force,
                                         char *conflictPath, size_t conflictCap,
                                         char **outMergedJson, size_t *outMergedLen);

// Encode a C string safely as a JSON string literal (preserving UTF-8).
int aiojson_encode_string(AioJsonArena *arena, const char *str, char **outLiteral);

#endif
