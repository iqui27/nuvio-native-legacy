// PROCURAR ATUALIZACAO NO VIDAA, sem rede.
//
// O defeito: o app hospedado nao consulta o GitHub, e o fio saia sem encerrar a
// consulta. "Procurando…" ficava ate fechar o app e o OK seguinte era ignorado.
//
//   bash tests/atualizacao_agenda.sh
#define NV_VIDAA
#define NV_VERSAO "1.6.6"
#include "../src/atualizacao.c"
#include "nvtmp.h"

static int falhas = 0;
#define CONFERE(c, ...) do { if (!(c)) { falhas++; printf("FALHA: " __VA_ARGS__); printf("\n"); } } while (0)

// O fio e destacado: espera a consulta encerrar, no maximo 2 s.
static void esperar(void) {
  int i;
  for (i = 0; i < 200 && atualizacao_busca() == ATUALIZACAO_BUSCA_PROCURANDO; i++) SDL_Delay(10);
}

int main(void) {
  int vez;
  for (vez = 1; vez <= 2; vez++) {   // a 2a: o OK seguinte nao pode ser ignorado
    atualizacao_procurar_agora();
    esperar();
    SDL_LockMutex(mtx);
    CONFERE(busca == ATUALIZACAO_BUSCA_EM_DIA, "vez %d: busca=%d, esperava EM_DIA", vez, busca);
    CONFERE(!emCurso, "vez %d: a consulta ficou em curso", vez);
    CONFERE(disparos == vez && consultas == vez, "vez %d: disparos=%d consultas=%d", vez, disparos, consultas);
    CONFERE(!ultFalhou && !manualPendente && !manualAchou, "vez %d: sobrou estado da consulta", vez);
    SDL_UnlockMutex(mtx);
  }
  if (falhas) { printf("atualizacao_vidaa: %d falha(s)\n", falhas); return 1; }
  printf("atualizacao_vidaa: ok\n");
  return 0;
}
