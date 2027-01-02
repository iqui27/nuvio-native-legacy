// Os tres resolvedores de debrid (Real-Debrid, TorBox, Premiumize) contra uma
// rede FALSA que devolve o formato de resposta de cada API, e o parser
// aceitando torrent sem url. Sem SDL, sem rede.
//
// A rede falsa DESPACHA PELA ROTA em vez de responder sempre a mesma coisa:
// e o unico jeito de o teste provar que cada servico foi pelo caminho certo —
// checkcached antes de createtorrent no TorBox, cache/check antes de directdl
// no Premiumize — e nao so que "alguma coisa devolveu uma URL".
//
// STDOUT E CAPTURADO durante os testes e conferido no fim: nenhuma das tres
// chaves pode aparecer no que o app imprime. As mensagens de progresso do
// proprio teste saem por stderr, que nao e capturado.
#include "../src/debrid.h"
#include "../src/idbase.h"
#include "../src/streams.h"
#include "../src/rede.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>
#include <fcntl.h>
#include <time.h>

static time_t contaAgora = 1800000000;
time_t debrid_test_time(time_t *dst) {
  if (dst) *dst = contaAgora;
  return contaAgora;
}

#define K_RD "CHAVE-RD-SEGREDO-1"
#define K_TB "CHAVE-TB-SEGREDO-2"
#define K_TB_B "OUTRA-CHAVE-TB-DETALHE"
#define K_PM "CHAVE-PM-SEGREDO-3"
#define K_AD "CHAVE-AD-SEGREDO-4"
#define K_AD_LOCAL "CHAVE-AD-LOCAL-5"

#define OK(s) fprintf(stderr, "ok  %s\n", s)

// ---------------------------------------------------------------- rede falsa

static int   pmEmCache = 1, tbEmCache = 1;     // o que a consulta de cache diz
static char  corpoSelectRD[100];               // files=<id> do Real-Debrid
static char  corpoAddRD[4096];                 // magnet=<...> do addMagnet
static char  ctCriarTB[120];                   // Content-Type do createtorrent
static char  urlRequestdl[900];                // a URL com o token na query
static char  corpoCacheCheckPM[600], corpoDirectdlPM[600];
static int   bateuTB[4];        // checkcached, createtorrent, mylist, requestdl
static int restaurando, controles, criacoesFixas;
static int   bateuPM[2];        // cache/check, directdl
static int   loteTB, lotePM;    // list cache checks
static int   bateuRDUnrestrict, rdListas, adListas;
static char  corpoUnrestrictRD[2000];
static int   pedidosServico[DEBRID_N];
static int contaModo, contaPedidos[3]; // 0 active, 1 expired, 2 bad key, 3 malformed, 4 offline, 5 free
static int contaTrocarChave, contaTrocarPerfil;
static char *contaResposta(int q, const char *const *cab, const char *corpo, int *st) {
  static const char *ids[] = { "rd", "tb", "pm" };
  static const char *modos[] = { "active", "expired", "badkey", "", "", "free" };
  char caminho[160], b[1024]; size_t n; FILE *f;
  contaPedidos[q]++;
  if (contaTrocarChave) {
    contaTrocarChave = 0;
    debrid_definir_chave(debrid_servico_id(q), q == DEBRID_RD ? K_RD "2" : q == DEBRID_TB ? K_TB "2" : K_PM "2");
  }
  if (contaTrocarPerfil) {
    contaTrocarPerfil = 0;
    debrid_abrir_sessao(42);
  }
  if (q == DEBRID_PM) assert(corpo && strstr(corpo, "apikey=" K_PM));
  else assert(cab && cab[0] && strstr(cab[0], q == DEBRID_RD ? K_RD : K_TB));
  if (contaModo == 4) { *st = 0; return NULL; }
  if (contaModo == 3) return strdup("{}");
  snprintf(caminho, sizeof caminho, "tests/fixtures/debrid-account/%s-%s.json", ids[q], modos[contaModo]);
  f = fopen(caminho, "r"); assert(f);
  n = fread(b, 1, sizeof b - 1, f); b[n] = 0; fclose(f);
  *st = contaModo == 2 && q != DEBRID_PM ? 401 : 200;
  return strdup(b);
}
static void registrarServico(const char *url) {
  if (strstr(url, "real-debrid.com")) pedidosServico[DEBRID_RD]++;
  else if (strstr(url, "api.torbox.app")) pedidosServico[DEBRID_TB]++;
  else if (strstr(url, "premiumize.me")) pedidosServico[DEBRID_PM]++;
  else if (strstr(url, "api.alldebrid.com")) pedidosServico[DEBRID_AD]++;
}
// createtorrent do TorBox: 0 = 201 normal, 1 = 403 de CONTA (plano), 2 = 403
// que diz "nao esta em cache" (do torrent, nao da conta)
static int   tbCriar403;
// 3 = 403 de conta que PASSA (ACTIVE_LIMIT): recusa so desta busca.
// Premiumize de conta gratuita: directdl responde 200 "Account not premium."
// (registros 1731-1774, texto de verdade).
static int   pmSemPlano;
// "P2P" do TorBox: o valor de add_only_if_cached do ultimo createtorrent
// (1 = "true") e se o mylist diz que o torrent ainda esta baixando.
static int   tbSoCache = -1, tbBaixando;
// Owner 19/11/2026, the dashboard fallback: tbItemVazio = mylist?id=77 lists
// no files yet; tbPainel = the account list (mylist?offset=) has deadbeef as
// item 55 with its files (0 = not in the account); bateuPainel counts those.
static int   tbItemVazio, tbPainel, bateuPainel;

static int arquivosEspeciais, arquivoAnime, arquivosPastas;
static char *dup2s(const char *s) {
  char *c = strdup(s);
  if (arquivosEspeciais) {
    char *p = c;
    while ((p = strstr(p, "S02"))) { p[2] = '0'; p += 3; }
  }
  return c;
}

// --- AllDebrid. Modos: o que o upload responde, a sequencia de statusCode que o
// status devolve, e o que cada rota recebeu (para provar a ORDEM e a auth).
static int  adUploadModo;       // 0 pronto, 1 fora de cache, 2 AUTH_BAD_APIKEY,
                                // 3 MUST_BE_PREMIUM, 4 TOO_MANY_ACTIVE, 5 magnet invalido
static int  adSeqStatus[8], adNSeq, adIdxStatus;   // statusCode em cada olhada
static int  bateuAD[8];         // upload, status, files, unlock, delete, user, delayed
static char adAuthVisto[200], adUrlVista[400], adCorpoUnlock[900];
static int  adUserPremium = 1, adUserRuim;
static int  adPastaLonga;      // files answers with a path longer than the readers hold
static int  adOrdem[16], adNOrdem;
static void adRegistra(int rota) { if (adNOrdem < 16) adOrdem[adNOrdem++] = rota; bateuAD[rota]++; }
static char *adResp(const char *url, const char *const *cab, const char *corpo, int *st) {
  int k;
  *st = 200;
  snprintf(adUrlVista, sizeof adUrlVista, "%s", url);
  for (k = 0; cab && cab[k]; k++)
    if (!strncmp(cab[k], "Authorization:", 14)) snprintf(adAuthVisto, sizeof adAuthVisto, "%s", cab[k]);
  assert(strstr(url, "agent=nuvio"));
  assert(!strstr(url, "CHAVE-AD"));               // a chave nunca vai na URL
  if (strstr(url, "/v4/magnet/upload")) {
    adRegistra(0);
    assert(corpo && strstr(corpo, "magnets%5B%5D=magnet%3A%3Fxt%3Durn%3Abtih%3Adeadbeef"));
    if (adUploadModo == 2) {
      // a API real nao ecoa a chave; se ecoasse (esta), o log a cortaria
      char b[400];
      snprintf(b, sizeof b, "{\"status\":\"error\",\"error\":{\"code\":\"AUTH_BAD_APIKEY\","
               "\"message\":\"The auth apikey is invalid %s\"}}", adAuthVisto + 22);
      return dup2s(b);
    }
    if (adUploadModo == 3) return dup2s("{\"status\":\"success\",\"data\":{\"magnets\":[{\"magnet\":\"x\","
                                        "\"error\":{\"code\":\"MAGNET_MUST_BE_PREMIUM\",\"message\":\"Premium required\"}}]}}");
    if (adUploadModo == 4) return dup2s("{\"status\":\"error\",\"error\":{\"code\":\"MAGNET_TOO_MANY_ACTIVE\","
                                        "\"message\":\"Too many active magnets\"}}");
    if (adUploadModo == 5) return dup2s("{\"status\":\"success\",\"data\":{\"magnets\":[{\"magnet\":\"x\","
                                        "\"error\":{\"code\":\"MAGNET_INVALID_URI\",\"message\":\"Magnet is not valid\"}}]}}");
    return dup2s(adUploadModo == 1
      ? "{\"status\":\"success\",\"data\":{\"magnets\":[{\"magnet\":\"x\",\"hash\":\"deadbeef\",\"name\":\"Show S02\",\"size\":1000,\"ready\":false,\"id\":555}]}}"
      : "{\"status\":\"success\",\"data\":{\"magnets\":[{\"magnet\":\"x\",\"hash\":\"deadbeef\",\"name\":\"Show S02\",\"size\":3900000000,\"ready\":true,\"id\":555}]}}");
  }
  if (strstr(url, "/v4.1/magnet/status") && corpo && !corpo[0]) {
    // the whole account (tbabrir.c's lookup): no id
    adRegistra(1); adListas++;
    return dup2s("{\"status\":\"success\",\"data\":{\"magnets\":["
      "{\"id\":321,\"hash\":\"aaaa000000000000000000000000000000000000\",\"statusCode\":4},"
      "{\"id\":555,\"hash\":\"DEADBEEF00000000000000000000000000000000\",\"statusCode\":4}]}}");
  }
  if (strstr(url, "/v4.1/magnet/status")) {
    int sc = adSeqStatus[adIdxStatus < adNSeq ? adIdxStatus : adNSeq - 1];
    adRegistra(1); adIdxStatus++;
    assert(strstr(corpo, "id=555"));
    { char b[300];
      snprintf(b, sizeof b, "{\"status\":\"success\",\"data\":{\"magnets\":[{\"id\":555,\"filename\":\"Show S02\","
               "\"size\":1000,\"status\":\"x\",\"statusCode\":%d,\"downloaded\":%d,\"seeders\":3}]}}", sc, sc == 4 ? 1000 : sc == 0 ? 0 : 370);
      return dup2s(b); }
  }
  if (strstr(url, "/v4/magnet/files")) {
    adRegistra(2);
    assert(strstr(corpo, "id%5B%5D=555"));
    if (adPastaLonga) {   // two folders of 350 bytes each: the path alone passes the readers' 600
      char lon[351], *b = malloc(2000);
      memset(lon, 'p', 350); lon[350] = 0;
      snprintf(b, 2000, "{\"status\":\"success\",\"data\":{\"magnets\":[{\"id\":\"555\",\"files\":["
        "{\"n\":\"%s\",\"e\":[{\"n\":\"%s\",\"e\":["
        "{\"n\":\"Show.S02E05.1080p.mkv\",\"s\":1900000000,\"l\":\"https:\\/\\/alldebrid.com\\/f\\/BBB\"}]}]}]}]}}", lon, lon);
      return b;
    }
    return dup2s("{\"status\":\"success\",\"data\":{\"magnets\":[{\"id\":\"555\",\"files\":["
      "{\"n\":\"Show.S02\",\"e\":["
        "{\"n\":\"Show.S02E04.1080p.mkv\",\"s\":2000000000,\"l\":\"https:\\/\\/alldebrid.com\\/f\\/AAA\"},"
        "{\"n\":\"Show.S02E05.1080p.mkv\",\"s\":1900000000,\"l\":\"https:\\/\\/alldebrid.com\\/f\\/BBB\"},"
        "{\"n\":\"sample.txt\",\"s\":10,\"l\":\"https:\\/\\/alldebrid.com\\/f\\/CCC\"}]}]}]}}");
  }
  if (strstr(url, "/v4/link/unlock")) {
    adRegistra(3);
    snprintf(adCorpoUnlock, sizeof adCorpoUnlock, "%s", corpo);
    if (strstr(corpo, "%2Ff%2FBBB"))
      return dup2s("{\"status\":\"success\",\"data\":{\"link\":\"https:\\/\\/s1.debrid.it\\/dl\\/UNL5\\/Show.S02E05.mkv\","
                   "\"filename\":\"Show.S02E05.1080p.mkv\",\"host\":\"magnet\",\"filesize\":1900000000}}");
    return dup2s("{\"status\":\"success\",\"data\":{\"link\":\"https:\\/\\/s1.debrid.it\\/dl\\/UNL4\\/Show.S02E04.mkv\"}}");
  }
  if (strstr(url, "/v4/magnet/delete")) { adRegistra(4); return dup2s("{\"status\":\"success\",\"data\":{}}"); }
  if (strstr(url, "/v4/user")) {
    bateuAD[5]++;
    if (adUserRuim) return dup2s("{\"status\":\"error\",\"error\":{\"code\":\"AUTH_BAD_APIKEY\",\"message\":\"bad\"}}");
    return dup2s(adUserPremium
      ? "{\"status\":\"success\",\"data\":{\"user\":{\"username\":\"fulano-segredo\",\"email\":\"f@x.com\","
        "\"isPremium\":true,\"premiumUntil\":4070908800}}}"
      : "{\"status\":\"success\",\"data\":{\"user\":{\"username\":\"fulano-segredo\",\"isPremium\":false,\"premiumUntil\":0}}}");
  }
  return dup2s("{}");
}


char *rede_postar_st(const char *url, int s, const char *const *cab,
                     const char *corpo, int *st) {
  int k;
  char ct[120] = "";
  (void)s;
  if (strstr(url, "/account/info")) { *st = 200; return contaResposta(DEBRID_PM, cab, corpo, st); }
  registrarServico(url);
  for (k = 0; cab && cab[k]; k++)
    if (!strncmp(cab[k], "Content-Type:", 13)) snprintf(ct, sizeof ct, "%s", cab[k]);

  // --- AllDebrid
  if (strstr(url, "api.alldebrid.com")) {
    assert(strstr(ct, "x-www-form-urlencoded"));
    return adResp(url, cab, corpo, st);
  }

  // --- Real-Debrid
  if (strstr(url, "real-debrid.com")) {
    assert(strstr(ct, "x-www-form-urlencoded"));
    if (strstr(url, "addMagnet"))   { *st = 201; snprintf(corpoAddRD, sizeof corpoAddRD, "%s", corpo);
                                      return dup2s("{\"id\":\"ABC123\",\"uri\":\"x\"}"); }
    if (strstr(url, "selectFiles")) { *st = 204;
      snprintf(corpoSelectRD, sizeof corpoSelectRD, "%s", corpo); return dup2s(""); }
    if (strstr(url, "unrestrict"))  { *st = 200; bateuRDUnrestrict = 1;
      snprintf(corpoUnrestrictRD, sizeof corpoUnrestrictRD, "%s", corpo);
      return dup2s("{\"download\":\"https://x.download.real-debrid.com/d/QQ/Show.S02E05.mkv\","
                   "\"filename\":\"Show.S02E05.mkv\"}"); }
  }
  if (strstr(url, "api.torbox.app")) {
    if (restaurando) {
      assert(cab && cab[0] && !strcmp(cab[0], "Authorization: Bearer " K_TB));
      if (strstr(url, "/torrents/controltorrent")) {
        assert(strstr(corpo, "\"torrent_id\":77") && strstr(corpo, "\"operation\":\"delete\""));
        controles++;
        debrid_definir_chave_local("torbox", K_TB_B);
        *st = restaurando == 1 ? 200 : 503;
        return dup2s("{\"success\":true,\"error\":\"" K_TB "\",\"detail\":\"" K_TB_B "\"}");
      }
      criacoesFixas++;
    }
    assert(strstr(url, "/v1/api/torrents/createtorrent"));
    snprintf(ctCriarTB, sizeof ctCriarTB, "%s", ct);
    // o corpo e multipart de verdade, com os dois campos que a API pede
    assert(strstr(corpo, "name=\"magnet\""));
    assert(strstr(corpo, "magnet:?xt=urn:btih:deadbeef"));
    assert(strstr(corpo, "name=\"add_only_if_cached\""));
    tbSoCache = strstr(corpo, "name=\"add_only_if_cached\"\r\n\r\ntrue\r\n") ? 1 : 0;
    bateuTB[1]++;
    // O corpo de conta traz a PROPRIA CHAVE de proposito: a API real nao
    // deveria ecoa-la, e o teste prova que, se ecoar, o log nao a leva.
    if (tbCriar403 == 1) { *st = 403;
      return dup2s("{\"success\":false,\"error\":\"PLAN_RESTRICTED_FEATURE\","
                   "\"detail\":\"Your plan does not allow this. key=" K_TB "\",\"data\":null}"); }
    if (tbCriar403 == 3) { *st = 403;
      return dup2s("{\"success\":false,\"error\":\"ACTIVE_LIMIT\","
                   "\"detail\":\"Too many active downloads.\",\"data\":null}"); }
    if (tbCriar403 == 2) { *st = 403;
      return dup2s("{\"success\":false,\"error\":\"DOWNLOAD_NOT_CACHED\","
                   "\"detail\":\"Torrent is not cached.\",\"data\":null}"); }
    if (tbCriar403 == 4) { *st = 200;   // an issue that is neither the account nor the cache
      return dup2s("{\"success\":false,\"error\":\"UNKNOWN_ERROR\",\"detail\":\"Something went wrong.\",\"data\":null}"); }
    *st = 201;
    return dup2s("{\"success\":true,\"error\":null,\"detail\":\"Found cached torrent\","
                 "\"data\":{\"hash\":\"deadbeef\",\"torrent_id\":77,\"auth_id\":\"z\"}}");
  }
  // --- Premiumize
  if (strstr(url, "premiumize.me")) {
    assert(strstr(ct, "x-www-form-urlencoded"));
    if (strstr(url, "cache/check") && strstr(corpo, "items%5B%5D=aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa1&items%5B%5D=aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa2&items%5B%5D=aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa3")) {
      lotePM++; *st = 200;
      return dup2s("{\"status\":\"success\",\"response\":[false, true,false],\"filename\":[null,\"y\",null]}");
    }
    if (strstr(url, "cache/check")) {
      bateuPM[0]++; *st = 200;
      snprintf(corpoCacheCheckPM, sizeof corpoCacheCheckPM, "%s", corpo);
      return dup2s(pmEmCache
        ? "{\"status\":\"success\",\"response\":[true],\"transcoded\":[false],"
          "\"filename\":[\"Show S02\"],\"filesize\":[\"3900000000\"]}"
        : "{\"status\":\"success\",\"response\":[false],\"transcoded\":[false],"
          "\"filename\":[null],\"filesize\":[0]}");
    }
    if (strstr(url, "transfer/directdl")) {
      bateuPM[1]++; *st = 200;
      snprintf(corpoDirectdlPM, sizeof corpoDirectdlPM, "%s", corpo);
      if (pmSemPlano)
        return dup2s("{\"status\":\"error\",\"message\":\"Account not premium.\"}");
      return dup2s("{\"status\":\"success\",\"content\":["
        "{\"path\":\"Show S02/Show.S02E04.1080p.mkv\",\"size\":2000000000,"
         "\"link\":\"https://a.pm.me/dl/AAA/E04.mkv\",\"stream_link\":\"https://a.pm.me/st/AAA\"},"
        "{\"path\":\"Show S02/Show.S02E05.1080p.mkv\",\"size\":1900000000,"
         "\"link\":\"https://a.pm.me/dl/BBB/E05.mkv\",\"stream_link\":\"https://a.pm.me/st/BBB\"},"
        "{\"path\":\"Show S02/sample.txt\",\"size\":10,"
         "\"link\":\"https://a.pm.me/dl/CCC/sample.txt\"}]}");
    }
  }
  *st = 404; return dup2s("{}");
}

char *rede_baixar_st(const char *url, int s, const char *const *cab, int *st) {
  (void)s; *st = 200;
  if (!strcmp(url, "https://api.torbox.app/v1/api/stream/createstream?id=42")) {
    assert(s == 17 && cab && cab[0] && !cab[1]);
    assert(!strcmp(cab[0], "Authorization: Bearer " K_TB));
    return dup2s("{\"success\":true}");
  }
  if (strstr(url, "/rest/1.0/user")) return contaResposta(DEBRID_RD, cab, NULL, st);
  if (strstr(url, "/user/me?settings=false")) return contaResposta(DEBRID_TB, cab, NULL, st);
  if (strstr(url, "api.alldebrid.com/v4/user")) return adResp(url, cab, NULL, st);
  registrarServico(url);

  if (strstr(url, "api.alldebrid.com")) return adResp(url, cab, NULL, st);
  if (strstr(url, "real-debrid.com") && strstr(url, "/torrents?limit=1000&page=")) {
    rdListas++;
    assert(strstr(url, "page=1"));
    return strdup("[{\"id\":\"OLD1\",\"hash\":\"deadbeef00000000000000000000000000000000\",\"status\":\"error\",\"links\":[]},"
                  "{\"id\":\"RDL1\",\"hash\":\"DEADBEEF00000000000000000000000000000000\",\"status\":\"downloaded\","
                  "\"links\":[\"https://real-debrid.com/d/L4\",\"https://real-debrid.com/d/L5\"]}]");
  }
  if (strstr(url, "real-debrid.com") && strstr(url, "torrents/info/RDL1"))
    return strdup("{\"id\":\"RDL1\",\"status\":\"downloaded\",\"files\":["
      "{\"id\":1,\"path\":\"/Show.S02E03.1080p.mkv\",\"bytes\":2100000000,\"selected\":0},"
      "{\"id\":2,\"path\":\"/Show.S02E04.1080p.mkv\",\"bytes\":2000000000,\"selected\":1},"
      "{\"id\":3,\"path\":\"/Show.S02E05.1080p.mkv\",\"bytes\":1900000000,\"selected\":1}],"
      "\"links\":[\"https://real-debrid.com/d/L4\",\"https://real-debrid.com/d/L5\"]}");
  if (strstr(url, "real-debrid.com") && strstr(url, "torrents/info/RDL2"))
    return strdup("{\"id\":\"RDL2\",\"status\":\"downloaded\",\"files\":["
      "{\"id\":1,\"path\":\"/Season 1/video.mkv\",\"bytes\":2100000000,\"selected\":1},"
      "{\"id\":2,\"path\":\"/Season 2/video.mkv\",\"bytes\":2000000000,\"selected\":1},"
      "{\"id\":3,\"path\":\"/Extras/Season 2/video.mkv\",\"bytes\":2200000000,\"selected\":1}],"
      "\"links\":[\"https://real-debrid.com/d/S1\",\"https://real-debrid.com/d/S2\",\"https://real-debrid.com/d/S3\"]}");
  if (strstr(url, "real-debrid.com") && strstr(url, "torrents/info/GONE")) { *st = 404; return strdup("{\"error\":\"unknown_ressource\"}"); }
  if (strstr(url, "real-debrid.com")) {
    assert(strstr(url, "torrents/info/ABC123"));
    if (arquivoAnime) return strdup("{\"files\":[{\"id\":1,\"path\":\"[SubsPlease] Mushoku Tensei - 05 (1080p).mkv\",\"bytes\":1900000000}],\"status\":\"downloaded\",\"links\":[\"https://real-debrid.com/d/LINK1\"]}");
    if (arquivosPastas) return strdup("{\"files\":["
      "{\"id\":1,\"path\":\"/Show.S02E04.1080p/video.mkv\",\"bytes\":2000000000},"
      "{\"id\":2,\"path\":\"/Show.S02E05.1080p/video.mkv\",\"bytes\":1900000000},"
      "{\"id\":3,\"path\":\"/Show.S02E05.1080p/sample.mkv\",\"bytes\":30000000}],"
      "\"status\":\"downloaded\",\"links\":[\"https://real-debrid.com/d/LINK1\"]}");
    return dup2s("{\"id\":\"ABC123\",\"status\":\"downloaded\",\"files\":["
      "{\"id\":1,\"path\":\"/Show.S02E04.1080p.mkv\",\"bytes\":2000000000,\"selected\":0},"
      "{\"id\":2,\"path\":\"/Show.S02E05.1080p.mkv\",\"bytes\":1900000000,\"selected\":0},"
      "{\"id\":3,\"path\":\"/sample.txt\",\"bytes\":10,\"selected\":0}],"
      "\"links\":[\"https://real-debrid.com/d/LINK1\"]}");
  }
  if (strstr(url, "api.torbox.app")) {
    // The list check (debrid_cache_lote): comma-separated hashes, one call.
    if (strstr(url, "torrents/checkcached") && strstr(url, "hash=aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa1,aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa2,aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa3")) {
      loteTB++;
      return dup2s("{\"success\":true,\"data\":[{\"name\":\"x\",\"hash\":\"aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa1\"},"
                   "{\"name\":\"y\",\"hash\":\"aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa3\"}]}");
    }
    if (strstr(url, "torrents/checkcached") && strstr(url, "hash=bbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbb1,bbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbb2")) {
      loteTB++;   // alias: TorBox answers with a canonical hash we did not send
      return dup2s("{\"success\":true,\"data\":[{\"name\":\"x\",\"hash\":\"ccccccccccccccccccccccccccccccccccccccc9\"}]}");
    }
    if (strstr(url, "torrents/checkcached")) {
      if (restaurando) assert(cab && cab[0] && !strcmp(cab[0], "Authorization: Bearer " K_TB));
      bateuTB[0]++;
      // hash SEMPRE em minusculas: o teste manda "DEADBEEF" e a API compara texto
      assert(strstr(url, "hash=deadbeef") && strstr(url, "format=list"));
      return dup2s(tbEmCache
        ? "{\"success\":true,\"error\":null,\"data\":"
          "[{\"name\":\"Show S02\",\"size\":3900000000,\"hash\":\"deadbeef\"}]}"
        : "{\"success\":true,\"error\":null,\"data\":[]}");
    }
    if (strstr(url, "torrents/mylist") && strstr(url, "offset=")) {
      bateuPainel++;
      assert(strstr(url, "bypass_cache=true"));
      if (!tbPainel) return dup2s("{\"success\":true,\"data\":[{\"id\":9,\"hash\":\"0123456789\",\"files\":[]}]}");
      return dup2s("{\"success\":true,\"data\":["
        "{\"id\":9,\"hash\":\"0123456789\",\"files\":[{\"id\":0,\"hash\":\"deadbeef\",\"name\":\"x.mkv\",\"size\":5}]},"
        "{\"id\":55,\"hash\":\"DEADBEEF\",\"name\":\"Show S02\",\"files\":["
        "{\"id\":3,\"name\":\"Show S02/Show.S02E04.1080p.mkv\",\"size\":2000000000},"
        "{\"id\":4,\"name\":\"Show S02/Show.S02E05.1080p.mkv\",\"size\":1900000000}]}]}");
    }
    if (strstr(url, "torrents/mylist")) {
      bateuTB[2]++;
      assert(strstr(url, "id=77"));
      if (tbItemVazio)
        return dup2s("{\"success\":true,\"data\":{\"id\":77,\"name\":\"Show S02\",\"files\":[]}}");
      // Baixando: o TorBox ja listou os arquivos (leu os metadados), mas o
      // download nao terminou — o requestdl falharia.
      if (tbBaixando)
        return dup2s("{\"success\":true,\"data\":{\"id\":77,\"name\":\"Show S02\","
          "\"download_state\":\"downloading\",\"download_finished\":false,"
          "\"download_present\":false,\"progress\":0.37,\"files\":["
          "{\"id\":1,\"name\":\"Show S02/Show.S02E05.1080p.mkv\",\"size\":1900000000}]}}");
      return dup2s("{\"success\":true,\"data\":{\"id\":77,\"name\":\"Show S02\","
        "\"download_finished\":true,\"files\":["
        "{\"id\":0,\"name\":\"Show S02/Show.S02E04.1080p.mkv\",\"size\":2000000000,"
         "\"short_name\":\"Show.S02E04.1080p.mkv\",\"mimetype\":\"video/x-matroska\"},"
        "{\"id\":1,\"name\":\"Show S02/Show.S02E05.1080p.mkv\",\"size\":1900000000,"
         "\"short_name\":\"Show.S02E05.1080p.mkv\",\"mimetype\":\"video/x-matroska\"},"
        "{\"id\":2,\"name\":\"Show S02/sample.txt\",\"size\":10,"
         "\"short_name\":\"sample.txt\",\"mimetype\":\"text/plain\"}]}}");
    }
    if (strstr(url, "torrents/requestdl")) {
      bateuTB[3]++;
      snprintf(urlRequestdl, sizeof urlRequestdl, "%s", url);
      return dup2s("{\"success\":true,\"error\":null,\"detail\":\"ok\","
                   "\"data\":\"https://store-1.torbox.app/dl/ZZZ/Show.S02E05.1080p.mkv\"}");
    }
  }
  *st = 404; return dup2s("{}");
}

// PUT de edicao (Airlock): grava url, Authorization e corpo para o teste conferir
static int   colocarChamadas, colocarSt = 200;
static const char *colocarResp = "{\"success\":true,\"error\":null,\"detail\":\"ok\",\"data\":{}}";
static char  colocarUrl[300], colocarAuth[260], colocarCorpo[200];
char *rede_colocar_st(const char *url, int s, const char *const *cab,
                      const char *corpo, int *st) {
  int k;
  (void)s;
  colocarChamadas++;
  snprintf(colocarUrl, sizeof colocarUrl, "%s", url);
  snprintf(colocarCorpo, sizeof colocarCorpo, "%s", corpo);
  colocarAuth[0] = 0;
  for (k = 0; cab && cab[k]; k++)
    if (!strncmp(cab[k], "Authorization:", 14)) snprintf(colocarAuth, sizeof colocarAuth, "%s", cab[k]);
  *st = colocarSt;
  return dup2s(colocarResp);
}

// o parser puxa badges; duble
unsigned long long badges_detectar(const char *t) { (void)t; return 0; }
unsigned long long badges_bit(const char *id) { (void)id; return 0; }

// ---------------------------------------------------------------- testes

static void semChaves(void) {
  char url[4096] = "";
  int fora = 1;
  assert(!debrid_ativo());
  assert(!debrid_resolver_cache("deadbeef", -1, url, sizeof url, &fora) && !fora);
  debrid_definir_chave("offcloud", "k");     // servico que ninguem resolve aqui
  assert(!debrid_ativo());
  OK("sem chave nao resolve, e servico desconhecido continua ignorado");
}

// THE LIST CACHE CHECK (owner 27/11/2026): one call per chunk, answers by
// hash; an alias answer leaves the misses unknown, never "not cached".
static void cacheLote(void) {
  char hs[3][48] = { "AAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAA1", "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa2", "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa3" }, hb[2][48] = { "bbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbb1", "bbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbb2" };
  signed char res[3];
  DebridContexto c;
  debrid_esquecer();
  assert(debrid_cache_lote(DEBRID_TB, (const char (*)[48])hs, 3, res, 1000) == -1);   // no key
  debrid_definir_chave("torbox", K_TB);
  debrid_definir_chave("premiumize", K_PM);
  assert(debrid_cache_lote(DEBRID_TB, (const char (*)[48])hs, 3, res, 1000) == 0);    // no search context
  debrid_contexto_capturar(&c);
  debrid_contexto_entrar(&c);
  assert(debrid_cache_lote(DEBRID_TB, (const char (*)[48])hs, 3, res, 1000) == 3);
  assert(res[0] == 1 && res[1] == 0 && res[2] == 1 && loteTB == 1);
  assert(debrid_cache_lote(DEBRID_TB, (const char (*)[48])hb, 2, res, 1000) == 2);
  assert(res[0] == -1 && res[1] == -1 && loteTB == 2);
  assert(debrid_cache_lote(DEBRID_PM, (const char (*)[48])hs, 3, res, 1000) == 3);
  assert(res[0] == 0 && res[1] == 1 && res[2] == 0 && lotePM == 1);
  assert(debrid_cache_lote(DEBRID_RD, (const char (*)[48])hs, 3, res, 1000) == -1);
  assert(res[0] == -1 && res[1] == -1 && res[2] == -1);
  debrid_contexto_sair();
  debrid_esquecer();
  OK("list cache check: TorBox by hash (alias = unknown), Premiumize in order, RD/AD not asked");
}

static void realDebrid(void) {
  char url[4096] = "";
  debrid_esquecer();
  debrid_definir_chave("real-debrid", K_RD);
  assert(debrid_ativo());

  debrid_definir_episodio(2, 5);
  assert(debrid_resolver("DEADBEEF", -1, url, sizeof url));
  assert(!strcmp(url, "https://x.download.real-debrid.com/d/QQ/Show.S02E05.mkv"));
  assert(!strcmp(corpoSelectRD, "files=2"));   // S02E05, e nao o maior (S02E04)
  assert(bateuRDUnrestrict);
  OK("Real-Debrid resolve 2x05 pelo nome do arquivo");

  debrid_definir_episodio(0, 0);
  assert(debrid_resolver("DEADBEEF", -1, url, sizeof url));
  assert(!strcmp(corpoSelectRD, "files=1"));   // filme: maior video, sample.txt fora
  OK("Real-Debrid: filme escolhe o maior video");

  {
    int t, e;
    idbase_episodio("kitsu:41370:5", &t, &e);
    debrid_definir_episodio(t, e);
    arquivoAnime = 1;
    assert(debrid_resolver("DEADBEEF", -1, url, sizeof url));
    assert(!strcmp(corpoSelectRD, "files=1"));
    arquivoAnime = 0;
    OK("Kitsu absent season selects ordinary anime filename in debrid");
  }

  // A URL RESOLVIDA E CREDENCIAL: quem tem o "/d/QQ/" baixa na conta de quem
  // pediu. Este teste linka o rede_url_publica DE VERDADE (src/redeurl.c) em
  // vez de um stub — com stub, uma regressao que passasse a imprimir o link
  // inteiro sairia verde.
  { char seg[120];
    const char *pub = rede_url_publica(url, seg, sizeof seg);
    assert(!strstr(pub, "/d/QQ"));
    assert(!strstr(pub, "Show.S02E05.mkv"));
    assert(strstr(pub, "x.download.real-debrid.com"));  // o host fica: e o que diagnostica
    assert(strstr(pub, "/...")); }
  OK("o link do Real-Debrid nao vai inteiro para o log");
}

// COMO O NuvioTV (Stream.kt, DebridMagnetBuilder.kt, DebridFileSelection.kt):
// torrent em magnet/"torrent:"/clientResolve.magnetUri entra; o magnet que vai
// ao servico leva &dn= e os trackers; o nome do arquivo do addon vem antes do
// SxxEyy na escolha do arquivo.
static void comoNuvioTV(void) {
  Stream *v = NULL;
  char url[4096] = "";
  int n = stream_extrair(
    "{\"streams\":["
    "{\"name\":\"M\",\"url\":\"magnet:?xt=urn:btih:0123456789ABCDEF0123456789ABCDEF01234567&dn=Show&tr=udp%3A%2F%2Ft.example%3A1337%2Fannounce\"},"
    "{\"name\":\"T\",\"url\":\"torrent://89abcdef0123456789abcdef0123456789abcdef/3\"},"
    "{\"name\":\"C\",\"clientResolve\":{\"type\":\"debrid\",\"service\":\"torbox\",\"magnetUri\":\"magnet:?xt=urn:btih:AAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAA\",\"fileIdx\":4,\"filename\":\"Show.S01E02.mkv\"}},"
    "{\"name\":\"E\",\"externalUrl\":\"magnet:?xt=urn:btih:fedcba9876543210fedcba9876543210fedcba98\"}]}",
    "Addon", &v);
  assert(n == 4);
  assert(!v[0].url[0] && !strcmp(v[0].infoHash, "0123456789abcdef0123456789abcdef01234567") && v[0].fileIdx == -1);
  assert(strstr(v[0].fontes, "tracker:udp://t.example:1337/announce"));
  assert(!strcmp(v[1].infoHash, "89abcdef0123456789abcdef0123456789abcdef") && v[1].fileIdx == 3);
  assert(!strcmp(v[2].infoHash, "0000000000000000000000000000000000000000") && v[2].fileIdx == 4);   // base32 -> hex
  assert(v[2].arquivoReal && !strcmp(v[2].arquivo, "Show.S01E02.mkv"));
  assert(!strcmp(v[3].infoHash, "fedcba9876543210fedcba9876543210fedcba98"));
  free(v);
  OK("como o NuvioTV: torrent em magnet, torrent://, externalUrl e clientResolve.magnetUri (base32 vira hex)");

  debrid_esquecer();
  debrid_definir_chave("real-debrid", K_RD);
  debrid_dica_fonte("DEADBEEF", -1, "Show.S02E04.1080p.mkv", "tracker:udp://t.example:1337/announce\ndht:xyz");
  // lista grande: as dicas de outros 600 torrents nao apagam a primeira (era
  // um anel de 512)
  for (int d = 0; d < 600; d++) {
    char h[48]; snprintf(h, sizeof h, "%040d", d);
    debrid_dica_fonte(h, d % 3 - 1, "outro.mkv", "tracker:udp://o.example:1/announce");
  }
  debrid_definir_episodio(2, 5);
  assert(debrid_resolver("DEADBEEF", -1, url, sizeof url));
  // o nome que o addon deu vence o SxxEyy (o S02E05 seria o id 2)
  assert(!strcmp(corpoSelectRD, "files=1"));
  assert(strstr(corpoAddRD, "magnet=magnet%3A%3Fxt%3Durn%3Abtih%3ADEADBEEF%26dn%3DShow.S02E04.1080p.mkv"));
  assert(strstr(corpoAddRD, "%26tr%3Dudp%253A%252F%252Ft.example%253A1337%252Fannounce"));
  assert(!strstr(corpoAddRD, "dht"));
  // nome que nao casa: o SxxEyy decide
  debrid_dica_fonte("DEADBEEF", -1, "Outro.S09E09.mkv", "");
  debrid_nova_busca();
  assert(debrid_resolver("DEADBEEF", -1, url, sizeof url) && !strcmp(corpoSelectRD, "files=2"));
  // filme (sem episodio), nome que nao existe, sem fileIdx: o maior video
  // (o NuvioTV nao toca nada aqui; decisao de 2026-11-18: tocar todos)
  debrid_definir_episodio(0, 0);
  debrid_nova_busca();
  assert(debrid_resolver("DEADBEEF", -1, url, sizeof url) && !strcmp(corpoSelectRD, "files=1"));
  debrid_dica_fonte("DEADBEEF", -1, "", "");
  OK("como o NuvioTV: magnet com dn e trackers, arquivo pelo nome do addon antes do SxxEyy");

  // Onde o NuvioTV desiste e aqui toca:
  // torrent de UM video, sem SxxEyy, sem fileIdx, sem nome do addon
  debrid_definir_episodio(1, 5);
  arquivoAnime = 1; debrid_nova_busca();
  assert(debrid_resolver("DEADBEEF", -1, url, sizeof url) && !strcmp(corpoSelectRD, "files=1"));
  arquivoAnime = 0;
  // SxxEyy so na pasta: a pasta do episodio, e o video principal, nao o sample
  debrid_definir_episodio(2, 5);
  arquivosPastas = 1; debrid_nova_busca();
  assert(debrid_resolver("DEADBEEF", -1, url, sizeof url) && !strcmp(corpoSelectRD, "files=2"));
  arquivosPastas = 0;
  debrid_esquecer();
  OK("tocar todos: torrent de um video sem SxxEyy, e SxxEyy so no nome da pasta");
}

static void especiais(void) {
  static const char *const servicos[] = {"realdebrid", "torbox", "premiumize"};
  static const char *const chaves[] = {K_RD, K_TB, K_PM};
  arquivosEspeciais = 1;
  for (int i = 0; i < 3; i++) {
    char url[4096] = "";
    debrid_esquecer(); debrid_definir_chave(servicos[i], chaves[i]);
    debrid_definir_episodio(0, 5); debrid_nova_busca();
    assert(debrid_resolver("DEADBEEF", -1, url, sizeof url));
    if (i == 0) assert(strstr(corpoSelectRD, "files=2"));
    if (i == 1) assert(strstr(urlRequestdl, "file_id=1"));
    if (i == 2) assert(strstr(url, "/dl/BBB"));
    arquivosEspeciais = 0; debrid_esquecer();
    debrid_definir_chave(servicos[i], chaves[i]); debrid_definir_episodio(0, 5);
    assert(!debrid_resolver("DEADBEEF", -1, url, sizeof url));
    debrid_nova_busca();
    assert(debrid_resolver("DEADBEEF", 1, url, sizeof url)); // indice publicado continua valido
    arquivosEspeciais = 1;
  }
  arquivosEspeciais = 0; debrid_esquecer();
  OK("#556: debrid escolhe S00E05 em vez do maior arquivo do pacote");
}

static void torbox(void) {
  char url[4096] = "";
  debrid_esquecer();
  memset(bateuTB, 0, sizeof bateuTB);
  debrid_definir_chave("torbox", K_TB);
  assert(debrid_ativo());          // debrid_ativo vale para os tres agora

  tbEmCache = 1;
  debrid_definir_episodio(2, 5);
  assert(debrid_resolver("DEADBEEF", -1, url, sizeof url));
  assert(!strcmp(url, "https://store-1.torbox.app/dl/ZZZ/Show.S02E05.1080p.mkv"));
  assert(bateuTB[0] == 1 && bateuTB[1] == 1 && bateuTB[2] == 1 && bateuTB[3] == 1);
  // os campos do TorBox sao name/size, nao path/bytes: se escolherArquivo
  // tivesse ficado preso aos nomes do RD, nenhum arquivo casaria e file_id=-1
  assert(strstr(urlRequestdl, "file_id=1"));     // o S02E05, nao o maior
  assert(strstr(urlRequestdl, "torrent_id=77"));
  assert(strstr(ctCriarTB, "multipart/form-data; boundary="));
  OK("TorBox: checkcached -> createtorrent -> mylist -> requestdl, arquivo por SxxEyy");

  // fora de cache: para na primeira consulta e NAO manda criar nada — a regra
  // da casa e nunca pedir ao servico que comece a baixar
  memset(bateuTB, 0, sizeof bateuTB);
  tbEmCache = 0; url[0] = 0;
  int fora = 0;
  assert(!debrid_resolver_cache("DEADBEEF", -1, url, sizeof url, &fora));
  assert(fora); // a negativa desta consulta chega a linha, sem nova viagem
  assert(!url[0]);
  assert(bateuTB[0] == 1 && bateuTB[1] == 0 && bateuTB[2] == 0 && bateuTB[3] == 0);
  OK("TorBox fora de cache devolve 0 sem criar torrent");
  tbEmCache = 1;

  // Owner 19/11/2026: the normal resolve had an issue -> the file as it is on
  // the TorBox dashboard (the account list, fresh, by the hash).
  // a) createtorrent answers an error that is neither the account nor "not cached".
  memset(bateuTB, 0, sizeof bateuTB); bateuPainel = 0; url[0] = 0;
  tbCriar403 = 4; tbPainel = 1;
  assert(debrid_resolver("DEADBEEF", -1, url, sizeof url));
  assert(!strcmp(url, "https://store-1.torbox.app/dl/ZZZ/Show.S02E05.1080p.mkv"));
  assert(bateuPainel == 1 && bateuTB[3] == 1);
  assert(strstr(urlRequestdl, "torrent_id=55") && strstr(urlRequestdl, "file_id=4"));   // the item's own hash, not a file's
  OK("TorBox: createtorrent issue -> found on the dashboard (item 55), plays its S02E05");
  // b) not on the dashboard either: dropped.
  memset(bateuTB, 0, sizeof bateuTB); bateuPainel = 0; url[0] = 0;
  tbPainel = 0;
  assert(!debrid_resolver("DEADBEEF", -1, url, sizeof url) && !url[0]);
  assert(bateuPainel == 1 && bateuTB[3] == 0);
  OK("TorBox: createtorrent issue, not on the dashboard -> source dropped");
  // c) "not cached" in createtorrent: never the dashboard, dropped as before.
  memset(bateuTB, 0, sizeof bateuTB); bateuPainel = 0;
  tbCriar403 = 2; tbPainel = 1;
  assert(!debrid_resolver("DEADBEEF", -1, url, sizeof url));
  assert(bateuPainel == 0);
  OK("TorBox: not cached -> no dashboard lookup, dropped");
  // d) an account refusal (plan): no dashboard lookup either.
  memset(bateuTB, 0, sizeof bateuTB); bateuPainel = 0;
  tbCriar403 = 1;
  assert(!debrid_resolver("DEADBEEF", -1, url, sizeof url));
  assert(bateuPainel == 0);
  OK("TorBox: account refusal -> no dashboard lookup");
  debrid_esquecer(); debrid_definir_chave("torbox", K_TB);   // the refusal kept TorBox out for the session
  // e) added, but its file list is not there in 3 s: the dashboard has it.
  memset(bateuTB, 0, sizeof bateuTB); bateuPainel = 0;
  tbCriar403 = 0; tbItemVazio = 1;
  assert(debrid_resolver("DEADBEEF", -1, url, sizeof url));
  assert(bateuTB[2] == 3 && bateuPainel == 1 && strstr(urlRequestdl, "torrent_id=55"));
  OK("TorBox: added but no file list in 3 s -> dashboard item plays");
  tbItemVazio = 0; tbPainel = 0; tbCriar403 = 0;
}

// O "P2P" DO TORBOX (relato do Reddit, 1.4.4: "TorBox P2P videos don't work,
// they were working fine in 1.3.5"). Torrent fora de cache no TorBox:
//   - o AUTOMATICO continua so com cache: nao cria nada, conta como fora;
//   - a ESCOLHA MANUAL manda o TorBox baixar (add_only_if_cached=false) e,
//     enquanto baixa, devolve DEBRID_BAIXANDO com o progresso; terminado,
//     toca pelo requestdl.
static void torboxP2P(void) {
  char url[4096] = "", serv[32] = "";
  int pct = 0;
  debrid_esquecer();
  debrid_definir_chave("torbox", K_TB);
  debrid_definir_episodio(2, 5);
  debrid_nova_busca();
  tbEmCache = 0; tbCriar403 = 0;

  memset(bateuTB, 0, sizeof bateuTB);
  assert(!debrid_resolver("DEADBEEF", -1, url, sizeof url));
  assert(bateuTB[0] == 1 && bateuTB[1] == 0);
  assert(debrid_fora_de_cache() == 1);
  OK("P2P TorBox: o automatico nao manda baixar, e conta o torrent fora de cache");

  memset(bateuTB, 0, sizeof bateuTB);
  tbBaixando = 1; tbSoCache = -1; url[0] = 0;
  assert(debrid_resolver_escolhido("DEADBEEF", -1, url, sizeof url, serv, sizeof serv, &pct)
         == DEBRID_BAIXANDO);
  assert(!url[0]);
  assert(!strcmp(serv, "TorBox") && pct == 37);
  assert(tbSoCache == 0);                      // mandou BAIXAR, nao "so se em cache"
  assert(bateuTB[0] == 1 && bateuTB[1] == 1);  // checkcached uma vez, um createtorrent
  assert(bateuTB[3] == 0);                     // requestdl de torrent inacabado falharia
  OK("P2P TorBox: escolha manual cria o torrent sem add_only_if_cached e diz 37% baixando");

  memset(bateuTB, 0, sizeof bateuTB);
  tbBaixando = 0; url[0] = 0;
  assert(debrid_resolver_escolhido("DEADBEEF", -1, url, sizeof url, serv, sizeof serv, &pct) == 1);
  assert(!strcmp(url, "https://store-1.torbox.app/dl/ZZZ/Show.S02E05.1080p.mkv"));
  assert(strstr(urlRequestdl, "file_id=1"));
  assert(!strcmp(serv, "TorBox") && debrid_servico_por_nome(serv) == DEBRID_TB);
  OK("P2P TorBox: terminado o download, a mesma escolha toca");

  // Em cache: a escolha manual e igual ao automatico (add_only_if_cached=true)
  memset(bateuTB, 0, sizeof bateuTB);
  tbEmCache = 1; tbSoCache = -1;
  assert(debrid_resolver_escolhido("DEADBEEF", -1, url, sizeof url, serv, sizeof serv, &pct) == 1);
  assert(tbSoCache == 1 && bateuTB[1] == 1);
  assert(!strcmp(serv, "TorBox"));
  OK("escolha manual de torrent em cache nao pede download");

  // Cacheado no Premiumize e fora no TorBox: toca pelo Premiumize e o TorBox
  // NAO e mandado baixar.
  debrid_definir_chave("premiumize", K_PM);
  memset(bateuTB, 0, sizeof bateuTB); memset(bateuPM, 0, sizeof bateuPM);
  tbEmCache = 0; pmEmCache = 1; pmSemPlano = 0; url[0] = 0;
  assert(debrid_resolver_escolhido("DEADBEEF", -1, url, sizeof url, serv, sizeof serv, &pct) == 1);
  assert(strstr(url, "a.pm.me") && bateuTB[1] == 0);
  assert(!strcmp(serv, "Premiumize") && debrid_servico_por_nome(serv) == DEBRID_PM);
  OK("escolha manual: em cache noutro servico ganha de mandar o TorBox baixar");

  // Conta sem plano continua fora tambem na escolha manual
  debrid_esquecer();
  debrid_definir_chave("torbox", K_TB);
  tbCriar403 = 1; tbEmCache = 1;
  assert(!debrid_resolver("DEADBEEF", -1, url, sizeof url));
  tbEmCache = 0;
  memset(bateuTB, 0, sizeof bateuTB);
  assert(debrid_resolver_escolhido("DEADBEEF", -1, url, sizeof url, serv, sizeof serv, &pct) == 0);
  assert(bateuTB[0] == 0 && bateuTB[1] == 0);
  OK("escolha manual respeita conta sem plano");
  tbCriar403 = 0; tbEmCache = 1; pmEmCache = 1;
  debrid_esquecer();
}

// B3, registro 1541: TorBox com createtorrent 403 x8 na mesma busca, e o
// Premiumize so perguntado depois de cada um.
static void torbox403(void) {
  char url[4096] = "", rec[64] = "";
  debrid_esquecer();
  debrid_definir_chave("torbox", K_TB);
  debrid_definir_chave("premiumize", K_PM);
  debrid_definir_episodio(2, 5);
  debrid_nova_busca();

  // 403 de CONTA: o primeiro torrent tenta TorBox, recebe 403, e cai no
  // Premiumize na mesma chamada
  memset(bateuTB, 0, sizeof bateuTB); memset(bateuPM, 0, sizeof bateuPM);
  tbCriar403 = 3; pmEmCache = 1;
  assert(debrid_resolver("DEADBEEF", -1, url, sizeof url));
  assert(strstr(url, "a.pm.me"));
  assert(bateuTB[1] == 1 && bateuPM[0] == 1);
  assert(debrid_recusa(rec, sizeof rec));
  assert(!strcmp(rec, "TorBox 403"));
  // os torrents seguintes da MESMA busca nem perguntam ao TorBox
  url[0] = 0;
  assert(debrid_resolver("DEADBEEF", -1, url, sizeof url));
  assert(debrid_resolver("DEADBEEF", -1, url, sizeof url));
  assert(bateuTB[0] == 1 && bateuTB[1] == 1);
  assert(bateuPM[0] == 3);
  OK("TorBox 403 de conta: para nesta busca e passa ao Premiumize");

  // busca nova: o TorBox volta a ser tentado (a conta pode ter sido acertada)
  debrid_nova_busca();
  assert(!debrid_recusa(rec, sizeof rec));
  tbCriar403 = 0;
  assert(debrid_resolver("DEADBEEF", -1, url, sizeof url));
  assert(strstr(url, "torbox.app"));
  assert(bateuTB[1] == 2);
  OK("debrid_nova_busca esquece a recusa");

  // 403 que diz "nao esta em cache" e do TORRENT: o seguinte tenta de novo
  debrid_nova_busca();
  memset(bateuTB, 0, sizeof bateuTB);
  tbCriar403 = 2; pmEmCache = 0;
  assert(!debrid_resolver("DEADBEEF", -1, url, sizeof url));
  assert(!debrid_resolver("DEADBEEF", -1, url, sizeof url));
  assert(bateuTB[1] == 2);
  assert(!debrid_recusa(rec, sizeof rec));
  OK("403 de 'not cached' nao bloqueia o servico");
  tbCriar403 = 0; pmEmCache = 1;
  debrid_esquecer();
}

// CONTA SEM PLANO, registros 1731-1774: TorBox 403 PLAN_RESTRICTED_FEATURE e
// Premiumize "Account not premium.". Diferente do 403 de cima, vale a SESSAO:
// uma busca nova nao volta a perguntar, e com os dois assim o debrid deixa de
// contar como ativo (streams.c descarta os torrents sem url).
static void semPlano(void) {
  char url[4096] = "", rec[64] = "";
  int i;
  debrid_esquecer();
  debrid_definir_chave("torbox", K_TB);
  debrid_definir_chave("premiumize", K_PM);
  debrid_nova_busca();
  memset(bateuTB, 0, sizeof bateuTB); memset(bateuPM, 0, sizeof bateuPM);
  tbCriar403 = 1; pmEmCache = 1; pmSemPlano = 0;
  assert(debrid_resolver("DEADBEEF", -1, url, sizeof url));   // PM ainda serve
  assert(bateuTB[1] == 1);
  assert(debrid_sem_plano() == 2);                  // bit do TorBox
  assert(debrid_ativo());
  // busca nova NAO devolve o TorBox
  for (i = 0; i < 3; i++) { debrid_nova_busca(); url[0] = 0;
    assert(debrid_resolver("DEADBEEF", -1, url, sizeof url)); }
  assert(bateuTB[0] == 1 && bateuTB[1] == 1);
  assert(debrid_recusa(rec, sizeof rec) && !strcmp(rec, "TorBox free-plan"));
  OK("TorBox PLAN_RESTRICTED_FEATURE: fora pela sessao, nao so pela busca");

  // aviso: uma vez so
  assert(debrid_sem_plano_novo() == 2);
  assert(debrid_sem_plano_novo() == 0);
  assert(strstr(debrid_sem_plano_frase(2), "TorBox é gratuita"));
  OK("aviso de conta sem plano sai uma vez por sessao");

  // Premiumize gratuito: o directdl de 200 "Account not premium." e de CONTA
  pmSemPlano = 1;
  debrid_nova_busca();
  memset(bateuPM, 0, sizeof bateuPM);
  for (i = 0; i < 5; i++) { url[0] = 0; assert(!debrid_resolver("DEADBEEF", -1, url, sizeof url)); }
  assert(bateuPM[1] == 1);                          // uma vez, nao cinco
  assert(debrid_sem_plano() == (2 | 4));
  assert(!debrid_ativo());
  assert(strstr(debrid_sem_plano_frase(4), "Premiumize é gratuita"));
  assert(strstr(debrid_sem_plano_frase(6), "contas de debrid"));
  assert(debrid_sem_plano_novo() == 4);
  OK("Premiumize 'Account not premium.': fora pela sessao; sem servico, debrid inativo");

  // chave NOVA do servico volta a valer (a pessoa assinou)
  debrid_definir_chave("premiumize", "outra-chave-pm");
  assert(!(debrid_sem_plano() & 4));
  assert(debrid_ativo());
  pmSemPlano = 0; tbCriar403 = 0;
  debrid_esquecer();
  assert(!debrid_sem_plano());
  OK("chave nova ou logout limpam a conta sem plano");
}

static void premiumize(void) {
  char url[4096] = "";
  debrid_esquecer();
  memset(bateuPM, 0, sizeof bateuPM);
  debrid_definir_chave("premiumize", K_PM);
  assert(debrid_ativo());

  pmEmCache = 1;
  debrid_definir_episodio(2, 5);
  assert(debrid_resolver("deadbeef", -1, url, sizeof url));
  // "link" e nao "stream_link" (o transcodificado)
  assert(!strcmp(url, "https://a.pm.me/dl/BBB/E05.mkv"));
  assert(bateuPM[0] == 1 && bateuPM[1] == 1);
  assert(strstr(corpoCacheCheckPM, "items%5B%5D=magnet%3A%3Fxt%3Durn%3Abtih%3Adeadbeef"));
  assert(strstr(corpoDirectdlPM, "src=magnet%3A%3Fxt%3Durn%3Abtih%3Adeadbeef"));
  OK("Premiumize: cache/check -> transfer/directdl, link do S02E05");

  debrid_definir_episodio(0, 0);
  url[0] = 0;
  assert(debrid_resolver("deadbeef", -1, url, sizeof url));
  assert(!strcmp(url, "https://a.pm.me/dl/AAA/E04.mkv"));   // maior video; sample.txt fora
  OK("Premiumize: filme escolhe o maior video");

  memset(bateuPM, 0, sizeof bateuPM);
  pmEmCache = 0; url[0] = 0;
  assert(!debrid_resolver("deadbeef", -1, url, sizeof url));
  assert(!url[0]);
  assert(bateuPM[0] == 1 && bateuPM[1] == 0);   // nao chega a pedir o link
  OK("Premiumize fora de cache devolve 0 sem pedir directdl");
  pmEmCache = 1;
}


static void adZera(int modo, int a, int b, int c) {
  memset(bateuAD, 0, sizeof bateuAD);
  memset(adSeqStatus, 0, sizeof adSeqStatus);
  adUploadModo = modo; adIdxStatus = 0; adNSeq = 0; adNOrdem = 0;
  if (a >= 0) adSeqStatus[adNSeq++] = a;
  if (b >= 0) adSeqStatus[adNSeq++] = b;
  if (c >= 0) adSeqStatus[adNSeq++] = c;
}

static void alldebrid(void) {
  char url[4096] = "", serv[32]; int pct = 0, r;
  debrid_esquecer();
  debrid_definir_chave("alldebrid", K_AD);
  assert(debrid_ativo() && debrid_origem("alldebrid") == 1);

  // em cache: upload -> status -> files -> unlock, nessa ordem, episodio S02E05
  adZera(0, 4, -1, -1);
  debrid_definir_episodio(2, 5);
  assert(debrid_resolver("DEADBEEF", -1, url, sizeof url));
  assert(!strcmp(url, "https://s1.debrid.it/dl/UNL5/Show.S02E05.mkv"));
  assert(adNOrdem == 4 && adOrdem[0] == 0 && adOrdem[1] == 1 && adOrdem[2] == 2 && adOrdem[3] == 3);
  assert(bateuAD[5] == 1);
  assert(!strcmp(adAuthVisto, "Authorization: Bearer " K_AD));     // chave no cabecalho
  // o link do arquivo (\/ do JSON ja desfeito) vai urlencoded ao unlock
  assert(strstr(adCorpoUnlock, "link=https%3A%2F%2Falldebrid.com%2Ff%2FBBB"));
  OK("AllDebrid: upload -> status -> files (arvore) -> unlock, S02E05, chave so no cabecalho");

  // filme: maior video, sample.txt fora
  adZera(0, 4, -1, -1); url[0] = 0; debrid_definir_episodio(0, 0);
  assert(debrid_resolver("deadbeef", -1, url, sizeof url));
  assert(strstr(url, "UNL4"));
  assert(bateuAD[5] == 0);
  OK("AllDebrid: filme escolhe o maior video");

  // fileIdx do addon (indice 1 na lista plana = E05) vence o maior
  adZera(0, 4, -1, -1); url[0] = 0;
  assert(debrid_resolver("deadbeef", 1, url, sizeof url));
  assert(strstr(url, "UNL5"));
  OK("AllDebrid: fileIdx escolhe o arquivo");

  // folders too long for the readers' buffer: the file name still arrives whole
  adZera(0, 4, -1, -1); url[0] = 0; debrid_definir_episodio(2, 5); adPastaLonga = 1;
  r = debrid_resolver("deadbeef", -1, url, sizeof url); adPastaLonga = 0;
  assert(r && strstr(url, "UNL5"));
  OK("AllDebrid: path longer than 600 bytes keeps the file playable");

  // status em processamento e depois pronto (ready no upload, status 2 -> 4):
  // uma espera de 1 s e segue
  adZera(0, 2, 4, -1); url[0] = 0; debrid_definir_episodio(2, 5);
  assert(debrid_resolver("deadbeef", -1, url, sizeof url));
  assert(bateuAD[1] == 2 && strstr(url, "UNL5"));
  OK("AllDebrid: polling do status ate statusCode 4");

  // AUTOMATICO: fora de cache nao espera, apaga o que acabou de criar (fila,
  // 0 bytes) e marca fora de cache
  adZera(1, 0, -1, -1); url[0] = 0;
  debrid_nova_busca();
  assert(!debrid_resolver("deadbeef", -1, url, sizeof url));
  assert(bateuAD[0] == 1 && bateuAD[1] == 1 && bateuAD[4] == 1 && bateuAD[2] == 0 && bateuAD[3] == 0);
  assert(debrid_fora_de_cache() == 1);
  OK("AllDebrid: fora de cache no automatico -> FORA, magnet novo descartado, contado");

  // ...mas um magnet que ja andava (370 bytes) NAO e apagado
  adZera(1, 1, -1, -1); url[0] = 0;
  assert(!debrid_resolver("deadbeef", -1, url, sizeof url));
  assert(bateuAD[4] == 0);
  OK("AllDebrid: magnet que ja estava baixando nao e apagado");

  // 'ready' mas o status nunca chega a 4 no prazo: automatico nao toca
  adZera(0, 1, 1, 1); url[0] = 0;
  assert(!debrid_resolver("deadbeef", -1, url, sizeof url));
  assert(bateuAD[1] == 3 && bateuAD[2] == 0);
  OK("AllDebrid: timeout do polling no automatico -> nao toca");

  // ESCOLHA MANUAL fora de cache: deixa baixar e diz o progresso
  adZera(1, 1, 1, 1); url[0] = 0; serv[0] = 0;
  r = debrid_resolver_escolhido("deadbeef", -1, url, sizeof url, serv, sizeof serv, &pct);
  assert(r == DEBRID_BAIXANDO && !strcmp(serv, "AllDebrid") && pct == 37);
  assert(bateuAD[4] == 0);                        // nada apagado: a pessoa escolheu
  OK("AllDebrid: escolha manual fora de cache -> baixando 37%, fica na conta");

  // manual e depois pronto
  adZera(1, 1, 4, -1); url[0] = 0; serv[0] = 0; debrid_definir_episodio(2, 5);
  r = debrid_resolver_escolhido("deadbeef", -1, url, sizeof url, serv, sizeof serv, &pct);
  assert(r == 1 && strstr(url, "UNL5"));
  assert(!strcmp(serv, "AllDebrid") && debrid_servico_por_nome(serv) == DEBRID_AD);
  OK("AllDebrid: escolha manual que termina durante a espera toca");

  // statusCode de erro do servico (7 = 20 min sem baixar)
  adZera(0, 7, -1, -1); url[0] = 0;
  assert(!debrid_resolver("deadbeef", -1, url, sizeof url));
  assert(bateuAD[2] == 0 && debrid_ativo());     // erro do torrent, nao da conta
  OK("AllDebrid: statusCode de erro -> nao toca, servico segue valendo");

  // magnet invalido (erro por magnet): do torrent, nao da conta
  adZera(5, -1, -1, -1); url[0] = 0;
  assert(!debrid_resolver("deadbeef", -1, url, sizeof url));
  assert(debrid_ativo() && !debrid_sem_plano());
  {char rec[64]; assert(!debrid_recusa(rec, sizeof rec));}
  OK("AllDebrid: MAGNET_INVALID_URI e do torrent");

  // limite de magnets ativos: recusa da conta NESTA busca ("AllDebrid 429")
  adZera(4, -1, -1, -1); url[0] = 0;
  debrid_nova_busca();
  assert(!debrid_resolver("deadbeef", -1, url, sizeof url));
  { char rec[64]; assert(debrid_recusa(rec, sizeof rec) && !strcmp(rec, "AllDebrid 429")); }
  assert(!debrid_resolver("deadbeef", -1, url, sizeof url));
  assert(bateuAD[0] == 1);                        // a segunda nem tenta
  debrid_nova_busca();
  OK("AllDebrid: MAGNET_TOO_MANY_ACTIVE recusa a conta so nesta busca");

  // nao premium: fora pela sessao, com a frase
  adZera(3, -1, -1, -1); url[0] = 0;
  assert(!debrid_resolver("deadbeef", -1, url, sizeof url));
  assert(debrid_sem_plano() == 8 && !debrid_ativo());
  assert(strstr(debrid_sem_plano_frase(8), "AllDebrid não é premium"));
  assert(!debrid_resolver("deadbeef", -1, url, sizeof url) && bateuAD[0] == 1);
  OK("AllDebrid: MAGNET_MUST_BE_PREMIUM -> conta sem plano, fora pela sessao");

  // chave invalida: sessao inteira, frase propria, log sem a chave que o corpo ecoou
  debrid_definir_chave("alldebrid", K_AD "2");
  assert(!debrid_sem_plano());
  debrid_nova_busca();
  adZera(2, -1, -1, -1); url[0] = 0;
  assert(!debrid_resolver("deadbeef", -1, url, sizeof url));
  assert(debrid_sem_plano() == 8 && !debrid_ativo());
  assert(strstr(debrid_sem_plano_frase(8), "chave do AllDebrid foi recusada"));
  { char rec[64]; assert(debrid_recusa(rec, sizeof rec)); }
  OK("AllDebrid: AUTH_BAD_APIKEY -> chave recusada, fora pela sessao");
}

static void alldebridLocal(void) {
  char url[4096] = "", m[32];
  debrid_esquecer();
  debrid_definir_chave("alldebrid", K_AD);
  assert(debrid_origem("alldebrid") == 1);
  debrid_chave_mascarada("alldebrid", m, sizeof m);
  assert(!strncmp(m, "····", 4));
  assert(!strstr(m, "CHAVE") && strlen(m) < 16);

  // a local vence a da conta
  debrid_definir_chave_local("alldebrid", K_AD_LOCAL);
  assert(debrid_origem("alldebrid") == 2);
  adZera(0, 4, -1, -1); debrid_definir_episodio(0, 0);
  assert(debrid_resolver("deadbeef", -1, url, sizeof url));
  assert(!strcmp(adAuthVisto, "Authorization: Bearer " K_AD_LOCAL));
  OK("chave local vence a da conta");

  // logout tira a da conta e MANTEM a local
  debrid_esquecer();
  assert(debrid_origem("alldebrid") == 2 && debrid_ativo());
  OK("logout mantem a chave local");

  // apagar a local sem conta = sem chave; com conta volta a conta
  debrid_definir_chave_local("alldebrid", "");
  assert(debrid_origem("alldebrid") == 0 && !debrid_ativo());
  debrid_definir_chave("alldebrid", K_AD);
  debrid_definir_chave_local("alldebrid", K_AD_LOCAL);
  debrid_definir_chave_local("alldebrid", "");
  assert(debrid_origem("alldebrid") == 1);
  OK("apagar a local devolve a da conta");

  // outros servicos aceitam chave local pelo mesmo caminho
  debrid_definir_chave_local("torbox", K_TB);
  assert(debrid_origem("torbox") == 2 && debrid_ativo());
  debrid_definir_chave_local("torbox", "");
  debrid_esquecer();
  debrid_definir_chave_local("alldebrid", "");
  assert(!debrid_ativo());
  OK("chave local dos outros servicos");
}

static void alldebridTeste(void) {
  char msg[64], data[16];
  debrid_esquecer();
  assert(!debrid_testar_alldebrid(msg, sizeof msg, data, sizeof data) && !strcmp(msg, "sem chave"));
  debrid_definir_chave_local("alldebrid", K_AD_LOCAL);
  adZera(0, 4, -1, -1); adUserPremium = 1; adUserRuim = 0;
  assert(debrid_testar_alldebrid(msg, sizeof msg, data, sizeof data));
  assert(!strcmp(msg, "premium") && data[2] == '/' && data[5] == '/' && strlen(data) == 10);
  assert(!strstr(msg, "fulano") && !strstr(data, "fulano"));
  assert(strstr(adUrlVista, "/v4/user") && !strcmp(adAuthVisto, "Authorization: Bearer " K_AD_LOCAL));
  assert(debrid_testar_alldebrid(msg, sizeof msg, data, sizeof data) && bateuAD[5] == 1);
  time_t consultado = contaAgora;
  adUserPremium = 0;
  contaAgora += 301;
  assert(!debrid_testar_alldebrid(msg, sizeof msg, data, sizeof data) && !strcmp(msg, "conta sem premium"));
  adUserPremium = 1; adUserRuim = 1;
  contaAgora += 301;
  assert(!debrid_testar_alldebrid(msg, sizeof msg, data, sizeof data) && !strcmp(msg, "chave recusada"));
  contaAgora = consultado;
  adUserRuim = 0;
  debrid_definir_chave_local("alldebrid", "");
  debrid_esquecer();
  OK("Testar chave: premium ate a data, sem premium, chave recusada; sem usuario/e-mail");
}

static void ordem(void) {
  char url[4096] = "";
  // Com TorBox e Premiumize os dois em cache, ganha o TorBox: a ordem e fixa
  // (Real-Debrid, TorBox, Premiumize) para o log ser previsivel.
  debrid_esquecer();
  memset(bateuPM, 0, sizeof bateuPM);
  debrid_definir_chave("premiumize", K_PM);
  debrid_definir_chave("torbox", K_TB);
  debrid_definir_episodio(2, 5);
  assert(debrid_resolver("DEADBEEF", -1, url, sizeof url));
  assert(strstr(url, "torbox.app"));
  assert(bateuPM[0] == 0);          // nem chegou a perguntar ao Premiumize
  OK("com duas chaves o TorBox vem antes do Premiumize");

  // E com as tres, o Real-Debrid vem antes de todo mundo.
  debrid_definir_chave("realdebrid", K_RD);
  memset(bateuTB, 0, sizeof bateuTB);
  url[0] = 0;
  assert(debrid_resolver("DEADBEEF", -1, url, sizeof url));
  assert(strstr(url, "real-debrid.com"));
  assert(bateuTB[0] == 0);
  OK("com as tres chaves o Real-Debrid resolve primeiro");

  debrid_esquecer();
  assert(!debrid_ativo());
}

static void negativaParcial(void) {
  char url[4096] = "";
  int fora = 1;
  debrid_esquecer();
  debrid_definir_chave("torbox", K_TB);
  debrid_definir_chave("premiumize", K_PM);
  tbEmCache = 0; tbCriar403 = 0; pmEmCache = 1; pmSemPlano = 1;
  assert(!debrid_resolver_cache("deadbeef", -1, url, sizeof url, &fora) && !fora);
  debrid_esquecer();
  debrid_definir_chave("torbox", K_TB);
  debrid_definir_chave("premiumize", K_PM);
  pmEmCache = 0; pmSemPlano = 0;
  assert(!debrid_resolver_cache("deadbeef", -1, url, sizeof url, &fora) && fora);
  tbEmCache = pmEmCache = 1;
  debrid_esquecer();
  OK("cache parcial + erro e desconhecido; negativas de todos sao fora de cache");
}

static void soPedidosDo(int servico, int quantidade) {
  int i;
  for (i = 0; i < DEBRID_N; i++) assert(pedidosServico[i] == (i == servico ? quantidade : 0));
}
static void servicoEspecifico(void) {
  static const char *const ids[] = { "realdebrid", "torbox", "premiumize", "alldebrid" };
  static const char *const nomes[] = { "Real-Debrid", "TorBox", "Premiumize", "AllDebrid" };
  static const char *const chaves[] = { K_RD, K_TB, K_PM, K_AD };
  static const char *const urls[] = {
    "https://x.download.real-debrid.com/d/QQ/Show.S02E05.mkv",
    "https://store-1.torbox.app/dl/ZZZ/Show.S02E05.1080p.mkv",
    "https://a.pm.me/dl/BBB/E05.mkv",
    "https://s1.debrid.it/dl/UNL5/Show.S02E05.mkv"
  };
  static const int pedidos[] = { 5, 4, 2, 4 };
  char url[4096] = "link-de-outro-servico";
  int i, fora = 1;
  assert(DEBRID_RD == 0 && DEBRID_TB == 1 && DEBRID_PM == 2 && DEBRID_AD == 3 && DEBRID_N == 4);
  debrid_esquecer();
  memset(pedidosServico, 0, sizeof pedidosServico);
  for (i = 0; i < DEBRID_N; i++) {
    assert(!strcmp(debrid_servico_id(i), ids[i]) && !strcmp(debrid_servico_nome(i), nomes[i]));
    assert(debrid_servico_por_nome(ids[i]) == i && debrid_servico_por_nome(nomes[i]) == i);
    assert(!debrid_servico_disponivel(i));
    assert(!debrid_resolver_servico_cache(i, "DEADBEEF", -1, url, sizeof url, &fora));
    assert(!fora && !url[0]);
  }
  assert(!debrid_servico_id(-1)[0] && !debrid_servico_nome(DEBRID_N)[0]);
  assert(!debrid_servico_disponivel(-1) && !debrid_servico_disponivel(DEBRID_N));
  assert(debrid_servico_por_nome(NULL) == -1 && debrid_servico_por_nome("") == -1);
  assert(debrid_servico_por_nome("AIOStreams TorBox") == -1);
  assert(debrid_servico_por_nome("https://store-1.torbox.app/file") == -1);
  assert(!debrid_resolver_servico_cache(-1, "deadbeef", -1, url, sizeof url, &fora));
  assert(!fora && !url[0]);
  assert(!debrid_resolver_servico_cache(DEBRID_N, "deadbeef", -1, url, sizeof url, &fora));
  soPedidosDo(-1, 0);
  OK("servico especifico: IDs estaveis, desconhecido e sem chave nao fazem pedidos");

  for (i = 0; i < DEBRID_N; i++) debrid_definir_chave(ids[i], chaves[i]);
  tbEmCache = pmEmCache = 1; tbCriar403 = pmSemPlano = tbBaixando = 0;
  debrid_definir_episodio(2, 5);
  // O MESMO hash, com todas as chaves configuradas, produz o link de cada
  // servico pedido. Nenhum cache por hash nem fallback pode devolver outro.
  for (i = 0; i < DEBRID_N; i++) {
    adZera(0, 4, -1, -1);
    memset(pedidosServico, 0, sizeof pedidosServico);
    fora = 1;
    assert(debrid_servico_disponivel(i));
    assert(debrid_resolver_servico_cache(i, "DEADBEEF", -1, url, sizeof url, &fora));
    assert(!fora && !strcmp(url, urls[i]));
    soPedidosDo(i, pedidos[i]);
  }
  // Legacy manual order still picks Real-Debrid first, while exposing the
  // actual winner needed to count this first native link in failover.
  { char serv[32]; int pct;
    assert(debrid_resolver_escolhido("deadbeef", -1, url, sizeof url, serv, sizeof serv, &pct) == 1);
    assert(!strcmp(serv, "Real-Debrid") && debrid_servico_por_nome(serv) == DEBRID_RD); }
  OK("servico especifico: mesmo hash resolve apenas o provedor pedido, sem gerar links nos outros");

  // Negativa de cache do escolhido nao consulta quem tem o mesmo hash em cache.
  pmEmCache = 0; fora = 0;
  memset(pedidosServico, 0, sizeof pedidosServico);
  assert(!debrid_resolver_servico_cache(DEBRID_PM, "deadbeef", -1, url, sizeof url, &fora));
  assert(fora && !url[0] && debrid_servico_disponivel(DEBRID_PM));
  soPedidosDo(DEBRID_PM, 1);
  pmEmCache = 1;
  tbEmCache = 0; fora = 0;
  memset(pedidosServico, 0, sizeof pedidosServico);
  assert(!debrid_resolver_servico_cache(DEBRID_TB, "deadbeef", -1, url, sizeof url, &fora));
  assert(fora && !url[0]);
  soPedidosDo(DEBRID_TB, 1);  // nao chega a createtorrent
  tbEmCache = 1;
  OK("servico especifico: fora de cache nao cai no seguinte nem pede download");

  // Falta de argumento tambem limpa um link antigo sem tocar a rede.
  memset(pedidosServico, 0, sizeof pedidosServico);
  snprintf(url, sizeof url, "%s", urls[DEBRID_RD]);
  assert(!debrid_resolver_servico_cache(DEBRID_TB, NULL, -1, url, sizeof url, &fora));
  assert(!url[0] && !fora);
  assert(!debrid_resolver_servico_cache(DEBRID_TB, "", -1, url, sizeof url, &fora));
  assert(!debrid_resolver_servico_cache(DEBRID_TB, "deadbeef", -1, NULL, sizeof url, &fora));
  assert(!debrid_resolver_servico_cache(DEBRID_TB, "deadbeef", -1, url, 0, &fora));
  soPedidosDo(-1, 0);

  // Uma recusa temporaria desativa so o servico pedido e so nesta busca.
  tbCriar403 = 3;
  memset(pedidosServico, 0, sizeof pedidosServico);
  assert(!debrid_resolver_servico_cache(DEBRID_TB, "deadbeef", -1, url, sizeof url, &fora));
  assert(!url[0] && !fora && !debrid_servico_disponivel(DEBRID_TB));
  assert(debrid_servico_disponivel(DEBRID_PM));
  soPedidosDo(DEBRID_TB, 2);
  memset(pedidosServico, 0, sizeof pedidosServico);
  assert(!debrid_resolver_servico_cache(DEBRID_TB, "deadbeef", -1, url, sizeof url, &fora));
  soPedidosDo(-1, 0);
  debrid_nova_busca();
  assert(debrid_servico_disponivel(DEBRID_TB));
  OK("servico especifico: recusa de conta evita novos pedidos ate a busca seguinte");

  // Conta sem plano continua desativada depois de uma busca nova.
  tbCriar403 = 1;
  assert(!debrid_resolver_servico_cache(DEBRID_TB, "deadbeef", -1, url, sizeof url, &fora));
  assert(!fora && !debrid_servico_disponivel(DEBRID_TB));
  debrid_nova_busca();
  memset(pedidosServico, 0, sizeof pedidosServico);
  assert(!debrid_resolver_servico_cache(DEBRID_TB, "deadbeef", -1, url, sizeof url, &fora));
  assert(!fora && !url[0] && debrid_servico_disponivel(DEBRID_PM));
  soPedidosDo(-1, 0);
  tbCriar403 = 0;
  debrid_esquecer();
  OK("servico especifico: conta sem plano fica de fora sem afetar os outros");
}

static void parser(void) {
  Stream *v = NULL;
  int n = stream_extrair(
    "{\"streams\":[{\"name\":\"Torrentio\",\"title\":\"Show S02E05 1080p\",\"infoHash\":\"abcdef0123\",\"fileIdx\":1},"
    "{\"name\":\"X\",\"externalUrl\":\"https://cdn/x.mp4\"},"
    "{\"name\":\"Y\",\"url\":\"magnet:?xt=urn:btih:ff\"},"
    "{\"name\":\"Z\",\"title\":\"cached\",\"clientResolve\":{\"type\":\"debrid\",\"service\":\"realdebrid\",\"infoHash\":\"0011\",\"isCached\":true}}]}",
    "Torrentio", &v);
  assert(n == 2);
  assert(!v[0].url[0] && !strcmp(v[0].infoHash, "abcdef0123") && v[0].fileIdx == 1);
  assert(!v[1].url[0] && !strcmp(v[1].infoHash, "0011"));
  free(v);
  OK("parser: infoHash no topo e em clientResolve, externalUrl sozinho fora, magnet fora");

  // Marcas de "fora de cache" que os addons mandam de verdade (registros
  // 1136/2191/2501: "⏳ UHD" do AIOStreams; "[TB download]" do Torrentio).
  n = stream_extrair(
    "{\"streams\":[{\"name\":\"\xe2\x8f\xb3 FHD\",\"url\":\"https://aio/p/1\"},"
    "{\"name\":\"\xe2\x9a\xa1 FHD\",\"url\":\"https://aio/p/2\"},"
    "{\"name\":\"[TB download] Torrentio\\n1080p\",\"url\":\"https://t/r/3\"},"
    "{\"name\":\"[TB+] Torrentio\\n1080p WEB-DL\",\"url\":\"https://t/r/4\"},"
    "{\"name\":\"Comet\",\"description\":\"Uncached\",\"url\":\"https://c/5\"}]}",
    "AIOStreams", &v);
  assert(n == 5);
  assert(v[0].foraCache && !v[1].foraCache && v[2].foraCache && !v[3].foraCache && v[4].foraCache);
  free(v);
  OK("parser: marca fora de cache (⏳, [TB download], uncached) e nao a cacheada (⚡, [TB+])");
}

static void contas(void) {
  static const char *ids[] = { "realdebrid", "torbox", "premiumize" };
  static const char *keys[] = { K_RD, K_TB, K_PM };
  char msg[64], data[16], url[4096], serv[32]; int pct, fora;
  for (int q = 0; q < 3; q++) {
    for (contaModo = 0; contaModo < 6; contaModo++) {
      debrid_esquecer();
      debrid_definir_chave(ids[q], keys[q]);
      memset(contaPedidos, 0, sizeof contaPedidos);
      memset(pedidosServico, 0, sizeof pedidosServico);
      assert(debrid_testar_conta(q, msg, sizeof msg, data, sizeof data) == (contaModo == 0));
      assert(!strcmp(msg, contaModo == 0 ? "premium" : contaModo == 1 ? "vencida" : contaModo == 5 ? "conta sem premium"
                             : contaModo == 2 ? "chave recusada" : "sem resposta válida"));
      assert((strlen(data) == 10) == (contaModo == 0));
      // TorBox plan code from user/me: fixtures active/expired are 1, free 0.
      if (q == DEBRID_TB)
        assert(debrid_tb_plano() == (contaModo <= 1 ? 1 : contaModo == 5 ? 0 : -2));
      debrid_testar_conta(q, msg, sizeof msg, data, sizeof data);
      debrid_nova_busca();
      assert(contaPedidos[q] == 1); // cache inclusive erro e nova busca
      if (contaModo == 1 || contaModo == 2 || contaModo == 5) {
        assert(debrid_sem_plano() == (1 << q));
        assert(debrid_sem_plano_frase(1 << q));
        if (contaModo == 1) assert(strstr(debrid_sem_plano_frase(1 << q), "expirou"));
        assert(!debrid_resolver_servico_cache(q, "deadbeef", -1, url, sizeof url, &fora));
        assert(!fora && !url[0]);
        snprintf(url, sizeof url, "stale-link");
        assert(!debrid_resolver_escolhido("deadbeef", -1, url, sizeof url, serv, sizeof serv, &pct));
        assert(!url[0]);
        assert(pedidosServico[q] == 0 && contaPedidos[q] == 1);
        assert(debrid_sem_plano_novo() == (1 << q));
        assert(!debrid_sem_plano_novo());
      } else assert(!debrid_sem_plano());
    }
    // Play faz a consulta antes de criar torrent, sem depender de Ajustes.
    debrid_esquecer(); debrid_definir_chave(ids[q], keys[q]);
    contaModo = 1; memset(pedidosServico, 0, sizeof pedidosServico);
    assert(!debrid_resolver("deadbeef", -1, url, sizeof url));
    assert(!pedidosServico[q] && debrid_sem_plano() == (1 << q));
    // O TTL reabre o caminho de play mesmo sem trocar a chave.
    assert(!debrid_ativo() && !debrid_servico_disponivel(q));
    contaAgora += 301;
    assert(debrid_ativo() && debrid_servico_disponivel(q));
    contaModo = 0;
    assert(debrid_testar_conta(q, msg, sizeof msg, data, sizeof data));
    assert(!debrid_sem_plano());
    // Vencimento conhecido bloqueia mesmo antes do TTL acabar.
    contaAgora = 4070908799; // um segundo antes de 01/01/2099 UTC
    assert(debrid_testar_conta(q, msg, sizeof msg, data, sizeof data));
    contaAgora += 2;
    assert(!debrid_testar_conta(q, msg, sizeof msg, data, sizeof data));
    assert(debrid_sem_plano() == (1 << q));
    contaAgora = 1800000000;
    // Nova credencial invalida o cache, inclusive a negativa anterior.
    contaModo = 0;
    debrid_definir_chave(ids[q], q == DEBRID_RD ? K_RD "2" : q == DEBRID_TB ? K_TB "2" : K_PM "2");
    assert(debrid_testar_conta(q, msg, sizeof msg, data, sizeof data));
    assert(!debrid_sem_plano());
    // Uma resposta antiga nao contamina a chave trocada durante a rede.
    debrid_esquecer(); debrid_definir_chave(ids[q], keys[q]);
    contaModo = 1; contaTrocarChave = 1;
    assert(!debrid_testar_conta(q, msg, sizeof msg, data, sizeof data));
    assert(!debrid_sem_plano());
    contaModo = 0;
    assert(debrid_testar_conta(q, msg, sizeof msg, data, sizeof data));
    // A mesma chave local tambem precisa descartar o resultado do perfil anterior.
    debrid_abrir_sessao(42); debrid_definir_chave_local(ids[q], keys[q]);
    contaModo = 1; contaTrocarPerfil = 1;
    DebridStatusConta status;
    assert(!debrid_testar_conta(q, msg, sizeof msg, data, sizeof data));
    assert(!debrid_status_cache(q, &status) && !debrid_sem_plano());
    assert(debrid_origem(ids[q]) == 2);
    debrid_definir_chave_local(ids[q], "");
  }
  contaModo = 0; debrid_esquecer();
  OK("contas RD/TB/PM: fixtures active/expired/badkey, cache, offline, play e troca de chave");
}

static void torboxStream(void) {
  char texto[] = "token=" K_TB "&key=" K_TB;
  int st = 500;
  debrid_esquecer();
  assert(!debrid_tb_api_get("stream/createstream?id=42", 17, &st) && !st);
  debrid_definir_chave("torbox", K_TB);
  char *resposta = debrid_tb_api_get("stream/createstream?id=42", 17, &st);
  assert(st == 200 && resposta && !strcmp(resposta, "{\"success\":true}"));
  free(resposta);
  debrid_tb_redigir(texto);
  assert(!strcmp(texto, "token=***&key=***"));
}

static void airlock(void) {
  char det[160] = "";
  // sem chave nao ha PUT nenhum
  debrid_esquecer();
  colocarChamadas = 0;
  assert(!debrid_tb_airlock(0, 42, 1, det, sizeof det) && !det[0]);
  assert(colocarChamadas == 0);
  debrid_definir_chave("torbox", K_TB);
  // torrent: liga; a edicao leva so o id e `airlocked`, com o Bearer da chave
  colocarChamadas = 0;
  assert(debrid_tb_airlock(0, 42, 1, det, sizeof det) == 1 && !det[0]);
  assert(colocarChamadas == 1);
  assert(!strcmp(colocarUrl, "https://api.torbox.app/v1/api/torrents/edittorrent"));
  assert(!strcmp(colocarCorpo, "{\"torrent_id\":42,\"airlocked\":true}"));
  assert(!strcmp(colocarAuth, "Authorization: Bearer " K_TB));
  // usenet: desliga, com o id proprio do usenet
  assert(debrid_tb_airlock(1, 7, 0, det, sizeof det) == 1 && !det[0]);
  assert(colocarChamadas == 2);
  assert(!strcmp(colocarUrl, "https://api.torbox.app/v1/api/usenet/editusenetdownload"));
  assert(!strcmp(colocarCorpo, "{\"usenet_download_id\":7,\"airlocked\":false}"));
  assert(!strcmp(colocarAuth, "Authorization: Bearer " K_TB));
  // recusa do plano (HTTP 403): 0 e a frase do TorBox em detalhe
  colocarSt = 403;
  colocarResp = "{\"success\":false,\"error\":\"PLAN_RESTRICTED_FEATURE\",\"detail\":\"Upgrade your plan\"}";
  assert(debrid_tb_airlock(0, 42, 1, det, sizeof det) == 0);
  assert(!strcmp(det, "Upgrade your plan"));
  // 2xx com success:false tambem e recusa
  colocarSt = 200;
  colocarResp = "{\"success\":false,\"error\":\"DOWNLOAD_NOT_CACHED\",\"detail\":\"Torrent is not cached.\"}";
  assert(debrid_tb_airlock(0, 42, 1, det, sizeof det) == 0);
  assert(!strcmp(det, "Torrent is not cached."));
  colocarResp = "{\"success\":true,\"error\":null,\"detail\":\"ok\",\"data\":{}}";
  debrid_esquecer();
  OK("Airlock do TorBox: torrent/usenet, sem chave, recusa de plano e success:false");
}

// tbabrir.c's account calls (owner 25/11/2026): AllDebrid and Real-Debrid
// items found by hash, a fresh link of the playing file, AD upload/delete,
// and RD reusing a torrent it already has instead of a duplicate addMagnet.
#define H40 "deadbeef00000000000000000000000000000000"
static void contasAdRd(void) {
  char id[24], url[4096];
  int pronto, r;
  debrid_esquecer();
  debrid_definir_chave_local("alldebrid", "");
  assert(debrid_conta_disponivel(DEBRID_AD) == 0 && debrid_conta_achar(DEBRID_AD, H40, id, sizeof id, &pronto) == -1);
  debrid_definir_chave("realdebrid", K_RD);
  debrid_definir_chave_local("alldebrid", K_AD_LOCAL);
  assert(debrid_conta_disponivel(DEBRID_AD) == 1 && debrid_conta_disponivel(DEBRID_RD) == 1);

  // AllDebrid: the account list by hash (case free), read once a minute
  adNOrdem = 0; memset(bateuAD, 0, sizeof bateuAD); adListas = 0;
  assert(debrid_conta_achar(DEBRID_AD, H40, id, sizeof id, &pronto) == 1 && !strcmp(id, "555") && pronto);
  assert(debrid_conta_achar(DEBRID_AD, "aaaa000000000000000000000000000000000000", id, sizeof id, &pronto) == 1 &&
         !strcmp(id, "321") && adListas == 1);
  assert(debrid_conta_achar(DEBRID_AD, "bbbb000000000000000000000000000000000000", id, sizeof id, &pronto) == 0);
  assert(debrid_conta_achar(DEBRID_AD, "deadbeef", id, sizeof id, &pronto) == -1);   // not a hash
  OK("AllDebrid account lookup by hash, one list read for several files");

  // the playing file by name, unlocked fresh; no search context needed
  debrid_definir_episodio(0, 0);
  assert(debrid_conta_link(DEBRID_AD, "555", "Show.S02E05.1080p.mkv", 0, -1, url, sizeof url));
  assert(strstr(adCorpoUnlock, "%2Ff%2FBBB") && strstr(url, "/UNL5/"));
  assert(debrid_conta_link(DEBRID_AD, "555", "other-name.mkv", 2000000000ULL, -1, url, sizeof url));
  assert(strstr(adCorpoUnlock, "%2Ff%2FAAA"));   // by size
  OK("AllDebrid fresh link of the playing file (by name, then size)");

  // upload: ready = cached; the list is read again afterwards
  adUploadModo = 0;
  assert(debrid_ad_enviar(H40, id, sizeof id) == 1 && !strcmp(id, "555"));
  adUploadModo = 1;
  assert(debrid_ad_enviar(H40, id, sizeof id) == 0 && !strcmp(id, "555"));
  adUploadModo = 4;
  assert(debrid_ad_enviar(H40, id, sizeof id) == -1);
  adUploadModo = 0;
  assert(debrid_ad_apagar("555") && bateuAD[4] >= 1);
  assert(debrid_conta_achar(DEBRID_AD, H40, id, sizeof id, &pronto) == 1 && adListas == 2);
  OK("AllDebrid upload says cached / not cached / refused; delete");

  // Real-Debrid: a downloaded entry wins over an errored duplicate
  rdListas = 0;
  assert(debrid_conta_achar(DEBRID_RD, H40, id, sizeof id, &pronto) == 1 && !strcmp(id, "RDL1") && pronto && rdListas == 1);
  bateuRDUnrestrict = 0; corpoUnrestrictRD[0] = 0;
  assert(debrid_conta_link(DEBRID_RD, "RDL1", "Show.S02E05.1080p.mkv", 0, -1, url, sizeof url));
  assert(strstr(corpoUnrestrictRD, "link=https%3A%2F%2Freal-debrid.com%2Fd%2FL5"));   // 2nd selected file
  assert(debrid_conta_link(DEBRID_RD, "RDL1", "x.mkv", 2000000000ULL, -1, url, sizeof url));
  assert(strstr(corpoUnrestrictRD, "%2Fd%2FL4"));
  assert(!debrid_conta_link(DEBRID_RD, "RDL1", "Show.S02E03.1080p.mkv", 2100000000ULL, -1, url, sizeof url) && !url[0]);
  assert(!debrid_conta_link(DEBRID_RD, "GONE", "Show.S02E05.1080p.mkv", 0, -1, url, sizeof url));
  OK("Real-Debrid fresh link of a selected file only; an unselected one is not served");
  // two folders with the same file name: the folder decides, then the size
  assert(debrid_conta_link(DEBRID_RD, "RDL2", "Season 2/video.mkv", 0, -1, url, sizeof url));
  assert(strstr(corpoUnrestrictRD, "%2Fd%2FS2"));
  assert(debrid_conta_link(DEBRID_RD, "RDL2", "Extras/Season 2/video.mkv", 0, -1, url, sizeof url));
  assert(strstr(corpoUnrestrictRD, "%2Fd%2FS3"));
  assert(debrid_conta_link(DEBRID_RD, "RDL2", "Season 1/video.mkv", 0, -1, url, sizeof url));
  assert(strstr(corpoUnrestrictRD, "%2Fd%2FS1"));
  assert(debrid_conta_link(DEBRID_RD, "RDL2", "video.mkv", 2000000000ULL, -1, url, sizeof url));
  assert(strstr(corpoUnrestrictRD, "%2Fd%2FS2"));
  OK("Real-Debrid same file name in two folders: the folder or the size picks the file");

  // the account hit is remembered: resolving the hash reuses RDL1, no addMagnet
  corpoAddRD[0] = 0; bateuRDUnrestrict = 0;
  debrid_dica_fonte(H40, -1, "Show.S02E05.1080p.mkv", NULL);
  { int fora = 0;
    r = debrid_resolver_servico_cache(DEBRID_RD, H40, -1, url, sizeof url, &fora); }
  assert(r == 1 && !corpoAddRD[0] && bateuRDUnrestrict && strstr(corpoUnrestrictRD, "%2Fd%2FL5"));
  OK("Real-Debrid resolves a torrent already in the account without a new addMagnet");
  // TorBox's cache check from a thread with no search context (the recovery's
  // thread): it used to answer "no answer" there, so a stuck item was never re-added.
  debrid_definir_chave("torbox", K_TB);
  tbEmCache = 1; assert(debrid_tb_em_cache(H40) == 1);
  tbEmCache = 0; assert(debrid_tb_em_cache(H40) == 0);
  OK("TorBox cache check works outside a search (the recovery's thread)");
  debrid_definir_chave_local("alldebrid", "");
}

static void restaurarNaOrigem(void) {
  char original[200];
  uint64_t sessao;
  debrid_abrir_sessao(991);
  debrid_definir_chave("torbox", K_TB);
  tbEmCache = 1;
  for (int caso = 1; caso <= 2; caso++) {
    unsigned conta = debrid_tb_geracao();
    restaurando = caso;
    assert(debrid_tb_chave_sessao(original, sizeof original, &sessao));
    assert(sessao == 991 && debrid_tb_sessao_atual(sessao) && !strcmp(original, K_TB));
    assert(debrid_tb_apagar_com_chave(77, original) == (caso == 1));
    assert(debrid_tb_geracao() != conta && debrid_tb_sessao_atual(sessao));
    assert(debrid_tb_em_cache_com_chave(H40, original) == 1);
    tbCriar403 = caso == 2;
    assert(debrid_tb_adicionar_com_chave(H40, original) == (caso == 1 ? 77 : -1));
    assert(tbSoCache && controles == caso && criacoesFixas == caso);
    debrid_definir_chave_local("torbox", "");
  }
  restaurando = tbCriar403 = 0;
  debrid_abrir_sessao(992);
  assert(!debrid_tb_sessao_atual(sessao));
  assert(!debrid_tb_chave_sessao(original, sizeof original, &sessao) && !original[0]);
  OK("TorBox restaura com a chave original mesmo depois da troca local");
}

// O token da conta renova: chaves, contexto e geracao continuam, e o pacote de
// chaves pedido antes da renovacao ainda pode chegar. Outra conta recomeca.
static void renovarMantemConta(void) {
  DebridConta c = {0};
  char k[200];
  uint64_t sessao;
  debrid_abrir_sessao(500);
  debrid_definir_chave("torbox", K_TB);
  unsigned conta = debrid_tb_geracao();
  assert(debrid_tb_chave_sessao(k, sizeof k, &sessao));
  assert(!debrid_aplicar_chaves_conta(&c, 501));
  debrid_renovar_sessao(501); debrid_renovar_sessao(500);
  assert(debrid_tb_geracao() == conta && debrid_tb_sessao_atual(sessao) && debrid_ativo());
  for (int q = 0; q < DEBRID_N; q++) if (!strcmp(debrid_servico_id(q), "torbox"))
    snprintf(c.chave[q], sizeof c.chave[q], "%s", K_TB);
  assert(debrid_aplicar_chaves_conta(&c, 500) && debrid_aplicar_chaves_conta(&c, 501));
  assert(debrid_tb_geracao() == conta && !debrid_aplicar_chaves_conta(&c, 502));
  debrid_abrir_sessao(502);
  assert(debrid_tb_geracao() != conta && !debrid_tb_sessao_atual(sessao));
  assert(!debrid_aplicar_chaves_conta(&c, 501));
  debrid_esquecer();
  OK("token refresh keeps debrid keys; another account starts over");
}

int main(void) {
  renovarMantemConta();
  unsigned scope = debrid_tb_geracao();
  debrid_abrir_sessao(100);
  assert(debrid_tb_geracao() != scope);
  scope = debrid_tb_geracao();
  debrid_nova_busca();
  assert(debrid_tb_geracao() == scope);
  debrid_definir_chave("torbox", K_TB);
  assert(debrid_tb_geracao() != scope);
  scope = debrid_tb_geracao();
  debrid_definir_chave("torbox", K_TB);
  assert(debrid_tb_geracao() == scope);
  debrid_definir_chave_local("torbox", "replacement");
  assert(debrid_tb_geracao() != scope);
  debrid_definir_chave_local("torbox", "");
  scope = debrid_tb_geracao();
  debrid_esquecer();
  assert(debrid_tb_geracao() != scope);
  puts("PASS TorBox generation follows session/key changes, not searches");
  static char capt[200000];
  const char *arq = getenv("NUVIO_DEBRID_TEST_LOG");
  int velho, f; FILE *lido; size_t lidos;

  // Captura o stdout do APP. Tudo o que debrid.c imprime vai para o arquivo, e
  // no fim conferimos que nenhuma chave saiu por ali. As chamadas OK() escrevem
  // em stderr de proposito, para continuarem visiveis.
  assert(arq);
  fflush(stdout);
  velho = dup(1);
  f = open(arq, O_RDWR | O_CREAT | O_TRUNC, 0600);
  assert(velho >= 0 && f >= 0);
  assert(dup2(f, 1) >= 0);

  semChaves();
  cacheLote();
  comoNuvioTV();
  especiais();
  realDebrid();
  torbox();
  torbox403();
  torboxP2P();
  semPlano();
  premiumize();
  alldebrid();
  alldebridLocal();
  alldebridTeste();
  contas();
  ordem();
  negativaParcial();
  servicoEspecifico();
  parser();
  torboxStream();
  airlock();
  contasAdRd();
  restaurarNaOrigem();

  fflush(stdout);
  assert(dup2(velho, 1) >= 0);
  close(velho); close(f);

  lido = fopen(arq, "r");
  assert(lido);
  lidos = fread(capt, 1, sizeof capt - 1, lido);
  capt[lidos] = 0;
  fclose(lido);
  remove(arq);

  // NENHUMA CHAVE NO QUE O APP IMPRIME. Vale para as tres, e vale tambem para
  // a URL do requestdl do TorBox, que leva o token na query porque a API nao
  // oferece outro jeito — ela nao pode vazar por um printf de diagnostico.
  assert(!strstr(capt, K_RD));
  assert(!strstr(capt, K_TB));
  assert(!strstr(capt, K_TB_B));
  assert(!strstr(capt, K_PM));
  assert(!strstr(capt, "CHAVE-AD"));               // AllDebrid: conta, "2" e local
  assert(!strstr(capt, "fulano-segredo"));         // nem o usuario da conta
  assert(!strstr(capt, "f@x.com"));
  assert(!strstr(capt, "token="));
  assert(strstr(urlRequestdl, "token=" K_TB));   // o teste de fato passou por la
  // nem o caminho das URLs resolvidas dos tres servicos
  assert(!strstr(capt, "/d/QQ"));
  assert(!strstr(capt, "/dl/ZZZ"));
  assert(!strstr(capt, "/dl/BBB"));
  // mas o host fica, que e o que diagnostica qual servico respondeu
  assert(strstr(capt, "store-1.torbox.app"));
  // AllDebrid: o caminho do link desbloqueado fica de fora, o host fica; e o
  // corpo de erro que ecoou a chave foi cortado
  assert(!strstr(capt, "/dl/UNL"));
  assert(strstr(capt, "s1.debrid.it"));
  assert(strstr(capt, "[debrid] AllDebrid upload: HTTP 200 sem o esperado; error=AUTH_BAD_APIKEY"));
  assert(strstr(capt, "[debrid] AllDebrid: chave recusada; fora pelo resto da sessao"));
  assert(strstr(capt, "[debrid] AllDebrid: recusa da conta (HTTP 401)"));
  assert(strstr(capt, "[debrid] AllDebrid: conta sem plano para a API"));
  assert(strstr(capt, "[debrid] chave local do AllDebrid definida"));
  assert(strstr(capt, "a.pm.me"));
  OK("nenhuma chave e nenhum caminho de link sai no stdout do app");

  // O CORPO DO 403 ESTA NO LOG, com a linha no formato que se procura no D1,
  // e a chave que ele trazia virou ***.
  assert(strstr(capt, "[debrid] TorBox createtorrent: HTTP 403 ("));
  assert(strstr(capt, "PLAN_RESTRICTED_FEATURE"));
  assert(strstr(capt, "key=***"));
  assert(strstr(capt, "Torrent is not cached."));
  assert(strstr(capt, "[debrid] TorBox: recusa da conta (HTTP 403)"));
  assert(strstr(capt, "[debrid] TorBox: conta sem plano para a API; fora pelo resto da sessao"));
  assert(strstr(capt, "[debrid] Premiumize: conta sem plano para a API; fora pelo resto da sessao"));
  // a linha que se procura no D1 quando alguem diz "o P2P nao toca"
  assert(strstr(capt, "[debrid] TorBox: deadbeef baixando no TorBox (37%, estado=downloading)"));
  assert(strstr(capt, "[partes] TorBox airlock on (torrent): HTTP 403, error=PLAN_RESTRICTED_FEATURE"));
  OK("corpo do 403 no log, sem a chave");

  {
    char msg[64] = "", dt[16] = "";
    int st = 0;
    debrid_habilitar(0);
    assert(debrid_ativo() == 0);
    assert(debrid_tb_disponivel() == 0);
    assert(debrid_tb_mylist(0, 0, 1, 1, &st) == NULL);
    assert(!debrid_tb_api_get("stream/createstream?id=42", 17, &st) && !st);
    assert(debrid_tb_link(0, 1, 0, msg, sizeof msg) == 0);
    assert(debrid_tb_adicionar("deadbeefdeadbeefdeadbeefdeadbeefdeadbeef") == -1);
    assert(debrid_tb_airlock(0, 1, 1, msg, sizeof msg) == 0);
    assert(debrid_testar_conta(DEBRID_RD, msg, sizeof msg, dt, sizeof dt) == 0);
    assert(strstr(msg, "desligado"));
    assert(debrid_testar_alldebrid(msg, sizeof msg, dt, sizeof dt) == 0);
    assert(strstr(msg, "desligado"));
    debrid_habilitar(1);
    OK("debrid_habilitar(0) desliga tb_*, testar_conta e alldebrid");
  }

  puts("debrid: tudo ok");
  return 0;
}
