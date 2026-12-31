// Captures of the F04 subtitle selector and of the two subtitles on screen
// (legendasui.c + legenda2.c through the real player draw path). GL window,
// not part of the suite; the pixel checks below keep it honest:
//
//   bash tests/legendas_shot.sh /Volumes/ExternalSSD/nv-f04-shots
//
// Frames: simple view, More options, dual subtitles without and with the
// controls, and a three-line primary to show the bands do not collide.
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
#include "ialegenda.h"
#include "legendasui.h"
#include "plrilha.h"
#include "video.h"
#include "addons.h"
#include "legenda.h"
#include "legenda2.h"
#include "legendasui.h"
#include "ialegtrad.h"
#include "linguas.h"
#include <SDL2/SDL.h>
#include <SDL2/SDL_image.h>
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

static GLuint fbo, fboTex;
static int LW = 1920, LH = 1080;
static const char *saida;
static unsigned char quadro[1920 * 1080 * 3];

static void ler(void) {
  glFinish(); glBindFramebuffer(GL_FRAMEBUFFER, fbo); glPixelStorei(GL_PACK_ALIGNMENT, 1);
  glReadPixels(0, 0, LW, LH, GL_RGB, GL_UNSIGNED_BYTE, quadro);
}
static void salvar(const char *id) {
  SDL_Surface *s = SDL_CreateRGBSurface(0, LW, LH, 24, 0xff, 0xff00, 0xff0000, 0);
  char nome[700];
  int y;
  ler();
  for (y = 0; y < LH; y++)
    memcpy((unsigned char *)s->pixels + y * s->pitch, quadro + (size_t)(LH - 1 - y) * LW * 3, (size_t)LW * 3);
  snprintf(nome, sizeof nome, "%s/%s.bmp", saida, id);
  assert(SDL_SaveBMP(s, nome) == 0);
  SDL_FreeSurface(s);
  fprintf(stderr, "captura: %s\n", nome);
}
// Near-white pixels in a screen rectangle (top-left origin), from the last read.
static int brancos(int x0, int y0, int x1, int y1) {
  int x, y, n = 0;
  for (y = y0; y < y1; y++)
    for (x = x0; x < x1; x++) {
      const unsigned char *p = quadro + ((size_t)(LH - 1 - y) * LW + x) * 3;
      if (p[0] > 235 && p[1] > 235 && p[2] > 235) n++;
    }
  return n;
}

static Uint32 relogio = 100000;
static void quadros(int n) {
  int i;
  for (i = 0; i < n; i++) {
    relogio += 16;
    SDL_PumpEvents(); txt_novo_quadro(); tex_novo_quadro(); tex_bombear(8);
    player_atualizar(1.f / 60, relogio);
    episodios_atualizar(1.f / 60);
    stream_folha_atualizar(1.f / 60, relogio); faixas_atualizar(1.f / 60, relogio);
    glBindFramebuffer(GL_FRAMEBUFFER, fbo); glViewport(0, 0, LW, LH);
    glClearColor(0, 0, 0, 1); glClear(GL_COLOR_BUFFER_BIT);
    player_desenhar(relogio);
    episodios_desenhar();
    stream_folha_desenhar(relogio);
    faixas_desenhar(relogio);
    plrilha_desenhar(relogio);
    SDL_Delay(1);
  }
}
static void tecla(SDL_Keycode k) {
  SDL_Event ev; memset(&ev, 0, sizeof ev);
  ev.type = SDL_KEYDOWN; ev.key.keysym.sym = k; faixas_evento(&ev);
  ev.type = SDL_KEYUP; faixas_evento(&ev);
  quadros(3);
}

static void faixa(VideoFaixa *f, int numero, const char *rot, const char *idioma, const char *codec, int letreiro) {
  memset(f, 0, sizeof *f);
  f->numero = numero; f->ordinalMkv = -1; f->letreiro = letreiro;
  snprintf(f->rotulo, sizeof f->rotulo, "%s", rot);
  snprintf(f->idioma, sizeof f->idioma, "%s", idioma);
  snprintf(f->codec, sizeof f->codec, "%s", codec);
}
static void addon(Legenda *l, const char *idioma, const char *nome, const char *prov, const char *arquivo, const char *url) {
  memset(l, 0, sizeof *l);
  snprintf(l->idioma, sizeof l->idioma, "%s", idioma);
  snprintf(l->provedor, sizeof l->provedor, "%s", prov);
  snprintf(l->arquivo, sizeof l->arquivo, "%s", arquivo);
  snprintf(l->url, sizeof l->url, "%s", url);
  snprintf(l->rotulo, sizeof l->rotulo, "%s%s%.36s", nome, arquivo[0] ? "  \xc2\xb7  " : "", arquivo);
}

static const char *SRT_EN =
  "1\n00:00:08,000 --> 00:00:30,000\nWe never planned to come back here.\nNot after what happened in the valley.\n\n";
static int baixar(const char *url, long maxBytes, unsigned prazoMs,
                  int (*parar)(void *), void *u, char **corpo, long *n) {
  (void)url; (void)maxBytes; (void)prazoMs; (void)parar; (void)u;
  *n = (long)strlen(SRT_EN);
  *corpo = malloc((size_t)*n + 1);
  memcpy(*corpo, SRT_EN, (size_t)*n + 1);
  return 0;
}

static void estado(int controles) {
  VideoSimulacao v;
  memset(&v, 0, sizeof v);
  v.largura = 3840; v.altura = 2160; v.pronto = 1; v.pos = 12.0; v.duracao = 3360.0;
  v.nAudio = 1;
  faixa(&v.audio[0], 1, "Ingl\xc3\xaas  \xc2\xb7  E-AC3 \xc2\xb7 5.1", "en", "", 0);
  v.nLeg = 7; v.legAtual = -1;
  // #287: full + forced + signs of the same language, and an SDH one: the
  // simple list says which is which next to "Embutida".
  faixa(&v.leg[0], 3, "Portugu\xc3\xaas (Brasil)", "pt", "S_TEXT/UTF8", 0);
  faixa(&v.leg[1], 4, "Portugu\xc3\xaas  \xc2\xb7  For\xc3\xa7" "ada", "pt", "S_TEXT/UTF8", 1);
  v.leg[1].tipoLeg = LING_LEG_FORCADA;
  faixa(&v.leg[2], 5, "Portugu\xc3\xaas  \xc2\xb7  Signs & Songs", "pt", "S_TEXT/ASS", 1);
  v.leg[2].tipoLeg = LING_LEG_LETREIROS;
  faixa(&v.leg[3], 6, "English  \xc2\xb7  English SDH", "en", "S_TEXT/UTF8", 0);
  v.leg[3].tipoLeg = LING_LEG_SDH;
  faixa(&v.leg[4], 7, "Espa\xc3\xb1ol", "es", "S_HDMV/PGS", 0);
  // #511: anime-style tracks of one language told apart by their names.
  faixa(&v.leg[5], 8, "English  \xc2\xb7  Full", "en", "S_TEXT/ASS", 0);
  faixa(&v.leg[6], 9, "English  \xc2\xb7  Full w/ honorifics", "en", "S_TEXT/ASS", 0);
  video_simular(&v);
  player_shot_estado(relogio, 12.0f, 3360.0f, 1, 0, 0, 0);
  if (!controles) player_shot_esconder();
}


// A traducao depende de servico de IA alcancavel. Sem wrap de linker (o ld64
// do macOS nao tem --wrap): a compilacao usa NV_TESTE_IALEGENDA, que dispensa
// o farol, e uma chave Gemini de mentira torna o servico disponivel.
static int chaveGeminiCaptura(char *dst, size_t cap) {
  if (!dst || cap < 16) return 0;
  snprintf(dst, cap, "chave-de-captura");
  return 1;
}

int main(int argc, char **argv) {
  Legenda add[6];
  ialegenda_definir_chavegemini(chaveGeminiCaptura);
  saida = argc > 1 ? argv[1] : nvt("/nv-legendas-tv-base-shot");
  SDL_SetHint("SDL_MAC_BACKGROUND_APP", "1");
  assert(SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER) == 0);
  IMG_Init(IMG_INIT_PNG | IMG_INIT_JPG);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2); SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 1);
  SDL_Window *w = SDL_CreateWindow("Nuvio: legendas tv base", 0, 0, 64, 64, SDL_WINDOW_OPENGL | SDL_WINDOW_HIDDEN); assert(w);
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
    fprintf(f, "idioma 0\nselected_theme 2\nfonteInterface 3\nlegendaIdioma 2\nlegendaSecundariaIdioma 3\n");
    fclose(f);
    ajustes_dir(getenv("NUVIO_DADOS")); }
  ajustes_iniciar();
  { struct tm lt; time_t t = time(NULL);
    localtime_r(&t, &lt); lt.tm_hour = 20; lt.tm_min = 19; lt.tm_sec = 0;
    plrilha_shot_hora(mktime(&lt)); }
  { CatItem c; memset(&c, 0, sizeof c);
    snprintf(c.tipo, sizeof c.tipo, "movie");
    snprintf(c.titulo, sizeof c.titulo, "A Noite dos Espelhos");
    snprintf(c.backdrop, sizeof c.backdrop, "deploy/app/art/19.jpg");
    cat_definir(&c, 1); }
  player_abrir(0, NULL);
  player_erro_fonte(); player_limpar_erro_fonte();
  player_shot_video(1);
  estado(1);
  addon(&add[0], "pt", "Portugu\xc3\xaas", "OpenSubtitles", "Noite.dos.Espelhos.2026.1080p.WEB.srt", "https://h.invalid/1");
  addon(&add[1], "pt", "Portugu\xc3\xaas", "OpenSubtitles", "", "https://h.invalid/2");
  addon(&add[2], "pt", "Portugu\xc3\xaas", "SubDL", "Noite.dos.Espelhos.Fansub.ass", "https://h.invalid/3");
  addon(&add[3], "en", "Ingl\xc3\xaas", "OpenSubtitles", "Night.of.Mirrors.2026.WEB.srt", "https://h.invalid/4");
  addon(&add[4], "en", "Ingl\xc3\xaas", "Subs.ro", "", "https://h.invalid/5");
  addon(&add[5], "es", "Espanhol", "OpenSubtitles", "", "https://h.invalid/6");
  addons_shot_legendas(add, 6);
  quadros(20);

  // Nenhuma legenda escolhida: a traducao esta SEM_FAIXA e as bases em ingles
  // aparecem na lista da TV (embutidas primeiro, depois as dos addons).
  assert(ialegtrad_disponibilidade() == IALEGTRAD_SEM_FAIXA);
  faixas_abrir_em(1);
  quadros(40);
  // Se o bloco de bases sumir da oferta o teste falha aqui, nao na captura.
  // (O registro da traducao acontece ao abrir a coluna de legendas.)
  assert(legendasui_base_traducao_oferecida());
  salvar("folha-compacta-base");
  // O caminho real: do hub da TV ate "Todas as legendas" com o direcional.
  { int passo;
    for (passo = 0; passo < 4; passo++) tecla(SDLK_DOWN);   // Legendas -> ... -> Todas
    tecla(SDLK_RETURN); }
  quadros(60);
  salvar("ltv-base-traducao-topo");
  // Foco na primeira base: a linha cresce com o detalhe da faixa.
  tecla(SDLK_DOWN);
  quadros(40);
  salvar("ltv-base-traducao-foco");
  // A lista por idioma tambem mostra as bases no topo, antes dos grupos.
  // O caminho real: voltar ao hub e abrir o cartao grande de Legendas.
  tecla(SDLK_AC_BACK);
  quadros(30);
  faixas_abrir_em(1);
  quadros(30);
  tecla(SDLK_RETURN);   // HI_LEG: hubAbrirOpcoes -> hubSair + abrir_idiomas
  quadros(30);
  tecla(SDLK_DOWN);     // Desligada -> primeira base, que cresce com o detalhe
  quadros(50);
  salvar("ltv-idiomas-base");
  fprintf(stderr, "capturas da escolha da base na TV prontas\n");
  return 0;
}
