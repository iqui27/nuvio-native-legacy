// Local YouTube trailer resolver client (Vetro trailer-resolver shard on port
// 8102, https://github.com/swiezaczek/vetro-trailer-resolver).
//
// Probed lazily and asynchronously on startup (NV_TPK by default, or any
// native build when NUVIO_TRAILER_RESOLVER_URL is set). When no local
// resolver answers /health with {"ok":true}, traileryt_disponivel() stays 0
// and trailer selection behaves identically to stock builds.
#ifndef NV_TRAILERYT_H
#define NV_TRAILERYT_H
#include <stddef.h>

enum {
  TRYT_TIPO_DESCONHECIDO = 0,
  TRYT_TIPO_DASH = 1,
  TRYT_TIPO_HLS  = 2,
  TRYT_TIPO_MP4  = 3
};

// Wire the local resolver callbacks into trailer.c (called once from main.c).
void traileryt_registrar(void);

// Start a non-blocking /health probe if enabled and outside the retry cooldown.
void traileryt_sondar(void);

// 1 when a local resolver is active; 0 otherwise.
int  traileryt_disponivel(void);

// Resolve a YouTube video ID asynchronously via GET /trailer. Idempotent while
// a valid answer is cached or a request is already in flight.
void traileryt_pedir(const char *ytId, const char *lang, int maxHeight);

// Resolved local playback URL (or NULL while pending / unavailable).
// Optional `tipo` receives TRYT_TIPO_*.
const char *traileryt_url(const char *ytId, int *tipo);

// 1 when the request for `ytId` has finished (hit or miss) or the resolver is
// unavailable; 0 while a lookup for `ytId` is still in flight.
int  traileryt_respondeu(const char *ytId);

// Invalidate a resolved stream URL after a playback error so fallback advances
// instead of retrying the same broken stream.
void traileryt_falhou_url(const char *url);

// Pure helpers exposed for unit tests (tests/trailer-yt.sh).
int  traileryt_id_valido(const char *ytId);
int  traileryt_base_valida(const char *base);
int  traileryt_qualidade_teto(int ajusteQual);
int  traileryt_ler_saude(const char *json, char *versao, size_t nVersao);
int  traileryt_ler_resposta(const char *json, const char *baseEsperada,
                            char *urlOut, size_t nUrl,
                            int *tipoOut, long *expiraMsOut,
                            int *rateLimitedOut, long *retryAfterMsOut);

#endif
