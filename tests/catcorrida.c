// ACRESCIMO AO CATALOGO NAO PODE LER `n` FORA DA TRAVA.
//
// Queda medida no D1 (1.7.0, Samsung .tpk Tizen 9, instalacao nova, 3 quedas
// seguidas): glibc aborta com "free(): invalid pointer" logo depois de
// "[contalib] biblioteca da conta aplicada" + "[home] N fileiras na tela" +
// "[cat] continuar assistindo refeita" — tres fios trocando o bloco de itens
// ao mesmo tempo (main: contalib_reconciliar -> cat_acrescentar_lote;
// descoberta: cat_definir_tudo; Continuar: cat_trocar_continuar).
//
// cat_acrescentar_lote e cat_acrescentar calculavam o tamanho do bloco novo
// (n + qtd) ANTES de pegar pubTrava e copiavam `n` itens DEPOIS dela. Se outro
// fio publicou um catalogo maior nesse intervalo (o malloc de ~15 KB por item
// fica no meio), o memcpy escrevia alem do bloco: heap corrompido, e o abort
// aparece no proximo free de qualquer um.
//
// O gancho NV_CAT_TEST_ANTES_TRAVA roda exatamente nesse intervalo e publica
// um catalogo maior, como faria o fio da descoberta. Com SANITIZE=1 o ASan
// acusa heap-buffer-overflow no codigo antigo; sem ASan o teste confere que o
// item acrescentado esta inteiro e no indice devolvido.
//
//   SANITIZE=1 bash tests/catcorrida.sh
#include "../src/catalogo.h"
int ajustes_cw_concluido(void) { return 80; }
#include "../src/progresso.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

int         ajustes_idioma_ingles(void) { return 0; }
int ajustes_idioma(void) { return 0; }
const char *i18n(const char *s)         { return s; }
const char *idioma_mes_data(int mes, const char *nomePt) { (void)mes; return nomePt; }
const char *dados_dir(void)             { return ""; }
const char *sessao_usuario(void)        { return ""; }
int         perfis_ativo(void)          { return 1; }
const char *desc_genero_pt(const char *g) { return g; }
int prog_ler(ProgRegistro *saida, int max) { (void)saida; (void)max; return 0; }
int prog_gravar_local(const char *imdb, int t, int e, double p, double d, int tocou) {
  (void)imdb; (void)t; (void)e; (void)p; (void)d; (void)tocou; return 0;
}
// O arquivo de progresso: guarda o ULTIMO id gravado (o teste do Mark de filme).
static char gravouId[64];
static double gravouPos;
static int gravouN;
int prog_gravar_local_video(const char *imdb, int t, int e, double p, double d, int tocou, const char *videoId) {
  (void)videoId;
  snprintf(gravouId, sizeof gravouId, "%s", imdb ? imdb : "");
  gravouPos = p; gravouN++;
  return prog_gravar_local(imdb, t, e, p, d, tocou) || 1;
}

#define GRANDE 40
static CatItem lote[GRANDE];
static int publicarNoGancho;

static const char *tipoPublicar = "";
static void publicar(int qtd, int base) {
  CatFileira f;
  int i;
  memset(lote, 0, sizeof lote);
  memset(&f, 0, sizeof f);
  for (i = 0; i < qtd; i++) {
    snprintf(lote[i].imdb, sizeof lote[i].imdb, "tt%07d", base + i);
    snprintf(lote[i].titulo, sizeof lote[i].titulo, "T%d", base + i);
    snprintf(lote[i].tipo, sizeof lote[i].tipo, "%s", tipoPublicar);
  }
  snprintf(f.chave, sizeof f.chave, "fileira");
  f.ini = 0; f.n = qtd;
  cat_definir_tudo(lote, qtd, &f, 1);
}

// O "outro fio": entre o calculo do tamanho e a trava, a descoberta publica
// um catalogo dez vezes maior.
void nv_cat_teste_antes_trava(void) {
  if (!publicarNoGancho) return;
  publicarNoGancho = 0;
  publicar(GRANDE, 1000);
}

static void conferirExtra(int idx, const char *imdb) {
  const CatItem *c;
  assert(idx >= 0 && idx < cat_n());
  c = cat_item(idx);
  assert(c && !strcmp(c->imdb, imdb));
  assert(cat_n() == GRANDE + 1);
}

int main(void) {
  CatItem extra;
  int idx = -1, entraram;

  // 1. cat_acrescentar_lote (contalib, busca, spotlight).
  publicar(4, 0);
  cat_quadro();
  memset(&extra, 0, sizeof extra);
  snprintf(extra.imdb, sizeof extra.imdb, "tt7777777");
  publicarNoGancho = 1;
  entraram = cat_acrescentar_lote(&extra, 1, &idx);
  assert(entraram == 1);
  conferirExtra(idx, "tt7777777");
  printf("ok  cat_acrescentar_lote com catalogo crescendo antes da trava\n");

  // 2. cat_acrescentar (detalhe, biblioteca, player, vertudo).
  publicar(4, 0);
  cat_quadro();
  snprintf(extra.imdb, sizeof extra.imdb, "tt8888888");
  publicarNoGancho = 1;
  idx = cat_acrescentar(&extra);
  conferirExtra(idx, "tt8888888");
  printf("ok  cat_acrescentar com catalogo crescendo antes da trava\n");

  // Mutacoes de episodio/progresso revalidam o indice DEPOIS da trava.
  // O bloco cresce de 4 para 40 no gancho: 39 agora e 39, nao 39 % 4.
  publicar(4, 0);
  publicarNoGancho = 1;
  cat_apontar_episodio(39, 2, 3);
  assert(!publicarNoGancho && cat_n() == GRANDE);
  assert(cat_item(39)->temporada == 2 && cat_item(39)->episodio == 3);
  assert(cat_item(3)->temporada == 0);
  printf("ok  apontar episodio revalida o indice sob a trava\n");

  publicar(4, 0);
  publicarNoGancho = 1;
  cat_aplicar_progresso(39, 600, 3000, 2, 4);
  assert(!publicarNoGancho && cat_n() == GRANDE);
  assert(cat_item(39)->progresso == 20 && cat_item(39)->episodio == 4);
  assert(cat_item(3)->progresso == 0);
  printf("ok  aplicar progresso revalida o indice sob a trava, sem trava recursiva\n");

  // 3. O PROGRESSO PELA IDENTIDADE (Mark de filme, Fluxo 02): a republicacao
  //    acontece ENTRE a gravacao do arquivo e a trava do espelho. O arquivo e
  //    o espelho ficam no titulo pedido; o ocupante novo do slot antigo, nao.
  tipoPublicar = "movie";
  publicar(4, 0);                       // tt0000002 no slot 2
  cat_quadro();
  gravouN = 0;
  publicarNoGancho = 1;                 // o gancho publica 1000..1039 (tt0000002 sai)
  assert(cat_salvar_progresso_id("tt0000002", "movie", 3600, 3600, 0, 0, -1) == 1);
  assert(!publicarNoGancho && gravouN == 1 && !strcmp(gravouId, "tt0000002") && gravouPos == 3600);
  assert(cat_item(2)->progresso == 0);  // o ocupante novo do slot 2 (tt0001002) intacto
  printf("ok  progresso por id: republicacao antes da trava nao leva o 100%% para outra obra\n");

  // Com o titulo presente nos DOIS lados: todas as copias recebem, outras nao.
  publicar(4, 0);
  { CatItem dois[2];
    memset(dois, 0, sizeof dois);
    snprintf(dois[0].imdb, sizeof dois[0].imdb, "tt0000002"); snprintf(dois[0].tipo, sizeof dois[0].tipo, "movie");
    snprintf(dois[1].imdb, sizeof dois[1].imdb, "tt0000002"); snprintf(dois[1].tipo, sizeof dois[1].tipo, "series");
    int a[2] = { -1, -1 };   // um indice por item
    cat_acrescentar_lote(dois, 2, a); }
  assert(cat_salvar_progresso_id("tt0000002", "movie", 1800, 3600, 0, 0, -1) == 1);
  { int i, filmes = 0, serie = -1;
    for (i = 0; i < cat_n(); i++) {
      const CatItem *c = cat_item(i);
      if (!strcmp(c->imdb, "tt0000002") && !strcmp(c->tipo, "movie")) { assert(c->progresso == 50); filmes++; }
      if (!strcmp(c->imdb, "tt0000002") && !strcmp(c->tipo, "series")) serie = c->progresso;
      if (strcmp(c->imdb, "tt0000002")) assert(c->progresso == 0);
    }
    assert(filmes == 2 && serie == 0); }
  printf("ok  progresso por id: todas as copias do filme, nunca a serie de mesmo id\n");

  // Servidor pessoal (jfid.h): so o espelho, nunca o arquivo (nem a conta).
  { CatItem jf;
    int a = -1;
    memset(&jf, 0, sizeof jf);
    snprintf(jf.imdb, sizeof jf.imdb, "jf:0123456789abcdef0123456789abcdef");
    snprintf(jf.tipo, sizeof jf.tipo, "movie");
    cat_acrescentar_lote(&jf, 1, &a);
    gravouN = 0;
    assert(cat_salvar_progresso_id(jf.imdb, "movie", 900, 3600, 0, 0, -1) == 1);
    assert(gravouN == 0 && cat_item(a)->progresso == 25); }
  printf("ok  progresso por id: servidor pessoal so no espelho (regra jfid)\n");
  tipoPublicar = "";
  cat_quadro();
  cat_quadro();
  printf("catcorrida: tudo ok\n");
  return 0;
}
