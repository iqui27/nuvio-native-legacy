#include "mdbimport.h"
#include "aiojson.h"

#include <stdlib.h>
#include <string.h>

MdbCapacidades mdbimport_capacidades(MdbFonte fonte) {
  if (fonte != MDB_FONTE_MDBLIST) return (MdbCapacidades){0};
  return (MdbCapacidades){MDB_SUPORTADO, MDB_SUPORTADO, MDB_SUPORTADO, MDB_SUPORTADO};
}

static int mesmaChave(const MdbRegistro *a, const MdbRegistro *b) {
  return a->tipo == b->tipo && a->midia == b->midia &&
         a->temporada == b->temporada && a->episodio == b->episodio &&
         !strncmp(a->ids.imdb, b->ids.imdb, sizeof a->ids.imdb);
}

static size_t buscar(const MdbSnapshot *local, const MdbRegistro *item) {
  for (size_t i = 0; i < local->total; i++)
    if (mesmaChave(&local->itens[i], item)) return i;
  return local->total;
}

static int identificar(const AioJsonNode *titulo, MdbIds *ids) {
  const AioJsonNode *campos[] = {titulo, aiojson_obj_get(titulo, "ids")};
  const char *nomes[] = {"imdb", "imdb_id"};
  for (int i = 0; i < 2; i++) {
    for (int j = 0; j < 2; j++) {
      const AioJsonNode *n = aiojson_obj_get(campos[i], nomes[j]);
      if (!n || n->type == AIOJSON_NULL) continue;
      char imdb[sizeof ids->imdb];
      if (!aiojson_node_str(n, imdb, sizeof imdb) || strlen(imdb) != n->u.str.len ||
          strncmp(imdb, "tt", 2) || !imdb[2] || strspn(imdb + 2, "0123456789") != strlen(imdb) - 2 ||
          (ids->imdb[0] && strcmp(ids->imdb, imdb))) return 0;
      strcpy(ids->imdb, imdb);
    }
  }
  return ids->imdb[0] != 0;
}

static int textoIgual(const AioJsonNode *n, const char *texto) {
  return n && n->type == AIOJSON_STRING && n->u.str.len == strlen(texto) &&
         !memcmp(n->u.str.text, texto, n->u.str.len);
}

int mdbimport_wetrakr_planejado(const AioJsonNode *item, MdbRegistro *out) {
  if (!out || !textoIgual(aiojson_obj_get(item, "status"), "planning")) return 0;
  const AioJsonNode *tipo = aiojson_obj_get(item, "type");
  MdbRegistro r = {.tipo = MDB_LE_WATCHLIST, .valor = 1};
  if (textoIgual(tipo, "movie")) r.midia = MDB_FILME;
  else if (textoIgual(tipo, "show")) r.midia = MDB_SERIE;
  else return 0;

  const AioJsonNode *imdb = aiojson_obj_get(aiojson_obj_get(item, "ids"), "imdb");
  if (!imdb || imdb->type != AIOJSON_STRING || !identificar(item, &r.ids)) return 0;
  *out = r;
  return 1;
}

static int retomada(const AioJsonDoc *doc, const AioJsonNode *o, MdbRegistro *r) {
  char tipo[12];
  const AioJsonNode *p = aiojson_obj_get(o, "progress");
  if (!p || p->type != AIOJSON_NUMBER ||
      !aiojson_node_str(aiojson_obj_get(o, "type"), tipo, sizeof tipo)) return 0;
  char *fim;
  double pct = strtod(doc->src + p->start, &fim);
  if (fim != doc->src + p->end || !(pct > 0 && pct < 100)) return 0;
  r->valor = (int)(pct * 100 + 0.5);
  if (!r->valor || r->valor >= 10000) return 0;
  if (!strcmp(tipo, "movie")) return identificar(aiojson_obj_get(o, "movie"), &r->ids);
  const AioJsonNode *ep = aiojson_obj_get(o, "episode");
  int64_t temporada, numero;
  if (strcmp(tipo, "episode") ||
      !aiojson_node_int64(doc, aiojson_obj_get(ep, "season"), &temporada) ||
      !aiojson_node_int64(doc, aiojson_obj_get(ep, "number"), &numero) ||
      temporada < 0 || temporada > 32767 || numero < 1 || numero > 32767) return 0;
  r->midia = MDB_EPISODIO;
  r->temporada = (int)temporada;
  r->episodio = (int)numero;
  return identificar(aiojson_obj_get(o, "show"), &r->ids);
}

static MdbEstado coletar(const AioJsonDoc *doc, const AioJsonNode *lista, MdbLeitura tipo,
                         MdbMidia midia, MdbPrevia *out) {
  if (!lista || lista->type != AIOJSON_ARRAY) return MDB_FORMATO;
  for (const AioJsonElem *e = lista->u.arr.first; e; e = e->next) {
    MdbRegistro r = {.tipo = tipo, .midia = midia, .valor = 1};
    const AioJsonNode *titulo = aiojson_obj_get(e->val, midia == MDB_FILME ? "movie" : "show");
    int ok = tipo == MDB_LE_PLAYBACK ? retomada(doc, e->val, &r)
                                      : identificar(titulo ? titulo : e->val, &r.ids);
    if (!ok) {
      out->ignorados++;
      continue;
    }
    size_t i = 0;
    while (i < out->total && !mesmaChave(&out->itens[i].remoto, &r)) i++;
    if (i < out->total) {
      if (out->itens[i].remoto.valor != r.valor) out->itens[i].ambiguo = 1;
      else out->repetidos++;
      continue;
    }
    if (out->total == out->capacidade) return MDB_CHEIO;
    out->itens[out->total++] = (MdbMudanca){.remoto = r};
  }
  return MDB_OK;
}

static int valido(const MdbSnapshot *local) {
  return local && local->total <= local->capacidade && (!local->capacidade || local->itens);
}

static MdbEstado acumular(MdbLeitura tipo, const MdbPagina *pagina, MdbPrevia *out) {
  if (!pagina || !pagina->json) return MDB_INVALIDO;
  AioJsonArena arena = {0};
  AioJsonDoc doc;
  if (!aiojson_arena_init(&arena, AIOJSON_DEFAULT_ARENA_CAP)) return MDB_CHEIO;
  MdbEstado estado = MDB_FORMATO;
  if (aiojson_parse(&arena, pagina->json, strlen(pagina->json), &doc) == AIOJSON_OK) {
    if (tipo == MDB_LE_PLAYBACK) estado = coletar(&doc, doc.root, tipo, MDB_FILME, out);
    else {
      const AioJsonNode *filmes = aiojson_obj_get(doc.root, "movies");
      const AioJsonNode *series = aiojson_obj_get(doc.root, "shows");
      // A biblioteca local salva titulos inteiros. Nao promover episodios a series.
      const AioJsonNode *temporadas = aiojson_obj_get(doc.root, "seasons");
      const AioJsonNode *episodios = aiojson_obj_get(doc.root, "episodes");
      if ((temporadas && temporadas->type != AIOJSON_ARRAY) ||
          (episodios && episodios->type != AIOJSON_ARRAY)) {
        aiojson_arena_free(&arena);
        return MDB_FORMATO;
      }
      if (temporadas) out->ignorados += temporadas->u.arr.count;
      if (episodios) out->ignorados += episodios->u.arr.count;
      if (temporadas || episodios) estado = MDB_OK;
      if (filmes) estado = coletar(&doc, filmes, tipo, MDB_FILME, out);
      if (series && (!filmes || estado == MDB_OK)) estado = coletar(&doc, series, tipo, MDB_SERIE, out);
    }
  }
  aiojson_arena_free(&arena);
  return estado;
}

// Comparar so depois da ultima pagina. Mesmo um valor igual ao local
// precisa continuar visivel para detectar uma segunda versao remota.
static MdbEstado reconciliar(unsigned long long geracao, const MdbSnapshot *local, MdbPrevia *out) {
  size_t total = out->total;
  out->total = 0;
  for (size_t i = 0; i < total; i++) {
    MdbMudanca m = out->itens[i];
    size_t pos = buscar(local, &m.remoto);
    m.anterior = pos == local->total ? -1 : local->itens[pos].valor;
    if (!m.ambiguo && m.anterior == m.remoto.valor) {
      out->repetidos++;
      continue;
    }
    if (m.ambiguo || m.anterior != -1) out->conflitos++;
    out->itens[out->total++] = m;
  }
  if (geracao != mdblist_sync_geracao()) return MDB_SESSAO;
  out->geracao = geracao;
  return MDB_OK;
}

static MdbEstado iniciar(MdbFonte fonte, unsigned long long geracao,
                         const MdbSnapshot *local, MdbPrevia *out) {
  if (!out) return MDB_INVALIDO;
  *out = (MdbPrevia){.itens = out->itens, .capacidade = out->capacidade};
  if (fonte != MDB_FONTE_MDBLIST) return MDB_RECUSADO;
  if (!valido(local) || !out->itens) return MDB_INVALIDO;
  if (!geracao || geracao != local->geracao || geracao != mdblist_sync_geracao()) return MDB_SESSAO;
  return MDB_OK;
}

MdbEstado mdbimport_prever(MdbFonte fonte, unsigned long long geracao, MdbLeitura tipo,
                            const MdbPagina *pagina, const MdbSnapshot *local, MdbPrevia *out) {
  MdbEstado estado = iniciar(fonte, geracao, local, out);
  if (estado != MDB_OK) return estado;
  if (tipo != MDB_LE_WATCHLIST && tipo != MDB_LE_PLAYBACK) return MDB_INVALIDO;
  MdbPrevia lote = *out;
  estado = acumular(tipo, pagina, &lote);
  if (estado == MDB_OK) estado = reconciliar(geracao, local, &lote);
  if (estado == MDB_OK) *out = lote;
  return estado;
}

static MdbPrevia reservar(size_t limite) {
  if (limite > MDB_IMPORT_MAX_ITENS) limite = MDB_IMPORT_MAX_ITENS;
  MdbPrevia lote = {.capacidade = limite};
  if (limite) lote.itens = calloc(limite, sizeof *lote.itens);
  return lote;
}

static void publicar(MdbPrevia lote, MdbPrevia *out) {
  memcpy(out->itens, lote.itens, lote.total * sizeof *lote.itens);
  lote.itens = out->itens;
  lote.capacidade = out->capacidade;
  *out = lote;
}

MdbResultado mdbimport_retomadas(MdbFonte fonte, unsigned long long geracao,
                                  const MdbSnapshot *local, MdbPrevia *out) {
  MdbResultado r = {.estado = iniciar(fonte, geracao, local, out)};
  if (r.estado != MDB_OK) return r;

  MdbPrevia lote = reservar(out->capacidade);
  if (!lote.itens) return (MdbResultado){.estado = MDB_CHEIO};
  MdbPagina pagina = {0};
  r = mdblist_sync_ler(geracao, MDB_LE_PLAYBACK, NULL, NULL, 0, &pagina);
  if (r.estado == MDB_OK)
    r.estado = mdbimport_prever(fonte, geracao, MDB_LE_PLAYBACK, &pagina, local, &lote);
  mdblist_pagina_limpar(&pagina);
  if (r.estado == MDB_OK) publicar(lote, out);
  free(lote.itens);
  return r;
}

MdbResultado mdbimport_watchlist(MdbFonte fonte, unsigned long long geracao,
                                  const MdbSnapshot *local, MdbPrevia *out) {
  return mdbimport_watchlist_cancelavel(fonte, geracao, local, out, NULL);
}

MdbResultado mdbimport_watchlist_cancelavel(MdbFonte fonte, unsigned long long geracao,
                                            const MdbSnapshot *local, MdbPrevia *out,
                                            int (*cancelado)(void)) {
  MdbResultado r = {.estado = iniciar(fonte, geracao, local, out)};
  if (r.estado != MDB_OK) return r;

  MdbPrevia lote = reservar(out->capacidade);
  if (!lote.itens) return (MdbResultado){.estado = MDB_CHEIO};
  char (*cursores)[MDB_CURSOR_TAM] = calloc(MDB_IMPORT_MAX_PAGINAS, sizeof *cursores);
  if (!cursores) r.estado = MDB_CHEIO;

  for (size_t n = 0; r.estado == MDB_OK; n++) {
    if (cancelado && cancelado()) {
      r.estado = MDB_SESSAO;
      break;
    }
    MdbPagina pagina = {0};
    r = mdblist_sync_ler(geracao, MDB_LE_WATCHLIST, NULL, n ? cursores[n - 1] : NULL, 0, &pagina);
    if (r.estado == MDB_OK && geracao != mdblist_sync_geracao()) r.estado = MDB_SESSAO;
    if (r.estado == MDB_OK) r.estado = acumular(MDB_LE_WATCHLIST, &pagina, &lote);
    memcpy(cursores[n], pagina.cursor, MDB_CURSOR_TAM);
    mdblist_pagina_limpar(&pagina);
    if (r.estado != MDB_OK || !cursores[n][0]) break;
    if (!memchr(cursores[n], 0, MDB_CURSOR_TAM)) r.estado = MDB_FORMATO;
    for (size_t i = 0; i < n; i++)
      if (!strncmp(cursores[i], cursores[n], MDB_CURSOR_TAM)) r.estado = MDB_FORMATO;
    if (r.estado == MDB_OK && n + 1 == MDB_IMPORT_MAX_PAGINAS) r.estado = MDB_CHEIO;
  }
  if (r.estado == MDB_OK) r.estado = reconciliar(geracao, local, &lote);
  if (r.estado == MDB_OK) publicar(lote, out);
  free(cursores);
  free(lote.itens);
  return r;
}

MdbEstado mdbimport_aplicar(const MdbPrevia *previa, size_t indice, int aceitarConflito,
                             MdbSnapshot *local) {
  if (!valido(local) || !previa || !previa->itens || indice >= previa->total ||
      previa->total > previa->capacidade) return MDB_INVALIDO;
  if (!previa->geracao || previa->geracao != local->geracao ||
      previa->geracao != mdblist_sync_geracao()) return MDB_SESSAO;
  const MdbMudanca *m = &previa->itens[indice];
  if (m->ambiguo) return MDB_RECUSADO;
  size_t pos = buscar(local, &m->remoto);
  int atual = pos == local->total ? -1 : local->itens[pos].valor;
  if (atual == m->remoto.valor) return MDB_DUPLICADO;
  if (atual != m->anterior || (atual != -1 && !aceitarConflito)) return MDB_RECUSADO;
  if (pos == local->capacidade) return MDB_CHEIO;
  if (pos == local->total) local->itens[local->total++] = m->remoto;
  else local->itens[pos].valor = m->remoto.valor;
  return MDB_OK;
}
