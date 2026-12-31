// Linha de texto na grade fisica da tela. Em 1366x768 a escala nao e inteira (e
// nao e a mesma nos dois eixos): a linha caia em posicao e tamanho fracionarios e
// o GL_LINEAR a reamostrava. A linha desenhada tem de ser a rasterizada, byte a
// byte, em qualquer posicao pedida: isso tambem prova que ela nao treme ao andar.
#include "gfx.h"
#include <SDL2/SDL_image.h>
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../src/text.c"

static int W, H;
static unsigned char *tela;
static const char *const FRASES[] = { "Termina às 22:54", "Próximo episódio", "Áudio e legendas",
                                      "OiIl 1 0 O 8 B", "Esportes ao vivo", "Direção: Ana Luz" };
static const TxtEstilo ESTILO[] = { TXT_CAPTION, TXT_DET_SIN, TXT_DET_BOTAO, TXT_TITULO1 };
enum { NF = 6, NE = 4, NP = 11 };

static void limpar(void) { glClearColor(0, 0, 0, 1); glClear(GL_COLOR_BUFFER_BIT); }

// O retangulo de tinta do canal vermelho (branco sobre preto = cobertura).
static unsigned char *recorte(int *x0, int *y0, int *w, int *h) {
  int a = W, b = H, c = -1, d = -1;
  glReadPixels(0, 0, W, H, GL_RGBA, GL_UNSIGNED_BYTE, tela);
  for (int y = 0; y < H; y++) for (int x = 0; x < W; x++)
    if (tela[((H - 1 - y) * W + x) * 4]) {
      if (x < a) a = x; if (x > c) c = x; if (y < b) b = y; if (y > d) d = y;
    }
  assert(c >= 0);
  *x0 = a; *y0 = b; *w = c - a + 1; *h = d - b + 1;
  unsigned char *m = malloc((size_t)*w * (size_t)*h);
  for (int y = 0; y < *h; y++) for (int x = 0; x < *w; x++)
    m[y * *w + x] = tela[((H - 1 - (b + y)) * W + a + x) * 4];
  return m;
}

static void png(const char *pasta) {
  static const char *const L[] = { "Termina às 22:54", "Próximo episódio: A Casa no Fim da Rua",
    "Áudio e legendas  ·  Português (Brasil)", "OiIl 1 0 O 8 B  —  2h 14min  ·  4K HDR",
    "Direção de arte, elenco e sinopse completa do filme" };
  char nome[512];
  txt_novo_quadro();
  glClearColor(14 / 255.f, 15 / 255.f, 18 / 255.f, 1); glClear(GL_COLOR_BUFFER_BIT);
  for (int i = 0; i < 5; i++)
    txt_desenhar(txt_linha_bruta(i ? (i == 4 ? TXT_CAPTION : TXT_DET_SIN) : TXT_DET_BOTAO, L[i], 235, 237, 240, 255),
                 60.3f, 60.0f + i * 62.7f);
  glReadPixels(0, 0, W, H, GL_RGBA, GL_UNSIGNED_BYTE, tela);
  int cw = (int)(1100.0f * W / 1920), ch = (int)(400.0f * H / 1080);
  SDL_Surface *s = SDL_CreateRGBSurfaceWithFormat(0, cw, ch, 32, SDL_PIXELFORMAT_ABGR8888);
  for (int y = 0; y < ch; y++)
    memcpy((char *)s->pixels + y * s->pitch, tela + (size_t)(H - 1 - y) * W * 4, (size_t)cw * 4);
  snprintf(nome, sizeof nome, "%s/texto-%dx%d.png", pasta, W, H);
  assert(!IMG_SavePNG(s, nome));
  SDL_FreeSurface(s);
}

int main(int argc, char **argv) {
  setvbuf(stdout, NULL, _IOLBF, 0);
  assert(SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER) == 0);
#ifndef __APPLE__
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_ES);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 0);
#endif
  SDL_Window *win = SDL_CreateWindow("grade", 0, 0, 64, 64, SDL_WINDOW_OPENGL | SDL_WINDOW_HIDDEN);
  assert(win && SDL_GL_CreateContext(win));
  static const int TAM[][2] = { { 1280, 720 }, { 1366, 768 }, { 1920, 1080 }, { 3840, 2160 } };
  int falhas = 0;
  gfx_tamanho_alvo(1920, 1080);
  assert(gfx_iniciar());
  for (int t = 0; t < 4; t++) {
    W = TAM[t][0]; H = TAM[t][1];
    GLuint alvo, fbo;
    glGenTextures(1, &alvo); glBindTexture(GL_TEXTURE_2D, alvo);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, W, H, 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL);
    glGenFramebuffers(1, &fbo); glBindFramebuffer(GL_FRAMEBUFFER, fbo);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, alvo, 0);
    assert(glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE);
    glViewport(0, 0, W, H);
    gfx_tamanho_alvo(W, H);
    gfx_tex_esquecer(0);
    assert(txt_iniciar("deploy/app", W / 1920.0f));
    tela = realloc(tela, (size_t)W * H * 4);
    const float ex = W / 1920.0f, ey = H / 1080.0f;
    int casos = 0, difere = 0, instavel = 0, atlas = 0;
    unsigned long long hash = 1469598103934665603ULL;
    for (int e = 0; e < NE; e++) for (int f = 0; f < NF; f++) {
      unsigned char *ref = NULL; int rw = 0, rh = 0, ax = 0, ay = 0, rpx = 0, rpy = 0;
      for (int p = 0; p < NP; p++) {
        const float x = 200.0f + p * 0.37f, y = 300.0f + p * 0.3f;
        txt_novo_quadro();
        TxtLinha l = txt_linha_bruta(ESTILO[e], FRASES[f], 255, 255, 255, 255);
        assert(l.tex);
        limpar();
        txt_desenhar(l, x, y);
        int x0, y0, w, h;
        unsigned char *m = recorte(&x0, &y0, &w, &h);
        const int px = (int)(x * ex + .5f), py = (int)(y * ey + .5f);
        for (size_t i = 0; i < (size_t)W * H * 4; i += 4) hash = (hash ^ tela[i]) * 1099511628211ULL;
        casos++;
        if (!p) {
          ref = m; rw = w; rh = h; ax = x0; ay = y0; rpx = px; rpy = py;
          atlas += texEhAtlas(l.tex) != 0;
        } else {
          // Mesma forma, deslocada so por pixel inteiro, junto com o pedido.
          if (w != rw || h != rh || memcmp(m, ref, (size_t)w * h) || x0 - ax != px - rpx || y0 - ay != py - rpy)
            instavel++;
          free(m);
        }
        if (!texEhAtlas(l.tex)) {
          // Linha com textura propria: a tela e a mascara do SDL_ttf, byte a byte.
          SDL_Surface *cv = rasterLinha(ESTILO[e], FRASES[f], (SDL_Color){ 255, 255, 255, 255 },
                                        TXT_FAMILIA_INTER, 0);
          assert(cv);
          int ruins = 0;
          glReadPixels(0, 0, W, H, GL_RGBA, GL_UNSIGNED_BYTE, tela);
          for (int j = 0; j < cv->h; j++) for (int i = 0; i < cv->w; i++) {
            int a = ((Uint32 *)((char *)cv->pixels + j * cv->pitch))[i] >> 24;
            if (abs(a - tela[((H - 1 - (py + j)) * W + px + i) * 4]) > 1) ruins++;
          }
          if (ruins) difere++;
          SDL_FreeSurface(cv);
        }
      }
      free(ref);
    }
    printf("[grade] %dx%d casos=%d linhas_atlas=%d/%d fora_da_mascara=%d forma_instavel=%d hash=%016llx\n",
           W, H, casos, atlas, NE * NF, difere, instavel, hash);
    falhas += difere + instavel;
    if (argc > 1) png(argv[1]);
    txt_encerrar();
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glDeleteFramebuffers(1, &fbo); glDeleteTextures(1, &alvo);
    gfx_tex_esquecer(0);
  }
  printf("[grade] %s\n", falhas ? "FALHOU" : "OK");
  return falhas != 0;
}
