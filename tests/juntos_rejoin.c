// Remote room updates must not undo Back; Rejoin uses the latest snapshot.
#define main fluxo_main
#include "juntos_fluxo.c"
#undef main

// Compile production UI boundaries, counting every draw and sidebar opening.
#include "juntosui_priv.h"
#include "teclado.h"
#include "relogiocap.h"
#define NV_VTELA_W 1920
#define NV_VTELA_H 1080
static F10UiCtx f10;
static int draws, relogioIniciado;
static uint64_t f10RelogioMs;
static float origemX, origemY;
static void juntosOrigem(float dx, float dy) { origemX = dx; origemY = dy; }
static void f10GarantirInit(void) {}
static void f10SincronizarMetaCtx(void) {}
static int noPlayer(void) { return juntos_no_player() && player_aberto(); }
static int travaAbertaSegura(void) { return 0; }
static int playerOpcoesAbertaSegura(void) { return 0; }
int stream_folha_aberta(void) { return 0; }
void player_inicio_saida(PlaySaida s) { (void)s; }
int central_aberta(void) { return 0; }
void f10_player_cancelar_pressao_foco(F10UiCtx *ctx) { ctx->okPress.active = 0; }
void juntosui_cancelar_pressao_foco(void) { f10_player_cancelar_pressao_foco(&f10); }
float gfx_escala_entrar(void) { draws++; return 1; }
void gfx_escala_sair(float e) { (void)e; }
void gfx_transformar(float x, float y, float s, float dx, float dy) { (void)x; (void)y; (void)s; (void)dx; (void)dy; }
void gfx_sem_transformar(void) {}
float gfx_escala_txt(void) { return 1; }
void ponteiro_camada(void) { draws++; }
static void pontSemAcao(int a, int b) { (void)a; (void)b; }
void ponteiro_alvo(float x, float y, float w, float h, PonteiroFn focar, PonteiroFn ativar, int a, int b) { draws++; }
void f10_player_desenhar(F10UiCtx *ctx, const JsMotor *m, uint64_t ms) { draws++; }
void f10_sala_desenhar(F10UiCtx *ctx, const JsMotor *m, uint64_t ms) { draws++; }
void f10_sala_desenhar_t39(F10UiCtx *ctx, uint64_t ms) { draws++; }
static int hostVidro(void *u) { return 0; }
static void corTok(GfxRect r, float raio, uint32_t token, float alfa) { draws++; }
static void f10s_desenhar_superficie(GfxRect r, float raio, int vid, uint32_t tok, float alfa, int sombra) { draws++; }
static void desenharPedido(void) { draws++; }
int juntosui_codigo_tela(void) { return 0; }
static int plTecladoMeu;
static int plUsaIlha(void) { return 0; }
static void plDesenharResumo(void) { draws++; }
static void plDesenharCue(void) { draws++; }
static void plDesenharFalas(void) { draws++; }
static void plTecladoFolhaDesenhar(void) { draws++; }
int teclado_folha(void) { return 0; }
void teclado_desenhar(Uint32 agora) { (void)agora; draws++; }
#include "juntos_ui_boundary.h"

static void remoteTitle(int seq, const char *ep, const char *title) {
  char json[1024];
  snprintf(json, sizeof json,
    "{\"t\":\"sala\",\"seq\":%d,\"rel\":{\"ep\":\"%s\","
    "\"estado\":\"pausado\",\"pos0\":321,\"t0\":10000},\"cfg\":{\"titulo\":\"%s\"},"
    "\"membros\":[{\"id\":\"guest1\",\"nome\":\"Guest\",\"on\":true}]}", seq, ep, title);
  jsm_receber(&motor, json, now);
  juntos_passo((Uint32)now);
}

// Mirror the production player callers: a consumed seek skips local seeking;
// a true preload predicate pauses playback directly, bypassing motor adapters.
static void isolationMatrix(void) {
  enum Path { PLAY, PAUSE, SEEK, NEXT, TITLE, PRELOAD, SCHEDULED, READY,
    REMOTE_PLAY, REMOTE_PAUSE, REMOTE_SEEK, REMOTE_TITLE, REMOTE_LOBBY,
    RATE, FRAME, SOURCE, OPEN, CLOSE, KEY_OK, KEY_CHANNEL, KEY_STALE, POINTER,
    OVERLAY, COUNTDOWN, SIDEBAR };
  const struct { const char *name; enum Path path; } cases[] = {
    {"local play", PLAY}, {"local pause", PAUSE}, {"local seek", SEEK},
    {"local next", NEXT}, {"local title", TITLE}, {"preload", PRELOAD},
    {"scheduled preload", SCHEDULED}, {"ready", READY},
    {"remote play", REMOTE_PLAY}, {"remote pause", REMOTE_PAUSE},
    {"remote seek", REMOTE_SEEK}, {"remote title", REMOTE_TITLE},
    {"remote lobby", REMOTE_LOBBY}, {"sync rate", RATE},
    {"frame/source reporting", FRAME}, {"source selection", SOURCE},
    {"pending open", OPEN}, {"room close", CLOSE},
    {"OK outside player", KEY_OK}, {"CH+ outside player", KEY_CHANNEL},
    {"stale sidebar input", KEY_STALE}, {"pointer outside player", POINTER},
    {"overlay outside player", OVERLAY}, {"countdown outside player", COUNTDOWN},
    {"stale sidebar drawing", SIDEBAR}
  };
  int failures = 0;
  for (size_t i = 0; i < sizeof cases / sizeof cases[0]; i++) {
    zerar();
    iniciarMotor();
    fase = JF_DENTRO;
    motor.conectado = 1;
    motor.enviar = send;
    snapshot(&motor, 1, 1, "pausado", now);
    snprintf(motor.sala.ep, sizeof motor.sala.ep, "tt1");
    abrirPedido = escolhendo = 0;
    assert(!juntos_ao_voltar());
    ws = (DiscordWs *)&socketPending;
    playerOpen = prepared = playing = 1;
    position = 42;
    syncRate = 1050;
    personalSpeed = 125;
    fonteEscolhida = fonteVista = -1;
    fonteSolicitada = 0;
    snprintf(motor.stApp, sizeof motor.stApp, "procurando");
    sent[0] = 0;
    int before = lobby, sentBefore = socketSends, ok = 1;
    double expectedPosition = 42;
    switch (cases[i].path) {
      case PLAY: ok = !juntos_ao_alternar(0); break;
      case PAUSE: ok = !juntos_ao_alternar(1); break;
      case SEEK:
        if (!juntos_ao_buscar(77)) player_juntos_buscar(77);
        expectedPosition = 77;
        break;
      case NEXT: ok = !juntos_ao_proximo("tt2"); break;
      case TITLE: juntos_escolher_titulo("tt2", 0, 0, "Other film", ""); break;
      case SCHEDULED:
        motor.playArmado = 1;
        motor.sala.rel.estado = JSE_TOCANDO;
        motor.sala.rel.t0 = SDL_GetTicks64() + 60000;
        /* fall through */
      case PRELOAD:
        if (cases[i].path == PRELOAD) motor.sala.rel.estado = JSE_LOBBY;
        if (juntos_precarregando()) player_juntos_pausar(1);
        break;
      case READY: ok = !motor.p.pronto(motor.p.u); break;
      case REMOTE_PLAY: snapshot(&motor, 1, 2, "tocando", now); break;
      case REMOTE_PAUSE: snapshot(&motor, 1, 2, "pausado", now); break;
      case REMOTE_SEEK: motor.p.buscar(motor.p.u, 999); break;
      case REMOTE_TITLE: remoteTitle(2, "tt2", "New title"); break;
      case REMOTE_LOBBY:
        snapshot(&motor, 1, 2, "lobby", now);
        juntos_passo((Uint32)now);
        if (juntos_precarregando() && video_tocando()) player_juntos_pausar(1);
        break;
      case RATE: motor.p.velocidade(motor.p.u, 100); break;
      case FRAME: juntos_passo((Uint32)now); break;
      case SOURCE:
        juntos_fonte_escolhida();
        escolhendo = 1; // Late addon result from the abandoned player.
        ok = !juntos_escolhendo_fonte() && !juntos_aguarda_fonte();
        ok &= juntos_escolher_fonte(&testStream, 1, 20000, 0) == -1;
        escolhendo = 0;
        break;
      case OPEN: {
        char id[24], title[160], poster[512]; int t, e;
        pedirAbrir("tt2", "Late title", "");
        ok = !juntos_pediu_abrir(id, sizeof id, &t, &e, title, sizeof title, poster, sizeof poster);
        break;
      }
      case CLOSE: zerar(); break;
      case KEY_OK: case KEY_CHANNEL: case KEY_STALE: case POINTER: {
        memset(&f10, 0, sizeof f10);
        f10.camada = cases[i].path == KEY_STALE ? F10_CAM_PAINEL : F10_CAM_NADA;
        SDL_Event e = {0};
        e.type = cases[i].path == POINTER ? SDL_MOUSEBUTTONDOWN : SDL_KEYDOWN;
        e.key.keysym.sym = cases[i].path == KEY_CHANNEL ? SDLK_PAGEUP : SDLK_RETURN;
        ok = !juntosui_evento_sdl(&e) && !f10.okPress.active;
        break;
      }
      case OVERLAY: case COUNTDOWN: case SIDEBAR:
        memset(&f10, 0, sizeof f10);
        f10.camada = f10.camadaVisual = cases[i].path == SIDEBAR ? F10_CAM_PAINEL : F10_CAM_SALA;
        f10.surfPainel.active = cases[i].path == SIDEBAR;
        f10.countdown.active = cases[i].path == COUNTDOWN;
        f10.surfSala.active = cases[i].path == OVERLAY;
        draws = 0;
        juntosui_desenhar((Uint32)now);
        ok = draws == 0;
        break;
    }
    ok &= position == expectedPosition && playing && syncRate == 1050 && personalSpeed == 125;
    ok &= lobby == before && socketSends == sentBefore && !strstr(sent, "\"t\":\"cmd\"");
    ok &= !abrirPedido && !escolhendo && !fonteSolicitada && fonteVista == -1;
    if (temMotor) ok &= !strcmp(motor.stApp, "procurando");
    if (!ok) { fprintf(stderr, "FAIL isolation: %s\n", cases[i].name); failures++; }
  }
  assert(failures == 0);
  zerar();
  personalSpeed = 100;
}

static int erroFonte, pedFontes, saindo, pediuSair;
static int ehCanal(void) { return 0; }
void player_voltar_a_esperar(void) { erroFonte = 0; prepared = 0; }
static int juntosDiarioFeito;
static void legTempZerar(void) {}
static void directcache_encerrar(void) {}
static void perdiResetarSessao(void) {}
static void opcoesFecharAgora(void) {}
static int central_consumir_retorno_opcoes(void) { return 0; }
#ifdef NV_TPK
static void tbburn_sessao_nova(void) {}
static void queda_conferir(const char *motivo) { (void)motivo; }
#endif
static int manterPlay;
static double durTrocaSeg;
static int durTrocaNova;
// O resto que o fecharSessao extraido le: retomada, medicao e historico.
#include "playinicio.h"
#include "playhistorico.h"
static PlayInicio inicioPlay;
static int durTrocaFonte;
static double duracaoSeg;
static struct { int ativo, t, e; uint64_t identidade; char imdb[24], tipo[16]; } retomarTroca;
static struct { char imdb[24], tipo[16]; } itemFixo;
static int temFixo, semRetomada, retomarDialogo, retomarPerguntado, retomadaAplicada;
static int pontoRecusado, duracaoReal, epT, epE;
static uint64_t itemIdentidade;
#define PLR_AVISO_MAX_S 125.0
static int duracaoNaoEDoTitulo(void) { return 0; }
static int retomarMesmaObra(void) { return 0; }
static void pfSair(void) {}   // ponto pela legenda: desligado aqui
static void pfFechar(void) {}
#include "player_close.h"
static void platformBack(void) {
#include "player_back.h"
}

static void sourceRecoveryMatrix(void) {
  const struct { const char *name; int error, exits; } cases[] = {
    {"source error -> Sources -> replacement", 1, 0},
    {"Back past Sources exits session playback", 0, 1}
  };
  for (size_t i = 0; i < sizeof cases / sizeof cases[0]; i++) {
    zerar(); iniciarMotor(); fase = JF_DENTRO;
    snapshot(&motor, 1, 1, "pausado", now);
    abrirPedido = escolhendo = 0;
    playerOpen = prepared = playing = 1;
    erroFonte = cases[i].error;
    pedFontes = saindo = pediuSair = 0;
    platformBack();
#ifndef NV_ANDROID
    if (erroFonte) { pedFontes = 1; saindo = pediuSair = 0; }
#endif
    if (saindo) fecharSessao(0, 0);
    assert(saindo == cases[i].exits && pediuSair == cases[i].exits);
    assert(pedFontes == !cases[i].exits);
    prepared = 1; // A working replacement source is selected in Sources.
    if (juntos_no_player() == cases[i].exits) {
      fprintf(stderr, "FAIL recovery: %s\n", cases[i].name);
      assert(0);
    }
    assert(pPronto(NULL) == !cases[i].exits);
    position = 42;
    motor.p.buscar(motor.p.u, 77);
    motor.p.pausar(motor.p.u, 1);
    assert(position == (cases[i].exits ? 42 : 77));
    assert(playing == cases[i].exits);
    assert(juntos_ativo());
  }
  zerar();
}

static void teardownMatrix(void) {
  const struct { const char *name; int retain, sourceSwitch; } cases[] = {
    {"Back", 0, 0}, {"source-error Back", 0, 0},
    {"Dolby Vision exit", 0, 0}, {"EOF", 0, 0},
    {"title change", 0, 0}, {"app background", 0, 0},
    {"retained exit", 1, 0}, {"source switch/retry", 0, 1}
  };
  int failures = 0;
  for (size_t i = 0; i < sizeof cases / sizeof cases[0]; i++) {
    zerar(); iniciarMotor(); fase = JF_DENTRO;
    snapshot(&motor, 1, 1, "pausado", now);
    abrirPedido = escolhendo = 0;
    playerOpen = prepared = playing = 1;
    int retomarSala = cases[i].sourceSwitch && juntos_no_player();
    fecharSessao(cases[i].retain, cases[i].sourceSwitch);
    if (retomarSala) juntos_retomar_player(0);
    playerOpen = prepared = playing = 1; // Replacement or unrelated playback.
    position = 42;
    motor.p.buscar(motor.p.u, 77);
    motor.p.pausar(motor.p.u, 1);
    int owned = cases[i].sourceSwitch;
    int controlled = position == (owned ? 77 : 42) && playing == !owned;
    remoteTitle(2, "tt2", "Latest title");
    if (!juntos_ativo() || juntos_no_player() != owned || !controlled ||
        (!owned && (position != 42 || !playing)) || !!abrirPedido != owned) {
      fprintf(stderr, "FAIL teardown: %s\n", cases[i].name);
      failures++;
    }
  }
  assert(failures == 0);
  // Explicit room/Rejoin opening must restore pending guest source selection.
  zerar(); iniciarMotor(); fase = JF_DENTRO;
  snapshot(&motor, 1, 1, "pausado", now);
  escolhendo = 1;
  int chooseSource = juntos_escolhendo_fonte();
  fecharSessao(0, 0);
  assert(!juntos_escolhendo_fonte());
  juntos_retomar_player(chooseSource);
  assert(juntos_no_player() && juntos_escolhendo_fonte());
  zerar();
}

int main(void) {
  teardownMatrix();
  sourceRecoveryMatrix();
  isolationMatrix();
  iniciarMotor();
  fase = JF_DENTRO;
  snprintf(motor.eu, sizeof motor.eu, "guest1");
  remoteTitle(1, "tt1", "First film");
  abrirPedido = escolhendo = 0;
  int before = lobby;
  assert(!juntos_ao_voltar());
  playerOpen = prepared = playing = 0;
  remoteTitle(2, "tt2", "Second film");
  assert(juntos_ativo() && motor.temSala && motor.sala.n == 1);
  assert(!strcmp(tituloSala, "Second film"));
  assert(!abrirPedido && !escolhendo && lobby == before);
  remoteTitle(3, "tt3:2:4", "Latest episode");
  assert(!abrirPedido && !escolhendo && lobby == before);
  assert(!strcmp(tituloSala, "Latest episode"));

  // An unrelated channel is open while room membership remains retained.
  playerOpen = prepared = playing = 1;
  position = 42;
  syncRate = 1050;
  int pausesBefore = pauses, startsBefore = starts;
  remoteTitle(4, "tt3:2:4", "Latest episode");
  assert(position == 42);
  assert(playing && pauses == pausesBefore && starts == startsBefore);
  assert(!pPronto(NULL));
  // All playback mutations must be inert outside, including rate resets.
  motor.p.pausar(motor.p.u, 1);
  motor.p.pausar(motor.p.u, 0);
  motor.p.buscar(motor.p.u, 999);
  motor.p.velocidade(motor.p.u, 100);
  assert(position == 42 && playing && syncRate == 1050);
  assert(pauses == pausesBefore && starts == startsBefore);
  assert(!abrirPedido && !escolhendo && lobby == before);

  assert(juntos_reentrar());
  char imdb[24], title[160], poster[512]; int season, episode;
  assert(juntos_pediu_abrir(imdb, sizeof imdb, &season, &episode,
                          title, sizeof title, poster, sizeof poster));
  assert(!strcmp(imdb, "tt3") && season == 2 && episode == 4);
  assert(!strcmp(title, "Latest episode"));
  playerOpen = prepared = 1;
  position = 0;
  juntos_passo((Uint32)++now);
  assert(position == 321);
  assert(!playing && pauses > pausesBefore);
  motor.p.velocidade(motor.p.u, 100);
  assert(syncRate == 1000);
  remoteTitle(5, "tt3:2:5", "Next episode");
  assert(abrirPedido && lobby == before + 1);
  zerar();
  assert(!juntos_ativo());
  puts("PASS: Back retains snapshots without touching unrelated playback; Rejoin restores room playback controls and latest episode");
  return 0;
}
