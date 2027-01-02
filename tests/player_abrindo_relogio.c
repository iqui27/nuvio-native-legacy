// #1827: o "Abrindo há N s" do cartao de abertura ficava parado em 0 s depois
// que a pessoa saia do player com a fonte ainda abrindo, e a retentativa pelo
// cartao de erro continuava a contagem da tentativa anterior. Player inteiro e
// pipeline simulado, sem rede.
//
//   bash tests/player_abrindo_relogio.sh
#include "../src/player.c"
#include <SDL2/SDL_image.h>
#include <assert.h>
void nav21_offline(void);

static VideoSimulacao V;
static Uint32 relogio = 100000;
static int falhas;

// Quadros de 20 ms: 50 por segundo de abertura.
static void quadros(int n) {
  for (int i = 0; i < n; i++) {
    relogio += 20;
    SDL_PumpEvents(); txt_novo_quadro(); tex_novo_quadro();
    video_simular(&V);
    player_atualizar(0.02f, relogio);
    glClear(GL_COLOR_BUFFER_BIT);
    player_desenhar(relogio);
  }
}
static void abrir(const char *url) {
  memset(&V, 0, sizeof V);
  V.aceita = 1; V.duracao = 1800.0;
  video_simular(&V);
  player_abrir(0, NULL);
  player_definir_fonte(url);
}
// A celula "Decorrido" do cartao expandido, como a tela a escreve.
static void conferir(const char *caso, unsigned segundos) {
  AbrCelula C[ABR_CELULAS];
  char esperado[64];
  assert(abrindoAgora == relogio);   // o cartao esta na tela
  gradeAbrindo(NULL, C);
  snprintf(esperado, sizeof esperado, i18n("Abrindo há %u s"), segundos);
  int ok = !strcmp(C[3].val, esperado) && abrindoExp;
  printf("%s %s: \"%s\" (esperado \"%s\"), cartao %s\n", ok ? "PASS" : "FAIL", caso,
         C[3].val, esperado, abrindoExp ? "expandido" : "compacto");
  if (!ok) falhas++;
}

int main(void) {
  assert(SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER) == 0);
  IMG_Init(IMG_INIT_PNG | IMG_INIT_JPG);
  SDL_Window *w = SDL_CreateWindow("Nuvio: abrindo", 0, 0, 1920, 1080, SDL_WINDOW_OPENGL | SDL_WINDOW_HIDDEN);
  assert(w && SDL_GL_CreateContext(w));
  gfx_tamanho_alvo(1920, 1080);
  assert(gfx_iniciar() && txt_iniciar("deploy/app", 1));
  tex_iniciar(16);
  gfx_icones_dir("deploy/app/art");
  nav21_offline();
  dados_iniciar("");
  ajustes_dir(getenv("NUVIO_DADOS"));
  ajustes_iniciar();
  // O cartao (e nao a abertura Cinema): e nele que o relato viu o contador.
  assert(ajustes_shot_valor("telaAberturaLocal", 1));
  CatItem c;
  memset(&c, 0, sizeof c);
  snprintf(c.tipo, sizeof c.tipo, "movie");
  snprintf(c.titulo, sizeof c.titulo, "Filme de teste");
  cat_definir(&c, 1);

  abrir("https://fonte.invalid/um");
  quadros(5 * 50);
  conferir("primeira abertura", 4);

  // Voltar com a fonte ainda abrindo, e escolher de novo.
  assert(player_carregando());
  player_encerrar();
  abrir("https://fonte.invalid/dois");
  quadros(5 * 50);
  conferir("reabriu depois de sair abrindo", 4);

  // A fonte falha (cartao de erro) e a pessoa tenta outra na mesma sessao.
  player_erro_fonte();
  quadros(10 * 50);
  assert(player_fonte_falhou());
  player_definir_fonte("https://fonte.invalid/tres");
  assert(player_carregando());
  quadros(3 * 50);
  conferir("nova tentativa depois do erro", 2);

  printf("player_abrindo_relogio: %s\n", falhas ? "FALHOU" : "ok");
  return falhas ? 1 : 0;
}
