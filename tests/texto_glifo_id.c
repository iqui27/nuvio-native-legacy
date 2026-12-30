// Identidade estavel do glifo (src/text.c, atlasChave). A Inter aberta duas vezes
// no mesmo tamanho em pixels (um estilo em 1x, outro numa camada ampliada) tem de
// usar os glifos ja no atlas. Com o argumento "sem" (NUVIO_OPT_OFF=glifoid) so
// imprime o hash, para a comparacao por pixel.
#include "gfx.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../src/text.c"

enum { W = 1920, H = 1080 };
static unsigned char tela[W * H * 4];
static unsigned long long hash = 1469598103934665603ULL;
static const char *const S = "abc def ghi 123 Lista";

// Desenha `e` na camada `s` e devolve o hash do quadro.
static unsigned long long desenhar(TxtEstilo e, float s) {
  unsigned long long h = 1469598103934665603ULL;
  gfx_escala_ui_definir(s < 1.0f ? 1.0f : s);
  float antes = s != 1.0f ? gfx_escala_entrar() : 0.0f;
  txt_novo_quadro();
  glClearColor(0, 0, 0, 1); glClear(GL_COLOR_BUFFER_BIT);
  TxtLinha l = txt_linha_bruta(e, S, 255, 255, 255, 255);
  assert(l.tex && texEhAtlas(l.tex));
  txt_desenhar(l, 40.0f, 60.0f);
  if (s != 1.0f) gfx_escala_sair(antes);
  glReadPixels(0, 0, W, H, GL_RGBA, GL_UNSIGNED_BYTE, tela);
  for (size_t i = 0; i < sizeof tela; i += 4) h = (h ^ tela[i]) * 1099511628211ULL;
  return h;
}

int main(int argc, char **argv) {
  const int sem = argc > 1;
  const float esc = 1.25f;
  setvbuf(stdout, NULL, _IOLBF, 0);
  assert(SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER) == 0);
#ifndef __APPLE__
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_ES);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 0);
#endif
  SDL_Window *win = SDL_CreateWindow("glifo", 0, 0, 64, 64, SDL_WINDOW_OPENGL | SDL_WINDOW_HIDDEN);
  assert(win && SDL_GL_CreateContext(win));
  GLuint alvo, fbo;
  glGenTextures(1, &alvo); glBindTexture(GL_TEXTURE_2D, alvo);
  glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, W, H, 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL);
  glGenFramebuffers(1, &fbo); glBindFramebuffer(GL_FRAMEBUFFER, fbo);
  glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, alvo, 0);
  glViewport(0, 0, W, H);
  gfx_tamanho_alvo(W, H);
  assert(gfx_iniciar());
  assert(txt_iniciar("deploy/app", 1));

  // Um par de estilos do mesmo peso: o de `b` a 1,25x tem o corpo em pixels de `a`.
  int a = -1, b = -1, outro = -1;
  for (int i = 0; i < TXT_NFONTES && a < 0; i++)
    for (int j = 0; j < TXT_NFONTES; j++) {
      int ci = (int)(corpoAtual(i) + .5f), cj = (int)(corpoAtual(j) * esc + .5f);
      if (i != j && ESTILOS[i].peso == ESTILOS[j].peso && ci == cj && ci >= 20 && ci <= 30) { a = i; b = j; break; }
    }
  assert(a >= 0);
  // E um estilo de outro corpo: esse nunca pode reaproveitar.
  for (int i = 0; i < TXT_NFONTES && outro < 0; i++)
    if (ESTILOS[i].peso == ESTILOS[a].peso && (int)(corpoAtual(i) + .5f) >= (int)(corpoAtual(a) + .5f) + 4 &&
        (int)(corpoAtual(i) + .5f) <= 60) outro = i;
  assert(outro >= 0);

  unsigned long long ha = desenhar(a, 1.0f);
  int antes = txt_c3_glifo_uploads;
  unsigned long long hb = desenhar(b, esc);
  int novos = txt_c3_glifo_uploads - antes;
  hash = (ha * 31) ^ hb;
  printf("[glifo] %s novos_uploads=%d hash=%016llx\n", sem ? "sem" : "com", novos, hash);
  if (sem) return 0;
  assert(novos == 0);
  antes = txt_c3_glifo_uploads;
  desenhar(outro, 1.0f);
  assert(txt_c3_glifo_uploads > antes);

  // Camada fechada por excesso de fatores: atlas cai e volta igual.
  for (int i = 0; i < TXT_NCAM + 2; i++) desenhar(b, 1.3f + 0.05f * i);
  assert(desenhar(a, 1.0f) == ha);
  assert(desenhar(b, esc) == hb);
  // Atlas reiniciado.
  atlasResetPendente = 1;
  assert(desenhar(a, 1.0f) == ha);
  // Fontes fechadas e abertas de novo.
  txt_encerrar();
  assert(txt_iniciar("deploy/app", 1));
  assert(desenhar(a, 1.0f) == ha);
  assert(desenhar(b, esc) == hb);
  // Contexto grafico perdido.
  gfx_encerrar();
  assert(gfx_iniciar());
  gfx_tex_esquecer(0);
  glBindFramebuffer(GL_FRAMEBUFFER, fbo);
  antes = txt_c3_glifo_uploads;
  assert(desenhar(a, 1.0f) == ha);
  assert(txt_c3_glifo_uploads > antes);
  return 0;
}
