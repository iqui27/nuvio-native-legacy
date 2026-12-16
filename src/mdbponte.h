// PONTE ENTRE OS GESTOS DO APP E O BACKEND mdblist_sync.h (#720/#762).
//
// O backend (OAuth PKCE, fila persistente, leituras paginadas) ja existia sem
// ninguem chamar fora dos testes. Este modulo e a ligacao ponta a ponta:
//
//   PUSH — tres origens, todas so ENFILEIRAM (nunca rede no fio da UI):
//     1. scrobble do player (start/pause/stop), nos mesmos pontos em que o
//        Trakt e o Simkl ja saem — mdbponte_scrobble;
//     2. "marcar como assistido" de titulo inteiro ou lote de episodios, pelo
//        ouvinte visto_ao_marcar (o mesmo que Farol e watch_state usam) —
//        cobre o olho do menu, o "Ja assisti" e a folha de episodios;
//     3. watchlist: salvar/tirar dos Salvos com destino remoto, pelo ouvinte
//        salvos_ao_definir — o gesto local vale para todos os rastreadores
//        ligados ao mesmo tempo, como a issue #720 pede.
//   DRAIN — um fio de baixa prioridade esvazia a fila persistente com
//     mdblist_sync_enviar ate MDB_VAZIO (ou freio de rede/backoff), acordado
//     a cada enfileiramento e num passo de 60 s;
//   PULL — a cada 6 h por perfil, snapshot de /sync/watched (sem `since`,
//     paginado pelo cursor) aplicado ao estado local: filmes entram no
//     historico do catalogo como o pull do Trakt ja faz, episodios entram
//     por vistoep_fonte — o juiz de desmarcacoes (vistonao.h) decide o que
//     entra, entao a desmarcacao da pessoa nunca e ressuscitada por um
//     visto remoto mais velho. O pull e so ADITIVO: remover visto na TV
//     sai pelo push; remover visto no site nao desmarca aqui (mesma
//     semantica do pull do Trakt).
//
// Autenticacao: a apikey da conta (Ajustes > Integracoes > MDBList) ja chega
// ao backend por sync.c e basta para leitura e escrita. O OAuth PKCE do
// backend fica para um passo seguinte, com tela de pareamento propria.
#ifndef NV_MDBPONTE_H
#define NV_MDBPONTE_H

#include "catalogo.h"

// Registra os ouvintes e garante o fio de drenagem. Idempotente e barato;
// chamado por sync_abrir_sessao (sync.c) a cada abertura de sessao.
void mdbponte_iniciar(void);

// Scrobble do player, nos mesmos pontos de trakt/simkl. `evento` e SCR_EV_*
// de traktscrobble.h; `id` e "tt123" (filme) ou "tt123:T:E" (episodio), como
// o player ja monta para o Simkl; pos/dur em segundos. So enfileira.
void mdbponte_scrobble(int evento, const char *id, const CatItem *ci,
                       double posSeg, double durSeg);

// Acorda o fio de drenagem antes do passo de 60 s (uso de teste e do push).
void mdbponte_kick(void);

#ifdef NV_MDBLIST_TESTE
// Drenagem e pull sincronos, no fio do chamador, para o harness nao depender
// de temporizacao. Devolve o estado do ultimo envio (MDB_VAZIO = fila limpa).
int mdbponte_teste_drenar(void);
int mdbponte_teste_puxar(void);
#endif

#endif
