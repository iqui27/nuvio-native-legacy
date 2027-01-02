// A linha do alto de Ajustes respeita a largura real da ilha: com um filme
// guardado a pilula cresce ~230 px para a esquerda e cobria o fim da fila
// ("O que o Nuvio faz?"). Desenho real dos dois lados, janela oculta, dados
// temporarios, sem rede. Com um argumento grava <arg>-*.png.
#include "../src/ajustes.c"
#include "nvtmp.h"
#include <SDL2/SDL_image.h>
#include <assert.h>

static int falhas;
static const char *saida;
static Uint32 relogio = 1000;
static Uint32 agora(void) { return relogio; }
static void confere(int ok, const char *m) { printf("%s: %s\n", ok ? "PASS" : "FAIL", m); falhas += !ok; }
static void quadros(int n) {
  while (n--) {
    SDL_PumpEvents(); txt_novo_quadro(); gfx_novo_quadro(); tex_novo_quadro(); tex_bombear(6);
    glClearColor(.025f, .025f, .03f, 1); glClear(GL_COLOR_BUFFER_BIT);
    ponteiro_quadro(relogio);
    ajustes_atualizar(1.0f / 60, relogio);
    ajustes_desenhar(relogio);
    ilha_relogio_visivel(1); ilha_posicionar(3); ilha_desenhar(relogio); ponteiro_desenhar();
    relogio += 16; SDL_Delay(1);
  }
}
static void png(const char *nome) {
  unsigned char *px = malloc(1920 * 1080 * 4); char path[1024];
  SDL_Surface *sf = SDL_CreateRGBSurfaceWithFormat(0, 1920, 1080, 32, SDL_PIXELFORMAT_RGBA32);
  if (saida) {
    glReadPixels(0, 0, 1920, 1080, GL_RGBA, GL_UNSIGNED_BYTE, px);
    for (int y = 0; y < 1080; y++) {
      memcpy((char *)sf->pixels + y * sf->pitch, px + (1079 - y) * 1920 * 4, 1920 * 4);
      for (int x = 0; x < 1920; x++) ((unsigned char *)sf->pixels)[y * sf->pitch + x * 4 + 3] = 255;
    }
    snprintf(path, sizeof path, "%s-%s.png", saida, nome); assert(IMG_SavePNG(sf, path) == 0);
  }
  SDL_FreeSurface(sf); free(px);
}
// Os cinco atalhos: quantos, onde comeca o 1.o e termina o ultimo, sem sobrepor.
static int fila(float *x0, float *x1, int *ordem) {
  const PonteiroAlvo *v; int n = ponteiro_teste_lista(&v), k = 0; float ant = -1;
  *ordem = 1;
  for (int i = 0; i < n; i++) if (v[i].focar == triPontChip) {
    if (!k) *x0 = v[i].x;
    if (v[i].x < ant - 0.5f || v[i].w < 40) *ordem = 0;
    ant = *x1 = v[i].x + v[i].w; k++;
  }
  return k;
}
static void cena(const char *nome) {
  float x0 = 0, x1 = 0, ix, iy, iw, ih; int ordem, n; char m[256];
  n = fila(&x0, &x1, &ordem);
  assert(ilha_rect(&ix, &iy, &iw, &ih));
  snprintf(m, sizeof m, "%s: %d atalhos de %.0f a %.0f, ilha em %.0f (largura %.0f)", nome, n, x0, x1, ix, iw);
  confere(n == TRI_C_N && ordem && x1 <= ix - 19.0f, m);
  png(nome);
}
int main(int argc, char **argv) {
  static IlhaCartao c;
  char dir[1024]; float x0, x1, x0b, x1b, natural; int ordem;
  setvbuf(stdout, NULL, _IONBF, 0);
  saida = argc > 1 ? argv[1] : NULL;
  snprintf(dir, sizeof dir, "%s/nuvio-ajustes-alto-XXXXXX", nvt_dir());
  assert(mkdtemp(dir)); assert(setenv("NUVIO_DADOS", dir, 1) == 0);
  assert(SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER) == 0);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
#ifdef __APPLE__
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 1);
#else
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 0);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_ES);
#endif
  SDL_Window *win = SDL_CreateWindow("ajustes alto", 0, 0, 1920, 1080, SDL_WINDOW_OPENGL | SDL_WINDOW_HIDDEN);
  assert(win && SDL_GL_CreateContext(win)); glViewport(0, 0, 1920, 1080); gfx_tamanho_alvo(1920, 1080);
  assert(gfx_iniciar() && txt_iniciar("deploy/app", 1)); tex_iniciar(64); IMG_Init(IMG_INIT_PNG);
  gfx_icones_dir("deploy/app/art"); ajustes_recursos("deploy/app/art");
  dados_iniciar(dir); snprintf(dirAjustes, sizeof dirAjustes, "%s", dir); player_dir(dir); fontefalha_dir(dir);
  ajustes_iniciar();
  layout_modo_definir(0); layout_tela_definir(1920, 1080);
  ponteiro_iniciar(); ponteiro_teste_toque(1); ponteiro_teste_relogio(agora); ponteiro_teste_janela(1920, 1080);
  valor[AJ_RELOGIO] = 0; valor[AJ_AVANCADAS] = 0;   // 0 = ligado
  confere(triBladeLayout(), "TV 1920x1080 usa a pagina de duas colunas");
  triIniciar(); triIrSecoes(); quadros(80);
  cena("so-relogio");
  fila(&x0, &x1, &ordem); natural = x1 - x0;

  snprintf(c.chave, sizeof c.chave, "vivo:tt0000001"); snprintf(c.imdb, sizeof c.imdb, "tt0000001");
  snprintf(c.titulo, sizeof c.titulo, "O Convite"); snprintf(c.poster, sizeof c.poster, "deploy/app/art/poster/00.jpg");
  c.progresso = 0.4f; c.restanteMin = 100;
  ilha_cartao(ILHA_VIVO, &c);
  // Nenhum quadro da chegada do cartao deixa a pilula passar por cima da fila.
  { int cobriu = 0; float ix, iy, iw, ih, pulo = 0, ant = x1;
    for (int i = 0; i < 90; i++) {
      quadros(1); if (fila(&x0b, &x1b, &ordem) != TRI_C_N) cobriu++;
      ilha_rect(&ix, &iy, &iw, &ih); cobriu += x1b > ix + 1.0f; pulo = fmaxf(pulo, fabsf(x1b - ant)); ant = x1b;
    }
    printf("chegada do cartao: maior passo %.1f px\n", pulo);
    confere(!cobriu, "a ilha crescendo nunca cobre a fila"); }
  cena("filme-guardado");
  confere(x0b >= x0 - 0.6f && x0b <= x0 + PG_CHIP_PAD - PG_CHIP_PAD_M + 0.6f, "a fila continua comecando na coluna do conteudo");
  // O ultimo em foco, o caso da foto: rotulo inteiro.
  triIlha = TRI_CHIPS; triChip = TRI_C_TOUR; focoIndice = 1; quadros(60); cena("filme-guardado-foco-no-fim");
  // Rotulos longos (alemao) com a ilha larga: cede respiro e depois corta um de cada vez.
  { float rot[5] = { 220, 190, 210, 330, 260 }, fixo[5] = { 34, 0, 0, 50, 0 }, f[5] = { 0, 0, 0, 0, 1 }, teto[5], soma, pad;
    pad = pgChipsCaber(rot, fixo, f, 5, 1098, teto);
    for (soma = 16 + 84 + PG_CHIP_PAD + 9 * pad, ordem = 0; ordem < 5; ordem++) soma += teto[ordem];
    confere(pad == PG_CHIP_PAD_M && soma <= 1098.5f && soma > 1090 && teto[4] == 260 && teto[3] < 330, "rotulos longos: o do foco fica inteiro, os outros cedem");
    pad = pgChipsCaber(rot, fixo, f, 5, 4000, teto);
    confere(pad == PG_CHIP_PAD && teto[3] == 330, "com espaco nada muda"); }
  triChip = 0; triIlha = TRI_SECOES;
  { static const int L[] = { IDIOMA_PT, IDIOMA_DE, IDIOMA_FR };
    static const char *const N[] = { "filme-guardado-pt", "filme-guardado-de", "filme-guardado-fr" };
    int antes = valor[AJ_IDIOMA];
    for (int i = 0; i < 3; i++) { valor[AJ_IDIOMA] = L[i] + 1; quadros(60); cena(N[i]); }
    valor[AJ_IDIOMA] = antes; quadros(60); }
  ilha_cartao(ILHA_VIVO, NULL); quadros(150);
  fila(&x0b, &x1b, &ordem);
  confere(fabsf((x1b - x0b) - natural) < 1.0f, "sem o cartao a fila volta ao tamanho dela");
  printf("ajustes_alto_ilha: %d falha(s)\n", falhas);
  return falhas ? 1 : 0;
}
