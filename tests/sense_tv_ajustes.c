// Testes integrados de persistencia atomica em ajustes.c + streams.c + sensetv.c (Lote E).
#include "../src/ajustes.c"
#include "../src/senseacao.h"
#include "../src/sensetv.h"
#include "../src/streams.h"
#include "nvtmp.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static char *lerArquivo(const char *caminho) {
  FILE *f = fopen(caminho, "rb");
  long tam;
  char *buf;
  if (!f) return NULL;
  assert(fseek(f, 0, SEEK_END) == 0);
  tam = ftell(f);
  assert(tam >= 0);
  rewind(f);
  buf = malloc((size_t)tam + 1);
  assert(buf != NULL);
  if (tam > 0) assert(fread(buf, 1, (size_t)tam, f) == (size_t)tam);
  buf[tam] = 0;
  fclose(f);
  return buf;
}

static int valorNoArquivo(const char *caminho, const char *chave, int *out) {
  FILE *f = fopen(caminho, "r");
  char line[128], key[64];
  int v, achou = 0;
  if (!f) return 0;
  while (fgets(line, sizeof line, f)) {
    if (sscanf(line, "%63s %d", key, &v) == 2 && strcmp(key, chave) == 0) {
      *out = v;
      achou = 1;
    }
  }
  fclose(f);
  return achou;
}

static void testarDesfazerCor(const char *caminho, int tema, int indiceRapido) {
  SenseResposta *r = calloc(1, sizeof *r);
  int persistido;
  assert(r);
  r->nBlocos = 1;
  r->blocos[0].tipo = SENSE_B_ACAO;
  r->blocos[0].acaoTipo = SENSE_AC_MUDAR_AJUSTE;
  strcpy(r->blocos[0].acaoChave, "corDestaque");
  strcpy(r->blocos[0].acaoAlvo, "Branco");

  valor[AJ_TEMA] = tema;
  assert(gravar());
  assert(ajustes_rapido_cor_atual() == indiceRapido);
  assert(ajustes_rapido_cor_retrato() == tema);
  assert(senseacao_executar_acao(r) == 1 && r->undoDisponivel);
  assert(valorNoArquivo(caminho, "selected_theme", &persistido) && persistido == 0);
  assert(senseacao_desfazer() == 1);
  assert(ajustes_rapido_cor_retrato() == tema && ajustes_rapido_cor_atual() == indiceRapido);
  assert(valorNoArquivo(caminho, "selected_theme", &persistido) && persistido == tema);
  assert(temaEmReserva() == (tema == AJ_TEMA_SEGURO));
  assert(senseacao_desfazer() == 0);
  free(r);
}

int main(void) {
  char dir[NVT_MAX], txtPath[1060], tmpPath[1060];
  int thd = -1, dts = -1, dtshd = -1, eac3 = -1, ac3 = -1;
  SenseTvMatriz m;
  AjSensePacote pac;
  uint64_t g0, g1, g2;
  int v = -1;

  nvt_set(dir, sizeof dir, "/nuvio-sense-tv-aj-XXXXXX");
  assert(mkdtemp(dir) != NULL);
  setenv("NUVIO_DADOS", dir, 1);
  dados_iniciar(dir);
  ajustes_dir(dir);
  snprintf(txtPath, sizeof txtPath, "%s/ajustes.txt", dir);
  snprintf(tmpPath, sizeof tmpPath, "%s/ajustes.tmp", dir);

  assert(!ajustes_rapido_cor_definir(AJ_TEMA_SEGURO));
  testarDesfazerCor(txtPath, 16, 1);
  testarDesfazerCor(txtPath, AJ_TEMA_DINAMICA, -1);
  testarDesfazerCor(txtPath, AJ_TEMA_SEGURO, -1);

  // 1. Round-trip de stream_definir_audio_capacidades -> stream_audio_capacidades + sensetv_avaliar real
  stream_definir_tela(0, 0);
  stream_definir_decoder4k(1, 1, 1, 1);
  stream_definir_audio_capacidades(1, 0, 1, 1, 1);
  stream_audio_capacidades(&thd, &dts, &dtshd, &eac3, &ac3);
  assert(thd == 1 && dts == 0 && dtshd == 1 && eac3 == 1 && ac3 == 1);

  assert(valor[AJ_FONTE_HDR] == 0);
  assert(valor[AJ_FONTE_PRIORIDADE] == 0);
  assert(sensetv_avaliar(&m) == SENSE_TV_LINHAS_MAX);
  assert(m.pacote.n == 1 && m.pacote.itens[0].op == AJ_SENSE_OP_FONTE_HDR);
  assert(m.pacote.itens[0].antes == 0 && m.pacote.itens[0].depois == 2);
  assert(strcmp(ajustes_sense_op_rotulo(AJ_SENSE_OP_FONTE_HDR), "HDR e Dolby Vision") == 0);
  assert(strcmp(ajustes_sense_op_valor_nome(AJ_SENSE_OP_FONTE_HDR, 2), "Evitar") == 0);

  // Monta pacote completo com os dois ajustes atomicos para exercitar todo o contrato
  g0 = ajustes_sense_geracao();
  memset(&pac, 0, sizeof pac);
  pac.geracao = g0;
  pac.n = 2;
  pac.itens[0] = (AjSenseMudanca){ AJ_SENSE_OP_FONTE_HDR, 0, 2 };
  pac.itens[1] = (AjSenseMudanca){ AJ_SENSE_OP_FONTE_PRIORIDADE, 0, 2 };

  // 2. Validacoes estruturais + guardas
  {
    AjSensePacote bad = pac;
    bad.n = 2;
    bad.itens[1].op = AJ_SENSE_OP_FONTE_HDR; // duplicado
    assert(ajustes_sense_aplicar(&bad) == 0);

    bad = pac;
    bad.itens[0].depois = 9; // fora da faixa
    assert(ajustes_sense_aplicar(&bad) == 0);

    bad = pac;
    bad.itens[0].depois = bad.itens[0].antes; // no-op
    assert(ajustes_sense_aplicar(&bad) == 0);

    bad = pac;
    bad.geracao = g0 + 99; // obsoleta -> conflito (-1)
    assert(ajustes_sense_aplicar(&bad) == -1);
  }
  assert(ajustes_fonte_hdr() == 0 && ajustes_fonte_prioridade() == 0);

  // Guardas de seguranca: seguro, edPerfil, infantil, trava parental
  ajustes_teste_sense_seguro(1);
  assert(ajustes_sense_aplicar(&pac) == 0);
  ajustes_teste_sense_seguro(0);

  ajustes_teste_sense_edperfil(1);
  assert(ajustes_sense_aplicar(&pac) == 0);
  ajustes_teste_sense_edperfil(0);

  {
    const char *nomes[2] = { "Principal", "Kids" };
    int pins[2] = { 0, 0 };
    perfis_teste_definir(nomes, pins, 2, 1);
    assert(perfil_infantil_definir(1, 1) == 1);
    assert(ajustes_sense_aplicar(&pac) == 0);
    assert(perfil_ajustes_travar(1, 1) == 1);
    assert(ajustes_sense_aplicar(&pac) == 0);
    assert(perfil_ajustes_travar(1, 0) == 1);
    assert(perfil_infantil_definir(1, 0) == 1);
  }

  // 3. Falha injetada nas 3 etapas de gravacao (escrita=1, fechamento=2, rename=3)
  for (int etapa = 1; etapa <= 3; etapa++) {
    ajustes_teste_sense_falha_etapa(etapa);
    assert(ajustes_sense_aplicar(&pac) == 0);
    assert(ajustes_fonte_hdr() == 0 && ajustes_fonte_prioridade() == 0);
    assert(access(tmpPath, F_OK) != 0);
  }
  ajustes_teste_sense_falha_etapa(0);

  // 4. Aplicacao atomica persiste no disco e sobrevive a novo arranque
  assert(ajustes_sense_aplicar(&pac) == 1);
  g1 = ajustes_sense_geracao();
  assert(g1 > g0);
  assert(ajustes_fonte_hdr() == 2 && ajustes_fonte_prioridade() == 2);
  assert(valorNoArquivo(txtPath, "fonteHdrLocal", &v) && v == 2);
  assert(valorNoArquivo(txtPath, "fontePrioridadeLocal", &v) && v == 2);

  // Simula novo boot zerando RAM e recarregando do disco
  valor[AJ_FONTE_HDR] = 0;
  valor[AJ_FONTE_PRIORIDADE] = 0;
  ajustes_dir(dir);
  assert(ajustes_fonte_hdr() == 2 && ajustes_fonte_prioridade() == 2);
  assert(ajustes_sense_geracao() > g1);

  // 5. Mudanca em chave alheia ao pacote (AJ_VIDRO) NAO impede desfazer e sobrevive
  valor[AJ_VIDRO] = 1;
  assert(gravar() == 1);

  // Falha de disco no undo preserva RAM e disco intactos para tentar de novo
  {
    char *antesTxt = lerArquivo(txtPath);
    assert(antesTxt != NULL);
    ajustes_teste_sense_falha_etapa(2);
    assert(ajustes_sense_desfazer(&pac) == 0);
    assert(ajustes_fonte_hdr() == 2 && ajustes_fonte_prioridade() == 2);
    assert(valor[AJ_VIDRO] == 1);
    assert(access(tmpPath, F_OK) != 0);
    char *depoisTxt = lerArquivo(txtPath);
    assert(depoisTxt != NULL && strcmp(antesTxt, depoisTxt) == 0);
    free(antesTxt);
    free(depoisTxt);
    ajustes_teste_sense_falha_etapa(0);
  }

  // Undo atomico restaura as duas chaves e preserva AJ_VIDRO == 1
  assert(ajustes_sense_desfazer(&pac) == 1);
  g2 = ajustes_sense_geracao();
  assert(g2 > g1);
  assert(ajustes_fonte_hdr() == 0 && ajustes_fonte_prioridade() == 0);
  assert(valor[AJ_VIDRO] == 1);
  valor[AJ_VIDRO] = 0;
  ajustes_dir(dir);
  assert(ajustes_fonte_hdr() == 0 && ajustes_fonte_prioridade() == 0 && valor[AJ_VIDRO] == 1);

  // 6. Conflito no undo (-1): chave participante alterada externamente recusa todo o undo
  pac.geracao = ajustes_sense_geracao();
  assert(ajustes_sense_aplicar(&pac) == 1);
  valor[AJ_FONTE_HDR] = 1; // pessoa mudou manualmente apos aplicar
  assert(gravar() == 1);
  {
    char *antesTxt = lerArquivo(txtPath);
    assert(ajustes_sense_desfazer(&pac) == -1);
    assert(ajustes_fonte_hdr() == 1);
    assert(ajustes_fonte_prioridade() == 2); // segunda chave NAO foi parcialmente desfeita
    char *depoisTxt = lerArquivo(txtPath);
    assert(antesTxt && depoisTxt && strcmp(antesTxt, depoisTxt) == 0);
    free(antesTxt);
    free(depoisTxt);
  }

  printf("sense_tv (ajustes+streams): tudo ok\n");
  return 0;
}
