// Um celular de mentira para tecladocel.c: os testes e a copia de demonstracao mexem em `FK`.
static struct { int pode, pares, alcanca, estado, iniciou, cancelou, decidiu, chamou; unsigned abertos; char nome[64], cod[16]; } FK = { 1, 0, 1, 0, 0, 0, -1, 0, 0, "Pixel da sala", "482917" };
static int coPode(void) { return FK.pode; }
static int coPares(char *nome, size_t n) { if (FK.pares) snprintf(nome, n, "%s", FK.nome); return FK.pares; }
static int coChamar(char *nome, size_t n) { FK.chamou++; if (!FK.pares || !FK.alcanca) return 0; snprintf(nome, n, "%s", FK.nome); return 1; }
static void coCancelar(void) { FK.cancelou++; }
static unsigned coAbertos(char *nome, size_t n) { if (FK.abertos) snprintf(nome, n, "%s", FK.nome); return FK.abertos; }
static void coParear(void) { FK.iniciou++; FK.estado = COMP_PAR_PRONTO; }
static void coParearFim(void) { FK.estado = COMP_PAR_NENHUM; }
static int coPar(CompPareamentoInfo *p) {
  memset(p, 0, sizeof *p);
  p->estado = (CompParEstado)FK.estado; p->restanteS = 272;
  snprintf(p->codigo, sizeof p->codigo, "%s", FK.cod); snprintf(p->url, sizeof p->url, "https://example.test/c?c=%s", FK.cod);
  if (FK.estado == COMP_PAR_PENDENTE) { snprintf(p->celId, sizeof p->celId, "cel-1"); snprintf(p->celNome, sizeof p->celNome, "%s", FK.nome); }
  return 1;
}
static void coDecidir(const char *cel, int sim) { (void)cel; FK.decidiu = sim; FK.estado = sim ? COMP_PAR_CONFIRMADO : COMP_PAR_RECUSADO; if (sim) FK.pares = 1; }
#ifdef NV_DEMO_TECLADOCEL   // a copia de demonstracao anda sozinha
static void coPasso(int fase, float *pt, int senha) {
  static int foi = 0;
  float t = *pt;
  if (getenv("NUVIO_DEMO_VOO") && fase == F_VOO && t > 0.42f) *pt = 0.42f;   // congela no ar
  if (getenv("NUVIO_DEMO_SEM") && fase == F_CHAMANDO) { if (t > 6) *pt = TC_ESPERA_S + 1; return; }
  if (getenv("NUVIO_DEMO_PAR") && fase == F_CONVITE) FK.pares = 1;
  if (fase != F_ESCREVENDO) foi = 0;
  if (fase == F_CONECTAR && t > 5 && FK.estado == COMP_PAR_PRONTO) FK.estado = COMP_PAR_PENDENTE;
  if (fase == F_CHAMANDO && t > 4) FK.abertos++;
  if (fase == F_ESCREVENDO && t > 4 && !foi) { foi = 1; tecladocel_remetente(FK.nome); teclado_campo_receber(teclado_campo_id(), senha ? "SENHADEMOABCD" : "tv.exemplo.com:8080", 1); }
}
#endif
