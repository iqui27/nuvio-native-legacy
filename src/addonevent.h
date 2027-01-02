// Eventos Stremio para addons: resources "player" e "library".
//
// Diferente do watch_state v2 (POST JSON com diario/retry), este protocolo e
// fire-and-forget: um GET por evento, ordenado por URL base do addon, sem
// persistir historico sensivel no aparelho. O modulo tambem le as declaracoes
// do manifesto para filtrar types/idPrefixes.
#ifndef NV_ADDONEVENT_H
#define NV_ADDONEVENT_H

#include <stddef.h>

#define AEV_PREF_MAX 8
#define AEV_PREF_TAM 24
#define AEV_ID_MAX   160
#define AEV_VIDEO_CHUNK 100

typedef struct {
  int presente;
  char tipos[192];                   // "|movie|series|", minusculo; vazio = todos
  char pref[AEV_PREF_MAX][AEV_PREF_TAM];
  int nPref;                         // 0 = todos os ids
} AevRecurso;

typedef struct {
  AevRecurso player;
  AevRecurso library;
} AevDecl;

enum {
  AEV_PLAYER_START = 1,
  AEV_PLAYER_PAUSE = 2,
  AEV_PLAYER_STOP  = 3
};

enum {
  AEV_LIBRARY_ADD = 1,
  AEV_LIBRARY_REMOVE = 2,
  AEV_LIBRARY_WATCHED = 3,
  AEV_LIBRARY_UNWATCHED = 4
};

typedef struct {
  const char *chave;
  const char *valor;
} AevPar;

// Leitura/filtragem do manifesto. Zerado = o addon nao recebe eventos.
void aev_decl_ler(const char *corpo, AevDecl *d);
int aev_decl_aceita(const AevRecurso *r, const char *tipo, const char *id);

// <base>/<resource>/<type>/<id>/<k=v&k=v>.json, preservando a query da base.
// type, id, chaves e valores usam o encoding do protocolo (espaco = %20).
int aev_url(const char *base, const char *resource, const char *tipo,
            const char *id, const AevPar *extras, int nExtras,
            char *dst, size_t n);

// Separa ids distintos, preservando a primeira ocorrencia, em lotes de ate
// `max` (protocolo: 100). `cb` recebe CSV pronto para o extra videoId.
void aev_videos_chunks(const char **ids, int n, int max,
                       void (*cb)(const char *csv, int nNoLote, void *u), void *u);

// Disparo para os addons instalados/ativos que aceitam o recurso. Historico de
// servidor pessoal (jf:/em:/px:) nunca sai.
void aev_player_evento(int acao, const char *tipo, const char *videoId,
                       long long posMs, long long durMs);
void aev_library_evento(int acao, const char *tipo, const char *id);
void aev_library_videos_evento(int acao, const char *tipo, const char *id,
                               const char **videoIds, int nVideoIds);

// Registra os ouvintes de Salvos e de marcar/desmarcar assistido. Idempotente.
void aev_iniciar(void);

#endif
