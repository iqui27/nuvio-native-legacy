// Back (doa_fechar) against the donor failing to open (doador_tpk.c, PR #1072
// P1): the close interrupted s->fo[1].eng while the preparation's "donor not
// offered" branch destroyed it (ASan: a 4-byte write in dts_engine_interrupt
// from doa_fechar after the free). The real doador_tpk.c over a fake reader:
// the file opens through libavformat from a local fixture, the donor never
// opens, and the fake times both sides so the race happens on every round.
//   mode 1 (exact): Back while the donor's open is pending; the donor fails
//          as soon as the close reaches the file's reader, and the close's
//          interrupt of the donor's reader is held open for JANELA_US.
//   mode 2 (jitter): Back after a random delay, the donor fails after another.
//   mode 3 (publish): Back while the donor's reader is being created, before
//          prepFonte publishes it.
// Without a sanitizer a freed reader stays in quarantine and a late use is
// counted; under ASan/TSan it is freed for real and the sanitizer reports it.
#include "../src/dts/doador_tpk.h"
#include "../src/dts/dts_engine.h"
#include "../src/dts/dts_remux.h"
#include "../src/dts/tbaudio_tpk.h"
#include <libavformat/avformat.h>
#include <stdatomic.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

#ifndef __has_feature
#define __has_feature(x) 0
#endif
#if defined(__SANITIZE_ADDRESS__) || defined(__SANITIZE_THREAD__) || __has_feature(address_sanitizer) || __has_feature(thread_sanitizer)
#define LIBERA_DE_FATO 1
#else
#define LIBERA_DE_FATO 0
#endif

#define JANELA_US 3000
#define ESPERA_MS 5000

struct DtsEngine {
  int interrupt;
  int doador;
  atomic_int cancelado, morto;
  AVFormatContext *fmt;
  struct DtsEngine *quarentena;
};

static atomic_int vivos, criados, fechando, doadorAbrindo, doadorCriando, usosAposLiberar, modo;
static atomic_int atrasoDoadorUs;
static DtsEngine *_Atomic quarentena;

static double agora(void) {
  struct timespec t;
  clock_gettime(CLOCK_MONOTONIC, &t);
  return t.tv_sec * 1000.0 + t.tv_nsec / 1e6;
}
static int esperar(atomic_int *v, int alvo) {
  double t0 = agora();
  while (atomic_load(v) != alvo) {
    if (agora() - t0 > ESPERA_MS) return 0;
    usleep(50);
  }
  return 1;
}

DtsEngine *dts_engine_create(void) {
  DtsEngine *e = calloc(1, sizeof *e);
  if (!e) return NULL;
  e->doador = atomic_fetch_add(&criados, 1) == 1;
  atomic_fetch_add(&vivos, 1);
  if (e->doador && atomic_load(&modo) == 3) {
    atomic_store(&doadorCriando, 1);
    esperar(&fechando, 1);
  }
  return e;
}
void dts_engine_destroy(DtsEngine *e) {
  if (!e) return;
  if (e->fmt) avformat_close_input(&e->fmt);
  atomic_fetch_sub(&vivos, 1);
#if LIBERA_DE_FATO
  free(e);
#else
  atomic_store(&e->morto, 1);
  e->quarentena = atomic_load(&quarentena);
  while (!atomic_compare_exchange_weak(&quarentena, &e->quarentena, e)) {}
#endif
}
void dts_engine_cancel(DtsEngine *e) { if (e) atomic_store(&e->cancelado, 1); }
// The real one stores e->interrupt, then takes e->range_lock: a reader freed
// between doa_fechar's read of fo[k].eng and here is written after its free.
void dts_engine_interrupt(DtsEngine *e, int on) {
  if (!e) return;
  if (on && !e->doador) atomic_store(&fechando, 1);
  if (on && e->doador) usleep(atomic_load(&modo) == 2 ? JANELA_US / 10 : JANELA_US);
#if !LIBERA_DE_FATO
  if (atomic_load(&e->morto)) atomic_fetch_add(&usosAposLiberar, 1);
#endif
  e->interrupt = on;
}
int dts_engine_open_demux(DtsEngine *e, const char *url, const char *headers) {
  (void)headers;
  if (e->doador) {
    atomic_store(&doadorAbrindo, 1);
    if (atomic_load(&modo) == 2) usleep((useconds_t)atomic_load(&atrasoDoadorUs));
    else esperar(&fechando, 1);
    return -1;
  }
  if (avformat_open_input(&e->fmt, url, NULL, NULL) < 0) return -1;
  if (avformat_find_stream_info(e->fmt, NULL) < 0) { avformat_close_input(&e->fmt); return -1; }
  return 0;
}
void *dts_engine_avformat(DtsEngine *e) { return e ? e->fmt : NULL; }
const char *dts_engine_error(DtsEngine *e) { (void)e; return "test reader: the donor does not open"; }
int64_t dts_engine_size(DtsEngine *e) { (void)e; return -1; }
void dts_engine_release(DtsEngine *e) { (void)e; }
void dts_engine_final_host(DtsEngine *e, char *host, int n) { (void)e; if (host && n > 0) host[0] = 0; }
void dts_engine_rings(DtsEngineRings *out, int reset_peak) { (void)reset_peak; if (out) memset(out, 0, sizeof *out); }
void dts_remux_set_tap(DtsRemuxTap fn, void *op, int stream) { (void)fn; (void)op; (void)stream; }
void dts_remux_set_tap2(DtsRemuxTap fn, void *op, int stream, int stream2) { (void)fn; (void)op; (void)stream; (void)stream2; }
int tba_linha(double *inicio, double *dur, long *banda, char *res, size_t nres) {
  (void)inicio; (void)dur; (void)banda; (void)res; (void)nres; return -1;
}

static void esvaziarQuarentena(void) {
  DtsEngine *e = atomic_exchange(&quarentena, NULL);
  while (e) { DtsEngine *p = e->quarentena; free(e); e = p; }
}

static int rodada(const char *arquivo, int m, unsigned *sem) {
  DoaAbrir o;
  char url[256];
  atomic_store(&modo, m);
  atomic_store(&criados, 0); atomic_store(&fechando, 0);
  atomic_store(&doadorAbrindo, 0); atomic_store(&doadorCriando, 0);
  atomic_store(&atrasoDoadorUs, (int)(rand_r(sem) % 2000));
  memset(&o, 0, sizeof o);
  o.video = "http://127.0.0.1:9/m.m3u8";
  o.orig = arquivo; o.cab = "";
  o.doador = "teste://doador-ausente"; o.doador_cab = ""; o.doador_nome = "Test donor";
  o.doador_padrao = 1; o.doador_lingua = "pol";
  if (!doa_abrir(&o, url, sizeof url)) { printf("FAIL mode %d: doa_abrir\n", m); return 0; }
  if (m == 1 && !esperar(&doadorAbrindo, 1)) { printf("FAIL mode 1: the donor never started opening\n"); return 0; }
  if (m == 2) usleep(rand_r(sem) % 3000);
  if (m == 3 && !esperar(&doadorCriando, 1)) { printf("FAIL mode 3: the donor's reader was never created\n"); return 0; }
  doa_fechar();
  if (!esperar(&vivos, 0)) { printf("FAIL mode %d: %d reader(s) still alive %d ms after Back\n", m, atomic_load(&vivos), ESPERA_MS); return 0; }
  esvaziarQuarentena();
  return 1;
}

int main(int argc, char **argv) {
  int voltas = argc > 2 ? atoi(argv[2]) : 150, m, i, ok = 1;
  unsigned sem = 1072;
  if (argc < 2) { fprintf(stderr, "usage: %s fixture.mkv [rounds per mode]\n", argv[0]); return 2; }
  av_log_set_level(AV_LOG_ERROR);
  for (m = 1; m <= 3 && ok; m++) {
    double t0 = agora();
    for (i = 0; i < voltas && ok; i++) ok = rodada(argv[1], m, &sem);
    if (ok && atomic_load(&usosAposLiberar)) {
      printf("FAIL mode %d: doa_fechar used a donor reader after its free (%d time(s))\n", m, atomic_load(&usosAposLiberar));
      ok = 0;
    }
    if (ok) printf("ok   mode %d: %d rounds of Back against \"donor not offered\", no reader used after its free, none left alive (%.0f ms)\n",
                   m, voltas, agora() - t0);
  }
  fflush(stdout);
  return ok ? 0 : 1;
}
