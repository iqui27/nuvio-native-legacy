// Benchmark reproduzivel da mescla estavel de episodios. Inclui a bancada de
// episodiosdup para reutilizar os mesmos dubles de descoberta.c, sem copiar a
// implementacao nem os 300 stubs de link.
//
//   bash tests/epmerge_bench.sh 4650 5

#define main episodiosdup_main
#include "episodiosdup.c"
#undef main

#include <time.h>

static double agoraMs(void) {
  struct timespec ts;
  clock_gettime(CLOCK_MONOTONIC, &ts);
  return (double)ts.tv_sec * 1000.0 + (double)ts.tv_nsec / 1000000.0;
}

static unsigned long long misturar(unsigned long long h, unsigned long long v) {
  return (h ^ v) * 1099511628211ULL;
}

static unsigned long long digestEps(const CatEp *eps, int k) {
  unsigned long long h = 1469598103934665603ULL;
  h = misturar(h, (unsigned)k);
  for (int i = 0; i < k; i++) {
    const unsigned char *p;
    h = misturar(h, (unsigned)eps[i].temporada);
    h = misturar(h, (unsigned)eps[i].episodio);
    h = misturar(h, (unsigned)eps[i].nota);
    h = misturar(h, (unsigned)eps[i].tvdbEp);
    p = (const unsigned char *)eps[i].nome;
    while (*p) h = (h ^ *p++) * 1099511628211ULL;
    p = (const unsigned char *)eps[i].vid;
    while (*p) h = (h ^ *p++) * 1099511628211ULL;
  }
  return h;
}

static void preencher(CatEp *e, int temporada, int episodio, const char *rotulo, int numero) {
  memset(e, 0, sizeof *e);
  e->temporada = temporada;
  e->episodio = episodio;
  snprintf(e->nome, sizeof e->nome, "%s%d", rotulo, numero);
  snprintf(e->vid, sizeof e->vid, "%s-vid-%d", rotulo, numero);
  e->nota = 70 + numero % 25;
  e->tvdbEp = 100000 + numero;
}

int main(int argc, char **argv) {
  int n = argc > 1 ? atoi(argv[1]) : 4650;
  int voltas = argc > 2 ? atoi(argv[2]) : 5;
  enum { CAP = CAT_EP_MAX };
  CatEp *fonte, *base, *velhos;
  double *tempos;
  unsigned long long digest = 0;
  if (n < 2 || n > CAT_EP_MAX || voltas < 1) return 2;

  catalogoCom("ttmergebench", "series", "Merge bench");
  fonte = malloc((size_t)CAP * sizeof *fonte);
  base = malloc((size_t)CAP * sizeof *base);
  velhos = malloc((size_t)CAP * sizeof *velhos);
  tempos = malloc((size_t)voltas * sizeof *tempos);
  if (!fonte || !base || !velhos || !tempos) return 2;

  // Caso quente e plausivel de troca de metadata: a mesma grade longa chega
  // em ordem invertida. Sem indice, achar o par e provar que ele ja entrou
  // custam meia lista por episodio. A rearranjacao em lugar tambem entra na
  // medicao: ela tem ciclos longos neste caso.
  for (int i = 0; i < n; i++) {
    int numero = i + 1;
    preencher(&velhos[i], 1, numero, "old", numero);
    preencher(&base[i], 1, n - i, "new", n - i);
  }
  cat_definir_episodios(0, velhos, n);

  for (int v = 0; v < voltas; v++) {
    double a = agoraMs(), b;
    int k;
    memcpy(fonte, base, (size_t)n * sizeof *fonte);
    k = mesclarEstavel(fonte, n, CAP, 0, n);
    b = agoraMs();
    if (k != n) {
      fprintf(stderr, "mesclarEstavel devolveu %d, esperado %d\n", k, n);
      return 1;
    }
    digest = digestEps(fonte, k);
    tempos[v] = b - a;
    printf("epmerge_bench volta=%d mescla=%.2f ms digest=%llx\n", v, b - a, digest);
  }
  for (int i = 1; i < voltas; i++) {
    double x = tempos[i];
    int j = i - 1;
    while (j >= 0 && tempos[j] > x) { tempos[j + 1] = tempos[j]; j--; }
    tempos[j + 1] = x;
  }
  printf("epmerge_bench: PASS itens=%d voltas=%d mediana=%.2f ms digest=%llx\n",
         n, voltas, tempos[voltas / 2], digest);

  // Cantos de identidade: par repetido na grade antiga, novo sem par e novo
  // fora da ordem. O digest do benchmark e o contrato de equivalencia; aqui
  // tambem se provam contagem e conteudo de uma mistura pequena.
  {
    CatEp old[5] = {{0}}, source[11] = {{0}}, expected[11] = {{0}};
    const int order[] = {3, 0, 0, 8, 1};
    int k = 0;
    catalogoCom("ttmergeedge", "series", "Merge edge");
    for (int i = 0; i < 5; i++) {
      preencher(&old[i], 1, order[i], "edge-old", i);
      preencher(&source[i], 1, i, "edge-new", i);
    }
    preencher(&source[5], 1, 9, "edge-new", 5);
    cat_definir_episodios(0, old, 5);
    for (int i = 0; i < 5; i++) {
      int j;
      for (j = 0; j < 5; j++) if (old[i].episodio == source[j].episodio) break;
      expected[k++] = j < 5 ? source[j] : old[i];
    }
    for (int j = 0; j < 6; j++) {
      int i;
      for (i = 0; i < k; i++) if (expected[i].episodio == source[j].episodio) break;
      if (i == k) expected[k++] = source[j];
    }
    if (mesclarEstavel(source, 6, 11, 0, 5) != k ||
        memcmp(source, expected, (size_t)k * sizeof *source)) {
      fprintf(stderr, "mescla pequena divergiu\n");
      return 1;
    }
  }

  free(fonte); free(base); free(velhos); free(tempos);
  return 0;
}
