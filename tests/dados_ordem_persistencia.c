// Ordem de escolha da pasta de dados (#1183): com a pasta do proprio app
// (dirArte) e o temp de desenvolvedor gravaveis ao mesmo tempo, a do app —
// armazenamento persistente canonico no webOS — tem de vencer. E com a do
// app inutilizavel, o temp segue como reserva. Antes da correcao o temp vinha
// antes e engolia a sessao a cada ciclo de desligar/ligar na TV.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

// Sem HOME nem NUVIO_DADOS: so restam dirArte e o temp na fila de candidatos.
static char *fixture_getenv(const char *name) {
  (void)name;
  return NULL;
}
#define getenv fixture_getenv
#include "../src/dados.c"
#undef getenv

int main(int argc, char **argv) {
  if (argc < 3) return 1;
  // argv[1] = dirArte (pasta ou, no caso da reserva, um ARQUIVO comum para a
  // sonda reprovar sem depender de permissoes — rodar como root ignoraria o
  // chmod). O temp vem de -DNV_DADOS_TEMP_DIR na compilacao.
  const char *arte = argv[1];
  dados_iniciar(arte);
  const char *escolhida = dados_dir();
  printf("[fixture] escolhida: %s\n", escolhida[0] ? escolhida : "(nenhuma)");

  if (!strcmp(argv[2], "espera-arte")) {
    if (!escolhida[0] || strcmp(escolhida, arte)) {
      fprintf(stderr, "FAIL: dirArte gravavel devia vencer o temp; veio '%s'\n", escolhida);
      return 1;
    }
    // E a gravacao tem de cair dentro dela de verdade.
    if (!dados_gravar("fixture-sessao.txt", "token\nrefresh\n0\n")) {
      fprintf(stderr, "FAIL: gravacao na pasta escolhida falhou\n");
      return 1;
    }
    char caminho[600];
    snprintf(caminho, sizeof caminho, "%s/fixture-sessao.txt", arte);
    FILE *f = fopen(caminho, "r");
    if (!f) {
      fprintf(stderr, "FAIL: arquivo nao apareceu dentro de dirArte\n");
      return 1;
    }
    fclose(f);
    puts("PASS dirArte vence o temp e recebe as gravacoes");
    return 0;
  }

  if (!strcmp(argv[2], "espera-temp")) {
    char esperado[600];
    snprintf(esperado, sizeof esperado, "%s/nuvio", NV_DADOS_TEMP_DIR);
    if (!escolhida[0] || strcmp(escolhida, esperado)) {
      fprintf(stderr, "FAIL: com dirArte inutilizavel o temp devia ser a reserva; veio '%s'\n", escolhida);
      return 1;
    }
    puts("PASS temp segue como reserva quando a pasta do app nao serve");
    return 0;
  }

  fprintf(stderr, "FAIL: modo desconhecido '%s'\n", argv[2]);
  return 1;
}
