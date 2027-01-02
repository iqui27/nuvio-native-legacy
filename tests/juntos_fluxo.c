// Real application entry and three production sync motors, deterministic clock.
#define NV_REC_URL "http://fixture.invalid"
#include "../src/juntos.c"
#include <assert.h>

static int playing, prepared, pauses, starts, lobby, failedVideo, roomErrors;
static int selectedStream = 0, socketPending;
static int socketState = DWS_CONECTANDO;
static const char *socketMsgs[4];
static int nSocketMsgs, socketMsgPos;
#ifdef JUNTOS_AUTH
static int authAvailable, authCalls;
#endif
int video_falhou(void) { return failedVideo; }
int player_tem_video(void) { return prepared; }
static int personalSpeed = 100;
int video_velocidade_atual(void) { return personalSpeed; }
void video_velocidade(int v) { personalSpeed = v; }
void video_estatisticas(VideoStats *s) { memset(s, 0, sizeof *s); }
int dws_estado(DiscordWs *w) { (void)w; return socketState; }
int dws_codigo_fechamento(DiscordWs *w) { (void)w; return 0; }
char *dws_receber(DiscordWs *w) {
  (void)w;
  return socketMsgPos < nSocketMsgs ? strdup(socketMsgs[socketMsgPos++]) : NULL;
}
void juntosui_evento(const JsEvento *e) { (void)e; }
void juntosui_fonte_diferente(int v, int pal) { (void)v; (void)pal; }
static Stream testStream;
const Stream *stream_item(int i) { return i == 0 ? &testStream : NULL; }
int stream_atual(void) { return prepared ? selectedStream : -1; }
static double position, now = 10000;
double video_pos(void) { return position; }
static char sent[1024];
static int socketSends, envioFalhou;
static char ultimoCmd[2048];
int dws_enviar(DiscordWs *w, const char *j) { (void)w;
  snprintf(ultimoCmd, sizeof ultimoCmd, "%s", j);
  socketSends++;
  return envioFalhou ? -1 : 0;
}
const char *i18n(const char *s) { return s; }
void player_toast_ex(const char *s, unsigned ms, const char *ic, int c) { (void)s; (void)ms; (void)ic; (void)c; }
int video_velocidade_suportada(void) { return 1; }
int video_velocidade_bloqueada(void) { return 0; }
#ifndef JUNTOS_AUTH_INTEGRATION
void trakt_http_recusada(void) {}
int recomenda_ativo(void) { return 1; }
#endif
const char *recomenda_meu_id(void) { return "host"; }
const char *recomenda_vinculo_nome(void) { return "Host"; }
static int playerOpen = 1;
int player_aberto(void) { return playerOpen; }
int player_pausado(void) { return !playing; }
int video_pronto(void) { return prepared; }
int player_juntos_preparado(void) { return prepared && !failedVideo; }
int video_tocando(void) { return playing; }
double video_duracao(void) { return 7200; }
unsigned video_bufferando_ms(void) { return 0; }
double video_pos_amostra(Uint64 *t) { *t = now; return position; }
void player_juntos_pausar(int p) { playing = !p; if (p) pauses++; else starts++; }
void player_juntos_buscar(double p) { position = p; }
static int syncRate = 1000;
void video_taxa_sync(int v) { syncRate = v; }
void juntosui_sala_abriu(void) { lobby++; }
// Network/socket edges of the room replies: never reached (worker held, no ticket).
void juntosui_sala_fechou(void) {}
static char lastRoomError[32];
void juntosui_erro(const char *k) { snprintf(lastRoomError, sizeof lastRoomError, "%s", k); roomErrors++; }
void juntosui_convite(const JuntosConvite *c) { (void)c; }
static int convitesLimpos, nConvitesConfirmados;
static char conviteConfirmado[96], conviteFalhou[96];
static int nFalhasConvite;
void juntosui_convite_falhou(const char *id) {
  nFalhasConvite++;
  snprintf(conviteFalhou, sizeof conviteFalhou, "%s", id);
}
void juntosui_convites_limpar(void) { convitesLimpos++; nConvitesConfirmados = 0; conviteConfirmado[0] = 0; }
void juntosui_convite_confirmado(const char *id) { nConvitesConfirmados++; snprintf(conviteConfirmado, sizeof conviteConfirmado, "%s", id ? id : ""); }
void atividade_junto(const char *a, const char *b, const char *c, const char *d, int t, int e, int s) { (void)a; (void)b; (void)c; (void)d; (void)t; (void)e; (void)s; }
DiscordWs *dws_abrir(const char *u) { (void)u; return socketPending ? (DiscordWs *)&socketPending : NULL; }
void dws_fechar(DiscordWs *w) { (void)w; }
int perfil_infantil_ativo(void) { return 0; }
const char *rede_ultimo_erro(void) { return "fixture"; }
int diario_definir_flags(int perfil, const char *id, int t, int e, long long quando, unsigned ligar, unsigned desligar) {
  (void)perfil; (void)id; (void)t; (void)e; (void)quando; (void)ligar; (void)desligar;
  return 0;
}
#ifndef JUNTOS_AUTH_INTEGRATION
int recomenda_cabecalhos(const char **c, char *a, size_t na, char *v, size_t nv, char *p, size_t np) { (void)c; (void)a; (void)na; (void)v; (void)nv; (void)p; (void)np;
#ifdef JUNTOS_AUTH
  authCalls++;
  if (!authAvailable) return 0;
  assert(na >= 3200); // The social JWT can exceed the old 400-byte buffer.
  memset(a, 'x', 900); a[900] = 0; c[0] = a; c[1] = NULL;
  return 1;
#endif
  return 0; }
char *rede_postar_st(const char *u, int s, const char *const *c, const char *b, int *st) { (void)u; (void)s; (void)c; (void)b; (void)st;
#ifdef JUNTOS_AUTH
  assert(strlen(c[0]) == 900);
  *st = 200;
  return strdup("{\"id\":\"fixture-room\",\"codigo\":\"K7M2\"}");
#endif
  return NULL; }
char *rede_baixar_st(const char *u, int s, const char *const *c, int *st) { (void)u; (void)s; (void)c; (void)st; return NULL; }
#endif
static int send(void *u, const char *json) { (void)u; snprintf(sent, sizeof sent, "%s", json); return envioFalhou ? -1 : 0; }

static void snapshot(JsMotor *m, int n, int seq, const char *state, double t0) {
  char json[4096], members[2048] = "";
  for (int i = 0; i < n; i++) {
    char member[512];
    snprintf(member, sizeof member, "%s{\"id\":\"%s\",\"nome\":\"P%d\",\"anf\":%s,\"on\":true,\"st\":\"carregando\",\"pct\":42,\"stats\":1,\"rtt\":24,\"offset\":-12,\"drift\":8,\"altura\":2160}", i ? "," : "", i == 0 ? "host" : i == 1 ? "guest1" : "guest2", i, i ? "false" : "true");
    strcat(members, member);
  }
  snprintf(json, sizeof json, "{\"t\":\"sala\",\"seq\":%d,\"s\":%.0f,\"rel\":{\"estado\":\"%s\",\"pos0\":0,\"t0\":%.0f},\"membros\":[%s]}", seq, now, state, t0, members);
  jsm_receber(m, json, now);
}

static Resp respostaConvite(int status, char *txt) {
  assert(nFila && fila[0].tipo == OP_CONVIDAR);
  Resp r = { .tipo = OP_CONVIDAR, .gen = fila[0].gen, .pedido = fila[0].pedido,
             .status = status, .txt = txt };
  free(fila[0].corpo);
  memmove(fila, fila + 1, sizeof fila[0] * (size_t)--nFila);
  return r;
}

static void testarQuedaAntesDeCancelar(int manual, int seek) {
  // O socket caiu antes de Voltar. O novo retrato ja perdeu o pedido efemero.
  juntos_trocar_titulo();
  int antes = lobby;
  char msg[512];
  int seq = motor.sala.seq + 1;
  char alvo[32];
  snprintf(alvo, sizeof alvo, "tt%d", seq);
  int pedido = juntos_confirmar_titulo(alvo, 0, 0, "", "");
  assert(pedido);
  socketState = DWS_CAIU;
  websocket(agoraPasso);
  assert(!troca.pedido && fase == JF_RECONECTANDO && !motor.conectado);
  juntos_desistir_titulo();
  if (manual) {
    lobbyCaiu = 1;
    unsigned geracaoAntes = gen;
    juntos_tentar_reconectar();
    assert(gen != geracaoAntes);
  }
  socketState = DWS_ABERTO;
  ws = dws_abrir("ws://fixture.invalid");
  websocket(agoraPasso + 1);
  assert(motor.conectado && fase == JF_DENTRO);
  if (seek) {
    // So o retrato mais recente chega. O convidado moveu a reproducao.
    snprintf(msg, sizeof msg, "{\"t\":\"sala\",\"trocaManual\":1,\"seq\":%d,"
      "\"rel\":{\"ep\":\"%s\",\"estado\":\"lobby\",\"autor\":\"guest\",\"op\":\"seek\",\"pos0\":5,"
      "\"seqTroca\":%d,\"autorTroca\":\"host\",\"idTroca\":%d},"
      "\"membros\":[{\"id\":\"host\",\"anf\":true,\"on\":true}]}", seq + 1, alvo, seq, pedido);
    seq++;
  } else {
    snprintf(msg, sizeof msg, "{\"t\":\"sala\",\"trocaManual\":1,\"seq\":%d,"
      "\"rel\":{\"ep\":\"%s\",\"estado\":\"lobby\",\"autor\":\"host\",\"op\":\"proximo\"},"
      "\"membros\":[{\"id\":\"host\",\"anf\":true,\"on\":true}]}", seq, alvo);
  }
  jsm_receber(&motor, msg, now);
  eventos();
  assert(motor.sala.seq == seq && !strcmp(motor.sala.ep, alvo));
  if (seek) {
    assert(!strcmp(motor.sala.autor, "guest") && motor.sala.rel.pos0 == 5);
    assert(!strcmp(motor.sala.autorTroca, "host") && motor.sala.idTroca == pedido);
  }
  assert(!juntos_titulo_confirmado() && !abrirPedido && lobby == antes);
  assert(!juntos_trocando_titulo());
}

static void testarTroca(void) {
  int antes = lobby, erros = roomErrors;
  char msg[512];
  abrirPedido = 0;
  snprintf(motor.sala.ep, sizeof motor.sala.ep, "tt1");
  juntos_trocar_titulo();
  int envios = socketSends;
  assert(!juntos_confirmar_titulo("tt2", 0, 0, "", "")); // sem capacidade
  motor.sala.trocaManual = 1;
  assert(!juntos_confirmar_titulo("tt", 0, 0, "", ""));
  assert(!juntos_confirmar_titulo("tt1", 0, 0, "", ""));
  motor.sala.controleAnf = 1;
  motor.sala.m[0].anf = 0;
  assert(!juntos_confirmar_titulo("tt2", 0, 0, "", ""));
  motor.sala.m[0].anf = 1;
  assert(socketSends == envios);
  envioFalhou = 1;
  assert(!juntos_confirmar_titulo("tt2", 0, 0, "", "") && !troca.pedido);
  envioFalhou = 0;
  int id = juntos_confirmar_titulo("tt2", 0, 0, "", "");
  assert(id && strstr(ultimoCmd, "\"trocarTitulo\"") && !strstr(ultimoCmd, "proximo"));
  assert(!juntos_confirmar_titulo("tt3", 0, 0, "", ""));
  jsm_receber(&motor, "{\"t\":\"recusado\",\"k\":\"rapido\"}", now);
  eventos();
  assert(troca.pedido == id && !abrirPedido);
  snprintf(msg, sizeof msg, "{\"t\":\"recusado\",\"pedidoTitulo\":%d}", id);
  jsm_receber(&motor, msg, now);
  eventos();
  assert(!troca.pedido && juntos_trocando_titulo());
  assert(juntos_confirmar_titulo("tt2", 0, 0, "", ""));
  websocket(agoraPasso + 10000u);
  assert(!troca.pedido && !abrirPedido && lobby == antes);
  const char *formato = "{\"t\":\"sala\",\"trocaManual\":1,\"pedidoTitulo\":%d,\"seq\":%d,"
    "\"rel\":{\"ep\":\"tt%d\",\"estado\":\"lobby\",\"autor\":\"host\",\"op\":\"proximo\"},"
    "\"membros\":[{\"id\":\"host\",\"anf\":true,\"on\":true}]}";
  id = juntos_confirmar_titulo("tt2", 0, 0, "", "");
  assert(id);
  juntos_desistir_titulo();
  snprintf(msg, sizeof msg, formato, id, 2, 2);
  jsm_receber(&motor, msg, now);
  eventos();
  assert(!abrirPedido && lobby == antes && !juntos_titulo_confirmado());
  juntos_trocar_titulo();
  id = juntos_confirmar_titulo("tt3", 0, 0, "", "");
  assert(id);
  snprintf(msg, sizeof msg, formato, id, 3, 4);
  jsm_receber(&motor, msg, now);
  eventos();
  assert(!troca.pedido && !abrirPedido && lobby == antes);
  id = juntos_confirmar_titulo("tt3", 0, 0, "", "");
  assert(id);
  snprintf(msg, sizeof msg, formato, id, 4, 3);
  int errosAntes = roomErrors;
  jsm_receber(&motor, msg, now);
  jsm_receber(&motor, "{\"t\":\"sala\",\"trocaManual\":1,\"seq\":5,"
    "\"rel\":{\"ep\":\"tt3\",\"estado\":\"lobby\",\"autor\":\"guest\",\"op\":\"seek\"},"
    "\"membros\":[{\"id\":\"host\",\"anf\":true,\"on\":true}]}", now);
  eventos();
  assert(juntos_titulo_confirmado() == id && !juntos_trocando_titulo());
  assert(abrirPedido && !strcmp(abrirImdb, "tt3") && lobby == antes + 1);
  assert(roomErrors == errosAntes && motor.sala.seq == 5);
  abrirPedido = 0;
  id = juntos_escolher_titulo("tt6", 0, 0, "", "");
  assert(id);
  snprintf(msg, sizeof msg, formato, id, 6, 6);
  jsm_receber(&motor, msg, now);
  jsm_receber(&motor, "{\"t\":\"sala\",\"trocaManual\":1,\"seq\":7,"
    "\"rel\":{\"ep\":\"tt7\",\"estado\":\"lobby\",\"autor\":\"guest\",\"op\":\"proximo\"},"
    "\"membros\":[{\"id\":\"host\",\"anf\":true,\"on\":true}]}", now);
  eventos();
  assert(!juntos_titulo_confirmado() && !troca.pedido && lobby == antes + 2);
  assert(abrirPedido && !strcmp(abrirImdb, "tt7"));
  abrirPedido = 0;
  juntos_trocar_titulo();
  assert(juntos_confirmar_titulo("tt8", 0, 0, "", ""));
  juntos_desistir_titulo();
  fecharWs();
  ws = dws_abrir("ws://fixture.invalid");
  jsm_conectou(&motor, now);
  jsm_receber(&motor, "{\"t\":\"sala\",\"trocaManual\":1,\"seq\":8,"
    "\"rel\":{\"ep\":\"tt8\",\"estado\":\"lobby\",\"autor\":\"host\",\"op\":\"proximo\"},"
    "\"membros\":[{\"id\":\"host\",\"anf\":true,\"on\":true}]}", now);
  eventos();
  assert(!juntos_titulo_confirmado() && !abrirPedido && lobby == antes + 2);
  testarQuedaAntesDeCancelar(0, 0);
  testarQuedaAntesDeCancelar(1, 0);

  // Dois clientes podem escolher o mesmo filme e gerar o mesmo numero local.
  juntos_trocar_titulo();
  id = juntos_confirmar_titulo("tt11", 0, 0, "", "");
  assert(id);
  juntos_desistir_titulo();
  snprintf(msg, sizeof msg, "{\"t\":\"sala\",\"trocaManual\":1,\"pedidoTitulo\":%d,\"seq\":11,"
    "\"rel\":{\"ep\":\"tt11\",\"estado\":\"lobby\",\"autor\":\"guest\",\"op\":\"proximo\"},"
    "\"membros\":[{\"id\":\"host\",\"anf\":true,\"on\":true},{\"id\":\"guest\",\"on\":true}]}", id);
  jsm_receber(&motor, msg, now);
  eventos();
  assert(!juntos_titulo_confirmado() && abrirPedido && !strcmp(abrirImdb, "tt11"));
  assert(lobby == antes + 3);
  assert(roomErrors > erros);
  abrirPedido = 0;
  testarQuedaAntesDeCancelar(0, 1);
  testarQuedaAntesDeCancelar(1, 1);

  // O convidado escolhe o mesmo titulo depois de uma troca intermediaria.
  // So a ultima navegacao vale, mesmo com o mesmo numero de pedido.
  id = juntos_escolher_titulo("tt2", 0, 0, "", "");
  assert(id);
  int seq = motor.sala.seq;
  snprintf(msg, sizeof msg, formato, id, seq + 1, 2);
  jsm_receber(&motor, msg, now);
  snprintf(msg, sizeof msg, formato, id, seq + 2, 3);
  jsm_receber(&motor, msg, now);
  snprintf(msg, sizeof msg, "{\"t\":\"sala\",\"trocaManual\":1,\"seq\":%d,"
    "\"rel\":{\"ep\":\"tt2\",\"estado\":\"lobby\",\"autor\":\"host\",\"op\":\"seek\","
    "\"autorTroca\":\"guest\",\"seqTroca\":%d,\"idTroca\":%d},"
    "\"membros\":[{\"id\":\"host\",\"anf\":true,\"on\":true}]}", seq + 4, seq + 3, id);
  jsm_receber(&motor, msg, now);
  eventos();
  assert(!juntos_titulo_confirmado() && abrirPedido && !strcmp(abrirImdb, "tt2"));
  assert(lobby == antes + 4);
  abrirPedido = 0;
  assert(juntos_escolher_titulo("tt5", 0, 0, "", ""));
  fecharWs();
  assert(!troca.pedido && !motor.sala.trocaManual);
}

int main(void) {
  juntos_preparar("tt1", 0, 0, "Film", "", NULL, 0, 0);
  assert(fase == JF_PREPARADO && temMotor && juntos_precarregando());
  assert(motor.sala.n == 1 && !strcmp(motor.sala.m[0].st, "carregando"));
  assert(abrirPedido && !strcmp(abrirImdb, "tt1") && !escolhendo);
  assert(juntos_ao_alternar(0) == 1 && starts == 0);
#ifdef JUNTOS_TCL
  // Previous ExoPlayer failure survives exit; no source belongs to this player yet.
  failedVideo = 1;
  juntos_passo(10001);
  assert(fase == JF_PREPARADO && abrirPedido && temMotor);
  char imdb[24], title[160], poster[512]; int season, episode;
  assert(juntos_pediu_abrir(imdb, sizeof imdb, &season, &episode,
                            title, sizeof title, poster, sizeof poster));
  juntos_passo(10002); // player opened, still waiting for the new source
  assert(fase == JF_PREPARADO && temMotor);
  failedVideo = 0;
#endif
  prepared = 1;
#ifdef JUNTOS_TCL
  // Duration + paused readiness must now reach room creation (worker held).
  fioVivo = 1;
  snprintf(testStream.rotulo, sizeof testStream.rotulo, "Android fixture");
  juntos_passo(10003);
  assert(fase == JF_CRIANDO && nFila == 1 && fila[0].tipo == OP_CRIAR);
  free(fila[0].corpo); nFila = 0; fioVivo = 0;
#endif
  motor.enviar = send; motor.conectado = 1;
  snapshot(&motor, 1, 1, "lobby", now);
  assert(pauses > 0 && !playing);
  JsMotor guests[2];
  for (int i = 0; i < 2; i++) {
    jsm_iniciar(&guests[i], i ? "guest2" : "guest1", "mac", "", 'A', &motor.p, send, NULL);
    guests[i].conectado = 1;
    snapshot(&motor, i + 2, 1, "lobby", now);
    snapshot(&guests[i], i + 2, 1, "lobby", now);
    assert(motor.sala.n == i + 2 && starts == 0);
    assert(jsm_cmd(&guests[i], "comecar", -1, NULL, now) == 0);
  }
  assert(motor.sala.m[2].pct == 42 && motor.sala.m[2].rtt == 24);
  assert(motor.sala.m[2].offset == -12 && motor.sala.m[2].altura == 2160);
  motor.rel.tem = 1; motor.rel.melhorRtt = 24; motor.rel.offset = 0;
  motor.altura = 2160;
  jsm_passo(&motor, now);
  assert(strstr(sent, "\"stats\":1") && strstr(sent, "\"altura\":2160"));
  jsm_receber(&motor, "{\"t\":\"membro\",\"id\":\"guest2\",\"on\":true,\"st\":\"pronto\",\"stats\":1,\"rtt\":30,\"offset\":-9}", now);
  assert(!strcmp(motor.sala.m[2].st, "pronto") && motor.sala.m[2].rtt == 30);
  assert(jsm_cmd(&motor, "play", -1, NULL, now) == 0);
  assert(juntos_ao_alternar(0) == 1 && lobby == 1 && starts == 0);
  assert(juntos_comecar() == 1 && strstr(sent, "comecar"));
  for (int i = 0; i < 3; i++) {
    JsMotor *m = i ? &guests[i - 1] : &motor;
    m->sync.latPlayMs = 0;
    snapshot(m, 3, 2, "tocando", now + 3000);
    assert(m->playArmado);
    jsm_passo(m, now + 2900);
    assert(starts == 0);
  }
  now += 3000;
  for (int i = 0; i < 3; i++) jsm_passo(i ? &guests[i - 1] : &motor, now);
  assert(starts == 3 && playing);
  assert(!juntos_precarregando());
  // Invite while POST /v1/sala is in flight: the HTTP answer alone is not
  // enough. The Durable Object is authoritative, so the batch leaves only
  // after the first websocket snapshot confirms this TV as host.
  assert(!fioVivo); fioVivo = 1;   // keep requests in the queue, no worker thread
  fase = JF_CRIANDO; salaId[0] = 0; prep.n = 0; prep.enviados = 0;
  motor.temSala = 0; motor.conectado = 0;
  socketPending = 1; socketState = DWS_CONECTANDO;
  nSocketMsgs = socketMsgPos = 0;
  const char *friend1 = "friend1";
  assert(juntos_convidar(&friend1, 1));
  assert(juntos_convidar(&friend1, 1)); // OK repetido antes da resposta HTTP
  assert(prep.n == 1 && nFila == 0);
  prep.enviados = 1;
  assert(juntos_convidar(&friend1, 1) && prep.n == 1); // já incluído no POST em voo
  prep.enviados = 0;
  char reply[] = "{\"id\":\"0123456789abcdef0123456789abcdef\",\"codigo\":\"K7M2\",\"bilhete\":\"fixture\",\"ws\":\"ws://fixture.invalid\"}";
  Resp created = { .tipo = OP_CRIAR, .status = 200, .txt = reply };
  resposta(&created);
  assert(ws && fase == JF_CONECTANDO);
  assert(nFila == 0 && convitesAguardamRetrato);
  socketState = DWS_ABERTO;
  socketMsgs[0] = "{\"t\":\"sala\",\"seq\":1,\"s\":10000,\"rel\":{\"estado\":\"lobby\",\"pos0\":0,\"t0\":10000},\"membros\":[{\"id\":\"host\",\"nome\":\"Host\",\"anf\":true,\"on\":true,\"st\":\"carregando\"}]}";
  nSocketMsgs = 1;
  websocket((Uint32)now);
  assert(motor.temSala && !convitesAguardamRetrato);
  assert(nFila == 1 && fila[0].tipo == OP_CONVIDAR && strstr(fila[0].corpo, "\"friend1\""));
  char inviteReply[] = "{\"convidados\":[\"friend1\",\"intruso\"]}";
  Resp invited = respostaConvite(200, inviteReply);
  resposta(&invited);
  assert(nConvitesConfirmados == 1 && !strcmp(conviteConfirmado, "friend1"));
  const char *amigos[] = { "friend2", "friend3" };
  assert(juntos_convidar(amigos, 2));
  Resp parcial = respostaConvite(200, "{\"convidados\":[\"friend3\"]}");
  assert(juntos_convidar(&friend1, 1));
  Resp antigo = respostaConvite(404, NULL);
  assert(juntos_convidar(&friend1, 1));
  Resp novo = respostaConvite(200, inviteReply);
  resposta(&parcial);
  assert(nConvitesConfirmados == 2 && !strcmp(conviteConfirmado, "friend3"));
  assert(nFalhasConvite == 1 && !strcmp(conviteFalhou, "friend2"));
  resposta(&novo);
  resposta(&antigo);
  assert(nConvitesConfirmados == 3 && nFalhasConvite == 1);
  assert(juntos_convidar(amigos, 1));
  Resp outra = respostaConvite(200, "{\"convidados\":[\"friend2\"]}");
  salaId[0] = 'a';
  resposta(&outra);
  salaId[0] = '0';
  outra.gen++;
  resposta(&outra);
  assert(nConvitesConfirmados == 3 && nFalhasConvite == 1);
  motor.sala.espera = 20;
  envioFalhou = 1;
  assert(juntos_definir_espera(60) == -1 && motor.sala.espera == 20);
  envioFalhou = 0;
  motor.conectado = 0;
  assert(!juntos_definir_espera(60) && motor.sala.espera == 20);
  motor.conectado = 1;
  assert(juntos_definir_espera(60) == 1 && motor.sala.espera == 20);
  testarTroca();
  socketState = DWS_CONECTANDO;
  nSocketMsgs = socketMsgPos = 0;
  int confirmadosAntes = nConvitesConfirmados;
  int antesErroConvite = roomErrors;
  assert(juntos_convidar(amigos, 1));
  Resp inviteDenied = respostaConvite(404, inviteReply);
  assert(juntos_convidar(amigos + 1, 1));
  Resp emptyInvite = respostaConvite(200, "{\"convidados\":[]}");
  resposta(&inviteDenied);
  assert(nConvitesConfirmados == confirmadosAntes);
  assert(nFalhasConvite == 2 && !strcmp(conviteFalhou, "friend2"));
  assert(roomErrors == antesErroConvite + 1 && !strcmp(lastRoomError, "convite"));
  resposta(&emptyInvite);
  assert(nFalhasConvite == 3 && !strcmp(conviteFalhou, "friend3"));
  assert(nConvitesConfirmados == confirmadosAntes && roomErrors == antesErroConvite + 2);
  nFila = FILA;
  assert(!juntos_convidar(&friend1, 1));
  assert(roomErrors == antesErroConvite + 3);
  // Se nem a criação couber na fila, o lobby deve permitir outra tentativa.
  fase = JF_PREPARADO;
  salaId[0] = 0;
  criarSala();
  assert(fase == JF_PREPARADO && salaFalhou && prep.enviados == 0);
  assert(roomErrors == antesErroConvite + 4 && !strcmp(lastRoomError, "rede"));
  nFila = 0;
  zerar();   // later Android/auth fixtures start their own independent room
#ifdef JUNTOS_TCL
  // A sessão anterior encerrou o motor. Prepare uma sala nova antes de simular a falha local.
  juntos_preparar("tt1", 0, 0, "Film", "", NULL, 0, 0);
  assert(fase == JF_PREPARADO && temMotor);
  assert(juntos_pediu_abrir(imdb, sizeof imdb, &season, &episode,
                            title, sizeof title, poster, sizeof poster));
  failedVideo = 1;
  juntos_passo(10004);
  assert(fase == JF_OCIOSO && !temMotor); // a failure of our own source still exits
#endif
#ifdef JUNTOS_62
  // Saved-source playback deliberately has no selected list item (app.c).
  failedVideo = 0; prepared = 1; selectedStream = -1; playing = 0;
  fioVivo = 1;
  for (int i = 0; i < nFila; i++) free(fila[i].corpo);
  nFila = 0;
  juntos_preparar("tt62", 0, 0, "Saved film", "", NULL, 0, 0);
  abrirPedido = 0; // app consumed the request: open=0, ready=1
  juntos_passo(20000);
  assert(fase == JF_CRIANDO && nFila == 1 && fila[0].tipo == OP_CRIAR);
  assert(strstr(fila[0].corpo, "7200000"));
  free(fila[0].corpo); nFila = 0;
  int errorsBefore = roomErrors, startsBefore = starts;
  Resp denied = { .tipo = OP_CRIAR, .status = 401 };
  resposta(&denied);
  assert(roomErrors == errorsBefore + 1 && temMotor && juntos_precarregando());
  juntos_passo(25000);
  assert(nFila == 0); // no repeated failing requests
  assert(juntos_comecar() == 1);
  assert(playing && starts == startsBefore + 1 && !juntos_ativo());
  // HTTP success must retain the host before any WebSocket snapshot arrives.
  for (socketPending = 0; socketPending <= 1; socketPending++) {
    playing = 0;
    juntos_preparar("tt62", 0, 0, "Saved film", "", NULL, 0, 0);
    abrirPedido = 0;
    juntos_passo(30000 + socketPending);
    assert(fase == JF_CRIANDO && nFila == 1 && fila[0].tipo == OP_CRIAR);
    free(fila[0].corpo); nFila = 0;
    char success[] = "{\"id\":\"0123456789abcdef0123456789abcdef\",\"codigo\":\"K7M2\",\"bilhete\":\"fixture\",\"ws\":\"ws://fixture.invalid\"}";
    Resp accepted = { .tipo = OP_CRIAR, .status = 200, .txt = success };
    resposta(&accepted);
    assert(fase == JF_CONECTANDO && !motor.temSala && !motor.conectado);
    assert(juntos_sou_anfitriao() && motor.sala.rel.estado == JSE_LOBBY);
    unsigned pendingGen = gen;
    assert(juntos_comecar() == 1 && playing && gen != pendingGen);
    assert(roomErrors == errorsBefore + 2 + socketPending);
    assert(!juntos_ativo() && !ws);
    for (int i = 0; i < nFila; i++) free(fila[i].corpo);
    nFila = 0;
  }
  puts("PASS: ready=1 open=0 without stream index; HTTP 401 then solo Start; HTTP 200 with failed/pending socket then solo Start");
#endif
#ifdef JUNTOS_AUTH
  zerar();
  prepared = 1; failedVideo = 0; playing = 0; fioVivo = 1;
  for (int i = 0; i < nFila; i++) free(fila[i].corpo);
  nFila = 0;
  juntos_preparar("tt123", 0, 0, "Auth film", "", NULL, 0, 0);
  abrirPedido = 0;
  juntos_passo(40000);
  free(fila[0].corpo); nFila = 0;
  Resp missing = { .tipo = OP_CRIAR, .status = 401 };
  resposta(&missing);
  assert(!strcmp(lastRoomError, "auth"));
  juntos_passo(40001);
  assert(motor.sala.m[0].pct == 0 && strcmp(motor.sala.m[0].st, "carregando"));
  juntos_passo(51000);
  assert(fase == JF_CRIANDO && nFila == 1);
  // Exercise the real worker with a JWT larger than 400 bytes.
  authAvailable = 1;
  SDL_Thread *worker = SDL_CreateThread(fioLaco, "auth-fixture", NULL);
  assert(worker);
  SDL_DetachThread(worker);
  for (int i = 0; i < 100; i++) {
    SDL_LockMutex(mtx);
    int done = nCaixa > 0;
    SDL_UnlockMutex(mtx);
    if (done) break;
    SDL_Delay(10);
  }
  SDL_LockMutex(mtx);
  assert(nCaixa == 1 && caixa[0].status == 200);
  Resp recovered = caixa[0]; nCaixa = 0;
  SDL_UnlockMutex(mtx);
  resposta(&recovered); free(recovered.txt);
  assert(authCalls > 0 && !salaFalhou && !strcmp(juntos_codigo(), "K7M2"));
  puts("PASS: missing auth shown, loading cleared, room retried, social-sized JWT creates room");
#endif
  puts("PASS: lobby preload gate; host + two guests; live stats; lobby-only start; shared countdown; invite during room creation");
  return 0;
}
