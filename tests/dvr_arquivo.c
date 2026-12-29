// Guardar do arquivo do canal (D-20, D-21) contra um servidor de verdade (dvr_arquivo.py).
#include "dvr.h"
#include "dados.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "../src/dvr.c"
const char *i18n(const char *s) { return s; }
int ajustes_dvr_smb_ativo(void) { return 0; }
int ajustes_livetv_resolucao(void) { return 0; }
int ajustes_timeshift_local(void) { return 1; }
static const char *porta, *qual; static int ocupado, pedidos; static time_t rel;
static time_t relogio(void) { return rel; }
static int endereco(const char *id, time_t i, time_t f, int ts, char *u, size_t n, char *c, size_t nc) {
  (void)id; (void)i; (void)f; assert(ts); pedidos++; snprintf(c, nc, "User-Agent: x"); return snprintf(u, n, "http://127.0.0.1:%s/%s", porta, qual) > 0;
}
static int cheio(const char *id) { (void)id; return ocupado; }
static DvrAgendamento um(void) { DvrAgendamento a[16]; int n = dvr_listar_agendados(a, 16); assert(n >= 1); return a[n - 1]; }
static DvrAgendamento roda(const char *q, time_t ini, int durS) {
  DvrAgendamento a; qual = q; rel = ini + durS + 61;
  assert(dvr_guardar_arquivo("canal", "TNT", q, ini, ini + durS) && dvr_agendado("canal", ini));
  assert(um().doArquivo && um().estado == DVR_AG_PENDENTE);
  for (int i = 0; i < 400; i++) { dvr_passo(); a = um(); if (a.estado != DVR_AG_PENDENTE && a.estado != DVR_AG_GRAVANDO) break; usleep(50000); }
  return a;
}
static long tamanho(const char *f) { struct stat s; return stat(f, &s) ? -1 : (long)s.st_size; }
int main(int c, char **v) {
  DvrAgendamento a; DvrGravacao g[4]; char cmd[1500]; time_t t0 = 1700000000;
  (void)c; porta = v[1];
  dados_iniciar(getenv("NUVIO_DADOS")); dvr_definir_agora(relogio); dvr_definir_arquivo(endereco); dvr_definir_ocupado(cheio);
  dvr_definir_pasta(v[2]);
  a = roda("a.ts", t0, 600);   // caiu duas vezes: sem buraco e sem repetir
  assert(a.estado == DVR_AG_CONCLUIDO && dvr_listar_gravacoes(g, 4) == 1);
  snprintf(cmd, sizeof cmd, "curl -s http://127.0.0.1:%s/a.cru | cmp - '%s'", porta, g[0].arquivoLocal); assert(!system(cmd));
  a = roda("mestre.m3u8", t0 + 1000, 360);   // mais de 64 pedacos, um deles cortado na primeira vez
  assert(a.estado == DVR_AG_CONCLUIDO && dvr_listar_gravacoes(g, 4) == 2 && tamanho(g[1].arquivoLocal) == 90L * 40 * 188);
  a = roda("deslizante.m3u8", t0 + 2000, 8);   // o endereco segue ate o ao vivo: para no fim do trecho
  assert(a.estado == DVR_AG_CONCLUIDO && dvr_listar_gravacoes(g, 4) == 3 && tamanho(g[2].arquivoLocal) == 8L * 40 * 188);
  a = roda("chave.m3u8", t0 + 3000, 60); assert(a.estado == DVR_AG_ERRO && strstr(a.erroMsg, "formato"));
  a = roda("some.ts", t0 + 4000, 60); assert(a.estado == DVR_AG_ERRO && dvr_listar_gravacoes(g, 4) == 3);
  // antes de o programa acabar, e com a conta em uso, espera sem pedir nada
  qual = "a.cru"; pedidos = 0; rel = t0 + 5030;
  assert(dvr_guardar_arquivo("canal", "TNT", "b", t0 + 5000, t0 + 5060)); dvr_passo(); assert(um().estado == DVR_AG_PENDENTE && !pedidos);
  dvr_reiniciar_estado(); assert(um().doArquivo);   // sobrevive ao reinicio
  dvr_definir_agora(relogio); dvr_definir_arquivo(endereco); dvr_definir_ocupado(cheio); dvr_definir_pasta(v[2]);
  ocupado = 1; rel = t0 + 5200; dvr_passo(); assert(um().estado == DVR_AG_PENDENTE && !pedidos);
  ocupado = 0; rel += 20; dvr_passo(); assert(um().estado == DVR_AG_GRAVANDO && pedidos == 1);
  assert(dvr_cancelar("canal", t0 + 5000) && !dvr_agendado("canal", t0 + 5000));
  snprintf(cmd, sizeof cmd, "test -z \"$(ls '%s' | grep 1700005000)\"", v[2]); assert(!system(cmd));
  puts("dvr_arquivo: PASS");
  return 0;
}
