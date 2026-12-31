// Borda de logo sem franja: a cor pesa pelo alfa na reducao, na piramide e no
// filtro da GPU. O PNG do teste e branco com PRETO escondido no transparente, o
// caso comum: sobre fundo branco ele tem de sumir por completo.
//
//   1. tex_reduzir ate 2x: a cor de todo pixel visivel continua branca.
//   2. Imagem opaca: saida identica, byte a byte, a da bilinear de sempre.
//   3. Pedido -> decode -> envio -> gfx_logo, em varios tamanhos de tela.
#include "../src/sdlcompat.h"
#include <SDL2/SDL_image.h>
#include "../src/tex_cache.c"
#include "../src/dados.h"
#include <assert.h>

#define W 1920   // o layout do app: 1 px de layout = 1 px do alvo
#define H 1080
#define FOTO_W 720
#define FOTO_H 330
static unsigned char lido[W * H * 4];
static int falhas;
static void ok(int c, const char *m, int v) { printf("%s %s (%d)\n", c ? "ok   " : "FALHA", m, v); if (!c) falhas++; }

// Tracos finos, curvas e diagonais em `cor`, com o transparente em preto.
static SDL_Surface *logo(int w, int h, const unsigned char cor[3]) {
  SDL_Surface *s = SDL_CreateRGBSurfaceWithFormat(0, w, h, 32, SDL_PIXELFORMAT_ABGR8888);
  int x, y;
  assert(s);
  for (y = 0; y < h; y++) for (x = 0; x < w; x++) {
    unsigned char *q = (unsigned char *)s->pixels + y * s->pitch + x * 4;
    double u = (double)x / h, v = (double)y / h, d = hypot(fmod(u, 0.7) - 0.35, v - 0.5), a = 0;
    if (fabs(d - 0.28) < 0.035) a = 1; else if (fabs(d - 0.28) < 0.045) a = (0.045 - fabs(d - 0.28)) * 100;
    if (fabs(v - 0.5 - (fmod(u, 0.7) - 0.35)) < 0.02) a = 1;
    q[3] = (unsigned char)(a * 255 + 0.5);
    if (q[3]) memcpy(q, cor, 3); else q[0] = q[1] = q[2] = 0;
  }
  return s;
}
// A bilinear como era, para o caso opaco.
static void bilinearAntiga(const SDL_Surface *s, SDL_Surface *d) {
  unsigned fx = (unsigned)(((unsigned long long)s->w << 16) / (unsigned)d->w), fy = (unsigned)(((unsigned long long)s->h << 16) / (unsigned)d->h);
  int ox, oy, k;
  for (oy = 0; oy < d->h; oy++) for (ox = 0; ox < d->w; ox++) {
    long long X = (long long)ox * fx + (fx >> 1) - 32768, Y = (long long)oy * fy + (fy >> 1) - 32768;
    unsigned x, y, x1, y1, wx, wy;
    if (X < 0) X = 0;
    if (Y < 0) Y = 0;
    x = (unsigned)(X >> 16); y = (unsigned)(Y >> 16); wx = (unsigned)(X & 0xFFFF) >> 8; wy = (unsigned)(Y & 0xFFFF) >> 8;
    x1 = x + 1 < (unsigned)s->w ? x + 1 : x; y1 = y + 1 < (unsigned)s->h ? y + 1 : y;
    for (k = 0; k < 4; k++) {
#define P(i, j) ((unsigned char *)s->pixels)[(j) * (unsigned)s->pitch + (i) * 4 + (unsigned)k]
      ((unsigned char *)d->pixels)[oy * d->pitch + ox * 4 + k] = (unsigned char)((P(x, y) * (256 - wx) * (256 - wy) +
        P(x1, y) * wx * (256 - wy) + P(x, y1) * (256 - wx) * wy + P(x1, y1) * wx * wy + 32768) >> 16);
    }
  }
}
static GLuint pedir(const char *cam) {
  int t;
  for (t = 0; t < 600; t++) {
    GLuint x = tex_obter(cam);
    if (x) return x;
    tex_novo_quadro(); tex_bombear(8); SDL_Delay(5);
  }
  assert(!"o logo nao decodificou");
  return 0;
}
static void salvar(const char *dir, const char *nome) {
  SDL_Surface *s = SDL_CreateRGBSurfaceWithFormat(0, FOTO_W, FOTO_H, 32, SDL_PIXELFORMAT_ABGR8888);
  char cam[700];
  int y;
  assert(s);
  for (y = 0; y < FOTO_H; y++) memcpy((char *)s->pixels + y * s->pitch, lido + (H - 1 - y) * W * 4, FOTO_W * 4);
  snprintf(cam, sizeof cam, "%s/%s.png", dir, nome);
  assert(!IMG_SavePNG(s, cam)); SDL_FreeSurface(s);
}

int main(int argc, char **argv) {
  static const unsigned char BRANCO[3] = { 255, 255, 255 }, VERM[3] = { 230, 40, 40 };
  static const float LARG[] = { 700, 500, 420, 300, 233.7f, 151, 90, 47 };
  const char *dir = argc > 1 ? argv[1] : NULL;
  char cam[600], cam2[600];
  SDL_Surface *s, *r, *q;
  SDL_Window *jan;
  GLuint alvo, fbo, t;
  int x, y, i, k, pior = 255;
  assert(SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER) == 0);

  s = logo(500, 200, BRANCO);
  r = tex_reduzir(s, 333, 133); assert(r);
  for (y = 0; y < r->h; y++) for (x = 0; x < r->w; x++) {
    const unsigned char *p = (unsigned char *)r->pixels + y * r->pitch + x * 4;
    if (p[3]) for (k = 0; k < 3; k++) if (p[k] < pior) pior = p[k];
  }
  ok(pior == 255, "reducao de 1,5x: menor canal visivel do logo branco", pior);
  SDL_FreeSurface(r);
  r = tex_reduzir(s, 100, 40); assert(r); pior = 255;
  for (y = 0; y < r->h; y++) for (x = 0; x < r->w; x++) {
    const unsigned char *p = (unsigned char *)r->pixels + y * r->pitch + x * 4;
    if (p[3]) for (k = 0; k < 3; k++) if (p[k] < pior) pior = p[k];
  }
  ok(pior == 255, "reducao de 5x (media de area): menor canal visivel", pior);
  SDL_FreeSurface(r);

  q = SDL_CreateRGBSurfaceWithFormat(0, 317, 211, 32, SDL_PIXELFORMAT_ABGR8888); assert(q);
  for (i = 0, y = 1; i < q->pitch * q->h; i++) { y = y * 1103515245 + 12345; ((unsigned char *)q->pixels)[i] = i % 4 == 3 ? 255 : (unsigned char)(y >> 16); }
  for (i = 0, k = 0; i < 3; i++) {
    static const int T[3][2] = { { 212, 141 }, { 316, 210 }, { 159, 106 } };
    SDL_Surface *v = SDL_CreateRGBSurfaceWithFormat(0, T[i][0], T[i][1], 32, SDL_PIXELFORMAT_ABGR8888);
    r = tex_reduzir(q, T[i][0], T[i][1]); assert(r && v);
    bilinearAntiga(q, v);
    for (y = 0; y < r->h; y++) if (memcmp((char *)r->pixels + y * r->pitch, (char *)v->pixels + y * v->pitch, (size_t)r->w * 4)) k++;
    SDL_FreeSurface(r); SDL_FreeSurface(v);
  }
  ok(k == 0, "imagem opaca: linhas diferentes da bilinear de sempre", k);
  SDL_FreeSurface(q);

  // O caminho inteiro ate a tela.
  snprintf(cam, sizeof cam, "%s/arte_alfa_branco.png", getenv("TMPDIR") ? getenv("TMPDIR") : "/tmp");
  snprintf(cam2, sizeof cam2, "%s/arte_alfa_verm.png", getenv("TMPDIR") ? getenv("TMPDIR") : "/tmp");
  assert(!IMG_SavePNG(s, cam)); SDL_FreeSurface(s);
  s = logo(500, 200, VERM); assert(!IMG_SavePNG(s, cam2)); SDL_FreeSurface(s);
#ifdef NV_LINUX_DESKTOP
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_ES);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 0);
#endif
  jan = SDL_CreateWindow("arte_alfa", 0, 0, 64, 64, SDL_WINDOW_OPENGL | SDL_WINDOW_HIDDEN);
  assert(jan && SDL_GL_CreateContext(jan));
  glGenTextures(1, &alvo); glBindTexture(GL_TEXTURE_2D, alvo);
  glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, W, H, 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
  glGenFramebuffers(1, &fbo); glBindFramebuffer(GL_FRAMEBUFFER, fbo);
  glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, alvo, 0);
  assert(glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE);
  glViewport(0, 0, W, H); gfx_tamanho_alvo(W, H);
  assert(gfx_iniciar() && tex_iniciar(64)); tex_escala(1.0f);
  t = pedir(cam);
  glBindFramebuffer(GL_FRAMEBUFFER, fbo); glViewport(0, 0, W, H);
  for (i = 0; i < (int)(sizeof LARG / sizeof *LARG); i++) {
    char m[96];
    gfx_novo_quadro();
    glClearColor(1, 1, 1, 1); glClear(GL_COLOR_BUFFER_BIT);
    gfx_logo((GfxRect){ 40.3f, 30.6f, LARG[i], LARG[i] * 0.4f }, t, 1);
    glReadPixels(0, 0, W, H, GL_RGBA, GL_UNSIGNED_BYTE, lido);
    for (k = 0, pior = 255; k < W * H * 4; k++) if (k % 4 != 3 && lido[k] < pior) pior = lido[k];
    snprintf(m, sizeof m, "logo branco de 500 px a %.0f px sobre branco: pixel mais escuro", LARG[i]);
    ok(pior >= 253, m, pior);
  }
  if (dir) {
    GLuint v = pedir(cam2);
    glBindFramebuffer(GL_FRAMEBUFFER, fbo); glViewport(0, 0, W, H);
    for (i = 0; i < 2; i++) {
      gfx_novo_quadro();
      if (i) glClearColor(0.051f, 0.051f, 0.051f, 1); else glClearColor(1, 0.85f, 0.3f, 1);
      glClear(GL_COLOR_BUFFER_BIT);
      gfx_logo((GfxRect){ 10.3f, 10.6f, 380, 152 }, t, 1); gfx_logo((GfxRect){ 10.3f, 170.6f, 210, 84 }, t, 1);
      gfx_logo((GfxRect){ 240.3f, 170.6f, 120, 48 }, t, 1);
      gfx_logo((GfxRect){ 400.3f, 10.6f, 210, 84 }, v, 1); gfx_logo((GfxRect){ 400.3f, 170.6f, 120, 48 }, v, 1);
      glReadPixels(0, 0, W, H, GL_RGBA, GL_UNSIGNED_BYTE, lido);
      salvar(dir, i ? "logo-escuro" : "logo-claro");
    }
  }
  assert(glGetError() == GL_NO_ERROR);
  remove(cam); remove(cam2);
  if (falhas) { printf("%d falha(s)\n", falhas); return 1; }
  puts("borda de logo: PASS");
  return 0;
}
