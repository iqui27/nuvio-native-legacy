// O INDICE POR IMDb E O ACRESCIMO NO LUGAR VAGO (catalogo.c, 23/12/2026).
//
// cat_indice_por_imdb e cat_indice_titulo passaram a procurar por hash, e
// cat_acrescentar_lote a escrever na folga do bloco em vez de copiar o acervo.
// Nenhum dos dois pode mudar resposta: aqui cada um e comparado com a varredura
// original, escrita de novo abaixo, depois de cada tipo de mudanca no catalogo.
#include "../src/catalogo.h"
#include "../src/idbase.h"
#include "../src/progresso.h"
#include <assert.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

// Dubles do que catalogo.c pede para ligar sozinho.
int ajustes_idioma(void) { return 1; }
int perfis_ativo(void) { return 1; }
const char *i18n(const char *s) { return s; }
const char *dados_dir(void) { return ""; }
const char *sessao_usuario(void) { return ""; }
const char *desc_genero_pt(const char *g) { return g; }
int prog_ler(ProgRegistro *s, int max) { (void)s; (void)max; return 0; }
int prog_gravar_local_video(const char *i, int t, int e, double p, double d, int k, const char *v) {
  (void)i; (void)t; (void)e; (void)p; (void)d; (void)k; (void)v; return 1;
}

static int refIndice(const char *imdb) {
  if (!imdb || !imdb[0]) return -1;
  for (int i = 0; i < cat_n(); i++) {
    const CatItem *c = cat_item(i);
    if (c && c->imdb[0] && idbase_mesmo(c->imdb, imdb)) return i;
  }
  return -1;
}

static int refTitulo(const char *imdb, int preferido) {
  int m = cat_n(), primeiro = -1, comEps = -1, prefOk = 0;
  const CatItem *c;
  if (!imdb || !imdb[0] || m < 1) return -1;
  if (preferido >= 0 && preferido < m && (c = cat_item(preferido)) &&
      c->imdb[0] && idbase_mesmo(c->imdb, imdb)) {
    if (cat_n_episodios(preferido) > 0) return preferido;
    prefOk = 1;
  }
  for (int i = 0; i < m && comEps < 0; i++) {
    c = cat_item(i);
    if (!c || !c->imdb[0] || !idbase_mesmo(c->imdb, imdb)) continue;
    if (primeiro < 0) primeiro = i;
    if (cat_n_episodios(i) > 0) comEps = i;
  }
  return comEps >= 0 ? comEps : prefOk ? preferido : primeiro;
}

// Todo formato de id que ja apareceu: IMDb com e sem episodio, anime com
// episodio absoluto, TMDB, canal, e os degenerados (vazio, so sufixo).
static void idAleatorio(char *d, size_t tam) {
  int k = rand() % 40, t = rand() % 3, e = rand() % 4;
  switch (rand() % 14) {
    case 0: case 1: case 2: snprintf(d, tam, "tt%d", k); break;
    case 3: case 4: snprintf(d, tam, "tt%d:%d:%d", k, t, e); break;
    case 5: snprintf(d, tam, "tt%d:%d", k, t); break;
    case 6: snprintf(d, tam, "kitsu:%d", k); break;
    case 7: snprintf(d, tam, "kitsu:%d:%d", k, e); break;
    case 8: snprintf(d, tam, "kitsu:%d:%d:%d", k, t, e); break;
    case 9: snprintf(d, tam, "tmdb:%d", k); break;
    case 10: snprintf(d, tam, "cs:channel:globo-%d", k); break;
    case 11: snprintf(d, tam, "%s", (const char *[]){ "", "kitsu", ":1", "::2", "tt", "tt3::4", "a:1b:2", "tt3:" }[rand() % 8]); break;
    case 12: snprintf(d, tam, "tt%d:%d:%d:%d", k, t, e, t); break;
    default: snprintf(d, tam, "x%d:y%d:%d", k, t, e); break;
  }
}

static int conferidos;
static void conferir(void) {
  char id[64];
  for (int i = 0; i < 400; i++) {
    int r, p = rand() % (cat_n() + 3) - 1;
    idAleatorio(id, sizeof id);
    r = refIndice(id);
    if (cat_indice_por_imdb(id) != r) {
      printf("FALHA %s: indice %d, varredura %d\n", id, cat_indice_por_imdb(id), r); abort();
    }
    assert(cat_indice_titulo(id, p) == refTitulo(id, p));
    conferidos++;
  }
  for (int i = 0; i < cat_n(); i++)
    assert(cat_indice_por_imdb(cat_item(i)->imdb) == refIndice(cat_item(i)->imdb));
}

static void encher(CatItem *v, int n) {
  memset(v, 0, sizeof *v * (size_t)n);
  for (int i = 0; i < n; i++) {
    idAleatorio(v[i].imdb, sizeof v[i].imdb);
    snprintf(v[i].tipo, sizeof v[i].tipo, "%s", rand() & 1 ? "movie" : "series");
    snprintf(v[i].titulo, sizeof v[i].titulo, "T%d-%d", i, rand());
    snprintf(v[i].backdrop, sizeof v[i].backdrop, "http://a/%d", rand());
    v[i].mal = rand();                 // um campo do fim da struct
  }
}

static void publicar(CatItem *v, int n) {
  CatFileira f[2];
  memset(f, 0, sizeof f);
  snprintf(f[0].chave, sizeof f[0].chave, "continue_watching"); f[0].ini = 0; f[0].n = 5;
  snprintf(f[1].chave, sizeof f[1].chave, "outra"); f[1].ini = 5; f[1].n = n - 5;
  cat_definir_tudo(v, n, f, 2);
}

// Leitor sem trava durante os acrescimos: todo item visivel esta inteiro. Ele
// faz o papel do DESENHO, entao e ele quem vira o quadro: cat_quadro noutro fio
// liberaria o bloco no meio da varredura, o que o app nunca faz (com a maquina
// cheia, 69 de 400 execucoes caiam assim).
static int parar, quadros;
static void *leitor(void *u) {
  (void)u;
  while (!__atomic_load_n(&parar, __ATOMIC_ACQUIRE)) {
    int n;
    cat_quadro();
    __atomic_add_fetch(&quadros, 1, __ATOMIC_RELEASE);
    n = cat_n();
    for (int i = 0; i < n; i++) {
      const CatItem *c = cat_item(i);
      if (c && i >= 60) assert(!strcmp(c->tipo, "movie") || !strcmp(c->tipo, "series"));
    }
    (void)cat_indice_por_imdb("tt7");
  }
  return NULL;
}

int main(void) {
  static CatItem v[200], lote[70];
  srand(7);
  assert(cat_indice_por_imdb("tt1") == -1 && cat_indice_por_imdb("") == -1 && cat_indice_por_imdb(NULL) == -1);
  for (int volta = 0; volta < 60; volta++) {
    int n = 20 + rand() % 120, q, idx[70], antes;
    CatEp ep; memset(&ep, 0, sizeof ep); ep.temporada = ep.episodio = 1;
    encher(v, n);
    publicar(v, n); conferir();
    cat_definir_episodios(rand() % n, &ep, 1); conferir();

    // Acrescimo que cabe na folga: mesmo bloco, indices no fim, itens iguais.
    q = 1 + rand() % 30; encher(lote, q); antes = cat_n();
    { const CatItem *bloco = cat_item(0);
      assert(cat_acrescentar_lote(lote, q, idx) == q && cat_n() == antes + q);
#ifndef __EMSCRIPTEN__
      assert(cat_item(0) == bloco);
#endif
      for (int i = 0; i < antes; i++) assert(!strcmp(cat_item(i)->titulo, v[i].titulo));
      for (int i = 0; i < q; i++) {
        assert(idx[i] == antes + i && !memcmp(cat_item(idx[i]), &lote[i], sizeof *lote));
        assert(cat_n_episodios(idx[i]) == 0);
      } }
    conferir();
    // E o que nao cabe (o segundo passa de 64): troca de bloco, mesmo contrato.
    q = 64 + rand() % 6; encher(lote, q); antes = cat_n();
    assert(cat_acrescentar_lote(lote, q, NULL) == q && cat_n() == antes + q);
    for (int i = 0; i < q; i++) assert(!memcmp(cat_item(antes + i), &lote[i], sizeof *lote));
    for (int i = 0; i < n; i++) assert(!strcmp(cat_item(i)->titulo, v[i].titulo));
    conferir();

    encher(lote, 1); assert(cat_acrescentar(lote) >= 0); conferir();
    cat_tirar_item_da_fileira(rand() % 5); conferir();       // desloca no lugar
    encher(lote, 8); cat_trocar_continuar(lote, 8); conferir();
    encher(lote, 20); assert(cat_acrescentar_lote(lote, 20, NULL) == 20); conferir();
    cat_quadro(); cat_quadro();
  }
  printf("ok  %d procuras iguais a varredura\n", conferidos);

  encher(v, 200); publicar(v, 200);
  { pthread_t t; pthread_create(&t, NULL, leitor, NULL);
    for (int i = 0; i < 300; i++) {
      encher(lote, 3); cat_acrescentar_lote(lote, 3, NULL);
      if (i % 40 == 39) publicar(v, 200);
      if (i % 40 == 39) {              // a fila de aposentados tem teto: espera o quadro
        int q = __atomic_load_n(&quadros, __ATOMIC_ACQUIRE);
        while (__atomic_load_n(&quadros, __ATOMIC_ACQUIRE) < q + 2) usleep(200);
      }
    }
    __atomic_store_n(&parar, 1, __ATOMIC_RELEASE); pthread_join(t, NULL); }
  printf("ok  leitor sem trava durante o acrescimo\n");

  { struct timespec a, b; volatile int s = 0; double velho, novo;
    clock_gettime(CLOCK_MONOTONIC, &a);
    for (int i = 0; i < 20000; i++) s += refIndice("tt99999");
    clock_gettime(CLOCK_MONOTONIC, &b);
    velho = (b.tv_sec - a.tv_sec) * 1e6 + (b.tv_nsec - a.tv_nsec) / 1e3;
    clock_gettime(CLOCK_MONOTONIC, &a);
    for (int i = 0; i < 20000; i++) s += cat_indice_por_imdb("tt99999");
    clock_gettime(CLOCK_MONOTONIC, &b);
    novo = (b.tv_sec - a.tv_sec) * 1e6 + (b.tv_nsec - a.tv_nsec) / 1e3;
    printf("medida: %d itens, procura %.2f us -> %.3f us\n", cat_n(), velho / 20000, novo / 20000); }
  return 0;
}
