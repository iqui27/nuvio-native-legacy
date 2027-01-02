// A LINHA DE FALAS e o ponto na fonte nova (src/pontofalas.c). Nada de rede nem
// texto real: cada "fonte" e um MKV so com Tracks e Cues montado aqui, e o
// legref e o pontoleg sao os de verdade. O relogio e do teste.
#include "autosync.h"
#include "pontofalas.h"
#include "rede.h"
#include <assert.h>
#include <math.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

void ialegtrad_alimentar(const char *corpo, const char *idioma, double dur) { (void)corpo; (void)idioma; (void)dur; }
const char *i18n(const char *s) { return s; }
char *rede_baixar_bin(const char *url, int s, long *n) { (void)url; (void)s; (void)n; return NULL; }
unsigned rede_pedido_capacidades(void) { return REDE_CAP_JOB; }
int rede_pedir(const RedePedido *p, RedeResposta *r) { (void)p; memset(r, 0, sizeof *r); r->erro = REDE_INDISPONIVEL; return 0; }
void rede_resposta_limpar(RedeResposta *r) { free(r->corpo); free(r->cabecalhos); r->corpo = r->cabecalhos = NULL; }

static pthread_mutex_t M = PTHREAD_MUTEX_INITIALIZER;
static void trava(void) { pthread_mutex_lock(&M); }
static void solta(void) { pthread_mutex_unlock(&M); }
static void dormir(int ms) { usleep((useconds_t)ms * 1000); }
static double real(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return t.tv_sec * 1000.0 + t.tv_nsec / 1e6; }

static int nPedidos(void);
// --- o alinhador, com porta ------------------------------------------------
static int segurarConta, contaParada, atrasoConta, surda;   // surda: nem cancelada solta
AutoSyncResultado pf_alinhar_teste(const LegendaDocumento *a, const LegendaDocumento *b, const AutoSyncConfig *c,
                                   AutoSyncCancelar k, void *u, AutoSyncMapa **m);
AutoSyncResultado pf_alinhar_teste(const LegendaDocumento *a, const LegendaDocumento *b, const AutoSyncConfig *c,
                                   AutoSyncCancelar k, void *u, AutoSyncMapa **m) {
  AutoSyncResultado r = autosync_alinhar(a, b, c, k, u, m);
  trava();
  while (segurarConta) { contaParada = 1; solta(); dormir(1); int c2 = k && k(u); trava(); if (c2 && !surda) break; }
  int ms = atrasoConta;
  solta();
  if (ms) dormir(ms);
  return r;
}

// --- MKV ---------------------------------------------------------------------
typedef struct { unsigned char *p; long n, cap; } Buf;
static void por(Buf *b, const void *d, long n) {
  if (b->n + n > b->cap) { b->cap = (b->n + n) * 2; b->p = realloc(b->p, (size_t)b->cap); assert(b->p); }
  if (n) memcpy(b->p + b->n, d, (size_t)n);
  b->n += n;
}
static void cabeca(Buf *b, unsigned long id, long n) {
  unsigned char x[12]; int k = 0;
  for (int s = 24; s >= 0; s -= 8) if (k || (id >> s) & 255) x[k++] = (unsigned char)(id >> s);
  x[k++] = 0x01;                                 // tamanho sempre em 8 bytes
  for (int s = 48; s >= 0; s -= 8) x[k++] = (unsigned char)(((unsigned long long)n) >> s);
  por(b, x, k);
}
static void elem(Buf *b, unsigned long id, const void *d, long n) { cabeca(b, id, n); por(b, d, n); }
static void num(Buf *b, unsigned long id, unsigned long long v) {
  unsigned char x[8];
  for (int i = 0; i < 8; i++) x[i] = (unsigned char)(v >> (56 - 8 * i));
  elem(b, id, x, 8);
}
static void junta(Buf *pai, unsigned long id, Buf *filho) { elem(pai, id, filho->p, filho->n); free(filho->p); *filho = (Buf){ 0 }; }

#define MAX_FALAS 3000
static double ini[MAX_FALAS], dur[MAX_FALAS];
static int nFalas;
static unsigned long long semente = 7;
static double unif(void) {
  semente = semente * 6364136223846793005ULL + 1442695040888963407ULL;
  return (double)(semente >> 11) / 9007199254740992.0;
}
static double expo(double m) { return -log(unif() + 1e-12) * m; }
static void filme(void) {
  double t = 40;
  while (t < 5900 && nFalas < MAX_FALAS) {
    int q = 8 + (int)(unif() * 40);
    for (int i = 0; i < q && t < 5900 && nFalas < MAX_FALAS; i++) {
      double d = .8 + unif() * 4;
      ini[nFalas] = t; dur[nFalas++] = d;
      t += d + fmin(8, .12 + expo(1.1));
    }
    t += 8 + expo(35);
  }
}
static int gravaEscala = 1;
static double ritmo = 1;            // 25 qps: os mesmos quadros em menos tempo
#define PAL (23.976 / 25)
// O MKV de uma fonte: o mesmo filme no `ritmo` dela e com `atraso` segundos.
static Buf mkv(double atraso) {
  Buf tr = { 0 }, te = { 0 }, cues = { 0 }, cp = { 0 }, pos = { 0 }, seg = { 0 }, sk = { 0 }, s1 = { 0 }, f = { 0 };
  num(&te, 0xD7, 1); num(&te, 0x83, 0x11); elem(&te, 0x86, "S_TEXT/UTF8", 11); elem(&te, 0x22B59C, "eng", 3);
  junta(&tr, 0xAE, &te);
  for (int i = 0; i < nFalas; i++) {
    num(&cp, 0xB3, (unsigned long long)((ini[i] * ritmo + atraso) * 1000 + .5));
    num(&pos, 0xF7, 1); num(&pos, 0xF1, 1000); num(&pos, 0xF0, 0); num(&pos, 0xB2, (unsigned long long)(dur[i] * ritmo * 1000 + .5));
    junta(&cp, 0xB7, &pos);
    junta(&cues, 0xBB, &cp);
  }
  Buf trilha = { 0 }, indice = { 0 };
  junta(&trilha, 0x1654AE6B, &tr);
  junta(&indice, 0x1C53BB6B, &cues);
  long long onde[2] = { 0, 0 };
  for (int volta = 0; volta < 2; volta++) {       // o SeekHead tem tamanho fixo
    const unsigned char alvo[2][4] = { { 0x16, 0x54, 0xAE, 0x6B }, { 0x1C, 0x53, 0xBB, 0x6B } };
    free(sk.p); sk = (Buf){ 0 };
    for (int i = 0; i < 2; i++) { elem(&s1, 0x53AB, alvo[i], 4); num(&s1, 0x53AC, (unsigned long long)onde[i]); junta(&sk, 0x4DBB, &s1); }
    // Info primeiro: a escala de tempo (1 ms), como os muxers gravam
    Buf sh = { 0 }, info = { 0 }; if (gravaEscala) num(&info, 0x2AD7B1, 1000000);
    junta(&sh, 0x1549A966, &info);
    elem(&sh, 0x114D9B74, sk.p, sk.n);
    onde[0] = sh.n; onde[1] = sh.n + trilha.n;
    free(seg.p); seg = sh;
  }
  por(&seg, trilha.p, trilha.n); por(&seg, indice.p, indice.n);
  elem(&f, 0x1A45DFA3, "", 0);
  elem(&f, 0x18538067, seg.p, seg.n);
  free(seg.p); free(sk.p); free(trilha.p); free(indice.p);
  return f;
}

// --- leitor falso ------------------------------------------------------------
static Buf A, B, C, D;                 // +0, +40, +90 s; D: A a 25 qps
static int pedidos, segurarRede, redeParada;
static unsigned char *ler(void *u, const char *url, long long i, long n, long *tam, int *status,
                          int (*parar)(void *), void *pu) {
  (void)u;
  trava(); pedidos++;
  while (segurarRede) { redeParada = 1; solta(); if (parar(pu)) return NULL; dormir(1); trava(); }
  solta();
  const Buf *f = strstr(url, "/A") ? &A : strstr(url, "/B") ? &B : strstr(url, "/C") ? &C : strstr(url, "/D") ? &D : NULL;
  *status = 0; *tam = 0;
  if (!f || i >= f->n) return NULL;
  if (i + n > f->n) n = (long)(f->n - i);
  unsigned char *r = malloc((size_t)n); assert(r);
  memcpy(r, f->p + i, (size_t)n);
  *tam = n; *status = 206;
  return r;
}
static int nPedidos(void) { trava(); int n = pedidos; solta(); return n; }
#define URL_A "http://segredo.example/A?token=conta123"
#define URL_B "http://segredo.example/B?token=conta123"
#define URL_C "http://segredo.example/C?token=conta123"
#define URL_D "http://segredo.example/D?token=conta123"

// --- relogio e registro --------------------------------------------------------
static unsigned long long relogio = 1000;
static unsigned long long agoraMs(void *u) { (void)u; return relogio; }
static char registro[4096];
static int linhas;
static void anotar(void *u, const char *s) {
  (void)u; linhas++;
  snprintf(registro, sizeof registro, "%s", s);
  assert(!strstr(s, "segredo") && !strstr(s, "conta123") && !strstr(s, "Titulo") && !strstr(s, "http") && !strstr(s, "fala "));
}

static PontoFalas *novo(void) {
  PontoFalasCfg c = { .ler = ler, .agoraMs = agoraMs, .registrar = anotar };
  PontoFalas *pf = pontofalas_criar(&c);
  assert(pf);
  pontofalas_contexto(pf, "Titulo", "s1e2", 1);
  linhas = 0; trava(); pedidos = 0; solta(); registro[0] = 0;
  return pf;
}
static void passo(PontoFalas *pf, const char *url, int estavel, int buscando, double folga, unsigned cond) {
  PontoFalasPasso p = { .url = url, .folga = folga, .estavel = estavel, .buscando = buscando, .condicoes = cond };
  pontofalas_passo(pf, &p);
}
static void esperarLinha(PontoFalas *pf, int anterior) {
  double t = real();
  while (!pontofalas_tem_linha(pf, anterior)) { assert(real() - t < 10000); dormir(1); }
}
// A fonte toca 20 s estaveis e a linha chega.
static void tocar(PontoFalas *pf, const char *url) {
  passo(pf, url, 1, 0, 30, 0); relogio += 20000; passo(pf, url, 1, 0, 30, 0);
  esperarLinha(pf, 0);
}
static PontoFalasSaida esperar(PontoFalas *pf) {
  double t = real();
  for (;;) {
    PontoFalasSaida s = pontofalas_consultar(pf);
    if (s.estado != PF_ESPERANDO) return s;
    assert(real() - t < 30000);
    dormir(1);
  }
}
#define DA 6000.0
#define DB 6040.0
#define DC 6090.0
#define DD (DA * PAL)
static PontoFalasSaida trocarPara(PontoFalas *pf, const char *url, unsigned cond, double p, double da, double db) {
  pontofalas_trocar(pf, cond, p, da, NULL, 0);
  pontofalas_ler_nova(pf, url, NULL, 0);
  pontofalas_resolver(pf, db);
  return esperar(pf);
}
static double P;                       // um ponto no meio de um dialogo

static void casaEChega(void) {
  PontoFalas *pf = novo();
  // antes de 20 s estaveis nada e lido; instavel, buffer curto e busca zeram
  passo(pf, URL_A, 1, 0, 30, 0); relogio += 19999; passo(pf, URL_A, 1, 0, 30, 0);
  dormir(50);                            // a leitura seria de outro fio
  assert(nPedidos() == 0);
  passo(pf, URL_A, 0, 0, 30, 0); relogio += 19999; passo(pf, URL_A, 1, 0, 30, 0);
  relogio += 19999; passo(pf, URL_A, 1, 0, 3, 0); relogio += 2; passo(pf, URL_A, 1, 0, 30, 0);
  relogio += 19999; passo(pf, URL_A, 1, 1, 30, 0); relogio += 2; passo(pf, URL_A, 1, 0, 30, 0);
  dormir(50);
  assert(!pontofalas_tem_linha(pf, 0) && nPedidos() == 0);
  relogio += 20000; passo(pf, URL_A, 1, 0, -1, 0);      // folga desconhecida serve
  esperarLinha(pf, 0);
  int lidos = nPedidos();
  assert(lidos >= 2 && lidos <= 8);
  relogio += 100000; passo(pf, URL_A, 1, 0, 30, 0); dormir(20);
  assert(nPedidos() == lidos);                             // uma vez so
  // fechar e reabrir na troca a mao: a linha fica
  pontofalas_fechar_fonte(pf);
  pontofalas_contexto(pf, "Titulo", "s1e2", 1);
  PontoFalasSaida s = trocarPara(pf, URL_B, 0, P, DA, DB);
  assert(s.estado == PF_CASOU && s.motivo == PF_OK && s.mudou && s.cabe && fabs(s.destino - (P + 38)) < .5);
  assert(pontofalas_consultar(pf).estado == PF_NADA);   // uma vez so
  assert(pontofalas_tem_linha(pf, 0) && pontofalas_tem_linha(pf, 1));
  assert(linhas == 1 && strstr(registro, "source=index") && strstr(registro, "reason=ok") && strstr(registro, "shift=40.0"));
  assert(!strstr(registro, "lines=0") && strstr(registro, "dur_old=6000.0 dur_new=6040.0"));
  // A, B, C com linha propria em B: usa a de B
  s = trocarPara(pf, URL_C, 0, P + 40, DB, DC);
  assert(s.estado == PF_CASOU && fabs(s.destino - (P + 88)) < .5 && strstr(registro, "source=index") && linhas == 2);
  pontofalas_destruir(pf);
  puts("casa e chega: ok");
}

static void sequencia(void) {
  PontoFalas *pf = novo();
  tocar(pf, URL_A);
  // A fonte do meio casou, logo tem linha propria: e ela que leva ao ponto em C.
  // Aqui e a versao a 25 qps (A e C a 23,976), que tocou mais 25 s.
  PontoFalasSaida s = trocarPara(pf, URL_D, 0, P, DA, DD);
  assert(s.estado == PF_CASOU && fabs(s.destino - (P * PAL - 2)) < .5);   // 2 s de recuo
  s = trocarPara(pf, URL_C, 0, P * PAL + 25, DD, DC);
  assert(s.estado == PF_CASOU && fabs(s.destino - (P + 25 / PAL + 88)) < .5 && strstr(registro, "source=index"));
  // sem linha propria e sem casamento: nada
  pontofalas_limpar(pf);
  tocar(pf, URL_A);
  s = trocarPara(pf, "http://segredo.example/nada", 0, P, DA, DB);
  assert(s.estado == PF_NAO_CASOU && s.motivo == PF_SEM_LINHA_NOVA && s.cabe);
  s = trocarPara(pf, URL_C, 0, P, DB, DC);
  assert(s.estado == PF_NAO_CASOU && s.motivo == PF_SEM_LINHA && strstr(registro, "source=none"));
  // B caiu antes de chegar ao ponto (esperando): a linha de A continua
  pontofalas_limpar(pf);
  tocar(pf, URL_A);
  trava(); segurarRede = 1; solta();
  pontofalas_trocar(pf, 0, P, DA, NULL, 0); pontofalas_ler_nova(pf, URL_B, NULL, 0); pontofalas_resolver(pf, DB);
  assert(pontofalas_consultar(pf).estado == PF_ESPERANDO);
  pontofalas_trocar(pf, 0, P, DB, NULL, 0);
  trava(); segurarRede = 0; solta();
  pontofalas_ler_nova(pf, URL_C, NULL, 0); pontofalas_resolver(pf, DC);
  s = esperar(pf);
  assert(s.estado == PF_CASOU && fabs(s.destino - (P + 88)) < .5);
  // B recusou o ponto e caiu antes de 30 s: o chamador avisa, a linha fica
  pontofalas_limpar(pf);
  tocar(pf, URL_A);
  s = trocarPara(pf, "http://segredo.example/nada", 0, P, DA, DB);
  assert(s.estado == PF_NAO_CASOU);
  s = trocarPara(pf, URL_C, PF_PONTO_DA_ANTERIOR, P, DB, DC);
  assert(s.estado == PF_CASOU && fabs(s.destino - (P + 88)) < .5);
  // B tocou 20 s sem ninguem chamar resolver: e ela que sai agora
  pontofalas_limpar(pf);
  tocar(pf, URL_A);
  pontofalas_trocar(pf, 0, P, DA, NULL, 0);
  tocar(pf, URL_B);
  s = trocarPara(pf, URL_C, 0, P + 40, DB, DC);
  assert(s.estado == PF_CASOU && fabs(s.destino - (P + 88)) < .5 && strstr(registro, "source=index"));
  pontofalas_destruir(pf);
  puts("sequencia: ok");
}

static void recusas(void) {
  PontoFalas *pf = novo();
  tocar(pf, URL_A);
  unsigned conds[] = { PF_CANAL, PF_PARTES, PF_JUNTOS, PF_CONEXAO_UNICA, PF_P2P, PF_DO_INICIO, PF_RENOVACAO };
  for (int i = 0; i < 7; i++) {
    pontofalas_limpar(pf); tocar(pf, URL_A);
    int antes = linhas;
    PontoFalasSaida s = trocarPara(pf, URL_B, conds[i], P, DA, DB);
    assert(s.estado == PF_NAO_CASOU && s.motivo == PF_NAO_SE_APLICA && s.condicoes == conds[i] && linhas == antes + 1);
  }
  // renovacao do mesmo arquivo: a linha continua sendo a da fonte que toca
  assert(pontofalas_tem_linha(pf, 0) && !pontofalas_tem_linha(pf, 1));
  // condicao da fonte nova informada em ler_nova
  pontofalas_trocar(pf, 0, P, DA, NULL, 0);
  int antes = nPedidos();
  assert(!pontofalas_ler_nova(pf, URL_B, NULL, PF_P2P));
  pontofalas_resolver(pf, DB);
  assert(esperar(pf).motivo == PF_NAO_SE_APLICA && nPedidos() == antes);
  // canal, P2P e conexao unica: a fonte que toca nem e lida
  unsigned semLer[] = { PF_CANAL, PF_PARTES, PF_JUNTOS, PF_CONEXAO_UNICA, PF_P2P };
  for (int i = 0; i < 5; i++) {
    pontofalas_limpar(pf); antes = nPedidos();
    passo(pf, URL_A, 1, 0, 30, semLer[i]); relogio += 20000; passo(pf, URL_A, 1, 0, 30, semLer[i]); dormir(10);
    assert(nPedidos() == antes);
  }
  pontofalas_limpar(pf); tocar(pf, URL_A);
  PontoFalasSaida s = trocarPara(pf, URL_B, 0, 120, DA, DB);
  assert(s.motivo == PF_PONTO_CEDO);
  pontofalas_limpar(pf); tocar(pf, URL_A);
  s = trocarPara(pf, URL_B, 0, P, DA, DA + 2);
  assert(s.motivo == PF_MESMA_DURACAO);
  pontofalas_limpar(pf); tocar(pf, URL_A);
  s = trocarPara(pf, URL_B, 0, P, DA, 0);
  assert(s.motivo == PF_SEM_DURACAO);
  // fonte que nao casa (filme sem relacao seria o mesmo caminho): ponto longe
  pontofalas_limpar(pf); tocar(pf, URL_A);
  s = trocarPara(pf, URL_B, 0, P, DA, P - 100);
  assert(s.estado == PF_NAO_CASOU && s.motivo == PF_SEM_CASAMENTO && s.motor == PONTOLEG_LONGE && !s.cabe);
  // resolver sem troca nao faz nada
  pontofalas_resolver(pf, DB);
  assert(pontofalas_consultar(pf).estado == PF_NADA);
  assert(!strcmp(pontofalas_motivo(PF_PRAZO), "deadline"));
  pontofalas_destruir(pf);
  puts("recusas: ok");
}

static void apaga(void) {
  PontoFalas *pf = novo();
  const char *t[] = { "Outro", "Titulo", "Titulo" }, *e[] = { "s1e2", "s1e3", "s1e2" };
  int perfil[] = { 1, 1, 2 };
  for (int i = 0; i < 4; i++) {
    pontofalas_contexto(pf, "Titulo", "s1e2", 1);
    tocar(pf, URL_A);
    if (i < 3) pontofalas_contexto(pf, t[i], e[i], perfil[i]);
    else pontofalas_limpar(pf);             // encerrar sem troca
    assert(!pontofalas_tem_linha(pf, 0) && !pontofalas_tem_linha(pf, 1));
  }
  // troca em curso + outro titulo: nada volta
  pontofalas_contexto(pf, "Titulo", "s1e2", 1);
  tocar(pf, URL_A);
  trava(); segurarConta = 1; contaParada = 0; solta();
  pontofalas_trocar(pf, 0, P, DA, NULL, 0); pontofalas_ler_nova(pf, URL_B, NULL, 0); pontofalas_resolver(pf, DB);
  esperarLinha(pf, 0);
  assert(pontofalas_consultar(pf).estado == PF_ESPERANDO);
  pontofalas_contexto(pf, "Titulo", "s1e3", 1);
  trava(); segurarConta = 0; solta();
  while (pontofalas_calculando(pf)) dormir(1);
  assert(pontofalas_consultar(pf).estado == PF_NADA);
  pontofalas_destruir(pf);
  puts("apaga: ok");
}

// Segura a conta depois do alinhamento, com a resposta a caminho.
static void ateAConta(PontoFalas *pf, double db) {
  trava(); segurarConta = 1; contaParada = 0; solta();
  pontofalas_trocar(pf, 0, P, DA, NULL, 0); pontofalas_ler_nova(pf, URL_B, NULL, 0); pontofalas_resolver(pf, db);
  double t = real();
  for (;;) {
    assert(pontofalas_consultar(pf).estado == PF_ESPERANDO);
    trava(); int parada = contaParada; solta();
    if (parada) break;
    assert(real() - t < 10000);
    dormir(1);
  }
}
static void soltarConta(PontoFalas *pf) {
  trava(); segurarConta = 0; solta();
  double t = real();
  while (pontofalas_calculando(pf)) { assert(real() - t < 10000); dormir(1); }
}
static void prazoECorrida(void) {
  PontoFalas *pf = novo();
  // resposta pronta, mas o prazo venceu: fora. Cabe = 4 s.
  tocar(pf, URL_A); ateAConta(pf, DB); soltarConta(pf);
  relogio += 3999; PontoFalasSaida s = pontofalas_consultar(pf);
  assert(s.estado == PF_CASOU);
  pontofalas_limpar(pf); tocar(pf, URL_A); ateAConta(pf, DB); soltarConta(pf);
  relogio += 4000; s = pontofalas_consultar(pf);
  assert(s.estado == PF_NAO_CASOU && s.motivo == PF_PRAZO && s.cabe);
  assert(pontofalas_consultar(pf).estado == PF_NADA);
  // nao cabe = 8 s
  pontofalas_limpar(pf); tocar(pf, URL_A); ateAConta(pf, P - 60);
  relogio += 7999; assert(pontofalas_consultar(pf).estado == PF_ESPERANDO);
  relogio += 1; s = pontofalas_consultar(pf);
  assert(s.motivo == PF_PRAZO && !s.cabe);
  soltarConta(pf);
  assert(pontofalas_consultar(pf).estado == PF_NADA);
  // cancelar (busca, pausa, Voltar) com a conta no meio e com ela pronta
  for (int pronta = 0; pronta < 2; pronta++) {
    pontofalas_limpar(pf); tocar(pf, URL_A); ateAConta(pf, DB);
    if (pronta) soltarConta(pf);
    int antes = linhas;
    pontofalas_cancelar(pf);
    assert(linhas == antes + 1 && strstr(registro, "reason=cancelled"));
    if (!pronta) soltarConta(pf);
    assert(pontofalas_consultar(pf).estado == PF_NADA && linhas == antes + 1);
    assert(pontofalas_tem_linha(pf, 0));                  // a leitura fica
  }
  // outra troca com a resposta velha pronta: so a nova vale
  pontofalas_limpar(pf); tocar(pf, URL_A); ateAConta(pf, DB); soltarConta(pf);
  s = trocarPara(pf, URL_C, 0, P, DB, DC);
  assert(s.estado == PF_CASOU && fabs(s.destino - (P + 88)) < .5);
  // a resposta da troca velha chega DEPOIS de a nova ja estar esperando
  pontofalas_limpar(pf); tocar(pf, URL_A); ateAConta(pf, DB);
  trava(); surda = 1; solta();
  pontofalas_trocar(pf, 0, P, DA, NULL, 0); pontofalas_ler_nova(pf, URL_C, NULL, 0); pontofalas_resolver(pf, DC);
  esperarLinha(pf, 0);
  assert(pontofalas_consultar(pf).estado == PF_ESPERANDO);    // conta nova na fila
  trava(); atrasoConta = 300; segurarConta = 0; solta();
  s = esperar(pf);
  assert(s.estado == PF_CASOU && fabs(s.destino - (P + 88)) < .5);
  trava(); atrasoConta = surda = 0; solta();
  // cancelar entre a resposta e a consulta, em momentos sorteados
  int casou = 0, nada = 0;
  for (int i = 0; i < 60; i++) {
    pontofalas_limpar(pf); tocar(pf, URL_A);
    pontofalas_trocar(pf, 0, P, DA, NULL, 0); pontofalas_ler_nova(pf, URL_B, NULL, 0); pontofalas_resolver(pf, DB);
    int voltas = (i % 30) * (i % 30);       // de 0 a ~1 s
    s = pontofalas_consultar(pf);
    while (s.estado == PF_ESPERANDO && voltas-- > 0) { dormir(1); s = pontofalas_consultar(pf); }
    if (s.estado == PF_ESPERANDO) { pontofalas_cancelar(pf); dormir(i % 7); assert(pontofalas_consultar(pf).estado == PF_NADA); nada++; }
    else { assert(s.estado == PF_CASOU); casou++; }
  }
  assert(nada > 0 && casou > 0);
  printf("prazo e corrida: ok (casou %d, cancelado %d)\n", casou, nada);
  // destruir no meio da conta nao prende o laco
  pontofalas_limpar(pf); tocar(pf, URL_A); ateAConta(pf, DB);
  double t = real();
  pontofalas_destruir(pf);
  assert(real() - t < 500);
  trava(); segurarConta = 0; solta();
  puts("destruir na conta: ok");
}

static void pausaDaLeitura(void) {
  PontoFalas *pf = novo();
  trava(); segurarRede = 1; redeParada = 0; solta();
  passo(pf, URL_A, 1, 0, 30, 0); relogio += 20000; passo(pf, URL_A, 1, 0, 30, 0);
  double t = real();
  for (;;) { trava(); int x = redeParada; solta(); if (x) break; assert(real() - t < 10000); dormir(1); }
  // pausado com o primeiro pedido no ar: os seguintes esperam
  passo(pf, URL_A, 1, 1, 30, 0);
  trava(); segurarRede = 0; solta();
  dormir(400);
  assert(nPedidos() == 1 && legref_em_rede() == 1);
  // nao fica pausado sem fim: cancela e tenta mais uma vez
  relogio += 30000; passo(pf, URL_A, 1, 1, 30, 0);
  t = real();
  while (legref_em_rede()) { assert(real() - t < 10000); dormir(1); }
  assert(!pontofalas_tem_linha(pf, 0) && nPedidos() == 1);
  passo(pf, URL_A, 1, 0, 30, 0); relogio += 20000; passo(pf, URL_A, 1, 0, 30, 0);
  passo(pf, URL_A, 1, 0, 2, 0);                         // buffer curto pausa tambem
  dormir(300);
  int antes = nPedidos();
  relogio += 30000; passo(pf, URL_A, 1, 0, 2, 0);
  t = real();
  while (legref_em_rede()) { assert(real() - t < 10000); dormir(1); }
  passo(pf, URL_A, 1, 0, 30, 0); relogio += 20000; passo(pf, URL_A, 1, 0, 30, 0); dormir(100);
  assert(!pontofalas_tem_linha(pf, 0) && nPedidos() == antes);   // acabaram as duas
  // virou conexao unica com a leitura no ar: ela para, e nao recomeca
  pontofalas_limpar(pf);
  trava(); segurarRede = 1; redeParada = 0; solta();
  passo(pf, URL_A, 1, 0, 30, 0); relogio += 20000; passo(pf, URL_A, 1, 0, 30, 0);
  t = real();
  for (;;) { trava(); int x = redeParada; solta(); if (x) break; assert(real() - t < 10000); dormir(1); }
  passo(pf, URL_A, 1, 0, 30, PF_CONEXAO_UNICA);
  t = real();
  while (legref_em_rede()) { assert(real() - t < 10000); dormir(1); }
  trava(); segurarRede = 0; solta();
  antes = nPedidos();
  relogio += 20000; passo(pf, URL_A, 1, 0, 30, PF_CONEXAO_UNICA); dormir(50);
  assert(!pontofalas_tem_linha(pf, 0) && nPedidos() == antes);
  // a leitura da fonte nova nao pausa pelo buffer ainda vazio
  pontofalas_limpar(pf); tocar(pf, URL_A);
  pontofalas_trocar(pf, 0, P, DA, NULL, 0); pontofalas_ler_nova(pf, URL_B, NULL, 0);
  passo(pf, URL_B, 0, 0, 0, 0);
  esperarLinha(pf, 0);
  // pausada pela busca da abertura: resolver solta, mesmo sem outro passo
  pontofalas_limpar(pf); tocar(pf, URL_A);
  pontofalas_trocar(pf, 0, P, DA, NULL, 0); pontofalas_ler_nova(pf, URL_B, NULL, 0);
  passo(pf, URL_B, 0, 1, 0, 0);
  pontofalas_resolver(pf, DB);
  assert(esperar(pf).estado == PF_CASOU);
  pontofalas_destruir(pf);
  puts("pausa da leitura: ok");
}

static LegendaDocumento *externaDeA(double desvio) {
  LegendaCue *v = calloc((size_t)nFalas, sizeof *v); assert(v);
  for (int i = 0; i < nFalas; i++) {
    v[i].inicio = ini[i] + desvio; v[i].fim = v[i].inicio + dur[i]; v[i].cor = -1; v[i].posX = v[i].posY = -1; v[i].ordem = i;
    snprintf(v[i].texto, sizeof v[i].texto, "frase %d de teste", i);
  }
  LegendaDocumentoInfo info = { .sessao = 999, .flags = LEGENDA_DOC_COMPLETO };
  snprintf(info.idioma, sizeof info.idioma, "pt");
  LegendaDocumento *d = legenda_documento_de_cues(v, nFalas, &info);
  free(v); assert(d); return d;
}
static void externa(void) {
  PontoFalas *pf = novo();
  // sem linha do indice: a externa entra, com o ponto NELA (3 s adiantada)
  pontofalas_trocar(pf, 0, P, DA, externaDeA(3), P + 3);
  pontofalas_ler_nova(pf, URL_B, NULL, 0); pontofalas_resolver(pf, DB);
  PontoFalasSaida s = esperar(pf);
  assert(s.estado == PF_CASOU && fabs(s.destino - (P + 38)) < .5 && s.mudou && strstr(registro, "source=external"));
  // com linha do indice, a externa (errada de proposito) nao e usada
  pontofalas_limpar(pf); tocar(pf, URL_A);
  pontofalas_trocar(pf, 0, P, DA, externaDeA(300), P);
  pontofalas_ler_nova(pf, URL_B, NULL, 0); pontofalas_resolver(pf, DB);
  s = esperar(pf);
  assert(s.estado == PF_CASOU && fabs(s.destino - (P + 38)) < .5 && strstr(registro, "source=index"));
  // referencia entregue e sempre solta, mesmo na recusa
  pontofalas_trocar(pf, PF_CANAL, P, DA, externaDeA(0), P);
  pontofalas_trocar(pf, PF_RENOVACAO, P, DA, externaDeA(0), P);
  pontofalas_destruir(pf);
  pontofalas_trocar(NULL, 0, P, DA, externaDeA(0), P);
  pontofalas_destruir(NULL);
  puts("externa: ok");
}

// P3 da #1754: cancelar e teto valem tambem depois do ultimo alinhamento.
static int cancelado;
static int quer(void *u) { (void)u; trava(); int x = cancelado; solta(); return x; }
static void *cancelarDepois(void *u) {
  (void)u;
  for (;;) {
    trava();
    if (contaParada) { cancelado = 1; segurarConta = 0; solta(); return NULL; }
    solta();
    dormir(1);
  }
}
static void depoisDoAlinhamento(void) {
  PontoFalas *pf = novo();
  LegendaDocumento *a = externaDeA(0), *b = externaDeA(40);
  PontoLegPedido p = { .antiga = a, .nova = b, .ponto = P, .durAntiga = DA, .durNova = DB, .orcamentoMs = 60000, .cancelar = quer };
  assert(pontoleg_achar(&p).aceito);
  // o teto estoura depois do alinhamento
  trava(); atrasoConta = 5100; solta();
  p.orcamentoMs = 5000;
  PontoLegResultado r = pontoleg_achar(&p);
  assert(!r.aceito && r.motivo == PONTOLEG_PRAZO);
  // o cancelamento chega depois do alinhamento: a porta solta sozinha ao
  // cancelar, entao quem cancela e um segundo fio
  trava(); atrasoConta = 0; segurarConta = 1; contaParada = 0; solta();
  p.orcamentoMs = 60000;
  pthread_t t;
  assert(!pthread_create(&t, NULL, cancelarDepois, NULL));
  r = pontoleg_achar(&p);
  pthread_join(t, NULL);
  assert(!r.aceito && r.motivo == PONTOLEG_CANCELADO);
  cancelado = 0;
  legenda_documento_liberar(a); legenda_documento_liberar(b);
  pontofalas_destruir(pf);
  puts("depois do alinhamento: ok");
}
int main(void) {
  setvbuf(stdout, NULL, _IOLBF, 0);
  filme();
  A = mkv(0); C = mkv(90);
  gravaEscala = 0; B = mkv(40); gravaEscala = 1;   // sem TimestampScale vale 1 ms
  ritmo = PAL; D = mkv(0); ritmo = 1;
  for (int i = nFalas / 2; i < nFalas; i++) if (ini[i] > 3000) { P = ini[i] + .5; break; }
  casaEChega();
  sequencia();
  recusas();
  apaga();
  prazoECorrida();
  pausaDaLeitura();
  externa();
  depoisDoAlinhamento();
  free(A.p); free(B.p); free(C.p); free(D.p);
  return 0;
}
