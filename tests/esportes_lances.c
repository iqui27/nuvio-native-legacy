/* Lances e numeros do resumo de jogo (canaljogo.inc): dados no formato real da ESPN. */
#include "../src/esportes.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
int main(void) {
  static EspLance l[4]; EspEstatistica s[4]; int n;
  const char *fut = "{\"keyEvents\":[{\"type\":{\"text\":\"Começo\",\"type\":\"kickoff\"},\"clock\":{\"displayValue\":\"\"},\"scoringPlay\":false,\"wallclock\":\"1970-01-02T00:00:01Z\"},"
    "{\"type\":{\"text\":\"Atraso\",\"type\":\"start-delay\"},\"clock\":{\"displayValue\":\"9'\"},\"scoringPlay\":false},"
    "{\"type\":{\"text\":\"Gol\",\"type\":\"goal\"},\"text\":\"Gol! A 1, B 0.\",\"clock\":{\"displayValue\":\"22'\"},\"scoringPlay\":true,\"team\":{\"displayName\":\"A\"},\"wallclock\":\"2026-12-03T00:34:04Z\"}]}";
  n = esportes_lances_ler(fut, l, 4);
  assert(n == 2 && l[0].hora == 86401 && !l[0].gol);
  assert(l[1].gol && !strcmp(l[1].tempo, "22'") && !strcmp(l[1].titulo, "Gol") && !strcmp(l[1].texto, "Gol! A 1, B 0.") && l[1].hora == 1796258044);
  const char *nba = "{\"plays\":[{\"type\":{\"text\":\"Jump\"},\"text\":\"salto\",\"scoringPlay\":false},"
    "{\"type\":{\"text\":\"Layup\"},\"text\":\"X faz a cesta\",\"scoringPlay\":true,\"homeScore\":2,\"awayScore\":0,\"clock\":{\"displayValue\":\"11:42\"}}]}";
  n = esportes_lances_ler(nba, l, 4);
  assert(n == 1 && !strcmp(l[0].titulo, "X faz a cesta") && strstr(l[0].texto, "2") && !l[0].hora);
  // Nas ligas americanas o visitante vem primeiro: `casa` continua o mandante.
  n = esportes_estatisticas_ler("{\"boxscore\":{\"teams\":[{\"homeAway\":\"away\",\"statistics\":[{\"name\":\"assists\",\"label\":\"Assist\",\"displayValue\":\"4\"}]},"
    "{\"homeAway\":\"home\",\"statistics\":[{\"name\":\"assists\",\"label\":\"Assist\",\"displayValue\":\"7\"}]}]}}", s, 4);
  assert(n == 1 && !strcmp(s[0].casa, "7") && !strcmp(s[0].fora, "4") && !strcmp(s[0].nome, "assists"));
  assert(!esportes_lances_ler("{\"keyEvents\":[", l, 4) && !esportes_lances_ler("", l, 4));
  puts("esportes_lances: ok");
  return 0;
}
