// Gravacao da TV ao vivo no pendrive: partes que cabem em FAT32 e continuacao
// nesta TV quando o pendrive falha. Cada pacote TS leva um numero de ordem, e o
// teste confere que a soma das partes nao perde nem repete nenhum.
#include "dvr.h"
#include "proxyts.h"
#include <arpa/inet.h>
#include <assert.h>
#include <netinet/in.h>
#include <pthread.h>
#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/statvfs.h>
#include <unistd.h>

const char *i18n(const char *s) { return s; }
int ajustes_dvr_smb_ativo(void) { return 0; }
int ajustes_livetv_resolucao(void) { return 0; }
int ajustes_timeshift_local(void) { return 1; }
static char usb[512];
static int temUsb = 1;
int p2pmotor_usb_volume(char *out, size_t n) {
  if (!temUsb) { out[0] = 0; return 0; }
  return snprintf(out, n, "%s", usb) < (int)n;
}
// Espaco livre que a sonda do pendrive ve: ele quase cheio nao da para montar aqui.
static unsigned long long livre = 8ull << 30;
int statvfs(const char *p, struct statvfs *v) {
  if (access(p, F_OK)) return -1;
  memset(v, 0, sizeof *v); v->f_frsize = v->f_bsize = 4096; v->f_bavail = livre / 4096;
  return 0;
}
static time_t rel;
static time_t agora(void) { return rel; }
static int porta;
static int resolver(const char *id, char *url, size_t n) {
  (void)id; snprintf(url, n, "http://127.0.0.1:%d/canal.ts", porta); return 1;
}
static void *atender(void *u) {
  int c = (int)(intptr_t)u;
  char b[2048];
  const char *cab = "HTTP/1.1 200 OK\r\nContent-Type: video/mp2t\r\nConnection: close\r\n\r\n";
  uint32_t k = 0;
  (void)!read(c, b, sizeof b);
  if (write(c, cab, strlen(cab)) < 0) goto fim;
  for (;;) {
    unsigned char p[188 * 7];
    for (int i = 0; i < 7; i++, k++) { memset(p + i * 188, 0xAA, 188); p[i * 188] = 0x47; memcpy(p + i * 188 + 4, &k, 4); }
    // 7 pacotes cortados em dois envios: a escrita chega desalinhada.
    if (write(c, p, 500) != 500 || write(c, p + 500, sizeof p - 500) < 0) break;
    usleep(2000);
  }
fim:
  close(c); return NULL;
}
static void *servir(void *u) {
  int s = (int)(intptr_t)u;
  for (;;) { int c = accept(s, NULL, NULL); pthread_t t; if (c < 0) return NULL;
    pthread_create(&t, NULL, atender, (void *)(intptr_t)c); pthread_detach(t); }
}
static uint32_t conferir(const char *arq, uint32_t prox) {
  unsigned char p[188]; uint32_t k; size_t r;
  FILE *f = fopen(arq, "rb");
  assert(f);
  while ((r = fread(p, 1, 188, f)) == 188) { assert(p[0] == 0x47); memcpy(&k, p + 4, 4); assert(k == prox); prox++; }
  fclose(f);
  return prox;
}
static int vaga(void) {
  DvrAgendamento v[64]; int n = dvr_listar_agendados(v, 64);
  for (int i = 0; i < n; i++) if (v[i].estado == DVR_AG_GRAVANDO) return v[i].slotId;
  return 0;
}
static int partes(int slot) { ProxytsDvrEstado e; return proxyts_dvr_estado(slot, &e) ? e.nPartes : 0; }
static void esperarPartes(int n) { for (int i = 0; i < 500 && partes(vaga()) < n; i++) usleep(20000); assert(partes(vaga()) >= n); }

// Tira ou devolve o pendrive, e reinicia o app sem apagar o que ele salvou.
static void pendrive(int dentro) {
  char fora[600];
  snprintf(fora, sizeof fora, "%s.fora", usb);
  assert(!rename(dentro ? fora : usb, dentro ? usb : fora));
  temUsb = dentro;
}
static void reiniciar(void) { dvr_reiniciar_estado(); dvr_definir_agora(agora); dvr_definir_resolvedor(resolver); }
static void perderPendrive(void) {
  char q[512]; unsigned long long b = 0;
  for (int i = 0; i < 300 && !b; i++) { usleep(10000); proxyts_dvr_parte(vaga(), 0, NULL, 0, &b); }
  assert(b);
  pendrive(0);
  for (int i = 0; i < 500; i++) {
    int n = partes(vaga());
    if (proxyts_dvr_parte(vaga(), n - 1, q, sizeof q, &b) && strstr(q, ".r.") && b) return;
    usleep(20000);
  }
  assert(!"a reserva nao assumiu");
}
// Grava no pendrive, tira o pendrive e espera a reserva nesta TV ter dados.
static void gravarEPerderPendrive(const char *id, time_t ini) {
  rel = ini;
  assert(dvr_agendar(id, "Canal", "Corte", ini, ini + 1000, 0));
  dvr_passo(); esperarPartes(1); perderPendrive();
}
// Quantas linhas estao no pendrive e quantas nesta TV; cada arquivo uma vez so.
static int contar(DvrGravacao *g, const char *interna, int *noUsb, int *naTv) {
  int n = dvr_listar_gravacoes(g, 64);
  *noUsb = *naTv = 0;
  for (int i = 0; i < n; i++) {
    for (int j = 0; j < i; j++) assert(strcmp(g[i].arquivoLocal, g[j].arquivoLocal));
    if (!strncmp(g[i].arquivoLocal, interna, strlen(interna))) ++*naTv;
    else { ++*noUsb; assert(!*naTv); }   // o pendrive veio antes
  }
  return n;
}
static int estado(const char *id) {
  DvrAgendamento v[64]; int n = dvr_listar_agendados(v, 64);
  for (int i = 0; i < n; i++) if (!strcmp(v[i].canalId, id)) return v[i].estado;
  return -1;
}
static void esperarErro(void) {
  ProxytsDvrEstado e = {0};
  for (int i = 0; i < 1000 && !(proxyts_dvr_estado(vaga(), &e) && e.erro && !e.ativo); i++) usleep(20000);
  assert(e.erro && !e.ativo && !e.bytes);
}

int main(int argc, char **argv) {
  char dados[512], interna[600], p[700];
  DvrGravacao g[64];
  struct sockaddr_in a = { .sin_family = AF_INET };
  socklen_t al = sizeof a;
  pthread_t t;
  int s, n, naTv = 0, noUsb = 0;
  uint32_t prox = 0;
  assert(argc > 1);
  setvbuf(stdout, NULL, _IOLBF, 0);
  signal(SIGPIPE, SIG_IGN);
  snprintf(usb, sizeof usb, "%s/usb", argv[1]); mkdir(usb, 0755);
  snprintf(dados, sizeof dados, "%s/dados", argv[1]); mkdir(dados, 0755);
  snprintf(interna, sizeof interna, "%s/dvr", dados);
  setenv("NUVIO_DADOS", dados, 1);
  s = socket(AF_INET, SOCK_STREAM, 0);
  a.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
  assert(!bind(s, (void *)&a, sizeof a) && !listen(s, 4) && !getsockname(s, (void *)&a, &al));
  porta = ntohs(a.sin_port);
  pthread_create(&t, NULL, servir, (void *)(intptr_t)s);
  dvr_reiniciar_estado(); dvr_definir_agora(agora); dvr_definir_resolvedor(resolver);

  // 1. Tres partes no pendrive, com o titulo numerado.
  rel = 1000;
  assert(dvr_agendar("c1", "Canal", "Jogo", 1000, 2000, 0));
  dvr_passo(); esperarPartes(3);
  rel = 2001; dvr_passo();
  n = dvr_listar_gravacoes(g, 64);
  assert(n >= 3);
  for (int i = 0; i < n; i++) {
    struct stat st;
    snprintf(p, sizeof p, "Jogo · %d/%d", i + 1, n); assert(!strcmp(g[i].titulo, p));
    assert(!strncmp(g[i].arquivoLocal, usb, strlen(usb)) && strstr(g[i].arquivoLocal, "/Nuvio/Gravacoes/"));
    assert(!stat(g[i].arquivoLocal, &st) && (unsigned long long)st.st_size == g[i].bytes && st.st_size <= DVR_PARTE_MAX);
    prox = conferir(g[i].arquivoLocal, prox);
  }
  printf("ok   %d partes no pendrive, %u pacotes em ordem\n", n, prox);
  for (int i = 0; i < n; i++) assert(dvr_apagar_gravacao(g[i].id));

  // 2. O pendrive para de aceitar escrita no meio: segue nesta TV.
  rel = 3000; prox = 0;
  assert(dvr_agendar("c2", "Canal", "Filme", 3000, 4000, 0));
  dvr_passo(); esperarPartes(1);
  { unsigned long long b = 0; for (int i = 0; i < 300 && !b; i++) { usleep(10000); proxyts_dvr_parte(vaga(), 0, NULL, 0, &b); } assert(b); }
  snprintf(p, sizeof p, "%s/Nuvio/Gravacoes", usb); assert(!chmod(p, 0555));
  // E a parte em escrita: a falha cai no meio dela, nao so na troca de parte.
  { char q[512]; assert(proxyts_dvr_parte(vaga(), partes(vaga()) - 1, q, sizeof q, NULL)); chmod(q, 0444); }
  esperarPartes(3);
  rel = 4001; dvr_passo(); chmod(p, 0755);
  n = dvr_listar_gravacoes(g, 64);
  for (int i = 0; i < n; i++) {
    if (!strncmp(g[i].arquivoLocal, interna, strlen(interna))) { naTv++; assert(strstr(g[i].arquivoLocal, ".r.")); } else noUsb++;
    prox = conferir(g[i].arquivoLocal, prox);
  }
  assert(naTv >= 1 && noUsb >= 1);
  printf("ok   pendrive falhou: %d parte(s) nele, %d nesta TV, %u pacotes em ordem\n", noUsb, naTv, prox);
  for (int i = 0; i < n; i++) assert(dvr_apagar_gravacao(g[i].id));

  // 3. Cancelar apaga todas as partes.
  rel = 5000;
  assert(dvr_agendar("c3", "Canal", "Nada", 5000, 6000, 0));
  dvr_passo(); esperarPartes(2);
  { char q[512], r[512]; assert(proxyts_dvr_parte(vaga(), 0, q, sizeof q, NULL) && proxyts_dvr_parte(vaga(), 1, r, sizeof r, NULL));
    assert(dvr_cancelar("c3", 5000)); assert(access(q, F_OK) && access(r, F_OK)); }
  puts("ok   cancelar apaga todas as partes");

  // 4. "Manter 1" conta programas, nao partes.
  for (int k = 0; k < 2; k++) {
    rel = 7000 + k * 2000;
    assert(dvr_agendar("c4", "Canal", "Serie", rel, rel + 1000, 1));
    dvr_passo(); esperarPartes(2); rel += 1001; dvr_passo();
  }
  n = dvr_listar_gravacoes(g, 64); assert(n >= 2);
  for (int i = 0; i < n; i++) assert(g[i].ini == 9000);
  puts("ok   manter 1 conserva o programa inteiro");

  // 5. Reinicio no meio: continua no mesmo arquivo, sem pendrive novo.
  for (int i = 0; i < n; i++) dvr_apagar_gravacao(g[i].id);
  temUsb = 0; rel = 11000;
  assert(dvr_agendar("c5", "Canal", "Volta", 11000, 12000, 0));
  dvr_passo(); esperarPartes(1); usleep(60000);
  dvr_reiniciar_estado(); dvr_definir_agora(agora); dvr_definir_resolvedor(resolver);
  dvr_passo(); usleep(200000); rel = 12001; dvr_passo();
  n = dvr_listar_gravacoes(g, 64); assert(n >= 1);
  for (int i = 0; i < n; i++) { struct stat st; assert(!stat(g[i].arquivoLocal, &st) && st.st_size > 0 && !strncmp(g[i].arquivoLocal, interna, strlen(interna))); }
  puts("ok   sem pendrive grava nesta TV e retoma apos reinicio");
  for (int i = 0; i < n; i++) dvr_apagar_gravacao(g[i].id);

  // 6. Cai na reserva e o app reinicia com o pendrive fora: continua na mesma
  // reserva, e o trecho do pendrive segue na lista para quando ele voltar.
  temUsb = 1;
  gravarEPerderPendrive("c6", 13000);
  reiniciar(); dvr_passo();
  { char q[512]; esperarPartes(1); assert(proxyts_dvr_parte(vaga(), 0, q, sizeof q, NULL) && strstr(q, "/c6_13000.r.ts")); }
  usleep(200000); rel = 14001; dvr_passo();
  n = contar(g, interna, &noUsb, &naTv);
  assert(noUsb == 1 && naTv >= 1);
  snprintf(p, sizeof p, "Corte · 1/%d", n); assert(!strcmp(g[0].titulo, p));
  pendrive(1);
  for (int i = 0; i < n; i++) { struct stat st; assert(!stat(g[i].arquivoLocal, &st) && st.st_size > 0); }
  for (int i = 0; i < n; i++) { assert(dvr_apagar_gravacao(g[i].id)); assert(access(g[i].arquivoLocal, F_OK)); }
  puts("ok   reinicio sem o pendrive continua na reserva e nao perde nenhum trecho");

  // 7. O mesmo, com o pendrive de volta antes do reinicio.
  gravarEPerderPendrive("c7", 15000);
  dvr_reiniciar_estado(); pendrive(1); reiniciar(); dvr_passo(); esperarPartes(1);
  usleep(200000); rel = 16001; dvr_passo();
  n = contar(g, interna, &noUsb, &naTv);
  assert(noUsb >= 1 && naTv >= 1);
  for (int i = 0; i < n; i++) { struct stat st; assert(!stat(g[i].arquivoLocal, &st) && (unsigned long long)st.st_size == g[i].bytes); }
  for (int i = 0; i < n; i++) assert(dvr_apagar_gravacao(g[i].id));
  puts("ok   pendrive de volta antes do reinicio: as duas metades na lista");

  // 8. O programa acabou com o app fechado: o que havia vira gravacao.
  gravarEPerderPendrive("c8", 17000);
  dvr_reiniciar_estado(); pendrive(1); reiniciar(); rel = 18001; dvr_passo();
  n = contar(g, interna, &noUsb, &naTv);
  assert(noUsb >= 1 && naTv >= 1);
  for (int i = 0; i < n; i++) assert(dvr_apagar_gravacao(g[i].id));
  puts("ok   programa que acabou com o app fechado entra na lista");

  // 9. Pendrive tirado com o app fechado: o trecho dele nao some da lista.
  rel = 19000;
  assert(dvr_agendar("c9", "Canal", "Corte", 19000, 20000, 0));
  dvr_passo(); esperarPartes(1); usleep(60000);
  dvr_reiniciar_estado(); pendrive(0); reiniciar(); dvr_passo(); esperarPartes(1);
  usleep(200000); rel = 20001; dvr_passo();
  n = contar(g, interna, &noUsb, &naTv);
  assert(noUsb == 1 && naTv >= 1);
  pendrive(1);
  for (int i = 0; i < n; i++) assert(dvr_apagar_gravacao(g[i].id));
  puts("ok   pendrive tirado com o app fechado: o trecho dele fica na lista");

  // 10. Cancelar depois do reinicio apaga tambem a reserva.
  gravarEPerderPendrive("c10", 21000);
  dvr_reiniciar_estado(); pendrive(1); reiniciar();
  assert(dvr_cancelar("c10", 21000));
  snprintf(p, sizeof p, "%s/c10_21000.r.ts", interna); assert(access(p, F_OK));
  snprintf(p, sizeof p, "%s/Nuvio/Gravacoes/c10_21000.ts", usb); assert(access(p, F_OK));
  puts("ok   cancelar depois do reinicio apaga a reserva");

  // 11. O programa acabou com o app fechado e o pendrive esta fora: o trecho
  // entra na lista, volta com o pendrive e pode ser apagado sem ele.
  for (int volta = 0; volta < 2; volta++) {
    struct stat st;
    temUsb = 1; rel = 23000 + volta * 2000;
    assert(dvr_agendar(volta ? "c11b" : "c11", "Canal", "Corte", rel, rel + 1000, 0));
    dvr_passo(); esperarPartes(1); usleep(100000);
    dvr_reiniciar_estado(); pendrive(0); reiniciar(); rel += 1001; dvr_passo();
    assert(estado(volta ? "c11b" : "c11") == DVR_AG_CONCLUIDO);
    n = contar(g, interna, &noUsb, &naTv);
    assert(n == 1 && noUsb == 1 && !strcmp(g[0].titulo, "Corte"));
    if (volta) { assert(dvr_apagar_gravacao(g[0].id)); pendrive(1); remove(g[0].arquivoLocal); }
    else { pendrive(1); assert(!stat(g[0].arquivoLocal, &st) && st.st_size > 0); assert(dvr_apagar_gravacao(g[0].id)); }
    reiniciar();
    assert(dvr_listar_gravacoes(g, 64) == 0);
  }
  puts("ok   pendrive fora depois do fim do programa: o trecho entra na lista e pode ser apagado");

  // 12. Volta ainda no horario, com o pendrive fora e o canal fora do ar: a
  // reserva fica vazia, mas o trecho do pendrive nao se perde.
  { struct stat st; int viva = porta;
    temUsb = 1; rel = 27000;
    assert(dvr_agendar("c12", "Canal", "Corte", 27000, 28000, 0));
    dvr_passo(); esperarPartes(1); usleep(100000);
    dvr_reiniciar_estado(); pendrive(0); reiniciar(); porta = 1;
    dvr_passo(); esperarErro(); dvr_passo();
    assert(estado("c12") == DVR_AG_CONCLUIDO);
    n = contar(g, interna, &noUsb, &naTv);
    assert(n == 1 && noUsb == 1);
    snprintf(p, sizeof p, "%s/c12_27000.r.ts", interna); assert(access(p, F_OK));
    pendrive(1);
    assert(!stat(g[0].arquivoLocal, &st) && st.st_size > 0);
    assert(dvr_apagar_gravacao(g[0].id));
    puts("ok   canal fora do ar na volta sem o pendrive: o trecho dele fica na lista");

    // 13. Nunca gravou nada: continua em erro, com o pendrive na TV ou nao.
    rel = 29000;
    assert(dvr_agendar("c13", "Canal", "Nada", 29000, 30000, 0));
    dvr_passo(); esperarErro(); dvr_passo();
    assert(estado("c13") == DVR_AG_ERRO && dvr_listar_gravacoes(g, 64) == 0);
    snprintf(p, sizeof p, "%s/Nuvio/Gravacoes/c13_29000.ts", usb); assert(access(p, F_OK));
    rel = 31000;
    assert(dvr_agendar("c14", "Canal", "Nada", 31000, 32000, 0));
    dvr_passo(); esperarErro(); pendrive(0); dvr_passo();
    assert(estado("c14") == DVR_AG_ERRO && dvr_listar_gravacoes(g, 64) == 0);
    pendrive(1); porta = viva;
    puts("ok   gravacao que nunca escreveu nada continua em erro"); }
  // 14. Um evento longo passa de dezesseis partes sem parar de gravar.
  temUsb = 1; rel = 33000; prox = 0;
  assert(dvr_agendar("c15", "Canal", "Longo", 33000, 34000, 0));
  dvr_passo(); esperarPartes(20);
  rel = 34001; dvr_passo();
  n = dvr_listar_gravacoes(g, 64); assert(n >= 20);
  for (int i = 0; i < n; i++) prox = conferir(g[i].arquivoLocal, prox);
  for (int i = 0; i < n; i++) assert(dvr_apagar_gravacao(g[i].id));
  printf("ok   %d partes numa gravacao so\n", n);
  // 15. Reinicio com o pendrive quase cheio: continua nele, e na falha segue
  // nesta TV como antes do reinicio.
  rel = 35000;
  assert(dvr_agendar("c16", "Canal", "Corte", 35000, 36000, 0));
  dvr_passo(); esperarPartes(1); usleep(100000);
  livre = 100ull << 20; reiniciar(); dvr_passo(); esperarPartes(1);
  { char q[512]; assert(proxyts_dvr_parte(vaga(), 0, q, sizeof q, NULL) && !strncmp(q, usb, strlen(usb))); }
  perderPendrive();
  rel = 36001; dvr_passo(); livre = 8ull << 30; pendrive(1);
  n = contar(g, interna, &noUsb, &naTv);
  assert(noUsb >= 1 && naTv >= 1);
  for (int i = 0; i < n; i++) assert(dvr_apagar_gravacao(g[i].id));
  puts("ok   pendrive quase cheio depois do reinicio ainda tem reserva");
  // 16. Varias partes no pendrive, ele sai, o app fecha e o programa acaba:
  // todas entram na lista, nao so a primeira.
  rel = 37000; prox = 0;
  assert(dvr_agendar("c17", "Canal", "Corte", 37000, 38000, 0));
  dvr_passo();
  { unsigned long long b = 0;
    for (int i = 0; i < 1000 && !b; i++) { usleep(10000); proxyts_dvr_parte(vaga(), 2, NULL, 0, &b); }
    assert(b); }
  dvr_passo(); pendrive(0); reiniciar(); rel = 38001; dvr_passo(); pendrive(1);
  n = contar(g, interna, &noUsb, &naTv);
  assert(noUsb >= 3);
  for (int i = 0; i < noUsb; i++) prox = conferir(g[i].arquivoLocal, prox);
  snprintf(p, sizeof p, "%s/Nuvio/Gravacoes/c17_37000.ts", usb);
  { char q[700]; proxyts_dvr_nome_parte(p, noUsb + 1, q, sizeof q); assert(access(q, F_OK)); }
  for (int i = 0; i < n; i++) assert(dvr_apagar_gravacao(g[i].id));
  printf("ok   %d partes no pendrive entram na lista depois do reinicio sem ele\n", noUsb);
  dvr_reiniciar_estado();
  puts("dvr_usb: PASS");
  return 0;
}
