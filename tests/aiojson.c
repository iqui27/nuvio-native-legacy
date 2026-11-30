#include "aiojson.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void testLosslessParseAndDuplicates(void) {
  AioJsonArena arena;
  assert(aiojson_arena_init(&arena, 256 * 1024));

  const char *dup1 = "{\"a\":1,\"a\":2}";
  AioJsonDoc doc;
  assert(aiojson_parse(&arena, dup1, strlen(dup1), &doc) == AIOJSON_ERR_DUP_KEY);

  aiojson_arena_reset(&arena);
  const char *dupEsc = "{\"a\":1,\"\\u0061\":2}";
  assert(aiojson_parse(&arena, dupEsc, strlen(dupEsc), &doc) == AIOJSON_ERR_DUP_KEY);

  aiojson_arena_reset(&arena);
  const char *dupNested = "{\"x\":{\"k\":1,\"k\":2}}";
  assert(aiojson_parse(&arena, dupNested, strlen(dupNested), &doc) == AIOJSON_ERR_DUP_KEY);

  aiojson_arena_reset(&arena);
  const char *badTrail = "{\"a\":1} garbage";
  assert(aiojson_parse(&arena, badTrail, strlen(badTrail), &doc) == AIOJSON_ERR_SYNTAX);

  aiojson_arena_reset(&arena);
  const char *badNum = "{\"a\":01}";
  assert(aiojson_parse(&arena, badNum, strlen(badNum), &doc) == AIOJSON_ERR_SYNTAX);

  aiojson_arena_reset(&arena);
  const char *badSurrogate = "{\"a\":\"\\uD800\"}";
  assert(aiojson_parse(&arena, badSurrogate, strlen(badSurrogate), &doc) == AIOJSON_ERR_UTF8);

  aiojson_arena_reset(&arena);
  const char *rawNullUd = "{\"success\":true,\"data\":{\"userData\":null}}";
  assert(aiojson_parse_user_raw(&arena, rawNullUd, strlen(rawNullUd), &doc, NULL, NULL, NULL, 0) == AIOJSON_ERR_SHAPE);

  aiojson_arena_free(&arena);
}

static void testSpanPatchingPreservesLossless(void) {
  AioJsonArena arena;
  assert(aiojson_arena_init(&arena, 512 * 1024));

  const char *envelope =
    "{\n"
    "  \"success\": true,\n"
    "  \"data\": {\n"
    "    \"encryptedPassword\": \"ENC_SECRET\",\n"
    "    \"userData\": {\n"
    "      \"parentConfig\": \"parent-uuid-01\",\n"
    "      \"bigId\": 9007199254740993,\n"
    "      \"negBig\": -9007199254740999,\n"
    "      \"utf8Esc\": \"Caf\\u00e9 \\uD83D\\uDE80\\/path\",\n"
    "      \"emptyStr\": \"\",\n"
    "      \"explicitNull\": null,\n"
    "      \"excludeUncached\": false,\n"
    "      \"presets\": [\n"
    "        {\"type\":\"torrentio\",\"bigToken\":9007199254740995,\"enabled\":true},\n"
    "        {\"type\":\"comet\",\"unknownBlob\":{\"k\":\"\\u0041\"},\"enabled\":false},\n"
    "        {\"type\":\"mediafusion\",\"enabled\":true}\n"
    "      ],\n"
    "      \"variants\": [{\"name\":\"TV\",\"enabled\":true},{\"name\":\"Phone\",\"enabled\":false}],\n"
    "      \"futureUnknown\": {\"keepMe\": 1.2500, \"arr\": [3, 1, 2]}\n"
    "    }\n"
    "  }\n"
    "}";

  AioJsonDoc ud;
  int hasParent = 0, hasVariants = 0;
  char varSum[32] = "";
  assert(aiojson_parse_user_raw(&arena, envelope, strlen(envelope), &ud,
                                &hasParent, &hasVariants, varSum, sizeof varSum) == AIOJSON_OK);
  assert(hasParent == 1 && hasVariants == 1 && !strcmp(varSum, "1/2"));

  // Check absent vs null vs empty string + exact int64 > 2^53.
  assert(aiojson_path(ud.root, "notPresent") == NULL);
  const AioJsonNode *nullNode = aiojson_path(ud.root, "explicitNull");
  assert(nullNode && nullNode->type == AIOJSON_NULL);
  const AioJsonNode *emptyNode = aiojson_path(ud.root, "emptyStr");
  assert(emptyNode && emptyNode->type == AIOJSON_STRING && emptyNode->u.str.len == 0);
  int64_t big = 0, negBig = 0;
  assert(aiojson_node_int64(&ud, aiojson_path(ud.root, "bigId"), &big) && big == 9007199254740993LL);
  assert(aiojson_node_int64(&ud, aiojson_path(ud.root, "negBig"), &negBig) && negBig == -9007199254740999LL);

  // Batch span patches: replace excludeUncached, reorder presets [2,0,1], delete emptyStr, insert formatter.
  AioJsonPatchList patches;
  aiojson_patch_init(&patches);
  assert(aiojson_patch_set_key(&ud, ud.root, "excludeUncached", "true", &patches));
  assert(aiojson_patch_delete_key(ud.root, "emptyStr", &patches));
  const size_t order[3] = {2, 0, 1};
  assert(aiojson_patch_array_reorder(&ud, aiojson_obj_get(ud.root, "presets"), order, 3, &patches));
  assert(aiojson_patch_set_key(&ud, ud.root, "customScalar", "42", &patches));

  char *patched = NULL;
  size_t patchedLen = 0;
  assert(aiojson_apply(&arena, &ud, &patches, &patched, &patchedLen) == AIOJSON_OK);
  aiojson_patch_free(&patches);

  // Verify unedited lossless artifacts survived byte-for-byte.
  assert(strstr(patched, "\"parentConfig\": \"parent-uuid-01\""));
  assert(strstr(patched, "\"bigId\": 9007199254740993"));
  assert(strstr(patched, "\"negBig\": -9007199254740999"));
  assert(strstr(patched, "\"utf8Esc\": \"Caf\\u00e9 \\uD83D\\uDE80\\/path\""));
  assert(strstr(patched, "\"explicitNull\": null"));
  assert(strstr(patched, "\"futureUnknown\": {\"keepMe\": 1.2500, \"arr\": [3, 1, 2]}"));
  assert(strstr(patched, "9007199254740995"));
  assert(strstr(patched, "\"k\":\"\\u0041\""));
  assert(!strstr(patched, "\"emptyStr\""));

  // Check reordered presets order and array add/remove/replace.
  AioJsonDoc pDoc;
  assert(aiojson_parse(&arena, patched, patchedLen, &pDoc) == AIOJSON_OK);
  const AioJsonNode *presets = aiojson_obj_get(pDoc.root, "presets");
  char t0[32], t1[32], t2[32];
  assert(aiojson_node_str(aiojson_path(presets, "0.type"), t0, sizeof t0) && !strcmp(t0, "mediafusion"));
  assert(aiojson_node_str(aiojson_path(presets, "1.type"), t1, sizeof t1) && !strcmp(t1, "torrentio"));
  assert(aiojson_node_str(aiojson_path(presets, "2.type"), t2, sizeof t2) && !strcmp(t2, "comet"));

  AioJsonPatchList arrPatches;
  aiojson_patch_init(&arrPatches);
  assert(aiojson_patch_array_remove(presets, 1, &arrPatches));
  assert(aiojson_patch_array_insert(&pDoc, presets, 1, "{\"type\":\"inserted\"}", &arrPatches));
  // Replacing and inserting at different elements cleanly:
  aiojson_patch_free(&arrPatches);
  aiojson_patch_init(&arrPatches);
  assert(aiojson_patch_array_replace(presets, 0, "{\"type\":\"replaced\"}", &arrPatches));
  assert(aiojson_patch_array_insert(&pDoc, presets, 3, "{\"type\":\"tail\"}", &arrPatches));
  char *arrOut = NULL; size_t arrOutLen = 0;
  assert(aiojson_apply(&arena, &pDoc, &arrPatches, &arrOut, &arrOutLen) == AIOJSON_OK);
  aiojson_patch_free(&arrPatches);

  AioJsonDoc arrDoc;
  assert(aiojson_parse(&arena, arrOut, arrOutLen, &arrDoc) == AIOJSON_OK);
  assert(aiojson_obj_get(arrDoc.root, "presets")->u.arr.count == 4);
  assert(aiojson_node_str(aiojson_path(arrDoc.root, "presets.0.type"), t0, sizeof t0) && !strcmp(t0, "replaced"));
  assert(aiojson_node_str(aiojson_path(arrDoc.root, "presets.3.type"), t0, sizeof t0) && !strcmp(t0, "tail"));

  // Check PUT /api/v1/user envelope wrapping preserves verbatim userData.
  char *putBody = NULL; size_t putLen = 0;
  assert(aiojson_build_put_body(&arena, patched, patchedLen, &putBody, &putLen));
  assert(!strncmp(putBody, "{\"config\":", 10) && putBody[putLen - 1] == '}');
  assert(strstr(putBody, "9007199254740993"));

  aiojson_arena_free(&arena);
}

static void testReconcileConflictDiffAndUndo(void) {
  AioJsonArena arena;
  assert(aiojson_arena_init(&arena, 256 * 1024));

  const char *r0 =
    "{\"excludeUncached\":false,\"apiKey\":\"REAL_SECRET_KEY\",\"other\":\"keep\","
    "\"big\":9007199254740993,\"parentConfig\":\"p1\"}";
  char *draft = NULL; size_t draftLen = 0;
  assert(aiojson_set_path_raw(&arena, r0, strlen(r0), "excludeUncached", "true", &draft, &draftLen) == AIOJSON_OK);
  assert(aiojson_set_path_raw(&arena, draft, draftLen, "nested.flag", "true", &draft, &draftLen) == AIOJSON_OK);

  const char *paths[] = {"excludeUncached", "nested.flag", "apiKey"};
  AioJsonDoc d0, dDraft;
  assert(aiojson_parse(&arena, r0, strlen(r0), &d0) == AIOJSON_OK);
  assert(aiojson_parse(&arena, draft, draftLen, &dDraft) == AIOJSON_OK);

  // Masked diff must never expose secret values if apiKey were edited.
  char *secretDraft = NULL; size_t secretDraftLen = 0;
  assert(aiojson_set_path_raw(&arena, draft, draftLen, "apiKey", "\"NEW_SECRET\"", &secretDraft, &secretDraftLen) == AIOJSON_OK);
  AioJsonDoc dSec;
  assert(aiojson_parse(&arena, secretDraft, secretDraftLen, &dSec) == AIOJSON_OK);
  AioJsonDiffItem diffs[4];
  int nd = aiojson_diff_paths(&arena, &d0, &dSec, paths, 3, diffs, 4);
  assert(nd == 3);
  assert(!strcmp(diffs[0].path, "excludeUncached") && !strcmp(diffs[0].before, "false") && !strcmp(diffs[0].after, "true"));
  assert(!strcmp(diffs[1].path, "nested.flag") && !strcmp(diffs[1].before, "(ausente)") && !strcmp(diffs[1].after, "true"));
  assert(!strcmp(diffs[2].path, "apiKey") && !strcmp(diffs[2].before, "***") && !strcmp(diffs[2].after, "***"));

  // Reconcile when R1 changed an independent key -> MERGED preserving R1's change and R0's big int.
  const char *r1Other =
    "{\"excludeUncached\":false,\"apiKey\":\"REAL_SECRET_KEY\",\"other\":\"remote_updated\","
    "\"big\":9007199254740993,\"parentConfig\":\"p1\"}";
  char *merged = NULL; size_t mergedLen = 0;
  char conflict[128] = "";
  AioJsonReconcileStatus st = aiojson_reconcile(&arena, r0, strlen(r0), draft, draftLen,
                                                r1Other, strlen(r1Other), paths, 2,
                                                0, conflict, sizeof conflict, &merged, &mergedLen);
  assert(st == AIOJSON_RECONCILE_MERGED);
  assert(strstr(merged, "\"other\":\"remote_updated\""));
  assert(strstr(merged, "\"excludeUncached\":true"));
  assert(strstr(merged, "\"flag\":true"));
  assert(strstr(merged, "9007199254740993"));

  // Conflict when R1 changed the same edited field differently.
  const char *r1Conflict =
    "{\"excludeUncached\":null,\"apiKey\":\"REAL_SECRET_KEY\",\"other\":\"keep\"}";
  st = aiojson_reconcile(&arena, r0, strlen(r0), draft, draftLen,
                         r1Conflict, strlen(r1Conflict), paths, 2,
                         0, conflict, sizeof conflict, &merged, &mergedLen);
  assert(st == AIOJSON_RECONCILE_CONFLICT && !strcmp(conflict, "excludeUncached"));

  // Forced overwrite resolves the touched field but still starts from R1,
  // preserving unrelated server-side edits outside the reviewed paths.
  const char *r1Force =
    "{\"excludeUncached\":null,\"apiKey\":\"REAL_SECRET_KEY\",\"other\":\"remote_updated\",\"big\":9007199254740993}";
  st = aiojson_reconcile(&arena, r0, strlen(r0), draft, draftLen,
                         r1Force, strlen(r1Force), paths, 2,
                         1, conflict, sizeof conflict, &merged, &mergedLen);
  assert(st == AIOJSON_RECONCILE_MERGED);
  assert(strstr(merged, "\"excludeUncached\":true"));
  assert(strstr(merged, "\"other\":\"remote_updated\""));
  assert(strstr(merged, "9007199254740993"));

  // Surgical Undo after independent remote edit on `laterRemote`.
  const char *postSaveR1 =
    "{\"excludeUncached\":true,\"nested\":{\"flag\":true},\"apiKey\":\"REAL_SECRET_KEY\","
    "\"other\":\"remote_updated\",\"laterRemote\":\"must_survive\",\"big\":9007199254740993}";
  char *undone = NULL; size_t undoneLen = 0;
  st = aiojson_reconcile(&arena, draft, draftLen, r0, strlen(r0),
                         postSaveR1, strlen(postSaveR1), paths, 2,
                         0, conflict, sizeof conflict, &undone, &undoneLen);
  assert(st == AIOJSON_RECONCILE_MERGED);
  AioJsonDoc dUndo;
  assert(aiojson_parse(&arena, undone, undoneLen, &dUndo) == AIOJSON_OK);
  int exc = 1;
  assert(aiojson_node_bool(aiojson_obj_get(dUndo.root, "excludeUncached"), &exc) && exc == 0);
  // nested.flag was absent in r0, so restoring r0 removes flag while preserving laterRemote!
  assert(aiojson_path(dUndo.root, "nested.flag") == NULL);
  char later[64];
  assert(aiojson_node_str(aiojson_obj_get(dUndo.root, "laterRemote"), later, sizeof later) && !strcmp(later, "must_survive"));
  int64_t big = 0;
  assert(aiojson_node_int64(&dUndo, aiojson_obj_get(dUndo.root, "big"), &big) && big == 9007199254740993LL);

  // Number precision comparison: 9007199254740993 != 9007199254740992!
  AioJsonDoc da, db;
  const char *ja = "{\"n\":9007199254740993}", *jb = "{\"n\":9007199254740992}";
  assert(aiojson_parse(&arena, ja, strlen(ja), &da) == AIOJSON_OK);
  assert(aiojson_parse(&arena, jb, strlen(jb), &db) == AIOJSON_OK);
  assert(!aiojson_equal(&da, da.root, &db, db.root));

  // Array-indexed path mutation & reconciliation (e.g. presets.0.enabled / presets.1.enabled)
  const char *arrR0 = "{\"presets\":[{\"type\":\"Torrentio\",\"enabled\":true},{\"type\":\"Comet\"}],\"keep\":9007199254740993}";
  char *arrDraft = NULL; size_t arrDraftLen = 0;
  assert(aiojson_set_path_raw(&arena, arrR0, strlen(arrR0), "presets.0.enabled", "false", &arrDraft, &arrDraftLen) == AIOJSON_OK);
  assert(aiojson_set_path_raw(&arena, arrDraft, arrDraftLen, "presets.1.enabled", "false", &arrDraft, &arrDraftLen) == AIOJSON_OK);
  const char *arrPaths[] = {"presets.0.enabled", "presets.1.enabled"};
  const char *arrR1 = "{\"presets\":[{\"type\":\"Torrentio\",\"enabled\":true},{\"type\":\"Comet\"}],\"keep\":9007199254740993,\"remoteAdd\":42}";
  char *arrMerged = NULL; size_t arrMergedLen = 0;
  assert(aiojson_reconcile(&arena, arrR0, strlen(arrR0), arrDraft, arrDraftLen,
                           arrR1, strlen(arrR1), arrPaths, 2,
                           0, conflict, sizeof conflict, &arrMerged, &arrMergedLen) == AIOJSON_RECONCILE_MERGED);
  AioJsonDoc dArr;
  assert(aiojson_parse(&arena, arrMerged, arrMergedLen, &dArr) == AIOJSON_OK);
  int b0 = 1, b1 = 1;
  assert(aiojson_node_bool(aiojson_path(dArr.root, "presets.0.enabled"), &b0) && b0 == 0);
  assert(aiojson_node_bool(aiojson_path(dArr.root, "presets.1.enabled"), &b1) && b1 == 0);
  assert(aiojson_obj_get(dArr.root, "remoteAdd") != NULL);

  // Remote reorder: indexed preset edits are re-anchored by stable instanceId.
  const char *ord0 = "{\"presets\":[{\"instanceId\":\"a\",\"enabled\":true},{\"instanceId\":\"b\",\"enabled\":true}]}";
  const char *ordD = "{\"presets\":[{\"instanceId\":\"a\",\"enabled\":false},{\"instanceId\":\"b\",\"enabled\":true}]}";
  const char *ord1 = "{\"presets\":[{\"instanceId\":\"b\",\"enabled\":true},{\"instanceId\":\"a\",\"enabled\":true}]}";
  const char *ordPaths[] = {"presets.0.enabled"};
  char *ordMerged = NULL; size_t ordMergedLen = 0; char ordConflict[128];
  assert(aiojson_reconcile(&arena, ord0, strlen(ord0), ordD, strlen(ordD), ord1, strlen(ord1),
                           ordPaths, 1, 0, ordConflict, sizeof ordConflict, &ordMerged, &ordMergedLen) == AIOJSON_RECONCILE_MERGED);
  AioJsonDoc ordDoc;
  assert(aiojson_parse(&arena, ordMerged, ordMergedLen, &ordDoc) == AIOJSON_OK);
  int ordB = 0, ordA = 0;
  assert(aiojson_node_bool(aiojson_path(ordDoc.root, "presets.0.enabled"), &ordB) && ordB == 1);
  assert(aiojson_node_bool(aiojson_path(ordDoc.root, "presets.1.enabled"), &ordA) && ordA == 0);

  // Local reorder + rename: parent array already carries the child edit; never write it again at the old index.
  const char *lr0 = "{\"presets\":[{\"instanceId\":\"a\",\"enabled\":true,\"options\":{\"name\":\"A\"}},{\"instanceId\":\"b\",\"enabled\":true,\"options\":{\"name\":\"B\"}}]}";
  const char *lrD = "{\"presets\":[{\"instanceId\":\"b\",\"enabled\":true,\"options\":{\"name\":\"B-renamed\"}},{\"instanceId\":\"a\",\"enabled\":true,\"options\":{\"name\":\"A\"}}]}";
  const char *lrPaths[] = {"presets", "presets.0.options.name"};
  char *lrMerged = NULL; size_t lrLen = 0;
  assert(aiojson_reconcile(&arena, lr0, strlen(lr0), lrD, strlen(lrD), lr0, strlen(lr0),
                           lrPaths, 2, 0, NULL, 0, &lrMerged, &lrLen) == AIOJSON_RECONCILE_CLEAN);
  AioJsonDoc lrDoc; assert(aiojson_parse(&arena, lrMerged, lrLen, &lrDoc) == AIOJSON_OK);
  char lrName[32] = "";
  assert(aiojson_node_str(aiojson_path(lrDoc.root, "presets.0.options.name"), lrName, sizeof lrName) && !strcmp(lrName, "B-renamed"));
  memset(lrName, 0, sizeof lrName);
  assert(aiojson_node_str(aiojson_path(lrDoc.root, "presets.1.options.name"), lrName, sizeof lrName) && !strcmp(lrName, "A"));

  // Array raw wrappers + nested secret redaction (all Wave 4 secret keys) + userData/format envelopes.
  const char *w4R0 =
    "{\"services\":[{\"id\":\"torbox\",\"enabled\":true,\"credentials\":{\"apiKey\":\"TOP_TB_SECRET\",\"auth\":\"AUTH_HDR\"}}],"
    "\"rpdbApiKey\":\"RPDB_SECRET\",\"topPosterApiKey\":\"TP_SECRET\",\"tmdbAccessToken\":\"TMDB_SECRET\","
    "\"cookie\":\"SESS_COOKIE_SECRET\",\"secret\":\"GEN_SECRET\",\"auth\":\"BASIC_AUTH_SECRET\","
    "\"author\":\"not-secret\",\"unknownV238\":{\"keep\":9007199254740993}}";
  char *w4D = NULL; size_t w4DL = 0;
  assert(aiojson_arr_insert_raw(&arena, w4R0, strlen(w4R0), "services", 1,
         "{\"id\":\"realdebrid\",\"enabled\":true,\"credentials\":{\"token\":\"RD_SECRET\"}}", &w4D, &w4DL) == AIOJSON_OK);
  assert(aiojson_arr_insert_raw(&arena, w4D, w4DL, "sortCriteria.global", 0,
         "{\"key\":\"cached\",\"direction\":\"desc\"}", &w4D, &w4DL) == AIOJSON_OK);
  const size_t sw[2] = {1, 0};
  assert(aiojson_arr_reorder_raw(&arena, w4D, w4DL, "services", sw, 2, &w4D, &w4DL) == AIOJSON_OK);
  assert(aiojson_arr_remove_raw(&arena, w4D, w4DL, "services", 1, &w4D, &w4DL) == AIOJSON_OK);
  assert(aiojson_set_path_raw(&arena, w4D, w4DL, "rpdbApiKey", "\"RPDB_NEW\"", &w4D, &w4DL) == AIOJSON_OK);
  assert(aiojson_set_path_raw(&arena, w4D, w4DL, "topPosterApiKey", "\"TP_NEW\"", &w4D, &w4DL) == AIOJSON_OK);
  assert(aiojson_set_path_raw(&arena, w4D, w4DL, "tmdbAccessToken", "\"TMDB_NEW\"", &w4D, &w4DL) == AIOJSON_OK);
  assert(aiojson_set_path_raw(&arena, w4D, w4DL, "cookie", "\"CK_NEW\"", &w4D, &w4DL) == AIOJSON_OK);
  assert(aiojson_set_path_raw(&arena, w4D, w4DL, "secret", "\"SEC_NEW\"", &w4D, &w4DL) == AIOJSON_OK);
  assert(aiojson_set_path_raw(&arena, w4D, w4DL, "auth", "\"AUTH_NEW\"", &w4D, &w4DL) == AIOJSON_OK);
  assert(aiojson_set_path_raw(&arena, w4D, w4DL, "author", "\"Alice\"", &w4D, &w4DL) == AIOJSON_OK);
  AioJsonDoc w0Doc, wDDoc;
  assert(aiojson_parse(&arena, w4R0, strlen(w4R0), &w0Doc) == AIOJSON_OK);
  assert(aiojson_parse(&arena, w4D, w4DL, &wDDoc) == AIOJSON_OK);
  const char *w4Paths[] = {"services", "rpdbApiKey", "topPosterApiKey", "tmdbAccessToken", "cookie", "secret", "auth", "author", "sortCriteria.global"};
  AioJsonDiffItem wDiffs[10];
  int wn = aiojson_diff_paths(&arena, &w0Doc, &wDDoc, w4Paths, 9, wDiffs, 10);
  assert(wn == 9);
  for (int i = 0; i < wn; i++) {
    assert(!strstr(wDiffs[i].before, "SECRET") && !strstr(wDiffs[i].after, "SECRET"));
    assert(!strstr(wDiffs[i].before, "RPDB_NEW") && !strstr(wDiffs[i].after, "RPDB_NEW"));
    assert(!strstr(wDiffs[i].before, "TP_NEW") && !strstr(wDiffs[i].after, "TP_NEW"));
    assert(!strstr(wDiffs[i].before, "TMDB_NEW") && !strstr(wDiffs[i].after, "TMDB_NEW"));
    assert(!strstr(wDiffs[i].before, "CK_NEW") && !strstr(wDiffs[i].after, "CK_NEW"));
    assert(!strstr(wDiffs[i].before, "SEC_NEW") && !strstr(wDiffs[i].after, "SEC_NEW"));
    assert(!strstr(wDiffs[i].before, "AUTH_NEW") && !strstr(wDiffs[i].after, "AUTH_NEW"));
    assert(!strstr(wDiffs[i].before, "AUTH_HDR") && !strstr(wDiffs[i].after, "AUTH_HDR"));
  }
  assert(!strcmp(wDiffs[7].path, "author") && !strcmp(wDiffs[7].after, "\"Alice\""));
  assert(strstr(w4D, "9007199254740993"));
  char *udBody = NULL, *fmtBody = NULL; size_t udLen = 0, fmtLen = 0;
  assert(aiojson_build_user_data_body(&arena, w4D, w4DL, &udBody, &udLen));
  assert(!strncmp(udBody, "{\"userData\":", 12) && udBody[udLen - 1] == '}');
  assert(aiojson_build_format_body(&arena, w4D, w4DL, "{\"addon\":\"T\"}", 13, &fmtBody, &fmtLen));
  assert(strstr(fmtBody, "{\"stream\":{\"addon\":\"T\"},\"context\":{\"userData\":") && strstr(fmtBody, "\"userData\":"));
  const char *opUd = "{\"variants\":[{\"name\":\"TV\",\"enabled\":true}],\"healthChecks\":[{\"id\":\"main\",\"url\":\"https://health.invalid\"}],\"syncedIncludedRegexUrls\":[\"https://re.invalid/a.json\"],\"syncedPreferredStreamExpressionUrls\":[\"https://sel.invalid/b.json\"]}";
  char *varBody = NULL, *healthBody = NULL, *syncBody = NULL; size_t varLen = 0, healthLen = 0, syncLen = 0;
  assert(aiojson_build_variants_eval_body(&arena, opUd, strlen(opUd), &varBody, &varLen));
  assert(strstr(varBody, "\"variants\":[") && strstr(varBody, "\"healthChecks\":[") && !strstr(varBody, "\"userData\":"));
  assert(aiojson_build_health_test_body(&arena, opUd, strlen(opUd), &healthBody, &healthLen));
  assert(!strcmp(healthBody, "{\"id\":\"main\",\"url\":\"https://health.invalid\"}"));
  assert(aiojson_build_sync_resolve_body(&arena, opUd, strlen(opUd), &syncBody, &syncLen));
  assert(strstr(syncBody, "\"regexUrls\":[\"https://re.invalid/a.json\"]") && strstr(syncBody, "\"selUrls\":[\"https://sel.invalid/b.json\"]") && !strstr(syncBody, "\"userData\":"));

  aiojson_arena_free(&arena);
}

static void testBoundedArenaLimit(void) {
  AioJsonArena tiny;
  assert(aiojson_arena_init(&tiny, 128));
  const char *bigJson = "{\"k\":\"abcdefghijklmnopqrstuvwxyz0123456789abcdefghijklmnopqrstuvwxyz\"}";
  AioJsonDoc doc;
  assert(aiojson_parse(&tiny, bigJson, strlen(bigJson), &doc) == AIOJSON_ERR_LIMIT);
  aiojson_arena_free(&tiny);
}

int main(void) {
  testLosslessParseAndDuplicates();
  testSpanPatchingPreservesLossless();
  testReconcileConflictDiffAndUndo();
  testBoundedArenaLimit();
  puts("aiojson: lossless span patches, duplicate key check, >2^53 int64, conflict/undo, bounded arena PASS");
  return 0;
}
