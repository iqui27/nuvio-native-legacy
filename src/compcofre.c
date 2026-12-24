#ifdef _WIN32
#define _CRT_RAND_S
#endif
#include "compcofre.h"
#include "js.h"
#include "tweetnacl.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define PADZ crypto_box_ZEROBYTES       // 32
#define PADC crypto_box_BOXZEROBYTES    // 16

static unsigned char pub[32], sec[32];
static char pubB64[COMPCOFRE_K_MAX];
static int pronto;   // 0 = ainda nao, 1 = ok, -1 = sem sorteio seguro
static int sorteioFalhou;
static struct { char k[COMPCOFRE_K_MAX]; double s; } vistos[24];
static int vistoProx;

void compcofre_apagar(void *p, size_t n) {
  volatile unsigned char *v = p;
  while (n--) *v++ = 0;
}

// O TweetNaCl pede este nome. Sem sorteio seguro, marca a falha: nunca ha reserva fraca.
void randombytes(unsigned char *p, unsigned long long n) {
#ifdef _WIN32
  while (n) {
    unsigned v;
    if (rand_s(&v)) { sorteioFalhou = 1; return; }
    for (int i = 0; i < 4 && n; i++, n--, v >>= 8) *p++ = (unsigned char)v;
  }
#else
  FILE *f = fopen("/dev/urandom", "rb");
  if (!f || fread(p, 1, (size_t)n, f) != (size_t)n) sorteioFalhou = 1;
  if (f) fclose(f);
#endif
}

static const char B64[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
static int b64_de(const unsigned char *p, size_t n, char *dst, size_t cap) {
  size_t o = 0;
  if ((n + 2) / 3 * 4 + 1 > cap) return 0;
  for (size_t i = 0; i < n; i += 3) {
    unsigned v = (unsigned)p[i] << 16 | (i + 1 < n ? p[i + 1] : 0u) << 8 | (i + 2 < n ? p[i + 2] : 0u);
    dst[o++] = B64[v >> 18];
    dst[o++] = B64[v >> 12 & 63];
    dst[o++] = i + 1 < n ? B64[v >> 6 & 63] : '=';
    dst[o++] = i + 2 < n ? B64[v & 63] : '=';
  }
  dst[o] = 0;
  return 1;
}
static int b64_para(const char *s, unsigned char *dst, size_t cap) {
  unsigned v = 0;
  int bits = 0;
  size_t o = 0;
  for (; *s && *s != '='; s++) {
    const char *q = strchr(B64, *s);
    if (!q) return -1;
    v = v << 6 | (unsigned)(q - B64);
    bits += 6;
    if (bits >= 8) {
      bits -= 8;
      if (o >= cap) return -1;
      dst[o++] = (unsigned char)(v >> bits);
    }
  }
  return (int)o;
}

const char *compcofre_chave(void) {
  if (!pronto) {
    sorteioFalhou = 0;
    crypto_box_keypair(pub, sec);
    pronto = !sorteioFalhou && b64_de(pub, sizeof pub, pubB64, sizeof pubB64) ? 1 : -1;
    if (pronto < 0) { pubB64[0] = 0; compcofre_apagar(sec, sizeof sec); }
  }
  return pubB64;
}

static int novo(const char *k, double s) {
  int i, n = (int)(sizeof vistos / sizeof *vistos);
  if (!(s > 0)) return 0;
  for (i = 0; i < n; i++)
    if (!strcmp(vistos[i].k, k)) {
      if (s <= vistos[i].s) return 0;
      vistos[i].s = s;
      return 1;
    }
  i = vistoProx++ % n;
  snprintf(vistos[i].k, sizeof vistos[i].k, "%s", k);
  vistos[i].s = s;
  return 1;
}

int compcofre_abrir(const char *k, const char *n, const char *c, char *dst, size_t cap) {
  static unsigned char m[PADZ + COMPCOFRE_TEXTO_MAX], cx[PADZ + COMPCOFRE_TEXTO_MAX];
  unsigned char kb[32], nb[24];
  int tam, r = -1;
  if (!compcofre_chave()[0] || !k || !n || !c || !dst || strlen(k) >= COMPCOFRE_K_MAX) return -1;
  if (b64_para(k, kb, sizeof kb) != 32 || b64_para(n, nb, sizeof nb) != 24) return -1;
  memset(cx, 0, PADC);
  tam = b64_para(c, cx + PADC, sizeof cx - PADC);
  if (tam <= PADZ - PADC) return -1;
  if (!crypto_box_open(m, cx, (unsigned long long)tam + PADC, nb, kb, sec)) {
    size_t t = (size_t)tam + PADC - PADZ;
    if (t < cap && !memchr(m + PADZ, 0, t)) {
      memcpy(dst, m + PADZ, t);
      dst[t] = 0;
      r = novo(k, dst[0] == '{' && js_fim(dst) ? js_num(dst, js_fim(dst), "s", 0) : 0) ? (int)t : -1;
      if (r < 0) compcofre_apagar(dst, cap);
    }
  }
  compcofre_apagar(m, sizeof m);
  return r;
}

int compcofre_fechar(const char *k, const char *texto, char *n, size_t nCap, char *c, size_t cCap) {
  static unsigned char m[PADZ + COMPCOFRE_TEXTO_MAX], cx[PADZ + COMPCOFRE_TEXTO_MAX];
  unsigned char kb[32], nb[24];
  size_t t = texto ? strlen(texto) : 0;
  int ok;
  if (!compcofre_chave()[0] || !k || !t || t > COMPCOFRE_TEXTO_MAX || b64_para(k, kb, sizeof kb) != 32) return 0;
  sorteioFalhou = 0;
  randombytes(nb, sizeof nb);
  if (sorteioFalhou) return 0;
  memset(m, 0, PADZ);
  memcpy(m + PADZ, texto, t);
  ok = !crypto_box(cx, m, t + PADZ, nb, kb, sec) &&
       b64_de(nb, sizeof nb, n, nCap) && b64_de(cx + PADC, t + PADZ - PADC, c, cCap);
  compcofre_apagar(m, sizeof m);
  return ok;
}

#ifdef NV_TESTE
void compcofre_teste_zerar(void) { pronto = 0; vistoProx = 0; memset(vistos, 0, sizeof vistos); }
#endif
