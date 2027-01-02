#ifndef NV_MDBIMPORT_H
#define NV_MDBIMPORT_H

#include "mdblist_sync.h"

typedef enum { MDB_FONTE_MDBLIST, MDB_FONTE_WETRAKR } MdbFonte;
// Suporte do adaptador, independente de haver credencial na sessao.
typedef enum { MDB_DESCONHECIDO, MDB_SUPORTADO } MdbSuporte;
typedef struct {
  MdbSuporte autorizacao, biblioteca, retomada, escrita;
} MdbCapacidades;
MdbCapacidades mdbimport_capacidades(MdbFonte fonte);

typedef struct {
  MdbLeitura tipo;
  MdbMidia midia;
  MdbIds ids; // Chave local IMDb do titulo, inclusive para episodios.
  int temporada, episodio;
  int valor; // 1 = salvo, ou progresso em centesimos de %. 0 = removido localmente.
} MdbRegistro;

// Um item de GET /sync/tracking/planning/all?compact=true (https://api.wetrakr.com/#/sync/tracking-list).
// Conversao offline para a futura previa. Retorna 0 sem alterar out se o item
// nao identificar um titulo salvo. Nao usa a sessao MDBList.
struct AioJsonNode;
int mdbimport_wetrakr_planejado(const struct AioJsonNode *item, MdbRegistro *out);

// Snapshot exclusivo do chamador, sem estado global. Serializar com as
// alteracoes locais. Ao trocar conta/perfil ou desconectar, descartar o lote.
typedef struct {
  unsigned long long geracao; // Capturada ao montar o snapshot local.
  MdbRegistro *itens;
  size_t total, capacidade;
} MdbSnapshot;

typedef struct {
  MdbRegistro remoto;
  int anterior; // -1 = ausente. Qualquer outro valor divergente e conflito.
  int ambiguo;  // Dois valores remotos para a mesma chave. Exige nova leitura.
} MdbMudanca;

typedef struct {
  MdbMudanca *itens;
  size_t capacidade;
  size_t total, ignorados, repetidos, conflitos;
  unsigned long long geracao;
  MdbFonte fonte;
} MdbPrevia;

// Transporte injetado, sem credenciais ou sessao MDBList. geracao retorna
// zero ao desconectar e muda com a conta/perfil. ler faz GET no caminho
// indicado, acrescentando after (opaco, codificado na URL) se nao for NULL.
// Em sucesso entrega JSON alocado com malloc e X-Pagination-Next em cursor
// (vazio ao terminar, rejeitar truncamento). O importador libera o JSON.
typedef struct {
  void *contexto;
  unsigned long long (*geracao)(void *contexto);
  MdbResultado (*ler)(void *contexto, unsigned long long geracao, const char *caminho,
                      const char *after, MdbPagina *pagina);
} WeTrakrCliente;

// Worker bloqueante, somente previa. Snapshot da sessao WeTrakr.
MdbResultado mdbimport_wetrakr_planning(const WeTrakrCliente *cliente,
                                        const MdbSnapshot *local, MdbPrevia *out);

// Le playing/movies e playing/episodes (ate 64 paginas por rota) em um
// unico lote. Somente percentuais para comparacao, sem gravar posicoes.
MdbResultado mdbimport_wetrakr_retomadas(const WeTrakrCliente *cliente,
                                         const MdbSnapshot *local, MdbPrevia *out);

// Uma pagina validada por mdblist_sync_ler por vez. O cursor continua com
// o chamador. So consumir a previa em MDB_OK. Ausencias nunca apagam dados.
MdbEstado mdbimport_prever(MdbFonte fonte, unsigned long long geracao, MdbLeitura tipo,
                            const MdbPagina *pagina, const MdbSnapshot *local, MdbPrevia *out);
// Worker bloqueante. A capacidade deve comportar todos os titulos distintos,
// inclusive os ja salvos. Em erro, previa vazia e buffer do chamador intacto.
// MDB_CHEIO ao exceder os limites, MDB_FORMATO para ciclo de cursores.
#define MDB_IMPORT_MAX_PAGINAS 64
#define MDB_IMPORT_MAX_ITENS 4096
MdbResultado mdbimport_watchlist(MdbFonte fonte, unsigned long long geracao,
                                  const MdbSnapshot *local, MdbPrevia *out);

// Consulta cancelado antes de cada leitura. Se retornar verdadeiro,
// interrompe com MDB_SESSAO, sem publicar o lote parcial.
MdbResultado mdbimport_watchlist_cancelavel(MdbFonte fonte, unsigned long long geracao,
                                            const MdbSnapshot *local, MdbPrevia *out,
                                            int (*cancelado)(void));

// Le todas as retomadas em uma unica resposta, com as mesmas garantias
// de capacidade e publicacao da watchlist. Cada episodio tem chave propria.
MdbResultado mdbimport_retomadas(MdbFonte fonte, unsigned long long geracao,
                                  const MdbSnapshot *local, MdbPrevia *out);

// Apenas MDBList. Aplica somente ao snapshot em memoria. Confirmar cada conflito explicitamente.
// Repeticao devolve MDB_DUPLICADO. Edicao desde a previa exige nova previa.
MdbEstado mdbimport_aplicar(const MdbPrevia *previa, size_t indice, int aceitarConflito,
                             MdbSnapshot *local);
#endif
