// #1083 (S7): o "a seguir" de Continuar assistindo que AINDA NAO FOI AO AR diz
// quando estreia tambem na Home M6 de TV, no selo do cartao e na linha do
// destaque, com a mesma decisao do card classico (continuar_estreia).
//
// Home real (home.c + homem6.c + continuar.c, todas as fontes linkadas), FBO
// GLES2 1920x1080, pt, sem rede e sem credenciais. Fixture: Andor e Ruptura
// "a seguir" com estreia daqui a 5 e 12 dias; The Bear "a seguir" ja exibido
// (estreia ha 3 dias); um filme pausado com tempo restante.
//   1. M6 real (m6_ativo de verdade, Moderna): cartoes de Andor e Ruptura com
//      "Estreia <data>", destaque de Andor com "ESTREIA <DATA>"; The Bear sem
//      estreia; o filme segue com "Restantes".
//   2. Card classico (m6_ativo forcado a 0, o mesmo caminho do par 10):
//      "Estreia <data>" em Andor/Ruptura e "A seguir" no The Bear.
// Os textos sao os que a Home PEDE ao text.c/badges.c (--wrap so registra e
// repassa). Com um diretorio em argv[1], grava os PNG 1920x1080 das cenas.
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <SDL2/SDL.h>
#include <SDL2/SDL_image.h>
#include "gl_compat.h"
#include "addons.h"
#include "ajustes.h"
#include "artehero.h"
#include "badges.h"
#include "catalogo.h"
#include "corviva.h"
#include "cwordem.h"
#include "dados.h"
#include "gfx.h"
#include "home.h"
#include "homem6.h"
#include "idioma.h"
#include "idiomacod.h"
#include "ilha.h"
#include "layout.h"
#include "menu.h"
#include "nv_tokens.h"
#include "posterprov.h"
#include "tex_cache.h"
#include "text.h"

#define W 1920
#define H 1080
#define DIA_MS 86400000LL

// --- registro dos textos pedidos -------------------------------------------
#define REG_MAX 4096
static char reg[REG_MAX][96];
static int regTipo[REG_MAX], nReg;
enum { R_CORTA = 1, R_TRACK = 2, R_BADGE = 3 };
static void registrar(int tipo, const char *s) {
  if (!s || !s[0] || nReg >= REG_MAX) return;
  snprintf(reg[nReg], sizeof reg[nReg], "%s", s);
  regTipo[nReg++] = tipo;
}
static int registrou(int tipo, const char *s) {
  for (int i = 0; i < nReg; i++) if (regTipo[i] == tipo && !strcmp(reg[i], s)) return 1;
  return 0;
}
static int registrouPrefixo(int tipo, const char *p) {
  for (int i = 0; i < nReg; i++) if (regTipo[i] == tipo && !strncmp(reg[i], p, strlen(p))) return 1;
  return 0;
}
static void listar(const char *fase) {
  printf("[%s] textos pedidos (tipo 1=corta 2=tracking 3=badge):\n", fase);
  for (int i = 0; i < nReg; i++) printf("  %d \"%s\"\n", regTipo[i], reg[i]);
}

TxtLinha __real_txt_linha_corta(TxtEstilo e, const char *s, int r, int g, int b, int a, float maxW);
TxtLinha __wrap_txt_linha_corta(TxtEstilo e, const char *s, int r, int g, int b, int a, float maxW) {
  registrar(R_CORTA, s);
  return __real_txt_linha_corta(e, s, r, g, b, a, maxW);
}
float __real_txt_tracking(TxtEstilo e, const char *s, int r, int g, int b, float x, float y, float al, float t);
float __wrap_txt_tracking(TxtEstilo e, const char *s, int r, int g, int b, float x, float y, float al, float t) {
  registrar(R_TRACK, s);
  return __real_txt_tracking(e, s, r, g, b, x, y, al, t);
}
float __real_badge_desenhar(float x, float y, const char *texto, BadgeEstilo estilo, float a);
float __wrap_badge_desenhar(float x, float y, const char *texto, BadgeEstilo estilo, float a) {
  registrar(R_BADGE, texto);
  return __real_badge_desenhar(x, y, texto, estilo, a);
}
static int forcarClassico;
int __real_m6_ativo(void);
int __wrap_m6_ativo(void) { return forcarClassico ? 0 : __real_m6_ativo(); }

// --- fixture ----------------------------------------------------------------
static const char *const ANDOR = "tt9253284", *const RUPTURA = "tt11280740",
                         *const URSO = "tt14452776", *const PULP = "tt0110912";

static void item(CatItem *it, const char *imdb, const char *titulo, const char *tipo, int art) {
  memset(it, 0, sizeof *it);
  snprintf(it->imdb, sizeof it->imdb, "%s", imdb);
  snprintf(it->titulo, sizeof it->titulo, "%s", titulo);
  snprintf(it->tipo, sizeof it->tipo, "%s", tipo);
  snprintf(it->genero, sizeof it->genero, "%s", !strcmp(tipo, "series") ? "Serie · Drama" : "Filme · Crime");
  snprintf(it->meta, sizeof it->meta, "2022");
  snprintf(it->sinopse, sizeof it->sinopse, "Fixture sem rede do Continuar assistindo.");
  snprintf(it->poster, sizeof it->poster, "deploy/app/art/poster/%02d.jpg", art);
  snprintf(it->backdrop, sizeof it->backdrop, "deploy/app/art/%02d.jpg", art);
  snprintf(it->backdropCatalogo, sizeof it->backdropCatalogo, "%s", it->backdrop);
  snprintf(it->logo, sizeof it->logo, "deploy/app/art/logo/%02d.png", art);
  it->nota = 84;
}

static void popular(void) {
  static CatItem v[16];
  static CatFileira f[2];
  memset(f, 0, sizeof f);
  item(&v[0], ANDOR, "Andor", "series", 7);       v[0].temporada = 2; v[0].episodio = 1;
  item(&v[1], RUPTURA, "Ruptura", "series", 8);   v[1].temporada = 2; v[1].episodio = 5;
  item(&v[2], URSO, "O Urso", "series", 5);       v[2].temporada = 3; v[2].episodio = 2;
  item(&v[3], PULP, "Pulp Fiction", "movie", 9);  v[3].progresso = 40; v[3].restanteMin = 92;
  snprintf(f[0].chave, sizeof f[0].chave, "continue_watching");
  snprintf(f[0].titulo, sizeof f[0].titulo, "Continuar assistindo");
  snprintf(f[0].tipo, sizeof f[0].tipo, "movie");
  f[0].ini = 0; f[0].n = 4;
  static const char *const filmes[6] = { "tt15239678", "tt15398776", "tt0816692", "tt2543164", "tt1856101", "tt13238346" };
  for (int i = 0; i < 6; i++) item(&v[4 + i], filmes[i], "Filme", "movie", i);
  snprintf(f[1].chave, sizeof f[1].chave, "destaques");
  snprintf(f[1].titulo, sizeof f[1].titulo, "Em alta");
  snprintf(f[1].tipo, sizeof f[1].tipo, "movie");
  snprintf(f[1].base, sizeof f[1].base, "https://addon.invalid/x");
  snprintf(f[1].catId, sizeof f[1].catId, "destaques");
  f[1].ini = 4; f[1].n = 6;
  cat_definir_tudo(v, 10, f, 2);

  long long agora = (long long)time(NULL) * 1000LL;
  const char *conta[3] = { ANDOR, RUPTURA, URSO };
  cwo_conta_definir(conta, 3);                  // "a seguir" da conta Nuvio
  cwo_marcar_estreia(ANDOR, agora + 5 * DIA_MS);
  cwo_marcar_estreia(RUPTURA, agora + 12 * DIA_MS);
  cwo_marcar_estreia(URSO, agora - 3 * DIA_MS); // ja foi ao ar
}

static void gravarAjustes(const char *dir) {
  char cam[700];
  snprintf(cam, sizeof cam, "%s/ajustes.txt", dir);
  FILE *a = fopen(cam, "w");
  assert(a);
  // Valores sao o indice da opcao: 0 = ligado (destaque ligado; trailer,
  // vidro, Amigos e relogio desligados).
  fprintf(a, "idioma %d\ntrailerHero 1\nhomeLayoutLocal %d\nmodernSidebar 0\nmenuTopoLocal 1\n"
             "vidroLocal 1\nsocialLocal 1\nheroSectionEnabled 0\nanimacoes 0\n"
             "relogioTelaLocal 1\nescalaTextoVersaoLocal 1\nperformanceAutoVersaoLocal 1\n"
             "vidroOpacVersaoLocal 1\n", IDIOMA_PT, HOME_LAYOUT_MODERNA);
  fclose(a);
  ajustes_dir(dir);
  gfx_escala_txt_definir(ajustes_escala_texto());
  artehero_fundo_addon(ajustes_fundo_addon());
  posterprov_preferir_addon(ajustes_poster_addon());
}

static void quadro(Uint32 agora) {
  SDL_PumpEvents();
  tex_bombear(32);
  home_atualizar(1.0f / 60.0f, agora);
  corviva_quadro(1.0f / 60.0f, ajustes_cor_viva(), ajustes_cor_logo(), ajustes_animacoes_reduzidas());
  menu_atualizar(1.0f / 60.0f, agora);
  txt_novo_quadro();
  tex_novo_quadro();
  gfx_novo_quadro();
  gfx_ambiente_preparar();
  glClearColor(NV_COR_FUNDO_R, NV_COR_FUNDO_G, NV_COR_FUNDO_B, 1.0f);
  glClear(GL_COLOR_BUFFER_BIT);
  gfx_ambiente(1.0f);
  home_desenhar(agora);
  menu_desenhar(agora);
  ilha_relogio_visivel(0);
  ilha_desenhar(agora);
}

static void salvarPng(const char *dir, const char *nome) {
  if (!dir || !dir[0]) return;
  char cam[800];
  snprintf(cam, sizeof cam, "%s/%s", dir, nome);
  unsigned char *px = malloc((size_t)W * H * 4);
  assert(px);
  glReadPixels(0, 0, W, H, GL_RGBA, GL_UNSIGNED_BYTE, px);
  SDL_Surface *s = SDL_CreateRGBSurfaceWithFormat(0, W, H, 32, SDL_PIXELFORMAT_RGBA32);
  assert(s);
  for (int y = 0; y < H; y++) {
    unsigned char *l = (unsigned char *)s->pixels + y * s->pitch;
    memcpy(l, px + (size_t)(H - 1 - y) * W * 4, W * 4);
    for (int x = 0; x < W; x++) l[x * 4 + 3] = 255;
  }
  assert(IMG_SavePNG(s, cam) == 0);
  SDL_FreeSurface(s);
  free(px);
  printf("PNG %s\n", cam);
}

static void tecla(SDL_Keycode k) {
  SDL_Event e;
  memset(&e, 0, sizeof e);
  e.type = SDL_KEYDOWN;
  e.key.keysym.sym = k;
  home_evento(&e);
  e.type = SDL_KEYUP;
  home_evento(&e);
}

// Foco no primeiro cartao do Continuar assistindo (Andor): o destaque do M6
// passa a mostrar o titulo em foco.
static void cena(Uint32 *agora) {
  home_teste_carrossel_parado(1);
  home_abrir_sessao();
  home_ir_topo();
  for (int i = 0; i < 30; i++) { *agora += 16; quadro(*agora); }
  tecla(SDLK_DOWN);
  nReg = 0;
  for (int i = 0; i < 240; i++) { *agora += 16; quadro(*agora); SDL_Delay(4); }
  printf("foco: %s\n", home_rastro_foco());
}

static void esperado(const char *imdb, int maiusc, char *out, size_t n) {
  char quando[32];
  long long agora = (long long)time(NULL) * 1000LL;
  assert(cwo_data_curta(cwo_estreia(imdb), agora, ajustes_idioma(), maiusc, quando, sizeof quando));
  snprintf(out, n, maiusc ? i18n("ESTREIA %s") : i18n("Estreia %s"), quando);
}

int main(int argc, char **argv) {
  const char *saida = argc > 1 ? argv[1] : "";
  setvbuf(stdout, NULL, _IONBF, 0);
  char cache[700], eAndor[64], eRup[64], eUrso[64], hAndor[64];
  dados_iniciar("deploy/app/art");
  const char *dir = dados_dir();
  assert(dir && dir[0]);
  assert(SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER) == 0);
  IMG_Init(IMG_INIT_PNG | IMG_INIT_JPG);
#ifdef NV_LINUX_DESKTOP
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_ES);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 0);
  SDL_GL_SetAttribute(SDL_GL_ALPHA_SIZE, 8);
#endif
  SDL_Window *janela = SDL_CreateWindow("Nuvio: CW estreia M6", SDL_WINDOWPOS_CENTERED,
                                        SDL_WINDOWPOS_CENTERED, W, H, SDL_WINDOW_OPENGL | SDL_WINDOW_SHOWN);
  assert(janela);
  SDL_GLContext gl = SDL_GL_CreateContext(janela);
  assert(gl);
  GLuint fbo = 0, fboTex = 0;
  glGenTextures(1, &fboTex);
  glBindTexture(GL_TEXTURE_2D, fboTex);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
  glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, W, H, 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL);
  glGenFramebuffers(1, &fbo);
  glBindFramebuffer(GL_FRAMEBUFFER, fbo);
  glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, fboTex, 0);
  assert(glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE);
  glViewport(0, 0, W, H);
  gfx_tamanho_alvo(W, H);
  assert(gfx_iniciar());
  assert(txt_iniciar("deploy/app", 1));
  tex_iniciar(256);
  gfx_borrao_iniciar(480, 270);
  artehero_definir_falhou(tex_falhou);
  snprintf(cache, sizeof cache, "%s/cache", dir);
  tex_cache_dir(cache);
  gfx_icones_dir("deploy/app/art");
  gravarAjustes(dir);
  menu_iniciar();
  assert(home_iniciar("deploy/app/art"));
  AddonRemoto addon = { .nome = "Fixture", .url = "http://127.0.0.1:1/manifest.json", .ativo = 1 };
  assert(addons_definir_lista(&addon, 1));
  popular();
  esperado(ANDOR, 0, eAndor, sizeof eAndor);
  esperado(RUPTURA, 0, eRup, sizeof eRup);
  esperado(URSO, 0, eUrso, sizeof eUrso);   // passado: "Estreia" com esta data nao pode sair
  esperado(ANDOR, 1, hAndor, sizeof hAndor);
  int falhas = 0;
#define CHECA(c, msg) do { if (c) printf("PASS: %s\n", msg); else { printf("FAIL: %s\n", msg); falhas++; } } while (0)

  // 1. M6 real.
  Uint32 agora = 1000;
  forcarClassico = 0;
  cena(&agora);
  listar("m6");
  CHECA(__real_m6_ativo() == 1 && !m6_dinamica(), "Home de TV com M6 real ativo (Moderna)");
  CHECA(registrou(R_CORTA, eAndor), "M6 cartao: Andor mostra a estreia");
  CHECA(registrou(R_CORTA, eRup), "M6 cartao: Ruptura mostra a estreia");
  CHECA(registrou(R_TRACK, hAndor), "M6 destaque: Andor mostra ESTREIA na linha do hero");
  CHECA(!registrou(R_CORTA, eUrso) && !registrou(R_TRACK, eUrso), "M6: The Bear (ja exibido) sem estreia");
  CHECA(registrouPrefixo(R_CORTA, "1h 32min Restantes"), "M6 cartao: filme pausado segue com Restantes");
  salvarPng(saida, "m6-cw-estreia.png");

  // 2. Card classico (o caminho do par 10): continua igual.
  forcarClassico = 1;
  cena(&agora);
  listar("classico");
  CHECA(registrou(R_BADGE, eAndor) && registrou(R_BADGE, eRup), "classico: Andor e Ruptura com Estreia");
  CHECA(registrou(R_BADGE, "A seguir") && !registrou(R_BADGE, eUrso), "classico: The Bear segue com A seguir");
  salvarPng(saida, "classico-cw-estreia.png");

  glBindFramebuffer(GL_FRAMEBUFFER, 0);
  tex_encerrar();
  txt_encerrar();
  gfx_encerrar();
  SDL_GL_DeleteContext(gl);
  SDL_DestroyWindow(janela);
  SDL_Quit();
  if (falhas) { printf("FAIL: %d verificacao(oes)\n", falhas); return 1; }
  printf("PASS: CW estreia futura no M6 real (cartao e destaque) e no card classico\n");
  return 0;
}
