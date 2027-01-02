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
#define QM_RD_OPCOES 32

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

int qm_servico_do_link(const char *final) {
  static const struct { const char *dominio; int servico; } D[] = {
    { "real-debrid.com", DEBRID_RD }, { "rdeb.io", DEBRID_RD },
    { "tb-cdn.st", DEBRID_TB }, { "tb-cdn.io", DEBRID_TB }, { "torbox.app", DEBRID_TB } };
  const char *p = final ? strstr(final, "://") : NULL;
  size_t n, d;
  if (!p) return -1;
  p += 3; n = strcspn(p, "/:?#");
  for (unsigned i = 0; i < sizeof D / sizeof *D; i++) {
    d = strlen(D[i].dominio);
    if (n >= d && !strncasecmp(p + n - d, D[i].dominio, d) && (n == d || p[n - d - 1] == '.')) return D[i].servico;
  }
  return -1;
}

int qm_rd_opcao(const char *link, int *altura, int *kbps) {
  const char *nome = link ? strrchr(link, '/') : NULL;
  int a = 0, m = 0, fim = 0;
  if (!nome || sscanf(nome, "/%5dp_%3dmbps.m3u8%n", &a, &m, &fim) != 2 || !fim || a <= 0 || m <= 0) return 0;
  *altura = a; *kbps = m * 1000;
  return 1;
}

// "por" e "pt" sao o mesmo; sem um dos dois, o indice ja diz qual e.
static int mesmoIdioma(const char *a, const char *b) { return !a[0] || !b[0] || ling_casa(a, b) || ling_casa(b, a); }

// Anda pelos membros de um objeto: `*k` no comeco ou depois do membro anterior.
// A chave so com letras e numeros; outra coisa nao pode ir no caminho.
static const char *membro(const char **k, const char *f, char *chave, unsigned n) {
  const char *p = *k; unsigned i = 0;
  while (p < f && *p != '"') p++;
  if (p >= f) return NULL;
  for (p++; p < f && *p != '"'; p++) {
    if (!isalnum((unsigned char)*p) || i + 1 >= n) return NULL;
    chave[i++] = *p;
  }
  chave[i] = 0;
  while (p < f && *p != '{') p++;
  if (p >= f || !i) return NULL;
  *k = js_fim(p);
  return p;
}

int qm_rd_faixa(const char *audio, int indice, int nAudio, const char *idioma, char *nome, unsigned n) {
  struct { int trilha; char nome[24], idioma[16]; } v[32], x;
  const char *f = audio ? js_fim(audio) : NULL, *k, *o; int q = 0, a;
  if (!audio || *audio != '{' || indice < 0 || indice >= nAudio) return 0;
  for (k = audio + 1; (o = membro(&k, f, x.nome, sizeof x.nome)); ) {
    char tr[24] = "";
    if (q == 32) return 0;
    x.idioma[0] = 0;
    js_texto(o, js_fim(o), "lang_iso", x.idioma, sizeof x.idioma);
    if (!strcmp(x.idioma, "und")) x.idioma[0] = 0;
    if (!js_texto(o, js_fim(o), "stream", tr, sizeof tr) || sscanf(tr, "0:%d", &x.trilha) != 1) return 0;
    for (a = q++; a > 0 && v[a - 1].trilha > x.trilha; a--) v[a] = v[a - 1];
    v[a] = x;
  }
  if (q != nAudio || !mesmoIdioma(v[indice].idioma, idioma)) return 0;
  return (unsigned)snprintf(nome, n, "%s", v[indice].nome) < n;
}

int qm_rd_por_faixa(char *link, unsigned tam, const char *audio, const char *nome) {
  size_t fim = strcspn(link, "?#"), ini, i; int barras = 0, achou = 0;
  const char *k = audio + 1, *f = js_fim(audio); char chave[24];
  char *novo;
  for (i = fim; i > 0 && barras < 3; ) if (link[--i] == '/') { barras++; fim = i; }
  for (ini = fim; ini > 0 && link[ini - 1] != '/'; ) ini--;
  if (barras < 3 || !ini) return 0;
  while (!achou && membro(&k, f, chave, sizeof chave)) achou = strlen(chave) == fim - ini && !strncmp(link + ini, chave, fim - ini);
  if (!achou || strlen(link) - (fim - ini) + strlen(nome) >= tam || !(novo = malloc(tam))) return 0;
  snprintf(novo, tam, "%.*s%s%s", (int)ini, link, nome, link + fim);
  memcpy(link, novo, strlen(novo) + 1);
  free(novo);
  return 1;
}

int qm_ponto(double alvo, double dur) {
  if (dur > 0 && alvo > dur - 10) alvo = dur - 10;
  return alvo < 1 ? 0 : (int)alvo;   // 0: a conversao no comeco e o arquivo inteiro
}
int qm_endereco(const QmVersao *v, double corr, char *url, unsigned n) {
  if (!v->deslocavel) return (unsigned)snprintf(url, n, "%s", v->url) < n;
  return (unsigned)snprintf(url, n, "%s%ct=%d", v->url, strchr(v->url, '?') ? '&' : '?', (int)lround(corr)) < n;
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

// A playlist de trechos de `url`, passando pela master quando ha uma.
static const char *lerLista(const char *url, TbaPl *pl, long *banda, int *altura) {
  char *final = malloc(4096); unsigned char *b; size_t n = 0;
  const char *erro = NULL;
  if (!final) return "sem memoria";
  b = baixar(url, 4u << 20, 0, &n, final, 4096, NULL);
  if (!b || !tba_pl_ler((char *)b, final, pl)) erro = QUAL_LOG("a playlist nao abriu");
  free(b);
  if (!erro && pl->master) {
    char var[4096]; const char *x = strchr(pl->resolucao, 'x');
    snprintf(var, sizeof var, "%s", pl->variante);
    *banda = pl->banda; *altura = x ? atoi(x + 1) : 0;
    tba_pl_liberar(pl);
    b = baixar(var, 4u << 20, 0, &n, final, 4096, NULL);
    if (!b || !tba_pl_ler((char *)b, final, pl) || pl->master) erro = QUAL_LOG("a playlist de trechos nao abriu");
    free(b);
  }
  free(final);
  return erro;
}

// Le a playlist ate os trechos e prova o que a troca precisa. NULL = serve.
static const char *lerVersao(const char *url, double durOrig, Lida *l) {
  unsigned char *b; size_t n = 0; long banda = 0; double t = 0;
  const char *erro;
  memset(l, 0, sizeof *l);
  if ((erro = lerLista(url, &l->pl, &banda, &l->altura))) return erro;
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

static const char *acharRealDebrid(const QmPedido *p, QmVersao *v, Lida *l) {
  char id[64], rota[120], cor[48] = "", faixa[24], *r, *audio = NULL;
  const char *d, *df, *x, *xf, *k;
  int st = 0, lidas = 0, teto = p->vazaoKbps > 0 ? p->vazaoKbps * 10 / 13 : p->kbps / 2;
  double dur;
  memset(l, 0, sizeof *l);
  r = debrid_rd_api_get("downloads?limit=100", &st);
  if (!r || st != 200) { free(r); return QUAL_LOG("o historico do Real-Debrid nao respondeu"); }
  if (!qm_rd_id(r, p->url, p->arquivo, p->bytes, id, sizeof id)) {
    // Link de add-on: so depois do redirecionamento ele e o do Real-Debrid.
    char *final = calloc(1, sizeof p->url);
    int achou = final && rede_url_final(p->url, 10, final, sizeof p->url) && qm_rd_id(r, final, "", 0, id, sizeof id);
    free(final);
    if (!achou) { free(r); return QUAL_LOG("o arquivo nao esta no historico do Real-Debrid"); }
  }
  free(r);
  snprintf(rota, sizeof rota, "streaming/mediaInfos/%s", id);
  r = debrid_rd_api_get(rota, &st);
  if (!r || st != 200) { free(r); return QUAL_LOG("o Real-Debrid nao informou as faixas do arquivo"); }
  dur = js_num(r, NULL, "duration", 0);
  d = js_valor_raiz_em(r, NULL, "details"); df = d ? js_fim(d) : NULL;
  if ((x = d ? js_valor_raiz_em(d, df, "video") : NULL)) js_texto(x, js_fim(x), "colorspace", cor, sizeof cor);
  // As faixas sao objetos nomeados ("por1", "und1"), e o nome vai no endereco.
  if ((x = d ? js_valor_raiz_em(d, df, "audio") : NULL) && qm_rd_faixa(x, p->audio, p->nAudio, p->idioma, faixa, sizeof faixa)) {
    size_t n = (size_t)(js_fim(x) - x);
    if ((audio = malloc(n + 1))) { memcpy(audio, x, n); audio[n] = 0; }
  }
  free(r);
  if (!audio) return QUAL_LOG("as faixas de audio nao conferem");
  if (!cor[0] || strstr(cor, "2020") || strstr(cor, "10") || strstr(cor, "12")) { free(audio); return "o video pode ser HDR"; }
  if (p->dur <= 0 || fabs(dur - p->dur) > 8) { free(audio); return QUAL_LOG("a duracao nao confere com o arquivo"); }
  snprintf(rota, sizeof rota, "streaming/transcode/%s", id);
  r = debrid_rd_api_get(rota, &st);
  qualRegistrar("Real-Debrid: transcode: HTTP %d", st);
  if (!r || st != 200) { free(r); free(audio); return QUAL_LOG("o Real-Debrid nao respondeu com a versao"); }
  x = js_valor_raiz_em(r, NULL, "apple"); xf = x ? js_fim(x) : NULL;
  // O nome diz a altura e a taxa. Nenhum trecho e lido aqui: cada leitura do
  // primeiro refaz a conversao (uns 6 s), e o player vai pedir o dele.
  for (k = x && *x == '{' ? x + 1 : NULL; k && k < xf && lidas < QM_RD_OPCOES; ) {
    char link[4096]; int a = 0, m = 0;
    while (k < xf && *k != ':') { if (*k == '"') { k++; while (k < xf && *k != '"') k++; } k++; }
    if (k >= xf) break;
    k++; while (k < xf && isspace((unsigned char)*k)) k++;
    if (*k != '"' || !js_cadeia(k, link, sizeof link)) break;
    k++; while (k < xf && *k != '"') { if (*k == '\\') k++; k++; }
    k++; lidas++;
    if (strncmp(link, "http", 4) || !qm_rd_opcao(link, &a, &m)) continue;
    m = m * 3 / 2;   // a taxa real passa da nominal: 4 deu ate 6,3 e 2 ate 4,0 Mbps
    if (m >= p->kbps * 0.8 || (p->altura > 0 && a > p->altura)) continue;
    // A maior que cabe (na mesma taxa, a mais alta); se nenhuma cabe, a menor.
    if (!l->kbps || (m == l->kbps ? a > l->altura : l->kbps > teto ? m < l->kbps : m <= teto && m > l->kbps)) {
      l->kbps = m; l->altura = a;
      snprintf(v->url, sizeof v->url, "%s", link);
    }
  }
  free(r);
  st = l->kbps && (p->nAudio == 1 || qm_rd_por_faixa(v->url, sizeof v->url, audio, faixa));
  free(audio);
  if (!l->kbps) return QUAL_LOG("o Real-Debrid nao tem versao bem menor deste arquivo");
  if (!st) return QUAL_LOG("a faixa de audio nao pode ser escolhida no Real-Debrid");
  l->canais = 2;   // a conversao dele sai sempre em AAC estereo
  l->dur = dur; v->deslocavel = 1;
  return NULL;
}

// A segunda pergunta (QmPedido.manter), sob M.
static int outra;            // 0 nada, 1 procurando, 2 chegou
static unsigned outraG;      // sobe a cada pergunta e quando a resposta deixa de interessar
static QmVersao outraV;
static Lida outraL;
static void usarVersao(const QmVersao *v, Lida *l) {
  versao = *v;
  tba_pl_liberar(&lista); free(inicios);
  lista = l->pl; inicios = l->ini; escala = l->esc; pts0 = l->pts0;
  memset(l, 0, sizeof *l);
}
static void largarOutra(void) { outraG++; outra = 0; lidaLimpar(&outraL); }

typedef struct { QmPedido p; unsigned g, o; } Trabalho;
static void *procurar(void *u) {
  Trabalho *t = u; Lida l; QmVersao *v = calloc(1, sizeof *v);
  const char *erro; int resolveu = 1;
  memset(&l, 0, sizeof l);
  if (v && t->p.servico < 0) {
    char *final = calloc(1, sizeof t->p.url);
    // So chega aqui sem o destino quem travou antes de qm_destino responder.
    resolveu = final && (rede_url_final(t->p.url, 10, final, sizeof t->p.url) || rede_url_final(t->p.url, 10, final, sizeof t->p.url));
    if (resolveu && (t->p.servico = qm_servico_do_link(final)) >= 0) snprintf(t->p.url, sizeof t->p.url, "%s", final);
    free(final);
  }
  erro = !v ? "sem memoria" : !resolveu ? QUAL_LOG("o link nao disse a tempo de que provedor e") : t->p.servico == DEBRID_TB ? acharTorBox(&t->p, v, &l) :
         t->p.servico == DEBRID_RD ? acharRealDebrid(&t->p, v, &l) : QUAL_LOG("este provedor nao tem versao menor");
  if (!erro && l.kbps >= t->p.kbps * 0.8) erro = QUAL_LOG("a versao do provedor nao e bem menor");
  // Trocar 5.1 por estereo fica no registro; nao saber o que chega, recusa.
  if (!erro && t->p.canais != 1 && t->p.canais != 2 && !l.canais) erro = QUAL_LOG("nao deu para saber quantos canais de audio chegam");
  pthread_mutex_lock(&M);
  if (t->g == geracao && (!t->p.manter || t->o == outraG)) {
    if (!erro) { v->kbps = l.kbps; v->altura = l.altura; v->dur = l.dur; v->canais = l.canais; }
    if (!t->p.manter) {
      estado = erro ? QM_RECUSADA : QM_PRONTA;
      if (!erro) usarVersao(v, &l);
    } else if (erro) outra = 0;
    else { outra = 2; outraV = *v; outraL = l; memset(&l, 0, sizeof l); }
    if (erro) qualRegistrar(t->p.manter ? "fica a versao menor de antes: %s" : "sem versao menor: %s", erro);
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

typedef struct { char url[8192], final[8192]; unsigned g; } Destino;
static int destEstado, destServico, destCurso;   // sob M
static char destUrl[8192];
static void *seguir(void *u) {
  Destino *d = u;
  int ok = rede_url_final(d->url, 15, d->final, sizeof d->final);
  pthread_mutex_lock(&M);
  destCurso = 0;
  if (d->g == geracao) {
    destEstado = ok ? 1 : -1;
    if (ok) { destServico = qm_servico_do_link(d->final); snprintf(destUrl, sizeof destUrl, "%s", d->final); }
  }
  pthread_mutex_unlock(&M);
  memset(d, 0, sizeof *d); free(d);
  rede_fio_fechar();
  return NULL;
}
int qm_destino(const char *url) {
  Destino *d = calloc(1, sizeof *d);
  if (!d) return 0;
  snprintf(d->url, sizeof d->url, "%s", url);
  pthread_mutex_lock(&M);
  if (destCurso) { pthread_mutex_unlock(&M); free(d); return 0; }
  destCurso = 1; destEstado = 0; d->g = geracao;
  pthread_mutex_unlock(&M);
  if (lancar(seguir, d)) return 1;
  pthread_mutex_lock(&M); destCurso = 0; destEstado = -1; pthread_mutex_unlock(&M);
  return 0;
}
int qm_destino_pronto(char *final, unsigned n, int *serv) {
  int e;
  pthread_mutex_lock(&M);
  e = destEstado;
  if (e == 1) { snprintf(final, n, "%s", destUrl); *serv = destServico; }
  pthread_mutex_unlock(&M);
  return e;
}

int qm_pedir(const QmPedido *p) {
  Trabalho *t;
  pthread_mutex_lock(&M);
  if (estado == QM_PROCURANDO || (p->manter && (estado != QM_PRONTA || outra == 1)) ||
      !(t = malloc(sizeof *t))) { pthread_mutex_unlock(&M); return 0; }
  t->p = *p; t->g = geracao;
  if (p->manter) { largarOutra(); outra = 1; } else estado = QM_PROCURANDO;
  t->o = outraG;
  pthread_mutex_unlock(&M);
  if (lancar(procurar, t)) return 1;
  pthread_mutex_lock(&M); if (p->manter) outra = 0; else estado = QM_RECUSADA; pthread_mutex_unlock(&M);
  return 0;
}
int qm_outra_procurando(void) {
  int e;
  pthread_mutex_lock(&M); e = outra == 1; pthread_mutex_unlock(&M);
  return e;
}
void qm_outra_usar(int usar) {
  pthread_mutex_lock(&M);
  if (!usar) largarOutra();
  else if (outra == 2) {
    usarVersao(&outraV, &outraL); outra = 0;
    relPedido++; relEstado = 0;   // um relogio em voo seria o da versao de antes
  }
  pthread_mutex_unlock(&M);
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
  geracao++; relPedido++; estado = QM_NADA; relEstado = 0; destEstado = 0; destUrl[0] = 0;
  memset(&versao, 0, sizeof versao); largarOutra();
  tba_pl_liberar(&lista); free(inicios); inicios = NULL;
  pthread_mutex_unlock(&M);
}

// ---- relogio -------------------------------------------------------------------
static int trechoDe(double t) {
  int k = 0;
  while (k + 1 < lista.nseg && inicios[k + 1] <= t) k++;
  return k;
}
typedef struct { unsigned pedido; double alvo; QmVersao v; } PedRelogio;
// A conversao recomeca em T e o relogio do player, do zero: a correcao e T. Se
// o servidor ignorasse o ?t=, a playlist viria inteira e a troca erraria a cena.
static int acertarDeslocada(const PedRelogio *r, double *player, double *corr) {
  int t = qm_ponto(r->alvo, r->v.dur), altura, ok = 0;
  long banda; double soma = 0; TbaPl pl;
  char *url = malloc(sizeof r->v.url + 16);
  memset(&pl, 0, sizeof pl);
  if (!t) ok = 1;   // t=0 vale com ou sem ?t= atendido: a playlist inteira e a mesma
  else if (url && qm_endereco(&r->v, t, url, sizeof r->v.url + 16) && !lerLista(url, &pl, &banda, &altura) && pl.fim) {
    for (int i = 0; i < pl.nseg; i++) soma += pl.seg[i].dur;
    ok = fabs(soma - (r->v.dur - t)) < 8 && fabs(soma - (r->v.dur - t)) < fabs(soma - r->v.dur);
  }
  tba_pl_liberar(&pl); free(url);
  *corr = t; *player = r->alvo - t;
  return ok;
}
static void *acertarRelogio(void *u) {
  PedRelogio *r = u;
  double player = r->alvo, corr = 0, pts;
  int ok = 0, k = -1;
  if (r->v.deslocavel) ok = acertarDeslocada(r, &player, &corr);
  // O trecho sai do tempo do player, que depende do trecho: duas voltas bastam.
  else for (int volta = 0; volta < 3 && !ok; volta++) {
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
  if (!r->v.deslocavel && fabs(corr) > 30) ok = 0;
  pthread_mutex_lock(&M);
  if (r->pedido == relPedido) {
    relEstado = ok ? 1 : -1; relPlayer = player < 0 ? 0 : player; relCorr = corr;
    if (r->v.deslocavel) qualRegistrar(ok ? "relogio: a conversao comeca em %.0f s" : "relogio: o provedor nao comecou em %.0f s", corr);
    else qualRegistrar(ok ? "relogio: trecho %d, correcao %+.0f ms" : "relogio: trecho %d nao foi lido (%+.0f ms)", k, corr * 1000);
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
  r->pedido = ++relPedido; r->alvo = alvo; r->v = versao; relEstado = 0;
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
