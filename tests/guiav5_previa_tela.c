/* A PREVIA DO GUIA NA TELA CHEIA: o furo do video abre mesmo com a luz do ambiente
 * pendente, e a cena parada (gfx_cena_parada) devolve os MESMOS pixels das passadas.
 *
 * Um roteiro com relogio de mentira desenha o Guia num FBO RGBA8 de 1920x1080, com a
 * sequencia de quadro do main.c. PAPEL:
 *   furo     confere o alfa do video no alto direito (com luz pendente)
 *   escreve  manda cada quadro (RGBA) para o arquivo/FIFO QUADROS
 *   le       compara cada quadro com o de QUADROS; diferenca = falha
 *   (nada)   so as contas de preenchimento por estado
 * VIDRO=0 material solido; VIVO=1 previa no ar; LUZ=1 ambiente ligado; CENA=0 desliga a copia.
 * Com -DGUIAV_BASE compila contra uma arvore sem gfx_cena_* (tests/guiav5_previa_tela.sh). */
#define main principal_shot_main
#include "guiav5_principal_shot.c"
#undef main
#include "corviva.h"

static Uint32 relogio = 5000;
Uint32 __wrap_SDL_GetTicks(void) { return relogio; }
Uint64 __wrap_SDL_GetTicks64(void) { return relogio; }
/* O orcamento de texto por quadro mede com este: parado, a rasterizacao nao depende da maquina. */
Uint64 __wrap_SDL_GetPerformanceCounter(void) { return (Uint64)relogio * 1000; }
Uint64 __wrap_SDL_GetPerformanceFrequency(void) { return 1000000; }
time_t __wrap_time(time_t *t) {
  time_t v = (time_t)1790000100 + relogio / 1000;   /* data fixa: a grade sai igual nos dois lados */
  if (t) *t = v;
  return v;
}

static GLuint fbo, fboTex;
static int luz;
static void alvo(void) {
  glGenTextures(1, &fboTex); glBindTexture(GL_TEXTURE_2D, fboTex);
  glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, 1920, 1080, 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
  glGenFramebuffers(1, &fbo); glBindFramebuffer(GL_FRAMEBUFFER, fbo);
  glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, fboTex, 0);
  assert(glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE);
  glBindTexture(GL_TEXTURE_2D, 0);
}
static void quadro_main(void) {
  relogio += 16;
  tex_bombear(8);
  gfx_novo_quadro(); tex_novo_quadro(); gfx_sem_recorte();
  gfx_ambiente_preparar();
  glClearColor(NV_COR_FUNDO_R, NV_COR_FUNDO_G, NV_COR_FUNDO_B, 1.0f);
  glClear(GL_COLOR_BUFFER_BIT);
  gfx_ambiente(1.0f);
  txt_novo_quadro();
  g5ui_draw();
  gfx_ambiente_descarregar();
}

static unsigned char *px, *ref;
static FILE *fluxo;
static int le, escreve, nq, ruins, pior, capturas;
static void conferir(const char *onde) {
  nq++;
  if (!le && !escreve) return;
  glReadPixels(0, 0, 1920, 1080, GL_RGBA, GL_UNSIGNED_BYTE, px);
  if (escreve) { assert(fwrite(px, 1, 1920 * 1080 * 4, fluxo) == 1920 * 1080 * 4); return; }
  assert(fread(ref, 1, 1920 * 1080 * 4, fluxo) == 1920 * 1080 * 4);
  if (!memcmp(px, ref, 1920 * 1080 * 4)) return;
  int max = 0, n = 0, x0 = 1920, y0 = 1080, x1 = 0, y1 = 0;
  for (int i = 0; i < 1920 * 1080 * 4; i++) {
    int d = abs((int)px[i] - (int)ref[i]);
    if (!d) continue;
    int x = (i / 4) % 1920, y = 1079 - (i / 4) / 1920;
    n++; if (d > max) max = d;
    if (x < x0) x0 = x;
    if (x > x1) x1 = x;
    if (y < y0) y0 = y;
    if (y > y1) y1 = y;
  }
  if (max > pior) pior = max;
  if (ruins++ < 12 || max > 2)
    printf("  quadro %d (%s): %d canais diferem, max %d, em %d,%d-%d,%d\n", nq, onde, n, max, x0, y0, x1, y1);
}
static void contar(const char *estado) {
  printf("%-26s fill %.2f cheias %d rects %d |", estado, gfx_fill_gpu, gfx_n_cheio_gpu, gfx_n_rect);
  for (int i = 0; i < GFX_NMODOS; i++) if (gfx_fill_modo[i] > .02) printf(" %d=%.2f", i, gfx_fill_modo[i]);
  printf("\n");
}
static double fillFim;   /* preenchimento do ultimo quadro do passo */
static void passar(const char *nome, SDL_Keycode tecla, int quadros) {
  double soma = 0, max = 0;
  if (tecla) gv_event(tecla, 0);
  for (int i = 0; i < quadros; i++) {
    quadro_main(); conferir(nome); capturas += gfx_vidro_capturas;
    soma += gfx_fill_gpu; if (gfx_fill_gpu > max) max = gfx_fill_gpu;
  }
  fillFim = gfx_fill_gpu;
  printf("[media %.2f max %.2f] ", soma / quadros, max);
  contar(nome);
}
static void ao_vivo(void) {
  aberta = 1;
  gv_assistir("c1");
  CatItem it; assert(guia_pediu_preview(&it));
  float x, y, w, h; guia_preview_rect(&x, &y, &w, &h);
  player_mini_no_guia(x, y, w, h); player_manter_mini();
  cat_definir(&it, 1); player_abrir(0, NULL); player_marcar_canal(&it);
  static const VideoSimulacao sim = { .aceita = 1, .pronto = 1, .tocando = 1 };
  video_simular(&sim); player_definir_fonte("https://example.invalid/live.m3u8");
  assert(guia_preview_no_ar());
}
/* Parada, a dock custa uma camada (a copia), nunca as duas de vidro e degrade. */
static int magro(const char *onde, double teto) {
#ifndef GUIAV_BASE
  if (!gfx_cena_ligada || fillFim <= teto) return 0;
  printf("FALHOU: %s parada preenche %.2f telas (teto %.2f)\n", onde, fillFim, teto);
  return 1;
#else
  return 0;
#endif
}
static int sim_env(const char *n) { const char *v = getenv(n); return v && atoi(v); }

int main(void) {
  const char *papel = getenv("PAPEL"), *arq = getenv("QUADROS");
  int vivo = sim_env("VIVO"), falha = 0;
  luz = sim_env("LUZ");
  le = papel && !strcmp(papel, "le"); escreve = papel && !strcmp(papel, "escreve");
  setvbuf(stdout, NULL, _IOLBF, 0);
  assert(SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER) == 0);
  IMG_Init(IMG_INIT_PNG | IMG_INIT_JPG);
#ifndef __APPLE__
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_ES);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 0);
#endif
  SDL_Window *janela = SDL_CreateWindow("previa", 0, 0, 1920, 1080, SDL_WINDOW_OPENGL | SDL_WINDOW_HIDDEN);
  assert(janela && SDL_GL_CreateContext(janela));
  alvo();
  glViewport(0, 0, 1920, 1080);
  gfx_tamanho_alvo(1920, 1080);
  assert(gfx_iniciar());
  assert(txt_iniciar("deploy/app", 1));
  tex_iniciar(64);
  gfx_icones_dir("deploy/app/art");
  dados_iniciar(getenv("NUVIO_DADOS"));
  dados_gravar("ajustes.txt", "idioma 0\nidiomaAutoLocal 0\nselected_theme 2\nescalaTextoLocal 2\nescalaTextoVersaoLocal 1\n");
  ajustes_dir(getenv("NUVIO_DADOS"));
  gfx_escala_txt_definir(ajustes_escala_texto());
  ajustes_definir_vidro(!getenv("VIDRO") || sim_env("VIDRO"));
  context(); semear();
#ifndef GUIAV_BASE
  gfx_cena_ligada = !getenv("CENA") || sim_env("CENA");
#endif
  if (luz) {
    nv_ambiente_forca = 0.8f;   /* "Dinamica imersiva": ambar, como no relato da TCL */
    for (int i = 0; i < 4; i++) { nv_ambiente_viva[i][0] = .82f; nv_ambiente_viva[i][1] = .52f; nv_ambiente_viva[i][2] = .12f; }
  }
  px = malloc(1920 * 1080 * 4); ref = malloc(1920 * 1080 * 4); assert(px && ref);
  if (le || escreve) { assert(arq); fluxo = fopen(arq, le ? "rb" : "wb"); assert(fluxo); }

  g5ui_open("grade");
  if (vivo) ao_vivo();
  gv_zone = 0; gv_lin = 0; gv_pin = 0; gv_sb = 3; gv_chipi = 0; gv_card = 0;
  gv_snap_force = 1; gv_snapshot();
  passar("grade entra", 0, 60);
  passar("grade parada", 0, 30);
  /* 1,35 e 0,85 eram da grade sem blocos; desde 25/12 cada programa e um bloco cheio (+0,29 de tela). */
  if (ajustes_vidro()) falha |= magro("a Grade", vivo ? 1.65 : 1.18);
  if (papel && !strcmp(papel, "furo")) {
    unsigned char p[4];
    glReadPixels(1800, 1079 - 300, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, p);
    printf("alto direito (1800,300): rgba %d %d %d %d\n", p[0], p[1], p[2], p[3]);
    /* Os dois veus deixam uma sombra ali (alfa 45); opaco = o video nunca aparece. */
    if (p[3] > 60) { printf("FALHOU: o furo do video nao abriu\n"); falha = 1; }
    return falha;
  }
  passar("direita", SDLK_RIGHT, 40);
  passar("baixo", SDLK_DOWN, 50);
  passar("baixo", SDLK_DOWN, 50);
  passar("dock alta/baixa (t)", SDLK_t, 60);
  passar("dock alta/baixa (t)", SDLK_t, 60);
  gv_zone = 4; gv_chipi = 1; passar("filtros", 0, 40);
  gv_zone = 2; passar("heroi", 0, 40);
  gv_zone = 5; focus = 1105; gv_go("opcoes"); passar("folha opcoes abre", 0, 60);
  gv_event(SDLK_ESCAPE, 0); passar("folha opcoes fecha", 0, 60);
  gv_zone = 0; focus = 0; gv_go("cartoes"); passar("cartoes", 0, 60);
  if (ajustes_vidro()) falha |= magro("Cartoes", vivo ? 1.35 : 0.85);
  passar("cartoes direita", SDLK_RIGHT, 40);
  gv_go("grade"); passar("volta a grade", 0, 60);
  /* A Grade parada (dock na copia) saindo para outra tela: na fusao de 80 ms a dock e
   * redesenhada fora do gv_screen e tem de levar o painel junto. */
  go("fontes-gerenciar"); passar("sai para fontes", 0, 12);
  g5ui_open("grade"); passar("volta de fontes", 0, 60);
  g5ui_open("multiview-2"); passar("sai para o multiview", 0, 12);
  g5ui_open("grade"); passar("volta do multiview", 0, 60);
#ifndef GUIAV_BASE
  printf("vidro fosco %d, %d capturas no roteiro\n", gfx_vidro_fosco_efetivo(), capturas);
  printf("cena: %d copias, %d quadros saidos da copia, de %d\n", gfx_cena_copias, gfx_cena_usos, nq);
  if (gfx_cena_ligada && gfx_cena_usos < nq / 3) { printf("FALHOU: a cena parada quase nunca serviu\n"); falha = 1; }
#endif
  if (fluxo) fclose(fluxo);
  if (le) printf("quadros comparados %d, diferentes %d, pior diferenca %d/255\n", nq, ruins, pior);
  return falha || ruins > 0;
}
