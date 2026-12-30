// O logo do foco (544x200, com piramide) durante o envio em faixas de uma
// promocao 1080p: sai na segunda chamada de tex_bombear (antes, na decima) e a
// arte continua na mesma (nona). Pixels certos em todos os niveis.
// Orcamento de tempo real do perfil (5 ms): com 0 o furo nunca cabe.
#include "../src/sdlcompat.h"
#include <SDL2/SDL_image.h>
#include <unistd.h>
#include "../src/tex_cache.c"
#include <assert.h>
#include <stdio.h>
#include "nvtmp.h"

static void preparar(void) {
  memset(itens, 0, sizeof itens);
  nMax = 16;
  filaIni = filaFim = decIni = decFim = 0;
  mtx = SDL_CreateMutex(); cond = SDL_CreateCond();
  condDec = SDL_CreateCond(); condLivre = SDL_CreateCond();
  rodando = 1;
  orcamento = 512L * 1024 * 1024;
  bytesUsados = 0;
}

static SDL_Surface *superficie(int w, int h, unsigned semente) {
  SDL_Surface *s = SDL_CreateRGBSurfaceWithFormat(0, w, h, 32, SDL_PIXELFORMAT_ABGR8888);
  int x, y;
  assert(s);
  for (y = 0; y < h; y++) {
    unsigned char *l = (unsigned char *)s->pixels + (size_t)y * s->pitch;
    for (x = 0; x < w; x++) {
      l[x * 4 + 0] = (unsigned char)(x + semente);
      l[x * 4 + 1] = (unsigned char)(y * 3);
      l[x * 4 + 2] = (unsigned char)((x ^ y) + semente);
      l[x * 4 + 3] = 255;
    }
  }
  return s;
}

static void decodificado(int i, const char *nome, SDL_Surface *s, int urgente) {
  snprintf(itens[i].caminho, sizeof itens[i].caminho, "%s", nome);
  itens[i].hash = hashCaminho(nome);
  itens[i].estado = DECODIFICADO;
  itens[i].sup = s;
  itens[i].urgente = urgente;
  itens[i].limite = urgente ? 1920 : 640;
}

static void nivelIgual(GLuint tex, SDL_Surface *s) {
  int n = 0;
  glBindTexture(GL_TEXTURE_2D, tex);
  for (; s; s = s->userdata, n++) {
    unsigned char *lido = malloc((size_t)s->w * s->h * 4);
    glGetTexImage(GL_TEXTURE_2D, n, GL_RGBA, GL_UNSIGNED_BYTE, lido);
    for (int y = 0; y < s->h; y++)
      assert(!memcmp(lido + (size_t)y * s->w * 4, (unsigned char *)s->pixels + (size_t)y * s->pitch,
                     (size_t)s->w * 4));
    free(lido);
  }
  assert(glGetError() == GL_NO_ERROR);
}

static SDL_Surface *comNiveis(int w, int h, unsigned semente) {
  SDL_Surface *s = superficie(w, h, semente);
  assert(tex_piramide_cpu(s) > 0);
  return s;
}

// Chamadas ate a arte e ate o logo. `chega` = chamada antes da qual o logo
// fica pronto; `quenteLogo` 0 = ninguem o desenha mais (foco ja saiu dele).
static void rodar(int quenteLogo, int *nArte, int *nLogo) {
  SDL_Surface *arte = comNiveis(1920, 1080, 7), *logo = comNiveis(544, 200, 3);
  SDL_Surface *ra = comNiveis(1920, 1080, 7), *rl = comNiveis(544, 200, 3);
  preparar();
  uplAbortar();
  decodificado(0, "https://x/heroi.jpg", arte, 0);
  itens[0].card = 1;
  *nArte = *nLogo = 0;
  for (int c = 1; c <= 20 && !(*nArte && *nLogo); c++) {
    if (c == 2) decodificado(1, "https://x/logo.png", logo, 2);
    quadroAtual += 1;
    if (!*nArte) itens[0].ultimoQuadro = quadroAtual;
    if (c >= 2 && !*nLogo) itens[1].ultimoQuadro = quenteLogo ? quadroAtual : quadroAtual - 3;
    itens[0].ultimoPedido = itens[1].ultimoPedido = SDL_GetTicks();
    tex_upl_bytes = 0;
    tex_bombear(3);
    // Fora a chamada da piramide, o logo soma no maximo uma faixa a da arte.
    if (c < 9) assert(tex_upl_bytes <= 2 * NV_TEX_FAIXA_BYTES);
    if (!*nArte && itens[0].estado == PRONTO) *nArte = c;
    if (!*nLogo && itens[1].estado == PRONTO) *nLogo = c;
  }
  assert(*nArte && *nLogo);
  nivelIgual(itens[0].tex, ra);
  nivelIgual(itens[1].tex, rl);
  glDeleteTextures(1, &itens[0].tex);
  glDeleteTextures(1, &itens[1].tex);
  tex_piramide_liberar(ra);
  tex_piramide_liberar(rl);
}

int main(void) {
  SDL_Window *w; SDL_GLContext gl;
  int arte, logo;
  const char *e = getenv("NUVIO_OPT_OFF");
  int ligado = !(e && strstr(e, "logofura"));
  assert(SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER) == 0);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 1);
  w = SDL_CreateWindow("texlogofura", 0, 0, 64, 64, SDL_WINDOW_OPENGL | SDL_WINDOW_HIDDEN);
  assert(w); gl = SDL_GL_CreateContext(w); assert(gl);
  rodar(1, &arte, &logo);   // aquece o driver e os piores custos medidos
  uplPiorMs[0] = 2.5; uplPiorMs[1] = 1.0; uplPiorMs[2] = 6.0;
  rodar(1, &arte, &logo);
  printf("logo do foco: chamada %d, arte: chamada %d\n", logo, arte);
  assert(arte == 9);
  assert(logo == (ligado ? 2 : 10));
  puts(ligado ? "ok  o logo do foco sai junto da faixa, sem atrasar a arte" : "ok  desligado: como antes");
  rodar(0, &arte, &logo);
  printf("logo sem foco: chamada %d, arte: chamada %d\n", logo, arte);
  assert(arte == 9 && logo == 10);
  puts("ok  logo que ninguem desenha mais nao fura");
  // Geracao no envio: dois logos decodificados, o do slot menor e de um foco
  // que ja passou. O do foco atual sobe primeiro; o velho sobe em seguida.
  { SDL_Surface *velho = superficie(192, 64, 1), *novo = superficie(192, 64, 2);
    preparar();
    decodificado(2, "https://x/velho.png", velho, 2);
    decodificado(5, "https://x/novo.png", novo, 2);
    quadroAtual += 10;
    itens[2].ultimoQuadro = quadroAtual - 5;
    itens[5].ultimoQuadro = quadroAtual;
    assert(tex_bombear(1) == 1);
    assert(itens[5].estado == PRONTO && itens[2].estado == DECODIFICADO);
    assert(tex_bombear(1) == 1 && itens[2].estado == PRONTO);
    puts("ok  o logo do foco atual sobe antes do de um foco que ja passou"); }
  SDL_GL_DeleteContext(gl); SDL_DestroyWindow(w);
  puts("texlogofura: tudo ok");
  return 0;
}
