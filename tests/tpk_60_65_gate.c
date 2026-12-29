// Tizen 6.0/6.5 runtime gate vs 7.0+ and dedicated NV_TPK40 (firstframe + seek/audio).
//
// Proves in real src/video_tpk.c compilation modes:
//   1. Shared libnuvio.so (-DNV_TPK, without -DNV_TPK40):
//      - Tizen 6.0 and 6.5 activate the advancement-based first-frame gate:
//        resume open at 2730 s holds pre-first-frame seek and deferred audio
//        (newest audio supersedes pending), releases held seek on advancement
//        (>= 0.10 s), holds deferred audio until seek ack, gates reconnect seeks
//        on a decoded frame, and unlocks on paused background return.
//      - Tizen 7.0 (including shared NuvioTpk65), 8.0 and unknown (NULL) leave
//        the gate inactive (upstream 7+ behavior unchanged).
//   2. Dedicated NV_TPK40 (-DNV_TPK -DNV_TPK40):
//      - Keeps the gate unconditionally active regardless of version string.
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <SDL2/SDL.h>
#include "video.h"
#include "tpk_ling_stub.h"
#include "audioescolha.h"
#include "dts/dts_hls_tpk.h"

int video_taxa_efetiva(void) { return 100; }
const char *i18n(const char *s) { return s; }
const char *ling_nome(const char *c) { return c; }
const char *ling_do_player_tizen(const char *c) { return (c && !strcmp(c, "der")) ? "de" : c; }   // #1289, igual a linguas.c
int ling_casa(const char *c, const char *p) { return c && p && !strcmp(c, p); }
const char *ling_audio(void) { return ""; }
const char *ling_audio2(void) { return ""; }
const char *ling_original(void) { return ""; }
int ling_tipo_legenda(const char *s, int f, int d) { (void)s; (void)f; (void)d; return 0; }
const char *ling_tipo_legenda_rotulo(int t) { (void)t; return ""; }
const char *ling_do_nome(const char *nome) { (void)nome; return NULL; }
int ling_letreiro(const char *nome, int forcado) { (void)nome; (void)forcado; return 0; }
void mkvass_aceitar_texto(int sim) { (void)sim; }
void mkvass_aceitar_imagem(int sim) { (void)sim; }
void farolprod_erro(int prod, const char *msg, int cod, int e) { (void)prod; (void)msg; (void)cod; (void)e; }
void farolerro_marcar(const char *f, const char *c) { (void)f; (void)c; }

void nv_tpk_video_registrar(void (*)(const char *, const char *), void (*)(void), void (*)(int),
                            void (*)(int), void (*)(int), void (*)(int, int, int, int), int (*)(void));
void nv_tpk_video_registrar_busca_geracao(void (*)(int, unsigned));
void nv_tpk_video_registrar_faixas(void (*)(int, int));
void nv_tpk_video_faixa(int tipo, int idx, const char *lingua);
void nv_tpk_video_faixas_fim(int selAudio, int selLeg);
void nv_tpk_video_evento(int tipo, int a, int b);
void nv_tpk_video_suspenso(int ms);
void nv_tpk_video_voltou(void);
int video_tpk_fundo(double alvoPlayer);
void dts_tpk_stub_ligar(int on);
void dts_tpk_stub_estado(int estado);
void dts_tpk_stub_reset(void);
int dts_tpk_stub_aberturas(void);
double dts_tpk_stub_inicio(void);

enum { EV_PRONTO = 1, EV_TOCANDO = 2, EV_PAUSADO = 3, EV_ERRO = 5, EV_BUSCOU = 11, EV_RETOMADA = 14 };

static int nAbrir, nBuscas, ultBuscaMs = -1, nAudios, ultAudioIdx = -1;
static unsigned ultBuscaGer;
static int fakePosMs;

static void hAbrir(const char *u, const char *c) { (void)u; (void)c; nAbrir++; }
static void hSem(void) {}
static void hPausar(int p) { (void)p; }
static void hBuscar(int ms) { nBuscas++; ultBuscaMs = ms; }
static void hBuscarGer(int ms, unsigned ger) { nBuscas++; ultBuscaMs = ms; ultBuscaGer = ger; }
static void hInt(int v) { (void)v; }
static void hJanela(int x, int y, int w, int h) { (void)x; (void)y; (void)w; (void)h; }
static int hPos(void) { return fakePosMs; }
static void hEscolher(int tipo, int idx) {
  if (tipo == 0) { nAudios++; ultAudioIdx = idx; }
}

static void resetHost(void) {
  nAbrir = nBuscas = nAudios = 0;
  ultBuscaMs = ultAudioIdx = -1;
  ultBuscaGer = 0;
  fakePosMs = 0;
}

static int falhas;
static void ok(int cond, const char *what) {
  printf("  %-64s %s\n", what, cond ? "ok" : "FAIL");
  if (!cond) falhas++;
}

static void openResumeSource(const char *url, int resumeMs) {
  video_definir_reconexao(1);
  video_definir_mp4(1);
  video_tocar(url);
  nv_tpk_video_evento(EV_PRONTO, 5400000, 0);
  nv_tpk_video_faixa(0, 0, "en");
  nv_tpk_video_faixa(0, 1, "pt");
  nv_tpk_video_faixas_fim(0, -1);
  fakePosMs = resumeMs;
  nv_tpk_video_evento(EV_TOCANDO, 0, 0);
}

static void assertGateActive(const char *verLabel) {
  printf("== expect ACTIVE first-frame gate (%s)\n", verLabel);
  resetHost();
  video_tpk_tizen_definir(verLabel);
  openResumeSource("http://x/resume-active.mp4", 2730000);

  video_escolher_audio(1);
  video_buscar(2800.0);
  video_escolher_audio(0);   // newest deferred audio supersedes track 1
  video_bombear();

  ok(video_busca_em_voo() == 1, "resume 2730s: held seek stays in flight");
  ok(nBuscas == 0, "resume 2730s: host receives no seek before advancement");
  ok(nAudios == 0, "resume 2730s: deferred audio held on EV_TOCANDO alone");

  fakePosMs = 2730050;   // +0.05 s (< 0.10 s delta)
  video_bombear();
  ok(nBuscas == 0 && nAudios == 0, "0.05 s advance: gate stays closed");

  fakePosMs = 2730150;   // +0.15 s (>= 0.10 s delta)
  video_bombear();
  ok(nBuscas == 1 && ultBuscaMs == 2800000, "0.15 s advance: gate opens and dispatches held seek");
  ok(nAudios == 0, "while held seek is in flight: audio waits for seek ack");

  nv_tpk_video_evento(EV_BUSCOU, 2800000, (int)ultBuscaGer);
  fakePosMs = 2800000;
  video_bombear();
  ok(nAudios == 1 && ultAudioIdx == 0, "after seek ack: newest audio choice dispatches");

  // Reconnect seek gate: after network error reopen, reconBuscarMs waits for decoded frame.
  nv_tpk_video_evento(5, (int)0xFE6C0026u, 0);
  {
    Uint32 t0 = SDL_GetTicks();
    while (nAbrir < 2 && SDL_GetTicks() - t0 < 8000u) {
      video_bombear();
      SDL_Delay(5);
    }
  }
  ok(nAbrir == 2, "network drop reopens source");
  fakePosMs = 2800000;
  nv_tpk_video_evento(EV_PRONTO, 5400000, 0);
  nv_tpk_video_evento(EV_TOCANDO, 0, 0);
  video_bombear();
  ok(nBuscas == 1, "reconnect seek held until first frame on new player");
  fakePosMs = 2800200;
  video_bombear();
  ok(nBuscas == 2 && ultBuscaMs == 2800000, "reconnect seek dispatches once frame clock advances");
  nv_tpk_video_evento(EV_BUSCOU, 2800000, (int)ultBuscaGer);
  video_bombear();

  // Paused background return unlocks firstFrame so paused seek dispatches cleanly.
  int buscasAntesFundo = nBuscas;
  nv_tpk_video_suspenso(500000);
  video_tpk_fundo(-1.0);
  nv_tpk_video_voltou();
  video_bombear();
  ok(nAbrir == 3, "foreground return reopens source");
  nv_tpk_video_evento(EV_PRONTO, 5400000, 0);
  nv_tpk_video_faixa(0, 0, "en");
  nv_tpk_video_faixas_fim(0, -1);
  fakePosMs = 500000;
  nv_tpk_video_evento(EV_TOCANDO, 0, 0);
  nv_tpk_video_evento(EV_PAUSADO, 1, 0);
  nv_tpk_video_evento(EV_RETOMADA, 500000, 1);
  for (int i = 0; i < 4; i++) { video_bombear(); SDL_Delay(5); }
  video_buscar(600.0);
  video_bombear();
  ok(nBuscas == buscasAntesFundo + 1 && ultBuscaMs == 600000,
     "paused background return unlocks gate for immediate seek");

  video_parar();
}

#ifndef NV_TPK40
static void assertConversionUsesHeldSeek(void) {
  printf("== conversion takes the held pre-first-frame seek target (6.0)\n");
  resetHost();
  dts_tpk_stub_reset();
  dts_tpk_stub_ligar(1);
  dts_tpk_stub_estado(DTSTPK_PRONTO);
  video_tpk_tizen_definir("6.0");
  video_definir_reconexao(1);
  video_definir_mp4(1);
  video_tocar("http://x/resume-convert.mp4");
  nv_tpk_video_evento(EV_PRONTO, 5400000, 0);
  nv_tpk_video_faixas_fim(-1, -1);
  fakePosMs = 2730000;
  nv_tpk_video_evento(EV_TOCANDO, 0, 0);

  video_buscar(2800.0);
  video_bombear();
  ok(nBuscas == 0, "conversion setup: user seek is still held before the first frame");

  nv_tpk_video_evento(EV_ERRO, (int)0xFE6C002Eu, 0);
  video_bombear();   // error handling opens the audio-rescue window
  video_bombear();   // the ready converter takes over
  ok(dts_tpk_stub_aberturas() == 1, "conversion opened once for the unsupported audio");
  ok(fabs(dts_tpk_stub_inicio() - 2800.0) < 0.001,
     "conversion starts at the held 2800s target, not the pre-seek 2730s clock");

  video_parar();
  dts_tpk_stub_ligar(0);
  dts_tpk_stub_reset();
}

static void assertGateInactive(const char *verLabel) {
  printf("== expect INACTIVE first-frame gate (%s)\n", verLabel ? verLabel : "NULL");
  resetHost();
  video_tpk_tizen_definir(verLabel);
  openResumeSource("http://x/resume-inactive.mp4", 2730000);

  video_escolher_audio(1);
  video_bombear();
  ok(nAudios == 1 && ultAudioIdx == 1, "audio leaves immediately on first tick without advancement");

  video_buscar(2800.0);
  ok(nBuscas == 1 && ultBuscaMs == 2800000, "seek reaches host directly without first-frame hold");
  nv_tpk_video_evento(EV_BUSCOU, 2800000, (int)ultBuscaGer);
  video_parar();
}
#endif

int main(void) {
  SDL_Init(0);
  nv_tpk_video_registrar(hAbrir, hSem, hPausar, hBuscar, hInt, hJanela, hPos);
  nv_tpk_video_registrar_busca_geracao(hBuscarGer);
  nv_tpk_video_registrar_faixas(hEscolher);

#ifdef NV_TPK40
  printf("--- build mode: NV_TPK40 (dedicated Tizen 4/5) ---\n");
  assertGateActive(NULL);
  assertGateActive("7.0");
#else
  printf("--- build mode: shared NV_TPK (no NV_TPK40) ---\n");
  assertGateActive("6.0");
  assertGateActive("6.5");
  assertConversionUsesHeldSeek();
  assertGateInactive("7.0");
  assertGateInactive("8.0");
  assertGateInactive(NULL);
#endif

  printf("tpk_60_65_gate: %s\n", falhas ? "FAIL" : "ok");
  return falhas != 0;
}
