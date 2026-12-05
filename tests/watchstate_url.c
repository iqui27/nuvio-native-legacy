// URL do push: query preservada depois do caminho, sem vazar URLs no teste.
#include <stdio.h>
#include <string.h>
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
  puts("watchstate_url: ok"); return 0;
}
