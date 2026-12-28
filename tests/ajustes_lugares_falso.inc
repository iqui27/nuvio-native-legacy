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
static int lgProcurar(NasRede *o, int n) { (void)n; SDL_Delay(5); o[0] = (NasRede){ "NAS-SALA", "192.168.0.20", "https://192.168.0.20:5006" }; o[1] = (NasRede){ "PC-ESCRITORIO", "192.168.0.34", "" }; return 2; }
static int lgPastas(DvrPasta *o, int n, char *e, size_t ne) { (void)n; (void)e; (void)ne; SDL_Delay(5); snprintf(o[0].nome, sizeof o[0].nome, "Filmes"); snprintf(o[1].nome, sizeof o[1].nome, "Backup"); return 2; }
static long lgOff, lgMoveu;
static int lgFotos(double *p, long *o) { *p = 2530; *o = 0; return getenv("NUVIO_LUG_FOTO") ? 7 : 0; }
static double lgFotoT(int i) { return 2500 + 10 * i; }
static void lgFotoDes(int i, GfxRect r, float raio, float a) { gfx_cor(r, raio / r.h, 0.2f + 0.1f * (float)i, 0.25f, 0.6f - 0.07f * (float)i, a); }
static int lgCompart(OpenSeekCompartInfo *c) { memset(c, 0, sizeof *c); c->valido = 1; c->offsetMs = lgOff; return getenv("NUVIO_LUG_FOTO") != NULL; }
static int lgMover(long ms) { lgMoveu = ms; lgOff -= ms; return 1; }
static int tnLigou, tnSaiu, tnDesistiu;
static void tnInfo(TailnetInfo *o) {   // NUVIO_LUG_TN: 0 fora, 1 desligado, 2 ligando, 3 esperando, 4 conectado
  const char *e = getenv("NUVIO_LUG_TN");
  memset(o, 0, sizeof *o); o->estado = e ? atoi(e) : TAILNET_DESLIGADO;
  if (o->estado == TAILNET_AGUARDANDO) snprintf(o->url, sizeof o->url, "https://login.tailscale.com/a/exemplo");
  if (o->estado == TAILNET_CONECTADO) { snprintf(o->conta, sizeof o->conta, "ana@exemplo.com"); o->nPares = 3; o->par[0] = (TailnetPar){ "nas-sala", "100.101.2.3", 1, 1 }; o->par[1] = (TailnetPar){ "pc-escritorio", "100.101.2.4", 0, 0 }; o->par[2] = (TailnetPar){ "servidor", "100.101.2.9", 1, 2 }; }
}
static int tnLigar(void) { return ++tnLigou; }
static void tnDesistir(void) { tnDesistiu++; }
static void tnDeixar(void) { tnSaiu++; }
