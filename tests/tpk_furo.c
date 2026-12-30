// Um tick par não pode abrir o plano de vídeo antes da posição mínima.
#include <stdint.h>
#include <stdio.h>

typedef uint32_t Uint32;
static Uint32 relogio;
static int tocando;
static double pos;
static Uint32 SDL_GetTicks(void) { return relogio; }
static int video_tocando(void) { return tocando; }
static double video_pos(void) { return pos; }

static int desenhar(int furar, int janAtiva) {
#include "furo.inc"
  return furar;
}

static int falhas, casos;
static void conferir(int esperado, int furar, int janela, const char *caso) {
  int abriu = desenhar(furar, janela);
  casos++;
  if (abriu != esperado) {
    fprintf(stderr, "%s em %u ms: abriu=%d, esperado=%d\n",
            caso, (unsigned)relogio, abriu, esperado);
    falhas++;
  }
}

int main(void) {
  Uint32 inicio[] = { 0u, 100u, 101u, UINT32_MAX - 1u, UINT32_MAX };
  for (unsigned i = 0; i < sizeof inicio / sizeof inicio[0]; ++i) {
    relogio = inicio[i];
    tocando = 0; pos = 0.0;
    conferir(0, 0, 0, "nova carga");
    conferir(0, 1, 0, "pronto antes de Start");
    tocando = 1;
    conferir(0, 1, 0, "mesmo tick do Start");
    conferir(0, 1, 0, "redesenho no mesmo tick");
    relogio += 2999u;
    conferir(0, 1, 0, "ao vivo sem posição antes do prazo");
    relogio++;
    conferir(1, 1, 0, "ao vivo sem posição no prazo");
    tocando = 0;
    conferir(1, 1, 0, "imagem preservada em pausa");
  }
  relogio = 7000;
  conferir(0, 0, 0, "escondeu o plano");
  conferir(1, 1, 1, "janela já aberta no guia");
  conferir(0, 1, 0, "a janela não confirmou o próximo filme");
  relogio += 5000;
  conferir(0, 1, 0, "tempo de preparo não conta");
  tocando = 1; pos = 0.249;
  conferir(0, 1, 0, "posição insuficiente");
  pos = 0.250;
  conferir(1, 1, 0, "posição mínima no mesmo tick");
  pos = 0.0;
  conferir(1, 1, 0, "mantém aberto ao voltar a zero");
  conferir(0, 0, 0, "retira o vídeo");
  conferir(0, 1, 0, "retoma sem herdar prazo");
  relogio += 2800u;
  conferir(0, 0, 0, "troca de carga durante a espera");
  relogio += 200u;
  conferir(0, 1, 0, "prazo anterior descartado");
  printf("tpk_furo: %d/%d\n", casos - falhas, casos);
  return falhas ? 1 : 0;
}
