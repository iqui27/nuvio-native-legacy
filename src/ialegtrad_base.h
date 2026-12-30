#ifndef NV_IALEGTRAD_BASE_H
#define NV_IALEGTRAD_BASE_H

#include "legendasui.h"
#include "ialegtrad_lote.h"

// Consulta local sobre a captura de legendasui_montar. Retorna um ponteiro
// emprestado ate a proxima captura ou NULL. Guarde o id, nunca o indice.
// Id e idioma explicitos sao restricoes, sem substituicao. Sem idioma,
// vale o da faixa escolhida ou ingles na busca automatica.
// A escolha nao autoriza envio nem implica suporte do motor ao par de idiomas.
const LegUiCand *ialegtrad_base(const LegUiCand *faixas, int n,
                              const char *id, const char *idioma);

// Antes de iniciar o mkvass, vincula a escolha ao dono do primeiro lote.
void ialegtrad_overlay(const VideoFaixa *faixa);

// Entre pedidos, fora do desenho. O chamador fornece a candidata ativa e
// a geracao que recebeu ao publicar essa faixa no overlay. O id escolhido
// e obrigatorio, o idioma opcional. Nao seleciona faixa nem envia texto.
int ialegtrad_capturar_embutida(IaLegTradLote *lote, uint64_t sessao, unsigned geracao,
                               const LegUiCand *ativa, const char *id, const char *idioma);

#endif
