// Celulares de mentira para ajustes_r2_celular.inc: os testes e a copia de demonstracao mexem em `CK`.
static struct { int n, impede, estado, escopo, chamou, revogou, decidiu, iniciou; char cod[16]; CompDispositivo d[6]; } CK = { 0, 0, 0, 0, 0, 0, -1, 0, "482917", {
  { .celId = "cel-1", .nome = "Pixel da sala", .online = 1, .pushAtivo = 1 },
  { .celId = "cel-2", .nome = "iPhone da Marina", .escopoCasa = 1 },
  { .celId = "cel-3", .nome = "Galaxy do Téo", .pushAtivo = 1 } } };
static int clImpede(void) { return CK.impede; }
static int clLista(CompDispositivo *d, int max) {
  static int leu;
  int n;
  if (!leu) { leu = 1; if (getenv("NUVIO_CEL")) { CK.n = atoi(getenv("NUVIO_CEL")) % 10; CK.estado = atoi(getenv("NUVIO_CEL")) / 10; } }
  n = CK.n < max ? CK.n : max;
  memcpy(d, CK.d, (size_t)n * sizeof *d);
  if (n > 1) d[1].vistoEm = (uint32_t)time(NULL) - 3 * 86400;
  return n;
}
static int clCarregando(void) { return 0; }
static void clRecarregar(void) {}
static void clParear(int escopo) { CK.iniciou++; CK.escopo = escopo; if (!getenv("NUVIO_CEL")) CK.estado = COMP_PAR_PRONTO; }
static void clCancelar(void) { if (!getenv("NUVIO_CEL")) CK.estado = COMP_PAR_NENHUM; }
static void clPar(CompPareamentoInfo *p) {
  memset(p, 0, sizeof *p);
  p->estado = (CompParEstado)CK.estado; p->restanteS = 272; p->escopoCasa = CK.escopo;
  snprintf(p->codigo, sizeof p->codigo, "%s", CK.cod);
  snprintf(p->url, sizeof p->url, "https://example.test/c?c=%s", CK.cod);
  snprintf(p->pagina, sizeof p->pagina, "https://nuvio-exemplo.enderecocomprido.workers.dev/c");
  if (CK.estado == COMP_PAR_PENDENTE) { snprintf(p->celId, sizeof p->celId, "cel-1"); snprintf(p->celNome, sizeof p->celNome, "%s", CK.d[0].nome); }
}
static void clDecidir(const char *id, int sim) { (void)id; CK.decidiu = sim; CK.estado = sim ? COMP_PAR_CONFIRMADO : COMP_PAR_RECUSADO; if (sim && !CK.n) CK.n = 1; }
static int clChamar(const char *id) { (void)id; CK.chamou++; return 1; }
static int clRevogar(const char *id) { int i; CK.revogou++; for (i = 0; i < CK.n; i++) if (!strcmp(CK.d[i].celId, id)) { memmove(CK.d + i, CK.d + i + 1, (size_t)(CK.n - i - 1) * sizeof *CK.d); CK.n--; return 1; } return 0; }
