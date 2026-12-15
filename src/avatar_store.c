// Persistencia atomica de avatares v1 + cache GL por slot de perfil (<= 8).
#ifndef _POSIX_C_SOURCE
#define _POSIX_C_SOURCE 200809L
#endif

#include "avatar_store.h"
#include "dados.h"
#include "perfis.h"
#include "sessao.h"
#include <inttypes.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#ifdef _WIN32
#include <io.h>
#include <windows.h>
#else
#include <unistd.h>
#endif

#ifndef NV_AVATAR_STORE_SEM_GL
#include <SDL2/SDL_image.h>
#ifdef SDL_PIXELFORMAT_RGBA32
#define AV_STORE_RGBA32 SDL_PIXELFORMAT_RGBA32
#elif SDL_BYTEORDER == SDL_BIG_ENDIAN
#define AV_STORE_RGBA32 SDL_PIXELFORMAT_RGBA8888
#else
#define AV_STORE_RGBA32 SDL_PIXELFORMAT_ABGR8888
#endif
#endif

static char dirTeste[512];
static char contaTeste[128];
static unsigned seqTmp = 0;

#ifndef NV_AVATAR_STORE_SEM_GL
typedef struct {
  char contaHex[17];
  unsigned geracao;
  unsigned ctxGeracao;
  GLuint tex;
  int estado; // 0 = vazio, 1 = carregado, -1 = ausente (cache negativo)
} AvStoreSlot;

static AvStoreSlot slots[CONTA_PERFIL_MAX];
static unsigned cacheGeracao = 1;
#endif

static const char *contaAtual(void) {
  if (contaTeste[0]) return contaTeste;
  const char *dono = perfis_dono();
  if (dono && dono[0]) return dono;
  const char *usr = sessao_usuario();
  if (usr && usr[0]) return usr;
  return "local";
}

// FNV-1a 64-bit em 16 digitos hexadecimais minusculos.
static void calcularContaHex(char out[17]) {
  const char *src = contaAtual();
  uint64_t h = 14695981039346656037ULL;
  for (const unsigned char *p = (const unsigned char *)src; *p; p++) {
    h ^= (uint64_t)(*p);
    h *= 1099511628211ULL;
  }
  snprintf(out, 17, "%016" PRIx64, h);
}

static const char *dirBaseAtual(void) {
  if (dirTeste[0]) return dirTeste;
  const char *d = dados_dir();
  return (d && d[0]) ? d : "";
}

static int indiceValido(int indice) {
  return indice >= 1 && indice <= CONTA_PERFIL_MAX;
}

static int montarNomeArquivo(int indice, const char *ext, char *dst, size_t tam) {
  if (!indiceValido(indice) || !ext || !dst || tam == 0) return 0;
  char contaHex[17];
  calcularContaHex(contaHex);
  int n = snprintf(dst, tam, "avatar-v1-%s-p%d.%s", contaHex, indice, ext);
  return n > 0 && (size_t)n < tam;
}

static int montarCaminhoArquivo(int indice, const char *ext, char *dst, size_t tam) {
  const char *base = dirBaseAtual();
  char nome[96];
  if (!base[0] || !montarNomeArquivo(indice, ext, nome, sizeof nome)) return 0;
  int n = snprintf(dst, tam, "%s/%s", base, nome);
  return n > 0 && (size_t)n < tam;
}

static int renomearAtomico(const char *origem, const char *destino) {
#ifdef _WIN32
  return MoveFileExA(origem, destino,
                     MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH) ? 0 : -1;
#else
  return rename(origem, destino);
#endif
}

static int copiarArquivoAtomico(const char *origem, const char *destino) {
  FILE *in = fopen(origem, "rb");
  if (!in) return -1;
  FILE *out = fopen(destino, "wb");
  if (!out) {
    fclose(in);
    return -1;
  }
  unsigned char buf[4096];
  int ok = 1;
  for (;;) {
    size_t lidos = fread(buf, 1, sizeof buf, in);
    if (lidos > 0 && fwrite(buf, 1, lidos, out) != lidos) {
      ok = 0;
      break;
    }
    if (lidos < sizeof buf) {
      if (ferror(in)) ok = 0;
      break;
    }
  }
  fclose(in);
  if (ok) ok = (fflush(out) == 0);
#ifdef _WIN32
  if (ok) ok = (_commit(_fileno(out)) == 0);
#elif !defined(__EMSCRIPTEN__)
  if (ok) {
    int fd = fileno(out);
    ok = (fd >= 0 && fsync(fd) == 0);
  }
#endif
  if (fclose(out) != 0) ok = 0;
  if (!ok) {
    remove(destino);
    return -1;
  }
  return 0;
}

static int prepararTextoAtomico(const char *tmp, const char *conteudo) {
  FILE *f = fopen(tmp, "wb");
  if (!f) return -1;
  size_t len = strlen(conteudo);
  int ok = (fwrite(conteudo, 1, len, f) == len) && (fflush(f) == 0);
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
    remove(tmp);
    return -1;
  }
  return 0;
}

#ifndef NV_AVATAR_STORE_SEM_GL
static void destruirSlot(AvStoreSlot *slot, unsigned ctxAtual) {
  if (slot->tex && slot->ctxGeracao == ctxAtual) {
    gfx_tex_rgba_destruir(slot->tex);
  }
  memset(slot, 0, sizeof *slot);
}

static void invalidarSlot(int indice) {
  if (!indiceValido(indice)) return;
  unsigned ctx = gfx_ctx_geracao();
  destruirSlot(&slots[indice - 1], ctx);
}
#else
static void invalidarSlot(int indice) { (void)indice; }
#endif

void avatar_store_definir_dir_teste(const char *dir) {
  if (!dir || !dir[0]) dirTeste[0] = 0;
  else snprintf(dirTeste, sizeof dirTeste, "%s", dir);
  avatar_store_invalidar();
}

void avatar_store_definir_conta_teste(const char *conta) {
  if (!conta || !conta[0]) contaTeste[0] = 0;
  else snprintf(contaTeste, sizeof contaTeste, "%s", conta);
  avatar_store_invalidar();
}

int avatar_store_caminho_png(int indice, char *dst, size_t tam) {
  return montarCaminhoArquivo(indice, "png", dst, tam);
}

int avatar_store_caminho_receita(int indice, char *dst, size_t tam) {
  return montarCaminhoArquivo(indice, "txt", dst, tam);
}

int avatar_store_existe(int indice) {
  char caminho[1024];
  struct stat st;
  if (!montarCaminhoArquivo(indice, "png", caminho, sizeof caminho)) return 0;
  if (stat(caminho, &st) != 0) return 0;
  return S_ISREG(st.st_mode) && st.st_size > 0;
}

int avatar_store_carregar_receita(int indice, NvLook *out) {
  char caminho[1024];
  if (!montarCaminhoArquivo(indice, "txt", caminho, sizeof caminho)) return 0;
  FILE *f = fopen(caminho, "rb");
  if (!f) return 0;
  char buf[128];
  size_t n = fread(buf, 1, sizeof buf - 1, f);
  int err = ferror(f);
  fclose(f);
  if (err || n == 0) return 0;
  buf[n] = 0;
  NvLook v;
  int lido = 0;
  if (sscanf(buf, "v1 %d %d %d %d %d %d %n",
             &v.skin, &v.cut, &v.hair, &v.gear, &v.accent, &v.face, &lido) != 6)
    return 0;
  if (lido <= 0 || buf[lido] != '\0') return 0;
  if (!avatar_kit_valido(v)) return 0;
  if (out) *out = v;
  return 1;
}

int avatar_store_salvar(int indice, NvLook look) {
  if (!indiceValido(indice) || !avatar_kit_valido(look)) return -1;
  char nomeTxt[96];
  char caminhoTxt[1024];
  char caminhoPng[1024];
  char tmpPng[1088];
  char bakPng[1088];
  char tmpTxt[1088];
  if (!montarNomeArquivo(indice, "txt", nomeTxt, sizeof nomeTxt)) return -1;
  if (!montarCaminhoArquivo(indice, "txt", caminhoTxt, sizeof caminhoTxt)) return -1;
  if (!montarCaminhoArquivo(indice, "png", caminhoPng, sizeof caminhoPng)) return -1;

  unsigned s = ++seqTmp;
  int tn = snprintf(tmpPng, sizeof tmpPng, "%s.tmp.%u", caminhoPng, s);
  int bn = snprintf(bakPng, sizeof bakPng, "%s.bak.%u", caminhoPng, s);
  int xn = snprintf(tmpTxt, sizeof tmpTxt, "%s.tmp.%u", caminhoTxt, s);
  if (tn < 0 || (size_t)tn >= sizeof tmpPng ||
      bn < 0 || (size_t)bn >= sizeof bakPng ||
      xn < 0 || (size_t)xn >= sizeof tmpTxt) return -1;

  char receita[64];
  snprintf(receita, sizeof receita, "v1 %d %d %d %d %d %d\n",
           look.skin, look.cut, look.hair, look.gear, look.accent, look.face);

  SDL_Surface *surf = avatar_kit_compor(NULL, look);
  if (!surf) return -1;

  int usarDirTeste = dirTeste[0] != 0;
  int tinhaPng = 0;
  if (!usarDirTeste) dados_fs_travar();

  struct stat st;
  if (stat(caminhoPng, &st) == 0 && S_ISREG(st.st_mode)) tinhaPng = 1;

  int rc = avatar_kit_salvar_png(surf, tmpPng);
  if (rc == 0 && usarDirTeste) {
    if (prepararTextoAtomico(tmpTxt, receita) != 0) {
      remove(tmpPng);
      rc = -1;
    }
  }
  if (rc == 0 && tinhaPng) {
    if (copiarArquivoAtomico(caminhoPng, bakPng) != 0) {
      remove(tmpPng);
      if (usarDirTeste) remove(tmpTxt);
      rc = -1;
    }
  }
  if (rc == 0) {
    if (renomearAtomico(tmpPng, caminhoPng) != 0) {
      remove(tmpPng);
      if (usarDirTeste) remove(tmpTxt);
      if (tinhaPng) remove(bakPng);
      rc = -1;
    }
  }
  if (!usarDirTeste) dados_fs_liberar();
  SDL_FreeSurface(surf);
  if (rc != 0) return -1;

  int receitaOk = 0;
  if (usarDirTeste) {
    receitaOk = (renomearAtomico(tmpTxt, caminhoTxt) == 0);
    if (!receitaOk) remove(tmpTxt);
  } else {
    receitaOk = (dados_gravar(nomeTxt, receita) != 0);
  }

  if (!receitaOk) {
    if (!usarDirTeste) dados_fs_travar();
    if (tinhaPng) {
      if (renomearAtomico(bakPng, caminhoPng) != 0) remove(bakPng);
    } else {
      remove(caminhoPng);
    }
    if (!usarDirTeste) dados_fs_liberar();
    invalidarSlot(indice);
    return -1;
  }

  if (!usarDirTeste) dados_fs_travar();
  if (tinhaPng) remove(bakPng);
  if (!usarDirTeste) dados_marcar_sujo(0);
  if (!usarDirTeste) dados_fs_liberar();

  invalidarSlot(indice);
  return 0;
}

void avatar_store_apagar_perfil(int indice) {
  if (!indiceValido(indice)) return;
  char nomeTxt[96];
  char caminhoTxt[1024];
  char caminhoPng[1024];
  int usarDirTeste = dirTeste[0] != 0;

  if (montarCaminhoArquivo(indice, "png", caminhoPng, sizeof caminhoPng)) {
    if (!usarDirTeste) dados_fs_travar();
    int apagou = remove(caminhoPng) == 0;
    if (apagou && !usarDirTeste) dados_marcar_sujo(0);
    if (!usarDirTeste) dados_fs_liberar();
  }

  if (usarDirTeste) {
    if (montarCaminhoArquivo(indice, "txt", caminhoTxt, sizeof caminhoTxt))
      remove(caminhoTxt);
  } else if (montarNomeArquivo(indice, "txt", nomeTxt, sizeof nomeTxt)) {
    dados_apagar(nomeTxt);
  }

  invalidarSlot(indice);
}

void avatar_store_invalidar(void) {
#ifndef NV_AVATAR_STORE_SEM_GL
  unsigned ctx = gfx_ctx_geracao();
  for (int i = 0; i < CONTA_PERFIL_MAX; i++) destruirSlot(&slots[i], ctx);
  cacheGeracao++;
  if (!cacheGeracao) cacheGeracao = 1;
#endif
}

void avatar_store_liberar(void) {
  avatar_store_invalidar();
}

GLuint avatar_store_textura(int indice) {
#ifdef NV_AVATAR_STORE_SEM_GL
  (void)indice;
  return 0u;
#else
  if (!indiceValido(indice)) return 0u;
  char contaHex[17];
  calcularContaHex(contaHex);
  unsigned ctx = gfx_ctx_geracao();
  AvStoreSlot *slot = &slots[indice - 1];

  if (slot->estado != 0) {
    if (slot->ctxGeracao != ctx || slot->geracao != cacheGeracao ||
        strcmp(slot->contaHex, contaHex) != 0) {
      destruirSlot(slot, ctx);
    } else {
      return slot->estado == 1 ? slot->tex : 0u;
    }
  }

  snprintf(slot->contaHex, sizeof slot->contaHex, "%s", contaHex);
  slot->geracao = cacheGeracao;
  slot->ctxGeracao = ctx;
  slot->tex = 0u;
  slot->estado = -1;

  char caminho[1024];
  if (!montarCaminhoArquivo(indice, "png", caminho, sizeof caminho)) return 0u;
  SDL_RWops *rw = SDL_RWFromFile(caminho, "rb");
  if (!rw) return 0u;
  SDL_Surface *raw = IMG_Load_RW(rw, 1);
  if (!raw) return 0u;

  SDL_Surface *surf = raw;
  if (!raw->format || raw->format->format != AV_STORE_RGBA32) {
    surf = SDL_ConvertSurfaceFormat(raw, AV_STORE_RGBA32, 0);
    SDL_FreeSurface(raw);
    if (!surf) return 0u;
  }

  GLuint tex = 0u;
  if (surf->w > 0 && surf->h > 0 && surf->pixels) {
    int stride = surf->w * 4;
    if (surf->pitch == stride) {
      tex = gfx_tex_rgba_criar(surf->w, surf->h, (const unsigned char *)surf->pixels);
    } else {
      unsigned char *buf = (unsigned char *)malloc((size_t)stride * (size_t)surf->h);
      if (buf) {
        for (int y = 0; y < surf->h; y++) {
          memcpy(buf + (size_t)y * (size_t)stride,
                 (const unsigned char *)surf->pixels + (size_t)y * (size_t)surf->pitch,
                 (size_t)stride);
        }
        tex = gfx_tex_rgba_criar(surf->w, surf->h, buf);
        free(buf);
      }
    }
  }
  SDL_FreeSurface(surf);

  if (tex) {
    slot->tex = tex;
    slot->estado = 1;
  }
  return tex;
#endif
}
