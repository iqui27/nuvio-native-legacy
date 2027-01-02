// A2 (Home M6: veus so onde tem cor — gfx_degrade em sub-retangulo):
// prova deterministica em FBO GLES2 1920x1080 comparando A2 OFF vs A2 ON
// byte-a-byte (max_diff == 0) nos cenarios H1-H4, fronteiras 72%/50%,
// dither ativo, cartoes arredondados e chave runtime (NUVIO_OPT_OFF e
// /tmp/nuvio-opt-off). Com --capturas <dir>, tambem gera PNGs pt da Home M6
// (Vidro e Solido, A2 OFF vs ON + diff).
#include <SDL2/SDL.h>
#include <SDL2/SDL_image.h>
#include "gl_compat.h"
#include "addons.h"
#include "ajustes.h"
#include "artehero.h"
#include "catalogo.h"
#include "corviva.h"
#include "dados.h"
#include "gfx.h"
#include "home.h"
#include "homem6.h"
#include "idioma.h"
#include "ilha.h"
#include "layout.h"
#include "menu.h"
#include "nv_tokens.h"
#include "posterprov.h"
#include "tex_cache.h"
#include "text.h"
#include <assert.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#define LARGURA 1920
#define ALTURA  1080
#define OPT_OFF_ARQ "/tmp/nuvio-opt-off"

typedef struct {
  int maxDiff;
  long pixelsDiff;
  int primX;
  int primY;
} DiffRes;

static void escreverArquivo(const char *caminho, const char *conteudo) {
  FILE *arquivo = fopen(caminho, "w");
  assert(arquivo != NULL);
  fputs(conteudo, arquivo);
  fclose(arquivo);
}

static void limparChavesOpt(void) {
  unsetenv("NUVIO_OPT_OFF");
  unlink(OPT_OFF_ARQ);
}

static GLuint criarTexturaPadrao(void) {
  unsigned char *pixels = malloc((size_t)LARGURA * ALTURA * 4u);
  assert(pixels != NULL);
  for (int py = 0; py < ALTURA; py++) {
    for (int px = 0; px < LARGURA; px++) {
      int bloco = ((px / 17) ^ (py / 13)) & 1;
      int faixa72 = (px >= 1378 && px <= 1388);
      int faixa50 = (py >= 534 && py <= 546) || (py >= 258 && py <= 270);
      unsigned char red = (unsigned char)((px * 251 / LARGURA + (bloco ? 45 : 15)) & 255);
      unsigned char green = (unsigned char)((py * 241 / ALTURA + ((px ^ py) & 31)) & 255);
      unsigned char blue = (unsigned char)(((px + py) * 197 / (LARGURA + ALTURA) + (bloco ? 20 : 80)) & 255);
      if (faixa72 || faixa50) {
        red = (unsigned char)(180 + (px & 63));
        green = (unsigned char)(140 + (py & 63));
        blue = (unsigned char)(110 + ((px + py) & 63));
      }
      size_t off = ((size_t)py * LARGURA + (size_t)px) * 4u;
      pixels[off + 0] = red;
      pixels[off + 1] = green;
      pixels[off + 2] = blue;
      pixels[off + 3] = 255;
    }
  }
  GLuint tex = 0;
  glGenTextures(1, &tex);
  glBindTexture(GL_TEXTURE_2D, tex);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
  glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, LARGURA, ALTURA, 0, GL_RGBA, GL_UNSIGNED_BYTE, pixels);
  free(pixels);
  return tex;
}

static void criarFbo(GLuint *outFbo, GLuint *outTex) {
  GLuint fbo = 0, tex = 0;
  glGenTextures(1, &tex);
  glBindTexture(GL_TEXTURE_2D, tex);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
  glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, LARGURA, ALTURA, 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL);
  glGenFramebuffers(1, &fbo);
  glBindFramebuffer(GL_FRAMEBUFFER, fbo);
  glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, tex, 0);
  assert(glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE);
  glBindFramebuffer(GL_FRAMEBUFFER, 0);
  *outFbo = fbo;
  *outTex = tex;
}

static DiffRes compararRgba(const unsigned char *bufA, const unsigned char *bufB,
                            unsigned char *bufDiffOut) {
  DiffRes res = { 0, 0, -1, -1 };
  for (int py = 0; py < ALTURA; py++) {
    for (int px = 0; px < LARGURA; px++) {
      size_t off = ((size_t)py * LARGURA + (size_t)px) * 4u;
      int dr = abs((int)bufA[off + 0] - (int)bufB[off + 0]);
      int dg = abs((int)bufA[off + 1] - (int)bufB[off + 1]);
      int db = abs((int)bufA[off + 2] - (int)bufB[off + 2]);
      int da = abs((int)bufA[off + 3] - (int)bufB[off + 3]);
      int dmax = dr;
      if (dg > dmax) dmax = dg;
      if (db > dmax) dmax = db;
      if (da > dmax) dmax = da;
      if (dmax > 0) {
        res.pixelsDiff++;
        if (dmax > res.maxDiff) {
          res.maxDiff = dmax;
          res.primX = px;
          res.primY = py;
        }
      }
      if (bufDiffOut) {
        int ampR = dr * 16; if (ampR > 255) ampR = 255;
        int ampG = dg * 16; if (ampG > 255) ampG = 255;
        int ampB = db * 16; if (ampB > 255) ampB = 255;
        bufDiffOut[off + 0] = (unsigned char)ampR;
        bufDiffOut[off + 1] = (unsigned char)ampG;
        bufDiffOut[off + 2] = (unsigned char)ampB;
        bufDiffOut[off + 3] = 255;
      }
    }
  }
  return res;
}

static void salvarPngDeGl(const unsigned char *glPixels, const char *caminho) {
  SDL_Surface *surf = SDL_CreateRGBSurfaceWithFormat(0, LARGURA, ALTURA, 32, SDL_PIXELFORMAT_RGBA32);
  assert(surf != NULL);
  for (int py = 0; py < ALTURA; py++) {
    unsigned char *linha = (unsigned char *)surf->pixels + py * surf->pitch;
    memcpy(linha, glPixels + (size_t)(ALTURA - 1 - py) * LARGURA * 4u, (size_t)LARGURA * 4u);
    for (int px = 0; px < LARGURA; px++) linha[px * 4 + 3] = 255;
  }
  assert(IMG_SavePNG(surf, caminho) == 0);
  SDL_FreeSurface(surf);
}

typedef void (*DesenhaCenaFn)(GLuint bgTex);

static void cenaH1Moderna(GLuint bgTex) {
  GfxRect hero = { 0.0f, 0.0f, NV_TELA_W, NV_TELA_H };
  gfx_rect(hero, bgTex, GFX_ARTE, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 1.0f, 1.0f);
  m6_hero_veus(hero);
}

static void cenaH2ModernaFileiras(GLuint bgTex) {
  GfxRect hero = { 0.0f, 0.0f, NV_TELA_W, NV_TELA_H };
  gfx_rect(hero, bgTex, GFX_ARTE, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 1.0f, 1.0f);
  m6_hero_veus(hero);
  m6_veu_fileiras();
}

static void cenaH3PadraoECartoes(GLuint bgTex) {
  GfxRect tela = { 0.0f, 0.0f, NV_TELA_W, NV_TELA_H };
  GfxRect hero = { 0.0f, 0.0f, NV_TELA_W, 528.0f };
  gfx_rect(tela, bgTex, GFX_ARTE, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 1.0f, 1.0f);
  m6_hero_veus(hero);
  // Cartoes M6 arredondados com paradas reais de homem6.c (veu2)
  {
    const float posA[2] = { 0.34f, 1.0f };
    const unsigned corA[2] = { NV_C_FLOW00_VIGNETTE_OPEN, NV_C_FLOW00_VIGNETTE_EDGE };
    gfx_degrade((GfxRect){ 96.0f, 580.0f, 380.0f, 214.0f }, 16.0f, 0, 2, posA, corA);
  }
  {
    const float posB[2] = { 0.55f, 1.0f };
    const unsigned corB[2] = { NV_C_FLOW00_VIGNETTE_OPEN, NV_C_FLOW00_VIGNETTE_EDGE };
    gfx_degrade((GfxRect){ 520.0f, 580.0f, 240.0f, 360.0f }, 16.0f, 0, 2, posB, corB);
  }
  {
    const float posC[2] = { 0.30f, 1.0f };
    const unsigned corC[2] = { NV_C_FLOW00_VIGNETTE_OPEN, NV_C_FLOW00_VIGNETTE_EDGE };
    gfx_degrade((GfxRect){ 810.0f, 580.0f, 420.0f, 236.0f }, 18.0f, 0, 2, posC, corC);
  }
}

static void cenaH4Dinamica(GLuint bgTex) {
  GfxRect hero = { 0.0f, 0.0f, NV_TELA_W, NV_TELA_H };
  gfx_rect(hero, bgTex, GFX_ARTE, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 1.0f, 1.0f);
  gfx_opacidade_grupo = 0.78f;
  m6_hero_veus(hero);
  gfx_opacidade_grupo = 1.0f;
  m6_veu_dinamica(40.0f, 0.85f);
}

static void cenaBordasECasosExtremos(GLuint bgTex) {
  GfxRect tela = { 0.0f, 0.0f, NV_TELA_W, NV_TELA_H };
  gfx_rect(tela, bgTex, GFX_ARTE, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 1.0f, 1.0f);
  // Degrau descontinuo em 0.50 (vertical) e 0.50 (horizontal)
  {
    const float posV[3] = { 0.50f, 0.50f, 1.0f };
    const unsigned corV[3] = { NV_C_FLOW00_HERO_SCRIM_OPEN, NV_C_FLOW00_HERO_SCRIM_90, NV_C_BG_NEUTRAL };
    gfx_degrade((GfxRect){ 60.0f, 60.0f, 500.0f, 400.0f }, 0.0f, 0, 3, posV, corV);
  }
  {
    const float posH[3] = { 0.0f, 0.50f, 0.50f };
    const unsigned corH[3] = { NV_C_FLOW00_HERO_SCRIM_95, NV_C_FLOW00_HERO_SCRIM_65, NV_C_FLOW00_HERO_SCRIM_OPEN };
    gfx_degrade((GfxRect){ 620.0f, 60.0f, 500.0f, 400.0f }, 0.0f, 1, 3, posH, corH);
  }
  // Degrade 100% transparente (alfa 0 em todas as paradas)
  {
    const float posZ[2] = { 0.0f, 1.0f };
    const unsigned corZ[2] = { NV_C_FLOW00_HERO_SCRIM_OPEN, NV_C_FLOW00_HERO_SCRIM_OPEN };
    gfx_degrade((GfxRect){ 1200.0f, 60.0f, 600.0f, 400.0f }, 0.0f, 1, 2, posZ, corZ);
  }
  // Paradas fora de ordem (fallback obrigatorio para retangulo cheio)
  {
    const float posInv[3] = { 0.60f, 0.20f, 0.90f };
    const unsigned corInv[3] = { NV_C_FLOW00_HERO_SCRIM_OPEN, NV_C_FLOW00_HERO_SCRIM_65, NV_C_BG_NEUTRAL };
    gfx_degrade((GfxRect){ 60.0f, 540.0f, 500.0f, 400.0f }, 0.0f, 0, 3, posInv, corInv);
  }
  // Faixa ativa central com alfa 0 nas duas pontas
  {
    const float posMid[4] = { 0.20f, 0.45f, 0.65f, 0.80f };
    const unsigned corMid[4] = {
      NV_C_FLOW00_HERO_SCRIM_OPEN, NV_C_FLOW00_HERO_SCRIM_65,
      NV_C_FLOW00_HERO_SCRIM_90, NV_C_FLOW00_HERO_SCRIM_OPEN
    };
    gfx_degrade((GfxRect){ 620.0f, 540.0f, 1200.0f, 440.0f }, 12.0f, 1, 4, posMid, corMid);
  }
}

static void renderizarCenaFbo(GLuint fbo, GLuint bgTex, DesenhaCenaFn fn,
                              unsigned char *outRgba, float *outFillGrad4) {
  glBindFramebuffer(GL_FRAMEBUFFER, fbo);
  glViewport(0, 0, LARGURA, ALTURA);
  gfx_tamanho_alvo(LARGURA, ALTURA);
  gfx_novo_quadro();
  glClearColor(0.05f, 0.06f, 0.08f, 1.0f);
  glClear(GL_COLOR_BUFFER_BIT);
  fn(bgTex);
  glReadPixels(0, 0, LARGURA, ALTURA, GL_RGBA, GL_UNSIGNED_BYTE, outRgba);
  *outFillGrad4 = gfx_fill_modo[GFX_GRAD4];
  glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

static void verificarCenario(const char *nome, GLuint fbo, GLuint bgTex, DesenhaCenaFn fn,
                             float reducaoMinima, unsigned char *bufOff, unsigned char *bufOn) {
  float fillOff = 0.0f, fillOn = 0.0f;

  limparChavesOpt();
  setenv("NUVIO_OPT_OFF", "a2", 1);
  renderizarCenaFbo(fbo, bgTex, fn, bufOff, &fillOff);

  limparChavesOpt();
  renderizarCenaFbo(fbo, bgTex, fn, bufOn, &fillOn);

  DiffRes diff = compararRgba(bufOff, bufOn, NULL);
  printf("[a2-fbo] %-22s fill_grad4: OFF=%.4f ON=%.4f (delta=%.4f) max_diff=%d diff_px=%ld\n",
         nome, fillOff, fillOn, fillOff - fillOn, diff.maxDiff, diff.pixelsDiff);
  if (diff.maxDiff != 0 || diff.pixelsDiff != 0) {
    fprintf(stderr, "FALHA paridade em %s: max_diff=%d diff_px=%ld primeiro=(%d,%d)\n",
            nome, diff.maxDiff, diff.pixelsDiff, diff.primX, diff.primY);
    exit(1);
  }
  if (fillOff - fillOn < reducaoMinima) {
    fprintf(stderr, "FALHA reducao de fill em %s: esperado >= %.4f, obtido %.4f\n",
            nome, reducaoMinima, fillOff - fillOn);
    exit(1);
  }
}

static void verificarChavesRuntime(GLuint fbo, GLuint bgTex, unsigned char *bufTmp) {
  float fill = 0.0f;

  limparChavesOpt();
  renderizarCenaFbo(fbo, bgTex, cenaH1Moderna, bufTmp, &fill);
  assert(fill < 1.30f);

  setenv("NUVIO_OPT_OFF", "a2", 1);
  renderizarCenaFbo(fbo, bgTex, cenaH1Moderna, bufTmp, &fill);
  assert(fill > 1.95f);

  setenv("NUVIO_OPT_OFF", "ALL", 1);
  renderizarCenaFbo(fbo, bgTex, cenaH1Moderna, bufTmp, &fill);
  assert(fill > 1.95f);

  setenv("NUVIO_OPT_OFF", "a1,a20,a5", 1);
  renderizarCenaFbo(fbo, bgTex, cenaH1Moderna, bufTmp, &fill);
  assert(fill < 1.30f);

  limparChavesOpt();
  escreverArquivo(OPT_OFF_ARQ, "a1 a2\n");
  renderizarCenaFbo(fbo, bgTex, cenaH1Moderna, bufTmp, &fill);
  assert(fill > 1.95f);

  escreverArquivo(OPT_OFF_ARQ, "all\n");
  renderizarCenaFbo(fbo, bgTex, cenaH1Moderna, bufTmp, &fill);
  assert(fill > 1.95f);

  escreverArquivo(OPT_OFF_ARQ, "a20 ba2 a2x\n");
  renderizarCenaFbo(fbo, bgTex, cenaH1Moderna, bufTmp, &fill);
  assert(fill < 1.30f);

  limparChavesOpt();
  printf("[a2-chave] NUVIO_OPT_OFF e /tmp/nuvio-opt-off OK (a2, all, fronteira de token)\n");
}

static void prepararHomePt(const char *dirDados, int vidroOn) {
  char cam[700];
  snprintf(cam, sizeof cam, "%s/salvar-perguntado.txt", dirDados);
  escreverArquivo(cam, "1\n");

  snprintf(cam, sizeof cam, "%s/ajustes.txt", dirDados);
  FILE *arq = fopen(cam, "w");
  assert(arq != NULL);
  fprintf(arq,
          "idioma %d\ntrailerHero 0\nhomeLayoutLocal %d\nvidroLocal %d\n"
          "socialLocal 1\nheroSectionEnabled 0\nanimacoes 1\n"
          "itensFileiraLocal 2\nrelogioTelaLocal 1\nselected_theme 6\n"
          "escalaTextoLocal 2\nescalaTextoVersaoLocal 1\n"
          "vidroQualidadeLocal 2\nvidroFoscoLocal 1\n"
          "performanceAutoVersaoLocal 1\nvidroOpacVersaoLocal 1\n",
          IDIOMA_PT, HOME_LAYOUT_MODERNA, vidroOn ? 0 : 1);
  fclose(arq);

  ajustes_dir(dirDados);
  ajustes_definir_vidro(vidroOn);
  assert(ajustes_idioma() == IDIOMA_PT);
  assert(ajustes_vidro() == (vidroOn ? 1 : 0));
  gfx_escala_txt_definir(ajustes_escala_texto());
  artehero_fundo_addon(ajustes_fundo_addon());
  posterprov_preferir_addon(ajustes_poster_addon());
}

static void popularCatalogoSinteticoPt(void) {
  static const char *TITULOS[] = {
    "Duna: Parte Dois", "A Chegada", "Interestelar", "Blade Runner 2049",
    "Oppenheimer", "Vidas Passadas", "Pulp Fiction", "Batman"
  };
  static const char *SINOPSES[] = {
    "Paul Atreides une-se a Chani e aos Fremen em busca de justica no deserto de Arrakis.",
    "Uma linguista tenta decifrar o idioma de naves que pousam em diferentes pontos da Terra.",
    "Uma equipe de exploradores atravessa um buraco de minhoca para garantir o futuro da humanidade.",
    "Um novo agente descobre um segredo enterrado que pode mergulhar a sociedade no caos."
  };
  static CatItem itens[14];
  static CatFileira fileiras[2];
  memset(itens, 0, sizeof itens);
  memset(fileiras, 0, sizeof fileiras);

  snprintf(fileiras[0].chave, sizeof fileiras[0].chave, "a2-em-alta");
  snprintf(fileiras[0].titulo, sizeof fileiras[0].titulo, "Em alta no cinema");
  snprintf(fileiras[0].tipo, sizeof fileiras[0].tipo, "movie");
  snprintf(fileiras[0].base, sizeof fileiras[0].base, "https://addon.invalid/x");
  snprintf(fileiras[0].catId, sizeof fileiras[0].catId, "a2-em-alta");
  fileiras[0].ini = 0;
  fileiras[0].n = 8;

  snprintf(fileiras[1].chave, sizeof fileiras[1].chave, "a2-recomendados");
  snprintf(fileiras[1].titulo, sizeof fileiras[1].titulo, "Recomendados para hoje");
  snprintf(fileiras[1].tipo, sizeof fileiras[1].tipo, "movie");
  snprintf(fileiras[1].base, sizeof fileiras[1].base, "https://addon.invalid/x");
  snprintf(fileiras[1].catId, sizeof fileiras[1].catId, "a2-recomendados");
  fileiras[1].ini = 8;
  fileiras[1].n = 6;

  for (int idx = 0; idx < 14; idx++) {
    int base = idx < 8 ? idx : (idx - 8 + 2);
    CatItem *item = &itens[idx];
    snprintf(item->imdb, sizeof item->imdb, "tt99000%02d", base + 1);
    snprintf(item->tipo, sizeof item->tipo, "movie");
    snprintf(item->titulo, sizeof item->titulo, "%s", TITULOS[base % 8]);
    snprintf(item->sinopse, sizeof item->sinopse, "%s", SINOPSES[base % 4]);
    snprintf(item->genero, sizeof item->genero, "Ficcao cientifica");
    snprintf(item->meta, sizeof item->meta, "2024 · 2 h 46");
    snprintf(item->poster, sizeof item->poster, "deploy/app/art/poster/%02d.jpg", (base % 30) + 1);
    snprintf(item->backdrop, sizeof item->backdrop, "deploy/app/art/%02d.jpg", (base % 30) + 1);
    snprintf(item->backdropCatalogo, sizeof item->backdropCatalogo, "%s", item->backdrop);
    snprintf(item->logo, sizeof item->logo, "deploy/app/art/logo/%02d.png", base % 10);
    item->nota = 85 - (base % 8);
    item->ranking = (idx < 8 ? idx : idx - 8) + 1;
  }
  cat_definir_tudo(itens, 14, fileiras, 2);
}

static void desenharQuadroHome(SDL_Window *janela, float dt, Uint32 agora) {
  SDL_PumpEvents();
  tex_bombear(16);
  home_atualizar(dt, agora);
  corviva_quadro(dt, ajustes_cor_viva(), ajustes_cor_logo(), ajustes_animacoes_reduzidas());
  menu_pilula_mostrar(1.0f);
  menu_atualizar(dt, agora);
  txt_novo_quadro();
  tex_novo_quadro();
  gfx_novo_quadro();
  gfx_ambiente_preparar();
  glClearColor(NV_COR_FUNDO_R, NV_COR_FUNDO_G, NV_COR_FUNDO_B, 1.0f);
  glClear(GL_COLOR_BUFFER_BIT);
  gfx_ambiente(1.0f);
  home_desenhar(agora);
  home_holofote_desenhar(agora);
  menu_desenhar(agora);
  ilha_relogio_visivel(1);
  ilha_posicionar(1);
  ilha_desenhar(agora);
  (void)janela;
}

static void capturarHomeMaterial(SDL_Window *janela, const char *dirDados,
                                 const char *dirCap, int vidroOn,
                                 unsigned char *bufOff, unsigned char *bufOn,
                                 unsigned char *bufDiff) {
  const char *tag = vidroOn ? "vidro" : "solido";
  char camOff[700], camOn[700], camDiff[700];
  snprintf(camOff, sizeof camOff, "%s/home-pt-%s-a2-off.png", dirCap, tag);
  snprintf(camOn, sizeof camOn, "%s/home-pt-%s-a2-on.png", dirCap, tag);
  snprintf(camDiff, sizeof camDiff, "%s/home-pt-%s-diff.png", dirCap, tag);

  limparChavesOpt();
  prepararHomePt(dirDados, vidroOn);
  popularCatalogoSinteticoPt();

  Uint32 agora = 10000;
  for (int passo = 0; passo < 90; passo++) {
    agora += 16;
    desenharQuadroHome(janela, 1.0f / 60.0f, agora);
    SDL_GL_SwapWindow(janela);
  }
  agora += 16;

  setenv("NUVIO_OPT_OFF", "a2", 1);
  desenharQuadroHome(janela, 0.0f, agora);
  glReadPixels(0, 0, LARGURA, ALTURA, GL_RGBA, GL_UNSIGNED_BYTE, bufOff);
  float fillOff = gfx_fill_modo[GFX_GRAD4];
  SDL_GL_SwapWindow(janela);

  limparChavesOpt();
  desenharQuadroHome(janela, 0.0f, agora);
  glReadPixels(0, 0, LARGURA, ALTURA, GL_RGBA, GL_UNSIGNED_BYTE, bufOn);
  float fillOn = gfx_fill_modo[GFX_GRAD4];
  SDL_GL_SwapWindow(janela);

  DiffRes diff = compararRgba(bufOff, bufOn, bufDiff);
  printf("[a2-home-pt] material=%-6s fill_grad4: OFF=%.4f ON=%.4f (delta=%.4f) max_diff=%d diff_px=%ld\n",
         tag, fillOff, fillOn, fillOff - fillOn, diff.maxDiff, diff.pixelsDiff);

  salvarPngDeGl(bufOff, camOff);
  salvarPngDeGl(bufOn, camOn);
  salvarPngDeGl(bufDiff, camDiff);

  if (diff.maxDiff != 0 || diff.pixelsDiff != 0) {
    fprintf(stderr, "FALHA paridade Home pt (%s): max_diff=%d diff_px=%ld primeiro=(%d,%d)\n",
            tag, diff.maxDiff, diff.pixelsDiff, diff.primX, diff.primY);
    exit(1);
  }
  assert(fillOff - fillOn >= 0.70f);
}

int main(int argc, char **argv) {
  const char *dirCap = NULL;
  for (int argi = 1; argi < argc; argi++) {
    if (!strcmp(argv[argi], "--capturas") && argi + 1 < argc) {
      dirCap = argv[++argi];
    }
  }

  dados_iniciar("deploy/app/art");
  const char *dirDados = dados_dir();
  assert(dirDados != NULL);

  assert(SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER) == 0);
  IMG_Init(IMG_INIT_PNG | IMG_INIT_JPG);
#ifdef NV_LINUX_DESKTOP
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_ES);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 0);
  SDL_GL_SetAttribute(SDL_GL_ALPHA_SIZE, 8);
#else
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 1);
#endif
  SDL_Window *janela = SDL_CreateWindow("Nuvio: A2 Veus Subrect Parity",
                                        SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
                                        LARGURA, ALTURA, SDL_WINDOW_OPENGL | SDL_WINDOW_SHOWN);
  assert(janela != NULL);
  SDL_GLContext gl = SDL_GL_CreateContext(janela);
  assert(gl != NULL);
  SDL_GL_SetSwapInterval(0);
  glViewport(0, 0, LARGURA, ALTURA);
  gfx_tamanho_alvo(LARGURA, ALTURA);
  assert(gfx_iniciar());
  assert(txt_iniciar("deploy/app", 1));
  tex_iniciar(128);
  gfx_borrao_iniciar(480, 270);
  artehero_definir_falhou(tex_falhou);
  {
    char cache[700];
    snprintf(cache, sizeof cache, "%s/cache", dirDados);
    tex_cache_dir(cache);
  }
  gfx_icones_dir("deploy/app/art");

  // Garante dither ligado para validar invariancia de nv_dither com uSub.
  assert(ajustes_suavizar_degrades() >= 1.0f);

  GLuint bgTex = criarTexturaPadrao();
  GLuint fbo = 0, fboTex = 0;
  criarFbo(&fbo, &fboTex);

  size_t bytes = (size_t)LARGURA * ALTURA * 4u;
  unsigned char *bufOff = malloc(bytes);
  unsigned char *bufOn = malloc(bytes);
  unsigned char *bufDiff = malloc(bytes);
  assert(bufOff && bufOn && bufDiff);

  verificarCenario("H1-moderna-hero", fbo, bgTex, cenaH1Moderna, 0.75f, bufOff, bufOn);
  verificarCenario("H2-moderna-fileiras", fbo, bgTex, cenaH2ModernaFileiras, 0.75f, bufOff, bufOn);
  verificarCenario("H3-padrao-cartoes", fbo, bgTex, cenaH3PadraoECartoes, 0.38f, bufOff, bufOn);
  verificarCenario("H4-dinamica-veus", fbo, bgTex, cenaH4Dinamica, 0.75f, bufOff, bufOn);
  verificarCenario("bordas-e-extremos", fbo, bgTex, cenaBordasECasosExtremos, 0.25f, bufOff, bufOn);
  verificarChavesRuntime(fbo, bgTex, bufOn);

  if (dirCap) {
    prepararHomePt(dirDados, 1);
    menu_iniciar();
    assert(home_iniciar("deploy/app/art"));
    AddonRemoto addon = { .nome = "Fixture", .url = "http://127.0.0.1:1/manifest.json", .ativo = 1 };
    assert(addons_definir_lista(&addon, 1));
    capturarHomeMaterial(janela, dirDados, dirCap, 1, bufOff, bufOn, bufDiff);
    capturarHomeMaterial(janela, dirDados, dirCap, 0, bufOff, bufOn, bufDiff);
  }

  limparChavesOpt();
  free(bufOff);
  free(bufOn);
  free(bufDiff);
  glDeleteFramebuffers(1, &fbo);
  glDeleteTextures(1, &fboTex);
  glDeleteTextures(1, &bgTex);
  tex_encerrar();
  txt_encerrar();
  SDL_GL_DeleteContext(gl);
  SDL_DestroyWindow(janela);
  SDL_Quit();
  printf("homem6_a2_veus_subrect: PASS\n");
  return 0;
}
