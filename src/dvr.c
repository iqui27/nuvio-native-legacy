#include "dvr.h"
#include "dados.h"
#include "idioma.h"
#include "proxyts.h"
#include "usbsonda.h"

#include <math.h>
#include "rede.h"
#include <ctype.h>
#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <time.h>

#if !defined(_WIN32)
#include <arpa/inet.h>
#include <dlfcn.h>
#include <fcntl.h>
#include <netdb.h>
#include <poll.h>
#include <pthread.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <unistd.h>
#endif

// Weak cross-worker hooks so standalone tests link cleanly without full app/ajustes.
#if defined(__APPLE__) && (defined(__GNUC__) || defined(__clang__))
extern int ajustes_dvr_smb_ativo(void) __attribute__((weak_import));
extern int dados_gravar(const char *, const char *) __attribute__((weak_import));
extern int guia_m3u_canal(const char *id, char *url, size_t nu, char *ua, size_t nua,
                          char *ref, size_t nr) __attribute__((weak_import));
extern int xtream_url(const char *id, char *url, unsigned n) __attribute__((weak_import));
extern int p2pmotor_usb_volume(char *out, size_t n) __attribute__((weak_import));
#elif (defined(__GNUC__) || defined(__clang__)) && !defined(_WIN32)
extern int ajustes_dvr_smb_ativo(void) __attribute__((weak));
extern int dados_gravar(const char *, const char *) __attribute__((weak));
extern int guia_m3u_canal(const char *id, char *url, size_t nu, char *ua, size_t nua,
                          char *ref, size_t nr) __attribute__((weak));
extern int xtream_url(const char *id, char *url, unsigned n) __attribute__((weak));
extern int p2pmotor_usb_volume(char *out, size_t n) __attribute__((weak));
#else
extern int ajustes_dvr_smb_ativo(void);
extern int guia_m3u_canal(const char *id, char *url, size_t nu, char *ua, size_t nua,
                          char *ref, size_t nr);
extern int xtream_url(const char *id, char *url, unsigned n);
#endif

#define DVR_MAX_AG 64
#define DVR_MAX_GRAV PROXYTS_DVR_PARTES
#define DVR_ARQ_AGENDA "dvr-agenda.txt"
#define DVR_ARQ_GRAV "dvr-gravacoes.txt"
#define DVR_ARQ_SMB "dvr-smb.txt"
#define DVR_ARQ_SMB_CHAVE "dvr-smb.key"

typedef struct {
  int configurado;
  char host[160];
  char share[128];
  char user[96];
  char pass[160];
} DvrSmbCfg;

#if !defined(_WIN32)
static pthread_mutex_t dvrTrava = PTHREAD_MUTEX_INITIALIZER;
#define DVR_TRAVA() pthread_mutex_lock(&dvrTrava)
#define DVR_DESTRAVA() pthread_mutex_unlock(&dvrTrava)
#else
#define DVR_TRAVA() ((void)0)
#define DVR_DESTRAVA() ((void)0)
#endif

static DvrAgendamento agLista[DVR_MAX_AG];
static int agTotal;
static DvrGravacao gravLista[DVR_MAX_GRAV];
static int gravTotal;
static int carregado;
static char pastaOverride[512];
static char pastaAtual[512];
static DvrSmbCfg smbCfg;
static DvrSmbOps smbOps;
static int temSmbOps;
static int (*resolverFn)(const char *, char *, size_t);
static time_t (*agoraFn)(void);
static time_t ultimoSmbRetry;
static uint32_t idSeq;

typedef struct {
  DvrSmbCfg cfg;
  DvrSmbOps ops;
  int hasOps;
  char id[96];
  char local[512];
} DvrSmbEnvio;
static int smbEnvioAtivo;
static char smbEnvioId[96];

static time_t dvrAgora(void) {
  return agoraFn ? agoraFn() : time(NULL);
}

static int dvrSmbAtivo(void) {
#if (defined(__GNUC__) || defined(__clang__)) && !defined(_WIN32)
  int (*fn)(void) = ajustes_dvr_smb_ativo;
  if (fn) return fn() ? 1 : 0;
  return smbCfg.configurado ? 1 : 0;
#else
  return ajustes_dvr_smb_ativo() ? 1 : 0;
#endif
}

static void limparTab(char *dst, size_t n, const char *src) {
  size_t w = 0;
  if (!dst || !n) return;
  if (!src) { dst[0] = 0; return; }
  for (; *src && w + 1 < n; src++) {
    unsigned char c = (unsigned char)*src;
    if (c == '\t' || c == '\n' || c == '\r') dst[w++] = ' ';
    else if (c >= 0x20) dst[w++] = (char)c;
  }
  dst[w] = 0;
}

static const char *baseDados(void) {
  const char *d = dados_dir();
  if (d && d[0]) return d;
  {
    const char *env = getenv("NUVIO_DADOS");
    return (env && env[0]) ? env : ".";
  }
}

static void arqCaminho(const char *nome, char *out, size_t n) {
  snprintf(out, n, "%s/%s", baseDados(), nome);
}

static void criarPastaRec(const char *path) {
#if !defined(_WIN32)
  char tmp[512];
  size_t len, i;
  if (!path || !path[0]) return;
  snprintf(tmp, sizeof tmp, "%s", path);
  len = strlen(tmp);
  while (len > 1 && tmp[len - 1] == '/') tmp[--len] = 0;
  for (i = 1; i < len; i++) {
    if (tmp[i] == '/') {
      tmp[i] = 0;
      mkdir(tmp, 0755);
      tmp[i] = '/';
    }
  }
  mkdir(tmp, 0755);
#else
  (void)path;
#endif
}

// --- Pure C SHA-256 for SMB local credential obfuscation + MAC ---
static uint32_t rotr32(uint32_t x, uint32_t n) { return (x >> n) | (x << (32 - n)); }

static void dvrSha256(const uint8_t *msg, size_t len, uint8_t out[32]) {
  static const uint32_t k[64] = {
    0x428a2f98u, 0x71374491u, 0xb5c0fbcfu, 0xe9b5dba5u, 0x3956c25bu, 0x59f111f1u, 0x923f82a4u, 0xab1c5ed5u,
    0xd807aa98u, 0x12835b01u, 0x243185beu, 0x550c7dc3u, 0x72be5d74u, 0x80deb1feu, 0x9bdc06a7u, 0xc19bf174u,
    0xe49b69c1u, 0xefbe4786u, 0x0fc19dc6u, 0x240ca1ccu, 0x2de92c6fu, 0x4a7484aau, 0x5cb0a9dcu, 0x76f988dau,
    0x983e5152u, 0xa831c66du, 0xb00327c8u, 0xbf597fc7u, 0xc6e00bf3u, 0xd5a79147u, 0x06ca6351u, 0x14292967u,
    0x27b70a85u, 0x2e1b2138u, 0x4d2c6dfcu, 0x53380d13u, 0x650a7354u, 0x766a0abbu, 0x81c2c92eu, 0x92722c85u,
    0xa2bfe8a1u, 0xa81a664bu, 0xc24b8b70u, 0xc76c51a3u, 0xd192e819u, 0xd6990624u, 0xf40e3585u, 0x106aa070u,
    0x19a4c116u, 0x1e376c08u, 0x2748774cu, 0x34b0bcb5u, 0x391c0cb3u, 0x4ed8aa4au, 0x5b9cca4fu, 0x682e6ff3u,
    0x748f82eeu, 0x78a5636fu, 0x84c87814u, 0x8cc70208u, 0x90befffau, 0xa4506cebu, 0xbef9a3f7u, 0xc67178f2u
  };
  uint32_t h[8] = {
    0x6a09e667u, 0xbb67ae85u, 0x3c6ef372u, 0xa54ff53au,
    0x510e527fu, 0x9b05688cu, 0x1f83d9abu, 0x5be0cd19u
  };
  size_t total = ((len + 9 + 63) / 64) * 64;
  uint8_t *buf = (uint8_t *)calloc(total ? total : 64, 1);
  if (!buf) { memset(out, 0, 32); return; }
  if (len) memcpy(buf, msg, len);
  buf[len] = 0x80;
  {
    uint64_t bits = (uint64_t)len * 8ULL;
    for (int i = 0; i < 8; i++) buf[total - 1 - i] = (uint8_t)(bits >> (i * 8));
  }
  for (size_t off = 0; off < total; off += 64) {
    uint32_t w[64], a, b, c, d, e, f, g, hh;
    for (int i = 0; i < 16; i++) {
      const uint8_t *p = buf + off + i * 4;
      w[i] = ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) | ((uint32_t)p[2] << 8) | p[3];
    }
    for (int i = 16; i < 64; i++) {
      uint32_t s0 = rotr32(w[i - 15], 7) ^ rotr32(w[i - 15], 18) ^ (w[i - 15] >> 3);
      uint32_t s1 = rotr32(w[i - 2], 17) ^ rotr32(w[i - 2], 19) ^ (w[i - 2] >> 10);
      w[i] = w[i - 16] + s0 + w[i - 7] + s1;
    }
    a = h[0]; b = h[1]; c = h[2]; d = h[3]; e = h[4]; f = h[5]; g = h[6]; hh = h[7];
    for (int i = 0; i < 64; i++) {
      uint32_t S1 = rotr32(e, 6) ^ rotr32(e, 11) ^ rotr32(e, 25);
      uint32_t ch = (e & f) ^ ((~e) & g);
      uint32_t t1 = hh + S1 + ch + k[i] + w[i];
      uint32_t S0 = rotr32(a, 2) ^ rotr32(a, 13) ^ rotr32(a, 22);
      uint32_t maj = (a & b) ^ (a & c) ^ (b & c);
      uint32_t t2 = S0 + maj;
      hh = g; g = f; f = e; e = d + t1;
      d = c; c = b; b = a; a = t1 + t2;
    }
    h[0] += a; h[1] += b; h[2] += c; h[3] += d;
    h[4] += e; h[5] += f; h[6] += g; h[7] += hh;
  }
  free(buf);
  for (int i = 0; i < 8; i++) {
    out[i * 4 + 0] = (uint8_t)(h[i] >> 24);
    out[i * 4 + 1] = (uint8_t)(h[i] >> 16);
    out[i * 4 + 2] = (uint8_t)(h[i] >> 8);
    out[i * 4 + 3] = (uint8_t)(h[i]);
  }
}

static int smbChaveSecreta(uint8_t key[32]) {
#if defined(_WIN32)
  (void)key;
  return 0;
#else
  char path[640];
  FILE *f;
  size_t n, feitos;
  int fd, erroAbertura, erroLeitura = 0;
  char tmp[700];
  arqCaminho(DVR_ARQ_SMB_CHAVE, path, sizeof path);
  f = fopen(path, "rb");
  if (f) {
    n = fread(key, 1, 32, f);
    erroLeitura = ferror(f);
    fclose(f);
    if (n == 32) {
      chmod(path, 0600);  // repara chaves escritas por builds anteriores desta branch
      return 1;
    }
    if (erroLeitura) return 0;  // erro transitório não pode apagar uma chave talvez boa
    unlink(path);               // EOF curto: arquivo incompleto/corrompido, recria abaixo
  }
  erroAbertura = errno;
  if (erroAbertura != ENOENT) return 0;
  criarPastaRec(baseDados());
  {
    int rnd = open("/dev/urandom", O_RDONLY);
    ssize_t got = rnd >= 0 ? read(rnd, key, 32) : 0;
    if (rnd >= 0) close(rnd);
    if (got != 32) return 0;
  }
  snprintf(tmp, sizeof tmp, "%s.tmp", path);
  unlink(tmp);
  fd = open(tmp, O_WRONLY | O_CREAT | O_EXCL, 0600);
  if (fd < 0) {
    if (errno != EEXIST) return 0;
    f = fopen(path, "rb");
    if (!f) return 0;
    n = fread(key, 1, 32, f);
    fclose(f);
    return n == 32;
  }
  feitos = 0;
  while (feitos < 32) {
    ssize_t w = write(fd, key + feitos, 32 - feitos);
    if (w < 0 && errno == EINTR) continue;
    if (w <= 0) break;
    feitos += (size_t)w;
  }
  if (close(fd) != 0) feitos = 0;
  if (feitos != 32 || rename(tmp, path) != 0) {
    unlink(tmp);
    return 0;
  }
  return 1;
#endif
}

static void smbKeystream(const uint8_t key[32], const uint8_t nonce[8], uint32_t blk, uint8_t out[32]) {
  uint8_t in[44];
  memcpy(in, key, 32);
  memcpy(in + 32, nonce, 8);
  in[40] = (uint8_t)(blk >> 24);
  in[41] = (uint8_t)(blk >> 16);
  in[42] = (uint8_t)(blk >> 8);
  in[43] = (uint8_t)blk;
  dvrSha256(in, sizeof in, out);
}

static void hexEnc(const uint8_t *in, size_t n, char *out, size_t nout) {
  static const char hx[] = "0123456789abcdef";
  size_t w = 0;
  for (size_t i = 0; i < n && w + 2 < nout; i++) {
    out[w++] = hx[(in[i] >> 4) & 0xF];
    out[w++] = hx[in[i] & 0xF];
  }
  if (nout) out[w] = 0;
}

static int hexVal(char c) {
  if (c >= '0' && c <= '9') return c - '0';
  if (c >= 'a' && c <= 'f') return c - 'a' + 10;
  if (c >= 'A' && c <= 'F') return c - 'A' + 10;
  return -1;
}

static int hexDec(const char *s, uint8_t *out, size_t maxOut, size_t *outN) {
  size_t sl = strlen(s);
  if ((sl & 1u) != 0 || sl / 2 > maxOut) return 0;
  for (size_t i = 0; i < sl / 2; i++) {
    int a = hexVal(s[i * 2]), b = hexVal(s[i * 2 + 1]);
    if (a < 0 || b < 0) return 0;
    out[i] = (uint8_t)((a << 4) | b);
  }
  *outN = sl / 2;
  return 1;
}

static void smbMac(const uint8_t key[32], const uint8_t nonce[8], const DvrSmbCfg *cfg,
                   const uint8_t *cipher, size_t clen, uint8_t macOut[16]) {
  uint8_t dig[32];
  size_t mcap = 64 + strlen(cfg->host) + strlen(cfg->share) + strlen(cfg->user) + clen + 8;
  uint8_t *buf = (uint8_t *)malloc(mcap);
  size_t pos = 0;
  if (!buf) { memset(macOut, 0, 16); return; }
  memcpy(buf + pos, key, 32); pos += 32;
  memcpy(buf + pos, nonce, 8); pos += 8;
  pos += (size_t)snprintf((char *)buf + pos, mcap - pos, "%s|%s|%s|", cfg->host, cfg->share, cfg->user);
  if (clen) { memcpy(buf + pos, cipher, clen); pos += clen; }
  dvrSha256(buf, pos, dig);
  free(buf);
  memcpy(macOut, dig, 16);
}

static int salvarSmb(void) {
  char path[640];
  FILE *f;
  arqCaminho(DVR_ARQ_SMB, path, sizeof path);
  criarPastaRec(baseDados());
  if (!smbCfg.configurado) {
    return remove(path) == 0 || errno == ENOENT;
  }
  uint8_t key[32], nonce[8], cipher[160], mac[16];
  size_t plen = strlen(smbCfg.pass);
  char hNonce[20], hCipher[328], hMac[36];
  if (!smbChaveSecreta(key)) return 0;
#if !defined(_WIN32)
  int fd = open("/dev/urandom", O_RDONLY);
  ssize_t got = fd >= 0 ? read(fd, nonce, sizeof nonce) : 0;
  if (fd >= 0) close(fd);
  if (got != (ssize_t)sizeof nonce) {
#endif
    uint64_t seed = (uint64_t)time(NULL) ^ ((uint64_t)(uintptr_t)&smbCfg << 13) ^ (++idSeq);
    for (int i = 0; i < 8; i++) nonce[i] = (uint8_t)((seed >> (i * 8)) ^ (i * 37));
#if !defined(_WIN32)
  }
#endif
  if (plen >= sizeof cipher) plen = sizeof cipher - 1;
  for (size_t off = 0; off < plen; off += 32) {
    uint8_t ks[32];
    smbKeystream(key, nonce, (uint32_t)(off / 32), ks);
    for (size_t j = 0; j < 32 && off + j < plen; j++)
      cipher[off + j] = (uint8_t)smbCfg.pass[off + j] ^ ks[j];
  }
  smbMac(key, nonce, &smbCfg, cipher, plen, mac);
  hexEnc(nonce, sizeof nonce, hNonce, sizeof hNonce);
  hexEnc(cipher, plen, hCipher, sizeof hCipher);
  hexEnc(mac, sizeof mac, hMac, sizeof hMac);
  char tmp[720];
#if !defined(_WIN32)
  snprintf(tmp, sizeof tmp, "%s.tmp.%ld", path, (long)getpid());
  unlink(tmp);
  int fdOut = open(tmp, O_WRONLY | O_CREAT | O_EXCL, 0600);
  if (fdOut < 0) return 0;
  f = fdopen(fdOut, "w");
  if (!f) {
    close(fdOut);
    unlink(tmp);
    return 0;
  }
#else
  snprintf(tmp, sizeof tmp, "%s.tmp", path);
  f = fopen(tmp, "w");
  if (!f) return 0;
#endif
  int ok = fprintf(f, "%s\t%s\t%s\tnvsmb1:%s:%s:%s\n", smbCfg.host, smbCfg.share, smbCfg.user, hNonce, hCipher, hMac) >= 0;
  if (fclose(f) != 0) ok = 0;
  if (ok && rename(tmp, path) != 0) ok = 0;
  if (!ok) unlink(tmp);
  return ok;
}

static void carregarSmb(void) {
  char path[640], linha[1200];
  FILE *f;
  int macOk = 0;
  memset(&smbCfg, 0, sizeof smbCfg);
  arqCaminho(DVR_ARQ_SMB, path, sizeof path);
  f = fopen(path, "r");
  if (!f) return;
  if (fgets(linha, sizeof linha, f)) {
    char *p = linha, *t1, *t2, *t3, *nl;
    nl = strpbrk(p, "\r\n"); if (nl) *nl = 0;
    t1 = strchr(p, '\t');
    t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    t3 = t2 ? strchr(t2 + 1, '\t') : NULL;
    if (t1 && t2 && t3) {
      *t1 = 0; *t2 = 0; *t3 = 0;
      snprintf(smbCfg.host, sizeof smbCfg.host, "%.159s", p);
      snprintf(smbCfg.share, sizeof smbCfg.share, "%.127s", t1 + 1);
      snprintf(smbCfg.user, sizeof smbCfg.user, "%.95s", t2 + 1);
      const char *enc = t3 + 1;
      if (!strncmp(enc, "nvsmb1:", 7)) {
        char copy[700];
        snprintf(copy, sizeof copy, "%s", enc + 7);
        char *c1 = strchr(copy, ':'), *c2 = c1 ? strchr(c1 + 1, ':') : NULL;
        if (c1 && c2) {
          uint8_t nonce[8], cipher[160], macEsp[16], macGot[16], key[32];
          size_t nn = 0, nc = 0, nm = 0;
          *c1 = 0; *c2 = 0;
          if (hexDec(copy, nonce, sizeof nonce, &nn) && nn == 8 &&
              hexDec(c1 + 1, cipher, sizeof cipher, &nc) &&
              hexDec(c2 + 1, macGot, sizeof macGot, &nm) && nm == 16) {
            if (smbChaveSecreta(key)) {
              smbMac(key, nonce, &smbCfg, cipher, nc, macEsp);
              if (memcmp(macEsp, macGot, 16) == 0) {
                for (size_t off = 0; off < nc; off += 32) {
                  uint8_t ks[32];
                  smbKeystream(key, nonce, (uint32_t)(off / 32), ks);
                  for (size_t j = 0; j < 32 && off + j < nc; j++)
                    smbCfg.pass[off + j] = (char)(cipher[off + j] ^ ks[j]);
                }
                smbCfg.pass[nc] = 0;
                smbCfg.configurado = (smbCfg.host[0] && (smbCfg.share[0] || !strncmp(smbCfg.host, "http", 4))) ? 1 : 0;
                macOk = 1;
              }
            }
          }
        }
      }
    }
  }
  if (!macOk) memset(&smbCfg, 0, sizeof smbCfg);
  fclose(f);
}

// Sem dados.c ligado (testes unitários pequenos), ainda assim nunca abrimos o
// arquivo bom com O_TRUNC: o conteúdo inteiro vai a um temporário irmão e só o
// rename substitui o estado anterior. No app real dados_gravar faz esse commit.
static int gravarLocalAtomico(const char *nome, const char *texto) {
#if defined(_WIN32)
  (void)nome; (void)texto;
  return 0;
#else
  char path[640], tmp[656];
  arqCaminho(nome, path, sizeof path);
  snprintf(tmp, sizeof tmp, "%s.tmp", path);
  FILE *f = fopen(tmp, "w");
  if (!f) return 0;
  size_t n = strlen(texto);
  int ok = fwrite(texto, 1, n, f) == n && fflush(f) == 0;
#if !defined(__EMSCRIPTEN__)
  if (ok) ok = fsync(fileno(f)) == 0;
#endif
  if (fclose(f) != 0) ok = 0;
  if (ok && rename(tmp, path) != 0) ok = 0;
  if (!ok) unlink(tmp);
  return ok;
#endif
}

static int gravarEstadoTexto(const char *nome, const char *texto) {
#if (defined(__GNUC__) || defined(__clang__)) && !defined(_WIN32)
  int (*fn)(const char *, const char *) = dados_gravar;
  if (fn && fn(nome, texto)) return 1;
#endif
  return gravarLocalAtomico(nome, texto);
}

static void salvarAgenda(void) {
  size_t cap = (size_t)DVR_MAX_AG * (sizeof(DvrAgendamento) + 64) + 1, usada = 0;
  char *texto = malloc(cap);
  if (!texto) return;
  texto[0] = 0;
  criarPastaRec(baseDados());
  for (int i = 0; i < agTotal; i++) {
    const DvrAgendamento *a = &agLista[i];
    if (a->estado == DVR_AG_CANCELADO) continue;
    int escrito = snprintf(texto + usada, cap - usada, "%s\t%s\t%s\t%lld\t%lld\t%d\t%d\t%s\t%d\t%d\n",
                           a->canalId, a->canalNome, a->titulo,
                           (long long)a->ini, (long long)a->fim,
                           a->manterN, a->estado, a->arquivo, a->nPartes, a->doArquivo);
    if (escrito < 0 || (size_t)escrito >= cap - usada) { usada = cap; break; }
    usada += (size_t)escrito;
  }
  if (usada < cap) gravarEstadoTexto(DVR_ARQ_AGENDA, texto);
  free(texto);
}

static void salvarGravacoes(void) {
  size_t cap = (size_t)DVR_MAX_GRAV * (sizeof(DvrGravacao) + 64) + 1, usada = 0;
  char *texto = malloc(cap);
  if (!texto) return;
  texto[0] = 0;
  criarPastaRec(baseDados());
  for (int i = 0; i < gravTotal; i++) {
    const DvrGravacao *g = &gravLista[i];
    if (g->smbEstado == DVR_SMB_REMOVIDO && !g->arquivoLocal[0] && !g->caminhoSmb[0]) continue;
    int escrito = snprintf(texto + usada, cap - usada,
                           "%s\t%s\t%s\t%s\t%s\t%s\t%lld\t%lld\t%llu\t%d\t%d\t%d\n",
                           g->id, g->canalId, g->canalNome, g->titulo, g->arquivoLocal, g->caminhoSmb,
                           (long long)g->ini, (long long)g->fim, g->bytes,
                           g->manterN, g->smbEstado, g->smbTentativas);
    if (escrito < 0 || (size_t)escrito >= cap - usada) { usada = cap; break; }
    usada += (size_t)escrito;
  }
  if (usada < cap) gravarEstadoTexto(DVR_ARQ_GRAV, texto);
  free(texto);
}

static int dividirCampos(char *linha, char **out, int max) {
  int n = 0;
  char *p = linha;
  while (n < max) {
    out[n++] = p;
    char *tab = strchr(p, '\t');
    if (!tab) break;
    *tab = 0;
    p = tab + 1;
  }
  return n;
}

static void carregarDados(void) {
  char path[640], linha[2048];
  FILE *f;
  if (carregado) return;
  carregado = 1;
  agTotal = 0;
  gravTotal = 0;
  carregarSmb();
  arqCaminho(DVR_ARQ_AGENDA, path, sizeof path);
  f = fopen(path, "r");
  if (f) {
    while (agTotal < DVR_MAX_AG && fgets(linha, sizeof linha, f)) {
      char *nl = strpbrk(linha, "\r\n"); if (nl) *nl = 0;
      char *c[10];
      int campos = dividirCampos(linha, c, 10);
      if (campos >= 7) {
        DvrAgendamento *a = &agLista[agTotal++];
        memset(a, 0, sizeof *a);
        snprintf(a->canalId, sizeof a->canalId, "%s", c[0]);
        snprintf(a->canalNome, sizeof a->canalNome, "%s", c[1]);
        snprintf(a->titulo, sizeof a->titulo, "%s", c[2]);
        a->ini = (time_t)atoll(c[3]);
        a->fim = (time_t)atoll(c[4]);
        a->manterN = atoi(c[5]);
        a->estado = atoi(c[6]);
        if (a->estado == DVR_AG_GRAVANDO) a->estado = DVR_AG_PENDENTE; // recovered after restart
        if (campos >= 8) snprintf(a->arquivo, sizeof a->arquivo, "%s", c[7]);
        if (campos >= 9) a->nPartes = atoi(c[8]);
        if (campos >= 10) a->doArquivo = atoi(c[9]) != 0;
        if (a->nPartes < 0 || a->nPartes > PROXYTS_DVR_PARTES) a->nPartes = 0;
      }
    }
    fclose(f);
  }
  arqCaminho(DVR_ARQ_GRAV, path, sizeof path);
  f = fopen(path, "r");
  if (f) {
    while (gravTotal < DVR_MAX_GRAV && fgets(linha, sizeof linha, f)) {
      char *nl = strpbrk(linha, "\r\n"); if (nl) *nl = 0;
      char *c[12];
      if (dividirCampos(linha, c, 12) >= 12) {
        DvrGravacao *g = &gravLista[gravTotal++];
        memset(g, 0, sizeof *g);
        snprintf(g->id, sizeof g->id, "%s", c[0]);
        snprintf(g->canalId, sizeof g->canalId, "%s", c[1]);
        snprintf(g->canalNome, sizeof g->canalNome, "%s", c[2]);
        snprintf(g->titulo, sizeof g->titulo, "%s", c[3]);
        snprintf(g->arquivoLocal, sizeof g->arquivoLocal, "%s", c[4]);
        snprintf(g->caminhoSmb, sizeof g->caminhoSmb, "%s", c[5]);
        g->ini = (time_t)atoll(c[6]);
        g->fim = (time_t)atoll(c[7]);
        g->bytes = strtoull(c[8], NULL, 10);
        g->manterN = atoi(c[9]);
        g->smbEstado = atoi(c[10]);
        g->smbTentativas = atoi(c[11]);
      }
    }
    fclose(f);
  }
}

void dvr_reiniciar_estado(void) {
  DVR_TRAVA();
  for (int i = 0; i < agTotal; i++) {
    if (agLista[i].slotId > 0) proxyts_dvr_parar(agLista[i].slotId);
  }
  agTotal = 0;
  gravTotal = 0;
  carregado = 0;
  memset(&smbCfg, 0, sizeof smbCfg);
  memset(&smbOps, 0, sizeof smbOps);
  temSmbOps = 0;
  pastaOverride[0] = 0;
  pastaAtual[0] = 0;
  resolverFn = NULL;
  agoraFn = NULL;
  ultimoSmbRetry = 0;
  DVR_DESTRAVA();
}

int dvr_suportado(char *motivo, size_t n) {
  const char *msg = "";
  int sup = 1;
#if defined(NV_WEBOS)
  sup = 0;
  msg = i18n("Nesta TV, o webOS não permite gravar em disco nem enviar gravações pela rede.");
#elif defined(NV_TPK)
  sup = 0;
  msg = i18n("Nesta TV, o Tizen não permite gravar em disco nem enviar gravações pela rede.");
#elif defined(__EMSCRIPTEN__) || defined(_WIN32)
  sup = 0;
  msg = i18n("DVR agendado e espelhamento SMB não estão disponíveis nesta plataforma.");
#endif
  if (motivo && n) snprintf(motivo, n, "%s", msg);
  return sup;
}

void dvr_definir_pasta(const char *pasta) {
  DVR_TRAVA();
  snprintf(pastaOverride, sizeof pastaOverride, "%s", pasta ? pasta : "");
  DVR_DESTRAVA();
}

const char *dvr_pasta(void) {
  DVR_TRAVA();
  if (pastaOverride[0]) {
    snprintf(pastaAtual, sizeof pastaAtual, "%s", pastaOverride);
  } else {
    snprintf(pastaAtual, sizeof pastaAtual, "%s/dvr", baseDados());
  }
  DVR_DESTRAVA();
  return pastaAtual;
}

void dvr_definir_resolvedor(int (*resolver)(const char *canalId, char *url, size_t nurl)) {
  DVR_TRAVA();
  resolverFn = resolver;
  DVR_DESTRAVA();
}

void dvr_definir_agora(time_t (*fn)(void)) {
  DVR_TRAVA();
  agoraFn = fn;
  DVR_DESTRAVA();
}

void dvr_smb_definir_ops(const DvrSmbOps *ops) {
  DVR_TRAVA();
  if (ops) {
    smbOps = *ops;
    temSmbOps = 1;
  } else {
    memset(&smbOps, 0, sizeof smbOps);
    temSmbOps = 0;
  }
  DVR_DESTRAVA();
}

int dvr_agendar(const char *canalId, const char *canalNome, const char *titulo,
                time_t ini, time_t fim, int manterN) {
  if (!dvr_suportado(NULL, 0)) return 0;
  if (!canalId || !canalId[0] || fim <= ini) return 0;
  DVR_TRAVA();
  carregarDados();
  for (int i = 0; i < agTotal; i++) {
    if (!strcmp(agLista[i].canalId, canalId) && agLista[i].ini == ini) {
      limparTab(agLista[i].canalNome, sizeof agLista[i].canalNome, canalNome);
      limparTab(agLista[i].titulo, sizeof agLista[i].titulo, titulo);
      agLista[i].fim = fim;
      agLista[i].manterN = manterN > 0 ? manterN : 0;
      if (agLista[i].estado != DVR_AG_GRAVANDO) agLista[i].doArquivo = 0;
      if (agLista[i].estado == DVR_AG_CANCELADO || agLista[i].estado == DVR_AG_CONCLUIDO ||
          agLista[i].estado == DVR_AG_ERRO) {
        agLista[i].estado = DVR_AG_PENDENTE;
        agLista[i].slotId = 0;
        agLista[i].arquivo[0] = 0;
        agLista[i].nPartes = 0;
        agLista[i].erroMsg[0] = 0;
      }
      salvarAgenda();
      DVR_DESTRAVA();
      return 1;
    }
  }
  if (agTotal >= DVR_MAX_AG) {
    for (int i = 0; i < agTotal; i++) {
      if (agLista[i].estado == DVR_AG_CANCELADO || agLista[i].estado == DVR_AG_CONCLUIDO ||
          agLista[i].estado == DVR_AG_ERRO) {
        memmove(&agLista[i], &agLista[i + 1], (size_t)(agTotal - 1 - i) * sizeof agLista[0]);
        agTotal--;
        break;
      }
    }
  }
  if (agTotal >= DVR_MAX_AG) { DVR_DESTRAVA(); return 0; }
  {
    DvrAgendamento *a = &agLista[agTotal++];
    memset(a, 0, sizeof *a);
    limparTab(a->canalId, sizeof a->canalId, canalId);
    limparTab(a->canalNome, sizeof a->canalNome, canalNome && canalNome[0] ? canalNome : canalId);
    limparTab(a->titulo, sizeof a->titulo, titulo ? titulo : "");
    a->ini = ini;
    a->fim = fim;
    a->manterN = manterN > 0 ? manterN : 0;
    a->estado = DVR_AG_PENDENTE;
  }
  salvarAgenda();
  DVR_DESTRAVA();
  return 1;
}

static void normalizarShare(const char *src, char *dst, size_t n) {
  const char *p = src ? src : "";
  while (*p == '/' || *p == '\\') p++;
  limparTab(dst, n, p);
  for (char *q = dst; *q; q++) if (*q == '\\') *q = '/';
  size_t l = strlen(dst);
  while (l > 0 && dst[l - 1] == '/') dst[--l] = 0;
}

int dvr_smb_configurar(const char *host, const char *share, const char *user, const char *pass) {
  char h[160], s[128], u[96], pw[160];
  if (!dvr_suportado(NULL, 0)) return 0;
  if (!host || !host[0] || !share || !share[0]) return 0;
  limparTab(h, sizeof h, host);
  normalizarShare(share, s, sizeof s);
  limparTab(u, sizeof u, user ? user : "");
  snprintf(pw, sizeof pw, "%s", pass ? pass : "");
  if (!h[0] || !s[0]) return 0;
  DVR_TRAVA();
  carregarDados();
  DvrSmbCfg antes = smbCfg;
  smbCfg.configurado = 1;
  snprintf(smbCfg.host, sizeof smbCfg.host, "%s", h);
  snprintf(smbCfg.share, sizeof smbCfg.share, "%s", s);
  snprintf(smbCfg.user, sizeof smbCfg.user, "%s", u);
  snprintf(smbCfg.pass, sizeof smbCfg.pass, "%s", pw);
  int ok = salvarSmb();
  if (!ok) smbCfg = antes;
  DVR_DESTRAVA();
  return ok;
}

int dvr_smb_definir_campo(int campo, const char *val) {
  if (!dvr_suportado(NULL, 0) || campo < 0 || campo > 3) return 0;
  const char *v = val ? val : "";
  DVR_TRAVA();
  carregarDados();
  DvrSmbCfg antes = smbCfg;
  if (campo == 0) limparTab(smbCfg.host, sizeof smbCfg.host, v);
  else if (campo == 1) normalizarShare(v, smbCfg.share, sizeof smbCfg.share);
  else if (campo == 2) limparTab(smbCfg.user, sizeof smbCfg.user, v);
  else snprintf(smbCfg.pass, sizeof smbCfg.pass, "%s", v);
  smbCfg.configurado = (smbCfg.host[0] && (smbCfg.share[0] || !strncmp(smbCfg.host, "http", 4))) ? 1 : 0;
  int ok = salvarSmb();
  if (!ok) smbCfg = antes;
  DVR_DESTRAVA();
  return ok;
}

int dvr_smb_info(char *host, size_t nhost, char *share, size_t nshare,
                 char *user, size_t nuser, int *temPass) {
  int ok;
  DVR_TRAVA();
  carregarDados();
  ok = smbCfg.configurado;
  if (host && nhost) snprintf(host, nhost, "%s", smbCfg.host);
  if (share && nshare) snprintf(share, nshare, "%s", smbCfg.share);
  if (user && nuser) snprintf(user, nuser, "%s", smbCfg.user);
  if (temPass) *temPass = smbCfg.pass[0] != 0;
  DVR_DESTRAVA();
  return ok;
}

int dvr_smb_limpar(void) {
  DVR_TRAVA();
  carregarDados();
  memset(&smbCfg, 0, sizeof smbCfg);
  salvarSmb();
  DVR_DESTRAVA();
  return 1;
}

static int hostEhLocal(const DvrSmbCfg *c, char *dirOut, size_t nout) {
  if (!c->host[0]) return 0;
  if (!strcmp(c->host, "local")) {
    snprintf(dirOut, nout, "/%s", c->share);
    return 1;
  }
  if (c->host[0] == '/') {
    if (c->share[0]) snprintf(dirOut, nout, "%s/%s", c->host, c->share);
    else snprintf(dirOut, nout, "%s", c->host);
    return 1;
  }
  return 0;
}

static void parseHostPorta(const char *in, char *host, size_t nh, char *porta, size_t np) {
  const char *colon;
  snprintf(porta, np, "445");
  if (!in) { if (nh) host[0] = 0; return; }
  if (in[0] == '[') {
    const char *rb = strchr(in, ']');
    if (rb) {
      size_t hl = (size_t)(rb - (in + 1));
      if (hl >= nh) hl = nh - 1;
      memcpy(host, in + 1, hl); host[hl] = 0;
      if (rb[1] == ':' && rb[2]) snprintf(porta, np, "%s", rb + 2);
      return;
    }
  }
  colon = strrchr(in, ':');
  if (colon && colon[1] && !strchr(in, ']')) {
    size_t hl = (size_t)(colon - in);
    if (hl >= nh) hl = nh - 1;
    memcpy(host, in, hl); host[hl] = 0;
    snprintf(porta, np, "%s", colon + 1);
  } else {
    snprintf(host, nh, "%s", in);
  }
}

#if !defined(_WIN32)
// Sends a canonical SMB2 Negotiate request over TCP and validates SMB1/SMB2 reply banner.
static int smbTcpNegociar(const char *hostRaw, int timeoutMs, char *errMsg, size_t nerr) {
  char host[160], porta[16];
  struct addrinfo hints, *res = NULL, *rp;
  int sock = -1, rc, err = 0;
  static const uint8_t req[106] = {
    0x00, 0x00, 0x00, 0x66, // NetBIOS session length = 102 bytes (64 hdr + 38 neg)
    // SMB2 Header (64 bytes)
    0xFE, 'S', 'M', 'B', 0x40, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00,
    // SMB2 Negotiate Request (StructureSize=36, DialectCount=1, SecurityMode=1)
    0x24, 0x00, 0x01, 0x00, 0x01, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00,
    0x4E, 0x55, 0x56, 0x49, 0x4F, 0x44, 0x56, 0x52, 0x01, 0x02, 0x03, 0x04,
    0x05, 0x06, 0x07, 0x08, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x02, 0x02 // Dialect SMB 2.0.2
  };
  uint8_t rsp[256];
  struct pollfd pfd;
  ssize_t nr;
  parseHostPorta(hostRaw, host, sizeof host, porta, sizeof porta);
  memset(&hints, 0, sizeof hints);
  hints.ai_socktype = SOCK_STREAM;
  hints.ai_family = AF_UNSPEC;
  rc = getaddrinfo(host, porta, &hints, &res);
  if (rc != 0 || !res) {
    snprintf(errMsg, nerr, i18n("Endereço SMB não encontrado: %s"), hostRaw);
    return 0;
  }
  for (rp = res; rp; rp = rp->ai_next) {
    sock = socket(rp->ai_family, rp->ai_socktype, rp->ai_protocol);
    if (sock < 0) continue;
    int flags = fcntl(sock, F_GETFL, 0);
    if (flags >= 0) fcntl(sock, F_SETFL, flags | O_NONBLOCK);
    rc = connect(sock, rp->ai_addr, rp->ai_addrlen);
    if (rc < 0 && errno != EINPROGRESS) { close(sock); sock = -1; continue; }
    if (rc < 0) {
      pfd.fd = sock; pfd.events = POLLOUT; pfd.revents = 0;
      if (poll(&pfd, 1, timeoutMs) <= 0) { close(sock); sock = -1; err = ETIMEDOUT; continue; }
      socklen_t el = sizeof err;
      if (getsockopt(sock, SOL_SOCKET, SO_ERROR, &err, &el) != 0 || err != 0) {
        close(sock); sock = -1; continue;
      }
    }
    break;
  }
  freeaddrinfo(res);
  if (sock < 0) {
    if (err == ETIMEDOUT) snprintf(errMsg, nerr, i18n("Tempo esgotado ao conectar no servidor SMB %s"), hostRaw);
    else snprintf(errMsg, nerr, i18n("Não foi possível conectar ao servidor SMB em %s"), hostRaw);
    return 0;
  }
  if (send(sock, req, sizeof req, 0) != (ssize_t)sizeof req) {
    close(sock);
    snprintf(errMsg, nerr, i18n("Falha ao enviar handshake SMB para %s"), hostRaw);
    return 0;
  }
  pfd.fd = sock; pfd.events = POLLIN; pfd.revents = 0;
  if (poll(&pfd, 1, timeoutMs) <= 0) {
    close(sock);
    snprintf(errMsg, nerr, i18n("Servidor SMB não respondeu em %s"), hostRaw);
    return 0;
  }
  nr = recv(sock, rsp, sizeof rsp, 0);
  close(sock);
  if (nr < 8 || (memcmp(rsp + 4, "\xFE" "SMB", 4) != 0 && memcmp(rsp + 4, "\xFF" "SMB", 4) != 0)) {
    snprintf(errMsg, nerr, i18n("Resposta inválida do servidor SMB em %s"), hostRaw);
    return 0;
  }
  return 1;
}

typedef size_t (*CurlReadFn)(char *, size_t, size_t, void *);
typedef size_t (*CurlWriteFn)(char *, size_t, size_t, void *);
typedef struct {
  void *(*init)(void);
  int (*setopt)(void *, int, ...);
  int (*perform)(void *);
  void (*cleanup)(void *);
  void *(*slist_append)(void *, const char *);
  void (*slist_free)(void *);
} DvrCurl;

static int dvrCurlCarregar(DvrCurl *c) {
  static const char *const libs[] = {
    "libcurl.so.5", "libcurl.so.4", "libcurl.so", "libcurl.dylib", NULL
  };
  void *h = NULL;
  for (int i = 0; libs[i] && !h; i++) h = dlopen(libs[i], RTLD_NOW);
  if (!h) return 0;
  c->init = (void *(*)(void))dlsym(h, "curl_easy_init");
  c->setopt = (int (*)(void *, int, ...))dlsym(h, "curl_easy_setopt");
  c->perform = (int (*)(void *))dlsym(h, "curl_easy_perform");
  c->cleanup = (void (*)(void *))dlsym(h, "curl_easy_cleanup");
  c->slist_append = (void *(*)(void *, const char *))dlsym(h, "curl_slist_append");
  c->slist_free = (void (*)(void *))dlsym(h, "curl_slist_free_all");
  return c->init && c->setopt && c->perform && c->cleanup;
}

static size_t curlLerArq(char *ptr, size_t size, size_t nmemb, void *userdata) {
  return fread(ptr, size, nmemb, (FILE *)userdata);
}
static size_t curlDescCb(char *ptr, size_t size, size_t nmemb, void *userdata) {
  (void)ptr; (void)userdata; return size * nmemb;
}

static void davErro(int rc, char *err, size_t n);
static int curlEnviarSmb(const DvrSmbCfg *cfg, const char *localPath, const char *remoteName,
                         char *remoteOut, size_t nout, char *err, size_t nerr) {
  DvrCurl c;
  void *eh;
  FILE *fp;
  struct stat st;
  char url[768];
  int rc;
  if (!dvrCurlCarregar(&c)) {
    snprintf(err, nerr, "%s", i18n("Biblioteca SMB/curl indisponível neste dispositivo"));
    return 0;
  }
  if (stat(localPath, &st) != 0) {
    snprintf(err, nerr, "%s", i18n("Arquivo local de gravação não encontrado"));
    return 0;
  }
  fp = fopen(localPath, "rb");
  if (!fp) {
    snprintf(err, nerr, "%s", i18n("Falha ao abrir arquivo local para envio SMB"));
    return 0;
  }
  snprintf(url, sizeof url, "smb://%s/%s/%s", cfg->host, cfg->share, remoteName);
  eh = c.init();
  if (!eh) { fclose(fp); return 0; }
  c.setopt(eh, 10002 /* CURLOPT_URL */, url);
  if (cfg->user[0]) c.setopt(eh, 10173 /* CURLOPT_USERNAME */, cfg->user);
  if (cfg->pass[0]) c.setopt(eh, 10174 /* CURLOPT_PASSWORD */, cfg->pass);
  c.setopt(eh, 46 /* CURLOPT_UPLOAD */, 1L);
  c.setopt(eh, 20012 /* CURLOPT_READFUNCTION */, (CurlReadFn)curlLerArq);
  c.setopt(eh, 10009 /* CURLOPT_READDATA */, fp);
  c.setopt(eh, 30115 /* CURLOPT_INFILESIZE_LARGE */, (long long)st.st_size);
  c.setopt(eh, 78 /* CURLOPT_CONNECTTIMEOUT */, 5L);
  // Sem prazo total: um jogo de 8 GB leva mais de 2 minutos. Cai so se parar.
  c.setopt(eh, 19 /* CURLOPT_LOW_SPEED_LIMIT */, 1024L);
  c.setopt(eh, 20 /* CURLOPT_LOW_SPEED_TIME */, 60L);
  rc = c.perform(eh);
  c.cleanup(eh);
  fclose(fp);
  if (rc == 1) { davErro(rc, err, nerr); return 0; }   // a libcurl do Android so fala HTTP
  if (rc != 0) {
    snprintf(err, nerr, i18n("Falha no envio SMB (código %d)"), rc);
    return 0;
  }
  snprintf(remoteOut, nout, "%s", url);
  return 1;
}

// WEBDAV: o caminho que os NAS de hoje aceitam (o SMB do curl e o antigo, versao 1).
// Vale quando o endereco comeca com http:// ou https://, inclusive o do Tailscale.
static int ehDav(const DvrSmbCfg *c) { return !strncmp(c->host, "http://", 7) || !strncmp(c->host, "https://", 8); }
static void davUrl(const DvrSmbCfg *c, const char *nome, char *o, size_t n) {
  static const char HEX[] = "0123456789ABCDEF";
  const char *parte[2] = { c->share, nome };
  size_t k = strlen(c->host);
  while (k && c->host[k - 1] == '/') k--;
  snprintf(o, n, "%.*s", (int)k, c->host);
  k = strlen(o);
  for (int i = 0; i < 2; i++) {
    const unsigned char *p = (const unsigned char *)(parte[i] ? parte[i] : "");
    if (*p && k + 1 < n) o[k++] = '/';
    for (; *p && k + 4 < n; p++) {
      if ((*p >= 'a' && *p <= 'z') || (*p >= 'A' && *p <= 'Z') || (*p >= '0' && *p <= '9') || strchr("-_.~/", *p)) o[k++] = (char)*p;
      else { o[k++] = '%'; o[k++] = HEX[*p >> 4]; o[k++] = HEX[*p & 15]; }
    }
    o[k] = 0;
  }
}
typedef struct { FILE *f; long long resta, total; } DavFonte;   // f NULL = zeros (teste)
static size_t davLer(char *p, size_t a, size_t b, void *u) {
  DavFonte *d = u;
  size_t n = a * b;
  if (d->f) return fread(p, 1, n, d->f);
  if ((long long)n > d->resta) n = (size_t)d->resta;
  memset(p, 0x5a, n); d->resta -= (long long)n;
  return n;
}
static int davVoltar(void *u, long long pos, int de) {   // o servidor pediu a senha: comeca de novo
  DavFonte *d = u;
  if (de != SEEK_SET) return 1;
  if (d->f) return fseeko(d->f, (off_t)pos, SEEK_SET) ? 1 : 0;
  d->resta = d->total - pos;
  return 0;
}
// A rede de casa costuma ter certificado proprio: la ele nao e conferido, como nos servidores
// pessoais (rede.h, tls_pessoal). Endereco publico continua conferido.
static int davLocal(const char *url) {
  const char *h = strstr(url, "://");
  char n[160];
  struct in_addr a;
  uint32_t ip;
  size_t k;
  h = h ? h + 3 : url;
  k = strcspn(h, ":/");
  if (!k || k >= sizeof n) return 0;
  memcpy(n, h, k); n[k] = 0;
  if (inet_pton(AF_INET, n, &a) == 1) {
    ip = ntohl(a.s_addr);
    return (ip >> 24) == 10 || (ip >> 24) == 127 || (ip >> 20) == 0xAC1 || (ip >> 16) == 0xC0A8 || (ip >> 22) == (0x64400000u >> 22);
  }
  return !strchr(n, '.') || (k > 6 && !strcasecmp(n + k - 6, ".local"));   // .ts.net tem certificado de verdade
}
typedef struct { char *b; size_t n, cap; } DavTexto;
static size_t davGuardar(char *p, size_t a, size_t b, void *u) {
  DavTexto *t = u;
  size_t n = a * b;
  if (t->n + n + 1 > (1u << 20)) return 0;
  if (t->n + n + 1 > t->cap) { size_t c = (t->n + n + 1) * 2; char *q = realloc(t->b, c); if (!q) return 0; t->b = q; t->cap = c; }
  memcpy(t->b + t->n, p, n); t->n += n; t->b[t->n] = 0;
  return n;
}
static double davAgora(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return (double)t.tv_sec + (double)t.tv_nsec / 1e9; }
// verbo NULL = PUT de `fonte` (ou GET quando fonte e NULL). Devolve o codigo do curl.
static int davPedirEm(const DvrSmbCfg *cfg, const char *nome, const char *verbo, DavFonte *fonte, long prazo, DavTexto *txt) {
  DvrCurl c;
  char url[900];
  void *eh, *cab = NULL;
  int rc;
  if (!dvrCurlCarregar(&c) || !(eh = c.init())) return 2;
  davUrl(cfg, nome, url, sizeof url);
  c.setopt(eh, 10002 /* URL */, url);
  if (cfg->user[0]) c.setopt(eh, 10173, cfg->user);
  if (cfg->pass[0]) c.setopt(eh, 10174, cfg->pass);
  // Senha sem embaralhar so por https: em http, so o Digest.
  c.setopt(eh, 107 /* HTTPAUTH */, !strncmp(cfg->host, "https", 5) ? (1L | 2L) : 2L);
  c.setopt(eh, 45 /* FAILONERROR */, 1L);
  c.setopt(eh, 99 /* NOSIGNAL */, 1L);
  if (davLocal(cfg->host)) { c.setopt(eh, 64 /* SSL_VERIFYPEER */, 0L); c.setopt(eh, 81 /* SSL_VERIFYHOST */, 0L); }
  else if (rede_ca_arquivo()[0]) c.setopt(eh, 10065 /* CAINFO */, rede_ca_arquivo());
  { char px[160]; if (rede_proxy_de(url, px, sizeof px)[0]) c.setopt(eh, 10004 /* PROXY */, px); }   // NAS pela rede da casa
  if (verbo) c.setopt(eh, 10036 /* CUSTOMREQUEST */, verbo);
  if (txt && c.slist_append) { cab = c.slist_append(NULL, "Depth: 1"); c.setopt(eh, 10023 /* HTTPHEADER */, cab); }
  else if (verbo) c.setopt(eh, 44 /* NOBODY */, 1L);
  else if (fonte) {
    c.setopt(eh, 46 /* UPLOAD */, 1L);
    c.setopt(eh, 20012, (CurlReadFn)davLer); c.setopt(eh, 10009, fonte);
    c.setopt(eh, 20167 /* SEEKFUNCTION */, davVoltar); c.setopt(eh, 10168 /* SEEKDATA */, fonte);
    c.setopt(eh, 30115 /* INFILESIZE_LARGE */, fonte->total);
  }
  c.setopt(eh, 20011, txt ? (CurlWriteFn)davGuardar : (CurlWriteFn)curlDescCb);
  if (txt) c.setopt(eh, 10001 /* WRITEDATA */, txt);
  c.setopt(eh, 78 /* CONNECTTIMEOUT */, 5L);
  if (prazo) c.setopt(eh, 13 /* TIMEOUT */, prazo);
  else { c.setopt(eh, 19, 1024L); c.setopt(eh, 20, 60L); }
  rc = c.perform(eh);
  c.cleanup(eh);
  if (cab && c.slist_free) c.slist_free(cab);
  return rc;
}
static int davPedir(const DvrSmbCfg *cfg, const char *nome, const char *verbo, DavFonte *fonte, long prazo) { return davPedirEm(cfg, nome, verbo, fonte, prazo, NULL); }
static void davErro(int rc, char *err, size_t n) {
  snprintf(err, n, "%s", rc == 1 ? i18n("Neste aparelho a cópia usa WebDAV. Digite o endereço com https://.") : rc == 6 || rc == 7 || rc == 28 ? i18n("O servidor não respondeu. Confira o endereço.") :
           rc == 22 || rc == 67 ? i18n("O servidor recusou. Confira o usuário, a senha e a pasta.") :
           rc == 35 || rc == 51 || rc == 60 ? i18n("A conexão segura falhou. Confira o certificado do servidor.") : i18n("O envio para a rede falhou."));
}
static int davEnviar(const DvrSmbCfg *cfg, const char *local, const char *nome, char *out, size_t nout, char *err, size_t nerr) {
  DavFonte f = { 0 };
  struct stat st;
  int rc;
  if (stat(local, &st) || !(f.f = fopen(local, "rb"))) { snprintf(err, nerr, "%s", i18n("Arquivo local de gravação não encontrado")); return 0; }
  f.total = (long long)st.st_size;
  if (cfg->share[0]) davPedir(cfg, "", "MKCOL", NULL, 10);   // ja existe: o servidor recusa, e tudo bem
  rc = davPedir(cfg, nome, NULL, &f, 0);
  fclose(f.f);
  if (rc) { davErro(rc, err, nerr); return 0; }
  davUrl(cfg, nome, out, nout);
  return 1;
}
static int hexa(int c) { return c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 : c >= 'A' && c <= 'F' ? c - 'A' + 10 : -1; }
// As colecoes de uma resposta PROPFIND, menos a propria raiz.
static int davColecoes(const char *x, DvrPasta *out, int max) {
  int n = 0;
  while (n < max && (x = strstr(x, "response>"))) {
    const char *fim, *h, *p;
    char u[300], nome[96];
    size_t k = 0, i;
    x += 9;
    fim = strstr(x, "response>");
    if (!fim) break;
    h = strstr(x, "href>");
    if (h && h < fim && (p = strstr(x, "collection")) && p < fim) {
      for (h += 5; *h && *h != '<' && k + 1 < sizeof u; h++) {
        if (*h == '%' && hexa(h[1]) >= 0 && hexa(h[2]) >= 0) { u[k++] = (char)(hexa(h[1]) << 4 | hexa(h[2])); h += 2; }
        else if (!strncmp(h, "&amp;", 5)) { u[k++] = '&'; h += 4; }
        else u[k++] = *h;
      }
      while (k && u[k - 1] == '/') k--;
      u[k] = 0;
      h = strstr(u, "://"); h = h ? strchr(h + 3, '/') : u;
      p = h ? strrchr(h, '/') : NULL;
      if (p && p[1] && p[1] != '.' && p[1] != '#' && p[1] != '@') {   // .Trash, #recycle e @eaDir sao do NAS
        snprintf(nome, sizeof nome, "%s", p + 1);
        for (i = 0; i < (size_t)n && strcmp(out[i].nome, nome); i++) {}
        if (i == (size_t)n) snprintf(out[n++].nome, sizeof out[0].nome, "%s", nome);
      }
    }
    x = fim + 9;
  }
  return n;
}
// Grava, le e apaga 32 MB. Diz a velocidade em Mbps.
static int davTestar(const DvrSmbCfg *cfg, char *msg, size_t n) {
  static const char NOME[] = "nuvio-teste.tmp";
  DavFonte f = { NULL, 32LL << 20, 32LL << 20 };
  char err[160] = "";
  double t0, t1, t2;
  int rc;
  if (cfg->share[0]) davPedir(cfg, "", "MKCOL", NULL, 10);
  t0 = davAgora(); rc = davPedir(cfg, NOME, NULL, &f, 90);
  t1 = davAgora(); if (!rc) rc = davPedir(cfg, NOME, NULL, NULL, 90);
  t2 = davAgora(); davPedir(cfg, NOME, "DELETE", NULL, 10);
  if (rc) { davErro(rc, err, sizeof err); if (msg && n) snprintf(msg, n, "%s", err); return 0; }
  t2 -= t1; t1 -= t0;   // os segundos de cada volta
  if (msg && n) snprintf(msg, n, i18n("Gravou a %d Mbps e leu a %d Mbps"), (int)(268.0 / (t1 > 0.001 ? t1 : 0.001)), (int)(268.0 / (t2 > 0.001 ? t2 : 0.001)));
  return 1;
}
static int curlApagarSmb(const DvrSmbCfg *cfg, const char *remoteName, char *err, size_t nerr) {
  DvrCurl c;
  void *eh, *slist = NULL;
  char url[768], cmd[512];
  int rc;
  if (!dvrCurlCarregar(&c)) {
    snprintf(err, nerr, "%s", i18n("Biblioteca SMB/curl indisponível neste dispositivo"));
    return 0;
  }
  snprintf(url, sizeof url, "smb://%s/%s/", cfg->host, cfg->share);
  snprintf(cmd, sizeof cmd, "DELE %s", remoteName);
  eh = c.init();
  if (!eh) return 0;
  if (c.slist_append) slist = c.slist_append(NULL, cmd);
  c.setopt(eh, 10002 /* CURLOPT_URL */, url);
  if (cfg->user[0]) c.setopt(eh, 10173 /* CURLOPT_USERNAME */, cfg->user);
  if (cfg->pass[0]) c.setopt(eh, 10174 /* CURLOPT_PASSWORD */, cfg->pass);
  if (slist) c.setopt(eh, 10028 /* CURLOPT_QUOTE */, slist);
  c.setopt(eh, 44 /* CURLOPT_NOBODY */, 1L);
  c.setopt(eh, 20011 /* CURLOPT_WRITEFUNCTION */, (CurlWriteFn)curlDescCb);
  c.setopt(eh, 78 /* CURLOPT_CONNECTTIMEOUT */, 4L);
  c.setopt(eh, 13 /* CURLOPT_TIMEOUT */, 15L);
  rc = c.perform(eh);
  c.cleanup(eh);
  if (slist && c.slist_free) c.slist_free(slist);
  if (rc != 0) {
    snprintf(err, nerr, i18n("Falha ao remover cópia SMB (código %d)"), rc);
    return 0;
  }
  return 1;
}
#endif

static int copiaLocal(const char *src, const char *dstDir, const char *name,
                      char *dstOut, size_t ndst, char *err, size_t nerr) {
  char tmpPath[768], finalPath[768];
  FILE *fi, *fo;
  uint8_t buf[32768];
  size_t r;
  criarPastaRec(dstDir);
  snprintf(tmpPath, sizeof tmpPath, "%s/.%s.tmp", dstDir, name);
  snprintf(finalPath, sizeof finalPath, "%s/%s", dstDir, name);
  fi = fopen(src, "rb");
  if (!fi) {
    snprintf(err, nerr, "%s", i18n("Arquivo local de gravação indisponível"));
    return 0;
  }
  fo = fopen(tmpPath, "wb");
  if (!fo) {
    fclose(fi);
    snprintf(err, nerr, i18n("Sem permissão de escrita no compartilhamento SMB %s"), dstDir);
    return 0;
  }
  while ((r = fread(buf, 1, sizeof buf, fi)) > 0) {
    if (fwrite(buf, 1, r, fo) != r) {
      fclose(fi); fclose(fo); remove(tmpPath);
      snprintf(err, nerr, "%s", i18n("Erro de E/S ao espelhar gravação no SMB"));
      return 0;
    }
  }
  fclose(fi);
  if (fclose(fo) != 0 || rename(tmpPath, finalPath) != 0) {
    remove(tmpPath);
    snprintf(err, nerr, "%s", i18n("Não foi possível finalizar arquivo no SMB"));
    return 0;
  }
  snprintf(dstOut, ndst, "%s", finalPath);
  return 1;
}

int dvr_smb_testar(char *msg, size_t n) {
  DvrSmbCfg cfg;
  DvrSmbOps ops;
  int hasOps;
  char motivo[160], localDir[512];
  if (!dvr_suportado(motivo, sizeof motivo)) {
    if (msg && n) snprintf(msg, n, "%s", motivo);
    return 0;
  }
  DVR_TRAVA();
  carregarDados();
  cfg = smbCfg;
  ops = smbOps;
  hasOps = temSmbOps;
  DVR_DESTRAVA();
  if (!cfg.configurado || !cfg.host[0] || (!cfg.share[0] && strncmp(cfg.host, "http", 4))) {
    if (msg && n) snprintf(msg, n, "%s", i18n("Configure o servidor e o compartilhamento SMB antes de testar."));
    return 0;
  }
  if (hasOps && ops.testar) {
    return ops.testar(cfg.host, cfg.share, cfg.user, cfg.pass, msg, n);
  }
  if (hostEhLocal(&cfg, localDir, sizeof localDir)) {
    char probe[640];
    FILE *fp;
    criarPastaRec(localDir);
    snprintf(probe, sizeof probe, "%s/.nv_smb_probe", localDir);
    fp = fopen(probe, "wb");
    if (!fp) {
      if (msg && n) snprintf(msg, n, i18n("Pasta SMB sem permissão de gravação: %s"), localDir);
      return 0;
    }
    fclose(fp);
    remove(probe);
    if (msg && n) snprintf(msg, n, i18n("Compartilhamento SMB acessível em %s"), localDir);
    return 1;
  }
#if !defined(_WIN32)
  {
    char err[160] = "";
    if (ehDav(&cfg)) return davTestar(&cfg, msg, n);
    if (!smbTcpNegociar(cfg.host, 2500, err, sizeof err)) {
      if (msg && n) snprintf(msg, n, "%s", err);
      return 0;
    }
    if (msg && n) snprintf(msg, n, i18n("Servidor SMB acessível em %s/%s"), cfg.host, cfg.share);
    return 1;
  }
#else
  if (msg && n) snprintf(msg, n, "%s", i18n("Teste de conexão SMB não suportado nesta plataforma"));
  return 0;
#endif
}

int dvr_rede_pastas(DvrPasta *out, int max, char *err, size_t nerr) {
#if defined(_WIN32)
  (void)out; (void)max; if (nerr) err[0] = 0; return -1;
#else
  DvrSmbCfg c;
  DavTexto t = { 0 };
  int rc, n;
  DVR_TRAVA(); carregarDados(); c = smbCfg; DVR_DESTRAVA();
  err[0] = 0;
  if (!ehDav(&c)) { snprintf(err, nerr, "%s", i18n("Para ver as pastas, use o endereço WebDAV, com https://.")); return -1; }
  c.share[0] = 0;
  rc = davPedirEm(&c, "", "PROPFIND", NULL, 15, &t);
  if (rc) { davErro(rc, err, nerr); free(t.b); return -1; }
  n = t.b ? davColecoes(t.b, out, max) : 0;
  free(t.b);
  return n;
#endif
}

static const char *nomeBase(const char *path) {
  const char *s = path ? strrchr(path, '/') : NULL;
  return s ? s + 1 : (path ? path : "");
}

static int smbEnviarArquivo(const DvrSmbCfg *cfg, const DvrSmbOps *ops, int hasOps,
                            const char *localPath, char *remoteOut, size_t nout,
                            char *err, size_t nerr) {
  const char *base = nomeBase(localPath);
  char localDir[512];
  if (!cfg->configurado || !localPath || !localPath[0] || !base[0]) return 0;
  if (hasOps && ops->enviar)
    return ops->enviar(localPath, base, cfg->host, cfg->share, cfg->user, cfg->pass, remoteOut, nout, err, nerr);
  if (hostEhLocal(cfg, localDir, sizeof localDir))
    return copiaLocal(localPath, localDir, base, remoteOut, nout, err, nerr);
#if !defined(_WIN32)
  if (ehDav(cfg)) return davEnviar(cfg, localPath, base, remoteOut, nout, err, nerr);
  return curlEnviarSmb(cfg, localPath, base, remoteOut, nout, err, nerr);
#else
  (void)err; (void)nerr; (void)remoteOut; (void)nout; return 0;
#endif
}

static int smbApagarArquivo(const DvrSmbCfg *cfg, const DvrSmbOps *ops, int hasOps,
                            const char *caminhoSmb, const char *arquivoLocal,
                            char *err, size_t nerr) {
  const char *base = nomeBase(caminhoSmb[0] ? caminhoSmb : arquivoLocal);
  char localDir[512];
  if (!cfg->configurado || !base[0]) return 1;
  if (hasOps && ops->apagar)
    return ops->apagar(base, cfg->host, cfg->share, cfg->user, cfg->pass, err, nerr);
  if (hostEhLocal(cfg, localDir, sizeof localDir)) {
    char p[768];
    snprintf(p, sizeof p, "%s/%s", localDir, base);
    if (remove(p) == 0 || errno == ENOENT) return 1;
    snprintf(err, nerr, i18n("Falha ao apagar arquivo SMB (%s)"), strerror(errno));
    return 0;
  }
#if !defined(_WIN32)
  if (ehDav(cfg)) { int rc = davPedir(cfg, base, "DELETE", NULL, 15); if (rc) davErro(rc, err, nerr); return !rc; }
  return curlApagarSmb(cfg, base, err, nerr);
#else
  (void)err; (void)nerr; return 0;
#endif
}

#if !defined(_WIN32)
// O envio SMB pode demorar minutos; ele nunca pode ocupar o fio da UI.
static void *smbEnvioFio(void *p) {
  DvrSmbEnvio *job = (DvrSmbEnvio *)p;
  char remote[512] = "", err[160] = "";
  int encontrado = 0;
  int okUp = smbEnviarArquivo(&job->cfg, &job->ops, job->hasOps, job->local,
                              remote, sizeof remote, err, sizeof err);
  DVR_TRAVA();
  smbEnvioAtivo = 0;
  smbEnvioId[0] = 0;
  for (int j = 0; j < gravTotal; j++) {
    if (!strcmp(gravLista[j].id, job->id)) {
      encontrado = 1;
      if (gravLista[j].smbEstado != DVR_SMB_REMOVIDO) {
        if (okUp) {
          gravLista[j].smbEstado = DVR_SMB_ENVIADO;
          snprintf(gravLista[j].caminhoSmb, sizeof gravLista[j].caminhoSmb, "%s", remote);
          gravLista[j].erroSmb[0] = 0;
        } else {
          gravLista[j].smbEstado = DVR_SMB_ERRO;
          gravLista[j].smbTentativas++;
          snprintf(gravLista[j].erroSmb, sizeof gravLista[j].erroSmb, "%s", err);
        }
      } else if (okUp) {
        // A remocao foi pedida durante o envio: guarda o destino para a limpeza.
        snprintf(gravLista[j].caminhoSmb, sizeof gravLista[j].caminhoSmb, "%s", remote);
      }
      salvarGravacoes();
      break;
    }
  }
  DVR_DESTRAVA();
  if (okUp && !encontrado) {
    char errDel[160] = "";
    smbApagarArquivo(&job->cfg, &job->ops, job->hasOps, remote, job->local, errDel, sizeof errDel);
  }
  free(job);
  return NULL;
}
#endif

static void limparNomeArq(const char *src, char *dst, size_t n);
// Onde a gravacao continua nesta TV quando o pendrive falha. O nome sai so do
// canal e do horario: um reinicio o reencontra sem nada a mais na agenda.
static void caminhoReserva(const char *canalId, time_t ini, char *out, size_t n) {
  char idSafe[64];
  limparNomeArq(canalId, idSafe, sizeof idSafe);
  snprintf(out, n, "%.360s/dvr/%s_%lld.r.ts", baseDados(), idSafe, (long long)ini);
}

// Apaga todas as partes de uma captura parada: as da vaga e as que ficaram no
// disco de antes de um reinicio, no destino e na reserva.
static void apagarPartes(int slot, const DvrAgendamento *a) {
  char p[512], res[512];
  for (int i = 0; slot > 0 && proxyts_dvr_parte(slot, i, p, sizeof p, NULL); i++) remove(p);
  if (!a->arquivo[0]) return;
  if (a->estado == DVR_AG_CONCLUIDO) { remove(a->arquivo); return; }   // as partes ja sao gravacoes da lista
  caminhoReserva(a->canalId, a->ini, res, sizeof res);
  for (int k = 0; k < 2; k++)
    for (int i = 1; ; i++) {
      proxyts_dvr_nome_parte(k ? res : a->arquivo, i, p, sizeof p);
      if (remove(p) != 0) break;
    }
}

static int apagarGravacaoIndiceTrava(int idx) {
  DvrGravacao g;
  DvrSmbCfg cfg;
  DvrSmbOps ops;
  int hasOps;
  char err[160] = "";
  if (idx < 0 || idx >= gravTotal) return 0;
  g = gravLista[idx];
  cfg = smbCfg;
  ops = smbOps;
  hasOps = temSmbOps;
  DVR_DESTRAVA();
  if (g.arquivoLocal[0]) remove(g.arquivoLocal);
  int smbOk = 1;
  if ((g.smbEstado == DVR_SMB_ENVIADO || g.caminhoSmb[0]) && cfg.configurado)
    smbOk = smbApagarArquivo(&cfg, &ops, hasOps, g.caminhoSmb, g.arquivoLocal, err, sizeof err);
  DVR_TRAVA();
  // Re-locate by id after unlocking
  for (int i = 0; i < gravTotal; i++) {
    if (!strcmp(gravLista[i].id, g.id)) {
      if (smbOk) {
        memmove(&gravLista[i], &gravLista[i + 1], (size_t)(gravTotal - 1 - i) * sizeof gravLista[0]);
        gravTotal--;
      } else {
        gravLista[i].arquivoLocal[0] = 0;
        gravLista[i].smbEstado = DVR_SMB_REMOVIDO;
        snprintf(gravLista[i].erroSmb, sizeof gravLista[i].erroSmb, "%s", err);
      }
      salvarGravacoes();
      return 1;
    }
  }
  return 0;
}

int dvr_apagar_gravacao(const char *id) {
  int rc = 0;
  if (!id || !id[0]) return 0;
  DVR_TRAVA();
  carregarDados();
  for (int i = 0; i < gravTotal; i++) {
    if (!strcmp(gravLista[i].id, id)) {
      rc = apagarGravacaoIndiceTrava(i);
      break;
    }
  }
  DVR_DESTRAVA();
  return rc;
}

static void aplicarRetencaoTrava(const char *canalId, int manterN) {
  if (!canalId || !canalId[0] || manterN <= 0) return;
  for (;;) {
    int count = 0, oldest = -1;
    for (int i = 0; i < gravTotal; i++) {
      if (!strcmp(gravLista[i].canalId, canalId) && gravLista[i].smbEstado != DVR_SMB_REMOVIDO) {
        int outraParte = 0;   // partes do mesmo programa contam uma vez
        for (int j = 0; j < i; j++)
          if (gravLista[j].ini == gravLista[i].ini && !strcmp(gravLista[j].canalId, canalId) &&
              gravLista[j].smbEstado != DVR_SMB_REMOVIDO) outraParte = 1;
        if (!outraParte) count++;
        if (oldest < 0 || gravLista[i].ini < gravLista[oldest].ini) oldest = i;
      }
    }
    if (count <= manterN || oldest < 0) break;
    if (!apagarGravacaoIndiceTrava(oldest)) break;
  }
}

int dvr_guardar_arquivo(const char *canalId, const char *canalNome, const char *titulo, time_t ini, time_t fim) {
  if (ini <= 0 || dvr_agendado(canalId, ini)) return ini > 0;
  if (!dvr_agendar(canalId, canalNome, titulo, ini, fim, 0)) return 0;
  DVR_TRAVA();
  for (int i = 0; i < agTotal; i++)
    if (!strcmp(agLista[i].canalId, canalId) && agLista[i].ini == ini) agLista[i].doArquivo = 1;
  salvarAgenda();
  DVR_DESTRAVA();
  return 1;
}

int dvr_cancelar(const char *canalId, time_t ini) {
  if (!canalId || !canalId[0]) return 0;
  DVR_TRAVA();
  carregarDados();
  for (int i = 0; i < agTotal; i++) {
    if (!strcmp(agLista[i].canalId, canalId) && agLista[i].ini == ini &&
        agLista[i].estado != DVR_AG_CANCELADO) {
      int slot = agLista[i].slotId;
      DvrAgendamento copia = agLista[i];
      agLista[i].estado = DVR_AG_CANCELADO;
      agLista[i].slotId = 0;
      salvarAgenda();
      DVR_DESTRAVA();
      if (slot > 0) proxyts_dvr_parar(slot);
      apagarPartes(slot, &copia);
      return 1;
    }
  }
  DVR_DESTRAVA();
  return 0;
}

int dvr_agendado(const char *canalId, time_t ini) {
  int r = 0;
  if (!canalId || !canalId[0]) return 0;
  DVR_TRAVA();
  carregarDados();
  for (int i = 0; i < agTotal; i++) {
    if (!strcmp(agLista[i].canalId, canalId) && agLista[i].ini == ini &&
        (agLista[i].estado == DVR_AG_PENDENTE || agLista[i].estado == DVR_AG_GRAVANDO)) {
      r = 1;
      break;
    }
  }
  DVR_DESTRAVA();
  return r;
}

int dvr_listar_agendados(DvrAgendamento *out, int max) {
  int n = 0;
  DVR_TRAVA();
  carregarDados();
  for (int i = 0; i < agTotal; i++) {
    if (agLista[i].estado == DVR_AG_CANCELADO) continue;
    if (out && n < max) {
      ProxytsDvrEstado st;
      out[n] = agLista[i];
      out[n].durS = (int)(agLista[i].fim - agLista[i].ini);
      if (agLista[i].slotId > 0 && proxyts_dvr_estado(agLista[i].slotId, &st)) { out[n].bytes = st.bytes; out[n].feitoS = st.feitoS; }
    }
    n++;
  }
  DVR_DESTRAVA();
  return out && max > 0 ? (n < max ? n : max) : n;
}

int dvr_listar_gravacoes(DvrGravacao *out, int max) {
  int n = 0;
  DVR_TRAVA();
  carregarDados();
  for (int i = 0; i < gravTotal; i++) {
    if (gravLista[i].smbEstado == DVR_SMB_REMOVIDO) continue;
    if (out && n < max) out[n] = gravLista[i];
    n++;
  }
  DVR_DESTRAVA();
  return out && max > 0 ? (n < max ? n : max) : n;
}

static void limparNomeArq(const char *src, char *dst, size_t n) {
  size_t w = 0;
  for (; src && *src && w + 1 < n; src++) {
    unsigned char c = (unsigned char)*src;
    if (isalnum(c) || c == '-' || c == '_') dst[w++] = (char)c;
    else dst[w++] = '_';
  }
  if (w == 0 && n > 1) dst[w++] = 'c';
  dst[w] = 0;
}

static int resolverCanalUrl(const char *canalId, char *url, size_t nurl, char *cabs, size_t ncabs) {
  if (cabs && ncabs) cabs[0] = 0;
  if (resolverFn) return resolverFn(canalId, url, nurl);
#if (defined(__GNUC__) || defined(__clang__)) && !defined(_WIN32)
  {
    int (*gm)(const char *, char *, size_t, char *, size_t, char *, size_t) = guia_m3u_canal;
    char ua[256] = "", ref[256] = "";
    if (gm && gm(canalId, url, nurl, ua, sizeof ua, ref, sizeof ref)) {
      if (cabs && ncabs && (ua[0] || ref[0])) {
        snprintf(cabs, ncabs, "%s%s%s%s%s%s",
                 ua[0] ? "User-Agent: " : "", ua, (ua[0] && ref[0]) ? "\n" : "",
                 ref[0] ? "Referer: " : "", ref, "");
      }
      return 1;
    }
    int (*xu)(const char *, char *, unsigned) = xtream_url;
    if (xu && xu(canalId, url, (unsigned)nurl)) return 1;
  }
#else
  {
    char ua[256] = "", ref[256] = "";
    if (guia_m3u_canal(canalId, url, nurl, ua, sizeof ua, ref, sizeof ref)) return 1;
    if (xtream_url(canalId, url, (unsigned)nurl)) return 1;
  }
#endif
  return 0;
}

// Pasta das gravacoes: a escolhida, senao o pendrive (se aceita gravar e tem
// espaco), senao esta TV. 1 = pendrive, que precisa de reserva.
static int soTv;
void dvr_definir_so_tv(int so) { __atomic_store_n(&soTv, so != 0, __ATOMIC_RELAXED); }
static int pastaGravacao(char *dir, size_t n) {
#if !defined(_WIN32)
  char vol[384] = "";
  int (*usb)(char *, size_t) = p2pmotor_usb_volume;
  if (!pastaOverride[0] && !__atomic_load_n(&soTv, __ATOMIC_RELAXED) && usb && usb(vol, sizeof vol) &&
      snprintf(dir, n, "%s/Nuvio/Gravacoes", vol) < (int)n) {
    criarPastaRec(dir);
    if (usbsonda_estado_timeshift(NULL, dir, NULL, 0, NULL) == USB_TS_PRONTO) return 1;
  }
#endif
  if (pastaOverride[0]) snprintf(dir, n, "%s", pastaOverride);
  else snprintf(dir, n, "%.360s/dvr", baseDados());
  return 0;
}

static void registrarGravacaoTrava(const DvrAgendamento *a, unsigned long long bytes) {
  DvrGravacao g;
  memset(&g, 0, sizeof g);
  snprintf(g.id, sizeof g.id, "%lld-%u", (long long)a->ini, ++idSeq);
  snprintf(g.canalId, sizeof g.canalId, "%s", a->canalId);
  snprintf(g.canalNome, sizeof g.canalNome, "%s", a->canalNome);
  snprintf(g.titulo, sizeof g.titulo, "%s", a->titulo);
  snprintf(g.arquivoLocal, sizeof g.arquivoLocal, "%s", a->arquivo);
  g.ini = a->ini;
  g.fim = a->fim;
  g.bytes = bytes;
  g.manterN = a->manterN;
  g.smbEstado = (smbCfg.configurado && dvrSmbAtivo()) ? DVR_SMB_PENDENTE : DVR_SMB_NAO_CONFIGURADO;
  if (gravTotal >= DVR_MAX_GRAV) {
    apagarGravacaoIndiceTrava(0);
  }
  if (gravTotal < DVR_MAX_GRAV) {
    gravLista[gravTotal++] = g;
  }
  aplicarRetencaoTrava(a->canalId, a->manterN);
  salvarGravacoes();
}

typedef struct {
  char arquivo[512];
  unsigned long long bytes;
  int fora;   // esta num pendrive que nao esta na TV: tamanho desconhecido
} DvrParte;

static int juntarParte(DvrParte *v, int n, const char *arq, unsigned long long bytes, int fora) {
  for (int i = 0; i < n; i++) if (!strcmp(v[i].arquivo, arq)) return n;
  if (n >= PROXYTS_DVR_PARTES) return n;
  snprintf(v[n].arquivo, sizeof v[n].arquivo, "%s", arq);
  v[n].bytes = bytes;
  v[n].fora = fora;
  return n + 1;
}

static int juntarDoDisco(DvrParte *v, int n, const char *base) {
#if !defined(_WIN32)
  struct stat st;
  char p[512];
  for (int i = 1; ; i++) {
    int listada = 0;
    proxyts_dvr_nome_parte(base, i, p, sizeof p);
    if (stat(p, &st) != 0) break;
    for (int j = 0; j < gravTotal; j++) if (!strcmp(gravLista[j].arquivoLocal, p)) listada = 1;
    if (!listada) n = juntarParte(v, n, p, (unsigned long long)st.st_size, 0);
  }
#else
  (void)v; (void)base;
#endif
  return n;
}

// 1 = nao so o arquivo falta: a pasta dele tambem. O pendrive esta fora da TV.
static int destinoFora(const char *arq) {
#if !defined(_WIN32)
  char d[512], *b;
  if (!arq[0] || access(arq, W_OK) == 0) return 0;
  snprintf(d, sizeof d, "%s", arq);
  b = strrchr(d, '/');
  if (!b || b == d) return 0;
  *b = 0;
  return access(d, W_OK) != 0;
#else
  (void)arq;
  return 0;
#endif
}

// Conta na agenda as partes com dados que a vaga ja tem no destino: depois de um
// reinicio sem o pendrive, so ela sabe quantas ficaram nele. 1 = mudou.
static int contarPartes(DvrAgendamento *a) {
  char p[512], q[512];
  unsigned long long b;
  int antes = a->nPartes;
  while (proxyts_dvr_parte(a->slotId, a->nPartes, p, sizeof p, &b) && b) {
    proxyts_dvr_nome_parte(a->arquivo, a->nPartes + 1, q, sizeof q);
    if (strcmp(p, q)) break;   // ja e a reserva
    a->nPartes++;
  }
  return a->nPartes != antes;
}

// Tudo o que a gravacao deixou, na ordem em que foi gravado: o destino, depois
// a reserva. A vaga so conhece o que ela mesma abriu; o que ficou de antes de
// um reinicio vem do disco.
static int listarPartesTrava(const DvrAgendamento *a, int slot, DvrParte *v) {
  char p[512], res[512];
  unsigned long long b;
  int n = 0, naVaga = 0;
  for (int i = 0; slot > 0 && proxyts_dvr_parte(slot, i, p, sizeof p, NULL); i++)
    if (!strcmp(p, a->arquivo)) naVaga = 1;
  if (a->arquivo[0]) n = juntarDoDisco(v, n, a->arquivo);
  if (!n && !naVaga && destinoFora(a->arquivo))
    for (int i = 1; i == 1 || i <= a->nPartes; i++) {
      proxyts_dvr_nome_parte(a->arquivo, i, p, sizeof p);
      n = juntarParte(v, n, p, 0, 1);
    }
  for (int i = 0; slot > 0 && proxyts_dvr_parte(slot, i, p, sizeof p, &b); i++) n = juntarParte(v, n, p, b, 0);
  if (a->arquivo[0]) {
    caminhoReserva(a->canalId, a->ini, res, sizeof res);
    n = juntarDoDisco(v, n, res);
  }
  return n;
}

// Uma linha por parte com dados: cada uma toca, espelha e apaga sozinha.
static void registrarPartesTrava(const DvrAgendamento *ag, int slot, unsigned long long bytes) {
  DvrAgendamento a = *ag, p = a;   // registrar solta a trava: `ag` pode mudar de lugar
  DvrParte *v = malloc(PROXYTS_DVR_PARTES * sizeof *v);
  int total = v ? listarPartesTrava(&a, slot, v) : 0, n = 0, k = 0;
  for (int i = 0; i < total; i++) {
    if (v[i].bytes || v[i].fora) n++;
    else remove(v[i].arquivo);
  }
  if (!n) registrarGravacaoTrava(&a, bytes);
  for (int i = 0; i < total; i++) {
    if (!v[i].bytes && !v[i].fora) continue;
    snprintf(p.arquivo, sizeof p.arquivo, "%s", v[i].arquivo);
    if (n > 1) snprintf(p.titulo, sizeof p.titulo, "%.140s · %d/%d", a.titulo[0] ? a.titulo : a.canalNome, ++k, n);
    registrarGravacaoTrava(&p, v[i].bytes);
  }
  free(v);
}

// Uma gravacao interrompida por um reinicio que nao vai poder continuar: o que
// ja estava gravado vira gravacao. 1 = havia algo.
static int guardarRestoTrava(DvrAgendamento *a) {
  DvrParte *v;
  int n, tem = 0;
  if (!a->arquivo[0] || !(v = malloc(PROXYTS_DVR_PARTES * sizeof *v))) return 0;
  n = listarPartesTrava(a, 0, v);
  for (int i = 0; i < n; i++) if (v[i].bytes || v[i].fora) tem = 1;
  free(v);
  if (!tem) return 0;
  a->estado = DVR_AG_CONCLUIDO;
  registrarPartesTrava(a, 0, 0);
  return 1;
}

// Comeca a baixar o que ja passou. Solta a trava no meio: 1 = a lista pode ter mudado.
// O arquivo do canal fecha um pouco depois do programa: espera um minuto.
static int (*arquivoFn)(const char *, time_t, time_t, int, char *, size_t, char *, size_t);
static int (*ocupadoFn)(const char *);
void dvr_definir_arquivo(int (*fn)(const char *, time_t, time_t, int, char *, size_t, char *, size_t)) { arquivoFn = fn; }
void dvr_definir_ocupado(int (*fn)(const char *)) { ocupadoFn = fn; }
static int iniciarDoArquivoTrava(int i, time_t agora) {
  static time_t proxima;
  DvrAgendamento a = agLista[i];
  char url[1024] = "", cabs[512] = "", dir[384], arq[512], safe[64], res[512], interna[384];
  int slot = -1, noUsb = 0, achou;
  if (agora < a.fim + 60 || agora < proxima || !arquivoFn) return 0;
  for (int k = 0; k < agTotal; k++)   // um de cada vez: cada um ocupa uma conexao
    if (agLista[k].doArquivo && agLista[k].estado == DVR_AG_GRAVANDO) return 0;
  DVR_DESTRAVA();
  if (ocupadoFn && ocupadoFn(a.canalId)) { DVR_TRAVA(); proxima = agora + 15; return 1; }
  achou = arquivoFn(a.canalId, a.ini, a.fim, 1, url, sizeof url, cabs, sizeof cabs) && url[0];
  caminhoReserva(a.canalId, a.ini, res, sizeof res);
  if (achou) {
    noUsb = pastaGravacao(dir, sizeof dir);
    criarPastaRec(dir);
    limparNomeArq(a.canalId, safe, sizeof safe);
    snprintf(arq, sizeof arq, "%s/%s_%lld.ts", dir, safe, (long long)a.ini);
    snprintf(interna, sizeof interna, "%.360s/dvr", baseDados());
    if (noUsb) criarPastaRec(interna);
    if (a.arquivo[0]) apagarPartes(0, &a);   // recomecou: o pedaco antigo nao tem emenda
    slot = proxyts_dvr_iniciar_arquivo(url, cabs[0] ? cabs : NULL, arq, (int)(a.fim - a.ini));
    if (slot > 0 && noUsb) proxyts_dvr_reserva(slot, res);
  }
  DVR_TRAVA();
  if (achou && slot <= 0) { proxima = agora + 30; return 1; }   // sem vaga agora
  for (int j = 0; j < agTotal; j++) {
    if (strcmp(agLista[j].canalId, a.canalId) || agLista[j].ini != a.ini || agLista[j].estado != DVR_AG_PENDENTE) continue;
    if (slot > 0) {
      agLista[j].estado = DVR_AG_GRAVANDO; agLista[j].slotId = slot; agLista[j].nPartes = 0;
      snprintf(agLista[j].arquivo, sizeof agLista[j].arquivo, "%s", arq);
      slot = 0;
    } else if (agora > a.fim + 6 * 3600) {   // a lista de canais pode ainda estar chegando
      agLista[j].estado = DVR_AG_ERRO;
      snprintf(agLista[j].erroMsg, sizeof agLista[j].erroMsg, "%s", i18n("O canal não guarda mais este programa"));
    } else proxima = agora + 60;
    salvarAgenda();
    break;
  }
  if (slot > 0) { DVR_DESTRAVA(); proxyts_dvr_parar(slot); DVR_TRAVA(); }   // cancelado no meio
  return 1;
}

void dvr_passo(void) {
  time_t agora;
  if (!dvr_suportado(NULL, 0)) return;
  DVR_TRAVA();
  carregarDados();
  agora = dvrAgora();

  // 1. Acompanhar gravacoes ativas e concluir ao atingir o horario final ou EOF.
  for (int i = 0; i < agTotal; i++) {
    if (agLista[i].estado != DVR_AG_GRAVANDO || agLista[i].slotId <= 0) continue;
    int slot = agLista[i].slotId;
    int deveParar = !agLista[i].doArquivo && agora >= agLista[i].fim;
    if (contarPartes(&agLista[i])) salvarAgenda();
    ProxytsDvrEstado st;
    int tem = proxyts_dvr_estado(slot, &st);
    if (!tem || !st.ativo || deveParar) {
      DvrAgendamento copia = agLista[i];
      DVR_DESTRAVA();
      if (tem && st.ativo) proxyts_dvr_parar(slot);
      tem = proxyts_dvr_estado(slot, &st);
      DVR_TRAVA();
      unsigned long long bytes = tem ? st.bytes : 0;
#if !defined(_WIN32)
      struct stat sb;
      if (copia.arquivo[0] && stat(copia.arquivo, &sb) == 0 && (unsigned long long)sb.st_size > bytes)
        bytes = (unsigned long long)sb.st_size;
#endif
      for (int j = 0; j < agTotal; j++) {
        if (!strcmp(agLista[j].canalId, copia.canalId) && agLista[j].ini == copia.ini &&
            agLista[j].estado == DVR_AG_GRAVANDO && agLista[j].slotId == slot) {
          agLista[j].slotId = 0;
          // A vaga que foi para a reserva nao sabe o que ficou de antes no
          // destino; a que abriu o proprio destino sabe que ele esta vazio.
          if (tem && st.erro && bytes == 0 && strcmp(st.arquivo, copia.arquivo) &&
              guardarRestoTrava(&agLista[j])) {
            // o que ja estava gravado entrou na lista
          } else if (tem && st.erro && bytes == 0) {
            agLista[j].estado = DVR_AG_ERRO;
            snprintf(agLista[j].erroMsg, sizeof agLista[j].erroMsg, "%s", st.erroMsg);
            apagarPartes(slot, &agLista[j]);
          } else {
            agLista[j].estado = DVR_AG_CONCLUIDO;
            registrarPartesTrava(&agLista[j], slot, bytes);
          }
          salvarAgenda();
          break;
        }
      }
    }
  }

  // 2. Iniciar agendamentos cuja janela esta aberta agora.
  for (int i = 0; i < agTotal; i++) {
    if (agLista[i].estado != DVR_AG_PENDENTE) continue;
    if (agLista[i].doArquivo) { if (iniciarDoArquivoTrava(i, agora)) i = -1; continue; }
    if (agora >= agLista[i].fim) {
      if (!guardarRestoTrava(&agLista[i])) {
        agLista[i].estado = DVR_AG_ERRO;
        snprintf(agLista[i].erroMsg, sizeof agLista[i].erroMsg, "%s",
                 i18n("Horário do agendamento expirou antes da captura"));
      }
      salvarAgenda();
      continue;
    }
    if (agora >= agLista[i].ini) {
      char url[1024] = "", cabs[512] = "", idSafe[64], dir[384], arq[512];
      char canalId[96];
      time_t ini = agLista[i].ini, fim = agLista[i].fim;
      snprintf(canalId, sizeof canalId, "%s", agLista[i].canalId);
      char antes[512];
      snprintf(antes, sizeof antes, "%s", agLista[i].arquivo);
      DVR_DESTRAVA();
      if (!resolverCanalUrl(canalId, url, sizeof url, cabs, sizeof cabs) || !url[0]) {
        DVR_TRAVA();
        for (int j = 0; j < agTotal; j++) {
          if (!strcmp(agLista[j].canalId, canalId) && agLista[j].ini == ini &&
              agLista[j].estado == DVR_AG_PENDENTE) {
            if (!guardarRestoTrava(&agLista[j])) {
              agLista[j].estado = DVR_AG_ERRO;
              snprintf(agLista[j].erroMsg, sizeof agLista[j].erroMsg, "%s",
                       i18n("Canal indisponível para iniciar gravação DVR"));
            }
            salvarAgenda();
            break;
          }
        }
        continue;
      }
      int noUsb = pastaGravacao(dir, sizeof dir);
      criarPastaRec(dir);
      limparNomeArq(canalId, idSafe, sizeof idSafe);
      snprintf(arq, sizeof arq, "%s/%s_%lld.ts", dir, idSafe, (long long)ini);
      char res[512], interna[384];
      int naReserva = 0, retomou = 0;
      caminhoReserva(canalId, ini, res, sizeof res);
      snprintf(interna, sizeof interna, "%.360s/dvr", baseDados());
#if !defined(_WIN32)
      // Retomada: continua onde a gravacao parou, mesmo que o lugar tenha
      // mudado. Ja na reserva, ou com o pendrive fora, segue nela; a agenda
      // guarda o destino pedido, para o trecho que ficou la entrar na lista.
      if (antes[0]) {
        if (access(res, W_OK) == 0 || destinoFora(antes)) naReserva = 1;
        else if (access(antes, W_OK) == 0) {
          // A reserva segue o lugar do arquivo, nao o que se escolheria agora:
          // um pendrive quase cheio ja nao seria escolhido, mas e onde ele esta.
          size_t k = strlen(interna);
          retomou = 1;
          snprintf(arq, sizeof arq, "%s", antes);
          noUsb = strncmp(arq, interna, k) || arq[k] != '/';
        }
      }
#endif
      {
        long long wallFim = (long long)time(NULL) + (long long)(fim > agora ? (fim - agora) : 1);
        if (noUsb || naReserva) criarPastaRec(interna);
        int slot = proxyts_dvr_iniciar(url, cabs[0] ? cabs : NULL, naReserva ? res : arq, wallFim);
        if (slot > 0 && noUsb && !naReserva) proxyts_dvr_reserva(slot, res);
      DVR_TRAVA();
      for (int j = 0; j < agTotal; j++) {
        if (!strcmp(agLista[j].canalId, canalId) && agLista[j].ini == ini &&
              agLista[j].estado == DVR_AG_PENDENTE) {
          if (slot > 0) {
            agLista[j].estado = DVR_AG_GRAVANDO;
            agLista[j].slotId = slot;
            snprintf(agLista[j].arquivo, sizeof agLista[j].arquivo, "%s", naReserva ? antes : arq);
            if (!naReserva && !retomou) agLista[j].nPartes = 0;
          } else if (!guardarRestoTrava(&agLista[j])) {
            agLista[j].estado = DVR_AG_ERRO;
            snprintf(agLista[j].erroMsg, sizeof agLista[j].erroMsg, "%s",
                     i18n("Falha ao iniciar captura do DVR"));
          }
          salvarAgenda();
          break;
        }
      }
      }
    }
  }

  // 3. Processar fila de espelhamento SMB e remocoes sincronizadas pendentes.
  if (smbCfg.configurado && dvrSmbAtivo()) {
    DvrSmbCfg cfg = smbCfg;
    DvrSmbOps ops = smbOps;
    int hasOps = temSmbOps;
    for (int i = 0; i < gravTotal; i++) {
      if (gravLista[i].smbEstado == DVR_SMB_REMOVIDO) {
        char cid[96], csmb[512], aloc[512], err[160] = "";
        if (smbEnvioAtivo && !strcmp(gravLista[i].id, smbEnvioId)) continue;
        snprintf(cid, sizeof cid, "%s", gravLista[i].id);
        snprintf(csmb, sizeof csmb, "%s", gravLista[i].caminhoSmb);
        snprintf(aloc, sizeof aloc, "%s", gravLista[i].arquivoLocal);
        DVR_DESTRAVA();
        int okDel = smbApagarArquivo(&cfg, &ops, hasOps, csmb, aloc, err, sizeof err);
        DVR_TRAVA();
        if (okDel) {
          for (int j = 0; j < gravTotal; j++) {
            if (!strcmp(gravLista[j].id, cid)) {
              memmove(&gravLista[j], &gravLista[j + 1], (size_t)(gravTotal - 1 - j) * sizeof gravLista[0]);
              gravTotal--;
              salvarGravacoes();
              break;
            }
          }
          i = -1;
        }
        continue;
      }
      if (!smbEnvioAtivo &&
          (gravLista[i].smbEstado == DVR_SMB_PENDENTE ||
           (gravLista[i].smbEstado == DVR_SMB_ERRO && gravLista[i].smbTentativas < 3 &&
            agora - ultimoSmbRetry >= 2))) {
        ultimoSmbRetry = agora;
#if !defined(_WIN32)
        {
          DvrSmbEnvio *job = calloc(1, sizeof *job);
          if (job) {
            pthread_t t;
            job->cfg = cfg;
            job->ops = ops;
            job->hasOps = hasOps;
            snprintf(job->id, sizeof job->id, "%s", gravLista[i].id);
            snprintf(job->local, sizeof job->local, "%s", gravLista[i].arquivoLocal);
            snprintf(smbEnvioId, sizeof smbEnvioId, "%s", job->id);
            smbEnvioAtivo = 1;
            if (pthread_create(&t, NULL, smbEnvioFio, job) == 0) pthread_detach(t);
            else {
              smbEnvioAtivo = 0;
              smbEnvioId[0] = 0;
              free(job);
            }
          }
        }
#else
        // Sem pthreads neste alvo; o backend SMB ja esta indisponivel nele.
#endif
        break; // um envio por vez para manter o fio principal leve
      }
    }
  }
  DVR_DESTRAVA();
}
