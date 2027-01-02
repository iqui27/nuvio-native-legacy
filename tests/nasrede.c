// mDNS: nomes comprimidos, WebDAV ganhando de SMB, e lixo que nao derruba nem inventa.
#include "nasrede.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static unsigned char b[600];
static int z;
static void n8(int v) { b[z++] = (unsigned char)v; }
static void n16(int v) { n8(v >> 8); n8(v & 255); }
static void rot(const char *s) { n8((int)strlen(s)); memcpy(b + z, s, strlen(s)); z += (int)strlen(s); }
static void cab(int rr) { memset(b, 0, sizeof b); z = 0; n16(0); n16(0x8400); n16(0); n16(rr); n16(0); n16(0); }
static void rr(int t, int dl) { n16(t); n16(1); n16(0); n16(120); n16(dl); }
int main(void) {
  NasRede o[4];
  int n, i, ini, p;
  cab(3);
  ini = z; rot("_smb"); rot("_tcp"); rot("local"); n8(0); rr(12, 11); rot("NAS-SALA"); n16(0xC000 | ini);           // PTR com ponteiro
  p = z; rot("NAS-SALA"); rot("_webdavs"); rot("_tcp"); rot("local"); n8(0); rr(33, 8); n16(0); n16(0); n16(5009); n8(0); n8(0);   // SRV
  p = z; rot("_webdav"); rot("_tcp"); rot("local"); n8(0); rr(12, 11); rot("NAS-SALA"); n16(0xC000 | p);
  n = nasrede_ler(b, z, "192.168.0.20", o, 0, 4);
  assert(n == 1 && !strcmp(o[0].nome, "NAS-SALA") && !strcmp(o[0].url, "https://192.168.0.20:5009"));
  cab(1); p = z; rot("_smb"); rot("_tcp"); rot("local"); n8(0); rr(12, 5); rot("PC"); n16(0xC000 | p);
  n = nasrede_ler(b, z, "192.168.0.34", o, n, 4); assert(n == 2 && !o[1].url[0]);
  assert(nasrede_ler(b, z, "192.168.0.34", o, n, 4) == 2 && nasrede_ler(b, z, "192.168.0.35", o, 2, 2) == 2);
  cab(1); p = z; n16(0xC000 | p); rr(12, 2); n16(0xC000 | p); assert(nasrede_ler(b, z, "1.1.1.1", o, 2, 4) == 2);   // ponteiro em circulo
  srand(7);
  for (i = 0; i < 200000; i++) { int k, l = rand() % 200; for (k = 0; k < l; k++) b[k] = (unsigned char)rand(); if (l > 2) b[2] |= 0x80; if (l > 7) { b[4] = 0; b[6] = 0; } nasrede_ler(b, l, "1.1.1.1", o, 0, 4); }
  { NasRede r[8]; int q = getenv("NASREDE_AO_VIVO") ? nasrede_procurar(r, 8) : 0; for (i = 0; i < q; i++) printf("achado: %s\n", r[i].url[0] ? "com webdav" : "so smb"); if (getenv("NASREDE_AO_VIVO")) printf("%d na rede\n", q); }
  puts("nasrede: PASS");
  return 0;
}
