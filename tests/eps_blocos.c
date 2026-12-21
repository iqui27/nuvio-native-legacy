// A fila de episodios guarda as faixas em blocos do heap (catalogo.c,
// epReservar). Compara com um modelo: cada titulo devolve exatamente a ultima
// lista gravada, a volta da fila apaga todas as outras e a memoria de uma
// faixa e contigua, com listas pequenas, no limite do bloco e do tamanho do teto.
#include <assert.h>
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
static CatEp lote[CAT_EP_MAX];
static int qtd[TITULOS], marca[TITULOS];

static void conferir(void) {
  for (int k = 0; k < TITULOS; k++) {
    assert(cat_n_episodios(k) == qtd[k]);
    if (!qtd[k]) continue;
    const CatEp *v = cat_episodio(k, 0);
    assert(v);
    for (int i = 0; i < qtd[k]; i++) {
      assert(cat_episodio(k, i) == v + i);
      assert(v[i].temporada == marca[k] && v[i].episodio == i + 1);
    }
  }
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
  printf("ok eps_blocos: 3000 listas, %d voltas da fila\n", voltas);
  free(itens);
  return 0;
}
