// Bancada do #637: o controle Negrito da folha de legendas do player sobre a
// legenda arabe embutida, pelo caminho real (player.c + faixas.c + mkvass ->
// legenda -> plainass -> assrender), compilando o app inteiro. Fora da suite
// (*_shot.sh): precisa de janela GL e de olho humano.
//
//   bash tests/arabe_negrito_player_shot.sh /tmp/nv-arabe-negrito /tmp/nv637/test2.mkv
//
// O video em si nao decodifica no Mac (video.c e coto fora da TV); quem toca
// e o video_simular — o mecanismo de bancada do proprio video.c — e a coleta
// da legenda e REAL: o mkvass le o MKV indicado por Range, como na TV.
#include "catalogo.h"
#include "nvtmp.h"
#include "player.h"
#include "ajustes.h"
#include "faixas.h"
#include "gfx.h"
#include "text.h"
#include "tex_cache.h"
#include "episodios.h"
#include "streams.h"
#include "mkvass.h"
#include "video.h"
#include "legenda.h"
#include "assrender.h"
#include <SDL2/SDL.h>
#include <SDL2/SDL_image.h>
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int LW = 1920, LH = 1080;
static GLuint fbo, fboTex;
static Uint32 relogio = 100000;

static void salvar(const char *nome) {
  SDL_Surface *s = SDL_CreateRGBSurface(0, LW, LH, 24, 0xff, 0xff00, 0xff0000, 0);
  int y; unsigned char *p, *t;
  glFinish(); glBindFramebuffer(GL_FRAMEBUFFER, fbo); glPixelStorei(GL_PACK_ALIGNMENT, 1);
  glReadPixels(0, 0, LW, LH, GL_RGB, GL_UNSIGNED_BYTE, s->pixels);
  p = s->pixels; t = malloc((size_t)s->pitch);
  for (y = 0; y < LH / 2; y++) {
    memcpy(t, p + y * s->pitch, (size_t)s->pitch);
    memcpy(p + y * s->pitch, p + (LH - 1 - y) * s->pitch, (size_t)s->pitch);
    memcpy(p + (LH - 1 - y) * s->pitch, t, (size_t)s->pitch);
  }
  free(t);
  assert(SDL_SaveBMP(s, nome) == 0);
  SDL_FreeSurface(s);
  printf("captura: %s\n", nome);
}

static void quadros(int n) {
  int i;
  for (i = 0; i < n; i++) {
    relogio += 16;
    SDL_PumpEvents(); txt_novo_quadro(); tex_novo_quadro(); tex_bombear(6);
    player_atualizar(1.f / 60, relogio);
    episodios_atualizar(1.f / 60);
    stream_folha_atualizar(1.f / 60, relogio); faixas_atualizar(1.f / 60, relogio);
    glBindFramebuffer(GL_FRAMEBUFFER, fbo); glViewport(0, 0, LW, LH);
    glClearColor(.62f, .66f, .74f, 1); glClear(GL_COLOR_BUFFER_BIT);
    player_desenhar(relogio);
    faixas_desenhar(relogio);
    SDL_Delay(1);
  }
}

static void tecla(SDL_Keycode k) {
  SDL_Event ev; memset(&ev, 0, sizeof ev);
  ev.type = SDL_KEYDOWN; ev.key.keysym.sym = k;
  if (faixas_aberta()) faixas_evento(&ev); else player_evento(&ev);
  ev.type = SDL_KEYUP;
  if (faixas_aberta()) faixas_evento(&ev); else player_evento(&ev);
}

int main(int argc, char **argv) {
  const char *saida = argc > 1 ? argv[1] : nvt("/nv-arabe-negrito");
  const char *mkv = argc > 2 ? argv[2] : "/tmp/nv637/test2.mkv";
  char nome[640], url[640];
  if (!strncmp(mkv, "http", 4)) snprintf(url, sizeof url, "%s", mkv); else snprintf(url, sizeof url, "file://%s", mkv);
  SDL_SetHint("SDL_MAC_BACKGROUND_APP", "1");
  assert(SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER) == 0);
  IMG_Init(IMG_INIT_PNG | IMG_INIT_JPG);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2); SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 1);
  SDL_Window *w = SDL_CreateWindow("arabe-negrito", 0, 0, 64, 64, SDL_WINDOW_OPENGL | SDL_WINDOW_HIDDEN); assert(w);
  SDL_GLContext gl = SDL_GL_CreateContext(w); assert(gl); SDL_GL_SetSwapInterval(0);
  glGenTextures(1, &fboTex); glBindTexture(GL_TEXTURE_2D, fboTex);
  glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, LW, LH, 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL);
  glGenFramebuffers(1, &fbo); glBindFramebuffer(GL_FRAMEBUFFER, fbo);
  glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, fboTex, 0);
  assert(glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE);
  glViewport(0, 0, LW, LH); gfx_tamanho_alvo(LW, LH); assert(gfx_iniciar());
  assert(txt_iniciar("deploy/app", 1)); tex_iniciar(64);
  gfx_icones_dir("deploy/app/art");
  { char caminho[700]; FILE *f;
    snprintf(caminho, sizeof caminho, "%s/ajustes.txt", getenv("NUVIO_DADOS"));
    f = fopen(caminho, "w"); assert(f);
    fprintf(f, "idioma 1\nselected_theme 2\n");
    fclose(f);
    ajustes_dir(getenv("NUVIO_DADOS")); }
  ajustes_iniciar();
  assrender_fios_ambiente();

  // Video "de verdade" pelo coto de bancada do proprio video.c: pronto,
  // tocando, 10 min, com as duas faixas de legenda do MKV de teste.
  { VideoSimulacao s; memset(&s, 0, sizeof s);
    s.aceita = 1; s.tocando = 1; s.pronto = 1;
    s.pos = 5.0; s.duracao = 600.0; s.bufferFim = 600.0;
    s.largura = 1280; s.altura = 720; s.buscaMove = 1;
    s.nLeg = 2; s.legAtual = -1;
    snprintf(s.leg[0].rotulo, sizeof s.leg[0].rotulo, "Arabic");
    snprintf(s.leg[0].idioma, sizeof s.leg[0].idioma, "ara");
    snprintf(s.leg[0].codec, sizeof s.leg[0].codec, "S_TEXT/UTF8");
    s.leg[0].numero = 1; s.leg[0].ordinalMkv = 0;
    snprintf(s.leg[1].rotulo, sizeof s.leg[1].rotulo, "English");
    snprintf(s.leg[1].idioma, sizeof s.leg[1].idioma, "eng");
    snprintf(s.leg[1].codec, sizeof s.leg[1].codec, "S_TEXT/UTF8");
    s.leg[1].numero = 2; s.leg[1].ordinalMkv = 1;
    video_simular(&s); }

  { CatItem c; memset(&c, 0, sizeof c);
    snprintf(c.tipo, sizeof c.tipo, "movie");
    snprintf(c.titulo, sizeof c.titulo, "A Noite dos Espelhos");
    snprintf(c.backdrop, sizeof c.backdrop, "deploy/app/art/19.jpg");
    snprintf(c.meta, sizeof c.meta, "2024 · 2h 07min · Suspense · Drama");
    snprintf(c.sinopse, sizeof c.sinopse, "Sinopse de enchimento para a bancada do negrito arabe.");
    cat_definir(&c, 1); }
  player_abrir(0, url);
  quadros(30);
  printf("[shot] aberto=%d comVideo=%d pronto=%d\n", player_aberto(), player_com_video(), video_pronto());
  fflush(stdout);

  // A coleta REAL da faixa arabe (ordinal 0 no MKV): mkvass le o arquivo por
  // Range e alimenta legenda.c -> plainass -> assrender, como na TV.
  mkvass_video_aberto(1);
  mkvass_iniciar_ordinal(url, 0);
  int i, col = 0, tot = 0; long ped = 0, byt = 0;
  for (i = 0; i < 600; i++) {
    quadros(1);
    relogio += 50;
    mkvass_estatisticas(&ped, &byt, &col, &tot);
    if (i % 50 == 0 || col)
      printf("[shot] coleta i=%d colhidos=%d/%d pedidos=%ld bytes=%ld estado=%d\n", i, col, tot, ped, byt, mkvass_estado()), fflush(stdout);
    if (col > 0) break;
    SDL_Delay(30);
  }
  quadros(60);
  printf("[shot] assrender ativo=%d texto_simples=%d peso_modo=%d\n",
         assrender_ativo(), assrender_texto_simples(), assrender_peso_modo());
  fflush(stdout);
  snprintf(nome, sizeof nome, "%s-arabe-normal.bmp", saida); salvar(nome);

  // O controle de verdade: a folha de legendas do player (a mesma do OK em
  // "Legendas e audio"), aba Estilo, grade ate a linha Negrito (indice 8:
  // 5 colunas — 3 a direita e 1 para baixo) e OK nela.
  faixas_abrir_em(1);
  faixas_aba_estilo(1);
  quadros(40);
  snprintf(nome, sizeof nome, "%s-folha-estilo.bmp", saida); salvar(nome);
  { int t;
    for (t = 0; t < 3; t++) { tecla(SDLK_RIGHT); quadros(4); }
    tecla(SDLK_DOWN); quadros(4);
    snprintf(nome, sizeof nome, "%s-folha-negrito-foco.bmp", saida); salvar(nome);
    tecla(SDLK_RETURN); quadros(30);
  }
  printf("[shot] negrito depois do OK: %d\n", player_leg_estilo()->negrito);
  fflush(stdout);
  { SDL_Event ev; memset(&ev, 0, sizeof ev);
    ev.type = SDL_KEYDOWN; ev.key.keysym.sym = SDLK_ESCAPE; faixas_evento(&ev);
    ev.type = SDL_KEYUP; faixas_evento(&ev); }
  quadros(40);
  snprintf(nome, sizeof nome, "%s-arabe-negrito.bmp", saida); salvar(nome);

  // Controle em ingles: mesma faixa de estilo, mesma coleta, trilha 1 do MKV.
  mkvass_parar();
  legenda_desligar();
  mkvass_iniciar_ordinal(url, 1);
  { int col2 = 0, tot2 = 0; long p2 = 0, b2 = 0;
    for (i = 0; i < 600; i++) {
      quadros(1); relogio += 50;
      mkvass_estatisticas(&p2, &b2, &col2, &tot2);
      if (col2 > 0) break;
      SDL_Delay(30);
    }
    printf("[shot] coleta ingles colhidos=%d estado=%d\n", col2, mkvass_estado()); fflush(stdout); }
  quadros(60);
  snprintf(nome, sizeof nome, "%s-ingles-negrito.bmp", saida); salvar(nome);   // negrito ainda ligado
  // Desliga pela mesma folha e captura o normal.
  faixas_abrir_em(1);
  faixas_aba_estilo(1);
  quadros(20);
  { int t;
    for (t = 0; t < 6; t++) { tecla(SDLK_UP); quadros(2); }
    for (t = 0; t < 6; t++) { tecla(SDLK_LEFT); quadros(2); }
    // esquerda da primeira coluna devolve o foco a lista; volta a aba Estilo.
    faixas_aba_estilo(1);
    for (t = 0; t < 3; t++) { tecla(SDLK_RIGHT); quadros(4); }
    tecla(SDLK_DOWN); quadros(4);
    tecla(SDLK_RETURN); quadros(30);
  }
  printf("[shot] negrito depois do 2o OK: %d\n", player_leg_estilo()->negrito);
  fflush(stdout);
  { SDL_Event ev; memset(&ev, 0, sizeof ev);
    ev.type = SDL_KEYDOWN; ev.key.keysym.sym = SDLK_ESCAPE; faixas_evento(&ev);
    ev.type = SDL_KEYUP; faixas_evento(&ev); }
  quadros(40);
  snprintf(nome, sizeof nome, "%s-ingles-normal.bmp", saida); salvar(nome);

  // E o arabe desligado de novo, fecha o par na mesma sessao.
  mkvass_parar();
  legenda_desligar();
  mkvass_iniciar_ordinal(url, 0);
  { int col3 = 0, tot3 = 0; long p3 = 0, b3 = 0;
    for (i = 0; i < 600; i++) {
      quadros(1); relogio += 50;
      mkvass_estatisticas(&p3, &b3, &col3, &tot3);
      if (col3 > 0) break;
      SDL_Delay(30);
    } }
  quadros(60);
  snprintf(nome, sizeof nome, "%s-arabe-normal2.bmp", saida); salvar(nome);
  puts("arabe_negrito_player_shot: fim");
  return 0;
}
