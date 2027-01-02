// Arquivo do canal (canalarquivo.h): o que a lista declara e o endereco que sai.
#include "../src/canalarquivo.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static char c[600], u[4096];
static void da(const char *cu, const char *m, int d, const char *viva, int ts, const char *quer) {
  assert(carq_codificar(cu, m, d, viva, c, sizeof c));
  assert(carq_url(c, viva, 1700000000, 1700003600, 1700010000, 0, ts, u, sizeof u));
  if (strcmp(u, quer)) { printf("quer %s\n  tem %s\n", quer, u); assert(0); }
}
int main(void) {
  const char *xt = "http://p.tv:8080/live/ana/s3/123.m3u8";
  // 1700000000 = 2023-11-14 22:13:20 UTC
  da("xc", "", 3, xt, 0, "http://p.tv:8080/timeshift/ana/s3/60/2023-11-14:22-13/123.m3u8");
  da("xc", "", 3, xt, 1, "http://p.tv:8080/timeshift/ana/s3/60/2023-11-14:22-13/123.ts");
  da("xc", "", 3, "http://p.tv/ana/s3/123", 0, "http://p.tv/timeshift/ana/s3/60/2023-11-14:22-13/123.ts");
  assert(carq_dias(c) == 3);
  da("shift", "", 0, "http://h/a.m3u8", 0, "http://h/a.m3u8?utc=1700000000&lutc=1700010000");
  assert(carq_dias(c) == 7);
  da("shift", "", 5, "http://h/a.m3u8?t=1", 0, "http://h/a.m3u8?t=1&utc=1700000000&lutc=1700010000");
  da("append", "?utc=${start}&d=${duration}", 5, "http://h/a.m3u8?t=1", 0, "http://h/a.m3u8?t=1&utc=1700000000&d=3600");
  da("default", "http://h/v/{utc}-{duration:60}/{Y}{m}{d}{H}{M}{S}?e={utcend}&o={offset:60}", 5, "http://h/x", 0,
     "http://h/v/1700000000-60/20231114221320?e=1700003600&o=167");
  da("", "http://h/{utc:Y-m-d:H-M}/{lutc}{nada}", 0, "http://h/x", 0, "http://h/2023-11-14:22-13/1700010000{nada}");
  da("flussonic", "", 2, "http://h/canal/index.m3u8?token=x", 0, "http://h/canal/index-1700000000-3600.m3u8?token=x");
  da("fs", "", 2, "http://h/canal/video.m3u8", 0, "http://h/canal/video-1700000000-3600.m3u8");
  da("fs", "", 2, "http://h/canal/index.m3u8", 1, "http://h/canal/archive-1700000000-3600.ts");
  da("fs", "", 2, "http://h/canal/mpegts?token=x", 0, "http://h/canal/archive-1700000000-3600.ts?token=x");
  // fuso do painel
  assert(carq_codificar("xc", "", 3, xt, c, sizeof c) && carq_url(c, xt, 1700000000, 1700003600, 1700010000, -10800, 1, u, sizeof u));
  assert(strstr(u, "/2023-11-14:19-13/"));
  // sem arquivo, e o que nao cabe
  assert(!carq_codificar("", "", 0, "http://h/a", c, sizeof c) && !carq_dias(c));
  assert(!carq_codificar("nada", "", 3, "http://h/a", c, sizeof c));
  assert(carq_codificar("xc", "", 3, "http://h/x/y.m3u8", c, sizeof c) && !carq_url(c, "http://h/x/y.m3u8", 10, 20, 30, 0, 0, u, sizeof u) && !u[0]);
  assert(carq_codificar("shift", "", 3, xt, c, sizeof c) && !carq_url(c, xt, 1700000000, 1700003600, 1700010000, 0, 0, u, 20) && !u[0]);
  assert(!carq_url(c, xt, 20, 20, 30, 0, 0, u, sizeof u));
  // ainda guardado?
  assert(carq_guarda(c, 1700000000, 1700010000) && !carq_guarda(c, 1700000000, 1700000000 + 3 * 86400) && !carq_guarda(c, 1700010000, 1700000000));
  puts("PASS canalarquivo");
  return 0;
}
