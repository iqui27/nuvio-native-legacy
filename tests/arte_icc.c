// Arte com perfil ICC chega a tela em sRGB (coricc.h), pelo mesmo decode do app:
// JPEG, PNG e WebP, do disco e da memoria. Os valores esperados sairam do Little
// CMS 2 (intencao colorimetrica relativa), fora do app.
#include "../src/sdlcompat.h"
#include <SDL2/SDL_image.h>
#include "../src/tex_cache.c"
#include <assert.h>
#include <dlfcn.h>
#include <zlib.h>
#ifdef __APPLE__
#include <jpeglib.h>
#else
#include "../src/vendor/jpeg62/jpeglib.h"
#endif

typedef struct { unsigned char *b; size_t n; } Buf;
static void por(Buf *o, const void *p, size_t n) {
  o->b = realloc(o->b, o->n + n); assert(o->b);
  memcpy(o->b + o->n, p, n); o->n += n;
}
static void be32(Buf *o, unsigned v) { unsigned char c[4] = { v >> 24, v >> 16, v >> 8, v }; por(o, c, 4); }
static void le32t(Buf *o, unsigned v) { unsigned char c[4] = { v, v >> 8, v >> 16, v >> 24 }; por(o, c, 4); }

// Perfil v2 de matriz com gama simples (1/256). `espaco` = "RGB " ou outro.
static Buf perfil(const unsigned xyz[9], unsigned gama, const char *espaco) {
  static const char *T[6] = { "rXYZ", "gXYZ", "bXYZ", "rTRC", "gTRC", "bTRC" };
  Buf p = { 0 };
  unsigned char zero[128] = { 0 };
  int i, k;
  por(&p, zero, 128);
  be32(&p, 6);
  for (i = 0; i < 6; i++) { por(&p, T[i], 4); be32(&p, i < 3 ? 204 + i * 20 : 264); be32(&p, i < 3 ? 20 : 14); }
  for (i = 0; i < 3; i++) { por(&p, "XYZ \0\0\0\0", 8); for (k = 0; k < 3; k++) be32(&p, xyz[i * 3 + k]); }
  por(&p, "curv\0\0\0\0\0\0\0\1", 12);
  { unsigned char g[4] = { gama >> 8, gama, 0, 0 }; por(&p, g, 4); }
  p.b[2] = p.n >> 8; p.b[3] = p.n;
  memcpy(p.b + 12, "mntr", 4); memcpy(p.b + 16, espaco, 4); memcpy(p.b + 20, "XYZ ", 4); memcpy(p.b + 36, "acsp", 4);
  return p;
}
static const unsigned ADOBE[9] = { 0x9c18, 0x4fa5, 0x4fc, 0x348d, 0xa02c, 0xf95, 0x2631, 0x102f, 0xbe9b };

#define N_COR 8
static const unsigned char COR[N_COR][3] = { {200,80,40}, {40,160,90}, {60,90,200}, {128,128,128},
                                             {111,122,66}, {12,20,30}, {255,255,255}, {230,200,180} };
static const unsigned char LCMS[N_COR][3] = { {230,79,32}, {0,161,85}, {36,90,204}, {129,129,129},
                                              {107,123,60}, {1,12,24}, {255,255,255}, {241,201,181} };

static void chunk(Buf *o, const char *tipo, const void *d, size_t n) {
  uLong c = crc32(crc32(0, (const Bytef *)tipo, 4), d, (uInt)n);
  be32(o, (unsigned)n); por(o, tipo, 4); por(o, d, n); be32(o, (unsigned)c);
}
#define LADO 16
// Faixas de LADO px por cor; RGBA com a ultima coluna transparente.
static Buf png(const Buf *icc) {
  Buf o = { 0 }, cru = { 0 }, z = { 0 };
  unsigned char cab[13] = { 0, 0, 0, N_COR * LADO, 0, 0, 0, LADO, 8, 6, 0, 0, 0 };
  uLongf m;
  int x, y;
  for (y = 0; y < LADO; y++) {
    por(&cru, "", 1);
    for (x = 0; x < N_COR * LADO; x++) { por(&cru, COR[x / LADO], 3); por(&cru, x % LADO == LADO - 1 ? "\x00" : "\xff", 1); }
  }
  por(&o, "\x89PNG\r\n\x1a\n", 8); chunk(&o, "IHDR", cab, 13);
  if (icc) {
    m = compressBound((uLong)icc->n); z.b = malloc(m + 9);
    memcpy(z.b, "perfil\0\0", 8);
    assert(compress(z.b + 8, &m, icc->b, (uLong)icc->n) == Z_OK);
    chunk(&o, "iCCP", z.b, m + 8); free(z.b);
  }
  m = compressBound((uLong)cru.n); z.b = malloc(m);
  assert(compress(z.b, &m, cru.b, (uLong)cru.n) == Z_OK);
  chunk(&o, "IDAT", z.b, m); chunk(&o, "IEND", "", 0);
  free(z.b); free(cru.b);
  return o;
}
static Buf jpeg(const Buf *icc) {
  struct jpeg_compress_struct c;
  struct jpeg_error_mgr e;
  unsigned char lin[N_COR * LADO * 3], *mem = NULL;
  unsigned long nm = 0;
  Buf o = { 0 };
  int x;
  for (x = 0; x < N_COR * LADO; x++) memcpy(lin + x * 3, COR[x / LADO], 3);
  c.err = jpeg_std_error(&e); jpeg_create_compress(&c); jpeg_mem_dest(&c, &mem, &nm);
  c.image_width = N_COR * LADO; c.image_height = LADO; c.input_components = 3; c.in_color_space = JCS_RGB;
  jpeg_set_defaults(&c); jpeg_set_quality(&c, 100, TRUE);
  c.comp_info[0].h_samp_factor = c.comp_info[0].v_samp_factor = 1;
  jpeg_start_compress(&c, TRUE);
  while (c.next_scanline < c.image_height) { JSAMPROW p = lin; jpeg_write_scanlines(&c, &p, 1); }
  jpeg_finish_compress(&c); jpeg_destroy_compress(&c);
  por(&o, mem, 2);
  if (icc) {   // em duas partes, a segunda antes da primeira
    size_t meio = 100;
    int k;
    for (k = 2; k >= 1; k--) {
      const unsigned char *d = icc->b + (k == 2 ? meio : 0);
      size_t n = k == 2 ? icc->n - meio : meio;
      unsigned char m[4] = { 0xFF, 0xE2, (n + 16) >> 8, n + 16 }, s[2] = { k, 2 };
      por(&o, m, 4); por(&o, "ICC_PROFILE", 12); por(&o, s, 2); por(&o, d, n);
    }
  }
  por(&o, mem + 2, nm - 2);
  free(mem);
  return o;
}
static Buf webp(const Buf *icc) {
  size_t (*cod)(const uint8_t *, int, int, int, uint8_t **) = NULL;
  void *h = dlopen("/opt/homebrew/lib/libwebp.7.dylib", RTLD_NOW);
  unsigned char px[N_COR * LADO * LADO * 4], x10[10] = { 0 };
  uint8_t *mem = NULL;
  size_t n;
  Buf o = { 0 };
  int i;
  if (!h) h = dlopen("libwebp.so.7", RTLD_NOW);
  if (h) cod = (size_t (*)(const uint8_t *, int, int, int, uint8_t **))dlsym(h, "WebPEncodeLosslessRGBA");
  if (!cod) return o;
  for (i = 0; i < N_COR * LADO * LADO; i++) { memcpy(px + i * 4, COR[i % (N_COR * LADO) / LADO], 3); px[i * 4 + 3] = 255; }
  n = cod(px, N_COR * LADO, LADO, N_COR * LADO * 4, &mem); assert(n > 12);
  por(&o, "RIFF\0\0\0\0WEBP", 12);
  if (icc) {
    x10[0] = 0x20; x10[4] = N_COR * LADO - 1; x10[7] = LADO - 1;
    por(&o, "VP8X", 4); le32t(&o, 10); por(&o, x10, 10);
    por(&o, "ICCP", 4); le32t(&o, (unsigned)icc->n); por(&o, icc->b, icc->n); if (icc->n & 1) por(&o, "", 1);
  }
  por(&o, mem + 12, n - 12);
  { unsigned t = (unsigned)o.n - 8; o.b[4] = t; o.b[5] = t >> 8; o.b[6] = t >> 16; o.b[7] = t >> 24; }
  return o;
}

static int falhas;
static void conferir(const char *nome, const Buf *arq, const unsigned char quer[N_COR][3], int tol) {
  char cam[600];
  int modo, ow, oh, i, k;
  FILE *f;
  snprintf(cam, sizeof cam, "%s/arte_icc.bin", getenv("TMPDIR") ? getenv("TMPDIR") : "/tmp");
  f = fopen(cam, "wb"); assert(f && fwrite(arq->b, 1, arq->n, f) == arq->n); fclose(f);
  for (modo = 0; modo < 2; modo++) {
    SDL_Surface *s = modo ? decodeArteArquivo(cam, 1024, &ow, &oh) : decodeArteMem(arq->b, arq->n, 1024, &ow, &oh), *c;
    int maior = 0;
    assert(s); c = SDL_ConvertSurfaceFormat(s, SDL_PIXELFORMAT_ABGR8888, 0); assert(c);
    for (i = 0; i < N_COR; i++) {
      const unsigned char *q = (unsigned char *)c->pixels + 8 * c->pitch + (i * LADO + 7) * 4;
      assert(q[3] == 255);
      for (k = 0; k < 3; k++) if (abs(q[k] - quer[i][k]) > maior) maior = abs(q[k] - quer[i][k]);
    }
    printf("%s %-34s %s: erro maximo %d\n", maior <= tol ? "ok   " : "FALHA", nome, modo ? "disco" : "bytes", maior);
    if (maior > tol) falhas++;
    SDL_FreeSurface(c); SDL_FreeSurface(s);
  }
  remove(cam);
}

int main(void) {
  Buf a = perfil(ADOBE, 0x0233, "RGB "), cmyk = perfil(ADOBE, 0x0233, "CMYK"), t;
  Buf (*FAZ[3])(const Buf *) = { jpeg, png, webp };
  static const char *NOME[3] = { "JPEG", "PNG", "WebP" };
  int i;
  assert(SDL_Init(0) == 0);
  for (i = 0; i < 3; i++) {
    char nome[64];
    int tol = i ? 1 : 3;   // JPEG perde 1 ou 2 codigos por conta propria
    t = FAZ[i](NULL);
    if (!t.b) { printf("pulado %s: sem codificador\n", NOME[i]); continue; }
    snprintf(nome, sizeof nome, "%s sem perfil", NOME[i]); conferir(nome, &t, COR, i ? 0 : 2); free(t.b);
    t = FAZ[i](&a); snprintf(nome, sizeof nome, "%s Adobe RGB vira sRGB", NOME[i]); conferir(nome, &t, LCMS, tol); free(t.b);
    t = FAZ[i](&cmyk); snprintf(nome, sizeof nome, "%s com perfil CMYK fica igual", NOME[i]); conferir(nome, &t, COR, i ? 0 : 2); free(t.b);
    t = FAZ[i](&a); t.b[i == 0 ? 2 + 4 + 14 + 170 : i == 1 ? 8 + 25 + 8 + 30 : 12 + 18 + 8 + 38] ^= 0xFF;   // perfil estragado
    snprintf(nome, sizeof nome, "%s com perfil estragado abre", NOME[i]);
    { int w, h; SDL_Surface *q = decodeArteMem(t.b, t.n, 1024, &w, &h); assert(q); SDL_FreeSurface(q); printf("ok    %s\n", nome); }
    free(t.b);
  }
  free(a.b); free(cmyk.b);
  if (falhas) { printf("%d falha(s)\n", falhas); return 1; }
  puts("arte com perfil ICC: PASS");
  return 0;
}
