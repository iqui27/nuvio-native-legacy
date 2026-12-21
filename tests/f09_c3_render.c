#define REGISTRO_TESTE 1
#define AJUSTES_TESTE 1
#include <SDL2/SDL_image.h>
#include "../src/ajustes.c"
#include "dados.h"
#include "idioma.h"
#include "idiomacod.h"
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
static Uint32 gPontRelMs = 1000u;

static Uint32 testClockMs(void) { return gPontRelMs; }
static void entregarEvt(const SDL_Event *e) { registro_evento(e); }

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
  if (!dir || !dir[0] || !nome || !nome[0]) return;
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

static void quadroIniMs(Uint32 ms) {
  SDL_PumpEvents();
  ponteiro_quadro(ms);
  txt_novo_quadro();
  tex_novo_quadro();
  tex_bombear(12);
  gfx_novo_quadro();
  glClearColor(0.055f, 0.058f, 0.070f, 1.0f);
  glClear(GL_COLOR_BUFFER_BIT);
}

static void quadroIni(void) {
  quadroIniMs(1000u);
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
  assert(glGetError() == GL_NO_ERROR);
  if (ajustes_vidro()) {
    assert(gfx_modal_blur_capturas <= 1);
    assert(gfx_modal_blur_passadas <= 2);
    assert(gfx_modal_blur_w <= 480 && gfx_modal_blur_h <= 270);
  }
  salvarPng(dir, nomePng);
}

static void renderCena(SDL_Window *win, GLuint t0, GLuint t1, GLuint t2,
                       const char *dir, const char *nomePng) {
  renderCenaCom(win, t0, t1, t2, 0, dir, nomePng);
}

static void renderFrameBg(SDL_Window *win, int whiteBg, GLuint t0, GLuint t1, GLuint t2, int invalidateBlur) {
  quadroIni();
  if (whiteBg) gfx_cor((GfxRect){ 0.0f, 0.0f, W, H }, 0.0f, 0.95f, 0.95f, 0.95f, 1.0f);
  else desenhaFundoRico(t0, t1, t2, 1.0f);
  if (invalidateBlur) gfx_modal_blur_invalidar();
  registro_desenhar();
  SDL_GL_SwapWindow(win);
}

static int countRosaToolbar(void) {
  int cnt = 0;
  for (int y = 140; y <= 186; y += 2) {
    for (int x = 1100; x <= 1800; x += 4) {
      unsigned char c[3];
      px(x, y, c);
      if (c[0] > 160 && (int)c[0] - (int)c[1] > 45) cnt++;
    }
  }
  return cnt;
}

static double meanRectDelta(const unsigned char *a, const unsigned char *b,
                            int x0, int y0, int x1, int y1) {
  double sum = 0.0;
  long cnt = 0;
  for (int y = y0; y <= y1; y += 4) {
    int glY = H - 1 - y;
    for (int x = x0; x <= x1; x += 4) {
      size_t idx = ((size_t)glY * W + (size_t)x) * 4u;
      sum += abs((int)a[idx] - (int)b[idx]);
      sum += abs((int)a[idx + 1] - (int)b[idx + 1]);
      sum += abs((int)a[idx + 2] - (int)b[idx + 2]);
      cnt += 3;
    }
  }
  return cnt > 0 ? sum / (double)cnt : 0.0;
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
  valor[AJ_DIAGNOSTICS_QR] = 0; /* V_LIGA: 0 = Ligado -> canonical demo S06/S07/S10 captures */
  valor[AJ_ANIM] = 1;
  assert(ajustes_diagnostics_qr() == 1);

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
  assert(countRosaToolbar() > 200);

  setMaterial(0);
  renderCena(win, t0, t1, t2, outDir, "s06_log_ao_vivo_solido");
  capturaTela(gBufB);
  assert(countRosaToolbar() > 200);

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

  /* 5. B4 Dedicated desktop platform proof (clean log without TV tags) */
#ifdef __APPLE__
  const char *b4Glass = "b4_plataforma_macos_glass";
  const char *b4Solido = "b4_plataforma_macos_solido";
#else
  const char *b4Glass = "b4_plataforma_linux_glass";
  const char *b4Solido = "b4_plataforma_linux_solido";
#endif
  registro_teste_texto(B4_CLEAN_LOG);
  registro_abrir();
  setMaterial(1);
  renderCena(win, t0, t1, t2, outDir, b4Glass);
  setMaterial(0);
  renderCena(win, t0, t1, t2, outDir, b4Solido);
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

  /* 7. S11 Aviso 1a vez sobre Tela do log (zero relogio duplicado, Pausar at rest P2-2) */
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
    /* P2-2: no magenta focus highlight on Pausar behind S11 */
    assert(countRosaToolbar() == 0);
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

  /* --- Post-review headless GPU regression checks (never emit extra PNGs) --- */

  /* P1-1: S09 & S11 Glass blur must NOT leak cached bright white pre-log backdrop */
  setMaterial(1);
  registro_teste_texto(DEMO_LOG);
  registro_abrir();
  for (int i = 0; i < 3; i++) renderFrameBg(win, 1, t0, t1, t2, 1); /* warm vidModalTex with bright pre-log */
  registro_teste_abrir_s09();
  for (int i = 0; i < 2; i++) renderFrameBg(win, 1, t0, t1, t2, 0); /* no manual invalidate */
  assert(gfx_modal_blur_passadas <= 2);
  capturaTela(gBufA);
  for (int i = 0; i < 2; i++) renderFrameBg(win, 0, t0, t1, t2, 1);
  capturaTela(gBufB);
  double s09Delta = meanRectDelta(gBufA, gBufB, 1280, 140, 1760, 420);
  assert(s09Delta < 8.0);
  sendKey(SDLK_ESCAPE); /* close S09 */
  for (int i = 0; i < 3; i++) renderFrameBg(win, 1, t0, t1, t2, 1); /* warm vidModalTex with bright pre-log again */
  sendKey(SDLK_ESCAPE); /* close panel */

  registro_teste_aviso(1);
  assert(registro_teste_aviso_ativo() == 1);
  for (int i = 0; i < 2; i++) renderFrameBg(win, 1, t0, t1, t2, 0); /* no manual invalidate */
  assert(gfx_modal_blur_passadas <= 2);
  capturaTela(gBufA);
  for (int i = 0; i < 2; i++) renderFrameBg(win, 0, t0, t1, t2, 1);
  capturaTela(gBufB);
  double s11Delta = meanRectDelta(gBufA, gBufB, 600, 420, 1300, 620);
  assert(s11Delta < 8.0);
  sendKey(SDLK_RETURN);
  printf("P1-1 Glass blur isolation s09Delta=%.2f s11Delta=%.2f pass=%d OK\n",
         s09Delta, s11Delta, gfx_modal_blur_passadas);

  /* P1-2: real ponteiro.c hover on Entendi does NOT dismiss S11; click DOES dismiss */
  dados_apagar("aviso-log.txt");
  { char *chk = dados_ler("aviso-log.txt"); assert(chk == NULL); }
  registro_teste_aviso(1);
  assert(registro_teste_aviso_ativo() == 1);
  gPontRelMs = 1000u;
  ponteiro_teste_relogio(testClockMs);
  ponteiro_teste_janela(W, H);
  {
    SDL_Event mov0 = {0};
    mov0.type = SDL_MOUSEMOTION;
    mov0.motion.x = 10; mov0.motion.y = 10;
    ponteiro_evento(&mov0, entregarEvt);

    quadroIniMs(gPontRelMs);
    desenhaFundoRico(t0, t1, t2, 1.0f);
    gfx_modal_blur_invalidar();
    registro_desenhar();
    ponteiro_desenhar();
    SDL_GL_SwapWindow(win);

    const PonteiroAlvo *alvos = NULL;
    int nAlvos = ponteiro_teste_lista(&alvos);
    assert(nAlvos == 1);
    assert(alvos[0].focar == NULL && alvos[0].ativar != NULL);
    int cx = (int)(alvos[0].x + alvos[0].w * 0.5f);
    int cy = (int)(alvos[0].y + alvos[0].h * 0.5f);

    gPontRelMs += 300u;
    SDL_Event mov1 = {0};
    mov1.type = SDL_MOUSEMOTION;
    mov1.motion.x = cx; mov1.motion.y = cy;
    ponteiro_evento(&mov1, entregarEvt);
    assert(registro_teste_aviso_ativo() == 1);
    { char *chk = dados_ler("aviso-log.txt"); assert(chk == NULL); }

    gPontRelMs += 50u;
    SDL_Event md = {0}, mu = {0};
    md.type = SDL_MOUSEBUTTONDOWN; md.button.button = SDL_BUTTON_LEFT; md.button.state = SDL_PRESSED;
    md.button.x = cx; md.button.y = cy;
    mu.type = SDL_MOUSEBUTTONUP; mu.button.button = SDL_BUTTON_LEFT; mu.button.state = SDL_RELEASED;
    mu.button.x = cx; mu.button.y = cy;
    ponteiro_evento(&md, entregarEvt);
    ponteiro_evento(&mu, entregarEvt);
    assert(registro_teste_aviso_ativo() == 0);
    { char *chk = dados_ler("aviso-log.txt"); assert(chk != NULL); free(chk); }
  }
  ponteiro_teste_relogio(NULL);
  ponteiro_teste_janela(0, 0);
  printf("P1-2 real ponteiro.c hover vs click OK\n");

  /* S12 full legal == 2 in Glass and Solido */
  registro_legal_abrir();
  assert(registro_legal_aberto() == 2);
  setMaterial(1);
  renderCenaCom(win, t0, t1, t2, 1, NULL, NULL);
  setMaterial(0);
  renderCenaCom(win, t0, t1, t2, 1, NULL, NULL);
  sendKey(SDLK_RETURN);
  assert(registro_legal_aberto() == 0);

  /* P1-3: diagnostics_qr == 0 (V_LIGA: 1 = Desligado) prevents S10 render */
  valor[AJ_DIAGNOSTICS_QR] = 1;
  assert(ajustes_diagnostics_qr() == 0);
  registro_abrir();
  registro_teste_abrir_s10();
  assert(registro_qr_aberto() == 0);
  setMaterial(1);
  renderCena(win, t0, t1, t2, NULL, NULL);
  sendKey(SDLK_ESCAPE);
  valor[AJ_DIAGNOSTICS_QR] = 0;

  /* P2-7: non-PT locales (ES, JA, AR) render S06/S09/S10/S11/S12 cleanly */
  {
    static const int LOCS[] = { IDIOMA_ES, IDIOMA_JA, IDIOMA_AR };
    for (int li = 0; li < 3; li++) {
      valor[AJ_IDIOMA] = LOCS[li] + 1;
      assert(strcmp(i18n("Baixar via QR"), "Baixar via QR") != 0);
      setMaterial(1);
      registro_abrir();
      renderCena(win, t0, t1, t2, NULL, NULL);
      registro_teste_abrir_s09();
      renderCena(win, t0, t1, t2, NULL, NULL);
      sendKey(SDLK_ESCAPE);
      registro_teste_abrir_s10();
      renderCena(win, t0, t1, t2, NULL, NULL);
      sendKey(SDLK_ESCAPE);
      sendKey(SDLK_ESCAPE);

      registro_teste_aviso(1);
      renderCena(win, t0, t1, t2, NULL, NULL);
      sendKey(SDLK_RETURN);

      registro_legal_abrir();
      renderCenaCom(win, t0, t1, t2, 1, NULL, NULL);
      sendKey(SDLK_RETURN);
    }
    valor[AJ_IDIOMA] = IDIOMA_PT + 1;
    printf("Non-PT render (ES/JA/AR) OK\n");
  }

  printf("f09_c3_render: 0 FAIL\n");
  return 0;
}
