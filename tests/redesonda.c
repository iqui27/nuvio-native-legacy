// QUEDA DA INTERNET NO MEIO DO FILME: a travada real de app.c, a sonda real e o
// detector real (redesaude.c). So a rede e o relogio sao de mentira.
#include <assert.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
static unsigned relogio = 100000;
static int relogioFalso(clockid_t c, struct timespec *t) {
  (void)c; t->tv_sec = relogio / 1000; t->tv_nsec = (long)(relogio % 1000) * 1000000L; return 0;
}
#define clock_gettime relogioFalso
#include "../src/redesaude.c"
#undef clock_gettime

// Cada pergunta demora `demora` ms do relogio falso e so entao responde.
typedef struct { void *(*fio)(void *); void *arg; unsigned fim; int vivo; } Fio;
static Fio fios[8];
static unsigned demora;
static int internet, semFio, pedidos, noArMax, soSistema;
static int criarFio(pthread_t *t, const pthread_attr_t *a, void *(*f)(void *), void *u) {
  int vivos = 0; (void)t; (void)a;
  if (semFio) return 1;
  for (int i = 0; i < 8; i++) vivos += fios[i].vivo;
  if (vivos + 1 > noArMax) noArMax = vivos + 1;
  for (int i = 0; i < 8; i++) if (!fios[i].vivo) {
    fios[i] = (Fio){f, u, relogio + demora, 1}; return 0;
  }
  assert(!"fios demais"); return 1;
}
#define pthread_create criarFio
#define pthread_detach(t) ((void)(t))
#include "../src/redesonda.c"
#undef pthread_create
#undef pthread_detach
char *rede_baixar_st(const char *url, int s, const char *const *cab, int *status) {
  assert(!strncmp(url, "https://", 8) && !strchr(url, '?') && s > 0 && !cab);
  pedidos++; *status = internet ? 404 : 0;
  // Com a libcurl fora de uso so ela falha; o HTTP do sistema responde.
  int codigo = !soSistema ? internet ? 0 : demora ? 28 : 6 : 7;
  if (soSistema != 2) { rede_saude_nota(codigo, url); rede_hosts_nota(url, codigo, codigo ? 0 : 404, 0); }
  return internet ? strdup("x") : NULL;
}

typedef unsigned Uint32;
static unsigned bufferMs;
static int pausado;
#define SDL_GetTicks() relogio
#define video_bufferando_ms() bufferMs
#define video_fonte_tocou() 1
#define video_quadro_visto() 1
#define player_carregando() 0
#define player_pausa_pessoa() pausado
#define fonteFalha 1
#define fonteFalhaLista 0u
#define stream_falha_tem_saida(...) 1
#include "travada.inc"

static void zerar(void) {
  bufferMs = 0; (void)travadaPedeTroca();
  relogio += 1000000; memset(&global, 0, sizeof global); memset(fios, 0, sizeof fios);
  memset(sonda, 0, sizeof sonda); pedidos = noArMax = semFio = pausado = 0;
  global.temOk = global.temInicio = 1; global.inicio = global.ultimoOk = relogio;
}
// Anda `ms` de travada, 100 ms por quadro; devolve quando pediu troca (0 = nao).
static unsigned travar(unsigned ms) {
  for (unsigned t = 0; t < ms; t += 100) {
    relogio += 100; bufferMs += 100;
    if (travadaPedeTroca()) return bufferMs;
    for (int i = 0; i < 8; i++) if (fios[i].vivo && relogio >= fios[i].fim) {
      fios[i].vivo = 0; fios[i].fio(fios[i].arg);
    }
  }
  return 0;
}
int main(void) {
  // Internet boa, fonte ruim: troca aos 30 s, como antes.
  zerar(); internet = 1; demora = 300;
  unsigned t = travar(60000); assert(t > 30000 && t <= 30200 && pedidos >= 2 && noArMax <= 2);
  // Queda total, falhando na hora ou so no fim do prazo: nao troca.
  for (int k = 0; k < 2; k++) {
    zerar(); internet = 0; demora = k ? REDESONDA_PRAZO_S * 1000 : 0;
    assert(!travar(180000) && rede_saude_offline() && noArMax <= 2);
    // A internet volta: a propria sonda limpa o sinal, sem outra tela pedir nada,
    // e a fonte ganha 30 s inteiros antes de ser trocada.
    internet = 1; demora = 300; bufferMs += 1;
    unsigned antes = bufferMs; t = travar(90000);
    assert(!rede_saude_offline() && t > antes + 30000 && t < antes + 30000 + 11000);
  }
  // Uma volta so, com cada endereco falhando uma vez, ainda nao diz nada.
  for (soSistema = 0; soSistema <= 2; soSistema++) {
    zerar(); internet = 0; demora = REDESONDA_PRAZO_S * 1000;
    assert(!travar(REDESONDA_ESPERA_MS + REDESONDA_PRAZO_S * 1000 + 500));
#ifndef NV_IOS
    if (soSistema == 2) break;   // sem a libcurl nao ha quem conte aqui
#endif
    assert(global.falhas == 2 && global.nHosts == 2 && !rede_saude_offline());
  }
  soSistema = 0;
  // Conexao morta reaproveitada: a primeira volta gasta o dobro do prazo.
  zerar(); internet = 0; demora = REDESONDA_PRAZO_S * 2000;
  assert(!travar(120000) && rede_saude_offline());
  // Um sinal velho de "sem internet" nao segura a troca por minutos.
  zerar(); global.offline = 1; internet = 1; demora = 300;
  t = travar(60000); assert(t > 30000 && t < 31500 && !rede_saude_offline());
  // O filme voltou a andar antes da resposta: a sonda ainda limpa o sinal.
  zerar(); internet = 0; demora = 0; assert(!travar(40000) && rede_saude_offline());
  internet = 1; bufferMs = 0;
  for (int q = 0; q < 100; q++) {
    relogio += 100; assert(!travadaPedeTroca());
    for (int i = 0; i < 8; i++) if (fios[i].vivo) { fios[i].vivo = 0; fios[i].fio(fios[i].arg); }
  }
  assert(!rede_saude_offline());
#ifdef NV_IOS
  // Android e iOS: a reserva do sistema conta, falhando ou nao a libcurl.
  for (soSistema = 1; soSistema <= 2; soSistema++) {
    zerar(); internet = 1; demora = 300;
    t = travar(60000); assert(t > 30000 && t <= 30200 && !rede_saude_offline());
    zerar(); internet = 0; assert(!travar(120000) && rede_saude_offline());
  }
  soSistema = 0;
#endif
  // Pausa da pessoa e parada curta nao perguntam; sem fio, tudo segue.
  zerar(); pausado = 1; assert(!travar(60000) && !pedidos);
  zerar(); assert(!travar(4900) && !pedidos);
  zerar(); semFio = 1; assert(travar(60000) > 30000 && !pedidos);
  puts("redesonda: PASS (queda real, volta, sinal velho, fonte ruim, pausa)");
  return 0;
}
