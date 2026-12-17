// Kit de avatares v1 (OPa2d): compositor C99 por camadas 512x512 RGBA,
// leitura portatil via SDL_RWops e encoder PNG RFC-2083 via zlib.
#ifndef _POSIX_C_SOURCE
#define _POSIX_C_SOURCE 200809L
#endif

#include "avatar_kit.h"
#include "sdlcompat.h"
#include <SDL2/SDL_image.h>
#include <zlib.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#include <io.h>
#else
#include <unistd.h>
#endif

#ifdef SDL_PIXELFORMAT_RGBA32
#define AV_FMT_RGBA32 SDL_PIXELFORMAT_RGBA32
#elif SDL_BYTEORDER == SDL_BIG_ENDIAN
#define AV_FMT_RGBA32 SDL_PIXELFORMAT_RGBA8888
#else
#define AV_FMT_RGBA32 SDL_PIXELFORMAT_ABGR8888
#endif

#define AV_NCAMADAS 9

static const char *const AV_PARTES[AV_NCAMADAS] = {
  "back", "band", "skin", "hair", "brows", "face", "nose", "glasses", "phones"
};

static const NvLook AV_EXEMPLOS[AVATAR_KIT_EXEMPLOS_N] = {
  { 1, 0, 3, 3, 0, 1 },
  { 3, 1, 0, 1, 3, 0 },
  { 2, 2, 1, 2, 2, 2 },
  { 4, 3, 0, 0, 1, 0 },
  { 0, 0, 4, 1, 4, 0 },
  { 1, 1, 2, 2, 0, 1 },
  { 4, 2, 0, 3, 2, 0 },
  { 2, 3, 1, 2, 3, 2 },
};

static char dirArteAtual[512];

typedef struct {
  int id;
  SDL_Surface *surf;
} AvCamadaCache;

static char cacheDir[512];
static AvCamadaCache cacheCamadas[AV_NCAMADAS];

void avatar_kit_dir(const char *dirArte) {
  if (!dirArte || !dirArte[0]) {
    dirArteAtual[0] = 0;
    return;
  }
  snprintf(dirArteAtual, sizeof dirArteAtual, "%s", dirArte);
}

const char *avatar_kit_dir_atual(void) {
  return dirArteAtual;
}

int avatar_kit_valido(NvLook v) {
  return (unsigned)v.skin < (unsigned)AVATAR_KIT_SKIN_N &&
         (unsigned)v.cut < (unsigned)AVATAR_KIT_CUT_N &&
         (unsigned)v.hair < (unsigned)AVATAR_KIT_HAIR_N &&
         (unsigned)v.gear < (unsigned)AVATAR_KIT_GEAR_N &&
         (unsigned)v.accent < (unsigned)AVATAR_KIT_ACCENT_N &&
         (unsigned)v.face < (unsigned)AVATAR_KIT_FACE_N;
}

NvLook avatar_kit_exemplo(int idx) {
  int m = idx % AVATAR_KIT_EXEMPLOS_N;
  if (m < 0) m += AVATAR_KIT_EXEMPLOS_N;
  return AV_EXEMPLOS[m];
}

static void resolverIds(NvLook v, int ids[AV_NCAMADAS]) {
  ids[0] = v.cut == 2 ? v.hair : -1;
  ids[1] = (v.gear & 1) ? v.accent : -1;
  ids[2] = v.skin;
  ids[3] = v.cut * 5 + (v.cut == 3 ? v.accent : v.hair);
  ids[4] = v.hair;
  ids[5] = v.face;
  ids[6] = v.skin;
  ids[7] = (v.gear & 2) ? 0 : -1;
  ids[8] = (v.gear & 1) ? v.accent : -1;
}

// Blending Porter-Duff source-over exato em straight RGBA.
// Nunca usar SDL_BlitSurface aqui (escurece bordas semitransparentes).
static void comporSobre(SDL_Surface *dst, const SDL_Surface *src) {
  for (int y = 0; y < AVATAR_KIT_LADO; y++) {
    Uint8 *d = (Uint8 *)dst->pixels + (size_t)y * (size_t)dst->pitch;
    const Uint8 *s = (const Uint8 *)src->pixels + (size_t)y * (size_t)src->pitch;
    for (int x = 0; x < AVATAR_KIT_LADO; x++, d += 4, s += 4) {
      if (!s[3]) continue;
      unsigned a = (unsigned)s[3] * 255u;
      unsigned b = (unsigned)d[3] * (255u - (unsigned)s[3]);
      unsigned w = a + b;
      for (int j = 0; j < 3; j++)
        d[j] = (Uint8)((s[j] * a + d[j] * b + w / 2u) / w);
      d[3] = (Uint8)((w + 127u) / 255u);
    }
  }
}

static SDL_Surface *carregarCamada(const char *dir, const char *parte, int id) {
  char path[1024];
  int n = snprintf(path, sizeof path, "%s/avatares-v1/layers/%s-%d.png", dir, parte, id);
  if (n < 0 || (size_t)n >= sizeof path) return NULL;
  SDL_RWops *rw = SDL_RWFromFile(path, "rb");
  if (!rw) return NULL;
  SDL_Surface *raw = IMG_Load_RW(rw, 1);
  if (!raw) return NULL;
  if (raw->w != AVATAR_KIT_LADO || raw->h != AVATAR_KIT_LADO) {
    SDL_FreeSurface(raw);
    return NULL;
  }
  if (raw->format && raw->format->format == AV_FMT_RGBA32) return raw;
  SDL_Surface *conv = SDL_ConvertSurfaceFormat(raw, AV_FMT_RGBA32, 0);
  SDL_FreeSurface(raw);
  return conv;
}

static SDL_Surface *criarTelaLimpa(void) {
  SDL_Surface *out = nv_superficie(0, AVATAR_KIT_LADO, AVATAR_KIT_LADO, 32, AV_FMT_RGBA32);
  if (!out) return NULL;
  if (SDL_FillRect(out, NULL, 0) != 0) {
    SDL_FreeSurface(out);
    return NULL;
  }
  return out;
}

SDL_Surface *avatar_kit_compor(const char *dirArte, NvLook v) {
  const char *dir = dirArte ? dirArte : dirArteAtual;
  if (!dir || !dir[0] || !avatar_kit_valido(v)) return NULL;
  int ids[AV_NCAMADAS];
  resolverIds(v, ids);
  SDL_Surface *out = criarTelaLimpa();
  if (!out) return NULL;
  for (int i = 0; i < AV_NCAMADAS; i++) {
    if (ids[i] < 0) continue;
    SDL_Surface *camada = carregarCamada(dir, AV_PARTES[i], ids[i]);
    if (!camada) {
      SDL_FreeSurface(out);
      return NULL;
    }
    comporSobre(out, camada);
    SDL_FreeSurface(camada);
  }
  return out;
}

void avatar_kit_liberar_cache(void) {
  for (int i = 0; i < AV_NCAMADAS; i++) {
    if (cacheCamadas[i].surf) {
      SDL_FreeSurface(cacheCamadas[i].surf);
      cacheCamadas[i].surf = NULL;
    }
    cacheCamadas[i].id = -1;
  }
  cacheDir[0] = 0;
}

SDL_Surface *avatar_kit_compor_cache(const char *dirArte, NvLook v) {
  const char *dir = dirArte ? dirArte : dirArteAtual;
  if (!dir || !dir[0] || !avatar_kit_valido(v)) return NULL;
  if (strlen(dir) >= sizeof cacheDir) return avatar_kit_compor(dir, v);
  if (strcmp(cacheDir, dir) != 0) {
    avatar_kit_liberar_cache();
    snprintf(cacheDir, sizeof cacheDir, "%s", dir);
  }
  int ids[AV_NCAMADAS];
  resolverIds(v, ids);
  SDL_Surface *out = criarTelaLimpa();
  if (!out) return NULL;
  for (int i = 0; i < AV_NCAMADAS; i++) {
    if (ids[i] < 0) continue;
    if (!cacheCamadas[i].surf || cacheCamadas[i].id != ids[i]) {
      SDL_Surface *nova = carregarCamada(dir, AV_PARTES[i], ids[i]);
      if (!nova) {
        SDL_FreeSurface(out);
        return NULL;
      }
      if (cacheCamadas[i].surf) SDL_FreeSurface(cacheCamadas[i].surf);
      cacheCamadas[i].surf = nova;
      cacheCamadas[i].id = ids[i];
    }
    comporSobre(out, cacheCamadas[i].surf);
  }
  return out;
}

static void escreverBe32(Uint8 dst[4], uint32_t v) {
  dst[0] = (Uint8)((v >> 24) & 255u);
  dst[1] = (Uint8)((v >> 16) & 255u);
  dst[2] = (Uint8)((v >> 8) & 255u);
  dst[3] = (Uint8)(v & 255u);
}

static int escreverChunkPng(FILE *f, const char tipo[4], const Uint8 *dados, uint32_t tam) {
  Uint8 cab[4];
  escreverBe32(cab, tam);
  if (fwrite(cab, 1, 4, f) != 4) return -1;
  if (fwrite(tipo, 1, 4, f) != 4) return -1;
  if (tam > 0 && fwrite(dados, 1, tam, f) != tam) return -1;
  uLong crc = crc32(0L, Z_NULL, 0);
  crc = crc32(crc, (const Bytef *)tipo, 4u);
  if (tam > 0) crc = crc32(crc, (const Bytef *)dados, (uInt)tam);
  Uint8 crcBuf[4];
  escreverBe32(crcBuf, (uint32_t)crc);
  if (fwrite(crcBuf, 1, 4, f) != 4) return -1;
  return 0;
}

int avatar_kit_salvar_png(const SDL_Surface *s, const char *caminho) {
  static const Uint8 ASSINATURA[8] = { 137, 80, 78, 71, 13, 10, 26, 10 };
  if (!s || !caminho || !caminho[0] || !s->pixels || s->w <= 0 || s->h <= 0) return -1;
  if (s->w > 16384 || s->h > 16384) return -1;

  SDL_Surface *conv = NULL;
  const SDL_Surface *src = s;
  if (!s->format || s->format->format != AV_FMT_RGBA32) {
    conv = SDL_ConvertSurfaceFormat((SDL_Surface *)s, AV_FMT_RGBA32, 0);
    if (!conv) return -1;
    src = conv;
  }

  size_t linhaBytes = 1u + (size_t)src->w * 4u;
  size_t brutoTam = (size_t)src->h * linhaBytes;
  Uint8 *bruto = (Uint8 *)malloc(brutoTam);
  if (!bruto) {
    if (conv) SDL_FreeSurface(conv);
    return -1;
  }

  for (int y = 0; y < src->h; y++) {
    Uint8 *dst = bruto + (size_t)y * linhaBytes;
    const Uint8 *px = (const Uint8 *)src->pixels + (size_t)y * (size_t)src->pitch;
    dst[0] = 0; // Filtro PNG 0 (None)
    memcpy(dst + 1, px, (size_t)src->w * 4u);
  }
  if (conv) {
    SDL_FreeSurface(conv);
    conv = NULL;
  }

  uLongf compTam = compressBound((uLong)brutoTam);
  Uint8 *comp = (Uint8 *)malloc((size_t)compTam);
  if (!comp) {
    free(bruto);
    return -1;
  }

  int zrc = compress2(comp, &compTam, bruto, (uLong)brutoTam, 6);
  free(bruto);
  if (zrc != Z_OK) {
    free(comp);
    return -1;
  }

  FILE *f = fopen(caminho, "wb");
  if (!f) {
    free(comp);
    return -1;
  }

  Uint8 ihdr[13];
  escreverBe32(ihdr, (uint32_t)s->w);
  escreverBe32(ihdr + 4, (uint32_t)s->h);
  ihdr[8] = 8;  // 8 bits por canal
  ihdr[9] = 6;  // Color type 6 (Truecolour with alpha = RGBA)
  ihdr[10] = 0; // Deflate
  ihdr[11] = 0; // Adaptive filtering
  ihdr[12] = 0; // No interlace

  int ok = (fwrite(ASSINATURA, 1, sizeof ASSINATURA, f) == sizeof ASSINATURA) &&
           (escreverChunkPng(f, "IHDR", ihdr, (uint32_t)sizeof ihdr) == 0) &&
           (escreverChunkPng(f, "IDAT", comp, (uint32_t)compTam) == 0) &&
           (escreverChunkPng(f, "IEND", NULL, 0u) == 0);
  free(comp);

  if (ok) ok = (fflush(f) == 0);
#ifdef _WIN32
  if (ok) ok = (_commit(_fileno(f)) == 0);
#elif !defined(__EMSCRIPTEN__)
  if (ok) {
    int fd = fileno(f);
    ok = (fd >= 0 && fsync(fd) == 0);
  }
#endif
  if (fclose(f) != 0) ok = 0;
  if (!ok) {
    remove(caminho);
    return -1;
  }
  return 0;
}
