// CAPTURAS DO FLUXO 02 · LOTE 1 (hero [spec] + More + overlays), no padrao de
// tests/fluxo00_lote1_shot.c: o app inteiro (src/*.c menos main.c) com
// AJUSTES_TESTE, e cada estado desenhado pelas FUNCOES DE PRODUCAO
// (dethero_*, detmais_pintar, sinopse_desenhar, rewatchui_confirmar_desenhar,
// dethero_trailer_moldura, ilha_desenhar), em ingles e 1920x1080, num FBO.
//
// FIXTURE DETERMINISTICA: a arte e o wordmark do pacote do lote
// (FLUXO02_LOTE1_ASSETS), o relogio parado em 21:33 UTC (time() interposto
// abaixo) e os textos do titulo de exemplo (MobLand S2:E2). Os rotulos da
// interface passam por i18n() com as MESMAS chaves que detail.c usa ao montar
// o DetHeroDados; so o que vem do provedor (sinopse, nomes) entra literal.
// Nunca le a referencia: a saida e so o que a producao desenhou.
//
//   bash tests/fluxo02_lote1_shot.sh [pasta]
#include "dethero.h"
#include "detmais.h"
#include "detrotulo.h"
#include "sinopse.h"
#include "rewatchui.h"
#include "ilha.h"
#include "descoberta.h"
#include "logoapp.h"
#include "ajustes.h"
#include "idioma.h"
#include "dados.h"
#include "gfx.h"
#include "gl_compat.h"
#include "text.h"
#include "tex_cache.h"
#include "ponteiro.h"
#include <SDL2/SDL.h>
#include <SDL2/SDL_image.h>
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

// 2026-11-30 21:33:00 UTC: o relogio da prancha (com TZ=UTC).
#define RELOGIO_FIXO ((time_t)1796074380)
time_t time(time_t *t) {
  if (t) *t = RELOGIO_FIXO;
  return RELOGIO_FIXO;
}

#define SINOPSE_CURTA "Harry Da Souza, the fixer London\xe2\x80\x99s crime families can\xe2\x80\x99t do without, " \
  "is pulled between the Harrigans and the Stevensons."
#define SINOPSE_LONGA SINOPSE_CURTA " When a botched job leaves a Stevenson heir missing, Harry has days " \
  "to bury the fallout before the two families go to war. Season 2 follows the truce Conrad Harrigan " \
  "forced at the end of season 1, and the people who want it broken."
#define ELENCO "Tom Hardy, Pierce Brosnan, Paddy Considine, Lara Pulver, Anson Boon"

static GLuint fbo, fboTex, arteTex, logoTex;
static float arteAsp = 16.0f / 9.0f, logoAsp = 1.0f;
static Uint32 relogio = 1000;
static int falhas;
static const char *pasta;

#define CONF(c, o) do { if (c) printf("  ok: %s\n", o); else { printf("  FALHA: %s\n", o); falhas++; } } while (0)

// Os textos da fixture, montados com as chaves de detail.c (heroSpec).
static char tMeta[256], tPrim[96], tEtqAss[96], tProg[256], tKick[128], tResta[32], tFontes[64];

static void montarTextos(void) {
  char ep[48], q[48], falta[64];
  const char *p;
  snprintf(q, sizeof q, i18n("%d temporadas"), 2);
  snprintf(tMeta, sizeof tMeta, "Crime \xc2\xb7 Drama \xc2\xb7 2025\xe2\x80\x93" "2026 \xc2\xb7 %s", q);
  snprintf(tPrim, sizeof tPrim, i18n("%s T%d:E%d"), i18n("Continuar"), 2, 2);
  snprintf(tEtqAss, sizeof tEtqAss, i18n("Marcar T%d:E%d como assistido"), 2, 2);
  // heroSpecEpRotulo: "%s T%d:E%d" com o prefixo vazio.
  snprintf(q, sizeof q, i18n("%s T%d:E%d"), "", 2, 2);
  for (p = q; *p == ' '; p++) {}
  snprintf(ep, sizeof ep, "%s", p);
  snprintf(tKick, sizeof tKick, "%s \xc2\xb7 %s", ep, "The Afterhours");
  desc_duracao_min_curta(22, tResta, sizeof tResta);
  snprintf(falta, sizeof falta, i18n("faltam %s"), tResta);
  snprintf(tProg, sizeof tProg, "%s \xc2\xb7 %s", tKick, falta);
  snprintf(tFontes, sizeof tFontes, i18n("Fontes de T%d:E%d"), 2, 2);
}

// O hero da fixture. `foco` = DET_HERO_* em foco (-1 = nenhum: relogio ou overlay).
static DetHeroDados hero(int foco, int comLogo) {
  DetHeroDados d;
  int i;
  memset(&d, 0, sizeof d);
  if (comLogo) { d.logo = logoTex; d.logoAspecto = logoAsp; d.logoMarca = 0; }
  d.titulo = "MobLand";
  d.meta = tMeta;
  d.imdb = "8.3";
  d.primario = tPrim;
  for (i = 0; i < DET_HERO_N; i++) d.tem[i] = 1;
  d.etiqueta[DET_HERO_SALVAR] = i18n("Salvar na biblioteca");
  d.etiqueta[DET_HERO_ASSISTIDO] = tEtqAss;
  d.etiqueta[DET_HERO_TRAILER] = "Official Series Trailer";
  d.etiqueta[DET_HERO_NOTA] = i18n("Avaliar o episódio de hoje");
  d.etiqueta[DET_HERO_MAIS] = i18n("Mais opções");
  d.progresso = tProg;
  d.progressoPct = 0.5f;
  d.sinopse = SINOPSE_CURTA;
  if (foco >= 0) d.foco[foco] = 1.0f;
  d.focoEtiqueta = foco;
  return d;
}

enum { CAMADA_NADA = 0, CAMADA_MAIS, CAMADA_MAIS_50, CAMADA_FICHA, CAMADA_NOTA, CAMADA_CONFIRMA,
       CAMADA_TRAILER };
typedef struct {
  int foco, comLogo, relogioFoco, camada;
} Estado;
static Estado est;

static void desenharEstado(void) {
  DetHeroDados d = hero(est.foco, est.comLogo);
  DetHeroSaida s;
  if (est.camada == CAMADA_TRAILER) {
    DetHeroTrailer t;
    memset(&t, 0, sizeof t);
    t.serie = "MobLand"; t.nome = "Official Series Trailer";
    t.k = 1; t.n = 7; t.pos = 48.0; t.dur = 144.0;
    dethero_fundo(arteTex, arteAsp, 1.0f);
    dethero_trailer_moldura(&t, 1.0f);
    return;
  }
  d.maisOculto = est.camada == CAMADA_MAIS || est.camada == CAMADA_MAIS_50;
  dethero_fundo(arteTex, arteAsp, 1.0f);
  dethero_veus(1.0f);
  ilha_relogio_focar(est.relogioFoco);
  ilha_relogio_visivel(1);
  ilha_posicionar(1);
  ilha_desenhar(relogio);
  dethero_desenhar(&d, 1.0f, &s);
  switch (est.camada) {
    case CAMADA_MAIS:    detmais_pintar(s.botao[DET_HERO_MAIS], 1.0f, 1.0f, 1.0f); break;
    case CAMADA_MAIS_50: detmais_pintar(s.botao[DET_HERO_MAIS], 1.0f, 0.5f, 0.0f); break;
    case CAMADA_FICHA:   sinopse_desenhar(); break;
    case CAMADA_NOTA: {
      DetHeroNota n;
      if (!dethero_nota_aberta()) dethero_nota_abrir("tt0000000:2:2", "tt0000000", s.botao[DET_HERO_NOTA]);
      n.kicker = tKick;
      n.pergunta = i18n("Como foi o episódio de hoje?");
      n.sinoLigado = 0;
      dethero_nota_desenhar(&n, 1.0f);
      break;
    }
    case CAMADA_CONFIRMA: rewatchui_confirmar_desenhar(1.0f); break;
  }
}

static void quadro(void) {
  relogio += 16;
  SDL_PumpEvents();
  txt_novo_quadro();
  tex_novo_quadro();
  tex_bombear(12);
  gfx_novo_quadro();
  ponteiro_quadro(relogio);
  glBindFramebuffer(GL_FRAMEBUFFER, fbo);
  glViewport(0, 0, 1920, 1080);
  glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
  glClear(GL_COLOR_BUFFER_BIT);
  desenharEstado();
}
static void quadros(int n) { while (n-- > 0) { quadro(); SDL_Delay(4); } }

static void salvar(const char *estado, const char *foco) {
  unsigned char *pix = malloc(1920 * 1080 * 4);
  char nome[900];
  SDL_Surface *s;
  int y;
  assert(pix);
  quadros(45);
  printf("estado=%s locale=%s foco=\"%s\"\n", estado, ajustes_idioma() == 1 ? "en" : "?", foco);
  CONF(ajustes_idioma() == 1 && !strcmp(i18n("Sair"), "Exit"), "locale en");
  glReadPixels(0, 0, 1920, 1080, GL_RGBA, GL_UNSIGNED_BYTE, pix);
  s = SDL_CreateRGBSurfaceWithFormat(0, 1920, 1080, 32, SDL_PIXELFORMAT_RGBA32);
  assert(s);
  for (y = 0; y < 1080; y++)
    memcpy((char *)s->pixels + y * s->pitch, pix + (1079 - y) * 1920 * 4, 1920 * 4);
  snprintf(nome, sizeof nome, "%s/after-%s.png", pasta, estado);
  assert(IMG_SavePNG(s, nome) == 0);
  SDL_FreeSurface(s);
  free(pix);
  printf("captura: %s\n", nome);
}

static Estado estado(int foco, int camada) {
  Estado e;
  e.foco = foco; e.comLogo = 1; e.relogioFoco = 0; e.camada = camada;
  return e;
}

static void heroEstados(void) {
  est = estado(DET_HERO_CONTINUAR, CAMADA_NADA);
  salvar("hero-repouso", "Continue S2:E2");
  CONF(!strcmp(tPrim, "Continue S2:E2"), "primario Continue S2:E2");
  est = estado(DET_HERO_SALVAR, CAMADA_NADA);
  salvar("hero-foco-save", "Save");
  est = estado(DET_HERO_ASSISTIDO, CAMADA_NADA);
  salvar("hero-foco-mark-watched", "Mark as watched");
  CONF(!strcmp(tEtqAss, "Mark S2:E2 as watched"), "etiqueta Mark S2:E2 as watched");
  est = estado(DET_HERO_TRAILER, CAMADA_NADA);
  salvar("hero-foco-trailer", "Trailer");
  est = estado(DET_HERO_NOTA, CAMADA_NADA);
  salvar("hero-foco-rate", "Rate");
  est = estado(DET_HERO_MAIS, CAMADA_NADA);
  salvar("hero-foco-more", "More");
  // YIcTw: Cima no hero leva o foco a ilha; a linha fica em repouso.
  est = estado(-1, CAMADA_NADA); est.relogioFoco = 1;
  salvar("hero-cima-ilha-ready", "ilha do relogio");
  CONF(ilha_relogio_focado(), "ilha do relogio focada");
  est = estado(DET_HERO_CONTINUAR, CAMADA_NADA); est.comLogo = 0;
  salvar("hero-fallback-sem-logo", "Continue S2:E2");
  ilha_relogio_focar(0);
}

static void overlayEstados(void) {
  int disp[DMAIS_N];
  char c1[320], a[128], b[128];
  memset(disp, 0, sizeof disp);
  disp[DMAIS_FONTES] = disp[DMAIS_LISTA] = disp[DMAIS_INICIO] = disp[DMAIS_REWATCH] = 1;
  disp[DMAIS_VISTO] = disp[DMAIS_SINOPSE] = disp[DMAIS_EXPLORAR] = disp[DMAIS_RECOMENDAR] = 1;
  disp[DMAIS_ARTE] = disp[DMAIS_ESTILO] = 1;
  detmais_definir_fontes(tFontes);
  detmais_abrir(disp);
  CONF(detmais_n() == 10, "More com 10 linhas");
  CONF(detmais_acao(detmais_foco()) == DMAIS_FONTES, "foco na 1a linha (Sources)");
  CONF(!strcmp(tFontes, "Sources for S2:E2"), "rotulo Sources for S2:E2");
  est = estado(-1, CAMADA_MAIS);
  salvar("more-assentado", "Sources for S2:E2");
  est = estado(-1, CAMADA_MAIS_50);
  salvar("more-50pct", "");
  detmais_zerar();

  snprintf(a, sizeof a, i18n("Criado por %s"), "Ronan Bennett");
  snprintf(b, sizeof b, i18n("Dirigido por %s"), "Guy Ritchie");
  snprintf(c1, sizeof c1, "%s \xc2\xb7 %s", a, b);
  { char meta[320], q[48], ep[200];
    snprintf(q, sizeof q, i18n("%d temporadas"), 2);
    snprintf(ep, sizeof ep, i18n("%d episódios"), 17);
    snprintf(meta, sizeof meta, "Crime \xc2\xb7 Drama \xc2\xb7 2025\xe2\x80\x93" "2026 \xc2\xb7 %s \xc2\xb7 %s", q, ep);
    snprintf(ep, sizeof ep, i18n("Estrelando %s"), ELENCO);
    sinopse_abrir_ficha(i18n("Sobre a série"), "MobLand", meta, SINOPSE_LONGA, c1, ep); }
  CONF(sinopse_ficha_aberta(), "ficha aberta");
  est = estado(-1, CAMADA_FICHA);
  salvar("sinopse-completa", "");
  sinopse_fechar();

  est = estado(-1, CAMADA_NOTA);
  salvar("rate-loved", "Loved");
  CONF(dethero_nota_foco() == DETHERO_NOTA_AMEI, "foco em Loved");
  dethero_nota_fechar();

  rewatchui_confirmar_abrir("tt0000000", tKick, tResta, 2, 2);
  CONF(rewatchui_confirmar_foco() == RWC_BOTAO_RECOMECAR, "foco em Start over");
  est = estado(-1, CAMADA_CONFIRMA);
  salvar("start-over-confirmacao", "Start over");
  rewatchui_confirmar_fechar();

  est = estado(-1, CAMADA_TRAILER);
  salvar("trailer-tela-cheia", "");
}

// Arte do pacote -> textura RGBA (`lw` > 0 reduz por media de area, como o decode).
static GLuint carregar(const char *dir, const char *arq, int lw, float *asp) {
  char caminho[1024];
  SDL_Surface *s, *t;
  GLuint tex;
  snprintf(caminho, sizeof caminho, "%s/%s", dir, arq);
  s = IMG_Load(caminho);
  if (!s) { printf("  FALHA: nao abriu %s\n", caminho); falhas++; return 0; }
  *asp = (float)s->w / (float)s->h;
  t = SDL_ConvertSurfaceFormat(s, SDL_PIXELFORMAT_ABGR8888, 0);
  SDL_FreeSurface(s);
  assert(t);
  if (lw > 0 && t->w > lw) {
    SDL_Surface *r = tex_reduzir(t, lw, (int)((float)lw / *asp + 0.5f));
    assert(r);
    SDL_FreeSurface(t);
    t = r;
  }
  assert(t->pitch == t->w * 4);
  glGenTextures(1, &tex);
  glBindTexture(GL_TEXTURE_2D, tex);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
  glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, t->w, t->h, 0, GL_RGBA, GL_UNSIGNED_BYTE, t->pixels);
  SDL_FreeSurface(t);
  return tex;
}

int main(int argc, char **argv) {
  const char *dir = getenv("NUVIO_DADOS");
  const char *assets = getenv("FLUXO02_LOTE1_ASSETS");
  SDL_Window *w;
  SDL_GLContext gl;
  pasta = argc > 1 ? argv[1] : ".";
  if (!dir || !dir[0] || !assets || !assets[0]) return 2;
  setenv("TZ", "UTC", 1);
  tzset();
  dados_iniciar(dir);
  { char caminho[700];
    FILE *f;
    snprintf(caminho, sizeof caminho, "%s/ajustes.txt", dir);
    f = fopen(caminho, "w");
    assert(f);
    fprintf(f, "idioma 1\n");   // en, o locale do CAPTURE-MAP
    fclose(f); }
  ajustes_dir(dir);
  SDL_SetHint("SDL_MAC_BACKGROUND_APP", "1");
  assert(SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER) == 0);
  IMG_Init(IMG_INIT_PNG | IMG_INIT_JPG);
#if defined(__APPLE__)
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 1);
#else
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_ES);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 0);
#endif
  w = SDL_CreateWindow("fluxo02-lote1-shot", 0, 0, 64, 64, SDL_WINDOW_OPENGL | SDL_WINDOW_HIDDEN);
  assert(w);
  gl = SDL_GL_CreateContext(w);
  assert(gl);
  glGenTextures(1, &fboTex);
  glBindTexture(GL_TEXTURE_2D, fboTex);
  glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, 1920, 1080, 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL);
  glGenFramebuffers(1, &fbo);
  glBindFramebuffer(GL_FRAMEBUFFER, fbo);
  glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, fboTex, 0);
  assert(glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE);
  glViewport(0, 0, 1920, 1080);
  gfx_tamanho_alvo(1920, 1080);
  assert(gfx_iniciar());
  assert(txt_iniciar("deploy/app", 1));
  tex_iniciar(96);
  gfx_tex_esquecer(0);
  { char ic[4096];
    const char *arte = realpath("deploy/app/art", ic) ? ic : "deploy/app/art";
    gfx_icones_dir(arte);
    logoapp_iniciar(arte); }
  arteTex = carregar(assets, "MOBLD_US_S02_THM_16x9_1920x1080_NoLogo_NB.jpg", 0, &arteAsp);
  logoTex = carregar(assets, "MobLand_wordmark.png", 640, &logoAsp);
  montarTextos();

  heroEstados();
  overlayEstados();
  printf("fluxo02_lote1_shot: %s\n", falhas ? "FALHOU" : "ok");
  SDL_GL_DeleteContext(gl);
  SDL_DestroyWindow(w);
  return falhas ? 1 : 0;
}
