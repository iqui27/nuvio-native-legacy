#include "aiostreams.h"
#include "farolacao_addon.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static AioJsonErr merge(const char *current, const char *previous, const char *incoming,
                        char *out, size_t cap, size_t *len, AioTemplateMergeReport *report) {
  return aio_template_merge(current, strlen(current), previous, previous ? strlen(previous) : 0,
                            incoming, strlen(incoming), out, cap, len, report);
}

static void counts(AioTemplateMergeReport r, size_t added, size_t updated,
                   size_t kept, size_t conflicts, size_t blocked) {
  assert(r.adicionados == added);
  assert(r.atualizados == updated);
  assert(r.preservados == kept);
  assert(r.conflitos == conflicts);
  assert(r.bloqueados == blocked);
}

static void test_three_way_merge(void) {
  const char *current = " { \"resultLimits\" : { \"global\" : 5, \"service\" : 4, \"mode\":\"mine\" },"
    "\"preferredLanguages\":[\"pt\"],\"requiredResolutions\":[],\"myInt\":9007199254740993,"
    "\"removedByTemplate\":1,\"\\u006b\":true } \n";
  const char *previous = "{\"resultLimits\":{\"global\":5,\"service\":2,\"mode\":\"old\"},"
    "\"preferredLanguages\":[\"en\"],\"requiredResolutions\":[],\"deletedByUser\":1,"
    "\"unchangedAndDeleted\":true,\"removedByTemplate\":1}";
  const char *incoming = "{\"resultLimits\":{\"service\":8,\"global\":10,\"mode\":\"old\","
    "\"resolution\":2,\"indexer\":3},\"preferredLanguages\":[\"es\"],\"requiredResolutions\":{},"
    "\"deletedByUser\":2,\"unchangedAndDeleted\":true,\"k\":true,\"hideErrors\":false,\"newNull\":null}";
  const char *expected = " { \"resultLimits\" : { \"global\" : 10, \"service\" : 4, \"mode\":\"mine\","
    "\"resolution\":2,\"indexer\":3 },\"preferredLanguages\":[\"pt\"],\"requiredResolutions\":[],"
    "\"myInt\":9007199254740993,\"removedByTemplate\":1,\"\\u006b\":true,"
    "\"hideErrors\":false,\"newNull\":null } \n";
  char out[1024];
  size_t len;
  AioTemplateMergeReport r;
  assert(merge(current, previous, incoming, out, sizeof out, &len, &r) == AIOJSON_OK);
  assert(!strcmp(out, expected) && len == strlen(expected));
  counts(r, 4, 1, 3, 4, 0);

  assert(merge(out, previous, incoming, out, sizeof out, &len, &r) == AIOJSON_OK);
  assert(!strcmp(out, expected));
  counts(r, 0, 0, 8, 4, 0);
}

static void test_protected_values(void) {
  const char *current = "{\"apiKey\":\"test-user-a\",\"services\":[{\"id\":\"realdebrid\","
    "\"credentials\":{\"apiKey\":\"test-user-b\"}}],\"proxy\":{\"enabled\":false},"
    "\"formatter\":{\"id\":\"old\",\"definitions\":{\"overrides\":{\"name\":\"mine\"}}},"
    "\"regexOverrides\":[\"mine\"],\"selOverrides\":{\"mine\":true},"
    "\"presets\":[{\"instanceId\":\"a\",\"enabled\":false}],"
    "\"items\":[{\"credentials\":{\"apiKey\":\"test-user-c\"}}]}";
  const char *incoming = "{\"\\u0061piKey\":\"test-template-a\","
    "\"services\":[{\"id\":\"torbox\"}],\"proxy\":{\"enabled\":true},"
    "\"formatter\":{\"id\":\"new\",\"definitions\":{\"overrides\":{\"name\":\"theirs\"}}},"
    "\"regexOverrides\":[],\"selOverrides\":{},\"linkedAccounts\":{},"
    "\"presets\":[{\"instanceId\":\"a\",\"enabled\":true}],\"items\":[],"
    "\"extra\":{\"headers\":{\"Authorization\":\"test-template-b\"}},"
    "\"test-key\\u0000token\":\"test-template-c\"}";
  char out[1024], expected[1024];
  AioTemplateMergeReport r;
  strcpy(expected, current);
  memcpy(strstr(expected, "\"old\""), "\"new\"", 5);
  assert(merge(current, current, incoming, out, sizeof out, NULL, &r) == AIOJSON_OK);
  assert(!strcmp(out, expected));
  counts(r, 0, 1, 0, 0, 11);
  assert(farolacao_addon_aio_diagnosticar(AIOJSON_OK, &r, NULL) == FAAD_AIO_MERGE_PROTEGIDO);
}

static void test_first_application_keeps_explicit_values(void) {
  const char *current = "{\"x\":null,\"y\":[],\"z\":{\"own\":false},\"distinct\":[1,2]}";
  const char *incoming = "{\"x\":true,\"y\":[1],\"z\":{\"own\":false,\"new\":7},\"distinct\":[2,1],"
    "\"presets\":[{\"instanceId\":\"b\",\"enabled\":false}]}";
  char out[256];
  AioTemplateMergeReport r;
  assert(merge(current, NULL, incoming, out, sizeof out, NULL, &r) == AIOJSON_OK);
  assert(!strcmp(out, "{\"x\":null,\"y\":[],\"z\":{\"own\":false,\"new\":7},\"distinct\":[1,2],"
                      "\"presets\":[{\"instanceId\":\"b\",\"enabled\":false}]}"));
  counts(r, 2, 0, 1, 3, 0);
}

static void test_fails_atomically(void) {
  const struct { const char *json; AioJsonErr error; } bad[] = {
    {"", AIOJSON_ERR_SYNTAX}, {" \t\n", AIOJSON_ERR_SYNTAX},
    {"{\"x\":}", AIOJSON_ERR_SYNTAX}, {"{\"x\":[0,]}", AIOJSON_ERR_SYNTAX},
    {"{\"x\":\"\\q\"}", AIOJSON_ERR_SYNTAX}, {"{}{}", AIOJSON_ERR_SYNTAX},
    {"{\"x\":1,\"\\u0078\":2}", AIOJSON_ERR_DUP_KEY},
    {"{\"x\":\"\xc0\x80\"}", AIOJSON_ERR_UTF8}, {"[]", AIOJSON_ERR_SHAPE},
    {"null", AIOJSON_ERR_SHAPE}
  };
  char out[16] = "guard";
  size_t len = 42;
  AioTemplateMergeReport r = {.adicionados = 1};
  for (size_t i = 0; i < sizeof bad / sizeof *bad; i++) {
    assert(merge("{\"other\":true}", NULL, bad[i].json, out, sizeof out, &len, &r) == bad[i].error);
    assert(merge(bad[i].json, NULL, "{}", out, sizeof out, &len, &r) == bad[i].error);
    assert(merge("{}", bad[i].json, "{}", out, sizeof out, &len, &r) == bad[i].error);
    assert(!strcmp(out, "guard") && len == 0);
    counts(r, 0, 0, 0, 0, 0);
    assert(farolacao_addon_aio_diagnosticar(bad[i].error, &r, NULL) == FAAD_AIO_MERGE_INVALIDO);
  }
  assert(aio_template_merge("{}", 2, NULL, 0, "{}\0", 3, out, sizeof out, &len, &r)
         == AIOJSON_ERR_SYNTAX);
  assert(merge("{}", NULL, "{\"x\":1}", out, 7, &len, &r) == AIOJSON_ERR_LIMIT);
  assert(merge("{}", NULL, "{}", out, 0, &len, &r) == AIOJSON_ERR_LIMIT);
  assert(!strcmp(out, "guard") && len == 0);
  counts(r, 0, 0, 0, 0, 0);
  assert(farolacao_addon_aio_diagnosticar(AIOJSON_ERR_LIMIT, &r, NULL) == FAAD_AIO_MERGE_LIMITE);
  assert(merge("{}", NULL, "{\"x\":1}", out, 8, &len, &r) == AIOJSON_OK);
  assert(!strcmp(out, "{\"x\":1}") && len == 7);
  counts(r, 1, 0, 0, 0, 0);
  assert(merge(" { } ", NULL, "{}", out, sizeof out, NULL, NULL) == AIOJSON_OK);
  assert(!strcmp(out, " { } "));

  char *large = malloc(AIOJSON_DEFAULT_ARENA_CAP + 1);
  assert(large);
  memset(large, ' ', AIOJSON_DEFAULT_ARENA_CAP);
  large[0] = '{';
  large[1] = '}';
  large[AIOJSON_DEFAULT_ARENA_CAP] = '\0';
  assert(merge("{}", large, "{}", out, sizeof out, &len, &r) == AIOJSON_ERR_LIMIT);
  assert(!strcmp(out, " { } ") && len == 0);
  free(large);
}

static unsigned int diagnose(AioJsonArena *a, const char *json, const AioTemplateMergeReport *r) {
  AioJsonDoc doc;
  aiojson_arena_reset(a);
  assert(aiojson_parse(a, json, strlen(json), &doc) == AIOJSON_OK);
  return farolacao_addon_aio_diagnosticar(AIOJSON_OK, r, doc.root);
}

static void test_sense_uses_merged_policies(void) {
  const char *current = "{\"excludeCached\":true,\"excludedStreamTypes\":[\"p2p\"],"
    "\"presets\":[{\"instanceId\":\"dummy\",\"enabled\":false}]}";
  const char *incoming = "{\"excludeUncached\":true,\"requiredStreamTypes\":[\"p2p\",\"debrid\"],"
    "\"excludeCached\":false,\"services\":[]}";
  char out[256];
  AioTemplateMergeReport r;
  AioJsonArena a;
  assert(aiojson_arena_init(&a, 4096));
  assert(merge(current, NULL, incoming, out, sizeof out, NULL, &r) == AIOJSON_OK);
  counts(r, 2, 0, 0, 1, 1);
  assert(diagnose(&a, out, &r) == (FAAD_AIO_MERGE_CONFLITO | FAAD_AIO_MERGE_PROTEGIDO |
         FAAD_AIO_CACHE_EXCLUSAO_DUPLA | FAAD_AIO_TIPOS_SOBREPOSTOS | FAAD_AIO_PRESETS_DESLIGADOS));
  assert(diagnose(&a, "{\"excludeCached\":true,\"excludeUncached\":true,"
                      "\"excludeUncachedFromServices\":[\"rd\"],\"presets\":[{\"enabled\":false},{}],"
                      "\"requiredStreamTypes\":[\"p2p\"],\"excludedStreamTypes\":[\"debrid\"]}", NULL) == 0);
  assert(diagnose(&a, "{\"excludeCached\":true,\"excludeUncached\":true,"
                      "\"excludeCachedFromAddons\":[],\"presets\":[]}", NULL) == FAAD_AIO_CACHE_EXCLUSAO_DUPLA);
  assert(diagnose(&a, "{\"excludeCached\":\"true\",\"excludeUncached\":true,"
                      "\"presets\":[{\"enabled\":true}]}", NULL) == 0);
  assert(diagnose(&a, "{\"excludeCached\":true,\"excludeUncached\":true,"
                      "\"excludeCachedFromServices\":false,\"presets\":[false]}", NULL) == 0);
  assert(diagnose(&a, "[]", NULL) == 0);
  aiojson_arena_free(&a);
}

int main(void) {
  test_three_way_merge();
  test_protected_values();
  test_first_application_keeps_explicit_values();
  test_fails_atomically();
  test_sense_uses_merged_policies();
  puts("aio_template_merge: 5 grupos ok");
  return 0;
}
