#define REGISTRO_TESTE 1
#define AJUSTES_TESTE 1
#include <SDL2/SDL_image.h>
#include "../src/ajustes.c"
#include "registro.h"
#include "modal21.h"
#include "nv_tokens.h"
#include "tex_cache.h"
#include "gpunivel.h"
#include "layout.h"
#include "nvtmp.h"
#include "ponteiro.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#define W 1920
#define H 1080

static unsigned char gBufA[W * H * 4];
static unsigned char gBufB[W * H * 4];

static void px(int x, int y, unsigned char *rgb) {
  unsigned char rgba[4] = { 0, 0, 0, 0 };
  glFinish();
  glReadPixels(x, H - 1 - y, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, rgba);
  assert(glGetError() == GL_NO_ERROR);
  rgb[0] = rgba[0]; rgb[1] = rgba[1]; rgb[2] = rgba[2];
}

static void capturaTela(unsigned char *outRgba) {
  glFinish();
  glReadPixels(0, 0, W, H, GL_RGBA, GL_UNSIGNED_BYTE, outRgba);
  assert(glGetError() == GL_NO_ERROR);
}

static void salvarPng(const char *dir, const char *nome) {
  static unsigned char p[W * H * 4], f[W * H * 4];
  char path[1024];
  SDL_Surface *s;
  if (!dir || !dir[0]) return;
  glFinish();
  glReadPixels(0, 0, W, H, GL_RGBA, GL_UNSIGNED_BYTE, p);
  for (int y = 0; y < H; y++) memcpy(f + y * W * 4, p + (H - 1 - y) * W * 4, W * 4);
  s = SDL_CreateRGBSurfaceWithFormatFrom(f, W, H, 32, W * 4, SDL_PIXELFORMAT_RGBA32);
  assert(s != NULL);
  snprintf(path, sizeof path, "%s/%s.png", dir, nome);
  assert(IMG_SavePNG(s, path) == 0);
  SDL_FreeSurface(s);
  printf("PNG %s\n", path);
}

static void quadroIni(void) {
  SDL_PumpEvents();
  ponteiro_quadro(1000u);
  txt_novo_quadro();
  tex_novo_quadro();
  tex_bombear(12);
  gfx_novo_quadro();
  glClearColor(0.055f, 0.058f, 0.070f, 1.0f);
  glClear(GL_COLOR_BUFFER_BIT);
}

static void desenhaFundoRico(GLuint t0, GLuint t1, GLuint t2, float tint) {
  gfx_cor((GfxRect){ 0, 0, W, H }, 0.0f, 0.04f, 0.05f, 0.07f, 1.0f);
  if (t0) gfx_rect((GfxRect){ 60.0f, 60.0f, 580.0f, 960.0f }, t0, GFX_TEXTURA, 0, 0, 0, 0, tint, 0.85f, 0.90f, 1.0f);
  else gfx_cor((GfxRect){ 60.0f, 60.0f, 580.0f, 960.0f }, 0.03f, 0.16f * tint, 0.34f, 0.56f, 1.0f);
  if (t1) gfx_rect((GfxRect){ 670.0f, 60.0f, 580.0f, 960.0f }, t1, GFX_TEXTURA, 0, 0, 0, 0, 0.95f, tint, 0.85f, 1.0f);
  else gfx_cor((GfxRect){ 670.0f, 60.0f, 580.0f, 960.0f }, 0.03f, 0.45f, 0.22f * tint, 0.38f, 1.0f);
  if (t2) gfx_rect((GfxRect){ 1280.0f, 60.0f, 580.0f, 960.0f }, t2, GFX_TEXTURA, 0, 0, 0, 0, 0.85f, 0.90f, tint, 1.0f);
  else gfx_cor((GfxRect){ 1280.0f, 60.0f, 580.0f, 960.0f }, 0.03f, 0.20f, 0.48f, 0.40f * tint, 1.0f);
}

static void setMaterial(int glass) {
  ajustes_definir_vidro(glass ? 1 : 0);
  if (glass) {
    assert(ajustes_vidro() == 1);
  } else {
    assert(ajustes_vidro() == 0);
  }
}

static void sendKey(SDL_Keycode sym) {
  SDL_Event kd = {0}, ku = {0};
  kd.type = SDL_KEYDOWN; kd.key.state = SDL_PRESSED; kd.key.keysym.sym = sym;
  ku.type = SDL_KEYUP;   ku.key.state = SDL_RELEASED; ku.key.keysym.sym = sym;
  registro_evento(&kd);
  registro_evento(&ku);
}

static void desenhaTelaSimuladaFundo(GLuint t0, GLuint t1, GLuint t2) {
  desenhaFundoRico(t0, t1, t2, 0.55f);
  /* Dimmed UI cards resembling Settings/Home underneath S12 modal */
  gfx_cor((GfxRect){ 0.0f, 0.0f, W, H }, 0.0f, 0.03f, 0.03f, 0.04f, 0.62f);
  gfx_cor((GfxRect){ 120.0f, 120.0f, 520.0f, 840.0f }, 0.03f, 0.12f, 0.12f, 0.14f, 0.90f);
  gfx_cor((GfxRect){ 664.0f, 120.0f, 1136.0f, 840.0f }, 0.03f, 0.10f, 0.10f, 0.12f, 0.90f);
}

static void renderCenaCom(SDL_Window *win, GLuint t0, GLuint t1, GLuint t2, int fundoTela,
                          const char *dir, const char *nomePng) {
  /* Pump ~18 frames so async icon decoder threads upload all aj_* textures before capture. */
  for (int i = 0; i < 18; i++) {
    quadroIni();
    if (fundoTela) desenhaTelaSimuladaFundo(t0, t1, t2);
    else desenhaFundoRico(t0, t1, t2, 1.0f);
    gfx_modal_blur_invalidar();
    registro_desenhar();
    SDL_GL_SwapWindow(win);
    SDL_Delay(8);
  }
  salvarPng(dir, nomePng);
}

static void renderCena(SDL_Window *win, GLuint t0, GLuint t1, GLuint t2,
                       const char *dir, const char *nomePng) {
  renderCenaCom(win, t0, t1, t2, 0, dir, nomePng);
}

static const char *DEMO_LOG =
  "21:31:02.104 [player] Stream aberto · 1080p HEVC\n"
  "21:31:02.880 [net] Buffer 2,4 s · 18 Mbps\n"
  "21:31:05.312 [player] Áudio EAC3 5.1 -> passthrough\n"
  "21:31:09.045 [addons] 3 fontes responderam · 1 em cache\n"
  "21:31:11.210 [ui] Fileiras da Home prontas (8)\n"
  "21:31:14.208 [player] 2 quadros descartados por atraso\n"
  "21:31:20.415 [net] Buffer 6,1 s\n"
  "21:31:24.090 [sync] Scrobble do Trakt enviado\n"
  "21:31:31.702 [addons] Falha HTTP 502 ao consultar backup\n"
  "21:31:40.511 [net] Bitrate subiu para 24 Mbps\n"
  "21:31:52.118 [player] Faixa de legenda carregada (PT)\n"
  "21:32:05.640 [debrid] https://cdn.exemplo/d/SEGREDO/video.mkv -> 200\n"
  "21:32:18.300 [player] Avanço para 42:10\n"
  "21:32:19.004 [net] Buffer 1,2 s · recarregando\n";

static const char *B4_CLEAN_LOG =
  "21:31:08.112 [player] Stream aberto · 1080p HEVC\n"
  "21:31:10.420 [net] https://api.exemplo/manifest.json -> 200\n"
  "21:31:12.015 [player] Buffer em 1,4 s · atraso leve\n"
  "21:31:14.208 [player] Reprodução retomada sem perdas\n";

int main(void) {
  char dir[1024];
  const char *outDir = getenv("F09_C3_STAGE");
  snprintf(dir, sizeof dir, "%s/f09-c3-render-XXXXXX", nvt_dir());
  assert(mkdtemp(dir));
  setenv("NUVIO_DADOS", dir, 1);
  dados_iniciar(dir);

  assert(SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER) == 0);
  IMG_Init(IMG_INIT_PNG | IMG_INIT_JPG);
#ifdef __APPLE__
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 1);
#else
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_ES);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 0);
#endif
  SDL_GL_SetAttribute(SDL_GL_RED_SIZE, 8);
  SDL_GL_SetAttribute(SDL_GL_GREEN_SIZE, 8);
  SDL_GL_SetAttribute(SDL_GL_BLUE_SIZE, 8);
  SDL_GL_SetAttribute(SDL_GL_ALPHA_SIZE, 8);

  SDL_Window *win = SDL_CreateWindow("f09_c3_render", 0, 0, W, H, SDL_WINDOW_OPENGL | SDL_WINDOW_SHOWN);
  assert(win && SDL_GL_CreateContext(win));
  SDL_GL_SetSwapInterval(0);
  glViewport(0, 0, W, H);
  gfx_tamanho_alvo(W, H);
  layout_tela_definir(W, H);
  assert(gfx_iniciar() && txt_iniciar("deploy/app", 1));
  tex_iniciar(64);
  gfx_icones_dir("deploy/app/art");
  ajustes_recursos("deploy/app/art");
  snprintf(dirAjustes, sizeof dirAjustes, "%s", dir);
  ajustes_iniciar();
  gpun_definir_nivel(0);
  valor[AJ_VIDRO_FOSCO] = 1;
  valor[AJ_VIDRO_QUALIDADE] = 2;
  valor[AJ_VIDRO_CONTORNO] = 0;
  valor[AJ_TEMA] = 6; /* Rosa accent matching canonical Flow 09 PNGs */
  valor[AJ_IDIOMA] = IDIOMA_PT + 1;
  valor[AJ_DIAGNOSTICS_QR] = 0;
  valor[AJ_ANIM] = 1;

  GLuint t0 = 0, t1 = 0, t2 = 0;
  for (int i = 0; i < 30 && (!t0 || !t1 || !t2); i++) {
    tex_novo_quadro();
    tex_bombear(12);
    t0 = tex_obter("deploy/app/art/00.jpg");
    t1 = tex_obter("deploy/app/art/03.jpg");
    t2 = tex_obter("deploy/app/art/07.jpg");
    SDL_Delay(5);
  }

  registro_teste_relogio("21:31", "H");
  registro_teste_pausa_hora("21:31:15");
  registro_teste_qr_url("https://nuvio.app/logs/f09-c3-demo-2026");

  /* 1. S06 Ao vivo (Glass vs Solido) */
  registro_teste_texto(DEMO_LOG);
  registro_abrir();
  setMaterial(1);
  renderCena(win, t0, t1, t2, outDir, "s06_log_ao_vivo_glass");
  capturaTela(gBufA);

  setMaterial(0);
  renderCena(win, t0, t1, t2, outDir, "s06_log_ao_vivo_solido");
  capturaTela(gBufB);

  /* Verify Glass and Solido differ meaningfully in rendered background/cards */
  int diffPx = 0;
  for (int i = 0; i < W * H * 4; i += 16) {
    int dr = abs((int)gBufA[i] - (int)gBufB[i]);
    int dg = abs((int)gBufA[i + 1] - (int)gBufB[i + 1]);
    int db = abs((int)gBufA[i + 2] - (int)gBufB[i + 2]);
    if (dr + dg + db > 12) diffPx++;
  }
  assert(diffPx > 5000);
  printf("Glass vs Solido S06 diffPx=%d OK\n", diffPx);

  /* 2. S07 Pausado */
  sendKey(SDLK_RETURN); /* Pausar -> Pausado, focus on Retomar */
  setMaterial(1);
  renderCena(win, t0, t1, t2, outDir, "s07_log_pausado_glass");
  setMaterial(0);
  renderCena(win, t0, t1, t2, outDir, "s07_log_pausado_solido");

  /* 3. S09 Enviar registro Folha (safe default Agora nao focused) */
  registro_teste_abrir_s09();
  setMaterial(1);
  renderCena(win, t0, t1, t2, outDir, "s09_enviar_log_glass");
  setMaterial(0);
  renderCena(win, t0, t1, t2, outDir, "s09_enviar_log_solido");
  sendKey(SDLK_ESCAPE); /* close S09 */

  /* 4. S10 Baixar via QR Folha (B2: ABOVE log panel + crisp QR plate check) */
  registro_teste_abrir_s10();
  for (int m = 0; m < 2; m++) {
    int zP = 0, zQ = 0, zE = 0;
    int whitePx = 0, darkPx = 0;
    setMaterial(m == 0 ? 1 : 0);
    renderCena(win, t0, t1, t2, outDir, m == 0 ? "s10_baixar_qr_glass" : "s10_baixar_qr_solido");
    registro_teste_z_ordem(&zP, &zQ, &zE);
    assert(zP > 0 && zQ > zP);
    /* QR plate sits at qx=1268, qy=175, 196x196 inside right-top Folha */
    for (int y = 185; y <= 360; y += 2) {
      for (int x = 1278; x <= 1454; x += 2) {
        unsigned char c[3];
        px(x, y, c);
        if (c[0] > 220 && c[1] > 220 && c[2] > 220) whitePx++;
        if (c[0] < 40 && c[1] < 40 && c[2] < 40) darkPx++;
      }
    }
    assert(whitePx > 500 && darkPx > 200);
    printf("S10 B2 mode=%s zPainel=%d zQr=%d white=%d dark=%d OK\n",
           m == 0 ? "Glass" : "Solido", zP, zQ, whitePx, darkPx);
  }
  sendKey(SDLK_ESCAPE); /* close S10 */
  sendKey(SDLK_ESCAPE); /* close log panel */

  /* 5. B4 Dedicated Linux platform proof (clean log without TV tags) */
  registro_teste_texto(B4_CLEAN_LOG);
  registro_abrir();
  setMaterial(1);
  renderCena(win, t0, t1, t2, outDir, "b4_plataforma_linux_glass");
  setMaterial(0);
  renderCena(win, t0, t1, t2, outDir, "b4_plataforma_linux_solido");
  sendKey(SDLK_ESCAPE);

  /* 6. S08 Erro de leitura */
  registro_teste_sem_fonte(1);
  registro_abrir();
  setMaterial(1);
  renderCena(win, t0, t1, t2, outDir, "s08_log_erro_glass");
  setMaterial(0);
  renderCena(win, t0, t1, t2, outDir, "s08_log_erro_solido");
  sendKey(SDLK_ESCAPE);
  registro_teste_sem_fonte(0);

  /* 7. S11 Aviso 1a vez sobre Tela do log (zero relogio duplicado) */
  registro_teste_texto(DEMO_LOG);
  registro_aviso_primeira_vez();
  assert(registro_teste_aviso_ativo() == 1);
  for (int m = 0; m < 2; m++) {
    setMaterial(m == 0 ? 1 : 0);
    renderCena(win, t0, t1, t2, outDir, m == 0 ? "s11_aviso_primeira_vez_glass" : "s11_aviso_primeira_vez_solido");
    /* Verify top-right of log screen behind S11 has no bright duplicate clock disk (avatar accent ring is not present there) */
    unsigned char corner[3];
    px(1832, 72, corner);
    assert(corner[0] < 90 && corner[1] < 90 && corner[2] < 90);
  }
  sendKey(SDLK_RETURN);
  assert(registro_teste_aviso_ativo() == 0);

  /* 8. S12 Aviso legal */
  registro_aviso_legal();
  assert(registro_legal_aberto() == 1);
  setMaterial(1);
  renderCenaCom(win, t0, t1, t2, 1, outDir, "s12_aviso_legal_glass");
  setMaterial(0);
  renderCenaCom(win, t0, t1, t2, 1, outDir, "s12_aviso_legal_solido");
  sendKey(SDLK_RETURN);
  assert(registro_legal_aberto() == 0);

  printf("f09_c3_render: 0 FAIL\n");
  return 0;
}
