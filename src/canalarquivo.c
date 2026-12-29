#include "canalarquivo.h"
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int igual(const char *a, const char *b) {
  for (; *a && *b; a++, b++) if (tolower((unsigned char)*a) != tolower((unsigned char)*b)) return 0;
  return *a == *b;
}
int carq_codificar(const char *cu, const char *modelo, int dias, const char *url, char *out, size_t n) {
  char t = 0;
  if (!out || !n) return 0;
  out[0] = 0;
  if (!cu) cu = "";
  if (!modelo) modelo = "";
  if (igual(cu, "xc") || igual(cu, "xtream")) t = 'x';
  else if (igual(cu, "flussonic") || igual(cu, "flussonic-hls") || igual(cu, "flussonic-ts") || igual(cu, "fs")) t = 'f';
  else if (igual(cu, "shift") || igual(cu, "timeshift")) t = 's';
  else if (igual(cu, "append")) t = 'a';
  else if (igual(cu, "default") || igual(cu, "vod") || igual(cu, "1") || igual(cu, "true")) t = 'd';
  else if (!cu[0] && modelo[0]) t = strstr(modelo, "://") ? 'd' : 'a';
  else if (!cu[0] && dias > 0) t = 's';
  if (!t) return 0;
  if ((t == 'a' || t == 'd') && !modelo[0]) t = 's';   // sem modelo, o jeito mais comum
  if (t == 'd' && !strstr(modelo, "://")) t = 'a';
  if (t != 'd' && url && !strstr(url, "://")) return 0;
  if (dias <= 0) dias = 7;
  if (dias > 60) dias = 60;
  return snprintf(out, n, "%c%d|%s", t, dias, t == 'a' || t == 'd' ? modelo : "") < (int)n ? 1 : (out[0] = 0, 0);
}
int carq_dias(const char *cod) { return cod && cod[0] ? atoi(cod + 1) : 0; }
int carq_guarda(const char *cod, time_t ini, time_t agora) {
  int d = carq_dias(cod);
  return d > 0 && ini > 0 && ini < agora && agora - ini < (time_t)d * 86400;
}

static int por(char *o, size_t n, size_t *k, const char *s, size_t l) {
  if (*k + l >= n) return 0;
  memcpy(o + *k, s, l); *k += l; o[*k] = 0;
  return 1;
}
static struct tm doPainel(time_t t, int fuso) {
  struct tm m;
  if (fuso == CARQ_LOCAL) {
#ifdef _WIN32
    localtime_s(&m, &t);
#else
    localtime_r(&t, &m);
#endif
  } else {
    t += fuso;
#ifdef _WIN32
    gmtime_s(&m, &t);
#else
    gmtime_r(&t, &m);
#endif
  }
  return m;
}
// "Y-m-d:H-M" (Kodi) sobre um instante.
static void data(char *o, size_t n, const char *f, size_t l, time_t t, int fuso) {
  struct tm m = doPainel(t, fuso);
  size_t k = 0;
  o[0] = 0;
  for (size_t i = 0; i < l && k + 5 < n; i++) {
    switch (f[i]) {
      case 'Y': k += (size_t)snprintf(o + k, n - k, "%04d", m.tm_year + 1900); break;
      case 'm': k += (size_t)snprintf(o + k, n - k, "%02d", m.tm_mon + 1); break;
      case 'd': k += (size_t)snprintf(o + k, n - k, "%02d", m.tm_mday); break;
      case 'H': k += (size_t)snprintf(o + k, n - k, "%02d", m.tm_hour); break;
      case 'M': k += (size_t)snprintf(o + k, n - k, "%02d", m.tm_min); break;
      case 'S': k += (size_t)snprintf(o + k, n - k, "%02d", m.tm_sec); break;
      default: o[k++] = f[i]; o[k] = 0;
    }
  }
}
// Troca {nome}, ${nome}, {nome:N} e {nome:formato}. Nome desconhecido fica como veio.
static int modelar(const char *m, time_t ini, time_t fim, time_t agora, int fuso, char *o, size_t n) {
  size_t k = 0;
  o[0] = 0;
  while (*m) {
    const char *a = m;
    if (*a == '$' && a[1] == '{') a++;
    if (*a == '{') {
      const char *f = strchr(a, '}');
      const char *arg = NULL;
      char nome[32], v[96] = "";
      size_t l;
      if (f && f - a < 60) {
        for (const char *p = a + 1; p < f; p++) if (*p == ':') { arg = p + 1; break; }
        l = (size_t)((arg ? arg - 1 : f) - a - 1);
        if (l && l < sizeof nome) {
          time_t inst = 0;
          long dur = (long)(fim - ini), num = -1;
          memcpy(nome, a + 1, l); nome[l] = 0;
          if (!strcmp(nome, "utc") || !strcmp(nome, "start")) inst = ini;
          else if (!strcmp(nome, "utcend") || !strcmp(nome, "end")) inst = fim;
          else if (!strcmp(nome, "lutc") || !strcmp(nome, "now") || !strcmp(nome, "timestamp")) inst = agora;
          else if (!strcmp(nome, "duration")) num = dur;
          else if (!strcmp(nome, "offset")) num = (long)(agora - ini);
          else if (l == 1 && strchr("YmdHMS", nome[0])) data(v, sizeof v, nome, 1, ini, fuso);
          if (inst && arg) data(v, sizeof v, arg, (size_t)(f - arg), inst, fuso);
          else if (inst) snprintf(v, sizeof v, "%lld", (long long)inst);
          else if (num >= 0) { long d = arg ? atol(arg) : 1; if (d < 1) d = 1; snprintf(v, sizeof v, "%ld", (num + d - 1) / d); }
          if (v[0]) {
            if (!por(o, n, &k, v, strlen(v))) return 0;
            m = f + 1;
            continue;
          }
        }
      }
    }
    if (!por(o, n, &k, m, 1)) return 0;
    m++;
  }
  return 1;
}

// http://host[/live]/usuario/senha/id[.ext]  ->  os pedacos. 0 = nao e um endereco Xtream.
static int xtPartes(const char *u, char *host, size_t nh, char *us, size_t nu, char *se, size_t ns, char *id, size_t ni) {
  const char *p = strstr(u, "://"), *h, *seg[5];
  size_t tam[5];
  int n = 0;
  if (!p || !(h = strchr(p + 3, '/'))) return 0;
  for (p = h; *p == '/' && n < 5; ) {
    const char *f = ++p;
    while (*p && *p != '/' && *p != '?') p++;
    seg[n] = f; tam[n++] = (size_t)(p - f);
    if (*p != '/') break;
  }
  if (*p == '/') return 0;
  { int i = n == 4 && tam[0] == 4 && !strncmp(seg[0], "live", 4) ? 1 : n == 3 ? 0 : -1;
    size_t l;
    if (i < 0 || !tam[i] || !tam[i + 1] || !tam[i + 2]) return 0;
    for (l = 0; l < tam[i + 2] && seg[i + 2][l] >= '0' && seg[i + 2][l] <= '9'; l++) {}
    if (!l || (l < tam[i + 2] && seg[i + 2][l] != '.')) return 0;
    if ((size_t)(h - u) >= nh || tam[i] >= nu || tam[i + 1] >= ns || l >= ni) return 0;
    snprintf(host, nh, "%.*s", (int)(h - u), u); snprintf(us, nu, "%.*s", (int)tam[i], seg[i]);
    snprintf(se, ns, "%.*s", (int)tam[i + 1], seg[i + 1]); snprintf(id, ni, "%.*s", (int)l, seg[i + 2]); }
  return 1;
}

int carq_url(const char *cod, const char *viva, time_t ini, time_t fim, time_t agora,
             int fuso, int ts, char *out, size_t n) {
  const char *modelo, *q;
  char b[4096];
  long dur;
  if (!out || !n) return 0;
  out[0] = 0;
  if (!cod || !cod[0] || !(modelo = strchr(cod, '|')) || ini <= 0 || fim <= ini) return 0;
  modelo++;
  dur = (long)(fim - ini);
  if (!viva) viva = "";
  if (cod[0] == 'd') return modelar(modelo, ini, fim, agora, fuso, out, n) && out[0] ? 1 : (out[0] = 0, 0);
  if (!strstr(viva, "://")) return 0;
  if (cod[0] == 'a') {
    if (!modelar(modelo, ini, fim, agora, fuso, b, sizeof b)) return 0;
    if (b[0] == '?' && strchr(viva, '?')) b[0] = '&';
    return snprintf(out, n, "%s%s", viva, b) < (int)n ? 1 : (out[0] = 0, 0);
  }
  if (cod[0] == 'x') {
    char h[600], u[200], s[200], id[32], d[40];
    if (!xtPartes(viva, h, sizeof h, u, sizeof u, s, sizeof s, id, sizeof id)) return 0;
    data(d, sizeof d, "Y-m-d:H-M", 9, ini, fuso);
    return snprintf(out, n, "%s/timeshift/%s/%s/%ld/%s/%s.%s", h, u, s, (dur + 59) / 60, d, id,
                    !ts && strstr(viva, ".m3u8") ? "m3u8" : "ts") < (int)n ? 1 : (out[0] = 0, 0);
  }
  q = strchr(viva, '?');
  if (cod[0] == 'f') {
    const char *lim = q ? q : viva + strlen(viva), *b0 = lim, *host = strchr(strstr(viva, "://") + 3, '/');
    int hls = lim - viva > 5 && !strncmp(lim - 5, ".m3u8", 5);
    if (!host) return 0;
    while (b0 > host && b0[-1] != '/') b0--;           // .../canal/index.m3u8, .../canal/mpegts
    if (b0 <= host + 1) return 0;
    if (hls && !ts) {
      const char *nome = b0; int l = (int)(lim - 5 - nome);
      return snprintf(out, n, "%.*s%.*s-%lld-%ld.m3u8%s", (int)(b0 - viva), viva, l, nome, (long long)ini, dur, q ? q : "") < (int)n ? 1 : (out[0] = 0, 0);
    }
    return snprintf(out, n, "%.*sarchive-%lld-%ld.ts%s", (int)(b0 - viva), viva, (long long)ini, dur, q ? q : "") < (int)n ? 1 : (out[0] = 0, 0);
  }
  if (cod[0] == 's')
    return snprintf(out, n, "%s%cutc=%lld&lutc=%lld", viva, q ? '&' : '?', (long long)ini, (long long)agora) < (int)n ? 1 : (out[0] = 0, 0);
  return 0;
}
