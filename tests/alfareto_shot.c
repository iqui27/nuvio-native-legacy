// PARA OLHO HUMANO: o player de verdade (player.c) sobre video, pelo caminho do laco de main.c, com
// a correcao do alfa em dobro (src/alfareto.h) desligada e ligada. A janela e lida com o alfa e a
// tela da TV e simulada pelo modelo medido na C9: ela multiplica a cor pelo alfa de novo e soma o
// video. Sai cada imagem inteira e duas folhas por cena (inteira e ampliada).
//   bash tests/alfareto_shot.sh <pasta de saida>
// As cenas sao as de player_glass_shot.c; aqui muda so quem abre e fecha o quadro.
#include "video.h"
// Toda cena aqui tem video no ar: as de player_glass_shot.c com `pronto` em 0 abririam sem o furo.
static void videoNoAr(const VideoSimulacao *v) { VideoSimulacao c = *v; c.pronto = 1; video_simular(&c); }
#define video_simular(v) videoNoAr(v)
#define main glass_main
#include "player_glass_shot.c"
#undef main
#include "assrender.h"
#include "gpunivel.h"
#include "imgsub.h"
#include "layout.h"
#include "legenda.h"
#include <SDL2/SDL_ttf.h>
#include <math.h>

static void (*corpo)(void);
static unsigned char pixels[1920 * 1080 * 4];

static void doPlayer(void) {
  player_desenhar(relogio);
  faixas_desenhar(relogio);
  plrilha_desenhar(relogio);
}
// As duas legendas que o app desenha, com as funcoes que player_desenhar chama: ASS e PGS.
static void comLegenda(void) {
  player_desenhar(relogio);
  assrender_definir_layout(0, 0, NV_TELA_W, NV_TELA_H, 1920, 1080, 1.0);
  assrender_desenhar(5.0, 0, 1.0f, 0, 0, NV_TELA_W, NV_TELA_H);
  imgsub_desenhar(5.0, 0, 0, NV_TELA_W, NV_TELA_H, 1.0f);
  plrilha_desenhar(relogio);
}
// O trailer em tela cheia, e o do hero da Home no meio da fusao (home.c: a arte, o furo parcial).
static void comTrailer(void) {
  gfx_furo((GfxRect){ 0, 0, NV_TELA_W, NV_TELA_H });
  trailer_osd_desenhar("Trailer", 1.0f);
}
static void comFusao(void) {
  GfxRect t = { 0, 0, NV_TELA_W, NV_TELA_H };
  arteCheia("", 0);
  gfx_furo_alfa(t, .6f);
  gfx_veu_css(t, 2, 1, .7f, .8f);
  gfx_veu_css(t, 0, 1, .55f, .9f);
  for (int i = 0; i < 4; i++) {
    GfxRect l = { 96 + 230.0f * i, 820, 210, 56 };
    gfx_cor(l, gfx_raio_px(l, 28), 1, 1, 1, i ? .16f : .92f);
    txt_desenhar_alpha(txt_linha(TXT_ILHA_NOME, i ? "Mais detalhes" : "Assistir", i ? 255 : 20, i ? 255 : 20, i ? 255 : 20, 255),
                       l.x + 28, l.y + 14, 1);
  }
}
// O trailer atras da pagina de titulo (detail.c: o furo e a vinheta com alfa por cima).
static void comDetalhe(void) {
  GfxRect t = { 0, 0, NV_TELA_W, NV_TELA_H };
  gfx_furo(t);
  gfx_rect(t, 0, GFX_DETALHE, ajustes_detalhe_veu(), 1, 0, 0, 0, 0, 0, 1);
  txt_desenhar_alpha(txt_linha(TXT_ILHA_NOME, "Trailer atr\xc3\xa1s da p\xc3\xa1gina de t\xc3\xadtulo", 255, 255, 255, 255), 96, 700, .8f);
  gfx_cor((GfxRect){ 96, 780, 300, 64 }, .5f, 1, 1, 1, .92f);
  gfx_cor((GfxRect){ 420, 780, 300, 64 }, .5f, 1, 1, 1, .16f);
}
static void quadro(void) {
  relogio += 16;
  SDL_PumpEvents(); txt_novo_quadro(); tex_novo_quadro(); gfx_novo_quadro(); tex_bombear(8);
  player_atualizar(1.f / 60, relogio);
  faixas_atualizar(1.f / 60, relogio);
  gfx_sem_recorte();
  gpun_alfa_video(1);
  gpun_quadro_inicio();
  glClearColor(0, 0, 0, 1); glClear(GL_COLOR_BUFFER_BIT);
  corpo();
  gpun_quadro_fim();
  SDL_Delay(1);
}
// Os "videos": uma arte clara, uma media e uma escura do proprio pacote.
static const struct { const char *nome, *arte, *rotulo; } VIDEO[3] = {
  { "claro", "deploy/app/art/01.jpg", "claro" },
  { "medio", "deploy/app/art/22.jpg", "m\xc3\xa9" "dio" },
  { "escuro", "deploy/app/art/29.jpg", "escuro" } };
enum { LARG = 1920, ALT = 1080 };
static SDL_Surface *video[3], *tv[3][2];
static TTF_Font *fonteFolha;

static SDL_Surface *nova(int w, int h) {
  SDL_Surface *s = SDL_CreateRGBSurfaceWithFormat(0, w, h, 32, SDL_PIXELFORMAT_RGBA32);
  assert(s); SDL_FillRect(s, NULL, SDL_MapRGB(s->format, 24, 24, 26));
  return s;
}
static void videos(void) {
  assert(TTF_Init() == 0 || TTF_WasInit());
  fonteFolha = TTF_OpenFont("deploy/app/fonts/InterDisplay-Regular.ttf", 30); assert(fonteFolha);
  for (int v = 0; v < 3; v++) {
    SDL_Surface *b = IMG_Load(VIDEO[v].arte), *c;
    assert(b); c = SDL_ConvertSurfaceFormat(b, SDL_PIXELFORMAT_RGBA32, 0); assert(c);
    SDL_SetSurfaceBlendMode(c, SDL_BLENDMODE_NONE);
    video[v] = nova(LARG, ALT);
    assert(!SDL_SoftStretchLinear(c, NULL, video[v], NULL));
    SDL_FreeSurface(b); SDL_FreeSurface(c);
    for (int k = 0; k < 2; k++) tv[v][k] = nova(LARG, ALT);
  }
}
// A tela da C9 para a janela lida em `pixels`. `certo` (so sem a correcao): o que devia aparecer.
static void comporTela(int liga) {
  static unsigned char devia[3][LARG * ALT * 3];
  for (int v = 0; v < 3; v++) {
    double soma = 0; int pior = 0;
    for (int y = 0; y < ALT; y++) {
      const unsigned char *p = pixels + (size_t)(ALT - 1 - y) * LARG * 4;
      const unsigned char *f = (unsigned char *)video[v]->pixels + y * video[v]->pitch;
      unsigned char *d = (unsigned char *)tv[v][liga]->pixels + y * tv[v][liga]->pitch, *q = devia[v] + y * LARG * 3;
      for (int x = 0; x < LARG; x++, p += 4, f += 4, d += 4, q += 3) {
        float a = p[3] / 255.0f;
        for (int k = 0; k < 3; k++) {
          float fundoTv = (1 - a) * f[k], erro;
          if (!liga) q[k] = (unsigned char)SDL_min(255.0f, p[k] + fundoTv + .5f);
          d[k] = (unsigned char)SDL_min(255.0f, a * p[k] + fundoTv + .5f);
          erro = fabsf((float)d[k] - q[k]); soma += erro; if (erro > pior) pior = (int)erro;
        }
        d[3] = 255;
      }
    }
    printf("  video %-6s %-9s distancia do certo: media %.3f, pior %d (de 255)\n", VIDEO[v].nome, liga ? "corrigido" : "hoje",
           soma / (LARG * ALT * 3.0), pior);
    if (liga) assert(pior <= 2);
  }
}
static void escrever(SDL_Surface *s, const char *t, int x, int y) {
  SDL_Surface *l = TTF_RenderUTF8_Blended(fonteFolha, t, (SDL_Color){ 235, 235, 235, 255 });
  assert(l); SDL_BlitSurface(l, NULL, s, &(SDL_Rect){ x, y, l->w, l->h }); SDL_FreeSurface(l);
}
// O pedaco de 480x270 em que o antes e o depois mais diferem.
static SDL_Rect maisDiferente(const SDL_Surface *a, const SDL_Surface *b) {
  enum { B = 30, NX = LARG / B, NY = ALT / B, CW = 480 / B, CH = 270 / B };
  static long bloco[NY][NX];
  long melhor = -1;
  SDL_Rect r = { 0, 0, 480, 270 };
  memset(bloco, 0, sizeof bloco);
  for (int y = 0; y < ALT; y++) for (int x = 0; x < LARG * 4; x++)
    bloco[y / B][x / 4 / B] += abs(((unsigned char *)a->pixels)[y * a->pitch + x] - ((unsigned char *)b->pixels)[y * b->pitch + x]);
  for (int y = 0; y + CH <= NY; y++) for (int x = 0; x + CW <= NX; x++) {
    long t = 0;
    for (int k = 0; k < CW * CH; k++) t += bloco[y + k / CW][x + k % CW];
    if (t > melhor) { melhor = t; r.x = x * B; r.y = y * B; }
  }
  return r;
}
enum { FAIXA = 52, LINHA = FAIXA + 540 };
static void gravarCena(const char *id, int n) {
  SDL_Surface *folha[2] = { nova(LARG, 3 * LINHA), nova(LARG, 3 * LINHA) };   // inteira e ampliada
  char nome[800];
  printf("%s\n", id);
  for (int liga = 0; liga < 2; liga++) {
    setenv("NUVIO_ALFA_RETO", liga ? "1" : "0", 1);
    gpun_alfa_reler();
    for (int i = 0; i < (liga ? 2 : n); i++) quadro();
    glReadPixels(0, 0, LARG, ALT, GL_RGBA, GL_UNSIGNED_BYTE, pixels);
    assert(glGetError() == GL_NO_ERROR && gfx_reto_feito == liga);
    comporTela(liga);
  }
  SDL_Rect perto = maisDiferente(tv[0][0], tv[0][1]);
  for (int v = 0; v < 3; v++) for (int k = 0; k < 2; k++) {
    char rotulo[120];
    snprintf(nome, sizeof nome, "%s/%s--video-%s--%s.jpg", saida, id, VIDEO[v].nome, k ? "2-depois" : "1-antes");
    assert(!IMG_SaveJPG(tv[v][k], nome, 93));
    SDL_SetSurfaceBlendMode(tv[v][k], SDL_BLENDMODE_NONE);
    snprintf(rotulo, sizeof rotulo, "%s \xc2\xb7 v\xc3\xad" "deo %s", k ? "Depois (corrigido)" : "Antes (como sai hoje na LG)", VIDEO[v].rotulo);
    for (int z = 0; z < 2; z++) {
      SDL_Rect r = { k * LARG / 2, v * LINHA + FAIXA, LARG / 2 - 4, 540 };
      assert(!SDL_SoftStretchLinear(tv[v][k], z ? &perto : NULL, folha[z], &r));
      escrever(folha[z], rotulo, r.x + 16, r.y - 44);
    }
  }
  for (int z = 0; z < 2; z++) {
    snprintf(nome, sizeof nome, "%s/%s-%s.jpg", saida, z ? "AMPLIADA" : "FOLHA", id);
    assert(!IMG_SaveJPG(folha[z], nome, 95));
    SDL_FreeSurface(folha[z]);
  }
}
static void filmeNoAr(const CatItem *c) {
  VideoSimulacao v;
  memset(&v, 0, sizeof v);
  v.largura = 3840; v.altura = 2160; v.pronto = 1;
  abrir(c); video_simular(&v);
  player_shot_video(1); player_shot_furo_real();
  for (int i = 0; i < 10; i++) quadro();
}
static void legendas(void) {
  static const char ASS[] =
    "[Script Info]\nPlayResX: 1920\nPlayResY: 1080\n[V4+ Styles]\n"
    "Format: Name, Fontname, Fontsize, PrimaryColour, SecondaryColour, OutlineColour, BackColour, Bold, Italic, Underline, StrikeOut, ScaleX, ScaleY, Spacing, Angle, BorderStyle, Outline, Shadow, Alignment, MarginL, MarginR, MarginV, Encoding\n"
    "Style: D,Inter Display,64,&H00FFFFFF,&H00FFFFFF,&H00000000,&H80000000,0,0,0,0,100,100,0,0,1,3,2,2,80,80,240,1\n"
    "Style: P,Inter Display,54,&H40FFFFFF,&H00FFFFFF,&H00000000,&H80000000,0,0,0,0,100,100,0,0,1,0,0,8,80,80,120,1\n"
    "[Events]\nFormat: Layer, Start, End, Style, Name, MarginL, MarginR, MarginV, Effect, Text\n"
    "Dialogue: 0,0:00:00.00,0:10:00.00,D,,0,0,0,,Legenda ASS com contorno e sombra\n"
    "Dialogue: 0,0:00:00.00,0:10:00.00,P,,0,0,0,,Letreiro ASS a 75%\n";
  PgsQuadro q = { 0 };
  FILE *f = fopen("deploy/app/fonts/InterDisplay-Regular.ttf", "rb");
  static char fonte[4 << 20];
  size_t n;
  unsigned g;
  assert(f); n = fread(fonte, 1, sizeof fonte, f); fclose(f);
  assrender_adicionar_fonte("InterDisplay-Regular.ttf", fonte, n);
  legenda_definir_corpo(ASS);
  g = legenda_geracao();
  // PGS: uma tarja branca a 50% com a borda suave, como o antisserrilhado dos discos.
  q.tela_w = 1920; q.tela_h = 1080; q.n = 1;
  q.obj[0].x = 560; q.obj[0].y = 930; q.obj[0].w = 800; q.obj[0].h = 80;
  q.obj[0].rgba = malloc(800 * 80 * 4);
  for (int i = 0; i < 800 * 80; i++) {
    int x = i % 800, y = i / 800, d = SDL_min(SDL_min(x, 799 - x), SDL_min(y, 79 - y));
    unsigned char *p = q.obj[0].rgba + i * 4;
    p[0] = p[1] = p[2] = 255; p[3] = (unsigned char)(d > 7 ? 128 : d * 16);
  }
  imgsub_por(g, 0, 600, &q);
}

int main(int argc, char **argv) {
  assert(argc == 2);
  saida = argv[1]; material = "vidro"; mock[0] = 0;
  assert(SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER) == 0);
  IMG_Init(IMG_INIT_PNG | IMG_INIT_JPG);
#ifdef NV_LINUX_DESKTOP
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_ES);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2); SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 0);
#endif
  SDL_GL_SetAttribute(SDL_GL_RED_SIZE, 8); SDL_GL_SetAttribute(SDL_GL_GREEN_SIZE, 8);
  SDL_GL_SetAttribute(SDL_GL_BLUE_SIZE, 8); SDL_GL_SetAttribute(SDL_GL_ALPHA_SIZE, 8);
  SDL_Window *w = SDL_CreateWindow("alfareto", 0, 0, 1920, 1080, SDL_WINDOW_OPENGL | SDL_WINDOW_BORDERLESS);
  assert(w && SDL_GL_CreateContext(w));
  SDL_GL_SetSwapInterval(0);
  glPixelStorei(GL_PACK_ALIGNMENT, 1);
  { char c[700]; FILE *f;
    snprintf(c, sizeof c, "%s/ajustes.txt", getenv("NUVIO_DADOS"));
    f = fopen(c, "w"); assert(f); fprintf(f, "idioma 0\nselected_theme 2\n"); fclose(f);
    ajustes_dir(getenv("NUVIO_DADOS")); }
  ajustes_iniciar();
  gpun_iniciar(1920, 1080); gfx_tamanho_alvo(1920, 1080); glViewport(0, 0, 1920, 1080);
  assert(gfx_iniciar() && txt_iniciar("deploy/app", 1)); tex_iniciar(64);
  gfx_icones_dir("deploy/app/art"); badges_carregar("deploy/app/art");
  aplicarMaterialPlayer();
  { struct tm lt; time_t t = time(NULL);
    localtime_r(&t, &lt); lt.tm_hour = 20; lt.tm_min = 19; lt.tm_sec = 0; plrilha_shot_hora(mktime(&lt)); }
  videos();
  titulos();
  filme.logo[0] = serie.logo[0] = 0;   // sem rede: o nome em texto
  corpo = doPlayer;

  filmeNoAr(&filme);
  player_shot_estado(relogio, 4360.0f, 9420.0f, 1, 0, 0, 0);
  gravarCena("1-controles", 60);

  simularFaixas(); player_shot_video(1); player_shot_furo_real();
  player_shot_esconder(); faixas_abrir_em(1);
  gravarCena("2-painel-de-legendas", 90);
  faixas_evento(&(SDL_Event){ .key = { .type = SDL_KEYDOWN, .keysym = { .sym = SDLK_ESCAPE } } });
  for (int i = 0; i < 60; i++) quadro();

  snprintf(serie.sinopse, sizeof serie.sinopse, "Lucy, Maximus e o Ghoul disputam a mesma recompensa no deserto. Cada um tem um motivo para querer a cabe\xc3\xa7" "a que todos est\xc3\xa3o ca\xc3\xa7" "ando.");
  filmeNoAr(&serie);
  player_shot_estado(relogio, 1948.0f, 3360.0f, 0, 0, 0, 0);
  gravarCena("3-pausa", 420);

  filmeNoAr(&filme); player_shot_esconder();
  legendas(); corpo = comLegenda;
  for (int i = 0; i < 60; i++) { quadro(); SDL_Delay(10); }   // o ASS e montado em outro fio
  gravarCena("4-legendas-ass-e-pgs", 30);

  { VideoSimulacao v; memset(&v, 0, sizeof v);
    v.pos = 52; v.duracao = 144; v.bufferFim = 86.4; v.pronto = 1; video_simular(&v); }
  trailer_shot_pausado(1);
  corpo = comTrailer; gravarCena("5-trailer-tela-cheia", 60);
  corpo = comFusao;   gravarCena("6-trailer-na-fusao-da-home", 60);
  corpo = comDetalhe; gravarCena("7-trailer-no-detalhe", 60);
  return 0;
}
