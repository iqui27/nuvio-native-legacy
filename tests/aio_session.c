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

static void testIdentitySubpathAndVariants(void) {
  AioIdentidade id;
  char base[1024], auth[2048], orig[256];

  assert(aio_url("https://proxy.example:8443/aio/stremio/u-123/tok/manifest.json", orig, sizeof orig));
  assert(!strcmp(orig, "https://proxy.example:8443"));

  assert(aio_api_base("https://proxy.example:8443/aio/stremio/u-123/tok/manifest.json", base, sizeof base));
  assert(!strcmp(base, "https://proxy.example:8443/aio"));

  assert(aio_autorizacao("https://proxy.example:8443/aio/stremio/uuid/token/manifest.json", auth, sizeof auth));
  assert(!strcmp(auth, "Authorization: Basic dXVpZDp0b2tlbg=="));

  assert(aio_autorizacao("https://proxy.example/aio/stremio/uuid/token/v/tv/manifest.json?v=hdr", auth, sizeof auth));
  assert(!strcmp(auth, "Authorization: Basic dXVpZDp0b2tlbg=="));

  assert(!aio_autorizacao("https://proxy.example/aio/stremio/u/myalias/manifest.json", auth, sizeof auth));

  assert(aio_identidade_url("https://proxy.example/sub/proxy/stremio/u/fam-tv/v/4k-dv/manifest.json", &id));
  assert(!strcmp(id.origin, "https://proxy.example"));
  assert(!strcmp(id.api_base, "https://proxy.example/sub/proxy"));
  assert(id.has_subpath == 1 && id.is_alias == 1 && !id.is_embedded);
  assert(!strcmp(id.config_id, "fam-tv"));
  assert(!strcmp(id.variant, "4k-dv"));

  assert(aio_identidade_url("https://inst.invalid/stremio/01234567/tok/manifest.json?v=anime%20sub", &id));
  assert(!strcmp(id.origin, "https://inst.invalid"));
  assert(!strcmp(id.api_base, "https://inst.invalid"));
  assert(!id.has_subpath && !id.is_alias && !id.is_embedded);
  assert(!strcmp(id.config_id, "01234567"));
  assert(!strcmp(id.variant, "anime sub"));

  // Embedded config after reverse-proxy subpath must keep subpath and flag embedded without exposing secret tokens.
  assert(aio_identidade_url("https://proxy.example/aio/eyJleGNsdWRlVW5jYWNoZWQiOnRydWV9/manifest.json", &id));
  assert(!strcmp(id.api_base, "https://proxy.example/aio"));
  assert(id.has_subpath == 1 && id.is_embedded == 1);

  assert(aio_url_mesma_origem("HTTPS://Proxy.Example/aio", "https://proxy.example/other"));
  assert(!aio_url_mesma_origem("https://proxy.example", "https://proxy.example:8443"));
  assert(!aio_url_mesma_origem("https://proxy.example", "http://proxy.example"));
}

static void testSearchPreservedAcrossStream(void) {
  AioSnapshot *s = calloc(1, sizeof *s);
  assert(s);
  const char *searchPayload =
    "{\"success\":true,\"data\":{\"statistics\":["
    "{\"title\":\"🟢 [Torrentio RD] Scrape Summary\",\"description\":\"✔ Status : SUCCESS\\n📦 Streams : 42\\n⏱️ Time : 95.00ms\\n\"}"
    "],\"errors\":[{\"title\":\"Comet\",\"description\":\"Timeout\"}],\"filtered\":5}}";
  aio_search(s, searchPayload);
  assert(s->search == 1 && s->evidencias == 2 && s->estatisticas == 1 && s->erros == 1 && s->filtrados == 5);

  const char *streamPayload =
    "{\"streams\":[{\"name\":\"Movie 1080p\",\"url\":\"https://cdn.invalid/v.mp4\"},"
    "{\"streamData\":{\"type\":\"statistic\"},\"name\":\"⏱️ Pipeline Timing\",\"description\":\"📥 Fetch: 50ms\\n⏱️ Total: ~120ms\"}]}";
  aio_resultados(s, streamPayload);
  assert(s->resultados == 1 && s->playable == 1);
  // Search evidence MUST NOT be zeroed by aio_resultados!
  assert(s->evidencias == 3);
  assert(s->evidencia[0].streams == 42 && s->evidencia[1].erro == 1 && s->evidencia[2].kind == AIO_PIPELINE);
  assert(s->estatisticas == 2 && s->erros == 1 && s->filtrados == 5);
  free(s);
}

static void testCookieJarAndSessionLifecycle(const char *tlsBase, const char *caPath) {
  // 1. Cookie jar unit guarantees: HTTP rejected, subpath/origin/scope isolated.
  assert(!rede_aio_sessao_definir("acc1|p1|cfg1", "http://inst.invalid/aio/api/v1/user/session", "tok1", 60));
  assert(rede_aio_sessao_definir("acc1|p1|cfg1", "https://inst.invalid/aio/api/v1/user/session", "tok1", 60));
  char hdr[600];
  assert(rede_aio_sessao_cabecalho("acc1|p1|cfg1", "https://inst.invalid/aio/api/v1/user?raw=true", hdr, sizeof hdr));
  assert(!strcmp(hdr, "Cookie: aiostreams.config-session=tok1"));
  assert(!rede_aio_sessao_cabecalho("acc1|p2|cfg1", "https://inst.invalid/aio/api/v1/user?raw=true", hdr, sizeof hdr));
  assert(!rede_aio_sessao_cabecalho("acc1|p1|cfg1", "https://inst.invalid/other/api/v1/user", hdr, sizeof hdr));
  assert(!rede_aio_sessao_cabecalho("acc1|p1|cfg1", "https://evil.invalid/aio/api/v1/user", hdr, sizeof hdr));
  rede_aio_sessao_limpar(NULL);

  // 2. End-to-end TLS session against real server + Set-Cookie + raw GET + PUT + DELETE.
  if (!tlsBase || !caPath) return;
  char url[1024];
  RedeResposta r = {0};

  // POST /api/v1/user (create new config)
  char *createBody = NULL; size_t createLen = 0;
  assert(aio_user_create_body("{\"excludeUncached\":false}", "SecretPass!99", &createBody, &createLen));
  snprintf(url, sizeof url, "%s/aio/api/v1/user", tlsBase);
  const char *createHdrs[] = {"Content-Type: application/json", "Cache-Control: no-store", NULL};
  RedePedido pCreate = {
    .url = url, .metodo = "POST", .cabecalhos = createHdrs,
    .corpo = createBody, .n_corpo = createLen, .prazo_ms = 5000, .seguir = 0, .ca_arquivo = caPath
  };
  assert(rede_pedir(&pCreate, &r) && r.status == 200);
  char newUuid[64] = "";
  assert(aio_user_created_info(r.corpo, newUuid, sizeof newUuid) && !strcmp(newUuid, "created-uuid-1"));
  rede_resposta_limpar(&r);
  free(createBody);

  // POST /api/v1/user/session (remember:false) -> Set-Cookie captured in volatile RAM jar for scope!
  snprintf(url, sizeof url, "%s/aio/api/v1/user/session", tlsBase);
  const char *sessHdrs[] = {
    "Authorization: Basic Y3JlYXRlZC11dWlkLTE6U2VjcmV0UGFzcyE5OQ==",
    "Content-Type: application/json",
    "X-Nuvio-Aio-Scope: acctA|prof1|inst1",
    NULL
  };
  const char *sessBody = "{\"remember\":false}";
  RedePedido pSess = {
    .url = url, .metodo = "POST", .cabecalhos = sessHdrs,
    .corpo = sessBody, .n_corpo = strlen(sessBody), .prazo_ms = 5000, .seguir = 0, .ca_arquivo = caPath
  };
  assert(rede_pedir(&pSess, &r) && r.status == 200);
  // X-Nuvio-Aio-Scope must NEVER leak on wire!
  assert(!strstr(r.corpo, "X-Nuvio-Aio-Scope"));
  rede_resposta_limpar(&r);

  // Follow-up GET /api/v1/user?raw=true with NO Authorization header -> uses volatile RAM cookie!
  snprintf(url, sizeof url, "%s/aio/api/v1/user?raw=true", tlsBase);
  const char *getHdrs[] = {"X-Nuvio-Aio-Scope: acctA|prof1|inst1", NULL};
  RedePedido pGet = { .url = url, .cabecalhos = getHdrs, .prazo_ms = 5000, .seguir = 0, .ca_arquivo = caPath };
  assert(rede_pedir(&pGet, &r) && r.status == 200 && strstr(r.corpo, "\"userData\""));
  rede_resposta_limpar(&r);

  // Different profile scope gets NO cookie -> 401!
  const char *otherHdrs[] = {"X-Nuvio-Aio-Scope: acctA|prof2|inst1", NULL};
  RedePedido pOther = { .url = url, .cabecalhos = otherHdrs, .prazo_ms = 5000, .seguir = 0, .ca_arquivo = caPath };
  assert(rede_pedir(&pOther, &r) && r.status == 401);
  rede_resposta_limpar(&r);

  // DELETE /api/v1/user/session + immediate wipe
  snprintf(url, sizeof url, "%s/aio/api/v1/user/session", tlsBase);
  RedePedido pDel = { .url = url, .metodo = "DELETE", .cabecalhos = getHdrs, .prazo_ms = 5000, .seguir = 0, .ca_arquivo = caPath };
  assert(rede_pedir(&pDel, &r) && r.status == 200);
  rede_resposta_limpar(&r);
  rede_aio_sessao_limpar("acctA|prof1|inst1");

  snprintf(url, sizeof url, "%s/aio/api/v1/user?raw=true", tlsBase);
  assert(rede_pedir(&pGet, &r) && r.status == 401);
  rede_resposta_limpar(&r);
}

int main(int argc, char **argv) {
  testIdentitySubpathAndVariants();
  testSearchPreservedAcrossStream();
  testCookieJarAndSessionLifecycle(argc > 1 ? argv[1] : NULL, argc > 2 ? argv[2] : NULL);
  puts("aio_session: subpath, variants, /search preservation, cookie jar RAM isolation and session lifecycle PASS");
  return 0;
}
