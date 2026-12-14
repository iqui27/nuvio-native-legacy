// Real engine tests (src/juntos.c) for F10 Lote 1: T28b lobby freeze, reconnect, urlCelularEm & canceled prep T39.
#define _GNU_SOURCE
#define NV_REC_URL "http://fixture.invalid"
#include "../src/juntos.c"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static int discardedCalls = 0, closedCalls = 0, erroCalls = 0;
static char lastErro[64];
static Stream testStreams[2];
static int playerOpen = 1;
static int wsCloseCode;
static char ultimoEnvio[512];
static int pausaPedida;

int perfis_ativo(void) { return 1; }
char *dados_ler(const char *nome) { (void)nome; return NULL; }
int dados_gravar(const char *nome, const char *conteudo) { (void)nome; (void)conteudo; return 1; }
const char *i18n(const char *s) { return s; }
void juntosui_acao(const char *c, int b) { (void)c; (void)b; }
int video_falhou(void) { return 0; }
int player_tem_video(void) { return 0; }
int video_velocidade_atual(void) { return 100; }
void video_velocidade(int v) { (void)v; }
void video_estatisticas(VideoStats *s) { memset(s, 0, sizeof *s); }
int dws_estado(DiscordWs *w) { (void)w; return wsCloseCode ? DWS_CAIU : DWS_CONECTANDO; }
int dws_codigo_fechamento(DiscordWs *w) { (void)w; return wsCloseCode; }
char *dws_receber(DiscordWs *w) { (void)w; return NULL; }
int dws_enviar(DiscordWs *w, const char *j) {
  (void)w;
  snprintf(ultimoEnvio, sizeof ultimoEnvio, "%s", j);
  return 0;
}
DiscordWs *dws_abrir(const char *u) { (void)u; return NULL; }
void dws_fechar(DiscordWs *w) { (void)w; }
void juntosui_evento(const JsEvento *e) { (void)e; }
void juntosui_fonte_diferente(int v, int pal) { (void)v; (void)pal; }
void juntosui_sala_abriu(void) {}
void juntosui_sala_fechou(void) { closedCalls++; }
void juntosui_sala_descartada(void) { discardedCalls++; }
void juntosui_erro(const char *k) { erroCalls++; snprintf(lastErro, sizeof lastErro, "%s", k ? k : ""); }
void juntosui_convite(const JuntosConvite *c) { (void)c; }
void player_toast_ex(const char *s, unsigned ms, const char *ic, int a) { (void)s; (void)ms; (void)ic; (void)a; }
int stream_n(void) { return 1; }
const Stream *stream_item(int i) { return i == 0 ? &testStreams[0] : NULL; }
int stream_atual(void) { return -1; }
int stream_automatico_excluida(int i) { (void)i; return 0; }
void stream_preferir(int i) { (void)i; }
int stream_escolher_indice(int i) { (void)i; return 0; }
double video_pos(void) { return 0.0; }
int video_velocidade_suportada(void) { return 1; }
int video_velocidade_bloqueada(void) { return 0; }
void trakt_http_recusada(void) {}
int recomenda_ativo(void) { return 1; }
const char *recomenda_meu_id(void) { return "u-eu"; }
const char *recomenda_vinculo_nome(void) { return "Andre"; }
int recomenda_cabecalhos(const char **c, char *a, size_t na, char *v, size_t nv, char *p, size_t np) {
  (void)c; (void)a; (void)na; (void)v; (void)nv; (void)p; (void)np; return 0;
}
int player_aberto(void) { return playerOpen; }
int player_pausado(void) { return 1; }
int video_pronto(void) { return 0; }
int player_juntos_preparado(void) { return 0; }
int video_tocando(void) { return 0; }
double video_duracao(void) { return 3000.0; }
unsigned video_bufferando_ms(void) { return 0; }
double video_pos_amostra(Uint64 *t) { *t = 1000; return 0.0; }
void player_juntos_pausar(int p) { pausaPedida = p; }
void player_juntos_buscar(double p) { (void)p; }
void video_taxa_sync(int v) { (void)v; }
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
int diario_definir_flags(int perfil, const char *id, int t, int e, long long quando, unsigned ligar, unsigned desligar) {
  (void)perfil; (void)id; (void)t; (void)e; (void)quando; (void)ligar; (void)desligar; return 1;
}

static void testar_destino_celular(void) {
  const char *alvo;
  char escolhido[] = "cel-1";
  zerar();
  iniciarMotor();
  fase = JF_DENTRO;
  ws = (DiscordWs *)&wsCloseCode;
  snprintf(webBase, sizeof webBase, "https://nuvio.app/j/");
  snprintf(salaId, sizeof salaId, "room-f10");
  jsm_conectou(&motor, 1000);
  juntos_pedir_celular_para(escolhido);
  escolhido[4] = '2';
  juntos_pedir_celular();  // Um QR concorrente não deve transformar o bilhete em envio geral.
  jsm_receber(&motor, "{\"t\":\"celular\",\"codigo\":\"ABCD1234\"}", 1100);
  eventos();
  assert(!strcmp(juntos_bilhete_celular(&alvo), "https://nuvio.app/j/room-f10ABCD1234"));
  assert(alvo && !strcmp(alvo, "cel-1"));
  assert(!juntos_url_celular()[0] && !juntos_url_celular_em());
  juntos_pedir_celular();
  jsm_receber(&motor, "{\"t\":\"celular\",\"codigo\":\"EFGH5678\"}", 4500);
  eventos();
  assert(!strcmp(juntos_bilhete_celular(&alvo), "https://nuvio.app/j/room-f10EFGH5678"));
  assert(!alvo && juntos_url_celular()[0]);
  juntos_pedir_celular_para("cel-2");
  zerar();
  assert(!juntos_bilhete_celular(&alvo)[0] && !alvo);
  puts("F10 convite individual, QR geral e saída da sala OK");
}

// A UI usa juntos_ao_alternar(0) em "Começar sem". O servidor decide quem
// alcança e por quanto tempo. Aqui verificamos o comando e a reação do motor.
static void testar_comecar_sem(void) {
  zerar();
  iniciarMotor();
  fase = JF_DENTRO;
  ws = (DiscordWs *)&wsCloseCode;
  jsm_conectou(&motor, 1000);
  jsm_receber(&motor, "{\"t\":\"sala\",\"seq\":7,\"controle\":\"anfitriao\","
    "\"rel\":{\"estado\":\"esperando\",\"esperando\":[\"r\"],\"prazo\":21000},"
    "\"membros\":[{\"id\":\"u-eu\",\"anf\":true,\"on\":true},"
    "{\"id\":\"r\",\"on\":true,\"st\":\"carregando\"}]}", 1000);
  assert(juntos_sou_anfitriao() && pausaPedida && motor.sala.nEsperando == 1);
  assert(juntos_ao_alternar(0) == 1);
  assert(!strcmp(ultimoEnvio, "{\"t\":\"cmd\",\"op\":\"play\",\"seqBase\":7}"));
  assert(motor.sala.rel.estado == JSE_ESPERANDO && !jsm_membro(&motor, "r")->alc);

  jsm_receber(&motor, "{\"t\":\"sala\",\"seq\":8,"
    "\"rel\":{\"estado\":\"tocando\",\"op\":\"play\",\"autor\":\"u-eu\",\"t0\":1800},"
    "\"membros\":[{\"id\":\"u-eu\",\"anf\":true,\"on\":true},"
    "{\"id\":\"r\",\"on\":true,\"st\":\"carregando\",\"alc\":true}]}", 1200);
  assert(motor.sala.rel.estado == JSE_TOCANDO && !motor.sala.nEsperando && !motor.sala.prazo);
  assert(jsm_membro(&motor, "r")->alc && !jsm_membro(&motor, "u-eu")->alc);
  assert(motor.playArmado && pausaPedida);
  jsm_passo(&motor, 1800);
  assert(!motor.playArmado && !pausaPedida);
  jsm_receber(&motor, "{\"t\":\"membro\",\"id\":\"r\",\"on\":true,\"st\":\"tocando\"}", 34000);
  assert(!jsm_membro(&motor, "r")->alc && !pausaPedida);
  zerar();
  puts("F10 Começar sem: play, retomada agendada e atualização de alc OK");
}

int main(void) {
  // 1. Canceled prep triggers juntosui_sala_descartada (D-01 T39)
  juntos_preparar("tt11280740", 2, 4, "Severance", "", NULL, 0, 0);
  assert(juntos_fase() == JF_PREPARADO && juntos_ativo() == 1);
  juntos_cancelar_preparo();
  assert(!juntos_ativo() && discardedCalls == 1 && closedCalls == 1);

  // 2. T28b freeze in JSE_LOBBY after RECONECTA_TETO without kicking user out
  zerar();
  fase = JF_RECONECTANDO;
  iniciarMotor();
  motor.temSala = 1;
  motor.sala.rel.estado = JSE_LOBBY;
  snprintf(salaId, sizeof salaId, "room1");
  caiuEm = 1000u;
  proxConexao = 0u;
  pedindoBilhete = 0;
  websocket(1000u + RECONECTA_TETO + 500u);
  assert(juntos_ativo() == 1);
  assert(juntos_conexao_caiu() == 1);
  assert(juntos_reconectando() == 0);
  assert(erroCalls == 0);

  // 3. juntos_tentar_reconectar() unfreezes T28b back to JF_RECONECTANDO
  juntos_tentar_reconectar();
  assert(juntos_conexao_caiu() == 0);
  assert(juntos_reconectando() == 1);

  // 4. P6b retains an open player after timeout, then allows a manual retry.
  motor.sala.rel.estado = JSE_TOCANDO;
  caiuEm = 2000u;
  proxConexao = 0u;
  websocket(2000u + RECONECTA_TETO + 500u);
  assert(juntos_ativo() && juntos_no_player() && juntos_conexao_caiu());
  assert(!juntos_reconectando() && !erroCalls && !strcmp(juntos_id(), "room1"));
  juntos_tentar_reconectar();
  assert(juntos_reconectando() && !juntos_conexao_caiu());

  // With the player closed, the existing timeout still reports "caiu" and exits.
  playerOpen = 0;
  websocket(caiuEm + RECONECTA_TETO + 1u);
  assert(!juntos_ativo() && erroCalls == 1 && !strcmp(lastErro, "caiu"));
  playerOpen = 1;

  // A 4403 after joining denotes removal, before admission it means refused entry.
  for (int joined = 0; joined <= 1; joined++) {
    iniciarMotor();
    fase = joined ? JF_DENTRO : JF_AGUARDANDO;
    motor.temSala = joined;
    wsCloseCode = 4403;
    ws = (DiscordWs *)&wsCloseCode;
    erroCalls = 0;
    websocket(70000u);
    assert(!juntos_ativo() && !ws && erroCalls == 1);
    assert(!strcmp(lastErro, joined ? "removido" : "recusado"));
  }
  wsCloseCode = 0;

  // 5. urlCelularEm stamp & reset on pedir_celular
  zerar();
  snprintf(webBase, sizeof webBase, "https://nuvio.app/j/");
  snprintf(salaId, sizeof salaId, "R1");
  snprintf(motor.eu, sizeof motor.eu, "u-eu");
  temMotor = 1;
  assert(juntos_url_celular_em() == 0u);
  urlCelularEm = 12345u;
  snprintf(urlCelular, sizeof urlCelular, "https://nuvio.app/j/R1/tok");
  assert(juntos_url_celular_em() == 12345u);
  juntos_pedir_celular();
  assert(juntos_url_celular_em() == 0u && !urlCelular[0]);

  // 6. F-03: juntos_tentar_reconectar increments gen, preserves "pronto", ignores stale OP_ENTRAR, uses backoff & returns to T28b
  zerar();
  iniciarMotor();
  fase = JF_RECONECTANDO;
  snprintf(salaId, sizeof salaId, "room-f03");
  motor.temSala = 1;
  motor.sala.rel.estado = JSE_LOBBY;
  snprintf(motor.eu, sizeof motor.eu, "u-eu");
  motor.sala.n = 1;
  snprintf(motor.sala.m[0].id, sizeof motor.sala.m[0].id, "u-eu");
  snprintf(motor.sala.m[0].st, sizeof motor.sala.m[0].st, "pronto");
  lobbyCaiu = 1;
  agoraPasso = 5000u;
  Uint32 genAntes = gen;
  juntos_tentar_reconectar();
  assert(gen == genAntes + 1u);
  assert(lobbyCaiu == 0 && fase == JF_RECONECTANDO && caiuEm == 5000u && proxConexao == 5000u);
  assert(!strcmp(motor.sala.m[0].st, "pronto"));
  // Stale OP_ENTRAR with old generation is discarded in juntos_passo()
  if (!mtx) { mtx = SDL_CreateMutex(); cond = SDL_CreateCond(); }
  SDL_LockMutex(mtx);
  caixa[0].tipo = OP_ENTRAR;
  caixa[0].gen = genAntes;
  caixa[0].status = 200;
  caixa[0].txt = strdup("{\"bilhete\":\"stale-ticket\"}");
  nCaixa = 1;
  SDL_UnlockMutex(mtx);
  pedindoBilhete = 1;
  juntos_passo(5100u);
  assert(bilhete[0] == 0);
  // Active failed OP_ENTRAR (500) schedules exponential backoff (1s -> 2s)
  {
    Resp err500 = { .tipo = OP_ENTRAR, .gen = gen, .status = 500, .txt = NULL };
    pedindoBilhete = 1;
    resposta(&err500);
    assert(pedindoBilhete == 0 && atrasoConexao == 1000u && proxConexao == 5100u + 1000u);
    pedindoBilhete = 1;
    resposta(&err500);
    assert(atrasoConexao == 2000u && proxConexao == 5100u + 2000u);
  }
  // Exceeding RECONECTA_TETO after retry returns to T28b (lobbyCaiu == 1)
  proxConexao = 5000u;
  pedindoBilhete = 0;
  websocket(5000u + RECONECTA_TETO + 1u);
  assert(juntos_conexao_caiu() == 1 && juntos_ativo() == 1);
  // Active 404 leaves room cleanly with "sem_sala"
  juntos_tentar_reconectar();
  {
    Resp err404 = { .tipo = OP_ENTRAR, .gen = gen, .status = 404, .txt = NULL };
    erroCalls = 0;
    resposta(&err404);
    assert(!juntos_ativo() && erroCalls == 1 && !strcmp(lastErro, "sem_sala"));
  }

  // 7. F-08 + F-12: JSV_CELULAR stamps urlCelularEm from agoraPasso, and idle profile switch notifies UI close
  zerar();
  snprintf(webBase, sizeof webBase, "https://nuvio.app/j/");
  snprintf(salaId, sizeof salaId, "R2");
  iniciarMotor();
  temMotor = 1;
  agoraPasso = 98765u;
  motor.evIni = 0;
  motor.evN = 1;
  memset(&motor.ev[0], 0, sizeof motor.ev[0]);
  motor.ev[0].tipo = JSV_CELULAR;
  snprintf(motor.ev[0].k, sizeof motor.ev[0].k, "/tok2");
  eventos();
  assert(juntos_url_celular_em() == 98765u);
  zerar();
  closedCalls = 0;
  juntos_perfil_trocado();
  assert(closedCalls == 1);

  testar_destino_celular();
  testar_comecar_sem();
  puts("ALL PASS: f10_lote1_motor_core (engine T28b/T39/QR timestamp + F-03/F-08/F-12)");
  return 0;
}
