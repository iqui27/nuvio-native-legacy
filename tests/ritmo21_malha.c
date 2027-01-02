// Malha local do mural do Ritmo 21: contrato estável dos destaques,
// recortes por plataforma/TV e navegação direcional sem abrir desenho/GL.
#include <assert.h>
#include <stdio.h>
#include "ritmo21_palco.h"
#include "ritmo21_destaques.inc"

static int contem(const R21Quadro *q, int destaque) {
  return rtmPosicao(q, destaque) >= 0;
}

static void preencher(R21Quadro *q, int temTv) {
  memset(q, 0, sizeof *q);
  q->numDestaques = rtDestaques(temTv, q->mural);
  assert(q->numDestaques > 0 && q->numDestaques <= rtmTotal);
  for (int i = 0; i < q->numDestaques; ++i) {
    assert(q->mural[i] >= 0 && q->mural[i] < rtmTotal);
    assert(rtmPosicao(q, q->mural[i]) == i);
    for (int j = i + 1; j < q->numDestaques; ++j) assert(q->mural[i] != q->mural[j]);
  }
  if (!temTv) {
    assert(!contem(q, rtmGravacoes) && !contem(q, rtmAoVivo) && !contem(q, rtmGuia));
  }
}

static void contagemPlataforma(void) {
  R21Quadro q;
  preencher(&q, 1);
#if defined(NV_ANDROID)
  assert(q.numDestaques == 52);
  assert(contem(&q, rtmModoNoite) && contem(&q, rtmGravacoes));
#elif defined(NV_WEBOS) || defined(NV_TPK) || defined(__EMSCRIPTEN__)
  assert(q.numDestaques == 51);
  assert(contem(&q, rtmModoNoite) && !contem(&q, rtmGravacoes));
#else
  assert(q.numDestaques == 51);
  assert(!contem(&q, rtmModoNoite) && contem(&q, rtmGravacoes));
#endif
  preencher(&q, 0);
#if defined(NV_ANDROID)
  assert(q.numDestaques == 49);
#elif defined(NV_WEBOS) || defined(NV_TPK) || defined(__EMSCRIPTEN__)
  assert(q.numDestaques == 49);
#else
  assert(q.numDestaques == 48);
#endif
}

static void malhaCheia(void) {
  R21Quadro q;
  memset(&q, 0, sizeof q);
  q.numDestaques = rtmTotal;
  for (int i = 0; i < rtmTotal; ++i) q.mural[i] = i;
  // Na malha completa os dois intervalos de quatro células preservam
  // a leitura em dez colunas e a última fileira ocupa 50..59.
  assert(rtmCelula(&q, 22) == 22 && rtmCelula(&q, 23) == 27);
  assert(rtmCelula(&q, 28) == 32 && rtmCelula(&q, 29) == 37);
  assert(rtmCelula(&q, 41) == 49 && rtmCelula(&q, 42) == 50);
  assert(rtmCelula(&q, 51) == 59);

  assert(rtVizinho(&q, RT_DESTAQUE + 22, 1, 0) == RT_DESTAQUE + 23);
  assert(rtVizinho(&q, RT_DESTAQUE + 23, -1, 0) == RT_DESTAQUE + 22);
  assert(rtVizinho(&q, RT_DESTAQUE + 28, 1, 0) == RT_DESTAQUE + 29);
  assert(rtVizinho(&q, RT_DESTAQUE + 29, -1, 0) == RT_DESTAQUE + 28);

  // As ilhas vazias não viram destino: a próxima célula válida na mesma
  // coluna é procurada na ordem estável de leitura, inclusive quando ela
  // fica imediatamente depois do intervalo visual.
  assert(rtVizinho(&q, RT_DESTAQUE + 22, 0, 1) == RT_DESTAQUE + 28);
  assert(rtVizinho(&q, RT_DESTAQUE + 28, 0, -1) == RT_DESTAQUE + 22);
  assert(rtVizinho(&q, RT_DESTAQUE, -1, 0) == RT_DESTAQUE);
  assert(rtVizinho(&q, RT_DESTAQUE + 51, 0, 1) == RT_EXPLORAR);

  // Subir dos comandos do rodapé escolhe a última fileira pela coluna
  // visual do comando, sem criar um controle extra de paginação.
  assert(rtVizinho(&q, RT_EXPLORAR, 0, -1) == RT_DESTAQUE + 45);
  assert(rtVizinho(&q, RT_CAPITULOS, 0, -1) == RT_DESTAQUE + 46);
  assert(rtVizinho(&q, RT_EXTRAS, 0, -1) == RT_DESTAQUE + 48);
  assert(rtVizinho(&q, RT_VOLTAR, 0, -1) == RT_DESTAQUE + 49);
}

static void invariantesRecorte(void) {
  R21Quadro q;
  for (int temTv = 0; temTv <= 1; ++temTv) {
    preencher(&q, temTv);
    for (int i = 0; i < q.numDestaques; ++i) {
      int id = RT_DESTAQUE + q.mural[i];
      int vizinho = rtVizinho(&q, id, 0, 0);
      assert(vizinho == id);
      int pos = rtmPosicao(&q, q.mural[i]);
      int celula = rtmCelula(&q, pos);
      assert(celula >= 0 && celula < 60);
    }
  }
  memset(&q, 0, sizeof q);
  assert(rtmPosicao(&q, 0) == -1);
  assert(rtVizinho(&q, RT_EXPLORAR, 0, -1) == RT_EXPLORAR);
}

int main(void) {
  contagemPlataforma();
  malhaCheia();
  invariantesRecorte();
  puts("ritmo21_malha: recortes, ilhas, ordem estável e vizinhança direcional OK");
  return 0;
}
