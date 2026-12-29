// O controle e o desenho compartilham a mesma malha. O número de um destaque
// no roteiro é estável. Só a sua posição pode mudar de uma plataforma a outra.
enum {
  rtmModoNoite = 40, rtmGravacoes = 46, rtmAoVivo = 47, rtmGuia = 48,
  rtmTotal = 52
};

static inline int rtmPosicao(const R21Quadro *q, int destaque) {
  for (int i = 0; i < q->numDestaques; ++i)
    if (q->mural[i] == destaque) return i;
  return -1;
}

// 10 × 6 com dois intervalos de quatro células para a marca e a descrição.
// A última fileira incompleta fica centralizada, inclusive para o direcional.
static inline int rtmCelula(const R21Quadro *q, int pos) {
  if (pos < 23) return pos;
  if (pos < 29) return pos + 4;
  return pos + 8 + (pos >= 42 ? (rtmTotal - q->numDestaques) / 2 : 0);
}

static int rtDestaques(int temTv, int *mural) {
  int n = 0;
  for (int i = 0; i < rtmTotal; ++i) {
    if (!temTv && i >= rtmGravacoes && i <= rtmGuia) continue;
    // Mesmas plataformas de modonoite_suportado e dvr_suportado, sem abrir
    // o player ou inicializar o gravador no guia de apresentação.
#if !defined(NV_ANDROID) && !defined(NV_WEBOS) && !defined(NV_TPK) && !defined(__EMSCRIPTEN__)
    if (i == rtmModoNoite) continue;
#endif
#if defined(NV_WEBOS) || defined(NV_TPK) || defined(__EMSCRIPTEN__) || defined(_WIN32)
    if (i == rtmGravacoes) continue;
#endif
    mural[n++] = i;
  }
  return n;
}

static int rtVizinho(const R21Quadro *q, int id, int dx, int dy) {
  int pos = rtmPosicao(q, id - RT_DESTAQUE);
  if (pos < 0) {
    if (dy >= 0 || !q->numDestaques) return id;
    // Seta para cima a partir de um dos comandos do rodapé.
    int coluna = id == RT_EXPLORAR ? 3 : id == RT_CAPITULOS ? 4 : id == RT_EXTRAS ? 6 : 7;
    for (int i = q->numDestaques - 1; i >= 0; --i)
      if (rtmCelula(q, i) % 10 == coluna) return RT_DESTAQUE + q->mural[i];
    return id;
  }
  if (!dx && !dy) return id;
  int celula = rtmCelula(q, pos);
  int passo = dx < 0 || dy < 0 ? -1 : 1;
  // As posições estão em ordem de leitura. O primeiro alinhado na direção
  // pedida é também o mais próximo, mesmo quando se atravessa a ilha central.
  for (int i = pos + passo; i >= 0 && i < q->numDestaques; i += passo) {
    int viz = rtmCelula(q, i);
    if (dx ? viz / 10 == celula / 10 : viz % 10 == celula % 10)
      return RT_DESTAQUE + q->mural[i];
  }
  return dy > 0 ? RT_EXPLORAR : id;
}
