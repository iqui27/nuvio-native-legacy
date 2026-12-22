// Testes unitarios do Kit de Avatares v1 (src/avatar_kit.c):
// - 54 camadas PNG 512x512 presentes e validas;
// - 8 exemplos OPa2d: composicao sem cache vs cache bit-exata;
// - Paridade vs examples/0..7.png sobre branco e preto (MAE < 1.0/255 por canal);
// - Round-trip do encoder PNG zlib (0 pixels diferentes RGBA);
// - Indices invalidos e diretorios inexistentes retornam NULL sem crash.
#include "avatar_kit.h"
#include <SDL2/SDL.h>
#include <SDL2/SDL_image.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef SDL_PIXELFORMAT_RGBA32
#define TEST_RGBA32 SDL_PIXELFORMAT_RGBA32
#elif SDL_BYTEORDER == SDL_BIG_ENDIAN
#define TEST_RGBA32 SDL_PIXELFORMAT_RGBA8888
#else
#define TEST_RGBA32 SDL_PIXELFORMAT_ABGR8888
#endif

static int falhas = 0;

#define EXIGIR(cond, ...) do { \
  if (!(cond)) { \
    fprintf(stderr, "FAIL (%s:%d): ", __FILE__, __LINE__); \
    fprintf(stderr, __VA_ARGS__); \
    fprintf(stderr, "\n"); \
    falhas++; \
  } \
} while (0)

static SDL_Surface *carregarRgba(const char *path) {
  SDL_RWops *rw = SDL_RWFromFile(path, "rb");
  if (!rw) return NULL;
  SDL_Surface *raw = IMG_Load_RW(rw, 1);
  if (!raw) return NULL;
  if (raw->format && raw->format->format == TEST_RGBA32) return raw;
  SDL_Surface *conv = SDL_ConvertSurfaceFormat(raw, TEST_RGBA32, 0);
  SDL_FreeSurface(raw);
  return conv;
}

static size_t contarPixelsDiferentes(const SDL_Surface *a, const SDL_Surface *b) {
  if (!a || !b || a->w != b->w || a->h != b->h) return (size_t)-1;
  size_t diff = 0;
  for (int y = 0; y < a->h; y++) {
    const Uint8 *pa = (const Uint8 *)a->pixels + (size_t)y * (size_t)a->pitch;
    const Uint8 *pb = (const Uint8 *)b->pixels + (size_t)y * (size_t)b->pitch;
    for (int x = 0; x < a->w; x++, pa += 4, pb += 4) {
      if (pa[0] != pb[0] || pa[1] != pb[1] || pa[2] != pb[2] || pa[3] != pb[3]) diff++;
    }
  }
  return diff;
}

static double maeSobreFundo(const SDL_Surface *a, const SDL_Surface *b, unsigned bg) {
  double soma[3] = { 0.0, 0.0, 0.0 };
  double n = (double)a->w * (double)a->h;
  for (int y = 0; y < a->h; y++) {
    const Uint8 *pa = (const Uint8 *)a->pixels + (size_t)y * (size_t)a->pitch;
    const Uint8 *pb = (const Uint8 *)b->pixels + (size_t)y * (size_t)b->pitch;
    for (int x = 0; x < a->w; x++, pa += 4, pb += 4) {
      for (int c = 0; c < 3; c++) {
        int va = (int)((pa[c] * (unsigned)pa[3] + bg * (255u - (unsigned)pa[3]) + 127u) / 255u);
        int vb = (int)((pb[c] * (unsigned)pb[3] + bg * (255u - (unsigned)pb[3]) + 127u) / 255u);
        soma[c] += fabs((double)(va - vb));
      }
    }
  }
  double m = soma[0] / n;
  if (soma[1] / n > m) m = soma[1] / n;
  if (soma[2] / n > m) m = soma[2] / n;
  return m;
}

static void testar54Camadas(const char *dirArte) {
  static const struct { const char *parte; int n; } specs[] = {
    { "back", 5 }, { "band", 5 }, { "skin", 5 }, { "hair", 20 },
    { "brows", 5 }, { "face", 3 }, { "nose", 5 }, { "glasses", 1 }, { "phones", 5 }
  };
  int total = 0;
  for (size_t i = 0; i < sizeof specs / sizeof specs[0]; i++) {
    for (int id = 0; id < specs[i].n; id++) {
      char path[1024];
      snprintf(path, sizeof path, "%s/avatares-v1/layers/%s-%d.png", dirArte, specs[i].parte, id);
      SDL_Surface *s = carregarRgba(path);
      EXIGIR(s != NULL, "camada ausente ou invalida: %s", path);
      if (s) {
        EXIGIR(s->w == 512 && s->h == 512, "dimensao inesperada em %s: %dx%d", path, s->w, s->h);
        int temTransp = 0, temOpaco = 0;
        for (int y = 0; y < s->h; y++) {
          const Uint8 *p = (const Uint8 *)s->pixels + (size_t)y * (size_t)s->pitch;
          for (int x = 0; x < s->w; x++, p += 4) {
            if (p[3] == 0) temTransp = 1;
            if (p[3] > 0) temOpaco = 1;
          }
        }
        EXIGIR(temTransp && temOpaco, "alfa inesperado em %s (transp=%d opaco=%d)", path, temTransp, temOpaco);
        SDL_FreeSurface(s);
      }
      total++;
    }
  }
  EXIGIR(total == 54, "esperadas 54 camadas, verificado %d", total);
  printf("ok  54 camadas PNG 512x512 RGBA verificadas\n");
}

static void testarExemplosERoundTrip(const char *dirArte, const char *dirTmp, const char *dirRef) {
  int comparadosRef = 0;
  avatar_kit_dir(dirArte);
  EXIGIR(strcmp(avatar_kit_dir_atual(), dirArte) == 0, "avatar_kit_dir_atual divergente");

  for (int i = 0; i < AVATAR_KIT_EXEMPLOS_N; i++) {
    NvLook v = avatar_kit_exemplo(i);
    EXIGIR(avatar_kit_valido(v) == 1, "exemplo %d invalido", i);

    SDL_Surface *direto = avatar_kit_compor(NULL, v);
    SDL_Surface *cacheado = avatar_kit_compor_cache(NULL, v);
    EXIGIR(direto != NULL, "avatar_kit_compor falhou no exemplo %d", i);
    EXIGIR(cacheado != NULL, "avatar_kit_compor_cache falhou no exemplo %d", i);

    if (direto && cacheado) {
      size_t dCache = contarPixelsDiferentes(direto, cacheado);
      EXIGIR(dCache == 0, "exemplo %d: cacheado difere do direto em %zu pixels", i, dCache);

      char outPng[1024];
      snprintf(outPng, sizeof outPng, "%s/exemplo-%d.png", dirTmp, i);
      int rc = avatar_kit_salvar_png(direto, outPng);
      EXIGIR(rc == 0, "avatar_kit_salvar_png falhou no exemplo %d", i);

      SDL_Surface *lido = carregarRgba(outPng);
      EXIGIR(lido != NULL, "IMG_Load falhou ao reler %s", outPng);
      if (lido) {
        size_t dPng = contarPixelsDiferentes(direto, lido);
        EXIGIR(dPng == 0, "exemplo %d: round-trip PNG zlib diferiu em %zu pixels", i, dPng);

        if (dirRef && dirRef[0]) {
          char refPng[1024];
          snprintf(refPng, sizeof refPng, "%s/%d.png", dirRef, i);
          SDL_Surface *ref = carregarRgba(refPng);
          if (ref) {
            double maeBranco = maeSobreFundo(lido, ref, 255u);
            double maePreto = maeSobreFundo(lido, ref, 0u);
            printf("ok  exemplo %d [%d,%d,%d,%d,%d,%d]: MAE branco=%.4f/255 preto=%.4f/255\n",
                   i, v.skin, v.cut, v.hair, v.gear, v.accent, v.face, maeBranco, maePreto);
            EXIGIR(maeBranco < 1.0, "exemplo %d MAE branco=%.4f >= 1.0", i, maeBranco);
            EXIGIR(maePreto < 1.0, "exemplo %d MAE preto=%.4f >= 1.0", i, maePreto);
            SDL_FreeSurface(ref);
            comparadosRef++;
          }
        }
        SDL_FreeSurface(lido);
      }
    }
    SDL_FreeSurface(direto);
    SDL_FreeSurface(cacheado);
  }

  // Testar modulo negativo e acima de 7 em avatar_kit_exemplo.
  NvLook exNeg = avatar_kit_exemplo(-1);
  NvLook ex7 = avatar_kit_exemplo(7);
  EXIGIR(memcmp(&exNeg, &ex7, sizeof(NvLook)) == 0, "avatar_kit_exemplo(-1) deve bater com exemplo 7");

  // Segunda passagem no cache incremental (alterando apenas um campo por vez).
  NvLook base = avatar_kit_exemplo(0);
  for (int face = 0; face < AVATAR_KIT_FACE_N; face++) {
    base.face = face;
    SDL_Surface *a = avatar_kit_compor(dirArte, base);
    SDL_Surface *b = avatar_kit_compor_cache(dirArte, base);
    EXIGIR(a && b && contarPixelsDiferentes(a, b) == 0, "cache incremental divergiu em face=%d", face);
    SDL_FreeSurface(a);
    SDL_FreeSurface(b);
  }
  avatar_kit_liberar_cache();

  if (dirRef && dirRef[0]) {
    EXIGIR(comparadosRef == AVATAR_KIT_EXEMPLOS_N,
           "esperados 8 exemplos comparados em %s, achou %d", dirRef, comparadosRef);
  }
  printf("ok  8 exemplos OPa2d: direto==cacheado e round-trip PNG zlib bit-exato (0 diffs)\n");
}

static void testarVariantes(const char *dirArte) {
  NvLook v = { 0, 2, 0, 3, 0, 1 };
  int *campos[] = { &v.skin, &v.hair, &v.accent, &v.cut };
  const int n[] = { AVATAR_KIT_SKIN_N, AVATAR_KIT_HAIR_N, AVATAR_KIT_ACCENT_N, AVATAR_KIT_CUT_N };
  for (int i = 0; i < 4; i++) {
    SDL_Surface *anterior = NULL;
    for (int j = 0; j < n[i]; j++) {
      *campos[i] = j;
      SDL_Surface *direto = avatar_kit_compor(dirArte, v);
      SDL_Surface *cache = avatar_kit_compor_cache(dirArte, v);
      EXIGIR(direto && cache && contarPixelsDiferentes(direto, cache) == 0,
             "variante %d/%d divergiu com cache", i, j);
      if (anterior && direto)
        EXIGIR(contarPixelsDiferentes(anterior, direto) > 0, "variante repetida %d/%d", i, j);
      SDL_FreeSurface(anterior);
      SDL_FreeSurface(cache);
      anterior = direto;
    }
    SDL_FreeSurface(anterior);
  }
  avatar_kit_liberar_cache();
}

static void testarInvalidos(const char *dirArte, const char *dirTmp) {
  static const NvLook invalidos[] = {
    { -1, 0, 0, 0, 0, 0 },
    {  AVATAR_KIT_SKIN_N, 0, 0, 0, 0, 0 },
    {  0, AVATAR_KIT_CUT_N, 0, 0, 0, 0 },
    {  0, -1, 0, 0, 0, 0 },
    {  0, 0, AVATAR_KIT_HAIR_N, 0, 0, 0 },
    {  0, 0, 0, 4, 0, 0 },
    {  0, 0, 0, 0, AVATAR_KIT_ACCENT_N, 0 },
    {  0, 0, 0, 0, 0, 3 },
  };
  for (size_t i = 0; i < sizeof invalidos / sizeof invalidos[0]; i++) {
    EXIGIR(avatar_kit_valido(invalidos[i]) == 0, "invalido[%zu] aceito", i);
    EXIGIR(avatar_kit_compor(dirArte, invalidos[i]) == NULL, "compor aceitou invalido[%zu]", i);
    EXIGIR(avatar_kit_compor_cache(dirArte, invalidos[i]) == NULL, "compor_cache aceitou invalido[%zu]", i);
  }

  // Diretorio ausente (ex.: TPK .so-only sem avatares-v1/) -> NULL limpo sem crash.
  NvLook ok = avatar_kit_exemplo(0);
  EXIGIR(avatar_kit_compor("/dev/shm/dir-inexistente-avatares-v1", ok) == NULL,
         "compor deveria falhar em dir inexistente");
  EXIGIR(avatar_kit_compor_cache("/dev/shm/dir-inexistente-avatares-v1", ok) == NULL,
         "compor_cache deveria falhar em dir inexistente");

  avatar_kit_dir("");
  EXIGIR(avatar_kit_compor(NULL, ok) == NULL, "compor deveria falhar com dir vazio");

  // Salvar PNG com parametros invalidos -> -1 limpo.
  EXIGIR(avatar_kit_salvar_png(NULL, "/dev/shm/nao.png") == -1, "salvar_png aceitou NULL");
  char badPath[1024];
  snprintf(badPath, sizeof badPath, "%s/sub-nao-existe/x.png", dirTmp);
  SDL_Surface *s = avatar_kit_compor(dirArte, ok);
  EXIGIR(s != NULL, "compor falhou ao preparar teste de erro PNG");
  if (s) {
    EXIGIR(avatar_kit_salvar_png(s, badPath) == -1, "salvar_png aceitou caminho inexistente");
    SDL_FreeSurface(s);
  }
  avatar_kit_liberar_cache();
  printf("ok  indices invalidos e diretorios ausentes rejeitados sem crash\n");
}

int main(int argc, char **argv) {
  const char *dirArte = argc > 1 ? argv[1] : "deploy/app/art";
  const char *dirTmp  = argc > 2 ? argv[2] : "/dev/shm";
  const char *dirRef  = argc > 3 ? argv[3] : "";

  if ((IMG_Init(IMG_INIT_PNG) & IMG_INIT_PNG) != IMG_INIT_PNG) {
    fprintf(stderr, "IMG_Init(PNG) falhou: %s\n", IMG_GetError());
    return 2;
  }

  testar54Camadas(dirArte);
  testarExemplosERoundTrip(dirArte, dirTmp, dirRef);
  testarVariantes(dirArte);
  testarInvalidos(dirArte, dirTmp);

  IMG_Quit();
  if (falhas > 0) {
    fprintf(stderr, "avatar_kit: %d falha(s)\n", falhas);
    return 1;
  }
  printf("avatar_kit: tudo ok\n");
  return 0;
}
