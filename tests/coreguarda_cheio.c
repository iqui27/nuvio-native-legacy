// Full TV storage, end to end (coreguarda.c + dados.c): crash dumps fill the
// disk; the start must still keep the preferred data folder. Run by
// tests/coreguarda.sh on a small tmpfs.
//   argv[1] = "sem": no early cleanup (the control: the folder is refused)
//   argv[1] = "cedo": coreguarda_limpar_cedo before dados_iniciar, as main.c
#define _DEFAULT_SOURCE
#include "coreguarda.h"
#include "dados.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(int argc, char **argv) {
  const char *preferida = getenv("NUVIO_DADOS");
  assert(argc == 2 && preferida && *preferida);
  coreguarda_bloquear();
  if (!strcmp(argv[1], "cedo")) coreguarda_limpar_cedo();
  dados_iniciar(NULL);
  if (!strcmp(argv[1], "cedo")) {
    coreguarda_limpar();
    assert(!strcmp(dados_dir(), preferida));
    printf("[coreguard] full storage: preferred data folder kept\n");
  } else {
    assert(strcmp(dados_dir(), preferida));
    printf("[coreguard] full storage, no early cleanup: preferred data folder refused\n");
  }
  fflush(stdout);
  return 0;
}
