// Prova visual de laboratorio: 11 telas fixas, sem conta, rede nem controle.
// preparar.py copia este arquivo para src/ no lugar de main.c e home.c.
// No Android cada tela fica parada para o screencap de coleta8.py. No Mac cada
// tela vira um PNG na pasta do primeiro argumento.
#undef NDEBUG
#include "home.c"
#include "acetinado.h"
#include "addons.h"
#include "ajustes.h"
#include "artehero.h"
#include "calibra.h"
#include "catalogo.h"
#include "dados.h"
#include "gfx.h"
#include "posterprov.h"
#include "tex_cache.h"
#include "text.h"
#include <SDL2/SDL.h>
#include <SDL2/SDL_image.h>
#include <assert.h>
#include <sys/stat.h>
#include <unistd.h>
#ifdef NV_ANDROID
#include "android.h"
#include <android/log.h>
#define linha(...) __android_log_print(ANDROID_LOG_INFO, "NuvioCena", __VA_ARGS__)
#define PARADA_MS 5000
#else
#define linha(...) do { printf(__VA_ARGS__); puts(""); fflush(stdout); } while (0)
#define PARADA_MS 0
#endif

extern int prova_ajuste_focar(const char *rotulo);   // preparar.py

enum { NA = 40, NF = 5 };
static const char *const NOMES[] = {
  "O Diabo Veste Vermelho", "A Ilha do Farol", "Mata Fechada", "Sofá no Deserto", "Preto e Branco",
  "Ensaio Seis", "Noite de Verão", "O Último Trem", "Cidade Cinza", "Rio Acima", "Sal e Luz",
  "A Casa do Lago", "Vento Norte", "Fronteira", "Depois da Chuva", "Cartas de Inverno",
};
static const struct { const char *chave, *titulo, *tipo; int n; } FILS[NF] = {
  { "continue_watching", "Continuar assistindo", "movie", 6 },
  { "pop_movie", "Popular - Filme", "movie", 10 },
  { "trend_series", "Em alta - Série", "series", 10 },
  { "top10_hoje", "Top 10 · Filmes hoje", "movie", 10 },
  { "drama_movie", "Drama - Filme", "movie", 10 },
};
static SDL_Window *janela;
static int largura = 1920, altura = 1080, naAjustes, cena;
static const char *pasta, *saida;

static void interromper(const char *porque) {
  linha("[cena] interrompida");
  linha("[cena] motivo=%s", porque);
  exit(3);
}
static void escutar(void) {
  SDL_Event e;
  while (SDL_PollEvent(&e)) {
    if (e.type == SDL_KEYDOWN) interromper("tecla");
    if (e.type == SDL_QUIT) interromper("saida");
    if (e.type == SDL_APP_WILLENTERBACKGROUND) interromper("segundo-plano");
  }
}
static void quadro(void) {
  const float dt = 1.0f / 60.0f;
  const Uint32 agora = SDL_GetTicks();
  escutar();
  tex_bombear(8);
  anim_dt_quadro = dt;
  ++anim_quadro_id;
  anim_politica_reduzida = ajustes_animacoes_reduzidas();
  if (naAjustes) ajustes_atualizar(dt, agora);
  else home_atualizar(dt, agora);
  corviva_quadro(dt, ajustes_cor_viva(), ajustes_cor_logo(), ajustes_animacoes_reduzidas());
  txt_novo_quadro();
  txt_brilho(ajustes_texto_brilho_k(ajustes_texto_brilho()));
  tex_novo_quadro();
  gfx_novo_quadro();
  gfx_ambiente_preparar();
  glClearColor(NV_COR_FUNDO_R, NV_COR_FUNDO_G, NV_COR_FUNDO_B, 1.0f);
  glClear(GL_COLOR_BUFFER_BIT);
  if (naAjustes) ajustes_desenhar(agora);
  else {
    gfx_ambiente(1.0f);
    home_desenhar(agora);
    if (calibra_aberta()) calibra_desenhar();
  }
}
static void mostrar(void) {
  SDL_GL_SwapWindow(janela);
#ifdef NV_ANDROID
  android_quadro();
#endif
}
static void quadros(int n) { while (n-- > 0) { quadro(); mostrar(); SDL_Delay(4); } }

static void gravar(const char *nome) {
  if (!saida) return;
  char cam[900];
  unsigned char *px = malloc((size_t)largura * altura * 4);
  SDL_Surface *s = SDL_CreateRGBSurfaceWithFormat(0, largura, altura, 32, SDL_PIXELFORMAT_RGBA32);
  assert(px && s);
  glReadPixels(0, 0, largura, altura, GL_RGBA, GL_UNSIGNED_BYTE, px);
  for (int i = 3; i < largura * altura * 4; i += 4) px[i] = 255;
  for (int y = 0; y < altura; y++)
    memcpy((char *)s->pixels + y * s->pitch, px + (size_t)(altura - 1 - y) * largura * 4, (size_t)largura * 4);
  snprintf(cam, sizeof cam, "%s/%02d-%s.png", saida, cena, nome);
  assert(!IMG_SavePNG(s, cam));
  SDL_FreeSurface(s);
  free(px);
}
// Assenta, anuncia, segura a tela viva para a captura e anuncia a saida.
static void tela(const char *nome) {
  quadros(110);
  quadro();
  gravar(nome);
  linha("[fid] pronto %d cena=%s foco=%s luzB=%d rects=%d gl=%d fim", cena, nome,
        naAjustes ? "ajustes" : home_rastro_foco(), luzB(layoutHome()), gfx_n_rect, (int)glGetError());
  mostrar();
  const Uint32 ini = SDL_GetTicks();
  int n = 0;
  while (SDL_GetTicks() - ini < PARADA_MS) { quadros(1); n++; }
  linha("[fid] saiu %d", cena);
  linha("[fid] parada %d quadros=%d ms=%u", cena, n, SDL_GetTicks() - ini);
  cena++;
}
static void tecla(SDL_Keycode k) {
  SDL_Event e = { 0 };
  e.key.keysym.sym = k;
  for (int i = 0; i < 2; i++) {
    e.type = i ? SDL_KEYUP : SDL_KEYDOWN;
    if (naAjustes) ajustes_evento(&e);
    else if (calibra_aberta()) calibra_evento(&e);
    else home_evento(&e);
  }
}
// Pelo mesmo arquivo que a TV le.
static void ajustar(int vidro, int fundo) {
  char cam[700];
  snprintf(cam, sizeof cam, "%s/ajustes.txt", pasta);
  FILE *f = fopen(cam, "w");
  assert(f);
  fprintf(f, "idioma 0\nidiomaAutoLocal 0\ntrailerHero 1\nhomeLayoutLocal %d\nvidroLocal %d\n"
             "modernLandscapePostersEnabled 1\nselected_theme 12\nheroSectionEnabled 0\nheroFundoLocal 1\n"
             "heroDifferentFromCard 1\nfundoDinamicaLocal %d\ncorDaLogoLocal 1\nperformanceAutoVersaoLocal 1\n"
             "relogioTelaLocal 1\nluzFundoLocal 2\ntextoBrilhoLocal 1\n",
          HOME_LAYOUT_DINAMICA, vidro ? 0 : 1, fundo);
  assert(!fclose(f));
  ajustes_dir(pasta);
  ajustes_definir_vidro(vidro);
  assert(ajustes_vidro() == vidro && ajustes_home_layout() == HOME_LAYOUT_DINAMICA);
  gfx_escala_txt_definir(ajustes_escala_texto());
  artehero_fundo_addon(ajustes_fundo_addon());
  posterprov_preferir_addon(ajustes_poster_addon());
}
static void catalogo(const char *arte) {
  static CatItem itens[64];
  static CatFileira fils[NF];
  AddonRemoto addon = { .nome = "Fixture", .url = "http://127.0.0.1:1/manifest.json", .ativo = 1 };
  int ini = 0;
  assert(addons_definir_lista(&addon, 1));
  for (int k = 0; k < NF; k++) {
    CatFileira *f = &fils[k];
    snprintf(f->chave, sizeof f->chave, "%s", FILS[k].chave);
    snprintf(f->titulo, sizeof f->titulo, "%s", FILS[k].titulo);
    snprintf(f->tipo, sizeof f->tipo, "%s", FILS[k].tipo);
    if (k) {
      snprintf(f->base, sizeof f->base, "https://addon.invalid/x");
      snprintf(f->catId, sizeof f->catId, "%s", FILS[k].chave);
    }
    f->ini = ini;
    f->n = FILS[k].n;
    for (int i = 0; i < f->n; i++) {
      CatItem *c = &itens[ini + i];
      const int a = (ini + i) % NA;
      snprintf(c->imdb, sizeof c->imdb, "tt90%05d", ini + i);
      snprintf(c->tipo, sizeof c->tipo, "%s", FILS[k].tipo);
      snprintf(c->titulo, sizeof c->titulo, "%s", NOMES[(ini + i) % (int)(sizeof NOMES / sizeof *NOMES)]);
      snprintf(c->genero, sizeof c->genero, "%s · Drama", k == 2 ? "Série" : "Filme");
      snprintf(c->meta, sizeof c->meta, "%d · 2 h 04 min", 2018 + (ini + i) % 8);
      snprintf(c->classificacao, sizeof c->classificacao, "%s", i % 3 ? "14" : "16");
      snprintf(c->sinopse, sizeof c->sinopse, "Sinopse de enchimento, comprida o bastante para ocupar as linhas "
               "que o destaque reserva para ela, como num título de verdade.");
      snprintf(c->backdrop, sizeof c->backdrop, "%s/%02d.jpg", arte, a);
      snprintf(c->backdropCatalogo, sizeof c->backdropCatalogo, "%s", c->backdrop);
      snprintf(c->poster, sizeof c->poster, "%s/poster/%02d.jpg", arte, a);
      c->nota = 68 + (ini + i) % 25;
      if (!k) { c->progresso = 20 + i * 12; c->restanteMin = 90 - i * 10; }
    }
    ini += f->n;
  }
  assert(ini <= 64);
  cat_definir_tudo(itens, ini, fils, NF);
}
static void abrirAjuste(const char *rotulo, int passos) {
  naAjustes = 1;
  assert(prova_ajuste_focar(rotulo));
  quadros(60);
  tecla(SDLK_RETURN);
  quadros(60);
  while (passos-- > 0) { tecla(SDLK_DOWN); quadros(20); }
}

int main(int argc, char **argv) {
  const char *arte = "deploy/app/art", *app = "deploy/app";
  char bloqueio[700], cam[700];
#ifdef NV_ANDROID
  static char recursos[768], dados[768];
  (void)argc; (void)argv;
  android_iniciar();
  arte = getenv("NUVIO_ARTE");
  const char *raiz = getenv("NUVIO_CACHE_ROOT");
  assert(arte && raiz && strstr(raiz, "space.nuvio.nativelegacy.provasdl/"));
  snprintf(recursos, sizeof recursos, "%s/..", arte);
  snprintf(dados, sizeof dados, "%s/prova-fidelidade", raiz);
  app = recursos;
  mkdir(dados, 0700);
  setenv("NUVIO_DADOS", dados, 1);
#else
  assert(argc == 2);
  saida = argv[1];
#endif
  dados_iniciar(arte);
  pasta = dados_dir();
  assert(pasta && strstr(pasta, "prova-fidelidade"));
  // Uma rodada anterior pode ter parado no meio da cena da falha.
  snprintf(bloqueio, sizeof bloqueio, "%s/%s.tmp", pasta, DADOS_CALIBRACAO);
  snprintf(cam, sizeof cam, "%s/%s", pasta, DADOS_CALIBRACAO);
  rmdir(bloqueio);
  remove(cam);

  assert(!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER));
  IMG_Init(IMG_INIT_PNG | IMG_INIT_JPG);
  Uint32 modo = SDL_WINDOW_OPENGL;
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
#ifdef NV_ANDROID
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_ES);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 0);
  modo |= SDL_WINDOW_FULLSCREEN | SDL_WINDOW_SHOWN;
#else
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 1);
  modo |= SDL_WINDOW_HIDDEN;
#endif
  SDL_GL_SetAttribute(SDL_GL_RED_SIZE, 8);
  SDL_GL_SetAttribute(SDL_GL_GREEN_SIZE, 8);
  SDL_GL_SetAttribute(SDL_GL_BLUE_SIZE, 8);
  SDL_GL_SetAttribute(SDL_GL_ALPHA_SIZE, 8);
  janela = SDL_CreateWindow("Nuvio prova", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, largura, altura, modo);
  assert(janela);
  SDL_GLContext gl = SDL_GL_CreateContext(janela);
  assert(gl);
  SDL_GL_SetSwapInterval(saida ? 0 : 1);
  SDL_GL_GetDrawableSize(janela, &largura, &altura);
  layout_tela_definir(largura, altura);
  layout_modo_definir(0);
  assert(layout_tv_ativo());
  linha("[cena] superficie=%dx%d gpu=%s", largura, altura, (const char *)glGetString(GL_RENDERER));
  glViewport(0, 0, largura, altura);
  gfx_tamanho_alvo(largura, altura);
  assert(gfx_iniciar());
  assert(txt_iniciar(app, largura / 1920.0f));
  tex_iniciar(192);
  gfx_borrao_iniciar(480, 270);
  artehero_definir_falhou(tex_falhou);
  snprintf(cam, sizeof cam, "%s/cache", pasta);
  tex_cache_dir(cam);
  gfx_icones_dir(arte);
  ajustar(0, 2);
  assert(home_iniciar(arte));
  catalogo(arte);

  // 0 a 4: Home Dinamica. Botao focado, fileira focada e retorno ao botao.
  for (int vidro = 0; vidro < 2; vidro++) {
    ajustar(vidro, 2);
    for (int i = 0; i < 8; i++) tecla(SDLK_UP);
    quadros(60);
    assert(focoHero && luzB(layoutHome()));
    tela(vidro ? "home-vidro-botao" : "home-botao");
    tecla(SDLK_DOWN);
    quadros(30);
    assert(!focoHero);
    tela(vidro ? "home-vidro-fileira" : "home-fileira");
  }
  tecla(SDLK_UP);
  quadros(30);
  assert(focoHero);
  tela("home-vidro-retorno");

  // 5 a 8: calibracao, da primeira pergunta a falha ao salvar.
  ajustar(1, 4);
  quadros(60);
  calibra_abrir();
  tela("calibra-luz");
  tecla(SDLK_LEFT);
  tecla(SDLK_RETURN);
  tela("calibra-texto");
  tecla(SDLK_RIGHT);
  tecla(SDLK_RETURN);
  tela("calibra-resultado");
  assert(!mkdir(bloqueio, 0700));
  tecla(SDLK_RETURN);
  assert(calibra_aberta() && ajustes_luz_fundo() == 2 && ajustes_texto_brilho() == 1);
  tela("calibra-falha");
  assert(!rmdir(bloqueio));
  tecla(SDLK_RETURN);
  assert(!calibra_aberta() && ajustes_luz_fundo() == 1 && ajustes_texto_brilho() == 2);

  // 9 e 10: previas de Ajustes corrigidas neste ramo.
  ajustes_iniciar();
  abrirAjuste("Forma dos cartões", 2);
  tela("ajustes-forma");
  tecla(SDLK_ESCAPE);
  quadros(40);
  abrirAjuste("Estilo de página", 1);
  tela("ajustes-pagina");
  assert(cena == 11);
  linha("[cena] fim");
  tex_encerrar();
  txt_encerrar();
  SDL_GL_DeleteContext(gl);
  SDL_DestroyWindow(janela);
  SDL_Quit();
  return 0;
}
