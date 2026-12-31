// Janela de laboratorio, sem rede. Para executar, veja tests/fusao_home.sh.
// Inclui gfx.c para observar os programas reais sem acrescentar sondas ao app.
#include <assert.h>
#include <stdlib.h>
#include "../src/gfx.h"

// Falhas locais ao teste. O restante das chamadas chega ao mesmo driver.
static int falhaMemoria, falhaNome, falhaAlfa, leiturasBits;
static void *alocarTeste(size_t n) {
  if (falhaMemoria && n == 1080u * 64u * 3u) return NULL;
  return malloc(n);
}
static void gerarTeste(GLsizei n, GLuint *nomes) {
  if (falhaNome && n == 1) { *nomes = 0; return; }
  glGenTextures(n, nomes);
}
static void consultarTeste(GLenum chave, GLint *valor) {
  glGetIntegerv(chave, valor);
  if (chave == GL_ALPHA_BITS) {
    leiturasBits++;
    if (falhaAlfa) *valor = 0;
  }
}
#define malloc alocarTeste
#define glGenTextures gerarTeste
#define glGetIntegerv consultarTeste
#define ajustes_suavizar_degrades fusaoDose
#include "../src/gfx.c"
#undef ajustes_suavizar_degrades
#undef glGetIntegerv
#undef glGenTextures
#undef malloc

#if !NV_LAB_FUSAO_HOME || defined(NDEBUG)
#error "Ative NV_LAB_FUSAO_HOME e as assercoes para este teste"
#endif

enum { LARGURA = 1920, ALTURA = 1080 };
static unsigned char antes[ALTURA][LARGURA][4], depois[ALTURA][LARGURA][4];
static float doseTeste = 1;
float fusaoDose(void) { return doseTeste; }

static void ligado(GLuint programa) {
  GLint atual = 0;
  glGetIntegerv(GL_CURRENT_PROGRAM, &atual);
  assert(programa && (GLuint)atual == programa);
}

static int parHome(GLuint arte, int via, int fase, float fade) {
  const float topo[] = {.06f, .02f, .12f};
  const GfxRect caixa = {-200, -200, 2320, 1480};
  for (int candidato = 0; candidato <= 1; ++candidato) {
    gfx_novo_quadro();
    azulQuadro = (unsigned)fase;
    assert(azulVivo && !dinPendente);
    glClearColor(0, 0, 0, 0);
    glClear(GL_COLOR_BUFFER_BIT);
    gfx_fundo_din_desenhar(topo, .56f);
    assert(dinPendente && !dinAdiado);
    if (!candidato) {
      gfx_ambiente_descarregar();
      if (via == LUZ_ORIGINAL) ligado(progsVar[PV_FUNDO].prog);
      if (via == LUZ_TABELA) ligado(progsVar[PV_FUNDO_TAB].prog);
      if (via == LUZ_GERAL) ligado(progs[GFX_FUNDO_DIN].prog);
    }
    gfx_arte_cover(caixa, arte, 1.35f, 0, 0, .21f * (1 - fade) / (1 - .21f * fade));
    // Em fade 1, a arte anterior nem chega ao gfx_rect. A nova e a primeira.
    if (fade == 1) gfx_arte_cover(caixa, arte, 2.0f, 0, 0, .21f);
    assert(!dinPendente && glIsEnabled(GL_BLEND) && blendLigado);
    if (candidato && via != LUZ_SEPARADA) {
      assert(gfx_fill_modo[GFX_LUZ_DIN] > 0 && !gfx_fill_modo[GFX_FUNDO_DIN]);
      if (via == LUZ_ORIGINAL) ligado(progs[GFX_LUZ_DIN].prog);
      else {
        GLfloat fonte = -1;
        ligado(luzDinAnalitica.prog);
        glGetUniformfv(luzDinAnalitica.prog, luzDinAnalitica.foco, &fonte);
        assert(fonte == (float)via);
      }
    } else {
      assert(!gfx_fill_modo[GFX_LUZ_DIN] && gfx_fill_modo[GFX_FUNDO_DIN] > 0);
    }
    if (fade > 0 && fade < 1) gfx_arte_cover(caixa, arte, 2.0f, 0, 0, .21f * fade);
    GLint unidade, vinculada;
    glGetIntegerv(GL_ACTIVE_TEXTURE, &unidade);
    glGetIntegerv(GL_TEXTURE_BINDING_2D, &vinculada);
    assert(unidade == GL_TEXTURE0 && (GLuint)vinculada == arte && texAtual == arte);
    glReadPixels(0, 0, LARGURA, ALTURA, GL_RGBA, GL_UNSIGNED_BYTE, candidato ? depois : antes);
    assert(glGetError() == GL_NO_ERROR);
  }
  int pico = 0;
  for (int y = 0; y < ALTURA; ++y) for (int x = 0; x < LARGURA; ++x) {
    assert(antes[y][x][3] == 255 && depois[y][x][3] == 255);
    for (int c = 0; c < 3; ++c) {
      int d = abs(antes[y][x][c] - depois[y][x][c]);
      if (d > pico) pico = d;
    }
  }
  if (pico > (via == LUZ_SEPARADA ? 0 : 2)) {
    fprintf(stderr,"via=%d fase=%d dose=%.0f leve=%d fade=%.2f pico=%d\n",
            via, fase, doseTeste, efeitosLeves, fade, pico);
    abort();
  }
  return pico;
}

static void matriz(GLuint arte) {
  const int vias[] = {LUZ_GERAL, LUZ_ORIGINAL, LUZ_TABELA};
  const unsigned bloqueios[] = {(1u << PV_FUNDO) | (1u << PV_FUNDO_TAB), 1u << PV_FUNDO_TAB, 0};
  varMontar(PV_FUNDO);
  varMontar(PV_FUNDO_TAB);
  assert(progsVar[PV_FUNDO].prog && progsVar[PV_FUNDO_TAB].prog);
  for (int v = 0; v < 3; v++) {
    gfx_var_desligadas = bloqueios[v];
    int pico = 0;
    for (int dose = 0; dose <= 2; dose++)
      for (int leve = 0; leve <= 1; leve++) {
        doseTeste = (float)dose;
        gfx_definir_efeitos_leves(leve);
        for (int fase = 0; fase < 4; fase++)
          for (int passo = 0; passo <= 4; passo++) {
            int d = parHome(arte, vias[v], fase, .25f * passo);
            if (d > pico) pico = d;
          }
      }
    printf("via=%d pares=120 pico=%d\n", vias[v], pico);
  }
  doseTeste = 1;
  gfx_definir_efeitos_leves(0);
  // Tabela disponivel sem PV_FUNDO. A consulta nao deve mudar a textura.
  gfx_var_desligadas = 1u << PV_FUNDO;
  int lado = fundoTab.lado;
  assert(luzDinEscolher() == LUZ_TABELA && lado == fundoTab.lado);
  parHome(arte, LUZ_TABELA, 1, .5f);
  gfx_var_desligadas = 0;
}

static void recuos(GLuint arte, GLuint fbo, GLuint alvo) {
  int anterior = leiturasBits;
  assert(luzDinAlvo() && leiturasBits == anterior);
  GLuint outro;
  glGenFramebuffers(1, &outro);
  glBindFramebuffer(GL_FRAMEBUFFER, outro);
  glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, alvo, 0);
  assert(luzDinAlvo() && leiturasBits == anterior + 1);
  glBindFramebuffer(GL_FRAMEBUFFER, fbo);
  glDeleteFramebuffers(1, &outro);
  assert(luzDinAlvo() && leiturasBits == anterior + 2);
  gfx_tamanho_alvo(LARGURA, ALTURA);
  falhaAlfa = 1;
  parHome(arte, LUZ_SEPARADA, 1, .5f);
  falhaAlfa = 0;
  parHome(arte, LUZ_GERAL, 1, .5f);
  assert(leiturasBits == anterior + 4);
  varMontar(PV_FUNDO);
  varMontar(PV_FUNDO_TAB);
  assert(progsVar[PV_FUNDO].prog && progsVar[PV_FUNDO_TAB].prog);
  assert(luzDinEscolher() == LUZ_SEPARADA && !fundoTab.px);
  falhaMemoria = 1;
  parHome(arte, LUZ_SEPARADA, 0, .5f);
  falhaMemoria = 0;
  assert(!fundoTab.h && !fundoTab.px);
  falhaNome = 1;
  parHome(arte, LUZ_SEPARADA, 0, .5f);
  falhaNome = 0;
  assert(fundoTab.h == ALTURA && !fundoTab.tex[fundoTab.lado]);
  gfx_definir_efeitos_leves(1);
  parHome(arte, LUZ_TABELA, 0, .5f);
  // Uma troca da dose pode mudar o ruido antes de glGenTextures falhar.
  // Voltar a dose anterior precisa restaurar o Bayer 2x2, nao o zero novo.
  assert(fundoTab.ruido[0] == 96);
  doseTeste = 0;
  falhaNome = 1;
  parHome(arte, LUZ_SEPARADA, 0, .5f);
  falhaNome = 0;
  assert(!fundoTab.chave[6] && !fundoTab.ruido[0]);
  doseTeste = 1;
  parHome(arte, LUZ_TABELA, 0, .5f);
  assert(fundoTab.ruido[0] == 96);
  gfx_definir_efeitos_leves(0);
}

static void contexto(SDL_Window *janela, int numero) {
  SDL_GLContext ctx = SDL_GL_CreateContext(janela);
  assert(ctx);
  GLuint alvo, fbo;
  glGenTextures(1, &alvo);
  glBindTexture(GL_TEXTURE_2D, alvo);
  glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, LARGURA, ALTURA, 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL);
  glGenFramebuffers(1, &fbo);
  glBindFramebuffer(GL_FRAMEBUFFER, fbo);
  glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, alvo, 0);
  assert(glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE);
  glViewport(0, 0, LARGURA, ALTURA);
  gfx_tamanho_alvo(LARGURA, ALTURA);
  assert(gfx_iniciar());
  unsigned char padrao[80][108][4];
  for (int y = 0; y < 80; y++) for (int x = 0; x < 108; x++) {
    padrao[y][x][0] = x * 2; padrao[y][x][1] = y * 3;
    padrao[y][x][2] = (x + y) * 7; padrao[y][x][3] = 255;
  }
  GLuint arte = gfx_tex_rgba_criar(108, 80, &padrao[0][0][0]);
  assert(arte && !luzDinAnalitica.prog && !luzDinAnaliticaFalhou);
  if (!numero) {
    // Simula falha persistente do link ate o encerramento deste contexto.
    luzDinAnaliticaFalhou = 1;
    parHome(arte, LUZ_SEPARADA, 0, .5f);
    varMontar(PV_FUNDO);
    parHome(arte, LUZ_ORIGINAL, 0, 0);
    varMontar(PV_FUNDO_TAB);
    parHome(arte, LUZ_SEPARADA, 2, .5f);
    assert(!luzDinAnalitica.prog);
  } else {
    parHome(arte, LUZ_GERAL, 0, 0);
    assert(!fundoTab.px);
    recuos(arte, fbo, alvo);
    matriz(arte);
  }
  gfx_tex_rgba_destruir(arte);
  gfx_encerrar();
  assert(!luzDinAnalitica.prog && !luzDinAnaliticaFalhou && !luzDinFalhou && luzDinFbo < 0);
  glDeleteFramebuffers(1, &fbo);
  glDeleteTextures(1, &alvo);
  assert(glGetError() == GL_NO_ERROR);
  SDL_GL_DeleteContext(ctx);
}

int main(void) {
  SDL_SetHint("SDL_MAC_BACKGROUND_APP", "1");
  assert(SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER) == 0);
  SDL_Window *janela = SDL_CreateWindow("fusao_home", 0, 0, 64, 64, SDL_WINDOW_OPENGL | SDL_WINDOW_HIDDEN);
  assert(janela);
  contexto(janela, 0);
  contexto(janela, 1);
  SDL_DestroyWindow(janela);
  SDL_Quit();
  puts("PASS fusao_home");
  return 0;
}
