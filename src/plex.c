// Plex client. Contract, secrets and limits in plex.h; research in
// docs/plans/media-servers-1.8/README.md.
//
// Routes (all JSON, "Accept: application/json"):
//   plex.tv  POST /api/v2/pins?strong=false        -> {id, code, expiresIn}
//            GET  /api/v2/pins/{id}                -> {authToken} once linked
//            GET  /api/v2/resources                -> servers + connections
//            GET  /api/v2/user                     -> display name
//   server   GET  /identity, /library/sections, /library/sections/{k}/all,
//            /library/metadata/{rk}[/allLeaves], /:/timeline,
//            /video/:/transcode/universal/{decision,start.m3u8,stop}
// None of this was exercised against a real Plex Media Server here: the
// shapes follow Plex's public API documentation and community-documented
// behaviour, and are pinned by fixture tests (tests/plex.c).
#include "plex.h"
#include "srvprefs.h"
#include "servidores.h"
#include "dados.h"
#include "js.h"
#include "jsraiz.h"
#include "jsw.h"
#include "jellyfin.h"   // jellyfin_backend(): same backend naming everywhere
#include "perfis.h"
#include "srvidx.h"
#include <ctype.h>

// catalogue.c's watched history (issue #617); tests stub it.
extern void cat_historico_definir_tempo(const char *imdb, const char *tipo,
                                        int visto, long long ms);
#include <errno.h>
#include <fcntl.h>
#include <pthread.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <time.h>
#include <unistd.h>
#include <zlib.h>

#ifndef NV_PX_VERSAO
#define NV_PX_VERSAO "1.8.0"
#endif
#define PX_ARQ_FMT "plex-p%d.txt"
// plex.tv. A build-time override exists only so tests/plex.sh can point it at a
// local fake; no environment variable or setting can redirect it.
#ifndef NV_PX_TV
#define NV_PX_TV "https://plex.tv"
#endif
#define PX_TV NV_PX_TV
#define PX_PRAZO_MS 15000u
#define PX_PRAZO_LISTA_MS 20000u
#define PX_PRAZO_SONDA_MS 4000u
#define PX_CORPO_MAX (6u * 1024u * 1024u)
#define PX_SESSOES 16
#define PX_FILA_CTL 8
#define PX_FILA_REL 32
#define PX_PAGINA_INDICE 200

// ------------------------------------------------------------ PIN machine
void pxpin_iniciar(PxPin *p) {
  apagarSegredo(p, sizeof *p);
  p->est = PXP_OCIOSO;
}

int pxpin_criado(PxPin *p, unsigned long long agora, const char *id, const char *codigo,
                 int expiraSeg) {
  pxpin_iniciar(p);
  if (!id || !*id || !codigo || !*codigo) return 0;
  copiar(p->id, sizeof p->id, id);
  copiar(p->codigo, sizeof p->codigo, codigo);
  p->expiraMs = agora + (unsigned long long)(expiraSeg > 0 ? expiraSeg : PXPIN_TETO_PADRAO_S) * 1000ull;
  p->proximoMs = agora + PXPIN_INTERVALO_MS;
  p->est = PXP_ESPERANDO;
  return 1;
}

int pxpin_vencido(const PxPin *p, unsigned long long agora) {
  return p->est == PXP_ESPERANDO && agora >= p->proximoMs;
}

void pxpin_relogio(PxPin *p, unsigned long long agora) {
  if (p->est == PXP_ESPERANDO && agora >= p->expiraMs) p->est = PXP_EXPIRADO;
}

void pxpin_resultado(PxPin *p, unsigned long long agora, int resp, const char *token) {
  if (p->est != PXP_ESPERANDO) return;   // a late answer never revives a finished pin
  if (resp == 1 && token && *token) {
    copiar(p->token, sizeof p->token, token);
    p->est = PXP_LIGADO;
    return;
  }
  if (resp == 0 || resp == 1) { p->falhas = 0; p->proximoMs = agora + PXPIN_INTERVALO_MS; }
  else if (resp == PX_ERR_EXPIRADO) p->est = PXP_EXPIRADO;
  else if (++p->falhas >= PXPIN_FALHAS_MAX) p->est = PXP_ERRO;
  else p->proximoMs = agora + PXPIN_INTERVALO_MS;
  pxpin_relogio(p, agora);
}

void pxpin_cancelar(PxPin *p) {
  if (p->est == PXP_ESPERANDO) p->est = PXP_CANCELADO;
  if (p->est != PXP_LIGADO) apagarSegredo(p->token, sizeof p->token);
}

// ------------------------------------------------------------ small helpers
long long px_ms(double seg) {
  if (!(seg > 0.0)) return 0;
  if (seg > 9.0e9) seg = 9.0e9;
  return (long long)(seg * 1000.0 + 0.5);
}

const char *px_metodo_nome(int m) {
  return m == PX_METODO_DIRETO ? "DirectPlay" : m == PX_METODO_STREAM ? "DirectStream" : "Transcode";
}

static int soDigitos(const char *s, size_t max) {
  size_t n = 0;
  for (; s && *s; s++, n++) if (*s < '0' || *s > '9') return 0;
  return n > 0 && n <= max;
}

// Percent-encodes everything but unreserved characters (used for the "url="
// and "key=" values: a '/' inside a query value must be %2F).
static void codificar(char *dst, size_t tam, const char *s) {
  size_t k = 0;
  for (; s && *s && k + 4 < tam; s++) {
    unsigned char c = (unsigned char)*s;
    if (isalnum(c) || c == '-' || c == '_' || c == '.' || c == '~') dst[k++] = (char)c;
    else k += (size_t)snprintf(dst + k, tam - k, "%%%02X", c);
  }
  if (tam) dst[k] = 0;
}

// Values inside X-Plex-* headers: printable ASCII, no CR/LF.
static void campoCab(char *dst, size_t tam, const char *src) {
  size_t k = 0;
  for (; src && *src && k + 1 < tam; src++) {
    unsigned char c = (unsigned char)*src;
    dst[k++] = (c < 32 || c == 127 || c >= 128) ? '_' : (char)c;
  }
  if (tam) dst[k] = 0;
}

static const char *nomeBackend(void) { return jellyfin_backend_nome(jellyfin_backend()); }

static int hexLimpo(const char *s, size_t max) {
  size_t n = 0;
  for (; s && *s; s++, n++) {
    char c = *s;
    if (!((c >= '0' && c <= '9') || (c >= 'a' && c <= 'f') || (c >= 'A' && c <= 'F'))) return 0;
  }
  return n > 0 && n <= max;
}

// ratingKey / section key: Plex sends them as strings, some builds as numbers.
static int chaveTxt(const char *ini, const char *fim, const char *chave, char *dst, size_t tam) {
  const char *v = valorRaiz(ini, fim, chave);
  if (!v) return 0;
  if (*v == '"') return js_cadeia(v, dst, tam) && soDigitos(dst, 20);
  if (*v >= '0' && *v <= '9') {
    long long n = (long long)strtod(v, NULL);
    snprintf(dst, tam, "%lld", n);
    return 1;
  }
  return 0;
}

static int arrayDe(const char *corpo, size_t n, const char *chave, const char **ai, const char **af) {
  const char *mi, *mf;
  if (!blocoRaiz(corpo, corpo + n, "MediaContainer", &mi, &mf)) return 0;
  return blocoRaiz(mi, mf, chave, ai, af);
}

// ------------------------------------------------------------------ parsers
int px_ler_pin(const char *corpo, size_t n, char *id, size_t ni, char *codigo, size_t nc,
               int *expiraSeg, char *token, size_t nt) {
  const char *fim = corpo + n;
  double idn, exp;
  char tmp[160] = "";
  if (id && ni) id[0] = 0;
  if (codigo && nc) codigo[0] = 0;
  if (token && nt) token[0] = 0;
  if (expiraSeg) *expiraSeg = 0;
  if (!corpo) return PX_ERR_FORMATO;
  idn = numRaiz(corpo, fim, "id", -1);
  if (idn < 0 || idn > 9.0e15) return PX_ERR_FORMATO;
  if (id && ni) snprintf(id, ni, "%.0f", idn);
  if (codigo && nc) txtRaiz(corpo, fim, "code", codigo, nc);
  exp = numRaiz(corpo, fim, "expiresIn", 0);
  if (expiraSeg && exp > 0 && exp < 86400.0 * 7) *expiraSeg = (int)exp;
  if (txtRaiz(corpo, fim, "authToken", tmp, sizeof tmp) && tmp[0] && token && nt) {
    if (strlen(tmp) >= nt) { apagarSegredo(tmp, sizeof tmp); return PX_ERR_FORMATO; }
    copiar(token, nt, tmp);
    apagarSegredo(tmp, sizeof tmp);
    return 1;
  }
  apagarSegredo(tmp, sizeof tmp);
  return 0;
}

int px_ler_recursos(const char *corpo, size_t n, PxServidor *out, int max) {
  const char *fim = corpo + n, *p = corpo;
  int ns = 0;
  while (p < fim && *p != '[') p++;
  if (p >= fim) return PX_ERR_FORMATO;
  while (ns < max && (p = elemento(p, fim)) != NULL) {
    const char *f = depoisElemento(p), *ci, *cf, *q;
    char prov[96] = "";
    PxServidor *s = &out[ns];
    if (!f) break;
    if (*p == '{') {
      txtRaiz(p, f, "provides", prov, sizeof prov);
      if (strstr(prov, "server")) {
        memset(s, 0, sizeof *s);
        txtRaiz(p, f, "name", s->nome, sizeof s->nome);
        txtRaiz(p, f, "clientIdentifier", s->id, sizeof s->id);
        txtRaiz(p, f, "productVersion", s->versao, sizeof s->versao);
        txtRaiz(p, f, "accessToken", s->token, sizeof s->token);
        s->dono = boolRaiz(p, f, "owned", 0);
        s->presente = boolRaiz(p, f, "presence", (int)numRaiz(p, f, "presence", 1));
        s->visto = (long long)numRaiz(p, f, "lastSeenAt", 0);
        if (hexLimpo(s->id, 47) && blocoRaiz(p, f, "connections", &ci, &cf)) {
          q = ci + 1;
          while (s->nCon < PX_CON_MAX && (q = elemento(q, cf)) != NULL) {
            const char *g = depoisElemento(q);
            PxConexao *k = &s->con[s->nCon];
            char proto[8] = "";
            if (!g) break;
            if (*q == '{') {
              memset(k, 0, sizeof *k);
              txtRaiz(q, g, "uri", k->uri, sizeof k->uri);
              txtRaiz(q, g, "address", k->addr, sizeof k->addr);
              txtRaiz(q, g, "protocol", proto, sizeof proto);
              k->porta = (int)numRaiz(q, g, "port", 0);
              k->local = boolRaiz(q, g, "local", 0);
              k->relay = boolRaiz(q, g, "relay", 0);
              k->https = !strcmp(proto, "https") || !strncmp(k->uri, "https://", 8);
              if (!strncmp(k->uri, "http://", 7) || !strncmp(k->uri, "https://", 8)) s->nCon++;
            }
            q = g;
          }
        }
        if (hexLimpo(s->id, 47) && (s->nCon > 0 || !s->presente)) ns++;
      }
    }
    p = f;
  }
  return ns;
}

static int ipv4(const char *s) {
  int pontos = 0;
  if (!s || !*s) return 0;
  for (; *s; s++) {
    if (*s == '.') pontos++;
    else if (*s < '0' || *s > '9') return 0;
  }
  return pontos == 3;
}

static int jaTem(char out[][320], int n, const char *u) {
  int i;
  for (i = 0; i < n; i++) if (!strcmp(out[i], u)) return 1;
  return 0;
}

int px_candidatas(const PxServidor *s, char out[][320], int max) {
  int n = 0, passo, i;
  // 0: LAN, plain http to the raw address (works even where the router blocks
  //    plex.direct DNS answers: "DNS rebinding protection");
  // 1: LAN, the advertised uri; 2: remote direct; 3: relay (capped by Plex).
  for (passo = 0; passo < 4; passo++) {
    for (i = 0; i < s->nCon && n < max; i++) {
      const PxConexao *k = &s->con[i];
      char u[320];
      if (passo == 0) {
        if (!k->local || k->relay || !ipv4(k->addr) || k->porta <= 0 || k->porta > 65535) continue;
        snprintf(u, sizeof u, "http://%s:%d", k->addr, k->porta);
      } else {
        if (passo == 1 && !(k->local && !k->relay)) continue;
        if (passo == 2 && (k->local || k->relay)) continue;
        if (passo == 3 && !k->relay) continue;
        snprintf(u, sizeof u, "%s", k->uri);
        { size_t l = strlen(u); while (l && u[l - 1] == '/') u[--l] = 0; }
      }
      if (!jaTem(out, n, u)) { snprintf(out[n], 320, "%s", u); n++; }
    }
  }
  return n;
}

int px_ler_identidade(const char *corpo, size_t n, char *id, size_t ni, char *versao, size_t nv) {
  const char *mi, *mf;
  if (id && ni) id[0] = 0;
  if (versao && nv) versao[0] = 0;
  if (!blocoRaiz(corpo, corpo + n, "MediaContainer", &mi, &mf)) return PX_ERR_FORMATO;
  if (id) txtRaiz(mi, mf, "machineIdentifier", id, ni);
  if (versao) txtRaiz(mi, mf, "version", versao, nv);
  return id && id[0] ? PX_OK : PX_ERR_FORMATO;
}

int px_ler_usuario(const char *corpo, size_t n, char *nome, size_t tam) {
  const char *fim = corpo + n;
  if (tam) nome[0] = 0;
  // Display name only: "title" is the profile name, "username" the login
  // handle. The e-mail field is deliberately never read.
  if (!txtRaiz(corpo, fim, "title", nome, tam) || !nome[0]) txtRaiz(corpo, fim, "username", nome, tam);
  return nome[0] ? PX_OK : PX_ERR_FORMATO;
}

int px_ler_bibliotecas(const char *corpo, size_t n, PxBiblioteca *out, int max) {
  const char *ai, *af, *p;
  int k = 0;
  if (!arrayDe(corpo, n, "Directory", &ai, &af)) return 0;
  p = ai + 1;
  while (k < max && (p = elemento(p, af)) != NULL) {
    const char *f = depoisElemento(p);
    char id[24] = "", tipo[16] = "", nome[96] = "";
    if (!f) break;
    if (*p == '{') {
      chaveTxt(p, f, "key", id, sizeof id);
      txtRaiz(p, f, "type", tipo, sizeof tipo);
      txtRaiz(p, f, "title", nome, sizeof nome);
      if (id[0] && (!strcmp(tipo, "movie") || !strcmp(tipo, "show"))) {
        copiar(out[k].id, sizeof out[k].id, id);
        copiar(out[k].nome, sizeof out[k].nome, nome);
        copiar(out[k].tipo, sizeof out[k].tipo, tipo[0] == 'm' ? "movie" : "series");
        k++;
      }
    }
    p = f;
  }
  return k;
}

// Artwork through the server's photo transcoder: a poster at its original size
// is several MB on a TV. The path travels percent-encoded inside url=.
static void imagem(const PxConta *c, const char *caminho, int w, int h, char *dst, size_t tam) {
  char enc[400];
  dst[0] = 0;
  if (!caminho || caminho[0] != '/' || strlen(caminho) > 300) return;
  codificar(enc, sizeof enc, caminho);
  snprintf(dst, tam, "%s/photo/:/transcode?width=%d&height=%d&minSize=1&upscale=0&url=%s&X-Plex-Token=%s",
           c->base, w, h, enc, c->token);
}

static void guidsDe(const char *ini, const char *fim, char imdb[12], long *tmdb, long *tvdb) {
  const char *gi, *gf, *p;
  imdb[0] = 0;
  *tmdb = 0;
  if (tvdb) *tvdb = 0;
  if (!blocoRaiz(ini, fim, "Guid", &gi, &gf)) return;
  p = gi + 1;
  while ((p = elemento(p, gf)) != NULL) {
    const char *f = depoisElemento(p);
    char id[80] = "";
    if (!f) break;
    if (*p == '{' && txtRaiz(p, f, "id", id, sizeof id)) {
      if (!strncmp(id, "imdb://tt", 9) && strlen(id + 7) < 12 && soDigitos(id + 9, 9)) copiar(imdb, 12, id + 7);
      else if (!strncmp(id, "tmdb://", 7) && soDigitos(id + 7, 9)) *tmdb = atol(id + 7);
      else if (tvdb && !strncmp(id, "tvdb://", 7) && soDigitos(id + 7, 9)) *tvdb = atol(id + 7);
    }
    p = f;
  }
}

static unsigned char melhorHdr(unsigned char a, unsigned char b) {
  static const unsigned char rank[] = { 0, 2, 3, 4, 1 };
  unsigned ra = a < sizeof rank ? rank[a] : 0;
  unsigned rb = b < sizeof rank ? rank[b] : 0;
  return rb > ra ? b : a;
}

// strcasestr is a GNU extension the webOS toolchain does not declare.
static int contemSemCaixa(const char *h, const char *n) {
  if (!h || !n) return 0;
  size_t ln = strlen(n);
  for (; *h; h++) if (!strncasecmp(h, n, ln)) return 1;
  return 0;
}

static unsigned char hdrDeStreamPlex(const char *w, const char *f) {
  char trc[32] = "", title[96] = "";
  if (boolRaiz(w, f, "DOVIPresent", 0)) return SRVIDX_HDR_DV;
  txtRaiz(w, f, "colorTrc", trc, sizeof trc);
  if (!strcasecmp(trc, "smpte2084")) {
    txtRaiz(w, f, "displayTitle", title, sizeof title);
    if (contemSemCaixa(title, "HDR10+") || contemSemCaixa(title, "HDR10Plus")) return SRVIDX_HDR_HDR10P;
    return SRVIDX_HDR_HDR10;
  }
  if (!strcasecmp(trc, "arib-std-b67")) return SRVIDX_HDR_HLG;
  txtRaiz(w, f, "displayTitle", title, sizeof title);
  if (contemSemCaixa(title, "Dolby") || contemSemCaixa(title, "DoVi")) return SRVIDX_HDR_DV;
  if (contemSemCaixa(title, "HDR10+") || contemSemCaixa(title, "HDR10Plus")) return SRVIDX_HDR_HDR10P;
  if (contemSemCaixa(title, "HLG")) return SRVIDX_HDR_HLG;
  if (contemSemCaixa(title, "HDR")) return SRVIDX_HDR_HDR10;
  return SRVIDX_HDR_SDR;
}

// One index row from a listing item (movie, show or episode). Only ids, the
// title hash, year, quality and the watched flag are kept.
static int linhaIndice(const char *p, const char *f, const char *serieRk, SrvIdxItem *e) {
  char tipo[16] = "", titulo[200] = "", res[16] = "";
  const char *mi, *mf, *q;
  double h = 0;
  memset(e, 0, sizeof *e);
  txtRaiz(p, f, "type", tipo, sizeof tipo);
  if (!strcmp(tipo, "movie")) e->tipo = 'm';
  else if (!strcmp(tipo, "show")) e->tipo = 's';
  else if (!strcmp(tipo, "episode")) e->tipo = 'e';
  else return 0;
  if (!chaveTxt(p, f, "ratingKey", e->item, sizeof e->item)) return 0;
  guidsDe(p, f, e->imdb, &e->tmdb, &e->tvdb);
  txtRaiz(p, f, "title", titulo, sizeof titulo);
  e->ano = (short)numRaiz(p, f, "year", 0);
  e->atualizado = (long long)numRaiz(p, f, "updatedAt", 0);
  e->visto = e->tipo == 's'
    ? numRaiz(p, f, "leafCount", 0) > 0 &&
      numRaiz(p, f, "viewedLeafCount", 0) >= numRaiz(p, f, "leafCount", 0)
    : numRaiz(p, f, "viewCount", 0) > 0;
  e->vistoMs = (long long)numRaiz(p, f, "lastViewedAt", 0) * 1000LL;
  // Same clock unit as Jellyfin ticks: both are position * 10,000,000.
  e->retomadoTicks = (long long)(numRaiz(p, f, "viewOffset", 0) * 10000.0 + 0.5);
  e->duracaoTicks = (long long)(numRaiz(p, f, "duration", 0) * 10000.0 + 0.5);
  if (blocoRaiz(p, f, "Media", &mi, &mf)) {
    for (q = mi + 1; (q = elemento(q, mf)) != NULL; ) {
      const char *qf = depoisElemento(q), *pi, *pf;
      if (!qf) break;
      if (*q == '{') {
        double hm = numRaiz(q, qf, "height", 0);
        res[0] = 0;
        txtRaiz(q, qf, "videoResolution", res, sizeof res);
        if (hm <= 0) hm = !strcasecmp(res, "4k") ? 2160 : atoi(res);
        if (hm > h) h = hm;
        if (blocoRaiz(q, qf, "Part", &pi, &pf)) {
          for (const char *pp = pi + 1; (pp = elemento(pp, pf)) != NULL; ) {
            const char *ppf = depoisElemento(pp), *si, *sf;
            if (!ppf) break;
            if (*pp == '{' && blocoRaiz(pp, ppf, "Stream", &si, &sf)) {
              for (const char *w = si + 1; (w = elemento(w, sf)) != NULL; ) {
                const char *wf = depoisElemento(w);
                if (!wf) break;
                if (*w == '{' && (int)numRaiz(w, wf, "streamType", 0) == 1)
                  e->hdr = melhorHdr(e->hdr, hdrDeStreamPlex(w, wf));
                w = wf;
              }
            }
            pp = ppf;
          }
        }
      }
      q = qf;
    }
  }
  e->altura = (unsigned short)(h >= 2000 ? 2160 : h >= 1000 ? 1080 : h >= 700 ? 720 : h > 0 ? 480 : 0);
  if (e->tipo == 'e') {
    double t = numRaiz(p, f, "parentIndex", -1), ix = numRaiz(p, f, "index", -1);
    if (t < 0 || ix <= 0 || t > 999 || ix > 30000 || !serieRk || !*serieRk) return 0;
    e->temporada = (short)t; e->episodio = (short)ix;
    copiar(e->serie, sizeof e->serie, serieRk);
  } else e->tituloHash = srvidx_titulo_hash(titulo);
  return 1;
}

int px_ler_indice(const char *corpo, size_t n, const char *serieRk, SrvIdx *x, int *total) {
  const char *mi, *mf, *ai, *af, *p;
  int vistos = 0;
  if (total) *total = 0;
  if (!blocoRaiz(corpo, corpo + n, "MediaContainer", &mi, &mf)) return PX_ERR_FORMATO;
  if (total) {
    *total = (int)numRaiz(mi, mf, "totalSize", -1);
    if (*total < 0) *total = (int)numRaiz(mi, mf, "size", 0);
  }
  if (!blocoRaiz(mi, mf, "Metadata", &ai, &af)) return 0;
  p = ai + 1;
  while ((p = elemento(p, af)) != NULL) {
    const char *f = depoisElemento(p);
    SrvIdxItem e;
    if (!f) break;
    if (*p == '{') {
      vistos++;
      if (linhaIndice(p, f, serieRk, &e)) srvidx_por(x, &e);
    }
    p = f;
  }
  return vistos;
}

// `canonico`: a Home row item with an IMDb/TMDB Guid IS that catalogue title
// (see jellyfin.c itemDeEx); without one it keeps the opaque "px:" id.
static int itemDeExRk(const PxConta *c, const char *ini, const char *fim, CatItem *it, int canonico,
                      char rkOut[24]) {
  char rk[24] = "", tipo[16] = "", caminho[320] = "", cr[16] = "", imdb[16];
  const char *bi, *bf;
  double ano, dur, r, off;
  long tmdb;
  memset(it, 0, sizeof *it);
  if (rkOut) rkOut[0] = 0;
  if (!chaveTxt(ini, fim, "ratingKey", rk, sizeof rk)) return 0;
  txtRaiz(ini, fim, "type", tipo, sizeof tipo);
  if (!strcmp(tipo, "movie")) copiar(it->tipo, sizeof it->tipo, "movie");
  else if (!strcmp(tipo, "show") || !strcmp(tipo, "episode")) copiar(it->tipo, sizeof it->tipo, "series");
  else if (!strcmp(tipo, "collection")) copiar(it->tipo, sizeof it->tipo, "group");
  else if (!strcmp(tipo, "playlist")) copiar(it->tipo, sizeof it->tipo, "list");
  else return 0;
  txtRaiz(ini, fim, "editionTitle", it->servidorEdicao, sizeof it->servidorEdicao);
  guidsDe(ini, fim, imdb, &tmdb, NULL);
  if (canonico && it->tipo[0] != 'g' && it->tipo[0] != 'l' && imdb[0])
    copiar(it->imdb, sizeof it->imdb, imdb);
  else if (canonico && it->tipo[0] != 'g' && it->tipo[0] != 'l' && tmdb > 0)
    snprintf(it->imdb, sizeof it->imdb, "tmdb:%ld", tmdb);
  else if (!jfid_montar_p(JFID_PREFIXO_PLEX, it->imdb, sizeof it->imdb, c->servidorId, rk)) return 0;
  if (rkOut && strcmp(tipo, "episode")) copiar(rkOut, 24, rk);
  txtRaiz(ini, fim, "title", it->titulo, sizeof it->titulo);
  txtRaiz(ini, fim, "summary", it->sinopse, sizeof it->sinopse);
  txtRaiz(ini, fim, "contentRating", cr, sizeof cr);
  copiar(it->classificacao, sizeof it->classificacao, cr);
  ano = numRaiz(ini, fim, "year", 0);
  dur = numRaiz(ini, fim, "duration", 0);     // milliseconds
  if (ano > 0 && dur > 0 && it->tipo[0] == 'm')
    snprintf(it->meta, sizeof it->meta, "%d · %d min", (int)ano, (int)(dur / 60000.0 + 0.5));
  else if (ano > 0) snprintf(it->meta, sizeof it->meta, "%d", (int)ano);
  r = numRaiz(ini, fim, "rating", 0);
  if (r <= 0) r = numRaiz(ini, fim, "audienceRating", 0);
  if (r > 0 && r <= 10) it->nota = (int)(r * 10.0 + 0.5);
  if (blocoRaiz(ini, fim, "Genre", &bi, &bf)) {
    const char *p = bi + 1;
    size_t k = 0;
    while ((p = elemento(p, bf)) != NULL) {
      const char *f = depoisElemento(p);
      char g[64] = "";
      if (!f) break;
      if (*p == '{' && txtRaiz(p, f, "tag", g, sizeof g) && k + strlen(g) + 4 < sizeof it->genero)
        k += (size_t)snprintf(it->genero + k, sizeof it->genero - k, "%s%s", k ? " · " : "", g);
      p = f;
    }
  }
  if (txtRaiz(ini, fim, "thumb", caminho, sizeof caminho)) imagem(c, caminho, 300, 450, it->poster, sizeof it->poster);
  caminho[0] = 0;
  if (txtRaiz(ini, fim, "art", caminho, sizeof caminho)) {
    imagem(c, caminho, 1280, 720, it->backdrop, sizeof it->backdrop);
    copiar(it->backdropCatalogo, sizeof it->backdropCatalogo, it->backdrop);
  }
  if (blocoRaiz(ini, fim, "Image", &bi, &bf)) {          // PMS 1.32+: clearLogo
    const char *p = bi + 1;
    while ((p = elemento(p, bf)) != NULL) {
      const char *f = depoisElemento(p);
      char t[24] = "", u[320] = "";
      if (!f) break;
      if (*p == '{' && txtRaiz(p, f, "type", t, sizeof t) && !strcmp(t, "clearLogo") &&
          txtRaiz(p, f, "url", u, sizeof u)) { imagem(c, u, 600, 240, it->logo, sizeof it->logo); break; }
      p = f;
    }
  }
  it->retomadoMs = (long long)numRaiz(ini, fim, "lastViewedAt", 0) * 1000LL;
  off = numRaiz(ini, fim, "viewOffset", 0);
  if (off > 0 && dur > off) {
    it->progresso = (int)(off * 100.0 / dur);
    it->restanteMin = (int)((dur - off) / 60000.0 + 0.5);
  }
  if (!strcmp(tipo, "episode")) {
    if (!chaveTxt(ini, fim, "grandparentRatingKey", rk, sizeof rk) ||
        !jfid_montar_p(JFID_PREFIXO_PLEX, it->imdb, sizeof it->imdb, c->servidorId, rk)) return 0;
    copiar(it->nomeEpisodio, sizeof it->nomeEpisodio, it->titulo);
    txtRaiz(ini, fim, "grandparentTitle", it->titulo, sizeof it->titulo);
    it->temporada = (int)numRaiz(ini, fim, "parentIndex", 0);
    it->episodio = (int)numRaiz(ini, fim, "index", 0);
  }
  copiar(it->origem, sizeof it->origem, "plex");
  return 1;
}
static int itemDeEx(const PxConta *c, const char *ini, const char *fim, CatItem *it, int canonico) {
  return itemDeExRk(c, ini, fim, it, canonico, NULL);
}
static int itemDe(const PxConta *c, const char *ini, const char *fim, CatItem *it) {
  return itemDeEx(c, ini, fim, it, 0);
}

// Demote to opaque `px:` only when distinct ratingKeys in the same row share
// a canonical GUID and at least one carries an editionTitle.
static void desambiguarEdicoes(const PxConta *c, CatItem *out, char (*rks)[24], int n) {
  if (n < 2 || !rks) return;
  unsigned char *col = calloc((size_t)n, 1);
  if (!col) return;
  for (int i = 0; i < n; i++) {
    if (!rks[i][0] || !out[i].imdb[0] || !strncmp(out[i].imdb, "px:", 3)) continue;
    for (int j = i + 1; j < n; j++) {
      if (!rks[j][0] || !out[j].imdb[0] || !strncmp(out[j].imdb, "px:", 3)) continue;
      if (!strcmp(rks[i], rks[j]) || strcmp(out[i].tipo, out[j].tipo) || strcmp(out[i].imdb, out[j].imdb))
        continue;
      if (out[i].servidorEdicao[0] || out[j].servidorEdicao[0]) {
        col[i] = 1;
        col[j] = 1;
      }
    }
  }
  for (int i = 0; i < n; i++) {
    if (col[i])
      (void)jfid_montar_p(JFID_PREFIXO_PLEX, out[i].imdb, sizeof out[i].imdb, c->servidorId, rks[i]);
  }
  free(col);
}

static int px_ler_itensEx(const PxConta *c, const char *corpo, size_t n, CatItem *out, int max, int *total, int *raw) {
  if (raw) *raw = 0;
  const char *mi, *mf, *ai, *af, *p;
  int k = 0;
  if (total) *total = 0;
  if (!blocoRaiz(corpo, corpo + n, "MediaContainer", &mi, &mf)) return PX_ERR_FORMATO;
  if (total) {
    *total = (int)numRaiz(mi, mf, "totalSize", -1);
    if (*total < 0) *total = (int)numRaiz(mi, mf, "size", 0);
  }
  if (!blocoRaiz(mi, mf, "Metadata", &ai, &af)) return 0;
  char (*rks)[24] = max > 0 ? calloc((size_t)max, sizeof *rks) : NULL;
  p = ai + 1;
  while (k < max && (p = elemento(p, af)) != NULL) {
    const char *f = depoisElemento(p);
    if (!f) break;
    if (raw) (*raw)++;
    if (*p == '{' && itemDeExRk(c, p, f, &out[k], 1, rks ? rks[k] : NULL)) k++;
    p = f;
  }
  desambiguarEdicoes(c, out, rks, k);
  free(rks);
  return k;
}

int px_ler_itens(const PxConta *c, const char *corpo, size_t n, CatItem *out, int max, int *total) {
  return px_ler_itensEx(c, corpo, n, out, max, total, NULL);
}

int px_ler_detalhe(const PxConta *c, const char *corpo, size_t n, CatItem *out) {
  const char *ai, *af, *p, *bi, *bf;
  if (!arrayDe(corpo, n, "Metadata", &ai, &af)) return PX_ERR_FORMATO;
  p = elemento(ai + 1, af);
  if (!p || *p != '{') return PX_ERR_FORMATO;
  af = depoisElemento(p);
  if (!af || !itemDe(c, p, af, out)) return PX_ERR_FORMATO;
  if (blocoRaiz(p, af, "Role", &bi, &bf)) {
    const char *q = bi + 1;
    while ((q = elemento(q, bf)) != NULL && out->nElenco < CAT_ELENCO_MAX) {
      const char *f = depoisElemento(q);
      char nome[64] = "", papel[64] = "", foto[320] = "";
      if (!f) break;
      if (*q == '{' && txtRaiz(q, f, "tag", nome, sizeof nome) && nome[0]) {
        int k = out->nElenco++;
        txtRaiz(q, f, "role", papel, sizeof papel);
        copiar(out->elenco[k].nome, sizeof out->elenco[k].nome, nome);
        copiar(out->elenco[k].papel, sizeof out->elenco[k].papel, papel);
        // Cast photos are usually absolute plex.tv/metadata URLs; a server
        // path would need the token and is skipped.
        if (txtRaiz(q, f, "thumb", foto, sizeof foto) && !strncmp(foto, "https://", 8))
          copiar(out->elenco[k].foto, sizeof out->elenco[k].foto, foto);
      }
      q = f;
    }
  }
  if (blocoRaiz(p, af, "Director", &bi, &bf)) {
    const char *q = bi + 1;
    size_t kd = 0;
    while ((q = elemento(q, bf)) != NULL) {
      const char *f = depoisElemento(q);
      char nome[64] = "";
      if (!f) break;
      if (*q == '{' && txtRaiz(q, f, "tag", nome, sizeof nome) && nome[0] &&
          kd + strlen(nome) + 3 < sizeof out->direcao)
        kd += (size_t)snprintf(out->direcao + kd, sizeof out->direcao - kd, "%s%s", kd ? ", " : "", nome);
      q = f;
    }
  }
  return PX_OK;
}

static int px_ler_episodio_obj(const PxConta *c, const char *p, const char *f, CatEp *ep) {
  char rk[24] = "", data[32] = "", thumb[320] = "";
  double t = numRaiz(p, f, "parentIndex", -1), ix = numRaiz(p, f, "index", 0), dur;
  memset(ep, 0, sizeof *ep);
  if (!chaveTxt(p, f, "ratingKey", rk, sizeof rk) || t < 0 || ix <= 0 || t >= 1000 || ix >= 100000 ||
      !jfid_montar_p(JFID_PREFIXO_PLEX, ep->vid, sizeof ep->vid, c->servidorId, rk)) return 0;
  ep->temporada = (int)t; ep->episodio = (int)ix;
  txtRaiz(p, f, "title", ep->nome, sizeof ep->nome);
  txtRaiz(p, f, "summary", ep->sinopse, sizeof ep->sinopse);
  dur = numRaiz(p, f, "duration", 0);
  if (dur > 0) snprintf(ep->duracao, sizeof ep->duracao, "%d min", (int)(dur / 60000.0 + 0.5));
  if (txtRaiz(p, f, "originallyAvailableAt", data, sizeof data) && strlen(data) >= 10) {
    snprintf(ep->dataIso, sizeof ep->dataIso, "%s", data);
    snprintf(ep->data, sizeof ep->data, "%.2s/%.2s/%.4s", data + 8, data + 5, data);
  }
  if (txtRaiz(p, f, "thumb", thumb, sizeof thumb)) imagem(c, thumb, 640, 360, ep->thumb, sizeof ep->thumb);
  return 1;
}
int px_ler_episodios(const PxConta *c, const char *corpo, size_t n, CatEp *out, int max) {
  const char *ai, *af, *p;
  int k = 0;
  if (!arrayDe(corpo, n, "Metadata", &ai, &af)) return 0;
  p = ai + 1;
  while (k < max && (p = elemento(p, af)) != NULL) {
    const char *f = depoisElemento(p);
    if (!f) break;
    if (*p == '{') k += px_ler_episodio_obj(c, p, f, &out[k]);
    p = f;
  }
  return k;
}

int px_ler_episodio_rk(const char *corpo, size_t n, int temp, int ep, char *rk, size_t tam) {
  const char *ai, *af, *p;
  if (tam) rk[0] = 0;
  if (!arrayDe(corpo, n, "Metadata", &ai, &af)) return PX_ERR_FORMATO;
  p = ai + 1;
  while ((p = elemento(p, af)) != NULL) {
    const char *f = depoisElemento(p);
    if (!f) break;
    if (*p == '{' && (int)numRaiz(p, f, "parentIndex", -1) == temp && (int)numRaiz(p, f, "index", -1) == ep &&
        chaveTxt(p, f, "ratingKey", rk, tam))
      return 1;
    p = f;
  }
  return 0;
}

// "tt0111161", "tt0944947:2:5", "tmdb:278", "tmdb:1399:1:3" (srvidx.h).
int px_id_titulo(const char *id, char imdb[16], long *tmdb, int *temp, int *ep) {
  return srvidx_id_titulo(id, imdb, tmdb, temp, ep);
}

// --------------------------------------------------------- direct play gate
// Plex containers are "mkv", "mp4", "mpegts"...; the capability lists of
// jellyfin.c say "ts". DTS is "dca" (and "dca-ma") on Plex.
static const char *contNome(const char *c) { return !strcasecmp(c, "mpegts") ? "ts" : c; }

int px_ler_midias(const char *corpo, size_t n, PxMidiaInfo *out, int max) {
  const char *ai, *af, *p, *mi, *mf;
  int k = 0;
  if (!arrayDe(corpo, n, "Metadata", &ai, &af)) return PX_ERR_FORMATO;
  p = elemento(ai + 1, af);
  if (!p || *p != '{') return PX_ERR_FORMATO;
  af = depoisElemento(p);
  if (!af || !blocoRaiz(p, af, "Media", &mi, &mf)) return PX_ERR_FORMATO;
  p = mi + 1;
  while (k < max && (p = elemento(p, mf)) != NULL) {
    const char *f = depoisElemento(p), *pi, *pf, *q;
    PxMidiaInfo *m = &out[k];
    if (!f) break;
    memset(m, 0, sizeof *m);
    if (*p == '{') {
      txtRaiz(p, f, "container", m->cont, sizeof m->cont);
      txtRaiz(p, f, "videoCodec", m->vcod, sizeof m->vcod);
      txtRaiz(p, f, "audioCodec", m->acod, sizeof m->acod);
      // The SELECTED tracks decide: a file whose default audio is DTS but that
      // also has an AC3 track still plays the DTS one unless told otherwise.
      if (blocoRaiz(p, f, "Part", &pi, &pf) && (q = elemento(pi + 1, pf)) != NULL && *q == '{') {
        const char *qf = depoisElemento(q), *si, *sf, *w;
        if (qf && blocoRaiz(q, qf, "Stream", &si, &sf)) {
          w = si + 1;
          while ((w = elemento(w, sf)) != NULL) {
            const char *wf = depoisElemento(w);
            if (!wf) break;
            if (*w == '{' && boolRaiz(w, wf, "selected", 0)) {
              int t = (int)numRaiz(w, wf, "streamType", 0);
              if (t == 2) txtRaiz(w, wf, "codec", m->acod, sizeof m->acod);
              else if (t == 3) txtRaiz(w, wf, "codec", m->leg, sizeof m->leg);
            }
            w = wf;
          }
        }
      }
    }
    k++;
    p = f;
  }
  return k;
}

int px_video_suportado(JfBackend b, const char *vcod) {
  const char *cont, *vid, *aud;
  return jf_capacidades(b, &cont, &vid, &aud) && jf_lista_tem(vid, vcod);
}

// The TV's own table first: Plex is never asked to approve what this pipeline
// is known not to open (DTS/TrueHD on every backend here, PGS/VobSub burned
// subtitles, HEVC on the desktop build).
int px_direto_suportado(JfBackend b, const PxMidiaInfo *m) {
  const char *cont, *vid, *aud;
  if (!m || !jf_capacidades(b, &cont, &vid, &aud)) return 0;
  if (!jf_lista_tem(cont, contNome(m->cont)) || !jf_lista_tem(vid, m->vcod)) return 0;
  if (m->acod[0] && !jf_lista_tem(aud, m->acod)) return 0;
  if (m->leg[0] && (!strcasecmp(m->leg, "pgs") || !strcasecmp(m->leg, "vobsub") ||
                    !strcasecmp(m->leg, "dvd_subtitle") || !strcasecmp(m->leg, "hdmv_pgs_subtitle")))
    return 0;
  return 1;
}

// X-Plex-Client-Profile-Extra with the same table, so the server's decision
// is made against what this TV opens and not against a generic profile.
int px_perfil_extra(JfBackend b, char *dst, size_t tam) {
  const char *cont, *vid, *aud;
  char c2[96];
  size_t k = 0;
  const char *p;
  if (!jf_capacidades(b, &cont, &vid, &aud)) return 0;
  for (p = cont; *p && k + 8 < sizeof c2;) {
    size_t n = strcspn(p, ",");
    if (n == 2 && !strncmp(p, "ts", 2)) k += (size_t)snprintf(c2 + k, sizeof c2 - k, "%smpegts", k ? "," : "");
    else k += (size_t)snprintf(c2 + k, sizeof c2 - k, "%s%.*s", k ? "," : "", (int)n, p);
    p += n;
    if (*p == ',') p++;
  }
  return snprintf(dst, tam,
                  "add-transcode-target(type=videoProfile&context=streaming&protocol=hls&container=mpegts"
                  "&videoCodec=h264&audioCodec=aac,ac3)"
                  "+add-direct-play-profile(type=videoProfile&container=%s&videoCodec=%s&audioCodec=%s"
                  "&subtitleCodec=srt,ass,ssa,webvtt)", c2, vid, aud) < (int)tam;
}

// /video/:/transcode/universal/decision. directPlayDecisionCode 1000 is "Direct
// play OK"; any other code says no. Without the code, the first Part's
// "decision" decides. Nothing readable: unknown (the caller keeps its own
// table's verdict).
int px_ler_decisao(const char *corpo, size_t n) {
  const char *mi, *mf, *ai, *af, *p, *f, *bi, *bf, *q;
  double cod;
  char dec[24] = "";
  if (!corpo || !blocoRaiz(corpo, corpo + n, "MediaContainer", &mi, &mf)) return PX_DEC_DESCONHECIDO;
  cod = numRaiz(mi, mf, "directPlayDecisionCode", -1);
  if (cod >= 0) return cod == 1000 ? PX_DEC_DIRETO : PX_DEC_NAO;
  if (!blocoRaiz(mi, mf, "Metadata", &ai, &af) || !(p = elemento(ai + 1, af)) || *p != '{' ||
      !(f = depoisElemento(p)) || !blocoRaiz(p, f, "Media", &bi, &bf) || !(q = elemento(bi + 1, bf)) || *q != '{')
    return PX_DEC_DESCONHECIDO;
  f = depoisElemento(q);
  if (!f || !blocoRaiz(q, f, "Part", &bi, &bf) || !(q = elemento(bi + 1, bf)) || *q != '{' ||
      !(f = depoisElemento(q)) || !txtRaiz(q, f, "decision", dec, sizeof dec) || !dec[0])
    return PX_DEC_DESCONHECIDO;
  return !strcmp(dec, "directplay") ? PX_DEC_DIRETO : PX_DEC_NAO;
}

// --------------------------------------------------------- playback sources
static void descreverMidia(const char *mi, const char *mf, Stream *s, int metodo, const char *versaoNome) {
  char vcod[16] = "", acod[16] = "", trc[24] = "", cont[16] = "", res[16] = "";
  int altura = 0, canais = 0, dovi = 0;
  const char *pi, *pf, *q;
  double h = numRaiz(mi, mf, "height", 0);
  txtRaiz(mi, mf, "videoCodec", vcod, sizeof vcod);
  txtRaiz(mi, mf, "audioCodec", acod, sizeof acod);
  txtRaiz(mi, mf, "container", cont, sizeof cont);
  txtRaiz(mi, mf, "videoResolution", res, sizeof res);
  canais = (int)numRaiz(mi, mf, "audioChannels", 0);
  altura = (int)h;
  if (!altura) altura = !strcmp(res, "4k") ? 2160 : atoi(res);
  if (blocoRaiz(mi, mf, "Part", &pi, &pf)) {
    q = elemento(pi + 1, pf);
    if (q && *q == '{') {
      const char *qf = depoisElemento(q), *si, *sf;
      if (qf && blocoRaiz(q, qf, "Stream", &si, &sf)) {
        const char *w = si + 1;
        while ((w = elemento(w, sf)) != NULL) {
          const char *f = depoisElemento(w);
          int tipo;
          if (!f) break;
          tipo = *w == '{' ? (int)numRaiz(w, f, "streamType", 0) : 0;
          if (tipo == 1 && !trc[0]) {
            txtRaiz(w, f, "colorTrc", trc, sizeof trc);
            dovi = boolRaiz(w, f, "DOVIPresent", 0);
          }
          w = f;
        }
      }
    }
  }
  if (altura >= 2000) s->altura = 2160;
  else if (altura >= 1000) s->altura = 1080;
  else if (altura >= 700) s->altura = 720;
  else s->altura = altura;
  s->dolbyVision = dovi;
  {
    char *u;
    for (u = vcod; *u; u++) *u = (char)toupper((unsigned char)*u);
    for (u = acod; *u; u++) *u = (char)toupper((unsigned char)*u);
    for (u = cont; *u; u++) *u = (char)toupper((unsigned char)*u);
  }
  {
    // The current decision route tests Direct Play only. HLS conversion is
    // decided later by PMS; do not present the local codec estimate as fact.
    const char *m = metodo == PX_METODO_DIRETO ? "Direct play" : "HLS";
    if (s->altura) snprintf(s->rotulo, sizeof s->rotulo, "%dp · %s", s->altura, m);
    else copiar(s->rotulo, sizeof s->rotulo, m);
  }
  {
    size_t n = (size_t)snprintf(s->descricao, sizeof s->descricao, "%s\n%s",
                                versaoNome && *versaoNome ? versaoNome : "Plex", vcod);
    const char *faixa = dovi ? "Dolby Vision" : !strcmp(trc, "smpte2084") ? "HDR10" : !strcmp(trc, "arib-std-b67") ? "HLG" : "";
    if (n < sizeof s->descricao && faixa[0]) n += (size_t)snprintf(s->descricao + n, sizeof s->descricao - n, " · %s", faixa);
    if (n < sizeof s->descricao && acod[0])
      n += (size_t)snprintf(s->descricao + n, sizeof s->descricao - n, " · %s%s", acod,
                            canais >= 8 ? " 7.1" : canais > 2 ? " 5.1" : "");
    if (n < sizeof s->descricao && metodo == PX_METODO_DIRETO && cont[0])
      snprintf(s->descricao + n, sizeof s->descricao - n, " · %s", cont);
  }
}

static void novoSessao(char *dst, size_t tam) {
  unsigned char b[6];
  int fd = open("/dev/urandom", O_RDONLY), ok = 0, i;
  if (fd >= 0) { ok = read(fd, b, sizeof b) == (ssize_t)sizeof b; close(fd); }
  if (!ok) {
    unsigned long long x = agoraMs() ^ ((unsigned long long)getpid() << 20);
    for (i = 0; i < 6; i++) b[i] = (unsigned char)(x >> (i * 8));
  }
  snprintf(dst, tam, "nuvio%02x%02x%02x%02x%02x%02x", b[0], b[1], b[2], b[3], b[4], b[5]);
}

int px_ler_fontes(const PxConta *c, const char *rk, const char *corpo, size_t n,
                  const signed char *direto, PxPlayback *out) {
  const char *ai, *af, *p, *mi, *mf;
  double durItem;
  char edicao[sizeof out->sessao[0].edicao] = "";
  int idx = 0, nInfo;
  PxMidiaInfo info[PX_FONTES_MAX];
  JfBackend b = jellyfin_backend();
  memset(out, 0, sizeof *out);
  memset(info, 0, sizeof info);
  nInfo = px_ler_midias(corpo, n, info, PX_FONTES_MAX);
  if (nInfo < 0) nInfo = 0;
  if (!arrayDe(corpo, n, "Metadata", &ai, &af)) return PX_ERR_FORMATO;
  p = elemento(ai + 1, af);
  if (!p || *p != '{') return PX_ERR_FORMATO;
  af = depoisElemento(p);
  if (!af || !blocoRaiz(p, af, "Media", &mi, &mf)) return PX_ERR_FORMATO;
  durItem = numRaiz(p, af, "duration", 0);
  txtRaiz(p, af, "editionTitle", edicao, sizeof edicao);
  p = mi + 1;
  while (out->n < PX_FONTES_MAX && (p = elemento(p, mf)) != NULL) {
    const char *f = depoisElemento(p), *pi, *pf, *q;
    char key[400] = "", cont[16] = "", nomeV[160], midiaId[sizeof out->sessao[0].midiaId] = "";
    double dur, tam;
    int k;
    if (!f) break;
    if (*p != '{') { p = f; idx++; continue; }
    const char *midia = valorRaiz(p, f, "id");
    if (midia && *midia == '"') txtRaiz(p, f, "id", midiaId, sizeof midiaId);
    else if (midia) {
      size_t digitos = strspn(midia, "0123456789");
      if (digitos && digitos < sizeof midiaId && strchr(" \r\t\n,}", midia[digitos])) {
        memcpy(midiaId, midia, digitos);
        midiaId[digitos] = 0;
      }
    }
    if (!soDigitos(midiaId, sizeof midiaId - 1)) midiaId[0] = 0;
    dur = numRaiz(p, f, "duration", durItem);
    txtRaiz(p, f, "container", cont, sizeof cont);
    key[0] = 0; tam = 0; q = NULL;
    if (blocoRaiz(p, f, "Part", &pi, &pf) && (q = elemento(pi + 1, pf)) != NULL && *q == '{') {
      const char *qf = depoisElemento(q);
      if (qf) { txtRaiz(q, qf, "key", key, sizeof key); tam = numRaiz(q, qf, "size", 0); }
    }
    if (edicao[0]) snprintf(nomeV, sizeof nomeV, "%s · v%d", edicao, idx + 1);
    else snprintf(nomeV, sizeof nomeV, "Plex · v%d", idx + 1);
    // Only server-relative part keys are accepted: the key is pasted into the
    // stream URL together with the token.
    if (strncmp(key, "/library/parts/", 15) || strpbrk(key, " \"'<>\\\r\n") ) { p = f; idx++; continue; }
    for (k = 0; k < 2 && out->n < PX_FONTES_MAX; k++) {
      PxSessaoPlay *sp = &out->sessao[out->n];
      Stream *s = &out->fonte[out->n];
      int metodo, pode;
      // DIRECT PLAY ONLY WHEN IT CAN WORK: this TV's table says so AND the
      // server's decision did not refuse it (direto[idx]: 1 yes, 0 no, -1 the
      // server could not tell). Before this every Part was "Direct play", and
      // a DTS/TrueHD/PGS file gave a black screen or no sound.
      pode = idx < nInfo && px_direto_suportado(b, &info[idx]) && (!direto || direto[idx] != PX_DEC_NAO);
      if (k == 0 && !pode) continue;
      // The HLS alternative: always for the first version, and for any version
      // that cannot play directly. With a video codec this TV opens the server
      // copies the video and converts only what it must (direct stream).
      if (k == 1 && (c->playback.direto || (idx != 0 && pode))) continue;
      metodo = k == 0 ? PX_METODO_DIRETO
             : idx < nInfo && px_video_suportado(b, info[idx].vcod) ? PX_METODO_STREAM : PX_METODO_TRANSCODE;
      memset(sp, 0, sizeof *sp);
      memset(s, 0, sizeof *s);
      copiar(sp->ratingKey, sizeof sp->ratingKey, rk);
      copiar(sp->midiaId, sizeof sp->midiaId, midiaId);
      copiar(sp->edicao, sizeof sp->edicao, edicao);
      sp->midia = idx;
      sp->metodo = metodo;
      sp->duracaoMs = dur > 0 ? (long long)dur : 0;
      char sid[sizeof sp->sessaoId];
      novoSessao(sid, sizeof sid);
      copiar(sp->sessaoId, sizeof sp->sessaoId, sid);
      if (metodo == PX_METODO_DIRETO)
        snprintf(sp->url, sizeof sp->url, "%s%s?X-Plex-Token=%s", c->base, key, c->token);
      else
        snprintf(sp->url, sizeof sp->url,
                 "%s/video/:/transcode/universal/start.m3u8?path=%%2Flibrary%%2Fmetadata%%2F%s&mediaIndex=%d"
                 "&partIndex=0&protocol=hls&fastSeek=1&directPlay=0&directStream=1&subtitleSize=100"
                 "&audioBoost=100&maxVideoBitrate=%d&offset=0&X-Plex-Platform=Nuvio"
                 "&X-Plex-Product=Nuvio&X-Plex-Client-Identifier=%s&X-Plex-Session-Identifier=%s"
                 "&X-Plex-Token=%s", c->base, rk, idx, srv_playback_bitrate(c->playback, SRV_PX_BITRATE_MAX) / 1000, c->dispositivoId, sid, c->token);
      copiar(s->url, sizeof s->url, sp->url);
      copiar(s->provedor, sizeof s->provedor, "Plex");
      s->fileIdx = -1;
      if (q && *q == '{') txtRaiz(q, depoisElemento(q), "file", s->arquivo, sizeof s->arquivo);
      copiar(s->container, sizeof s->container, cont);
      s->mp4 = metodo == PX_METODO_DIRETO && (!strcmp(cont, "mp4") || !strcmp(cont, "m4v"));
      s->tamanhoBytes = metodo == PX_METODO_DIRETO && tam > 0 ? (uint64_t)tam : 0;
      // Original file size is useful in Sources even when playback uses HLS.
      // Exact playback bytes remain unknown for StreamFit on transformed streams.
      s->tamanhoMB = tam > 0 ? (long)(tam / (1024u * 1024u)) : 0;
      snprintf(s->bingeGroup, sizeof s->bingeGroup, "plex|%s", px_metodo_nome(metodo));
      descreverMidia(p, f, s, metodo, nomeV);
      out->n++;
    }
    p = f;
    idx++;
  }
  return PX_OK;
}

// ------------------------------------------------------------ requests
// Preparation binds only its own RedeJob. Foreground/PIN/report requests
// retain their existing transport behavior; compiler TLS is avoided for Tizen.
typedef struct {
  const PlexPreparo *preparo;
  int (*cancelado)(void *);
  void *ctx;
} PxPreparoCancelamento;
static pthread_key_t preparoChave;
static pthread_once_t preparoUma = PTHREAD_ONCE_INIT;
static int preparoChaveCriada;
static void preparoIniciar(void) { preparoChaveCriada = pthread_key_create(&preparoChave, NULL) == 0; }
static int preparoInterrompido(void *u);
typedef struct { PxPreparoCancelamento *preparo; int (*cancelado)(void *); void *ctx; } PxPedidoCancelamento;
static int pedidoInterrompido(void *u) {
  PxPedidoCancelamento *p = u;
  if (!p) return 0;
  if (p->preparo) {
    if (p->preparo->preparo) { if (preparoInterrompido(p->preparo)) return 1; }
    else if (p->preparo->cancelado && p->preparo->cancelado(p->preparo->ctx)) return 1;
  }
  return p->cancelado && p->cancelado(p->ctx);
}

// One request. Logs operation/status/latency only: never the URL (the host can
// be a private address, the query can carry a token).
static int pedirEx(const PxConta *c, const char *url, const char *token, const char *metodo,
                   const char *operacao, unsigned prazo, RedeJob *job, RedeResposta *r,
                   const char *extra, int (*cancelado)(void *), void *cancelCtx);
static int pedir(const PxConta *c, const char *url, const char *token, const char *metodo,
                 const char *operacao, unsigned prazo, RedeJob *job, RedeResposta *r) {
  return pedirEx(c, url, token, metodo, operacao, prazo, job, r, NULL, NULL, NULL);
}
// `extra`: one more complete header line ("Name: value"), or NULL.
static int pedirEx(const PxConta *c, const char *url, const char *token, const char *metodo,
                   const char *operacao, unsigned prazo, RedeJob *job, RedeResposta *r,
                   const char *extra, int (*cancelado)(void *), void *cancelCtx) {
  char tok[120], did[96], dev[64], cab[8][200];
  const char *cabs[11];
  int k = 0, i;
  RedePedido p;
  memset(r, 0, sizeof *r);
  if (!(rede_pedido_capacidades() & REDE_CAP_JOB)) return PX_ERR_INDISPONIVEL;
  if (!url || !*url) return PX_ERR_ENTRADA;
  campoCab(did, sizeof did, c && c->dispositivoId[0] ? c->dispositivoId : "nuvio");
  campoCab(dev, sizeof dev, c && c->dispositivoNome[0] ? c->dispositivoNome : nomeBackend());
  snprintf(cab[0], sizeof cab[0], "Accept: application/json");
  snprintf(cab[1], sizeof cab[1], "X-Plex-Product: Nuvio");
  snprintf(cab[2], sizeof cab[2], "X-Plex-Version: %s", NV_PX_VERSAO);
  snprintf(cab[3], sizeof cab[3], "X-Plex-Client-Identifier: %s", did);
  snprintf(cab[4], sizeof cab[4], "X-Plex-Platform: Nuvio");
  snprintf(cab[5], sizeof cab[5], "X-Plex-Device-Name: %s", dev);
  for (i = 0; i < 6; i++) cabs[k++] = cab[i];
  tok[0] = 0;
  if (token && *token) {
    campoCab(tok + 0, sizeof tok, token);   // sanitised copy for the header value
    snprintf(cab[6], sizeof cab[6], "X-Plex-Token: %.150s", tok);
    cabs[k++] = cab[6];
  }
  if (extra && *extra) cabs[k++] = extra;
  cabs[k] = NULL;
  memset(&p, 0, sizeof p);
  p.metodo = metodo;
  p.url = url;
  p.cabecalhos = cabs;
  p.prazo_ms = prazo ? prazo : PX_PRAZO_MS;
  p.max_bytes = PX_CORPO_MAX;
  p.seguir = 1;
  p.mesmo_host = 1;   // a redirect never takes this request to another machine
  p.job = job;
  pthread_once(&preparoUma, preparoIniciar);
  PxPreparoCancelamento *preparoCancel = preparoChaveCriada ? pthread_getspecific(preparoChave) : NULL;
  PxPedidoCancelamento interrupcao = { preparoCancel, cancelado, cancelCtx };
  if (interrupcao.preparo || interrupcao.cancelado) {
    if (pedidoInterrompido(&interrupcao)) { r->erro = REDE_CANCELADO; return PX_ERR_CANCELADO; }
    p.parar = pedidoInterrompido;
    p.parar_usuario = &interrupcao;
  }
  // #290: only the configured personal server (c->base) may skip certificate
  // verification, and only on its own origin (rede.h). plex.tv keeps it.
  if (c && c->base[0]) {
    size_t bl = strlen(c->base);
    if (!strncmp(url, c->base, bl) && (!url[bl] || url[bl] == '/' || url[bl] == '?')) {
      p.tls_pessoal = 1;
      if (!strncmp(url, "https://", 8)) {
        static int avisado;
        if (!avisado) { avisado = 1; printf("[plex] TLS: certificado nao verificado (servidor pessoal)\n"); }
      }
    }
  }
  rede_pedir(&p, r);
  apagarSegredo(tok, sizeof tok);
  apagarSegredo(cab, sizeof cab);
  printf("[plex] %s: HTTP %d, %u ms%s\n", operacao, r->status, r->ms,
         r->erro == REDE_OK ? "" : r->erro == REDE_CANCELADO || r->erro == REDE_GERACAO
                                   ? " (cancelled)" : " (transport)");
  fflush(stdout);
  if (r->erro == REDE_CANCELADO || r->erro == REDE_GERACAO) { rede_resposta_limpar(r); return PX_ERR_CANCELADO; }
  if (r->erro == REDE_INDISPONIVEL) { rede_resposta_limpar(r); return PX_ERR_INDISPONIVEL; }
  if (r->erro != REDE_OK) { rede_resposta_limpar(r); return PX_ERR_REDE; }
  if (r->status == 401 || r->status == 403) { rede_resposta_limpar(r); return PX_ERR_AUTH; }
  if (r->status < 200 || r->status >= 300) {
    int s = r->status;
    rede_resposta_limpar(r);
    return s == 404 ? PX_ERR_EXPIRADO : PX_ERR_HTTP;
  }
  return PX_OK;
}

static int pedirServidorCancel(const PxConta *c, const char *caminho, const char *metodo, const char *op,
                         unsigned prazo, RedeJob *job, RedeResposta *r, int (*cancelado)(void *), void *cancelCtx) {
  char url[1400];
  int e;
  if (!c->base[0] || snprintf(url, sizeof url, "%s%s", c->base, caminho) >= (int)sizeof url) return PX_ERR_ENTRADA;
  e = pedirEx(c, url, c->token, metodo, op, prazo, job, r, NULL, cancelado, cancelCtx);
  return e == PX_ERR_EXPIRADO ? PX_ERR_HTTP : e;   // 404 on a library route is just "not found"
}
static int pedirServidor(const PxConta *c, const char *caminho, const char *metodo, const char *op,
                         unsigned prazo, RedeJob *job, RedeResposta *r) {
  return pedirServidorCancel(c, caminho, metodo, op, prazo, job, r, NULL, NULL);
}

int px_pin_criar(const PxConta *c, RedeJob *job, char *id, size_t ni, char *codigo, size_t nc, int *expiraSeg) {
  RedeResposta r;
  char tok[8];
  int e = pedir(c, PX_TV "/api/v2/pins?strong=false", NULL, "POST", "pin create", 0, job, &r);
  if (e) return e;
  e = px_ler_pin(r.corpo, r.n_corpo, id, ni, codigo, nc, expiraSeg, tok, sizeof tok);
  rede_resposta_limpar(&r);
  if (e < 0) return e;
  return id[0] && codigo[0] ? PX_OK : PX_ERR_FORMATO;
}

int px_pin_conferir(const PxConta *c, RedeJob *job, const char *id, char *token, size_t nt) {
  RedeResposta r;
  char url[160], idr[24], cod[8];
  int e, exp;
  if (!soDigitos(id, 18)) return PX_ERR_ENTRADA;
  snprintf(url, sizeof url, PX_TV "/api/v2/pins/%s", id);
  e = pedir(c, url, NULL, "GET", "pin poll", 0, job, &r);
  if (e) return e;
  e = px_ler_pin(r.corpo, r.n_corpo, idr, sizeof idr, cod, sizeof cod, &exp, token, nt);
  apagarSegredo(r.corpo, r.n_corpo);
  rede_resposta_limpar(&r);
  return e;
}

int px_recursos(const PxConta *c, RedeJob *job, PxServidor *out, int max) {
  RedeResposta r;
  int e = pedir(c, PX_TV "/api/v2/resources?includeHttps=1&includeRelay=1&includeIPv6=0", c->tokenConta,
                "GET", "resources", PX_PRAZO_LISTA_MS, job, &r);
  if (e) return e;
  e = px_ler_recursos(r.corpo, r.n_corpo, out, max);
  apagarSegredo(r.corpo, r.n_corpo);    // carries every server's access token
  rede_resposta_limpar(&r);
  return e;
}

// Probes the candidate connections in order and keeps the first one that
// answers /identity AS this server. The probe sends no token: /identity is
// public and the address came from plex.tv, but a token has no business on a
// probe that may hit a stale LAN address.
int px_escolher(PxConta *c, RedeJob *job, const PxServidor *s) {
  char cand[PX_CON_MAX * 2 + 2][320];
  int n = px_candidatas(s, cand, PX_CON_MAX * 2), i;
  for (i = 0; i < n; i++) {
    RedeResposta r;
    PxConta probe = *c;
    char url[360], id[64] = "", ver[24] = "";
    int e;
    snprintf(url, sizeof url, "%s/identity", cand[i]);
    copiar(probe.base, sizeof probe.base, cand[i]);
    e = pedir(&probe, url, NULL, "GET", "server probe", PX_PRAZO_SONDA_MS, job, &r);
    apagarSegredo(&probe, sizeof probe);
    if (e == PX_ERR_CANCELADO) return e;
    if (e) continue;
    e = px_ler_identidade(r.corpo, r.n_corpo, id, sizeof id, ver, sizeof ver);
    rede_resposta_limpar(&r);
    if (e != PX_OK || strcasecmp(id, s->id)) continue;     // another server on that address
    copiar(c->base, sizeof c->base, cand[i]);
    if (strcasecmp(c->servidorId, s->id)) c->playback = (SrvPlayback){0};
    copiar(c->servidorId, sizeof c->servidorId, s->id);
    copiar(c->servidorNome, sizeof c->servidorNome, s->nome);
    copiar(c->versao, sizeof c->versao, ver[0] ? ver : s->versao);
    copiar(c->token, sizeof c->token, s->token[0] ? s->token : c->tokenConta);
    return PX_OK;
  }
  return PX_ERR_SEM_SERVIDOR;
}

int px_bibliotecas(const PxConta *c, RedeJob *job, PxBiblioteca *out, int max) {
  RedeResposta r;
  int e = pedirServidor(c, "/library/sections", "GET", "libraries", PX_PRAZO_LISTA_MS, job, &r), n;
  if (e) return e;
  n = px_ler_bibliotecas(r.corpo, r.n_corpo, out, max);
  rede_resposta_limpar(&r);
  return n;
}

static void caminhoSecao(char *dst, size_t tam, const char *secao, int inicio, int limite, const char *extra) {
  snprintf(dst, tam, "/library/sections/%s/all?includeGuids=1&sort=addedAt:desc%s"
           "&X-Plex-Container-Start=%d&X-Plex-Container-Size=%d", secao, extra, inicio, limite);
}

static int px_itensEx(const PxConta *c, RedeJob *job, const char *secao, int inicio, int limite,
             CatItem *out, int max, int *total, int *raw);
int px_itens(const PxConta *c, RedeJob *job, const char *secao, int inicio, int limite,
             CatItem *out, int max, int *total) {
  return px_itensEx(c, job, secao, inicio, limite, out, max, total, NULL);
}
static int px_itensEx(const PxConta *c, RedeJob *job, const char *secao, int inicio, int limite,
             CatItem *out, int max, int *total, int *raw) {
  RedeResposta r;
  char caminho[256];
  int e, n;
  if (total) *total = 0;
  if (!soDigitos(secao, 12) || inicio < 0 || limite <= 0) return PX_ERR_ENTRADA;
  if (limite > 100) limite = 100;
  caminhoSecao(caminho, sizeof caminho, secao, inicio, limite, "");
  e = pedirServidor(c, caminho, "GET", "library items", PX_PRAZO_LISTA_MS, job, &r);
  if (e) return e;
  n = px_ler_itensEx(c, r.corpo, r.n_corpo, out, max, total, raw);
  rede_resposta_limpar(&r);
  return n;
}

// `desde` > 0: only items updated after it (Plex filter "updatedAt>>=",
// strictly greater). limite 0 is the cheap count check (totalSize only).
int px_indice(const PxConta *c, RedeJob *job, const char *secao, int inicio, int limite,
              long long desde, SrvIdx *x, int *total) {
  RedeResposta r;
  char caminho[320], extra[48] = "";
  int e, n;
  if (total) *total = 0;
  if (!soDigitos(secao, 12) || inicio < 0 || limite < 0 || limite > 500) return PX_ERR_ENTRADA;
  if (desde > 0) snprintf(extra, sizeof extra, "&updatedAt%%3E%%3E=%lld", desde - 1);
  caminhoSecao(caminho, sizeof caminho, secao, inicio, limite, extra);
  e = pedirServidor(c, caminho, "GET", "library index", PX_PRAZO_LISTA_MS, job, &r);
  if (e) return e;
  n = px_ler_indice(r.corpo, r.n_corpo, NULL, x, total);
  rede_resposta_limpar(&r);
  return n;
}

int px_indice_episodios(const PxConta *c, RedeJob *job, const char *serieRk, SrvIdx *x) {
  RedeResposta r;
  char caminho[160];
  int e, n;
  if (!soDigitos(serieRk, 20)) return PX_ERR_ENTRADA;
  snprintf(caminho, sizeof caminho, "/library/metadata/%s/allLeaves?includeGuids=1"
           "&X-Plex-Container-Start=0&X-Plex-Container-Size=2000", serieRk);
  e = pedirServidor(c, caminho, "GET", "episode index", PX_PRAZO_LISTA_MS, job, &r);
  if (e) return e;
  n = px_ler_indice(r.corpo, r.n_corpo, serieRk, x, NULL);
  rede_resposta_limpar(&r);
  return n;
}

static int pxDetalheCancel(const PxConta *c, RedeJob *job, const char *rk, CatItem *out, int (*cancelado)(void *), void *cancelCtx) {
  RedeResposta r;
  char caminho[160];
  int e;
  if (!soDigitos(rk, 20)) return PX_ERR_ENTRADA;
  snprintf(caminho, sizeof caminho, "/library/metadata/%s?includeGuids=1", rk);
  e = pedirServidorCancel(c, caminho, "GET", "item", 0, job, &r, cancelado, cancelCtx);
  if (e) return e;
  e = px_ler_detalhe(c, r.corpo, r.n_corpo, out);
  rede_resposta_limpar(&r);
  return e;
}

int px_detalhe(const PxConta *c, RedeJob *job, const char *rk, CatItem *out) {
  return pxDetalheCancel(c, job, rk, out, NULL, NULL);
}

/* One Plex request owns the slot through workspace publication and release. */
static pthread_mutex_t pxEpVagasTrava = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t pxEpVagasCond = PTHREAD_COND_INITIALIZER;
static int pxEpVagas;
static int pxEpAvisoMetadata;
/* Preparation and discovery publication run on the same worker; the flag is
 * consumed before publication so a cancelled or stale request cannot warn. */
static pthread_key_t pxEpReduzidoChave;
static pthread_once_t pxEpReduzidoUma = PTHREAD_ONCE_INIT;
static int pxEpReduzidoCriada;
static void pxEpReduzidoCriar(void) { pxEpReduzidoCriada = !pthread_key_create(&pxEpReduzidoChave, NULL); }
int plex_tomar_reduzido(void) {
  pthread_once(&pxEpReduzidoUma, pxEpReduzidoCriar);
  if (!pxEpReduzidoCriada) return 0;
  int r = pthread_getspecific(pxEpReduzidoChave) != NULL;
  pthread_setspecific(pxEpReduzidoChave, NULL);
  return r;
}
void plex_publicar_aviso_metadata(void) { __atomic_store_n(&pxEpAvisoMetadata, 1, __ATOMIC_RELEASE); }
int plex_tomar_aviso_metadata(int cartaoAberto) {
  return cartaoAberto ? 0 : __atomic_exchange_n(&pxEpAvisoMetadata, 0, __ATOMIC_ACQ_REL);
}
#ifdef NV_TEST_SERVIDOR_PREPARAR
static int pxEpEsperando;
int teste_plex_esperando(void) {
  int n;
  pthread_mutex_lock(&pxEpVagasTrava); n = pxEpEsperando; pthread_mutex_unlock(&pxEpVagasTrava);
  return n;
}
#endif
static int pxEpCancelado(RedeJob *job, int (*cancelado)(void *), void *ctx) {
  return rede_job_estado(job) != REDE_OK || (cancelado && cancelado(ctx));
}
static int pxEpEntrar(RedeJob *job, int (*cancelado)(void *), void *ctx) {
  int ok;
  pthread_mutex_lock(&pxEpVagasTrava);
  while (pxEpVagas >= 1 && !pxEpCancelado(job, cancelado, ctx)) {
    struct timespec ate;
    clock_gettime(CLOCK_REALTIME, &ate);
    ate.tv_nsec += 100000000;
    if (ate.tv_nsec >= 1000000000) { ate.tv_nsec -= 1000000000; ate.tv_sec++; }
#ifdef NV_TEST_SERVIDOR_PREPARAR
    pxEpEsperando++;
#endif
    pthread_cond_timedwait(&pxEpVagasCond, &pxEpVagasTrava, &ate);
#ifdef NV_TEST_SERVIDOR_PREPARAR
    pxEpEsperando--;
#endif
  }
  ok = !pxEpCancelado(job, cancelado, ctx);
  if (ok) pxEpVagas++;
  pthread_mutex_unlock(&pxEpVagasTrava);
  return ok;
}
void plex_vaga_liberar(void) {
  pthread_mutex_lock(&pxEpVagasTrava);
  pxEpVagas--;
  pthread_cond_broadcast(&pxEpVagasCond);
  pthread_mutex_unlock(&pxEpVagasTrava);
}
/* Full metadata when it fits; a bounded identity list keeps episodes playable. */
typedef struct { int temporada, episodio; unsigned nome; char vid[sizeof(((CatEp *)0)->vid)]; } PxEpMin;
#ifdef NV_TEST_SERVIDOR_PREPARAR
extern void *teste_plex_min_realloc(void *, size_t);
#define PX_EP_MIN_REALLOC(p, n) teste_plex_min_realloc((p), (n))
#else
#define PX_EP_MIN_REALLOC(p, n) realloc((p), (n))
#endif
#define PX_EP_COMP_MAX (512u * 1024u)
#define PX_EP_NOMES_MAX (128u * 1024u)
typedef struct { z_stream z; unsigned char *dados; size_t usados, capacidade; } PxEpCompacto;
static int pxEpComprimir(PxEpCompacto *c, const void *dados, size_t tamanho, int fim) {
  c->z.next_in = (Bytef *)dados; c->z.avail_in = (uInt)tamanho;
  do {
    if (c->usados == c->capacidade) {
      size_t cap = c->capacidade ? c->capacidade * 2 : 4096;
      if (cap > PX_EP_COMP_MAX) cap = PX_EP_COMP_MAX;
      if (cap == c->capacidade) return 0;
      unsigned char *p = realloc(c->dados, cap);
      if (!p) return 0;
      c->dados = p; c->capacidade = cap;
    }
    c->z.next_out = c->dados + c->usados;
    c->z.avail_out = (uInt)(c->capacidade - c->usados);
    int ret = deflate(&c->z, fim ? Z_FINISH : Z_NO_FLUSH);
    c->usados = c->capacidade - c->z.avail_out;
    if (ret == Z_STREAM_END) return fim;
    if (ret != Z_OK) return 0;
  } while (c->z.avail_in || fim);
  return 1;
}
static int px_episodios_preparar(const PxConta *c, RedeJob *job, const char *serieRk,
                                 CatEp **saida, int max, CatEpPreparar preparar, void *ctx,
                                 int (*cancelado)(void *), void *cancelCtx, int vagaExterna) {
  int vistos = 0, validos = 0, resultado = 0, completo = 1, apoio = 1, capacidadeMin = 0;
  PxEpMin *minimos = NULL;
  char *nomes = NULL;
  size_t nomesUsados = 0, nomesCap = 0;
  PxEpCompacto compacto = {0};
  if (!soDigitos(serieRk, 20) || !saida) return PX_ERR_ENTRADA;
  if (max < 1) return 0;
  if (max > CAT_EP_MAX) max = CAT_EP_MAX;
  if (!vagaExterna && !pxEpEntrar(job, cancelado, cancelCtx)) return PX_ERR_CANCELADO;
  if (deflateInit(&compacto.z, Z_DEFAULT_COMPRESSION) != Z_OK) completo = 0;
  while (vistos < max) {
    RedeResposta r;
    char caminho[160];
    const char *ai, *af, *p, *mi, *mf;
    int contagem = 0, total = -1, limite = max - vistos, e;
    if (limite > 2000) limite = 2000;
    if (pxEpCancelado(job, cancelado, cancelCtx)) { resultado = PX_ERR_CANCELADO; break; }
    snprintf(caminho, sizeof caminho,
             "/library/metadata/%s/allLeaves?X-Plex-Container-Start=%d&X-Plex-Container-Size=%d",
             serieRk, vistos, limite);
    e = pedirServidorCancel(c, caminho, "GET", "episodes", PX_PRAZO_LISTA_MS, job, &r, cancelado, cancelCtx);
    if (e) { resultado = e; break; }
    if (pxEpCancelado(job, cancelado, cancelCtx)) { rede_resposta_limpar(&r); resultado = PX_ERR_CANCELADO; break; }
    if (!r.corpo) { rede_resposta_limpar(&r); resultado = PX_ERR_FORMATO; break; }
    if (blocoRaiz(r.corpo, r.corpo + r.n_corpo, "MediaContainer", &mi, &mf))
      total = (int)numRaiz(mi, mf, "totalSize", -1);
    if (total >= 0 && total - vistos < limite) limite = total > vistos ? total - vistos : 0;
    if (arrayDe(r.corpo, r.n_corpo, "Metadata", &ai, &af)) {
      p = ai + 1;
      while (contagem < limite && (p = elemento(p, af)) != NULL) {
        const char *f = depoisElemento(p);
        CatEp ep;
        if (!f) break;
        contagem++;
        if (*p == '{' && px_ler_episodio_obj(c, p, f, &ep)) {
          /* Do not retain the account token in the compressed episode data. */
          char *tok = strstr(ep.thumb, "&X-Plex-Token=");
          if (tok) {
            char *valor = tok + sizeof("&X-Plex-Token=") - 1;
            memset(valor, 0, sizeof ep.thumb - (size_t)(valor - ep.thumb));
          }
          if (apoio && validos == capacidadeMin) {
            int cap = capacidadeMin ? capacidadeMin * 2 : 64;
            if (cap > max) cap = max;
            PxEpMin *nova = PX_EP_MIN_REALLOC(minimos, (size_t)cap * sizeof *nova);
            if (!nova) {
              apoio = 0; free(minimos); minimos = NULL; free(nomes); nomes = NULL;
              if (!completo) { resultado = PX_ERR_REDE; break; }
            } else { minimos = nova; capacidadeMin = cap; }
          }
          if (apoio) {
            minimos[validos].temporada = ep.temporada;
            minimos[validos].episodio = ep.episodio;
            minimos[validos].nome = 0;
            memcpy(minimos[validos].vid, ep.vid, sizeof ep.vid);
            if (ep.nome[0]) {
              size_t tamanho = strlen(ep.nome) + 1, precisa = nomesUsados + tamanho;
              if (precisa <= PX_EP_NOMES_MAX) {
                if (precisa > nomesCap) {
                  size_t cap = nomesCap ? nomesCap * 2 : 1024;
                  while (cap < precisa) cap *= 2;
                  if (cap > PX_EP_NOMES_MAX) cap = PX_EP_NOMES_MAX;
                  char *nova = realloc(nomes, cap);
                  if (nova) { nomes = nova; nomesCap = cap; }
                }
                if (precisa <= nomesCap) {
                  memcpy(nomes + nomesUsados, ep.nome, tamanho);
                  minimos[validos].nome = (unsigned)nomesUsados + 1;
                  nomesUsados = precisa;
                }
              }
            }
          }
          if (completo && !pxEpComprimir(&compacto, &ep, sizeof ep, 0)) {
            completo = 0; deflateEnd(&compacto.z);
            free(compacto.dados); compacto.dados = NULL;
            if (!apoio) { resultado = PX_ERR_REDE; break; }
          }
          validos++;
        }
        p = f;
      }
    }
    rede_resposta_limpar(&r);
    if (resultado) break;
    if (!contagem) { if (total > vistos) resultado = PX_ERR_FORMATO; break; }
    vistos += contagem;
    if ((total >= 0 && vistos >= total) || (total < 0 && contagem < limite)) break;
  }
  if (!resultado && pxEpCancelado(job, cancelado, cancelCtx)) resultado = PX_ERR_CANCELADO;
  if (completo) {
    if (!resultado && validos && !pxEpComprimir(&compacto, NULL, 0, 1)) completo = 0;
    deflateEnd(&compacto.z);
    if (!completo) { free(compacto.dados); compacto.dados = NULL; if (!apoio) resultado = PX_ERR_REDE; }
  }
  if (completo) { free(minimos); minimos = NULL; free(nomes); nomes = NULL; }
  else if (!resultado && validos)
    printf("[plex] episodes: metadata limited; playable episode IDs retained\n");
  if (!resultado && validos && preparar) {
    *saida = preparar(ctx, validos);
    if (!*saida || rede_job_estado(job) != REDE_OK) resultado = PX_ERR_CANCELADO;
  }
  if (!resultado && validos) {
    uLongf saidaBytes = (uLongf)((size_t)validos * sizeof **saida);
    if (completo && (uncompress((Bytef *)*saida, &saidaBytes, compacto.dados, (uLong)compacto.usados) != Z_OK ||
        saidaBytes != (uLongf)((size_t)validos * sizeof **saida))) resultado = PX_ERR_REDE;
    else {
      if (!completo) for (int i = 0; i < validos; i++) {
        memset(&(*saida)[i], 0, sizeof **saida);
        (*saida)[i].temporada = minimos[i].temporada;
        (*saida)[i].episodio = minimos[i].episodio;
        memcpy((*saida)[i].vid, minimos[i].vid, sizeof minimos[i].vid);
        if (minimos[i].nome)
          snprintf((*saida)[i].nome, sizeof (*saida)[i].nome, "%s", nomes + minimos[i].nome - 1);
      }
      for (int i = 0; i < validos; i++) if (strstr((*saida)[i].thumb, "&X-Plex-Token=")) {
        size_t n = strlen((*saida)[i].thumb);
        snprintf((*saida)[i].thumb + n, sizeof (*saida)[i].thumb - n, "%s", c->token);
      }
      resultado = validos;
      if (!completo && rede_job_estado(job) == REDE_OK) {
        pthread_once(&pxEpReduzidoUma, pxEpReduzidoCriar);
        if (!pxEpReduzidoCriada || pthread_setspecific(pxEpReduzidoChave, (void *)1))
          resultado = PX_ERR_REDE;
      }
    }
  }
  free(compacto.dados);
  free(minimos);
  free(nomes);
  if (!vagaExterna) plex_vaga_liberar();
  return resultado;
}
#ifdef NV_TEST_SERVIDOR_PREPARAR
int teste_px_episodios_preparar(const PxConta *c, RedeJob *job, const char *id,
                                CatEp **out, int max, CatEpPreparar preparar, void *ctx) {
  return px_episodios_preparar(c, job, id, out, max, preparar, ctx, NULL, NULL, 0);
}
int teste_px_episodios_cancelavel(const PxConta *c, RedeJob *job, const char *id, CatEp **out, int max, CatEpPreparar preparar, void *ctx, int (*cancelado)(void *), void *cancelCtx) {
  return px_episodios_preparar(c, job, id, out, max, preparar, ctx, cancelado, cancelCtx, 0);
}
#endif
int px_episodios(const PxConta *c, RedeJob *job, const char *serieRk, CatEp *out, int max) {
  return px_episodios_preparar(c, job, serieRk, &out, max, NULL, NULL, NULL, NULL, 0);
}

int px_achar_episodio(const PxConta *c, RedeJob *job, const char *serieRk, int temp, int ep, char *rk, size_t tam) {
  RedeResposta r;
  char caminho[160];
  int e;
  if (!soDigitos(serieRk, 20)) return PX_ERR_ENTRADA;
  snprintf(caminho, sizeof caminho, "/library/metadata/%s/allLeaves?X-Plex-Container-Start=0&X-Plex-Container-Size=2000",
           serieRk);
  e = pedirServidor(c, caminho, "GET", "episode lookup", PX_PRAZO_LISTA_MS, job, &r);
  if (e) return e;
  e = px_ler_episodio_rk(r.corpo, r.n_corpo, temp, ep, rk, tam);
  rede_resposta_limpar(&r);
  return e;
}

// Asks the server whether version `midia` of item `rk` can play directly on
// this backend. PX_DEC_* or PX_ERR_CANCELADO. A server without the route
// (old PMS) or any other failure is PX_DEC_DESCONHECIDO: the TV's own table
// still decides, the source list is never lost to a decision request.
int px_decisao(const PxConta *c, RedeJob *job, const char *rk, int midia, JfBackend b) {
  RedeResposta r;
  char url[1400], perfil[600], cab[640], sessao[24];
  int e;
  if (!soDigitos(rk, 20) || midia < 0 || midia > 99 || !c->base[0]) return PX_ERR_ENTRADA;
  if (!px_perfil_extra(b, perfil, sizeof perfil)) return PX_DEC_DESCONHECIDO;
  snprintf(cab, sizeof cab, "X-Plex-Client-Profile-Extra: %s", perfil);
  novoSessao(sessao, sizeof sessao);
  if (snprintf(url, sizeof url,
               "%s/video/:/transcode/universal/decision?path=%%2Flibrary%%2Fmetadata%%2F%s&mediaIndex=%d"
               "&partIndex=0&protocol=hls&directPlay=1&directStream=1&directStreamAudio=1&fastSeek=1&hasMDE=1"
               "&maxVideoBitrate=%d&X-Plex-Client-Profile-Name=Generic&X-Plex-Session-Identifier=%s",
               c->base, rk, midia, srv_playback_bitrate(c->playback, SRV_PX_BITRATE_MAX) / 1000, sessao) >= (int)sizeof url)
    return PX_ERR_ENTRADA;
  e = pedirEx(c, url, c->token, "GET", "playback decision", PX_PRAZO_SONDA_MS * 2, job, &r, cab, NULL, NULL);
  if (e == PX_ERR_CANCELADO) return e;
  if (e) return PX_DEC_DESCONHECIDO;
  e = px_ler_decisao(r.corpo, r.n_corpo);
  rede_resposta_limpar(&r);
  return e;
}

int px_fontes(const PxConta *c, RedeJob *job, const char *rk, PxPlayback *out) {
  RedeResposta r;
  char caminho[160];
  signed char dir[PX_FONTES_MAX];
  PxMidiaInfo info[PX_FONTES_MAX];
  JfBackend b = jellyfin_backend();
  int e, nm, i;
  memset(out, 0, sizeof *out);
  if (!soDigitos(rk, 20)) return PX_ERR_ENTRADA;
  snprintf(caminho, sizeof caminho, "/library/metadata/%s", rk);
  e = pedirServidor(c, caminho, "GET", "playback info", 0, job, &r);
  if (e) return e;
  nm = px_ler_midias(r.corpo, r.n_corpo, info, PX_FONTES_MAX);
  for (i = 0; i < PX_FONTES_MAX; i++) dir[i] = PX_DEC_NAO;
  // One decision per version this TV could open as is; a version the table
  // already refuses costs no request.
  for (i = 0; i < nm; i++) {
    if (!px_direto_suportado(b, &info[i])) continue;
    e = px_decisao(c, job, rk, i, b);
    if (e == PX_ERR_CANCELADO) { rede_resposta_limpar(&r); return e; }
    dir[i] = (signed char)(e == PX_DEC_NAO ? PX_DEC_NAO : e == PX_DEC_DIRETO ? PX_DEC_DIRETO : PX_DEC_DESCONHECIDO);
    printf("[plex] version %d: %s\n", i + 1, dir[i] == PX_DEC_DIRETO ? "direct play approved"
           : dir[i] == PX_DEC_NAO ? "direct play refused by the server" : "server decision unknown");
  }
  e = px_ler_fontes(c, rk, r.corpo, r.n_corpo, dir, out);
  rede_resposta_limpar(&r);
  return e;
}

// Timeline check-in. "stopped" ends the session; for a transcode the explicit
// stop frees the encoder even if the server missed it.
int px_reportar(const PxConta *c, RedeJob *job, int evento, const PxSessaoPlay *s, double posSeg) {
  RedeResposta r;
  char caminho[700], chave[80];
  const char *estado = evento == PX_REL_FIM ? "stopped" : evento == PX_REL_PAUSA ? "paused" : "playing";
  int e;
  if (!soDigitos(s->ratingKey, 20)) return PX_ERR_ENTRADA;
  snprintf(chave, sizeof chave, "%%2Flibrary%%2Fmetadata%%2F%s", s->ratingKey);
  snprintf(caminho, sizeof caminho,
           "/:/timeline?ratingKey=%s&key=%s&state=%s&time=%lld&duration=%lld&playbackTime=%lld&hasMDE=1"
           "&X-Plex-Session-Identifier=%s", s->ratingKey, chave, estado, px_ms(posSeg), s->duracaoMs,
           px_ms(posSeg), s->sessaoId);
  e = pedirServidor(c, caminho, "GET",
                    evento == PX_REL_INICIO ? "playback start" : evento == PX_REL_FIM ? "playback stopped" : "playback progress",
                    8000, job, &r);
  if (!e) rede_resposta_limpar(&r);
  if (!e && evento == PX_REL_FIM && s->metodo != PX_METODO_DIRETO && s->sessaoId[0]) {
    char cam[200];
    snprintf(cam, sizeof cam, "/video/:/transcode/universal/stop?session=%s", s->sessaoId);
    if (!pedirServidor(c, cam, "GET", "release transcode", 5000, job, &r)) rede_resposta_limpar(&r);
  }
  return e;
}

int px_marcar_visto(const PxConta *c, RedeJob *job, const char *rk, int visto) {
  RedeResposta r;
  char caminho[128];
  int e;
  if (!c || !c->base[0] || !soDigitos(rk, 20)) return PX_ERR_ENTRADA;
  snprintf(caminho, sizeof caminho, "/:/%s?identifier=com.plexapp.plugins.library&key=%s",
           visto ? "scrobble" : "unscrobble", rk);
  e = pedirServidor(c, caminho, "GET", visto ? "scrobble" : "unscrobble", 0, job, &r);
  if (!e) rede_resposta_limpar(&r);
  return e;
}

// ======================================================= app integration
typedef struct {
  int tipo;
  unsigned geracao;
  unsigned entrada;   // cancelEntrada when queued: a cancel BEFORE the worker starts must still win
  unsigned probeId;   // "Testar conexao" (T_BIBLIOTECAS and its re-resolve); 0 background
  int perfil;         // profile loaded when queued (a probe only reports there)
  char a[64];
} Tarefa;
enum { T_PIN = 1, T_RESOLVER, T_BIBLIOTECAS, T_FONTES };

typedef struct {
  int evento;
  unsigned geracao;
  double pos;
  PxSessaoPlay s;
  PxConta conta; // immutable original server/account at enqueue
} Relato;

typedef struct {
  int ativo, iniciado, pausado;
  double ultPos;
  unsigned geracao;
  unsigned long long ultimoMs, criadoMs;
  PxSessaoPlay s;
} Sessao;

static pthread_mutex_t trava = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t sinalCtl = PTHREAD_COND_INITIALIZER, sinalRel = PTHREAD_COND_INITIALIZER;
static pthread_once_t uma = PTHREAD_ONCE_INIT;
static pthread_t fioCtl, fioRel;
static int fiosVivos, parar;
static RedeGrupo *grupo, *grupoRel;
static unsigned geracao = 1;
static RedeJob *jobCtl;
static unsigned cancelEntrada;

static Tarefa filaCtl[PX_FILA_CTL];
static int iniCtl, nCtl;
static Relato filaRel[PX_FILA_REL];
static int iniRel, nRel, relEmVoo;

static PxConta conta;
static int perfilLido = -1;
static PxEstado estado = PX_EST_SEM_CONTA;
static char detalhe[160];
static int ultimoErro, nServ, reresolveu;

static CatItem *snapItens;
static CatFileira snapFils[PX_FIL_MAX + 1];
static int nSnapFils, nSnapItens;
static unsigned snapVersao;
// "Testar conexao": bibSeq bumps when a library refresh ends (rows equal,
// failure, or the re-resolve after a failure gave up); bibOk is its outcome.
static unsigned bibSeq;
static int bibOk;
// Per-click "Testar conexao": bibProxId hands out ids; bibTesteId/bibTesteOk
// hold the newest finished probe. Background refreshes never touch them.
static unsigned bibProxId, bibTesteId;
static int bibTesteOk;
// The "Testar conexao" probe the control worker is running right now (0: none,
// or a background task). Set by trabalharCtl in the same critical section that
// takes the task off the queue; ended once, by the task (probeTarefaConcluirLocked),
// by the hand-off to the next task, or by a cancel (avancarComPlaybackLocked),
// never left "pending".
static unsigned probeAtivoId;
static int probeAtivoPerfil = -1;
// Matching index (srvidx.h) of the connected server, this profile only.
static SrvIdx idx;
static char idxTag[JFID_TAG + 1];
#define PX_EPS_BUSCADOS 16
#define PX_EPS_VALIDADE_MS (30u * 60u * 1000u)
static struct { char serie[SRVIDX_ITEM]; unsigned long long ms; } epsBuscados[PX_EPS_BUSCADOS];
static int nEpsBuscados;
static unsigned indiceVersao = 1;

static char fontesAlvo[JFID_MAX];
static int fontesEstado = PX_FONTES_NADA;
static Stream *fontesLista;
static int nFontes;
static Sessao sessoes[PX_SESSOES];
static SrvVistoEnt vistoPend[SRV_VISTO_MAX];
static int nVistoPend, vistoEmVoo;
static struct { char serie[SRVIDX_ITEM]; short t, ep; } epDesm[64];
static int nEpDesm;
static struct { char item[SRVIDX_ITEM]; unsigned char visto; unsigned long long ms; } ultImport[32];
static int nUltImport;
static struct { char item[SRVIDX_ITEM]; unsigned char visto; unsigned long long seq; } vistoLocal[64];
static int nVistoLocal;
static unsigned long long vistoSeq;

static int idxAcharLocked(const char *id, const char *tipo, const char *titulo, int ano, int *temp, int *ep);
static void expirouLocked(void);
static void epsMarcarLocked(const char *serie);
static unsigned long long agoraMs(void);

static void epDesmDefinirLocked(const char *serie, int t, int ep, int flag) {
  int i, freeIdx = -1;
  if (!serie || !serie[0]) return;
  for (i = 0; i < nEpDesm; i++) {
    if (epDesm[i].t == t && epDesm[i].ep == ep && !strcmp(epDesm[i].serie, serie)) {
      if (!flag) {
        if (i + 1 < nEpDesm) memmove(&epDesm[i], &epDesm[i + 1], (size_t)(nEpDesm - i - 1) * sizeof epDesm[0]);
        nEpDesm--;
      }
      return;
    }
  }
  if (!flag) return;
  if (nEpDesm < 64) freeIdx = nEpDesm++;
  else { memmove(&epDesm[0], &epDesm[1], 63 * sizeof epDesm[0]); freeIdx = 63; }
  copiar(epDesm[freeIdx].serie, sizeof epDesm[freeIdx].serie, serie);
  epDesm[freeIdx].t = (short)t;
  epDesm[freeIdx].ep = (short)ep;
}

static int epDesmTemLocked(const char *serie, int t, int ep) {
  for (int i = 0; i < nEpDesm; i++)
    if (epDesm[i].t == t && epDesm[i].ep == ep && !strcmp(epDesm[i].serie, serie)) return 1;
  return 0;
}

static void ultImportRegistrarLocked(const char *item, int visto, unsigned long long ms) {
  int i, alvo = -1;
  if (!item || !item[0]) return;
  for (i = 0; i < nUltImport; i++) if (!strcmp(ultImport[i].item, item)) { alvo = i; break; }
  if (alvo < 0) {
    if (nUltImport < 32) alvo = nUltImport++;
    else { memmove(&ultImport[0], &ultImport[1], 31 * sizeof ultImport[0]); alvo = 31; }
  }
  copiar(ultImport[alvo].item, sizeof ultImport[alvo].item, item);
  ultImport[alvo].visto = (unsigned char)(visto ? 1 : 0);
  ultImport[alvo].ms = ms;
}

static int ultImportEcoLocked(const char *item, int visto, unsigned long long agora) {
  if (!item || !item[0]) return 0;
  for (int i = 0; i < nUltImport; i++) {
    if (strcmp(ultImport[i].item, item)) continue;
    int mesmo = !!ultImport[i].visto == !!visto;
    unsigned long long idade = agora >= ultImport[i].ms ? agora - ultImport[i].ms : 0;
    if (mesmo && idade < 15000ull) return 1;
    if (i + 1 < nUltImport)
      memmove(&ultImport[i], &ultImport[i + 1], (size_t)(nUltImport - i - 1) * sizeof ultImport[0]);
    nUltImport--;
    return 0;
  }
  return 0;
}

static void vistoLocalRegistrarLocked(const char *item, int visto) {
  int i, alvo = -1;
  if (!item || !item[0]) return;
  vistoSeq++;
  for (i = 0; i < nVistoLocal; i++) if (!strcmp(vistoLocal[i].item, item)) { alvo = i; break; }
  if (alvo < 0) {
    if (nVistoLocal < 64) alvo = nVistoLocal++;
    else { memmove(&vistoLocal[0], &vistoLocal[1], 63 * sizeof vistoLocal[0]); alvo = 63; }
  }
  copiar(vistoLocal[alvo].item, sizeof vistoLocal[alvo].item, item);
  vistoLocal[alvo].visto = (unsigned char)(visto ? 1 : 0);
  vistoLocal[alvo].seq = vistoSeq;
}

static int vistoLocalRecenteLocked(const char *item, unsigned long long snapSeq, unsigned char *visto) {
  if (!item || !item[0]) return 0;
  for (int i = 0; i < nVistoLocal; i++)
    if (!strcmp(vistoLocal[i].item, item) && vistoLocal[i].seq > snapSeq) {
      if (visto) *visto = vistoLocal[i].visto;
      return 1;
    }
  return 0;
}

int plex_disponivel(void) {
  return jellyfin_backend() != JF_BACKEND_WGT && (rede_pedido_capacidades() & REDE_CAP_JOB);
}

static void *trabalharCtl(void *u);
static void *trabalharRel(void *u);

static void iniciar(void) {
  grupo = rede_grupo_criar();
  grupoRel = rede_grupo_criar();
  if (pthread_create(&fioCtl, NULL, trabalharCtl, NULL) == 0) {
    if (pthread_create(&fioRel, NULL, trabalharRel, NULL) == 0) fiosVivos = 2;
    else fiosVivos = 1;
  }
}
static void garantir(void) { pthread_once(&uma, iniciar); }

// -------------------------------------------------------------- storage
static void arquivo(char *dst, size_t tam, int perfil) { snprintf(dst, tam, PX_ARQ_FMT, perfil); }

static void linha(char *dst, size_t tam, size_t *k, const char *chave, const char *v) {
  char limpo[PX_SELECAO_MAX];
  size_t i = 0;
  for (; v && *v && i + 1 < sizeof limpo; v++) limpo[i++] = (*v == '\n' || *v == '\r') ? ' ' : *v;
  limpo[i] = 0;
  if (*k < tam) *k += (size_t)snprintf(dst + *k, tam - *k, "%s=%s\n", chave, limpo);
  apagarSegredo(limpo, sizeof limpo);
}

// 0600 + atomic rename, like jellyfin-p<N>.txt. Holds both tokens.
static int gravarConta(const PxConta *c, int perfil) {
  char nome[40], caminho[640], tmp[660], txt[4096];
  size_t k = 0;
  int fd, ok = 0;
  arquivo(nome, sizeof nome, perfil);
  if (!dados_caminho(caminho, sizeof caminho, nome)) return 0;
  linha(txt, sizeof txt, &k, "base", c->base);
  linha(txt, sizeof txt, &k, "sid", c->servidorId);
  linha(txt, sizeof txt, &k, "snome", c->servidorNome);
  linha(txt, sizeof txt, &k, "ver", c->versao);
  linha(txt, sizeof txt, &k, "unome", c->usuario);
  linha(txt, sizeof txt, &k, "dev", c->dispositivoId);
  linha(txt, sizeof txt, &k, "tokc", c->tokenConta);
  linha(txt, sizeof txt, &k, "toks", c->token);
  char selection[PX_SELECAO_MAX]; copiar(selection, sizeof selection, c->bibliotecas);
  for (char *p = selection; *p; p++) if (*p == '\n') *p = ',';
  linha(txt, sizeof txt, &k, "libs", selection);
  char bitrate[16]; snprintf(bitrate, sizeof bitrate, "%d", c->playback.bitrate);
  linha(txt, sizeof txt, &k, "playDirect", c->playback.direto ? "1" : "0");
  linha(txt, sizeof txt, &k, "playBitrate", bitrate);
  if (k >= sizeof txt) { apagarSegredo(txt, sizeof txt); return 0; }
  snprintf(tmp, sizeof tmp, "%s.tmp", caminho);
  dados_fs_travar();
  fd = open(tmp, O_WRONLY | O_CREAT | O_TRUNC, 0600);
  if (fd >= 0) {
    ok = write(fd, txt, k) == (ssize_t)k;
    if (close(fd) != 0) ok = 0;
    if (ok && rename(tmp, caminho) != 0) ok = 0;
    if (!ok) unlink(tmp);
  }
  dados_fs_liberar();
  apagarSegredo(txt, sizeof txt);
  return ok;
}

static void lerCampo(const char *txt, const char *chave, char *dst, size_t tam) {
  size_t nk = strlen(chave);
  const char *p = txt;
  dst[0] = 0;
  while (p && *p) {
    if (!strncmp(p, chave, nk) && p[nk] == '=') {
      const char *v = p + nk + 1, *e = strchr(v, '\n');
      size_t n = e ? (size_t)(e - v) : strlen(v);
      if (n >= tam) n = tam - 1;
      memcpy(dst, v, n); dst[n] = 0;
      return;
    }
    p = strchr(p, '\n');
    if (p) p++;
  }
}

static void novoDispositivo(char *dst, size_t tam) {
  unsigned char b[8];
  int fd = open("/dev/urandom", O_RDONLY), ok = 0, i;
  if (fd >= 0) { ok = read(fd, b, sizeof b) == (ssize_t)sizeof b; close(fd); }
  if (!ok) {
    unsigned long long x = agoraMs() ^ ((unsigned long long)getpid() << 20) ^ (unsigned long long)time(NULL);
    for (i = 0; i < 8; i++) b[i] = (unsigned char)(x >> (i * 8));
  }
  snprintf(dst, tam, "nuvio-%02x%02x%02x%02x%02x%02x%02x%02x-p%d",
           b[0], b[1], b[2], b[3], b[4], b[5], b[6], b[7], perfis_ativo());
}

// Under trava. The index always belongs to the connected server (8 hex of
// its machineIdentifier); another server or none drops it and loads that
// server's file, if any.
static void idxConferirLocked(void) {
  char tag[JFID_TAG + 1];
  int i;
  snprintf(tag, sizeof tag, "%.8s", conta.servidorId);
  for (i = 0; tag[i]; i++) if (tag[i] >= 'A' && tag[i] <= 'F') tag[i] = (char)(tag[i] + 32);
  if (!strcmp(tag, idxTag)) return;
  indiceVersao++; srvidx_limpar(&idx);
  nEpsBuscados = 0;
  nVistoPend = 0;
  nEpDesm = 0;
  nUltImport = 0;
  nVistoLocal = 0;
  copiar(idxTag, sizeof idxTag, tag);
  if (tag[0] && perfilLido >= 0) {
    int n = srvidx_ler(&idx, perfilLido, "px", tag);
    if (n > 0) printf("[plex] index from disk: %d row(s)\n", n);
    nVistoPend = srvvisto_carregar(perfilLido, "px", tag, vistoPend, SRV_VISTO_MAX);
    if (nVistoPend > 0 && estado == PX_EST_CONECTADO) pthread_cond_signal(&sinalRel);
  }
}

static void carregarLocked(void) {
  char nome[40], *txt;
  int p = perfis_ativo();
  if (perfilLido != p) { bibTesteId = 0; bibTesteOk = 0; }
  perfilLido = p;
  bibOk = 0;
  memset(&conta, 0, sizeof conta);
  nServ = 0; reresolveu = 0;
  arquivo(nome, sizeof nome, p);
  txt = dados_ler(nome);
  if (txt) {
    lerCampo(txt, "base", conta.base, sizeof conta.base);
    lerCampo(txt, "sid", conta.servidorId, sizeof conta.servidorId);
    lerCampo(txt, "snome", conta.servidorNome, sizeof conta.servidorNome);
    lerCampo(txt, "ver", conta.versao, sizeof conta.versao);
    lerCampo(txt, "unome", conta.usuario, sizeof conta.usuario);
    lerCampo(txt, "dev", conta.dispositivoId, sizeof conta.dispositivoId);
    lerCampo(txt, "tokc", conta.tokenConta, sizeof conta.tokenConta);
    lerCampo(txt, "toks", conta.token, sizeof conta.token);
    lerCampo(txt, "libs", conta.bibliotecas, sizeof conta.bibliotecas);
    char direct[8], bitrate[24];
    lerCampo(txt, "playDirect", direct, sizeof direct);
    lerCampo(txt, "playBitrate", bitrate, sizeof bitrate);
    conta.playback = srv_playback_ler(direct, bitrate, SRV_PX_BITRATE_MAX);
    for (char *p = conta.bibliotecas; *p; p++) if (*p == ',') *p = '\n';
    apagarSegredo(txt, strlen(txt));
    free(txt);
  }
  if (!conta.dispositivoId[0]) novoDispositivo(conta.dispositivoId, sizeof conta.dispositivoId);
  copiar(conta.dispositivoNome, sizeof conta.dispositivoNome, nomeBackend());
  if (conta.tokenConta[0] && conta.token[0] && conta.base[0] && conta.servidorId[0]) estado = PX_EST_CONECTADO;
  else estado = PX_EST_SEM_CONTA;
  detalhe[0] = 0;
  indiceVersao++; srvidx_limpar(&idx);
  idxTag[0] = 0;
  nEpsBuscados = 0;
  idxConferirLocked();
}

static void soltarSnapshotLocked(int manterPlayback) {
  int i;
  nSnapFils = nSnapItens = 0;
  snapVersao++;
  indiceVersao++;
  free(fontesLista); fontesLista = NULL; nFontes = 0;
  fontesAlvo[0] = 0; fontesEstado = PX_FONTES_NADA;
  for (i = 0; i < PX_SESSOES; i++) {
    if (manterPlayback && sessoes[i].ativo && sessoes[i].iniciado) {
      sessoes[i].geracao = geracao; continue;
    }
    apagarSegredo(sessoes[i].s.url, sizeof sessoes[i].s.url);
    sessoes[i].ativo = 0;
  }
  // Keep already queued reports with their immutable outgoing account.
}

static void relatoriosDescartarLocked(void) {
  for (int i = 0; i < PX_FILA_REL; i++) apagarSegredo(&filaRel[i], sizeof filaRel[i]);
  nRel = 0; iniRel = 0;
  if (grupoRel) rede_grupo_avancar(grupoRel);
}

// Under trava. A probe that ended (done, dropped or cancelled) in the profile
// that asked for it; an older id never overwrites a newer one, and a probe ends
// once: the worker returning after a cancel does not answer for it again.
static void probeConcluirLocked(unsigned id, int perfil, int ok) {
  if (!id || perfil != perfilLido) return;
  if (bibTesteId && (int)(id - bibTesteId) <= 0) return;
  bibTesteId = id;
  bibTesteOk = ok;
}
// Under trava. The probe of the task the control worker is running ends here,
// unless a cancel (avancarComPlaybackLocked) already ended it and cleared
// probeAtivoId: then the late or aborted return answers for nothing.
static void probeTarefaConcluirLocked(const Tarefa *t, int ok) {
  if (!t->probeId || probeAtivoId != t->probeId || probeAtivoPerfil != t->perfil) return;
  probeConcluirLocked(t->probeId, t->perfil, ok);
  probeAtivoId = 0; probeAtivoPerfil = -1;
}
// Under trava. Queues the follow-up task and hands it the running probe (the
// queue owns it from then on: a cancel ends it there); a probe a cancel already
// ended is not handed on. Failing to queue ends the probe as a failure.
static int enfileirarProbeLocked(int tipo, const char *a, unsigned probeId);
static int probeTarefaPassarLocked(const Tarefa *t, int tipo) {
  unsigned id = t->probeId && probeAtivoId == t->probeId && probeAtivoPerfil == t->perfil ? t->probeId : 0;
  if (!enfileirarProbeLocked(tipo, "", id)) { probeTarefaConcluirLocked(t, 0); return 0; }
  if (id) { probeAtivoId = 0; probeAtivoPerfil = -1; }
  return 1;
}

static void avancarComPlaybackLocked(int manterPlayback) {
  int k;
  // Queued probes are dropped below: they end as failures, not as "pending".
  for (k = 0; k < nCtl; k++) {
    const Tarefa *q = &filaCtl[(iniCtl + k) % PX_FILA_CTL];
    probeConcluirLocked(q->probeId, q->perfil, 0);
  }
  // ...and so does the one the worker is running now: its job is cancelled below.
  if (probeAtivoId) probeConcluirLocked(probeAtivoId, probeAtivoPerfil, 0);
  probeAtivoId = 0; probeAtivoPerfil = -1;
  geracao++;
  if (grupo) rede_grupo_avancar(grupo);
  if (jobCtl) rede_job_cancelar(jobCtl);
  nCtl = 0;
  soltarSnapshotLocked(manterPlayback);
}
static void avancarLocked(void) { avancarComPlaybackLocked(0); }

static void conferirPerfilLocked(void) {
  if (perfilLido != perfis_ativo()) { avancarLocked(); carregarLocked(); }
}

static int enfileirarLocked(int tipo, const char *a) {
  Tarefa *t;
  if (!fiosVivos || nCtl >= PX_FILA_CTL) return 0;
  t = &filaCtl[(iniCtl + nCtl) % PX_FILA_CTL];
  memset(t, 0, sizeof *t);
  t->tipo = tipo;
  t->geracao = geracao;
  t->entrada = cancelEntrada;
  t->perfil = perfilLido;
  copiar(t->a, sizeof t->a, a);
  nCtl++;
  pthread_cond_signal(&sinalCtl);
  return 1;
}
// The same, carrying a "Testar conexao" id onward (0: a background task).
static int enfileirarProbeLocked(int tipo, const char *a, unsigned probeId) {
  if (!enfileirarLocked(tipo, a)) return 0;
  filaCtl[(iniCtl + nCtl - 1) % PX_FILA_CTL].probeId = probeId;
  return 1;
}

void plex_recarregar_bibliotecas(void) {
  garantir();
  pthread_mutex_lock(&trava);
  conferirPerfilLocked();
  if (estado == PX_EST_CONECTADO) enfileirarLocked(T_BIBLIOTECAS, "");
  pthread_mutex_unlock(&trava);
}

void plex_carregar(void) {
  garantir();
  pthread_mutex_lock(&trava);
  carregarLocked();
  pthread_mutex_unlock(&trava);
  if (plex_conectado()) plex_recarregar_bibliotecas();
}

void plex_perfil_trocou(void) {
  int recarregar;
  garantir();
  pthread_mutex_lock(&trava);
  avancarLocked();
  carregarLocked();
  recarregar = estado == PX_EST_CONECTADO;
  pthread_mutex_unlock(&trava);
  printf("[plex] profile changed: in-flight requests dropped\n");
  if (recarregar) plex_recarregar_bibliotecas();
}

void plex_suspender(void) {
  garantir();
  pthread_mutex_lock(&trava);
  avancarLocked();
  relatoriosDescartarLocked();
  nVistoPend = 0;
  nEpDesm = 0;
  nUltImport = 0;
  nVistoLocal = 0;
  cancelEntrada++;
  pthread_mutex_unlock(&trava);
}

void plex_esquecer(void) {
  char nome[40];
  garantir();
  pthread_mutex_lock(&trava);
  conferirPerfilLocked();
  avancarLocked();
  relatoriosDescartarLocked();
  cancelEntrada++;
  arquivo(nome, sizeof nome, perfis_ativo());
  dados_apagar(nome);
  srvidx_apagar(perfis_ativo(), "px");
  srvvisto_apagar(perfis_ativo(), "px");
  srvvisto_apagar_tag(perfis_ativo(), "px", idxTag);
  servidores_cache_apagar(perfis_ativo(), 0);
  nVistoPend = 0; nEpDesm = 0; nUltImport = 0; nVistoLocal = 0;
  apagarSegredo(&conta, sizeof conta);
  carregarLocked();
  pthread_mutex_unlock(&trava);
  // plex.tv keeps listing the device until the person removes it at
  // plex.tv/devices: there is no per-device revoke call we rely on.
  printf("[plex] signed out on this profile\n");
}

void plex_esquecer_todos(void) {
  char nome[40];
  int i;
  garantir();
  pthread_mutex_lock(&trava);
  avancarLocked();
  relatoriosDescartarLocked();
  cancelEntrada++;
  for (i = 1; i <= 32; i++) { arquivo(nome, sizeof nome, i); dados_apagar(nome); }
  for (i = 0; i <= 32; i++) { srvidx_apagar(i, "px"); srvvisto_apagar(i, "px"); servidores_cache_apagar(i, 0); }
  nVistoPend = 0; nEpDesm = 0; nUltImport = 0; nVistoLocal = 0;
  apagarSegredo(&conta, sizeof conta);
  carregarLocked();
  pthread_mutex_unlock(&trava);
}

void plex_encerrar(void) {
  int vivos;
  pthread_mutex_lock(&trava);
  parar = 1;
  avancarLocked();
  relatoriosDescartarLocked();
  vivos = fiosVivos;
  pthread_cond_broadcast(&sinalCtl);
  pthread_cond_broadcast(&sinalRel);
  pthread_mutex_unlock(&trava);
  if (vivos >= 1) pthread_join(fioCtl, NULL);
  if (vivos >= 2) pthread_join(fioRel, NULL);
  pthread_mutex_lock(&trava);
  fiosVivos = 0;
  free(snapItens); snapItens = NULL;
  free(fontesLista); fontesLista = NULL;
  if (grupo) { rede_grupo_cancelar(grupo); rede_grupo_soltar(grupo); grupo = NULL; }
  if (grupoRel) { rede_grupo_cancelar(grupoRel); rede_grupo_soltar(grupoRel); grupoRel = NULL; }
  apagarSegredo(&conta, sizeof conta);
  indiceVersao++; srvidx_limpar(&idx);
  idxTag[0] = 0;
  pthread_mutex_unlock(&trava);
}

// ----------------------------------------------------------- UI snapshot
PxEstado plex_estado(char *det, size_t tam) {
  PxEstado e;
  garantir();
  pthread_mutex_lock(&trava);
  conferirPerfilLocked();
  e = estado;
  if (det && tam) copiar(det, tam, e == PX_EST_CONECTADO ? conta.servidorNome : detalhe);
  pthread_mutex_unlock(&trava);
  return e;
}
const char *plex_servidor_nome(void) {
  static char s[96];
  pthread_mutex_lock(&trava);
  copiar(s, sizeof s, conta.servidorNome);
  pthread_mutex_unlock(&trava);
  return s;
}
const char *plex_usuario(void) {
  static char s[96];
  pthread_mutex_lock(&trava);
  copiar(s, sizeof s, estado == PX_EST_CONECTADO ? conta.usuario : "");
  pthread_mutex_unlock(&trava);
  return s;
}
int plex_conectado(void) {
  int c;
  pthread_mutex_lock(&trava);
  c = estado == PX_EST_CONECTADO && conta.token[0];
  pthread_mutex_unlock(&trava);
  return c;
}
int plex_ultimo_erro(void) {
  int e;
  pthread_mutex_lock(&trava);
  e = ultimoErro;
  pthread_mutex_unlock(&trava);
  return e;
}
int plex_n_servidores(void) {
  int n;
  pthread_mutex_lock(&trava);
  n = nServ;
  pthread_mutex_unlock(&trava);
  return n;
}

static const char *textoErro(int e) {
  switch (e) {
    case PX_ERR_REDE: return "server did not answer";
    case PX_ERR_AUTH: return "sign-in refused";
    case PX_ERR_HTTP: return "server error";
    case PX_ERR_FORMATO: return "not a Plex answer";
    case PX_ERR_INDISPONIVEL: return "unavailable on this platform";
    case PX_ERR_EXPIRADO: return "code expired";
    case PX_ERR_SEM_SERVIDOR: return "no reachable Plex server on this account";
    default: return "failed";
  }
}
static void definirEstadoLocked(PxEstado e, const char *det) {
  estado = e;
  copiar(detalhe, sizeof detalhe, det);
}
static void definirErroLocked(int e) {
  estado = PX_EST_ERRO;
  ultimoErro = e;
  detalhe[0] = 0;
  printf("[plex] action failed: %s\n", textoErro(e));
}

int plex_entrar(void) {
  int ok = 0;
  garantir();
  if (!plex_disponivel()) return 0;
  pthread_mutex_lock(&trava);
  conferirPerfilLocked();
  if (estado != PX_EST_CODIGO && estado != PX_EST_ENTRANDO && estado != PX_EST_CONECTADO) {
    cancelEntrada++;
    definirEstadoLocked(PX_EST_CODIGO, "");
    ok = enfileirarLocked(T_PIN, "");
    if (!ok) definirEstadoLocked(PX_EST_SEM_CONTA, "");
  }
  pthread_mutex_unlock(&trava);
  return ok;
}

void plex_cancelar_entrada(void) {
  pthread_mutex_lock(&trava);
  cancelEntrada++;
  if (jobCtl) rede_job_cancelar(jobCtl);
  if (estado == PX_EST_CODIGO || estado == PX_EST_ENTRANDO)
    definirEstadoLocked(PX_EST_SEM_CONTA, "");
  pthread_mutex_unlock(&trava);
}

unsigned px_setup_conta(PxConta *out, int *perfil) {
  garantir(); pthread_mutex_lock(&trava); conferirPerfilLocked();
  *out = conta; *perfil = perfilLido; unsigned g = geracao;
  pthread_mutex_unlock(&trava); return g;
}
int px_setup_aceitar(const PxConta *c, int perfil, unsigned generation) {
  int ok = 0; pthread_mutex_lock(&trava);
  if (perfil == perfis_ativo() && perfil == perfilLido && generation == geracao && c->token[0] && c->servidorId[0]) {
    int selectionChanged = strcmp(conta.bibliotecas, c->bibliotecas) != 0;
    if (!gravarConta(c, perfil)) { pthread_mutex_unlock(&trava); return 0; }
    int mesmaConta = !selectionChanged && !strcmp(conta.servidorId, c->servidorId) &&
      !strcmp(conta.base, c->base) && !strcmp(conta.token, c->token);
    avancarComPlaybackLocked(mesmaConta); conta = *c;
    if (selectionChanged) { srvidx_limpar(&idx); idxTag[0] = 0; srvidx_apagar(perfil, "px"); }
    idxConferirLocked();
    definirEstadoLocked(PX_EST_CONECTADO, c->servidorNome); enfileirarLocked(T_BIBLIOTECAS, ""); ok = 1;
  }
  pthread_mutex_unlock(&trava); return ok;
}

int plex_proximo_servidor(void) {
  int ok = 0;
  garantir();
  pthread_mutex_lock(&trava);
  conferirPerfilLocked();
  if (estado == PX_EST_CONECTADO && conta.tokenConta[0]) {
    avancarLocked();                   // the old server's rows/sessions go with it
    definirEstadoLocked(PX_EST_ENTRANDO, "");
    ok = enfileirarLocked(T_RESOLVER, "next");
  }
  pthread_mutex_unlock(&trava);
  return ok;
}

unsigned plex_bibliotecas_probe(int *ultimoOk) {
  unsigned v;
  pthread_mutex_lock(&trava);
  conferirPerfilLocked();
  v = bibSeq;
  if (ultimoOk) *ultimoOk = bibOk;
  pthread_mutex_unlock(&trava);
  return v;
}

unsigned plex_testar_bibliotecas(void) {
  unsigned id = 0;
  garantir();
  pthread_mutex_lock(&trava);
  conferirPerfilLocked();
  if (estado == PX_EST_CONECTADO) {
    unsigned novo = ++bibProxId;
    if (!novo) novo = ++bibProxId;
    if (enfileirarProbeLocked(T_BIBLIOTECAS, "", novo)) id = novo;
  }
  pthread_mutex_unlock(&trava);
  return id;
}

int plex_teste_bibliotecas_estado(unsigned id, int *ok) {
  int fim;
  if (ok) *ok = 0;
  if (!id) return 1;
  pthread_mutex_lock(&trava);
  conferirPerfilLocked();
  fim = bibTesteId && (int)(bibTesteId - id) >= 0;
  if (fim && ok) *ok = bibTesteId == id ? bibTesteOk : 0;
  pthread_mutex_unlock(&trava);
  return fim;
}

unsigned plex_fileiras_versao(void) {
  unsigned v;
  pthread_mutex_lock(&trava);
  conferirPerfilLocked();
  v = snapVersao;
  pthread_mutex_unlock(&trava);
  return v;
}

int plex_chave_fileira(const char *chave) { return chave && !strncmp(chave, "plex_", 5); }

int plex_fileiras_copiar(CatItem *itens, int maxItens, CatFileira *fils, int maxFils, int *nItens) {
  int r, nf = 0, ni = 0;
  if (nItens) *nItens = 0;
  pthread_mutex_lock(&trava);
  conferirPerfilLocked();
  for (r = 0; r < nSnapFils && nf < maxFils; r++) {
    const CatFileira *f = &snapFils[r];
    if (ni + f->n > maxItens) break;
    if (itens) memcpy(itens + ni, snapItens + f->ini, sizeof(CatItem) * (size_t)f->n);
    fils[nf] = *f;
    fils[nf].ini = ni;
    ni += f->n;
    nf++;
  }
  pthread_mutex_unlock(&trava);
  if (nItens) *nItens = ni;
  return nf;
}

int plex_pagina(const char *chave, int inicio, int limite, CatItem *out, int max, int *total, int *raw) {
  if (raw) *raw = 0;
  PxConta c;
  RedeJob *j = NULL;
  unsigned g;
  int n;
  if (total) *total = 0;
  if (!plex_chave_fileira(chave) || !out || max <= 0 || inicio < 0 || limite <= 0) return -1;
  if (limite > 100) limite = 100;
  if (!strcmp(chave + 5, "nextup")) {
    if (total) *total = 0;
    if (inicio) return 0;
    n = plex_atividade("nextup", out, max);
    if (total && n > 0) *total = n;
    if (raw && n > 0) *raw = n;
    return n;
  }
  pthread_mutex_lock(&trava);
  conferirPerfilLocked();
  if (estado != PX_EST_CONECTADO) { pthread_mutex_unlock(&trava); return -1; }
  c = conta; g = geracao;
  if (grupo) j = rede_job_criar(grupo);
  pthread_mutex_unlock(&trava);
  { const char *id = chave + 5;
    if (!strcmp(id, "collections") || !strcmp(id, "playlists") || !strncmp(id, "group_", 6) || !strncmp(id, "list_", 5)) {
      RedeResposta r;
      char rota[256];
      int e;
      if (!strncmp(id, "group_", 6) || !strncmp(id, "list_", 5)) {
        const char *rk = id + (id[0] == 'g' ? 6 : 5);
        if (!soDigitos(rk, 20)) { rede_job_soltar(j); apagarSegredo(&c, sizeof c); return -1; }
        snprintf(rota, sizeof rota, "%s/%s/%s?includeGuids=1&X-Plex-Container-Start=%d&X-Plex-Container-Size=%d",
          id[0] == 'g' ? "/library/collections" : "/playlists", rk, id[0] == 'g' ? "children" : "items", inicio, limite);
      } else snprintf(rota, sizeof rota, "%sincludeGuids=1&X-Plex-Container-Start=%d&X-Plex-Container-Size=%d",
          !strcmp(id, "collections") ? "/library/all?type=18&" : "/playlists?", inicio, limite);
      e = pedirServidor(&c, rota, "GET", "collection items", PX_PRAZO_LISTA_MS, j, &r);
      n = e ? e : px_ler_itensEx(&c, r.corpo, r.n_corpo, out, max, total, raw);
      rede_resposta_limpar(&r);
    } else {
      n = px_itensEx(&c, j, id, inicio, limite, out, max, total, raw);
    }
  }
  rede_job_soltar(j);
  apagarSegredo(&c, sizeof c);
  pthread_mutex_lock(&trava);
  conferirPerfilLocked();
  if (g != geracao) n = -1;
  pthread_mutex_unlock(&trava);
  return n;
}

// `job` (may be NULL) cancels the requests: the control worker passes its own,
// so a cancel never waits for /library/onDeck and its per-episode details.
static int plexAtividadeComJob(const char *modo, CatItem *out, int max, RedeJob *job) {
  PxConta c;
  RedeJob *j = NULL;
  RedeResposta r;
  char caminho[200];
  unsigned g;
  int n, e;
  if (strcmp(modo, "resume") && strcmp(modo, "nextup")) return -1;
  pthread_mutex_lock(&trava);
  conferirPerfilLocked();
  if (estado != PX_EST_CONECTADO) { pthread_mutex_unlock(&trava); return 0; }
  c = conta; g = geracao;
  if (grupo) j = rede_job_criar(grupo);
  pthread_mutex_unlock(&trava);
  snprintf(caminho, sizeof caminho, "%s?includeGuids=1&X-Plex-Container-Start=0&X-Plex-Container-Size=%d",
           !strcmp(modo, "resume") ? "/hubs/home/continueWatching" : "/library/onDeck", max);
  e = pedirServidor(&c, caminho, "GET", "activity", PX_PRAZO_LISTA_MS, job, &r);
  n = e;
  if (!e) {
    const char *ai, *af, *p;
    n = 0;
    if (arrayDe(r.corpo, r.n_corpo, "Metadata", &ai, &af)) {
      char (*rks)[24] = max > 0 ? calloc((size_t)max, sizeof *rks) : NULL;
      p = ai + 1;
      while (n < max && (p = elemento(p, af)) != NULL) {
        const char *f = depoisElemento(p);
        char tipo[24] = "", serie[40] = "";
        CatItem *it = &out[n];
        if (!f) break;
        txtRaiz(p, f, "type", tipo, sizeof tipo);
        if (!strcmp(tipo, "episode") && chaveTxt(p, f, "grandparentRatingKey", serie, sizeof serie)) {
          SrvIdxItem s = {0};
          pthread_mutex_lock(&trava);
          for (int k = 0; k < idx.n; k++)
            if (idx.v[k].tipo == 's' && !strcmp(idx.v[k].item, serie)) { s = idx.v[k]; break; }
          pthread_mutex_unlock(&trava);
          if (px_detalhe(&c, job, serie, it) == PX_OK) {
            double dur = numRaiz(p, f, "duration", 0), pos = numRaiz(p, f, "viewOffset", 0);
            if (s.imdb[0]) copiar(it->imdb, sizeof it->imdb, s.imdb);
            else if (s.tmdb > 0) snprintf(it->imdb, sizeof it->imdb, "tmdb:%ld", s.tmdb);
            it->temporada = (int)numRaiz(p, f, "parentIndex", 0);
            it->episodio = (int)numRaiz(p, f, "index", 0);
            txtRaiz(p, f, "title", it->nomeEpisodio, sizeof it->nomeEpisodio);
            it->retomadoMs = (long long)numRaiz(p, f, "lastViewedAt", 0) * 1000LL;
            it->progresso = dur > pos && pos > 0 ? (int)(pos * 100.0 / dur) : 0;
            it->restanteMin = dur > pos ? (int)((dur - pos) / 60000.0) : 0;
            n++;
          }
        } else if (itemDeExRk(&c, p, f, it, 1, rks ? rks[n] : NULL)) n++;
        p = f;
      }
      desambiguarEdicoes(&c, out, rks, n);
      free(rks);
    }
  }
  rede_resposta_limpar(&r);
  rede_job_soltar(j);
  apagarSegredo(&c, sizeof c);
  pthread_mutex_lock(&trava);
  conferirPerfilLocked();
  if (g != geracao) n = -1;
  pthread_mutex_unlock(&trava);
  return n;
}
int plex_atividade(const char *modo, CatItem *out, int max) {
  return plexAtividadeComJob(modo, out, max, NULL);
}

int plex_casamento_ativo(void) {
  int ok;
  pthread_mutex_lock(&trava);
  ok = estado == PX_EST_CONECTADO && conta.token[0] && idx.n > 0;
  pthread_mutex_unlock(&trava);
  return ok;
}
int plex_indice_n(void) {
  int n;
  pthread_mutex_lock(&trava);
  n = idx.n;
  pthread_mutex_unlock(&trava);
  return n;
}

// ------------------------------------------------------ worker: control
static RedeJob *abrirTarefa(const Tarefa *t, PxConta *c) {
  RedeJob *j = NULL;
  pthread_mutex_lock(&trava);
  if (t->geracao == geracao && grupo) {
    *c = conta;
    j = rede_job_criar(grupo);
    jobCtl = j;
  }
  pthread_mutex_unlock(&trava);
  return j;
}
static int aindaVale(const Tarefa *t, RedeJob *j) {
  return t->geracao == geracao && rede_job_estado(j) == REDE_OK;
}
static void fecharTarefa(RedeJob *j) {
  pthread_mutex_lock(&trava);
  // The probe is not cleared here: trabalharCtl ends whatever is left of it.
  if (jobCtl == j) jobCtl = NULL;
  pthread_mutex_unlock(&trava);
  rede_job_soltar(j);
}

// plex.tv said 401: the account token is dead. Keep nothing but the device id.
static void expirouLocked(void) {
  avancarLocked();
  apagarSegredo(conta.tokenConta, sizeof conta.tokenConta);
  apagarSegredo(conta.token, sizeof conta.token);
  conta.base[0] = 0;
  gravarConta(&conta, perfilLido);
  definirEstadoLocked(PX_EST_EXPIROU, "session expired");
}

static void publicarConta(const Tarefa *t, RedeJob *j, PxConta *c, int nServidores) {
  pthread_mutex_lock(&trava);
  if (aindaVale(t, j)) {
    copiar(c->dispositivoNome, sizeof c->dispositivoNome, conta.dispositivoNome);
    conta = *c;
    nServ = nServidores;
    // The automatic re-resolve after a failed refresh (T_RESOLVER, a[0] == 0)
    // keeps its mark: the refresh it queues failing again gives up instead of
    // re-resolving forever (401 loop). Sign-in and "next server" clear it.
    if (t->tipo != T_RESOLVER || t->a[0]) reresolveu = 0;
    gravarConta(&conta, perfilLido);
    idxConferirLocked();
    definirEstadoLocked(PX_EST_CONECTADO, conta.servidorNome);
    // A re-resolve for "Testar conexao" hands its id to the refresh it queues.
    probeTarefaPassarLocked(t, T_BIBLIOTECAS);
  } else probeTarefaConcluirLocked(t, 0);
  pthread_mutex_unlock(&trava);
}

// Finds the server on the account and a reachable connection. `ciclar`: take
// the server after the current one instead of the current/default one.
int px_setup_manual(PxConta *c, const char *url, RedeJob *job) {
  char base[512];
  if (!url || strchr(url, '@') || jf_url_normalizar(url, base, sizeof base) != JF_OK || strlen(base) >= sizeof c->base) return PX_ERR_ENTRADA;
  PxServidor s[PX_SERVIDORES_MAX]; int n = px_recursos(c, job, s, PX_SERVIDORES_MAX), e = PX_ERR_SEM_SERVIDOR;
  for (int i = 0; i < n; i++) {
    s[i].nCon = 1; memset(s[i].con, 0, sizeof s[i].con);
    copiar(s[i].con[0].uri, sizeof s[i].con[0].uri, base);
    e = px_escolher(c, job, &s[i]);
    if (e == PX_OK || e == PX_ERR_CANCELADO) break;
  }
  apagarSegredo(s, sizeof s); return n < 0 ? n : e;
}

static int resolverServidor(PxConta *c, RedeJob *j, int ciclar, int *nServidores) {
  PxServidor *srv = malloc(sizeof *srv * PX_SERVIDORES_MAX);
  int n, i, atual = -1, ini, e = PX_ERR_SEM_SERVIDOR, tentativas;
  if (!srv) return PX_ERR_REDE;
  n = px_recursos(c, j, srv, PX_SERVIDORES_MAX);
  if (n < 0) { free(srv); return n; }
  if (nServidores) *nServidores = n;
  if (n == 0) { free(srv); return PX_ERR_SEM_SERVIDOR; }
  for (i = 0; i < n; i++) if (c->servidorId[0] && !strcasecmp(srv[i].id, c->servidorId)) atual = i;
  if (ciclar && atual >= 0) ini = (atual + 1) % n;
  else if (atual >= 0) ini = atual;
  else { ini = 0; for (i = 0; i < n; i++) if (srv[i].dono) { ini = i; break; } }
  // Cycling tries exactly one server; the default walks the list until one answers.
  for (tentativas = ciclar && atual >= 0 ? 1 : n, i = 0; i < tentativas; i++) {
    e = px_escolher(c, j, &srv[(ini + i) % n]);
    if (e != PX_ERR_SEM_SERVIDOR) break;
  }
  apagarSegredo(srv, sizeof *srv * PX_SERVIDORES_MAX);
  free(srv);
  return e;
}

// Display name from plex.tv. Best effort: a failure leaves the name empty.
static void buscarUsuario(PxConta *c, RedeJob *j) {
  RedeResposta r;
  if (pedir(c, PX_TV "/api/v2/user", c->tokenConta, "GET", "account", 0, j, &r) == PX_OK) {
    px_ler_usuario(r.corpo, r.n_corpo, c->usuario, sizeof c->usuario);
    apagarSegredo(r.corpo, r.n_corpo);
    rede_resposta_limpar(&r);
  }
}

static void tarefaPin(const Tarefa *t) {
  PxConta c;
  RedeJob *j = abrirTarefa(t, &c);
  PxPin pin;
  char id[24], cod[8];
  unsigned meu;
  int e, exp = 0, nServidores = 0;
  if (!j) return;
  meu = t->entrada;
  e = px_pin_criar(&c, j, id, sizeof id, cod, sizeof cod, &exp);
  if (e != PX_OK) {
    pthread_mutex_lock(&trava);
    if (aindaVale(t, j) && meu == cancelEntrada) definirErroLocked(e);
    pthread_mutex_unlock(&trava);
    apagarSegredo(&c, sizeof c);
    fecharTarefa(j);
    return;
  }
  pxpin_criado(&pin, agoraMs(), id, cod, exp);
  pthread_mutex_lock(&trava);
  if (aindaVale(t, j) && meu == cancelEntrada) definirEstadoLocked(PX_EST_CODIGO, pin.codigo);
  pthread_mutex_unlock(&trava);
  // POLLING ENDS on link, expiry, cancel, profile switch or too many failures:
  // nothing polls plex.tv after the person leaves the screen.
  while (pin.est == PXP_ESPERANDO) {
    unsigned k;
    unsigned long long agora;
    for (k = 0; k < PXPIN_INTERVALO_MS / 100u; k++) {
      struct timespec d = { 0, 100 * 1000000L };
      int vivo;
      pthread_mutex_lock(&trava);
      vivo = aindaVale(t, j) && meu == cancelEntrada && !parar;
      pthread_mutex_unlock(&trava);
      if (!vivo) { pxpin_cancelar(&pin); goto fim; }
      nanosleep(&d, NULL);
    }
    agora = agoraMs();
    pxpin_relogio(&pin, agora);
    if (pin.est == PXP_ESPERANDO && pxpin_vencido(&pin, agora)) {
      char tok[96] = "";
      e = px_pin_conferir(&c, j, pin.id, tok, sizeof tok);
      pxpin_resultado(&pin, agoraMs(), e, tok);
      apagarSegredo(tok, sizeof tok);
    }
  }
  if (pin.est == PXP_LIGADO) {
    copiar(c.tokenConta, sizeof c.tokenConta, pin.token);
    pthread_mutex_lock(&trava);
    if (aindaVale(t, j) && meu == cancelEntrada) definirEstadoLocked(PX_EST_ENTRANDO, "");
    pthread_mutex_unlock(&trava);
    buscarUsuario(&c, j);
    c.base[0] = c.servidorId[0] = 0;
    e = resolverServidor(&c, j, 0, &nServidores);
    if (e == PX_OK) { publicarConta(t, j, &c, nServidores); }
    else {
      pthread_mutex_lock(&trava);
      if (aindaVale(t, j) && meu == cancelEntrada) {
        copiar(conta.tokenConta, sizeof conta.tokenConta, c.tokenConta);
        copiar(conta.usuario, sizeof conta.usuario, c.usuario);
        nServ = nServidores;
        definirErroLocked(e);
      }
      pthread_mutex_unlock(&trava);
    }
  } else if (pin.est != PXP_CANCELADO) {
    pthread_mutex_lock(&trava);
    if (aindaVale(t, j) && meu == cancelEntrada)
      definirErroLocked(pin.est == PXP_EXPIRADO ? PX_ERR_EXPIRADO : PX_ERR_REDE);
    pthread_mutex_unlock(&trava);
  }
fim:
  apagarSegredo(&pin, sizeof pin);
  apagarSegredo(&c, sizeof c);
  fecharTarefa(j);
}

static void tarefaResolver(const Tarefa *t) {
  PxConta c;
  RedeJob *j = abrirTarefa(t, &c);
  int e, nServidores = 0;
  if (!j) {
    pthread_mutex_lock(&trava);
    probeTarefaConcluirLocked(t, 0);
    pthread_mutex_unlock(&trava);
    return;
  }
  e = resolverServidor(&c, j, !strcmp(t->a, "next"), &nServidores);
  if (e == PX_OK) publicarConta(t, j, &c, nServidores);
  else {
    pthread_mutex_lock(&trava);
    if (aindaVale(t, j)) {
      if (e == PX_ERR_AUTH) expirouLocked();
      else definirErroLocked(e);
      bibOk = 0; bibSeq++;
    }
    probeTarefaConcluirLocked(t, 0);
    pthread_mutex_unlock(&trava);
  }
  apagarSegredo(&c, sizeof c);
  fecharTarefa(j);
}

// THE MATCHING INDEX PASS (same policy as jellyfin.c): incremental from the
// newest updatedAt when an index exists, then a count check per library that
// pays for one full rebuild only when the totals disagree (deletions).
// Episodes (fetched on demand) survive a rebuild.
static void indexar(const Tarefa *t, RedeJob *j, const PxConta *c, const PxBiblioteca *libs, int nl) {
  SrvIdx novo;
  char tag[JFID_TAG + 1], *txt = NULL;
  long long marca;
  unsigned long long snapSeq;
  int nAtual, totalTodos, e = PX_OK, incremental, passada, i, perfil = -1;
  pthread_mutex_lock(&trava);
  if (!aindaVale(t, j)) { pthread_mutex_unlock(&trava); return; }
  idxConferirLocked();
  marca = idx.marca;
  nAtual = srvidx_n_tipo(&idx, 'm') + srvidx_n_tipo(&idx, 's');
  copiar(tag, sizeof tag, idxTag);
  snapSeq = vistoSeq;
  pthread_mutex_unlock(&trava);
  if (!tag[0]) return;
  incremental = marca > 0 && nAtual > 0;
  for (passada = 0; passada < 2; passada++) {
    srvidx_iniciar(&novo);
    totalTodos = 0;
    for (i = 0; i < nl && e == PX_OK; i++) {
      if (!srv_biblioteca_selecionada(c->bibliotecas, libs[i].id)) continue;
      int inicio = 0, total = 0, vistos;
      if (incremental) {
        e = px_indice(c, j, libs[i].id, 0, 0, 0, &novo, &total);   // the count, nothing else
        if (e < 0) break;
        e = PX_OK;
        totalTodos += total;
      }
      do {
        pthread_mutex_lock(&trava);
        if (!aindaVale(t, j)) e = PX_ERR_CANCELADO;
        pthread_mutex_unlock(&trava);
        if (e != PX_OK) break;
        vistos = px_indice(c, j, libs[i].id, inicio, PX_PAGINA_INDICE, incremental ? marca : 0, &novo, &total);
        if (vistos < 0) { e = vistos; break; }
        if (!vistos) break;
        inicio += vistos;
      } while (inicio < total && novo.n < SRVIDX_MAX);
    }
    if (e != PX_OK) break;
    char desmImdb[64][12]; char desmTipo[64]; int nDesm = 0;
    long long agoraWall = (long long)time(NULL) * 1000LL;
    pthread_mutex_lock(&trava);
    if (!aindaVale(t, j) || strcmp(tag, idxTag)) e = PX_ERR_CANCELADO;
    else {
      unsigned long long agoraImp = agoraMs();
      for (int qi = 0; qi < novo.n; qi++) {
        SrvIdxItem *nv = &novo.v[qi];
        unsigned char pendV = 0;
        const SrvIdxItem *old = NULL;
        if (nv->tipo != 'm' && nv->tipo != 's') continue;
        if (srvvisto_pendencia(vistoPend, nVistoPend, nv->item, nv->imdb, 0, 0, &pendV) ||
            vistoLocalRecenteLocked(nv->item, snapSeq, &pendV)) {
          nv->visto = pendV;
          continue;
        }
        for (int oj = 0; oj < idx.n; oj++) {
          if (!strcmp(idx.v[oj].item, nv->item)) { old = &idx.v[oj]; break; }
        }
        if (nv->visto) {
          ultImportRegistrarLocked(nv->item, 1, agoraImp);
        } else if (old && old->visto) {
          ultImportRegistrarLocked(nv->item, 0, agoraImp);
          if (nv->imdb[0])
            cat_historico_definir_tempo(nv->imdb, nv->tipo == 's' ? "series" : "movie", 0, agoraWall);
        }
      }
      if (incremental) { srvidx_juntar(&idx, &novo); indiceVersao++; }
      else {
        int k;
        for (k = 0; k < idx.n; k++) if (idx.v[k].tipo == 'e') srvidx_por(&novo, &idx.v[k]);
        indiceVersao++; srvidx_limpar(&idx);
        idx = novo;
        srvidx_iniciar(&novo);
      }
    }
    nAtual = srvidx_n_tipo(&idx, 'm') + srvidx_n_tipo(&idx, 's');
    // WATCHED STATE BACK (#617), as in jellyfin.c's indexar.
    { int i;
      for (i = 0; i < idx.n; i++) {
        unsigned char pendV = 0;
        if ((idx.v[i].tipo != 'm' && idx.v[i].tipo != 's') || !idx.v[i].imdb[0]) continue;
        if (srvvisto_pendencia(vistoPend, nVistoPend, idx.v[i].item, idx.v[i].imdb, 0, 0, &pendV) ||
            vistoLocalRecenteLocked(idx.v[i].item, snapSeq, NULL)) continue;
        if (idx.v[i].visto) {
          ultImportRegistrarLocked(idx.v[i].item, 1, agoraMs());
          cat_historico_definir_tempo(idx.v[i].imdb, idx.v[i].tipo == 's' ? "series" : "movie",
                                    // Watched without a date: keep any newer known mark (ms 0 = "now").
                                    1, idx.v[i].vistoMs > 0 ? idx.v[i].vistoMs : 1);
        }
      }
    }
    snapSeq = vistoSeq;
    pthread_mutex_unlock(&trava);
    for (int di = 0; di < nDesm; di++) {
      SrvAchado oa;
      const char *tp = desmTipo[di] == 's' ? "series" : "movie";
      int outro = (jellyfin_tem(desmImdb[di], tp, &oa) && oa.visto) ||
                  (emby_tem(desmImdb[di], tp, &oa) && oa.visto);
      if (!outro) cat_historico_definir_tempo(desmImdb[di], tp, 0, agoraWall);
    }
    srvidx_limpar(&novo);
    if (e != PX_OK) break;
    printf("[plex] index: %d title(s), %s pass\n", nAtual, incremental ? "incremental" : "full");
    if (!incremental || totalTodos == nAtual) break;
    incremental = 0;
  }
  srvidx_limpar(&novo);
  if (e != PX_OK) return;
  pthread_mutex_lock(&trava);
  if (aindaVale(t, j) && !strcmp(tag, idxTag)) { txt = srvidx_serializar(&idx, tag); perfil = perfilLido; }
  pthread_mutex_unlock(&trava);
  if (txt && perfil >= 0) srvidx_gravar_texto(perfil, "px", txt);
  free(txt);
}

static void tarefaBibliotecas(const Tarefa *t) {
  PxConta c;
  RedeJob *j = abrirTarefa(t, &c);
  PxBiblioteca libs[PX_FIL_MAX];
  CatItem *itens;
  CatFileira *fils;
  int nl, nsel = 0, nf = 0, ni = 0, e = PX_OK, i, por;
  if (!j) {
    pthread_mutex_lock(&trava);
    probeTarefaConcluirLocked(t, 0);
    pthread_mutex_unlock(&trava);
    return;
  }
  itens = calloc(PX_ITENS_MAX, sizeof *itens);
  fils = calloc((size_t)PX_FIL_MAX + 1, sizeof *fils);
  if (!itens || !fils) {
    free(itens); free(fils);
    apagarSegredo(&c, sizeof c);
    pthread_mutex_lock(&trava);
    probeTarefaConcluirLocked(t, 0);
    pthread_mutex_unlock(&trava);
    fecharTarefa(j);
    return;
  }
  nl = px_bibliotecas(&c, j, libs, PX_FIL_MAX);
  if (nl < 0) e = nl;
  for (i = 0; i < nl; i++)
    if (srv_biblioteca_selecionada(c.bibliotecas, libs[i].id)) nsel++;
  por = nsel > 0 ? (PX_ITENS_MAX - PX_POR_FILEIRA) / nsel : PX_POR_FILEIRA;
  if (por > PX_POR_FILEIRA) por = PX_POR_FILEIRA;
  if (por < 1) por = 1;
  for (i = 0; i < nl && e == PX_OK && nf < PX_FIL_MAX; i++) {
    int room = PX_ITENS_MAX - ni, want = por < room ? por : room;
    if (!srv_biblioteca_selecionada(c.bibliotecas, libs[i].id)) continue;
    if (want <= 0) break;
    int total, n = px_itens(&c, j, libs[i].id, 0, want, itens + ni, want, &total);
    if (n < 0) { e = n; break; }
    if (!n) continue;
    memset(&fils[nf], 0, sizeof fils[nf]);
    snprintf(fils[nf].chave, sizeof fils[nf].chave, "plex_%s", libs[i].id);
    snprintf(fils[nf].titulo, sizeof fils[nf].titulo, "%s · Plex", libs[i].nome);
    copiar(fils[nf].tipo, sizeof fils[nf].tipo, libs[i].tipo);
    fils[nf].ini = ni; fils[nf].n = n;
    ni += n; nf++;
  }
  if (e == PX_OK) indexar(t, j, &c, libs, nl);
  if (e == PX_OK && nf < PX_FIL_MAX + 1 && PX_ITENS_MAX - ni > 0) {
    int room = PX_ITENS_MAX - ni;
    int n = plexAtividadeComJob("nextup", itens + ni, room < PX_POR_FILEIRA ? room : PX_POR_FILEIRA, j);
    if (n > 0) {
      memset(&fils[nf], 0, sizeof fils[nf]);
      copiar(fils[nf].chave, sizeof fils[nf].chave, "plex_nextup");
      copiar(fils[nf].titulo, sizeof fils[nf].titulo, c.servidorNome);
      copiar(fils[nf].tipo, sizeof fils[nf].tipo, "series");
      fils[nf].ini = ni; fils[nf].n = n;
      ni += n; nf++;
    }
  }
  pthread_mutex_lock(&trava);
  if (aindaVale(t, j)) {
    if (e == PX_OK) {
      // The periodic refresh usually brings the same rows: rebuild the Home
      // only when something a row shows changed.
      int igual = nf == nSnapFils && ni == nSnapItens && snapItens, q;
      for (q = 0; igual && q < nf; q++) igual = !strcmp(fils[q].chave, snapFils[q].chave) && fils[q].n == snapFils[q].n;
      for (q = 0; igual && q < ni; q++)
        igual = !strcmp(itens[q].imdb, snapItens[q].imdb) && itens[q].progresso == snapItens[q].progresso &&
                !strcmp(itens[q].poster, snapItens[q].poster);
      free(snapItens);
      snapItens = itens; itens = NULL;
      memcpy(snapFils, fils, sizeof(CatFileira) * (size_t)nf);
      nSnapFils = nf; nSnapItens = ni;
      if (!igual) snapVersao++;
      reresolveu = 0;
      bibOk = 1; bibSeq++;
      probeTarefaConcluirLocked(t, 1);
    } else if ((e == PX_ERR_REDE || e == PX_ERR_AUTH) && !reresolveu) {
      // The saved connection may be stale (new IP, relay, rotated server
      // token): ask plex.tv once for fresh ones before giving up.
      reresolveu = 1;
      if (!probeTarefaPassarLocked(t, T_RESOLVER)) { bibOk = 0; bibSeq++; }
    } else { bibOk = 0; bibSeq++; probeTarefaConcluirLocked(t, 0); }
  } else probeTarefaConcluirLocked(t, 0);
  pthread_mutex_unlock(&trava);
  free(itens);
  free(fils);
  apagarSegredo(&c, sizeof c);
  fecharTarefa(j);
}

// Registers check-in sessions for freshly listed sources (under trava).
static void registrarSessoesLocked(const PxPlayback *pb) {
  int i, k;
  for (i = 0; i < pb->n; i++) {
    int alvo = -1, igual = 0;
    unsigned long long velho = ~0ull;
    // A direct-play URL is the same every time the title is listed (unlike a
    // Jellyfin PlaySessionId), so a repeat refreshes the waiting entry and
    // never duplicates one that is already playing.
    for (k = 0; k < PX_SESSOES; k++)
      if (sessoes[k].ativo && sessoes[k].geracao == geracao && !strcmp(sessoes[k].s.url, pb->sessao[i].url)) {
        igual = 1;
        if (!sessoes[k].iniciado) { sessoes[k].s = pb->sessao[i]; sessoes[k].criadoMs = agoraMs(); }
        break;
      }
    if (igual) continue;
    for (k = 0; k < PX_SESSOES; k++) {
      if (!sessoes[k].ativo) { alvo = k; break; }
      if (!sessoes[k].iniciado && sessoes[k].criadoMs < velho) { velho = sessoes[k].criadoMs; alvo = k; }
    }
    if (alvo < 0) break;
    memset(&sessoes[alvo], 0, sizeof sessoes[alvo]);
    sessoes[alvo].ativo = 1;
    sessoes[alvo].geracao = geracao;
    sessoes[alvo].criadoMs = agoraMs();
    sessoes[alvo].s = pb->sessao[i];
  }
}

static void tarefaFontes(const Tarefa *t) {
  PxConta c;
  RedeJob *j = abrirTarefa(t, &c);
  char tag[JFID_TAG + 1], item[JFID_ITEM + 1];
  PxPlayback *pb;
  int e;
  if (!j) return;
  pb = malloc(sizeof *pb);
  if (!pb || !jfid_partes_p(JFID_PREFIXO_PLEX, t->a, tag, item)) e = PX_ERR_ENTRADA;
  else if (strncasecmp(c.servidorId, tag, JFID_TAG)) e = PX_ERR_OUTRO_SERVIDOR;
  else e = px_fontes(&c, j, item, pb);
  pthread_mutex_lock(&trava);
  if (aindaVale(t, j) && !strcmp(fontesAlvo, t->a)) {
    if (e != PX_OK) fontesEstado = PX_FONTES_FALHOU;
    else {
      free(fontesLista);
      fontesLista = pb->n ? malloc(sizeof(Stream) * (size_t)pb->n) : NULL;
      nFontes = fontesLista ? pb->n : 0;
      if (nFontes) memcpy(fontesLista, pb->fonte, sizeof(Stream) * (size_t)nFontes);
      fontesEstado = PX_FONTES_PRONTO;
      registrarSessoesLocked(pb);
    }
  }
  pthread_mutex_unlock(&trava);
  if (pb) { apagarSegredo(pb, sizeof *pb); free(pb); }
  apagarSegredo(&c, sizeof c);
  fecharTarefa(j);
}

static void *trabalharCtl(void *u) {
  (void)u;
  for (;;) {
    Tarefa t;
    pthread_mutex_lock(&trava);
    while (!parar && !nCtl) pthread_cond_wait(&sinalCtl, &trava);
    if (parar) { pthread_mutex_unlock(&trava); break; }
    t = filaCtl[iniCtl];
    apagarSegredo(&filaCtl[iniCtl], sizeof filaCtl[iniCtl]);
    iniCtl = (iniCtl + 1) % PX_FILA_CTL;
    nCtl--;
    // The probe leaves the queue and becomes the running one in the same
    // critical section: a cancel in between always sees it (and ends it once).
    probeAtivoId = t.probeId; probeAtivoPerfil = t.probeId ? t.perfil : -1;
    pthread_mutex_unlock(&trava);
    switch (t.tipo) {
      case T_PIN: tarefaPin(&t); break;
      case T_RESOLVER: tarefaResolver(&t); break;
      case T_BIBLIOTECAS: tarefaBibliotecas(&t); break;
      case T_FONTES: tarefaFontes(&t); break;
      default: break;
    }
    // No task returns with its probe still "running": it ends as a failure.
    pthread_mutex_lock(&trava);
    probeTarefaConcluirLocked(&t, 0);
    pthread_mutex_unlock(&trava);
    apagarSegredo(&t, sizeof t);
  }
  return NULL;
}

// ------------------------------------------------------ worker: check-ins & #617
static int vistoDevidoLocked(unsigned long long agora, unsigned long long *proxMinOut) {
  int escolhido = -1;
  unsigned long long menorProx = ~0ull;
  if (estado != PX_EST_CONECTADO || !conta.token[0] || !grupoRel) return -1;
  for (int i = 0; i < nVistoPend; i++) {
    unsigned long long px = vistoPend[i].proxMs > 0 ? (unsigned long long)vistoPend[i].proxMs : 0ull;
    if (px <= agora) return i;
    if (px < menorProx) menorProx = px;
  }
  if (proxMinOut && menorProx != ~0ull) *proxMinOut = menorProx;
  return escolhido;
}

static void *trabalharRel(void *u) {
  (void)u;
  for (;;) {
    Relato r;
    PxConta c;
    RedeJob *j = NULL;
    SrvVistoEnt ent;
    int e, perfil = -1, temVisto = 0;
    char tag[JFID_TAG + 1] = "", serieLookup[SRVIDX_ITEM] = "";
    pthread_mutex_lock(&trava);
    for (;;) {
      unsigned long long agora = agoraMs(), proxMin = 0;
      if (parar || nRel > 0) break;
      int vi = vistoDevidoLocked(agora, &proxMin);
      if (vi >= 0) { temVisto = 1; ent = vistoPend[vi]; break; }
      if (proxMin > agora) {
        struct timespec ts;
        unsigned long long delta = proxMin - agora;
        if (delta > 5000ull) delta = 5000ull;
        clock_gettime(CLOCK_REALTIME, &ts);
        ts.tv_sec += (time_t)(delta / 1000ull);
        ts.tv_nsec += (long)((delta % 1000ull) * 1000000L);
        if (ts.tv_nsec >= 1000000000L) { ts.tv_sec++; ts.tv_nsec -= 1000000000L; }
        pthread_cond_timedwait(&sinalRel, &trava, &ts);
      } else {
        pthread_cond_wait(&sinalRel, &trava);
      }
    }
    if (parar) { pthread_mutex_unlock(&trava); break; }
    if (!temVisto) {
      r = filaRel[iniRel];
      apagarSegredo(&filaRel[iniRel], sizeof filaRel[iniRel]);
      iniRel = (iniRel + 1) % PX_FILA_REL;
      nRel--;
      if (grupoRel && r.conta.token[0]) {
        c = r.conta;
        j = rede_job_criar(grupoRel);
        relEmVoo = j != NULL;
      }
      pthread_mutex_unlock(&trava);
      if (j) {
        px_reportar(&c, j, r.evento, &r.s, r.pos);
        pthread_mutex_lock(&trava);
        relEmVoo = 0;
        pthread_mutex_unlock(&trava);
        rede_job_soltar(j);
        apagarSegredo(&c, sizeof c);
      }
      apagarSegredo(&r, sizeof r);
    } else {
      c = conta;
      perfil = perfilLido;
      copiar(tag, sizeof tag, idxTag);
      if (!ent.item[0] && ent.imdb[0]) {
        int ks = idxAcharLocked(ent.imdb, "series", NULL, 0, NULL, NULL);
        if (ks >= 0) copiar(serieLookup, sizeof serieLookup, idx.v[ks].item);
      }
      if (grupoRel && c.token[0]) {
        j = rede_job_criar(grupoRel);
        vistoEmVoo = j != NULL;
      }
      pthread_mutex_unlock(&trava);
      if (j) {
        int removidoSemItem = 0;
        e = PX_OK;
        if (!ent.item[0] && serieLookup[0] && ent.ep > 0) {
          SrvIdx eps;
          srvidx_iniciar(&eps);
          e = px_indice_episodios(&c, j, serieLookup, &eps);
          if (e >= 0) {
            int ke = srvidx_achar_ep(&eps, serieLookup, ent.temp, ent.ep);
            if (ke >= 0) copiar(ent.item, sizeof ent.item, eps.v[ke].item);
            else removidoSemItem = 1;
            pthread_mutex_lock(&trava);
            if (perfil == perfilLido && !strcmp(tag, idxTag) && rede_job_estado(j) == REDE_OK) {
              srvidx_juntar(&idx, &eps); indiceVersao++;
              epsMarcarLocked(serieLookup);
            }
            pthread_mutex_unlock(&trava);
          }
          srvidx_limpar(&eps);
        } else if (!ent.item[0]) {
          removidoSemItem = 1;
        }
        if (e >= 0 && ent.item[0]) e = px_marcar_visto(&c, j, ent.item, ent.visto);
        else if (removidoSemItem) e = PX_ERR_HTTP; // item ainda nao indexado: mantem na fila para a proxima indexacao
        pthread_mutex_lock(&trava);
        vistoEmVoo = 0;
        int atualizadoNaRam = 0;
        if (perfil == perfilLido && !strcmp(tag, idxTag)) {
          atualizadoNaRam = 1;
          if (e == PX_OK && ent.item[0]) {
            vistoLocalRegistrarLocked(ent.item, ent.visto);
            for (int k = 0; k < idx.n; k++) {
              if (!strcmp(idx.v[k].item, ent.item)) {
                idx.v[k].visto = ent.visto;
                if (idx.v[k].tipo == 'e')
                  epDesmDefinirLocked(idx.v[k].serie, idx.v[k].temporada, idx.v[k].episodio, !ent.visto);
                indiceVersao++;
                break;
              }
            }
          }
          for (int i = 0; i < nVistoPend; i++) {
            SrvVistoEnt *q = &vistoPend[i];
            int mesmoItem = (ent.item[0] && q->item[0] && !strcmp(q->item, ent.item)) ||
                            (ent.imdb[0] && q->imdb[0] && !strcmp(q->imdb, ent.imdb) &&
                             q->temp == ent.temp && q->ep == ent.ep);
            if (!mesmoItem) continue;
            if (q->ms == ent.ms && q->visto == ent.visto) {
              if (e == PX_OK) {
                srvvisto_remover_idx(vistoPend, &nVistoPend, i);
              } else {
                if (e == PX_ERR_AUTH && rede_job_estado(j) == REDE_OK) expirouLocked();
                if (q->tentativas < 250) q->tentativas++;
                unsigned shift = q->tentativas > 4 ? 4u : (unsigned)q->tentativas;
                long long backoff = 5000LL << shift;
                if (backoff > 60000LL) backoff = 60000LL;
                q->proxMs = (long long)agoraMs() + backoff;
                if (ent.item[0] && !q->item[0]) copiar(q->item, sizeof q->item, ent.item);
              }
              srvvisto_gravar(perfil, "px", tag, vistoPend, nVistoPend);
            }
            break;
          }
        }
        pthread_mutex_unlock(&trava);
        if (!atualizadoNaRam && e == PX_OK && perfil >= 0 && tag[0]) {
          SrvVistoEnt disk[SRV_VISTO_MAX];
          int nd = srvvisto_carregar(perfil, "px", tag, disk, SRV_VISTO_MAX);
          for (int i = 0; i < nd; i++) {
            int mesmoItem = (ent.item[0] && disk[i].item[0] && !strcmp(disk[i].item, ent.item)) ||
                            (ent.imdb[0] && disk[i].imdb[0] && !strcmp(disk[i].imdb, ent.imdb) &&
                             disk[i].temp == ent.temp && disk[i].ep == ent.ep);
            if (mesmoItem && disk[i].ms == ent.ms && disk[i].visto == ent.visto) {
              srvvisto_remover_idx(disk, &nd, i);
              srvvisto_gravar(perfil, "px", tag, disk, nd);
              break;
            }
          }
        }
        rede_job_soltar(j);
        apagarSegredo(&c, sizeof c);
      }
    }
  }
  return NULL;
}

int plex_relatorios_pendentes(void) {
  int n;
  pthread_mutex_lock(&trava);
  n = nRel + relEmVoo;
  pthread_mutex_unlock(&trava);
  return n;
}

int plex_visto_pendentes(void) {
  int n;
  pthread_mutex_lock(&trava);
  n = nVistoPend + vistoEmVoo;
  pthread_mutex_unlock(&trava);
  return n;
}

void plex_sincronizar_visto(void) {
  garantir();
  pthread_mutex_lock(&trava);
  conferirPerfilLocked();
  if (estado == PX_EST_CONECTADO && nVistoPend > 0) {
    for (int i = 0; i < nVistoPend; i++) vistoPend[i].proxMs = 0;
    pthread_cond_signal(&sinalRel);
  }
  pthread_mutex_unlock(&trava);
}

int plex_url_ativa(const char *url, char *itemOut, size_t tam) {
  int achou = 0;
  if (itemOut && tam) itemOut[0] = 0;
  if (!url || !*url) return 0;
  pthread_mutex_lock(&trava);
  for (int i = 0; i < PX_SESSOES; i++) {
    if (sessoes[i].ativo && sessoes[i].geracao == geracao && !strcmp(sessoes[i].s.url, url)) {
      if (itemOut && tam) copiar(itemOut, tam, sessoes[i].s.ratingKey);
      achou = 1;
      break;
    }
  }
  pthread_mutex_unlock(&trava);
  return achou;
}

int plex_marcar_visto(const char *id, const char *tipo, const VistoPar *pares, int n, int visto) {
  char tag[JFID_TAG + 1], item[JFID_ITEM + 1], serieRk[SRVIDX_ITEM] = "";
  int k, gravar = 0, enq = 0, serie;
  unsigned long long agora;
  long long ms;
  if (!id || !id[0]) return 0;
  garantir();
  pthread_mutex_lock(&trava);
  conferirPerfilLocked();
  if (!idxTag[0] || !conta.servidorId[0]) { pthread_mutex_unlock(&trava); return 0; }
  agora = agoraMs();
  ms = (long long)time(NULL) * 1000LL;
  if (pares && n > 0) {
    k = idxAcharLocked(id, "series", NULL, 0, NULL, NULL);
    if (k < 0) { pthread_mutex_unlock(&trava); return 0; }
    copiar(serieRk, sizeof serieRk, idx.v[k].item);
    for (int i = 0; i < n; i++) {
      SrvVistoEnt ent = {0};
      int t = pares[i].temporada, ep = pares[i].episodio;
      if (t < 0 || ep <= 0) continue;
      int ke = srvidx_achar_ep(&idx, serieRk, t, ep);
      if (ke >= 0) {
        if (ultImportEcoLocked(idx.v[ke].item, visto, agora)) continue;
        copiar(ent.item, sizeof ent.item, idx.v[ke].item);
        idx.v[ke].visto = (unsigned char)(visto ? 1 : 0);
        vistoLocalRegistrarLocked(ent.item, visto);
        epDesmDefinirLocked(serieRk, t, ep, !visto);
      }
      copiar(ent.imdb, sizeof ent.imdb, id);
      ent.temp = (short)t;
      ent.ep = (short)ep;
      ent.visto = (unsigned char)(visto ? 1 : 0);
      ent.ms = ms;
      srvvisto_enfileirar(vistoPend, &nVistoPend, SRV_VISTO_MAX, &ent);
      gravar = 1;
      enq++;
    }
  } else {
    item[0] = 0;
    k = -1;
    if (jfid_partes_p(JFID_PREFIXO_PLEX, id, tag, item) && !strncasecmp(tag, conta.servidorId, JFID_TAG)) {
      for (int i = 0; i < idx.n; i++) if (!strcmp(idx.v[i].item, item)) { k = i; break; }
    } else if (!jfid_e(id)) {
      k = idxAcharLocked(id, tipo, NULL, 0, NULL, NULL);
      if (k >= 0) {
        serie = tipo && (!strcmp(tipo, "series") || !strcmp(tipo, "tv"));
        if (serie) {
          int temp = 0, ep = 0;
          srvidx_id_titulo(id, (char[16]){0}, &(long){0}, &temp, &ep);
          if (temp > 0 && ep > 0) {
            int ke = srvidx_achar_ep(&idx, idx.v[k].item, temp, ep);
            if (ke >= 0) { k = ke; }
            else {
              SrvVistoEnt ent = {0};
              copiar(ent.imdb, sizeof ent.imdb, id);
              char *col = strchr(ent.imdb, ':');
              if (col && strncmp(ent.imdb, "tmdb:", 5)) *col = 0;
              else if (col && !strncmp(ent.imdb, "tmdb:", 5)) {
                char *c2 = strchr(col + 1, ':');
                if (c2) *c2 = 0;
              }
              ent.temp = (short)temp;
              ent.ep = (short)ep;
              ent.visto = (unsigned char)(visto ? 1 : 0);
              ent.ms = ms;
              srvvisto_enfileirar(vistoPend, &nVistoPend, SRV_VISTO_MAX, &ent);
              gravar = 1;
              enq++;
              item[0] = 0;
              k = -1;
            }
          }
        }
        if (k >= 0) copiar(item, sizeof item, idx.v[k].item);
      }
    }
    if (item[0]) {
      if (!ultImportEcoLocked(item, visto, agora)) {
        SrvVistoEnt ent = {0};
        copiar(ent.item, sizeof ent.item, item);
        if (!jfid_e(id)) copiar(ent.imdb, sizeof ent.imdb, id);
        ent.visto = (unsigned char)(visto ? 1 : 0);
        ent.ms = ms;
        if (k >= 0) {
          idx.v[k].visto = (unsigned char)(visto ? 1 : 0);
          if (idx.v[k].tipo == 'e')
            epDesmDefinirLocked(idx.v[k].serie, idx.v[k].temporada, idx.v[k].episodio, !visto);
        }
        vistoLocalRegistrarLocked(ent.item, ent.visto);
        srvvisto_enfileirar(vistoPend, &nVistoPend, SRV_VISTO_MAX, &ent);
        gravar = 1;
        enq++;
      }
    }
  }
  if (gravar && perfilLido >= 0) {
    srvvisto_gravar(perfilLido, "px", idxTag, vistoPend, nVistoPend);
    if (estado == PX_EST_CONECTADO) pthread_cond_signal(&sinalRel);
  }
  pthread_mutex_unlock(&trava);
  return enq;
}

static void relatarLocked(int evento, const Sessao *s, double pos) {
  Relato *r;
  if (!fiosVivos || s->geracao != geracao) return;
  if (nRel >= PX_FILA_REL) {
    int i, alvo = -1;
    for (i = 0; i < nRel; i++) {
      int k = (iniRel + i) % PX_FILA_REL;
      if (filaRel[k].evento == PX_REL_PROGRESSO) { alvo = i; break; }
    }
    if (alvo < 0) return;
    for (i = alvo; i + 1 < nRel; i++)
      filaRel[(iniRel + i) % PX_FILA_REL] = filaRel[(iniRel + i + 1) % PX_FILA_REL];
    nRel--;
  }
  r = &filaRel[(iniRel + nRel) % PX_FILA_REL];
  memset(r, 0, sizeof *r);
  r->evento = evento;
  r->geracao = s->geracao;
  r->pos = pos;
  r->s = s->s; r->conta = conta;
  nRel++;
  pthread_cond_signal(&sinalRel);
}

static Sessao *sessaoDaUrlLocked(const char *url) {
  int i;
  if (!url || !*url) return NULL;
  for (i = 0; i < PX_SESSOES; i++)
    if (sessoes[i].ativo && sessoes[i].geracao == geracao && !strcmp(sessoes[i].s.url, url))
      return &sessoes[i];
  return NULL;
}

void plex_reproducao_tick(const char *url, double pos, double dur, int tocando) {
  Sessao *s;
  unsigned long long agora;
  (void)dur;
  if (!url || strncmp(url, "http", 4)) return;
  pthread_mutex_lock(&trava);
  s = sessaoDaUrlLocked(url);
  if (!s) { pthread_mutex_unlock(&trava); return; }
  agora = agoraMs();
  if (!s->iniciado) {
    if (tocando) {
      int i;
      for (i = 0; i < PX_SESSOES; i++)
        if (&sessoes[i] != s && sessoes[i].ativo && sessoes[i].iniciado) {
          relatarLocked(PX_REL_FIM, &sessoes[i], sessoes[i].ultPos);
          apagarSegredo(sessoes[i].s.url, sizeof sessoes[i].s.url);
          sessoes[i].ativo = 0;
        }
      s->iniciado = 1; s->pausado = 0; s->ultimoMs = agora;
      relatarLocked(PX_REL_INICIO, s, pos);
    }
  } else if (!tocando != !!s->pausado) {
    s->pausado = !tocando; s->ultimoMs = agora;
    relatarLocked(s->pausado ? PX_REL_PAUSA : PX_REL_RETOMA, s, pos);
  } else if (tocando && agora - s->ultimoMs >= PX_PROGRESSO_MS) {
    s->ultimoMs = agora;
    relatarLocked(PX_REL_PROGRESSO, s, pos);
  }
  if (pos > 0) s->ultPos = pos;
  pthread_mutex_unlock(&trava);
}

void plex_reproducao_fim(const char *url, double pos, double dur) {
  Sessao *s;
  (void)dur;
  if (!url) return;
  pthread_mutex_lock(&trava);
  s = sessaoDaUrlLocked(url);
  if (s) {
    if (s->iniciado) relatarLocked(PX_REL_FIM, s, pos);
    apagarSegredo(s->s.url, sizeof s->s.url);
    s->ativo = 0;
  }
  pthread_mutex_unlock(&trava);
}

// -------------------------------------------------------------- sources
int plex_fontes_pedir(const char *alvo) {
  char tag[JFID_TAG + 1], item[JFID_ITEM + 1];
  int ok = 0;
  garantir();
  if (!jfid_partes_p(JFID_PREFIXO_PLEX, alvo, tag, item)) return 0;
  pthread_mutex_lock(&trava);
  conferirPerfilLocked();
  free(fontesLista); fontesLista = NULL; nFontes = 0;
  copiar(fontesAlvo, sizeof fontesAlvo, alvo);
  if (estado != PX_EST_CONECTADO || strncasecmp(conta.servidorId, tag, JFID_TAG)) {
    fontesEstado = PX_FONTES_FALHOU;
  } else {
    fontesEstado = PX_FONTES_PENDENTE;
    ok = enfileirarLocked(T_FONTES, alvo);
    if (!ok) fontesEstado = PX_FONTES_FALHOU;
  }
  pthread_mutex_unlock(&trava);
  return ok;
}

int plex_fontes_colher(const char *alvo, Stream **lista, int *n) {
  int e;
  if (lista) *lista = NULL;
  if (n) *n = 0;
  pthread_mutex_lock(&trava);
  conferirPerfilLocked();
  if (!alvo || strcmp(alvo, fontesAlvo)) { pthread_mutex_unlock(&trava); return PX_FONTES_FALHOU; }
  e = fontesEstado;
  if (e == PX_FONTES_PRONTO) {
    if (lista) { *lista = fontesLista; fontesLista = NULL; }
    if (n) *n = nFontes;
    nFontes = 0;
    fontesEstado = PX_FONTES_NADA;
  } else if (e == PX_FONTES_FALHOU) fontesEstado = PX_FONTES_NADA;
  pthread_mutex_unlock(&trava);
  return e;
}

// Under trava: the index row of a catalogue title, -1 none (srvidx.h rules).
static int idxAcharLocked(const char *id, const char *tipo, const char *titulo, int ano, int *temp, int *ep) {
  char imdb[16];
  long tmdb;
  int k, serie;
  if (estado != PX_EST_CONECTADO || !idxTag[0] || strncasecmp(idxTag, conta.servidorId, JFID_TAG)) return -1;
  if (!srvidx_id_titulo(id, imdb, &tmdb, temp, ep)) return -1;
  serie = tipo && (!strcmp(tipo, "series") || !strcmp(tipo, "tv"));
  k = srvidx_achar(&idx, imdb, tmdb, 0, serie ? 's' : 'm');
  if (k < 0 && titulo && *titulo) k = srvidx_achar_titulo(&idx, srvidx_titulo_hash(titulo), ano, serie ? 's' : 'm');
  return k >= 0 ? k : -1;
}

int plex_tem(const char *id, const char *tipo, SrvAchado *info) {
  int k;
  garantir();
  pthread_mutex_lock(&trava);
  conferirPerfilLocked();
  k = idxAcharLocked(id, tipo, NULL, 0, NULL, NULL);
  if (k < 0) {
    char tag[JFID_TAG + 1], item[JFID_ITEM + 1];
    if (jfid_partes_p(JFID_PREFIXO_PLEX, id, tag, item) && !strncasecmp(tag, conta.servidorId, JFID_TAG))
      for (int i = 0; i < idx.n; i++)
        if (!strcmp(idx.v[i].item, item)) { k = i; break; }
  }
  if (k >= 0 && info) {
    memset(info, 0, sizeof *info);
    copiar(info->servidor, sizeof info->servidor, conta.servidorNome[0] ? conta.servidorNome : "Plex");
    copiar(info->tipoSrv, sizeof info->tipoSrv, "Plex");
    info->altura = idx.v[k].altura;
    info->hdr = idx.v[k].hdr;
    info->visto = idx.v[k].visto;
    info->local = srvidx_host_local(conta.base);
  }
  pthread_mutex_unlock(&trava);
  return k >= 0;
}

static int epsRecentesLocked(const char *serie) {
  int i;
  for (i = 0; i < nEpsBuscados; i++)
    if (!strcmp(epsBuscados[i].serie, serie)) return agoraMs() - epsBuscados[i].ms < PX_EPS_VALIDADE_MS;
  return 0;
}
static void epsMarcarLocked(const char *serie) {
  int i, alvo = -1;
  for (i = 0; i < nEpsBuscados; i++) if (!strcmp(epsBuscados[i].serie, serie)) alvo = i;
  if (alvo < 0) {
    if (nEpsBuscados < PX_EPS_BUSCADOS) alvo = nEpsBuscados++;
    else { memmove(epsBuscados, epsBuscados + 1, sizeof epsBuscados[0] * (PX_EPS_BUSCADOS - 1)); alvo = PX_EPS_BUSCADOS - 1; }
  }
  copiar(epsBuscados[alvo].serie, sizeof epsBuscados[alvo].serie, serie);
  epsBuscados[alvo].ms = agoraMs();
}

// Per-episode user data (issue #617). Offline when the index already has the
// episodes; otherwise one /library/metadata/<rk>/allLeaves request feeds the
// index and the answer. Returns episodes filled, 0 none, -1 failed.
int plex_episodios(const char *id, SrvEp *out, int max) {
  char rk[SRVIDX_ITEM], tag[JFID_TAG + 1];
  PxConta c;
  RedeJob *j = NULL;
  SrvIdx eps;
  unsigned g = 0;
  unsigned long long snapSeq = 0;
  int k, n = 0, buscar = 0, temSerie = 0;
  if (!id || !out || max <= 0) return 0;
  garantir();
  pthread_mutex_lock(&trava);
  conferirPerfilLocked();
  k = grupo ? idxAcharLocked(id, "series", NULL, 0, NULL, NULL) : -1;
  if (k >= 0) {
    copiar(rk, sizeof rk, idx.v[k].item);
    temSerie = 1;
    buscar = !epsRecentesLocked(rk);        // #617: expiry refreshes, not only an empty cache
    c = conta; g = geracao; snapSeq = vistoSeq;
    copiar(tag, sizeof tag, idxTag);
    if (buscar) j = rede_job_criar(grupo);
  }
  pthread_mutex_unlock(&trava);
  if (!temSerie) return 0;
  if (buscar) {
    char *txt = NULL;
    int perfil = -1, e;
    if (!j) { apagarSegredo(&c, sizeof c); return 0; }
    srvidx_iniciar(&eps);
    e = px_indice_episodios(&c, j, rk, &eps);
    pthread_mutex_lock(&trava);
    if (g == geracao && rede_job_estado(j) == REDE_OK && !strcmp(tag, idxTag) && e >= 0) {
      unsigned long long agoraImp = agoraMs();
      for (int qi = 0; qi < eps.n; qi++) {
        SrvIdxItem *ep = &eps.v[qi];
        unsigned char pendV = 0;
        if (srvvisto_pendencia(vistoPend, nVistoPend, ep->item, id, ep->temporada, ep->episodio, &pendV) ||
            vistoLocalRecenteLocked(ep->item, snapSeq, &pendV)) {
          ep->visto = pendV;
          epDesmDefinirLocked(rk, ep->temporada, ep->episodio, !pendV);
        } else {
          int ke = srvidx_achar_ep(&idx, rk, ep->temporada, ep->episodio);
          if (ke >= 0 && idx.v[ke].visto && !ep->visto)
            epDesmDefinirLocked(rk, ep->temporada, ep->episodio, 1);
          else if (ep->visto) {
            epDesmDefinirLocked(rk, ep->temporada, ep->episodio, 0);
            ultImportRegistrarLocked(ep->item, 1, agoraImp);
          }
        }
      }
      srvidx_juntar(&idx, &eps); indiceVersao++;
      epsMarcarLocked(rk);
      txt = srvidx_serializar(&idx, tag); perfil = perfilLido;
    }
    pthread_mutex_unlock(&trava);
    srvidx_limpar(&eps);
    if (txt && perfil >= 0) srvidx_gravar_texto(perfil, "px", txt);
    free(txt);
    rede_job_soltar(j);
    if (e < 0) { apagarSegredo(&c, sizeof c); return -1; }
  }
  apagarSegredo(&c, sizeof c);
  pthread_mutex_lock(&trava);
  for (k = 0; k < idx.n && n < max; k++) {
    const SrvIdxItem *e = &idx.v[k];
    if (e->tipo != 'e' || strcmp(e->serie, rk)) continue;
    memset(&out[n], 0, sizeof out[n]);
    out[n].temporada = e->temporada;
    out[n].episodio = e->episodio;
    out[n].visto = e->visto;
    out[n].desmarcado = (unsigned char)epDesmTemLocked(rk, e->temporada, e->episodio);
    out[n].vistoMs = e->vistoMs;
    out[n].retomadoTicks = e->retomadoTicks;
    out[n].duracaoTicks = e->duracaoTicks;
    n++;
  }
  pthread_mutex_unlock(&trava);
  return n;
}

// Optional profile-epoch linkage keeps isolated Plex fixtures usable while
// complete apps reject every old opening, including A -> B -> A.
#if defined(__APPLE__) && (defined(__GNUC__) || defined(__clang__))
#define PX_PERFIL_OPCIONAL __attribute__((weak_import))
#elif defined(__GNUC__) || defined(__clang__)
#define PX_PERFIL_OPCIONAL __attribute__((weak))
#else
#define PX_PERFIL_OPCIONAL
#endif
extern uint64_t perfis_sessao_geracao(void) PX_PERFIL_OPCIONAL;
extern int perfis_sessao_atual(uint64_t) PX_PERFIL_OPCIONAL;
extern int perfis_sessao_travar(uint64_t) PX_PERFIL_OPCIONAL;
extern void perfis_sessao_destravar(void) PX_PERFIL_OPCIONAL;
static uint64_t preparoPerfilLer(void) {
#if defined(__GNUC__) || defined(__clang__)
  return perfis_sessao_geracao ? perfis_sessao_geracao() : 0;
#else
  return perfis_sessao_geracao();
#endif
}
static int preparoPerfilAtual(uint64_t g) {
#if defined(__GNUC__) || defined(__clang__)
  return perfis_sessao_atual ? perfis_sessao_atual(g) : g == 0;
#else
  return perfis_sessao_atual(g);
#endif
}
static int preparoPerfilTravar(uint64_t g) {
#if defined(__GNUC__) || defined(__clang__)
  return perfis_sessao_travar ? perfis_sessao_travar(g) : g == 0;
#else
  return perfis_sessao_travar(g);
#endif
}
static void preparoPerfilDestravar(void) {
#if defined(__GNUC__) || defined(__clang__)
  if (perfis_sessao_destravar) perfis_sessao_destravar();
#else
  perfis_sessao_destravar();
#endif
}

struct PlexPreparo {
  PxConta conta;
  SrvIdx indice;
  int nIndice, perfil, conectado;
  unsigned geracao, indiceVersao;
  uint64_t sessaoPerfil;
  RedeJob *job;
};
// Read only: unlike foreground helpers, never changes the current profile,
// account, queues, index or list while checking a captured query.
static int preparoValeLocked(const PlexPreparo *p) {
  return p && !parar && p->perfil == perfilLido && p->perfil == perfis_ativo() &&
         preparoPerfilAtual(p->sessaoPerfil) && p->geracao == geracao &&
         p->indiceVersao == indiceVersao && p->nIndice == idx.n &&
         p->conectado == (estado == PX_EST_CONECTADO) &&
         !memcmp(&p->conta, &conta, sizeof conta) &&
         (!p->job || rede_job_estado(p->job) == REDE_OK);
}
int plex_preparo_atual(const PlexPreparo *p) {
  int ok;
  pthread_mutex_lock(&trava); ok = preparoValeLocked(p); pthread_mutex_unlock(&trava);
  return ok;
}
PlexPreparo *plex_preparo_capturar(void) {
  PlexPreparo *p = calloc(1, sizeof *p);
  if (!p) return NULL;
  garantir();
  p->sessaoPerfil = preparoPerfilLer();
  if (!preparoPerfilTravar(p->sessaoPerfil)) { free(p); return NULL; }
  pthread_mutex_lock(&trava);
  conferirPerfilLocked();
  p->conta = conta; p->perfil = perfilLido; p->geracao = geracao;
  p->indiceVersao = indiceVersao; p->conectado = estado == PX_EST_CONECTADO;
  p->nIndice = idx.n;
  if (p->nIndice > 0) {
    p->indice.v = malloc(sizeof *p->indice.v * (size_t)p->nIndice);
    if (p->indice.v) { memcpy(p->indice.v, idx.v, sizeof *p->indice.v * (size_t)p->nIndice); p->indice.n = p->indice.cap = p->nIndice; }
  }
  if (grupo) p->job = rede_job_criar(grupo);
  int ok = preparoValeLocked(p) && (!p->nIndice || p->indice.v) && (!p->conectado || p->job);
  pthread_mutex_unlock(&trava);
  preparoPerfilDestravar();
  if (!ok) { plex_preparo_liberar(p); return NULL; }
  return p;
}
void plex_preparo_liberar(PlexPreparo *p) {
  if (!p) return;
  if (p->job) { rede_job_cancelar(p->job); rede_job_soltar(p->job); }
  srvidx_limpar(&p->indice);
  apagarSegredo(p, sizeof *p); free(p);
}
static int preparoInterrompido(void *u) {
  PxPreparoCancelamento *c = u;
  return !c || (c->cancelado && c->cancelado(c->ctx)) || !plex_preparo_atual(c->preparo);
}
// Prepared sources may reserve only unused provisional slots. Existing
// playing or waiting entries are never refreshed, evicted or reported here.
static int registrarPreparoLocked(const PxPlayback *pb) {
  int livres = 0, precisos = 0;
  for (int k = 0; k < PX_SESSOES; k++) if (!sessoes[k].ativo) livres++;
  for (int i = 0; i < pb->n; i++) {
    int existe = 0;
    for (int k = 0; k < PX_SESSOES; k++)
      if (sessoes[k].ativo && sessoes[k].geracao == geracao &&
          !strcmp(sessoes[k].s.url, pb->sessao[i].url)) { existe = 1; break; }
    for (int k = 0; k < i && !existe; k++)
      if (!strcmp(pb->sessao[k].url, pb->sessao[i].url)) existe = 1;
    if (!existe) precisos++;
  }
  // Speculation never steals a foreground/other waiting session. Refuse the
  // whole preparation before inserting anything if any URL would be untracked.
  if (precisos > livres) return 0;
  for (int i = 0; i < pb->n; i++) {
    int livre = -1, existe = 0;
    for (int k = 0; k < PX_SESSOES; k++) {
      if (!sessoes[k].ativo && livre < 0) livre = k;
      if (sessoes[k].ativo && sessoes[k].geracao == geracao &&
          !strcmp(sessoes[k].s.url, pb->sessao[i].url)) { existe = 1; break; }
    }
    if (existe || livre < 0) continue;
    Sessao *s = &sessoes[livre]; memset(s, 0, sizeof *s);
    s->ativo = 1; s->geracao = geracao; s->criadoMs = agoraMs(); s->s = pb->sessao[i];
  }
  return 1;
}
int plex_preparo_consultar(const PlexPreparo *p, const char *id, const char *tipo,
                           int (*cancelado)(void *), void *ctx, Stream **saida) {
  char imdb[16], rk[24], epRk[24]; long tmdb;
  int temp, ep, serie, i, e, n = -1;
  PxPlayback *pb = NULL; Stream *lista = NULL;
  PxPreparoCancelamento c = { p, cancelado, ctx };
  if (!saida) return -1;
  *saida = NULL;
  if (preparoInterrompido(&c)) return -1;
  // Personal-server ids remain on the foreground private route; never pass
  // them to an addon or reinterpret them as a public catalogue title.
  if (!px_id_titulo(id, imdb, &tmdb, &temp, &ep) || !p->conectado || !p->nIndice) return 0;
  serie = tipo && (!strcmp(tipo, "series") || !strcmp(tipo, "tv"));
  i = srvidx_achar(&p->indice, imdb, tmdb, 0, serie ? 's' : 'm');
  if (i < 0) return 0;
  copiar(rk, sizeof rk, p->indice.v[i].item);
  if (!p->job) return -1;
  pthread_once(&preparoUma, preparoIniciar);
  if (!preparoChaveCriada) return -1;
  PxPreparoCancelamento *anterior = pthread_getspecific(preparoChave);
  if (pthread_setspecific(preparoChave, &c) != 0) return -1;
  pb = malloc(sizeof *pb);
  e = pb ? PX_OK : PX_ERR_REDE;
  if (e == PX_OK && serie) {
    if (temp < 0 || ep <= 0) { temp = temp > 0 ? temp : 1; ep = ep > 0 ? ep : 1; }
    e = px_achar_episodio(&p->conta, p->job, rk, temp, ep, epRk, sizeof epRk);
    if (e == 1) { copiar(rk, sizeof rk, epRk); e = PX_OK; }
    else if (e == 0) { n = 0; goto fim; }
  }
  if (e == PX_OK && preparoInterrompido(&c)) e = PX_ERR_CANCELADO;
  if (e == PX_OK) e = px_fontes(&p->conta, p->job, rk, pb);
  if (e != PX_OK || preparoInterrompido(&c)) goto fim;
  if (pb->n < 0 || pb->n > PX_FONTES_MAX) goto fim;
  if (!pb->n) { n = 0; goto fim; }
  lista = malloc(sizeof *lista * (size_t)pb->n);
  if (!lista) goto fim;
  memcpy(lista, pb->fonte, sizeof *lista * (size_t)pb->n);
  // Holding the original profile opening across publication closes the
  // final generation check/register race with a UI profile switch.
  int cancelou = cancelado && cancelado(ctx);
  if (cancelou || !preparoPerfilTravar(p->sessaoPerfil)) goto fim;
  pthread_mutex_lock(&trava);
  if (preparoValeLocked(p) && registrarPreparoLocked(pb)) {
    n = pb->n; *saida = lista; lista = NULL;
  }
  pthread_mutex_unlock(&trava);
  preparoPerfilDestravar();
fim:
  if (preparoInterrompido(&c)) { free(*saida); *saida = NULL; n = -1; }
  pthread_setspecific(preparoChave, anterior);
  free(lista);
  if (pb) { apagarSegredo(pb, sizeof *pb); free(pb); }
  return n;
}

// A regular catalogue title ("tt...", "tmdb:...") the server has. Runs on the
// extra-source thread of addons.c, so it may block; every wait is a RedeJob of
// the current generation. No index hit: no request at all.
int plex_consultar(const char *id, const char *tipo, const char *titulo, int ano,
                   int (*cancelado)(void *), void *ctx, Stream **saida) {
  char rk[SRVIDX_ITEM] = "", serieRk[SRVIDX_ITEM] = "", tag[JFID_TAG + 1];
  int temp = 0, ep = 0, serie, k, e = PX_OK, buscar = 0, n = 0;
  PxConta c;
  RedeJob *j = NULL;
  unsigned g = 0;
  PxPlayback *pb = NULL;
  *saida = NULL;
  garantir();
  serie = tipo && (!strcmp(tipo, "series") || !strcmp(tipo, "tv"));
  pthread_mutex_lock(&trava);
  conferirPerfilLocked();
  k = grupo ? idxAcharLocked(id, tipo, titulo, ano, &temp, &ep) : -1;
  if (k >= 0) {
    copiar(rk, sizeof rk, idx.v[k].item);
    if (serie) {
      int ke;
      // A series without an episode in the id means "the first one", as in addons.c.
      if (temp < 0 || ep <= 0) { temp = temp > 0 ? temp : 1; ep = ep > 0 ? ep : 1; }
      copiar(serieRk, sizeof serieRk, rk);
      ke = srvidx_achar_ep(&idx, serieRk, temp, ep);
      if (ke >= 0) copiar(rk, sizeof rk, idx.v[ke].item);
      else if (epsRecentesLocked(serieRk)) rk[0] = 0;
      else buscar = 1;
    }
    if (rk[0]) { c = conta; g = geracao; j = rede_job_criar(grupo); copiar(tag, sizeof tag, idxTag); }
  }
  pthread_mutex_unlock(&trava);
  if (!j) return 0;
  if (cancelado && cancelado(ctx)) {
    apagarSegredo(&c, sizeof c);
    rede_job_soltar(j);
    return -1;
  }
  pthread_once(&preparoUma, preparoIniciar);
  PxPreparoCancelamento prep = { NULL, cancelado, ctx };
  PxPreparoCancelamento *anterior = preparoChaveCriada ? pthread_getspecific(preparoChave) : NULL;
  if (preparoChaveCriada && cancelado) pthread_setspecific(preparoChave, &prep);
  if (buscar) {
    // Episodes on demand, once per show per half hour, into the index (and disk).
    SrvIdx eps;
    char *txt = NULL;
    int perfil = -1;
    srvidx_iniciar(&eps);
    e = px_indice_episodios(&c, j, serieRk, &eps);
    rk[0] = 0;
    pthread_mutex_lock(&trava);
    if (g == geracao && rede_job_estado(j) == REDE_OK && !strcmp(tag, idxTag)) {
      if (e >= 0) {
        int ke;
        srvidx_juntar(&idx, &eps); indiceVersao++;
        epsMarcarLocked(serieRk);
        ke = srvidx_achar_ep(&idx, serieRk, temp, ep);
        if (ke >= 0) copiar(rk, sizeof rk, idx.v[ke].item);
        if (eps.n) { txt = srvidx_serializar(&idx, tag); perfil = perfilLido; }
      } else if (e == PX_ERR_AUTH) expirouLocked();
    }
    pthread_mutex_unlock(&trava);
    srvidx_limpar(&eps);
    if (txt && perfil >= 0) srvidx_gravar_texto(perfil, "px", txt);
    free(txt);
    if (e >= 0) e = PX_OK;
  }
  if (e == PX_OK && cancelado && cancelado(ctx)) e = PX_ERR_CANCELADO;
  if (e == PX_OK && rk[0]) {
    pb = malloc(sizeof *pb);
    e = pb ? px_fontes(&c, j, rk, pb) : PX_ERR_REDE;
  }
  if (preparoChaveCriada && cancelado) pthread_setspecific(preparoChave, anterior);
  pthread_mutex_lock(&trava);
  if (g != geracao || rede_job_estado(j) != REDE_OK) e = PX_ERR_CANCELADO;
  else if (e == PX_OK && pb && pb->n) registrarSessoesLocked(pb);
  pthread_mutex_unlock(&trava);
  if (e == PX_OK && pb && pb->n) {
    Stream *l = malloc(sizeof(Stream) * (size_t)pb->n);
    if (l) {
      int i;
      memcpy(l, pb->fonte, sizeof(Stream) * (size_t)pb->n);
      // The server's own name: the facade turns it into "Local · <name>".
      for (i = 0; i < pb->n; i++) copiar(l[i].provedor, sizeof l[i].provedor, c.servidorNome[0] ? c.servidorNome : "Plex");
      *saida = l;
      n = pb->n;
    } else n = -1;
  } else n = e < 0 ? -1 : 0;
  if (pb) { apagarSegredo(pb, sizeof *pb); free(pb); }
  apagarSegredo(&c, sizeof c);
  rede_job_soltar(j);
  return n;
}

// ---------------------------------------------------------- title page
static int plexFicha(CatItem *item, CatEp **saida, int maxEps, CatEpPreparar preparar, void *ctx, int (*cancelado)(void *), void *cancelCtx) {
  CatEp *eps = *saida;
  char tag[JFID_TAG + 1], id[JFID_ITEM + 1];
  PxConta c;
  RedeJob *j = NULL;
  unsigned g;
  CatItem *novo;
  int ne = 0, e;
  if (!item || !jfid_partes_p(JFID_PREFIXO_PLEX, item->imdb, tag, id)) return -1;
  garantir();
  pthread_mutex_lock(&trava);
  conferirPerfilLocked();
  g = geracao;
  if (estado == PX_EST_CONECTADO && !strncasecmp(conta.servidorId, tag, JFID_TAG) && grupo) {
    c = conta;
    j = rede_job_criar(grupo);
  }
  pthread_mutex_unlock(&trava);
  if (!j) return -1;
  novo = malloc(sizeof *novo);
  if (!novo) { rede_job_soltar(j); apagarSegredo(&c, sizeof c); return -1; }
  e = pxDetalheCancel(&c, j, id, novo, cancelado, cancelCtx);
  if (e == PX_OK && !strcmp(item->tipo, "series") && (eps || preparar) && maxEps > 0) {
    ne = px_episodios_preparar(&c, j, id, saida, maxEps, preparar, ctx, cancelado, cancelCtx, 1);
    eps = *saida;
    if (ne < 0) { e = ne; ne = 0; }
  }
  pthread_mutex_lock(&trava);
  if (g != geracao || rede_job_estado(j) != REDE_OK) e = PX_ERR_CANCELADO;
  pthread_mutex_unlock(&trava);
  rede_job_soltar(j);
  apagarSegredo(&c, sizeof c);
  if (e != PX_OK) { free(novo); return -1; }
  if (!novo->poster[0]) copiar(novo->poster, sizeof novo->poster, item->poster);
  if (!novo->backdrop[0]) copiar(novo->backdrop, sizeof novo->backdrop, item->backdrop);
  if (ne > 0) {
    int k, q;
    novo->nTemporadas = 0;
    for (k = 0; k < ne; k++) {
      int ja = 0, t = eps[k].temporada;
      for (q = 0; q < novo->nTemporadas; q++) if (novo->temporadas[q] == t) ja = 1;
      if (!ja && novo->nTemporadas < CAT_TEMP_MAX) novo->temporadas[novo->nTemporadas++] = t;
    }
  }
  novo->temporada = item->temporada;
  novo->episodio = item->episodio;
  copiar(novo->nomeEpisodio, sizeof novo->nomeEpisodio, item->nomeEpisodio);
  novo->naLista = item->naLista;
  novo->listaFontes = item->listaFontes;
  novo->naColecao = item->naColecao;
  novo->retomadoMs = item->retomadoMs;
  *item = *novo;
  free(novo);
  return ne;
}
int plex_ficha(CatItem *item, CatEp *eps, int maxEps) {
  int n;
  if (!pxEpEntrar(NULL, NULL, NULL)) return -1;
  n = plexFicha(item, &eps, maxEps, NULL, NULL, NULL, NULL);
  plex_vaga_liberar();
  return n;
}
int plex_ficha_preparar(CatItem *item, CatEp **eps, int maxEps, CatEpPreparar preparar, void *ctx, int (*cancelado)(void *), void *cancelCtx, int *vaga) {
  if (!vaga) return -1;
  *vaga = 0;
  if (!pxEpEntrar(NULL, cancelado, cancelCtx)) return -1;
  *vaga = 1;
  return plexFicha(item, eps, maxEps, preparar, ctx, cancelado, cancelCtx);
}
