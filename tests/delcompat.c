// Compatibilidade declarada: um leitor ANTIGO (diario.c de b55a947f, que so
// conhece diario-del-u*.txt) nao pode enviar as exclusoes locais novas.
// O cenario grava em disco, byte a byte, o layout que a versao nova produz:
//   diario-del-u<hex>-p1.txt     — tombstone de nuvem (ttnuvem)
//   diario-delloc-u<hex>-p1.txt  — tombstone local (ttlocal) — arquivo que o
//                                  leitor antigo nem conhece
// e mede o que o leitor expoe para upload: diario_nuvem_pendentes e
// diario_nuvem_apagados tem de cobrir APENAS ttnumvem.
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <assert.h>
#include "diario.h"

static struct { char nome[128]; char *txt; } memArqs[512];
static int nMemArqs;
char *dados_ler(const char *n) {
  for (int i = 0; i < nMemArqs; i++)
    if (!strcmp(memArqs[i].nome, n) && memArqs[i].txt) return strdup(memArqs[i].txt);
  return NULL;
}
int dados_gravar(const char *n, const char *c) {
  for (int i = 0; i < nMemArqs; i++) {
    if (!strcmp(memArqs[i].nome, n)) {
      free(memArqs[i].txt); memArqs[i].txt = strdup(c ? c : ""); return 1;
    }
  }
  if (nMemArqs < 512) {
    snprintf(memArqs[nMemArqs].nome, 128, "%s", n);
    memArqs[nMemArqs].txt = strdup(c ? c : "");
    nMemArqs++;
  }
  return 1;
}
int dados_apagar(const char *n) {
  for (int i = 0; i < nMemArqs; i++)
    if (!strcmp(memArqs[i].nome, n)) { free(memArqs[i].txt); memArqs[i].txt = NULL; memArqs[i].nome[0] = 0; return 1; }
  return 1;
}
int perfis_ativo(void) { return 1; }
extern long long diario_relogio_teste;

static void grava(const char *n, const char *c) { dados_gravar(n, c); }

int main(void) {
  diario_dono("compat-owner");
  // hex do dono: mesma funcao usada pelo nome dos arquivos — o dono e fixo,
  // entao o hex e deterministico nos dois binarios. Descobre-o pelo contrato:
  // os arquivos usam %08x do hash. O caminho honesto: deixar a propria
  // biblioteca gravar uma vez e ler o nome. Mas aqui o layout e INJETADO:
  // precisamos do hex — exposto via diario_dono_hash() em testes.
  extern unsigned diario_dono_hash(void);
  unsigned h = diario_dono_hash();
  char nome[128], corpo[512];

  // diario principal com duas entradas
  snprintf(nome, sizeof nome, "diario-u%08x-p1.txt", h);
  grava(nome, "# nuvio diario v1\n");

  // arquivo de nuvem: so o tombstone de nuvem
  snprintf(nome, sizeof nome, "diario-del-%08x-p1.txt", h);
  snprintf(corpo, sizeof corpo, "# nuvio diario del v1 dono=%08x\nttnuvem\t0\t0\t1790000001\n", h);
  grava(nome, corpo);

  // arquivo LOCAL (o que o leitor antigo nao conhece): tombstone local
  snprintf(nome, sizeof nome, "diario-delloc-%08x-p1.txt", h);
  snprintf(corpo, sizeof corpo, "# nuvio diario del v1 dono=%08x\nttlocal\t0\t0\t1790000002\n", h);
  grava(nome, corpo);

  diario_nuvem_definir(1, DIARIO_NUVEM_SIM);
  int pend = diario_nuvem_pendentes(1);
  DiarioEntrada lote[8];
  int ndel = diario_nuvem_apagados(1, lote, 8);
  printf("compat: pendentes=%d apagados-lote=%d", pend, ndel);
  int temLocal = 0, temNuvem = 0;
  for (int i = 0; i < ndel; i++) {
    if (!strcmp(lote[i].id, "ttlocal")) temLocal = 1;
    if (!strcmp(lote[i].id, "ttnuvem")) temNuvem = 1;
  }
  printf(" local-no-upload=%d nuvem-no-upload=%d\n", temLocal, temNuvem);
  if (temLocal) { printf("COMPAT-FALHOU: exclusao local subiria para a conta\n"); return 10; }
  if (!temNuvem) { printf("COMPAT-FALHOU: tombstone de nuvem legitimo nao sobe\n"); return 11; }
  printf("COMPAT-OK: leitor nao envia exclusoes locais; nuvem legitima preservada\n");
  return 0;
}
