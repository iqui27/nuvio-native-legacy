#include <SDL2/SDL_image.h>
#include "../src/ajustes.c"
#include "catalogo.h"
#include "central.h"
#include "ctxmenu.h"
#include "dados.h"
#include "dicascontrole.h"
#include "gfx.h"
#include "gpunivel.h"
#include "home.h"
#include "ilha.h"
#include "layout.h"
#include "logoapp.h"
#include "menu.h"
#include "modal21.h"
#include "novidades20.h"
#include "nv_tokens.h"
#include "nvtmp.h"
#include "perfis.h"
#include "ponteiro.h"
#include "salvospainel.h"
#include "spotlight.h"
#include "tex_cache.h"
#include "text.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define W 1920
#define H 1080

static Uint32 gAg = 1000u;

static void enviarTecla(SDL_Keycode sym, void (*handler)(const SDL_Event *)) {
  SDL_Event e = {0};
  e.type = SDL_KEYDOWN;
  e.key.state = SDL_PRESSED;
  e.key.keysym.sym = sym;
  handler(&e);
  e.type = SDL_KEYUP;
  e.key.state = SDL_RELEASED;
  handler(&e);
}

/* Amostre a base do botão, fora das letras e dos cantos arredondados.
 * As coordenadas do Pencil partem do topo, as do OpenGL partem da base. */
static void conferirFoco(int x, int y) {
  unsigned char pixel[4];
  float r, g, b;
  ajustes_acento(&r, &g, &b);
  glReadPixels(x, H - 1 - y, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, pixel);
  assert(glGetError() == GL_NO_ERROR);
  assert(fabsf(pixel[0] - 255 * r) < 8 && fabsf(pixel[1] - 255 * g) < 8 &&
         fabsf(pixel[2] - 255 * b) < 8);
}

static void salvarPng(const char *dir, const char *nome) {
  static unsigned char p[W * H * 4], f[W * H * 4];
  char path[1024];
  SDL_Surface *s;
  if (!dir || !dir[0]) return;
  glFinish();
  glReadPixels(0, 0, W, H, GL_RGBA, GL_UNSIGNED_BYTE, p);
  assert(glGetError() == GL_NO_ERROR);
  for (int y = 0; y < H; y++) memcpy(f + y * W * 4, p + (H - 1 - y) * W * 4, W * 4);
  s = SDL_CreateRGBSurfaceWithFormatFrom(f, W, H, 32, W * 4, SDL_PIXELFORMAT_RGBA32);
  assert(s != NULL);
  snprintf(path, sizeof path, "%s/%s.png", dir, nome);
  assert(IMG_SavePNG(s, path) == 0);
  SDL_FreeSurface(s);
  printf("PNG %s\n", path);
}

static void quadroIni(void) {
  gAg += 16u;
  SDL_PumpEvents();
  ponteiro_quadro(gAg);
  txt_novo_quadro();
  tex_novo_quadro();
  tex_bombear(16);
  gfx_novo_quadro();
  glClearColor(0.055f, 0.058f, 0.070f, 1.0f);
  glClear(GL_COLOR_BUFFER_BIT);
}

static void definirModoVidro(int vidro) {
  valor[AJ_VIDRO] = vidro ? 0 : 1;
  assert(ajustes_vidro() == (vidro ? 1 : 0));
  gfx_modal_blur_invalidar();
}

static void popularCatalogo(void) {
  static CatItem itens[4];
  static CatFileira fils[2];
  memset(itens, 0, sizeof itens);
  memset(fils, 0, sizeof fils);

  snprintf(itens[0].titulo, sizeof itens[0].titulo, "Severance");
  snprintf(itens[0].genero, sizeof itens[0].genero, "Drama · Sci-Fi");
  snprintf(itens[0].meta, sizeof itens[0].meta, "2022 · 2 temporadas");
  snprintf(itens[0].backdrop, sizeof itens[0].backdrop, "deploy/app/art/00.jpg");
  snprintf(itens[0].poster, sizeof itens[0].poster, "deploy/app/art/01.jpg");
  snprintf(itens[0].imdb, sizeof itens[0].imdb, "tt11280740");
  snprintf(itens[0].tipo, sizeof itens[0].tipo, "series");
  itens[0].progresso = 42;
  itens[0].temporada = 2;
  itens[0].episodio = 4;
  itens[0].restanteMin = 22;

  snprintf(itens[1].titulo, sizeof itens[1].titulo, "Andor");
  snprintf(itens[1].genero, sizeof itens[1].genero, "Sci-Fi · Action");
  snprintf(itens[1].meta, sizeof itens[1].meta, "2022 · 2 temporadas");
  snprintf(itens[1].backdrop, sizeof itens[1].backdrop, "deploy/app/art/03.jpg");
  snprintf(itens[1].poster, sizeof itens[1].poster, "deploy/app/art/04.jpg");
  snprintf(itens[1].imdb, sizeof itens[1].imdb, "tt9253284");
  snprintf(itens[1].tipo, sizeof itens[1].tipo, "series");
  itens[1].progresso = 35;
  itens[1].temporada = 2;
  itens[1].episodio = 3;
  itens[1].restanteMin = 31;

  snprintf(itens[2].titulo, sizeof itens[2].titulo, "Arrival");
  snprintf(itens[2].genero, sizeof itens[2].genero, "Drama · Mystery");
  snprintf(itens[2].meta, sizeof itens[2].meta, "2016 · 116 min");
  snprintf(itens[2].backdrop, sizeof itens[2].backdrop, "deploy/app/art/05.jpg");
  snprintf(itens[2].poster, sizeof itens[2].poster, "deploy/app/art/06.jpg");
  snprintf(itens[2].imdb, sizeof itens[2].imdb, "tt2543164");
  snprintf(itens[2].tipo, sizeof itens[2].tipo, "movie");
  itens[2].naLista = 1;

  snprintf(itens[3].titulo, sizeof itens[3].titulo, "Dune: Part Two");
  snprintf(itens[3].genero, sizeof itens[3].genero, "Sci-Fi · Adventure");
  snprintf(itens[3].meta, sizeof itens[3].meta, "2024 · 166 min");
  snprintf(itens[3].backdrop, sizeof itens[3].backdrop, "deploy/app/art/07.jpg");
  snprintf(itens[3].poster, sizeof itens[3].poster, "deploy/app/art/08.jpg");
  snprintf(itens[3].imdb, sizeof itens[3].imdb, "tt15239678");
  snprintf(itens[3].tipo, sizeof itens[3].tipo, "movie");
  itens[3].naLista = 1;

  snprintf(fils[0].chave, sizeof fils[0].chave, "continue_watching");
  snprintf(fils[0].titulo, sizeof fils[0].titulo, "Continue Assistindo");
  snprintf(fils[0].tipo, sizeof fils[0].tipo, "series");
  fils[0].ini = 0;
  fils[0].n = 2;

  snprintf(fils[1].chave, sizeof fils[1].chave, "cinemeta_popular");
  snprintf(fils[1].titulo, sizeof fils[1].titulo, "Populares");
  snprintf(fils[1].tipo, sizeof fils[1].tipo, "movie");
  fils[1].ini = 0;
  fils[1].n = 4;

  cat_definir_tudo(itens, 4, fils, 2);
}

static void aquecerHome(SDL_Window *win, int quadros) {
  for (int i = 0; i < quadros; i++) {
    quadroIni();
    home_atualizar(1.0f / 60.0f, gAg);
    home_desenhar(gAg);
    ponteiro_desenhar();
    SDL_GL_SwapWindow(win);
  }
}

static int totalBlurCapturas = 0;

static int desenharCenaNovidades(SDL_Window *win, int quadros, const char *dir,
                                 const char *pngNome, int vidro) {
  int pronta = 0;
  for (int i = 0; i < quadros; i++) {
    quadroIni();
    home_atualizar(1.0f / 60.0f, gAg);
    home_desenhar(gAg);
    ilha_relogio_visivel(1);
    ilha_posicionar(1);
    ilha_coberta(novidades20_visivel());
    ilha_desenhar(gAg);
    novidades20_atualizar(1.0f / 60.0f, gAg);
    /* Meça o conteúdo do guia, sem esperar pela fila de artes da Home. */
    unsigned faltas = tex_n_falta;
    int textos = txt_pendentes;
    novidades20_desenhar(gAg);
    pronta = tex_n_falta == faltas && txt_pendentes == textos;
    ponteiro_desenhar();
    assert(gfx_modal_blur_passadas <= 2);
    if (!vidro) assert(gfx_modal_blur_capturas == 0 && gfx_modal_blur_passadas == 0);
    totalBlurCapturas += gfx_modal_blur_capturas;
    if (i == quadros - 1 && pngNome) {
      if (!strncmp(pngNome, "v01_", 4)) conferirFoco(180, 837);
      if (!strncmp(pngNome, "v03_", 4)) conferirFoco(180, 829);
      if (!strncmp(pngNome, "v04_", 4)) conferirFoco(650, 645);
      salvarPng(dir, pngNome);
    }
    SDL_GL_SwapWindow(win);
  }
  return pronta;
}

/* A primeira leitura das artes é assíncrona. Só uma prévia pronta pode
 * participar do teste de reutilização F3. Pare antes do limite de 240
 * quadros que força o congelamento no código de produção. */
static void aguardarPrevia(SDL_Window *win, int vidro) {
  for (int i = 0; i < 180; i++) {
    novidades20_mini_renders_zerar();
    if (desenharCenaNovidades(win, 1, NULL, NULL, vidro) &&
        novidades20_mini_renders() == 0) return;
    SDL_Delay(8);
  }
  assert(0 && "A prévia não estabilizou antes de F3");
}

static void capturarGuiaV01V04(SDL_Window *win, const char *dir) {
  novidades20_aparelho(-1);
#ifdef __APPLE__
  const char *plataforma = "macos";
  assert(strcmp(novidades20_dev_nome(), "macOS") == 0);
#else
  const char *plataforma = "linux";
  assert(strcmp(novidades20_dev_nome(), "Linux") == 0);
#endif

  for (int modo = 0; modo < 2; modo++) {
    int vidro = (modo == 0);
    const char *suf = vidro ? "glass" : "solido";
    definirModoVidro(vidro);

    valor[AJ_ANIM] = 0;
    novidades20_abrir(0);
    desenharCenaNovidades(win, 40, NULL, NULL, vidro);

    /* V01 Hero */
    novidades20_ir(0);
    aguardarPrevia(win, vidro);
    char nome[96];
    snprintf(nome, sizeof nome, "v01_%s", suf);
    gfx_modal_blur_invalidar();
    desenharCenaNovidades(win, 24, dir, nome, vidro);

    /* V02 Cap 1 (B5: 1 de 11) */
    novidades20_ir(1);
    assert(novidades20_cap_atual() == 1 && novidades20_caps_total() == 11);
    aguardarPrevia(win, vidro);
    snprintf(nome, sizeof nome, "v02_cap1_%s", suf);
    desenharCenaNovidades(win, 24, dir, nome, vidro);

    /* V02: capítulo 2, "A ilha do relógio". */
    novidades20_ir(2);
    assert(novidades20_cap_atual() == 2 && novidades20_caps_total() == 11);
    aguardarPrevia(win, vidro);
    snprintf(nome, sizeof nome, "v02_%s", suf);
    desenharCenaNovidades(win, 24, dir, nome, vidro);

    /* As cenas dos demais capítulos, sem prancha própria. */
    if (getenv("F09_C6_CAPS")) {
      for (int c = 3; c <= 11; c++) {
        novidades20_ir(c);
        aguardarPrevia(win, vidro);
        snprintf(nome, sizeof nome, "v02_cap%02d_%s", c, suf);
        desenharCenaNovidades(win, 24, dir, nome, vidro);
      }
      novidades20_ir(1);
      aguardarPrevia(win, vidro);
      novidades20_ir(2);
      aguardarPrevia(win, vidro);
    }

    if (vidro) {
      /* F3: peekEm slot isolation across Cap 1 <-> Cap 2 and cold Cap 3 */
      novidades20_ir(1);
      desenharCenaNovidades(win, 6, NULL, NULL, vidro);
      novidades20_mini_renders_zerar();
      novidades20_ir_animado(2);
      desenharCenaNovidades(win, 10, NULL, NULL, vidro);
      assert(novidades20_mini_renders() == 0);

      novidades20_ir_animado(3);
      novidades20_mini_renders_zerar();
      desenharCenaNovidades(win, 12, NULL, NULL, vidro);
      novidades20_mini_renders_zerar();
      desenharCenaNovidades(win, 6, NULL, NULL, vidro);
      assert(novidades20_mini_renders() == 0);

      /* Restore V02 Cap 2 before opening V04 over live V02 */
      novidades20_ir(2);
      desenharCenaNovidades(win, 12, NULL, NULL, vidro);
    }

    /* V04 Exit dialog (V04-C1: strictly 2 actions, single clock) */
    assert(novidades20_sair_acoes() == 2);
    int blurAntesV04 = totalBlurCapturas;
    enviarTecla(SDLK_ESCAPE, novidades20_evento);
    assert(novidades20_saindo() == 1);
    snprintf(nome, sizeof nome, "v04_%s", suf);
    desenharCenaNovidades(win, 40, dir, nome, vidro);
    if (vidro) assert(totalBlurCapturas > blurAntesV04);

    /* Close V04 dialog back into guide */
    enviarTecla(SDLK_ESCAPE, novidades20_evento);
    desenharCenaNovidades(win, 30, NULL, NULL, vidro);
    assert(novidades20_saindo() == 0);

    /* B4 Resumo ("No seu aparelho" e plataforma da build) */
    novidades20_ir(12);
    snprintf(nome, sizeof nome, "b4_resumo_%s_%s", plataforma, suf);
    desenharCenaNovidades(win, 20, dir, nome, vidro);

    /* V03 Fim ("Tudo pronto", 3 actions + shortcuts) */
    novidades20_ir(13);
    aguardarPrevia(win, vidro);
    snprintf(nome, sizeof nome, "v03_%s", suf);
    desenharCenaNovidades(win, 36, dir, nome, vidro);

    /* T7a mid-flight V02 -> V03 crossfade capture in Glass (F7) */
    if (vidro) {
      novidades20_ir(2);
      desenharCenaNovidades(win, 12, NULL, NULL, vidro);
      novidades20_ir_animado(13);
      assert(novidades20_tela_tipo(novidades20_tela()) == N20_FIM);
      quadroIni();
      home_atualizar(1.0f / 60.0f, gAg);
      home_desenhar(gAg);
      ilha_relogio_visivel(1);
      ilha_posicionar(1);
      ilha_coberta(novidades20_visivel());
      ilha_desenhar(gAg);
      novidades20_atualizar(0.080f, gAg);
      assert(novidades20_troca_alfa() > 0.72f && novidades20_troca_alfa() < 0.83f);
      novidades20_desenhar(gAg);
      ponteiro_desenhar();
      assert(gfx_modal_blur_passadas <= 2);
      salvarPng(dir, "t7a_v02_to_v03_mid_glass");
      SDL_GL_SwapWindow(win);
      desenharCenaNovidades(win, 12, NULL, NULL, vidro);
    }

    /* Exit guide cleanly and let the 4.5 s saved toast expire before D01 */
    enviarTecla(SDLK_ESCAPE, novidades20_evento);
    desenharCenaNovidades(win, 30, NULL, NULL, vidro);
    enviarTecla(SDLK_RIGHT, novidades20_evento);
    enviarTecla(SDLK_RETURN, novidades20_evento);
    for (int i = 0; i < 310; i++) {
      quadroIni();
      home_atualizar(1.0f / 60.0f, gAg);
      home_desenhar(gAg);
      ilha_relogio_visivel(1);
      ilha_posicionar(0);
      ilha_coberta(novidades20_visivel());
      ilha_desenhar(gAg);
      novidades20_atualizar(1.0f / 60.0f, gAg);
      novidades20_desenhar(gAg);
      ponteiro_desenhar();
      SDL_GL_SwapWindow(win);
    }
    assert(!novidades20_aberto() && !novidades20_visivel());
  }
}

static void capturarDicasD01D04(SDL_Window *win, const char *dir) {
  static const struct {
    int modo;
    const char *nome;
  } CASOS[4] = {
    { DICAS_TV_GTV, "d01_gtv" },
    { DICAS_TV_LG, "d02_lg" },
    { DICAS_TV_SAM, "d03_sam" },
    { DICAS_TOQUE, "d04_touch" },
  };

  popularCatalogo();
  aquecerHome(win, 30);
  dicascontrole_teste_seco(0);
  layout_modo_definir(0);
  layout_tela_definir(W, H);
  gfx_tamanho_alvo(W, H);
  valor[AJ_ANIM] = 0;

  for (int m = 0; m < 4; m++) {
    for (int vidroIdx = 0; vidroIdx < 2; vidroIdx++) {
      int vidro = (vidroIdx == 0);
      definirModoVidro(vidro);
      dicascontrole_teste_modo(CASOS[m].modo);
      dados_apagar(DICASCONTROLE_ARQUIVO);
      dicascontrole_abrir();
      assert(dicascontrole_aberto() == 1 && dicascontrole_pagina() == 0);

      for (int f = 0; f < 195; f++) {
        quadroIni();
        dicascontrole_atualizar(1.0f / 60.0f, gAg);
        spainel_atualizar(1.0f / 60.0f, gAg);
        spot_atualizar(1.0f / 60.0f, gAg);
        ctx_atualizar(1.0f / 60.0f, gAg);
        menu_atualizar(1.0f / 60.0f, gAg);
        central_atualizar(1.0f / 60.0f, gAg);

        home_atualizar(1.0f / 60.0f, gAg);
        if (f > 40 && f < 150) continue;   /* so o tempo anda: o desenho em software e lento */
        home_desenhar(gAg);
        if (spainel_visivel()) spainel_desenhar(gAg);
        if (ctx_aberto()) ctx_desenhar(gAg);
        if (menu_visivel()) menu_desenhar(gAg);
        ilha_relogio_visivel(1);
        ilha_posicionar(1);
        ilha_desenhar(gAg);
        spot_desenhar(gAg, 0);
        dicascontrole_desenhar(gAg);
        ponteiro_desenhar();
        assert(gfx_modal_blur_passadas <= 2);
        if (!vidro) assert(gfx_modal_blur_capturas == 0 && gfx_modal_blur_passadas == 0);
        if (f == 194) {
          /* Na TV a dica desenha a prévia; só o toque abre Salvos de verdade. */
          if (CASOS[m].modo == DICAS_TOQUE) assert(spainel_visivel() && spainel_aba_atual() == 0);
          else assert(!spainel_visivel());
          char nome[96];
          snprintf(nome, sizeof nome, "%s_%s", CASOS[m].nome, vidro ? "glass" : "solido");
          salvarPng(dir, nome);
        }
        SDL_GL_SwapWindow(win);
      }

      /* As outras três dicas da TV, com a prévia já aberta. */
      for (int p = 1; p < 4 && CASOS[m].modo != DICAS_TOQUE; p++) {
        enviarTecla(SDLK_DOWN, dicascontrole_evento);
        for (int f = 0; f < 200; f++) {
          quadroIni();
          dicascontrole_atualizar(1.0f / 60.0f, gAg);
          if (f > 12 && f < 160) continue;
          home_desenhar(gAg);
          dicascontrole_desenhar(gAg);
          assert(gfx_modal_blur_passadas <= 2);
          if (f == 199) {
            char nome[96];
            snprintf(nome, sizeof nome, "%s_dica%d_%s", CASOS[m].nome, p + 1, vidro ? "glass" : "solido");
            salvarPng(dir, nome);
          }
          SDL_GL_SwapWindow(win);
        }
      }

      enviarTecla(SDLK_ESCAPE, dicascontrole_evento);
      for (int f = 0; f < 45; f++) {
        quadroIni();
        dicascontrole_atualizar(1.0f / 60.0f, gAg);
        spainel_atualizar(1.0f / 60.0f, gAg);
        spot_atualizar(1.0f / 60.0f, gAg);
        ctx_atualizar(1.0f / 60.0f, gAg);
        menu_atualizar(1.0f / 60.0f, gAg);
        central_atualizar(1.0f / 60.0f, gAg);
        home_atualizar(1.0f / 60.0f, gAg);
        home_desenhar(gAg);
        dicascontrole_desenhar(gAg);
        ponteiro_desenhar();
        SDL_GL_SwapWindow(win);
      }
      assert(!dicascontrole_aberto() && !dicascontrole_visivel());
      assert(!spainel_visivel() && !spot_visivel() && !ctx_aberto() && !menu_aberto());
    }
  }
  dicascontrole_teste_modo(-1);
}

int main(void) {
  char dir[1024];
  const char *outDir = getenv("F09_C6_STAGE");
  snprintf(dir, sizeof dir, "%s/f09-c6-render-XXXXXX", nvt_dir());
  assert(mkdtemp(dir) != NULL);
  setenv("NUVIO_DADOS", dir, 1);
  dados_iniciar(dir);
  dados_gravar("perfis.txt", "1\t1\t1\t0\t\tAna\t\tdeploy/app/art/03.jpg\n");
  dados_gravar("perfil.txt", "1\n");
  perfis_carregar_ativo();

  assert(SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER) == 0);
  IMG_Init(IMG_INIT_PNG | IMG_INIT_JPG);
#ifdef __APPLE__
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 1);
#else
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_ES);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 0);
#endif
  SDL_GL_SetAttribute(SDL_GL_RED_SIZE, 8);
  SDL_GL_SetAttribute(SDL_GL_GREEN_SIZE, 8);
  SDL_GL_SetAttribute(SDL_GL_BLUE_SIZE, 8);
  SDL_GL_SetAttribute(SDL_GL_ALPHA_SIZE, 8);

  SDL_Window *win = SDL_CreateWindow("f09_c6_render", 0, 0, W, H,
                                     SDL_WINDOW_OPENGL | SDL_WINDOW_SHOWN);
  assert(win && SDL_GL_CreateContext(win));
  SDL_GL_SetSwapInterval(0);
  glViewport(0, 0, W, H);
  gfx_tamanho_alvo(W, H);
  layout_tela_definir(W, H);
  assert(gfx_iniciar() && txt_iniciar("deploy/app", 1));
  tex_iniciar(128);
  ponteiro_iniciar();
  gfx_icones_dir("deploy/app/art");
  ajustes_recursos("deploy/app/art");
  snprintf(dirAjustes, sizeof dirAjustes, "%s", dir);
  ajustes_iniciar();
  menu_iniciar();
  novidades20_dir("deploy/app/art");
  logoapp_iniciar("deploy/app/art");
  gpun_definir_nivel(0);

  valor[AJ_VIDRO_FOSCO] = 1;
  valor[AJ_VIDRO_QUALIDADE] = 2;
  /* Pmu0Q e WpLqh usam PT e o acento rosa. Confira também EN e ES. */
  const char *ref = getenv("F09_C6_IDIOMA");
  int idioma = IDIOMA_PT;
  if (ref && !strcmp(ref, "en")) idioma = IDIOMA_EN;
  else if (ref && !strcmp(ref, "es")) idioma = IDIOMA_ES;
  else assert(!ref || !strcmp(ref, "pt"));
  valor[AJ_TEMA] = AJ_TEMA_RESERVA;
  valor[AJ_ANIM] = 0;
  valor[AJ_IDIOMA] = idioma + 1;
  assert(ajustes_idioma() == idioma);

  home_iniciar("deploy/app/art");
  if (cat_n() == 0) popularCatalogo();
  aquecerHome(win, 30);

  if (!getenv("F09_C6_SO_DICAS")) capturarGuiaV01V04(win, outDir);   /* rodada curta so das dicas */
  capturarDicasD01D04(win, outDir);

  printf("f09_c6_render: tudo ok\n");
  return 0;
}
