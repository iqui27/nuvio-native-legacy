// Execute the actual manual-open helpers and network-health implementation.
#include "streams.h"
#include "redesaude.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
typedef unsigned Uint32;
static int fonteVODRetentou, vodRenovou, aguardandoFonte, preparoEspera;
static int fonteVODAutomatica, guardadaTocando;
static Uint32 fonteVODDesde, fonteManualDesde;
static int delivered;
static void novaGeracaoFonte(void) {}
static void limparFontePendente(void) {}
static void limparFonteVOD(void) {}
static void provaZerar(void) {}
static void bingeDaFonteAtual(void) {}
int stream_atual(void) { return -1; }
static int armarPoliticaFonteAberta(int indice, int manual, const char *url) {
  (void)indice; (void)manual; (void)url; return 0;
}
static void video_definir_dv(int value) { (void)value; }
static void video_definir_cabecalhos(const char *value) { (void)value; }
static void video_definir_mp4(int value) { (void)value; }
int stream_e_mp4(const Stream *s) { return s->mp4; }
Uint32 SDL_GetTicks(void) { return 1; }
static void player_definir_fonte(const char *url) {
  assert(!strcmp(url, "https://stream.example.invalid/video.mkv"));
  delivered++;
}
#include "manual.inc"
int main(int argc, char **argv) {
  Stream s = {0};
  strcpy(s.url, "https://stream.example.invalid/video.mkv");
  fonteVODAutomatica = 1; fonteVODDesde = 1;
  abrirFonteManualDireta(&s);
  assert(delivered == 1 && fonteManualDesde);
  assert(!fonteVODAutomatica && !fonteVODDesde);
  rede_saude_nota(0, "https://metadata.example.invalid/meta");
  assert(argc > 1);
  for (int i = 1; i < argc; i++) {
    assert(atoi(argv[i]) == 6);
    rede_saude_nota_desde(atoi(argv[i]), s.url, 1);
    abrirFonteManualDireta(&s);
    assert(delivered == i + 1 && !rede_saude_offline());
  }
  assert(!rede_saude_offline());
  rede_saude_nota(0, "https://subtitle.example.invalid/sub");
  assert(!rede_saude_offline());
  // Also advance the pure clock past the latch window without real sleeps.
  RedeSaude health = {0};
  for (unsigned t = 1; t < 20000; t += 1000) {
    rede_saude_passo(&health, 0, 11, t);
    assert(!health.offline);
  }
  rede_saude_passo(&health, 0, 22, 20001);
  assert(health.offline); // a real multi-host outage still counts
  puts("PASS: production manual handoff and distinct-host health guard");
}
