// Cadencia do pull de vistos do MDBList quando uma pagina do MEIO falha: tem de
// tentar de novo sem esperar 6 h, e sem virar rajada que gasta a cota da API.
// Inclui o mdbponte.c com rede e relogio de mentira.
#include <assert.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

static time_t agoraFalso = 1000000;
#define time(p) (agoraFalso)
#include "../src/mdbponte.c"
#undef time

static unsigned long long gerFalsa = 1;
static int pedidos, paginasTotal = 3;
static int falhaNa;                 // pagina (1..) que falha; 0 = nenhuma
static MdbEstado falhaEstado;
static int falhaHttp;

unsigned long long mdblist_sync_geracao(void) { return gerFalsa; }
MdbResultado mdblist_sync_enviar(unsigned long long g) {
  (void)g;
  return (MdbResultado){MDB_VAZIO, 0, 0};
}
MdbResultado mdblist_sync_ler(unsigned long long g, MdbLeitura tipo, const char *since,
                              const char *cursor, unsigned limite, MdbPagina *out) {
  (void)g; (void)tipo; (void)since; (void)limite;
  int n = cursor ? atoi(cursor) : 1;
  memset(out, 0, sizeof *out);
  pedidos++;
  if (n == falhaNa) return (MdbResultado){falhaEstado, falhaHttp, 0};
  out->json = strdup("{}");
  if (n < paginasTotal) snprintf(out->cursor, sizeof out->cursor, "%d", n + 1);
  return (MdbResultado){MDB_OK, 200, 0};
}
void mdblist_pagina_limpar(MdbPagina *p) { free(p->json); memset(p, 0, sizeof *p); }
uint64_t perfis_sessao_geracao(void) { return 1; }
int perfis_sessao_atual(uint64_t s) { return s == 1; }

// Aplicacao local: aqui so importa quantas paginas sao pedidas.
void cat_historico_definir_id(const char *i, const char *t, int v) { (void)i; (void)t; (void)v; }
int vistoep_fonte_se_sessao(const char *i, int t, int e, int v, long long ms, VistoFonte *c,
                            uint64_t s) {
  (void)i; (void)t; (void)e; (void)v; (void)ms; (void)c; (void)s;
  return 0;
}
void vistoep_fonte_log(const char *i, const char *f, const VistoFonte *c) { (void)i; (void)f; (void)c; }

static int falhas;
static void confere(const char *o, int ok) {
  printf("%s %s\n", ok ? "ok  " : "FALHA", o);
  if (!ok) falhas++;
}
// Um despertar do fio `depois` segundos mais tarde; devolve os pedidos feitos.
static int acordar(int depois) {
  int antes = pedidos;
  agoraFalso += depois;
  ciclo();
  return pedidos - antes;
}

int main(void) {
  int i, n;

  falhaNa = 2; falhaEstado = MDB_HTTP; falhaHttp = 503;
  confere("primeira volta: pagina 1 e a que falha", acordar(0) == 2);
  confere("gesto logo em seguida nao repete o pull", acordar(1) == 0);
  confere("um minuto depois pede de novo (nao espera 6 h)", acordar(60) == 2);
  falhaNa = 0;
  confere("servidor voltou: completa as paginas", acordar(6 * 3600) == 3);
  confere("completo: proxima so em 6 h", acordar(3600) == 0);

  // Falha permanente durante um dia, com o fio acordando a cada 10 s.
  gerFalsa++;
  falhaNa = 3; falhaEstado = MDB_HTTP; falhaHttp = 500;
  for (n = 0, i = 0; i < 24 * 360; i++) n += acordar(10);
  printf("falha permanente: %d pedidos em 24 h\n", n);
  confere("falha permanente nao gasta a cota (<= 45 pedidos/dia com 3 paginas)", n <= 45);
  confere("e continua tentando", n >= 12);

  // 429 real conta no recuo como qualquer falha.
  gerFalsa++;
  falhaNa = 2; falhaEstado = MDB_AGUARDAR; falhaHttp = 429;
  for (n = 0, i = 0; i < 360; i++) n += acordar(10);
  confere("429 repetido nao vira rajada em uma hora", n <= 14);

  // Freio do backend ou sem rede (nada saiu / sem resposta): volta em 1 min.
  gerFalsa++;
  falhaNa = 1; falhaEstado = MDB_REDE; falhaHttp = 0;
  for (i = 0; i < 20; i++) acordar(60);
  falhaNa = 0;
  confere("rede voltou: o pull sai na volta seguinte", acordar(60) == 3);

  // Troca de perfil zera o recuo.
  gerFalsa++;
  falhaNa = 2; falhaEstado = MDB_HTTP; falhaHttp = 503;
  for (i = 0; i < 100; i++) acordar(60);
  gerFalsa++;
  falhaNa = 0;
  confere("perfil novo puxa na hora", acordar(1) == 3);

  printf("%s\n", falhas ? "FALHOU" : "PASSOU");
  return falhas ? 1 : 0;
}
