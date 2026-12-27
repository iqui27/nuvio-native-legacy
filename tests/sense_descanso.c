// O sorteio da tela de descanso do Sense (sensedesc.h): cada cena uma vez, o mesmo desenho nunca
// em seguida enquanto houver outro, e os raros nao ficam para o fim.
#include "sensedesc.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
int main(void) {
  static const int T[] = { 1, 1, 1, 1, 1, 1, 2, 2, 2, 5, 6, 8 }; const int n = 12; int o[12], cedo = 0, dif = 0, ant[12] = { 0 };
  for (unsigned s = 1; s <= 2000; s++) {
    int visto[12] = { 0 }, resta[10] = { 0 };
    sensedesc_sortear(T, n, s * 7919u, o);
    for (int i = 0; i < n; i++) resta[T[i]]++;
    for (int i = 0; i < n; i++) {
      assert(o[i] >= 0 && o[i] < n && !visto[o[i]]); visto[o[i]] = 1;
      if (i && T[o[i]] == T[o[i - 1]]) for (int k = 0; k < 10; k++) assert(k == T[o[i]] || !resta[k]);   // so repete quando acabou o resto
      resta[T[o[i]]]--;
      if (i < 5 && T[o[i]] > 2) cedo++;
    }
    dif += memcmp(o, ant, sizeof o) != 0; memcpy(ant, o, sizeof o);
  }
  assert(dif > 1990);              // cada noite uma ordem
  assert(cedo > 2000 * 2);         // dos cinco primeiros, em media mais de dois sao dos raros
  { const int u[1] = { 4 }; sensedesc_sortear(u, 1, 3, o); assert(o[0] == 0); }
  puts("sense_descanso: ok"); return 0;
}
