#include "player.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>

int main(void) {
  assert(player_regra_retomada_inicial(612.345, 1800, 34, 90) == 612.345);
  assert(player_regra_retomada_inicial(1224, 3600, 34, 90) == 1224);
  // F11-25 (P8): piso de 2:00 (120 s) — <= 120 s inicia direto do comeco sem perguntar.
  assert(!player_regra_retomada_inicial(120.0, 1800, 7, 90));
  assert(!player_regra_retomada_inicial(90.0, 1800, 5, 90));
  assert(player_regra_retomada_inicial(126.0, 1800, 7, 90) == 126.0);
  assert(!player_regra_retomada_inicial(0, 1800, 34, 90));
  assert(!player_regra_retomada_inicial(612, 0, 34, 90));
  assert(!player_regra_retomada_inicial(612, 1, 34, 90));
  assert(!player_regra_retomada_inicial(612, 1800, 50, 90));
  assert(!player_regra_retomada_inicial(1620, 1800, 90, 90));
  assert(!player_regra_retomada_inicial(1800, 1800, 89, 90));
  assert(!player_regra_retomada_inicial(1801, 1800, 89, 90));
  assert(!player_regra_retomada_inicial(-1, 1800, 34, 90));
  assert(!player_regra_retomada_inicial(NAN, 1800, 34, 90));
  assert(!player_regra_retomada_inicial(612, INFINITY, 34, 90));
  assert(!player_regra_retomada_inicial(INFINITY, 1800, 34, 90));
  assert(!player_regra_retomada_inicial(2147484, 5000000, 43, 90));

  // Regra da Pergunta "Retomar" P8 (W1WJJ): somente > 120 s e antes de concluido.
  assert(player_regra_perguntar_retomar(121.0, 3600.0, 3, 90, 0, 0, 0, 0) == 1);
  assert(player_regra_perguntar_retomar(120.0, 3600.0, 3, 90, 0, 0, 0, 0) == 0);
  assert(player_regra_perguntar_retomar(45.0, 3600.0, 1, 90, 0, 0, 0, 0) == 0);
  assert(player_regra_perguntar_retomar(0.0, 3600.0, 10, 90, 0, 0, 0, 0) == 1);   // 360 s via %
  assert(player_regra_perguntar_retomar(0.0, 3600.0, 3, 90, 0, 0, 0, 0) == 0);    // 108 s <= 120 s
  assert(player_regra_perguntar_retomar(3300.0, 3600.0, 92, 90, 0, 0, 0, 0) == 0); // concluido
  assert(player_regra_perguntar_retomar(600.0, 3600.0, 17, 90, 1, 0, 0, 0) == 0);  // semRetomada
  assert(player_regra_perguntar_retomar(600.0, 3600.0, 17, 90, 0, 1, 0, 0) == 0);  // Minha Noite passiva
  assert(player_regra_perguntar_retomar(600.0, 3600.0, 17, 90, 0, 0, 1, 0) == 0);  // partes
  assert(player_regra_perguntar_retomar(600.0, 3600.0, 17, 90, 0, 0, 0, 1) == 0);  // Assistir Juntos
  puts("retomada regra: PASS (posicao exata, duracao, percentual, piso >120s e pergunta P8)");
}
