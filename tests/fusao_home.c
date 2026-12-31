// O fundo da Home e a arte numa passada (GFX_LUZ_DIN) contra as passadas separadas.
// Em cada par: alfa igual e no maximo 2 niveis por canal. Sem rede. Ver tests/fusao_home.sh.
// Inclui gfx.c para observar os programas reais sem acrescentar sondas ao app.
// argv[1]=antiga: a fusao de antes (NUVIO_OPT_OFF=fusaosel, ou gfx.c anterior com
// -DFUSAO_BASE) tem de REPROVAR, senao o teste nao prova nada.
#include <assert.h>
#include <stdlib.h>
#include "../src/gfx.h"

static int falhaBits, leiturasBits;
static void consultarTeste(GLenum chave, GLint *valor) {
  glGetIntegerv(chave, valor);
  if (chave == GL_BLUE_BITS) {
    leiturasBits++;
    if (falhaBits) *valor = 5;
  }
}
#define glGetIntegerv consultarTeste
#define ajustes_suavizar_degrades fusaoDose
#include "../src/gfx.c"
#undef ajustes_suavizar_degrades
#undef glGetIntegerv

#ifdef NDEBUG
#error "Este teste exige as assercoes"
#endif
#ifdef FUSAO_BASE   // gfx.c sem a escolha: so os pixels sao conferidos
enum { LUZ_ORIGINAL, LUZ_GERAL, LUZ_TABELA };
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

static int antiga, reprovados, pares;
static long excesso;
static GfxRect caixa = {-200, -200, 2320, 1480};
static float topo[3] = {.06f, .02f, .12f}, alfaLuz = .21f, grupo = 1;

static int comparar(void) {
  int pico = 0;
  for (int y = 0; y < ALTURA; ++y) for (int x = 0; x < LARGURA; ++x) {
    int p = 0;
    assert(antes[y][x][3] == depois[y][x][3]);
    for (int c = 0; c < 3; ++c) {
      int d = abs(antes[y][x][c] - depois[y][x][c]);
      if (d > p) p = d;
    }
    if (p > 2) excesso++;
    if (p > pico) pico = p;
  }
  return pico;
}
static void comecar(int fase) {
  gfx_novo_quadro();
  azulQuadro = (unsigned)fase;
  assert(azulVivo && !dinPendente);
  glClearColor(0, 0, 0, 0);
  glClear(GL_COLOR_BUFFER_BIT);
}
static void ler(int depoisDele) {
  glReadPixels(0, 0, LARGURA, ALTURA, GL_RGBA, GL_UNSIGNED_BYTE, depoisDele ? depois : antes);
  assert(glGetError() == GL_NO_ERROR);
}

// `rota` = o programa que a fusao tem de usar; `via` = o que o fundo sozinho usaria.
static int parHome(GLuint arte, int via, int rota, int fase, float fade) {
#ifndef FUSAO_BASE
  // Com o antigo pronto o novo so nasce no aquecimento: aqui ele ja passou.
  if (rota != LUZ_ORIGINAL && progs[GFX_LUZ_DIN].prog) { luzDinMontarAnalitica(); progAtual = -1; }
#endif
  double telas[2];
  for (int fundido = 0; fundido <= 1; ++fundido) {
    comecar(fase);
    gfx_fundo_din_desenhar(topo, .56f);
    assert(dinPendente && !dinAdiado);
    if (!fundido) {
      gfx_ambiente_descarregar();
      if (via == LUZ_ORIGINAL) ligado(progsVar[PV_FUNDO].prog);
      if (via == LUZ_TABELA) ligado(progsVar[PV_FUNDO_TAB].prog);
      if (via == LUZ_GERAL) ligado(progs[GFX_FUNDO_DIN].prog);
    }
    gfx_opacidade_grupo = grupo;
    gfx_arte_cover(caixa, arte, 1.35f, 0, 0, alfaLuz * (1 - fade) / (1 - alfaLuz * fade));
    // Em fade 1, a arte anterior nem chega ao gfx_rect. A nova e a primeira.
    if (fade == 1) gfx_arte_cover(caixa, arte, 2.0f, 0, 0, alfaLuz);
    assert(!dinPendente && glIsEnabled(GL_BLEND) && blendLigado);
    assert((gfx_fill_modo[GFX_LUZ_DIN] > 0) == fundido);
    assert((gfx_fill_modo[GFX_FUNDO_DIN] > 0) == !fundido);
    if (fundido) {
      if (rota == LUZ_ORIGINAL) ligado(progs[GFX_LUZ_DIN].prog);
#ifndef FUSAO_BASE
      else {
        GLfloat fonte = -1;
        ligado(luzDinAnalitica.prog);
        glGetUniformfv(luzDinAnalitica.prog, luzDinAnalitica.foco, &fonte);
        assert(fonte == (float)rota);
      }
#endif
    }
    if (fade > 0 && fade < 1) gfx_arte_cover(caixa, arte, 2.0f, 0, 0, alfaLuz * fade);
    gfx_opacidade_grupo = 1;
    telas[fundido] = gfx_fill_gpu;
    GLint unidade, vinculada;
    glGetIntegerv(GL_ACTIVE_TEXTURE, &unidade);
    glGetIntegerv(GL_TEXTURE_BINDING_2D, &vinculada);
    assert(unidade == GL_TEXTURE0 && (GLuint)vinculada == arte && texAtual == arte);
    ler(fundido);
  }
  assert(fabs(telas[0] - telas[1] - 1) < .001);   // sempre uma passada a menos
  int pico = comparar();
  pares++;
  if (pico > 2) {
    reprovados++;
    if (!antiga && rota == via)
      fprintf(stderr, "FALHA via=%d fase=%d dose=%.0f leve=%d fade=%.2f pico=%d\n",
              via, fase, doseTeste, efeitosLeves, fade, pico);
  }
  return pico;
}

static int reprovadosVia[3];
static void matriz(GLuint arte) {
  const int vias[] = {LUZ_GERAL, LUZ_ORIGINAL, LUZ_TABELA};
  const unsigned bloqueios[] = {(1u << PV_FUNDO) | (1u << PV_FUNDO_TAB), 1u << PV_FUNDO_TAB, 0};
  static const char *const nome[] = {"opaca", "geral", "tabela"};
  // A luz da arte por tras das fileiras; o Destaque entrando sobre o cinza escuro.
  static const struct { GfxRect r; float topo[3], alfa; const char *nome; } CENA[] = {
    {{-200, -200, 2320, 1480}, {.06f, .02f, .12f}, .21f, "luz"},
    {{0, 0, 1920, 1080}, {.055f, .055f, .060f}, .35f, "entrada35"},
    {{0, 0, 1920, 1080}, {.055f, .055f, .060f}, .80f, "entrada80"} };
  for (int c = 0; c < 3; c++) {
    caixa = CENA[c].r; memcpy(topo, CENA[c].topo, sizeof topo); alfaLuz = CENA[c].alfa;
    for (int v = 0; v < 3; v++) {
      gfx_var_desligadas = bloqueios[v];
      int pico = 0, r0 = reprovados, p0 = pares;
      long e0 = excesso;
      for (int dose = c ? 1 : 0; dose <= (c ? 1 : 2); dose++)
        for (int leve = 0; leve <= 1; leve++) {
          doseTeste = (float)dose;
          gfx_definir_efeitos_leves(leve);
          for (int fase = 0; fase < 4; fase++)
            for (int passo = 0; passo <= 4; passo++) {
              int d = parHome(arte, vias[v], antiga ? LUZ_ORIGINAL : vias[v], fase, .25f * passo);
              if (d > pico) pico = d;
            }
        }
      reprovadosVia[vias[v]] += reprovados - r0;
      printf("cena=%s via=%s pares=%d reprovados=%d pixels=%ld pico=%d\n", CENA[c].nome, nome[vias[v]],
             pares - p0, reprovados - r0, excesso - e0, pico);
    }
  }
  caixa = CENA[0].r; memcpy(topo, CENA[0].topo, sizeof topo); alfaLuz = CENA[0].alfa;
  doseTeste = 1;
  gfx_definir_efeitos_leves(0);
  gfx_var_desligadas = 0;
}

#ifndef FUSAO_BASE
static void recuos(GLuint arte, GLuint alvo) {
  // Programa sem link: a fusao de antes, sem passada a mais.
  glDeleteProgram(luzDinAnalitica.prog); luzDinAnalitica.prog = 0; progAtual = -1;
  luzDinAnaliticaFalhou = 1;
  parHome(arte, LUZ_GERAL, LUZ_ORIGINAL, 0, .5f);
  assert(!luzDinAnalitica.prog);
  luzDinAnaliticaFalhou = 0;
  parHome(arte, LUZ_GERAL, LUZ_GERAL, 0, .5f);
  // O alvo so e consultado quando muda.
  int n = leiturasBits;
  assert(luzDinAlvo8() && leiturasBits == n);
  GLuint outro; GLint fbo;
  glGetIntegerv(GL_FRAMEBUFFER_BINDING, &fbo);
  glGenFramebuffers(1, &outro);
  glBindFramebuffer(GL_FRAMEBUFFER, outro);
  glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, alvo, 0);
  assert(luzDinAlvo8() && leiturasBits == n + 1);
  glBindFramebuffer(GL_FRAMEBUFFER, (GLuint)fbo);
  glDeleteFramebuffers(1, &outro);
  gfx_tamanho_alvo(LARGURA, ALTURA);
  falhaBits = 1;   // alvo sem 8 bits por canal
  parHome(arte, LUZ_GERAL, LUZ_ORIGINAL, 1, .5f);
  falhaBits = 0;
  gfx_tamanho_alvo(LARGURA, ALTURA);
  // O aquecimento monta o GFX_LUZ_DIN antes de PV_FUNDO: nenhum link no meio de um quadro.
  glDeleteProgram(progs[GFX_LUZ_DIN].prog); progs[GFX_LUZ_DIN].prog = 0; progAtual = -1;
  assert(!progsVar[PV_FUNDO].prog);
  gfx_aquecer();
  assert(progs[GFX_LUZ_DIN].prog && !progsVar[PV_FUNDO].prog);
  // Antigo pronto e novo ausente: a entrada usa o antigo, sem link no quadro.
  { Programa novo = luzDinAnalitica; memset(&luzDinAnalitica, 0, sizeof luzDinAnalitica);
    gfx_var_desligadas = 1u << PV_FUNDO;
    assert(luzDinEscolher() == LUZ_ORIGINAL && !luzDinAnalitica.prog);
    luzDinAnalitica = novo;
    assert(luzDinEscolher() != LUZ_ORIGINAL);
    gfx_var_desligadas = 0; }
}
static void depoisDaMatriz(GLuint arte) {
  // Tabela disponivel sem PV_FUNDO. A consulta nao cria nem troca a textura.
  gfx_var_desligadas = 1u << PV_FUNDO;
  int lado = fundoTab.lado;
  dinPend[0] += .01f;
  assert(luzDinEscolher() == LUZ_TABELA && lado == fundoTab.lado);
  assert(parHome(arte, LUZ_TABELA, LUZ_TABELA, 1, .5f) <= 2);
  gfx_var_desligadas = 0;
  // O grupo apagando so muda o alfa da arte: o fundo pendente e o mesmo.
  grupo = .6f;
  for (int i = 0; i < 5; i++) assert(parHome(arte, LUZ_TABELA, LUZ_TABELA, i & 3, .25f * i) <= 2);
  grupo = 1;
}
#endif

#ifndef FUSAO_BASE
// A sonda de custo da TV (gfx_fusao_custo.inc): cada modo pega a rota que anuncia.
static void sonda(void) {
  static const struct { const char *modo; int prog; double telas; } S[] = {
    {"s", -1, 3}, {"a", GFX_LUZ_DIN, 2}, {"n", GFX_NMODOS + 2 + PV_N, 2},
    {"no", GFX_LUZ_DIN, 2}, {"ngm", GFX_NMODOS + 2 + PV_N, 2}, {"0", 0, 0} };
  for (int i = 0; i < 6; i++) {
    setenv("NUVIO_FUSAO_CUSTO", S[i].modo, 1);
    comecar(0);
    int cena = gfx_lab_fusao_custo();
    assert(cena == (S[i].telas > 0));
    assert(fabs(gfx_fill_gpu - S[i].telas) < .001 && !gfx_var_desligadas);
    assert((S[i].prog > 0) == (gfx_fill_modo[GFX_LUZ_DIN] > 0));
  }
  assert(glGetError() == GL_NO_ERROR);
}
#endif

// As outras fusoes do fundo da Dinamica, que a escolha NAO cobre: so mede.
static void outras(GLuint arte) {
  static const unsigned bloq[] = {(1u << PV_FUNDO) | (1u << PV_FUNDO_TAB), 1u << PV_FUNDO_TAB, 0};
  static const char *const nome[] = {"geral", "opaca", "tabela"};
  for (int v = 0; v < 3; v++) {
    int pico = 0;
    long e0 = excesso;
    gfx_var_desligadas = bloq[v];
    for (int i = 0; i < 6; i++) {
      for (int f = 0; f <= 1; f++) {
        comecar(i);
        gfx_fundo_din_desenhar(topo, .56f);
        if (!f) gfx_ambiente_descarregar();
        gfx_tex_aspect_atual = 1.35f;
        gfx_rect((GfxRect){0, 0, 1920, 560}, arte, GFX_VITRINE, .92f, .28f, 1, 0, 0, 0, 0, .2f + .16f * i);
        gfx_tex_aspect_atual = 0;
        gfx_ambiente_descarregar();
        assert((gfx_fill_modo[GFX_VITRINE_DIN] > 0) == f);
        ler(f);
      }
      int d = comparar();
      if (d > pico) pico = d;
    }
    printf("fora da escolha: GFX_VITRINE_DIN via=%s pares=6 pixels=%ld pico=%d\n", nome[v], excesso - e0, pico);
    excesso = e0;
  }
  gfx_var_desligadas = 0;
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
  assert(arte);
  parHome(arte, LUZ_GERAL, antiga ? LUZ_ORIGINAL : LUZ_GERAL, 0, 0);
#ifndef FUSAO_BASE
  if (!antiga && !numero) recuos(arte, alvo);
#endif
  if (numero) {
    varMontar(PV_FUNDO);
    varMontar(PV_FUNDO_TAB);
    assert(progsVar[PV_FUNDO].prog && progsVar[PV_FUNDO_TAB].prog);
    matriz(arte);
#ifndef FUSAO_BASE
    if (!antiga) { depoisDaMatriz(arte); sonda(); }
#endif
    outras(arte);
  }
  gfx_tex_rgba_destruir(arte);
  gfx_encerrar();
#ifndef FUSAO_BASE
  assert(!luzDinAnalitica.prog && !luzDinAnaliticaFalhou && !luzDinFalhou && luzDinFbo < 0);
#endif
  glDeleteFramebuffers(1, &fbo);
  glDeleteTextures(1, &alvo);
  assert(glGetError() == GL_NO_ERROR);
  SDL_GL_DeleteContext(ctx);
}

int main(int argc, char **argv) {
  antiga = argc > 1 && !strcmp(argv[1], "antiga");
  SDL_SetHint("SDL_MAC_BACKGROUND_APP", "1");
  assert(SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER) == 0);
  SDL_Window *janela = SDL_CreateWindow("fusao_home", 0, 0, 64, 64, SDL_WINDOW_OPENGL | SDL_WINDOW_HIDDEN);
  assert(janela);
  contexto(janela, 0);
  contexto(janela, 1);
  SDL_DestroyWindow(janela);
  SDL_Quit();
  int r = reprovadosVia[LUZ_GERAL] + reprovadosVia[LUZ_TABELA], ok = antiga ? r > 0 : !r;
  ok = ok && !reprovadosVia[LUZ_ORIGINAL];
  printf("%s fusao_home %s: %d comparacoes acima de 2 niveis\n", ok ? "PASS" : "FAIL", antiga ? "antiga" : "seletiva", r);
  return !ok;
}
