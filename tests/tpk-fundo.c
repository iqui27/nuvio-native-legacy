// LEAVING NUVIO DURING PLAYBACK AND COMING BACK (.tpk), exercised with no TV.
//
// (09/11) Plus: the host opens at the point itself (seek before Start, then
// pause) and answers EV_RETOMADA; the Samsung pause confirmation that "Keep
// the video ready on exit" needs; a retained session stopped in the
// background is dropped, not reopened; Samsung's Home taking the decoder is
// not "another app". (Holding the player on Home was tried and removed:
// Samsung's Home takes the decoder within a second, logs 10/11.)
//
// WHY THIS TEST EXISTS. On Home or TV sleep the host disposes the player
// (#412: never a live player in the background). Before this fix nothing told
// the core: the session kept saying "playing", every key went to a player that
// no longer existed and the picture came back black. Now the host reports the
// stop with the exact position (nv_tpk_video_suspenso) and the return
// (nv_tpk_video_voltou). This pins:
//   - the suspended session holds the exact point and sends nothing to the host;
//   - the return reopens the same URL, muted, with an exact seek to the point,
//     pauses, gives the sound back and restores the audio/subtitle choice;
//   - Play pressed during the reopen ends playing, not paused;
//   - a source that fails twice (or never shows a frame) gives up, so the
//     player screen can close instead of showing a black screen;
//   - live channels / trailers (no reconnection allowed) are not touched.
#include <stdio.h>
#include <string.h>
#include <math.h>
#include "video.h"
#include "tpk_ling_stub.h"
int video_tocar_retomada(const char *, double, double);
int video_retomada_inicial_estado(void);
#include <SDL2/SDL.h>
#include <stdlib.h>

int debrid_tb_link(int usenet, int item, int file, char *dst, unsigned n) {
  (void)usenet; (void)item; (void)file;
  if (n) dst[0] = 0;
  return 0;
}
const char *i18n(const char *s) { return s; }
const char *ling_nome(const char *c) { return c; }
const char *ling_do_player_tizen(const char *c) { return (c && !strcmp(c, "der")) ? "de" : c; }   // #1289, igual a linguas.c
int ling_casa(const char *c, const char *p) { (void)c; (void)p; return 0; }
const char *ling_audio(void) { return ""; }
const char *ling_audio2(void) { return ""; }
const char *ling_original(void) { return ""; }
int ling_tipo_legenda(const char *s, int f, int d) { (void)s; (void)f; (void)d; return 0; }
const char *ling_tipo_legenda_rotulo(int t) { (void)t; return ""; }
const char *ling_do_nome(const char *nome) { (void)nome; return NULL; }
int ling_letreiro(const char *nome, int forcado) { (void)nome; (void)forcado; return 0; }
void mkvass_aceitar_texto(int sim) { (void)sim; }
void mkvass_aceitar_imagem(int sim) { (void)sim; }

void nv_tpk_video_registrar(void (*)(const char *, const char *), void (*)(void), void (*)(int),
                            void (*)(int), void (*)(int), void (*)(int, int, int, int), int (*)(void));
void nv_tpk_video_registrar_faixas(void (*)(int, int));
void nv_tpk_video_registrar_geracao(void (*)(const char *, const char *, unsigned));
void nv_tpk_video_registrar_pos_lida(int (*)(void));
void nv_tpk_video_registrar_busca_geracao(void (*)(int, unsigned));
void nv_tpk_video_faixa(int tipo, int idx, const char *lingua);
void nv_tpk_video_faixas_fim(int selAudio, int selLeg);
void nv_tpk_video_evento(int tipo, int a, int b);
void nv_tpk_video_suspenso(int ms);
void nv_tpk_video_voltou(void);
int video_tpk_fundo(double alvoPlayer);
int video_tpk_retomada_evento(void);
int video_pausa_confirmada(void);
void video_tpk_tela_publicar(int tela);
void video_tpk_log_host(const char *linha);
void video_escolher_audio(int i);
void video_escolher_legenda(int i);
void video_bombear(void);

enum { EV_PRONTO = 1, EV_TOCANDO = 2, EV_PAUSADO = 3, EV_ERRO = 5, EV_BUSCOU = 11, EV_RETOMADA = 14, EV_INICIO = 15 };

// The fake host counts what reaches it.
int video_taxa_efetiva(void) { return 100; }   // video_modo.c (fora do teste)
static int nAbrir, nPausar, ultPausa = -1, nBuscar, nExata, ultExata = -1, nMudo, ultMudo = -1, ultAudio = -1, ultLeg = -1;
static char ultUrl[512], ultCab[2048];
static int fakePosMs;
static int tocandoDaSessaoAnterior, inicioSincrono;
static void hAbrir(const char *u, const char *c) {
  if (tocandoDaSessaoAnterior) {
    tocandoDaSessaoAnterior = 0;
    nv_tpk_video_evento(EV_TOCANDO, 0, 0);
  }
  if (inicioSincrono) {
    nv_tpk_video_evento(EV_PRONTO, 5400000, 0);
    if (inicioSincrono > 0) {
      fakePosMs = inicioSincrono;
      nv_tpk_video_evento(EV_INICIO, fakePosMs, 0);
    }
    nv_tpk_video_evento(EV_TOCANDO, 0, 0);
    inicioSincrono = 0;
  }
  nAbrir++;
  snprintf(ultUrl, sizeof ultUrl, "%s", u ? u : "");
  snprintf(ultCab, sizeof ultCab, "%s", c ? c : "");
}
static void hAbrirGer(const char *u, const char *c, unsigned ger) { (void)ger; hAbrir(u, c); }
static int posLidaMs, leituras;
static int hPosLida(void) { leituras++; return posLidaMs; }
static void hSem(void) {}
static void hPausar(int p) { nPausar++; ultPausa = p; }
static void hBuscar(int ms) { nBuscar++; (void)ms; }
static unsigned ultGer;
static void hBuscarGer(int ms, unsigned ger) { nBuscar++; (void)ms; ultGer = ger; }
static void hInt(int v) { (void)v; }
static void hJanela(int x, int y, int w, int h) { (void)x; (void)y; (void)w; (void)h; }
static int  hPos(void) { return fakePosMs; }
static void hEscolher(int tipo, int idx) {
  if (tipo == 0) ultAudio = idx;
  else if (tipo == 1) ultLeg = idx;
  else if (tipo == 4) { nExata++; ultExata = idx; }
  else if (tipo == 5) { nMudo++; ultMudo = idx; }
}
static void zerarHost(void) {
  nAbrir = nPausar = nBuscar = nExata = nMudo = 0;
  ultPausa = ultExata = ultMudo = ultAudio = ultLeg = -1;
  ultUrl[0] = ultCab[0] = 0;
}

static int falhas;
static void ok(const char *nome, int cond) {
  printf("%s %s\n", cond ? "ok  " : "FALHA", nome);
  if (!cond) falhas++;
}
static void bombearPor(int ms) { int t; for (t = 0; t < ms; t += 20) { video_bombear(); SDL_Delay(20); } }

// VOD em tela cheia com fonte entregue, sem janela do guia. O vídeo pode
// estar pronto para consultar a duração e ainda não ter recebido Start.
static int planoAberto(void) {
  int furar = video_pronto(), janAtiva = 0;
#include "furo.inc"
  return furar;
}

// A VOD title playing at `posMs`, 2 audio + 2 subtitle tracks, audio 1 and
// subtitle 0 chosen by the person.
static void tocarFilme(const char *url, int posMs) {
  video_definir_reconexao(1);
  video_tocar(url);
  nv_tpk_video_evento(6, 1920, 1080);
  nv_tpk_video_evento(EV_PRONTO, 5400000, 0);
  nv_tpk_video_faixa(0, 0, "en"); nv_tpk_video_faixa(0, 1, "sv");
  nv_tpk_video_faixa(1, 0, "sv"); nv_tpk_video_faixa(1, 1, "en");
  nv_tpk_video_faixas_fim(0, 1);
  nv_tpk_video_evento(EV_TOCANDO, 0, 0);
  fakePosMs = posMs;
#ifdef NV_TPK40
  // The first-frame gate needs the host clock to move after Start. Advance it
  // only in these first pumps; afterwards each scenario controls the clock.
  bombearPor(20); fakePosMs += 60;
  bombearPor(20); fakePosMs += 60;
  bombearPor(60);
#else
  bombearPor(100);
#endif
  video_escolher_audio(1);
  video_escolher_legenda(0);
  bombearPor(1300);   // the subtitle write waits out the settle window
}

// The new player of the reopen as the host now runs it: prepared, tracks,
// seek before Start, Start, pause at the point (if asked), EV_RETOMADA.
static void hostReabre(int pousouMs, int pausado) {
  nv_tpk_video_evento(6, 1920, 1080);
  nv_tpk_video_evento(EV_PRONTO, 5400000, 0);
  nv_tpk_video_faixa(0, 0, "en"); nv_tpk_video_faixa(0, 1, "sv");
  nv_tpk_video_faixa(1, 0, "sv"); nv_tpk_video_faixa(1, 1, "en");
  nv_tpk_video_faixas_fim(0, 1);
  nv_tpk_video_evento(EV_TOCANDO, 0, 0);
  fakePosMs = pousouMs >= 0 ? pousouMs : 40;
  if (pausado) nv_tpk_video_evento(EV_PAUSADO, 1, 0);
  nv_tpk_video_evento(EV_RETOMADA, pousouMs, pausado);
}
static void sairEVoltar(int hostMs, double alvoTela) {
  nv_tpk_video_suspenso(hostMs);
  video_tpk_fundo(alvoTela);
  nv_tpk_video_voltou();
  video_bombear();
  (void)video_tpk_retomada_evento();
}

int main(void) {
  nv_tpk_video_registrar(hAbrir, hSem, hPausar, hBuscar, hInt, hJanela, hPos);
  nv_tpk_video_registrar_faixas(hEscolher);
  video_tpk_tela_publicar(1);

  // --- 1. Home during playback (setting off: the host stops the player) -----
  tocarFilme("http://x/filme.mp4", 1234000);
  zerarHost();
  nv_tpk_video_suspenso(1234567);           // host: stopped at 1234.567 s
  ok("background: session suspended", video_tpk_fundo(-1.0) == 1);
  ok("background: position is the host's exact stop", fabs(video_pos() - 1234.567) < 0.0005);
  ok("background: not playing", !video_tocando());
  ok("background: duration kept", fabs(video_duracao() - 5400.0) < 0.01);
  video_pausar(0);
  nv_tpk_video_evento(EV_ERRO, -3, 0);      // late dispose report of the old player
  bombearPor(200);
  ok("suspended: nothing sent to the dead player", nPausar == 0 && nAbrir == 0 && nBuscar == 0 && nExata == 0);
  ok("suspended: a late host error does not fail the source", !video_falhou());

  // --- 2. back on screen: the host opens AT the point ----------------------
  nv_tpk_video_voltou();
  video_bombear();
  ok("return: player screen told it is reopening", video_tpk_retomada_evento() == 1);
  ok("return: same source reopened", nAbrir == 1 && strstr(ultUrl, "http://x/filme.mp4") != NULL);
  ok("return: the host gets the point and 'paused'", strstr(ultCab, "X-Nuvio-Resume: 1234567,1") != NULL);
  ok("return: bar stays at the exact point while reopening", fabs(video_pos() - 1234.567) < 0.0005);
  hostReabre(1234567, 1);
  fakePosMs = 1234567;
  bombearPor(3000);   // the subtitle write waits the settle window
  ok("host at the point: no second seek from here", nExata == 0 && nBuscar == 0);
  ok("host at the point: no pause sent (the host paused)", nPausar == 0);
  ok("host at the point: sound given back", nMudo == 1 && ultMudo == 0);
  ok("host at the point: still paused", !video_tocando());
  ok("host at the point: position is the exact point", fabs(video_pos() - 1234.567) < 0.0005);
  ok("host at the point: audio choice restored", ultAudio == 1);
  ok("host at the point: subtitle choice restored", ultLeg == 0);
  ok("host at the point: pause confirmed", video_pausa_confirmada());
  ok("return: already paused picture remains visible", planoAberto());
  ok("host at the point: no give-up", video_tpk_retomada_evento() == 0);
  video_parar();

  // --- 3. seek in flight when leaving: the target wins --------------------
  tocarFilme("http://x/voo.mp4", 600000);
  video_buscar(900.0);                       // not confirmed yet
  zerarHost();
  nv_tpk_video_suspenso(600200);
  video_tpk_fundo(-1.0);
  ok("seek in flight: suspended at the seek target", fabs(video_pos() - 900.0) < 0.0005);
  video_parar();

  // --- 4. scrub start wins; Play pressed during the reopen -----------------
  tocarFilme("http://x/scrub.mp4", 300000);
  zerarHost();
  sairEVoltar(300000, 250.5);
  ok("scrub: reopened at the player screen's target", strstr(ultCab, "X-Nuvio-Resume: 250500,1") != NULL);
  video_pausar(0);                          // Play on the paused controls
  hostReabre(250500, 1);
  bombearPor(200);
  ok("Play during reopen: sound back, Play sent", nMudo == 1 && ultMudo == 0 && ultPausa == 0 && nExata == 0);
  video_parar();

  // --- 5. the host could not seek before Start: exact seek from here --------
  tocarFilme("http://x/semseek.mp4", 700000);
  zerarHost();
  sairEVoltar(700000, -1.0);
  hostReabre(-1, 1);
  bombearPor(100);
  ok("host did not seek: exact seek sent from here", nExata == 1 && ultExata == 700000);
  ok("host did not seek: sound still off until it lands", nMudo == 0);
  nv_tpk_video_evento(EV_BUSCOU, 700000, 0);
  fakePosMs = 700000;
  nv_tpk_video_evento(EV_PAUSADO, 1, 0);
  bombearPor(200);
  ok("host did not seek: landed paused, sound back", nMudo == 1 && !video_tocando());
  video_parar();

  // --- 6. target moved while the host was opening --------------------------
  tocarFilme("http://x/moveu.mp4", 100000);
  zerarHost();
  sairEVoltar(100000, -1.0);
  video_buscar(400.0);                      // the person moved the bar meanwhile
  hostReabre(100000, 1);
  bombearPor(100);
  ok("target moved: exact seek to the new target", nExata == 1 && ultExata == 400000);
  video_parar();

  // --- 7. the source fails twice: give up so the screen closes -------------
  tocarFilme("http://x/morto.mp4", 100000);
  sairEVoltar(100000, -1.0);
  zerarHost();
  nv_tpk_video_evento(EV_ERRO, 0x1234, 0);
  bombearPor(100);
  ok("one error: one more try", nAbrir == 1 && video_tpk_retomada_evento() == 0);
  nv_tpk_video_evento(EV_ERRO, 0x1234, 0);
  bombearPor(100);
  ok("second error: gives up", video_tpk_retomada_evento() == 2);
  ok("given up: position kept for the save", fabs(video_pos() - 100.0) < 0.0005);
  ok("given up: not reported as a failed source", !video_falhou());
  video_parar();

  // --- 8. no frame at all: give up after the deadline ---------------------
  tocarFilme("http://x/mudo.mp4", 50000);
  sairEVoltar(50000, -1.0);
  bombearPor(1800);
  ok("no frame: gives up after the deadline", video_tpk_retomada_evento() == 2);
  video_parar();

  // --- 9. the host's report alone (no background cycle reached the app) -----
  tocarFilme("http://x/reserva.mp4", 70000);
  nv_tpk_video_suspenso(70000);
  bombearPor(700);
  ok("no cycle: suspended by the fallback after 0.5 s", fabs(video_pos() - 70.0) < 0.0005 && !video_tocando());
  video_parar();

  // --- 10. Samsung pause confirmation ("Keep the video ready on exit") -----
  tocarFilme("http://x/pausa.mp4", 80000);
  video_pausar(1);
  ok("pause: not confirmed before the host answers", !video_pausa_confirmada());
  nv_tpk_video_evento(EV_PAUSADO, 1, 0);
  ok("pause: confirmed by the host's read", video_pausa_confirmada());
  nv_tpk_video_evento(EV_PAUSADO, 0, 0);    // the TV interrupted the player
  ok("pause: an interruption is not a confirmation", !video_pausa_confirmada());
  nv_tpk_video_evento(EV_PAUSADO, 1, 0);
  video_buscar(90.0);
  ok("pause: a seek clears it until the host confirms again", !video_pausa_confirmada());
  nv_tpk_video_evento(EV_BUSCOU, 90000, 0);
  nv_tpk_video_evento(EV_PAUSADO, 1, 0);
  ok("pause: confirmed again after the seek", video_pausa_confirmada());
  video_pausar(0);
  ok("pause: Play clears it", !video_pausa_confirmada());

  // --- 11. a retained session (player screen closed) stopped on Home -------
  tocarFilme("http://x/retida.mp4", 60000);
  video_pausar(1); nv_tpk_video_evento(EV_PAUSADO, 1, 0);
  video_tpk_tela_publicar(0);               // player left with "Keep the video ready"
  nv_tpk_video_suspenso(60000);
  bombearPor(700);
  ok("retained stopped in the background: player.c told to drop it", video_tpk_retomada_evento() == 3);
  zerarHost();
  nv_tpk_video_voltou();
  bombearPor(100);
  ok("retained stopped in the background: nothing reopened", nAbrir == 0);
  video_parar();
  video_tpk_tela_publicar(1);

  // --- 14. live channel / trailer: not touched -------------------------------
  video_definir_reconexao(0);
  video_tocar("http://x/live.m3u8");
  nv_tpk_video_evento(EV_PRONTO, 0, 0);
  nv_tpk_video_evento(EV_TOCANDO, 0, 0);
  bombearPor(100);
  zerarHost();
  nv_tpk_video_suspenso(5000);
  ok("live: not suspended", video_tpk_fundo(-1.0) == 0);
  nv_tpk_video_voltou();
  bombearPor(100);
  ok("live: nothing reopened", nAbrir == 0 && video_tpk_retomada_evento() == 0);
  video_parar();

  // --- 15. a new title after a suspend starts clean ------------------------
  tocarFilme("http://x/a.mp4", 10000);
  nv_tpk_video_suspenso(10000);
  video_tpk_fundo(-1.0);
  video_parar();                             // person left the player
  tocarFilme("http://x/b.mp4", 20000);
  zerarHost();
  nv_tpk_video_voltou();
  bombearPor(100);
  ok("new title: an old return does not reopen anything", nAbrir == 0 && video_tocando());

  // --- 16. Samsung's Home takes the decoder while Nuvio leaves (log 11) -----
  // The interruption lands before "main window hidden"; it is not another app
  // and must not switch off the hold and the trailers until Nuvio restarts.
  video_tpk_log_host("[janela] principal visivel=True t=1.0s");
  tocarFilme("http://x/home.mp4", 30000);
  nv_tpk_video_suspenso(30000);             // host: leaving, stopped at 30 s
  video_tpk_log_host("interrompido: ResourceConflict");
  ok("Home takes the decoder: not counted as another app", !video_conflito_recurso());
  video_tpk_fundo(-1.0);
  nv_tpk_video_voltou();
  bombearPor(100);
  video_parar();
  tocarFilme("http://x/outro.mp4", 30000);
  video_tpk_log_host("interrompido: ResourceConflict");   // on screen: a real takeover
  ok("another app takes the video on screen: still counted", video_conflito_recurso());
  video_parar();

  // --- 17. 2.1 host with seek generations: the exact seek of the return ----
  // goes out as hEscolher(4) and its ack carries no generation (b == 0). It
  // must still confirm, or the return waits RET_BUSCA_MS for nothing.
  nv_tpk_video_registrar_busca_geracao(hBuscarGer);
  tocarFilme("http://x/geracao.mp4", 700000);
  zerarHost();
  sairEVoltar(700000, -1.0);
  hostReabre(-1, 1);
  bombearPor(100);
  ok("generations: exact seek sent from here", nExata == 1 && ultExata == 700000);
  nv_tpk_video_evento(EV_BUSCOU, 700000, 0);
  fakePosMs = 700000;
  nv_tpk_video_evento(EV_PAUSADO, 1, 0);
  bombearPor(200);   // well under RET_BUSCA_MS: only a confirmed ack lands it
  ok("generations: the ack without generation confirms it (landed paused, sound back)",
     nMudo == 1 && !video_tocando() && !video_busca_em_voo());
  // A later seek of the person goes with a generation; an old b == 0 ack at
  // the same point no longer confirms it, only its own ack does.
  video_buscar(800.0);
  ok("generations: the person's seek carries a generation", ultGer != 0 && video_busca_em_voo());
  nv_tpk_video_evento(EV_BUSCOU, 800000, 0);
  ok("generations: an ack without generation does not confirm it", video_busca_em_voo());
  nv_tpk_video_evento(EV_BUSCOU, 800000, (int)ultGer);
  ok("generations: its own ack confirms it", !video_busca_em_voo());
  video_parar();

  // ---- OPEN AT THE SAVED POINT (owner 18/11) -------------------------------
  // Continue watching: the point goes with the first open; the host seeks in
  // Ready (before Start) and answers EV_INICIO; player.c seeks only if not.
  zerarHost();
  video_definir_reconexao(1);
  video_tocar_retomada("http://x/serie.mkv", 600.0, 0.0);
  ok("saved point: goes with the first open", nAbrir == 1 && strstr(ultCab, "X-Nuvio-Start: 600000") != NULL);
  ok("saved point: not the background reopen's header", strstr(ultCab, "X-Nuvio-Resume") == NULL);
  ok("saved point: waiting for the host", video_retomada_inicial_estado() == 0);
  ok("saved point: no plane until Ready", !planoAberto());
  nv_tpk_video_evento(EV_PRONTO, 5400000, 0);
  video_bombear();
  ok("saved point: the bar shows the point while the host seeks", fabs(video_pos() - 600.0) < 0.001);
  ok("saved point: still waiting while the host seeks in Ready", video_retomada_inicial_estado() == 0);
  ok("legacy: the 600 s target in Ready does not expose the plane", !planoAberto());
  nv_tpk_video_evento(EV_INICIO, 600000, 0);
  fakePosMs = 600000;
  video_bombear();
  ok("legacy: the seek ack is still before Start", video_retomada_inicial_estado() == 1 && !planoAberto());
  nv_tpk_video_evento(EV_TOCANDO, 0, 0);
  ok("legacy: no additional wait after Start", planoAberto());
  video_bombear();
  ok("saved point: applied by the host", video_retomada_inicial_estado() == 1);
  ok("saved point: no seek from here", nBuscar == 0 && nExata == 0);
  ok("saved point: the clock is the host's again", fabs(video_pos() - 600.0) < 0.5);
  ok("legacy host: positive playback sample remains sufficient", video_tpk_avancou());
  // The host could not seek: the app seeks after ready (player.c).
  zerarHost();
  video_tocar_retomada("http://x/serie2.mkv", 300.0, 0.0);
  fakePosMs = 0;
  nv_tpk_video_evento(EV_PRONTO, 5400000, 0);
  nv_tpk_video_evento(EV_INICIO, -1, 0);
  video_bombear();
  ok("saved point refused by the host: the app seeks after ready", video_retomada_inicial_estado() == -1);
  ok("refusal: no previous picture inherited", !planoAberto());
  nv_tpk_video_evento(EV_TOCANDO, 0, 0);
  ok("refusal: Start alone does not qualify as a picture", !planoAberto());
  fakePosMs = 250;
  ok("refusal: same threshold after Start", planoAberto());
  // Playing with no answer (a host without the header): the app seeks.
  zerarHost();
  video_tocar_retomada("http://x/serie3.mkv", 300.0, 0.0);
  nv_tpk_video_evento(EV_PRONTO, 5400000, 0);
  nv_tpk_video_evento(EV_TOCANDO, 0, 0);
  video_bombear();
  ok("no answer before playing: the app seeks after ready", video_retomada_inicial_estado() == -1);
  ok("legacy without acknowledgement can still open after Start", planoAberto());
  // Older callback may complete the open itself without an EV_INICIO.
  inicioSincrono = -1;
  video_tocar_retomada("http://x/legado.mp4", 300.0, 0.0);
  video_bombear();
  ok("legacy: Ready and Start inside open still release the plane",
     video_retomada_inicial_estado() == -1 && planoAberto());
  // Legacy host, no generation-aware open.
  zerarHost();
  video_definir_reconexao(1);
  video_tocar_retomada("http://x/serie4.mkv", 0.0, 40.0);
  ok("legacy host: no percent with the open, the app seeks",
     nAbrir == 1 && strstr(ultCab, "X-Nuvio-Start") == NULL && video_retomada_inicial_estado() == -1);
  nv_tpk_video_registrar_geracao(hAbrirGer);
  nv_tpk_video_registrar_pos_lida(hPosLida);
  zerarHost();
  video_definir_reconexao(1);
  video_tocar_retomada("http://x/serie4.mkv", 0.0, 40.0);
  ok("VOD: percentage and minimum travel with the open", nAbrir == 1 &&
     strstr(ultCab, "X-Nuvio-Start: pct=4000,120000") && video_retomada_inicial_estado() == 0);
  posLidaMs = -1;
  nv_tpk_video_evento(EV_PRONTO, 5400000, 0);
  video_bombear();
  ok("duration in Ready sets the progress bar without claiming playback",
     fabs(video_pos() - 2160.0) < 0.001 && leituras == 0 && !video_tpk_avancou() &&
     video_pos_amostra(NULL) == 0.0);
  ok("percentage: a target of 2160 s in Ready is still covered", !planoAberto());
  nv_tpk_video_evento(EV_INICIO, 2160000, 0);
  fakePosMs = 2160000;
  video_bombear();
  ok("percentage: the host wrote the target before Start", !planoAberto() && video_pos() == 2160.0);
  video_pausar(1);
  ok("paused in Ready (P8 or Juntos): no forced Start", !video_tocando() && !planoAberto() && ultPausa == 1);
  video_pausar(0);
  nv_tpk_video_evento(EV_TOCANDO, 0, 0);
  video_pausar(1);
  nv_tpk_video_evento(EV_PAUSADO, 1, 0);
  ok("immediate pause between draws: picture is not blocked", planoAberto() && video_pausa_confirmada());
  video_pausar(0);
  nv_tpk_video_evento(EV_TOCANDO, 0, 0);
  video_bombear();
  ok("percentage applied before Start without another seek",
     video_retomada_inicial_estado() == 1 && nBuscar == 0 && nExata == 0);
  ok("Start and seek acknowledgement provide no clock evidence", !video_tpk_avancou());
  posLidaMs = 2160000;
  leituras = 0;
  video_bombear(); video_bombear(); video_bombear();
  ok("static resume position cannot finish clock measurement", !video_tpk_avancou() && leituras == 3);
  posLidaMs += 10000;
  video_bombear();
  ok("position jump starts a new clock baseline", !video_tpk_avancou() && leituras == 4);
  posLidaMs += 120;
  video_bombear(); video_bombear();
  ok("measuring stops after real advancement", video_tpk_avancou() && leituras == 5);
  zerarHost();
  video_definir_reconexao(1);
  video_tocar_retomada("http://x/serie4.mkv", 0.0, 40.0);
  nv_tpk_video_evento(EV_PRONTO, 5400000, 0);
  nv_tpk_video_evento(EV_TOCANDO, 0, 0);
  video_bombear();
  ok("host ignores percent: app seeks and clock measurement restarts",
     video_retomada_inicial_estado() == -1 && !video_tpk_avancou() && leituras == 6);
  zerarHost();
  video_definir_reconexao(1);
  tocandoDaSessaoAnterior = 1;
  video_tocar_retomada("http://x/troca.mp4", 0.0, 40.0);
  nv_tpk_video_evento(EV_PRONTO, 5400000, 0);
  video_bombear();
  ok("old Start during host swap cannot reveal the next title", !planoAberto());
  ok("old Start does not trigger the fallback seek", !video_tocando() && video_retomada_inicial_estado() == 0);
  zerarHost();
  video_definir_reconexao(1);
  inicioSincrono = 432250;
  video_tocar_retomada("http://x/rapido.mp4", 432.25, 0.0);
  video_bombear();
  ok("Ready, acknowledgement and Start inside open release the new generation",
     video_retomada_inicial_estado() == 1 && planoAberto() && video_pos() == 432.25);
  zerarHost();
  video_definir_reconexao(1);
  video_tocar_retomada("http://x/serie4.mkv", 123.5, 40.0);
  ok("seconds take precedence over percent", strstr(ultCab, "X-Nuvio-Start: 123500") != NULL);
  zerarHost();
  video_definir_reconexao(0);
  video_tocar_retomada("http://x/live.m3u8", 0.0, 40.0);
  ok("live streams do not seek by percentage", strstr(ultCab, "X-Nuvio-Start") == NULL);
  nv_tpk_video_evento(EV_PRONTO, 0, 0);
  nv_tpk_video_evento(EV_TOCANDO, 0, 0);
  fakePosMs = 250;
  ok("live: previous cancelled resume does not block the plane", planoAberto());
  nv_tpk_video_registrar_pos_lida(NULL);
  nv_tpk_video_registrar_geracao(NULL);
  // A plain open (trailer, video_tocar alone): nothing.
  zerarHost();
  video_tocar("http://x/outro.mkv");
  ok("plain open: no point", nAbrir == 1 && strstr(ultCab, "X-Nuvio-Start") == NULL && video_retomada_inicial_estado() == -1);
  // The next open after a pointed one does not inherit it.
  zerarHost();
  video_tocar_retomada("http://x/serie5.mkv", 120.0, 0.0);
  nv_tpk_video_evento(EV_PRONTO, 5400000, 0);
  nv_tpk_video_evento(EV_INICIO, 120000, 0);
  nv_tpk_video_evento(EV_TOCANDO, 0, 0);
  video_bombear();
  zerarHost();
  video_tocar("http://x/serie6.mkv");
  ok("a later plain open: no point", strstr(ultCab, "X-Nuvio-Start") == NULL);

  printf("tpk-fundo: %s\n", falhas ? "FALHOU" : "ok");
  return falhas ? 1 : 0;
}
