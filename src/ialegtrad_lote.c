#include "ialegtrad_lote.h"
#include <stdlib.h>
#include <string.h>

void ialegtrad_liberar_lote(IaLegTradLote *lote) {
  if (!lote) return;
  legenda_documento_liberar(lote->original);
  free(lote->cues);
  free(lote->traduzido);
  *lote = (IaLegTradLote){0};
}

static int mesmaBase(const IaLegTradLote *lote, unsigned geracao,
                     const LegendaDocumentoInfo *nova) {
  if (!geracao || !nova->identidade[0] || !nova->idioma[0]) return 0;
  if (!lote->original) return 1;
  const LegendaDocumentoInfo *atual = legenda_documento_info(lote->original);
  return geracao == lote->geracao && atual->sessao == nova->sessao &&
         !strcmp(atual->identidade, nova->identidade) &&
         !strcmp(atual->origem, nova->origem) && !strcmp(atual->idioma, nova->idioma);
}

int ialegtrad_mesclar(IaLegTradLote *lote, unsigned geracao, LegendaDocumento *captura) {
  if (!lote || !captura || !mesmaBase(lote, geracao, legenda_documento_info(captura))) return 0;
  int n;
  const LegendaCue *novas = legenda_documento_dados(captura, &n);
  if (n < lote->n) return 0;
  const LegendaCue *antigas = legenda_documento_dados(lote->original, NULL);
  IaLegTradLote novo = {.geracao = geracao, .n = n};
  novo.cues = malloc((size_t)n * sizeof *novo.cues);
  novo.traduzido = calloc((size_t)n, sizeof *novo.traduzido);
  if (!novo.cues || !novo.traduzido) goto erro;

  // As duas capturas estao ordenadas. Consumir cada ocorrencia uma unica
  // vez evita propagar a traducao para outra fala com o mesmo texto.
  int i = 0;
  for (int j = 0; j < n; j++) {
    novo.cues[j] = novas[j];
    if (i == lote->n || antigas[i].inicio != novas[j].inicio ||
        antigas[i].fim != novas[j].fim || strcmp(antigas[i].texto, novas[j].texto)) continue;
    if (lote->traduzido[i]) {
      novo.traduzido[j] = lote->traduzido[i];
      memcpy(novo.cues[j].texto, lote->cues[i].texto, sizeof novo.cues[j].texto);
    }
    i++;
  }
  if (i != lote->n) goto erro;
  novo.original = legenda_documento_reter(captura);
  ialegtrad_liberar_lote(lote);
  *lote = novo;
  return 1;

erro:
  ialegtrad_liberar_lote(&novo);
  return 0;
}
