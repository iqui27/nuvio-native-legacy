// URL do push: query preservada depois do caminho, sem vazar URLs no teste.
#include <stdio.h>
#include <string.h>
#include "addonurl.h"
#include "watchstate.h"

int main(void) {
  WsEvento e = {0};
  char url[256];
  e.ev = WS_STOP; strcpy(e.tipo, "movie"); strcpy(e.videoId, "tt0133093");
  e.atMs = e.iniMs = 1000;
  if (!ws_url("https://addon.test/cfg?apikey=fixture", &e, url, sizeof url) ||
      strcmp(url, "https://addon.test/cfg/watch_state/push/movie/tt0133093.json?apikey=fixture")) {
    puts("watchstate_url: query failure"); return 1;
  }
  if (!ws_url("https://addon.test/cfg///?apikey=fixture", &e, url, sizeof url) ||
      strcmp(url, "https://addon.test/cfg/watch_state/push/movie/tt0133093.json?apikey=fixture") ||
      ws_url("https://addon.test/cfg?apikey=fixture", &e, url, 20)) {
    puts("watchstate_url: slash or capacity failure"); return 1;
  }
  if (!ws_pull_url("https://addon.test/cfg?apikey=fixture", NULL, url, sizeof url) ||
      strcmp(url, "https://addon.test/cfg/watch_state/pull.json?apikey=fixture")) {
    puts("watchstate_url: pull query failure"); return 1;
  }
  if (!ws_pull_url("https://addon.test/cfg///?apikey=fixture", "ver:1 2&x?", url, sizeof url) ||
      strcmp(url, "https://addon.test/cfg/watch_state/pull.json?apikey=fixture&since=ver%3A1%202%26x%3F")) {
    puts("watchstate_url: pull since query failure"); return 1;
  }
  if (!ws_pull_url("https://addon.test/cfg", "abc_1", url, sizeof url) ||
      strcmp(url, "https://addon.test/cfg/watch_state/pull.json?since=abc_1")) {
    puts("watchstate_url: pull since plain failure"); return 1;
  }
  if (ws_pull_url("https://addon.test/cfg", "bad\nline", url, sizeof url) ||
      ws_pull_url("ftp://addon.test/cfg", "v1", url, sizeof url) ||
      ws_pull_url("https://addon.test/cfg?apikey=fixture", "v1", url, 24)) {
    puts("watchstate_url: pull invalid input failure"); return 1;
  }
  /* Privacy (Point 6): reject cleartext HTTP except explicit loopback hosts */
  {
    static const char *const badUrls[] = {
      "http://addon.test/cfg",
      "http://localhost.evil.test/cfg",
      "http://127.0.0.1.evil.test/cfg",
      "http://127.0.0.1@evil.test/cfg",
      "http://[::1]@evil.test/cfg",
      "http://127.0.0.1:80@remote.invalid/cfg",
      "http://localhost:80@remote.invalid/cfg",
      "http://[::1]:80@remote.invalid/cfg",
      "http://127.0.0.1:pass@remote.invalid/cfg",
      "http://127.0.0.1:@remote.invalid/cfg",
      "http://127.0.0.1:/cfg",
      "http://127.0.0.1:0/cfg",
      "http://127.0.0.1:080/cfg",
      "http://127.0.0.1:65536/cfg",
      "http://127.0.0.1:80abc/cfg",
      "http://127.0.0.1\\@remote.invalid/cfg",
      "http://127.0.0.1:80#@remote.invalid",
      "https://",
      "https:///cfg"
    };
    static const char *const badManifests[] = {
      "http://127.0.0.1:80@remote.invalid/cfg/manifest.json",
      "http://localhost:80@remote.invalid/cfg/manifest.json",
      "http://[::1]:80@remote.invalid/cfg/manifest.json"
    };
    size_t i;
    char norm[256];
    if (!ws_base_segura("https://addon.test/cfg") ||
        !ws_base_segura("HTTPS://addon.test/cfg") ||
        !ws_base_segura("http://127.0.0.1") ||
        !ws_base_segura("http://127.0.0.1/cfg") ||
        !ws_base_segura("http://127.0.0.1?k=1") ||
        !ws_base_segura("http://127.0.0.1:65535/cfg") ||
        !ws_base_segura("http://127.0.0.1:7000/cfg") ||
        !ws_base_segura("http://localhost:8080/cfg") ||
        !ws_base_segura("http://LOCALHOST:8080/cfg") ||
        !ws_base_segura("http://[::1]/cfg") ||
        !ws_base_segura("http://[::1]:7000/cfg") ||
        !ws_url("http://127.0.0.1:7000/cfg", &e, url, sizeof url) ||
        !ws_pull_url("http://localhost:8080/cfg", "v1", url, sizeof url)) {
      puts("watchstate_url: valid loopback/https policy failure"); return 1;
    }
    for (i = 0; i < sizeof badUrls / sizeof badUrls[0]; i++) {
      if (ws_base_segura(badUrls[i]) ||
          ws_url(badUrls[i], &e, url, sizeof url) ||
          ws_pull_url(badUrls[i], "v1", url, sizeof url)) {
        printf("watchstate_url: should reject %s\n", badUrls[i]); return 1;
      }
    }
    for (i = 0; i < sizeof badManifests / sizeof badManifests[0]; i++) {
      nv_addon_base(badManifests[i], norm, sizeof norm);
      if (ws_base_segura(norm) ||
          ws_url(norm, &e, url, sizeof url) ||
          ws_pull_url(norm, "v1", url, sizeof url)) {
        printf("watchstate_url: should reject normalized %s\n", badManifests[i]); return 1;
      }
    }
  }
  puts("watchstate_url: ok"); return 0;
}
