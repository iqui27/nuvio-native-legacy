// O caminho curto da linha pronta (lcMem) leva do texto cru a uma casa do cache. A
// casa pode ter sido reciclada para o MESMO texto em outro estilo, familia, enfase,
// espacamento ou camada: a linha devolvida tem de ser sempre a que foi pedida.
#include "gfx.h"
#include <SDL2/SDL_ttf.h>
#include <assert.h>
#include <stdio.h>
#include <string.h>

static int chaves;   // comparacoes da chave por extenso
#define strcmp(a, b) (chaves++, strcmp(a, b))
#include "../src/text.c"
#undef strcmp

enum { TITULOS = 300, TELAS = 2000, POR_TELA = 24, JEITOS = 9 };
static int certo[TITULOS][JEITOS], errados, pedidos;
static const char *const NOME[JEITOS] = {
  "titulo1", "sinopse", "legenda", "botao", "jetbrains", "negrito", "espaco 6", "espaco 1", "camada 1,5" };

static void titulo(int i, char *s, size_t n) {
  static const char *const P[] = { "Filme", "A Casa de", "O Segredo do", "Noite em" };
  snprintf(s, n, "%s Clz numero %d", P[i % 4], i);
}

static int largura(const char *s, int j) {
  static const TxtEstilo E[] = { TXT_TITULO1, TXT_DET_SIN, TXT_CAPTION, TXT_DET_BOTAO };
  float antes;
  int w;
  switch (j) {
    case 4: return txt_linha_familia(TXT_DET_SIN, s, 255, 255, 255, 255, TXT_FAMILIA_JETBRAINS).w;
    case 5: return txt_linha_corta_enfase(TXT_DET_SIN, s, 255, 255, 255, 255, 1e6f, TXT_FAMILIA_INTER, TXT_ENF_NEGRITO).w;
    case 6: return (int)(txt_tracking(TXT_DET_SIN, s, 255, 255, 255, -1, 0, 1, 6.0f) * 100.0f);
    case 7: return (int)(txt_tracking(TXT_DET_SIN, s, 255, 255, 255, -1, 0, 1, 1.0f) * 100.0f);
    case 8:
      antes = gfx_escala_entrar();
      w = txt_linha(TXT_DET_SIN, s, 255, 255, 255, 255).w;
      gfx_escala_sair(antes);
      return w;
    default: return txt_linha(E[j], s, 255, 255, 255, 255).w;
  }
}

// O valor de cada linha, com o cache e as tabelas curtas vazios.
static void medirCerto(void) {
  static const TxtEstilo E[] = { TXT_TITULO1, TXT_DET_SIN, TXT_CAPTION, TXT_DET_BOTAO };
  for (int i = 0; i < TITULOS; i++) {
    char s[64];
    titulo(i, s, sizeof s);
    for (int j = 0; j < JEITOS; j++) {
      txt_novo_quadro();
      fdEsquecer();
      certo[i][j] = largura(s, j);
      assert(certo[i][j] > 0);
      if (j < 4) assert(certo[i][j] == txt_largura(E[j], s));
      if (j == 4) assert(certo[i][j] == txt_largura_familia(TXT_DET_SIN, s, TXT_FAMILIA_JETBRAINS));
    }
  }
}

static unsigned semente = 12345;
static int sorte(int n) { semente = semente * 1103515245u + 12345u; return (int)((semente >> 16) % (unsigned)n); }

int main(void) {
  setvbuf(stdout, NULL, _IOLBF, 0);
  assert(SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER) == 0);
#ifndef __APPLE__
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_ES);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 0);
#endif
  SDL_Window *win = SDL_CreateWindow("mesmo-estilo", 0, 0, 1280, 720, SDL_WINDOW_OPENGL | SDL_WINDOW_HIDDEN);
  assert(win && SDL_GL_CreateContext(win));
  gfx_tamanho_alvo(1920, 1080);
  assert(gfx_iniciar());
  assert(txt_iniciar("deploy/app", 1));
  gfx_escala_ui_definir(1.5f);
  assert(TITULOS * JEITOS > MAX_LINHAS);
  medirCerto();

  // Telas sorteadas, cada uma em 4 jeitos e por 3 quadros, como uma lista que para.
  int despejosAntes = txt_despejos, porJeito[JEITOS] = {0};
  for (int t = 0; t < TELAS; t++) {
    int ti[POR_TELA], je = sorte(JEITOS);
    for (int i = 0; i < POR_TELA; i++) ti[i] = sorte(TITULOS);
    for (int q = 0; q < 3; q++) {
      txt_novo_quadro();
      for (int i = 0; i < POR_TELA; i++) {
        char s[64];
        titulo(ti[i], s, sizeof s);
        for (int k = 0; k < 4; k++) {
          int j = (je + k) % JEITOS, w = largura(s, j);
          pedidos++;
          if (w == certo[ti[i]][j]) continue;
          if (errados++ < 5) printf("ERRADA '%s' em %s: %d, certo %d\n", s, NOME[j], w, certo[ti[i]][j]);
          porJeito[j]++;
        }
      }
    }
  }
  for (int j = 0; j < JEITOS; j++) if (porJeito[j]) printf("  %s: %d erradas\n", NOME[j], porJeito[j]);
  printf("mesmo texto em varios estilos: %d erradas em %d pedidos, %d linhas recicladas\n",
         errados, pedidos, txt_despejos - despejosAntes);
  assert(txt_despejos - despejosAntes > MAX_LINHAS);
  assert(!errados);

  // Parada, a tela nao compara chave nenhuma: o caminho curto continua valendo.
  for (int q = 0; q < 40; q++) {
    txt_novo_quadro();
    if (q == 30) chaves = 0;
    for (int i = 0; i < POR_TELA; i++) {
      char s[64];
      titulo(i, s, sizeof s);
      largura(s, 0); largura(s, 1);
    }
  }
  printf("tela parada: %d chaves comparadas em %d pedidos\n", chaves, 10 * POR_TELA * 2);
  assert(chaves <= 10 * POR_TELA * 2 / 10);
  txt_encerrar();
  puts("texto_mesmo_estilo: ok");
  return 0;
}
