// #1538 — escolha de fluxo da traducao: posicao atual ou episodio inteiro.
// Falha enquanto o planejador so olha para a frente; passa quando o modo
// "episodio inteiro" traduz o que ficou para tras depois do trecho a frente.
#include "../src/ialegenda.c"
#include "../src/ialegtrad.c"
#include "ialegtrad_base.h"
#include "ialegtrad_lote.h"
#include <assert.h>

int farolconsent_llm_ativo(void) { return 1; }
const char *i18n(const char *s) { return s; }

static void montar(IaLegTradLote *lote) {
  static const char *corpo =
      "1\n00:00:10,000 --> 00:00:18,000\nHello early A\n\n"
      "2\n00:00:20,000 --> 00:00:28,000\nHello early B\n\n"
      "3\n00:02:30,000 --> 00:02:38,000\nHello ahead A\n\n"
      "4\n00:02:40,000 --> 00:02:48,000\nHello ahead B\n\n";
  LegendaDocumentoInfo info = {.sessao = 1, .identidade = "a1", .origem = "addon", .idioma = "en"};
  LegendaDocumento *doc = legenda_documento_criar(corpo, &info);
  assert(doc);
  memset(lote, 0, sizeof *lote);
  assert(ialegtrad_mesclar(lote, 1, doc));
  legenda_documento_liberar(doc);
  assert(lote->n == 4);
}

int main(void) {
  IaLegTradLote lote;
  IaLegFala falas[IALEG_MAX_FALAS];
  int indices[IALEG_MAX_FALAS];
  montar(&lote);

  assert(ialegtrad_fluxo() == IALEGTRAD_FLUXO_POSICAO);
  int n = ialegtrad_planejar(&lote, 150.0, falas, indices);
  assert(n == 2);
  assert(indices[0] == 2 && indices[1] == 3);
  lote.traduzido[2] = 1;
  lote.traduzido[3] = 2;
  n = ialegtrad_planejar(&lote, 150.0, falas, indices);
  assert(n == 0);
  puts("PASS: posicao atual nao pede falas que ja passaram");

  ialegtrad_definir_fluxo(IALEGTRAD_FLUXO_EPISODIO);
  assert(ialegtrad_fluxo() == IALEGTRAD_FLUXO_EPISODIO);
  n = ialegtrad_planejar(&lote, 150.0, falas, indices);
  assert(n == 2);
  assert(indices[0] == 0 && indices[1] == 1);
  assert(!strcmp(falas[0].texto, "Hello early A"));
  puts("PASS: episodio inteiro pede o que ficou para tras depois da frente");

  ialegtrad_definir_fluxo(IALEGTRAD_FLUXO_POSICAO);
  n = ialegtrad_planejar(&lote, 150.0, falas, indices);
  assert(n == 0);
  puts("PASS: voltar a posicao atual deixa o trecho anterior de fora");

  ialegtrad_liberar_lote(&lote);
  puts("ialegtrad_fluxo: ok");
  return 0;
}
