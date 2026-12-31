#define NV_TEST_FONTE_PROPRIA
// O controlador e seus workers reais. Sem JNI, sockets, conta ou decoder.
#define NV_PREPARO_REDE_TESTE 1
#include "../src/proximopreparo.c"
#include <assert.h>

struct StreamPreparo { Stream *lista; FonteFalhaSessao *politica; uint64_t rede; };
struct FonteFalhaSessao { int gastos; };
struct AddonsConsulta { int valido; };
static FontecacheEscopo escopo = { .perfil = 1, .sessao = 5 };
static Uint32 agora = 9000;
static int rede = 1, rebuffer, reconexao, lenta, velocidade = 100, nativo;
static uint64_t epocaRede = 1;
static int trocarNaConsulta, trocarNaCaptura;
static int videos, cancelados, guardados, hash;
static double buffer = 12.0, pos = 900.0;
static int escolhas, renovacoes;
static pthread_mutex_t resolverTrava = PTHREAD_MUTEX_INITIALIZER;
static const char atual[] = "opaque:current", alvo[] = "opaque:next";
static const CatItem serie = { .imdb = "kitsu:7442", .tipo = "series" };
static const CatItem vizinha = { .imdb = "kitsu:7443", .tipo = "series" };
static CatItem publicada;
static int indiceAtual, episodioAtual, mudouVideo;
static unsigned reproducao;

unsigned player_reproducao_seq(void) { return reproducao; }
int player_indice(void) { return indiceAtual; }
void player_episodio_atual(int *t, int *e) { *t = 0; *e = episodioAtual; }
int player_ultimo_titulo(CatItem *out, int *t, int *e) {
  *out = serie; player_episodio_atual(t, e); return 1;
}
const CatItem *cat_item(int indice) { return indice == indiceAtual ? &publicada : &vizinha; }
int cat_id_stream(int indice, int t, int e, char *dst, unsigned tam) {
  assert(indice == indiceAtual && t == 0 && e == 2);
  snprintf(dst, tam, "%s", mudouVideo ? "opaque:other" : alvo); return 1;
}

Uint32 SDL_GetTicks(void) { return agora; }
int video_android_preparo_permitido(void) { return rede; }
int ajustes_fonte_precarregar(void) { return rede; }
int ajustes_fonte_manual(void) { return 0; }
int player_velocidade_efetiva(void) { return velocidade; }
unsigned video_bufferando_ms(void) { return rebuffer; }
int video_reconectando(void) { return reconexao; }
double video_duracao(void) { return 1000; }
double video_pos_amostra(Uint64 *t) { (void)t; return pos; }
void video_estatisticas(VideoStats *s) { video_stats_vazio(s); s->bufferSeg = buffer; }
int video_rede_lenta(void) { return lenta; }
static uint64_t sessao = 5, base = 5;
uint64_t perfis_sessao_geracao(void) { return sessao; }
int perfis_sessao_atual(uint64_t g) { return g == sessao; }
int perfis_fonte_atual(uint64_t g) { return g >= base && g <= sessao; }
int perfis_fonte_travar(uint64_t g) { return perfis_fonte_atual(g); }
uint64_t perfis_fonte_base(void) { return base; }
uint64_t redemarca_atual(void) { return epocaRede; }
uint64_t stream_preparo_config_atual(void) { return rede ? stream_preparo_rede() : 0; }
void addons_capturar_escopo(FontecacheEscopo *e) { *e = escopo; }
AddonsConsulta *addons_consulta_capturar(void) { return calloc(1, sizeof(AddonsConsulta)); }
void addons_consulta_liberar(AddonsConsulta *a) { free(a); }
int addons_consulta_atual(const AddonsConsulta *a) { return a != NULL; }
int addons_consulta_consultar(const AddonsConsulta *a, const char *id, const char *tipo,
    int n, int (*cancelar)(void *), void *ctx, void *saida) {
  (void)a; (void)id; (void)tipo; (void)n; (void)cancelar; (void)ctx; (void)saida;
  abort(); // Todos os cenarios partem de uma lista em memoria.
}
void fontecache_vod_guardar(const char *id, const char *tipo, const char *origem,
    const FontecacheEscopo *e, const Stream *lista, int n, Uint32 quando) {
  (void)id; (void)tipo; (void)origem; (void)e; (void)lista; (void)n; (void)quando;
  guardados++;
}
int fontecache_vod_pegar(const char *id, const char *tipo, const char *origem,
    const FontecacheEscopo *e, Stream **lista, int *n, Uint32 *idade) {
  (void)id; (void)tipo; (void)origem; (void)e;
  *n = 2; *idade = 0; *lista = calloc(2, sizeof(Stream)); assert(*lista);
  strcpy((*lista)[0].url, "https://fixture.invalid/a");
  strcpy((*lista)[1].url, "https://fixture.invalid/b");
  if (hash) strcpy((*lista)[0].infoHash, "hash");
  return FC_ACERTO;
}
StreamPreparo *stream_preparo_criar_alvo(const Stream *lista, int n, int p, const char *id) {
  assert(!strcmp(id, alvo) && n == 2 && p == -1);
  StreamPreparo *s = calloc(1, sizeof *s); assert(s);
  if (trocarNaCaptura) epocaRede++;
  s->rede = epocaRede;
  s->lista = malloc(n * sizeof(Stream)); assert(s->lista);
  memcpy(s->lista, lista, n * sizeof(Stream));
  s->politica = calloc(1, sizeof *s->politica); assert(s->politica);
  return s;
}
void stream_preparo_definir_episodio(StreamPreparo *p, int t, int e) { assert(p && !t && e == 2); }
int stream_preparo_contexto_atual(const StreamPreparo *s) {
  return s && rede && s->rede == epocaRede;
}
void fontefalha_sessao_liberar(FonteFalhaSessao *p) { free(p); }
void stream_preparo_liberar(StreamPreparo *s) {
  if (s) { free(s->lista); free(s->politica); free(s); }
}
Stream *stream_preparo_tomar_lista(StreamPreparo *s, int *n) {
  Stream *lista = s->lista; s->lista = NULL; *n = 2; return lista;
}
FonteFalhaSessao *stream_preparo_tomar_politica(StreamPreparo *s) {
  FonteFalhaSessao *p = s->politica; s->politica = NULL; return p;
}
int stream_preparo_resolver(StreamPreparo *s, int (*cancelar)(void *), void *ctx,
                            Stream *fonte, int *i, FonteFalhaSessao **politica) {
  pthread_mutex_lock(&resolverTrava);
  pthread_mutex_unlock(&resolverTrava);
  assert(!cancelar(ctx) && s->politica && s->politica->gastos < 2);
  escolhas++;
  *politica = stream_preparo_tomar_politica(s);
  *i = (*politica)->gastos++; *fonte = s->lista[*i]; return 1;
}
int stream_preparo_continuar(StreamPreparo *s, FonteFalhaSessao **p) {
  assert(!s->politica && *p); s->politica = *p; *p = NULL; return 1;
}
int stream_preparo_renovar(StreamPreparo *s, int i, int (*cancelar)(void *),
                          void *ctx, Stream *fonte) {
  assert(!cancelar(ctx) && i == 0); *fonte = s->lista[i]; renovacoes++; return 1;
}
unsigned player_precarregar_novo_token(void) { return 42; }
int player_precarregar_proxima_fonte(int c, int t, int e, const Stream *s, unsigned token) {
  assert(c == indiceAtual && t == 0 && e == 2 && s->url[0] && token == 42); videos++; return 1;
}
int player_precarregar_estado(unsigned token) {
  assert(token == 42);
  if (trocarNaConsulta && !--trocarNaConsulta) { epocaRede++; return 0; }
  return nativo;
}
void player_precarregar_cancelar(unsigned token) { assert(token == 42); cancelados++; }

static void esperar(void) {
  pthread_mutex_lock(&fiosTrava);
  while (fios) pthread_cond_wait(&fiosFim, &fiosTrava);
  pthread_mutex_unlock(&fiosTrava);
}
static void iniciar(void) {
  proximopreparo_encerrar();
  rede = 1; rebuffer = reconexao = lenta = 0; nativo = 1;
  videos = cancelados = guardados = escolhas = renovacoes = 0;
  buffer = 12; velocidade = 100; pos = 900;
  publicada = serie; indiceAtual = 4; episodioAtual = 1; mudouVideo = 0; reproducao++;
  assert(proximopreparo_agendar(4, 0, 2, atual, alvo, &escopo));
}
static void resolver(void) {
  proximopreparo_passo(atual); esperar();
  assert(escolhas == 1 && !videos && !guardados);
}
// Um worker rapido pode entregar a fonte ja na primeira chamada. Para
// exercitar o Next pendente, reter a resposta ate a UI retornar ao loop.
static void solicitarPendente(ProximoPreparoResultado *r) {
  pthread_mutex_lock(&resolverTrava);
  assert(!proximopreparo_consumir(alvo, r));
  pthread_mutex_unlock(&resolverTrava);
  esperar();
}
int main(void) {
  ProximoPreparoResultado r;
  unsigned g;
  buffer = 6; assert(proximopreparo_tem_margem());
  velocidade = 200; assert(!proximopreparo_tem_margem());
  velocidade = 50; assert(proximopreparo_tem_margem());
  buffer = -1; assert(proximopreparo_tem_margem());
  lenta = 1; assert(!proximopreparo_tem_margem());
  pos = 999; buffer = 1; assert(proximopreparo_tem_margem());
  reconexao = 1; assert(!proximopreparo_tem_margem());
  iniciar(); resolver(); g = proximopreparo_geracao();
  indiceAtual = 7; strcpy(publicada.tipo, "show");
  proximopreparo_passo(atual); assert(videos == 1);
  indiceAtual = 9; strcpy(publicada.imdb, "kitsu:7442:1");
  assert(proximopreparo_consumir(alvo, &r) && r.token == 42 && r.catalogo == 9);
  assert(proximopreparo_geracao() == g && escolhas == 1 && !cancelados);
  proximopreparo_liberar_resultado(&r);
  iniciar(); resolver(); publicada = vizinha;
  proximopreparo_passo(atual); assert(!videos && !proximopreparo_consumir(alvo, &r));
  iniciar(); resolver(); strcpy(publicada.tipo, "movie");
  proximopreparo_passo(atual); assert(!videos && !proximopreparo_consumir(alvo, &r));
  iniciar(); resolver(); proximopreparo_passo(atual);
  mudouVideo = 1; assert(!proximopreparo_consumir(alvo, &r) && cancelados == 1);
  iniciar(); resolver(); episodioAtual++;
  assert(!proximopreparo_consumir(alvo, &r));
  iniciar(); resolver(); reproducao++;
  proximopreparo_passo(atual); assert(!proximo && !videos);
  puts("PASS Next acompanha a serie realocada, revoga obra, tipo, T/E, video ou sessao diferentes");
  iniciar(); rebuffer = 1; proximopreparo_passo(atual);
  assert(!guardados && !videos && proximopreparo_em_curso(alvo));
  solicitarPendente(&r);
  assert(proximopreparo_consumir(alvo, &r) && !r.token && !videos &&
         r.indiceFonte == 0 && r.politica->gastos == 1);
  proximopreparo_liberar_resultado(&r);
  iniciar(); resolver(); proximopreparo_passo(atual); assert(videos == 1);
  rebuffer = 1; proximopreparo_passo(atual);
  assert(cancelados == 1 && !proximopreparo_renovar(atual, alvo));
  rebuffer = 0; assert(proximopreparo_renovar(atual, alvo) && videos == 2 && !renovacoes);
  nativo = 2; rebuffer = 1; proximopreparo_passo(atual);
  agora += FA_LINK_VALE_MS; assert(proximopreparo_consumir(alvo, &r) && r.token == 42);
  proximopreparo_liberar_resultado(&r);
  iniciar(); resolver(); proximopreparo_passo(atual);
  nativo = -1; lenta = 1; proximopreparo_passo(atual);
  assert(cancelados == 1 && escolhas == 1);
  solicitarPendente(&r);
  assert(proximopreparo_consumir(alvo, &r) && r.indiceFonte == 1 &&
         r.politica->gastos == 2 && !r.token && videos == 1);
  proximopreparo_liberar_resultado(&r);
  puts("PASS prioridade do episodio, buffer pronto, Next e orcamento unico");
  agora = UINT32_MAX - 1234; iniciar(); g = proximopreparo_geracao();
  agora += FA_LINK_VALE_MS; proximopreparo_passo(atual);
  assert(!proximo && !guardados && !escolhas && proximopreparo_geracao() == g);
  iniciar(); resolver(); agora += FA_LINK_VALE_MS; proximopreparo_passo(atual);
  assert(!videos && !proximopreparo_renovar(atual, alvo) && !renovacoes);
  assert(proximopreparo_consumir(alvo, &r) && !r.token && r.indiceFonte == -2 &&
         r.politica->gastos == 1);
  proximopreparo_liberar_resultado(&r);
  hash = 1; iniciar(); resolver(); proximopreparo_passo(atual);
  agora += FA_LINK_VALE_MS; assert(proximopreparo_renovar(atual, alvo)); esperar();
  assert(renovacoes == 1 && cancelados == 1);
  proximopreparo_passo(atual); assert(videos == 2);
  assert(!proximopreparo_renovar(atual, alvo)); esperar(); assert(renovacoes == 1);
  puts("PASS validade da lista, da URL e do buffer, inclusive virada de ticks e hash renovavel");
  iniciar(); solicitarPendente(&r);
  g = proximopreparo_geracao(); epocaRede = 2; proximopreparo_passo(atual);
  assert(rede && !proximo && !videos && proximopreparo_geracao() == g);
  assert(!proximopreparo_consumir(alvo, &r) && !r.fontes && !r.token);
  iniciar(); resolver(); proximopreparo_passo(atual); assert(videos == 1);
  epocaRede++; nativo = 0; // O Kotlin ja cancelou o token da rede anterior.
  assert(!proximopreparo_consumir(alvo, &r) && !r.fontes && !r.token && cancelados == 1);
  for (int consulta = 1; consulta <= 2; consulta++) {
    iniciar(); resolver(); proximopreparo_passo(atual); assert(videos == 1);
    g = proximopreparo_geracao(); trocarNaConsulta = consulta;
    assert(!proximopreparo_consumir(alvo, &r) && !r.fontes && !r.token && cancelados == 1);
    assert(!trocarNaConsulta && !proximo && proximopreparo_geracao() == g);
  }
  iniciar(); g = proximopreparo_geracao(); trocarNaCaptura = 1;
  assert(!proximopreparo_consumir(alvo, &r) && !proximo && !escolhas);
  assert(proximopreparo_geracao() == g); trocarNaCaptura = 0;
  iniciar(); solicitarPendente(&r);
  g = proximopreparo_geracao(); epocaRede++; escopo.perfil++; proximopreparo_passo(atual);
  assert(!proximo && proximopreparo_geracao() != g);
  puts("PASS Wi-Fi para Wi-Fi permitido descarta URL e token e conserva so o Next do perfil");
  iniciar(); solicitarPendente(&r);
  g = proximopreparo_geracao(); rede = 0; proximopreparo_passo(atual);
  assert(!proximo && proximopreparo_geracao() == g);
  iniciar(); solicitarPendente(&r);
  g = proximopreparo_geracao(); rede = 0; escopo.perfil++; proximopreparo_passo(atual);
  assert(!proximo && proximopreparo_geracao() != g);
  // Token renovado: o Next pedido e o preparo seguem. Outro dono revoga.
  rede = 1; iniciar(); solicitarPendente(&r);
  g = proximopreparo_geracao(); escopo.sessao = ++sessao; proximopreparo_passo(atual);
  assert(proximo && proximopreparo_geracao() == g);
  escopo.sessao = base = ++sessao; proximopreparo_passo(atual);
  assert(!proximo && proximopreparo_geracao() != g);
  puts("PASS token renovado conserva o Next; outro dono revoga");
  proximopreparo_encerrar();
  puts("PASS mudanca de rede preserva intencao, mudanca de perfil revoga");
}
