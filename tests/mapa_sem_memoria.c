// Falta de memoria no fio que cruza o mapa do gosto (mapa.c, trabalhar e
// publicar): o retrato nao pode ficar "cruzando" para sempre, e o proximo
// pedido tem de tentar de novo. Cada alocacao do caminho falha uma vez.
#include <assert.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static int faltaNa = -1, alocacoes;   // a alocacao que falha; -1 = nenhuma
static int falhar(void) { return alocacoes++ == faltaNa; }
static void *mallocT(size_t n) { return falhar() ? NULL : malloc(n); }
static void *callocT(size_t n, size_t t) { return falhar() ? NULL : calloc(n, t); }
#define malloc mallocT
#define calloc callocT
#include "../src/mapa.c"
#undef malloc
#undef calloc

// So o que o caminho sem rede alcanca; o resto de mapa.c sai no --gc-sections.
char *rede_baixar(const char *u, int s) { (void)u; (void)s; abort(); }
char *dados_ler(const char *n) { (void)n; return NULL; }
int dados_gravar_leve(const char *n, const char *t) { (void)n; (void)t; return 1; }

static void preparar(void) {   // como mapa_pedir deixa antes de criar o fio
  fioVivo = 1; assinaturaFeita = 77;
  publicado.carregando = 1; publicado.revisao = ++revisaoPub;
  nSemTrab = 0; nVistosTrab = 0;
  alocacoes = 0;
}

int main(void) {
  int total, falhas = 0;
  preparar();
  assert(!trabalhar(NULL));
  assert(!fioVivo && !publicado.carregando && assinaturaFeita == 77);
  total = alocacoes;
  // sem, cache.s, cache.c e o rascunho do retrato final; as ultimas (cache a
  // regravar) falham sem afetar o retrato, que ja saiu.
  assert(total >= 4);
  for (int i = 0; i < total; i++) {
    unsigned antes;
    preparar();
    antes = revisaoPub;
    faltaNa = i;
    assert(!trabalhar(NULL));
    faltaNa = -1;
    assert(!fioVivo && !publicado.carregando);
    assert(publicado.revisao == revisaoPub && revisaoPub > antes);
    if (!assinaturaFeita) falhas++;
  }
  assert(falhas == 4);
  // Retrato parcial que falha: o fio segue, e quem encerra e o final.
  preparar();
  faltaNa = 0;
  publicar(NULL, 0, NULL, 0, NULL, 0, 1);
  faltaNa = -1;
  assert(publicado.carregando && assinaturaFeita == 77);
  printf("ok mapa_sem_memoria: %d alocacoes, %d encerram o cruzamento\n", total, falhas);
  return 0;
}
