#define _DEFAULT_SOURCE
#include "ajustes.h"
#include "catalogo.h"
#include "gfx.h"
#include "homem6.h"
#include "nv_tokens.h"
#include "text.h"
#include "arte_medida.h"
#include "corviva.h"
#include "gpunivel.h"
#include "layout.h"
#include "legfontes.h"
#include "marco.h"
#include "perftv.h"
#include "tex_cache.h"

int perftv_enabled = 0, perftv_uploads = 0, perftv_blur = 0, perftv_glass = 0;
int arte_medida_ligada = 0;
float nv_cor_fundo_viva[3] = { 0.04f, 0.05f, 0.07f };
float nv_acento_viva[3] = { 0.36f, 0.56f, 0.96f };
float nv_grad_viva[3][3] = { { 0.04f, 0.05f, 0.07f }, { 0.06f, 0.08f, 0.12f }, { 0.03f, 0.04f, 0.06f } };
int nv_grad_ativo = 0;
float nv_ambiente_viva[4][3] = { {0} };
float nv_ambiente_forca = 0.0f;
float nv_tempo_viva = 0.0f;
float nv_luz_viva[3] = { 0.2f, 0.3f, 0.5f };

static int g_testeVidro = 0;
int ajustes_idioma(void) { return 0; }
void ajustes_acento(float *r, float *g, float *b) { *r = 0.36f; *g = 0.56f; *b = 0.96f; }
int ajustes_tinta_foco(void) { return 18; }
int ajustes_vidro(void) { return g_testeVidro; }
int ajustes_vidro_contorno(void) { return g_testeVidro; }
void ajustes_definir_vidro(int ligado) { g_testeVidro = ligado ? 1 : 0; }
int ajustes_home_layout(void) { return 1; }
float ajustes_vidro_opacidade(void) { return 0.78f; }
int ajustes_vidro_fosco(void) { return g_testeVidro; }
float ajustes_suavizar_degrades(void) { return 0.0f; }
int ajustes_vidro_qualidade(void) { return 2; }
int ajustes_profundidade(void) { return 0; }
float ajustes_profundidade_brilho(void) { return 0.0f; }
int arte_medida_resolver(void) { return 0; }
int arte_medida_amostra(unsigned tex, int modo, float texAsp, int contem,
                        float asp, const float *sub,
                        float x0, float y0, float x1, float y1, const int *clip,
                        int rtW, int rtH, float esc, float pxUnit,
                        int (*dims)(unsigned tex, int *w, int *h),
                        char *out, size_t n) {
  (void)tex; (void)modo; (void)texAsp; (void)contem; (void)asp; (void)sub;
  (void)x0; (void)y0; (void)x1; (void)y1; (void)clip; (void)rtW; (void)rtH;
  (void)esc; (void)pxUnit; (void)dims; (void)out; (void)n;
  return 0;
}
int gpun_fosco_vetado(void) { return 0; }
int gpun_opt_b2(void) { return 1; }
void gpun_opt_b2_atualizar(void) {}
int layout_modo_mobile(void) { return 0; }
const char *legfontes_caminho(int slot) { (void)slot; return NULL; }
unsigned legfontes_revisao(void) { return 0; }
void marco(const char *nome) { (void)nome; }
int tex_dims_gl(unsigned t, int *w, int *h) { (void)t; if (w) *w = 0; if (h) *h = 0; return 0; }
GLuint tex_obter_larg(const char *caminho, float largLayout) { (void)caminho; (void)largLayout; return 0; }
#include <SDL2/SDL.h>
#include <SDL2/SDL_image.h>
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { W = 1920, H = 1080 };

static float canalTok(unsigned cor, int shift) {
  return (float)((cor >> shift) & 255u) / 255.0f;
}

static void corTokRect(GfxRect rect, float raioPx, unsigned cor, float alfa) {
  float raio = raioPx > 0.0f ? raioPx / rect.h : 0.0f;
  if (raio > 0.5f) raio = 0.5f;
  gfx_cor(rect, raio, canalTok(cor, 24), canalTok(cor, 16), canalTok(cor, 8),
          canalTok(cor, 0) * alfa);
}

static GLuint criarTexArte(unsigned seed) {
  enum { TW = 128, TH = 128 };
  unsigned char pixels[TW * TH * 4];
  for (int row = 0; row < TH; row++) {
    for (int col = 0; col < TW; col++) {
      int idx = (row * TW + col) * 4;
      pixels[idx + 0] = (unsigned char)(38 + ((col * 160) / TW + seed * 37) % 180);
      pixels[idx + 1] = (unsigned char)(42 + ((row * 140) / TH + seed * 53) % 160);
      pixels[idx + 2] = (unsigned char)(68 + (((col + row) * 90) / (TW + TH) + seed * 71) % 160);
      pixels[idx + 3] = 255;
    }
  }
  GLuint tex = 0;
  glGenTextures(1, &tex);
  glBindTexture(GL_TEXTURE_2D, tex);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
  glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, TW, TH, 0, GL_RGBA, GL_UNSIGNED_BYTE, pixels);
  glBindTexture(GL_TEXTURE_2D, 0);
  return tex;
}

static void pintarFundoClaro(void) {
  glClearColor(0.76f, 0.78f, 0.84f, 1.0f);
  glClear(GL_COLOR_BUFFER_BIT);
  gfx_cor((GfxRect){ 0.0f, 0.0f, (float)W, (float)H * 0.5f }, 0.0f, 0.80f, 0.82f, 0.88f, 1.0f);
  gfx_cor((GfxRect){ 0.0f, (float)H * 0.5f, (float)W, (float)H * 0.5f }, 0.0f, 0.64f, 0.68f, 0.76f, 1.0f);
  for (int faixa = 0; faixa < 12; faixa++) {
    float posX = (float)(faixa * 160);
    gfx_cor((GfxRect){ posX, 0.0f, 80.0f, (float)H }, 0.0f, 0.90f, 0.86f, 0.78f, 0.28f);
  }
}

static void lerFbo(unsigned char *dst) {
  glFinish();
  glReadPixels(0, 0, W, H, GL_RGBA, GL_UNSIGNED_BYTE, dst);
}

static int compararBuffers(const unsigned char *bufA, const unsigned char *bufB,
                           int *outDiffPixels, int *outFirstX, int *outFirstY) {
  int maxDiff = 0;
  int diffPixels = 0;
  int firstX = -1, firstY = -1;
  for (int row = 0; row < H; row++) {
    for (int col = 0; col < W; col++) {
      int idx = (row * W + col) * 4;
      int pxMax = 0;
      for (int ch = 0; ch < 4; ch++) {
        int d = abs((int)bufA[idx + ch] - (int)bufB[idx + ch]);
        if (d > pxMax) pxMax = d;
      }
      if (pxMax > 0) {
        diffPixels++;
        if (firstX < 0) { firstX = col; firstY = H - 1 - row; }
        if (pxMax > maxDiff) maxDiff = pxMax;
      }
    }
  }
  if (outDiffPixels) *outDiffPixels = diffPixels;
  if (outFirstX) *outFirstX = firstX;
  if (outFirstY) *outFirstY = firstY;
  return maxDiff;
}

static void salvarPng(const char *dir, const char *nome, const unsigned char *rgbaBottomUp) {
  if (!dir || !dir[0]) return;
  char caminho[1024];
  snprintf(caminho, sizeof caminho, "%s/%s", dir, nome);
  FILE *existe = fopen(caminho, "rb");
  if (existe) {
    fclose(existe);
    fprintf(stderr, "ERRO: noclobber impediu sobrescrita de %s\n", caminho);
    exit(1);
  }
  unsigned char *topDown = (unsigned char *)malloc((size_t)W * H * 4);
  assert(topDown != NULL);
  for (int row = 0; row < H; row++) {
    memcpy(topDown + (size_t)row * W * 4,
           rgbaBottomUp + (size_t)(H - 1 - row) * W * 4,
           (size_t)W * 4);
  }
  SDL_Surface *surf = SDL_CreateRGBSurfaceWithFormatFrom(
      topDown, W, H, 32, W * 4, SDL_PIXELFORMAT_RGBA32);
  assert(surf != NULL);
  int rc = IMG_SavePNG(surf, caminho);
  SDL_FreeSurface(surf);
  free(topDown);
  if (rc != 0) {
    fprintf(stderr, "ERRO: IMG_SavePNG(%s): %s\n", caminho, IMG_GetError());
    exit(1);
  }
}

static void desenharCenaSolido(GLuint texA, GLuint texB, GLuint texC) {
  pintarFundoClaro();
  CatItem itemA = { 0 }, itemB = { 0 }, itemC = { 0 };
  snprintf(itemA.titulo, sizeof itemA.titulo, "Horizonte Azul");
  snprintf(itemA.genero, sizeof itemA.genero, "Ficção Científica");
  snprintf(itemA.meta, sizeof itemA.meta, "2026");
  snprintf(itemA.sinopse, sizeof itemA.sinopse, "Uma jornada pelos confins do sistema.");
  snprintf(itemA.tipo, sizeof itemA.tipo, "movie");
  itemA.progresso = 45;

  snprintf(itemB.titulo, sizeof itemB.titulo, "Cidade Noturna");
  snprintf(itemB.genero, sizeof itemB.genero, "Suspense");
  snprintf(itemB.meta, sizeof itemB.meta, "2025");
  snprintf(itemB.tipo, sizeof itemB.tipo, "series");
  itemB.temporada = 2;
  itemB.episodio = 4;

  snprintf(itemC.titulo, sizeof itemC.titulo, "Rota do Sul");
  snprintf(itemC.genero, sizeof itemC.genero, "Drama");
  snprintf(itemC.meta, sizeof itemC.meta, "2024");
  snprintf(itemC.tipo, sizeof itemC.tipo, "movie");

  // Cartoes M6 reais: Poster (repouso + foco), Paisagem, Rico, Empilhado, Retomar
  M6Cartao posterRep = {
    .estilo = M6_POSTER, .item = &itemA,
    .r = { 80.0f, 80.0f, 212.0f, 322.0f }, .f = 0.0f,
    .arte = texA, .arteAsp = 0.67f, .alfa = 1.0f
  };
  m6_cartao(&posterRep);

  M6Cartao posterFoco = {
    .estilo = M6_POSTER, .item = &itemB,
    .r = { 340.0f, 70.0f, 225.0f, 341.0f }, .f = 1.0f,
    .arte = texB, .arteAsp = 0.67f, .alfa = 1.0f
  };
  m6_cartao(&posterFoco);

  M6Cartao pais = {
    .estilo = M6_PAISAGEM, .item = &itemB,
    .r = { 620.0f, 90.0f, 444.0f, 250.0f }, .f = 1.0f,
    .arte = texC, .arteAsp = 1.77f, .alfa = 1.0f
  };
  m6_cartao(&pais);

  M6Cartao rico = {
    .estilo = M6_RICO, .item = &itemA,
    .r = { 1120.0f, 80.0f, 296.0f, 394.0f }, .f = 1.0f,
    .arte = texA, .arteAsp = 1.77f, .alfa = 1.0f
  };
  m6_cartao(&rico);

  M6Cartao emp = {
    .estilo = M6_EMPILHADO, .item = &itemC,
    .r = { 1470.0f, 90.0f, 382.0f, 339.0f }, .f = 0.6f,
    .rank = 1, .rankFim = 3,
    .pilha = { texA, texB, texC }, .pilhaAsp = { 0.67f, 0.67f, 0.67f },
    .alfa = 1.0f
  };
  m6_cartao(&emp);

  // Cartoes diretos com gfx_sombra_caixa_sob: raio 0, raio 16, raio 24, raio 36, dx/dy variados e pilula larga
  struct { GfxRect rect; float raio; float dx; float dy; float blur; } casos[] = {
    { {   80.0f, 540.0f, 280.0f, 220.0f },  0.0f,   0.0f, 14.0f, 28.0f },
    { {  420.0f, 540.0f, 300.0f, 220.0f }, 16.0f, -12.0f, 18.0f, 40.0f },
    { {  780.0f, 540.0f, 320.0f, 240.0f }, 24.0f,  18.0f, -8.0f, 32.0f },
    { { 1160.0f, 540.0f, 340.0f, 260.0f }, 36.0f,   0.0f, 16.0f, 36.0f },
    { { 1550.0f, 560.0f, 300.0f,  96.0f }, 48.0f,   0.0f, 12.0f, 28.0f },
  };
  for (size_t idx = 0; idx < sizeof(casos) / sizeof(casos[0]); idx++) {
    gfx_sombra_caixa_sob(casos[idx].rect, casos[idx].raio, casos[idx].dx, casos[idx].dy,
                         casos[idx].blur, NV_C_FLOW00_SHADOW, 1.0f);
    corTokRect(casos[idx].rect, casos[idx].raio, NV_C_GLASS_SOLID, 1.0f);
  }
}

static void desenharCenaVidro(GLuint texA) {
  pintarFundoClaro();
  CatItem itemV = { 0 };
  snprintf(itemV.titulo, sizeof itemV.titulo, "Coleção Especial");

  // 1) Cartao M6_PASTA (88% opacidade -> translucido, NAO pode vazar miolo)
  M6Cartao pastaCard = {
    .estilo = M6_PASTA, .item = NULL, .nome = "Estúdios",
    .r = { 100.0f, 110.0f, 382.0f, 215.0f }, .f = 1.0f, .alfa = 1.0f
  };
  m6_cartao(&pastaCard);

  // 2) Cartao em fade (alfa 0.65 < 0.999 -> translucido, NAO pode vazar miolo)
  M6Cartao fadeCard = {
    .estilo = M6_POSTER, .item = &itemV,
    .r = { 540.0f, 100.0f, 225.0f, 341.0f }, .f = 1.0f,
    .arte = texA, .arteAsp = 0.67f, .alfa = 0.65f
  };
  m6_cartao(&fadeCard);

  // 3) Cartao com gfx_opacidade_grupo = 0.72 (< 0.999 -> translucido)
  float opAnt = gfx_opacidade_grupo;
  gfx_opacidade_grupo = 0.72f;
  M6Cartao grupoCard = {
    .estilo = M6_PAISAGEM, .item = &itemV,
    .r = { 820.0f, 110.0f, 444.0f, 250.0f }, .f = 1.0f,
    .arte = texA, .arteAsp = 1.77f, .alfa = 1.0f
  };
  m6_cartao(&grupoCard);
  gfx_opacidade_grupo = opAnt;

  // 4) Painel em Vidro real (gfx_vidro_folha + NV_C_GLASS_ISLAND) com gfx_sombra_caixa_sob(..., alfaCartao=0.0)
  GfxRect painelVidro = { 1320.0f, 100.0f, 500.0f, 820.0f };
  gfx_sombra_caixa_sob(painelVidro, NV_R_ISLAND, 0.0f, 12.0f, 32.0f, NV_C_FLOW00_SHADOW, 0.0f);
  gfx_vidro_folha(painelVidro, (float)NV_R_ISLAND / painelVidro.h, 1.0f);
  corTokRect(painelVidro, NV_R_ISLAND, NV_C_GLASS_ISLAND, 1.0f);

  // 5) Painel translucido com gfx_sombra_caixa direto (como detmais.c / streams Vidro)
  GfxRect painelModal = { 120.0f, 520.0f, 640.0f, 420.0f };
  gfx_sombra_caixa(painelModal, NV_R_ISLAND_MODAL, 0.0f, 16.0f, 40.0f, NV_C_FLOW00_SHADOW);
  gfx_vidro_folha(painelModal, (float)NV_R_ISLAND_MODAL / painelModal.h, 1.0f);
  corTokRect(painelModal, NV_R_ISLAND_MODAL, NV_C_GLASS_MODAL, 1.0f);

  // 6) Cartao verTudo (sombraFora + vidro)
  M6Cartao verTudoCard = {
    .estilo = M6_POSTER, .item = NULL, .verTudo = 1, .verTudoN = 24,
    .r = { 840.0f, 520.0f, 225.0f, 341.0f }, .f = 1.0f, .alfa = 1.0f
  };
  m6_cartao(&verTudoCard);
}

static void desenharCenaEscala(float esc, float trScale) {
  pintarFundoClaro();
  float escAnt = gfx_escala();
  gfx_escala_sair(esc);
  if (trScale != 1.0f) gfx_transformar(480.0f, 360.0f, trScale, 20.0f, 15.0f);

  GfxRect cards[3] = {
    { 100.0f, 100.0f, 260.0f, 360.0f },
    { 440.0f, 120.0f, 420.0f, 240.0f },
    { 940.0f, 100.0f, 320.0f, 380.0f },
  };
  float raios[3] = { NV_R_CARD, NV_R_CONTAINER, NV_R_ISLAND };
  for (int idx = 0; idx < 3; idx++) {
    gfx_sombra_caixa_sob(cards[idx], raios[idx], 0.0f, 18.0f, 40.0f, NV_C_FLOW00_SHADOW, 1.0f);
    corTokRect(cards[idx], raios[idx], NV_C_GLASS_TINTA, 1.0f);
  }

  if (trScale != 1.0f) gfx_sem_transformar();
  gfx_escala_sair(escAnt);
}

static void desenharAnelIsolado(void) {
  pintarFundoClaro();
  GfxRect cardA = { 220.0f, 180.0f, 420.0f, 640.0f };
  GfxRect cardB = { 920.0f, 220.0f, 760.0f, 440.0f };
  gfx_sombra_caixa_sob(cardA, NV_R_CARD, 0.0f, 18.0f, 40.0f, NV_C_FLOW00_SHADOW, 1.0f);
  gfx_sombra_caixa_sob(cardB, NV_R_ISLAND, -8.0f, 16.0f, 36.0f, NV_C_FLOW00_SHADOW, 1.0f);
}

static double medirFillCartao(void) {
  gfx_novo_quadro();
  glClearColor(0.2f, 0.2f, 0.2f, 1.0f);
  glClear(GL_COLOR_BUFFER_BIT);
  gfx_sombra_caixa_sob((GfxRect){ 200.0f, 200.0f, 420.0f, 250.0f },
                       NV_R_CARD, 0.0f, 18.0f, 40.0f, NV_C_FLOW00_SHADOW, 1.0f);
  return gfx_fill_modo[GFX_SOMBRA_CX];
}

static void escreverOptOff(const char *conteudo) {
  FILE *arq = fopen("/tmp/nuvio-opt-off", "w");
  assert(arq != NULL);
  fputs(conteudo, arq);
  fclose(arq);
}

int main(int argc, char **argv) {
  const char *outDir = (argc > 1 && argv[1][0]) ? argv[1] : NULL;
  remove("/tmp/nuvio-opt-off");
  unsetenv("NUVIO_OPT_OFF");

  assert(SDL_Init(SDL_INIT_VIDEO) == 0);
#ifdef NV_LINUX_DESKTOP
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_ES);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 0);
#else
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 1);
#endif
  SDL_Window *win = SDL_CreateWindow("A5 sombra caixa", SDL_WINDOWPOS_UNDEFINED,
                                     SDL_WINDOWPOS_UNDEFINED, W, H,
                                     SDL_WINDOW_OPENGL | SDL_WINDOW_HIDDEN);
  if (!win) { fprintf(stderr, "SDL_CreateWindow failed: %s\n", SDL_GetError()); return 1; }
  SDL_GLContext ctx = SDL_GL_CreateContext(win);
  if (!ctx) { fprintf(stderr, "SDL_GL_CreateContext failed: %s\n", SDL_GetError()); return 1; }

  GLuint fbo = 0, fboTex = 0;
  glGenTextures(1, &fboTex);
  glBindTexture(GL_TEXTURE_2D, fboTex);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
  glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, W, H, 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL);
  glBindTexture(GL_TEXTURE_2D, 0);

  glGenFramebuffers(1, &fbo);
  glBindFramebuffer(GL_FRAMEBUFFER, fbo);
  glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, fboTex, 0);
  assert(glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE);

  glViewport(0, 0, W, H);
  gfx_tamanho_alvo(W, H);
  assert(gfx_iniciar());
  assert(txt_iniciar("deploy/app", 1.0f));
  ajustes_definir_vidro(1);

  // Aquecer 4 quadros para o programa de vidro ligar (link preguicoso a partir do 3o quadro)
  for (int frame = 0; frame < 4; frame++) {
    gfx_novo_quadro();
    pintarFundoClaro();
    gfx_vidro_folha((GfxRect){ 100.0f, 100.0f, 200.0f, 200.0f }, 0.1f, 1.0f);
  }

  GLuint texA = criarTexArte(1);
  GLuint texB = criarTexArte(2);
  GLuint texC = criarTexArte(3);

  unsigned char *bufOff = (unsigned char *)malloc((size_t)W * H * 4);
  unsigned char *bufOn = (unsigned char *)malloc((size_t)W * H * 4);
  unsigned char *bufExtra = (unsigned char *)malloc((size_t)W * H * 4);
  assert(bufOff && bufOn && bufExtra);

  // --- 1. Teste das chaves runtime (NUVIO_OPT_OFF e /tmp/nuvio-opt-off) ---
  setenv("NUVIO_OPT_OFF", "a5", 1);
  double fillEnvA5 = medirFillCartao();
  setenv("NUVIO_OPT_OFF", "a1,a5,b2", 1);
  double fillEnvLista = medirFillCartao();
  setenv("NUVIO_OPT_OFF", "all", 1);
  double fillEnvAll = medirFillCartao();
  setenv("NUVIO_OPT_OFF", "a2,a50", 1);
  double fillEnvOutro = medirFillCartao();
  unsetenv("NUVIO_OPT_OFF");
  double fillPadraoOn = medirFillCartao();

  escreverOptOff("a5\n");
  double fillArqA5 = medirFillCartao();
  escreverOptOff("a1 all\n");
  double fillArqAll = medirFillCartao();
  escreverOptOff("a2 a50\n");
  double fillArqOutro = medirFillCartao();
  remove("/tmp/nuvio-opt-off");
  double fillArqRemovido = medirFillCartao();

  printf("chaves: off_env=%.4f off_lista=%.4f off_all=%.4f off_arq=%.4f on=%.4f on_outro=%.4f on_restaurado=%.4f\n",
         fillEnvA5, fillEnvLista, fillEnvAll, fillArqA5, fillPadraoOn, fillEnvOutro, fillArqRemovido);
  assert(fabs(fillEnvA5 - fillEnvLista) < 1e-6);
  assert(fabs(fillEnvA5 - fillEnvAll) < 1e-6);
  assert(fabs(fillEnvA5 - fillArqA5) < 1e-6);
  assert(fabs(fillEnvA5 - fillArqAll) < 1e-6);
  assert(fabs(fillPadraoOn - fillEnvOutro) < 1e-6);
  assert(fabs(fillPadraoOn - fillArqOutro) < 1e-6);
  assert(fabs(fillPadraoOn - fillArqRemovido) < 1e-6);
  assert(fillPadraoOn < fillEnvA5 * 0.55);

  // --- 2. Cena Solido: OFF vs ON deve ser pixel-exata (max_diff == 0) + reducao real de fill ---
  ajustes_definir_vidro(0);
  setenv("NUVIO_OPT_OFF", "a5", 1);
  gfx_novo_quadro();
  desenharCenaSolido(texA, texB, texC);
  double solFillOff = gfx_fill_modo[GFX_SOMBRA_CX];
  lerFbo(bufOff);

  unsetenv("NUVIO_OPT_OFF");
  gfx_novo_quadro();
  desenharCenaSolido(texA, texB, texC);
  double solFillOn = gfx_fill_modo[GFX_SOMBRA_CX];
  lerFbo(bufOn);

  int diffPx = 0, fx = -1, fy = -1;
  int maxDiffSol = compararBuffers(bufOff, bufOn, &diffPx, &fx, &fy);
  double reducaoPct = (1.0 - solFillOn / solFillOff) * 100.0;
  printf("solido: max_diff=%d diff_px=%d first=(%d,%d) fill_off=%.4f fill_on=%.4f reducao=%.1f%%\n",
         maxDiffSol, diffPx, fx, fy, solFillOff, solFillOn, reducaoPct);
  assert(maxDiffSol == 0);
  assert(solFillOn < solFillOff * 0.55);
  salvarPng(outDir, "a5-solido-off.png", bufOff);
  salvarPng(outDir, "a5-solido-on.png", bufOn);

  // --- 3. Cena Vidro / Translucido: OFF vs ON deve ser pixel-exata (max_diff == 0) ---
  ajustes_definir_vidro(1);
  setenv("NUVIO_OPT_OFF", "a5", 1);
  gfx_novo_quadro();
  desenharCenaVidro(texA);
  double vidFillOff = gfx_fill_modo[GFX_SOMBRA_CX];
  lerFbo(bufOff);

  unsetenv("NUVIO_OPT_OFF");
  gfx_novo_quadro();
  desenharCenaVidro(texA);
  double vidFillOn = gfx_fill_modo[GFX_SOMBRA_CX];
  lerFbo(bufOn);

  int maxDiffVid = compararBuffers(bufOff, bufOn, &diffPx, &fx, &fy);
  printf("vidro: max_diff=%d diff_px=%d first=(%d,%d) fill_off=%.4f fill_on=%.4f\n",
         maxDiffVid, diffPx, fx, fy, vidFillOff, vidFillOn);
  assert(maxDiffVid == 0);
  assert(fabs(vidFillOn - vidFillOff) < 1e-6);
  salvarPng(outDir, "a5-vidro-off.png", bufOff);
  salvarPng(outDir, "a5-vidro-on.png", bufOn);

  // --- 4. Multiplas escalas (gfx_escala_sair + gfx_transformar) com cantos arredondados ---
  struct { float esc; float tr; } escalas[] = {
    { 0.75f,  1.00f },
    { 1.00f,  1.00f },
    { 1.125f, 1.00f },
    { 1.25f,  1.00f },
    { 1.00f,  0.65f },
    { 1.00f,  1.15f },
  };
  for (size_t idx = 0; idx < sizeof(escalas) / sizeof(escalas[0]); idx++) {
    setenv("NUVIO_OPT_OFF", "a5", 1);
    gfx_novo_quadro();
    desenharCenaEscala(escalas[idx].esc, escalas[idx].tr);
    double fOff = gfx_fill_modo[GFX_SOMBRA_CX];
    lerFbo(bufOff);

    unsetenv("NUVIO_OPT_OFF");
    gfx_novo_quadro();
    desenharCenaEscala(escalas[idx].esc, escalas[idx].tr);
    double fOn = gfx_fill_modo[GFX_SOMBRA_CX];
    lerFbo(bufOn);

    int md = compararBuffers(bufOff, bufOn, &diffPx, &fx, &fy);
    printf("escala(%.3f,tr=%.2f): max_diff=%d diff_px=%d fill_off=%.4f fill_on=%.4f\n",
           escalas[idx].esc, escalas[idx].tr, md, diffPx, fOff, fOn);
    assert(md == 0);
    assert(fOn < fOff * 0.55);
  }

  // --- 5. Anel isolado (sem cartao por cima): miolo intacto no fundo, anel externo identico ---
  gfx_novo_quadro();
  pintarFundoClaro();
  lerFbo(bufExtra);

  unsetenv("NUVIO_OPT_OFF");
  gfx_novo_quadro();
  desenharAnelIsolado();
  lerFbo(bufOn);

  // Centro de cardA (430, 500) deve ser igual ao fundo puro (miolo nao sombreado!)
  int cx = 430, cy = H - 1 - 500;
  int cIdx = (cy * W + cx) * 4;
  assert(memcmp(bufOn + cIdx, bufExtra + cIdx, 4) == 0);
  // Exterior de cardA (220 - 14, 500) deve estar escurecido pela sombra
  int ex = 206, ey = H - 1 - 500;
  int eIdx = (ey * W + ex) * 4;
  assert(bufOn[eIdx] < bufExtra[eIdx]);
  salvarPng(outDir, "a5-anel-isolado-on.png", bufOn);

  assert(glGetError() == GL_NO_ERROR);
  printf("gfx_sombra_caixa_a5: PASS\n");

  remove("/tmp/nuvio-opt-off");
  free(bufOff);
  free(bufOn);
  free(bufExtra);
  glDeleteTextures(1, &texA);
  glDeleteTextures(1, &texB);
  glDeleteTextures(1, &texC);
  glBindFramebuffer(GL_FRAMEBUFFER, 0);
  glDeleteFramebuffers(1, &fbo);
  glDeleteTextures(1, &fboTex);
  gfx_encerrar();
  SDL_GL_DeleteContext(ctx);
  SDL_DestroyWindow(win);
  SDL_Quit();
  return 0;
}
