#ifndef NV_MDBLIST_SYNC_H
#define NV_MDBLIST_SYNC_H

#include <stddef.h>
#include <stdint.h>

#define MDB_DATA_TAM 48
#define MDB_CURSOR_TAM 513
#define MDB_FILA_MAX 256

typedef enum {
  MDB_OK = 0, MDB_INVALIDO, MDB_SESSAO, MDB_SEM_CREDENCIAL, MDB_OCUPADO,
  MDB_VAZIO, MDB_DUPLICADO, MDB_CHEIO, MDB_DISCO, MDB_REDE, MDB_HTTP,
  MDB_FORMATO, MDB_AGUARDAR, MDB_RECUSADO
} MdbEstado;

typedef struct {
  MdbEstado estado;
  int http;                 // 0 se a chamada nao recebeu resposta HTTP.
  long long tentar_em;      // segundos Unix, quando MDB_AGUARDAR.
} MdbResultado;

typedef enum { MDB_FILME, MDB_SERIE, MDB_TEMPORADA, MDB_EPISODIO, MDB_EPISODIO_ID } MdbMidia;
typedef enum {
  MDB_MARCAR_VISTO, MDB_REMOVER_VISTO, MDB_MARCAR_DROPPED, MDB_REMOVER_DROPPED,
  MDB_ADD_WATCHLIST, MDB_REMOVER_WATCHLIST, MDB_SCROBBLE_START,
  MDB_SCROBBLE_PAUSE, MDB_SCROBBLE_STOP
} MdbOperacao;

typedef struct {
  char imdb[24];
  int64_t tmdb, tvdb, kitsu; // 0 = ausente.
} MdbIds;

typedef struct {
  MdbOperacao operacao;
  MdbMidia midia;
  MdbIds ids;               // IDs da serie para temporada/episodio numerado.
  int temporada, episodio;  // temporada 0 = especiais. Episodio comeca em 1.
  unsigned progresso;       // centesimos de porcentagem, 0 a 10000.
  char quando[MDB_DATA_TAM]; // ISO 8601 obrigatorio para visto e dropped.
} MdbEvento;

typedef struct {
  // Campos ausentes ou null ficam vazios. server_time e o cursor do servidor.
  char watchlisted_at[MDB_DATA_TAM], watched_at[MDB_DATA_TAM];
  char season_watched_at[MDB_DATA_TAM], episode_watched_at[MDB_DATA_TAM];
  char watched_removed_at[MDB_DATA_TAM], season_watched_removed_at[MDB_DATA_TAM];
  char episode_watched_removed_at[MDB_DATA_TAM], rated_at[MDB_DATA_TAM];
  char collected_at[MDB_DATA_TAM], dropped_at[MDB_DATA_TAM];
  char paused_at[MDB_DATA_TAM], episode_paused_at[MDB_DATA_TAM];
  char list_updated_at[MDB_DATA_TAM], external_lists_updated_at[MDB_DATA_TAM];
  char commented_at[MDB_DATA_TAM], journal_at[MDB_DATA_TAM], server_time[MDB_DATA_TAM];
} MdbAtividades;

typedef enum { MDB_LE_WATCHED, MDB_LE_DROPPED, MDB_LE_WATCHLIST, MDB_LE_PLAYBACK } MdbLeitura;
typedef struct {
  char *json;                  // pagina validada, com os IDs e metadados do servidor.
  char cursor[MDB_CURSOR_TAM]; // vazio se esgotou. Passar como cursor na proxima pagina.
} MdbPagina;

// Chamadas com rede bloqueiam. Executar em worker. Passar a geracao capturada
// quando o trabalho nasceu e a sessao do app ao abrir o contexto. O backend
// aceita uma operacao HTTP em voo por contexto e cancela no perfil seguinte.
// Antes de aplicar um pull em outro fio, conferir a sessao capturada de novo.
// NULL/0 fecha o contexto em memoria; logout tambem remove o diario e tokens.
unsigned long long mdblist_sync_contexto(const char *conta, int perfil, uint64_t sessao);
unsigned long long mdblist_sync_geracao(void);
// Zero se a lista local pertence a outro perfil ou a sessao expirou.
unsigned long long mdblist_sync_geracao_perfil(int perfil);
void mdblist_sync_logout(void);
// Chave da conta/perfil (vazia remove); o Bearer do perfil tem precedencia.
// Se a chave efetiva mudar, recapturar a geracao antes de despachar trabalho.
MdbResultado mdblist_sync_apikey(unsigned long long ger, const char *chave);

MdbResultado mdblist_sync_atividades(unsigned long long ger, MdbAtividades *out);
// since so em watched/dropped. Em watched filtra pela data da reproducao e
// nao traz remocoes. Para reconciliar remocoes, pedir snapshot sem since.
// Limite 0 usa o padrao. Playback nao tem parametros. Limpar a pagina apos uso.
MdbResultado mdblist_sync_ler(unsigned long long ger, MdbLeitura tipo, const char *since,
                             const char *cursor, unsigned limite, MdbPagina *out);
void mdblist_pagina_limpar(MdbPagina *out);

// FIFO persistente. Enfileirar grava antes de retornar. Enviar tenta um item;
// o worker chamador pode drenar ate MDB_VAZIO ou o proximo freio. Retries
// de visto preservam watched_at. Scrobbles tem entrega de pelo menos uma vez
// quando a resposta do servidor se perde.
MdbResultado mdblist_sync_enfileirar(unsigned long long ger, const MdbEvento *evento);
MdbResultado mdblist_sync_enviar(unsigned long long ger);

// OAuth Public PKCE S256. URL de autorizacao para abrir no navegador, verifier
// privado em memoria. O callback entrega code/state ja decodificados. O token
// fica no perfil e e renovado sob demanda (ou explicitamente). Logout limpa
// as credenciais locais. Revogar encerra o vinculo no MDBList.
int mdblist_pkce_desafio(const char *verifier, char out[44]);
MdbResultado mdblist_oauth_iniciar(unsigned long long ger, const char *cliente,
                                  const char *redirect, char *url, size_t tam);
MdbResultado mdblist_oauth_trocar_codigo(unsigned long long ger, const char *code,
                                        const char *state);
MdbResultado mdblist_oauth_renovar(unsigned long long ger);
MdbResultado mdblist_oauth_revogar(unsigned long long ger);
MdbResultado mdblist_oauth_introspectar(unsigned long long ger, int *ativo);

#ifdef NV_MDBLIST_TESTE
int mdblist_sync_teste_base(const char *base); // HTTP exclusivamente em 127.0.0.1.
#endif
#endif
