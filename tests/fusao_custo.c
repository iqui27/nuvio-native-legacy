// Custo local da Home Dinamica. Ver uso e leitura do CSV em fusao_custo.sh.
// Mesmo objeto de desenho do app, incluido para conferir a rota sem editar o produto.
#include <assert.h>
#include <mach/mach.h>
#include <sys/resource.h>
#include "../src/gfx.c"

#ifdef NDEBUG
#error "O ensaio exige as assercoes que conferem as rotas e a coleta"
#endif

enum { C_W = 1920, C_H = 1080, C_QUADROS = 24, C_LOTES = 8, C_N = C_QUADROS * C_LOTES };
enum { C_GERAL, C_OPACA, C_TABELA };
static const char *const nomeVia[] = {"geral", "opaca", "tabela"};
static const unsigned bloqueiosVia[] = {
  (1u << PV_FUNDO) | (1u << PV_FUNDO_TAB), 1u << PV_FUNDO_TAB, 0
};
static const int progSeparado[] = {
  GFX_FUNDO_DIN, GFX_NMODOS + 2 + PV_FUNDO, GFX_NMODOS + 2 + PV_FUNDO_TAB
};

// Uma janela contem oito lotes intercalados com o controle do mesmo processo.
// O RSS e do processo inteiro, incluindo o driver e as duas rotas ja aquecidas.
typedef struct {
  double envio, parede, cpu;
  double quadro[C_N], lote[C_LOTES];
  uint64_t rssAmostrado;
  long rssMaxProcesso;
} JanelaCusto;

static double custoCpuMs(const struct rusage *u) {
  return 1000.0 * (u->ru_utime.tv_sec + u->ru_stime.tv_sec)
       + 0.001 * (u->ru_utime.tv_usec + u->ru_stime.tv_usec);
}

static uint64_t custoRss(void) {
  mach_task_basic_info_data_t dados;
  mach_msg_type_number_t n = MACH_TASK_BASIC_INFO_COUNT;
  assert(task_info(mach_task_self(), MACH_TASK_BASIC_INFO, (task_info_t)&dados, &n) == KERN_SUCCESS);
  return dados.resident_size;
}

// Conferencia no driver so no aquecimento. Durante a janela verificamos o id
// que gfx_rect ligou, o numero de passadas e o avanco da tabela em cada quadro.
static void custoPrograma(GLuint programa) {
  GLint atual = 0;
  glGetIntegerv(GL_CURRENT_PROGRAM, &atual);
  assert(programa && (GLuint)atual == programa);
}

static void custoQuadro(GLuint arte, int via, int muda, int fundir, int i, int aquecer) {
  const GfxRect caixa = {-200, -200, 2320, 1480};
  const float fade = .5f;
  float topo[] = {.06f, .02f, .12f};
  if (muda) topo[2] += (i % 16) * .0025f;
  int lado = fundoTab.lado;
  gfx_novo_quadro();
  azulQuadro = (unsigned)i & 3u;
  glClearColor(0, 0, 0, 0);
  glClear(GL_COLOR_BUFFER_BIT);
  gfx_fundo_din_desenhar(topo, .56f);
  assert(dinPendente && !dinAdiado && azulVivo);
  if (!fundir) {
    gfx_ambiente_descarregar();
    assert(progAtual == progSeparado[via]);
    if (aquecer && !i)
      custoPrograma(via == C_GERAL ? progs[GFX_FUNDO_DIN].prog :
                    progsVar[via == C_OPACA ? PV_FUNDO : PV_FUNDO_TAB].prog);
  }
  gfx_arte_cover(caixa, arte, 1.35f, 0, 0, .21f * (1 - fade) / (1 - .21f * fade));
  if (fundir) {
#if NV_LAB_FUSAO_HOME
    if (via != C_OPACA) {
      assert(progAtual == GFX_NMODOS + 2 + PV_N && !luzDinAnaliticaFalhou);
      if (aquecer && !i) {
        GLfloat fonte = -1;
        custoPrograma(luzDinAnalitica.prog);
        glGetUniformfv(luzDinAnalitica.prog, luzDinAnalitica.foco, &fonte);
        assert(fonte == (via == C_GERAL ? LUZ_GERAL : LUZ_TABELA));
      }
    } else
#endif
    {
      assert(progAtual == GFX_LUZ_DIN);
      if (aquecer && !i) custoPrograma(progs[GFX_LUZ_DIN].prog);
    }
  }
  gfx_arte_cover(caixa, arte, 2.0f, 0, 0, .21f * fade);
  gfx_ambiente_descarregar();
  assert(!dinPendente && blendLigado && texAtual == arte);
  assert((gfx_fill_modo[GFX_LUZ_DIN] > 0) == fundir);
  assert((gfx_fill_modo[GFX_FUNDO_DIN] > 0) == !fundir);
  assert(gfx_fill_gpu == 3 - fundir);
  if (!aquecer) {
    int sobe = via == C_TABELA && !fundir && muda;
    assert(fundoTab.lado == (lado + sobe) % 3);
  }
}

static void custoLote(JanelaCusto *j, GLuint arte, int via, int muda, int fundir, int lote) {
  struct rusage a, b;
  Uint64 tempo[C_QUADROS + 1];
  double ms = 1000.0 / (double)SDL_GetPerformanceFrequency();
  assert(getrusage(RUSAGE_SELF, &a) == 0);
  tempo[0] = SDL_GetPerformanceCounter();
  for (int i = 0; i < C_QUADROS; ++i) {
    custoQuadro(arte, via, muda, fundir, i, 0);
    tempo[i + 1] = SDL_GetPerformanceCounter();
  }
  glFinish();  // Uma espera por lote, nunca uma espera por quadro.
  Uint64 fim = SDL_GetPerformanceCounter();
  assert(getrusage(RUSAGE_SELF, &b) == 0);
  assert(glGetError() == GL_NO_ERROR && !gfx_link_ocorreu());
  assert(fim >= tempo[C_QUADROS] && fim > tempo[0]);
  for (int i = 0; i < C_QUADROS; ++i) {
    assert(tempo[i + 1] >= tempo[i]);
    j->quadro[lote * C_QUADROS + i] = ms * (tempo[i + 1] - tempo[i]);
  }
  j->envio += ms * (tempo[C_QUADROS] - tempo[0]);
  j->parede += ms * (fim - tempo[0]);
  j->lote[lote] = ms * (fim - tempo[0]) / C_QUADROS;
  j->cpu += custoCpuMs(&b) - custoCpuMs(&a);
  uint64_t rss = custoRss();
  if (rss > j->rssAmostrado) j->rssAmostrado = rss;
  j->rssMaxProcesso = b.ru_maxrss;  // macOS informa bytes e o pico desde o inicio.
}

static int custoComparar(const void *x, const void *y) {
  double a = *(const double *)x, b = *(const double *)y;
  return (a > b) - (a < b);
}

static void custoRegistrar(FILE *csv, JanelaCusto *j, int bloco, const char *ordem,
                           int pos, int cena, int via, int muda, int fundir) {
  assert(j->envio > 0 && j->parede >= j->envio && j->cpu > 0 && j->rssAmostrado);
  qsort(j->quadro, C_N, sizeof(double), custoComparar);
  qsort(j->lote, C_LOTES, sizeof(double), custoComparar);
  // Posto mais proximo para os percentis dos 192 envios. A mediana e o
  // maximo de lote usam os tempos com espera divididos pelos 24 quadros.
  double mediana = .5 * (j->lote[C_LOTES / 2 - 1] + j->lote[C_LOTES / 2]);
  fprintf(csv, "%d,%s,%d,%c,%d,%s,%d,%s,%d,%d,%d,%.8f,%.8f,%.8f,%.8f,%.8f,%.8f,%.8f,%llu,%ld\n",
          bloco, ordem, pos, ordem[pos - 1], cena, nomeVia[via], muda,
          !fundir ? "separada" : NV_LAB_FUSAO_HOME ? "seletiva" : "atual",
          C_LOTES, C_QUADROS, 3 - fundir, j->envio / C_N, j->parede / C_N, j->cpu / C_N,
          j->quadro[(95 * C_N + 99) / 100 - 1], j->quadro[(99 * C_N + 99) / 100 - 1],
          mediana, j->lote[C_LOTES - 1], (unsigned long long)j->rssAmostrado, j->rssMaxProcesso);
}

static void custoCena(FILE *csv, GLuint arte, int bloco, const char *ordem, int pos, int cena) {
  // Rodar as cenas entre blocos. Dentro do bloco a sequencia e identica nos quatro processos.
  int caso = (cena + bloco - 2) % 6, via = caso / 2, muda = caso & 1;
  JanelaCusto j[2] = {0};
  gfx_var_desligadas = bloqueiosVia[via];
  for (int f = 0; f < 2; ++f)
    for (int i = 0; i < C_QUADROS; ++i) custoQuadro(arte, via, muda, f, i, 1);
  glFinish();
  assert(glGetError() == GL_NO_ERROR);
  (void)gfx_link_ocorreu();
  for (int lote = 0; lote < C_LOTES; ++lote)
    for (int lado = 0; lado < 2; ++lado) {
      int f = (bloco + pos + lote + lado) & 1;
      custoLote(&j[f], arte, via, muda, f, lote);
    }
  for (int f = 0; f < 2; ++f) custoRegistrar(csv, &j[f], bloco, ordem, pos, cena, via, muda, f);
}

int main(int argc, char **argv) {
  assert(argc == 5);
  int bloco = atoi(argv[1]), pos = atoi(argv[3]);
  const char *ordem = argv[2];
  assert(bloco >= 1 && bloco <= 5 && pos >= 1 && pos <= 4);
  assert(!strcmp(ordem, "ABBA") || !strcmp(ordem, "BAAB"));
  assert(ordem[pos - 1] == (NV_LAB_FUSAO_HOME ? 'B' : 'A'));
  SDL_SetHint("SDL_MAC_BACKGROUND_APP", "1");
  assert(SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER) == 0 && SDL_GetPerformanceFrequency());
  SDL_Window *janela = SDL_CreateWindow("fusao_custo", 0, 0, 64, 64, SDL_WINDOW_OPENGL | SDL_WINDOW_HIDDEN);
  assert(janela);
  SDL_GLContext ctx = SDL_GL_CreateContext(janela);
  assert(ctx);
  fprintf(stderr, "bloco=%d ordem=%s pos=%d GL=%s %s\n", bloco, ordem, pos,
          glGetString(GL_RENDERER), glGetString(GL_VERSION));
  GLuint alvo, fbo;
  glGenTextures(1, &alvo);
  glBindTexture(GL_TEXTURE_2D, alvo);
  glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, C_W, C_H, 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL);
  glGenFramebuffers(1, &fbo);
  glBindFramebuffer(GL_FRAMEBUFFER, fbo);
  glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, alvo, 0);
  assert(glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE);
  glViewport(0, 0, C_W, C_H);
  gfx_tamanho_alvo(C_W, C_H);
  assert(gfx_iniciar() && ajustes_suavizar_degrades() == 1.0f);
  gfx_definir_efeitos_leves(0);
  varMontar(PV_FUNDO);
  varMontar(PV_FUNDO_TAB);
  assert(progsVar[PV_FUNDO].prog && progsVar[PV_FUNDO_TAB].prog);
  unsigned char padrao[80][108][4];
  for (int y = 0; y < 80; ++y) for (int x = 0; x < 108; ++x) {
    padrao[y][x][0] = x * 2; padrao[y][x][1] = y * 3;
    padrao[y][x][2] = (x + y) * 7; padrao[y][x][3] = 255;
  }
  GLuint arte = gfx_tex_rgba_criar(108, 80, &padrao[0][0][0]);
  assert(arte);
  FILE *csv = fopen(argv[4], "a");
  assert(csv);
  for (int cena = 1; cena <= 6; ++cena) custoCena(csv, arte, bloco, ordem, pos, cena);
  assert(!ferror(csv) && !fclose(csv));
  gfx_tex_rgba_destruir(arte);
  gfx_encerrar();
  glDeleteFramebuffers(1, &fbo);
  glDeleteTextures(1, &alvo);
  assert(glGetError() == GL_NO_ERROR);
  SDL_GL_DeleteContext(ctx);
  SDL_DestroyWindow(janela);
  SDL_Quit();
  return 0;
}
