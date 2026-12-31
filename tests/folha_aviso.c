// A folha com o aviso das regras (O27-7). O texto que chega ao desenho e
// guardado: frase inteira, sem nome na frente, e fora dela na reabertura.
//   bash tests/folha_aviso.sh [dir]
#include "text.h"
#include "plrui.h"
#include "plrilha.h"
#include "player.h"
#include <string.h>
#include <stdio.h>
#include <assert.h>

#define FRASE "Suas regras de reprodução automática não aceitaram nenhuma fonte. Escolha uma."

// onde: 'c' linha cortada, 'l' linha, 'b' bloco, 'k' kicker, 'h' cabecalho da ilha.
typedef struct { char onde, s[512]; float larg; int linhas; } Visto;
static Visto visto[2048];
static int nVisto;
static void ver(char onde, const char *s, float larg, int linhas) {
  if (!s || !*s || nVisto >= (int)(sizeof visto / sizeof *visto)) return;
  Visto *v = &visto[nVisto++];
  v->onde = onde; v->larg = larg; v->linhas = linhas;
  snprintf(v->s, sizeof v->s, "%s", s);
}
static int blocoCortado;
static void assert_linhas(int max, int linhas) { if (max > 0 && linhas > max) blocoCortado = 1; }
static TxtLinha probeCorta(TxtEstilo e, const char *s, int r, int g, int b, int a, float w) {
  if (s && strstr(s, "Suas regras")) ver('c', s, w, txt_largura(e, s) <= w ? 1 : 2);
  else ver('c', s, w, 1);
  return txt_linha_corta(e, s, r, g, b, a, w);
}
static TxtLinha probeLinha(TxtEstilo e, const char *s, int r, int g, int b, int a) {
  ver('l', s, 0, 1);
  return txt_linha(e, s, r, g, b, a);
}
static float probeBloco(TxtEstilo e, const char *s, int r, int g, int b, float x, float y,
                        float w, float leading, float alpha, int max) {
  float h = txt_bloco(e, s, r, g, b, x, y, w, leading, 0.0f, 0);
  ver('b', s, w, leading > 0 ? (int)(h / leading + .5f) : 1);
  if (s && strstr(s, "Suas regras")) assert_linhas(max, (int)(h / leading + .5f));
  return txt_bloco(e, s, r, g, b, x, y, w, leading, alpha, max);
}
static float probeKicker(const char *s, float x, float y, int r, int g, int b, float a) {
  float w = plrui_kicker(s, x, y, r, g, b, a);
  ver('k', s, w, 1);
  return w;
}
static void probePedir(const PlrIlhaPedido *p) {
  if (p->direita) ver('h', p->direita, p->w, 1);
  plrilha_pedir(p);
}
static int emPlayer, osdNovoTeste;
int probeAberto(void) { return emPlayer; }
int probeOsd(void) { return osdNovoTeste; }
#define txt_linha_corta probeCorta
#define txt_linha probeLinha
#define txt_bloco probeBloco
#define plrui_kicker probeKicker
#define plrilha_pedir probePedir
#define player_aberto probeAberto
#define player_osd_novo probeOsd
#include "../src/streams.c"
#undef txt_linha_corta
#undef txt_linha
#undef txt_bloco
#undef plrui_kicker
#undef plrilha_pedir
#undef player_aberto
#undef player_osd_novo
#include "ajustes.h"
#include "ilha.h"
#include <SDL2/SDL_image.h>

static Uint32 relogio = 100000;
static GLuint fbo, tex;
static float salaAlta(void) { return 120.0f; }
static void quadro(void) {
  relogio += 16;
  txt_novo_quadro(); tex_novo_quadro(); tex_bombear(8);
  stream_folha_atualizar(.016f, relogio);
  glBindFramebuffer(GL_FRAMEBUFFER, fbo); glViewport(0, 0, 1920, 1080);
  glClearColor(.055f, .065f, .08f, 1); glClear(GL_COLOR_BUFFER_BIT);
  gfx_novo_quadro();
  nVisto = 0;
  stream_folha_desenhar(relogio);
  plrilha_relogio(1, -1);
  plrilha_desenhar(relogio);
}
static void assentar(void) { for (int i = 0; i < 150; i++) quadro(); }
static void foto(const char *dir, const char *nome) {
  SDL_Surface *s = SDL_CreateRGBSurfaceWithFormat(0, 1920, 1080, 32, SDL_PIXELFORMAT_RGBA32);
  unsigned char *p = malloc(1920 * 1080 * 4); assert(s && p);
  glFinish(); glReadPixels(0, 0, 1920, 1080, GL_RGBA, GL_UNSIGNED_BYTE, p);
  for (int y = 0; y < 1080; y++) memcpy((char *)s->pixels + y * s->pitch, p + (1079 - y) * 1920 * 4, 1920 * 4);
  char path[1024]; snprintf(path, sizeof path, "%s/%s.png", dir, nome);
  assert(!IMG_SavePNG(s, path));
  free(p); SDL_FreeSurface(s);
}
static int contem(const char *pedaco) {
  for (int i = 0; i < nVisto; i++) if (strstr(visto[i].s, pedaco)) return 1;
  return 0;
}

int main(int argc, char **argv) {
  assert(argc == 4);
  const char *modo = argv[2];
  int ampliado = atoi(argv[3]);
  emPlayer = 1;
  osdNovoTeste = !strcmp(modo, "player");
  if (!strcmp(modo, "sala")) stream_folha_sala_h = salaAlta;
  if (!strcmp(modo, "antiga")) osdNovoTeste = 0;
  int classica = !strcmp(modo, "classica");
  if (classica) osdNovoTeste = 0;
  SDL_SetHint("SDL_MAC_BACKGROUND_APP", "1");
  assert(!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER)); IMG_Init(IMG_INIT_PNG);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2); SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 1);
  SDL_Window *win = SDL_CreateWindow("folha aviso", 0, 0, 64, 64, SDL_WINDOW_OPENGL | SDL_WINDOW_HIDDEN);
  assert(win && SDL_GL_CreateContext(win)); SDL_GL_SetSwapInterval(0);
  glGenTextures(1, &tex); glBindTexture(GL_TEXTURE_2D, tex);
  glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, 1920, 1080, 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL);
  glGenFramebuffers(1, &fbo); glBindFramebuffer(GL_FRAMEBUFFER, fbo);
  glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, tex, 0);
  assert(glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE);
  gfx_tamanho_alvo(1920, 1080); assert(gfx_iniciar()); assert(txt_iniciar("deploy/app", 1)); assert(tex_iniciar(64));
  gfx_icones_dir("deploy/app/art");
  // Ampliado = "Tamanho da interface" em 115% (a Escala do texto antiga nao tem efeito).
  { char cam[700]; snprintf(cam, sizeof cam, "%s/ajustes.txt", getenv("NUVIO_DADOS"));
    FILE *f = fopen(cam, "w"); assert(f);
    fprintf(f, "idioma 0\nidiomaAutoLocal 0\ntamanhoUiVersaoLocal 2\ntamanhoUiLocal %d\n", ampliado ? 7 : 0); fclose(f); }
  ajustes_dir(getenv("NUVIO_DADOS")); ajustes_iniciar();
  txt_degrau_definir(ajustes_degrau_texto());
  if (classica) assert(ajustes_shot_valor("folhaFonteLocal", 1) && ajustes_folha_classica());
  assert(ampliado ? ajustes_degrau_texto() > 1.1f : ajustes_degrau_texto() < 1.01f);

  Stream v[6] = {0};
  for (int i = 0; i < 6; i++) {
    v[i].altura = 1080; v[i].mp4 = 1; v[i].fileIdx = -1;
    snprintf(v[i].rotulo, sizeof v[i].rotulo, "Torrentio 1080p");
    snprintf(v[i].provedor, sizeof v[i].provedor, "Torrentio");
    snprintf(v[i].arquivo, sizeof v[i].arquivo, "Severance.S01E04.1080p.WEB-DL.%d.mp4", i);
    snprintf(v[i].url, sizeof v[i].url, "https://fixture.invalid/%d.mp4", i);
  }
  stream_definir_alvo("tt1:1:4"); stream_definir_lista(v, 6);
  stream_folha_nome("Severance");
  stream_folha_contexto("T1:E4 · Episodio");
  stream_folha_aviso(FRASE);
  stream_folha_abrir(); assentar();
  char nome[64]; snprintf(nome, sizeof nome, "%s-%s", modo, ampliado ? "ampliado" : "normal");
  foto(argv[1], nome);

  if (getenv("NV_DUMP")) for (int i = 0; i < nVisto; i++) fprintf(stderr, "%c %.0f %s\n", visto[i].onde, visto[i].larg, visto[i].s);
  int inteira = 0, cortada = 0;
  for (int i = 0; i < nVisto; i++) {
    Visto *x = &visto[i];
    if (!strstr(x->s, "Suas regras")) continue;
    // Nem nome na frente, nem sufixo atras, nem no cabecalho da ilha.
    assert(!strcmp(x->s, FRASE));
    assert(x->onde != 'h');
    // Kicker nao tem largura maxima: tem de caber na folha.
    if ((x->onde == 'c' && x->linhas > 1) || (x->onde == 'k' && x->larg > 700.0f)) cortada = 1; else inteira = 1;
  }
  assert(inteira || cortada);
  // Player novo: o cabecalho fica so com o titulo da folha e a frase desce ao rodape.
  if (!strcmp(modo, "player")) {
    assert(!contem(" \xc2\xb7 Suas"));
    for (int i = 0; i < nVisto; i++) if (strstr(visto[i].s, "Suas regras")) assert(visto[i].onde == 'b');
  }
  printf("%s: frase %s\n", nome, cortada || blocoCortado ? "CORTADA" : "inteira");
  if (!ampliado) assert(!cortada && !blocoCortado);

  // Fechar e reabrir por Fontes: a frase some e a linha do episodio volta.
  aberta = 0; for (int i = 0; i < 60; i++) quadro();
  stream_folha_abrir(); assentar();
  assert(!contem("Suas regras"));
  aberta = 0; for (int i = 0; i < 60; i++) quadro();
  stream_folha_contexto("T1:E4 · Episodio"); stream_folha_abrir(); assentar();
  assert(!contem("Suas regras"));
  if (strcmp(modo, "player")) assert(contem("T1:E4"));
  return 0;
}
