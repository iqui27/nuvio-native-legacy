// TASK-238: dados_gravar/ler/apagar nunca escapam do diretorio de dados.
//
// Antes do reparo este teste FALHAVA: dados_gravar("../escape1.txt") criava
// o arquivo FORA do dir (o pai do .nuvio) — o confinamento so existia no
// diario de lote, nao no caminho avulso. O reparo valida o nome em
// dados_caminho, ponto unico de composicao.
//
// Roda com HOME isolado em tmp; nao toca no diretorio real.
#include "../src/dados.h"
#include "nvtmp.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

static int falhas;
static void ok(int cond, const char *o) {
  printf("  %-52s %s\n", o, cond ? "ok" : "FALHOU");
  if (!cond) falhas++;
}
static int existe(const char *p) { struct stat st; return stat(p, &st) == 0; }

int main(void) {
  char home[448], absoluto[600];
  nvt_set(home, sizeof home, "/nuvio-dados-trav-XXXXXX");
  assert(mkdtemp(home));
  snprintf(absoluto, sizeof absoluto, "%s/abs-nao-pode.txt", home);
  assert(!setenv("HOME", home, 1));
  unsetenv("NUVIO_DADOS");
  dados_iniciar(NULL);
  printf("dir de dados: %s (HOME=%s)\n", dados_dir(), home);

  // nomes legitimos seguem funcionando
  ok(dados_gravar("normal.txt", "x") == 1, "nome normal grava");
  ok(dados_gravar("progresso.txt", "x") == 1, "progresso.txt (duravel) grava");
  ok(dados_gravar("epg-conta-1-0000000f-p1.xml", "x") == 1, "nome com hifens grava");
  ok(dados_gravar("..literal.txt", "x") == 1, "nome com prefixo de pontos grava");

  // traversal: nada grava, nada aparece fora
  ok(!dados_gravar("../escape1.txt", "x"), "../ rejeitado na gravacao");
  ok(!dados_gravar("../../escape2.txt", "x"), "../../ rejeitado");
  ok(!dados_gravar(absoluto, "x"), "caminho absoluto rejeitado");
  // subdiretorio legitimo e aceito pela validacao (quem usa cria o dir —
  // atualizacao/ e tendencia/ ja fazem isso); o que nao pode e escapar.
  { char dst[600];
    ok(dados_caminho(dst, sizeof dst, "atualizacao/Nuvio-2.0.8.apk") != NULL,
       "subdiretorio de atualizacao aceito (chamador legitimo)");
    ok(dados_caminho(dst, sizeof dst, "tendencia/hoje.txt") != NULL,
       "subdiretorio de tendencia aceito (chamador legitimo)");
    ok(!dados_caminho(dst, sizeof dst, "a/../b"), "componente .. no meio rejeitado");
    ok(!dados_caminho(dst, sizeof dst, "a//b"), "componente vazio rejeitado");
    ok(!dados_caminho(dst, sizeof dst, "/abs/x"), "barra inicial rejeitada"); }
  ok(!dados_gravar("a\\b.txt", "x"), "barra invertida rejeitada");
  ok(!dados_gravar(".", "x") && !dados_gravar("..", "x"), ". e .. rejeitados");
  ok(!dados_gravar("com\x01" "controle.txt", "x"), "caractere de controle rejeitado");

  { char alvo[600];
    snprintf(alvo, sizeof alvo, "%s/escape1.txt", home);   // pai do .nuvio
    ok(!existe(alvo), "nenhum arquivo fora do diretorio de dados");
    ok(!existe(absoluto), "nenhum arquivo absoluto criado"); }

  // leitura e remocao tambem confinadas
  ok(!dados_ler("../escape1.txt"), "../ nao le fora");
  ok(!dados_apagar("../vitima.txt"), "../ nao apaga fora");
  { char vitima[600]; FILE *f;
    snprintf(vitima, sizeof vitima, "%s/vitima.txt", home);
    f = fopen(vitima, "w"); assert(f && !fclose(f));
    dados_apagar("../vitima.txt");
    ok(existe(vitima), "arquivo irmao do dir de dados sobrevive ao apagar"); }

  // dados_caminho devolve NULL para hostil
  { char dst[600];
    ok(!dados_caminho(dst, sizeof dst, "../x"), "dados_caminho devolve NULL com ../");
    ok(dados_caminho(dst, sizeof dst, "normal.txt") != NULL, "dados_caminho aceita normal"); }

  if (falhas) { printf("%d FALHAS\n", falhas); return 1; }
  puts("dados traversal: PASS");
  return 0;
}
