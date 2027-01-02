// MODO SO INDICE por pedido (legref_pedir_indice). Arquivos MKV/MP4 montados
// na memoria (sem ffmpeg nem mkvmerge) e um rede_pedir falso: o leitor e o de
// verdade (lerHttp/lerHttpFluxo), e o teste conta pedidos e bytes.
//   bash tests/legref_opcao.sh     SANITIZE=1 / SANITIZE=thread
#include "legref.h"
#include "rede.h"
#include <assert.h>
#include <math.h>
#include <pthread.h>
#include <stdatomic.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

void ialegtrad_alimentar(const char *corpo, const char *idiomaFaixa, double duracaoSeg) {
  (void)corpo; (void)idiomaFaixa; (void)duracaoSeg;
}
char *rede_baixar_bin(const char *url, int segundos, long *n) { (void)url; (void)segundos; (void)n; return NULL; }
const char *i18n(const char *s) { return s; }

// --- buffer ------------------------------------------------------------------
typedef struct { unsigned char *p; long n, cap; } Buf;
static void por(Buf *b, const void *d, long n) {
  if (b->n + n > b->cap) { b->cap = (b->n + n) * 2 + 64; b->p = realloc(b->p, (size_t)b->cap); assert(b->p); }
  if (d) memcpy(b->p + b->n, d, (size_t)n); else memset(b->p + b->n, 0, (size_t)n);
  b->n += n;
}
static void be(Buf *b, unsigned long long v, int k) {
  while (k--) { unsigned char c = (unsigned char)(v >> (8 * k)); por(b, &c, 1); }
}
// --- EBML: tamanho sempre em 4 bytes (cabecalho do Cluster = 8) -------------
static void elem(Buf *o, unsigned long id, const void *d, long n) {
  be(o, id, id > 0xFFFFFF ? 4 : id > 0xFFFF ? 3 : id > 0xFF ? 2 : 1);
  be(o, 0x10000000ul | (unsigned long)n, 4);
  por(o, d, n);
}
static void num(Buf *o, unsigned long id, unsigned long long v) {
  Buf b = { 0 }; be(&b, v, 4); elem(o, id, b.p, b.n); free(b.p);
}
static void str(Buf *o, unsigned long id, const char *s) { elem(o, id, s, (long)strlen(s)); }

#define FALAS 40
#define RECHEIO (16L * 1024L)   // video entre as falas: um Range por bloco
#define F_SEMCUES    1          // SeekHead sem Cues
#define F_SEMPONTOS  2          // Cues so de video
#define F_SEMREL     4          // sem CueRelativePosition
typedef struct { unsigned char *p; long n, clIni, cuesT; } Arq;

static Arq mkv(int flags, long voidCues) {
  Buf trk = { 0 }, cl = { 0 }, cues = { 0 }, seg = { 0 }, out = { 0 }, seek = { 0 }, info = { 0 }, tracks = { 0 };
  long posCl[FALAS];
  num(&trk, 0xD7, 2); num(&trk, 0x83, 0x11); str(&trk, 0x86, "S_TEXT/ASS"); str(&trk, 0x22B59C, "eng");
  str(&trk, 0x63A2, "[Script Info]\nScriptType: v4.00+\n\n[Events]\n"
                    "Format: Layer, Start, End, Style, Name, MarginL, MarginR, MarginV, Effect, Text\n");   // CodecPrivate
  elem(&tracks, 0xAE, trk.p, trk.n);
  num(&info, 0x2AD7B1, 1000000);
  for (int i = 0; i < FALAS; i++) {
    Buf c = { 0 }, bg = { 0 }, bl = { 0 }, fill = { 0 }; char t[64]; long rel;
    num(&c, 0xE7, (unsigned)(i * 3000));
    por(&fill, NULL, RECHEIO); elem(&c, 0xEC, fill.p, fill.n);
    rel = c.n;
    be(&bl, 0x82, 1); be(&bl, 0, 2); be(&bl, 0, 1);
    snprintf(t, sizeof t, "%d,0,Default,,0,0,0,,line %d", i, i); por(&bl, t, (long)strlen(t));
    elem(&bg, 0xA1, bl.p, bl.n); num(&bg, 0x9B, 1500); elem(&c, 0xA0, bg.p, bg.n);
    posCl[i] = cl.n;
    elem(&cl, 0x1F43B675, c.p, c.n);
    { Buf tp = { 0 }, cp = { 0 };
      num(&tp, 0xF7, flags & F_SEMPONTOS ? 1 : 2);
      num(&tp, 0xF1, 0);                       // corrigido abaixo
      if (!(flags & F_SEMREL)) num(&tp, 0xF0, (unsigned)rel);
      num(&tp, 0xB2, 1500);
      num(&cp, 0xB3, (unsigned)(i * 3000)); elem(&cp, 0xB7, tp.p, tp.n);
      elem(&cues, 0xBB, cp.p, cp.n); free(tp.p); free(cp.p); }
    free(c.p); free(bg.p); free(bl.p); free(fill.p);
  }
  if (voidCues) { Buf v = { 0 }; por(&v, NULL, voidCues); elem(&cues, 0xEC, v.p, v.n); free(v.p); }
  // SeekHead de tamanho fixo: as posicoes entram depois.
  { long tamSeek = 0, base, k = 0;
    for (int passo = 0; passo < 2; passo++) {
      long posInfo = tamSeek, posTr, posCues;
      posTr = posInfo + 8 + info.n; base = posTr + 8 + tracks.n; posCues = base + cl.n;
      seek.n = 0;
      { Buf s = { 0 }; num(&s, 0x53AB, 0x1654AE6B); num(&s, 0x53AC, (unsigned long long)posTr); elem(&seek, 0x4DBB, s.p, s.n); free(s.p); }
      if (!(flags & F_SEMCUES)) { Buf s = { 0 }; num(&s, 0x53AB, 0x1C53BB6B); num(&s, 0x53AC, (unsigned long long)posCues); elem(&seek, 0x4DBB, s.p, s.n); free(s.p); }
      tamSeek = 8 + seek.n;
    }
    // CueClusterPosition: cada CuePoint aponta o seu Cluster.
    for (long o = 0; o + 5 < cues.n && k < FALAS; o++)
      if (cues.p[o] == 0xF1 && cues.p[o + 1] == 0x10 && !cues.p[o + 2] && !cues.p[o + 3] && cues.p[o + 4] == 4) {
        unsigned long v = (unsigned long)(base + posCl[k++]);
        for (int x = 0; x < 4; x++) cues.p[o + 5 + x] = (unsigned char)(v >> (8 * (3 - x)));
      }
    assert(k == FALAS);
  }
  elem(&seg, 0x114D9B74, seek.p, seek.n);
  elem(&seg, 0x1549A966, info.p, info.n);
  elem(&seg, 0x1654AE6B, tracks.p, tracks.n);
  long clSeg = seg.n;
  por(&seg, cl.p, cl.n);
  elem(&seg, 0x1C53BB6B, cues.p, cues.n);
  { Buf h = { 0 }; num(&h, 0x4286, 1); elem(&out, 0x1A45DFA3, h.p, h.n); free(h.p); }
  elem(&out, 0x18538067, seg.p, seg.n);
  Arq a = { out.p, out.n, out.n - seg.n + clSeg, cues.n };
  free(trk.p); free(cl.p); free(cues.p); free(seg.p); free(seek.p); free(info.p); free(tracks.p);
  return a;
}

// --- MP4 tx3g: ftyp, mdat de 200 KB, moov no fim ------------------------------
static void cx(Buf *o, const char *t, const void *d, long n) { be(o, (unsigned long)n + 8, 4); por(o, t, 4); por(o, d, n); }
static Arq mp4(long sobra) {
  Buf out = { 0 }, moov = { 0 }, trak = { 0 }, mdia = { 0 }, minf = { 0 }, stbl = { 0 }, x = { 0 };
  cx(&out, "ftyp", "isom\0\0\0\0", 8);
  por(&x, NULL, 200L * 1024L); cx(&out, "mdat", x.p, x.n);
  x.n = 0; be(&x, 0, 4); be(&x, 0, 4); be(&x, 0, 4); be(&x, 3, 4); be(&x, 0, 4); be(&x, 0, 4); cx(&trak, "tkhd", x.p, x.n);
  x.n = 0; be(&x, 0, 4); be(&x, 0, 8); be(&x, 1000, 4); be(&x, 120000, 4); be(&x, 0x15C70000ul, 4); cx(&mdia, "mdhd", x.p, x.n);
  x.n = 0; be(&x, 0, 8); por(&x, "sbtl", 4); por(&x, NULL, 12); cx(&mdia, "hdlr", x.p, x.n);
  x.n = 0; be(&x, 0, 4); be(&x, 1, 4); be(&x, 16, 4); por(&x, "tx3g", 4); por(&x, NULL, 8); cx(&stbl, "stsd", x.p, x.n);
  x.n = 0; be(&x, 0, 4); be(&x, 1, 4); be(&x, FALAS, 4); be(&x, 3000, 4); cx(&stbl, "stts", x.p, x.n);
  x.n = 0; be(&x, 0, 4); be(&x, 20, 4); be(&x, FALAS, 4); cx(&stbl, "stsz", x.p, x.n);
  cx(&minf, "stbl", stbl.p, stbl.n); cx(&mdia, "minf", minf.p, minf.n); cx(&trak, "mdia", mdia.p, mdia.n);
  cx(&moov, "trak", trak.p, trak.n);
  if (sobra) { x.n = 0; por(&x, NULL, sobra); cx(&moov, "free", x.p, x.n); }
  cx(&out, "moov", moov.p, moov.n);
  free(moov.p); free(trak.p); free(mdia.p); free(minf.p); free(stbl.p); free(x.p);
  return (Arq){ out.p, out.n, 0, 0 };
}

// --- REDE FALSA ----------------------------------------------------------------
enum { A_ASS, A_SEMCUES, A_SEMPONTOS, A_SEMREL, A_CUESGRANDE, A_MP4, A_MP4GRANDE, A_N };
static Arq arq[A_N];
static const char *const NOMES[A_N] = { "ass", "semcues", "sempontos", "semrel", "cuesgrande", "mp4", "mp4grande" };
typedef struct {
  atomic_int pedidos, fora;     // fora = Range depois da cabeca que entrou nos Clusters
  atomic_llong bytes;
} Conta;
static Conta conta[2];          // pelo host da URL: "a" e "b"
// Comportamento do servidor (vale para todos).
static atomic_int semRange, semRangeDepois;   // 200 sempre / 200 so depois do 1o pedido
static atomic_int travarEm, travado, liberar; // prende o pedido N (no corpo, se em fluxo)

unsigned rede_pedido_capacidades(void) { return REDE_CAP_JOB; }
void rede_resposta_limpar(RedeResposta *r) { free(r->corpo); free(r->cabecalhos); r->corpo = r->cabecalhos = NULL; }

static int prender(const RedePedido *p) {
  atomic_store(&travado, 1);
  while (!atomic_load(&liberar)) {
    if (p->parar && p->parar(p->parar_usuario)) { atomic_store(&travado, 0); return 1; }
    usleep(500);
  }
  atomic_store(&travado, 0);
  return 0;
}

int rede_pedir(const RedePedido *p, RedeResposta *r) {
  long long ini = 0, fim = 0, n; int i, k, sem; Conta *c; const Arq *a = NULL; const char *nome;
  memset(r, 0, sizeof *r);
  assert(sscanf(p->cabecalhos[0], "Range: bytes=%lld-%lld", &ini, &fim) == 2);
  c = &conta[strstr(p->url, "//b/") != NULL];
  nome = strrchr(p->url, '/') + 1;
  for (i = 0; i < A_N; i++) if (!strcmp(nome, NOMES[i])) a = &arq[i];
  assert(a);
  k = atomic_fetch_add(&c->pedidos, 1) + 1;
  if (ini > 0 && a->clIni && ini < a->n - a->cuesT - 16 && fim >= a->clIni) atomic_fetch_add(&c->fora, 1);
  if (atomic_load(&travarEm) == k && !p->receber_corpo && prender(p)) { r->erro = REDE_CANCELADO; return 0; }
  sem = atomic_load(&semRange) || (atomic_load(&semRangeDepois) && k > 1);
  if (sem) { ini = 0; fim = a->n - 1; }
  r->status = sem ? 200 : 206;
  if (ini >= a->n) { r->status = 416; return 0; }
  n = fim - ini + 1; if (ini + n > a->n) n = a->n - ini;
  if (p->receber_corpo) {
    long long teto = n < (long long)p->max_bytes ? n : (long long)p->max_bytes, feito = 0;
    while (feito < teto) {
      long q = teto - feito < 128 ? (long)(teto - feito) : 128;
      if (atomic_load(&travarEm) == k && feito && prender(p)) { r->erro = REDE_CANCELADO; return 0; }
      if (p->parar && p->parar(p->parar_usuario)) { r->erro = REDE_CANCELADO; return 0; }
      atomic_fetch_add(&c->bytes, q);
      if (!p->receber_corpo(a->p + ini + feito, (size_t)q, p->corpo_usuario)) { r->erro = REDE_LIMITE_CORPO; return 0; }
      feito += q;
    }
    if (n > teto) r->erro = REDE_LIMITE_CORPO;
    return 0;
  }
  if (n > (long long)p->max_bytes) {   // como o rede.c: corta no teto
    atomic_fetch_add(&c->bytes, (long long)p->max_bytes); r->erro = REDE_LIMITE_CORPO; return 0;
  }
  r->corpo = malloc((size_t)n + 1); assert(r->corpo);
  memcpy(r->corpo, a->p + ini, (size_t)n); r->n_corpo = (size_t)n;
  atomic_fetch_add(&c->bytes, n);
  return 0;
}

// --- apoio ---------------------------------------------------------------------
static int casos;
typedef uint64_t (*Pedir)(LegRef *, const char *, uint64_t, const char *, const int *, int, const LegRefOrcamento *);
static const LegRefOrcamento PLANO = { 4LL << 20, 8, 0 }, LARGO = { 12LL << 20, 6000, 0 };

static void zerar(void) {
  for (int i = 0; i < 2; i++) { atomic_store(&conta[i].pedidos, 0); atomic_store(&conta[i].fora, 0); atomic_store(&conta[i].bytes, 0); }
  atomic_store(&semRange, 0); atomic_store(&semRangeDepois, 0);
  atomic_store(&travarEm, 0); atomic_store(&travado, 0); atomic_store(&liberar, 0);
}
static uint64_t pedirEm(LegRef *r, Pedir f, const char *host, int qual, LegRefOrcamento o) {
  char url[64]; uint64_t id;
  snprintf(url, sizeof url, "https://%s/%s", host, NOMES[qual]);
  id = f(r, url, 7, "en", NULL, 0, &o); assert(id);
  return id;
}
static LegRefStatus esperar(LegRef *r, uint64_t id) {
  LegRefStatus s;
  for (int i = 0; i < 20000; i++) {
    s = legref_status(r);
    if (s.pedido == id && s.fase != LEGREF_LENDO) return s;
    usleep(500);
  }
  assert(!"timeout"); return s;
}
static void esperarPreso(void) {
  for (int i = 0; i < 20000 && !atomic_load(&travado); i++) usleep(500);
  assert(atomic_load(&travado));
}
// Um pedido inteiro: confere motivo, que so ha documento no sucesso e que os
// contadores do leitor batem com os do status.
static LegRefStatus um(LegRef *r, Pedir f, int qual, LegRefOrcamento o, LegRefMotivo esperado, LegendaDocumento **doc) {
  uint64_t id; LegRefStatus s; LegendaDocumento *d;
  id = pedirEm(r, f, "a", qual, o); s = esperar(r, id); d = legref_tomar(r, id);
  if (s.motivo != esperado) fprintf(stderr, "%s: motivo %s, esperado %s\n", NOMES[qual], legref_motivo(s.motivo), legref_motivo(esperado));
  assert(s.motivo == esperado);
  assert((d != NULL) == (esperado == LEGREF_OK));
  if (d) assert(legenda_documento_info(d)->flags & LEGENDA_DOC_COMPLETO);
  if (doc) *doc = d; else legenda_documento_liberar(d);
  return s;
}
static void conferir(LegendaDocumento *d, int soTempos) {
  int n; const LegendaCue *c = legenda_documento_dados(d, &n);
  assert(n == FALAS);
  for (int i = 0; i < n; i++) assert(fabs(c[i].inicio - i * 3.0) < .011 && fabs(c[i].fim - (i * 3.0 + 1.5)) < .011);
  assert(soTempos ? !strcmp(c[0].texto, "fala 0001") : strstr(c[0].texto, "line 0") != NULL);
  legenda_documento_liberar(d);
}

static atomic_int locais;
static LegendaDocumento *local(const char *u, uint64_t s, const int *e, int n) {
  (void)u; (void)s; (void)e; (void)n; atomic_fetch_add(&locais, 1); return NULL;
}

// --- 1, 2: a opcao, o padrao intocado e nenhum bloco ---------------------------
static void opcaoEPadrao(LegRef *r) {
  LegendaDocumento *d; LegRefStatus s;
  assert(!legref_modo_indice_ativo());
  legref_fonte_local(local);
  zerar(); s = um(r, legref_pedir_indice, A_ASS, PLANO, LEGREF_OK, &d);
  assert(s.pedidos == 3 && conta[0].pedidos == 3 && s.bytes == conta[0].bytes && s.bytes < 4LL << 20);
  assert(!conta[0].fora && !locais);
  conferir(d, 1); casos++;
  printf("ass com a opcao: %d pedidos, %lld bytes\n", s.pedidos, s.bytes);
  zerar(); s = um(r, legref_pedir, A_ASS, LARGO, LEGREF_OK, &d);
  assert(s.pedidos > FALAS && conta[0].fora >= FALAS && locais == 1);
  conferir(d, 0); casos++;
  printf("ass sem a opcao: %d pedidos, %lld bytes\n", s.pedidos, s.bytes);
  // O padrao no orcamento planejado continua lendo blocos e estoura.
  zerar(); s = um(r, legref_pedir, A_ASS, PLANO, LEGREF_ORCAMENTO, NULL); assert(s.pedidos == 8); casos++;
  // Sem indice: nunca cai para os blocos.
  zerar(); s = um(r, legref_pedir_indice, A_SEMCUES, PLANO, LEGREF_SEM_INDICE, NULL);
  assert(s.pedidos == 1 && !conta[0].fora); casos++;
  zerar(); s = um(r, legref_pedir_indice, A_SEMPONTOS, PLANO, LEGREF_SEM_INDICE, NULL);
  assert(s.pedidos == 3 && !conta[0].fora); casos++;
  // Sem CueRelativePosition o modo de sempre nao serve; o indice serve.
  zerar(); um(r, legref_pedir_indice, A_SEMREL, PLANO, LEGREF_OK, &d); conferir(d, 1);
  zerar(); um(r, legref_pedir, A_SEMREL, PLANO, LEGREF_SEM_INDICE, NULL); casos++;
  // MP4: so o moov, nos dois pedidos e no mesmo orcamento.
  zerar(); s = um(r, legref_pedir_indice, A_MP4, PLANO, LEGREF_OK, &d);
  assert(s.pedidos == 3 && s.bytes == conta[0].bytes && s.bytes < 70 * 1024);
  { int n; legenda_documento_dados(d, &n); assert(n == FALAS); legenda_documento_liberar(d); } casos++;
  legref_fonte_local(NULL); atomic_store(&locais, 0);
}

// O modo e copiado no pedido: virar a chave no meio nao muda o trabalho.
static void modoCopiado(LegRef *r) {
  LegendaDocumento *d; LegRefStatus s; uint64_t id;
  zerar(); atomic_store(&travarEm, 1);
  id = pedirEm(r, legref_pedir, "a", A_ASS, LARGO); esperarPreso();
  legref_modo_indice(1); atomic_store(&liberar, 1);
  s = esperar(r, id); assert(s.motivo == LEGREF_OK && s.pedidos > FALAS);
  d = legref_tomar(r, id); conferir(d, 0); casos++;
  // Chave ligada (padrao do .tpk): legref_pedir usa o indice, como antes.
  zerar(); atomic_store(&travarEm, 1);
  id = pedirEm(r, legref_pedir, "a", A_ASS, PLANO); esperarPreso();
  legref_modo_indice(0); atomic_store(&liberar, 1);
  s = esperar(r, id); assert(s.motivo == LEGREF_OK && s.pedidos == 3);
  d = legref_tomar(r, id); conferir(d, 1); casos++;
}

// --- 3: o orcamento e teto -----------------------------------------------------
static void teto(LegRef *r) {
  LegRefStatus s;
  long long justo = 64LL * 1024 + 16 + arq[A_ASS].cuesT;
  zerar(); um(r, legref_pedir_indice, A_ASS, (LegRefOrcamento){ justo, 3, 0 }, LEGREF_OK, NULL);
  zerar(); s = um(r, legref_pedir_indice, A_ASS, (LegRefOrcamento){ justo - 1, 8, 0 }, LEGREF_ORCAMENTO, NULL);
  assert(s.pedidos == 2 && s.bytes <= justo - 1 && conta[0].bytes <= justo - 1); casos++;
  zerar(); s = um(r, legref_pedir_indice, A_ASS, (LegRefOrcamento){ 4LL << 20, 2, 0 }, LEGREF_ORCAMENTO, NULL);
  assert(s.pedidos == 2 && conta[0].pedidos == 2); casos++;
  // Cues de 5 MB: o indice em fluxo nem e pedido.
  zerar(); s = um(r, legref_pedir_indice, A_CUESGRANDE, PLANO, LEGREF_ORCAMENTO, NULL);
  assert(s.pedidos == 2 && conta[0].bytes <= 64 * 1024 + 16); casos++;
  // MP4: pedidos, bytes e um moov maior que o orcamento.
  zerar(); s = um(r, legref_pedir_indice, A_MP4, (LegRefOrcamento){ 4LL << 20, 2, 0 }, LEGREF_ORCAMENTO, NULL);
  assert(s.pedidos == 2 && conta[0].pedidos == 2); casos++;
  zerar(); s = um(r, legref_pedir_indice, A_MP4, (LegRefOrcamento){ 64 * 1024 + 20, 8, 0 }, LEGREF_ORCAMENTO, NULL);
  assert(conta[0].bytes <= 64 * 1024 + 20); casos++;
  zerar(); s = um(r, legref_pedir_indice, A_MP4GRANDE, PLANO, LEGREF_ORCAMENTO, NULL);
  assert(s.pedidos == 2 && conta[0].bytes <= 64 * 1024 + 16); casos++;
}

// --- 4: pausar, cancelar, trocar e destruir durante o indice --------------------
static void controle(void) {
  LegendaDocumento *d; LegRefStatus s; uint64_t id, id2;
  // Preso no cabecalho do Cues (2) e no meio do corpo em fluxo (3).
  for (int k = 2; k <= 3; k++) {
    LegRef *r = legref_criar(NULL, NULL);
    zerar(); atomic_store(&travarEm, k);
    id = pedirEm(r, legref_pedir_indice, "a", A_ASS, PLANO); esperarPreso();
    legref_cancelar(r);
    for (int i = 0; i < 20000 && legref_em_rede(); i++) usleep(500);
    assert(!legref_em_rede());
    s = legref_status(r); assert(s.fase == LEGREF_CANCELADO && !legref_tomar(r, id)); casos++;
    zerar(); atomic_store(&travarEm, k);
    id = pedirEm(r, legref_pedir_indice, "a", A_ASS, PLANO); esperarPreso();
    atomic_store(&travarEm, 0);
    id2 = pedirEm(r, legref_pedir_indice, "b", A_ASS, PLANO);
    s = esperar(r, id2); assert(s.motivo == LEGREF_OK && !legref_tomar(r, id));
    d = legref_tomar(r, id2); conferir(d, 1); casos++;
    zerar(); atomic_store(&travarEm, k);
    pedirEm(r, legref_pedir_indice, "a", A_ASS, PLANO); esperarPreso();
    legref_destruir(r); assert(!legref_em_rede()); casos++;
  }
  // Pausado: nenhum pedido novo; retoma, cancela ou destroi.
  { LegRef *r = legref_criar(NULL, NULL);
    zerar(); atomic_store(&travarEm, 2);
    id = pedirEm(r, legref_pedir_indice, "a", A_ASS, PLANO); esperarPreso();
    legref_pausar(r, 1); atomic_store(&liberar, 1); usleep(100000);
    assert(conta[0].pedidos == 2 && legref_status(r).fase == LEGREF_LENDO);
    legref_pausar(r, 0); s = esperar(r, id); assert(s.motivo == LEGREF_OK && s.pedidos == 3);
    d = legref_tomar(r, id); conferir(d, 1); casos++;
    zerar(); legref_pausar(r, 1);
    id = pedirEm(r, legref_pedir_indice, "a", A_ASS, PLANO); usleep(20000);
    assert(!conta[0].pedidos);
    legref_cancelar(r);
    for (int i = 0; i < 20000 && legref_em_rede(); i++) usleep(500);
    assert(!legref_em_rede() && legref_status(r).fase == LEGREF_CANCELADO); casos++;
    pedirEm(r, legref_pedir_indice, "a", A_ASS, PLANO); usleep(20000);
    legref_destruir(r); assert(!legref_em_rede() && !conta[0].pedidos); casos++; }
}

// --- 5: duas instancias, uma em cada modo ---------------------------------------
static void duas(void) {
  LegRef *x = legref_criar(NULL, NULL), *y = legref_criar(NULL, NULL);
  for (int volta = 0; volta < 10; volta++) {
    LegendaDocumento *d; LegRefStatus sx, sy; uint64_t a, b;
    zerar();
    a = pedirEm(x, legref_pedir_indice, "a", A_ASS, PLANO);
    b = pedirEm(y, legref_pedir, "b", A_ASS, LARGO);
    sx = esperar(x, a); sy = esperar(y, b);
    assert(sx.motivo == LEGREF_OK && sy.motivo == LEGREF_OK);
    assert(sx.pedidos == 3 && conta[0].pedidos == 3 && !conta[0].fora);
    assert(sy.pedidos > FALAS && conta[1].pedidos == sy.pedidos);
    d = legref_tomar(x, a); conferir(d, 1); d = legref_tomar(y, b); conferir(d, 0);
  }
  casos++;
  legref_destruir(x); legref_destruir(y);
}

// --- 6: servidor sem Range -------------------------------------------------------
static void semRangeNada(LegRef *r) {
  LegRefStatus s;
  for (int q = 0; q < 2; q++) {
    int qual = q ? A_MP4 : A_ASS;
    zerar(); atomic_store(&semRange, 1);
    s = um(r, legref_pedir_indice, qual, PLANO, LEGREF_SEM_RANGE, NULL);
    assert(s.pedidos == 1 && conta[0].pedidos == 1 && conta[0].bytes <= 64 * 1024 && conta[0].bytes < arq[qual].n); casos++;
    zerar(); atomic_store(&semRangeDepois, 1);   // deixa de respeitar no meio
    s = um(r, legref_pedir_indice, qual, PLANO, LEGREF_SEM_RANGE, NULL);
    assert(s.pedidos == 2 && conta[0].bytes <= 64 * 1024 + 16 && conta[0].bytes < arq[qual].n); casos++;
  }
}

int main(void) {
  alarm(120);   // fio preso = falha, nao trava a bancada
  arq[A_ASS] = mkv(0, 0); arq[A_SEMCUES] = mkv(F_SEMCUES, 0); arq[A_SEMPONTOS] = mkv(F_SEMPONTOS, 0);
  arq[A_SEMREL] = mkv(F_SEMREL, 0); arq[A_CUESGRANDE] = mkv(0, 5L << 20);
  arq[A_MP4] = mp4(0); arq[A_MP4GRANDE] = mp4(5L << 20);
  LegRef *r = legref_criar(NULL, NULL); assert(r);
  opcaoEPadrao(r);
  modoCopiado(r);
  teto(r);
  semRangeNada(r);
  legref_destruir(r);
  controle();
  duas();
  for (int i = 0; i < A_N; i++) free(arq[i].p);
  printf("legref_opcao: %d casos ok\n", casos);
  return 0;
}
