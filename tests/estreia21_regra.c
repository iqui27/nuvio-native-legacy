// Arranque, interrupções, troca da conta e reutilização de vaga. Sem SDL.
#include "dados.h"
#include "estreia21_regra.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static char arquivo[128], filme[16];
static int leituraFalha, escritaFalha, gravacoes;

char *dados_ler_estado(const char *nome, DadosLerEstado *estado) {
  int doFilme = !strcmp(nome, "estreia-21-filme.txt");
  assert(doFilme || !strcmp(nome, "estreia-21.txt"));
  if (doFilme) {
    *estado = leituraFalha ? DADOS_LER_ERRO : filme[0] ? DADOS_LER_OK : DADOS_LER_AUSENTE;
    return *estado == DADOS_LER_OK ? strdup(filme) : NULL;
  }
  *estado = leituraFalha ? DADOS_LER_ERRO : arquivo[0] ? DADOS_LER_OK : DADOS_LER_AUSENTE;
  return *estado == DADOS_LER_OK ? strdup(arquivo) : NULL;
}
int dados_gravar(const char *nome, const char *s) {
  if (!strcmp(nome, "estreia-21-filme.txt")) {
    if (escritaFalha) return 0;
    snprintf(filme, sizeof filme, "%s", s);
    return 1;
  }
  assert(!strcmp(nome, "estreia-21.txt"));
  if (escritaFalha) return 0;
  assert(strlen(s) < sizeof arquivo);
  snprintf(arquivo, sizeof arquivo, "%s", s);
  gravacoes++;
  return 1;
}

int dados_gravar_lote(const DadosGravacao *g, int n) {
  assert(n == 2 && !strcmp(g[0].conteudo, "avatar"));
  return dados_gravar(g[1].nome, g[1].conteudo);
}

int main(void) {
  DadosGravacao avatar = {"avatar-v1-0123456789abcdef-p8.txt", "avatar"};
  const char *a = "usuario-ficticio", *b = "outra-conta";
  e21_registro_iniciar(0, 0, "");
  assert(gravacoes == 1 && e21_registro_login());
  assert(!e21_registro_perfil("", 1, 1));
  assert(!e21_registro_perfil(a, 0, 1) && !e21_registro_perfil(a, 9, 255));
  // Saiu depois de autorizar a conta, antes de terminar na TV.
  e21_registro_iniciar(1, 3, a);
  assert(e21_registro_perfil(a, 2, 3) == E21_INSTALACAO);
  escritaFalha = 1;
  assert(!e21_registro_concluir(a, 2, NULL));
  escritaFalha = 0;
  e21_registro_iniciar(1, 3, a);
  assert(e21_registro_perfil(a, 2, 3) == E21_INSTALACAO);
  assert(e21_registro_concluir(a, 2, NULL));
  e21_registro_iniciar(1, 3, a);
  assert(!e21_registro_login() && !e21_registro_perfil(a, 1, 3));

  arquivo[0] = 0;
  e21_registro_iniciar(1, 131, a);
  assert(!e21_registro_login() && !strstr(arquivo, a));
  assert(e21_registro_perfil(a, 8, 255) == E21_ATUALIZACAO);
  assert(!e21_registro_perfil(b, 8, 255) && !e21_registro_concluir(b, 8, NULL));
  assert(!e21_registro_perfil(a, 4, 255));  // criado após a atualização
  estreia21_esquecer_vaga(1, b);
  assert(e21_registro_perfil(a, 1, 131) == E21_ATUALIZACAO);
  estreia21_esquecer_vaga(1, a);
  assert(!e21_registro_perfil(a, 1, 131));  // nova pessoa no mesmo índice
  escritaFalha = 1;
  assert(!e21_registro_concluir(a, 8, &avatar));
  assert(e21_registro_perfil(a, 8, 131) == E21_ATUALIZACAO);
  escritaFalha = 0;
  assert(e21_registro_concluir(a, 8, &avatar));
  e21_registro_iniciar(1, 255, a);
  assert(!e21_registro_perfil(a, 8, 255) && !e21_registro_concluir(a, 8, NULL));
  assert(e21_registro_perfil(a, 2, 255) == E21_ATUALIZACAO);
  assert(e21_registro_concluir(a, 2, NULL));
  assert(!e21_registro_perfil(a, 1, 255));

  strcpy(arquivo, "interrompido");
  e21_registro_iniciar(1, 0, NULL);
  assert(e21_registro_perfil(a, 2, 3) == E21_ATUALIZACAO);
  assert(!e21_registro_perfil(b, 1, 3));
  int antes = gravacoes;
  leituraFalha = 1;
  e21_registro_iniciar(1, 3, a);
  assert(gravacoes == antes && !e21_registro_perfil(a, 1, 3));
  leituraFalha = 0;
  e21_registro_iniciar(1, 3, a);
  assert(e21_registro_perfil(a, 1, 3) == E21_ATUALIZACAO);
  for (unsigned vagas = 1; vagas <= 255; vagas++) {
    arquivo[0] = 0;
    e21_registro_iniciar(1, vagas, a);
    for (int i = 8; i >= 1; i--) {
      int presente = !!(vagas & (1u << (i - 1)));
      assert(!!e21_registro_perfil(a, i, vagas) == presente);
      assert(e21_registro_concluir(a, i, NULL) == presente);
      e21_registro_iniciar(1, vagas, a);
      assert(!e21_registro_perfil(a, i, vagas));
    }
  }
  // O filme de antes do perfil: uma vez por TV, em qualquer conta.
  arquivo[0] = filme[0] = 0;
  e21_registro_iniciar(0, 0, "");
  assert(!e21_filme_pendente());            // instalação nova: a página do login oferece
  arquivo[0] = 0;
  e21_registro_iniciar(1, 3, a);
  assert(e21_filme_pendente());
  e21_filme_abriu();
  assert(e21_filme_pendente());             // desligou a TV no meio
  e21_filme_abriu();
  assert(!e21_filme_pendente());            // a terceira nunca acontece
  filme[0] = 0;
  e21_filme_abriu(); e21_filme_visto();
  e21_registro_iniciar(1, 3, a);
  assert(!e21_filme_pendente());
  assert(e21_registro_perfil(a, 1, 3) == E21_ATUALIZACAO); // a revisão do perfil continua
  strcpy(filme, "lixo");
  assert(!e21_filme_pendente());
  filme[0] = 0; leituraFalha = 1;
  assert(!e21_filme_pendente());
  leituraFalha = 0;
  puts("estreia21_regra: instalação, retomada, falhas, contas e 255 combinações de perfis OK");
}
