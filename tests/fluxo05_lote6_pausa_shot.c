/* Fluxo 05 · Lote 6 · V-20 / V-20S (fNfB1 / GRQrG): Painel de Pausa P3
 * (psXxO) sobre o player real, 1920x1080, pt.
 *
 * O player inteiro entra por #include (como tests/f11_lote1_render.c): o
 * painel sobe pelo caminho do app (pausado, 4 s parado) e o quadro e o do
 * player. Severance T1:E4 parado em 18:42 de 57:10, relogio 21:20 (fim as
 * 21:58). Os comentarios do Trakt, o elenco convidado e os engasgos vem por
 * ganchos NV_SHOT_HOOKS (pausacom_shot, neste_shot, player_shot_engasgos):
 * nenhum dado de conta nem de rede. Arte e logo vem de NUVIO_SHOT_ASSETS.
 *
 * Uso: fluxo05_lote6_pausa_shot <dir-saida>
 *   NUVIO_SHOT_VIDRO=0|1   material (padrao 1 = Vidro)
 *   NUVIO_SHOT_REDUZIDO=1  Movimento Reduzido
 *   NUVIO_SHOT_VM14=1      mede a VM14 (abre e fecha, quadro a quadro)
 * Nao entra na suite (tools/testa-tudo.sh pula *_shot.sh). */
#define _DEFAULT_SOURCE
#include "catalogo.h"
#include "player.h"
#include "ajustes.h"
#include "central.h"
#include "plrilha.h"
#include "perfis.h"
#include "dados.h"
#include "seekr.h"
#include "intro.h"
#include "parental.h"
#include "artehero.h"
#include "descoberta.h"
#include "layout.h"
#include "gfx.h"
#include "text.h"
#include "tex_cache.h"
#include "badges.h"
#include "video.h"
#include "idioma.h"
#include "pausacom.h"
#include "neste.h"
#include "anim.h"
#include <SDL2/SDL.h>
#include <SDL2/SDL_image.h>
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>

extern void gpun_definir_nivel(int nivel);
void pausacom_shot(const char *imdb, int temporada, int episodio, const PcComentario *c, int n);
void neste_shot(const char *imdb, int temp, int ep, const NesteElenco *el);

enum { W = 1920, H = 1080 };
static Uint32 mockNow = 200000u;
static GLuint texQuadro;
static char logoPath[1024], heroPath[1024];

static int fxSeekrEstado(void) { return SEEKR_DESLIGADO; }
static int fxSeekrTemChave(void) { return 0; }
static void fxSeekrPedir(const char *id, int t, int e, long d) { (void)id; (void)t; (void)e; (void)d; }
static int fxSeekrQuadros(double pos, int n, GLuint *t, double *cue) { (void)pos; (void)n; (void)t; (void)cue; return 0; }
static int fxSeekrVelho(void) { return 0; }
static int fxSeekrCapQuadros(const int *idx, int n, GLuint *t) { (void)idx; (void)n; (void)t; return 0; }
static void fxIntroPedirIds(const char *imdb, long tmdb, int t, int e, double da, double dp) {
  (void)imdb; (void)tmdb; (void)t; (void)e; (void)da; (void)dp;
}
static void fxIntroPedirIdsMap(const char *imdb, long tmdb, int t, int e, int it, int ie, double da, double dp) {
  (void)imdb; (void)tmdb; (void)t; (void)e; (void)it; (void)ie; (void)da; (void)dp;
}
static void fxParentalPedir(const char *imdb) { (void)imdb; }
static void fxDescEpisodios(int idxItem, int temporada) { (void)idxItem; (void)temporada; }
static void fxDescEpisodiosGarantir(int idxItem) { (void)idxItem; }
static void fxSeekrPedirFonte(const SeekrFonte *f) { (void)f; }
static void fxSeekprobeIniciar(const char *u, const char *h) { (void)u; (void)h; }
static void fxArteheroLogoIni(const CatItem *item) { (void)item; }
static const char *fxArteheroLogo(const CatItem *item) { (void)item; return logoPath[0] ? logoPath : NULL; }
static const char *fxArteheroDestaque(const CatItem *item, int fonte, int dif) {
  (void)item; (void)fonte; (void)dif; return NULL;
}
#define SDL_GetTicks() mockNow
#define seekr_estado fxSeekrEstado
#define seekr_tem_chave fxSeekrTemChave
#define seekr_pedir fxSeekrPedir
#define seekr_pedir_fonte fxSeekrPedirFonte
#define seekprobe_iniciar fxSeekprobeIniciar
#define seekr_quadros fxSeekrQuadros
#define seekr_quadro_velho fxSeekrVelho
#define seekr_capitulo_quadros fxSeekrCapQuadros
#define intro_pedir_ids fxIntroPedirIds
#define intro_pedir_ids_mapeados fxIntroPedirIdsMap
#define parental_pedir fxParentalPedir
#define desc_episodios fxDescEpisodios
#define desc_episodios_garantir fxDescEpisodiosGarantir
#define artehero_logo_sessao_iniciar fxArteheroLogoIni
#define artehero_logo_sessao fxArteheroLogo
#define artehero_url_destaque fxArteheroDestaque
#include "../src/player.c"
#undef SDL_GetTicks
#undef seekr_estado
#undef seekr_tem_chave
#undef seekr_pedir
#undef seekr_pedir_fonte
#undef seekprobe_iniciar
#undef seekr_quadros
#undef seekr_quadro_velho
#undef seekr_capitulo_quadros
#undef intro_pedir_ids
#undef intro_pedir_ids_mapeados
#undef parental_pedir
#undef desc_episodios
#undef desc_episodios_garantir
#undef artehero_logo_sessao_iniciar
#undef artehero_logo_sessao
#undef artehero_url_destaque

static GLuint carregarTex(const char *path) {
  SDL_Surface *s0 = IMG_Load(path), *s;
  GLuint t = 0;
  assert(s0);
  s = SDL_ConvertSurfaceFormat(s0, SDL_PIXELFORMAT_RGBA32, 0);
  SDL_FreeSurface(s0);
  assert(s);
  glGenTextures(1, &t);
  glBindTexture(GL_TEXTURE_2D, t);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
  glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, s->w, s->h, 0, GL_RGBA, GL_UNSIGNED_BYTE, s->pixels);
  SDL_FreeSurface(s);
  return t;
}

static void salvar(const char *dir, const char *nome) {
  unsigned char *raw = malloc((size_t)W * H * 4u), *flip = malloc((size_t)W * H * 4u);
  char path[1024];
  SDL_Surface *s;
  assert(raw && flip);
  glFinish();
  glPixelStorei(GL_PACK_ALIGNMENT, 1);
  glReadPixels(0, 0, W, H, GL_RGBA, GL_UNSIGNED_BYTE, raw);
  for (int y = 0; y < H; y++) memcpy(flip + (size_t)y * W * 4u, raw + (size_t)(H - 1 - y) * W * 4u, (size_t)W * 4u);
  s = SDL_CreateRGBSurfaceWithFormatFrom(flip, W, H, 32, W * 4, SDL_PIXELFORMAT_RGBA32);
  assert(s);
  snprintf(path, sizeof path, "%s/%s.png", dir, nome);
  assert(IMG_SavePNG(s, path) == 0);
  SDL_FreeSurface(s);
  free(raw); free(flip);
  printf("PNG %s escala_ui=%.3f escala_texto=%.3f\n", path, gfx_escala_ui_base(), gfx_escala_txt());
}

static void quadro(SDL_Window *win, float dt) {
  mockNow += (Uint32)lroundf(dt * 1000.0f);
  SDL_PumpEvents();
  ponteiro_quadro(1);
  txt_novo_quadro();
  tex_novo_quadro();
  tex_bombear(8);
  player_atualizar(dt, mockNow);
  central_atualizar(dt, mockNow);
  gfx_novo_quadro();
  glViewport(0, 0, W, H);
  glClearColor(0, 0, 0, 1);
  glClear(GL_COLOR_BUFFER_BIT);
  /* O quadro parado do video (a arte da prancha, em cover). */
  gfx_tex_aspect_atual = 1280.0f / 720.0f;
  gfx_card_forcar_cover_atual = 1.0f;
  gfx_rect((GfxRect){ 0, 0, W, H }, texQuadro, GFX_CARD, 0, 0, 0, 0.0f, 1, 1, 1, 1);
  gfx_card_forcar_cover_atual = 0.0f;
  gfx_tex_aspect_atual = 0.0f;
  player_desenhar(mockNow);
  central_desenhar(mockNow);
  plrilha_desenhar(mockNow);
  SDL_GL_SwapWindow(win);
}

static void escrever(const char *dir, const char *nome, const char *txt) {
  char p[1024];
  (void)p;
  FILE *f;
  snprintf(p, sizeof p, "%s/%s", dir, nome);
  f = fopen(p, "w");
  assert(f);
  fputs(txt, f);
  fclose(f);
}

static void fixture(void) {
  static const char *nomes[4] = { "Adam Scott", "Britt Lower", "Zach Cherry", "John Turturro" };
  static const char *papeis[4] = { "Mark S.", "Helly R.", "Dylan G.", "Irving B." };
  static const char *coms[6] = {
    "Ritmo lento no começo, mas o episódio cresce até o fim e deixa tudo no ar para o próximo.",
    "A cena da festa de waffles me fez voltar duas vezes. Melhor episódio da temporada até agora, com um final certeiro.",
    "Irving e Burt roubam o episódio inteiro. Que dupla.",
    "A trilha nesse episódio é absurda, principalmente no corredor.",
    "Helly finalmente toma uma decisão e muda o jogo dentro da Lumon.",
    "Cada detalhe do cenário conta alguma coisa sobre a empresa." };
  static const char *autores[6] = { "nina.r", "marcus.l", "joaop", "camila.t", "rafa_s", "dudu" };
  CatItem c;
  CatEp eps[5];
  PcComentario pc[6];
  NesteElenco ne;
  memset(&c, 0, sizeof c);
  snprintf(c.imdb, sizeof c.imdb, "tt11280740");
  snprintf(c.tipo, sizeof c.tipo, "series");
  snprintf(c.titulo, sizeof c.titulo, "Severance");
  snprintf(c.meta, sizeof c.meta, "2022 · Drama · 16");
  c.temporada = 1;
  c.episodio = 4;
  snprintf(c.nomeEpisodio, sizeof c.nomeEpisodio, "The You You Are");
  for (int i = 0; i < 4; i++) {
    snprintf(c.elenco[i].nome, sizeof c.elenco[i].nome, "%s", nomes[i]);
    snprintf(c.elenco[i].papel, sizeof c.elenco[i].papel, "%s", papeis[i]);
  }
  c.nElenco = 4;
  /* Quadro e logo pelo caminho do app (artehero_url / artehero_logo_sessao). */
  snprintf(c.backdrop, sizeof c.backdrop, "%s", heroPath);
  snprintf(c.logo, sizeof c.logo, "%s", logoPath);
  cat_definir(&c, 1);
  memset(eps, 0, sizeof eps);
  for (int i = 0; i < 5; i++) {
    eps[i].temporada = 1;
    eps[i].episodio = i + 1;
    snprintf(eps[i].duracao, sizeof eps[i].duracao, "57 min");
    snprintf(eps[i].nome, sizeof eps[i].nome, "Episódio %d", i + 1);
    snprintf(eps[i].data, sizeof eps[i].data, "2022");
  }
  snprintf(eps[3].nome, sizeof eps[3].nome, "The You You Are");
  snprintf(eps[3].sinopse, sizeof eps[3].sinopse, "%s",
           "O eu externo de Mark descobre mais sobre Petey. A rebelião de Helly ganha força e uma sessão de bem-estar abala Irving.");
  eps[3].notaImdb = 86;
  eps[3].nota = 81;
  cat_definir_episodios(0, eps, 5);
  memset(pc, 0, sizeof pc);
  for (int i = 0; i < 6; i++) {
    snprintf(pc[i].texto, sizeof pc[i].texto, "%s", coms[i]);
    snprintf(pc[i].autor, sizeof pc[i].autor, "%s", autores[i]);
    snprintf(pc[i].lingua, sizeof pc[i].lingua, "pt");
    pc[i].nota = i == 1 ? 9 : 8;
    pc[i].curtidas = i == 1 ? 214 : 40 + i;
  }
  pausacom_shot(c.imdb, 1, 4, pc, 6);
  memset(&ne, 0, sizeof ne);
  ne.n = 1;
  snprintf(ne.p[0].nome, sizeof ne.p[0].nome, "Yul Vazquez");
  neste_shot(c.imdb, 1, 4, &ne);

  player_abrir(0, NULL);
  player_definir_episodio(1, 4);
  player_erro_fonte();
  player_limpar_erro_fonte();
  {
    VideoSimulacao v;
    memset(&v, 0, sizeof v);
    v.largura = 3840; v.altura = 2160; v.aceita = 1; v.pronto = 1; v.tocando = 0;
    v.duracao = 3430.0; v.pos = 1122.0; v.bufferFim = 1785.0;
    video_simular(&v);
  }
  player_shot_tocou("fixture://severance-s01e04.mkv", 1122.0, 3430.0);
  player_shot_video(1);
  player_shot_quadro_cru(1);
  intro_shot_definir(NULL, 0);
  parental_shot(NULL, NULL, 0);
  /* Tres engasgos nos ultimos 2 minutos (o Nuvio Sense do painel). */
  player_shot_engasgos(mockNow, 3);
  /* Sete capitulos (os cortes da barra da prancha: x 193/476/735/1105/1396/1745). */
  {
    static const double ini[7] = { 0.0, 192.6, 754.0, 1268.0, 2003.0, 2580.0, 3273.0 };
    MkvCap caps[7];
    memset(caps, 0, sizeof caps);
    for (int i = 0; i < 7; i++) {
      caps[i].inicio = ini[i];
      snprintf(caps[i].nome, sizeof caps[i].nome, "Capítulo %d", i + 1);
    }
    player_shot_capitulos(mockNow, caps, 7, 0, 0);
  }
}

int main(int argc, char **argv) {
  const char *dir = argc > 1 ? argv[1] : "/tmp/fluxo05-lote6-pausa";
  const char *dados = getenv("NUVIO_DADOS"), *assets = getenv("NUVIO_SHOT_ASSETS");
  int vidro = !getenv("NUVIO_SHOT_VIDRO") || atoi(getenv("NUVIO_SHOT_VIDRO"));
  int reduzido = getenv("NUVIO_SHOT_REDUZIDO") && atoi(getenv("NUVIO_SHOT_REDUZIDO"));
  char p[1024];
  (void)p;
  assert(dados && dados[0] && assets && assets[0]);
  mkdir(dir, 0755);
  escrever(dados, "ajustes.txt",
           "idioma 0\nidiomaAutoLocal 0\nescalaTextoLocal 2\nescalaTextoVersaoLocal 1\n"
           "relogioTelaLocal 0\nseekrLocal 0\nseekrFitaLocal 0\nmarcarCenaLocal 0\noQuePerdiLocal 0\n"
           "pausaElencoLocal 0\nnotaEpisodio 3\nchaptersKindsLocal 7\n");
  /* Os ajustes do painel sao por perfil (ajustes-p<N>.txt); 0 = Ligado. */
  escrever(dados, "ajustes-p1.txt",
           "marcarCenaLocal 0\noQuePerdiLocal 0\npausaElencoLocal 0\nnotaEpisodio 3\nchaptersKindsLocal 7\n");
  escrever(dados, "gemini.txt", "AIzaSyTestKeyForLote6PausaCapture\n");
  escrever(dados, "perfis.txt", "1\t0\t1\t0\t#2E7CF6\tAna\t\t\t0\n");
  escrever(dados, "perfil.txt", "1\n");
  {
    /* Uma cena marcada (o ponto da prancha em x 1246 = 2283 s). */
    MarcaCena mc[1] = {
      { "tt11280740", 's', 1, 4, 2283, 3430, 1700000100LL },
    };
    char buf[512];
    marcacena_serializar(mc, 1, buf, sizeof buf);
    escrever(dados, "cenas_1.txt", buf);
  }
  dados_iniciar("deploy/app/art");
  assert(SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER) == 0);
  IMG_Init(IMG_INIT_PNG | IMG_INIT_JPG);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_ES);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 0);
  SDL_Window *win = SDL_CreateWindow("Fluxo 05 Lote 6 V-20", 0, 0, W, H, SDL_WINDOW_OPENGL | SDL_WINDOW_SHOWN);
  assert(win);
  assert(SDL_GL_CreateContext(win));
  SDL_GL_SetSwapInterval(0);
  glViewport(0, 0, W, H);
  gfx_tamanho_alvo(W, H);
  layout_tela_definir(W, H);
  assert(gfx_iniciar());
  assert(txt_iniciar("deploy/app", 1));
  tex_iniciar(64);
  gfx_icones_dir("deploy/app/art");
  badges_carregar("deploy/app/art");
  extras_carregar("deploy/app/art");
  ajustes_dir(dados);
  ajustes_iniciar();
  ajustes_teste_vidro_env();
  ajustes_definir_vidro(vidro);
  gpun_definir_nivel(0);
  gfx_escala_txt_definir(1.0f);
  gfx_escala_ui_definir(1.0f);
  if (reduzido) anim_politica_reduzida = 1;
  perfis_carregar_ativo();
  assert(ajustes_idioma() == 0);
  {
    struct tm lt;
    time_t t = time(NULL);
    localtime_r(&t, &lt);
    lt.tm_hour = 21; lt.tm_min = 20; lt.tm_sec = 0;
    plrilha_shot_hora(mktime(&lt));
  }
  snprintf(heroPath, sizeof heroPath, "%s/componentes2.lib-assets-2/f01/severance-hero.jpg", assets);
  texQuadro = carregarTex(heroPath);
  snprintf(logoPath, sizeof logoPath, "%s/componentes2.lib-assets-2/f01/severance-logo.png", assets);
  fixture();

  /* Pausado pelo player: os controles saem e o painel sobe 4 s depois. */
  player_shot_estado(mockNow, 1122.0f, 3430.0f, 0, PLR_PLAY, 0, 0);
  player_shot_esconder();
  for (int f = 0; f < 25; f++) {
    quadro(win, 0.2f);   /* 5 s parado */
    if (f == 10 && getenv("NUVIO_SHOT_PRE")) salvar(dir, "pre");
  }
  assert(pausao_visivel());
  if (getenv("NUVIO_SHOT_VM14")) {
    /* VM14 sSEaT: a subida quadro a quadro (16 ms) a partir do quadro em que o
     * painel fica visivel, a trava das setas (100 ms) e a saida. */
    SDL_Event ev;
    int f, t0 = -1;
    pausao_dispensar();
    for (f = 0; f < 19; f++) quadro(win, 0.2f);   /* 3,8 s: ainda nao subiu */
    for (f = 0; f < 120; f++) {
      quadro(win, 0.016f);
      if (t0 < 0 && pausao_visivel()) t0 = f;
      if (t0 >= 0) {
        int ms = (f - t0) * 16;
        printf("[vm14] abre t=%d a=%.3f y=%.1f\n", ms, pausao_shot_anim(), pausao_shot_sobe());
        if (ms == 48) {
          memset(&ev, 0, sizeof ev);
          ev.type = SDL_KEYDOWN; ev.key.keysym.sym = SDLK_RIGHT;
          printf("[vm14] seta t=48 -> %d (INTERNO=%d, foco=%d)\n", pausao_evento(&ev), PAUSAO_INTERNO, pausao_shot_acao());
        }
        if (ms == 96) salvar(dir, vidro ? "VM14-abrindo-vidro" : "VM14-abrindo-solido");
        if (ms >= 320) break;
      }
    }
    pausao_dispensar();
    for (f = 0; f < 16; f++) {
      quadro(win, 0.016f);
      printf("[vm14] fecha t=%d a=%.3f y=%.1f\n", (f + 1) * 16, pausao_shot_anim(), pausao_shot_sobe());
    }
    pausao_activity();
    for (f = 0; f < 25; f++) quadro(win, 0.2f);
  }
  /* O 2o comentario do rodizio (6,5 s cada), fora do fade. */
  for (int f = 0; f < 40; f++) quadro(win, 0.2f);
  for (int f = 0; f < 20; f++) quadro(win, 1.0f / 60.0f);
  assert(pausao_visivel());
  salvar(dir, vidro ? "fNfB1" : "GRQrG");
  return 0;
}
