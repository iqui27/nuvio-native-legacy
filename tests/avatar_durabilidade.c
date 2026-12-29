// Interrompe a sincronização da receita avulsa e do lote de dois perfis.
// O diretório inteiro é uma instalação fictícia criada pelo script de teste.
#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

static const char *falhar;
static int encontrou;
static int fsyncTeste(int fd) {
  struct stat aberto, alvo;
  if (falhar && fstat(fd, &aberto) == 0 && stat(falhar, &alvo) == 0 &&
      aberto.st_ino == alvo.st_ino && aberto.st_dev == alvo.st_dev) {
    encontrou++;
    errno = EIO;
    return -1;
  }
  return fsync(fd);
}

#define fsync fsyncTeste
#include "../src/dados.c"
#undef fsync

static void conferir(const char *nome, const char *esperado) {
  char *texto = dados_ler(nome);
  assert(texto && !strcmp(texto, esperado));
  free(texto);
}

int main(int argc, char **argv) {
  const char *nome = "avatar-v1-0123456789abcdef-p2.txt";
  const char *outraReceita = "avatar-v1-0123456789abcdef-p3.txt";
  const DadosGravacao lote[] = {{nome, "nova"}, {outraReceita, "feito"}};
  assert(argc == 2 && !setenv("NUVIO_DADOS", argv[1], 1));
  dados_iniciar(argv[1]);
  assert(!strcmp(dados_dir(), argv[1]));
  assert(dados_gravar(nome, "anterior") && dados_gravar(outraReceita, "pendente"));
  for (int par = 0; par <= 1; par++) {
    for (int i = 0; i < 2; i++) {
      char caminho[1024];
      int n = snprintf(caminho, sizeof caminho, "%s/%s.tmp", dados_dir(), lote[i].nome);
      assert(n > 0 && (size_t)n < sizeof caminho);
      encontrou = 0;
      falhar = caminho;
      int ok = par ? dados_gravar_lote(lote, 2) : dados_gravar(lote[i].nome, lote[i].conteudo);
      falhar = NULL;
      assert(!ok && encontrou);
      conferir(nome, "anterior");
      conferir(outraReceita, "pendente");
    }
  }
  assert(dados_gravar_lote(lote, 2));
  conferir(nome, "nova");
  conferir(outraReceita, "feito");
  puts("avatar_durabilidade: avatares preservados nas quatro falhas de fsync");
  return 0;
}
