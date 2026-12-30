// Leitura do texto de apoio sobre o vidro do player, com video branco atras (o pior fundo).
//
// Desenha as pecas reais (texto e abas das folhas, dicas de tecla e o "Termina as" da capsula)
// como o player: furo do video, brilho padrao da interface (80%) e, na segunda rodada, o fator
// de HDR. Le os pixels, poe o branco do video por tras do alfa que sobrou e cobra 4,5:1.
// E conta sobre os valores da imagem. Nao e medida de luz da TV.
#include "ajustes.h"
#include "dados.h"
#include "folhaplr.h"
#include "gfx.h"
#include "layout.h"
#include "plrilha.h"
#include "plrui.h"
#include "tex_cache.h"
#include "text.h"
#include <SDL2/SDL.h>
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define LW 1920
#define LH 1080
#define PISO 4.5
#define BRILHO 0.80f   // o padrao do ajuste "Brilho da interface no player"
#define HDR 0.80f      // esmaecer.h: o fator da interface em HDR10, HLG e Dolby Vision

extern void ajustes_teste_vidro_env(void);

static unsigned char px[LW * LH * 4];
static int falhas;

static double lin(double c) { return c <= 0.04045 ? c / 12.92 : pow((c + 0.055) / 1.055, 2.4); }
static double lum(const unsigned char *p) {
  double v = 1.0 - p[3] / 255.0, c[3];
  for (int k = 0; k < 3; k++) c[k] = fmin(1.0, p[k] / 255.0 + v);
  return 0.2126 * lin(c[0]) + 0.7152 * lin(c[1]) + 0.0722 * lin(c[2]);
}
static void quadro(float brilho, float hdr) {
  gfx_osd_mult = 1.0f; gfx_hdr_ui = 1.0f;
  gfx_novo_quadro();
  glClearColor(0, 0, 0, 1);
  glClear(GL_COLOR_BUFFER_BIT);
  gfx_vidro_fosco_bloquear();
  gfx_furo((GfxRect){ 0, 0, LW, LH });
  gfx_osd_mult = brilho; gfx_hdr_ui = hdr;
}
// A cor mais comum da area e o fundo e o miolo do traco e o pixel mais claro.
static double contraste(GfxRect r) {
  static int h[1001];
  double topo = 0, fundo;
  int m = 0;
  memset(h, 0, sizeof h);
  glPixelStorei(GL_PACK_ALIGNMENT, 1);
  glReadPixels((int)r.x, LH - (int)(r.y + r.h), (int)r.w, (int)r.h, GL_RGBA, GL_UNSIGNED_BYTE, px);
  for (int i = 0; i < (int)r.w * (int)r.h; i++) {
    double l = lum(px + i * 4);
    if (l > topo) topo = l;
    h[(int)(l * 1000)]++;
  }
  for (int i = 0; i <= 1000; i++) if (h[i] > h[m]) m = i;
  fundo = (m + 0.5) / 1000.0;
  return (topo + 0.05) / (fundo + 0.05);
}
static void cobra(const char *caso, const char *peca, double c) {
  int ok = c >= PISO;
  printf("%s %-14s %-24s %5.2f:1\n", ok ? "ok   " : "FALHA", caso, peca, c);
  if (!ok) falhas++;
}

static const GfxRect FOLHA = { 1140, 100, 744, 500 };
static void folha(void) {
  plrui_material_s(FOLHA, 28.0f, 1, 1.0f, 0);
  plrui_folha_leitura(FOLHA, 28.0f, 1.0f);
}
static void rodada(const char *caso, float hdr) {
  static const char *const abas[] = { "Episódios", "Temporada" };
  static const char *const teclas[] = { "OK" }, *const rotulos[] = { "Tentar de novo" };
  static FtvMola mola;
  float larg, x0 = 0, fim = 0;
  int tem = 0;
  GfxRect cap;

  for (int i = 0; i < 2; i++) {   // o primeiro quadro so sobe as linhas para a GPU
    quadro(BRILHO, hdr); folha();
    ftv_texto(TXT_G20M, "Segure OK: opções da fonte", 1200, 200, 600, 0, 0, .62f, 1);
    larg = ftv_texto(TXT_G22M, "Descrição da fonte", 1200, 260, 600, 0, 0, .66f, 1);
    ftv_abas((GfxRect){ 1200, 320, 480, 48 }, abas, 2, 0, &mola, 0, .016f, 1);
    plrui_dicas(teclas, rotulos, 1, 1200, 440, 0, 1);
  }
  cobra(caso, "rodape da folha (62%)", contraste((GfxRect){ 1200, 186, 200, 28 }));
  cobra(caso, "segunda linha (66%)", contraste((GfxRect){ 1200, 246, larg, 28 }));
  cobra(caso, "aba nao escolhida", contraste((GfxRect){ 1470, 330, 180, 28 }));
  cobra(caso, "rotulo da dica", contraste((GfxRect){ 1250, 426, 110, 28 }));

  plrilha_shot_reset();
  for (Uint32 t = 1000; t < 3000; t += 16) {
    quadro(BRILHO, hdr);
    plrilha_relogio(1.0f, 3600.0);
    plrilha_desenhar(t);
  }
  plrilha_shot_linha(&x0, &fim, &tem);
  if (!tem || !plrilha_rect(&cap)) { printf("FALHA %-14s sem \"Termina as\"\n", caso); falhas++; return; }
  cobra(caso, "\"Termina as\"", contraste((GfxRect){ fim - 120, cap.y + cap.h * .5f - 13, 118, 26 }));
}

int main(void) {
  GLuint fbo, tex;
  const char *dir = getenv("NUVIO_DADOS");
  assert(dir && *dir);
  setenv("TZ", "UTC", 1); tzset();
  assert(SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER) == 0);
#ifdef NV_LINUX_DESKTOP
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_ES);
#endif
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
  SDL_Window *w = SDL_CreateWindow("texto_vidro", 0, 0, 64, 64, SDL_WINDOW_OPENGL | SDL_WINDOW_HIDDEN);
  assert(w && SDL_GL_CreateContext(w));
  layout_modo_definir(0); layout_tela_definir(LW, LH);
  glGenTextures(1, &tex); glBindTexture(GL_TEXTURE_2D, tex);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
  glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, LW, LH, 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL);
  glGenFramebuffers(1, &fbo); glBindFramebuffer(GL_FRAMEBUFFER, fbo);
  glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, tex, 0);
  assert(glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE);
  glViewport(0, 0, LW, LH); gfx_tamanho_alvo(LW, LH);
  assert(gfx_iniciar());
  if (!txt_iniciar("deploy/app", 1)) { puts("texto_vidro: sem deploy/app/fonts"); return 2; }
  tex_iniciar(16); gfx_icones_dir("deploy/app/art");
  dados_iniciar(dir); ajustes_dir(dir); ajustes_iniciar();
  ajustes_shot_valor("vidroLocal", 2);
  setenv("NUVIO_SHOT_VIDRO_FOSCO", "1", 1); ajustes_teste_vidro_env();
  plrilha_shot_hora(1790000000);
  ajustes_player_foco = 1 + ajustes_foco_estilo();

  rodada("SDR", 1.0f);
  rodada("HDR", HDR);

  assert(glGetError() == GL_NO_ERROR);
  printf(falhas ? "texto_vidro: %d falha(s)\n" : "texto_vidro: ok\n", falhas);
  return falhas ? 1 : 0;
}
