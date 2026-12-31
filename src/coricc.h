// PERFIL DE COR DA ARTE PARA sRGB. JPEG, PNG e WebP podem trazer um perfil ICC
// (Adobe RGB, Display P3): o mesmo #6F7A42 ali e outra cor. O app desenha tudo
// como sRGB, entao os pixels sao convertidos aqui, uma vez, depois do decode.
//
// SO PERFIL RGB DE MATRIZ E CURVA (rXYZ/gXYZ/bXYZ + rTRC/gTRC/bTRC), que cobre
// Adobe RGB, P3, ProPhoto e os monitores. Perfil LUT, CMYK, cinza ou HDR (cicp
// com PQ/HLG) fica como esta, e o que ja da sRGB (diferenca de ate 1 codigo)
// tambem. Sem perfil o custo e ler o cabecalho do arquivo.
//
// DADO NAO CONFIAVEL: tudo vem da rede. Toda leitura passa por ciLer, que
// confere o intervalo; ha teto de segmentos, de bytes do perfil e do que o zlib
// pode inflar; numero fora da faixa recusa o perfil inteiro. Recusar = a arte
// sai como sempre saiu.
//
// Vive num .h porque jpegrapido.c e o unico que o inclui (e tests/coricc.c).
#ifndef NV_CORICC_H
#define NV_CORICC_H
#include <SDL2/SDL.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <zlib.h>

#define CI_PERFIL_MAX (1024u * 1024u)
#define CI_BLOCOS_MAX 1024
#define CI_COD_N 16384

// O arquivo: bytes na memoria (`b`) ou um FILE aberto (`f`).
typedef struct { const unsigned char *b; size_t n; FILE *f; } CiFonte;
typedef struct {
  int lin[3][256];             // codigo -> luz, 0..65535
  int m[3][3];                 // luz do perfil -> luz sRGB, em 1/8192
  unsigned char cod[CI_COD_N]; // luz sRGB (14 bits) -> codigo
} CorIcc;

static int ciLer(const CiFonte *a, size_t off, void *dst, size_t n) {
  if (off > a->n || n > a->n - off) return 0;
  if (a->b) { memcpy(dst, a->b + off, n); return 1; }
  return !fseek(a->f, (long)off, SEEK_SET) && fread(dst, 1, n, a->f) == n;
}
static uint32_t ciBe32(const unsigned char *p) {
  return ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) | ((uint32_t)p[2] << 8) | p[3];
}
static uint32_t ciLe32(const unsigned char *p) {
  return ((uint32_t)p[3] << 24) | ((uint32_t)p[2] << 16) | ((uint32_t)p[1] << 8) | p[0];
}
static double ciS15(const unsigned char *p) { return (double)(int32_t)ciBe32(p) / 65536.0; }

// ------------------------------------------------------------ achar o perfil

// JPEG: APP2 "ICC_PROFILE\0" + numero + total. O perfil pode vir em partes.
static unsigned char *ciDoJpeg(const CiFonte *a, size_t *tam) {
  struct { size_t off, n; } parte[256];
  unsigned total = 0, i;
  size_t pos = 2, soma = 0;
  unsigned char c[14], *perfil;
  int k;
  memset(parte, 0, sizeof parte);
  for (k = 0; k < CI_BLOCOS_MAX && ciLer(a, pos, c, 2); k++) {
    size_t n;
    if (c[0] != 0xFF) return NULL;
    if (c[1] == 0xFF) { pos++; continue; }                          // preenchimento
    if (c[1] == 0x01 || (c[1] >= 0xD0 && c[1] <= 0xD8)) { pos += 2; continue; }
    if (c[1] == 0xDA || c[1] == 0xD9) break;                        // comecou a imagem
    if (!ciLer(a, pos + 2, c + 2, 2)) return NULL;
    n = ((size_t)c[2] << 8) | c[3];
    if (n < 2) return NULL;
    if (c[1] == 0xE2 && n >= 2 + 14 + 1 && ciLer(a, pos + 4, c, 14) &&
        !memcmp(c, "ICC_PROFILE", 12)) {
      if (!c[12] || c[12] > c[13] || (total && total != c[13]) || parte[c[12]].n) return NULL;
      total = c[13];
      parte[c[12]].off = pos + 4 + 14;
      parte[c[12]].n = n - 2 - 14;
      soma += n - 2 - 14;
    }
    pos += 2 + n;
  }
  if (!total || soma > CI_PERFIL_MAX) return NULL;
  for (i = 1; i <= total; i++) if (!parte[i].n) return NULL;
  if (!(perfil = malloc(soma))) return NULL;
  for (i = 1, pos = 0; i <= total; pos += parte[i].n, i++)
    if (!ciLer(a, parte[i].off, perfil + pos, parte[i].n)) { free(perfil); return NULL; }
  *tam = soma;
  return perfil;
}

// O iCCP do PNG vem em zlib. O perfil declara o proprio tamanho nos 4 primeiros
// bytes: e esse o teto do que se infla, nunca o que o fluxo quiser.
static unsigned char *ciInflar(const unsigned char *z, size_t n, size_t *tam) {
  unsigned char cab[4], *o = NULL;
  uint32_t t;
  int r;
  z_stream s;
  memset(&s, 0, sizeof s);
  if (inflateInit(&s) != Z_OK) return NULL;
  s.next_in = (Bytef *)z; s.avail_in = (uInt)n;
  s.next_out = cab; s.avail_out = 4;
  r = inflate(&s, Z_SYNC_FLUSH);
  t = ciBe32(cab);
  if (r == Z_OK && !s.avail_out && t > 132 && t <= CI_PERFIL_MAX && (o = malloc(t))) {
    memcpy(o, cab, 4);
    s.next_out = o + 4; s.avail_out = t - 4;
    r = inflate(&s, Z_SYNC_FLUSH);
    if ((r != Z_OK && r != Z_STREAM_END) || s.avail_out) { free(o); o = NULL; }
  }
  inflateEnd(&s);
  if (o) *tam = t;
  return o;
}
static unsigned char *ciDoPng(const CiFonte *a, size_t *tam) {
  size_t pos = 8;
  unsigned char c[8], *z, *o = NULL;
  int k;
  for (k = 0; k < CI_BLOCOS_MAX && ciLer(a, pos, c, 8); k++) {
    size_t n = ciBe32(c), i = 0;
    if (n > a->n - pos - 8 || !memcmp(c + 4, "IDAT", 4) || !memcmp(c + 4, "IEND", 4)) return NULL;
    if (memcmp(c + 4, "iCCP", 4)) {
      if (n + 12 > a->n - pos) return NULL;
      pos += n + 12;
      continue;
    }
    if (n < 4 || n > CI_PERFIL_MAX || !(z = malloc(n))) return NULL;
    if (ciLer(a, pos + 8, z, n)) {
      while (i < n && i < 80 && z[i]) i++;                           // nome\0 metodo dados
      if (i < 80 && i + 2 < n && !z[i + 1]) o = ciInflar(z + i + 2, n - i - 2, tam);
    }
    free(z);
    return o;
  }
  return NULL;
}
static unsigned char *ciDoWebp(const CiFonte *a, size_t *tam) {
  size_t pos = 12;
  unsigned char c[18], *o;
  int k;
  if (!ciLer(a, pos, c, 18) || memcmp(c, "VP8X", 4) || !(c[8] & 0x20)) return NULL;
  for (k = 0; k < CI_BLOCOS_MAX && ciLer(a, pos, c, 8); k++) {
    size_t n = ciLe32(c + 4);
    if (n > a->n - pos - 8) return NULL;
    if (!memcmp(c, "ICCP", 4)) {
      if (n <= 132 || n > CI_PERFIL_MAX || !(o = malloc(n))) return NULL;
      if (!ciLer(a, pos + 8, o, n)) { free(o); return NULL; }
      *tam = n;
      return o;
    }
    if (!memcmp(c, "VP8 ", 4) || !memcmp(c, "VP8L", 4) || !memcmp(c, "ANMF", 4)) return NULL;
    pos += 8 + n + (n & 1);
  }
  return NULL;
}
static unsigned char *ciPerfil(const CiFonte *a, size_t *tam) {
  unsigned char m[12];
  if (!ciLer(a, 0, m, 12)) return NULL;
  if (m[0] == 0xFF && m[1] == 0xD8) return ciDoJpeg(a, tam);
  if (!memcmp(m, "\x89PNG\r\n\x1a\n", 8)) return ciDoPng(a, tam);
  if (!memcmp(m, "RIFF", 4) && !memcmp(m + 8, "WEBP", 4)) return ciDoWebp(a, tam);
  return NULL;
}

// ------------------------------------------------------------- ler o perfil

static const unsigned char *ciTag(const unsigned char *p, size_t n, const char *nome, size_t *tam) {
  uint32_t q = ciBe32(p + 128), i;
  if (q > 100 || 132 + (size_t)q * 12 > n) return NULL;
  for (i = 0; i < q; i++) {
    const unsigned char *t = p + 132 + i * 12;
    uint32_t off = ciBe32(t + 4), tm = ciBe32(t + 8);
    if (memcmp(t, nome, 4)) continue;
    if (off > n || tm > n - off || tm < 12) return NULL;
    *tam = tm;
    return p + off;
  }
  return NULL;
}
// Curva de um canal nos 256 codigos. Tabela 16 bits, gama simples ou as cinco
// formas parametricas do ICC.
static int ciCurva(const unsigned char *t, size_t n, int out[256]) {
  int i;
  if (!memcmp(t, "curv", 4)) {
    uint32_t q = ciBe32(t + 8);
    double g = 1.0;
    if (q > 65536 || (size_t)q * 2 > n - 12) return 0;
    if (q == 1) {
      g = (((unsigned)t[12] << 8) | t[13]) / 256.0;
      if (g < 0.2 || g > 8.0) return 0;
    }
    for (i = 0; i < 256; i++) {
      double x = i / 255.0, v;
      if (q < 2) v = pow(x, g);
      else {
        double px = x * (double)(q - 1);
        uint32_t k = (uint32_t)px;
        const unsigned char *e;
        if (k > q - 2) k = q - 2;
        e = t + 12 + (size_t)k * 2;
        v = ((((unsigned)e[0] << 8) | e[1]) * (1.0 - (px - k)) +
             (((unsigned)e[2] << 8) | e[3]) * (px - k)) / 65535.0;
      }
      out[i] = (int)(v * 65535.0 + 0.5);
    }
    return 1;
  }
  if (!memcmp(t, "para", 4)) {
    static const int QTD[5] = { 1, 3, 4, 5, 7 };
    unsigned tipo = ((unsigned)t[8] << 8) | t[9];
    double p[7] = { 1, 1, 0, 0, 0, 0, 0 };   // g a b c d e f
    if (tipo > 4 || (size_t)QTD[tipo] * 4 > n - 12) return 0;
    for (i = 0; i < QTD[tipo]; i++) p[i] = ciS15(t + 12 + i * 4);
    if (p[0] < 0.2 || p[0] > 8.0) return 0;
    if (tipo == 1 || tipo == 2) {            // o corte fica em -b/a
      if (p[1] <= 0.0) return 0;
      p[4] = -p[2] / p[1];
      p[5] = p[6] = tipo == 2 ? p[3] : 0.0;
      p[3] = 0.0;
    }
    for (i = 0; i < 256; i++) {
      double x = i / 255.0, b = p[1] * x + p[2], v;
      v = x >= p[4] ? pow(b > 0.0 ? b : 0.0, p[0]) + p[5] : p[3] * x + p[6];
      if (!(v >= -0.01 && v <= 1.01)) return 0;   // tambem recusa NaN
      out[i] = v <= 0.0 ? 0 : v >= 1.0 ? 65535 : (int)(v * 65535.0 + 0.5);
    }
    return 1;
  }
  return 0;
}
static void ciPixel(const CorIcc *c, const unsigned char in[3], unsigned char out[3]) {
  int r = c->lin[0][in[0]], g = c->lin[1][in[1]], b = c->lin[2][in[2]], k;
  for (k = 0; k < 3; k++) {
    int v = (c->m[k][0] * r + c->m[k][1] * g + c->m[k][2] * b + (1 << 14)) >> 15;
    out[k] = c->cod[v < 0 ? 0 : v >= CI_COD_N ? CI_COD_N - 1 : v];
  }
}
// 1 = `c` pronto para converter; 0 = perfil recusado ou que ja e sRGB.
static int ciMontar(const unsigned char *p, size_t n, CorIcc *c) {
  static const char *COL[3] = { "rXYZ", "gXYZ", "bXYZ" }, *TRC[3] = { "rTRC", "gTRC", "bTRC" };
  // XYZ D50 (o espaco do perfil) -> luz sRGB, ja com a adaptacao de Bradford.
  static const double X[3][3] = { { 3.1338561, -1.6168667, -0.4906146 },
                                  { -0.9787684, 1.9161415, 0.0334540 },
                                  { 0.0719453, -0.2289914, 1.4052427 } };
  double col[3][3];
  size_t tam;
  const unsigned char *t;
  int i, j, k, v = 0, dif = 0;
  if (n <= 132 || n > CI_PERFIL_MAX || memcmp(p + 36, "acsp", 4) ||
      memcmp(p + 16, "RGB ", 4) || memcmp(p + 20, "XYZ ", 4)) return 0;
  if ((t = ciTag(p, n, "cicp", &tam)) != NULL && (t[9] == 16 || t[9] == 18)) return 0;
  for (i = 0; i < 3; i++) {
    if (!(t = ciTag(p, n, COL[i], &tam)) || tam < 20 || memcmp(t, "XYZ ", 4)) return 0;
    for (j = 0; j < 3; j++) {
      col[j][i] = ciS15(t + 8 + j * 4);
      if (col[j][i] < -1.0 || col[j][i] > 2.0) return 0;
    }
    if (!(t = ciTag(p, n, TRC[i], &tam)) || !ciCurva(t, tam, c->lin[i])) return 0;
  }
  for (i = 0; i < 3; i++) {
    double l[3], soma = 0.0, mod = 0.0;
    for (j = 0; j < 3; j++) {
      l[j] = X[i][0] * col[0][j] + X[i][1] * col[1][j] + X[i][2] * col[2][j];
      soma += l[j]; mod += fabs(l[j]);
    }
    // Cinza continua cinza: a linha soma 1 (o que sobra e arredondamento do
    // arquivo). Longe disso, ou grande demais para 32 bits, nao e perfil serio.
    if (!(soma > 0.9 && soma < 1.1) || !(mod / soma < 3.8)) return 0;
    for (j = 0; j < 3; j++) c->m[i][j] = (int)floor(l[j] / soma * 8192.0 + 0.5);
  }
  for (i = 0; i < 256; i++) {   // cada codigo vale ate o meio do caminho para o seguinte
    double s = (i + 0.5) / 255.0, lim = s <= 0.04045 ? s / 12.92 : pow((s + 0.055) / 1.055, 2.4);
    int fim = i == 255 ? CI_COD_N : (int)(lim * (CI_COD_N - 1) + 0.5);
    while (v < fim && v < CI_COD_N) c->cod[v++] = (unsigned char)i;
  }
  for (i = 0; i < 9 && dif < 2; i++) for (j = 0; j < 9; j++) for (k = 0; k < 9; k++) {
    unsigned char a[3], b[3];
    int q;
    a[0] = (unsigned char)(i * 255 / 8); a[1] = (unsigned char)(j * 255 / 8); a[2] = (unsigned char)(k * 255 / 8);
    ciPixel(c, a, b);
    for (q = 0; q < 3; q++) if (abs(a[q] - b[q]) > dif) dif = abs(a[q] - b[q]);
  }
  return dif > 1;
}

// --------------------------------------------------------------- os pixels

static int ciAplicar(const CorIcc *c, SDL_Surface *s) {
  const SDL_PixelFormat *f = s->format;
  int x, y, r, g, b, bpp;
  if (f->palette) {
    SDL_Color cor[256];
    int n = f->palette->ncolors < 256 ? f->palette->ncolors : 256;
    for (x = 0; x < n; x++) {
      unsigned char e[3], o[3];
      cor[x] = f->palette->colors[x];
      e[0] = cor[x].r; e[1] = cor[x].g; e[2] = cor[x].b;
      ciPixel(c, e, o);
      cor[x].r = o[0]; cor[x].g = o[1]; cor[x].b = o[2];
    }
    return !SDL_SetPaletteColors(f->palette, cor, 0, n);
  }
  bpp = f->BytesPerPixel;
  if (bpp < 3 || f->Rloss || f->Gloss || f->Bloss || (f->Rshift & 7) || (f->Gshift & 7) || (f->Bshift & 7))
    return 0;
  r = f->Rshift / 8; g = f->Gshift / 8; b = f->Bshift / 8;   // todos os alvos sao little-endian
  if (SDL_MUSTLOCK(s) && SDL_LockSurface(s)) return 0;
  for (y = 0; y < s->h; y++) {
    unsigned char *q = (unsigned char *)s->pixels + (size_t)y * (size_t)s->pitch;
    unsigned char ant[3] = { 0, 0, 0 }, o[3];
    ciPixel(c, ant, o);
    for (x = 0; x < s->w; x++, q += bpp) {
      if (q[r] != ant[0] || q[g] != ant[1] || q[b] != ant[2]) {
        ant[0] = q[r]; ant[1] = q[g]; ant[2] = q[b];
        ciPixel(c, ant, o);
      }
      q[r] = o[0]; q[g] = o[1]; q[b] = o[2];
    }
  }
  if (SDL_MUSTLOCK(s)) SDL_UnlockSurface(s);
  return 1;
}

// Converte `s` se o arquivo de onde ela saiu tem perfil. 1 = converteu.
static int ciConverter(SDL_Surface *s, const CiFonte *a) {
  size_t n = 0;
  Uint32 chave;
  unsigned char *p;
  CorIcc *c;
  int fez = 0;
  // PNG RGB com tRNS marca o fundo por cor-chave: trocar a cor tornaria opaco o que e transparente.
  // SDL_GetColorKey, e nao SDL_HasColorKey: a LG C9 traz o SDL 2.0.4.
  if (!s || !s->format || (!s->format->palette && SDL_GetColorKey(s, &chave) == 0) || !(p = ciPerfil(a, &n))) return 0;
  if ((c = malloc(sizeof *c)) != NULL && ciMontar(p, n, c)) fez = ciAplicar(c, s);
  free(c); free(p);
  return fez;
}
#endif
