// Peças comuns das capturas do Cinema B (cinemab_shot.c, cinemab_filme_shot.c):
// alvo 1920 x 1080, teclas pelo caminho do app, relogio parado em 21:33 e a cor
// de destaque da prancha pelo mesmo corviva.txt que o app le no arranque.
// Substitui so o que depende de conta, rede ou decodificador de video.
#ifndef CB_SHOT_COMUM_H
#define CB_SHOT_COMUM_H
#include "../src/juntos.h"
#include "../src/trailer.h"
#include "../src/video.h"
#include "../src/musicaui.h"
#include "../src/servidores.h"
#include "../src/ctxmenu.h"
#include "../src/recomenda.h"
#include "../src/trakt.h"
static int shJuntos, shServidores, shTrakt;   // shTrakt: conta ligada so no estado que a pede (CB-14c)
static double shVideoPos, shVideoDur, shPrevia = -1.0;
static int shPreviaFaixa;
static int shTrilhoAberto;   // 1 = o trilho com os nomes (CB-18)
#define juntos_disponivel() (shJuntos)
#define ctx_listas_disponivel_item(ci) (1)
#define recomenda_ativo() (1)
#define trakt_ativo() (shTrakt || trakt_ativo())
#define video_duracao() (shVideoDur)
#define video_pos() (shVideoPos)
#define trailer_posicao() (shVideoPos)
#define musicaui_previa_atual() (shPrevia >= 0.0 ? shPreviaFaixa : -1)
#define musicaui_previa_pausada() (0)
#define musicaui_previa_pos() (shPrevia)
static const char *shFrase;   // fala no lugar da citacao em foco (CB-15 com fala longa)
#include "seriefrases.h"
#define seriefrases_texto(i) (shFrase ? shFrase : seriefrases_texto(i))
#include "../src/detail.c"
#undef video_duracao
#undef video_pos
#undef trailer_posicao
#undef ctx_listas_disponivel_item
#undef recomenda_ativo
#undef trakt_ativo
#include "../src/dados.h"
#include "../src/ponteiro.h"
#include "../src/logoapp.h"
#include "../src/app.h"
#include "../src/vistoep.h"
#include "../src/cbartes.h"
#include "../src/musica.h"
#include "../src/corviva.h"
#include "../src/ilha.h"
#include <SDL2/SDL_image.h>
#include <assert.h>

#define W 1920
#define H 1080
static GLuint fbo, alvo;
static unsigned char px[H][W][4];
static const char *saida, *assets, *dir;
static int falhas;
static char shFundoVideo[512];   // quadro do video atras do furo (CB-09, CB-10)
#define CONF(c, m) do { if (c) printf("  ok: %s\n", m); else { printf("  FALHA: %s\n", m); falhas++; } } while (0)

time_t time(time_t *dst) { if (dst) *dst = (time_t)1796074380; return (time_t)1796074380; }

static void arq(char *o, size_t n, const char *f) { snprintf(o, n, "%s/%s", assets, f); }
static char *arqs(const char *f) {   // caminho fixo (vetores das fixtures)
  static char v[160][300]; static int k;
  char *o = v[k++ % 160];
  if (f && f[0]) arq(o, 300, f); else o[0] = 0;
  return o;
}
static void despachar(SDL_Event *e) { if (!ponteiro_evento(e, app_evento)) app_evento(e); }
static void tecla(SDL_Keycode k) {
  SDL_Event e = { 0 };
  e.key.keysym.sym = k; e.key.keysym.scancode = SDL_GetScancodeFromKey(k);
  e.type = SDL_KEYDOWN; despachar(&e);
  e.type = SDL_KEYUP; despachar(&e);
}
static void quadro(float dt) {
  Uint32 agora = SDL_GetTicks();
  if (getenv("CB_MOV")) { anim_dt_quadro = dt; anim_quadro_id++; }   // focos e botoes em movimento, como no app
  SDL_PumpEvents(); tex_bombear(12);
  if (shServidores >= 0) servidoresDisponiveis = (unsigned char)shServidores;
  cbTrilhoT = shTrilhoAberto ? 0.5f : fmaxf(cbTrilhoT, 9.0f);   // a prancha mostra o trilho em repouso
  detail_atualizar(dt, agora);
  if (vertudo_aberta()) vertudo_atualizar(dt, agora);   // a grade do estudio (CF-20), como em app.c
  txt_novo_quadro(); tex_novo_quadro(); gfx_novo_quadro(); ponteiro_quadro(agora);
  glBindFramebuffer(GL_FRAMEBUFFER, fbo); glViewport(0, 0, W, H);
  glClearColor(0, 0, 0, 1); glClear(GL_COLOR_BUFFER_BIT);
  detail_desenhar(agora);
  // Como app.c: com o detalhe aberto na TV a pilula fica na posicao 2.
  ilha_relogio_visivel(!detail_relogio_oculto() && !trailer_cheia()); ilha_posicionar(2); detail_relogio_ancorar();
  ilha_coberta(detail_cobre_ilha()); ilha_desenhar(agora);
}
static void quadros(int n) { while (n-- > 0) { quadro(1.f / 60); SDL_Delay(4); } }
static void assentar(void) { for (int i = 0; i < 80; i++) { quadro(1.f / 30); SDL_Delay(2); } }
static void gravar(const char *nome) {
  char cam[1024];
  SDL_Surface *s, *v = NULL;
  gfx_ambiente_descarregar();
  glReadPixels(0, 0, W, H, GL_RGBA, GL_UNSIGNED_BYTE, px);
  if (shFundoVideo[0]) {   // o plano de video da TV: aparece onde o furo abriu
    SDL_Surface *f = IMG_Load(shFundoVideo), *g = f ? SDL_CreateRGBSurfaceWithFormat(0, W, H, 32, SDL_PIXELFORMAT_ABGR8888) : NULL;
    assert(f && g);
    SDL_SetSurfaceBlendMode(f, SDL_BLENDMODE_NONE);
    f = SDL_ConvertSurfaceFormat(f, SDL_PIXELFORMAT_ABGR8888, 0);
    SDL_SetSurfaceBlendMode(f, SDL_BLENDMODE_NONE);
    assert(SDL_BlitScaled(f, NULL, g, NULL) == 0); v = g;
  }
  s = SDL_CreateRGBSurfaceWithFormat(0, W, H, 32, SDL_PIXELFORMAT_ABGR8888);
  for (int y = 0; y < H; y++) {
    unsigned char *o = (unsigned char *)s->pixels + (size_t)y * s->pitch, *q = px[H - 1 - y];
    const unsigned char *b = v ? (unsigned char *)v->pixels + (size_t)y * v->pitch : NULL;
    for (int x = 0; x < W; x++) {
      for (int c = 0; c < 3; c++) {
        int k = q[x * 4 + c];
        if (b) { k += b[x * 4 + c] * (255 - q[x * 4 + 3]) / 255; if (k > 255) k = 255; }
        o[x * 4 + c] = (unsigned char)k;
      }
      o[x * 4 + 3] = 255;
    }
  }
  snprintf(cam, sizeof cam, "%s/%s.png", saida, nome);
  assert(IMG_SavePNG(s, cam) == 0);
  SDL_FreeSurface(s); if (v) SDL_FreeSurface(v);
  { char f[256] = ""; detail_shot_foco(f, sizeof f);
    printf("gravado %s · secao %d · foco <%s>\n", nome, cbSecao(), f); }
}
static int ir_secao(int s) {   // pelo Baixo, como na TV
  for (int i = 0; i < 24 && cbSecao() != s; i++) { tecla(SDLK_DOWN); quadros(40); }
  assentar();
  return cbSecao() == s;
}
static int carregar(const char *const *f, int n) {
  int prontas = 0;
  for (int k = 0; k < 900 && prontas < n; k++) {
    prontas = 0; tex_novo_quadro();
    for (int i = 0; i < n; i++) { char u[300]; arq(u, sizeof u, f[i]); prontas += tex_obter(u) != 0; }
    tex_bombear(12); SDL_Delay(5);
  }
  return prontas == n;
}
// `cor`: o destaque da prancha em hexa ("2D7CA4"), como a arte o deixaria.
static void shot_iniciar(int argc, char **argv, const char *cor) {
  char t[600];
  saida = argc > 1 ? argv[1] : ".";
  dir = getenv("NUVIO_DADOS"); assets = getenv("CINEMAB_ASSETS");
  assert(dir && assets);
  setenv("TZ", "UTC", 1); tzset();   // 21:33 na pilula, como nas pranchas
  dados_iniciar(dir);
  snprintf(t, sizeof t, "idioma %d\ntrailerHero 0\ntrailerAuto 1\nselected_theme 12\n%s", IDIOMA_PT,
           getenv("CB_AJUSTES") ? getenv("CB_AJUSTES") : "");
  for (char *p = t; *p; p++) if (*p == ';') *p = '\n';
  assert(dados_gravar_leve("ajustes.txt", t)); ajustes_dir(dir);
  snprintf(t, sizeof t, "cena 00000001 00000000\np3 00000001 1 0 %s 0d0d0d %s %s %s %s %s %s %s 0 0 0 0 0 0 0 000000\n",
           cor, cor, cor, cor, cor, cor, cor, cor);
  assert(dados_gravar_leve("corviva.txt", t));
  corviva_carregar();
  for (int i = 0; i < 120; i++) corviva_quadro(1.f / 60, CORVIVA_SIMPLES, 0, 0);
  SDL_SetHint("SDL_MAC_BACKGROUND_APP", "1");
  assert(!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER));
  IMG_Init(IMG_INIT_PNG | IMG_INIT_JPG);
  { SDL_Window *win = SDL_CreateWindow("cinemab", 0, 0, 64, 64, SDL_WINDOW_OPENGL | SDL_WINDOW_HIDDEN);
    assert(win && SDL_GL_CreateContext(win)); }
  glGenTextures(1, &alvo); glBindTexture(GL_TEXTURE_2D, alvo);
  glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, W, H, 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL);
  glGenFramebuffers(1, &fbo); glBindFramebuffer(GL_FRAMEBUFFER, fbo);
  glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, alvo, 0);
  assert(glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE);
  gfx_tamanho_alvo(W, H); assert(gfx_iniciar());
  ajustes_teste_vidro_env();   // NUVIO_SHOT_VIDRO_OPAC=78 liga o Vidro na GL de software; sem ela sai o Solido
  assert(txt_iniciar("deploy/app", 1)); tex_iniciar(96);
  gfx_icones_dir("deploy/app/art"); logoapp_iniciar("deploy/app/art"); extras_carregar("deploy/app/art");
  app_shot_sessao_pronta(); ponteiro_teste_janela(W, H);
  { float r, g, b; ajustes_acento(&r, &g, &b);
    printf("  destaque %02X%02X%02X\n", (int)(r * 255 + .5f), (int)(g * 255 + .5f), (int)(b * 255 + .5f)); }
  CONF(!strcmp(idioma_iso(ajustes_idioma()), "pt"), "locale pt");
}
#endif
