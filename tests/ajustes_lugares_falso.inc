// Lugares de mentira (Armazenamento). NUVIO_LUG: 0 sem medida, 1 so a TV, 2 com pendrive (padrao),
// 3 com a TV quase cheia. O que se "apaga" some.
static struct { int modo, apagou, tocando, apagando; Lugar l[LUGAR_N]; } LK = { -1, 0, 0, 0, { { 0 } } };
static int lgMedir(Lugar *l) {
  if (LK.modo < 0) {
    const char *e = getenv("NUVIO_LUG");
    LK.modo = e ? atoi(e) : 2;
    LK.l[LUGAR_TV] = (Lugar){ 1, 8ull << 30, LK.modo == 3 ? 410ull << 20 : 2ull << 30, 0, 0, 0, 620ull << 20 };
    if (LK.modo == 2) LK.l[LUGAR_USB] = (Lugar){ 1, 64ull << 30, 21ull << 30, 18ull << 30, 4ull << 30, 14ull << 30, 0 };
  }
  memcpy(l, LK.l, sizeof LK.l);
  return LK.modo > 0;
}
static int lgApagar(int q) {
  int i;
  LK.apagou |= q;
  for (i = 0; i < LUGAR_N; i++) {
    if (q & LUGAR_FILMES) { LK.l[i].livre += LK.l[i].filmes; LK.l[i].filmes = 0; }
    if (q & LUGAR_IMAGENS) { LK.l[i].livre += LK.l[i].imagens; LK.l[i].imagens = 0; }
  }
  return 1;
}
static int lgApagando(void) { return LK.apagando; }
static int lgTocando(void) { return LK.tocando; }
