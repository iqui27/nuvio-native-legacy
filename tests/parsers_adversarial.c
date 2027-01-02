#include "m3u.h"
#include "xmltv.h"
#include "legenda.h"
#include "seekrvtt.h"
#include "js.h"
#include "rede.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

char *rede_baixar_bin(const char *url, int segundos, long *n) {
  (void)url; (void)segundos; if (n) *n = 0; return NULL;
}
void ialegtrad_alimentar(const char *corpo, const char *idiomaFaixa, double duracaoSeg) {
  (void)corpo; (void)idiomaFaixa; (void)duracaoSeg;
}
const char *i18n(const char *s) { return s; }

static void canalXml(const char *id, const char *const *nomes, int n, void *u) {
  (void)id; (void)nomes; (void)n; (void)u;
}
static void iconeXml(const char *id, const char *src, void *u) {
  (void)id; (void)src; (void)u;
}
static void programaXml(const char *canal, const char *ini, const char *fim,
                        const char *titulo, const char *desc, const char *icon, void *u) {
  (void)canal; (void)titulo; (void)desc; (void)icon; (void)u;
  (void)xmltv_tempo(ini); (void)xmltv_tempo(fim);
}


static void xmltvUma(const char *dados, size_t n, size_t pedaco);
static void m3uUm(const char *texto);
static void legendaUma(const char *texto);

typedef void (*CasoTxt)(const char *texto, size_t n);
static void mutacoes(const char *base, size_t n, CasoTxt fn) {
  static const unsigned char xors[] = { 0x01, 0x7f, 0xff, '"', '\\', '<', '%', '9', 0x00 };
  if (!n) { fn("", 0); return; }
  for (size_t i = 0; i < n; i += n / 24 + 1) {
    for (size_t k = 0; k < sizeof xors / sizeof xors[0]; k++) {
      char *m = malloc(n + 1);
      memcpy(m, base, n);
      m[i] ^= (char)xors[k];
      m[n] = 0;
      fn(m, n);
      free(m);
    }
  }
}
static void m3uTxt(const char *texto, size_t n) { (void)n; m3uUm(texto); }
static void legendaTxt(const char *texto, size_t n) { (void)n; legendaUma(texto); }
static void xmlTxt(const char *texto, size_t n) { xmltvUma(texto, n, 5); }
static void jsonTxt(const char *texto, size_t n) {
  char dst[256];
  js_texto(texto, texto + n, "id", dst, sizeof dst);
  js_texto_raiz_em(texto, texto + n, "id", dst, sizeof dst);
  js_num(texto, texto + n, "n", -1);
  js_array(texto, texto + n, "arr");
  js_bruto(texto, texto + n, "arr", dst, sizeof dst);
}

static void xmltvUma(const char *dados, size_t n, size_t pedaco) {
  Xmltv x = {0};
  x.canal = canalXml; x.icone = iconeXml; x.programa = programaXml;
  size_t pos = 0;
  assert(xmltv_iniciar(&x));
  if (!pedaco) pedaco = n ? n : 1;
  while (pos < n) {
    size_t k = n - pos < pedaco ? n - pos : pedaco;
    (void)xmltv_alimentar(&x, dados + pos, k);
    pos += k;
  }
  xmltv_fim(&x);
}

static void xmltvCasos(void) {
  static const char xmlBase[] =
    "<tv><channel id=\"c1\"><display-name>Canal</display-name><icon src=\"x.png\"/></channel>"
    "<programme channel=\"c1\" start=\"20261201000000 +0000\" stop=\"20261201010000 +0000\">"
    "<title>T</title><desc>D</desc></programme></tv>";
  static const char *casos[] = {
    "", "<", "<tv", "<channel", "<channel id=", "<channel id=\"c",
    "<channel id=\"c1\"><display-name>sem fim",
    "<channel id=\"c1\"><display-name><![CDATA[sem fim",
    "<programme channel=\"c1\" start=\"999999999999999999999999999999\" stop=\"1\">",
    "<programme channel=\"c1\" start=\"2026\" stop=\"2027\"><title>x</title></programme>",
    "\x1f\x8b" "lixo gzip invalido",
    "\xef\xbb\xbf<tv><channel id=\"\xff\xfe\xfd\"><display-name>\xc0\xaf</display-name></channel></tv>",
    "<channel id=\"c\"><display-name>&amp;&lt;&gt;&quot;&apos;&#x41;&#65;&#999999999999999999999;</display-name></channel>",
    NULL
  };
  for (size_t n = 0; n <= sizeof xmlBase - 1; n++) xmltvUma(xmlBase, n, 1);
  mutacoes(xmlBase, sizeof xmlBase - 1, xmlTxt);
  for (int i = 0; casos[i]; i++) {
    xmltvUma(casos[i], strlen(casos[i]), 1);
    xmltvUma(casos[i], strlen(casos[i]), 7);
    xmltvUma(casos[i], strlen(casos[i]), 16384);
  }
  {
    size_t n = strlen(xmlBase) + 4;
    char *nulo = malloc(n);
    memcpy(nulo, xmlBase, strlen(xmlBase));
    memcpy(nulo + strlen(xmlBase), "\0</x", 4);
    xmltvUma(nulo, n, 3);
    free(nulo);
  }
  {
    size_t n = 70000;
    char *grande = malloc(n + 1);
    const char *inicioGrande = "<programme channel=\"c\" start=\"20261201000000\" stop=\"20261201000100\"><title>";
    size_t nInicio = strlen(inicioGrande);
    memcpy(grande, inicioGrande, nInicio);
    memset(grande + nInicio, 'A', n - nInicio);
    grande[n] = 0;
    xmltvUma(grande, n, 4096);
    free(grande);
  }
  {
    static const char *datas[] = {
      "", "0", "20261201000000", "20261340000000", "99999999999999",
      "20261201000000 +9999", "20261201000000 -9999",
      "20261201000000 +xxxx", "-2147483648", "999999999999999999999999999999999999", NULL
    };
    for (int i = 0; datas[i]; i++) (void)xmltv_tempo(datas[i]);
  }
}

static void m3uUm(const char *texto) {
  size_t n = strlen(texto);
  char *copia = malloc(n + 1);
  M3uCanal *out = calloc(16, sizeof *out);
  char epg[1100];
  int total = 0;
  memcpy(copia, texto, n + 1);
  (void)m3u_processar(copia, "https://provedor.invalid/lista.m3u", out, 16, epg, sizeof epg, &total);
  free(out);
  free(copia);
}

static void m3uCasos(void) {
  static const char base[] =
    "#EXTM3U url-tvg=\"epg.xml\"\n"
    "#EXTINF:-1 tvg-id=\"c1\" tvg-logo=\"logo.png\" group-title=\"G\",Canal\n"
    "#EXTVLCOPT:http-user-agent=agente\n"
    "https://exemplo.invalid/c1|User-Agent=a%20b&Referer=https%3A%2F%2fx\n";
  static const char *casos[] = {
    "", "#", "#EXTM3U", "#EXTINF:", "#EXTINF:-1", "#EXTINF:-1 tvg-id=\"sem fim",
    "#EXTM3U url-tvg=\"sem fim\n#EXTINF:-1,Nome\n",
    "#EXTINF:-1,Nome\njavascript:alert(1)\n",
    "#EXTINF:-1,Nome\nhttps://exemplo.invalid/%zz%0%00\n",
    "#EXTINF:-1,Nome\nhttps://exemplo.invalid/c|User-Agent=%\n",
    "#EXTINF:-1,Nome\nhttps://exemplo.invalid/c|User-Agent=a%0Ab\n",
    "#EXTINF:-1,Nome\nhttps://exemplo.invalid/c|User-Agent=a\r\nInjetado: x\n",
    "#EXTINF:-1,Nome\n//host/c\n#EXTINF:-1,Nome\n../../../etc/passwd\n",
    NULL
  };
  for (size_t n = 0; n <= sizeof base - 1; n++) {
    char *p = malloc(n + 1);
    memcpy(p, base, n); p[n] = 0;
    m3uUm(p);
    free(p);
  }
  mutacoes(base, sizeof base - 1, m3uTxt);
  for (int i = 0; casos[i]; i++) m3uUm(casos[i]);
  {
    size_t n = 1000000;
    char *g = malloc(n + 64);
    int pre = snprintf(g, n + 64, "#EXTINF:-1 tvg-name=\"");
    memset(g + pre, 'A', n); g[pre + (int)n] = 0;
    m3uUm(g);
    free(g);
  }
  {
    const char emb[] = "#EXTINF:-1,Nome\0http://escondido.invalid/\n";
    char *p = malloc(sizeof emb);
    memcpy(p, emb, sizeof emb);
    p[sizeof emb - 1] = 0;
    m3uUm(p);
    free(p);
  }
}

static void legendaUma(const char *texto) {
  LegendaCue *v = NULL;
  int n = legenda_extrair(texto, &v);
  if (n > 0) (void)legenda_cues(0, 0, NULL, 0);
  free(v);
}

static void legendaCasos(void) {
  static const char srt[] = "1\n00:00:01,000 --> 00:00:02,000\nOla\n\n2\n00:00:03.000 --> 00:00:04.000\n<i>oi</i>\n";
  static const char ass[] =
    "[Script Info]\nPlayResX: 1280\nPlayResY: 720\n[V4+ Styles]\n"
    "Format: Name, PrimaryColour, Bold, Italic, Alignment\nStyle: Default,&H00FFFFFF,0,0,2\n"
    "[Events]\nFormat: Layer, Start, End, Style, Name, MarginL, MarginR, MarginV, Effect, Text\n"
    "Dialogue: 0,0:00:01.00,0:00:02.00,Default,,0,0,0,,Ola\\N{\\i1}mundo\n";
  static const char vtt[] = "WEBVTT\n\n00:01.000 --> 00:02.000\nOla\n";
  static const char *casos[] = {
    "", "1", "1\n", "1\n00:00:01,000 --> ", "1\n99:99:99,999 --> 00:00:02,000\nx",
    "1\n-999999999999999999:00:00.000 --> 00:00:01.000\nx",
    "1\n00:00:01.000 --> 999999999999999999999999999:00.000\nx",
    "WEBVTT\n\n00:00:01.000 --> 00:00:02.000\n<tag sem fechar",
    "[Script Info]\nPlayResX: 999999999999999999999999999999999\n[Events]\nDialogue: 0,0:00:01.00,0:00:02.00,Default,,0,0,0,,x",
    "[Events]\nFormat: Start, End, Text\nDialogue: 0:00:01.00,0:00:02.00,{\\pos(999999999999999999999,1e999)}x",
    "[Events]\nDialogue: 0,0:00:01.00,0:00:02.00,Default,,0,0,0,,{\\p999999999999999999999}desenho",
    "[Events]\nDialogue: 0,0:00:01.00,0:00:02.00,Default,,0,0,0,,{\\c&H999999999999999999999&}x",
    "\xff\xfe\x00\x00utf invalido\xc0\xaf\x80\n1\n00:00:01,000 --> 00:00:02,000\nx",
    NULL
  };
  for (size_t n = 0; n <= sizeof srt - 1; n += 3) {
    char *p = malloc(n + 1); memcpy(p, srt, n); p[n] = 0; legendaUma(p); free(p);
  }
  for (size_t n = 0; n <= sizeof ass - 1; n += 7) {
    char *p = malloc(n + 1); memcpy(p, ass, n); p[n] = 0; legendaUma(p); free(p);
  }
  legendaUma(vtt);
  mutacoes(srt, sizeof srt - 1, legendaTxt);
  mutacoes(ass, sizeof ass - 1, legendaTxt);
  for (int i = 0; casos[i]; i++) legendaUma(casos[i]);
  {
    size_t n = 200000;
    char *g = malloc(n + 64);
    int pre = snprintf(g, n + 64, "1\n00:00:01,000 --> 00:00:02,000\n");
    memset(g + pre, 'A', n); g[pre + (int)n] = 0;
    legendaUma(g);
    free(g);
  }
  {
    static const unsigned char utf16[] = {0xff,0xfe,'1',0,'\n',0,'0',0,'x',0xff};
    char *u = legenda_utf8((const char *)utf16, sizeof utf16, NULL);
    free(u);
  }
}

static void vttCasos(void) {
  static const char *casos[] = {
    "", "WEBVTT", "WEBVTT\n\n00:00.000 --> ",
    "WEBVTT\n\n999999999999999999999999999:00.000 --> 999999999999999999999999999:01.000\nhttps://sprites.seekr.tv/a.jpg#xywh=0,0,1,1\n",
    "WEBVTT\n\n1e999:00.000 --> 1e999:01.000\nhttps://sprites.seekr.tv/a.jpg#xywh=0,0,1,1\n",
    "WEBVTT\n\n00:00.000 --> 00:01.000\nhttps://sprites.seekr.tv/a.jpg#xywh=999999999999999999999,0,1,1\n",
    "WEBVTT\n\n00:00.000 --> 00:01.000\nhttps://sprites.seekr.tv/a.jpg?x=1&t=999999999999999999999999#xywh=0,0,1,1\n",
    "WEBVTT\n\n00:00.000 --> 00:01.000\n../../../etc/passwd#xywh=0,0,1,1\n",
    NULL
  };
  for (int i = 0; casos[i]; i++) {
    SeekrVtt v;
    int n = seekr_vtt_ler(casos[i], &v);
    if (i == 3 || i == 4) assert(n == 0);
    if (n > 0) {
      (void)seekr_vtt_cue(&v, 0);
      (void)seekr_vtt_cue_estrita(&v, 0);
    }
    seekr_vtt_liberar(&v);
  }
  {
    // Zeros a esquerda sao digitos validos e nao podem derrubar o recorte.
    const char *zeros =
      "WEBVTT\n\n00:00.000 --> 00:01.000\n"
      "https://sprites.seekr.tv/a.jpg#xywh=0000000,000001,000320,000180\n";
    SeekrVtt v;
    assert(seekr_vtt_ler(zeros, &v) == 1);
    assert(v.cues[0].x == 0 && v.cues[0].y == 1 && v.cues[0].w == 320 && v.cues[0].h == 180);
    seekr_vtt_liberar(&v);
  }
  {
    // LONG_MAX em ms: precisa ser rejeitado sem depender do arredondamento
    // de (long double)LONG_MAX da plataforma.
    const char *limite =
      "WEBVTT\n\n2562047788015:12:55.807 --> 2562047788015:12:56.000\n"
      "https://sprites.seekr.tv/a.jpg#xywh=0,0,1,1\n";
    SeekrVtt v;
    assert(seekr_vtt_ler(limite, &v) == 0);
    seekr_vtt_liberar(&v);
  }
}

static void jsonCasos(void) {
  static const char base[] = "{\"id\":\"tt123\",\"name\":\"Nome\",\"n\":12.5,\"arr\":[{\"x\":1}],\"date\":\"2026-10-19T20:00:00Z\"}";
  static const char *casos[] = {
    "", "{", "{\"id\":", "{\"id\":\"", "{\"id\":\"\\u", "{\"id\":\"\\uD800",
    "{\"id\":\"tt\\u0000x\",\"n\":1e999}", "{\"arr\":[{}",
    "{\"id\":\"../../../x\"}", "{\"id\":\"tt/../../x\"}",
    "{\"date\":\"-2147483648-01-01T00:00:00Z\"}",
    "{\"date\":\"999999999999999999999999999999-01-01T00:00:00Z\"}",
    "{\"n\":999999999999999999999999999999999999999999999999999999}",
    "\xff{\"id\":\"\xc0\xaf\"}", NULL
  };
  char dst[256];
  for (size_t n = 0; n <= sizeof base - 1; n++) {
    char *p = malloc(n ? n : 1);
    memcpy(p, base, n);
    js_texto(p, p + n, "id", dst, sizeof dst);
    js_texto_raiz_em(p, p + n, "id", dst, sizeof dst);
    js_num(p, p + n, "n", -1);
    js_array(p, p + n, "arr");
    js_bruto(p, p + n, "arr", dst, sizeof dst);
    free(p);
  }
  mutacoes(base, sizeof base - 1, jsonTxt);
  for (int i = 0; casos[i]; i++) {
    const char *s = casos[i];
    js_texto(s, NULL, "id", dst, sizeof dst);
    js_texto_raiz(s, "id", dst, sizeof dst);
    js_num(s, NULL, "n", -1);
    js_array(s, NULL, "arr");
    js_bruto(s, NULL, "arr", dst, sizeof dst);
    if (js_texto_raiz(s, "date", dst, sizeof dst)) (void)js_ms_iso(dst);
  }
  {
    static const char *datas[] = {
      "2026-10-19T20:00:00Z", "2026-10-19 20:00:00.123Z",
      "-2147483648-01-01T00:00:00Z", "2147483647-12-31T23:59:59Z",
      "999999999999999999999999-01-01T00:00:00Z", "2026-99-99T99:99:99Z",
      "0000-01-01T00:00:00Z", NULL
    };
    for (int i = 0; datas[i]; i++) (void)js_ms_iso(datas[i]);
    assert(js_ms_iso(datas[0]) > 0);
    assert(js_ms_iso(datas[1]) > 0);
    assert(js_ms_iso(datas[2]) == 0);
    assert(js_ms_iso(datas[3]) == 0);
    assert(js_ms_iso(datas[4]) == 0);
    assert(js_ms_iso(datas[5]) == 0);
    assert(js_ms_iso(datas[6]) == 0);
  }
}

static void urlCasos(void) {
  static const char *urls[] = {
    "", "http://", "https://", "https://@", "https://usuario:senha@host/x?token=segredo#frag",
    "http://host/%", "http://host/%0", "http://host/%zz", "http://host/%00",
    "http://host/../..//etc/passwd", "http://host/\\\\..\\..\\etc",
    "https://exemplo.invalid:999999999999999999999999/x", "https://exemplo.invalid:-1/x",
    "ftp://host/x", "javascript:alert(1)", "http://h\x7fost/x", "http://host/\xff\xfe",
    NULL
  };
  for (int i = 0; urls[i]; i++) {
    char out[512], log[512];
    int tls = 0;
    (void)rede_http_origem(urls[i], out, sizeof out, &tls);
    (void)rede_url_publica(urls[i], out, sizeof out);
    (void)rede_url_log(urls[i], log, sizeof log);
  }
}

int main(void) {
  xmltvCasos();
  m3uCasos();
  legendaCasos();
  vttCasos();
  jsonCasos();
  urlCasos();
  puts("parsers adversariais: ok");
  return 0;
}
