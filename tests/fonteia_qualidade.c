// Exercita os três pontos de decisão de streams.c com os dublês de rede
// e configuração do worker. A API simulada recomenda sempre a ordem inversa.
#define main worker_original
#define streamfit_agora_ms tempo_worker_original
#include "fontefalha_worker.c"
#undef streamfit_agora_ms
#undef main

// Além do caminho síncrono, controlar a publicação dos vereditos entre fios
// reais. Contar no broadcast de fonteparalela, já sob a trava da corrida.
static int corridaSincrona;
static pthread_mutex_t travaSondas = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t sinalSondas = PTHREAD_COND_INITIALIZER;
static int publicadas, liberarTerceira;
static int publicarSonda(pthread_cond_t *cv) {
  pthread_mutex_lock(&travaSondas);
  publicadas++;
  pthread_cond_broadcast(&sinalSondas);
  pthread_mutex_unlock(&travaSondas);
  return pthread_cond_broadcast(cv);
}
static void aguardarSondas(int quantas) {
  struct timespec limite;
  clock_gettime(CLOCK_REALTIME, &limite); limite.tv_sec += 5;
  pthread_mutex_lock(&travaSondas);
  while (quantas ? publicadas < quantas : !liberarTerceira)
    assert(!pthread_cond_timedwait(&sinalSondas, &travaSondas, &limite));
  pthread_mutex_unlock(&travaSondas);
}
#define pthread_create(...) (corridaSincrona ? EAGAIN : pthread_create(__VA_ARGS__))
#define pthread_cond_broadcast publicarSonda
#include "../src/fonteparalela.c"
#undef pthread_cond_broadcast
#undef pthread_create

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

typedef struct { unsigned rodada, conferidas, indisponiveis; } Sondas;

static int verificar404(int i, void *ctx) {
  Sondas *s = ctx;
  assert(i >= 0 && i < 3 && !(s->conferidas & (1u << i)));
  s->conferidas |= 1u << i;
  if (!(s->indisponiveis & (1u << i))) return 1;
  int ok = fa_manter_sem_resposta(23, 404, i == 0, 1);
  assert(!ok);
  if (i == 0) fa_concluir(s->rodada, i, ok);
  return ok;
}

enum { OUTRA_4K, AMBAS_4K_FALHAM, UNICA_4K, CORTES };

// Recorte da decisão observada na TCL. A captura mostra 404 e 1080p, mas
// não informa as edições, o HDR nem se outra 4K servia. As alternativas
// abaixo são sintéticas. A fila vem da pontuação real em Qualidade máxima,
// com o mesmo grupo, idioma e origem para todas as candidatas.
static int corridaApos404(int caso) {
  preparar();
  ling_local_audio("pt");
  idiomaAudioTeste = 1;
  fontes[0].altura = 2160;
  fontes[1].altura = caso == CORTES ? 2160 : 1080;
  fontes[2].altura = caso == UNICA_4K ? 720 : 2160;
  for (int i = 0; i < 3; i++) {
    snprintf(fontes[i].rotulo, sizeof fontes[i].rotulo, "%dp HDR", fontes[i].altura);
    snprintf(fontes[i].arquivo, sizeof fontes[i].arquivo, "Movie.%s.%dp.HDR.mkv",
             caso == CORTES && i == 1 ? "Theatrical" : "Extended", fontes[i].altura);
  }
  stream_definir_lista(fontes, 3);
  unsigned ger = stream_lista_geracao();
  iaDisparo(FONTEAUTO_MELHOR);
  long pts[3];
  unsigned char acima[3], excl[3] = {0};
  signed char grupo[3];
  int fila[3], ordem[] = {0, 1, 2};
  for (int i = 0; i < 3; i++) {
    const Stream *s = stream_item(i);
    pts[i] = pontos(s);
    grupo[i] = grupoDe(i);
    acima[i] = acimaDoTetoAuto(s);
  }
  assert(fonteauto_fila_o(FONTEAUTO_MELHOR, 3, -1, pts, acima, excl, grupo, NULL, 0, 3, fila) == 3);
  assert(fonteparalela_prefixo(fila, 3, 3, prontaNoDebrid, NULL) == 3);
  IaFila ia = {0};
  iaCongelar(&ia, fila, 3, ordem, pts, grupo, acima, ger, 1);
  atomic_store(&pronta, 0);
  iaAplicar(fila, 3, 0, &ia);
  // A resolução põe a segunda 4K antes de 1080p. Entre edições empatadas
  // a ordem do add-on põe a de cinema à frente da outra estendida.
  if (caso == CORTES) assert(pts[0] == pts[1] && pts[1] == pts[2]);
  assert(fila[0] == 0 && fila[1] == (caso == CORTES || caso == UNICA_4K ? 1 : 2));
  Sondas s = {.rodada = fa_nova_rodada(), .indisponiveis = 1u};
  if (caso == AMBAS_4K_FALHAM) s.indisponiveis |= 1u << 2;
  fa_publicar(s.rodada, 0, ger);
  int estado;
  assert(stream_antecipada(&estado) == 0 && fa_acao(-1, 0, estado, 0) == FA_ACAO_ABRIR);
  stream_definir_atual(0);
  assert(avaliarTroca(0, 1) == PLAY_TROCA_PERDA);
  assert(avaliarTroca(0, 2) == (caso == UNICA_4K ? PLAY_TROCA_PERDA : PLAY_TROCA_COMPATIVEL));
  IaPrioCtx pc = {.ia = &ia, .fila = fila, .antecipada = 0};
  atomic_store(&pronta, 1); // recomendação inversa chega durante a conferência
  int tocadas;
  corridaSincrona = 1;
  int r = fonteparalela_soltando_prio(fila, 3, 3, verificar404, NULL, &s, &tocadas,
                                      0, NULL, iaPrioridadeCorrida, &pc);
  corridaSincrona = 0;
  assert(tocadas == 3 && s.conferidas == 7 && !nHttp && !nPedidos);
  assert(stream_antecipada(&estado) == 0 && fa_acao(0, 0, estado, 0) == FA_ACAO_DESFAZER_VEREDITO);
  fa_nova_rodada();
  ling_local_audio("");
  return r;
}

// Exercita a escolha inteira, inclusive o resultado HTTP da própria sonda.
// O caso anterior só passou booleanos à corrida e não prova uma resposta 2xx.
static _Atomic unsigned sondadas;
enum {
  C_OK, C_FIOS, C_PRIMEIRA_SERVE, C_TERCEIRA_TARDIA, C_SEM_IA, C_SEM_MIME, C_SEM_STATUS,
  C_SEM_CORTE, C_SEM_IDIOMA, C_SEM_HDR, C_SEM_TAMANHO, C_ARQUIVO, C_HASH, C_AUDIO,
  C_SEM_ORIGEM, C_OUTRA_INSTANCIA, C_OUTRO_HOST, C_GRUPO, C_TETO, C_ORDEM, C_PREFERIDA,
  C_MANUAL, C_TROCA_MANUAL, C_PRIMEIRA, C_ALVO, C_EPISODIO, C_TEMPORARIO, C_LISTA,
  C_PERFIL, C_RODADA, C_EXCLUIDA, C_ABERTA, C_FAIXA_REAL, C_FIM
};
static int casoCorte;
static int sondaCortes(const char *url, char *fim, unsigned tam, int *status,
                       char *mime, unsigned mimeTam, long *corpo) {
  int i = -1;
  assert(sscanf(url, "https://%*[^/]/%d.mkv", &i) == 1 && i >= 0 && i < 3);
  assert(!(atomic_fetch_or(&sondadas, 1u << i) & (1u << i)));
  if (i == 0 && (casoCorte == C_FIOS || casoCorte == C_PRIMEIRA_SERVE)) aguardarSondas(2);
  if (i == 0 && (casoCorte == C_ABERTA || casoCorte == C_FAIXA_REAL)) {
    int estado;
    assert(stream_antecipada(&estado) == 0 && fa_acao(-1, 0, estado, 0) == FA_ACAO_ABRIR);
    stream_definir_atual(0);
    if (casoCorte == C_FAIXA_REAL) stream_continuidade_audio("es", 1);
  }
  if (i == 2 && casoCorte == C_TERCEIRA_TARDIA) aguardarSondas(0);
  if (i == 1) atomic_store(&pronta, 1);
  if (i == 2) {
    if (casoCorte == C_LISTA) stream_definir_lista(fontes, 3);
    if (casoCorte == C_PERFIL) perfilTeste++;
    if (casoCorte == C_RODADA) fa_nova_rodada();
    if (casoCorte == C_EXCLUIDA) stream_automatico_excluir(i);
    if (casoCorte == C_TROCA_MANUAL) manualTeste = 1;
  }
  int ok = i || casoCorte == C_PRIMEIRA_SERVE;
  snprintf(fim, tam, "%s", url);
  snprintf(mime, mimeTam, "%s", ok ? "video/x-matroska" : "text/html");
  *corpo = ok ? -1 : 0;
  *status = ok ? 206 : casoCorte == C_TEMPORARIO ? 503 : 404;
  if (i == 2 && casoCorte == C_SEM_MIME) mime[0] = 0;
  if (i == 2 && casoCorte == C_SEM_STATUS) *status = 0;
  return ok;
}
static int escolhaCortes(int caso) {
  preparar(); ling_local_audio("pt"); idiomaAudioTeste = 1;
  casoCorte = caso;
  for (int i = 0; i < 3; i++) {
    fontes[i].altura = 2160;
    fontes[i].badges = badges_bit("v-hdr");
    strcpy(fontes[i].rotulo, "2160p HDR HEVC");
    strcpy(fontes[i].container, "mkv");
    snprintf(fontes[i].arquivo, sizeof fontes[i].arquivo, "%s.%s.2160p.HDR.HEVC.mkv",
             caso == C_EPISODIO ? "Show.S01E02" : "Movie", i == 1 ? "Theatrical" : "Extended");
    snprintf(fontes[i].url, sizeof fontes[i].url, "https://cdn.invalid/%d.mkv", i);
  }
  switch (caso) {
    case C_SEM_IA: consentiu = 0; break;
    case C_SEM_CORTE: strcpy(fontes[1].arquivo, "Movie.2160p.HDR.HEVC.mkv"); break;
    case C_SEM_IDIOMA: fontes[2].audioIdiomas[0] = 0; break;
    case C_SEM_HDR: fontes[2].badges = 0; break;
    case C_SEM_TAMANHO: fontes[2].tamanhoBytes = 0; break;
    case C_ARQUIVO: strcpy(fontes[2].arquivo, "Movie.Part2.Extended.2160p.HDR.HEVC.mkv"); break;
    case C_HASH: strcpy(fontes[2].videoHash, "1234567890abcdef"); break;
    case C_AUDIO: strcpy(fontes[2].audioIdiomas, "en"); break;
    case C_SEM_ORIGEM: fontes[2].addonIdentidade = 0; break;
    case C_OUTRA_INSTANCIA: fontes[2].addonIdentidade++; break;
    case C_OUTRO_HOST: strcpy(fontes[2].url, "https://outro.invalid/2.mkv"); break;
    case C_GRUPO:
      grupoATeste = 1;
      strcpy(fontes[0].provedor, "Addon B"); strcpy(fontes[1].provedor, "Addon B"); break;
    case C_TETO: qualidadeTeste = "1080p"; break;
    case C_ORDEM: ordemUsoTeste = FR_ORDEM_ESTRITA; break;
    case C_MANUAL: manualTeste = 1; break;
    case C_PRIMEIRA: primeiraTeste = 1; break;
    case C_ALVO: case C_EPISODIO: stream_definir_alvo("tt123:1:2"); break;
  }
  stream_definir_lista(fontes, 3);
  if (caso == C_GRUPO) assert(grupoDe(0) != grupoDe(2));
  if (caso == C_TETO) assert(acimaDoTetoAuto(stream_item(0)));
  if (caso == C_PREFERIDA) stream_preferir(0);
  fa_nova_rodada();
  atomic_store(&pronta, 0); atomic_store(&sondadas, 0);
  sondaCorrida = sondaCortes;
  publicadas = liberarTerceira = 0;
  corridaSincrona = caso != C_FIOS && caso != C_PRIMEIRA_SERVE && caso != C_TERCEIRA_TARDIA;
  int r = stream_primeira_boa_sessao(3, 1);
  if (caso == C_TERCEIRA_TARDIA) {
    pthread_mutex_lock(&travaSondas);
    assert(publicadas == 2 && r == 1);
    liberarTerceira = 1;
    pthread_cond_broadcast(&sinalSondas);
    pthread_mutex_unlock(&travaSondas);
    aguardarSondas(3);
  }
  corridaSincrona = 0;
  sondaCorrida = NULL;
  int estado;
  assert(atomic_load(&sondadas) == (caso == C_PRIMEIRA ? 1u : 7u) && !nHttp && !nPedidos);
  if (caso == C_OK || caso == C_FIOS || caso == C_SEM_IA) {
    assert(stream_antecipada(&estado) == 0 && estado == FA_RUIM);
    assert(avaliarTroca(0, 1) == PLAY_TROCA_PERDA && avaliarTroca(0, 2) == PLAY_TROCA_COMPATIVEL);
    assert(nivelHdr(stream_item(2)) > 0);
  }
  if (caso == C_SEM_IA) assert(!pedidosIa);
  if (caso == C_ABERTA || caso == C_FAIXA_REAL)
    assert(stream_antecipada(&estado) == 0 && fa_acao(0, 0, estado, 0) == FA_ACAO_DESFAZER_VEREDITO);
  fa_nova_rodada(); ling_local_audio("");
  return r;
}

int main(int argc, char **argv) {
  if (argc == 2 && !strcmp(argv[1], "--exigir-mesmo-corte")) {
    assert(corridaApos404(CORTES) == 1);
    int r = escolhaCortes(C_OK);
    stream_definir_lista(NULL, 0);
    if (r == 2) return 0;
    fprintf(stderr, "404 na edição estendida. A corrida escolheu %d com a cópia estendida 2 disponível.\n", r);
    return 1;
  }
  if (argc != 1) return 2;
  filaReal(); pedidoAlvo(); identidade(); rotasEpisodio(); serie(); corrida();
  assert(corridaApos404(OUTRA_4K) == 2);
  assert(corridaApos404(AMBAS_4K_FALHAM) == 1);
  assert(corridaApos404(UNICA_4K) == 1);
  assert(corridaApos404(CORTES) == 1); // sem prova HTTP nem igualdade de origem
  for (int caso = C_OK; caso < C_FIM; caso++) {
    int r = escolhaCortes(caso);
    // Uma rodada cancelada mantém a decisão interna anterior. A UI já
    // descarta o pedido velho. Troca de lista ou perfil aborta o worker.
    int esperado = caso == C_OK || caso == C_FIOS || caso == C_SEM_IA || caso == C_EPISODIO || caso == C_ABERTA ? 2 :
                   caso == C_PRIMEIRA_SERVE ? 0 :
                   caso == C_LISTA || caso == C_PERFIL || caso == C_PRIMEIRA ? -1 : 1;
    if (r != esperado) fprintf(stderr, "corte, caso %d: esperava %d, recebeu %d\n", caso, esperado, r);
    assert(r == esperado);
  }
  stream_definir_lista(NULL, 0);
  puts("fonteia: fila real, cauda serial, corrida, histórico, episódios, idioma, prévia, escolhas explícitas, resolução e corte após 404 OK");
  return 0;
}
