// Cinema B · leitura e escrita da resenha (CB-14b A8Tl2, CB-14c ogBNu):
// desenha as duas camadas com resenhas fixas, grava os PNGs 1920 x 1080 e
// confere o foco e a rolagem. Sem rede, perfil nem Trakt (nada e publicado).
// Uso: bash tests/cbresenha_shot.sh <dir de saida>
#include "../src/detail.c"
#include "../src/dados.h"
#include <SDL2/SDL_image.h>
#include <assert.h>

#define W 1920
#define H 1080
static unsigned char px[H][W][4];
static const char *saida;
static const char *JSON =
  "[{\"id\":417593,\"comment\":\"Give it time! This show is a slow burn and I have to admit, it almost lost me a couple of episodes in.\\n\\n[...] Wow, was I wrong.\\n\\n"
  "Adam Scott gives a quiet, wounded performance that grows on you. His scenes with Britt Lower are the emotional core of the season, and the office never stops feeling wrong.\\n\\n"
  "The production design is just as strong: the endless corridors, the green carpet, the break room. Each place says something about the people who work there.\\n\\n"
  "If you loved the first episodes for their mood rather than their plot, this is the show you were hoping for. If you wanted an action series, it will feel slow.\\n\\n"
  "Ben Stiller directs with a patience that rewards you later: shots hold a little longer than comfortable, and the score keeps everything slightly off balance.\\n\\n"
  "The cast around them is just as good. Tramell Tillman makes Milchick funny and frightening in the same scene, and Patricia Arquette plays two people at once without ever winking at the audience.\\n\\n"
  "Season two takes the same ideas further: we see more of the building, more of the outside world, and the questions get sharper instead of louder.\\n\\n"
  "By the last two episodes every small detail from the start comes back with weight. It is long, and some viewers will feel every minute. I didn't.\",\"spoiler\":false,\"replies\":4,\"likes\":124,\"user_rating\":9,\"language\":\"en\",\"created_at\":\"2022-04-26T12:00:00.000Z\",\"user\":{\"username\":\"Cortney\",\"ids\":{\"slug\":\"cortney\"}}},"
  "{\"id\":417594,\"comment\":\"No spoilers here, but the finale is excellent.\",\"spoiler\":false,\"replies\":0,\"likes\":37,\"user_rating\":8,\"language\":\"en\",\"created_at\":\"2022-04-30T12:00:00.000Z\",\"user\":{\"username\":\"mayer\"}},"
  "{\"id\":417595,\"comment\":\"The ending reveals who Ms. Casey really is.\",\"spoiler\":true,\"replies\":1,\"likes\":5,\"user_rating\":0,\"language\":\"en\",\"created_at\":\"2022-05-02T12:00:00.000Z\",\"user\":{\"username\":\"no\"}}]";

static void quadro(void) { txt_novo_quadro(); tex_novo_quadro(); gfx_novo_quadro(); glClearColor(0, 0, 0, 1); glClear(GL_COLOR_BUFFER_BIT); }
static void gravar(const char *nome) {
  char cam[1024];
  gfx_ambiente_descarregar();
  glReadPixels(0, 0, W, H, GL_RGBA, GL_UNSIGNED_BYTE, px);
  SDL_Surface *s = SDL_CreateRGBSurfaceWithFormat(0, W, H, 32, SDL_PIXELFORMAT_ABGR8888);
  for (int y = 0; y < H; y++) memcpy((char *)s->pixels + (size_t)y * s->pitch, px[H - 1 - y], W * 4);
  snprintf(cam, sizeof cam, "%s/%s.png", saida, nome);
  assert(IMG_SavePNG(s, cam) == 0);
  SDL_FreeSurface(s);
  printf("gravado %s\n", cam);
}
static void desenhar(void) {
  int i;
  for (i = 0; i < 40; i++) {   // a mola assenta; icones e fontes chegam do cache
    tex_bombear(12); SDL_Delay(3);
    quadro();
    gfx_cor((GfxRect){ 0, 0, W, H }, 0, .22f, .2f, .18f, 1);
    cbRwDesenhar(1.0f);
  }
}
int main(int argc, char **argv) {
  saida = argc > 1 ? argv[1] : ".";
  SDL_SetHint("SDL_MAC_BACKGROUND_APP", "1");
  assert(!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER));
  SDL_Window *win = SDL_CreateWindow("cbresenha", 0, 0, 64, 64, SDL_WINDOW_OPENGL | SDL_WINDOW_HIDDEN);
  assert(win && SDL_GL_CreateContext(win));
  GLuint alvo, fbo;
  glGenTextures(1, &alvo); glBindTexture(GL_TEXTURE_2D, alvo);
  glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, W, H, 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL);
  glGenFramebuffers(1, &fbo); glBindFramebuffer(GL_FRAMEBUFFER, fbo);
  glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, alvo, 0);
  assert(glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE);
  glViewport(0, 0, W, H);
  gfx_tamanho_alvo(W, H); assert(gfx_iniciar());
  { const char *dir = getenv("NUVIO_TESTE_DIR");
    char aj[64];
    snprintf(aj, sizeof aj, "idioma %d\n", IDIOMA_PT);
    assert(dir); dados_iniciar(dir);
    assert(dados_gravar_leve("ajustes.txt", aj));
    ajustes_dir(dir); }
  assert(!strcmp(idioma_iso(ajustes_idioma()), "pt"));
  assert(txt_iniciar("deploy/app", 1)); tex_iniciar(96);
  gfx_icones_dir("deploy/app/art");
  anim_politica_reduzida = 1; cbDt = 0.016f;

  extras_shot_titulo("tt11280740", NULL, 0, NULL, 0, 0, 0);
  extras_shot_conteudo("tt11280740", JSON, NULL);
  assert(extras_n_comentarios() == 3);
  assert(extras_comentario_id(0) == 417593 && extras_comentario_id(1) == 417594);

  // CB-14b: leitura da primeira resenha, sem rolar.
  cbReFoco = 0; cbRw = CB_RW_LER; cbRwE = 1.0f;
  desenhar();
  gravar("A8Tl2-app");
  assert(cbRwAltTexto > CB_RW_ALTURA);   // texto longo: ha rolagem
  // Desce tres linhas: a rolagem anda e para no fim.
  int i;
  { SDL_Event e = { 0 }; e.type = SDL_KEYDOWN; e.key.keysym.sym = SDLK_DOWN;
    for (i = 0; i < 3; i++) assert(cbRwEvento(&e));
    assert(fabsf(cbRwRolAlvo - 3 * CB_RW_LH) < .5f || cbRwRolAlvo == fmaxf(0, cbRwAltTexto - CB_RW_ALTURA));
    desenhar(); gravar("A8Tl2-app-rolada");
    e.key.keysym.sym = SDLK_RIGHT; assert(cbRwEvento(&e)); assert(cbReFoco == 1 && cbRwRolAlvo == 0);
    e.key.keysym.sym = SDLK_RIGHT; assert(cbRwEvento(&e)); assert(cbReFoco == 2);
    desenhar(); gravar("A8Tl2-app-spoiler"); }

  // CB-14c: escrever, vazio, foco em Digitar na TV.
  cbRwFechar(); cbRwSaindo = 0;
  cbRw = CB_RW_ESCREVER; cbRwE = 1.0f; cbRwZona = CB_RW_Z_ACOES; cbRwAcao = 0; cbRwTexto[0] = 0; cbRwNota = 9;
  desenhar();
  gravar("ogBNu-app");
  snprintf(cbRwTexto, sizeof cbRwTexto, "Uma série estranha e linda, recomendo muito");
  cbRwAcao = 1; cbRwSpoiler = 1;
  desenhar();
  gravar("ogBNu-app-pronto");
  assert(trakt_resenha_palavras(cbRwTexto) == 7);
  puts("PASS cbresenha_shot");
  return 0;
}
