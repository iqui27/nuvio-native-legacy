// Navegação do mural do Fluxo 00, sem janela, rede ou dados de usuário.
#define NV_N21_SO_CONTROLE
#include "ritmo21_palco.h"
#include "ritmo21_destaques.inc"
#include "ritmo21_mural.inc"
#include <assert.h>

const char *i18n(const char *texto) {
  assert(texto && *texto);
  return texto;
}

static void conferirTexto(int id, int tv) {
  rtmPeca rotulo = rtmLer(id, 0, tv);
  rtmPeca detalhe = rtmLer(id, 1, tv);
  assert(rotulo.icone && *rotulo.icone && rotulo.titulo && *rotulo.titulo);
  assert(!rotulo.descricao && !rotulo.nota);
  assert(!strcmp(rotulo.icone, detalhe.icone) && !strcmp(rotulo.titulo, detalhe.titulo));
  assert(detalhe.descricao && *detalhe.descricao);
  assert(!strstr(detalhe.descricao, "experimental"));
  if (!tv) {
    assert(!strstr(detalhe.descricao, "ao vivo"));
    assert(!detalhe.nota || !strstr(detalhe.nota, "ao vivo"));
  }
#if defined(NV_TPK) && !defined(NV_TPK40)
  if (id == 24) assert(detalhe.nota && strstr(detalhe.nota, "YouTube"));
#else
  if (id == 24) assert(!detalhe.nota);
#endif
#ifdef NV_WEBOS
  if (id == 12) assert(detalhe.nota && strstr(detalhe.nota, "webOS"));
#else
  if (id == 12) assert(!detalhe.nota);
#endif
}

static void conferir(int tv) {
  R21Quadro q = {.temTv = tv};
  q.numDestaques = rtDestaques(tv, q.mural);
  int total = tv ? 52 : 49;
#if !defined(NV_ANDROID) && !defined(NV_WEBOS) && !defined(NV_TPK) && !defined(__EMSCRIPTEN__)
  assert(rtmPosicao(&q, 40) < 0);
  --total;
#else
  assert(rtmPosicao(&q, 40) >= 0);
#endif
#if defined(NV_WEBOS) || defined(NV_TPK) || defined(__EMSCRIPTEN__) || defined(_WIN32)
  assert(rtmPosicao(&q, 46) < 0);
  total -= tv;
#else
  assert((rtmPosicao(&q, 46) >= 0) == tv);
#endif
  assert(q.numDestaques == total);
  for (int i = 47; i <= 48; ++i) assert((rtmPosicao(&q, i) >= 0) == tv);
  for (int i = 0; i < total; ++i) {
    assert(q.mural[i] >= 0 && q.mural[i] < 52);
    if (i) assert(q.mural[i] > q.mural[i - 1]);
    conferirTexto(q.mural[i], tv);
    int cel = rtmCelula(&q, i), x = cel % 10, y = cel / 10;
    assert(cel >= 0 && cel < 60);
    assert(x < 3 || x > 6 || y < 2 || y > 3);
    assert(rtmLente(cel) >= 0 && rtmLente(cel) < 8 && rtmCor(cel));
    if (i) assert(cel > rtmCelula(&q, i - 1));
  }
  // Travessia horizontal e vertical dos dois vazios, sem desviar a seta.
  assert(rtVizinho(&q, RT_DESTAQUE + 22, 1, 0) == RT_DESTAQUE + 23);
  assert(rtVizinho(&q, RT_DESTAQUE + 29, -1, 0) == RT_DESTAQUE + 28);
  assert(rtVizinho(&q, RT_DESTAQUE + 13, 0, 1) == RT_DESTAQUE + 35);
  assert(rtVizinho(&q, RT_DESTAQUE + 38, 0, -1) == RT_DESTAQUE + 16);
  assert(rtVizinho(&q, RT_DESTAQUE, -1, 0) == RT_DESTAQUE);
  assert(rtVizinho(&q, RT_DESTAQUE, 0, -1) == RT_DESTAQUE);

  // Busca em largura desde o rodapé. Todo ícone é acessível, toda seta é
  // reversível dentro da malha, e o limite inferior leva a Explorar.
  int fila[52], achou[52] = {0}, n = 0;
  int primeiro = rtVizinho(&q, RT_EXPLORAR, 0, -1) - RT_DESTAQUE;
  assert(primeiro >= 0 && primeiro < 52);
  achou[primeiro] = 1;
  fila[n++] = primeiro;
  for (int j = 0; j < n; ++j) {
    int id = RT_DESTAQUE + fila[j];
    const int setas[][2] = {{1,0}, {-1,0}, {0,1}, {0,-1}};
    for (int k = 0; k < 4; ++k) {
      int dx = setas[k][0], dy = setas[k][1];
      int dest = rtVizinho(&q, id, dx, dy);
      if (dest == RT_EXPLORAR) { assert(dy == 1); continue; }
      int d = dest - RT_DESTAQUE;
      assert(d >= 0 && d < 52 && rtmPosicao(&q, d) >= 0);
      if (dest == id) { assert(dy <= 0); continue; }
      assert(rtVizinho(&q, dest, -dx, -dy) == id);
      if (!achou[d]) { achou[d] = 1; fila[n++] = d; }
    }
  }
  assert(n == total);
  const int acoes[] = {RT_EXPLORAR, RT_CAPITULOS, RT_EXTRAS, RT_SAIR};
  for (int i = 0; i < 4; ++i) {
    int id = rtVizinho(&q, acoes[i], 0, -1);
    assert(id >= RT_DESTAQUE && id < RT_DESTAQUE + 52);
    assert(rtVizinho(&q, id, 0, 1) == RT_EXPLORAR);
  }
  printf("Mural com TV %d: %d de %d destaques acessíveis.\n", tv, n, total);
}

int main(void) {
  conferir(0);
  conferir(1);
  return 0;
}
