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
static int bloqueio, nAddons, pedidosAddon; // bloqueio: os dois enderecos publicos nao respondem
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
  int doAddon = !strncmp(url, "https://addon", 13);
  assert(!doAddon || !strcmp(strrchr(url + 8, '/'), "/"));   // nunca o caminho, que leva a chave
  int publica = internet;
  int internet = publica && (doAddon ? url[13] != '0' : !bloqueio);
  pedidosAddon += doAddon;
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
static int addons_n(void) { return nAddons; }
static int desligado = -1;
static int addons_ativo(int i) { return i != desligado; }
static int playerFalhou, cartaoOffline;
static int player_fonte_falhou(void) { return playerFalhou; }
static int addons_motivo_vazio_dica(char *d, unsigned n, const char **dica) {
  snprintf(d, n, "sem internet"); *dica = "confira"; return 2;
}
static void player_erro_fonte_corrigir(const char *a, const char *b) { (void)a; (void)b; cartaoOffline++; }
static const char *addons_base(int i) {
  static const char *const b[] = { "https://addon0.exemplo.com/chave-secreta/x", "https://addon1.exemplo.com/chave-secreta" };
  return b[i];
}
enum { ADD_BUSCANDO = 1, ADD_PRONTO };
static int aguardandoFonte, estadoBusca;
#define addons_estado() estadoBusca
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
  // Os dois enderecos bloqueados: sem outra prova, vale "sem internet" (como antes).
  zerar(); internet = 1; bloqueio = 1; demora = 0;
  assert(!travar(120000) && rede_saude_offline() && !pedidosAddon);
  // Um add-on que responde prova a internet, mesmo com outro add-on fora do ar.
  for (int k = 0; k < 3; k++) {
    zerar(); nAddons = 2; demora = k == 2 ? REDESONDA_PRAZO_S * 1000 : k ? 300 : 0;
    t = travar(90000); printf("bloqueio: troca em %u ms\n", t);
    assert(t > 30000 && t < 60000 && pedidosAddon && noArMax <= 3);
  }
  // Queda real com add-ons: ninguem responde, nao troca.
  zerar(); internet = 0; demora = 0; assert(!travar(120000) && rede_saude_offline());
  // Add-on desligado nao e contatado, mesmo sendo o unico que sobra.
  zerar(); internet = 1; bloqueio = 1; demora = 0; nAddons = 1; desligado = 0; pedidosAddon = 0;
  travar(30000); assert(!pedidosAddon);
  desligado = -1;
  // Busca sem resposta antes dos 5 s: o cartao ja na tela pergunta e corrige.
  for (internet = 0; internet <= 1; internet++) {
    int online = internet;
    zerar(); internet = online; bloqueio = 0; nAddons = 1; cartaoOffline = 0;
    aguardandoFonte = 0; playerFalhou = 1;
    rede_saude_nota(7, "https://addon0.exemplo.com/");
    cartaoSemResposta = relogio;
    for (int q = 0; q < 200 && cartaoSemResposta; q++) {
      relogio += 100; vigiarCartaoSemResposta();
      for (int i = 0; i < 8; i++) if (fios[i].vivo) { fios[i].vivo = 0; fios[i].fio(fios[i].arg); }
    }
    assert(cartaoOffline == !online && !cartaoSemResposta);
    internet = online;
  }
  bloqueio = nAddons = 0; redesonda_extra("");
  { char o[160];
    static const char *const fora[] = { "http://a.com/x", "https://192.168.0.9/x", "https://172.16.0.2:7000", "https://nas.local/x",
      "https://NAS.LAN:8443", "https://casa/x", "https://[::1]/x", "https://u:s@a.com/x", "https://a.ts.net/", "https:///x", "", NULL };
    for (int i = 0; i < 12; i++) assert(!redesonda_origem(fora[i], o, sizeof o) && !o[0]);
    assert(redesonda_origem("https://a.exemplo.com:8443/chave/x?t=1", o, sizeof o) && !strcmp(o, "https://a.exemplo.com:8443/"));
    assert(redesonda_origem("https://a.com", o, sizeof o) && !strcmp(o, "https://a.com/"));
    assert(!redesonda_origem("https://a.com", o, 14) && !o[0]); }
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
  // Espera pela busca com um add-on so: um host nao conclui nada; a sonda
  // pergunta a outros dois depois de 5 s.
  zerar(); internet = 0; demora = 0; rede_saude_nota(28, "https://addon.test/s");
  aguardandoFonte = 1; estadoBusca = ADD_BUSCANDO;
  for (int q = 0; q < 200; q++) {
    relogio += 100; sondarEsperaFonte();
    if (q < 49) assert(!pedidos);
    for (int i = 0; i < 8; i++) if (fios[i].vivo) { fios[i].vivo = 0; fios[i].fio(fios[i].arg); }
  }
  assert(pedidos >= 2 && rede_saude_offline());
  // Busca encerrada ou outra espera: nada sai, e o prazo recomeca.
  zerar(); estadoBusca = ADD_PRONTO;
  for (int q = 0; q < 100; q++) { relogio += 100; sondarEsperaFonte(); }
  estadoBusca = ADD_BUSCANDO; aguardandoFonte = 2;
  for (int q = 0; q < 100; q++) { relogio += 100; sondarEsperaFonte(); }
  aguardandoFonte = 1;
  for (int q = 0; q < 40; q++) { relogio += 100; sondarEsperaFonte(); }
  assert(!pedidos);
  aguardandoFonte = 0; sondarEsperaFonte();
  puts("redesonda: PASS (queda real, volta, sinal velho, fonte ruim, pausa)");
  return 0;
}
