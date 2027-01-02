// Regressao do fim de video do experimento de atraso Android (#845):
// progresso reportado nunca excede duracao conhecida; sem ajuste o valor e
// bit a bit o original. Compila standalone:
//   cc -O1 -Wall -Wextra -o /tmp/avfim tests/android_avoffset_fim.c && /tmp/avfim
#include <stdio.h>
#include <stdint.h>
#include <stdatomic.h>
#include "../src/video_android_avoffset.h"

static int falhas;
#define CHK(nome, cond) do { \
  if (cond) printf("  ok: %s\n", nome); \
  else { printf("FALHOU: %s\n", nome); falhas++; } \
} while (0)

int main(void) {
  // Cenario discriminante: duracao 10.000 ms, ultimo quadro liberado com
  // posicao crua alem da duracao (dreno tardio do deslocamento no renderer).
  CHK("progresso 10.150 limita em 10.000 com ajuste", nv_avoffset_progresso(10150, 10000, 150) == 10000);
  CHK("progresso 10.150 limita com ajuste negativo", nv_avoffset_progresso(10150, 10000, -150) == 10000);
  CHK("progresso normal inalterado", nv_avoffset_progresso(5000, 10000, 150) == 5000);
  CHK("progresso no fim exato inalterado", nv_avoffset_progresso(10000, 10000, 150) == 10000);
  CHK("sem ajuste: valor original preservado", nv_avoffset_progresso(10150, 10000, 0) == 10150);
  CHK("duracao desconhecida (0): original", nv_avoffset_progresso(10150, 0, 150) == 10150);
  CHK("duracao invalida (-1): original", nv_avoffset_progresso(10150, -1, 150) == 10150);
  // Ao vivo o chamador passa duracao zero — mesmo caso do desconhecido,
  // inerte mesmo com durMs positivo na janela.

  if (falhas) { printf("android_avoffset_fim: %d falhas\n", falhas); return 1; }
  printf("android_avoffset_fim: PASS\n");
  return 0;
}
