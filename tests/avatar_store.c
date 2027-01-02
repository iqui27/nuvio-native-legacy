// Testes unitarios de src/avatar_store.c (sem contexto OpenGL: NV_AVATAR_STORE_SEM_GL):
// - Salvamento atomico (.png + .txt receita v1) e reload;
// - Isolamento entre contas (contaA vs contaB) e cadeia de fallback perfis_dono/sessao_usuario;
// - Remocao via avatar_store_apagar_perfil;
// - Falha em diretorio somente-leitura preservando PNG/receita anteriores intactos;
// - Rejeicao de receitas corrompidas e indices invalidos; 0 leaks em S0/S1.
#ifndef _POSIX_C_SOURCE
#define _POSIX_C_SOURCE 200809L
#endif

#include "avatar_kit.h"
#include "avatar_store.h"
#include "dados.h"
#include "perfis.h"
#include "sessao.h"
#include <SDL2/SDL.h>
#include <SDL2/SDL_image.h>
#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#ifdef SDL_PIXELFORMAT_RGBA32
#define STORE_TEST_RGBA32 SDL_PIXELFORMAT_RGBA32
#elif SDL_BYTEORDER == SDL_BIG_ENDIAN
#define STORE_TEST_RGBA32 SDL_PIXELFORMAT_RGBA8888
#else
#define STORE_TEST_RGBA32 SDL_PIXELFORMAT_ABGR8888
#endif

// --- Stubs controlados de dados/perfis/sessao para teste isolado ---
static char stubDadosDir[512];
static const char *stubDono = "";
static const char *stubUsuario = "";
static int stubSujoCalls = 0;
static int stubLockBalance = 0;
static int stubFalharDadosGravar = 0;

const char *dados_dir(void) { return stubDadosDir; }
void dados_marcar_sujo(int leve) { if (!leve) stubSujoCalls++; }
void dados_fs_travar(void) { stubLockBalance++; }
void dados_fs_liberar(void) { stubLockBalance--; }

char *dados_ler_bytes_ate(const char *nome, size_t max, size_t *tam, DadosLerEstado *estado) {
  char path[1024];
  snprintf(path, sizeof path, "%s/%s", stubDadosDir, nome);
  if (estado) *estado = DADOS_LER_AUSENTE;
  FILE *f = fopen(path, "rb");
  if (!f) return NULL;
  char *s = malloc(max + 1);
  size_t n = s ? fread(s, 1, max + 1, f) : 0;
  int ok = s && n <= max && !ferror(f);
  fclose(f);
  if (!ok) { free(s); return NULL; }
  if (estado) *estado = DADOS_LER_OK;
  if (tam) *tam = n;
  s[n] = 0;
  return s;
}

int dados_gravar(const char *nome, const char *conteudo) {
  char path[1024];
  char tmp[1088];
  if (stubFalharDadosGravar) return 0;
  if (!stubDadosDir[0] || !nome || !nome[0]) return 0;
  snprintf(path, sizeof path, "%s/%s", stubDadosDir, nome);
  snprintf(tmp, sizeof tmp, "%s.tmp", path);
  FILE *f = fopen(tmp, "wb");
  if (!f) return 0;
  size_t len = conteudo ? strlen(conteudo) : 0;
  int ok = (!len || fwrite(conteudo, 1, len, f) == len) && fflush(f) == 0;
  if (fclose(f) != 0) ok = 0;
  if (!ok || rename(tmp, path) != 0) {
    remove(tmp);
    return 0;
  }
  stubSujoCalls++;
  return 1;
}

int dados_apagar(const char *nome) {
  char path[1024];
  if (!stubDadosDir[0] || !nome || !nome[0]) return 0;
  snprintf(path, sizeof path, "%s/%s", stubDadosDir, nome);
  return remove(path) == 0;
}

const char *perfis_dono(void) { return stubDono; }
const char *sessao_usuario(void) { return stubUsuario; }

// --- Helpers de assercao ---
static int falhas = 0;

#define EXIGIR(cond, ...) do { \
  if (!(cond)) { \
    fprintf(stderr, "FAIL (%s:%d): ", __FILE__, __LINE__); \
    fprintf(stderr, __VA_ARGS__); \
    fprintf(stderr, "\n"); \
    falhas++; \
  } \
} while (0)

static unsigned char *lerArquivo(const char *path, size_t *outLen) {
  *outLen = 0;
  FILE *f = fopen(path, "rb");
  if (!f) return NULL;
  if (fseek(f, 0, SEEK_END) != 0) { fclose(f); return NULL; }
  long sz = ftell(f);
  if (sz < 0) { fclose(f); return NULL; }
  rewind(f);
  unsigned char *buf = (unsigned char *)malloc((size_t)sz + 1u);
  if (!buf) { fclose(f); return NULL; }
  if (sz > 0 && fread(buf, 1, (size_t)sz, f) != (size_t)sz) {
    free(buf);
    fclose(f);
    return NULL;
  }
  fclose(f);
  buf[sz] = 0;
  *outLen = (size_t)sz;
  return buf;
}

static int contarTemporarios(const char *dir) {
  DIR *d = opendir(dir);
  if (!d) return -1;
  int n = 0;
  struct dirent *ent;
  while ((ent = readdir(d)) != NULL) {
    if (strstr(ent->d_name, ".tmp") || strstr(ent->d_name, ".bak")) n++;
  }
  closedir(d);
  return n;
}

static int looksIguais(NvLook a, NvLook b) {
  return a.skin == b.skin && a.cut == b.cut && a.hair == b.hair &&
         a.gear == b.gear && a.accent == b.accent && a.face == b.face;
}

static int compararSuperficieComPng(const SDL_Surface *ref, const char *pngPath) {
  SDL_RWops *rw = SDL_RWFromFile(pngPath, "rb");
  if (!rw) return -1;
  SDL_Surface *raw = IMG_Load_RW(rw, 1);
  if (!raw) return -1;
  SDL_Surface *s = (raw->format && raw->format->format == STORE_TEST_RGBA32)
                     ? raw
                     : SDL_ConvertSurfaceFormat(raw, STORE_TEST_RGBA32, 0);
  if (s != raw) SDL_FreeSurface(raw);
  if (!s) return -1;
  int diffs = 0;
  if (s->w != ref->w || s->h != ref->h) {
    diffs = -1;
  } else {
    for (int y = 0; y < s->h; y++) {
      const Uint8 *pa = (const Uint8 *)ref->pixels + (size_t)y * (size_t)ref->pitch;
      const Uint8 *pb = (const Uint8 *)s->pixels + (size_t)y * (size_t)s->pitch;
      for (int x = 0; x < s->w; x++, pa += 4, pb += 4) {
        if (pa[0] != pb[0] || pa[1] != pb[1] || pa[2] != pb[2] || pa[3] != pb[3]) diffs++;
      }
    }
  }
  SDL_FreeSurface(s);
  return diffs;
}

int main(int argc, char **argv) {
  if (argc < 3) {
    fprintf(stderr, "uso: %s DIR_ARTE DIR_TMP\n", argv[0]);
    return 2;
  }
  const char *dirArte = argv[1];
  const char *dirTmp  = argv[2];

  if ((IMG_Init(IMG_INIT_PNG) & IMG_INIT_PNG) != IMG_INIT_PNG) {
    fprintf(stderr, "IMG_Init(PNG) falhou: %s\n", IMG_GetError());
    return 2;
  }

  avatar_kit_dir(dirArte);
  avatar_store_definir_dir_teste(dirTmp);
  avatar_store_definir_conta_teste("conta-uuid-A");

  // 1. Salvamento atomico + reload de receita v1 + paridade bit-exata do PNG.
  NvLook l0 = avatar_kit_exemplo(0);
  EXIGIR(avatar_store_existe(1) == 0, "perfil 1 nao deveria existir ainda");
  EXIGIR(avatar_store_salvar(1, l0) == 0, "salvar perfil 1 contaA falhou");
  EXIGIR(avatar_store_existe(1) == 1, "perfil 1 deveria existir apos salvar");
  EXIGIR(contarTemporarios(dirTmp) == 0, "nao deve sobrar arquivo .tmp");

  NvLook lido = { -1, -1, -1, -1, -1, -1 };
  EXIGIR(avatar_store_carregar_receita(1, &lido) == 1, "carregar receita 1 falhou");
  EXIGIR(looksIguais(lido, l0), "receita lida difere da gravada");

  char pngA[1024], txtA[1024];
  EXIGIR(avatar_store_caminho_png(1, pngA, sizeof pngA) == 1, "caminho pngA");
  EXIGIR(avatar_store_caminho_receita(1, txtA, sizeof txtA) == 1, "caminho txtA");
  size_t txtLen = 0;
  unsigned char *txtBytes = lerArquivo(txtA, &txtLen);
  EXIGIR(txtBytes != NULL && strncmp((char *)txtBytes, "v2 1 0 3 3 0 1 ", 15) == 0 &&
         strlen((char *)txtBytes) == 15 + 16 + 1,
         "conteudo de receita inesperado: '%s'", txtBytes ? (char *)txtBytes : "(null)");
  free(txtBytes);

  SDL_Surface *ref0 = avatar_kit_compor(dirArte, l0);
  EXIGIR(ref0 != NULL && compararSuperficieComPng(ref0, pngA) == 0,
         "PNG gravado em disco difere do compositor");
  SDL_FreeSurface(ref0);
  printf("ok  publicacao transacional (.png versionado + receita v2) e reload bit-exato\n");

  // 2. Sobrescrita atomica com novo look.
  NvLook l2 = { 8, 4, 7, 3, 6, 2 };
  EXIGIR(avatar_store_salvar(1, l2) == 0, "sobrescrever perfil 1 falhou");
  EXIGIR(avatar_store_carregar_receita(1, &lido) == 1 && looksIguais(lido, l2),
         "receita sobrescrita nao atualizou");
  EXIGIR(avatar_store_caminho_png(1, pngA, sizeof pngA) == 1, "caminho pngA v2 sobrescrito");
  SDL_Surface *ref2 = avatar_kit_compor(dirArte, l2);
  EXIGIR(ref2 != NULL && compararSuperficieComPng(ref2, pngA) == 0,
         "PNG sobrescrito difere do novo look");
  SDL_FreeSurface(ref2);
  printf("ok  sobrescrita transacional atualiza PNG versionado e receita v2\n");

  // 3. Isolamento entre contas (contaA vs contaB).
  avatar_store_definir_conta_teste("conta-uuid-B");
  EXIGIR(avatar_store_existe(1) == 0, "contaB nao pode enxergar perfil 1 da contaA");
  EXIGIR(avatar_store_carregar_receita(1, &lido) == 0, "contaB nao pode ler receita da contaA");

  NvLook l3 = avatar_kit_exemplo(3);
  EXIGIR(avatar_store_salvar(1, l3) == 0, "salvar perfil 1 contaB falhou");
  char pngB[1024];
  EXIGIR(avatar_store_caminho_png(1, pngB, sizeof pngB) == 1, "caminho pngB");
  EXIGIR(strcmp(pngA, pngB) != 0, "contaA e contaB devem ter caminhos distintos");

  avatar_store_definir_conta_teste("conta-uuid-A");
  EXIGIR(avatar_store_carregar_receita(1, &lido) == 1 && looksIguais(lido, l2),
         "contaA perdeu sua receita apos escrita na contaB");
  printf("ok  isolamento entre contas (contaA vs contaB)\n");

  // 4. Remocao via avatar_store_apagar_perfil (sem afetar contaB).
  avatar_store_apagar_perfil(1);
  EXIGIR(avatar_store_existe(1) == 0, "PNG da contaA ainda existe apos apagar");
  EXIGIR(avatar_store_carregar_receita(1, &lido) == 0, "receita da contaA ainda existe apos apagar");

  avatar_store_definir_conta_teste("conta-uuid-B");
  EXIGIR(avatar_store_existe(1) == 1, "apagar contaA afetou contaB");
  EXIGIR(avatar_store_carregar_receita(1, &lido) == 1 && looksIguais(lido, l3),
         "receita contaB foi alterada ao apagar contaA");
  printf("ok  remocao via avatar_store_apagar_perfil isolada por conta\n");

  // 5. Falha em diretorio somente-leitura preserva PNG e receita anteriores intactos.
  char dirRo[1024];
  snprintf(dirRo, sizeof dirRo, "%s/ro-test", dirTmp);
  EXIGIR(mkdir(dirRo, 0700) == 0, "mkdir dirRo falhou");
  avatar_store_definir_dir_teste(dirRo);
  avatar_store_definir_conta_teste("conta-ro");

  NvLook l4 = avatar_kit_exemplo(4);
  NvLook l5 = avatar_kit_exemplo(5);
  EXIGIR(avatar_store_salvar(3, l4) == 0, "salvar inicial em dirRo falhou");
  char pngRo[1024], txtRo[1024];
  EXIGIR(avatar_store_caminho_png(3, pngRo, sizeof pngRo) == 1, "caminho pngRo");
  EXIGIR(avatar_store_caminho_receita(3, txtRo, sizeof txtRo) == 1, "caminho txtRo");

  size_t antesPngLen = 0, antesTxtLen = 0;
  unsigned char *antesPng = lerArquivo(pngRo, &antesPngLen);
  unsigned char *antesTxt = lerArquivo(txtRo, &antesTxtLen);
  EXIGIR(antesPng != NULL && antesPngLen > 0, "leitura antesPng falhou");
  EXIGIR(antesTxt != NULL && antesTxtLen > 0, "leitura antesTxt falhou");

  if (geteuid() != 0) {
    EXIGIR(chmod(dirRo, 0555) == 0, "chmod 0555 dirRo falhou");
    EXIGIR(avatar_store_salvar(3, l5) == -1,
           "salvar em diretorio somente-leitura deveria falhar");
    EXIGIR(chmod(dirRo, 0700) == 0, "restaurar chmod 0700 dirRo falhou");

    size_t depoisPngLen = 0, depoisTxtLen = 0;
    unsigned char *depoisPng = lerArquivo(pngRo, &depoisPngLen);
    unsigned char *depoisTxt = lerArquivo(txtRo, &depoisTxtLen);
    EXIGIR(depoisPng != NULL && depoisPngLen == antesPngLen &&
           memcmp(antesPng, depoisPng, antesPngLen) == 0,
           "PNG anterior foi alterado apos falha em diretorio somente-leitura");
    EXIGIR(depoisTxt != NULL && depoisTxtLen == antesTxtLen &&
           memcmp(antesTxt, depoisTxt, antesTxtLen) == 0,
           "receita anterior foi alterada apos falha em diretorio somente-leitura");
    EXIGIR(contarTemporarios(dirRo) == 0, "sobrou arquivo .tmp apos falha em dirRo");
    free(depoisPng);
    free(depoisTxt);
    printf("ok  falha em diretorio somente-leitura preserva PNG e receita anteriores intactos\n");
  }
  free(antesPng);
  free(antesTxt);

  // 6. Caminho padrao (dados_dir + perfis_dono/sessao_usuario + dados_marcar_sujo).
  snprintf(stubDadosDir, sizeof stubDadosDir, "%s", dirTmp);
  stubDono = "dono-uuid-123";
  stubUsuario = "sub-uuid-999";
  stubSujoCalls = 0;
  stubLockBalance = 0;
  avatar_store_definir_dir_teste(NULL);
  avatar_store_definir_conta_teste(NULL);

  NvLook l6 = avatar_kit_exemplo(6);
  EXIGIR(avatar_store_salvar(2, l6) == 0, "salvar via dados_dir/perfis_dono falhou");
  EXIGIR(stubSujoCalls >= 2, "dados_marcar_sujo(0) esperado para PNG + receita (got %d)", stubSujoCalls);
  EXIGIR(stubLockBalance == 0, "desequilibrio em dados_fs_travar/liberar: %d", stubLockBalance);
  EXIGIR(avatar_store_carregar_receita(2, &lido) == 1 && looksIguais(lido, l6),
         "reload via dados_dir falhou");

  // 6b. Regressao transacional: falha na gravacao da receita (dados_gravar) faz rollback
  //     exato do PNG anterior (byte-a-byte identico) e preserva a receita antiga.
  {
    char pngTx[1024], txtTx[1024];
    EXIGIR(avatar_store_caminho_png(2, pngTx, sizeof pngTx) == 1, "caminho pngTx");
    EXIGIR(avatar_store_caminho_receita(2, txtTx, sizeof txtTx) == 1, "caminho txtTx");
    size_t txAntesPngLen = 0, txAntesTxtLen = 0;
    unsigned char *txAntesPng = lerArquivo(pngTx, &txAntesPngLen);
    unsigned char *txAntesTxt = lerArquivo(txtTx, &txAntesTxtLen);
    EXIGIR(txAntesPng != NULL && txAntesPngLen > 0, "leitura txAntesPng falhou");
    EXIGIR(txAntesTxt != NULL && txAntesTxtLen > 0, "leitura txAntesTxt falhou");

    NvLook l7 = avatar_kit_exemplo(7);
    stubFalharDadosGravar = 1;
    int save_result = avatar_store_salvar(2, l7);
    stubFalharDadosGravar = 0;

    size_t txDepoisPngLen = 0, txDepoisTxtLen = 0;
    unsigned char *txDepoisPng = lerArquivo(pngTx, &txDepoisPngLen);
    unsigned char *txDepoisTxt = lerArquivo(txtTx, &txDepoisTxtLen);
    int png_unchanged = (txAntesPng != NULL && txDepoisPng != NULL &&
                         txDepoisPngLen == txAntesPngLen &&
                         memcmp(txAntesPng, txDepoisPng, txAntesPngLen) == 0);
    int recipe_unchanged = (txAntesTxt != NULL && txDepoisTxt != NULL &&
                            txDepoisTxtLen == txAntesTxtLen &&
                            memcmp(txAntesTxt, txDepoisTxt, txAntesTxtLen) == 0);
    EXIGIR(save_result == -1, "esperado save_result == -1 quando receita falha");
    EXIGIR(png_unchanged == 1, "PNG nao foi restaurado byte-a-byte apos falha da receita");
    EXIGIR(recipe_unchanged == 1, "receita anterior foi alterada apos falha da receita");
    EXIGIR(stubLockBalance == 0, "desequilibrio de lock apos rollback: %d", stubLockBalance);
    EXIGIR(contarTemporarios(dirTmp) == 0, "sobrou .tmp/.bak apos rollback de receita");
    EXIGIR(avatar_store_carregar_receita(2, &lido) == 1 && looksIguais(lido, l6),
           "receita recarregada apos rollback nao corresponde ao look anterior");
    free(txAntesPng);
    free(txAntesTxt);
    free(txDepoisPng);
    free(txDepoisTxt);

    // Perfil novo (sem PNG anterior): falha na receita deve remover o PNG recem-publicado.
    stubFalharDadosGravar = 1;
    EXIGIR(avatar_store_salvar(5, l7) == -1, "salvar perfil novo com falha de receita deveria falhar");
    stubFalharDadosGravar = 0;
    EXIGIR(avatar_store_existe(5) == 0, "PNG orfao de perfil novo permaneceu apos falha da receita");
    EXIGIR(avatar_store_carregar_receita(5, &lido) == 0, "receita de perfil novo nao deveria existir");
    EXIGIR(contarTemporarios(dirTmp) == 0, "sobrou .tmp/.bak apos rollback de perfil novo");
    printf("ok  falha antes do commit preserva o par PNG+receita anterior (existente e novo)\n");
  }

  // 6d. A receita v2 é o ponteiro transacional: uma receita que menciona um PNG
  //     inexistente não pode cair no PNG legado/órfão de mesmo índice.
  {
    NvLook l8 = avatar_kit_exemplo(0);
    EXIGIR(avatar_store_salvar(7, l8) == 0, "salvar perfil 7 para ponteiro quebrado falhou");
    char txtPtr[1024], pngPtr[1024];
    EXIGIR(avatar_store_caminho_receita(7, txtPtr, sizeof txtPtr) == 1, "caminho txtPtr");
    EXIGIR(avatar_store_caminho_png(7, pngPtr, sizeof pngPtr) == 1, "caminho pngPtr");
    EXIGIR(remove(pngPtr) == 0, "remove pngPtr falhou");
    EXIGIR(avatar_store_existe(7) == 0, "receita v2 sem PNG versionado caiu em PNG orfao");
    avatar_store_apagar_perfil(7);
    printf("ok  receita v2 sem o PNG versionado não exibe avatar inconsistente\n");
  }

  avatar_store_apagar_perfil(2);
  EXIGIR(stubLockBalance == 0, "desequilibrio apos apagar: %d", stubLockBalance);
  EXIGIR(avatar_store_existe(2) == 0, "perfil 2 nao apagado via dados_dir");

  // 6c. Regressao transacional no caminho dirTeste: falha no rename final da receita
  //     (caminhoTxt bloqueado por diretorio nao-vazio) tambem restaura PNG byte-a-byte.
  {
    char dirTx[1024];
    snprintf(dirTx, sizeof dirTx, "%s/tx-test", dirTmp);
    EXIGIR(mkdir(dirTx, 0700) == 0, "mkdir dirTx falhou");
    avatar_store_definir_dir_teste(dirTx);
    avatar_store_definir_conta_teste("conta-tx-dir");

    NvLook la = avatar_kit_exemplo(1);
    NvLook lb = avatar_kit_exemplo(3);
    EXIGIR(avatar_store_salvar(6, la) == 0, "salvar inicial em dirTx falhou");
    char pngTx[1024], txtTx[1024], dummy[1088];
    EXIGIR(avatar_store_caminho_png(6, pngTx, sizeof pngTx) == 1, "caminho pngTx dirTeste");
    EXIGIR(avatar_store_caminho_receita(6, txtTx, sizeof txtTx) == 1, "caminho txtTx dirTeste");
    size_t antesLen = 0;
    unsigned char *antesBytes = lerArquivo(pngTx, &antesLen);
    EXIGIR(antesBytes != NULL && antesLen > 0, "leitura antesBytes dirTx falhou");

    EXIGIR(remove(txtTx) == 0, "remove txtTx falhou");
    EXIGIR(mkdir(txtTx, 0700) == 0, "mkdir txtTx bloqueio falhou");
    snprintf(dummy, sizeof dummy, "%s/lock", txtTx);
    FILE *df = fopen(dummy, "wb");
    EXIGIR(df != NULL, "criar dummy em txtTx falhou");
    if (df) { fputc('x', df); fclose(df); }

    EXIGIR(avatar_store_salvar(6, lb) == -1, "esperado falha quando rename da receita falha");
    size_t depoisLen = 0;
    unsigned char *depoisBytes = lerArquivo(pngTx, &depoisLen);
    EXIGIR(depoisBytes != NULL && depoisLen == antesLen &&
           memcmp(antesBytes, depoisBytes, antesLen) == 0,
           "PNG em dirTeste nao foi restaurado apos falha no rename da receita");
    EXIGIR(contarTemporarios(dirTx) == 0, "sobrou .tmp/.bak em dirTx apos rollback");
    free(antesBytes);
    free(depoisBytes);
    remove(dummy);
    rmdir(txtTx);
    printf("ok  falha antes do commit preserva par anterior no caminho dirTeste\n");
  }

  // 7. Receitas corrompidas e indices invalidos.
  avatar_store_definir_dir_teste(dirTmp);
  avatar_store_definir_conta_teste("conta-corrupt");
  char txtBad[1024];
  EXIGIR(avatar_store_caminho_receita(4, txtBad, sizeof txtBad) == 1, "caminho txtBad");
  static const char *const ruins[] = {
    "v3 000000000311\n",
    "v3 000000000312 0123456789abcdef lixo\n",
    "v3 g00000000311 0123456789abcdef\n",
    "v3 f0000g000311 0123456789abcdef\n",
    "v3 f0000d0g0311 0123456789abcdef\n",
    "v3 f0000f0f3311 0123456789abcdef\n",
    "v3 00000a100311 0123456789abcdef\n",
    "v3 000000000311 0123456789abcde/\n",
    "v2 1 0 3 3 0 1\n",
    "v1 9 0 0 0 0 0\n",
    "v1 1 0 3 3 0 1 lixo\n",
    "v1 1 0 3\n",
    ""
  };
  for (size_t i = 0; i < sizeof ruins / sizeof ruins[0]; i++) {
    FILE *f = fopen(txtBad, "wb");
    EXIGIR(f != NULL, "fopen txtBad falhou");
    if (f) {
      fwrite(ruins[i], 1, strlen(ruins[i]), f);
      fclose(f);
    }
    EXIGIR(avatar_store_carregar_receita(4, &lido) == 0, "receita invalida[%zu] aceita", i);
    EXIGIR(!avatar_store_carregar_3d(4, NULL), "receita 3D invalida[%zu] aceita",i);
  }

  EXIGIR(avatar_store_salvar(0, l0) == -1, "indice 0 aceito");
  EXIGIR(avatar_store_salvar(CONTA_PERFIL_MAX + 1, l0) == -1, "indice 9 aceito");
  EXIGIR(avatar_store_existe(0) == 0 && avatar_store_existe(9) == 0, "existe aceitou indice fora da faixa");
  EXIGIR(avatar_store_textura(1) == 0u, "textura sem GL deve retornar 0");

  // v1 usava um PNG sem sufixo. A consulta e a sugestão de transformação
  // precisam preservar inclusive o conteúdo original da receita.
  {
    const char *v1 = "v1 1 0 3 3 0 1\n";
    FILE *f = fopen(txtBad,"wb");
    EXIGIR(f && fputs(v1,f) >= 0, "receita v1");
    if (f) fclose(f);
    char legado[1024] = {0};
    EXIGIR(avatar_store_caminho_png(4,legado,sizeof legado) && strstr(legado,"-p4.png"),
           "caminho v1");
    SDL_Surface *ref = avatar_kit_compor(dirArte,l0);
    EXIGIR(ref && !avatar_kit_salvar_png(ref,legado) && avatar_store_existe(4), "PNG v1");
    EXIGIR(avatar_store_carregar_receita(4,&lido) && looksIguais(lido,l0), "leitura v1");
    EXIGIR(avatar_kit_valido_3d(avatar_kit_adaptar_3d(4,lido)) && !avatar_store_carregar_3d(4,NULL),
           "sugestao escreveu receita");
    unsigned char *bytes = lerArquivo(txtBad,&txtLen);
    EXIGIR(bytes && !strcmp(v1,(char *)bytes) && !compararSuperficieComPng(ref,legado),
           "sugestao alterou o par v1");
    SDL_FreeSurface(ref);
    free(bytes);
    avatar_store_apagar_perfil(4);
    EXIGIR(access(legado,F_OK) != 0 && access(txtBad,F_OK) != 0,"exclusao v1");
    puts("ok  v1 sem sufixo: consulta, sugestão sem escrita e exclusão");
  }

  // 8. A troca só acontece no commit. Cobrir todos os 12 campos, inclusive
  //     os dois índices hexadecimais e o PNG estático para clientes sem GL.
  avatar_store_definir_conta_teste(NULL);
  avatar_store_definir_dir_teste(NULL);
  NvLook3D novo = {11,6,3,4,3,10,0,6,2,3,2,0}, salvo;
  EXIGIR(!avatar_store_salvar(8,l0), "gravacao classica de controle");
  EXIGIR(!avatar_store_carregar_3d(8,NULL), "receita classica tratada como Studio");
  stubFalharDadosGravar = 1;
  EXIGIR(avatar_store_salvar_3d(8,novo) == -1, "erro de commit 3D ignorado");
  stubFalharDadosGravar = 0;
  EXIGIR(avatar_store_carregar_receita(8,&lido) && looksIguais(l0,lido),
         "falha 3D perdeu o classico");
  EXIGIR(!avatar_store_salvar_3d(8,novo) && avatar_store_existe(8), "gravacao 3D");
  EXIGIR(!avatar_store_carregar_receita(8,NULL), "receita 3D lida como classica");
  EXIGIR(avatar_store_carregar_3d(8,&salvo) && !memcmp(&salvo,&novo,sizeof novo), "reload 3D");
  char png3d[1024];
  EXIGIR(avatar_store_caminho_png(8,png3d,sizeof png3d), "caminho 3D");
  SDL_Surface *ref3d = avatar_kit_compor_3d(dirArte,novo,0);
  EXIGIR(ref3d && !compararSuperficieComPng(ref3d,png3d), "PNG 3D divergente");
  SDL_FreeSurface(ref3d);
  avatar_store_definir_conta_teste("outra-conta");
  EXIGIR(!avatar_store_carregar_3d(8,NULL), "vazou entre contas");
  avatar_store_apagar_perfil(8);
  avatar_store_definir_conta_teste(NULL);
  EXIGIR(avatar_store_existe(8), "perdeu avatar 3D de outra conta");
  novo.frame = 3; novo.lens = 4;
  EXIGIR(!avatar_store_salvar_3d(8,novo) && access(png3d,F_OK) != 0, "edicao 3D");
  EXIGIR(avatar_store_caminho_png(8,png3d,sizeof png3d), "novo caminho 3D");
  // A expansão usa c..f no rosto, nas armações e nos brincos. A leitura deve
  // sobreviver à perda do cache e à troca de uma receita mais antiga.
  for (int id = 12; id < AVATAR_3D_ROSTOS; id++) {
    novo = avatar_kit_exemplo_3d(id);
    novo.frame = AVATAR_3D_OCULOS - 1 - (id - 12);
    novo.lens = 4;
    novo.jewel = id;
    novo.side = 2;
    EXIGIR(!avatar_store_salvar_3d(8,novo) && access(png3d,F_OK) != 0, "salvar rosto %d",id);
    avatar_store_invalidar();
    EXIGIR(avatar_store_carregar_3d(8,&salvo) && !memcmp(&salvo,&novo,sizeof novo),
           "reabrir rosto %d com armação %d",id,novo.frame);
    EXIGIR(avatar_store_caminho_png(8,png3d,sizeof png3d), "caminho do rosto %d",id);
    ref3d = avatar_kit_compor_3d(dirArte,novo,AVATAR_3D_REPOUSO);
    EXIGIR(ref3d && !compararSuperficieComPng(ref3d,png3d), "PNG do rosto %d",id);
    SDL_FreeSurface(ref3d);
  }
  avatar_store_apagar_perfil(8);
  EXIGIR(!avatar_store_existe(8) && !avatar_store_carregar_3d(8,NULL) &&
         access(png3d,F_OK) != 0, "exclusao 3D nao removeu o par");
  EXIGIR(!stubLockBalance && !contarTemporarios(dirTmp), "resto de transacao 3D");
  puts("ok  Studio 3D: falha de commit, troca explícita, edição e exclusão isoladas");

  avatar_store_liberar();
  avatar_kit_liberar_cache();
  IMG_Quit();

  if (falhas > 0) {
    fprintf(stderr, "avatar_store: %d falha(s)\n", falhas);
    return 1;
  }
  printf("avatar_store: tudo ok\n");
  return 0;
}
