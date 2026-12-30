#ifndef NV_IALEGTRAD_BASE_H
#define NV_IALEGTRAD_BASE_H

#include "legendasui.h"

// Consulta local sobre a captura de legendasui_montar. Retorna um ponteiro
// emprestado ate a proxima captura ou NULL. Guarde o id, nunca o indice.
// Id e idioma explicitos sao restricoes, sem substituicao. Sem idioma,
// vale o da faixa escolhida ou ingles na busca automatica.
// A escolha nao autoriza envio nem implica suporte do motor ao par de idiomas.
const LegUiCand *ialegtrad_base(const LegUiCand *faixas, int n,
                              const char *id, const char *idioma);

#endif
