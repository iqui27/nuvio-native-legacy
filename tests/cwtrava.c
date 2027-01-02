// "CONTINUAR ASSISTINDO" REFEITA SEM SEGURAR A TRAVA DO CATALOGO.
//
// Medido na TCL em 23/12 ao sair do player: cat_trocar_continuar copiava o
// acervo inteiro (3,6 MB) com pubTrava tomada, de 24 a 51 ms, e o desenho que
// pedisse o catalogo esperava ("[perf] cat: espera de 17 ms ... fio principal").
// Agora a copia pega a trava so por parte e confere que nada mudou. Aqui:
//   1. entre duas partes a trava esta livre;
//   2. o que outro fio fizer nesse meio (item, bloco, fileira, progresso) sai
//      igual a ter feito ANTES da refacao, byte a byte;
//   3. com alguem mexendo sempre, ela termina assim mesmo e nada se perde;
//   4. refacoes sorteadas deixam o mesmo catalogo do codigo anterior (OURO,
//      tirado de b6fb980d9; NV_OURO=1 imprime a soma).
// NV_BANCADA=1 so mede a espera do desenho. CATALOGO_C=... testa outro fonte.
#include "../src/catalogo.h"
#include "../src/progresso.h"
#include <assert.h>
#include <pthread.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#define OURO UINT64_C(0xbd0ee9dec32f67eb)

int ajustes_cw_concluido(void) { return 80; }
int ajustes_idioma_ingles(void) { return 0; }
int ajustes_idioma(void) { return 0; }
const char *i18n(const char *s) { return s; }
const char *idioma_mes_data(int mes, const char *nomePt) { (void)mes; return nomePt; }
const char *dados_dir(void) { return ""; }
const char *sessao_usuario(void) { return ""; }
int perfis_ativo(void) { return 1; }
const char *desc_genero_pt(const char *g) { return g; }
// O arquivo de progresso: o que o player grava e a refacao le.
static ProgRegistro prog[8];
static int nProg;
int prog_ler(ProgRegistro *s, int max) {
  int k = nProg < max ? nProg : max;
  memcpy(s, prog, sizeof *s * (size_t)k);
  return k;
}
int prog_gravar_local_video(const char *imdb, int t, int e, double p, double d, int tocou, const char *v) {
  ProgRegistro *r = &prog[0];
  (void)tocou; (void)v;
  memset(r, 0, sizeof *r);
  snprintf(r->contentId, sizeof r->contentId, "%s", imdb);
  snprintf(r->tipo, sizeof r->tipo, "movie");
  r->temporada = t; r->episodio = e; r->posSeg = p; r->durSeg = d; r->lastWatchedMs = 9000;
  nProg = 1;
  return 1;
}
int prog_gravar_local(const char *i, int t, int e, double p, double d, int o) { return prog_gravar_local_video(i, t, e, p, d, o, NULL); }

#define TODOS 205
#define CW 40
static CatItem v[TODOS + 100], cwLista[CW + 8];
static int partes, noMeio, semprePar;
static void (*mexer)(void);
void nv_cat_teste_cw_meio(void) {
  partes++;
  cat_quadro();                       // pega a trava: presa, o teste nao passa daqui
  if (semprePar) { mexer(); return; }
  if (mexer && partes == noMeio) { void (*m)(void) = mexer; mexer = NULL; m(); }
}

static void item(CatItem *c, int id, const char *extra) {
  memset(c, 0, sizeof *c);
  snprintf(c->imdb, sizeof c->imdb, "tt%07d", id);
  snprintf(c->tipo, sizeof c->tipo, "movie");
  snprintf(c->titulo, sizeof c->titulo, "%s%d", extra, id);
  snprintf(c->backdrop, sizeof c->backdrop, "http://a/%s%d", extra, id);
}
static void publicar(int total, int cw, int base) {
  CatFileira f[3];
  int k = 0, resto = (total - cw) / 2;
  for (int i = 0; i < total; i++) item(&v[i], base + i, "T");
  memset(f, 0, sizeof f);
  if (cw) { snprintf(f[k].chave, sizeof f[k].chave, "continue_watching"); f[k].n = cw; k++; }
  snprintf(f[k].chave, sizeof f[k].chave, "a"); f[k].ini = cw; f[k].n = resto; k++;
  snprintf(f[k].chave, sizeof f[k].chave, "b"); f[k].ini = cw + resto; f[k].n = total - cw - resto; k++;
  cat_definir_tudo(v, total, f, k);
}
static void listar(int q, int base) { for (int i = 0; i < q; i++) item(&cwLista[i], base + i, "C"); }

static uint64_t somaDe(uint64_t h) {
  const unsigned char *b;
  for (int i = 0; i < cat_n(); i++) {
    b = (const unsigned char *)cat_item(i);
    for (size_t k = 0; k < sizeof(CatItem); k++) h = (h ^ b[k]) * 1099511628211ull;
  }
  for (int r = 0; r < cat_n_fileiras(); r++) {
    b = (const unsigned char *)cat_fileira(r);
    for (size_t k = 0; k < sizeof(CatFileira); k++) h = (h ^ b[k]) * 1099511628211ull;
  }
  return (h ^ (uint64_t)cat_n()) * 1099511628211ull;
}

// ---- o que o outro fio faz no meio
static void mItem(void)      { assert(cat_propagar_retomada(CW + 2, v[CW + 2].imdb, 777, 33)); }
static void mSinopse(void)   { assert(cat_completar_sinopse(CW + 1, v[CW + 1].imdb, "s", NULL)); }
static void mBloco(void)     { publicar(TODOS + 60, CW, 5000); }
static void mMenor(void)     { publicar(60, 0, 7000); }
static void mFileira(void)   { assert(cat_remover_fileira_chave("a")); }
static void mTirar(void)     { assert(cat_tirar_continuar("tt0000003", "movie")); }
static void mAcrescenta(void) {
  static CatItem x; int i;
  item(&x, 999999, "X"); x.naLista = 1;
  assert(cat_acrescentar_lote(&x, 1, &i) == 1);
}
// O player grava a posicao: primeiro o arquivo, depois as copias em memoria.
static void mProgresso(void) { cat_salvar_progresso_id("tt0000043", "movie", 60, 100, 0, 0, 1); }

static void preparar(void) {
  nProg = 0; mexer = NULL; semprePar = 0; partes = 0; noMeio = 0;
  prog_gravar_local("tt0000043", 0, 0, 10, 100, 1);   // o velho do item CW + 3: 10%
  publicar(TODOS, CW, 0);
  listar(CW + 3, 3000);
  cat_quadro();
}
static void conferir(const char *nome, void (*m)(void)) {
  uint64_t antes, meio;
  preparar(); m();
  cat_trocar_continuar(cwLista, CW + 3);
  antes = somaDe(1);
  for (int k = 2; k <= 20; k += 6) {
    preparar(); mexer = m; noMeio = k;
    cat_trocar_continuar(cwLista, CW + 3);
    assert(!mexer);
    meio = somaDe(1);
    if (meio != antes) { fprintf(stderr, "FALHOU: %s no meio (parte %d) saiu diferente\n", nome, k); exit(1); }
  }
  fprintf(stderr, "ok  %s no meio da copia = antes dela\n", nome);
}

static int vezes;
static void sempre(void) { cat_propagar_retomada(CW + 2, v[CW + 2].imdb, 1000 + ++vezes, 1 + vezes % 90); }

// ---- quanto o desenho espera
static int parar;
static void *refazer(void *u) {
  (void)u;
  for (int i = 0; i < 300; i++) { cat_trocar_continuar(cwLista, CW); usleep(500); }
  __atomic_store_n(&parar, 1, __ATOMIC_RELEASE);
  return NULL;
}
static void bancada(void) {
  pthread_t t;
  double pior = 0, soma = 0; int q = 0, acima = 0;
  publicar(TODOS, CW, 0); listar(CW, 3000);
  pthread_create(&t, NULL, refazer, NULL);
  while (!__atomic_load_n(&parar, __ATOMIC_ACQUIRE)) {
    double t0 = cat_relogio_ms(), d;
    (void)cat_blocos_aposentados();   // so a trava
    d = cat_relogio_ms() - t0;
    if (d > pior) pior = d;
    if (d > 0.5) acima++;
    soma += d; q++;
    cat_quadro();
    usleep(100);
  }
  pthread_join(t, NULL);
  fprintf(stderr, "bancada: %d pedidos, espera pior %.2f ms, media %.3f ms, acima de 0,5 ms: %d\n", q, pior, soma / q, acima);
}

int main(void) {
  uint64_t h = 14695981039346656037ull;
  if (getenv("NV_BANCADA")) { bancada(); return 0; }
  alarm(60);                          // trava presa no gancho = fim do teste

  if (!getenv("NV_OURO")) {
    preparar();
    cat_trocar_continuar(cwLista, CW + 3);
    if (partes < (TODOS - CW) / 8) { fprintf(stderr, "FALHOU: o acervo foi copiado de uma vez, com a trava tomada\n"); return 1; }
    fprintf(stderr, "ok  trava livre entre as %d partes da copia\n", partes);

    conferir("progresso do player", mProgresso);
    conferir("item mudado", mItem);
    conferir("sinopse", mSinopse);
    conferir("catalogo maior", mBloco);
    conferir("catalogo menor, sem a fileira", mMenor);
    conferir("fileira removida", mFileira);
    conferir("card tirado", mTirar);
    conferir("titulo acrescentado", mAcrescenta);

    preparar(); mexer = sempre; semprePar = 1; vezes = 0;
    cat_trocar_continuar(cwLista, CW + 3);
    semprePar = 0; mexer = NULL;
    assert(cat_n() == TODOS + 3 && !strcmp(cat_item(0)->imdb, "tt0003000"));
    assert(cat_item(CW + 5)->retomadoMs == 1000 + vezes && vezes >= 2);
    fprintf(stderr, "ok  mudando sempre: termina, com a ultima mudanca (%d)\n", vezes);
  }

  // Sorteio contra o codigo anterior.
  mexer = NULL; semprePar = 0; nProg = 0;
  srand(20261223);
  for (int i = 0; i < 300; i++) {
    if (i % 5 == 0) { int t = rand() % 120 + 45; publicar(t, rand() % 3 ? rand() % CW : 0, rand() % 200); }
    nProg = rand() % 9;
    for (int k = 0; k < nProg; k++) {
      memset(&prog[k], 0, sizeof prog[k]);
      snprintf(prog[k].contentId, sizeof prog[k].contentId, "tt%07d", rand() % 300);
      snprintf(prog[k].tipo, sizeof prog[k].tipo, "movie");
      prog[k].posSeg = rand() % 100; prog[k].durSeg = 100; prog[k].lastWatchedMs = rand() % 2000;
    }
    int q = rand() % (CW + 1), base = rand() % 250;
    listar(q, base);
    for (int k = 0; k < q; k++) { cwLista[k].retomadoMs = rand() % 2000; cwLista[k].progresso = rand() % 100; }
    cat_trocar_continuar(cwLista, q);
    cat_quadro();
    h = somaDe(h);
  }
  if (getenv("NV_OURO")) { fprintf(stderr, "OURO 0x%016llx\n", (unsigned long long)h); return 0; }
  if (h != OURO) { fprintf(stderr, "FALHOU: soma 0x%016llx\n", (unsigned long long)h); return 1; }
  fprintf(stderr, "ok  300 refacoes sorteadas iguais as do codigo anterior\n");
  return 0;
}
