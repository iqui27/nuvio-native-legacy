// Fuzz do leitor de perfil ICC (coricc.h): o arquivo vem da rede. Muta, corta e
// embaralha JPEG, PNG e WebP com perfil; vale nao ler fora, nao estourar conta e
// nao alocar sem teto (ASan/UBSan). Semente fixa: a mesma sequencia em toda rodada.
#include "../src/coricc.h"
#include <assert.h>

int SDL_SetPaletteColors(SDL_Palette *p, const SDL_Color *c, int i, int n) { (void)p; (void)c; (void)i; (void)n; return 0; }
int SDL_LockSurface(SDL_Surface *s) { (void)s; return 0; }
void SDL_UnlockSurface(SDL_Surface *s) { (void)s; }

static uint32_t sorte = 2463534242u;
static uint32_t rnd(void) { sorte ^= sorte << 13; sorte ^= sorte >> 17; sorte ^= sorte << 5; return sorte; }
static void be(unsigned char *p, uint32_t v) { p[0] = v >> 24; p[1] = v >> 16; p[2] = v >> 8; p[3] = v; }

static size_t perfil(unsigned char *p, int para) {
  static const char *T[7] = { "rXYZ", "gXYZ", "bXYZ", "rTRC", "gTRC", "bTRC", "cicp" };
  static const uint32_t C[9] = { 0x9c18, 0x4fa5, 0x4fc, 0x348d, 0xa02c, 0xf95, 0x2631, 0x102f, 0xbe9b };
  size_t n = 132 + 7 * 12;
  int i, k;
  memset(p, 0, 600);
  memcpy(p + 12, "mntrRGB XYZ ", 12); memcpy(p + 36, "acsp", 4); be(p + 128, 7);
  for (i = 0; i < 7; i++) {
    size_t t = i < 3 ? 20 : i == 6 ? 12 : para ? 40 : 12 + 2 * 16;
    memcpy(p + 132 + i * 12, T[i], 4); be(p + 136 + i * 12, (uint32_t)n); be(p + 140 + i * 12, (uint32_t)t);
    if (i < 3) { memcpy(p + n, "XYZ ", 4); for (k = 0; k < 3; k++) be(p + n + 8 + k * 4, C[i * 3 + k]); }
    else if (i == 6) memcpy(p + n, "cicp\0\0\0\0\1\15\0\1", 12);
    else if (para) {
      static const uint32_t P[7] = { 0x26666, 0xf2a7, 0xd59, 0x13d0, 0xa5b, 0, 0 };
      memcpy(p + n, "para", 4); p[n + 9] = (unsigned char)(para - 1);
      for (k = 0; k < 7; k++) be(p + n + 12 + k * 4, P[k]);
    } else {
      memcpy(p + n, "curv", 4); be(p + n + 8, 16);
      for (k = 0; k < 16; k++) { p[n + 12 + k * 2] = (unsigned char)(k * k); }
    }
    n += t;
  }
  be(p, (uint32_t)n);
  return n;
}
static size_t embrulhar(int tipo, const unsigned char *p, size_t n, unsigned char *o) {
  size_t t = 0;
  if (tipo == 0) {
    memcpy(o, "\xff\xd8\xff\xe0\0\4ab\xff\xe2", 10); t = 10;
    o[t] = (unsigned char)((n + 16) >> 8); o[t + 1] = (unsigned char)(n + 16);
    memcpy(o + t + 2, "ICC_PROFILE\0\1\1", 14); memcpy(o + t + 16, p, n); t += 16 + n;
    memcpy(o + t, "\xff\xda\0\2", 4); return t + 4;
  }
  if (tipo == 1) {
    uLongf m = 2000;
    memcpy(o, "\x89PNG\r\n\x1a\n\0\0\0\15IHDR", 16); memset(o + 16, 0, 17); t = 33;
    assert(compress(o + t + 11, &m, p, (uLong)n) == Z_OK);
    be(o + t, (uint32_t)m + 3); memcpy(o + t + 4, "iCCP", 4); memcpy(o + t + 8, "a\0\0", 3);
    memset(o + t + 11 + m, 0, 16); return t + 11 + m + 16;
  }
  memcpy(o, "RIFF\0\0\0\0WEBPVP8X\12\0\0\0", 20); memset(o + 20, 0, 10); o[20] = 0x20;
  memcpy(o + 30, "ICCP", 4); o[34] = (unsigned char)n; o[35] = (unsigned char)(n >> 8); o[36] = o[37] = 0;
  memcpy(o + 38, p, n); return 38 + n;
}

static long lidos, montados;
static void provar(const unsigned char *b, size_t n) {
  // Bloco do tamanho exato: um byte alem e o ASan acusa.
  unsigned char *c = malloc(n ? n : 1), px[3 * 7 + 4 * 3];
  size_t t = 0;
  CiFonte a = { c, n, NULL };
  unsigned char *p;
  memcpy(c, b, n);
  if ((p = ciPerfil(&a, &t)) != NULL) {
    CorIcc *k = malloc(sizeof *k);
    lidos++;
    assert(t <= CI_PERFIL_MAX);
    if (ciMontar(p, t, k)) {
      SDL_PixelFormat f; SDL_Surface s; int i;
      montados++;
      memset(&f, 0, sizeof f); memset(&s, 0, sizeof s);
      f.BytesPerPixel = 3; f.Gshift = 8; f.Bshift = 16;
      s.format = &f; s.w = 7; s.h = 1; s.pitch = 21; s.pixels = px;
      for (i = 0; i < 21; i++) px[i] = (unsigned char)rnd();
      assert(ciAplicar(k, &s));
    }
    free(k); free(p);
  }
  free(c);
}

int main(void) {
  (void)ciConverter;   // a ponta que o app usa; aqui as partes sao provadas uma a uma
  static unsigned char p[600], m[600], arq[4096], x[4096];
  long i, total = 0;
  int tipo, para;
  for (para = 0; para < 6; para++) for (tipo = 0; tipo < 3; tipo++) {
    size_t n = perfil(p, para), t = embrulhar(tipo, p, n, arq), k;
    long antes = lidos;
    CorIcc *c = malloc(sizeof *c);
    if (para == 0 || para == 4) assert(ciMontar(p, n, c));
    free(c);
    provar(arq, t); assert(lidos == antes + 1);
    for (k = 0; k <= t; k++) { provar(arq, k); total++; }         // cortado em todo ponto
    for (i = 0; i < 60000; i++, total++) {
      int q = 1 + (int)(rnd() % 6);
      if (i & 1) {                                                 // estraga o perfil e embrulha certo
        memcpy(m, p, n);
        while (q--) {
          size_t o = rnd() % n;
          if (rnd() & 1) m[o] = (unsigned char)rnd();
          else { static const uint32_t R[6] = { 0, 1, 0x7fffffff, 0x80000000u, 0xffffffffu, 0xfffffff0u }; if (o + 4 <= n) be(m + (o & ~(size_t)3), R[rnd() % 6]); }
        }
        k = embrulhar(tipo, m, n, x);
      } else {                                                     // estraga o arquivo
        memcpy(x, arq, t); k = t;
        while (q--) x[rnd() % t] = (unsigned char)rnd();
        if (!(rnd() & 7)) k = rnd() % (t + 1);
      }
      provar(x, k);
    }
  }
  // zip-bomba: 20 MB de zeros num iCCP que declara 1 MB no perfil.
  { size_t g = 20u << 20; uLongf z = compressBound((uLong)g); unsigned char *cru = calloc(1, g), *b = malloc(z + 64); size_t t;
    be(cru, CI_PERFIL_MAX);
    t = embrulhar(1, p, 200, b);
    assert(compress(b + 44, &z, cru, (uLong)g) == Z_OK); be(b + 33, (uint32_t)z + 3); memset(b + 44 + z, 0, 16);
    (void)t; provar(b, 44 + z + 16); free(cru); free(b); }
  printf("perfil ICC: %ld arquivos hostis, %ld perfis lidos, %ld convertidos, nenhum acesso fora\n", total, lidos, montados);
  assert(montados > 1000);
  return 0;
}
