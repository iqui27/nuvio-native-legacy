#ifndef NV_MDBPREVIA_H
#define NV_MDBPREVIA_H

#include "mdbimport.h"

// Fio principal. Copia somente os Salvos locais e inicia uma leitura de
// watchlist em segundo plano. Uma previa por vez, sem aplicar nem gravar.
MdbEstado mdbprevia_iniciar(void);

// Mesma fila e ciclo de vida. Copia o progresso do perfil ativo no fio
// principal e compara com /sync/playback em segundo plano.
MdbEstado mdbprevia_iniciar_retomadas(void);

// MDB_AGUARDAR enquanto o worker roda, MDB_SESSAO se a fonte local mudou.
// Em MDB_OK, ponteiro emprestado ate descartar ou mudar lista/sessao.
// Consultar de novo antes de usar em outro quadro.
MdbResultado mdbprevia_ler(const MdbPrevia **saida);

// Liberar tambem ao sair da tela. Interrompe a paginacao entre leituras.
// Nao espera a rede. Enquanto o pedido
// descartado termina, uma nova tentativa recebe MDB_OCUPADO.
void mdbprevia_descartar(void);

#endif
