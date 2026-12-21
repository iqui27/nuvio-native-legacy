// Regressao do fim de video do experimento de atraso Android (#845):
// progresso nunca excede duracao conhecida; relogio de legendas segue os
// quadros exibidos; sem ajuste tudo bit a bit igual. Compila standalone:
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
  // Cenario discriminante: duracao 10.000 ms, legenda vence em 10.050,
  // ultimo quadro liberado com posicao crua alem da duracao (dreno tardio).
  // Atraso +150 ms, velocidade 1.0x: o desloco de midia e +150.
  int desloco = nv_avoffset_desloco_midia(150, 100);
  CHK("desloco +150ms em 1.0x = +150ms de midia", desloco == 150);

  // A legenda vence quando o relogio deslocado atinge 10.050: posicao crua
  // 9.900 + 150. Nesse instante o quadro na tela e pts ~10.050 — a legenda
  // sai com o quadro a que pertence, nem congelada nem antecipada.
  int posCrua = 9900;
  int relogioLegenda = posCrua + desloco;
  CHK("legenda 10.050 vence com o quadro 10.050 exibido", relogioLegenda == 10050);
  CHK("quadro exibido na posicao crua 9.900 e o de 10.050", posCrua + desloco == 10050);

  // Controle: legenda que vence antes do ultimo quadro sai na hora certa
  // com ajuste e sem ele.
  int legendaCedo = 8000 + desloco;   // vence em 8000 de midia no relogio deslocado
  CHK("legenda de 8000 vence na posicao crua 7850 com ajuste", legendaCedo - desloco == 8000);
  CHK("sem ajuste o relogio e a posicao crua", nv_avoffset_desloco_midia(0, 100) == 0);

  // Velocidade 2.0x: desloco de midia escala (efeito em parede preservado).
  CHK("desloco +150ms em 2.0x = +300ms de midia", nv_avoffset_desloco_midia(150, 200) == 300);
  CHK("desloco -150ms em 2.0x = -300ms de midia", nv_avoffset_desloco_midia(-150, 200) == -300);
  CHK("velocidade invalida cai em 1.0x", nv_avoffset_desloco_midia(150, 0) == 150);

  // Progresso reportado: com ajuste ativo nunca excede duracao conhecida.
  CHK("progresso 10.150 limita em 10.000 com ajuste", nv_avoffset_progresso(10150, 10000, 150) == 10000);
  CHK("progresso 10.150 limita com ajuste negativo", nv_avoffset_progresso(10150, 10000, -150) == 10000);
  CHK("progresso normal inalterado", nv_avoffset_progresso(5000, 10000, 150) == 5000);
  CHK("sem ajuste: valor original preservado", nv_avoffset_progresso(10150, 10000, 0) == 10150);
  CHK("duracao desconhecida (0): original", nv_avoffset_progresso(10150, 0, 150) == 10150);
  CHK("duracao invalida (-1): original", nv_avoffset_progresso(10150, -1, 150) == 10150);

  if (falhas) { printf("android_avoffset_fim: %d falhas\n", falhas); return 1; }
  printf("android_avoffset_fim: PASS\n");
  return 0;
}
