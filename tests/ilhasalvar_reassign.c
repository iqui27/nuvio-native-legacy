// Prova offline da reassinatura da fila remota de Salvos: uma falha de
// gravacao nao pode deixar a memoria migrada enquanto o disco continua com a
// assinatura antiga, senao a proxima tentativa nao encontra mais o que migrar.
#include "ilhasalvar.h"
#include "ajustes.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define SIG_A "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa"
#define SIG_B "bbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbb"

static char filaDisco[8192];
static int temFilaDisco;
static int falharGravacaoFila;

const char *dados_dir(void) { return "/mem"; }

char *dados_ler(const char *nome) {
  if (!strcmp(nome, "salvar-fila-remota.txt") && temFilaDisco)
    return strdup(filaDisco);
  return NULL;
}

int dados_gravar(const char *nome, const char *conteudo) {
  if (!strcmp(nome, "salvar-fila-remota.txt")) {
    if (falharGravacaoFila) return 0;
    snprintf(filaDisco, sizeof filaDisco, "%s", conteudo ? conteudo : "");
    temFilaDisco = 1;
    return 1;
  }
  return 1;
}

int dados_apagar(const char *nome) {
  if (!strcmp(nome, "salvar-fila-remota.txt")) {
    filaDisco[0] = 0;
    temFilaDisco = 0;
  }
  return 1;
}

void salvos_id_titulo(const char *id, char *out, size_t tam) {
  snprintf(out, tam, "%s", id ? id : "");
}

int salvos_mesmo_titulo(const char *a, const char *b) {
  return a && b && !strcmp(a, b);
}

static void preparar(void) {
  snprintf(filaDisco, sizeof filaDisco, "1\t1\ttt12345\tmovie\t1\t%s\n", SIG_A);
  temFilaDisco = 1;
  falharGravacaoFila = 0;
  ilhasalvar_abrir_sessao();
}

int main(void) {
  int r1, r2;

  preparar();
  falharGravacaoFila = 1;
  r1 = ilhasalvar_remoto_reassinar_hashes(1, AJ_SALVOS_TRAKT, SIG_A, SIG_B);
  printf("primeira tentativa com gravacao falhando: retorno=%d\n", r1);
  if (r1 != -1) {
    printf("FALHA: esperava -1 na falha de gravacao\n");
    return 1;
  }
  if (!strstr(filaDisco, SIG_A) || strstr(filaDisco, SIG_B)) {
    printf("FALHA: a gravacao falhada alterou o disco\n");
    return 1;
  }

  falharGravacaoFila = 0;
  r2 = ilhasalvar_remoto_reassinar_hashes(1, AJ_SALVOS_TRAKT, SIG_A, SIG_B);
  printf("segunda tentativa com disco recuperado: retorno=%d\n", r2);
  if (r2 != 1) {
    printf("FALHA: a tentativa nao reaplicou a migracao pendente (retorno=%d)\n", r2);
    return 1;
  }
  if (!strstr(filaDisco, SIG_B) || strstr(filaDisco, SIG_A)) {
    printf("FALHA: a fila em disco nao ficou assinada com a credencial nova\n");
    return 1;
  }

  // Simula o arranque seguinte: a fila carregada do disco ja esta assinada com
  // a credencial nova; nao resta nada assinado com a antiga para migrar.
  ilhasalvar_abrir_sessao();
  if (ilhasalvar_remoto_reassinar_hashes(1, AJ_SALVOS_TRAKT, SIG_A, SIG_B) != 0) {
    printf("FALHA: apos recarregar a fila migrada ainda havia assinatura antiga\n");
    return 1;
  }

  printf("ilhasalvar_reassign: OK\n");
  return 0;
}
