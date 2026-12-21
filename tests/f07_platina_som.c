// Prova de bancada de A-13. A única saída aberta é o driver dummy do SDL.
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include "somplatina.inc"

static int volume = 100, visivel = 1, canal;
static void video_volume(int n) { volume = n; }
static int player_visivel(void) { return visivel; }
static int player_eh_canal(void) { return canal; }
#include "ganho.inc"

static double medir(float db) {
  // Tom conhecido de -20 dBFS RMS no lado do vídeo, pela função de
  // produção e pela quantização inteira do controle de volume do player.
  player_duck_conquista(db);
  double energia = 0;
  for (int i = 0; i < PLAT_HZ / 10; ++i) {
    double x = .1 * sqrt(2) * sin(2 * acos(-1.) * 440. * i / PLAT_HZ);
    Sint16 y = (Sint16)lround(32767. * x * volume / 100.);
    energia += (double)y * y;
  }
  return 20 * log10(sqrt(energia * 10 / PLAT_HZ) / 32767.);
}

static void testarGanho(void) {
  assert(fabs(medir(0) + 20) < .01);
  for (int i = 0; i <= 120; i += 10)
    assert(fabs(medir(-.1f * i) + 20 + .1 * i) < .2);
  double minimo = medir(-12);
  assert(fabs(minimo + 32) < .2);
  for (int i = 0; i <= 600; i += 10)
    assert(fabs(medir(-12.f + .02f * i) + 32 - .02 * i) < .2);
  assert(volume == 100);
  player_duck_conquista(-12);
  visivel = 0;
  player_duck_conquista(0);
  assert(volume == 100);
  player_duck_conquista(-12);
  assert(volume == 100);
  visivel = canal = 1;
  player_duck_conquista(-12);
  assert(volume == 100);
  printf("PCM vídeo, tom 440 Hz, mínimo %.3f dBFS, retorno %.3f dBFS\n", minimo, medir(0));
}

static void testarPCM(const char *saida) {
  static PlatFaixa f;
  static Sint16 pcm[(PLAT_N + 256) * 2];
  platSintetizar(&f);
  f.pos = 0;
  platAmostras(&f, (Uint8 *)pcm, sizeof pcm);
  int pico = 0;
  double soma = 0;
  assert(pcm[0] == 0 && pcm[2 * (PLAT_N - 1)] == 0);
  for (int i = 0; i < PLAT_N + 256; i++) {
    assert(pcm[2*i] == pcm[2*i+1]);
    if (i >= PLAT_N) assert(!pcm[2*i]);
    int a = abs(pcm[2*i]);
    if (a > pico) pico = a;
    soma += (double)a * a;
  }
  assert(pico > 3000 && pico < 9500);
  printf("PCM UI, %d amostras por canal, 900 ms, pico %.3f dBFS, RMS %.3f dBFS\n",
         PLAT_N, 20 * log10(pico / 32767.), 20 * log10(sqrt(soma / PLAT_N) / 32767.));
  if (saida) {
    FILE *arquivo = fopen(saida, "wbx");
    assert(arquivo && fwrite(pcm, 4, PLAT_N, arquivo) == PLAT_N);
    assert(!fclose(arquivo));
  }
  int ponto = PLAT_HZ * 3 / 10;
  f.pos = ponto;
  platCortar(&f, 150);
  platAmostras(&f, (Uint8 *)pcm, sizeof pcm);
  const int n = PLAT_HZ * 15 / 100;
  assert(n == 7200 && f.pos == PLAT_N && !f.restante);
  for (int i = 0; i < PLAT_N; ++i) {
    assert(pcm[2*i] == (i < n ? f.pcm[ponto+i] * (n-i-1) / n : 0));
    assert(pcm[2*i] == pcm[2*i+1]);
  }
  f.pos = ponto;
  platCortar(&f, 0);
  platAmostras(&f, (Uint8 *)pcm, sizeof pcm);
  for (int i = 0; i < 2 * PLAT_N; ++i) assert(pcm[i] == 0);
  puts("Corte imediato e fade de 150 ms, 7200 amostras verificadas");
}

static void testarSaida(void) {
  assert(SDL_setenv("SDL_AUDIODRIVER", "dummy", 1) == 0);
  assert(SDL_Init(0) == 0);
  assert(player_som_platina_preparar() == 1);
  player_som_platina_encerrar(); // cancelamento durante a abertura
  for (int i = 0; i < 3; ++i) {
    int pedido = player_som_platina_preparar();
    for (int t = 0; !player_som_platina_pronto() && t < 4000; ++t) {
      assert(pedido >= 0 && (pedido != 0 || platSom.liberada));
      SDL_Delay(1);
      if (!pedido) pedido = player_som_platina_preparar();
    }
    assert(pedido == 1 && player_som_platina_pronto());
    assert(player_som_platina_preparar() == 1);
    assert(!strcmp(SDL_GetCurrentAudioDriver(), "dummy"));
    player_som_platina();
    SDL_Delay(40);
    assert(player_som_platina_pronto());
    SDL_LockAudioDevice(platSom.saida);
    assert(platSom.faixa.pos > 0);
    SDL_UnlockAudioDevice(platSom.saida);
    player_som_platina_parar(i == 0 ? 150 : 0);
    if (i != 0) assert(!player_som_platina_pronto());
    player_som_platina_liberar();
    assert(!player_som_platina_pronto());
  }
  player_som_platina_encerrar();
  assert(!platSom.fio && !SDL_WasInit(SDL_INIT_AUDIO));
  SDL_Quit();
}

int main(int argc, char **argv) {
  testarGanho();
  testarPCM(argc > 1 ? argv[1] : NULL);
  testarSaida();
  puts("OK A-13, driver dummy e três reaberturas");
  return 0;
}
