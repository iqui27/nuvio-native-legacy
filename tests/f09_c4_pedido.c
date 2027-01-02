// G11: os dois clientes usam o motor real. O relay em memória substitui o WebSocket.
#define F09_C4_PEDIDO
#include "juntos_ui_onda0.c"
#include "js.h"

static JsMotor visitante;
static int respostas;
static F10FocusAnchor focoAntesPedido;
static const char pedido[] =
  "{\"t\":\"pedido\",\"quem\":{\"id\":\"guest-req\",\"nome\":\"Beto\",\"av\":\"beto.png\"}}";

Uint32 SDL_GetTicks(void) { return uiClock; }
static int preparando(void *u) { (void)u; return 0; }
static void pausar(void *u, int pausa) { (void)u; (void)pausa; }

static int relay(void *u, const char *json) {
  char tipo[32], quem[JSP_ID];
  assert(js_texto_raiz(json, "t", tipo, sizeof tipo));
  if (!strcmp(tipo, "ola")) return 0;
  assert(!strcmp(tipo, "aceitar") && u == &visitante);
  assert(js_texto_raiz(json, "quem", quem, sizeof quem) && !strcmp(quem, visitante.eu));
  double ok = js_num(json, NULL, "ok", -1);
  assert(ok == 0 || ok == 1);
  respostas++;
  jsm_receber(&visitante, ok ? "{\"t\":\"aceito\"}" : "{\"t\":\"recusado\",\"k\":\"anfitriao\"}", uiClock);
  return 0;
}

static void entregarPedido(void) {
  JsEvento evento;
  jsm_receber(&fakeMotor, pedido, uiClock);
  assert(jsm_evento(&fakeMotor, &evento) && evento.tipo == JSV_PEDIDO);
  juntosui_evento(&evento);
  assert(f10.camada == F10_CAM_PEDIDO);
  assert(!strcmp(pedidoId, visitante.eu) && !strcmp(pedidoNome, "Beto") && !strcmp(pedidoAv, "beto.png"));
}

static void iniciarPedido(int lobby) {
  const JsPlayer player = { .pronto = preparando, .pausar = pausar };
  JsEvento evento;
  juntosui_sala_fechou();
  fakeJuntosAtivo = fakeJuntosNoPlayer = fakePlayerAberto = 1;
  respostas = 0;
  jsm_iniciar(&fakeMotor, "host", "linux", "", 'A', &player, relay, &visitante);
  jsm_iniciar(&visitante, "guest-req", "lg", "", 'A', &player, relay, NULL);
  jsm_conectou(&fakeMotor, uiClock);
  jsm_conectou(&visitante, uiClock);
  jsm_receber(&fakeMotor, "{\"t\":\"sala\",\"seq\":1,\"rel\":{\"estado\":\"lobby\"},"
              "\"membros\":[{\"id\":\"host\",\"anf\":true,\"on\":true,\"st\":\"pronto\"}]}", uiClock);
  assert(jsm_evento(&fakeMotor, &evento) && evento.tipo == JSV_SALA && jsm_sou_anfitriao(&fakeMotor));
  juntosui_evento(&evento);
  if (lobby) {
    juntosui_sala_abriu();
    keyPress(SDLK_RIGHT);
    keyPress(SDLK_RIGHT);
    assert(f10.camada == F10_CAM_SALA);
    focoAntesPedido = f10.focoSala;
  }
  juntosui_atualizar(uiClock);
  jsm_receber(&visitante, "{\"t\":\"aguardando\"}", uiClock);
  assert(jsm_evento(&visitante, &evento) && evento.tipo == JSV_AGUARDANDO);
  entregarPedido();
  assert(foco == 1 && respostas == 0);
}

static void conferirResposta(JsEvTipo tipo, int lobby) {
  JsEvento evento;
  assert(juntos_ativo() && f10.lobbyAberto == lobby);
  assert(f10.camada == (lobby ? F10_CAM_SALA : F10_CAM_NADA));
  if (lobby) {
    assert(f10.focoSala.valid == focoAntesPedido.valid);
    assert(f10.focoSala.kind == focoAntesPedido.kind);
    assert(f10.focoSala.action_id == focoAntesPedido.action_id);
    assert(!strcmp(f10.focoSala.member_id, focoAntesPedido.member_id));
  }
  assert(jsm_evento(&visitante, &evento) && evento.tipo == tipo);
  if (tipo == JSV_RECUSADO) assert(!strcmp(evento.k, "anfitriao"));
  pontAtivarPedido(0, 0); // Callback do quadro anterior: fora do pedido, nao responde de novo.
  uiClock += 30001;
  juntosui_atualizar(uiClock);
  assert(respostas == 1 && !jsm_evento(&visitante, &evento));
}

int main(void) {
  ponteiro_iniciar();
  ponteiro_teste_relogio(uiClockHook);
  iniciarPedido(1);
  keyPress(SDLK_LEFT);
  keyPress(SDLK_RETURN);
  conferirResposta(JSV_ACEITO, 1);

  iniciarPedido(1);
  keyPress(SDLK_RETURN);
  conferirResposta(JSV_RECUSADO, 1);

  iniciarPedido(1);
  keyPress(SDLK_LEFT);
  SDL_Event voltar = { .type = SDL_KEYDOWN };
  voltar.key.keysym.scancode = NV_SCANCODE_BACK;
  assert(juntosui_evento_sdl(&voltar));
  conferirResposta(JSV_RECUSADO, 1);

  uiClock = UINT32_MAX - 10000;
  iniciarPedido(1);
  uiClock += 29999;
  entregarPedido(); // Reenvio após reconexão não renova o prazo.
  juntosui_atualizar(uiClock);
  assert(f10.camada == F10_CAM_PEDIDO && respostas == 0);
  juntosui_atualizar(++uiClock);
  conferirResposta(JSV_RECUSADO, 1);

  iniciarPedido(1);
  keyPress(SDLK_LEFT);
  uiClock += 30000;
  keyPress(SDLK_RETURN); // Input no limite, antes do próximo quadro.
  conferirResposta(JSV_RECUSADO, 1);

  iniciarPedido(1);
  mouseMove(100, 100);
  renderFrame();
  mouseClick(100, 100);
  assert(bgHits == 0 && respostas == 0 && f10.camada == F10_CAM_PEDIDO);
  mouseClick(700, 625);
  conferirResposta(JSV_ACEITO, 1);

  iniciarPedido(1);
  renderFrame();
  mouseClick(900, 625);
  conferirResposta(JSV_RECUSADO, 1);

  iniciarPedido(0);
  keyPress(SDLK_ESCAPE);
  conferirResposta(JSV_RECUSADO, 0);

  iniciarPedido(1);
  JsEvento outro = { .tipo = JSV_PEDIDO, .quem = "guest-2", .nome = "Rin" };
  juntosui_evento(&outro);
  assert(respostas == 1 && f10.camada == F10_CAM_PEDIDO && !strcmp(pedidoId, "guest-2"));
  assert(foco == 1 && jsm_evento(&visitante, &outro) && outro.tipo == JSV_RECUSADO);

  iniciarPedido(1);
  juntosui_sala_fechou();
  uiClock += 30000;
  juntosui_atualizar(uiClock);
  assert(f10.camada == F10_CAM_NADA && respostas == 0);
  puts("PASS: G11 pedido (2 motores, foco seguro, aceite, recusa, Back, prazo, ponteiro, retorno único)");
  return 0;
}
