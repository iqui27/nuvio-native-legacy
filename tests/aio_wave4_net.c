// Real HTTP+TLS integration check between C parsers/rede_pedir and tests/aio_mock_server.py.
#include "aiostreams.h"
#include "aiojson.h"
#include "rede.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int rede_aio_sessao_definir(const char *escopo, const char *url, const char *valor, int maxAgeSeg);
int rede_aio_sessao_cabecalho(const char *escopo, const char *url, char *dst, size_t n);
void rede_aio_sessao_limpar(const char *escopo);

static void fetch(const char *method, const char *url, const char *caFile,
                  const char *scope, const char *auth, const char *bodyJson,
                  int *outStatus, char **outBody, char **outHdr) {
  const char *hdrs[6]; int hn = 0;
  char scHdr[128] = "";
  if (auth && *auth) hdrs[hn++] = auth;
  if (scope && *scope) {
    snprintf(scHdr, sizeof scHdr, "X-Nuvio-Aio-Scope: %s", scope);
    hdrs[hn++] = scHdr;
  }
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
  if (rc != 1) {
    fprintf(stderr, "rede_pedir failed: method=%s rc=%d erro=%d curl=%d url=%s\n",
            method ? method : "GET", rc, (int)resp.erro, resp.curl_erro, url);
  }
  assert(rc == 1);
  if (outStatus) *outStatus = resp.status;
  if (outBody) *outBody = resp.corpo; else free(resp.corpo);
  if (outHdr) *outHdr = resp.cabecalhos; else free(resp.cabecalhos);
}

int main(int argc, char **argv) {
  assert(argc >= 3);
  const char *baseUrl = argv[1];
  const char *caFile = argv[2][0] ? argv[2] : NULL;
  char url[1024];
  int st = 0; char *body = NULL;

  snprintf(url, sizeof url, "%s/api/v1/status", baseUrl);
  fetch("GET", url, caFile, NULL, NULL, NULL, &st, &body, NULL);
  assert(st == 200 && body);
  AioStatusCatalog *sc = calloc(1, sizeof *sc); assert(sc);
  assert(aio_status_catalog(body, sc) && sc->loaded && !strcmp(sc->version, "2.38.1"));
  assert(sc->nPresets == 3 && sc->nServices == 4 && sc->maxAddons == 25);
  free(body); free(sc);

  // Create user -> session -> fetch raw -> PUT lossless patch -> DELETE session
  char *cBody = NULL; size_t cLen = 0;
  const char initCfg[] = "{\"presets\":[{\"type\":\"torrentio\",\"enabled\":true}],"
    "\"healthChecks\":[{\"id\":\"check1\",\"url\":\"https://addon.invalid/manifest.json\"}],"
    "\"keepUnknown\":{\"big\":9007199254740993}}";
  assert(aio_user_create_body(initCfg, "pw-live-test", &cBody, &cLen));
  snprintf(url, sizeof url, "%s/api/v1/user", baseUrl);
  fetch("POST", url, caFile, NULL, NULL, cBody, &st, &body, NULL);
  free(cBody);
  assert(st == 201 && body);
  char newUuid[128] = "";
  assert(aio_user_created_info(body, newUuid, sizeof newUuid));
  free(body);

  char creds[256], basicHdr[512];
  snprintf(creds, sizeof creds, "%s:pw-live-test", newUuid);
  assert(aio_basic(creds, basicHdr, sizeof basicHdr));
  snprintf(url, sizeof url, "%s/api/v1/user/session", baseUrl);
  fetch("POST", url, caFile, "scope-w4", basicHdr, "{\"remember\":false}", &st, &body, NULL);
  assert(st == 200 && aio_session_response_valid(body));
  free(body);

  snprintf(url, sizeof url, "%s/api/v1/user?raw=true", baseUrl);
  fetch("GET", url, caFile, "scope-w4", NULL, NULL, &st, &body, NULL);
  assert(st == 200 && body && strstr(body, "9007199254740993"));
  free(body);

  AioJsonArena arena;
  assert(aiojson_arena_init(&arena, AIOJSON_DEFAULT_ARENA_CAP));
  char *patched = NULL; size_t patchedLen = 0;
  assert(aiojson_set_path_raw(&arena, initCfg, sizeof initCfg - 1, "posterService", "\"rpdb\"", &patched, &patchedLen) == AIOJSON_OK);
  char *putBody = NULL; size_t putLen = 0;
  assert(aiojson_build_put_body(&arena, patched, patchedLen, &putBody, &putLen));
  fetch("PUT", url, caFile, "scope-w4", NULL, putBody, &st, &body, NULL);
  assert(st == 200 && aio_session_response_valid(body));
  free(body);

  // Catalogs, Format, Health test over TLS against live mock server
  char *udReq = NULL; size_t udLen = 0;
  assert(aiojson_build_user_data_body(&arena, patched, patchedLen, &udReq, &udLen));
  snprintf(url, sizeof url, "%s/api/v1/catalogs", baseUrl);
  fetch("POST", url, caFile, "scope-w4", NULL, udReq, &st, &body, NULL);
  assert(st == 200 && body);
  AioRemoteCatalogList *rc = calloc(1, sizeof *rc); assert(rc);
  assert(aio_parse_catalogs(body, rc) && rc->count >= 2);
  free(body); free(rc);

  char *healthReq = NULL;
  assert(aiojson_build_health_test_body(&arena, patched, patchedLen, &healthReq, NULL));
  snprintf(url, sizeof url, "%s/api/v1/user/health-checks/test", baseUrl);
  fetch("POST", url, caFile, "scope-w4", NULL, healthReq, &st, &body, NULL);
  assert(st == 200 && body);
  AioHealthResult *hr = calloc(1, sizeof *hr); assert(hr);
  assert(aio_parse_health_test(body, hr) && hr->count == 1 && hr->passed == 1);
  free(body); free(hr);

  const char sampleStream[] = "{\"name\":\"4K Remux\",\"parsedFile\":{\"resolution\":\"2160p\",\"encode\":\"HEVC\"}}";
  char *fmtReq = NULL; size_t fmtLen = 0;
  assert(aiojson_build_format_body(&arena, patched, patchedLen, sampleStream, sizeof sampleStream - 1, &fmtReq, &fmtLen));
  snprintf(url, sizeof url, "%s/api/v1/format", baseUrl);
  fetch("POST", url, caFile, "scope-w4", NULL, fmtReq, &st, &body, NULL);
  assert(st == 200 && body);
  AioFormatPreview fp;
  assert(aio_parse_format_preview(body, &fp) && fp.ok && strstr(fp.name, "2160p"));
  free(body);

  snprintf(url, sizeof url, "%s/api/v1/user/session", baseUrl);
  fetch("DELETE", url, caFile, "scope-w4", NULL, NULL, &st, &body, NULL);
  assert(st == 200);
  free(body);
  rede_aio_sessao_limpar("scope-w4");
  aiojson_arena_free(&arena);
  puts("aio_wave4_net: live HTTP+TLS mock server E2E (status/user/session/catalogs/format/health/PUT/logout) PASS");
  return 0;
}
