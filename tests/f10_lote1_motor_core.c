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
static int fakeSendReturn = 1;
static int fakeSendCalls = 0;
static int pedidosQr;
static int enviarQr(void *ctx, const char *json) {
  (void)ctx;
  assert(strstr(json, "\"t\":\"celular\"") && strstr(json, "\"gen\":"));
  pedidosQr++;
  return 0;
}
static char fakeSentCodigo[64];

static int fakeEnviarBilhete(const char *sid, const char *cod, const char *celId) {
  assert(celId && !strcmp(celId, "cel-ana"));
  (void)sid;
  fakeSendCalls++;
  snprintf(fakeSentCodigo, sizeof fakeSentCodigo, "%s", cod ? cod : "");
  return fakeSendReturn;
}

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
int dws_estado(DiscordWs *w) { (void)w; return DWS_CONECTANDO; }
int dws_codigo_fechamento(DiscordWs *w) { (void)w; return 0; }
char *dws_receber(DiscordWs *w) { (void)w; return NULL; }
int dws_enviar(DiscordWs *w, const char *j) { (void)w; (void)j; return 0; }
DiscordWs *dws_abrir(const char *u) { (void)u; return NULL; }
void dws_fechar(DiscordWs *w) { (void)w; }
void juntosui_evento(const JsEvento *e) { (void)e; }
void juntosui_fonte_diferente(int v, int pal) { (void)v; (void)pal; }
void juntosui_sala_abriu(void) {}
void juntosui_sala_fechou(void) { closedCalls++; }
void juntosui_sala_descartada(void) { discardedCalls++; }
void juntosui_erro(const char *k) { erroCalls++; snprintf(lastErro, sizeof lastErro, "%s", k ? k : ""); }
void juntosui_convite(const JuntosConvite *c) { (void)c; }
void juntosui_convites_limpar(void) {}
void juntosui_convite_falhou(const char *id) { (void)id; }
void juntosui_convite_confirmado(const char *id) { (void)id; }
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
int player_aberto(void) { return 1; }
int player_pausado(void) { return 1; }
int video_pronto(void) { return 0; }
int player_juntos_preparado(void) { return 0; }
int video_tocando(void) { return 0; }
double video_duracao(void) { return 3000.0; }
unsigned video_bufferando_ms(void) { return 0; }
double video_pos_amostra(Uint64 *t) { *t = 1000; return 0.0; }
void player_juntos_pausar(int p) { (void)p; }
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

  // 4. Playing reconnect timeout in player freezes in P-10/P-11 without zerar() (preserves room state)
  //    and blocks duplicate juntos_tentar_reconectar() while retry is in flight.
  motor.sala.rel.estado = JSE_TOCANDO;
  motor.sala.n = 2;
  snprintf(motor.sala.m[0].id, sizeof motor.sala.m[0].id, "u-eu");
  snprintf(motor.sala.m[1].id, sizeof motor.sala.m[1].id, "u-rafa");
  foraDoPlayer = 0;
  caiuEm = 2000u;
  proxConexao = 0u;
  websocket(2000u + RECONECTA_TETO + 500u);
  assert(juntos_ativo() == 1 && juntos_conexao_caiu() == 1 && juntos_reconectando() == 0);
  assert(motor.sala.n == 2 && erroCalls == 0);
  {
    Uint32 genRetry = gen;
    juntos_tentar_reconectar();
    assert(gen == genRetry + 1u && juntos_conexao_caiu() == 0 && juntos_reconectar_em_voo() == 1);
    /* Duplicate retry while request is already in flight must be ignored. */
    juntos_tentar_reconectar();
    assert(gen == genRetry + 1u);
  }
  // Background (outside player, foraDoPlayer == 1) timeout still exits cleanly with "caiu"
  foraDoPlayer = 1;
  caiuEm = 3000u;
  proxConexao = 0u;
  websocket(3000u + RECONECTA_TETO + 500u);
  assert(!juntos_ativo() && erroCalls == 1 && !strcmp(lastErro, "caiu"));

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
  pedidoQrEmVoo = 1;
  motor.ev[0].tipo = JSV_CELULAR;
  snprintf(motor.ev[0].k, sizeof motor.ev[0].k, "/tok2");
  eventos();
  assert(juntos_url_celular_em() == 98765u);
  zerar();
  closedCalls = 0;
  juntos_perfil_trocado();
  assert(closedCalls == 1);

  // 8. [Codex P2-3] Confirmacao P-16 alimentada pelo envio real + descarte de sessao/sala antiga
  {
    char nomeConf[64] = "";
    char sid1[40];
    Uint32 gen1;
    zerar();
    fase = JF_DENTRO;
    snprintf(salaId, sizeof salaId, "room-p16-a");
    iniciarMotor();
    temMotor = 1;
    assert(juntos_pedir_celular_para("cel-ana", "Ana") == 1);
    assert(!strcmp(juntos_alvo_celular_nome(), "Ana"));
    snprintf(sid1, sizeof sid1, "%s", juntos_id());
    gen1 = juntos_sessao_gen();

    /* Envio real bem-sucedido confirma P-16 com o destinatario "Ana" */
    fakeSendCalls = 0; fakeSendReturn = 1;
    assert(juntos_entregar_bilhete_celular(sid1, gen1, "tok-ana-1", "Fallback", fakeEnviarBilhete) == 1);
    assert(fakeSendCalls == 1 && !strcmp(fakeSentCodigo, "tok-ana-1"));
    assert(juntos_celular_enviado_confirmado(nomeConf, sizeof nomeConf) == 1);
    assert(!strcmp(nomeConf, "Ana"));
    juntos_limpar_envio_celular();
    assert(juntos_celular_enviado_confirmado(nomeConf, sizeof nomeConf) == 0);

    /* Falha de transporte NAO confirma P-16 */
    assert(juntos_pedir_celular_para("cel-ana", "Ana") == 1);
    fakeSendCalls = 0; fakeSendReturn = 0;
    assert(juntos_entregar_bilhete_celular(sid1, gen1, "tok-ana-2", "Fallback", fakeEnviarBilhete) == 0);
    assert(juntos_celular_enviado_confirmado(nomeConf, sizeof nomeConf) == 0);

    /* Troca de sala/sessao antes da entrega descarta resposta antiga (confirmed == 0) */
    assert(juntos_pedir_celular_para("cel-ana", "Ana") == 1);
    snprintf(sid1, sizeof sid1, "%s", juntos_id());
    gen1 = juntos_sessao_gen();
    zerar();
    fase = JF_DENTRO;
    snprintf(salaId, sizeof salaId, "room-p16-b");
    iniciarMotor();
    temMotor = 1;
    fakeSendCalls = 0; fakeSendReturn = 1;
    assert(juntos_entregar_bilhete_celular(sid1, gen1, "tok-velho", "Ana", fakeEnviarBilhete) == 0);
    assert(fakeSendCalls == 0);
    assert(juntos_celular_enviado_confirmado(nomeConf, sizeof nomeConf) == 0);
  }

  // 9. Abrir antes do socket e trocar imediatamente de celular para QR.
  zerar();
  fase = JF_PREPARADO;
  iniciarMotor();
  agoraPasso = 2000u;
  motor.enviar = enviarQr;
  assert(juntos_pedir_celular_para("cel-ana", "Ana"));
  assert(pedidosQr == 0 && pedidoQrPendente);
  snprintf(salaId, sizeof salaId, "room-p16");
  snprintf(webBase, sizeof webBase, "https://nuvio.app/j/");
  motor.conectado = motor.temSala = 1;
  despacharPedidoQr(2000u);
  assert(pedidosQr == 1 && pedidoQrEmVoo);
  unsigned antiga = juntos_qr_gen();
  juntos_pedir_celular();
  assert(!juntos_alvo_celular_nome()[0]);
  assert(!juntos_entregar_bilhete_celular(salaId, gen, "manual", "Ana", fakeEnviarBilhete));
  despacharPedidoQr(2100u);
  assert(pedidosQr == 1 && pedidoQrPendente);
  despacharPedidoQr(2000u + JUNTOS_QR_INTERVALO_MS);
  assert(pedidosQr == 2 && !pedidoQrPendente);
  char qrMsg[128];
  snprintf(qrMsg, sizeof qrMsg, "{\"t\":\"celular\",\"codigo\":\"OLD12345\",\"gen\":%u}", antiga);
  jsm_receber(&motor, qrMsg, 5300.0);
  eventos();
  assert(!juntos_url_celular()[0]);
  snprintf(qrMsg, sizeof qrMsg, "{\"t\":\"celular\",\"codigo\":\"NEW12345\",\"gen\":%u}", juntos_qr_gen());
  jsm_receber(&motor, qrMsg, 5400.0);
  eventos();
  assert(strstr(juntos_url_celular(), "NEW12345") && !pedidoQrEmVoo);
  despacharPedidoQr(20000u);
  assert(pedidosQr == 2);

  // 10. Sem resposta, uma repetição automática e nova tentativa pelo botão.
  agoraPasso = 20000u;
  erroCalls = 0;
  juntos_pedir_celular();
  despacharPedidoQr(26000u);
  despacharPedidoQr(32000u);
  despacharPedidoQr(38000u);
  assert(pedidosQr == 4 && !pedidoQrPendente && !pedidoQrEmVoo);
  assert(erroCalls == 1 && !strcmp(lastErro, "qr"));
  jsm_receber(&motor, "{\"t\":\"celular\",\"codigo\":\"LATE1234\"}", 39000.0);
  eventos();
  assert(!juntos_url_celular()[0]);
  agoraPasso = 40000u;
  juntos_pedir_celular();
  assert(pedidosQr == 5 && pedidoQrEmVoo);
  zerar();

  puts("ALL PASS: f10_lote1_motor_core (engine T28b/T39/QR timestamp + F-03/F-08/F-12 + Codex P2-3)");
  return 0;
}
