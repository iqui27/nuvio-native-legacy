// Exercita os três pontos de decisão de streams.c com os dublês de rede
// e configuração do worker. A API simulada recomenda sempre a ordem inversa.
#define main worker_original
#define streamfit_agora_ms tempo_worker_original
#include "fontefalha_worker.c"
#undef streamfit_agora_ms
#undef main

static int pedidosIa, consentiu;
static int tipoIa, temporadaIa, episodioIa;
static char idiomaIa[32];
static _Atomic int pronta;
static uint64_t redeTeste = 1;
static Stream fontes[4];

uint64_t redemarca_atual(void) { return redeTeste; }
uint64_t streamfit_agora_ms(void) { return 12345; }
int farolconsent_llm_ativo(void) { return consentiu; }
const char *ajustes_tmdb_idioma(void) { return "pt-BR"; }
void audioext_alvo(const char *id) { (void)id; }
void marco(const char *nome) { (void)nome; }
int rede_url_final_curl(void) { return 0; }
int xtream_url_limitada(const char *url) { (void)url; return 0; }
int fonteregra_ativa(const FonteRegraCfg *c) { (void)c; return 0; }
int fonteregra_n(int plugin) { (void)plugin; return 0; }
int fonteregra_ordem_n(void) { return ordemUsoTeste ? 2 : 0; }
int fonteregra_regex_estado(void) { return 0; }
void fonteia_consultar(const FonteiaPedido *p, const FonteiaCand *c, int total) {
  assert(p->consentiu && p->vazaoMbps > 0 && total >= 2 && c);
  tipoIa = p->tipo; temporadaIa = p->temporada; episodioIa = p->episodio;
  if (!idiomaAudioTeste || !*ling_audio()) assert(!p->idiomasPreferidos);
  snprintf(idiomaIa, sizeof idiomaIa, "%s", p->idiomasPreferidos ? p->idiomasPreferidos : "");
  pedidosIa++;
}
int fonteia_ordem_pronta(const char *id, int total, int *rank, int tam) {
  assert(total >= 2 && total <= tam);
  if (!atomic_load(&pronta) || strcmp(id, iaConj)) return 0;
  for (int i = 0; i < total; i++) rank[i] = total - i - 1;
  return 1;
}

static void preparar(void) {
  resetar(); redeTeste++; pedidosIa = 0; consentiu = 1; vazaoTeste = 40000;
  stream_definir_alvo("tt123");
  ling_local_audio("");
  atomic_store(&pronta, 1);
  FonteFalhaConfig c = cfg(0, 0, 3);
  for (int i = 0; i < 4; i++) {
    fontes[i] = fonte(&c, 0, "", 0);
    fontes[i].addonIdentidade = 777;
    fontes[i].tamanhoBytes = UINT64_C(5000000000);
    fontes[i].arquivoReal = 1;
    strcpy(fontes[i].arquivo, "Show.S01E02.1080p.mkv");
    strcpy(fontes[i].audioIdiomas, "pt,en");
    snprintf(fontes[i].url, sizeof fontes[i].url, "https://cdn%d.invalid/2.mkv", i);
  }
}

static int tocar(int total) {
  stream_definir_lista(fontes, total);
  int indice = stream_primeira_boa_sessao(total, 1);
  assert(nHttp == 1 && !nPedidos);
  return indice;
}

static void filaReal(void) {
  preparar(); assert(tocar(2) == 1 && pedidosIa == 1);
  preparar(); atomic_store(&pronta, 0); assert(tocar(2) == 0 && pedidosIa == 1);
  preparar(); manualTeste = 1; assert(tocar(2) == 0 && !pedidosIa);
  preparar(); primeiraTeste = 1; assert(tocar(2) == 0 && !pedidosIa);
  preparar(); prioridadeTeste = 3; assert(tocar(2) == 0 && !pedidosIa);
  preparar(); ordemUsoTeste = FR_ORDEM_ESTRITA; assert(tocar(2) == 0 && !pedidosIa);
  preparar(); ordemUsoTeste = FR_ORDEM_DESEMPATE; assert(tocar(2) == 0 && !pedidosIa);
  preparar(); consentiu = 0; assert(tocar(2) == 0 && !pedidosIa);
  preparar(); vazaoTeste = 0; assert(tocar(2) == 0 && !pedidosIa);
  preparar(); stream_definir_lista(fontes, 2); stream_preferir(0);
  assert(stream_primeira_boa_sessao(2, 1) == 0 && nHttp == 1);
  preparar(); fontes[0].altura = 2160; assert(tocar(2) == 0 && pedidosIa == 1);
  preparar(); fontes[0].dolbyVision = 1; assert(tocar(2) == 0);
  preparar(); fontes[0].dolbyAtmos = 1; assert(tocar(2) == 0);
  preparar(); strcpy(fontes[1].audioIdiomas, "en"); assert(tocar(2) == 0);
  preparar(); strcpy(fontes[0].legendaIdiomas, "pt"); assert(tocar(2) == 0);
  preparar(); strcpy(fontes[1].descricao, "Extended"); assert(tocar(2) == 0);
  preparar(); strcpy(fontes[1].descricao, "Sem.cortes"); assert(tocar(2) == 0);
  preparar(); fontes[0].filtroLido = fontes[1].filtroLido = 1;
  fontes[0].filtro.valores[FONTEFILTRO_VISUAL] = 4; assert(tocar(2) == 0);
  preparar(); prioridadeTeste = 2;
  strcpy(fontes[0].descricao, "BluRay REMUX"); strcpy(fontes[1].descricao, "WEB-DL");
  assert(tocar(2) == 0);
  preparar(); stream_definir_lista(fontes, 2);
  for (int i = 0; i < 2; i++) for (int k = 0; k < 3; k++) {
    const Stream *s = stream_item(i);
    playhistorico_abrir(s, s->url);
    playhistorico_quadro(i == 0 ? 900 : 2400);
    playhistorico_resultado(1);
  }
  // A melhor rota já era a primeira antes do histórico. A IA não pode
  // inverter o empate mesmo quando a ordem local não precisou mudar.
  assert(stream_primeira_boa_sessao(2, 1) == 0 && pedidosIa == 1);
}

static IaFila congelar(int total, int separar) {
  int fila[] = {0, 1, 2, 3};
  long pts[] = {100, 100, 100, 100};
  signed char grupo[4] = {0};
  unsigned char acima[4] = {0};
  IaFila ia = {0};
  stream_definir_lista(fontes, total);
  iaDisparo(FONTEAUTO_MELHOR);
  assert(pedidosIa == 1);
  if (separar == 1) grupo[1] = 1;
  if (separar == 2) pts[1]++;
  if (separar == 3) acima[1] = 1;
  iaCongelar(&ia, fila, total, fila, pts, grupo, acima, stream_lista_geracao(), 1);
  return ia;
}

static void pedidoAlvo(void) {
  const char *ids[] = {"tt123:2:5", "tmdb:t1399:2:5", "kitsu:1:2:5", "mal:39:2:5"};
  for (size_t i = 0; i < sizeof ids / sizeof *ids; i++) {
    preparar(); stream_definir_alvo(ids[i]);
    for (int j = 0; j < 2; j++) strcpy(fontes[j].arquivo, "Show.S02E05.1080p.mkv");
    ling_local_audio("ja"); idiomaAudioTeste = i % 2;
    assert(tocar(2) == 1 && pedidosIa == 1);
    assert(tipoIa == FONTEIA_EPISODIO && temporadaIa == 2 && episodioIa == 5);
    assert(!strcmp(idiomaIa, idiomaAudioTeste ? "ja" : ""));
  }
  preparar(); stream_definir_alvo("tmdb:m1399"); assert(tocar(2) == 1 && pedidosIa == 1);
  assert(tipoIa == FONTEIA_FILME && !temporadaIa && !episodioIa);
  preparar(); stream_definir_alvo("tt123:0:5"); stream_definir_lista(fontes, 2);
  iaDisparo(FONTEAUTO_MELHOR);
  assert(pedidosIa == 1 && tipoIa == FONTEIA_EPISODIO && !temporadaIa && episodioIa == 5);
  const char *incertos[] = {"kitsu:41370:5", "kitsu:1:5", "tt123:2", "tt123::2",
    "tt123:1:2x", "tt123:1:2:3", "tt123:101:5", "tt123:1:2001", "tt123:99999999999999999:5"};
  for (size_t i = 0; i < sizeof incertos / sizeof *incertos; i++) {
    preparar(); stream_definir_alvo(incertos[i]);
    fontes[0].arquivoReal = fontes[1].arquivoReal = 0;
    assert(tocar(2) == 0 && !pedidosIa);
  }
  preparar(); stream_definir_alvo("kitsu:41370:5");
  assert(tocar(2) == 0 && !pedidosIa); // absoluto não invalida numeração local
}

static void identidade(void) {
  const char *outros[] = {"Show.S01E03.1080p.mkv", "Show.s02e02.mkv", "Show.1x03.mkv",
    "Show.S00E02.mkv", "Show.S01E03-1080p.mkv"};
  for (size_t i = 0; i < sizeof outros / sizeof *outros; i++) {
    preparar(); strcpy(fontes[1].arquivo, outros[i]);
    assert(tocar(2) == 0 && pedidosIa == 1);
    stream_definir_atual(0);
    assert(!stream_proxima_sem_perda(0) && stream_proxima_vod(0) == -1);
  }
  preparar();
  strcpy(fontes[0].infoHash, "AbCd"); strcpy(fontes[1].infoHash, "abcd");
  fontes[1].fileIdx = 1;
  IaFila ia = congelar(2, 0);
  assert(!ia.pares[0] && !ia.pares[1]);
  stream_definir_atual(0);
  assert(!stream_proxima_sem_perda(0) && stream_proxima_vod(0) == -1);
  fontes[1].fileIdx = 0; pedidosIa = 0;
  ia = congelar(2, 0); assert(ia.pares[0] == 2);
  fontes[1].fileIdx = -1; pedidosIa = 0;
  ia = congelar(2, 0); assert(ia.pares[0] == 2); // não informado não prova conflito

  const char *incertos[] = {"Show - 03.mkv", "Show.E03.mkv", "Show.S01E01-E02.mkv",
    "Show.S01E01E02.mkv", "Show.S01E01-02.mkv", "Show.S01E03/Show.1x02.mkv"};
  for (size_t i = 0; i < sizeof incertos / sizeof *incertos; i++) {
    preparar(); stream_definir_alvo("tt123:1:2"); strcpy(fontes[1].arquivo, incertos[i]);
    assert(tocar(2) == 1 && pedidosIa == 1);
  }
  preparar(); stream_definir_alvo("tt123:1:2");
  strcpy(fontes[1].arquivo, outros[0]); fontes[1].arquivoReal = 0; // torrentName
  assert(tocar(2) == 1);
}

static void rotasEpisodio(void) {
  preparar(); stream_definir_alvo("tmdb:t1399:1:2"); qualidadeTeste = "1080p";
  strcpy(fontes[0].arquivo, "Show.S01E03.1080p.mkv");
  FonteFalhaConfig c = cfg(0, 1, 2);
  int idx, serv, boa;
  char url[4096];
  for (int n = 1; n <= 2; n++) {
    stream_definir_lista(fontes, n);
    unsigned ger = stream_lista_geracao();
    FonteFalhaSessao *s = fontefalha_sessao_nova(&c, disponiveis, -1); assert(s);
    int tem = stream_falha_previa_parcial(s, ger, &idx, &serv, &boa);
    assert(tem == (n == 2) && idx == (tem ? 1 : -1) && boa == tem);
    assert(!nHttp && !nPedidos && !fontefalha_tentativas(s));
    fontefalha_sessao_liberar(s);
  }
  assert(stream_primeira_boa_sessao(2, 1) == 1 && nHttp == 1);
  stream_definir_atual(1);
  unsigned ger = stream_lista_geracao();
  FonteFalhaSessao *s = fontefalha_sessao_nova(&c, disponiveis, -1); assert(s);
  assert(stream_falha_semear_manual(s, 1, ger, fontes[1].url));
  assert(!stream_falha_tem_proxima(s, ger) && !stream_falha_proxima_sem_perda(s, ger));
  assert(verificar(s, ger, &idx, &serv, url) == FONTEFALHA_FIM && nHttp == 1);
  fontefalha_sessao_liberar(s);
  // O Next tem alvo próprio e usa exatamente a ordem inversa deste caso.
  StreamPreparo *p = stream_preparo_criar_alvo(fontes, 2, -1, "tmdb:t1399:1:3");
  assert(p && p->nc == 1 && p->candidatas[0].indice == 0);
  stream_preparo_liberar(p);
  // Uma escolha direta na folha continua explícita, mesmo para outra versão.
  stream_definir_lista(fontes, 2);
  ger = stream_lista_geracao();
  s = fontefalha_sessao_nova(&c, disponiveis, 0); assert(s);
  assert(stream_falha_verificar(s, ger, 0, foiCancelado, NULL, &idx, &serv, url, sizeof url) == FONTEFALHA_PROXIMA);
  assert(!idx && !strcmp(url, fontes[0].url));
  fontefalha_sessao_liberar(s);
}

static int depoisDaPrimeira(int i, void *u) {
  int *tocou = u;
  assert(!tocou[i]++);
  if (i == 0) { atomic_store(&pronta, 1); return 0; }
  return 1;
}

static void serie(void) {
  for (int pior = 0; pior < 3; pior++) {
    preparar();
    if (pior == 1) fontes[2].altura = 720;
    if (pior == 2) strcpy(fontes[2].arquivo, "Show.S01E03.1080p.mkv");
    IaFila ia = congelar(3, 0);
    int fila[] = {0, 1, 2}, tocou[3] = {0}, tentativas;
    atomic_store(&pronta, 0);
    iaAplicar(fila, 3, 0, &ia);
    assert(fila[0] == 0 && fila[1] == 1);
    int r = iaSerie(fila, 3, depoisDaPrimeira, NULL, tocou, &tentativas, &ia);
    assert(r == (pior ? 1 : 2) && tentativas == 2 && tocou[0] && tocou[r]);
    assert(pedidosIa == 1);
  }
  for (int separar = 1; separar <= 3; separar++) {
    preparar();
    IaFila ia = congelar(3, separar);
    int fila[] = {0, 1, 2};
    iaAplicar(fila, 3, 0, &ia);
    assert(fila[0] == 0 && fila[1] == 1 && fila[2] == 2);
  }
  preparar();
  IaFila ia = congelar(3, 0);
  int fila[] = {0, 1, 2};
  manualTeste = 1;
  iaAplicar(fila, 3, 0, &ia); assert(fila[0] == 0 && fila[1] == 1);
  manualTeste = 0;
  iaAplicar(fila, 3, 1, &ia); assert(fila[0] == 0 && fila[1] == 2);
  stream_definir_lista(fontes, 3);
  iaAplicar(fila, 3, 0, &ia); assert(fila[0] == 0); // mapa de outra geração
}

typedef struct {
  pthread_mutex_t trava;
  pthread_cond_t fim;
  int solta, falhaPrimeira;
} Corrida;

static int verificarCorrida(int i, void *u) {
  Corrida *c = u;
  if (i == 0) {
    struct timespec pausa = {0, 80000000};
    nanosleep(&pausa, NULL);
    return !c->falhaPrimeira;
  } else atomic_store(&pronta, 1); // resposta chega quando a segunda já serve
  return 1;
}
static void terminouCorrida(void *u) {
  Corrida *c = u;
  pthread_mutex_lock(&c->trava);
  c->solta = 1;
  pthread_cond_signal(&c->fim);
  pthread_mutex_unlock(&c->trava);
}
static int correr(IaPrioCtx *pc, int k, int falhaPrimeira) {
  Corrida c = {PTHREAD_MUTEX_INITIALIZER, PTHREAD_COND_INITIALIZER, 0, falhaPrimeira};
  int tentativas;
  atomic_store(&pronta, 0);
  int r = fonteparalela_soltando_prio(pc->fila, k, k, verificarCorrida, NULL, &c,
      &tentativas, 2000, terminouCorrida, iaPrioridadeCorrida, pc);
  assert(tentativas == k);
  pthread_mutex_lock(&c.trava);
  while (!c.solta) pthread_cond_wait(&c.fim, &c.trava);
  pthread_mutex_unlock(&c.trava);
  pthread_cond_destroy(&c.fim);
  pthread_mutex_destroy(&c.trava);
  return r;
}

static void corrida(void) {
  preparar();
  int fila[] = {0, 1, 2}, pin = -1;
  IaFila ia = congelar(3, 0);
  IaPrioCtx pc = {.ia = &ia, .fila = fila, .antecipada = -1};
  assert(correr(&pc, 2, 0) == 1);
  pc.pin = 1;
  assert(correr(&pc, 3, 0) == 0);
  pc.pin = 0; pc.antecipada = 0;
  assert(correr(&pc, 3, 0) == 0);
  assert(correr(&pc, 3, 1) == 2);
  const int *ord = iaPrioridadeCorrida(&pc, 3, &pin);
  assert(ord && pin == 0 && ord[0] == 0 && ord[1] == 2 && ord[2] == 1);
  pc.antecipada = -1; manualTeste = 1;
  assert(!iaPrioridadeCorrida(&pc, 3, &pin));
  preparar(); fontes[0].altura = 2160;
  ia = congelar(3, 0);
  // As duas 1080p podem empatar entre si. A corrida jamais pode entregar
  // uma delas enquanto a primeira 4K ainda estiver sendo verificada.
  assert(correr(&pc, 3, 0) == 0);
  assert(correr(&pc, 3, 1) == 2);
  ord = iaPrioridadeCorrida(&pc, 3, &pin);
  assert(ord && pin == 0 && ord[0] == 0 && ord[1] == 2);
  preparar(); fontes[2].altura = 720;
  ia = congelar(3, 0);
  assert(!iaPrioridadeCorrida(&pc, 3, &pin));
  preparar(); strcpy(fontes[1].arquivo, "Show.S01E03.1080p.mkv");
  ia = congelar(2, 0);
  assert(correr(&pc, 2, 0) == 0);
}

int main(void) {
  filaReal(); pedidoAlvo(); identidade(); rotasEpisodio(); serie(); corrida();
  stream_definir_lista(NULL, 0);
  puts("fonteia: fila real, cauda serial, corrida, histórico, episódios, idioma, prévia e escolhas explícitas OK");
  return 0;
}
