// Row 11: uma linha de "[player] VOD parado" por parada, nao por quadro, e
// nenhuma enquanto a pessoa pausou. Roda o bloco de producao (extraido por
// tests/player_vod_parado.sh) frame a frame, com a saida em arquivo.
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include "farolanel.h"
#include "playinicio.h"
#include <assert.h>

typedef uint32_t Uint32;
static unsigned T;
static double POS = 409.641;
static int comVideo = 1, pausaPessoa = 0;
static unsigned SDL_GetTicks(void) { return T; }
static PlayInicio inicioPlay;
static int duracaoReal = 1;
static double duracaoSeg = 1800;
#include "parada.inc"
static unsigned loadEm = 1, bufferMs;
static int scrubbing, retomarDialogo, durDivDialogo, retomadaAplicada = 1;
static int tocando, buscaAtiva, pausaConfirmada;
static int buscaEmVoo(void) { return buscaAtiva; }
static int video_pausa_confirmada(void) { return pausaConfirmada; }
static unsigned video_bufferando_ms(void) { return bufferMs; }
static double video_pos(void) { return POS; }
static int video_pronto(void) { return 1; }
static int video_tocando(void) { return 0; }
static int ehCanal(void) { return 0; }
static void tex_estatisticas(int *i, void *a, long *b, void *c, void *d) {
  (void)a; (void)c; (void)d; *i = 151; *b = 127402393;
}
static void memlog_amostra(char *m, int n) { snprintf(m, n, " | mem=454.1/395.8MB"); }
void farol_ev(FarolMod mod, int ev, int sev, int32_t a, int32_t b, const char *tok) {
  (void)mod; (void)ev; (void)sev; (void)a; (void)b; (void)tok;
}

static void quadro(void) {
#include "bloco.inc"
}

// Conta as linhas do log na saida do arquivo.
static int linhas(const char *cam) {
  FILE *f = fopen(cam, "r");
  int n = 0;
  char l[512];
  if (!f) return -1;
  while (fgets(l, sizeof l, f)) n++;
  fclose(f);
  return n;
}

int main(int argc, char **argv) {
  const char *cam = argc > 1 ? argv[1] : "/tmp/vod-parado.log";
  FILE *out = freopen(cam, "w", stdout);
  int f, n;
  if (!out) { fprintf(stderr, "FAIL: nao abriu %s\n", cam); return 1; }

  // 30 s de VOD parado a 60 fps, posicao congelada (o caso do harness).
  for (f = 0; f < 60 * 30; f++) { T = 1000 + f * 16; quadro(); }
  fflush(stdout);
  n = linhas(cam);
  if (n != 1) {
    fprintf(stderr, "FAIL: %d linhas em 30 s de VOD parado (esperado 1)\n", n);
    return 1;
  }

  // A posicao andando de novo: nova parada depois dos 8 s -> uma linha nova.
  for (f = 0; f < 600; f++) { T += 16; POS += 0.1; quadro(); }
  for (f = 0; f < 60 * 30; f++) { T += 16; quadro(); }
  fflush(stdout);
  n = linhas(cam);
  if (n != 2) {
    fprintf(stderr, "FAIL: %d linhas depois de andar e parar de novo (esperado 2)\n", n);
    return 1;
  }

  // Um seek longo para tras tambem e movimento. Sem isso, a posicao demora
  // mais de 8 s para alcancar o ponto anterior e o bloco acusa parada mesmo
  // com a reproducao avancando (o que alimenta o auto-heal do Farol). Antes
  // dele, destrava vodLogado com avanco positivo — senao a parada anterior
  // ja teria consumido a unica linha.
  for (f = 0; f < 600; f++) { T += 16; POS += 0.1; quadro(); }
  POS -= 30.0;
  for (f = 0; f < 60 * 20; f++) { T += 16; POS += 0.016; quadro(); }
  fflush(stdout);
  n = linhas(cam);
  if (n != 2) {
    fprintf(stderr, "FAIL: %d linhas depois do seek para tras (esperado 2, sem linha nova)\n", n);
    return 1;
  }

  // Pausa da pessoa nao e parada: nao conta, nem reinicia a contagem.
  pausaPessoa = 1;
  for (f = 0; f < 60 * 30; f++) { T += 16; POS += 0.1; quadro(); }
  for (f = 0; f < 60 * 30; f++) { T += 16; quadro(); }
  fflush(stdout);
  n = linhas(cam);
  if (n != 2) {
    fprintf(stderr, "FAIL: %d linhas com a pessoa pausada (esperado 2, sem linha nova)\n", n);
    return 1;
  }

  // A primeira reserva não pode virar uma parada durante pausa ou diálogo.
  inicioPlay = (PlayInicio){.ativo = 1, .tentativa = 1, .quadro = 1, .primeiro = 1};
  bufferMs = 250;
  int *bloqueios[] = { &pausaPessoa, &scrubbing, &retomarDialogo, &durDivDialogo,
                       &buscaAtiva, &pausaConfirmada };
  for (size_t i = 0; i < sizeof bloqueios / sizeof *bloqueios; i++) {
    *bloqueios[i] = 1;
    T += 9000;
    quadro();
    assert(!inicioPlay.interrompido);
    *bloqueios[i] = 0;
  }
  retomadaAplicada = 0;
  T += 9000;
  quadro();
  assert(!inicioPlay.interrompido);

  // A troca de fonte reinicia o relógio do aviso de oito segundos.
  retomadaAplicada = 1;
  loadEm++;
  bufferMs = 249;
  T += 9000;
  quadro();
  assert(!inicioPlay.interrompido);
  fflush(stdout);
  assert(linhas(cam) == 2);
  bufferMs = 250;
  T += 16;
  quadro();
  assert(inicioPlay.interrompido);
  T += 16;
  quadro();
  fflush(stdout);
  // Uma "parada" e uma "trava" (primeiro minuto), uma vez so cada.
  assert(linhas(cam) == 4 && inicioPlay.travado);
  // A pausa corta a trava sem linha de fim.
  pausaPessoa = 1;
  T += 16;
  quadro();
  fflush(stdout);
  assert(!inicioPlay.travado && linhas(cam) == 4);
  fclose(out);
  return 0;
}
