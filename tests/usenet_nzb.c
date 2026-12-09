#define SDL_MAIN_HANDLED
#include "naovideo.h"
#include "streams.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void verificarMime(void) {
  const char *url = "https://bridge.test/download";
  assert(naovideo_mime("application/x-nzb", url, 2048));
  assert(naovideo_mime("Application/NZB; charset=UTF-8", url, 2048));
  assert(naovideo_mime("application/x-nzb", "https://bridge.test/movie.mpd", 2048));
  assert(naovideo_mime("application/xml", url, 2048));
  assert(naovideo_mime("text/xml; charset=utf-8", url, 2048));
  assert(naovideo_mime("text/xml", "https://bridge.test/download?token=m3u8", 2048));
  assert(!naovideo_mime("application/xml", "https://bridge.test/movie.MPD?key=x", 2048));
  assert(!naovideo_mime("text/xml", "https://bridge.test/movie.m3u8#fragment", 2048));
  assert(!naovideo_mime("video/mp4", url, 2048));
}

static void verificarNzbPendente(void) {
  Stream *s = NULL;
  int n = stream_extrair("{\"streams\":["
    "{\"nzbUrl\":\"https://index.test/top?id=1\",\"clientResolve\":{\"isCached\":true,"
    "\"nzbUrl\":\"https://index.test/ignored\"}},"
    "{\"nzbUrl\":\"https:///bogus\",\"clientResolve\":{\"nzbUrl\":\"http:\\/\\/index.test\\/nested\"}},"
    "{\"url\":\"HTTPS://index.test/file.NZB?token=1#part\"},"
    "{\"url\":\"https://index.test/\\u0066ile\\u002eNZB\"},"
    "{\"url\":\"https://index.test/post\",\"nzbUrl\":\"https://index.test/post\"},"
    "{\"url\":\"magnet:?xt=urn:btih:0123456789012345678901234567890123456789\","
    "\"nzbUrl\":\"https://index.test/nzb\"},"
    "{\"url\":\"https://index.test/movie.mkv?token=file.nzb\"},"
    "{\"url\":\"https://index.test.nzb\"}]}", "Fixture", &s);
  static const char *const urls[] = {
    "https://index.test/top?id=1", "http://index.test/nested",
    "HTTPS://index.test/file.NZB?token=1#part", "https://index.test/file.NZB",
    "https://index.test/post", "https://index.test/nzb"
  };
  assert(n == 8);
  for (int i = 0; i < 6; i++) {
    assert(!strcmp(s[i].nzbUrl, urls[i]));
    assert(!s[i].url[0] && !s[i].infoHash[0] && s[i].foraCache && !s[i].emCache);
    assert(stream_nzb_pendente(&s[i]));
    assert(s[i].usenetPonte == STREAM_USENET_GENERICA);
  }
  for (int i = 6; i < n; i++) {
    assert(s[i].url[0] && !s[i].nzbUrl[0] && !stream_nzb_pendente(&s[i]));
    assert(stream_usenet_sonda_s(&s[i]) == 10);
  }
  free(s);
}

static void verificarNzbInvalido(void) {
  static const char *const invalidas[] = {
    "ftp://index.test/post", "https://", "http://?token=1", "https://:8080/post",
    "https://user@/post", "https://index.test/a b", "https://index.test/a\\nb",
    "https://index.test/a\\tb", "https://index.test/a\\rb", "https://index.test/a\\bb",
    "https://index.test/a\\fb", "https://index.test/a\\u0000b", "https://index.test/a\\u001fb",
    "https://index.test/a\\u007fb", "https://index.test/a\\\\b"
  };
  char json[256];
  for (size_t i = 0; i < sizeof invalidas / sizeof *invalidas; i++) {
    Stream *s = NULL;
    snprintf(json, sizeof json, "{\"streams\":[{\"nzbUrl\":\"%s\"}]}", invalidas[i]);
    assert(stream_extrair(json, "Fixture", &s) == 0);
    assert(!s);
  }
  Stream *s = NULL;
  assert(stream_extrair("{\"streams\":[{\"url\":\"https://index.test/file.nzb\\u0000trailing\"},"
    "{\"behaviorHints\":{\"proxyHeaders\":{\"request\":{\"nzbUrl\":\"https://index.test/post\"}}}}]}",
    "Fixture", &s) == 0);
  assert(!s);
}

static void verificarLimite(void) {
  char url[2049], json[2176];
  Stream *s = NULL;
  const char *prefixo = "https://index.test/";
  memset(url, 'a', sizeof url);
  memcpy(url, prefixo, strlen(prefixo));
  url[2047] = 0;
  snprintf(json, sizeof json, "{\"streams\":[{\"nzbUrl\":\"%s\"}]}", url);
  assert(stream_extrair(json, "Fixture", &s) == 1);
  assert(!strcmp(url, s->nzbUrl));
  free(s);
  s = NULL;
  url[2047] = 'a'; url[2048] = 0;
  snprintf(json, sizeof json, "{\"streams\":[{\"nzbUrl\":\"%s\"}]}", url);
  assert(stream_extrair(json, "Fixture", &s) == 0);
  assert(!s);
}

static void verificarPontes(void) {
  Stream *s = NULL;
  int n = stream_extrair("{\"streams\":["
    "{\"url\":\"https://video.test/movie.mkv\",\"nzbUrl\":\"https://index.test/post\","
    "\"streamData\":{\"type\":\"Usenet\",\"service\":{\"id\":\"TorBox\",\"cached\":true}},"
    "\"behaviorHints\":{\"proxyHeaders\":{\"request\":{\"Referer\":\"https://bridge.test/\"}}}},"
    "{\"url\":\"https://video.test/movie.mkv\",\"streamData\":{\"service\":{\"id\":\"NZBDAV\"}}},"
    "{\"url\":\"https://altmount.test/play/1\"},"
    "{\"url\":\"https://video.test/v0/store/newz/play/1\"},"
    "{\"url\":\"https://video.test/movie.mp4\",\"behaviorHints\":{\"usenet\":true}},"
    "{\"url\":\"https://video.test/movie.mp4\",\"streamData\":{\"service\":{\"id\":\"torbox\"}}},"
    "{\"url\":\"https://video.test/movie.mp4?key=altmount\"},"
    "{\"infoHash\":\"0123456789012345678901234567890123456789\"}]}", "Fixture", &s);
  static const int pontes[] = {
    STREAM_USENET_TORBOX, STREAM_USENET_NZBDAV, STREAM_USENET_ALTMOUNT,
    STREAM_USENET_STREMTHRU, STREAM_USENET_GENERICA
  };
  assert(n == 8);
  for (int i = 0; i < 5; i++) {
    assert(s[i].url[0] && !stream_nzb_pendente(&s[i]));
    assert(s[i].usenet && s[i].usenetPonte == pontes[i]);
    assert(stream_usenet_sonda_s(&s[i]) == 25);
  }
  assert(!strcmp(s[0].url, "https://video.test/movie.mkv"));
  assert(!strcmp(s[0].nzbUrl, "https://index.test/post"));
  assert(!strcmp(s[0].cabecalhos, "Referer: https://bridge.test/"));
  assert(s[0].emCache && !s[0].foraCache);
  assert(s[7].infoHash[0] && !s[7].url[0]);
  for (int i = 5; i < n; i++) {
    assert(!s[i].usenet && s[i].usenetPonte == STREAM_USENET_NENHUMA);
    assert(!stream_nzb_pendente(&s[i]));
    assert(stream_usenet_sonda_s(&s[i]) == 10);
  }
  assert(stream_usenet_sonda_s(NULL) == 10);
  free(s);
}

int main(void) {
  verificarMime();
  verificarNzbPendente();
  verificarNzbInvalido();
  verificarLimite();
  verificarPontes();
  puts("usenet_nzb: PASS");
  return 0;
}
