// O mesmo worker de produção e as fronteiras simuladas de fontefalha_worker.
// A única resposta diferente é o lote de disponibilidade, sem rede real.
#define NV_TEST_CACHE_LOTE
#define main main_fontefalha_worker
#include "fontefalha_worker.c"
#undef main

#define TB (1u << DEBRID_TB)
#define PM (1u << DEBRID_PM)
static int chamadas[DEBRID_N], quantos[DEBRID_N], limite[DEBRID_N], resolveu;
static char consulta[DEBRID_N][LOTE_MAX + 1];
static int grupoPendente = 1;

const char *i18n(const char *s) { return s; }
int addons_parcial_abas(AddonAba *out, int max) { (void)out; (void)max; return 0; }
int ajustes_fonte_prazo_ms(void) { return 3000; }
int fonteregra_grupo_pendente(const FonteRegraCfg *cfg, const char *nome, int plugin) {
  (void)cfg; (void)nome; (void)plugin; return grupoPendente;
}
int addons_pendente_grupo_min(int (*f)(const char *, int, void *), void *u) {
  return grupoPendente == 99 ? 99 : f("Addon B", 0, u);
}
int addons_pendente_antes_f(int idx, int (*f)(const char *, int, void *), void *u) {
  (void)idx; (void)f; (void)u; return 0;
}

int debrid_cache_lote(int q, const char (*h)[48], int n, signed char *r, unsigned t) {
  assert((q == DEBRID_TB || q == DEBRID_PM) && n > 0 && n <= LOTE_MAX && t == 2500);
  assert(!pthread_mutex_trylock(&verTrava)); // a rede não pode bloquear a UI
  if (resolveu) cacheConfirmar(&lista[0]);
  pthread_mutex_unlock(&verTrava);
  chamadas[q]++; quantos[q] += n;
  for (int i = 0; i < n; i++) {
    char ch = (char)tolower((unsigned char)h[i][0]);
    consulta[q][i] = ch;
    if (ch == 'a') { assert(q == DEBRID_TB || !(disponiveis & TB)); r[i] = 1; }
    else if (ch == 'b') r[i] = q == DEBRID_PM;
    else if (ch == 'c') r[i] = q == DEBRID_PM ? 0 : -1;
    else if (ch == 'd') r[i] = 0;
    else r[i] = -1;
  }
  if (trocar) stream_definir_lista(&substituta, 1);
  return n < limite[q] ? n : limite[q];
}

static void iniciarLote(unsigned ativos) {
  resetar(); disponiveis = ativos; resolveu = 0;
  for (int i = 0; i < DEBRID_N; i++) {
    chamadas[i] = quantos[i] = 0;
    limite[i] = LOTE_MAX;
    memset(consulta[i], 0, sizeof consulta[i]);
  }
}
static Stream linha(const FonteFalhaConfig *c, int i, char ch) {
  char hash[41] = {0};
  memset(hash, ch, 40);
  return fonte(c, i % 2, hash, i);
}
static void consultar(void) { cacheLoteConferir(1, 80, 1, stream_lista_geracao()); }

static void lotes(void) {
  FonteFalhaConfig c = cfg(1, 1, 2);
  Stream l[8];
  iniciarLote(TB | PM);
  for (int i = 0; i < 8; i++) l[i] = linha(&c, i, "AaBbCcdE"[i]);
  stream_definir_lista(l, 8); consultar();
  assert(!strcmp(consulta[DEBRID_PM], "bcde"));
  for (int i = 0; i < 8; i++) {
    assert(lista[i].cacheConsultado && lista[i].fileIdx == i);
    assert(lista[i].cacheNativo == (i < 4));
    assert(lista[i].foraDebrid == (i == 6));
  }
  consultar();
  assert(chamadas[DEBRID_TB] == 1 && chamadas[DEBRID_PM] == 1);
  assert(!nPedidos && !nHttp && !nP2P);
  iniciarLote(TB | PM | (1u << DEBRID_RD));
  stream_definir_lista(&l[6], 1); consultar();
  assert(!lista[0].foraDebrid); // o RD não foi consultado
  iniciarLote(TB | PM);
  limite[DEBRID_TB] = 3;
  limite[DEBRID_PM] = 1;
  stream_definir_lista(l, 8); consultar();
  assert(lista[3].cacheNativo && lista[3].cacheConsultado); // positivo PM vence o corte no TB
  for (int i = 4; i < 8; i++) assert(!lista[i].cacheConsultado && !lista[i].foraDebrid);
  iniciarLote(TB | PM);
  limite[DEBRID_TB] = 0;
  stream_definir_lista(&l[6], 1); consultar();
  assert(!lista[0].foraDebrid && !lista[0].cacheNativo);
  iniciarLote(TB | PM);
  trocar = 1; stream_definir_lista(&l[6], 1); consultar();
  assert(!chamadas[DEBRID_PM] && !lista[0].foraDebrid && !strcmp(lista[0].url, substituta.url));
  iniciarLote(TB | PM);
  resolveu = 1; stream_definir_lista(&l[6], 1); consultar();
  assert(lista[0].cacheNativo && !lista[0].foraDebrid);
  iniciarLote(TB | PM); stream_definir_lista(l, 8);
  cacheLoteConferir(2, 80, 1, stream_lista_geracao());
  cacheLoteConferir(1, 80, 1, stream_lista_geracao() - 1);
  assert(!chamadas[DEBRID_TB] && !chamadas[DEBRID_PM] && !lista[0].cacheConsultado);
}

static void orcamento(void) {
  FonteFalhaConfig c = cfg(1, 1, 2);
  Stream *l = calloc(81, sizeof *l); assert(l);
  for (int i = 0; i < 81; i++) l[i] = linha(&c, i, i % 2 ? 'a' : 'A');
  iniciarLote(TB | PM); stream_definir_lista(l, 81); consultar();
  assert(quantos[DEBRID_TB] == 80 && !chamadas[DEBRID_PM]);
  assert(lista[79].cacheNativo && !lista[80].cacheConsultado);
  iniciarLote(PM); stream_definir_lista(l, 81); consultar();
  assert(quantos[DEBRID_PM] == 1 && !lista[80].cacheConsultado);
  for (int i = 0; i < 80; i++) assert(lista[i].cacheNativo && lista[i].fileIdx == i);
  free(l);
}

static void previa(void) {
  FonteFalhaConfig c = cfg(0, 1, 2);
  FonteFiltroConfig filtro = {0};
  iniciarLote(TB | PM); qualidadeTeste = "1080p";
  Stream l[] = {fonte(&c, 0, "", 0), linha(&c, 1, 'b')};
  strcpy(l[0].url, "https://video.invalid/direct.mp4");
  stream_definir_lista(l, 2);
  pthread_mutex_lock(&verTrava);
  assert(primeiraComLink(&filtro, 0) && !primeiraComLink(&filtro, 1));
  preferida = 1;
  assert(!primeiraComLink(&filtro, 0)); // lembrada ainda pode ganhar
  preferida = -1;
  regraBloqueou = 1;
  pthread_mutex_unlock(&verTrava);
  int i, servico, qualidade;
  unsigned ger = stream_lista_geracao();
  FonteFalhaSessao *s = fontefalha_sessao_nova(&c, disponiveis, -1); assert(s);
  assert(stream_falha_previa_parcial(s, ger, &i, &servico, &qualidade));
  assert(i == 0 && servico == FONTEFALHA_DIRETA && qualidade);
  assert(!fontefalha_tentativas(s) && regraBloqueou && preferida == -1);
  assert(!nPedidos && !nHttp && !chamadas[DEBRID_TB] && !chamadas[DEBRID_PM]);
  assert(!stream_falha_previa_parcial(s, ger - 1, &i, &servico, &qualidade) && i == -1 && !qualidade);
  fontefalha_sessao_liberar(s);
  l[1] = linha(&c, 0, 'b');
  stream_definir_lista(l, 2); ger = stream_lista_geracao();
  s = fontefalha_sessao_nova(&c, disponiveis, -1); assert(s);
  assert(stream_falha_previa_parcial(s, ger, &i, &servico, &qualidade) && !qualidade);
  assert(fontefalha_limitar_parcial(s, i, servico));
  char url[4096]; errar = 1;
  assert(verificar(s, ger, &i, &servico, url) == FONTEFALHA_ESPERAR);
  assert(verificar(s, ger, &i, &servico, url) == FONTEFALHA_ESPERAR);
  assert(fontefalha_tentativas(s) == 1 && nHttp + nPedidos == 1);
  fontefalha_sessao_liberar(s);
}
static void incompatibilidadeProvisoria(void) {
  FonteFalhaConfig c = cfg(0, 1, 2);
  FonteFiltroConfig filtro = {0};
  iniciarLote(TB | PM); qualidadeTeste = "1080p";
  ocultarDvTeste = 1;
  stream_definir_tela(0, 0);
  Stream l[] = {fonte(&c, 0, "", 0), fonte(&c, 1, "", 0)};
  l[0].dolbyVision = 1;
  strcpy(l[0].rotulo, "1080p dvhe.05");
  strcpy(l[0].url, "https://video.invalid/dv.mp4");
  strcpy(l[1].url, "https://video.invalid/sdr.mp4");
  stream_definir_lista(l, 1);
  unsigned ger = stream_lista_geracao();
  int i, servico, qualidade;
  char url[4096];
  assert(incompatRegra(&lista[0]) && !incompatOculta(&lista[0]));
  assert(!primeiraComLink(&filtro, 0));
  // Nem a prioridade menor do add-on pendente garante esta escolha.
  assert(!stream_auto_pode_decidir(-1, 0, 0, 0));
  assert(stream_auto_pode_decidir(-1, 0, 1, 0));
  assert(stream_auto_pode_decidir(-1, 0, 0, 1));
  assert(stream_auto_pode_decidir(0, 0, 0, 0));
  grupoPendente = 99;
  assert(stream_auto_pode_decidir(-1, 0, 0, 0));
  grupoPendente = 1;
  FonteFalhaSessao *s = fontefalha_sessao_nova(&c, disponiveis, -1); assert(s);
  assert(stream_falha_previa_parcial(s, ger, &i, &servico, &qualidade) && i == 0 && !qualidade);
  assert(fontefalha_limitar_parcial(s, i, servico));
  assert(verificar(s, ger, &i, &servico, url) == FONTEFALHA_ESPERAR);
  assert(!fontefalha_tentativas(s) && !nHttp);
  fontefalha_sessao_liberar(s);
  // A fonte ainda está visível para escolha explícita.
  s = fontefalha_sessao_nova(&c, disponiveis, 0); assert(s);
  assert(stream_falha_verificar(s, ger, 0, foiCancelado, NULL, &i, &servico, url, sizeof url)
         == FONTEFALHA_PROXIMA && i == 0 && nHttp == 1);
  fontefalha_sessao_liberar(s);
  stream_lista_acrescentar(&l[1], 1, 1);
  assert(stream_lista_geracao() == ger && stream_n() == 2);
  assert(incompatOculta(&lista[0]) && !incompatOculta(&lista[1]));
  s = fontefalha_sessao_nova(&c, disponiveis, -1); assert(s);
  assert(stream_falha_previa_parcial(s, stream_lista_geracao(), &i, &servico, &qualidade));
  assert(i == 1 && qualidade);
  fontefalha_sessao_liberar(s);
  stream_definir_tela(-1, -1);
  puts("play compatibilidade: PASS (DV sem fallback aguarda SDR, escolha manual preservada)");
}
int main(void) {
  lotes(); orcamento(); previa(); incompatibilidadeProvisoria();
  stream_definir_lista(NULL, 0);
  puts("play disponibilidade: PASS (80 fontes, 1 hash PM, 0 consultas PM após lote TB positivo, prévia sem rede)");
  return 0;
}
