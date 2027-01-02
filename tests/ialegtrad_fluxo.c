// #1538 — escolha de fluxo da traducao: posicao atual ou episodio inteiro.
// O modo episodio tem de pedir fala passada sem traducao mesmo com fala
// futura ainda pendente. Marcar o futuro como traduzido esconde o defeito:
// retomando em 30:00, voltar a 10:00 nao achava nada.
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

static int contem(const int *indices, int n, int alvo) {
  for (int i = 0; i < n; i++) if (indices[i] == alvo) return 1;
  return 0;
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
  assert(!contem(indices, n, 0) && !contem(indices, n, 1));
  puts("PASS: posicao atual nao pede falas que ja passaram");

  // Futuro continua sem traducao: o episodio inteiro mesmo assim pede o passado.
  ialegtrad_definir_fluxo(IALEGTRAD_FLUXO_EPISODIO);
  assert(ialegtrad_fluxo() == IALEGTRAD_FLUXO_EPISODIO);
  n = ialegtrad_planejar(&lote, 150.0, falas, indices);
  assert(contem(indices, n, 2) && contem(indices, n, 3));
  assert(contem(indices, n, 0) && contem(indices, n, 1));
  assert(n == 4);
  puts("PASS: episodio inteiro pede o passado com o futuro ainda pendente");

  // Retomada em 2:30 e volta a 0:10: o passado ja entrou na busca anterior.
  for (int i = 0; i < n; i++) lote.traduzido[indices[i]] = (unsigned short)(i + 1);
  n = ialegtrad_planejar(&lote, 10.0, falas, indices);
  assert(n == 0);
  puts("PASS: voltar ao trecho anterior encontra o que ja foi pedido");

  ialegtrad_definir_fluxo(IALEGTRAD_FLUXO_POSICAO);
  montar(&lote);
  n = ialegtrad_planejar(&lote, 150.0, falas, indices);
  assert(n == 2);
  assert(!contem(indices, n, 0) && !contem(indices, n, 1));
  puts("PASS: voltar a posicao atual deixa o trecho anterior de fora");

  ialegtrad_liberar_lote(&lote);
  puts("ialegtrad_fluxo: ok");
  return 0;
}
