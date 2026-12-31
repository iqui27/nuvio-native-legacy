// Canto de raio em pixels: o shader mede o raio pela ALTURA, entao peca em
// retrato que divide pela largura (ou pelo menor lado) sai com canto maior.
// Com um diretorio de saida, grava o PNG das pecas reais sem arte.
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <SDL2/SDL.h>
#include <SDL2/SDL_image.h>
#include "gl_compat.h"
#include "gfx.h"
#include "text.h"
#include "dados.h"

void t_pa_imagem(GfxRect r, float px);
void t_pa_vaga(GfxRect r, float px);
void t_pa_veu(GfxRect r, float px);
void t_ex_cartaz(GfxRect r);
void t_ex_salvo(GfxRect r);
void t_avisos_central(void);
void t_cq_foto(GfxRect r, float px);
void t_colecao(GfxRect r);

#define W 1920
#define H 1080
static struct { GfxRect r; float raio; } v[64];
static int n, falhas;
void sonda(GfxRect r, float raio) {
  if (n < 64 && raio > 0.0f) { v[n].r = r; v[n].raio = raio; n++; }
}
// Toda anotacao feita no retangulo `r` tem de dar `px` de canto na tela.
static void conferir(const char *nome, GfxRect r, float px) {
  int vistos = 0;
  float pior = px;
  for (int i = 0; i < n; i++) {
    if (fabsf(v[i].r.w - r.w) > 0.5f || fabsf(v[i].r.h - r.h) > 0.5f) continue;
    float obtido = v[i].raio * v[i].r.h;
    vistos++;
    if (fabsf(obtido - px) > fabsf(pior - px)) pior = obtido;
  }
  int ok = vistos && fabsf(pior - px) <= 0.5f;
  printf("[canto] %-22s %4.0fx%-4.0f pede %5.1f obtem %5.1f %s\n", nome, r.w, r.h, px, pior,
         ok ? "ok" : "FALHA");
  falhas += !ok;
  n = 0;
}
static void salvar(const char *dir, const char *nome) {
  if (!dir) return;
  unsigned char *p = malloc(W * H * 4), *q = malloc(W * H * 4);
  char caminho[1024];
  glReadPixels(0, 0, W, H, GL_RGBA, GL_UNSIGNED_BYTE, p);
  for (int y = 0; y < H; y++) SDL_memcpy(q + y * W * 4, p + (H - 1 - y) * W * 4, W * 4);
  for (int i = 3; i < W * H * 4; i += 4) q[i] = 255;
  SDL_Surface *s = SDL_CreateRGBSurfaceWithFormatFrom(q, W, H, 32, W * 4, SDL_PIXELFORMAT_ABGR8888);
  mkdir(dir, 0755);
  snprintf(caminho, sizeof caminho, "%s/%s.png", dir, nome);
  assert(IMG_SavePNG(s, caminho) == 0);
  SDL_FreeSurface(s); free(p); free(q);
}
static void fundo(void) {
  gfx_novo_quadro();
  glClearColor(0.62f, 0.64f, 0.68f, 1.0f);
  glClear(GL_COLOR_BUFFER_BIT);
}

int main(int argc, char **argv) {
  const char *dir = argc > 1 && argv[1][0] ? argv[1] : NULL;
  dados_iniciar(getenv("NUVIO_DADOS"));
  assert(SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER) == 0);
#ifdef NV_LINUX_DESKTOP
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_ES);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 0);
#endif
  SDL_Window *janela = SDL_CreateWindow("canto", 0, 0, 64, 64, SDL_WINDOW_OPENGL | SDL_WINDOW_HIDDEN);
  assert(janela && SDL_GL_CreateContext(janela));
  GLuint alvo = 0, fbo = 0;
  glGenTextures(1, &alvo);
  glBindTexture(GL_TEXTURE_2D, alvo);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
  glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, W, H, 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL);
  glGenFramebuffers(1, &fbo);
  glBindFramebuffer(GL_FRAMEBUFFER, fbo);
  glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, alvo, 0);
  assert(glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE);
  glViewport(0, 0, W, H);
  gfx_tamanho_alvo(W, H);
  assert(gfx_iniciar());
  const char *app = getenv("NV_APP") ? getenv("NV_APP") : "deploy/app";
  char arte[1024];
  snprintf(arte, sizeof arte, "%s/art", app);
  assert(txt_iniciar(app, 1));
  gfx_icones_dir(arte);

  GfxRect agora = { 80, 80, 175, 262 }, grade = { 300, 80, 175, 262 }, veu = { 520, 80, 175, 262 };
  GfxRect ex = { 760, 80, 200, 300 }, salvo = { 1000, 80, 240, 360 };
  GfxRect col = { 1300, 80, 112, 168 }, cq = { 80, 460, 420, 565 };
  fundo(); n = 0;
  t_pa_imagem(agora, 16.0f); conferir("paraagora.imagem", agora, 16.0f);
  t_pa_vaga(grade, 16.0f);   conferir("paraagora.vaga", grade, 16.0f);
  t_pa_veu(veu, 16.0f);      conferir("paraagora.veuVizinha", veu, 16.0f);
  t_ex_cartaz(ex);           conferir("explorar.cartaz", ex, 10.0f);
  t_ex_salvo(salvo);         conferir("explorar.exsvCartaz", salvo, 19.0f);
  t_colecao(col);            conferir("farol.colecao_arte", col, 16.0f);
  t_cq_foto(cq, 36.0f);      conferir("conquistas.foto", cq, 36.0f);
  salvar(dir, "canto_pecas");

  fundo(); n = 0;
  t_avisos_central();
  { GfxRect p = { 0, 0, 760, H - 48 }; conferir("avisos.central", p, 28.0f); }
  salvar(dir, "canto_avisos");

  printf("[canto] falhas=%d gl=%d\n", falhas, (int)glGetError());
  return falhas != 0;
}
