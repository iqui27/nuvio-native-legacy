// A fila de episodios guarda as faixas em blocos do heap (catalogo.c,
// epReservar). Compara com um modelo: cada titulo devolve exatamente a ultima
// lista gravada, a volta da fila apaga todas as outras e a memoria de uma
// faixa e contigua, com listas pequenas, no limite do bloco e do tamanho do teto.
//
// Antes do modelo, a republicacao no meio da leitura: 500 + 510 + 14 enchem um
// bloco de 1024, a lista de 14 encosta no fim dele e vira uma de 62 noutro
// bloco. Com -DEPS_DUAS_LEITURAS o leitor le ponteiro e quantidade separados,
// como os chamadores faziam, e o ASan acusa a leitura alem do bloco.
#include <assert.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../src/catalogo.h"
#include "../src/progresso.h"

int         ajustes_cw_concluido(void) { return 80; }
int         ajustes_idioma(void) { return 0; }
const char *i18n(const char *s) { return s; }
const char *dados_dir(void) { return ""; }
const char *sessao_usuario(void) { return ""; }
int         perfis_ativo(void) { return 1; }
const char *desc_genero_pt(const char *g) { return g; }
int prog_ler(ProgRegistro *saida, int max) { (void)saida; (void)max; return 0; }
int prog_gravar_local_video(const char *imdb, int t, int e, double p, double d, int tocou, const char *videoId) {
  (void)imdb; (void)t; (void)e; (void)p; (void)d; (void)tocou; (void)videoId; return 0;
}

#define TITULOS 40
#define REPUB 40
static CatEp lote[CAT_EP_MAX];
static int qtd[TITULOS], marca[TITULOS];

static void conferir(void) {
  for (int k = 0; k < TITULOS; k++) {
    assert(cat_n_episodios(k) == qtd[k]);
    if (!qtd[k]) continue;
    int n;
    const CatEp *v = cat_episodios(k, &n);
    assert(v && n == qtd[k]);
    for (int i = 0; i < qtd[k]; i++) {
      assert(cat_episodio(k, i) == v + i);
      assert(v[i].temporada == marca[k] && v[i].episodio == i + 1);
    }
  }
}

static int publicados;
static void publicar(int k, int n) {   // cada episodio carrega o tamanho da lista dele
  static CatEp v[600];
  memset(v, 0, sizeof *v * (size_t)n);
  for (int i = 0; i < n; i++) { v[i].temporada = n; v[i].episodio = i + 1; }
  assert(cat_definir_episodios_publicar(k, v, n));
  publicados += n;
}
static void percorrer(const CatEp *v, int n) {
  assert(v && n > 0);
  for (int i = 0; i < n; i++) assert(v[i].temporada == n && v[i].episodio == i + 1);
}

static void republicarNoMeio(void) {
  int n;
  publicar(0, 500); publicar(1, 510); publicar(2, 14);
#ifdef EPS_DUAS_LEITURAS
  const CatEp *v = cat_episodio(2, 0);
  publicar(2, 62);
  n = cat_n_episodios(2);
  int soma = 0;
  for (int i = 0; i < n; i++) soma += v[i].episodio;
  printf("duas leituras: %d episodios pelo ponteiro velho, soma %d\n", n, soma);
#else
  const CatEp *v = cat_episodios(2, &n);
  assert(v == cat_episodio(2, 0) && n == 14);
  publicar(2, 62);
  percorrer(v, n);                       // a leitura ja feita segue inteira
  v = cat_episodios(2, &n);
  assert(v == cat_episodio(2, 0) && n == 62);
  percorrer(v, n);
  assert(!cat_episodios(3, &n) && n == 0);   // sem lista
  assert(cat_episodios(2 - TITULOS, &n) == v && n == 62);   // indice circular
#endif
}

// O mesmo com fios de verdade. Sem volta da fila no meio: o conteudo de uma
// faixa nao muda, entao ponteiro e quantidade de listas diferentes aparecem.
static int acabou;
static void *leitor(void *arg) {
  long lidas = 0;
  (void)arg;
  do {
    int n;
    const CatEp *v = cat_episodios(2, &n);
    percorrer(v, n);
    lidas++;
  } while (!__atomic_load_n(&acabou, __ATOMIC_ACQUIRE));
  assert(lidas > 0);
  return NULL;
}
static void republicarComLeitores(void) {
  pthread_t fio[2];
  for (int i = 0; i < 2; i++) assert(!pthread_create(&fio[i], NULL, leitor, NULL));
  for (int i = 0; i < REPUB; i++) publicar(2, i % 2 ? 62 : 14);
  __atomic_store_n(&acabou, 1, __ATOMIC_RELEASE);
  for (int i = 0; i < 2; i++) pthread_join(fio[i], NULL);
  assert(publicados < CAT_EP_MAX);
}

int main(void) {
  static const int tamanhos[] = {1, 10, 24, 511, 512, 513, 1023, 1024, 1025, 3, 2400, 62, CAT_EP_MAX, 7};
  CatItem *itens = calloc(TITULOS, sizeof *itens);
  int usados = 0, voltas = 0;
  unsigned r = 1;
  assert(itens);
  for (int i = 0; i < TITULOS; i++) {
    snprintf(itens[i].imdb, sizeof itens[i].imdb, "tt%07d", i + 1);
    strcpy(itens[i].tipo, "series");
  }
  cat_definir_tudo(itens, TITULOS, NULL, 0);
  republicarNoMeio();
  republicarComLeitores();
  cat_definir_tudo(itens, TITULOS, NULL, 0);   // as faixas somem, a fila continua
  usados = publicados;
  for (int passo = 1; passo <= 3000; passo++) {
    r = r * 1103515245u + 12345u;
    int k = (int)(r >> 16) % TITULOS;
    r = r * 1103515245u + 12345u;
    int s = (int)(r >> 16), n;
    n = s % 8 ? 1 + s % 90 : tamanhos[(s / 8) % (int)(sizeof tamanhos / sizeof *tamanhos)];
    memset(lote, 0, sizeof *lote * (size_t)n);
    for (int i = 0; i < n; i++) { lote[i].temporada = passo; lote[i].episodio = i + 1; }
    if (usados + n > CAT_EP_MAX) { memset(qtd, 0, sizeof qtd); usados = 0; voltas++; }
    assert(cat_definir_episodios_publicar(k, lote, n));
    usados += n; qtd[k] = n; marca[k] = passo;
    conferir();
  }
  assert(voltas > 20);
  printf("ok eps_blocos: %d republicacoes com leitores, 3000 listas, %d voltas da fila\n", REPUB, voltas);
  free(itens);
  return 0;
}
