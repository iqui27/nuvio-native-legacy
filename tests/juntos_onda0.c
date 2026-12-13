// Unit and integration checks for Bloco 09 Wave 0 P0 Watch Together fixes.
#define _GNU_SOURCE
#define NV_REC_URL "http://fixture.invalid"
#include "../src/juntos.c"
#include <assert.h>
#include <errno.h>
#include <time.h>
#include <unistd.h>

static char dataDir[256];
static int playing = 0, prepared = 0, failedVideo = 0, playerOpen = 1;
static int selectedStream = 0, currentRate = 1000, preferred = -1;
static int roomErrors = 0, roomOpened = 0, roomClosed = 0, sourceAlerts = 0, lastVerdict = -1, lastVerdictPal = 0;
static int excludedCalls = 0;
static unsigned char testExcluded[4];
static int mockWsOpen = 0, sentCount = 0;
static double mockDurSec = 3600.0;
static char lastSentJson[512];
static Stream testStreams[2];
static int testStreamN = 2;

int perfis_ativo(void) { return 1; }
char *dados_ler(const char *nome) {
  char path[512];
  FILE *f;
  long n;
  char *buf;
  snprintf(path, sizeof path, "%s/%s", dataDir, nome);
  f = fopen(path, "rb");
  if (!f) return NULL;
  fseek(f, 0, SEEK_END);
  n = ftell(f);
  fseek(f, 0, SEEK_SET);
  buf = malloc((size_t)n + 1);
  if (buf) {
    if (fread(buf, 1, (size_t)n, f) != (size_t)n) { free(buf); fclose(f); return NULL; }
    buf[n] = 0;
  }
  fclose(f);
  return buf;
}
int dados_apagar(const char *nome) {
  char path[512];
  snprintf(path, sizeof path, "%s/%s", dataDir, nome);
  return remove(path) == 0 || errno == ENOENT;
}
int dados_gravar(const char *nome, const char *conteudo) {
  char path[512];
  FILE *f;
  snprintf(path, sizeof path, "%s/%s", dataDir, nome);
  f = fopen(path, "wb");
  if (!f) return 0;
  fputs(conteudo, f);
  fclose(f);
  return 1;
}

const char *i18n(const char *s) { return s; }
void juntosui_acao(const char *c, int b) { (void)c; (void)b; }
int video_falhou(void) { return failedVideo; }
int player_tem_video(void) { return prepared; }
int video_velocidade_atual(void) { return 100; }
void video_velocidade(int v) { (void)v; }
void video_estatisticas(VideoStats *s) { memset(s, 0, sizeof *s); }
int dws_estado(DiscordWs *w) { (void)w; return mockWsOpen ? DWS_ABERTO : DWS_CONECTANDO; }
int dws_codigo_fechamento(DiscordWs *w) { (void)w; return 0; }
char *dws_receber(DiscordWs *w) { (void)w; return NULL; }
int dws_enviar(DiscordWs *w, const char *j) {
  (void)w;
  if (j) snprintf(lastSentJson, sizeof lastSentJson, "%s", j);
  sentCount++;
  return 0;
}
DiscordWs *dws_abrir(const char *u) { (void)u; return NULL; }
void dws_fechar(DiscordWs *w) { (void)w; }
void juntosui_evento(const JsEvento *e) { (void)e; }
void juntosui_fonte_diferente(int v, int pal) { sourceAlerts++; lastVerdict = v; lastVerdictPal = pal; }
void juntosui_sala_abriu(void) { roomOpened++; }
void juntosui_sala_descartada(void) {}
void juntosui_sala_fechou(void) { roomClosed++; }
void juntosui_erro(const char *k) { (void)k; roomErrors++; }
void juntosui_convite(const JuntosConvite *c) { (void)c; }
void player_toast_ex(const char *s, unsigned ms, const char *ic, int c) { (void)s; (void)ms; (void)ic; (void)c; }
int stream_n(void) { return testStreamN; }
const Stream *stream_item(int i) { return (i >= 0 && i < testStreamN) ? &testStreams[i] : NULL; }
int stream_atual(void) { return prepared ? selectedStream : -1; }
int stream_automatico_excluida(int i) { excludedCalls++; return (i >= 0 && i < 4) ? testExcluded[i] : 0; }
void stream_preferir(int i) { preferred = i; }
double video_pos(void) { return 0; }
int video_velocidade_suportada(void) { return 1; }
int video_velocidade_bloqueada(void) { return 0; }
void trakt_http_recusada(void) {}
int recomenda_ativo(void) { return 1; }
const char *recomenda_meu_id(void) { return "me"; }
const char *recomenda_vinculo_nome(void) { return "Me"; }
int recomenda_cabecalhos(const char **c, char *a, size_t na, char *v, size_t nv, char *p, size_t np) {
  (void)c; (void)a; (void)na; (void)v; (void)nv; (void)p; (void)np; return 0;
}
int player_aberto(void) { return playerOpen; }
int player_pausado(void) { return !playing; }
int video_pronto(void) { return prepared; }
int player_juntos_preparado(void) { return prepared && !failedVideo; }
int video_tocando(void) { return playing; }
double video_duracao(void) { return mockDurSec; }
unsigned video_bufferando_ms(void) { return 0; }
double video_pos_amostra(Uint64 *t) { *t = 1000; return 0; }
void player_juntos_pausar(int p) { playing = !p; }
void player_juntos_buscar(double p) { (void)p; }
void video_taxa_sync(int v) { currentRate = v; }
void atividade_junto(const char *a, const char *b, const char *c, const char *d, int t, int e, int s) {
  (void)a; (void)b; (void)c; (void)d; (void)t; (void)e; (void)s;
}
int perfil_infantil_ativo(void) { return 0; }
const char *rede_ultimo_erro(void) { return "fixture"; }
char *rede_postar_st(const char *u, int s, const char *const *c, const char *b, int *st) {
  (void)u; (void)s; (void)c; (void)b; *st = -1; return NULL;
}
char *rede_baixar_st(const char *u, int s, const char *const *c, int *st) {
  (void)u; (void)s; (void)c; *st = -1; return NULL;
}
int avisodisp_tem(const char *c) { (void)c; return 0; }
void avisodisp_por(const char *c) { (void)c; }

static void test_cancelar_preparo(void) {
  juntos_preparar("tt111", 1, 1, "Show", "", NULL, 0, 0);
  assert(juntos_fase() == JF_PREPARADO && juntos_ativo() == 1);
  int closedBefore = roomClosed;
  juntos_cancelar_preparo();
  assert(juntos_fase() == JF_OCIOSO && juntos_ativo() == 0 && !temMotor);
  assert(roomClosed == closedBefore + 1);

  // Active room must not be cancelled by juntos_cancelar_preparo().
  juntos_preparar("tt111", 1, 1, "Show", "", NULL, 0, 0);
  fase = JF_DENTRO;
  juntos_cancelar_preparo();
  assert(juntos_fase() == JF_DENTRO && juntos_ativo() == 1);
  zerar();
}

static void test_episode_switch_matching(void) {
  memset(testStreams, 0, sizeof testStreams);
  snprintf(testStreams[0].infoHash, sizeof testStreams[0].infoHash, "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa");
  testStreams[0].fileIdx = 1;
  testStreams[0].altura = 1080;
  snprintf(testStreams[1].infoHash, sizeof testStreams[1].infoHash, "bbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbb");
  testStreams[1].fileIdx = 2;
  testStreams[1].altura = 1080;

  // Simulate an active guest session receiving an episode switch (JSV_EPISODIO).
  juntos_preparar("tt222", 1, 1, "Show", "", NULL, 0, 0);
  fase = JF_DENTRO;
  const char *snap1 =
    "{\"t\":\"sala\",\"seq\":1,\"s\":900,"
    "\"rel\":{\"estado\":\"lobby\",\"pos0\":0,\"t0\":0,\"ep\":\"tt222:1:1\"},"
    "\"cfg\":{\"titulo\":\"Show\",\"poster\":\"\",\"imp\":{\"hash\":\"aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa\",\"idx\":1,\"tam\":0,\"durMs\":2400000,\"altura\":1080}},"
    "\"membros\":[{\"id\":\"host\",\"nome\":\"Host\",\"anf\":true,\"on\":true,\"st\":\"pronto\"},"
    "{\"id\":\"me\",\"nome\":\"Me\",\"anf\":false,\"on\":true,\"st\":\"pronto\"}]}";
  jsm_receber(&motor, snap1, 900);
  eventos();
  abrirPedido = 0;
  escolhendo = 0;
  veredito = JSF_DIFERENTE;
  const char *snap =
    "{\"t\":\"sala\",\"seq\":2,\"s\":1000,"
    "\"rel\":{\"estado\":\"lobby\",\"pos0\":0,\"t0\":0,\"ep\":\"tt222:1:2\"},"
    "\"cfg\":{\"titulo\":\"Show\",\"poster\":\"\",\"imp\":{\"hash\":\"bbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbb\",\"idx\":2,\"tam\":0,\"durMs\":2700000,\"altura\":1080}},"
    "\"membros\":[{\"id\":\"host\",\"nome\":\"Host\",\"anf\":true,\"on\":true,\"st\":\"pronto\"},"
    "{\"id\":\"me\",\"nome\":\"Me\",\"anf\":false,\"on\":true,\"st\":\"procurando\"}]}";
  jsm_receber(&motor, snap, 1000);
  eventos();

  char imdb[24], tit[160], post[512];
  int t = 0, e = 0;
  assert(juntos_pediu_abrir(imdb, sizeof imdb, &t, &e, tit, sizeof tit, post, sizeof post) == 1);
  assert(!strcmp(imdb, "tt222") && t == 1 && e == 2);
  assert(juntos_escolhendo_fonte() == 1);
  assert(veredito == JSF_NENHUMA);
  int chosen = juntos_escolher_fonte(testStreams, 2, 2000, 1000);
  assert(chosen == 1);
  assert(!strcmp(motor.stApp, "carregando"));
  assert(!strcmp(motor.fonte, "mesma"));

  // Next episode switch followed by manual source selection clears escolhendo cleanly.
  const char *snap3 =
    "{\"t\":\"sala\",\"seq\":3,\"s\":3000,"
    "\"rel\":{\"estado\":\"lobby\",\"pos0\":0,\"t0\":0,\"ep\":\"tt222:1:3\"},"
    "\"cfg\":{\"titulo\":\"Show\",\"poster\":\"\",\"imp\":{}},"
    "\"membros\":[{\"id\":\"host\",\"nome\":\"Host\",\"anf\":true,\"on\":true,\"st\":\"pronto\"},"
    "{\"id\":\"me\",\"nome\":\"Me\",\"anf\":false,\"on\":true,\"st\":\"procurando\"}]}";
  jsm_receber(&motor, snap3, 3000);
  eventos();
  assert(juntos_escolhendo_fonte() == 1);
  juntos_fonte_escolhida();
  assert(juntos_escolhendo_fonte() == 0);
  zerar();
}

static void test_marcar_sem_fonte(void) {
  juntos_preparar("tt333", 0, 0, "Movie", "", NULL, 0, 0);
  fase = JF_DENTRO;
  motor.temSala = 1;
  playerOpen = 1;
  prepared = 0;
  abrirPedido = 0;
  int alertsBefore = sourceAlerts;
  lastVerdict = -1;

  juntos_marcar_sem_fonte();
  assert(sourceAlerts == alertsBefore + 1 && lastVerdict == JSF_NENHUMA);
  assert(juntos_aguarda_fonte() == 0);
  assert(!strcmp(motor.stApp, "semfonte"));
  assert(!strcmp(motor.sala.m[0].st, "semfonte"));

  // Subsequent frame updates keep "semfonte" instead of clobbering with "procurando" or "carregando".
  juntos_passo(5000);
  assert(!strcmp(motor.stApp, "semfonte"));

  // Picking a source manually restores "carregando".
  juntos_fonte_escolhida();
  assert(!strcmp(motor.stApp, "carregando"));
  juntos_passo(5100);
  assert(!strcmp(motor.stApp, "carregando"));

  // Also test auto-match failure (i < 0) latches "semfonte".
  escolhendo = 1;
  assert(juntos_escolher_fonte(NULL, 0, 20000, 0) == -1);
  assert(!strcmp(motor.stApp, "semfonte"));
  juntos_passo(20100);
  assert(!strcmp(motor.stApp, "semfonte"));
  zerar();
}

static void test_registrar_diario(void) {
  DiarioEntrada in, out;
  memset(&in, 0, sizeof in);
  snprintf(in.id, sizeof in.id, "tt999");
  in.tipo = DIARIO_SERIE;
  in.temporada = 1;
  in.episodio = 2;
  in.origem = DIARIO_ORIG_PLAYER;
  in.quando = 1795000000LL;
  in.comPerfis = 0;
  assert(diario_adicionar(0, &in) == 1);

  // Solo room (n == 1) should not mark DIARIO_F_JUNTOS.
  juntos_preparar("tt999", 1, 2, "Series", "", NULL, 0, 0);
  fase = JF_DENTRO;
  motor.temSala = 1;
  motor.sala.n = 1;
  maxMembros = 1;
  juntos_registrar_diario();
  assert(diario_n(0) >= 1 && diario_entrada(0, diario_n(0) - 1, &out) == 1);
  assert(!(out.flags & DIARIO_F_JUNTOS) && out.comPerfis == 0);

  // Multi-member session after player_ao_voltar() (foraDoPlayer == 1) still records DIARIO_F_JUNTOS without comPerfis.
  motor.sala.n = 2;
  maxMembros = 2;
  juntos_ao_voltar();
  assert(!juntos_no_player() && juntos_ativo());
  juntos_registrar_diario();
  assert(diario_entrada(0, diario_n(0) - 1, &out) == 1);
  assert((out.flags & DIARIO_F_JUNTOS) != 0);
  assert(out.comPerfis == 0);
  zerar();
}

static void test_onda2_espera_pedir_pausa_e_clipe_curto(void) {
  zerar();
  memset(testExcluded, 0, sizeof testExcluded);
  preferred = -1;
  sourceAlerts = 0;
  lastVerdict = -1;
  lastVerdictPal = 0;
  sentCount = 0;
  lastSentJson[0] = 0;
  mockDurSec = 3600.0;
  testStreamN = 2;
  memset(testStreams, 0, sizeof testStreams);
  snprintf(testStreams[0].arquivo, sizeof testStreams[0].arquivo, "Show.S01E01.1080p.WEB.mkv");
  snprintf(testStreams[0].rotulo, sizeof testStreams[0].rotulo, "Primary 1080p");
  testStreams[0].altura = 1080;
  snprintf(testStreams[1].arquivo, sizeof testStreams[1].arquivo, "Show.S01E01.1080p.ALT.mkv");
  snprintf(testStreams[1].rotulo, sizeof testStreams[1].rotulo, "Reserve 1080p");
  testStreams[1].altura = 1080;

  juntos_preparar("tt8888", 1, 1, "Show", "", NULL, 0, 0);
  assert(juntos_definir_espera(15) == -1);
  assert(juntos_definir_espera(60) == 0 && motor.sala.espera == 60);
  ws = (DiscordWs *)(intptr_t)1;
  motor.temSala = 1;
  jsm_conectou(&motor, 1000.0);
  assert(juntos_definir_espera(10) > 0 && motor.sala.espera == 10);
  assert(strstr(lastSentJson, "\"op\":\"espera\"") && strstr(lastSentJson, "\"valor\":10"));

  // Host action for pause prompt only sends pause on button 1 ("Pausar"), not 2 ("Continuar").
  motor.sala.rel.estado = JSE_TOCANDO;
  int s0 = sentCount;
  juntos_acao("juntos:pedir-pausa", 2);
  assert(sentCount == s0);
  juntos_acao("juntos:pedir-pausa", 1);
  assert(sentCount == s0 + 1 && strstr(lastSentJson, "\"op\":\"pausa\""));

  // Guest request sends "pedir" "pausa".
  motor.sala.m[0].anf = 0;
  motor.sala.controleAnf = 1;
  assert(juntos_pedir_pausa() > 0 && strstr(lastSentJson, "\"t\":\"pedir\"") && strstr(lastSentJson, "\"k\":\"pausa\""));
  motor.sala.m[0].anf = 1;

  // Short 120s warning clip vs 45m room duration triggers fallback latch and excludes warning stream.
  impSala.durMs = 2700000;
  fonteEscolhida = 0;
  fonteVista = 0;
  selectedStream = 0;
  prepared = 1;
  salaDurConferida = 0;
  veredito = JSF_MESMA;
  mockDurSec = 120.0;
  juntos_passo(2000);
  assert(lastVerdict == JSF_NENHUMA && lastVerdictPal == 1);
  assert(juntos_pediu_trocar_fonte() == 1);
  assert(preferred == 1);
  assert(juntos_pediu_trocar_fonte() == 0);
  mockDurSec = 3600.0;
  ws = NULL;
  zerar();
}

int main(void) {
  char tmpl[] = "/tmp/nuvio-juntos-onda0.XXXXXX";
  assert(mkdtemp(tmpl) != NULL);
  snprintf(dataDir, sizeof dataDir, "%s", tmpl);
#ifdef _WIN32
  assert(!strcmp(PLAT, "windows"));
#endif
  test_cancelar_preparo();
  test_episode_switch_matching();
  test_marcar_sem_fonte();
  test_registrar_diario();
  test_onda2_espera_pedir_pausa_e_clipe_curto();
  puts("PASS: juntos_onda0 (cancelar_preparo, episode switch imp/escolhendo, sem_fonte latch, diario DIARIO_F_JUNTOS)");
  return 0;
}
