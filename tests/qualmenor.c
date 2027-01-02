// A versao menor do provedor (src/qualmenor.c) e a ligacao com o player
// (src/qualadapt.c), com a politica real, contra tests/qualmenor_servidor.py.
// So 127.0.0.1; nenhuma conta, nenhum aparelho.
#include "badges.h"
#include "debrid.h"
#include "partes.h"
#include "playmotivo.h"
#include "qualadapt.h"
#include "qualmenor.h"
#include "qualpolitica.h"
#include "rede.h"
#include "tbabrir.h"
#include <arpa/inet.h>
#include <assert.h>
#include <math.h>
#include <pthread.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

static int porta, itemConta, servico = DEBRID_TB;
static char base[64];

// ---- um cliente HTTP minimo no lugar de rede.c --------------------------------
int rede_pedir(const RedePedido *p, RedeResposta *r) {
  char *b = malloc(9u << 20), *corpo, linha[9000]; size_t n = 0; ssize_t k;
  struct sockaddr_in a = { .sin_family = AF_INET, .sin_port = htons((uint16_t)porta), .sin_addr.s_addr = htonl(INADDR_LOOPBACK) };
  int s = socket(AF_INET, SOCK_STREAM, 0), m;
  memset(r, 0, sizeof *r); r->ms = 1;
  assert(!strncmp(p->url, base, strlen(base)));
  if (connect(s, (struct sockaddr *)&a, sizeof a)) { close(s); free(b); return 0; }
  m = snprintf(linha, sizeof linha, "GET %s HTTP/1.0\r\n", p->url + strlen(base));
  for (int i = 0; p->cabecalhos && p->cabecalhos[i]; i++) m += snprintf(linha + m, sizeof linha - (size_t)m, "%s\r\n", p->cabecalhos[i]);
  m += snprintf(linha + m, sizeof linha - (size_t)m, "\r\n");
  assert(write(s, linha, (size_t)m) == m);
  while ((k = read(s, b + n, (9u << 20) - 1 - n)) > 0) n += (size_t)k;
  close(s); b[n] = 0;
  r->status = atoi(b + 9);
  corpo = strstr(b, "\r\n\r\n"); assert(corpo); *corpo = 0; corpo += 4;
  r->cabecalhos = strdup(b); n -= (size_t)(corpo - b);
  if (strstr(p->url, "lenta")) r->ms = 6000; else r->ms = 600;
  if (r->status / 100 == 2 && p->receber_corpo) p->receber_corpo(corpo, n, p->corpo_usuario);
  else { r->corpo = malloc(n + 1); memcpy(r->corpo, corpo, n); r->corpo[n] = 0; r->n_corpo = n; }
  free(b);
  return 1;
}
void rede_resposta_limpar(RedeResposta *r) { free(r->corpo); free(r->cabecalhos); r->corpo = r->cabecalhos = NULL; }
// Os fios de qualmenor.c no ar (qualmenor.sh troca o nome da chamada). O segundo
// de mentira espera por eles: com a maquina cheia, ele passava na frente da rede.
#undef pthread_create
int pthread_create(pthread_t *, const pthread_attr_t *, void *(*)(void *), void *);
int nv_teste_fio(pthread_t *t, const pthread_attr_t *a, void *(*f)(void *), void *u);
static _Atomic int fios, rdPara;   // rdPara: a pergunta ao Real-Debrid fica no ar
int nv_teste_fio(pthread_t *t, const pthread_attr_t *a, void *(*f)(void *), void *u) {
  int e; fios++; if ((e = pthread_create(t, a, f, u))) fios--; return e;
}
void rede_fio_fechar(void) { fios--; }
static void assentar(void) { if (rdPara) usleep(20000); else { for (int i = 0; i < 20000 && fios; i++) usleep(1000); assert(!fios); } }
static char *api(const char *prefixo, const char *rota, int *st) {
  char u[1500]; const char *cab[] = { "Authorization: Bearer teste", NULL };
  RedePedido p = { .url = u, .cabecalhos = cab }; RedeResposta r; char *c;
  snprintf(u, sizeof u, "%s%s%s", base, prefixo, rota);
  rede_pedir(&p, &r); *st = r.status; c = r.corpo; r.corpo = NULL; rede_resposta_limpar(&r);
  if (!c) c = strdup("");
  return c;
}
char *debrid_tb_api_get(const char *rota, int prazo, int *st) { (void)prazo; return api("/tb/", rota, st); }
static int rdFora; static _Atomic int rdPedidos;
char *debrid_rd_api_get(const char *rota, int *st) { if (!strncmp(rota, "downloads", 9)) rdPedidos++;
  while (rdPara) usleep(1000);
  if (rdFora) { *st = 503; return NULL; }
  RedePedido p; char u[600]; const char *cab[] = { "Authorization: Bearer teste", NULL }; RedeResposta r; char *c;
  memset(&p, 0, sizeof p); snprintf(u, sizeof u, "%s/rd/%s", base, rota); p.url = u; p.cabecalhos = cab;
  rede_pedir(&p, &r); *st = r.status; c = r.corpo; r.corpo = NULL; rede_resposta_limpar(&r); return c;
}
// Link de add-on: so o destino final diz o servico e o arquivo.
static int urlFinalFalha, urlFinalPedidos;
int rede_url_final(const char *url, int seg, char *dst, unsigned n) {
  const char *q = strstr(url, "addon.example/"); (void)seg;
  urlFinalPedidos++;
  if (urlFinalFalha > 0) { urlFinalFalha--; return 0; }
  if (strstr(url, "debrid.it/")) return snprintf(dst, n, "%s", url) < (int)n;   // responde, mas nao converte
  if (!q) return 0;
  return snprintf(dst, n, "https://x9.download.real-debrid.com/d/%sID/%s.mkv", q + 14, q + 14) < (int)n;
}
static int contaRd; int debrid_tb_disponivel(void) { return 0; }
int debrid_conta_disponivel(int s) { return s == DEBRID_RD && contaRd; }
int debrid_eh_sem_plano(int st, const char *corpo) { (void)corpo; return st == 402; }
int partes_achar_exato(const char *url, const char *hash, const char *arquivo, uint64_t bytes, int *item, int *arq,
                       int *usenet, char *como, unsigned n, char *hashItem) {
  (void)url; (void)hash; (void)arquivo; (void)bytes; (void)hashItem;
  *item = itemConta; *arq = 7; *usenet = 0; snprintf(como, n, "hash");
  return itemConta > 0;
}
int tbabrir_servico(const Stream *s) { (void)s; return servico; }
int stream_kbps(const Stream *s) { (void)s; return 20000; }
uint64_t badges_bit(const char *id) { return !strcmp(id, "v-hdr10") ? 1 : 0; }

static QmPedido pedido(void) {
  QmPedido p; memset(&p, 0, sizeof p);
  p.servico = DEBRID_TB; p.altura = 1080; p.kbps = 20000; p.vazaoKbps = 12000; p.dur = 600; p.audio = 1; p.nAudio = 2; p.canais = 6;
  snprintf(p.idioma, sizeof p.idioma, "pt"); p.bytes = 1500000000;
  return p;
}
static int perguntar(QmPedido p, int item, QmVersao *v) {
  int e; itemConta = item; qm_cancelar(); assert(qm_pedir(&p));
  while ((e = qm_estado(v)) == QM_PROCURANDO) usleep(1000);
  return e;
}
static int rd(const char *qual, int nAudio, QmVersao *v) {
  QmPedido p = pedido(); p.servico = DEBRID_RD; p.nAudio = nAudio; p.audio = 0; p.idioma[0] = 0;
  snprintf(p.url, sizeof p.url, "https://outro.download.example/d/%sID/%s.mkv", qual, qual);
  return perguntar(p, 0, v);
}
static void puroRd(void) {
  const char *a = "{\"por1\":{\"stream\":\"0:2\",\"lang_iso\":\"por\"},\"eng1\":{\"stream\":\"0:1\",\"lang_iso\":\"eng\"}}";
  char n[24], u[200]; int h = 0, k = 0; QmVersao v = { .url = "https://h/t/X/a.m3u8", .deslocavel = 1 };
  assert(qm_rd_faixa(a, 0, 2, "en", n, sizeof n) && !strcmp(n, "eng1"));
  assert(qm_rd_faixa(a, 1, 2, "pt", n, sizeof n) && !strcmp(n, "por1"));
  assert(!qm_rd_faixa(a, 1, 2, "en", n, sizeof n) && !qm_rd_faixa(a, 0, 1, "", n, sizeof n) && !qm_rd_faixa(a, 2, 2, "", n, sizeof n));
  assert(!qm_rd_faixa("[]", 0, 1, "", n, sizeof n) && !qm_rd_faixa("{\"a/b\":{\"stream\":\"0:1\"}}", 0, 1, "", n, sizeof n));
  assert(!qm_rd_faixa("{\"a1\":{\"stream\":null}}", 0, 1, "", n, sizeof n));
  strcpy(u, "https://h/t/ID/eng1/none/aac/1080p_4mbps.m3u8?x=/y");
  assert(qm_rd_por_faixa(u, sizeof u, a, "por1") && !strcmp(u, "https://h/t/ID/por1/none/aac/1080p_4mbps.m3u8?x=/y"));
  strcpy(u, "https://h/t/ID/zzz9/none/aac/1080p_4mbps.m3u8"); assert(!qm_rd_por_faixa(u, sizeof u, a, "por1"));
  strcpy(u, "a/b.m3u8"); assert(!qm_rd_por_faixa(u, sizeof u, a, "por1"));
  assert(qm_rd_opcao("https://h/x/1080p_4mbps.m3u8", &h, &k) && h == 1080 && k == 4000);
  assert(!qm_rd_opcao("https://h/x/full.m3u8", &h, &k) && !qm_rd_opcao("https://h/x/1080p_4mbps.mpd", &h, &k));
  assert(qm_servico_do_link("https://x1.download.Real-Debrid.com/d/a") == DEBRID_RD && qm_servico_do_link("https://a.tb-cdn.st/x") == DEBRID_TB);
  assert(qm_servico_do_link("https://naoreal-debrid.com/d") == -1 && qm_servico_do_link("https://h.com/real-debrid.com") == -1 && qm_servico_do_link("") == -1);
  assert(qm_ponto(0, 600) == 0 && qm_ponto(0.9, 600) == 0 && qm_ponto(300.9, 600) == 300 && qm_ponto(599, 600) == 590 && qm_ponto(5, 0) == 5 && qm_ponto(-3, 600) == 0);
  assert(qm_endereco(&v, 300, u, sizeof u) && !strcmp(u, "https://h/t/X/a.m3u8?t=300"));
  strcat(v.url, "?k=1"); assert(qm_endereco(&v, 300, u, sizeof u) && !strcmp(u, "https://h/t/X/a.m3u8?k=1&t=300"));
  assert(!qm_endereco(&v, 300, u, 10)); v.deslocavel = 0; assert(qm_endereco(&v, 1.5, u, sizeof u) && !strcmp(u, v.url));
}
static void puro(void) {
  char id[64];
  const char *c = "[{\"id\":\"A1\",\"filename\":\"a.mkv\",\"filesize\":10,\"download\":\"https:\\/\\/h\\/d\\/A1\\/a.mkv\"},"
                  "{\"id\":\"../x\",\"filename\":\"b.mkv\",\"filesize\":20,\"download\":\"https://h/d/B/b.mkv\"}]";
  assert(qm_tb_indice(2160, 60000, 20000) == 5); assert(qm_tb_indice(1080, 20000, 9000) == 4);
  assert(qm_tb_indice(1080, 20000, 0) == 4); assert(qm_tb_indice(720, 6000, 1000) == 3);
  assert(qm_tb_indice(480, 2000, 0) == -1); assert(qm_tb_indice(1080, 4000, 3000) == 3);
  assert(qm_rd_id(c, "https://z/d/A1/a.mkv", "", 0, id, sizeof id) && !strcmp(id, "A1"));
  assert(qm_rd_id(c, "https://z/play/xyz", "pasta/a.mkv", 10, id, sizeof id) && !strcmp(id, "A1"));
  assert(!qm_rd_id(c, "https://z/play/xyz", "a.mkv", 11, id, sizeof id));
  assert(!qm_rd_id(c, "https://z/d/B/b.mkv", "", 0, id, sizeof id));
  assert(!qm_rd_id("{\"error\":\"x\"}", "https://z/d/A1/a.mkv", "", 0, id, sizeof id));
}
static void transporte(void) {
  QmVersao v; QmPedido p = pedido(); double player, corr; int k, e, antes;
  assert(perguntar(p, 1, &v) == QM_PRONTA && v.kbps == 4500 && v.altura == 720 && v.canais == 2);
  for (int i = 2; i <= 14; i++) {
    e = perguntar(p, i, &v);
    if (i == 7) assert(e == QM_PRONTA && v.kbps == 4479);   // sem BANDWIDTH: pelo tamanho do trecho
    else assert(e == QM_RECUSADA);
  }
  assert(perguntar(p, 0, &v) == QM_RECUSADA);   // fora da conta: nunca adiciona
  p.canais = 2; assert(perguntar(p, 14, &v) == QM_PRONTA); p.canais = 6;   // estereo nao tem o que perder
  p.dur = 700; assert(perguntar(p, 1, &v) == QM_RECUSADA); p.dur = 600;
  assert(rd("UM", 1, &v) == QM_PRONTA && v.kbps == 6000 && v.altura == 1080 && v.canais == 2 && v.deslocavel);
  // Comeca em 302: a playlist cobre o resto e o relogio e exato.
  assert(strstr(v.url, "/und1/none/aac/1080p_4mbps.m3u8") && qm_relogio(302.25));
  while (!(e = qm_relogio_pronto(&player, &corr))) usleep(1000);
  assert(e == 1 && corr == 302 && player == 0.25);
  // O servidor ignora o ?t=: recusa, nunca a cena errada.
  assert(rd("IGNORA", 1, &v) == QM_PRONTA && qm_relogio(302));
  while (!(e = qm_relogio_pronto(&player, &corr))) usleep(1000);
  assert(e == -1);
  // Link de add-on, sem o servico: o destino final resolve os dois.
  { QmPedido q = pedido(); q.servico = -1; q.nAudio = 1; q.audio = 0; q.idioma[0] = 0; snprintf(q.url, sizeof q.url, "https://addon.example/UM");
    assert(perguntar(q, 0, &v) == QM_PRONTA && v.deslocavel);
    urlFinalFalha = 1; assert(perguntar(q, 0, &v) == QM_PRONTA);   // a rede cheia estourou a primeira
    urlFinalFalha = 2; assert(perguntar(q, 0, &v) == QM_RECUSADA); urlFinalFalha = 0;
    q.servico = DEBRID_RD; assert(perguntar(q, 0, &v) == QM_PRONTA);
    q.servico = -1; snprintf(q.url, sizeof q.url, "https://outro.example/UM"); assert(perguntar(q, 0, &v) == QM_RECUSADA);
    urlFinalPedidos = 0; snprintf(q.url, sizeof q.url, "https://a.debrid.it/UM"); assert(perguntar(q, 0, &v) == QM_RECUSADA && urlFinalPedidos == 1);
    q = pedido(); q.servico = DEBRID_RD; snprintf(q.url, sizeof q.url, "https://h/d/DOISID/DOIS.mkv");   // faixa 1 = pt
    assert(perguntar(q, 0, &v) == QM_PRONTA && strstr(v.url, "/por1/none/aac/1080p_4mbps.m3u8"));
    q.audio = 0; assert(perguntar(q, 0, &v) == QM_RECUSADA); snprintf(q.idioma, sizeof q.idioma, "en");
    assert(perguntar(q, 0, &v) == QM_PRONTA && strstr(v.url, "/eng1/none/"));
    snprintf(q.url, sizeof q.url, "https://h/d/FIXAID/FIXA.mkv"); assert(perguntar(q, 0, &v) == QM_RECUSADA);
    q = pedido(); q.servico = DEBRID_RD; q.nAudio = 1; q.audio = 0; q.idioma[0] = 0; snprintf(q.url, sizeof q.url, "https://h/d/UMID/UM.mkv");
    q.vazaoKbps = 1000; assert(perguntar(q, 0, &v) == QM_PRONTA && v.kbps == 1500 && v.altura == 480);   // nenhuma cabe: a menor
    q.altura = 720; q.vazaoKbps = 12000; assert(perguntar(q, 0, &v) == QM_PRONTA && v.altura == 720);
    q.kbps = 1500; assert(perguntar(q, 0, &v) == QM_RECUSADA); q.kbps = 20000; q.dur = 620; assert(perguntar(q, 0, &v) == QM_RECUSADA); }
  assert(rd("UM", 2, &v) == QM_RECUSADA); assert(rd("DOIS", 1, &v) == QM_RECUSADA);
  assert(rd("HDR", 1, &v) == QM_RECUSADA); assert(rd("NADA", 1, &v) == QM_RECUSADA);
  assert(rd("QUEBRA", 1, &v) == QM_RECUSADA); assert(rd("SUMIU", 1, &v) == QM_RECUSADA);
  // Relogio: em t=302, o trecho 60 comeca em 300 na playlist e em 300,3 no arquivo.
  assert(perguntar(p, 1, &v) == QM_PRONTA && qm_relogio(302));
  while (!(e = qm_relogio_pronto(&player, &corr))) usleep(1000);
  assert(e == 1 && fabs(corr - 0.3) < 0.002 && fabs(player + corr - 302) < 1e-6);
  assert(qm_relogio(308));   // trecho impar: 61 comeca em 305 e, no arquivo, em 306,306
  while (!(e = qm_relogio_pronto(&player, &corr))) usleep(1000);
  assert(e == 1 && fabs(corr - 1.306) < 0.002 && fabs(player - 306.694) < 0.01);
  antes = qm_sondas(&k);
  char u[200]; snprintf(u, sizeof u, "%s/original.mkv", base);
  assert(qm_sondar(u, "X-Fonte: sim\nOutro: 1", 1500000000, 0.5));
  while (qm_sondas(&k) == antes) usleep(1000);
  assert(k > 80000);
}

// ---- o controlador com um player de mentira -------------------------------------
static struct { int preparos, cancelou, segura, abriu, ms, preparado, audio, legenda, estado, recusa; double alvo; char url[4096]; } h;
static int hPreparar(const char *u, int ms, int kbps) {
  assert(kbps > 0); h.preparos++; h.ms = ms; snprintf(h.url, sizeof h.url, "%s", u);
  h.estado = h.recusa-- > 0 ? 0 : 2; return 1;
}
static int hEstado(void) { return h.estado; }
static void hCancelar(void) { h.cancelou++; h.estado = 0; }
static void hSegurar(int s) { h.segura = s; }
static PlayMotivo motivoPlay; static int cargasPlay;
void player_inicio_qualidade(PlayMotivo m) { motivoPlay = m; cargasPlay++; assert(cargasPlay <= h.abriu + 1); }
static void hAbrir(int ms, double alvo, int preparado, int audio, int legenda) {
  if (preparado) assert(ms == h.ms);
  h.abriu++; h.ms = ms; h.alvo = alvo; h.preparado = preparado; h.audio = audio; h.legenda = legenda; h.segura = 0; h.estado = 0;
}
static const QaHost hospede = { hPreparar, hEstado, hCancelar, hSegurar, hAbrir };
static QaVista v0;
static Stream *fonte;
static void nova(int modo, int item) {
  char u[200];
  memset(&h, 0, sizeof h); motivoPlay = PM_NENHUM; cargasPlay = 0; itemConta = item; servico = DEBRID_TB;
  snprintf(u, sizeof u, "%s/original.mkv", base);
  qa_ligar(&hospede, modo);
  snprintf(fonte->url, sizeof fonte->url, "%s", u); fonte->badges = 0; fonte->tamanhoBytes = 1500000000;
  qa_abrir(fonte, u, "X-Fonte: sim");
  v0 = (QaVista){ .agoraMs = v0.agoraMs + 1000, .permitido = 1, .tocando = 1, .pronto = 1, .pos = 100, .dur = 600,
    .vazaoKbps = 60000, .reservaMs = 40000, .internet = 1, .altura = 1080, .audio = 1, .nAudio = 2, .canais = 2, .legenda = -1, .idioma = "pt" };
}
// Um segundo de filme; a rede de mentira e a reserva quem diz e o teste.
static void seg(int n) { while (n-- > 0) { v0.agoraMs += 1000; v0.pos += 1; qa_bombear(&v0); assentar(); } }
// A pergunta do destino roda noutro fio: espera ate 2 s por ela.
static int perguntou(int n) { for (int i = 0; i < 2000 && urlFinalPedidos < n; i++) usleep(1000); return urlFinalPedidos == n; }
static void deficit(void) {
  v0.vazaoKbps = 12000; v0.reservaMs = 24000;
  for (int i = 0; i < 40 && !h.segura && !h.abriu; i++) { v0.reservaMs -= 400; seg(1); }
}

static void preventiva(void) {
  nova(1, 1); deficit(); assert(!h.preparos && !h.abriu && !h.segura);        // caso (a) so: nada
  nova(2, 2); deficit(); assert(!h.preparos && !h.abriu);                     // plano recusado
  nova(2, 1); v0.hdr = 1; deficit(); assert(!h.preparos && !h.abriu);
  nova(2, 1); v0.legenda = 0; deficit(); assert(!h.preparos && !h.abriu);
  nova(2, 1); v0.atmos = 1; deficit(); assert(!h.preparos && !h.abriu);
  nova(2, 1); v0.permitido = 0; deficit(); assert(!h.preparos && !h.abriu);
  nova(2, 1); fonte->badges = 1; qa_abrir(fonte, fonte->url, ""); deficit(); assert(!h.preparos && !h.abriu);

  // Antes de falhar, 5.1 (ou canais sem prova) nao vira estereo; mono nao perde nada.
  nova(2, 1); v0.canais = 6; deficit(); assert(!h.preparos && !h.abriu && !h.segura);
  v0.reservaMs = 2000; seg(5); assert(!h.abriu);
  nova(2, 1); v0.canais = 0; deficit(); assert(!h.preparos && !h.abriu);
  nova(2, 1); v0.canais = 1; deficit(); assert(h.segura);

  unsigned antes = qa_trocas();
  nova(2, 1); h.recusa = 2;   // as duas primeiras tentativas ficam sem conexao
  deficit(); assert(h.segura && !qa_ativa() && !qa_url_player() && !qa_correcao_ms());
  double ini = v0.pos; v0.vazaoKbps = -1;
  while (!h.abriu && v0.pos < ini + 20) { v0.reservaMs -= 1000; seg(1); }
  assert(h.abriu == 1 && h.preparado && h.preparos == 3 && !h.segura && qa_ativa());
  assert(motivoPlay == PM_ADAPT_PREVENTIVA && cargasPlay == 1 && qa_trocas() == antes + 1);
  assert(strstr(qa_url_player(), "/hls/ok/4/") && qa_kbps() == 4500);
  assert(v0.reservaMs >= 3000 && v0.pos >= h.alvo && v0.pos - h.alvo <= 1.0);
  assert(abs(h.ms + qa_correcao_ms() - (int)(h.alvo * 1000)) <= 2);
  // Buscar na menor muda o trecho e a correcao.
  int c0 = qa_correcao_ms();
  v0.pos = c0 > 800 ? 302 : 308; qa_buscou(v0.pos);
  for (int i = 0; i < 200 && qa_correcao_ms() == c0; i++) { usleep(10000); qa_bombear(&v0); }
  seg(1); assert(qa_correcao_ms() != c0);
  // Estavel: tres sondas boas e volta aquecida ao original.
  v0.vazaoKbps = 60000; v0.reservaMs = 40000; v0.dur = 6000;
  for (int i = 0; i < 400 && h.abriu < 2; i++) { seg(1); if (h.segura) v0.reservaMs -= 1000; }
  assert(h.abriu == 2 && h.preparado && !h.url[0] && !qa_ativa() && !qa_correcao_ms() && h.ms == (int)(h.alvo * 1000));
  assert(motivoPlay == PM_ADAPT_VOLTA && cargasPlay == 2 && qa_trocas() == antes + 2);

  // Outro audio na menor: volta na hora, com a escolha.
  nova(2, 1); deficit(); while (!h.abriu) { v0.reservaMs -= 500; seg(1); }
  qa_voltar(0, -1); assert(h.abriu == 2 && h.audio == 0 && !qa_ativa() && motivoPlay == PM_ADAPT_VOLTA);
  // Erro na menor: sem internet nao e com ela; com internet volta ao original e nao tenta mais.
  nova(2, 1); deficit(); while (!h.abriu) { v0.reservaMs -= 500; seg(1); }
  assert(!qa_erro_menor(1) && qa_ativa()); assert(qa_erro_menor(0) && !qa_ativa() && h.abriu == 2);
  v0.vazaoKbps = 12000; v0.reservaMs = 24000; for (int i = 0; i < 60; i++) { if (v0.reservaMs > 500) v0.reservaMs -= 400; seg(1); } assert(h.abriu == 2);
  // Busca durante o aquecimento: larga e solta a carga.
  nova(2, 1); deficit(); assert(h.segura); qa_buscou(300); assert(!h.segura && !h.abriu);
}

// Real-Debrid: a conversao comeca no ponto da troca, e a busca longe recomeca.
static void deslocada(int semServico) {
  char quer[40]; int t, c; unsigned antes;
  nova(2, 1); servico = semServico ? -1 : DEBRID_RD; contaRd = 1;
  snprintf(fonte->url, sizeof fonte->url, semServico ? "https://addon.example/DOIS" : "https://h/d/DOISID/DOIS.mkv");
  qa_abrir(fonte, fonte->url, "");
  deficit(); assert(h.segura);
  while (!h.abriu) { v0.reservaMs -= 500; seg(1); }
  t = (int)h.alvo; snprintf(quer, sizeof quer, "/por1/none/aac/1080p_4mbps.m3u8?t=%d", t);
  assert(h.preparado && qa_ativa() && strstr(qa_url_player(), quer) && !strcmp(h.url, qa_url_player()) && qa_kbps() == 6000);
  assert(qa_correcao_ms() == t * 1000 && abs(h.ms + t * 1000 - (int)(h.alvo * 1000)) <= 1);
  // A reserva para longe da borda da conversao, e a carga volta quando baixa.
  v0.reservaMs = 9000; seg(1); assert(!h.segura); v0.reservaMs = 13500; seg(1); assert(h.segura);
  v0.reservaMs = 11000; seg(1); assert(h.segura); v0.reservaMs = 9500; seg(1); assert(!h.segura);
  // Dentro do convertido: a busca de sempre. Pausa nao conta como conversao.
  seg(16); v0.tocando = 0; for (int i = 0; i < 60; i++) { v0.agoraMs += 1000; qa_bombear(&v0); } v0.tocando = 1;
  antes = qa_trocas();
  assert(!qa_buscou(t + 1) && !qa_buscou(t + 20) && h.abriu == 1 && qa_trocas() == antes);
  assert(qa_buscou(t + 40) && h.abriu == 2); h.abriu = 1; antes++; seg(1); assert(!h.segura);
  // Longe a frente, e antes do ponto: recomeca ali, com prazo novo e sem outra carga contada.
  c = cargasPlay;
  assert(qa_buscou(480.5) && h.abriu == 2 && h.ms == 500 && h.alvo == 480.5 && !h.preparado && qa_correcao_ms() == 480000);
  assert(strstr(qa_url_player(), "1080p_4mbps.m3u8?t=480") && qa_trocas() == antes + 1 && cargasPlay == c);
  assert(qa_buscou(0) && h.abriu == 3 && !h.ms && qa_correcao_ms() == 0 && strstr(qa_url_player(), "?t=0"));   // o primeiro segundo tambem se alcanca
  assert(!qa_buscou(0.5) && h.abriu == 3);   // mesmo ponto: nao reabre
  // Reconexao: recomeca no ponto sem abrir por conta propria.
  qa_reconectar(200.25); assert(h.abriu == 3 && qa_correcao_ms() == 200000 && strstr(qa_url_player(), "?t=200") && qa_ativa());
  // Falha real: abre fria, tambem do ponto.
  nova(1, 1); servico = DEBRID_RD; snprintf(fonte->url, sizeof fonte->url, "https://h/d/DOISID/DOIS.mkv"); qa_abrir(fonte, fonte->url, "");
  seg(3); v0.vazaoKbps = -1;
  for (int i = 0; i < 2000 && !h.abriu; i++) { assert(qa_falha_real(0, 0)); v0.agoraMs += 5; qa_bombear(&v0); usleep(1000); }
  assert(h.abriu == 1 && !h.preparado && qa_correcao_ms() == (int)v0.pos * 1000 && !h.ms);
  // A rede cai mais depois da resposta: a de 6000 nao cabe, pede a de 3000 e troca por ela.
  for (int falha = 0; falha < 2; falha++) {
    nova(2, 1); servico = DEBRID_RD; snprintf(fonte->url, sizeof fonte->url, "https://h/d/DOISID/DOIS.mkv"); qa_abrir(fonte, fonte->url, "");
    QmVersao v; v0.vazaoKbps = 12000; v0.reservaMs = 24000;
    for (int i = 0; i < 20 && qm_estado(&v) != QM_PRONTA; i++) { v0.reservaMs -= 200; seg(1); usleep(30000); }
    assert(qm_estado(&v) == QM_PRONTA && v.kbps == 6000 && !h.segura);
    rdFora = falha;   // a segunda pergunta falha: a versao de antes continua valendo
    v0.vazaoKbps = 5000;
    for (int i = 0; i < 60 && !h.abriu; i++) { v0.reservaMs -= 300; seg(1); usleep(10000); }
    if (falha) { assert(!h.abriu && qm_estado(&v) == QM_PRONTA && v.kbps == 6000); v0.vazaoKbps = 15000; v0.reservaMs = 9000;
      for (int i = 0; i < 40 && !h.abriu; i++) { v0.reservaMs -= 300; seg(1); } assert(h.abriu == 1 && qa_kbps() == 6000); }
    else assert(h.abriu == 1 && qa_kbps() == 3000 && strstr(qa_url_player(), "2mbps"));
    rdFora = 0;
  }
  // Sem conta no Real-Debrid, um link sem servico nao pergunta nada.
  // O destino e descoberto cedo; a pergunta que falha repete, e quem nao converte nem pergunta.
  nova(2, 1); servico = -1; contaRd = 1; snprintf(fonte->url, sizeof fonte->url, "https://addon.example/DOIS"); qa_abrir(fonte, fonte->url, "");
  urlFinalPedidos = 0; urlFinalFalha = 1; seg(3); assert(perguntou(1)); usleep(20000); seg(12); assert(perguntou(2));
  urlFinalFalha = 100; deficit(); assert(h.segura && urlFinalPedidos == 2); urlFinalFalha = 0;
  nova(2, 1); servico = -1; snprintf(fonte->url, sizeof fonte->url, "https://a.debrid.it/DOIS"); qa_abrir(fonte, fonte->url, "");
  urlFinalPedidos = 0; seg(30); deficit(); assert(!h.segura && !h.abriu && urlFinalPedidos == 1);
  nova(2, 1); servico = -1; snprintf(fonte->url, sizeof fonte->url, "https://outro.example/DOIS"); qa_abrir(fonte, fonte->url, "");
  urlFinalPedidos = 0; seg(60); assert(urlFinalPedidos == 3);
  nova(1, 1); servico = -1; contaRd = 0; qa_abrir(fonte, fonte->url, ""); seg(3); assert(!qa_falha_real(0, 0) && !h.abriu);
}

// A de 6000 pronta, a rede a 5 e a segunda pergunta presa no ar.
static void segundaNoAr(void) {
  QmVersao v; int i;
  nova(2, 1); servico = DEBRID_RD; snprintf(fonte->url, sizeof fonte->url, "https://h/d/DOISID/DOIS.mkv"); qa_abrir(fonte, fonte->url, "");
  rdPedidos = 0; v0.vazaoKbps = 12000; v0.reservaMs = 24000;
  for (i = 0; i < 20 && qm_estado(&v) != QM_PRONTA; i++) { v0.reservaMs -= 200; seg(1); usleep(30000); }
  assert(qm_estado(&v) == QM_PRONTA && v.kbps == 6000 && rdPedidos == 1);
  rdPara = 1; v0.vazaoKbps = 5000;
  for (i = 0; i < 40 && rdPedidos < 2; i++) { v0.reservaMs -= 200; seg(1); usleep(10000); }
  assert(rdPedidos == 2 && qm_outra_procurando() && qm_estado(&v) == QM_PRONTA && v.kbps == 6000 && !h.segura && !h.abriu);
}
static void soltar(void) { rdPara = 0; for (int i = 0; i < 2000 && qm_outra_procurando(); i++) usleep(1000); assert(!qm_outra_procurando()); }
static void segundaBusca(void) {
  int i; QmVersao v;
  // Falha real com a pergunta presa no ar: espera 5 s e a pronta entra, e a resposta tardia nao muda a que esta em cena.
  segundaNoAr(); v0.reservaMs = 0; v0.vazaoKbps = -1;
  for (i = 0; i < 2000 && !h.abriu; i++) { assert(qa_falha_real(0, 0)); v0.agoraMs += 5; qa_bombear(&v0); usleep(1000); }
  assert(h.abriu == 1 && qa_kbps() == 6000 && motivoPlay == PM_ADAPT_FALHA && !qm_outra_procurando());
  rdPara = 0; assentar(); seg(3); assert(qa_kbps() == 6000 && strstr(qa_url_player(), "4mbps"));
  // Chegou nessa espera: vale a nova.
  segundaNoAr(); v0.reservaMs = 0;
  for (i = 0; i < 100; i++) { assert(qa_falha_real(0, 0) && !h.abriu); v0.agoraMs += 5; qa_bombear(&v0); }
  soltar();
  for (i = 0; i < 2000 && !h.abriu; i++) { assert(qa_falha_real(0, 0)); v0.agoraMs += 5; qa_bombear(&v0); usleep(1000); }
  assert(h.abriu == 1 && qa_kbps() == 3000);
  segundaNoAr(); v0.reservaMs = 0; assert(!qa_falha_real(0, 1)); soltar();   // ha outra de mesma qualidade: nao espera
  // Com a legenda embutida ligada a menor a perderia calada: a troca de sempre segue.
  segundaNoAr(); soltar(); seg(1); v0.legenda = 0; seg(1); v0.reservaMs = 0;
  assert(!qa_falha_real(0, 0) && !h.abriu);
  // Falha real com a resposta ja chegada e ainda nao vista: vale a nova.
  segundaNoAr(); soltar(); v0.reservaMs = 0;
  for (i = 0; i < 2000 && !h.abriu; i++) { assert(qa_falha_real(0, 0)); v0.agoraMs += 5; qa_bombear(&v0); usleep(1000); }
  assert(h.abriu == 1 && qa_kbps() == 3000 && strstr(qa_url_player(), "2mbps"));
  // A rede volta a caber na pronta: aquece ela, e a resposta que chega no meio nao troca o endereco.
  segundaNoAr(); v0.vazaoKbps = 15000;
  for (i = 0; i < 40 && !h.segura; i++) { v0.reservaMs -= 100; seg(1); }
  assert(h.segura && !h.abriu); soltar();
  for (i = 0; i < 60 && !h.abriu; i++) { v0.reservaMs -= 500; seg(1); }
  assert(h.abriu == 1 && h.preparado && qa_kbps() == 6000 && !strcmp(h.url, qa_url_player()) && strstr(h.url, "4mbps"));
  // Rede lenta com a pergunta no ar: espera por ela em vez de largar o arquivo.
  segundaNoAr(); assert(qa_rede_lenta()); soltar(); seg(1); assert(qm_estado(&v) == QM_PRONTA && v.kbps == 3000);
  // Legenda embutida ligada impede por enquanto, nao ate o fim do arquivo.
  segundaNoAr(); soltar(); seg(1); v0.legenda = 0; v0.reservaMs = 9000;
  for (i = 0; i < 30; i++) { if (v0.reservaMs > 1000) v0.reservaMs -= 300; seg(1); }
  assert(!h.abriu && !h.segura && !h.preparos && !qa_rede_lenta());
  v0.legenda = -1; v0.reservaMs = 9000; for (i = 0; i < 40 && !h.abriu; i++) { v0.reservaMs -= 200; seg(1); }
  assert(h.abriu == 1 && qa_kbps() == 3000);
  // O mesmo antes da primeira pergunta.
  nova(2, 1); v0.legenda = 0; deficit(); assert(!h.segura && !h.abriu); v0.legenda = -1; deficit(); assert(h.segura);
  // Legenda ligada na hora de perguntar de novo: a pergunta sai quando ela desliga.
  segundaNoAr(); rdFora = 1; soltar(); rdFora = 0; v0.legenda = 0; v0.vazaoKbps = 3000;
  for (i = 0; i < 15; i++) seg(1);
  assert(rdPedidos == 2); v0.legenda = -1; v0.reservaMs = 18000;
  for (i = 0; i < 20 && rdPedidos < 3; i++) { v0.reservaMs -= 300; seg(1); usleep(10000); }
  assert(rdPedidos == 3);
  // Duas perguntas a mais por arquivo, e so. Presa no ar, a rede cai abaixo de todas.
  segundaNoAr(); soltar(); seg(1); rdPara = 1; v0.vazaoKbps = 1100; v0.reservaMs = 20000;
  for (i = 0; i < 20; i++) { v0.reservaMs -= 200; seg(1); usleep(5000); }
  assert(rdPedidos == 3); soltar(); seg(1); assert(qm_estado(&v) == QM_PRONTA && v.kbps == 1500);
  for (i = 0; i < 30; i++) { v0.reservaMs -= 200; seg(1); usleep(5000); }
  assert(rdPedidos == 3 && !h.abriu && !h.segura && !qa_rede_lenta());
}

static void falhaReal(void) {
  int i;
  for (int m = 1; m <= 2; m++) {
    nova(m, 1); v0.canais = 6; seg(3); v0.vazaoKbps = -1;   // depois da falha, perder o 5.1 vale
    v0.reservaMs = 0; v0.pronto = 0; v0.nAudio = 0; v0.altura = 0; v0.dur = 0;
    double pos = v0.pos;
    assert(!qa_falha_real(0, 1));                       // ha outra de mesma qualidade
    for (i = 0; i < 2000 && !h.abriu; i++) { assert(qa_falha_real(0, 0)); v0.agoraMs += 5; qa_bombear(&v0); usleep(1000); }
    assert(h.abriu == 1 && !h.preparado && h.alvo == pos && qa_ativa() && motivoPlay == PM_ADAPT_FALHA);
    assert(!qa_falha_real(0, 0));                       // ja na menor: a regra de sempre
    assert(!qa_erro_menor(0) && !qa_ativa() && h.abriu == 1);   // ela tambem falhou: segue a troca de fonte
    assert(!qa_falha_real(0, 0));
  }
  nova(1, 1); seg(2); v0.internet = 0; seg(1); assert(!qa_falha_real(31000, 0) && !h.abriu);
  nova(1, 1); seg(2); assert(!qa_falha_real(5000, 0));  // travada curta
  nova(1, 2); seg(2);                                   // recusa do plano: solta a troca de sempre
  for (i = 0; i < 2000 && qa_falha_real(0, 0); i++) usleep(1000);
  assert(i > 0 && i < 2000 && !h.abriu && !qa_falha_real(0, 0));
  nova(0, 1); deficit(); assert(!qa_falha_real(0, 0) && !h.abriu && !h.preparos);
}

// Sem versao menor que guarde o 5.1, o pedido e outra fonte que caiba na rede.
static int pediuLeve(void) {
  int vezes = 0;
  v0.vazaoKbps = 12000; v0.reservaMs = 24000;
  for (int i = 0; i < 50; i++) {
    if (v0.reservaMs > 2000) v0.reservaMs -= 600;
    seg(1);
    int quer = qa_quer_fonte_leve();
    assert(!quer || v0.reservaMs < QP_RESERVA_OUTRA_MS); assert(!qa_quer_fonte_leve());   // some ao ler
    vezes += quer;
  }
  return vezes;
}
static void fonteLeve(void) {
  int teto = 0, sur = -1;
  nova(2, 2); v0.canais = 6; assert(pediuLeve() > 0 && !h.abriu);            // TorBox sem o plano Pro
  assert(qa_fonte_leve(0, &teto, &sur) && sur == 1 && teto > 9000 && teto <= 12000 / 1.3);
  v0.vazaoKbps = 8000; seg(1); assert(qa_fonte_leve(0, &teto, &sur) && teto <= 8000 / 1.3 && teto > 5500);   // a media ainda nao viu a queda
  v0.vazaoKbps = 500; seg(1); assert(qa_fonte_leve(0, &teto, &sur) && teto > 2500);                            // um soluco nao manda sozinho
  v0.internet = 0; seg(1); assert(!qa_fonte_leve(0, &teto, &sur)); v0.internet = 1;
  v0.permitido = 0; seg(1); assert(!qa_fonte_leve(0, &teto, &sur));
  nova(2, 1); servico = DEBRID_PM; qa_abrir(fonte, fonte->url, "");          // ninguem converte aqui
  v0.canais = 6; assert(pediuLeve() > 0 && !h.abriu && !h.preparos);
  nova(2, 1); v0.canais = 6; assert(pediuLeve() > 0 && !h.abriu);            // converte, mas em estereo
  nova(2, 2); v0.canais = 2; assert(pediuLeve() > 0 && qa_fonte_leve(0, &teto, &sur) && !sur);
  nova(2, 2); v0.canais = 0; assert(pediuLeve() > 0 && qa_fonte_leve(0, &teto, &sur) && sur);   // sem prova conta como 5.1
  nova(1, 2); v0.canais = 6; assert(!pediuLeve() && !qa_fonte_leve(0, &teto, &sur));            // so apos falha
  nova(0, 2); v0.canais = 6; assert(!pediuLeve() && !qa_fonte_leve(1, &teto, &sur));
  nova(2, 2); v0.canais = 6; seg(20); assert(!qa_quer_fonte_leve() && !qa_fonte_leve(1, &teto, &sur));   // a rede da conta
}

// Rede lenta com o filme andando: a preventiva, nunca a regra da falha.
static int pedirLenta(void) { int i; QmVersao v; for (i = 0; i < 2000 && qa_rede_lenta() && qm_estado(&v) != QM_PRONTA; i++) usleep(1000); return qa_rede_lenta(); }
static void redeLenta(void) {
  int i;
  nova(1, 1); seg(3); assert(!qa_rede_lenta() && !h.abriu);              // so falha real: a outra fonte
  nova(2, 1); v0.canais = 6; v0.reservaMs = 2000; seg(3);                // o 5.1 nao se perde
  assert(!pedirLenta() && !h.abriu && !qa_ativa());
  nova(2, 1); v0.legenda = 0; seg(3); assert(!qa_rede_lenta());
  nova(2, 1); v0.internet = 0; seg(3); assert(!qa_rede_lenta());
  // Com reserva espera a preventiva, mas nao para sempre.
  nova(2, 1); seg(3); assert(pedirLenta());
  for (i = 0; i < 90 && qa_rede_lenta(); i++) seg(1);
  assert(i > 30 && i < 60 && !h.abriu && !h.segura);
  // Buscar comeca um prazo novo.
  nova(2, 1); seg(3); assert(pedirLenta());
  for (i = 0; i < 40; i++) { assert(qa_rede_lenta()); seg(1); }
  qa_buscou(300); v0.pos = 300;
  for (i = 0; i < 40; i++) { seg(1); assert(qa_rede_lenta()); }
  // Aquecimento largado agora: o intervalo de 60 s nao acaba no prazo, outra fonte ja. Depois de 20 s, acaba.
  nova(2, 1); h.recusa = 1000; deficit(); assert(h.segura); v0.reservaMs = 2500;
  for (i = 0; i < 5 && h.segura; i++) seg(1);
  assert(!h.segura && !h.abriu && !qa_rede_lenta()); seg(20); assert(qa_rede_lenta() && !h.abriu);
  // Sem reserva troca direto, na posicao de agora e com o aviso de rede lenta.
  nova(2, 1); seg(3); assert(pedirLenta()); v0.reservaMs = 4000; seg(1);
  assert(qa_rede_lenta() && !h.abriu); assentar();
  v0.pos += 4; v0.agoraMs += 4000; qa_bombear(&v0);
  assert(h.abriu == 1 && !h.preparado && fabs(h.alvo - v0.pos) < 0.01 && motivoPlay == PM_ADAPT_PREVENTIVA);
  assert(abs(h.ms + qa_correcao_ms() - (int)(h.alvo * 1000)) <= 2);
  // Buscar nesse intervalo vale: nem volta ao ponto velho, nem perde a troca.
  nova(2, 1); v0.pos = 200; seg(3); assert(pedirLenta()); v0.reservaMs = 4000; seg(1);
  assert(qa_rede_lenta()); qa_buscou(190); assentar();
  v0.agoraMs += 1000; qa_bombear(&v0);                                   // o player ainda diz a posicao velha
  assert(h.abriu == 1 && qa_ativa() && h.alvo >= 190 && h.alvo <= 191);
  // Aquecendo e com o aviso de rede lenta ao mesmo tempo: um preparo so, aproveitado.
  nova(2, 1); deficit(); assert(h.segura); v0.vazaoKbps = -1;
  for (i = 0; i < 20 && !h.abriu; i++) { assert(qa_rede_lenta()); v0.reservaMs -= 1000; seg(1); }
  assert(h.abriu == 1 && h.preparado && h.preparos == 1 && !h.cancelou && motivoPlay == PM_ADAPT_PREVENTIVA);
  // Busca durante a espera de uma falha real: o ponto novo.
  nova(2, 1); seg(3); v0.reservaMs = 0; v0.tocando = 0; qa_bombear(&v0); assert(qa_falha_real(0, 0));
  qa_buscou(300); v0.pos = 300;
  for (i = 0; i < 2000 && !h.abriu; i++) { assert(qa_falha_real(0, 0)); v0.agoraMs += 5; qa_bombear(&v0); usleep(1000); }
  assert(h.abriu == 1 && h.alvo == 300 && motivoPlay == PM_ADAPT_FALHA);
  // Falhou, voltou a andar sozinho e falhou de novo: o ponto da segunda.
  nova(2, 1); seg(3); assert(qa_falha_real(0, 0)); seg(5);
  for (i = 0; i < 2000 && !h.abriu; i++) { assert(qa_falha_real(0, 0)); v0.agoraMs += 5; qa_bombear(&v0); usleep(1000); }
  assert(h.abriu == 1 && h.alvo == v0.pos);
}

int main(int argc, char **argv) {
  assert(argc > 1); setvbuf(stdout, NULL, _IONBF, 0);
  porta = atoi(argv[1]); snprintf(base, sizeof base, "http://127.0.0.1:%d", porta);
  fonte = calloc(1, sizeof *fonte);
  puro(); puroRd(); transporte(); preventiva(); falhaReal(); fonteLeve(); redeLenta(); deslocada(0); deslocada(1); segundaBusca();
  qa_abrir(NULL, NULL, NULL); free(fonte);
  puts("qualmenor: ok");
  return 0;
}
