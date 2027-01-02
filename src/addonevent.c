#include "addonevent.h"
#include "addons.h"
#include "addonurl.h"
#include "catalogo.h"
#include "idbase.h"
#include "jfid.h"
#include "js.h"
#include "perfis.h"
#include "rede.h"
#include "salvos.h"
#include "visto.h"
#include "watchstate.h"

#include <ctype.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

// O id publicado do episodio e o endereco certo do video. Ele mora no catalogo;
// testes menores podem ligar um stub que devolve 0 e exercitar so o fallback.

// ---- manifesto -------------------------------------------------------------

static int lerStrings(const char *v, char (*out)[AEV_PREF_TAM], int max) {
  const char *fim, *p;
  int n = 0;
  if (!v || *v != '[') return 0;
  fim = js_fim(v);
  if (!fim) return 0;
  for (p = v + 1; p < fim && n < max; p++) {
    if (*p != '"') continue;
    if (js_cadeia(p, out[n], AEV_PREF_TAM) && out[n][0]) n++;
    for (p++; p < fim && *p != '"'; p++)
      if (*p == '\\' && p + 1 < fim) p++;
  }
  return n;
}

static void tiposTexto(char (*lista)[AEV_PREF_TAM], int n, char out[192]) {
  size_t o = 0;
  int k;
  out[0] = 0;
  if (n <= 0) return;
  out[o++] = '|';
  for (k = 0; k < n; k++) {
    const char *t = lista[k];
    for (; *t && o + 2 < 192; t++) out[o++] = (char)tolower((unsigned char)*t);
    if (o + 1 < 192) out[o++] = '|';
  }
  out[o < 192 ? o : 191] = 0;
}

static void preencherRecurso(AevRecurso *r, const char *objIni, const char *objFim,
                             char (*tiposTopo)[AEV_PREF_TAM], int nTiposTopo,
                             char (*prefTopo)[AEV_PREF_TAM], int nPrefTopo) {
  char tipos[AEV_PREF_MAX][AEV_PREF_TAM];
  const char *v;
  int n = nTiposTopo, k;
  memset(tipos, 0, sizeof tipos);
  for (k = 0; k < nTiposTopo && k < AEV_PREF_MAX; k++)
    snprintf(tipos[k], AEV_PREF_TAM, "%s", tiposTopo[k]);
  for (k = 0; k < nPrefTopo && k < AEV_PREF_MAX; k++)
    snprintf(r->pref[k], AEV_PREF_TAM, "%s", prefTopo[k]);
  r->nPref = nPrefTopo < AEV_PREF_MAX ? nPrefTopo : AEV_PREF_MAX;
  if (objIni) {
    v = js_valor_raiz_em(objIni, objFim, "types");
    if (v) n = lerStrings(v, tipos, AEV_PREF_MAX);
    v = js_valor_raiz_em(objIni, objFim, "idPrefixes");
    if (v) r->nPref = lerStrings(v, r->pref, AEV_PREF_MAX);
  }
  tiposTexto(tipos, n, r->tipos);
  r->presente = 1;
}

void aev_decl_ler(const char *corpo, AevDecl *d) {
  char tiposTopo[AEV_PREF_MAX][AEV_PREF_TAM];
  char prefTopo[AEV_PREF_MAX][AEV_PREF_TAM];
  const char *resources, *fimR, *e;
  int nTiposTopo, nPrefTopo;
  if (!d) return;
  memset(d, 0, sizeof *d);
  if (!corpo) return;
  nTiposTopo = lerStrings(js_valor_raiz_em(corpo, NULL, "types"), tiposTopo, AEV_PREF_MAX);
  nPrefTopo = lerStrings(js_valor_raiz_em(corpo, NULL, "idPrefixes"), prefTopo, AEV_PREF_MAX);
  resources = js_valor_raiz_em(corpo, NULL, "resources");
  if (!resources || *resources != '[') return;
  fimR = js_fim(resources);
  if (!fimR) return;
  e = resources + 1;
  while (e < fimR) {
    while (e < fimR && (*e == ' ' || *e == ',' || *e == '\n' || *e == '\t' || *e == '\r')) e++;
    if (e >= fimR) break;
    if (*e == '{') {
      const char *fe = js_fim(e);
      char nome[24] = "";
      if (!fe) break;
      js_texto_raiz_em(e, fe, "name", nome, sizeof nome);
      if (!strcasecmp(nome, "player"))
        preencherRecurso(&d->player, e, fe, tiposTopo, nTiposTopo, prefTopo, nPrefTopo);
      else if (!strcasecmp(nome, "library"))
        preencherRecurso(&d->library, e, fe, tiposTopo, nTiposTopo, prefTopo, nPrefTopo);
      e = fe + 1;
    } else if (*e == '"') {
      char nome[24] = "";
      const char *p = e;
      if (js_cadeia(e, nome, sizeof nome)) {
        if (!strcasecmp(nome, "player"))
          preencherRecurso(&d->player, NULL, NULL, tiposTopo, nTiposTopo, prefTopo, nPrefTopo);
        else if (!strcasecmp(nome, "library"))
          preencherRecurso(&d->library, NULL, NULL, tiposTopo, nTiposTopo, prefTopo, nPrefTopo);
      }
      for (p++; p < fimR && *p != '"'; p++)
        if (*p == '\\' && p + 1 < fimR) p++;
      e = p < fimR ? p + 1 : fimR;
    } else e++;
  }
}

int aev_decl_aceita(const AevRecurso *r, const char *tipo, const char *id) {
  int k;
  if (!r || !r->presente || !id || !id[0]) return 0;
  if (r->tipos[0]) {
    char marcacoes[80];
    size_t n = tipo ? strlen(tipo) : 0, j;
    int achou = 0;
    if (!n || n + 3 >= sizeof marcacoes) return 0;
    marcacoes[0] = '|';
    for (j = 0; j < n; j++) marcacoes[j + 1] = (char)tolower((unsigned char)tipo[j]);
    marcacoes[n + 1] = '|'; marcacoes[n + 2] = 0;
    achou = strstr(r->tipos, marcacoes) != NULL;
    if (!achou) return 0;
  }
  if (!r->nPref) return 1;
  for (k = 0; k < r->nPref; k++)
    if (r->pref[k][0] && !strncmp(id, r->pref[k], strlen(r->pref[k]))) return 1;
  return 0;
}

// ---- URL -------------------------------------------------------------------

static int segLivre(unsigned char c) {
  return isalnum(c) || c == '.' || c == '-' || c == '*' || c == '_';
}

static size_t tamSeg(const char *s) {
  const unsigned char *p = (const unsigned char *)(s ? s : "");
  size_t n = 0;
  for (; *p; p++) n += segLivre(*p) ? 1 : 3;
  return n;
}

static int acrescentar(char *dst, size_t cap, size_t *n, const char *s) {
  size_t l = strlen(s);
  if (*n + l >= cap) return 0;
  memcpy(dst + *n, s, l + 1);
  *n += l;
  return 1;
}

static int acrescentarSeg(char *dst, size_t cap, size_t *n, const char *s) {
  static const char HEX[] = "0123456789ABCDEF";
  const unsigned char *p = (const unsigned char *)(s ? s : "");
  for (; *p; p++) {
    // Espaco tambem vira tres bytes (%20); reservar um aqui transbordava o
    // caminho quando o texto acabava perto do fim do buffer.
    if (*n + (segLivre(*p) ? 1 : 3) >= cap) return 0;
    if (segLivre(*p)) dst[(*n)++] = (char)*p;
    else if (*p == ' ') { dst[(*n)++] = '%'; dst[(*n)++] = '2'; dst[(*n)++] = '0'; }
    else {
      dst[(*n)++] = '%'; dst[(*n)++] = HEX[*p >> 4]; dst[(*n)++] = HEX[*p & 15];
    }
  }
  dst[*n] = 0;
  return 1;
}

int aev_url(const char *base, const char *resource, const char *tipo,
            const char *id, const AevPar *extras, int nExtras,
            char *dst, size_t n) {
  char caminho[NV_ADDON_PEDIDO_MAX];
  size_t o = 0;
  int i, w;
  if (!dst || !n || !base || !base[0] || !resource || !resource[0] ||
      !tipo || !tipo[0] || !id || !id[0] || nExtras < 0) return 0;
  dst[0] = 0;
  caminho[0] = 0;
  if (!acrescentar(caminho, sizeof caminho, &o, "/") ||
      !acrescentar(caminho, sizeof caminho, &o, resource) ||
      !acrescentar(caminho, sizeof caminho, &o, "/") ||
      !acrescentarSeg(caminho, sizeof caminho, &o, tipo) ||
      !acrescentar(caminho, sizeof caminho, &o, "/") ||
      !acrescentarSeg(caminho, sizeof caminho, &o, id) ||
      !acrescentar(caminho, sizeof caminho, &o, "/")) return 0;
  for (i = 0; i < nExtras; i++) {
    if (!extras || !extras[i].chave || !extras[i].valor) return 0;
    if (i && !acrescentar(caminho, sizeof caminho, &o, "&")) return 0;
    if (!acrescentarSeg(caminho, sizeof caminho, &o, extras[i].chave) ||
        !acrescentar(caminho, sizeof caminho, &o, "=") ||
        !acrescentarSeg(caminho, sizeof caminho, &o, extras[i].valor)) return 0;
  }
  if (!acrescentar(caminho, sizeof caminho, &o, ".json")) return 0;
  w = nv_addon_url(dst, n, base, "%s", caminho);
  return w >= 0 && (size_t)w < n && dst[0];
}

static void videosChunks(const char **ids, int n, int max, size_t limiteCod,
                         void (*cb)(const char *csv, int nNoLote, void *u), void *u) {
  size_t total = 1;
  char *csv;
  int i, j, noLote = 0;
  size_t usado = 0, codificado = 0;
  if (!ids || n <= 0 || !cb) return;
  if (max <= 0) max = AEV_VIDEO_CHUNK;
  for (i = 0; i < n; i++) total += ids[i] ? strlen(ids[i]) + 1 : 0;
  csv = (char *)malloc(total);
  if (!csv) return;
  csv[0] = 0;
  for (i = 0; i < n; i++) {
    int dup = 0;
    size_t l, lc, precisa;
    if (!ids[i] || !ids[i][0]) continue;
    for (j = 0; j < i && !dup; j++) dup = ids[j] && !strcmp(ids[i], ids[j]);
    if (dup) continue;
    l = strlen(ids[i]);
    lc = tamSeg(ids[i]);
    // Na URL a virgula tambem e codificada (%2C). Um id grande demais para o
    // orcamento conservador ainda entra sozinho: com uma base curta ele pode
    // caber, e aev_url continua sendo a ultima guarda contra pedido cortado.
    precisa = (noLote ? 3 : 0) + lc;
    if (noLote && (noLote == max || codificado + precisa > limiteCod)) {
      cb(csv, noLote, u);
      usado = codificado = 0;
      noLote = 0;
      csv[0] = 0;
      precisa = lc;
    }
    if (usado) csv[usado++] = ',';
    memcpy(csv + usado, ids[i], l + 1);
    usado += l;
    codificado += precisa;
    noLote++;
  }
  if (noLote) cb(csv, noLote, u);
  free(csv);
}

void aev_videos_chunks(const char **ids, int n, int max,
                       void (*cb)(const char *csv, int nNoLote, void *u), void *u) {
  videosChunks(ids, n, max, (size_t)-1, cb, u);
}

// ---- fila fire-and-forget por addon ----------------------------------------

#define AEV_FILA_ADDON_MAX 128

typedef struct AevEventoFila {
  char *url;
  struct AevEventoFila *prox;
} AevEventoFila;

typedef struct AevDestino {
  char *base;
  AevEventoFila *ini, *fim;
  int n, ativo, naFilaProntos;
  struct AevDestino *prox, *proxPronto;
} AevDestino;

static pthread_mutex_t aevTrava = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t aevCond = PTHREAD_COND_INITIALIZER;
static AevDestino *aevDestinos, *aevProntosIni, *aevProntosFim;
static int aevFios;

#define AEV_FIOS_MAX 4

static char *textoDup(const char *s) {
  size_t n = strlen(s) + 1;
  char *r = (char *)malloc(n);
  if (r) memcpy(r, s, n);
  return r;
}

static void eventoFree(AevEventoFila *e) {
  if (!e) return;
  free(e->url);
  free(e);
}

static void enviarGet(const char *url) {
  RedePedido p;
  RedeResposta r;
  int ok;
  memset(&p, 0, sizeof p);
  memset(&r, 0, sizeof r);
  p.url = url;
  p.prazo_ms = 10000;
  p.seguir = 0;   // redirect absoluto poderia sair da origem autorizada; fire-and-forget nao precisa segui-lo
  p.max_bytes = 1024;
  p.max_cabecalhos = 1024;
  ok = rede_pedir(&p, &r);
  if (!ok || r.status < 200 || r.status >= 300)
    printf("[addonevent] evento addon nao confirmado (http=%d curl=%d)\n", r.status, r.curl_erro);
  rede_resposta_limpar(&r);
}

// Com a trava: um destino entra na fila de prontos uma unica vez. Enquanto ele
// estiver ativo num fio, nenhum segundo fio pega evento dele — e esta e a
// ordenacao por addon do protocolo. Quatro fios dividem os addons como o pool
// de corrotinas do upstream, em vez de criar uma thread permanente por addon.
static void marcarPronto(AevDestino *d) {
  if (d->ativo || d->naFilaProntos || !d->ini) return;
  d->naFilaProntos = 1;
  d->proxPronto = NULL;
  if (aevProntosFim) aevProntosFim->proxPronto = d;
  else aevProntosIni = d;
  aevProntosFim = d;
}

static void *fioDestino(void *u) {
  (void)u;
  for (;;) {
    AevDestino *d;
    AevEventoFila *e;
    pthread_mutex_lock(&aevTrava);
    while (!aevProntosIni) pthread_cond_wait(&aevCond, &aevTrava);
    d = aevProntosIni;
    aevProntosIni = d->proxPronto;
    if (!aevProntosIni) aevProntosFim = NULL;
    d->proxPronto = NULL;
    d->naFilaProntos = 0;
    d->ativo = 1;
    e = d->ini;
    if (e) {
      d->ini = e->prox;
      if (!d->ini) d->fim = NULL;
      d->n--;
    }
    pthread_mutex_unlock(&aevTrava);
    if (!e) continue;
    enviarGet(e->url);
    pthread_mutex_lock(&aevTrava);
    d->ativo = 0;
    marcarPronto(d);
    pthread_mutex_unlock(&aevTrava);
    eventoFree(e);
  }
  return NULL;
}

// Com a trava. Repetir a tentativa quando TODOS falharem permite que uma
// escassez transitoria de threads nao perca o evento definitivamente.
static void garantirFios(void) {
  pthread_t t;
  while (aevFios < AEV_FIOS_MAX) {
    if (pthread_create(&t, NULL, fioDestino, NULL) != 0) break;
    pthread_detach(t);
    aevFios++;
  }
}

static void enfileirar(const char *base, const char *url) {
  AevDestino *d;
  AevEventoFila *e;
  pthread_mutex_lock(&aevTrava);
  for (d = aevDestinos; d; d = d->prox) if (!strcmp(d->base, base)) break;
  if (!d) {
    d = (AevDestino *)calloc(1, sizeof *d);
    if (!d) { pthread_mutex_unlock(&aevTrava); return; }
    d->base = textoDup(base);
    if (!d->base) { free(d); pthread_mutex_unlock(&aevTrava); return; }
    d->prox = aevDestinos;
    aevDestinos = d;
  }
  while (d->n >= AEV_FILA_ADDON_MAX && d->ini) {
    AevEventoFila *velho = d->ini;
    d->ini = velho->prox;
    if (!d->ini) d->fim = NULL;
    d->n--;
    eventoFree(velho);
  }
  e = (AevEventoFila *)calloc(1, sizeof *e);
  if (!e) { pthread_mutex_unlock(&aevTrava); return; }
  e->url = textoDup(url);
  if (!e->url) { free(e); pthread_mutex_unlock(&aevTrava); return; }
  if (d->fim) d->fim->prox = e; else d->ini = e;
  d->fim = e;
  d->n++;
  marcarPronto(d);
  garantirFios();
  pthread_cond_broadcast(&aevCond);
  pthread_mutex_unlock(&aevTrava);
}

// ---- roteamento ------------------------------------------------------------

static const char *acaoPlayer(int acao) {
  return acao == AEV_PLAYER_START ? "start" :
         acao == AEV_PLAYER_PAUSE ? "pause" :
         acao == AEV_PLAYER_STOP ? "stop" : NULL;
}

static const char *acaoLibrary(int acao) {
  return acao == AEV_LIBRARY_ADD ? "libraryAdd" :
         acao == AEV_LIBRARY_REMOVE ? "libraryRemove" :
         acao == AEV_LIBRARY_WATCHED ? "watched" :
         acao == AEV_LIBRARY_UNWATCHED ? "unwatched" : NULL;
}

typedef struct {
  char (*bases)[NV_ADDON_URL_MAX];
  int n;
} AevAlvos;

static void despachar(const char *resource, const char *tipo, const char *id,
                      const AevPar *extras, int nExtras) {
  AevAlvos a;
  int i, total;
  char url[NV_ADDON_PEDIDO_MAX];
  if (!resource || !tipo || !tipo[0] || !id || !id[0] || jfid_e(id)) return;
  // A lista de addons pode pertencer ao perfil principal. So o perfil dono
  // dela emite eventos; nunca mandamos o historico de um perfil para a
  // configuracao de outro.
  if (perfis_ativo() != perfis_ativo_addons()) return;
  memset(&a, 0, sizeof a);
  a.bases = calloc(ADDONS_MAX, sizeof *a.bases);
  if (!a.bases) return;
  addons_lista_travar();
  total = addons_n();
  for (i = 0; i < total && a.n < ADDONS_MAX; i++) {
    const char *base;
    if (!addons_evento_aceita(i, resource, tipo, id)) continue;
    base = addons_base(i);
    if (!base[0] || !ws_base_segura(base)) continue;
    snprintf(a.bases[a.n], NV_ADDON_URL_MAX, "%s", base);
    a.n++;
  }
  addons_lista_destravar();
  for (i = 0; i < a.n; i++) {
    int j, dup = 0;
    for (j = 0; j < i; j++) if (!strcmp(a.bases[i], a.bases[j])) dup = 1;
    if (dup) continue;
    if (aev_url(a.bases[i], resource, tipo, id, extras, nExtras, url, sizeof url))
      enfileirar(a.bases[i], url);
  }
  free(a.bases);
}

void aev_player_evento(int acao, const char *tipo, const char *videoId,
                       long long posMs, long long durMs) {
  const char *nome = acaoPlayer(acao);
  char pos[32], dur[32];
  AevPar extras[3];
  if (!nome) return;
  snprintf(pos, sizeof pos, "%lld", posMs > 0 ? posMs : 0);
  snprintf(dur, sizeof dur, "%lld", durMs > 0 ? durMs : 0);
  extras[0].chave = "action"; extras[0].valor = nome;
  extras[1].chave = "currentTime"; extras[1].valor = pos;
  extras[2].chave = "duration"; extras[2].valor = dur;
  despachar("player", tipo, videoId, extras, 3);
}

void aev_library_evento(int acao, const char *tipo, const char *id) {
  const char *nome = acaoLibrary(acao);
  AevPar extra;
  if (!nome) return;
  extra.chave = "action"; extra.valor = nome;
  despachar("library", tipo, id, &extra, 1);
}

typedef struct {
  int acao;
  const char *tipo;
  const char *id;
} AevLote;

static void loteVideos(const char *csv, int nNoLote, void *u) {
  AevLote *l = (AevLote *)u;
  const char *nome = acaoLibrary(l->acao);
  AevPar extras[2];
  (void)nNoLote;
  if (!nome || !csv[0]) return;
  extras[0].chave = "action"; extras[0].valor = nome;
  extras[1].chave = "videoId"; extras[1].valor = csv;
  despachar("library", l->tipo, l->id, extras, 2);
}

void aev_library_videos_evento(int acao, const char *tipo, const char *id,
                               const char **videoIds, int nVideoIds) {
  AevLote l;
  const char *nome = acaoLibrary(acao);
  size_t fixa, orcamento;
  if (!nome) return;
  // rede_pedir copia a URL nao-expandida para 4096 bytes. A base pode ter
  // NV_ADDON_URL_MAX-1, entao o lote e cortado pelo pior caso; com uma base
  // real mais curta ele apenas sai em mais pedidos, nunca em uma URL cortada.
  fixa = strlen("/library/") + tamSeg(tipo) + 1 + tamSeg(id) + 1 +
         strlen("action=") + tamSeg(nome) + strlen("&videoId=") + strlen(".json");
  orcamento = 4000 - (NV_ADDON_URL_MAX - 1);
  orcamento = fixa < orcamento ? orcamento - fixa : 0;
  l.acao = acao; l.tipo = tipo; l.id = id;
  videosChunks(videoIds, nVideoIds, AEV_VIDEO_CHUNK, orcamento, loteVideos, &l);
}

// ---- gestos locais ---------------------------------------------------------

static void cbSalvos(const CatItem *ci, int salvo) {
  char id[AEV_ID_MAX];
  size_t n;
  if (!ci || !ci->imdb[0] || jfid_e(ci->imdb)) return;
  n = idbase_len(ci->imdb);
  if (!n || n >= sizeof id) return;
  memcpy(id, ci->imdb, n); id[n] = 0;
  aev_library_evento(salvo ? AEV_LIBRARY_ADD : AEV_LIBRARY_REMOVE,
                     ci->tipo[0] ? ci->tipo : "movie", id);
}

static void episodioVideoId(const char *base, int t, int e, char *out, size_t n) {
  if (!out || !n) return;
  out[0] = 0;
  if (cat_id_stream_por_id(base, t, e, out, (unsigned)n) && out[0]) return;
  snprintf(out, n, "%s:%d:%d", base, t >= 0 ? t : 0, e);
}

static void cbVisto(const char *imdb, const char *tipo, const VistoPar *pares,
                    int n, int visto) {
  char base[AEV_ID_MAX];
  size_t nb;
  int acao = visto ? AEV_LIBRARY_WATCHED : AEV_LIBRARY_UNWATCHED;
  const char *tp = tipo && tipo[0] ? tipo : (n ? "series" : "movie");
  if (!imdb || !imdb[0] || jfid_e(imdb)) return;
  nb = idbase_len(imdb);
  if (!nb || nb >= sizeof base) return;
  memcpy(base, imdb, nb); base[nb] = 0;
  if (!pares || n <= 0) {
    aev_library_evento(acao, tp, base);
    return;
  }
  {
    char (*videos)[AEV_ID_MAX] = calloc((size_t)n, sizeof *videos);
    const char **refs = calloc((size_t)n, sizeof *refs);
    int i, validos = 0;
    if (!videos || !refs) { free(videos); free(refs); return; }
    for (i = 0; i < n; i++) {
      episodioVideoId(base, pares[i].temporada, pares[i].episodio,
                      videos[validos], AEV_ID_MAX);
      if (!videos[validos][0] || jfid_e(videos[validos])) continue;
      refs[validos] = videos[validos];
      validos++;
    }
    if (validos) aev_library_videos_evento(acao, tp, base, refs, validos);
    free(refs);
    free(videos);
  }
}

void aev_iniciar(void) {
  static int iniciado;
  if (iniciado) return;
  iniciado = 1;
  salvos_ao_definir(cbSalvos);
  visto_ao_marcar(cbVisto);
}
