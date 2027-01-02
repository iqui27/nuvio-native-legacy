// B2: Ordem dos FBOs no quadro, descarte de anexos (gpun_descartar_cor) e
// auditoria do cache de recaptura do vidro em 1920x1080 (GLES2 offscreen).
//   bash tests/b2_fbo_vidro.sh
//   CC=clang SANITIZE=1 bash tests/b2_fbo_vidro.sh
#include "ajustes.h"
#include "corviva.h"
#include "ctxmenu.h"
#include "dados.h"
#include "gfx.h"
#include "gpunivel.h"
#include "ilha.h"
#include "layout.h"
#include "menu.h"
#include "nv_tokens.h"
#include "perftv.h"
#include "tex_cache.h"
#include "text.h"
#include <SDL2/SDL.h>
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static const int LW = 1920, LH = 1080;
static int falhas;
static const char *OPT_ARQ = "/tmp/nuvio-opt-off";
static int limpouOptArq;

static void limparOptArq(void) {
  if (limpouOptArq) unlink(OPT_ARQ);
}

static void confere(int ok, const char *nome) {
  printf("%s: %s\n", ok ? "PASSA" : "FALHA", nome);
  falhas += !ok;
}

static void limparErrosGl(void) {
  while (glGetError() != GL_NO_ERROR) {}
}

static void desenharTxt(TxtEstilo est, const char *s, float x, float y, float alpha) {
  TxtLinha linha = txt_linha(est, s, 255, 255, 255, 255);
  txt_desenhar_alpha(linha, x, y, alpha);
}

static GLuint criarTexPadrao(int variante) {
  unsigned char px[64 * 64 * 4];
  GLuint tex = 0;
  for (int y = 0; y < 64; y++) {
    for (int x = 0; x < 64; x++) {
      int idx = (y * 64 + x) * 4;
      if (variante == 0) {
        px[idx + 0] = (unsigned char)(35 + (x * 3) % 180);
        px[idx + 1] = (unsigned char)(55 + (y * 3) % 160);
        px[idx + 2] = (unsigned char)(110 + ((x + y) * 2) % 130);
        px[idx + 3] = 255;
      } else {
        px[idx + 0] = (unsigned char)(190 + (x * 2) % 60);
        px[idx + 1] = (unsigned char)(70 + (y * 2) % 120);
        px[idx + 2] = (unsigned char)(40 + ((x ^ y) * 2) % 100);
        px[idx + 3] = 255;
      }
    }
  }
  glGenTextures(1, &tex);
  glBindTexture(GL_TEXTURE_2D, tex);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
  glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, 64, 64, 0, GL_RGBA, GL_UNSIGNED_BYTE, px);
  glBindTexture(GL_TEXTURE_2D, 0);
  return tex;
}

static void definirB2(int ligar) {
  if (ligar) unsetenv("NUVIO_OPT_OFF");
  else setenv("NUVIO_OPT_OFF", "b2", 1);
  gpun_opt_b2_atualizar();
  gfx_vidro_sujar();
}

static void lerQuadro(unsigned char *buf) {
  glReadPixels(0, 0, LW, LH, GL_RGBA, GL_UNSIGNED_BYTE, buf);
}

static int gravarRgba(const char *dir, const char *nome, const unsigned char *buf) {
  char cam[512];
  FILE *fp;
  size_t total = (size_t)LW * (size_t)LH * 4u;
  snprintf(cam, sizeof cam, "%s/%s", dir, nome);
  fp = fopen(cam, "wb");
  if (!fp) return 0;
  size_t grav = fwrite(buf, 1, total, fp);
  fclose(fp);
  return grav == total;
}

static int quadrosDiferem(const unsigned char *a, const unsigned char *b,
                          int x0, int y0, int w, int h) {
  int diffs = 0;
  for (int y = y0; y < y0 + h; y++) {
    int glY = LH - 1 - y;
    for (int x = x0; x < x0 + w; x++) {
      size_t off = ((size_t)glY * (size_t)LW + (size_t)x) * 4u;
      if (a[off] != b[off] || a[off + 1] != b[off + 1] || a[off + 2] != b[off + 2])
        diffs++;
    }
  }
  return diffs;
}

// Cena de vidro estatico com painel esquerdo (Ajustes), menu central e ilha no topo direito.
static void desenharCenaVidroPt(GLuint arteHeroi, int animMeio, int drift,
                                int focoEsquerda, int mudarGrad4, int comModal,
                                int mudarApenasModal0) {
  static const float pos3[3] = { 0.0f, 0.45f, 1.0f };
  unsigned corGrad[3] = {
    mudarGrad4 ? NV_C_ACCENT : NV_C_FLOW00_HERO_SCRIM_95,
    NV_C_FLOW00_HERO_SCRIM_65,
    NV_C_FLOW00_HERO_SCRIM_OPEN
  };
  float eps = drift ? 1e-5f : 0.0f;
  float zero = drift ? -0.0f : 0.0f;

  nv_ambiente_forca = 0.72f + eps;
  nv_ambiente_viva[0][0] = 0.25f + eps;
  nv_ambiente_viva[0][1] = 0.42f - eps;
  nv_ambiente_viva[0][2] = 0.68f + eps;
  nv_tempo_viva = 10.0f;

  gfx_novo_quadro();
  gfx_sem_recorte();
  gfx_ambiente_preparar();
  glClearColor(0.031f, 0.031f, 0.035f, 1.0f);
  glClear(GL_COLOR_BUFFER_BIT);
  gfx_ambiente(1.0f);

  // Fundo cheio: arte do heroi + degrade de tela cheia.
  gfx_tex_aspect_atual = 1.7777778f;
  gfx_rect((GfxRect){ zero, zero, NV_TELA_W, NV_TELA_H }, arteHeroi, GFX_HERO_CHEIO,
           0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 1.0f, 1.0f);
  gfx_tex_aspect_atual = 0.0f;
  gfx_degrade((GfxRect){ 0.0f, 0.0f, NV_TELA_W, NV_TELA_H }, 0.0f, 1, 3, pos3, corGrad);

  // Elemento no meio da tela (dentro da uniao bruta vidroLeAnt entre esquerda e ilha,
  // mas fora das regioes de leitura de cada vidro).
  {
    float cx = 760.0f + (animMeio ? 24.0f * (float)(animMeio % 5) : 0.0f);
    gfx_tex_aspect_atual = animMeio ? 1.33f + 0.1f * (float)animMeio : 0.0f;
    gfx_borda_foco_atual = animMeio ? 1.0f : 0.0f;
    gfx_desliza_atual = animMeio ? 0.25f : 0.0f;
    gfx_cor((GfxRect){ cx, 560.0f, 220.0f, 140.0f }, 16.0f / 140.0f,
            0.18f, 0.28f + (animMeio ? 0.08f : 0.0f), 0.45f, 0.92f);
    gfx_tex_aspect_atual = 0.0f;
    gfx_borda_foco_atual = 0.0f;
    gfx_desliza_atual = 0.0f;
  }

  // Painel esquerdo de vidro (Ajustes) + conteudo interno mudando (vidroDentro).
  {
    GfxRect pEsq = { 72.0f, 120.0f, 440.0f, 840.0f };
    gfx_vidro_folha(pEsq, 28.0f / pEsq.h, 1.0f);
    {
      float fy = focoEsquerda ? 310.0f : 230.0f;
      gfx_cor((GfxRect){ 104.0f, fy, 376.0f, 64.0f }, 16.0f / 64.0f,
              1.0f, 1.0f, 1.0f, 0.16f);
    }
    desenharTxt(TXT_TITULO2, "Ajustes", 112.0f, 160.0f, 0.95f);
    desenharTxt(TXT_BODY, "Aparência e vidro", 124.0f, 246.0f, 0.90f);
    desenharTxt(TXT_BODY, "Reprodução", 124.0f, 326.0f, 0.78f);
  }

  // Ilha no topo direito (disjunta do painel esquerdo).
  {
    GfxRect pIlha = { 1500.0f, 52.0f, 348.0f, 84.0f };
    gfx_vidro_painel(pIlha, 42.0f / pIlha.h, 0.75f, 1.0f);
    desenharTxt(TXT_HEADLINE, "Ilha · 19:40", 1548.0f, 80.0f, 0.92f);
  }

  if (comModal) {
    // Veu modal de tela cheia (fundoDepois = 1) + dois paineis de vidro disjuntos.
    gfx_cor((GfxRect){ 0.0f, 0.0f, NV_TELA_W, NV_TELA_H }, 0.0f, 0.0f, 0.0f, 0.0f, 0.42f);
    // Mudanca localizada somente sob o menu modal 0 (esquerda), longe do modal 1 (direita).
    gfx_cor((GfxRect){ 580.0f, 280.0f, 360.0f, 260.0f }, 0.0f,
            mudarApenasModal0 ? 0.85f : 0.22f, 0.30f, 0.55f, 0.65f);
    ctx_menu_ilha((GfxRect){ 600.0f, 300.0f, 380.0f, 400.0f }, 28.0f, 1.0f);
    desenharTxt(TXT_HEADLINE, "Menu de contexto", 636.0f, 340.0f, 0.94f);
    desenharTxt(TXT_BODY, "Assistir agora", 636.0f, 408.0f, 0.86f);

    // Segundo vidro modal bem distante (direita inferior) para testar isolamento de slot.
    gfx_cor((GfxRect){ 1260.0f, 640.0f, 440.0f, 220.0f }, 0.0f,
            0.12f, 0.32f, 0.48f, 0.55f);
    ctx_menu_ilha((GfxRect){ 1280.0f, 660.0f, 460.0f, 260.0f }, 28.0f, 1.0f);
    desenharTxt(TXT_HEADLINE, "OSD · Sem credenciais", 1316.0f, 712.0f, 0.92f);
  }
}

// Cena Home M6 Padrao: hero GFX_ARTE_M6 de 528 px de altura + veus GFX_GRAD4.
static void desenharCenaM6Padrao(GLuint arteHeroi) {
  static const float posL[3] = { 0.0f, 0.38f, 0.72f };
  static const float posB[3] = { 0.50f, 0.86f, 1.0f };
  static const unsigned corL[3] = {
    NV_C_FLOW00_HERO_SCRIM_95, NV_C_FLOW00_HERO_SCRIM_65, NV_C_FLOW00_HERO_SCRIM_OPEN
  };
  static const unsigned corB[3] = {
    NV_C_FLOW00_HERO_SCRIM_OPEN, NV_C_FLOW00_HERO_SCRIM_90, NV_C_BG_NEUTRAL
  };
  GfxRect hero = { 0.0f, 0.0f, NV_TELA_W, 528.0f };

  nv_ambiente_forca = 0.0f;
  gfx_novo_quadro();
  gfx_sem_recorte();
  glClearColor(0.031f, 0.031f, 0.035f, 1.0f);
  glClear(GL_COLOR_BUFFER_BIT);
  gfx_tex_aspect_atual = 1.7777778f;
  gfx_rect(hero, arteHeroi, GFX_ARTE_M6, 0.0f, 1.0f, 0.0f, 0.0f, 1.0f, 1.0f, 1.0f, 1.0f);
  gfx_tex_aspect_atual = 0.0f;
  gfx_degrade(hero, 0.0f, 1, 3, posL, corL);
  gfx_degrade(hero, 0.0f, 0, 3, posB, corB);
  // Cartao de conteudo (fecha o fundo) + ilha de vidro sobre a faixa de 528 px.
  gfx_cor((GfxRect){ 96.0f, 600.0f, 320.0f, 180.0f }, 12.0f / 180.0f, 0.2f, 0.25f, 0.35f, 1.0f);
  gfx_vidro_painel((GfxRect){ 1200.0f, 80.0f, 520.0f, 220.0f }, 28.0f / 220.0f, 0.72f, 1.0f);
}

static void testarChaveRuntime(void) {
  FILE *fp;
  unlink(OPT_ARQ);
  unsetenv("NUVIO_OPT_OFF");
  gpun_opt_b2_atualizar();
  confere(gpun_opt_b2() == 1, "chave B2 ligada por padrao");

  setenv("NUVIO_OPT_OFF", "b2", 1);
  gpun_opt_b2_atualizar();
  confere(gpun_opt_b2() == 0, "NUVIO_OPT_OFF=b2 desliga B2");

  setenv("NUVIO_OPT_OFF", "a1, B2, b3", 1);
  gpun_opt_b2_atualizar();
  confere(gpun_opt_b2() == 0, "NUVIO_OPT_OFF lista com B2 desliga B2");

  setenv("NUVIO_OPT_OFF", "all", 1);
  gpun_opt_b2_atualizar();
  confere(gpun_opt_b2() == 0, "NUVIO_OPT_OFF=all desliga B2");

  setenv("NUVIO_OPT_OFF", "b1,b3,b20", 1);
  gpun_opt_b2_atualizar();
  confere(gpun_opt_b2() == 1, "NUVIO_OPT_OFF sem token b2 mantem B2 ligada");

  unsetenv("NUVIO_OPT_OFF");
  fp = fopen(OPT_ARQ, "w");
  assert(fp);
  fputs("a3 b2\n", fp);
  fclose(fp);
  limpouOptArq = 1;
  gpun_opt_b2_atualizar();
  confere(gpun_opt_b2() == 0, "/tmp/nuvio-opt-off com b2 desliga B2");

  unlink(OPT_ARQ);
  limpouOptArq = 0;
  gpun_opt_b2_atualizar();
  confere(gpun_opt_b2() == 1, "remover /tmp/nuvio-opt-off religa B2");
}

static void testarOrdemFbosDescarte(GLuint fboTeste, GLuint arte) {
  GLint fbAntes = 0, fbDepois = 0;
  int descAntes, descDepois;
  limparErrosGl();

  // 1. B2 ON: pre-passadas offscreen (tex_aquecer, ambiente, snap) preservam FBO e nao geram erro GL.
  definirB2(1);
  glBindFramebuffer(GL_FRAMEBUFFER, fboTeste);
  glViewport(0, 0, LW, LH);
  gfx_tamanho_alvo(LW, LH);
  glGetIntegerv(GL_FRAMEBUFFER_BINDING, &fbAntes);
  descAntes = gpun_n_descartes;

  gfx_tex_aquecer(arte);
  glGetIntegerv(GL_FRAMEBUFFER_BINDING, &fbDepois);
  confere(fbDepois == fbAntes && glGetError() == GL_NO_ERROR,
          "B2 ON: gfx_tex_aquecer restaura FBO e nao gera erro GL");

  gfx_novo_quadro();
  gfx_sem_recorte();
  nv_ambiente_forca = 0.8f;
  gfx_ambiente_preparar();
  glGetIntegerv(GL_FRAMEBUFFER_BINDING, &fbDepois);
  confere(fbDepois == fbAntes && glGetError() == GL_NO_ERROR,
          "B2 ON: gfx_ambiente_preparar antes do clear restaura FBO sem erro GL");

  glClearColor(0.031f, 0.031f, 0.035f, 1.0f);
  glClear(GL_COLOR_BUFFER_BIT);
  gfx_ambiente(1.0f);

  assert(gfx_snap_iniciar(960, 540));
  gfx_snap_comecar();
  gfx_sem_recorte();
  gfx_rect((GfxRect){ 0.0f, 0.0f, NV_TELA_W, NV_TELA_H }, 0, GFX_CEU,
           1.0f, 0.35f, 0.0f, 0.0f, 0.2f, 0.4f, 0.8f, 1.0f);
  gfx_snap_terminar();
  glGetIntegerv(GL_FRAMEBUFFER_BINDING, &fbDepois);
  confere(fbDepois == fbAntes && glGetError() == GL_NO_ERROR,
          "B2 ON: gfx_snap_comecar/terminar restaura FBO sem erro GL");

  gpun_descartar_cor(0);
  descDepois = gpun_n_descartes;
  if (gpun_descarte_ativo()) {
    confere(descDepois >= descAntes + 3,
            "B2 ON: gpun_descartar_cor ativo em aquecer + snap + alvo offscreen");
  } else {
    confere(descDepois == descAntes,
            "B2 ON: sem extensao de descarte no driver (no-op limpo)");
  }
  confere(glGetError() == GL_NO_ERROR, "B2 ON: descarte em FBO offscreen sem erro GL");

  // 2. B2 OFF: gpun_descartar_cor fica desligado fora de TPK.
  definirB2(0);
  descAntes = gpun_n_descartes;
  gfx_tex_aquecer(arte);
  gfx_snap_comecar();
  gfx_snap_terminar();
  gpun_descartar_cor(0);
  confere(gpun_n_descartes == descAntes && glGetError() == GL_NO_ERROR,
          "B2 OFF: descarte B2 permanece desligado e sem erro GL");

  // 3. Caminho gpun_quadro_inicio/fim com RCAS ligado na janela padrao (FBO 0).
  definirB2(1);
  glBindFramebuffer(GL_FRAMEBUFFER, 0);
  gpun_iniciar_alvo(64, 64, 1, 0);
  gpun_ampliar_app(1);
  gpun_ampliacao(3, 2);
  gfx_novo_quadro();
  gpun_quadro_inicio();
  glClearColor(0.1f, 0.2f, 0.3f, 1.0f);
  glClear(GL_COLOR_BUFFER_BIT);
  gfx_cor((GfxRect){ 0.0f, 0.0f, NV_TELA_W, NV_TELA_H }, 0.0f, 0.2f, 0.3f, 0.5f, 1.0f);
  gpun_quadro_fim();
  glGetIntegerv(GL_FRAMEBUFFER_BINDING, &fbDepois);
  confere(fbDepois == 0 && glGetError() == GL_NO_ERROR,
          "B2 ON: gpun_quadro_inicio/fim (RCAS) volta para FBO 0 sem erro GL");

  // Restaura o alvo 1920x1080 do teste.
  gpun_ampliar_app(0);
  gpun_iniciar_alvo(LW, LH, 0, 0);
  glBindFramebuffer(GL_FRAMEBUFFER, fboTeste);
  glViewport(0, 0, LW, LH);
  gfx_tamanho_alvo(LW, LH);
}

int main(void) {
  static char dir[] = "/tmp/nuvio-b2-fbo-XXXXXX";
  char cam[512];
  FILE *fp;
  GLuint fbo = 0, tex = 0, arteA = 0, arteB = 0;
  unsigned char *imgOff = NULL, *imgOn = NULL, *imgMudou = NULL;
  const char *dumpDir = getenv("NV_B2_DUMP_DIR");
  size_t imgBytes = (size_t)LW * (size_t)LH * 4u;

  atexit(limparOptArq);
  SDL_SetHint("SDL_MAC_BACKGROUND_APP", "1");
  assert(SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER) == 0);
#ifdef NV_LINUX_DESKTOP
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_ES);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 0);
#else
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 1);
#endif
  SDL_Window *win = SDL_CreateWindow("b2-fbo-vidro", 0, 0, 64, 64,
                                     SDL_WINDOW_OPENGL | SDL_WINDOW_HIDDEN);
  assert(win);
  assert(SDL_GL_CreateContext(win));

  glGenTextures(1, &tex);
  glBindTexture(GL_TEXTURE_2D, tex);
  glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, LW, LH, 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL);
  glGenFramebuffers(1, &fbo);
  glBindFramebuffer(GL_FRAMEBUFFER, fbo);
  glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, tex, 0);
  assert(glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE);
  glViewport(0, 0, LW, LH);
  gfx_tamanho_alvo(LW, LH);
  assert(gfx_iniciar());
  gpun_iniciar_alvo(LW, LH, 0, 0);
  assert(txt_iniciar("deploy/app", 1));
  tex_iniciar(64);

  assert(mkdtemp(dir));
  assert(setenv("NUVIO_DADOS", dir, 1) == 0);
  dados_iniciar(dir);
  snprintf(cam, sizeof cam, "%s/ajustes.txt", dir);
  fp = fopen(cam, "w");
  assert(fp);
  fputs("homeLayoutLocal 0\nmodernSidebar 0\nmenuTopoLocal 1\nidioma 0\n", fp);
  fclose(fp);
  ajustes_dir(dir);
  setenv("NUVIO_SHOT_VIDRO_FOSCO", "1", 1);
  ajustes_teste_vidro_env();
  assert(ajustes_vidro() && ajustes_vidro_fosco());

  arteA = criarTexPadrao(0);
  arteB = criarTexPadrao(1);
  imgOff = malloc(imgBytes);
  imgOn = malloc(imgBytes);
  imgMudou = malloc(imgBytes);
  assert(imgOff && imgOn && imgMudou);

  // 1. Chave runtime NUVIO_OPT_OFF / /tmp/nuvio-opt-off
  testarChaveRuntime();

  // 2. Ordem de FBOs, glClear no inicio e descarte de anexos
  testarOrdemFbosDescarte(fbo, arteA);

  // 3. Vidro estatico (Ajustes + ilha): B2 ON acerta cache sem recapturas redundantes
  //    e produz imagem pixel-identica a B2 OFF.
  definirB2(0);
  for (int k = 0; k < 5; k++) desenharCenaVidroPt(arteA, 0, 0, 0, 0, 0, 0);
  desenharCenaVidroPt(arteA, 1, 0, 1, 0, 0, 0);
  lerQuadro(imgOff);

  definirB2(1);
  for (int k = 0; k < 5; k++) desenharCenaVidroPt(arteA, 0, 0, 0, 0, 0, 0);
  {
    int maxCap = 0;
    for (int k = 1; k <= 6; k++) {
      desenharCenaVidroPt(arteA, k, k & 1, k & 1, 0, 0, 0);
      if (gfx_vidro_capturas > maxCap) maxCap = gfx_vidro_capturas;
    }
    confere(maxCap == 0,
            "B2 ON: fundo estatico com animacao no meio/drift/foco interno faz 0 recapturas");
  }
  desenharCenaVidroPt(arteA, 1, 0, 1, 0, 0, 0);
  lerQuadro(imgOn);
  confere(memcmp(imgOff, imgOn, imgBytes) == 0,
          "B2 ON vs OFF: cena estatica Ajustes + ilha pixel-identica (memcmp == 0)");

  // 4. Fundo muda (troca de heroi): invalida na hora e reflete novo fundo (identico a B2 OFF).
  definirB2(0);
  for (int k = 0; k < 4; k++) desenharCenaVidroPt(arteA, 0, 0, 0, 0, 0, 0);
  desenharCenaVidroPt(arteB, 0, 0, 0, 0, 0, 0);
  lerQuadro(imgOff);

  definirB2(1);
  for (int k = 0; k < 4; k++) desenharCenaVidroPt(arteA, 0, 0, 0, 0, 0, 0);
  desenharCenaVidroPt(arteB, 0, 0, 0, 0, 0, 0);
  confere(gfx_vidro_capturas == 1,
          "B2 ON: troca de heroi atras do vidro invalida na hora (1 captura)");
  lerQuadro(imgMudou);
  confere(memcmp(imgOff, imgMudou, imgBytes) == 0,
          "B2 ON vs OFF: troca de heroi pixel-identica (memcmp == 0)");
  confere(quadrosDiferem(imgOn, imgMudou, 100, 180, 320, 400) > 1000,
          "B2 ON: vidro muda de fato quando a arte de fundo muda");

  // 5. GFX_GRAD4 muda atras do vidro (mesmo rect, paradas diferentes): invalida na hora!
  definirB2(1);
  for (int k = 0; k < 4; k++) desenharCenaVidroPt(arteA, 0, 0, 0, 0, 0, 0);
  lerQuadro(imgOn);
  desenharCenaVidroPt(arteA, 0, 0, 0, 1, 0, 0);
  confere(gfx_vidro_capturas == 1,
          "B2 ON: mudanca nas paradas do GFX_GRAD4 atras do vidro invalida cache na hora");
  lerQuadro(imgMudou);
  confere(quadrosDiferem(imgOn, imgMudou, 100, 180, 320, 400) > 1000,
          "B2 ON: vidro reflete o novo degrade GFX_GRAD4");

  // 6. Modal / menu de contexto + OSD + gfx_modal_blur_obter:
  //    - estatico com drift: 0 recapturas (inclusive modal blur), pixel-identico a B2 OFF;
  //    - mudanca localizada sob o painel modal 0: B2 ON recaptura so 1 slot (isolamento por regiao)
  //      enquanto o painel modal 1 disjunto reaproveita seu slot, pixel-identico a B2 OFF.
  definirB2(0);
  for (int k = 0; k < 5; k++) desenharCenaVidroPt(arteA, 0, 0, 0, 0, 1, 0);
  lerQuadro(imgOff);
  if (dumpDir && dumpDir[0])
    confere(gravarRgba(dumpDir, "b2_off_vidro_pt.rgba", imgOff),
            "captura B2 OFF (pt, sem credenciais) gravada");

  definirB2(1);
  for (int k = 0; k < 5; k++) desenharCenaVidroPt(arteA, 0, 0, 0, 0, 1, 0);
  lerQuadro(imgOn);
  confere(memcmp(imgOff, imgOn, imgBytes) == 0,
          "B2 ON vs OFF: cena completa Vidro (Ajustes + menu de contexto + OSD + ilha) pixel-identica");
  if (dumpDir && dumpDir[0])
    confere(gravarRgba(dumpDir, "b2_on_vidro_pt.rgba", imgOn),
            "captura B2 ON (pt, sem credenciais) gravada");

  // Estabilidade no modal com drift sub-LSB (cena estatica atras do modal):
  desenharCenaVidroPt(arteA, 0, 0, 0, 0, 1, 0);
  {
    GLuint mb1 = gfx_modal_blur_obter();
    confere(mb1 != 0 && gfx_modal_blur_capturas == 1,
            "B2 ON: gfx_modal_blur_obter captura na primeira chamada");
  }
  desenharCenaVidroPt(arteA, 0, 1, 0, 0, 1, 0);
  {
    GLuint mb2 = gfx_modal_blur_obter();
    confere(mb2 != 0 && gfx_modal_blur_capturas == 0 && gfx_vidro_capturas == 0,
            "B2 ON: modal blur + paineis estaticos com drift fazem 0 recapturas");
  }

  // Isolamento de slot modal disjunto (panel 0 muda, panel 1 longe nao recaptura) + paridade pixel:
  definirB2(0);
  for (int k = 0; k < 4; k++) desenharCenaVidroPt(arteA, 0, 0, 0, 0, 1, 0);
  desenharCenaVidroPt(arteA, 0, 0, 0, 0, 1, 1);
  {
    int capOff = gfx_vidro_capturas;
    lerQuadro(imgOff);
    definirB2(1);
    for (int k = 0; k < 4; k++) desenharCenaVidroPt(arteA, 0, 0, 0, 0, 1, 0);
    desenharCenaVidroPt(arteA, 0, 0, 0, 0, 1, 1);
    int capOn = gfx_vidro_capturas;
    lerQuadro(imgOn);
    printf("modal disjunto: capturas OFF=%d ON=%d\n", capOff, capOn);
    confere(capOn <= capOff && capOn == 1,
            "B2 ON: recaptura de slot modal disjunto poupa recaptura do segundo painel");
    confere(memcmp(imgOff, imgOn, imgBytes) == 0,
            "B2 ON vs OFF: modal disjunto pixel-identico (memcmp == 0)");
  }

  // 7. Home M6 Padrao (GFX_ARTE_M6 de 528 px + veus GFX_GRAD4):
  //    B2 ON inclui arte+veus no fundo do vidro, mantem cache parado e invalida ao trocar heroi.
  definirB2(1);
  for (int k = 0; k < 4; k++) desenharCenaM6Padrao(arteA);
  lerQuadro(imgOn);
  desenharCenaM6Padrao(arteA);
  confere(gfx_vidro_capturas == 0, "B2 ON: Home M6 Padrao estatico faz 0 recapturas");
  desenharCenaM6Padrao(arteB);
  confere(gfx_vidro_capturas == 1, "B2 ON: Home M6 Padrao invalida vidro na troca de heroi");
  lerQuadro(imgMudou);
  confere(quadrosDiferem(imgOn, imgMudou, 1240, 100, 420, 160) > 1000,
          "B2 ON: vidro sobre Home M6 Padrao reflete a nova arte do heroi");

  confere(glGetError() == GL_NO_ERROR, "zero erros GL ao fim de toda a suite B2");

  free(imgOff);
  free(imgOn);
  free(imgMudou);
  glDeleteTextures(1, &arteA);
  glDeleteTextures(1, &arteB);
  glDeleteFramebuffers(1, &fbo);
  glDeleteTextures(1, &tex);
  SDL_DestroyWindow(win);
  SDL_Quit();
  printf("b2_fbo_vidro: %s (%d falhas)\n", falhas ? "FALHOU" : "PASSOU", falhas);
  return falhas ? 1 : 0;
}
