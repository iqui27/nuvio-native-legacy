// O PONTO PELA LEGENDA dentro do player: player.c de verdade (ramo Android, ou o
// da LG com -DTESTE_WEBOS, ou o da Samsung com -DTESTE_TPK),
// pontofalas/legref/pontoleg de verdade; video, leitor HTTP e relogio falsos.
#ifdef TESTE_WEBOS
#define NV_WEBOS 1
#elif defined(TESTE_TPK)
#define NV_TPK 1
#else
#define NV_ANDROID 1
#endif
#include "pontofalas.h"
#include "legref.h"
#include "juntos.h"
#include "partes.h"
#include "xtream.h"
#include <stdio.h>
static PontoFalas *teste_criar(const PontoFalasCfg *cfg);
#define pontofalas_criar(cfg) teste_criar(cfg)
#define legref_disponivel() 1
#define juntos_no_player teste_sala
#define partes_sessao_de teste_partes
#define xtream_url_limitada teste_limitada
#define home_registrar_retorno teste_retorno
#define legsync_externa_aceita teste_externa
#define servidores_reproducao_tick teste_servidor
int teste_sala(void);
int teste_partes(const char *alvo);
int teste_limitada(const char *url);
void teste_retorno(int indice, double pos, double dur);
LegendaDocumento *teste_externa(void);
void teste_servidor(const char *url, double pos, double dur, int tocando);
#ifndef PLAYER_C
#define PLAYER_C "../src/player.c"
#endif
#include PLAYER_C
#undef pontofalas_criar
#include "catalogo.h"
#include "companion.h"
#include "equipamentos.h"
#include "progresso.h"
#include "linguas.h"
#include <assert.h>
#include <math.h>
#include <pthread.h>
#include <unistd.h>

static int emSala, emPartes, limitada, retornos, externo, servidor;
static LegendaDocumento *externa;
LegendaDocumento *teste_externa(void) { return legenda_documento_reter(externa); }
void teste_servidor(const char *url, double pos, double dur, int t) { (void)url; (void)pos; (void)dur; (void)t; servidor++; }
int teste_sala(void) { return emSala; }
int teste_partes(const char *alvo) { (void)alvo; return emPartes; }
int teste_limitada(const char *url) { (void)url; return limitada; }
void teste_retorno(int indice, double pos, double dur) { (void)indice; (void)pos; (void)dur; retornos++; }
int video_quadro_visto(void) { return video_pronto(); }
int extplayer_tentar(const char *url, const char *title, int anime, void (*internal)(const char *), void (*exit_player)(void)) {
  (void)url; (void)title; (void)anime; (void)internal; (void)exit_player; return externo;
}

static int buscas, ativo, pronto, tocandoV, ack;
static double posicao, duracao = 6000, inicio;
static char fonte[4096];
const char *video_erro_texto(void) { return ""; }
int video_tocar_retomada(const char *url, double pos, double pct) {
  (void)pct; inicio = pos; posicao = pos; ativo = tocandoV = 1; pronto = 0; ack = 0;
  snprintf(fonte, sizeof fonte, "%s", url); return 1;
}
int video_tocar_posicao(const char *url, double pos) { return video_tocar_retomada(url, pos, 0); }
int video_tocar(const char *url) { return video_tocar_posicao(url, 0); }
int video_retomada_inicial_estado(void) { return ack; }
void video_parar(void) { ativo = pronto = tocandoV = 0; fonte[0] = 0; }
void video_pausar(int p) { tocandoV = !p; }
void video_buscar(double pos) { buscas++; posicao = pos; }
int video_pausa_confirmada(void) { return ativo && pronto && !tocandoV; }
int video_tocando(void) { return tocandoV; }
int video_pronto(void) { return pronto; }
int video_superficie_estavel(void) { return 1; }
int video_ativo(void) { return ativo; }
int video_falhou(void) { return 0; }
int video_conflito_recurso(void) { return 0; }
double video_pos(void) { return posicao; }
double video_duracao(void) { return duracao; }
const char *video_url_atual(void) { return fonte; }

#ifdef TESTE_WEBOS
int video_decoder_dimensoes(int *l, int *a) { (void)l; (void)a; return 0; }
int video_webos_avancou(void) { return tocandoV; }
int video_webos_retomando(void) { return 0; }
int video_webos_retomada_evento(void) { return 0; }
int video_webos_fundo(double alvo, const char *porque) { (void)alvo; (void)porque; tocandoV = 0; return 1; }
void video_webos_voltou(const char *porque) { (void)porque; }
#endif

#ifdef TESTE_TPK
int video_tpk_aviso_busca(void) { return 0; }
int video_tpk_reconexao_preparo(void) { return 0; }
unsigned video_tpk_seek_segurado_ms(void) { return 0; }
int video_busca_em_voo(void) { return 0; }
int video_tpk_retomada_aguarda_start(void) { return 0; }
int video_tpk_capa(void) { return 0; }
int video_tpk_convertendo(void) { return 0; }
int video_tpk_avancou(void) { return tocandoV; }
int video_pos_incerta(void) { return 0; }
int video_tpk_queimada(void) { return -1; }
int video_tpk_cor(int *m, int *f, int *h) { (void)m; (void)f; (void)h; return 0; }
int video_tpk_retomada_evento(void) { return 0; }
void video_tpk_tela_publicar(int tela) { (void)tela; }
unsigned video_busca_falhas(void) { return 0; }
int video_tpk_busca_tv(void) { return 0; }
int video_tpk_fundo(double alvo) { (void)alvo; tocandoV = 0; return 1; }
#endif

static pthread_mutex_t M = PTHREAD_MUTEX_INITIALIZER;
static void trava(void) { pthread_mutex_lock(&M); }
static void solta(void) { pthread_mutex_unlock(&M); }
static void dormir(int ms) { usleep((useconds_t)ms * 1000); }

// --- MKV ---------------------------------------------------------------------
typedef struct { unsigned char *p; long n, cap; } Buf;
static void por(Buf *b, const void *d, long n) {
  if (b->n + n > b->cap) { b->cap = (b->n + n) * 2; b->p = realloc(b->p, (size_t)b->cap); assert(b->p); }
  memcpy(b->p + b->n, d, (size_t)n); b->n += n;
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
// O MKV de uma fonte: o mesmo filme com `atraso` segundos.
static Buf mkv(double atraso) {
  Buf tr = { 0 }, te = { 0 }, cues = { 0 }, cp = { 0 }, pos = { 0 }, seg = { 0 }, sk = { 0 }, s1 = { 0 }, f = { 0 };
  num(&te, 0xD7, 1); num(&te, 0x83, 0x11); elem(&te, 0x86, "S_TEXT/UTF8", 11); elem(&te, 0x22B59C, "eng", 3);
  junta(&tr, 0xAE, &te);
  for (int i = 0; i < nFalas; i++) {
    num(&cp, 0xB3, (unsigned long long)((ini[i] + atraso) * 1000 + .5));
    num(&pos, 0xF7, 1); num(&pos, 0xF1, 1000); num(&pos, 0xF0, 0); num(&pos, 0xB2, (unsigned long long)(dur[i] * 1000 + .5));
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

// --- leitor e relogio falsos -------------------------------------------------
static Buf A, B, C;                    // +0, +40, +90 s; D = os mesmos tempos de A
static int pedidos, segurarRede, criados;
static unsigned char *ler(void *u, const char *url, long long i, long n, long *tam, int *status,
                          int (*parar)(void *), void *pu) {
  (void)u;
  trava(); pedidos++;
  while (segurarRede) { solta(); if (parar(pu)) return NULL; dormir(1); trava(); }
  solta();
  const Buf *f = strstr(url, "/A") || strstr(url, "/D") ? &A : strstr(url, "/B") ? &B : strstr(url, "/C") ? &C : NULL;
  *status = 0; *tam = 0;
  if (!f || i >= f->n) return NULL;
  if (i + n > f->n) n = (long)(f->n - i);
  unsigned char *r = malloc((size_t)n); assert(r);
  memcpy(r, f->p + i, (size_t)n);
  *tam = n; *status = 206;
  return r;
}
static void segurar(int v) { trava(); segurarRede = v; solta(); }
static int nPedidos(void) { trava(); int n = pedidos; solta(); return n; }
static unsigned long long relogio = 1000;
static unsigned long long agoraMs(void *u) { (void)u; return relogio; }
static PontoFalas *teste_criar(const PontoFalasCfg *cfg) {
  (void)cfg;
  PontoFalasCfg c = { .ler = ler, .agoraMs = agoraMs };
  criados++;
  return pontofalas_criar(&c);
}

#define U(x) "http://example.invalid/" x
static double P;                       // um ponto no meio de um dialogo
static void quadro(void) { player_atualizar(.016f, SDL_GetTicks()); }
static void quadros(int ms) { for (int i = 0; i < ms / 5; i++) { quadro(); dormir(5); } }
static void abrir(const char *id, const char *tipo, int t, int e) {
  CatItem c = {0};
  player_encerrar();
  SDL_Delay(300);   // o fio do "Continuar assistindo" (player_android_retomada.c)
  snprintf(c.imdb, sizeof c.imdb, "%s", id);
  snprintf(c.titulo, sizeof c.titulo, "Fixture");
  snprintf(c.tipo, sizeof c.tipo, "%s", tipo);
  c.temporada = t; c.episodio = e;
  cat_definir(&c, 1);
  player_abrir(0, NULL); player_definir_episodio(t, e);
  emSala = emPartes = limitada = 0; segurar(0);
  toastTexto[0] = 0; duracao = 6000;
}
// A fonte A abre, o filme chega a P e toca 20 s estaveis; a linha chega.
static void tocarA(const char *url, int esperaLinha) {
  player_definir_fonte(url); pronto = 1; ack = 1; quadro(); quadro();
  assert(retomadaAplicada);
  posicao = P;
  quadro(); relogio += 20000; quadro();
  if (!esperaLinha) { quadros(100); return; }
  Uint32 t0 = SDL_GetTicks();
  while (!pontofalas_tem_linha(pfalas, 0)) { assert(SDL_GetTicks() - t0 < 10000); dormir(2); quadro(); }
}
// A troca como app.c faz: ponto, parar, duracao nova, abrir, pronto.
static void trocar(const char *url, double durNova) {
  player_definir_retomada_fonte(player_retomada_fonte_pendente() >= 0 ? player_retomada_fonte_pendente() : posicao);
  player_voltar_a_esperar();
  duracao = durNova; buscas = 0; toastTexto[0] = 0;
  player_definir_fonte(url);
  pronto = 1; ack = 1; quadro();
}
static void resolver(void) {
  Uint32 t0 = SDL_GetTicks();
  while (!retomadaAplicada) { assert(SDL_GetTicks() - t0 < 10000); dormir(2); quadro(); }
}
#define CURTA (P - 100)
static const char *AVISO_CENA = "Continuando da mesma fala";
static const char *AVISO_CURTA = "Esta fonte é mais curta. Começando do início, com seu progresso guardado.";
static int aviso(const char *t) { return !strcmp(toastTexto, i18n(t)); }
static int semAvisoNovo(void) { return !aviso(AVISO_CENA) && !aviso(AVISO_CURTA); }

static void desligado(void) {
  abrir("pl-off", "movie", 0, 0);
  player_definir_fonte(U("A")); pronto = 1; ack = 1; quadro(); posicao = P;
  quadro(); relogio += 20000; quadros(100);
  trocar(U("B"), 6040);
  assert(retomadaAplicada && tocandoV && inicio == P && buscas == 0 && semAvisoNovo());
  trocar(U("B2"), CURTA); quadros(50);
  assert(buscas == 1 && posicao == 0 && pontoRecusado && semAvisoNovo());
  assert(criados == 0 && nPedidos() == 0 && !pfalas);
  puts("ok desligado de fabrica: mesmo segundo, fonte curta como antes, sem leitura nem aviso");
}

static void casamentos(void) {
  abrir("pl-casa", "movie", 0, 0); tocarA(U("A"), 1);
  assert(nPedidos() >= 2);
  trocar(U("B"), 6040); assert(inicio == P);
  resolver(); quadros(30);
  assert(buscas == 1 && fabs(posicao - (P + 38)) < .6 && tocandoV && !pontoRecusado && aviso(AVISO_CENA));
  puts("ok casou com mudanca: uma busca no destino e o aviso");

  abrir("pl-igual", "movie", 0, 0); tocarA(U("A"), 1);
  trocar(U("D"), 6040); resolver(); quadros(30);
  assert(buscas == 0 && posicao == P && tocandoV && semAvisoNovo());
  puts("ok casou sem mudanca: segue no mesmo segundo, sem aviso");

  abrir("pl-nao", "movie", 0, 0); tocarA(U("A"), 1);
  trocar(U("N"), 6040); resolver(); quadros(30);
  assert(buscas == 0 && posicao == P && tocandoV && semAvisoNovo());
  puts("ok nao casou e cabe: como hoje");

  abrir("pl-curta", "movie", 0, 0); tocarA(U("A"), 1);
  trocar(U("N"), CURTA); resolver(); quadros(30);
  assert(buscas == 1 && posicao == 0 && pontoRecusado && tocandoV && aviso(AVISO_CURTA));
  puts("ok nao casou e nao cabe: inicio, progresso protegido e o aviso");
}

static void prazos(void) {
  for (int fora = 0; fora < 2; fora++) {
    unsigned prazo = fora ? 8000 : 4000;
    abrir(fora ? "pl-8" : "pl-4", "movie", 0, 0); tocarA(U("A"), 1);
    segurar(1);
    trocar(U("B"), fora ? CURTA : 6040);
    assert(pfSegurando && !tocandoV && !retomadaAplicada && player_retomada_fonte_pendente() == P);
    relogio += prazo - 1; quadros(30);
    assert(pfSegurando && !tocandoV && buscas == 0 && !toastTexto[0]);
    // a espera nao grava a posicao provisoria
    assistidoSeg = 100; posSeg = 5.0f; parcialPos = -1.0;
    gravarProgressoParcial(1, "teste");
    assert(parcialPos < 0.0);
    relogio += 1; quadros(30);
    assert(!pfSegurando && retomadaAplicada && tocandoV);
    if (fora) assert(buscas == 1 && posicao == 0 && pontoRecusado && aviso(AVISO_CURTA));
    else assert(buscas == 0 && posicao == P && semAvisoNovo());
    int n = buscas; segurar(0); quadros(100);
    assert(buscas == n && !aviso(AVISO_CENA));
  }
  puts("ok prazos de 4 s e 8 s; resposta tardia nao salta");
}

static void espera(const char *id) {
  abrir(id, "movie", 0, 0); tocarA(U("A"), 1);
  segurar(1); trocar(U("B"), 6040);
  assert(pfSegurando && !tocandoV);
}

static void interrupcoes(void) {
  espera("pl-busca");
  buscarUsuario(100.0);
  assert(!pfSegurando && !pfTroca && retomadaAplicada && tocandoV && buscas == 1 && posicao == 100);
  segurar(0); quadros(150); assert(buscas == 1 && semAvisoNovo());
  puts("ok busca na espera vence e nada salta depois");

  espera("pl-scrub");
  posicao = 0;   // o pipeline ainda no comeco
  iniciarSalto(0);
  assert(!pfSegurando && scrubInicio == P && posSeg == (float)P && scrubTocava);
  scrubbing = 0;
  puts("ok avanco na espera parte do ponto que ia ser aplicado");

  // Busca desfeita (Voltar) ou de volta ao inicio: o ponto ainda e devido.
  for (int volta = 0; volta < 2; volta++) for (int aplicou = 0; aplicou < 2; aplicou++) {
    espera(volta ? "pl-volta-inicio" : "pl-desiste");
    posicao = aplicou ? P : 0; ack = aplicou ? 1 : -1;
    iniciarSalto(0); scrubUltimo = SDL_GetTicks(); quadro();
    assert(scrubbing && buscas == 0 && posSeg == (float)P);
    if (volta) terminarSaltoEm(0); else cancelarSalto();
    assert(!scrubbing);
    segurar(0); quadros(100);
    assert(retomadaAplicada && tocandoV && buscas == !aplicou && posicao == P && semAvisoNovo());
  }
  // Com destino, a busca da pessoa e a unica.
  espera("pl-destino"); posicao = 0; ack = -1;
  iniciarSalto(0); posSeg = (float)(P + 300); terminarSaltoEm(0);
  segurar(0); quadros(100);
  assert(buscas == 1 && fabs(posicao - (P + 300)) < 15 && retomadaAplicada);
  // O ponto nao cabe: desistir da busca comeca do inicio, protegido e com aviso.
  abrir("pl-desiste-curta", "movie", 0, 0); tocarA(U("A"), 1);
  segurar(1); trocar(U("B"), CURTA); assert(pfSegurando);
  iniciarSalto(0); cancelarSalto(); segurar(0); quadros(100);
  assert(buscas == 1 && posicao == 0 && pontoRecusado && tocandoV && aviso(AVISO_CURTA));
  puts("ok busca desfeita na espera devolve o ponto");

  // A fonte cai com a busca ainda aberta: o ponto continua sendo o da troca.
  espera("pl-queda-busca"); posicao = 0; ack = -1;
  iniciarSalto(0); scrubUltimo = SDL_GetTicks(); quadro();
  assert(scrubbing && player_retomada_fonte_pendente() == P);
  cancelarSalto();
  trocar(U("C"), 6090); segurar(0); resolver(); quadros(30);
  assert(inicio == P && buscas == 1 && fabs(posicao - (P + 88)) < .6 && aviso(AVISO_CENA));
  puts("ok queda com a busca aberta nao perde o ponto");

  // Nova busca no mesmo quadro em que a espera acabou: parte do ponto e vence.
  for (int i = 0; i < 3; i++) {
    espera("pl-de-novo"); posicao = 0; ack = -1;
    if (i == 0) { iniciarSalto(0); cancelarSalto(); }
    else if (i == 1) player_pausar(1);
    else alternarTocando();
    assert(!retomadaAplicada);
    iniciarSalto(0); assert(scrubInicio == P && posSeg == (float)P);
    cancelarSalto(); assert(!retomadaAplicada);
    buscarUsuario(100.0);
    segurar(0); quadros(100);
    assert(buscas == 1 && posicao == 100 && retomadaAplicada && tocandoV == (i != 1));
  }
  puts("ok busca logo depois da espera parte do ponto e vence");

  espera("pl-pausa");
  player_pausar(0); assert(pfSegurando && !tocandoV);   // ja vai tocar sozinho
  player_pausar(1);
  quadros(150);
  assert(!pfSegurando && !pfTroca && !tocandoV && pausaPessoa && retomadaAplicada && buscas == 0 && posicao == P);
  segurar(0); quadros(100); assert(buscas == 0 && !tocandoV && semAvisoNovo());
  puts("ok pausa do app na espera: fica pausado no mesmo segundo");

  espera("pl-play");
  alternarTocando(); assert(!pfSegurando && tocandoV && tocando && !pausaPessoa);
  segurar(0); quadros(100);
  assert(retomadaAplicada && tocandoV && buscas == 0 && posicao == P && semAvisoNovo());
  puts("ok Play na espera toca ja, no mesmo segundo");

  espera("pl-voltar");
  posSeg = 5.0f; assistidoSeg = 100; retornos = 0;
  player_encerrar();
  assert(!pfSegurando && !pfTroca && retornos == 0 && !pfUrl[0]);
  segurar(0); dormir(100); assert(!pontofalas_tem_linha(pfalas, 0) && !pontofalas_tem_linha(pfalas, 1));
  puts("ok Voltar na espera: sem progresso provisorio e sem linha guardada");

  espera("pl-queda");
  assert(player_retomada_fonte_pendente() == P);
  trocar(U("C"), 6090); segurar(0); resolver(); quadros(30);
  assert(buscas == 1 && fabs(posicao - (P + 88)) < .6 && aviso(AVISO_CENA));
  puts("ok segunda queda na espera: vale a linha da anterior");
}

static int celularTocando(void) {
  struct { int tocando; } st = { -1 };
#include "estado.inc"
  return st.tocando;
}
static void celular(int tipo) {
  CompCmd c = { .tipo = tipo }, *cmd = &c;
  switch (cmd->tipo) {
#include "cmd.inc"
  default: break;
  }
}

// O teste de audio de Ajustes > Equipamentos, como esta em ajustes_r2_equip.inc.
enum { EQ_MOD_NENHUMA, EQ_MOD_TESTE };
static EquipEstado eqEst;
static int eqModal, eqModalFoco;
#include "equip.inc"
static void testeAudio(void) {
  espera("pl-teste-audio");
  eqAbrirTesteModal((EquipTesteTipo)0);
  segurar(0); quadros(150);
  assert(!tocandoV && !player_vai_tocar() && retomadaAplicada && posicao == P && buscas == 0);
  eqModalFechar();
  assert(tocandoV && posicao == P);
  // Pausado pela pessoa antes do teste: continua pausado depois dele.
  player_pausar(1);
  eqAbrirTesteModal((EquipTesteTipo)0); eqModalFechar();
  assert(!tocandoV);
  puts("ok teste de audio na espera segura o filme e devolve tocando");
}

static void espera2(void) {
  espera("pl-celular-pausa");
  assert(player_pausado() && player_vai_tocar() && celularTocando() == 1);
  celular(COMP_CMD_PAUSA);
  assert(!player_vai_tocar() && celularTocando() == 0);
  segurar(0); quadros(150);
  assert(!tocandoV && pausaPessoa && retomadaAplicada && posicao == P && buscas == 0);
  celular(COMP_CMD_PAUSA); assert(!tocandoV);
  celular(COMP_CMD_PLAY); assert(tocandoV && player_vai_tocar());
  celular(COMP_CMD_PAUSA); assert(!tocandoV && !player_vai_tocar());
  espera("pl-celular-play");
  celular(COMP_CMD_PLAY); assert(tocandoV && !pfSegurando);
  segurar(0);
  puts("ok pausa e Play do celular valem na espera");

  // A ordem de pausa se perde na abertura (o play chega depois dela).
  espera("pl-repausa");
  servidor = 0; tocandoV = 1; quadro();
  assert(pfSegurando && !tocandoV && !servidor);
  puts("ok play atrasado na espera e pausado de novo, sem aviso ao servidor pessoal");

  // Na troca automatica a ilha de recuperacao engole teclas sem video.
  espera("pl-pausa-auto");
  recuperacao.ativa = 1;
  assert(recuperandoNaIlha());
  alternarTocando();
  assert(!pfSegurando && tocandoV && !pausaPessoa);
  recuperacao = (PlrRecuperacao){0};
  puts("ok Play vale na espera da troca automatica");

  // A leitura ja acabou quando a sala abre: o casamento nao pode buscar.
  espera("pl-sala-meio");
  segurar(0);
  for (Uint32 t0 = SDL_GetTicks(); !pontofalas_tem_linha(pfalas, 0); dormir(2)) assert(SDL_GetTicks() - t0 < 10000);
  emSala = 1; quadros(300);
  assert(!pfSegurando && !pfTroca && buscas == 0 && semAvisoNovo());
  puts("ok sala aberta na espera cancela");

  // O link renova durante a espera, sem passar por player_voltar_a_esperar.
  espera("pl-renova-meio");
  player_inicio_motivo(PM_REPETE); player_definir_retomada_fonte(P);
  player_definir_fonte(U("B-renovado")); pronto = 1; ack = 1; quadros(50);
  assert(!pfSegurando && tocandoV);
  puts("ok link renovado na espera nao fica preso");

  // A duracao chega depois do play, ja no ponto.
  abrir("pl-dur-tarde", "movie", 0, 0); tocarA(U("A"), 1);
  trocar(U("B"), 0); posicao = P + 2; quadro();
  assert(pfTroca);
  duracao = 6040; resolver(); quadros(30);
  assert(buscas == 1 && fabs(posicao - (P + 38)) < .6 && aviso(AVISO_CENA));
  abrir("pl-dur-nunca", "movie", 0, 0); tocarA(U("A"), 1);
  trocar(U("B"), 0); posicao = P + 6; quadro();
  assert(!pfTroca && !pfSegurando && buscas == 0);
  puts("ok duracao tardia compara; sem duracao desiste depois de 5 s");

  // Player externo: a fonte nova nem abre aqui.
  abrir("pl-externo", "movie", 0, 0); tocarA(U("A"), 1);
  int n = nPedidos();
  externo = 1; player_definir_retomada_fonte(P); player_voltar_a_esperar(); player_definir_fonte(U("B")); externo = 0;
  dormir(100);
#ifdef NV_ANDROID   // so o Android abre o player externo
  assert(!comVideo && nPedidos() == n && !pfUrl[0]);
  puts("ok player externo nao le");
#endif
  (void)n;

  // Sem indice na fonte antiga vale a externa aceita. O relogio dela parou 20 s
  // antes do ponto que o app vai retomar.
  LegendaCue *v = calloc((size_t)nFalas, sizeof *v); assert(v);
  for (int i = 0; i < nFalas; i++) { v[i].inicio = ini[i]; v[i].fim = ini[i] + dur[i]; v[i].cor = -1; v[i].posX = v[i].posY = -1; v[i].ordem = i;
    snprintf(v[i].texto, sizeof v[i].texto, "frase %d de teste", i); }
  LegendaDocumentoInfo info = { .sessao = 77, .flags = LEGENDA_DOC_COMPLETO };
  externa = legenda_documento_de_cues(v, nFalas, &info); free(v); assert(externa);
  abrir("pl-externa", "movie", 0, 0); tocarA(U("N"), 0);
  assert(!pontofalas_tem_linha(pfalas, 0));
  posicao = P - 20; quadro();
  player_voltar_a_esperar(); player_definir_retomada_fonte(P);
  duracao = 6040; buscas = 0; toastTexto[0] = 0;
  player_definir_fonte(U("B")); pronto = 1; ack = 1; quadro();
  resolver(); quadros(30);
  legenda_documento_liberar(externa); externa = NULL;
  assert(buscas == 1 && fabs(posicao - (P + 38)) < .6 && aviso(AVISO_CENA));
  puts("ok legenda externa aceita, medida no ponto que volta");
}

#ifndef NV_ANDROID
static void fundo(void) {
  espera("pl-fundo");
#ifdef TESTE_WEBOS
  player_webos_janela(1, "teste");
  assert(!pfSegurando && !pfTroca && !tocando);
  player_webos_janela(0, "teste");
#else
  player_ciclo_evento(SDL_APP_WILLENTERBACKGROUND);
  assert(!pfSegurando && !pfTroca && !tocando);
#endif
  segurar(0); relogio += 9000; quadros(4000);
  assert(!tocandoV && posicao == P && retomadaAplicada && semAvisoNovo());
  puts("ok app fora da tela na espera volta pausado");
}
#endif

static void aMao(void) {
  // Escolha na folha: a sessao fecha e reabre; o ponto vem do progresso salvo.
  abrir("pl-mao", "movie", 0, 0); tocarA(U("A"), 1);
  assistidoSeg = 100; posSeg = (float)P; buscas = 0;
  player_encerrar_fonte();
  SDL_Delay(300);
  player_abrir(0, NULL); player_definir_episodio(0, 0);
  duracao = 6040; toastTexto[0] = 0;
  player_definir_fonte(U("B")); pronto = 1; ack = 1; quadro(); resolver(); quadros(30);
  assert(buscas == 1 && fabs(posicao - (P + 38)) < .6 && tocandoV && aviso(AVISO_CENA));
  puts("ok escolha a mao (fecha e reabre) acha a mesma cena");

  // A cai, a reconexao da mesma fonte tambem, e entra a C.
  abrir("pl-reconecta", "movie", 0, 0); tocarA(U("A"), 1);
  player_definir_retomada_fonte(P); player_voltar_a_esperar();
  player_inicio_motivo(PM_REPETE); player_definir_fonte(U("A"));   // nunca fica pronta
  quadro();
  player_inicio_motivo(PM_FALHA); trocar(U("C"), 6090); resolver(); quadros(30);
  assert(buscas == 1 && fabs(posicao - (P + 88)) < .6 && aviso(AVISO_CENA));
  puts("ok reconexao que falha nao perde a linha da fonte que tocou");

  // B casou e tocou; cai, a reabertura dela tambem, e entra a C: o ponto e de B.
  abrir("pl-b-reabre", "movie", 0, 0); tocarA(U("A"), 1);
  trocar(U("B"), 6040); resolver(); quadros(30);
  assert(fabs(posicao - (P + 38)) < .6);
  player_definir_retomada_fonte(posicao); player_inicio_motivo(PM_REPETE); player_voltar_a_esperar();
  player_definir_fonte(U("B")); quadro();   // nunca fica pronta
  player_inicio_motivo(PM_FALHA); trocar(U("C"), 6090); resolver(); quadros(30);
  assert(buscas == 1 && fabs(posicao - (P + 88)) < 2.6 && aviso(AVISO_CENA));
  puts("ok reabertura da segunda fonte falha: compara com a linha dela");

  // A mesma fonte reaberta a mao cai antes de ter duracao: a de antes continua valendo.
  abrir("pl-reabre", "movie", 0, 0); tocarA(U("A"), 1);
  assistidoSeg = 100; posSeg = (float)P;
  player_encerrar_fonte();
  SDL_Delay(300);
  player_abrir(0, NULL); player_definir_episodio(0, 0);
  duracao = 0; player_definir_fonte(U("A")); quadro();   // o pipeline nunca diz a duracao
  assert(!duracaoReal);
  player_definir_retomada_fonte(P); player_inicio_motivo(PM_FALHA); player_voltar_a_esperar();
  duracao = 6090; buscas = 0; toastTexto[0] = 0;
  player_definir_fonte(U("C")); pronto = 1; ack = 1; quadro(); resolver(); quadros(30);
  assert(buscas == 1 && fabs(posicao - (P + 88)) < .6 && aviso(AVISO_CENA));
  puts("ok reabrir e cair antes da duracao nao perde a linha");
}

static void naoLe(void) {
  abrir("pl-serie", "series", 1, 1); tocarA(U("A"), 1);
  player_definir_retomada_fonte(P); player_voltar_a_esperar();
  player_definir_episodio(1, 2);
  int n = nPedidos(); buscas = 0; duracao = 6040; toastTexto[0] = 0;
  player_definir_fonte(U("B")); pronto = 1; ack = 1; quadro(); quadros(50);
  assert(!pfTroca && nPedidos() == n && buscas == 0 && semAvisoNovo());
  assert(!pontofalas_tem_linha(pfalas, 1));
  puts("ok episodio novo nao herda a linha nem compara");

  abrir("pl-renova", "movie", 0, 0); tocarA(U("A"), 1);
  n = nPedidos();
  player_inicio_motivo(PM_REPETE); trocar(U("A-renovado"), 6000);
  quadros(50); assert(!pfTroca && nPedidos() == n && buscas == 0 && pontofalas_tem_linha(pfalas, 0));
  player_inicio_motivo(PM_FALHA); trocar(U("A-renovado"), 6000);
  quadros(50); assert(!pfTroca && nPedidos() == n);
  puts("ok renovacao do link nao le de novo");

  const char *nomes[] = { "canal", "sala", "partes", "conexao unica", "p2p", "p2p na rede" };
  const char *hash = "http://192.168.0.9:11470/0123456789abcdef0123456789abcdef01234567/";
  char h1[96], h2[96]; snprintf(h1, sizeof h1, "%s1", hash); snprintf(h2, sizeof h2, "%s2", hash);
  assert(!pfP2p("http://example.invalid/0123456789abcdef0123456789abcdef01234567/1/f.mkv") && !pfP2p("http://a/1"));
  for (int i = 0; i < 6; i++) {
    abrir("pl-fora", i == 0 ? "channel" : "movie", 0, 0);
    emSala = i == 1; emPartes = i == 2; limitada = i == 3;
    n = nPedidos();
    tocarA(i == 5 ? h1 : i == 4 ? "http://127.0.0.1:9/A" : U("A"), 0);
    assert(nPedidos() == n);
    trocar(i == 5 ? h2 : i == 4 ? "http://127.0.0.1:9/B" : U("B"), 6040); quadros(50);
    assert(nPedidos() == n && !pfSegurando && buscas == 0 && semAvisoNovo());
    printf("ok %s nao le nem compara\n", nomes[i]);
  }
}

int main(void) {
  assert(SDL_Init(SDL_INIT_TIMER) == 0);
  dados_iniciar("");
  perfis_definir_ativo(1); ling_local_legenda("none");
  filme(); A = mkv(0); B = mkv(40); C = mkv(90);
  for (int i = 100; ; i++) if (ini[i] > 2000 && dur[i] > 2) { P = ini[i] + 1; break; }
  desligado();
  assert(dados_gravar("ponto_legenda", "1"));
  casamentos();
  prazos();
  interrupcoes();
  espera2();
  testeAudio();
#ifndef NV_ANDROID
  fundo();
#endif
  aMao();
  naoLe();
  player_encerrar();
  assert(criados == 1);
  SDL_Quit();
  puts("player ponto pela legenda: PASS");
}
