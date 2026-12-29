// Tempo de CPU para construir a fila completa de recuperação. Não mede rede,
// resolução da URL, decodificação nem tempo até o primeiro quadro.
#include "fonteauto.h"
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

typedef int Fila(int, int, int, const long *, const unsigned char *, const unsigned char *,
                 const signed char *, const int *, int, int, int *);
extern Fila base_fila_o;

enum { MAX_FONTES = 1024, RODADAS = 5 };
static long pontos[MAX_FONTES];
static int base[MAX_FONTES], atual[MAX_FONTES];

// Mesma sequência em toda plataforma, independente do rand() da libc.
static int sortear(int limite) {
  static uint32_t estado = 27;
  estado = estado * 1664525u + 1013904223u;
  return (int)((estado >> 8) % (unsigned)limite);
}
static int conferir(void) {
  int rank[MAX_FONTES], casos = 0;
  unsigned char acima[MAX_FONTES], excl[MAX_FONTES];
  signed char grupo[MAX_FONTES];
  for (int n = 8; n <= 256; n *= 2) {
    for (int k = 0; k < 60; k++) {
      for (int j = 0; j < n; j++) {
        pontos[j] = (sortear(49) - 24) * 2500L;
        rank[j] = sortear(4); acima[j] = sortear(2);
        excl[j] = sortear(6) == 0; grupo[j] = sortear(17) - 1;
      }
      int modo = k % 2, ordem = (k / 2) % 3, pref = sortear(n + 1) - 1;
      int max = k % 5 ? n : 1 + sortear(n);
      int a = base_fila_o(modo, n, pref, pontos, acima, excl, grupo, rank, ordem, max, base);
      int b = fonteauto_fila_o(modo, n, pref, pontos, acima, excl, grupo, rank, ordem, max, atual);
      if (a != b || a < 0 || a > max || memcmp(base, atual, (size_t)a * sizeof *base)) {
        fprintf(stderr, "Divergência de ordenação no caso %d, %d fontes\n", casos + 1, n);
        exit(EXIT_FAILURE);
      }
      casos++;
    }
  }
  return casos;
}
static double medir(Fila *fila, int n, int repeticoes, int *saida) {
  clock_t inicio = clock();
  for (int i = 0; i < repeticoes; i++) {
    int k = fila(FONTEAUTO_MELHOR, n, -1, pontos, NULL, NULL, NULL, NULL, 0, n, saida);
    assert(k == n);
  }
  clock_t fim = clock();
  assert(inicio != (clock_t)-1 && fim != (clock_t)-1);
  return (double)(fim - inicio) * 1000.0 / CLOCKS_PER_SEC / repeticoes;
}
static int ordenar(const void *a, const void *b) {
  double x = *(const double *)a, y = *(const double *)b;
  return (x > y) - (x < y);
}
static double mediana(double *tempos) {
  qsort(tempos, RODADAS, sizeof *tempos, ordenar);
  return tempos[RODADAS / 2];
}
int main(int argc, char **argv) {
  assert(argc == 3);
  int casos = conferir();
  puts("base_commit,worktree_blob,identical_cases,sources,rounds,repetitions,base_cpu_ms_median,worktree_cpu_ms_median");
  for (int n = 64; n <= MAX_FONTES; n *= 2) {
    int reps = 512 * 512 * 2 / (n * n);
    if (!reps) reps = 1;
    double a[RODADAS], b[RODADAS];
    for (int j = 0; j < n; j++) pontos[j] = sortear(5000);
    // Um único grupo de fontes elegíveis. Alternar a ordem de execução.
    for (int k = 0; k < RODADAS; k++) {
      if (k % 2) b[k] = medir(fonteauto_fila_o, n, reps, atual);
      a[k] = medir(base_fila_o, n, reps, base);
      if (!(k % 2)) b[k] = medir(fonteauto_fila_o, n, reps, atual);
      assert(!memcmp(base, atual, (size_t)n * sizeof *base));
    }
    printf("%s,%s,%d,%d,%d,%d,%.4f,%.4f\n", argv[1], argv[2], casos, n, RODADAS, reps,
           mediana(a), mediana(b));
  }
  return 0;
}
