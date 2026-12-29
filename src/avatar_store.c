// Persistencia transacional de avatares v1/v2 e Studio v3 + cache GL por slot de perfil (<= 8).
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
#include <stdatomic.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <fcntl.h>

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
  int eh3d;
  NvLook3D studio;
} AvStoreSlot;

static AvStoreSlot slots[CONTA_PERFIL_MAX];
static atomic_uint cacheGeracao = 1;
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

static int tokenValido(const char *token) {
  if (!token) return 0;
  for (int i = 0; i < 16; i++) {
    char c = token[i];
    if (!((c >= '0' && c <= '9') || (c >= 'a' && c <= 'f'))) return 0;
  }
  return token[16] == '\0';
}

static int montarNomeArquivoVersao(int indice, const char *token, char *dst, size_t tam) {
  if (!indiceValido(indice) || !tokenValido(token) || !dst || tam == 0) return 0;
  char contaHex[17];
  calcularContaHex(contaHex);
  int n = snprintf(dst, tam, "avatar-v1-%s-p%d-%s.png", contaHex, indice, token);
  return n > 0 && (size_t)n < tam;
}

static int montarCaminhoArquivoVersao(int indice, const char *token, char *dst, size_t tam) {
  const char *base = dirBaseAtual();
  char nome[128];
  if (!base[0] || !montarNomeArquivoVersao(indice, token, nome, sizeof nome)) return 0;
  int n = snprintf(dst, tam, "%s/%s", base, nome);
  return n > 0 && (size_t)n < tam;
}

static int hashArquivo(const char *caminho, char out[17]) {
  FILE *f = fopen(caminho, "rb");
  if (!f) return 0;
  uint64_t h = 14695981039346656037ULL;
  unsigned char buf[4096];
  int ok = 1;
  for (;;) {
    size_t n = fread(buf, 1, sizeof buf, f);
    for (size_t i = 0; i < n; i++) {
      h ^= (uint64_t)buf[i];
      h *= 1099511628211ULL;
    }
    if (n < sizeof buf) {
      if (ferror(f)) ok = 0;
      break;
    }
  }
  if (fclose(f) != 0) ok = 0;
  if (!ok) return 0;
  snprintf(out, 17, "%016" PRIx64, h);
  return 1;
}

static int sincronizarPastaArquivo(const char *caminho) {
#if defined(_WIN32) || defined(__EMSCRIPTEN__)
  (void)caminho;
  return 0;
#else
  char copia[1100];
  int n = snprintf(copia, sizeof copia, "%s", caminho ? caminho : "");
  if (n <= 0 || (size_t)n >= sizeof copia) return -1;
  char *barra = strrchr(copia, '/');
  if (barra) *barra = '\0';
  else snprintf(copia, sizeof copia, ".");
  int fd = open(copia[0] ? copia : "/", O_RDONLY);
  if (fd < 0) return -1;
  int ok = fsync(fd);
  if (close(fd) != 0) ok = -1;
  return ok;
#endif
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
  // Esta função também é alcançada pelo fio de sync quando outro aparelho
  // exclui um perfil. glDeleteTextures pertence ao fio dono do contexto; por
  // isso aqui só avança a geração. avatar_store_textura varre e destrói os
  // slots vencidos na próxima vez que a UI pedir qualquer avatar.
  if (!indiceValido(indice)) return;
  unsigned g = atomic_fetch_add_explicit(&cacheGeracao, 1, memory_order_acq_rel) + 1;
  if (!g) atomic_fetch_add_explicit(&cacheGeracao, 1, memory_order_acq_rel);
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

// A versão do arquivo é independente da versão da arte. v1 e v2 são do
// editor clássico. v3 usa o stamp de 12 dígitos da coleção Studio 3D,
// seguido pelo mesmo token de publicação atômica que v2 já utiliza.
_Static_assert(AVATAR_3D_ROSTOS <= 16 && AVATAR_3D_OCULOS <= 16 && AVATAR_3D_BRINCOS <= 16,
               "Cada item do catálogo usa um único dígito hexadecimal na receita v3");
typedef struct {
  NvLook classico;
  NvLook3D studio;
  int eh3d;
  char token[17];
} ReceitaAvatar;

static int analisarReceita(const char *buf, ReceitaAvatar *out) {
  NvLook v;
  int lido = 0;
  if (strncmp(buf, "v3 ", 3) == 0) {
    if (strlen(buf) < 32 || buf[15] != ' ') return 0;
    int d[12];
    for (int i = 0; i < 12; i++) {
      char c = buf[3+i];
      if (c >= '0' && c <= '9') d[i] = c-'0';
      else if (c >= 'a' && c <= 'f') d[i] = c-'a'+10;
      else return 0;
    }
    NvLook3D novo = { d[0],d[1],d[2],d[3],d[4],d[5],d[6],d[7],d[8],d[9],d[10],d[11] };
    if (!avatar_kit_valido_3d(novo) ||
        sscanf(buf+16, "%16s %n", out->token, &lido) != 1 ||
        lido <= 0 || buf[16+lido] != '\0' || !tokenValido(out->token)) return 0;
    out->studio = novo;
    out->eh3d = 1;
    return 1;
  }
  if (sscanf(buf, "v1 %d %d %d %d %d %d %n",
             &v.skin, &v.cut, &v.hair, &v.gear, &v.accent, &v.face, &lido) == 6) {
    if (lido <= 0 || buf[lido] != '\0' || !avatar_kit_valido(v)) return 0;
    out->classico = v;
    return 1;
  }

  char tok[32];
  lido = 0;
  if (sscanf(buf, "v2 %d %d %d %d %d %d %31s %n",
             &v.skin, &v.cut, &v.hair, &v.gear, &v.accent, &v.face, tok, &lido) != 7)
    return 0;
  if (lido <= 0 || buf[lido] != '\0' || !avatar_kit_valido(v) || !tokenValido(tok)) return 0;
  out->classico = v;
  memcpy(out->token, tok, 17);
  return 1;
}

static int carregarReceitaInterno(int indice, ReceitaAvatar *out) {
  memset(out, 0, sizeof *out);
  if (!dirTeste[0]) {
    char nome[96];
    if (!montarNomeArquivo(indice, "txt", nome, sizeof nome)) return 0;
    size_t n = 0;
    char *texto = dados_ler_bytes_ate(nome, 126, &n, NULL);
    int ok = texto && n && !memchr(texto, 0, n) && analisarReceita(texto, out);
    free(texto);
    return ok;
  }
  char caminho[1024];
  if (!montarCaminhoArquivo(indice, "txt", caminho, sizeof caminho)) return 0;
  FILE *f = fopen(caminho, "rb");
  if (!f) return 0;
  char buf[128];
  size_t n = fread(buf, 1, sizeof buf - 1, f);
  int err = ferror(f);
  fclose(f);
  if (err || n == 0 || n == sizeof buf - 1 || memchr(buf, 0, n)) return 0;
  buf[n] = 0;
  return analisarReceita(buf, out);
}

static int caminhoPngEfetivo(int indice, char *dst, size_t tam, ReceitaAvatar *r) {
  if (!carregarReceitaInterno(indice, r)) return 0;
  if (r->token[0]) return montarCaminhoArquivoVersao(indice, r->token, dst, tam);
  return montarCaminhoArquivo(indice, "png", dst, tam);
}

int avatar_store_caminho_png(int indice, char *dst, size_t tam) {
  ReceitaAvatar r;
  return caminhoPngEfetivo(indice, dst, tam, &r);
}

int avatar_store_caminho_receita(int indice, char *dst, size_t tam) {
  return montarCaminhoArquivo(indice, "txt", dst, tam);
}

int avatar_store_existe(int indice) {
  char caminho[1024];
  struct stat st;
  if (!avatar_store_caminho_png(indice, caminho, sizeof caminho)) return 0;
  if (stat(caminho, &st) != 0) return 0;
  return S_ISREG(st.st_mode) && st.st_size > 0;
}

int avatar_store_carregar_receita(int indice, NvLook *out) {
  ReceitaAvatar r;
  if (!carregarReceitaInterno(indice, &r) || r.eh3d) return 0;
  if (out) *out = r.classico;
  return 1;
}

int avatar_store_carregar_3d(int indice, NvLook3D *out) {
  ReceitaAvatar r;
  if (!carregarReceitaInterno(indice, &r) || !r.eh3d) return 0;
  if (out) *out = r.studio;
  return 1;
}

static int salvarReceita(int indice, NvLook look, const NvLook3D *novo,
                         DadosPersistir publicar, void *contexto) {
  if (!indiceValido(indice) || (novo ? !avatar_kit_valido_3d(*novo) : !avatar_kit_valido(look)))
    return -1;
  char nomeTxt[96];
  char caminhoTxt[1024];
  char caminhoPng[1024];
  char caminhoPngVersao[1024];
  char tmpPng[1088];
  char tmpTxt[1088];
  if (!montarNomeArquivo(indice, "txt", nomeTxt, sizeof nomeTxt)) return -1;
  if (!montarCaminhoArquivo(indice, "txt", caminhoTxt, sizeof caminhoTxt)) return -1;
  if (!montarCaminhoArquivo(indice, "png", caminhoPng, sizeof caminhoPng)) return -1;

  unsigned s = ++seqTmp;
  int tn = snprintf(tmpPng, sizeof tmpPng, "%s.tmp.%u", caminhoPng, s);
  int xn = snprintf(tmpTxt, sizeof tmpTxt, "%s.tmp.%u", caminhoTxt, s);
  if (tn < 0 || (size_t)tn >= sizeof tmpPng ||
      xn < 0 || (size_t)xn >= sizeof tmpTxt) return -1;

  ReceitaAvatar anterior;
  const char *tokenAnterior = carregarReceitaInterno(indice, &anterior) ? anterior.token : "";

  SDL_Surface *surf = novo ? avatar_kit_compor_3d(NULL, *novo, AVATAR_3D_REPOUSO)
                           : avatar_kit_compor(NULL, look);
  if (!surf) return -1;

  int usarDirTeste = dirTeste[0] != 0;
  if (!usarDirTeste) dados_fs_travar();

  char tokenNovo[17] = "";
  int rc = avatar_kit_salvar_png(surf, tmpPng);
  if (rc == 0 && !hashArquivo(tmpPng, tokenNovo)) rc = -1;
  if (rc == 0 && !montarCaminhoArquivoVersao(indice, tokenNovo,
                                             caminhoPngVersao, sizeof caminhoPngVersao)) rc = -1;
  if (rc == 0) {
    if (renomearAtomico(tmpPng, caminhoPngVersao) != 0 ||
        sincronizarPastaArquivo(caminhoPngVersao) != 0) {
      rc = -1;
    }
  }
  if (rc != 0) remove(tmpPng);
  if (!usarDirTeste) dados_fs_liberar();
  SDL_FreeSurface(surf);
  if (rc != 0) return -1;

  char receita[96];
  if (novo) {
    snprintf(receita, sizeof receita, "v3 %x%x%x%x%x%x%x%x%x%x%x%x %s\n",
             novo->id, novo->skin, novo->cut, novo->tint, novo->iris, novo->frame,
             novo->lens, novo->jewel, novo->side, novo->gesture, novo->speed, novo->pose, tokenNovo);
  } else {
    snprintf(receita, sizeof receita, "v2 %d %d %d %d %d %d %s\n",
             look.skin, look.cut, look.hair, look.gear, look.accent, look.face, tokenNovo);
  }

  int receitaOk = 0;
  if (usarDirTeste) {
    if (prepararTextoAtomico(tmpTxt, receita) == 0 &&
        renomearAtomico(tmpTxt, caminhoTxt) == 0 &&
        sincronizarPastaArquivo(caminhoTxt) == 0) {
      receitaOk = 1;
    } else {
      remove(tmpTxt);
    }
  } else {
    DadosGravacao gravacao = {nomeTxt, receita};
    receitaOk = publicar ? publicar(contexto, &gravacao) : dados_gravar(nomeTxt, receita);
  }

  if (!receitaOk) {
    // Nunca remover a versão nova aqui: uma fsync/rename ambíguo pode já ter
    // publicado a receita. Se não publicou, o PNG órfão é inertemente ignorado
    // porque a receita antiga continua sendo o único ponteiro de leitura.
    invalidarSlot(indice);
    return -1;
  }

  if (!usarDirTeste) dados_fs_travar();
  int removeu = 0;
  if (tokenAnterior[0] && strcmp(tokenAnterior, tokenNovo) != 0) {
    char caminhoAntigo[1024];
    if (montarCaminhoArquivoVersao(indice, tokenAnterior, caminhoAntigo, sizeof caminhoAntigo))
      removeu |= (remove(caminhoAntigo) == 0);
  }
  // O PNG sem sufixo é só o formato legado da receita v1. Depois do commit v2
  // ele deixa de ser fonte de verdade e é removido para não mascarar o par.
  removeu |= (remove(caminhoPng) == 0);
  if (removeu) (void)sincronizarPastaArquivo(caminhoPng);
  if (!usarDirTeste) dados_marcar_sujo(0);
  if (!usarDirTeste) dados_fs_liberar();

  invalidarSlot(indice);
  return 0;
}

int avatar_store_salvar(int indice, NvLook look) {
  return salvarReceita(indice, look, NULL, NULL, NULL);
}

int avatar_store_salvar_3d(int indice, NvLook3D look) {
  return salvarReceita(indice, (NvLook){0}, &look, NULL, NULL);
}

int avatar_store_salvar_3d_com(int indice, NvLook3D look, DadosPersistir publicar, void *contexto) {
  if (!publicar || dirTeste[0]) return -1;
  return salvarReceita(indice, (NvLook){0}, &look, publicar, contexto);
}

void avatar_store_apagar_perfil(int indice) {
  if (!indiceValido(indice)) return;
  char nomeTxt[96];
  char caminhoTxt[1024];
  char caminhoPng[1024];
  int usarDirTeste = dirTeste[0] != 0;

  ReceitaAvatar r;
  int temReceita = carregarReceitaInterno(indice, &r);

  if (montarCaminhoArquivo(indice, "png", caminhoPng, sizeof caminhoPng)) {
    if (!usarDirTeste) dados_fs_travar();
    int apagou = remove(caminhoPng) == 0;
    if (temReceita && r.token[0]) {
      char caminhoVersao[1024];
      if (montarCaminhoArquivoVersao(indice, r.token, caminhoVersao, sizeof caminhoVersao))
        apagou |= (remove(caminhoVersao) == 0);
    }
    if (apagou) (void)sincronizarPastaArquivo(caminhoPng);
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
  unsigned g = atomic_fetch_add_explicit(&cacheGeracao, 1, memory_order_acq_rel) + 1;
  if (!g) atomic_store_explicit(&cacheGeracao, 1, memory_order_release);
#endif
}

void avatar_store_liberar(void) {
  avatar_store_invalidar();
}

int avatar_store_3d_em_cache(int indice, NvLook3D *out) {
#ifdef NV_AVATAR_STORE_SEM_GL
  (void)indice; (void)out;
  return 0;
#else
  if (!indiceValido(indice)) return 0;
  AvStoreSlot *s = &slots[indice - 1];
  if (s->estado != 1 || !s->eh3d || s->ctxGeracao != gfx_ctx_geracao() ||
      s->geracao != atomic_load_explicit(&cacheGeracao,memory_order_acquire)) return 0;
  char conta[17];
  calcularContaHex(conta);
  if (strcmp(s->contaHex,conta)) return 0;
  if (out) *out = s->studio;
  return 1;
#endif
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
  unsigned geracao = atomic_load_explicit(&cacheGeracao, memory_order_acquire);

  // A invalidação pode chegar do fio de sync. A varredura aqui mantém toda
  // destruição GL no fio que já usa o contexto e também cobre slots de perfis
  // removidos, que nunca seriam consultados de novo individualmente.
  for (int i = 0; i < CONTA_PERFIL_MAX; i++) {
    AvStoreSlot *velho = &slots[i];
    if (velho->estado != 0 &&
        (velho->ctxGeracao != ctx || velho->geracao != geracao ||
         strcmp(velho->contaHex, contaHex) != 0)) {
      destruirSlot(velho, ctx);
    }
  }

  AvStoreSlot *slot = &slots[indice - 1];
  if (slot->estado != 0) return slot->estado == 1 ? slot->tex : 0u;

  snprintf(slot->contaHex, sizeof slot->contaHex, "%s", contaHex);
  slot->geracao = geracao;
  slot->ctxGeracao = ctx;
  slot->tex = 0u;
  slot->estado = -1;

  char caminho[1024];
  ReceitaAvatar receita;
  if (!caminhoPngEfetivo(indice, caminho, sizeof caminho, &receita)) return 0u;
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
    slot->eh3d = receita.eh3d;
    slot->studio = receita.studio;
  }
  return tex;
#endif
}
