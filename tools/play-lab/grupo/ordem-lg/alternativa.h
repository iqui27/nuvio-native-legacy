// Somente para a bancada. Ordena chaves, sem mexer nos Streams nem na fila.
// Na mesma classe, os piores vêm primeiro. Em empate, o primeiro da fila
// recebe a maior promoção, mesmo se a ordem física do vetor for outra.
typedef struct {
  long multa, pontos;
  int grupo, faixa, classe, pos;
} ChaveLG;

static int compararLG(const void *pa, const void *pb) {
  const ChaveLG *a = pa, *b = pb;
  if (a->grupo != b->grupo) return a->grupo < b->grupo ? -1 : 1;
  if (a->faixa != b->faixa) return a->faixa < b->faixa ? -1 : 1;
  if (a->multa != b->multa) return a->multa < b->multa ? -1 : 1;
  if (a->classe != b->classe) return a->classe < b->classe ? -1 : 1;
  if (a->pontos != b->pontos) return a->pontos < b->pontos ? -1 : 1;
  return (a->pos < b->pos) - (a->pos > b->pos);
}

static int alternativaLG(const Stream *fontes, const char *alvo, const int *idx, long *pts,
                         const signed char *grp, const unsigned char *excl, int total) {
  if (total < 2) return 0;
  ChaveLG *v = malloc((size_t)total * sizeof *v);
  if (!v) return 0;
  int usados = 0, mp4 = 0, mudancas = 0;
  for (int q = 0; q < total; q++) {
    int g = grp ? grp[q] : 0;
    if (g < 0 || (excl && excl[q])) continue;
    const Stream *s = &fontes[idx ? idx[q] : ORD(q)];
    int c = classeMp4(s);
    v[usados++] = (ChaveLG){multasDeAlvo(s, alvo), pts[q], g, degrauRes(s), c, q};
    mp4 += c != 0;
  }
  if (!mp4 || mp4 == usados) { free(v); return 0; }
  qsort(v, (size_t)usados, sizeof *v, compararLG);
  for (int i = 0, fim; i < usados; i = fim) {
    fim = i + 1;
    while (fim < usados && v[i].grupo == v[fim].grupo && v[i].faixa == v[fim].faixa &&
           v[i].multa == v[fim].multa) fim++;
    int primeiro = i, hdr = 0;
    while (primeiro < fim && !v[primeiro].classe) primeiro++;
    if (primeiro == i || primeiro == fim) continue;
    // A última não MP4 tem a maior pontuação, inclusive se todas forem negativas.
    long teto = v[primeiro - 1].pontos;
    for (int k = i; k < primeiro && !hdr; k++) {
      int q = v[k].pos;
      hdr = nivelHdr(&fontes[idx ? idx[q] : ORD(q)]) >= 2;
    }
    for (int k = primeiro; k < fim; k++) {
      int q = v[k].pos;
      // Um perfil 5 limitado ainda conta no degrau das demais candidatas.
      if (hdr && perfil5(&fontes[idx ? idx[q] : ORD(q)])) {
        if (pts[q] > teto) { pts[q] = teto; mudancas++; }
      } else {
        long novo = teto + 1 + (k - primeiro);
        if (pts[q] < novo) { pts[q] = novo; mudancas++; }
      }
    }
  }
  free(v);
  return mudancas;
}
