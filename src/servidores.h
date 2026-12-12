// Personal media servers as one unit: Jellyfin, Emby and Plex.
//
// The app (Home, title page, sources, player, profiles, sign-out) talks to
// THIS file; it fans out to jellyfin.c (instances jellyfin_/emby_) and plex.c.
// Ids route by namespace: "jf:" Jellyfin, "em:" Emby, "px:" Plex (jfid.h).
// Tests that link app modules without any server stub these few symbols (see
// tests/jellyfin_stub.inc).
#ifndef NV_SERVIDORES_H
#define NV_SERVIDORES_H
#include "catalogo.h"
#include "jfid.h"
#include "jellyfin.h"
#include "plex.h"

// Rows a Home can receive from all servers together.
// Jellyfin and Emby add a Next Up row after their libraries. The item budget
// is fixed (the old 16+16+6 rows of 24): more rows never mean more items.
#define SRV_FIL_MAX (JF_FIL_MAX + 1 + JF_FIL_MAX + 1 + PX_FIL_MAX + 1)
#define SRV_ITENS_MAX ((16 + 16 + 6) * JF_POR_FILEIRA)
#define SRV_VISAO_MAX (SRV_FIL_MAX + 6)

void servidores_carregar(void);          // active profile's connections
void servidores_perfil_trocou(void);     // cancels in-flight work, reloads
void servidores_sair(int provider);      // 0 Plex, 1 Jellyfin, 2 Emby: works even if Off
void servidores_esquecer_todos(void);    // Nuvio account logout: every token file
int  servidores_conectado(void);         // any server signed in
int servidores_contem_item(const CatItem *item, int provider);
int servidores_catalogo_copiar(CatItem *out, int max);
int servidores_cache_gravar(int profile, int provider, const char *server, const CatItem *items, int n);
int servidores_cache_ler(int profile, int provider, const char *server, CatItem *out, int max);
void servidores_cache_apagar(int profile, int provider);
long long servidores_cache_instante(int profile, int provider, const char *server);
// Offline (index only): a server of this profile has this catalogue title
// ("tt...", "tmdb:...", with or without :season:episode). The source cache
// never keeps a list for such a title: server sources carry a token and a
// play session, and "the server had nothing" is never remembered.
int  servidores_tem(const char *id, const char *tipo);
// 1 when a server of this profile reports the catalogue title as watched
// (UserData.Played / viewCount). Offline, matching index only (issue #617).
int  servidores_visto(const char *id, const char *tipo);
// Per-episode watched/resume data of a series any server of this profile has
// (issue #617). Each server's caller may block once fetching the episode
// index; run on a network thread. Returns rows filled (merged, first hit
// wins per season/episode), 0 none, -1 failed/cancelled.
int  servidores_episodios(const char *id, SrvEp *out, int max);
// Same, and what the title page says: the server's name, kind, best known
// quality and whether it is on the LAN (LAN first when two servers have it).
int  servidores_info(const char *id, const char *tipo, SrvAchado *info);
int  servidores_casamento_ativo(void);   // some server has a matching index
// The page that asks for sources says the title and year (last match rule).
void servidores_dica(const char *id, const char *titulo, int ano);
// Sources of every server of this profile that has this catalogue title.
// BLOCKS (addons.c's extra-source thread). -1 cancelled/failed.
int  servidores_consultar(const char *id, const char *tipo, int (*cancelado)(void *), void *ctx,
                          Stream **saida);
typedef struct SrvPreparo SrvPreparo;
SrvPreparo *servidores_preparo_capturar(void);
int  servidores_preparo_atual(const SrvPreparo *p);
int  servidores_preparo_consultar(const SrvPreparo *p, const char *id, const char *tipo,
                                  int (*cancelado)(void *), void *ctx, Stream **saida);
void servidores_preparo_liberar(SrvPreparo *p);
// A source handed out by a personal server (bingeGroup "jellyfin|", "emby|", "plex|").
int  servidores_eh_fonte(const Stream *s);
// servidoresaddons.c: registers the one "servers" origin with addons.c.
void servidores_ligar_aos_addons(void);
// "Local · <server>" / "Remoto · <server>" and badges, on a list of sources.
void servidores_rotular(Stream *l, int n);
#define SRV_REFRESCO_MS (30ull * 60ull * 1000ull)
void servidores_atualizar_periodico(void);   // servidores_passo: rows + index every 30 min
unsigned servidores_fileiras_versao(void);
int  servidores_chave_fileira(const char *chave);
// Row metadata only, including private-only libraries; no CatItem allocation.
int  servidores_bibliotecas(CatFileira *fils, int max);
int  servidores_fileiras_copiar(CatItem *itens, int maxItens, CatFileira *fils, int maxFils,
                                int *nItens);
// raw counts consumed server entries, including unsupported playlist media.
int  servidores_pagina(const char *chave, int inicio, int limite, CatItem *out, int max, int *total, int *raw);
// Blocking on discovery workers only; never writes account/Trakt progress.
int  servidores_continuar(CatItem *out, int max);
int  servidores_ficha(CatItem *item, CatEp *eps, int maxEps);
int  servidores_ficha_preparar(CatItem *, CatEp **, int, CatEpPreparar, void *, int (*cancelado)(void *), void *, int *vaga);
int  servidores_fontes_pedir(const char *alvo);
int  servidores_fontes_colher(const char *alvo, Stream **lista, int *n);
// Player check-ins: each module ignores URLs it did not hand out.
void servidores_reproducao_tick(const char *url, double posSeg, double durSeg, int tocando);
void servidores_reproducao_fim(const char *url, double posSeg, double durSeg);
// Bidirectional watched state (#617): fans out to connected servers with
// durable journal, offline retry, import echo suppression and anti-double-scrobble.
void servidores_marcar_visto(const char *imdb, const char *tipo, const VistoPar *pares, int n, int visto);
int  servidores_visto_pendentes(void);
void servidores_sincronizar_visto(void);
// Per-frame housekeeping for app.c: reloads when the option flips and reports
// whether the Home must be rebuilt. Returns 1 when it should.
int  servidores_passo(void);
#endif
