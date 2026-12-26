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
static int lgVel(int *g, int *l) { const char *e = getenv("NUVIO_LUG_VEL"); *g = 96; *l = 310; return e ? atoi(e) : 0; }
static int lgCancelou, lgApagou;
static int lgAgendadas(DvrAgendamento *o, int n) {
  static const char *const T[2][2] = { { "Futebol de sexta", "Sky Sports" }, { "Dune: Prophecy", "HBO HD" } };
  int i, k = getenv("NUVIO_LUG_GRAV") ? 2 - lgCancelou : 0;
  for (i = 0; i < k && i < n && o; i++) {
    memset(&o[i], 0, sizeof o[i]);
    snprintf(o[i].titulo, sizeof o[i].titulo, "%s", T[i + lgCancelou][0]); snprintf(o[i].canalNome, sizeof o[i].canalNome, "%s", T[i + lgCancelou][1]); snprintf(o[i].canalId, sizeof o[i].canalId, "c%d", i + lgCancelou);
    o[i].ini = time(NULL) + 3600 * (i + lgCancelou); o[i].fim = o[i].ini + 3900; o[i].estado = i + lgCancelou ? DVR_AG_PENDENTE : DVR_AG_GRAVANDO;
  }
  return k;
}
static int lgSalvas(DvrGravacao *o, int n) {
  static const char *const T[3][3] = { { "Champions League hoje", "TNT Sports", "/dados/dvr/a.ts" }, { "Jornal Nacional", "Globo HD", "/usb/Nuvio/Gravacoes/b.ts" }, { "Severance", "BBC One HD", "/usb/Nuvio/Gravacoes/c.ts" } };
  static const int E[3] = { DVR_SMB_NAO_CONFIGURADO, DVR_SMB_PENDENTE, DVR_SMB_ENVIADO };
  int i, k = getenv("NUVIO_LUG_GRAV") ? 3 - lgApagou : 0;
  for (i = 0; i < k && i < n && o; i++) {
    memset(&o[i], 0, sizeof o[i]);
    snprintf(o[i].id, sizeof o[i].id, "g%d", i); snprintf(o[i].titulo, sizeof o[i].titulo, "%s", T[i][0]); snprintf(o[i].canalNome, sizeof o[i].canalNome, "%s", T[i][1]); snprintf(o[i].arquivoLocal, sizeof o[i].arquivoLocal, "%s", T[i][2]);
    o[i].ini = time(NULL) - 86400 * (3 - i); o[i].bytes = (unsigned long long)(i + 1) * 900ull << 20; o[i].smbEstado = E[i];
  }
  return k;
}
static int lgCancelar(const DvrAgendamento *a) { (void)a; lgCancelou++; return 1; }
static int lgApagarGrav(const char *id) { (void)id; lgApagou++; return 1; }
