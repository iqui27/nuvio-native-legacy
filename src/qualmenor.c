#include "qualmenor.h"
#if NV_QUALIDADE_ADAPTAVEL
#include "debrid.h"
#include "js.h"
#include "linguas.h"
#include "partes.h"
#include "rede.h"
#include "tbburn.h"
#include "dts/tbaudio_tpk.h"
#include <ctype.h>
#include <math.h>
#include <pthread.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

#define QM_CABECA (256u * 1024u)
#define QM_SONDA_BYTES (6u * 1024u * 1024u)
#define QM_RD_VERSOES 6

// ---- puro --------------------------------------------------------------------
static const struct { int indice, altura, kbps; } TB_ALTURAS[] = { { 5, 1080, 8000 }, { 4, 720, 4500 }, { 3, 480, 2200 } };

int qm_tb_indice(int altura, int kbps, int teto) {
  int menor = -1;
  if (teto <= 0) teto = kbps / 2;
  for (unsigned i = 0; i < sizeof TB_ALTURAS / sizeof *TB_ALTURAS; i++) {
    if (altura > 0 && TB_ALTURAS[i].altura >= altura) continue;
    if (TB_ALTURAS[i].kbps >= kbps * 0.8) continue;
    menor = TB_ALTURAS[i].indice;
    if (TB_ALTURAS[i].kbps <= teto) return menor;
  }
  return menor;
}

// Depois do host: o servidor de entrega muda, o caminho nao.
static const char *caminho(const char *u) {
  const char *p = u ? strstr(u, "://") : NULL;
  return p ? strchr(p + 3, '/') : NULL;
}
static const char *soNome(const char *a) { const char *b = a ? strrchr(a, '/') : NULL; return b ? b + 1 : a ? a : ""; }

int qm_rd_id(const char *corpo, const char *url, const char *arquivo, uint64_t bytes, char *id, unsigned n) {
  const char *c = caminho(url), *nome = soNome(arquivo);
  for (int volta = 0; volta < 2; volta++)
    for (const char *p = js_raiz_array(corpo); p && *p == '{'; p = js_prox(js_fim(p))) {
      const char *f = js_fim(p);
      char link[2048], a[1024];
      int serve = 0;
      if (!volta) {
        const char *d = js_texto(p, f, "download", link, sizeof link) ? caminho(link) : NULL;
        serve = c && d && strlen(d) > 3 && !strcmp(c, d);
      } else {
        serve = nome[0] && bytes && js_texto(p, f, "filename", a, sizeof a) && !strcmp(a, nome) &&
                (uint64_t)js_num(p, f, "filesize", 0) == bytes;
      }
      if (serve && js_texto(p, f, "id", id, n) && id[0]) {
        // So o que pode ir na rota.
        for (const char *q = id; *q; q++) if (!isalnum((unsigned char)*q)) { id[0] = 0; return 0; }
        return 1;
      }
    }
  id[0] = 0;
  return 0;
}

int qm_ts_canais(const unsigned char *b, size_t n) {
  size_t o = 0;
  while (o + 376 <= n && !(b[o] == 0x47 && b[o + 188] == 0x47)) o++;
  for (; o + 188 <= n && b[o] == 0x47; o += 188) {
    const unsigned char *t = b + o, *q;
    size_t ini = 4 + (t[3] & 0x20 ? 1u + t[4] : 0u);
    if (!(t[1] & 0x40) || !(t[3] & 0x10) || ini + 9 > 188) continue;
    q = t + ini;
    if (q[0] || q[1] || q[2] != 1 || (q[3] & 0xE0) != 0xC0) continue;   // PES de audio
    ini += 9u + q[8];
    if (ini + 4 > 188) continue;
    q = t + ini;
    if (q[0] == 0xFF && (q[1] & 0xF6) == 0xF0) {
      int c = (q[2] & 1) << 2 | q[3] >> 6;
      return c == 7 ? 8 : c;
    }
  }
  return 0;
}

// ---- estado --------------------------------------------------------------------
static pthread_mutex_t M = PTHREAD_MUTEX_INITIALIZER;
static unsigned geracao;                 // sobe em qm_cancelar
static int estado;
static QmVersao versao;
static TbaPl lista;                      // da versao pronta, com o inicio de cada trecho
static double *inicios;
static unsigned escala;                  // fMP4; 0 = TS
static double pts0;
static int relEstado, sondasN, sondaKbps, sondando;
static double relPlayer, relCorr;
static unsigned relPedido;

static void qualRegistrar(const char *f, ...) {
  va_list v; va_start(v, f);
  printf("[qualidade] "); vprintf(f, v); printf("\n"); fflush(stdout);
  va_end(v);
}

typedef struct { unsigned char *b; size_t n, max; } Acum;
static int acumular(const void *d, size_t n, void *u) {
  Acum *a = u;
  size_t k = a->n + n > a->max ? a->max - a->n : n;
  memcpy(a->b + a->n, d, k); a->n += k;
  return a->n < a->max;
}
// `faixa` = pede so o comeco. *total = tamanho inteiro pelo Content-Range.
static unsigned char *baixar(const char *url, size_t max, int faixa, size_t *n, char *final, size_t fn, double *total) {
  RedePedido p; RedeResposta r; Acum a;
  char cab[64]; const char *cabs[2] = { NULL, NULL };
  int st;
  memset(&p, 0, sizeof p); memset(&r, 0, sizeof r);
  if (!(a.b = malloc(max + 1))) return NULL;
  a.n = 0; a.max = max;
  p.url = url; p.prazo_ms = 15000; p.seguir = 1; p.rebaixar_midia = 1; p.max_bytes = REDE_CORPO_MAXIMO;
  if (faixa) { snprintf(cab, sizeof cab, "Range: bytes=0-%zu", max - 1); cabs[0] = cab; p.cabecalhos = cabs; }
  p.receber_corpo = acumular; p.corpo_usuario = &a;
  rede_pedir(&p, &r);
  st = r.status;
  if (final) snprintf(final, fn, "%s", r.final[0] ? r.final : url);
  if (total) {
    const char *q = r.cabecalhos;
    *total = 0;
    while (q && *q) {
      if (!strncasecmp(q, "Content-Range:", 14)) {
        const char *b = q + 14 + strcspn(q + 14, "/\r\n");
        *total = *b == '/' ? strtod(b + 1, NULL) : 0; break;
      }
      q = strchr(q, '\n'); if (q) q++;
    }
  }
  rede_resposta_limpar(&r);
  if (st < 200 || st >= 300 || !a.n) { free(a.b); return NULL; }
  a.b[a.n] = 0; *n = a.n;
  return a.b;
}

// O primeiro PTS do trecho k. TS ou fMP4 com o init lido.
static int ptsTrecho(const char *uri, unsigned esc, double *pts, int *canais) {
  size_t n = 0; unsigned long long t = 0;
  unsigned char *b = baixar(uri, QM_CABECA, 1, &n, NULL, 0, NULL);
  int ok = b && (esc ? tba_mp4_tfdt(b, n, &t) : tba_ts_primeiro_pts(b, n, pts));
  if (ok && esc) *pts = (double)t / esc;
  if (ok && canais) *canais = esc ? 0 : qm_ts_canais(b, n);
  free(b);
  return ok;
}

typedef struct { TbaPl pl; double *ini, dur; unsigned esc; double pts0; int kbps, altura, canais; } Lida;
static void lidaLimpar(Lida *l) { tba_pl_liberar(&l->pl); free(l->ini); memset(l, 0, sizeof *l); }

// Le a playlist ate os trechos e prova o que a troca precisa. NULL = serve.
static const char *lerVersao(const char *url, double durOrig, Lida *l) {
  char *final = malloc(4096); unsigned char *b; size_t n = 0;
  const char *erro = NULL; long banda = 0; double t = 0;
  memset(l, 0, sizeof *l);
  if (!final) return "sem memoria";
  b = baixar(url, 4u << 20, 0, &n, final, 4096, NULL);
  if (!b || !tba_pl_ler((char *)b, final, &l->pl)) erro = QUAL_LOG("a playlist nao abriu");
  free(b);
  if (!erro && l->pl.master) {
    char var[4096];
    snprintf(var, sizeof var, "%s", l->pl.variante);
    banda = l->pl.banda;
    { const char *x = strchr(l->pl.resolucao, 'x'); l->altura = x ? atoi(x + 1) : 0; }
    tba_pl_liberar(&l->pl);
    b = baixar(var, 4u << 20, 0, &n, final, 4096, NULL);
    if (!b || !tba_pl_ler((char *)b, final, &l->pl) || l->pl.master) erro = QUAL_LOG("a playlist de trechos nao abriu");
    free(b);
  }
  free(final);
  if (erro) return erro;
  // Sem o fim escrito ela ainda cresce: nao da para abrir no meio nem buscar.
  if (!l->pl.fim || l->pl.nseg < 2) return "a playlist esta incompleta";
  if (!(l->ini = malloc(sizeof *l->ini * (size_t)l->pl.nseg))) return "sem memoria";
  for (int i = 0; i < l->pl.nseg; i++) { l->ini[i] = t; t += l->pl.seg[i].dur; }
  l->dur = t;
  if (durOrig <= 0 || fabs(t - durOrig) > 3.0 + l->pl.seg[l->pl.nseg - 1].dur) return QUAL_LOG("a duracao nao confere com o arquivo");
  if (l->pl.mapa[0]) {
    b = baixar(l->pl.mapa, QM_CABECA, 1, &n, NULL, 0, NULL);
    if (!b || !tba_mp4_escala(b, n, &l->esc) || !l->esc) erro = QUAL_LOG("o relogio dos trechos nao foi lido");
    free(b);
    if (erro) return erro;
  }
  if (!ptsTrecho(l->pl.seg[0].uri, l->esc, &l->pts0, &l->canais)) return QUAL_LOG("o relogio dos trechos nao foi lido");
  if (banda > 0) l->kbps = (int)(banda / 1000);
  else {   // sem BANDWIDTH: o tamanho de um trecho do meio
    double total = 0; int k = l->pl.nseg / 2;
    free(baixar(l->pl.seg[k].uri, 1024, 1, &n, NULL, 0, &total));
    if (total > 0 && l->pl.seg[k].dur > 0) l->kbps = (int)(total * 8 / 1000 / l->pl.seg[k].dur);
  }
  return l->kbps > 0 ? NULL : QUAL_LOG("a taxa nao foi informada");
}

// "por" e "pt" sao o mesmo; sem um dos dois, o indice ja diz qual e.
static int mesmoIdioma(const char *a, const char *b) { return !a[0] || !b[0] || ling_casa(a, b) || ling_casa(b, a); }

static const char *acharTorBox(const QmPedido *p, QmVersao *v, Lida *l) {
  int item = 0, arq = 0, usenet = 0, st = 0, indice, na = 0;
  char como[24], rota[400], idioma[32] = "", px[32] = "";
  const char *d, *df, *m, *mf, *video, *erro = NULL;
  char *r;
  if ((indice = qm_tb_indice(p->altura, p->kbps, p->vazaoKbps * 10 / 13)) < 0) return QUAL_LOG("nao ha versao menor que este arquivo");
  if (!partes_achar_exato(p->url, p->hash, p->arquivo, p->bytes, &item, &arq, &usenet, como, sizeof como, NULL))
    return QUAL_LOG("o arquivo nao esta na conta TorBox");
  snprintf(rota, sizeof rota, "stream/createstream?id=%d&file_id=%d&type=%s&chosen_audio_index=%d"
           "&chosen_resolution_index=%d&scrobbling_enabled=false", item, arq, usenet ? "usenet" : "torrent", p->audio, indice);
  r = debrid_tb_api_get(rota, 30, &st);
  qualRegistrar("TorBox: createstream com resolucao %d, audio %d: HTTP %d", indice, p->audio, st);
  if (!r || st < 200 || st >= 300) erro = tbburn_eh_recusa_plano(st, r) ? QUAL_LOG("o plano TorBox nao tem streaming") : QUAL_LOG("o TorBox nao respondeu com a versao");
  if (erro) { free(r); return erro; }
  d = js_valor_raiz_em(r, NULL, "data"); df = d ? js_fim(d) : NULL;
  m = d ? js_valor_raiz_em(d, df, "metadata") : NULL; mf = m ? js_fim(m) : NULL;
  video = m ? js_valor_raiz_em(m, mf, "video") : NULL;
  if (!d || !m || !video) erro = QUAL_LOG("a resposta do TorBox veio sem os dados do arquivo");
  else {
    const char *vf = js_fim(video), *a, *ri = js_valor_raiz_em(d, df, "resolution_index"), *ai = js_valor_raiz_em(d, df, "audio_index");
    js_texto_raiz_em(video, vf, "pixel_format", px, sizeof px);
    for (a = js_array(m, mf, "audios"); a && *a == '{'; a = js_prox(js_fim(a)), na++)
      if (na == p->audio) js_texto_raiz_em(a, js_fim(a), "language", idioma, sizeof idioma);
    // 10 bits pode ser HDR, e o TorBox nao diz.
    if (!px[0] || strstr(px, "10") || strstr(px, "12")) erro = "o video pode ser HDR (10 bits ou formato nao informado)";
    else if (na != p->nAudio || p->audio >= na || !mesmoIdioma(idioma, p->idioma)) erro = QUAL_LOG("as faixas de audio nao conferem");
    else if (!ri || atoi(ri) != indice || !isdigit((unsigned char)*ri)) erro = QUAL_LOG("o TorBox nao confirmou a resolucao");
    else if (!ai || !isdigit((unsigned char)*ai) || atoi(ai) != p->audio) erro = QUAL_LOG("o TorBox nao confirmou a faixa de audio");
    else if (!tbburn_achar_m3u8(r, v->url, sizeof v->url)) erro = QUAL_LOG("a resposta do TorBox veio sem HLS");
  }
  free(r);
  if (!erro) erro = lerVersao(v->url, p->dur, l);
  for (unsigned i = 0; !l->altura && i < sizeof TB_ALTURAS / sizeof *TB_ALTURAS; i++)
    if (TB_ALTURAS[i].indice == indice) l->altura = TB_ALTURAS[i].altura;
  return erro;
}

static const char *acharRealDebrid(const QmPedido *p, QmVersao *v, Lida *melhor) {
  char id[64], rota[120], cor[48] = "", *r;
  const char *d, *df, *x, *xf, *k, *erro = QUAL_LOG("o Real-Debrid nao tem versao HLS deste arquivo");
  int st = 0, n = 0, tentou = 0, teto = p->vazaoKbps > 0 ? p->vazaoKbps * 10 / 13 : p->kbps / 2;
  memset(melhor, 0, sizeof *melhor);
  r = debrid_rd_api_get("downloads?limit=100", &st);
  if (!r || st != 200 || !qm_rd_id(r, p->url, p->arquivo, p->bytes, id, sizeof id)) {
    free(r); return QUAL_LOG("o arquivo nao esta no historico do Real-Debrid");
  }
  free(r);
  snprintf(rota, sizeof rota, "streaming/mediaInfos/%s", id);
  r = debrid_rd_api_get(rota, &st);
  if (!r || st != 200) { free(r); return QUAL_LOG("o Real-Debrid nao informou as faixas do arquivo"); }
  d = js_valor_raiz_em(r, NULL, "details"); df = d ? js_fim(d) : NULL;
  x = d ? js_valor_raiz_em(d, df, "audio") : NULL; xf = x ? js_fim(x) : NULL;
  // As faixas sao objetos nomeados ("por1", "und1"): um "stream" para cada.
  for (k = x; k && (k = strstr(k, "\"stream\"")) && k < xf; k++) n++;
  if ((x = d ? js_valor_raiz_em(d, df, "video") : NULL)) js_texto(x, js_fim(x), "colorspace", cor, sizeof cor);
  free(r);
  // A API nao deixa escolher a faixa por pedido, so na conta inteira.
  if (n != 1 || p->nAudio != 1) return QUAL_LOG("mais de uma faixa de audio: o Real-Debrid nao diz qual vai");
  if (!cor[0] || strstr(cor, "2020") || strstr(cor, "10") || strstr(cor, "12")) return "o video pode ser HDR";
  snprintf(rota, sizeof rota, "streaming/transcode/%s", id);
  r = debrid_rd_api_get(rota, &st);
  qualRegistrar("Real-Debrid: transcode: HTTP %d", st);
  if (!r || st != 200) { free(r); return QUAL_LOG("o Real-Debrid nao respondeu com a versao"); }
  x = js_valor_raiz_em(r, NULL, "apple"); xf = x ? js_fim(x) : NULL;
  // Os nomes das qualidades nao estao na documentacao: cada link e lido e a
  // taxa dele decide.
  for (k = x && *x == '{' ? x + 1 : NULL; k && k < xf && tentou < QM_RD_VERSOES; ) {
    char link[4096]; Lida l; const char *e;
    while (k < xf && *k != ':') { if (*k == '"') { k++; while (k < xf && *k != '"') k++; } k++; }
    if (k >= xf) break;
    k++; while (k < xf && isspace((unsigned char)*k)) k++;
    if (*k != '"' || !js_cadeia(k, link, sizeof link)) break;
    k++; while (k < xf && *k != '"') { if (*k == '\\') k++; k++; }
    k++;
    if (strncmp(link, "http", 4)) continue;
    tentou++;
    if ((e = lerVersao(link, p->dur, &l))) { erro = e; lidaLimpar(&l); continue; }
    // A maior que cabe; se nenhuma cabe, a menor.
    if (l.kbps < p->kbps * 0.8 &&
        (!melhor->kbps || (melhor->kbps > teto ? l.kbps < melhor->kbps : l.kbps <= teto && l.kbps > melhor->kbps))) {
      lidaLimpar(melhor); *melhor = l;
      snprintf(v->url, sizeof v->url, "%s", link);
    } else lidaLimpar(&l);
  }
  free(r);
  return melhor->kbps ? NULL : erro;
}

typedef struct { QmPedido p; unsigned g; } Trabalho;
static void *procurar(void *u) {
  Trabalho *t = u; Lida l; QmVersao *v = calloc(1, sizeof *v);
  const char *erro;
  memset(&l, 0, sizeof l);
  erro = !v ? "sem memoria" : t->p.servico == DEBRID_TB ? acharTorBox(&t->p, v, &l) :
         t->p.servico == DEBRID_RD ? acharRealDebrid(&t->p, v, &l) : QUAL_LOG("este provedor nao tem versao menor");
  if (!erro && l.kbps >= t->p.kbps * 0.8) erro = QUAL_LOG("a versao do provedor nao e bem menor");
  // Trocar 5.1 por estereo fica no registro; nao saber o que chega, recusa.
  if (!erro && t->p.canais != 1 && t->p.canais != 2 && !l.canais) erro = QUAL_LOG("nao deu para saber quantos canais de audio chegam");
  pthread_mutex_lock(&M);
  if (t->g == geracao) {
    estado = erro ? QM_RECUSADA : QM_PRONTA;
    if (!erro) {
      v->kbps = l.kbps; v->altura = l.altura; v->dur = l.dur; v->canais = l.canais;
      versao = *v;
      tba_pl_liberar(&lista); free(inicios);
      lista = l.pl; inicios = l.ini; escala = l.esc; pts0 = l.pts0;
      memset(&l, 0, sizeof l);
    }
    if (erro) qualRegistrar("sem versao menor: %s", erro);
    else qualRegistrar("versao menor pronta: %d kbps, %dp (original %d kbps, %dp)", v->kbps, v->altura, t->p.kbps, t->p.altura);
  }
  pthread_mutex_unlock(&M);
  lidaLimpar(&l); free(v); free(t);
  rede_fio_fechar();
  return NULL;
}
static int lancar(void *(*f)(void *), void *u) {
  pthread_t t;
  if (pthread_create(&t, NULL, f, u)) { free(u); return 0; }
  pthread_detach(t);
  return 1;
}

int qm_pedir(const QmPedido *p) {
  Trabalho *t;
  pthread_mutex_lock(&M);
  if (estado == QM_PROCURANDO || !(t = malloc(sizeof *t))) { pthread_mutex_unlock(&M); return 0; }
  t->p = *p; t->g = geracao; estado = QM_PROCURANDO;
  pthread_mutex_unlock(&M);
  if (lancar(procurar, t)) return 1;
  pthread_mutex_lock(&M); estado = QM_RECUSADA; pthread_mutex_unlock(&M);
  return 0;
}
int qm_estado(QmVersao *v) {
  int e;
  pthread_mutex_lock(&M);
  e = estado; if (v && e == QM_PRONTA) *v = versao;
  pthread_mutex_unlock(&M);
  return e;
}
void qm_cancelar(void) {
  pthread_mutex_lock(&M);
  geracao++; relPedido++; estado = QM_NADA; relEstado = 0;
  memset(&versao, 0, sizeof versao);
  tba_pl_liberar(&lista); free(inicios); inicios = NULL;
  pthread_mutex_unlock(&M);
}

// ---- relogio -------------------------------------------------------------------
static int trechoDe(double t) {
  int k = 0;
  while (k + 1 < lista.nseg && inicios[k + 1] <= t) k++;
  return k;
}
typedef struct { unsigned pedido; double alvo; } PedRelogio;
static void *acertarRelogio(void *u) {
  PedRelogio *r = u;
  double player = r->alvo, corr = 0, pts;
  int ok = 0, k = -1;
  // O trecho sai do tempo do player, que depende do trecho: duas voltas bastam.
  for (int volta = 0; volta < 3 && !ok; volta++) {
    char *uri = NULL; unsigned esc; double ini, base; int novo;
    pthread_mutex_lock(&M);
    if (r->pedido != relPedido || !lista.nseg) { pthread_mutex_unlock(&M); break; }
    novo = trechoDe(player);
    if (novo == k) { ok = 1; pthread_mutex_unlock(&M); break; }
    k = novo; uri = strdup(lista.seg[k].uri); esc = escala; ini = inicios[k]; base = pts0;
    pthread_mutex_unlock(&M);
    if (!uri || !ptsTrecho(uri, esc, &pts, NULL)) { free(uri); break; }
    free(uri);
    if (pts < base) pts += 95443.7176889;   // o PTS do TS da a volta em 2^33/90000 s
    corr = pts - base - ini;
    player = r->alvo - corr;
    // Na beira de dois trechos fica no lido, cuja correcao e conhecida.
    if (volta == 1) { if (player < ini) player = ini; ok = 1; }
  }
  if (fabs(corr) > 30) ok = 0;
  pthread_mutex_lock(&M);
  if (r->pedido == relPedido) {
    relEstado = ok ? 1 : -1; relPlayer = player < 0 ? 0 : player; relCorr = corr;
    qualRegistrar(ok ? "relogio: trecho %d, correcao %+.0f ms" : "relogio: trecho %d nao foi lido (%+.0f ms)", k, corr * 1000);
  }
  pthread_mutex_unlock(&M);
  free(r);
  rede_fio_fechar();
  return NULL;
}
int qm_relogio(double alvo) {
  PedRelogio *r = malloc(sizeof *r);
  if (!r) return 0;
  pthread_mutex_lock(&M);
  if (estado != QM_PRONTA) { pthread_mutex_unlock(&M); free(r); return 0; }
  r->pedido = ++relPedido; r->alvo = alvo; relEstado = 0;
  pthread_mutex_unlock(&M);
  return lancar(acertarRelogio, r);
}
int qm_relogio_pronto(double *player, double *corr) {
  int e;
  pthread_mutex_lock(&M);
  e = relEstado; if (e == 1) { *player = relPlayer; *corr = relCorr; }
  pthread_mutex_unlock(&M);
  return e;
}

// ---- sonda do original -----------------------------------------------------------
typedef struct { char url[8192], cab[4096]; unsigned long long de; } PedSonda;
static int descartar(const void *d, size_t n, void *u) { (void)d; *(size_t *)u += n; return *(size_t *)u < QM_SONDA_BYTES; }
static void *medir(void *u) {
  PedSonda *s = u; RedePedido p; RedeResposta r;
  const char *cabs[18]; char faixa[80], *l, *resto = NULL; int n = 0, kbps = -1; size_t lidos = 0;
  memset(&p, 0, sizeof p); memset(&r, 0, sizeof r);
  for (l = strtok_r(s->cab, "\r\n", &resto); l && n < 16; l = strtok_r(NULL, "\r\n", &resto)) cabs[n++] = l;
  snprintf(faixa, sizeof faixa, "Range: bytes=%llu-%llu", s->de, s->de + QM_SONDA_BYTES - 1);
  cabs[n++] = faixa; cabs[n] = NULL;
  p.url = s->url; p.cabecalhos = cabs; p.prazo_ms = 15000; p.seguir = 1; p.rebaixar_midia = 1; p.max_bytes = REDE_CORPO_MAXIMO;
  p.receber_corpo = descartar; p.corpo_usuario = &lidos;
  rede_pedir(&p, &r);
  // Menos que 1 MB nao mede nada; no prazo, vale o que chegou nele.
  if (r.status == 206 && lidos >= 1u << 20 && r.ms > 0) kbps = (int)(lidos * 8.0 / r.ms);
  qualRegistrar("sonda do original: HTTP %d, %zu KB em %u ms, %d kbps", r.status, lidos / 1024, r.ms, kbps);
  rede_resposta_limpar(&r);
  pthread_mutex_lock(&M); sondaKbps = kbps; sondasN++; sondando = 0; pthread_mutex_unlock(&M);
  memset(s, 0, sizeof *s); free(s);
  rede_fio_fechar();
  return NULL;
}
int qm_sondar(const char *url, const char *cab, uint64_t bytes, double ponto) {
  PedSonda *s;
  int ocupada;
  pthread_mutex_lock(&M); ocupada = sondando; sondando = 1; pthread_mutex_unlock(&M);
  if (ocupada) return 0;
  if ((s = calloc(1, sizeof *s))) {
    snprintf(s->url, sizeof s->url, "%s", url); snprintf(s->cab, sizeof s->cab, "%s", cab ? cab : "");
    if (bytes > 2 * (uint64_t)QM_SONDA_BYTES && ponto > 0 && ponto < 0.95) s->de = (unsigned long long)(bytes * ponto);
    if (lancar(medir, s)) return 1;
  }
  pthread_mutex_lock(&M); sondando = 0; sondaKbps = -1; sondasN++; pthread_mutex_unlock(&M);
  return 0;
}
int qm_sondas(int *kbps) {
  int n;
  pthread_mutex_lock(&M); n = sondasN; *kbps = sondaKbps; pthread_mutex_unlock(&M);
  return n;
}
#endif
