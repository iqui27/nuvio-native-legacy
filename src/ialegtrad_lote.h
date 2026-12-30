#ifndef NV_IALEGTRAD_LOTE_H
#define NV_IALEGTRAD_LOTE_H

#include "legenda.h"

// Estado local de uma selecao, inicializado com zero. O documento original
// fica retido para comparar falas mesmo depois da traducao em cues.
// A ordem de chegada segue ialegtrad: zero indica fala ainda sem traducao.
typedef struct {
  unsigned geracao;
  LegendaDocumento *original;
  LegendaCue *cues;
  unsigned short *traduzido;
  int n;
} IaLegTradLote;

// Recebe uma captura cumulativa emprestada. Preserva as traducoes se todas
// as falas anteriores ainda aparecem na mesma ordem relativa. Retorna zero
// sem alterar o lote em caso de erro, troca ou captura obsoleta.
// Uso serializado, entre pedidos (os indices podem mudar).
int ialegtrad_mesclar(IaLegTradLote *lote, unsigned geracao, LegendaDocumento *captura);
void ialegtrad_liberar_lote(IaLegTradLote *lote);

#endif
