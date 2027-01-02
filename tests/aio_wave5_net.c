// Real HTTP+TLS integration check for Wave 5 endpoints and forced proxy mode.
#include "aiostreams.h"
#include "aiojson.h"
#include "rede.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void fetch(const char *method, const char *url, const char *caFile,
                  const char *bodyJson, int *outStatus, char **outBody) {
  const char *hdrs[3];
  int hn = 0;
  if (bodyJson) hdrs[hn++] = "Content-Type: application/json";
  hdrs[hn] = NULL;
  RedePedido req = {
    .url = url,
    .metodo = method,
    .cabecalhos = hdrs,
    .corpo = bodyJson,
    .n_corpo = bodyJson ? strlen(bodyJson) : 0,
    .prazo_ms = 5000,
    .ca_arquivo = caFile,
    .seguir = 0
  };
  RedeResposta resp = {0};
  int rc = rede_pedir(&req, &resp);
  assert(rc == 1);
  if (outStatus) *outStatus = resp.status;
  if (outBody) *outBody = resp.corpo; else free(resp.corpo);
  free(resp.cabecalhos);
}

int main(int argc, char **argv) {
  assert(argc >= 3);
  const char *baseUrl = argv[1];
  const char *caFile = argv[2][0] ? argv[2] : NULL;
  char url[1024];
  int st = 0;
  char *body = NULL;

  snprintf(url, sizeof url, "%s/api/v1/status", baseUrl);
  fetch("GET", url, caFile, NULL, &st, &body);
  assert(st == 200 && body);
  AioStatusCatalog *sc = calloc(1, sizeof *sc);
  assert(sc);
  assert(aio_status_catalog(body, sc) && sc->loaded);
  assert(sc->proxyEnabled == 1 && sc->proxyForced == 0 && !strcmp(sc->forcedProxyId, "mediaflow"));
  free(body);
  free(sc);

  snprintf(url, sizeof url, "%s/api/v1/community/templates", baseUrl);
  fetch("GET", url, caFile, NULL, &st, &body);
  assert(st == 200 && body);
  AioCommunityList *cl = calloc(1, sizeof *cl);
  assert(cl);
  assert(aio_parse_community_list(body, cl) && cl->ok && !strcmp(cl->kind, "templates") && cl->count >= 2);
  assert(cl->items[0].hasConfig && strstr(cl->items[0].configJson, "\"formatter\""));
  assert(strstr(cl->items[0].configJson, "MUST_NOT_BE_IMPORTED"));
  free(body);
  free(cl);

  snprintf(url, sizeof url, "%s/api/v1/analytics", baseUrl);
  fetch("GET", url, caFile, NULL, &st, &body);
  assert(st == 200 && body && strstr(body, "\"success\": true"));
  free(body);

  AioJsonArena arena;
  assert(aiojson_arena_init(&arena, AIOJSON_DEFAULT_ARENA_CAP));
  const char udJson[] =
    "{\"syncedIncludedRegexUrls\":[\"https://filters.invalid/hdr.json\"],"
    "\"variants\":[{\"name\":\"Living Room TV\",\"condition\":\"true\",\"enabled\":true},"
    "{\"name\":\"Mobile\",\"condition\":\"false\",\"enabled\":false}]}";
  char *reqBody = NULL;
  size_t reqLen = 0;
  assert(aiojson_build_sync_resolve_body(&arena, udJson, sizeof udJson - 1, &reqBody, &reqLen));

  snprintf(url, sizeof url, "%s/api/v1/sync/resolve", baseUrl);
  fetch("POST", url, caFile, reqBody, &st, &body);
  assert(st == 200 && body);
  AioSyncResolveResult *sr = calloc(1, sizeof *sr);
  assert(sr);
  assert(aio_parse_sync_resolve(body, sr) && sr->ok && sr->resolved == 1 && sr->count == 2 && sr->nItems >= 2);
  free(body);
  free(sr);

  aiojson_arena_reset(&arena);
  assert(aiojson_build_variants_eval_body(&arena, udJson, sizeof udJson - 1, &reqBody, &reqLen));
  snprintf(url, sizeof url, "%s/api/v1/user/variants/evaluate", baseUrl);
  fetch("POST", url, caFile, reqBody, &st, &body);
  assert(st == 200 && body);
  AioVariantsEvalResult *vr = calloc(1, sizeof *vr);
  assert(vr);
  assert(aio_parse_variants_eval(body, vr) && vr->ok && !strcmp(vr->matchedName, "Living Room TV") && vr->count == 2);
  assert(vr->items[0].matched == 1 && vr->items[1].matched == 0);
  free(body);
  free(vr);
  aiojson_arena_free(&arena);

  if (argc >= 5 && argv[3][0]) {
    const char *forcedUrl = argv[3];
    const char *forcedCa = argv[4][0] ? argv[4] : NULL;
    snprintf(url, sizeof url, "%s/api/v1/status", forcedUrl);
    fetch("GET", url, forcedCa, NULL, &st, &body);
    assert(st == 200 && body);
    AioStatusCatalog *fsc = calloc(1, sizeof *fsc);
    assert(fsc);
    assert(aio_status_catalog(body, fsc) && fsc->loaded && fsc->proxyForced == 1 && !strcmp(fsc->forcedProxyId, "mediaflow"));
    free(body);
    free(fsc);
  }

  puts("aio_wave5_net: live HTTP+TLS mock server E2E (sync/resolve, variants/evaluate, community, analytics, forced-proxy) PASS");
  return 0;
}
