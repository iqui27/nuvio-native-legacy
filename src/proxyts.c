// PROXY DE TS DA LIVE TV. Ver proxyts.h para o porque.
#include "mediaurl.h"
#include "idioma.h"
#include "proxyts.h"
#include <string.h>

int proxyts_candidata(const char *url, int mp4) {
  const char *q;
  size_t n;
  if (!url || mp4) return 0;
  if (strncmp(url, "http://", 7) && strncmp(url, "https://", 8)) return 0;
  // A extensao do caminho, sem a query: ".../video.mp4?token=..." e arquivo.
  q = strchr(url, '?');
  n = q ? (size_t)(q - url) : strlen(url);
  if (n >= 4 && (!strncmp(url + n - 4, ".mp4", 4) || !strncmp(url + n - 4, ".mkv", 4))) return 0;
  return 1;
}

#if defined(__EMSCRIPTEN__) || defined(_WIN32)
void proxyts_definir_cabecalhos(const char *c) { (void)c; }
int  proxyts_redirecionou(void) { return 0; }
int  proxyts_disponivel(void) { return 0; }
int  proxyts_url(const char *f, char *s, size_t n) { (void)f; (void)s; (void)n; return 0; }
int  proxyts_url_t(const char *f, double t, char *s, size_t n) { (void)f; (void)t; (void)s; (void)n; return 0; }
int  proxyts_vod_seek_url(double t, char *s, size_t n) { (void)t; (void)s; (void)n; return 0; }
int  proxyts_vod_ativo(void) { return 0; }
double proxyts_vod_deslocamento(void) { return 0; }
double proxyts_vod_duracao(void) { return -1.0; }
void proxyts_parar(void) {}
int  proxyts_e_url(const char *u) { (void)u; return 0; }
void proxyts_definir_timeshift(const char *d) { (void)d; }
void proxyts_timeshift_encerrar(void) {}
void proxyts_timeshift_segurar(int s) { (void)s; }
int  proxyts_timeshift_janela_s(void) { return 0; }
int  proxyts_timeshift_url(int a, char *s, size_t n) { (void)a; (void)s; (void)n; return 0; }
void proxyts_definir_local(const char *(*f)(const char *, char *, size_t)) { (void)f; }
const char *proxyts_resolver(const char *url, char *buf, size_t n) {
  (void)buf; (void)n;
  return url && !strncmp(url, PROXYTS_PREFIXO, 8) ? url + 8 : url;
}
#else

#include "rede.h"
#include "livetv_regras.h"
// Keep the network proxy independent of SDL headers.
extern int ajustes_livetv_resolucao(void);
#include <arpa/inet.h>
#include <errno.h>
#include <netinet/in.h>
#include <pthread.h>
#include <signal.h>
#include <stdatomic.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <time.h>
#include <unistd.h>

#ifndef MSG_NOSIGNAL
#define MSG_NOSIGNAL 0   // Mac: SO_NOSIGPIPE no socket
#endif

#define PX_SEG_MAX      64        // segmentos lidos de uma playlist
#define PX_SEG_TETO     (48L << 20)  // um segmento nunca passa disto
#define PX_PONTA        3         // comeca 3 segmentos antes do fim (como os players)
#define PX_SEM_NOVO_S   40        // sem segmento novo por isto: a fonte morreu
#define PX_FALHAS_MAX   6         // pedidos de playlist seguidos que falharam

static pthread_mutex_t trava = PTHREAD_MUTEX_INITIALIZER;
static int sockOuvir = -1, porta;
static char fonteAtual[NV_MEDIA_URL_MAX];
// VOD (#1087): ponto de entrada da proxima sessao e a descricao da sessao em
// curso (posicao do primeiro segmento na linha do filme, duracao total). Tudo
// protegido pela trava global.
static double vodSeekPendente, vodDeslG, vodDurG = -1.0;
static int vodOnG;
// Cabecalhos do addon: os pendentes (proxima sessao) e os da sessao em curso.
static char cabsPendentes[512], cabsAtual[512];
static atomic_uint sessaoAtual, sessaoRedirecionada;
// O &k= da URL local. O loopback e de todos os apps do aparelho e o numero da
// sessao se adivinha; sem a chave, outro app leria o canal, a gravacao do
// pendrive ou, no 302, o endereco da fonte com a senha dentro.
static uint64_t chaveAtual;
// O download do segmento em curso, para a troca de canal cortar na hora (a
// conta de 1 tela recusaria o canal novo com o velho ainda baixando).
static volatile int *cancelarEmCurso;

// --- playlist -----------------------------------------------------------------
typedef struct {
  int  alvo;            // EXT-X-TARGETDURATION (s)
  long seq0;            // EXT-X-MEDIA-SEQUENCE
  int  n;
  char uri[PX_SEG_MAX][1024];
  int  mestre;          // e master playlist: uri[0] e a variante escolhida
  int  fim;             // EXT-X-ENDLIST
  // O que o proxy NAO converte (#283): segmento cifrado (EXT-X-KEY com METHOD
  // diferente de NONE) e segmento fMP4 (EXT-X-MAP). Os dois chegariam ao uMS
  // como lixo; o certo e encerrar e deixar o app tentar a fonte direto.
  int  cifrado, fmp4;
} PxLista;

// "Nome: valor" por linha -> vetor terminado em NULL para rede.h (ate 7).
static const char *const *pxVetor(char *copia, const char **v) {
  char *l, *ctx = NULL;
  int k = 0;
  for (l = strtok_r(copia, "\n", &ctx); l && k < 7; l = strtok_r(NULL, "\n", &ctx))
    if (*l) v[k++] = l;
  v[k] = NULL;
  return k ? v : NULL;
}

static void pxJuntar(const char *base, const char *rel, char *dst, size_t n) {
  size_t semQuery = strcspn(base, "?"), barra = 0, i;
  if (!strncmp(rel, "http://", 7) || !strncmp(rel, "https://", 8)) { snprintf(dst, n, "%s", rel); return; }
  if (rel[0] == '/') {
    const char *h = strstr(base, "://"), *b = h ? strchr(h + 3, '/') : NULL;
    snprintf(dst, n, "%.*s%s", b ? (int)(b - base) : (int)strlen(base), base, rel);
    return;
  }
  for (i = 0; i < semQuery; i++) if (base[i] == '/') barra = i;
  snprintf(dst, n, "%.*s/%s", (int)barra, base, rel);
}

// Distancia de altura sem estouro de sinal (TASK-256): a altura vem do
// RESOLUTION= da playlist — texto de servidor externo, sem teto. Uma playlist
// hostil com "1920x-2147483648" estourava "altura - alvo" (INT_MIN - 1080) e
// caia no abs(INT_MIN) — UB duplo sob UBSan. Saturar vale: so importa se esta
// mais perto ou mais longe do alvo, e o saturado e sempre o mais longe.
static int pxDifAltura(int altura, int alvo) {
  long long d = (long long)altura - (long long)alvo;
  if (d < 0) return d < -2147483647LL ? 2147483647 : (int)-d;
  return d > 2147483647LL ? 2147483647 : (int)d;
}

// Parse a media/master playlist. Automatic uses the highest variant; an
// explicit resolution uses the nearest height. Re-read settings on each open.
static int pxLer(const char *texto, const char *base, PxLista *l) {
  const char *p = texto;
  int proximaEhVariante = 0, altura = 0, melhorAltura = -1;
  int alvo = nv_res_opcao_altura(ajustes_livetv_resolucao()), melhorDif = 1 << 30;
  long banda = 0, melhorBanda = -1;
  memset(l, 0, sizeof *l);
  l->alvo = 6;
  if (!texto || strncmp(texto, "#EXTM3U", 7)) return 0;
  while (p && *p) {
    size_t k = strcspn(p, "\r\n");
    char linha[1024];
    snprintf(linha, sizeof linha, "%.*s", (int)(k < sizeof linha ? k : sizeof linha - 1), p);
    if (!strncmp(linha, "#EXT-X-TARGETDURATION:", 22)) l->alvo = atoi(linha + 22);
    else if (!strncmp(linha, "#EXT-X-MEDIA-SEQUENCE:", 22)) l->seq0 = atol(linha + 22);
    else if (!strncmp(linha, "#EXT-X-ENDLIST", 14)) l->fim = 1;
    else if (!strncmp(linha, "#EXT-X-KEY:", 11) && !strstr(linha, "METHOD=NONE")) l->cifrado = 1;
    else if (!strncmp(linha, "#EXT-X-MAP:", 11)) l->fmp4 = 1;
    else if (!strncmp(linha, "#EXT-X-STREAM-INF", 17)) {
      const char *r = strstr(linha, "RESOLUTION="), *b = strstr(linha, "BANDWIDTH=");
      int largura;
      altura = 0; banda = b ? atol(b + 10) : 0;
      if (r) sscanf(r + 11, "%dx%d", &largura, &altura);
      proximaEhVariante = 1;
    }
    else if (linha[0] && linha[0] != '#') {
      if (proximaEhVariante) {
        int dif = pxDifAltura(altura, alvo);
        if (!l->mestre || (alvo ? dif < melhorDif :
            altura > melhorAltura || (altura == melhorAltura && banda > melhorBanda))) {
          melhorAltura = altura; melhorBanda = banda; melhorDif = dif;
          l->mestre = 1; pxJuntar(base, linha, l->uri[0], sizeof l->uri[0]); l->n = 1;
        }
        proximaEhVariante = 0;
      } else if (!l->mestre && l->n < PX_SEG_MAX) {
        pxJuntar(base, linha, l->uri[l->n], sizeof l->uri[0]);
        l->n++;
      }
    }
    p += k;
    while (*p == '\r' || *p == '\n') p++;
  }
  if (l->alvo < 1) l->alvo = 1;
  if (l->alvo > 15) l->alvo = 15;
  return l->n > 0;
}

// ============================================================================
// HLS VOD (#1087): playlist com ENDLIST inteira na memoria, AES-128 no proxy e
// audio separado (EXT-X-MEDIA) muxado no mesmo TS. Tudo puro e testavel em
// qualquer alvo; a ingestao em si e o pxVodFluxo mais abaixo.
// ============================================================================

// --- AES-128 (CBC, so decifrar) ----------------------------------------------
// Implementacao compacta de dominio publico (mesma construcao do tiny-AES):
// sbox/tabela de rcon fixas, expansao de chave para 176 bytes e decifragem de
// bloco. O HLS decifra segmento a segmento: CBC com o IV da playlist ou, sem
// IV explicito, o numero de sequencia do segmento em big-endian nos ultimos 4
// bytes do IV (RFC 8216 §5.2).
static const unsigned char aesSbox[256] = {
  0x63,0x7c,0x77,0x7b,0xf2,0x6b,0x6f,0xc5,0x30,0x01,0x67,0x2b,0xfe,0xd7,0xab,0x76,
  0xca,0x82,0xc9,0x7d,0xfa,0x59,0x47,0xf0,0xad,0xd4,0xa2,0xaf,0x9c,0xa4,0x72,0xc0,
  0xb7,0xfd,0x93,0x26,0x36,0x3f,0xf7,0xcc,0x34,0xa5,0xe5,0xf1,0x71,0xd8,0x31,0x15,
  0x04,0xc7,0x23,0xc3,0x18,0x96,0x05,0x9a,0x07,0x12,0x80,0xe2,0xeb,0x27,0xb2,0x75,
  0x09,0x83,0x2c,0x1a,0x1b,0x6e,0x5a,0xa0,0x52,0x3b,0xd6,0xb3,0x29,0xe3,0x2f,0x84,
  0x53,0xd1,0x00,0xed,0x20,0xfc,0xb1,0x5b,0x6a,0xcb,0xbe,0x39,0x4a,0x4c,0x58,0xcf,
  0xd0,0xef,0xaa,0xfb,0x43,0x4d,0x33,0x85,0x45,0xf9,0x02,0x7f,0x50,0x3c,0x9f,0xa8,
  0x51,0xa3,0x40,0x8f,0x92,0x9d,0x38,0xf5,0xbc,0xb6,0xda,0x21,0x10,0xff,0xf3,0xd2,
  0xcd,0x0c,0x13,0xec,0x5f,0x97,0x44,0x17,0xc4,0xa7,0x7e,0x3d,0x64,0x5d,0x19,0x73,
  0x60,0x81,0x4f,0xdc,0x22,0x2a,0x90,0x88,0x46,0xee,0xb8,0x14,0xde,0x5e,0x0b,0xdb,
  0xe0,0x32,0x3a,0x0a,0x49,0x06,0x24,0x5c,0xc2,0xd3,0xac,0x62,0x91,0x95,0xe4,0x79,
  0xe7,0xc8,0x37,0x6d,0x8d,0xd5,0x4e,0xa9,0x6c,0x56,0xf4,0xea,0x65,0x7a,0xae,0x08,
  0xba,0x78,0x25,0x2e,0x1c,0xa6,0xb4,0xc6,0xe8,0xdd,0x74,0x1f,0x4b,0xbd,0x8b,0x8a,
  0x70,0x3e,0xb5,0x66,0x48,0x03,0xf6,0x0e,0x61,0x35,0x57,0xb9,0x86,0xc1,0x1d,0x9e,
  0xe1,0xf8,0x98,0x11,0x69,0xd9,0x8e,0x94,0x9b,0x1e,0x87,0xe9,0xce,0x55,0x28,0xdf,
  0x8c,0xa1,0x89,0x0d,0xbf,0xe6,0x42,0x68,0x41,0x99,0x2d,0x0f,0xb0,0x54,0xbb,0x16 };
static const unsigned char aesRsbox[256] = {
  0x52,0x09,0x6a,0xd5,0x30,0x36,0xa5,0x38,0xbf,0x40,0xa3,0x9e,0x81,0xf3,0xd7,0xfb,
  0x7c,0xe3,0x39,0x82,0x9b,0x2f,0xff,0x87,0x34,0x8e,0x43,0x44,0xc4,0xde,0xe9,0xcb,
  0x54,0x7b,0x94,0x32,0xa6,0xc2,0x23,0x3d,0xee,0x4c,0x95,0x0b,0x42,0xfa,0xc3,0x4e,
  0x08,0x2e,0xa1,0x66,0x28,0xd9,0x24,0xb2,0x76,0x5b,0xa2,0x49,0x6d,0x8b,0xd1,0x25,
  0x72,0xf8,0xf6,0x64,0x86,0x68,0x98,0x16,0xd4,0xa4,0x5c,0xcc,0x5d,0x65,0xb6,0x92,
  0x6c,0x70,0x48,0x50,0xfd,0xed,0xb9,0xda,0x5e,0x15,0x46,0x57,0xa7,0x8d,0x9d,0x84,
  0x90,0xd8,0xab,0x00,0x8c,0xbc,0xd3,0x0a,0xf7,0xe4,0x58,0x05,0xb8,0xb3,0x45,0x06,
  0xd0,0x2c,0x1e,0x8f,0xca,0x3f,0x0f,0x02,0xc1,0xaf,0xbd,0x03,0x01,0x13,0x8a,0x6b,
  0x3a,0x91,0x11,0x41,0x4f,0x67,0xdc,0xea,0x97,0xf2,0xcf,0xce,0xf0,0xb4,0xe6,0x73,
  0x96,0xac,0x74,0x22,0xe7,0xad,0x35,0x85,0xe2,0xf9,0x37,0xe8,0x1c,0x75,0xdf,0x6e,
  0x47,0xf1,0x1a,0x71,0x1d,0x29,0xc5,0x89,0x6f,0xb7,0x62,0x0e,0xaa,0x18,0xbe,0x1b,
  0xfc,0x56,0x3e,0x4b,0xc6,0xd2,0x79,0x20,0x9a,0xdb,0xc0,0xfe,0x78,0xcd,0x5a,0xf4,
  0x1f,0xdd,0xa8,0x33,0x88,0x07,0xc7,0x31,0xb1,0x12,0x10,0x59,0x27,0x80,0xec,0x5f,
  0x60,0x51,0x7f,0xa9,0x19,0xb5,0x4a,0x0d,0x2d,0xe5,0x7a,0x9f,0x93,0xc9,0x9c,0xef,
  0xa0,0xe0,0x3b,0x4d,0xae,0x2a,0xf5,0xb0,0xc8,0xeb,0xbb,0x3c,0x83,0x53,0x99,0x61,
  0x17,0x2b,0x04,0x7e,0xba,0x77,0xd6,0x26,0xe1,0x69,0x14,0x63,0x55,0x21,0x0c,0x7d };
static const unsigned char aesRcon[11] = { 0x8d,0x01,0x02,0x04,0x08,0x10,0x20,0x40,0x80,0x1b,0x36 };

typedef struct { unsigned char chave[176]; } Aes128;

static void aes128_iniciar(Aes128 *a, const unsigned char chave[16]) {
  int i, j;
  memcpy(a->chave, chave, 16);
  for (i = 4, j = 1; i < 44; i++) {   // rcon comeca no 1: o 0x8d do [0] e so marcador
    unsigned char t0 = a->chave[i * 4 - 4], t1 = a->chave[i * 4 - 3],
                  t2 = a->chave[i * 4 - 2], t3 = a->chave[i * 4 - 1];
    if (i % 4 == 0) {
      unsigned char r = t0;
      t0 = (unsigned char)(aesSbox[t1] ^ aesRcon[j]);
      t1 = aesSbox[t2]; t2 = aesSbox[t3]; t3 = aesSbox[r];
      j++;
    }
    a->chave[i * 4 + 0] = a->chave[(i - 4) * 4 + 0] ^ t0;
    a->chave[i * 4 + 1] = a->chave[(i - 4) * 4 + 1] ^ t1;
    a->chave[i * 4 + 2] = a->chave[(i - 4) * 4 + 2] ^ t2;
    a->chave[i * 4 + 3] = a->chave[(i - 4) * 4 + 3] ^ t3;
  }
}

static unsigned char aesXtime(unsigned char x) { return (unsigned char)((x << 1) ^ ((x & 0x80) ? 0x1b : 0)); }
static unsigned char aesMult(unsigned char x, unsigned char y) {
  unsigned char r = 0;
  while (y) { if (y & 1) r ^= x; x = aesXtime(x); y >>= 1; }
  return r;
}

static void aes128_dec_bloco(const Aes128 *a, const unsigned char in[16], unsigned char out[16]) {
  unsigned char s[16];
  int round, i, j;
  memcpy(s, in, 16);
  for (i = 0; i < 16; i++) s[i] ^= a->chave[160 + i];
  for (round = 9; round >= 0; round--) {
    unsigned char t[16];
    // InvShiftRows + InvSubBytes
    t[0]=aesRsbox[s[0]];   t[4]=aesRsbox[s[4]];   t[8]=aesRsbox[s[8]];   t[12]=aesRsbox[s[12]];
    t[1]=aesRsbox[s[13]];  t[5]=aesRsbox[s[1]];   t[9]=aesRsbox[s[5]];   t[13]=aesRsbox[s[9]];
    t[2]=aesRsbox[s[10]];  t[6]=aesRsbox[s[14]];  t[10]=aesRsbox[s[2]];  t[14]=aesRsbox[s[6]];
    t[3]=aesRsbox[s[7]];   t[7]=aesRsbox[s[11]];  t[11]=aesRsbox[s[15]]; t[15]=aesRsbox[s[3]];
    for (i = 0; i < 16; i++) s[i] = t[i] ^ a->chave[round * 16 + i];
    if (!round) break;
    // InvMixColumns
    for (i = 0; i < 4; i++) {
      unsigned char *c = s + i * 4;
      unsigned char c0 = c[0], c1 = c[1], c2 = c[2], c3 = c[3];
      c[0] = aesMult(c0,14) ^ aesMult(c1,11) ^ aesMult(c2,13) ^ aesMult(c3,9);
      c[1] = aesMult(c0,9)  ^ aesMult(c1,14) ^ aesMult(c2,11) ^ aesMult(c3,13);
      c[2] = aesMult(c0,13) ^ aesMult(c1,9)  ^ aesMult(c2,14) ^ aesMult(c3,11);
      c[3] = aesMult(c0,11) ^ aesMult(c1,13) ^ aesMult(c2,9)  ^ aesMult(c3,14);
    }
    (void)j;
  }
  memcpy(out, s, 16);
}

// Decifra o bloco de `n` bytes multiplo de 16 no lugar, CBC. Sem IV explicito
// o HLS usa a sequencia do segmento.
static void aes128_dec_cbc(const Aes128 *a, unsigned char *b, size_t n,
                           const unsigned char *iv, long seq) {
  unsigned char ivv[16], anterior[16], bloco[16];
  size_t i;
  if (iv) memcpy(ivv, iv, 16);
  else {
    memset(ivv, 0, 16);
    for (i = 0; i < 4; i++) ivv[15 - i] = (unsigned char)((unsigned long)seq >> (i * 8));
  }
  for (i = 0; i + 16 <= n; i += 16) {
    memcpy(anterior, b + i, 16);
    aes128_dec_bloco(a, b + i, bloco);
    for (size_t j = 0; j < 16; j++) b[i + j] = bloco[j] ^ ivv[j];
    memcpy(ivv, anterior, 16);
  }
}

// --- playlist de midia inteira ------------------------------------------------
typedef struct {
  long seq0;
  int n;
  char (*uri)[1024];
  float *dur;
  double total;
  int fmp4;
  int cifrado;
  char keyUri[1024];
  unsigned char iv[16];
  int temIv;
} PxVod;

static void pxVodLiberar(PxVod *v) {
  free(v->uri); free(v->dur);
  memset(v, 0, sizeof *v);
}

// Atributo de uma tag HLS: pega NOME=valor com aspas opcionais.
static int pxAtributo(const char *linha, const char *nome, char *dst, size_t n) {
  const char *p = strstr(linha, nome);
  size_t k;
  if (!p) return 0;
  p += strlen(nome);
  if (*p == '=') p++;
  if (*p == '"') {
    const char *f = strchr(p + 1, '"');
    if (!f) return 0;
    k = (size_t)(f - p - 1) < n - 1 ? (size_t)(f - p - 1) : n - 1;
    memcpy(dst, p + 1, k); dst[k] = 0;
    return 1;
  }
  k = strcspn(p, ",");
  if (k >= n) k = n - 1;
  memcpy(dst, p, k); dst[k] = 0;
  return 1;
}

static int pxHexByte(const char *p) {
  int v = 0, i;
  for (i = 0; i < 2; i++) {
    char c = p[i];
    v <<= 4;
    if (c >= '0' && c <= '9') v |= c - '0';
    else if (c >= 'a' && c <= 'f') v |= c - 'a' + 10;
    else if (c >= 'A' && c <= 'F') v |= c - 'A' + 10;
    else return -1;
  }
  return v;
}

// Media playlist inteira; 1 se tem ENDLIST (VOD de verdade).
static int pxVodLer(const char *texto, const char *base, PxVod *v) {
  const char *p = texto;
  int cap = 0, fim = 0;
  float dur = 0;
  memset(v, 0, sizeof *v);
  if (!texto || strncmp(texto, "#EXTM3U", 7)) return 0;
  while (p && *p) {
    size_t k = strcspn(p, "\r\n");
    char linha[1056];
    snprintf(linha, sizeof linha, "%.*s", (int)(k < sizeof linha ? k : sizeof linha - 1), p);
    if (!strncmp(linha, "#EXT-X-MEDIA-SEQUENCE:", 22)) v->seq0 = atol(linha + 22);
    else if (!strncmp(linha, "#EXT-X-ENDLIST", 14)) fim = 1;
    else if (!strncmp(linha, "#EXT-X-MAP:", 11)) v->fmp4 = 1;
    else if (!strncmp(linha, "#EXT-X-KEY:", 11) && !strstr(linha, "METHOD=NONE")) {
      char uri[1024], ivs[64];
      v->cifrado = 1;
      if (pxAtributo(linha, "URI", uri, sizeof uri)) pxJuntar(base, uri, v->keyUri, sizeof v->keyUri);
      if (pxAtributo(linha, "IV", ivs, sizeof ivs)) {
        const char *x = ivs;
        int ok = 1, i;
        if (x[0] == '0' && (x[1] == 'x' || x[1] == 'X')) x += 2;
        for (i = 0; i < 16 && ok; i++) {
          int byte = pxHexByte(x + i * 2);
          if (byte < 0) ok = 0;
          else v->iv[i] = (unsigned char)byte;
        }
        v->temIv = ok;
      }
    }
    else if (!strncmp(linha, "#EXTINF:", 8)) dur = (float)atof(linha + 8);
    else if (linha[0] && linha[0] != '#') {
      if (v->n >= cap) {
        int novo = cap ? cap * 2 : 128;
        char (*nu)[1024] = realloc(v->uri, (size_t)novo * sizeof *nu);
        float *nd;
        if (!nu) break;
        v->uri = nu;
        nd = realloc(v->dur, (size_t)novo * sizeof *nd);
        if (!nd) break;
        v->dur = nd;
        cap = novo;
      }
      pxJuntar(base, linha, v->uri[v->n], sizeof v->uri[0]);
      v->dur[v->n] = dur > 0 ? dur : 0;
      v->total += v->dur[v->n];
      v->n++;
      dur = 0;
    }
    p += k;
    while (*p == '\r' || *p == '\n') p++;
  }
  if (!fim || !v->n) { pxVodLiberar(v); return 0; }
  return 1;
}

// Master playlist: escolhe a variante (como pxLer: altura do ajuste, ou a
// maior) e o audio TYPE=AUDIO do grupo dela — DEFAULT=YES primeiro. Devolve as
// URIs absolutas; audioUri[0]=0 quando o video ja traz o audio embutido.
static int pxMestreEscolher(const char *texto, const char *base,
                            char *varUri, size_t nv, char *audioUri, size_t na) {
  const char *p = texto;
  int proximaEhVariante = 0, altura = 0, melhorAltura = -1, melhorDif = 1 << 30;
  int alvo = nv_res_opcao_altura(ajustes_livetv_resolucao());
  long banda = 0, melhorBanda = -1;
  char melhorGrupo[64] = "", grupo[64] = "";
  struct { char uri[1024]; char grupo[64]; int padrao; } rend[12];
  int nRend = 0, achei = 0;
  memset(rend, 0, sizeof rend);
  varUri[0] = 0; audioUri[0] = 0;
  while (p && *p) {
    size_t k = strcspn(p, "\r\n");
    char linha[1056];
    snprintf(linha, sizeof linha, "%.*s", (int)(k < sizeof linha ? k : sizeof linha - 1), p);
    if (!strncmp(linha, "#EXT-X-MEDIA:", 13) && strstr(linha, "TYPE=AUDIO")) {
      if (nRend < 12) {
        pxAtributo(linha, "GROUP-ID", rend[nRend].grupo, sizeof rend[0].grupo);
        char u[1024];
        if (pxAtributo(linha, "URI", u, sizeof u))
          pxJuntar(base, u, rend[nRend].uri, sizeof rend[0].uri);
        rend[nRend].padrao = strstr(linha, "DEFAULT=YES") != NULL;
        nRend++;
      }
    }
    else if (!strncmp(linha, "#EXT-X-STREAM-INF", 17)) {
      const char *r = strstr(linha, "RESOLUTION="), *b = strstr(linha, "BANDWIDTH=");
      int largura;
      altura = 0; banda = b ? atol(b + 10) : 0;
      if (r) sscanf(r + 11, "%dx%d", &largura, &altura);
      pxAtributo(linha, "AUDIO", grupo, sizeof grupo);
      proximaEhVariante = 1;
    }
    else if (linha[0] && linha[0] != '#' && proximaEhVariante) {
      int dif = pxDifAltura(altura, alvo);
      if (!achei || (alvo ? dif < melhorDif :
          altura > melhorAltura || (altura == melhorAltura && banda > melhorBanda))) {
        melhorAltura = altura; melhorBanda = banda; melhorDif = dif;
        pxJuntar(base, linha, varUri, nv);
        snprintf(melhorGrupo, sizeof melhorGrupo, "%s", grupo);
        achei = 1;
      }
      proximaEhVariante = 0;
    }
    p += k;
    while (*p == '\r' || *p == '\n') p++;
  }
  if (!achei) return 0;
  if (melhorGrupo[0]) {
    int esc = -1, i;
    for (i = 0; i < nRend; i++)
      if (!strcmp(rend[i].grupo, melhorGrupo) && rend[i].uri[0] && rend[i].padrao) { esc = i; break; }
    if (esc < 0)
      for (i = 0; i < nRend; i++)
        if (!strcmp(rend[i].grupo, melhorGrupo) && rend[i].uri[0]) { esc = i; break; }
    if (esc >= 0) snprintf(audioUri, na, "%s", rend[esc].uri);
  }
  return 1;
}

// --- MPEG-TS ------------------------------------------------------------------
// Guarda o PAT e o PMT do segmento (o ultimo visto) para repor no comeco de um
// segmento que nao comece por eles.
typedef struct { unsigned char pat[188], pmt[188]; int temPat, temPmt, pmtPid; } PxTabelas;

static int pxPid(const unsigned char *k) { return ((k[1] & 0x1F) << 8) | k[2]; }

static void pxColher(const unsigned char *b, long n, PxTabelas *t) {
  long i;
  for (i = 0; i + 188 <= n; i += 188) {
    const unsigned char *k = b + i;
    int pid;
    if (k[0] != 0x47) break;
    pid = pxPid(k);
    if (pid == 0 && (k[1] & 0x40)) {
      int af = (k[3] >> 4) & 3, off = 4 + (af == 3 ? 1 + k[4] : 0), p, sl, j;
      if (off >= 187) continue;
      p = off + 1 + k[off];
      if (p + 12 > 188 || k[p] != 0) continue;
      sl = ((k[p + 1] & 0x0F) << 8) | k[p + 2];
      for (j = p + 8; j + 4 <= p + 3 + sl - 4 && j + 4 <= 188; j += 4)
        if ((k[j] << 8 | k[j + 1]) != 0) { t->pmtPid = ((k[j + 2] & 0x1F) << 8) | k[j + 3]; break; }
      memcpy(t->pat, k, 188); t->temPat = 1;
    } else if (t->pmtPid && pid == t->pmtPid && (k[1] & 0x40)) {
      memcpy(t->pmt, k, 188); t->temPmt = 1;
    }
    if (t->temPat && t->temPmt && i > 188 * 64) break;
  }
}

// Onde comecam os pacotes alinhados (pode haver lixo antes); -1 = nao e TS.
static long pxInicio(const unsigned char *b, long n) {
  long i;
  for (i = 0; i < 188 && i + 376 < n; i++)
    if (b[i] == 0x47 && b[i + 188] == 0x47 && b[i + 376] == 0x47) return i;
  return -1;
}

// --- mux de audio separado (#1087) ---------------------------------------------
// O TS do video e o TS do audio chegam com PAT/PMT proprios e os MESMOS PIDs
// baixos (0x100/0x101 em geral). A muxagem: o video fica como esta; os PIDs do
// audio sao reescritos para uma faixa livre; os PAT/PMT originais dos dois
// lados sao descartados e o proxy emite PAT/PMT sinteticos listando tudo. Os
// contadores de continuidade nao mudam porque cada PID segue na ordem original
// do seu fluxo; os sinteticos tem contadores proprios.
#define PX_MUX_PMT_PID 0x42          // PMT do programa sintetico
#define PX_MUX_AUDIO_BASE 0x800      // primeira faixa de PIDs do audio

static unsigned pxCrc32Mpeg(const unsigned char *b, size_t n) {
  unsigned crc = 0xffffffffU;
  size_t i;
  int j;
  for (i = 0; i < n; i++) {
    crc ^= (unsigned)b[i] << 24;
    for (j = 0; j < 8; j++) crc = (crc & 0x80000000U) ? (crc << 1) ^ 0x04C11DB7U : crc << 1;
  }
  return crc;
}

// PMT de um fluxo: tipo de cada stream e PID, copiados da secao. Ate 12.
typedef struct { int n; unsigned char tipo[12]; int pid[12]; int descOf[12]; int descTam[12]; } PxPmt;

// Reconstroi a secao PMT de UM pacote (as playlists de HLS cabem num pacote).
static int pxPmtLer(const unsigned char *k, PxPmt *pm) {
  int af, off, sl, pos, fimSec, pi;
  memset(pm, 0, sizeof *pm);
  if (k[0] != 0x47 || !(k[1] & 0x40)) return 0;
  af = (k[3] >> 4) & 3;
  off = 4 + (af == 3 ? 1 + k[4] : 0);
  if (off >= 184) return 0;
  off += 1 + k[off];         // pointer field
  if (off + 12 > 188 || k[off] != 2) return 0;   // table_id 2 = PMT
  sl = ((k[off + 1] & 0x0F) << 8) | k[off + 2];
  if (off + 3 + sl > 188) return 0;
  pi = ((k[off + 10] & 0x0F) << 8) | k[off + 11];
  pos = off + 12 + pi;
  fimSec = off + 3 + sl - 4;   // sem o CRC
  while (pos + 5 <= fimSec && pm->n < 12) {
    int tipo = k[pos], pid = ((k[pos + 1] & 0x1F) << 8) | k[pos + 2];
    int dl = ((k[pos + 3] & 0x0F) << 8) | k[pos + 4];
    if (pos + 5 + dl > fimSec) break;   // descritor fora da secao: fonte mentirosa
    pm->tipo[pm->n] = (unsigned char)tipo;
    pm->pid[pm->n] = pid;
    pm->descOf[pm->n] = pos + 5;
    pm->descTam[pm->n] = dl;
    pm->n++;
    pos += 5 + dl;
  }
  return pm->n > 0;
}

// Varre um segmento TS e devolve a PMT (primeiro pacote do pmtPid com inicio
// de secao). `copiaPmt` guarda os 188 bytes para os descritores.
static int pxPmtScan(const unsigned char *b, long n, int pmtPid, PxPmt *pm, unsigned char *copiaPmt) {
  long i;
  for (i = 0; i + 188 <= n; i += 188) {
    const unsigned char *k = b + i;
    if (k[0] != 0x47) break;
    if (pxPid(k) == pmtPid && (k[1] & 0x40)) {
      memcpy(copiaPmt, k, 188);
      return pxPmtLer(k, pm);
    }
  }
  return 0;
}

// PAT/PMT sinteticos. Video: entradas da PMT original, PIDs inalterados.
// Audio: entradas da PMT original com PIDs remapeados. O PCR fica no primeiro
// stream do video (como os encoders fazem).
static void pxPidEscrever(unsigned char *k, int pid) {
  k[1] = (k[1] & 0xE0) | ((pid >> 8) & 0x1F);
  k[2] = pid & 0xFF;
}

static int pxAudioPid(int pid) { return PX_MUX_AUDIO_BASE + pid; }

static void pxPatSintetico(unsigned char k[188], int cont) {
  unsigned char sec[16];
  unsigned crc;
  memset(k, 0xFF, 188);
  memset(sec, 0, sizeof sec);
  sec[0] = 0x00;                     // table_id PAT
  sec[1] = 0xB0; sec[2] = 13;        // section_syntax, 13 bytes de secao
  sec[3] = 0x00; sec[4] = 0x01;      // tsid
  sec[5] = 0xC1;                     // version 0, current
  sec[6] = 0; sec[7] = 0;
  sec[8] = 0x00; sec[9] = 0x01;      // programa 1
  sec[10] = 0xE0 | ((PX_MUX_PMT_PID >> 8) & 0x1F);
  sec[11] = PX_MUX_PMT_PID & 0xFF;
  crc = pxCrc32Mpeg(sec, 12);
  sec[12] = crc >> 24; sec[13] = crc >> 16; sec[14] = crc >> 8; sec[15] = crc;
  k[0] = 0x47; k[1] = 0x40; k[2] = 0x00;   // pid 0, inicio de secao
  k[3] = 0x10 | (cont & 0x0F);
  k[4] = 0x00;                       // pointer field
  memcpy(k + 5, sec, 16);
}

// Secao PMT montada a partir das entradas dos dois lados; cabe num pacote.
static void pxPmtSintetico(unsigned char k[188], int cont, const PxPmt *v, const PxPmt *a,
                           const unsigned char *vPmtPac, int temAudio) {
  unsigned char sec[176];
  int pos = 9, i, pcr;
  unsigned crc;
  int sl;
  memset(k, 0xFF, 188);
  memset(sec, 0, sizeof sec);
  sec[0] = 0x02;
  sec[3] = 0x00; sec[4] = 0x01;
  sec[5] = 0xC1; sec[6] = 0; sec[7] = 0;
  pcr = v->n ? v->pid[0] : PX_MUX_AUDIO_BASE + 0x100;
  sec[9] = 0xE0 | ((pcr >> 8) & 0x1F);
  sec[10] = pcr & 0xFF;
  sec[11] = 0xF0; sec[12] = 0x00;    // sem descritores de programa
  pos = 13;
  for (i = 0; i < v->n; i++) {
    int dl = v->descTam[i];
    if (pos + 5 + dl + 4 > (int)sizeof sec) break;   // sem espaco: o fluxo fica de fora
    sec[pos] = v->tipo[i];
    sec[pos + 1] = 0xE0 | ((v->pid[i] >> 8) & 0x1F);
    sec[pos + 2] = v->pid[i] & 0xFF;
    sec[pos + 3] = 0xF0 | ((dl >> 8) & 0x0F);
    sec[pos + 4] = dl & 0xFF;
    if (dl > 0 && v->descOf[i] + dl <= 188)
      memcpy(sec + pos + 5, vPmtPac + v->descOf[i], (size_t)dl);
    pos += 5 + dl;
  }
  if (temAudio)
    for (i = 0; i < a->n; i++) {
      int np = pxAudioPid(a->pid[i]);
      int dl = a->descTam[i];
      sec[pos] = a->tipo[i];
      sec[pos + 1] = 0xE0 | ((np >> 8) & 0x1F);
      sec[pos + 2] = np & 0xFF;
      sec[pos + 3] = 0xF0;
      sec[pos + 4] = 0;
      pos += 5;
      (void)dl;
    }
  sl = pos - 3 + 4;                  // section_length: depois deste campo ate o CRC
  sec[1] = 0xB0 | ((sl >> 8) & 0x0F);
  sec[2] = sl & 0xFF;
  crc = pxCrc32Mpeg(sec, (size_t)pos);
  sec[pos] = crc >> 24; sec[pos + 1] = crc >> 16; sec[pos + 2] = crc >> 8; sec[pos + 3] = crc;
  k[0] = 0x47;
  k[1] = 0x40 | ((PX_MUX_PMT_PID >> 8) & 0x1F);
  k[2] = PX_MUX_PMT_PID & 0xFF;
  k[3] = 0x10 | (cont & 0x0F);
  k[4] = 0x00;
  memcpy(k + 5, sec, (size_t)pos + 4);
}

// Reescreve o segmento de audio no lugar: PIDs remapeados, PAT/PMT originais
// derrubados (viram padding de PID nulo 0x1FFF, que o demux ignora).
static void pxAudioRemap(unsigned char *b, long n, const PxPmt *am, int pmtPid) {
  long i;
  int j;
  for (i = 0; i + 188 <= n; i += 188) {
    unsigned char *k = b + i;
    int pid, feito = 0;
    if (k[0] != 0x47) break;
    pid = pxPid(k);
    // As tabelas do TS de audio (PAT, PMT propria, SDT e demais pids de
    // controle) viram null; os fluxos elementares ganham pid novo. O resto
    // — pid desconhecido — tambem vira null: no TS muxado ele colidiria
    // com o video.
    if (pid < 0x20 || pid == pmtPid) { pxPidEscrever(k, 0x1FFF); continue; }
    for (j = 0; j < am->n; j++)
      if (pid == am->pid[j]) { pxPidEscrever(k, pxAudioPid(pid)); feito = 1; break; }
    if (!feito) pxPidEscrever(k, 0x1FFF);
  }
}

// 1 se o pacote e o PAT/PMT original do VIDEO (derrubados no fluxo muxado).
static int pxTabelaOriginal(int pid, int pmtPid) {
  return pid == 0 || (pmtPid && pid == pmtPid);
}

static int pxEnviar(int s, const void *b, size_t n) {
  const char *p = b;
  while (n) {
    ssize_t r = send(s, p, n, MSG_NOSIGNAL);
    if (r < 0 && errno == EINTR) continue;
    if (r <= 0) return 0;
    p += r; n -= (size_t)r;
  }
  return 1;
}

#include "timeshift_disco.h"
// TIMESHIFT LOCAL: a pasta onde a proxima ingestao HLS tambem grava ("" = nao
// grava). Protegida pela trava global.
static char tsDir[700];
// Ate quando a ingestao segue SEM leitor (pausa do player), em time().
static _Atomic long tsSegurarAte;
static int64_t pxAgoraMs(void) {
  struct timespec t;
  clock_gettime(CLOCK_MONOTONIC, &t);
  return (int64_t)t.tv_sec * 1000 + t.tv_nsec / 1000000;
}

typedef struct PxFluxo PxFluxo;
typedef struct PxConexao {
  int s; unsigned sessao; char fonte[NV_MEDIA_URL_MAX]; volatile int cancelar;
  PxFluxo *fluxo;
  struct PxConexao *proxima;
  uint64_t pos;
  int proteger;                    // cursor entregue, protegido por fluxo->trava
  int atrasS;                      // > 0: leitor do timeshift, serve do disco (&atras=N); -1: &atras=0, a ponta
} PxConexao;

// O uMS faz mais de um GET durante o mesmo load (sonda e leitura). Uma
// segunda conexao nao pode fechar a primeira: isso virava endOfStream depois
// de 10..20s na C4. Uma ingestao HLS alimenta todos os leitores locais.
#define PX_BUFFER ((16U << 20) / 188 * 188)
#define PX_BLOCO (188U * 256)
struct PxFluxo {
  pthread_mutex_t trava;
  pthread_cond_t chegou;
  unsigned char *buffer;
  uint64_t inicio, fim;
  uint64_t segmentos[64];
  unsigned nSegmentos;
  PxTabelas tabelas;
  unsigned refs;                    // protegido pela trava global
  int encerrado, leitores;
  PxConexao *clientes;
  time_t semLeitorDesde;
  char lista[4096];
  char cabs[512];                   // os do addon, para playlist e segmentos
  int tsContinuo;                   // 1 = fonte MPEG-TS continua retransmitida (#302), 0 = playlist HLS
  TsDisco *disco;                   // timeshift local; NULL = so o buffer em memoria
  double vodSeek;                   // ponto de entrada VOD em segundos (0 = comeco)
  PxConexao produtor;
};
static PxFluxo *fluxoAtual;
static uint64_t pxCursorInicio(const PxFluxo *f);

// "Voltar ao vivo" (&atras=0): o segmento mais novo do buffer, nao o mais
// antigo (que pode estar 16 MiB atras).
static uint64_t pxCursorRecente(const PxFluxo *f) {
  uint64_t ini = f->inicio;
  unsigned n = f->nSegmentos < 64 ? f->nSegmentos : 64, achou = 0;
  for (unsigned i = 0; i < n; i++)
    if (f->segmentos[i] >= f->inicio && f->segmentos[i] < f->fim && (!achou || f->segmentos[i] > ini)) {
      ini = f->segmentos[i]; achou = 1;
    }
  return achou ? ini : pxCursorInicio(f);
}

static void pxFluxoDestruir(PxFluxo *f) {
  pthread_cond_destroy(&f->chegou);
  pthread_mutex_destroy(&f->trava);
  tsd_fechar(f->disco);
  free(f->buffer); free(f);
}

static void pxFluxoSoltar(PxFluxo *f) {
  int destruir;
  pthread_mutex_lock(&trava);
  destruir = --f->refs == 0;
  pthread_mutex_unlock(&trava);
  if (destruir) pxFluxoDestruir(f);
}

// Chamado com trava global; produtor/leitores conservam suas referencias.
static void pxFluxoParar(void) {
  PxFluxo *f = fluxoAtual;
  if (!f) return;
  fluxoAtual = NULL;
  __atomic_store_n(&f->produtor.cancelar, 1, __ATOMIC_RELEASE);
  pthread_mutex_lock(&f->trava);
  f->encerrado = 1; pthread_cond_broadcast(&f->chegou);
  pthread_mutex_unlock(&f->trava);
  if (--f->refs == 0) pxFluxoDestruir(f);
}

static int pxViva(const PxConexao *c) {
  if (__atomic_load_n(&c->cancelar, __ATOMIC_ACQUIRE) || atomic_load(&sessaoAtual) != c->sessao) return 0;
  if (c->s < 0 && c->fluxo) {
    int ocioso;
    pthread_mutex_lock(&c->fluxo->trava);
    // Com timeshift a ingestao sobrevive a pausa (o player para de ler e a
    // conexao dele cai) enquanto o player pedir (proxyts_timeshift_segurar).
    ocioso = c->fluxo->semLeitorDesde && time(NULL) - c->fluxo->semLeitorDesde >=
             3 && !(c->fluxo->disco && !c->fluxo->disco->erro && (long)time(NULL) < atomic_load(&tsSegurarAte));
    pthread_mutex_unlock(&c->fluxo->trava);
    if (ocioso) return 0;
  }
  return 1;
}

static void pxDormir(const PxConexao *c, int ms) {
  while (ms > 0 && pxViva(c)) { usleep(100 * 1000); ms -= 100; }
}

// A playlist (de midia) ao vivo, com a variante resolvida. `final` recebe o
// endereco depois dos redirecionamentos — e a base dos segmentos.
//
// COM CABECALHOS DO ADDON (#283) o pedido sai por rede_baixar_bin_medido_
// controle, que os aceita mas nao diz o endereco final: a base dos segmentos
// e o endereco pedido. O redirecionamento da FONTE ja foi resolvido uma vez em
// pxAtender (rede_url_final_cab), e e esse endereco que chega aqui.
static int pxPlaylist(const char *url, const char *cabs, PxLista *l, char *final, size_t nf) {
  char atual[NV_MEDIA_URL_MAX];
  int volta;
  snprintf(atual, sizeof atual, "%s", url);
  for (volta = 0; volta < 3; volta++) {
    long n = 0;
    int st = 0, er = 0;
    char fin[NV_MEDIA_URL_MAX];
    char *b;
    fin[0] = 0;
    if (cabs && *cabs) {
      char copia[512];
      const char *v[8];
      RedeMedida md;
      RedeControle ctl;
      memset(&md, 0, sizeof md);
      ctl.max_bytes = 1048576; ctl.cancelado = NULL;
      snprintf(copia, sizeof copia, "%s", cabs);
      b = rede_baixar_bin_medido_controle(atual, 8, pxVetor(copia, v), &ctl, &n, &md);
      if (b && (md.status < 200 || md.status >= 300)) { free(b); b = NULL; }
    } else
      b = rede_baixar_trecho_st(atual, 8, 0, 1048575, &n, &st, &er, fin, sizeof fin);
    if (!b || n <= 0) { free(b); return 0; }
    if (fin[0]) snprintf(atual, sizeof atual, "%s", fin);
    if (!pxLer(b, atual, l)) { free(b); return 0; }
    free(b);
    if (!l->mestre) { snprintf(final, nf, "%s", atual); return 1; }
    snprintf(atual, sizeof atual, "%s", l->uri[0]);
  }
  return 0;
}

static void pxInicioSegmento(PxFluxo *f) {
  pthread_mutex_lock(&f->trava);
  f->segmentos[f->nSegmentos++ % 64] = f->fim;
  pthread_mutex_unlock(&f->trava);
}

static int pxEntregar(PxConexao *c, const void *b, size_t n) {
  PxFluxo *f = c->fluxo;
  const unsigned char *p = b;
  while (n) {
    size_t guardar = n < PX_BLOCO ? n : PX_BLOCO, off, primeira;
    uint64_t limite;
    struct timespec prazo;
    pthread_mutex_lock(&f->trava);
    limite = f->fim + guardar > PX_BUFFER ? f->fim + guardar - PX_BUFFER : 0;
    clock_gettime(CLOCK_REALTIME, &prazo); prazo.tv_nsec += 250000000;
    if (prazo.tv_nsec >= 1000000000) { prazo.tv_nsec -= 1000000000; prazo.tv_sec++; }
    for (;;) {
      uint64_t maisAdiantado = 0;
      int ativos = 0, r;
      PxConexao *leitor;
      for (leitor = f->clientes; leitor; leitor = leitor->proxima)
        if (leitor->proteger) {
          ativos++;
          if (leitor->pos > maisAdiantado) maisAdiantado = leitor->pos;
        }
      if (!ativos || maisAdiantado >= limite || f->encerrado) break;
      // Destravar permite ao leitor ativo consumir o comeco de um segmento
      // maior que o ring. Uma sonda parada nao prende o fluxo indefinidamente.
      r = pthread_cond_timedwait(&f->chegou, &f->trava, &prazo);
      if (r == ETIMEDOUT) {
        for (leitor = f->clientes; leitor; leitor = leitor->proxima)
          if (leitor->pos < limite) leitor->proteger = 0;
        break;
      }
    }
    if (f->encerrado) { pthread_mutex_unlock(&f->trava); return 0; }
    off = (size_t)(f->fim % PX_BUFFER);
    primeira = guardar < PX_BUFFER - off ? guardar : PX_BUFFER - off;
    memcpy(f->buffer + off, p, primeira);
    memcpy(f->buffer, p + primeira, guardar - primeira);
    f->fim += guardar;
    if (f->fim - f->inicio > PX_BUFFER) f->inicio = f->fim - PX_BUFFER;
    pthread_cond_broadcast(&f->chegou);
    pthread_mutex_unlock(&f->trava);
    p += guardar; n -= guardar;
  }
  return 1;
}

// --- ingestao VOD (#1087) ------------------------------------------------------
// Texto/binario de playlist ou chave com os cabecalhos do addon, como
// pxPlaylist. `fin` recebe o endereco final quando da para descobrir.
static char *pxBaixar(const char *url, const char *cabs, long maxB, long *np,
                      int *stp, volatile int *cancelar, char *fin, size_t nf) {
  long n = 0;
  char *b;
  if (fin) fin[0] = 0;
  if (cabs && *cabs) {
    char copia[512];
    const char *v[8];
    RedeMedida md;
    RedeControle ctl;
    memset(&md, 0, sizeof md);
    ctl.max_bytes = maxB; ctl.cancelado = cancelar;
    snprintf(copia, sizeof copia, "%s", cabs);
    b = rede_baixar_bin_medido_controle(url, 15, pxVetor(copia, v), &ctl, &n, &md);
    if (stp) *stp = md.status;
    if (b && (md.status < 200 || md.status >= 300)) { free(b); b = NULL; }
  } else {
    int er = 0, st = 0;
    b = rede_baixar_trecho_st(url, 15, 0, maxB - 1, &n, &st, &er, fin, fin ? nf : 0);
    if (stp) *stp = st;
  }
  if (np) *np = n;
  return b;
}

// Playlist de texto com a base de segmentos resolvida: segue redirect com um
// pedido de 64 bytes quando ha cabecalhos de addon (o download medido nao
// devolve o endereco final).
static char *pxBaixarTexto(const char *url, const char *cabs, char *fin, size_t nf,
                           volatile int *cancelar) {
  long n = 0;
  char *b = pxBaixar(url, cabs, 2L << 20, &n, NULL, cancelar, fin, nf);
  if (!b) { fin[0] = 0; return NULL; }
  if (cabs && *cabs) {
    char copia[512];
    const char *v[8];
    snprintf(copia, sizeof copia, "%s", cabs);
    if (!rede_url_final_cab(url, 8, pxVetor(copia, v), fin, nf, NULL)) fin[0] = 0;
  }
  if (n >= 2L << 20) { free(b); return NULL; }
  b[n] = 0;
  return b;
}

// Carrega a playlist do video e a do audio separado (quando o master declara
// EXT-X-MEDIA). As duas precisam ter ENDLIST; sem ela o audio vai embutido e
// va->n fica 0.
static int pxVodCarregar(const char *url0, const char *cabs, PxVod *v, PxVod *va,
                         volatile int *cancelar) {
  char atual[NV_MEDIA_URL_MAX], audPend[1024], fin[NV_MEDIA_URL_MAX];
  int volta, ok = 0;
  memset(v, 0, sizeof *v); memset(va, 0, sizeof *va);
  audPend[0] = 0;
  snprintf(atual, sizeof atual, "%s", url0);
  for (volta = 0; volta < 3 && !ok; volta++) {
    char *b = pxBaixarTexto(atual, cabs, fin, sizeof fin, cancelar);
    const char *base;
    if (!b) return 0;
    base = fin[0] ? fin : atual;
    if (strstr(b, "#EXT-X-STREAM-INF")) {
      char varUri[1024], audUri[1024];
      int mestre = pxMestreEscolher(b, base, varUri, sizeof varUri, audUri, sizeof audUri);
      free(b);
      if (!mestre) return 0;
      if (audUri[0]) snprintf(audPend, sizeof audPend, "%s", audUri);
      snprintf(atual, sizeof atual, "%s", varUri);
      continue;
    }
    ok = pxVodLer(b, base, v);
    free(b);
  }
  if (!ok) return 0;
  if (audPend[0]) {
    char *b = pxBaixarTexto(audPend, cabs, fin, sizeof fin, cancelar);
    if (b) {
      if (!pxVodLer(b, fin[0] ? fin : audPend, va)) memset(va, 0, sizeof *va);
      free(b);
    }
  }
  return 1;
}

// Estado do mux: as PMTs dos dois lados e os contadores das tabelas sinteticas.
typedef struct {
  int ativo, pronto;
  PxPmt vp, ap;
  unsigned char vPmtPac[188];
  int contPat, contPmt;
  int videoPmtPid, audioPmtPid;
} PxMux;

// Entrega pacote a pacote, sem os PAT/PMT originais do video; devolve 0 se o
// leitor morreu.
static int pxEntregarSemTabelas(PxConexao *c, unsigned char *b, long n, int pmtPid) {
  long i;
  for (i = 0; i + 188 <= n; i += 188) {
    if (b[i] != 0x47) break;
    if (pxTabelaOriginal(pxPid(b + i), pmtPid)) continue;
    if (!pxEntregar(c, b + i, 188)) return 0;
  }
  return 1;
}

static int pxMuxTabelas(PxConexao *c, PxMux *m) {
  unsigned char pac[188];
  pxPatSintetico(pac, m->contPat++);
  if (!pxEntregar(c, pac, 188)) return 0;
  pxPmtSintetico(pac, m->contPmt++, &m->vp, &m->ap, m->vPmtPac, m->ap.n > 0);
  return pxEntregar(c, pac, 188);
}

// VOD inteiro: segmentos em ordem a partir do ponto pedido, AES no proxy e o
// audio separado intercalado segmento a segmento. O fim da playlist e o fim do
// fluxo — o uMS ve endOfStream como num arquivo.
static void pxVodFluxo(PxConexao *c, const char *urlLista, const char *cabs) {
  PxVod v, va;
  PxMux mux;
  Aes128 aesV, aesA;
  int temAesV = 0, temAesA = 0;
  int ini = 0, ia, i;
  double acc = 0, aacc;
  long segs = 0, bytes = 0;
  unsigned char *pendAb = NULL;
  long pendNa = 0, pendIa0 = 0;
  time_t t0 = time(NULL);
  memset(&mux, 0, sizeof mux);
  if (!pxVodCarregar(urlLista, cabs, &v, &va, &c->cancelar)) {
    printf("[proxy-ts] VOD: playlist ilegivel ou sem ENDLIST: fim\n");
    fflush(stdout);
    return;
  }
  if (v.fmp4) {
    printf("[proxy-ts] VOD em fMP4 (EXT-X-MAP): o proxy nao converte, fim\n");
    fflush(stdout);
    goto sair;
  }
  // O ponto de entrada: o segmento que cobre o instante pedido; o relogio do
  // filme para o app e o comeco DESSE segmento (o seek cai na borda anterior).
  { double alvo = c->fluxo ? c->fluxo->vodSeek : 0;
    if (alvo > 0)
      while (ini < v.n - 1 && acc + (v.dur[ini] > 0 ? v.dur[ini] : 6) <= alvo) {
        acc += v.dur[ini] > 0 ? v.dur[ini] : 6;
        ini++;
      } }
  pthread_mutex_lock(&trava);
  vodDeslG = acc; vodDurG = v.total > 0 ? v.total : -1; vodOnG = 1;
  pthread_mutex_unlock(&trava);
  if (v.cifrado) {
    long nk = 0;
    unsigned char *kb = (unsigned char *)pxBaixar(v.keyUri, cabs, 4096, &nk, NULL, &c->cancelar, NULL, 0);
    if (!kb || nk < 16) {
      printf("[proxy-ts] VOD: chave AES ilegivel: fim\n");
      fflush(stdout);
      free(kb);
      goto sair;
    }
    aes128_iniciar(&aesV, kb);
    free(kb);
    temAesV = 1;
  }
  if (va.n && va.cifrado) {
    long nk = 0;
    unsigned char *kb = (unsigned char *)pxBaixar(va.keyUri, cabs, 4096, &nk, NULL, &c->cancelar, NULL, 0);
    if (!kb || nk < 16) {
      printf("[proxy-ts] VOD: chave AES do audio ilegivel: video sem audio separado\n");
      fflush(stdout);
      free(kb);
      pxVodLiberar(&va);
    } else {
      aes128_iniciar(&aesA, kb);
      free(kb);
      temAesA = 1;
    }
  }
  // Alinha o audio no mesmo instante do video (as timelines sao as mesmas).
  ia = 0; aacc = 0;
  if (va.n)
    while (ia < va.n - 1 && aacc + (va.dur[ia] > 0 ? va.dur[ia] : 6) <= acc) {
      aacc += va.dur[ia] > 0 ? va.dur[ia] : 6;
      ia++;
    }
  // O PRIMEIRO segmento de audio vem antes do loop: a PMT sintetica do mux ja
  // precisa listar o audio na entrega do primeiro segmento de video — um PMT
  // sem ele faria o demux ignorar o audio para sempre.
  if (va.n && ia < va.n) {
    pendAb = (unsigned char *)pxBaixar(va.uri[ia], cabs, PX_SEG_TETO, &pendNa, NULL, &c->cancelar, NULL, 0);
    if (!pendAb || pendNa < 188) {
      printf("[proxy-ts] VOD audio %d sem dados: segue sem audio separado\n", ia);
      fflush(stdout);
      free(pendAb); pendAb = NULL;
      pxVodLiberar(&va);
    } else {
      if (temAesA) aes128_dec_cbc(&aesA, pendAb, (size_t)(pendNa / 16 * 16), va.temIv ? va.iv : NULL, va.seq0 + ia);
      if ((pendIa0 = pxInicio(pendAb, pendNa)) < 0) {
        free(pendAb); pendAb = NULL;
        pxVodLiberar(&va);
      } else {
        PxTabelas ta;
        unsigned char copia[188];
        memset(&ta, 0, sizeof ta);
        pxColher(pendAb + pendIa0, pendNa - pendIa0, &ta);
        if (ta.temPmt && pxPmtScan(pendAb + pendIa0, pendNa - pendIa0, ta.pmtPid, &mux.ap, copia)) {
          mux.ativo = 1; mux.audioPmtPid = ta.pmtPid;
        }
        if (!mux.ativo) {
          printf("[proxy-ts] VOD: PMT do audio ilegivel: segue sem audio separado\n");
          fflush(stdout);
          free(pendAb); pendAb = NULL;
          pxVodLiberar(&va);
        }
      }
    }
  }
  printf("[proxy-ts] VOD: %d segmentos (%ld s), comecando no %d (%.1f s)%s%s\n",
         v.n, (long)v.total, ini, acc, va.n ? ", com audio separado" : "",
         temAesV ? ", AES-128" : "");
  fflush(stdout);
  for (i = ini; i < v.n && pxViva(c); i++) {
    long n = 0, inits;
    int st = 0;
    unsigned char *b = (unsigned char *)pxBaixar(v.uri[i], cabs, PX_SEG_TETO, &n, &st, &c->cancelar, NULL, 0);
    double fimVideo;
    if (!pxViva(c)) { free(b); break; }
    if (!b || n < 188) {
      printf("[proxy-ts] VOD segmento %d sem dados (HTTP %d): pulado\n", i, st);
      fflush(stdout);
      free(b);
      continue;
    }
    if (temAesV) aes128_dec_cbc(&aesV, b, (size_t)(n / 16 * 16), v.temIv ? v.iv : NULL, v.seq0 + i);
    if ((inits = pxInicio(b, n)) < 0) {
      printf("[proxy-ts] VOD segmento %d sem TS depois da decifracao: pulado\n", i);
      fflush(stdout);
      free(b);
      continue;
    }
    // A PMT do video, uma vez: base da PMT sintetica do mux.
    if (va.n && !mux.pronto) {
      PxTabelas tv;
      memset(&tv, 0, sizeof tv);
      pxColher(b + inits, n - inits, &tv);
      if (tv.temPmt && pxPmtScan(b + inits, n - inits, tv.pmtPid, &mux.vp, mux.vPmtPac)) {
        mux.videoPmtPid = tv.pmtPid;
        mux.pronto = 1;
      }
    }
    pxInicioSegmento(c->fluxo);
    if (va.n && mux.pronto && mux.ativo) {
      // Entrega muxada: tabelas sinteticas, video sem PAT/PMT originais e os
      // segmentos de audio que cobrem o mesmo intervalo, remapeados.
      if (!pxMuxTabelas(c, &mux)) { free(b); goto fimvod; }
      if (!pxEntregarSemTabelas(c, b + inits, n - inits, mux.videoPmtPid)) { free(b); goto fimvod; }
    } else {
      PxTabelas tab;
      memset(&tab, 0, sizeof tab);
      pxColher(b + inits, n - inits, &tab);
      pthread_mutex_lock(&c->fluxo->trava);
      c->fluxo->tabelas = tab;
      pthread_mutex_unlock(&c->fluxo->trava);
      if (pxPid(b + inits) != 0 && tab.temPat && tab.temPmt) {
        if (!pxEntregar(c, tab.pat, 188) || !pxEntregar(c, tab.pmt, 188)) { free(b); goto fimvod; }
      }
      if (!pxEntregar(c, b + inits, (size_t)((n - inits) / 188 * 188))) { free(b); goto fimvod; }
    }
    segs++; bytes += n - inits;
    fimVideo = acc + (v.dur[i] > 0 ? v.dur[i] : 6);
    free(b);
    // O audio que cobre o intervalo deste segmento de video. O primeiro vem
    // do pre-busca; os seguintes sao baixados na hora.
    while (va.n && mux.pronto && mux.ativo && ia < va.n && aacc < fimVideo && pxViva(c)) {
      long na = 0, ia0;
      unsigned char *ab;
      double dura = va.dur[ia] > 0 ? va.dur[ia] : 6;
      if (pendAb) {
        ab = pendAb; na = pendNa; ia0 = pendIa0;
        pendAb = NULL;
      } else {
        ab = (unsigned char *)pxBaixar(va.uri[ia], cabs, PX_SEG_TETO, &na, NULL, &c->cancelar, NULL, 0);
        if (!ab || na < 188) {
          printf("[proxy-ts] VOD audio %d sem dados: sem audio daqui em diante\n", ia);
          fflush(stdout);
          free(ab);
          pxVodLiberar(&va);
          break;
        }
        if (temAesA) aes128_dec_cbc(&aesA, ab, (size_t)(na / 16 * 16), va.temIv ? va.iv : NULL, va.seq0 + ia);
        if ((ia0 = pxInicio(ab, na)) < 0) {
          free(ab);
          pxVodLiberar(&va);
          break;
        }
      }
      pxAudioRemap(ab + ia0, na - ia0, &mux.ap, mux.audioPmtPid);
      if (!pxEntregar(c, ab + ia0, (size_t)((na - ia0) / 188 * 188))) { free(ab); goto fimvod; }
      free(ab);
      aacc += dura;
      ia++;
    }
    acc = fimVideo;
    if (segs <= 3 || segs % 30 == 0) {
      printf("[proxy-ts] VOD segmento %d/%d: %ld KB\n", i + 1, v.n, (n - inits) / 1024);
      fflush(stdout);
    }
  }
fimvod:
  printf("[proxy-ts] sessao %u VOD encerrada: %ld segmento(s), %ld KB em %ld s\n",
         c->sessao, segs, bytes / 1024, (long)(time(NULL) - t0));
  fflush(stdout);
sair:
  free(pendAb);
  pxVodLiberar(&v);
  pxVodLiberar(&va);
}

static void pxHls(PxConexao *c, const char *urlLista, const char *cabs) {
  PxLista *lp = malloc(sizeof *lp);
  PxTabelas tab;
  char base[NV_MEDIA_URL_MAX];
  long ultimo = -1, segs = 0, bytes = 0;
  int falhas = 0, avisouDisco = 0;
  time_t desdeNovo = time(NULL), t0 = time(NULL);
  int primeira = 1;
  memset(&tab, 0, sizeof tab);
  if (!lp) return;
#define l (*lp)
  while (pxViva(c)) {
    int i, novos = 0;
    if (!pxPlaylist(urlLista, cabs, &l, base, sizeof base)) {
      if (++falhas >= PX_FALHAS_MAX) { printf("[proxy-ts] playlist falhou %d vezes: fim\n", falhas); break; }
      pxDormir(c, 1000);
      continue;
    }
    falhas = 0;
    // VOD (#1087): playlist fechada na primeira leitura vai pela ingestao de
    // VOD — do comeco (ou do ponto pedido), inteira, com AES e audio separado.
    if (primeira && l.fim) {
      primeira = 0;
      pxVodFluxo(c, urlLista, cabs);
      goto fim;
    }
    primeira = 0;
    if (l.cifrado || l.fmp4) {
      printf("[proxy-ts] HLS %s: o proxy nao converte, fim (o app tenta a fonte direto)\n",
             l.cifrado ? "cifrado (EXT-X-KEY)" : "fMP4 (EXT-X-MAP)");
      fflush(stdout);
      break;
    }
    // A PRIMEIRA LEITURA comeca perto da ponta; playlist que voltou atras
    // (painel reiniciou o canal) recomeca da ponta tambem.
    if (ultimo < 0 || l.seq0 + l.n - 1 < ultimo) {
      long ini = l.seq0 + (l.n > PX_PONTA ? l.n - PX_PONTA : 0);
      if (ultimo >= 0) printf("[proxy-ts] a playlist voltou (seq %ld < %ld): recomecando da ponta\n",
                              l.seq0 + l.n - 1, ultimo);
      else printf("[proxy-ts] HLS: %d segmento(s), alvo %d s, comecando no %ld\n", l.n, l.alvo,
                  ini - l.seq0);
      fflush(stdout);
      ultimo = ini - 1;
    }
    for (i = 0; i < l.n && pxViva(c); i++) {
      long seq = l.seq0 + i, n = 0, ini;
      RedeMedida md;
      RedeControle ctl;
      unsigned char *b;
      if (seq <= ultimo) continue;
      memset(&md, 0, sizeof md);
      ctl.max_bytes = PX_SEG_TETO;
      ctl.cancelado = &c->cancelar;
      pthread_mutex_lock(&trava); cancelarEmCurso = &c->cancelar; pthread_mutex_unlock(&trava);
      { char copia[512];
        const char *v[8];
        snprintf(copia, sizeof copia, "%s", cabs ? cabs : "");
        b = (unsigned char *)rede_baixar_bin_medido_controle(l.uri[i], 15, pxVetor(copia, v), &ctl,
                                                             &n, &md); }
      pthread_mutex_lock(&trava); if (cancelarEmCurso == &c->cancelar) cancelarEmCurso = NULL; pthread_mutex_unlock(&trava);
      if (!pxViva(c)) { free(b); break; }
      ultimo = seq;
      if (!b || n < 188 || (ini = pxInicio(b, n)) < 0) {
        printf("[proxy-ts] segmento %ld sem TS (HTTP %d, %ld B): pulado\n", seq, md.status, n);
        fflush(stdout);
        free(b);
        continue;
      }
      // PAT/PMT ANTES DO PRIMEIRO PACOTE do segmento (o "203 AV Type Not
      // Founded" do segmento unico na C9): se o segmento nao abre com o PAT,
      // repoe o ultimo PAT/PMT visto antes dele.
      pxColher(b + ini, n - ini, &tab);
      pthread_mutex_lock(&c->fluxo->trava);
      c->fluxo->tabelas = tab;
      pthread_mutex_unlock(&c->fluxo->trava);
      pxInicioSegmento(c->fluxo);
      // TIMESHIFT: o mesmo que vai para o buffer vai para o disco, com PAT/PMT
      // na frente de cada segmento (um leitor pode comecar em qualquer um).
      if (c->fluxo->disco) {
        int64_t ag = pxAgoraMs();
        int tabs = tab.temPat && tab.temPmt;
        if (tabs) {
          tsd_gravar(c->fluxo->disco, tab.pat, 188, 1, ag);
          tsd_gravar(c->fluxo->disco, tab.pmt, 188, 0, ag);
        }
        if (!tsd_gravar(c->fluxo->disco, b + ini, (size_t)((n - ini) / 188 * 188), !tabs, ag) &&
            c->fluxo->disco->erro && !avisouDisco) {
          avisouDisco = 1;
          printf("[proxy-ts] timeshift: gravacao desligada (%s)\n", strerror(c->fluxo->disco->erro));
          fflush(stdout);
        }
      }
      if (pxPid(b + ini) != 0 && tab.temPat && tab.temPmt) {
        if (!pxEntregar(c, tab.pat, 188) || !pxEntregar(c, tab.pmt, 188)) { free(b); goto fim; }
      }
      if (!pxEntregar(c, b + ini, (size_t)((n - ini) / 188 * 188))) { free(b); goto fim; }
      segs++; bytes += n - ini; novos++;
      if (segs <= 3 || segs % 30 == 0) {
        printf("[proxy-ts] segmento %ld: %ld KB em %lu ms (%s)\n", segs, (n - ini) / 1024, md.ms,
               pxPid(b + ini) == 0 ? "abre com PAT" : tab.temPat ? "PAT/PMT reposto" : "sem PAT");
        fflush(stdout);
      }
      free(b);
      desdeNovo = time(NULL);
    }
    if (l.fim) { printf("[proxy-ts] playlist com ENDLIST: fim\n"); break; }
    if (!novos && time(NULL) - desdeNovo > PX_SEM_NOVO_S) {
      printf("[proxy-ts] %d s sem segmento novo: fim\n", PX_SEM_NOVO_S);
      break;
    }
    // REFRESH: metade do alvo quando nada veio (o segmento seguinte esta para
    // sair), o alvo inteiro depois de entregar.
    pxDormir(c, (novos ? l.alvo * 1000 : l.alvo * 500));
  }
fim:
#undef l
  free(lp);
  printf("[proxy-ts] sessao %u encerrada: %ld segmento(s), %ld KB em %ld s\n", c->sessao, segs,
         bytes / 1024, (long)(time(NULL) - t0));
  fflush(stdout);
}

// TS CONTINUO RETRANSMITIDO (#302). O painel Xtream costuma fechar a conexao
// a cada ~30 s; antes o proxy mandava o player direto a fonte (302) e cada
// queda virava fim de stream visivel — pausa, aviso de reconexao e, em parte
// dos aparelhos, dessincronia de audio/video na reabertura. Aqui a conexao e
// refeita DENTRO do proxy: o player recebe um fluxo continuo so, e a janela
// sem bytes da reconexao (uma lerpa de TCP/TLS) cabe no ring de 16 MiB — para
// live basta, porque o fluxo nao tem posicao a perder. Desiste de vez depois
// de PX_SEM_NOVO_S sem byte nenhum (fonte morta): o fluxo encerra, o player
// ve o fim e o watchdog de canal decide como antes.
typedef struct {
  PxConexao *c;
  long long bytes;          // entregues nesta conexao
  unsigned char resto[188]; // cauda nao alinhada do pedaco anterior
  size_t nResto;
} PxTsCtx;

// O fluxo entregue ao player fica alinhado a pacote inteiro mesmo quando o
// servidor fecha no meio de um: a cauda parcial de cada pedaco e costurada no
// seguinte, e o resto de menos de 188 bytes de uma conexao que acabou e
// descartado — a proxima comeca de um fluxo novo, alinhado por natureza.
static int pxTsCb(const char *dados, size_t n, void *u) {
  PxTsCtx *x = u;
  if (!pxViva(x->c) || __atomic_load_n(&x->c->cancelar, __ATOMIC_ACQUIRE)) return 0;
  while (n) {
    if (x->nResto) {
      // Fecha o pacote que ficou pela metade antes de entregar direto.
      size_t faltam = 188 - x->nResto, usar = n < faltam ? n : faltam;
      memcpy(x->resto + x->nResto, dados, usar);
      x->nResto += usar; dados += usar; n -= usar;
      if (x->nResto < 188) return 1;
      if (!pxEntregar(x->c, x->resto, 188)) return 0;
      x->bytes += 188;
      x->nResto = 0;
      continue;
    }
    {
      size_t enviar = n / 188 * 188;
      if (enviar) {
        if (!pxEntregar(x->c, dados, enviar)) return 0;
        x->bytes += (long long)enviar;
        dados += enviar; n -= enviar;
      }
      if (n) {   // cauda parcial espera o proximo pedaco
        memcpy(x->resto, dados, n);
        x->nResto = n;
        n = 0;
      }
    }
  }
  return 1;
}

static void pxTs(PxConexao *c, const char *url, const char *cabs) {
  time_t t0 = time(NULL), desdeBytes = time(NULL);
  long long total = 0;
  int conexoes = 0, quedas = 0;
  while (pxViva(c)) {
    PxTsCtx x = { 0 };
    x.c = c;
    int st = 0, ok;
    long long bytes = 0;
    char copia[512], resolvida[4096];
    const char *v[8], *alvo = url;
    const char *const *cabv;
    snprintf(copia, sizeof copia, "%s", cabs ? cabs : "");
    cabv = pxVetor(copia, v);
    // Re-resolve redirects on every reconnect; CDN URLs from the probe can expire.
    // Keep the original URL on failure instead of truncating a long source URL.
    if (rede_url_final_cab(url, 8, cabv, resolvida, sizeof resolvida, NULL)) alvo = resolvida;
    conexoes++;
    // Prazo total generoso: uma conexao sadia nao deve morrer de temporizador
    // a cada minuto; a queda real do painel chega por EOF/erro muito antes, e
    // o silencio de conexao morta e coberto pelo keepalive (15/5 s em rede.c).
    ok = rede_baixar_fluxo(alvo, 8 * 3600, cabv, pxTsCb, &x, 0, &st, &bytes);
    if (!pxViva(c)) break;
    total += bytes;
    if (bytes > 0) {
      desdeBytes = time(NULL);
      quedas++;
      if (quedas <= 3 || quedas % 20 == 0) {
        printf("[proxy-ts] sessao %u: TS cortado com %lld KB nesta conexao (HTTP %d): reabrindo\n",
               c->sessao, bytes / 1024, st);
        fflush(stdout);
      }
      pxDormir(c, 200);
      continue;
    }
    // NADA veio: fonte recusando ou rede fora. Algumas tentativas rapidas e
    // depois uma por segundo; passando de PX_SEM_NOVO_S sem byte, encerra.
    if (time(NULL) - desdeBytes > PX_SEM_NOVO_S) {
      printf("[proxy-ts] sessao %u: %d s sem byte da fonte TS (HTTP %d): fim\n",
             c->sessao, PX_SEM_NOVO_S, st);
      fflush(stdout);
      break;
    }
    (void)ok;
    pxDormir(c, 1000);
  }
  printf("[proxy-ts] sessao %u TS encerrada: %d conexao(oes), %lld KB em %ld s\n",
         c->sessao, conexoes, total / 1024, (long)(time(NULL) - t0));
  fflush(stdout);
}

static void *pxProduzir(void *u) {
  PxFluxo *f = u;
  if (f->tsContinuo) pxTs(&f->produtor, f->lista, f->cabs);
  else pxHls(&f->produtor, f->lista, f->cabs);
  pthread_mutex_lock(&f->trava);
  f->encerrado = 1; pthread_cond_broadcast(&f->chegou);
  pthread_mutex_unlock(&f->trava);
  pxFluxoSoltar(f);
  return NULL;
}

static PxFluxo *pxFluxoPegar(PxConexao *c, const char *lista, const char *cabs, int tsContinuo) {
  PxFluxo *f;
  pthread_t t;
  pthread_mutex_lock(&trava);
  if (!pxViva(c)) { pthread_mutex_unlock(&trava); return NULL; }
  f = fluxoAtual;
  if (f) {
    int encerrado;
    pthread_mutex_lock(&f->trava); encerrado = f->encerrado; pthread_mutex_unlock(&f->trava);
    if (encerrado) { pxFluxoParar(); f = NULL; }
  }
  if (!f && lista) {
    f = calloc(1, sizeof *f);
    if (f) f->buffer = malloc(PX_BUFFER);
    if (!f || !f->buffer) { if (f) free(f); pthread_mutex_unlock(&trava); return NULL; }
    if (pthread_mutex_init(&f->trava, NULL) != 0) {
      free(f->buffer); free(f); pthread_mutex_unlock(&trava); return NULL;
    }
    if (pthread_cond_init(&f->chegou, NULL) != 0) {
      pthread_mutex_destroy(&f->trava); free(f->buffer); free(f);
      pthread_mutex_unlock(&trava); return NULL;
    }
    f->refs = 2; // sessao e produtor
    f->produtor.s = -1; f->produtor.sessao = c->sessao; f->produtor.fluxo = f;
    f->vodSeek = vodSeekPendente;
    snprintf(f->lista, sizeof f->lista, "%s", lista);
    snprintf(f->cabs, sizeof f->cabs, "%s", cabs ? cabs : "");
    f->tsContinuo = tsContinuo;
    // Timeshift em disco continua so na ingestao HLS: os pedacos do TS
    // continuo nao chegam alinhados a pacote nem a segmento, e o leitor do
    // disco espera PAT/PMT na frente de cada trecho gravado.
    if (tsDir[0] && !tsContinuo) {
      f->disco = tsd_abrir(tsDir, 0);
      if (f->disco) printf("[proxy-ts] timeshift: gravando ate %llu MB no disco\n",
                           (unsigned long long)(f->disco->ix.teto >> 20));
      else printf("[proxy-ts] timeshift: pasta sem escrita ou sem espaco; so ao vivo\n");
      fflush(stdout);
    }
    fluxoAtual = f;
    if (pthread_create(&t, NULL, pxProduzir, f) != 0) {
      fluxoAtual = NULL; pxFluxoDestruir(f); pthread_mutex_unlock(&trava); return NULL;
    }
    pthread_detach(t);
  }
  if (f) {
    f->refs++;
    pthread_mutex_lock(&f->trava);
    f->leitores++; f->semLeitorDesde = 0;
    if (f->tsContinuo) {
      // TS continuo nao tem fronteira de segmento: um leitor novo entra
      // perto da ponta viva (o decoder ressincroniza no proximo 0x47 e nas
      // tabelas, que o fluxo repete o tempo todo), nao no buffer inteiro
      // atrasado.
      uint64_t atras = 512 * 1024 / 188 * 188;
      c->pos = f->fim - f->inicio > atras ? f->fim - atras : f->inicio;
    } else
      c->pos = c->atrasS < 0 ? pxCursorRecente(f) : pxCursorInicio(f);
    c->proteger = c->atrasS <= 0;   // leitor do disco nao segura o produtor
    c->proxima = f->clientes; f->clientes = c;
    pthread_mutex_unlock(&f->trava);
  }
  pthread_mutex_unlock(&trava);
  return f;
}

static uint64_t pxCursorInicio(const PxFluxo *f) {
  uint64_t ini = f->fim;
  unsigned n = f->nSegmentos < 64 ? f->nSegmentos : 64;
  for (unsigned i = 0; i < n; i++)
    if (f->segmentos[i] >= f->inicio && f->segmentos[i] < ini) ini = f->segmentos[i];
  // Um segmento pode exceder o buffer. Ainda ha TS alinhado disponivel;
  // o leitor repoe PAT/PMT e o decoder reencontra o proximo quadro chave.
  return ini == f->fim ? f->inicio : ini;
}

static void pxServirFluxo(PxConexao *c) {
  const char cab[] = "HTTP/1.1 200 OK\r\nContent-Type: video/mp2t\r\n"
    "Cache-Control: no-cache\r\nConnection: close\r\n\r\n";
  PxFluxo *f = c->fluxo;
  unsigned char *b = malloc(PX_BLOCO);
  uint64_t pos;
  int reporTabelas = 1;
  if (c->s < 0) { free(b); return; }
  if (!b || !pxEnviar(c->s, cab, sizeof cab - 1)) { free(b); return; }
  pthread_mutex_lock(&f->trava); pos = c->pos; pthread_mutex_unlock(&f->trava);
  while (pxViva(c)) {
    size_t n, off, primeira;
    PxTabelas tab = {0};
    pthread_mutex_lock(&f->trava);
    if (pos >= f->fim && !f->encerrado) {
      struct timespec ts;
      clock_gettime(CLOCK_REALTIME, &ts); ts.tv_sec++;
      pthread_cond_timedwait(&f->chegou, &f->trava, &ts);
    }
    if (pos < f->inicio) { pos = pxCursorInicio(f); reporTabelas = 1; }
    if (pos >= f->fim) {
      int fim = f->encerrado;
      unsigned char byte;
      ssize_t r;
      pthread_mutex_unlock(&f->trava);
      if (fim) break;
      // Detecta a sonda fechada mesmo sem segmento novo, sem conservar um
      // leitor fantasma e a ingestao apos o uMS sair.
      r = recv(c->s, &byte, 1, MSG_PEEK | MSG_DONTWAIT);
      if (r == 0 || (r < 0 && errno != EINTR && errno != EAGAIN && errno != EWOULDBLOCK)) break;
      continue;
    }
    n = f->fim - pos > PX_BLOCO ? PX_BLOCO : (size_t)(f->fim - pos);
    off = (size_t)(pos % PX_BUFFER);
    primeira = n < PX_BUFFER - off ? n : PX_BUFFER - off;
    memcpy(b, f->buffer + off, primeira);
    memcpy(b + primeira, f->buffer, n - primeira);
    if (reporTabelas) { tab = f->tabelas; reporTabelas = 0; }
    pos += n;
    pthread_mutex_unlock(&f->trava);
    if (tab.temPat && tab.temPmt &&
        (!pxEnviar(c->s, tab.pat, 188) || !pxEnviar(c->s, tab.pmt, 188))) break;
    if (!pxEnviar(c->s, b, n)) break;
    pthread_mutex_lock(&f->trava);
    c->pos = pos; c->proteger = 1;
    pthread_cond_broadcast(&f->chegou);
    pthread_mutex_unlock(&f->trava);
  }
  free(b);
}

// LEITOR ATRASADO (?atras=N): tudo vem do disco, do comeco do segmento que
// cobre "N segundos atras" ate alcancar a ponta, e ai segue a gravacao. O
// player consome em tempo real, entao o atraso se mantem sozinho.
static void pxServirDisco(PxConexao *c) {
  const char cab[] = "HTTP/1.1 200 OK\r\nContent-Type: video/mp2t\r\n"
    "Cache-Control: no-cache\r\nConnection: close\r\n\r\n";
  PxFluxo *f = c->fluxo;
  TsDisco *d = f->disco;
  TsLeitor l = { -1, 0 };
  unsigned char *b = malloc(PX_BLOCO);
  uint64_t pos = tsd_pos_atras(d, (int64_t)c->atrasS * 1000, pxAgoraMs());
  if (!b || !pxEnviar(c->s, cab, sizeof cab - 1)) { free(b); return; }
  while (pxViva(c)) {
    int pulou = 0, fim;
    long n = tsd_ler(d, &l, &pos, b, PX_BLOCO, &pulou);
    if (n < 0) break;
    if (n > 0) { if (!pxEnviar(c->s, b, (size_t)n)) break; continue; }
    // Na ponta: espera o produtor, e nota o player que fechou.
    pthread_mutex_lock(&f->trava);
    fim = f->encerrado;
    if (!fim) {
      struct timespec ts;
      clock_gettime(CLOCK_REALTIME, &ts); ts.tv_sec++;
      pthread_cond_timedwait(&f->chegou, &f->trava, &ts);
    }
    pthread_mutex_unlock(&f->trava);
    if (fim || d->erro) break;
    { unsigned char byte;
      ssize_t r = recv(c->s, &byte, 1, MSG_PEEK | MSG_DONTWAIT);
      if (r == 0 || (r < 0 && errno != EINTR && errno != EAGAIN && errno != EWOULDBLOCK)) break; }
  }
  tsd_leitor_fechar(&l);
  free(b);
}

static uint64_t pxChaveNova(void) {
  uint64_t k = 0;
  int f = open("/dev/urandom", O_RDONLY);
  if (f >= 0) { if (read(f, &k, sizeof k) != (ssize_t)sizeof k) k = 0; close(f); }
  if (!k) {   // sem urandom: relogio + endereco, como em admin.c
    struct timeval tv;
    gettimeofday(&tv, NULL);
    k = (((uint64_t)tv.tv_sec << 20) ^ (uint64_t)tv.tv_usec ^ (uint64_t)(uintptr_t)&tv) * UINT64_C(6364136223846793005) | 1;
  }
  return k;
}

static void *pxAtender(void *u) {
  PxConexao *c = u;
  char req[4096], cabs[512];
  ssize_t r, tot = 0;
  unsigned s = 0;
  uint64_t k = 0;
  const char *q;
  // O PEDIDO: so a primeira linha interessa (GET /live.ts?s=N&k=CHAVE).
  while (tot < (ssize_t)sizeof req - 1) {
    r = recv(c->s, req + tot, sizeof req - 1 - (size_t)tot, 0);
    if (r <= 0) break;
    tot += r; req[tot] = 0;
    if (strstr(req, "\r\n\r\n") || strstr(req, "\n\n")) break;
  }
  req[tot > 0 ? tot : 0] = 0;
  q = strstr(req, "?s=");
  if (q) s = (unsigned)strtoul(q + 3, NULL, 10);
  { const char *fimLinha = strpbrk(req, "\r\n"), *a = strstr(req, "&atras="), *ch = strstr(req, "&k=");
    if (ch && (!fimLinha || ch < fimLinha)) k = strtoull(ch + 3, NULL, 16);
    if (a && (!fimLinha || a < fimLinha)) {
      long v = strtol(a + 7, NULL, 10);
      c->atrasS = v > 0 ? (v > 86400 ? 86400 : (int)v) : -1;   // 0 explicito = a ponta
    } }
  pthread_mutex_lock(&trava);
  if (s && s == atomic_load(&sessaoAtual) && k && k == chaveAtual) snprintf(c->fonte, sizeof c->fonte, "%s", fonteAtual);
  else c->fonte[0] = 0;
  snprintf(cabs, sizeof cabs, "%s", c->fonte[0] ? cabsAtual : "");
  pthread_mutex_unlock(&trava);
  c->sessao = s;
  if (!c->fonte[0] || strncmp(req, "GET ", 4)) {
    static const char nao[] = "HTTP/1.1 404 Not Found\r\nContent-Length: 0\r\nConnection: close\r\n\r\n";
    pxEnviar(c->s, nao, sizeof nao - 1);
    goto sair;
  }
  { const char *p = req, *range = "absent";
    while ((p = strchr(p, '\n')) != NULL) {
      p++;
      if (!strncasecmp(p, "Range:", 6)) {
        const char *v = p + 6;
        while (*v == ' ' || *v == '\t') v++;
        range = !strncmp(v, "bytes=0-", 8) ? "inicio" : "outro";
        break;
      }
    }
    // A URI e os demais cabecalhos podem conter credenciais. Somente a
    // categoria do Range ajuda a confirmar as sondas do uMS no aparelho.
    printf("[proxy-ts] sessao %u: GET (Range %s)\n", c->sessao, range);
    fflush(stdout); }
  // Uma conexao da mesma sessao usa a ingestao que ja esta em andamento.
  c->fluxo = pxFluxoPegar(c, NULL, NULL, 0);
  if (c->fluxo) {
    if (c->atrasS > 0 && c->fluxo->disco && tsd_janela_ms(c->fluxo->disco, pxAgoraMs()) > 0) {
      printf("[proxy-ts] sessao %u: GET do timeshift, %d s atras\n", c->sessao, c->atrasS);
      fflush(stdout); pxServirDisco(c); goto sair;
    }
    printf("[proxy-ts] sessao %u: GET compartilha a ingestao HLS\n", c->sessao);
    fflush(stdout); pxServirFluxo(c); goto sair;
  }
  // O QUE A FONTE E: um trecho do comeco decide entre TS continuo e playlist.
  { long n = 0;
    int st = 0, er = 0;
    char fin[NV_MEDIA_URL_MAX];
    char *b;
    fin[0] = 0;
    if (cabs[0]) {
      // Com os cabecalhos do addon (#283): sem eles o CDN recusa, e a sonda
      // concluiria "nao e playlist" e mandaria o uMS direto — que e o caminho
      // que nao toca. O endereco final sai de um pedido a parte, de 64 bytes.
      char copia[512];
      const char *v[8];
      RedeMedida md;
      RedeControle ctl;
      memset(&md, 0, sizeof md);
      ctl.max_bytes = 65536; ctl.cancelado = NULL;
      snprintf(copia, sizeof copia, "%s", cabs);
      b = rede_baixar_bin_medido_controle(c->fonte, 8, pxVetor(copia, v), &ctl, &n, &md);
      st = md.status;
      if (b && n >= 7 && !strncmp(b, "#EXTM3U", 7) && st >= 200 && st < 300) {
        snprintf(copia, sizeof copia, "%s", cabs);
        if (!rede_url_final_cab(c->fonte, 8, pxVetor(copia, v), fin, sizeof fin, NULL)) fin[0] = 0;
      }
    } else
      b = rede_baixar_trecho_st(c->fonte, 8, 0, 65535, &n, &st, &er, fin, sizeof fin);
    if (b && n >= 7 && !strncmp(b, "#EXTM3U", 7) && (!st || (st >= 200 && st < 300))) {
      free(b);
      c->fluxo = pxFluxoPegar(c, fin[0] ? fin : c->fonte, cabs, 0);
      if (c->fluxo) {
        printf("[proxy-ts] sessao %u: a fonte e playlist HLS; entregando TS continuo\n", c->sessao);
        fflush(stdout); pxServirFluxo(c);
      }
    } else {
      int ts = b && n > 376 && pxInicio((unsigned char *)b, n) >= 0;
      free(b);
      if (ts) {
        // TS CONTINUO (#302): retransmitido pelo proxy, que reabre a conexao
        // por dentro quando o painel corta (~30 s no Xtream) em vez de mandar
        // o player direto a fonte e deixar cada queda virar fim de stream.
        c->fluxo = pxFluxoPegar(c, c->fonte, cabs, 1);
        if (c->fluxo) {
          printf("[proxy-ts] sessao %u: a fonte e TS continuo; retransmitindo com reconexao interna\n",
                 c->sessao);
          fflush(stdout);
          pxServirFluxo(c);
          goto sair;
        }
        // Sem fluxo (memoria/fio): cai no 302 de sempre, o caminho anterior.
      }
      // QUALQUER OUTRA COISA (ou o fluxo TS nao subiu): o player vai direto
      // a fonte, como antes do proxy. O 302 nao custa nada ao caminho que
      // ja tocava.
      printf("[proxy-ts] sessao %u: a fonte %s (HTTP %d, %ld B): redirecionando o player\n",
             c->sessao, ts ? "nao subiu em fluxo" : "nao e playlist", st, n);
      atomic_store(&sessaoRedirecionada, c->sessao);
      fflush(stdout);
      static const char redirFmt[] = "HTTP/1.1 302 Found\r\nLocation: %s\r\nContent-Length: 0\r\n"
                                     "Connection: close\r\n\r\n";
      char cab[sizeof c->fonte + sizeof redirFmt];
      snprintf(cab, sizeof cab, redirFmt, c->fonte);
      pxEnviar(c->s, cab, strlen(cab));
    }
  }
sair:
  if (c->fluxo) {
    PxConexao **p;
    pthread_mutex_lock(&c->fluxo->trava);
    for (p = &c->fluxo->clientes; *p && *p != c; p = &(*p)->proxima) {}
    if (*p) *p = c->proxima;
    if (--c->fluxo->leitores == 0) c->fluxo->semLeitorDesde = time(NULL);
    pthread_cond_broadcast(&c->fluxo->chegou);
    pthread_mutex_unlock(&c->fluxo->trava);
    pxFluxoSoltar(c->fluxo);
  }
  close(c->s);
  free(c);
  return NULL;
}

static void *pxOuvir(void *u) {
  (void)u;
  for (;;) {
    int s = accept(sockOuvir, NULL, NULL);
    PxConexao *c;
    pthread_t t;
    if (s < 0) { if (errno == EINTR) continue; usleep(200 * 1000); continue; }
#ifdef SO_NOSIGPIPE
    { int um = 1; setsockopt(s, SOL_SOCKET, SO_NOSIGPIPE, &um, sizeof um); }
#endif
    { struct timeval tv = { 10, 0 };
      setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof tv);
      setsockopt(s, SOL_SOCKET, SO_SNDTIMEO, &tv, sizeof tv); }
    c = calloc(1, sizeof *c);
    if (!c) { close(s); continue; }
    c->s = s;
    if (pthread_create(&t, NULL, pxAtender, c) == 0) pthread_detach(t);
    else { close(s); free(c); }
  }
  return NULL;
}

static int pxSubir(void) {
  struct sockaddr_in a;
  socklen_t al = sizeof a;
  pthread_t t;
  int um = 1;
  if (sockOuvir >= 0) return 1;
  signal(SIGPIPE, SIG_IGN);
  sockOuvir = socket(AF_INET, SOCK_STREAM, 0);
  if (sockOuvir < 0) return 0;
  setsockopt(sockOuvir, SOL_SOCKET, SO_REUSEADDR, &um, sizeof um);
  memset(&a, 0, sizeof a);
  a.sin_family = AF_INET;
  a.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
  a.sin_port = 0;   // porta livre
  if (bind(sockOuvir, (struct sockaddr *)&a, sizeof a) < 0 || listen(sockOuvir, 8) < 0 ||
      getsockname(sockOuvir, (struct sockaddr *)&a, &al) < 0) {
    close(sockOuvir); sockOuvir = -1; return 0;
  }
  porta = ntohs(a.sin_port);
  if (pthread_create(&t, NULL, pxOuvir, NULL) != 0) { close(sockOuvir); sockOuvir = -1; return 0; }
  pthread_detach(t);
  printf("[proxy-ts] ouvindo em 127.0.0.1:%d\n", porta);
  fflush(stdout);
  return 1;
}

// Android: o player da TV ja toca HLS sozinho, e o proxy so entra para gravar a
// pausa da TV ao vivo. Desligada a pausa, ou sem pendrive onde gravar, a rota
// dos canais e a de sempre.
#ifdef NV_ANDROID
extern int ajustes_timeshift_local(void);
extern int p2pmotor_usb_volume(char *out, size_t n);
int proxyts_disponivel(void) {
  char vol[700];
  return ajustes_timeshift_local() && p2pmotor_usb_volume(vol, sizeof vol);
}
#else
int proxyts_disponivel(void) { return 1; }
#endif

void proxyts_definir_cabecalhos(const char *cabs) {
  pthread_mutex_lock(&trava);
  snprintf(cabsPendentes, sizeof cabsPendentes, "%s", cabs ? cabs : "");
  pthread_mutex_unlock(&trava);
}

int proxyts_redirecionou(void) {
  unsigned s = atomic_load(&sessaoAtual);
  return s && atomic_load(&sessaoRedirecionada) == s;
}

int proxyts_url_t(const char *fonte, double t, char *saida, size_t n) {
  unsigned s;
  uint64_t k;
  if (!fonte || !fonte[0] || !saida || n < 80) return 0;
  pthread_mutex_lock(&trava);
  if (!pxSubir()) { pthread_mutex_unlock(&trava); return 0; }
  if (cancelarEmCurso) __atomic_store_n(cancelarEmCurso, 1, __ATOMIC_RELEASE);
  pxFluxoParar();
  snprintf(fonteAtual, sizeof fonteAtual, "%s", fonte);
  snprintf(cabsAtual, sizeof cabsAtual, "%s", cabsPendentes);
  vodSeekPendente = t > 0 ? t : 0;
  vodOnG = 0; vodDeslG = 0; vodDurG = -1.0;
  s = atomic_fetch_add(&sessaoAtual, 1) + 1;
  k = chaveAtual = pxChaveNova();
  pthread_mutex_unlock(&trava);
  // O t= na URL local nao e lido pelo servidor (a ingestao nasce com a sessao);
  // ele torna cada ponto de entrada uma URL distinta para o pipeline do uMS.
  if (t > 0) snprintf(saida, n, "http://127.0.0.1:%d/live.ts?s=%u&k=%016llx&t=%u", porta, s, (unsigned long long)k, (unsigned)t);
  else snprintf(saida, n, "http://127.0.0.1:%d/live.ts?s=%u&k=%016llx", porta, s, (unsigned long long)k);
  return 1;
}

int proxyts_url(const char *fonte, char *saida, size_t n) {
  return proxyts_url_t(fonte, 0, saida, n);
}

// Seek no VOD (#1087): sessao nova da MESMA fonte comecando no segmento que
// cobre `t`. O pipeline e recarregado com a URL devolvida; a posicao do filme
// passa a ser vodDeslG + o currentTime que o uMS reportar.
int proxyts_vod_seek_url(double t, char *saida, size_t n) {
  char fonte[NV_MEDIA_URL_MAX];
  if (t < 0) t = 0;
  pthread_mutex_lock(&trava);
  snprintf(fonte, sizeof fonte, "%s", fonteAtual);
  pthread_mutex_unlock(&trava);
  if (!fonte[0]) return 0;
  return proxyts_url_t(fonte, t, saida, n);
}

int proxyts_vod_ativo(void) {
  int r;
  pthread_mutex_lock(&trava); r = vodOnG; pthread_mutex_unlock(&trava);
  return r;
}

double proxyts_vod_deslocamento(void) {
  double r;
  pthread_mutex_lock(&trava); r = vodOnG ? vodDeslG : 0; pthread_mutex_unlock(&trava);
  return r;
}

double proxyts_vod_duracao(void) {
  double r;
  pthread_mutex_lock(&trava); r = vodOnG ? vodDurG : -1.0; pthread_mutex_unlock(&trava);
  return r;
}

void proxyts_parar(void) {
  pthread_mutex_lock(&trava);
  vodOnG = 0; vodDeslG = 0; vodDurG = -1.0;
  if (cancelarEmCurso) __atomic_store_n(cancelarEmCurso, 1, __ATOMIC_RELEASE);
  pxFluxoParar();
  atomic_fetch_add(&sessaoAtual, 1);
  fonteAtual[0] = 0;
  cabsAtual[0] = 0;
  pthread_mutex_unlock(&trava);
}

void proxyts_definir_timeshift(const char *dir) {
  pthread_mutex_lock(&trava);
  snprintf(tsDir, sizeof tsDir, "%s", dir ? dir : "");
  pthread_mutex_unlock(&trava);
}

// Sair do canal: a sessao que gravava termina ja, para o pendrive ficar limpo
// (sem isto o fluxo, e os arquivos, esperam a proxima fonte).
void proxyts_timeshift_encerrar(void) {
  int gravava;
  atomic_store(&tsSegurarAte, 0);
  pthread_mutex_lock(&trava);
  gravava = fluxoAtual && fluxoAtual->disco;
  pthread_mutex_unlock(&trava);
  if (gravava) proxyts_parar();
}

void proxyts_timeshift_segurar(int segundos) {
  atomic_store(&tsSegurarAte, segundos > 0 ? (long)time(NULL) + segundos : 0);
}

int proxyts_timeshift_janela_s(void) {
  int64_t j = 0;
  pthread_mutex_lock(&trava);
  if (fluxoAtual && !fluxoAtual->encerrado && fluxoAtual->disco) j = tsd_janela_ms(fluxoAtual->disco, pxAgoraMs());
  pthread_mutex_unlock(&trava);
  return (int)(j / 1000);
}

int proxyts_timeshift_url(int atrasS, char *saida, size_t n) {
  unsigned s = atomic_load(&sessaoAtual);
  uint64_t k;
  int temFluxo;
  if (!saida || n < 80) return 0;
  pthread_mutex_lock(&trava);
  // Ao vivo (0) nao depende do disco: e a saida quando a gravacao falha.
  k = chaveAtual;
  temFluxo = fluxoAtual && !fluxoAtual->encerrado && fonteAtual[0] && (atrasS <= 0 || (fluxoAtual->disco && !fluxoAtual->disco->erro));
  pthread_mutex_unlock(&trava);
  if (!temFluxo) return 0;
  snprintf(saida, n, "http://127.0.0.1:%d/live.ts?s=%u&k=%016llx&atras=%d", porta, s, (unsigned long long)k, atrasS > 0 ? atrasS : 0);
  return 1;
}

int proxyts_e_url(const char *url) {
  return url && !strncmp(url, "http://127.0.0.1:", 17) && strstr(url, "/live.ts?s=");
}

static const char *(*localDe)(const char *, char *, size_t);   // definido no arranque
void proxyts_definir_local(const char *(*f)(const char *, char *, size_t)) { localDe = f; }
const char *proxyts_resolver(const char *url, char *buf, size_t n) {
  if (url && !strncmp(url, PROXYTS_PREFIXO, 8)) {
    if (proxyts_url(url + 8, buf, n)) return buf;
    return url + 8;
  }
#ifdef NV_WEBOS
  // #1087: HLS de filme/episodio tambem vai pelo proxy no webOS — com a
  // playlist crua o uMS trava o buffer aos ~36 s e nunca dispara o
  // loadCompleted; TS continuo contorna. Fontes locais (o burn-in do TorBox,
  // o moviebuffer, o proprio proxy) ficam de fora: ja sao servidas aqui.
  if (url && (!strncmp(url, "http://", 7) || !strncmp(url, "https://", 8)) &&
      strncmp(url, "http://127.0.0.1", 16) && strncmp(url, "http://localhost", 16) &&
      strstr(url, ".m3u8")) {
    if (proxyts_url(url, buf, n)) return buf;
  }
#endif
  if (atomic_load(&sessaoAtual) && fonteAtual[0]) proxyts_parar();
  return url && localDe ? localDe(url, buf, n) : url;
}

#endif

// ============================================================================
// DVR agendado: captura em segundo plano para disco/USB (Android TV e Desktop)
// ============================================================================
#if defined(__EMSCRIPTEN__) || defined(NV_WEBOS) || defined(NV_TPK)
int  proxyts_dvr_iniciar(const char *url, const char *cabs, const char *arquivoSaida, long long fimEpoch) {
  (void)url; (void)cabs; (void)arquivoSaida; (void)fimEpoch; return -1;
}
int  proxyts_dvr_iniciar_arquivo(const char *url, const char *cabs, const char *arquivoSaida, int durS) {
  (void)url; (void)cabs; (void)arquivoSaida; (void)durS; return -1;
}
int  proxyts_dvr_ativo(int slot) { (void)slot; return 0; }
int  proxyts_dvr_estado(int slot, ProxytsDvrEstado *out) {
  (void)slot; if (out) memset(out, 0, sizeof *out); return 0;
}
void proxyts_dvr_parar(int slot) { (void)slot; }
void proxyts_dvr_reserva(int slot, const char *arquivo) { (void)slot; (void)arquivo; }
int  proxyts_dvr_parte(int slot, int i, char *out, size_t n, unsigned long long *bytes) {
  (void)slot; (void)i; if (out && n) out[0] = 0; if (bytes) *bytes = 0; return 0;
}
#elif defined(_WIN32)
int  proxyts_dvr_iniciar(const char *url, const char *cabs, const char *arquivoSaida, long long fimEpoch) {
  (void)url; (void)cabs; (void)arquivoSaida; (void)fimEpoch; return -1;
}
int  proxyts_dvr_iniciar_arquivo(const char *url, const char *cabs, const char *arquivoSaida, int durS) {
  (void)url; (void)cabs; (void)arquivoSaida; (void)durS; return -1;
}
int  proxyts_dvr_ativo(int slot) { (void)slot; return 0; }
int  proxyts_dvr_estado(int slot, ProxytsDvrEstado *out) {
  (void)slot; if (out) memset(out, 0, sizeof *out); return 0;
}
void proxyts_dvr_parar(int slot) { (void)slot; }
void proxyts_dvr_reserva(int slot, const char *arquivo) { (void)slot; (void)arquivo; }
int  proxyts_dvr_parte(int slot, int i, char *out, size_t n, unsigned long long *bytes) {
  (void)slot; (void)i; if (out && n) out[0] = 0; if (bytes) *bytes = 0; return 0;
}
#else
#include "rede.h"
#include <ctype.h>
#include <errno.h>
#include <pthread.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <fcntl.h>
#include <strings.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>

#define DVR_CAP_SLOTS 4
#define DVR_SEG_VISTO_CAP 128
#define DVR_FILA (188u * 2800)     // ~512 KB, em pacotes TS inteiros
// Teto de uma parte, multiplo de 188: FAT32 recusa 4 GiB, e um Android de 32
// bits recusa 2 GiB (off_t de 32 bits).
#ifndef DVR_PARTE_MAX
#define DVR_PARTE_MAX ((sizeof(off_t) < 8 ? UINT64_C(1900000000) : UINT64_C(4000000000)) / 188 * 188)
#endif

typedef struct {
  int ocupado;
  int ativo;
  int concluiu;
  int erro;
  volatile int parar;
  unsigned long long bytes;
  long long inicioEm;
  long long fimEpoch;
  int durS;                      // > 0 = trecho do arquivo do canal
  double feitoS;
  char url[1024];
  char cabs[512];
  char arquivo[512];
  char erroMsg[160];
  char reserva[512];             // para onde ir se `arquivo` falhar; "" = nenhum
  char base[512];                // o destino em uso: `arquivo` ou a reserva
  char partes[PROXYTS_DVR_PARTES][512];
  uint64_t parteBytes[PROXYTS_DVR_PARTES];
  int nPartes;
  // So o fio da captura mexe daqui ate `gravadoEm`.
  int temParte;                  // a ultima de `partes` aceita escrita
  char *fila;                    // ainda fora do disco: ver dvrDescarregar
  size_t nFila;
  time_t gravadoEm;
  pthread_t fio;
  int fioValido;
} DvrCapSlot;

static pthread_mutex_t dvrCapTrava = PTHREAD_MUTEX_INITIALIZER;
static DvrCapSlot dvrSlots[DVR_CAP_SLOTS];

typedef struct {
  DvrCapSlot *s;
  int checandoHls;
  int detectouHls;
  char probeBuf[512];
  size_t probeN;
  uint64_t bytesLocal;
} DvrSinkCtx;

static const char *const *dvrCabVetor(char *copia, size_t ncopia, const char **v, const char *cabs) {
  int k = 0;
  char *p, *nl;
  if (!cabs || !cabs[0]) return NULL;
  snprintf(copia, ncopia, "%s", cabs);
  for (p = copia; *p && k < 16; ) {
    while (*p == '\r' || *p == '\n') p++;
    if (!*p) break;
    nl = strpbrk(p, "\r\n");
    if (nl) *nl++ = 0;
    v[k++] = p;
    p = nl ? nl : p + strlen(p);
  }
  v[k] = NULL;
  return k ? v : NULL;
}

static void dvrUrlJuntar(const char *base, const char *rel, char *dst, size_t n) {
  const char *p, *q;
  if (!rel || !rel[0]) { snprintf(dst, n, "%s", base ? base : ""); return; }
  if (!strncmp(rel, "http://", 7) || !strncmp(rel, "https://", 8)) {
    snprintf(dst, n, "%s", rel); return;
  }
  if (!strncmp(rel, "//", 2) && base) {
    const char *sch = strstr(base, "://");
    if (sch) { snprintf(dst, n, "%.*s:%s", (int)(sch - base), base, rel); return; }
  }
  if (!base || !base[0]) { snprintf(dst, n, "%s", rel); return; }
  if (rel[0] == '/') {
    const char *s = strstr(base, "://");
    const char *host = s ? strchr(s + 3, '/') : strchr(base, '/');
    size_t rootLen = host ? (size_t)(host - base) : strlen(base);
    snprintf(dst, n, "%.*s%s", (int)rootLen, base, rel);
    return;
  }
  q = strchr(base, '?');
  p = base;
  {
    const char *lim = q ? q : base + strlen(base);
    const char *sl = lim;
    while (sl > p && sl[-1] != '/') sl--;
    if (sl == p) sl = lim;
    snprintf(dst, n, "%.*s%s", (int)(sl - base), base, rel);
  }
}

static uint64_t dvrFnv64(const char *s) {
  uint64_t h = UINT64_C(14695981039346656037);
  for (; *s; s++) { h ^= (unsigned char)*s; h *= UINT64_C(1099511628211); }
  return h;
}

static int dvrDormirPasso(DvrCapSlot *s, int ms) {
  int left = ms;
  while (left > 0) {
    int step = left > 200 ? 200 : left;
    usleep((useconds_t)step * 1000u);
    if (s->parar || (s->fimEpoch > 0 && (long long)time(NULL) >= s->fimEpoch))
      return 0;
    left -= step;
  }
  return 1;
}

static int dvrCapPararCb(void *u) {
  return ((DvrCapSlot *)u)->parar;
}

// Abre a proxima parte de `base`. Retomada apos reinicio: conserva o que ja
// existe e continua na ultima parte, se ainda couber nela.
static int dvrAbrirParte(DvrCapSlot *s, const char *base) {
  char nome[512];
  struct stat st;
  int n;
  s->temParte = 0;
  if (base != s->base) snprintf(s->base, sizeof s->base, "%s", base);
  for (n = 1; s->nPartes < PROXYTS_DVR_PARTES; n++) {
    uint64_t tem = 0;
    int i, ja = 0;
    proxyts_dvr_nome_parte(base, n, nome, sizeof nome);
    for (i = 0; i < s->nPartes; i++) if (!strcmp(s->partes[i], nome)) ja = 1;
    if (ja) continue;
    if (stat(nome, &st) == 0) tem = (uint64_t)st.st_size;
    if (tem + 188 <= DVR_PARTE_MAX) {
      int fd = open(nome, O_WRONLY | O_CREAT | O_APPEND, 0644);
      if (fd < 0) return 0;
      // Um corte no meio do pacote (queda de energia) desalinharia o resto.
      if (tem % 188 && ftruncate(fd, (off_t)(tem / 188 * 188)) == 0) tem = tem / 188 * 188;
      close(fd);
      s->temParte = 1;
    }
    pthread_mutex_lock(&dvrCapTrava);
    snprintf(s->partes[s->nPartes], sizeof s->partes[0], "%s", nome);
    s->parteBytes[s->nPartes++] = tem;
    s->bytes += tem;
    pthread_mutex_unlock(&dvrCapTrava);
    if (s->temParte) return 1;
  }
  errno = EFBIG;
  return 0;
}

// Fecha a parte que falhou e segue na reserva, uma vez so.
static int dvrIrParaReserva(DvrCapSlot *s) {
  char base[512];
  int e = errno;
  pthread_mutex_lock(&dvrCapTrava);
  snprintf(base, sizeof base, "%s", s->reserva);
  s->reserva[0] = 0;
  pthread_mutex_unlock(&dvrCapTrava);
  if (!base[0]) { errno = e; return 0; }
  if (!dvrAbrirParte(s, base)) return 0;
  printf("[dvr] destino falhou (%s): a gravacao continua nesta TV\n", strerror(e));
  fflush(stdout);
  return 1;
}

// Leva a fila ao disco: troca de parte no teto e de destino na falha. O arquivo
// so fica aberto durante a escrita: no Android, tirar o pendrive com um arquivo
// aberto nele faz o sistema matar o app inteiro (vold). So saem pacotes TS
// inteiros, para a parte seguinte comecar num pacote; o resto espera. 1 = gravado.
static int dvrDescarregar(DvrCapSlot *s) {
  const char *b = s->fila;
  size_t n = s->nFila / 188 * 188, resto = s->nFila - n;
  s->gravadoEm = time(NULL);
  while (n) {
    int i = s->nPartes - 1, fd, e;
    uint64_t cabe = i >= 0 && s->parteBytes[i] < DVR_PARTE_MAX ? DVR_PARTE_MAX - s->parteBytes[i] : 0;
    size_t k = (uint64_t)n < cabe ? n : (size_t)cabe, feito = 0;
    if (!s->temParte || !k) {
      if (dvrAbrirParte(s, s->base) || dvrIrParaReserva(s)) continue;
      goto falhou;
    }
    // Sem O_CREAT: se a parte sumiu, o destino sumiu.
    fd = open(s->partes[i], O_WRONLY | O_APPEND);
    e = fd < 0 ? errno : 0;
    while (!e && feito < k) {
      ssize_t w = write(fd, b + feito, k - feito);
      if (w > 0) feito += (size_t)w;
      else if (w == 0) e = ENOSPC;
      else if (errno != EINTR) e = errno;
    }
    if (fd >= 0 && close(fd) && !e) e = errno;
    feito = feito / 188 * 188;   // pacote cortado pela falha: repete inteiro no destino novo
    pthread_mutex_lock(&dvrCapTrava);
    s->parteBytes[i] += feito;
    s->bytes += feito;
    pthread_mutex_unlock(&dvrCapTrava);
    b += feito; n -= feito;
    if (e) {
      errno = e;
      if (dvrIrParaReserva(s)) continue;
      goto falhou;
    }
  }
  memmove(s->fila, b, resto);
  s->nFila = resto;
  return 1;
falhou:
  { int e = errno;
    pthread_mutex_lock(&dvrCapTrava);
    s->erro = 1;
    snprintf(s->erroMsg, sizeof s->erroMsg, i18n("Erro ao gravar no arquivo local (%s)"), strerror(e));
    pthread_mutex_unlock(&dvrCapTrava); }
  return 0;
}

// Toda escrita da captura passa aqui: enche a fila e grava a cada 512 KB ou 1 s.
static int dvrEscrever(DvrCapSlot *s, const char *b, size_t n) {
  if (s->erro) return 0;
  while (n) {
    size_t k = DVR_FILA - s->nFila;
    if (k > n) k = n;
    memcpy(s->fila + s->nFila, b, k);
    s->nFila += k; b += k; n -= k;
    if ((s->nFila == DVR_FILA || (s->nFila >= 188 && time(NULL) != s->gravadoEm)) && !dvrDescarregar(s)) return 0;
  }
  return 1;
}

static int dvrSinkCb(const char *dados, size_t n, void *u) {
  DvrSinkCtx *ctx = (DvrSinkCtx *)u;
  DvrCapSlot *s = ctx->s;
  if (s->parar || (s->fimEpoch > 0 && (long long)time(NULL) >= s->fimEpoch))
    return 0;
  if (ctx->checandoHls) {
    size_t copyN = sizeof ctx->probeBuf - 1 - ctx->probeN;
    const char *p;
    if (n < copyN) copyN = n;
    memcpy(ctx->probeBuf + ctx->probeN, dados, copyN);
    ctx->probeN += copyN;
    ctx->probeBuf[ctx->probeN] = 0;
    p = ctx->probeBuf;
    while (p < ctx->probeBuf + ctx->probeN && (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n')) p++;
    // Pelo tamanho recebido, nunca strlen: TS comeca com 47 40 00, e o zero
    // deixava a deteccao esperando para sempre, sem gravar nada.
    if (ctx->probeBuf + ctx->probeN - p >= 7 || ctx->probeN >= sizeof ctx->probeBuf - 1) {
      ctx->checandoHls = 0;
      if (!strncmp(p, "#EXTM3U", 7)) {
        ctx->detectouHls = 1;
        return 0;
      }
      if (ctx->probeN > 0) {
        if (!dvrEscrever(s, ctx->probeBuf, ctx->probeN)) return 0;
        ctx->bytesLocal += ctx->probeN;
      }
      if (n > copyN) {
        size_t rem = n - copyN;
        if (!dvrEscrever(s, dados + copyN, rem)) return 0;
        ctx->bytesLocal += rem;
      }
      return 1;
    }
    return 1;
  }
  if (n > 0) {
    if (!dvrEscrever(s, dados, n)) return 0;
    ctx->bytesLocal += n;
  }
  return !(s->parar || (s->fimEpoch > 0 && (long long)time(NULL) >= s->fimEpoch));
}

typedef struct {
  int mestre;
  int encerrada;
  int targetSeg;
  char melhorUri[1024];
  char segs[64][1024];
  int nSegs;
} DvrHlsLista;

static void dvrParseM3u8(const char *txt, const char *base, DvrHlsLista *out) {
  const char *p = txt;
  long nextBw = -1, bestBw = -1;
  int expectUri = 0;
  memset(out, 0, sizeof *out);
  out->targetSeg = 2;
  if (!txt) return;
  while (*p) {
    const char *eol = strpbrk(p, "\r\n");
    size_t len = eol ? (size_t)(eol - p) : strlen(p);
    char linha[1024];
    if (len >= sizeof linha) len = sizeof linha - 1;
    memcpy(linha, p, len); linha[len] = 0;
    while (len > 0 && (linha[len - 1] == ' ' || linha[len - 1] == '\t')) linha[--len] = 0;
    if (!strncmp(linha, "#EXT-X-TARGETDURATION:", 22)) {
      int td = atoi(linha + 22);
      if (td >= 1 && td <= 30) out->targetSeg = td;
    } else if (!strncmp(linha, "#EXT-X-ENDLIST", 14)) {
      out->encerrada = 1;
    } else if (!strncmp(linha, "#EXT-X-STREAM-INF:", 18)) {
      const char *bw = strstr(linha, "BANDWIDTH=");
      out->mestre = 1;
      nextBw = bw ? atol(bw + 10) : 0;
    } else if (!strncmp(linha, "#EXTINF:", 8)) {
      expectUri = 1;
    } else if (linha[0] && linha[0] != '#') {
      if (out->mestre && nextBw >= 0) {
        if (nextBw >= bestBw || !out->melhorUri[0]) {
          bestBw = nextBw;
          dvrUrlJuntar(base, linha, out->melhorUri, sizeof out->melhorUri);
        }
        nextBw = -1;
      } else if (expectUri || !out->mestre) {
        if (out->nSegs < 64) {
          dvrUrlJuntar(base, linha, out->segs[out->nSegs], sizeof out->segs[0]);
          out->nSegs++;
        }
        expectUri = 0;
      }
    }
    p = eol ? (*eol == '\r' && eol[1] == '\n' ? eol + 2 : eol + 1) : p + strlen(p);
  }
}

// --- do arquivo do canal --------------------------------------------------------
typedef struct { DvrSinkCtx c; uint64_t pular, recebido; } DvrArqCtx;
// O servidor recomeca do inicio a cada conexao: o que ja foi gravado e pulado.
static int dvrArqSink(const char *d, size_t n, void *u) {
  DvrArqCtx *a = (DvrArqCtx *)u;
  if (a->c.s->parar) return 0;
  if (a->pular) {
    size_t k = a->pular < n ? (size_t)a->pular : n;
    a->pular -= k; d += k; n -= k;
    if (!n) return 1;
  }
  if (!dvrSinkCb(d, n, &a->c)) return 0;
  a->recebido += n;
  return 1;
}
static void dvrArqErro(DvrCapSlot *s, const char *msg) {
  pthread_mutex_lock(&dvrCapTrava);
  if (!s->erro) { s->erro = 1; snprintf(s->erroMsg, sizeof s->erroMsg, "%s", i18n(msg)); }
  pthread_mutex_unlock(&dvrCapTrava);
}
// Um pedaco inteiro, com novas tentativas. 1 = chegou, 0 = desistiu, -1 = e uma playlist.
static int dvrArqPedaco(DvrCapSlot *s, const char *url, const char *const *cabs, int sondar, int prazo) {
  uint64_t tem = 0;
  int parado = 0;
  while (!s->parar && !s->erro && parado < 5) {
    DvrArqCtx a = { { s, sondar && !tem, 0, {0}, 0, 0 }, tem, 0 };
    int st = 0;
    long long b = 0;
    int ok = rede_baixar_fluxo(url, prazo, cabs, dvrArqSink, &a, 0, &st, &b);
    if (a.c.detectouHls) return -1;
    if (s->parar || s->erro) return 0;
    if (a.c.checandoHls && a.c.probeN && !dvrEscrever(s, a.c.probeBuf, a.c.probeN)) return 0;
    tem += a.recebido;
    if (ok && st >= 200 && st < 300 && tem) return 1;
    if (st == 404 || st == 410) return 0;
    parado = a.recebido ? 0 : parado + 1;
    if (!dvrDormirPasso(s, 1000 + 1000 * parado)) return 0;
  }
  return 0;
}
static void dvrArquivo(DvrCapSlot *s, const char *const *cabs) {
  char url[1024];
  long long ultimo = -1;
  int falhas = 0, perdidos = 0, hls;
  snprintf(url, sizeof url, "%s", s->url);
  hls = strstr(url, ".m3u8") != NULL;
  if (!hls) {
    int k = dvrArqPedaco(s, url, cabs, 1, 24 * 3600);
    if (k == 1 || s->parar) return;
    if (!k) { dvrArqErro(s, "O canal não entregou este trecho"); return; }
  }
  while (!s->parar && !s->erro) {
    long mlen = 0;
    RedeMedida md = {0};
    RedeControle ctl = { 4 * 1024 * 1024, &s->parar };
    char *txt = rede_baixar_bin_medido_controle(url, 15, cabs, &ctl, &mlen, &md), *p, melhor[1024] = "";
    long long seq = 0;
    long bw = -1, melhorBw = -1;
    double dur = 0;
    int fim = 0, alvo = 4, novos = 0, mestre = 0;
    if (txt && mlen > 0) { char *t = realloc(txt, (size_t)mlen + 1); if (t) { txt = t; txt[mlen] = 0; } else { free(txt); txt = NULL; } }
    if (!txt || mlen <= 0 || !strstr(txt, "#EXTM3U")) {
      free(txt);
      if (++falhas >= 4) { dvrArqErro(s, "O canal não entregou este trecho"); return; }
      if (!dvrDormirPasso(s, 1500)) return;
      continue;
    }
    falhas = 0;
    for (p = txt; *p && !s->parar && !s->erro; ) {
      char *f = strpbrk(p, "\r\n"), *prox = f ? f + 1 : p + strlen(p);
      if (f) *f = 0;
      if (!strncmp(p, "#EXT-X-TARGETDURATION:", 22)) { alvo = atoi(p + 22); if (alvo < 1 || alvo > 30) alvo = 4; }
      else if (!strncmp(p, "#EXT-X-MEDIA-SEQUENCE:", 22)) seq = atoll(p + 22);
      else if (!strncmp(p, "#EXT-X-ENDLIST", 14)) fim = 1;
      else if (!strncmp(p, "#EXT-X-STREAM-INF:", 18)) { const char *b = strstr(p, "BANDWIDTH="); mestre = 1; bw = b ? atol(b + 10) : 0; }
      else if (!strncmp(p, "#EXTINF:", 8)) dur = strtod(p + 8, NULL);
      else if ((!strncmp(p, "#EXT-X-KEY:", 11) && !strstr(p, "METHOD=NONE")) || !strncmp(p, "#EXT-X-MAP:", 11)) {
        dvrArqErro(s, "Este canal usa um formato que o Nuvio não consegue guardar");
      } else if (*p && *p != '#') {
        char seg[1024];
        dvrUrlJuntar(url, p, seg, sizeof seg);
        if (mestre) { if (bw >= 0 && bw >= melhorBw) { melhorBw = bw; snprintf(melhor, sizeof melhor, "%s", seg); } bw = -1; }
        else {
          if (seq > ultimo) {
            if (!dvrArqPedaco(s, seg, cabs, 0, 60)) { if (!s->parar && ++perdidos > 8) dvrArqErro(s, "O canal não entregou este trecho"); }
            else perdidos = 0;
            ultimo = seq; novos++;
            pthread_mutex_lock(&dvrCapTrava); s->feitoS += dur; pthread_mutex_unlock(&dvrCapTrava);
            if (s->feitoS >= s->durS) { free(txt); return; }   // o endereco segue ate o ao vivo
          }
          seq++;
        }
      }
      p = prox;
    }
    free(txt);
    if (melhor[0]) { if (!strcmp(melhor, url)) return; snprintf(url, sizeof url, "%s", melhor); continue; }
    if (fim || s->parar || s->erro) return;
    if (!novos && ++perdidos > 20) return;   // parou de andar: fica o que chegou
    if (!dvrDormirPasso(s, alvo * 500)) return;
  }
}

static void *dvrCapFio(void *u) {
  DvrCapSlot *s = (DvrCapSlot *)u;
  char cabBuf[512];
  const char *cabVec[17];
  const char *const *cabs;
  char mediaUrl[1024];
  uint64_t vistos[DVR_SEG_VISTO_CAP];
  int nVistos = 0, vistoCur = 0;
  int modoHls = 0, falhas = 0, recebeu = 0;
  s->fila = malloc(DVR_FILA);
  if (!s->fila || (!dvrAbrirParte(s, s->arquivo) && !dvrIrParaReserva(s))) {
    free(s->fila); s->fila = NULL;
    pthread_mutex_lock(&dvrCapTrava);
    s->erro = 1;
    s->ativo = 0;
    snprintf(s->erroMsg, sizeof s->erroMsg, i18n("Não foi possível abrir destino DVR: %s"), strerror(errno));
    pthread_mutex_unlock(&dvrCapTrava);
    return NULL;
  }
  cabs = dvrCabVetor(cabBuf, sizeof cabBuf, cabVec, s->cabs);
  snprintf(mediaUrl, sizeof mediaUrl, "%s", s->url);
  if (strstr(mediaUrl, ".m3u8")) modoHls = 1;
  memset(vistos, 0, sizeof vistos);
  rede_parar_quando(dvrCapPararCb, s);

  if (s->durS > 0) dvrArquivo(s, cabs);
  while (s->durS <= 0 && !s->parar && (s->fimEpoch <= 0 || (long long)time(NULL) < s->fimEpoch)) {
    if (!modoHls) {
      DvrSinkCtx ctx = { s, !recebeu, 0, {0}, 0, 0 };
      int status = 0;
      long long chunk = 0;
      int segTimeout = 24 * 3600;
      if (s->fimEpoch > 0) {
        long long falt = s->fimEpoch - (long long)time(NULL);
        if (falt <= 0) break;
        segTimeout = falt + 2 > 24 * 3600 ? 24 * 3600 : (int)falt + 2;
      }
      int ok = rede_baixar_fluxo(mediaUrl, segTimeout, cabs, dvrSinkCb, &ctx, 0, &status, &chunk);
      if (ctx.bytesLocal) recebeu = 1;
      if (s->erro) break;   // sem destino: guarda o que gravou
      if (ctx.detectouHls) {
        modoHls = 1;
        continue;
      }
      if (ctx.checandoHls && ctx.probeN > 0 && !s->erro) {
        if (dvrEscrever(s, ctx.probeBuf, ctx.probeN)) ctx.bytesLocal += ctx.probeN;
      }
      if (s->parar || (s->fimEpoch > 0 && (long long)time(NULL) >= s->fimEpoch)) break;
      if (!ok && status == 0 && ctx.bytesLocal == 0) {
        if (++falhas >= 3) {
          pthread_mutex_lock(&dvrCapTrava);
          s->erro = 1;
          snprintf(s->erroMsg, sizeof s->erroMsg, "%s", i18n("Falha de conexão no fluxo ao vivo DVR"));
          pthread_mutex_unlock(&dvrCapTrava);
          break;
        }
        if (!dvrDormirPasso(s, 1000)) break;
      } else {
        falhas = 0;
        if (ok && status >= 200 && status < 300) {
          if (s->fimEpoch <= 0) break;
          if (!dvrDormirPasso(s, 500)) break;
        } else if (!ok) {
          if (++falhas >= 3) {
            pthread_mutex_lock(&dvrCapTrava);
            s->erro = 1;
            snprintf(s->erroMsg, sizeof s->erroMsg, i18n("Erro HTTP %d ao gravar fluxo"), status);
            pthread_mutex_unlock(&dvrCapTrava);
            break;
          }
          if (!dvrDormirPasso(s, 1000)) break;
        }
      }
    } else {
      long mlen = 0;
      RedeMedida md = {0};
      RedeControle ctl = { 2 * 1024 * 1024, &s->parar };
      char *body = rede_baixar_bin_medido_controle(mediaUrl, 8, cabs, &ctl, &mlen, &md);
      if (!body || mlen <= 0) {
        free(body);
        if (++falhas >= 4) {
          pthread_mutex_lock(&dvrCapTrava);
          s->erro = 1;
          snprintf(s->erroMsg, sizeof s->erroMsg, i18n("Playlist HLS indisponível para gravação (HTTP %d)"), md.status);
          pthread_mutex_unlock(&dvrCapTrava);
          break;
        }
        if (!dvrDormirPasso(s, 1000)) break;
        continue;
      }
      {
        char *txt = (char *)malloc((size_t)mlen + 1);
        DvrHlsLista lst;
        if (!txt) { free(body); break; }
        memcpy(txt, body, (size_t)mlen);
        txt[mlen] = 0;
        free(body);
        dvrParseM3u8(txt, mediaUrl, &lst);
        free(txt);
        if (lst.mestre && lst.melhorUri[0]) {
          snprintf(mediaUrl, sizeof mediaUrl, "%s", lst.melhorUri);
          continue;
        }
        falhas = 0;
        for (int i = 0; i < lst.nSegs; i++) {
          uint64_t hv;
          int ja = 0;
          if (s->parar || (s->fimEpoch > 0 && (long long)time(NULL) >= s->fimEpoch)) break;
          hv = dvrFnv64(lst.segs[i]);
          for (int j = 0; j < nVistos; j++) if (vistos[j] == hv) { ja = 1; break; }
          if (ja) continue;
          {
            DvrSinkCtx sctx = { s, 0, 0, {0}, 0, 0 };
            int segStatus = 0;
            long long segBytes = 0;
            if (rede_baixar_fluxo(lst.segs[i], 12, cabs, dvrSinkCb, &sctx, 0, &segStatus, &segBytes) || segBytes > 0) {
              vistos[vistoCur] = hv;
              vistoCur = (vistoCur + 1) % DVR_SEG_VISTO_CAP;
              if (nVistos < DVR_SEG_VISTO_CAP) nVistos++;
            }
          }
        }
        if (lst.encerrada || s->erro) break;
        if (!dvrDormirPasso(s, (lst.targetSeg * 1000) / 2)) break;
      }
    }
  }
  if (!s->erro) dvrDescarregar(s);
  free(s->fila); s->fila = NULL;
  pthread_mutex_lock(&dvrCapTrava);
  s->ativo = 0;
  s->concluiu = !s->erro;
  pthread_mutex_unlock(&dvrCapTrava);
  return NULL;
}

static int dvrIniciar(const char *url, const char *cabs, const char *arquivoSaida, long long fimEpoch, int durS) {
  int idx = -1;
  if (!url || !url[0] || !arquivoSaida || !arquivoSaida[0]) return -1;
  pthread_mutex_lock(&dvrCapTrava);
  for (int i = 0; i < DVR_CAP_SLOTS; i++) {
    if (!dvrSlots[i].ocupado) { idx = i; break; }
  }
  if (idx < 0) {
    for (int i = 0; i < DVR_CAP_SLOTS; i++) {
      if (!dvrSlots[i].ativo) {
        if (dvrSlots[i].fioValido) {
          pthread_t old = dvrSlots[i].fio;
          dvrSlots[i].fioValido = 0;
          pthread_mutex_unlock(&dvrCapTrava);
          pthread_join(old, NULL);
          pthread_mutex_lock(&dvrCapTrava);
        }
        idx = i;
        break;
      }
    }
  }
  if (idx < 0) { pthread_mutex_unlock(&dvrCapTrava); return -1; }
  {
    DvrCapSlot *s = &dvrSlots[idx];
    if (s->fioValido) {
      pthread_t old = s->fio;
      s->fioValido = 0;
      pthread_mutex_unlock(&dvrCapTrava);
      pthread_join(old, NULL);
      pthread_mutex_lock(&dvrCapTrava);
    }
    memset(s, 0, sizeof *s);
    s->ocupado = 1;
    s->ativo = 1;
    s->inicioEm = (long long)time(NULL);
    s->fimEpoch = fimEpoch;
    s->durS = durS;
    snprintf(s->url, sizeof s->url, "%s", url);
    snprintf(s->cabs, sizeof s->cabs, "%s", cabs ? cabs : "");
    snprintf(s->arquivo, sizeof s->arquivo, "%s", arquivoSaida);
    if (pthread_create(&s->fio, NULL, dvrCapFio, s) != 0) {
      s->ocupado = 0;
      s->ativo = 0;
      pthread_mutex_unlock(&dvrCapTrava);
      return -1;
    }
    s->fioValido = 1;
  }
  pthread_mutex_unlock(&dvrCapTrava);
  return idx + 1;
}

int proxyts_dvr_iniciar(const char *url, const char *cabs, const char *arquivoSaida, long long fimEpoch) {
  return dvrIniciar(url, cabs, arquivoSaida, fimEpoch, 0);
}
int proxyts_dvr_iniciar_arquivo(const char *url, const char *cabs, const char *arquivoSaida, int durS) {
  return durS > 0 ? dvrIniciar(url, cabs, arquivoSaida, 0, durS) : -1;
}

void proxyts_dvr_reserva(int slot, const char *arquivo) {
  int i = slot - 1;
  if (i < 0 || i >= DVR_CAP_SLOTS) return;
  pthread_mutex_lock(&dvrCapTrava);
  snprintf(dvrSlots[i].reserva, sizeof dvrSlots[i].reserva, "%s", arquivo ? arquivo : "");
  pthread_mutex_unlock(&dvrCapTrava);
}

int proxyts_dvr_parte(int slot, int i, char *out, size_t n, unsigned long long *bytes) {
  int k = slot - 1, ok;
  if (out && n) out[0] = 0;
  if (bytes) *bytes = 0;
  if (k < 0 || k >= DVR_CAP_SLOTS || i < 0) return 0;
  pthread_mutex_lock(&dvrCapTrava);
  ok = dvrSlots[k].ocupado && i < dvrSlots[k].nPartes;
  if (ok && out) snprintf(out, n, "%s", dvrSlots[k].partes[i]);
  if (ok && bytes) *bytes = dvrSlots[k].parteBytes[i];
  pthread_mutex_unlock(&dvrCapTrava);
  return ok;
}

int proxyts_dvr_ativo(int slot) {
  int i = slot - 1, a = 0;
  if (i < 0 || i >= DVR_CAP_SLOTS) return 0;
  pthread_mutex_lock(&dvrCapTrava);
  a = dvrSlots[i].ocupado && dvrSlots[i].ativo;
  pthread_mutex_unlock(&dvrCapTrava);
  return a;
}

int proxyts_dvr_estado(int slot, ProxytsDvrEstado *out) {
  int i = slot - 1;
  if (!out || i < 0 || i >= DVR_CAP_SLOTS) return 0;
  pthread_mutex_lock(&dvrCapTrava);
  memset(out, 0, sizeof *out);
  if (!dvrSlots[i].ocupado) { pthread_mutex_unlock(&dvrCapTrava); return 0; }
  out->ativo = dvrSlots[i].ativo;
  out->concluiu = dvrSlots[i].concluiu;
  out->erro = dvrSlots[i].erro;
  out->bytes = dvrSlots[i].bytes;
  out->nPartes = dvrSlots[i].nPartes;
  out->inicioEm = dvrSlots[i].inicioEm;
  out->durS = dvrSlots[i].durS;
  out->feitoS = (int)dvrSlots[i].feitoS;
  snprintf(out->url, sizeof out->url, "%s", dvrSlots[i].url);
  snprintf(out->arquivo, sizeof out->arquivo, "%s", dvrSlots[i].arquivo);
  snprintf(out->erroMsg, sizeof out->erroMsg, "%s", dvrSlots[i].erroMsg);
  pthread_mutex_unlock(&dvrCapTrava);
  return 1;
}

void proxyts_dvr_parar(int slot) {
  int i = slot - 1, juntar = 0;
  pthread_t fio;
  if (i < 0 || i >= DVR_CAP_SLOTS) return;
  pthread_mutex_lock(&dvrCapTrava);
  if (dvrSlots[i].ocupado) {
    dvrSlots[i].parar = 1;
    if (dvrSlots[i].fioValido) {
      fio = dvrSlots[i].fio;
      dvrSlots[i].fioValido = 0;
      juntar = 1;
    }
  }
  pthread_mutex_unlock(&dvrCapTrava);
  if (juntar) pthread_join(fio, NULL);
}
#endif
