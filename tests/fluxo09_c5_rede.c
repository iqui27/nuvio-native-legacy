#include "farolanel.h"
#include "senserede.h"
#ifndef F09_SEM_STREAMFIT
#include "streamfit.h"
#include <sys/time.h>
#endif
#include <assert.h>
#include <stdio.h>

static uint32_t mono;
static uint32_t relogioFarol(void) { return mono; }

#ifndef F09_SEM_STREAMFIT
static uint64_t parede;
int __wrap_gettimeofday(struct timeval *tv, void *tz) {
  (void)tz;
  tv->tv_sec = parede / 1000;
  tv->tv_usec = (parede % 1000) * 1000;
  return 0;
}

static void avanca(uint32_t ms) {
  mono += ms;
  parede += ms;
}

static void velocidade(void) {
  SenseRede r;
  const int lenta[] = {0, 0, 7500, 12000, 25000, 0, 0, 7500, 12000, 25000};
  const int rapida[] = {12000, 12000, 12000, 12000, 12000, 12000, 12000, 12000, 12000, 12000};
  const int zero[] = {0, 0, 0, 0, 0, 0, 0, 0, 0, 0};  // passiva pede 10
  const char *host = "https://midia.invalid/filme.mkv";

  mono = 2000000;
  parede = UINT64_C(1800000000000);
  streamfit_rede(1);
  assert(streamfit_diagnostico(1, host, lenta, 5, parede - 120001) == 5);
  sense_rede_ler(&r);
  for (int i = 0; i < 24; i++) assert(r.mbps[i] == 0);

  avanca(5000);
  assert(streamfit_passiva(1, host, lenta, 10, parede - 1) == 10);
  sense_rede_passo();
  avanca(15000);
  assert(streamfit_passiva(1, host, rapida, 10, parede - 2000) == 10);
  assert(streamfit_diagnostico(1, "https://outra.invalid/probe.mkv", lenta, 5, parede - 6000) == 5);
  sense_rede_ler(&r);
  assert(r.mbps[20] == 8 && r.mbps[21] == 0);
  assert(r.mbps[22] == 8 && r.mbps[23] == 12);
  assert(r.paradas == 0 && r.primeiroMs == -1);

  avanca(5000);
  assert(streamfit_passiva(1, host, zero, 10, parede - 100) == 10);
  sense_rede_ler(&r);
  assert(r.mbps[22] == 12 && r.mbps[23] == 0);
  avanca(5000);
  sense_rede_ler(&r);
  assert(r.mbps[21] == 12 && r.mbps[22] == 0 && r.mbps[23] == 0);

  avanca(105001);
  sense_rede_ler(&r);
  assert(r.mbps[0] == 12 && r.mbps[1] == 0);
  avanca(3000);
  sense_rede_ler(&r);
  for (int i = 0; i < 24; i++) assert(r.mbps[i] == 0);

  avanca(5000);
  assert(streamfit_passiva(1, host, rapida, 10, parede) == 10);
  sense_rede_ler(&r);
  assert(r.mbps[23] == 12);
  avanca(5000);
  streamfit_rede(2);
  sense_rede_ler(&r);
  for (int i = 0; i < 24; i++) assert(r.mbps[i] == 0);

  avanca(5000);
  assert(streamfit_passiva(2, host, rapida, 10, parede) == 10);
  sense_rede_ler(&r);
  assert(r.mbps[23] == 12);
  avanca(5000);
  parede -= 10000;
  sense_rede_ler(&r);
  for (int i = 0; i < 24; i++) assert(r.mbps[i] == 0);
  puts("PASS Streamfit real: mediana e horário, lacunas, histórico após sobrescrita, zero, expiração, época, relógio civil");
}
#endif

static void para(void) { farol_ev(FM_PLAYER, FE_PARADO, 1, 8000, 0, NULL); }

static void paradas(void) {
  SenseRede r;
  const uint32_t agora = 2000; // a janela atravessa a virada de uint32_t

  mono = agora - 120001; para();
  mono = agora - 120000; para();
  mono = agora - 115001; para();
  mono = agora - 115000; para();
  mono = agora - 5001; para();
  mono = agora - 5000; para();
  mono = agora - 1000;
  farol_ev(FM_PLAYER, FE_RECONEXAO, 1, 0, 0, NULL);
  mono = agora; para();
  mono = agora + 1; para();
  mono = agora;
  sense_rede_ler(&r);
  assert(r.paradas == 6 && r.primeiroMs == 0);
  assert(r.pausas[0] == 2 && r.pausas[1] == 1);
  assert(r.pausas[22] == 1 && r.pausas[23] == 2);
  for (int i = 2; i < 22; i++) assert(r.pausas[i] == 0);

  mono = agora + 5000;
  sense_rede_ler(&r);
  assert(r.paradas == 5 && r.primeiroMs == 0);
  assert(r.pausas[0] == 1 && r.pausas[21] == 1);
  assert(r.pausas[22] == 1 && r.pausas[23] == 2);

  mono = agora + 5001;
  sense_rede_ler(&r);
  assert(r.paradas == 4 && r.primeiroMs == 109998);
  mono = agora + 120002;
  sense_rede_ler(&r);
  assert(r.paradas == 0 && r.primeiroMs == -1);
  for (int i = 0; i < 24; i++) assert(r.pausas[i] == 0);
  puts("PASS anel Farol: FE_PARADO, limites de 5/120 s, contagem, primeira marca, virada monotônica");

  para();
  for (int i = 0; i < FAROL_ANEL_N; i++)
    farol_ev(FM_ADDON, FE_ADDON_BUSCA, 0, 0, 0, NULL);
  sense_rede_ler(&r);
  assert(r.paradas == 1 && r.pausas[23] == 1 && r.primeiroMs == 120000);
  farolanel_zerar();
  sense_rede_ler(&r);
  assert(r.paradas == 0 && r.primeiroMs == -1);
  puts("PASS marca de parada sobrevive à rotação por outros eventos e some ao zerar o anel");
}

int main(void) {
  farolanel_relogio(relogioFarol);
  sense_rede_ler(NULL);
#ifndef F09_SEM_STREAMFIT
  velocidade();
#endif
  paradas();
#ifdef F09_SEM_STREAMFIT
  SenseRede r;
  sense_rede_ler(&r);
  for (int i = 0; i < 24; i++) assert(r.mbps[i] == 0);
  puts("PASS link isolado sem Streamfit");
#endif
  return 0;
}
