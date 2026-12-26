#include "nasrede.h"
#include <stdio.h>
#include <string.h>
#if defined(__EMSCRIPTEN__) || defined(_WIN32)
int nasrede_procurar(NasRede *o, int m) { (void)o; (void)m; return 0; }
int nasrede_ler(const unsigned char *p, int l, const char *ip, NasRede *o, int n, int m) { (void)p; (void)l; (void)ip; (void)o; (void)m; return n; }
#else
#include <arpa/inet.h>
#include <errno.h>
#include <fcntl.h>
#include <strings.h>
#include <sys/select.h>
#include <sys/socket.h>
#include <time.h>
#include <unistd.h>

// Nome DNS com compressao. Devolve o deslocamento depois dele, -1 se torto. O primeiro
// rotulo (o nome que a pessoa deu ao aparelho) sai em `um`, o resto em `resto`.
static int nome(const unsigned char *p, int len, int i, char *um, size_t nu, char *resto, size_t nr) {
  int fim = -1, saltos = 0, k = 0;
  size_t r = 0;
  if (nu) um[0] = 0;
  if (nr) resto[0] = 0;
  while (i < len) {
    int c = p[i];
    if (!c) return fim >= 0 ? fim : i + 1;
    if ((c & 0xC0) == 0xC0) {
      if (i + 1 >= len || ++saltos > 16) return -1;
      if (fim < 0) fim = i + 2;
      i = (c & 0x3F) << 8 | p[i + 1];
      continue;
    }
    if (c > 63 || i + 1 + c > len) return -1;
    if (!k++) { if (nu) snprintf(um, nu, "%.*s", c, (const char *)p + i + 1); }
    else if (r + (size_t)c + 2 < nr) { if (r) resto[r++] = '.'; memcpy(resto + r, p + i + 1, (size_t)c); r += (size_t)c; resto[r] = 0; }
    i += c + 1;
  }
  return -1;
}
int nasrede_ler(const unsigned char *p, int len, const char *ip, NasRede *out, int n, int max) {
  int i = 12, q, rr, k;
  if (len < 12 || !(p[2] & 0x80)) return n;
  q = p[4] << 8 | p[5]; rr = (p[6] << 8 | p[7]) + (p[8] << 8 | p[9]) + (p[10] << 8 | p[11]);
  while (q-- > 0) { if ((i = nome(p, len, i, NULL, 0, NULL, 0)) < 0 || (i += 4) > len) return n; }
  while (rr-- > 0) {
    char um[64], tipo[80], inst[64] = "", serv[80] = "";
    int t, dl, porta = 0, dav;
    if ((i = nome(p, len, i, um, sizeof um, tipo, sizeof tipo)) < 0 || i + 10 > len) return n;
    t = p[i] << 8 | p[i + 1]; dl = p[i + 8] << 8 | p[i + 9]; i += 10;
    if (i + dl > len) return n;
    if (t == 12) nome(p, len, i, inst, sizeof inst, serv, sizeof serv);          // PTR
    else if (t == 33 && dl > 6) { snprintf(inst, sizeof inst, "%s", um); snprintf(serv, sizeof serv, "%s", tipo); porta = p[i + 4] << 8 | p[i + 5]; }   // SRV
    i += dl;
    dav = !strncasecmp(serv, "_webdavs._tcp", 13) ? 2 : !strncasecmp(serv, "_webdav._tcp", 12) ? 1 : 0;
    if (!inst[0] || (!dav && strncasecmp(serv, "_smb._tcp", 9))) continue;
    for (k = 0; k < n && strcmp(out[k].ip, ip); k++) {}
    if (k == n) {
      if (n >= max) return n;
      memset(&out[n], 0, sizeof out[n]);
      snprintf(out[n].nome, sizeof out[n].nome, "%s", inst); snprintf(out[n].ip, sizeof out[n].ip, "%s", ip); n++;
    }
    // https ganha de http; sem o SRV, a porta de costume.
    if (dav == 2) { if (porta || strncmp(out[k].url, "https", 5)) snprintf(out[k].url, sizeof out[k].url, "https://%s:%d", ip, porta ? porta : 5006); }
    else if (dav && strncmp(out[k].url, "https", 5) && (porta || !out[k].url[0])) snprintf(out[k].url, sizeof out[k].url, "http://%s:%d", ip, porta ? porta : 5005);
  }
  return n;
}
static long agoraMs(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return (long)(t.tv_sec * 1000 + t.tv_nsec / 1000000); }
static int abre(const char *ip, int porta) {   // a porta responde em 400 ms?
  struct sockaddr_in a = { 0 };
  struct timeval tv = { 0, 400000 };
  fd_set w;
  int fd = socket(AF_INET, SOCK_STREAM, 0), e = 1;
  socklen_t l = sizeof e;
  if (fd < 0) return 0;
  if (fd >= FD_SETSIZE) { close(fd); return 0; }
  a.sin_family = AF_INET; a.sin_port = htons((unsigned short)porta);
  if (inet_pton(AF_INET, ip, &a.sin_addr) != 1) { close(fd); return 0; }
  fcntl(fd, F_SETFL, fcntl(fd, F_GETFL, 0) | O_NONBLOCK);
  if (!connect(fd, (struct sockaddr *)&a, sizeof a)) e = 0;
  else if (errno == EINPROGRESS) { FD_ZERO(&w); FD_SET(fd, &w); if (select(fd + 1, NULL, &w, NULL, &tv) > 0) getsockopt(fd, SOL_SOCKET, SO_ERROR, &e, &l); }
  close(fd);
  return e == 0;
}
int nasrede_procurar(NasRede *out, int max) {
  static const char *const S[] = { "_webdavs", "_webdav", "_smb" };
  unsigned char q[200] = { 0 };
  struct sockaddr_in g = { 0 };
  int fd = socket(AF_INET, SOCK_DGRAM, 0), n = 0, i, k, z = 12, enviados = 0;
  long t0 = agoraMs();
  if (fd < 0) return 0;
  if (fd >= FD_SETSIZE) { close(fd); return 0; }
  q[5] = 3;
  for (i = 0; i < 3; i++) {
    const char *const L[] = { S[i], "_tcp", "local" };
    for (k = 0; k < 3; k++) { size_t c = strlen(L[k]); q[z++] = (unsigned char)c; memcpy(q + z, L[k], c); z += (int)c; }
    q[z++] = 0; q[z++] = 0; q[z++] = 12; q[z++] = 0x80; q[z++] = 1;   // PTR, resposta direto para nos
  }
  g.sin_family = AF_INET; g.sin_port = htons(5353); inet_pton(AF_INET, "224.0.0.251", &g.sin_addr);
  while (agoraMs() - t0 < 2200) {
    struct timeval tv = { 0, 100000 };
    struct sockaddr_in de;
    socklen_t l = sizeof de;
    unsigned char b[4096];
    char ip[40];
    ssize_t r;
    fd_set s;
    if (enviados < 3 && agoraMs() - t0 >= enviados * 500) { sendto(fd, q, (size_t)z, 0, (struct sockaddr *)&g, sizeof g); enviados++; }
    FD_ZERO(&s); FD_SET(fd, &s);
    if (select(fd + 1, &s, NULL, NULL, &tv) <= 0) continue;
    if ((r = recvfrom(fd, b, sizeof b, 0, (struct sockaddr *)&de, &l)) <= 0) continue;
    inet_ntop(AF_INET, &de.sin_addr, ip, sizeof ip);
    n = nasrede_ler(b, (int)r, ip, out, n, max);
  }
  close(fd);
  for (i = 0; i < n; i++) if (!out[i].url[0]) {   // so anunciou SMB: as portas de costume do WebDAV
    if (abre(out[i].ip, 5006)) snprintf(out[i].url, sizeof out[i].url, "https://%s:5006", out[i].ip);
    else if (abre(out[i].ip, 5005)) snprintf(out[i].url, sizeof out[i].url, "http://%s:5005", out[i].ip);
  }
  return n;
}
#endif
